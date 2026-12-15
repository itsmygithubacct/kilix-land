# Kilix Land

Kilix Land is a terminal-native crossover room for four Kilix games. Pick a
hero and their three allies arrive with them; talk with the crew, step into
your cast's training range for a five-opponent **Range Trial**, chase medals
and passport stamps, or walk up to the conservatory to tend a real
houseplant that keeps growing while you are away.

Three arcade games share Land's 16 crew members and four playable rivals.
[**Kilix Fighter**](fighter/README.md) takes them into a fighting tournament.
[**Kilix Wrestling**](wrestling/README.md) lets you move in four directions
around the ring, throw a rival into the ropes, dive from a turnbuckle and
win by pin or submission.
[**Kilix Boxing**](boxing/README.md) has a boxing school, timed gym drills,
local two-player bouts and a six-fight championship with instant replays.
Build all three with `make`, then run `./kilix-fighter`, `./kilix-wrestling`
or `./kilix-boxing`.

![The title plaza](docs/title.png)

- **Legend of Kilix:** Kilix, Ember Badger, Beacon Keeper and Hare Courier,
  in the Hearthmarket beacon workshop
- **Chumrunner:** Rook, Cipher, Patch and Mara Velle, in the Null Market
  crew safehouse
- **Kilix Fantasy:** Arden, Mira, Sol and Tamsin, in the Emberlight guild
  common room
- **Pleb Bound:** Pip, Mo, Dot and Beryl, in the Maple Loop repair-library
  workroom

## What's in it

- **Conversations.** Each ally has a first story and a repeat line, and
  something new to say once your crew has cleared its trial: 36 scripted
  exchanges across the four casts.
- **The training range.** Each cast fights with its source game's standard
  attack against that game's real enemy roster, with telegraphed enemy
  attacks you can dodge.
- **The Range Trial.** Press Enter in the range for a countdown and five
  opponents in a row, each tougher than the last, ending with a champion.
  Health carries over and each cleared round heals 25%. Hits score by damage
  and chain into a combo worth up to ×3.0. Dodges, clean rounds and beating
  par add more. The run ends on a results card with a bronze, silver, gold or
  platinum medal, and your top five runs per crew are kept.
- **Records and stamps.** Twelve passport stamps reward talking to everyone,
  knockouts, flawless runs, long chains, dodging and visiting the
  conservatory. The Records screen shows each crew's medal, best combo,
  knockouts and score table.
- **The conservatory.** A real
  [pleb-plant-grower](https://github.com/itsmygithubacct/pleb-plant-grower)
  houseplant lives here, on the wall clock.
- **Presentation.** Title screen, pause menu, settings, a four-page
  how-to-play, fades, hit-stop, screen shake, particles, damage and combo
  numbers, round banners, a low-health pulse, and title, plaza and trial
  music. Leave the title alone for 20 seconds and a demo plays itself.

![A Range Trial against Chumrunner's champion](docs/trial.png)

![The results card and the Records screen](docs/results-and-records.png)

## Requirements

- A terminal with the Kitty graphics protocol: [Kilix](https://github.com/itsmygithubacct/kilix), Kitty, Ghostty or
  WezTerm. The game draws pixels, not characters, and refuses to start
  elsewhere (tmux and plain xterm included).
- Linux or another POSIX system with a C11 compiler, `make` and zlib
  (`build-essential zlib1g-dev` on Debian/Ubuntu).
- The three arcade games use `patch` for their [terminal fixes](cabinet/README.md#targets).
- Python 3 with Pillow for `make test` and the asset tools
  (`python3 python3-pil`).
- Optional: a gamepad on Linux (`/dev/input/js0`–`js3`) and an audio device.
  Without audio the game plays silently.

## What it does

- Puts a protagonist and three allies from one of four Kilix game casts in a
  cast-specific room, with portrait cards and typewriter dialogue (36 scripted
  exchanges in all: 24 first and repeat exchanges and 12 after-trial ones).
- Opens each cast's training range with a real backdrop, a random non-boss
  enemy from that game, and the protagonist's source-game standard attack.
- Hosts a living pleb-plant-grower houseplant in a conservatory that keeps
  growing on the wall clock and saves separately from the standalone game.
- Plays the source games' own sound cues through one mixer, and runs entirely
  offline.

## Build and run

Clone it with its submodules (`git clone --recursive
https://github.com/itsmygithubacct/kilix-land.git`, or
`git submodule update --init --recursive` in an existing clone), then:

```sh
git clone --recursive https://github.com/itsmygithubacct/kilix-land.git
cd kilix-land
make
./kilix-land
```

In an existing checkout without submodules, run
`git submodule update --init --recursive` first. Set `KILIX_LAND_ASSETS` to
the project root if you launch the executable from another directory.
`./kilix-land --version` prints the version; any unknown flag prints the
list of test and render flags.

| Command | What it does |
| --- | --- |
| `kilix games play kilix-land` | install from the catalog if needed, then play |
| `./kilix-land` | run a local build |
| `./kilix-land --version` | print the version |
| `make` | build all three games and the plant's generated assets |
| `make kilix-fighter` | build Fighter on its own |
| `./kilix-fighter` | open the Fighter menu ([controls and modes](fighter/README.md)) |
| `make fighter-test` | test Fighter, its SDK module, terminal startup and art |
| `make kilix-wrestling` | build Wrestling on its own |
| `./kilix-wrestling` | open the Wrestling menu ([controls and modes](wrestling/README.md)) |
| `make wrestling-test` | test the ring, every matchup, championship routes, input, audio, art and saves |
| `make wrestling-video` | record a gameplay video with FFmpeg in `build/wrestling/` |
| `make kilix-boxing` | build Boxing on its own |
| `./kilix-boxing` | open the Boxing menu ([controls and training](boxing/README.md)) |
| `make boxing-test` | test bouts, lessons, gym drills, replays, championship runs and the terminal |
| `make boxing-video` | record a championship run with FFmpeg in `build/boxing/` |
| `make arcade-dist` | bundle Fighter, Wrestling, Boxing, assets and controls for this Linux machine in `build/cabinet/` |
| `make test` | parity check, SDK check, then every headless self-test and render |
| `make sanitize` | rebuild with address and undefined-behavior sanitizers and test |
| `make parity-check` / `make parity-sync` | verify / regenerate data copied from the source games |

### Controls

| Action | Keyboard | Mouse | Gamepad |
| --- | --- | --- | --- |
| Walk / move the aim reticle | WASD or arrows | click the floor | left stick or d-pad |
| Talk, next line, confirm | Enter or Space | click an ally or a line | A |
| Start the Range Trial | Enter in the range | pause menu | A |
| Attack | Z (or J) | left click in the range | X |
| Aim mode (Kilix, Rook) | X (or K) | right click; the reticle follows | Y |
| Reload (Rook) | R | | LB |
| Change crew | C | | Back |
| Pause menu | Escape or P | | Start |
| Back / close | Escape | | B |
| Retry a trial from results | T | click RETRY | RB |
| Help | H or F1 | | |
| Quit | Q or Ctrl-C | | |

Menus take arrows, WASD, the mouse wheel and hover/click, and the stick.
Left and right change a setting's value.

Walk through the right edge of the room to reach the range. Walk up under the
CONSERVATORY marker to reach the plant. In the range, move clear of an
enemy's red target marker before it lands to dodge a shot, and keep your
distance from melee opponents when they start their lunge.

In the conservatory the letters are the plant's care verbs, not movement.
A strip along the bottom names the ones in use, and H opens the full list:

- C check the soil, L lift the pot, W water, F feed, M mist, R rotate,
  P wipe the leaves, T trim, O repot, D empty the saucer, S sleeve in or out.
- K calendar, J journal, B plant label, H the key list.
- Arrows move through lists and the calendar; Enter chooses.
- Escape closes the key list, calendar, journal, or away report first, and
  otherwise walks back out to the crew.

### Settings

![Pause, settings, help and the attract demo](docs/menus.png)

| Setting | Values |
| --- | --- |
| Difficulty | Easy, Normal, Hard. Normal plays exactly like the source games. Easy halves incoming damage, slows enemy wind-ups and recovery, and scores ×0.75. Hard deals 1.5× damage, quickens wind-ups and recovery, and scores ×1.5. Platinum needs Normal or Hard. |
| Master, music, effects volume | 0–10 |
| Text speed | Slow, Normal, Fast, Instant |
| Screen shake, damage numbers, control hints | On / Off |
| Motion | 30 FPS (default) or 60 FPS frames to the terminal |

### Saved progress

Settings, records, stamps, the last crew and conversations heard are saved
to `$XDG_DATA_HOME/kilix-land/progress.txt` (normally
`~/.local/share/kilix-land/progress.txt`). It is a small text file, written
atomically, and a damaged one is repaired value by value rather than
discarded. Without a usable home directory the game still plays but does not
save. The conservatory keeps its own save beside it.

## Usage

![Every selectable cast and its matching dialogue art](docs/casts.png)

Each cast has its own research-grounded background, room title, names, colors,
portraits, and six conversation paths (a first and repeat exchange for each of
three allies), for 24 first and repeat exchanges across the four casts, plus
one exchange per ally that opens only after the crew clears its trial (36 in
all). Switching casts changes the complete scene, and each crew remembers,
across sessions, which of its stories you have already heard.

Kilix uses Legend of Kilix's byte-identical 16×8 player atlas, exact direction
rows, and native 64×64 draw size. Because its authored walk cells all hold one
stride, runtime movement now alternates a planted contact pose, that authored
step, another contact, and a lower-body-only opposite step.

The other three heroes use their games' exact 8×4 character sheets. Arden's and
Pip's down cycles keep every upper-body pixel fixed and alternately lift their
straight idle legs, preventing torso drift, angled walking, and sideways turns.
The authored side idle/walk poses remain oriented per source sheet (Rook faces
left; Arden and Pip face right), with runtime mirrors for the opposite
direction. Pip's upward steps mirror only the lower-body region, so equipment
and torsos stay fixed. Every pose is aligned by its upper-body spine and lowest
opaque foot pixel; held keys feed the fixed 60 Hz simulation directly.

## The conservatory

![The way up from the social room, and the plant inside](docs/conservatory.png)

The conservatory embeds pleb-plant-grower as a library, following that game's
[`docs/EMBEDDING.md`](https://github.com/itsmygithubacct/pleb-plant-grower/blob/main/docs/EMBEDDING.md).
It is the `third_party/pleb-plant-grower` submodule, linked as
`libpleb-plant-grower.a`. Land keeps the terminal, the 60 Hz loop and the
mixer. The plant gets the canvas and the keys while the player is inside.
Everything that knows the plant's internals is in `src/conservatory.c`, and
`src/game.c` only ever sees `LAND_LOCATION_CONSERVATORY`.

- **Time.** Land hands the plant a fresh wall clock, boot clock, boot id and
  local UTC offset on every step. Biology advances once per wall second; on
  each entry the plant reconciles the time spent away and opens on a "while
  you were away" report when anything happened.
- **Saving.** The plant saves when you leave and when Land exits, under
  `$XDG_DATA_HOME/kilix-land/pleb-plant-grower/` (normally
  `~/.local/share/kilix-land/pleb-plant-grower/`). It never reads the
  standalone game's save, and Land ignores the standalone's
  `PLEB_PLANT_CONFIG_HOME` override. Without a usable home directory the
  plant still plays, but it does not persist.
- **Sound.** The plant's 17 cues play through Land's mixer from a bank of
  their own, since the four casts already fill 56 of the mixer's 64 cue slots.
  Plant UI cues use the UI bus; care sounds use the effects bus.
- **Assets.** The plant's sound bank and three procedural atlases are build
  products it keeps out of git. `make` runs the plant's own generators inside
  the submodule, which regenerate them byte for byte, and the submodule's
  `.gitignore` keeps them out of its status.
- **One SDK.** Host and archive share struct layouts, so both must be built
  from one `kilix-game-sdk` commit. Land exports its SDK checkout to the
  archive's sub-make, and `make sdk-check` (part of `make test`) fails if that
  commit differs from the one pleb-plant-grower itself pins. Land refuses to
  start if `pg_state_size()` disagrees with its own `sizeof(pg_state)`.

## Source-game combat parity

Training attacks are defined by the original games rather than a generic
Kilix Land combat formula:

- Kilix swings the rifle butt with Z at any distance. Holding X enters the
  source aiming stance; Z then fires the beam emitter and spends one of eight
  charges. Both use the source frame sequence, duration, and 0.18-second
  cooldown.
- Rook swings the Ares Predator's pistol butt with Z while not aiming,
  using his source Close Combat score and adjacent-cell rule. Holding X
  raises the pistol and Z fires it. Its source range/optimal-range hit chance, 12-round
  magazine, 20-round reserve, 15–18 raw damage, enemy armor, and minimum-one
  rule are all retained.
- Arden can always complete a full Bronze Blade swing. His current 17
  physical attack combines with Attack's power 13 and level bonus, then
  applies enemy defense, the source 95–105% roll, and its 1-in-16 critical.
  The renderer stitches the authored sword tip and slash trail across its
  atlas boundary so the entire blade remains visible.
- Pip can always swing the Bent Bat. In reach, Bash uses the live center,
  bounce, or double timing pattern from the selected Pleb Bound enemy. Bash
  retains Pip's current accuracy and critical chance, the grade bonuses,
  enemy evasion/defense, ±2 variance, and the source 1.5× critical.

Chumrunner, Kilix Fantasy, and Pleb Bound now route their own battle commands
through named versions of those same standard-attack calculations and retain
a short native action-pose state. Their enemy turns now retain the same
source damage/defense rules while exposing attacker, target, impact, and hurt
presentation. Legend of Kilix extends its rifle-butt/laser state machine with
dodgeable room-enemy target locks and knockout recovery. This keeps both sides
of combat testable in the main games as well as in Kilix Land.

### How parity is maintained

Kilix Land does not link the four complete game executables at runtime. Its
real-time room and training adapter lives in `src/game.c`, while the source
games remain authoritative for their rosters and combat data.
`tools/sync_source_parity.py` reads Legend of Kilix's combat constants plus the
Chumrunner, Kilix Fantasy, and Pleb Bound campaign files, generates
`src/source_parity.h`, copies all 17 source-owned
character/portrait/training/enemy assets byte-for-byte, refreshes their
dimensions and manifest hashes, and imports 49 native UI/combat cues from the
four games. Audio remains source-owned and byte-identical after the sync.

Every one of those reads goes through each source game's **published main**
(`origin/main`), never its working tree or whichever branch is checked out,
and the generated header records the four source commits it was built from.
A game part-way through an art or balance pass has files on disk, and often
commits on a work branch, that its own main has not accepted yet; without
this rule Land silently ships them, which is exactly how Arden's cast once
arrived here as unfinished 16×24 placeholder art. It also keeps every recorded
source commit fetchable by anyone with access to that game. Two cues predate
the same rule: Kilix Fantasy and Pleb Bound had no published `enemy_attack`
sound when it was introduced, so Land maps each game's attack swing to its
enemy turn.

A source game may also change the shape of its art, not only its numbers.
Land therefore declares each atlas's own column/row layout, and the check
fails whenever a copied sheet no longer divides into it — which is what a
source-side raster change looks like from here.

After a source game publishes to its main, fetch it and update Land:

```sh
git -C ../<source-game> fetch origin main
make parity-sync
```

The tool never touches the network, so `origin/main` is only as fresh as the
last fetch. A source game present without that ref fails the check rather
than skipping it.

`make test` begins with `make parity-check`, so stale generated data, copied
art, or manifest hashes fail immediately instead of silently drifting. Kilix
Land uses Legend of Kilix's ordinary source-atlas enemies as rapid one-hit
range targets. Spatial telegraphs, free 2D reticle movement, rapid respawns,
and one-player knockout recovery are Land presentation adapters around the
source calculations.

## Verify

```sh
make test
```

The [Fighter tests](fighter/README.md#development) run alongside Land.
They exercise all 400 ordered fighter pairs, every Arcade route, keyboard
and controller events, an isolated pseudoterminal, offline stereo mixing
and the sprite sheets. Fighter renders go to `build/fighter/preview/`.

The [Wrestling tests](wrestling/README.md#development) cover four-way movement,
all 400 pairings under each of the three rules, throws, rope breaks, reversals,
pin and submission timing, seven practice drills and all 20 championship
routes. Screenshots go to `build/wrestling/preview/`.

The [Boxing tests](boxing/README.md#development) play all 400 matchups,
complete the eight lessons with every boxer, score gym medals and check
knockdowns, judges, corners, replay and reloads. Screenshots go to
`build/boxing/preview/`.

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

Fighter, Wrestling and Boxing share [the arcade code](cabinet/README.md), game-kit,
the asset loader and [kilix-duel](modules/kilix-duel/). The build uses the
SDK copy of the latter when it includes floor movement, falling back to
the source copy in this tree. See [Fighter](assets/fighter/README.md),
[Wrestling](assets/wrestling/README.md) and [Boxing](assets/boxing/README.md)
for art and music provenance.

Clone with `--recurse-submodules`, or run
`git submodule update --init --recursive` in an existing checkout. The
top-level Makefile builds and links these libraries directly. Graphics
provenance is recorded in [`assets/graphics/README.md`](assets/graphics/README.md).

## License

The source code is MIT ([LICENSE](LICENSE)). Everything under `assets/` is
CC BY-NC-SA 4.0 ([assets/LICENSE](assets/LICENSE)); where each asset came
from is in [assets/PROVENANCE.md](assets/PROVENANCE.md). Changes are listed in
[CHANGELOG.md](CHANGELOG.md).
