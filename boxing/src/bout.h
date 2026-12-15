#ifndef KILIX_BOXING_BOUT_H
#define KILIX_BOXING_BOUT_H

#include "cast.h"
#include "controller.h"
#include "kilix_duel.h"

/* All timing in 60 Hz simulation ticks. Positive x points right. */
enum { KB_SEED=0x27d12b77, KB_JUDGES=3, KB_ROUNDS=5, KB_GAS=1000,
       KB_POWER=100, KB_COUNT_BEAT=36, KB_GAP=164, KB_LOW=134, KB_HIGH=826,
       KB_PUNCHES=HAND|FOOT|ART, KB_NO_WINNER=-1, KB_SLIP=16, KB_TITLE=3 };
typedef enum kb_move {
    IDLE, STRAIGHT, REAR, HOOK, BODY, UPPER, SPECIAL, KB_MOVES
} kb_move;
typedef enum kb_style { OUTSIDE, PRESSURE, COUNTER, SLUGGER } kb_style;
typedef enum kb_action {
    STANCE, SHUFFLE, BOB, COVER, LOAD, LEAD, DRIVE_IN, LIFT, DIG, ARC,
    LEAN, SHELL, KNEEL, ROCKED, DOWNED, CHEER,
    BOUNCE, QUICK_STEP, SURGE, WEAVE, JAB_START, HIGH_JAB, HIGH_CROSS, SCOOP,
    ROPE_READY, ROPE_AIR, FOLDED, SITTING, STOOL, SPENT, RAISE_BELT, CHAMP
} kb_action;
typedef enum kb_phase { INTRO, LIVE, COUNTING, RESETTING, CORNER, FINISHED } kb_phase;
typedef enum kb_verdict { NO_RESULT, DECISION, KNOCKOUT, STOPPAGE } kb_verdict;
typedef enum kb_break { ICE, WATER, PLAN, KB_BREAKS } kb_break;
typedef enum kb_cue {
    SELECT, CONFIRM, CANCEL, ROUND_BELL, SWISH, LIGHT_HIT, HEAVY_HIT,
    BODY_HIT, CAUGHT, PARRY, DODGE, CRACK, SIGNATURE, DROP, STEP_IN,
    BAG_HIT, REBOUND, SKIP, MISS_BEAT, GOOD_BEAT, COUNT_BEAT, STAND_UP,
    FULL, TEN_LEFT, TRIPLE_BELL, CROWD, VICTORY, NEW_BEST, KB_EFFECTS
} kb_cue;
typedef enum kb_text {
    NOTHING, STRUCK, COUNTERED, CLEAN_BLOCK, CLEAN_DODGE, BROKEN,
    EXHAUSTED, CHARGED, COMBINATION, NEED_POWER
} kb_text;
typedef struct kb_card {
    const char *call, *ending;
    kb_style style;
    kb_move finisher;
} kb_card;
typedef struct kb_shot {
    const char *name;
    kd_timing time;
    int range, damage, cost, stun, push;
    kb_action pose;
} kb_shot;
typedef struct kb_stats {
    int thrown, landed, damage, guards, saves, counters, drops, best;
} kb_stats;
typedef struct kb_judge { int points[2]; } kb_judge;
typedef struct kb_round {
    kb_stats stats[2];
    kb_judge judge[KB_JUDGES];
} kb_round;
typedef struct kb_brain {
    uint32_t seed;
    int wait, time, follow, retreat, reaction, tell;
    kb_move plan, observed;
    int repetitions, memory;
    unsigned held;
} kb_brain;
typedef struct kb_boxer {
    int id, x, hp, max_hp, gas, power, rest, stun, guard_time, blocks;
    int lean, duck, step, rush, step_lock, exposed, winded;
    int combo, link, peak, drops, rise, target, attempt, boost, camp;
    bool high, low, bent, moving, connected, spent, ready, body_hurt;
    kb_move move, last;
    int elapsed, hit_flash, counter, notice_time;
    kb_text notice;
    kd_buffer queue;
    kd_history taps;
    kb_brain brain;
} kb_boxer;
typedef struct kb_fx {
    int x, distance, time, force;
    kb_move move;
    unsigned color;
} kb_fx;
typedef struct kb_match {
    kb_boxer p[2];
    kb_round cards[KB_ROUNDS];
    kb_judge totals[KB_JUDGES];
    kb_phase phase;
    kb_verdict verdict;
    int round, rounds, seconds, remaining, phase_time, scored, winner;
    int freeze, shake, down, age, level, choice[2], last_side;
    kb_fx fx[2];
    unsigned sounds;
    bool spar;
} kb_match;

extern const kb_card kb_roster[KF_COUNT];
extern const kb_shot kb_shots[KB_MOVES];
extern const char *const kb_styles[4], *const kb_corners[KB_BREAKS];
extern const char *const kb_venues[KF_WORLDS];

void kb_start(kb_match *m,int a,int b,int rounds,int seconds,uint32_t seed);
void kb_step(kb_match *m,kf_keys a,kf_keys b);
void kb_apply_camp(kb_boxer *p,int medal);
int kb_start_power(int medal);
void kb_judge_round(kb_match *m);
void kb_decide(kb_match *m);
kb_stats kb_totals(const kb_match *m,int side);
int kb_count_window(const kb_boxer *p);
int kb_count_cursor(const kb_match *m);
kf_keys kb_cpu(kb_match *m,int side,int level);
kb_move kb_command(kf_keys k);
kb_move kb_kind(const kb_boxer *p);
int kb_reach(const kb_boxer *p,kb_move move);
int kb_start_reach(const kb_boxer *p,kb_move move);
int kb_height(int id);
kb_action kb_pose(const kb_boxer *p,int age);
const char *kb_notice(const kb_boxer *p);
const char *kb_result(const kb_match *m);
int kb_grade(const kb_match *m,int side);

#endif
