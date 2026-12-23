#!/usr/bin/env python3
"""Generate original chiptune music and sound effects for Super Fighters 2D.

Outputs C source arrays: source/music_data.c and source/sfx_data.c.
Samples are signed 8-bit PCM at 11025 Hz, mono.
"""
import math
import os
import random

SR = 11025
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "source")

NOTE_BASE = {"C": 0, "C#": 1, "D": 2, "D#": 3, "E": 4, "F": 5, "F#": 6,
             "G": 7, "G#": 8, "A": 9, "A#": 10, "B": 11}


def freq(note):
    """note like 'A4' or 'C#5' -> Hz"""
    if note is None:
        return 0.0
    name = note[:-1]
    octv = int(note[-1])
    midi = 12 * (octv + 1) + NOTE_BASE[name]
    return 440.0 * (2.0 ** ((midi - 69) / 12.0))


def clamp8(v):
    v = int(v)
    if v < -128:
        return -128
    if v > 127:
        return 127
    return v


def osc(kind, phase, duty=0.5):
    """phase is 0..1"""
    if kind == "sq":
        return 1.0 if (phase % 1.0) < duty else -1.0
    if kind == "tri":
        p = phase % 1.0
        return 4.0 * abs(p - 0.5) - 1.0
    if kind == "saw":
        return 2.0 * (phase % 1.0) - 1.0
    if kind == "sine":
        return math.sin(2.0 * math.pi * phase)
    return 0.0


class Track:
    def __init__(self, seconds):
        self.n = int(seconds * SR)
        self.buf = [0.0] * self.n

    def add_tone(self, start, dur, f0, f1, kind, vol, duty=0.5, attack=0.004, release=0.02):
        i0 = int(start * SR)
        n = int(dur * SR)
        ph = 0.0
        for i in range(n):
            t = i / max(1, n - 1)
            f = f0 + (f1 - f0) * t
            ph += f / SR
            env = 1.0
            atk = int(attack * SR)
            rel = int(release * SR)
            if i < atk:
                env = i / max(1, atk)
            if i > n - rel:
                env = min(env, (n - i) / max(1, rel))
            # decay for plucks
            env *= 0.55 + 0.45 * (1.0 - t)
            idx = (i0 + i) % self.n
            self.buf[idx] += osc(kind, ph, duty) * vol * env

    def add_noise(self, start, dur, vol, decay=1.0, lowpass=0.0, seed=1):
        rnd = random.Random(seed)
        i0 = int(start * SR)
        n = int(dur * SR)
        prev = 0.0
        for i in range(n):
            t = i / max(1, n - 1)
            x = rnd.uniform(-1.0, 1.0)
            if lowpass > 0:
                prev = prev * lowpass + x * (1.0 - lowpass)
                x = prev
            env = (1.0 - t) ** decay
            idx = (i0 + i) % self.n
            self.buf[idx] += x * vol * env

    def to_pcm(self):
        # soft clip
        out = []
        for v in self.buf:
            out.append(clamp8(v * 110.0))
        return out


def bars(track, bpm, bars, chords, lead, bass_pat, drum_pat, lead_kind="sq", duty=0.25, vol_lead=0.42):
    beat = 60.0 / bpm
    bar_dur = beat * 4.0
    step = beat / 4.0  # 16th note
    for b in range(bars):
        chord = chords[b % len(chords)]
        t0 = b * bar_dur
        # bass: root notes on pattern (list of (step, note, length_steps))
        for (st, note, ln) in bass_pat:
            f = freq(note if note else chord[0])
            track.add_tone(t0 + st * step, ln * step * 0.92, f, f, "tri", 0.30)
            track.add_tone(t0 + st * step, ln * step * 0.8, f * 2, f * 2, "sq", 0.07, 0.5)
        # lead melody for this bar
        for (st, note, ln) in lead[b % len(lead)]:
            if note is None:
                continue
            f = freq(note)
            track.add_tone(t0 + st * step, ln * step * 0.95, f, f, lead_kind, vol_lead, duty)
        # drums
        for (st, kind) in drum_pat:
            ts = t0 + st * step
            if kind == "k":
                track.add_tone(ts, 0.075, 150, 42, "sine", 0.55, attack=0.001, release=0.01)
            elif kind == "s":
                track.add_noise(ts, 0.11, 0.30, decay=2.0, lowpass=0.25, seed=3 + b)
            elif kind == "h":
                track.add_noise(ts, 0.03, 0.13, decay=1.5, lowpass=0.05, seed=11 + b)


def make_title():
    bpm = 126
    beat = 60.0 / bpm
    chords = [("A2", "C4", "E4"), ("F2", "A3", "C4"), ("C3", "E4", "G4"), ("G2", "B3", "D4")]
    lead = [
        [(0, "A4", 2), (2, "C5", 2), (4, "E5", 2), (6, "C5", 2), (8, "D5", 2), (10, "E5", 2), (12, "C5", 4)],
        [(0, "F5", 2), (2, "E5", 2), (4, "C5", 4), (8, "A4", 2), (10, "C5", 2), (12, "F5", 4)],
        [(0, "G5", 2), (2, "E5", 2), (4, "C5", 2), (6, "E5", 2), (8, "G5", 3), (11, "E5", 1), (12, "C5", 4)],
        [(0, "D5", 2), (2, "G5", 2), (4, "B4", 2), (6, "D5", 2), (8, "G5", 2), (10, "D5", 2), (12, "B4", 4)],
    ]
    bass_pat = [(0, None, 3), (4, None, 3), (8, None, 3), (12, None, 3)]
    drums = [(0, "k"), (4, "h"), (8, "s"), (10, "h"), (12, "h")]
    tr = Track(4 * (60.0 / bpm) * 4.0)
    bars(tr, bpm, 4, chords, lead, bass_pat, drums, "sq", 0.25, 0.38)
    # add a soft arp layer an octave up
    step = beat / 4.0
    for b in range(4):
        c = chords[b]
        t0 = b * 60.0 / bpm * 4.0
        for k in range(8):
            n = c[1] if k % 2 == 0 else c[2]
            tr.add_tone(t0 + k * 2 * step, step * 1.6, freq(n) * 2, freq(n) * 2, "sq", 0.09, 0.125)
    return tr.to_pcm()


def make_battle():
    bpm = 164
    beat = 60.0 / bpm
    chords = [("A2", "A3", "C4"), ("E2", "E3", "G3"), ("F2", "F3", "A3"), ("G2", "G3", "B3")]
    lead = [
        [(0, "A4", 1), (1, "C5", 1), (2, "E5", 2), (4, "A5", 1), (5, "E5", 1), (6, "C5", 2), (8, "D5", 2), (10, "E5", 2), (12, "C5", 2), (14, "A4", 2)],
        [(0, "E5", 2), (2, "G5", 2), (4, "B4", 2), (6, "E5", 2), (8, "G5", 1), (9, "E5", 1), (10, "D5", 2), (12, "B4", 4)],
        [(0, "F5", 1), (1, "A5", 1), (2, "C6", 2), (4, "A5", 1), (5, "F5", 1), (6, "C5", 2), (8, "A4", 2), (10, "C5", 2), (12, "F5", 4)],
        [(0, "G5", 2), (2, "D5", 2), (4, "B4", 2), (6, "G4", 2), (8, "A4", 1), (9, "B4", 1), (10, "C5", 1), (11, "D5", 1), (12, "E5", 2), (14, "G5", 2)],
    ]
    bass_pat = [(0, None, 1), (2, None, 1), (4, None, 1), (6, None, 1),
                (8, None, 1), (10, None, 1), (12, None, 1), (14, None, 1)]
    drums = [(0, "k"), (2, "h"), (4, "s"), (6, "h"), (8, "k"), (10, "h"), (12, "s"), (14, "h"), (15, "h")]
    tr = Track(8 * (60.0 / bpm) * 4.0)
    bars(tr, bpm, 8, chords, lead, bass_pat, drums, "sq", 0.125, 0.40)
    # arpeggio sparkle every bar
    step = beat / 4.0
    for b in range(8):
        c = chords[b % 4]
        t0 = b * 60.0 / bpm * 4.0
        notes = [c[1], c[2], c[1], c[2]]
        for k in range(16):
            f = freq(notes[k % 4]) * 4
            tr.add_tone(t0 + k * step, step * 0.8, f, f, "sq", 0.055, 0.5)
    return tr.to_pcm()


def sfx_sweep(dur, f0, f1, kind="sq", vol=0.6, duty=0.5, decay=0.0):
    n = int(dur * SR)
    out = []
    ph = 0.0
    for i in range(n):
        t = i / max(1, n - 1)
        f = f0 + (f1 - f0) * t
        ph += f / SR
        env = (1.0 - t) if decay > 0 else 1.0
        if decay == 0:
            env = 1.0 - t * t
        v = osc(kind, ph, duty) * vol * env
        out.append(clamp8(v * 100))
    return out


def sfx_noise(dur, vol=0.6, decay=1.5, seed=5, lowpass=0.0, start_f=0.0):
    rnd = random.Random(seed)
    n = int(dur * SR)
    out = []
    prev = 0.0
    for i in range(n):
        t = i / max(1, n - 1)
        x = rnd.uniform(-1.0, 1.0)
        if lowpass > 0:
            prev = prev * lowpass + x * (1.0 - lowpass)
            x = prev
        v = x * vol * ((1.0 - t) ** decay)
        out.append(clamp8(v * 100))
    return out


def mix(*parts):
    n = max(len(p) for p in parts)
    out = [0] * n
    for p in parts:
        for i, v in enumerate(p):
            out[i] = clamp8(out[i] + v)
    return out


def make_sfx():
    s = {}
    s["menu_move"] = sfx_sweep(0.045, 660, 880, "sq", 0.45, 0.25)
    s["menu_select"] = mix(sfx_sweep(0.06, 660, 660, "sq", 0.5, 0.25), [0] * 0 + sfx_sweep(0.09, 990, 1320, "sq", 0.5, 0.25))
    s["menu_select"] = s["menu_select"][:int(0.13 * SR)]
    s["menu_back"] = sfx_sweep(0.08, 520, 300, "sq", 0.45, 0.25)
    s["jump"] = sfx_sweep(0.13, 320, 760, "sq", 0.45, 0.5)
    s["djump"] = sfx_sweep(0.14, 560, 1100, "sq", 0.42, 0.25)
    s["hit1"] = mix(sfx_noise(0.07, 0.55, 2.2, 2, 0.1), sfx_sweep(0.07, 300, 140, "sq", 0.45, 0.5))
    s["hit2"] = mix(sfx_noise(0.11, 0.65, 2.0, 4, 0.3), sfx_sweep(0.11, 220, 80, "sq", 0.5, 0.5))
    s["hit3"] = mix(sfx_noise(0.20, 0.8, 1.6, 7, 0.55), sfx_sweep(0.20, 170, 45, "tri", 0.7, 0.5))
    s["shield"] = sfx_sweep(0.11, 980, 420, "tri", 0.55, 0.5, decay=1.0)
    s["ko"] = mix(sfx_sweep(0.55, 760, 60, "sq", 0.5, 0.5, decay=1.0), sfx_noise(0.55, 0.8, 1.2, 9, 0.4))
    s["special"] = sfx_sweep(0.28, 240, 980, "sq", 0.5, 0.125, decay=0.4)
    s["proj"] = mix(sfx_sweep(0.20, 1200, 420, "sq", 0.45, 0.25, decay=0.8), sfx_noise(0.12, 0.25, 2.5, 13, 0.05))
    s["land"] = mix(sfx_noise(0.05, 0.45, 2.5, 17, 0.7), sfx_sweep(0.05, 120, 60, "sine", 0.5, 0.5))
    s["start"] = mix(sfx_sweep(0.10, 523, 523, "sq", 0.5, 0.25), [0] * int(0.09 * SR) + sfx_sweep(0.22, 784, 1046, "sq", 0.5, 0.25))[:int(0.32 * SR)]
    s["pause"] = sfx_sweep(0.09, 600, 400, "sq", 0.4, 0.5)
    s["break"] = mix(sfx_noise(0.25, 0.7, 1.5, 21, 0.2), sfx_sweep(0.25, 400, 90, "sq", 0.5, 0.125))
    return s


def c_array(name, data):
    lines = ["const signed char %s[%d] = {" % (name, len(data))]
    for i in range(0, len(data), 24):
        lines.append("\t" + ",".join(str(v) for v in data[i:i + 24]) + ",")
    lines.append("};")
    lines.append("const unsigned int %s_len = %d;" % (name, len(data)))
    return "\n".join(lines)


SFX_ORDER = ["menu_move", "menu_select", "menu_back", "jump", "djump",
             "hit1", "hit2", "hit3", "shield", "ko", "special", "proj",
             "land", "start", "pause", "break"]


def main():
    title = make_title()
    battle = make_battle()
    with open(os.path.join(ROOT, "music_data.c"), "w") as f:
        f.write("/* Generated by tools/gen_audio.py. Original chiptune music. */\n")
        f.write('#include "audio.h"\n\n')
        f.write(c_array("music_title", title) + "\n\n")
        f.write(c_array("music_battle", battle) + "\n")
    sfx = make_sfx()
    with open(os.path.join(ROOT, "sfx_data.c"), "w") as f:
        f.write("/* Generated by tools/gen_audio.py. Original sound effects. */\n")
        f.write('#include "audio.h"\n\n')
        for i, name in enumerate(SFX_ORDER):
            f.write("#define SFX_%s %d\n" % (name.upper(), i)) if False else None
        for name in SFX_ORDER:
            f.write(c_array("sfx_" + name, sfx[name]) + "\n\n")
        f.write("const signed char *const sfx_table[SFX_COUNT] = {\n\t")
        f.write(",\n\t".join("sfx_" + n for n in SFX_ORDER))
        f.write("\n};\n")
        f.write("const unsigned int sfx_table_len[SFX_COUNT] = {\n\t")
        f.write(",\n\t".join("sfx_%s_len" % n for n in SFX_ORDER))
        f.write("\n};\n")
    print("music_title", len(title), "music_battle", len(battle))
    for n in SFX_ORDER:
        print("sfx", n, len(sfx[n]))


if __name__ == "__main__":
    main()
