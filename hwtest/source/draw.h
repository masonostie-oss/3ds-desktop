// Plain drawing into the 3DS screens: 16-bit colour, whole dots only.
#pragma once
#include <3ds.h>

typedef struct { u16 *px; int w; } Canvas;      // 240 tall, stored down the columns from the bottom

#define RGB(h) ((u16)((((h) >> 19) & 31) << 11 | (((h) >> 10) & 63) << 5 | (((h) >> 3) & 31)))
#define PAPER RGB(0xFBFBF8)
#define INK   RGB(0x1F2024)
#define DIM   RGB(0x6A6C74)
#define DESK  RGB(0x5B7894)
#define BLUE  RGB(0x2D5F9A)
#define GOLD  RGB(0xF5C518)
#define CORAL RGB(0xE5533D)
#define MINT  RGB(0x3FA66B)
#define DECK  RGB(0xDCDCD6)
#define SHADE RGB(0x2F4052)
#define SILVER RGB(0xBDBDB6)

Canvas top_screen(gfx3dSide_t side);
Canvas bottom_screen(void);
void rect(Canvas c, int x, int y, int w, int h, u16 col);
void box(Canvas c, int x, int y, int w, int h, u16 fill);
int  text_w(const char *s, int bold, int sc);
int  text(Canvas c, int x, int y, const char *s, u16 col, int bold, int sc);
void text_c(Canvas c, int cx, int y, const char *s, u16 col, int bold, int sc);
void button(Canvas c, int x, int y, int w, int h, const char *label, u16 fill);
void window(Canvas c, int x, int y, int w, int h, const char *title, int front);
void pointer(Canvas c, int x, int y);

// A citro2d screen target that hands the screen 16-bit colour, like the rest of this app.
#define SCREEN_565(t, screen, side) C3D_RenderTargetSetOutput(t, screen, side, GX_TRANSFER_FLIP_VERT(0) | GX_TRANSFER_OUT_TILED(0) \
    | GX_TRANSFER_RAW_COPY(0) | GX_TRANSFER_IN_FORMAT(GX_TRANSFER_FMT_RGBA8) | GX_TRANSFER_OUT_FORMAT(GX_TRANSFER_FMT_RGB565) \
    | GX_TRANSFER_SCALING(GX_TRANSFER_SCALE_NO))
