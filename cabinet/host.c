#include "host.h"
#include "kilix_game_runtime.h"

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

typedef struct application {
    kc_host game;
    const kc_driver *driver;
    sr_canvas output;
    uint8_t *rgba;
    size_t bytes;
    unsigned drawn;
    uint64_t suspensions;
    unsigned tick;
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
    app->driver->start(&app->game,(uint32_t)time(NULL));
    app->drawn=app->tick-1u;
    return true;
}

/* Retry transient failures at a screen boundary or after three seconds
 * of continuous play. Shutdown always makes one final attempt. A store
 * closed after a format error must stay closed for this whole session. */
bool kc_save_due(kc_host *h,unsigned screen,bool dirty)
{
    if (h->transient || !h->store.initialized || !dirty) return false;
    if (h->save_error && h->save_screen==screen && h->retry_ticks>0) {
        --h->retry_ticks;
        return false;
    }
    h->save_screen=screen;
    h->retry_ticks=3*KF_HZ-1;
    return true;
}

static void stop(kilix_game_host *host,void *user)
{
    (void)host;
    application *app=user;
    if (!app->game.transient) {
        app->driver->save(&app->game);
        kilixstate_store_close(&app->game.store);
    }
    kilix_game_audio_shutdown(&app->game.audio);
    sr_canvas_free(&app->output);
    free(app->rgba);
    app->rgba=NULL;
}

static void mouse(application *app,kittyts_session *term,const kittyin_mouse_event *m)
{
    kf_input *in=&app->game.input;
    if (m->action==KITTYIN_MOUSE_PRESS && m->button==3) {
        in->keyboard[0].tap|=BACK;
        return;
    }
    if (m->action==KITTYIN_MOUSE_WHEEL && !app->game.playing) {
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
    if (ev->kind==KITTYIN_EVENT_MOUSE) {
        if (!app->game.input.unfocused) mouse(app,&host->terminal,&ev->data.mouse);
    } else {
        app->game.input.legacy=!kittyts_has_release_events(&host->terminal);
        kf_input_event(&app->game.input,ev);
    }
}

static void gamepad(kilix_game_host *host,void *user,const kittyin_gamepad_event *ev)
{
    (void)host;
    application *app=user;
    kf_input_pad(&app->game.input,ev);
}

static bool step(kilix_game_host *host,void *user,double dt)
{
    (void)dt;
    application *app=user;
    if (host->suspension_count!=app->suspensions) {
        app->suspensions=host->suspension_count;
        if (!app->game.input.unfocused) {
            kf_input_focus(&app->game.input,false);
            kf_input_focus(&app->game.input,true);
        }
    }
    if (!app->game.quit) {
        app->driver->step(&app->game);
        ++app->tick;
    }
    if (app->game.quit) kilix_game_host_request_stop(host);
    return true;
}

static bool render(kilix_game_host *host,void *user,double alpha)
{
    (void)alpha;
    application *app=user;
    if (app->game.quit || app->drawn==app->tick) return true;
    kittyts_session *term=&host->terminal;
    int w,h;
    if (kittyts_check_resize(term,&w,&h) && !resize(app,w,h)) return false;
    w=kittyts_width(term);
    h=kittyts_height(term);
    if ((w!=app->output.w || h!=app->output.h) && !resize(app,w,h)) return false;
    app->drawn=app->tick;
    app->driver->draw(&app->game);
    const sr_canvas *frame=&app->game.paint.canvas;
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
    opts.gamepads=!app->game.no_pads;
    kilix_game_host host={0};
    const kilix_game_host_callbacks callbacks={
        .start=start,.event=event,.gamepad=gamepad,.step=step,.render=render,.stop=stop
    };
    int rc=kilix_game_host_run(&host,&opts,&callbacks,app);
    /* Like Land, allow one late graphics handshake while a new Kilix
     * tab is opening. A failed probe has not called start() yet. */
    if (host.terminal_errno==ENOTSUP && !host.suspension_count)
        rc=kilix_game_host_run(&host,&opts,&callbacks,app);
    const char *id=app->driver->id;
    if (app->game.save_error)
        fprintf(stderr,"%s: records unavailable, played in memory only\n",id);
    if (*app->game.audio_error)
        fprintf(stderr,"%s: %s\n",id,app->game.audio_error);
    if (host.terminal_errno) {
        fprintf(stderr,"%s: cannot start terminal (%s). "
                "Run in a Kitty graphics terminal or use --headless 1800.\n",
                id,strerror(host.terminal_errno));
    } else if (rc!=EXIT_SUCCESS) fprintf(stderr,"%s: runtime error\n",id);
    return rc;
}

static void usage(FILE *out,const kc_driver *d)
{
    fprintf(out,"%s  /  Kilix Land\n"
          "usage: %s [--demo] [--no-audio] [--no-save] [--no-pads]\n"
          "       %s --headless TICKS | --render-test DIRECTORY\n"
          "       %s --help | --version\n\n"
          "Play in a terminal supporting Kitty graphics and keyboard events.\n"
          "Choose with arrows and Enter. Esc goes back. F1 shows moves.\n"
          "Esc or P opens the pause menu. Quit from the main menu.\n"
          "KILIX_PAD1 and KILIX_PAD2 select a joystick, e.g. 2 or 2:0,1,2,3,4,5,6,7.\n"
          "P1  WASD + F G H R      P2  Arrows + J K L I\n"
          "%s\n"
          "--headless and --render-test run deterministically without input or saves.\n"
          "%s may specify a directory containing manifest.json.\n",
          d->version,d->id,d->id,d->id,
          d->controls,d->env);
}

int kc_run(int argc,char **argv,const kc_driver *d,void *state)
{
    application app={.driver=d,.game={.state=state}};
    const char *directory=NULL;
    int ticks=0;
    for (int i=1;i<argc;++i) {
        if (!strcmp(argv[i],"--help") || !strcmp(argv[i],"-h")) {
            usage(stdout,d);
            return 0;
        }
        if (!strcmp(argv[i],"--version")) { puts(d->version); return 0; }
        if (!strcmp(argv[i],"--demo")) app.game.demo=true;
        else if (!strcmp(argv[i],"--no-pads")) app.game.no_pads=true;
        else if (!strcmp(argv[i],"--no-save")) app.game.transient=true;
        else if (!strcmp(argv[i],"--no-audio")) app.game.silent=true;
        else if (!strcmp(argv[i],"--headless") && i+1<argc && !directory && !ticks) {
            char *end;
            long n=strtol(argv[++i],&end,10);
            if (*end || n<1 || n>10000000) { usage(stderr,d); return 2; }
            ticks=(int)n;
        } else if (!strcmp(argv[i],"--render-test") && i+1<argc && !ticks && !directory) {
            directory=argv[++i];
            if (!*directory) { usage(stderr,d); return 2; }
        } else { usage(stderr,d); return 2; }
    }
    if (!ticks && !directory) {
        if (!app.game.no_pads &&
            !kf_map_pads(&app.game.input,getenv("KILIX_PAD1"),getenv("KILIX_PAD2"))) {
            fprintf(stderr,"Invalid KILIX_PAD profile. Use distinct devices 0-3 and eight unique buttons.\n");
            return 2;
        }
        if (isatty(STDOUT_FILENO)) {
            printf("Loading %s...\n",d->version);
            fflush(stdout);
        }
    }
    if (!kilix_game_data_root_from_executable(d->env,
            d->asset_dir,d->installed_dir,app.game.root,sizeof app.game.root) ||
        !d->load(&app.game)) {
        fprintf(stderr,"%s: cannot load the art bank from %s\n",d->id,app.game.root);
        return EXIT_FAILURE;
    }
    int status;
    if (ticks) status=d->headless(&app.game.paint,ticks)?EXIT_SUCCESS:EXIT_FAILURE;
    else if (directory) status=d->preview(&app.game.paint,directory)?EXIT_SUCCESS:EXIT_FAILURE;
    else status=play(&app);
    kf_paint_free(&app.game.paint);
    return status;
}
