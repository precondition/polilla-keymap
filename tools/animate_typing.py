#!/usr/bin/env python3
# Copyright 2026 precondition
# SPDX-License-Identifier: GPL-2.0-or-later
"""Makes an animation of my Polilla typing something, in visualization/typing_Polilla_keyboard.webp.

Usage:   tools/animate_typing.py [-o FILE.webp] [KEY…]
Example: tools/animate_typing.py -o /tmp/between.webp b e MAGIC_L

The keys are those of type.sh, which tells what each of them types, so the animation
shows what the firmware really does. Without any, it is the animation of the README.
What the magic and repeat keys type is in orange. At the end, Ctrl+U deletes the text.
Needs Pillow, rsvg-convert, the DejaVu Sans fonts and what type.sh needs.
"""

import argparse
import io
import re
import subprocess
from concurrent.futures import ThreadPoolExecutor
from html import escape
from pathlib import Path

from PIL import Image

from draw_keymap import CENTER_X, GRAY, ORANGE, REPO, UNIT, WHITE, draw_keyboard, key_positions, read_layers

README_KEYS = "SHIFT p o l i l REP a SPACE k e y b o MAGIC_L r d".split()

# The names of type.sh that differ from the keycodes
KEYCODES = {
    "REP": "QK_REP", "SHIFT": "OS_RSFT", "SPACE": "KC_SPC", "ENTER": "HOMERET", "TAB": "RALT_T(KC_TAB)",
    "é": "E_ACUTE", "è": "E_GRAVE", "ç": "C_CDILA", "'": "KC_QUOT", ".": "KC_DOT", "-": "KC_MINS",
    "/": "KC_SLSH", ":": "KC_COLN",
}
SPECIAL_KEYS = ("REP", "MAGIC_L", "MAGIC_R")
# Deletes the text: T is the left Ctrl when held.
CLEARING_KEYS = ("t", "u")

# In milliseconds
FRAME = 40
IDLE_BEFORE, IDLE_AFTER = 1200, 3200
HOLD = 400  # how long Ctrl is held before U
KEY_INTERVALS = [200, 170, 220, 180, 210]  # not too regular, to look human
SPECIAL_KEY_DELAY = 130  # more time to notice them
PRESS, FADE = 120, 160
SHIFT_DELAY = 100  # to see that the one-shot Shift is released before the next key
CURSOR_BLINK = 520
FACE_BLINK = 160

ZOOM = 0.75
SCREEN_Y = 0.7 * UNIT


def find_key(name, base_layer):
    """Returns the index of a key in LAYOUT()."""
    for keycode in (KEYCODES.get(name), name, f"KC_{name.upper()}", f"HOME_{name.upper()}"):
        if keycode in base_layer:
            return base_layer.index(keycode)
    raise SystemExit(f"« {name} » is not a key of the base layer that this script knows")


def simulate(names):
    """Returns the text that each key types, according to type.sh."""
    command = [REPO / "tools/type.sh", *names, "+".join(CLEARING_KEYS)]
    *lines, last_line = subprocess.run(command, stdout=subprocess.PIPE, check=True).stdout.decode().splitlines()
    if not last_line.endswith(" <mods 01>u"):
        raise SystemExit(f"« {last_line} » is not Ctrl+U")
    texts = []
    for name, line in zip(names, lines, strict=True):
        # The names are padded to 10 bytes and followed by a space.
        text = line.encode()[max(10, len(name.encode())) + 1:].decode()
        if re.search(r"<(mods |media |paste|⇧|KC_)[^>]*>|[⏎⎋⇧]", text):
            raise SystemExit(f"« {name} » types « {text} », which this script cannot show")
        # On Windows, a space after a dead key gives the character alone.
        texts.append(re.sub(r"([`~^\"'])␣", r"\1", text).replace("␣", " "))
    return texts


def draw_screen(characters, length, has_cursor):
    """Draws the typed text above the keyboard. characters: [(character, color)]"""
    size = min(40, 7.4 * UNIT / (0.602 * (length + 1)))
    advance = 0.602 * size  # of DejaVu Sans Mono
    width = max(length + 1, 8) * advance + 48
    left = CENTER_X - length * advance / 2
    svg = [f'<rect x="{CENTER_X - width / 2:.1f}" y="{SCREEN_Y - 36}" width="{width:.1f}" height="72" rx="16" '
           'fill="#1b1e22" stroke="#4d463c" stroke-width="2.5"/>',
           f'<g font-family="DejaVu Sans Mono" font-size="{size:.1f}">']
    for i, (character, color) in enumerate(characters):
        if character != " ":
            svg.append(f'<text x="{left + i * advance:.1f}" y="{SCREEN_Y + 0.35 * size:.1f}" fill="{color}">{escape(character)}</text>')
    svg.append("</g>")
    if has_cursor:
        x = left + len(characters) * advance
        svg.append(f'<rect x="{x + 1:.1f}" y="{SCREEN_Y - 0.5 * size:.1f}" width="3.5" height="{size:.1f}" fill="{WHITE}"/>')
    return svg


def draw_bubble(position, text, opacity, color=ORANGE):
    """Draws above a key what it types or does."""
    x, y, _, _ = position
    text = text.replace(" ", "␣")
    width = max(52, 0.602 * 32 * len(text) + 30)
    return [f'<g opacity="{opacity:.2f}" transform="translate({x:.1f} {y - 1.02 * UNIT:.1f})">'
            f'<path d="M-10 24 L0 38 L10 24 Z" fill="{color}"/>'
            f'<rect x="{-width / 2:.1f}" y="-27" width="{width:.1f}" height="54" rx="13" fill="{color}"/>'
            f'<text y="11" font-family="DejaVu Sans Mono" font-size="32" font-weight="bold" text-anchor="middle" '
            f'fill="#1b1e22">{escape(text)}</text></g>']


def draw_frames(names):
    """Yields the SVG image of each frame."""
    base_layer = read_layers()[0]
    positions = list(key_positions())
    indices = [find_key(name, base_layer) for name in names]
    texts = simulate(names)

    starts, time = [], IDLE_BEFORE
    for i, name in enumerate(names):
        time += SPECIAL_KEY_DELAY if name in SPECIAL_KEYS else 0
        starts.append(time)
        time += KEY_INTERVALS[i % len(KEY_INTERVALS)] + (SPECIAL_KEY_DELAY if name in SPECIAL_KEYS else 0)
        time += SHIFT_DELAY if name == "SHIFT" else 0
    typed = time
    length = len("".join(texts))
    hold_index, tap_index = (find_key(name, base_layer) for name in CLEARING_KEYS)
    hold_start = typed + IDLE_AFTER
    tap_start = hold_start + HOLD
    hold_end = tap_start + PRESS + 80

    def press_state(now, start, release, glow_end):
        """Returns how much a key is pushed and glows."""
        if now < start:
            return 0, 0
        return (1 if now < release else max(0, 1 - (now - release) / 80),
                1 if now < glow_end else max(0, 1 - (now - glow_end) / FADE))

    for now in range(0, hold_end + FADE, FRAME):
        keys, characters, bubbles = {}, [], []
        for i, (name, index, text, start) in enumerate(zip(names, indices, texts, starts)):
            if now < start:
                break
            color = ORANGE if name in SPECIAL_KEYS else WHITE
            characters += [(character, color) for character in text]
            release = start + PRESS
            glow_end = release + (200 if name in SPECIAL_KEYS else 0)
            push, glow = press_state(now, start, release, glow_end)
            if glow:
                keys[index] = (push, glow, color)
                if name in SPECIAL_KEYS:
                    bubbles += draw_bubble(positions[index], text, glow)
        push, glow = press_state(now, hold_start, hold_end, hold_end)
        if glow:
            keys[hold_index] = (push, glow, WHITE)
            bubbles += draw_bubble(positions[hold_index], "Ctrl", glow, GRAY)
        push, glow = press_state(now, tap_start, tap_start + PRESS, tap_start + PRESS)
        if glow:
            keys[tap_index] = (push, glow, WHITE)
        if now >= tap_start:
            characters = []
        # The cursor does not blink while typing.
        idle_time = now if now < IDLE_BEFORE else max(0, now - typed)
        has_cursor = now >= hold_start or idle_time // CURSOR_BLINK % 2 == 0
        blinks = (typed + 1000, typed + 1000 + 2 * FACE_BLINK, 500)
        is_blinking = any(blink <= now < blink + FACE_BLINK for blink in blinks)
        yield draw_keyboard(keys, is_blinking, [*draw_screen(characters, length, has_cursor), *bubbles])


def render(svg, zoom):
    """Returns the PNG file of an SVG image."""
    return subprocess.run(["rsvg-convert", "--zoom", str(zoom)], input=svg.encode(), stdout=subprocess.PIPE, check=True).stdout


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("-o", "--output", type=Path, default=REPO / "visualization/typing_Polilla_keyboard.webp")
    parser.add_argument("keys", nargs="*", metavar="KEY", default=README_KEYS)
    arguments = parser.parse_args()

    # Identical frames in a row become a single longer one.
    frames, durations = [], []
    for svg in draw_frames(arguments.keys):
        if frames and frames[-1] == svg:
            durations[-1] += FRAME
        else:
            frames.append(svg)
            durations.append(FRAME)

    # rsvg-convert runs in other processes, so threads are enough.
    with ThreadPoolExecutor(8) as pool:
        unique = dict.fromkeys(frames)
        pictures = dict(zip(unique, pool.map(lambda svg: Image.open(io.BytesIO(render(svg, ZOOM))).convert("RGBA"), unique)))
    first, *others = (pictures[svg] for svg in frames)
    first.save(arguments.output, save_all=True, append_images=others, duration=durations, loop=0, quality=82, method=4)
    print(f"{arguments.output}: {len(frames)} frames, {sum(durations) / 1000:.1f} s, {arguments.output.stat().st_size / 1e6:.1f} MB")


if __name__ == "__main__":
    main()
