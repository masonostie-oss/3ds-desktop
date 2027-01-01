// SPDX-License-Identifier: MIT
//
// Windows. Each is drawn once into a picture of its own, shadow and cut corners
// included, and only again when something in it changed. Moving one only moves
// its picture.
#include "desk.h"
#include <stdlib.h>
#include <string.h>

static Win pool[WINS];
Win *order[WINS];
int nwins;
Win *cur;
Spots *spots_now;
static int cascade;

void spot(int x, int y, int w, int h, int id)
{
    if (spots_now && spots_now->n < SPOTS) spots_now->s[spots_now->n++] = (Spot){ x, y, w, h, id };
}

int spots_at(const Spots *s, int x, int y)
{
    for (int i = s->n; i--;)
        if (x >= s->s[i].x && x < s->s[i].x + s->s[i].w && y >= s->s[i].y && y < s->s[i].y + s->s[i].h) return s->s[i].id;
    return 0;
}

int pressed(int id) { return spots_now && id && spots_now->hot == id; }

// ---------------------------------------------------------------- their places
static int decorated(const Win *w) { return w->fit == FREE; }

Area win_inside(const Win *w) { return (Area){ w->x + 1, w->y + TITLE_H + 1, w->w - 2, w->h - TITLE_H - 2 }; }

// A picture with room for the window, in the sizes the GPU can take.
static int room_for(Win *w, int wd, int h)
{
    const int pw = wd + 3 <= 256 ? 256 : 512, ph = h + 4 <= 128 ? 128 : 256;
    if (w->pic && w->pw == pw && w->ph == ph) return 1;
    pic_free(w->pic);
    w->pic = pic_new(pw, ph);
    w->dw = 0;
    w->pw = pw;
    w->ph = ph;
    w->dirty = 1;
    return w->pic != NULL;
}

static void place(Win *w, Area a)
{
    if (a.w != w->w || a.h != w->h) w->dirty = 1;
    w->x = a.x;
    w->y = a.y;
    w->w = a.w;
    w->h = a.h;
    room_for(w, w->w, w->h);            // without room it isn't shown until there is some: see win_draw
    bar_dirty();
}

void win_fit(Win *w, int fit)
{
    if (fit == w->fit) fit = FREE;
    if (fit >= HALF_LEFT && w->app->min_w > TOP_W / 2) { say("This window needs more than half the screen", 0); return; }
    if (w->fit == FREE) w->was = (Area){ w->x, w->y, w->w, w->h };
    w->fit = fit;
    w->dirty = 1;
    const int y = MENU_H, h = TOP_H - MENU_H;
    place(w, fit == FULL ? (Area){ 0, y, TOP_W, h } : fit == HALF_LEFT ? (Area){ 0, y, TOP_W / 2, h } :
             fit == HALF_RIGHT ? (Area){ TOP_W / 2, y, TOP_W / 2, h } : w->was);
}

void win_move(Win *w, int x, int y)
{
    w->x = clamp(x, 48 - w->w, TOP_W - 48);         // some of its title is always there to grab
    w->y = clamp(y, MENU_H, TOP_H - TITLE_H);
}

void win_size(Win *w, int wd, int h)
{
    place(w, (Area){ w->x, w->y, clamp(wd, w->app->min_w, TOP_W - 4), clamp(h, w->app->min_h, TOP_H - MENU_H) });
}

static int at_of(const Win *w)
{
    for (int i = 0; i < nwins; i++) if (order[i] == w) return i;
    return -1;
}

void win_raise(Win *w)
{
    int i = at_of(w);
    if (i < 0 || i == nwins - 1) return;
    front()->dirty = w->dirty = 1;                  // the lights and stripes belong to the front one
    memmove(order + i, order + i + 1, (nwins - 1 - i) * sizeof *order);
    order[nwins - 1] = w;
    bar_dirty();
    deck_dirty();
}

void win_to_back(Win *w)
{
    int i = at_of(w);
    if (i < 0 || nwins < 2) return;
    memmove(order + 1, order, i * sizeof *order);
    order[0] = w;
    w->dirty = front()->dirty = 1;
    bar_dirty();
    deck_dirty();
}

// ------------------------------------------------------------ opening, closing
const App *app_named(const char *t)
{
    for (int i = 0; i < napps; i++) if (!strcmp(apps[i]->title, t)) return apps[i];
    return NULL;
}

static struct { const App *app; char file[128]; } waiting;      // for when one of eight has been closed

static void close_for(int which, void *arg)
{
    (void)arg;
    if (which >= 0 && which < nwins && waiting.app) {
        Win *w = order[nwins - 1 - which];
        if (w->app->unsaved && w->app->unsaved(w->me)) { win_ask_shut(w); return; }
        win_shut(w);
        app_open(waiting.app, waiting.file[0] ? waiting.file : NULL);
    }
}

int app_open(const App *a, const char *file)
{
    if (a->one)
        for (int i = 0; i < nwins; i++) if (order[i]->app == a) { win_raise(order[i]); return 1; }
    if (nwins == WINS) {
        char names[WINS][40];
        for (int i = 0; i < nwins; i++) {
            strncpy(names[i], order[nwins - 1 - i]->title, 39);
            names[i][39] = 0;
        }
        waiting.app = a;
        strncpy(waiting.file, file ? file : "", sizeof waiting.file - 1);
        ask_list("Eight windows are open. Close one?", names, nwins, close_for, NULL);
        return 0;
    }
    Win *w = pool;
    while (w->app) w++;
    memset(w, 0, sizeof *w);
    w->app = a;
    strncpy(w->title, a->title, sizeof w->title - 1);
    w->w = a->w;
    w->h = a->h;
    w->x = clamp(28 + cascade * 14, 0, TOP_W - w->w - 4);
    w->y = clamp(MENU_H + 8 + cascade * 11, MENU_H, imax(MENU_H, TOP_H - w->h - 5));
    cascade = (cascade + 1) % 6;
    Win *was = cur;
    cur = w;
    if (!room_for(w, w->w, w->h) || (a->open && !(w->me = a->open(file)))) {
        pic_free(w->pic);
        w->app = NULL;
        cur = was;
        say("There is no room for another window. Close one first", -1);
        return 0;
    }
    cur = was;
    if (nwins) front()->dirty = 1;
    w->dirty = 1;
    order[nwins++] = w;
    spaces_used(a);
    if (!a->hidden) tab = a->nkeys ? TAB_KEYS : TAB_APP;     // something to type in brings the keys
    bar_dirty();
    deck_dirty();
    return 1;
}

void win_shut(Win *w)
{
    int i = at_of(w);
    if (i < 0) return;
    cur = w;
    if (w->app->close) w->app->close(w->me);
    cur = NULL;
    pic_free(w->pic);
    memmove(order + i, order + i + 1, (nwins - 1 - i) * sizeof *order);
    nwins--;
    w->app = NULL;
    w->pic = NULL;
    if (nwins) front()->dirty = 1;
    bar_dirty();
    deck_dirty();
}

static int closing_all;

static void shut_answer(int which, void *arg)
{
    Win *w = arg;
    if (at_of(w) < 0) return;
    if (which == 0) {
        cur = w;
        int ok = !w->app->save || w->app->save(w->me);
        cur = NULL;
        if (!ok) { closing_all = 0; return; }
    }
    if (which == 0 || which == 1) win_shut(w);
    else closing_all = 0;
    if (closing_all) close_all();
}

void win_ask_shut(Win *w)
{
    if (!w->app->unsaved || !w->app->unsaved(w->me)) { win_shut(w); return; }
    static const char *const b[] = { "Save, then close", "Close without saving" };
    static char words[120];
    win_raise(w);
    strcpy(words, w->title);
    strcat(words, " has changes that are not on the card yet.");
    ask(w->app->icon, "Save it first?", words, b, 2, shut_answer, w);
}

void close_all(void)
{
    closing_all = 1;
    while (nwins) {
        Win *w = front();
        if (w->app->unsaved && w->app->unsaved(w->me)) { win_ask_shut(w); return; }
        win_shut(w);
    }
    closing_all = 0;
    if (leaving) leave_ask();
}

void side_by_side(void)
{
    if (nwins < 2) { say("Open two windows first", -1); return; }
    Win *a = order[nwins - 2], *b = order[nwins - 1];
    if (imax(a->app->min_w, b->app->min_w) > TOP_W / 2) { say("One of these needs more than half the screen", 0); return; }
    if (a->fit != HALF_LEFT) win_fit(a, HALF_LEFT);
    if (b->fit != HALF_RIGHT) win_fit(b, HALF_RIGHT);
}

// --------------------------------------------------------------------- an app's
void win_title(const char *s)
{
    if (!cur || !strcmp(cur->title, s)) return;
    strncpy(cur->title, s, sizeof cur->title - 1);
    cur->dirty = 1;
    deck_dirty();
}
void win_star(int on) { if (cur && cur->star != on) { cur->star = on; cur->dirty = 1; } }
void win_redraw(void) { if (cur) cur->dirty = 1; }
int  win_front(void) { return cur && cur == front(); }
void win_close(void) { if (cur) win_shut(cur); }

int win_event(Win *w, Event *e)
{
    if (!w->app->event) return 0;
    Area in = win_inside(w);
    if (e->kind != E_KEY && e->kind != E_SCROLL) { e->x -= in.x; e->y -= in.y; }
    if (e->kind == E_CLICK || e->kind == E_DOUBLE) e->id = spots_at(&w->spots, e->x, e->y);
    cur = w;
    int r = w->app->event(w->me, e);
    if (r && cur == w && w->app) w->dirty = 1;
    cur = NULL;
    return r;
}

// --------------------------------------------------------------------- drawing
int win_draw(Win *w)
{
    if (!w->pic && !room_for(w, w->w, w->h)) { w->dirty = 0; return 1; }
    int stride;
    u16 *px = pic_board(w->pic, &stride);
    if (!px) return 0;
    const int W = w->w, H = w->h, top = w == front(), deco = decorated(w);
    cv_begin(px, stride, W + 3, H + 4);
    if (deco) {
        rect(0, 0, W + 3, H + 4, NONE);
        rbox(3, 4, W, H, SHADOW, 0, WINDOW_CORNER);
    }
    rbox(0, 0, W, H, PAPER, INK, deco ? WINDOW_CORNER : SQUARE);
    if (top) for (int j = 3; j < TITLE_H - 3; j += 2) rect(38, j, W - 44, 1, SILVER2);
    const int full = title_w(w->title), most = W - 62 - (w->star ? 10 : 0);
    char t[sizeof w->title + 3];
    strcpy(t, w->title);
    for (size_t n = strlen(t); full > most && n > 1 && title_w(t) > most; n--) strcpy(t + n - 1, "..");
    const int tw = title_w(t), mid = imax(W / 2, 44 + tw / 2);
    rect(mid - tw / 2 - 5, 2, tw + (w->star ? 18 : 10), TITLE_H - 4, PAPER);
    title(mid, 5, t, top ? INK : DIM);
    if (w->star) text(mid + tw / 2 + 4, 4, "*", CORAL, T_BOLD);
    const u16 light[3] = { CORAL, GOLD, MINT };
    for (int i = 0; i < 3; i++) {
        if (set.lights) rect(8 + i * 11, 5, 7, 7, INK), rect(9 + i * 11, 6, 5, 5, top && w->spots.hot == -1 - i ? HI : PAPER);
        else circle(11 + i * 11, 8, 3, top ? light[i] : PAPER, INK);
    }
    rect(0, TITLE_H, W, 1, INK);

    const Area in = { 0, 0, W - 2, H - TITLE_H - 2 };
    cv_origin(1, TITLE_H + 1);
    Area old = cv_clip(0, 0, in.w, in.h);
    w->spots.n = 0;
    spots_now = &w->spots;
    cur = w;
    w->app->draw(w->me, in);
    cur = NULL;
    spots_now = NULL;
    cv_unclip(old);
    cv_origin(-1, -TITLE_H - 1);
    if (deco) {
        round_off(0, 0, W, H, INK, SHADOW);         // what the inside drew over: the shadow shows through on the right
        dot(4, H - 1, SHADOW);                      // and in one dot on the left
        if (w->app->min_w < w->app->w || w->app->min_h < w->app->h)
            for (int k = 3; k < 10; k += 3)
                for (int i = 0; i < k; i++) dot(W - 4 - i, H - 4 - (k - 1 - i), SILVER2);
    }
    w->dw = W + deco * 3;
    w->dh = H + deco * 4;
    w->dfree = deco;
    pic_put(w->pic, W + 3, H + 4);
    w->dirty = 0;
    return 1;
}

Win *win_at(int x, int y)
{
    for (int i = nwins; i--;) if (inside((Area){ order[i]->x, order[i]->y, order[i]->w, order[i]->h }, x, y)) return order[i];
    return NULL;
}

int win_part(const Win *w, int x, int y)
{
    x -= w->x;
    y -= w->y;
    if (x < 0 || y < 0 || x >= w->w || y >= w->h) return P_NONE;
    if (y <= TITLE_H) return x >= 5 && x < 38 ? P_CLOSE + (x - 5) / 11 : P_TITLE;
    if (w->fit == FREE && x >= w->w - 12 && y >= w->h - 12 && (w->app->min_w < w->app->w || w->app->min_h < w->app->h)) return P_GRIP;
    return P_INSIDE;
}
