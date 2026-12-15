#!/usr/bin/env python3
"""Compose five loopable scores and the ringside effects from oscillators."""
from functools import lru_cache
from math import exp, pi, sin, tanh
from pathlib import Path
from random import Random
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "cabinet"))
import synth
from synth import RATE, TAU, chord, cue, export, layer, note, sweep, tone

OUT = synth.OUT = Path(__file__).resolve().parents[2] / "assets/boxing/audio"


def ring():
    # The longer ringing modes are a little sharp of the fundamental.
    layers = [(0, .63, sweep(.075, 2822, 445, .75, 7, .0005))]
    for freq, amp, damp in [(714, 1, 3), (720, .49, 3.8), (1240, .25, 5),
                            (1849, .36, 6), (2922, .18, 7.6), (3150, .12, 9)]:
        bell = [sin(TAU*freq*i/RATE) * exp(-damp*i/RATE)
                for i in range(round(1.45*RATE))]
        layers.append((0, amp, bell))
    cue("bell", *layers)
    cue("triple", *((t+d, a, s) for d in (0, .203, .411) for t, a, s in layers))


def audience():
    rng = Random(4007)
    signal = [0.] * (RATE*2)
    for i in range(90):
        start = rng.randrange(RATE//2)
        size = rng.randrange(RATE//2, RATE+RATE//4)
        freq = rng.uniform(220, 670)
        layer(signal, start, [sin(TAU*(freq+18*sin(pi*j/size))*j/RATE) *
                              sin(pi*j/size) for j in range(size)], .026)
        layer(signal, rng.randrange(len(signal)-5300),
              sweep(.11, 1340, 319, .96, 7, .0007, .66, i), .22)
    hi = lo = 0
    for i in range(len(signal)):
        v = rng.uniform(-1, 1)
        hi += (v-hi)*.34
        lo += (v-lo)*.056
        signal[i] = (signal[i]+(hi-lo)*.57)*min(1, i/6500, (len(signal)-i)/33000)
    export("crowd", signal, .77)


def effects():
    ring()
    audience()
    chord("select", [72, 79], "pluck", .018, .084)
    chord("confirm", [60, 67, 72, 76], "pluck", .032, .22)
    chord("cancel", [70, 65], "pluck", .03, .115)
    chord("parry", [77, 89], "bell", .034, .19)
    chord("good", [76, 83], "pluck", .038, .15)
    chord("miss", [52, 48], "bass", .037, .116)
    chord("rise", [58, 65, 70, 72], "lead", .052, .23)
    chord("full", [60, 67, 76, 79], "bell", .055, .26)
    chord("record", [72, 74, 77, 81, 84, 89], "bell", .055, .37)
    chord("win", [58, 62, 65, 70, 69, 70, 74, 77, 82], "lead", .123, .53)
    for name, freq, length, snap, bottom, seed in [
            ("jab", 255, .184, .97, 89, 20), ("hook", 200, .29, .79, 47, 8),
            ("body", 149, .326, .37, 50, 5), ("glove", 322, .14, .77, 120, 24),
            ("bag", 180, .33, .66, 53, 23), ("crack", 344, .25, 1, 76, 18)]:
        cue(name, (0, snap, sweep(length*.55, 1740, 212, .82, 6, .0006, .7, seed)),
            (.004, 1.08, sweep(length, freq, bottom, .15, 4.3, .002, .27, seed)),
            (.03, .49, sweep(length, 413, 68, .91, 5.7, .003, .22, seed+2)),
            (.051, .18, sweep(length, 634, bottom, .49, 5.5, .006, .49, seed+4)))
    cue("step", (0, 1, sweep(.145, 345, 85, .89, 4.2, .01, .19)))
    cue("swish", (0, 1, sweep(.158, 623, 98, .94, 3, .065, .23)))
    cue("slip", (0, 1, sweep(.213, 441, 1092, .9, 3.9, .038, .58)))
    cue("rope", (0, .72, sweep(.21, 623, 125, .94, 1.6, .07, .5)),
        (.18, 1, sweep(.077, 285, 67, .51)))
    cue("drop", (0, .75, sweep(.386, 425, 52, .83, 4.2, .002, .33)),
        (.023, 1, sweep(.62, 95, 37, .1, 5.1)),
        (.11, .37, sweep(.53, 245, 93, .77, 3.8)))
    cue("signature", (0, .67, sweep(.46, 64, 994, .27, 1.7, .17)),
        (.27, .45, sweep(.39, 944, 76, .59, 5)),
        (.3, 1, sweep(.56, 153, 37, .16, 3.5)))
    cue("rebound", *((t, a, sweep(.084, 495, 132, .52))
                     for t, a in [(0, 1), (.075, .8), (.15, .52)]))
    cue("count", (0, .78, sweep(.2, 150, 49, .21)),
        (.04, .67, sweep(.096, 702, 123, .87)))
    cue("ten", *((t, 1, sweep(.1, 695, 311, .21)) for t in (0, .14, .28)))


# Different brass attacks for the entrance fanfare and the quieter answers.
@lru_cache(maxsize=96)
def brass(midi, frames):
    out = []
    base = TAU*tone(midi)/RATE
    for i in range(frames):
        t = i/frames
        p = base*(i-22*(1-exp(-i/900)))+.026*sin(i*31/RATE)
        v = sin(p)+.27*sin(2*p+.2)+.15*sin(3*p)
        out.append(tanh(1.55*v)*min(1, i/560, (frames-i)/1100)*exp(-1.3*t))
    return out


# Key, tempo, chord roots, melody and section instrumentation.
THEMES = [
    ("walkout", 38, 124, (0, 0, 3, -2), (0, 3, 7, 12, 10, 7, 5, 7), "brass"),
    ("switchyard", 36, 111, (0, 5, 0, -2), (7, 10, 7, 3, 5, 3, 0, -2), "pluck"),
    ("pier", 40, 132, (0, -2, 3, -5), (0, 7, 12, 15, 14, 12, 10, 7), "lead"),
    ("sunspire", 41, 128, (0, 3, -2, 5), (12, 10, 7, 3, 5, 7, 12, 14), "bell"),
    ("orbit", 35, 147, (0, 3, 0, -2), (0, 7, 10, 7, 14, 10, 15, 14), "brass")
]


def theme(name, key, bpm, harmony, melody, voice):
    step = round(RATE*15/bpm)
    track = [0.]*(16*16*step)
    kick = sweep(.21, 176, 48, .035, 5.7)
    snare = sweep(.197, 570, 114, .85, 4, .001, .54)
    wood = sweep(.18, 256, 149, .21)
    hi = sweep(.094, 0, 0, 1, 4.8, .0008, 1)
    hat = [b-a for a, b in zip(hi, hi[1:])]
    for bar in range(16):
        root = key+harmony[bar % 4]

        def play(at, voice, level):
            layer(track, (bar*16+at)*step, voice, level)

        for at in ((0, 4, 8, 12) if name == "pier" else (0, 3, 7, 8, 11, 14)):
            play(at, kick, .84 if at % 4 == 0 else .59)
        for at in (4, 12):
            play(at, wood, .48)
            play(at, snare, .63)
        for at in range(0, 16, 2):
            play(at, hat, .079 if at % 4 else .043)
        if bar % 4 == 3:
            for at in (10, 13, 14, 15):
                play(at, snare, .32)
                play(at, wood, .28)
        for at, hz in ((0, 0), (3, 12), (6, 7), (8, 0), (11, 10), (13, 7)):
            play(at, note("bass", root+hz, 3*step), .39)
        for p in (12, 19, 27):
            play(0, note("pad", root+p, 17*step), .1)
        if bar % 4 in (1, 3) or bar >= 8:
            for at in (2, 6, 10, 14):
                play(at, brass(root+19, 2*step), .12)
                play(at, brass(root+24, 2*step), .1)
        if bar % 8 in (3, 5):
            continue
        for j, at in enumerate((0, 3, 6, 10)):
            pitch = key+24+melody[4*(bar % 2)+j]
            length = (2, 3, 4, 5)[j]*step
            voice_line = brass(pitch, length) if voice == "brass" else note(voice, pitch, length)
            play(at, voice_line, .27)
            play(at+3, voice_line, .057)
            if bar >= 8:
                play(at, note("pluck", pitch+7, length), .13)
    export("music-"+name, track, .83)


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    effects()
    for song in THEMES:
        theme(*song)
    print("Rendered 28 boxing cues and five themes at 44.1 kHz.")
