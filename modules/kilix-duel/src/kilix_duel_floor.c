#include "kilix_duel_floor.h"
#include "kilix_duel.h"

static bool fits(kd_floor f, kd_point gap)
{
    return gap.x >= 0 && gap.y >= 0 &&
           (int64_t)f.max.x - f.min.x >= gap.x &&
           (int64_t)f.max.y - f.min.y >= gap.y;
}

static int add(int p, int delta, int low, int high)
{
    int64_t next = (int64_t)p + delta;
    return next < low ? low : next > high ? high : (int)next;
}

unsigned kd_walk(kd_floor f, kd_point *p, kd_point d)
{
    if (!p || !fits(f, (kd_point){0})) return 0;
    p->x = add(p->x, d.x, f.min.x, f.max.x);
    p->y = add(p->y, d.y, f.min.y, f.max.y);
    unsigned hit = 0;
    if (d.x < 0 && p->x == f.min.x) hit |= KD_LEFT;
    if (d.x > 0 && p->x == f.max.x) hit |= KD_RIGHT;
    if (d.y < 0 && p->y == f.min.y) hit |= KD_FAR;
    if (d.y > 0 && p->y == f.max.y) hit |= KD_NEAR;
    return hit;
}

unsigned kd_edges(kd_floor f, kd_point p, kd_point m)
{
    if (!fits(f, (kd_point){0}) || m.x < 0 || m.y < 0) return 0;
    unsigned hit = 0;
    if ((int64_t)p.x - f.min.x <= m.x) hit |= KD_LEFT;
    if ((int64_t)f.max.x - p.x <= m.x) hit |= KD_RIGHT;
    if ((int64_t)p.y - f.min.y <= m.y) hit |= KD_FAR;
    if ((int64_t)f.max.y - p.y <= m.y) hit |= KD_NEAR;
    return hit;
}

static int64_t distance(int a, int b)
{
    return a >= b ? (int64_t)a - b : (int64_t)b - a;
}

bool kd_in_range(kd_point a, kd_point b, kd_point range)
{
    return distance(a.x,b.x) <= range.x && distance(a.y,b.y) <= range.y;
}

bool kd_space(kd_floor f, kd_point *a, kd_point *b, kd_point gap)
{
    if (!a || !b || a == b || !fits(f, gap)) return false;
    kd_walk(f, a, (kd_point){0});
    kd_walk(f, b, (kd_point){0});
    int64_t dx = distance(a->x,b->x), dy = distance(a->y,b->y);
    if (dx >= gap.x || dy >= gap.y) return true;
    /* At this point both deltas are smaller than an int-sized gap. */
    if (dx * gap.y >= dy * gap.x) {
        if (a->x > b->x) { kd_point *tmp = b; b = a; a = tmp; }
        return kd_separate(&a->x, &b->x, gap.x, f.min.x, f.max.x);
    }
    if (a->y > b->y) { kd_point *tmp = b; b = a; a = tmp; }
    return kd_separate(&a->y, &b->y, gap.y, f.min.y, f.max.y);
}
