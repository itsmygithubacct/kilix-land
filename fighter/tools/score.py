#!/usr/bin/env python3
"""Render the Kilix Fighter score and cues, without samples or plug-ins."""
from array import array
from functools import lru_cache
from math import exp, pi, sin, tanh
from pathlib import Path
from random import Random
import sys
import wave

OUT = Path(__file__).resolve().parents[2] / "assets/fighter/audio"
RATE = 44100
TAU = 2 * pi


def export(name, samples, level):
    peak = max(map(abs, samples))
    gain = 1.6 / max(peak, 1e-5)
    pcm = array("h", (int(level * 32767 * tanh(v * gain)) for v in samples))
    if sys.byteorder != "little":
        pcm.byteswap()
    with wave.open(str(OUT / (name + ".wav")), "wb") as wav:
        wav.setparams((1, 2, RATE, len(pcm), "NONE", ""))
        wav.writeframes(pcm.tobytes())


def layer(track, offset, voice, gain=1):
    """Wrap tails into the loop head. Cue tails end at the clip edge."""
    length = len(track)
    for i, value in enumerate(voice):
        track[(i + offset) % length] += value * gain


def sweep(seconds, frequency, end, grit=.0, decay=5, attack=.002, blur=.35, seed=27):
    n = round(seconds * RATE)
    rand = Random(seed)
    prev = phase = 0
    values = []
    for i in range(n):
        t = i / n
        amp = min(1, i / (RATE * attack), (n - 1 - i) / 80) * exp(-decay*t)
        phase += TAU / RATE * (end + (frequency-end) * (1-t)**4)
        prev += (rand.uniform(-1, 1) - prev) * blur
        values.append(amp * ((1-grit) * sin(phase) + grit * prev * 2))
    return values


def tone(midi):
    return 440 * 2 ** ((midi - 69) / 12)


@lru_cache(maxsize=256)
def note(kind, midi, duration):
    w = TAU * tone(midi) / RATE
    out = []
    for j in range(duration):
        t = j / duration
        p = j * w
        if kind == "bass":
            v = sin(p) + .42*sin(2*p) + .18*sin(3*p)
            v = tanh(v * 1.6) * exp(-1.8*t)
        elif kind == "pad":
            v = (.62*sin(p) + .38*sin(p*1.006)) * sin(pi*t)
        elif kind == "pluck":
            v = sin(p + 1.35*sin(p*2.01)*exp(-4*t)) * exp(-4*t)
        elif kind == "bell":
            v = (sin(p) + .38*sin(p*3.01) + .13*sin(p*5.98))*exp(-3.5*t)
        else:
            v = tanh(1.9 * (sin(p) + .26*sin(2*p))) * exp(-2.1*t)
        out.append(v * min(1, j / 135, (duration-j-1) / 360))
    return out


def cue(name, *events):
    # Each layer gives an offset (seconds), mix gain, and oscillator.
    track = [0.] * (max(round(t*RATE) + len(v) for t, _, v in events) + 1)
    for t, gain, voice in events:
        layer(track, round(t*RATE), voice, gain)
    export(name, track, .94)


def chord(name, notes, kind="bell", spacing=.07, duration=.36):
    cue(name, *((i*spacing, 1, note(kind, n, round(duration*RATE)))
                for i, n in enumerate(notes)))


def effects():
    chord("cursor", [81, 88], "pluck", .023, .082)
    chord("confirm", [72, 76, 83], "pluck", .048, .22)
    chord("back", [78, 71], "pluck", .044, .18)
    chord("victory", [60, 64, 67, 72, 71, 76, 79, 84], "lead", .099, .54)
    chord("ready", [48, 67, 72], "bell", .045, .62)
    chord("power", [71, 78, 83, 90], "bell", .062, .28)
    chord("tick", [81], "lead", 0, .105)
    cue("start", (0, 1, sweep(.42, 211, 39, .11)),
        (.04, .45, sweep(.33, 980, 249, .38, 3)))
    cue("dash", (0, .75, sweep(.16, 620, 111, .88, 2.8, .037, .27)))
    cue("swish", (0, 1, sweep(.15, 598, 80, .95, 2, .061, .6)))
    cue("hit", (0, .8, sweep(.08, 1490, 189, .76, 5, .0004, .85)),
        (.009, 1, sweep(.176, 247, 76, .23)))
    cue("heavy", (0, 1, sweep(.105, 1703, 140, .68, 4, .0005, .88)),
        (.002, 1.4, sweep(.33, 191, 43, .16, 4)),
        (.049, .72, sweep(.31, 434, 56, .76, 4, .002, .25, 5)))
    cue("guard", (0, .9, sweep(.19, 730, 243, .42)),
        (.012, .7, sweep(.12, 141, 155)))
    cue("parry", (0, 1, sweep(.22, 805, 925, .16)),
        (.003, .83, sweep(.38, 1231, 1240)), (.04, .44, sweep(.48, 1871, 1850)))
    cue("break", (0, 1, sweep(.105, 1345, 199, .52)),
        (.027, .89, sweep(.36, 115, 39)),
        (.06, .38, sweep(.42, 1957, 407, .37)))
    cue("land", (0, .9, sweep(.26, 143, 43, .4)),
        (.03, .73, sweep(.23, 900, 110, .98, 6, .008, .26)))
    cue("cast", (0, 1, sweep(.36, 104, 681, .14, 2.7, .06)),
        (.084, .47, sweep(.33, 485, 113, .4, 2.6, .019)))
    cue("super", (0, .67, sweep(.52, 123, 714, .09, 1.4, .14)),
        (.21, 1.33, sweep(.7, 215, 34, .29, 3.5)),
        (.23, .6, sweep(.65, 1857, 116, .28, 2)))
    cue("ko", (0, .72, sweep(.26, 630, 54, .4)),
        (.07, 1, sweep(.79, 159, 32, .13, 3.9)),
        (.19, .45, sweep(.63, 537, 87, .49, 3.7)))


# Each track has a tonic, tempo, four bass roots, a syncopated kick
# pattern, instrument and two answering melodic phrases in semitones.
SCORE = [
    ("cabinet", 38, 120, (0, -4, -2, -5), (0, 6, 8, 14), "pluck",
     (0, 7, 10, 12, 10, 7), (14, 12, 15, 14, 10, 7)),
    ("hearthmarket", 40, 144, (0, 0, -5, -2), (0, 3, 8, 10, 14), "lead",
     (0, 3, 5, 7, 12, 10), (7, 10, 12, 15, 14, 12)),
    ("nullmarket", 35, 132, (0, -2, -4, -5), (0, 4, 8, 12), "pluck",
     (12, 10, 7, 3, 7, 2), (15, 10, 7, 14, 12, 7)),
    ("emberlight", 41, 136, (0, 3, -4, -2), (0, 6, 8, 11), "bell",
     (0, 7, 12, 14, 15, 12), (19, 17, 15, 14, 10, 12)),
    ("mapleloop", 36, 128, (0, -5, -2, 3), (0, 3, 6, 10, 13), "lead",
     (7, 3, 5, 7, 10, 12), (15, 14, 7, 10, 12, 3)),
]


def song(name, root, bpm, roots, beats, kind, call, reply):
    unit = round(RATE * 15 / bpm)
    track = [0.] * (16*16*unit)
    kick = sweep(.244, 185, 47, .055, 5, .0008)
    snap = sweep(.187, 340, 187, .68, 4.1, .0011, .69)
    snare = sweep(.276, 220, 162, .46, 4.3, .0009, .52)
    noise = sweep(.117, 0, 0, 1, 4.8, .0006, 1)
    hat = [b-a for a, b in zip(noise, noise[1:])]

    for bar in range(16):
        def add(beat, sample, gain):
            layer(track, (bar*16+beat)*unit, sample, gain)

        bass = root + roots[bar % 4]
        for step in beats:
            add(step, kick, .87)
        for step in (4, 12):
            add(step, snare, .49)
            add(step, snap, .32)
        for step in range(0, 16, 2):
            add(step, hat, .08 if step%4 else .047)
        if bar % 4 == 3:
            add(14, snap, .29)
            add(15, snare, .24)
        for step, interval in ((0, 0), (3, 12), (6, 0), (8, 0), (10, 7), (14, 12)):
            add(step, note("bass", bass+interval, unit*2), .35)
        for top in (12, 19, 24):
            add(0, note("pad", bass+top, unit*18), .11)
        if 4 <= bar < 12:
            for step, interval in ((2, 19), (6, 24), (11, 31), (14, 24)):
                add(step, note("pluck", bass+interval, unit*2), .116)
        if bar in (7, 14):
            continue
        phrase = call if bar % 2 == 0 else reply
        for idx, step in enumerate((0, 3, 6, 8, 11, 14)):
            if bar in (1, 5, 13) and idx in (0, 2, 4):
                continue
            key = root + 24 + phrase[idx]
            if bar in (10, 11):
                key += 12
            if bar == 15 and idx == 5:
                key = root + 24
            voice = note(kind, key, unit*(4 if idx in (0, 3) else 3))
            add(step, voice, .225)
            add(step+3, voice, .057)
    export("music-" + name, track, .86)


if __name__ == "__main__":
    OUT.mkdir(exist_ok=True)
    effects()
    for track in SCORE:
        song(*track)
    print("Rendered 19 cues and five looped tracks at 44.1 kHz.")
