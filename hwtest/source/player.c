#include "player.h"
#include "draw.h"
#include <3ds.h>
#include <citro2d.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libavcodec/avcodec.h>
#include <libavformat/avformat.h>

#define SECS(t) ((t) / (double)SYSCLOCK_ARM11)

// -------------------------------------------------------------------- opening
typedef struct {
    AVFormatContext *file;
    AVCodecContext *pic, *snd;
    int ipic, isnd;
    double pic_tick;                            // seconds in one step of the picture's clock
} Film;

static AVCodecContext *decoder(AVStream *s)
{
    const AVCodec *c = avcodec_find_decoder(s->codecpar->codec_id);
    AVCodecContext *x = c ? avcodec_alloc_context3(c) : NULL;
    if (!x) return NULL;
    avcodec_parameters_to_context(x, s->codecpar);
    x->flags2 |= AV_CODEC_FLAG2_FAST;
    if (avcodec_open2(x, c, NULL) < 0) avcodec_free_context(&x);
    return x;
}

static void film_close(Film *f)
{
    avcodec_free_context(&f->pic);
    avcodec_free_context(&f->snd);
    avformat_close_input(&f->file);
}

static int film_open(Film *f, const char *path)
{
    char url[300];
    memset(f, 0, sizeof *f);
    f->ipic = f->isnd = -1;
    snprintf(url, sizeof url, "file:%s", path);
    if (avformat_open_input(&f->file, url, NULL, NULL) < 0) return 0;
    avformat_find_stream_info(f->file, NULL);
    for (unsigned i = 0; i < f->file->nb_streams; i++) {
        AVStream *s = f->file->streams[i];
        if (s->codecpar->codec_type == AVMEDIA_TYPE_VIDEO && !f->pic && (f->pic = decoder(s))) { f->ipic = i; f->pic_tick = av_q2d(s->time_base); }
        if (s->codecpar->codec_type == AVMEDIA_TYPE_AUDIO && !f->snd && (f->snd = decoder(s))) f->isnd = i;
    }
    if (!f->pic || f->pic->width > 1024) { film_close(f); return 0; }
    return 1;
}

int video_speed(const char *path, VideoSpeed *o)
{
    Film f;
    memset(o, 0, sizeof *o);
    if (!film_open(&f, path)) return 0;
    AVPacket *k = av_packet_alloc();
    AVFrame *r = av_frame_alloc();
    double pic = 0, snd = 0, worst = 0;
    long samples = 0;
    while (av_read_frame(f.file, k) >= 0) {
        AVCodecContext *x = k->stream_index == f.ipic ? f.pic : k->stream_index == f.isnd ? f.snd : NULL;
        if (x) {
            u64 t = svcGetSystemTick();
            avcodec_send_packet(x, k);
            while (avcodec_receive_frame(x, r) >= 0) { if (x == f.pic) o->pictures++; else samples += r->nb_samples; }
            double d = SECS(svcGetSystemTick() - t);
            if (x == f.pic) { pic += d; if (d > worst) worst = d; } else snd += d;
        }
        av_packet_unref(k);
    }
    o->w = f.pic->width;
    o->h = f.pic->height;
    o->fps = pic > 0 ? o->pictures / pic : 0;
    o->worst_ms = worst * 1000;
    o->sound_pct = samples ? 100 * snd * f.snd->sample_rate / samples : 0;
    av_packet_free(&k);
    av_frame_free(&r);
    film_close(&f);
    return 1;
}

// ------------------------------------------------------------------- the sound
#define WAVES 12
#define PACKETS 96
static struct {
    AVPacket *q[PACKETS];
    volatile int head, tail, stop, pause;
    LightLock lock;
    ndspWaveBuf wave[WAVES];
    s16 *pcm;
    int next, per;
    volatile double clock;                      // seconds of sound that have been heard
    volatile u64 clock_at;
    volatile int started;
} A;

static s16 to16(float v) { int i = (int)(v * 32767.f); return i > 32767 ? 32767 : i < -32768 ? -32768 : i; }

static void sound_thread(void *arg)
{
    Film *f = arg;
    AVFrame *r = av_frame_alloc();
    long long played = 0;
    const int rate = f->snd->sample_rate;
    while (!A.stop) {
        for (int i = 0; i < WAVES; i++)         // count what has been heard
            if (A.wave[i].status == NDSP_WBUF_DONE) { played += A.wave[i].nsamples; A.wave[i].status = NDSP_WBUF_FREE; }
        if (A.started && !A.pause) { A.clock = (played + ndspChnGetSamplePos(0)) / (double)rate; A.clock_at = svcGetSystemTick(); }
        ndspWaveBuf *w = &A.wave[A.next];
        AVPacket *k = NULL;
        if (w->status == NDSP_WBUF_FREE && A.head != A.tail) { k = A.q[A.tail]; A.tail = (A.tail + 1) % PACKETS; }
        if (!k) { svcSleepThread(2000000); continue; }
        if (avcodec_send_packet(f->snd, k) >= 0)
            while (avcodec_receive_frame(f->snd, r) >= 0) {
                s16 *p = A.pcm + A.next * 2 * 1152;
                int n = r->nb_samples > 1152 ? 1152 : r->nb_samples, ch = r->ch_layout.nb_channels;
                for (int i = 0; i < n; i++)
                    for (int c = 0; c < 2; c++) {
                        int from = c < ch ? c : 0;
                        switch (r->format) {
                            case AV_SAMPLE_FMT_FLTP: p[i * 2 + c] = to16(((float *)r->extended_data[from])[i]); break;
                            case AV_SAMPLE_FMT_S16P: p[i * 2 + c] = ((s16 *)r->extended_data[from])[i]; break;
                            case AV_SAMPLE_FMT_S16:  p[i * 2 + c] = ((s16 *)r->extended_data[0])[i * ch + from]; break;
                            default: p[i * 2 + c] = 0;
                        }
                    }
                DSP_FlushDataCache(p, n * 4);
                w = &A.wave[A.next];
                memset(w, 0, sizeof *w);
                w->data_vaddr = p;
                w->nsamples = n;
                ndspChnWaveBufAdd(0, w);
                A.next = (A.next + 1) % WAVES;
                A.started = 1;
            }
        av_packet_free(&k);
    }
    av_frame_free(&r);
}

// ----------------------------------------------------------------- the picture
#define RING 6
static struct {
    C3D_Tex tex[RING][2];
    double when[RING];
    volatile int head, tail;                    // head is filled next, tail is shown next
    volatile int stop, ended;
    u8 *plane;                                  // the planes, close together, for the colour chip
    int eyes, w, h;
    Handle done;
} V;

static void colours(const AVFrame *r, int eye, C3D_Tex *t)
{
    const int w = V.w, h = V.h, top = eye * h;
    u8 *y = V.plane, *u = y + w * h, *v = u + w * h / 4;
    for (int j = 0; j < h; j++) memcpy(y + j * w, r->data[0] + (top + j) * r->linesize[0], w);
    for (int j = 0; j < h / 2; j++) {
        memcpy(u + j * w / 2, r->data[1] + (top / 2 + j) * r->linesize[1], w / 2);
        memcpy(v + j * w / 2, r->data[2] + (top / 2 + j) * r->linesize[2], w / 2);
    }
    GSPGPU_FlushDataCache(y, w * h * 3 / 2);
    Y2RU_ConversionParams p = { .input_format = INPUT_YUV420_INDIV_8, .output_format = OUTPUT_RGB_16_565, .rotation = ROTATION_NONE,
        .block_alignment = BLOCK_8_BY_8, .input_line_width = w, .input_lines = h, .standard_coefficient = COEFFICIENT_ITU_R_BT_601_SCALING, .alpha = 255 };
    Y2RU_SetConversionParams(&p);
    Y2RU_SetSendingY(y, w * h, w, 0);
    Y2RU_SetSendingU(u, w * h / 4, w / 2, 0);
    Y2RU_SetSendingV(v, w * h / 4, w / 2, 0);
    Y2RU_SetReceiving(t->data, w * h * 2, w * 16, (t->width - w) * 16);
    Y2RU_StartConversion();
    svcWaitSynchronization(V.done, 200000000LL);
}

static void picture_thread(void *arg)
{
    Film *f = arg;
    AVPacket *k = av_packet_alloc();
    AVFrame *r = av_frame_alloc();
    int out = 0;
    while (!V.stop && !out) {
        if (av_read_frame(f->file, k) < 0) out = 1;
        if (!out && k->stream_index == f->isnd) {
            while ((A.head + 1) % PACKETS == A.tail && !V.stop) svcSleepThread(2000000);
            A.q[A.head] = av_packet_clone(k);
            A.head = (A.head + 1) % PACKETS;
        } else if (out || k->stream_index == f->ipic) {
            avcodec_send_packet(f->pic, out ? NULL : k);
            while (!V.stop && avcodec_receive_frame(f->pic, r) >= 0) {
                while ((V.head + 1) % RING == V.tail && !V.stop) svcSleepThread(2000000);
                if (V.stop) break;
                for (int e = 0; e < V.eyes; e++) colours(r, e, &V.tex[V.head][e]);
                V.when[V.head] = r->best_effort_timestamp * f->pic_tick;
                __dsb();
                V.head = (V.head + 1) % RING;
            }
        }
        if (!out) av_packet_unref(k);
    }
    V.ended = 1;
    av_packet_free(&k);
    av_frame_free(&r);
}

int video_play(const char *path, int is3d, int *shown, int *late)
{
    Film f;
    *shown = *late = 0;
    if (!film_open(&f, path)) return 0;
    memset(&V, 0, sizeof V);
    memset(&A, 0, sizeof A);
    V.eyes = is3d ? 2 : 1;
    V.w = f.pic->width & ~7;
    V.h = f.pic->height / V.eyes & ~7;
    if (V.w > 512 || V.h > 256) { film_close(&f); return 0; }
    gfxSet3D(is3d);
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE);
    C2D_Init(C2D_DEFAULT_MAX_OBJECTS);
    C2D_Prepare();
    C3D_RenderTarget *to[3] = { C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT), C2D_CreateScreenTarget(GFX_TOP, GFX_RIGHT), C2D_CreateScreenTarget(GFX_BOTTOM, GFX_LEFT) };
    SCREEN_565(to[0], GFX_TOP, GFX_LEFT);
    SCREEN_565(to[1], GFX_TOP, GFX_RIGHT);
    SCREEN_565(to[2], GFX_BOTTOM, GFX_LEFT);
    V.plane = linearMemAlign(V.w * V.h * 3 / 2, 64);
    int ok = V.plane != NULL;
    for (int i = 0; i < RING; i++)
        for (int e = 0; e < V.eyes; e++) {
            ok &= C3D_TexInit(&V.tex[i][e], 512, 256, GPU_RGB565);
            if (ok) C3D_TexSetFilter(&V.tex[i][e], GPU_LINEAR, GPU_LINEAR);
        }
    y2rInit();
    Y2RU_SetTransferEndInterrupt(true);
    Y2RU_GetTransferEndEvent(&V.done);
    const int sound = ok && f.snd && R_SUCCEEDED(ndspInit());
    if (sound) {
        A.pcm = linearAlloc(WAVES * 1152 * 4);
        ndspSetOutputMode(NDSP_OUTPUT_STEREO);
        ndspChnReset(0);
        ndspChnSetFormat(0, NDSP_FORMAT_STEREO_PCM16);
        ndspChnSetInterp(0, NDSP_INTERP_LINEAR);
        ndspChnSetRate(0, f.snd->sample_rate);
    } else f.isnd = -1;
    APT_SetAppCpuTimeLimit(80);
    Thread ts = sound ? threadCreate(sound_thread, &f, 64 * 1024, 0x20, 1, false) : NULL;
    if (sound && !ts) ts = threadCreate(sound_thread, &f, 64 * 1024, 0x28, 0, false);
    Thread tp = ok ? threadCreate(picture_thread, &f, 96 * 1024, 0x31, 0, false) : NULL;
    const C2D_Image blank = { NULL, NULL };
    C2D_Image now[2] = { blank, blank };
    static const u32 ink = 0xFF24201F, gold = 0xFF18C5F5;
    Tex3DS_SubTexture sub = { V.w, V.h, 0, 1, V.w / 512.f, 1 - V.h / 256.f };
    u64 t0 = 0, paused = 0;
    double last = 0, length = f.file->duration > 0 ? f.file->duration / 1e6 : 0;
    int cur = -1;
    while (tp && aptMainLoop()) {
        hidScanInput();
        u32 k = hidKeysDown();
        if (k & KEY_B) break;
        if (k & KEY_A) {
            A.pause ^= 1;
            if (sound) ndspChnSetPaused(0, A.pause);
            if (A.pause) paused = svcGetSystemTick();
            else { t0 += svcGetSystemTick() - paused; A.clock_at = svcGetSystemTick(); }
        }
        if (V.ended && V.head == V.tail) break;
        double clock;
        if (sound) clock = A.started ? A.clock + (A.pause ? 0 : SECS(svcGetSystemTick() - A.clock_at)) : 0;
        else {
            if (!t0 && V.head != V.tail) t0 = svcGetSystemTick();
            clock = t0 ? SECS((A.pause ? paused : svcGetSystemTick()) - t0) : 0;
        }
        int fresh = 0;
        while (V.tail != V.head && V.when[V.tail] <= clock + .004 && !A.pause) {
            // the one on screen may be used again only after the GPU is done, so it stays until the next
            int next = (V.tail + 1) % RING;
            if (fresh) ++*late;
            if (clock - V.when[V.tail] > .06) ++*late;
            last = V.when[V.tail];
            cur = V.tail;
            for (int e = 0; e < V.eyes; e++) { now[e].tex = &V.tex[cur][e]; now[e].subtex = &sub; }
            fresh++;
            ++*shown;
            if (V.when[next] <= clock + .004 && next != V.head) { V.tail = next; continue; }
            break;
        }
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        for (int e = 0; e < (is3d ? 2 : 1); e++) {
            C2D_TargetClear(to[e], 0xFF000000);
            C2D_SceneBegin(to[e]);
            int from = is3d && osGet3DSliderState() > 0 ? e : 0;
            if (cur >= 0) C2D_DrawImageAt(now[from], (400 - V.w) / 2, (240 - V.h) / 2, 0, NULL, 1, 1);
        }
        C2D_TargetClear(to[2], ink);
        C2D_SceneBegin(to[2]);
        C2D_DrawRectSolid(20, 112, 0, 280, 16, 0xFFD3D3CC);
        C2D_DrawRectSolid(22, 114, 0, 276, 12, 0xFF574D4A);
        if (length > 0) C2D_DrawRectSolid(22, 114, 0, 276 * (last > length ? 1 : last / length), 12, gold);
        if (A.pause) { C2D_DrawRectSolid(150, 150, 0, 7, 26, gold); C2D_DrawRectSolid(163, 150, 0, 7, 26, gold); }
        C3D_FrameEnd(0);
        if (fresh) V.tail = (cur + 1) % RING;
    }
    V.stop = A.stop = 1;
    if (sound) ndspChnSetPaused(0, false);
    if (tp) { threadJoin(tp, U64_MAX); threadFree(tp); }
    if (ts) { threadJoin(ts, U64_MAX); threadFree(ts); }
    while (A.tail != A.head) { av_packet_free(&A.q[A.tail]); A.tail = (A.tail + 1) % PACKETS; }
    if (sound) { ndspChnWaveBufClear(0); ndspExit(); linearFree(A.pcm); }
    svcCloseHandle(V.done);
    y2rExit();
    for (int i = 0; i < RING; i++) for (int e = 0; e < V.eyes; e++) C3D_TexDelete(&V.tex[i][e]);
    if (V.plane) linearFree(V.plane);
    C2D_Fini();
    C3D_Fini();
    gfxSet3D(false);
    film_close(&f);
    return ok;
}
