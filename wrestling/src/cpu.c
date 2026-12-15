#include "rules.h"

#include <stdlib.h>

/* A CPU submits the same button events as a player. Its RNG is independent
 * of both the other controller and the referee's kick-out targets. */
static int roll(kw_ai *cpu,int size)
{
    return (int)(kf_random(&cpu->seed)%(unsigned)size);
}

static kf_keys tap(unsigned button,unsigned held)
{
    return (kf_keys){button|held,button};
}

static unsigned steer(int dx,int dy)
{
    return (dx<0?LEFT:dx>0?RIGHT:0u) | (dy<0?UP:dy>0?DOWN:0u);
}

static kf_keys linked(kw_match *m,int i,int d)
{
    const kw_link *l=&m->pair;
    kw_ai *cpu=&m->ai[i];
    const kw_fighter *p=&m->p[i],*q=&m->p[1-i];
    if (l->age==0) {
        cpu->react=-1;
        cpu->think=0;
        cpu->direction=0;
        cpu->hold=cpu->run=0;
        if (l->kind==WINDUP) {
            int odds=8+d*13+(l->move==BOMB?9:0)-(l->move==FINISHER?6:0);
            if (l->owner!=i && l->move!=FINISHER) {
                cpu->throws_seen=l->move==cpu->last_throw?cpu->throws_seen+1:1;
                cpu->last_throw=l->move;
                odds+=kf_clamp(cpu->throws_seen-1,0,2)*(d==2?32:d==1?14:3);
            }
            if (roll(cpu,100)<kf_clamp(odds,0,94)) cpu->react=l->duration-3-roll(cpu,6);
        } else if (l->kind==CLINCH) cpu->react=14+roll(cpu,20)-3*d;
    }
    if (l->kind==SUBMISSION) {
        if (l->age%COUNT_TICKS==0) {
            int chance=i==l->owner?65+12*d:29+10*d+kw_stamina(p)/2;
            cpu->react=roll(cpu,100)<chance?19+roll(cpu,22)-d*4:-1;
        }
        if (l->age%COUNT_TICKS==cpu->react) return tap(l->arrow,0);
        return (kf_keys){0};
    }
    if (l->kind==COVER && i!=l->owner && l->age%COUNT_TICKS==0) {
        /* One attempt per count. Early pins are less likely to stick. */
        int hp=kw_stamina(p);
        int chance=5+d*5+hp*(84+d*6)/100;
        /* A familiar takedown is easier to roll out of. Mixing approaches
         * removes this bonus, even after a long sequence. */
        chance+=kf_clamp(cpu->repeats-1,0,3)*(d==2?12:5*d);
        if (hp>55 && l->count==2) chance=100;
        bool aim=roll(cpu,100)<chance;
        cpu->react=l->target+(aim?roll(cpu,5)-2:-l->window-3);
    }
    if (i!=l->owner) {
        if (l->kind==COVER && l->age%COUNT_TICKS==cpu->react) return tap(HAND,0);
        if (l->kind==WINDUP && l->age==cpu->react) return tap(GUARD,0);
    } else if (l->kind==CLINCH && l->age>=cpu->react) {
        if (p->pop==MAX_POP) return tap(GUARD,0);
        int option=roll(cpu,100);
        if (option<13) return tap(HAND,0);
        if (option<37 && kw_stamina(q)>24)
            return tap(ART,roll(cpu,3)?steer(p->dir,0):steer(0,p->pos.y>0?-1:1));
        if (option<58) return tap(FOOT,UP);
        return tap(FOOT,option<82?DOWN:0);
    }
    return (kf_keys){0};
}

static kf_keys plan(kw_match *m,int i,int d)
{
    kw_ai *cpu=&m->ai[i];
    const kw_fighter *p=&m->p[i],*q=&m->p[1-i];
    int dx=q->pos.x-p->pos.x,dy=q->pos.y-p->pos.y;
    int x=abs(dx)/U,y=abs(dy)/U;
    kw_style style=wrestlers[p->id].style;
    int risk=roll(cpu,100);
    unsigned toward=steer(dx,0);
    unsigned approach=steer(x>84?dx:0,y>11?dy:0);
    /* A long knockdown is a chance to sprint to the nearest corner.
     * Choose once per knockdown, or the CPU would always opt to dive. */
    if (q->state!=FALLING && q->state!=DOWNED) cpu->plan=0;
    else if (!cpu->plan) {
        int needed=abs(p->pos.x)/U;
        cpu->plan=(!q->grounded && needed>147 && kw_stamina(q)>27 &&
            risk<(style==FLYER?62:20))?1:-1;
    }
    if (cpu->plan==1) {
        if (kw_corner(p)) { cpu->plan=-1; return tap(ART,0); }
        int cx=abs(p->pos.x)>(MAT_X-47)*U?0:p->pos.x>0?1:-1;
        int cy=abs(p->pos.y)>(MAT_Y-30)*U?0:p->pos.y>0?1:-1;
        unsigned move=steer(cx,cy);
        return (kf_keys){move,0};
    }
    if (!cpu->think) {
        cpu->think=10-d*3+roll(cpu,8);
        cpu->direction=approach;
        if (q->state!=DOWNED && q->state!=FALLING &&
            q->state!=WHIPPED && x>107 && x<250 && y<54) {
            if (risk<14) cpu->direction=steer(0,p->pos.y>=0?-1:1);
            else if (risk<22) cpu->direction=steer(-dx,dy);
        }
    }
    if (d && cpu->repeats>=2 && q->state==STAGGER && x<195 && y<32 &&
        q->duration-q->age>8) {
        cpu->hold=cpu->cool=0;
        if (x<=110) return tap(p->pop==MAX_POP?ART:FOOT,0);
        return (kf_keys){toward,0};
    }
    if (cpu->hold) {
        --cpu->hold;
        return (kf_keys){GUARD,0};
    }
    if (cpu->run) {
        --cpu->run;
        if (cpu->run==1) return tap(toward,toward);
        if (cpu->run>1) return (kf_keys){0};
    }
    if (cpu->cool) return (kf_keys){cpu->direction,0};
    if (q->state==FALLING || q->state==DOWNED) {
        if (kw_corner(p) && !q->grounded && x>125 && x<460 && kw_stamina(q)>27 &&
            (style==FLYER || risk<12)) return tap(ART,0);
        if (kw_can_cover(p,q)) {
            int hp=kw_stamina(q);
            if (hp>37 && !q->grounded && q->duration-q->age>20 && risk<76)
                return tap(HAND,0);
            /* Give a new player time to learn the mat before the first count. */
            if (!d && (m->phase_tick<9*KF_HZ || hp>70))
                return (kf_keys){steer(x<115?-dx:0,0),0};
            int pressure=style==TECH?46:14;
            if (q->escapes>=2 && cpu->repeats>=2) pressure+=15*d;
            bool lock=hp<=37 && risk<pressure;
            return tap(lock?ART:FOOT,kw_on_ropes(q)?DOWN:0);
        }
        return (kf_keys){approach,0};
    }
    if (q->state==WHIPPED) {
        if (q->rebound && x<174 && y<52) return tap(HAND,0);
        return (kf_keys){steer(0,y>10?dy:0),0};
    }
    if (q->invulnerable>0 || q->state==RISING)
        return (kf_keys){steer(x>121?dx:x<94?-dx:0,y>18?dy:0),0};
    if (kw_corner(p) && x>170 && x<445 && (style==FLYER || risk<13))
        return tap(ART,0);
    if (y>30) return (kf_keys){approach,0};

    if (p->pop==MAX_POP && x<113) return tap(ART,0);
    /* A predictable tie-up can be intercepted just outside grabbing range.
     * Only use the opponent's previous approaches, never the next input. */
    if (d && cpu->repeats>=2 && (cpu->approach==GRAB || cpu->approach==CHOP) &&
        x<129 && risk<d*29) {
        cpu->cool=8;
        if (x<102 && risk<16) {
            cpu->direction=steer(-dx,p->pos.y>0?-1:1);
            return (kf_keys){cpu->direction,0};
        }
        return tap(HAND,0);
    }
    if (p->state==SPRINT && x<151) return tap(HAND,0);
    if (x>204) {
        if (x>260 && risk<(style==EXPRESS?15:4) && p->state!=SPRINT) {
            cpu->run=4;
            return tap(toward,toward);
        }
        return (kf_keys){cpu->direction,0};
    }
    if (x>114) {
        if (x<186 && risk<(style==FLYER?6:2) && p->state!=SPRINT)
            return tap(ART,0);
        return (kf_keys){cpu->direction,0};
    }
    cpu->cool=9-d*4+roll(cpu,8);
    if (q->state==BLOCKING && x<112 && risk<80) return tap(FOOT,0);
    if (risk<9) {
        cpu->direction=steer(-dx,p->pos.y>0?-1:1);
        return (kf_keys){cpu->direction,0};
    }
    if (risk<19) { cpu->hold=8+roll(cpu,14); return tap(GUARD,0); }
    if (risk<29) return tap(ART,0);
    if (risk<(style==TECH || style==POWER?75:63)) return tap(FOOT,0);
    return tap(HAND,0);
}

kf_keys kw_cpu(kw_match *m,int i,int difficulty)
{
    kw_ai *cpu=&m->ai[i];
    const kw_fighter *p=&m->p[i],*q=&m->p[1-i];
    int d=kf_clamp(difficulty,0,2);
    kf_keys none={0};
    cpu->rookie=d==0;
    if (m->phase!=LIVE || m->freeze) return none;
    if (m->pair.kind!=SEPARATE) return linked(m,i,d);
    if (q->state==ATTACK && !q->age && q->move!=ELBOW && q->move!=SPECIAL &&
        q->move!=FOREARM && q->move!=BIG_BOOT) {
        cpu->repeats=cpu->approach==q->move?cpu->repeats+1:1;
        cpu->approach=q->move;
    }
    if (cpu->cool) --cpu->cool;
    if (cpu->think) --cpu->think;
    if (!kw_ready(p)) {
        cpu->think=0;
        cpu->run=cpu->hold=0;
        if (p->state==ATTACK && p->connected && p->age==10 &&
            (p->move==CHOP || p->move==FOREARM) && roll(cpu,100)<41+23*d)
            return tap(HAND,0);
        if (p->duration-p->age==1) cpu->cool=10-4*d+roll(cpu,6);
        return none;
    }
    bool read=d && cpu->repeats>=2 && cpu->approach==q->move;
    int range=read && q->move==DROPKICK?211:162;
    if (read && q->move==DROPKICK && q->age<8 && d==2 && !cpu->hold)
        return (kf_keys){steer(q->pos.x-p->pos.x,q->pos.y-p->pos.y),0};
    if (q->state==ATTACK && !p->cooldown && !cpu->hold &&
        q->age==(int)kw_timing(q->move).startup-4 && kw_reach(p,q,range,42) &&
        roll(cpu,100)<4+12*d+(read?32*d:0)) {
        cpu->hold=9;
        return tap(GUARD,0);
    }
    if (cpu->mode==0) { cpu->mode=1; cpu->cool=9+roll(cpu,14); }
    return plan(m,i,d);
}
