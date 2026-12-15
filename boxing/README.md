# Kilix Boxing

![Kilix and Rook meet under the lights](../docs/boxing/title.jpg)

Take any of the 16 crew members or four rivals from Kilix Land to the
world title. All 20 boxers, four rings and six gym activities are open
from the start. Play solo or share a keyboard or two gamepads locally.

## Play

From a recursive checkout of Kilix Land, open a Kilix or Kitty window
outside tmux and run

```sh
make kilix-boxing
./kilix-boxing
```

For a fresh checkout, run `git submodule update --init --recursive` first.
Building needs GNU Make, `patch`, a C11 compiler, POSIX threads and zlib headers.
The terminal needs Kitty graphics and keyboard press and release events.

**Start with Training gym → Boxing school.** Pick your boxer with Left
or Right. Hold D until the reach marker turns green, then
tap F. In lesson two, press F again and tap G as the jab lands. When both
punches connect, the next lesson starts automatically.

| Training gym | Boxing school |
| --- | --- |
| ![Six gym activities](../docs/boxing/training.jpg) | ![First jab lesson](../docs/boxing/school.jpg) |

## Controls

Use arrows or WASD in menus. Enter, Space or a jab confirms. Esc or the
cross button goes back. You can also click a menu item or corner treatment.
**Esc or P** pauses and resumes. **F1** opens the move list. **Q is unbound.**
To quit, choose Main menu and then Exit. Both layouts work in solo play.
Prompts follow your last keyboard layout or gamepad. Live bouts and timed
drills give you a short countdown after a pause. Press Enter or jab to skip it.

| Action | Red corner | Blue corner | Gamepad |
| --- | --- | --- | --- |
| Walk or double-tap to dash | A / D | Left / Right | Stick or D-pad |
| Jab | F | J | A |
| Cross | G | K | B |
| Hook | H | L | X |
| High guard | Hold R | Hold I | Hold Y |
| Low guard | S + R | Down + I | Down + Y |
| Duck | Hold S | Hold Down | Hold Down |
| Slip | Tap W | Tap Up | Tap Up |
| Body shot | S + any punch | Down + any punch | Down + any punch |
| Uppercut | W + H | Up + L | Up + X |
| Signature | R + H | I + L | Y + X |
| Pause | Esc or P | Esc or P | Start |

Gamepads use the common Linux button order. The first two shoulder
buttons change sparring behavior and reset the exercise. Select toggles
the reach display or opens a highlight from the scorecard. Losing focus
or disconnecting a pad pauses play. See [controller setup](../cabinet/PLAY.md#controllers)
to select different devices or button orders.

## Training

Boxing school covers the jab, one-two, body shot, uppercut, high and low
guards, a slip followed by a counter, and a signature. Every exercise uses
the same simulation as a bout. The coach allows extra time to slip.
Tap Up on the cue, then jab as the punch misses. T and Pause → Restart
retry the current lesson. In the four scored drills, T starts a fresh
30-second run.

| Drill | Goal | Bronze | Silver | Gold |
| --- | --- | ---: | ---: | ---: |
| Heavy bag | Follow the gold row. Finish each combination for 100 extra points. | 1,000 | 2,500 | 9,000 |
| Speed bag | Alternate jab and cross as the marker passes through green. | 1,200 | 3,100 | 5,600 |
| Jump rope | Tap Up once per pass. The tempo rises every five seconds. | 1,200 | 2,900 | 5,100 |
| Defense | Hold the guard or duck through the line, or tap to slip in green. Counter for 100 extra points. | 700 | 1,750 | 3,400 |

Clean repetitions build a streak. A perfect repetition earns another 40
points. In the two rhythm drills the first tap spends your attempt for
that beat. Records keeps each best score, medal and the boxer who earned it.

| Heavy bag | Jump rope | Defense |
| --- | --- | --- |
| ![Follow the highlighted combination](../docs/boxing/heavy.jpg) | ![Jump on the beat](../docs/boxing/rope.jpg) | ![Hold guard through the line](../docs/boxing/defense.jpg) |

**Free sparring** has no clock or knockouts. Pick a partner, then press M
to cycle between standing, high guard, low guard, jabs, body shots and
fighting back. V shows each boxer's jab reach, changing to the current
punch's range during attacks. T resets positions, health and power.

## Fight night

![Choose a challenger from the four worlds](../docs/boxing/select.jpg)

**Exhibition** lets you choose a CPU rival and difficulty. **Two players**
uses the same setup with independent red and blue controls. Choose one,
three or five rounds of 30, 45 or 60 seconds. Options sets the defaults,
punch cues, screen motion and separate volume levels.

**Championship** is a six-bout run through Switchyard Gym, Rain City
Pier, Sunspire Bowl and Orbit Garden. Expect three crew members followed
by three rivals. Each match lasts up to three 30-second rounds. On the
default Club setting the first two rivals fight at Rookie, the next three
at Club and the champion at Club+, between Club and Pro. Rookie stays at
Rookie throughout. Pro opens with two Club opponents. The setting sticks
with the saved run. Returning to the menu preserves your place. After
the opening bell, restarting or leaving a bout counts as a loss.

Train in camp to earn **25, 55 or 100 starting power** for bronze, silver
or gold. Punches cost **4%, 8% or 12% less stamina** for the entire bout.
Only your best medal applies. You keep it through retries until you win.

### In the ring

The large bar is health, the green bar is stamina, and the gold bar
powers your signature. Start with a jab, follow with a cross or body
shot, then try a hook or uppercut. You can enter the next punch during
the brief freeze on a clean hit. A miss leaves you open. Lower your
guard and rest between combinations to recover stamina. A cross after
a clean jab costs less stamina and hits harder. Club and tougher opponents
learn to anticipate a repeated punch.

A high guard stops head shots. A low guard stops body shots. Raise
the right guard just before contact to parry an ordinary punch. Duck
under straight punches and hooks, or slip away from straights and
uppercuts. Body blows drain stamina and catch both evasions. Uppercuts
catch a duck. Strike back quickly after an evasion or parry for a counter.

| Style | Advantage |
| --- | --- |
| Outboxer | More reach and stronger jabs |
| Swarmer | Recovers stamina on consecutive hits |
| Counterpuncher | Higher counter damage |
| Slugger | Stronger hooks and uppercuts that can continue through a jab |

| Rain City Pier | Orbit Garden |
| --- | --- |
| ![Cipher lands a cross](../docs/boxing/pier.jpg) | ![Kilix spends a full power bar](../docs/boxing/signature.jpg) |

### Beat the count

When you go down, tap a punch as the marker crosses green. Each sweep
allows one attempt. Fill every star before ten to get up. Repeated
knockdowns narrow the window and increase the number of stars. Three
knockdowns in one round mean a TKO.

Between rounds, choose a treatment within 12 seconds. **Ice pack**
restores more health. **Second wind** refills stamina and speeds recovery
next round. **Study tape** adds 40 power and strengthens counters.

| Recovery | Corner |
| --- | --- |
| ![Tap a punch in green to rise](../docs/boxing/count.jpg) | ![Choose between three corner treatments](../docs/boxing/corner.jpg) |

Three judges weigh clean hits, damage and defense differently. A round
winner gets ten points. Stars beside your health show falls you took.
The scorecard counts knockdowns you scored. Two or more judges
must agree to award a decision. A draw in Championship gives you a retry.

After a bout with a highlight, press **V** on the scorecard for the
half-speed replay. Enter pauses or plays, Left and Right step one frame,
V restarts, and Esc returns to the scorecard. A knockdown takes priority
over a clean combination. Replay is in memory and clears at the next bout.

Win all six bouts to earn a belt. Open **Records** and choose any
gold-framed portrait to revisit that boxer's ending.

![Kilix lifts the championship belt](../docs/boxing/champion.jpg)

## Local files

One-player bout totals, belts, gym records, settings and the current
championship are stored under `$XDG_DATA_HOME/kilix-boxing/corner.kb`.
The default base is `~/.local/share`. Local versus, practice and demo
bouts leave win and loss totals alone. An unreadable or unknown save
stays untouched and the game displays a warning.

Use `--no-save` for an isolated session, `--no-pads` to disable controller
input or `--no-audio` for silence. `--demo` starts an exhibition between
two CPUs. `KILIX_BOXING_ASSETS` can point to an alternate directory
containing the game's manifest, art and audio.

## Development

The [shared cabinet](../cabinet/README.md) runs the 60 Hz simulation
and presents a 960×540 canvas. [kilix-duel](../modules/kilix-duel/)
supplies command buffering, double taps, move phases and separation.
[src/bout.c](src/bout.c) samples both attacks before applying damage, so
a simultaneous knockdown works in either corner. The [highlight buffer](src/replay.c)
stores bounded match snapshots. Each [gym exercise](src/gym.c) and
[school lesson](src/school.c) can run from controller input without a terminal.

| Command | Output |
| --- | --- |
| `make boxing-test` | Rules, all 400 ordered matchups, lessons, tour routes, input, saves, replay, art, PCM mixing, terminal startup and renders |
| `make boxing-balance KB_REPEATS=18` | Results for 7,200 three-round bouts |
| `make boxing-preview` | Deterministic PPMs under `build/boxing/preview/` |
| `make boxing-video` | Gameplay and stereo audio at `build/boxing/kilix-boxing.mp4` using FFmpeg |
| `make arcade-dist` | Local Linux package containing Boxing, Fighter and Wrestling |
| `./kilix-boxing --headless 1800` | CPU smoke test with a sampled frame hash |

See the [asset notes](../assets/boxing/README.md) for packing and music
generation. The code uses the [MIT license](../LICENSE) and the art and
audio use the [asset license](../assets/LICENSE).
