# Native cast audio

Kilix Land's 49 cast WAV files are byte-identical, parity-managed selections from
the four source games. They cover cast-specific UI movement and confirmation,
dialogue, battle entry, weapon swings or shots, impacts and misses, enemy
attacks, player damage, victories, defeats, and Rook's reload.

`tools/sync_source_parity.py` owns the explicit source-to-runtime mapping.
Run `make parity-sync` after a source game changes; `make parity-check` rejects
missing or stale copies. `./kilix-land --audio-test` loads every cue through
`kilix-game-kit` and renders representative cues with its offline mixer.

## Land's own sounds

`land/` holds Kilix Land's own cues — menu move, select and back, a stamp
chime, the trial fanfare, countdown, go and combo — plus three music loops
for the title, the crew rooms and the Range Trial. They are synthesized by
`tools/gen_land_audio.py`, not copied from any game, and parity sync never
touches them. See [`../PROVENANCE.md`](../PROVENANCE.md).

Their levels are set against the source cues they play beside, measured as
the loudest 100 ms of each cue after its gain in `src/audio.c`: menu move
about -21 dBFS, menu select and back -14 and -15 (three casts' confirm cues
sit around -16 to -12; Pleb Bound's confirm is about -22), and the stamp,
fanfare, countdown, go and combo cues -14 to -12 (source combat cues span
about -19 to -7). The three loops play at one loudness, -24.5 dBFS RMS.
`./kilix-land --audio-test` fails if any of them leaves its band.

`python3 tools/gen_land_audio.py` rewrites all eleven files, byte for byte
the same each run, in about ten seconds of CPU time (wall time is longer on
a busy machine). It needs only the Python 3 standard library.
