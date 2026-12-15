#include "rules.h"

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static kw_match m;
static kw_fighter *const p=&m.p[0],*const q=&m.p[1];

static void step(unsigned a,unsigned b)
{
    kw_step_match(&m,(kf_keys[2]){{a,a},{b,b}});
}

static void idle(int count)
{
    for (int i=0;i<count;++i) step(0,0);
}

static void walk(unsigned held,int count)
{
    for (int i=0;i<count;++i)
        kw_step_match(&m,(kf_keys[2]){{held,i?0:held},{0}});
}

static void begin(void)
{
    kw_init_match(&m,0,4,0,STANDARD,120,false,492);
    step(OK,0);
    assert(m.phase==LIVE && m.remaining==7200);
    p->pos=point(-43,0);
    q->pos=point(43,0);
}

static void until(kw_pair kind,int limit)
{
    while (limit-->0 && m.pair.kind!=kind) step(0,0);
    assert(m.pair.kind==kind);
}

static void move_tests(void)
{
    begin();
    int speed=kw_walk_speed(p->id);
    walk(LEFT|UP,10);
    assert(p->pos.x==-43*U-10*speed && p->pos.y==-10*(speed*62/100));
    walk(LEFT|UP,200);
    assert(p->pos.x==mat.min.x && p->pos.y==mat.min.y && kw_corner(p));
    walk(RIGHT,200);
    assert(p->pos.x==mat.max.x && p->pos.y==mat.min.y && p->dir==-1);
    walk(DOWN,150);
    assert(p->pos.y==mat.max.y && p->pos.x==mat.max.x);
    walk(LEFT,200);
    assert(p->pos.x==mat.min.x && kw_on_ropes(p));
    begin();
    walk(RIGHT,40);
    assert(q->pos.x-p->pos.x>=76*U);
    begin();
    step(LEFT,0);
    idle(4);
    int x=p->pos.x;
    walk(LEFT,3);
    assert(p->state==SPRINT && x-p->pos.x>3*speed);
    step(HAND,0);
    assert(p->move==TACKLE);
    begin();
    p->pos.y=59*U;
    step(FOOT,0);
    idle(32);
    assert(m.pair.kind==SEPARATE && q->hp==kf_cast[q->id].life);
    step(HAND,0);
    idle(27);
    assert(!p->damage);
    puts("PASS all four directions, diagonal speed, corners, double taps and depth misses");
}

static void strikes(void)
{
    begin();
    step(HAND,0);
    idle(7);
    assert(p->hits==1 && q->state==STAGGER && m.freeze);
    step(HAND,0);
    idle(16);
    assert(p->hits==2 && p->move==FOREARM);
    step(HAND,0);
    idle(23);
    assert(p->hits==3 && p->chain_best==3 && q->state==FALLING);
    idle(22);
    assert(q->state==DOWNED);
    begin();
    step(HAND,HAND);
    idle(5);
    assert(p->state==STAGGER && q->state==STAGGER && !p->hits && !q->hits);
    begin();
    step(HAND,0);
    idle(2);
    step(0,GUARD);
    for (int i=0;i<4;++i) kw_step_match(&m,(kf_keys[2]){{0},{GUARD,0}});
    assert(q->reversals==1 && p->state==STAGGER);
    begin();
    for (int i=0;i<22;++i)
        kw_step_match(&m,(kf_keys[2]){{0,i==10?HAND:0},{GUARD,i?0:GUARD}});
    assert(q->hp==kf_cast[q->id].life && !q->reversals);
    begin();
    step(ART,0);
    idle(21);
    assert(q->state==FALLING && p->hits==1);
    begin();
    p->pos=point(-330,-100);
    step(ART,0);
    assert(p->move==DIVE);
    idle(51);
    assert(p->hits==1 && p->dives==1);
    begin();
    p->pos=point(-330,100);
    step(ART,0);
    for (int i=0;i<58;++i) kw_step_match(&m,(kf_keys[2]){{0},{UP,0}});
    assert(!p->hits && q->pos.y< -48*U);
    puts("PASS buffered combo, clash, guard, counter, dropkick, splash and dodge");
}

static void lock_up(unsigned choice)
{
    step(FOOT,0);
    until(CLINCH,11);
    assert(m.pair.owner==0);
    idle(11);
    step(choice,0);
    assert(m.pair.kind==WINDUP);
}

static void holds(void)
{
    begin();
    step(FOOT,0);
    idle(2);
    step(FOOT|UP,0);
    until(WINDUP,14);
    assert(m.pair.move==SUPLEX);
    begin();
    step(FOOT,0);
    idle(2);
    step(ART|LEFT,0);
    until(WINDUP,14);
    assert(m.pair.move==WHIP && m.pair.axis.x<0);
    begin();
    lock_up(FOOT|DOWN);
    assert(m.pair.move==BOMB && !kw_can_reverse(&m.pair));
    idle(23);
    assert(kw_can_reverse(&m.pair));
    step(0,GUARD);
    assert(m.pair.kind==SEPARATE && p->state==STAGGER && q->reversals==1);
    begin();
    lock_up(FOOT|UP);
    assert(m.pair.move==SUPLEX);
    step(0,GUARD);
    assert(m.pair.attempt);
    idle(20);
    step(0,GUARD);
    until(TOSS,15);
    idle(16);
    assert(p->throws==1 && q->z>110);
    until(SEPARATE,24);
    assert(q->pos.x<p->pos.x && q->state==DOWNED && p->hits==1);
    begin();
    lock_up(HAND);
    until(SEPARATE,20);
    assert(q->state==STAGGER && p->hits==1);
    begin();
    lock_up(ART|RIGHT);
    until(SEPARATE,30);
    assert(q->state==WHIPPED && q->velocity.x>0);
    idle(36);
    assert(q->velocity.x<0 && q->rebound);
    for (int i=0;i<24 && !kw_reach(p,q,150,40);++i) step(0,0);
    step(HAND,0);
    idle(9);
    assert(p->hits==1 && p->damage>100 && q->state==FALLING);
    begin();
    lock_up(ART|UP);
    until(SEPARATE,25);
    idle(20);
    assert(q->rebound && q->velocity.y>0 && (m.rope_dir&KD_FAR));
    begin();
    p->pos.y=q->pos.y=100*U;
    lock_up(ART);
    until(SEPARATE,25);
    idle(34);
    assert(q->state==STAGGER && p->hits==1);
    puts("PASS tie-up, directional throws, reversal timing, ropes, rebound and corner impact");
}

static void finishers(void)
{
    unsigned styles_seen=0;
    for (int i=0;i<KF_COUNT;++i) {
        begin();
        p->id=i;
        p->hp=p->trail=kf_cast[i].life;
        p->pop=MAX_POP;
        step(ART,0);
        assert(p->move==SPECIAL);
        until(WINDUP,16);
        assert(m.pair.move==FINISHER && p->pop==0);
        until(TOSS,29);
        styles_seen|=1u<<wrestlers[i].style;
        idle(37);
        step(FOOT,0);
        until(COVER,60);
        assert(p->specials==1 && p->throws==1 && p->damage>290);
        idle(COUNT_TICKS*3);
        assert(m.phase==VERDICT && m.reason==PINFALL && m.winner==0);
        assert(p->pins==1 && m.scores[0]==1 && !m.next_fall);
        idle(DECISION);
        assert(m.phase==COMPLETE && m.winner==0);
    }
    assert(styles_seen==(1u<<STYLES)-1);
    puts("PASS all 20 finishers, buffered pins, three counts and championship poses");
}

static void pin(void)
{
    begin();
    kw_action(q,DOWNED,90);
    step(FOOT,0);
    assert(m.pair.kind==COVER);
    step(0,HAND);
    assert(m.pair.attempt);
    idle(COUNT_TICKS-1);
    assert(m.pair.count==1 && !m.pair.attempt);
    idle(m.pair.target);
    assert(kw_kick_window(&m.pair));
    step(0,HAND);
    assert(m.pair.kind==SEPARATE && q->escapes==1 && q->state==RISING);
    begin();
    p->pos=point(251,104);
    q->pos=point(333,110);
    kw_action(q,DOWNED,70);
    step(FOOT,0);
    assert(m.pair.duration<COUNT_TICKS);
    idle(25);
    assert(!p->pins && q->state==RISING && m.pair.kind==SEPARATE);
    assert(q->invulnerable && !q->escapes);
    begin();
    p->pos=point(251,104);
    q->pos=point(333,110);
    kw_action(q,DOWNED,70);
    step(FOOT|DOWN,0);
    assert(m.pair.kind==DRAG);
    until(COVER,34);
    assert(!kw_on_ropes(q));
    idle(COUNT_TICKS*3);
    assert(p->pins==1 && m.reason==PINFALL);
    begin();
    kw_action(q,DOWNED,90);
    step(HAND,0);
    idle(47);
    assert(p->hits==1 && q->grounded && q->state==DOWNED);
    step(HAND,0);
    assert(p->move!=ELBOW);
    begin();
    lock_up(FOOT);
    until(TOSS,30);
    until(SEPARATE,33);
    assert(p->state==RECOVER && m.freeze);
    step(FOOT,0);
    until(COVER,28);
    puts("PASS kickout window, missed tries, rope breaks, drag, ground hit limit and recovery pin");
}

static void time_up(kw_rules rule)
{
    begin();
    m.rule=rule;
    m.remaining=1;
    p->hp/=2;
    step(0,0);
    assert(m.phase==VERDICT);
}

static void submissions(void)
{
    begin();
    kw_action(q,DOWNED,90);
    step(ART,0);
    assert(m.pair.kind==SUBMISSION);
    unsigned used=0;
    for (int i=0;i<LOCK_BEATS;++i) {
        unsigned direction=m.pair.arrow;
        assert(direction && !(direction&(direction-1)) && !(direction&used));
        used|=direction;
        step(direction,0);
        idle(COUNT_TICKS-1);
    }
    assert(used==(LEFT|RIGHT|UP|DOWN));
    assert(p->submissions==1 && !p->pins && m.winner==0 && m.reason==TAP_OUT);

    /* Check both seats and both sides of the stamina calculation. */
    for (int seat=0;seat<2;++seat) {
        begin();
        kw_fighter *defender=&m.p[1-seat];
        m.p[seat].id=2; /* technician gets the largest starting advantage */
        defender->hp=0;
        kw_action(defender,DOWNED,90);
        step(seat?0:ART,seat?ART:0);
        for (int i=0;i<LOCK_BEATS;++i) {
            assert(m.pair.kind==SUBMISSION);
            step(m.pair.arrow,m.pair.arrow);
            assert(m.pair.correct==3);
            idle(COUNT_TICKS-1);
        }
        assert(m.pair.kind==SEPARATE && m.phase==LIVE && defender->escapes==1);
    }
    begin();
    p->hp=0;
    kw_action(p,DOWNED,100);
    m.rule=BEST_OF_THREE;
    step(0,ART);
    step(UP|LEFT,m.pair.arrow);
    assert(m.pair.answered==3 && m.pair.correct==2);
    step(m.pair.arrow,0);
    assert(m.pair.correct==2);
    idle(COUNT_TICKS-2);
    step(0,m.pair.arrow);
    idle(COUNT_TICKS-1);
    assert(m.winner==1 && m.next_fall && q->submissions==1);
    idle(DECISION);
    assert(m.scores[1]==1 && m.phase==INTRO && q->submissions==1);

    begin();
    kw_action(q,DOWNED,80);
    q->hp=0;
    step(ART,0);
    idle(COUNT_TICKS*LOCK_BEATS);
    assert(q->escapes && !p->submissions && m.phase==LIVE);
    begin();
    p->pos=point(219,-102);
    q->pos=point(326,-104);
    kw_action(q,DOWNED,80);
    step(ART,0);
    idle(46);
    assert(!p->submissions && kw_ready(q) && !q->escapes);
    begin();
    p->pos=point(219,-102);
    q->pos=point(326,-104);
    kw_action(q,DOWNED,80);
    step(DOWN|ART,0);
    assert(m.pair.kind==DRAG);
    until(SUBMISSION,31);
    assert(m.pair.duration==COUNT_TICKS*LOCK_BEATS && !kw_on_ropes(q));
    puts("PASS submission rhythm, perfect defense, missed answers, score, rope break and pull in");
}

static void escape_windows(void)
{
    for (int i=0;i<2;++i) for (int sub=0;sub<2;++sub) {
        begin();
        kw_fighter *a=&m.p[i],*d=&m.p[1-i];
        int dir=i?-1:1;
        a->pos=point(dir*251,0);
        d->pos=point(dir*333,0);
        kw_action(d,DOWNED,70);
        int escaped=0;
        for (int t=0;t<1200;++t) {
            unsigned button=sub?ART:FOOT;
            step(i?0:button,i?button:0);
            if (!t) assert(m.pair.kind==(sub?SUBMISSION:COVER));
            if (!escaped && m.pair.kind==SEPARATE && kw_ready(d)) escaped=t;
        }
        assert(escaped && escaped<90 && !a->pins && !a->submissions);
    }
    for (int defense=0;defense<3;++defense) {
        begin();
        lock_up(HAND);
        until(SEPARATE,20);
        int free_ticks=0;
        for (int t=0;t<40 && m.pair.kind==SEPARATE;++t) {
            unsigned key=defense==2?HAND:defense==1?GUARD:0;
            kw_step_match(&m,(kf_keys[2]){{FOOT,FOOT},{key,key&HAND}});
            if (kw_ready(q)) ++free_ticks;
        }
        if (defense==2) assert(q->hits && p->hits==1);
        else assert(free_ticks>0);
    }
    begin();
    m.freeze=3;
    step(0,GUARD);
    idle(3);
    assert(q->state==BLOCKING && q->parry);
    idle(1);
    assert(q->state==IDLE && !q->guard_queued);
    begin();
    lock_up(FOOT|DOWN);
    idle(18);
    assert(!kw_can_reverse(&m.pair));
    idle(5);
    m.freeze=2;
    step(0,GUARD);
    idle(2);
    assert(q->reversals==1);
    puts("PASS rope breaks, knee escape, distinct throw cues and guard through impact freeze");
}

static void stacked(void)
{
    for (int dir=-1;dir<=1;dir+=2) for (int dx=-30;dx<=30;++dx)
        for (int move=0;move<3;++move) {
            begin();
            p->pos=point(dx,dir*28);
            q->pos=point(0,0);
            if (move==2) p->pop=MAX_POP;
            step(move?ART:FOOT,0);
            idle(13);
            if (!move) assert(m.pair.kind==CLINCH);
            else if (move==1) assert(p->hits==1);
            else assert(m.pair.kind==WINDUP && m.pair.move==FINISHER);
        }
    puts("PASS close-depth grabs, dropkicks and finishers from both directions");
}

static void rules_tests(void)
{
    time_up(STANDARD);
    assert(m.reason==POINTS && m.winner==1 && !m.next_fall);
    time_up(IRON);
    assert(m.reason==DRAW && m.winner==-1);
    time_up(BEST_OF_THREE);
    assert(m.next_fall && m.scores[1]==1);
    idle(DECISION);
    assert(m.phase==INTRO && m.fall==2 && m.remaining==7200);
    step(OK,0);
    m.remaining=1;
    p->hp-=100;
    step(0,0);
    assert(!m.next_fall && m.scores[1]==2 && m.winner==1);
    begin();
    m.rule=IRON;
    kw_action(q,DOWNED,90);
    step(FOOT,0);
    idle(COUNT_TICKS*3);
    assert(m.next_fall && m.scores[0]==1);
    int left=m.remaining;
    idle(DECISION);
    assert(m.phase==INTRO && m.remaining==left);
    step(OK,0);
    m.remaining=3;
    p->pos=point(51,0);
    kw_action(p,DOWNED,100);
    step(0,FOOT);
    idle(COUNT_TICKS*3);
    assert(m.phase==VERDICT && !m.next_fall && m.scores[0]==1 &&
           m.scores[1]==1 && m.reason==DRAW && m.winner==-1);

    /* The third slap and the final tick of the clock can coincide.
     * The pin still scores, without a one-frame extra fall. */
    begin();
    m.rule=IRON;
    kw_action(q,DOWNED,90);
    step(FOOT,0);
    m.remaining=COUNT_TICKS*3;
    idle(COUNT_TICKS*3);
    assert(m.phase==VERDICT && !m.next_fall && !m.remaining);
    assert(m.winner==0 && m.scores[0]==1 && p->pins==1);

    /* A draw on a fresh clock is independent of the previous fall. */
    begin();
    m.rule=BEST_OF_THREE;
    kw_damage(&m,0,67);
    m.remaining=1;
    step(0,0);
    assert(m.winner==0 && m.next_fall);
    idle(DECISION);
    step(OK,0);
    m.remaining=1;
    step(0,0);
    assert(m.winner==-1 && m.reason==DRAW && m.next_fall && m.scores[0]==1);
    begin();
    m.practice=true;
    kw_action(p,DOWNED,80);
    step(0,FOOT);
    idle(COUNT_TICKS*3+35);
    assert(m.phase==LIVE && m.remaining==7200 && q->pins==1 && p->state==IDLE);
    puts("PASS time decisions, best of three, last-second Iron pin and practice resets");
}

int main(void)
{
    move_tests();
    strikes();
    holds();
    finishers();
    pin();
    submissions();
    escape_windows();
    stacked();
    rules_tests();
    return 0;
}
