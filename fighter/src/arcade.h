#ifndef ARCADE_H
#define ARCADE_H

#include "fight.h"
#include "kilix_game_scores.h"
#include "kitty_input.h"

enum { KF_LADDER = 5, KF_RECORDS = 8, KF_MATCH_INTRO = 105,
       KF_DEFAULT_SEED = 0x582719, KF_DEMO_WAIT = 60*25 };
typedef enum kf_screen {
    TITLE, SELECT, STAGES, FACEOFF, ARENA, BREAK, RESULTS, GUIDE,
    OPTIONS, RECORDS, DEMO, SCREEN_COUNT
} kf_screen;
typedef enum kf_mode { ARCADE, CPU_MATCH, LOCAL, TRAINING, PLAY_MODES } kf_mode;
typedef enum kf_dummy { IDLE, STAND_GUARD, LOW_GUARD, SPAR, DUMMY_COUNT } kf_dummy;
typedef enum kf_setting { DIFFICULTY, TIME_LIMIT, MUSIC, EFFECTS, MOTION, SETTINGS } kf_setting;
typedef enum kf_item { GUIDE_ITEM=PLAY_MODES, RECORDS_ITEM, OPTIONS_ITEM, EXIT_ITEM, TITLE_ITEMS } kf_item;

typedef struct kf_save {
    kilix_score_table table;
    unsigned clears;
    int setting[SETTINGS];
} kf_save;

typedef struct kf_arcade {
    kf_screen screen, previous;
    kf_mode mode;
    kf_bout bout;
    kf_save save;
    uint32_t seed;
    unsigned tick, sounds;
    int age, idle, cursor, menu, page, choosing, pick[2], stage;
    int route[KF_LADDER], leg, continues, score, earned, rank, wins[2];
    kf_dummy dummy;
    bool boxes, dirty, quit, save_error;
    kf_keys last[2];
} kf_arcade;

typedef struct kf_pad {
    int axis[8];
    unsigned held, tap;
} kf_pad;

typedef struct kf_input {
    kf_keys keyboard[2];
    kf_pad pad[2];
    int repeat[2];
    unsigned repeat_direction[2];
    bool focus_lost, legacy;
    uint8_t expires[2][8];
    int mouse_x, mouse_y;
    bool mouse_click, mouse_move;
} kf_input;

extern const char *const kf_titles[TITLE_ITEMS];
extern const char *const kf_difficulties[3];
extern const char *const kf_dummies[DUMMY_COUNT];
extern const int kf_seconds[3];
extern const char *const kf_setting_names[SETTINGS];

void kf_init(kf_arcade *a, uint32_t seed);
void kf_step(kf_arcade *a, const kf_keys keys[2]);
void kf_demo(kf_arcade *a);
void kf_start(kf_arcade *a, kf_mode mode, int p1, int p2, int stage);
void kf_input_event(kf_input *in, const kittyin_event *event);
void kf_input_pad(kf_input *in, const kittyin_gamepad_event *event);
void kf_input_step(kf_input *in, kf_arcade *a);
int kf_menu_count(const kf_arcade *a);
const char *kf_menu_item(const kf_arcade *a, int index);
int kf_cursor_at(const kf_arcade *a, int x, int y);
void kf_open_store(kf_arcade *a, kilixstate_store *store, const char *base);
bool kf_save_store(kf_arcade *a, kilixstate_store *store);

#endif
