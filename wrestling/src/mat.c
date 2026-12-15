#include "rules.h"

#include <stdlib.h>

const kd_floor mat={{-MAT_X*U,-MAT_Y*U},{MAT_X*U,MAT_Y*U}};

int kw_stamina(const kw_fighter *p)
{
    return p->hp*100/kf_cast[p->id].life;
}

int kw_human_height(int id)
{
    return kf_cast[id].height*84/100;
}

int kw_walk_speed(int id)
{
    return 28+kf_cast[id].speed/2;
}

int kw_blend(int start,int end,int age,int duration)
{
    return start+(end-start)*kf_clamp(age,0,duration)/duration;
}

int kw_parabola(int age,int duration,int peak)
{
    int t=kf_clamp(age,0,duration);
    return 4*peak*t*(duration-t)/(duration*duration);
}

bool kw_reach(const kw_fighter *p,const kw_fighter *q,int x,int y)
{
    return kd_in_range(p->pos,q->pos,point(x,y));
}

bool kw_corner(const kw_fighter *p)
{
    unsigned e=kd_edges(mat,p->pos,point(52,35));
    return (e&(KD_LEFT|KD_RIGHT)) && (e&(KD_FAR|KD_NEAR));
}

bool kw_on_ropes(const kw_fighter *p)
{
    return kd_edges(mat,p->pos,point(34,12))!=0;
}

bool kw_ready(const kw_fighter *p)
{
    return p->state==IDLE || p->state==WALK || p->state==SPRINT ||
           p->state==BLOCKING;
}

bool kw_can_cover(const kw_fighter *p,const kw_fighter *q)
{
    return q->state==DOWNED && kw_reach(p,q,125,48);
}

void kw_action(kw_fighter *p,kw_state state,int duration)
{
    p->state=state;
    p->age=0;
    p->duration=duration;
    p->velocity=(kd_point){0};
    p->z=0;
    p->parry=0;
    p->move=NO_MOVE;
    p->connected=false;
    if (state==STAGGER || state==FALLING || state==DOWNED || state==RISING) {
        p->inputs=(kd_buffer){0};
        p->chain=p->chain_time=0;
    }
}

void kw_call(kw_match *m,const char *text,int time,unsigned color)
{
    m->banner=text;
    m->banner_time=time;
    m->banner_color=color;
}

void kw_fx_at(kw_match *m,kw_fx type,kd_point pos,int z,int life,unsigned color)
{
    unsigned n=m->fx_write++%MAX_EFFECTS;
    m->fx[n]=(kw_particle){type,pos,z,0,life,color,m->tick*3749u+n*829u};
}

void kw_give(kw_match *m,int side,int amount)
{
    kw_fighter *p=&m->p[side];
    if (p->pop>=MAX_POP) return;
    p->pop=kf_clamp(p->pop+amount,0,MAX_POP);
    if (p->pop==MAX_POP) {
        sound(m,HYPE);
        kw_fx_at(m,GLINT,p->pos,60,25,0xffcf46);
    }
}

void kw_damage(kw_match *m,int side,int base)
{
    kw_fighter *p=&m->p[side],*q=&m->p[1-side];
    int amount=base*kf_cast[p->id].strength/100;
    p->damage+=amount;
    ++p->hits;
    q->hp=kf_clamp(q->hp-amount,0,kf_cast[q->id].life);
    kw_give(m,side,4+base/11);
    kw_give(m,1-side,4+base/16);
}

void kw_impact(kw_match *m,int side,bool heavy,int height)
{
    kw_fighter *q=&m->p[1-side];
    m->shake=heavy?12:5;
    m->freeze=heavy?6:3;
    if (heavy) {
        m->flash=4;
        m->roar=70;
        kw_fx_at(m,RING_WAVE,q->pos,0,21,team_colors[side]);
    }
    kw_fx_at(m,IMPACT,q->pos,height,heavy?16:11,heavy?0xffbf2a:0xfff4ad);
    sound(m,heavy?THUD:SMACK);
}

void kw_fall(kw_match *m,int side,int push,int down_time)
{
    kw_fighter *p=&m->p[side];
    kw_action(p,FALLING,15);
    p->velocity.x=push;
    p->fall_time=down_time+(100-kw_stamina(p))/3;
    p->grounded=false;
    p->rebound=false;
}

static void next_round(kw_match *m)
{
    ++m->fall;
    if (m->rule!=IRON || m->fall==1) m->remaining=m->seconds*KF_HZ;
    m->phase=m->practice?LIVE:INTRO;
    m->winner=-1;
    m->next_fall=false;
    m->phase_tick=m->freeze=m->roar=m->flash=m->shake=m->rope_time=m->banner_time=0;
    m->pair=(kw_link){0};
    m->reason=NO_RESULT;
    for (int i=0;i<MAX_EFFECTS;++i) m->fx[i]=(kw_particle){0};
    for (int i=0;i<2;++i) {
        kw_fighter *p=&m->p[i];
        int d=i?-1:1;
        kw_fighter reset={
            .id=p->id,.pos=point(-152*d,0),.dir=d,
            .hp=kf_cast[p->id].life,.trail=kf_cast[p->id].life,
            .pop=m->practice?MAX_POP:0,
            .hits=p->hits,.chain_best=p->chain_best,
            .throws=p->throws,.reversals=p->reversals,.pins=p->pins,
            .escapes=p->escapes,.specials=p->specials,.dives=p->dives,
            .submissions=p->submissions
        };
        *p=reset;
        /* Consecutive outputs of the same generator can synchronize if
         * one opponent draws an extra number during a clash. */
        uint32_t salt=i?0x91c68b87u:0xd1ab0935u;
        m->ai[i]=(kw_ai){.seed=kf_random(&m->seed)^salt};
    }
}

void kw_init_match(kw_match *m,int a,int b,int stage,kw_rules rule,
                   int seconds,bool practice,uint32_t seed)
{
    *m=(kw_match){.stage=stage,.seconds=seconds,.rule=rule,
                  .practice=practice,.seed=seed};
    m->p[0].id=a;
    m->p[1].id=b;
    next_round(m);
}

void kw_fall_end(kw_match *m,int winner,kw_reason reason)
{
    if (m->practice) {
        kw_call(m,reason==TAP_OUT?"Tap out":"Three count",65,team_colors[winner]);
        m->pair=(kw_link){0};
        kw_action(&m->p[winner],RECOVER,18);
        kw_action(&m->p[1-winner],RISING,20);
        m->p[1-winner].hp=kf_cast[m->p[1-winner].id].life;
        sound(m,BELL);
        return;
    }
    if (reason==PINFALL || reason==TAP_OUT || m->rule!=IRON) {
        if (winner>=0) ++m->scores[winner];
        m->next_fall=(m->rule==IRON && m->remaining>0) ||
            (m->rule==BEST_OF_THREE && m->scores[0]<2 && m->scores[1]<2);
    }
    if (m->rule==IRON && !m->next_fall) {
        int diff=m->scores[0]-m->scores[1];
        winner=diff==0?-1:diff<0;
        reason=diff==0?DRAW:POINTS;
    }
    m->phase=VERDICT;
    m->phase_tick=0;
    m->winner=winner;
    m->reason=reason;
    m->pair=(kw_link){0};
    m->banner_time=0;
    m->roar=120;
    sound(m,BELL);
    sound(m,CROWD);
    if (!m->next_fall && winner>=0) sound(m,FANFARE);
    for (int i=0;i<2;++i) {
        kw_fighter *p=&m->p[i];
        kw_action(p,i==winner?CELEBRATE:winner<0?IDLE:DOWNED,0);
        if (i==winner) {
            kw_fighter *q=&m->p[1-i];
            p->origin=p->pos;
            p->dir=q->pos.x>=0?1:-1;
            p->target=(kd_point){q->pos.x-p->dir*181*U,kf_clamp(p->pos.y,-46*U,26*U)};
        }
    }
}

static void time_decision(kw_match *m)
{
    if (m->practice || m->phase!=LIVE) return;
    /* The bell waits for a cover or committed throw already in progress. */
    if (m->remaining || m->pair.kind!=SEPARATE) return;
    int a=m->p[0].hp*kf_cast[m->p[1].id].life;
    int b=m->p[1].hp*kf_cast[m->p[0].id].life;
    if (a==b) { a=m->p[0].damage; b=m->p[1].damage; }
    kw_fall_end(m,a==b?-1:a<b,a==b?DRAW:POINTS);
}

void kw_step_match(kw_match *m,const kf_keys keys[2])
{
    m->sounds=0;
    if (m->phase==COMPLETE) return;
    ++m->tick;
    ++m->phase_tick;
    if (m->shake) --m->shake;
    if (m->flash) --m->flash;
    if (m->roar) --m->roar;
    if (m->rope_time) --m->rope_time;
    if (m->banner_time) --m->banner_time;
    for (int i=0;i<MAX_EFFECTS;++i)
        if (m->fx[i].age<m->fx[i].life) ++m->fx[i].age;

    if (m->phase==INTRO) {
        if (m->phase_tick==1) sound(m,CROWD);
        if (m->phase_tick>=WALK_IN || ((keys[0].tap|keys[1].tap)&(OK|HAND))) {
            m->phase=LIVE;
            m->phase_tick=0;
            kw_call(m,"Wrestle",38,0xffd037);
            sound(m,BELL);
        }
        return;
    }
    if (m->phase==VERDICT) {
        if (m->winner>=0) {
            kw_fighter *p=&m->p[m->winner];
            p->pos.x=kw_blend(p->origin.x,p->target.x,m->phase_tick,24);
            p->pos.y=kw_blend(p->origin.y,p->target.y,m->phase_tick,24);
        }
        if (m->phase_tick>=DECISION || (m->phase_tick>36 &&
            ((keys[0].tap|keys[1].tap)&(OK|HAND)))) {
            if (m->next_fall) next_round(m);
            else m->phase=COMPLETE;
        }
        return;
    }

    for (int i=0;i<2;++i) {
        kw_fighter *p=&m->p[i];
        if (p->hp>p->trail) p->trail=p->hp;
        if (p->trail>p->hp) p->trail-=kf_clamp((p->trail-p->hp)/12,1,9);
        /* A cover entered during the descent or the landing freeze must
         * survive the thrower's full recovery, even after a finisher. */
        bool landing=m->pair.kind==TOSS && m->pair.owner==i &&
                     m->pair.age>=m->pair.duration*2/3;
        if (m->pair.kind==SEPARATE || landing) {
            bool follow=landing || (p->state==RECOVER && m->p[1-i].state==DOWNED);
            unsigned bit=keys[i].tap&(landing?FOOT|ART:FOOT|HAND|ART);
            if (bit) kd_push(&p->inputs,(kd_command){
                (uint16_t)(bit&FOOT?FOOT:bit&ART?ART:HAND),
                (uint16_t)(keys[i].held|keys[i].tap),(uint16_t)(follow?27:10)});
        }
    }
    if (m->freeze) {
        for (int i=0;i<2;++i)
            if (keys[i].tap&GUARD) m->p[i].guard_queued=true;
        --m->freeze;
        return;
    }
    kf_keys active[2]={keys[0],keys[1]};
    for (int i=0;i<2;++i) {
        kw_fighter *p=&m->p[i];
        if (p->guard_queued) active[i].tap|=GUARD;
        p->guard_queued=false;
        if (p->message_time) --p->message_time;
        if (p->invulnerable) --p->invulnerable;
        if (p->cooldown) --p->cooldown;
        if (p->parry) --p->parry;
        if (p->chain_time && !--p->chain_time) p->chain=0;
        if (m->practice) {
            p->pop=MAX_POP;
            if (p->state==IDLE && p->age>80 && m->pair.kind==SEPARATE)
                p->hp=kf_cast[p->id].life;
        }
    }
    /* Charge this tick before resolving a fall. A finish on the buzzer
     * uses the final score, while a hold already in progress plays out. */
    if (!m->practice && m->remaining>0 && --m->remaining<=KF_HZ*10 && m->remaining%KF_HZ==0)
        sound(m,WARNING);
    if (m->pair.kind!=SEPARATE) kw_link_step(m,active);
    else kw_move_step(m,active);
    time_decision(m);
}
