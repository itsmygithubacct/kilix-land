/* Deterministic simulation report. Repeats sweep all 400 ordered matchups,
 * including mirrors. Optional arguments set CPU skill per side. */
#include "mat.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int setting(const char *s,int low,int high)
{
    char *end;
    long n=strtol(s,&end,10);
    if (!*s || *end || n<low || n>high) exit(2);
    return (int)n;
}

static void series(kw_rules rule)
{
    int falls=0;
    for (int a=0;a<KF_COUNT;++a) for (int b=0;b<KF_COUNT;++b) {
        kw_match m;
        int seconds=60*(1+(a+b)%3);
        uint32_t seed=123u+(unsigned)a*293u+(unsigned)b*31u+(unsigned)rule*53u;
        kw_init_match(&m,a,b,(a+b)%KW_STAGES,rule,seconds,false,seed);
        for (int tick=0;tick<50000 && m.phase!=COMPLETE;++tick) {
            int previous=m.remaining;
            kf_keys keys[2]={kw_cpu(&m,0,1),kw_cpu(&m,1,1)};
            kw_step_match(&m,keys);
            assert(m.remaining>=0 && m.remaining<=seconds*KF_HZ);
            if (rule==IRON) assert(m.remaining<=previous);
            if (m.phase==INTRO && rule==BEST_OF_THREE)
                assert(m.remaining==seconds*KF_HZ);
        }
        assert(m.phase==COMPLETE && !m.next_fall);
        int diff=m.scores[0]-m.scores[1];
        assert(m.winner==(diff==0?-1:diff<0));
        if (rule==BEST_OF_THREE) {
            assert(m.winner>=0 && m.scores[m.winner]==2);
            assert(m.fall>=m.scores[0]+m.scores[1]);
        } else {
            assert(!m.remaining && m.reason==(diff?POINTS:DRAW));
            for (int i=0;i<2;++i)
                assert(m.scores[i]==m.p[i].pins+m.p[i].submissions);
        }
        falls+=m.scores[0]+m.scores[1];
    }
    printf("PASS %s across %d pairings, %d falls on 60, 120 and 180 second clocks\n",
           rules[rule],KF_COUNT*KF_COUNT,falls);
}

/* Walk into a grapple, slam and pin. Vary the defensive timing just
 * enough to catch overly narrow prompts and predictable AI responses. */
static kf_keys repeater(const kw_match *m,int jitter)
{
    if (m->phase!=LIVE || m->freeze) return (kf_keys){0};
    const kw_fighter *p=m->p,*q=m->p+1;
    const kw_link *l=&m->pair;
    if (l->kind==CLINCH && !l->owner && l->age==8) return (kf_keys){0,FOOT};
    if (l->kind==COVER && l->owner && l->age%COUNT_TICKS==l->target+jitter)
        return (kf_keys){0,HAND};
    if (l->kind==WINDUP && l->owner && l->age==l->duration-5+jitter)
        return (kf_keys){0,GUARD};
    if (l->kind==SUBMISSION && l->age%COUNT_TICKS==22) return (kf_keys){0,l->arrow};
    if (l->kind!=SEPARATE || !kw_ready(p)) return (kf_keys){0};
    if (kw_can_cover(p,q)) return (kf_keys){kw_on_ropes(q)?DOWN:0,FOOT};
    if (!q->invulnerable && q->state!=RISING && q->state!=FALLING &&
        kw_reach(p,q,110,29)) return (kf_keys){0,FOOT};
    int dx=q->pos.x-p->pos.x,dy=q->pos.y-p->pos.y;
    unsigned x=abs(dx)>80*U?(dx>0?RIGHT:LEFT):0;
    unsigned y=abs(dy)>12*U?(dy>0?DOWN:UP):0;
    return (kf_keys){x|y,0};
}

static void learning_curve(void)
{
    enum { N=200 };
    int wins[3]={0},first=99999;
    for (int d=-1;d<=2;++d) for (int t=0;t<N;++t) {
        kw_match m;
        kw_init_match(&m,t%KF_COUNT,(t*7+t/KF_COUNT)%KF_COUNT,0,STANDARD,120,
                      false,718u+(unsigned)t*121u);
        int live=0,jitter=0;
        uint32_t random=(unsigned)t*7341u+31u;
        for (int frame=0;frame<10000 && m.phase!=VERDICT;++frame) {
            if (m.phase==LIVE) ++live;
            if ((m.pair.kind==COVER && m.pair.age%COUNT_TICKS==0) ||
                (m.pair.kind==WINDUP && !m.pair.age))
                jitter=(int)(kf_random(&random)%25u)-12;
            kf_keys human=d<0?(kf_keys){0}:repeater(&m,jitter);
            kf_keys cpu=kw_cpu(&m,1,d<0?0:d);
            kw_step_match(&m,(kf_keys[2]){human,cpu});
            if (d<0 && m.pair.kind==COVER) assert(m.pair.window>=9);
        }
        assert(m.phase==VERDICT);
        if (d<0) {
            assert(m.winner==1);
            if (live<first) first=live;
        } else wins[d]+=m.winner==0;
    }
    printf("Slam only wins %d/%d/%d of %d, earliest Rookie loss %.1fs\n",
           wins[0],wins[1],wins[2],N,(double)first/(double)KF_HZ);
    assert(first>=10*KF_HZ);
    assert(wins[0]>wins[1] && wins[1]>wins[2]);
    assert(wins[0]>N*8/10 && wins[0]<N && wins[1]<N*9/10 && wins[2]<N*2/3);
}

int main(int argc,char **argv)
{
    if (argc==2 && !strcmp(argv[1],"--series")) {
        learning_curve();
        series(BEST_OF_THREE);
        series(IRON);
        return 0;
    }
    int repeats=argc>1?setting(argv[1],1,500):1;
    int d1=argc>2?setting(argv[2],0,2):1;
    int d2=argc>3?setting(argv[3],0,2):d1;
    int sets=0,left=0,timed=0,draws=0,throws=0,dives=0,rev=0,specials=0,escapes=0;
    int worst=0,submissions=0;
    long long frames=0;
    int wins[KF_COUNT]={0};
    for (int r=0;r<repeats;++r) for (int a=0;a<KF_COUNT;++a)
        for (int b=0;b<KF_COUNT;++b) {
            kw_match m;
            uint32_t seed=193u+(unsigned)r*5713u+(unsigned)a*371u+(unsigned)b*31u;
            kw_init_match(&m,a,b,(a+b)%KF_WORLDS,STANDARD,120,false,seed);
            int tick=0;
            for (;tick<8500 && m.phase!=COMPLETE;++tick) {
                kf_keys keys[2]={kw_cpu(&m,0,d1),kw_cpu(&m,1,d2)};
                kw_step_match(&m,keys);
                for (int i=0;i<2;++i) {
                    kw_fighter *p=&m.p[i];
                    assert(p->pos.x>=mat.min.x && p->pos.x<=mat.max.x);
                    assert(p->pos.y>=mat.min.y && p->pos.y<=mat.max.y);
                    assert(p->dir==1 || p->dir==-1);
                    assert(p->z>=0 && p->z<300);
                    assert(p->hp>=0 && p->hp<=kf_cast[p->id].life);
                    assert(p->pop>=0 && p->pop<=MAX_POP);
                }
            }
            assert(m.phase==COMPLETE);
            if (tick>worst) worst=tick;
            if (m.reason==TAP_OUT) ++submissions;
            else if (m.reason!=PINFALL) ++timed;
            if (m.winner<0) ++draws;
            else ++wins[m.p[m.winner].id];
            left+=m.winner==0;
            ++sets;
            frames+=tick;
            for (int i=0;i<2;++i) {
                kw_fighter *p=&m.p[i];
                throws+=p->throws;
                specials+=p->specials;
                escapes+=p->escapes;
                rev+=p->reversals;
                dives+=p->dives;
            }
        }
    printf("%d matches CPU %d/%d, P1 %.1f%%, mean %.1fs, max %.1fs, %d decisions, "
           "%d draws\n",sets,d1,d2,100.*left/sets,(double)frames/(60*sets),
           worst/60.,timed,draws);
    printf("%d throws, %d finishers, %d corner dives, %d reversals, %d escapes, %d tap outs\n",
           throws,specials,dives,rev,escapes,submissions);
    for (int i=0;i<KF_COUNT;++i)
        printf("%s %.1f%%%c",kf_cast[i].id,50.*wins[i]/(repeats*KF_COUNT),i%5==4?'\n':' ');
    assert(sets-timed>sets*95/100 && throws>sets && rev>0 && specials>0 && escapes>0);
    assert(submissions>0 && submissions<sets/2);
    return 0;
}
