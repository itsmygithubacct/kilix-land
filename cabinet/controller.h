#ifndef KILIX_CONTROLLER_H
#define KILIX_CONTROLLER_H

#include "kitty_input.h"

enum kf_button {
    LEFT=1, RIGHT=2, UP=4, DOWN=8, HAND=16, FOOT=32, ART=64, GUARD=128,
    OK=256, BACK=512, PAUSE=1024, HELP=2048, RESET=4096, MODE=8192,
    BOXES=16384, QUIT=32768
};
typedef struct kf_keys { unsigned held, tap; } kf_keys;

typedef struct kf_pad {
    int axis[8];
    unsigned held, tap;
} kf_pad;

typedef struct kf_input {
    kf_keys keyboard[2];
    kf_pad pad[2];
    int repeat[2];
    unsigned repeat_direction[2];
    bool focus_lost, legacy;
    uint8_t expires[2][8];
    int mouse_x, mouse_y;
    bool mouse_click, mouse_move;
} kf_input;

void kf_input_event(kf_input *in,const kittyin_event *event,bool q_quits);
void kf_input_pad(kf_input *in, const kittyin_gamepad_event *event);
/* Read both layouts once per tick. Pointer hit testing belongs to each game.
 * In a solo match either player layout can drive the first actor. */
void kf_input_read(kf_input *in,kf_keys keys[2],bool match,bool paused,bool local);

/* Face-offs and scorecards share buttons with combat. Wait for a short
 * quiet interval while still allowing intentional Enter, Esc or clicks. */
enum { KF_MENU_DELAY=24 };
unsigned kf_menu_taps(const kf_keys keys[2],int *delay);

#endif
