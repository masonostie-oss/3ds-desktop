// SPDX-License-Identifier: MIT
//
// Speed: what the desktop costs while it runs, and two tests that take the
// guessing out of it: six windows in 3D, and a big file on the card.
#include "desk.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ------------------------------------------------------------ a page of letters
typedef struct { char t[12][41]; int at; } Sheet;

static void *sh_open(const char *f)
{
    (void)f;
    Sheet *s = calloc(1, sizeof *s);
    static const char w[] = "the owl keeps a list of things to do before the trip on saturday and ";
    for (int i = 0; s && i < 480; i++) s->t[i / 40][i % 40] = w[i % (sizeof w - 1)];
    return s;
}
static void sh_draw(void *me, Area a)
{
    (void)a;
    for (int i = 0; i < 12; i++) text(7, 6 + i * 10, ((Sheet *)me)->t[i], INK, 0);
}
static int sh_event(void *me, const Event *e)
{
    Sheet *s = me;
    if (e->kind != E_KEY) return 0;
    s->t[s->at / 40][s->at % 40] = e->key < 127 ? e->key : ' ';
    s->at = (s->at + 1) % 480;
    return 1;
}
const App app_sheet = { .title = "A page of letters", .icon = IC_PAGE, .w = 240, .h = 150, .min_w = 240, .min_h = 150, .hidden = 1, .open = sh_open, .close = free, .draw = sh_draw, .event = sh_event };

// ------------------------------------------------------------------- the tests
typedef struct { char what[28], is[52]; s8 ok; } Row;
static Row rows[12];
static int nrows, mode;                 // mode: which part runs, 0 = none
static u32 t0;
static Speed from;
static float cpu, gpu, cpu_most, gpu_most;
static int frames;

static void row(const char *what, int ok, const char *is)       // a line that is there already gets the new answer
{
    static int last_row;
    int i = 0;
    while (i < nrows && strcmp(rows[i].what, what)) i++;
    if (what[0] == ' ') i = last_row + 1;                       // it belongs to the one above
    if (i >= COUNT(rows)) return;
    if (i >= nrows) nrows = i + 1;
    last_row = i;
    snprintf(rows[i].what, sizeof rows[i].what, "%s", what);
    snprintf(rows[i].is, sizeof rows[i].is, "%s", is);
    rows[i].ok = ok;
}

static void redraw_mine(void) { deck_dirty(); for (int i = 0; i < nwins; i++) if (!strcmp(order[i]->app->title, "Speed")) order[i]->dirty = 1; }

static void write_report(void)
{
    char *b = malloc(2048);
    if (!b) return;
    int n = snprintf(b, 2048, "3DS Desktop " VERSION ", %s\n", plat_name());
    for (int i = 0; i < nrows; i++) n += snprintf(b + n, 2048 - n, "%s: %s\n", rows[i].what, rows[i].is);
    save_beside(HOME_DIR "/speed.txt", b, n, NULL, NULL);
}

static void part_begin(void)
{
    plat_speed(&from);
    t0 = now;
    frames = 0;
    cpu = gpu = cpu_most = gpu_most = 0;
}

static void part_end(const char *what)
{
    Speed s;
    plat_speed(&s);
    const u32 shown = s.shown - from.shown, passed = s.passed - from.passed;
    const float fps = passed ? shown * 59.83f / passed : 0;
    char b[52];
    snprintf(b, sizeof b, "%.1f a second, %d late", fps, (int)passed - (int)shown > 0 ? (int)(passed - shown) : 0);
    row(what, fps > 59, b);
    snprintf(b, sizeof b, "desktop %.1f ms (most %.1f), GPU %.1f (%.1f)", cpu / frames, cpu_most, gpu / frames, gpu_most);
    row("  its work", -1, b);
}

int bench_running(void) { return mode > 0; }

void bench_tick(Input *in)
{
    static const char *const names[3] = { "Moving one", "Typing and moving", "All six at once" };
    memset(in, 0, sizeof *in);          // it has the desktop to itself
    in->slider = 100;
    const u32 t = now - t0;
    if (t > 600) {                      // the first moment is for getting going
        Speed s;
        plat_speed(&s);
        if (!frames) plat_speed(&from);
        frames++;
        cpu += s.cpu;
        gpu += s.gpu;
        if (s.cpu > cpu_most) cpu_most = s.cpu;
        if (s.gpu > gpu_most) gpu_most = s.gpu;
    }
    Win *f = front();
    if (nwins < 6) { mode = show_always = 0; return; }
    show_always = 1;
    win_move(f, (int)(80 + 70 * sinf(t / 400.f)), (int)(50 + 24 * cosf(t / 310.f)));
    ptr_x = f->x + 100;
    ptr_y = f->y + 8;
    if (mode == 2 && frames % 6 == 0) { Event e = { .kind = E_KEY, .key = 'a' + frames / 6 % 26 }; win_event(order[nwins - 2], &e); }
    if (mode == 3) for (int i = 0; i < nwins; i++) order[i]->dirty = 1;
    if (t < 4600) return;
    part_end(names[mode - 1]);
    if (++mode <= 3) { part_begin(); return; }
    mode = show_always = 0;
    while (nwins && front()->app == &app_sheet) win_shut(front());
    write_report();
    redraw_mine();
    say("Done. The numbers are in the Speed window", 1);
}

static void six(const Args *a)
{
    (void)a;
    for (int i = nwins; i--;) if (strcmp(order[i]->app->title, "Speed")) { say("Close the other windows first", -1); return; }
    for (int i = 0; i < 6; i++) {
        if (!app_open(&app_sheet, NULL)) {
            while (nwins && front()->app == &app_sheet) win_shut(front());
            return;
        }
        win_move(front(), 8 + i * 26, 20 + i * 10);
    }
    mode = 1;
    part_begin();
}

// ---- the card
static struct { u32 ms_open, ms_write, ms_done, ms_cut; int why, left; } card;
static int card_runs;

static int card_work(void *a)
{
    (void)a;
    enum { BIG = 20 << 20, PIECE = 512 << 10, MID = 5 << 20 };
    static const char NAME[] = HOME_DIR "/speed.tmp";
    u8 *b = malloc(PIECE);
    if (!b) return 0;
    for (int i = 0; i < PIECE; i++) b[i] = i * 37;
    u32 t = plat_ms();
    Out *o = out_open(NAME, BIG);
    card.ms_open = plat_ms() - t;
    int ok = o != NULL;
    t = plat_ms();
    for (u32 at = 0; ok && at < BIG; at += PIECE) ok = out_write(o, b, PIECE);
    card.ms_write = plat_ms() - t;
    t = plat_ms();
    if (ok) ok = out_done(o);
    else if (o) out_drop(o);
    card.ms_done = plat_ms() - t;
    t = plat_ms();                      // the same for a file whose size nobody knows yet: 4 MB at a time, the rest cut off
    if (ok && (ok = (o = out_open(NAME, 0)) != NULL)) {
        for (u32 at = 0; ok && at < MID; at += PIECE) ok = out_write(o, b, PIECE);
        if (ok) ok = out_done(o);
        else out_drop(o);
    }
    card.ms_cut = plat_ms() - t;
    card.why = out_why();
    file_remove(NAME);
    free(b);
    return ok;
}

static void card_done(int ok, void *a)
{
    (void)a;
    card_runs = 0;
    char b[52];
    if (!ok) row("Writing 20 MB", 0, out_words(card.why));
    else {
        const float all = (card.ms_open + card.ms_write + card.ms_done) / 1000.f;
        snprintf(b, sizeof b, "%.1f MB a second, %.1f s in all", 20.97f / all, all);
        row("Writing 20 MB", 20.97f / all >= 3, b);
        snprintf(b, sizeof b, "room %.2f s, writing %.2f, closing %.2f", card.ms_open / 1000.f, card.ms_write / 1000.f, card.ms_done / 1000.f);
        row("  of that", -1, b);
        snprintf(b, sizeof b, "%.1f MB a second", 5.24f / (card.ms_cut / 1000.f));
        row("Size not known first", 5.24f / (card.ms_cut / 1000.f) >= 2, b);
    }
    write_report();
    redraw_mine();
    say(ok ? "Done. The card's numbers are in" : "The card test didn't finish", ok ? 1 : -1);
}

static void big_file(const Args *a)
{
    (void)a;
    u64 left, all;
    card_room(&left, &all);
    if (card_runs) return;
    if (left < 64u << 20) { say("The card needs 64 MB free for this", -1); return; }
    card_runs = beside(card_work, card_done, NULL);
    say("Writing 20 MB beside the desktop. Move something", 0);
}

// ------------------------------------------------------------------ the window
static float live;
static int tick_at;
static Speed last;

static int sp_tick(void *me)
{
    (void)me;
    if (mode || now - (u32)tick_at < 1000) return 0;
    tick_at = now;
    Speed s;
    plat_speed(&s);
    live = s.passed > last.passed ? (s.shown - last.shown) * 59.83f / (s.passed - last.passed) : 0;
    last = s;
    return 1;
}

static void sp_draw(void *me, Area a)
{
    (void)me;
    Memory m;
    char b[64];
    plat_memory(&m);
    text(10, 9, "Right now", INK, T_BOLD);
    snprintf(b, sizeof b, "%d frame%s a second. Nothing moving means nothing drawn", (int)(live + .5f), (int)(live + .5f) == 1 ? "" : "s");
    text(10, 24, b, INK, 0);
    snprintf(b, sizeof b, "Memory: %.1f of %.0f MB, pictures %.1f of %.0f, GPU %.1f", m.heap / 1048576.f, m.heap_max / 1048576.f, m.pics / 1048576.f, m.pics_max / 1048576.f, m.vram / 1048576.f);
    text(10, 38, b, INK, 0);
    rect(10, 51, a.w - 20, 1, SILVER2);
    text(10, 58, "Tests", INK, T_BOLD);
    if (!nrows) para(10, 73, "Six windows: puts the 3D slider's work on, moves and types by itself for 15 seconds.\nBig file: writes 20 MB and removes it again.", a.w - 20, DIM, 0, 13);
    for (int i = 0; i < nrows; i++) {
        const int y = 73 + i * 12;
        if (rows[i].ok >= 0) circle(13, y + 3, 3, rows[i].ok ? MINT : CORAL, INK);
        text(22, y, rows[i].what + (rows[i].what[0] == ' ' ? 2 : 0), rows[i].ok < 0 ? DIM : INK, 0);
        text_in(126, y, rows[i].is, rows[i].ok < 0 ? DIM : INK, 0, a.w - 132);
    }
}

static void sp_about(void *me, About *a)
{
    (void)me;
    strcpy(a->title, "Speed");
    a->line[0].what = "Good is";
    strcpy(a->line[0].is, "59 or more a second, and green dots");
    a->line[1].what = "Kept in";
    strcpy(a->line[1].is, "3ds/3ds-desktop/speed.txt, after each test");
    a->line[2].what = "3D";
    strcpy(a->line[2].is, "the six windows test draws both eyes by itself");
    a->lines = 3;
}

static int can_six(const Args *a) { (void)a; return !mode && !card_runs; }
static const Action a_six = { "six windows", "test {the speed|six windows}", NULL, can_six, six, 0 }, a_big = { "big file", "test the card", NULL, can_six, big_file, 0 };
static const Item items[] = { { "Six windows", &a_six, NULL }, { "Big file", &a_big, NULL } };
static const Menu menus[] = { { "Test", items, COUNT(items) } };
static const Button btns[] = { { "Six windows", BT_MAIN, &a_six }, { "Big file", BT_PLAIN, &a_big } };

const App app_speed = {
    .title = "Speed", .icon = IC_SPEED, .w = 330, .h = 196, .min_w = 330, .min_h = 196, .one = 1, .menus = menus, .nmenus = 1, .buttons = btns, .nbuttons = 2,
    .about = sp_about, .draw = sp_draw, .tick = sp_tick,
};
