#include "rules.h"

#include <stdlib.h>

typedef struct technique {
    kd_timing time;
    int reach, depth, damage, stun, push;
} technique;

static const technique book[MOVES]={
    [CHOP]    ={{ 5,4,11},112,30, 47,15, 3},
    [FOREARM] ={{ 6,4,13},116,32, 62,17, 4},
    [BIG_BOOT]={{ 9,5,19},138,34,103,35, 7},
    [GRAB]    ={{ 7,5,16}, 94,32,  0, 0, 0},
    [TACKLE]  ={{ 5,9,16},116,33,126,44, 8},
    [DROPKICK]={{12,8,27},126,35,137,44, 8},
    [DIVE]    ={{42,7,30},106,48,213,65, 4},
    [ELBOW]   ={{17,5,18},102,43, 84,41, 0},
    [SPECIAL] ={{ 7,6,19},104,35,  0, 0, 0}
};

kd_timing kw_timing(kw_move move)
{
    return book[move].time;
}

kd_point kw_range(const kw_fighter *p,kw_move move)
{
    const technique *t=book+move;
    return point(t->reach+kf_cast[p->id].reach,t->depth);
}

bool kw_can_finish(const kw_fighter *p,const kw_fighter *q)
{
    return p->pop==MAX_POP && q->state!=DOWNED &&
           kw_reach(p,q,119,book[SPECIAL].depth);
}

static void attack(kw_match *m,int side,kw_move move)
{
    kw_fighter *p=&m->p[side],*q=&m->p[1-side];
    kd_timing time=kw_timing(move);
    kw_action(p,ATTACK,time.startup+time.active+time.recovery);
    p->move=move;
    p->origin=p->pos;
    p->target=q->pos;
    if (move==DIVE) {
        /* The target is fixed at takeoff. Sidestepping the shadow works. */
        ++p->dives;
        p->target.x=kf_clamp(q->pos.x,p->pos.x-450*U,p->pos.x+450*U);
        kw_call(m,"Top rope",33,team_colors[side]);
        sound(m,BOUNCE);
    } else if (move==DROPKICK || move==TACKLE) sound(m,STEP_IN);
    else if (move==SPECIAL) sound(m,CHARGE);
}

static bool grapple(kw_move move)
{
    return move==GRAB || move==SPECIAL;
}

static void run_attack(kw_match *m,int side)
{
    kw_fighter *p=&m->p[side];
    kw_move move=p->move;
    int t=p->age;
    const technique *spec=book+move;
    if (t==spec->time.startup-2 && !grapple(move)) sound(m,WHOOSH);
    int speed=0;
    switch(move) {
    case DIVE:
        if (t<14) p->z=kw_blend(0,77,t,12);
        else {
            if (t==14) sound(m,LAUNCH);
            int a=t-14;
            p->pos.x=kw_blend(p->origin.x,p->target.x,a,32);
            p->pos.y=kw_blend(p->origin.y,p->target.y,a,32);
            p->z=kw_blend(77,0,a,32)+kw_parabola(a,32,71);
            if (t==46 && !p->connected) {
                kw_fx_at(m,PUFF,p->pos,0,19,0xffffff);
                sound(m,THUD);
                m->shake=5;
            }
        }
        break;
    case ELBOW:
        p->z=kw_parabola(t,19,46);
        p->pos.x=kw_blend(p->origin.x,p->target.x-28*U*p->dir,t,19);
        p->pos.y=kw_blend(p->origin.y,p->target.y,t,19);
        break;
    case DROPKICK:
        if (t>=5 && t<25) speed=5*U;
        p->z=kw_parabola(t-5,23,52);
        break;
    case TACKLE:
        if (t<15) speed=8*U;
        if (t%5==0 && t<15) kw_fx_at(m,PUFF,p->pos,0,14,0xfff4d3);
        break;
    case GRAB: case SPECIAL: if (t<8) speed=3*U; break;
    default: if (t<spec->time.startup) speed=2*U; break;
    }
    if (p->connected) speed=0;
    /* At the closest depth both wrestlers can legitimately share an x.
     * Don't lunge through a stationary target before contact is tested. */
    const kw_fighter *q=&m->p[1-side];
    if (speed && abs(q->pos.y-p->pos.y)<=spec->depth*U)
        speed=kf_clamp((q->pos.x-p->pos.x)*p->dir,0,speed);
    kd_walk(mat,&p->pos,(kd_point){speed*p->dir,0});
}

static void whipped(kw_match *m,int side)
{
    kw_fighter *p=&m->p[side];
    unsigned hit=kd_walk(mat,&p->pos,p->velocity);
    if (hit) {
        sound(m,BOUNCE);
        kw_fx_at(m,SPARK,p->pos,64,17,0xffdc72);
        m->rope_time=27;
        m->rope_dir=(int)hit;
        if (p->rebound || (kw_corner(p) && p->age>8)) {
            bool corner=kw_corner(p);
            if (corner) {
                kw_damage(m,1-side,93);
                kw_call(m,"Turnbuckle",38,team_colors[1-side]);
                kw_impact(m,1-side,true,70);
            }
            kw_action(p,STAGGER,corner?46:26);
            p->rebound=false;
        } else {
            p->rebound=true;
            if (hit&(KD_LEFT|KD_RIGHT)) p->velocity.x=-p->velocity.x;
            if (hit&(KD_NEAR|KD_FAR)) p->velocity.y=-p->velocity.y;
            if (p->velocity.x) p->dir=sign(p->velocity.x);
            p->age=0;
            p->duration=65;
            kw_call(m,"Rebound",26,team_colors[1-side]);
        }
    }
}

/* A short edge history lets double taps run on either floor axis.
 * Keys remain independent so vertical travel is 62% of lateral speed. */
static void stride(kw_match *m,int i,kf_keys keys)
{
    kw_fighter *p=&m->p[i];
    unsigned held=keys.held|keys.tap;
    int x=axis(held,LEFT,RIGHT),y=axis(held,UP,DOWN);
    bool running=p->state==SPRINT && (x || y);
    for (uint16_t bit=LEFT;bit<=DOWN;bit=(uint16_t)(bit*2)) {
        if (!(keys.tap&bit)) continue;
        uint16_t seq[]={bit,bit};
        kd_record(&p->taps,bit);
        if (kd_sequence(&p->taps,seq,2,13)) {
            running=true;
            sound(m,STEP_IN);
            p->taps=(kd_history){0};
        }
    }
    bool protect=(held&GUARD)!=0;
    kw_state state=protect?BLOCKING:running?SPRINT:(x || y)?WALK:IDLE;
    if (p->state!=state) kw_action(p,state,0);
    if (protect && (keys.tap&GUARD) && p->cooldown==0) {
        p->parry=7;
        p->cooldown=31;
    }
    int v=kw_walk_speed(p->id);
    if (protect) v=v*42/100;
    else if (running) v=v*7/4;
    p->velocity=(kd_point){v*x,v*62*y/100};
    kd_walk(mat,&p->pos,p->velocity);
    if (state==SPRINT && p->age%8==0) kw_fx_at(m,PUFF,p->pos,0,14,0xffffff);
}

static void neutral(kw_match *m,int i,kf_keys keys)
{
    kw_fighter *p=&m->p[i],*q=&m->p[1-i];
    if (q->pos.x!=p->pos.x) p->dir=sign(q->pos.x-p->pos.x);
    if (!p->inputs.count) { stride(m,i,keys); return; }
    kd_command cmd=kd_take(&p->inputs,0);
    bool cover=kw_can_cover(p,q);
    if (cover && (cmd.id==FOOT || cmd.id==ART)) {
        kw_cover(m,i,(cmd.context&DOWN)!=0,cmd.id==ART);
    } else if (cmd.id==FOOT) {
        attack(m,i,GRAB);
    } else if (cmd.id==ART) {
        if (kw_can_finish(p,q))
            attack(m,i,SPECIAL);
        else if (kw_corner(p)) attack(m,i,DIVE);
        else attack(m,i,DROPKICK);
    } else if (cover && !q->grounded) attack(m,i,ELBOW);
    else if (p->state==SPRINT) attack(m,i,TACKLE);
    else attack(m,i,p->chain==1?FOREARM:p->chain==2?BIG_BOOT:CHOP);
}

static void move_player(kw_match *m,int i,kf_keys keys)
{
    kw_fighter *p=&m->p[i];
    ++p->age;
    if (p->duration && p->age>=p->duration) {
        switch(p->state) {
        case FALLING:
            kw_action(p,DOWNED,p->fall_time);
            kw_fx_at(m,PUFF,p->pos,0,15,0xffeccc);
            sound(m,THUD);
            break;
        case DOWNED:
            kw_action(p,RISING,19);
            p->invulnerable=28;
            break;
        case WHIPPED:
            p->rebound=false;
            kw_action(p,STAGGER,23);
            break;
        default: kw_action(p,IDLE,0); break;
        }
    }
    if (p->state==ATTACK && p->connected && p->age>=10 &&
        (p->move==CHOP || p->move==FOREARM) && p->inputs.count)
        kw_action(p,IDLE,0);
    switch(p->state) {
    case IDLE: case WALK: case SPRINT: case BLOCKING: neutral(m,i,keys); break;
    case ATTACK: run_attack(m,i); break;
    case STAGGER: case RECOVER: case FALLING:
        if (p->state==FALLING) p->z=kw_parabola(p->age,p->duration,36);
        kd_walk(mat,&p->pos,p->velocity);
        p->velocity.x=p->velocity.x*(p->state==FALLING?15:12)/16;
        break;
    case WHIPPED: whipped(m,i); break;
    default: break;
    }
    kd_advance(&p->inputs);
    kd_age(&p->taps);
}

static bool free_footing(const kw_fighter *p)
{
    return p->state!=FALLING && p->state!=DOWNED && p->state!=RISING &&
           p->state!=WHIPPED && p->z<32 &&
           !(p->state==ATTACK && (p->move==DIVE || p->move==ELBOW));
}

static bool hits(const kw_fighter *p,const kw_fighter *q)
{
    if (p->state!=ATTACK || p->connected || q->invulnerable ||
        q->state==RISING || q->state==FALLING || q->z>65) return false;
    if (kd_frame(kw_timing(p->move),(unsigned)p->age)!=KD_ACTIVE) return false;
    if (q->state==DOWNED && (q->grounded ||
        (p->move!=ELBOW && p->move!=DIVE))) return false;
    if (p->move==ELBOW && q->state!=DOWNED) return false;
    if (p->move!=DIVE && p->move!=ELBOW &&
        (q->pos.x-p->pos.x)*p->dir< -13*U) return false;
    return kd_in_range(p->pos,q->pos,kw_range(p,p->move));
}

static void message(kw_fighter *p,const char *label)
{
    p->message=label;
    p->message_time=41;
}

static void collide(kw_match *m,int side)
{
    kw_fighter *p=&m->p[side],*q=&m->p[1-side];
    kw_move mv=p->move;
    p->connected=true;
    if (q->parry>0 && q->state==BLOCKING) {
        kw_action(p,STAGGER,29);
        p->velocity.x=-p->dir*3*U;
        q->parry=0;
        ++q->reversals;
        kw_give(m,1-side,19);
        kw_call(m,"Counter",34,team_colors[1-side]);
        kw_fx_at(m,FLASH,q->pos,94,18,team_colors[1-side]);
        m->freeze=4;
        sound(m,COUNTER);
        return;
    }
    if (grapple(mv)) { kw_lock(m,side,mv==SPECIAL); return; }
    const technique *t=book+mv;
    if (q->state==BLOCKING) {
        kd_walk(mat,&q->pos,point(p->dir*t->push*3,0));
        kw_give(m,1-side,6);
        kw_fx_at(m,SPARK,q->pos,91,13,0x66eeff);
        p->chain=p->chain_time=0;
        message(q,"Guard");
        m->freeze=3;
        sound(m,SHIELD);
        return;
    }
    bool big=mv!=CHOP && mv!=FOREARM;
    bool return_hit=q->state==WHIPPED && q->rebound;
    int damage=t->damage;
    if (return_hit) {
        damage+=75;
        message(p,"On the rebound");
        big=true;
    }
    if (mv==TACKLE && wrestlers[p->id].style==EXPRESS) damage+=26;
    if (mv==DIVE && wrestlers[p->id].style==FLYER) damage+=40;
    if (mv==DROPKICK && wrestlers[p->id].style==FLYER) damage+=12;
    kw_damage(m,side,damage);
    if (mv==CHOP || mv==FOREARM || mv==BIG_BOOT) {
        p->chain=(int)mv-CHOP+1;
        if (p->chain>p->chain_best) p->chain_best=p->chain;
        p->chain_time=36;
        if (p->chain==3) { message(p,"Hat trick"); p->chain=0; }
    } else p->chain=0;
    kw_impact(m,side,big,q->state==DOWNED?20:89);
    q->dir=-p->dir;
    if (q->state==DOWNED) {
        kw_action(q,DOWNED,76);
        q->grounded=true;
    } else if (big) kw_fall(m,1-side,p->dir*t->push*U,t->stun+14);
    else {
        kw_action(q,STAGGER,t->stun);
        q->velocity.x=t->push*p->dir*U;
    }
}

/* Decide both contacts before altering either actor. A true tie separates
 * both wrestlers. A running or flying hit beats a standing strike. */
static int priority(kw_move mv)
{
    if (mv==SPECIAL) return 4;
    if (mv==DIVE || mv==TACKLE || mv==DROPKICK) return 3;
    return mv==GRAB?1:2;
}

void kw_move_step(kw_match *m,const kf_keys keys[2])
{
    kw_fighter *a=&m->p[0],*b=&m->p[1];
    for (int i=0;i<2;++i) {
        move_player(m,i,keys[i]);
        if (m->pair.kind!=SEPARATE) return;
    }
    if (free_footing(a) && free_footing(b))
        kd_space(mat,&a->pos,&b->pos,point(76,28));
    bool first=hits(a,b),second=hits(b,a);
    if (first && second) {
        int diff=priority(a->move)-priority(b->move);
        if (diff) collide(m,diff<0);
        else {
            for (int i=0;i<2;++i) {
                kw_fighter *p=&m->p[i];
                kw_action(p,STAGGER,15);
                p->velocity.x=-p->dir*8*U;
                kw_give(m,i,5);
                kw_fx_at(m,FLASH,p->pos,85,14,team_colors[i]);
            }
            kw_call(m,"Break",23,0xffcd58);
            m->freeze=4;
            sound(m,SHIELD);
        }
    } else if (first || second) collide(m,second);
}
