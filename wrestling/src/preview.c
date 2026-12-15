#include "draw.h"

#include <stdio.h>

static bool snapshot(kf_paint *v,const kw_game *g,const char *dir,const char *name)
{
    char path[4096];
    int n=snprintf(path,sizeof path,"%s/%s.ppm",dir,name);
    if (n<0 || (size_t)n>=sizeof path) return false;
    kw_draw(v,g);
    if (sr_write_ppm(&v->canvas,path)) return true;
    fprintf(stderr,"Cannot write %s\n",path);
    return false;
}

static void press(kw_game *g,unsigned key)
{
    kw_step(g,(kf_keys[2]){{key,key},{0}});
}

static void fight(kw_game *g)
{
    kf_keys inputs[]={kw_cpu(&g->match,0,1),kw_cpu(&g->match,1,1)};
    kw_step(g,inputs);
}

bool kw_preview(kf_paint *v,const char *directory)
{
    kw_game game,*g=&game;
    kw_init(g,KW_SEED);
#define SAVE(name) do { if (!snapshot(v,g,directory,name)) return false; } while (0)
    SAVE("title");
    press(g,OK);
    SAVE("select");
    press(g,BACK);
    press(g,DOWN);
    press(g,OK);
    press(g,OK);
    press(g,DOWN);
    SAVE("opponent");
    press(g,OK);
    press(g,DOWN);
    press(g,RIGHT);
    SAVE("venue");
    press(g,OK);
    for (int i=0;i<50;++i) press(g,0);
    SAVE("faceoff");
    press(g,OK);
    press(g,0);
    SAVE("intro");
    press(g,PAUSE);
    SAVE("pause");
    press(g,HELP);
    SAVE("controls");
    press(g,RIGHT);
    SAVE("throws");
    press(g,RIGHT);
    SAVE("pinning");
    press(g,RIGHT);
    SAVE("submission");
    press(g,RIGHT);
    SAVE("rules");
    press(g,BACK);
    press(g,DOWN);
    press(g,DOWN);
    press(g,OK);
    SAVE("options");

    bool lock=false,cover=false,defense=false,lift=false,finish=false;
    for (int stage=0;stage<KW_STAGES;++stage) {
        kw_start(g,LOCAL,5*stage,5*stage+4,stage);
        press(g,OK);
        bool action=false;
        for (int tick=0;tick<60*180 && g->screen==RING;++tick) {
            fight(g);
            const kw_match *m=&g->match;
            const kw_link *l=&m->pair;
            if (m->phase==LIVE && m->phase_tick==3 && stage==0) SAVE("bell");
            if (m->phase==LIVE && m->phase_tick==57 && stage==0) SAVE("approach");
            if (!lock && l->kind==CLINCH && l->age>=7) { SAVE("grapple"); lock=true; }
            if (!defense && kw_can_reverse(l)) { SAVE("reversal"); defense=true; }
            if (!cover && l->kind==COVER && l->count==1 && l->age>=55) {
                SAVE("pin"); cover=true;
            }
            if (l->kind==TOSS && l->age==l->duration/2) {
                if (!lift && l->move!=FINISHER) { SAVE("lift"); lift=true; }
                if (!action) { SAVE(venue_ids[stage]); action=true; }
            }
            if (m->phase==VERDICT && m->phase_tick==81 && !finish) {
                SAVE("victory"); finish=true;
            }
        }
        if (g->screen!=RESULT) return false;
        if (!action) SAVE(venue_ids[stage]);
        if (!stage) SAVE("result");
    }
    if (!cover || !lift || !finish || !lock || !defense) return false;
    kw_start(g,PRACTICE,3,10,2);
    press(g,BOXES);
    press(g,MODE);
    for (int i=0;i<20;++i) kw_step(g,(kf_keys[2]){{RIGHT|UP,0},{0}});
    SAVE("practice");
    kw_start(g,PRACTICE,0,4,2);
    for (int i=0;i<50;++i) kw_step(g,(kf_keys[2]){{RIGHT,0},{0}});
    press(g,ART);
    for (int i=0;i<190 && g->match.p[1].state!=DOWNED;++i) press(g,0);
    press(g,ART);
    for (int i=0;i<75 && g->match.pair.kind!=SUBMISSION;++i) press(g,0);
    if (g->match.pair.kind!=SUBMISSION) return false;
    press(g,g->match.pair.arrow);
    for (int i=0;i<COUNT_TICKS+6;++i) press(g,0);
    SAVE("lock");
    press(g,g->match.pair.arrow);
    for (int i=0;i<14;++i) press(g,0);
    SAVE("pressure");
    kw_demo(g);
    for (int i=0;i<197;++i) press(g,0);
    SAVE("demo");
    press(g,OK);
    /* An actual campaign with the first seat driven by the local CPU.
     * Keep all results, including retries, for the trophy room. */
    g->save.setting[SKILL]=0;
    kw_start(g,TOUR,0,0,0);
    for (int bout=0;bout<20;++bout) {
        press(g,OK);
        for (int i=0;i<9000 && g->screen==RING;++i)
            kw_step(g,(kf_keys[2]){kw_cpu(&g->match,0,2),{0}});
        if (g->screen!=RESULT) return false;
        if (kw_champion(g)) break;
        if (!bout) {
            press(g,BACK);
            g->cursor=TOUR;
            press(g,OK);
            SAVE("resume");
        }
        press(g,OK);
    }
    if (!kw_champion(g)) return false;
    for (int i=0;i<100;++i) press(g,0);
    SAVE("champion");
    press(g,BACK);
    g->cursor=SHOWCASE;
    press(g,OK);
    SAVE("records");
    kw_start(g,PRACTICE,0,4,2);
    press(g,OK);
    for (int i=0;i<160 && !kw_kick_window(&g->match.pair);++i) press(g,0);
    if (!kw_kick_window(&g->match.pair)) return false;
    SAVE("escape-coach");
    press(g,HAND);
    for (int i=0;i<210 && !kw_can_reverse(&g->match.pair);++i) press(g,0);
    if (!kw_can_reverse(&g->match.pair)) return false;
    g->layout[0]=KF_PAD;
    SAVE("reversal-coach");
#undef SAVE
    printf("PASS Kilix Wrestling previews in %s\n",directory);
    return true;
}

bool kw_headless(kf_paint *v,int ticks)
{
    kw_game g;
    kw_init(&g,KW_SEED);
    unsigned checksum=2166136261u;
    int pins=0,throws=0,kicks=0,submissions=0;
    for (int i=0;i<ticks;++i) {
        if (g.screen==TITLE) kw_demo(&g);
        press(&g,0);
        if (g.match.pair.kind==TOSS && !g.match.pair.age) ++throws;
        if (g.match.phase==VERDICT && !g.match.phase_tick && g.match.reason==PINFALL) ++pins;
        if (g.match.phase==VERDICT && !g.match.phase_tick && g.match.reason==TAP_OUT) ++submissions;
        if (g.sounds&(1u<<ESCAPE)) ++kicks;
        if (i%120==0 || i==ticks-1) {
            kw_draw(v,&g);
            for (int j=0;j<KF_W*KF_H;j+=113)
                checksum=(checksum^v->canvas.px[j])*16777619u;
        }
    }
    printf("Kilix Wrestling | %d ticks | throws %d | escapes %d | pins %d | tap outs %d | %08x\n",
           ticks,throws,kicks,pins,submissions,checksum);
    return !g.quit && (ticks<6000 || pins+submissions>0);
}
