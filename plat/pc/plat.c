// SPDX-License-Identifier: MIT
//
// The PC test's 3DS: it keeps pictures, puts them on two pretend screens, and
// has a folder for a card. It is stricter than the real one where that helps:
// memory ends where it will end on the console, and a file may never grow.
#include "pc.h"
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

u16 pc_top[2][400 * 240], pc_bottom[320 * 240];
u32 pc_ms, pc_shown, pc_passed;
int pc_battery = 80;
char pc_root[256] = ".";
int pc_cut = -1, pc_ops, pc_full;       // the power goes at that step; steps so far; a card without room
const char *pc_bad;                     // the first rule that was broken

static void bad(const char *what) { if (!pc_bad) { pc_bad = what; fprintf(stderr, "BROKEN RULE: %s\n", what); } }

// -------------------------------------------------------------------- memory
void *__real_malloc(size_t n);
void __real_free(void *p);
static size_t heap, heap_most, pics, pics_most;
int pc_scarce;                          // now and then there is no memory, to see what happens then

static void *take(size_t n, int zero)
{
    static u32 r = 1;
    if (pc_scarce && (r = r * 1103515245 + 12345) >> 16 & 1023) { }
    else if (pc_scarce) return NULL;
    if (heap + n > HEAP_MAX) return NULL;
    size_t *p = __real_malloc(n + 16);
    if (!p) return NULL;
    p[0] = n;
    heap += n;
    if (heap > heap_most) heap_most = heap;
    if (zero) memset(p + 2, 0, n);
    else memset(p + 2, 0xCD, n);
    return p + 2;
}
void *__wrap_malloc(size_t n) { return take(n, 0); }
void *__wrap_calloc(size_t a, size_t b) { return take(a * b, 1); }
void __wrap_free(void *p) { if (p) { size_t *q = (size_t *)p - 2; heap -= q[0]; __real_free(q); } }
void *__wrap_realloc(void *p, size_t n)
{
    void *q = take(n, 0);
    if (q && p) { const size_t was = ((size_t *)p - 2)[0]; memcpy(q, p, was < n ? was : n); __wrap_free(p); }
    return q;
}
size_t pc_heap_now(void) { return heap; }

// ------------------------------------------------------------------- pictures
struct Pic { int w, h, pw, ph; u16 *px; };
static u16 board[2][512 * 256];
static int used;

Pic *pic_new(int w, int h)
{
    int pw = 64, ph = 64;
    while (pw < w) pw *= 2;
    while (ph < h) ph *= 2;
    if (pw > 512 || ph > 256) { bad("a picture bigger than 512 x 256"); return NULL; }
    const size_t n = pw * ph * 2;
    if (pics + n > PICS_MAX || pc_scarce > 1) return NULL;
    Pic *p = __real_malloc(sizeof *p);
    *p = (Pic){ w, h, pw, ph, __real_malloc(n) };
    for (size_t i = 0; i < n / 2; i++) p->px[i] = 0xF83F;      // whatever shows this was never drawn
    pics += n;
    if (pics > pics_most) pics_most = pics;
    return p;
}
void pic_free(Pic *p) { if (p) { pics -= p->pw * p->ph * 2; __real_free(p->px); __real_free(p); } }
size_t pc_pics_now(void) { return pics; }

u16 *pic_board(const Pic *p, int *stride)
{
    if (used == 2 || !p) return NULL;
    *stride = p->pw;
    for (int i = 0; i < 512 * 256; i++) board[used][i] = 0x07C1;    // and this, that a drawing left dots out
    return board[used++];
}
void pic_put(Pic *p, int w, int h)
{
    if (!p || w > p->pw || h > p->ph) { bad("a drawing bigger than its picture"); return; }
    for (int y = 0; y < h; y++) memcpy(p->px + y * p->pw, board[used - 1] + y * p->pw, w * 2);
    pics_changed++;
}

static void put(u16 *to, int w, int h, const Sprite *s, int n, int side)
{
    for (; n--; s++) {
        if (s->pic && (s->sx + s->w > s->pic->pw || s->sy + s->h > s->pic->ph)) { bad("more shown than the picture has"); continue; }
        const int x0 = s->x + s->lift * side;
        for (int y = 0; y < s->h; y++)
            for (int x = 0; x < s->w; x++) {
                const int i = x0 + x, j = s->y + y;
                const u16 c = s->pic ? s->pic->px[(s->sy + y) * s->pic->pw + s->sx + x] : s->fill;
                if ((c & 1) && i >= 0 && i < w && j >= 0 && j < h) to[j * w + i] = c;
            }
    }
}

// ----------------------------------------------------------------------- jobs
static struct { void (*work)(void *); void *arg; } line[8];
static int waiting;
static void turn(void)
{
    used = 0;
    pc_passed++;
    pc_ms += pc_passed % 3 ? 17 : 16;
    if (waiting && pc_passed % 3 == 0) {        // it gets done, but never at once
        void (*w)(void *) = line[0].work;
        void *a = line[0].arg;
        memmove(line, line + 1, --waiting * sizeof *line);
        w(a);
    }
}
int plat_job(void (*work)(void *), void *arg)
{
    if (waiting == 8) return 0;
    line[waiting].work = work;
    line[waiting++].arg = arg;
    return 1;
}
void plat_rest(int ms) { (void)ms; turn(); }
void plat_idle(void) { turn(); }

void plat_show(const Sprite *top, int ntop, const Sprite *bottom, int nbottom, int eyes)
{
    for (int e = 0; e < 2; e++) {
        for (int i = 0; i < 400 * 240; i++) pc_top[e][i] = 0xF83F;
        put(pc_top[e], 400, 240, top, ntop, eyes == 2 ? e ? -1 : 1 : 0);
    }
    for (int i = 0; i < 320 * 240; i++) pc_bottom[i] = 0xF83F;
    put(pc_bottom, 320, 240, bottom, nbottom, 0);
    pc_shown++;
    turn();
}

int plat_grab(u16 *a, u16 *b) { memcpy(a, pc_top[0], sizeof pc_top[0]); memcpy(b, pc_bottom, sizeof pc_bottom); return 1; }

// ------------------------------------------------------------- about itself
void plat_status(Status *s)
{
    *s = (Status){ .hour = 23, .min = 46 + pc_ms / 60000 % 10, .day = 1, .month = 1, .year = 2027, .battery = pc_battery, .wifi = 3 };
}
u32 plat_ms(void) { return pc_ms; }
void plat_speed(Speed *s) { *s = (Speed){ pc_shown, pc_passed, 1.5f, 3.f }; }
void plat_memory(Memory *m) { *m = (Memory){ heap, HEAP_MAX, pics, PICS_MAX, 0 }; }
size_t pc_most(void) { return heap_most + pics_most; }
void plat_sound(int id) { if (id < 0 || id >= SND_N) bad("a sound that isn't there"); }
const char *plat_name(void) { return "the PC test"; }
void plat_crash_test(void) { fprintf(stderr, "the crash page\n"); }

// ---------------------------------------------------------------------- files
static int why;
int out_why(void) { return why; }

static const char *real(const char *name, char *b)
{
    if (name[0] != '/' || strstr(name, "..")) bad("a file name that doesn't start at the card's root");
    snprintf(b, 512, "%s%s", pc_root, name);
    return b;
}
static void step(void)                  // everything that changes the card goes through here
{
    if (pc_cut >= 0 && pc_ops == pc_cut) { fflush(stdout); _exit(42); }
    pc_ops++;
}

struct Out { FILE *f; u32 room, at; int known; char name[200], part[220]; };
Out *out_open(const char *name, u32 size)
{
    char b[512];
    why = FE_NONE;
    if (pc_full) { why = FE_FULL; return NULL; }
    Out *o = __real_malloc(sizeof *o);
    memset(o, 0, sizeof *o);
    snprintf(o->name, sizeof o->name, "%s", name);
    snprintf(o->part, sizeof o->part, "%s.3dd-part", name);
    step();
    o->f = fopen(real(o->part, b), "wb");
    if (!o->f) { why = FE_NAME; __real_free(o); return NULL; }
    o->known = size != 0;
    o->room = size ? size : 4 << 20;
    step();
    if (ftruncate(fileno(o->f), o->room)) bad("no room on the PC");
    return o;
}
int out_write(Out *o, const void *d, u32 n)
{
    while (o->at + n > o->room) {
        if (o->known) { bad("more written than the room that was asked for"); return 0; }
        o->room += 4 << 20;
        if (ftruncate(fileno(o->f), o->room)) return 0;
    }
    step();
    fwrite(d, 1, n, o->f);
    fflush(o->f);
    o->at += n;
    return 1;
}
int out_done(Out *o)
{
    char a[512], b[512], n[240];
    step();
    if (ftruncate(fileno(o->f), o->at)) { }
    fclose(o->f);
    snprintf(n, sizeof n, "%s.3dd-new", o->name);
    step();
    remove(real(n, b));
    rename(real(o->part, a), b);
    step();
    remove(real(o->name, a));
    step();
    rename(b, a);
    step();
    __real_free(o);
    return 1;
}
void out_drop(Out *o)
{
    char a[512];
    fclose(o->f);
    remove(real(o->part, a));
    __real_free(o);
}

static void *read_it(const char *path, u32 *size, u32 most)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    const long n = ftell(f);
    rewind(f);
    char *b = n < 0 || (u32)n > most ? NULL : __wrap_malloc(n + 1);
    if (b) { b[fread(b, 1, n, f)] = 0; if (size) *size = n; }
    fclose(f);
    return b;
}
void *file_read(const char *name, u32 *size, u32 most)
{
    char b[512], c[512], n[240];
    real(name, b);
    snprintf(n, sizeof n, "%s.3dd-new", name);
    if (access(b, F_OK) && !access(real(n, c), F_OK)) rename(c, b);     // the power went between two names
    return read_it(b, size, most);
}
int file_exists(const char *name) { char b[512]; return !access(real(name, b), F_OK); }
int file_remove(const char *name) { char b[512]; if (!file_exists(name)) return 0; step(); return !remove(real(name, b)); }
int folder_make(const char *name) { char b[512]; return !mkdir(real(name, b), 0777) || errno == EEXIST; }

static int ends(const char *s, const char *e) { const size_t a = strlen(s), b = strlen(e); return a > b && !strcmp(s + a - b, e); }
static int by_name(const void *a, const void *b) { return strcmp(((const Entry *)a)->name, ((const Entry *)b)->name); }

int folder_list(const char *name, Entry *e, int most)
{
    char b[512], c[1024], t[1024];
    int n = 0;
    real(name, b);
    for (int pass = 0; pass < 2; pass++) {      // first tidy up, then look
        DIR *d = opendir(b);
        if (!d) return 0;
        for (struct dirent *x; (x = readdir(d));) {
            if (x->d_name[0] == '.') continue;
            snprintf(c, sizeof c, "%s/%s", b, x->d_name);
            if (!pass && ends(x->d_name, ".3dd-part")) remove(c);
            else if (!pass && ends(x->d_name, ".3dd-new")) {
                strcpy(t, c);
                t[strlen(t) - 8] = 0;
                remove(t);
                rename(c, t);
            } else if (pass && n < most) {
                struct stat s;
                stat(c, &s);
                snprintf(e[n].name, sizeof e[n].name, "%s", x->d_name);
                e[n].size = s.st_size;
                e[n++].folder = S_ISDIR(s.st_mode);
            }
        }
        closedir(d);
    }
    qsort(e, n, sizeof *e, by_name);
    return n;
}
void card_room(u64 *a, u64 *b) { *a = pc_full ? 0 : 16300000000ull; *b = 63800000000ull; }
