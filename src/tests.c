/*
 * Tests for the overhaul's systems: the Range Trial, difficulty, the demo
 * pilot, and saved progress. Each prints one PASS line or FAIL lines and
 * returns a process exit code, like the rest of Land's self tests.
 */
#include "tests.h"
#include "progress.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#define CHECK(condition, ...) do {                                        \
    if (!(condition)) {                                                   \
        (void)fprintf(stderr, "FAIL " __VA_ARGS__);                       \
        (void)fputc('\n', stderr);                                        \
        return false;                                                     \
    }                                                                     \
} while (0)

static void enter_range(land_state *game, land_cast cast,
                        land_difficulty difficulty)
{
    land_game_init(game);
    game->cast_cursor = cast;
    (void)land_game_confirm_cast(game);
    land_game_set_difficulty(game, difficulty);
    game->player_x = 459.0f;
    land_game_update(game, 1, 0, LAND_TICK_SECONDS);
}

typedef struct trial_run {
    land_trial_phase phase;
    int round;
    int seconds;
    int hits_taken;
    int score;
    land_medal medal;
    int ticks;
    uint32_t events;
    bool valid;
} trial_run;

static trial_run pilot_trial(land_cast cast, land_difficulty difficulty,
                             uint32_t seed)
{
    land_state game;
    trial_run run;
    char error[128];
    (void)memset(&run, 0, sizeof run);
    run.valid = true;
    enter_range(&game, cast, difficulty);
    game.rng = seed;
    if (!land_game_start_trial(&game)) {
        run.valid = false;
        return run;
    }
    while (run.ticks++ < 60 * 300 &&
           (game.trial_phase == LAND_TRIAL_COUNTDOWN ||
            game.trial_phase == LAND_TRIAL_FIGHT)) {
        land_pilot_command command;
        land_pilot_fight(&game, &command);
        land_pilot_apply(&game, &command);
        run.events |= game.events;
        game.events = 0u;
        if (!land_game_validate(&game, error, sizeof error)) {
            (void)fprintf(stderr, "FAIL trial state cast=%d tick=%d: %s\n",
                          (int)cast, run.ticks, error);
            run.valid = false;
            break;
        }
    }
    run.phase = game.trial_phase;
    run.round = game.trial_round;
    run.seconds = game.trial_ticks / LAND_SIMULATION_HZ;
    run.hits_taken = game.trial_hits_taken;
    run.score = game.trial_score;
    run.medal = game.trial_medal;
    return run;
}

static bool trial_rules(void)
{
    land_state game;
    int cast;
    int round;
    /* Rosters: five valid, distinct ordinary opponents per cast. */
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast)
        for (round = 0; round < LAND_TRIAL_ROUNDS; ++round) {
            int kind = land_trial_roster_kind((land_cast)cast, round);
            int other;
            CHECK(kind >= 0 &&
                  kind < land_enemy_catalog_count((land_cast)cast),
                  "trial roster cast=%d round=%d", cast, round);
            for (other = 0; other < round; ++other)
                CHECK(land_trial_roster_kind((land_cast)cast, other) != kind,
                      "trial roster repeats cast=%d", cast);
        }
    CHECK(land_trial_enemy_hp(1, 0) == 1 && land_trial_enemy_hp(1, 2) == 3 &&
          land_trial_enemy_hp(1, 4) == 6 && land_trial_enemy_hp(40, 1) == 48 &&
          land_trial_enemy_hp(40, 4) == 100, "trial toughness table");
    CHECK(land_trial_combo_multiplier_tenths(0) == 10 &&
          land_trial_combo_multiplier_tenths(5) == 15 &&
          land_trial_combo_multiplier_tenths(99) == 30, "combo multiplier");
    /* Medals: platinum needs flawless, par and Normal or harder. */
    CHECK(land_trial_medal_for(LAND_CAST_FANTASY, LAND_DIFFICULTY_NORMAL,
                               10, 0) == LAND_MEDAL_PLATINUM &&
          land_trial_medal_for(LAND_CAST_FANTASY, LAND_DIFFICULTY_EASY,
                               10, 0) == LAND_MEDAL_GOLD &&
          land_trial_medal_for(LAND_CAST_FANTASY, LAND_DIFFICULTY_HARD,
                               10, 2) == LAND_MEDAL_GOLD &&
          land_trial_medal_for(LAND_CAST_FANTASY, LAND_DIFFICULTY_HARD,
                               500, 1) == LAND_MEDAL_SILVER &&
          land_trial_medal_for(LAND_CAST_FANTASY, LAND_DIFFICULTY_HARD,
                               10, 9) == LAND_MEDAL_SILVER &&
          land_trial_medal_for(LAND_CAST_FANTASY, LAND_DIFFICULTY_HARD,
                               500, 9) == LAND_MEDAL_BRONZE,
          "medal rules");

    /* Start conditions: only in the range, and not twice. */
    land_game_init(&game);
    (void)land_game_confirm_cast(&game);
    CHECK(!land_game_start_trial(&game), "trial started in the social room");
    enter_range(&game, LAND_CAST_FANTASY, LAND_DIFFICULTY_NORMAL);
    CHECK(land_game_interact(&game) &&
          game.trial_phase == LAND_TRIAL_COUNTDOWN &&
          (game.events & LAND_EVENT_TRIAL_START) != 0u &&
          !land_game_start_trial(&game),
          "Enter in the range did not start one trial");
    CHECK(game.enemy_kind ==
          land_trial_roster_kind(LAND_CAST_FANTASY, 0),
          "trial did not open on its first roster opponent");
    /* The countdown holds everyone still and refuses attacks. */
    {
        float x = game.player_x;
        int hp = game.enemy_hp;
        int tick;
        int counts = 0;
        CHECK(!land_game_attack(&game), "attack during countdown");
        game.events = 0u;
        for (tick = 0; tick < LAND_TRIAL_COUNTDOWN_TICKS - 1; ++tick) {
            land_game_update(&game, 1, 0, LAND_TICK_SECONDS);
            if ((game.events & LAND_EVENT_COUNTDOWN) != 0u) counts++;
            game.events = 0u;
        }
        CHECK(game.player_x == x && game.enemy_hp == hp &&
              game.enemy_action == LAND_ENEMY_ACTION_IDLE && counts == 2,
              "countdown did not freeze the range (counts=%d)", counts);
        land_game_update(&game, 0, 0, LAND_TICK_SECONDS);
        CHECK(game.trial_phase == LAND_TRIAL_FIGHT &&
              (game.events & LAND_EVENT_GO) != 0u, "countdown never said GO");
    }
    /* Losing ends the trial, and recovery returns to free practice with a
     * fresh, ordinary opponent. */
    {
        int guard = 0;
        game.player_hp = 1;
        game.player_x = 300.0f;
        game.player_y = game.enemy_y;
        while (game.player_hp > 0 && guard++ < 4000)
            land_game_update(&game, 0, 0, LAND_TICK_SECONDS);
        CHECK(game.trial_phase == LAND_TRIAL_FAILED &&
              (game.events & LAND_EVENT_TRIAL_FAIL) != 0u &&
              game.trial_medal == LAND_MEDAL_NONE,
              "knockout did not fail the trial");
        guard = 0;
        while (game.player_recovery_ticks > 0 && guard++ < 4000)
            land_game_update(&game, 0, 0, LAND_TICK_SECONDS);
        CHECK(game.trial_phase == LAND_TRIAL_OFF && !game.champion &&
              game.player_hp == game.player_max_hp,
              "recovery did not return to free practice");
    }
    /* Leaving the range abandons a trial. */
    enter_range(&game, LAND_CAST_LEGEND, LAND_DIFFICULTY_NORMAL);
    CHECK(land_game_start_trial(&game), "second trial start");
    land_game_cancel(&game);
    CHECK(game.location == LAND_LOCATION_SOCIAL &&
          game.trial_phase == LAND_TRIAL_OFF, "leaving kept the trial");
    return true;
}

static bool difficulty_rules(void)
{
    /* The same opponent, the same roll: Easy hits softer and later, Hard
     * harder and sooner, Normal is untouched. */
    int damage[LAND_DIFFICULTY_COUNT];
    int windup[LAND_DIFFICULTY_COUNT];
    int difficulty;
    for (difficulty = 0; difficulty < LAND_DIFFICULTY_COUNT; ++difficulty) {
        land_state game;
        int guard = 0;
        enter_range(&game, LAND_CAST_CHUMRUNNER, (land_difficulty)difficulty);
        game.rng = UINT32_C(77);
        game.player_x = 300.0f;
        game.player_y = game.enemy_y;
        game.enemy_attack_cooldown_ticks = 0;
        while (game.enemy_action != LAND_ENEMY_ACTION_ATTACK &&
               guard++ < 600)
            land_game_update(&game, 0, 0, LAND_TICK_SECONDS);
        CHECK(game.enemy_action == LAND_ENEMY_ACTION_ATTACK,
              "no opponent attack difficulty=%d", difficulty);
        damage[difficulty] = game.enemy_attack_damage;
        windup[difficulty] = game.enemy_attack_total_ticks -
                             game.enemy_attack_impact_ticks;
    }
    CHECK(damage[0] < damage[1] && damage[1] < damage[2] &&
          windup[0] > windup[1] && windup[1] > windup[2],
          "difficulty damage %d/%d/%d windup %d/%d/%d", damage[0],
          damage[1], damage[2], windup[0], windup[1], windup[2]);
    return true;
}

static bool pilot_clears_trials(int *clears, char *summary, size_t size)
{
    int cast;
    size_t used = 0u;
    *clears = 0;
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast) {
        trial_run first = pilot_trial((land_cast)cast,
                                      LAND_DIFFICULTY_NORMAL, 1234u);
        trial_run again = pilot_trial((land_cast)cast,
                                      LAND_DIFFICULTY_NORMAL, 1234u);
        trial_run easy = pilot_trial((land_cast)cast,
                                     LAND_DIFFICULTY_EASY, 99u);
        int written;
        CHECK(first.valid && again.valid && easy.valid,
              "trial run invalid cast=%d", cast);
        CHECK(first.phase == LAND_TRIAL_CLEARED &&
              first.round == LAND_TRIAL_ROUNDS &&
              easy.phase == LAND_TRIAL_CLEARED,
              "pilot did not clear cast=%d phase=%d round=%d", cast,
              (int)first.phase, first.round);
        CHECK(first.score == again.score && first.ticks == again.ticks &&
              first.hits_taken == again.hits_taken,
              "trial is not deterministic cast=%d", cast);
        CHECK(first.medal >= LAND_MEDAL_BRONZE && first.score > 0 &&
              (first.events & LAND_EVENT_TRIAL_CLEAR) != 0u &&
              (first.events & LAND_EVENT_ROUND_CLEAR) != 0u &&
              (first.events & LAND_EVENT_HIT) != 0u,
              "trial result cast=%d", cast);
        CHECK(first.seconds <= land_trial_par_seconds((land_cast)cast),
              "pilot slower than par cast=%d (%ds)", cast, first.seconds);
        written = snprintf(summary + used, size - used, "%s%d:%ds/%s",
                           cast ? "," : "", cast, first.seconds,
                           land_medal_name(first.medal));
        if (written > 0 && (size_t)written < size - used)
            used += (size_t)written;
        *clears += 2;
    }
    return true;
}

int land_test_trial(void)
{
    char summary[160] = "";
    int clears = 0;
    if (!trial_rules() || !difficulty_rules() ||
        !pilot_clears_trials(&clears, summary, sizeof summary))
        return EXIT_FAILURE;
    (void)printf("PASS trial rosters=4x%d medals=4 countdown=frozen "
                 "fail=free-practice difficulty=3 pilot-clears=%d "
                 "deterministic=yes runs=%s\n",
                 LAND_TRIAL_ROUNDS, clears, summary);
    return EXIT_SUCCESS;
}

static bool progress_roundtrip(const char *directory)
{
    land_progress progress;
    land_progress loaded;
    land_score_entry entry;
    char root[PATH_MAX];
    char path[PATH_MAX + 32];
    char text[4096];
    char again[4096];
    size_t length = 0u;
    size_t length_again = 0u;
    int slot;
    CHECK(realpath(directory, root) != NULL, "progress dir missing");
    CHECK(snprintf(path, sizeof path, "%s/nested/kilix-land", root) <
          (int)sizeof path, "progress path");

    land_progress_defaults(&progress);
    CHECK(progress.settings.difficulty == LAND_DIFFICULTY_NORMAL &&
          progress.casts[0].best_medal == LAND_MEDAL_NONE,
          "progress defaults");
    /* Scores insert best-first and fall off the bottom. */
    for (slot = 0; slot < 7; ++slot) {
        (void)memset(&entry, 0, sizeof entry);
        entry.score = 1000 + slot * 100;
        entry.seconds = 30 + slot;
        entry.medal = LAND_MEDAL_SILVER;
        entry.difficulty = LAND_DIFFICULTY_HARD;
        (void)land_progress_record_score(&progress, LAND_CAST_PLEB_BOUND,
                                         &entry);
    }
    CHECK(progress.casts[3].scores[0].score == 1600 &&
          progress.casts[3].scores[4].score == 1200, "score table order");
    entry.score = 50;
    CHECK(land_progress_record_score(&progress, LAND_CAST_PLEB_BOUND,
                                     &entry) == -1, "low score placed");
    CHECK(land_progress_award(&progress, LAND_STAMP_CHAIN) &&
          !land_progress_award(&progress, LAND_STAMP_CHAIN) &&
          land_progress_stamp_count(&progress) == 1, "stamp award");
    progress.casts[1].heard_mask = 0x0au;
    progress.casts[1].knockouts = 12;
    progress.casts[1].trials_cleared = 2;
    progress.casts[1].best_medal = LAND_MEDAL_GOLD;
    progress.settings.music_volume = 3;
    progress.settings.screen_shake = false;
    progress.settings.text_speed = LAND_TEXT_FAST;
    progress.last_cast = 2;
    progress.visited_conservatory = true;

    /* The save creates its directory, and reloads byte for byte. */
    CHECK(land_progress_save(&progress, path), "progress save");
    CHECK(snprintf(text, sizeof text, "%s/progress.txt", path) <
          (int)sizeof text, "progress file path");
    CHECK(land_progress_load(&loaded, text), "progress load");
    CHECK(land_progress_encode(&progress, text, sizeof text, &length) &&
          land_progress_encode(&loaded, again, sizeof again,
                               &length_again) &&
          length == length_again && memcmp(text, again, length) == 0,
          "progress did not round trip");

    /* Damage: garbage, out-of-range values and a missing file. */
    land_progress_decode(&loaded,
        "kilix-land-progress 99\nmaster 400\ndifficulty -3\nstamps 4294967295\n"
        "nonsense line\nscore legend 900 10 0 3 1\nscore legend 5000 9 0 7 9\n"
        "cast mystery heard 15 trial-talk 0 knockouts 1 cleared 0 combo 0 "
        "medal 0\nlast-cast 77\n");
    CHECK(loaded.settings.master_volume == LAND_VOLUME_MAX &&
          loaded.settings.difficulty == LAND_DIFFICULTY_EASY &&
          land_progress_stamp_count(&loaded) == LAND_STAMP_COUNT &&
          loaded.casts[0].scores[0].score == 5000 &&
          loaded.casts[0].scores[0].medal == LAND_MEDAL_PLATINUM &&
          loaded.casts[0].scores[1].score == 900 &&
          loaded.last_cast == LAND_CAST_COUNT - 1,
          "damaged progress was not sanitised");
    CHECK(snprintf(text, sizeof text, "%s/absent/progress.txt", root) <
          (int)sizeof text, "absent path");
    CHECK(land_progress_load(&loaded, text) &&
          loaded.settings.master_volume == 8, "missing file is not defaults");

    /* The world picks up difficulty, conversations and trial unlocks. */
    {
        land_state game;
        land_game_init(&game);
        game.cast_cursor = LAND_CAST_CHUMRUNNER;
        (void)land_game_confirm_cast(&game);
        progress.settings.difficulty = LAND_DIFFICULTY_HARD;
        land_progress_apply_to_world(&progress, &game);
        CHECK(game.difficulty == LAND_DIFFICULTY_HARD &&
              game.talked_mask == 0x0au &&
              (game.trial_cleared_mask & 0x2u) != 0u,
              "progress did not reach the world");
        /* A cleared trial turns a heard ally's next talk into the trial
         * exchange, once. */
        game.player_x = 240.0f;
        game.player_y = 216.0f;
        game.talked_mask = 0x0eu;
        CHECK(land_game_interact(&game) && land_dialogue_count(&game) == 3,
              "trial conversation not offered");
        while (game.mode == LAND_MODE_DIALOGUE)
            (void)land_game_interact(&game);
        CHECK((game.trial_talked_mask & 0x4u) != 0u &&
              land_game_interact(&game) && land_dialogue_count(&game) == 2,
              "trial conversation repeated");
    }
    return true;
}

int land_test_progress(const char *directory)
{
    if (!directory || !progress_roundtrip(directory)) return EXIT_FAILURE;
    (void)printf("PASS progress save=atomic reload=byte-identical "
                 "scores=top-%d stamps=%d damaged=sanitised world=applied\n",
                 LAND_SCORE_SLOTS, LAND_STAMP_COUNT);
    return EXIT_SUCCESS;
}
