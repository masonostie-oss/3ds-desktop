// SPDX-License-Identifier: MIT
#include "draw.h"
#include "art.h"
#include <string.h>

static u16 *px;
static int stride, ox, oy, x0, top, x1, end;      // the clip is in the picture's own dots

// ------------------------------------------------------------------- colours
u16 pal[R_N];
static u16 ink_of_icon[1 + R_N + ART_FIXED];

const char *const theme_names[TH_N] = { "Classic", "Ostie Works", "Night", "Mono" };
static const unsigned themes[TH_N][R_N] = {
    // paper    bar       bar2      ink       dim       desk      desk2     side      hi        hiink     gold      coral     mint      silver    silver2   deck      shadow
    { 0xFBFBF8, 0xF7F7F4, 0xEBEBE6, 0x1F2024, 0x6A6C74, 0x5B7894, 0x6B88A4, 0xE9EEF3, 0x2D5F9A, 0xFFFFFF, 0xF5C518, 0xE5533D, 0x3FA66B, 0xD3D3CC, 0xBDBDB6, 0xDCDCD6, 0x2F4052 },
    { 0xF4F4F0, 0xF4F4F0, 0xE6E6E0, 0x111113, 0x5E6068, 0x47556A, 0x526178, 0xDCDCD6, 0x1E293B, 0xF4F4F0, 0xFACC15, 0xEC3B45, 0x15801C, 0xC8C8C0, 0xB4B4AC, 0xDCDCD6, 0x1E293B },
    { 0x2A2E3A, 0x353A48, 0x2E3340, 0xECEDF0, 0xA0A4B0, 0x1B1E27, 0x252A36, 0x232732, 0x7FB2E5, 0x14161C, 0xF5C518, 0xE5533D, 0x3FA66B, 0x4A5060, 0x5A6072, 0x1F232D, 0x0C0D12 },
    { 0xFFFFFF, 0xFFFFFF, 0xE8E8E8, 0x000000, 0x585858, 0x989898, 0xA8A8A8, 0xEEEEEE, 0x000000, 0xFFFFFF, 0xD8D8D8, 0xA0A0A0, 0x606060, 0xD0D0D0, 0xB0B0B0, 0xDCDCDC, 0x383838 },
};

static unsigned grey(unsigned c)
{
    unsigned v = ((c >> 16 & 255) * 77 + (c >> 8 & 255) * 150 + (c & 255) * 29) >> 8;
    return v << 16 | v << 8 | v;
}

void theme_apply(int t)
{
    for (int i = 0; i < R_N; i++) pal[i] = RGB(themes[t][i]);
    // icons stay light with dark lines at night, like the things they stand for
    for (int i = 0; i < R_N; i++) ink_of_icon[1 + i] = RGB(themes[t == TH_NIGHT ? TH_CLASSIC : t][i]);
    for (int i = 0; i < ART_FIXED; i++) ink_of_icon[1 + R_N + i] = t == TH_MONO ? RGB(grey(icon_fixed[i])) : RGB(icon_fixed[i]);
}

u16 theme_peek(int t, int role) { return RGB(themes[t][role]); }
int fonts_are_ours(void) { return KIT_FONT; }
u16 ongold(void) { return ink_of_icon[1 + R_INK]; }

// ------------------------------------------------------------------- where to
void cv_begin(u16 *p, int st, int w, int h)
{
    px = p;
    stride = st;
    ox = oy = x0 = top = 0;
    x1 = w;
    end = h;
}

void cv_origin(int x, int y) { ox += x; oy += y; }

Area cv_clip(int x, int y, int w, int h)
{
    Area old = { x0, top, x1 - x0, end - top };
    x += ox;
    y += oy;
    x0 = imax(x0, x);
    top = imax(top, y);
    x1 = imax(x0, imin(x1, x + w));
    end = imax(top, imin(end, y + h));
    return old;
}

void cv_unclip(Area a) { x0 = a.x; top = a.y; x1 = a.x + a.w; end = a.y + a.h; }

// -------------------------------------------------------------------- shapes
void dot(int x, int y, u16 c)
{
    x += ox;
    y += oy;
    if (x >= x0 && x < x1 && y >= top && y < end) px[y * stride + x] = c;
}

void rect(int x, int y, int w, int h, u16 c)
{
    x += ox;
    y += oy;
    int xe = imin(x + w, x1), ye = imin(y + h, end);
    x = imax(x, x0);
    y = imax(y, top);
    w = xe - x;
    if (w <= 0 || y >= ye) return;
    const u32 two = (u32)c << 16 | c;
    for (u16 *row = px + y * stride + x; y < ye; y++, row += stride) {
        u16 *p = row;
        int n = w;
        if ((uintptr_t)p & 2) *p++ = c, n--;
        u32 *q = (u32 *)p;
        for (; n >= 16; n -= 16, q += 8) q[0] = q[1] = q[2] = q[3] = q[4] = q[5] = q[6] = q[7] = two;
        for (; n >= 2; n -= 2) *q++ = two;
        if (n) *(u16 *)q = c;
    }
}

void frame(int x, int y, int w, int h, u16 c)
{
    rect(x, y, w, 1, c);
    rect(x, y + h - 1, w, 1, c);
    rect(x, y, 1, h, c);
    rect(x + w - 1, y, 1, h, c);
}

void stripes(int x, int y, int w, int h, u16 a, u16 b)
{
    for (int j = 0; j < h; j++) rect(x, y + j, w, 1, j & 1 ? b : a);
}

void shade(int x, int y, int w, int h, u16 c)
{
    for (int j = 0; j < h; j++)
        for (int i = (x + y + j) & 1; i < w; i += 2) dot(x + i, y + j, c);
}

void circle(int cx, int cy, int r, u16 fill, u16 line)
{
    // the same dots as the mockups: inside up to r + .35, the line from r - .65
    const int out = (r * 20 + 7) * (r * 20 + 7), in = (r * 20 - 13) * (r * 20 - 13);
    for (int j = -r - 1; j <= r + 1; j++)
        for (int i = -r - 1; i <= r + 1; i++) {
            int d = (i * i + j * j) * 400;
            if (d <= out) dot(cx + i, cy + j, line && (d > in || r == 0) ? line : fill);
        }
}

static const u8 corner_window[5] = { 5, 3, 2, 1, 1 }, corner_big[5] = { 3, 1, 1 }, corner_mid[5] = { 2, 1 }, corner_small[5] = { 1 }, corner_none[5];

static const u8 *corner_of(int h, int corner)
{
    if (corner == SQUARE) return corner_none;
    if (corner == WINDOW_CORNER) return corner_window;
    return h < 8 ? corner_none : h < 16 ? corner_small : h < 32 ? corner_mid : corner_big;
}

static int cut(const u8 *c, int j, int h)
{
    int k = imin(j, h - 1 - j);
    return k < 0 ? 99 : k < 5 ? c[k] : 0;
}

void rbox(int x, int y, int w, int h, u16 fill, u16 line, int corner)
{
    const u8 *c = corner_of(h, corner);
    for (int j = 0; j < h; j++) {
        int i = cut(c, j, h);
        if (!i && j >= 6 && j < h - 6) {            // the straight part in one go
            int n = h - 6 - j;
            rect(x, y + j, w, n, line ? line : fill);
            if (line) rect(x + 1, y + j, w - 2, n, fill);
            j += n - 1;
            continue;
        }
        rect(x + i, y + j, w - 2 * i, 1, line ? line : fill);
        if (line && j && j < h - 1) {
            int k = imax(i + 1, imax(cut(c, j - 1, h), cut(c, j + 1, h)));
            rect(x + k, y + j, w - 2 * k, 1, fill);
        }
    }
}

void round_off(int x, int y, int w, int h, u16 line, u16 right)
{
    for (int k = 0; k < 5; k++) {
        const int j = y + h - 1 - k, n = corner_window[k], edge = imax(n + 1, imax(k ? corner_window[k - 1] : 0, k < 4 ? corner_window[k + 1] : 0));
        for (int i = 0; i < edge; i++) {
            dot(x + i, j, i < n ? NONE : line);
            dot(x + w - 1 - i, j, i < n ? right : line);
        }
    }
}

// --------------------------------------------------------------------- icons
void icon_big(int id, int x, int y, int k)
{
    const Art *a = &icon_art[id];
    const u8 *d = icon_dots + a->at;
    for (int j = 0; j < a->h; j++)
        for (int i = 0; i < a->w; i++, d++)
            if (*d) rect(x + (a->x + i) * k, y + (a->y + j) * k, k, k, ink_of_icon[*d]);
}

void icon(int id, int x, int y)
{
    const Art *a = &icon_art[id];
    const u8 *d = icon_dots + a->at;
    for (int j = 0; j < a->h; j++)
        for (int i = 0; i < a->w; i++, d++)
            if (*d) dot(x + a->x + i, y + a->y + j, ink_of_icon[*d]);
}

// ------------------------------------------------------------------- letters
// Plain letters by their number; the few others we have sit after them.
static int letter(const char **s)
{
    static const struct { const char *u; u8 n; } more[] = {
        { "←", 127 }, { "→", 128 }, { "↑", 129 }, { "↓", 130 }, { "✓", 131 }, { "•", 132 }, { "▶", 133 }, { "°", 134 }, { "×", 135 } };
    const u8 c = (u8)**s;
    if (c < 128) { (*s)++; return c < 32 || c > 126 ? '?' - 32 : c - 32; }
    for (int i = 0; i < COUNT(more); i++) {
        size_t n = strlen(more[i].u);
        if (!strncmp(*s, more[i].u, n)) { *s += n; return more[i].n - 32; }
    }
    (*s)++;
    while (((u8)**s & 0xC0) == 0x80) (*s)++;
    return '?' - 32;
}

int char_w(const char **s, int how)
{
    return ((how & T_BOLD ? font_bold : font_plain)[letter(s)].w + 1) * (how & T_BIG ? 2 : 1);
}

int text_w(const char *s, int how)
{
    int n = 0;
    while (*s) n += char_w(&s, how);
    return n ? n - (how & T_BIG ? 2 : 1) : 0;
}

static int run(int x, int y, const char *s, const char *stop, u16 c, const Glyph *f, const u16 *rows, int k)
{
    while (*s && (!stop || s < stop)) {
        const Glyph *g = &f[letter(&s)];
        const u16 *r = rows + g->at;
        const int gx = x + ox, gy = y + oy;
        if (k == 1 && gx >= x0 && gx + g->w <= x1 && gy >= top && gy + g->h <= end) {
            u16 *p = px + gy * stride + gx;             // the usual case: all of it shows
            for (int j = 0; j < g->h; j++, p += stride)
                for (u32 b = r[j], i = 0; b; b >>= 1, i++) if (b & 1) p[i] = c;
        } else if (gx < x1 && gx + g->w * k > x0) {
            for (int j = 0; j < g->h; j++)
                for (u32 b = r[j], i = 0; b; b >>= 1, i++) if (b & 1) rect(x + i * k, y + j * k, k, k, c);
        }
        x += (g->w + 1) * k;
    }
    return x;
}

static int place(int x, int w, int how) { return how & T_MID ? x - w / 2 : how & T_RIGHT ? x - w : x; }

int text(int x, int y, const char *s, u16 c, int how)
{
    if (how & (T_MID | T_RIGHT)) x = place(x, text_w(s, how), how);
    return how & T_BOLD ? run(x, y, s, NULL, c, font_bold, font_bold_rows, how & T_BIG ? 2 : 1)
                        : run(x, y, s, NULL, c, font_plain, font_plain_rows, how & T_BIG ? 2 : 1);
}

int text_in(int x, int y, const char *s, u16 c, int how, int w)
{
    if (text_w(s, how) <= w) return text(x, y, s, c, how);
    char b[160];
    const int dots = text_w("..", how) + 2;
    const char *p = s, *last = s;
    for (int n = 0; *p;) {
        n += char_w(&p, how);
        if (n + dots > w || p - s > (int)sizeof b - 4) break;
        last = p;
    }
    while (last > s && last[-1] == ' ') last--;
    memcpy(b, s, last - s);
    memcpy(b + (last - s), "..", 3);
    return text(x, y, b, c, how);
}

int title_w(const char *s)
{
    int n = 0;
    while (*s) n += font_title[letter(&s)].w + 1;
    return n ? n - 1 : 0;
}

int title(int mid, int y, const char *s, u16 c)
{
    int w = title_w(s);
    run(mid - w / 2, y + TITLE_LIFT, s, NULL, c, font_title, font_title_rows, 1);
    return w;
}

int para(int x, int y, const char *s, int w, u16 c, int how, int line)
{
    while (*s) {
        const char *p = s, *fit = NULL;
        for (int n = 0; *p && *p != '\n';) {
            if (*p == ' ') fit = p;
            n += char_w(&p, how);
            if (n - 1 > w) { if (!fit) fit = p; break; }
            if (!*p || *p == '\n') fit = p;
        }
        if (!fit) fit = p;
        run(x, y, s, fit, c, how & T_BOLD ? font_bold : font_plain, how & T_BOLD ? font_bold_rows : font_plain_rows, 1);
        y += line;
        s = fit;
        if (*s == ' ' || *s == '\n') s++;
    }
    return y;
}
