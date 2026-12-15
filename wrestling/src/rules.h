#ifndef KW_RULES_H
#define KW_RULES_H

#include "mat.h"

static inline void sound(kw_match *m,kw_cue cue)
{
    m->sounds|=1u<<cue;
}

static inline int sign(int value)
{
    return (value>0)-(value<0);
}

static inline int axis(unsigned held,unsigned negative,unsigned positive)
{
    return !!(held&positive)-!!(held&negative);
}

static inline kd_point point(int x,int y)
{
    return (kd_point){x*U,y*U};
}

void kw_action(kw_fighter *p,kw_state state,int duration);
void kw_call(kw_match *m,const char *text,int time,unsigned color);
void kw_fx_at(kw_match *m,kw_fx type,kd_point pos,int z,int time,unsigned color);
void kw_impact(kw_match *m,int side,bool heavy,int height);
void kw_give(kw_match *m,int side,int amount);
void kw_damage(kw_match *m,int side,int base);
void kw_fall(kw_match *m,int side,int push,int down_time);
void kw_fall_end(kw_match *m,int winner,kw_reason reason);
void kw_lock(kw_match *m,int side,bool finisher);
void kw_cover(kw_match *m,int side,bool drag,bool submission);
void kw_link_step(kw_match *m,const kf_keys keys[2]);
void kw_move_step(kw_match *m,const kf_keys keys[2]);

#endif
