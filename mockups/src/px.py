"""Pixel drawing for the 3DS Desktop mockups.

Everything is drawn dot for dot at the real screen sizes (400x240 and
320x240) with whole-number positions and our own 7-dot font, so a mockup
can't promise something the real screen can't show.
"""
import os
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))

# Colour roles, the same idea as DSi Desktop's themes: code names a role,
# never a colour. take 2's palette is the default.
THEMES = {
    'classic': dict(paper='FBFBF8', bar='F7F7F4', bar2='EBEBE6', ink='1F2024', dim='6A6C74', desk='5B7894', desk2='6B88A4',
                    side='E9EEF3', hi='2D5F9A', hiink='FFFFFF', gold='F5C518', coral='E5533D', mint='3FA66B', silver='D3D3CC',
                    silver2='BDBDB6', deck='DCDCD6', shadow='2F4052'),
    'ostie': dict(paper='F4F4F0', bar='F4F4F0', bar2='E6E6E0', ink='111113', dim='5E6068', desk='47556A', desk2='526178',
                  side='DCDCD6', hi='1E293B', hiink='F4F4F0', gold='FACC15', coral='EC3B45', mint='15801C', silver='C8C8C0',
                  silver2='B4B4AC', deck='DCDCD6', shadow='1E293B'),
}


def load_font(name):
    f = {}
    for line in open(os.path.join(HERE, name), encoding='utf8'):
        p = line.rstrip('\n').split()
        if len(p) < 2:
            continue
        f[p[0]] = [[c == '#' for c in row] for row in p[1:]]
    return f


FONT = load_font('font7.txt')
BOLD = load_font('font7-bold.txt')   # the few letters that clog when simply thickened

# Mason's own fonts may not be in this MIT repo, but the mockups can be drawn with them:
#   OW_FONTS=/path/to/Ostie-Works-Library/Fonts python3 mockups/src/make.py /some/folder
KIT = os.environ.get('OW_FONTS')
TITLE = None


def kit_font(file, size):
    """A kit font as dots, one letter at a time, at the one size it is made for."""
    from PIL import ImageDraw, ImageFont
    f = ImageFont.truetype(os.path.join(KIT, file), size)
    got = {}

    def get(ch):
        if ch not in got:
            w = max(1, round(f.getlength(ch)) - 1)
            m = Image.new('1', (w + 2, size + 4))
            d = ImageDraw.Draw(m)
            d.fontmode = '1'
            d.text((0, 0), ch, fill=1, font=f)
            got[ch] = [[bool(m.getpixel((i, j))) for i in range(w)] for j in range(size + 3)]
        return got[ch]
    return get


if KIT:
    SMALL = kit_font('8-bit/OWPixelUI8.ttf', 9)
    TITLE = kit_font('16-bit/OWSys16.ttf', 14)


def glyph(ch, bold):
    """The dots of a letter, and whether it still needs thickening."""
    if KIT and ch != '▶':               # the kit has no bold here, and must never be thickened
        return SMALL(ch), 0
    if bold and ch in BOLD:
        return BOLD[ch], 0
    return FONT.get(ch) or FONT['?'], int(bool(bold))


def rgb(c):
    return tuple(int(c[i:i + 2], 16) for i in (0, 2, 4))


class Screen:
    def __init__(s, w, h, theme='classic'):
        s.w, s.h = w, h
        s.t = THEMES[theme]
        s.im = Image.new('RGB', (w, h), rgb(s.t['desk']))
        s.p = s.im.load()
        s.clip = [(0, 0, w, h)]

    def c(s, c):
        return c if isinstance(c, tuple) else rgb(s.t.get(c, c))

    def push(s, x, y, w, h):
        a = s.clip[-1]
        s.clip.append((max(a[0], x), max(a[1], y), min(a[2], x + w), min(a[3], y + h)))

    def pop(s):
        s.clip.pop()

    def dot(s, x, y, c):
        a = s.clip[-1]
        if a[0] <= x < a[2] and a[1] <= y < a[3]:
            s.p[x, y] = s.c(c)

    def rect(s, x, y, w, h, c):
        a = s.clip[-1]
        c = s.c(c)
        for j in range(max(y, a[1]), min(y + h, a[3])):
            for i in range(max(x, a[0]), min(x + w, a[2])):
                s.p[i, j] = c

    def stripes(s, x, y, w, h, c1, c2):
        for j in range(h):
            s.rect(x, y + j, w, 1, c1 if j % 2 == 0 else c2)

    def frame(s, x, y, w, h, c='ink'):
        s.rect(x, y, w, 1, c)
        s.rect(x, y + h - 1, w, 1, c)
        s.rect(x, y, 1, h, c)
        s.rect(x + w - 1, y, 1, h, c)

    # The Ostie Works corners: how far each row is cut in, by how tall the thing is.
    WINDOW = [5, 3, 2, 1, 1]

    @staticmethod
    def corner(h):
        return [] if h < 8 else [1] if h < 16 else [2, 1] if h < 32 else [3, 1, 1]

    def rbox(s, x, y, w, h, fill, line='ink', r=2, rb=None):
        """A box with house corners. r: 0 for square, a list for a corner of its own, else by size."""
        t = r if isinstance(r, list) else s.corner(h) if r else []
        b = t if rb is None else rb if isinstance(rb, list) else s.corner(h) if rb else []

        def inset(j):
            if j < len(t):
                return t[j]
            if h - 1 - j < len(b):
                return b[h - 1 - j]
            return 0
        for j in range(h):
            i = inset(j)
            if line is None:
                s.rect(x + i, y + j, w - 2 * i, 1, fill)
                continue
            s.rect(x + i, y + j, w - 2 * i, 1, line)
            if 0 < j < h - 1:
                k = max(i + 1, inset(j - 1), inset(j + 1))
                s.rect(x + k, y + j, w - 2 * k, 1, fill)

    def keep_corners(s, x, y, w, h):
        """Remembers what shows through a window's cut corners."""
        s.kept = getattr(s, 'kept', {})
        s.kept[x, y, w, h] = {(i, j): s.p[i, j] for j0 in (y, y + h - 5) for i0 in (x, x + w - 6)
                              for j in range(j0, j0 + 5) for i in range(i0, i0 + 6) if 0 <= i < s.w and 0 <= j < s.h}

    def round_off(s, x, y, w, h):
        for k, n in enumerate(s.WINDOW):
            j = y + h - 1 - k
            line = max(n + 1, s.WINDOW[k - 1] if k else 99, s.WINDOW[k + 1] if k + 1 < len(s.WINDOW) else 0)
            for i in range(6):
                for q in (x + i, x + w - 1 - i):
                    if (q, j) in s.kept[x, y, w, h] and i < line:
                        s.dot(q, j, s.kept[x, y, w, h][q, j])

    def shade(s, x, y, w, h, c, step=2):
        """A dotted tint, for shadows that let the desktop through."""
        for j in range(h):
            for i in range(w):
                if (x + i + y + j) % step == 0:
                    s.dot(x + i, y + j, c)

    def circle(s, cx, cy, r, fill, line=None):
        for j in range(-r - 1, r + 2):
            for i in range(-r - 1, r + 2):
                d = (i * i + j * j) ** .5
                if d <= r + .35:
                    s.dot(cx + i, cy + j, line if line and d > r - .65 else fill)

    def line(s, x0, y0, x1, y1, c='ink', t=1):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for k in range(n + 1):
            s.rect(round(x0 + (x1 - x0) * k / n), round(y0 + (y1 - y0) * k / n), t, t, c)

    def poly(s, pts, c):
        ys = [p[1] for p in pts]
        for y in range(min(ys), max(ys) + 1):
            xs = []
            for a, b in zip(pts, pts[1:] + pts[:1]):
                if (a[1] <= y < b[1]) or (b[1] <= y < a[1]):
                    xs.append(a[0] + (y - a[1]) * (b[0] - a[0]) / (b[1] - a[1]))
            xs.sort()
            for a, b in zip(xs[::2], xs[1::2]):
                s.rect(round(a), y, round(b) - round(a), 1, c)

    def art(s, x, y, rows, colours, sc=1):
        for j, row in enumerate(rows):
            for i, ch in enumerate(row):
                if ch in colours:
                    s.rect(x + i * sc, y + j * sc, sc, sc, colours[ch])

    # text: the top of the capitals is y, capitals are 7 dots tall
    def tw(s, t, bold=False, sc=1):
        n = 0
        for ch in t:
            if ch == ' ':
                n += 3
            else:
                g, b = glyph(ch, bold)
                n += len(g[0]) + b
            n += 1
        return max(0, n - 1) * sc

    def text(s, x, y, t, c='ink', bold=False, sc=1, align='l', w=None):
        if w is not None and s.tw(t, bold, sc) > w:
            while t and s.tw(t + '..', bold, sc) > w:
                t = t[:-1]
            t = t.rstrip() + '..'
        if align == 'c':
            x -= s.tw(t, bold, sc) // 2
        elif align == 'r':
            x -= s.tw(t, bold, sc)
        for ch in t:
            if ch == ' ':
                x += 4 * sc
                continue
            g, b = glyph(ch, bold)
            for j, row in enumerate(g):
                for i, on in enumerate(row):
                    if on:
                        s.rect(x + i * sc, y + j * sc, sc * (1 + b), sc, c)
            x += (len(g[0]) + 1 + b) * sc
        return x

    def title(s, x, y, t, c='ink'):
        """A window's title, in the middle: the kit's taller font when it is there. Gives back its width."""
        if not TITLE:
            w = s.tw(t, True)
            s.text(x - w // 2, y, t, c, True)
            return w
        rows = [(TITLE(ch), 0) if ch != ' ' else (None, 4) for ch in t]
        w = sum((len(g[0]) if g else k) + 1 for g, k in rows) - 1
        x -= w // 2
        for g, k in rows:
            if g:
                for j, row in enumerate(g):
                    for i, on in enumerate(row):
                        if on:
                            s.dot(x + i, y - 3 + j, c)
            x += (len(g[0]) if g else k) + 1
        return w

    def wrap(s, t, w, bold=False):
        out = []
        for para in t.split('\n'):
            line = ''
            for word in para.split(' '):
                n = (line + ' ' + word) if line else word
                if s.tw(n, bold) > w and line:
                    out.append(line)
                    line = word
                else:
                    line = n
            out.append(line)
        return out

    def para(s, x, y, t, w, c='ink', lh=12, bold=False):
        for ln in s.wrap(t, w, bold):
            s.text(x, y, ln, c, bold)
            y += lh
        return y

    def paste(s, im, x, y):
        q = im.load()
        for j in range(im.height):
            for i in range(im.width):
                s.dot(x + i, y + j, q[i, j])
