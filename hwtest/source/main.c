// 3DS Desktop TEST 2: shows the new look on the real screens and measures what
// the plan still has to guess. It writes one small text file to the SD card.
#define _GNU_SOURCE
#include "draw.h"
#include "tests.h"
#include "nes.h"
#include "player.h"
#include <dirent.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <zlib.h>

#define ROWS 20

static void flip(void)
{
    gfxFlushBuffers();
    gfxSwapBuffers();
    gspWaitForVBlank();
}

static void copy_eyes(void)                     // the same picture for both eyes
{
    if (gfxIs3D()) memcpy(top_screen(GFX_RIGHT).px, top_screen(GFX_LEFT).px, 400 * 240 * 2);
}

// ---------------------------------------------------------------- the new look
static const char *const PACK[2] = { "romfs:/looks.bin", "romfs:/kit.bin" };  // kit.bin: only in builds made for Mason

static int has_kit(void)
{
    FILE *f = fopen(PACK[1], "rb");
    if (f) fclose(f);
    return f != NULL;
}

static int look(const char *pack, int at, u8 *pic)      // gives back how many there are
{
    const uLong T = 400 * 240 * 2, B = 320 * 240 * 2;
    FILE *f = fopen(pack, "rb");
    u32 n = 0, len = 0;
    if (!f) return 0;
    fread(&n, 4, 1, f);
    for (int i = 0; i <= at && i < (int)n; i++) { if (i) fseek(f, len, SEEK_CUR); fread(&len, 4, 1, f); }
    u8 *z = malloc(len);
    uLongf un = T + B;
    if (z && fread(z, 1, len, f) == len && uncompress(pic, &un, z, len) == Z_OK)
        for (int i = 0; i < 2; i++) {
            memcpy(top_screen(GFX_LEFT).px, pic, T);
            memcpy(bottom_screen().px, pic + T, B);
            flip();
        }
    free(z);
    fclose(f);
    return n;
}

static void looks(void)
{
    u8 *pic = malloc((400 + 320) * 240 * 2);
    const int kit = has_kit();
    int at = 0, draw = 1, n = 1, own = 0;
    while (pic && aptMainLoop()) {
        if (draw) n = look(PACK[own], at, pic), draw = 0;
        if (!n) break;
        hidScanInput();
        u32 k = hidKeysDown();
        if (k & KEY_B) break;
        if (k & (KEY_RIGHT | KEY_A | KEY_R | KEY_TOUCH)) at = (at + 1) % n, draw = 1;
        if (k & (KEY_LEFT | KEY_L)) at = (at + n - 1) % n, draw = 1;
        if ((k & KEY_Y) && kit) own ^= 1, draw = 1;
        gspWaitForVBlank();
    }
    free(pic);
}

// ------------------------------------------------------- pointer, pad and depth
static void feel(void)
{
    float x = 200, y = 120;
    touchPosition was = { 0, 0 };
    int held = 0, depth = 1, wx = 90, wy = 60, drag = 0, gx = 0, gy = 0, speed = 2;
    gfxSet3D(true);
    while (aptMainLoop()) {
        hidScanInput();
        u32 k = hidKeysDown(), h = hidKeysHeld();
        if (k & KEY_B) break;
        if (k & KEY_X) depth = depth == 6 ? 0 : depth + 1;
        if (k & KEY_Y) speed = speed == 4 ? 1 : speed + 1;
        circlePosition c;
        hidCircleRead(&c);
        if (abs(c.dx) > 15) x += c.dx * abs(c.dx) / 5200.f;       // gentle near the middle, quick at the edge
        if (abs(c.dy) > 15) y -= c.dy * abs(c.dy) / 5200.f;
        touchPosition t;
        hidTouchRead(&t);
        if (h & KEY_TOUCH) {
            if (held) { x += (t.px - was.px) * speed * .75f; y += (t.py - was.py) * speed * .75f; }
            was = t;
        }
        held = (h & KEY_TOUCH) != 0;
        x = x < 0 ? 0 : x > 399 ? 399 : x;
        y = y < 0 ? 0 : y > 239 ? 239 : y;
        int click = h & (KEY_A | KEY_L);
        if ((k & (KEY_A | KEY_L)) && x >= wx && x < wx + 220 && y >= wy && y < wy + 16) { drag = 1; gx = x - wx; gy = y - wy; }
        if (!click) drag = 0;
        if (drag) { wx = (int)x - gx; wy = (int)y - gy; if (wy < 18) wy = 18; }
        float s3 = osGet3DSliderState();
        for (int e = 0; e < 2; e++) {
            Canvas s = top_screen(e ? GFX_RIGHT : GFX_LEFT);
            int d = (int)(depth * s3 + .5f) * (e ? -1 : 1);
            rect(s, 0, 0, 400, 240, DESK);
            window(s, 20, 40, 200, 150, "Behind", 0);
            text(s, 30, 66, "This one stays at the glass.", DIM, 0, 1);
            window(s, wx + d, wy, 220, 130, "In front", 1);
            text(s, wx + d + 10, wy + 26, "Drag me by my title bar.", INK, 0, 1);
            text(s, wx + d + 10, wy + 42, "Slide the 3D switch up. Is the", INK, 0, 1);
            text(s, wx + d + 10, wy + 54, "text still easy to read?", INK, 0, 1);
            char l[48];
            snprintf(l, sizeof l, "Depth %d of 6", depth);
            text(s, wx + d + 10, wy + 78, l, BLUE, 1, 1);
            rect(s, 0, 0, 400, 17, PAPER);
            rect(s, 0, 17, 400, 1, INK);
            text(s, 8, 5, "Pointer and 3D", INK, 1, 1);
            pointer(s, (int)x + d, (int)y);
        }
        Canvas b = bottom_screen();
        rect(b, 0, 0, 320, 240, DECK);
        box(b, 4, 4, 312, 150, PAPER);
        text_c(b, 160, 72, "Slide the stylus here, like a laptop's pad", DIM, 0, 1);
        if (held) box(b, t.px - 4, t.py - 4, 9, 9, GOLD);
        char l[64];
        snprintf(l, sizeof l, "Y: pad speed, now %d of 4", speed);
        text(b, 10, 164, "Circle Pad: move        A or L: click and drag", INK, 0, 1);
        text(b, 10, 180, l, INK, 0, 1);
        text(b, 10, 196, "X: how deep the 3D goes", INK, 0, 1);
        text(b, 10, 212, "B: back", INK, 0, 1);
        flip();
    }
    gfxSet3D(false);
}

// ----------------------------------------------------------------- playing things
static void note(const char *a, const char *b, const char *c)
{
    for (int i = 0; i < 2; i++) {
        Canvas s = bottom_screen();
        rect(s, 0, 0, 320, 240, DECK);
        text_c(s, 160, 78, a, INK, 1, 1);
        text_c(s, 160, 102, b, INK, 0, 1);
        text_c(s, 160, 118, c, DIM, 0, 1);
        text_c(s, 160, 150, "A: go on", DIM, 0, 1);
        rect(top_screen(GFX_LEFT), 0, 0, 400, 240, DESK);
        copy_eyes();
        flip();
    }
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & (KEY_A | KEY_B | KEY_TOUCH)) break;
        gspWaitForVBlank();
    }
}

static void film(const char *path, int is3d)
{
    int shown, late;
    char a[64], b[64];
    if (!video_play(path, is3d, &shown, &late)) { note("That one didn't open", "It has to be MPEG-4 video in an .avi file,", "no wider than the screen."); return; }
    snprintf(a, sizeof a, "%d pictures shown", shown);
    snprintf(b, sizeof b, "%d of them came late", late);
    note(a, b, late * 50 > shown ? "That's too many. Tell me if you saw it." : "That's smooth.");
}

static void film_flat(void) { film("romfs:/clip.avi", 0); }
static void film_3d(void) { film("romfs:/clip-3d.avi", 1); }

static int ends(const char *s, const char *e) { size_t a = strlen(s), b = strlen(e); return a > b && !strcasecmp(s + a - b, e); }

static void from_card(void)                     // your own films and NES games
{
    static char name[64][160];
    int n = 0, at = 0, draw = 2;
    static const char *const dirs[2] = { "sdmc:/Videos", "sdmc:/roms/nes" }, *const kind[2] = { ".avi", ".nes" };
    for (int d = 0; d < 2; d++) {
        DIR *o = opendir(dirs[d]);
        for (struct dirent *e; o && n < 64 && (e = readdir(o));)
            if (ends(e->d_name, kind[d]) && snprintf(name[n], sizeof name[n], "%s/%s", dirs[d], e->d_name) < (int)sizeof name[n]) n++;
        if (o) closedir(o);
    }
    if (!n) { note("Nothing to play yet", "Put films in sd:/Videos and NES games in", "sd:/roms/nes, then come back here."); return; }
    while (aptMainLoop()) {
        hidScanInput();
        u32 k = hidKeysDown();
        if (k & KEY_B) break;
        if (k & KEY_DOWN) at = (at + 1) % n, draw = 2;
        if (k & KEY_UP) at = (at + n - 1) % n, draw = 2;
        if (k & KEY_A) {
            if (ends(name[at], ".nes")) {
                double fps = 0, worst = 0;
                char a[64], b[64];
                const char *bad = nes_play(name[at], &fps, &worst);
                snprintf(a, sizeof a, "Speed to spare: it could do %.0f a second", fps);
                snprintf(b, sizeof b, "and it needs 60. The slowest took %.1f ms.", worst);
                if (bad) note("That game didn't start", bad, "");
                else note("The NES works", a, b);
            } else film(name[at], strcasestr(name[at], "3d") != NULL);
            draw = 2;
        }
        if (!draw) { gspWaitForVBlank(); continue; }
        draw--;
        rect(top_screen(GFX_LEFT), 0, 0, 400, 240, DESK);
        text_c(top_screen(GFX_LEFT), 200, 112, "From your card", PAPER, 1, 2);
        Canvas b = bottom_screen();
        rect(b, 0, 0, 320, 240, DECK);
        for (int i = at / 12 * 12, y = 8; i < n && i < at / 12 * 12 + 12; i++, y += 17) {
            char t[48];
            snprintf(t, sizeof t, "%s", strrchr(name[i], '/') + 1);
            box(b, 8, y, 304, 16, i == at ? GOLD : PAPER);
            text(b, 14, y + 4, t, INK, 0, 1);
        }
        text_c(b, 160, 224, "A: play          B: back", DIM, 0, 1);
        flip();
    }
}

// ------------------------------------------------------------------ the report
static void draw_report(Canvas s, int from)
{
    static const u16 dot[3] = { SILVER, CORAL, MINT };
    rect(s, 0, 0, 400, 240, PAPER);
    text(s, 8, 4, "Results", INK, 1, 1);
    rect(s, 0, 14, 400, 1, INK);
    for (int i = from; i < nlines && i < from + ROWS; i++) {
        int y = 17 + (i - from) * 11;
        box(s, 6, y, 7, 7, dot[lines[i].ok + 1]);
        text(s, 18, y, lines[i].what, INK, 0, 1);
        text(s, 154, y, lines[i].got, DIM, 0, 1);
    }
}

static void progress(const char *now, int done, int total)
{
    for (int i = 0; i < 2; i++) {
        draw_report(top_screen(GFX_LEFT), nlines > ROWS ? nlines - ROWS : 0);
        Canvas b = bottom_screen();
        rect(b, 0, 0, 320, 240, DECK);
        text_c(b, 160, 80, now, INK, 1, 1);
        box(b, 40, 104, 240, 16, PAPER);
        rect(b, 41, 105, 238 * done / total, 14, GOLD);
        text_c(b, 160, 134, "This takes about two minutes.", DIM, 0, 1);
        flip();
    }
}

static void measure(void)
{
    tests_run(progress);
    int saved = report_save(), from = 0, draw = 2;
    while (aptMainLoop()) {
        hidScanInput();
        u32 k = hidKeysDown();
        if (k & (KEY_B | KEY_A)) break;
        if ((k & KEY_DOWN) && from + ROWS < nlines) from++, draw = 2;
        if ((k & KEY_UP) && from) from--, draw = 2;
        if (!draw) { gspWaitForVBlank(); continue; }
        draw--;
        draw_report(top_screen(GFX_LEFT), from);
        Canvas b = bottom_screen();
        rect(b, 0, 0, 320, 240, DECK);
        text_c(b, 160, 60, "All done", INK, 1, 2);
        text_c(b, 160, 92, "A photo of the top screen is all I need.", INK, 0, 1);
        text_c(b, 160, 108, saved ? "It is also on the card: 3ds-desktop-test.txt" : "I couldn't write it to the SD card.", DIM, 0, 1);
        text_c(b, 160, 140, "Up and down: scroll       B: back", DIM, 0, 1);
        flip();
    }
}

// -------------------------------------------------------------------- the menu
int main(void)
{
    gfxInit(GSP_RGB565_OES, GSP_RGB565_OES, false);
    romfsInit();
    const int kit = has_kit();
    const struct { const char *name, *why; void (*run)(void); } item[] = {
        { "Play the video", "Ten seconds, the same clip as on your phone", film_flat },
        { "Play the video in 3D", "Slide the 3D switch up", film_3d },
        { "Play from your card", "Your films and NES games", from_card },
        { "Pointer and 3D", "How it feels to move, click and drag", feel },
        { "See the new look", kit ? "Y swaps to the Ostie Works font and back" : "The mockups, dot for dot", looks },
        { "Measure everything", "About two minutes, then take a photo", measure },
    };
    const int ITEMS = sizeof item / sizeof *item;
    int at = 0, draw = 2;
    while (aptMainLoop()) {
        hidScanInput();
        u32 k = hidKeysDown();
        int go = -1;
        if (k & KEY_START) break;
        if (k & KEY_DOWN) at = (at + 1) % ITEMS, draw = 2;
        if (k & KEY_UP) at = (at + ITEMS - 1) % ITEMS, draw = 2;
        if (k & KEY_A) go = at;
        if (k & KEY_TOUCH) {
            touchPosition t;
            hidTouchRead(&t);
            int i = (t.py - 6) / 36;
            if (i >= 0 && i < ITEMS) go = at = i;
        }
        if (go >= 0) {
            item[go].run();
            draw = 2;
        }
        if (!draw) { gspWaitForVBlank(); continue; }
        draw--;
        Canvas s = top_screen(GFX_LEFT), b = bottom_screen();
        rect(s, 0, 0, 400, 240, DESK);
        window(s, 50, 50, 300, 130, "3DS Desktop TEST 2", 1);
        text_c(s, 200, 84, "Hello again, XL!", INK, 1, 2);
        text_c(s, 200, 112, "New video, steadier sound, and a first NES.", INK, 0, 1);
        text_c(s, 200, 128, "Nothing on your 3DS is changed. Measuring saves a small", DIM, 0, 1);
        text_c(s, 200, 140, "text file on the SD card and opens three websites.", DIM, 0, 1);
        text_c(s, 200, 160, "START: leave", DIM, 0, 1);
        if (kit) text_c(s, 200, 200, "The Ostie Works fonts in this program aren't under MIT.", PAPER, 0, 1);
        copy_eyes();
        rect(b, 0, 0, 320, 240, DECK);
        for (int i = 0; i < ITEMS; i++) {
            int y = 6 + i * 36;
            box(b, 8, y, 304, 32, i == at ? GOLD : PAPER);
            text(b, 20, y + 6, item[i].name, INK, 1, 1);
            text(b, 20, y + 18, item[i].why, i == at ? INK : DIM, 0, 1);
        }
        text_c(b, 160, 226, "Tap one, or use the D-pad and A", DIM, 0, 1);
        flip();
    }
    romfsExit();
    gfxExit();
    return 0;
}
