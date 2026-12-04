#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""(3.7) MIDI clock out (tests/setup_page.txt): CLOCK OUT on the SETUP page, PLAY for 2 s at 120 BPM.
START comes with the first clock, 24 clocks a quarter while it plays, STOP at the stop, and the clock runs on
stopped. Off (the default script) nothing goes out."""
import re, subprocess, sys
from pathlib import Path
ROOT = Path(__file__).resolve().parent.parent

def out(script):
    r = subprocess.run(["sh", "tests/run_host.sh", *script], cwd=ROOT, capture_output=True, text=True, check=True)
    return [(int(m[1]), m[2]) for m in re.finditer(r"^\s*(\d+) ms  MIDI out (F8|FA|FC) ", r.stdout, re.M)]

bad = 0
def check(name, ok, got=""):
    global bad
    print(f"clock out: {name:60s} {'ok' if ok else 'FAIL ' + str(got)}")
    bad += not ok

ev = out(["tests/setup_page.txt"])
fa = [t for t, s in ev if s == "FA"]; fc = [t for t, s in ev if s == "FC"]
check("one START, one STOP", len(fa) == 1 and len(fc) == 1, (fa, fc))
if fa and fc:
    n = sum(1 for t, s in ev if s == "F8" and fa[0] <= t <= fc[0])
    check("24 clocks a quarter while it plays (2 s at 120: 96)", 95 <= n <= 97, n)
    first = min(t for t, s in ev if s == "F8" and t >= fa[0])
    check("the first clock with the START", first - fa[0] <= 6, first - fa[0])
    check("the clock runs on after the STOP", any(s == "F8" and t > fc[0] + 100 for t, s in ev))
check("off (the default script): nothing goes out", not out([]))
sys.exit(1 if bad else 0)
