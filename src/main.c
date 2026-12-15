#include "kilix_land.h"
#include "conservatory.h"
#include "tests.h"
#include "app.h"

#include "pg_save.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

/* A terminal that is still opening its tab can answer the graphics probe
 * late: give it longer, then probe once more, so a late reply still counts
 * instead of ending the game before it starts. */
static int start_terminal(kittyts_session *session, int input_fd,
                          int output_fd, const kittyts_options *options)
{
    kittyts_options patient = *options;
    if (patient.framebuffer.probe_timeout_ms < 3000)
        patient.framebuffer.probe_timeout_ms = 3000;
    if (kittyts_start(session, input_fd, output_fd, &patient) == 0) return 0;
    if (errno != ENOTSUP) return -1;
    return kittyts_start(session, input_fd, output_fd, &patient);
}

static kittyts_session terminal_session;
static uint32_t last_movement_key;

static uint32_t normalize_movement_key(uint32_t key)
{
    if (key == (uint32_t)'w' || key == (uint32_t)'W') return KITTYKB_KEY_UP;
    if (key == (uint32_t)'s' || key == (uint32_t)'S') return KITTYKB_KEY_DOWN;
    if (key == (uint32_t)'a' || key == (uint32_t)'A') return KITTYKB_KEY_LEFT;
    if (key == (uint32_t)'d' || key == (uint32_t)'D') return KITTYKB_KEY_RIGHT;
    if (key == KITTYKB_KEY_UP || key == KITTYKB_KEY_DOWN ||
        key == KITTYKB_KEY_LEFT || key == KITTYKB_KEY_RIGHT)
        return key;
    return KITTYKB_KEY_NONE;
}

static bool movement_key_down(uint32_t key)
{
    switch (key) {
    case KITTYKB_KEY_UP:
        return kittyts_key_down(&terminal_session, KITTYKB_KEY_UP) ||
               kittyts_key_down(&terminal_session, (uint32_t)'w');
    case KITTYKB_KEY_DOWN:
        return kittyts_key_down(&terminal_session, KITTYKB_KEY_DOWN) ||
               kittyts_key_down(&terminal_session, (uint32_t)'s');
    case KITTYKB_KEY_LEFT:
        return kittyts_key_down(&terminal_session, KITTYKB_KEY_LEFT) ||
               kittyts_key_down(&terminal_session, (uint32_t)'a');
    case KITTYKB_KEY_RIGHT:
        return kittyts_key_down(&terminal_session, KITTYKB_KEY_RIGHT) ||
               kittyts_key_down(&terminal_session, (uint32_t)'d');
    default:
        return kittyts_key_down(&terminal_session, key);
    }
}

static void apply_movement_key(land_input *input, uint32_t key)
{
    if (!input) return;
    if (key == KITTYKB_KEY_UP) input->move_y = -1;
    else if (key == KITTYKB_KEY_DOWN) input->move_y = 1;
    else if (key == KITTYKB_KEY_LEFT) input->move_x = -1;
    else if (key == KITTYKB_KEY_RIGHT) input->move_x = 1;
}

/* Where the pointer was last seen, in logical pixels. */
typedef struct pointer_memory {
    bool valid;
    float x;
    float y;
} pointer_memory;

/*
 * In the conservatory the plant owns the letter shortcuts except Q.
 * Escape opens pause and Backspace returns to the crew. Each closes
 * an open plant panel first.
 * Everywhere else keys, the mouse and gamepads all become one land_input.
 */
static bool poll_input(land_input *input, bool *quit_requested,
                       land_conservatory *conservatory,
                       const ki_td_view *view, pointer_memory *pointer,
                       kittyin_gamepads *gamepads, land_pad *pad)
{
    static const uint32_t directions[] = {
        KITTYKB_KEY_UP, KITTYKB_KEY_DOWN,
        KITTYKB_KEY_LEFT, KITTYKB_KEY_RIGHT
    };
    kittyin_event event;
    kittyin_gamepad_event pad_event;
    size_t index;

    if (!input || !quit_requested) {
        errno = EINVAL;
        return false;
    }
    (void)memset(input, 0, sizeof *input);
    input->pointer_valid = pointer->valid;
    input->pointer_x = pointer->x;
    input->pointer_y = pointer->y;
    if (kittyts_read_input(&terminal_session) < 0 && errno != EAGAIN &&
        errno != EWOULDBLOCK && errno != EINTR)
        return false;

    while (kittyts_next_event(&terminal_session, &event)) {
        if (event.kind == KITTYIN_EVENT_MOUSE) {
            if (!conservatory)
                (void)land_input_mouse(input, &event.data.mouse, view,
                                       kittyts_origin_x(&terminal_session),
                                       kittyts_origin_y(&terminal_session));
            continue;
        }
        if (event.kind != KITTYIN_EVENT_KEY) continue;
        if (conservatory) {
            const kittykb_event *key = &event.data.key;
            if (land_quit_key(key))
                *quit_requested = true;
            else if (key->action == KITTYKB_ACTION_PRESS &&
                     key->key == KITTYKB_KEY_ESCAPE)
                input->pause_pressed = true;
            else if (key->action == KITTYKB_ACTION_PRESS &&
                     key->key == KITTYKB_KEY_BACKSPACE)
                input->cancel_pressed = true;
            else
                land_conservatory_key(conservatory, key);
            continue;
        }
        {
            uint32_t movement_key = normalize_movement_key(event.data.key.key);
            if (movement_key != KITTYKB_KEY_NONE &&
                event.data.key.action != KITTYKB_ACTION_RELEASE)
                last_movement_key = movement_key;
        }
        if (land_input_key(input, &event.data.key)) *quit_requested = true;
    }
    if (input->pointer_valid) {
        pointer->valid = true;
        pointer->x = input->pointer_x;
        pointer->y = input->pointer_y;
    }

    if (gamepads) {
        kittyin_gamepads_poll(gamepads,
                              kilix_game_monotonic_ns() / INT64_C(1000000));
        while (kittyin_gamepads_next(gamepads, &pad_event)) {
            if (conservatory) {
                /* B backs out. Start uses the same menu as Escape. */
                if (pad_event.kind == KITTYIN_GAMEPAD_BUTTON &&
                    pad_event.value != 0 && !pad_event.initial) {
                    if (pad_event.control == 1u) input->cancel_pressed = true;
                    if (pad_event.control == 7u) input->pause_pressed = true;
                }
                if (pad_event.kind != KITTYIN_GAMEPAD_BUTTON) {
                    land_input ignored;
                    (void)memset(&ignored, 0, sizeof ignored);
                    land_pad_event(pad, &pad_event, &ignored);
                }
                continue;
            }
            land_pad_event(pad, &pad_event, input);
        }
    }

    if (conservatory) {
        last_movement_key = KITTYKB_KEY_NONE;
        return true;
    }
    if (last_movement_key != KITTYKB_KEY_NONE &&
        movement_key_down(last_movement_key)) {
        apply_movement_key(input, last_movement_key);
        return true;
    }
    for (index = 0u; index < sizeof directions / sizeof directions[0];
         ++index) {
        if (movement_key_down(directions[index])) {
            last_movement_key = directions[index];
            apply_movement_key(input, directions[index]);
            break;
        }
    }
    return true;
}

static const char *asset_root(void)
{
    const char *override = getenv("KILIX_LAND_ASSETS");
    return override && override[0] != '\0' ? override : ".";
}

static int audio_test(void)
{
    size_t loaded = 0u;
    size_t plant = 0u;
    if (!land_audio_assets_selftest(asset_root(), &loaded, &plant) ||
        loaded != LAND_AUDIO_SOURCE_CUE_COUNT ||
        plant != LAND_AUDIO_PLANT_CUE_COUNT) {
        (void)fprintf(stderr,
                      "FAIL native audio loaded=%zu/%d plant=%zu/%d\n",
                      loaded, LAND_AUDIO_SOURCE_CUE_COUNT,
                      plant, LAND_AUDIO_PLANT_CUE_COUNT);
        return EXIT_FAILURE;
    }
    {
        size_t land = 0u;
        size_t music = 0u;
        if (!land_audio_land_selftest(asset_root(), &land, &music) ||
            land != LAND_AUDIO_LAND_CUE_COUNT ||
            music != LAND_AUDIO_MUSIC_COUNT) {
            (void)fprintf(stderr, "FAIL land audio cues=%zu/%d music=%zu/%d\n",
                          land, LAND_AUDIO_LAND_CUE_COUNT, music,
                          LAND_AUDIO_MUSIC_COUNT);
            return EXIT_FAILURE;
        }
        {
            /* Loudness as played, so a regenerated cue or a gain edit
             * cannot drift out of balance unnoticed: menu move -21 dBFS,
             * the other cues -16..-11 beside the source games' -15..-6,
             * and the loops within 1 dB of -24.5 RMS. */
            static const float low[LAND_AUDIO_LAND_CUE_COUNT] = {
                -23.0f, -16.0f, -17.0f, -14.0f, -14.0f, -16.0f, -14.0f,
                -16.0f
            };
            static const float high[LAND_AUDIO_LAND_CUE_COUNT] = {
                -19.0f, -12.0f, -13.0f, -10.5f, -11.0f, -12.0f, -11.0f,
                -12.0f
            };
            float cue_db[LAND_AUDIO_LAND_CUE_COUNT];
            float music_db[LAND_AUDIO_MUSIC_COUNT];
            int index;
            if (!land_audio_levels(asset_root(), cue_db, music_db)) {
                (void)fprintf(stderr, "FAIL land audio levels unreadable\n");
                return EXIT_FAILURE;
            }
            for (index = 0; index < LAND_AUDIO_LAND_CUE_COUNT; ++index)
                if (cue_db[index] < low[index] || cue_db[index] > high[index]) {
                    (void)fprintf(stderr,
                                  "FAIL land cue %d level %.1f dBFS outside "
                                  "%.1f..%.1f\n", index,
                                  (double)cue_db[index], (double)low[index],
                                  (double)high[index]);
                    return EXIT_FAILURE;
                }
            for (index = 0; index < LAND_AUDIO_MUSIC_COUNT; ++index)
                if (music_db[index] < -25.5f || music_db[index] > -23.5f) {
                    (void)fprintf(stderr,
                                  "FAIL music loop %d level %.1f dBFS RMS "
                                  "outside -25.5..-23.5\n", index + 1,
                                  (double)music_db[index]);
                    return EXIT_FAILURE;
                }
        }
        (void)printf(
            "PASS native-audio casts=%d source-cues=%zu plant-cues=%zu "
            "land-cues=%zu music-loops=%zu levels=balanced mixer=offline\n",
            LAND_CAST_COUNT, loaded, plant, land, music);
    }
    return EXIT_SUCCESS;
}

static int selftest(void)
{
    static const char *const expected_heroes[LAND_CAST_COUNT] = {
        "KILIX", "ROOK", "ARDEN", "PIP"
    };
    static const char *const expected_third_allies[LAND_CAST_COUNT] = {
        "HARE COURIER", LAND_PARITY_CHUM_ALLY_3,
        LAND_PARITY_FANTASY_ALLY_3, "BERYL"
    };
    static const int expected_enemy_counts[LAND_CAST_COUNT] = {
        18, LAND_PARITY_CHUM_ENEMY_COUNT,
        LAND_PARITY_FANTASY_ENEMY_COUNT,
        LAND_PARITY_PLEB_ENEMY_COUNT
    };
    static const int expected_player_hp[LAND_CAST_COUNT] = {
        6, LAND_PARITY_CHUM_PLAYER_HP,
        LAND_PARITY_FANTASY_PLAYER_HP, LAND_PARITY_PLEB_PLAYER_HP
    };
    static const int expected_player_defense[LAND_CAST_COUNT] = {
        0, LAND_PARITY_CHUM_PLAYER_MITIGATION,
        LAND_PARITY_FANTASY_PLAYER_DEFENSE,
        LAND_PARITY_PLEB_PLAYER_DEFENSE
    };
    land_state game;
    char error[128];
    int guard = 0;
    int cast;
    int actor;
    land_game_init(&game);
    if (!land_game_validate(&game, error, sizeof error) ||
        game.mode != LAND_MODE_CAST_SELECT || game.cast_confirmed) {
        (void)fprintf(stderr, "FAIL initial state: %s\n", error);
        return EXIT_FAILURE;
    }
    land_game_move_cast_cursor(&game, -1);
    if (game.cast_cursor != LAND_CAST_PLEB_BOUND) {
        (void)fprintf(stderr, "FAIL cast selector did not wrap backward\n");
        return EXIT_FAILURE;
    }
    land_game_move_cast_cursor(&game, 1);
    if (!land_game_confirm_cast(&game) || game.mode != LAND_MODE_ROOM ||
        !game.cast_confirmed ||
        strcmp(land_actor_name(&game, LAND_ACTOR_HERO), "KILIX") != 0) {
        (void)fprintf(stderr, "FAIL initial cast did not confirm\n");
        return EXIT_FAILURE;
    }
    game.player_x = 118.0f;
    game.player_y = 220.0f;
    if (land_nearest_actor(&game) != LAND_ACTOR_ALLY_1 ||
        !land_game_interact(&game) || game.mode != LAND_MODE_DIALOGUE) {
        (void)fprintf(stderr, "FAIL dialogue did not start\n");
        return EXIT_FAILURE;
    }
    while (game.mode == LAND_MODE_DIALOGUE && guard++ < 32) {
        (void)land_game_interact(&game);
        (void)land_game_interact(&game);
    }
    if (game.mode != LAND_MODE_ROOM ||
        (game.talked_mask & (UINT32_C(1) << LAND_ACTOR_ALLY_1)) == 0u) {
        (void)fprintf(stderr, "FAIL dialogue did not complete\n");
        return EXIT_FAILURE;
    }
    for (cast = LAND_CAST_CHUMRUNNER; cast < LAND_CAST_COUNT; ++cast) {
        land_game_open_cast_select(&game);
        land_game_move_cast_cursor(&game, 1);
        if (game.cast_cursor != (land_cast)cast ||
            land_visible_cast(&game) != (land_cast)cast ||
            strcmp(land_actor_name(&game, LAND_ACTOR_HERO),
                   expected_heroes[cast]) != 0 ||
            strcmp(land_actor_name(&game, LAND_ACTOR_ALLY_3),
                   expected_third_allies[cast]) != 0 ||
            !land_game_confirm_cast(&game) || game.talked_mask != 0u) {
            (void)fprintf(stderr, "FAIL cast switch index=%d\n", cast);
            return EXIT_FAILURE;
        }
        game.player_x = 118.0f;
        game.player_y = 220.0f;
        if (!land_game_interact(&game) ||
            land_dialogue_text(&game)[0] == '\0') {
            (void)fprintf(stderr, "FAIL cast dialogue index=%d\n", cast);
            return EXIT_FAILURE;
        }
        land_game_cancel(&game);
    }
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast) {
        land_state scripts;
        land_game_init(&scripts);
        scripts.cast_cursor = (land_cast)cast;
        (void)land_game_confirm_cast(&scripts);
        for (actor = LAND_ACTOR_ALLY_1;
             actor <= LAND_ACTOR_ALLY_3; ++actor) {
            float actor_x;
            float actor_y;
            const char *repeat_text;
            uint32_t bit = UINT32_C(1) << (unsigned int)actor;
            land_actor_position(actor, &actor_x, &actor_y);
            scripts.player_x = actor_x;
            scripts.player_y = actor_y + 36.0f;
            if (!land_game_interact(&scripts) ||
                land_dialogue_count(&scripts) != 5 ||
                land_dialogue_speaker(&scripts) != actor ||
                land_dialogue_text(&scripts)[0] == '\0') {
                (void)fprintf(stderr,
                              "FAIL first dialogue cast=%d actor=%d\n",
                              cast, actor);
                return EXIT_FAILURE;
            }
            land_game_cancel(&scripts);
            scripts.talked_mask |= bit;
            if (!land_game_interact(&scripts) ||
                land_dialogue_count(&scripts) != 2 ||
                land_dialogue_speaker(&scripts) != actor ||
                land_dialogue_text(&scripts)[0] == '\0') {
                (void)fprintf(stderr,
                              "FAIL repeat dialogue cast=%d actor=%d\n",
                              cast, actor);
                return EXIT_FAILURE;
            }
            repeat_text = land_dialogue_text(&scripts);
            land_game_cancel(&scripts);
            /* The after-trial exchange: offered once the crew's trial is
             * cleared, to an ally already heard. */
            scripts.trial_cleared_mask |= UINT32_C(1) << (unsigned int)cast;
            if (!land_game_interact(&scripts) ||
                land_dialogue_count(&scripts) < 2 ||
                land_dialogue_speaker(&scripts) != actor ||
                land_dialogue_text(&scripts)[0] == '\0' ||
                strcmp(land_dialogue_text(&scripts), repeat_text) == 0) {
                (void)fprintf(stderr,
                              "FAIL trial dialogue cast=%d actor=%d\n",
                              cast, actor);
                return EXIT_FAILURE;
            }
            land_game_cancel(&scripts);
            scripts.trial_cleared_mask = 0u;
            scripts.trial_talked_mask = 0u;
            scripts.talked_mask &= ~bit;
        }
    }
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast) {
        land_state training;
        int hp_before;
        int damage;
        int defense;
        int grade;
        int expected_damage;
        int impact_guard = 0;
        float target_x;
        float target_y;
        land_game_init(&training);
        training.cast_cursor = (land_cast)cast;
        (void)land_game_confirm_cast(&training);
        training.player_x = 459.0f;
        land_game_update(&training, 1, 0, LAND_TICK_SECONDS);
        if (training.location != LAND_LOCATION_TRAINING ||
            training.enemy_kind < 0 ||
            training.enemy_kind >=
                land_enemy_catalog_count((land_cast)cast) ||
            land_enemy_catalog_count((land_cast)cast) !=
                expected_enemy_counts[cast] ||
            training.player_max_hp != expected_player_hp[cast] ||
            training.player_defense != expected_player_defense[cast] ||
            strcmp(land_enemy_name(&training), "NO TARGET") == 0) {
            (void)fprintf(stderr,
                          "FAIL training entry/roster cast=%d\n", cast);
            return EXIT_FAILURE;
        }
        {
            int practice_hp = training.enemy_hp;
            int practice_guard = 0;
            if (!land_game_attack(&training) ||
                training.attack == LAND_ATTACK_NONE ||
                (cast == LAND_CAST_CHUMRUNNER &&
                 training.attack != LAND_ATTACK_ROOK_PISTOL_BUTT) ||
                training.attack_will_hit) {
                (void)fprintf(stderr,
                              "FAIL free melee swing cast=%d\n", cast);
                return EXIT_FAILURE;
            }
            while (!training.attack_landed &&
                   practice_guard++ < 256)
                land_game_update(
                    &training, 0, 0, LAND_TICK_SECONDS);
            if (!training.attack_landed ||
                training.enemy_hp != practice_hp) {
                (void)fprintf(stderr,
                              "FAIL out-of-range swing damaged cast=%d\n",
                              cast);
                return EXIT_FAILURE;
            }
            while (training.attack_ticks > 0)
                land_game_update(
                    &training, 0, 0, LAND_TICK_SECONDS);
            if (cast == LAND_CAST_CHUMRUNNER) {
                int melee_hp = training.enemy_hp;
                int melee_expected =
                    LAND_PARITY_CHUM_MELEE_BASE_DAMAGE +
                    LAND_PARITY_CHUM_CLOSE_COMBAT_SCORE +
                    training.enemy_defense / 2 -
                    training.enemy_defense;
                practice_guard = 0;
                if (melee_expected < 1) melee_expected = 1;
                training.player_x = training.enemy_x - 40.0f;
                training.player_y = training.enemy_y;
                if (!land_game_attack(&training) ||
                    training.attack != LAND_ATTACK_ROOK_PISTOL_BUTT ||
                    !training.attack_will_hit) {
                    (void)fprintf(
                        stderr,
                        "FAIL adjacent Rook pistol-butt start\n");
                    return EXIT_FAILURE;
                }
                while (!training.attack_landed &&
                       practice_guard++ < 256)
                    land_game_update(
                        &training, 0, 0, LAND_TICK_SECONDS);
                if (!training.attack_landed ||
                    melee_hp - training.enemy_hp !=
                        (melee_expected < melee_hp ?
                         melee_expected : melee_hp)) {
                    (void)fprintf(
                        stderr,
                        "FAIL adjacent Rook pistol-butt damage=%d/%d\n",
                        melee_hp - training.enemy_hp,
                        melee_expected);
                    return EXIT_FAILURE;
                }
                while (training.attack_ticks > 0)
                    land_game_update(
                        &training, 0, 0, LAND_TICK_SECONDS);
                training.enemy_hp = training.enemy_max_hp;
                training.enemy_respawn_ticks = 0;
            }
        }
        training.player_x = 320.0f;
        if (cast == LAND_CAST_LEGEND ||
            cast == LAND_CAST_CHUMRUNNER) {
            float planted_x = training.player_x;
            float cursor_x;
            float cursor_y;
            land_game_set_aiming(&training, true);
            cursor_x = training.aim_x;
            cursor_y = training.aim_y;
            land_game_update(&training, 1, -1, LAND_TICK_SECONDS);
            if (!training.aiming || training.player_x != planted_x ||
                training.player_moving ||
                training.aim_x <= cursor_x ||
                training.aim_y >= cursor_y) {
                (void)fprintf(stderr,
                              "FAIL 2D planted aim cast=%d\n", cast);
                return EXIT_FAILURE;
            }
            training.aim_x = land_enemy_target_x(&training);
            training.aim_y = land_enemy_target_y(&training);
            if (!land_game_target_locked(&training)) {
                (void)fprintf(stderr,
                              "FAIL target lock cast=%d\n", cast);
                return EXIT_FAILURE;
            }
        }
        hp_before = training.enemy_hp;
        defense = training.enemy_defense;
        grade = land_pip_timing_grade(&training);
        target_x = land_enemy_target_x(&training);
        target_y = land_enemy_target_y(&training);
        training.rng = UINT32_C(1);
        if (!land_game_attack(&training) ||
            training.attack == LAND_ATTACK_NONE) {
            (void)fprintf(stderr,
                          "FAIL source attack did not start cast=%d\n", cast);
            return EXIT_FAILURE;
        }
        while (!training.attack_landed && impact_guard++ < 256)
            land_game_update(&training, 0, 0, LAND_TICK_SECONDS);
        damage = hp_before - training.enemy_hp;
        expected_damage = 1;
        if (cast == LAND_CAST_CHUMRUNNER)
            expected_damage =
                LAND_PARITY_CHUM_PREDATOR_RAW_MIN + 1 - defense;
        else if (cast == LAND_CAST_FANTASY) {
            expected_damage =
                LAND_PARITY_FANTASY_STANDARD_POWER +
                LAND_PARITY_FANTASY_PLAYER_LEVEL * 2 +
                LAND_PARITY_FANTASY_PLAYER_ATTACK - defense;
            if (expected_damage < 1) expected_damage = 1;
            expected_damage = expected_damage * 95 / 100;
            if (expected_damage < 1) expected_damage = 1;
        } else if (cast == LAND_CAST_PLEB_BOUND) {
            expected_damage =
                LAND_PARITY_PLEB_BASH_BASE + grade * 4 -
                defense + 2;
            if (expected_damage < 1) expected_damage = 1;
            if (grade == 2)
                expected_damage = expected_damage * 3 / 2;
        }
        if (!training.attack_landed ||
            ((cast == LAND_CAST_LEGEND ||
             cast == LAND_CAST_CHUMRUNNER) &&
             (training.attack_target_x != target_x ||
              training.attack_target_y != target_y)) ||
            (cast == LAND_CAST_LEGEND &&
             (training.attack_damage != 1 ||
              training.kilix_rifle_charge !=
                  LAND_KILIX_MAX_RIFLE_CHARGE - 1)) ||
            (cast == LAND_CAST_CHUMRUNNER &&
             (training.attack_hit_chance != 95 ||
              training.attack_hit_roll != 70 ||
              training.rook_magazine !=
                  LAND_PARITY_CHUM_PREDATOR_MAGAZINE - 1)) ||
            (cast == LAND_CAST_FANTASY &&
             (training.attack_variance != -5 ||
              training.attack_critical)) ||
            (cast == LAND_CAST_PLEB_BOUND &&
             (training.attack_hit_roll != 69 ||
              training.attack_variance != 2)) ||
            training.attack_damage != expected_damage ||
            damage != (training.attack_damage < hp_before ?
                       training.attack_damage : hp_before)) {
            (void)fprintf(stderr,
                          "FAIL source attack parity cast=%d damage=%d\n",
                          cast, training.attack_damage);
            return EXIT_FAILURE;
        }
        while (training.attack_ticks > 0)
            land_game_update(&training, 0, 0, LAND_TICK_SECONDS);
        if (cast == LAND_CAST_LEGEND ||
            cast == LAND_CAST_CHUMRUNNER) {
            if (!training.aiming) {
                (void)fprintf(stderr,
                              "FAIL aim mode did not persist cast=%d\n",
                              cast);
                return EXIT_FAILURE;
            }
            land_game_cancel(&training);
            if (training.aiming ||
                training.location != LAND_LOCATION_TRAINING) {
                (void)fprintf(stderr,
                              "FAIL aim cancel left the range cast=%d\n",
                              cast);
                return EXIT_FAILURE;
            }
            if (cast == LAND_CAST_CHUMRUNNER) {
                if (!land_game_reload(&training) ||
                    training.rook_magazine !=
                        LAND_PARITY_CHUM_PREDATOR_MAGAZINE ||
                    training.rook_reserve_ammo !=
                        LAND_PARITY_CHUM_RESERVE_AMMO - 1 ||
                    training.rook_reload_ticks != 30 ||
                    training.aiming) {
                    (void)fprintf(stderr,
                                  "FAIL source reload parity\n");
                    return EXIT_FAILURE;
                }
                training.rook_reload_ticks = 0;
                training.attack_cooldown_ticks = 0;
            }
        }
        {
            int player_hp_before;
            int enemy_guard = 0;
            training.player_hp = training.player_max_hp;
            training.player_hit_ticks = 0;
            training.player_recovery_ticks = 0;
            training.enemy_hp = training.enemy_max_hp;
            training.enemy_respawn_ticks = 0;
            training.enemy_attack_cooldown_ticks = 0;
            training.enemy_action = LAND_ENEMY_ACTION_IDLE;
            training.enemy_attack_ticks = 0;
            training.enemy_attack_total_ticks = 0;
            training.enemy_attack_impact_ticks = 0;
            training.enemy_attack_damage = 0;
            training.enemy_attack_landed = false;
            training.enemy_attack_hit = false;
            training.player_x = 320.0f;
            training.player_y = training.enemy_y;
            player_hp_before = training.player_hp;
            while (training.player_hp == player_hp_before &&
                   enemy_guard++ < 1000)
                land_game_update(
                    &training, 0, 0, LAND_TICK_SECONDS);
            if (training.player_hp >= player_hp_before ||
                !training.enemy_attack_landed ||
                !training.enemy_attack_hit ||
                player_hp_before - training.player_hp !=
                    training.enemy_attack_damage) {
                (void)fprintf(
                    stderr,
                    "FAIL active enemy attack cast=%d hp=%d/%d damage=%d\n",
                    cast, training.player_hp, player_hp_before,
                    training.enemy_attack_damage);
                return EXIT_FAILURE;
            }
        }
        {
            float knocked_x;
            int recovery_guard = 0;
            int attack_guard = 0;
            training.player_hp = 1;
            training.player_hit_ticks = 0;
            training.player_recovery_ticks = 0;
            training.enemy_hp = training.enemy_max_hp;
            training.enemy_respawn_ticks = 0;
            training.enemy_attack_cooldown_ticks = 0;
            training.enemy_action = LAND_ENEMY_ACTION_IDLE;
            training.enemy_attack_ticks = 0;
            training.enemy_attack_total_ticks = 0;
            training.enemy_attack_impact_ticks = 0;
            training.enemy_attack_damage = 0;
            training.enemy_attack_landed = false;
            training.enemy_attack_hit = false;
            training.player_x = 320.0f;
            training.player_y = training.enemy_y;
            while (training.player_hp > 0 && attack_guard++ < 1000)
                land_game_update(
                    &training, 0, 0, LAND_TICK_SECONDS);
            knocked_x = training.player_x;
            if (training.player_hp != 0 ||
                training.player_recovery_ticks <= 0 ||
                land_game_attack(&training)) {
                (void)fprintf(stderr,
                              "FAIL player knockout state cast=%d\n", cast);
                return EXIT_FAILURE;
            }
            land_game_update(&training, 1, 0, LAND_TICK_SECONDS);
            if (training.player_x != knocked_x ||
                training.player_moving ||
                training.player_recovery_ticks <= 0) {
                (void)fprintf(stderr,
                              "FAIL knockout did not hold cast=%d\n", cast);
                return EXIT_FAILURE;
            }
            /* Leaving a knockout must cancel its delayed training reset. */
            for (int transition = 0; transition < 3; ++transition) {
                land_state escaped = training;
                land_state returned;
                float room_x;
                float room_y;
                if (transition == 0) {
                    land_game_cancel(&escaped);
                } else {
                    land_game_open_cast_select(&escaped);
                    if (transition == 2)
                        land_game_move_cast_cursor(&escaped, 1);
                    if (!land_game_confirm_cast(&escaped)) {
                        (void)fprintf(stderr,
                            "FAIL knockout cast confirmation cast=%d\n", cast);
                        return EXIT_FAILURE;
                    }
                }
                returned = escaped;
                room_x = escaped.player_x;
                room_y = escaped.player_y;
                for (int tick = 0; tick <= LAND_PLAYER_RECOVERY_TICKS; ++tick)
                    land_game_update(&escaped, 0, 0, LAND_TICK_SECONDS);
                if (escaped.location != LAND_LOCATION_SOCIAL ||
                    escaped.player_x != room_x || escaped.player_y != room_y ||
                    escaped.player_hp != escaped.player_max_hp ||
                    escaped.player_hit_ticks != 0 ||
                    escaped.player_recovery_ticks != 0 ||
                    !land_game_validate(&escaped, error, sizeof error)) {
                    (void)fprintf(stderr,
                        "FAIL knockout room return cast=%d transition=%d\n",
                        cast, transition);
                    return EXIT_FAILURE;
                }
                /* Also re-enter immediately, before the old timer expires. */
                escaped = returned;
                escaped.player_x = 459.0f;
                land_game_update(&escaped, 1, 0, LAND_TICK_SECONDS);
                if (escaped.location != LAND_LOCATION_TRAINING ||
                    escaped.player_recovery_ticks != 0 ||
                    !land_game_attack(&escaped)) {
                    (void)fprintf(stderr,
                        "FAIL knockout range re-entry cast=%d transition=%d\n",
                        cast, transition);
                    return EXIT_FAILURE;
                }
            }
            while (training.player_recovery_ticks > 0 &&
                   recovery_guard++ <= LAND_PLAYER_RECOVERY_TICKS)
                land_game_update(
                    &training, 0, 0, LAND_TICK_SECONDS);
            if (training.player_recovery_ticks != 0 ||
                training.player_hp != training.player_max_hp) {
                (void)fprintf(stderr,
                              "FAIL knockout recovery cast=%d\n", cast);
                return EXIT_FAILURE;
            }
        }
        training.player_x = 21.0f;
        land_game_update(&training, -1, 0, LAND_TICK_SECONDS);
        if (training.location != LAND_LOCATION_SOCIAL ||
            training.enemy_kind != -1) {
            (void)fprintf(stderr,
                          "FAIL training exit cast=%d\n", cast);
            return EXIT_FAILURE;
        }
    }
    game.player_x = 100.0f;
    game.player_y = 220.0f;
    land_game_update(&game, 1, 0, LAND_TICK_SECONDS);
    if (!game.player_moving || game.facing != LAND_FACING_RIGHT ||
        game.simulation_tick != 1u || game.player_x <= 102.0f) {
        (void)fprintf(stderr, "FAIL fixed-step movement did not begin\n");
        return EXIT_FAILURE;
    }
    for (guard = 0; guard < 4; ++guard)
        land_game_update(&game, 1, 0, LAND_TICK_SECONDS);
    if (!game.player_moving || game.simulation_tick != 5u) {
        (void)fprintf(stderr, "FAIL walk state did not remain active\n");
        return EXIT_FAILURE;
    }
    land_game_update(&game, 0, 0, LAND_TICK_SECONDS);
    if (game.player_moving || game.simulation_tick != 6u) {
        (void)fprintf(stderr, "FAIL walk state did not return to idle\n");
        return EXIT_FAILURE;
    }
    for (guard = 0; guard < 200; ++guard)
        land_game_update(&game, 1, 0, LAND_TICK_SECONDS);
    for (guard = 0; guard < 200; ++guard)
        land_game_update(&game, 0, -1, LAND_TICK_SECONDS);
    if (!land_game_validate(&game, error, sizeof error)) {
        (void)fprintf(stderr, "FAIL bounded movement: %s\n", error);
        return EXIT_FAILURE;
    }
    /* The conservatory door: walking up through the top-left of the social
     * room enters it, and the leave action returns to the same door. */
    for (int door_cast = 0; door_cast < LAND_CAST_COUNT; ++door_cast) {
        land_state visit;
        land_state inside;
        land_game_init(&visit);
        visit.cast_cursor = (land_cast)door_cast;
        if (!land_game_confirm_cast(&visit)) {
            (void)fprintf(stderr, "FAIL conservatory cast=%d confirm\n",
                          door_cast);
            return EXIT_FAILURE;
        }
        visit.player_x = LAND_CONSERVATORY_DOOR_RIGHT + 30.0f;
        for (guard = 0; guard < 200; ++guard)
            land_game_update(&visit, 0, -1, LAND_TICK_SECONDS);
        if (visit.location != LAND_LOCATION_SOCIAL) {
            (void)fprintf(stderr,
                          "FAIL conservatory cast=%d entered beside the door\n",
                          door_cast);
            return EXIT_FAILURE;
        }
        visit.player_x = LAND_CONSERVATORY_DOOR_LEFT + 30.0f;
        for (guard = 0; guard < 200 &&
                        visit.location == LAND_LOCATION_SOCIAL; ++guard)
            land_game_update(&visit, 0, -1, LAND_TICK_SECONDS);
        if (visit.location != LAND_LOCATION_CONSERVATORY ||
            visit.nearest_actor != -1 ||
            !land_game_validate(&visit, error, sizeof error)) {
            (void)fprintf(stderr,
                          "FAIL conservatory cast=%d door did not open: %s\n",
                          door_cast, error);
            return EXIT_FAILURE;
        }
        inside = visit;
        for (guard = 0; guard < 120; ++guard)
            land_game_update(&visit, guard % 2 ? 1 : -1, 1,
                             LAND_TICK_SECONDS);
        land_game_open_cast_select(&visit);
        if (land_game_interact(&visit) || land_game_attack(&visit) ||
            land_game_reload(&visit) ||
            visit.location != LAND_LOCATION_CONSERVATORY ||
            visit.mode != LAND_MODE_ROOM ||
            visit.player_x != inside.player_x ||
            visit.player_y != inside.player_y ||
            visit.simulation_tick != inside.simulation_tick + 120u ||
            !land_game_validate(&visit, error, sizeof error)) {
            (void)fprintf(stderr,
                          "FAIL conservatory cast=%d room acted inside\n",
                          door_cast);
            return EXIT_FAILURE;
        }
        land_game_cancel(&visit);
        if (visit.location != LAND_LOCATION_SOCIAL ||
            visit.facing != LAND_FACING_DOWN ||
            visit.player_x < LAND_CONSERVATORY_DOOR_LEFT ||
            visit.player_x > LAND_CONSERVATORY_DOOR_RIGHT ||
            !land_game_validate(&visit, error, sizeof error)) {
            (void)fprintf(stderr,
                          "FAIL conservatory cast=%d did not leave: %s\n",
                          door_cast, error);
            return EXIT_FAILURE;
        }
        for (guard = 0; guard < 30; ++guard)
            land_game_update(&visit, 0, 1, LAND_TICK_SECONDS);
        if (visit.location != LAND_LOCATION_SOCIAL) {
            (void)fprintf(stderr,
                          "FAIL conservatory cast=%d re-entered walking away\n",
                          door_cast);
            return EXIT_FAILURE;
        }
        for (guard = 0; guard < 200 &&
                        visit.location == LAND_LOCATION_SOCIAL; ++guard)
            land_game_update(&visit, 0, -1, LAND_TICK_SECONDS);
        if (visit.location != LAND_LOCATION_CONSERVATORY) {
            (void)fprintf(stderr,
                          "FAIL conservatory cast=%d did not re-enter\n",
                          door_cast);
            return EXIT_FAILURE;
        }
    }
    (void)printf(
        "PASS selftest casts=%d actors-per-cast=%d dialogue-scripts=36 "
        "training-rosters=4 source-attacks=4 active-enemies=4 "
        "bounds=three-room\n",
        LAND_CAST_COUNT, LAND_ACTOR_COUNT);
    return EXIT_SUCCESS;
}

/*
 * Fantasy ships authored art for both sides, so its "mirrored" motion cells
 * are copies rather than reflections and have to be compared as such.
 */
static bool cells_match(const ki_td_rgba8 *a, const ki_td_rgba8 *b)
{
    int y;
    if (!ki_td_rgba8_is_valid(a) || !ki_td_rgba8_is_valid(b) ||
        a->width != b->width || a->height != b->height)
        return false;
    for (y = 0; y < a->height; ++y)
        if (memcmp(a->pixels + (size_t)y * a->stride,
                   b->pixels + (size_t)y * b->stride,
                   (size_t)a->width * 4u) != 0)
            return false;
    return true;
}

static bool mirror_matches(const ki_td_rgba8 *source,
                           const ki_td_rgba8 *mirror)
{
    int y;
    if (!ki_td_rgba8_is_valid(source) || !ki_td_rgba8_is_valid(mirror) ||
        source->width != mirror->width || source->height != mirror->height)
        return false;
    for (y = 0; y < source->height; ++y) {
        int x;
        for (x = 0; x < source->width; ++x) {
            const uint8_t *left =
                source->pixels + (size_t)y * source->stride +
                (size_t)(source->width - 1 - x) * 4u;
            const uint8_t *right =
                mirror->pixels + (size_t)y * mirror->stride +
                (size_t)x * 4u;
            if (memcmp(left, right, 4u) != 0) return false;
        }
    }
    return true;
}


static int graphics_test(void)
{
    static const land_graphic room_graphics[LAND_CAST_COUNT] = {
        LAND_GRAPHIC_LEGEND_ROOM,
        LAND_GRAPHIC_CHUM_ROOM,
        LAND_GRAPHIC_FANTASY_ROOM,
        LAND_GRAPHIC_PLEB_ROOM
    };
    static const land_graphic character_graphics[LAND_CAST_COUNT - 1] = {
        LAND_GRAPHIC_CHUM_CHARACTERS,
        LAND_GRAPHIC_FANTASY_CHARACTERS,
        LAND_GRAPHIC_PLEB_CHARACTERS
    };
    static const land_graphic portrait_graphics[LAND_CAST_COUNT - 1] = {
        LAND_GRAPHIC_CHUM_PORTRAITS,
        LAND_GRAPHIC_FANTASY_PORTRAITS,
        LAND_GRAPHIC_PLEB_PORTRAITS
    };
    static const land_graphic training_graphics[LAND_CAST_COUNT] = {
        LAND_GRAPHIC_LEGEND_TRAINING,
        LAND_GRAPHIC_CHUM_TRAINING,
        LAND_GRAPHIC_FANTASY_TRAINING,
        LAND_GRAPHIC_PLEB_TRAINING
    };
    static const land_graphic enemy_graphics[LAND_CAST_COUNT] = {
        LAND_GRAPHIC_LEGEND_ENEMIES,
        LAND_GRAPHIC_CHUM_ENEMIES,
        LAND_GRAPHIC_FANTASY_ENEMIES,
        LAND_GRAPHIC_PLEB_ENEMIES
    };
    land_graphics graphics;
    ki_td_rgba8 image;
    ki_td_rgba8 source;
    ki_td_rgba8 authored;
    ki_td_rgba8 mirror;
    bool result = land_graphics_init(&graphics, asset_root());
    size_t loaded = land_graphics_loaded_count(&graphics);
    int cast_index;
    if (!result || loaded != (size_t)LAND_GRAPHICS_COUNT ||
        !land_graphics_cell(&graphics, LAND_GRAPHIC_LEGEND_PLAYER,
                            15, 7, &image) ||
        image.width != 64 || image.height != 64 ||
        !land_graphics_cell(&graphics, LAND_GRAPHIC_LEGEND_NPCS,
                            3, 3, &image) ||
        image.width != 64 || image.height != 64 ||
        !land_graphics_cell(&graphics, LAND_GRAPHIC_LEGEND_PORTRAITS,
                            3, 2, &image) ||
        image.width != 96 || image.height != 96) {
        (void)fprintf(stderr, "FAIL graphics loaded=%zu/%d\n",
                      loaded, LAND_GRAPHICS_COUNT);
        land_graphics_shutdown(&graphics);
        return EXIT_FAILURE;
    }
    for (cast_index = 0; cast_index < LAND_CAST_COUNT; ++cast_index) {
        if (!land_graphics_image(&graphics, room_graphics[cast_index],
                                 &image) ||
            image.width != 960 || image.height != 540) {
            (void)fprintf(stderr,
                          "FAIL room graphics cast=%d size=%dx%d\n",
                          cast_index, image.width, image.height);
            land_graphics_shutdown(&graphics);
            return EXIT_FAILURE;
        }
        if (!land_graphics_image(&graphics,
                                 training_graphics[cast_index], &image) ||
            image.width <= 0 || image.height <= 0 ||
            !land_graphics_cell(&graphics, enemy_graphics[cast_index],
                                0, 0, &image) ||
            (cast_index == LAND_CAST_LEGEND &&
             (image.width != 64 || image.height != 64)) ||
            (cast_index == LAND_CAST_CHUMRUNNER &&
             (image.width != 222 || image.height != 222)) ||
            (cast_index == LAND_CAST_FANTASY &&
             (image.width != 96 || image.height != 112)) ||
            (cast_index == LAND_CAST_PLEB_BOUND &&
             (image.width != 222 || image.height != 222))) {
            (void)fprintf(stderr,
                          "FAIL training graphics cast=%d size=%dx%d\n",
                          cast_index, image.width, image.height);
            land_graphics_shutdown(&graphics);
            return EXIT_FAILURE;
        }
    }
    for (cast_index = 0; cast_index < LAND_CAST_COUNT - 1; ++cast_index) {
        land_cast cast = (land_cast)(cast_index + 1);
        bool fantasy = cast == LAND_CAST_FANTASY;
        /* Fantasy is pixel art synced from kilix-fantasy: 16x24 characters
         * and 40x40 portraits, against the 222/444 the other sheets use. */
        int character_cell = fantasy ? 16 : 222;
        int character_rows = fantasy ? 24 : 222;
        int portrait_cell = fantasy ? 40 : 444;
        if (!land_graphics_cell(&graphics, character_graphics[cast_index],
                                7, 3, &image) ||
            image.width != character_cell ||
            image.height != character_rows ||
            !land_graphics_cell(&graphics, portrait_graphics[cast_index],
                                3, 1, &image) ||
            image.width != portrait_cell ||
            image.height != portrait_cell ||
            !land_graphics_cell(
                &graphics, character_graphics[cast_index],
                land_character_column(cast, LAND_SLOT_SIDE_A), 0,
                &source) ||
            !land_graphics_hero_motion_cell(
                &graphics, cast, LAND_HERO_MOTION_MIRRORED_SIDE, &mirror) ||
            (fantasy ?
                (!land_graphics_cell(&graphics,
                                     character_graphics[cast_index],
                                     7, 0, &authored) ||
                 !cells_match(&authored, &mirror)) :
                !mirror_matches(&source, &mirror))) {
            (void)fprintf(stderr,
                          "FAIL cast graphics index=%d mirror=runtime\n",
                          cast_index + 1);
            land_graphics_shutdown(&graphics);
            return EXIT_FAILURE;
        }
    }
    if (!land_graphics_image(&graphics, LAND_GRAPHIC_TITLE, &image) ||
        image.width != 960 || image.height != 540 ||
        !land_graphics_image(&graphics, LAND_GRAPHIC_EMBLEM, &image) ||
        image.width != 192 ||
        !land_graphics_cell(&graphics, LAND_GRAPHIC_MEDALS, 3, 0, &image) ||
        image.width != 64 || image.height != 64 ||
        !land_graphics_cell(&graphics, LAND_GRAPHIC_STAMPS, 11, 0, &image) ||
        image.width != 64 || image.height != 64) {
        (void)fprintf(stderr, "FAIL land art: title, emblem, medals, stamps\n");
        land_graphics_shutdown(&graphics);
        return EXIT_FAILURE;
    }
    land_graphics_shutdown(&graphics);
    (void)printf(
        "PASS graphics resources=%zu backgrounds=8 cast-atlases=13 "
        "land-art=4 runtime-motion=validated\n", loaded);
    return EXIT_SUCCESS;
}

typedef enum render_test_scene {
    RENDER_TEST_MENU = 0,
    RENDER_TEST_ROOM = 1,
    RENDER_TEST_DIALOGUE = 2
} render_test_scene;

static int render_test(const char *path, render_test_scene scene)
{
    land_graphics graphics;
    ki_td_soft_renderer renderer = {0};
    land_state game;
    int tick;
    bool success;
    if (!path || !land_graphics_init(&graphics, asset_root()))
        return EXIT_FAILURE;
    if (!ki_td_soft_renderer_init(&renderer, 960, 540)) {
        land_graphics_shutdown(&graphics);
        return EXIT_FAILURE;
    }
    land_game_init(&game);
    if (scene != RENDER_TEST_MENU)
        (void)land_game_confirm_cast(&game);
    if (scene == RENDER_TEST_DIALOGUE) {
        game.player_x = 240.0f;
        game.player_y = 224.0f;
        (void)land_game_interact(&game);
        for (tick = 0; tick < 92; ++tick)
            land_game_update(&game, 0, 0, LAND_TICK_SECONDS);
    } else {
        for (tick = 0; tick < 24; ++tick)
            land_game_update(&game, 0, 0, LAND_TICK_SECONDS);
    }
    success = land_render(&renderer, &game, &graphics) &&
              sr_write_ppm(ki_td_soft_canvas(&renderer), path);
    ki_td_soft_renderer_destroy(&renderer);
    land_graphics_shutdown(&graphics);
    if (!success) return EXIT_FAILURE;
    (void)printf("PASS render scene=%s size=960x540 file=%s\n",
                 scene == RENDER_TEST_MENU ? "cast-menu" :
                 (scene == RENDER_TEST_DIALOGUE ? "dialogue" : "room"),
                 path);
    return EXIT_SUCCESS;
}

static int cast_render_test(const char *directory)
{
    static const char *const cast_ids[LAND_CAST_COUNT] = {
        "legend", "chumrunner", "fantasy", "pleb-bound"
    };
    land_graphics graphics;
    ki_td_soft_renderer renderer = {0};
    bool success = true;
    int cast;
    if (!directory || !land_graphics_init(&graphics, asset_root()))
        return EXIT_FAILURE;
    if (!ki_td_soft_renderer_init(&renderer, 960, 540)) {
        land_graphics_shutdown(&graphics);
        return EXIT_FAILURE;
    }
    for (cast = 0; cast < LAND_CAST_COUNT && success; ++cast) {
        land_state game;
        char room_path[1024];
        char dialogue_path[1024];
        int room_written;
        int dialogue_written;
        int tick;
        land_game_init(&game);
        game.cast_cursor = (land_cast)cast;
        (void)land_game_confirm_cast(&game);
        game.toast_ticks = 0;
        for (tick = 0; tick < 24; ++tick)
            land_game_update(&game, 0, 0, LAND_TICK_SECONDS);
        room_written = snprintf(room_path, sizeof room_path,
                                "%s/%s-room.ppm", directory,
                                cast_ids[cast]);
        if (room_written < 0 || (size_t)room_written >= sizeof room_path ||
            !land_render(&renderer, &game, &graphics) ||
            !sr_write_ppm(ki_td_soft_canvas(&renderer), room_path)) {
            success = false;
            break;
        }
        game.player_x = 118.0f;
        game.player_y = 220.0f;
        (void)land_game_interact(&game);
        for (tick = 0; tick < 240; ++tick)
            land_game_update(&game, 0, 0, LAND_TICK_SECONDS);
        dialogue_written = snprintf(dialogue_path, sizeof dialogue_path,
                                    "%s/%s-dialogue.ppm", directory,
                                    cast_ids[cast]);
        if (dialogue_written < 0 ||
            (size_t)dialogue_written >= sizeof dialogue_path ||
            !land_render(&renderer, &game, &graphics) ||
            !sr_write_ppm(ki_td_soft_canvas(&renderer), dialogue_path))
            success = false;
    }
    ki_td_soft_renderer_destroy(&renderer);
    land_graphics_shutdown(&graphics);
    if (!success) return EXIT_FAILURE;
    (void)printf(
        "PASS render scene=cast-room-and-dialogue casts=4 files=8 "
        "size=960x540 directory=%s\n", directory);
    return EXIT_SUCCESS;
}

static int training_render_test(const char *directory)
{
    static const char *const cast_ids[LAND_CAST_COUNT] = {
        "legend", "chumrunner", "fantasy", "pleb-bound"
    };
    land_graphics graphics;
    ki_td_soft_renderer renderer = {0};
    bool success = true;
    int cast;
    if (!directory || !land_graphics_init(&graphics, asset_root()))
        return EXIT_FAILURE;
    if (!ki_td_soft_renderer_init(&renderer, 960, 540)) {
        land_graphics_shutdown(&graphics);
        return EXIT_FAILURE;
    }
    for (cast = 0; cast < LAND_CAST_COUNT && success; ++cast) {
        land_state game;
        char path[1024];
        int written;
        int tick;
        land_game_init(&game);
        game.cast_cursor = (land_cast)cast;
        (void)land_game_confirm_cast(&game);
        game.player_x = 459.0f;
        land_game_update(&game, 1, 0, LAND_TICK_SECONDS);
        game.player_x = 314.0f;
        game.player_y = 226.0f;
        game.toast_ticks = 0;
        if (cast == LAND_CAST_LEGEND ||
            cast == LAND_CAST_CHUMRUNNER) {
            land_game_set_aiming(&game, true);
            game.aim_x = land_enemy_target_x(&game);
            game.aim_y = land_enemy_target_y(&game);
            written = snprintf(path, sizeof path, "%s/%s-aim.ppm",
                               directory, cast_ids[cast]);
            if (written < 0 || (size_t)written >= sizeof path ||
                !land_render(&renderer, &game, &graphics) ||
                !sr_write_ppm(ki_td_soft_canvas(&renderer), path)) {
                success = false;
                break;
            }
        }
        (void)land_game_attack(&game);
        if (cast == LAND_CAST_LEGEND ||
            cast == LAND_CAST_CHUMRUNNER) {
            land_game_update(&game, 0, 0, LAND_TICK_SECONDS);
            written = snprintf(path, sizeof path, "%s/%s-recoil.ppm",
                               directory, cast_ids[cast]);
            if (written < 0 || (size_t)written >= sizeof path ||
                !land_render(&renderer, &game, &graphics) ||
                !sr_write_ppm(ki_td_soft_canvas(&renderer), path)) {
                success = false;
                break;
            }
            tick = 1;
        } else {
            tick = 0;
        }
        for (; tick < 5; ++tick)
            land_game_update(&game, 0, 0, LAND_TICK_SECONDS);
        written = snprintf(path, sizeof path, "%s/%s-training.ppm",
                           directory, cast_ids[cast]);
        if (written < 0 || (size_t)written >= sizeof path ||
            !land_render(&renderer, &game, &graphics) ||
            !sr_write_ppm(ki_td_soft_canvas(&renderer), path))
            success = false;

        if (success) {
            land_game_init(&game);
            game.cast_cursor = (land_cast)cast;
            (void)land_game_confirm_cast(&game);
            game.player_x = 459.0f;
            land_game_update(&game, 1, 0, LAND_TICK_SECONDS);
            game.player_x = 230.0f;
            game.player_y = 226.0f;
            game.toast_ticks = 0;
            (void)land_game_attack(&game);
            for (tick = 0; tick < 5; ++tick)
                land_game_update(&game, 0, 0, LAND_TICK_SECONDS);
            written = snprintf(path, sizeof path,
                               "%s/%s-free-swing.ppm",
                               directory, cast_ids[cast]);
            if (written < 0 || (size_t)written >= sizeof path ||
                !land_render(&renderer, &game, &graphics) ||
                !sr_write_ppm(ki_td_soft_canvas(&renderer), path))
                success = false;
        }

        if (success) {
            int player_hp_before;
            int guard = 0;
            land_game_init(&game);
            game.cast_cursor = (land_cast)cast;
            (void)land_game_confirm_cast(&game);
            game.player_x = 459.0f;
            land_game_update(&game, 1, 0, LAND_TICK_SECONDS);
            game.player_x = 320.0f;
            game.player_y = game.enemy_y;
            game.toast_ticks = 0;
            game.enemy_attack_cooldown_ticks = 0;
            land_game_update(&game, 0, 0, LAND_TICK_SECONDS);
            written = snprintf(path, sizeof path,
                               "%s/%s-enemy-warning.ppm",
                               directory, cast_ids[cast]);
            if (written < 0 || (size_t)written >= sizeof path ||
                !land_render(&renderer, &game, &graphics) ||
                !sr_write_ppm(ki_td_soft_canvas(&renderer), path)) {
                success = false;
                break;
            }
            player_hp_before = game.player_hp;
            while (game.player_hp == player_hp_before && guard++ < 1000)
                land_game_update(&game, 0, 0, LAND_TICK_SECONDS);
            written = snprintf(path, sizeof path,
                               "%s/%s-enemy-hit.ppm",
                               directory, cast_ids[cast]);
            if (game.player_hp >= player_hp_before ||
                written < 0 || (size_t)written >= sizeof path ||
                !land_render(&renderer, &game, &graphics) ||
                !sr_write_ppm(ki_td_soft_canvas(&renderer), path)) {
                success = false;
                break;
            }
            game.player_hp = 0;
            game.player_hit_ticks = 10;
            game.player_recovery_ticks = LAND_PLAYER_RECOVERY_TICKS;
            game.enemy_action = LAND_ENEMY_ACTION_IDLE;
            game.enemy_attack_ticks = 0;
            game.enemy_attack_total_ticks = 0;
            game.enemy_attack_impact_ticks = 0;
            written = snprintf(path, sizeof path,
                               "%s/%s-player-knockout.ppm",
                               directory, cast_ids[cast]);
            if (written < 0 || (size_t)written >= sizeof path ||
                !land_render(&renderer, &game, &graphics) ||
                !sr_write_ppm(ki_td_soft_canvas(&renderer), path)) {
                success = false;
                break;
            }
            game.player_hit_ticks = 0;
            game.player_recovery_ticks =
                LAND_PLAYER_RECOVERY_TICKS - 30;
            written = snprintf(path, sizeof path,
                               "%s/%s-player-downed.ppm",
                               directory, cast_ids[cast]);
            if (written < 0 || (size_t)written >= sizeof path ||
                !land_render(&renderer, &game, &graphics) ||
                !sr_write_ppm(ki_td_soft_canvas(&renderer), path)) {
                success = false;
                break;
            }
        }
    }
    ki_td_soft_renderer_destroy(&renderer);
    land_graphics_shutdown(&graphics);
    if (!success) return EXIT_FAILURE;
    (void)printf(
        "PASS render scene=training casts=4 files=28 "
        "source-enemies=yes source-attacks=yes aim-guides=2 "
        "recoil-frames=2 free-swings=4 enemy-warnings=4 enemy-hits=4 "
        "player-knockouts=4 player-downed=4 "
        "size=960x540 directory=%s\n",
        directory);
    return EXIT_SUCCESS;
}

static int walk_render_test(const char *directory)
{
    static const char *const cast_ids[LAND_CAST_COUNT] = {
        "legend", "chumrunner", "fantasy", "pleb-bound"
    };
    static const char *const direction_ids[] = {
        "down", "left", "right", "up"
    };
    static const int movement[][2] = {
        {0, 1}, {-1, 0}, {1, 0}, {0, -1}
    };
    land_graphics graphics;
    ki_td_soft_renderer renderer = {0};
    land_state game;
    int cast;
    bool success = true;
    if (!directory || !land_graphics_init(&graphics, asset_root()))
        return EXIT_FAILURE;
    if (!ki_td_soft_renderer_init(&renderer, 960, 540)) {
        land_graphics_shutdown(&graphics);
        return EXIT_FAILURE;
    }
    for (cast = 0; cast < LAND_CAST_COUNT && success; ++cast) {
        int direction;
        for (direction = LAND_FACING_DOWN;
             direction <= LAND_FACING_UP && success; ++direction) {
            int frame;
            land_game_init(&game);
            game.cast_cursor = (land_cast)cast;
            (void)land_game_confirm_cast(&game);
            game.player_x = direction == LAND_FACING_LEFT ? 300.0f :
                            (direction == LAND_FACING_RIGHT ? 100.0f :
                             180.0f);
            game.player_y = direction == LAND_FACING_DOWN ? 180.0f :
                            (direction == LAND_FACING_UP ? 252.0f :
                             235.0f);
            game.toast_ticks = 0;
            for (frame = 0; frame < 8; ++frame) {
                char path[1024];
                uint64_t target_tick =
                    (uint64_t)(unsigned int)frame * 5u + 1u;
                int written = snprintf(
                    path, sizeof path, "%s/%s-%s-%02d.ppm",
                    directory, cast_ids[cast], direction_ids[direction],
                    frame);
                while (game.simulation_tick < target_tick)
                    land_game_update(&game, movement[direction][0],
                                     movement[direction][1],
                                     LAND_TICK_SECONDS);
                if (written < 0 || (size_t)written >= sizeof path ||
                    !game.player_moving ||
                    game.facing != (land_facing)direction ||
                    !land_render(&renderer, &game, &graphics) ||
                    !sr_write_ppm(ki_td_soft_canvas(&renderer), path)) {
                    success = false;
                    break;
                }
            }
        }
    }
    ki_td_soft_renderer_destroy(&renderer);
    land_graphics_shutdown(&graphics);
    if (!success) return EXIT_FAILURE;
    (void)printf(
        "PASS render scene=walk casts=4 directions=4 frames=128 "
        "source=simulation "
        "size=960x540 "
        "directory=%s\n", directory);
    return EXIT_SUCCESS;
}

/* A fixed instant for deterministic plant tests: 2027-06-15 12:00 UTC. */
#define CONSERVATORY_TEST_WALL INT64_C(1813060800)

static pg_now conservatory_test_now(int64_t offset)
{
    pg_now now;
    (void)memset(&now, 0, sizeof now);
    now.wall_s = CONSERVATORY_TEST_WALL + offset;
    now.boot_s = INT64_C(1000) + offset;
    return now;
}

static kittykb_event conservatory_test_key(uint32_t key)
{
    kittykb_event event;
    (void)memset(&event, 0, sizeof event);
    event.key = key;
    event.action = KITTYKB_ACTION_PRESS;
    return event;
}

static void conservatory_test_press(land_conservatory *conservatory,
                                    uint32_t key, int64_t offset)
{
    kittykb_event event = conservatory_test_key(key);
    land_conservatory_key(conservatory, &event);
    land_conservatory_step(conservatory, conservatory_test_now(offset),
                           LAND_TICK_SECONDS);
}

/* The record with its generation pinned: the store numbers each write it
 * makes without touching the caller's state, so that counter is the one
 * field a reload is meant to change. */
static bool conservatory_test_encode(const land_conservatory *conservatory,
                                     uint8_t *bytes, size_t capacity,
                                     size_t *written)
{
    return pg_save_encode_with_sequence(&conservatory->plant, 0u, bytes,
                                        capacity, written);
}

#define CONSERVATORY_FAIL(message) do {                                    \
    (void)fprintf(stderr, "FAIL conservatory %s\n", message);             \
    land_conservatory_shutdown(&conservatory);                            \
    return EXIT_FAILURE;                                                  \
} while (0)

/*
 * The plant session as the interactive loop drives it, against a fixed clock
 * and a private data root: first entry, Escape routing, a care verb and its
 * sound, wall-clock aging, and the save surviving a fresh session.
 */
static int conservatory_test(const char *directory)
{
    static land_conservatory conservatory;
    static uint8_t saved[4096];
    static uint8_t reloaded[4096];
    pg_audio_event events[PG_AUDIO_QUEUE_MAX];
    char data_root[PATH_MAX];
    char fresh_root[PATH_MAX + 32];
    char data_link[PATH_MAX + 16];
    char plant_dir[PATH_MAX + 64];
    char error[160];
    size_t saved_size = 0u;
    size_t reloaded_size = 0u;
    size_t count;
    size_t index;
    bool misted = false;
    struct stat info;

    land_conservatory_init(&conservatory);
    if (!land_conservatory_abi_ok()) CONSERVATORY_FAIL("pg_state ABI");
    if (!directory || !realpath(directory, data_root))
        CONSERVATORY_FAIL("data root is not a directory");

    land_conservatory_enter(&conservatory, asset_root(), data_root,
                            conservatory_test_now(0));
    if (!conservatory.started || !conservatory.graphics_ready ||
        !conservatory.store_ready)
        CONSERVATORY_FAIL("first entry did not load graphics and save");
    if (!pg_validate(&conservatory.plant, error, sizeof error))
        CONSERVATORY_FAIL("first entry state is invalid");
    if (conservatory.plant.ui.screen != (uint8_t)PG_SCREEN_PLANT ||
        !land_conservatory_escape(&conservatory))
        CONSERVATORY_FAIL("Escape on the plant did not reach the host menu");

    {
        kittykb_event key = {0};
        key.key = 'c';
        key.action = KITTYKB_ACTION_PRESS;
        key.modifiers = KITTYKB_MOD_CTRL;
        land_conservatory_key(&conservatory, &key);
        if (conservatory.input.check_soil || land_quit_key(&key))
            CONSERVATORY_FAIL("Ctrl+C changed the conservatory");
    }
    /* Escape closes the plant's own panels before it opens pause. */
    conservatory_test_press(&conservatory, (uint32_t)'h', 0);
    if (!conservatory.plant.ui.help_open ||
        land_conservatory_escape(&conservatory))
        CONSERVATORY_FAIL("Escape left with help open");
    land_conservatory_step(&conservatory, conservatory_test_now(0),
                           LAND_TICK_SECONDS);
    if (conservatory.plant.ui.help_open)
        CONSERVATORY_FAIL("Escape did not close help");
    conservatory_test_press(&conservatory, (uint32_t)'k', 0);
    if (conservatory.plant.ui.screen != (uint8_t)PG_SCREEN_CALENDAR ||
        land_conservatory_escape(&conservatory))
        CONSERVATORY_FAIL("Escape left from the calendar");
    land_conservatory_step(&conservatory, conservatory_test_now(0),
                           LAND_TICK_SECONDS);
    if (conservatory.plant.ui.screen != (uint8_t)PG_SCREEN_PLANT)
        CONSERVATORY_FAIL("Escape did not close the calendar");

    /* Mist is never refused, so it always reaches the mixer queue. Land's
     * walking keys are the plant's verbs in here: W waters, not walks. */
    (void)land_conservatory_take_audio(&conservatory, events,
                                       PG_AUDIO_QUEUE_MAX);
    conservatory_test_press(&conservatory, (uint32_t)'m', 1);
    count = land_conservatory_take_audio(&conservatory, events,
                                         PG_AUDIO_QUEUE_MAX);
    for (index = 0u; index < count; ++index)
        if (events[index].kind == (uint8_t)PG_AUDIO_MIST) misted = true;
    if (!misted) CONSERVATORY_FAIL("mist queued no sound");
    if (land_conservatory_take_audio(&conservatory, events,
                                     PG_AUDIO_QUEUE_MAX) != 0u)
        CONSERVATORY_FAIL("audio queue was not take-and-clear");

    /* An hour inside ages the plant from the wall clock, not from frames. */
    land_conservatory_step(&conservatory, conservatory_test_now(3600),
                           LAND_TICK_SECONDS);
    if (conservatory.plant.anchor.last_wall_s != CONSERVATORY_TEST_WALL + 3600)
        CONSERVATORY_FAIL("wall clock did not reach the plant");

    land_conservatory_leave(&conservatory);
    if (!conservatory_test_encode(&conservatory, saved, sizeof saved,
                                  &saved_size))
        CONSERVATORY_FAIL("state did not encode");
    land_conservatory_shutdown(&conservatory);
    if (snprintf(plant_dir, sizeof plant_dir, "%s/pleb-plant-grower",
                 data_root) >= (int)sizeof plant_dir ||
        stat(plant_dir, &info) != 0 || !S_ISDIR(info.st_mode))
        CONSERVATORY_FAIL("save is not under Land's data root");

    /* A fresh session at the same instant loads exactly what was left. */
    land_conservatory_init(&conservatory);
    land_conservatory_enter(&conservatory, asset_root(), data_root,
                            conservatory_test_now(3600));
    if (!conservatory_test_encode(&conservatory, reloaded, sizeof reloaded,
                                  &reloaded_size) ||
        reloaded_size != saved_size ||
        memcmp(saved, reloaded, saved_size) != 0)
        CONSERVATORY_FAIL("reloaded plant differs from the saved one");

    /* Three days away: the next visit opens on what happened meanwhile. */
    land_conservatory_leave(&conservatory);
    land_conservatory_enter(&conservatory, asset_root(), data_root,
                            conservatory_test_now(3600 + 3 * 86400));
    if (conservatory.plant.anchor.last_wall_s !=
            CONSERVATORY_TEST_WALL + 3600 + 3 * 86400 ||
        !pg_validate(&conservatory.plant, error, sizeof error))
        CONSERVATORY_FAIL("time away was not reconciled");
    if (conservatory.plant.ui.screen == (uint8_t)PG_SCREEN_AWAY) {
        if (land_conservatory_escape(&conservatory))
            CONSERVATORY_FAIL("Escape skipped the away report");
        land_conservatory_step(&conservatory,
                               conservatory_test_now(3600 + 3 * 86400),
                               LAND_TICK_SECONDS);
    }
    if (conservatory.plant.ui.screen != (uint8_t)PG_SCREEN_PLANT ||
        !land_conservatory_escape(&conservatory))
        CONSERVATORY_FAIL("did not return to the plant after time away");
    land_conservatory_shutdown(&conservatory);

    /* A first run with a linked data home. Create Land's own data root
     * while ignoring the standalone game's explicit save directory. */
    if (snprintf(plant_dir, sizeof plant_dir, "%s/standalone", data_root) >=
            (int)sizeof plant_dir ||
        setenv("PLEB_PLANT_CONFIG_HOME", plant_dir, 1) != 0 ||
        snprintf(data_link, sizeof data_link, "%s/share", data_root) >=
            (int)sizeof data_link ||
        symlink(".", data_link) != 0 ||
        setenv("XDG_DATA_HOME", data_link, 1) != 0 ||
        !land_conservatory_data_root(fresh_root, sizeof fresh_root))
        CONSERVATORY_FAIL("could not stage a first run");
    land_conservatory_init(&conservatory);
    land_conservatory_enter(&conservatory, asset_root(), fresh_root,
                            conservatory_test_now(0));
    land_conservatory_leave(&conservatory);
    if (!conservatory.store_ready || stat(plant_dir, &info) == 0)
        CONSERVATORY_FAIL("first run followed the standalone save");
    if (snprintf(plant_dir, sizeof plant_dir, "%s/kilix-land/pleb-plant-grower",
                 data_root) >= (int)sizeof plant_dir ||
        stat(plant_dir, &info) != 0 || !S_ISDIR(info.st_mode))
        CONSERVATORY_FAIL("first run did not create Land's data root");
    land_conservatory_shutdown(&conservatory);

    /* No data root: the plant still plays, and saves nowhere. */
    land_conservatory_init(&conservatory);
    land_conservatory_enter(&conservatory, asset_root(), NULL,
                            conservatory_test_now(0));
    if (!conservatory.started || conservatory.store_ready)
        CONSERVATORY_FAIL("played without a data root incorrectly");
    land_conservatory_shutdown(&conservatory);

    (void)printf("PASS conservatory abi=%zu save=%zuB escape=routed "
                 "audio=take-and-clear aging=wall-clock away=reconciled "
                 "first-run=created linked-home=ok\n",
                 pg_state_size(), saved_size);
    return EXIT_SUCCESS;
}

#undef CONSERVATORY_FAIL

static bool conservatory_render_write(ki_td_soft_renderer *renderer,
                                      const land_conservatory *conservatory,
                                      const char *directory,
                                      const char *name)
{
    char path[1024];
    int written = snprintf(path, sizeof path, "%s/%s.ppm", directory, name);
    return written > 0 && (size_t)written < sizeof path &&
           land_conservatory_render(renderer, conservatory) &&
           sr_write_ppm(ki_td_soft_canvas(renderer), path);
}

/* The door from the social room, and the plant screens Land hands the
 * canvas to: home, help and calendar, at Land's own minimum and maximum
 * framebuffer sizes. */
static int conservatory_render_test(const char *directory)
{
    static land_conservatory conservatory;
    land_graphics graphics;
    ki_td_soft_renderer renderer = {0};
    land_state game;
    char path[1024];
    int files = 0;
    int guard;
    bool entered;
    bool success = true;

    if (!directory || !land_graphics_init(&graphics, asset_root()))
        return EXIT_FAILURE;
    if (!ki_td_soft_renderer_init(&renderer, 960, 540)) {
        land_graphics_shutdown(&graphics);
        return EXIT_FAILURE;
    }
    land_game_init(&game);
    (void)land_game_confirm_cast(&game);
    /* Through the door and straight back out: the frame a player sees on
     * returning, under the doorway with the toast up. */
    game.player_x = LAND_CONSERVATORY_DOOR_LEFT + 30.0f;
    for (guard = 0; guard < 120 &&
                    game.location == LAND_LOCATION_SOCIAL; ++guard)
        land_game_update(&game, 0, -1, LAND_TICK_SECONDS);
    entered = game.location == LAND_LOCATION_CONSERVATORY;
    land_game_cancel(&game);
    if (snprintf(path, sizeof path, "%s/door.ppm", directory) >=
            (int)sizeof path ||
        !entered || game.location != LAND_LOCATION_SOCIAL ||
        !land_render(&renderer, &game, &graphics) ||
        !sr_write_ppm(ki_td_soft_canvas(&renderer), path))
        success = false;
    else
        files++;

    land_conservatory_init(&conservatory);
    land_conservatory_enter(&conservatory, asset_root(), NULL,
                            conservatory_test_now(0));
    if (success && conservatory_render_write(&renderer, &conservatory,
                                             directory, "plant"))
        files++;
    else
        success = false;
    {
        static land_app paused;
        land_app_init(&paused, NULL);
        land_app_begin_play(&paused, false);
        paused.world.location = LAND_LOCATION_CONSERVATORY;
        paused.fade_ticks = 0;
        land_app_open_pause(&paused);
        if (success &&
            snprintf(path, sizeof path, "%s/pause.ppm", directory) <
                (int)sizeof path &&
            land_app_render(&renderer, &paused, &graphics, &conservatory) &&
            sr_write_ppm(ki_td_soft_canvas(&renderer), path))
            files++;
        else
            success = false;
    }
    conservatory_test_press(&conservatory, (uint32_t)'h', 0);
    if (success && conservatory_render_write(&renderer, &conservatory,
                                             directory, "help"))
        files++;
    else
        success = false;
    (void)land_conservatory_escape(&conservatory);
    land_conservatory_step(&conservatory, conservatory_test_now(0),
                           LAND_TICK_SECONDS);
    conservatory_test_press(&conservatory, (uint32_t)'k', 0);
    if (success && conservatory_render_write(&renderer, &conservatory,
                                             directory, "calendar"))
        files++;
    else
        success = false;
    (void)land_conservatory_escape(&conservatory);
    land_conservatory_step(&conservatory, conservatory_test_now(0),
                           LAND_TICK_SECONDS);
    if (success &&
        ki_td_soft_renderer_resize(&renderer, 800, 450) &&
        conservatory_render_write(&renderer, &conservatory, directory,
                                  "plant-800x450"))
        files++;
    else
        success = false;
    if (success &&
        ki_td_soft_renderer_resize(&renderer, 1280, 720) &&
        conservatory_render_write(&renderer, &conservatory, directory,
                                  "plant-1280x720"))
        files++;
    else
        success = false;
    land_conservatory_shutdown(&conservatory);
    ki_td_soft_renderer_destroy(&renderer);
    land_graphics_shutdown(&graphics);
    if (!success) {
        (void)fprintf(stderr, "FAIL conservatory render after %d files\n",
                      files);
        return EXIT_FAILURE;
    }
    (void)printf("PASS render scene=conservatory files=%d door=yes "
                 "screens=plant,pause,help,calendar sizes=800x450,960x540,"
                 "1280x720 directory=%s\n", files, directory);
    return EXIT_SUCCESS;
}

static void play_app_sounds(land_audio *audio, land_app *app)
{
    land_sound sounds[LAND_SOUND_QUEUE];
    size_t count = land_app_take_sounds(app, sounds, LAND_SOUND_QUEUE);
    size_t index;
    for (index = 0u; index < count; ++index) {
        if (sounds[index].cast_cue)
            land_audio_play(audio, sounds[index].cast, sounds[index].event);
        else
            land_audio_play_land(audio, (int)sounds[index].cue,
                                 sounds[index].gain, sounds[index].pitch);
    }
}

static void apply_volumes(land_audio *audio, const land_settings *settings,
                          land_settings *applied)
{
    if (applied->master_volume == settings->master_volume &&
        applied->music_volume == settings->music_volume &&
        applied->effects_volume == settings->effects_volume)
        return;
    land_audio_set_volumes(
        audio, (float)settings->master_volume / LAND_VOLUME_MAX,
        (float)settings->music_volume / LAND_VOLUME_MAX,
        (float)settings->effects_volume / LAND_VOLUME_MAX);
    *applied = *settings;
}

static int run_interactive(void)
{
    kittyts_options terminal_options;
    kilix_game_signal_scope signals = {0};
    kilix_game_clock clock;
    kilix_game_clock_options clock_options;
    ki_td_soft_renderer renderer = {0};
    land_graphics graphics;
    land_audio audio = {0};
    static land_app app;
    static land_conservatory conservatory;
    static kittyin_gamepads gamepads;
    land_pad pad;
    land_input current_input;
    land_input pending_input;
    land_settings applied_volumes;
    pointer_memory pointer = {false, 0.0f, 0.0f};
    char data_root[1024];
    bool have_data_root;
    bool quit_requested = false;
    bool failed = false;
    bool first_frame = true;
    uint64_t last_presented_tick = UINT64_MAX;
    int width;
    int height;

    if (!land_conservatory_abi_ok()) {
        (void)fprintf(stderr,
            "kilix-land: pleb-plant-grower was built against a different "
            "pg_state layout; rebuild both from one SDK checkout\n");
        return EXIT_FAILURE;
    }
    land_conservatory_init(&conservatory);
    have_data_root = land_conservatory_data_root(data_root, sizeof data_root);
    land_app_init(&app, have_data_root ? data_root : NULL);
    (void)memset(&pad, 0, sizeof pad);
    (void)memset(&pending_input, 0, sizeof pending_input);
    (void)memset(&applied_volumes, 0xff, sizeof applied_volumes);
    if (!land_graphics_init(&graphics, asset_root())) {
        (void)fprintf(stderr,
            "kilix-land: could not load graphics under %s "
            "(set KILIX_LAND_ASSETS)\n", asset_root());
        return EXIT_FAILURE;
    }
    if (!land_audio_init(&audio, asset_root(), true))
        (void)fprintf(
            stderr,
            "kilix-land: native sound assets could not be loaded; "
            "continuing silently\n");
    kittyin_gamepads_init(&gamepads);
    kittyts_session_init(&terminal_session);
    kittyts_options_init(&terminal_options);
    /* A 800 by 450 window loses partial cells and the prompt row. */
    terminal_options.framebuffer.min_width = 760;
    terminal_options.framebuffer.min_height = 410;
    terminal_options.framebuffer.max_width = 1280;
    terminal_options.framebuffer.max_height = 720;
    terminal_options.mouse_tracking = KITTYIN_MOUSE_TRACKING_MOTION;
    terminal_options.pixel_mouse = true;
    if (start_terminal(&terminal_session, STDIN_FILENO, STDOUT_FILENO,
                       &terminal_options) != 0) {
        (void)fprintf(stderr, "kilix-land: terminal start failed: %s\n",
                      strerror(errno));
        kittyin_gamepads_close(&gamepads);
        land_audio_shutdown(&audio);
        land_graphics_shutdown(&graphics);
        return EXIT_FAILURE;
    }
    if (!kilix_game_signals_install(&signals)) {
        kittyts_stop(&terminal_session);
        kittyin_gamepads_close(&gamepads);
        land_audio_shutdown(&audio);
        land_graphics_shutdown(&graphics);
        (void)fprintf(stderr, "kilix-land: signal scope failed\n");
        return EXIT_FAILURE;
    }
    last_movement_key = KITTYKB_KEY_NONE;
    width = kittyts_width(&terminal_session);
    height = kittyts_height(&terminal_session);
    if (!ki_td_soft_renderer_init(&renderer, width, height)) {
        failed = true;
        goto done;
    }
    kilix_game_clock_options_init(&clock_options);
    clock_options.step_ns = KILIX_GAME_NANOSECONDS_PER_SECOND /
                            LAND_SIMULATION_HZ;
    if (!kilix_game_clock_init(&clock, &clock_options)) {
        failed = true;
        goto done;
    }

    while (!quit_requested && !app.quit_requested &&
           !kilix_game_signals_requested(&signals)) {
        kilix_game_frame frame;
        uint32_t step;
        int resized_width;
        int resized_height;
        int64_t now;
        ki_td_view view;
        bool in_conservatory = land_app_in_conservatory(&app);
        uint64_t cadence;

        if (!land_render_view(&renderer, &view)) {
            failed = true;
            break;
        }
        if (!poll_input(&current_input, &quit_requested,
                        in_conservatory ? &conservatory : NULL, &view,
                        &pointer, &gamepads, &pad)) {
            failed = true;
            break;
        }
        if (quit_requested) break;
        /* Both shortcuts close an open plant panel before acting on Land. */
        if (in_conservatory &&
            (current_input.pause_pressed || current_input.cancel_pressed) &&
            !land_conservatory_escape(&conservatory)) {
            current_input.pause_pressed = false;
            current_input.cancel_pressed = false;
        }
        land_input_merge(&pending_input, &current_input);

        now = kilix_game_monotonic_ns();
        frame = kilix_game_clock_advance(&clock, now);
        for (step = 0u; step < frame.steps; ++step) {
            land_location location_before = app.world.location;
            land_pad_tick(&pad, &pending_input);
            land_app_step(&app, &pending_input);
            if (location_before != LAND_LOCATION_CONSERVATORY &&
                app.world.location == LAND_LOCATION_CONSERVATORY)
                land_conservatory_enter(&conservatory, asset_root(),
                                        have_data_root ? data_root : NULL,
                                        land_conservatory_now());
            else if (location_before == LAND_LOCATION_CONSERVATORY &&
                     app.world.location != LAND_LOCATION_CONSERVATORY)
                land_conservatory_leave(&conservatory);
            if (land_app_in_conservatory(&app)) {
                pg_audio_event events[PG_AUDIO_QUEUE_MAX];
                size_t count;
                size_t index;
                land_conservatory_step(&conservatory,
                                       land_conservatory_now(),
                                       LAND_TICK_SECONDS);
                count = land_conservatory_take_audio(
                    &conservatory, events, PG_AUDIO_QUEUE_MAX);
                for (index = 0u; index < count; ++index)
                    land_audio_play_plant(&audio, events[index].kind,
                                          events[index].gain,
                                          events[index].pitch);
            }
            apply_volumes(&audio, &app.progress.settings, &applied_volumes);
            play_app_sounds(&audio, &app);
            land_audio_set_music(&audio, (int)app.music);
            land_audio_update(&audio, LAND_TICK_SECONDS);
            land_input_clear_edges(&pending_input);
            if (app.quit_requested) break;
        }

        if (kittyts_check_resize(&terminal_session, &resized_width,
                                 &resized_height)) {
            if (!ki_td_soft_renderer_resize(&renderer, resized_width,
                                            resized_height)) {
                failed = true;
                break;
            }
            width = resized_width;
            height = resized_height;
            first_frame = true;
        }
        /* 60 FPS sends every tick; 30 FPS every other one. */
        cadence = app.progress.settings.smooth_motion ? 1u : 2u;
        if (first_frame || app.ticks / cadence != last_presented_tick / cadence) {
            bool rendered = land_app_render(&renderer, &app, &graphics,
                                            &conservatory);
            if (!rendered ||
                !kittyts_present(&terminal_session, renderer.rgba,
                                 width, height)) {
                failed = true;
                break;
            }
            first_frame = false;
            last_presented_tick = app.ticks;
        }
        if (frame.steps == 0u)
            (void)kilix_game_sleep_until_ns(now + INT64_C(1000000));
    }

done:
    (void)land_app_flush(&app);
    land_conservatory_shutdown(&conservatory);
    ki_td_soft_renderer_destroy(&renderer);
    kittyts_stop(&terminal_session);
    kilix_game_signals_restore(&signals);
    kittyin_gamepads_close(&gamepads);
    land_audio_shutdown(&audio);
    land_graphics_shutdown(&graphics);
    return failed ? EXIT_FAILURE : EXIT_SUCCESS;
}

static void usage(const char *program)
{
    (void)fprintf(stderr,
        "usage: %s [--selftest | --graphics-test | --menu-render-test FILE | "
        "--room-render-test FILE | --render-test FILE | "
        "--cast-render-test DIR | --training-render-test DIR | "
        "--walk-render-test DIR | --conservatory-test DIR | "
        "--conservatory-render-test DIR | --trial-test | "
        "--progress-test DIR | --app-test DIR | --app-render-test DIR | "
        "--audio-test | --version]\n",
        program);
}

int main(int argc, char **argv)
{
    if (argc == 1) return run_interactive();
    if (argc == 2 && strcmp(argv[1], "--selftest") == 0) return selftest();
    if (argc == 2 && strcmp(argv[1], "--graphics-test") == 0)
        return graphics_test();
    if (argc == 2 && strcmp(argv[1], "--audio-test") == 0)
        return audio_test();
    if (argc == 3 && strcmp(argv[1], "--menu-render-test") == 0)
        return render_test(argv[2], RENDER_TEST_MENU);
    if (argc == 3 && strcmp(argv[1], "--room-render-test") == 0)
        return render_test(argv[2], RENDER_TEST_ROOM);
    if (argc == 3 && strcmp(argv[1], "--render-test") == 0)
        return render_test(argv[2], RENDER_TEST_DIALOGUE);
    if (argc == 3 && strcmp(argv[1], "--cast-render-test") == 0)
        return cast_render_test(argv[2]);
    if (argc == 3 && strcmp(argv[1], "--training-render-test") == 0)
        return training_render_test(argv[2]);
    if (argc == 3 && strcmp(argv[1], "--walk-render-test") == 0)
        return walk_render_test(argv[2]);
    if (argc == 3 && strcmp(argv[1], "--conservatory-test") == 0)
        return conservatory_test(argv[2]);
    if (argc == 3 && strcmp(argv[1], "--conservatory-render-test") == 0)
        return conservatory_render_test(argv[2]);
    if (argc == 2 && strcmp(argv[1], "--trial-test") == 0)
        return land_test_trial();
    if (argc == 3 && strcmp(argv[1], "--progress-test") == 0)
        return land_test_progress(argv[2]);
    if (argc == 3 && strcmp(argv[1], "--app-test") == 0)
        return land_test_app(argv[2]);
    if (argc == 3 && strcmp(argv[1], "--app-render-test") == 0)
        return land_test_app_render(argv[2], asset_root());
    if (argc == 2 && strcmp(argv[1], "--version") == 0) {
        (void)printf("kilix-land 0.5.0\n");
        return EXIT_SUCCESS;
    }
    usage(argv[0]);
    return 2;
}
