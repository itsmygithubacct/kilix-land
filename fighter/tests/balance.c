/* Deterministic round-robin tuning tool. This is a report, not a
 * requirement that every matchup or human play style win half the time. */
#include "fight.h"
#include <stdio.h>
#include <stdlib.h>

static int setting(const char *s,int low,int high)
{
    char *end;
    long n=strtol(s,&end,10);
    if (!*s || *end || n<low || n>high) {
        fprintf(stderr,"expected a number from %d to %d\n",low,high);
        exit(2);
    }
    return (int)n;
}

int main(int argc,char **argv)
{
    int repeats=argc>1?setting(argv[1],1,1000):24;
    int d1=argc>2?setting(argv[2],0,2):1;
    int d2=argc>3?setting(argv[3],0,2):d1;
    int sets=0,left=0,timed=0,rounds=0,draws=0;
    long long frames=0;
    int wins[KF_COUNT]={0},matrix[KF_COUNT][KF_COUNT]={{0}};
    for(int rep=0;rep<repeats;++rep) {
        for(int i=0;i<KF_COUNT;++i) for (int j=0;j<KF_COUNT;++j) {
            if (i==j) continue;
            kf_bout b;
            uint32_t seed=137u+(unsigned)rep*19283u+(unsigned)i*671u+(unsigned)j*19u;
            kf_bout_init(&b,i,j,(i+j)%KF_WORLDS,60,false,seed);
            int frame=0;
            for(;b.phase!=COMPLETE && frame<60*360;++frame) {
                kf_keys keys[2];
                keys[0]=kf_cpu_input(&b,0,d1);
                keys[1]=kf_cpu_input(&b,1,d2);
                kf_bout_step(&b,keys);
                if (b.phase==FINISH && b.phase_tick==1 && b.timed_out) ++timed;
            }
            if (b.phase!=COMPLETE) {
                fprintf(stderr,"unfinished set, %d vs %d, seed %u\n",i,j,seed);
                return 1;
            }
            int winner=b.p[b.result].id;
            ++wins[winner];
            ++matrix[winner][b.p[1-b.result].id];
            rounds+=b.round;
            draws+=(int)b.rounds.draws;
            left+=b.result==0;
            ++sets;
            frames+=frame;
        }
    }
    printf("%d sets (CPU %d vs %d), side 1 %.1f%%, mean %.1fs, %d rounds, "
           "%d timeouts, %d draws\n",sets,d1,d2,100.*left/sets,
           (double)frames/(60*sets),rounds,timed,draws);
    puts("                   wins against each opponent, in roster order");
    for(int i=0;i<KF_COUNT;++i) {
        printf("%-9s  %4.1f%%   ",kf_cast[i].id,50.*wins[i]/(repeats*(KF_COUNT-1)));
        for(int j=0;j<KF_COUNT;++j) {
            if (i==j) printf("  - ");
            else printf("%3d ",(100*matrix[i][j]+repeats)/(2*repeats));
        }
        putchar('\n');
    }
    return 0;
}
