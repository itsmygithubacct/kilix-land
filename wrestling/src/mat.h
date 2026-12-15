#ifndef KILIX_WRESTLING_MAT_H
#define KILIX_WRESTLING_MAT_H

#include "cast.h"
#include "controller.h"
#include "kilix_duel.h"
#include "kilix_duel_floor.h"

/* Positions are in sixteenths of a ring unit. Both axes are centered.
 * Positive y means toward the camera. Elevation never changes depth. */
enum {
    U=16, MAT_X=344, MAT_Y=112, MAX_POP=100, COUNT_TICKS=48, LOCK_BEATS=4,
    WALK_IN=96, DECISION=130, PAIR_WAIT=66, MAX_EFFECTS=20,
    KW_SEED=0x7354ac, KW_STAGES=KF_WORLDS
};

typedef enum kw_pose {
    STANCE, STRIDE, RUNNING, SHOULDER, REACH, CROUCHED, HOIST, DRIVE_DOWN,
    SPLASH, BOOTS, FLAT, ARCH, PRESS, KNEEL, PERCH, BELT, KW_POSES
} kw_pose;

typedef enum kw_state {
    IDLE, WALK, SPRINT, BLOCKING, ATTACK, STAGGER, FALLING, DOWNED,
    RISING, RECOVER, WHIPPED, CELEBRATE
} kw_state;
typedef enum kw_move {
    NO_MOVE, CHOP, FOREARM, BIG_BOOT, GRAB, TACKLE, DROPKICK, DIVE,
    ELBOW, SPECIAL, MOVES
} kw_move;

typedef enum kw_pair {
    SEPARATE, CLINCH, WINDUP, TOSS, COVER, DRAG, SUBMISSION
} kw_pair;
typedef enum kw_throw {
    SLAM, SUPLEX, BOMB, WHIP, KNEE_SMASH, FINISHER, THROWS
} kw_throw;
typedef enum kw_style { POWER, FLYER, TECH, EXPRESS, STYLES } kw_style;
typedef struct kw_profile {
    const char *finisher, *line, *ending;
    kw_style style;
} kw_profile;
typedef enum kw_phase { INTRO, LIVE, VERDICT, COMPLETE } kw_phase;
typedef enum kw_reason { NO_RESULT, PINFALL, POINTS, DRAW, TAP_OUT } kw_reason;
typedef enum kw_rules { STANDARD, BEST_OF_THREE, IRON, RULES } kw_rules;

typedef enum kw_cue {
    NAV, ACCEPT, CANCEL, BELL, CROWD, STEP_IN, WHOOSH, SMACK, THUD,
    CATCH, MAT_SLAP, ESCAPE, SHIELD, COUNTER, BOUNCE, LAUNCH, MISS,
    CHARGE, FANFARE, WARNING, LIFT, HYPE, SOUNDS
} kw_cue;
typedef enum kw_fx { IMPACT, RING_WAVE, PUFF, FLASH, SPARK, GLINT } kw_fx;
typedef struct kw_particle {
    kw_fx kind;
    kd_point pos;
    int z, age, life;
    unsigned color, seed;
} kw_particle;

typedef struct kw_fighter {
    kd_point pos, velocity, origin, target;
    int id, dir, z, hp, trail, pop, age, duration, fall_time;
    int invulnerable, parry, cooldown, chain, chain_time;
    int chain_best, damage, hits, throws, reversals, pins, escapes, specials, dives, submissions;
    int message_time;
    const char *message;
    bool connected, rebound, grounded, guard_queued;
    kw_state state;
    kw_move move;
    kd_buffer inputs;
    kd_history taps;
} kw_fighter;

typedef struct kw_link {
    kw_pair kind;
    kw_throw move;
    int owner, age, duration, dir, count, target, window;
    kd_point start[2], end[2], axis;
    kf_keys queued;
    int pressure;
    unsigned arrow, used, answered, correct;
    bool attempt, submission;
} kw_link;

typedef struct kw_ai {
    uint32_t seed;
    int think, hold, run, mode, react, cool, plan;
    kw_move approach;
    kw_throw last_throw;
    int repeats, throws_seen;
    bool rookie;
    unsigned direction;
} kw_ai;

typedef struct kw_match {
    kw_fighter p[2];
    kw_ai ai[2];
    kw_link pair;
    kw_phase phase;
    kw_reason reason;
    kw_rules rule;
    int stage, seconds, remaining, phase_tick, winner, fall, scores[2];
    int freeze, shake, flash, roar, banner_time, rope_time, rope_dir;
    const char *banner;
    unsigned banner_color;
    kw_particle fx[MAX_EFFECTS];
    unsigned fx_write, tick, sounds;
    uint32_t seed;
    bool practice, next_fall;
} kw_match;

extern const kd_floor mat;
extern const kw_profile wrestlers[KF_COUNT];
extern const char *const venues[KW_STAGES], *const venue_ids[KW_STAGES];
extern const char *const styles[STYLES], *const rules[RULES];
extern const char *const throw_names[THROWS], *const move_names[MOVES];
extern const unsigned team_colors[2];
extern const unsigned stage_colors[KW_STAGES];

void kw_init_match(kw_match *m,int a,int b,int stage,kw_rules rule,
                   int seconds,bool practice,uint32_t seed);
void kw_step_match(kw_match *m,const kf_keys keys[2]);
kf_keys kw_cpu(kw_match *m,int side,int difficulty);
int kw_stamina(const kw_fighter *p);
int kw_walk_speed(int id);
bool kw_reach(const kw_fighter *p,const kw_fighter *q,int x,int y);
bool kw_corner(const kw_fighter *p);
bool kw_on_ropes(const kw_fighter *p);
bool kw_ready(const kw_fighter *p);
bool kw_can_cover(const kw_fighter *p,const kw_fighter *q);
bool kw_can_finish(const kw_fighter *p,const kw_fighter *q);
int kw_reversal_width(kw_throw move);
bool kw_can_reverse(const kw_link *pair);
bool kw_kick_window(const kw_link *pair);
kd_point kw_range(const kw_fighter *p,kw_move move);
kd_timing kw_timing(kw_move move);
int kw_human_height(int id);
int kw_parabola(int age,int duration,int peak);
int kw_blend(int start,int end,int age,int duration);

#endif
