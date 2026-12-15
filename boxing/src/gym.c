#include "gym.h"

#include <stdlib.h>

const char *const kb_lessons[]={"Heavy bag","Speed bag","Jump rope","Defense","Free sparring","Boxing school"};
const char *const kb_medals[]={"In training","Bronze","Silver","Gold"};
const char *const kb_drill_hint[]={
    "Throw each combination from top to bottom.",
    "Alternate jab and cross as the marker hits center.",
    "Tap Up as the marker crosses the sweet spot.",
    "Follow the defense cue. Then punch back.",
    "Choose a partner. Try every punch at your own pace.",
    "Learn the controls in eight guided lessons. No time limit."
};
const char *const kb_dummy[]={"Stand","Guard high","Guard low","Jabs","Body shots","Fight back"};
const char *const kb_marks[]={"","Good","Perfect","Early","Late","Try again","Counter"};
const char *const kb_commands[]={"","F","G","H","S + F","W + H","R + H"};
const char *const kb_defend[]={"R   Guard high","S + R   Guard low","S   Duck","W   Slip"};
const int kb_goals[KB_DRILLS][3]={
    {1000,2500,4800},{1200,3100,5600},{1200,2900,5100},{700,1750,3400}
};

int kb_medal(int lesson,int score)
{
    if (lesson<0 || lesson>=KB_DRILLS) return 0;
    int n=0;
    while (n<3 && score>=kb_goals[lesson][n]) n++;
    return n;
}

static void sequence(kb_gym *g)
{
    static const kb_move combos[][KB_CHAIN]={
        {STRAIGHT,REAR},{STRAIGHT,REAR,HOOK},{STRAIGHT,BODY,UPPER},
        {BODY,REAR,HOOK},{STRAIGHT,STRAIGHT,REAR,HOOK},
        {BODY,BODY,UPPER,HOOK},{STRAIGHT,REAR,BODY,UPPER},
        {STRAIGHT,BODY,HOOK,REAR,UPPER}
    };
    int index=g->combo<4?g->combo:3+(int)(kf_random(&g->rng)%5u);
    g->length=0;
    for (int i=0;i<KB_CHAIN;i++) {
        g->chain[i]=combos[index][i];
        if (g->chain[i]!=IDLE) g->length++;
    }
    g->cursor=0;
}

static void next_beat(kb_gym *g)
{
    int rate=kf_clamp(g->time/(5*KF_HZ),0,5);
    g->attempted=false;
    g->tick=0;
    switch (g->lesson) {
    case HEAVY: g->period=170-rate*10; break;
    case SPEED: g->period=44-4*rate; break;
    case ROPE: g->period=48-4*rate; break;
    case DEFENSE:
        g->period=112-6*rate;
        g->answer=g->beat<4?g->beat:(int)(kf_random(&g->rng)%4u);
        break;
    case SPARRING: case SCHOOL: case KB_GYM_ITEMS: break;
    }
}

void kb_train(kb_gym *g,kb_lesson lesson,uint32_t seed)
{
    *g=(kb_gym){.lesson=lesson,.rng=seed,.time=-90};
    sequence(g);
    next_beat(g);
}

int kb_window(const kb_gym *g)
{
    if (g->lesson==DEFENSE) return 13;
    return kf_clamp(g->period/5,6,9);
}

static void result(kb_gym *g,kb_mark mark)
{
    g->rating=mark;
    g->flash=19;
    if (mark==GOOD || mark==PERFECT) {
        g->hits++;
        g->streak++;
        if (g->streak>g->peak) g->peak=g->streak;
        g->perfect+=mark==PERFECT;
        g->score+=75+5*kf_clamp(g->streak,0,12)+(mark==PERFECT?40:0);
        if (g->streak%10==0) g->sounds|=1u<<GOOD_BEAT;
    } else {
        g->misses++;
        g->streak=0;
        g->sounds|=1u<<MISS_BEAT;
    }
}

static void heavy_bag(kb_gym *g,kf_keys k)
{
    kb_move move=kb_command(k);
    if (move && !g->cooldown) {
        g->action=14;
        g->pose=kb_shots[move].pose;
        g->cooldown=7;
        g->sounds|=1u<<BAG_HIT;
        if (move==g->chain[g->cursor]) {
            result(g,g->tick<40?PERFECT:GOOD);
            if (++g->cursor==g->length) {
                g->combo++;
                g->score+=100;
                g->sounds|=1u<<GOOD_BEAT;
                sequence(g);
            }
            next_beat(g);
        } else result(g,WRONG);
    }
    if (g->tick>=g->period) {
        result(g,LATE);
        g->cursor=0;
        next_beat(g);
    }
}

static void rhythm(kb_gym *g,kf_keys k)
{
    bool rope=g->lesson==ROPE;
    int delta=g->tick-g->period/2;
    unsigned tap=k.tap&(rope?UP:KB_PUNCHES);
    unsigned target=rope?UP:g->beat%2?FOOT:HAND;
    if (!g->attempted && tap) {
        if (rope) g->jump=22;
        else {
            g->action=13;
            g->pose=tap==HAND?LEAD:DRIVE_IN;
        }
        if (tap!=target) result(g,WRONG);
        else if (delta < -kb_window(g)) result(g,EARLY);
        else if (delta>kb_window(g)) result(g,LATE);
        else {
            result(g,abs(delta)<=3?PERFECT:GOOD);
            g->sounds|=1u<<(rope?SKIP:REBOUND);
        }
        g->attempted=true;
    }
    if (delta>kb_window(g) && !g->attempted) {
        result(g,LATE);
        g->attempted=true;
    }
}

static void defense(kb_gym *g,kf_keys k)
{
    int delta=g->tick-g->period/2;
    unsigned hold=k.held|k.tap;
    int stance=hold&GUARD?(hold&DOWN?1:0):hold&DOWN?2:hold&UP?3:-1;
    if (k.tap&(GUARD|UP|DOWN)) g->cooldown=14;
    if (!g->action) {
        static const kb_action poses[]={COVER,SHELL,BOB,LEAN};
        g->pose=stance>=0?poses[stance]:STANCE;
    }
    if (delta==-10) g->sounds|=1u<<SWISH;
    if (delta==0) {
        if (stance==g->answer || (g->answer==3 && g->pose==LEAN && g->action)) {
            result(g,g->cooldown?PERFECT:GOOD);
            g->sounds|=1u<<PARRY;
            g->counter=30;
        } else {
            result(g,WRONG);
            g->pose=ROCKED;
            g->action=12;
        }
    } else if (delta<0 && (k.tap&UP)) {
        g->pose=LEAN;
        g->action=15;
    } else if (g->counter && (k.tap&KB_PUNCHES)) {
        g->pose=kb_shots[kb_command(k)].pose;
        g->action=14;
        g->counter=0;
        g->score+=100;
        g->rating=BONUS;
        g->flash=18;
        g->sounds|=1u<<LIGHT_HIT;
    }
}

void kb_work(kb_gym *g,kf_keys k)
{
    g->sounds=0;
    if (g->time>=KB_DRILL_TICKS || g->lesson>=SPARRING) return;
    if (g->time<0) {
        if (k.tap&OK) g->time=-1;
        if (++g->time==0) g->sounds|=1u<<ROUND_BELL;
        return;
    }
    if (g->cooldown) g->cooldown--;
    if (g->action) g->action--;
    if (g->counter) g->counter--;
    if (g->jump) g->jump--;
    if (g->flash) g->flash--;
    if (g->lesson==HEAVY) heavy_bag(g,k);
    else if (g->lesson==DEFENSE) defense(g,k);
    else rhythm(g,k);
    if (++g->time==KB_DRILL_TICKS) g->sounds|=1u<<TRIPLE_BELL;
    if (++g->tick>=g->period && g->lesson!=HEAVY) {
        g->beat++;
        next_beat(g);
    }
}

kf_keys kb_partner(kb_match *m,int dummy)
{
    if (dummy==5) return kb_cpu(m,1,1);
    kf_keys k={0};
    if (dummy==1 || dummy==2) k.held=GUARD|(dummy==2?DOWN:0u);
    if (dummy==3 || dummy==4) {
        if (m->p[1].x-m->p[0].x>202) k.held=LEFT;
        else if (m->phase==LIVE && m->phase_time%84==0) {
            k.tap=HAND;
            if (dummy==4) k.held=DOWN;
        }
    }
    return k;
}
