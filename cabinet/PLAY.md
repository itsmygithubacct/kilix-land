# Kilix Arcade

Boxing, Wrestling and Fighter share the cast of Kilix Land. Keep all three
executables and the assets directory together. Open a plain terminal tab
outside tmux in Kilix or another terminal with Kitty graphics and keyboard
press and release events. Run a game from this folder.

```sh
./kilix-boxing
./kilix-wrestling
./kilix-fighter
```

Use the arrow keys or WASD to move through menus, Enter to choose, Esc to
go back and F1 for help. Esc or P opens the pause menu during a match.
Both keyboard layouts work in solo mode. Two players can share a keyboard
or use gamepads.

Press Esc again to resume or choose **Main menu** and then **Exit**
(**Quit** in Fighter). Q is unbound in all three games.

When the terminal reports physical keyboard positions, movement follows
the WASD positions even on another layout. Legacy terminals without release
events estimate held movement until repeat starts. Use a Kitty keyboard
protocol terminal or a controller for precise releases.

### Controllers

The games assign up to two pads from Linux `js0` through `js3`. To choose
which pad drives each side, set `KILIX_PAD1` or `KILIX_PAD2` to its device
number. For example, `KILIX_PAD1=3 KILIX_PAD2=0 ./kilix-wrestling` assigns
`js3` to player one and `js0` to player two. For a different button order,
append eight unique button numbers for A, B, X, Y, LB, RB, Select and Start,
as in `KILIX_PAD1=2:1,2,0,3,4,5,8,9`. The left stick and D-pad use axis
pairs 0/1 and 6/7. The on-screen prompts follow the last layout used.
Losing terminal focus pauses a match. Release and press a button again
after returning to choose a menu item.

| Action | Player one | Player two |
| --- | --- | --- |
| Move | WASD | Arrows |
| Strike or Boxing jab | F | J |
| Boxing cross, Wrestling grapple or Fighter kick | G | K |
| Boxing hook or special move in the other games | H | L |
| Guard | R | I |

## Your first boxing match

Start with Training gym → Boxing school. Hold D until green, tap F to
jab, then tap G as your jab lands. Hold S and punch to go to the body.
Hold W and tap H to throw an uppercut. When your power bar is full,
hold R and tap H for your signature. F1 opens the guide.

If knocked down, press a punch as the marker crosses green. Fill the
stars before ten. Choose a corner treatment between rounds. Press V
on the scorecard to watch a highlight, then Esc to return.

Practice on the heavy bag, speed bag and jump rope or try the defense
drill. In free sparring, M changes your partner's behavior, V displays
reach and T resets. During Championship, the best medal earned in
camp adds starting power and lowers stamina costs. Gold fills the bar
and saves 12% per punch. Leaving or restarting a championship bout
after the bell counts as a loss. The default Club run ends at Club+.

## Your first wrestling match

Choose Practice, a wrestler, an opponent and a venue. Approach your
opponent at the same depth. Press G to grapple, then press G again for a
slam. Once they land, press G to pin or H for a submission. Hold S as you
start a pin or submission to pull your rival off the ropes. Use F1 for
whips, reversals and other moves. Press Enter in Practice or cycle LB to
Coach to practice kick-outs, reversals and blocking. Use T or RB to retry.

To escape a pin, press your strike button as the marker passes through
the green zone. During a submission, both players tap the direction shown
on each beat. The defender escapes by keeping the attacker's color from
filling the bar.

## Your first Fighter match

Choose Training. Move close, let go of the direction key and tap F several
times. Use G to kick and H for a signature move. Tap guard as an attack
arrives for a parry. Use F1 for the move list.

## Local files

Settings and records are independent. Linux saves them in
`$XDG_DATA_HOME/kilix-boxing/corner.kb`, `$XDG_DATA_HOME/kilix-wrestling/tour.kw`
and `$XDG_DATA_HOME/kilix-fighter/records.kf`. The default base is
`~/.local/share` when XDG_DATA_HOME is unset. All three support `--demo`, `--no-save`,
`--no-pads`, `--no-audio`, `--help` and `--headless 1800`.

Use the Linux architecture named on the archive. The executables need
a compatible glibc and zlib. The audio backend can use pacat, pw-play,
aplay or play. Each game also runs silently.

## Credits

Kilix Land and its arcade games are by itsmygithubacct. Characters come
from Legend of Kilix, Chumrunner, Kilix Fantasy and Pleb Bound. The art
was generated for the project with OpenAI ImageGen using original Kilix
references. The music and effects were synthesized for these games.
Each art bank contains prompts and file hashes.

The program license is in [LICENSE](LICENSE). Shared library notices are
in [licenses/](licenses/). The [asset license](assets/LICENSE) is Creative
Commons Attribution-NonCommercial-ShareAlike 4.0 International.
