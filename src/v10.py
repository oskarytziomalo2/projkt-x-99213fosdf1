"""Deepwild 5.6 audio: biome music (cave, snow, sea) + ambiences (cave, snow, sea, fire)."""
import sys, os, random, numpy as np
sys.argv = [sys.argv[0], 'none']          # keep sfx.py from running its own __main__ blocks
from compose import Song, chord, arpeggio, pad, bassline, finish
import sfx as X
from sfx import T, bp, lpf, hpf, noise, modal, loopify, save_st, wind, render, SR, rng

# =============== CAVE: dark, echoing - celesta drops, low strings, drone (C# minor) ===============
def cave():
    random.seed(61)
    s = Song(58, 16)
    C = ['C#m', 'A', 'F#m', 'G#', 'C#m', 'E', 'F#m', 'G#']
    CEL, STR, DRONE, HARP, CHOIR = 0, 1, 2, 3, 4
    for bar in range(16):
        bass, pcs, root = chord(C[bar % 8])
        s.note(DRONE, 25 + ((root - 25) % 12), bar * 4, 4, 52)
    s.melody(CEL, 'G#5/3 E5/1 C#5/2 r/2 B4/1 C#5/1 E5/2 G#5/2 r/2 F#5/1 E5/1 C#5/4 r/4 '
                  'E5/2 G#5/2 B5/3 A5/1 G#5/2 F#5/2 E5/4 D#5/2 B4/2 C#5/8', 0, vel=55)
    arpeggio(s, HARP, C + C, 0, [0, 2, 4, 3], 34, low=40, step=1.0, accent=False)
    pad(s, STR, C + C, 0, 30, low=49, high=64)
    pad(s, CHOIR, C, 8, 24, low=56, high=68)
    finish(s, {CEL: 8, STR: 49, DRONE: 89, HARP: 46, CHOIR: 53}, 'm_cave.ogg', rev_sec=4.5, rev_decay=1.4, wet=0.55, seed=21, bright=0.2, target_rms=0.07)

# =============== SNOW: music box + soft strings + flute (D major, waltz feel) ===============
def snow():
    random.seed(71)
    s = Song(84, 16, beats=3)
    C = ['D', 'Bm', 'G', 'A', 'D', 'F#m', 'G', 'A', 'Bm', 'G', 'D', 'A', 'G', 'A', 'D', 'D']
    BOX, STR, FL, PIANO = 0, 1, 2, 3
    for bar, c in enumerate(C):
        bass, pcs, root = chord(c)
        s.note(PIANO, 38 + ((bass - 38) % 12), bar * 3, 3, 40)
        for b in (1, 2):
            for k in [k for k in range(57, 70) if k % 12 in pcs][:3]: s.note(PIANO, k, bar * 3 + b, 0.9, 28)
    s.melody(BOX, 'F#6/1 E6/1 D6/1 B5/2 D6/1 D6/1 E6/1 F#6/1 E6/3 '
                  'F#6/1 A6/1 F#6/1 E6/2 C#6/1 D6/1 E6/1 C#6/1 A5/3 '
                  'B5/1 C#6/1 D6/1 B5/2 G5/1 A5/1 D6/1 F#6/1 E6/3 '
                  'D6/1 E6/1 G6/1 F#6/1 E6/1 C#6/1 D6/3 D6/3', 0, vel=60)
    s.melody(FL, 'r/24 A5/3 B5/1 A5/1 F#5/1 G5/3 F#5/3 E5/6 D5/3 E5/3 F#5/3 E5/3 D5/6', 0, vel=50)
    pad(s, STR, C, 0, 30, low=50, high=66)
    finish(s, {BOX: 10, STR: 49, FL: 73, PIANO: 0}, 'm_snow.ogg', rev_sec=3.5, rev_decay=2.0, wet=0.4, seed=31, bright=0.45, target_rms=0.075)

# =============== SEA: jolly shanty - accordion, guitar, fiddle, bodhran (G major, 6/8) ===============
def sea():
    random.seed(81)
    s = Song(112, 16, beats=6)
    C = ['G', 'G', 'C', 'G', 'G', 'D', 'G', 'D', 'Em', 'C', 'G', 'D', 'Em', 'C', 'D', 'G']
    ACC, GTR, FID, BASS, DR = 0, 1, 2, 3, 9
    for bar, c in enumerate(C):
        bass, pcs, root = chord(c)
        b0 = bar * 6
        s.note(BASS, 31 + ((bass - 31) % 12), b0, 2.8, 78); s.note(BASS, 31 + ((root + 7 - 31) % 12), b0 + 3, 2.8, 70)
        ks = [k for k in range(52, 66) if k % 12 in pcs][:3]
        for b in (0, 1.5, 3, 4.5):
            for k in ks: s.note(GTR, k, b0 + b, 1.2, 58 if b in (0, 3) else 46)
        for b, k, v in ((0, 36, 92), (3, 36, 80), (1.5, 38, 60), (4.5, 38, 70), (5, 38, 50)): s.note(DR, k, b0 + b, 0.3, v)
    mel = ('D5/1 G5/2 G5/1 G5/1 A5/1 B5/2 G5/1 D5/2 D5/1 E5/2 C5/1 E5/2 G5/1 D5/3 r/3 '
           'D5/1 G5/2 G5/1 G5/1 A5/1 B5/2 C6/1 D6/2 B5/1 A5/2 F#5/1 A5/2 F#5/1 G5/3 r/3 '
           'B5/1 E6/2 E6/1 D6/2 B5/1 C6/2 A5/1 E5/3 D5/1 G5/2 B5/1 A5/2 F#5/1 D5/3 r/3 '
           'B5/1 E6/2 D6/1 B5/2 G5/1 C6/2 E6/1 C6/2 A5/1 F#5/2 A5/1 D6/2 C6/1 B5/3 G5/3')
    s.melody(ACC, mel, 0, vel=72)
    s.melody(FID, mel, 8, vel=60, octave_shift=0, legato=0.9)
    finish(s, {ACC: 21, GTR: 25, FID: 40, BASS: 32, DR: 0}, 'm_sea.ogg', tail=2.5, rev_sec=1.6, rev_decay=3.5, wet=0.22, seed=41, bright=0.6, target_rms=0.09)

# =============== ambiences ===============
def ambience_v10():
    L = 24; d = L + 3; n_ = int(d * SR); t = T(d)
    # cave: deep rumble + water drips with long echoes + distant stone creaks
    y = np.stack([lpf(rng.standard_normal(n_), 90) * 0.9 for _ in range(2)], 1)
    for i in range(70):
        o = int(rng.uniform(0, L) * SR); f = rng.uniform(900, 2600)
        g = modal([f, f * 1.9], [rng.uniform(0.03, 0.08), 0.02], [1, 0.3], 0.25, 0) * rng.uniform(0.2, 0.8)
        p = rng.uniform(0.1, 0.9)
        for e in range(4):   # echoes
            oo = o + int(e * rng.uniform(0.18, 0.3) * SR); a = 0.45 ** e
            if oo + len(g) < n_: y[oo:oo + len(g), 0] += g * a * (1 - p); y[oo:oo + len(g), 1] += g * a * p
    for i in range(6):
        o = int(rng.uniform(0, L) * SR); dd = rng.uniform(0.6, 1.2); cr = bp(noise(dd), 120, 600) * np.sin(np.pi * np.linspace(0, 1, int(dd * SR))) * 0.6
        if o + len(cr) < n_: y[o:o + len(cr), :] += cr[:, None] * 0.5
    save_st('amb_cave', loopify(y, L * SR, 2.5), 0.04)
    # snow: cold whistling wind gusts
    y = np.zeros((n_, 2))
    for c in range(2):
        gust = 0.35 + 0.65 * (0.5 + 0.5 * np.sin(2 * np.pi * (0.04 + 0.015 * c) * t + c * 2)) ** 2
        hiss = bp(rng.standard_normal(n_), 900, 4500) * 0.35
        whistle = np.zeros(n_)
        for f0 in (620, 880):
            ph = 2 * np.pi * np.cumsum(f0 * (1 + 0.06 * np.sin(2 * np.pi * 0.09 * t + c))) / SR
            whistle += np.sin(ph) * 0.05 * (0.5 + 0.5 * np.sin(2 * np.pi * 0.05 * t + f0))
        y[:, c] = (lpf(rng.standard_normal(n_), 400) * 0.8 + hiss + whistle) * gust
    save_st('amb_snow', loopify(y, L * SR, 2.5), 0.05)
    # sea: waves + seagulls
    y = np.zeros((n_, 2))
    for c in range(2):
        sw = 0.5 + 0.5 * np.sin(2 * np.pi * t / (6.0 + c * 0.7) + c) ** 3
        y[:, c] = lpf(rng.standard_normal(n_), 700) * (0.3 + 0.9 * np.clip(sw, 0, 1)) + bp(rng.standard_normal(n_), 1500, 6000) * 0.25 * np.clip(sw, 0, 1) ** 4
    ev = []
    for i in range(10):
        t0 = rng.uniform(0, L - 2); ch = int(rng.integers(0, 2))
        for k in range(int(rng.integers(2, 4))):
            kk = int(rng.choice([86, 88, 91])); ev += [(t0 + k * 0.28, 'on', ch, kk, int(rng.integers(40, 70))), (t0 + k * 0.28 + 0.22, 'off', ch, kk, 0)]
    gulls = render(ev, d, {0: 123, 1: 123})   # bird tweet preset, high notes ~ gulls
    y = y / np.abs(y).max() * 0.7 + gulls / (np.abs(gulls).max() + 1e-9) * 0.25
    save_st('amb_sea', loopify(y, L * SR, 2.5), 0.06)
    # fire: crackles + low roar
    y = np.stack([lpf(rng.standard_normal(n_), 250) * 0.5 for _ in range(2)], 1)
    for i in range(900):
        o = int(rng.uniform(0, d - 0.02) * SR); L2 = rng.uniform(0.001, 0.006)
        g = hpf(noise(L2), 1500) * np.hanning(int(L2 * SR)) * rng.uniform(0.2, 1.0) ** 2
        p = rng.uniform()
        y[o:o + len(g), 0] += g * (1 - p) * 1.5; y[o:o + len(g), 1] += g * p * 1.5
    save_st('amb_fire', loopify(y, L * SR, 2.5), 0.05)

if __name__ == '__main__':
    os.chdir(os.path.dirname(os.path.abspath(__file__)))
    cave(); snow(); sea(); ambience_v10(); print('v10 audio done')
