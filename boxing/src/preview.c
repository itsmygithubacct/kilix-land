#include "draw.h"

#include <stdio.h>

static bool frame(kf_paint *v,const kb_game *g,const char *directory,const char *name)
{
    char path[4096];
    int n=snprintf(path,sizeof path,"%s/%s.ppm",directory,name);
    if (n<0 || (size_t)n>=sizeof path) return false;
    kb_draw(v,g);
    return sr_write_ppm(&v->canvas,path);
}

static void tap(kb_game *g,unsigned input)
{
    kb_update(g,(kf_keys){.tap=input},(kf_keys){0});
}

bool kb_preview(kf_paint *v,const char *directory)
{
    kb_game g;
    kb_init(&g,KB_SEED);
#define FRAME(name) do { if (!frame(v,&g,directory,name)) return false; } while (0)
    FRAME("title");
    tap(&g,OK);
    FRAME("select");
    tap(&g,OK);
    FRAME("camp");
    tap(&g,DOWN);
    tap(&g,OK);
    FRAME("gym");
    static const char *const drills[]={"heavy","speed","rope","defense"};
    for (int i=0;i<KB_DRILLS;i++) {
        kb_begin_drill(&g,(kb_lesson)i);
        tap(&g,OK);
        int show=i==DEFENSE?45:i==ROPE?273:289;
        for (int t=0;t<show;t++) {
            kb_gym *d=&g.gym;
            unsigned key=0;
            if (d->lesson==HEAVY && t%26==0) {
                const unsigned keys[]={0,HAND,FOOT,ART,DOWN|HAND,UP|ART};
                key=keys[d->chain[d->cursor]];
            } else if (d->tick==d->period/2) {
                const unsigned defense[]={GUARD,GUARD|DOWN,DOWN,UP};
                key=d->lesson==ROPE?UP:d->lesson==DEFENSE?defense[d->answer]:
                    d->beat%2?FOOT:HAND;
            } else if (d->counter==23) key=HAND;
            tap(&g,key);
        }
        FRAME(drills[i]);
        if (i==DEFENSE) {
            for (int t=0;t<12;++t) kb_update(&g,(kf_keys){GUARD,t?0:GUARD},(kf_keys){0});
            FRAME("defense-counter");
        }
    }
    while (g.screen==TRAIN) {
        const unsigned defense[]={GUARD,GUARD|DOWN,DOWN,UP};
        const kb_gym *d=&g.gym;
        tap(&g,d->tick==d->period/2?defense[d->answer]:d->counter==23?HAND:0);
    }
    FRAME("evaluation");
    tap(&g,BACK);
    tap(&g,BACK);
    tap(&g,BACK);
    tap(&g,OK);
    FRAME("resume");
    tap(&g,BACK);
    tap(&g,DOWN);
    tap(&g,OK);
    tap(&g,OK);
    FRAME("select-blue");
    tap(&g,OK);
    FRAME("setup");
    g.mode=LOCAL;
    g.fighter[1]=5;
    static const char *const stages[]={"switchyard","pier","sunspire","orbit"};
    for (int i=0;i<KF_WORLDS;i++) {
        g.fighter[0]=i==0?0:i==1?6:i==2?12:0;
        g.fighter[1]=i==0?5:i==1?9:i==2?14:4;
        g.venue=i;
        kb_fight(&g);
        if (i==0) FRAME("intro");
        tap(&g,OK);
        for (int t=0;t<23;t++) kb_update(&g,(kf_keys){RIGHT,0},(kf_keys){LEFT,0});
        if (i!=0) {
            tap(&g,i==1?FOOT:i==2?DOWN|HAND:HAND);
            for (int t=0;t<40 && !g.match.p[0].connected;t++) tap(&g,0);
            tap(&g,0);
        }
        FRAME(stages[i]);
    }
    tap(&g,PAUSE);
    FRAME("pause");
    tap(&g,PAUSE);
    FRAME("resume-timer");
    tap(&g,OK);
    g.match.p[1].hp=1;
    for (int i=0;i<70 && g.match.phase==LIVE;i++) tap(&g,i%10?0:FOOT);
    for (int i=0;i<45;i++)
        kb_update(&g,(kf_keys){0},(kf_keys){0,i==17?HAND:0});
    FRAME("count");
    for (int i=0;i<490;i++) tap(&g,0);
    FRAME("scorecard");
    tap(&g,BOXES);
    while (g.replay.cursor<g.replay.count-22) tap(&g,0);
    FRAME("replay");
    tap(&g,BACK);
    kb_fight(&g);
    tap(&g,OK);
    g.match.p[0].power=KB_POWER;
    for (int t=0;t<34;t++) kb_update(&g,(kf_keys){RIGHT,0},(kf_keys){LEFT,0});
    tap(&g,GUARD|ART);
    for (int t=0;t<20;t++) tap(&g,0);
    FRAME("signature");
    g.match.remaining=1;
    while (g.match.phase==LIVE) tap(&g,0);
    FRAME("corner");
    g.layout[0]=KF_PAD;
    g.match.choice[0]=WATER;
    g.match.choice[1]=PLAN;
    FRAME("corner-alternate");
    g.layout[0]=KF_DEFAULT;
    g.mode=PRACTICE;
    g.lesson=SPARRING;
    g.ranges=true;
    kb_fight(&g);
    FRAME("sparring");
    kb_open(&g,GYM,SCHOOL);
    FRAME("training");
    tap(&g,OK);
    FRAME("school");
    tap(&g,HAND);
    for (int t=0;t<21;++t) tap(&g,0);
    FRAME("school-miss");
    for (int t=0;t<42 && !kb_jab_in_range(&g);++t)
        kb_update(&g,(kf_keys){RIGHT,0},(kf_keys){0});
    FRAME("school-ready");
    kb_lesson_start(&g,6);
    for (int t=0;t<66;t++) tap(&g,0);
    FRAME("coach");
    kb_lesson_start(&g,7);
    tap(&g,GUARD|ART);
    for (int t=0;t<84;t++) tap(&g,0);
    FRAME("graduate");
    kb_lesson_start(&g,6);
    g.layout[0]=KF_PAD;
    for (int t=0;t<66;++t) tap(&g,0);
    FRAME("coach-pad");
    g.layout[0]=KF_DEFAULT;
    kb_open(&g,OPTIONS,0);
    FRAME("options");
    kb_open(&g,GUIDE,0);
    for (int i=0;i<KB_PAGES;i++) {
        char page[16];
        snprintf(page,sizeof page,"guide-%d",i+1);
        g.page=i;
        FRAME(page);
    }
    kb_open(&g,RECORDS,0);
    FRAME("records");
    g.save.clears=1;
    tap(&g,OK);
    FRAME("collection");
    kb_open(&g,ENDING,0);
    FRAME("champion");
    kb_book(&g,0);
    g.save.tour.leg=KB_PATH-1;
    g.save.tour.warmup=3;
    kb_open(&g,RESUME,0);
    FRAME("resume-final");
    tap(&g,OK);
    FRAME("camp-final");
#undef FRAME
    printf("PASS Kilix Boxing previews in %s\n",directory);
    return true;
}

bool kb_headless(kf_paint *v,int ticks)
{
    kb_game g;
    kb_init(&g,KB_SEED);
    unsigned hash=2166136261u;
    int hits=0,drops=0,decisions=0;
    for (int t=0;t<ticks;t++) {
        if (g.screen==HOME) kb_demo(&g);
        tap(&g,0);
        if (g.sounds&((1u<<LIGHT_HIT)|(1u<<HEAVY_HIT)|(1u<<BODY_HIT))) ++hits;
        if (g.sounds&(1u<<DROP)) ++drops;
        if (g.screen==ARENA && g.match.verdict==DECISION) ++decisions;
        if (t%120==0 || t==ticks-1) {
            kb_draw(v,&g);
            for (int j=0;j<KF_W*KF_H;j+=113) hash=(hash^v->canvas.px[j])*16777619u;
        }
    }
    printf("Kilix Boxing | %d ticks | hits %d | falls %d | decisions %d | %08x\n",
           ticks,hits,drops,decisions,hash);
    return !g.dirty && !g.quit && (ticks<900 || hits>0);
}
