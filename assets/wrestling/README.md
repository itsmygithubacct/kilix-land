# Kilix Wrestling assets

The [asset license](../LICENSE) covers this directory, including the art
and audio. The [MIT license](../../LICENSE) covers the game and its tools.

## Artwork

Wrestling loads the 20 [Fighter character sheets](../fighter/README.md)
directly for portraits, strikes and common movement. Each wrestler also
has a new sheet of 16 poses in [art/](art/). The [generation
records](prompts.json) contain the exact prompts, ordered references,
transparency settings and SHA-256 hashes of all 27 ImageGen masters.
The [runtime manifest](manifest.json) describes the packed PNGs.

The character references come from Kilix Fighter at Land commit
`5bef69e`. See the [Fighter sources](../fighter/README.md#sources) for the
four upstream games and their original revisions. The new Kilix sheet
was the layout reference for the other wrestlers. A bare filename denotes
a generated master. For entries with `reference_frames` set to `[0, 1]`,
the character reference is the first two poses from the Fighter sheet,
a 608×240 crop from the top left. The title uses the full Kilix and
Blackfrost Ram sheets. The referee, logo and four panoramas were generated
from text.

Each 1216×960 RGBA sheet contains a four-by-four grid. The shared footprint
anchor is (152, 234) in a 304×240 cell. Poses face right and are mirrored
during drawing. The wrestling grid is ordered as follows.

| Row | First | Second | Third | Fourth |
| --- | --- | --- | --- | --- |
| 1 | Stance | Stride | Sprint | Clothesline |
| 2 | Reach | Crouch | Hoist | Drive down |
| 3 | Splash | Dropkick | On the mat | Arch |
| 4 | Pin | Kneel | Perch | Raise belt |

The referee uses a two-by-two grid at the same cell size. The game
positions the referee beside the pin and times the hand to the count.
The four audience panoramas are 1024×342. [ring.c](../../wrestling/src/ring.c)
draws the mat, turnbuckles, ropes, spotlights, shadows and impact effects.
The title art is 960×540 and the separate logo is 800×400 with alpha.

## Rebuild and verify

The packed art is sufficient to play. The generation masters are kept
separately. To repack the original inputs, use the `<id>.png` filenames
from the manifest in a single folder. The authoring tools require a C++17
compiler, libpng headers and ImageMagick 7. Run from the repository root.

```sh
sh wrestling/tools/repack.sh /path/to/masters
diff -qr assets/wrestling/art build/wrestling/repacked
```

The [shared packer](../../cabinet/pack.cpp) extracts complete silhouettes
before assigning cells. It uses pose-specific anchors and alpha-weighted
area sampling. New generations can vary. A matching master hash identifies
the exact original.

[score.py](../../wrestling/tools/score.py) and the [shared
synthesizer](../../cabinet/synth.py) generate one menu theme, four arena
themes and 22 effects from oscillators, envelopes and seeded noise.
The bell combines inharmonic partials. The crowd layers many short vowel
glides and handclaps. There are no external recordings. The [audio
manifest](audio/manifest.json) lists the frame count and SHA-256 of each
mono 16-bit 44.1 kHz WAV. The game mixes them in stereo.

```sh
python3 wrestling/tools/score.py
python3 wrestling/tools/check.py
make wrestling-test
```

After reviewing an intentional change to the shipping images or audio,
run `python3 wrestling/tools/check.py --write` and review the two manifests.
