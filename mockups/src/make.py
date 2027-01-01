#!/usr/bin/env python3
"""Draws every mockup and builds mockups/index.html, which opens on its own.
Needs Python 3 and Pillow:  python3 mockups/src/make.py"""
import base64
import html
import io
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
from PIL import Image  # noqa: E402
from screens import SCREENS  # noqa: E402

# A folder after the command puts everything there instead, for drawings that stay out of the repo.
ROOT = os.path.abspath(sys.argv[1]) if len(sys.argv) > 1 else os.path.join(HERE, '..')
OUT = os.path.join(ROOT, 'screens')


def png(im):
    f = io.BytesIO()
    im.quantize(255, dither=Image.Dither.NONE).save(f, 'PNG', optimize=True) if len(im.getcolors(99999) or []) <= 255 else im.save(f, 'PNG', optimize=True)
    return f.getvalue()


def pair(t, b, k=2, gap=8):
    im = Image.new('RGB', (400 * k + 24, (480 + gap) * k + 24), (24, 25, 29))
    im.paste(t.resize((400 * k, 240 * k), Image.NEAREST), (12, 12))
    im.paste(b.resize((320 * k, 240 * k), Image.NEAREST), (12 + 40 * k, 12 + (240 + gap) * k))
    return im


def main():
    os.makedirs(OUT, exist_ok=True)
    cards, nav = [], []
    for i, (name, title, note, fn) in enumerate(SCREENS, 1):
        t, b = fn()
        assert t.im.size == (400, 240) and b.im.size == (320, 240)
        for part, s in (('top', t), ('bottom', b)):
            open(os.path.join(OUT, f'{i:02}-{name}-{part}.png'), 'wb').write(png(s.im))
        open(os.path.join(OUT, f'{i:02}-{name}.png'), 'wb').write(png(pair(t.im, b.im)))
        src = ['data:image/png;base64,' + base64.b64encode(png(s.im)).decode() for s in (t, b)]
        nav.append(f'<a href="#{name}">{html.escape(title)}</a>')
        cards.append(f'<section id="{name}"><h2>{html.escape(title)}</h2><p>{html.escape(note)}</p>'
                     f'<div class="ds"><img class="t" src="{src[0]}" width="400" height="240" alt="{html.escape(title)}, top screen">'
                     f'<img class="b" src="{src[1]}" width="320" height="240" alt="{html.escape(title)}, bottom screen"></div></section>')
    dsi = os.path.join(HERE, 'dsi-desktop-1.2.png')
    if os.path.exists(dsi):       # one dot is nearly the same size on both consoles
        new = Image.open(os.path.join(OUT, '01-desktop.png')).convert('RGB')
        old = Image.open(dsi).convert('RGB')
        im = Image.new('RGB', (new.width + old.width + 24, new.height), (24, 25, 29))
        im.paste(old, (12, 12))
        im.paste(new, (old.width + 24, 0))
        open(os.path.join(OUT, '00-next-to-dsi-desktop.png'), 'wb').write(png(im))
    page = open(os.path.join(HERE, 'page.html'), encoding='utf8').read()
    page = page.replace('<!--NAV-->', '\n'.join(nav)).replace('<!--SCREENS-->', '\n'.join(cards))
    open(os.path.join(ROOT, 'index.html'), 'w', encoding='utf8').write(page)
    print(len(SCREENS), 'mockups')


main()
