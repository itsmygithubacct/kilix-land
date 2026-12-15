#include "rules.h"

#include <stdlib.h>

static kd_point mix(kd_point a,kd_point b,int age,int duration)
{
    return (kd_point){kw_blend(a.x,b.x,age,duration),kw_blend(a.y,b.y,age,duration)};
}

static void pair_move(kw_match *m,int age,int duration)
{
    for (int i=0;i<2;++i)
        m->p[i].pos=mix(m->pair.start[i],m->pair.end[i],age,duration);
}

/* Keep the two centers together even when the action begins in a corner. */
static void place(kw_match *m,int dir,int gap,int offset)
{
    kw_link *l=&m->pair;
    int a=l->owner,b=1-a;
    kd_point p=m->p[a].pos,q=m->p[b].pos;
    int center=kf_clamp((p.x+q.x)/2+offset*U,mat.min.x+gap*U/2,mat.max.x-gap*U/2);
    int y=kf_clamp((p.y+q.y)/2,mat.min.y,mat.max.y);
    l->start[a]=p;
    l->start[b]=q;
    l->end[a]=(kd_point){center-dir*gap*U/2,y};
    l->end[b]=(kd_point){center+dir*gap*U/2,y};
}

static void link_init(kw_match *m,int side,kw_pair kind)
{
    int dir=m->p[side].dir;
    m->pair=(kw_link){.kind=kind,.owner=side,.dir=dir};
    for (int i=0;i<2;++i) {
        kw_fighter *p=&m->p[i];
        p->dir=i==side?dir:-dir;
        p->inputs=(kd_buffer){0};
        p->taps=(kd_history){0};
        p->chain=p->chain_time=p->message_time=0;
        p->invulnerable=0;
        kw_action(p,IDLE,0);
    }
    m->banner_time=0;
}

int kw_reversal_width(kw_throw move)
{
    return move==FINISHER?7:move==BOMB?16:11;
}

bool kw_can_reverse(const kw_link *l)
{
    return l->kind==WINDUP && !l->attempt && l->age>=l->duration-kw_reversal_width(l->move);
}

static void reverse(kw_match *m)
{
    int side=m->pair.owner;
    kw_fighter *p=&m->p[side],*q=&m->p[1-side];
    ++q->reversals;
    kw_call(m,"Reversal",49,team_colors[1-side]);
    kw_give(m,1-side,23);
    kw_action(p,STAGGER,31);
    p->velocity.x=-p->dir*4*U;
    kw_action(q,RECOVER,7);
    m->pair=(kw_link){0};
    m->freeze=4;
    kw_fx_at(m,FLASH,q->pos,89,20,team_colors[1-side]);
    sound(m,COUNTER);
}

static void windup(kw_match *m,kw_throw move,unsigned held)
{
    /* Quick knees and whips resolve before the power bomb reversal cue. */
    static const int time[THROWS]={25,28,38,20,19,25};
    kw_link *l=&m->pair;
    for (int i=0;i<2;++i) l->start[i]=m->p[i].pos;
    l->kind=WINDUP;
    l->age=0;
    l->duration=time[move];
    place(m,l->dir,move==KNEE_SMASH?76:84,0);
    l->move=move;
    int x=axis(held,LEFT,RIGHT),y=axis(held,UP,DOWN);
    if (!x && !y) x=l->dir;
    l->axis=(kd_point){x,y};
    const char *name=throw_names[move];
    if (move==FINISHER) {
        kw_fighter *p=&m->p[l->owner];
        p->pop=0;
        name=wrestlers[p->id].finisher;
        sound(m,CHARGE);
        m->roar=95;
        kw_fx_at(m,GLINT,p->pos,70,26,kf_cast[p->id].color);
    } else sound(m,LIFT);
    kw_call(m,name,l->duration+23,team_colors[l->owner]);
}

void kw_lock(kw_match *m,int side,bool finisher)
{
    /* A quick G then up+G can finish during the initial reach. Remember
     * the direction from that press, even if it is released by contact. */
    kd_command next=kd_take(&m->p[side].inputs,0);
    link_init(m,side,CLINCH);
    place(m,m->pair.dir,109,0);
    m->pair.duration=PAIR_WAIT;
    sound(m,CATCH);
    if (finisher) windup(m,FINISHER,0);
    else if (next.id) m->pair.queued=(kf_keys){next.context,next.id};
}

static void choose(kw_match *m,const kf_keys keys[2])
{
    kw_link *l=&m->pair;
    pair_move(m,l->age,5);
    kf_keys k=keys[l->owner];
    if (l->age>=5 && l->queued.tap && !(k.tap&(GUARD|ART|FOOT|HAND)))
        k=l->queued;
    unsigned held=k.held|k.tap;
    if ((k.tap&GUARD) && m->p[l->owner].pop==MAX_POP) windup(m,FINISHER,held);
    else if (k.tap&ART) windup(m,WHIP,held);
    else if (k.tap&HAND) windup(m,KNEE_SMASH,held);
    else if ((k.tap&FOOT) || l->age>=l->duration)
        windup(m,held&UP?SUPLEX:held&DOWN?BOMB:SLAM,held);
}

static void release_whip(kw_match *m)
{
    kw_link l=m->pair;
    kw_fighter *p=&m->p[l.owner],*q=&m->p[1-l.owner];
    kw_action(p,RECOVER,13);
    kw_action(q,WHIPPED,94);
    q->velocity=(kd_point){l.axis.x*10*U,l.axis.y*6*U};
    if (l.axis.x) q->dir=l.axis.x;
    q->rebound=false;
    q->invulnerable=7;
    kw_give(m,l.owner,12);
    sound(m,WHOOSH);
    m->pair=(kw_link){0};
}

static void release_knee(kw_match *m)
{
    int side=m->pair.owner;
    kw_fighter *p=&m->p[side],*q=&m->p[1-side];
    kw_damage(m,side,91);
    kw_action(p,RECOVER,14);
    /* Both can act together. A buffered chop beats an immediate re-grab. */
    kw_action(q,STAGGER,14);
    q->velocity.x=p->dir*4*U;
    kw_impact(m,side,false,72);
    m->pair=(kw_link){0};
}

static void begin_toss(kw_match *m)
{
    kw_link *l=&m->pair;
    kw_fighter *p=&m->p[l->owner];
    ++p->throws;
    l->kind=TOSS;
    l->age=0;
    l->duration=l->move==FINISHER?52:l->move==BOMB?39:l->move==SUPLEX?32:28;
    kw_style style=wrestlers[p->id].style;
    bool special=l->move==FINISHER;
    if (special) ++p->specials;
    bool back=l->move==SUPLEX || (special && style==TECH);
    int offset=back?-97:special && style==EXPRESS?172:26;
    place(m,back?-l->dir:l->dir,special && style==FLYER?44:83,l->dir*offset);
    m->banner_time=l->duration+14;
    sound(m,LAUNCH);
}

static void finish_toss(kw_match *m)
{
    kw_link l=m->pair;
    int i=l.owner;
    kw_fighter *p=&m->p[i],*q=&m->p[1-i];
    bool special=l.move==FINISHER;
    int base=special?344:l.move==BOMB?221:l.move==SUPLEX?182:155;
    if (wrestlers[p->id].style==TECH && !special) base+=12;
    kw_damage(m,i,base);
    p->dir=sign(q->pos.x-p->pos.x);
    q->dir=-p->dir;
    kw_action(p,RECOVER,special?22:17);
    kw_action(q,DOWNED,special?122:64+(100-kw_stamina(q))/2);
    q->grounded=false;
    kw_impact(m,i,true,18);
    m->pair=(kw_link){0};
    if (special) {
        m->shake=18;
        m->flash=7;
        m->freeze=10;
        sound(m,CROWD);
        kw_fx_at(m,GLINT,q->pos,40,32,kf_cast[p->id].color);
    }
}

static void toss(kw_match *m)
{
    kw_link *l=&m->pair;
    int t=l->age,n=l->duration;
    kw_fighter *p=&m->p[l->owner],*q=&m->p[1-l->owner];
    kw_style style=wrestlers[p->id].style;
    bool special=l->move==FINISHER;
    bool flyer=special && style==FLYER;
    int rise=n/3,drop=n*2/3;
    int height=kw_human_height(p->id)-17;
    kd_point center=mix(l->start[l->owner],l->end[l->owner],t,n);
    p->pos=center;
    if (flyer) {
        q->pos=mix(l->start[1-l->owner],l->end[1-l->owner],t,rise);
        p->z=kw_parabola(t,n,142);
        q->z=0;
    } else {
        if (special && style==POWER) p->z=kw_parabola(t,n,39);
        if (special && style==EXPRESS) {
            if (t%5==0) kw_fx_at(m,PUFF,p->pos,0,17,0xfff7dd);
            p->z=kw_parabola(t,n,14);
        }
        if (t<=rise) {
            q->pos=mix(l->start[1-l->owner],center,t,rise);
            q->z=kw_blend(0,height,t,rise)+p->z;
        } else if (t<=drop) {
            q->pos=center;
            q->z=height+p->z;
        } else {
            q->pos=mix(center,l->end[1-l->owner],t-drop,n-drop);
            q->z=height-height*(t-drop)*(t-drop)/((n-drop)*(n-drop))+p->z;
        }
    }
    if (t==drop) sound(m,WHOOSH);
    if (t>=n) finish_toss(m);
}

/* Each direction is shown once. Both players get the entire beat to
 * answer and their scores settle simultaneously, independent of order. */
static void prompt(kw_match *m)
{
    kw_link *l=&m->pair;
    unsigned skip=kf_random(&m->seed)%(LOCK_BEATS-(unsigned)l->count);
    for (unsigned bit=LEFT;bit<=DOWN;bit<<=1) {
        if (bit&l->used) continue;
        if (skip) { --skip; continue; }
        l->arrow=bit;
        l->used|=bit;
        break;
    }
    l->answered=l->correct=0;
    sound(m,STEP_IN);
}

static void ground_hold(kw_match *m)
{
    kw_link *l=&m->pair;
    kw_fighter *q=&m->p[1-l->owner];
    l->kind=l->submission?SUBMISSION:COVER;
    l->age=0;
    l->count=0;
    l->attempt=false;
    if (l->submission) {
        l->duration=COUNT_TICKS*LOCK_BEATS;
        l->pressure=wrestlers[m->p[l->owner].id].style==TECH?55:52;
        prompt(m);
    } else {
        l->target=28+(int)(kf_random(&m->seed)%6);
        l->window=3+kw_stamina(q)*11/100;
        if (m->ai[l->owner].rookie && l->window<9) l->window=9;
        l->duration=COUNT_TICKS*3;
    }
    if (kw_on_ropes(q)) l->duration=24;
    place(m,l->dir,l->submission?73:35,l->dir*15);
    sound(m,CATCH);
}

void kw_cover(kw_match *m,int side,bool drag,bool submission)
{
    link_init(m,side,DRAG);
    m->pair.submission=submission;
    if (drag) {
        kw_link *l=&m->pair;
        place(m,l->dir,58,0);
        l->duration=29;
        for (int i=0;i<2;++i) {
            l->end[i].x=l->end[i].x*2/3;
            l->end[i].y=l->end[i].y*2/3;
        }
        kw_call(m,"Pull in",28,team_colors[side]);
        sound(m,STEP_IN);
    } else ground_hold(m);
}

bool kw_kick_window(const kw_link *l)
{
    return l->kind==COVER && l->duration>=COUNT_TICKS && !l->attempt &&
           abs(l->age%COUNT_TICKS-l->target)<=l->window;
}

static void break_cover(kw_match *m,bool rope)
{
    int side=m->pair.owner;
    kw_fighter *p=&m->p[side],*q=&m->p[1-side];
    kw_action(p,RECOVER,rope?13:25);
    p->velocity.x=-p->dir*3*U;
    /* Every broken hold guarantees a stand-up, including at the ropes. */
    kw_action(q,RISING,17);
    q->invulnerable=29;
    if (rope) {
        kw_call(m,"Rope break",40,0xffcf36);
    } else {
        ++q->escapes;
        kw_call(m,m->pair.submission?"Lock broken":"Kick out",49,team_colors[1-side]);
        kw_give(m,1-side,18);
    }
    m->pair=(kw_link){0};
    m->freeze=4;
    m->roar=62;
    kw_fx_at(m,SPARK,q->pos,32,18,team_colors[1-side]);
    sound(m,ESCAPE);
}

static void submission(kw_match *m,const kf_keys keys[2])
{
    kw_link *l=&m->pair;
    int a=l->owner,b=1-a;
    for (int i=0;i<2;++i) {
        unsigned key=keys[i].tap&(LEFT|RIGHT|UP|DOWN);
        if (!key || (l->answered&(1u<<i))) continue;
        l->answered|=1u<<i;
        if (key==l->arrow) {
            l->correct|=1u<<i;
            kw_fx_at(m,GLINT,m->p[i].pos,65,14,team_colors[i]);
            sound(m,ACCEPT);
        } else sound(m,MISS);
    }
    if (++l->age%COUNT_TICKS) return;
    ++l->count;
    int edge=!!(l->correct&(1u<<a))-!!(l->correct&(1u<<b));
    /* Even at zero stamina, matching every prompt guarantees escape.
     * An unattended hold can never beat an unattended defender. */
    l->pressure+=edge*21+11-kw_stamina(&m->p[b])/5;
    if (l->pressure>=100) {
        ++m->p[a].submissions;
        sound(m,MAT_SLAP);
        kw_fall_end(m,a,TAP_OUT);
    } else if (l->pressure<=0 || l->count==LOCK_BEATS) break_cover(m,false);
    else prompt(m);
}

static void count(kw_match *m,const kf_keys keys[2])
{
    kw_link *l=&m->pair;
    int side=l->owner;
    pair_move(m,l->age,7);
    if (l->duration<COUNT_TICKS) {
        if (++l->age>=l->duration) break_cover(m,true);
        return;
    }
    if (l->submission) { submission(m,keys); return; }
    if (!l->attempt && (keys[1-side].tap&HAND)) {
        if (kw_kick_window(l)) { break_cover(m,false); return; }
        l->attempt=true;
        sound(m,MISS);
    }
    if (++l->age%COUNT_TICKS==0) {
        sound(m,MAT_SLAP);
        m->shake=5;
        ++l->count;
        if (l->count==3) {
            ++m->p[side].pins;
            kw_fall_end(m,side,PINFALL);
            return;
        }
        l->attempt=false;
        l->target=22+(int)(kf_random(&m->seed)%12);
        m->roar=44;
    }
}

void kw_link_step(kw_match *m,const kf_keys keys[2])
{
    kw_link *l=&m->pair;
    if (l->kind==COVER || l->kind==SUBMISSION) {
        count(m,keys);
        return;
    }
    if (l->kind==WINDUP && (keys[1-l->owner].tap&GUARD) && !l->attempt) {
        if (kw_can_reverse(l)) { reverse(m); return; }
        l->attempt=true;
        sound(m,MISS);
    }
    ++l->age;
    switch(l->kind) {
    case CLINCH: choose(m,keys); break;
    case WINDUP:
        pair_move(m,l->age,8);
        if (l->age>=l->duration) {
            if (l->move==WHIP) release_whip(m);
            else if (l->move==KNEE_SMASH) release_knee(m);
            else begin_toss(m);
        }
        break;
    case TOSS: toss(m); break;
    case DRAG:
        pair_move(m,l->age,l->duration);
        if (l->age>=l->duration) ground_hold(m);
        break;
    case COVER: case SUBMISSION: case SEPARATE: break;
    }
}
