// 3DS Desktop TEST 1: shows the new look on the real screens and measures what
// the plan still has to guess. It writes one small text file to the SD card.
#include "draw.h"
#include "tests.h"
#include "video.h"
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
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
static void looks(void)
{
    FILE *f = fopen("romfs:/looks.bin", "rb");
    u32 n = 0, off[32], len[32];
    if (!f) return;
    fread(&n, 4, 1, f);
    if (n > 32) n = 32;
    for (u32 i = 0; i < n; i++) { fread(&len[i], 4, 1, f); off[i] = ftell(f); fseek(f, len[i], SEEK_CUR); }
    const uLong T = 400 * 240 * 2, B = 320 * 240 * 2;
    u8 *pic = malloc(T + B);
    int at = 0, draw = 1;
    while (pic && aptMainLoop()) {
        hidScanInput();
        u32 k = hidKeysDown();
        if (k & KEY_B) break;
        if (k & (KEY_RIGHT | KEY_A | KEY_R | KEY_TOUCH)) at = (at + 1) % n, draw = 1;
        if (k & (KEY_LEFT | KEY_L)) at = (at + n - 1) % n, draw = 1;
        if (draw) {
            u8 *z = malloc(len[at]);
            uLongf un = T + B;
            fseek(f, off[at], SEEK_SET);
            if (z && fread(z, 1, len[at], f) == len[at] && uncompress(pic, &un, z, len[at]) == Z_OK)
                for (int i = 0; i < 2; i++) {
                    memcpy(top_screen(GFX_LEFT).px, pic, T);
                    memcpy(bottom_screen().px, pic + T, B);
                    flip();
                }
            free(z);
            draw = 0;
        }
        gspWaitForVBlank();
    }
    free(pic);
    fclose(f);
}

// ------------------------------------------------------- pointer, pad and depth
static void feel(void)
{
    float x = 200, y = 120;
    touchPosition was = { 0, 0 };
    int held = 0, depth = 3, wx = 90, wy = 60, drag = 0, gx = 0, gy = 0, speed = 2;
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
        text_c(b, 160, 134, "This takes about a minute.", DIM, 0, 1);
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
    static const struct { const char *name, *why; void (*run)(void); } item[] = {
        { "See the new look", "The mockups, dot for dot on your screens", looks },
        { "Pointer and 3D", "How it feels to move, click and drag", feel },
        { "Play the test video", "Ten seconds of owl, with a tune", NULL },
        { "Measure everything", "About a minute, then take a photo", measure },
    };
    int at = 0, draw = 2;
    while (aptMainLoop()) {
        hidScanInput();
        u32 k = hidKeysDown();
        int go = -1;
        if (k & KEY_START) break;
        if (k & KEY_DOWN) at = (at + 1) % 4, draw = 2;
        if (k & KEY_UP) at = (at + 3) % 4, draw = 2;
        if (k & KEY_A) go = at;
        if (k & KEY_TOUCH) {
            touchPosition t;
            hidTouchRead(&t);
            int i = (t.py - 8) / 52;
            if (i >= 0 && i < 4) go = at = i;
        }
        if (go >= 0) {
            if (item[go].run) item[go].run();
            else video_play("romfs:/clip.mpg");
            draw = 2;
        }
        if (!draw) { gspWaitForVBlank(); continue; }
        draw--;
        Canvas s = top_screen(GFX_LEFT), b = bottom_screen();
        rect(s, 0, 0, 400, 240, DESK);
        window(s, 50, 50, 300, 130, "3DS Desktop TEST 1", 1);
        text_c(s, 200, 84, "Hello, XL!", INK, 1, 2);
        text_c(s, 200, 112, "Four small things to try, before the real desktop is built.", INK, 0, 1);
        text_c(s, 200, 128, "Nothing on your 3DS is changed. Measuring saves a small", DIM, 0, 1);
        text_c(s, 200, 140, "text file on the SD card and opens three websites.", DIM, 0, 1);
        text_c(s, 200, 160, "START: leave", DIM, 0, 1);
        copy_eyes();
        rect(b, 0, 0, 320, 240, DECK);
        for (int i = 0; i < 4; i++) {
            int y = 8 + i * 52;
            box(b, 8, y, 304, 46, i == at ? GOLD : PAPER);
            text(b, 20, y + 12, item[i].name, INK, 1, 1);
            text(b, 20, y + 27, item[i].why, i == at ? INK : DIM, 0, 1);
        }
        text_c(b, 160, 223, "Tap one, or use the D-pad and A", DIM, 0, 1);
        flip();
    }
    romfsExit();
    gfxExit();
    return 0;
}
