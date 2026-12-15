#ifndef KILIX_CAST_H
#define KILIX_CAST_H

#include <stdint.h>

enum {
    KF_W = 960, KF_H = 540, KF_HZ = 60,
    KF_WORLDS = 4, KF_CREW = 5, KF_COUNT = KF_WORLDS * KF_CREW
};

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

int kf_clamp(int n, int low, int high);
uint32_t kf_random(uint32_t *state);

#endif
