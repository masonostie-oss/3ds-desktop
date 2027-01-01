// SPDX-License-Identifier: MIT
//
// Settings. Every change shows right away and is saved by itself.
#include "desk.h"
#include "pointers.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { P_LOOK, P_SOUND, P_DEPTH, P_BUTTONS, P_CARD, P_ABOUT, PAGES };
static const char *const pages[PAGES] = { "Look", "Sound", "3D and pointer", "Buttons", "Card", "About" };
enum { ID_PAGE = 1, ID_THEME = 10, ID_WALL = 20, ID_POINTER, ID_LIGHTS, ID_CLOCK, ID_SOUND = 30, ID_TUNE = 40, ID_DEPTH = 50, ID_LIFT = 60, ID_MOVE = 61, ID_PAD = 70, ID_TOUCH = 80, ID_CRASH = 90 };

typedef struct { int page; Settings was; u64 left, all; } Me;

static const char *const walls[4] = { "Plain", "Hills", "Dots", "Squares" };
static const char *const lights[2] = { "Traffic lights", "Plain squares" };
static const char *const clocks[2] = { "12 hours", "24 hours" };
static const char *const onoff[2] = { "Off", "On" };
static const char *const lifts[3] = { "Front window, pointer", "Only the pointer", "A stair of windows" };
static const char *const tunes[4] = { "Surprise me", "Sunrise", "Night owl", "First chime" };
static const char *const depths[7] = { "Off", "1", "2", "3", "4", "5", "6" }, *const four[4] = { "1", "2", "3", "4" }, *const movers[3] = { "Circle Pad", "Touch pad", "Both" };

static void *st_open(const char *f)
{
    (void)f;
    Me *m = calloc(1, sizeof *m);
    if (m) { m->was = set; card_room(&m->left, &m->all); }
    return m;
}

static void pick(int x, int y, const char *what, const char *is, int id)     // a button that goes to the next one
{
    text(x, y + 6, what, INK, T_BOLD);
    button(x + 88, y, 144, 20, is, BT_PLAIN, id);
}

static void st_draw(void *me, Area a)
{
    Me *m = me;
    char b[80];
    for (int i = 0; i < PAGES; i++) {
        const int on = i == m->page;
        rect(0, i * 21, 86, 21, on ? HI : pressed(ID_PAGE + i) ? SILVER : SIDE);
        text_in(7, i * 21 + 7, pages[i], on ? HIINK : INK, on ? T_BOLD : 0, 78);
        spot(0, i * 21, 86, 21, ID_PAGE + i);
    }
    rect(0, PAGES * 21, 86, a.h - PAGES * 21, SIDE);
    rect(86, 0, 1, a.h, INK);
    const int x = 96;
    switch (m->page) {
    case P_LOOK:
        text(x, 9, "Theme", INK, T_BOLD);
        for (int t = 0; t < TH_N; t++) {
            const int xx = x + t * 59;
            rbox(xx, 21, 54, 34, theme_peek(t, R_DESK), INK, BY_SIZE);
            rect(xx + 3, 22, 48, 5, theme_peek(t, R_BAR));
            rect(xx + 12, 32, 28, 17, theme_peek(t, R_PAPER));
            rect(xx + 12, 32, 28, 4, theme_peek(t, R_HI));
            rect(xx + 34, 43, 4, 4, theme_peek(t, R_GOLD));
            if (t == set.theme) { frame(xx - 2, 19, 58, 38, HI); frame(xx - 3, 18, 60, 40, HI); }
            text(xx + 27, 62, theme_names[t], INK, T_MID | (t == set.theme ? T_BOLD : 0));
            spot(xx, 19, 56, 52, ID_THEME + t);
        }
        pick(x, 79, "Wallpaper", walls[set.wall], ID_WALL);
        pick(x, 104, "Pointer", pointers[set.pointer].name, ID_POINTER);
        pick(x, 129, "Window buttons", lights[set.lights], ID_LIGHTS);
        pick(x, 154, "Clock", clocks[set.clock24], ID_CLOCK);
        break;
    case P_SOUND:
        text(x, 9, "Sounds", INK, T_BOLD);
        choices(x, 20, 232, onoff, 2, set.sound, ID_SOUND);
        text(x, 53, "When it starts", INK, T_BOLD);
        for (int i = 0; i < 4; i++) button(x + i % 2 * 116, 64 + i / 2 * 24, 113, 20, tunes[i], i == set.startup ? BT_MAIN : BT_PLAIN, ID_TUNE + i);
        para(x, 122, "The Ostie Works tunes, played by a little three-voice sound chip. Tap one to hear it.", 226, DIM, 0, 12);
        break;
    case P_DEPTH:
        text(x, 9, "3D depth, with the slider all the way up", INK, T_BOLD);
        choices(x, 20, 234, depths, 7, set.depth, ID_DEPTH);
        text(x, 53, "Comes forward", INK, 0);
        button(x + 88, 46, 144, 20, lifts[set.lift], BT_PLAIN, ID_LIFT);
        rect(x, 75, 229, 1, SILVER2);
        text(x, 84, "Move the pointer with", INK, T_BOLD);
        choices(x, 95, 234, movers, 3, set.move, ID_MOVE);
        text(x, 128, "Circle Pad speed", set.move == MOVE_TOUCH ? DIM : INK, 0);
        choices(x + 104, 121, 131, four, 4, set.pad_speed, ID_PAD);
        text(x, 153, "Touch pad speed", set.move == MOVE_PAD ? DIM : INK, 0);
        choices(x + 104, 146, 131, four, 4, set.touch_speed, ID_TOUCH);
        break;
    case P_BUTTONS: {
        static const char *const l[][2] = { { "A or L", "click, twice to open, hold to drag" }, { "B", "back" }, { "X", "next window, hold for all" }, { "Y", "options" },
            { "D-pad", "jump, or move in your text" }, { "R + Circle Pad", "scroll" }, { "L + R", "a picture of both screens" }, { "SELECT", "Keys or App, hold for PopPol" },
            { "START", "leave, restart, switch off" }, { "HOME", "Nintendo's menu, for now" } };
        for (int i = 0; i < COUNT(l); i++) { text(x, 10 + i * 16, l[i][0], INK, T_BOLD); text(x + 84, 10 + i * 16, l[i][1], INK, 0); }
        break;
    }
    case P_CARD: {
        text(x, 9, "SD Card", INK, T_BOLD);
        const u64 used = m->all - m->left;
        rect(x, 22, 229, 22, INK);
        rect(x + 1, 23, 227, 20, PAPER);
        if (m->all) rect(x + 1, 23, (int)(used * 227 / m->all), 20, HI);
        snprintf(b, sizeof b, "%.1f GB in all", (double)m->all / 1e9);
        text(x, 54, b, INK, 0);
        snprintf(b, sizeof b, "%.1f GB free", (double)m->left / 1e9);
        text(x + 229, 54, b, INK, T_RIGHT);
        para(x, 78, "Notes go in Documents and screenshots in Pictures. The desktop's own things are in 3ds/3ds-desktop.", 226, DIM, 0, 12);
        break;
    }
    case P_ABOUT: {
        icon(IC_POPPOL, x, 10);
        text(x + 34, 12, "3DS Desktop " VERSION, INK, T_BOLD);
        text(x + 34, 25, "Build 1, the shell. Made by Ostie Works", DIM, 0);
        Memory k;
        plat_memory(&k);
        snprintf(b, sizeof b, "Runs as: %s", plat_name());
        text(x, 46, b, INK, 0);
        snprintf(b, sizeof b, "Windows: %d of 8 open", nwins);
        text(x, 60, b, INK, 0);
        snprintf(b, sizeof b, "Memory: %.1f MB in use, never more than 20", (k.heap + k.pics) / 1048576.f);
        text(x, 74, b, INK, 0);
        int y = para(x, 92, "MIT licence. With libctru, citro2d, citro3d and zlib.", 226, DIM, 0, 12);
        if (fonts_are_ours()) y = para(x, y, "The Ostie Works fonts in this program aren't under MIT.", 226, DIM, 0, 12);
        button(x, 146, 144, 20, "Try the crash page", BT_PLAIN, ID_CRASH);
        break;
    }
    }
}

static void crash_answer(int which, void *a) { (void)a; if (!which) plat_crash_test(); }

static int st_event(void *me, const Event *e)
{
    Me *m = me;
    const int i = e->id;
    if ((e->kind != E_CLICK && e->kind != E_DOUBLE) || !i) return 0;
    const Settings old = set;
    if (i >= ID_PAGE && i < ID_PAGE + PAGES) { m->page = i - ID_PAGE; if (m->page == P_CARD) card_room(&m->left, &m->all); deck_dirty(); return 1; }
    if (i >= ID_THEME && i < ID_THEME + TH_N) set.theme = i - ID_THEME;
    else if (i == ID_WALL) set.wall = (set.wall + 1) % 4;
    else if (i == ID_POINTER) set.pointer = (set.pointer + 1) % 3;
    else if (i == ID_LIGHTS) set.lights ^= 1;
    else if (i == ID_CLOCK) set.clock24 ^= 1;
    else if (i == ID_SOUND || i == ID_SOUND + 1) set.sound = i - ID_SOUND;
    else if (i >= ID_TUNE && i < ID_TUNE + 4) { set.startup = i - ID_TUNE; if (set.startup) plat_sound(SND_SUNRISE + set.startup - 1); }
    else if (i >= ID_DEPTH && i < ID_DEPTH + 7) set.depth = i - ID_DEPTH;
    else if (i == ID_LIFT) set.lift = (set.lift + 1) % 3;
    else if (i >= ID_MOVE && i < ID_MOVE + 3) set.move = i - ID_MOVE;
    else if (i >= ID_PAD && i < ID_PAD + 4) set.pad_speed = i - ID_PAD;
    else if (i >= ID_TOUCH && i < ID_TOUCH + 4) set.touch_speed = i - ID_TOUCH;
    else if (i == ID_CRASH) {
        static const char *const b[] = { "Show it" };
        ask(IC_SETTINGS, "Stop the desktop on purpose?", "It shows the page you get when something goes wrong. Nothing is lost: press A there and it starts again.", b, 1, crash_answer, NULL);
    }
    if (memcmp(&old, &set, sizeof set)) { settings_apply(); settings_changed(); }
    return 1;
}

static void st_about(void *me, About *a)
{
    const Me *m = me;
    static const char *const about[PAGES] = { "Changes show right away and are saved by themselves.", "It never starts with the same tune twice in a row.",
        "With the slider down it's all flat, and saves battery.", "While the keys show, the D-pad moves in your text.",
        "Files get their whole room first, so saving is quick.", "The Speed app shows what the desktop costs." };
    snprintf(a->title, sizeof a->title, "%s", pages[m->page]);
    a->line[0].what = "";
    snprintf(a->line[0].is, 64, "%s", about[m->page]);
    a->lines = 1;
}

static void put(const Settings *s) { const u8 t = set.last_tune; set = *s; set.last_tune = t; settings_apply(); settings_changed(); win_redraw(); }
static void k_undo(const Args *a) { put(&((Me *)a->me)->was); }
static int can_undo(const Args *a) { return memcmp(&((Me *)a->me)->was, &set, sizeof set) != 0; }
static void k_normal(const Args *a) { (void)a; put(&set_normal); }
static void k_done(const Args *a) { (void)a; win_close(); }
static const Action a_undo = { "undo settings", NULL, NULL, can_undo, k_undo, 0 }, a_normal = { "back to normal", "put the settings back to normal", NULL, NULL, k_normal, 1 }, a_done = { "done", NULL, NULL, NULL, k_done, 0 };
static const Button btns[] = { { "Undo", BT_PLAIN, &a_undo }, { "Back to normal", BT_PLAIN, &a_normal }, { "Done", BT_MAIN, &a_done } };

const App app_settings = {
    .title = "Settings", .icon = IC_SETTINGS, .w = 340, .h = 202, .min_w = 340, .min_h = 202, .one = 1, .buttons = btns, .nbuttons = 3, .about = st_about,
    .open = st_open, .close = free, .draw = st_draw, .event = st_event,
};
