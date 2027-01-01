// SPDX-License-Identifier: MIT
//
// The two screens. The core draws into ordinary memory; the GPU copies that
// into a picture of its own kind, and puts the pictures together 60 times a
// second. In the GPU's own 6 MB there are only the screens, 0.5 MB.
#include "n3ds.h"
#include <citro2d.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>

struct Pic { C3D_Tex tex; int pw, ph, th, w, h; };      // th: how much of its height the last copy filled

enum { BOARDS = 4 };                                    // two for this frame, two the GPU may still be copying from
static u16 *board[BOARDS];
static int at, used;
static struct { Pic *p; const u16 *from; } todo[2];
static C3D_RenderTarget *eye[2], *low;
static u32 pics, pics_most, shown, linear_start;
static TickCounter busy;
static float cpu_ms, gpu_ms;
static int three_d;

#define OUT_FLAGS (GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) | GX_TRANSFER_RAW_COPY(0) | GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB5A1) \
                   | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB5A1) | GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
#define IN_FLAGS  (GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(1) | GX_TRANSFER_RAW_COPY(0) | GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGB5A1) \
                   | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB5A1) | GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))

int screen_begin(void)
{
    gfxInit(GSP_RGB5_A1_OES, GSP_RGB5_A1_OES, false);
    linear_start = linearSpaceFree();
    if (!C3D_Init(0x10000) || !C2D_Init(256)) return 0;
    C2D_Prepare();
    for (int e = 0; e < 2; e++) {
        eye[e] = C3D_RenderTargetCreate(240, 400, GPU_RB_RGBA5551, -1);
        if (!eye[e]) return 0;
        C3D_RenderTargetSetOutput(eye[e], GFX_TOP, e ? GFX_RIGHT : GFX_LEFT, OUT_FLAGS);
    }
    low = C3D_RenderTargetCreate(240, 320, GPU_RB_RGBA5551, -1);
    if (!low) return 0;
    C3D_RenderTargetSetOutput(low, GFX_BOTTOM, GFX_LEFT, OUT_FLAGS);
    for (int i = 0; i < BOARDS; i++) if (!(board[i] = linearAlloc(512 * 256 * 2))) return 0;
    osTickCounterStart(&busy);
    return 1;
}

void screen_end(void)
{
    gfxSet3D(false);
    C2D_Fini();
    C3D_Fini();
    for (int i = 0; i < BOARDS; i++) linearFree(board[i]);
    gfxExit();
}

Pic *pic_new(int w, int h)
{
    Pic *p = calloc(1, sizeof *p);
    if (!p) return NULL;
    for (p->pw = 64; p->pw < w;) p->pw *= 2;
    for (p->ph = 64; p->ph < h;) p->ph *= 2;
    if (!C3D_TexInit(&p->tex, p->pw, p->ph, GPU_RGBA5551)) { free(p); return NULL; }
    C3D_TexSetFilter(&p->tex, GPU_NEAREST, GPU_NEAREST);
    pics += p->tex.size;
    if (pics > pics_most) pics_most = pics;
    return p;
}

void pic_free(Pic *p)
{
    if (!p) return;
    for (int i = 0; i < used; i++) if (todo[i].p == p) todo[i].p = NULL;
    pics -= p->tex.size;
    C3D_TexDelete(&p->tex);
    free(p);
}

u16 *pic_board(const Pic *p, int *stride)
{
    if (used == 2 || !p) return NULL;
    *stride = p->pw;
    todo[used].p = NULL;
    return board[at + used++];
}

void pic_put(Pic *p, int w, int h)
{
    pics_changed++;
    p->w = w;
    p->h = h;
    p->th = imin(p->ph, imax(64, (h + 7) & ~7));
    todo[used - 1].p = p;
    todo[used - 1].from = board[at + used - 1];
}

static void put(const Sprite *s, int n, int side)
{
    for (; n--; s++) {
        const float x = s->x + s->lift * side, y = s->y;
        if (!s->pic) {
            C2D_DrawRectSolid(x, y, 0, s->w, s->h, C2D_Color32((s->fill >> 11) * 255 / 31, (s->fill >> 6 & 31) * 255 / 31, (s->fill >> 1 & 31) * 255 / 31, 255));
            continue;
        }
        const Pic *p = s->pic;
        const Tex3DS_SubTexture sub = { s->w, s->h, (float)s->sx / p->pw, 1 - (float)s->sy / p->ph, (float)(s->sx + s->w) / p->pw, 1 - (float)(s->sy + s->h) / p->ph };
        C2D_DrawImageAt((C2D_Image){ (C3D_Tex *)&p->tex, &sub }, x, y, 0, NULL, 1, 1);
    }
}

void plat_show(const Sprite *top, int ntop, const Sprite *bottom, int nbottom, int eyes)
{
    osTickCounterUpdate(&busy);
    cpu_ms = osTickCounterRead(&busy);
    if (three_d != (eyes == 2)) gfxSet3D((three_d = eyes == 2));
    C3D_FrameBegin(C3D_FRAME_SYNCDRAW);         // waits for the screen, and for the GPU to be done with the frame before
    gpu_ms = C3D_GetDrawingTime();
    TickCounter t;
    osTickCounterStart(&t);
    for (int i = 0; i < used; i++) {
        Pic *p = todo[i].p;
        if (p) C3D_SyncDisplayTransfer((u32 *)todo[i].from, GX_BUFFER_DIM(p->pw, p->th), p->tex.data, GX_BUFFER_DIM(p->pw, p->th), IN_FLAGS);
    }
    at = (at + 2) % BOARDS;
    used = 0;
    C2D_Prepare();
    C3D_DepthTest(false, GPU_ALWAYS, GPU_WRITE_COLOR);
    for (int e = 0; e < eyes; e++) {
        C2D_SceneBegin(eye[e]);
        put(top, ntop, eyes == 2 ? e ? -1 : 1 : 0);
    }
    C2D_SceneBegin(low);
    put(bottom, nbottom, 0);
    C3D_FrameEnd(0);
    shown++;
    osTickCounterUpdate(&t);
    cpu_ms += osTickCounterRead(&t);
    osTickCounterStart(&busy);
}

void plat_idle(void)
{
    gspWaitForVBlank();
    osTickCounterStart(&busy);
}

void plat_speed(Speed *s) { *s = (Speed){ shown, C3D_FrameCounter(0), cpu_ms, gpu_ms }; }

// Both halves of the screen's memory hold the same picture by now (shot.c sees to that).
int plat_grab(u16 *top, u16 *bottom)
{
    C3D_FrameSync();
    for (int s = 0; s < 2; s++) {
        const int w = s ? 320 : 400;
        u16 *to = s ? bottom : top, *fb = (u16 *)gfxGetFramebuffer(s ? GFX_BOTTOM : GFX_TOP, GFX_LEFT, NULL, NULL);
        GSPGPU_InvalidateDataCache(fb, w * 240 * 2);
        for (int x = 0; x < w; x++, fb += 240)
            for (int y = 0; y < 240; y++) to[y * w + x] = fb[239 - y] | 1;
    }
    return 1;
}

void plat_memory(Memory *m)
{
    extern u32 __ctru_heap_size, __ctru_linear_heap_size;
    const struct mallinfo i = mallinfo();
    *m = (Memory){ i.uordblks, __ctru_heap_size, __ctru_linear_heap_size - linearSpaceFree(), __ctru_linear_heap_size, (6 << 20) - vramSpaceFree() };
}
