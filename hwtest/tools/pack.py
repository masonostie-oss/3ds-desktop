#!/usr/bin/env python3
"""Packs the mockup pictures and the font for the test app.
Run after mockups/src/make.py:  python3 hwtest/tools/pack.py
A folder of mockups drawn with the Ostie Works fonts may follow. Those go in romfs/kit.bin, which git
ignores, because the fonts are not under MIT."""
import os
import struct
import sys
import zlib
from PIL import Image

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..')
sys.path.insert(0, os.path.join(ROOT, 'mockups', 'src'))
from px import FONT, BOLD  # noqa: E402


def rgb565(im):
    """Down the columns and bottom first, the way the 3DS screens are laid out."""
    im = im.convert('RGB').transpose(Image.ROTATE_270)
    return b''.join(struct.pack('<H', (r >> 3) << 11 | (g >> 2) << 5 | b >> 3) for r, g, b in getattr(im, "get_flattened_data", im.getdata)())


def looks(shots, name):
    names = sorted(f[:-8] for f in os.listdir(shots) if f.endswith('-top.png'))
    with open(os.path.join(ROOT, 'hwtest', 'romfs', name), 'wb') as f:
        f.write(struct.pack('<I', len(names)))
        for n in names:
            raw = b''.join(rgb565(Image.open(os.path.join(shots, f'{n}-{p}.png'))) for p in ('top', 'bottom'))
            z = zlib.compress(raw, 9)
            f.write(struct.pack('<I', len(z)) + z)
    print(len(names), 'looks packed in', name)


looks(os.path.join(ROOT, 'mockups', 'screens'), 'looks.bin')
if len(sys.argv) > 1:
    looks(os.path.join(sys.argv[1], 'screens'), 'kit.bin')

out = ['// Made by tools/pack.py from mockups/src/font7.txt. Each row is bits, the lowest bit on the left.',
       'typedef struct { unsigned char w, row[9]; } Glyph;']
for var, src in (('font7', FONT), ('font7b', {})):
    out.append(f'static const Glyph {var}[95] = {{')
    for c in range(32, 127):
        ch = chr(c)
        if var == 'font7b' and ch in BOLD:
            g, b = BOLD[ch], 0
        else:
            g, b = FONT.get(ch, [[0, 0, 0]] * 7), var == 'font7b' and ch != ' '
        rows = [sum(1 << i for i, on in enumerate(r) if on) for r in g] + [0, 0]
        if b:
            rows = [r | r << 1 for r in rows]
        out.append('    { %d, { %s } },' % (len(g[0]) + b, ', '.join(map(str, rows[:9]))))
    out.append('};')
open(os.path.join(ROOT, 'hwtest', 'source', 'font.h'), 'w').write('\n'.join(out) + '\n')
