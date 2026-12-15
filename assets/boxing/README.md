# Kilix Boxing assets

The [asset license](../LICENSE) covers these images and sounds. The
[game and tools](../../boxing/) use the [MIT license](../../LICENSE).

## Artwork

The 47 PNGs in [art/](art/) were made for this game with OpenAI ImageGen.
[Generation records](prompts.json) list the prompts, ordered reference
images, transparency settings and SHA-256 of each original master.
[The graphics manifest](manifest.json) describes the packed runtime
files. Only the runtime files are required to play.

Each boxer uses the matching [Kilix Fighter](../fighter/README.md)
character as a design reference. See [Fighter's source
notes](../fighter/README.md#sources) for the four original games.
A reference beginning with `assets/` points to a file in this repository.
A bare filename denotes another master in the same generation set.
Kilix's original and motion sheets establish the pose order for the rest
of the cast. The title uses Kilix and Rook. The logo, equipment and four
rings use text prompts.

The two sheets for each boxer have a 4×4 grid of 304×240 cells. The
packer aligns each silhouette to a common footprint at (152, 234).
The renderer mirrors the poses for the second corner and remaps the
scarlet ink to blue at draw time. Impact effects use the glove tip
measured from the original sheet. The 640 poses are ordered by row.

| Sheet | First | Second | Third | Fourth |
| --- | --- | --- | --- | --- |
| `<id>.png` | Guard stance | Shuffle | Duck | Block high |
| | Windup | Jab | Low extension | Uppercut |
| | Body shot | Hook | Slip | Block low |
| | Kneel | Recoil | Down | Celebrate |
| `motion-<id>.png` | Bounce | Quick step | Dash | Weave |
| | Raise jab | High jab | High cross | Scoop |
| | Rope ready | Jump | Body reaction | Fall |
| | Corner stool | Winded | Raise belt | Wear belt |

`kit.png` contains a heavy bag, speed bag, belt and bell. The game draws
the moving rope, timing lanes, shadows, impact bursts and HUD at runtime.
The four ring backdrops are 1024×576, leaving room to pan and shake within
the 960×540 display. The title background is 960×540 with an independent
800×400 transparent logo.

## Rebuild and verify

The masters are stored separately. Repacking the original inputs requires
a C++17 compiler, libpng development headers and ImageMagick 7. Use a
directory with one `<id>.png` per generation record. From the project root run

```sh
sh boxing/tools/repack.sh /path/to/masters
diff -qr assets/boxing/art build/boxing/repacked
```

The [shared packer](../../cabinet/pack.cpp) finds connected silhouettes,
sets per-pose pivots and downsamples with alpha-weighted area filtering.
Regenerating a prompt may yield different pixels. Use the master hash
when checking an exact input.

## Audio

[score.py](../../boxing/tools/score.py) uses the [shared
synthesizer](../../cabinet/synth.py) to generate 28 effects, four venue
loops and a walkout theme. These use oscillators, envelopes and seeded
noise, with no external samples. The bell combines several inharmonic
tones. The [audio manifest](audio/manifest.json) records the SHA-256 and
sample count for each mono 16-bit 44.1 kHz WAV. The game mixes in stereo.

```sh
python3 boxing/tools/score.py
python3 boxing/tools/check.py
make boxing-test
```

After an intentional asset update, review the output and run
`python3 boxing/tools/check.py --write` to refresh the two manifests.
