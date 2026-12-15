#!/usr/bin/env python3
"""Render arcade scores and cues, without samples or plug-ins."""
from array import array
from functools import lru_cache
from math import exp, pi, sin, tanh
from pathlib import Path
from random import Random
import sys
import wave

OUT = Path.cwd()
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
