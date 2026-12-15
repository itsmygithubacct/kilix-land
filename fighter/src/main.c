#include "preview.h"
#include "sound.h"
#include "kilix_game_runtime.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef struct application {
    kf_arcade game;
    kf_input input;
    kf_paint paint;
    kilix_game_audio audio;
    kilixstate_store store;
    sr_canvas output;
    uint8_t *rgba;
    size_t bytes;
    unsigned drawn;
    uint64_t suspensions;
    bool silent, transient, demo, no_pads;
    char root[4096], audio_error[256];
} application;

static bool resize(application *app,int w,int h)
{
    if (w<1 || h<1 || w>1920 || h>1080) return false;
    sr_canvas_free(&app->output);
    if (!sr_canvas_init(&app->output,w,h)) return false;
    free(app->rgba);
    app->bytes=(size_t)w*(size_t)h*4;
    app->rgba=malloc(app->bytes);
    return app->rgba!=NULL;
}

static bool start(kilix_game_host *host,void *user)
{
    application *app=user;
    kittyts_session *terminal=&host->terminal;
    if (!resize(app,kittyts_width(terminal),kittyts_height(terminal))) return false;
    kf_init(&app->game,(uint32_t)time(NULL)^KF_DEFAULT_SEED);
    if (!app->transient) kf_open_store(&app->game,&app->store,NULL);
    if (app->demo) kf_demo(&app->game);
    if (!app->silent && kf_sound_init(&app->audio,app->root,false,
                                    app->audio_error,sizeof app->audio_error))
        kf_sound_step(&app->audio,&app->game);
    app->drawn=app->game.tick-1u;
    return true;
}

static void stop(kilix_game_host *host,void *user)
{
    (void)host;
    application *app=user;
    if (!app->transient) {
        (void)kf_save_store(&app->game,&app->store);
        kilixstate_store_close(&app->store);
    }
    kilix_game_audio_shutdown(&app->audio);
    sr_canvas_free(&app->output);
    free(app->rgba);
    app->rgba=NULL;
}

static void mouse(application *app,kittyts_session *term,const kittyin_mouse_event *m)
{
    kf_input *in=&app->input;
    if (m->action==KITTYIN_MOUSE_PRESS && m->button==3) {
        in->keyboard[0].tap|=BACK;
        return;
    }
    if (m->action==KITTYIN_MOUSE_WHEEL && app->game.screen!=ARENA) {
        if (m->wheel_y) in->keyboard[0].tap|=m->wheel_y>0?UP:DOWN;
        return;
    }
    if (!m->pixel_coordinates || in->mouse_click) return;
    /* Invert soft-raster's aspect-preserving scale, after taking the
     * terminal's centered cell placement out of the pixel report. */
    int w=app->output.w,h=app->output.h;
    int fit_w=w,fit_h=w*KF_H/KF_W;
    if (fit_h>h) { fit_h=h; fit_w=h*KF_W/KF_H; }
    int64_t x=(int64_t)m->x-kittyts_origin_x(term)-(w-fit_w)/2;
    int64_t y=(int64_t)m->y-kittyts_origin_y(term)-(h-fit_h)/2;
    if (x<0 || x>=fit_w || y<0 || y>=fit_h) return;
    in->mouse_x=(int)(x*KF_W/fit_w);
    in->mouse_y=(int)(y*KF_H/fit_h);
    in->mouse_click=m->action==KITTYIN_MOUSE_PRESS && m->button==1;
    in->mouse_move=m->action==KITTYIN_MOUSE_MOVE;
}

static void event(kilix_game_host *host,void *user,const kittyin_event *ev)
{
    application *app=user;
    if (ev->kind==KITTYIN_EVENT_MOUSE) mouse(app,&host->terminal,&ev->data.mouse);
    else {
        app->input.legacy=!kittyts_has_release_events(&host->terminal);
        kf_input_event(&app->input,ev);
    }
}

static void gamepad(kilix_game_host *host,void *user,const kittyin_gamepad_event *ev)
{
    (void)host;
    application *app=user;
    kf_input_pad(&app->input,ev);
}

static bool step(kilix_game_host *host,void *user,double dt)
{
    (void)dt;
    application *app=user;
    kf_arcade *a=&app->game;
    if (host->suspension_count!=app->suspensions) {
        app->suspensions=host->suspension_count;
        app->input=(kf_input){.focus_lost=true};
    }
    if (!a->quit) {
        kf_input_step(&app->input,a);
        kf_sound_step(&app->audio,a);
        if (a->dirty && !app->transient && a->screen!=OPTIONS)
            (void)kf_save_store(a,&app->store);
    }
    if (a->quit) kilix_game_host_request_stop(host);
    return true;
}

static bool render(kilix_game_host *host,void *user,double alpha)
{
    (void)alpha;
    application *app=user;
    if (app->game.quit || app->drawn==app->game.tick) return true;
    kittyts_session *term=&host->terminal;
    int w,h;
    if (kittyts_check_resize(term,&w,&h) && !resize(app,w,h)) return false;
    w=kittyts_width(term);
    h=kittyts_height(term);
    if ((w!=app->output.w || h!=app->output.h) && !resize(app,w,h)) return false;
    app->drawn=app->game.tick;
    kf_draw(&app->paint,&app->game);
    const sr_canvas *frame=&app->paint.canvas;
    if (w!=KF_W || h!=KF_H) {
        sr_scale_canvas(&app->output,frame);
        frame=&app->output;
    }
    return sr_pack_rgba(frame,app->rgba,app->bytes) &&
           kittyts_present(term,app->rgba,w,h);
}

static int play(application *app)
{
    kilix_game_host_options opts;
    kilix_game_host_options_init(&opts);
    opts.clock.step_ns=KILIX_GAME_NANOSECONDS_PER_SECOND/KF_HZ;
    opts.terminal.framebuffer.probe_timeout_ms=3000;
    opts.terminal.framebuffer.min_width=320;
    opts.terminal.framebuffer.min_height=180;
    opts.terminal.framebuffer.max_width=1280;
    opts.terminal.framebuffer.max_height=720;
    opts.terminal.mouse_tracking=KITTYIN_MOUSE_TRACKING_MOTION;
    opts.terminal.pixel_mouse=true;
    opts.terminal.focus_events=true;
    opts.gamepads=!app->no_pads;
    kilix_game_host host={0};
    const kilix_game_host_callbacks callbacks={
        .start=start,.event=event,.gamepad=gamepad,.step=step,.render=render,.stop=stop
    };
    int rc=kilix_game_host_run(&host,&opts,&callbacks,app);
    /* Like Land, allow one late graphics handshake while a new Kilix
     * tab is opening. A failed probe has not called start() yet. */
    if (host.terminal_errno==ENOTSUP && !host.suspension_count)
        rc=kilix_game_host_run(&host,&opts,&callbacks,app);
    if (app->game.save_error)
        fprintf(stderr,"kilix-fighter: records unavailable, played in memory only\n");
    if (*app->audio_error)
        fprintf(stderr,"kilix-fighter: %s\n",app->audio_error);
    if (host.terminal_errno) {
        fprintf(stderr,"kilix-fighter: cannot start terminal (%s). "
                "Run in a Kitty graphics terminal or use --headless 1800.\n",
                strerror(host.terminal_errno));
    } else if (rc!=EXIT_SUCCESS) fprintf(stderr,"kilix-fighter: runtime error\n");
    return rc;
}

static void usage(FILE *out)
{
    fputs("Kilix Fighter  /  Kilix Land\n"
          "usage: kilix-fighter [--demo] [--no-audio] [--no-save] [--no-pads]\n"
          "       kilix-fighter --headless TICKS | --render-test DIRECTORY\n"
          "       kilix-fighter --help | --version\n\n"
          "Play in a terminal supporting Kitty graphics and keyboard events.\n"
          "Choose with arrows and Enter. Esc returns, F1 shows moves, P pauses, Q quits.\n"
          "P1  WASD + F G H R      P2  Arrows + J K L I\n"
          "    Movement, hand, foot, signature, guard. Either layout works solo.\n"
          "--headless and --render-test run deterministically without input or saves.\n"
          "KILIX_FIGHTER_ASSETS may specify a directory containing manifest.json.\n",out);
}

int main(int argc,char **argv)
{
    static application app;
    const char *directory=NULL;
    int ticks=0;
    for (int i=1;i<argc;++i) {
        if (!strcmp(argv[i],"--help") || !strcmp(argv[i],"-h")) {
            usage(stdout);
            return 0;
        }
        if (!strcmp(argv[i],"--version")) { puts("Kilix Fighter 0.1.0"); return 0; }
        if (!strcmp(argv[i],"--demo")) app.demo=true;
        else if (!strcmp(argv[i],"--no-pads")) app.no_pads=true;
        else if (!strcmp(argv[i],"--no-save")) app.transient=true;
        else if (!strcmp(argv[i],"--no-audio")) app.silent=true;
        else if (!strcmp(argv[i],"--headless") && i+1<argc && !directory && !ticks) {
            char *end;
            long n=strtol(argv[++i],&end,10);
            if (*end || n<1 || n>10000000) { usage(stderr); return 2; }
            ticks=(int)n;
        } else if (!strcmp(argv[i],"--render-test") && i+1<argc && !ticks && !directory) {
            directory=argv[++i];
            if (!*directory) { usage(stderr); return 2; }
        } else { usage(stderr); return 2; }
    }
    if (!kilix_game_data_root_from_executable("KILIX_FIGHTER_ASSETS",
            "assets/fighter","../share/kilix-fighter",app.root,sizeof app.root) ||
        !kf_paint_init(&app.paint,app.root)) {
        fprintf(stderr,"kilix-fighter: cannot load the art bank from %s\n",app.root);
        return EXIT_FAILURE;
    }
    int status;
    if (ticks) status=kf_headless(&app.paint,ticks)?EXIT_SUCCESS:EXIT_FAILURE;
    else if (directory) status=kf_preview(&app.paint,directory)?EXIT_SUCCESS:EXIT_FAILURE;
    else status=play(&app);
    kf_paint_free(&app.paint);
    return status;
}
