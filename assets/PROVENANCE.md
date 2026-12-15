# Asset provenance

Every file under `assets/` falls into exactly one of four groups. All of
them are licensed under CC BY-NC-SA 4.0 (see [LICENSE](LICENSE)); the source
code is MIT (see the repository's top-level `LICENSE`). No third-party asset
packs, recordings, fonts or samples are included.

## 1. Copies from the four source games

The cast and portrait atlases, enemy atlases, training-range backdrops and
the 49 cast audio cues are byte-identical copies of files committed to the
published `main` of four separate games by the same author: Legend of Kilix,
Chumrunner, Kilix Fantasy and Pleb Bound. `tools/sync_source_parity.py`
copies them and `make parity-check` verifies every hash. Their per-file
sources and hashes are listed in [graphics/README.md](graphics/README.md),
[graphics/manifest.json](graphics/manifest.json) and
[audio/README.md](audio/README.md).

## 2. Kilix Land's room backdrops (generated)

The four 960×540 social-room backgrounds under `graphics/backgrounds/` were
made with an image-generation tool for Land itself. Their inputs, dates and
post-processing are recorded in [graphics/README.md](graphics/README.md) and
[graphics/backgrounds/PROMPTS.md](graphics/backgrounds/PROMPTS.md).

The older root-level `graphics/room-background.png`, `companions.png`,
`companion-portraits.png`, `kilix.png` and `kilix-portraits.png` are kept
from Land's first scene as source artifacts; nothing loads them (see
[graphics/README.md](graphics/README.md)).

## 3. Kilix Land's own interface art and sound (this overhaul)

### Art (generated)

The title plaza, the emblem, the four trial medals and the twelve passport
stamps were generated with an image-generation tool for Land, using two of
Land's own room backgrounds as style references only. None contains text.
Prompts, dates, final sizes and the Pillow post-processing (crop, resize,
alpha clean-up, strip layout) are in
[graphics/land/prompts.json](graphics/land/prompts.json) and
[graphics/land/PROVENANCE.md](graphics/land/PROVENANCE.md).

| File | SHA-256 |
| --- | --- |
| `graphics/land/title.png` | `b90408a8154d…` |
| `graphics/land/emblem.png` | `4683da0ea7b3…` |
| `graphics/land/medals.png` | `db6977a799be…` |
| `graphics/land/stamps.png` | `3b56c81499ea…` |

### Sound (synthesized)

The eight interface/trial cues and three music loops in `audio/land/` are
synthesized from oscillators, noise and envelopes by
[`tools/gen_land_audio.py`](../tools/gen_land_audio.py), with fixed seeds and
original chord progressions and melodies written for Land. No samples,
recordings or existing compositions were used. Running the script again
reproduces the files byte for byte (about ten seconds of CPU time, standard
library only).

| File | SHA-256 |
| --- | --- |
| `audio/land/combo.wav` | `514a3671344b…` |
| `audio/land/countdown.wav` | `8aea68a6c395…` |
| `audio/land/fanfare.wav` | `275c4f724a64…` |
| `audio/land/go.wav` | `015a63c8ae58…` |
| `audio/land/menu-back.wav` | `0526b09b6b6e…` |
| `audio/land/menu-move.wav` | `8a559235c2e4…` |
| `audio/land/menu-select.wav` | `bf9449007711…` |
| `audio/land/music-hub.wav` | `00f5b13ef198…` |
| `audio/land/music-title.wav` | `5939672e335f…` |
| `audio/land/music-trial.wav` | `48d960cc56a2…` |
| `audio/land/stamp.wav` | `df3bff12bf97…` |

## 4. Kilix Fighter

[The Fighter asset notes](fighter/README.md) document the 20 new animation
sheets, four stage backdrops, title, logo and synthesized sound bank. The
artwork uses character references from the four source games. See the
[generation records](fighter/prompts.json), [atlas hashes](fighter/manifest.json)
and [audio hashes](fighter/audio/manifest.json).

## 5. Kilix Wrestling

[Wrestling](wrestling/README.md) reuses Fighter's 20 cast sheets. Each wrestler
has an additional 16-pose sheet. The referee, four arenas, title illustration,
logo, 22 effects and five themes were made for Wrestling. See the
[generation records](wrestling/prompts.json), [atlas hashes](wrestling/manifest.json)
and [audio hashes](wrestling/audio/manifest.json).

## 6. Kilix Boxing

[Boxing](boxing/README.md) uses Fighter's character designs for 40 new
pose sheets. The game also has four boxing rings, title art, an equipment
sheet, a logo, five themes and 28 sound effects. See the
[generation records](boxing/prompts.json), [atlas hashes](boxing/manifest.json)
and [audio hashes](boxing/audio/manifest.json).
