#!/usr/bin/env python3
"""Turns the mockups' letters and icons into C, so the desktop and the mockups can't drift apart.

    python3 tools/pack.py build/gen                                 our own font
    OW_FONTS=/path/to/Ostie-Works-Library/Fonts python3 tools/pack.py build/gen-kit     the Ostie Works fonts

Writes art.h there. The second kind is only for downloads we build: those fonts are all rights reserved,
so what this makes from them is ignored by git and never goes in this repo."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'mockups', 'src'))
import icons  # noqa: E402
import px  # noqa: E402

ROLES = ['paper', 'bar', 'bar2', 'ink', 'dim', 'desk', 'desk2', 'side', 'hi', 'hiink', 'gold', 'coral', 'mint', 'silver', 'silver2', 'deck', 'shadow']
EXTRA = '←→↑↓✓•▶°×'          # codes 127 and up in our tables
ICONS = ['files', 'notebook', 'theater', 'arcade', 'code', 'web', 'poppol', 'paint', 'listen', 'time', 'calculator', 'settings',
         'camera', 'trash', 'memos', 'link', 'owlzip', 'folder', 'page', 'video']
MINIS = ['folder', 'page', 'video', 'picture', 'song', 'trash', 'game']


class Rec(px.Screen):
    """A screen that remembers which colour was named, not what it looks like."""

    def __init__(s):
        s.w = s.h = 64
        s.p = {}
        s.clip = [(0, 0, 64, 64)]

    def c(s, c):
        return c


def speed(s, x, y):
    """A dial, for the speed test."""
    s.circle(x + 12, y + 13, 10, 'paper', 'ink')
    for a, b, c in ((4, 12, 'mint'), (6, 7, 'mint'), (11, 5, 'gold'), (16, 7, 'gold'), (18, 12, 'coral')):
        s.rect(x + a, y + b, 2, 2, c)
    s.line(x + 12, y + 14, x + 16, y + 9, 'ink', 2)
    s.rect(x + 8, y + 18, 8, 2, 'silver2')


def owl(s, x, y):
    s.rbox(x, y, 12, 12, 'gold', r=3)
    for i in (2, 6):
        s.rect(x + i, y + 3, 4, 4, 'paper')
        s.rect(x + i + 1 + (i == 2), y + 4, 2, 2, 'ink')
    s.rect(x + 5, y + 7, 2, 2, 'ink')


def record(draw):
    s = Rec()
    draw(s, 16, 16)
    dots = {k: v for k, v in s.p.items() if v != 'desk'}
    x0, y0 = min(k[0] for k in dots), min(k[1] for k in dots)
    x1, y1 = max(k[0] for k in dots), max(k[1] for k in dots)
    return x0 - 16, y0 - 16, x1 - x0 + 1, y1 - y0 + 1, [dots.get((i, j)) for j in range(y0, y1 + 1) for i in range(x0, x1 + 1)]


def letters(bold):
    out = []
    for ch in [chr(c) for c in range(32, 127)] + list(EXTRA):
        if ch == ' ':
            out.append((3, []))
            continue
        g, thick = px.glyph(ch, bold)
        rows = []
        for r in g:
            bits = sum(1 << i for i, on in enumerate(r) if on)
            rows.append(bits | bits << 1 if thick else bits)
        while rows and not rows[-1]:
            rows.pop()
        out.append((len(g[0]) + thick, rows))
    return out


def titles():
    """The taller font for window titles. Ours has none, so it is the bold one there."""
    if not px.TITLE:
        return letters(True), 0
    out = []
    for ch in [chr(c) for c in range(32, 127)] + list(EXTRA):
        if ch == ' ':
            out.append((4, []))
            continue
        g = px.TITLE(ch)
        rows = [sum(1 << i for i, on in enumerate(r) if on) for r in g]
        while rows and not rows[-1]:
            rows.pop()
        out.append((len(g[0]), rows))
    return out, -3


def main():
    out = sys.argv[1]
    os.makedirs(out, exist_ok=True)
    tall, lift = titles()
    fixed = []
    pics = [(n, record(getattr(icons, n))) for n in ICONS] + [('speed', record(speed)), ('owl', record(owl))]
    pics += [('mini_' + n, record(lambda s, x, y, n=n: icons.mini(s, x, y, n))) for n in MINIS]
    L = ['// Made by tools/pack.py. Change the mockups, not this.', '#pragma once', f'#define TITLE_LIFT ({lift})', f'#define KIT_FONT {int(bool(px.KIT))}']
    for name, table in (('font_plain', letters(False)), ('font_bold', letters(True)), ('font_title', tall)):
        rows, lines = [], []
        for w, r in table:
            lines.append(f'{{{w},{len(r)},{len(rows)}}}')
            rows += r
        L.append(f'static const unsigned short {name}_rows[] = {{{",".join(map(str, rows or [0]))}}};')
        L.append(f'static const Glyph {name}[{len(table)}] = {{{",".join(lines)}}};')
    L += [f'_Static_assert(IC_{n.upper()} == {i}, "draw.h and pack.py list the icons in the same order");' for i, (n, _) in enumerate(pics)]
    data, heads = [], []
    for n, (ox, oy, w, h, dots) in pics:
        heads.append(f'{{{ox},{oy},{w},{h},{len(data)}}}')
        for d in dots:
            if d is None:
                data.append(0)
            elif d in ROLES:
                data.append(1 + ROLES.index(d))
            else:
                if d not in fixed:
                    fixed.append(d)
                data.append(1 + len(ROLES) + fixed.index(d))
    L.append(f'static const Art icon_art[IC_N] = {{{",".join(heads)}}};')
    L.append(f'static const unsigned char icon_dots[] = {{{",".join(map(str, data))}}};')
    L.append(f'#define ART_FIXED {len(fixed)}')
    L.append('static const unsigned icon_fixed[] = {' + ','.join('0x' + f for f in fixed) + '};')
    L += [f'_Static_assert(R_{r.upper()} == {i}, "draw.h and pack.py list the colours in the same order");' for i, r in enumerate(ROLES)]
    open(os.path.join(out, 'art.h'), 'w').write('\n'.join(L) + '\n')
    print(f'{out}/art.h: {len(pics)} icons, {"the Ostie Works fonts" if px.KIT else "our own font"}')


main()
