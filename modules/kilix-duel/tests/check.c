#include "kilix_duel.h"
#include "kilix_duel_floor.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>

static void check_floor(void)
{
    kd_floor f = {{-100, 0}, {100, 60}};
    kd_point a = {0, 0}, b = {1, 4}, gap = {18, 8};
    assert(kd_walk(f, &a, (kd_point){10, 0}) == 0);
    assert(kd_walk(f, &a, (kd_point){90, 65}) == (KD_RIGHT | KD_NEAR));
    assert(kd_edges(f, a, (kd_point){0}) == (KD_RIGHT | KD_NEAR));
    assert(kd_walk(f, &a, (kd_point){-10, 0}) == 0);
    assert(kd_edges(f, a, (kd_point){10, 0}) == (KD_RIGHT | KD_NEAR));
    assert(kd_walk(f, &a, (kd_point){INT_MIN, INT_MIN}) == (KD_LEFT | KD_FAR));
    b = a;
    assert(kd_space(f, &a, &b, gap) && b.x == -82 && b.y == 0);
    assert(kd_in_range(a, b, gap));
    b = (kd_point){-95, 5};
    assert(kd_space(f, &a, &b, gap) && b.y == 8 && b.x == -95);
    assert(!kd_in_range(b, b, (kd_point){0, -1}));
    assert(!kd_edges(f, b, (kd_point){-1, 54}));
    assert(!kd_walk(f, NULL, gap));
    assert(!kd_space(f, &a, &a, gap));
    assert(!kd_space(f, &a, &b, (kd_point){201, 2}));
    assert(a.x == -100 && a.y == 0 && b.x == -95 && b.y == 8);
    assert(kd_walk((kd_floor){{1, 0}, {0, 0}}, &b, gap) == 0 && b.y == 8);
    f = (kd_floor){{INT_MIN, INT_MIN}, {INT_MAX, INT_MAX}};
    a = (kd_point){INT_MAX, INT_MIN};
    b = (kd_point){INT_MIN, INT_MAX};
    gap = (kd_point){INT_MAX, INT_MAX};
    assert(!kd_in_range(a, b, gap));
    assert(kd_walk(f, &a, (kd_point){1, -1}) == (KD_RIGHT | KD_FAR));
    assert(kd_space(f, &a, &b, gap) && a.x == INT_MAX && b.x == INT_MIN);
    b = (kd_point){1, -2};
    assert(kd_space(f, &a, &b, gap) && b.x == 0);

    /* Exhaust a small floor and its outer margin. Moving either player
     * into a wall must leave the other on the surface, with no overlap.
     * Resolving the same pair twice must never push it farther apart. */
    f = (kd_floor){{-6, -4}, {6, 4}};
    gap = (kd_point){5, 3};
    for (int i = 0; i < 15*11; ++i) for (int j = 0; j < 15*11; ++j) {
        a = (kd_point){i%15-7, i/15-5};
        b = (kd_point){j%15-7, j/15-5};
        assert(kd_space(f, &a, &b, gap));
        assert(kd_in_range(a, (kd_point){0}, f.max));
        assert(kd_in_range(b, (kd_point){0}, f.max));
        assert(!kd_in_range(a, b, (kd_point){4, 2}));
        kd_point left = a, right = b;
        assert(kd_space(f, &a, &b, gap));
        assert(a.x == left.x && a.y == left.y && b.x == right.x && b.y == right.y);
    }
}

int main(void)
{
    check_floor();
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
    puts("PASS kilix-duel: queue, history, timing, mirrors, walls, floor, rounds");
    return 0;
}
