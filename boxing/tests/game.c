#include "draw.h"
#include "sound.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static kb_game g;
static kf_input in;

static void start(void)
{
    kb_init(&g,KB_SEED);
    in=(kf_input){0};
}

static void press(unsigned bits)
{
    kb_update(&g,(kf_keys){bits,bits},(kf_keys){0});
}

static void idle(int ticks)
{
    while (ticks-->0) press(0);
}

static void key(uint32_t code)
{
    kittyin_event e={.kind=KITTYIN_EVENT_KEY,
                    .data.key={.key=code,.action=KITTYKB_ACTION_PRESS}};
    kf_input_event(&in,&e);
    e.data.key.action=KITTYKB_ACTION_RELEASE;
    kf_input_event(&in,&e);
    kb_input(&in,&g);
}

static void pad(int index,kittyin_gamepad_event_kind kind,int control,int value)
{
    kittyin_gamepad_event e={.gamepad=(uint8_t)index,.kind=kind,
                            .control=(uint8_t)control,.value=(int16_t)value};
    kf_input_pad(&in,&e);
}

static void click(kb_screen screen,int index)
{
    assert(g.screen==screen && index>=0 && index<kb_items(&g));
    kb_rect r=kb_button(&g,index);
    assert(r.w && r.h);
    in.mouse_x=r.x+3*r.w/4;
    in.mouse_y=r.y+r.h/2;
    in.mouse_click=true;
    kb_input(&in,&g);
}

static void controls(void)
{
    start();
    idle(KB_IDLES);
    assert(g.screen==ARENA && g.mode==ATTRACT);
    idle(220);
    key('q');
    assert(!g.quit && g.screen==ARENA);
    key(KITTYKB_KEY_ENTER);
    assert(!g.dirty && g.screen==HOME);
    key(KITTYKB_KEY_F1);
    key('a');
    assert(g.screen==GUIDE && g.page==KB_PAGES-1);
    key(KITTYKB_KEY_ENTER);
    click(HOME,6);
    for (int i=0;i<KB_SETTINGS;i++) {
        int value=g.save.setting[i];
        for (int j=0;j<kb_choices[i];j++) click(OPTIONS,i);
        assert(g.save.setting[i]==value && g.dirty);
    }
    click(OPTIONS,KB_SETTINGS);
    click(HOME,2);
    assert(g.mode==LOCAL);
    key('w');
    key(KITTYKB_KEY_LEFT);
    assert(g.choice==KF_COUNT-1);
    key('f');
    assert(g.side==1 && g.fighter[0]==KF_COUNT-1);
    key('k');
    assert(g.side==0 && g.choice==KF_COUNT-1);
    click(PICK,4);
    click(PICK,10);
    click(SETUP,1);
    click(SETUP,2);
    click(SETUP,3);
    click(SETUP,0);
    key(KITTYKB_KEY_ENTER);
    assert(g.screen==ARENA && g.venue==1 && g.match.phase==LIVE);
    assert(g.match.rounds==5 && g.match.remaining==45*KF_HZ);
    assert(g.match.p[0].id==4 && g.match.p[1].id==10);
    key('Q');
    assert(!g.quit && g.screen==ARENA);
    key(KITTYKB_KEY_ESCAPE);
    assert(g.screen==PAUSED);
    kb_match frozen=g.match;
    idle(240);
    key('q');
    key(KITTYKB_KEY_F1);
    assert(g.screen==GUIDE);
    key('g');
    key(KITTYKB_KEY_ESCAPE);
    assert(g.screen==ARENA && !g.quit && !memcmp(&frozen,&g.match,sizeof frozen));
    assert(g.resume_ticks==90);
    idle(89);
    assert(g.resume_ticks==1 && !memcmp(&frozen,&g.match,sizeof frozen));
    press(OK);
    assert(!g.resume_ticks && !memcmp(&frozen,&g.match,sizeof frozen));
    pad(0,KITTYIN_GAMEPAD_AXIS,0,21000);
    pad(1,KITTYIN_GAMEPAD_AXIS,6,-21000);
    for (int i=0;i<18;i++) kb_input(&in,&g);
    assert(g.match.p[0].x>frozen.p[0].x && g.match.p[1].x<frozen.p[1].x);
    pad(0,KITTYIN_GAMEPAD_BUTTON,0,1);
    pad(1,KITTYIN_GAMEPAD_BUTTON,1,1);
    kb_input(&in,&g);
    assert(g.match.p[0].move==STRAIGHT && g.match.p[1].move==REAR);
    for (int i=0;i<2;i++) pad(i,KITTYIN_GAMEPAD_DISCONNECTED,0,0);
    kb_input(&in,&g);
    click(PAUSED,1);
    assert(g.match.phase==INTRO && g.match.age==0);
    key('f');
    in.keyboard[0].held=RIGHT;
    in.keyboard[1].held=LEFT;
    kf_input_event(&in,&(kittyin_event){.kind=KITTYIN_EVENT_FOCUS});
    kb_input(&in,&g);
    assert(g.screen==PAUSED && !in.keyboard[0].held && !in.keyboard[1].held);
    kf_input_focus(&in,true);
    click(PAUSED,3);
    click(HOME,1);
    click(PICK,5);
    click(PICK,5);
    click(SETUP,4);
    click(SETUP,0);
    assert(g.mode==EXHIBITION && g.match.level==2);
    key('j');
    key('l');
    assert(g.match.p[0].move==HOOK);
    puts("PASS attract mode, menus, pointer, both keyboards and pads, Esc, Q, focus and pause");
}

static void sparring(void)
{
    start();
    click(HOME,3);
    key('a');
    assert(g.fighter[0]==KF_COUNT-1);
    click(GYM,SPARRING);
    key(KITTYKB_KEY_ESCAPE);
    click(GYM,SPARRING);
    click(PICK,0);
    assert(g.match.phase==LIVE && g.match.spar && g.match.p[0].power==KB_POWER);
    key('v');
    key('m');
    assert(g.ranges && g.dummy==1 && g.match.p[1].high);
    key('m');
    assert(g.dummy==2 && g.match.p[1].low);
    for (int i=3;i<KB_DUMMIES;i++) {
        key('m');
        assert(g.dummy==i);
        idle(320);
        assert(g.match.cards[0].stats[1].landed>0);
        key('t');
        assert(g.match.age==0 && g.match.p[0].hp==g.match.p[0].max_hp);
    }
    key('m');
    assert(!g.dummy);
    for (int i=0;i<4800;i++) press(i%30?RIGHT:FOOT);
    assert(g.match.p[1].hp>0 && g.match.phase==LIVE && !g.dirty);
    key('t');
    in.legacy=true;
    kf_input_event(&in,&(kittyin_event){.kind=KITTYIN_EVENT_KEY,
        .data.key={.key='r',.action=KITTYKB_ACTION_PRESS}});
    kb_input(&in,&g);
    assert(g.match.p[0].high);
    for (int i=0;i<36;i++) kb_input(&in,&g);
    assert(!g.match.p[0].high && !in.keyboard[0].held);
    key(KITTYKB_KEY_ESCAPE);
    click(PAUSED,3);
    assert(g.screen==GYM && g.choice==SPARRING);
    puts("PASS untimed sparring, six partner behaviors, reset, legacy controls and range overlay");
}

/* Play a full session through the same input path as the controller. */
static unsigned best_input(const kb_gym *d)
{
    static const unsigned punch[]={0,HAND,FOOT,ART,DOWN|HAND,UP|ART};
    static const unsigned guard[]={GUARD,DOWN|GUARD,DOWN,UP};
    if (d->lesson==HEAVY) return d->tick==23?punch[d->chain[d->cursor]]:0;
    if (d->counter==24) return HAND;
    if (d->tick!=d->period/2) return 0;
    if (d->lesson==DEFENSE) return guard[d->answer];
    if (d->lesson==ROPE) return UP;
    return d->beat%2?FOOT:HAND;
}

static void perfect_run(int lesson)
{
    click(GYM,lesson);
    assert(g.screen==TRAIN && g.gym.time<0);
    key(KITTYKB_KEY_ENTER);
    idle(2);
    key(KITTYKB_KEY_ESCAPE);
    assert(g.screen==PAUSED);
    kb_gym frozen=g.gym;
    idle(300);
    key(KITTYKB_KEY_ESCAPE);
    assert(!memcmp(&frozen,&g.gym,sizeof frozen));
    key('t');
    assert(g.gym.time<0 && !g.gym.score);
    press(OK);
    for (int i=0;i<KB_DRILL_TICKS;i++) press(best_input(&g.gym));
    assert(g.screen==EVALUATION && !g.gym.misses && g.gym.hits>10);
    assert(g.gym.hits==g.gym.perfect && kb_medal(lesson,g.gym.score)==3);
    assert(g.save.high[lesson]==g.gym.score && g.save.trainee[lesson]==g.fighter[0]);
    assert(g.dirty && (g.sounds&(1u<<NEW_BEST)));
}

static void defense_windows(void)
{
    const unsigned moves[]={GUARD,GUARD|DOWN,DOWN,UP};
    for (int action=0;action<4;action++) {
        kb_gym ready;
        kb_train(&ready,DEFENSE,KB_SEED);
        kb_work(&ready,(kf_keys){0,OK});
        while (ready.beat<action) kb_work(&ready,(kf_keys){0});
        assert(ready.answer==action);
        int window=kb_window(&ready);
        for (int offset=-window;offset<=window;offset++) {
            kb_gym d=ready;
            while (d.beat==action) {
                int t=d.tick-d.period/2-offset;
                unsigned hold=t>=0 && action!=3?moves[action]:0;
                kb_work(&d,(kf_keys){hold,t==0?moves[action]:0});
            }
            assert(d.hits==ready.hits+(offset<=0));
            assert(d.perfect==ready.perfect+(offset<=0));
        }
    }
    assert(kb_medal(HEAVY,8999)==2 && kb_medal(HEAVY,9000)==3);
    puts("PASS every highlighted defense tick, late presses and heavy bag targets");
}

static void training(void)
{
    start();
    click(HOME,3);
    for (int i=0;i<KB_DRILLS;i++) {
        key('d');
        perfect_run(i);
        assert(!g.save.tour.warmup);
        int high=g.gym.score;
        click(EVALUATION,0);
        press(OK);
        press(i==ROPE?UP:ART);
        if (i==ROPE) assert(g.gym.rating==EARLY && g.gym.jump);
        if (i==SPEED || i==HEAVY) assert(g.gym.rating==WRONG);
        idle(KB_DRILL_TICKS-1);
        assert(g.screen==EVALUATION && !g.gym.score && g.gym.misses);
        assert(g.save.high[i]==high && g.best_before==high);
        click(EVALUATION,1);
    }
    click(GYM,SPEED);
    press(OK);
    idle(g.gym.period/2+kb_window(&g.gym)+1);
    press(HAND);
    assert(g.gym.rating==LATE && g.gym.attempted);
    press(HAND);
    assert(g.gym.misses==1 && g.gym.hits==0);
    puts("PASS four gym gold medals, counters, missed beats, restarts, pause and personal bests");
}

static void school_timing(void)
{
    start();
    click(HOME,3);
    click(GYM,SCHOOL);
    for (int id=0;id<KF_COUNT;++id) {
        g.fighter[0]=id;
        for (int gap=KB_GAP;gap<=320;++gap) {
            kb_lesson_start(&g,0);
            g.match.p[1].x=g.match.p[0].x+gap;
            bool ready=kb_jab_in_range(&g);
            press(HAND);
            idle(8);
            assert(ready==(g.school.praise>0));
            assert(ready==(g.school.miss==0));
        }
    }
    int possible=0;
    for (int tick=37;tick<80;++tick) {
        kb_lesson_start(&g,6);
        idle(tick);
        bool cue=kb_slip_cue(&g);
        press(UP);
        idle(80-tick);
        assert(cue==g.school.slipped);
        possible+=cue;
    }
    assert(possible==28);
    kb_lesson_start(&g,5);
    idle(13);
    press(PAUSE);
    click(PAUSED,1);
    assert(g.screen==ARENA && g.school.index==5 && g.match.phase_time==0);
    press(PAUSE);
    click(PAUSED,3);
    click(GYM,SCHOOL);
    assert(g.screen==ARENA && g.school.index==5);
    puts("PASS every jab distance, coach slip window, restart and session progress");
}

static void school(void)
{
    start();
    click(HOME,3);
    for (int id=0;id<KF_COUNT;id++) {
        assert(g.screen==GYM && g.choice==SCHOOL && g.fighter[0]==id);
        press(OK);
        assert(g.mode==PRACTICE && g.match.spar && g.ranges && g.fighter[1]!=id);
        /* Verify that standing still out of range cannot earn a star. */
        press(HAND);
        idle(36);
        assert(!g.school.index && !g.school.praise);
        for (int i=0;i<KB_CLASSES;i++) {
            press(RESET);
            assert(g.school.index==i);
            for (int t=0;t<150 && !g.school.praise;t++) {
                unsigned held=0,tap=0;
                switch (i) {
                case 0: if (t<34) held=RIGHT; else if (t==34) tap=HAND; break;
                case 1: if (!t) tap=HAND; else if (t==10) tap=FOOT; break;
                case 2: if (!t) { held=DOWN; tap=HAND; } break;
                case 3: if (!t) { held=UP; tap=ART; } break;
                case 4: held=GUARD; break;
                case 5: held=GUARD|DOWN; break;
                case 6: if (t==70) tap=UP; else if (g.school.slipped) tap=HAND; break;
                case 7: if (!t) { held=GUARD; tap=ART; } break;
                }
                kb_update(&g,(kf_keys){held,tap},(kf_keys){0});
            }
            assert(g.school.praise);
            idle(g.school.praise);
            assert(g.school.index==i+1 && !g.dirty);
        }
        press(OK);
        press(RIGHT);
    }
    puts("PASS all eight interactive lessons with every boxer using normal sparring inputs");
}

/* Give the last round to one corner and let the game judge and advance. */
static void score(int side)
{
    assert(g.screen==ARENA);
    g.match.phase=LIVE;
    g.match.rounds=1;
    g.match.remaining=1;
    if (side>=0) {
        kb_stats *s=&g.match.cards[0].stats[side];
        s->landed=s->thrown=3;
        s->damage=90;
    }
    press(0);
    assert(g.match.verdict==DECISION && g.match.winner==side);
    idle(109);
    assert(g.screen==CARD);
}

static void bell(void)
{
    static const int levels[3][KB_PATH]={
        {0,0,0,0,0,0},{0,0,1,1,1,KB_TITLE},{1,1,2,2,2,2}
    };
    for (int i=0;i<3;i++) for (int j=0;j<KB_PATH;j++) {
        start();
        g.save.setting[LEVEL]=i;
        kb_book(&g,1);
        g.save.tour.leg=j;
        click(CAMP,2);
        g.save.setting[LEVEL]=(i+1)%3;
        click(HOME,0);
        assert(g.screen==RESUME && kb_difficulty(&g)==levels[i][j]);
        click(RESUME,0);
        assert(kb_difficulty(&g)==levels[i][j]);
        click(CAMP,0);
        assert(g.match.level==levels[i][j]);
    }

    start();
    kb_book(&g,0);
    click(CAMP,0);
    press(PAUSE);
    click(PAUSED,1);
    assert(!g.pending_loss && !g.save.losses && g.match.phase==INTRO);
    press(OK);
    assert(g.pending_loss && g.save.losses==1 && g.match.phase==LIVE);
    press(PAUSE);
    click(PAUSED,1);
    assert(g.save.losses==1 && !g.pending_loss);
    idle(86);
    assert(g.pending_loss && g.save.losses==2);
    press(PAUSE);
    click(PAUSED,3);
    assert(g.screen==HOME && !g.pending_loss && g.save.losses==2 && g.save.active);
    click(HOME,0);
    click(RESUME,0);
    for (int side=-1;side<=1;side++) {
        click(CAMP,0);
        press(OK);
        assert(g.pending_loss && g.save.losses==3);
        score(side);
        assert(!g.pending_loss && g.save.losses==2u+(side==1));
        for (int i=0;i<60;++i) press(i%2?HAND:FOOT);
        assert(g.screen==CARD);
        press(OK);
    }
    assert(g.save.wins==1 && g.save.draws==1 && g.save.losses==3);
    assert(g.save.tour.leg==1);
    puts("PASS saved level and title step, bell forfeits, final scores and button carryover");
}

static void championship(void)
{
    start();
    for (int id=0;id<KF_COUNT;id++) {
        click(HOME,0);
        click(PICK,id);
        const kb_tour *t=&g.save.tour;
        assert(g.screen==CAMP && t->hero==id && g.save.active);
        unsigned used=1u<<id;
        for (int i=0;i<KB_PATH;i++) {
            unsigned rival=(unsigned)t->rivals[i];
            assert(rival<KF_COUNT && !(used&(1u<<rival)));
            assert((rival%5==4)==(i>=3));
            used|=1u<<rival;
        }
        assert(t->rivals[KB_PATH-1]==kb_final(id));
        if (!id) {
            click(CAMP,1);
            assert(g.camp_gym && kb_items(&g)==KB_DRILLS);
            perfect_run(HEAVY);
            click(EVALUATION,2);
            assert(g.screen==CAMP && t->warmup==3);
            click(CAMP,0);
            assert(g.match.p[0].power==KB_POWER);
            score(1);
            click(CARD,0);
            assert(!t->leg && g.save.losses==1 && t->warmup==3);
            click(CAMP,0);
            score(-1);
            click(CARD,0);
            assert(!t->leg && g.save.draws==1 && t->warmup==3);
            click(CAMP,2);
            click(HOME,0);
            click(RESUME,1);
            press(BACK);
            click(RESUME,0);
        }
        for (int leg=0;leg<KB_PATH;leg++) {
            assert(g.screen==CAMP && t->leg==leg && g.save.active);
            assert(g.fighter[1]==t->rivals[leg] && g.venue==kb_circuit_stage(leg));
            click(CAMP,0);
            assert(g.match.rounds==3 && g.match.seconds==30);
            score(0);
            assert(!t->warmup && g.save.wins==(unsigned)(id*KB_PATH+leg+1));
            click(CARD,0);
        }
        assert(g.screen==ENDING && g.champion && !g.save.active);
        assert(g.save.clears==((1u<<(id+1))-1));
        press(OK);
    }
    click(HOME,5);
    for (int i=0;i<KF_COUNT;i++) {
        click(RECORDS,i);
        assert(g.screen==TROPHY && g.choice==i);
        press(OK);
        assert(g.screen==RECORDS && g.choice==i);
    }
    press(BACK);
    g.dirty=false;
    click(HOME,2);
    click(PICK,1);
    click(PICK,3);
    click(SETUP,0);
    press(OK);
    g.match.remaining=1;
    press(0);
    idle(24);
    for (int i=0;i<2;i++) {
        kb_rect r=kb_treatment(i,i?PLAN:WATER);
        in.mouse_x=r.x+12;
        in.mouse_y=r.y+12;
        in.mouse_click=true;
        kb_input(&in,&g);
    }
    assert(g.match.round==1 && g.match.phase==INTRO);
    assert(g.match.p[0].boost==WATER+1 && g.match.p[1].boost==PLAN+1);
    kb_fight(&g);
    score(1);
    assert(!g.dirty && g.save.losses==1);
    click(CARD,0);
    score(-1);
    click(CARD,1);
    assert(g.screen==PICK && g.side==0 && !g.dirty);
    puts("PASS all 20 championship paths, camp bonus, retries, endings, unranked local rematches");
}


static void highlight(void)
{
    start();
    click(HOME,2);
    click(PICK,7);
    click(PICK,15);
    click(SETUP,0);
    press(OK);
    idle(140);
    g.match.p[0].x=462;
    g.match.p[1].hp=1;
    press(FOOT);
    idle(40);
    assert(g.match.phase==COUNTING);
    idle(480);
    assert(g.screen==CARD && g.match.verdict==KNOCKOUT && g.match.winner==0);
    assert(g.replay.count==KB_BEFORE+KB_AFTER && !g.replay.tail);
    assert(g.replay.clip[KB_BEFORE-1].phase==LIVE && g.replay.clip[KB_BEFORE].phase==COUNTING);
    kb_match final=g.match;
    kb_save saved=g.save;
    key('d');
    key('v');
    assert(g.screen==REPLAY && kb_view(&g)->phase==LIVE && !g.replay.cursor);
    idle(30);
    assert(g.replay.cursor==15);
    key(KITTYKB_KEY_ENTER);
    idle(40);
    assert(g.replay.paused && g.replay.cursor==15);
    key(KITTYKB_KEY_LEFT);
    assert(g.replay.cursor==14);
    key('v');
    assert(!g.replay.paused && !g.replay.cursor);
    int falls=0;
    for (int i=0;i<320;i++) {
        press(0);
        falls+=(g.sounds&(1u<<DROP))!=0;
    }
    assert(falls==1 && g.replay.paused && g.replay.cursor==g.replay.count-1);
    key(KITTYKB_KEY_ESCAPE);
    assert(g.screen==CARD && g.choice==1 && kb_view(&g)==&g.match);
    assert(!memcmp(&final,&g.match,sizeof final) && !memcmp(&saved,&g.save,sizeof saved));
    click(CARD,0);
    assert(g.screen==ARENA && !g.replay.count);
    score(-1);
    key('v');
    assert(g.screen==CARD);
    puts("PASS slow motion replay, single frame steps, impact audio and frozen results");
}

static void saves(void)
{
    char dir[]="build/boxing/test-XXXXXX",base[4096],path[4096],subdir[4096];
    assert(mkdtemp(dir) && realpath(dir,base));
    kilixstate_store store={0};
    start();
    kb_load(&g,&store,base);
    assert(!g.save_error && store.initialized);
    assert(kilixstate_store_path(&store,path,sizeof path)==KILIXSTATE_OK);
    snprintf(subdir,sizeof subdir,"%s",store.directory_path);
    kb_book(&g,19);
    g.save.tour.warmup=2;
    g.save.tour.leg=3;
    g.save.tour.kos=2;
    g.save.setting[EFFECTS]=2;
    g.save.high[ROPE]=2740;
    g.save.trainee[ROPE]=17;
    g.save.wins=13;
    g.save.knockouts=7;
    g.save.clears=3;
    kb_save saved=g.save;
    /* Fail a real write even under a privileged test runner. */
    int fd=store.directory_fd;
    store.directory_fd=-1;
    assert(!kb_store(&g,&store) && g.save_error && g.dirty);
    store.directory_fd=fd;
    assert(kb_store(&g,&store) && !g.dirty && !g.save_error);
    kilixstate_store_close(&store);
    start();
    kb_load(&g,&store,base);
    assert(!g.save_error && g.save.active && g.save.wins==13 && g.save.knockouts==7);
    assert(g.save.high[ROPE]==2740 && g.save.trainee[ROPE]==17);
    assert(g.save.clears==3 && g.save.setting[EFFECTS]==2);
    click(HOME,0);
    click(RESUME,0);
    assert(g.screen==CAMP && g.fighter[0]==19 && g.fighter[1]==saved.tour.rivals[3]);
    assert(g.save.tour.kos==2 && g.save.tour.warmup==2);
    assert(!memcmp(g.save.tour.rivals,saved.tour.rivals,sizeof saved.tour.rivals));
    click(CAMP,0);
    press(OK);
    assert(g.pending_loss && kb_store(&g,&store));
    kilixstate_store_close(&store);
    start();
    kb_load(&g,&store,base);
    assert(!g.save_error && !g.pending_loss && g.save.losses==1 &&
           g.save.tour.leg==3 && g.save.tour.warmup==2);
    /* An intact checksum on an impossible tour must still fail on load. */
    g.save.tour.rivals[0]=19;
    g.dirty=true;
    assert(kb_store(&g,&store));
    kilixstate_store_close(&store);
    start();
    kb_load(&g,&store,base);
    assert(g.save_error && !store.initialized && !g.save.active && !g.save.wins);
    FILE *f=fopen(path,"wb");
    assert(f && fwrite("future",1,6,f)==6 && !fclose(f));
    start();
    kb_load(&g,&store,base);
    g.dirty=true;
    assert(g.save_error && !kb_store(&g,&store));
    char sentinel[8]={0};
    f=fopen(path,"rb");
    assert(f && fread(sentinel,1,7,f)==6 && !fclose(f) && !strcmp(sentinel,"future"));
    assert(!unlink(path) && !rmdir(subdir) && !rmdir(dir));
    puts("PASS saved records, settings, championship resume and invalid save preservation");
}

static int peak(kilix_game_audio *audio,int ticks)
{
    int high=0;
    while (ticks-->0) {
        int16_t frame[735*2];
        pcmmix_mix_block(&audio->mixer,frame,735);
        for (int j=0;j<735*2;j++) {
            int value=abs(frame[j]);
            if (value>high) high=value;
        }
    }
    assert(high<32767);
    return high;
}

static void mixer(void)
{
    kilix_game_audio audio={0};
    char error[256]={0};
    if (!kb_sound_init(&audio,"assets/boxing",true,error,sizeof error))
        fprintf(stderr,"offline mixer: %s\n",error);
    assert(audio.ready && audio.loaded_cues==KB_EFFECTS+KF_WORLDS+1 && audio.mixer_started);
    assert(pcmmix_sample_rate(&audio.mixer)==44100 && !peak(&audio,4));
    for (unsigned i=0;i<KB_EFFECTS;i++) {
        assert(kilix_game_audio_play(&audio,i,KILIX_GAME_AUDIO_BUS_SFX,1.f,1.f)>0);
        assert(peak(&audio,23)>500);
        (void)peak(&audio,180);
        assert(!peak(&audio,2));
    }
    start();
    kb_sound_step(&audio,&g);
    assert(audio.current_scene==KF_WORLDS && peak(&audio,20)>600);
    g.mode=EXHIBITION;
    for (int i=0;i<KF_WORLDS;i++) {
        g.venue=i;
        kb_fight(&g);
        kb_sound_step(&audio,&g);
        assert(audio.current_scene==(unsigned)i && peak(&audio,20)>600);
    }
    float live=kilix_game_audio_bus_gain(&audio,KILIX_GAME_AUDIO_BUS_MUSIC);
    press(PAUSE);
    kb_sound_step(&audio,&g);
    assert(audio.current_scene==KF_WORLDS-1);
    assert(kilix_game_audio_bus_gain(&audio,KILIX_GAME_AUDIO_BUS_MUSIC)<live);
    g.save.setting[MUSIC]=g.save.setting[EFFECTS]=0;
    g.sounds=1u<<ROUND_BELL;
    kb_sound_step(&audio,&g);
    (void)peak(&audio,20);
    assert(!peak(&audio,20));
    kilix_game_audio_shutdown(&audio);
    assert(!audio.ready);
    puts("PASS all 28 effects, five music scenes, pause volume and mute with offline stereo mixer");
}

static void graphics(void)
{
    kf_paint v={0};
    assert(kb_paint_init(&v,"assets/boxing"));
    for (int i=0;i<KC_MAX_ART;i++) {
        if (i>=KF_COUNT && i<KC_EXTRA) continue;
        unsigned n=i==KC_EXTRA?2u:4u;
        for (unsigned cell=0;cell<n*n;cell++) {
            kilix_asset_region r=kilix_asset_atlas_cell(v.art+i,cell%n,cell/n);
            assert(r.pixels && r.width==304 && r.height==240);
            int area=0;
            for (unsigned y=0;y<r.height;y++) {
                const uint8_t *row=r.pixels+(size_t)y*r.stride;
                for (unsigned x=0;x<r.width;x++) {
                    if (row[4*x+3]<96) continue;
                    assert(x && x+1<r.width && y && y+1<r.height);
                    area++;
                }
            }
            assert(area>1800);
        }
    }
    for (int i=0;i<KF_COUNT;i++) {
        int h=kb_height(i);
        for (int j=STRAIGHT;j<SPECIAL;j++) {
            kb_point point=kb_glove(&v,i,kb_shots[j].pose,h);
            assert(point.x>0 && point.x<h && point.y<0 && point.y> -h*11/10);
        }
    }
    kf_paint_free(&v);
    puts("PASS 640 boxing poses, contact positions and four pieces of gym equipment");
}

int main(void)
{
    controls();
    sparring();
    defense_windows();
    training();
    school_timing();
    school();
    bell();
    championship();
    highlight();
    saves();
    mixer();
    graphics();
    return 0;
}
