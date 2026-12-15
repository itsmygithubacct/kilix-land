# Kilix Fighter assets

Art and audio under this directory use the [repository asset license](../LICENSE).
The game and authoring tools use the top-level [MIT license](../../LICENSE).

## Sources

The 20 character sheets also provide portraits and combat poses for
[Kilix Wrestling](../wrestling/README.md).

The 26 images in [art/](art/) are prepared from original artwork generated
with built-in OpenAI ImageGen for this project. The
[generation records](prompts.json) include the complete prompts, ordered
references, requested transparency and SHA-256 of each generated master.
The [runtime manifest](manifest.json) records the dimensions, grid and hash
of each packed image.

The references under `assets/graphics/casts/` are from Kilix Land
`91b6038df361`. The source commits are also recorded in
[Land's parity header](../../src/source_parity.h).

| Source game | Source commit | Reference art |
| --- | --- | --- |
| Legend of Kilix | `d5475d340d55` | Hero animation, cast portraits and enemy sheet |
| Chumrunner | `9f28d69295c2` | Character and enemy sheets |
| Kilix Fantasy | `079cf534a3d1` | Original character and enemy masters under `assets/graphics/source/` |
| Pleb Bound | `94262fc69b45` | Character and enemy sheets, including the campaign boss `moon_principal` |

A bare filename in the generation records refers to a generated master.
Kilix's master provided the pose and layout reference for the other sheets.
The four lead fighters provided the identity references for the title art.
The stages and logo were generated from text. The title illustration and
logo remain independent so menu text and the logo can be drawn separately.
The display lettering is a set of original glyph outlines in
[letter.c](../../cabinet/letter.c). Smaller copy uses the SDK font.

## Preparing new art

The game loads the packed PNGs directly. Original generation outputs are
kept separately from the Git checkout. Regenerating a prompt can produce a
different image. Check the master hash to identify the original input.

Each fighter uses a four-by-four 1216×960 straight-alpha sheet. Each
304×240 cell has a shared ground anchor at (152, 234). The standing pose
is normalized to 208 pixels. All poses face right. The renderer mirrors
them at draw time and filters color with alpha weighting.

| Row | First | Second | Third | Fourth |
| --- | --- | --- | --- | --- |
| 1 | Ready | Step | Crouch | Guard |
| 2 | Windup | Jab | Cross | Rising strike |
| 3 | Knee | Side kick | Sweep | Flying kick |
| 4 | Jump tuck | Recoil | Knockdown | Victory |

To repack from the original masters, place the 26 files in one directory
as `<id>.png`. Run the following from the repository root with a C++17
compiler, libpng development headers and ImageMagick 7 installed.

```sh
sh fighter/tools/repack.sh /path/to/masters
diff -qr assets/fighter/art build/fighter/repacked
```

[pack.cpp](../../cabinet/pack.cpp) identifies the 16 silhouettes
before assigning them to cells. It preserves soft outlines, uses a
different pivot for each pose and resamples with alpha-weighted areas.
The stage images are cropped to 1024×576 with room for camera movement.
The title is 960×540 and the logo is 800×381 with alpha.

## Audio and verification

[score.py](../../fighter/tools/score.py) synthesizes the five looping tracks
and 19 effects from notes, oscillators, seeded noise and envelopes.
There are no sampled recordings. The mixer loads mono 16-bit 44.1 kHz PCM
and renders stereo. [The audio manifest](audio/manifest.json) lists frame
counts and file hashes.

```sh
python3 fighter/tools/score.py
python3 fighter/tools/check.py
make fighter-test
```

After reviewing intentional changes to the packed art or sound bank, run
`python3 fighter/tools/check.py --write` to update the two manifests.
Keep the prompts and references current when replacing artwork.
