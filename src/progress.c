#include "progress.h"

#include <errno.h>
#include <limits.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define PROGRESS_FILE "progress.txt"

static const char *const CAST_KEYS[LAND_CAST_COUNT] = {
    "legend", "chumrunner", "fantasy", "pleb-bound"
};

static const struct {
    const char *name;
    const char *hint;
} STAMPS[LAND_STAMP_COUNT] = {
    {"FIRST WORDS", "Finish a conversation with an ally."},
    {"FULL CREW", "Hear all three allies of one cast."},
    {"GRAND TOUR", "Hear all twelve allies across the four casts."},
    {"FIRST KNOCKOUT", "Beat an opponent in a training range."},
    {"TALLY", "Beat 25 range opponents in total."},
    {"UNTOUCHED", "Clear a Range Trial without being hit."},
    {"MEDALIST", "Clear any Range Trial."},
    {"CROWN", "Earn gold or better in all four Range Trials."},
    {"GREEN THUMB", "Visit the conservatory."},
    {"CHAIN", "Land a 10-hit combo."},
    {"SHARPSHOOTER", "Land five ranged shots in a row."},
    {"QUICKSTEP", "Sidestep 10 telegraphed attacks."}
};

void land_settings_defaults(land_settings *settings)
{
    if (!settings) return;
    (void)memset(settings, 0, sizeof *settings);
    settings->master_volume = 8;
    settings->music_volume = 6;
    settings->effects_volume = 8;
    settings->difficulty = LAND_DIFFICULTY_NORMAL;
    settings->text_speed = LAND_TEXT_NORMAL;
    settings->screen_shake = true;
    settings->damage_numbers = true;
    settings->hints = true;
    settings->smooth_motion = false;
}

static void score_entry_clear(land_score_entry *entry)
{
    (void)memset(entry, 0, sizeof *entry);
    entry->medal = LAND_MEDAL_NONE;
    entry->difficulty = LAND_DIFFICULTY_NORMAL;
}

void land_progress_defaults(land_progress *progress)
{
    int cast;
    int slot;
    if (!progress) return;
    (void)memset(progress, 0, sizeof *progress);
    land_settings_defaults(&progress->settings);
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast) {
        progress->casts[cast].best_medal = LAND_MEDAL_NONE;
        for (slot = 0; slot < LAND_SCORE_SLOTS; ++slot)
            score_entry_clear(&progress->casts[cast].scores[slot]);
    }
}

bool land_progress_path(const char *data_root, char *out, size_t size)
{
    int written;
    if (!data_root || !out || size == 0u) return false;
    written = snprintf(out, size, "%s/%s", data_root, PROGRESS_FILE);
    return written > 0 && (size_t)written < size;
}

static int clamp(int value, int low, int high)
{
    if (value < low) return low;
    if (value > high) return high;
    return value;
}

/* Bounds every field so a hand-edited or damaged file cannot put the game
 * into a state it never makes itself. */
static void sanitize(land_progress *progress)
{
    land_settings *settings = &progress->settings;
    int cast;
    int slot;
    settings->master_volume = clamp(settings->master_volume, 0,
                                    LAND_VOLUME_MAX);
    settings->music_volume = clamp(settings->music_volume, 0,
                                   LAND_VOLUME_MAX);
    settings->effects_volume = clamp(settings->effects_volume, 0,
                                     LAND_VOLUME_MAX);
    settings->difficulty = (land_difficulty)clamp(
        (int)settings->difficulty, 0, LAND_DIFFICULTY_COUNT - 1);
    settings->text_speed = (land_text_speed)clamp(
        (int)settings->text_speed, 0, LAND_TEXT_SPEED_COUNT - 1);
    progress->stamps &= (UINT32_C(1) << LAND_STAMP_COUNT) - 1u;
    progress->dodges = clamp(progress->dodges, 0, INT_MAX / 2);
    progress->last_cast = clamp(progress->last_cast, 0, LAND_CAST_COUNT - 1);
    progress->play_seconds = clamp(progress->play_seconds, 0, INT_MAX / 2);
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast) {
        land_cast_record *record = &progress->casts[cast];
        record->heard_mask &= UINT32_C(0x0e);
        record->trial_talk_mask &= UINT32_C(0x0e);
        record->knockouts = clamp(record->knockouts, 0, INT_MAX / 2);
        record->trials_cleared = clamp(record->trials_cleared, 0,
                                       INT_MAX / 2);
        record->best_combo = clamp(record->best_combo, 0, 9999);
        record->best_medal = (land_medal)clamp(
            (int)record->best_medal, LAND_MEDAL_NONE, LAND_MEDAL_PLATINUM);
        for (slot = 0; slot < LAND_SCORE_SLOTS; ++slot) {
            land_score_entry *entry = &record->scores[slot];
            entry->score = clamp(entry->score, 0, 9999999);
            entry->seconds = clamp(entry->seconds, 0, 99999);
            entry->hits_taken = clamp(entry->hits_taken, 0, 9999);
            entry->medal = (land_medal)clamp(
                (int)entry->medal, LAND_MEDAL_NONE, LAND_MEDAL_PLATINUM);
            entry->difficulty = (land_difficulty)clamp(
                (int)entry->difficulty, 0, LAND_DIFFICULTY_COUNT - 1);
            if (entry->score == 0) score_entry_clear(entry);
        }
    }
    /* Keep the table ordered: a reordered file still reads best-first. */
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast) {
        land_score_entry *scores = progress->casts[cast].scores;
        int i;
        int j;
        for (i = 1; i < LAND_SCORE_SLOTS; ++i)
            for (j = i; j > 0 && scores[j].score > scores[j - 1].score; --j) {
                land_score_entry swap = scores[j];
                scores[j] = scores[j - 1];
                scores[j - 1] = swap;
            }
    }
}

static bool append(char *out, size_t size, size_t *used, const char *format,
                   ...) __attribute__((format(printf, 4, 5)));

static bool append(char *out, size_t size, size_t *used, const char *format,
                   ...)
{
    va_list arguments;
    int written;
    if (*used >= size) return false;
    va_start(arguments, format);
    written = vsnprintf(out + *used, size - *used, format, arguments);
    va_end(arguments);
    if (written < 0 || (size_t)written >= size - *used) return false;
    *used += (size_t)written;
    return true;
}

bool land_progress_encode(const land_progress *progress, char *out,
                          size_t size, size_t *written)
{
    const land_settings *settings;
    size_t used = 0u;
    bool ok;
    int cast;
    int slot;
    if (!progress || !out || size == 0u) return false;
    settings = &progress->settings;
    ok = append(out, size, &used, "kilix-land-progress %d\n",
                LAND_PROGRESS_VERSION) &&
         append(out, size, &used,
                "master %d\nmusic %d\neffects %d\ndifficulty %d\n"
                "text-speed %d\nshake %d\nnumbers %d\nhints %d\nsmooth %d\n",
                settings->master_volume, settings->music_volume,
                settings->effects_volume, (int)settings->difficulty,
                (int)settings->text_speed, settings->screen_shake ? 1 : 0,
                settings->damage_numbers ? 1 : 0, settings->hints ? 1 : 0,
                settings->smooth_motion ? 1 : 0) &&
         append(out, size, &used,
                "stamps %u\ndodges %d\nlast-cast %d\nplay-seconds %d\n"
                "conservatory %d\n",
                (unsigned int)progress->stamps, progress->dodges,
                progress->last_cast, progress->play_seconds,
                progress->visited_conservatory ? 1 : 0);
    for (cast = 0; ok && cast < LAND_CAST_COUNT; ++cast) {
        const land_cast_record *record = &progress->casts[cast];
        ok = append(out, size, &used,
                    "cast %s heard %u trial-talk %u knockouts %d "
                    "cleared %d combo %d medal %d\n",
                    CAST_KEYS[cast], (unsigned int)record->heard_mask,
                    (unsigned int)record->trial_talk_mask,
                    record->knockouts, record->trials_cleared,
                    record->best_combo, (int)record->best_medal);
        for (slot = 0; ok && slot < LAND_SCORE_SLOTS; ++slot) {
            const land_score_entry *entry = &record->scores[slot];
            if (entry->score <= 0) continue;
            ok = append(out, size, &used,
                        "score %s %d %d %d %d %d\n", CAST_KEYS[cast],
                        entry->score, entry->seconds, entry->hits_taken,
                        (int)entry->medal, (int)entry->difficulty);
        }
    }
    if (ok && written) *written = used;
    return ok;
}

static int cast_from_key(const char *key)
{
    int cast;
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast)
        if (strcmp(key, CAST_KEYS[cast]) == 0) return cast;
    return -1;
}

static void decode_line(land_progress *progress, const char *line,
                        int *score_slots)
{
    land_settings *settings = &progress->settings;
    char key[24];
    char cast_key[24];
    int value = 0;
    unsigned int mask = 0u;
    unsigned int talk = 0u;
    int a = 0, b = 0, c = 0, d = 0, e = 0;
    if (sscanf(line, "cast %23s heard %u trial-talk %u knockouts %d "
                     "cleared %d combo %d medal %d",
               cast_key, &mask, &talk, &a, &b, &c, &d) == 7) {
        int cast = cast_from_key(cast_key);
        if (cast < 0) return;
        progress->casts[cast].heard_mask = mask;
        progress->casts[cast].trial_talk_mask = talk;
        progress->casts[cast].knockouts = a;
        progress->casts[cast].trials_cleared = b;
        progress->casts[cast].best_combo = c;
        progress->casts[cast].best_medal = (land_medal)d;
        return;
    }
    if (sscanf(line, "score %23s %d %d %d %d %d", cast_key, &a, &b, &c, &d,
               &e) == 6) {
        int cast = cast_from_key(cast_key);
        land_score_entry *entry;
        if (cast < 0 || score_slots[cast] >= LAND_SCORE_SLOTS) return;
        entry = &progress->casts[cast].scores[score_slots[cast]++];
        entry->score = a;
        entry->seconds = b;
        entry->hits_taken = c;
        entry->medal = (land_medal)d;
        entry->difficulty = (land_difficulty)e;
        return;
    }
    if (sscanf(line, "stamps %u", &mask) == 1) {
        progress->stamps = mask;
        return;
    }
    if (sscanf(line, "%23s %d", key, &value) != 2) return;
    if (strcmp(key, "master") == 0) settings->master_volume = value;
    else if (strcmp(key, "music") == 0) settings->music_volume = value;
    else if (strcmp(key, "effects") == 0) settings->effects_volume = value;
    else if (strcmp(key, "difficulty") == 0)
        settings->difficulty = (land_difficulty)value;
    else if (strcmp(key, "text-speed") == 0)
        settings->text_speed = (land_text_speed)value;
    else if (strcmp(key, "shake") == 0) settings->screen_shake = value != 0;
    else if (strcmp(key, "numbers") == 0)
        settings->damage_numbers = value != 0;
    else if (strcmp(key, "hints") == 0) settings->hints = value != 0;
    else if (strcmp(key, "smooth") == 0) settings->smooth_motion = value != 0;
    else if (strcmp(key, "dodges") == 0) progress->dodges = value;
    else if (strcmp(key, "last-cast") == 0) progress->last_cast = value;
    else if (strcmp(key, "play-seconds") == 0) progress->play_seconds = value;
    else if (strcmp(key, "conservatory") == 0)
        progress->visited_conservatory = value != 0;
}

void land_progress_decode(land_progress *progress, const char *text)
{
    int score_slots[LAND_CAST_COUNT] = {0};
    const char *line = text;
    if (!progress) return;
    land_progress_defaults(progress);
    if (!text) return;
    while (*line != '\0') {
        char buffer[160];
        const char *end = strchr(line, '\n');
        size_t length = end ? (size_t)(end - line) : strlen(line);
        if (length < sizeof buffer) {
            (void)memcpy(buffer, line, length);
            buffer[length] = '\0';
            decode_line(progress, buffer, score_slots);
        }
        if (!end) break;
        line = end + 1;
    }
    sanitize(progress);
}

bool land_progress_load(land_progress *progress, const char *path)
{
    char text[4096];
    size_t length;
    FILE *file;
    if (!progress) return false;
    land_progress_defaults(progress);
    if (!path) return false;
    file = fopen(path, "r");
    if (!file) return errno == ENOENT;
    length = fread(text, 1u, sizeof text - 1u, file);
    text[length] = '\0';
    (void)fclose(file);
    land_progress_decode(progress, text);
    return true;
}

static bool make_directories(const char *path)
{
    char partial[PATH_MAX];
    size_t index;
    size_t length = strlen(path);
    if (length == 0u || length >= sizeof partial) return false;
    (void)memcpy(partial, path, length + 1u);
    for (index = 1u; index <= length; ++index) {
        if (partial[index] == '/' || partial[index] == '\0') {
            char saved = partial[index];
            partial[index] = '\0';
            if (mkdir(partial, 0700) != 0 && errno != EEXIST) return false;
            partial[index] = saved;
        }
    }
    return true;
}

bool land_progress_save(const land_progress *progress, const char *data_root)
{
    char text[4096];
    char path[PATH_MAX];
    char temporary[PATH_MAX + 8];
    size_t length = 0u;
    FILE *file;
    bool ok;
    if (!progress || !data_root ||
        !land_progress_encode(progress, text, sizeof text, &length) ||
        !land_progress_path(data_root, path, sizeof path) ||
        snprintf(temporary, sizeof temporary, "%s.tmp", path) >=
            (int)sizeof temporary ||
        !make_directories(data_root))
        return false;
    file = fopen(temporary, "w");
    if (!file) return false;
    ok = fwrite(text, 1u, length, file) == length;
    ok = fflush(file) == 0 && ok;
    ok = fsync(fileno(file)) == 0 && ok;
    ok = fclose(file) == 0 && ok;
    if (!ok || rename(temporary, path) != 0) {
        (void)unlink(temporary);
        return false;
    }
    return true;
}

int land_progress_record_score(land_progress *progress, land_cast cast,
                               const land_score_entry *entry)
{
    land_score_entry *scores;
    int slot;
    int index;
    if (!progress || !entry || cast < 0 || cast >= LAND_CAST_COUNT ||
        entry->score <= 0)
        return -1;
    scores = progress->casts[cast].scores;
    for (slot = 0; slot < LAND_SCORE_SLOTS; ++slot)
        if (entry->score > scores[slot].score) break;
    if (slot >= LAND_SCORE_SLOTS) return -1;
    for (index = LAND_SCORE_SLOTS - 1; index > slot; --index)
        scores[index] = scores[index - 1];
    scores[slot] = *entry;
    return slot;
}

bool land_progress_award(land_progress *progress, land_stamp stamp)
{
    uint32_t bit;
    if (!progress || stamp < 0 || stamp >= LAND_STAMP_COUNT) return false;
    bit = UINT32_C(1) << (unsigned int)stamp;
    if ((progress->stamps & bit) != 0u) return false;
    progress->stamps |= bit;
    return true;
}

bool land_progress_has(const land_progress *progress, land_stamp stamp)
{
    return progress && stamp >= 0 && stamp < LAND_STAMP_COUNT &&
           (progress->stamps & (UINT32_C(1) << (unsigned int)stamp)) != 0u;
}

int land_progress_stamp_count(const land_progress *progress)
{
    int stamp;
    int count = 0;
    for (stamp = 0; stamp < LAND_STAMP_COUNT; ++stamp)
        if (land_progress_has(progress, (land_stamp)stamp)) count++;
    return count;
}

int land_progress_total_knockouts(const land_progress *progress)
{
    int cast;
    int total = 0;
    if (!progress) return 0;
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast)
        total += progress->casts[cast].knockouts;
    return total;
}

int land_progress_heard_count(const land_progress *progress)
{
    int cast;
    int total = 0;
    if (!progress) return 0;
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast) {
        uint32_t mask = progress->casts[cast].heard_mask;
        total += (int)((mask >> 1) & 1u) + (int)((mask >> 2) & 1u) +
                 (int)((mask >> 3) & 1u);
    }
    return total;
}

const char *land_stamp_name(land_stamp stamp)
{
    return stamp >= 0 && stamp < LAND_STAMP_COUNT ? STAMPS[stamp].name : "?";
}

const char *land_stamp_hint(land_stamp stamp)
{
    return stamp >= 0 && stamp < LAND_STAMP_COUNT ? STAMPS[stamp].hint : "";
}

void land_progress_apply_to_world(const land_progress *progress,
                                  land_state *game)
{
    int cast;
    if (!progress || !game) return;
    land_game_set_difficulty(game, progress->settings.difficulty);
    game->trial_cleared_mask = 0u;
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast)
        if (progress->casts[cast].trials_cleared > 0)
            game->trial_cleared_mask |= UINT32_C(1) << (unsigned int)cast;
    if (game->cast_confirmed && game->cast >= 0 &&
        game->cast < LAND_CAST_COUNT) {
        game->talked_mask = progress->casts[game->cast].heard_mask;
        game->trial_talked_mask =
            progress->casts[game->cast].trial_talk_mask;
    }
}
