# Developing Kilix Land

What the test suite checks and how the shared libraries are wired in. The same text as the [README](../README.md)'s Verify and Shared libraries sections; change both together.

## Verify

```sh
make test
```

The [Fighter tests](../fighter/README.md#development) run alongside Land.
They exercise all 400 ordered fighter pairs, every Arcade route, keyboard
and controller events, an isolated pseudoterminal, offline stereo mixing
and the sprite sheets. Fighter renders go to `build/fighter/preview/`.

The Land test suite checks:

- that Land and pleb-plant-grower build from one `kilix-game-sdk` commit;
- menu wrapping, cast confirmation, all four cast profiles, and all 36
  dialogue scripts: 24 first/repeat exchanges and the 12 offered after a
  cleared trial;
- the Range Trial: rosters, toughness, combo, medal rules, the countdown
  freeze, failing back to free practice, difficulty ordering, and the demo
  pilot clearing every crew's trial deterministically on Normal and Easy;
- saved progress: score tables, stamps, an atomic byte-identical round
  trip, damaged files repaired, and the world restored from a save;
- mouse hit-testing of every title row at 800x450, 960x540 and 1280x720,
  with the frame at the window's corner and at an offset origin;
- all eight gamepad buttons (A B X Y LB RB Back Start), each to exactly its
  action, and the d-pad's hat axes;
- input from keys, the mouse and a gamepad, and the whole app flow driven
  tick by tick: title, settings persisting, help, pause freezing the world,
  click-to-talk, a full trial into results and records, Continue after a
  restart, and the attract demo leaving progress untouched;
- 22 headless frames of every screen at 800x450, 960x540 and 1280x720
  under `build/app-render-test/`, and every title hero standing at a
  whole-number scale no taller than the line-up;
- the conservatory door for every cast: entering only through the marked
  stretch of wall, the room standing still inside, and Escape returning the
  player beneath it;
- all 25 runtime graphics resources—including four social backgrounds, four
  source-game training backdrops, four enemy atlases, and the generated
  in-memory mirror cells;
- all 49 source-game WAV cues, all 17 plant cues, and Land's 8 cues and 3
  music loops through an offline mixer render, with Land's cues and loops
  held to their measured loudness;
- headless menu, room, and dialogue scenes;
- room and dialogue output for every cast under `build/cast-preview/`;
- source-enemy and in-progress attack output for every training range under
  `build/training-preview/`;
- 128 simulation-driven walking frames covering all four directions for every
  cast under `build/walk-preview/`;
- a conservatory session against a fixed clock and a private data root: Escape
  routing, a care verb and its sound, wall-clock aging, a byte-identical
  reload, three days away reconciled, a first run creating Land's data
  directory, and play without one;
- the door, the plant, its key list and calendar, and the plant at 800x450
  and 1280x720 under `build/conservatory-preview/`.

`python3 tools/make_docs_screens.py` rebuilds the screenshots in `docs/` from
those renders.

`make sanitize` rebuilds with clang's address and undefined-behavior
sanitizers, with leak detection on, and runs the same suite.

## Shared libraries

The shared libraries come from one recursive submodule,
`third_party/kilix-game-sdk`; `git submodule status` shows its pinned
revision. The conservatory's game is a second submodule,
`third_party/pleb-plant-grower`, pinned to a commit that uses the same SDK
revision. The four libraries Land builds against are reached through
symlinks beside it:

| Path | Target |
| --- | --- |
| `third_party/kilix-game-kit` | `kilix-game-sdk/kilix-game-kit` |
| `third_party/kilix-top-down-engine` | `kilix-game-sdk/kilix-top-down-engine` |
| `third_party/kilix-assets` | `kilix-game-sdk/kilix-assets` |
| `third_party/kilix-ui` | `kilix-game-sdk/kilix-ui` |

Fighter shares game-kit and assets. Its [duel module](../modules/kilix-duel/)
builds from the SDK when present or from the included source copy.
See [Fighter asset provenance](../assets/fighter/README.md) for its art and audio.

Clone with `--recurse-submodules`, or run
`git submodule update --init --recursive` in an existing checkout. The
top-level Makefile builds and links these libraries directly. Graphics
provenance is recorded in [`assets/graphics/README.md`](../assets/graphics/README.md).
