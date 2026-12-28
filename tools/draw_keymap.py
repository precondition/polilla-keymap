#!/usr/bin/env python3
# Copyright 2026 precondition
# SPDX-License-Identifier: GPL-2.0-or-later
"""Draws the base, SYM and NAV layers of keymap.c on my Polilla, in
visualization/base_SYM_NAV_layers.svg.

Usage: tools/draw_keymap.py

rules.mk runs it when compiling.

The legends come from keymapviz.ini, except for those of LEGENDS below.
It is made for the DejaVu Sans font. Verdana has similar proportions.
"""

import re
from html import escape
from math import cos, radians, sin
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
OUTPUT = REPO / "visualization/base_SYM_NAV_layers.svg"

WHITE, ORANGE, BLUE, GRAY = "#f4f2ec", "#ff8a4f", "#7cc4ff", "#a3a8ae"
UNIT = 96  # pixels per key
WIDTH, HEIGHT = 16 * UNIT, 8.3 * UNIT
CENTER_X, TOP = 8 * UNIT, 2.6 * UNIT  # where the halves meet

# Shorter or clearer than in keymapviz.ini, where the legends must fit in 7 characters
LEGENDS = {
    "UNDO": "Undo", "REDO": "Redo", "QK_REP": "Repeat", "REP2": "Rep 2",
    "MAGIC_L": "Magic L", "MAGIC_R": "Magic R", "LAEDER": "Laeder",
    "WIN_TOG": "Win/Linux", "XYLOCUP": "Xylocup", "GAMING": "Gaming", "QK_LOCK": "Lock",
    "DED_CIR": "◌̂", "DED_UML": "◌̈",
    "KC_SPC": "Space", "KC_ESC": "Esc", "KC_BSPC": "⌫", "KC_TAB": "⇥", "KC_INS": "Ins",
    "KC_UP": "↑", "KC_DOWN": "↓", "KC_LEFT": "←", "KC_RGHT": "→",
    "KC_HOME": "Home", "KC_END": "End", "KC_PGUP": "PgUp", "KC_PGDN": "PgDn",
    "KC_MUTE": "Mute", "KC_VOLU": "Vol+", "KC_VOLD": "Vol−", "KC_BRIU": "Bri+", "KC_BRID": "Bri−",
    "KC_PSCR": "PrtSc", "KC_BSLS": "\\", "KC_COMM": ",", "KC_DOT": ".", "KC_MINS": "-",
    "OS_RSFT": "⇧", "OS_LSFT": "⇧", "OS_LCTL": "⎈", "OS_LALT": "⎇", "OS_LGUI": "◆",
}
# The base layer also shows what the keys type with Shift.
BASE_LEGENDS = {
    "KC_MINS": "- =", "KC_DOT": ". ,", "KC_SLSH": "/ ?", "KC_COLN": ": ;", "KC_QUOT": "' \"",
    "HOME_E": "E/NAV3", "MAGIC_L": "Magic L/MOUSE",
}
# The keys that open a layer have its color.
LAYER_KEYS = {"OSL(_SYM)": ("SYM", ORANGE), "OSL(_NAV)": ("NAV", BLUE)}

# The geometry, in key units. Measured on the photo of the PCB of
# https://github.com/elagil/polilla and on a video of my keyboard. The positions
# are those of the centers of the keys of a half: x goes outward from its inner
# edge and y goes down. The other half is its mirror image.
HALF_ANGLE = 22.5
HALF_OFFSET = 0.24
STAGGER = [0, 0, 0, 0.125, 0.25, 0.25]  # from the inner column
BOTTOM_KEYS = [  # x, y, angle, height, from the inner key
    (-0.625, 4.455, -7.5, 1.25), (0.45, 4.615, -3.75, 1), (1.5, 4.6, 0, 1), (2.555, 4.615, 3.75, 1), (3.605, 4.73, 7.5, 1),
]
# The reddish caps of the home position of the index fingers, as indices in LAYOUT()
WARM_CAPS = {28, 31}
UPPER_THUMB_KEY = (-0.76, 3.16, -3.75, 1.25)
SCREWS = [(-0.19, 3.95), (3.075, 4.735)]
# Right half of the outline of the board, from the USB port to the arch. The points
# of a list are on a curve and the lists are joined by straight lines.
OUTLINE = [
    [(0.32, 0), (1.7, -0.56), (3.7, -1.3), (5.87, -2.04)], [(7.42, 1.57)], [(5.74, 2.37)],
    [(5.93, 3.3), (4.67, 3.73), (3.23, 4.3), (1.3, 5.22)], [(0.6, 4.02), (0.36, 3.78), (0, 3.71)],
]


def place(side, x, y, angle=0):
    """Converts a position on a half (side: -1 or 1) to pixels and degrees."""
    c, s = cos(radians(HALF_ANGLE)), sin(radians(HALF_ANGLE))
    return (CENTER_X + side * (HALF_OFFSET + x * c + y * s) * UNIT, TOP + (y * c - x * s) * UNIT,
            side * (angle - HALF_ANGLE))


def key_positions():
    """Yields (x, y, angle, height) in the order of LAYOUT()."""
    def half_row(side, keys):  # from the inner key
        placed = [(*place(side, x, y, angle), height) for x, y, angle, height in keys]
        return placed[::-1] if side < 0 else placed

    for row in range(4):
        keys = [(col + 0.5, row + 0.5 + STAGGER[col], 0, 1) for col in range(6)]
        yield from half_row(-1, keys)
        if row == 3:
            yield from half_row(-1, [UPPER_THUMB_KEY]) + half_row(1, [UPPER_THUMB_KEY])
        yield from half_row(1, keys)
    yield from half_row(-1, BOTTOM_KEYS) + half_row(1, BOTTOM_KEYS)


def read_layer(source, name):
    """Returns the keycodes of a layer of keymap.c."""
    text = source[re.search(rf"\[{name}\]\s*=\s*LAYOUT\(", source).end():]
    keycodes, depth = [""], 0
    for character in text:
        if character == ")" and depth == 0:
            break
        depth += {"(": 1, ")": -1}.get(character, 0)
        if character == "," and depth == 0:
            keycodes.append("")
        elif not character.isspace():
            keycodes[-1] += character
    return keycodes


def read_ini_legends():
    lines = (REPO / "visualization/keymapviz/keymapviz.ini").read_text(encoding="utf-8").splitlines()
    pairs = (line.split(" = ", 1) for line in lines if " = " in line and not line.startswith("#"))
    return {keycode: legend.strip() for keycode, legend in pairs}


def draw_text(x, y, text, color, size, anchor, max_width):
    # DejaVu Sans is about 0.62 em wide.
    size = min(size, max_width / (0.62 * len(text)))
    return (f'<text x="{x:.1f}" y="{y:.1f}" fill="{color}" font-size="{size:.1f}" '
            f'text-anchor="{anchor}">{escape(text)}</text>')


def board_path():
    """Returns the outline of the board, with Catmull-Rom curves."""
    mirrored = [[(-x, y) for x, y in reversed(curve)] for curve in reversed(OUTLINE)]
    path = []
    for curve in OUTLINE + mirrored:
        points = [(CENTER_X + x * UNIT, TOP + y * UNIT) for x, y in curve]
        path.append(f"{'L' if path else 'M'}{points[0][0]:.1f} {points[0][1]:.1f}")
        ends = [points[0], *points, points[-1]]
        for p0, p1, p2, p3 in zip(ends, ends[1:], ends[2:], ends[3:]):
            controls = [(p1[i] + (p2[i] - p0[i]) / 6, p2[i] - (p3[i] - p1[i]) / 6) for i in (0, 1)]
            path.append("C" + " ".join(f"{controls[0][k]:.1f} {controls[1][k]:.1f}" for k in (0, 1))
                        + f" {p2[0]:.1f} {p2[1]:.1f}")
    return "".join(path) + "Z"


def draw_board():
    path = board_path()
    layers = [  # the plates under the top one stick out at the bottom: (offset, color)
        (13, "#15171a"), (10, "#4d463c"), (8, "#15171a"), (5, "#4d463c"), (3, "#15171a"),
    ]
    svg = [f'<g filter="url(#shadow)"><path d="{path}" transform="translate(0 13)" fill="#15171a" '
           'stroke="#15171a" stroke-width="14" stroke-linejoin="round"/></g>']
    for offset, color in layers:
        svg.append(f'<path d="{path}" transform="translate(0 {offset})" fill="{color}" stroke="{color}" '
                   'stroke-width="14" stroke-linejoin="round"/>')
    svg.append(f'<rect x="{CENTER_X - 19}" y="{TOP - 13}" width="38" height="20" rx="5" fill="url(#metal)"/>')
    svg.append(f'<path d="{path}" fill="url(#plate)" stroke="url(#plate)" stroke-width="14" stroke-linejoin="round"/>')
    for side in (-1, 1):
        for x, y, _ in (place(side, *screw) for screw in SCREWS):
            svg.append(f'<circle cx="{x:.1f}" cy="{y:.1f}" r="8" fill="url(#metal)"/>'
                       f'<circle cx="{x:.1f}" cy="{y:.1f}" r="3.5" fill="#1b1d20"/>')
    # What the colors mean
    y = TOP + 1.02 * UNIT
    for text, color in [("base", WHITE), ("SYM", ORANGE), ("NAV", BLUE), ("hold", GRAY)]:
        svg.append(draw_text(CENTER_X, y, text, color, 21, "middle", UNIT))
        y += 28
    return svg


def draw_cap(height, is_warm, glow=0, glow_color=WHITE):
    """Draws a black keycap around the origin: four sloped sides and the top."""
    w, h = 0.475 * UNIT, (height / 2 - 0.025) * UNIT  # half sizes of the base
    tw, th = w - 9, h - 9  # and of the top
    ty = -2  # the front side is longer
    base = [(-w, -h), (w, -h), (w, h), (-w, h)]
    top = [(-tw, -th + ty), (tw, -th + ty), (tw, th + ty), (-tw, th + ty)]
    colors = ["#2f3338", "#1d2024", "#0c0d0f", "#24272b"]  # back, right, front, left
    svg = [f'<rect x="{-w}" y="{-h + 5}" width="{2 * w}" height="{2 * h}" rx="6" fill="#000000" opacity="0.45"/>',
           f'<rect x="{-w}" y="{-h}" width="{2 * w}" height="{2 * h}" rx="6" fill="#101214"/>',
           f'<g clip-path="url(#cap{height})">']
    for i, color in enumerate(colors):
        corners = [base[i], base[(i + 1) % 4], top[(i + 1) % 4], top[i]]
        svg.append(f'<polygon points="{" ".join(f"{x:.1f},{y:.1f}" for x, y in corners)}" fill="{color}"/>')
    svg.append("</g>")
    svg.append(f'<rect x="{-tw}" y="{-th + ty}" width="{2 * tw}" height="{2 * th}" rx="9" '
               f'fill="url(#{"warm" if is_warm else "top"})" stroke="{"#c98a72" if is_warm else "#7b8188"}" '
               'stroke-opacity="0.75" stroke-width="1.3"/>')
    if glow:
        svg.insert(0, f'<rect x="{-w}" y="{-h}" width="{2 * w}" height="{2 * h}" rx="10" fill="{glow_color}" '
                      f'opacity="{0.8 * glow:.2f}" filter="url(#glow)"/>')
        svg.append(f'<rect x="{-tw}" y="{-th + ty}" width="{2 * tw}" height="{2 * th}" rx="9" fill="{glow_color}" '
                   f'fill-opacity="{0.3 * glow:.2f}" stroke="{glow_color}" stroke-opacity="{glow:.2f}" stroke-width="2.5"/>')
    return svg


def draw_hexagon(y, color):
    """Draws the symbol of the caps of the thumb keys."""
    points = [(13.5 * cos(radians(a)), y + 13.5 * sin(radians(a))) for a in range(0, 360, 60)]
    return [f'<g fill="none" stroke="{color}" stroke-width="2.8" stroke-linejoin="round" opacity="0.9">'
            f'<polygon points="{" ".join(f"{px:.1f},{py:.1f}" for px, py in points)}"/>'
            f'<path d="M-5.5 {y + 2} l2.5 4.5 M5.5 {y + 2} l-2.5 4.5"/></g>']


def draw_thinking_face(is_blinking=False):
    """Draws the cap of the XYLOCUP key, which is a 🤔."""
    if is_blinking:
        eyes = ['<path d="M-20 -12 h10 M13 -10 h10" stroke="#4a2505" stroke-width="3.5" stroke-linecap="round"/>']
    else:
        eyes = ['<ellipse cx="-15" cy="-13" rx="4.6" ry="6" fill="#4a2505"/>',
                '<ellipse cx="18" cy="-11" rx="4.6" ry="6" fill="#4a2505"/>']
    return ['<rect x="-46" y="-40" width="92" height="92" rx="25" fill="#000000" opacity="0.45"/>',
            '<rect x="-46" y="-47" width="92" height="92" rx="25" fill="url(#face)"/>',
            '<rect x="-36" y="-43" width="72" height="30" rx="15" fill="#ffffff" opacity="0.16"/>',
            '<g fill="none" stroke="#4a2505" stroke-width="4" stroke-linecap="round">'
            '<path d="M-27 -27 q9 -9 20 -4"/><path d="M9 -22 q10 -5 19 2"/>'
            '<path d="M-9 14 q11 -9 25 -3"/></g>',
            *eyes,
            # The hand: the index finger along the chin, the fist and the thumb
            '<g fill="#ffb52e" stroke="#b86a08" stroke-width="2.2" stroke-linejoin="round">'
            '<path d="M-42 13 q1 -8 8 -7 q6 1 6 9 l1 8 l28 -4 q7 0 7 6 q0 5 -6 6 l-14 3 q3 12 -9 15 l-10 0 '
            'q-12 -3 -12 -18 z"/><path d="M-13 34 l-9 1" fill="none"/></g>',
            ]


def definitions():
    clips = "".join(f'<clipPath id="cap{height}"><rect x="{-0.475 * UNIT}" y="{-(height / 2 - 0.025) * UNIT}" '
                    f'width="{0.95 * UNIT}" height="{(height - 0.05) * UNIT}" rx="6"/></clipPath>' for height in (1, 1.25))

    def gradient(name, start, end, attributes='x1="0" y1="0" x2="0.6" y2="1"'):
        return (f'<linearGradient id="{name}" {attributes}><stop offset="0" stop-color="{start}"/>'
                f'<stop offset="1" stop-color="{end}"/></linearGradient>')

    return ("<defs>" + clips + gradient("top", "#40454c", "#2a2d32") + gradient("warm", "#54403c", "#33272a")
            + gradient("metal", "#e8eaec", "#878c92") + gradient("face", "#ffbd3a", "#ee8e0c")
            + f'<linearGradient id="plate" gradientUnits="userSpaceOnUse" x1="0" y1="{TOP}" x2="0" y2="{TOP + 5 * UNIT}">'
              '<stop offset="0" stop-color="#23272c"/><stop offset="1" stop-color="#343a41"/></linearGradient>'
            + gradient("desk", "#d9bf9d", "#c3a37d", 'x1="0" y1="0" x2="1" y2="1"')
            + '<filter id="shadow" x="-10%" y="-10%" width="120%" height="130%"><feGaussianBlur stdDeviation="12"/></filter>'
              '<filter id="glow" x="-50%" y="-50%" width="200%" height="200%"><feGaussianBlur stdDeviation="9"/></filter>'
            # The grain of the wood is stretched noise.
            + '<filter id="wood" x="0" y="0" width="100%" height="100%">'
              '<feTurbulence type="fractalNoise" baseFrequency="0.0022 0.085" numOctaves="4" seed="7"/>'
              '<feColorMatrix values="0 0 0 0 0.42  0 0 0 0 0.27  0 0 0 0 0.14  1.9 0 0 0 -0.72"/></filter></defs>')


def draw_legends(base, sym, nav, height):
    """Draws the legends of a key: each argument is (text, color)."""
    (text, color, hold), left, right = base, -0.355 * UNIT, 0.355 * UNIT
    top, bottom = -height * UNIT / 2, height * UNIT / 2
    width = right - left
    svg = [draw_text(left, top + 32, text, color, 23, "start", width)]
    if hold:
        svg.append(draw_text(left, bottom - 19, hold, GRAY, 17, "start", width * 0.66))
    if sym:
        svg.append(draw_text(right, bottom - 19, sym, ORANGE, 20, "end", width / 2 + 4))
    if nav:
        # On the right of the base legend if there is room, else below
        has_room = len(text) == 1 or (len(text) <= 3 and len(nav) == 1)
        svg.append(draw_text(right, top + (28 if has_room else 54), nav, BLUE, 17, "end", width * 0.66))
    return svg


def read_layers():
    """Returns the keycodes of the base, SYM and NAV layers, in the order of LAYOUT()."""
    source = (REPO / "keymap.c").read_text(encoding="utf-8")
    return [read_layer(source, name) for name in ("_XYLOCUP", "_SYM", "_NAV")]


def draw_keyboard(keys={}, is_blinking=False, overlay=()):
    """Returns the SVG image.

    keys: how to draw the keys being used, {index in LAYOUT(): (push, glow, color of the
    glow)}, where push and glow go from 0 to 1.
    """
    ini_legends = read_ini_legends()

    def legend(keycode, overrides={}):
        if keycode in ("_______", "KC_TRNS", "KC_NO", "XXXXXXX"):
            return ""
        for legends in (overrides, LEGENDS, ini_legends):
            if keycode in legends:
                return legends[keycode]
        return keycode.removeprefix("KC_")

    positions = list(key_positions())
    layers = read_layers()
    for layer in layers:
        assert len(layer) == len(positions), f"{len(layer)} keys instead of {len(positions)}"

    svg = [f'<svg xmlns="http://www.w3.org/2000/svg" width="{WIDTH}" height="{HEIGHT}" '
           f'viewBox="0 0 {WIDTH} {HEIGHT}" font-family="DejaVu Sans, Verdana, sans-serif">',
           definitions(),
           f'<clipPath id="page"><rect width="{WIDTH}" height="{HEIGHT}" rx="22"/></clipPath><g clip-path="url(#page)">',
           f'<rect width="{WIDTH}" height="{HEIGHT}" fill="url(#desk)"/>',
           f'<rect width="{WIDTH}" height="{HEIGHT}" filter="url(#wood)"/>', *draw_board()]
    # The glowing keys last, so that they light up their neighbors
    for i, ((x, y, angle, height), base, sym, nav) in sorted(enumerate(zip(positions, *layers)), key=lambda key: key[0] in keys):
        push, glow, glow_color = keys.get(i, (0, 0, WHITE))
        scale = f" translate(0 {3 * push:.1f}) scale({1 - 0.07 * push:.3f})" if push else ""
        svg.append(f'<g transform="translate({x:.1f} {y:.1f}) rotate({angle}){scale}">')
        sym_text, nav_text = legend(sym), legend(nav)
        if base in LAYER_KEYS:
            base_legend = (*LAYER_KEYS[base], "")
        else:
            text, hold = legend(base, BASE_LEGENDS), ""
            # « T/⎈ » is T when tapped and Ctrl when held.
            if re.fullmatch(r"[^/ ].*/[^/ ]+", text) and base != "WIN_TOG":
                text, hold = text.split("/", 1)
            base_legend = (text, WHITE, hold)
        if i == len(positions) - 1:
            svg += draw_thinking_face(is_blinking)
            # Its legends are on a tag beside it.
            svg.append(f'<g transform="translate({1.08 * UNIT} 8)">'
                       '<rect x="-48" y="-19" width="112" height="38" rx="9" fill="#22252a" opacity="0.93"/>'
                       + draw_text(-38, 6, base_legend[0], WHITE, 17, "start", 78)
                       + (draw_text(54, 6, sym_text, ORANGE, 20, "end", 20) if sym_text else "") + "</g>")
        else:
            svg += draw_cap(height, i in WARM_CAPS, glow, glow_color)
            if height > 1:
                svg += draw_hexagon(10, "#f0733f" if base.startswith("MAGIC") else "#c9d2cf")
            svg += draw_legends(base_legend, sym_text, nav_text, height)
        svg.append("</g>")
    svg += [*overlay, "</g></svg>"]
    return "\n".join(svg)


def main():
    OUTPUT.write_text(draw_keyboard() + "\n", encoding="utf-8")
    print(OUTPUT)


if __name__ == "__main__":
    main()
