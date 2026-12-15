# Changelog

## Unreleased

### Added

- Kilix Boxing brings the 20-character cast to four rings. It includes
  eight guided lessons, four timed drills, free sparring, exhibition and
  local bouts, a six-fight championship, corner choices and instant replay.
  Each boxer has 32 poses, a signature punch and an unlockable ending.
- The shared renderer can load two pose sheets per character from one
  game and recolor gloves for the blue corner. The asset checks, video
  recorder and Linux package now include Boxing.
- Kilix Wrestling adds four-way ring movement, a resumable five-match tour,
  CPU and local matches, a practice gym, three rule sets, pins and submission
  holds. All 20 characters return with new poses, finishers and endings.
- Fighter and Wrestling now share the cast, controls, renderer, host, audio
  playback and authoring tools in `cabinet/`. The `kilix-duel` module now
  handles floor bounds, edge contact, range and separation on two axes.
- `make arcade-dist` builds a local Linux archive with all three arcade games,
  their assets, a control guide and license files.
- Kilix Fighter runs as a second executable from the same repository.
  Twenty fighters from four worlds compete in Arcade, Versus CPU, Local
  Versus and Training. The game includes original art and music, separate
  records, an in-game move list and an attract mode.
- A reusable `kilix-duel` module provides input buffering, move phases,
  mirrored collision and round scoring. A compatible SDK checkout can
  supply it directly. The conservatory's existing SDK pin stays in place.
- Headless match tests, terminal negotiation tests, deterministic renders,
  an optional balance report and an optional gameplay video target.

### Fixed

- In Wrestling, Esc opens the pause menu and closes it again. Q is unbound.
  Repeated Esc presses on the title screen leave the game open.
- Fighter now draws the same menu paint flecks in GCC and Clang builds.
- Starting in a terminal that is still opening its tab no longer fails:
  the graphics probe waits three seconds and runs once more when the
  reply comes late, so `kilix games play` reaches the title screen.
- Arden no longer towers over the other heroes on the title screen. The
  title draws small pixel-art sheets at the largest whole-number scale that
  fits the line-up (Arden's 16x24 cell at 3x instead of 4x) and smooths
  their outlines with a Scale3x/Scale2x pass instead of plain blocks. Rooms
  and the Range Trial keep the source game's size.

### Changed

- The conservatory covers the embedded plant's toolbar and help copy.
  Both were drawing at once, so the plant's hint line showed through
  Land's strip and the key card.
- Source parity follows Legend of Kilix's published main again, including
  the ally and enemy sheets that grew by extra rows of the same 64×64 cells
  (4×16 allies, 6×28 enemies). Land still draws the original ally row and
  the first 18 enemies. The thirteen legend cues match that main. Combat
  constants are unchanged, and Land's own cue gains are unchanged.
- The conservatory follows pleb-plant-grower's current main. A first visit
  still opens on the seeded plant, so Escape leaves the room; the species
  chooser belongs to the standalone game. Land and the plant share one
  kilix-game-sdk commit.
- Source parity follows the source games' published mains again. Legend and
  Pleb Bound had published new cue bytes; the copied waves and the parity
  header match those commits. Combat constants are unchanged.
- Land's own sounds are balanced against the source games' cues. Menu
  select, back and move are 3-6 dB louder (they sat well under the source
  confirm sounds), the countdown and combo chimes 4-5 dB louder, and the
  fanfare and go about 3 dB louder. The title, room and trial loops now
  play at one loudness instead of differing by up to 3 dB. The audio test
  holds every cue and loop to its measured level.
- `tools/gen_land_audio.py` runs about three times faster and writes the
  same bytes as before for unchanged settings.

## 0.5.0 — 2026-12-02

The overhaul: Kilix Land becomes a complete game around its crossover room.

### Added

- **Range Trial.** Press Enter in any training range for a countdown and
  five opponents from that game's roster, each tougher than the last, with a
  champion in the final round. Health carries between rounds, and each clear
  heals 25%. Scoring comes from damage, a combo multiplier up to ×3.0,
  dodges, clean rounds, a time bonus against par and a flawless bonus. Every
  run earns a bronze, silver, gold or platinum medal, and each crew keeps its
  top five scores.
- **Difficulty.** Easy, Normal and Hard. Normal keeps the source games'
  numbers exactly.
- **After-trial conversations.** Each ally has one new exchange, offered once,
  after the crew clears its trial.
- **Title screen** with original plaza art, emblem, the four heroes and a
  rippling logo. An **attract demo** plays a talk and a trial by itself after
  20 idle seconds.
- **Pause menu, settings, a four-page how-to-play, records, and a results
  card** with a medal pop-in and a score count-up.
- **Twelve passport stamps**, with toasts when earned and a stamp board in
  Records.
- **Saved progress** in `$XDG_DATA_HOME/kilix-land/progress.txt`. It holds
  settings, scores, medals, stamps, knockouts, the conversations heard and the
  last crew, written atomically and repaired rather than discarded when
  damaged. *Continue* resumes the last crew.
- **Mouse.** Hover and click every menu and use the wheel. Click to walk, or
  click an ally to walk over and talk. Click to attack. Right-click to aim, and
  the reticle follows the pointer.
- **Gamepad** on Linux joysticks: stick and d-pad, A/B/X/Y, LB, RB, Back and
  Start.
- **Juice.** Hit-stop, screen shake, sparks and rings, KO bursts, damage,
  combo, miss and dodge numbers, round banners, a low-health pulse, fades,
  and drifting motes on the title and in the rooms.
- **Music and cues.** Title, plaza and trial loops, plus menu, stamp,
  fanfare, countdown, go and combo sounds. All are synthesized by
  `tools/gen_land_audio.py`, with master, music and effects volumes.
- **Settings:** text speed, screen shake, damage numbers, control hints, and
  30 or 60 FPS output.
- **Tests:** `--trial-test`, `--progress-test`, `--app-test` (input
  mapping and the whole app flow, tick by tick), and `--app-render-test`
  (22 frames at three sizes). All are part of `make test`.
- `tools/make_docs_screens.py`, `assets/PROVENANCE.md`, this changelog, and
  GitHub Actions CI running `make test` on a recursive checkout.

### Changed

- Escape in the crew room opens the pause menu instead of quitting. Q and
  Ctrl-C still quit from anywhere.
- The header's control strip is right-aligned and shorter. It gives way to the
  cast menu, the trial's score line and the demo.
- HUD fixes: player and enemy panels no longer overlap their meters, Pip's
  timing label clears its bar, and the cast menu's crew line no longer
  overflows.
- Each crew remembers which stories you have heard, across sessions.

## 0.4.0 — 2026-10-21

- The conservatory: pleb-plant-grower is embedded as Land's third location.
- Source parity follows the source games' published `main`.
- Room and range text fit Land's glyphs.

## Earlier

- 2026-07-27 onward: the four-cast crossover room, per-cast rooms and
  dialogue, source-game training ranges with parity-checked combat, art and
  audio, and the unified Kilix game SDK.
