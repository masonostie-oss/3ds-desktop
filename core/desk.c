// SPDX-License-Identifier: MIT
//
// One turn of the desktop: what was pressed, what that means, and what has to
// be drawn because of it.
#include "desk.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

u32 now;
int leaving, pics_changed, show_always;

static u32 was_held, down, held;
static int was_touch, fresh_start;
static enum { D_NONE, D_MOVE, D_SIZE, D_APP } drag;
static int grab_x, grab_y, drag_to;
static u32 tap_ms;
static int tap_x, tap_y;
static int again_b;                     // the D-pad button that repeats
static u32 again_ms;
static u32 x_ms, sel_ms;
static int x_step, x_used, sel_used;
static float scrolled;

// -------------------------------------------------------- starting and stopping
#define STARTS  HOME_DIR "/starting.txt"
#define BACKUPS HOME_DIR "/backup"
#define CRASH   HOME_DIR "/crash.txt"

static int starts_left = 1;             // not yet said that this start went well

static int starts_done(void *a) { (void)a; return save_now(STARTS, "0\n", 2); }

static void bring_back(void)            // notes that were never saved, after a crash or a flat battery
{
    Entry e[WINS];
    const int n = folder_list(BACKUPS, e, WINS);
    for (int i = 0; i < n; i++) {
        char p[sizeof BACKUPS + sizeof e[i].name + 1];
        snprintf(p, sizeof p, BACKUPS "/%s", e[i].name);
        if (!e[i].folder) app_open(app_named("Notebook"), p);
    }
    if (n) say("What you hadn't saved last time is back", 0);
}

static void plain_answer(int which, void *a)
{
    (void)a;
    if (which == 1) { set = set_normal; theme_apply(set.theme); top_dirty(); deck_dirty(); settings_changed(); }
    if (which == 2) leaving = LEAVE;
    else { settings_load(); top_dirty(); deck_dirty(); bring_back(); }
}

int desk_begin(void)
{
    now = plat_ms();
    leaving = 0;
    set = set_normal;
    theme_apply(set.theme);
    folder_make("/3ds");
    folder_make(HOME_DIR);
    folder_make(BACKUPS);
    char *s = file_read(STARTS, NULL, 64);
    const int bad = s ? clamp(atoi(s), 0, 9) : 0;
    free(s);
    char n[8];
    snprintf(n, sizeof n, "%d\n", bad + 1);
    save_now(STARTS, n, strlen(n));     // taken back once the desktop has run for a few seconds
    fresh_start = starts_left = 1;
    if (bad < 2) settings_load();
    if (!top_begin() || !deck_begin()) return 0;
    top_tick();
    if (bad >= 2) {
        static const char *const b[] = { "Try again", "Fresh settings", "Leave" };
        ask(IC_SETTINGS, "The desktop stopped twice while starting", "Nothing of yours is lost. Trying again is fine. If it keeps happening, start without your settings.", b, 3, plain_answer, NULL);
        return 1;
    }
    if (file_exists(CRASH)) {
        char *t = file_read(CRASH, NULL, 4096);
        if (t) save_now(HOME_DIR "/last crash.txt", t, strlen(t));
        free(t);
        file_remove(CRASH);
        say("It stopped last time. A photo of that page helps to fix it", 0);
    }
    bring_back();
    if (set.sound) {
        // never the same tune twice in a row
        srand(now + bad);
        if (set.startup) set.last_tune = set.startup - 1;
        else set.last_tune = (set.last_tune + 1 + rand() % 2) % 3;
        plat_sound(SND_SUNRISE + set.last_tune);
        settings_changed();
    }
    return 1;
}

static void back_up(void)
{
    jobs_finish(2000);
    for (int i = 0; i < nwins; i++)
        if (order[i]->app->backup) { cur = order[i]; cur->app->backup(cur->me); cur = NULL; }
}

void desk_pause(void)
{
    back_up();
    drag = D_NONE;
    top_forget();
    deck_forget();
}

void desk_resume(void)
{
    top_begin();
    deck_begin();
    for (int i = 0; i < nwins; i++) order[i]->dirty = 1;
    fresh_start = 1;
}

void desk_sleep(void) { back_up(); }

void desk_low_battery(int pct)
{
    back_up();
    say(pct <= 5 ? "Please charge the 3DS. Your work is backed up" : "The battery is getting low", -1);
}

void desk_end(void)
{
    if (leaving > 0) while (nwins) win_shut(front());
    else back_up();                     // we are being closed: what isn't saved comes back at the next start
    jobs_finish(10000);
    if (starts_left) starts_done(NULL);
    top_forget();
    deck_forget();
}

static void leave_answer(int which, void *a)
{
    (void)a;
    leaving = which == 0 ? LEAVE : which == 1 ? RESTART : which == 2 ? SWITCH_OFF : 0;
    if (!leaving) return;
    const int how = leaving;
    for (int i = 0; i < nwins; i++)
        if (order[i]->app->unsaved && order[i]->app->unsaved(order[i]->me)) { leaving = -how; close_all(); return; }
}

void leave_ask(void)
{
    if (leaving < 0) { leaving = nwins ? 0 : -leaving; return; }     // everything was asked about and closed
    static const char *const b[] = { "Leave", "Restart", "Switch off" };
    ask(IC_SETTINGS, "Leave the desktop?", "Leave goes back to where you started it from. Anything that isn't saved is asked about first.", b, 3, leave_answer, NULL);
}

// ----------------------------------------------------------------- the pointer
static void click(int options)
{
    const int x = (int)ptr_x, y = (int)ptr_y;
    if (options) { desk_options(x, y); return; }
    if (menu_click(x, y)) return;
    Win *w = win_at(x, y);
    if (!w) { desk_click(x, y, 0); return; }
    win_raise(w);
    const int part = win_part(w, x, y);
    const int twice = now - tap_ms < 400 && abs(x - tap_x) < 6 && abs(y - tap_y) < 6;
    tap_ms = twice ? 0 : now;
    tap_x = x;
    tap_y = y;
    grab_x = x - w->x;
    grab_y = y - w->y;
    drag_to = 0;
    if (part == P_CLOSE) win_ask_shut(w);
    else if (part == P_BACK) win_to_back(w);
    else if (part == P_FILL || (part == P_TITLE && twice)) win_fit(w, FULL);
    else if (part == P_TITLE) drag = D_MOVE;
    else if (part == P_GRIP) { drag = D_SIZE; grab_x = w->w - grab_x; grab_y = w->h - grab_y; }
    else {
        Event e = { .kind = twice ? E_DOUBLE : E_CLICK, .x = x, .y = y };
        drag = D_APP;
        win_event(w, &e);
    }
}

void tap_click(void) { if (!asking()) { click(0); drag = D_NONE; } }

static void drag_on(void)
{
    Win *w = front();
    const int x = (int)ptr_x, y = (int)ptr_y;
    if (!w) { drag = D_NONE; return; }
    if (drag == D_MOVE) {
        if (w->fit != FREE) {                       // pulled out of its half: its own size again, under the pointer
            if (abs(x - w->x - grab_x) + abs(y - w->y - grab_y) < 8) return;
            const int wide = w->w;
            win_fit(w, FREE);
            grab_x = grab_x * w->w / wide;
        }
        win_move(w, x - grab_x, y - grab_y);
        const int at = w->app->min_w > TOP_W / 2 ? FREE : x <= 2 ? HALF_LEFT : x >= TOP_W - 3 ? HALF_RIGHT : FREE;
        if (at != drag_to) drag_to = snap_hint = at;
    } else if (drag == D_SIZE) win_size(w, x - w->x + grab_x, y - w->y + grab_y);
    else {
        Event e = { .kind = E_DRAG, .x = x, .y = y };
        win_event(w, &e);
    }
}

static void drag_end(void)
{
    Win *w = front();
    if (w && drag == D_MOVE && drag_to) { win_fit(w, drag_to); }
    if (w && drag == D_APP) {
        Event e = { .kind = E_DROP, .x = (int)ptr_x, .y = (int)ptr_y };
        win_event(w, &e);
    }
    drag = D_NONE;
    drag_to = snap_hint = 0;
}

static void move(const Input *in, float dt)
{
    static const float speed[4] = { .6f, 1.f, 1.5f, 2.1f };
    if ((held & B_R) && abs(in->cy) > 20) {         // R and the Circle Pad: scroll what is under the pointer
        scrolled += in->cy * abs(in->cy) * dt / 2200;
        const int d = (int)scrolled;
        Win *w = win_at((int)ptr_x, (int)ptr_y);
        if (w && d) { Event e = { .kind = E_SCROLL, .y = -d }; win_event(w, &e); }
        scrolled -= d;
        return;
    }
    if (set.move != MOVE_TOUCH) {
        const float k = speed[set.pad_speed] * dt / 5200.f;     // gentle near the middle, quick at the edge, as in TEST 1
        if (abs(in->cx) > 15) ptr_x += in->cx * abs(in->cx) * k;
        if (abs(in->cy) > 15) ptr_y -= in->cy * abs(in->cy) * k;
    }
}

// The D-pad jumps to the nearest thing you can press that way.
static void jump(int dx, int dy)
{
    static Spot s[120];
    const int n = top_spots(s, COUNT(s));
    int best = 1 << 30, bx = 0, by = 0;
    for (int i = 0; i < n; i++) {
        const int cx = s[i].x + s[i].w / 2, cy = s[i].y + s[i].h / 2, vx = cx - (int)ptr_x, vy = cy - (int)ptr_y;
        const int along = vx * dx + vy * dy, side = abs(dx ? vy : vx);
        if (along < 4 || (side > along * 3 && side > 12)) continue;
        const int cost = along + side * 3;
        if (cost < best) { best = cost; bx = cx; by = cy; }
    }
    if (best < 1 << 30) { ptr_x = bx; ptr_y = by; }
}

static void arrows(void)
{
    const u32 pad = B_UP | B_DOWN | B_LEFT | B_RIGHT;
    int b = 0;
    if (down & pad) { b = down & pad; again_b = b; again_ms = now + 350; }
    else if ((held & again_b) && again_b && (s32)(now - again_ms) >= 0) { b = again_b; again_ms = now + 70; }
    if (!(held & pad)) again_b = 0;
    if (!b) return;
    const Win *w = front();
    if (tab == TAB_KEYS && w && w->app->nkeys && !menu_open()) {
        key_send(b & B_LEFT ? K_LEFT : b & B_RIGHT ? K_RIGHT : b & B_UP ? K_UP : K_DOWN);
        return;
    }
    jump((b & B_RIGHT ? 1 : 0) - (b & B_LEFT ? 1 : 0), b & (B_LEFT | B_RIGHT) ? 0 : b & B_DOWN ? 1 : -1);
}

static void buttons(void)
{
    if (drag && !(held & (B_A | B_L))) drag_end();
    if ((held & (B_L | B_R)) == (B_L | B_R) && (down & (B_L | B_R))) { drag = D_NONE; snap_hint = drag_to = 0; shot_ask(); return; }
    if (deck_button(down)) return;
    if (down & (B_A | B_L)) click(0);
    if (down & B_Y) click(1);
    if ((down & B_B) && menu_open()) menu_shut();
    if (down & B_START) leave_ask();
    arrows();

    if (down & B_X) { x_used = 0; if (now - x_ms > 900) x_step = 0; x_ms = now; }
    if ((held & B_X) && !x_used && now - x_ms > 400) { x_used = 1; deck_windows(1); }
    if (!(held & B_X) && (was_held & B_X) && !x_used && nwins > 1) {    // the one before; again soon after, the one before that
        x_step = x_step % (nwins - 1) + 1;
        win_raise(order[nwins - 1 - x_step]);
        x_ms = now;
    }
    if (down & B_SELECT) { sel_ms = now; sel_used = 0; }
    if ((held & B_SELECT) && !sel_used && now - sel_ms > 400) { sel_used = 1; tab = TAB_POPPOL; deck_windows(0); }
    if (!(held & B_SELECT) && (was_held & B_SELECT) && !sel_used) { tab = tab == TAB_KEYS ? TAB_APP : TAB_KEYS; deck_windows(0); }
}

// ---------------------------------------------------------------- one turn
int desk_frame(const Input *real)
{
    static u32 last;
    static Sprite old[2][40];
    static int old_n[2], old_eyes, old_pics;
    Input in = *real;
    now = plat_ms();
    const float dt = last ? clamp(now - last, 8, 50) / 16.7f : 1;
    last = now;
    jobs_tick();
    if (bench_running()) bench_tick(&in);
    held = in.held;
    down = held & ~was_held;
    top_tick();
    settings_tick();
    if (starts_left && now > 5000 && !asking()) { starts_left = 0; beside(starts_done, NULL, NULL); }

    deck_touch(&in, was_touch);
    const float px0 = ptr_x, py0 = ptr_y;
    move(&in, dt);
    ptr_x = ptr_x < 0 ? 0 : ptr_x > TOP_W - 1 ? TOP_W - 1 : ptr_x;
    ptr_y = ptr_y < 0 ? 0 : ptr_y > TOP_H - 1 ? TOP_H - 1 : ptr_y;
    buttons();
    if (drag && (px0 != ptr_x || py0 != ptr_y)) drag_on();
    menu_hover((int)ptr_x, (int)ptr_y);
    was_held = held;
    was_touch = in.touch;

    for (int i = 0; i < nwins; i++) {
        Win *w = order[i];
        if (!w->app->tick) continue;
        cur = w;
        if (w->app->tick(w->me) && cur == w) w->dirty = 1;
        cur = NULL;
        if (order[i] != w) break;       // it closed itself
    }

    const int depth = (set.depth * in.slider + 50) / 100;
    const int again = shot_tick();
    if (deck_draw()) top_draw();        // what didn't get a board this time gets one in the next frame
    Sprite s[2][40];
    memset(s, 0, sizeof s);
    const int n[2] = { top_scene(s[0]), deck_scene(s[1]) }, eyes = depth ? 2 : 1;
    for (int i = 0; i < n[0]; i++) s[0][i].lift *= depth;
    if (again || show_always || fresh_start || pics_changed != old_pics || eyes != old_eyes || n[0] != old_n[0] || n[1] != old_n[1] ||
        memcmp(s[0], old[0], n[0] * sizeof *s[0]) || memcmp(s[1], old[1], n[1] * sizeof *s[1])) {
        plat_show(s[0], n[0], s[1], n[1], eyes);
        memcpy(old, s, sizeof s);
        memcpy(old_n, n, sizeof n);
        old_eyes = eyes;
        old_pics = pics_changed;
        fresh_start = 0;
    } else plat_idle();
    return leaving > 0 ? leaving : GO_ON;
}
