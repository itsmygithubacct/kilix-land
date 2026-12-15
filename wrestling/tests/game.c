#include "draw.h"
#include "sound.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

static kw_game g;
static kf_input in;

static void press(unsigned bit)
{
    kw_step(&g,(kf_keys[2]){{bit,bit},{0}});
}

static void idle(int ticks)
{
    for (int j=0;j<ticks;++j) press(0);
}

static void tap(uint32_t key)
{
    kittyin_event ev={.kind=KITTYIN_EVENT_KEY,
        .data.key={.key=key,.action=KITTYKB_ACTION_PRESS}};
    kf_input_event(&in,&ev);
    ev.data.key.action=KITTYKB_ACTION_RELEASE;
    kf_input_event(&in,&ev);
    kw_input_step(&in,&g);
}

static void click(kw_screen screen,int index)
{
    assert(g.screen==screen);
    kw_rect box=kw_tile(screen,index);
    assert(box.w && box.h);
    in.mouse_x=box.x+box.w/2;
    in.mouse_y=box.y+box.h/2;
    in.mouse_click=true;
    kw_input_step(&in,&g);
}

static void pad(int i,kittyin_gamepad_event_kind kind,int control,int value)
{
    kittyin_gamepad_event ev={.gamepad=(uint8_t)i,.kind=kind,
                              .control=(uint8_t)control,.value=(int16_t)value};
    kf_input_pad(&in,&ev);
}

static void controls(void)
{
    kw_init(&g,KW_SEED);
    assert(g.screen==TITLE);
    idle(DEMO_TICKS);
    assert(g.screen==DEMO);
    idle(200);
    tap('d');
    assert(g.screen==TITLE);
    tap(KITTYKB_KEY_F1);
    tap('a');
    assert(g.screen==GUIDE && g.page==GUIDE_PAGES-1);
    tap(KITTYKB_KEY_ENTER);
    assert(g.screen==TITLE);
    click(TITLE,LOCAL);
    tap('w');
    tap(KITTYKB_KEY_LEFT);
    assert(g.pick[0]==KF_COUNT-1);
    tap('f');
    assert(g.choosing==1);
    tap('k');
    assert(g.choosing==0);
    click(PICK,3);
    click(PICK,9);
    tap('d');
    assert(g.rule==BEST_OF_THREE);
    click(VENUE,3);
    assert(g.screen==FACEOFF && g.stage==3 && g.match.p[0].id==3 && g.match.p[1].id==9);
    tap('j');
    assert(g.screen==FACEOFF);
    idle(KF_MENU_DELAY);
    tap('j');
    idle(WALK_IN);
    assert(g.screen==RING && g.mode==LOCAL && g.match.phase==LIVE);
    in.keyboard[0].held=RIGHT|UP;
    in.keyboard[1].held=LEFT|DOWN;
    for (int i=0;i<13;++i) kw_input_step(&in,&g);
    assert(g.match.p[0].pos.y<0 && g.match.p[1].pos.y>0);
    assert(g.match.p[0].pos.x> -152*U && g.match.p[1].pos.x<152*U);
    kf_input_event(&in,&(kittyin_event){.kind=KITTYIN_EVENT_FOCUS});
    kw_input_step(&in,&g);
    assert(g.screen==PAUSED && !in.keyboard[0].held && !in.keyboard[1].held);
    kf_input_focus(&in,true);
    kw_match backup=g.match;
    tap(KITTYKB_KEY_F1);
    assert(g.screen==GUIDE);
    tap('g');
    click(PAUSED,2);
    tap('a');
    assert(g.save.setting[SKILL]==0 && g.dirty);
    tap(KITTYKB_KEY_ESCAPE);
    tap('p');
    assert(g.screen==RING && !memcmp(&backup,&g.match,sizeof backup));
    pad(0,KITTYIN_GAMEPAD_AXIS,7,26000);
    pad(1,KITTYIN_GAMEPAD_AXIS,1,-26000);
    kw_input_step(&in,&g);
    assert(g.match.p[0].velocity.y>0 && g.match.p[1].velocity.y<0);
    pad(0,KITTYIN_GAMEPAD_BUTTON,0,1);
    pad(1,KITTYIN_GAMEPAD_BUTTON,1,1);
    kw_input_step(&in,&g);
    assert(g.match.p[0].move==CHOP && g.match.p[1].move==GRAB);
    pad(1,KITTYIN_GAMEPAD_DISCONNECTED,0,0);
    pad(0,KITTYIN_GAMEPAD_DISCONNECTED,0,0);
    kw_input_step(&in,&g);
    assert(g.screen==PAUSED);
    click(PAUSED,3);
    assert(g.screen==FACEOFF);
    tap('g');
    assert(g.screen==FACEOFF);
    tap(KITTYKB_KEY_ESCAPE);
    click(TITLE,PRACTICE);
    click(PICK,1);
    click(PICK,13);
    click(VENUE,1);
    assert(g.match.practice && g.screen==RING);
    tap('v');
    tap('m');
    assert(g.boxes && g.dummy==DEFEND && g.match.p[1].state==BLOCKING);
    tap('m');
    tap('m');
    assert(g.dummy==SPAR);
    tap('m');
    assert(g.dummy==COACH && g.drill==KICK_OUT_DRILL);
    tap('m');
    tap('t');
    assert(!g.match.tick && g.dummy==STAND);
    tap('l');
    assert(g.match.p[0].move==DROPKICK && g.match.p[1].state==IDLE);
    tap('t');
    in.legacy=true;
    kf_input_event(&in,&(kittyin_event){.kind=KITTYIN_EVENT_KEY,
        .data.key={.key='s',.action=KITTYKB_ACTION_PRESS}});
    for (int i=0;i<36;++i) kw_input_step(&in,&g);
    assert(g.match.p[0].pos.y>0 && !in.keyboard[0].held);
    tap('q');
    assert(!g.quit && g.screen==RING);
    in=(kf_input){0};
    puts("PASS menu navigation, keyboard, two pads, pointer, focus, legacy input and practice");
}

static void menu_keys(void)
{
    kw_init(&g,KW_SEED);
    idle(30);
    tap('q');
    tap('Q');
    assert(g.screen==TITLE && g.idle==32 && !g.quit);
    idle(DEMO_TICKS-32);
    tap('q');
    assert(g.screen==DEMO && !g.quit);
    tap(KITTYKB_KEY_ESCAPE);
    assert(g.screen==TITLE);
    for (int i=0;i<3;++i) tap(KITTYKB_KEY_ESCAPE);
    assert(g.screen==TITLE && !g.quit);
    click(TITLE,LOCAL);
    tap('q');
    assert(g.screen==PICK && !g.quit);
    tap(KITTYKB_KEY_ENTER);
    tap(KITTYKB_KEY_ENTER);
    tap(KITTYKB_KEY_ENTER);
    assert(g.screen==FACEOFF);
    tap(KITTYKB_KEY_ENTER);
    idle(WALK_IN+7);
    unsigned tick=g.match.tick;
    tap('q');
    assert(!g.quit && g.screen==RING && g.match.tick==tick+1);
    kw_match before=g.match;
    tap(KITTYKB_KEY_ESCAPE);
    assert(g.screen==PAUSED && g.cursor==0);
    tap('Q');
    idle(90);
    assert(g.screen==PAUSED && !g.quit);
    tap(KITTYKB_KEY_ESCAPE);
    assert(g.screen==RING && !memcmp(&before,&g.match,sizeof before));
    tap(KITTYKB_KEY_ESCAPE);
    click(PAUSED,4);
    assert(g.screen==TITLE);
    click(TITLE,EXIT_GAME);
    assert(g.quit);
    puts("PASS Q stays unbound, Esc pauses and resumes, Exit quits");
}

static void approach(void)
{
    press(RESET);
    for (int i=0;i<57;++i) kw_step(&g,(kf_keys[2]){{RIGHT,i?0:RIGHT},{0}});
    assert(kw_reach(&g.match.p[0],&g.match.p[1],114,32));
}

static void gym(void)
{
    kw_init(&g,KW_SEED);
    kw_start(&g,PRACTICE,0,4,0);
    for (int i=0;i<20;++i) kw_step(&g,(kf_keys[2]){{UP,0},{0}});
    assert(g.drill==1);
    approach();
    press(FOOT);
    idle(12);
    press(FOOT);
    idle(83);
    assert(g.drill==2);
    press(FOOT);
    idle(3*COUNT_TICKS);
    assert(g.match.p[0].pins==1);
    approach();
    press(FOOT);
    idle(11);
    press(ART);
    idle(24);
    assert(g.drill==3 && g.match.p[1].state==WHIPPED);
    approach();
    press(ART);
    idle(125);
    assert(g.drill==5 && g.match.p[1].state==DOWNED);
    press(ART);
    for (int i=0;i<LOCK_BEATS && g.match.pair.kind==SUBMISSION;++i) {
        press(g.match.pair.arrow);
        idle(COUNT_TICKS-1);
    }
    assert(g.match.p[0].submissions==1);
    press(RESET);
    for (int i=0;i<44;++i) kw_step(&g,(kf_keys[2]){{LEFT|UP,0},{0}});
    press(ART);
    assert(g.match.p[0].move==DIVE && g.drill==KICK_OUT_DRILL);
    press(OK);
    assert(g.dummy==COACH && g.drill==KICK_OUT_DRILL);
    idle(300);
    assert(g.drill==KICK_OUT_DRILL && g.solved==(1<<KICK_OUT_DRILL)-1);
    press(RESET);
    idle(62);
    assert(g.match.pair.kind==COVER);
    press(HAND);
    assert(g.match.pair.attempt && !g.coach_wait);
    for (int i=0;i<110 && !kw_kick_window(&g.match.pair);++i) press(0);
    assert(kw_kick_window(&g.match.pair));
    press(HAND);
    assert(g.match.p[0].escapes && g.coach_pass);
    idle(48);
    assert(g.drill==REVERSAL_DRILL);
    for (int i=0;i<130 && g.match.pair.kind!=WINDUP;++i) press(0);
    assert(g.match.pair.kind==WINDUP);
    press(GUARD);
    assert(g.match.pair.attempt && !g.coach_pass);
    idle(168);
    assert(g.drill==REVERSAL_DRILL);
    press(RESET);
    for (int i=0;i<190 && !kw_can_reverse(&g.match.pair);++i) press(0);
    assert(kw_can_reverse(&g.match.pair));
    press(GUARD);
    assert(g.match.p[0].reversals && g.coach_pass);
    idle(48);
    assert(g.drill==GUARD_DRILL);
    idle(155);
    assert(g.drill==GUARD_DRILL);
    for (int t=0;t<140 && !g.coach_pass;++t)
        kw_step(&g,(kf_keys[2]){{GUARD,0},{0}});
    assert(g.coach_pass);
    idle(48);
    assert(g.dummy==STAND && g.drill==DRILLS && g.solved==(1<<DRILLS)-1);
    assert(!g.dirty && !g.save.victories && !g.save.pins);
    press(OK);
    idle(300);
    assert(g.drill==KICK_OUT_DRILL && !g.coach_pass);
    puts("PASS ten gym drills including live kick-outs, reversals, guard and coach retries");
}

static void decision(int winner)
{
    assert(g.screen==FACEOFF);
    press(OK);
    press(OK);
    assert(g.match.phase==LIVE);
    g.match.p[1-winner].hp=1;
    g.match.remaining=1;
    press(0);
    assert(g.match.phase==VERDICT && g.match.winner==winner);
    idle(DECISION);
    assert(g.screen==RESULT);
}

static void tour_safety(void)
{
    kw_init(&g,KW_SEED);
    kw_start(&g,TOUR,0,0,0);
    g.run.score=2562;
    for (int i=0;i<40;++i) press(i%2?HAND:FOOT);
    assert(g.screen==FACEOFF && !g.save.active);
    press(OK);
    press(HAND);
    assert(g.match.phase==LIVE && g.save.active && g.dirty);
    assert(g.save.resume.score==2305 && g.save.resume.continues==1 && !g.run.continues);
    kw_game live=g;
    press(PAUSE);
    click(PAUSED,3);
    assert(g.screen==FACEOFF && g.run.continues==1 && g.run.score==2305);
    g=live;
    g.match.remaining=1;
    g.match.p[0].hp=1;
    press(0);
    for (int t=0;t<DECISION;++t) {
        assert(g.screen==RING && g.settled && g.match.phase==VERDICT);
        assert(g.run.continues==1 && g.run.score==2305 && g.wins[1]==1);
        kw_game snapshot=g;
        press(BACK);
        assert(g.screen==PAUSED && !strcmp(kw_menu_label(&g,3),"View results"));
        click(PAUSED,3);
        assert(g.screen==RESULT && g.save.resume.continues==1);
        press(OK);
        assert(g.screen==FACEOFF && g.run.continues==1 && g.run.score==2305);
        g=snapshot;
        press(0);
    }
    for (int i=0;i<60;++i) press(i%2?HAND:FOOT);
    assert(g.screen==RESULT && g.wins[1]==1);
    click(RESULT,1);
    assert(g.screen==REPLACE_TOUR);
    press(BACK);
    assert(g.screen==RESULT && g.save.resume.score==2305);
    click(RESULT,1);
    click(REPLACE_TOUR,1);
    assert(g.screen==PICK && g.save.active);
    g=live;
    g.match.remaining=1;
    g.match.p[1].hp=1;
    press(0);
    assert(g.save.resume.leg==1 && !g.save.resume.continues && g.save.resume.score>2562);
    idle(36);
    press(HAND);
    assert(g.screen==RESULT && g.wins[0]==1);
    puts("PASS opening-bell checkpoint, every verdict pause, tour replacement and menu input");
}

static void tour(void)
{
    kw_init(&g,KW_SEED);
    for (int id=0;id<KF_COUNT;++id) {
        kw_start(&g,TOUR,id,0,0);
        unsigned mask=1u<<id;
        for (int j=0;j<TOUR_STOPS;++j) {
            assert(g.run.leg==j && g.pick[0]==id && g.stage==g.pick[1]/KF_CREW);
            assert(!(mask&(1u<<g.pick[1])));
            mask|=1u<<g.pick[1];
            if (j==TOUR_STOPS-1) assert(g.pick[1]==kw_final(id));
            if (j==2) {
                int points=g.run.score;
                decision(1);
                assert(g.save.active && !strcmp(kw_menu_label(&g,0),"Try again"));
                press(BACK);
                click(TITLE,TOUR);
                assert(g.screen==CONTINUE_TOUR);
                press(OK);
                assert(g.run.continues==1 && g.run.leg==j && g.run.score==points*9/10);
            }
            decision(0);
            assert(g.earned>0);
            if (j<TOUR_STOPS-1) {
                assert(g.save.active && g.save.resume.leg==j+1);
                press(OK);
            }
        }
        assert(kw_champion(&g) && !g.save.active && (g.save.clears&(1u<<id)));
        press(OK);
        assert(g.run.leg==0 && g.run.score==0);
    }
    assert(g.save.clears==(1u<<KF_COUNT)-1 && g.save.victories==KF_COUNT*TOUR_STOPS);
    assert(g.save.records.count==KW_SCORES);
    kw_start(&g,EXHIBITION,14,3,2);
    decision(1);
    press(OK);
    decision(0);
    assert(g.wins[0]==1 && g.wins[1]==1);
    click(RESULT,1);
    assert(g.screen==PICK && !g.choosing);
    puts("PASS every championship route, retry cost, continue, champion records and exhibitions");
}

static void persistence(void)
{
    char dir[]="build/wrestling/test-XXXXXX",base[4096],path[4096],subdir[4096];
    assert(mkdtemp(dir) && realpath(dir,base));
    kilixstate_store store={0};
    kw_load(&g,&store,base);
    assert(store.initialized && !g.save_error);
    assert(kilixstate_store_path(&store,path,sizeof path)==KILIXSTATE_OK);
    snprintf(subdir,sizeof subdir,"%s",store.directory_path);
    kw_start(&g,TOUR,14,0,0);
    decision(0);
    assert(g.save.resume.leg==1 && g.dirty);
    g.save.setting[MOTION]=0;
    g.save.setting[MUSIC]=7;
    g.save.pins=67;
    g.save.reversals=39;
    kw_save saved=g.save;
    /* Fail a real write even under a privileged test runner. */
    int fd=store.directory_fd;
    store.directory_fd=-1;
    assert(!kw_store(&g,&store) && g.save_error && g.dirty);
    store.directory_fd=fd;
    assert(kw_store(&g,&store) && !g.dirty && !g.save_error);
    kilixstate_store_close(&store);

    kw_init(&g,34);
    kw_load(&g,&store,base);
    assert(!g.save_error && g.save.active && g.save.clears==saved.clears);
    assert(g.save.setting[MOTION]==0 && g.save.setting[MUSIC]==7);
    assert(g.save.pins==67 && g.save.reversals==39 && g.save.victories==saved.victories);
    assert(g.save.records.count==KW_SCORES);
    for (unsigned i=0;i<KW_SCORES;++i) {
        const kilix_score_entry *entry=&g.save.records.entries[i];
        assert(entry->score==saved.records.entries[i].score);
        assert(entry->detail==saved.records.entries[i].detail);
        if (i) assert(entry->score<=g.save.records.entries[i-1].score);
    }
    press(OK);
    assert(g.screen==CONTINUE_TOUR);
    press(OK);
    assert(g.screen==FACEOFF && g.run.leg==1 && g.pick[0]==14);
    assert(g.run.score==saved.resume.score && g.pick[1]==saved.resume.route[1]);
    assert(!memcmp(g.run.route,saved.resume.route,sizeof g.run.route));

    /* A valid outer checksum must not make a bad itinerary playable. */
    g.save.resume.route[2]=g.save.resume.hero;
    g.dirty=true;
    assert(kw_store(&g,&store));
    kilixstate_store_close(&store);
    kw_init(&g,9);
    kw_load(&g,&store,base);
    assert(g.save_error && !store.initialized && !g.save.active && !g.save.clears);
    g.dirty=true;
    assert(!kw_store(&g,&store));

    FILE *file=fopen(path,"wb");
    assert(file && fwrite("future",1,6,file)==6 && !fclose(file));
    kw_init(&g,33);
    kw_load(&g,&store,base);
    g.dirty=true;
    assert(g.save_error && !kw_store(&g,&store));
    char check[8]={0};
    file=fopen(path,"rb");
    assert(file && fread(check,1,7,file)==6 && !fclose(file) && !strcmp(check,"future"));
    assert(!unlink(path) && !rmdir(subdir) && !rmdir(dir));
    puts("PASS save, resume after reload, leaderboard, settings and invalid save preservation");
}

static long peak(kilix_game_audio *audio,int ticks)
{
    long result=0;
    for (int i=0;i<ticks;++i) {
        int16_t frame[735*2];
        pcmmix_mix_block(&audio->mixer,frame,735);
        for (int j=0;j<735*2;++j) {
            long value=labs(frame[j]);
            if (value>result) result=value;
        }
    }
    return result;
}

static void audio_test(void)
{
    kilix_game_audio audio={0};
    char error[256]={0};
    if (!kw_sound_init(&audio,"assets/wrestling",true,error,sizeof error))
        fprintf(stderr,"offline mixer: %s\n",error);
    assert(audio.ready && audio.loaded_cues==SOUNDS+KW_STAGES+1 && audio.mixer_started);
    assert(pcmmix_sample_rate(&audio.mixer)==44100);
    assert(!peak(&audio,5));
    for (unsigned i=0;i<SOUNDS;++i) {
        assert(kilix_game_audio_play(&audio,i,KILIX_GAME_AUDIO_BUS_SFX,1.f,1.f)>0);
        assert(peak(&audio,23)>800);
        (void)peak(&audio,135);
        assert(!peak(&audio,2));
    }
    kw_init(&g,62);
    kw_sound_step(&audio,&g);
    assert(audio.current_scene==KW_STAGES && peak(&audio,20)>600);
    for (int i=0;i<KW_STAGES;++i) {
        kw_start(&g,PRACTICE,i*5,i*5+1,i);
        kw_sound_step(&audio,&g);
        assert(audio.current_scene==(uint32_t)i && peak(&audio,20)>600);
    }
    float live=kilix_game_audio_bus_gain(&audio,KILIX_GAME_AUDIO_BUS_MUSIC);
    press(PAUSE);
    kw_sound_step(&audio,&g);
    assert(audio.current_scene==KW_STAGES-1);
    assert(kilix_game_audio_bus_gain(&audio,KILIX_GAME_AUDIO_BUS_MUSIC)<live);
    g.save.setting[MUSIC]=g.save.setting[EFFECTS]=0;
    g.sounds=1u<<BELL;
    kw_sound_step(&audio,&g);
    (void)peak(&audio,20);
    assert(!peak(&audio,20));
    kilix_game_audio_shutdown(&audio);
    assert(!audio.ready);
    puts("PASS stereo mix, 22 individual effects, five scenes, pause volume and mute");
}

static void check_atlas(kilix_asset_atlas *atlas,unsigned side)
{
    for (unsigned i=0;i<side*side;++i) {
        kilix_asset_region r=kilix_asset_atlas_cell(atlas,i%side,i/side);
        assert(r.pixels && r.width==304 && r.height==240);
        int area=0;
        for (unsigned y=0;y<r.height;++y) {
            const uint8_t *row=r.pixels+(size_t)y*r.stride;
            for (unsigned x=0;x<r.width;++x) {
                if (row[x*4+3]<96) continue;
                assert(x>0 && x+1<r.width && y>0 && y+1<r.height);
                ++area;
            }
        }
        assert(area>1800);
    }
}

static void graphics(void)
{
    kf_paint v={0};
    assert(kw_paint_init(&v,"assets/wrestling","assets/fighter"));
    check_atlas(v.art+KC_EXTRA,2);
    kw_init(&g,69);
    for (int id=0;id<KF_COUNT;++id) {
        check_atlas(v.art+id,4);
        check_atlas(v.art+KC_ALT+id,4);
        kw_start(&g,PRACTICE,id,id,id/KF_CREW);
        press(BOXES);
        idle(13);
        kw_draw(&v,&g);
        press(PAUSE);
        kw_draw(&v,&g);
    }
    kw_init(&g,321);
    g.save.setting[MOTION]=0;
    kw_draw(&v,&g);
    size_t bytes=KF_W*KF_H*sizeof(uint32_t);
    uint32_t *copy=malloc(bytes);
    assert(copy);
    memcpy(copy,v.canvas.px,bytes);
    idle(99);
    kw_draw(&v,&g);
    assert(!memcmp(copy,v.canvas.px,bytes));
    free(copy);
    kw_demo(&g);
    idle(227);
    kw_draw(&v,&g);
    kf_paint_free(&v);
    puts("PASS 640 character cells, referee, mirror matches, pause, demo and reduced motion");
}

int main(void)
{
    controls();
    menu_keys();
    gym();
    tour_safety();
    tour();
    persistence();
    audio_test();
    graphics();
    return 0;
}
