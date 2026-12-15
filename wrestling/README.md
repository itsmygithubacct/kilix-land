# Kilix Wrestling

![Kilix leaps toward Blackfrost Ram](../docs/wrestling/title.jpg)

Wrestle as any of Kilix Land's 16 crew members or four rivals. Walk around
an opponent, catch them off the ropes, force a submission or hold them
down for three. Every wrestler and arena is available from the first match.

## Play

From the root of a recursive Kilix Land checkout, run

```sh
make kilix-wrestling
./kilix-wrestling
```

For a new checkout run `git submodule update --init --recursive` first.
Building requires GNU Make, `patch`, a C11 compiler, POSIX threads and zlib headers.
Open a Kilix or Kitty tab outside tmux for graphics and keyboard release
events. A full-screen tab makes the ring and timing meters easier to see.

**For a quick first pin**, choose Practice, accept the default opponents
and arena, then hold D until you meet Blackfrost Ram. Press G to grapple,
G again to slam, then G as the Ram lands. Watch the referee count to three.
Press T to reset. This time try W + G during the grapple for a suplex.

Press **Esc** in a match or practice to open the pause menu. Press Esc
again to resume, or choose **Main menu** and then **Exit** to quit.
Q is unbound.

Use the arrows or WASD in the menus. Enter, Space or Strike confirms a
selection. Esc or Grapple goes back. You can also click menu items. F1
opens the guide. An idle title starts a demonstration after 25 seconds.
Press Esc to return to the menu.

| Action | Player 1 | Player 2 | Gamepad |
| --- | --- | --- | --- |
| Walk the mat | WASD | Arrows | Left stick or D-pad |
| Strike | F | J | A |
| Grapple or pin | G | K | B |
| Dropkick, dive, finisher or submission | H | L | X |
| Guard or reverse | R | I | Y |
| Pause | P or Esc | P or Esc | Start |

Either keyboard layout works in solo play. Two players can share a
keyboard or use two Linux gamepads. The table assumes the usual Xbox-style
button order. [Controller setup](../cabinet/PLAY.md) explains remapping.
Use `--no-pads` to turn off joystick polling. Strike or Enter skips the
walk-in and advances the verdict after the referee's call.

![The twenty-character roster](../docs/wrestling/select.jpg)

## Work the ropes

**Move in depth.** Up takes you to the far ropes and down brings you toward
the camera. Combine directions for diagonal movement. Double-tap a direction
and hold it to run. Match your opponent's depth before grabbing. You can
sidestep a dive after the attacker commits to a landing spot.

**Build hype.** Chain three strikes for a chop, forearm and big boot. Strike
while running for a clothesline. Press the special button in a corner to
dive, or use it on the open mat for a dropkick. When the gold hype bar
fills, press the special button next to a standing rival for your finisher.

**Defend.** Hold guard to block strikes, or tap just before contact to
counter. A grapple beats a held guard. If caught in a grapple, wait until
the marker reaches the green part of the reversal bar, then tap guard.
You get one attempt per throw.

**Grapple.** Press G or K up close. Choose a follow-up while the wrestlers
are locked together. A quick second input during the reach also works.

| Follow-up | Result |
| --- | --- |
| Grapple again | Body slam |
| Up + grapple | Suplex behind you |
| Down + grapple | Power bomb with a longer reversal window |
| Strike | Knee smash, leaving time to follow up |
| Direction + special | Irish whip toward the chosen ropes. Strike as your rival rebounds |
| Guard at full hype | Spend the bar on a finisher |

![Rook and Kestrel Guard in the Grid Dome](../docs/wrestling/grid.jpg)

## Win a fall

After a knockdown, move close and choose a pin, a submission or one extra
elbow drop with Strike. **Hold down as you start either hold** to pull a
rival away from the ropes. A hold started on the ropes breaks automatically.

**Pin.** Press Grapple. The defender can tap Strike once per count as the
white marker crosses the green zone. Lower stamina shrinks that zone.
Missing the first attempt still leaves two chances. The third count wins.

![The referee counts a pin](../docs/wrestling/pin.jpg)

**Submission.** Press the special button beside a downed opponent. Both
players tap the indicated direction once on each beat. Each direction
appears once. The attacker wins by filling the meter with their color.
The defender escapes by keeping the meter from filling for four beats.
Good timing can save a defender even at zero stamina.

![A submission in the Sky Spire](../docs/wrestling/pressure.jpg)

## Modes and records

- **Championship** starts with a qualifier, visits the three other worlds
  and returns home for a title match. Each of the 20 wrestlers has a
  finisher, a victory line and an ending. Resume a tour from the title menu.
  The opening bell saves a checkpoint. A loss, restart or departure during
  play counts as one retry and costs ten percent of the score. A win or draw
  replaces that checkpoint without the penalty. Changing wrestlers asks for
  confirmation and replaces the saved tour at the next opening bell.
- **Exhibition** pits you against the CPU. **Two players** uses two local
  control layouts. Choose both wrestlers, highlight a venue, then use left
  or right to change the rules. Rematches keep the set score.
- **Practice** supplies unlimited time and full hype. Seven drills teach
  depth, throws, whips, finishers, pins, dives and submissions. Press Enter
  or cycle M (LB) to **Coach** for three defensive drills. Tap Strike in
  green to kick out, tap Guard in green to reverse, then hold Guard to block
  a chop. Missed drills repeat. Enter or LB returns to free practice.
  M cycles partners. V (Select) shows input and range. T (RB) resets the
  current drill and keeps completed drills.
- **Trophy room** keeps the best eight championship scores, titles by
  wrestler and lifetime player-one wins, pins and reversals. The gym and
  attract mode leave your record untouched.

| Rules | Winning condition |
| --- | --- |
| One fall | First pin or submission |
| Best of three | Win two falls. Each fall starts with a fresh clock |
| Iron match | Most falls before the clock expires. Equal scores draw |

When a one-fall or best-of-three clock expires, the higher fraction of
stamina wins. Damage dealt in that fall breaks a tie. A committed hold or throw
plays out before the decision. Settings offer Rookie, Pro and Legend CPU
skill, a 60, 120 or 180 second clock, separate music and sound levels,
motion effects and hints.

| Practice inputs | Coach kick-out |
| --- | --- |
| ![The practice gym and input display](../docs/wrestling/practice.jpg) | ![Strike in green to escape the coach's pin](../docs/wrestling/escape-coach.jpg) |

## Files

Records and settings live in `$XDG_DATA_HOME/kilix-wrestling/tour.kw`
or `~/.local/share/kilix-wrestling/tour.kw`. Invalid saves are left
intact. Use `--no-save` for a temporary session. Audio can use pacat,
pw-play, aplay or play. Use `--no-audio` for silent play.

Keep `assets/wrestling` and `assets/fighter` beside the executable. The
game also searches `../share/kilix-wrestling` and `../share/kilix-fighter`.
`KILIX_WRESTLING_ASSETS` and `KILIX_FIGHTER_ASSETS` override these roots
independently. Each directory must contain its own manifest.

## Development

The simulation runs at 60 ticks per second. [mat.c](src/mat.c) tracks the
round and the two wrestlers. [moves.c](src/moves.c) resolves movement and
contact. [holds.c](src/holds.c) controls paired poses, throws, pins and
submission prompts. [cpu.c](src/cpu.c) supplies the same actions available
to players. [tour.c](src/tour.c) manages the screens and campaign.

The [shared arcade code](../cabinet/README.md) supplies the cast, input,
graphics, host and mixer. [kilix-duel](../modules/kilix-duel/) handles
buffering, timing, footprint separation and floor bounds. The arena uses
separate values for width, depth and elevation. Headless runs and gameplay
capture use the normal rules and renderer.

| Command from the repository root | Result |
| --- | --- |
| `make wrestling-test` | All 400 matchups under all three rules, championship routes, controls, saves, sound, artwork, modules and terminal tests |
| `make wrestling-balance KW_REPEATS=25` | 10,000 matches including mirrors, with win and move statistics |
| `build/wrestling/test-balance 25 2 0` | After the previous build, compare Legend and Rookie |
| `./kilix-wrestling --headless 1800` | Thirty seconds of simulated play and a sampled render checksum |
| `./kilix-wrestling --demo --no-save` | Live CPU match, followed by the menu |
| `make wrestling-preview` | 32 PPM screenshots in `build/wrestling/preview/` |
| `make wrestling-video` | Menu and match footage with the stereo mix in `build/wrestling/kilix-wrestling.mp4`. Requires FFmpeg with libx264 and AAC |
| `make arcade-dist` | Local Linux archive containing both arcade games in `build/cabinet/` |
| `make test` | Land, Fighter, Wrestling and the conservatory |
| `make sanitize` | Isolated Clang address and undefined-behavior sanitizer run |

See the [asset notes](../assets/wrestling/README.md) for the pose grid,
source references, music generation and hash checks.

![Kilix earns the championship belt](../docs/wrestling/champion.jpg)
