#include "draw.h"
#include "font.h"
#include <string.h>

Canvas top_screen(gfx3dSide_t side) { return (Canvas){ (u16 *)gfxGetFramebuffer(GFX_TOP, side, NULL, NULL), 400 }; }
Canvas bottom_screen(void) { return (Canvas){ (u16 *)gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, NULL, NULL), 320 }; }

void rect(Canvas c, int x, int y, int w, int h, u16 col)
{
    if (x < 0) { w += x; x = 0; }
    if (y < 0) { h += y; y = 0; }
    if (x + w > c.w) w = c.w - x;
    if (y + h > 240) h = 240 - y;
    if (w <= 0 || h <= 0) return;
    for (int i = x; i < x + w; i++) {
        u16 *p = c.px + i * 240 + (240 - y - h);
        for (int j = 0; j < h; j++) p[j] = col;
    }
}

void box(Canvas c, int x, int y, int w, int h, u16 fill)
{
    rect(c, x + 1, y, w - 2, h, INK);
    rect(c, x, y + 1, w, h - 2, INK);
    rect(c, x + 1, y + 1, w - 2, h - 2, fill);
}

static const Glyph *glyph(char ch, int bold)
{
    int i = (ch < 32 || ch > 126) ? '?' - 32 : ch - 32;
    return bold ? &font7b[i] : &font7[i];
}

int text_w(const char *s, int bold, int sc)
{
    int n = 0;
    for (; *s; s++) n += glyph(*s, bold)->w + 1;
    return n ? (n - 1) * sc : 0;
}

int text(Canvas c, int x, int y, const char *s, u16 col, int bold, int sc)
{
    for (; *s; s++) {
        const Glyph *g = glyph(*s, bold);
        for (int j = 0; j < 9; j++)
            for (int i = 0; i < g->w; i++)
                if (g->row[j] >> i & 1) rect(c, x + i * sc, y + j * sc, sc, sc, col);
        x += (g->w + 1) * sc;
    }
    return x;
}

void text_c(Canvas c, int cx, int y, const char *s, u16 col, int bold, int sc) { text(c, cx - text_w(s, bold, sc) / 2, y, s, col, bold, sc); }

void button(Canvas c, int x, int y, int w, int h, const char *label, u16 fill)
{
    box(c, x, y, w, h, fill);
    text_c(c, x + w / 2, y + (h - 7) / 2, label, fill == BLUE ? PAPER : INK, 1, 1);
}

void window(Canvas c, int x, int y, int w, int h, const char *title, int front)
{
    static const u16 lights[3] = { CORAL, GOLD, MINT };
    rect(c, x + 3, y + 4, w, h, SHADE);
    box(c, x, y, w, h, PAPER);
    for (int j = 3; front && j < 13; j += 2) rect(c, x + 40, y + j, w - 46, 1, SILVER);
    int tw = text_w(title, 1, 1);
    rect(c, x + w / 2 - tw / 2 - 5, y + 2, tw + 10, 12, PAPER);
    text_c(c, x + w / 2, y + 5, title, front ? INK : DIM, 1, 1);
    for (int i = 0; i < 3; i++) box(c, x + 6 + i * 11, y + 5, 7, 7, front ? lights[i] : PAPER);
    rect(c, x, y + 16, w, 1, INK);
}

void pointer(Canvas c, int x, int y)
{
    static const char *const px[14] = {          // DSi Desktop's classic pointer
        "aa", "abaa", "abbbaa", ".abbbbaa", ".abbbbbbaa", "..abbbbbbbaa", "..abbbbbbbbba", "..abbbbbbaaa",
        "...abbbbca", "...abbbacca", "...abba.acca", "....aba..acca", "....aa....aca", "...........a" };
    for (int j = 0; j < 14; j++)
        for (int i = 0; px[j][i]; i++)
            if (px[j][i] != '.') rect(c, x + i, y + j, 1, 1, px[j][i] == 'a' ? 0xFFFF : px[j][i] == 'b' ? 0 : GOLD);
}
