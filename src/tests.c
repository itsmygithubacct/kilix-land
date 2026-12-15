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

/* ------------------------------------------------------------ app shell */

#include "app.h"

typedef enum press_kind {
    PRESS_NONE, PRESS_DOWN, PRESS_UP, PRESS_LEFT, PRESS_RIGHT, PRESS_ENTER,
    PRESS_ESCAPE, PRESS_PAUSE, PRESS_ATTACK, PRESS_RETRY, PRESS_HELP
} press_kind;

static void app_press(land_app *app, press_kind kind)
{
    land_input input;
    (void)memset(&input, 0, sizeof input);
    switch (kind) {
    case PRESS_DOWN: input.menu_delta = 1; break;
    case PRESS_UP: input.menu_delta = -1; break;
    case PRESS_LEFT: input.menu_side = -1; break;
    case PRESS_RIGHT: input.menu_side = 1; break;
    case PRESS_ENTER: input.interact_pressed = true; break;
    case PRESS_ESCAPE: input.cancel_pressed = true; break;
    case PRESS_PAUSE: input.pause_pressed = true; break;
    case PRESS_ATTACK: input.attack_pressed = true; break;
    case PRESS_RETRY: input.retry_pressed = true; break;
    case PRESS_HELP: input.help_pressed = true; break;
    case PRESS_NONE:
    default: break;
    }
    input.any_pressed = kind != PRESS_NONE;
    land_app_step(app, &input);
}

static void app_idle(land_app *app, int ticks)
{
    while (ticks-- > 0) app_press(app, PRESS_NONE);
}

static void app_hold(land_app *app, int move_x, int move_y, int ticks)
{
    land_input input;
    (void)memset(&input, 0, sizeof input);
    input.move_x = move_x;
    input.move_y = move_y;
    while (ticks-- > 0) land_app_step(app, &input);
}

static void app_click(land_app *app, float x, float y, bool right)
{
    land_input input;
    (void)memset(&input, 0, sizeof input);
    input.pointer_valid = true;
    input.pointer_moved = true;
    input.pointer_x = x;
    input.pointer_y = y;
    input.click = !right;
    input.right_click = right;
    input.any_pressed = true;
    land_app_step(app, &input);
}

static bool title_select(land_app *app, const char *label)
{
    int index;
    int count = land_app_menu_count(app, LAND_SCREEN_TITLE);
    for (index = 0; index < count; ++index) {
        char buffer[48];
        if (strncmp(land_app_menu_label(app, LAND_SCREEN_TITLE, index, buffer,
                                        sizeof buffer),
                    label, strlen(label)) == 0) {
            while (app->title_cursor != index) app_press(app, PRESS_DOWN);
            app_press(app, PRESS_ENTER);
            return true;
        }
    }
    return false;
}

/* Drives the world's trial to its end with the demo pilot, through the
 * app's own input path. */
static void app_pilot_trial(land_app *app, int limit)
{
    while (limit-- > 0 && app->screen == LAND_SCREEN_PLAY) {
        land_pilot_command command;
        land_input input;
        land_pilot_fight(&app->world, &command);
        (void)memset(&input, 0, sizeof input);
        input.move_x = command.move_x;
        input.move_y = command.move_y;
        input.attack_pressed = command.attack;
        input.aim_pressed = command.aim;
        input.reload_pressed = command.reload;
        land_app_step(app, &input);
    }
}

static bool app_flow(const char *directory)
{
    static land_app app;
    static land_app reloaded;
    char root[PATH_MAX];
    char data[PATH_MAX + 32];
    int guard;
    CHECK(realpath(directory, root) != NULL, "app dir missing");
    CHECK(snprintf(data, sizeof data, "%s/data", root) < (int)sizeof data,
          "app data path");

    land_app_init(&app, data);
    CHECK(app.screen == LAND_SCREEN_TITLE &&
          land_app_menu_count(&app, LAND_SCREEN_TITLE) == 5,
          "fresh title menu");

    app_press(&app, PRESS_ESCAPE);
    CHECK(app.screen == LAND_SCREEN_TITLE && !app.quit_requested,
          "Escape on the title keeps the menu open");

    /* Settings from the title: change difficulty and a volume, return. */
    CHECK(title_select(&app, "SETTINGS") && app.screen == LAND_SCREEN_SETTINGS,
          "title -> settings");
    app_press(&app, PRESS_RIGHT);
    CHECK(app.progress.settings.difficulty == LAND_DIFFICULTY_HARD,
          "difficulty right");
    app_press(&app, PRESS_DOWN);
    app_press(&app, PRESS_LEFT);
    CHECK(app.progress.settings.master_volume == 7, "master volume left");
    app_press(&app, PRESS_ESCAPE);
    CHECK(app.screen == LAND_SCREEN_TITLE && !app.dirty, "settings saved");

    /* Help pages wrap; records open on the title too. */
    CHECK(title_select(&app, "HOW TO PLAY") && app.screen == LAND_SCREEN_HELP,
          "title -> help");
    app_press(&app, PRESS_LEFT);
    CHECK(app.help_page == 3, "help wraps left");
    app_press(&app, PRESS_ESCAPE);
    CHECK(title_select(&app, "RECORDS") && app.screen == LAND_SCREEN_RECORDS,
          "title -> records");
    app_press(&app, PRESS_ESCAPE);

    /* Start: crew select, pick Pip, confirm. */
    CHECK(title_select(&app, "START") && app.screen == LAND_SCREEN_PLAY &&
          app.world.mode == LAND_MODE_CAST_SELECT, "start -> crew select");
    app_press(&app, PRESS_UP);
    app_press(&app, PRESS_ENTER);
    CHECK(app.world.cast == LAND_CAST_PLEB_BOUND &&
          app.world.mode == LAND_MODE_ROOM &&
          app.world.difficulty == LAND_DIFFICULTY_HARD &&
          app.progress.last_cast == LAND_CAST_PLEB_BOUND,
          "crew confirm");

    /* Escape pauses; resume returns. */
    app_press(&app, PRESS_ESCAPE);
    CHECK(app.screen == LAND_SCREEN_PAUSE, "escape pauses");
    {
        uint64_t frozen = app.world.simulation_tick;
        app_idle(&app, 10);
        CHECK(app.world.simulation_tick == frozen, "pause froze the world");
    }
    app_press(&app, PRESS_ENTER);
    CHECK(app.screen == LAND_SCREEN_PLAY, "resume");

    /* A plant panel consumes Escape first. On the plant itself the host
     * routes Escape to pause and keeps the player inside until they leave. */
    {
        static land_app visit;
        uint64_t frozen;
        char label[48];
        land_app_init(&visit, NULL);
        land_app_begin_play(&visit, false);
        visit.world.player_x = LAND_CONSERVATORY_DOOR_LEFT + 30.0f;
        for (guard = 0; guard < 120 && !land_app_in_conservatory(&visit); ++guard)
            app_hold(&visit, 0, -1, 1);
        CHECK(land_app_in_conservatory(&visit), "reach the conservatory");
        app_press(&visit, PRESS_PAUSE);
        CHECK(visit.screen == LAND_SCREEN_PAUSE && visit.pause_cursor == 0,
              "conservatory pause starts on Resume");
        frozen = visit.world.simulation_tick;
        app_idle(&visit, 10);
        CHECK(visit.world.simulation_tick == frozen, "plant pause stops Land");
        app_press(&visit, PRESS_ESCAPE);
        CHECK(land_app_in_conservatory(&visit), "resume into the conservatory");
        app_press(&visit, PRESS_PAUSE);
        app_press(&visit, PRESS_DOWN);
        CHECK(strcmp(land_app_menu_label(&visit, LAND_SCREEN_PAUSE,
                                         visit.pause_cursor, label, sizeof label),
                     "BACK TO THE CREW") == 0, "conservatory has a way out");
        app_press(&visit, PRESS_ENTER);
        CHECK(visit.screen == LAND_SCREEN_PLAY && !visit.quit_requested &&
              visit.world.location == LAND_LOCATION_SOCIAL,
              "back to the crew leaves the plant, keeping Land open");
    }

    /* A click on an ally walks over and opens the conversation; finishing
     * it earns the first stamp and records the ally as heard. */
    {
        float ax;
        float ay;
        land_actor_position(LAND_ACTOR_ALLY_1, &ax, &ay);
        app_click(&app, ax, ay - 40.0f, false);
        guard = 0;
        while (app.world.mode != LAND_MODE_DIALOGUE && guard++ < 600)
            app_idle(&app, 1);
        CHECK(app.world.mode == LAND_MODE_DIALOGUE &&
              app.world.conversation_actor == LAND_ACTOR_ALLY_1,
              "click-to-talk");
        guard = 0;
        while (app.world.mode == LAND_MODE_DIALOGUE && guard++ < 40)
            app_press(&app, PRESS_ENTER);
        CHECK(land_progress_has(&app.progress, LAND_STAMP_FIRST_WORDS) &&
              app.progress.casts[LAND_CAST_PLEB_BOUND].heard_mask == 0x2u &&
              app.stamp_queue_count == 1, "talk stamp");
    }

    /* Into the range and through a trial with the pilot. */
    app_hold(&app, 1, 0, 400);
    CHECK(app.world.location == LAND_LOCATION_TRAINING, "walked into range");
    app_idle(&app, 30);
    app_press(&app, PRESS_ENTER);
    CHECK(land_trial_active(&app.world), "trial from Enter");
    app_pilot_trial(&app, 60 * 200);
    CHECK(app.screen == LAND_SCREEN_RESULTS, "results did not open");
    CHECK(app.results_cleared == (app.world.trial_phase == LAND_TRIAL_CLEARED),
          "results state");
    if (app.results_cleared) {
        CHECK(app.progress.casts[LAND_CAST_PLEB_BOUND].trials_cleared == 1 &&
              app.progress.casts[LAND_CAST_PLEB_BOUND].scores[0].score ==
                  app.results_score &&
              land_progress_has(&app.progress, LAND_STAMP_MEDALIST) &&
              land_progress_has(&app.progress, LAND_STAMP_FIRST_KO),
              "trial clear was not recorded");
    }
    app_idle(&app, 30);
    app_press(&app, PRESS_RETRY);
    CHECK(app.screen == LAND_SCREEN_PLAY &&
          (land_trial_active(&app.world) || !app.results_cleared),
          "retry did not restart");
    app_press(&app, PRESS_ESCAPE);
    CHECK(app.screen == LAND_SCREEN_PAUSE, "pause in range");
    /* RESUME, ABANDON TRIAL, ... */
    app_press(&app, PRESS_DOWN);
    app_press(&app, PRESS_ENTER);
    CHECK(app.screen == LAND_SCREEN_PLAY && !land_trial_active(&app.world),
          "abandon trial");

    /* Back to the title; progress reloads identically in a new app. */
    app_press(&app, PRESS_ESCAPE);
    guard = 0;
    while (app.pause_cursor !=
               land_app_menu_count(&app, LAND_SCREEN_PAUSE) - 2 &&
           guard++ < 20)
        app_press(&app, PRESS_UP);
    app_press(&app, PRESS_ENTER);
    CHECK(app.screen == LAND_SCREEN_TITLE && !app.dirty, "title from pause");
    CHECK(land_app_menu_count(&app, LAND_SCREEN_TITLE) == 6,
          "returning title menu offers CONTINUE");
    land_app_init(&reloaded, data);
    CHECK(reloaded.progress.stamps == app.progress.stamps &&
          reloaded.progress.casts[3].knockouts ==
              app.progress.casts[3].knockouts &&
          reloaded.progress.settings.difficulty == LAND_DIFFICULTY_HARD,
          "progress did not survive a restart");
    app_press(&reloaded, PRESS_ENTER);
    CHECK(reloaded.screen == LAND_SCREEN_PLAY &&
          reloaded.world.cast == LAND_CAST_PLEB_BOUND &&
          reloaded.world.mode == LAND_MODE_ROOM &&
          reloaded.world.talked_mask == 0x2u, "continue resumes the crew");

    /* Idle on the title starts the demo; a key ends it. The demo never
     * touches saved progress. */
    {
        uint32_t stamps = app.progress.stamps;
        int knockouts = land_progress_total_knockouts(&app.progress);
        land_sound drained[LAND_SOUND_QUEUE];
        (void)land_app_take_sounds(&app, drained, LAND_SOUND_QUEUE);
        app_idle(&app, 20 * 60 + 2);
        CHECK(app.attract, "attract did not start");
        {
            bool fought = false;
            bool hit = false;
            int tick;
            for (tick = 0; tick < 60 * 40 && app.attract; ++tick) {
                app_idle(&app, 1);
                fought |= app.demo.location == LAND_LOCATION_TRAINING &&
                          land_trial_active(&app.demo);
                hit |= app.demo.enemy_hp < app.demo.enemy_max_hp;
            }
            CHECK(app.attract && fought && hit,
                  "attract never fought in the range (stage %d)",
                  (int)app.attract_stage);
        }
        CHECK(app.progress.stamps == stamps &&
              land_progress_total_knockouts(&app.progress) == knockouts &&
              app.sound_count == 0, "attract changed progress or sounded");
        app_press(&app, PRESS_ENTER);
        CHECK(!app.attract && app.screen == LAND_SCREEN_TITLE,
              "key did not end attract");
    }
    return true;
}

static kittykb_event key_event(uint32_t key, kittykb_action action,
                               uint32_t modifiers)
{
    kittykb_event event;
    (void)memset(&event, 0, sizeof event);
    event.key = key;
    event.action = action;
    event.modifiers = modifiers;
    return event;
}

static bool input_mapping(void)
{
    land_input input;
    kittykb_event event;
    kittyin_mouse_event mouse;
    kittyin_gamepad_event pad_event;
    land_pad pad;
    ki_td_soft_renderer renderer = {0};
    ki_td_view view;
    int tick;
    int repeats = 0;

    (void)memset(&input, 0, sizeof input);
    event = key_event((uint32_t)'z', KITTYKB_ACTION_PRESS, 0u);
    CHECK(!land_input_key(&input, &event) && input.attack_pressed &&
          input.any_pressed, "Z attacks");
    event = key_event(KITTYKB_KEY_UP, KITTYKB_ACTION_REPEAT, 0u);
    CHECK(!land_input_key(&input, &event) && input.menu_delta == -1,
          "held up repeats in menus");
    event = key_event(KITTYKB_KEY_RIGHT, KITTYKB_ACTION_RELEASE, 0u);
    (void)land_input_key(&input, &event);
    CHECK(input.menu_side == 0, "a release does not move menus");
    event = key_event((uint32_t)'d', KITTYKB_ACTION_PRESS, 0u);
    (void)land_input_key(&input, &event);
    CHECK(input.menu_side == 1, "D moves menus right");
    event = key_event(KITTYKB_KEY_ESCAPE, KITTYKB_ACTION_PRESS, 0u);
    (void)land_input_key(&input, &event);
    event = key_event((uint32_t)'p', KITTYKB_ACTION_PRESS, 0u);
    (void)land_input_key(&input, &event);
    event = key_event(KITTYKB_KEY_F1, KITTYKB_ACTION_PRESS, 0u);
    (void)land_input_key(&input, &event);
    event = key_event((uint32_t)'T', KITTYKB_ACTION_PRESS, 0u);
    (void)land_input_key(&input, &event);
    CHECK(input.cancel_pressed && input.pause_pressed && input.help_pressed &&
          input.retry_pressed, "escape, pause, help and retry keys");
    event = key_event((uint32_t)'q', KITTYKB_ACTION_PRESS, 0u);
    CHECK(land_input_key(&input, &event), "Q quits");
    event = key_event((uint32_t)'c', KITTYKB_ACTION_PRESS, KITTYKB_MOD_CTRL);
    (void)memset(&input, 0, sizeof input);
    CHECK(!land_input_key(&input, &event) && !input.any_pressed &&
          !input.cast_pressed, "Ctrl+C keeps the game and the current crew");
    event.key = 0x0441u;
    event.base_layout_key = 'c';
    CHECK(!land_input_key(&input, &event) && !input.any_pressed &&
          !input.cast_pressed, "base layout Ctrl+C is ignored");
    event.action = KITTYKB_ACTION_RELEASE;
    CHECK(!land_quit_key(&event), "releasing Ctrl+C does not quit");
    event = key_event(3u, KITTYKB_ACTION_PRESS, 0u);
    CHECK(!land_input_key(&input, &event) && !input.any_pressed,
          "legacy Ctrl+C is ignored");
    event = key_event((uint32_t)'c', KITTYKB_ACTION_PRESS, 0u);
    CHECK(!land_input_key(&input, &event) && input.cast_pressed,
          "plain C still changes crew");

    /* The pointer lands in logical space through the frame's origin. */
    CHECK(ki_td_soft_renderer_init(&renderer, 960, 540) &&
          land_render_view(&renderer, &view), "input view");
    (void)memset(&input, 0, sizeof input);
    (void)memset(&mouse, 0, sizeof mouse);
    mouse.pixel_coordinates = true;
    mouse.action = KITTYIN_MOUSE_PRESS;
    mouse.button = 1u;
    mouse.x = 30 + 480;
    mouse.y = 12 + 270;
    CHECK(land_input_mouse(&input, &mouse, &view, 30, 12) && input.click &&
          input.pointer_valid && input.pointer_x > 238.0f &&
          input.pointer_x < 242.0f && input.pointer_y > 133.0f &&
          input.pointer_y < 137.0f, "left click maps to (240,135)");
    mouse.action = KITTYIN_MOUSE_PRESS;
    mouse.button = 3u;
    (void)land_input_mouse(&input, &mouse, &view, 30, 12);
    mouse.action = KITTYIN_MOUSE_WHEEL;
    mouse.wheel_y = 1;
    (void)land_input_mouse(&input, &mouse, &view, 30, 12);
    CHECK(input.right_click && input.wheel == 1, "right click and wheel");
    mouse.pixel_coordinates = false;
    CHECK(!land_input_mouse(&input, &mouse, &view, 30, 12),
          "cell coordinates are refused");
    ki_td_soft_renderer_destroy(&renderer);

    /* A pad: A interacts, Start pauses, the stick walks and repeats. */
    (void)memset(&pad, 0, sizeof pad);
    (void)memset(&input, 0, sizeof input);
    (void)memset(&pad_event, 0, sizeof pad_event);
    pad_event.kind = KITTYIN_GAMEPAD_BUTTON;
    pad_event.control = 0u;
    pad_event.value = 1;
    land_pad_event(&pad, &pad_event, &input);
    pad_event.control = 7u;
    land_pad_event(&pad, &pad_event, &input);
    pad_event.control = 2u;
    pad_event.initial = true;
    land_pad_event(&pad, &pad_event, &input);
    CHECK(input.interact_pressed && input.pause_pressed &&
          !input.attack_pressed, "pad buttons (initial state ignored)");
    pad_event.kind = KITTYIN_GAMEPAD_AXIS;
    pad_event.control = 1u;
    pad_event.value = -32000;
    (void)memset(&input, 0, sizeof input);
    land_pad_event(&pad, &pad_event, &input);
    land_pad_tick(&pad, &input);
    CHECK(input.menu_delta == 0 && input.move_y == 0 && !input.any_pressed,
          "initial stick state leaves the menu and movement idle");
    pad_event.initial = false;
    land_pad_event(&pad, &pad_event, &input);
    for (tick = 0; tick < 40; ++tick) {
        (void)memset(&input, 0, sizeof input);
        land_pad_tick(&pad, &input);
        CHECK(input.move_y == -1, "stick walks up");
        if (input.menu_delta == -1) repeats++;
    }
    CHECK(repeats == 4, "stick repeats in menus (%d)", repeats);
    pad_event.value = 0;
    land_pad_event(&pad, &pad_event, &input);
    (void)memset(&input, 0, sizeof input);
    land_pad_tick(&pad, &input);
    CHECK(input.move_y == 0 && input.menu_delta == 0, "stick released");

    /* Every button of the layout the README documents, one action each:
     * A B X Y LB RB Back Start on buttons 0..7. */
    {
        int button;
        for (button = 0; button < 8; ++button) {
            bool flags[8];
            int set = 0;
            int flag;
            (void)memset(&input, 0, sizeof input);
            pad_event.kind = KITTYIN_GAMEPAD_BUTTON;
            pad_event.initial = false;
            pad_event.control = (uint8_t)button;
            pad_event.value = 1;
            land_pad_event(&pad, &pad_event, &input);
            flags[0] = input.interact_pressed;
            flags[1] = input.cancel_pressed;
            flags[2] = input.attack_pressed;
            flags[3] = input.aim_pressed;
            flags[4] = input.reload_pressed;
            flags[5] = input.retry_pressed;
            flags[6] = input.cast_pressed;
            flags[7] = input.pause_pressed;
            for (flag = 0; flag < 8; ++flag) set += flags[flag] ? 1 : 0;
            CHECK(flags[button] && set == 1 && input.any_pressed,
                  "pad button %d maps to exactly its action", button);
            pad_event.value = 0;
            (void)memset(&input, 0, sizeof input);
            land_pad_event(&pad, &pad_event, &input);
            CHECK(!input.any_pressed, "pad button %d release is quiet",
                  button);
        }
    }
    /* The d-pad arrives as hat axes 6 (x) and 7 (y). */
    pad_event.kind = KITTYIN_GAMEPAD_AXIS;
    pad_event.control = 6u;
    pad_event.value = 32767;
    land_pad_event(&pad, &pad_event, &input);
    (void)memset(&input, 0, sizeof input);
    land_pad_tick(&pad, &input);
    CHECK(input.move_x == 1 && input.menu_side == 1, "d-pad right");
    pad_event.value = 0;
    land_pad_event(&pad, &pad_event, &input);
    pad_event.control = 7u;
    pad_event.value = 32767;
    land_pad_event(&pad, &pad_event, &input);
    (void)memset(&input, 0, sizeof input);
    land_pad_tick(&pad, &input);
    CHECK(input.move_y == 1 && input.menu_delta == 1, "d-pad down");
    return true;
}

/* Feeds one pixel-coordinate mouse event at (screen_x, screen_y) and steps
 * the title; returns the row the pointer lands on, or -1. */
static int title_row_at(land_app *app, const ki_td_view *view, int screen_x,
                        int screen_y, int origin_x, int origin_y)
{
    land_input input;
    kittyin_mouse_event mouse;
    (void)memset(&input, 0, sizeof input);
    (void)memset(&mouse, 0, sizeof mouse);
    mouse.pixel_coordinates = true;
    mouse.action = KITTYIN_MOUSE_MOVE;
    mouse.x = screen_x + origin_x;
    mouse.y = screen_y + origin_y;
    if (!land_input_mouse(&input, &mouse, view, origin_x, origin_y))
        return -2;
    land_app_step(app, &input);
    return app->hover;
}

/*
 * Click offsets at the sizes a terminal really hands Land: 800x450 draws the
 * 480x270 stage at a fractional 1.67x and 1280x720 at a letterboxed 2x, and
 * the frame may sit at an origin inside the window. For every title row,
 * the pixels just inside its top-left and bottom-right corners and its
 * centre must hover that row, and the pixels just outside must not.
 */
static bool pointer_offsets(void)
{
    static land_app app;
    static const int sizes[][2] = {
        {800, 450}, {1280, 720}, {960, 540}, {792, 432}, {760, 410},
    };
    static const int origins[][2] = {{0, 0}, {13, 7}};
    size_t size;
    size_t origin;
    for (size = 0u; size < sizeof sizes / sizeof sizes[0]; ++size) {
        ki_td_soft_renderer renderer = {0};
        ki_td_view view;
        CHECK(ki_td_soft_renderer_init(&renderer, sizes[size][0],
                                       sizes[size][1]) &&
              land_render_view(&renderer, &view),
              "pointer view %dx%d", sizes[size][0], sizes[size][1]);
        ki_td_soft_renderer_destroy(&renderer);
        for (origin = 0u; origin < sizeof origins / sizeof origins[0];
             ++origin) {
            int ox = origins[origin][0];
            int oy = origins[origin][1];
            int count;
            int row;
            land_app_init(&app, NULL);
            count = land_app_menu_count(&app, LAND_SCREEN_TITLE);
            CHECK(count > 0, "title has rows");
            for (row = 0; row < count; ++row) {
                float x, y, w, h;
                int left, top, right, bottom;
                CHECK(land_app_menu_rect(&app, LAND_SCREEN_TITLE, row, &x,
                                         &y, &w, &h), "title row rect");
                left = ki_td_screen_x(&view, x);
                top = ki_td_screen_y(&view, y);
                right = ki_td_screen_x(&view, x + w);
                bottom = ki_td_screen_y(&view, y + h);
                CHECK(title_row_at(&app, &view, left + 1, top + 1, ox, oy) ==
                      row &&
                      title_row_at(&app, &view, right - 2, bottom - 2, ox,
                                   oy) == row &&
                      title_row_at(&app, &view, (left + right) / 2,
                                   (top + bottom) / 2, ox, oy) == row,
                      "pointer inside title row %d at %dx%d origin %d,%d",
                      row, sizes[size][0], sizes[size][1], ox, oy);
                CHECK(title_row_at(&app, &view, left - 2, (top + bottom) / 2,
                                   ox, oy) != row &&
                      title_row_at(&app, &view, right + 1,
                                   (top + bottom) / 2, ox, oy) != row,
                      "pointer beside title row %d at %dx%d origin %d,%d",
                      row, sizes[size][0], sizes[size][1], ox, oy);
            }
        }
    }
    return true;
}

int land_test_app(const char *directory)
{
    if (!directory || !input_mapping() || !pointer_offsets() ||
        !app_flow(directory))
        return EXIT_FAILURE;
    (void)printf("PASS app input=keys+mouse+pad pad-buttons=8 "
                 "pointer=800x450,1280x720,960x540,792x432,760x410 title=menus "
                 "settings=persisted help=4-pages "
                 "pause=freezes click-to-talk=yes trial=results+records "
                 "continue=restored attract=demo-only\n");
    return EXIT_SUCCESS;
}

/* --------------------------------------------------------- app render */

static bool write_frame(ki_td_soft_renderer *renderer, const land_app *app,
                        const land_graphics *graphics, const char *directory,
                        const char *name, int *files)
{
    char path[1024];
    int written = snprintf(path, sizeof path, "%s/%s.ppm", directory, name);
    if (written <= 0 || (size_t)written >= sizeof path ||
        !land_app_render(renderer, app, graphics, NULL) ||
        !sr_write_ppm(ki_td_soft_canvas(renderer), path)) {
        (void)fprintf(stderr, "FAIL app render %s\n", name);
        return false;
    }
    (*files)++;
    return true;
}

static void seed_records(land_app *app)
{
    land_score_entry entry;
    int cast;
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast) {
        land_cast_record *record = &app->progress.casts[cast];
        record->heard_mask = cast == 0 ? 0x0eu : 0x02u;
        record->knockouts = 14 + cast * 3;
        record->trials_cleared = cast < 3 ? 2 : 0;
        record->best_combo = 9 + cast;
        record->best_medal = cast < 3 ? (land_medal)(2 - cast % 3) :
                             LAND_MEDAL_NONE;
        if (cast < 3) {
            (void)memset(&entry, 0, sizeof entry);
            entry.score = 13450 - cast * 900;
            entry.seconds = 34 + cast * 5;
            entry.hits_taken = 1;
            entry.medal = record->best_medal;
            entry.difficulty = LAND_DIFFICULTY_NORMAL;
            (void)land_progress_record_score(&app->progress, (land_cast)cast,
                                             &entry);
            entry.score -= 2300;
            entry.medal = LAND_MEDAL_BRONZE;
            entry.difficulty = LAND_DIFFICULTY_EASY;
            (void)land_progress_record_score(&app->progress, (land_cast)cast,
                                             &entry);
        }
    }
    app->progress.stamps = 0x0a5bu;
    app->progress.play_seconds = 3 * 3600 + 17 * 60;
}

/* Opaque rows a hero covers on a cleared canvas, in logical pixels. The
 * shadow is skipped by counting only rows above the feet. */
static int drawn_hero_height(ki_td_soft_renderer *renderer,
                             const land_graphics *graphics, land_cast cast,
                             bool title)
{
    ki_td_view view;
    land_state pose;
    sr_canvas *canvas;
    int top = -1;
    int y;
    land_game_init(&pose);
    pose.cast_cursor = cast;
    (void)land_game_confirm_cast(&pose);
    pose.player_x = 240.0f;
    pose.player_y = 200.0f;
    pose.facing = LAND_FACING_DOWN;
    pose.player_moving = false;
    if (!land_render_view(renderer, &view)) return -1;
    ki_td_soft_clear(renderer, UINT32_C(0x000000));
    if (title)
        land_render_title_hero(renderer, &view, &pose, graphics, 76);
    else
        land_render_actor(renderer, &view, &pose, graphics, LAND_ACTOR_HERO);
    canvas = ki_td_soft_canvas(renderer);
    for (y = 0; y < canvas->h && top < 0; ++y) {
        int x;
        for (x = 0; x < canvas->w; ++x)
            if ((canvas->px[(size_t)y * (size_t)canvas->w + (size_t)x] &
                 UINT32_C(0xffffff)) != 0u) {
                top = y;
                break;
            }
    }
    if (top < 0) return 0;
    return (int)((float)(ki_td_screen_y(&view, pose.player_y) - top) /
                 view.scale + 0.5f);
}

/* Arden's 16x24 sheet stood a head taller than the rest of the title
 * line-up at the room's 4x; the title draws it at a whole 3x instead. */
static bool check_title_heroes(ki_td_soft_renderer *renderer,
                               const land_graphics *graphics)
{
    int cast;
    int arden_room;
    int arden_title;
    CHECK(land_render_title_hero_height(24, 76) == 72,
          "title hero 16x24 sheet height %d",
          land_render_title_hero_height(24, 76));
    CHECK(land_render_title_hero_height(222, 76) == 76 &&
          land_render_title_hero_height(64, 76) == 64 &&
          land_render_title_hero_height(0, 76) == 0,
          "title hero height for large or empty sheets");
    arden_room = drawn_hero_height(renderer, graphics, LAND_CAST_FANTASY,
                                   false);
    arden_title = drawn_hero_height(renderer, graphics, LAND_CAST_FANTASY,
                                    true);
    CHECK(arden_title > 0 && arden_title <= 76 && arden_title < arden_room,
          "title Arden height %d (room %d, limit 76)", arden_title,
          arden_room);
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast) {
        int height = drawn_hero_height(renderer, graphics, (land_cast)cast,
                                       true);
        CHECK(height > 40 && height <= 80, "title hero %d height %d", cast,
              height);
    }
    return true;
}

int land_test_app_render(const char *directory, const char *asset_root)
{
    static land_app app;
    land_graphics graphics;
    ki_td_soft_renderer renderer = {0};
    int files = 0;
    bool ok = true;
    if (!directory || !land_graphics_init(&graphics, asset_root))
        return EXIT_FAILURE;
    if (!ki_td_soft_renderer_init(&renderer, 960, 540)) {
        land_graphics_shutdown(&graphics);
        return EXIT_FAILURE;
    }
    ok = check_title_heroes(&renderer, &graphics);
    land_app_init(&app, NULL);
    app_idle(&app, 80);
    ok = ok && write_frame(&renderer, &app, &graphics, directory,
                           "title-new", &files);
    seed_records(&app);
    app.title_cursor = 0;
    app_idle(&app, 40);
    ok = ok && write_frame(&renderer, &app, &graphics, directory, "title",
                           &files);
    ok = ok && ki_td_soft_renderer_resize(&renderer, 800, 450) &&
         write_frame(&renderer, &app, &graphics, directory, "title-800x450",
                     &files);
    ok = ok && ki_td_soft_renderer_resize(&renderer, 1280, 720) &&
         write_frame(&renderer, &app, &graphics, directory, "title-1280x720",
                     &files);
    ok = ok && ki_td_soft_renderer_resize(&renderer, 960, 540);
    (void)title_select(&app, "RECORDS");
    app_idle(&app, 20);
    ok = ok && write_frame(&renderer, &app, &graphics, directory, "records",
                           &files);
    app_press(&app, PRESS_ESCAPE);
    (void)title_select(&app, "SETTINGS");
    app_press(&app, PRESS_DOWN);
    app_idle(&app, 20);
    ok = ok && write_frame(&renderer, &app, &graphics, directory, "settings",
                           &files);
    app_press(&app, PRESS_ESCAPE);
    (void)title_select(&app, "HOW TO PLAY");
    {
        int page;
        for (page = 0; page < 4 && ok; ++page) {
            char name[32];
            app_idle(&app, 20);
            (void)snprintf(name, sizeof name, "help-%d", page + 1);
            ok = write_frame(&renderer, &app, &graphics, directory, name,
                             &files);
            app_press(&app, PRESS_RIGHT);
        }
    }
    app_press(&app, PRESS_ESCAPE);
    (void)title_select(&app, "CHOOSE CREW");
    app_idle(&app, 30);
    ok = ok && write_frame(&renderer, &app, &graphics, directory,
                           "crew-select", &files);
    app_press(&app, PRESS_DOWN);
    app_press(&app, PRESS_ENTER);
    app_idle(&app, 40);
    ok = ok && write_frame(&renderer, &app, &graphics, directory, "room",
                           &files);
    app_press(&app, PRESS_ESCAPE);
    app_idle(&app, 20);
    ok = ok && write_frame(&renderer, &app, &graphics, directory, "pause",
                           &files);
    app_press(&app, PRESS_ESCAPE);
    app_hold(&app, 1, 0, 400);
    app_idle(&app, 40);
    ok = ok && write_frame(&renderer, &app, &graphics, directory,
                           "range-banner", &files);
    app_idle(&app, 120);
    app_press(&app, PRESS_ENTER);
    app_idle(&app, 75);
    ok = ok && write_frame(&renderer, &app, &graphics, directory,
                           "trial-countdown", &files);
    {
        int guard = 0;
        bool shot_hit = false;
        bool shot_late = false;
        while (app.screen == LAND_SCREEN_PLAY && guard++ < 60 * 200 && ok) {
            land_pilot_command command;
            land_input input;
            land_pilot_fight(&app.world, &command);
            (void)memset(&input, 0, sizeof input);
            input.move_x = command.move_x;
            input.move_y = command.move_y;
            input.attack_pressed = command.attack;
            input.aim_pressed = command.aim;
            input.reload_pressed = command.reload;
            land_app_step(&app, &input);
            if (!shot_hit && app.hitstop_ticks > 0 && app.fx.particles[0].life
                > 0 && app.world.trial_round >= 1) {
                shot_hit = true;
                ok = write_frame(&renderer, &app, &graphics, directory,
                                 "trial-hit", &files);
            }
            if (!shot_late && app.world.trial_round >= 4 &&
                app.world.enemy_hp > 0 && app.world.enemy_hp * 2 <
                app.world.enemy_max_hp) {
                shot_late = true;
                ok = write_frame(&renderer, &app, &graphics, directory,
                                 "trial-champion", &files);
            }
        }
    }
    app_idle(&app, 90);
    ok = ok && app.screen == LAND_SCREEN_RESULTS &&
         write_frame(&renderer, &app, &graphics, directory, "results",
                     &files);
    ok = ok && ki_td_soft_renderer_resize(&renderer, 800, 450) &&
         write_frame(&renderer, &app, &graphics, directory,
                     "results-800x450", &files);
    ok = ok && ki_td_soft_renderer_resize(&renderer, 960, 540);
    /* A failed run: knocked out in round one. */
    app_press(&app, PRESS_RETRY);
    app.world.player_hp = 1;
    {
        int guard = 0;
        while (app.screen == LAND_SCREEN_PLAY && guard++ < 60 * 60)
            app_idle(&app, 1);
    }
    app_idle(&app, 60);
    ok = ok && app.screen == LAND_SCREEN_RESULTS &&
         write_frame(&renderer, &app, &graphics, directory, "results-fail",
                     &files);
    /* The demo. */
    {
        static land_app demo;
        land_app_init(&demo, NULL);
        land_app_start_attract(&demo);
        app_idle(&demo, 140);
        ok = ok && write_frame(&renderer, &demo, &graphics, directory,
                               "attract-talk", &files);
        app_idle(&demo, 60 * 12);
        ok = ok && write_frame(&renderer, &demo, &graphics, directory,
                               "attract-fight", &files);
    }
    ki_td_soft_renderer_destroy(&renderer);
    land_graphics_shutdown(&graphics);
    if (!ok) return EXIT_FAILURE;
    (void)printf("PASS app-render files=%d screens=title,records,settings,"
                 "help,crew,room,pause,range,trial,results,attract "
                 "title-heroes=integer-scale sizes=800x450,960x540,1280x720 directory=%s\n", files,
                 directory);
    return EXIT_SUCCESS;
}
