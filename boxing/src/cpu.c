#include "bout.h"

#include <stdlib.h>

static int roll(kb_brain *b)
{
    return (int)(kf_random(&b->seed)%100u);
}

static kf_keys action(kb_move shot)
{
    static const kf_keys press[KB_MOVES]={
        [STRAIGHT]={0,HAND},[REAR]={0,FOOT},[HOOK]={0,ART},[BODY]={DOWN,HAND},
        [UPPER]={UP,ART},[SPECIAL]={GUARD,ART}
    };
    return press[shot];
}

static kf_keys between(kb_match *m,int i,int level)
{
    kb_boxer *p=m->p+i;
    if (m->phase==COUNTING && (m->down&(1<<i)) &&
        (m->phase_time+1)%KB_COUNT_BEAT==KB_COUNT_BEAT/2) {
        int chance=55+7*level-10*(p->drops-1);
        if (m->phase_time>=KB_COUNT_BEAT && roll(&p->brain)<chance)
            return (kf_keys){0,HAND};
    }
    if (m->phase==CORNER && m->phase_time>=49 && !p->ready) {
        int goal=p->hp*3<p->max_hp*2?ICE:p->gas<440?WATER:PLAN;
        return (kf_keys){0,m->choice[i]==goal?HAND:RIGHT};
    }
    return (kf_keys){0};
}

static kb_move choose(kb_boxer *p,const kb_boxer *d,int gap,int level)
{
    int r=roll(&p->brain);
    kb_style style=kb_roster[p->id].style;
    if (p->power==KB_POWER && (r<55 || d->stun)) return SPECIAL;
    if (p->gas<145) return STRAIGHT;
    if (d->high && gap<226 && r<45+level*20) return BODY;
    if (gap<203 && (d->bent || d->low) && r<60+level*15) return UPPER;
    if (gap>232) return REAR;
    if (r<12 && gap<215) return BODY;
    if (style==OUTSIDE && r<33) return STRAIGHT;
    if (style==PRESSURE && r<20) return BODY;
    if (gap<198 && (r<16 || (style==SLUGGER && r<28))) return UPPER;
    if (gap<209 && (r<40 || (style==SLUGGER && r<51))) return HOOK;
    if (gap<221 && r>82) return BODY;
    if (style==COUNTER && p->counter) return REAR;
    return r%2?REAR:STRAIGHT;
}

kf_keys kb_cpu(kb_match *m,int side,int level)
{
    bool title=level==KB_TITLE;
    if (title) level=1;
    if (m->phase!=LIVE) return between(m,side,level);
    kb_boxer *p=m->p+side;
    kb_brain *b=&p->brain;
    const kb_boxer *d=m->p+1-side;
    kb_style style=kb_roster[p->id].style;
    int gap=abs(p->x-d->x);
    unsigned toward=side?LEFT:RIGHT,back=side?RIGHT:LEFT;
    kf_keys wait={0};
    if (m->freeze) return wait;
    if (b->wait>0) b->wait--;
    if (b->time>0) b->time--;
    if (b->retreat>0) b->retreat--;

    /* React once per visible windup. The CPU never reads player input or
     * the pending command queue, even on the highest difficulty. */
    if (b->memory && !--b->memory) b->observed=IDLE;
    if (!d->move) b->reaction=0;
    else if (!d->elapsed && !d->spent) {
        b->repetitions=d->move==b->observed?kf_clamp(b->repetitions+1,1,4):1;
        b->observed=d->move;
        b->memory=2*KF_HZ;
        int reaction=level==2?5:title?6:level==1?7:10;
        if (level && b->repetitions>=3) {
            /* Meet a familiar punch late enough to parry. Raising the
             * guard immediately against a slow shot drains stamina. */
            reaction-=b->repetitions==4?3:2;
            int parry=kb_shots[d->move].time.startup-3;
            if (reaction<parry) reaction=parry;
        }
        b->reaction=reaction+roll(b)%5-(style==COUNTER?1:0);
    }
    if (b->reaction>0) b->reaction--;
    if (p->stun) {
        b->tell=0;
        b->plan=IDLE;
        b->follow=0;
        return wait;
    }
    /* A deliberate windup gives new players time to read a big punch.
     * Commit to the chosen target even if the opponent changes guard. */
    if (b->tell) {
        if (--b->tell) return wait;
        kb_move planned=b->plan;
        b->plan=IDLE;
        return action(planned);
    }
    if (p->move) {
        if (b->follow && p->connected && p->elapsed>=kb_shots[p->move].time.startup+2) {
            kb_move next=p->move==STRAIGHT?REAR:HOOK;
            b->follow=0;
            if (gap<kb_reach(p,next)+6 && p->gas>kb_shots[next].cost)
                return action(next);
        }
        return wait;
    }
    if (b->reaction==1 && d->move && !d->spent && gap<kb_reach(d,d->move)+17 &&
        roll(b)<22+level*21+(title?10:0)+(style==COUNTER?3:0)+
                (level && b->repetitions>=3?10:0)) {
        kb_move kind=kb_kind(d);
        b->time=12;
        b->held=GUARD;
        if (kind==BODY) b->held|=DOWN;
        else if (kind!=UPPER && roll(b)<49) b->held=DOWN;
        else if (kind!=HOOK && !p->step_lock && roll(b)<37)
            return (kf_keys){UP,UP};
        return (kf_keys){b->held,b->held};
    }
    if (p->counter) {
        b->time=0;
        b->wait=0;
    }
    if (b->time) return (kf_keys){b->held,0};
    if (p->gas<130) b->retreat=51;
    if (b->retreat && gap<300) return (kf_keys){back,0};
    if (gap>242 || (gap>215 && style==SLUGGER && b->wait>0 && !p->counter)) {
        if (gap>332 && !p->step_lock && p->gas>350 && roll(b)<3+level)
            return (kf_keys){toward,toward};
        return (kf_keys){toward,0};
    }
    if (b->wait) {
        if (style==OUTSIDE && gap<177) return (kf_keys){back,0};
        if ((style==PRESSURE || style==SLUGGER) && gap>190) return (kf_keys){toward,0};
        if (p->gas>400 && (b->wait%38)>14) return (kf_keys){GUARD,0};
        return wait;
    }
    if (!p->counter && roll(b)<23-4*level) {
        b->time=10+roll(b)%15;
        b->held=roll(b)<40?GUARD:back;
        return (kf_keys){b->held,0};
    }
    kb_move move=choose(p,d,gap,level);
    if (p->gas<kb_shots[move].cost) move=STRAIGHT;
    b->wait=55-10*level-(title?5:0)+roll(b)%42+
            (style==SLUGGER?-4:0);
    b->follow=level && (move==STRAIGHT || move==REAR || move==BODY) &&
        roll(b)<(level==2?70:title?52:35);
    if (roll(b)<(style==OUTSIDE?22:19)) b->retreat=65;
    if (level<2 && !p->counter && move!=STRAIGHT) {
        b->plan=move;
        b->tell=title?3:level?5:13;
        return wait;
    }
    return action(move);
}
