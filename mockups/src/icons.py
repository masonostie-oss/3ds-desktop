"""24x24 icons: one dark outline, flat colour, one lighter edge. s is the
screen, x y the top left corner. Small ones (16 wide) are at the end."""


def files(s, x, y):
    s.rbox(x + 2, y + 2, 20, 20, 'gold', r=2)
    s.rect(x + 3, y + 11, 18, 1, 'ink')
    for j in (5, 14):
        s.rbox(x + 7, y + j, 10, 4, 'paper', r=1)
    s.rect(x + 4, y + 3, 16, 1, 'FFE88A')


def notebook(s, x, y):
    s.rbox(x + 4, y + 1, 17, 22, 'paper', r=2)
    s.rect(x + 5, y + 2, 3, 20, 'hi')
    for j in (3, 8, 13, 18):
        s.rect(x + 2, y + j + 1, 4, 2, 'ink')
    for j, w in ((6, 9), (10, 9), (14, 9), (18, 5)):
        s.rect(x + 10, y + j, w, 1, 'dim')


def theater(s, x, y):
    s.rbox(x + 1, y + 7, 22, 15, '33363F', r=1)
    s.poly([(x + 9, y + 10), (x + 9, y + 19), (x + 16, y + 15)], 'gold')
    s.rect(x + 1, y + 2, 22, 5, 'ink')
    for i in range(2, 21, 6):
        s.poly([(x + i, y + 6), (x + i + 2, y + 3), (x + i + 5, y + 3), (x + i + 3, y + 6)], 'paper')


def arcade(s, x, y):
    s.rbox(x + 1, y + 6, 22, 13, 'silver', r=4)
    s.rect(x + 5, y + 11, 6, 2, 'ink')
    s.rect(x + 7, y + 9, 2, 6, 'ink')
    s.rect(x + 15, y + 12, 2, 2, 'coral')
    s.rect(x + 18, y + 10, 2, 2, 'hi')
    s.rect(x + 2, y + 18, 5, 3, 'ink')
    s.rect(x + 17, y + 18, 5, 3, 'ink')
    s.rect(x + 3, y + 17, 3, 3, 'silver')
    s.rect(x + 18, y + 17, 3, 3, 'silver')


def code(s, x, y):
    s.rbox(x + 1, y + 3, 22, 18, '26282E', r=2)
    s.rect(x + 2, y + 4, 20, 3, 'silver')
    s.rect(x + 1, y + 7, 22, 1, 'ink')
    for i in range(3):
        s.dot(x + 5 + i, y + 10 + i, 'mint')
        s.dot(x + 6 + i, y + 10 + i, 'mint')
        s.dot(x + 5 + i, y + 16 - i - 1, 'mint')
        s.dot(x + 6 + i, y + 16 - i - 1, 'mint')
    s.rect(x + 11, y + 16, 7, 1, 'FBFBF8')


def web(s, x, y):
    s.circle(x + 12, y + 12, 10, '7FB2E5', 'ink')
    for (a, b, w, h) in ((6, 6, 6, 4), (5, 10, 4, 3), (13, 5, 5, 3), (12, 10, 7, 5), (14, 15, 4, 3), (7, 15, 4, 4)):
        s.rect(x + a, y + b, w, h, 'mint')


def poppol(s, x, y, face='idle', sc=1, light='gold'):
    k = sc
    s.rect(x + 11 * k, y, 2 * k, 3 * k, 'ink')
    s.rect(x + 10 * k, y - 1 * k, 4 * k, 2 * k, 'ink')
    s.rect(x + 1 * k, y + 3 * k, 22 * k, 20 * k, 'ink')
    s.rect(x + 2 * k, y + 4 * k, 20 * k, 18 * k, light)
    s.rect(x + 4 * k, y + 7 * k, 16 * k, 7 * k, 'ink')
    e = 'FBFBF8'
    if face == 'happy':
        for ex in (6, 13):
            for i, j in ((0, 2), (1, 1), (2, 0), (3, 1), (4, 2)):
                s.rect(x + (ex + i) * k, y + (9 + j) * k, k, k, e)
    elif face == 'think':
        s.rect(x + 7 * k, y + 8 * k, 3 * k, 2 * k, e)
        s.rect(x + 14 * k, y + 8 * k, 3 * k, 2 * k, e)
        s.rect(x + 11 * k, y + 12 * k, 2 * k, k, e)
    else:
        s.rect(x + 7 * k, y + 9 * k, 3 * k, 3 * k, e)
        s.rect(x + 14 * k, y + 9 * k, 3 * k, 3 * k, e)
    for i in range(3):
        s.rect(x + (8 + i * 3) * k, y + 17 * k, 2 * k, 3 * k, 'ink')


def paint(s, x, y):
    s.circle(x + 11, y + 13, 9, 'E8D2A8', 'ink')
    for a, b, c in ((6, 9, 'coral'), (11, 7, 'gold'), (16, 11, 'hi'), (6, 15, 'mint')):
        s.rect(x + a, y + b, 3, 3, c)
    s.circle(x + 13, y + 17, 2, 'paper', 'ink')
    s.line(x + 14, y + 10, x + 21, y + 2, 'ink', 2)


def listen(s, x, y):
    s.rect(x + 8, y + 3, 12, 4, 'ink')
    s.rect(x + 8, y + 3, 2, 15, 'ink')
    s.rect(x + 18, y + 3, 2, 12, 'ink')
    s.circle(x + 6, y + 18, 3, 'hi', 'ink')
    s.circle(x + 16, y + 15, 3, 'hi', 'ink')


def time(s, x, y):
    s.circle(x + 12, y + 12, 10, 'paper', 'ink')
    s.rect(x + 12, y + 6, 1, 7, 'ink')
    s.rect(x + 12, y + 12, 5, 1, 'coral')
    for a, b in ((12, 3), (12, 20), (3, 12), (20, 12)):
        s.dot(x + a, y + b, 'ink')


def calculator(s, x, y):
    s.rbox(x + 4, y + 1, 16, 22, 'silver', r=2)
    s.rbox(x + 6, y + 3, 12, 5, 'CFE8D2', r=0)
    for j in range(3):
        for i in range(3):
            s.rect(x + 7 + i * 4, y + 11 + j * 4, 2, 2, 'gold' if (i, j) == (2, 2) else 'ink')


def settings(s, x, y):
    for a, b, w, h in ((10, 1, 4, 22), (1, 10, 22, 4)):
        s.rect(x + a, y + b, w, h, 'ink')
    for a, b in ((4, 4), (16, 4), (4, 16), (16, 16)):
        s.rect(x + a, y + b, 4, 4, 'ink')
    s.circle(x + 12, y + 12, 8, 'silver2', 'ink')
    s.circle(x + 12, y + 12, 3, 'gold', 'ink')


def camera(s, x, y):
    s.rbox(x + 1, y + 6, 22, 15, '4A4D57', r=2)
    s.rect(x + 7, y + 3, 9, 4, 'ink')
    s.circle(x + 12, y + 13, 5, '7FB2E5', 'ink')
    s.rect(x + 10, y + 10, 2, 2, 'paper')
    s.rect(x + 18, y + 9, 2, 2, 'gold')


def trash(s, x, y, full=False):
    s.rbox(x + 5, y + 6, 14, 17, 'silver', r=0, rb=2)
    for i in (8, 11, 14):
        s.rect(x + i + 0, y + 9, 1, 11, 'ink')
    s.rbox(x + 3, y + 4, 18, 3, 'silver', r=1)
    s.rect(x + 9, y + 2, 6, 2, 'ink')
    if full:
        s.rect(x + 7, y + 1, 4, 3, 'paper')


def memos(s, x, y):
    s.rbox(x + 8, y + 1, 8, 13, 'coral', r=3)
    for j in (4, 7, 10):
        s.rect(x + 10, y + j, 4, 1, 'ink')
    s.rect(x + 5, y + 10, 1, 5, 'ink')
    s.rect(x + 18, y + 10, 1, 5, 'ink')
    s.rect(x + 6, y + 15, 12, 1, 'ink')
    s.rect(x + 7, y + 16, 10, 1, 'ink')
    s.rect(x + 11, y + 17, 2, 4, 'ink')
    s.rect(x + 7, y + 21, 10, 2, 'ink')


def link(s, x, y):
    """Link: the DSi and the 3DS, side by side."""
    for a, c, w in ((1, 'paper', 9), (13, 'gold', 10)):
        s.rbox(x + a, y + 4, w, 8, c, r=1)
        s.rbox(x + a, y + 12, w, 8, c, r=1)
        s.rect(x + a + 2, y + 6, w - 4, 4, 'hi')
        s.rect(x + a + 2, y + 14, w - 4, 4, '8FC0EE')
    s.rect(x + 10, y + 11, 3, 2, 'coral')


def owlzip(s, x, y):
    s.rbox(x + 2, y + 5, 20, 17, 'gold', r=1)
    s.rect(x + 3, y + 3, 8, 3, 'ink')
    s.rect(x + 4, y + 4, 6, 2, 'gold')
    for j in range(5, 16, 2):
        s.rect(x + (11 if j % 4 == 1 else 13), y + j, 2, 2, 'ink')
    s.rbox(x + 10, y + 15, 6, 5, 'paper', r=1)


def folder(s, x, y, c='gold'):
    s.rect(x + 2, y + 3, 9, 4, 'ink')
    s.rect(x + 3, y + 4, 7, 3, c)
    s.rbox(x + 1, y + 6, 22, 15, c, r=1)
    s.rect(x + 2, y + 7, 20, 1, 'FFE88A' if c == 'gold' else c)


def page(s, x, y, c='paper'):
    s.rbox(x + 4, y + 1, 16, 22, c, r=0)
    s.rect(x + 15, y + 1, 5, 5, 'ink')
    s.poly([(x + 15, y + 1), (x + 20, y + 1), (x + 20, y + 6)], 'desk')
    s.rect(x + 15, y + 2, 1, 4, 'ink')
    for j, w in ((9, 10), (13, 10), (17, 6)):
        s.rect(x + 7, y + j, w, 1, 'dim')


def video(s, x, y, c='8A4F7D'):
    s.rbox(x - 4, y + 2, 32, 20, c, r=1)
    s.rect(x - 3, y + 3, 30, 1, 'ink')
    for i in range(-2, 27, 4):
        s.rect(x + i, y + 4, 2, 1, 'paper')
        s.rect(x + i, y + 19, 2, 1, 'paper')
    s.poly([(x + 9, y + 8), (x + 9, y + 17), (x + 16, y + 12)], 'paper')


def game(s, x, y, c='coral', letters='KG'):
    s.rbox(x + 1, y + 1, 22, 22, 'silver', r=2)
    s.rect(x + 4, y + 4, 16, 12, 'ink')
    s.rect(x + 5, y + 5, 14, 10, c)
    s.text(x + 12, y + 7, letters, 'hiink', True, 1, 'c')
    s.rect(x + 7, y + 19, 10, 1, 'ink')


# 11 wide, for lists and the menu bar
def mini(s, x, y, kind):
    if kind == 'folder':
        s.rect(x, y + 1, 5, 2, 'ink')
        s.rbox(x, y + 2, 11, 8, 'gold', r=0)
    elif kind == 'page':
        s.rbox(x + 1, y, 9, 11, 'paper', r=0)
        for j in (3, 5, 7):
            s.rect(x + 3, y + j, 5, 1, 'dim')
    elif kind == 'video':
        s.rbox(x, y + 1, 11, 9, '33363F', r=0)
        s.poly([(x + 4, y + 3), (x + 4, y + 8), (x + 8, y + 5)], 'gold')
    elif kind == 'picture':
        s.rbox(x, y + 1, 11, 9, '9CC7EE', r=0)
        s.poly([(x + 1, y + 9), (x + 4, y + 5), (x + 7, y + 9)], 'mint')
        s.rect(x + 7, y + 3, 2, 2, 'gold')
    elif kind == 'song':
        s.rect(x + 3, y, 7, 2, 'ink')
        s.rect(x + 3, y, 1, 8, 'ink')
        s.rect(x + 9, y, 1, 7, 'ink')
        s.rect(x + 1, y + 7, 3, 3, 'hi')
        s.rect(x + 7, y + 6, 3, 3, 'hi')
    elif kind == 'trash':
        s.rect(x + 1, y + 1, 9, 2, 'ink')
        s.rect(x + 4, y, 3, 1, 'ink')
        s.frame(x + 2, y + 3, 7, 8)
        s.rect(x + 4, y + 4, 1, 6, 'ink')
        s.rect(x + 6, y + 4, 1, 6, 'ink')
    elif kind == 'game':
        s.rbox(x, y + 2, 11, 7, 'silver', r=2)
        s.rect(x + 2, y + 5, 3, 1, 'ink')
        s.rect(x + 3, y + 4, 1, 3, 'ink')
        s.rect(x + 7, y + 5, 2, 1, 'coral')
