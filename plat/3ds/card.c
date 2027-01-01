// SPDX-License-Identifier: MIT
//
// The card, and the one door for writing to it. A file gets its whole room
// before the first byte, because on a real XL a growing file is 13 to 200 times
// slower (docs/HARDWARE.md). It gets its real name only when all of it is there.
#include "n3ds.h"
#include <dirent.h>
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

FS_Archive sd;
static int why;
enum { PIECE = 512 << 10, STEP = 4 << 20 };

int card_begin(void) { return R_SUCCEEDED(FSUSER_OpenArchive(&sd, ARCHIVE_SDMC, fsMakePath(PATH_EMPTY, ""))); }
void card_end(void) { FSUSER_CloseArchive(sd); }

int out_why(void) { return why; }

typedef struct { u16 c[256]; } Wide;
static FS_Path path(const char *name, Wide *w)
{
    const ssize_t n = utf8_to_utf16(w->c, (const u8 *)name, COUNT(w->c) - 1);
    w->c[n < 0 ? 0 : n] = 0;
    return fsMakePath(PATH_UTF16, w->c);
}

static void look_why(u32 wanted)        // asks the card, which says more than an error number
{
    bool there = false, ok = false;
    u64 left, all;
    why = FE_CARD;
    if (R_FAILED(FSUSER_IsSdmcDetected(&there)) || !there) return;
    if (R_SUCCEEDED(FSUSER_IsSdmcWritable(&ok)) && !ok) { why = FE_LOCKED; return; }
    card_room(&left, &all);
    why = left < (u64)wanted + (64 << 10) ? FE_FULL : FE_NAME;
}

static int gone(const char *name)       // 1 = it isn't there any more
{
    Wide w;
    FSUSER_DeleteFile(sd, path(name, &w));
    return !file_exists(name);
}

static int renamed(const char *a, const char *b)
{
    Wide x, y;
    return R_SUCCEEDED(FSUSER_RenameFile(sd, path(a, &x), sd, path(b, &y)));
}

struct Out { Handle h; u64 room, at; u32 held, most; u8 *buf; int known; char name[200]; };

static const char *with(const char *name, const char *end, char *b, size_t n) { snprintf(b, n, "%s%s", name, end); return b; }

Out *out_open(const char *name, u32 size)
{
    char p[220];
    Wide w;
    why = FE_NONE;
    Out *o = calloc(1, sizeof *o);
    if (!o) return NULL;
    o->known = size != 0;
    o->room = size ? size : STEP;
    o->most = size && size < PIECE ? size : size ? PIECE : 128 << 10;
    o->buf = memalign(64, (o->most + 63) & ~63);
    snprintf(o->name, sizeof o->name, "%s", name);
    with(name, ".3dd-part", p, sizeof p);
    gone(p);
    if (o->buf && R_SUCCEEDED(FSUSER_OpenFile(&o->h, sd, path(p, &w), FS_OPEN_WRITE | FS_OPEN_CREATE, 0))) {
        if (R_SUCCEEDED(FSFILE_SetSize(o->h, o->room))) return o;
        FSFILE_Close(o->h);
        gone(p);
    }
    look_why(o->room);
    free(o->buf);
    free(o);
    return NULL;
}

static int pour(Out *o)
{
    u32 n = 0;
    if (!o->held) return 1;
    while (o->at + o->held > o->room) {
        if (o->known || R_FAILED(FSFILE_SetSize(o->h, o->room + STEP))) { look_why(STEP); return 0; }
        o->room += STEP;
    }
    if (R_FAILED(FSFILE_Write(o->h, &n, o->at, o->buf, o->held, 0)) || n != o->held) { look_why(0); return 0; }
    o->at += n;
    o->held = 0;
    return 1;
}

int out_write(Out *o, const void *data, u32 n)
{
    for (const u8 *d = data; n;) {
        const u32 k = imin(n, o->most - o->held);
        memcpy(o->buf + o->held, d, k);
        o->held += k;
        d += k;
        n -= k;
        if (o->held == o->most && !pour(o)) return 0;
    }
    return 1;
}

int out_done(Out *o)
{
    char p[220], f[220];
    with(o->name, ".3dd-part", p, sizeof p);
    with(o->name, ".3dd-new", f, sizeof f);
    int ok = pour(o) && (o->at == o->room || R_SUCCEEDED(FSFILE_SetSize(o->h, o->at))) && R_SUCCEEDED(FSFILE_Flush(o->h));
    if (!ok && !why) look_why(0);
    FSFILE_Close(o->h);
    if (ok) {
        gone(f);
        ok = renamed(p, f) && gone(o->name) && renamed(f, o->name);     // the real 3DS refuses to rename over a file
        if (!ok) look_why(0);
    } else gone(p);
    free(o->buf);
    free(o);
    return ok;
}

void out_drop(Out *o)
{
    char p[220];
    FSFILE_Close(o->h);
    gone(with(o->name, ".3dd-part", p, sizeof p));
    free(o->buf);
    free(o);
}

// ------------------------------------------------------------------- the rest
int file_exists(const char *name)
{
    Handle h;
    Wide w;
    if (R_FAILED(FSUSER_OpenFile(&h, sd, path(name, &w), FS_OPEN_READ, 0))) return 0;
    FSFILE_Close(h);
    return 1;
}

int file_remove(const char *name) { Wide w; return R_SUCCEEDED(FSUSER_DeleteFile(sd, path(name, &w))); }

int folder_make(const char *name)
{
    Wide w;
    Handle h;
    if (R_SUCCEEDED(FSUSER_OpenDirectory(&h, sd, path(name, &w)))) { FSDIR_Close(h); return 1; }
    return R_SUCCEEDED(FSUSER_CreateDirectory(sd, path(name, &w), 0));
}

void *file_read(const char *name, u32 *size, u32 most)
{
    Handle h;
    Wide w;
    char f[220];
    u64 n = 0;
    u32 got = 0;
    if (!file_exists(name)) renamed(with(name, ".3dd-new", f, sizeof f), name);     // the power went between two names
    if (R_FAILED(FSUSER_OpenFile(&h, sd, path(name, &w), FS_OPEN_READ, 0))) return NULL;
    char *b = NULL;
    if (R_SUCCEEDED(FSFILE_GetSize(h, &n)) && n <= most && (b = malloc(n + 1))) {
        if (n && (R_FAILED(FSFILE_Read(h, &got, 0, b, n)) || got != n)) { free(b); b = NULL; }
        else b[n] = 0;
    }
    FSFILE_Close(h);
    if (b && size) *size = n;
    return b;
}

static int ends(const char *s, const char *e) { const size_t a = strlen(s), b = strlen(e); return a > b && !strcmp(s + a - b, e); }
static int by_name(const void *a, const void *b) { return strcasecmp(((const Entry *)a)->name, ((const Entry *)b)->name); }

int folder_list(const char *name, Entry *e, int most)
{
    static FS_DirectoryEntry d[16];
    char p[220], t[220];
    int n = 0;
    for (int pass = 0; pass < 2; pass++) {          // first tidy up, then look
        Handle h;
        Wide w;
        if (R_FAILED(FSUSER_OpenDirectory(&h, sd, path(name, &w)))) return 0;
        for (u32 got = 0; R_SUCCEEDED(FSDIR_Read(h, &got, COUNT(d), d)) && got;)
            for (u32 i = 0; i < got; i++) {
                char s[100];
                const ssize_t l = utf16_to_utf8((u8 *)s, d[i].name, sizeof s - 1);
                s[l < 0 ? 0 : imin(l, sizeof s - 1)] = 0;
                if (!pass) {
                    snprintf(p, sizeof p, "%s/%s", name, s);
                    if (ends(s, ".3dd-part")) gone(p);
                    else if (ends(s, ".3dd-new")) { snprintf(t, sizeof t, "%.*s", (int)strlen(p) - 8, p); gone(t); renamed(p, t); }
                } else if (n < most && s[0] != '.') {
                    snprintf(e[n].name, sizeof e[n].name, "%s", s);
                    e[n].size = d[i].fileSize;
                    e[n++].folder = (d[i].attributes & FS_ATTRIBUTE_DIRECTORY) != 0;
                }
            }
        FSDIR_Close(h);
    }
    qsort(e, n, sizeof *e, by_name);
    return n;
}

void card_room(u64 *left, u64 *all)
{
    FS_ArchiveResource r;
    *left = *all = 0;
    if (R_FAILED(FSUSER_GetSdmcArchiveResource(&r))) return;
    *left = (u64)r.freeClusters * r.clusterSize;
    *all = (u64)r.totalClusters * r.clusterSize;
}
