// SPDX-License-Identifier: MIT
//
// The bottom screen: one deck with four tabs that are always in the same place.
// Questions and the list of open windows lie on top of it.
#include "desk.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int tab = TAB_APP;
static Pic *p_deck;
static int d_deck = 1;
static Spots spots;

enum { ID_TAB = 1, ID_BTN = 10, ID_DOCK = 20, ID_SPACE = 30, ID_PAGE = 50, ID_KEY = 100, ID_ASK = 200, ID_WIN = 220, ID_SHUT = 230, ID_SIDE = 240, ID_ALL, ID_DONE, ID_PAD };

void deck_dirty(void) { d_deck = 1; }
int deck_begin(void) { if (!p_deck) p_deck = pic_new(BOT_W, BOT_H); d_deck = 1; return p_deck != NULL; }
void deck_forget(void) { pic_free(p_deck); p_deck = NULL; }

// -------------------------------------------------------------------- pieces
void button(int x, int y, int w, int h, const char *s, int kind, int id)
{
    const int down = pressed(id) && kind != BT_OFF;
    const u16 fill = down ? SILVER2 : kind == BT_MAIN ? HI : kind == BT_GOLD ? GOLD : kind == BT_BAD ? CORAL : kind == BT_KEY ? SILVER : kind == BT_OFF ? DECK : PAPER;
    const u16 ink = down ? INK : kind == BT_MAIN ? HIINK : kind == BT_GOLD || kind == BT_BAD ? ongold() : kind == BT_OFF ? DIM : INK;
    rbox(x, y, w, h, fill, INK, BY_SIZE);
    if (!down && (kind == BT_PLAIN || kind == BT_KEY)) rect(x + 3, y + h - 2, w - 6, 1, SILVER2);
    text_in(x + w / 2, y + (h - 7) / 2, s, ink, T_MID | (kind == BT_MAIN || kind == BT_GOLD ? T_BOLD : 0), w - 4);
    if (id && kind != BT_OFF) spot(x, y, w, h, id);
}

void choices(int x, int y, int w, const char *const *items, int n, int on, int id)
{
    const int k = w / n;
    for (int i = 0; i < n; i++) button(x + i * k, y, k - 3, 20, items[i], i == on ? BT_MAIN : BT_PLAIN, id + i);
}

void scrollbar(int x, int y, int h, int at, int shown, int all)
{
    rect(x, y, 9, h, SIDE);
    rect(x, y, 1, h, SILVER2);
    if (all <= shown) return;
    const int size = imax(14, (h - 4) * shown / all);
    rbox(x + 2, y + 2 + (h - 4 - size) * imin(at, all - shown) / (all - shown), 6, size, SILVER, INK, SQUARE);
}

// ------------------------------------------------- Spaces: pinned, then most used
static struct { u16 used; u8 pinned; } space[32];
static int page_at;

void spaces_used(const App *a)
{
    for (int i = 0; i < napps && i < 32; i++) if (apps[i] == a && space[i].used < 60000) space[i].used++;
    settings_changed();
}

static int order_of[32], order_n;      // worked out at the start and when you pin: nothing moves under your finger

static int sort_now(int *out)
{
    int n = 0;
    for (int i = 0; i < napps && i < 32; i++) if (!apps[i]->hidden) out[n++] = i;
    for (int i = 1; i < n; i++)         // pinned first, then by use; otherwise they stay in their own order
        for (int k = i; k; k--) {
            const int a = out[k - 1], b = out[k];
            if (space[b].pinned * 100000 + space[b].used <= space[a].pinned * 100000 + space[a].used) break;
            out[k - 1] = b;
            out[k] = a;
        }
    return n;
}

static int spaces_sorted(int *out)
{
    if (!order_n) order_n = sort_now(order_of);
    memcpy(out, order_of, order_n * sizeof *out);
    return order_n;
}

// "Notebook:12p Settings:3", so a later version with other apps still understands it
int spaces_line(char *out, int room)
{
    int n = 0;
    out[0] = 0;
    for (int i = 0; i < napps && i < 32; i++)
        if (space[i].used || space[i].pinned) n += snprintf(out + n, imax(0, room - n), "%s:%d%s;", apps[i]->title, space[i].used, space[i].pinned ? "p" : "");
    return n < room;
}

void spaces_load(const char *s)
{
    order_n = 0;
    while (*s) {
        const char *c = strchr(s, ':'), *e = strchr(s, ';');
        if (!c || !e || c > e) return;
        for (int i = 0; i < napps && i < 32; i++)
            if (strlen(apps[i]->title) == (size_t)(c - s) && !strncmp(apps[i]->title, s, c - s)) {
                space[i].used = clamp(atoi(c + 1), 0, 60000);
                space[i].pinned = e[-1] == 'p';
            }
        s = e + 1;
    }
}

static int is_open(const App *a) { for (int i = 0; i < nwins; i++) if (order[i]->app == a) return 1; return 0; }

// ------------------------------------------------------------------ the tabs
static void draw_tabs(void)
{
    static const char *const names[4] = { "Keys", "App", "Spaces", "PopPol" };
    for (int i = 0; i < 4; i++) {
        const int on = i == tab;
        rect(i * 80, 0, 80, TAB_H - 1, on ? HI : pressed(ID_TAB + i) ? SILVER : BAR);
        if (i) rect(i * 80, 0, 1, TAB_H, INK);
        text(i * 80 + 40, 8, names[i], on ? HIINK : INK, T_MID | (on ? T_BOLD : 0));
        spot(i * 80, 0, 80, TAB_H, ID_TAB + i);
    }
    rect(0, TAB_H - 1, BOT_W, 1, INK);
}

static void draw_dock(void)
{
    const int y = 194;
    rect(0, y, BOT_W, BOT_H - y, RGB(0x26282E));
    rect(0, y, BOT_W, 1, INK);
    int s[32], n = imin(6, spaces_sorted(s));
    for (int i = 0; i < n; i++) {
        const App *a = apps[s[i]];
        const int mid = (i * 2 + 1) * BOT_W / 12, in_front = front() && front()->app == a;
        if (in_front || pressed(ID_DOCK + i)) rbox(mid - 24, y + 3, 48, 41, RGB(0x444854), 0, BY_SIZE);
        icon(a->icon, mid - 12, y + 5);
        text_in(mid, y + 32, a->title, RGB(0xF4F1E8), T_MID, 52);
        if (is_open(a)) rect(mid - 3, y + 42, 6, 2, GOLD);
        spot(mid - 26, y, 52, BOT_H - y, ID_DOCK + i);
    }
}

static const char HINT[] = "Circle Pad: move    A: click    Y: options";

static void draw_app(void)
{
    Win *w = front();
    const App *a = w ? w->app : NULL;
    const int n = a ? a->nbuttons : 0, wd = n ? (BOT_W - 8 - 4 * (n - 1)) / n : 0;
    cur = w;
    for (int i = 0; i < n; i++) {
        const Args g = { w->me, NULL, 0 };
        const int ok = !a->buttons[i].act->can || a->buttons[i].act->can(&g);
        button(4 + i * (wd + 4), 29, wd, 28, a->buttons[i].label, ok ? a->buttons[i].kind : BT_OFF, ID_BTN + i);
    }
    const int y = n ? 61 : 29, h = 190 - y;
    rbox(4, y, BOT_W - 8, h, PAPER, INK, BY_SIZE);
    if (set.move != MOVE_PAD) {                     // the touch pad, when it is switched on
        for (int j = y + 12; j < y + h - 8; j += 12) for (int i = 16; i < BOT_W - 12; i += 12) dot(i, j, SILVER);
        text(BOT_W / 2, y + h - 14, "Slide here to move the pointer, tap to click", DIM, T_MID);
        spot(4, y, BOT_W - 8, h, ID_PAD);
    } else if (a && a->draw_deck) {
        cv_origin(5, y + 1);
        Area old = cv_clip(0, 0, BOT_W - 10, h - 2);
        a->draw_deck(w->me, (Area){ 0, 0, BOT_W - 10, h - 2 });
        cv_unclip(old);
        cv_origin(-5, -y - 1);
    } else {
        About b = { .hint = HINT };
        if (a && a->about) a->about(w->me, &b);
        else if (a) snprintf(b.title, sizeof b.title, "%s", w->title);
        else {
            snprintf(b.title, sizeof b.title, "3DS Desktop");
            static const char *const l[][2] = { { "Open", "tap something below, or twice on an icon" }, { "X", "the next window. Hold it for all of them" },
                { "SELECT", "Keys or App. Hold it for PopPol" }, { "L + R", "a picture of both screens" }, { "START", "leave, restart or switch off" } };
            for (b.lines = 0; b.lines < 5; b.lines++) { b.line[b.lines].what = l[b.lines][0]; strcpy(b.line[b.lines].is, l[b.lines][1]); }
        }
        text(14, y + 12, b.title, INK, T_BOLD);
        for (int i = 0; i < b.lines; i++) {
            text(14, y + 30 + i * 15, b.line[i].what, DIM, 0);
            const int x = b.line[i].what[0] ? 68 : 14;
            text_in(x, y + 30 + i * 15, b.line[i].is, INK, 0, BOT_W - 14 - x);
        }
        if (b.hint && h > 120) {
            rect(10, y + h - 20, BOT_W - 20, 1, SILVER);
            text(BOT_W / 2, y + h - 14, b.hint, DIM, T_MID);
        }
    }
    cur = NULL;
    draw_dock();
}

// -------------------------------------------------------------- the keyboard
static int shift, page123;              // shift: 1 = the next letter, 2 = until pressed again
static const char *const rows_abc[3] = { "qwertyuiop", "asdfghjkl", "zxcvbnm" };
static const char *const rows_123[3] = { "1234567890", "-/:;()&@\"", "!?'#%+=" };
static const char *const rows_more[3] = { "[]{}<>^*_|", "\\~`$-/:;=", "!?'#%+&" };
static struct { int id, key; } keymap[60];
static int keys_n;

static void key_spot(int x, int y, int w, int h, int key)
{
    const int id = ID_KEY + keys_n;
    keymap[keys_n].id = id;
    keymap[keys_n++].key = key;
    spot(x, y, w, h, id);
}

static void key_row(const char *k, int x0, int y, int h)        // the keys are 31.5 dots apart
{
    for (int i = 0; k[i]; i++) {
        const int x = x0 + (i * 63 + 1) / 2, down = pressed(ID_KEY + keys_n);
        const char c = shift && !page123 && k[i] >= 'a' ? k[i] - 32 : k[i];
        const char s[2] = { c, 0 };
        rbox(x, y, 28, h - 3, down ? GOLD : PAPER, INK, BY_SIZE);
        if (!down) rect(x + 3, y + h - 5, 22, 1, SILVER2);
        text(x + 15, y + 14, s, down ? ongold() : INK, T_MID | T_BIG);
        key_spot(x, y, 31, h, (u8)c);
    }
}

static void wide_key(int x, int y, int w, int h, const char *s, int kind, int key)
{
    const int id = ID_KEY + keys_n;
    button(x, y, w, h - 3, s, kind, 0);
    if (pressed(id)) { rbox(x, y, w, h - 3, SILVER2, INK, BY_SIZE); text(x + w / 2, y + (h - 10) / 2, s, INK, T_MID); }
    key_spot(x, y, w + 3, h, key);
}

enum { KEY_SHIFT = 0x200, KEY_PAGE };

static void draw_keys(void)
{
    const Win *w = front();
    keys_n = 0;
    const int n = w ? w->app->nkeys : 0;
    for (int i = 0; i < n; i++) {
        const int x = 4 + i * 315 / n;
        wide_key(x, 28, 315 / n - 3, 28, w->app->keys[i].label, BT_KEY, w->app->keys[i].key);
    }
    if (!n) text(BOT_W / 2, 37, w ? "This window doesn't take typing" : "Open something to type in", DIM, T_MID);
    const int y = 57, h = 45;
    const char *const *r = page123 == 2 ? rows_more : page123 ? rows_123 : rows_abc;
    key_row(r[0], 4, y, h);
    key_row(r[1], 20, y + h, h);
    wide_key(4, y + 2 * h, 44, h, page123 == 2 ? "123" : page123 ? "More" : "Shift", shift && !page123 ? BT_MAIN : BT_KEY, KEY_SHIFT);
    key_row(r[2], 51, y + 2 * h, h);
    wide_key(272, y + 2 * h, 44, h, "Del", BT_BAD, K_BACK);
    wide_key(4, y + 3 * h, 44, h, page123 ? "abc" : "?123", BT_KEY, KEY_PAGE);
    key_row(",", 51, y + 3 * h, h);
    wide_key(82, y + 3 * h, 125, h, "space", BT_PLAIN, ' ');
    key_row(".", 210, y + 3 * h, h);
    wide_key(241, y + 3 * h, 75, h, "Enter", BT_GOLD, K_ENTER);
}

void key_send(int key)
{
    Win *w = front();
    if (key == KEY_SHIFT) {
        if (page123) page123 = page123 == 1 ? 2 : 1;
        else shift = (shift + 1) % 3;
    } else if (key == KEY_PAGE) page123 = !page123;
    else {
        if (w && w->app->nkeys) { Event e = { .kind = E_KEY, .key = key }; win_event(w, &e); }
        if (shift == 1 && key < 256) shift = 0;
    }
    d_deck = 1;
}

// -------------------------------------------------------------- the other tabs
static void draw_spaces(void)
{
    int s[32], n = spaces_sorted(s);
    text(8, 30, "Pinned first, then most used", DIM, 0);
    text(BOT_W - 8, 30, n > 12 ? "Tap here for more" : "Hold a tile to pin it", DIM, T_RIGHT);
    if (n > 12) spot(160, TAB_H, 160, 18, ID_PAGE);
    if (page_at * 12 >= n) page_at = 0;
    for (int i = 0; i < 12 && page_at * 12 + i < n; i++) {
        const int at = s[page_at * 12 + i], x = 4 + i % 4 * 79, y = 42 + i / 4 * 65;
        rbox(x, y, 75, 61, pressed(ID_SPACE + i) ? SILVER : PAPER, INK, BY_SIZE);
        icon(apps[at]->icon, x + 26, y + 10);
        text_in(x + 38, y + 45, apps[at]->title, INK, T_MID, 70);
        if (space[at].pinned) { circle(x + 67, y + 7, 3, CORAL, INK); rect(x + 67, y + 11, 1, 4, INK); }
        spot(x, y, 78, 64, ID_SPACE + i);
    }
}

static void draw_poppol(void)
{
    rbox(4, 29, BOT_W - 8, 206, PAPER, INK, BY_SIZE);
    icon_big(IC_POPPOL, 124, 52, 3);
    text(BOT_W / 2, 142, "PopPol moves in later", INK, T_MID | T_BOLD);
    text(BOT_W / 2, 160, "This is his place, so nothing has to move then.", DIM, T_MID);
}

// ------------------------------------------------- questions, lists, open windows
static struct {
    int on, n, list, icon, at;
    const char *title, *words, *label[4];
    char name[8][40];
    Answer then;
    void *arg;
} q;
static int win_list;

int asking(void) { return q.on; }

void ask(int ic, const char *t, const char *words, const char *const *b, int n, Answer then, void *arg)
{
    memset(&q, 0, sizeof q);
    q.on = 1;
    q.icon = ic;
    q.title = t;
    q.words = words;
    for (q.n = 0; q.n < n && q.n < 3; q.n++) q.label[q.n] = b[q.n];
    q.label[q.n++] = "Cancel";
    q.then = then;
    q.arg = arg;
    d_deck = 1;
    menu_shut();
    sound(SND_TICK);
}

void ask_list(const char *t, const char (*names)[40], int n, Answer then, void *arg)
{
    memset(&q, 0, sizeof q);
    q.on = q.list = 1;
    q.title = t;
    for (q.n = 0; q.n < n && q.n < 8; q.n++) memcpy(q.name[q.n], names[q.n], 40);
    q.then = then;
    q.arg = arg;
    d_deck = 1;
    menu_shut();
    sound(SND_TICK);
}

static void answer(int which)
{
    const Answer then = q.then;
    void *arg = q.arg;
    if (!q.list && which == q.n - 1) which = -1;
    q.on = 0;
    d_deck = 1;
    if (then) then(which, arg);
}

static void ring(int x, int y, int w, int h) { frame(x - 2, y - 2, w + 4, h + 4, HI); frame(x - 3, y - 3, w + 6, h + 6, HI); }

static void draw_question(void)
{
    shade(0, TAB_H, BOT_W, BOT_H - TAB_H, SILVER2);
    spots.n = 0;                        // nothing under it can be pressed
    const int top = q.list ? 29 : 43, h = q.list ? 206 : 172;
    rbox(19, top + 4, 288, h, SHADOW, 0, BY_SIZE);
    rbox(16, top, 288, h, PAPER, INK, BY_SIZE);
    if (q.list) {
        text(28, top + 11, q.title, INK, T_BOLD);
        for (int i = 0; i < q.n; i++) {
            const int y = top + 26 + i * 18, on = i == q.at;
            if (on) rect(24, y, 272, 17, HI);
            text_in(32, y + 5, q.name[i], on ? HIINK : INK, 0, 256);
            spot(24, y, 272, 18, ID_ASK + i);
        }
        button(214, top + h - 27, 82, 22, "Cancel", BT_PLAIN, ID_ASK + 9);
        return;
    }
    icon(q.icon, 30, 56);
    text(66, 57, q.title, INK, T_BOLD);
    para(66, 74, q.words, 224, INK, 0, 12);
    for (int i = 0; i < q.n; i++) {     // the first is wide and gold; the others share the row under it
        const int rest = q.n - 1, k = 264 / rest;
        const Area a = i ? (Area){ 28 + (i - 1) * k, 166, k - 4 + (i == rest ? 4 : 0), 38 } : (Area){ 28, 122, 264, 38 };
        button(a.x, a.y, a.w, a.h, q.label[i], i ? BT_PLAIN : BT_GOLD, ID_ASK + i);
        if (i == q.at) ring(a.x, a.y, a.w, a.h);
    }
}

void deck_windows(int on) { win_list = on && nwins; d_deck = 1; }
int deck_windows_on(void) { return win_list; }

static void draw_windows(void)
{
    text(BOT_W / 2, 33, "Open windows", INK, T_MID | T_BOLD);
    for (int i = 0; i < nwins; i++) {
        const Win *w = order[nwins - 1 - i];
        const int x = 4 + i % 4 * 79, y = 48 + i / 4 * 74, on = !i;
        rbox(x, y, 75, 70, on ? GOLD : pressed(ID_WIN + i) ? SILVER : PAPER, INK, BY_SIZE);
        icon(w->app->icon, x + 26, y + 8);
        const u16 c = on ? ongold() : INK;
        text_in(x + 38, y + 39, w->app->title, c, T_MID | T_BOLD, 70);
        text_in(x + 38, y + 52, strcmp(w->title, w->app->title) ? w->title : "", on ? c : DIM, T_MID, 70);
        text(x + 65, y + 5, "×", on ? c : DIM, 0);
        spot(x, y, 78, 73, ID_WIN + i);
        spot(x + 55, y, 23, 20, ID_SHUT + i);
    }
    button(4, 202, 102, 32, "Side by side", nwins > 1 ? BT_PLAIN : BT_OFF, ID_SIDE);
    button(109, 202, 102, 32, "Close all", BT_PLAIN, ID_ALL);
    button(214, 202, 102, 32, "Done", BT_MAIN, ID_DONE);
}

static void draw_deck(void)
{
    spots.n = 0;
    spots_now = &spots;
    rect(0, 0, BOT_W, BOT_H, DECK);
    draw_tabs();
    if (win_list && nwins) draw_windows();
    else if (tab == TAB_KEYS) draw_keys();
    else if (tab == TAB_APP) draw_app();
    else if (tab == TAB_SPACES) draw_spaces();
    else draw_poppol();
    if (q.on) draw_question();
    spots_now = NULL;
}

int deck_draw(void)
{
    if (!d_deck) return 1;
    int stride;
    u16 *px = pic_board(p_deck, &stride);
    if (!px) return 0;
    d_deck = 0;
    cv_begin(px, stride, BOT_W, BOT_H);
    draw_deck();
    pic_put(p_deck, BOT_W, BOT_H);
    return 1;
}

int deck_scene(Sprite *s)
{
    s[0] = (Sprite){ p_deck, 0, 0, BOT_W, BOT_H, 0, 0, 0, 0 };
    return 1;
}

// ------------------------------------------------------------------- pressing
static int key_of(int id) { for (int i = 0; i < keys_n; i++) if (keymap[i].id == id) return keymap[i].key; return 0; }

static void chosen(int id)              // let go of, still on it
{
    int s[32];
    if (q.on) {
        if (id == ID_ASK + 9) answer(-1);
        else if (id >= ID_ASK && id < ID_ASK + q.n) answer(id - ID_ASK);
        return;
    }
    if (id >= ID_TAB && id < ID_TAB + 4) { tab = id - ID_TAB; win_list = 0; }
    else if (id >= ID_BTN && id < ID_BTN + 8) {
        Win *w = front();
        if (!w || id - ID_BTN >= w->app->nbuttons) return;
        const Args a = { w->me, NULL, 0 };
        cur = w;
        w->app->buttons[id - ID_BTN].act->run(&a);
        if (cur == w && w->app) w->dirty = 1;
        cur = NULL;
    } else if (id >= ID_DOCK && id < ID_DOCK + 6) {
        if (id - ID_DOCK >= spaces_sorted(s)) return;
        const App *a = apps[s[id - ID_DOCK]];
        for (int i = nwins; i--;)       // open already: its front window comes forward, or the next one of that kind
            if (order[i]->app == a && (i < nwins - 1 || a->one)) { win_raise(order[i]); d_deck = 1; return; }
        app_open(a, NULL);
    } else if (id >= ID_SPACE && id < ID_SPACE + 12) {
        const int k = page_at * 12 + id - ID_SPACE;
        if (k < spaces_sorted(s)) app_open(apps[s[k]], NULL);
    } else if (id == ID_PAGE) page_at++;
    else if (id >= ID_WIN && id < ID_WIN + WINS) { if (id - ID_WIN < nwins) win_raise(order[nwins - 1 - (id - ID_WIN)]); win_list = 0; }
    else if (id >= ID_SHUT && id < ID_SHUT + WINS) { if (id - ID_SHUT < nwins) win_ask_shut(order[nwins - 1 - (id - ID_SHUT)]); if (!nwins) win_list = 0; }
    else if (id == ID_SIDE) { side_by_side(); win_list = 0; }
    else if (id == ID_ALL) { win_list = 0; close_all(); }
    else if (id == ID_DONE) win_list = 0;
    d_deck = 1;
}

void deck_touch(const Input *in, int was)
{
    static u32 since, again;
    static int held_done, lx, ly, moved;
    if (in->touch && !was) {
        spots.hot = spots_at(&spots, in->tx, in->ty);
        since = again = now;
        held_done = moved = 0;
        d_deck |= spots.hot != 0;
        const int k = spots.hot >= ID_KEY && spots.hot < ID_ASK ? key_of(spots.hot) : 0;
        if (k) { key_send(k); again = now + 420; held_done = 1; }      // keys answer when they go down
    } else if (in->touch) {
        if (spots.hot == ID_PAD) {
            const float k = (const float[]){ .75f, 1.5f, 2.25f, 3.f }[set.touch_speed];
            ptr_x += (in->tx - lx) * k;
            ptr_y += (in->ty - ly) * k;
            moved += abs(in->tx - lx) + abs(in->ty - ly);
        } else if (spots.hot) {
            const int k = spots.hot >= ID_KEY && spots.hot < ID_ASK ? key_of(spots.hot) : 0;
            if (k >= K_LEFT && k <= K_DOWN) { if ((s32)(now - again) >= 0) { key_send(k); again = now + 60; } }
            else if (k == K_BACK || k == ' ') { if ((s32)(now - again) >= 0) { key_send(k); again = now + 70; } }
            else if (!k && spots_at(&spots, in->tx, in->ty) != spots.hot) { spots.hot = 0; d_deck = 1; }    // slid off: nothing happens
            else if (!held_done && spots.hot >= ID_SPACE && spots.hot < ID_SPACE + 12 && now - since > 500) {
                int s[32];
                const int at = page_at * 12 + spots.hot - ID_SPACE;
                if (at < spaces_sorted(s)) { space[s[at]].pinned ^= 1; order_n = 0; settings_changed(); sound(SND_TICK); }
                held_done = 1;
                spots.hot = 0;
                d_deck = 1;
            }
        }
    } else if (was && spots.hot) {
        const int id = spots.hot;
        spots.hot = 0;
        d_deck = 1;
        if (id == ID_PAD) {
            if (moved < 4 && now - since < 250) tap_click();
        } else if (!held_done) chosen(id);
    }
    lx = in->tx;
    ly = in->ty;
}

// Buttons, while something lies on top: the D-pad picks, A takes it, B goes back.
int deck_button(u32 down)
{
    if (!q.on) {
        if (win_list && (down & (B_B | B_START))) { win_list = 0; d_deck = 1; return 1; }
        return 0;
    }
    if (down & B_B) { answer(-1); return 1; }
    if (down & B_A) { answer(q.at); return 1; }
    const int step = (down & (B_DOWN | B_RIGHT) ? 1 : 0) - (down & (B_UP | B_LEFT) ? 1 : 0);
    if (step) { q.at = (q.at + step + q.n) % q.n; d_deck = 1; }
    return 1;
}
