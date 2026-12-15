#ifndef KILIX_WRESTLING_TOUR_H
#define KILIX_WRESTLING_TOUR_H

#include "mat.h"
#include "kilix_game_scores.h"

enum { TOUR_STOPS=5, KW_SCORES=8, GUIDE_PAGES=5, DEMO_TICKS=25*KF_HZ };
enum { KICK_OUT_DRILL=7, REVERSAL_DRILL, GUARD_DRILL, DRILLS };
typedef enum kw_mode { TOUR, EXHIBITION, LOCAL, PRACTICE, MODES } kw_mode;
typedef enum kw_screen {
    TITLE, CONTINUE_TOUR, PICK, VENUE, FACEOFF, RING, PAUSED, RESULT,
    GUIDE, TROPHIES, OPTIONS, DEMO, REPLACE_TOUR, SCREENS
} kw_screen;
typedef enum kw_item { INSTRUCTIONS=MODES, SHOWCASE, PREFS, EXIT_GAME, CHOICES } kw_item;
typedef enum kw_setting { SKILL, CLOCK, MUSIC, EFFECTS, MOTION, HINTS, SETTINGS } kw_setting;
typedef enum kw_dummy { STAND, DEFEND, REVERSE, SPAR, COACH, DUMMIES } kw_dummy;

typedef struct kw_run {
    int hero, leg, route[TOUR_STOPS], score, continues, difficulty;
} kw_run;

typedef struct kw_save {
    kilix_score_table records;
    unsigned clears, victories, pins, reversals;
    int setting[SETTINGS];
    kw_run resume;
    bool active;
} kw_save;

typedef struct kw_game {
    kw_screen screen, previous;
    kf_layout layout[2];
    kw_mode mode;
    kw_match match;
    kw_save save;
    kw_run run;
    kw_rules rule;
    kw_dummy dummy;
    uint32_t seed;
    unsigned sounds, tick;
    int age, idle, cursor, menu, page, pick[2], choosing, stage;
    int earned, rank, wins[2], drill, solved;
    int menu_delay, coach_wait;
    bool boxes, quit, dirty, save_error, settled, coach_pass;
    kf_keys last[2];
} kw_game;

typedef struct kw_rect { int x,y,w,h; } kw_rect;

extern const char *const game_modes[MODES], *const difficulties[3];
extern const char *const dummies[DUMMIES], *const labels[SETTINGS];
extern const int choices[SETTINGS], seconds[3];

void kw_init(kw_game *g,uint32_t seed);
void kw_start(kw_game *g,kw_mode mode,int one,int two,int stage);
void kw_demo(kw_game *g);
void kw_step(kw_game *g,const kf_keys keys[2]);
void kw_input_step(kf_input *in,kw_game *g);
int kw_menu_size(const kw_game *g);
const char *kw_menu_label(const kw_game *g,int item);
kw_rect kw_tile(kw_screen screen,int index);
bool kw_champion(const kw_game *g);
int kw_final(int id);
void kw_load(kw_game *g,kilixstate_store *store,const char *path);
bool kw_store(kw_game *g,kilixstate_store *store);

#endif
