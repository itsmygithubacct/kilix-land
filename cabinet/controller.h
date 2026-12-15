#ifndef KILIX_CONTROLLER_H
#define KILIX_CONTROLLER_H

#include "kitty_input.h"

enum kf_button {
    LEFT=1, RIGHT=2, UP=4, DOWN=8, HAND=16, FOOT=32, ART=64, GUARD=128,
    OK=256, BACK=512, PAUSE=1024, HELP=2048, RESET=4096, MODE=8192,
    BOXES=16384, QUIT=32768
};
typedef struct kf_keys { unsigned held, tap; } kf_keys;

typedef enum kf_layout { KF_DEFAULT, KF_WASD, KF_ARROWS, KF_PAD } kf_layout;
typedef struct kf_labels {
    const char *left,*right,*up,*down,*hand,*foot,*art,*guard;
    const char *mode,*reset,*boxes,*ok,*back,*pause;
} kf_labels;
const kf_labels *kf_controls(kf_layout layout,int side);

typedef struct kf_pad {
    int axis[8];
    unsigned held, tap, device;
} kf_pad;
typedef struct kf_pad_map {
    unsigned device;
    uint8_t button[8];
} kf_pad_map;

typedef struct kf_input {
    kf_keys keyboard[2];
    kf_pad pad[2];
    kf_pad_map map[2];
    kf_layout source[2], solo;
    int repeat[2];
    unsigned repeat_direction[2];
    bool focus_lost, unfocused, legacy;
    uint8_t expires[2][8];
    int mouse_x, mouse_y;
    bool mouse_click, mouse_move;
} kf_input;

bool kf_map_pads(kf_input *in,const char *first,const char *second);
void kf_input_event(kf_input *in,const kittyin_event *event);
void kf_input_focus(kf_input *in,bool focused);
void kf_input_layout(const kf_input *in,kf_layout layout[2],bool local);
void kf_input_pad(kf_input *in, const kittyin_gamepad_event *event);
/* Read both layouts once per tick. Pointer hit testing belongs to each game.
 * In a solo match either player layout can drive the first actor. */
void kf_input_read(kf_input *in,kf_keys keys[2],bool match,bool paused,bool local);

/* Face-offs and scorecards share buttons with combat. Wait for a short
 * quiet interval while still allowing intentional Enter, Esc or clicks. */
enum { KF_MENU_DELAY=24 };
unsigned kf_menu_taps(const kf_keys keys[2],int *delay);

#endif
