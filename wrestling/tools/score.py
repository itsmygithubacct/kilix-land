#!/usr/bin/env python3
"""Render the five arena themes and 22 wrestling cues from scratch."""
from math import exp, sin, pi
from random import Random
from pathlib import Path
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "cabinet"))
import synth
from synth import RATE, chord, cue, export, layer, note, sweep

OUT = synth.OUT = Path(__file__).resolve().parents[2] / "assets/wrestling/audio"


def gong():
    # Inharmonic bronze partials, two closely spaced rings and a late echo.
    notes = [(655, .8), (661, .48), (1152, .51), (1724, .26), (2905, .21)]
    events = []
    for hz, gain in notes:
        tone = [sin(2*pi*hz*t/RATE)*exp(-4.3*t/RATE)
                for t in range(round(1.1*RATE))]
        events.extend(((0, gain, tone), (.21, gain*.7, tone), (.46, gain*.25, tone)))
    cue("bell", (0, .57, sweep(.09, 2120, 289, .89)), *events)


def cheer():
    # A bed of filtered noise, many slightly different vowel glides, claps.
    rng = Random(23858)
    length = 2*RATE
    waves = [0.] * length
    for j in range(85):
        pos = rng.randrange(RATE//2)
        hz = rng.uniform(225, 595)
        size = rng.randrange(RATE//2, RATE)
        layer(waves, pos, [sin((hz+26*sin(pi*i/size))*2*pi*i/RATE)*
                          sin(pi*i/size) for i in range(size)], .024)
        layer(waves, rng.randrange(length-7000), sweep(.12, 1960, 261, .95,
              5.1, .001, .47, j), .25)
    fast = slow = 0
    for i in range(length):
        rnd = rng.uniform(-1, 1)
        fast += .27*(rnd-fast)
        slow += .04*(rnd-slow)
        waves[i] = (waves[i]+.8*(fast-slow))*min(1., i/5200, (length-i)/28000)
    export("crowd", waves, .85)


def effects():
    gong()
    cheer()
    chord("nav", [75, 82], "pluck", .019, .086)
    chord("accept", [60, 67, 79], "bell", .041, .21)
    chord("cancel", [74, 67], "pluck", .046, .21)
    chord("hype", [67, 74, 79, 86], "bell", .09, .5)
    chord("fanfare", [55, 67, 74, 78, 79, 78, 79, 83, 86], "lead", .12, .67)
    chord("warning", [79], "pluck", 0, .14)
    chord("miss", [48, 46], "bass", .09, .17)
    cue("step", (0, 1, sweep(.19, 420, 63, .86, 4, .015, .29)))
    cue("whoosh", (0, 1, sweep(.19, 750, 92, .91, 2, .083, .52)))
    cue("smack", (0, .81, sweep(.135, 1520, 103, .71, 5, .0006, .88)),
        (.008, 1, sweep(.191, 205, 76, .17)))
    cue("thud", (0, .77, sweep(.21, 460, 136, .92, 5, .001, .57)),
        (.002, 1.1, sweep(.44, 192, 44, .08, 5.5)),
        (.032, .43, sweep(.53, 93, 54, .29, 3)),
        (.059, .59, sweep(.34, 375, 41, .85, 4, .003, .2, 3)))
    cue("catch", (0, 1, sweep(.156, 333, 100, .45)),
        (.042, .73, sweep(.115, 410, 160, .97)))
    cue("slap", (0, .95, sweep(.14, 1494, 111, .72, 4, .0007, .77)),
        (.008, 1, sweep(.28, 215, 64, .12, 6)),
        (.055, .28, sweep(.28, 910, 192, .76)))
    cue("escape", (0, .7, sweep(.21, 81, 603, .53)),
        (.025, .58, sweep(.35, 816, 1375, .07, 3.4)))
    cue("shield", (0, .79, sweep(.112, 1166, 204, .71)),
        (.01, 1, sweep(.196, 136, 142, .22)))
    cue("counter", (0, .77, sweep(.22, 505, 923, .08)),
        (.02, .64, sweep(.42, 1160, 1247, .03)),
        (.066, .4, sweep(.42, 1783, 1890)))
    cue("bounce", (0, .86, sweep(.29, 118, 365, .24, 4)),
        (.035, .8, sweep(.26, 460, 101, .11, 4.8)))
    cue("launch", (0, 1, sweep(.34, 303, 740, .81, 2.1, .07, .35)))
    cue("lift", (0, 1, sweep(.275, 66, 188, .42, 2.2, .049, .38)))
    cue("charge", (0, .8, sweep(.47, 85, 596, .14, 1.7, .14)),
        (.24, .77, sweep(.69, 780, 89, .57, 3)),
        (.24, 1.12, sweep(.74, 232, 38, .063, 3.6)))


# Entrances are written as eight-bar call and response phrases, then
# reprised over a busier second half. Offsets count sixteenth notes.
SCORE = (
    ("marquee", 38, 126, (0, 3, -2, -4), "lead", (0, 7, 7, 10, 12, 15, 14, 10)),
    ("foundry", 36, 132, (0, -2, 0, 3), "lead", (0, 0, 3, 5, 7, 12, 10, 7)),
    ("grid", 35, 148, (0, 3, 5, -2), "pluck", (12, 10, 5, 7, 3, 10, 12, 7)),
    ("spire", 41, 136, (0, -5, -2, 0), "bell", (0, 7, 14, 12, 15, 14, 10, 7)),
    ("orbit", 40, 142, (0, 5, 3, -2), "pluck", (7, 2, 3, 7, 10, 3, 14, 12)),
)


def anthem(name, key, tempo, chords, voice, tune):
    unit = round(RATE*15/tempo)
    track = [0.] * (256*unit)
    kick = sweep(.201, 184, 48, .035, 5)
    clap = sweep(.184, 493, 110, .91, 3.8, .001, .75)
    drum = sweep(.311, 192, 113, .29, 4.1)
    hi = sweep(.094, 0, 0, 1, 4.2, .0007, .99)
    hat = [b-a for a, b in zip(hi, hi[1:])]
    for bar in range(16):
        root = key + chords[bar % 4]

        def play(step, sample, gain):
            layer(track, (bar*16+step)*unit, sample, gain)

        for j in (0, 3, 8, 10, 14) if name != "grid" else (0, 4, 8, 12):
            play(j, kick, .96)
        for j in (4, 12):
            play(j, drum, .52)
            play(j, clap, .5)
            play(j+1, clap, .14)
        for j in range(0, 16, 2):
            play(j, hat, .05 if j % 4 == 0 else .092)
        if bar % 4 == 3:
            play(14, drum, .44)
            play(15, clap, .4)
        for j, pitch in ((0, 0), (3, 0), (5, 12), (8, 0), (11, 7), (14, 10)):
            play(j, note("bass", root+pitch, unit*3), .36)
        for pitch in (12, 19, 24):
            play(0, note("pad", root+pitch, unit*17), .115)
        if bar >= 8:
            for j in (0, 6, 9):
                play(j, note("lead", root+12, unit*3), .106)
                play(j, note("lead", root+19, unit*3), .09)
        if bar in (3, 11):
            continue
        for k, j in enumerate((0, 4, 6, 11)):
            interval = tune[k+(bar % 2)*4]
            pitch = key+24+interval+(12 if bar in (7, 14) else 0)
            length = (5, 2, 5, 4)[k]*unit
            line = note(voice, pitch, length)
            play(j, line, .29)
            play(j+3, line, .059)
            if bar % 4 == 2:
                play(j, note("bell", pitch+7, length), .071)
    export("music-"+name, track, .82)


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    effects()
    for track in SCORE:
        anthem(*track)
    print("Rendered 22 cues and five wrestling themes at 44.1 kHz.")
