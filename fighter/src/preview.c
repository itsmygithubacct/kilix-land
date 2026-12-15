#include "preview.h"
#include <stdio.h>

static bool snapshot(kf_paint *v,const kf_arcade *a,const char *directory,const char *name)
{
    char path[4096];
    int n=snprintf(path,sizeof path,"%s/%s.ppm",directory,name);
    if (n<0 || (size_t)n>=sizeof path) return false;
    kf_draw(v,a);
    if (sr_write_ppm(&v->canvas,path)) return true;
    fprintf(stderr,"cannot write %s\n",path);
    return false;
}

static void press(kf_arcade *a,unsigned bit)
{
    const kf_keys keys[]={{bit,bit},{0}};
    kf_step(a,keys);
}

bool kf_preview(kf_paint *v,const char *directory)
{
    kf_arcade a;
    kf_init(&a,KF_DEFAULT_SEED);
#define SAVE(name) do { if (!snapshot(v,&a,directory,name)) return false; } while(0)
    SAVE("title");
    press(&a,OK);
    SAVE("select");
    press(&a,BACK);
    press(&a,DOWN);
    press(&a,OK);
    press(&a,OK);
    press(&a,RIGHT);
    SAVE("opponent");
    press(&a,OK);
    press(&a,RIGHT);
    SAVE("stages");
    press(&a,OK);
    for (int i=0;i<50;++i) press(&a,0);
    SAVE("faceoff");
    press(&a,OK);
    for (int i=0;i<41;++i) press(&a,0);
    SAVE("intro");
    press(&a,PAUSE);
    SAVE("pause");
    press(&a,DOWN);
    press(&a,OK);
    SAVE("controls");
    press(&a,RIGHT);
    SAVE("moves");
    press(&a,RIGHT);
    SAVE("combos");
    press(&a,BACK);
    press(&a,DOWN);
    press(&a,DOWN);
    press(&a,OK);
    SAVE("options");
    press(&a,BACK);
    press(&a,BACK);

    static const char *const stages[]={"hearthmarket","nullmarket","emberlight","mapleloop"};
    static const int pairs[][2]={{0,4},{5,9},{10,11},{15,19}};
    for (int j=0;j<KF_WORLDS;++j) {
        kf_start(&a,LOCAL,pairs[j][0],pairs[j][1],j);
        press(&a,OK);
        bool action=false,finish=false;
        for (int tick=0;tick<60*360 && a.screen==ARENA;++tick) {
            kf_bout *b=&a.bout;
            kf_keys keys[2];
            for (int i=0;i<2;++i) keys[i]=kf_cpu_input(b,i,2);
            kf_step(&a,keys);
            if (!action && b->phase==LIVE && b->phase_tick>120 &&
                (b->sounds&((1u<<S_HEAVY)|(1u<<S_HIT)))) {
                SAVE(stages[j]);
                action=true;
            }
            if (j==0 && !finish && b->phase==FINISH && b->phase_tick==25) {
                SAVE("finish");
                finish=true;
            }
        }
        if (!action || a.screen!=RESULTS) return false;
        if (j==0) SAVE("result");
    }

    kf_start(&a,TRAINING,2,14,2);
    press(&a,BOXES);
    press(&a,MODE);
    press(&a,ART);
    for (int i=0;i<47;++i) press(&a,0);
    SAVE("training");
    kf_demo(&a);
    for (int i=0;i<220;++i) press(&a,0);
    SAVE("demo");
    press(&a,OK);
    a.cursor=RECORDS_ITEM;
    press(&a,OK);
    SAVE("records");
#undef SAVE
    printf("PASS Kilix Fighter previews in %s\n",directory);
    return true;
}

bool kf_headless(kf_paint *v,int frames)
{
    kf_arcade a;
    kf_init(&a,KF_DEFAULT_SEED);
    int hits=0,rounds=0;
    uint32_t checksum=2166136261u;
    for(int i=0;i<frames;++i) {
        if (a.screen==TITLE) kf_demo(&a);
        press(&a,0);
        if (a.sounds&((1u<<S_HIT)|(1u<<S_HEAVY))) ++hits;
        if (a.sounds&(1u<<S_KO)) ++rounds;
        if (i%120==0 || i==frames-1) {
            kf_draw(v,&a);
            for(int j=0;j<KF_W*KF_H;j+=113)
                checksum=(checksum^v->canvas.px[j])*16777619u;
        }
    }
    printf("Kilix Fighter | %d ticks | %d hits | %d rounds | %08x\n",
           frames,hits,rounds,checksum);
    return !a.quit && (frames<1800 || hits>0);
}
