#include "bout.h"

#include <stdlib.h>

static void sound(kb_match *m,kb_cue cue)
{
    m->sounds|=1u<<cue;
}

static void announce(kb_boxer *p,kb_text message)
{
    p->notice=message;
    p->notice_time=message==CHARGED?65:41;
}

static void build(kb_match *m,kb_boxer *p,int amount)
{
    int before=p->power;
    p->power=kf_clamp(p->power+amount,0,KB_POWER);
    if (before!=KB_POWER && p->power==KB_POWER) {
        sound(m,FULL);
        announce(p,CHARGED);
    }
}

static void position(kb_match *m,int i)
{
    kb_boxer *p=m->p+i;
    /* Preserve the boxer's condition and record. Clear commands, reactions
     * and all transient movement when the referee separates the pair. */
    *p=(kb_boxer){
        .id=p->id,.hp=p->hp,.max_hp=p->max_hp,.gas=p->gas,.power=p->power,
        .x=i?667:293,.brain={.seed=p->brain.seed},.drops=p->drops,.peak=p->peak,
        .boost=p->boost,.camp=p->camp
    };
}

void kb_start(kb_match *m,int a,int b,int rounds,int seconds,uint32_t seed)
{
    *m=(kb_match){.phase=INTRO,.winner=KB_NO_WINNER,.rounds=kf_clamp(rounds,1,KB_ROUNDS),
                  .seconds=kf_clamp(seconds,15,180),.level=1};
    m->remaining=m->seconds*KF_HZ;
    for (int i=0;i<2;i++) {
        kb_boxer *p=m->p+i;
        p->id=kf_clamp(i?b:a,0,KF_COUNT-1);
        p->hp=p->max_hp=(3100+kf_cast[p->id].life)/4;
        p->gas=KB_GAS;
        p->brain.seed=kf_random(&seed);
        position(m,i);
    }
}

int kb_start_power(int medal)
{
    static const int power[]={0,25,55,KB_POWER};
    return power[kf_clamp(medal,0,3)];
}

void kb_apply_camp(kb_boxer *p,int medal)
{
    p->camp=kf_clamp(medal,0,3);
    p->power=kb_start_power(p->camp);
}

static void push(kb_boxer *p,kf_keys k)
{
    kb_move move=kb_command(k);
    if (move) kd_push(&p->queue,(kd_command){(uint16_t)move,0,11});
    unsigned dir=k.tap&(LEFT|RIGHT);
    if (dir==LEFT || dir==RIGHT) {
        uint16_t pair[2]={(uint16_t)dir,(uint16_t)dir};
        kd_record(&p->taps,(uint16_t)dir);
        if (kd_sequence(&p->taps,pair,2,13)) {
            kd_push(&p->queue,(kd_command){KB_MOVES,(uint16_t)dir,7});
            p->taps.count=0;
        }
    }
    if (!move && (k.tap&UP) && !(k.held&GUARD))
        kd_push(&p->queue,(kd_command){KB_MOVES+1,0,6});
}

static bool chain(const kb_boxer *p,kb_move move)
{
    if (!p->move) return true;
    if (!p->connected || p->combo>=4 || move==p->move ||
        kd_frame(kb_shots[p->move].time,(unsigned)p->elapsed)!=KD_RECOVERY)
        return false;
    return p->move==STRAIGHT || ((p->move==REAR || p->move==BODY) &&
           (move==HOOK || move==UPPER || move==SPECIAL));
}

static void consume(kb_match *m,int i)
{
    kb_boxer *p=m->p+i;
    for (unsigned n=0;n<p->queue.count;n++) {
        kd_command cmd=p->queue.items[n];
        if (cmd.id>=KB_MOVES) {
            if (p->move || p->step_lock || p->gas<65) continue;
            if (cmd.id==KB_MOVES) {
                p->step=8;
                p->rush=cmd.context==RIGHT?1:-1;
                sound(m,STEP_IN);
            } else p->lean=KB_SLIP;
            p->step_lock=27;
            p->gas-=65;
            p->rest=14;
            kd_take(&p->queue,n);
            return;
        }
        kb_move move=(kb_move)cmd.id;
        if (!chain(p,move)) continue;
        kd_take(&p->queue,n);
        if (move==SPECIAL && p->power<KB_POWER) {
            announce(p,NEED_POWER);
            return;
        }
        int cost=kb_shots[move].cost;
        /* A clean lead sets up a more economical cross. Conditioning
         * carries between rounds but expires with the championship bout. */
        if (move==REAR && p->last==STRAIGHT && p->link) cost-=35;
        cost=cost*(100-4*p->camp)/100;
        if (p->gas<cost) {
            announce(p,EXHAUSTED);
            return;
        }
        if (move==SPECIAL) {
            p->power=0;
            sound(m,SIGNATURE);
        }
        p->gas-=cost;
        p->rest=19;
        p->move=move;
        p->spent=p->connected=false;
        p->elapsed=p->lean=p->step=0;
        m->cards[m->round].stats[i].thrown++;
        return;
    }
}

static void countdown(int *n)
{
    if (*n>0) --*n;
}

static const int advance_step[KB_MOVES]={0,2,4,2,2,2,6};

int kb_start_reach(const kb_boxer *p,kb_move move)
{
    return kb_reach(p,move)+4*advance_step[move];
}

static void advance(kb_match *m,int i,kf_keys k)
{
    kb_boxer *p=m->p+i;
    int forward=i?-1:1;
    countdown(&p->notice_time);
    countdown(&p->counter);
    countdown(&p->hit_flash);
    countdown(&p->link);
    countdown(&p->exposed);
    countdown(&p->step);
    countdown(&p->step_lock);
    countdown(&p->lean);
    countdown(&p->stun);
    countdown(&p->rest);
    if (!p->link) p->combo=0;
    if (p->move && kd_frame(kb_shots[p->move].time,(unsigned)++p->elapsed)==KD_DONE)
        p->move=IDLE;
    bool was_guard=p->high||p->low;
    p->moving=p->high=p->low=p->bent=false;
    if (!p->stun) consume(m,i);
    kd_advance(&p->queue);
    kd_age(&p->taps);
    if (p->stun) {
        p->guard_time=0;
        return;
    }
    if (p->move) {
        const kb_shot *s=kb_shots+p->move;
        if (p->elapsed+2==s->time.startup) sound(m,SWISH);
        if (p->elapsed>=s->time.startup-4 && p->elapsed<s->time.startup) {
            p->x+=forward*advance_step[p->move];
        }
        p->guard_time=0;
        return;
    }
    unsigned held=k.held|k.tap;
    int dx=!!(held&RIGHT)-!!(held&LEFT);
    if (p->step) {
        p->x+=p->rush*10;
        p->guard_time=0;
        return;
    }
    if (held&GUARD) {
        p->low=(held&DOWN)!=0;
        p->high=!p->low;
        p->lean=0;
        p->guard_time=was_guard?kf_clamp(p->guard_time+1,1,100):1;
    } else {
        p->guard_time=0;
        p->bent=(held&DOWN)!=0;
    }
    if (p->bent) p->duck=kf_clamp(p->duck+1,1,100);
    else p->duck=0;
    p->moving=dx!=0 && !p->lean && !p->bent;
    if (p->moving) {
        /* Preserve fractional differences in foot speed without float drift. */
        int rate=kf_cast[p->id].speed;
        if (dx!=forward) rate=rate*4/5;
        if (p->guard_time || p->winded) rate=rate*3/5;
        int t=m->age%16;
        p->x+=dx*((t+1)*rate/16-t*rate/16);
    }
    if (!p->rest && !p->lean) {
        int gain=p->guard_time?3:p->moving?6:9;
        if (p->boost==WATER+1) gain+=2;
        p->gas=kf_clamp(p->gas+gain,0,KB_GAS);
    }
}

typedef enum verdict { MISSED, DODGED, BLOCKED, PARRIED, HIT } verdict;
typedef struct contact {
    verdict what;
    kb_move move,kind;
    bool counter;
    int damage,x,distance;
} contact;

/* Sample both active gloves before applying either result. Trades, including
 * double knockdowns, must be independent of which controller is first. */
static contact sample(const kb_match *m,int i)
{
    const kb_boxer *p=m->p+i,*d=m->p+1-i;
    kb_move move=p->move,kind=kb_kind(p);
    const kb_shot *shot=kb_shots+move;
    contact c={.move=move,.kind=kind,.x=p->x,.distance=abs(p->x-d->x)};
    if (!move || p->spent || kd_frame(shot->time,(unsigned)p->elapsed)!=KD_ACTIVE ||
        c.distance>kb_reach(p,move)) return c;
    bool body=kind==BODY;
    if ((!body && kind!=UPPER && d->bent) ||
        (d->lean && !body && kind!=HOOK)) {
        c.what=DODGED;
    } else if (body?d->low:d->high) {
        c.what=d->guard_time<=5 && move!=SPECIAL?PARRIED:BLOCKED;
    } else {
        c.what=HIT;
        c.counter=p->counter>0 || d->exposed>0 ||
            (d->move && kd_frame(kb_shots[d->move].time,(unsigned)d->elapsed)==KD_RECOVERY);
        int damage=shot->damage*(200+kf_cast[p->id].strength)/441;
        kb_style style=kb_roster[p->id].style;
        if (style==SLUGGER && (kind==HOOK || kind==UPPER)) damage=damage*115/100;
        if (style==OUTSIDE && kind==STRAIGHT) damage=damage*128/100;
        if (move==REAR && p->link && p->last==STRAIGHT) damage=damage*110/100;
        if (c.counter) damage=damage*(style==COUNTER?135:125)/100;
        if (kind==UPPER && (d->bent||d->low)) damage=damage*135/100;
        if (p->combo>=2) damage=damage*83/100;
        if (p->boost==PLAN+1 && c.counter) damage+=damage/5;
        c.damage=damage;
    }
    return c;
}

static void stop_action(kb_boxer *p,int stun)
{
    p->move=IDLE;
    p->stun=stun;
    p->body_hurt=false;
    p->step=p->lean=p->guard_time=p->link=p->combo=p->counter=0;
    p->high=p->low=p->bent=false;
}

static void receive(kb_match *m,int i,contact c)
{
    if (c.what==MISSED) return;
    int j=1-i,dir=i?-1:1;
    kb_boxer *p=m->p+i,*d=m->p+j;
    kb_stats *b=m->cards[m->round].stats+j;
    const kb_shot *s=kb_shots+c.move;
    p->spent=true;
    m->last_side=i;
    if (c.what==DODGED) {
        d->counter=30;
        p->exposed=22;
        announce(d,CLEAN_DODGE);
        build(m,d,17);
        b->saves++;
        sound(m,DODGE);
        return;
    }
    int force=c.move==SPECIAL?4:c.move==STRAIGHT?1:2;
    kb_fx *f=m->fx+j;
    *f=(kb_fx){.x=c.x,.distance=c.distance,.move=c.move,
               .time=13,.force=force,.color=0xffc534};
    if (c.what==BLOCKED || c.what==PARRIED) {
        b->guards++;
        f->color=0x6deaff;
        if (c.what==PARRIED) {
            b->saves++;
            d->counter=30;
            p->exposed=24;
            build(m,d,16);
            announce(d,CLEAN_BLOCK);
            sound(m,PARRY);
        } else {
            d->gas=kf_clamp(d->gas-s->cost*3/4,0,KB_GAS);
            d->rest=19;
            d->x+=dir*(s->push/2);
            if (!d->gas) {
                stop_action(d,30);
                d->exposed=36;
                announce(d,BROKEN);
                sound(m,CRACK);
            } else sound(m,CAUGHT);
            build(m,d,4);
            build(m,p,3);
        }
        if (m->freeze<3) m->freeze=3;
        return;
    }
    if (c.counter) {
        f->color=0xff6436;
        force++;
    }
    build(m,d,c.damage/17);
    /* A slugger can finish a committed power swing through a light jab. */
    bool braced=kb_roster[d->id].style==SLUGGER && c.move==STRAIGHT &&
        (d->move==HOOK || d->move==UPPER) && d->elapsed>=4 &&
        d->elapsed<kb_shots[d->move].time.startup;
    if (!braced) {
        stop_action(d,s->stun);
        d->body_hurt=c.kind==BODY;
    }
    d->hit_flash=6;
    d->exposed=0;
    d->hp=kf_clamp(d->hp-c.damage,m->spar?1:0,d->max_hp);
    d->x+=dir*s->push;
    if (c.kind==BODY) {
        d->gas=kf_clamp(d->gas-205,0,KB_GAS);
        d->rest=31;
    }
    f->force=force;
    if (force+3>m->freeze) m->freeze=force+3;
    if (3*force>m->shake) m->shake=3*force;
    sound(m,c.kind==BODY?BODY_HIT:c.move==STRAIGHT?LIGHT_HIT:HEAVY_HIT);
}

/* A trade interrupts both old strings. Only after both reactions are
 * resolved does either attacker get credit for starting a new string. */
static void credit(kb_match *m,int i,contact c)
{
    if (c.what!=HIT) return;
    kb_boxer *p=m->p+i;
    kb_stats *a=m->cards[m->round].stats+i;
    p->connected=true;
    p->last=c.move;
    p->counter=0;
    p->link=31;
    p->combo++;
    if (kb_roster[p->id].style==PRESSURE && p->combo>=2)
        p->gas=kf_clamp(p->gas+17,0,KB_GAS);
    if (p->combo>p->peak) p->peak=p->combo;
    if (p->combo>a->best) a->best=p->combo;
    a->landed++;
    a->damage+=c.damage;
    a->counters+=c.counter;
    if (c.counter) {
        announce(p,COUNTERED);
    } else announce(p,p->combo>=2?COMBINATION:STRUCK);
    if (c.move!=SPECIAL) build(m,p,7+c.damage/16+6*c.counter);
    if (c.move==SPECIAL || p->combo==3) sound(m,CROWD);
}

static void end_round(kb_match *m)
{
    kb_judge_round(m);
    if (m->round+1>=m->rounds) {
        kb_decide(m);
        return;
    }
    sound(m,ROUND_BELL);
    m->phase=CORNER;
    m->phase_time=0;
    for (int i=0;i<2;i++) {
        m->choice[i]=ICE;
        m->p[i].ready=false;
    }
}

static void corner(kb_match *m,const kf_keys k[2])
{
    for (int i=0;i<2;i++) {
        kb_boxer *p=m->p+i;
        if (p->ready || m->phase_time<20) continue;
        int dir=!!(k[i].tap&(DOWN|RIGHT))-!!(k[i].tap&(UP|LEFT));
        if (dir) {
            m->choice[i]=(m->choice[i]+dir+KB_BREAKS)%KB_BREAKS;
            sound(m,SELECT);
        }
        if (k[i].tap&(OK|HAND)) {
            p->ready=true;
            sound(m,CONFIRM);
        }
    }
    if (m->phase_time<12*KF_HZ && (!m->p[0].ready || !m->p[1].ready)) return;
    for (int i=0;i<2;i++) {
        kb_boxer *p=m->p+i;
        int choice=m->choice[i];
        p->boost=choice+1;
        p->hp=kf_clamp(p->hp+(choice==ICE?270:135),0,p->max_hp);
        p->gas=kf_clamp(p->gas+(choice==WATER?KB_GAS:410),0,KB_GAS);
        if (choice==PLAN) build(m,p,40);
        position(m,i);
    }
    m->round++;
    m->remaining=m->seconds*KF_HZ;
    m->phase=INTRO;
    m->phase_time=0;
}

static void finish(kb_match *m,kb_verdict why,int down)
{
    m->winner=down==3?KB_NO_WINNER:down==1?1:0;
    m->verdict=why;
    m->phase=FINISHED;
    m->phase_time=0;
    sound(m,TRIPLE_BELL);
    sound(m,CROWD);
}

static void knockdown(kb_match *m)
{
    int stopped=0;
    sound(m,DROP);
    m->phase=COUNTING;
    m->down=m->phase_time=m->freeze=0;
    for (int i=0;i<2;i++) {
        kb_boxer *p=m->p+i;
        if (p->hp) continue;
        m->down|=1<<i;
        if (++m->cards[m->round].stats[1-i].drops>=3) stopped|=1<<i;
        ++p->drops;
        p->target=kf_clamp(1+p->drops,2,6);
        p->rise=0;
        p->attempt=-1;
    }
    if (stopped) finish(m,STOPPAGE,stopped);
}

int kb_count_cursor(const kb_match *m)
{
    /* -18 to +18 and back, one crossing per count. */
    int t=m->phase_time%(2*KB_COUNT_BEAT);
    return KB_COUNT_BEAT/2-abs(KB_COUNT_BEAT-t);
}

int kb_count_window(const kb_boxer *p)
{
    return kf_clamp(9-p->drops,4,8);
}

static void count(kb_match *m,const kf_keys k[2])
{
    int beat=m->phase_time/KB_COUNT_BEAT;
    if (!(m->phase_time%KB_COUNT_BEAT)) sound(m,COUNT_BEAT);
    for (int i=0;i<2;i++) {
        kb_boxer *p=m->p+i;
        if (!(m->down&(1<<i)) || p->attempt==beat || !(k[i].tap&KB_PUNCHES)) continue;
        p->attempt=beat;
        if (abs(kb_count_cursor(m))<=kb_count_window(p)) {
            p->rise++;
            sound(m,GOOD_BEAT);
        } else sound(m,MISS_BEAT);
        if (p->rise==p->target) {
            int percent=kf_clamp(60-6*p->drops,25,55);
            p->hp=p->max_hp*percent/100;
            p->gas=kf_clamp(p->gas+390,540,KB_GAS);
            m->down&=~(1<<i);
            sound(m,STAND_UP);
        }
    }
    if (!m->down) {
        m->phase=RESETTING;
        m->phase_time=0;
        for (int i=0;i<2;i++) position(m,i);
    } else if (m->phase_time>=10*KB_COUNT_BEAT) finish(m,KNOCKOUT,m->down);
}

static void live(kb_match *m,const kf_keys k[2])
{
    for (int i=0;i<2;i++) push(m->p+i,k[i]);
    if (m->freeze) {
        --m->freeze;
        return;
    }
    for (int i=0;i<2;i++) advance(m,i,k[i]);
    kd_separate(&m->p[0].x,&m->p[1].x,KB_GAP,KB_LOW,KB_HIGH);
    contact hits[2]={sample(m,0),sample(m,1)};
    for (int i=0;i<2;i++) receive(m,i,hits[i]);
    for (int i=0;i<2;i++) credit(m,i,hits[i]);
    if (hits[0].damage>hits[1].damage) m->last_side=0;
    kd_separate(&m->p[0].x,&m->p[1].x,KB_GAP,KB_LOW,KB_HIGH);
    for (int i=0;i<2;i++) {
        kb_boxer *p=m->p+i;
        if (p->gas<80) p->winded=1;
        if (p->gas>=250) p->winded=0;
        if (m->spar && !p->stun && !p->move && !m->p[1-i].link)
            p->hp=kf_clamp(p->hp+12,1,p->max_hp);
    }
    if (!m->spar && m->remaining>0) {
        --m->remaining;
        if (m->remaining==10*KF_HZ) sound(m,TEN_LEFT);
    }
    if (!m->p[0].hp || !m->p[1].hp) knockdown(m);
    else if (!m->remaining) end_round(m);
}

void kb_step(kb_match *m,kf_keys a,kf_keys b)
{
    const kf_keys k[]={a,b};
    m->sounds=0;
    if (m->phase==FINISHED) return;
    m->age=(m->age+1)%360000;
    ++m->phase_time;
    countdown(&m->shake);
    for (int i=0;i<2;i++) countdown(&m->fx[i].time);
    switch (m->phase) {
    case INTRO:
    case RESETTING:
        if (m->phase_time>=(m->phase==INTRO?86:56) ||
            ((a.tap|b.tap)&(OK|HAND))) {
            m->phase_time=0;
            if (m->remaining>0) {
                m->phase=LIVE;
                sound(m,ROUND_BELL);
            } else end_round(m);
        }
        break;
    case LIVE: live(m,k); break;
    case COUNTING: count(m,k); break;
    case CORNER: corner(m,k); break;
    case FINISHED: break;
    }
}
