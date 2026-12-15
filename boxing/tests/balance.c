#include "bout.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static void check_pair(int a,int b,int level,int seed,int tally[KF_COUNT][2],
                       int ends[4],int *drops,int *draw,int *time,int *side)
{
    kb_match m;
    kb_start(&m,a,b,3,30,(uint32_t)seed);
    int t=0;
    while (m.phase!=FINISHED && t<24000) {
        kf_keys k0=kb_cpu(&m,0,level),k1=kb_cpu(&m,1,level);
        kb_step(&m,k0,k1);
        assert(m.p[0].x>=KB_LOW && m.p[1].x<=KB_HIGH && m.p[1].x-m.p[0].x>=KB_GAP);
        for (int j=0;j<2;j++) {
            const kb_boxer *p=m.p+j;
            assert(p->hp>=0 && p->hp<=p->max_hp);
            assert(p->gas>=0 && p->gas<=KB_GAS);
            assert(p->power>=0 && p->power<=KB_POWER);
        }
        t++;
    }
    assert(m.phase==FINISHED);
    *time+=t;
    ends[m.verdict]++;
    *drops+=m.p[0].drops+m.p[1].drops;
    if (m.winner<0) ++*draw;
    else {
        *side+=m.winner==0;
        tally[m.p[m.winner].id][0]++;
        tally[m.p[1-m.winner].id][1]++;
    }
}

int main(int argc,char **argv)
{
    int repeats=argc>1?kf_clamp(atoi(argv[1]),1,100):1;
    int tally[KF_COUNT][2]={{0}},ends[4]={0},drops=0,draw=0,count=0,time=0,side=0;
    for (int r=0;r<repeats;r++)
        for (int i=0;i<KF_COUNT;i++)
            for (int j=0;j<KF_COUNT;j++) {
                int level=argc>2?kf_clamp(atoi(argv[2]),0,2):(i+j+r)%3;
                check_pair(i,j,level,9117+count*277,tally,ends,&drops,&draw,&time,&side);
                ++count;
            }
    if (repeats>1) for (int i=0;i<KF_COUNT;i++)
        printf("%16s  %4d W %4d L  %d%%\n",kf_cast[i].name,tally[i][0],tally[i][1],
            tally[i][0]*100/(2*repeats*KF_COUNT));
    printf("PASS %d boxing matches, %d KO, %d TKO, %d decisions, %d draws, %d downs, "
           "red wins %d%%, mean %ds\n",count,ends[KNOCKOUT],ends[STOPPAGE],ends[DECISION],
           draw,drops,side*100/count,time/(count*KF_HZ));
    assert(side>count*3/10 && side<count*7/10 && draw<count/5);
    return 0;
}
