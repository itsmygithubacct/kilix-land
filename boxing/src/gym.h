#ifndef KILIX_BOXING_GYM_H
#define KILIX_BOXING_GYM_H

#include "bout.h"

enum { KB_DRILL_TICKS=30*KF_HZ, KB_DRILLS=4, KB_CHAIN=5, KB_DUMMIES=6 };
typedef enum kb_lesson { HEAVY, SPEED, ROPE, DEFENSE, SPARRING, SCHOOL, KB_GYM_ITEMS } kb_lesson;
typedef enum kb_mark { NONE, GOOD, PERFECT, EARLY, LATE, WRONG, BONUS } kb_mark;
typedef struct kb_gym {
    kb_lesson lesson;
    uint32_t rng;
    int time, period, tick, beat, score, streak, peak, hits, misses, perfect;
    int combo, length, cursor, flash, action, answer, counter, cooldown, jump;
    kb_mark rating;
    kb_action pose;
    kb_move chain[KB_CHAIN];
    bool attempted;
    unsigned sounds;
} kb_gym;

extern const char *const kb_lessons[KB_GYM_ITEMS], *const kb_medals[4];
extern const char *const kb_drill_hint[KB_GYM_ITEMS], *const kb_dummy[KB_DUMMIES];
extern const char *const kb_marks[BONUS+1], *const kb_commands[KB_MOVES];
extern const char *const kb_defend[4];
extern const int kb_goals[KB_DRILLS][3];
int kb_medal(int lesson,int score);
void kb_train(kb_gym *g,kb_lesson lesson,uint32_t seed);
void kb_work(kb_gym *g,kf_keys k);
int kb_window(const kb_gym *g);
kf_keys kb_partner(kb_match *m,int dummy);

#endif
