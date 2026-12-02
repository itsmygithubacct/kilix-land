/*
 * The demo pilot: a small, deterministic player that drives the same
 * land_state inputs a person does. The title screen's attract mode uses it,
 * and the trial tests use it to prove each cast's trial can be cleared and
 * to measure par times. It reads only public world state.
 */
#include "kilix_land.h"

#include <math.h>
#include <string.h>

static int sign_of(float value, float dead_zone)
{
    if (value > dead_zone) return 1;
    if (value < -dead_zone) return -1;
    return 0;
}

static bool incoming_attack(const land_state *game)
{
    return game->enemy_action == LAND_ENEMY_ACTION_ATTACK &&
           !game->enemy_attack_landed &&
           game->enemy_attack_ticks - game->enemy_attack_impact_ticks <= 22;
}

/* Out of an attack's footprint: ranged shots lock a spot, melee lunges
 * reach about 108 logical pixels in front of the opponent. */
static void dodge(const land_state *game, land_pilot_command *command)
{
    if (game->enemy_attack_ranged) {
        float dy = game->player_y - 34.0f - game->enemy_attack_target_y;
        float dx = game->player_x - game->enemy_attack_target_x;
        if (fabsf(dx) > 34.0f || fabsf(dy) > 42.0f) return;
        if (fabsf(dx) <= 30.0f + 6.0f && game->player_x > 60.0f)
            command->move_x = -1;
        else
            command->move_y = game->player_y < 216.0f ? 1 : -1;
    } else {
        command->move_x = -1;
    }
}

static void approach(const land_state *game, float target_x, float target_y,
                     land_pilot_command *command)
{
    int x = sign_of(target_x - game->player_x, 4.0f);
    int y = sign_of(target_y - game->player_y, 4.0f);
    if (x != 0) command->move_x = x;
    else command->move_y = y;
}

static bool melee_reach(const land_state *game, float reach)
{
    return fabsf(game->enemy_x - game->player_x) <= reach &&
           fabsf(game->enemy_y - game->player_y) <= 40.0f;
}

void land_pilot_fight(const land_state *game, land_pilot_command *command)
{
    bool want_aim = false;
    if (!command) return;
    (void)memset(command, 0, sizeof *command);
    if (!game || game->location != LAND_LOCATION_TRAINING ||
        game->mode != LAND_MODE_ROOM || game->player_recovery_ticks > 0 ||
        game->trial_phase == LAND_TRIAL_COUNTDOWN ||
        game->trial_phase == LAND_TRIAL_CLEARED)
        return;
    if (game->enemy_hp <= 0 || game->enemy_respawn_ticks > 0) {
        if (game->aiming) command->aim = true;
        approach(game, 110.0f, 226.0f, command);
        return;
    }
    if (incoming_attack(game)) {
        if (game->aiming) {
            command->aim = true;
            return;
        }
        dodge(game, command);
        if (command->move_x != 0 || command->move_y != 0) return;
    }

    if (game->cast == LAND_CAST_LEGEND) {
        want_aim = game->player_hp == game->player_max_hp &&
                   game->kilix_rifle_charge > 0;
    } else if (game->cast == LAND_CAST_CHUMRUNNER) {
        if (game->rook_magazine <= 0 && game->rook_reserve_ammo > 0 &&
            game->rook_reload_ticks == 0 && game->attack_ticks == 0) {
            if (game->aiming) command->aim = true;
            else command->reload = true;
            return;
        }
        want_aim = game->rook_magazine > 0;
    }

    if (want_aim) {
        float target_x = land_enemy_target_x(game);
        float target_y = land_enemy_target_y(game);
        if (game->cast == LAND_CAST_CHUMRUNNER &&
            land_rook_range(game) > 3) {
            /* Close in before raising the pistol: hit chance falls off. */
            if (game->aiming) {
                command->aim = true;
                return;
            }
            approach(game, game->enemy_x - 120.0f, game->enemy_y, command);
            return;
        }
        if (!game->aiming) {
            command->aim = true;
            return;
        }
        if (land_game_target_locked(game) &&
            fabsf(game->aim_x - target_x) < 10.0f &&
            fabsf(game->aim_y - target_y) < 10.0f) {
            command->attack = true;
            return;
        }
        command->move_x = sign_of(target_x - game->aim_x, 2.0f);
        command->move_y = sign_of(target_y - game->aim_y, 2.0f);
        return;
    }
    if (game->aiming) {
        command->aim = true;
        return;
    }
    {
        float reach = game->cast == LAND_CAST_CHUMRUNNER ? 50.0f : 84.0f;
        if (melee_reach(game, reach)) {
            if (game->cast == LAND_CAST_PLEB_BOUND &&
                land_pip_timing_grade(game) < 2)
                return;
            command->attack = true;
            return;
        }
        approach(game, game->enemy_x -
                 (game->cast == LAND_CAST_CHUMRUNNER ? 40.0f : 70.0f),
                 game->enemy_y, command);
    }
}

void land_pilot_apply(land_state *game, const land_pilot_command *command)
{
    if (!game || !command) return;
    if (command->reload) (void)land_game_reload(game);
    if (command->aim) land_game_set_aiming(game, !game->aiming);
    if (command->attack) (void)land_game_attack(game);
    land_game_update(game, command->move_x, command->move_y,
                     LAND_TICK_SECONDS);
}
