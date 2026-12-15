#include "kilix_duel.h"

#include <limits.h>
#include <string.h>

kd_command kd_take(kd_buffer *q, unsigned i)
{
    if (!q || q->count > KD_QUEUE_CAPACITY || i >= q->count)
        return (kd_command){0};
    kd_command out = q->items[i];
    --q->count;
    if (q->count > i)
        memmove(&q->items[i], &q->items[i+1], (q->count-i)*sizeof out);
    q->items[q->count] = (kd_command){0};
    return out;
}

void kd_push(kd_buffer *q, kd_command cmd)
{
    if (!q || !cmd.id || !cmd.life || q->count > KD_QUEUE_CAPACITY) return;
    if (q->count == KD_QUEUE_CAPACITY) (void)kd_take(q, 0);
    q->items[q->count++] = cmd;
}

void kd_advance(kd_buffer *q)
{
    if (!q || q->count > KD_QUEUE_CAPACITY) return;
    for (unsigned i = q->count; i > 0; --i) {
        kd_command *item = &q->items[i-1];
        if (item->life <= 1) (void)kd_take(q, i-1);
        else --item->life;
    }
}

void kd_record(kd_history *h, uint16_t code)
{
    if (!h || h->count > KD_HISTORY_CAPACITY) return;
    if (h->count == KD_HISTORY_CAPACITY) {
        --h->count;
        memmove(h->taps, h->taps+1, h->count * sizeof h->taps[0]);
    }
    h->taps[h->count].code = code;
    h->taps[h->count].age = 0;
    ++h->count;
}

void kd_age(kd_history *h)
{
    if (!h || h->count > KD_HISTORY_CAPACITY) return;
    for (unsigned i = 0; i < h->count; ++i)
        if (h->taps[i].age < UINT16_MAX) ++h->taps[i].age;
}

bool kd_sequence(const kd_history *h, const uint16_t *codes,
                 unsigned count, uint16_t max_age)
{
    if (!h || !codes || !count || count > h->count ||
        h->count > KD_HISTORY_CAPACITY) return false;
    unsigned base = h->count - count;
    if (h->taps[base].age > max_age) return false;
    for (unsigned i = 0; i < count; ++i)
        if (h->taps[base+i].code != codes[i]) return false;
    return true;
}

kd_phase kd_frame(kd_timing t, unsigned tick)
{
    if (tick < t.startup) return KD_STARTUP;
    tick -= t.startup;
    if (tick < t.active) return KD_ACTIVE;
    return tick - t.active < t.recovery ? KD_RECOVERY : KD_DONE;
}

static bool valid(kd_box b)
{
    return b.left < b.right && b.bottom < b.top;
}

kd_box kd_world(kd_box b, int x, int y, int dir)
{
    if (!valid(b) || (dir != -1 && dir != 1)) return (kd_box){0};
    int64_t l = (int64_t)x + (dir > 0 ? (int64_t)b.left : -(int64_t)b.right);
    int64_t r = (int64_t)x + (dir > 0 ? (int64_t)b.right : -(int64_t)b.left);
    int64_t bottom = (int64_t)y + b.bottom, top = (int64_t)y + b.top;
    if (l < INT_MIN || r > INT_MAX || bottom < INT_MIN || top > INT_MAX)
        return (kd_box){0};
    return (kd_box){(int)l, (int)bottom, (int)r, (int)top};
}

bool kd_overlap(kd_box a, kd_box b, kd_box *intersection)
{
    kd_box both = {
        a.left > b.left ? a.left : b.left,
        a.bottom > b.bottom ? a.bottom : b.bottom,
        a.right < b.right ? a.right : b.right,
        a.top < b.top ? a.top : b.top
    };
    bool hit = valid(both);
    if (intersection) *intersection = hit ? both : (kd_box){0};
    return hit;
}

bool kd_separate(int *left, int *right, int gap, int low, int high)
{
    if (!left || !right || left == right || gap < 0 ||
        (int64_t)high-low < gap) return false;
    int64_t l = *left, r = *right;
    if (l < low) l = low;
    if (l > high) l = high;
    if (r < low) r = low;
    if (r > high) r = high;
    if (r-l < gap) {
        l -= (gap-(r-l))/2;
        if (l < low) l = low;
        if (l > high-gap) l = high-gap;
        r = l+gap;
    }
    *left = (int)l;
    *right = (int)r;
    return true;
}

int kd_winner(const kd_rounds *set)
{
    if (!set || !set->target) return -1;
    if (set->wins[0] >= set->target) return 0;
    if (set->wins[1] >= set->target) return 1;
    return -1;
}

int kd_round_end(kd_rounds *set, int score0, int score1)
{
    if (!set || !set->target) return -1;
    if (kd_winner(set) >= 0) return kd_winner(set);
    if (score0 == score1) {
        if (set->draws < UINT_MAX) ++set->draws;
        return -1;
    }
    int side = score0 > score1 ? 0 : 1;
    ++set->wins[side];
    return side;
}
