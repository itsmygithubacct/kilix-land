#include "paint.h"
#include "sound.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static kf_arcade a;
static kf_input in;

static void press(unsigned bits)
{
    kf_step(&a,(kf_keys[2]){{bits,bits},{0}});
}

static void idle(int n)
{
    for(int i=0;i<n;++i) press(0);
}

static void click(int x,int y)
{
    in.mouse_x=x;
    in.mouse_y=y;
    in.mouse_click=true;
    kf_input_step(&in,&a);
}

static void key(uint32_t code,uint8_t action)
{
    kittyin_event ev={.kind=KITTYIN_EVENT_KEY,.data.key={.key=code,.action=action}};
    kf_input_event(&in,&ev);
}

static void tap(uint32_t code)
{
    key(code,KITTYKB_ACTION_PRESS);
    key(code,KITTYKB_ACTION_RELEASE);
    kf_input_step(&in,&a);
}

static void pad(int index,kittyin_gamepad_event_kind kind,uint8_t control,int16_t value)
{
    kittyin_gamepad_event ev={.gamepad=(uint8_t)index,.kind=kind,.control=control,.value=value};
    kf_input_pad(&in,&ev);
}

static void controls(void)
{
    kf_init(&a,456);
    assert(a.screen==TITLE && a.cursor==0);
    tap(KITTYKB_KEY_UP);
    assert(a.cursor==EXIT_ITEM);
    tap('s');
    assert(!a.cursor);
    tap(KITTYKB_KEY_F1);
    tap('a');
    assert(a.screen==GUIDE && a.page==2);
    tap(KITTYKB_KEY_ENTER);
    assert(a.screen==TITLE);
    tap('s');
    tap('s');
    pad(0,KITTYIN_GAMEPAD_BUTTON,7,1);
    kf_input_step(&in,&a);
    pad(0,KITTYIN_GAMEPAD_BUTTON,7,0);
    assert(a.screen==SELECT && a.mode==LOCAL);
    tap('a');
    tap('w');
    assert(a.pick[0]==19);
    tap('f');
    tap(KITTYKB_KEY_RIGHT);
    assert(a.choosing==1 && a.pick[1]==6);
    tap('k');
    assert(!a.choosing);
    click(278,125);
    click(366,214);
    assert(a.screen==STAGES && a.pick[0]==0 && a.pick[1]==6);
    click(861,387);
    assert(a.screen==FACEOFF && a.bout.stage==3);
    tap(KITTYKB_KEY_ENTER);
    idle(KF_INTRO);
    assert(a.screen==ARENA && a.bout.phase==LIVE);
    int x=a.bout.p[0].x,y=a.bout.p[1].x;
    key('d',KITTYKB_ACTION_PRESS);
    key(KITTYKB_KEY_LEFT,KITTYKB_ACTION_PRESS);
    for(int i=0;i<10;++i) kf_input_step(&in,&a);
    assert(a.bout.p[0].x>x && a.bout.p[1].x<y);
    key('d',KITTYKB_ACTION_RELEASE);
    key(KITTYKB_KEY_LEFT,KITTYKB_ACTION_RELEASE);
    key('f',KITTYKB_ACTION_PRESS);
    key('k',KITTYKB_ACTION_PRESS);
    kf_input_step(&in,&a);
    assert(a.bout.p[0].move==LIGHT && a.bout.p[1].move==ROUNDHOUSE);
    kf_input_event(&in,&(kittyin_event){.kind=KITTYIN_EVENT_FOCUS});
    kf_input_step(&in,&a);
    assert(a.screen==BREAK && !in.keyboard[0].held && !in.keyboard[1].held);
    kf_input_focus(&in,true);
    kf_bout saved=a.bout;
    tap('s');
    tap('f');
    assert(a.screen==GUIDE);
    tap('g');
    tap('s');
    tap('s');
    tap('f');
    assert(a.screen==OPTIONS);
    tap('a');
    assert(a.save.setting[DIFFICULTY]==0 && a.dirty);
    tap(KITTYKB_KEY_ESCAPE);
    assert(a.screen==BREAK);
    tap('p');
    assert(a.screen==ARENA && !memcmp(&saved,&a.bout,sizeof saved));

    pad(1,KITTYIN_GAMEPAD_CONNECTED,0,0);
    pad(1,KITTYIN_GAMEPAD_DISCONNECTED,0,0);
    kf_input_step(&in,&a);
    assert(a.screen==BREAK);
    click(388,338);
    assert(a.screen==FACEOFF);
    press(OK);
    idle(KF_INTRO);
    pad(0,KITTYIN_GAMEPAD_AXIS,6,18000);
    pad(1,KITTYIN_GAMEPAD_AXIS,0,-22000);
    kf_input_step(&in,&a);
    assert(a.bout.p[0].vx>0 && a.bout.p[1].vx<0);
    pad(0,KITTYIN_GAMEPAD_AXIS,6,0);
    pad(1,KITTYIN_GAMEPAD_AXIS,0,0);
    pad(0,KITTYIN_GAMEPAD_BUTTON,1,1);
    pad(1,KITTYIN_GAMEPAD_BUTTON,2,1);
    kf_input_step(&in,&a);
    assert(a.bout.p[0].move==ROUNDHOUSE && a.bout.p[1].move==SIGNATURE);
    pad(0,KITTYIN_GAMEPAD_BUTTON,1,0);
    pad(1,KITTYIN_GAMEPAD_BUTTON,2,0);
    tap('p');
    click(399,393);
    assert(a.screen==TITLE);
    click(136,336);
    assert(a.mode==TRAINING && a.screen==SELECT);
    tap('f');
    tap('f');
    tap('f');
    assert(a.screen==ARENA && a.bout.training);
    tap('v'); tap('m');
    assert(a.boxes && a.dummy==STAND_GUARD && a.bout.p[1].action==COVER);
    tap('m');
    assert(a.dummy==LOW_GUARD && a.bout.p[1].low);
    tap('m');
    assert(a.dummy==SPAR);
    tap('t');
    assert(a.bout.tick==0 && a.boxes && a.dummy==SPAR);
    tap('l');
    assert(a.bout.p[0].move==SUPER && !a.bout.p[0].power);
    tap('t');
    in.legacy=true;
    key('d',KITTYKB_ACTION_PRESS);
    for(int j=0;j<35;++j) kf_input_step(&in,&a);
    assert(!in.keyboard[0].held && a.bout.p[0].action==FREE);
    key('p',KITTYKB_ACTION_PRESS);
    kf_input_step(&in,&a);
    key('p',KITTYKB_ACTION_PRESS);
    kf_input_step(&in,&a);
    assert(a.screen==ARENA);
    tap('q');
    tap('Q');
    assert(!a.quit && a.screen==ARENA);
    press(QUIT);
    assert(a.quit);
    in=(kf_input){0};
    puts("PASS keyboard, pointer, pads, focus, pause and training");
}

/* Close the clock on a decisive final round. From there, exercise the
 * actual round-end, set-end, ladder and score transitions. */
static void win_set(int winner)
{
    assert(a.screen==FACEOFF);
    idle(KF_MATCH_INTRO+KF_INTRO);
    assert(a.screen==ARENA && a.bout.phase==LIVE);
    a.bout.p[1-winner].life=1;
    a.bout.rounds.wins[winner]=1;
    a.bout.clock=1;
    press(0);
    assert(a.bout.phase==FINISH && a.bout.timed_out);
    idle(KF_FINISH+13);
    assert(a.screen==RESULTS && a.bout.result==winner);
}

static void arcade_safety(void)
{
    kf_init(&a,527);
    kf_start(&a,ARCADE,0,0,0);
    a.score=2400;
    for (int i=0;i<48;++i) press(i%2?HAND:FOOT);
    assert(a.screen==FACEOFF);
    press(OK);
    idle(KF_INTRO);
    assert(a.bout.phase==LIVE);
    press(PAUSE);
    press(DOWN);
    press(DOWN);
    press(OK);
    press(RIGHT);
    assert(a.save.setting[DIFFICULTY]==2 && a.difficulty==1);
    press(BACK);
    press(BACK);
    kf_arcade live=a;
    press(PAUSE);
    click(388,338);
    assert(a.screen==FACEOFF && a.continues==1 && a.score==1800);
    a=live;
    a.bout.rounds.wins[1]=1;
    a.bout.p[0].life=a.bout.clock=1;
    press(0);
    for (int i=0;i<KF_FINISH+13;++i) {
        assert(a.settled && a.score==1800 && a.continues==1 && a.wins[1]==1);
        kf_arcade snapshot=a;
        press(BACK);
        assert(a.screen==BREAK && !strcmp(kf_menu_item(&a,3),"View results"));
        click(388,338);
        assert(a.screen==RESULTS);
        press(OK);
        assert(a.screen==FACEOFF && a.score==1800 && a.continues==1);
        a=snapshot;
        press(0);
    }
    for (int i=0;i<60;++i) press(i%2?FOOT:HAND);
    assert(a.screen==RESULTS);
    idle(KF_MENU_DELAY);
    press(FOOT);
    assert(a.screen==LEAVE_RUN);
    press(BACK);
    assert(a.screen==RESULTS && a.score==1800);
    press(DOWN);
    press(OK);
    assert(a.screen==LEAVE_RUN);
    press(DOWN);
    press(OK);
    assert(a.screen==SELECT);
    a=live;
    a.leg=KF_LADDER-1;
    a.bout.p[1].life=a.bout.clock=1;
    a.bout.rounds.wins[0]=1;
    press(0);
    assert(a.settled && a.dirty && a.save.table.count==1);
    assert(a.save.table.entries[0].stamp==1 && a.save.clears==1);
    idle(KF_FINISH+13);
    assert(a.save.table.count==1);
    kf_start(&a,TRAINING,0,1,0);
    press(RESET|RIGHT);
    assert(a.bout.p[1].x==KF_RIGHT*KF_UNIT);
    press(RESET|LEFT);
    assert(a.bout.p[0].x==KF_LEFT*KF_UNIT);
    puts("PASS finish, restart, locked difficulty, leave confirmation and corner training");
}

static void circuits(void)
{
    kf_init(&a,527);
    idle(KF_DEMO_WAIT+1);
    assert(a.screen==DEMO);
    idle(111);
    press(OK);
    assert(a.screen==TITLE);
    for(int i=0;i<KF_COUNT;++i) {
        kf_start(&a,ARCADE,i,0,3);
        assert(a.route[4]/5==i/5 && a.route[4]%5==(i%5==4?0:4));
        for(int j=0;j<KF_LADDER;++j) {
            assert(a.leg==j && a.pick[1]==a.route[j] && a.pick[1]!=i);
            for(int k=0;k<j;++k) assert(a.route[j]!=a.route[k]);
            assert(a.bout.stage==a.pick[1]/KF_CREW);
            if (j==1) {
                int score=a.score;
                win_set(1);
                assert(!strcmp(kf_menu_item(&a,0),"Continue"));
                press(OK);
                assert(a.leg==j && a.continues==1 && a.score==score*3/4);
            }
            win_set(0);
            assert(a.earned>0);
            if (j+1<KF_LADDER) press(OK);
        }
        assert(a.dirty && (a.save.clears & (1u<<i)));
        assert(!strcmp(kf_menu_item(&a,0),"New run"));
        press(OK);
        assert(!a.leg && !a.score && !a.continues);
    }
    assert(a.save.clears==(1u<<KF_COUNT)-1 && a.save.table.count==KF_RECORDS);
    kf_start(&a,CPU_MATCH,15,5,3);
    win_set(1);
    assert(!strcmp(kf_menu_item(&a,0),"Rematch") && a.wins[1]==1);
    press(OK);
    win_set(0);
    assert(a.wins[0]==1 && a.wins[1]==1);
    press(DOWN);
    press(OK);
    assert(a.screen==SELECT && !a.choosing);
    press(BACK);
    assert(a.screen==TITLE);
    puts("PASS all 20 routes, continues, endings, records and rematches");
}

static void persistent_state(void)
{
    char template[]="build/fighter/test-XXXXXX";
    assert(mkdtemp(template));
    char base[4096],path[4096],subdir[4096];
    assert(realpath(template,base));
    kilixstate_store store={0};
    kf_open_store(&a,&store,base);
    assert(store.initialized && !a.save_error);
    a.save.setting[MOTION]=0;
    a.save.setting[MUSIC]=4;
    a.dirty=true;
    /* Fail a real write even under a privileged test runner. */
    int fd=store.directory_fd;
    store.directory_fd=-1;
    assert(!kf_save_store(&a,&store) && a.save_error && a.dirty);
    store.directory_fd=fd;
    assert(kf_save_store(&a,&store) && !a.dirty && !a.save_error);
    assert(kilixstate_store_path(&store,path,sizeof path)==KILIXSTATE_OK);
    snprintf(subdir,sizeof subdir,"%s",store.directory_path);
    kilixstate_store_close(&store);
    kf_arcade other;
    kf_init(&other,124);
    kf_open_store(&other,&store,base);
    assert(!other.save_error && other.save.clears==a.save.clears);
    assert(other.save.setting[MOTION]==0 && other.save.setting[MUSIC]==4);
    assert(other.save.table.count==KF_RECORDS);
    for (unsigned i=0;i<KF_RECORDS;++i) {
        assert(other.save.table.entries[i].score==a.save.table.entries[i].score);
        assert(other.save.table.entries[i].detail==a.save.table.entries[i].detail);
    }
    /* A newer payload with a valid state checksum, then a broken file. */
    const uint8_t unknown[]={1,2,3,4,5};
    assert(kilixstate_save(&store,unknown,sizeof unknown)==KILIXSTATE_OK);
    kilixstate_store_close(&store);
    kf_init(&other,17);
    kf_open_store(&other,&store,base);
    assert(other.save_error && !store.initialized && !other.save.clears);
    other.dirty=true;
    assert(!kf_save_store(&other,&store));
    FILE *f=fopen(path,"wb");
    assert(f && fwrite("future",1,6,f)==6 && !fclose(f));
    kf_init(&other,31);
    kf_open_store(&other,&store,base);
    other.dirty=true;
    assert(other.save_error && !kf_save_store(&other,&store));
    char check[8]={0};
    f=fopen(path,"rb");
    assert(f && fread(check,1,7,f)==6 && !strcmp(check,"future") && !fclose(f));
    assert(!unlink(path) && !rmdir(subdir) && !rmdir(template));
    puts("PASS independent records, reload and preservation on malformed or newer data");
}

static long signal_peak(kilix_game_audio *audio)
{
    int16_t frame[2*735];
    long peak=0;
    for(int t=0;t<20;++t) {
        pcmmix_mix_block(&audio->mixer,frame,735);
        for(unsigned j=0;j<2*735;++j) {
            long value=labs(frame[j]);
            if (value>peak) peak=value;
        }
    }
    return peak;
}

static void audio_test(void)
{
    kilix_game_audio audio={0};
    char error[256]={0};
    if (!kf_sound_init(&audio,"assets/fighter",true,error,sizeof error))
        fprintf(stderr,"offline sound bank: %s\n",error);
    assert(audio.ready && audio.loaded_cues==KF_CUES && audio.mixer_started);
    assert(pcmmix_sample_rate(&audio.mixer)==44100);
    assert(!signal_peak(&audio));
    for(unsigned i=0;i<S_COUNT;++i) {
        assert(kilix_game_audio_play(&audio,i,KILIX_GAME_AUDIO_BUS_SFX,1.f,1.f)>0);
        assert(signal_peak(&audio)>800);
        (void)signal_peak(&audio);
        (void)signal_peak(&audio);
        (void)signal_peak(&audio);
        assert(signal_peak(&audio)==0);
    }
    kf_init(&a,8472);
    kf_sound_step(&audio,&a);
    assert(audio.current_scene==KF_MUSIC_MENU && signal_peak(&audio)>600);
    for(int i=0;i<KF_WORLDS;++i) {
        kf_start(&a,TRAINING,i*5,i*5+1,i);
        kf_sound_step(&audio,&a);
        assert(audio.current_scene==(uint32_t)i && signal_peak(&audio)>600);
    }
    a.save.setting[MUSIC]=0;
    a.save.setting[EFFECTS]=0;
    a.sounds=1u<<S_HEAVY;
    kf_sound_step(&audio,&a);
    (void)signal_peak(&audio);
    assert(signal_peak(&audio)==0);
    kilix_game_audio_shutdown(&audio);
    assert(!audio.ready);
    puts("PASS offline stereo mix, 19 effects, five music scenes and mute");
}

static void graphics(void)
{
    kf_paint v={0};
    assert(kf_paint_init(&v,"assets/fighter"));
    for(int id=0;id<KF_COUNT;++id) {
        for(unsigned pose=0;pose<KF_POSES;++pose) {
            kilix_asset_region r=kilix_asset_atlas_cell(v.art+id,pose%4,pose/4);
            assert(r.pixels && r.width==304 && r.height==240);
            int pixels=0;
            for(unsigned y=0;y<r.height;++y) {
                const uint8_t *row=r.pixels+(size_t)y*r.stride;
                for(unsigned x=0;x<r.width;++x) {
                    if (row[4*x+3]<96) continue;
                    assert(x>0 && y>0 && x+1<r.width && y+1<r.height);
                    ++pixels;
                }
            }
            assert(pixels>1800);
        }
        assert(kf_width(21,kf_cast[id].name)<230);
        kf_start(&a,TRAINING,id,id,id/KF_CREW);
        press(BOXES);
        press(ART);
        idle(20);
        kf_draw(&v,&a);
    }
    kf_init(&a,321);
    a.save.setting[MOTION]=0;
    kf_draw(&v,&a);
    size_t bytes=KF_W*KF_H*sizeof(uint32_t);
    uint32_t *copy=malloc(bytes);
    assert(copy);
    memcpy(copy,v.canvas.px,bytes);
    idle(90);
    kf_draw(&v,&a);
    assert(!memcmp(copy,v.canvas.px,bytes));
    free(copy);
    sr_clear(&v.canvas,INK);
    kf_sprite(&v,0,READY,1,240,400,208,255,0,0);
    kf_sprite(&v,0,READY,-1,720,400,208,255,0,0);
    for (int j=0;j<KF_H;++j) for (int i=0;i<KF_W/2;++i)
        assert(v.canvas.px[j*KF_W+i]==v.canvas.px[j*KF_W+KF_W-i-1]);
    kf_paint_free(&v);
    puts("PASS all 320 pose cells, mirrors, labels, reduced motion and practice renders");
}

int main(void)
{
    controls();
    arcade_safety();
    circuits();
    persistent_state();
    audio_test();
    graphics();
    return 0;
}
