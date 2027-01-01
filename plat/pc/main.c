// SPDX-License-Identifier: MIT
//
// Plays back what someone would press, and looks at what comes of it.
// Reads lines from stdin; see tools/pc-test/README.md for what they can be.
#include "pc.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static Input in;
static const char *out_dir = ".";
static int how, failures;

static int button_of(const char *s)
{
    static const char *const n[] = { "A", "B", "X", "Y", "L", "R", "START", "SELECT", "UP", "DOWN", "LEFT", "RIGHT" };
    for (int i = 0; i < 12; i++) if (!strcasecmp(s, n[i])) return 1 << i;
    fprintf(stderr, "no button %s\n", s);
    exit(2);
}

static void dots(void)                  // nothing undrawn may ever show
{
    for (int i = 0; i < 400 * 240; i++)
        for (int e = 0; e < 2; e++)
            if (pc_top[e][i] == 0xF83F || pc_top[e][i] == 0x07C1) { if (!pc_bad) { pc_bad = "a dot on the top screen that nobody drew"; fprintf(stderr, "BROKEN RULE: %s at %d %d\n", pc_bad, i % 400, i / 400); } return; }
    for (int i = 0; i < 320 * 240; i++) if (pc_bottom[i] == 0xF83F || pc_bottom[i] == 0x07C1) { if (!pc_bad) { pc_bad = "a dot on the bottom screen that nobody drew"; fprintf(stderr, "BROKEN RULE: %s at %d %d\n", pc_bad, i % 320, i / 320); } return; }
}

static void frames(int n) { while (n-- > 0 && how == GO_ON) { how = desk_frame(&in); dots(); } }

static void picture(const char *name)
{
    char p[512];
    snprintf(p, sizeof p, "%s/%s.ppm", out_dir, name);
    FILE *f = fopen(p, "wb");
    if (!f) { perror(p); exit(2); }
    fprintf(f, "P6\n400 480\n255\n");
    for (int y = 0; y < 480; y++)
        for (int x = 0; x < 400; x++) {
            const u16 c = y < 240 ? pc_top[0][y * 400 + x] : x >= 40 && x < 360 ? pc_bottom[(y - 240) * 320 + x - 40] : 1;
            const u8 b[3] = { (c >> 11 & 31) * 255 / 31, (c >> 6 & 31) * 255 / 31, (c >> 1 & 31) * 255 / 31 };
            fwrite(b, 1, 3, f);
        }
    fclose(f);
}

static void check(int ok, const char *what) { if (!ok) { failures++; printf("FAILED: %s\n", what); } }

// Ten minutes of someone with no idea what they are doing.
static void monkey(unsigned seed, int n)
{
    srand(seed);
    int wait = 0;
    for (int i = 0; i < n; i++) {
        if (how != GO_ON) {             // it let them leave: in again
            desk_end();
            how = GO_ON;
            if (!desk_begin()) { check(0, "it doesn't start again"); return; }
        }
        if (--wait < 0) {
            const int r = rand() % 100;
            wait = rand() % 20;
            in.held = 0;
            if (r < 30) in.held = B_A;
            else if (r < 34) in.held = B_L;
            else if (r < 39) in.held = B_Y;
            else if (r < 43) in.held = B_X, wait += rand() % 30;
            else if (r < 46) in.held = B_B;
            else if (r < 60) in.held = 256 << rand() % 4;
            else if (r < 62) in.held = B_L | B_R;
            else if (r < 64) in.held = B_SELECT, wait += rand() % 30;
            else if (r < 65) in.held = B_START;
            else if (r < 68) in.held = B_R;
            in.cx = rand() % 3 ? rand() % 313 - 156 : 0;
            in.cy = rand() % 3 ? rand() % 313 - 156 : 0;
            in.touch = rand() % 3 == 0;
            in.tx = rand() % 320;
            in.ty = rand() % 240;
            if (rand() % 40 == 0) in.slider = rand() % 101;
        }
        if (in.touch && rand() % 3 == 0) { in.tx = clamp(in.tx + rand() % 9 - 4, 0, 319); in.ty = clamp(in.ty + rand() % 9 - 4, 0, 239); }
        frames(1);
        if (rand() % 900 == 0 && how == GO_ON) {
            desk_pause();
            check(pc_pics_now() == 0, "a pause keeps pictures");
            const int k = rand() % 50;
            for (int j = 0; j < k; j++) plat_rest(16);
            desk_resume();
        }
        if (rand() % 2000 == 0) desk_sleep();
        if (rand() % 3000 == 0) pc_battery = rand() % 101;
        if (rand() % 1500 == 0) pc_full ^= 1;
        if (pc_bad) { printf("after %d frames, seed %u\n", i, seed); return; }
    }
}

int main(int argc, char **argv)
{
    if (argc > 1) snprintf(pc_root, sizeof pc_root, "%s", argv[1]);
    if (argc > 2) out_dir = argv[2];
    if (argc > 3) pc_cut = atoi(argv[3]);
    setvbuf(stdout, NULL, _IOLBF, 0);
    if (!desk_begin()) { printf("FAILED: it didn't start\n"); return 1; }
    char l[256], a[200];
    int x, y, n;
    unsigned seed;
    while (how == GO_ON && !pc_bad && fgets(l, sizeof l, stdin)) {
        l[strcspn(l, "\r\n")] = 0;
        if (!*l || *l == '#') continue;
        if (sscanf(l, "wait %d", &n) == 1) frames(n);
        else if (sscanf(l, "press %199s", a) == 1) { in.held |= button_of(a); frames(3); in.held &= ~button_of(a); frames(3); }
        else if (sscanf(l, "hold %199s", a) == 1) { in.held |= button_of(a); frames(2); }
        else if (sscanf(l, "release %199s", a) == 1) { in.held &= ~button_of(a); frames(2); }
        else if (sscanf(l, "to %d %d", &x, &y) == 2) { ptr_x = x; ptr_y = y; in.cx = 16; frames(1); in.cx = 0; frames(1); }
        else if (sscanf(l, "pad %d %d %d", &x, &y, &n) == 3) { in.cx = x; in.cy = y; frames(n); in.cx = in.cy = 0; }
        else if (sscanf(l, "tap %d %d", &x, &y) == 2) { in.touch = 1; in.tx = x; in.ty = y; frames(3); in.touch = 0; frames(3); }
        else if (sscanf(l, "touch %d %d %d", &x, &y, &n) == 3) { in.touch = 1; in.tx = x; in.ty = y; frames(n); }
        else if (!strcmp(l, "lift")) { in.touch = 0; frames(3); }
        else if (sscanf(l, "slider %d", &n) == 1) in.slider = n;
        else if (!strncmp(l, "type ", 5)) { for (const char *p = l + 5; *p; p++) { key_send(*p == '|' ? K_ENTER : *p); frames(2); } }
        else if (sscanf(l, "key %d", &n) == 1) { key_send(n); frames(2); }
        else if (sscanf(l, "open %199[^|]|%d", a, &n) >= 1) { app_open(app_named(a), NULL); frames(6); }
        else if (sscanf(l, "load %199[^\n]", a) == 1) { app_open(app_named("Notebook"), a); frames(6); }
        else if (sscanf(l, "list %199[^\n]", a) == 1) { Entry e[20]; printf("%d in %s\n", folder_list(a, e, 20), a); }
        else if (sscanf(l, "size %d %d", &x, &y) == 2) { win_size(front(), x, y); frames(3); }
        else if (sscanf(l, "place %d %d", &x, &y) == 2) { win_move(front(), x, y); frames(3); }
        else if (sscanf(l, "shot %199s", a) == 1) { frames(4); picture(a); }
        else if (!strcmp(l, "pause")) { desk_pause(); check(pc_pics_now() == 0, "a pause keeps pictures"); }
        else if (!strcmp(l, "resume")) desk_resume();
        else if (sscanf(l, "battery %d", &n) == 1) pc_battery = n;
        else if (sscanf(l, "full %d", &n) == 1) pc_full = n;
        else if (sscanf(l, "scarce %d", &n) == 1) pc_scarce = n;
        else if (sscanf(l, "windows %d", &n) == 1) { snprintf(a, sizeof a, "%d windows open, %d expected", nwins, n); check(nwins == n, a); }
        else if (sscanf(l, "asking %d", &n) == 1) check(asking() == n, l);
        else if (sscanf(l, "front %199[^\n]", a) == 1) { char b[300]; snprintf(b, sizeof b, "front is %s, not %s", front() ? front()->title : "nothing", a); check(front() && !strcmp(front()->title, a), b); }
        else if (sscanf(l, "file %199[^\n]", a) == 1) { char b[300]; snprintf(b, sizeof b, "no file %s", a); check(file_exists(a), b); }
        else if (sscanf(l, "still %d", &n) == 1) { const u32 was = pc_shown; frames(n); snprintf(a, sizeof a, "%u frames drawn while nothing moved", pc_shown - was); check(pc_shown == was, a); }
        else if (sscanf(l, "monkey %u %d", &seed, &n) == 2) monkey(seed, n);
        else if (!strcmp(l, "ops")) printf("ops %d\n", pc_ops);
        else if (!strcmp(l, "quit")) break;
        else if (!strcmp(l, "crash")) { fflush(stdout); _Exit(3); }     // no goodbye
        else { fprintf(stderr, "what is this? %s\n", l); return 2; }
    }
    pc_scarce = pc_full = 0;
    const int left = how;
    desk_end();
    if (pc_pics_now()) check(0, "pictures left behind at the end");
    printf("%s, left with %d, %zu KB at most, %zu bytes still held, %d steps on the card\n", failures || pc_bad ? "NOT GOOD" : "good", left, pc_most() >> 10, pc_heap_now(), pc_ops);
    return failures || pc_bad ? 1 : 0;
}
