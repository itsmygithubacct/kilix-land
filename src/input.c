#include "app.h"

#include "kitty_terminal_session.h"
#include <string.h>

/*
 * Keyboard, mouse and gamepad, each turned into the same land_input. Kept
 * free of the terminal so the tests can feed it events directly.
 */

static bool letter(const kittykb_event *event, char lower)
{
    char upper = (char)(lower - 'a' + 'A');
    return kittykb_event_matches_key(event, (uint32_t)(unsigned char)lower) ||
           kittykb_event_matches_key(event, (uint32_t)(unsigned char)upper);
}

static int direction_of(uint32_t key, int *dx, int *dy)
{
    *dx = 0;
    *dy = 0;
    if (key == KITTYKB_KEY_UP || key == (uint32_t)'w' || key == (uint32_t)'W')
        *dy = -1;
    else if (key == KITTYKB_KEY_DOWN || key == (uint32_t)'s' ||
             key == (uint32_t)'S')
        *dy = 1;
    else if (key == KITTYKB_KEY_LEFT || key == (uint32_t)'a' ||
             key == (uint32_t)'A')
        *dx = -1;
    else if (key == KITTYKB_KEY_RIGHT || key == (uint32_t)'d' ||
             key == (uint32_t)'D')
        *dx = 1;
    else
        return 0;
    return 1;
}

bool land_quit_key(const kittykb_event *event)
{
    return event && event->action == KITTYKB_ACTION_PRESS &&
           letter(event, 'q') && !kittyts_is_interrupt(event);
}

bool land_input_key(land_input *input, const kittykb_event *event)
{
    int dx;
    int dy;
    bool press;
    if (!input || !event || kittyts_is_interrupt(event)) return false;
    press = event->action == KITTYKB_ACTION_PRESS;
    if (land_quit_key(event)) return true;
    if (direction_of(event->key, &dx, &dy)) {
        /* Menus follow key repeat; walking follows the held state. */
        if (event->action != KITTYKB_ACTION_RELEASE) {
            if (dy != 0) input->menu_delta = dy;
            if (dx != 0) input->menu_side = dx;
            if (press) input->any_pressed = true;
        }
        return false;
    }
    if (!press) return false;
    input->any_pressed = true;
    if (letter(event, 'c')) input->cast_pressed = true;
    else if (letter(event, 'z') || letter(event, 'j'))
        input->attack_pressed = true;
    else if (letter(event, 'x') || letter(event, 'k'))
        input->aim_pressed = true;
    else if (letter(event, 'r')) input->reload_pressed = true;
    else if (letter(event, 'p')) input->pause_pressed = true;
    else if (letter(event, 'h') || event->key == KITTYKB_KEY_F1)
        input->help_pressed = true;
    else if (letter(event, 't')) input->retry_pressed = true;
    else if (event->key == KITTYKB_KEY_ESCAPE ||
             event->key == KITTYKB_KEY_BACKSPACE)
        input->cancel_pressed = true;
    else if (event->key == KITTYKB_KEY_ENTER ||
             kittykb_event_matches_key(event, (uint32_t)' '))
        input->interact_pressed = true;
    return false;
}

bool land_input_mouse(land_input *input, const kittyin_mouse_event *mouse,
                      const ki_td_view *view, int origin_x, int origin_y)
{
    float x;
    float y;
    if (!input || !mouse || !view || !mouse->pixel_coordinates) return false;
    if (!ki_td_screen_to_logical(view, (float)(mouse->x - origin_x),
                                 (float)(mouse->y - origin_y), &x, &y))
        return false;
    input->pointer_valid = true;
    if (x != input->pointer_x || y != input->pointer_y)
        input->pointer_moved = true;
    input->pointer_x = x;
    input->pointer_y = y;
    switch (mouse->action) {
    case KITTYIN_MOUSE_PRESS:
        if (mouse->button == 1u) input->click = true;
        else if (mouse->button == 3u) input->right_click = true;
        input->any_pressed = true;
        break;
    case KITTYIN_MOUSE_WHEEL:
        input->wheel += mouse->wheel_y;
        break;
    case KITTYIN_MOUSE_MOVE:
    case KITTYIN_MOUSE_RELEASE:
    default:
        break;
    }
    return true;
}

/* A common Linux joystick layout: A B X Y LB RB BACK START, sticks on axes
 * 0/1, the d-pad as hat axes 6/7. */
enum {
    PAD_A = 0, PAD_B = 1, PAD_X = 2, PAD_Y = 3, PAD_LB = 4, PAD_RB = 5,
    PAD_BACK = 6, PAD_START = 7
};
#define PAD_DEADZONE 12000
#define PAD_REPEAT_FIRST 22
#define PAD_REPEAT_NEXT 7

static void pad_direction(const land_pad *pad, int *dx, int *dy)
{
    int stick_x = pad->axes[0];
    int stick_y = pad->axes[1];
    int hat_x = pad->axes[6];
    int hat_y = pad->axes[7];
    *dx = hat_x < -PAD_DEADZONE || stick_x < -PAD_DEADZONE ? -1 :
          (hat_x > PAD_DEADZONE || stick_x > PAD_DEADZONE ? 1 : 0);
    *dy = hat_y < -PAD_DEADZONE || stick_y < -PAD_DEADZONE ? -1 :
          (hat_y > PAD_DEADZONE || stick_y > PAD_DEADZONE ? 1 : 0);
}

void land_pad_event(land_pad *pad, const kittyin_gamepad_event *event,
                    land_input *input)
{
    if (!pad || !event || !input) return;
    if (event->kind == KITTYIN_GAMEPAD_DISCONNECTED) {
        (void)memset(pad, 0, sizeof *pad);
        return;
    }
    if (event->kind == KITTYIN_GAMEPAD_CONNECTED) {
        pad->connected = true;
        return;
    }
    if (event->initial) return;
    if (event->kind == KITTYIN_GAMEPAD_AXIS) {
        if (event->control < LAND_PAD_AXES) pad->axes[event->control] =
            event->value;
        return;
    }
    if (event->kind != KITTYIN_GAMEPAD_BUTTON || event->value == 0)
        return;
    input->any_pressed = true;
    switch (event->control) {
    case PAD_A: input->interact_pressed = true; break;
    case PAD_B: input->cancel_pressed = true; break;
    case PAD_X: input->attack_pressed = true; break;
    case PAD_Y: input->aim_pressed = true; break;
    case PAD_LB: input->reload_pressed = true; break;
    case PAD_RB: input->retry_pressed = true; break;
    case PAD_BACK: input->cast_pressed = true; break;
    case PAD_START: input->pause_pressed = true; break;
    default: break;
    }
}

void land_pad_tick(land_pad *pad, land_input *input)
{
    int dx;
    int dy;
    if (!pad || !input) return;
    pad_direction(pad, &dx, &dy);
    if (input->move_x == 0) input->move_x = dx;
    if (input->move_y == 0 && dx == 0) input->move_y = dy;
    /* Held directions repeat for menus like a keyboard. */
    if (dx != pad->last_x || dy != pad->last_y) {
        pad->repeat = PAD_REPEAT_FIRST;
        if (dy != 0) input->menu_delta = dy;
        if (dx != 0) input->menu_side = dx;
        if (dx != 0 || dy != 0) input->any_pressed = true;
    } else if ((dx != 0 || dy != 0) && --pad->repeat <= 0) {
        pad->repeat = PAD_REPEAT_NEXT;
        if (dy != 0) input->menu_delta = dy;
        if (dx != 0) input->menu_side = dx;
    }
    pad->last_x = dx;
    pad->last_y = dy;
}
