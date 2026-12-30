#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""SIDECHAIN (4.1) on the host build: a pad on track A, a kick on track B. The kick as the
key pushes the pad down and lets it come back, muted too; off, the pad stays level. Four runs side by side, a few seconds."""
import shutil, subprocess, sys, tempfile, wave
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path
import numpy as np

ROOT = Path(__file__).resolve().parents[1]
TMP = Path(tempfile.mkdtemp(prefix="obv-sc-"))
EXE = TMP / "obv"
subprocess.run(["cc", "-O2", "-w", "-DOBV_HOST", "-I" + str(ROOT / "firmware/src"), "-I" + str(ROOT / "firmware/gen"),
                "-o", str(EXE), str(ROOT / "firmware/src/obervave.c")], check=True)
GLO, HOME, KICKS = 7, 8, [6000 + 600 * i for i in range(8)]


def run(name, lines):
    d = TMP / name
    d.mkdir()
    (d / "s.txt").write_text("\n".join(lines) + "\n")
    subprocess.run([str(EXE), str(d / "o"), str(d / "s.txt")], check=True, stdout=subprocess.DEVNULL)
    w = wave.open(str(d / "o.wav"))
    a = np.frombuffer(w.readframes(w.getnframes()), "<i2").reshape(-1, w.getnchannels()).astype(float)
    return w.getframerate(), a


def base(extra):
    """MIDI channel 1 (A), 2 (B); A a steady tone (INIT, sustain up), B the kick, no effects; kicks from 6 s, 0.6 s apart"""
    ls = [(2600, f"btn {GLO}"), (2800, "enc 4 1"), (2900, "midi 0xC0 70 0"), (2920, "midi 0xC1 64 0"),
          (2940, "midi 0xB0 24 0"), (2942, "midi 0xB0 69 0"), (2944, "midi 0xB0 77 0"), (2946, "midi 0xB0 81 0"), (2950, "midi 0xB0 43 127"), (2960, "midi 0xB0 33 0"), (5000, "midi 0x90 72 90")]
    for t in KICKS:
        ls += [(t, "midi 0x91 36 127"), (t + 150, "midi 0x81 36 0")]
    ls += extra + [(11000, "end")]
    return [f"{t} {x}" for t, x in sorted(ls, key=lambda q: q[0])]


def to_sidechain(source, duck):
    return [(3200 + 100 * i, f"btn {HOME}") for i in range(9)] + [(4200 + 50 * i, "enc 2 1") for i in range(source)] + \
           [(4400, f"enc 3 {duck}"), (4500, "shot")]


MUTE_B = [(4600, f"btndown {GLO}"), (4700, "keys 0x200"), (4760, "keys 0"), (4850, f"btnup {GLO}")]
KEY_B = [(8300, f"btndown {GLO}"), (8340, "keys 0x8"), (8380, "keys 0"), (8450, f"btnup {GLO}")]


def pad_db(ra, t):
    """the pad's level (its partials over 400 Hz: the kick is below) 40 ms around t ms"""
    r, a = ra
    x = a[int((t - 20) * r / 1000):int((t + 20) * r / 1000), 0] * np.hanning(int((t + 20) * r / 1000) - int((t - 20) * r / 1000))
    s, f = np.abs(np.fft.rfft(x)), np.fft.rfftfreq(len(x), 1 / r)
    return 20 * np.log10(np.sqrt((s[f > 400] ** 2).sum()) + 1e-9)


jobs = {"off": base(to_sidechain(0, 1) + MUTE_B), "ghost": base(to_sidechain(2, 1) + MUTE_B),
        "loud": base(to_sidechain(2, 1)), "fly": base(to_sidechain(0, 1) + MUTE_B + KEY_B)}
with ThreadPoolExecutor(4) as ex:
    R = dict(zip(jobs, ex.map(lambda n: run(n, jobs[n]), jobs)))

bad = 0
def check(what, ok, val):
    global bad
    bad += not ok
    print(f"  {'ok  ' if ok else 'FAIL'} {what}: {val}")

ref = pad_db(R["off"], 5800)
dips = lambda n, dt, ks=KICKS[1:]: [pad_db(R[n], k + dt) - ref for k in ks]
f = lambda v: " ".join(f"{x:.1f}" for x in v)
check("no key: the pad stays level", max(map(abs, dips("off", 60))) < 1.5, f(dips("off", 60)))
check("a muted kick still ducks the pad", max(dips("ghost", 60)) < -12, f(dips("ghost", 60)))
check("... and it is back before the next one", min(dips("ghost", 570)) > -9, f(dips("ghost", 570)))
check("black key 2 under GLO while playing: from there on", max(map(abs, dips("fly", 60, KICKS[1:3]))) < 1.5 and max(dips("fly", 60, KICKS[5:])) < -12,
      f(dips("fly", 60)))
def low(n, k):
    r, a = R[n]
    return np.abs(a[int(k * r / 1000):int((k + 120) * r / 1000), 0]).max()
r, a = R["ghost"]
j = np.abs(np.diff(R["ghost"][1][int(5.5 * r):, 0])).max() / np.abs(np.diff(R["off"][1][int(5.5 * r):, 0])).max()
check("the duck adds no step (the largest jump between two samples, against off)", j < 1.1, f"{j:.2f}")
check("the kick itself is not ducked", low("loud", KICKS[3]) > 1.5 * low("ghost", KICKS[3]), f'{low("loud", KICKS[3]):.0f} / {low("ghost", KICKS[3]):.0f}')
print("sidechain:", "FAILED" if bad else "ok", TMP if "-k" in sys.argv else "")
if "-k" not in sys.argv: shutil.rmtree(TMP)   # (-k: keep the sounds and screens)
sys.exit(bad != 0)
