#ifndef KILIX_LAND_PROGRESS_H
#define KILIX_LAND_PROGRESS_H

/*
 * Settings, records and stamps, kept in one small text file under Land's
 * data root ($XDG_DATA_HOME/kilix-land/progress.txt). The format is
 * "key value" lines so a damaged or older file loads whatever it can and
 * defaults the rest; writes go through a temporary file and a rename.
 */

#include "kilix_land.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define LAND_PROGRESS_VERSION 1
#define LAND_SCORE_SLOTS 5
#define LAND_VOLUME_MAX 10

typedef enum land_stamp {
    LAND_STAMP_FIRST_WORDS = 0,   /* finish any conversation */
    LAND_STAMP_FULL_CREW,         /* hear all three allies of one cast */
    LAND_STAMP_GRAND_TOUR,        /* hear all twelve allies */
    LAND_STAMP_FIRST_KO,          /* beat a range opponent */
    LAND_STAMP_TALLY,             /* 25 opponents beaten */
    LAND_STAMP_UNTOUCHED,         /* clear a trial without being hit */
    LAND_STAMP_MEDALIST,          /* clear any trial */
    LAND_STAMP_CROWN,             /* gold or better with all four casts */
    LAND_STAMP_GREEN_THUMB,       /* visit the conservatory */
    LAND_STAMP_CHAIN,             /* a 10-hit combo */
    LAND_STAMP_SHARPSHOOTER,      /* five ranged hits in a row */
    LAND_STAMP_QUICKSTEP,         /* sidestep 10 telegraphed attacks */
    LAND_STAMP_COUNT
} land_stamp;

typedef enum land_text_speed {
    LAND_TEXT_SLOW = 0,
    LAND_TEXT_NORMAL = 1,
    LAND_TEXT_FAST = 2,
    LAND_TEXT_INSTANT = 3,
    LAND_TEXT_SPEED_COUNT = 4
} land_text_speed;

typedef struct land_settings {
    int master_volume;    /* 0..LAND_VOLUME_MAX */
    int music_volume;
    int effects_volume;
    land_difficulty difficulty;
    land_text_speed text_speed;
    bool screen_shake;
    bool damage_numbers;
    bool hints;
    bool smooth_motion;   /* present every tick (60 Hz) rather than 30 */
} land_settings;

typedef struct land_score_entry {
    int score;            /* 0 marks an empty slot */
    int seconds;
    int hits_taken;
    land_medal medal;
    land_difficulty difficulty;
} land_score_entry;

typedef struct land_cast_record {
    uint32_t heard_mask;  /* allies whose first conversation was heard */
    uint32_t trial_talk_mask;
    int knockouts;
    int trials_cleared;
    int best_combo;
    land_medal best_medal;
    land_score_entry scores[LAND_SCORE_SLOTS];
} land_cast_record;

typedef struct land_progress {
    land_settings settings;
    land_cast_record casts[LAND_CAST_COUNT];
    uint32_t stamps;
    int dodges;
    int last_cast;
    int play_seconds;
    bool visited_conservatory;
} land_progress;

void land_settings_defaults(land_settings *settings);
void land_progress_defaults(land_progress *progress);

/* Path of the progress file under data_root; false when it does not fit. */
bool land_progress_path(const char *data_root, char *out, size_t size);
/* Missing file: defaults and true. Unreadable lines are skipped. */
bool land_progress_load(land_progress *progress, const char *path);
/* Creates data_root if needed; atomic replace. */
bool land_progress_save(const land_progress *progress, const char *data_root);

bool land_progress_encode(const land_progress *progress, char *out,
                          size_t size, size_t *written);
void land_progress_decode(land_progress *progress, const char *text);

/* Returns the slot the score entered (0 best), or -1 when it did not place. */
int land_progress_record_score(land_progress *progress, land_cast cast,
                               const land_score_entry *entry);

/* Sets a stamp; true only the first time. */
bool land_progress_award(land_progress *progress, land_stamp stamp);
bool land_progress_has(const land_progress *progress, land_stamp stamp);
int land_progress_stamp_count(const land_progress *progress);
int land_progress_total_knockouts(const land_progress *progress);
int land_progress_heard_count(const land_progress *progress);

const char *land_stamp_name(land_stamp stamp);
const char *land_stamp_hint(land_stamp stamp);

/* Copies what the world cares about from progress (difficulty, heard and
 * trial masks for the current cast) into a world state. */
void land_progress_apply_to_world(const land_progress *progress,
                                  land_state *game);

#endif
