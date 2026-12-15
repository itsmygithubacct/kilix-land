#ifndef FIGHT_H
#define FIGHT_H

#include "kilix_duel.h"
#include <stddef.h>

/* Integer world coordinates are in sixteenths of a logical pixel. The
 * sprite baselines are at y = 0. Positive y is up in the simulation. */
enum {
    KF_W = 960, KF_H = 540, KF_FLOOR = 448, KF_UNIT = 16, KF_HZ = 60,
    KF_WORLDS = 4, KF_CREW = 5, KF_COUNT = KF_WORLDS * KF_CREW,
    KF_LEFT = 94, KF_RIGHT = KF_W - KF_LEFT,
    KF_MAX_POWER = 100, KF_MAX_GUARD = 100,
    KF_INTRO = 90, KF_FINISH = 112, KF_SHOTS = 8, KF_FX = 24
};

enum kf_button {
    LEFT=1, RIGHT=2, UP=4, DOWN=8, HAND=16, FOOT=32, ART=64, GUARD=128,
    OK=256, BACK=512, PAUSE=1024, HELP=2048, RESET=4096, MODE=8192,
    BOXES=16384, QUIT=32768
};
typedef struct kf_keys { unsigned held, tap; } kf_keys;

typedef enum kf_pose {
    READY, STEP, DUCK, BLOCK, WIND, JAB, CROSS, RISE, KNEE, KICK, SWEEP,
    FLY, TUCK, HURT, FLOOR, WIN, KF_POSES
} kf_pose;

typedef enum kf_special {
    WAVE, DRIVE, SPIRAL, VAULT, QUAKE, ECHO, RUSH, COMET, KF_SPECIALS
} kf_special;

typedef struct kf_profile {
    const char *id, *name, *style, *special, *line, *ending;
    uint32_t color;
    kf_special skill;
    int life, speed, strength, reach, height;
} kf_profile;

extern const kf_profile kf_cast[KF_COUNT];
extern const char *const kf_worlds[KF_WORLDS], *const kf_stages[KF_WORLDS];
extern const char *const kf_arts[KF_SPECIALS];

typedef enum kf_action {
    FREE, WALK, CROUCH, COVER, DASH, JUMP, SWING, STUN, DEFLECT,
    FALL, DOWNED, GETUP, CELEBRATE
} kf_action;

typedef enum kf_move {
    NONE, LIGHT, HEAVY, ROUNDHOUSE, LOW, LIFT, AIR_FIST, AIR_FOOT,
    THROW, SIGNATURE, SUPER, MOVE_COUNT
} kf_move;

typedef enum kf_level { MID, HIGH, LOW_HIT, OVERHEAD, GRAB } kf_level;

typedef struct kf_tech {
    kd_timing time;
    int damage, stun, push, forward, reach, base, top;
    kf_level level;
    kf_pose prep, strike;
    int lift, shots, pulses;
} kf_tech;

typedef enum kf_event {
    FX_NONE, FX_HIT, FX_HEAVY, FX_CHIP, FX_PARRY, FX_BREAK, FX_CLASH,
    FX_DUST, FX_DASH, FX_POWER, FX_RELEASE, FX_COUNT
} kf_event;

typedef struct kf_effect {
    kf_event type;
    int x, y, side, age, life, dir;
    uint32_t seed;
} kf_effect;

typedef enum kf_cue {
    S_CURSOR, S_CONFIRM, S_BACK, S_START, S_DASH, S_SWISH, S_HIT, S_HEAVY,
    S_GUARD, S_PARRY, S_BREAK, S_LAND, S_CAST, S_SUPER, S_KO, S_VICTORY,
    S_READY, S_TICK, S_POWER, S_COUNT
} kf_cue;

typedef struct kf_actor {
    int id, x, y, vx, vy, dir;
    int life, trailing, guard, power, guard_delay;
    int tick, lock, invuln, parry, parry_wait, dash_dir, juggle;
    int combo, combo_ticks, combo_damage, best_combo, last_damage;
    int special_wait, chain, attack_dir;
    int notice_ticks;
    const char *notice;
    bool low, walking_back, connected, blocked, air_used, armored;
    kf_action action;
    kf_move move;
    kf_tech tech;
    kd_buffer commands;
    kd_history history;
} kf_actor;

typedef struct kf_shot {
    int x, y, vx, radius, life, owner;
    kf_tech tech;
    bool super;
} kf_shot;

typedef struct kf_cpu {
    uint32_t random;
    int cooldown, hold, thought, plan, delay;
    unsigned held;
} kf_cpu;

typedef enum kf_phase { INTRO, LIVE, FINISH, COMPLETE } kf_phase;

typedef struct kf_bout {
    kf_actor p[2];
    kf_shot shot[KF_SHOTS];
    kf_effect effects[KF_FX];
    kf_cpu cpu[2];
    kd_rounds rounds;
    kf_phase phase;
    int stage, clock, limit, freeze, shake, flash, phase_tick, result;
    int round, idle, lead, super_ticks, super_side;
    unsigned tick, fx_next, sounds;
    bool training, timed_out;
} kf_bout;

void kf_bout_init(kf_bout *b, int a, int c, int stage, int seconds,
                  bool training, uint32_t seed);
void kf_bout_step(kf_bout *b, const kf_keys keys[2]);
kf_keys kf_cpu_input(kf_bout *b, int side, int difficulty);
kf_tech kf_technique(int id, kf_move move);
kf_pose kf_actor_pose(const kf_actor *p);
kd_box kf_hurt_box(const kf_actor *p);
kd_box kf_hit_box(const kf_actor *p);
kd_box kf_shot_box(const kf_shot *shot);
int kf_clamp(int n, int low, int high);
uint32_t kf_random(uint32_t *state);
const char *kf_move_name(const kf_actor *p);

#endif
