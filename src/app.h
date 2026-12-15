#ifndef KILIX_LAND_APP_H
#define KILIX_LAND_APP_H

/*
 * The shell around the world: title and attract demo, pause, settings,
 * help, records, trial results, transitions, juice and saved progress.
 * land_state stays the deterministic simulation; the app decides when it
 * steps, what the player's input means on each screen, and what the world's
 * events look and sound like. Everything here is driven one 60 Hz tick at a
 * time from plain data, so the headless tests drive it exactly as the
 * terminal loop does.
 */

#include "kilix_land.h"
#include "progress.h"

#include <limits.h>
#include <stdbool.h>
#include <stdint.h>

typedef enum land_screen {
    LAND_SCREEN_TITLE = 0,
    LAND_SCREEN_PLAY,
    LAND_SCREEN_PAUSE,
    LAND_SCREEN_SETTINGS,
    LAND_SCREEN_HELP,
    LAND_SCREEN_RECORDS,
    LAND_SCREEN_RESULTS,
    LAND_SCREEN_COUNT
} land_screen;

/* One tick of player intent, from keyboard, mouse or gamepad. Held motion
 * is a level; everything else is an edge seen once. Pointer coordinates are
 * logical (480x270) and only meaningful when pointer_valid is set. */
typedef struct land_input {
    int move_x;
    int move_y;
    int menu_delta;           /* up/down edge */
    int menu_side;            /* left/right edge */
    bool interact_pressed;
    bool attack_pressed;
    bool aim_pressed;
    bool reload_pressed;
    bool cancel_pressed;
    bool cast_pressed;
    bool pause_pressed;
    bool help_pressed;
    bool retry_pressed;
    bool any_pressed;
    bool pointer_valid;
    bool pointer_moved;
    bool click;
    bool right_click;
    int wheel;
    float pointer_x;
    float pointer_y;
} land_input;

void land_input_clear_edges(land_input *input);
void land_input_merge(land_input *pending, const land_input *current);

/* input.c: one device event into a land_input. land_input_key returns true
 * for quit (Q). Mouse coordinates use terminal pixels. The origin is
 * where the frame sits in the terminal. */
bool land_quit_key(const kittykb_event *event);
bool land_input_key(land_input *input, const kittykb_event *event);
bool land_input_mouse(land_input *input, const kittyin_mouse_event *mouse,
                      const ki_td_view *view, int origin_x, int origin_y);

#define LAND_PAD_AXES 8
typedef struct land_pad {
    bool connected;
    int16_t axes[LAND_PAD_AXES];
    int last_x;
    int last_y;
    int repeat;
} land_pad;

void land_pad_event(land_pad *pad, const kittyin_gamepad_event *event,
                    land_input *input);
/* Once per tick: the stick and d-pad as held motion and repeating menus. */
void land_pad_tick(land_pad *pad, land_input *input);

/* Land's own cues, after the four casts' 56 slots in the shared bank. */
typedef enum land_cue {
    LAND_CUE_MENU_MOVE = 0,
    LAND_CUE_MENU_SELECT,
    LAND_CUE_MENU_BACK,
    LAND_CUE_STAMP,
    LAND_CUE_FANFARE,
    LAND_CUE_COUNTDOWN,
    LAND_CUE_GO,
    LAND_CUE_COMBO,
    LAND_CUE_COUNT
} land_cue;

typedef enum land_music {
    LAND_MUSIC_NONE = 0,
    LAND_MUSIC_TITLE,
    LAND_MUSIC_HUB,
    LAND_MUSIC_TRIAL,
    LAND_MUSIC_COUNT
} land_music;

typedef struct land_sound {
    bool cast_cue;            /* a source-game cue; otherwise a land_cue */
    land_cast cast;
    land_audio_event event;
    land_cue cue;
    float gain;
    float pitch;
} land_sound;

#define LAND_SOUND_QUEUE 24
#define LAND_PARTICLES 192
#define LAND_POPUPS 12

typedef struct land_particle {
    float x;
    float y;
    float vx;
    float vy;
    float size;
    int life;
    int max_life;
    uint32_t color;
    uint8_t kind;             /* 0 spark, 1 dust, 2 ring, 3 star */
} land_particle;

typedef struct land_popup {
    float x;
    float y;
    int ticks;
    int max_ticks;
    int size;
    uint32_t color;
    char text[24];
} land_popup;

typedef struct land_fx {
    land_particle particles[LAND_PARTICLES];
    land_popup popups[LAND_POPUPS];
    uint32_t rng;
    float shake;
    int flash_ticks;
    uint32_t flash_color;
    int banner_ticks;
    int banner_max;
    uint32_t banner_color;
    char banner[32];
    char banner_sub[48];
} land_fx;

typedef enum land_attract_stage {
    LAND_ATTRACT_ARRIVE = 0,
    LAND_ATTRACT_TALK,
    LAND_ATTRACT_WALK_OUT,
    LAND_ATTRACT_FIGHT,
    LAND_ATTRACT_DONE
} land_attract_stage;

typedef struct land_app {
    land_state world;
    land_state demo;
    land_progress progress;
    land_fx fx;
    land_screen screen;
    land_screen back_screen;    /* where settings/help/records return */
    int title_cursor;
    int pause_cursor;
    int settings_cursor;
    int help_page;
    int records_cast;
    int records_stamp;
    int hover;                  /* pointer-highlighted row, or -1 */
    uint64_t ticks;
    int screen_ticks;
    int idle_ticks;
    bool attract;
    int attract_cast;
    land_attract_stage attract_stage;
    int attract_ticks;
    int fade_ticks;
    int hitstop_ticks;
    land_input held;            /* edges that arrived during hit-stop */
    int stamp_queue[LAND_STAMP_COUNT];
    int stamp_queue_count;
    int stamp_ticks;
    int results_ticks;
    int results_delay;
    int results_slot;
    bool results_cleared;
    bool results_new_medal;
    land_medal results_medal;
    int results_score;
    int results_seconds;
    int results_hits;
    int results_combo;
    int results_round;
    int results_bonus_time;
    int results_bonus_flawless;
    land_sound sounds[LAND_SOUND_QUEUE];
    int sound_count;
    land_music music;
    bool walk_target;
    float walk_target_x;
    float walk_target_y;
    int walk_target_actor;      /* talk on arrival, or -1 */
    bool walk_target_exit;      /* keep walking through the exit */
    bool quit_requested;
    bool save_enabled;
    bool dirty;
    int save_cooldown;
    int play_tick_accumulator;
    char data_root[PATH_MAX];
} land_app;

/* data_root NULL: nothing is loaded or saved (tests, read-only homes). */
void land_app_init(land_app *app, const char *data_root);
void land_app_step(land_app *app, const land_input *input);
/* Writes progress now if anything changed; true when nothing failed. */
bool land_app_flush(land_app *app);

/* The state the frame shows: the demo world in attract, else the world. */
const land_state *land_app_visible_world(const land_app *app);
size_t land_app_take_sounds(land_app *app, land_sound *out, size_t capacity);
float land_app_bus_gain(const land_app *app, int bus);

/* The plant accepts care actions only while its menu is closed. */
bool land_app_in_conservatory(const land_app *app);
void land_app_open_pause(land_app *app);

struct land_conservatory;
bool land_app_render(ki_td_soft_renderer *renderer, const land_app *app,
                     const land_graphics *graphics,
                     const struct land_conservatory *plant);

/* Menu geometry, shared by the renderer and pointer hit-tests. */
int land_app_menu_count(const land_app *app, land_screen screen);
const char *land_app_menu_label(const land_app *app, land_screen screen,
                                int index, char *buffer, size_t size);
bool land_app_menu_rect(const land_app *app, land_screen screen, int index,
                        float *x, float *y, float *width, float *height);

#define LAND_SETTING_COUNT 10
const char *land_app_setting_value(const land_app *app, int row,
                                   char *buffer, size_t size);

/* For tests and the attract mode. */
void land_app_start_attract(land_app *app);
void land_app_begin_play(land_app *app, bool choose_crew);

#endif
