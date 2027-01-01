// SPDX-License-Identifier: MIT
//
// Notebook, the first small one: typing, choosing, undo, and safe saves into
// /Documents. Bigger files, finding words and the rest come with build 2.
#include "desk.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MOST = 32 << 10, LINES = 4096, UNDO = 64, ROW = 13, FOOT = 15 };

typedef struct { int at, in, out; char *was; } Step;     // at: where; in: how much came; out: how much went, and what it was
typedef struct {
    char *t;
    int n, caret, from, top;            // from: where choosing began, -1 = nothing chosen
    u16 line[LINES];                    // where each line on the screen begins
    int lines, wide, want_x, tall;
    Step undo[UNDO];
    int steps, typing;                  // typing: the last step can still grow
    char file[96];
    int changed, backed, slot;          // changed: since the last save; backed: since the last backup
    u32 serial, edits;                  // which note this is, and how often it changed: for saves that finish later
    u32 typed_ms;
} Note;

static char *clip;
static int clip_n;
static Note *slots[WINS];
static u32 serials;

// ------------------------------------------------------------------- the lines
static void wrap(Note *o, int w)
{
    o->wide = w;
    o->lines = 0;
    const char *s = o->t, *end = o->t + o->n;
    while (o->lines < LINES) {
        o->line[o->lines++] = s - o->t;
        const char *p = s, *fit = NULL;
        int n = 0;
        while (p < end && *p != '\n') {
            if (*p == ' ') fit = p + 1;
            const char *was = p;
            n += char_w(&p, 0);
            if (n > w) { p = fit && fit > s ? fit : was > s ? was : p; goto next; }
        }
        if (p >= end) return;
        p++;                            // past the line's end
next:   s = p;
    }
}

static int line_of(const Note *o, int at)
{
    int a = 0, b = o->lines - 1;
    while (a < b) { const int m = (a + b + 1) / 2; if (o->line[m] <= at) a = m; else b = m - 1; }
    return a;
}
static int line_end(const Note *o, int l)
{
    if (l + 1 >= o->lines) return o->n;
    const int e = o->line[l + 1];
    return e > o->line[l] && (o->t[e - 1] == '\n' || o->t[e - 1] == ' ') ? e - 1 : e;
}
static int x_of(const Note *o, int l, int at)
{
    int x = 0;
    for (const char *p = o->t + o->line[l]; p < o->t + at;) x += char_w(&p, 0);
    return x;
}
static int at_x(const Note *o, int l, int x)
{
    const char *p = o->t + o->line[l], *e = o->t + line_end(o, l);
    for (int n = 0; p < e;) {
        const char *q = p;
        const int w = char_w(&q, 0);
        if (n + w / 2 >= x) break;
        n += w;
        p = q;
    }
    return p - o->t;
}

static void show_caret(Note *o)
{
    const int l = line_of(o, o->caret);
    if (l < o->top) o->top = l;
    if (o->tall && l >= o->top + o->tall) o->top = l - o->tall + 1;
}

// -------------------------------------------------------------------- changing
static void touched(Note *o)
{
    o->changed = o->backed = 1;
    o->edits++;
    o->typed_ms = now;
    win_star(1);
    wrap(o, o->wide ? o->wide : 200);
    show_caret(o);
}

static int swap_text(Note *o, int at, int out, const char *in, int n)
{
    if (o->n - out + n > MOST) { say("This note is full. Longer ones come with the next build", -1); return 0; }
    memmove(o->t + at + n, o->t + at + out, o->n - at - out);
    memcpy(o->t + at, in, n);
    o->n += n - out;
    o->t[o->n] = 0;
    return 1;
}

static void change(Note *o, int at, int out, const char *in, int n, int typing)
{
    Step *s = o->steps ? &o->undo[o->steps - 1] : NULL;
    char *was = NULL;
    if (out && !(was = malloc(out))) return;
    if (out) memcpy(was, o->t + at, out);
    if (!swap_text(o, at, out, in, n)) { free(was); return; }
    if (typing && o->typing && s && !out && !s->out && at == s->at + s->in && in[0] != '\n') s->in += n;
    else {
        if (o->steps == UNDO) { free(o->undo[0].was); memmove(o->undo, o->undo + 1, (UNDO - 1) * sizeof *o->undo); o->steps--; }
        o->undo[o->steps++] = (Step){ at, n, out, was };
    }
    o->typing = typing;
    o->caret = at + n;
    o->from = -1;
    o->want_x = -1;
    touched(o);
}

static int chosen(const Note *o, int *a, int *b)
{
    *a = imin(o->from, o->caret);
    *b = imax(o->from, o->caret);
    return o->from >= 0 && *a != *b;
}

static void type(Note *o, const char *s, int n, int typing)
{
    int a, b;
    if (chosen(o, &a, &b)) change(o, a, b - a, s, n, 0);
    else change(o, o->caret, 0, s, n, typing);
}

static void undo(Note *o)
{
    if (!o->steps) return;
    Step *s = &o->undo[--o->steps];
    swap_text(o, s->at, s->in, s->was ? s->was : "", s->out);
    o->caret = s->at + s->out;
    o->from = -1;
    free(s->was);
    s->was = NULL;
    o->typing = 0;
    touched(o);
}

static int copy(Note *o)
{
    int a, b;
    if (!chosen(o, &a, &b)) { say("Hold A and slide over some words first", 0); return 0; }
    char *c = malloc(b - a);
    if (!c) return 0;
    memcpy(c, o->t + a, b - a);
    free(clip);
    clip = c;
    clip_n = b - a;
    return 1;
}

// --------------------------------------------------------------- files, backups
#define BACKUP HOME_DIR "/backup/%d.txt"

static char *whole(const Note *o, const char *head, u32 *n)
{
    const int h = strlen(head);
    char *b = malloc(h + o->n + 1);
    if (!b) return NULL;
    memcpy(b, head, h);
    memcpy(b + h, o->t, o->n);
    *n = h + o->n;
    return b;
}

static int drop_work(void *a)
{
    char p[64];
    snprintf(p, sizeof p, BACKUP, (int)(intptr_t)a);
    file_remove(p);
    return 1;
}

static void name_it(Note *o)            // from its first words
{
    char b[40] = "";
    int n = 0;
    for (const char *p = o->t; *p && *p != '\n' && n < 24; p++) {
        if (strchr("\\/:*?\"<>|.", *p) || (u8)*p < 32 || (u8)*p > 126) continue;
        if (*p == ' ' && !n) continue;
        b[n++] = *p;
    }
    if (n == 24 && strchr(b, ' ')) while (b[n - 1] != ' ') n--;     // whole words only
    while (n && b[n - 1] == ' ') n--;
    b[n] = 0;
    if (!n) strcpy(b, "Note");
    folder_make("/Documents");
    for (int i = 1; i < 1000; i++) {
        if (i == 1) snprintf(o->file, sizeof o->file, "/Documents/%s.txt", b);
        else snprintf(o->file, sizeof o->file, "/Documents/%s %d.txt", b, i);
        if (!file_exists(o->file)) return;
    }
}

static void named(Note *o) { win_title(o->file[0] ? strrchr(o->file, '/') + 1 : "New note"); }

static void is_saved(Note *o)
{
    o->changed = o->backed = 0;
    win_star(0);
    named(o);
    beside(drop_work, NULL, (void *)(intptr_t)o->slot);
    char b[72];
    snprintf(b, sizeof b, "Saved as %.40s in Documents", strrchr(o->file, '/') + 1);
    say(b, 1);
}

static int nb_save(void *me)            // at once, for closing
{
    Note *o = me;
    const int fresh = !o->file[0];
    jobs_finish(3000);
    if (fresh) name_it(o);
    if (!save_now(o->file, o->t, o->n)) {
        say(out_words(out_why()), -1);
        if (fresh) o->file[0] = 0;
        return 0;
    }
    is_saved(o);
    return 1;
}

// The Save button: the writing happens beside the desktop, and typing goes on.
typedef struct { int slot; u32 serial, edits; int fresh; } Saving;

static void save_ended(int ok, void *a)
{
    const Saving s = *(Saving *)a;
    free(a);
    Note *o = slots[s.slot];
    if (!o || o->serial != s.serial) o = NULL;
    if (!ok) {
        say(out_words(out_why()), -1);
        if (o && s.fresh) o->file[0] = 0;
    }
    for (int i = 0; o && i < nwins; i++) {
        if (order[i]->me != o) continue;
        cur = order[i];
        if (ok && o->edits == s.edits) is_saved(o);
        else named(o);                  // typed on since: that part isn't saved yet
        cur->dirty = 1;
        cur = NULL;
        deck_dirty();
        return;
    }
}

static void save_beside_it(Note *o)
{
    u32 n;
    Saving *s = malloc(sizeof *s);
    char *b = whole(o, "", &n);
    if (!s || !b) { free(s); free(b); nb_save(o); return; }
    *s = (Saving){ o->slot, o->serial, o->edits, !o->file[0] };
    if (!o->file[0]) name_it(o);
    if (!save_beside(o->file, b, n, save_ended, s)) { free(s); nb_save(o); }
}

static u32 head_of(const Note *o, char *b, size_t n) { return snprintf(b, n, "file = %s\n", o->file); }

static void nb_backup(void *me)
{
    Note *o = me;
    char h[120], p[64];
    u32 n;
    if (!o->backed) return;
    head_of(o, h, sizeof h);
    snprintf(p, sizeof p, BACKUP, o->slot);
    char *b = whole(o, h, &n);
    if (b && save_now(p, b, n)) o->backed = 0;
    free(b);
}

static int nb_tick(void *me)
{
    Note *o = me;
    if (o->backed && now - o->typed_ms > 3000) {
        char h[120], p[64];
        u32 n;
        head_of(o, h, sizeof h);
        snprintf(p, sizeof p, BACKUP, o->slot);
        char *b = whole(o, h, &n);
        if (b && save_beside(p, b, n, NULL, NULL)) o->backed = 0;
        else o->typed_ms = now;
    }
    return 0;
}

static void *nb_open(const char *file)
{
    Note *o = calloc(1, sizeof *o);
    if (o) o->t = malloc(MOST + 1);
    if (!o || !o->t) { free(o); return NULL; }
    o->t[0] = 0;
    o->from = o->want_x = -1;
    while (o->slot < WINS - 1 && slots[o->slot]) o->slot++;
    if (file) {
        u32 n = 0;
        const int back = !strncmp(file, HOME_DIR "/backup/", sizeof HOME_DIR "/backup/" - 1);
        char *b = file_read(file, &n, MOST + 120), *t = b;
        if (back && b && !strncmp(b, "file = ", 7) && strchr(b, '\n')) {
            t = strchr(b, '\n') + 1;
            snprintf(o->file, sizeof o->file, "%.*s", (int)(t - b - 8), b + 7);
            n -= t - b;
            o->changed = o->backed = 1;
            o->typed_ms = now;
            win_star(1);
            const int s = atoi(strrchr(file, '/') + 1);     // it keeps its place, so its backup does too
            if (s >= 0 && s < WINS && !slots[s]) o->slot = s;
        } else snprintf(o->file, sizeof o->file, "%s", file);
        if (b && n <= MOST)
            for (const char *p = t; p < t + n; p++) { if (*p == '\t') o->t[o->n++] = ' '; else if (*p != '\r' && *p) o->t[o->n++] = *p; }
        else { say(b ? "That one is too long for now" : "That one can't be read", -1); o->file[0] = 0; }
        o->t[o->n] = 0;
        free(b);
    }
    slots[o->slot] = o;
    o->serial = ++serials;
    wrap(o, 200);
    named(o);
    return o;
}

static void nb_close(void *me)
{
    Note *o = me;
    beside(drop_work, NULL, (void *)(intptr_t)o->slot);
    slots[o->slot] = NULL;
    for (int i = 0; i < o->steps; i++) free(o->undo[i].was);
    free(o->t);
    free(o);
}

static int nb_unsaved(void *me) { const Note *o = me; return o->changed && o->n; }

// --------------------------------------------------------------------- the rest
static int words_in(const Note *o)
{
    int n = 0, in = 0;
    for (int i = 0; i < o->n; i++) { const int c = o->t[i] != ' ' && o->t[i] != '\n'; n += c && !in; in = c; }
    return n;
}

static void nb_draw(void *me, Area a)
{
    Note *o = me;
    const int w = a.w - 24;
    o->tall = (a.h - FOOT - 8) / ROW;
    if (o->wide != w) { wrap(o, w); show_caret(o); }
    o->top = clamp(o->top, 0, imax(0, o->lines - o->tall));
    int s0, s1;
    const int sel = chosen(o, &s0, &s1);
    for (int i = 0; i <= o->tall && o->top + i < o->lines; i++) {
        const int l = o->top + i, y = 7 + i * ROW, b = o->line[l], e = line_end(o, l);
        if (y > a.h - FOOT - 9) break;
        if (sel && s1 > b && s0 <= e) {
            const int x = x_of(o, l, imax(s0, b)), xe = s1 > e ? x_of(o, l, e) + 4 : x_of(o, l, s1);
            rect(7 + x - 1, y - 3, xe - x + 1, ROW, GOLD);
        }
        const char keep = o->t[e];
        o->t[e] = 0;
        text(7, y, o->t + b, INK, 0);
        o->t[e] = keep;
        if (win_front() && line_of(o, o->caret) == l) rect(7 + x_of(o, l, o->caret), y - 2, 1, 11, HI);
    }
    scrollbar(a.w - 9, 0, a.h - FOOT, o->top, o->tall, o->lines);
    rect(0, a.h - FOOT, a.w, FOOT, BAR);
    rect(0, a.h - FOOT, a.w, 1, SILVER2);
    char b[32];
    const int n = words_in(o);
    snprintf(b, sizeof b, "%d word%s", n, n == 1 ? "" : "s");
    text(6, a.h - 10, b, DIM, 0);
    text(a.w - 14, a.h - 10, o->changed ? "Not saved yet" : o->file[0] ? "Saved" : "", DIM, T_RIGHT);
}

static void go(Note *o, int at) { o->caret = clamp(at, 0, o->n); o->from = -1; o->typing = 0; show_caret(o); }

static int nb_event(void *me, const Event *e)
{
    Note *o = me;
    if (e->kind == E_SCROLL) { o->top = clamp(o->top + (e->y > 0 ? 1 : -1), 0, imax(0, o->lines - o->tall)); return 1; }
    if (e->kind == E_CLICK || e->kind == E_DRAG || e->kind == E_DOUBLE) {
        const int l = clamp(o->top + (e->y < 4 ? -1 : (e->y - 4) / ROW), 0, o->lines - 1), at = at_x(o, l, e->x - 7);
        if (e->kind == E_DOUBLE) {      // the whole word
            int a = at, b = at;
            while (a && o->t[a - 1] != ' ' && o->t[a - 1] != '\n') a--;
            while (b < o->n && o->t[b] != ' ' && o->t[b] != '\n') b++;
            o->from = a;
            o->caret = b;
        } else if (e->kind == E_CLICK) { go(o, at); o->from = at; }
        else if (at == o->caret) return 0;
        else { if (o->from < 0) o->from = o->caret; o->caret = at; show_caret(o); }
        o->want_x = -1;
        return 1;
    }
    if (e->kind != E_KEY) return 0;
    int a, b;
    const int l = line_of(o, o->caret);
    const int k = e->key;
    if (k < 128) { const char c = k; type(o, &c, 1, 1); return 1; }
    if (k != K_UP && k != K_DOWN) o->want_x = -1;
    switch (k) {
    case K_ENTER: type(o, "\n", 1, 1); break;
    case K_BACK:
        if (chosen(o, &a, &b)) change(o, a, b - a, "", 0, 0);
        else if (o->caret) {
            int p = o->caret - 1;
            while (p && ((u8)o->t[p] & 0xC0) == 0x80) p--;
            change(o, p, o->caret - p, "", 0, 0);
        }
        break;
    case K_LEFT: a = o->caret - 1; while (a > 0 && ((u8)o->t[a] & 0xC0) == 0x80) a--; go(o, a); break;
    case K_RIGHT: a = o->caret + 1; while (a < o->n && ((u8)o->t[a] & 0xC0) == 0x80) a++; go(o, a); break;
    case K_UP:
    case K_DOWN:
        if (o->want_x < 0) o->want_x = x_of(o, l, o->caret);
        a = l + (k == K_UP ? -1 : 1);
        go(o, a < 0 ? 0 : a >= o->lines ? o->n : at_x(o, a, o->want_x));
        break;
    case K_UNDO: undo(o); break;
    case K_COPY: if (copy(o)) say("Copied", 0); break;
    case K_CUT: if (copy(o)) type(o, "", 0, 0); break;
    case K_PASTE: if (clip) type(o, clip, clip_n, 0); break;
    case K_ALL: o->from = 0; o->caret = o->n; break;
    case K_SAVE: save_beside_it(o); break;
    }
    return 1;
}

static void nb_about(void *me, About *a)
{
    const Note *o = me;
    snprintf(a->title, sizeof a->title, "%s", o->file[0] ? strrchr(o->file, '/') + 1 : "New note");
    a->line[0].what = "Words";
    snprintf(a->line[0].is, 64, "%d in %d line%s", words_in(o), o->lines, o->lines == 1 ? "" : "s");
    a->line[1].what = "Room";
    snprintf(a->line[1].is, 64, "%d of 32 KB used", (o->n + 1023) >> 10);
    a->line[2].what = "Card";
    snprintf(a->line[2].is, 64, "%s", o->changed ? "changes not saved yet" : o->file[0] ? "saved in Documents" : "not on the card yet");
    a->lines = 3;
    a->hint = "Hold A and slide to choose words";
}

static void k_new(const Args *a) { (void)a; app_open(app_named("Notebook"), NULL); }
static void k_save(const Args *a) { save_beside_it(a->me); }
static void key(const Args *a, int k) { const Event e = { .kind = E_KEY, .key = k }; nb_event(a->me, &e); }
static void k_undo(const Args *a) { key(a, K_UNDO); }
static void k_cut(const Args *a) { key(a, K_CUT); }
static void k_copy(const Args *a) { key(a, K_COPY); }
static void k_paste(const Args *a) { key(a, K_PASTE); }
static void k_all(const Args *a) { key(a, K_ALL); }
static int can_undo(const Args *a) { return ((Note *)a->me)->steps > 0; }
static int can_paste(const Args *a) { (void)a; return clip != NULL; }
static int can_cut(const Args *a) { int x, y; return chosen(a->me, &x, &y); }
static int can_save(const Args *a) { const Note *o = a->me; return o->n > 0 && (o->changed || !o->file[0]); }

static char found[8][40];
static void open_it(int which, void *a)
{
    (void)a;
    char p[64];
    if (which < 0) return;
    snprintf(p, sizeof p, "/Documents/%s", found[which]);
    app_open(app_named("Notebook"), p);
}
static void k_open(const Args *a)
{
    (void)a;
    Entry *e = malloc(200 * sizeof *e);
    int n = 0;
    const int all = e ? folder_list("/Documents", e, 200) : 0;
    for (int i = 0; i < all && n < 8; i++) {
        const int l = strlen(e[i].name);
        if (!e[i].folder && l > 4 && l < 40 && !strcmp(e[i].name + l - 4, ".txt")) strcpy(found[n++], e[i].name);
    }
    free(e);
    if (n) ask_list("Which note?", (const char (*)[40])found, n, open_it, NULL);
    else say("There are no notes in Documents yet", 0);
}

static const Action a_new = { "new note", "new note | make a note", NULL, NULL, k_new, 0 }, a_open = { "open note", "open a note", NULL, NULL, k_open, 0 },
    a_save = { "save", "save {this|it}", NULL, can_save, k_save, 0 }, a_undo = { "undo", "undo", NULL, can_undo, k_undo, 0 },
    a_cut = { "cut", "cut", NULL, can_cut, k_cut, 1 }, a_copy = { "copy", "copy", NULL, can_cut, k_copy, 0 }, a_paste = { "paste", "paste", NULL, can_paste, k_paste, 1 },
    a_all = { "choose all", "select all", NULL, NULL, k_all, 0 };
static const Item file_menu[] = { { "New", &a_new, NULL }, { "Open...", &a_open, NULL }, { NULL, NULL, NULL }, { "Save", &a_save, NULL } };
static const Item edit_menu[] = { { "Undo", &a_undo, NULL }, { NULL, NULL, NULL }, { "Cut", &a_cut, NULL }, { "Copy", &a_copy, NULL }, { "Paste", &a_paste, NULL },
    { NULL, NULL, NULL }, { "Choose all", &a_all, NULL } };
static const Menu menus[] = { { "File", file_menu, COUNT(file_menu) }, { "Edit", edit_menu, COUNT(edit_menu) } };
static const Button btns[] = { { "New", BT_PLAIN, &a_new }, { "Open", BT_PLAIN, &a_open }, { "Undo", BT_PLAIN, &a_undo }, { "Save", BT_MAIN, &a_save } };
static const Key keys[] = { { "Undo", K_UNDO }, { "Cut", K_CUT }, { "Copy", K_COPY }, { "Paste", K_PASTE }, { "←", K_LEFT }, { "↑", K_UP }, { "↓", K_DOWN }, { "→", K_RIGHT } };

const App app_notebook = {
    .title = "Notebook", .icon = IC_NOTEBOOK, .w = 236, .h = 156, .min_w = 150, .min_h = 80, .opens = "txt md log", .memory = 64 << 10,
    .menus = menus, .nmenus = COUNT(menus), .buttons = btns, .nbuttons = COUNT(btns), .keys = keys, .nkeys = COUNT(keys), .about = nb_about,
    .open = nb_open, .close = nb_close, .unsaved = nb_unsaved, .save = nb_save, .backup = nb_backup, .draw = nb_draw, .event = nb_event, .tick = nb_tick,
};
