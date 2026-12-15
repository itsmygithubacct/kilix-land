#ifndef KILIX_BOXING_GAME_H
#define KILIX_BOXING_GAME_H

#include "gym.h"
#include "kilix_state.h"

enum { KB_PATH=6, KB_PAGES=6, KB_IDLES=25*KF_HZ };
typedef enum kb_mode { CIRCUIT, EXHIBITION, LOCAL, PRACTICE, ATTRACT } kb_mode;
typedef enum kb_screen {
    HOME, RESUME, PICK, SETUP, CAMP, GYM, TRAIN, EVALUATION,
    ARENA, PAUSED, CARD, REPLAY, ENDING, GUIDE, RECORDS, TROPHY, OPTIONS
} kb_screen;
typedef enum kb_setting {
    LEVEL, ROUNDS, LENGTH, ASSIST, MOTION, MUSIC, EFFECTS, KB_SETTINGS
} kb_setting;

typedef struct kb_tour {
    int hero, rivals[KB_PATH], leg, difficulty, warmup, kos;
} kb_tour;
typedef struct kb_save {
    int setting[KB_SETTINGS];
    uint32_t wins, losses, draws, knockouts, clears;
    int high[KB_DRILLS], trainee[KB_DRILLS];
    kb_tour tour;
    bool active;
} kb_save;
enum { KB_BEFORE=96, KB_AFTER=36, KB_CLASSES=8 };
typedef struct kb_school {
    int index, praise, miss;
    kb_move previous;
    bool slipped;
} kb_school;
typedef struct kb_replay {
    kb_match ring[KB_BEFORE], clip[KB_BEFORE+KB_AFTER];
    int next, seen, best, count, tail, cursor, half, saved;
    bool paused;
} kb_replay;
typedef struct kb_game {
    kb_replay replay;
    kb_match match;
    kb_gym gym;
    kb_school school;
    kb_save save;
    kb_screen screen, paused_from, guide_from;
    kf_layout layout[2];
    kb_mode mode;
    kb_lesson lesson;
    int choice, home, saved_choice, side, fighter[2], venue, rounds, length, level;
    int dummy, age, idle, page, best_before, resume_ticks, menu_delay;
    uint32_t rng, tick;
    unsigned sounds;
    bool camp_gym, champion, quit, save_error, dirty, ranges, pending_loss;
} kb_game;
typedef struct kb_rect { int x,y,w,h; } kb_rect;

extern const int kb_choices[KB_SETTINGS],kb_seconds[3];
extern const char *const kb_settings[KB_SETTINGS],*const kb_levels[KB_TITLE+1];
extern const char *const kb_home[8],*const kb_pause[4],*const kb_breaks[KB_BREAKS];
extern const char *const kb_class_names[KB_CLASSES];
bool kb_jab_in_range(const kb_game *g);
bool kb_slip_cue(const kb_game *g);
void kb_lesson_start(kb_game *g,int index);
void kb_school_step(kb_game *g,kf_keys keys);
void kb_capture(kb_game *g);
const kb_match *kb_view(const kb_game *g);
void kb_watch(kb_game *g,unsigned tap);
void kb_init(kb_game *g,uint32_t seed);
void kb_demo(kb_game *g);
void kb_input(kf_input *in,kb_game *g);
void kb_update(kb_game *g,kf_keys red,kf_keys blue);
void kb_open(kb_game *g,kb_screen screen,int choice);
void kb_book(kb_game *g,int hero);
void kb_fight(kb_game *g);
void kb_begin_drill(kb_game *g,kb_lesson lesson);
kb_rect kb_button(const kb_game *g,int i);
kb_rect kb_treatment(int side,int index);
int kb_items(const kb_game *g);
int kb_final(int id);
int kb_circuit_stage(int leg);
int kb_difficulty(const kb_game *g);
const char *kb_again(const kb_game *g);
void kb_load(kb_game *g,kilixstate_store *store,const char *base);
bool kb_store(kb_game *g,kilixstate_store *store);

#endif
