#include "fight.h"

#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static kf_bout b;

static void close_range(int a,int c,int gap)
{
    kf_bout_init(&b,a,c,0,60,false,1);
    b.phase=LIVE;
    b.p[0].x=300*KF_UNIT;
    b.p[1].x=(300+gap)*KF_UNIT;
}

static void step(unsigned h0, unsigned t0, unsigned h1, unsigned t1)
{
    kf_bout_step(&b,(kf_keys[2]){{h0,t0},{h1,t1}});
}

static void wait_ticks(int n)
{
    for (int i=0; i<n; ++i) step(0,0,0,0);
}

static void mechanics(void)
{
    close_range(0,0,103);
    step(0,HAND,0,0);
    wait_ticks(3);
    assert(b.p[1].life==1000);
    wait_ticks(1);
    assert(b.p[1].life==947 && b.freeze && b.p[0].combo==1);
    step(0,FOOT,0,0);
    wait_ticks(14);
    assert(b.p[0].combo==2 && b.p[1].life<890);
    close_range(0,0,103);
    step(0,HAND,0,HAND);
    wait_ticks(5);
    assert(b.p[0].life==947 && b.p[1].life==947);
    close_range(0,0,103);
    step(0,HAND,DOWN,0);
    for (int i=0;i<16;i++) step(0,0,DOWN,0);
    assert(b.p[1].life==1000);
    close_range(0,0,103);
    step(0,HAND,GUARD,0);
    for (int i=0;i<10;i++) step(0,0,GUARD,0);
    assert(b.p[1].life==1000 && b.p[1].guard<100);
    close_range(0,0,103);
    step(0,HAND,0,0);
    wait_ticks(2);
    step(0,0,GUARD,GUARD);
    step(0,0,GUARD,0);
    assert(b.p[0].action==STUN && b.p[1].life==1000 && b.p[1].power==24);
    close_range(0,0,103);
    b.p[1].guard=8;
    step(0,HAND,GUARD,0);
    for (int i=0;i<6;i++) step(0,0,GUARD,0);
    assert(b.p[1].action==STUN && b.p[1].life<947);
    for (int crouch=0;crouch<2;crouch++) {
        close_range(0,0,118);
        step(DOWN,FOOT,0,0);
        for (int i=0;i<16;i++) step(0,0,GUARD|(crouch?DOWN:0),0);
        assert((b.p[1].life==1000) == (crouch!=0));
    }
    close_range(0,5,85);
    step(0,HAND|FOOT,GUARD,0);
    for (int i=0;i<9;i++) step(0,0,GUARD,0);
    assert(b.p[1].life==kf_cast[5].life-130);
    close_range(0,5,85);
    step(0,HAND|FOOT,0,HAND|FOOT);
    wait_ticks(6);
    assert(b.p[0].action==DEFLECT && b.p[1].action==DEFLECT);
    close_range(0,5,320);
    step(0,RIGHT,0,0);
    wait_ticks(5);
    step(0,RIGHT,0,0);
    assert(b.p[0].action==DASH);
    close_range(0,5,115);
    step(RIGHT,UP,0,0);
    wait_ticks(48);
    assert(!b.p[0].y && b.p[0].x>b.p[1].x && b.p[0].dir==-1);
    close_range(0,5,85);
    b.p[1].x=KF_RIGHT*KF_UNIT;
    b.p[0].x=b.p[1].x-85*KF_UNIT;
    for (int i=0;i<100;i++) step(RIGHT,0,0,0);
    assert(b.p[1].x-b.p[0].x==85*KF_UNIT && b.p[1].x==KF_RIGHT*KF_UNIT);
    close_range(0,0,440);
    step(0,ART,0,ART);
    wait_ticks(100);
    assert(!b.shot[0].life && !b.shot[1].life && b.p[0].life==1000 && b.p[1].life==1000);
    /* Simultaneous Echos used to fill both shared slots, dropping the
     * second wave for both sides. Check the launches before they meet. */
    close_range(2,12,540);
    step(0,ART,0,ART);
    wait_ticks(22);
    int shots[2]={0};
    for (int i=0;i<KF_SHOTS;++i)
        if (b.shot[i].life) ++shots[b.shot[i].owner];
    assert(shots[0]==2 && shots[1]==2);
    wait_ticks(100);
    for (int i=0;i<KF_SHOTS;++i) assert(!b.shot[i].life);
    assert(b.p[0].life==kf_cast[2].life && b.p[1].life==kf_cast[12].life);
    close_range(0,5,140);
    b.clock=1;
    wait_ticks(1);
    assert(b.result==-1 && b.rounds.draws==1 && b.timed_out);
    wait_ticks(150);
    assert(b.round==2 && b.phase==INTRO);
    kf_bout_init(&b,4,1,0,45,true,123);
    b.p[0].life=10;
    wait_ticks(500);
    assert(b.clock==45*60 && b.p[0].life==kf_cast[4].life);
    step(0,ART,0,0);
    wait_ticks(16);
    assert(b.p[0].move==SUPER && b.p[0].power==0);
    for (int id=0;id<KF_COUNT;++id) {
        for (int big=0;big<2;++big) {
            close_range(id,0,137);
            b.p[0].power=big*100;
            step(0,ART,0,0);
            assert(b.p[0].move==(big?SUPER:SIGNATURE) && b.p[0].power==0);
            wait_ticks(135);
            if (b.p[1].life>=1000) fprintf(stderr,"missed signature %d big %d\n",id,big);
            assert(b.p[1].life<1000);
            assert(b.p[0].action==FREE && b.p[0].y==0);
        }
    }
    puts("PASS combat: 40 signature variants, active frames, cancels, trades, defenses, jumps, walls and rounds");
}

static void corner_guard(void)
{
    for (int a=0;a<KF_COUNT;++a) for (int d=0;d<KF_COUNT;++d)
        for (int side=0;side<2;++side) {
            close_range(side?d:a,side?a:d,80);
            kf_actor *attacker=&b.p[side],*target=&b.p[1-side];
            target->x=(side?KF_LEFT:KF_RIGHT)*KF_UNIT;
            attacker->x=target->x+(side?80:-80)*KF_UNIT;
            int before=target->life,after=0;
            for (int t=0;t<50;++t) {
                kf_keys keys[2]={{0}};
                keys[side].tap=HAND;
                if (after) keys[1-side].held=GUARD;
                kf_bout_step(&b,keys);
                if (!after && target->life<before) after=target->life;
                if (after) assert(target->life==after);
            }
            assert(after && target->guard<KF_MAX_GUARD && attacker->best_combo==1);
        }
    puts("PASS all 800 corner pairs can guard the next jab");
}

static void tournament(void)
{
    int total=0, ticks=0, draws=0, timeouts=0, left=0, best=0;
    int wins[KF_COUNT]={0};
    for(int i=0;i<KF_COUNT;++i) for (int j=0;j<KF_COUNT;++j) {
        kf_bout_init(&b,i,j,i%4,60,false,2159u+(unsigned)(i*71+j));
        int frame=0, r=0;
        for (;b.phase!=COMPLETE && frame<60*360;++frame) {
            kf_keys input[2];
            for (int side=0;side<2;++side) {
                input[side]=kf_cpu_input(&b,side,1);
                const kf_actor *p=&b.p[side];
                assert(p->x>=KF_LEFT*KF_UNIT && p->x<=KF_RIGHT*KF_UNIT);
                assert(p->y>=0 && p->y<=KF_H*KF_UNIT);
                assert(p->life>=0 && p->life<=kf_cast[p->id].life);
                assert(p->power>=0 && p->power<=100 && p->guard<=100);
                assert(kf_actor_pose(p)<KF_POSES);
            }
            kf_bout_step(&b,input);
            if (b.phase==FINISH && r!=b.round) {
                r=b.round;
                if (b.timed_out) ++timeouts;
            }
        }
        int w=kd_winner(&b.rounds);
        if (w<0) fprintf(stderr,"timeout %d v %d\n",i,j);
        assert(w>=0);
        ticks+=frame;
        draws+=(int)b.rounds.draws;
        best=best>b.p[w].best_combo?best:b.p[w].best_combo;
        ++wins[b.p[w].id];
        left+=w==0;
        ++total;
    }
    printf("PASS %d CPU sets, P1 wins %d, mean %.2fs, draws %d, timeouts %d, longest combo %d\n",
           total,left,(double)ticks/(60*total),draws,timeouts,best);
    for (int i=0;i<KF_COUNT;++i)
        printf("%s=%d%c",kf_cast[i].id,wins[i],i%5==4?'\n':' ');
}

int main(void)
{
    mechanics();
    corner_guard();
    tournament();
    return 0;
}
