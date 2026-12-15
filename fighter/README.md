# Kilix Fighter

![Kilix, Rook, Arden and Pip on the Kilix Fighter title screen](../docs/fighter/title.jpg)

Pick anyone from Kilix Land's four crews or take the part of a rival.
A match is first to two rounds. Every character and stage is available
from the start.

## Play

From the root of a recursive Kilix Land checkout, run

```sh
make kilix-fighter
./kilix-fighter
```

For a new checkout, run `git submodule update --init --recursive` first.
Build with a C11 compiler, GNU Make, `patch`, zlib development headers
and POSIX threads. Play in Kilix or another terminal supporting Kitty graphics and
keyboard press/release events. A 960×540 viewport or larger gives the
clearest text. The image fits the available space as the window resizes.

Use arrows or WASD and Enter in menus. Hand selects and Foot goes back.
Pointer clicks also work. **F1** opens the move list, **P** or **Esc**
pauses a match. Choose **Quit** from the main menu to exit. **Q** is unbound.
The title starts a CPU exhibition after
25 seconds of inactivity. Press a key to return.

| Action | Player 1 | Player 2 | Gamepad |
| --- | --- | --- | --- |
| Walk, jump, crouch | A/D, W, S | Left/Right, Up, Down | Left stick or D-pad |
| Hand | F | J | A |
| Foot | G | K | B |
| Signature | H | L | X |
| Guard | R | I | Y |
| Pause | P or Esc | P or Esc | Start |

Solo play accepts either layout. Local versus uses both layouts on one
keyboard or two Linux gamepads. See the [controller setup](../cabinet/PLAY.md)
for joystick selection and button remapping. Use `--no-pads` to disable polling.

## Try a combo

In Training, walk close to the other fighter, release the direction and
press **F**, then **G**, then **H** as each hit lands. The game buffers
short taps through hit-stop. Use **M** (LB) to cycle the partner between
standing, high guard, low guard and CPU control. **V** (Back) shows body,
attack and projectile boxes. **T** (RB) resets positions. Hold left or right
while resetting to practice at that wall. Life and power
refill during idle time.

- **Forward + Hand** gives a cross. **Down + Hand** launches the opponent.
- **Down + Foot** sweeps. Jump, then press either attack for an air move.
- **Hand + Foot** at close range throws a guarding opponent. Two
  simultaneous throws break apart.
- Double-tap left or right to dash. Backdashes offer a short evasion window.
- Hold Guard or move away to block. Guard low against sweeps and stand
  against aerial attacks. The thin strip under life shows guard strength.
  A well-timed tap of Guard parries and refills that strip.
- Your signature appears above the lower meter. It has a short cooldown.
  With a full meter, the next grounded signature consumes it for a super.

![Rook and Kestrel Guard fighting in Null Market](../docs/fighter/nullmarket.jpg)

## Choose a mode

**Arcade** takes you through one challenger from each world and a final
match against your home rival. Choose a rival to face the home hero in
the final. The starting difficulty applies through the entire run. A loss or
a restart after the first bell counts as one continue and keeps 75% of the
score. Leaving an unfinished run asks for confirmation. Clearing the circuit unlocks
a short character ending and marks the portrait in gold. Records keep
the eight highest clears by fighter and difficulty.

**Versus CPU** and **Local versus** let you choose both fighters and any
stage. Mirror matches use player markers and a blue tint on player two.
Rematches keep the set count. **Training** has no time limit.

Choose Easy, Normal or Hard and 45, 60 or 99 seconds under Options. On
timeout, the greater percentage of starting life wins. Ties replay the
round. Reduced motion turns off shake, the full-screen hit flash, idle
bobbing, stage particles and dash trails.

![The 20 fighters arranged by world](../docs/fighter/select.jpg)

| World | Land crew | Playable rival | Stage |
| --- | --- | --- | --- |
| Legend of Kilix | Kilix, Ember Badger, Beacon Keeper, Hare Courier | Blackfrost Ram | Hearthmarket |
| Chumrunner | Rook, Cipher, Patch, Mara Velle | Kestrel Guard | Null Market |
| Kilix Fantasy | Arden, Mira, Sol, Tamsin | Glass Golem | Emberlight |
| Pleb Bound | Pip, Mo, Dot, Beryl | Vice Principal of the Moon | Maple Loop |

## Files and settings

- Fighter's settings and records use `$XDG_DATA_HOME/kilix-fighter/records.kf`,
  falling back to `~/.local/share/kilix-fighter/records.kf`. Land's progress
  is independent. Unreadable or unrecognized records are left intact.
  Use `--no-save` to skip all state access.
- Set `KILIX_FIGHTER_ASSETS` to a directory containing Fighter's
  `manifest.json`, `art/` and `audio/` to override the built-in search.
  By default, the executable finds `assets/fighter` beside it, then
  `../share/kilix-fighter`. All textures and sounds ship in the repository.
- The mixer can use `pacat`, `pw-play`, `aplay` or `play`. The game
  works without a sound device. Use `--no-audio` to skip audio entirely.

## Development

The C11 simulation advances 60 fixed ticks per second. [cast.c](../cabinet/cast.c)
defines the roster, [moves.c](src/moves.c) defines the techniques and
[bout.c](src/bout.c) resolves the same inputs for human and CPU players.
[kilix-duel](../modules/kilix-duel/) supplies the shared command queue,
tap history, timing, collision and round accounting. The game kit handles
the terminal, fixed-step loop, input, audio, score table and state store.
The [shared arcade code](../cabinet/README.md) draws `kilix-assets` atlas
regions onto a soft-raster canvas and drives input and stereo playback
for both Fighter and [Wrestling](../wrestling/README.md).

The pinned SDK is shared with Land's plant archive. The build picks up
`kilix-duel` from SDKs with `kilix_duel_floor.h` and otherwise builds the copy
under `modules/`. Use `KILIX_DUEL_DIR=/path/to/kilix-game-sdk/kilix-duel`
to test another copy. Start from a clean build when switching SDK trees.

| Command from the repository root | What it does |
| --- | --- |
| `make fighter-test` | Checks assets, the duel module, combat, 400 CPU sets, routes, inputs, saves, offline audio, rendering and a real pseudoterminal |
| `make fighter-preview` | Writes 20 PPM screen captures to `build/fighter/preview/` |
| `make fighter-video` | Uses FFmpeg with libx264 and AAC to capture game frames and the stereo mix into `build/fighter/kilix-fighter.mp4` |
| `make fighter-balance KF_REPEATS=100` | Simulates 38,000 non-mirror sets and reports each matchup |
| `./kilix-fighter --headless 1800` | Runs 30 seconds of simulated play with a sampled render checksum |
| `./kilix-fighter --demo --no-save` | Starts a live exhibition and returns to the menu |
| `make test` | Tests all four games, including Land's conservatory |
| `make sanitize` | Rebuilds and tests with Clang address and undefined-behavior sanitizers |

See the [asset notes](../assets/fighter/README.md) for character sources,
the sprite grid, music generation and hash checks.
