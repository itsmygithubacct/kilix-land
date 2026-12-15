#include "fight.h"
#include <stdlib.h>

/* The opponent only sees the world, never this tick's player buttons.
 * Plans persist between decisions. Harder pilots think more often and
 * confirm more hits, but use exactly the same input queue and moves. */
static int roll(kf_cpu *c, unsigned n)
{
    return (int)(kf_random(&c->random) % n);
}

static kf_keys choose(kf_cpu *cpu, unsigned hold, unsigned tap, int ticks)
{
    unsigned edge = hold & ~cpu->held;
    cpu->thought = ticks;
    cpu->held = hold;
    return (kf_keys){hold,tap | edge};
}

kf_keys kf_cpu_input(kf_bout *b, int side, int difficulty)
{
    kf_cpu *cpu = &b->cpu[side];
    if (b->phase != LIVE || b->freeze) return (kf_keys){cpu->held,0};
    const kf_actor *p = &b->p[side], *o = &b->p[1-side];
    int d = kf_clamp(difficulty,0,2);
    int gap = abs(p->x-o->x)/KF_UNIT;
    unsigned ahead = p->dir>0 ? RIGHT : LEFT;
    unsigned back = p->dir>0 ? LEFT : RIGHT;
    kf_special art = kf_cast[p->id].skill;
    bool ranged = art==WAVE || art==ECHO || art==QUAKE;
    bool cast = !p->special_wait || p->power==KF_MAX_POWER;
    int wait = 17 - d*5 + roll(cpu, 7);
    if (cpu->cooldown) --cpu->cooldown;
    if (p->action==STUN || p->action==FALL || p->action==DOWNED) {
        cpu->held=0;
        cpu->thought=7-d*3;
        return (kf_keys){0};
    }
    if (p->action==SWING && p->connected && !p->blocked &&
        (p->move==LIGHT || p->move==ROUNDHOUSE || p->move==HEAVY) &&
        p->tick == p->tech.time.startup + 1 && roll(cpu,100)<15+34*d) {
        if (p->move==LIGHT) return choose(cpu,0,FOOT,wait);
        if (cast) return choose(cpu,0,ART,wait);
    }
    if (p->action==JUMP && p->vy<20 && gap<190 && !p->air_used)
        return choose(cpu,0,FOOT,wait);
    if (--cpu->thought > 0) return (kf_keys){cpu->held,0};
    int choice = roll(cpu,100);
    for (int i=0; i<KF_SHOTS; ++i) {
        const kf_shot *s=&b->shot[i];
        if (s->life && s->owner != side && abs(s->x-p->x)<220*KF_UNIT &&
            (s->x-p->x)*(s->vx>0?1:-1)<0 && choice < 28+27*d) {
            if (choice<24) return choose(cpu,ahead,UP,19);
            return choose(cpu,GUARD | (s->tech.level==LOW_HIT ? DOWN:0),0,22);
        }
    }
    if (o->action==SWING && o->tick >= 7-3*d && gap<215 &&
        choice<24+25*d && kd_frame(o->tech.time,(unsigned)o->tick)<=KD_ACTIVE) {
        unsigned low = o->tech.level==LOW_HIT && roll(cpu,100)<20+34*d ? DOWN:0;
        return choose(cpu,GUARD | low,0,wait);
    }
    if (gap>245) {
        if (cast && ranged && choice<47)
            return choose(cpu,0,ART,wait+15);
        if (choice>84 && gap<430)
            return choose(cpu,ahead,UP,21);
        return choose(cpu,ahead,0,wait);
    }
    if (p->action==SWING || p->action==DEFLECT)
        return choose(cpu,0,0,5);
    if (gap>166) {
        if (cast && (choice<47 || p->power==100))
            return choose(cpu,0,ART,wait);
        return choose(cpu,ahead,choice>86 ? UP : 0,wait-3);
    }
    if (cpu->cooldown) return choose(cpu,choice<50 ? back : 0,0,wait);
    if (o->y > 48*KF_UNIT && roll(cpu,100)<30+30*d)
        return choose(cpu,DOWN,HAND,wait);
    if (roll(cpu,100) < 34-13*d)
        return choose(cpu, choice<30 ? GUARD : choice<60 ? back : 0,0,wait);
    cpu->cooldown = 34-11*d+roll(cpu,14);
    if (gap<91 && (choice<13 || o->action==COVER))
        return choose(cpu,0,HAND|FOOT,wait);
    if (cast && (p->power==100 || choice<16))
        return choose(cpu,0,ART,wait);
    if (choice<32) return choose(cpu,DOWN,FOOT,wait);
    if (choice<59 && gap<130) return choose(cpu,0,HAND,wait);
    if (choice<78) return choose(cpu,ahead,HAND,wait);
    return choose(cpu,0,FOOT,wait);
}
