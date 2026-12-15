# Kilix Wrestling and Kilix Fighter

These two local Linux games share their portraits and character art. Keep
both executables and the assets directory together. Run either command
from this folder in Kilix or another terminal with Kitty graphics and
keyboard press and release events. Open a plain terminal tab outside tmux.

```sh
./kilix-wrestling
./kilix-fighter
```

Use the arrow keys or WASD to move through menus, Enter to choose, Esc to
go back and F1 for help. Esc or P opens the pause menu during a match.
Both keyboard layouts work in solo mode. Two players can share a keyboard
or use gamepads.

In Wrestling, press Esc again to resume or choose **Main menu** and then
**Exit** to quit. Q is unbound in Wrestling. In Fighter, Q quits.

| Action | Player one | Player two |
| --- | --- | --- |
| Move | WASD | Arrows |
| Strike | F | J |
| Wrestling grapple or Fighter kick | G | K |
| Special move | H | L |
| Guard | R | I |

## Your first wrestling match

Choose Practice, a wrestler, an opponent and a venue. Approach your
opponent at the same depth. Press G to grapple, then press G again for a
slam. Once they land, press G to pin or H for a submission. Hold S as you
start a pin or submission to pull your rival off the ropes. Use F1 for
whips, reversals and other moves.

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
`$XDG_DATA_HOME/kilix-wrestling/tour.kw` and
`$XDG_DATA_HOME/kilix-fighter/records.kf`, with `~/.local/share` as the
base when XDG_DATA_HOME is unset. Both games support `--demo`, `--no-save`,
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
