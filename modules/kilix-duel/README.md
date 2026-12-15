# kilix-duel

Small C11 building blocks for a two-sided, fixed-tick game. The caller owns
all memory and chooses tick rate, units, controls, moves, scoring and art.
There is no runtime dependency on the renderer or terminal.

```make
include $(KILIX_DUEL_DIR)/mk/kilix-duel.mk
CPPFLAGS += $(KILIX_DUEL_CPPFLAGS)
game: game.o $(KILIX_DUEL_LIB)
	$(CC) $(CFLAGS) -o $@ $^
```

The archive defaults to `build/libkilix-duel.a` inside this component.
Set `KILIX_DUEL_BUILD_DIR` before including the fragment to put it in
a consumer's build tree. The fragment preserves the consumer's default goal.
Run `make test` or `make sanitize` in this directory to exercise it.

## Integrating a tick

1. Zero-initialize a `kd_buffer` and a `kd_history` per actor. Record tap
   edges with `kd_record`. For a dash, check `kd_sequence` for two matching
   edges within your chosen number of ticks.
2. Use `kd_push` with a nonzero command ID, the input context at the
   time of the press and a positive lifetime. Find a legal command in
   `items[0..count)` and consume it with `kd_take`. The oldest entry
   drops first on overflow.
3. Ask `kd_frame` for the phase of a move, starting at elapsed tick zero.
   Use `kd_separate` to resolve two horizontal centers against the walls.
   Call `kd_world` for each local box, with direction +1 or -1. Determine
   simultaneous contacts with `kd_overlap` before applying any reactions.
   Edges that merely touch have no overlap.
4. Call `kd_advance` and `kd_age` once per active tick. Freeze both during
   hit-stop if input should survive the pause.
5. Initialize `kd_rounds set = {.target = 2};` for a first-to-two set.
   Call `kd_round_end` once per completed round. The higher integer wins.
   Equal scores count as a draw. `kd_winner` returns -1 until a player wins
   the set, after which the result is stable.

See [the header](include/kilix_duel.h) for bounds and
[the tests](tests/check.c) for runnable examples. Distributed under the
[MIT license](LICENSE).

## Movement on a floor

For games with depth, include [kilix_duel_floor.h](include/kilix_duel_floor.h).
Use separate coordinates for the floor and elevation. On each tick
`kd_walk` applies an integer displacement and returns the edges the
actor moved into. For example, reverse the horizontal velocity only
on `KD_LEFT | KD_RIGHT`. A step parallel to the wall is free.
`kd_edges` tests proximity even at rest. `kd_in_range` gates actions on
both axes. `kd_space` separates two footprints along the axis of least
relative overlap so actors can pass on either side of one another.
The caller supplies speed, depth scale and inclusive center bounds.
