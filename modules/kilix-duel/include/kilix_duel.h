#ifndef KILIX_DUEL_H
#define KILIX_DUEL_H

/* Fixed-step, two-sided action primitives. No allocation, I/O, player data,
 * or global clock. Positions are in caller units, up and right positive. */
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { KD_QUEUE_CAPACITY = 8, KD_HISTORY_CAPACITY = 16 };

typedef struct kd_command {
    uint16_t id;       /* game-defined, zero is reserved */
    uint16_t context;  /* buttons or stance at press, never at execution */
    uint16_t life;     /* number of simulation steps left, including this one */
} kd_command;

typedef struct kd_buffer {
    kd_command items[KD_QUEUE_CAPACITY];
    unsigned count;
} kd_buffer;

/* Append a discrete input, evicting the oldest on overflow. Advance once
 * after each active tick. Omit advance during hit-stop to preserve cancels.
 * An unavailable command need not prevent another command being used. */
void kd_push(kd_buffer *buffer, kd_command command);
void kd_advance(kd_buffer *buffer);
kd_command kd_take(kd_buffer *buffer, unsigned index);

typedef struct kd_history {
    struct { uint16_t code, age; } taps[KD_HISTORY_CAPACITY];
    unsigned count;
} kd_history;

/* Record transitions only. kd_sequence compares the newest suffix, with
 * codes in chronological order and a maximum age for the oldest press. */
void kd_record(kd_history *history, uint16_t code);
void kd_age(kd_history *history);
bool kd_sequence(const kd_history *history, const uint16_t *codes,
                 unsigned count, uint16_t max_age);

typedef struct kd_timing {
    uint16_t startup, active, recovery;
} kd_timing;

typedef enum kd_phase { KD_STARTUP, KD_ACTIVE, KD_RECOVERY, KD_DONE } kd_phase;
/* elapsed starts at zero. A zero-length phase is skipped. */
kd_phase kd_frame(kd_timing timing, unsigned elapsed);

typedef struct kd_box {
    int left, bottom, right, top;
} kd_box;

/* Place an actor-local box (faces right) in world space. Empty or
 * unrepresentable extents produce an empty box. Touching edges miss. */
kd_box kd_world(kd_box local, int x, int y, int direction);
bool kd_overlap(kd_box a, kd_box b, kd_box *intersection);

/* Enforce a minimum center separation, returning excess push to the other
 * side at the walls. The caller supplies centers in desired left/right
 * order, including after a cross-up. False leaves arguments untouched. */
bool kd_separate(int *left, int *right, int gap, int low, int high);

typedef struct kd_rounds {
    unsigned target;
    unsigned wins[2];
    unsigned draws;
} kd_rounds;

/* Returns -1 for a draw, 0 or 1 for the winning side. Draws replay the
 * round. A finished set is immutable until reset. */
int kd_round_end(kd_rounds *set, int score0, int score1);
int kd_winner(const kd_rounds *set);

#ifdef __cplusplus
}
#endif
#endif
