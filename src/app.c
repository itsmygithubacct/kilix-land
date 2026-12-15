#include "app.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define FADE_TICKS 18
#define ATTRACT_IDLE_TICKS (20 * LAND_SIMULATION_HZ)
#define SAVE_COOLDOWN_TICKS (2 * LAND_SIMULATION_HZ)
#define STAMP_TOAST_TICKS 200
#define RESULTS_CLEAR_DELAY 80
#define RESULTS_FAIL_DELAY 70

typedef enum menu_item {
    MENU_CONTINUE = 0,
    MENU_START,
    MENU_CREW,
    MENU_RECORDS,
    MENU_SETTINGS,
    MENU_HELP,
    MENU_QUIT,
    MENU_RESUME,
    MENU_TRIAL_START,
    MENU_TRIAL_ABANDON,
    MENU_BACK_TO_CREW,
    MENU_TITLE
} menu_item;

typedef enum setting_row {
    SETTING_DIFFICULTY = 0,
    SETTING_MASTER,
    SETTING_MUSIC,
    SETTING_EFFECTS,
    SETTING_TEXT_SPEED,
    SETTING_SHAKE,
    SETTING_NUMBERS,
    SETTING_HINTS,
    SETTING_MOTION,
    SETTING_BACK,
    SETTING_COUNT
} setting_row;

_Static_assert(SETTING_COUNT == LAND_SETTING_COUNT,
               "settings rows and their public count differ");

#define HELP_PAGES 4

/* ------------------------------------------------------------------ input */

void land_input_clear_edges(land_input *input)
{
    if (!input) return;
    input->menu_delta = 0;
    input->menu_side = 0;
    input->interact_pressed = false;
    input->attack_pressed = false;
    input->aim_pressed = false;
    input->reload_pressed = false;
    input->cancel_pressed = false;
    input->cast_pressed = false;
    input->pause_pressed = false;
    input->help_pressed = false;
    input->retry_pressed = false;
    input->any_pressed = false;
    input->pointer_moved = false;
    input->click = false;
    input->right_click = false;
    input->wheel = 0;
}

void land_input_merge(land_input *pending, const land_input *current)
{
    if (!pending || !current) return;
    pending->move_x = current->move_x;
    pending->move_y = current->move_y;
    if (current->menu_delta != 0) pending->menu_delta = current->menu_delta;
    if (current->menu_side != 0) pending->menu_side = current->menu_side;
    pending->interact_pressed |= current->interact_pressed;
    pending->attack_pressed |= current->attack_pressed;
    pending->aim_pressed |= current->aim_pressed;
    pending->reload_pressed |= current->reload_pressed;
    pending->cancel_pressed |= current->cancel_pressed;
    pending->cast_pressed |= current->cast_pressed;
    pending->pause_pressed |= current->pause_pressed;
    pending->help_pressed |= current->help_pressed;
    pending->retry_pressed |= current->retry_pressed;
    pending->any_pressed |= current->any_pressed;
    pending->pointer_moved |= current->pointer_moved;
    pending->click |= current->click;
    pending->right_click |= current->right_click;
    pending->wheel += current->wheel;
    if (current->pointer_valid) {
        pending->pointer_valid = true;
        pending->pointer_x = current->pointer_x;
        pending->pointer_y = current->pointer_y;
    }
}

/* ------------------------------------------------------------------ sound */

static void queue_sound(land_app *app, land_sound sound)
{
    if (app->attract || app->sound_count >= LAND_SOUND_QUEUE) return;
    app->sounds[app->sound_count++] = sound;
}

static void play_cast(land_app *app, land_cast cast, land_audio_event event)
{
    land_sound sound;
    (void)memset(&sound, 0, sizeof sound);
    sound.cast_cue = true;
    sound.cast = cast;
    sound.event = event;
    sound.gain = 1.0f;
    sound.pitch = 1.0f;
    queue_sound(app, sound);
}

static void play_cue(land_app *app, land_cue cue, float pitch)
{
    land_sound sound;
    (void)memset(&sound, 0, sizeof sound);
    sound.cue = cue;
    sound.gain = 1.0f;
    sound.pitch = pitch;
    queue_sound(app, sound);
}

size_t land_app_take_sounds(land_app *app, land_sound *out, size_t capacity)
{
    size_t count;
    if (!app || !out) return 0u;
    count = (size_t)app->sound_count < capacity ?
            (size_t)app->sound_count : capacity;
    (void)memcpy(out, app->sounds, count * sizeof *out);
    app->sound_count = 0;
    return count;
}

float land_app_bus_gain(const land_app *app, int bus)
{
    const land_settings *settings;
    if (!app) return 1.0f;
    settings = &app->progress.settings;
    switch (bus) {
    case 0: return (float)settings->master_volume / LAND_VOLUME_MAX;
    case 1: return (float)settings->effects_volume / LAND_VOLUME_MAX;
    case 2: return (float)settings->effects_volume / LAND_VOLUME_MAX;
    case 4: return (float)settings->music_volume / LAND_VOLUME_MAX;
    default: return 1.0f;
    }
}

/* -------------------------------------------------------------------- fx */

static uint32_t fx_random(land_fx *fx)
{
    uint32_t value = fx->rng ? fx->rng : UINT32_C(0x9e3779b9);
    value ^= value << 13u;
    value ^= value >> 17u;
    value ^= value << 5u;
    fx->rng = value;
    return value;
}

static float fx_unit(land_fx *fx)
{
    return (float)(fx_random(fx) & 0xffffu) / 65535.0f;
}

static void fx_spawn(land_fx *fx, float x, float y, float vx, float vy,
                     float size, int life, uint32_t color, uint8_t kind)
{
    int index;
    int oldest = 0;
    for (index = 0; index < LAND_PARTICLES; ++index) {
        if (fx->particles[index].life <= 0) break;
        if (fx->particles[index].life < fx->particles[oldest].life)
            oldest = index;
    }
    if (index >= LAND_PARTICLES) index = oldest;
    fx->particles[index] = (land_particle){
        x, y, vx, vy, size, life, life, color, kind};
}

static void fx_burst(land_fx *fx, float x, float y, int count, float speed,
                     uint32_t color, uint32_t accent)
{
    int index;
    for (index = 0; index < count; ++index) {
        float angle = fx_unit(fx) * 6.2831853f;
        float velocity = speed * (0.35f + fx_unit(fx) * 0.65f);
        fx_spawn(fx, x, y, cosf(angle) * velocity,
                 sinf(angle) * velocity - speed * 0.25f,
                 1.0f + fx_unit(fx) * 1.6f, 18 + (int)(fx_unit(fx) * 20.0f),
                 (index % 3 == 0) ? accent : color, 0);
    }
}

static void fx_popup(land_fx *fx, float x, float y, const char *text,
                     uint32_t color, int size, int ticks)
{
    int index;
    int oldest = 0;
    for (index = 0; index < LAND_POPUPS; ++index) {
        if (fx->popups[index].ticks <= 0) break;
        if (fx->popups[index].ticks < fx->popups[oldest].ticks)
            oldest = index;
    }
    if (index >= LAND_POPUPS) index = oldest;
    fx->popups[index].x = size <= 2 ? x + (fx_unit(fx) - 0.5f) * 10.0f : x;
    fx->popups[index].y = y;
    fx->popups[index].ticks = ticks;
    fx->popups[index].max_ticks = ticks;
    fx->popups[index].size = size;
    fx->popups[index].color = color;
    (void)snprintf(fx->popups[index].text, sizeof fx->popups[index].text,
                   "%s", text);
}

static void fx_banner(land_fx *fx, const char *text, const char *sub,
                      uint32_t color, int ticks)
{
    (void)snprintf(fx->banner, sizeof fx->banner, "%s", text);
    (void)snprintf(fx->banner_sub, sizeof fx->banner_sub, "%s",
                   sub ? sub : "");
    fx->banner_color = color;
    fx->banner_ticks = ticks;
    fx->banner_max = ticks;
}

static void fx_update(land_fx *fx)
{
    int index;
    for (index = 0; index < LAND_PARTICLES; ++index) {
        land_particle *particle = &fx->particles[index];
        if (particle->life <= 0) continue;
        particle->life--;
        particle->x += particle->vx / LAND_SIMULATION_HZ;
        particle->y += particle->vy / LAND_SIMULATION_HZ;
        if (particle->kind == 0) {
            particle->vy += 260.0f / LAND_SIMULATION_HZ;
            particle->vx *= 0.97f;
        } else if (particle->kind == 1) {
            particle->vx *= 0.92f;
            particle->vy *= 0.92f;
        } else if (particle->kind == 3) {
            particle->vy += 40.0f / LAND_SIMULATION_HZ;
        }
    }
    for (index = 0; index < LAND_POPUPS; ++index)
        if (fx->popups[index].ticks > 0) {
            fx->popups[index].ticks--;
            fx->popups[index].y -= 0.45f;
        }
    fx->shake *= 0.86f;
    if (fx->shake < 0.15f) fx->shake = 0.0f;
    if (fx->flash_ticks > 0) fx->flash_ticks--;
    if (fx->banner_ticks > 0) fx->banner_ticks--;
}

static void fx_clear(land_fx *fx)
{
    uint32_t rng = fx->rng;
    (void)memset(fx, 0, sizeof *fx);
    fx->rng = rng;
}

/* -------------------------------------------------------------- progress */

static void mark_dirty(land_app *app)
{
    app->dirty = true;
}

bool land_app_flush(land_app *app)
{
    bool ok = true;
    if (!app) return false;
    if (app->save_enabled && app->dirty) {
        ok = land_progress_save(&app->progress, app->data_root);
        app->dirty = !ok;
    }
    app->save_cooldown = SAVE_COOLDOWN_TICKS;
    return ok;
}

static void award(land_app *app, land_stamp stamp)
{
    if (app->attract || !land_progress_award(&app->progress, stamp)) return;
    if (app->stamp_queue_count < LAND_STAMP_COUNT)
        app->stamp_queue[app->stamp_queue_count++] = (int)stamp;
    mark_dirty(app);
}

static bool all_crowned(const land_progress *progress)
{
    int cast;
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast)
        if (progress->casts[cast].best_medal < LAND_MEDAL_GOLD) return false;
    return true;
}

/* ----------------------------------------------------------------- world */

const land_state *land_app_visible_world(const land_app *app)
{
    if (!app) return NULL;
    return app->attract ? &app->demo : &app->world;
}

bool land_app_in_conservatory(const land_app *app)
{
    return app && !app->attract &&
           (app->screen == LAND_SCREEN_PLAY) &&
           app->world.location == LAND_LOCATION_CONSERVATORY;
}

static void apply_text_speed(land_app *app, land_state *world)
{
    if (world->mode != LAND_MODE_DIALOGUE) return;
    switch (app->progress.settings.text_speed) {
    case LAND_TEXT_SLOW:
        if (app->ticks % 3u == 0u && world->dialogue_age > 0)
            world->dialogue_age--;
        break;
    case LAND_TEXT_FAST:
        world->dialogue_age++;
        break;
    case LAND_TEXT_INSTANT:
        world->dialogue_age =
            (int)strlen(land_dialogue_text(world)) * 2 + 2;
        break;
    case LAND_TEXT_NORMAL:
    case LAND_TEXT_SPEED_COUNT:
    default:
        break;
    }
}

/* Turns the world's one-shot events into juice, sound and records. */
static void present_events(land_app *app, const land_state *before,
                           land_state *world)
{
    uint32_t events = world->events;
    land_cast cast = world->cast;
    land_cast_record *record = &app->progress.casts[cast];
    const land_settings *settings = &app->progress.settings;
    uint32_t hero = land_actor_color(world, LAND_ACTOR_HERO);
    char text[32];
    world->events = 0u;

    if (events & (LAND_EVENT_ENTER_TRAINING | LAND_EVENT_LEAVE_TRAINING |
                  LAND_EVENT_ENTER_CONSERVATORY))
        app->fade_ticks = FADE_TICKS;
    if (events & LAND_EVENT_ENTER_TRAINING) {
        fx_clear(&app->fx);
        fx_banner(&app->fx, "TRAINING RANGE",
                  "Z ATTACK   ENTER RANGE TRIAL", hero, 110);
    }
    if (events & LAND_EVENT_LEAVE_TRAINING) fx_clear(&app->fx);
    if (events & LAND_EVENT_ENTER_CONSERVATORY) {
        app->progress.visited_conservatory = true;
        award(app, LAND_STAMP_GREEN_THUMB);
        mark_dirty(app);
    }
    if (events & LAND_EVENT_TRIAL_START) {
        fx_banner(&app->fx, "RANGE TRIAL", "FIVE OPPONENTS. THE LAST IS A CHAMPION.",
                  UINT32_C(0xffd75e), 70);
        play_cast(app, cast, LAND_AUDIO_BATTLE_START);
    }
    if (events & LAND_EVENT_COUNTDOWN) {
        int count = (world->trial_phase_ticks + LAND_SIMULATION_HZ - 1) /
                    LAND_SIMULATION_HZ;
        if (count >= 1 && count <= 3) {
            (void)snprintf(text, sizeof text, "%d", count);
            fx_popup(&app->fx, 240.0f, 118.0f, text, UINT32_C(0xfff2c2),
                     4, 50);
            play_cue(app, LAND_CUE_COUNTDOWN, 1.0f);
        }
    }
    if (events & LAND_EVENT_GO) {
        fx_popup(&app->fx, 240.0f, 118.0f, "GO!", UINT32_C(0x8dffb0), 4, 50);
        play_cue(app, LAND_CUE_GO, 1.0f);
    }
    if (events & LAND_EVENT_ENEMY_SPAWN && land_trial_active(world) &&
        world->trial_phase == LAND_TRIAL_FIGHT) {
        (void)snprintf(text, sizeof text, "ROUND %d", world->trial_round + 1);
        fx_banner(&app->fx, world->champion ? "CHAMPION" : text,
                  land_enemy_name(world),
                  world->champion ? UINT32_C(0xffd75e) : hero, 90);
        app->fade_ticks = 8;
    }
    if (events & LAND_EVENT_HIT) {
        bool critical = (events & LAND_EVENT_CRITICAL) != 0u;
        fx_burst(&app->fx, world->event_x, world->event_y,
                 critical ? 26 : 14, critical ? 150.0f : 110.0f, hero,
                 critical ? UINT32_C(0xffe27a) : UINT32_C(0xffffff));
        fx_spawn(&app->fx, world->event_x, world->event_y, 0.0f, 0.0f,
                 critical ? 22.0f : 14.0f, 12, UINT32_C(0xffffff), 2);
        if (settings->damage_numbers) {
            (void)snprintf(text, sizeof text, critical ? "%d!" : "%d",
                           world->event_damage);
            fx_popup(&app->fx, world->event_x + 6.0f, world->event_y - 14.0f,
                     text, critical ? UINT32_C(0xffe27a) : UINT32_C(0xffffff),
                     critical ? 2 : 1, 46);
        }
        if (world->combo >= 3 && settings->damage_numbers) {
            (void)snprintf(text, sizeof text, "%d HIT COMBO", world->combo);
            fx_popup(&app->fx, world->event_x - 20.0f, world->event_y - 34.0f,
                     text, UINT32_C(0x8de8ff), 1, 50);
        }
        if (world->combo > 0 && world->combo % 5 == 0)
            play_cue(app, LAND_CUE_COMBO,
                     1.0f + 0.05f * (float)(world->combo / 5));
        app->hitstop_ticks = critical ? 6 : 3;
        if (critical) app->fx.shake += 3.0f;
        if (world->combo > record->best_combo) {
            record->best_combo = world->combo;
            mark_dirty(app);
        }
        if (world->combo >= 10) award(app, LAND_STAMP_CHAIN);
        if (world->ranged_streak >= 5) award(app, LAND_STAMP_SHARPSHOOTER);
    }
    if (events & LAND_EVENT_WHIFF) {
        int index;
        for (index = 0; index < 6; ++index)
            fx_spawn(&app->fx, world->event_x, world->event_y,
                     (fx_unit(&app->fx) - 0.5f) * 60.0f,
                     -fx_unit(&app->fx) * 30.0f, 2.0f, 20,
                     UINT32_C(0xc9c2b4), 1);
        if (settings->damage_numbers)
            fx_popup(&app->fx, world->event_x, world->event_y - 10.0f,
                     "MISS", UINT32_C(0xb8b2a6), 1, 36);
    }
    if (events & LAND_EVENT_ENEMY_KO) {
        fx_burst(&app->fx, world->event_x, world->event_y, 40, 190.0f, hero,
                 UINT32_C(0xffe27a));
        fx_spawn(&app->fx, world->event_x, world->event_y, 0.0f, 0.0f,
                 34.0f, 22, hero, 2);
        {
            int index;
            for (index = 0; index < 8; ++index)
                fx_spawn(&app->fx, world->event_x, world->event_y,
                         (fx_unit(&app->fx) - 0.5f) * 140.0f,
                         -60.0f - fx_unit(&app->fx) * 90.0f, 2.5f, 50,
                         UINT32_C(0xfff2c2), 3);
        }
        app->hitstop_ticks = 9;
        app->fx.shake += before->champion ? 7.0f : 3.0f;
        app->fx.flash_ticks = 6;
        app->fx.flash_color = UINT32_C(0xffffff);
        if (!app->attract) {
            record->knockouts++;
            mark_dirty(app);
            award(app, LAND_STAMP_FIRST_KO);
            if (land_progress_total_knockouts(&app->progress) >= 25)
                award(app, LAND_STAMP_TALLY);
        }
    }
    if (events & LAND_EVENT_ROUND_CLEAR && world->trial_round <
            LAND_TRIAL_ROUNDS) {
        (void)snprintf(text, sizeof text, "ROUND %d CLEAR", world->trial_round);
        fx_banner(&app->fx, text, before->trial_round_hits_taken == 0 ?
                  "NO DAMAGE  +750" : "HEALED 25%", UINT32_C(0x8dffb0), 80);
    }
    if (events & LAND_EVENT_DODGE) {
        if (settings->damage_numbers)
            fx_popup(&app->fx, world->event_x, world->event_y,
                     world->trial_phase == LAND_TRIAL_FIGHT ?
                     "DODGE +50" : "DODGE", UINT32_C(0x8de8ff), 1, 44);
        if (!app->attract) {
            app->progress.dodges++;
            mark_dirty(app);
            if (app->progress.dodges >= 10) award(app, LAND_STAMP_QUICKSTEP);
        }
    }
    if (events & LAND_EVENT_PLAYER_HURT) {
        if (settings->damage_numbers) {
            (void)snprintf(text, sizeof text, "-%d", world->event_damage);
            fx_popup(&app->fx, world->event_x, world->event_y, text,
                     UINT32_C(0xff7a6b), 2, 44);
        }
        fx_burst(&app->fx, world->event_x, world->event_y + 20.0f, 10, 90.0f,
                 UINT32_C(0xff7a6b), UINT32_C(0xffffff));
        app->fx.shake += 5.0f;
        app->fx.flash_ticks = 10;
        app->fx.flash_color = UINT32_C(0xff3a2a);
        app->hitstop_ticks = 4;
    }
    if (events & LAND_EVENT_TRIAL_CLEAR) {
        app->results_cleared = true;
        app->results_delay = RESULTS_CLEAR_DELAY;
        fx_banner(&app->fx, "TRIAL CLEARED", land_medal_name(world->trial_medal),
                  UINT32_C(0xffd75e), RESULTS_CLEAR_DELAY);
    }
    if (events & LAND_EVENT_TRIAL_FAIL) {
        app->results_cleared = false;
        app->results_delay = RESULTS_FAIL_DELAY;
        fx_banner(&app->fx, "KNOCKED OUT", "THE TRIAL IS OVER",
                  UINT32_C(0xff7a6b), RESULTS_FAIL_DELAY);
    }
    if (events & LAND_EVENT_TALK_DONE && !app->attract) {
        uint32_t heard = world->talked_mask & UINT32_C(0x0e);
        if (record->heard_mask != heard ||
            record->trial_talk_mask != (world->trial_talked_mask &
                                        UINT32_C(0x0e))) {
            record->heard_mask |= heard;
            record->trial_talk_mask |= world->trial_talked_mask &
                                       UINT32_C(0x0e);
            mark_dirty(app);
        }
        award(app, LAND_STAMP_FIRST_WORDS);
        if (record->heard_mask == UINT32_C(0x0e))
            award(app, LAND_STAMP_FULL_CREW);
        if (land_progress_heard_count(&app->progress) >=
            LAND_CAST_COUNT * 3)
            award(app, LAND_STAMP_GRAND_TOUR);
    }
}

/* The results card records the run before the world forgets it. */
static void open_results(land_app *app)
{
    land_state *world = &app->world;
    land_cast_record *record = &app->progress.casts[world->cast];
    app->results_medal = world->trial_medal;
    app->results_score = world->trial_phase == LAND_TRIAL_CLEARED ?
                         world->trial_score : 0;
    app->results_seconds = world->trial_ticks / LAND_SIMULATION_HZ;
    app->results_hits = world->trial_hits_taken;
    app->results_combo = world->best_combo;
    app->results_round = world->trial_round;
    app->results_bonus_time = world->trial_bonus_time;
    app->results_bonus_flawless = world->trial_bonus_flawless;
    app->results_slot = -1;
    app->results_new_medal = false;
    if (app->results_cleared) {
        land_score_entry entry;
        (void)memset(&entry, 0, sizeof entry);
        entry.score = world->trial_score;
        entry.seconds = app->results_seconds;
        entry.hits_taken = world->trial_hits_taken;
        entry.medal = world->trial_medal;
        entry.difficulty = world->difficulty;
        app->results_slot = land_progress_record_score(
            &app->progress, world->cast, &entry);
        record->trials_cleared++;
        if (world->trial_medal > record->best_medal) {
            record->best_medal = world->trial_medal;
            app->results_new_medal = true;
        }
        award(app, LAND_STAMP_MEDALIST);
        if (world->trial_hits_taken == 0) award(app, LAND_STAMP_UNTOUCHED);
        if (all_crowned(&app->progress)) award(app, LAND_STAMP_CROWN);
        world->trial_cleared_mask |= UINT32_C(1) << (unsigned int)world->cast;
        play_cue(app, LAND_CUE_FANFARE, 1.0f);
        mark_dirty(app);
        (void)land_app_flush(app);
    } else {
        play_cast(app, world->cast, LAND_AUDIO_PLAYER_DEFEAT);
    }
    app->screen = LAND_SCREEN_RESULTS;
    app->screen_ticks = 0;
    app->results_ticks = 0;
    app->hover = -1;
}

/* Source-cast sounds follow world changes, as they always have. */
static bool ranged(land_attack attack)
{
    return attack == LAND_ATTACK_KILIX_LASER ||
           attack == LAND_ATTACK_ROOK_PREDATOR;
}

static void world_sounds(land_app *app, const land_state *before,
                         const land_state *after)
{
    if (before->location == LAND_LOCATION_SOCIAL &&
        after->location == LAND_LOCATION_TRAINING)
        play_cast(app, after->cast, LAND_AUDIO_BATTLE_START);
    if (!before->attack_landed && after->attack_landed &&
        after->attack != LAND_ATTACK_NONE) {
        if (after->enemy_hp < before->enemy_hp) {
            play_cast(app, after->cast,
                      ranged(after->attack) ? LAND_AUDIO_RANGED_HIT :
                                              LAND_AUDIO_MELEE_HIT);
            if (before->enemy_hp > 0 && after->enemy_hp == 0)
                play_cast(app, after->cast, LAND_AUDIO_ENEMY_DEFEAT);
        } else {
            play_cast(app, after->cast, LAND_AUDIO_MISS);
        }
    }
    if (before->enemy_attack_ticks <= 0 && after->enemy_attack_ticks > 0 &&
        after->enemy_action == LAND_ENEMY_ACTION_ATTACK)
        play_cast(app, after->cast, LAND_AUDIO_ENEMY_ATTACK);
    if (after->player_hp < before->player_hp)
        play_cast(app, after->cast,
                  after->player_hp == 0 ? LAND_AUDIO_PLAYER_DEFEAT :
                                          LAND_AUDIO_PLAYER_HURT);
}

/* -------------------------------------------------------------- pointer */

static bool point_in(float px, float py, float x, float y, float w, float h)
{
    return px >= x && px < x + w && py >= y && py < y + h;
}

static void set_walk_target(land_app *app, float x, float y, int actor,
                            bool exit)
{
    app->walk_target = true;
    app->walk_target_x = x;
    app->walk_target_y = y;
    app->walk_target_actor = actor;
    app->walk_target_exit = exit;
}

/* A click in the social room walks there; on an ally it walks over and
 * talks; on a doorway it walks through. */
static void pointer_social(land_app *app, const land_input *input)
{
    land_state *world = &app->world;
    int actor;
    float px = input->pointer_x;
    float py = input->pointer_y;
    for (actor = LAND_ACTOR_ALLY_1; actor <= LAND_ACTOR_ALLY_3; ++actor) {
        float ax;
        float ay;
        land_actor_position(actor, &ax, &ay);
        if (point_in(px, py, ax - 26.0f, ay - 92.0f, 52.0f, 106.0f)) {
            if (world->nearest_actor == actor) {
                (void)land_game_interact(world);
                play_cast(app, world->cast, LAND_AUDIO_DIALOGUE);
                app->walk_target = false;
            } else {
                set_walk_target(app, ax, ay + 36.0f, actor, false);
            }
            return;
        }
    }
    if (point_in(px, py, 397.0f, 200.0f, 83.0f, 40.0f)) {
        set_walk_target(app, 470.0f, world->player_y, -1, true);
        return;
    }
    if (point_in(px, py, LAND_CONSERVATORY_DOOR_LEFT - 16.0f, 100.0f, 122.0f,
                 40.0f)) {
        set_walk_target(app, (LAND_CONSERVATORY_DOOR_LEFT +
                               LAND_CONSERVATORY_DOOR_RIGHT) * 0.5f,
                        170.0f, -1, true);
        return;
    }
    if (py >= 150.0f) set_walk_target(app, px, py, -1, false);
}

static void walk_toward_target(land_app *app, int *move_x, int *move_y)
{
    land_state *world = &app->world;
    float dx;
    float dy;
    if (!app->walk_target) return;
    if (world->mode != LAND_MODE_ROOM ||
        world->location != LAND_LOCATION_SOCIAL) {
        app->walk_target = false;
        return;
    }
    if (app->walk_target_actor >= 0 &&
        world->nearest_actor == app->walk_target_actor) {
        app->walk_target = false;
        if (land_game_interact(world))
            play_cast(app, world->cast, LAND_AUDIO_DIALOGUE);
        return;
    }
    dx = app->walk_target_x - world->player_x;
    dy = app->walk_target_y - world->player_y;
    if (fabsf(dx) > 2.0f) *move_x = dx > 0.0f ? 1 : -1;
    else if (fabsf(dy) > 2.0f || app->walk_target_exit)
        *move_y = dy > 0.0f ? 1 : -1;
    else app->walk_target = false;
    if (app->walk_target_exit && fabsf(dx) <= 2.0f && fabsf(dy) <= 2.0f &&
        app->walk_target_x < 240.0f)
        *move_y = -1;
}

/* ---------------------------------------------------------------- menus */

static bool returning_player(const land_app *app)
{
    const land_progress *progress = &app->progress;
    return land_progress_heard_count(progress) > 0 ||
           land_progress_total_knockouts(progress) > 0 ||
           progress->stamps != 0u || progress->visited_conservatory;
}

static int menu_items(const land_app *app, land_screen screen,
                      menu_item items[12])
{
    int count = 0;
    if (screen == LAND_SCREEN_TITLE) {
        if (returning_player(app)) items[count++] = MENU_CONTINUE;
        items[count++] = returning_player(app) ? MENU_CREW : MENU_START;
        items[count++] = MENU_RECORDS;
        items[count++] = MENU_SETTINGS;
        items[count++] = MENU_HELP;
        items[count++] = MENU_QUIT;
    } else if (screen == LAND_SCREEN_PAUSE) {
        const land_state *world = &app->world;
        items[count++] = MENU_RESUME;
        if (world->location == LAND_LOCATION_TRAINING) {
            items[count++] = land_trial_active(world) ?
                             MENU_TRIAL_ABANDON : MENU_TRIAL_START;
            items[count++] = MENU_BACK_TO_CREW;
        }
        if (world->location == LAND_LOCATION_CONSERVATORY)
            items[count++] = MENU_BACK_TO_CREW;
        else
            items[count++] = MENU_CREW;
        items[count++] = MENU_RECORDS;
        items[count++] = MENU_SETTINGS;
        items[count++] = MENU_HELP;
        items[count++] = MENU_TITLE;
        items[count++] = MENU_QUIT;
    }
    return count;
}

int land_app_menu_count(const land_app *app, land_screen screen)
{
    menu_item items[12];
    if (!app) return 0;
    if (screen == LAND_SCREEN_SETTINGS) return SETTING_COUNT;
    if (screen == LAND_SCREEN_RESULTS) return 2;
    return menu_items(app, screen, items);
}

static const char *difficulty_label(land_difficulty difficulty)
{
    return land_difficulty_name(difficulty);
}

const char *land_app_menu_label(const land_app *app, land_screen screen,
                                int index, char *buffer, size_t size)
{
    menu_item items[12];
    int count;
    if (!app || !buffer || size == 0u) return "";
    buffer[0] = '\0';
    if (screen == LAND_SCREEN_SETTINGS) {
        static const char *const NAMES[SETTING_COUNT] = {
            "DIFFICULTY", "MASTER VOLUME", "MUSIC VOLUME", "EFFECTS VOLUME",
            "TEXT SPEED", "SCREEN SHAKE", "DAMAGE NUMBERS", "CONTROL HINTS",
            "MOTION", "BACK"
        };
        return index >= 0 && index < SETTING_COUNT ? NAMES[index] : "";
    }
    if (screen == LAND_SCREEN_RESULTS) {
        return index == 0 ? "CONTINUE" : "RETRY TRIAL";
    }
    count = menu_items(app, screen, items);
    if (index < 0 || index >= count) return "";
    switch (items[index]) {
    case MENU_CONTINUE:
        (void)snprintf(buffer, size, "CONTINUE  %s",
                       app->progress.last_cast == LAND_CAST_CHUMRUNNER ?
                       "ROOK" : app->progress.last_cast == LAND_CAST_FANTASY ?
                       "ARDEN" : app->progress.last_cast ==
                       LAND_CAST_PLEB_BOUND ? "PIP" : "KILIX");
        return buffer;
    case MENU_START: return "START";
    case MENU_CREW: return "CHOOSE CREW";
    case MENU_RECORDS: return "RECORDS";
    case MENU_SETTINGS: return "SETTINGS";
    case MENU_HELP: return "HOW TO PLAY";
    case MENU_QUIT: return "QUIT";
    case MENU_RESUME: return "RESUME";
    case MENU_TRIAL_START: return "START RANGE TRIAL";
    case MENU_TRIAL_ABANDON: return "ABANDON TRIAL";
    case MENU_BACK_TO_CREW: return "BACK TO THE CREW";
    case MENU_TITLE: return "TITLE SCREEN";
    default: return "";
    }
}

/* Settings values, shown right-aligned beside their label. */
const char *land_app_setting_value(const land_app *app, int row,
                                   char *buffer, size_t size)
{
    const land_settings *settings = &app->progress.settings;
    static const char *const SPEEDS[LAND_TEXT_SPEED_COUNT] = {
        "SLOW", "NORMAL", "FAST", "INSTANT"
    };
    buffer[0] = '\0';
    switch ((setting_row)row) {
    case SETTING_DIFFICULTY:
        return difficulty_label(settings->difficulty);
    case SETTING_MASTER:
        (void)snprintf(buffer, size, "%d", settings->master_volume);
        return buffer;
    case SETTING_MUSIC:
        (void)snprintf(buffer, size, "%d", settings->music_volume);
        return buffer;
    case SETTING_EFFECTS:
        (void)snprintf(buffer, size, "%d", settings->effects_volume);
        return buffer;
    case SETTING_TEXT_SPEED:
        return SPEEDS[settings->text_speed];
    case SETTING_SHAKE:
        return settings->screen_shake ? "ON" : "OFF";
    case SETTING_NUMBERS:
        return settings->damage_numbers ? "ON" : "OFF";
    case SETTING_HINTS:
        return settings->hints ? "ON" : "OFF";
    case SETTING_MOTION:
        return settings->smooth_motion ? "60 FPS" : "30 FPS";
    case SETTING_BACK:
    case SETTING_COUNT:
    default:
        return "";
    }
}

bool land_app_menu_rect(const land_app *app, land_screen screen, int index,
                        float *x, float *y, float *width, float *height)
{
    int count = land_app_menu_count(app, screen);
    if (!app || index < 0 || index >= count || !x || !y || !width ||
        !height)
        return false;
    switch (screen) {
    case LAND_SCREEN_TITLE:
        *x = 168.0f;
        *y = 122.0f + 18.0f * (float)index;
        *width = 144.0f;
        *height = 17.0f;
        return true;
    case LAND_SCREEN_PAUSE:
        *x = 150.0f;
        *y = 62.0f + 18.0f * (float)index;
        *width = 180.0f;
        *height = 17.0f;
        return true;
    case LAND_SCREEN_SETTINGS:
        *x = 72.0f;
        *y = 52.0f + 17.0f * (float)index;
        *width = 336.0f;
        *height = 16.0f;
        return true;
    case LAND_SCREEN_RESULTS:
        *x = index == 0 ? 122.0f : 250.0f;
        *y = 236.0f;
        *width = 108.0f;
        *height = 18.0f;
        return true;
    default:
        return false;
    }
}

static int pointer_menu_index(const land_app *app, land_screen screen,
                              const land_input *input)
{
    int index;
    int count = land_app_menu_count(app, screen);
    if (!input->pointer_valid) return -1;
    for (index = 0; index < count; ++index) {
        float x, y, w, h;
        if (land_app_menu_rect(app, screen, index, &x, &y, &w, &h) &&
            point_in(input->pointer_x, input->pointer_y, x, y, w, h))
            return index;
    }
    return -1;
}

/* Moves a cursor with keys, wheel and pointer; returns true on activation. */
static bool drive_menu(land_app *app, land_screen screen, int *cursor,
                       const land_input *input)
{
    int count = land_app_menu_count(app, screen);
    int hovered = pointer_menu_index(app, screen, input);
    int previous = *cursor;
    if (count <= 0) return false;
    if (input->menu_delta != 0 || input->wheel != 0) {
        int delta = input->menu_delta != 0 ? input->menu_delta :
                    (input->wheel > 0 ? 1 : -1);
        *cursor = (*cursor + delta + count) % count;
    }
    if (hovered >= 0 && (input->pointer_moved || input->click))
        *cursor = hovered;
    app->hover = hovered;
    if (*cursor >= count) *cursor = count - 1;
    if (*cursor < 0) *cursor = 0;
    if (*cursor != previous) play_cue(app, LAND_CUE_MENU_MOVE, 1.0f);
    return input->interact_pressed || (input->click && hovered >= 0);
}

static void go_screen(land_app *app, land_screen screen)
{
    app->screen = screen;
    app->screen_ticks = 0;
    app->hover = -1;
}

static void open_sub(land_app *app, land_screen screen, land_screen back)
{
    app->back_screen = back;
    if (screen == LAND_SCREEN_SETTINGS) app->settings_cursor = 0;
    if (screen == LAND_SCREEN_HELP) app->help_page = 0;
    if (screen == LAND_SCREEN_RECORDS) {
        app->records_cast = app->world.cast_confirmed ?
                            (int)app->world.cast : app->progress.last_cast;
        app->records_stamp = 0;
    }
    play_cue(app, LAND_CUE_MENU_SELECT, 1.0f);
    go_screen(app, screen);
}

static void close_sub(land_app *app)
{
    play_cue(app, LAND_CUE_MENU_BACK, 1.0f);
    go_screen(app, app->back_screen);
}

void land_app_begin_play(land_app *app, bool choose_crew)
{
    land_state *world = &app->world;
    land_game_init(world);
    land_progress_apply_to_world(&app->progress, world);
    world->cast_cursor = (land_cast)app->progress.last_cast;
    if (!choose_crew) {
        (void)land_game_confirm_cast(world);
        land_progress_apply_to_world(&app->progress, world);
    }
    world->events = 0u;
    fx_clear(&app->fx);
    app->walk_target = false;
    app->fade_ticks = FADE_TICKS;
    app->attract = false;
    go_screen(app, LAND_SCREEN_PLAY);
}

void land_app_open_pause(land_app *app)
{
    if (!app || app->screen != LAND_SCREEN_PLAY) return;
    app->pause_cursor = 0;
    app->walk_target = false;
    play_cue(app, LAND_CUE_MENU_SELECT, 1.0f);
    go_screen(app, LAND_SCREEN_PAUSE);
}

static void quit_to_title(land_app *app)
{
    if (app->world.location == LAND_LOCATION_TRAINING)
        land_game_cancel(&app->world);
    if (app->world.location == LAND_LOCATION_CONSERVATORY)
        land_game_cancel(&app->world);
    app->world.events = 0u;
    (void)land_app_flush(app);
    fx_clear(&app->fx);
    app->title_cursor = 0;
    app->idle_ticks = 0;
    app->fade_ticks = FADE_TICKS;
    go_screen(app, LAND_SCREEN_TITLE);
}

static void activate_menu(land_app *app, land_screen screen, int index)
{
    menu_item items[12];
    int count = menu_items(app, screen, items);
    land_state *world = &app->world;
    if (index < 0 || index >= count) return;
    switch (items[index]) {
    case MENU_CONTINUE:
        play_cue(app, LAND_CUE_MENU_SELECT, 1.0f);
        land_app_begin_play(app, false);
        break;
    case MENU_START:
        play_cue(app, LAND_CUE_MENU_SELECT, 1.0f);
        land_app_begin_play(app, true);
        break;
    case MENU_CREW:
        play_cue(app, LAND_CUE_MENU_SELECT, 1.0f);
        if (screen == LAND_SCREEN_TITLE) {
            land_app_begin_play(app, true);
        } else {
            if (world->location == LAND_LOCATION_TRAINING)
                land_game_cancel(world);
            if (world->location == LAND_LOCATION_TRAINING)
                land_game_cancel(world);
            land_game_open_cast_select(world);
            go_screen(app, LAND_SCREEN_PLAY);
        }
        break;
    case MENU_RECORDS:
        open_sub(app, LAND_SCREEN_RECORDS, screen);
        break;
    case MENU_SETTINGS:
        open_sub(app, LAND_SCREEN_SETTINGS, screen);
        break;
    case MENU_HELP:
        open_sub(app, LAND_SCREEN_HELP, screen);
        break;
    case MENU_QUIT:
        app->quit_requested = true;
        break;
    case MENU_RESUME:
        play_cue(app, LAND_CUE_MENU_BACK, 1.0f);
        go_screen(app, LAND_SCREEN_PLAY);
        break;
    case MENU_TRIAL_START:
        go_screen(app, LAND_SCREEN_PLAY);
        if (world->aiming) land_game_set_aiming(world, false);
        (void)land_game_start_trial(world);
        break;
    case MENU_TRIAL_ABANDON:
        play_cue(app, LAND_CUE_MENU_BACK, 1.0f);
        land_game_end_trial(world);
        app->results_delay = 0;
        fx_clear(&app->fx);
        go_screen(app, LAND_SCREEN_PLAY);
        break;
    case MENU_BACK_TO_CREW:
        play_cue(app, LAND_CUE_MENU_BACK, 1.0f);
        if (world->aiming) land_game_set_aiming(world, false);
        land_game_cancel(world);
        app->results_delay = 0;
        go_screen(app, LAND_SCREEN_PLAY);
        break;
    case MENU_TITLE:
        play_cue(app, LAND_CUE_MENU_BACK, 1.0f);
        quit_to_title(app);
        break;
    default:
        break;
    }
}

static void adjust_setting(land_app *app, int row, int delta)
{
    land_settings *settings = &app->progress.settings;
    int *volume = NULL;
    switch ((setting_row)row) {
    case SETTING_DIFFICULTY: {
        int value = ((int)settings->difficulty + delta +
                     LAND_DIFFICULTY_COUNT) % LAND_DIFFICULTY_COUNT;
        settings->difficulty = (land_difficulty)value;
        land_game_set_difficulty(&app->world, settings->difficulty);
        break;
    }
    case SETTING_MASTER: volume = &settings->master_volume; break;
    case SETTING_MUSIC: volume = &settings->music_volume; break;
    case SETTING_EFFECTS: volume = &settings->effects_volume; break;
    case SETTING_TEXT_SPEED:
        settings->text_speed = (land_text_speed)(
            ((int)settings->text_speed + delta + LAND_TEXT_SPEED_COUNT) %
            LAND_TEXT_SPEED_COUNT);
        break;
    case SETTING_SHAKE: settings->screen_shake = !settings->screen_shake; break;
    case SETTING_NUMBERS:
        settings->damage_numbers = !settings->damage_numbers;
        break;
    case SETTING_HINTS: settings->hints = !settings->hints; break;
    case SETTING_MOTION:
        settings->smooth_motion = !settings->smooth_motion;
        break;
    case SETTING_BACK:
    case SETTING_COUNT:
    default:
        return;
    }
    if (volume) {
        *volume += delta;
        if (*volume < 0) *volume = 0;
        if (*volume > LAND_VOLUME_MAX) *volume = LAND_VOLUME_MAX;
    }
    mark_dirty(app);
    play_cue(app, LAND_CUE_MENU_MOVE, 1.1f);
}

/* ------------------------------------------------------------- screens */

static void step_title(land_app *app, const land_input *input)
{
    bool activated;
    app->music = LAND_MUSIC_TITLE;
    if (app->attract) {
        if (input->any_pressed || input->click) {
            app->attract = false;
            app->idle_ticks = 0;
            app->fade_ticks = FADE_TICKS;
            fx_clear(&app->fx);
        }
        return;
    }
    if (input->any_pressed || input->click || input->pointer_moved ||
        input->menu_delta != 0)
        app->idle_ticks = 0;
    else if (++app->idle_ticks >= ATTRACT_IDLE_TICKS) {
        land_app_start_attract(app);
        return;
    }
    if (input->cancel_pressed) {
        app->title_cursor = land_app_menu_count(app, LAND_SCREEN_TITLE) - 1;
        return;
    }
    activated = drive_menu(app, LAND_SCREEN_TITLE, &app->title_cursor, input);
    if (activated) activate_menu(app, LAND_SCREEN_TITLE, app->title_cursor);
}

static void step_pause(land_app *app, const land_input *input)
{
    if (input->cancel_pressed || input->pause_pressed) {
        play_cue(app, LAND_CUE_MENU_BACK, 1.0f);
        go_screen(app, LAND_SCREEN_PLAY);
        return;
    }
    if (drive_menu(app, LAND_SCREEN_PAUSE, &app->pause_cursor, input))
        activate_menu(app, LAND_SCREEN_PAUSE, app->pause_cursor);
}

static void step_settings(land_app *app, const land_input *input)
{
    bool activated;
    if (input->cancel_pressed) {
        (void)land_app_flush(app);
        close_sub(app);
        return;
    }
    activated = drive_menu(app, LAND_SCREEN_SETTINGS, &app->settings_cursor,
                           input);
    if (input->menu_side != 0)
        adjust_setting(app, app->settings_cursor, input->menu_side);
    if (activated) {
        if (app->settings_cursor == SETTING_BACK) {
            (void)land_app_flush(app);
            close_sub(app);
        } else {
            adjust_setting(app, app->settings_cursor, 1);
        }
    }
}

static void step_help(land_app *app, const land_input *input)
{
    int previous = app->help_page;
    if (input->cancel_pressed || input->help_pressed) {
        close_sub(app);
        return;
    }
    if (input->menu_side != 0)
        app->help_page = (app->help_page + input->menu_side + HELP_PAGES) %
                         HELP_PAGES;
    if (input->interact_pressed || (input->click && input->pointer_x >= 240.0f))
        app->help_page = (app->help_page + 1) % HELP_PAGES;
    else if (input->click)
        app->help_page = (app->help_page + HELP_PAGES - 1) % HELP_PAGES;
    if (previous != app->help_page) play_cue(app, LAND_CUE_MENU_MOVE, 1.0f);
}

static void step_records(land_app *app, const land_input *input)
{
    int previous_cast = app->records_cast;
    int previous_stamp = app->records_stamp;
    if (input->cancel_pressed || input->interact_pressed) {
        close_sub(app);
        return;
    }
    if (input->menu_side != 0)
        app->records_cast = (app->records_cast + input->menu_side +
                             LAND_CAST_COUNT) % LAND_CAST_COUNT;
    if (input->menu_delta != 0)
        app->records_stamp = (app->records_stamp + input->menu_delta * 6 +
                              LAND_STAMP_COUNT * 2) % LAND_STAMP_COUNT;
    if (input->pointer_valid) {
        int tab;
        int stamp;
        for (tab = 0; tab < LAND_CAST_COUNT; ++tab)
            if (input->click &&
                point_in(input->pointer_x, input->pointer_y,
                         24.0f + 108.0f * (float)tab, 30.0f, 104.0f, 18.0f))
                app->records_cast = tab;
        for (stamp = 0; stamp < LAND_STAMP_COUNT; ++stamp) {
            float sx = 30.0f + 36.0f * (float)(stamp % 6);
            float sy = 172.0f + 36.0f * (float)(stamp / 6);
            if ((input->pointer_moved || input->click) &&
                point_in(input->pointer_x, input->pointer_y, sx, sy,
                         32.0f, 32.0f))
                app->records_stamp = stamp;
        }
    }
    if (previous_cast != app->records_cast ||
        previous_stamp != app->records_stamp)
        play_cue(app, LAND_CUE_MENU_MOVE, 1.0f);
}

static void step_results(land_app *app, const land_input *input)
{
    int cursor = app->hover >= 0 ? app->hover : 0;
    bool retry = input->retry_pressed;
    bool proceed = false;
    app->results_ticks++;
    if (app->results_ticks < 20) return;
    {
        int dummy = 0;
        if (drive_menu(app, LAND_SCREEN_RESULTS, &dummy, input)) {
            if (input->click) retry = app->hover == 1;
            proceed = !retry;
        }
        (void)cursor;
    }
    if (input->cancel_pressed) proceed = true;
    if (!proceed && !retry) return;
    land_game_end_trial(&app->world);
    app->world.events = 0u;
    fx_clear(&app->fx);
    go_screen(app, LAND_SCREEN_PLAY);
    if (retry && app->world.player_recovery_ticks == 0)
        (void)land_game_start_trial(&app->world);
    play_cue(app, LAND_CUE_MENU_SELECT, 1.0f);
}

static void step_world(land_app *app, land_state *world, const land_input *in)
{
    land_state before;
    land_input input = *in;
    int move_x = input.move_x;
    int move_y = input.move_y;

    /* A cast-select overlay inside play: list rows answer the pointer. */
    if (world->mode == LAND_MODE_CAST_SELECT && input.pointer_valid) {
        float px = input.pointer_x;
        float py = input.pointer_y;
        if (px >= 40.0f && px < 300.0f && py >= 87.0f && py < 87.0f + 88.0f) {
            int row = (int)((py - 87.0f) / 22.0f);
            if (row >= 0 && row < LAND_CAST_COUNT &&
                (input.pointer_moved || input.click) &&
                world->cast_cursor != (land_cast)row) {
                world->cast_cursor = (land_cast)row;
                play_cast(app, (land_cast)row, LAND_AUDIO_UI_MOVE);
            }
            if (input.click) input.interact_pressed = true;
        }
    }

    if (world->mode == LAND_MODE_ROOM && (move_x != 0 || move_y != 0))
        app->walk_target = false;
    if (input.click && input.pointer_valid && world->mode == LAND_MODE_ROOM) {
        if (world->location == LAND_LOCATION_SOCIAL) {
            pointer_social(app, &input);
        } else if (world->location == LAND_LOCATION_TRAINING) {
            if (world->aiming)
                land_game_aim_at(world, input.pointer_x, input.pointer_y);
            input.attack_pressed = true;
        }
    } else if (input.click && world->mode == LAND_MODE_DIALOGUE) {
        input.interact_pressed = true;
    }
    if (input.right_click && world->location == LAND_LOCATION_TRAINING)
        input.aim_pressed = true;
    if (world->aiming && input.pointer_valid && input.pointer_moved)
        land_game_aim_at(world, input.pointer_x, input.pointer_y);
    walk_toward_target(app, &move_x, &move_y);

    if (input.cast_pressed) {
        land_mode previous = world->mode;
        if (world->location == LAND_LOCATION_TRAINING &&
            world->mode == LAND_MODE_ROOM) {
            if (world->aiming) land_game_set_aiming(world, false);
            land_game_cancel(world);
        }
        land_game_open_cast_select(world);
        if (world->mode != previous)
            play_cast(app, land_visible_cast(world), LAND_AUDIO_UI_CONFIRM);
    }
    if (input.menu_delta != 0 && world->mode == LAND_MODE_CAST_SELECT) {
        land_cast previous = world->cast_cursor;
        land_game_move_cast_cursor(world, input.menu_delta);
        if (world->cast_cursor != previous)
            play_cast(app, land_visible_cast(world), LAND_AUDIO_UI_MOVE);
    }
    if (input.menu_side != 0 && world->mode == LAND_MODE_CAST_SELECT) {
        land_cast previous = world->cast_cursor;
        land_game_move_cast_cursor(world, input.menu_side);
        if (world->cast_cursor != previous)
            play_cast(app, land_visible_cast(world), LAND_AUDIO_UI_MOVE);
    }
    if (input.cancel_pressed) {
        land_game_cancel(world);
    } else if (input.interact_pressed) {
        land_mode previous_mode = world->mode;
        land_cast sound_cast = land_visible_cast(world);
        bool was_confirmed = world->cast_confirmed;
        land_cast previous_cast = world->cast;
        if (land_game_interact(world)) {
            if (previous_mode == LAND_MODE_CAST_SELECT) {
                play_cast(app, sound_cast, LAND_AUDIO_UI_CONFIRM);
                if (!was_confirmed || previous_cast != world->cast) {
                    app->progress.last_cast = (int)world->cast;
                    land_progress_apply_to_world(&app->progress, world);
                    mark_dirty(app);
                }
                app->fade_ticks = FADE_TICKS;
            } else if (world->trial_phase != LAND_TRIAL_COUNTDOWN) {
                play_cast(app, sound_cast, LAND_AUDIO_DIALOGUE);
            }
        }
    }
    if (input.aim_pressed) {
        bool previous = world->aiming;
        land_game_set_aiming(world, !world->aiming);
        if (world->aiming && input.pointer_valid &&
            world->location == LAND_LOCATION_TRAINING)
            land_game_aim_at(world, input.pointer_x, input.pointer_y);
        if (world->aiming != previous)
            play_cast(app, world->cast, LAND_AUDIO_UI_CONFIRM);
    }
    if (input.reload_pressed && land_game_reload(world))
        play_cast(app, world->cast, LAND_AUDIO_RELOAD);
    if (input.attack_pressed && land_game_attack(world))
        play_cast(app, world->cast,
                  ranged(world->attack) ? LAND_AUDIO_RANGED_ATTACK :
                                          LAND_AUDIO_MELEE_ATTACK);
    before = *world;
    land_game_update(world, move_x, move_y, LAND_TICK_SECONDS);
    apply_text_speed(app, world);
    world_sounds(app, &before, world);
    present_events(app, &before, world);
}

static void step_play(land_app *app, const land_input *input)
{
    land_state *world = &app->world;
    land_input merged = *input;
    app->music = world->location == LAND_LOCATION_TRAINING &&
                 land_trial_active(world) ? LAND_MUSIC_TRIAL :
                 (world->location == LAND_LOCATION_CONSERVATORY ?
                  LAND_MUSIC_NONE : LAND_MUSIC_HUB);
    if (world->location == LAND_LOCATION_CONSERVATORY) {
        /* The plant owns the keys in there; main routes them. Land still
         * steps its clock so leaving restores the room cleanly. */
        land_state before = *world;
        if (input->pause_pressed) {
            land_app_open_pause(app);
            return;
        }
        if (input->cancel_pressed) land_game_cancel(world);
        land_game_update(world, 0, 0, LAND_TICK_SECONDS);
        present_events(app, &before, world);
        return;
    }
    if ((input->pause_pressed || input->help_pressed) &&
        world->mode != LAND_MODE_CAST_SELECT) {
        if (input->help_pressed) open_sub(app, LAND_SCREEN_HELP,
                                          LAND_SCREEN_PLAY);
        else land_app_open_pause(app);
        return;
    }
    /* Escape opens the menu unless it has something nearer to close. */
    if (input->cancel_pressed && world->mode == LAND_MODE_ROOM &&
        !world->aiming) {
        land_app_open_pause(app);
        return;
    }
    if (world->mode == LAND_MODE_CAST_SELECT && !world->cast_confirmed &&
        input->cancel_pressed) {
        quit_to_title(app);
        return;
    }
    if (app->hitstop_ticks > 0) {
        app->hitstop_ticks--;
        land_input_merge(&app->held, input);
        return;
    }
    land_input_merge(&app->held, &merged);
    merged = app->held;
    land_input_clear_edges(&app->held);
    step_world(app, world, &merged);
    if (app->results_delay > 0 && --app->results_delay == 0 &&
        app->screen == LAND_SCREEN_PLAY)
        open_results(app);
}

/* ------------------------------------------------------------- attract */

void land_app_start_attract(land_app *app)
{
    if (!app) return;
    app->attract = true;
    app->attract_cast = (app->attract_cast + 1) % LAND_CAST_COUNT;
    app->attract_stage = LAND_ATTRACT_ARRIVE;
    app->attract_ticks = 0;
    land_game_init(&app->demo);
    app->demo.cast_cursor = (land_cast)app->attract_cast;
    app->demo.rng = UINT32_C(0x5eed) + (uint32_t)app->attract_cast;
    (void)land_game_confirm_cast(&app->demo);
    app->demo.events = 0u;
    app->demo.toast_ticks = 0;
    fx_clear(&app->fx);
    app->fade_ticks = FADE_TICKS;
}

static void attract_next_cast(land_app *app)
{
    land_app_start_attract(app);
    /* After a full tour the demo hands back to the title. */
    if (app->attract_cast == 0) {
        app->attract = false;
        app->idle_ticks = 0;
    }
}

static void step_attract(land_app *app)
{
    land_state *demo = &app->demo;
    land_state before;
    land_pilot_command command;
    float ally_x;
    float ally_y;
    (void)memset(&command, 0, sizeof command);
    app->attract_ticks++;
    land_actor_position(LAND_ACTOR_ALLY_2, &ally_x, &ally_y);
    switch (app->attract_stage) {
    case LAND_ATTRACT_ARRIVE:
        if (demo->nearest_actor == LAND_ACTOR_ALLY_2 &&
            app->attract_ticks > 50) {
            (void)land_game_interact(demo);
            app->attract_stage = LAND_ATTRACT_TALK;
            app->attract_ticks = 0;
        } else if (app->attract_ticks > 30) {
            float dx = ally_x - demo->player_x;
            float dy = ally_y + 34.0f - demo->player_y;
            if (fabsf(dx) > 3.0f) command.move_x = dx > 0.0f ? 1 : -1;
            else if (fabsf(dy) > 3.0f) command.move_y = dy > 0.0f ? 1 : -1;
        }
        break;
    case LAND_ATTRACT_TALK:
        if (app->attract_ticks % 110 == 0) (void)land_game_interact(demo);
        if (app->attract_ticks > 400 || demo->mode == LAND_MODE_ROOM) {
            if (demo->mode == LAND_MODE_DIALOGUE) land_game_cancel(demo);
            demo->toast_ticks = 0;
            app->attract_stage = LAND_ATTRACT_WALK_OUT;
            app->attract_ticks = 0;
        }
        break;
    case LAND_ATTRACT_WALK_OUT:
        if (demo->player_y < 226.0f) command.move_y = 1;
        else command.move_x = 1;
        if (demo->location == LAND_LOCATION_TRAINING) {
            app->attract_stage = LAND_ATTRACT_FIGHT;
            app->attract_ticks = 0;
            (void)land_game_start_trial(demo);
        }
        break;
    case LAND_ATTRACT_FIGHT:
        land_pilot_fight(demo, &command);
        if (app->attract_ticks > 60 * 22 ||
            demo->trial_phase == LAND_TRIAL_CLEARED ||
            demo->trial_phase == LAND_TRIAL_FAILED) {
            if (app->attract_ticks > 60 * 22 ||
                demo->trial_phase_ticks > 90 ||
                demo->trial_phase == LAND_TRIAL_FAILED) {
                app->attract_stage = LAND_ATTRACT_DONE;
                app->attract_ticks = 0;
            }
        }
        break;
    case LAND_ATTRACT_DONE:
    default:
        if (app->attract_ticks > 30) attract_next_cast(app);
        return;
    }
    before = *demo;
    land_pilot_apply(demo, &command);
    demo->toast_ticks = 0;
    present_events(app, &before, demo);
}

/* --------------------------------------------------------------- entry */

void land_app_init(land_app *app, const char *data_root)
{
    char path[PATH_MAX + 32];
    if (!app) return;
    (void)memset(app, 0, sizeof *app);
    land_progress_defaults(&app->progress);
    if (data_root && data_root[0] != '\0' &&
        strlen(data_root) < sizeof app->data_root) {
        (void)snprintf(app->data_root, sizeof app->data_root, "%s",
                       data_root);
        app->save_enabled = true;
        if (land_progress_path(data_root, path, sizeof path))
            (void)land_progress_load(&app->progress, path);
    }
    land_game_init(&app->world);
    land_progress_apply_to_world(&app->progress, &app->world);
    app->world.cast_cursor = (land_cast)app->progress.last_cast;
    land_game_init(&app->demo);
    app->screen = LAND_SCREEN_TITLE;
    app->back_screen = LAND_SCREEN_TITLE;
    app->hover = -1;
    app->attract_cast = LAND_CAST_COUNT - 1;
    app->walk_target_actor = -1;
    app->fx.rng = UINT32_C(0x1a2b3c4d);
    app->fade_ticks = FADE_TICKS * 2;
    app->music = LAND_MUSIC_TITLE;
}

void land_app_step(land_app *app, const land_input *input)
{
    static const land_input none;
    if (!app) return;
    if (!input) input = &none;
    app->ticks++;
    app->screen_ticks++;
    if (app->fade_ticks > 0) app->fade_ticks--;
    if (app->stamp_queue_count > 0) {
        if (app->stamp_ticks == 0) play_cue(app, LAND_CUE_STAMP, 1.0f);
        if (++app->stamp_ticks >= STAMP_TOAST_TICKS) {
            int index;
            for (index = 1; index < app->stamp_queue_count; ++index)
                app->stamp_queue[index - 1] = app->stamp_queue[index];
            app->stamp_queue_count--;
            app->stamp_ticks = 0;
        }
    }
    switch (app->screen) {
    case LAND_SCREEN_TITLE:
        step_title(app, input);
        if (app->attract && app->screen == LAND_SCREEN_TITLE) step_attract(app);
        break;
    case LAND_SCREEN_PLAY:
        step_play(app, input);
        if (++app->play_tick_accumulator >= LAND_SIMULATION_HZ) {
            app->play_tick_accumulator = 0;
            app->progress.play_seconds++;
        }
        break;
    case LAND_SCREEN_PAUSE:
        step_pause(app, input);
        break;
    case LAND_SCREEN_SETTINGS:
        step_settings(app, input);
        break;
    case LAND_SCREEN_HELP:
        step_help(app, input);
        break;
    case LAND_SCREEN_RECORDS:
        step_records(app, input);
        break;
    case LAND_SCREEN_RESULTS:
        step_results(app, input);
        break;
    case LAND_SCREEN_COUNT:
    default:
        app->screen = LAND_SCREEN_TITLE;
        break;
    }
    if (!app->progress.settings.screen_shake) app->fx.shake = 0.0f;
    fx_update(&app->fx);
    if (app->save_cooldown > 0) app->save_cooldown--;
    else if (app->dirty && app->screen != LAND_SCREEN_SETTINGS)
        (void)land_app_flush(app);
}
