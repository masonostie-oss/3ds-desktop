"""The desktop's own pieces, shared by every mockup: bars, windows, the deck."""
from px import Screen
import icons

TOP_W, TOP_H, BOT_W, BOT_H = 400, 240, 320, 240
MENU_H, TITLE_H, TAB_H = 18, 16, 24

CLASSIC = ["aa..............", "abaa............", "abbbaa..........", ".abbbbaa........", ".abbbbbbaa......", "..abbbbbbbaa....",
           "..abbbbbbbbba...", "..abbbbbbaaa....", "...abbbbca......", "...abbbacca.....", "...abba.acca....", "....aba..acca...",
           "....aa....aca...", "...........a...."]


def pointer(s, x, y):
    s.art(x, y, CLASSIC, {'a': 'FFFFFF', 'b': '000000', 'c': 'F5C518'})


def owl(s, x, y):
    """The badge at the left of the menu bar."""
    s.rbox(x, y, 12, 12, 'gold', r=3)
    for i in (2, 6):
        s.rect(x + i, y + 3, 4, 4, 'paper')
        s.rect(x + i + 1 + (i == 2), y + 4, 2, 2, 'ink')
    s.rect(x + 5, y + 7, 2, 2, 'ink')


def menubar(s, app, menus=('File', 'Edit', 'View', 'Special'), open_menu=None, clock='11:46 PM', note=None, paused=None):
    s.stripes(0, 0, s.w, MENU_H - 1, 'bar', 'bar2')
    s.rect(0, MENU_H - 1, s.w, 1, 'ink')
    owl(s, 6, 3)
    x = 25
    spots = {}
    for i, m in enumerate((app,) + tuple(menus)):
        w = s.tw(m, i == 0)
        on = open_menu == m
        if on:
            s.rect(x - 5, 0, w + 10, MENU_H - 1, 'hi')
        s.text(x, 5, m, 'hiink' if on else 'ink', i == 0)
        spots[m] = x - 5
        x += w + 12
    # right side: PopPol, Wi-Fi, clock, battery
    r = s.w - 6
    s.rbox(r - 19, 4, 17, 9, 'paper', r=0)
    s.rect(r - 2, 6, 2, 5, 'ink')
    s.rect(r - 17, 6, 10, 5, 'mint')
    r -= 25
    s.text(r, 5, clock, align='r')
    r -= s.tw(clock) + 9
    for i in range(3):
        s.rect(r - 9 + i * 4, 11 - i * 3, 3, 2 + i * 3, 'ink')
    r -= 17
    if note:
        icons.mini(s, r - 9, 3, note)
        r -= 17
    s.rect(r - 10, 4, 13, 10, 'ink')
    s.rect(r - 9, 5, 11, 8, 'gold')
    s.rect(r - 8, 7, 9, 4, 'ink')
    s.rect(r - 6, 8, 2, 2, 'paper')
    s.rect(r - 3, 8, 2, 2, 'paper')
    if paused:                          # the game that waits behind the desktop
        w = s.tw(paused) + 22
        r -= 18 + w
        s.rbox(r, 2, w, 13, 'gold', r=2)
        s.rect(r + 6, 5, 2, 7, 'ink')
        s.rect(r + 10, 5, 2, 7, 'ink')
        s.text(r + 16, 5, paused)
    return spots


def desktop(s, wall=None):
    s.rect(0, 0, s.w, s.h, 'desk')
    if wall == 'hills':
        import math
        for x in range(s.w):
            a = int(150 + 14 * math.sin(x / 41) + 8 * math.sin(x / 17 + 1))
            b = int(188 + 12 * math.sin(x / 53 + 2) + 5 * math.sin(x / 19))
            s.rect(x, a, 1, s.h - a, 'desk2')
            s.rect(x, b, 1, s.h - b, 'shadow')
        s.circle(318, 66, 17, 'gold')
        for x, y in ((40, 40), (92, 62), (150, 34), (214, 58), (260, 38), (366, 44), (70, 96), (190, 92), (236, 112), (380, 104)):
            s.dot(x, y, 'paper')


def lights(s, x, y, on=True):
    for i, c in enumerate(('coral', 'gold', 'mint')):
        s.circle(x + 3 + i * 11, y + 3, 3, c if on else 'paper', 'ink')


def window(s, x, y, w, h, title, front=True, star=False, full=False):
    """Draws the frame; gives back the inside: x, y, w, h."""
    r = 0 if full else s.WINDOW
    if not full:
        s.rbox(x + 3, y + 4, w, h, 'shadow', None, r)
    s.rbox(x, y, w, h, 'paper', r=r)
    s.push(x + 1, y + 1, w - 2, TITLE_H - 1)
    if front:
        for j in range(3, TITLE_H - 3, 2):
            s.rect(x + 38, y + j, w - 44, 1, 'silver2')
    s.pop()
    tw = s.title(-999, -999, title)
    m = max(x + w // 2, x + 44 + tw // 2)       # clear of the three buttons in a narrow window
    s.rect(m - tw // 2 - 5, y + 2, tw + (18 if star else 10), TITLE_H - 4, 'paper')
    s.title(m, y + 5, title, 'ink' if front else 'dim')
    if star:
        s.text(m + tw // 2 + 4, y + 4, '*', 'coral', True)
    lights(s, x + 8, y + 5, front)
    s.rect(x, y + TITLE_H, w, 1, 'ink')
    s.keep_corners(x, y, w, h) if not full else None
    return x + 1, y + TITLE_H + 1, w - 2, h - TITLE_H - 2


def grip(s, x, y, w, h):
    """The corner you drag to resize. Also puts back the round corners that the inside drew over."""
    s.round_off(x, y, w, h)
    for k in (3, 6, 9):
        for i in range(k):
            s.dot(x + w - 4 - i, y + h - 4 - (k - 1 - i), 'silver2')


def button(s, x, y, w, h, label, kind='', icon=None, sc=1):
    fill = {'': 'paper', 'main': 'hi', 'gold': 'gold', 'bad': 'coral', 'key': 'silver', 'off': 'deck'}[kind]
    ink = {'main': 'hiink', 'off': 'dim'}.get(kind, 'ink')
    s.rbox(x, y, w, h, fill, r=2)
    s.rect(x + 2, y + h - 2, w - 4, 1, 'silver2' if kind in ('', 'key') else fill)
    s.text(x + w // 2, y + (h - 7 * sc) // 2, label, ink, kind in ('main', 'gold'), sc, 'c')


def field(s, x, y, w, h, t, caret=False, dim=False):
    s.rbox(x, y, w, h, 'paper', r=1)
    e = s.text(x + 6, y + (h - 7) // 2, t, 'dim' if dim else 'ink', w=w - 14)
    if caret:
        s.rect(e + 1, y + (h - 11) // 2, 1, 11, 'hi')


def scrollbar(s, x, y, h, pos=0, size=40):
    s.rect(x, y, 9, h, 'side')
    s.rect(x, y, 1, h, 'silver2')
    s.rbox(x + 2, y + 2 + pos, 6, size, 'silver', r=1)


def tabs(s, on):
    """The deck's four tabs: always there, always in the same place."""
    w = s.w // 4
    for i, t in enumerate(('Keys', 'App', 'Spaces', 'PopPol')):
        sel = t == on
        s.rect(i * w, 0, w, TAB_H - 1, 'hi' if sel else 'bar')
        if i:
            s.rect(i * w, 0, 1, TAB_H, 'ink')
        s.text(i * w + w // 2, 8, t, 'hiink' if sel else 'ink', sel, align='c')
    s.rect(0, TAB_H - 1, s.w, 1, 'ink')


def deck(on, theme='classic'):
    s = Screen(BOT_W, BOT_H, theme)
    s.rect(0, 0, BOT_W, BOT_H, 'deck')
    tabs(s, on)
    return s


def actions(s, items, y=29, h=28):
    """The front app's own buttons. items: (label, kind)."""
    n = len(items)
    w = (BOT_W - 8 - 4 * (n - 1)) // n
    for i, (t, k) in enumerate(items):
        button(s, 4 + i * (w + 4), y, w, h, t, k)


DOCK = (('files', 'Drives'), ('notebook', 'Notebook'), ('arcade', 'Arcade'), ('theater', 'Theater'), ('web', 'Web'), ('code', 'Code'))


def dock(s, open_=(), front=None, y=194):
    """Your first six Spaces: pins first, then the most used."""
    s.rect(0, y, BOT_W, BOT_H - y, '26282E')
    s.rect(0, y, BOT_W, 1, 'ink')
    w = BOT_W / 6
    for i, (k, n) in enumerate(DOCK):
        cx = int(w * i + w / 2)
        if n == front:
            s.rbox(cx - 24, y + 3, 48, 41, '444854', None, 3)
        getattr(icons, k)(s, cx - 12, y + 5)
        s.text(cx, y + 32, n, 'F4F1E8', align='c')
        if n in open_:
            s.rect(cx - 3, y + 42, 6, 2, 'gold')


def panel(s, y=61, h=129, hint=None, title=None, lines=(), art=None):
    """What the front app says about the thing you chose: a picture, a name, a few facts."""
    s.rbox(4, y, BOT_W - 8, h, 'paper', r=4)
    x = 14
    if art:
        art(s, 14, y + 10)
        x = 128
    if title:
        s.text(x, y + 12, title, bold=True, sc=1)
    for i, (k, v) in enumerate(lines):
        s.text(x, y + 30 + i * 15, k, 'dim')
        s.text(x + 52, y + 30 + i * 15, v, w=BOT_W - 16 - x - 52)
    if hint:
        s.rect(10, y + h - 20, BOT_W - 20, 1, 'silver')
        s.text(160, y + h - 14, hint, 'dim', align='c')


def pad(s, y=61, h=129, hint=None):
    s.rbox(4, y, BOT_W - 8, h, 'paper', r=4)
    for j in range(y + 12, y + h - 8, 12):
        for i in range(16, BOT_W - 12, 12):
            s.dot(i, j, 'silver')
    if hint:
        w = s.tw(hint) + 12
        s.rect(160 - w // 2, y + h - 18, w, 11, 'paper')
        s.text(160, y + h - 16, hint, 'dim', align='c')


def keyboard(s, strip, shift=False, page='abc'):
    """Keys under the tabs. strip: the front app's own 8 keys."""
    n = len(strip)
    w = (BOT_W - 8 - 3 * (n - 1)) / n
    for i, t in enumerate(strip):
        x = round(4 + i * (w + 3))
        kind = 'gold' if t == 'Run' else 'key'
        button(s, x, 28, round(w), 25, t, kind)
    y, h = 57, 45

    def row(keys, x0, kw, y):
        for i, t in enumerate(keys):
            x = round(x0 + i * kw)
            s.rbox(x, y, round(kw) - 3, h - 3, 'paper', r=3)
            s.rect(x + 3, y + h - 5, round(kw) - 9, 1, 'silver2')
            s.text(x + (round(kw) - 3) // 2 + 1, y + 14, t.upper() if shift else t, 'ink', False, 2, 'c')
    row('qwertyuiop', 4, 31.5, y)
    row('asdfghjkl', 20, 31.5, y + h)
    button(s, 4, y + 2 * h, 44, h - 3, 'Shift', 'key')
    row('zxcvbnm', 51, 31.5, y + 2 * h)
    button(s, 272, y + 2 * h, 44, h - 3, 'Del', 'bad')
    button(s, 4, y + 3 * h, 44, h - 3, '?123', 'key')
    button(s, 51, y + 3 * h, 28, h - 3, ',', '', sc=2)
    button(s, 82, y + 3 * h, 125, h - 3, 'space')
    button(s, 210, y + 3 * h, 28, h - 3, '.', '', sc=2)
    button(s, 241, y + 3 * h, 75, h - 3, 'Enter', 'gold')


def menu(s, x, y, items, hot=None, w=None):
    w = w or max(s.tw(i.split('|')[0]) + (s.tw(i.split('|')[1]) + 18 if '|' in i else 0) for i in items) + 32
    h = sum(6 if i == '-' else 15 for i in items) + 4
    s.rbox(x + 3, y + 3, w, h, 'shadow', None, 0)
    s.rbox(x, y, w, h, 'paper', r=0)
    j = y + 2
    for it in items:
        if it == '-':
            s.rect(x + 1, j + 2, w - 2, 1, 'silver2')
            j += 6
            continue
        t, _, k = it.partition('|')
        mark = ''
        if t[0] in '✓•':
            mark, t = t[0], t[1:]
        on = hot == t
        if on:
            s.rect(x + 1, j, w - 2, 15, 'hi')
        ink = 'hiink' if on else 'ink'
        if mark:
            s.text(x + 5, j + 4, mark, ink)
        s.text(x + 17, j + 4, t, ink)
        if k:
            s.text(x + w - 8, j + 4, k, ink if on else 'dim', align='r')
        j += 15
    return w, h


def label(s, cx, y, t, front=False, w=70):
    """A name under a desktop icon: light with a dark edge, no box."""
    tw = s.tw(t)
    if front:
        s.rect(cx - tw // 2 - 3, y - 2, tw + 6, 12, 'hi')
    else:
        for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1), (1, 1)):
            s.text(cx + dx, y + dy, t, 'shadow', align='c', w=w)
    s.text(cx, y, t, 'hiink', align='c', w=w)
