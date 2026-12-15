#include "game.h"

/* No timer and no scoring. Teach one action at a time with the ordinary
 * sparring simulation, including range, guard height, cancels and hit stop. */
const char *const kb_class_names[KB_CLASSES]={
    "Jab","One-two","Body shot","Uppercut","High guard","Low guard","Counter","Signature"
};
const char *const kb_instructions[KB_CLASSES]={
    "Hold D to move closer. Tap F at the red line.",
    "Tap F to jab. Tap G as the jab lands for a one-two.",
    "Beat a high guard. Hold S and tap F.",
    "Catch a duck. Hold W and tap H at close range.",
    "Hold R to block the high punch.",
    "Hold S and R together to block the body shot.",
    "Tap W when the punch starts. Then tap F to counter.",
    "Full power! Hold R and tap H to throw your signature."
};

void kb_lesson_start(kb_game *g,int index)
{
    g->school=(kb_school){.index=index};
    g->venue=0;
    kb_match *m=&g->match;
    kb_start(m,g->fighter[0],g->fighter[1],1,30,kf_random(&g->rng));
    m->spar=true;
    m->phase=LIVE;
    m->p[0].x=index==0?296:390;
    m->p[1].x=index==0?613:570;
    m->p[0].power=index==7?KB_POWER:0;
    g->ranges=index==0;
}

static kf_keys teacher(kb_game *g)
{
    kb_match *m=&g->match;
    kb_boxer *coach=m->p+1;
    int index=g->school.index;
    int time=m->phase_time%125;
    unsigned held=0,tap=0;
    if (index==2) held=GUARD;
    if (index==3) held=DOWN;
    if (index>=4 && index<=6) {
        if (coach->x-m->p[0].x>202) held=LEFT;
        if (time>=37 && time<64 && !coach->stun && !coach->move) {
            coach->brain.tell=64-time;
            coach->brain.plan=index==5?BODY:REAR;
        } else {
            coach->brain.tell=0;
            coach->brain.plan=IDLE;
        }
        if (time==64) {
            held=index==5?DOWN:0;
            tap=index==5?HAND:FOOT;
        }
    }
    return (kf_keys){held,tap};
}

static bool goal(kb_game *g)
{
    const kb_match *m=&g->match;
    const kb_boxer *p=m->p;
    const kb_stats *stats=m->cards[0].stats;
    bool hit=(m->sounds&((1u<<LIGHT_HIT)|(1u<<HEAVY_HIT)|(1u<<BODY_HIT))) && !m->last_side;
    switch (g->school.index) {
    case 0: return hit && p->last==STRAIGHT;
    case 1: return hit && p->last==REAR && g->school.previous==STRAIGHT && p->combo>=2;
    case 2: return hit && p->last==BODY;
    case 3: return hit && p->last==UPPER;
    case 4: case 5: return stats->guards>0;
    case 6:
        if ((m->sounds&(1u<<DODGE)) && p->lean) g->school.slipped=true;
        if (hit && g->school.slipped && p->notice==COUNTERED) return true;
        if (!p->counter) g->school.slipped=false;
        return false;
    case 7: return hit && p->last==SPECIAL;
    default: return false;
    }
}

void kb_school_step(kb_game *g,kf_keys keys)
{
    kb_school *s=&g->school;
    if (s->index==KB_CLASSES) {
        if (keys.tap&(HAND|OK)) kb_open(g,GYM,SCHOOL);
        else if (keys.tap&RESET) kb_lesson_start(g,0);
        return;
    }
    if (keys.tap&RESET) { kb_lesson_start(g,s->index); return; }
    if (keys.tap&BOXES) g->ranges=!g->ranges;
    kb_match *m=&g->match;
    if (s->praise) {
        kb_step(m,(kf_keys){0},(kf_keys){0});
        if (--s->praise==0) {
            if (s->index+1==KB_CLASSES) {
                s->index=KB_CLASSES;
                g->sounds=1u<<VICTORY;
            } else kb_lesson_start(g,s->index+1);
        }
        return;
    }
    if (s->index==7 && !m->p[0].move) m->p[0].power=KB_POWER;
    s->previous=m->p[0].last;
    kf_keys b=teacher(g);
    kb_step(m,keys,b);
    g->sounds=m->sounds;
    if (goal(g)) {
        s->praise=54;
        g->sounds|=1u<<GOOD_BEAT;
    }
}
