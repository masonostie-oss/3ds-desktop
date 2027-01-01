#include "video.h"
#include "draw.h"
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#pragma GCC optimize("O3")
#define PL_MPEG_IMPLEMENTATION
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#include "pl_mpeg.h"
#pragma GCC diagnostic pop

static s16 rv[256], gu[256], gv[256], bu[256], yy[256];
static u8 clampv[1024];                      // -256 .. 767
static int ready;

static void tables(void)
{
    if (ready) return;
    for (int i = 0; i < 256; i++) {
        yy[i] = (i - 16) * 298 >> 8;
        rv[i] = (i - 128) * 409 >> 8;
        gu[i] = -((i - 128) * 100 >> 8);
        gv[i] = -((i - 128) * 208 >> 8);
        bu[i] = (i - 128) * 516 >> 8;
    }
    for (int i = 0; i < 1024; i++) clampv[i] = i < 256 ? 0 : i > 511 ? 255 : i - 256;
    ready = 1;
}

// Two columns at a time, bottom to top, because that is how the screen is stored.
static void show(const plm_frame_t *f, u16 *out)
{
    const int w = f->width > 400 ? 400 : f->width, h = f->height > 240 ? 240 : f->height;
    const int ys = f->y.width, cs = f->cb.width, x0 = (400 - w) / 2, y0 = (240 - h) / 2;
    for (int x = 0; x + 1 < w; x += 2) {
        u16 *a = out + (x0 + x) * 240 + y0, *b = a + 240;
        for (int y = h - 2; y >= 0; y -= 2, a += 2, b += 2) {
            const int u = f->cb.data[(y >> 1) * cs + (x >> 1)], v = f->cr.data[(y >> 1) * cs + (x >> 1)];
            const int r = rv[v] + 256, g = gu[u] + gv[v] + 256, bl = bu[u] + 256;
            const u8 *p = f->y.data + y * ys + x;
#define PX(l) (u16)(clampv[(l) + r] >> 3 << 11 | clampv[(l) + g] >> 2 << 5 | clampv[(l) + bl] >> 3)
            int l = yy[p[ys]];
            a[0] = PX(l);
            l = yy[p[0]];
            a[1] = PX(l);
            l = yy[p[ys + 1]];
            b[0] = PX(l);
            l = yy[p[1]];
            b[1] = PX(l);
        }
    }
}

int video_speed(const char *path, VideoSpeed *o)
{
    tables();
    plm_t *m = plm_create_with_filename(path);
    if (!m) return 0;
    plm_set_audio_enabled(m, FALSE);
    u16 *buf = linearAlloc(400 * 240 * 2);
    double dec = 0, draw = 0, worst = 0;
    int n = 0;
    plm_frame_t *f;
    for (;;) {
        u64 t0 = svcGetSystemTick();
        f = plm_decode_video(m);
        double d = (svcGetSystemTick() - t0) / (double)SYSCLOCK_ARM11;
        if (!f) break;
        t0 = svcGetSystemTick();
        if (buf) show(f, buf);
        draw += (svcGetSystemTick() - t0) / (double)SYSCLOCK_ARM11;
        dec += d;
        if (d > worst) worst = d;
        n++;
    }
    if (buf) linearFree(buf);
    plm_destroy(m);
    if (!n) return 0;
    o->decode = n / dec;
    o->show = n / (dec + draw);
    o->worst_ms = worst * 1000;
    return 1;
}

// ------------------------------------------------------------------- playing
#define AB 16                                 // sound waits in this many blocks
static ndspWaveBuf wave[AB];
static s16 *pcm;
static int next_wave;

static void on_sound(plm_t *m, plm_samples_t *s, void *user)
{
    (void)m;
    (void)user;
    ndspWaveBuf *w = &wave[next_wave];
    if (w->status == NDSP_WBUF_QUEUED || w->status == NDSP_WBUF_PLAYING) return;
    s16 *p = pcm + next_wave * PLM_AUDIO_SAMPLES_PER_FRAME * 2;
    for (int i = 0; i < PLM_AUDIO_SAMPLES_PER_FRAME * 2; i++) {
        float v = s->interleaved[i] * 32767.f;
        p[i] = v > 32767 ? 32767 : v < -32768 ? -32768 : (s16)v;
    }
    DSP_FlushDataCache(p, PLM_AUDIO_SAMPLES_PER_FRAME * 4);
    memset(w, 0, sizeof *w);
    w->data_vaddr = p;
    w->nsamples = PLM_AUDIO_SAMPLES_PER_FRAME;
    ndspChnWaveBufAdd(0, w);
    next_wave = (next_wave + 1) % AB;
}

static void on_picture(plm_t *m, plm_frame_t *f, void *user)
{
    (void)m;
    show(f, top_screen(GFX_LEFT).px);
    *(int *)user = 1;
}

void video_play(const char *path)
{
    tables();
    plm_t *m = plm_create_with_filename(path);
    if (!m) return;
    int sound = R_SUCCEEDED(ndspInit()), fresh = 0, pause = 0;
    pcm = linearAlloc(AB * PLM_AUDIO_SAMPLES_PER_FRAME * 4);
    next_wave = 0;
    memset(wave, 0, sizeof wave);
    if (sound && pcm) {
        ndspSetOutputMode(NDSP_OUTPUT_STEREO);
        ndspChnSetFormat(0, NDSP_FORMAT_STEREO_PCM16);
        ndspChnSetRate(0, plm_get_samplerate(m));
        plm_set_audio_decode_callback(m, on_sound, NULL);
        plm_set_audio_lead_time(m, AB / 2 * PLM_AUDIO_SAMPLES_PER_FRAME / (double)plm_get_samplerate(m));
    } else plm_set_audio_enabled(m, FALSE);
    plm_set_video_decode_callback(m, on_picture, &fresh);
    plm_set_loop(m, TRUE);
    for (int i = 0; i < 2; i++) {
        Canvas t = top_screen(GFX_LEFT), b = bottom_screen();
        rect(t, 0, 0, 400, 240, INK);
        rect(b, 0, 0, 320, 240, INK);
        text_c(b, 160, 70, "Does it look smooth?", PAPER, 1, 2);
        text_c(b, 160, 110, "Watch the owl and listen for gaps in the tune.", SILVER, 0, 1);
        text_c(b, 160, 150, sound ? "A: pause     B: back" : "No sound: sd:/3ds/dspfirm.cdc is missing     B: back", GOLD, 0, 1);
        gfxFlushBuffers();
        gfxSwapBuffers();
        gspWaitForVBlank();
    }
    u64 last = svcGetSystemTick();
    while (aptMainLoop()) {
        hidScanInput();
        u32 k = hidKeysDown();
        if (k & KEY_B) break;
        if (k & KEY_A) { pause ^= 1; if (sound) ndspChnSetPaused(0, pause); }
        u64 now = svcGetSystemTick();
        double dt = (now - last) / (double)SYSCLOCK_ARM11;
        last = now;
        if (!pause) plm_decode(m, dt > .1 ? .1 : dt);
        if (fresh) {
            fresh = 0;
            gfxFlushBuffers();
            gfxScreenSwapBuffers(GFX_TOP, false);
        }
        gspWaitForVBlank();
    }
    if (sound) { ndspChnWaveBufClear(0); ndspExit(); }
    if (pcm) linearFree(pcm);
    plm_destroy(m);
}
