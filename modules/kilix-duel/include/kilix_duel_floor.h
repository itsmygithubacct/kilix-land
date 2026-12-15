#ifndef KILIX_DUEL_FLOOR_H
#define KILIX_DUEL_FLOOR_H

/* Two independent axes on a rectangular playing surface. Coordinates are
 * in caller units. Maps near/far to positive/negative depth respectively.
 * Elevation, projection and facing are independent of this geometry. */
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct kd_point { int x, y; } kd_point;
typedef struct kd_floor { kd_point min, max; } kd_floor;

enum kd_edge {
    KD_LEFT = 1, KD_RIGHT = 2, KD_FAR = 4, KD_NEAR = 8
};

/* Move, clamping to inclusive bounds. Report only edges pushed into this
 * step (including exact arrival). A zero delta clamps without contact.
 * Null destinations or inverted bounds do nothing and report zero. */
unsigned kd_walk(kd_floor floor, kd_point *p, kd_point delta);

/* All edges within margin of the center. Zero margin tests exact contact.
 * Returns zero for inverted bounds or negative margins. */
unsigned kd_edges(kd_floor floor, kd_point p, kd_point margin);

/* Inclusive per-axis distance test. Negative ranges never match. */
bool kd_in_range(kd_point a, kd_point b, kd_point range);

/* Confine and separate rectangular footprints by the least proportional
 * penetration, using x on ties. gap is the required center distance on
 * either axis. False leaves the points unchanged for null or aliased
 * pointers, inverted bounds, or gaps that do not fit on both axes. */
bool kd_space(kd_floor floor, kd_point *a, kd_point *b, kd_point gap);

#ifdef __cplusplus
}
#endif
#endif
