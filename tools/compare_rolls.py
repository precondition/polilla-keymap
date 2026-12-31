#!/usr/bin/env python3
# Copyright 2026 precondition
# SPDX-License-Identifier: GPL-2.0-or-later
"""Compares what rolled keys type with two versions of QMK.

Usage:   tools/compare_rolls.py OLD_QMK NEW_QMK
Example: tools/compare_rolls.py ~/qmk_develop ~/qmk_firmware

Made for https://github.com/qmk/qmk_firmware/pull/26625: rolling from KC_EXLM to
KC_EQL within the tapping term of OSL(_SYM) typed « !+ » instead of « != ».
The arguments are folders of qmk_firmware. It runs the real code of QMK on the
computer with simulated key presses, see simulator.c.
"""

import collections
import concurrent.futures
import difflib
import itertools
import os
import pathlib
import random
import subprocess
import sys
import tempfile

TOOLS = pathlib.Path(__file__).resolve().parent
SHIFT = 0x22
EXCLAMATION_MARK, EQUAL, REPEAT = "+:", "+/", "+REP"  # Keys of the base layer at the same place

# A lot of layer, Shift, repeat and magic keys, on purpose
KEYS = ["SYM"] * 6 + ["SHIFT"] * 2 + ["REP"] * 2 + ["MAGIC_L", "MAGIC_R", "SPACE"]
KEYS += list("aeistnrcpluo:/-.'dgwh")


def build(qmk, program):
    script = 'source "$1/common.sh"; source "$1/build_simulator.sh"; build_simulator . "$OUT/simulator"; cp "$OUT/simulator" "$2"'
    environment = {**os.environ, "QMK_HOME": str(pathlib.Path(qmk).expanduser().resolve())}
    subprocess.run(["bash", "-c", script, "bash", TOOLS, program], env=environment, check=True)


def typed(program, steps):
    """Returns the (key, mods) of each key press that the computer receives."""
    output = subprocess.run([program, "seq", *map(str, steps)], capture_output=True, check=True).stdout
    previous, presses = set(), []
    for line in output.decode("utf8", "replace").splitlines():
        fields = line.split()
        if len(fields) >= 3 and fields[1] == "K":
            keys = set(fields[3:])
            presses += [(key, int(fields[2], 16)) for key in sorted(keys - previous)]
            previous = keys
    return presses


def as_text(presses):
    symbols = {"1E": "1!", "2E": "=+"}
    return "".join(symbols.get(key, "??")[bool(mods & SHIFT)] for key, mods in presses)


def roll(before, gap, overlap):
    """Holds SYM, then presses « = » before releasing « ! »."""
    return ["+SYM", before, EXCLAMATION_MARK, gap, EQUAL, overlap, "_:", 30, "_/", 40, "_SYM"]


def random_steps(seed):
    """60 random keys that overlap a lot."""
    rng = random.Random(seed)
    now, events, busy = 0, [], {}
    for _ in range(60):
        now += rng.randint(15, 130)
        key = rng.choice(KEYS)
        if busy.get(key, 0) >= now:
            continue
        end = now + rng.choice([rng.randint(40, 130), rng.randint(40, 130), rng.randint(150, 400)])
        busy[key] = end + 5
        events += [(now, "+" + key), (end, "_" + key)]
    steps, now = [], 0
    for time, step in sorted(events):
        if time > now:
            steps.append(time - now)
            now = time
        steps.append(step)
    return steps


def compare_rolls(pool, programs):
    timings = list(itertools.product(range(10, 260, 20), range(10, 130, 15), range(5, 80, 15)))
    for name, program in programs.items():
        texts = pool.map(lambda timing: as_text(typed(program, roll(*timing))), timings)
        repeated = as_text(typed(program, roll(60, 50, 30) + [60, REPEAT, 40, "_REP"]))
        print(f"{name}: {dict(collections.Counter(texts))}, then QK_REP: {repeated}")


def compare_random_keys(pool, programs, count=3000):
    old, new = (
        list(pool.map(lambda seed: typed(program, random_steps(seed)), range(count)))
        for program in programs.values()
    )
    changed = only_lost_mods = 0
    others = []
    for seed, (a, b) in enumerate(zip(old, new)):
        changed += a != b
        for tag, i, j, k, l in difflib.SequenceMatcher(None, a, b, autojunk=False).get_opcodes():
            if tag == "equal":
                continue
            pairs = list(zip(a[i:j], b[k:l]))
            if j - i == l - k and all(x[0] == y[0] and not y[1] & ~x[1] for x, y in pairs):
                only_lost_mods += j - i
            else:
                others.append((seed, a[max(0, i - 1):j], b[max(0, k - 1):l]))
    print(f"\n{sum(map(len, new))} random keys, {changed} of {count} sequences changed:")
    print(f"- {only_lost_mods} keys only lost mods")
    print(f"- {len(others)} other changes, as (key, mods) in hexadecimal, old → new:")
    for seed, a, b in others:
        print(f"  {seed}: " + " → ".join(" ".join(f"({key},{mods:02X})" for key, mods in x) for x in (a, b)))


def main():
    if len(sys.argv) != 3:
        sys.exit(__doc__)
    folder = tempfile.mkdtemp(prefix="compare-rolls.")
    programs = {name: f"{folder}/{name}" for name in ("old", "new")}
    for qmk, program in zip(sys.argv[1:], programs.values()):
        build(qmk, program)
    with concurrent.futures.ThreadPoolExecutor(min(8, os.cpu_count() or 1)) as pool:
        compare_rolls(pool, programs)
        compare_random_keys(pool, programs)


if __name__ == "__main__":
    main()
