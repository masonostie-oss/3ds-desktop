// The NES core (QuickNES, LGPL) with our screen, pad and sound. Nothing is saved yet.
#include "nes.h"
#include "draw.h"
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Nes_Emu.h"

#define RATE  32000
#define SOUNDS 6
static nes_emu_t emu;

static void *read_all(const char *path, long *n)
{
    FILE *f = fopen(path, "rb");
    void *b = NULL;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    *n = ftell(f);
    rewind(f);
    if (*n > 16 && *n < (4 << 20) && (b = malloc(*n)) && fread(b, 1, *n, f) != (size_t)*n) { free(b); b = NULL; }
    fclose(f);
    return b;
}

static void show(const nes_emu_frame_t *fr)
{
    static u16 pal[256];
    for (int i = 0; i < fr->palette_size && i < 256; i++) {
        nes_emu_rgb_t c = nes_emu_colors[fr->palette[i] & (nes_emu_color_table_size - 1)];
        pal[(fr->palette_begin + i) & 255] = (c.red >> 3) << 11 | (c.green >> 2) << 5 | c.blue >> 3;
    }
    // the screen is stored down its columns from the bottom; 256 by 240 sits in the middle of 400
    u16 *px = top_screen(GFX_LEFT).px + 72 * 240;
    for (int x = 0; x < 256; x++, px += 240) {
        const u8 *p = fr->pixels + 239 * fr->pitch + x;
        for (int y = 0; y < 240; y++, p -= fr->pitch) px[y] = pal[*p];
    }
}

const char *nes_play(const char *path, double *fps, double *worst_ms)
{
    long n = 0;
    void *game = read_all(path, &n);
    if (!game) return "I couldn't read that file.";
    nes_emu_init(&emu);
    const char *bad = nes_emu_set_sample_rate(&emu, RATE, NULL);
    u8 *buf = calloc(272, 256);
    if (!bad && !buf) bad = "Not enough memory.";
    if (!bad) { nes_emu_set_pixels(&emu, buf, 272); bad = nes_emu_load_ines(&emu, game, n, 0); }
    free(game);
    if (bad) { free(buf); nes_emu_destroy(&emu); return bad; }

    const int sound = R_SUCCEEDED(ndspInit());
    ndspWaveBuf w[SOUNDS];
    s16 *pcm = linearAlloc(SOUNDS * 1024 * 2);
    memset(w, 0, sizeof w);
    if (sound) {
        ndspSetOutputMode(NDSP_OUTPUT_STEREO);
        ndspChnReset(0);
        ndspChnSetFormat(0, NDSP_FORMAT_MONO_PCM16);
        ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
        ndspChnSetRate(0, RATE * 59.83f / 60.0f);       // the 3DS draws a hair slower than sixty
    }
    for (int i = 0; i < 2; i++) {
        rect(top_screen(GFX_LEFT), 0, 0, 400, 240, 0);
        Canvas b = bottom_screen();
        rect(b, 0, 0, 320, 240, DECK);
        text_c(b, 160, 90, "A and B, Start and Select: as on a NES", INK, 0, 1);
        text_c(b, 160, 108, "L and R together: leave the game", INK, 0, 1);
        text_c(b, 160, 140, "Nothing is saved in this test.", DIM, 0, 1);
        gfxFlushBuffers(); gfxSwapBuffers(); gspWaitForVBlank();
    }
    u64 busy = 0, worst = 0;
    int frames = 0, next = 0;
    while (aptMainLoop()) {
        hidScanInput();
        u32 h = hidKeysHeld();
        if ((h & (KEY_L | KEY_R)) == (KEY_L | KEY_R)) break;
        int pad = (h & KEY_A ? 1 : 0) | (h & (KEY_B | KEY_Y) ? 2 : 0) | (h & KEY_SELECT ? 4 : 0) | (h & KEY_START ? 8 : 0)
                | (h & KEY_UP ? 16 : 0) | (h & KEY_DOWN ? 32 : 0) | (h & KEY_LEFT ? 64 : 0) | (h & KEY_RIGHT ? 128 : 0);
        u64 t = svcGetSystemTick();
        nes_emu_emulate_frame(&emu, pad, 0);
        s16 *out = pcm + next * 1024, spare[1024];
        int room = sound && (w[next].status == NDSP_WBUF_FREE || w[next].status == NDSP_WBUF_DONE);
        int got = nes_emu_read_samples(&emu, room ? out : spare, 1024);
        if (room && got > 0) {
            DSP_FlushDataCache(out, got * 2);
            memset(&w[next], 0, sizeof w[next]);
            w[next].data_vaddr = out;
            w[next].nsamples = got;
            ndspChnWaveBufAdd(0, &w[next]);
            next = (next + 1) % SOUNDS;
        }
        show(&emu.frame);
        t = svcGetSystemTick() - t;
        busy += t;
        if (t > worst) worst = t;
        frames++;
        gfxFlushBuffers();
        gfxScreenSwapBuffers(GFX_TOP, false);
        gspWaitForVBlank();
    }
    *fps = frames ? frames * (double)SYSCLOCK_ARM11 / busy : 0;
    *worst_ms = worst * 1000. / SYSCLOCK_ARM11;
    if (sound) { ndspChnWaveBufClear(0); ndspExit(); }
    linearFree(pcm);
    nes_emu_destroy(&emu);
    free(buf);
    return NULL;
}
