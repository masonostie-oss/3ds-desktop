// SPDX-License-Identifier: MIT
//
// The top screen: the desktop and its icons, the menu bar, open menus, the
// pointer and the note that says what just happened. Each is a picture that is
// drawn again only when it changed; a frame puts them together.
#include "desk.h"
#include "pointers.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

float ptr_x = 200, ptr_y = 120;
int snap_hint;
static Pic *p_desk, *p_bar, *p_menu, *p_ptr, *p_note;
static int d_desk = 2, d_bar = 2, d_menu = 2, d_ptr = 2, d_note = 2;     // 1 = draw again, 2 = never drawn yet
static Status st;

void top_dirty(void) { d_desk |= 1; d_bar |= 1; d_ptr |= 1; d_menu |= 1; d_note |= 1; for (int i = 0; i < nwins; i++) order[i]->dirty = 1; }
void bar_dirty(void) { d_bar |= 1; }
void desk_dirty(void) { d_desk |= 1; }

int top_begin(void)
{
    if (!p_desk) p_desk = pic_new(TOP_W, TOP_H);
    if (!p_bar) p_bar = pic_new(TOP_W, 64);
    if (!p_menu) p_menu = pic_new(256, 256);
    if (!p_ptr) p_ptr = pic_new(64, 64);
    if (!p_note) p_note = pic_new(512, 64);
    d_desk = d_bar = d_menu = d_ptr = d_note = 2;
    for (int i = 0; i < nwins; i++) order[i]->dirty = 1;
    return p_desk && p_bar && p_menu && p_ptr && p_note;
}

void top_forget(void)
{
    Pic **p[] = { &p_desk, &p_bar, &p_menu, &p_ptr, &p_note };
    for (int i = 0; i < COUNT(p); i++) { pic_free(*p[i]); *p[i] = NULL; }
    for (int i = 0; i < nwins; i++) { pic_free(order[i]->pic); order[i]->pic = NULL; order[i]->dw = 0; }
}

// ---------------------------------------------------------------- the desktop
static int picked = -1;                 // the chosen icon
static u32 click_ms;
static int click_on = -1;

static int icons_n(void) { int n = 0; for (int i = 0; i < napps; i++) n += !apps[i]->hidden; return n; }
static const App *icon_app(int k) { for (int i = 0; i < napps; i++) if (!apps[i]->hidden && !k--) return apps[i]; return NULL; }
static Area icon_area(int k) { return (Area){ TOP_W - 66 - k / 4 * 64, 28 + k % 4 * 50, 60, 42 }; }     // down the right side, like a Mac

static void label(int mid, int y, const char *s, int on)
{
    const int w = text_w(s, 0);
    if (on) rect(mid - w / 2 - 3, y - 2, w + 6, 12, HI);
    else
        for (int i = 0; i < 5; i++) text(mid + (const s8[]){ 1, -1, 0, 0, 1 }[i], y + (const s8[]){ 0, 0, 1, -1, 1 }[i], s, SHADOW, T_MID);
    text(mid, y, s, on ? HIINK : RGB(0xFFFFFF), T_MID);
}

static void draw_desk(void)
{
    rect(0, 0, TOP_W, TOP_H, DESK);
    if (set.wall == 1) {                // hills at night
        for (int x = 0; x < TOP_W; x++) {
            const int a = (int)(150 + 14 * sinf(x / 41.f) + 8 * sinf(x / 17.f + 1)), b = (int)(188 + 12 * sinf(x / 53.f + 2) + 5 * sinf(x / 19.f));
            rect(x, a, 1, TOP_H - a, DESK2);
            rect(x, b, 1, TOP_H - b, SHADOW);
        }
        circle(292, 66, 17, GOLD, 0);
        static const s16 star[][2] = { { 40, 40 }, { 92, 62 }, { 150, 34 }, { 214, 58 }, { 250, 38 }, { 326, 44 }, { 70, 96 }, { 190, 92 }, { 236, 112 }, { 320, 104 } };
        for (int i = 0; i < COUNT(star); i++) dot(star[i][0], star[i][1], RGB(0xFBFBF8));
    } else if (set.wall == 2) {         // dots
        for (int y = MENU_H + 5; y < TOP_H; y += 8)
            for (int x = y / 8 % 2 * 4 + 2; x < TOP_W; x += 8) dot(x, y, DESK2), dot(x + 1, y, DESK2);
    } else if (set.wall == 3) {         // squares
        for (int x = 7; x < TOP_W; x += 16) rect(x, 0, 1, TOP_H, DESK2);
        for (int y = 1; y < TOP_H; y += 16) rect(0, y, TOP_W, 1, DESK2);
    }
    for (int k = 0; k < icons_n(); k++) {
        const Area a = icon_area(k);
        icon(icon_app(k)->icon, a.x + 18, a.y + 2);
        label(a.x + 30, a.y + 30, icon_app(k)->title, k == picked);
    }
}

static int icon_at(int x, int y)
{
    for (int k = 0; k < icons_n(); k++) if (inside(icon_area(k), x, y)) return k;
    return -1;
}

int desk_click(int x, int y, int twice)
{
    const int k = icon_at(x, y);
    if (k != picked) { picked = k; d_desk |= 1; }
    (void)twice;
    if (k >= 0 && k == click_on && now - click_ms < 500) { click_on = -1; app_open(icon_app(k), NULL); return 1; }
    click_on = k;
    click_ms = now;
    return k >= 0;
}

// ------------------------------------------------------------------ the menus
static const Item *m_items;
static int m_n, m_x, m_y, m_w, m_h, m_hot = -1, m_bar = -1;     // m_bar: which word of the bar it hangs from
static void *m_me;
static Win *m_win;
static s16 word_x[8], word_w[8];
static int words;

static void do_shot(const Args *a) { (void)a; shot_ask(); }
static void do_list(const Args *a) { (void)a; deck_windows(1); }
static void do_side(const Args *a) { (void)a; side_by_side(); }
static void do_all(const Args *a) { (void)a; close_all(); }
static void do_leave(const Args *a) { (void)a; leave_ask(); }
static void do_settings(const Args *a) { (void)a; app_open(app_named("Settings"), NULL); }
static void do_close(const Args *a) { (void)a; if (front()) win_ask_shut(front()); }
static void do_back(const Args *a) { (void)a; if (front()) win_to_back(front()); }
static void do_fill(const Args *a) { (void)a; if (front()) win_fit(front(), FULL); }
static void do_left(const Args *a) { (void)a; if (front()) win_fit(front(), HALF_LEFT); }
static void do_right(const Args *a) { (void)a; if (front()) win_fit(front(), HALF_RIGHT); }
static void do_open_icon(const Args *a) { (void)a; if (picked >= 0) app_open(icon_app(picked), NULL); }
static int can_win(const Args *a) { (void)a; return nwins > 0; }
static int can_two(const Args *a) { (void)a; return nwins > 1; }

static const Action a_shot = { "screenshot", "take a {picture|screenshot} of the screen", NULL, NULL, do_shot, 0 };
static const Action a_list = { "windows", "show open windows", NULL, can_win, do_list, 0 };
static const Action a_side = { "side by side", "put them side by side", NULL, can_two, do_side, 1 };
static const Action a_all = { "close all", "close {all|everything}", NULL, can_win, do_all, 0 };
static const Action a_leave = { "leave", "switch off | restart | leave", NULL, NULL, do_leave, 0 };
static const Action a_settings = { "settings", "open settings", NULL, NULL, do_settings, 0 };
static const Action a_close = { "close", "close {this|it}", NULL, can_win, do_close, 0 };
static const Action a_back = { "send back", NULL, NULL, can_two, do_back, 1 };
static const Action a_fill = { "fill", "make it {big|bigger|full screen}", NULL, can_win, do_fill, 1 };
static const Action a_left = { "left half", NULL, NULL, can_win, do_left, 1 };
static const Action a_right = { "right half", NULL, NULL, can_win, do_right, 1 };
static const Action a_icon = { "open", NULL, NULL, NULL, do_open_icon, 0 };

static const Item special[] = { { "Screenshot", &a_shot, "L + R" }, { NULL, NULL, NULL }, { "Open windows", &a_list, "hold X" }, { "Side by side", &a_side, NULL },
    { "Close all", &a_all, NULL }, { NULL, NULL, NULL }, { "Settings", &a_settings, NULL }, { "Leave...", &a_leave, "START" } };
static const Item window_menu[] = { { "Close", &a_close, NULL }, { "Send to the back", &a_back, NULL }, { "Fill the screen", &a_fill, NULL }, { NULL, NULL, NULL },
    { "Left half", &a_left, NULL }, { "Right half", &a_right, NULL } };
static const Item icon_menu[] = { { "Open", &a_icon, "A, A" } };
static const Item desk_menu[] = { { "Settings", &a_settings, NULL }, { "Screenshot", &a_shot, "L + R" }, { NULL, NULL, NULL }, { "Leave...", &a_leave, "START" } };

// The words in the bar: the front app's own, then Window and Special.
static const char *word(int i, const Item **items, int *n)
{
    const Win *f = front();
    const int own = f ? f->app->nmenus : 0;
    if (i == 0) { *items = f ? window_menu : desk_menu; *n = f ? COUNT(window_menu) : COUNT(desk_menu); return f ? f->app->title : "Desktop"; }
    if (i <= own) { *items = f->app->menus[i - 1].items; *n = f->app->menus[i - 1].n; return f->app->menus[i - 1].title; }
    if (i == own + 1) { *items = special; *n = COUNT(special); return "Special"; }
    return NULL;
}

static int item_y(int k) { int y = 2; for (int i = 0; i < k; i++) y += m_items[i].label ? 15 : 6; return y; }

static int can(const Item *i)
{
    const Args a = { m_me, NULL, 0 };
    return i->label && i->act && (!i->act->can || i->act->can(&a));
}

void menu_popup(const Item *items, int n, int x, int y, void *me)
{
    m_items = items;
    m_n = n;
    m_me = me;
    m_win = front();
    m_w = 60;
    for (int i = 0; i < n; i++)
        if (items[i].label) m_w = imax(m_w, text_w(items[i].label, 0) + (items[i].hint ? text_w(items[i].hint, 0) + 18 : 0) + 26);
    m_h = item_y(n) + 2;
    m_x = clamp(x, 0, TOP_W - m_w - 3);
    m_y = clamp(y, MENU_H - 1, imax(MENU_H - 1, TOP_H - m_h - 4));
    m_hot = -1;
    m_bar = -1;
    d_menu |= 1;
}

int menu_open(void) { return m_items != NULL; }
void menu_shut(void) { if (m_bar >= 0) d_bar |= 1; m_items = NULL; m_bar = -1; }

static void bar_menu(int i)
{
    const Item *it;
    int n;
    if (!word(i, &it, &n)) return;
    menu_popup(it, n, word_x[i], MENU_H - 1, front() ? front()->me : NULL);
    m_bar = i;
    d_bar |= 1;
}

static int word_at(int x, int y)
{
    if (y >= MENU_H) return -1;
    for (int i = 0; i < words; i++) if (x >= word_x[i] && x < word_x[i] + word_w[i]) return i;
    return x < 22 ? 0 : -1;
}

static int item_at(int x, int y)
{
    if (!m_items || x < m_x || x >= m_x + m_w) return -1;
    for (int i = 0, at = m_y + 2; i < m_n; i++) {
        const int h = m_items[i].label ? 15 : 6;
        if (y >= at && y < at + h) return m_items[i].label ? i : -1;
        at += h;
    }
    return -1;
}

int menu_hover(int x, int y)
{
    if (!m_items) return 0;
    const int w = word_at(x, y);
    if (m_bar >= 0 && w >= 0 && w != m_bar) { bar_menu(w); return 1; }
    const int k = item_at(x, y);
    if (k != m_hot) { m_hot = k; d_menu |= 1; }
    return 1;
}

int menu_click(int x, int y)
{
    const int w = word_at(x, y);
    if (!m_items) {
        if (y >= MENU_H) return 0;
        if (w >= 0) bar_menu(w);
        return 1;
    }
    const int k = item_at(x, y);
    if (k >= 0) {
        const Item *it = &m_items[k];
        if (!can(it)) return 1;
        const Args a = { m_me, NULL, 0 };
        Win *own = m_win;
        menu_shut();
        cur = own == front() ? own : NULL;
        it->act->run(&a);
        if (cur && cur->app) cur->dirty = 1;
        cur = NULL;
        deck_dirty();
        return 1;
    }
    if (w >= 0 && w == m_bar) { menu_shut(); return 1; }
    if (w >= 0) { bar_menu(w); return 1; }
    if (!inside((Area){ m_x, m_y, m_w, m_h }, x, y)) menu_shut();
    return 1;
}

void desk_options(int x, int y)
{
    Win *w = win_at(x, y);
    if (menu_open()) { menu_shut(); return; }
    if (y < MENU_H) { menu_click(x, y); return; }
    if (w) {
        win_raise(w);
        const int p = win_part(w, x, y);
        // in a window the first menu of its app is what you can do with it
        if (p == P_INSIDE && w->app->nmenus) menu_popup(w->app->menus[w->app->nmenus - 1].items, w->app->menus[w->app->nmenus - 1].n, x, y, w->me);
        else menu_popup(window_menu, COUNT(window_menu), x, y, w->me);
        return;
    }
    const int k = icon_at(x, y);
    if (k != picked) { picked = k; d_desk |= 1; }
    if (k >= 0) menu_popup(icon_menu, COUNT(icon_menu), x, y, NULL);
    else menu_popup(desk_menu, COUNT(desk_menu), x, y, NULL);
}

static void draw_menu(void)
{
    rect(0, 0, m_w + 3, m_h + 3, NONE);
    rbox(3, 3, m_w, m_h, SHADOW, 0, SQUARE);
    rbox(0, 0, m_w, m_h, PAPER, INK, SQUARE);
    int y = 2;
    for (int i = 0; i < m_n; i++) {
        const Item *it = &m_items[i];
        if (!it->label) { rect(1, y + 2, m_w - 2, 1, SILVER2); y += 6; continue; }
        const int ok = can(it), on = ok && i == m_hot;
        if (on) rect(1, y, m_w - 2, 15, HI);
        text(12, y + 4, it->label, on ? HIINK : ok ? INK : SILVER2, 0);
        if (it->hint) text(m_w - 8, y + 4, it->hint, on ? HIINK : ok ? DIM : SILVER2, T_RIGHT);
        y += 15;
    }
}

// ---------------------------------------------------------------- the menu bar
static void clock_words(char *b, size_t n)
{
    if (set.clock24) snprintf(b, n, "%02d:%02d", st.hour, st.min);
    else snprintf(b, n, "%d:%02d %s", st.hour % 12 ? st.hour % 12 : 12, st.min, st.hour < 12 ? "AM" : "PM");
}

static void draw_bar(void)
{
    stripes(0, 0, TOP_W, MENU_H - 1, BAR, BAR2);
    rect(0, MENU_H - 1, TOP_W, 1, INK);
    icon(IC_OWL, 6, 3);
    int x = 25;
    const Item *it;
    const char *w;
    for (words = 0; words < 8; words++) {
        int n;
        if (!(w = word(words, &it, &n))) break;
        const int bold = words ? 0 : T_BOLD, wd = text_w(w, bold), on = m_bar == words;
        if (on) rect(x - 6, 0, wd + 12, MENU_H - 1, HI);
        text(x, 5, w, on ? HIINK : INK, bold);
        word_x[words] = x - 6;
        word_w[words] = wd + 12;
        x += wd + 12;
    }
    int r = TOP_W - 6;
    rbox(r - 19, 4, 17, 9, PAPER, INK, SQUARE);
    rect(r - 2, 6, 2, 5, INK);
    const int full = (st.battery * 13 + 50) / 100;
    rect(r - 17, 6, full, 5, st.charging ? GOLD : st.battery <= 10 ? CORAL : MINT);
    r -= 25;
    char b[16];
    clock_words(b, sizeof b);
    text(r, 5, b, INK, T_RIGHT);
    r -= text_w(b, 0) + 9;
    for (int i = 0; i < 3; i++) rect(r - 9 + i * 4, 11 - i * 3, 3, 2 + i * 3, i < st.wifi ? INK : SILVER2);
    r -= 17;
    if (jobs_busy()) text(r, 5, "Saving", DIM, T_RIGHT);
}

// ------------------------------------------------------------------- the note
static char note[72];
static u32 note_ms;
static int note_good, note_w;

void say(const char *s, int good)
{
    if (s != note) { strncpy(note, s, sizeof note - 1); note[sizeof note - 1] = 0; }
    note_ms = now;
    note_good = good;
    d_note |= 1;
    sound(good < 0 ? SND_ERROR : good > 0 ? SND_DONE : SND_TICK);
}

static void draw_note(void)
{
    note_w = imin(text_w(note, 0), TOP_W - 40) + 26;
    rect(0, 0, note_w + 3, 24, NONE);
    rbox(2, 3, note_w, 20, SHADOW, 0, BY_SIZE);
    rbox(0, 0, note_w, 20, PAPER, INK, BY_SIZE);
    circle(11, 9, 3, note_good < 0 ? CORAL : note_good ? MINT : GOLD, INK);
    text_in(20, 6, note, INK, 0, note_w - 26);
}

// ----------------------------------------------------------------- each frame
static void draw_pointer(void)
{
    const Pointer *p = &pointers[set.pointer];
    rect(0, 0, 16, 16, NONE);
    for (int y = 0; y < 16; y++)
        for (int x = 0; p->px[y][x]; x++) if (p->px[y][x] != '.') dot(x, y, RGB(p->rgb[p->px[y][x] - 'a']));
}

static int one(Pic *p, int *dirty, int w, int h, void (*draw)(void))
{
    if (!*dirty) return 1;
    int stride;
    u16 *px = pic_board(p, &stride);
    if (!px) return 0;
    *dirty = 0;
    cv_begin(px, stride, stride, 256);
    draw();
    pic_put(p, w, h);
    return 1;
}

void top_tick(void)
{
    static u32 last;
    static int was_busy;
    if (note[0] && now - note_ms > 3500) { note[0] = 0; }
    if (jobs_busy() != was_busy) { was_busy = jobs_busy(); d_bar |= 1; }
    if (last && now - last < 1000) return;
    last = now ? now : 1;
    const Status old = st;
    plat_status(&st);
    if (old.min != st.min || old.hour != st.hour || old.battery != st.battery || old.charging != st.charging || old.wifi != st.wifi) d_bar |= 1;
    static int warned = 100;
    if (st.charging) warned = 100;
    else if (st.battery <= 5 && warned > 5) { warned = 5; desk_low_battery(5); }
    else if (st.battery <= 10 && warned > 10) { warned = 10; desk_low_battery(10); }
}

int top_draw(void)
{
    if (!one(p_ptr, &d_ptr, 16, 16, draw_pointer)) return 0;
    if (m_items && !one(p_menu, &d_menu, m_w + 3, m_h + 3, draw_menu)) return 0;
    for (int i = nwins; i--;) if (order[i]->dirty && !win_draw(order[i])) return 0;
    if (!one(p_bar, &d_bar, TOP_W, MENU_H, draw_bar)) return 0;
    if (note[0] && !one(p_note, &d_note, 420, 24, draw_note)) return 0;
    return one(p_desk, &d_desk, TOP_W, TOP_H, draw_desk);
}

int top_scene(Sprite *s)
{
    int n = 0, from = -1;
    const int win = set.lift == LIFT_BOTH, stack = set.lift == LIFT_STACK;
    for (int i = nwins; i--;) if (order[i]->dw == TOP_W) { from = i; break; }
    if (from < 0) s[n++] = (Sprite){ d_desk & 2 ? NULL : p_desk, 0, 0, TOP_W, TOP_H, 0, 0, DESK, 0 };
    for (int i = imax(from, 0); i < nwins; i++) {
        const Win *w = order[i];
        int hidden = 0;
        for (int k = i + 1; k < nwins && !hidden; k++) {        // all of it under one other window?
            const Win *o = order[k];
            hidden = w->x >= o->x + 1 && w->y >= o->y + 5 && w->x + w->w + 3 <= o->x + o->w - 1 && w->y + w->h + 4 <= o->y + o->h - 5;
        }
        if (hidden || !w->dw) continue;
        s[n++] = (Sprite){ w->pic, w->x, w->y, w->dw, w->dh, 0, 0, 0, w->dfree ? stack ? i + 1 : win && i == nwins - 1 : 0 };
    }
    if (snap_hint) {
        const int x = snap_hint == HALF_RIGHT ? 200 : 0;
        const Area a[4] = { { x, MENU_H, 200, 3 }, { x, 237, 200, 3 }, { x, MENU_H, 3, 222 }, { x + 197, MENU_H, 3, 222 } };
        for (int i = 0; i < 4; i++) s[n++] = (Sprite){ NULL, a[i].x, a[i].y, a[i].w, a[i].h, 0, 0, GOLD, 0 };
    }
    s[n++] = (Sprite){ d_bar & 2 ? NULL : p_bar, 0, 0, TOP_W, MENU_H, 0, 0, BAR, 0 };
    if (note[0] && !(d_note & 2)) s[n++] = (Sprite){ p_note, TOP_W - note_w - 8, TOP_H - 28, note_w + 3, 24, 0, 0, 0, 1 };
    if (m_items && !(d_menu & 2)) s[n++] = (Sprite){ p_menu, m_x, m_y, m_w + 3, m_h + 3, 0, 0, 0, 1 };
    if (!(d_ptr & 2)) s[n++] = (Sprite){ p_ptr, (int)ptr_x, (int)ptr_y, 16, 16, 0, 0, 0, stack ? nwins + 1 : 1 };
    return n;
}

int top_spots(Spot *out, int most)
{
    int n = 0;
    if (m_items) {
        for (int i = 0, y = m_y + 2; i < m_n && n < most; i++) {
            const int h = m_items[i].label ? 15 : 6;
            if (can(&m_items[i])) out[n++] = (Spot){ m_x + 6, y, 20, h, 1 };
            y += h;
        }
        if (m_bar < 0) return n;
    }
    for (int i = 0; i < words && n < most; i++) out[n++] = (Spot){ word_x[i], 0, word_w[i], MENU_H, 1 };
    if (m_items) return n;
    const Win *f = front();
    if (f) {
        const Area in = win_inside(f);
        for (int i = 0; i < 3 && n < most; i++) out[n++] = (Spot){ f->x + 7 + i * 11, f->y + 4, 9, 9, 1 };
        for (int i = 0; i < f->spots.n && n < most; i++) {
            const Spot *q = &f->spots.s[i];
            const int cx = in.x + q->x + q->w / 2, cy = in.y + q->y + q->h / 2;
            if (inside(in, cx, cy)) out[n++] = (Spot){ in.x + q->x, in.y + q->y, q->w, q->h, 1 };
        }
    }
    for (int k = 0; k < icons_n() && n < most; k++) {
        const Area a = icon_area(k);
        if (!win_at(a.x + 30, a.y + 20)) out[n++] = (Spot){ a.x, a.y, a.w, a.h, 1 };
    }
    return n;
}
