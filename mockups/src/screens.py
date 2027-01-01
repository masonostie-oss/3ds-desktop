"""Every mockup: a top screen and a bottom screen each. All names of games,
files and pages on them are made up for the picture."""
import math
import icons
from px import Screen
from ui import *

SCREENS = []


def screen(name, title, note):
    def add(fn):
        SCREENS.append((name, title, note, fn))
        return fn
    return add


def top(theme='classic', wall=None):
    s = Screen(TOP_W, TOP_H, theme)
    desktop(s, wall)
    return s


def sidebar(s, x, y, h, on, w=74):
    s.rect(x, y, w, h, 'side')
    s.rect(x + w, y, 1, h, 'ink')
    items = [('folder', 'Documents'), ('song', 'Music'), ('picture', 'Pictures'), ('video', 'Videos'), ('game', 'roms'), ('trash', 'Trash')]
    for i, (k, t) in enumerate(items):
        yy = y + 4 + i * 17
        sel = t == on
        if sel:
            s.rect(x, yy, w, 16, 'hi')
        icons.mini(s, x + 5, yy + 3, k)
        s.text(x + 20, yy + 5, t, 'hiink' if sel else 'ink')


def files_window(s, x, y, w, h, front=True, on='Videos', pick=None, title='Drives'):
    ix, iy, iw, ih = window(s, x, y, w, h, title, front)
    fh = 15
    s.push(ix, iy, iw, ih)
    sidebar(s, ix, iy, ih, on)
    gx, gw = ix + 75, iw - 75
    s.rect(gx, iy, gw, 15, 'bar')
    s.rect(gx, iy + 15, gw, 1, 'silver2')
    s.text(gx + 6, iy + 4, 'SD Card', 'dim')
    s.text(gx + 47, iy + 4, '▶', 'dim')
    s.text(gx + 56, iy + 4, on)
    things = [('XL notes', 'folder', ''), ('XL ideas.txt', 'page', ''), ('trip.txt', 'page', ''), ('shopping.txt', 'page', ''), ('owl.png', 'page', '')] if on == 'Documents' else [
        ('clips', 'folder', ''), ('intro.avi', 'video', '33363F'), ('porter.avi', 'video', 'C9703A'), ('reset-01.avi', 'video', '8A4F7D'), ('owls.avi', 'video', '2D5F9A')]
    cols = max(1, (gw - 8) // 62)
    for i, (n, k, c) in enumerate(things):
        cx = gx + 4 + (gw - 8) * (2 * (i % cols) + 1) // (2 * cols)
        cy = iy + 24 + (i // cols) * 50
        if k == 'folder':
            icons.folder(s, cx - 12, cy)
        elif k == 'page':
            icons.page(s, cx - 12, cy)
        else:
            icons.video(s, cx - 12, cy, c)
        if n == pick:
            tw = s.tw(n)
            s.rect(cx - tw // 2 - 3, cy + 26, tw + 6, 12, 'hi')
        s.text(cx, cy + 28, n, 'hiink' if n == pick else 'ink', align='c', w=60)
    s.rect(gx, iy + ih - fh, gw, fh, 'bar')
    s.rect(gx, iy + ih - fh, gw, 1, 'silver2')
    s.text(gx + 6, iy + ih - fh + 5, '5 items', 'dim')
    s.text(ix + iw - 14, iy + ih - fh + 5, '11.2 GB free', 'dim', align='r')
    s.pop()
    grip(s, x, y, w, h)


NOTE = 'To do:\n- try the new dock\n- convert videos\n- charge the XL'


def note_window(s, x, y, w, h, text=NOTE, front=True, caret=False, star=False, title='Notebook', lh=13):
    ix, iy, iw, ih = window(s, x, y, w, h, title, front, star)
    s.push(ix, iy, iw, ih)
    yy = iy + 7
    for ln in s.wrap(text, iw - 22):
        e = s.text(ix + 7, yy, ln)
        yy += lh
    if caret:
        s.rect(e + 1, yy - lh - 2, 1, 11, 'hi')
    s.pop()
    grip(s, x, y, w, h)
    return ix, iy, iw, ih


HINT = 'Circle Pad: move    A: click    Y: options'


def film_thumb(kind=None):
    def art(s, x, y):
        s.rect(x, y, 102, 58, 'ink')
        film(s, x + 1, y + 1, 100, 56)
    return art


def desk_scene(theme):
    s = top(theme)
    menubar(s, 'Drives')
    icons.trash(s, 356, 184)
    label(s, 368, 211, 'Trash')
    icons.folder(s, 296, 184)
    label(s, 308, 211, 'Voxel X')
    note_window(s, 262, 42, 128, 116, front=False)
    files_window(s, 10, 27, 244, 196, pick='intro.avi')
    pointer(s, 222, 84)
    b = deck('App', theme)
    actions(b, [('Back', ''), ('New folder', ''), ('Copy', ''), ('Zip', ''), ('Open', 'main')])
    panel(b, hint=HINT, title='intro.avi', art=film_thumb(), lines=[('Kind', 'Video, 400 x 224'), ('Length', '1 minute'), ('Size', '6 MB'), ('Opens in', 'Theater')])
    dock(b, ('Drives', 'Notebook'), 'Drives')
    return s, b


@screen('desktop', 'The desktop', "Take 2's top screen, kept and redrawn dot for dot. The bottom screen is now one deck: four tabs, the front app's own buttons, a closer look at what you chose, and your first six Spaces. The Circle Pad moves the pointer.")
def s1():
    return desk_scene('classic')


@screen('keys', 'Typing', 'The arrows stay above the keyboard. The row they sit in belongs to the front app, so Notebook gets Undo, Copy and Paste, and Code gets Esc and Tab.')
def s2():
    s = top()
    menubar(s, 'Notebook')
    files_window(s, 6, 25, 244, 196, False)
    t = 'Things the old PC could do that this one should too:\n\n- open more than one thing at once\n- zip a folder without leaving the desk\n- play a video I made for it\n- let me write a small program and run it\n\nAsk PopPol to make a list of'
    ix, iy, iw, ih = note_window(s, 84, 36, 306, 194, t, caret=True, star=True, title='XL ideas.txt')
    s.rect(ix, iy + ih - 15, iw, 15, 'bar')
    s.rect(ix, iy + ih - 15, iw, 1, 'silver2')
    s.text(ix + 6, iy + ih - 10, '41 words', 'dim')
    s.text(ix + iw - 14, iy + ih - 10, 'Not saved yet', 'dim', align='r')
    grip(s, 84, 36, 306, 194)
    b = deck('Keys')
    keyboard(b, ['Undo', 'Copy', 'Paste', 'Find', '←', '↑', '↓', '→'])
    return s, b


@screen('spaces', 'Spaces', 'Spaces keeps its name and its job: pinned ones first, then what you use most, apps and games and files together. Hold a tile to pin it.')
def s3():
    s = top(wall='hills')
    menubar(s, 'Desktop')
    for i, (k, t) in enumerate((('files', 'Drives'), ('notebook', 'Notebook'), ('listen', 'Listen'), ('web', 'Web'))):
        getattr(icons, k)(s, 20, 30 + i * 46)
        label(s, 32, 57 + i * 46, t)
    for i, (k, t) in enumerate((('arcade', 'Arcade'), ('theater', 'Theater'), ('link', 'Link'), ('trash', 'Trash'))):
        getattr(icons, k)(s, 356, 30 + i * 46)
        label(s, 368, 57 + i * 46, t, t == 'Theater')
    icons.game(s, 108, 168, 'coral', 'MM')
    label(s, 120, 195, 'Moon Miner')
    icons.page(s, 188, 168)
    label(s, 200, 195, 'XL ideas.txt', w=76)
    pointer(s, 377, 74)
    b = deck('Spaces')
    b.text(8, 30, 'Pinned first, then most used', 'dim')
    b.text(312, 30, 'Hold a tile to pin', 'dim', align='r')
    tiles = [('files', 'Drives', 1), ('theater', 'Theater', 1), ('moon', 'Moon Miner', 1), ('notebook', 'Notebook', 0),
             ('arcade', 'Arcade', 0), ('poppol', 'PopPol', 0), ('web', 'Web', 0), ('code', 'Code', 0),
             ('page', 'XL ideas.txt', 0), ('listen', 'Listen', 0), ('paint', 'Paint', 0), ('settings', 'Settings', 0)]
    for i, (k, t, p) in enumerate(tiles):
        x, y = 4 + (i % 4) * 79, 42 + (i // 4) * 65
        b.rbox(x, y, 75, 61, 'paper', r=3)
        if k == 'moon':
            icons.game(b, x + 26, y + 10, 'coral', 'MM')
        else:
            getattr(icons, k)(b, x + 26, y + 10)
        b.text(x + 38, y + 45, t, align='c', w=70)
        if p:
            b.circle(x + 67, y + 7, 3, 'coral', 'ink')
            b.rect(x + 67, y + 11, 1, 4, 'ink')
    return s, b


@screen('windows', 'Two windows side by side', 'Drag a window to the left or right edge and it takes half the screen. Hold X to see every open window and tap the one you want.')
def s4():
    s = top()
    menubar(s, 'Notebook')
    files_window(s, 0, 18, 200, 222, False, 'Documents')
    t = 'Packing for Saturday\n\n- charger\n- SD card reader\n- the DSi\n- snacks\n\nSend the zip to the DSi before we go.'
    note_window(s, 200, 18, 200, 222, t, caret=True, title='trip.txt')
    b = deck('App')
    b.text(160, 33, 'Open windows', align='c', bold=True)
    wins = [('Notebook', 'notebook', 'trip.txt', 1), ('Drives', 'files', 'Documents', 0), ('Listen', 'listen', 'Playing', 0),
            ('Code', 'code', 'dice.lua', 0), ('PopPol', 'poppol', 'Chat', 0), ('Web', 'web', 'Weather', 0)]
    for i, (n, k, d, on) in enumerate(wins):
        x, y = 4 + (i % 3) * 105, 48 + (i // 3) * 74
        b.rbox(x, y, 102, 70, 'gold' if on else 'paper', r=3)
        getattr(icons, k)(b, x + 39, y + 8)
        b.text(x + 51, y + 39, n, bold=True, align='c')
        b.text(x + 51, y + 52, d, 'ink' if on else 'dim', align='c', w=94)
        b.text(x + 92, y + 5, '×', 'ink' if on else 'dim')
    button(b, 4, 202, 102, 32, 'Side by side')
    button(b, 109, 202, 102, 32, 'Close all')
    button(b, 214, 202, 102, 32, 'Done', 'main')
    return s, b


@screen('ask', 'Menus and questions', 'Anything that could lose work asks first, on the bottom screen where you can tap the answer. This is how DSi Desktop 1.2 works too.')
def s5():
    s = top()
    spots = menubar(s, 'Notebook', open_menu='File')
    note_window(s, 60, 34, 300, 190, 'Packing:\n- charger\n- the DSi', front=False, title='trip.txt')
    note_window(s, 190, 54, 200, 176, 'Shopping list:\n- milk\n- bread\n- a second stylus', star=True, title='shopping.txt')
    menu(s, spots['File'], 17, ['New', 'Open...', 'Open recent', '-', 'Save', 'Save as...', 'Rename...', 'Zip this note', 'Send to DSi...', '-', 'Close window'], 'Zip this note', 128)
    pointer(s, 180, 124)
    b = deck('Keys')
    b.shade(0, TAB_H, BOT_W, BOT_H - TAB_H, 'silver2')
    b.rbox(19, 47, 288, 172, 'shadow', None, 4)
    b.rbox(16, 43, 288, 172, 'paper', r=4)
    icons.owlzip(b, 30, 58)
    b.text(66, 59, 'Save the note first?', bold=True)
    b.para(66, 76, 'shopping.txt has changes that are not on the card yet. The zip would hold the old one.', 224)
    button(b, 28, 122, 264, 38, 'Save, then zip', 'gold')
    button(b, 28, 166, 130, 38, 'Zip the old one')
    button(b, 162, 166, 130, 38, 'Cancel')
    return s, b


def tile_art(s, x, y, w, h, kind):
    s.push(x, y, w, h)
    if kind == 'moon':
        s.rect(x, y, w, h, '20264A')
        for a, b in ((8, 9), (20, 30), (70, 14), (60, 40), (34, 8), (80, 34)):
            s.dot(x + a * w // 90, y + b * h // 90, 'paper')
        s.circle(x + w // 2, y + h * 4 // 5 + 8, w // 2, 'C9C9C2', '8E8E88')
        s.circle(x + w // 3, y + h * 3 // 4, w // 12, 'AEAEA6')
        s.rect(x + w // 2, y + h // 3, 10, 14, 'gold')
        s.rect(x + w // 2 + 2, y + h // 3 + 3, 6, 4, 'ink')
    elif kind == 'kart':
        s.rect(x, y, w, h, '8CC4EC')
        s.rect(x, y + h // 2, w, h, '6FB36B')
        s.poly([(x + w // 2 - 4, y + h // 2), (x + w // 2 + 4, y + h // 2), (x + w, y + h), (x, y + h)], '5A5C64')
        s.rect(x + w // 2 - 11, y + h * 2 // 3, 22, 10, 'coral')
        s.rect(x + w // 2 - 14, y + h * 2 // 3 + 6, 5, 8, 'ink')
        s.rect(x + w // 2 + 9, y + h * 2 // 3 + 6, 5, 8, 'ink')
        s.circle(x + w // 2, y + h * 2 // 3 - 3, 4, 'gold', 'ink')
    elif kind == 'vox':
        s.rect(x, y, w, h, '9CC7EE')
        for i, hh in enumerate((30, 38, 46, 40, 52, 44, 34)):
            hh = hh * h // 90
            xx = x + i * w // 7
            s.rect(xx, y + h - hh, w // 7 + 1, hh, '8A623E')
            s.rect(xx, y + h - hh, w // 7 + 1, 6, '5FA653')
        s.rect(x + w // 5, y + h // 5, 14, 14, 'gold')
    elif kind == 'gba':
        s.rect(x, y, w, h, '5B4B8A')
        s.rbox(x + w // 2 - 20, y + h // 2 - 14, 40, 28, 'silver', r=2)
        s.text(x + w // 2, y + h // 2 - 3, 'TR', 'ink', True, align='c')
    s.pop()


@screen('arcade', 'Arcade', 'Big tiles on the top screen, everything about the game and its Play button on the bottom one. Every console gets a shelf, and only the ones you have games for show up.')
def s6():
    s = top()
    s.rect(0, 0, 400, 240, 'paper')
    menubar(s, 'Arcade', ('File', 'View', 'Special'))
    for i, t in enumerate(('All', '3DS', 'DS', 'GBA', 'NES', 'Game Boy', 'More')):
        a, w = i * 400 // 7, 400 // 7 + 1
        on = i == 0
        s.rect(a, 18, w, 18, 'hi' if on else 'bar')
        s.text(a + w // 2, 24, t, 'hiink' if on else 'ink', on, align='c')
        if i:
            s.rect(a, 18, 1, 18, 'ink')
    s.rect(0, 36, 400, 1, 'ink')
    for x, y, w, k in ((-46, 72, 76, 'gba'), (44, 72, 76, 'kart'), (142, 52, 116, 'moon'), (280, 72, 76, 'vox'), (370, 72, 76, 'gba')):
        big = w > 100
        if big:
            s.rect(x - 5, y - 5, w + 10, w + 10, 'gold')
            s.frame(x - 5, y - 5, w + 10, w + 10)
        s.rect(x - 1, y - 1, w + 2, w + 2, 'ink')
        tile_art(s, x, y, w, w, k)
    s.text(200, 182, 'Moon Miner', bold=True, sc=2, align='c')
    s.text(200, 204, 'DS    played 14 times    last on Sunday', 'dim', align='c')
    s.rect(0, 222, 400, 1, 'silver2')
    s.text(8, 228, '41 games', 'dim')
    s.text(392, 228, 'D-pad: pick    A: play', 'dim', align='r')
    b = deck('App')
    actions(b, [('Favourite', ''), ('Shortcut', ''), ('Options', ''), ('Refresh', '')])
    b.rbox(4, 61, 312, 88, 'paper', r=4)
    tile_art(b, 12, 69, 72, 72, 'moon')
    b.frame(11, 68, 74, 74)
    b.text(96, 70, 'Moon Miner', bold=True)
    for i, (k, v) in enumerate((('Plays in', 'DS mode, via TWiLight Menu++'), ('Save', '8 KB, changed Sunday'), ('File', 'roms/nds/moon.nds'), ('Speed', 'Normal'))):
        b.text(96, 86 + i * 14, k, 'dim')
        b.text(140, 86 + i * 14, v, w=168)
    button(b, 4, 154, 312, 36, 'Play', 'gold', sc=2)
    dock(b, ('Arcade',), 'Arcade')
    return s, b


def film(s, x, y, w, h):
    """A made-up cartoon frame: an owl over night hills."""
    s.push(x, y, w, h)
    for j in range(h):
        k = j / h
        s.rect(x, y + j, w, 1, (int(24 + 70 * k), int(32 + 50 * k), int(78 + 52 * k)))
    for i in range(46):
        s.dot(x + (i * 97 + 31) % w, y + (i * 53 + 11) % (h * 3 // 5), 'F4F1E8')
    s.circle(x + w * 3 // 4, y + h // 4, h // 9, 'F7E6A8')
    for i in range(w):
        a = int(h * .68 + h * .06 * math.sin(i / w * 14) + h * .03 * math.sin(i / w * 37))
        b = int(h * .82 + h * .05 * math.sin(i / w * 10 + 2))
        s.rect(x + i, y + a, 1, h - a, '2B3A5E')
        s.rect(x + i, y + b, 1, h - b, '18213C')
    u = h / 240
    cx, cy = x + int(w * .38), y + int(h * .44)
    r = lambda a, b, c, d, col: s.rect(cx + int(a * u), cy + int(b * u), max(1, int(c * u)), max(1, int(d * u)), col)
    s.poly([(cx - int(64 * u), cy - int(22 * u)), (cx - int(12 * u), cy - int(6 * u)), (cx - int(12 * u), cy + int(16 * u)), (cx - int(44 * u), cy + int(6 * u))], 'A87438')
    s.poly([(cx + int(64 * u), cy - int(22 * u)), (cx + int(12 * u), cy - int(6 * u)), (cx + int(12 * u), cy + int(16 * u)), (cx + int(44 * u), cy + int(6 * u))], 'A87438')
    r(-16, -16, 32, 40, 'C98F4A')
    r(-10, 2, 20, 20, 'EAD3A0')
    r(-14, -12, 12, 12, 'FFFFFF')
    r(2, -12, 12, 12, 'FFFFFF')
    r(-9, -8, 5, 6, '1F2024')
    r(5, -8, 5, 6, '1F2024')
    r(-3, -1, 6, 6, 'F5C518')
    r(-16, -22, 6, 7, 'C98F4A')
    r(10, -22, 6, 7, 'C98F4A')
    s.pop()


@screen('nes', 'Arcade: a built-in console', 'NES and Game Boy games run inside the desktop, so leaving one brings you straight back. Bigger consoles start an emulator of their own. This game is made up.')
def s19():
    s = top()
    s.rect(0, 0, 400, 240, '000000')
    X = 72
    s.rect(X, 0, 256, 240, '3C6CFC')
    for cx, cy in ((24, 40), (132, 56), (204, 32)):
        s.rect(X + cx + 8, cy, 24, 8, 'FCFCFC')
        s.rect(X + cx, cy + 8, 40, 8, 'FCFCFC')
    for i in range(16):
        if i not in (9, 10):
            s.rect(X + i * 16, 200, 16, 40, 'C84C0C')
            s.rect(X + i * 16, 200, 16, 4, '00A800')
            s.rect(X + i * 16 + 15, 204, 1, 36, '7C2800')
            s.rect(X + i * 16, 219, 16, 1, '7C2800')
    for i in (4, 5, 6, 12, 13):
        y = 136 if i < 8 else 152
        s.rect(X + i * 16, y, 16, 16, 'FC9838')
        s.frame(X + i * 16, y, 16, 16, '7C2800')
    for i in (4, 5):
        s.rect(X + i * 16 + 5, 118, 6, 10, 'FCD800')
    owl8 = ['.a....a.', 'aaaaaaaa', 'awwaawwa', 'awkaawka', 'aaayyaaa', 'aabbbbaa', '.abbbba.', '..y..y..']
    look = {'a': '7C4400', 'w': 'FCFCFC', 'k': '000000', 'y': 'FCD800', 'b': 'FCD8A8'}
    s.art(X + 97, 120, owl8, look, 2)
    s.art(X + 200, 190, ['.cccccc.', 'cccccccc', 'cwkccwkc', 'cccccccc', 'c.c..c.c'], {'c': 'D82800', 'w': 'FCFCFC', 'k': '000000'}, 2)
    s.text(X + 16, 16, 'SCORE 004200', 'FCFCFC', True)
    s.text(X + 240, 16, 'NIGHT 1-2', 'FCFCFC', True, align='r')
    b = Screen(BOT_W, BOT_H)
    b.rect(0, 0, 320, 240, '26282E')
    b.text(14, 12, 'Owl Run', 'FFFFFF', True)
    b.text(306, 12, 'NES    82%   11:52 PM', 'BDBDB6', align='r')
    for i in range(3):
        x = 14 + i * 99
        b.rbox(x, 30, 94, 76, 'paper', r=4)
        if i < 2:
            b.rect(x + 11, 38, 72, 42, '3C6CFC')
            b.rect(x + 11, 72, 72, 8, 'C84C0C')
            b.art(x + 38 - i * 14, 64, owl8, look)
        b.text(x + 47, 88, ('Today, 11:40', 'Sunday', 'Empty')[i], 'ink' if i < 2 else 'dim', align='c')
    b.text(160, 113, 'Tap a picture to go back to that moment', 'BDBDB6', align='c')
    button(b, 14, 128, 143, 34, 'Keep this moment', 'gold')
    button(b, 163, 128, 143, 34, 'Screen: real size')
    button(b, 14, 168, 143, 34, 'Buttons')
    button(b, 163, 168, 143, 34, 'Back to Arcade')
    b.text(160, 214, 'The game saves by itself when you stop or shut the lid', 'BDBDB6', align='c')
    return s, b


def paused_desk(star=False):
    s = top(wall='hills')
    menubar(s, 'Desktop', ('File', 'View', 'Special'), paused='Kart Hills')
    icons.trash(s, 356, 184)
    label(s, 368, 211, 'Trash')
    icons.files(s, 20, 30)
    label(s, 32, 57, 'Drives')
    icons.theater(s, 20, 76)
    label(s, 32, 103, 'Theater')
    note_window(s, 92, 40, 204, 128, 'Kart Hills:\n- shortcut is behind the barn\n- red car is best on ice\n- ask for the last cup', caret=True, star=star, title='karts.txt')
    return s


@screen('home', 'HOME, in the middle of a game', 'The goal: HOME opens this desktop while the game waits behind it. The gold sign on top and the card below both take you back. Until our desktop has the HOME Menu\'s place, HOME still opens Nintendo\'s.')
def s20():
    s = paused_desk()
    pointer(s, 262, 9)
    b = deck('App')
    b.rbox(4, 29, 312, 120, 'paper', r=4)
    tile_art(b, 14, 40, 98, 98, 'kart')
    b.frame(13, 39, 100, 100)
    b.text(124, 42, 'Kart Hills', bold=True, sc=2)
    b.text(124, 64, 'Paused 2 minutes ago', 'dim')
    for i, (k, v) in enumerate((('Kind', '3DS game'), ('Played', '1 h 10 min today'), ('Battery', '82%'))):
        b.text(124, 84 + i * 15, k, 'dim')
        b.text(170, 84 + i * 15, v)
    button(b, 4, 154, 206, 36, 'Back to the game', 'gold', sc=1)
    button(b, 214, 154, 102, 36, 'Close game')
    dock(b, ('Notebook',), None)
    return s, b


@screen('onegame', 'One big thing at a time', 'A film, a built-in console and the adventure are programs of their own, and the 3DS runs one at a time. So with a game paused, the desktop asks before it closes that game.')
def s21():
    s = paused_desk()
    pointer(s, 34, 92)
    b = deck('App')
    b.shade(0, TAB_H, BOT_W, BOT_H - TAB_H, 'silver2')
    b.rbox(19, 47, 288, 172, 'shadow', None, 4)
    b.rbox(16, 43, 288, 172, 'paper', r=4)
    tile_art(b, 30, 57, 48, 48, 'kart')
    b.frame(29, 56, 50, 50)
    b.text(90, 59, 'Close Kart Hills first?', bold=True)
    b.para(90, 76, 'A film and a game can\'t both be open. What you did since the last save in the game would be lost.', 200)
    button(b, 28, 122, 264, 38, 'Back to the game, to save', 'gold')
    button(b, 28, 166, 130, 38, 'Close it and play', 'bad')
    button(b, 162, 166, 130, 38, 'Cancel')
    return s, b


def badge(s, x, y, t):
    s.rect(x, y, s.tw(t, True) + 6, 11, 'ink')
    s.text(x + 3, y + 2, t, 'gold', True)


@screen('theater', 'Theater: choosing', 'A season, a film and a 3D film, all on the card. A folder becomes a show, and Theater remembers which episode you are on.')
def s7():
    s = top()
    s.rect(0, 0, 400, 240, '26282E')
    menubar(s, 'Theater', ('File', 'View', 'Special'))
    s.text(14, 28, 'Keep watching', 'F4F1E8', True)
    s.frame(10, 40, 188, 110, 'gold')
    s.frame(11, 41, 186, 108, 'gold')
    s.rect(12, 42, 184, 106, 'ink')
    film(s, 13, 43, 182, 104)
    s.rect(13, 143, 182, 4, '4A4D57')
    s.rect(13, 143, 107, 4, 'gold')
    s.text(210, 42, 'Night Owls', 'FFFFFF', True, 2)
    s.text(210, 64, 'Season 1, episode 8', 'F4F1E8', True)
    s.para(210, 80, '"The one with the spare key". 9 minutes left, then episode 9 by itself.', 176, 'D3D3CC', 13)
    s.text(210, 136, 'A: carry on    X: all episodes', 'gold')
    s.text(14, 159, 'On the card', 'F4F1E8', True)
    for i, (n, c, m, t) in enumerate((('Night Owls', '2B3A5E', '7 of 24 seen', ''), ('The Long Glide', 'C9703A', '1 h 41 min', ''), ('Paper Planets', '8A4F7D', '1 h 28 min', '3D'), ('Home videos', 'F5C518', '12 videos', ''))):
        x = 14 + i * 95
        if i == 0 or n == 'Home videos':
            for k in (6, 3):
                s.rect(x + k, 172 - k // 3 * 2 + 4, 86 - 2 * k, 4, c if k == 3 else 'BDBDB6')
        s.rbox(x, 176, 86, 38, c, 'F4F1E8', r=2)
        if t:
            badge(s, x + 64, 179, t)
        if n == 'Home videos':
            s.text(x + 43, 191, '12', 'ink', True, align='c')
        else:
            s.poly([(x + 38, 187), (x + 38, 203), (x + 50, 195)], 'FBFBF8')
        s.text(x, 218, n, 'FFFFFF', True, w=90)
        s.text(x, 229, m, 'BDBDB6')
    b = deck('App')
    actions(b, [('Info', ''), ('From start', ''), ('Mark seen', ''), ('Trash', '')])
    b.rbox(4, 61, 312, 88, 'paper', r=4)
    for i, (n, d, on) in enumerate((('7   The one with the ladder', 'seen', 0), ('8   The one with the spare key', '9 min left', 1), ('9   The one at the lake', '22 min', 0), ('10   The one with two cakes', '22 min', 0), ('11   The one where it snows', '23 min', 0))):
        y = 63 + i * 17
        if on:
            b.rect(5, y, 302, 17, 'hi')
        icons.mini(b, 12, y + 3, 'video')
        b.text(30, y + 5, n, 'hiink' if on else 'dim' if d == 'seen' else 'ink', bool(on))
        b.text(298, y + 5, d, 'hiink' if on else 'dim', align='r')
    scrollbar(b, 306, 62, 86, 22, 22)
    button(b, 4, 154, 312, 36, 'Carry on', 'gold', sc=2)
    dock(b, ('Theater',), 'Theater')
    return s, b


@screen('playing', 'Theater: playing', 'The video fills the whole top screen. The controls live on the bottom one, with a 3D switch for films that have it, and it goes dark after a few seconds to save the battery.')
def s8():
    s = top()
    film(s, 0, 0, 400, 240)
    t = 'Who flies with me tonight?'
    w = s.tw(t, True) + 14
    s.rect(200 - w // 2, 214, w, 15, 'ink')
    s.text(200, 218, t, 'FFFFFF', True, align='c')
    b = Screen(BOT_W, BOT_H)
    b.rect(0, 0, 320, 240, '26282E')
    b.text(14, 14, 'Night Owls, episode 8', 'FFFFFF', True)
    b.text(306, 14, '82%   11:52 PM', 'BDBDB6', align='r')
    b.text(14, 44, '12:58', 'FFFFFF', sc=2)
    b.text(306, 44, '-9:02', 'BDBDB6', sc=2, align='r')
    b.rbox(14, 68, 292, 14, '4A4D57', 'F4F1E8', r=2)
    b.rect(16, 70, 170, 10, 'gold')
    b.rbox(180, 62, 13, 26, 'paper', r=3)
    for x, wd, k in ((14, 52, 'back'), (72, 52, 'b10'), (130, 60, 'pause'), (196, 52, 'f10'), (254, 52, 'next')):
        b.rbox(x, 104, wd, 52, 'gold' if k == 'pause' else 'paper', r=4)
        m = x + wd // 2
        if k == 'pause':
            b.rect(m - 9, 118, 6, 24, 'ink')
            b.rect(m + 3, 118, 6, 24, 'ink')
        elif k == 'b10':
            b.text(m, 123, '-10', sc=2, align='c')
        elif k == 'f10':
            b.text(m, 123, '+10', sc=2, align='c')
        else:
            d = 1 if k == 'next' else -1
            for o in (-9, 1):
                b.poly([(m + o * d, 120), (m + o * d, 140), (m + (o + 10) * d, 130)] if d > 0 else [(m - o, 120), (m - o - 10, 130), (m - o, 140)], 'ink')
    for i, (t, on) in enumerate((('3D', 0), ('Fill', 0), ('Captions', 1), ('Sleep timer', 0))):
        b.rbox(14 + i * 74, 170, 70, 26, 'hi' if on else '4A4D57', 'F4F1E8', r=3)
        b.text(49 + i * 74, 180, t, 'FFFFFF', align='c')
    b.text(160, 214, 'A: pause    left, right: 10 seconds    B: back to the shelf', 'BDBDB6', align='c')
    return s, b


def chat(s, x, y, w, rows, face='idle'):
    for who, t in rows:
        lines = s.wrap(t, w - 74)
        bw = max(s.tw(l) for l in lines) + 14
        bh = len(lines) * 11 + 8
        if who == 'me':
            s.rbox(x + w - bw - 6, y, bw, bh, 'hi', r=3)
            for i, l in enumerate(lines):
                s.text(x + w - bw + 1, y + 5 + i * 11, l, 'hiink')
        else:
            icons.poppol(s, x + 5, y + 1, face)
            s.rbox(x + 34, y, bw, bh, 'paper', r=3)
            for i, l in enumerate(lines):
                s.text(x + 41, y + 5 + i * 11, l)
        y += bh + 5
    return y


@screen('poppol', 'PopPol: a talk that remembers', 'He keeps track of what "them" and "that" mean, works across apps, and asks before he changes anything. Yes and No are on the bottom screen.')
def s9():
    s = top()
    menubar(s, 'PopPol', ('File', 'Edit', 'View', 'Special'))
    files_window(s, 4, 23, 236, 190, False, 'Documents')
    ix, iy, iw, ih = window(s, 96, 28, 296, 206, 'PopPol')
    s.rect(ix, iy, iw, ih, 'side')
    s.push(ix, iy, iw, ih)
    chat(s, ix, iy + 6, iw, [('me', 'find my notes about the XL'), ('pp', 'I found three in Documents: XL ideas.txt, XL parts.txt and xl-video.txt. The newest is XL ideas.txt, from today.'),
                             ('me', 'zip them'), ('pp', 'I will make XL notes.zip in Documents with those three, 6 KB. The notes stay where they are. Shall I?')], 'happy')
    s.pop()
    grip(s, 96, 28, 296, 206)
    b = deck('PopPol')
    icons.poppol(b, 14, 34, 'happy', 2)
    b.rbox(74, 34, 238, 48, 'paper', r=4)
    b.text(84, 42, 'Make XL notes.zip?', bold=True)
    b.text(84, 56, '3 notes, 6 KB, in Documents.', 'dim')
    b.text(84, 68, 'You can undo this.', 'dim')
    button(b, 8, 92, 150, 44, 'Yes', 'gold', sc=2)
    button(b, 162, 92, 150, 44, 'No', '', sc=2)
    b.text(8, 148, 'Or say something else:', 'dim')
    for i, t in enumerate(('Send it to the DSi after', 'Only the newest one', 'Tell me a story', 'Play the adventure')):
        button(b, 8 + (i % 2) * 154, 160 + (i // 2) * 27, 150, 23, t)
    field(b, 8, 215, 246, 21, 'Ask PopPol...', dim=True)
    button(b, 258, 215, 54, 21, 'Ask', 'gold')
    return s, b


@screen('weblook', 'PopPol: looking something up', 'When you ask him to search, he shows a short answer and always says which page it came from. Tap the page to open it in Web.')
def s10():
    s = top()
    menubar(s, 'PopPol', ('File', 'Edit', 'View', 'Special'))
    ix, iy, iw, ih = window(s, 40, 26, 320, 206, 'PopPol')
    s.rect(ix, iy, iw, ih, 'side')
    s.push(ix, iy, iw, ih)
    y = chat(s, ix, iy + 6, iw, [('me', 'look up how far an owl can turn its head'), ('pp', 'About 270 degrees each way is the number most pages give. They have 14 neck bones, twice as many as us.')])
    s.rbox(ix + 34, y, 240, 34, 'paper', r=3)
    icons.mini(s, ix + 42, y + 11, 'page')
    s.text(ix + 60, y + 7, 'Owl', bold=True)
    s.text(ix + 60, y + 20, 'en.wikipedia.org', 'hi')
    s.text(ix + 266, y + 14, '1 of 3', 'dim', align='r')
    y = chat(s, ix, y + 40, iw, [('me', 'is that more than an eagle')])
    icons.poppol(s, ix + 5, y + 1, 'think')
    s.rbox(ix + 34, y, 76, 19, 'paper', r=3)
    s.text(ix + 41, y + 6, 'Looking...', 'dim')
    s.pop()
    s.round_off(40, 26, 320, 206)
    b = deck('PopPol')
    icons.poppol(b, 14, 34, 'think', 2)
    b.rbox(74, 34, 238, 48, 'paper', r=4)
    b.text(84, 42, 'Searching the web', bold=True)
    b.text(84, 56, 'owl or eagle, head turning', 'dim')
    b.text(84, 68, 'This goes out over Wi-Fi.', 'dim')
    for i, (t, h, on) in enumerate((('Owl', 'en.wikipedia.org', 1), ('How owls turn their heads', 'a science news page', 0), ('Ask for more pages', '', 0))):
        y = 92 + i * 32
        b.rbox(8, y, 304, 29, 'paper', r=3)
        b.text(18, y + (5 if h else 11), t, bold=bool(h))
        if h:
            b.text(18, y + 17, h, 'hi')
            b.text(300, y + 11, 'Open', 'dim', align='r')
    button(b, 8, 190, 304, 21, 'Stop', 'bad')
    field(b, 8, 215, 246, 21, 'Ask PopPol...', dim=True)
    button(b, 258, 215, 54, 21, 'Ask', 'off')
    return s, b


@screen('adventure', 'PopPol adventure', 'The game keeps the facts: map, health, dice, things you carry. PopPol tells it. Lands and creatures come from Voxel X; the pictures are made on the PC.')
def s11():
    s = Screen(400, 240)
    for j in range(132):
        k = j / 132
        s.rect(0, j, 400, 1, (int(38 + 120 * k), int(20 + 34 * k), int(30 + 4 * k)))
    for i in range(400):
        a = int(62 + 13 * math.sin(i / 23) + 9 * math.sin(i / 9 + 1) + 6 * math.sin(i / 51))
        s.rect(i, a, 1, 132 - a, '3A2128')
        b = int(92 + 7 * math.sin(i / 31 + 2) + 4 * math.sin(i / 11))
        s.rect(i, b, 1, 132 - b, '25151B')
    s.poly([(70, 132), (150, 104), (270, 104), (340, 132)], 'E8642C')
    s.poly([(104, 132), (168, 109), (252, 109), (306, 132)], 'F5B23A')
    for a, b_, w in ((130, 118, 26), (220, 113, 18), (180, 125, 40)):
        s.rect(a, b_, w, 2, 'FFE08A')
    for i in range(40):
        s.rect((i * 71 + 13) % 400, (i * 37 + 5) % 96, 1, 2, 'F5B23A')
    # a hooded ghost
    s.poly([(176, 104), (184, 62), (200, 46), (216, 62), (224, 104)], 'D9DDE6')
    s.poly([(188, 78), (192, 62), (200, 56), (208, 62), (212, 78)], '14161C')
    s.rect(194, 68, 4, 4, 'F5C518')
    s.rect(203, 68, 4, 4, 'F5C518')
    for i in range(176, 224, 8):
        s.poly([(i, 104), (i + 4, 112), (i + 8, 104)], 'D9DDE6')
    s.rect(0, 132, 400, 108, 'paper')
    s.rect(0, 132, 400, 1, 'ink')
    icons.poppol(s, 10, 144, 'happy', 2)
    s.text(70, 142, 'The Ashlands, day 3', 'dim')
    s.para(70, 156, 'A Ghost drifts up out of the heat and stops between you and the bridge. It has not seen your sword yet. Somewhere behind it, a bell rings twice.', 318, lh=13)
    s.rect(0, 212, 400, 28, 'deck')
    s.rect(0, 212, 400, 1, 'ink')
    for i in range(10):
        s.rect(10 + i * 9, 222, 7, 8, 'coral' if i < 7 else 'silver2')
    s.text(110, 223, 'Health 7 of 10')
    s.text(392, 223, 'Iron sword    2 torches    the bell key', align='r')
    b = deck('PopPol')
    b.text(8, 31, 'What do you do?', bold=True)
    for i, (t, d) in enumerate((('Sneak past it', 'Quick: 9 or more on two dice'), ('Talk to it', 'You know its name'), ('Draw the iron sword', 'Strong: 7 or more'))):
        y = 44 + i * 40
        b.rbox(4, y, 312, 37, 'paper', r=4)
        b.rbox(10, y + 8, 21, 21, 'gold', r=3)
        b.text(21, y + 15, 'XYA'[i], bold=True, align='c')
        b.text(40, y + 9, t, bold=True)
        b.text(40, y + 22, d, 'dim')
        if i != 1:
            for k in range(2):
                dx = 262 + k * 24
                b.rbox(dx, y + 8, 21, 21, 'paper', r=3)
                b.text(dx + 11, y + 15, '?', 'dim', True, align='c')
    field(b, 4, 168, 250, 26, 'Or type what you do...', dim=True)
    button(b, 258, 168, 58, 26, 'Say', 'gold')
    for i, t in enumerate(('Bag', 'Map', 'Story so far', 'Save')):
        button(b, 4 + i * 79, 204, 75, 30, t)
    return s, b


@screen('code', 'Code', 'A small Lua editor that can run what you write. Errors say which line, and PopPol can explain the common ones.')
def s12():
    s = top()
    menubar(s, 'Code', ('File', 'Edit', 'Run', 'View', 'Special'))
    ix, iy, iw, ih = window(s, 4, 22, 262, 212, 'dice.lua')
    s.rect(ix, iy, 24, ih, 'side')
    s.rect(ix + 24, iy, 1, ih, 'silver2')
    K, S, N, C = 'A03A8C', '2F7D4F', 'C0562A', '7A7C84'
    code = [[('-- roll until you get a double', C)], [], [('local', K), (' rolls = ', 'ink'), ('0', N)], [('repeat', K)],
            [('  a = math.random(', 'ink'), ('6', N), (')', 'ink')], [('  b = math.random(', 'ink'), ('6', N), (')', 'ink')],
            [('  rolls = rolls + ', 'ink'), ('1', N)], [('  print(a, b)', 'ink')], [('until', K), (' a == b', 'ink')], [],
            [('print(', 'ink'), ('"rolls: "', S), (' .. rolls)', 'ink')], [('owl.beep()', 'ink')]]
    for i, ln in enumerate(code):
        y = iy + 7 + i * 15
        if i == 8:
            s.rect(ix + 25, y - 4, iw - 25, 15, 'FFF3BF')
        s.text(ix + 19, y, str(i + 1), 'dim', align='r')
        x = ix + 32
        for t, c in ln:
            x = s.text(x, y, t, c)
        if i == 8:
            s.rect(x + 1, y - 2, 1, 11, 'hi')
    grip(s, 4, 22, 262, 212)
    ix, iy, iw, ih = window(s, 250, 60, 144, 158, 'Output', False)
    s.rect(ix, iy, iw, ih, '26282E')
    for i, t in enumerate(('> run dice.lua', '3   5', '1   6', '4   2', '2   2', 'rolls: 4', '', 'Done in 0.01 s')):
        s.text(ix + 7, iy + 8 + i * 14, t, 'gold' if i in (0, 7) else 'F4F1E8')
    s.round_off(250, 60, 144, 158)
    b = deck('Keys')
    keyboard(b, ['Esc', 'Tab', 'Ctrl', '←', '↑', '↓', '→', 'Run'])
    return s, b


@screen('web', 'Web', 'Your own list of sites that work well, with pictures and real headings. Secure sites open straight from the 3DS, with no go-between.')
def s13():
    s = top()
    menubar(s, 'Web', ('File', 'Edit', 'View', 'Special'))
    ix, iy, iw, ih = window(s, 0, 18, 400, 222, 'Good places', full=True)
    s.rect(ix, iy, iw, 20, 'bar')
    s.rect(ix, iy + 20, iw, 1, 'silver2')
    field(s, ix + 4, iy + 2, iw - 66, 16, 'Search, or type an address', dim=True)
    button(s, ix + iw - 58, iy + 2, 54, 16, 'Go', 'main')
    cols = (('Read', [('Wikipedia', 'Look anything up'), ('NPR text', 'News without the clutter'), ('68k News', 'Headlines for old computers')]),
            ('Look up', [('Weather', 'wttr.in for your town'), ('FrogFind', 'Search that suits small screens'), ('Wiby', 'Small, old-style sites')]),
            ('Yours', [('Ostie Works', 'Your own site'), ('Voxel X', 'Notes and news'), ('Add a place', 'Keep the page you are on')]))
    for c, (h, items) in enumerate(cols):
        x = ix + 8 + c * 129
        s.text(x, iy + 31, h, bold=True)
        s.rect(x, iy + 42, 120, 1, 'ink')
        for i, (t, d) in enumerate(items):
            y = iy + 49 + i * 45
            on = c == 0 and i == 0
            s.rbox(x, y, 120, 40, 'E4EDF7' if on else 'paper', 'hi' if on else 'silver2', r=2)
            s.text(x + 8, y + 7, t, 'hi', True)
            for k, l in enumerate(s.wrap(d, 106)[:2]):
                s.text(x + 8, y + 19 + k * 10, l, 'dim')
    s.text(ix + 8, iy + ih - 12, 'Pages that need a modern browser will say so instead of half loading.', 'dim')
    pointer(s, 96, 108)
    b = deck('App')
    actions(b, [('Back', ''), ('Good places', ''), ('Keep', ''), ('Bigger text', ''), ('Open', 'main')])
    panel(b, hint='D-pad: next link    R + Circle Pad: scroll', title='Wikipedia', lines=[('Goes to', 'en.wikipedia.org'), ('Works', 'very well here, with pictures'), ('Last time', 'yesterday, the page about owls'), ('Secure', 'yes, straight from the 3DS')])
    dock(b, ('Web', 'Drives'), 'Web')
    return s, b


@screen('link', 'Link: the DSi next door', 'DSi Desktop already has File Transfer. Link finds it on your Wi-Fi and shows its card beside this one, so sending a file is one drag.')
def s14():
    s = top()
    menubar(s, 'Link', ('File', 'Edit', 'View', 'Special'))
    ix, iy, iw, ih = window(s, 12, 26, 376, 206, 'Link')
    half = iw // 2
    for k, (x, n, sub, items, pick) in enumerate((
            (ix, 'This 3DS', 'SD Card ▶ Documents', [('page', 'XL ideas.txt', '2 KB'), ('page', 'trip.txt', '1 KB'), ('folder', 'XL notes', ''), ('picture', 'owl.png', '31 KB')], 1),
            (ix + half, 'My DSi', 'SD Card ▶ Documents', [('page', 'note1.txt', '1 KB'), ('page', 'shopping.txt', '1 KB'), ('page', 'songs.txt', '3 KB')], -1))):
        s.rect(x, iy, half, 30, 'bar')
        s.rect(x, iy + 30, half, 1, 'silver2')
        (icons.files if k == 0 else icons.link)(s, x + 5, iy + 3)
        s.text(x + 35, iy + 6, n, bold=True)
        s.text(x + 35, iy + 18, sub, 'dim')
        for i, (kd, t, z) in enumerate(items):
            y = iy + 35 + i * 17
            if i == pick:
                s.rect(x, y, half - 1, 17, 'hi')
            icons.mini(s, x + 7, y + 3, kd)
            s.text(x + 24, y + 5, t, 'hiink' if i == pick else 'ink')
            s.text(x + half - 10, y + 5, z, 'hiink' if i == pick else 'dim', align='r')
    s.rect(ix + half - 1, iy, 1, ih - 34, 'ink')
    s.rect(ix, iy + ih - 34, iw, 34, 'bar')
    s.rect(ix, iy + ih - 34, iw, 1, 'ink')
    s.text(ix + 8, iy + ih - 27, 'Sending trip.txt to the DSi')
    s.text(ix + iw - 10, iy + ih - 27, '640 of 1,024 bytes', 'dim', align='r')
    s.rbox(ix + 8, iy + ih - 15, iw - 18, 9, 'paper', r=1)
    s.rect(ix + 9, iy + ih - 14, (iw - 20) * 5 // 8, 7, 'mint')
    s.round_off(12, 26, 376, 206)
    icons.mini(s, 290, 140, 'page')
    pointer(s, 297, 147)
    b = deck('App')
    actions(b, [('Back', ''), ('New folder', ''), ('Send →', 'main'), ('← Get', ''), ('Stop', 'bad')])
    panel(b, y=61, h=74, title='trip.txt', lines=[('Goes to', 'Documents on My DSi'), ('Or', 'drag any file to the other side')])
    b.rbox(4, 139, 312, 51, 'FFF3BF', r=4)
    icons.link(b, 14, 152)
    b.text(50, 146, 'Bring things over', bold=True)
    b.para(50, 159, "Copy the DSi's notes, pinned Spaces and what PopPol knows about you. Nothing is removed there.", 258, lh=10)
    dock(b, ('Drives',), None)
    return s, b


def settings_window(s, on):
    menubar(s, 'Settings')
    ix, iy, iw, ih = window(s, 30, 28, 340, 202, 'Settings')
    for i, t in enumerate(('Look', 'Sound', '3D and pointer', 'Buttons', 'PopPol', 'Starting up', 'Card', 'About')):
        y = iy + i * 21
        s.rect(ix, y, 86, 21, 'hi' if t == on else 'side')
        s.text(ix + 7, y + 7, t, 'hiink' if t == on else 'ink', t == on, w=78)
    s.rect(ix, iy + 168, 86, ih - 168, 'side')
    s.rect(ix + 86, iy, 1, ih, 'ink')
    return ix + 96, iy


def choices(s, x, y, w, items, on):
    """One of a few: the chosen one is filled, and it has a mark too."""
    k = w // len(items)
    for i, t in enumerate(items):
        button(s, x + i * k, y, k - 3, 20, t, 'main' if t == on else '')


@screen('settings', 'Settings: the look', "One place for the look, the sound, PopPol and the way the desktop starts. Wi-Fi stays in the 3DS's own settings, which already do it well.")
def s15():
    s = top()
    x, iy = settings_window(s, 'Look')
    s.text(x, iy + 9, 'Theme', bold=True)
    for i, (n, cs) in enumerate((('Classic', ('5B7894', 'F5C518', '2D5F9A')), ('Ostie Works', ('47556A', 'FACC15', '1E293B')), ('Night', ('1B1E27', 'F5C518', '7FB2E5')), ('Mono', ('BDBDB6', 'FBFBF8', '1F2024')))):
        xx = x + i * 59
        s.rbox(xx, iy + 21, 54, 34, cs[0], r=2)
        s.rect(xx + 3, iy + 22, 48, 5, 'bar')
        s.rect(xx + 12, iy + 32, 28, 17, 'paper')
        s.rect(xx + 12, iy + 32, 28, 4, cs[2])
        s.rect(xx + 34, iy + 43, 4, 4, cs[1])
        if i == 0:
            s.frame(xx - 2, iy + 19, 58, 38, 'gold')
            s.frame(xx - 1, iy + 20, 56, 36, 'gold')
        s.text(xx + 27, iy + 61, n, align='c')
    s.text(x, iy + 84, 'Wallpaper', bold=True)
    button(s, x + 84, iy + 78, 148, 20, 'Plain')
    s.text(x, iy + 110, 'Pointer', bold=True)
    button(s, x + 84, iy + 104, 148, 20, 'Classic')
    s.text(x, iy + 136, 'Window buttons', bold=True)
    button(s, x + 84, iy + 130, 148, 20, 'Traffic lights')
    s.para(x, iy + 162, 'Changes show right away and are kept on the card.', 226, 'dim')
    s.round_off(30, 28, 340, 202)
    pointer(s, 190, 66)
    b = deck('App')
    actions(b, [('Undo', ''), ('Back to normal', ''), ('Done', 'main')])
    panel(b, hint=HINT, title='Classic', lines=[('Colours', 'blue desk, cream windows'), ('Made for', 'the desktop you liked first'), ('Also', 'Ostie Works, Night and Mono')])
    dock(b, (), None)
    return s, b


@screen('depth', 'Settings: 3D and pointer', 'What you picked on TEST 1 is the normal: the Circle Pad moves the pointer, and depth 1 with the slider all the way up. The other choices stay here, and the touch pad is one of them.')
def s17():
    s = top()
    x, iy = settings_window(s, '3D and pointer')
    s.text(x, iy + 9, '3D depth, with the slider all the way up', bold=True)
    choices(s, x, iy + 20, 232, ('Off', '1', '2', '3', '4', '5', '6'), '1')
    s.text(x, iy + 53, 'What comes forward')
    button(s, x + 104, iy + 46, 128, 20, 'Front window, pointer')
    s.rect(x, iy + 75, 229, 1, 'silver2')
    s.text(x, iy + 84, 'Move the pointer with', bold=True)
    choices(s, x, iy + 95, 232, ('Circle Pad', 'Touch pad', 'Both'), 'Circle Pad')
    s.text(x, iy + 128, 'Circle Pad speed')
    choices(s, x + 104, iy + 121, 131, ('1', '2', '3', '4'), '2')
    s.text(x, iy + 153, 'Touch pad speed', 'dim')
    choices(s, x + 104, iy + 146, 131, ('1', '2', '3', '4'), '2')
    s.round_off(30, 28, 340, 202)
    pointer(s, 184, 76)
    b = deck('App')
    actions(b, [('Undo', ''), ('Back to normal', ''), ('Done', 'main')])
    b.rbox(4, 61, 312, 129, 'paper', r=4)
    b.text(14, 72, 'Try it here', bold=True)
    for k, (dx, t) in enumerate(((0, 'Behind'), (64, 'In front'))):
        b.rbox(16 + dx, 90 + k * 12, 92, 58, 'paper', r=b.WINDOW)
        b.rect(17 + dx, 103 + k * 12, 90, 1, 'ink')
        b.text(62 + dx, 94 + k * 12, t, align='c', bold=bool(k))
    b.para(190, 88, 'Depth 1 lifts the front window one dot for each eye. Small text stays easy to read.', 114, 'dim', 12)
    b.rect(10, 170, 300, 1, 'silver')
    b.text(160, 176, 'Slider down: everything is flat, and the battery lasts longer', 'dim', align='c')
    dock(b, (), None)
    return s, b


@screen('card', 'Settings: what fits on the card', 'Your season, two films and a pile of games on a 64 GB card, with more than half of it still free. The sums are in the Theater part of DESIGN.')
def s18():
    s = top()
    x, iy = settings_window(s, 'Card')
    s.text(x, iy + 9, 'SD Card, 64 GB', bold=True)
    s.text(x + 229, iy + 9, '33.9 GB free', align='r')
    parts = (('3DS games', 16.0, 'coral'), ('DS and older games', 4.5, 'gold'), ('Shows, 24 episodes', 3.2, 'hi'), ('Films, 2 flat and 1 in 3D', 2.1, '8A4F7D'), ('Everything else', 2.8, 'mint'))
    s.rect(x, iy + 22, 229, 22, 'ink')
    s.rect(x + 1, iy + 23, 227, 20, 'paper')
    at = 0
    for _, g, c in parts:
        a, z = round(at * 227 / 62.5), round((at + g) * 227 / 62.5)
        s.rect(x + 1 + a, iy + 23, z - a - 1, 20, c)
        s.rect(x + z, iy + 23, 1, 20, 'ink')
        at += g
    for i, (t, g, c) in enumerate(parts):
        y = iy + 54 + i * 18
        s.rect(x, y, 9, 9, 'ink')
        s.rect(x + 1, y + 1, 7, 7, c)
        s.text(x + 16, y + 1, t)
        s.text(x + 229, y + 1, f'{g:.1f} GB', 'dim', align='r')
    button(s, x, iy + 150, 112, 22, 'Show the biggest')
    button(s, x + 117, iy + 150, 112, 22, 'Empty the Trash')
    s.round_off(30, 28, 340, 202)
    pointer(s, 300, 92)
    b = deck('App')
    actions(b, [('Undo', ''), ('Back to normal', ''), ('Done', 'main')])
    panel(b, hint=HINT, title='Shows', art=film_thumb(), lines=[('Night Owls', '24 episodes, 3.2 GB'), ('One', 'about 131 MB'), ('Smaller', 'would be 77 MB'), ('Lives in', 'Videos')])
    dock(b, ('Theater',), None)
    return s, b


@screen('ostie', 'The Ostie Works look', 'The same desktop in the Ostie Works colours that DSi Desktop 1.2 has. Every theme is one short list of colours.')
def s16():
    return desk_scene('ostie')
