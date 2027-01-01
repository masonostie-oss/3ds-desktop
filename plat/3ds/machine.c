// SPDX-License-Identifier: MIT
//
// The rest of the 3DS: the clock, the battery, sound, the thread that works
// beside the screen, and the page for when it all goes wrong.
#include "n3ds.h"
#include "../../assets/tunes.h"
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static char self[200];                  // where we were started from, for starting again

// --------------------------------------------------------------- about itself
static int mcu, ptm;

void plat_status(Status *s)
{
    memset(s, 0, sizeof *s);
    const time_t t = time(NULL);        // the 3DS's clock is local time already
    const struct tm *l = gmtime(&t);
    s->hour = l->tm_hour;
    s->min = l->tm_min;
    s->day = l->tm_mday;
    s->month = l->tm_mon + 1;
    s->year = l->tm_year + 1900;
    u8 v = 0;
    if (!mcu || R_FAILED(MCUHWC_GetBatteryLevel(&v)) || v > 100) v = ptm && R_SUCCEEDED(PTMU_GetBatteryLevel(&v)) ? v * 20 : 100;
    s->battery = v;
    if (ptm && R_SUCCEEDED(PTMU_GetBatteryChargeState(&v))) s->charging = v;
    s->wifi = osGetWifiStrength();
}

u32 plat_ms(void)
{
    static u64 first;
    const u64 t = osGetTime();
    if (!first) first = t;
    return t - first;
}

void plat_rest(int ms) { svcSleepThread(ms * 1000000ll); }
const char *plat_name(void) { return "a program, from the Homebrew Menu"; }

// --------------------------------------------------------- beside the screen
static struct { void (*work)(void *); void *arg; } line[8];
static volatile int put, taken, quit;
static LightSemaphore more;
static Thread worker;

static void work(void *a)
{
    (void)a;
    for (;;) {
        LightSemaphore_Acquire(&more, 1);
        if (quit) return;
        line[taken % 8].work(line[taken % 8].arg);
        taken++;
    }
}

int plat_job(void (*w)(void *), void *arg)
{
    if (!worker || put - taken >= 8) return 0;
    line[put % 8].work = w;
    line[put % 8].arg = arg;
    put++;
    LightSemaphore_Release(&more, 1);
    return 1;
}

// --------------------------------------------------------------------- sound
// A little three-voice sound chip, the OQ 85, as in DSi Desktop 1.2: two square
// waves that fade a step at a time and one that loops a drawn shape.
enum { RATE = 32768 };
static ndspWaveBuf snd[SND_N];
static int sound_on;

static s16 *tune(const u8 (*row)[3], const u8 *shape, u32 *len)
{
    static const u32 width[4] = { 1u << 29, 1u << 30, 1u << 31, 3u << 30 };     // 1/8, 1/4, 1/2, 3/4
    int end = 0;
    while (row[end][1]) end++;
    const int nframes = row[end][0];
    const u32 n = (u32)nframes * RATE / 60;
    s16 *out = linearAlloc(n * 2);
    if (!out) return NULL;
    u8 reg[16] = { 0 };                 // registers 32 to 47
    u32 ph[3] = { 0 }, step[3] = { 0 }, wide[2] = { 0 }, i = 0;
    int vol[2] = { 0 }, count[2] = { 0 }, low = 0;
    for (int f = 0; f < nframes; f++) {
        for (; row[0][1] && row[0][0] == f; row++) {
            const int r = row[0][1] - 32, v = r >> 2;   // v: which voice
            reg[r] = row[0][2];
            if ((r & 3) == 1 && v < 2 && (reg[r] & 128)) { vol[v] = reg[r + 1] >> 4; count[v] = 0; }
            if (r == 9 && (reg[r] & 128)) ph[2] = 0;
            if ((r & 3) == 2) continue;
            const u32 pitch = (u32)(reg[v * 4] | (reg[v * 4 + 1] & 7) << 8) + 1;
            step[v] = (u32)(((u64)(v < 2 ? 500000 : 125000) << 32) / (RATE * 2) / pitch);
            if (v < 2) wide[v] = width[reg[v * 4 + 1] >> 5 & 3];
        }
        const int quiet = reg[10] & 3;  // the shape at full, half or a quarter
        for (const u32 to = (u32)(f + 1) * RATE / 60; i < to && i < n; i++) {
            if (!(i & 511))
                for (int v = 0; v < 2; v++) {
                    const int fade = reg[v * 4 + 2] & 7;
                    if (fade && ++count[v] >= fade) { count[v] = 0; if (vol[v]) vol[v]--; }
                }
            int x = 0;
            for (int k = 0; k < 2; k++) {       // twice as fine as the output: smoother
                if ((ph[0] += step[0]) < wide[0]) x += vol[0];
                if ((ph[1] += step[1]) < wide[1]) x += vol[1];
                ph[2] += step[2];
                if (quiet) { const u32 a = ph[2] >> 27; x += (a & 1 ? shape[a >> 1] & 15 : shape[a >> 1] >> 4) >> (quiet - 1); }
            }
            const int y = x * 480 - (low >> 9);     // take out the constant part
            low += y;
            out[i] = y > 32767 ? 32767 : y < -32767 ? -32767 : y;
        }
    }
    *len = n;
    return out;
}

static s16 *tick(u32 *len)
{
    const u32 n = 460;
    s16 *out = linearAlloc(n * 2);
    for (u32 i = 0; out && i < n; i++) out[i] = (i / 18 & 1 ? 1 : -1) * (int)(n - i) * 9;
    *len = n;
    return out;
}

void plat_sound(int id)
{
    if (!sound_on || id < 0 || id >= SND_N) return;
    ndspWaveBuf *b = &snd[id];
    if (!b->data_vaddr) {
        u32 n = 0;
        const s16 *d = id == SND_SUNRISE ? tune(tune_sunrise, tune_waves[0], &n) : id == SND_NIGHT_OWL ? tune(tune_night_owl, tune_waves[1], &n) :
                       id == SND_FIRST_CHIME ? tune(tune_first_chime, tune_waves[0], &n) : id == SND_DONE ? tune(tune_done, tune_waves[0], &n) :
                       id == SND_ERROR ? tune(tune_error, tune_waves[0], &n) : tick(&n);
        if (!d) return;
        DSP_FlushDataCache(d, n * 2);
        b->data_vaddr = d;
        b->nsamples = n;
    }
    const int ch = id <= SND_FIRST_CHIME ? 0 : id == SND_TICK ? 2 : 1;      // one of each kind at a time
    ndspChnReset(ch);
    ndspChnSetInterp(ch, NDSP_INTERP_LINEAR);
    ndspChnSetRate(ch, RATE);
    ndspChnSetFormat(ch, NDSP_FORMAT_MONO_PCM16);
    float mix[12] = { 0 };
    mix[0] = mix[1] = ch ? .55f : .8f;
    ndspChnSetMix(ch, mix);
    b->status = NDSP_WBUF_FREE;
    ndspChnWaveBufAdd(ch, b);
}

// -------------------------------------------------------------- what is next
// Luma's homebrew loader starts the .3dsx we name when this one ends; without a
// name it is the Homebrew Menu.
void start_next(const char *path)
{
    Handle h;
    if (!strncmp(path, "sdmc:/", 6)) path += 5;
    if (path[0] != '/' || R_FAILED(svcConnectToPort(&h, "hb:ldr"))) return;
    static u32 args[0x400 / 4];         // how many there are, then the words: only its own name
    args[0] = 1;
    strncpy((char *)(args + 1), path, sizeof args - 8);
    u32 *c = getThreadCommandBuffer();
    c[0] = IPC_MakeHeader(2, 0, 2);
    c[1] = IPC_Desc_StaticBuffer(strlen(path) + 1, 0);
    c[2] = (u32)path;
    if (R_SUCCEEDED(svcSendSyncRequest(h)) && R_SUCCEEDED((Result)c[1])) {
        c[0] = IPC_MakeHeader(3, 0, 2);
        c[1] = IPC_Desc_StaticBuffer(sizeof args, 1);
        c[2] = (u32)args;
        svcSendSyncRequest(h);
    }
    svcCloseHandle(h);
}

// ------------------------------------------------------------ the crash page
static u8 crash_stack[16 << 10] __attribute__((aligned(8)));
static ERRF_ExceptionData crash_data;
static u16 page[512 * 240];
static int crashes;

static void show_page(int bottom, const char *kind, const u32 *r)
{
    const int w = desk_draw_crash(page, 512, bottom, kind, r);
    u16 *fb = (u16 *)gfxGetFramebuffer(bottom ? GFX_BOTTOM : GFX_TOP, GFX_LEFT, NULL, NULL);
    for (int x = 0; x < w; x++) for (int y = 0; y < 240; y++) fb[x * 240 + 239 - y] = page[y * 512 + x];
}

static char *put_hex(char *p, const char *name, u32 v)
{
    while (*name) *p++ = *name++;
    *p++ = ' ';
    for (int i = 28; i >= 0; i -= 4) *p++ = "0123456789ABCDEF"[v >> i & 15];
    *p++ = '\n';
    return p;
}

static void __attribute__((noreturn)) crashed(ERRF_ExceptionInfo *e, CpuRegisters *g)
{
    static u32 r[17];
    for (int i = 0; i < 13; i++) r[i] = g->r[i];
    r[13] = g->sp;
    r[14] = g->lr;
    r[15] = g->pc;
    r[16] = e->far;
    const char *kind = e->type == ERRF_EXCEPTION_DATA_ABORT ? "It reached for memory that isn't there." : e->type == ERRF_EXCEPTION_PREFETCH_ABORT ? "It jumped to a place that isn't there." :
                       e->type == ERRF_EXCEPTION_UNDEFINED ? "It ran something that isn't a program." : "A sum went wrong.";
    if (!crashes++) {
        gfxSet3D(false);
        for (int i = 0; i < 2; i++) {   // both halves of the screen's memory, whichever shows
            show_page(0, kind, r);
            show_page(1, kind, r);
            gfxFlushBuffers();
            gfxSwapBuffers();
            svcSleepThread(50000000);
        }
        // the same few numbers for the next start to keep, straight to the card in one go
        static char t[512];
        char *p = t;
        for (const char *k = kind; *k;) *p++ = *k++;
        *p++ = '\n';
        static const char *const n[17] = { "R0", "R1", "R2", "R3", "R4", "R5", "R6", "R7", "R8", "R9", "R10", "R11", "R12", "SP", "LR", "PC", "AT" };
        for (int i = 0; i < 17; i++) p = put_hex(p, n[i], r[i]);
        Handle h;
        u32 done;
        const FS_Path at = fsMakePath(PATH_ASCII, "/3ds/3ds-desktop/crash.txt");
        if (R_SUCCEEDED(FSUSER_OpenFile(&h, sd, at, FS_OPEN_WRITE | FS_OPEN_CREATE, 0))) {
            if (R_SUCCEEDED(FSFILE_SetSize(h, p - t))) FSFILE_Write(h, &done, 0, t, p - t, FS_WRITE_FLUSH);
            FSFILE_Close(h);
        }
    }
    hidScanInput();
    for (;;) {
        svcSleepThread(16000000);
        hidScanInput();
        const u32 k = hidKeysDown();
        if (k & KEY_A) {
            start_next(self);
            aptExit();
            svcExitProcess();
        }
        if ((k & KEY_B) && R_SUCCEEDED(ptmSysmInit())) PTMSYSM_RebootAsync(0);
    }
}

static u32 *volatile nowhere = (u32 *)8;
void plat_crash_test(void)
{
    *nowhere = 1;                       // a real 3DS stops here and goes to crashed() by itself
    ERRF_ExceptionInfo e = { .type = ERRF_EXCEPTION_DATA_ABORT, .far = 8 };     // an emulator may just carry on
    CpuRegisters g = { .pc = (u32)plat_crash_test };
    crashed(&e, &g);
}

// --------------------------------------------------------- starting, stopping
void machine_begin(const char *me)
{
    strncpy(self, me ? me : "", sizeof self - 1);
    plat_ms();
    threadOnException(crashed, crash_stack + sizeof crash_stack, &crash_data);
    mcu = R_SUCCEEDED(mcuHwcInit());
    ptm = R_SUCCEEDED(ptmuInit());
    sound_on = R_SUCCEEDED(ndspInit());
    LightSemaphore_Init(&more, 0, 16);
    s32 prio = 0x30;
    svcGetThreadPriority(&prio, CUR_THREAD_HANDLE);
    worker = threadCreate(work, NULL, 32 << 10, prio + 1, 0, false);    // the same processor as the screen, behind it in line
}

void machine_end(void)
{
    quit = 1;
    LightSemaphore_Release(&more, 1);
    if (worker) { threadJoin(worker, 5000000000ull); threadFree(worker); }
    if (sound_on) ndspExit();
    for (int i = 0; i < SND_N; i++) if (snd[i].data_vaddr) linearFree((void *)snd[i].data_vaddr);
    if (ptm) ptmuExit();
    if (mcu) mcuHwcExit();
}
