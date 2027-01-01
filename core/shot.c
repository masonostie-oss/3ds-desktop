// SPDX-License-Identifier: MIT
//
// Pictures of both screens, as ordinary .png files in /Pictures. The screens
// are copied in one go, and everything slow happens beside the desktop.
#include "desk.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>

static int wanted;
static u16 *grab;
static char name[64];

void shot_ask(void)
{
    if (wanted || grab) { say("Still busy with the last one", -1); return; }
    wanted = 3;                         // by then the same picture is in both halves of the screen's memory
}

static u8 *put32(u8 *p, u32 v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; return p + 4; }

static int chunk(Out *o, const char *kind, const u8 *d, u32 n)
{
    u8 h[8], e[4];
    memcpy(put32(h, n) , kind, 4);
    u32 c = crc32(0, h + 4, 4);
    if (n) c = crc32(c, d, n);
    put32(e, c);
    return out_write(o, h, 8) && (!n || out_write(o, d, n)) && out_write(o, e, 4);
}

// Top above bottom, 400 x 480, with up to 256 colours when that is enough, which it nearly always is.
int png_write(const char *file, const u16 *top, const u16 *bottom)
{
    enum { W = 400, H = 480 };
    u8 *seen = calloc(1, 32768), pal3[768], *row = malloc(1 + W * 3);
    u16 list[256];
    int n = 1, ok = 0;
    z_stream z;
    memset(&z, 0, sizeof z);
    const uLong most = 220 << 10;
    u8 *out = malloc(most);
    if (!seen || !row || !out) goto end;
    list[0] = 0;
    for (int i = 0; i < W * 240 + 320 * 240 && n <= 256; i++) {
        const u16 c = (i < W * 240 ? top[i] : bottom[i - W * 240]) >> 1;
        int k = seen[c];
        if (k && list[k] == c) continue;
        if (c == 0) continue;
        if (n == 256) { n = 257; break; }
        list[n] = c;
        seen[c] = n++;
    }
    const int few = n <= 256;
    for (int i = 0; few && i < n; i++) {
        pal3[i * 3] = (list[i] >> 10 & 31) * 255 / 31;
        pal3[i * 3 + 1] = (list[i] >> 5 & 31) * 255 / 31;
        pal3[i * 3 + 2] = (list[i] & 31) * 255 / 31;
    }
    if (deflateInit2(&z, few ? 3 : 1, Z_DEFLATED, 14, 7, Z_DEFAULT_STRATEGY) != Z_OK) goto end;
    Out *o = out_open(file, 0);
    if (!o) { deflateEnd(&z); goto end; }
    u8 h[13];
    put32(put32(h, W), H);
    h[8] = 8;
    h[9] = few ? 3 : 2;
    h[10] = h[11] = h[12] = 0;
    ok = out_write(o, "\x89PNG\r\n\x1a\n", 8) && chunk(o, "IHDR", h, 13) && (!few || chunk(o, "PLTE", pal3, n * 3));
    z.next_out = out;
    z.avail_out = most;
    for (int y = 0; ok && y < H; y++) {
        const u16 *p = y < 240 ? top + y * W : bottom + (y - 240) * 320;
        row[0] = 0;
        for (int x = 0; x < W; x++) {
            const int in = y < 240 || (x >= 40 && x < 360);
            const u16 c = in ? p[y < 240 ? x : x - 40] >> 1 : 0;
            if (few) row[1 + x] = c ? seen[c] : 0;
            else {
                row[1 + x * 3] = (c >> 10 & 31) * 255 / 31;
                row[2 + x * 3] = (c >> 5 & 31) * 255 / 31;
                row[3 + x * 3] = (c & 31) * 255 / 31;
            }
        }
        z.next_in = row;
        z.avail_in = 1 + W * (few ? 1 : 3);
        while (ok && (z.avail_in || y == H - 1)) {
            const int r = deflate(&z, y == H - 1 ? Z_FINISH : Z_NO_FLUSH);
            if (!z.avail_out || r == Z_STREAM_END) {
                ok = chunk(o, "IDAT", out, most - z.avail_out);
                z.next_out = out;
                z.avail_out = most;
            }
            if (r != Z_OK) { ok = ok && (r == Z_STREAM_END || r == Z_BUF_ERROR); if (r == Z_STREAM_END) break; }
        }
    }
    deflateEnd(&z);
    ok = ok && chunk(o, "IEND", NULL, 0);
    if (ok) ok = out_done(o);
    else out_drop(o);
end:
    free(seen);
    free(row);
    free(out);
    return ok;
}

static int work(void *a)
{
    (void)a;
    folder_make("/Pictures");
    for (int i = 1; i < 10000; i++) {
        snprintf(name, sizeof name, "/Pictures/Screen %d.png", i);
        if (!file_exists(name)) break;
    }
    return png_write(name, grab, grab + 400 * 240);
}

static void done(int ok, void *a)
{
    (void)a;
    char b[72];
    free(grab);
    grab = NULL;
    snprintf(b, sizeof b, ok ? "Saved as %s in Pictures" : "No picture: %s", ok ? strrchr(name, '/') + 1 : out_words(out_why()));
    say(b, ok ? 1 : -1);
}

int shot_tick(void)
{
    if (!wanted) return 0;
    if (--wanted) return 1;
    grab = malloc((400 + 320) * 240 * 2);
    if (!grab || !plat_grab(grab, grab + 400 * 240) || !beside(work, done, NULL)) {
        free(grab);
        grab = NULL;
        say("There wasn't enough room for a picture", -1);
    }
    return 0;
}
