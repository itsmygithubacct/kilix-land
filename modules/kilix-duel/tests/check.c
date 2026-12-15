#include "kilix_duel.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

int main(void)
{
    kd_buffer queue = {0};
    kd_push(&queue, (kd_command){1, 9, 3});
    kd_push(&queue, (kd_command){3, 0, 1});
    kd_push(&queue, (kd_command){2, 4, 2});
    kd_advance(&queue);
    assert(queue.count == 2 && kd_take(&queue, 1).context == 4);
    assert(kd_take(&queue, 8).id == 0);
    kd_advance(&queue);
    assert(queue.items[0].life == 1);
    kd_advance(&queue);
    assert(!queue.count);
    for (uint16_t i = 1; i <= 16; ++i)
        kd_push(&queue, (kd_command){i, 0, 1});
    assert(queue.count == 8 && kd_take(&queue, 0).id == 9);
    kd_history taps = {0};
    const uint16_t seq[] = {2, 3, 6};
    for (uint16_t i = 0; i < 25; ++i) kd_record(&taps, i);
    for (int i = 0; i < 3; ++i) {
        kd_record(&taps, seq[i]);
        kd_age(&taps);
    }
    assert(kd_sequence(&taps, seq, 3, 3));
    assert(!kd_sequence(&taps, seq, 3, 2));
    assert(!kd_sequence(&taps, seq, 1, 3));
    assert(!kd_sequence(&taps, seq, 17, 7));
    kd_timing t = {3, 2, 1};
    assert(kd_frame(t, 2) == KD_STARTUP && kd_frame(t, 3) == KD_ACTIVE);
    assert(kd_frame(t, 4) == KD_ACTIVE && kd_frame(t, 5) == KD_RECOVERY);
    assert(kd_frame(t, 6) == KD_DONE && kd_frame((kd_timing){0},0) == KD_DONE);
    kd_box a = {3, -2, 14, 6}, hit;
    kd_box b = kd_world(a, 22, 7, -1);
    assert(b.left == 8 && b.right == 19);
    assert(kd_overlap(a, b, &hit) && hit.bottom == 5 && hit.top == 6);
    assert(!kd_overlap(a, kd_world(a, 28, 0, -1), &hit) && !hit.left);
    assert(!kd_overlap(a, kd_world(a, INT_MAX, INT_MIN, 1), NULL));
    for (int i = -60; i < 60; ++i) for (int j = -60; j < 60; ++j) {
        int l = i, r = j;
        assert(kd_separate(&l, &r, 21, -40, 40));
        assert(r-l >= 21 && l >= -40 && r <= 40);
        assert(!kd_separate(&l, &r, 81, -40, 40));
    }
    int l = INT_MAX, r = INT_MIN;
    assert(kd_separate(&l, &r, INT_MAX, INT_MIN, INT_MAX));
    assert((int64_t)r-l == INT_MAX);
    kd_rounds rounds = {.target=2};
    assert(kd_round_end(&rounds, 0, 0) == -1 && rounds.draws == 1);
    assert(kd_round_end(&rounds, 1, 2) == 1);
    assert(kd_round_end(&rounds, 3, 1) == 0 && kd_winner(&rounds) == -1);
    assert(kd_round_end(&rounds, 1, 2) == 1 && kd_winner(&rounds) == 1);
    assert(kd_round_end(&rounds, 2, 1) == 1 && rounds.wins[0] == 1);
    puts("PASS kilix-duel: queue, history, timing, mirrors, walls, rounds");
    return 0;
}
