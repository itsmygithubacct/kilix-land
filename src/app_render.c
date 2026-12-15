#include "app.h"
#include "conservatory.h"
#include "kilix_ui.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define INK UINT32_C(0xf8ead0)
#define MUTED UINT32_C(0xb8b2a6)
#define DIM UINT32_C(0x77736c)
#define PANEL UINT32_C(0x0b1020)
#define PANEL_LIGHT UINT32_C(0x18233a)
#define SHADE UINT32_C(0x02040a)
#define GOLD UINT32_C(0xf0c36b)
#define BRIGHT_GOLD UINT32_C(0xffd75e)
#define GOOD UINT32_C(0x8dffb0)
#define BAD UINT32_C(0xff7a6b)
#define COOL UINT32_C(0x8de8ff)

/* The four crews' signature colours, in cast order. */
static const uint32_t CAST_COLORS[LAND_CAST_COUNT] = {
    UINT32_C(0xffa33c), UINT32_C(0x55d6d0),
    UINT32_C(0x9ee27a), UINT32_C(0xffc15c)
};
static const char *const CAST_TITLES[LAND_CAST_COUNT] = {
    "LEGEND OF KILIX", "CHUMRUNNER", "KILIX FANTASY", "PLEB BOUND"
};
static const char *const HERO_NAMES[LAND_CAST_COUNT] = {
    "KILIX", "ROOK", "ARDEN", "PIP"
};

typedef struct draw_context {
    ki_td_soft_renderer *renderer;
    ki_td_view view;
    const land_app *app;
    const land_graphics *graphics;
} draw_context;

static void fill(const draw_context *d, float x, float y, float w, float h,
                 uint32_t color, float alpha)
{
    ki_td_soft_fill_rect(d->renderer, &d->view, x, y, w, h, color, alpha);
}

static void text(const draw_context *d, float x, float y, const char *s,
                 uint32_t color, int size)
{
    land_render_text(d->renderer, &d->view, x, y, s, color, size);
}

static float text_width(const draw_context *d, const char *s, int size)
{
    return (float)land_render_text_width(&d->view, s, size);
}

static void text_center(const draw_context *d, float cx, float y,
                        const char *s, uint32_t color, int size)
{
    text(d, cx - text_width(d, s, size) * 0.5f, y, s, color, size);
}

static void text_right(const draw_context *d, float right, float y,
                       const char *s, uint32_t color, int size)
{
    text(d, right - text_width(d, s, size), y, s, color, size);
}

/* A framed card: drop shade, body, hairline frame and an accent bar. */
static void panel(const draw_context *d, float x, float y, float w, float h,
                  uint32_t accent, float alpha)
{
    fill(d, x - 3.0f, y - 3.0f, w + 6.0f, h + 6.0f, SHADE, 0.55f * alpha);
    fill(d, x, y, w, h, PANEL, 0.94f * alpha);
    fill(d, x, y, w, 1.0f, PANEL_LIGHT, alpha);
    fill(d, x, y + h - 1.0f, w, 1.0f, PANEL_LIGHT, alpha);
    fill(d, x, y, 1.0f, h, PANEL_LIGHT, alpha);
    fill(d, x + w - 1.0f, y, 1.0f, h, PANEL_LIGHT, alpha);
    fill(d, x, y, w, 3.0f, accent, alpha);
}

static void dim_screen(const draw_context *d, float alpha)
{
    fill(d, 0.0f, 0.0f, (float)LAND_LOGICAL_WIDTH,
         (float)LAND_LOGICAL_HEIGHT, SHADE, alpha);
}

/* A soft halo: stacked discs, faint at the rim and warmer at the core. */
static void glow(const draw_context *d, float x, float y, float radius,
                 uint32_t color, float alpha)
{
    int ring;
    for (ring = 0; ring < 6; ++ring) {
        float t = (float)ring / 6.0f;
        ki_td_soft_fill_circle(d->renderer, &d->view, x, y,
                               radius * (1.0f - t * 0.8f), color,
                               alpha / 6.0f);
    }
}

static float pulse(const land_app *app, float period)
{
    return 0.5f + 0.5f * sinf((float)app->ticks * 6.2831853f / period);
}

static void draw_icon(const draw_context *d, land_graphic graphic, int column,
                      float x, float y, int size, float alpha)
{
    ki_td_rgba8 cell;
    if (land_graphics_cell(d->graphics, graphic, column, 0, &cell))
        ki_td_soft_rgba_resized(d->renderer, &d->view, x, y, &cell, size,
                                size, alpha);
}

static void draw_icon_tinted(const draw_context *d, land_graphic graphic,
                             int column, float x, float y, int size,
                             uint32_t tint, float alpha)
{
    ki_td_rgba8 cell;
    if (land_graphics_cell(d->graphics, graphic, column, 0, &cell))
        ki_td_soft_rgba_tinted(d->renderer, &d->view, x, y, &cell, size,
                               size, tint, alpha);
}

/* -------------------------------------------------------------- the menu */

static void draw_menu_rows(const draw_context *d, land_screen screen,
                           int cursor, uint32_t accent)
{
    const land_app *app = d->app;
    int count = land_app_menu_count(app, screen);
    int index;
    for (index = 0; index < count; ++index) {
        char buffer[48];
        float x, y, w, h;
        bool selected = index == cursor;
        const char *label = land_app_menu_label(app, screen, index, buffer,
                                                sizeof buffer);
        if (!land_app_menu_rect(app, screen, index, &x, &y, &w, &h))
            continue;
        if (selected) {
            float glow = 0.18f + 0.10f * pulse(app, 70.0f);
            fill(d, x, y, w, h, accent, glow);
            fill(d, x, y, 3.0f, h, accent, 1.0f);
            text(d, x + 4.0f + 2.0f * pulse(app, 40.0f), y, ">", accent, 1);
        } else if (index == app->hover) {
            fill(d, x, y, w, h, PANEL_LIGHT, 0.6f);
        }
        text(d, x + 16.0f, y, label, selected ? INK : MUTED, 1);
    }
}

/* ------------------------------------------------------------ the title */

static void draw_logo(const draw_context *d, float cx, float y)
{
    const land_app *app = d->app;
    static const char *const LETTERS = "KILIX LAND";
    float advance = text_width(d, "K", 3);
    float x = cx - advance * 10.0f * 0.5f + 18.0f;
    size_t index;
    ki_td_rgba8 emblem;
    float bob = sinf((float)app->ticks * 0.035f) * 1.5f;
    if (land_graphics_image(d->graphics, LAND_GRAPHIC_EMBLEM, &emblem)) {
        glow(d, x - 26.0f, y + 23.0f + bob, 34.0f + 3.0f * pulse(app, 120.0f),
             BRIGHT_GOLD, 0.55f);
        ki_td_soft_rgba_resized(d->renderer, &d->view, x - 52.0f,
                                y - 3.0f + bob, &emblem, 52, 52, 1.0f);
    }
    /* One letter at a time so each can carry its crew's colour as a glow
     * and the word can ripple. */
    for (index = 0; LETTERS[index] != '\0'; ++index) {
        char letter[2] = {LETTERS[index], '\0'};
        float wave = sinf((float)app->ticks * 0.06f - (float)index * 0.55f);
        float lx = x + advance * (float)index;
        float ly = y + wave * 1.2f;
        uint32_t glow = CAST_COLORS[(index / 3) % LAND_CAST_COUNT];
        if (letter[0] == ' ') continue;
        text(d, lx + 1.0f, ly + 2.0f, letter, SHADE, 3);
        text(d, lx - 1.0f, ly, letter, glow, 3);
        text(d, lx, ly, letter, INK, 3);
    }
    text_center(d, cx, y + 52.0f, "FOUR CREWS  /  ONE PLAZA", GOLD, 1);
}

/* The tallest a hero may stand in the line-up, in logical pixels: about the
 * height Kilix, Rook and Pip reach from their own sheets. Arden's 16x24 cell
 * lands on 3x (72) here instead of the 4x (96) the room uses. */
#define TITLE_HERO_MAX_HEIGHT 76

static void draw_title_heroes(const draw_context *d)
{
    static const float X[LAND_CAST_COUNT] = {58.0f, 120.0f, 360.0f, 422.0f};
    const land_app *app = d->app;
    int cast;
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast) {
        land_state pose;
        int cycle = (int)((app->ticks / 150u + (uint64_t)cast) % 4u);
        land_game_init(&pose);
        pose.cast_cursor = (land_cast)cast;
        (void)land_game_confirm_cast(&pose);
        pose.player_x = X[cast];
        pose.player_y = 232.0f;
        pose.simulation_tick = app->ticks + (uint64_t)cast * 37u;
        /* They idle facing the viewer, glance toward the centre, and now
         * and then mark time on the spot. */
        pose.facing = cycle == 1 ? (cast < 2 ? LAND_FACING_RIGHT :
                                               LAND_FACING_LEFT) :
                      LAND_FACING_DOWN;
        pose.player_moving = cycle == 3;
        land_render_title_hero(d->renderer, &d->view, &pose, d->graphics,
                               TITLE_HERO_MAX_HEIGHT);
        text_center(d, X[cast], 236.0f, HERO_NAMES[cast], CAST_COLORS[cast],
                    1);
    }
}

static void draw_motes(const draw_context *d, uint32_t color, int count,
                       float alpha)
{
    const land_app *app = d->app;
    int index;
    for (index = 0; index < count; ++index) {
        uint32_t seed = (uint32_t)index * UINT32_C(2654435761);
        float speed = 0.06f + (float)(seed % 7u) * 0.018f;
        float x = (float)(seed % 480u) +
                  sinf((float)app->ticks * 0.013f + (float)index) * 8.0f;
        float y = 270.0f - fmodf((float)app->ticks * speed +
                                 (float)((seed >> 8) % 270u), 280.0f);
        float twinkle = 0.5f + 0.5f * sinf((float)app->ticks * 0.08f +
                                            (float)index * 1.7f);
        ki_td_soft_fill_circle(d->renderer, &d->view, x, y,
                               0.6f + (float)(seed % 3u) * 0.35f, color,
                               alpha * twinkle);
    }
}

static void draw_title_backdrop(const draw_context *d)
{
    ki_td_rgba8 title;
    ki_td_soft_clear(d->renderer, UINT32_C(0x05070d));
    if (land_graphics_image(d->graphics, LAND_GRAPHIC_TITLE, &title))
        ki_td_soft_rgba_backdrop(d->renderer, &d->view, &title, 1.0f);
    /* Darken the sky behind the logo and the floor behind the menu. */
    fill(d, 0.0f, 0.0f, 480.0f, 110.0f, SHADE, 0.30f);
    draw_motes(d, UINT32_C(0xffe7a8), 36, 0.65f);
}

static void draw_title(const draw_context *d)
{
    const land_app *app = d->app;
    char line[64];
    draw_title_backdrop(d);
    draw_title_heroes(d);
    draw_logo(d, 240.0f, 22.0f);
    panel(d, 160.0f, 112.0f, 160.0f,
          8.0f + 18.0f * (float)land_app_menu_count(app, LAND_SCREEN_TITLE),
          GOLD, 0.92f);
    draw_menu_rows(d, LAND_SCREEN_TITLE, app->title_cursor, GOLD);
    (void)snprintf(line, sizeof line, "STAMPS %d/%d",
                   land_progress_stamp_count(&app->progress),
                   LAND_STAMP_COUNT);
    fill(d, 0.0f, 252.0f, 480.0f, 18.0f, SHADE, 0.70f);
    text(d, 8.0f, 253.0f, line, MUTED, 1);
    text_right(d, 472.0f, 253.0f, "ARROWS + ENTER  /  MOUSE  /  PAD", DIM, 1);
}

static void draw_attract_overlay(const draw_context *d)
{
    const land_app *app = d->app;
    ki_td_rgba8 emblem;
    float blink = pulse(app, 90.0f);
    fill(d, 0.0f, 0.0f, 480.0f, 30.0f, SHADE, 0.78f);
    if (land_graphics_image(d->graphics, LAND_GRAPHIC_EMBLEM, &emblem))
        ki_td_soft_rgba_resized(d->renderer, &d->view, 6.0f, 2.0f, &emblem,
                                26, 26, 1.0f);
    text(d, 38.0f, 7.0f, "KILIX LAND", INK, 1);
    text(d, 132.0f, 7.0f, CAST_TITLES[app->attract_cast],
         CAST_COLORS[app->attract_cast], 1);
    text_right(d, 472.0f, 7.0f, "PRESS ANY KEY",
               blink > 0.5f ? BRIGHT_GOLD : INK, 1);
}

/* ------------------------------------------------------- play overlays */

static void draw_particles(const draw_context *d, float ox, float oy)
{
    const land_fx *fx = &d->app->fx;
    int index;
    for (index = 0; index < LAND_PARTICLES; ++index) {
        const land_particle *p = &fx->particles[index];
        float life;
        if (p->life <= 0) continue;
        life = (float)p->life / (float)p->max_life;
        switch (p->kind) {
        case 2: {
            float radius = p->size * (1.4f - life);
            int step;
            for (step = 0; step < 24; ++step) {
                float angle = (float)step * 6.2831853f / 24.0f;
                ki_td_soft_fill_circle(d->renderer, &d->view,
                                       p->x + ox + cosf(angle) * radius,
                                       p->y + oy + sinf(angle) * radius,
                                       1.1f, p->color, life * 0.9f);
            }
            break;
        }
        case 3:
            ki_td_soft_line(d->renderer, &d->view, p->x + ox - p->size,
                            p->y + oy, p->x + ox + p->size, p->y + oy, 1.0f,
                            p->color, life);
            ki_td_soft_line(d->renderer, &d->view, p->x + ox,
                            p->y + oy - p->size, p->x + ox,
                            p->y + oy + p->size, 1.0f, p->color, life);
            break;
        case 1:
            ki_td_soft_fill_circle(d->renderer, &d->view, p->x + ox,
                                   p->y + oy, p->size * (1.5f - life * 0.5f),
                                   p->color, life * 0.45f);
            break;
        default:
            ki_td_soft_fill_circle(d->renderer, &d->view, p->x + ox,
                                   p->y + oy, p->size * (0.5f + life * 0.5f),
                                   p->color, life);
            break;
        }
    }
}

static void draw_popups(const draw_context *d)
{
    const land_fx *fx = &d->app->fx;
    int index;
    for (index = 0; index < LAND_POPUPS; ++index) {
        const land_popup *popup = &fx->popups[index];
        float life;
        float rise;
        if (popup->ticks <= 0) continue;
        life = (float)popup->ticks / (float)popup->max_ticks;
        rise = popup->ticks > popup->max_ticks - 6 ?
               (float)(popup->max_ticks - popup->ticks) / 6.0f : 1.0f;
        if (life < 0.25f && (popup->ticks & 2) != 0) continue;
        text_center(d, popup->x, popup->y - 4.0f * rise, popup->text,
                    popup->color, popup->size);
    }
}

static void draw_banner(const draw_context *d)
{
    const land_fx *fx = &d->app->fx;
    float t;
    float slide;
    float width;
    if (fx->banner_ticks <= 0 || fx->banner_max <= 0) return;
    t = 1.0f - (float)fx->banner_ticks / (float)fx->banner_max;
    slide = t < 0.12f ? (0.12f - t) / 0.12f :
            (t > 0.88f ? (t - 0.88f) / 0.12f : 0.0f);
    width = 480.0f * (1.0f - slide);
    {
        float height = fx->banner_sub[0] != '\0' ? 52.0f : 36.0f;
        float top = 110.0f;
        fill(d, 240.0f - width * 0.5f, top, width, height, SHADE, 0.72f);
        fill(d, 240.0f - width * 0.5f, top, width, 2.0f, fx->banner_color,
             0.9f);
        fill(d, 240.0f - width * 0.5f, top + height - 2.0f, width, 2.0f,
             fx->banner_color, 0.9f);
        if (slide < 0.5f) {
            text_center(d, 240.0f, top + 2.0f, fx->banner, fx->banner_color,
                        2);
            if (fx->banner_sub[0] != '\0')
                text_center(d, 240.0f, top + 32.0f, fx->banner_sub, INK, 1);
        }
    }
}

static void format_clock(char *out, size_t size, int seconds)
{
    (void)snprintf(out, size, "%d:%02d", seconds / 60, seconds % 60);
}

static void draw_trial_hud(const draw_context *d, const land_state *world)
{
    char line[48];
    char clock[16];
    char par[16];
    int round;
    int seconds = world->trial_ticks / LAND_SIMULATION_HZ;
    int par_seconds = land_trial_par_seconds(world->cast);
    int multiplier = land_trial_combo_multiplier_tenths(world->combo);
    if (!land_trial_active(world) ||
        world->location != LAND_LOCATION_TRAINING)
        return;
    /* One strip in the header: rounds, score, chain, clock against par. */
    fill(d, 196.0f, 7.0f, 276.0f, 21.0f, UINT32_C(0x070b14), 0.84f);
    fill(d, 196.0f, 7.0f, 3.0f, 21.0f, BRIGHT_GOLD, 1.0f);
    for (round = 0; round < LAND_TRIAL_ROUNDS; ++round) {
        float x = 210.0f + 11.0f * (float)round;
        bool done = round < world->trial_round;
        bool current = round == world->trial_round &&
                       world->trial_phase != LAND_TRIAL_CLEARED;
        uint32_t color = round == LAND_TRIAL_ROUNDS - 1 ? BRIGHT_GOLD : INK;
        if (current) glow(d, x, 17.5f, 7.0f, color, 0.5f);
        ki_td_soft_fill_circle(d->renderer, &d->view, x, 17.5f,
                               current ? 3.5f : 2.6f, done ? GOOD : color,
                               done || current ? 1.0f : 0.30f);
    }
    (void)snprintf(line, sizeof line, "%d", world->trial_score);
    text(d, 266.0f, 9.0f, line, INK, 1);
    if (world->combo >= 2) {
        (void)snprintf(line, sizeof line, "x%d.%d", multiplier / 10,
                       multiplier % 10);
        text(d, 322.0f, 9.0f, line, COOL, 1);
    }
    format_clock(clock, sizeof clock, seconds);
    format_clock(par, sizeof par, par_seconds);
    (void)snprintf(line, sizeof line, "%s/%s", clock, par);
    text_right(d, 466.0f, 9.0f, line,
               seconds > par_seconds ? BAD :
               (seconds * 4 > par_seconds * 3 ? GOLD : MUTED), 1);
}

static void draw_low_health(const draw_context *d, const land_state *world)
{
    float danger;
    float edge;
    if (world->location != LAND_LOCATION_TRAINING || world->player_hp <= 0 ||
        world->player_max_hp <= 0 ||
        world->player_hp * 4 > world->player_max_hp)
        return;
    danger = 0.10f + 0.10f * pulse(d->app, 50.0f);
    for (edge = 0.0f; edge < 4.0f; edge += 1.0f) {
        float inset = edge * 5.0f;
        float alpha = danger * (1.0f - edge * 0.22f);
        fill(d, 0.0f, inset, 480.0f, 5.0f, BAD, alpha);
        fill(d, 0.0f, 265.0f - inset, 480.0f, 5.0f, BAD, alpha);
        fill(d, inset, 0.0f, 5.0f, 270.0f, BAD, alpha);
        fill(d, 475.0f - inset, 0.0f, 5.0f, 270.0f, BAD, alpha);
    }
}

static void draw_stamp_toast(const draw_context *d)
{
    const land_app *app = d->app;
    land_stamp stamp;
    float t;
    float y;
    if (app->stamp_queue_count <= 0) return;
    stamp = (land_stamp)app->stamp_queue[0];
    t = (float)app->stamp_ticks;
    y = t < 14.0f ? -44.0f + 3.4f * t :
        (t > 180.0f ? 4.0f - (t - 180.0f) * 2.4f : 4.0f);
    panel(d, 128.0f, y, 224.0f, 40.0f, BRIGHT_GOLD, 0.96f);
    draw_icon(d, LAND_GRAPHIC_STAMPS, (int)stamp, 134.0f, y + 5.0f, 32, 1.0f);
    text(d, 172.0f, y + 5.0f, "STAMP EARNED", BRIGHT_GOLD, 1);
    text(d, 172.0f, y + 21.0f, land_stamp_name(stamp), INK, 1);
}

/* -------------------------------------------------------------- screens */

static void draw_pause(const draw_context *d)
{
    const land_app *app = d->app;
    const land_state *world = &app->world;
    int count = land_app_menu_count(app, LAND_SCREEN_PAUSE);
    uint32_t accent = land_actor_color(world, LAND_ACTOR_HERO);
    char line[64];
    dim_screen(d, 0.55f);
    panel(d, 134.0f, 30.0f, 212.0f, 62.0f + 18.0f * (float)count, accent,
          1.0f);
    text_center(d, 240.0f, 38.0f, "PAUSED", INK, 1);
    if (world->location == LAND_LOCATION_CONSERVATORY)
        (void)snprintf(line, sizeof line, "CONSERVATORY");
    else
        (void)snprintf(line, sizeof line, "%s / %s",
                       land_cast_room_name(world->cast),
                       land_difficulty_name(world->difficulty));
    fill(d, 150.0f, 56.0f, 180.0f, 1.0f, PANEL_LIGHT, 1.0f);
    draw_menu_rows(d, LAND_SCREEN_PAUSE, app->pause_cursor, accent);
    fill(d, 150.0f, 65.0f + 18.0f * (float)count, 180.0f, 1.0f,
         PANEL_LIGHT, 1.0f);
    text_center(d, 240.0f, 71.0f + 18.0f * (float)count, line, DIM, 1);
}

static void draw_settings(const draw_context *d)
{
    const land_app *app = d->app;
    int row;
    panel(d, 60.0f, 22.0f, 360.0f, 228.0f, GOLD, 1.0f);
    text(d, 72.0f, 30.0f, "SETTINGS", INK, 1);
    text_right(d, 408.0f, 30.0f, "LEFT/RIGHT CHANGE", DIM, 1);
    for (row = 0; row < LAND_SETTING_COUNT; ++row) {
        char value_buffer[24];
        float x, y, w, h;
        bool selected = row == app->settings_cursor;
        const char *value = land_app_setting_value(app, row, value_buffer,
                                                   sizeof value_buffer);
        char label_buffer[8];
        const char *label = land_app_menu_label(
            app, LAND_SCREEN_SETTINGS, row, label_buffer,
            sizeof label_buffer);
        if (!land_app_menu_rect(app, LAND_SCREEN_SETTINGS, row, &x, &y, &w,
                                &h))
            continue;
        if (selected) {
            fill(d, x, y, w, h, GOLD, 0.16f + 0.08f * pulse(app, 70.0f));
            fill(d, x, y, 3.0f, h, GOLD, 1.0f);
        } else if (row == app->hover) {
            fill(d, x, y, w, h, PANEL_LIGHT, 0.6f);
        }
        text(d, x + 10.0f, y, label, selected ? INK : MUTED, 1);
        if (value[0] != '\0') {
            int volume = -1;
            if (row >= 1 && row <= 3) {
                volume = row == 1 ? app->progress.settings.master_volume :
                         row == 2 ? app->progress.settings.music_volume :
                                    app->progress.settings.effects_volume;
            }
            if (volume >= 0) {
                int notch;
                for (notch = 0; notch < LAND_VOLUME_MAX; ++notch)
                    fill(d, x + 210.0f + 9.0f * (float)notch, y + 4.0f, 7.0f,
                         8.0f, notch < volume ? GOLD : PANEL_LIGHT, 1.0f);
            } else {
                if (selected) {
                    text(d, x + w - 24.0f - text_width(d, value, 1) - 12.0f,
                         y, "<", GOLD, 1);
                    text(d, x + w - 16.0f, y, ">", GOLD, 1);
                }
                text_right(d, x + w - 24.0f, y, value,
                           selected ? INK : MUTED, 1);
            }
        }
    }
    {
        static const char *const NOTES[LAND_SETTING_COUNT] = {
            "NORMAL PLAYS EXACTLY LIKE THE SOURCE GAMES.",
            "OVERALL LOUDNESS.",
            "TITLE, PLAZA AND TRIAL MUSIC.",
            "COMBAT, MENU AND CREW SOUNDS.",
            "HOW FAST DIALOGUE TYPES ITSELF OUT.",
            "SHAKE THE VIEW ON BIG HITS.",
            "FLOATING DAMAGE, COMBO AND DODGE TEXT.",
            "THE CONTROL STRIP IN THE TOP RIGHT.",
            "60 FPS IS SMOOTHER; 30 FPS IS LIGHTER.",
            "SAVE AND GO BACK."
        };
        int cursor = app->settings_cursor;
        if (cursor >= 0 && cursor < LAND_SETTING_COUNT)
            text_center(d, 240.0f, 228.0f, NOTES[cursor], DIM, 1);
    }
}

static void draw_key_row(const draw_context *d, float x, float y,
                         const char *key, const char *action)
{
    float width = text_width(d, key, 1) + 8.0f;
    fill(d, x, y, width, 15.0f, PANEL_LIGHT, 1.0f);
    fill(d, x, y + 14.0f, width, 1.0f, GOLD, 0.6f);
    text(d, x + 4.0f, y - 1.0f, key, INK, 1);
    text(d, x + width + 6.0f, y - 1.0f, action, MUTED, 1);
}

static void draw_help(const draw_context *d)
{
    static const char *const TITLES[4] = {
        "KEYBOARD", "MOUSE AND GAMEPAD", "THE RANGE TRIAL", "AROUND THE PLAZA"
    };
    const land_app *app = d->app;
    char page[24];
    float y = 50.0f;
    int index;
    panel(d, 30.0f, 18.0f, 420.0f, 236.0f, COOL, 1.0f);
    text(d, 42.0f, 26.0f, "HOW TO PLAY", INK, 1);
    text(d, 154.0f, 26.0f, TITLES[app->help_page], COOL, 1);
    (void)snprintf(page, sizeof page, "%d/4", app->help_page + 1);
    text_right(d, 438.0f, 26.0f, page, DIM, 1);
    fill(d, 42.0f, 44.0f, 396.0f, 1.0f, PANEL_LIGHT, 1.0f);
    switch (app->help_page) {
    case 0: {
        static const char *const KEYS[][2] = {
            {"WASD/ARROWS", "WALK  /  MOVE THE AIM RETICLE"},
            {"ENTER/SPACE", "TALK, NEXT LINE, CONFIRM"},
            {"ENTER", "IN THE RANGE: START THE RANGE TRIAL"},
            {"Z", "ATTACK WITH YOUR CREW'S WEAPON"},
            {"X", "AIM MODE (KILIX, ROOK)"},
            {"R", "RELOAD (ROOK)"},
            {"C", "CHANGE CREW"},
            {"ESC / P", "PAUSE MENU, CLOSE, BACK"},
            {"H / F1", "THIS HELP"},
            {"Q", "QUIT FROM ANYWHERE"}
        };
        for (index = 0; index < 10; ++index, y += 19.0f)
            draw_key_row(d, 46.0f, y, KEYS[index][0], KEYS[index][1]);
        break;
    }
    case 1: {
        static const char *const KEYS[][2] = {
            {"CLICK", "WALK THERE / TALK TO AN ALLY"},
            {"CLICK", "IN THE RANGE: ATTACK"},
            {"RIGHT CLICK", "AIM MODE; THE RETICLE FOLLOWS"},
            {"WHEEL", "MOVE THROUGH MENUS"},
            {"PAD STICK", "WALK, AIM, MENUS"},
            {"PAD A", "TALK / CONFIRM / TRIAL"},
            {"PAD X", "ATTACK      PAD Y  AIM"},
            {"PAD B", "BACK        PAD LB RELOAD"},
            {"PAD START", "PAUSE       PAD BACK  CREW"}
        };
        for (index = 0; index < 9; ++index, y += 20.0f)
            draw_key_row(d, 46.0f, y, KEYS[index][0], KEYS[index][1]);
        break;
    }
    case 2: {
        static const char *const LINES[] = {
            "WALK RIGHT FROM THE PLAZA INTO YOUR RANGE AND",
            "PRESS ENTER: FIVE OPPONENTS, THE LAST A CHAMPION.",
            "HEALTH CARRIES OVER; EVERY CLEAR HEALS 25%.",
            "",
            "HITS SCORE BY DAMAGE. CHAIN THEM WITHOUT MISSING",
            "OR GETTING HURT FOR UP TO x3.0. DODGING A RED",
            "MARKER IS +50; A ROUND WITHOUT DAMAGE +750.",
            "",
            "BEAT PAR OR TAKE 2 HITS OR FEWER: SILVER. BOTH:",
            "GOLD. NO HITS AT PAR ON NORMAL OR HARD: PLATINUM."
        };
        for (index = 0; index < 10; ++index, y += 18.0f)
            text(d, 46.0f, y, LINES[index], index == 0 ? INK : MUTED, 1);
        for (index = 0; index < LAND_MEDAL_COUNT; ++index)
            draw_icon(d, LAND_GRAPHIC_MEDALS, index,
                      46.0f + 24.0f * (float)index, 176.0f, 18, 1.0f);
        break;
    }
    default: {
        static const char *const LINES[] = {
            "PICK A HERO; THEIR THREE ALLIES COME ALONG.",
            "WALK UP TO AN ALLY AND PRESS ENTER TO TALK.",
            "EACH HAS A FIRST STORY, A REPEAT LINE, AND",
            "SOMETHING NEW ONCE YOUR CREW CLEARS ITS TRIAL.",
            "",
            "THE RIGHT EDGE LEADS TO THE TRAINING RANGE.",
            "UNDER THE CONSERVATORY MARKER LIVES A REAL",
            "PLANT THAT KEEPS GROWING WHILE YOU ARE AWAY.",
            "",
            "TWELVE STAMPS WAIT IN RECORDS. PROGRESS SAVES."
        };
        for (index = 0; index < 10; ++index, y += 18.0f)
            text(d, 46.0f, y, LINES[index], MUTED, 1);
        break;
    }
    }
    text_center(d, 240.0f, 236.0f, "LEFT/RIGHT PAGE    ESC BACK", DIM, 1);
}

static void draw_records(const draw_context *d)
{
    const land_app *app = d->app;
    const land_progress *progress = &app->progress;
    int cast = app->records_cast;
    const land_cast_record *record = &progress->casts[cast];
    char line[64];
    int tab;
    int slot;
    int stamp;
    int heard = (int)((record->heard_mask >> 1) & 1u) +
                (int)((record->heard_mask >> 2) & 1u) +
                (int)((record->heard_mask >> 3) & 1u);
    panel(d, 18.0f, 10.0f, 444.0f, 252.0f, CAST_COLORS[cast], 1.0f);
    text(d, 28.0f, 14.0f, "RECORDS", INK, 1);
    (void)snprintf(line, sizeof line, "PLAYED %dH %02dM",
                   progress->play_seconds / 3600,
                   (progress->play_seconds / 60) % 60);
    text_right(d, 452.0f, 14.0f, line, DIM, 1);
    for (tab = 0; tab < LAND_CAST_COUNT; ++tab) {
        float x = 24.0f + 108.0f * (float)tab;
        bool selected = tab == cast;
        fill(d, x, 30.0f, 104.0f, 18.0f, selected ? PANEL_LIGHT : PANEL,
             1.0f);
        fill(d, x, 46.0f, 104.0f, 2.0f, CAST_COLORS[tab],
             selected ? 1.0f : 0.35f);
        text_center(d, x + 52.0f, 31.0f, HERO_NAMES[tab],
                    selected ? CAST_COLORS[tab] : MUTED, 1);
        if (progress->casts[tab].best_medal >= LAND_MEDAL_BRONZE)
            draw_icon(d, LAND_GRAPHIC_MEDALS,
                      (int)progress->casts[tab].best_medal, x + 86.0f,
                      31.0f, 16, 1.0f);
    }
    /* Left: the crew's numbers. Right: its best five trials. */
    text(d, 28.0f, 56.0f, CAST_TITLES[cast], CAST_COLORS[cast], 1);
    (void)snprintf(line, sizeof line, "BEST MEDAL   %s",
                   land_medal_name(record->best_medal));
    text(d, 28.0f, 76.0f, line, MUTED, 1);
    (void)snprintf(line, sizeof line, "TRIALS WON   %d", record->trials_cleared);
    text(d, 28.0f, 92.0f, line, MUTED, 1);
    (void)snprintf(line, sizeof line, "KNOCKOUTS    %d", record->knockouts);
    text(d, 28.0f, 108.0f, line, MUTED, 1);
    (void)snprintf(line, sizeof line, "BEST COMBO   %d", record->best_combo);
    text(d, 28.0f, 124.0f, line, MUTED, 1);
    (void)snprintf(line, sizeof line, "CREW TALKS   %d/3", heard);
    text(d, 28.0f, 140.0f, line, MUTED, 1);
    if (record->best_medal >= LAND_MEDAL_BRONZE)
        draw_icon(d, LAND_GRAPHIC_MEDALS, (int)record->best_medal, 188.0f,
                  70.0f, 40, 1.0f);

    fill(d, 236.0f, 56.0f, 218.0f, 104.0f, SHADE, 0.45f);
    text(d, 244.0f, 58.0f, "TOP TRIALS", INK, 1);
    for (slot = 0; slot < LAND_SCORE_SLOTS; ++slot) {
        const land_score_entry *entry = &record->scores[slot];
        float y = 76.0f + 16.0f * (float)slot;
        char clock[16];
        if (entry->score <= 0) {
            text(d, 244.0f, y, "-", DIM, 1);
            continue;
        }
        format_clock(clock, sizeof clock, entry->seconds);
        (void)snprintf(line, sizeof line, "%d", entry->score);
        text(d, 244.0f, y, line, slot == 0 ? BRIGHT_GOLD : INK, 1);
        text(d, 316.0f, y, clock, MUTED, 1);
        text(d, 364.0f, y, entry->difficulty == LAND_DIFFICULTY_EASY ? "E" :
             (entry->difficulty == LAND_DIFFICULTY_HARD ? "H" : "N"), DIM, 1);
        if (entry->medal >= LAND_MEDAL_BRONZE)
            draw_icon(d, LAND_GRAPHIC_MEDALS, (int)entry->medal, 432.0f, y,
                      14, 1.0f);
    }

    (void)snprintf(line, sizeof line, "STAMPS %d/%d",
                   land_progress_stamp_count(progress), LAND_STAMP_COUNT);
    text(d, 28.0f, 156.0f, line, INK, 1);
    for (stamp = 0; stamp < LAND_STAMP_COUNT; ++stamp) {
        float x = 30.0f + 36.0f * (float)(stamp % 6);
        float y = 174.0f + 36.0f * (float)(stamp / 6);
        bool earned = land_progress_has(progress, (land_stamp)stamp);
        if (stamp == app->records_stamp) {
            fill(d, x - 2.0f, y - 2.0f, 36.0f, 36.0f, GOLD, 0.35f);
        }
        if (earned)
            draw_icon(d, LAND_GRAPHIC_STAMPS, stamp, x, y, 32, 1.0f);
        else
            draw_icon_tinted(d, LAND_GRAPHIC_STAMPS, stamp, x, y, 32,
                             UINT32_C(0x404448), 0.55f);
    }
    {
        land_stamp selected = (land_stamp)app->records_stamp;
        bool earned = land_progress_has(progress, selected);
        fill(d, 250.0f, 174.0f, 204.0f, 68.0f, SHADE, 0.45f);
        text(d, 258.0f, 178.0f, land_stamp_name(selected),
             earned ? BRIGHT_GOLD : MUTED, 1);
        {
            char lines[3][32];
            const char *hint = land_stamp_hint(selected);
            size_t length = strlen(hint);
            size_t offset = 0u;
            int row;
            (void)memset(lines, 0, sizeof lines);
            for (row = 0; row < 3 && offset < length; ++row) {
                size_t take = length - offset < 23u ? length - offset : 23u;
                if (offset + take < length)
                    while (take > 8u && hint[offset + take] != ' ') take--;
                (void)snprintf(lines[row], sizeof lines[row], "%.*s",
                               (int)take, hint + offset);
                offset += take;
                while (hint[offset] == ' ') offset++;
                text(d, 258.0f, 196.0f + 14.0f * (float)row, lines[row],
                     earned ? INK : DIM, 1);
            }
        }
    }
    text_center(d, 240.0f, 246.0f, "LEFT/RIGHT CREW   UP/DOWN STAMPS   ESC",
                DIM, 1);
}

static void draw_results(const draw_context *d)
{
    const land_app *app = d->app;
    const land_state *world = &app->world;
    uint32_t accent = app->results_cleared ? BRIGHT_GOLD : BAD;
    char line[64];
    char clock[16];
    char par[16];
    int t = app->results_ticks;
    float appear = t < 16 ? (float)t / 16.0f : 1.0f;
    int shown_score = t < 70 ? app->results_score * t / 70 :
                      app->results_score;
    dim_screen(d, 0.55f * appear);
    panel(d, 100.0f, 18.0f + (1.0f - appear) * 20.0f, 280.0f, 244.0f,
          accent, appear);
    if (appear < 1.0f) return;
    text_center(d, 240.0f, 22.0f,
                app->results_cleared ? "TRIAL CLEARED" : "TRIAL OVER", accent,
                2);
    text_center(d, 240.0f, 54.0f, land_cast_name(world->cast), MUTED, 1);
    if (app->results_cleared && app->results_medal >= LAND_MEDAL_BRONZE) {
        float pop = t < 24 ? 0.0f : (t < 34 ? (float)(t - 24) / 10.0f : 1.0f);
        int size = (int)(44.0f * (pop < 1.0f ? pop * 1.2f : 1.0f));
        if (size > 4) {
            glow(d, 240.0f, 96.0f, 34.0f + 3.0f * pulse(app, 60.0f), accent,
                 0.5f);
            draw_icon(d, LAND_GRAPHIC_MEDALS, (int)app->results_medal,
                      240.0f - (float)size * 0.5f, 96.0f - (float)size * 0.5f,
                      size, 1.0f);
        }
        if (t > 70 && app->results_slot == 0)
            (void)snprintf(line, sizeof line, "%s   NEW BEST!",
                           land_medal_name(app->results_medal));
        else if (t > 70 && app->results_slot > 0)
            (void)snprintf(line, sizeof line, "%s   RANK %d",
                           land_medal_name(app->results_medal),
                           app->results_slot + 1);
        else
            (void)snprintf(line, sizeof line, "%s",
                           land_medal_name(app->results_medal));
        text_center(d, 240.0f, 120.0f, line,
                    t > 70 && app->results_slot == 0 &&
                    pulse(app, 30.0f) > 0.5f ? BRIGHT_GOLD : INK, 1);
    } else {
        (void)snprintf(line, sizeof line, "REACHED ROUND %d OF %d",
                       app->results_round + 1, LAND_TRIAL_ROUNDS);
        text_center(d, 240.0f, 84.0f, line, INK, 1);
        text_center(d, 240.0f, 104.0f, "WATCH THE RED MARKER", DIM, 1);
        text_center(d, 240.0f, 120.0f, "AND STEP OUT BEFORE IT LANDS", DIM, 1);
    }
    format_clock(clock, sizeof clock, app->results_seconds);
    format_clock(par, sizeof par, land_trial_par_seconds(world->cast));
    (void)snprintf(line, sizeof line, "TIME %s  PAR %s", clock, par);
    text(d, 116.0f, 142.0f, line, MUTED, 1);
    (void)snprintf(line, sizeof line, "HITS TAKEN %d   BEST COMBO %d",
                   app->results_hits, app->results_combo);
    text(d, 116.0f, 158.0f, line, MUTED, 1);
    if (app->results_cleared) {
        (void)snprintf(line, sizeof line, "TIME +%d  FLAWLESS +%d  %s",
                       app->results_bonus_time, app->results_bonus_flawless,
                       world->difficulty == LAND_DIFFICULTY_HARD ? "x1.5" :
                       (world->difficulty == LAND_DIFFICULTY_EASY ? "x0.75" :
                        "x1"));
        text(d, 116.0f, 174.0f, line, DIM, 1);
        (void)snprintf(line, sizeof line, "%d", shown_score);
        text_center(d, 240.0f, 194.0f, line, INK, 2);
    }
    {
        int index;
        for (index = 0; index < 2; ++index) {
            float x, y, w, h;
            bool hot = app->hover == index || (app->hover < 0 && index == 0);
            if (!land_app_menu_rect(app, LAND_SCREEN_RESULTS, index, &x, &y,
                                    &w, &h))
                continue;
            fill(d, x, y, w, h, hot ? accent : PANEL_LIGHT,
                 hot ? 0.30f : 1.0f);
            text_center(d, x + w * 0.5f, y + 1.0f,
                        index == 0 ? "ENTER  OK" : "T  RETRY",
                        hot ? INK : MUTED, 1);
        }
    }
}

/* ---------------------------------------------------------------- frame */

static void draw_world(const draw_context *d, const land_state *world,
                       bool chrome, bool demo)
{
    const land_app *app = d->app;
    land_scene_options options;
    float shake_x = 0.0f;
    float shake_y = 0.0f;
    int cast;
    (void)memset(&options, 0, sizeof options);
    if (app->fx.shake > 0.0f) {
        shake_x = (float)ki_td_shake_axis((uint32_t)app->ticks,
                                          app->fx.shake, 11u);
        shake_y = (float)ki_td_shake_axis((uint32_t)app->ticks,
                                          app->fx.shake, 29u);
    }
    options.shake_x = shake_x;
    options.shake_y = shake_y;
    options.hide_chrome = !chrome;
    options.hide_hints = !app->progress.settings.hints || demo;
    options.hide_header = demo;
    options.show_medals = true;
    for (cast = 0; cast < LAND_CAST_COUNT; ++cast)
        options.cast_medals[cast] = app->progress.casts[cast].best_medal;
    (void)land_render_scene(d->renderer, world, d->graphics, &options);
    if (world->location == LAND_LOCATION_SOCIAL)
        draw_motes(d, land_actor_color(world, LAND_ACTOR_HERO), 18, 0.35f);
    draw_particles(d, shake_x, shake_y);
    draw_low_health(d, world);
    if (chrome && !demo && world->mode != LAND_MODE_CAST_SELECT)
        draw_trial_hud(d, world);
    draw_popups(d);
    if (world->mode != LAND_MODE_CAST_SELECT) draw_banner(d);
    if (app->fx.flash_ticks > 0)
        fill(d, 0.0f, 0.0f, 480.0f, 270.0f, app->fx.flash_color,
             0.045f * (float)app->fx.flash_ticks);
}

bool land_app_render(ki_td_soft_renderer *renderer, const land_app *app,
                     const land_graphics *graphics,
                     const land_conservatory *plant)
{
    draw_context d;
    bool in_plant;
    if (!renderer || !app || !graphics) return false;
    d.renderer = renderer;
    d.app = app;
    d.graphics = graphics;
    if (!land_render_view(renderer, &d.view)) return false;
    in_plant = app->world.location == LAND_LOCATION_CONSERVATORY &&
               !app->attract && app->screen != LAND_SCREEN_TITLE;
    if (in_plant) {
        if (!land_conservatory_render(renderer, plant)) return false;
        if (app->screen == LAND_SCREEN_PLAY) return true;
    }

    switch (app->screen) {
    case LAND_SCREEN_TITLE:
        if (app->attract) {
            draw_world(&d, &app->demo, true, true);
            draw_attract_overlay(&d);
        } else {
            draw_title(&d);
        }
        break;
    case LAND_SCREEN_PLAY:
        draw_world(&d, &app->world, true, false);
        break;
    case LAND_SCREEN_PAUSE:
        if (!in_plant) draw_world(&d, &app->world, true, false);
        draw_pause(&d);
        break;
    case LAND_SCREEN_RESULTS:
        draw_world(&d, &app->world, false, false);
        draw_results(&d);
        break;
    case LAND_SCREEN_SETTINGS:
    case LAND_SCREEN_HELP:
    case LAND_SCREEN_RECORDS:
        if (app->back_screen == LAND_SCREEN_TITLE) {
            draw_title_backdrop(&d);
            dim_screen(&d, 0.45f);
        } else {
            if (!in_plant) draw_world(&d, &app->world, false, false);
            dim_screen(&d, 0.55f);
        }
        if (app->screen == LAND_SCREEN_SETTINGS) draw_settings(&d);
        else if (app->screen == LAND_SCREEN_HELP) draw_help(&d);
        else draw_records(&d);
        break;
    case LAND_SCREEN_COUNT:
    default:
        break;
    }
    draw_stamp_toast(&d);
    if (app->fade_ticks > 0)
        dim_screen(&d, (float)app->fade_ticks / 18.0f);
    return ki_td_soft_pack_rgba(renderer) != NULL;
}
