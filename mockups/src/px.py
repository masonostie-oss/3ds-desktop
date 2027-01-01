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


def glyph(ch, bold):
    """The dots of a letter, and whether it still needs thickening."""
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

    CUT = {0: [], 1: [1], 2: [2, 1], 3: [3, 2, 1], 4: [4, 2, 1, 1], 5: [5, 3, 2, 1, 1]}

    def rbox(s, x, y, w, h, fill, line='ink', r=2, rb=None):
        """A rounded box: r is the top corners, rb the bottom ones."""
        rb = r if rb is None else rb
        t, b = s.CUT[r], s.CUT[rb]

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
