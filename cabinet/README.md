# Shared arcade code

[Kilix Fighter](../fighter/README.md), [Kilix Wrestling](../wrestling/README.md)
and [Kilix Boxing](../boxing/README.md) have separate executables, rules and
saves. They use the same 60 Hz host, 960×540 drawing surface and roster.
This code stays in the Land repository because it depends on the game's
characters, asset names and controls. The geometry and input primitives in
[kilix-duel](../modules/kilix-duel/) can also be used by other SDK clients.

| Files | Responsibility |
| --- | --- |
| [cast.h](cast.h), [cast.c](cast.c) | The 16 Land crew members, four rivals, portraits, palettes and base attributes |
| [host.c](host.c), [controller.c](controller.c) | Kilix game-kit lifecycle, release events, two gamepads, pointer mapping, resize, focus, CLI and save lifetime |
| [canvas.c](canvas.c), [letter.c](letter.c) | Atlas loading, mirrored sprites, color filters, clipped spans, optional cached layer and display type |
| [mix.c](mix.c), [record.c](record.c) | Scene and effect buses, stereo positioning, optional frame and PCM recording |
| [bank.py](bank.py), [synth.py](synth.py), [pack.cpp](pack.cpp) | Manifest checks against Land's cast, music synthesis and pose packing |

Each game supplies a [driver](host.h), a sound bank and its own state
machine. The host resolves data relative to the executable. Headless runs
use the same draw path and never open the terminal or write user data.
Each video tick sends one RGBA frame to FFmpeg and 735 stereo sample frames
to the temporary PCM file. The menu and match inputs live in the respective
game's `tools/showcase.c`.

A game can supply a second set of poses by using a common atlas prefix
in its own manifest or by borrowing the Fighter cast. Boxing uses the
`motion-` prefix and enables the blue ink filter when drawing its second
corner. Wrestling supplies the Fighter bank for its shared poses.

## Targets

Run `make cabinet-test` to check the shared duel code and compare 4,096
randomized integer fills against soft-raster. The arcade game test targets
also launch each executable on a pseudoterminal and check that it restores
terminal modes. `make test` includes Land and all three arcade games.

The default build uses the same SDK revision as the conservatory.
It needs `patch` to apply `cabinet/terminal.patch` to private copies of
the pinned framebuffer and input sources in `build/cabinet/terminal`.
This keeps normal exits free of stray graphics commands, preserves
recovery after an interrupted write and maps the top left Kilix pixel to
(0, 0). Supplying a different `KILIX_GAME_KIT_DIR` uses that kit directly.

A newer SDK containing `kilix-duel/include/kilix_duel_floor.h` can supply
the common module directly. To test only that module in a clean build,
set `KILIX_DUEL_DIR=/path/to/kilix-game-sdk/kilix-duel`. The compatible
source in `modules/kilix-duel` matches SDK commit `5129371`.

On Linux, `make arcade-dist` checks the three asset banks, installs stripped
executables and their runtime files in a temporary directory, runs each
game there, then writes a local archive and SHA-256 file in
`build/cabinet/`. It uses GNU tar, install, strip, gzip and sha256sum.
The [player guide](PLAY.md) is the archive's README.
