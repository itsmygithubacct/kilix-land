#!/usr/bin/env python3
"""Synthesize Kilix Land's own sounds and music loops.

Everything here is generated from first principles -- oscillators, noise and
envelopes -- with fixed seeds, so the same script always writes the same
bytes. No samples, recordings or existing melodies are used. Output is the
format pcm-mixer accepts: 44.1 kHz, mono, 16-bit PCM.

    python3 tools/gen_land_audio.py [OUTPUT_DIR]

The default output directory is assets/audio/land. A full run takes about
ten seconds of CPU time (repeated notes are synthesized once and reused).
"""

import functools
import math
import random
import struct
import sys
import wave
from array import array
from pathlib import Path

RATE = 44100
TAU = 2.0 * math.pi


def note(name):
    """Frequency of a note such as 'A4' or 'C#5'."""
    names = {"C": -9, "D": -7, "E": -5, "F": -4, "G": -2, "A": 0, "B": 2}
    semitone = names[name[0]]
    rest = name[1:]
    if rest.startswith("#"):
        semitone += 1
        rest = rest[1:]
    elif rest.startswith("b"):
        semitone -= 1
        rest = rest[1:]
    octave = int(rest)
    return 440.0 * 2.0 ** ((semitone + (octave - 4) * 12) / 12.0)


def midi(number):
    return 440.0 * 2.0 ** ((number - 69) / 12.0)


class Track:
    """A float buffer; with wrap=True, sound past the end folds back to the
    start so the file loops without a seam."""

    def __init__(self, seconds, wrap=False):
        self.length = int(round(seconds * RATE))
        self.data = array("f", bytes(4 * self.length))
        self.wrap = wrap

    def add(self, start, samples, gain=1.0):
        # Slices of the float32 buffer: each element is read as a double,
        # gets value * gain added and is stored back as float32 -- exactly
        # what an element-by-element += does, at a fraction of the cost.
        begin = int(round(start * RATE))
        length = self.length
        data = self.data
        offset = 0
        count = len(samples)
        while offset < count:
            index = begin + offset
            if index >= length:
                if not self.wrap:
                    break
                index %= length
            span = min(count - offset, length - index)
            data[index:index + span] = array("f", [
                a + v * gain for a, v in
                zip(data[index:index + span], samples[offset:offset + span])])
            offset += span

    def write(self, path, peak=0.82):
        data = self.data
        top = max(1e-9, max(data), -min(data))
        scale = peak / top
        frames = array("h", [int((1.0 if x > 1.0 else
                                  -1.0 if x < -1.0 else x) * 32767)
                             for x in [v * scale for v in data]])
        if sys.byteorder != "little":
            frames.byteswap()
        with wave.open(str(path), "wb") as handle:
            handle.setnchannels(1)
            handle.setsampwidth(2)
            handle.setframerate(RATE)
            handle.writeframes(frames.tobytes())


def envelope(count, attack, decay, sustain, release):
    """ADSR as a list; attack/decay/release in seconds."""
    a = max(1, int(attack * RATE))
    d = max(1, int(decay * RATE))
    r = max(1, int(release * RATE))
    out = []
    for i in range(count):
        if i < a:
            level = i / a
        elif i < a + d:
            level = 1.0 - (1.0 - sustain) * (i - a) / d
        else:
            level = sustain
        tail = count - i
        if tail < r:
            level *= tail / r
        out.append(level)
    return out


@functools.lru_cache(maxsize=None)
def tone(freq, seconds, shape="sine", attack=0.005, decay=0.1,
         sustain=0.6, release=0.05, vibrato=0.0, bend=0.0, bright=1.0):
    """One voice. bend is semitones of glide across the note.

    A pure function of its arguments, so it is memoised: the loops repeat
    the same notes bar after bar. The result is a tuple, never mutated.
    The arithmetic is the original per-sample loop's, operation for
    operation, so the output bytes do not change."""
    count = max(1, int(seconds * RATE))
    env = envelope(count, attack, decay, sustain, release)
    sin = math.sin
    exp = math.exp
    floor = math.floor
    phase = 0.0
    out = []
    append = out.append
    if shape == "square":
        harmonics = [k for k in (1, 3, 5, 7) if k == 1 or bright >= k / 7.0]
    elif shape == "saw":
        harmonics = [k for k in range(1, 7) if k <= 1 + 5 * bright]
    elif shape not in ("sine", "tri", "bell", "pluck"):
        raise ValueError(shape)
    # Without glide or vibrato the step is constant: freq * 2**0 is freq.
    step = freq / RATE if not bend and not vibrato else None
    for i in range(count):
        t = i / RATE
        if step is None:
            f = freq * 2.0 ** (bend * (i / count) / 12.0)
            if vibrato:
                f *= 1.0 + vibrato * sin(TAU * 5.2 * t)
            phase += f / RATE
        else:
            phase += step
        p = phase - floor(phase)
        if shape == "sine":
            v = sin(TAU * p)
        elif shape == "tri":
            v = 4.0 * abs(p - 0.5) - 1.0
        elif shape == "square":
            # A softened square: a few odd harmonics.
            v = sum([sin(TAU * p * k) / k for k in harmonics]) * 0.9
        elif shape == "saw":
            v = sum([sin(TAU * p * k) / k for k in harmonics]) * 0.6
        elif shape == "bell":
            v = (sin(TAU * p) + 0.45 * sin(TAU * p * 2.76) *
                 exp(-6.0 * t) + 0.25 * sin(TAU * p * 5.4) *
                 exp(-11.0 * t))
        else:
            v = (sin(TAU * p) + 0.5 * sin(TAU * 2 * p) *
                 exp(-9.0 * t) + 0.25 * sin(TAU * 3 * p) *
                 exp(-14.0 * t))
        append(v * env[i])
    return tuple(out)


def noise(seconds, rng, decay=30.0, color=0.0):
    """Decaying noise; color 0 is white, toward 1 is darker."""
    count = int(seconds * RATE)
    out = []
    last = 0.0
    for i in range(count):
        white = rng.uniform(-1.0, 1.0)
        last = last * color + white * (1.0 - color)
        out.append(last * math.exp(-decay * i / RATE))
    return out


def kick(rng):
    count = int(0.32 * RATE)
    out = []
    phase = 0.0
    for i in range(count):
        t = i / RATE
        f = 48.0 + 90.0 * math.exp(-30.0 * t)
        phase += f / RATE
        out.append(math.sin(TAU * phase) * math.exp(-9.0 * t))
    click = noise(0.01, rng, 400.0)
    for i, v in enumerate(click):
        out[i] += 0.25 * v
    return out


def snare(rng):
    body = tone(190.0, 0.16, "tri", 0.001, 0.05, 0.0, 0.02)
    hiss = noise(0.2, rng, 18.0, 0.2)
    return [0.5 * (body[i] if i < len(body) else 0.0) + 0.5 * hiss[i]
            for i in range(len(hiss))]


def hat(rng, length=0.05):
    out = noise(length, rng, 70.0, 0.0)
    # A crude high-pass: difference of neighbours.
    return [out[i] - (out[i - 1] if i else 0.0) for i in range(len(out))]


def chord_tones(root, quality):
    steps = {"maj": (0, 4, 7), "min": (0, 3, 7), "maj7": (0, 4, 7, 11),
             "min7": (0, 3, 7, 10), "sus": (0, 5, 7), "dom7": (0, 4, 7, 10)}
    return [root + s for s in steps[quality]]


# ---------------------------------------------------------------- music


def title_theme(path):
    """A warm, unhurried plaza at dusk: pad, plucked arpeggio, music-box
    melody. 80 BPM, 8 bars of 4/4 in D major."""
    rng = random.Random(0x7171)
    bpm = 80.0
    beat = 60.0 / bpm
    bars = 8
    track = Track(bars * 4 * beat, wrap=True)
    progression = [(62, "maj7"), (59, "min7"), (55, "maj7"), (57, "sus"),
                   (62, "maj7"), (54, "min7"), (55, "maj7"), (57, "dom7")]
    melody = [
        [(0, 74, 1.5), (1.5, 76, 0.5), (2, 78, 2)],
        [(0, 76, 1), (1, 74, 1), (2, 71, 2)],
        [(0, 71, 1.5), (1.5, 74, 0.5), (2, 79, 1.5), (3.5, 78, 0.5)],
        [(0, 76, 3), (3, 69, 1)],
        [(0, 74, 1.5), (1.5, 76, 0.5), (2, 78, 1), (3, 81, 1)],
        [(0, 78, 1), (1, 76, 1), (2, 73, 2)],
        [(0, 71, 1), (1, 74, 1), (2, 76, 1), (3, 79, 1)],
        [(0, 78, 2), (2, 76, 1), (3, 73, 1)],
    ]
    for bar, (root, quality) in enumerate(progression):
        start = bar * 4 * beat
        notes = chord_tones(root - 12, quality)
        for n in notes:
            track.add(start, tone(midi(n), 4 * beat + 0.4, "tri", 0.6, 1.0,
                                  0.7, 0.8, vibrato=0.002), 0.09)
        track.add(start, tone(midi(root - 24), 4 * beat, "sine", 0.02, 0.5,
                              0.6, 0.4), 0.22)
        arp = chord_tones(root, quality)
        for step in range(8):
            n = arp[(step * 2 + bar) % len(arp)] + (12 if step % 4 == 3 else 0)
            track.add(start + step * beat / 2,
                      tone(midi(n), 0.6, "pluck", 0.002, 0.2, 0.1, 0.3),
                      0.07 + 0.02 * (step % 2 == 0))
        for offset, n, length in melody[bar]:
            track.add(start + offset * beat,
                      tone(midi(n), length * beat + 0.3, "bell", 0.004, 0.4,
                           0.35, 0.3), 0.16)
        # A breath of air on the off-beats.
        for step in range(4):
            track.add(start + (step + 0.5) * beat, hat(rng, 0.03), 0.02)
    track.write(path, 0.62)


def hub_theme(path):
    """The crew's room: a light walking groove. 96 BPM, 8 bars in F."""
    rng = random.Random(0x4855)
    bpm = 96.0
    beat = 60.0 / bpm
    bars = 8
    track = Track(bars * 4 * beat, wrap=True)
    progression = [(65, "maj7"), (62, "min7"), (58, "maj7"), (60, "dom7"),
                   (65, "maj7"), (69, "min7"), (58, "maj7"), (60, "sus")]
    bass_pattern = [0, 7, 12, 7]
    for bar, (root, quality) in enumerate(progression):
        start = bar * 4 * beat
        for step, interval in enumerate(bass_pattern):
            track.add(start + step * beat,
                      tone(midi(root - 24 + interval), beat * 0.9, "tri",
                           0.004, 0.15, 0.5, 0.08), 0.28)
        voicing = chord_tones(root - 12, quality)
        for hit in (1.0, 2.5, 3.0):
            for n in voicing:
                track.add(start + hit * beat,
                          tone(midi(n), beat * 0.45, "square", 0.003, 0.08,
                               0.25, 0.05, bright=0.4), 0.045)
        # A whistled counter-line, generated once from the seed.
        line = chord_tones(root, quality)
        for step in range(4):
            if rng.random() < 0.55:
                n = rng.choice(line) + 12
                track.add(start + step * beat + (beat / 2 if step % 2 else 0),
                          tone(midi(n), beat * 0.8, "sine", 0.02, 0.2, 0.5,
                               0.15, vibrato=0.006), 0.07)
        for step in range(8):
            track.add(start + step * beat / 2, hat(rng),
                      0.05 if step % 2 else 0.03)
        track.add(start, kick(rng), 0.22)
        track.add(start + 2 * beat, kick(rng), 0.16)
        track.add(start + 3.5 * beat, snare(rng), 0.05)
    track.write(path, 0.6)


def trial_theme(path):
    """The range under the clock: driving bass, stabs, drums. 132 BPM,
    8 bars in A minor."""
    rng = random.Random(0x5452)
    bpm = 132.0
    beat = 60.0 / bpm
    bars = 8
    track = Track(bars * 4 * beat, wrap=True)
    progression = [(57, "min"), (53, "maj"), (48, "maj"), (55, "maj"),
                   (57, "min"), (53, "maj"), (50, "min"), (52, "maj")]
    lead = [69, 72, 76, 74, 72, 71, 69, 64]
    for bar, (root, quality) in enumerate(progression):
        start = bar * 4 * beat
        for step in range(8):
            octave = 12 if step in (3, 6) else 0
            track.add(start + step * beat / 2,
                      tone(midi(root - 24 + octave), beat * 0.45, "saw",
                           0.002, 0.08, 0.4, 0.04, bright=0.5), 0.2)
        stab = chord_tones(root, quality)
        for hit in (0.0, 1.5, 3.0):
            for n in stab:
                track.add(start + hit * beat,
                          tone(midi(n), beat * 0.3, "saw", 0.002, 0.06, 0.2,
                               0.04, bright=0.8), 0.04)
        if bar % 2 == 1:
            phrase = lead[(bar // 2) % 4 * 2:(bar // 2) % 4 * 2 + 2]
            for index, n in enumerate(phrase + [phrase[0] + 12]):
                track.add(start + (index * 1.0 + 0.5) * beat,
                          tone(midi(n), beat * 0.9, "square", 0.01, 0.1, 0.6,
                               0.1, vibrato=0.004, bright=0.7), 0.06)
        for step in range(4):
            track.add(start + step * beat, kick(rng), 0.32)
        track.add(start + beat, snare(rng), 0.2)
        track.add(start + 3 * beat, snare(rng), 0.2)
        if bar % 4 == 3:
            track.add(start + 3.5 * beat, snare(rng), 0.14)
            track.add(start + 3.75 * beat, snare(rng), 0.12)
        for step in range(16):
            track.add(start + step * beat / 4, hat(rng, 0.03),
                      0.05 if step % 4 == 2 else 0.025)
    track.write(path, 0.62)


# ------------------------------------------------------------------ sfx


def sfx_menu_move(path):
    track = Track(0.07)
    track.add(0.0, tone(note("A5"), 0.06, "square", 0.001, 0.03, 0.2, 0.02,
                        bright=0.4))
    track.write(path, 0.5)


def sfx_menu_select(path):
    track = Track(0.2)
    track.add(0.0, tone(note("E5"), 0.07, "square", 0.001, 0.04, 0.3, 0.02,
                        bright=0.5))
    track.add(0.06, tone(note("B5"), 0.12, "square", 0.001, 0.05, 0.3, 0.05,
                         bright=0.5))
    track.write(path, 0.6)


def sfx_menu_back(path):
    track = Track(0.18)
    track.add(0.0, tone(note("B4"), 0.07, "square", 0.001, 0.04, 0.3, 0.02,
                        bright=0.4))
    track.add(0.06, tone(note("E4"), 0.1, "square", 0.001, 0.05, 0.3, 0.05,
                         bright=0.4))
    track.write(path, 0.55)


def sfx_stamp(path):
    rng = random.Random(0x5354)
    track = Track(1.2)
    track.add(0.0, noise(0.05, rng, 60.0, 0.6), 0.5)
    track.add(0.0, tone(110.0, 0.1, "sine", 0.001, 0.05, 0.0, 0.03), 0.6)
    for index, name in enumerate(("C6", "E6", "G6", "C7")):
        track.add(0.08 + index * 0.07,
                  tone(note(name), 0.9 - index * 0.1, "bell", 0.002, 0.3,
                       0.2, 0.4), 0.3)
    track.write(path, 0.7)


def sfx_fanfare(path):
    track = Track(2.0)
    steps = [(0.0, ("C4", "E4", "G4"), 0.18), (0.2, ("C4", "E4", "G4"), 0.18),
             (0.4, ("F4", "A4", "C5"), 0.3), (0.75, ("G4", "B4", "D5"), 0.3),
             (1.1, ("C4", "E4", "G4", "C5"), 0.85)]
    for start, names, length in steps:
        for name in names:
            track.add(start, tone(note(name), length, "saw", 0.01, 0.1, 0.7,
                                  0.15, vibrato=0.003, bright=0.7), 0.18)
    track.add(1.1, tone(note("C3"), 0.85, "tri", 0.01, 0.2, 0.6, 0.3), 0.3)
    track.write(path, 0.75)


def sfx_countdown(path):
    rng = random.Random(0x434e)
    track = Track(0.16)
    track.add(0.0, tone(note("E5"), 0.14, "sine", 0.001, 0.06, 0.1, 0.05),
              0.7)
    track.add(0.0, noise(0.02, rng, 200.0), 0.3)
    track.write(path, 0.65)


def sfx_go(path):
    track = Track(0.6)
    for name in ("A4", "C#5", "E5", "A5"):
        track.add(0.0, tone(note(name), 0.5, "saw", 0.003, 0.15, 0.4, 0.2,
                            bend=0.5, bright=0.8), 0.2)
    track.write(path, 0.75)


def sfx_combo(path):
    track = Track(0.35)
    for index, name in enumerate(("E6", "G#6", "B6", "E7")):
        track.add(index * 0.04, tone(note(name), 0.2, "bell", 0.001, 0.1,
                                     0.1, 0.08), 0.25)
    track.write(path, 0.55)


OUTPUTS = [
    ("menu-move.wav", sfx_menu_move),
    ("menu-select.wav", sfx_menu_select),
    ("menu-back.wav", sfx_menu_back),
    ("stamp.wav", sfx_stamp),
    ("fanfare.wav", sfx_fanfare),
    ("countdown.wav", sfx_countdown),
    ("go.wav", sfx_go),
    ("combo.wav", sfx_combo),
    ("music-title.wav", title_theme),
    ("music-hub.wav", hub_theme),
    ("music-trial.wav", trial_theme),
]


def main(argv):
    out = Path(argv[1]) if len(argv) > 1 else Path("assets/audio/land")
    out.mkdir(parents=True, exist_ok=True)
    for name, build in OUTPUTS:
        build(out / name)
        print("wrote", out / name)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
