// The measurements. Each one answers a question the plan has (docs/HARDWARE.md).
#include "tests.h"
#include "video.h"
#include <citro2d.h>
#include <curl/curl.h>
#include <malloc.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <zlib.h>

Line lines[40];
int nlines;

static void say(int ok, const char *what, const char *fmt, ...)
{
    if (nlines >= 40) return;
    Line *l = &lines[nlines++];
    snprintf(l->what, sizeof l->what, "%s", what);
    va_list a;
    va_start(a, fmt);
    vsnprintf(l->got, sizeof l->got, fmt, a);
    va_end(a);
    l->ok = ok;
}

static double since(u64 t0) { return (svcGetSystemTick() - t0) / (double)SYSCLOCK_ARM11; }

// ---------------------------------------------------------------- the machine
static void t_machine(void)
{
    static const char *const names[] = { "3DS", "3DS XL", "New 3DS", "2DS", "New 3DS XL", "New 2DS XL" };
    u8 model = 255, level = 0;
    cfguInit();
    CFGU_GetSystemModel(&model);
    cfguExit();
    mcuHwcInit();
    MCUHWC_GetBatteryLevel(&level);
    mcuHwcExit();
    say(-1, "Console", "%s, battery %d%%", model < 6 ? names[model] : "unknown", level);
    extern u32 __ctru_heap_size, __ctru_linear_heap_size;
    say(-1, "Memory for the app", "%lu MB in all (kind %lu)", osGetMemRegionSize(MEMREGION_APPLICATION) >> 20, OS_KernelConfig->app_memtype);
    say(-1, "Split", "%lu MB ordinary, %lu MB for the screen and sound", __ctru_heap_size >> 20, __ctru_linear_heap_size >> 20);
    int mb = 0;
    void *keep[128];
    while (mb < 128 && (keep[mb] = malloc(1 << 20))) mb++;
    for (int i = 0; i < mb; i++) free(keep[i]);
    say(mb >= 16, "Really free", "%d MB ordinary, %lu MB screen and sound", mb, linearSpaceFree() >> 20);
}

// ------------------------------------------------- how big a brain could run
// The sum a small language model does most: weights times numbers, 8 bits
// each, over more memory than the cache holds.
#define BRAIN (1 << 20)
static s8 *wgt, *act;

static int dot8(const s8 *a, const s8 *b, int n)
{
    int sum = 0;
#ifdef __ARM_FEATURE_DSP
    for (; n > 0; n -= 4, a += 4, b += 4) {
        u32 x = *(const u32 *)a, y = *(const u32 *)b, x0, x1, y0, y1;
        asm("sxtb16 %0, %1" : "=r"(x0) : "r"(x));
        asm("sxtb16 %0, %1, ror #8" : "=r"(x1) : "r"(x));
        asm("sxtb16 %0, %1" : "=r"(y0) : "r"(y));
        asm("sxtb16 %0, %1, ror #8" : "=r"(y1) : "r"(y));
        asm("smlad %0, %1, %2, %0" : "+r"(sum) : "r"(x0), "r"(y0));
        asm("smlad %0, %1, %2, %0" : "+r"(sum) : "r"(x1), "r"(y1));
    }
#else
#error "expected an ARMv6 build"
#endif
    return sum;
}

static volatile int sink;
static volatile int core1_rows, core1_go;

static int brain_rows(volatile int *stop_when_0, double secs)
{
    u64 t0 = svcGetSystemTick();
    int rows = 0;
    while (stop_when_0 ? *stop_when_0 : since(t0) < secs) {
        for (int i = 0; i < 64; i++) sink += dot8(wgt + ((rows * 288) % (BRAIN - 288)), act, 288), rows++;
    }
    return rows;
}

static void core1_work(void *arg) { (void)arg; core1_rows = brain_rows(&core1_go, 0); }

static void t_brain(void)
{
    wgt = memalign(32, BRAIN);
    act = memalign(32, 288);
    if (!wgt || !act) { say(0, "Brain speed", "not enough memory"); free(wgt); free(act); return; }
    for (int i = 0; i < BRAIN; i++) wgt[i] = (s8)((u32)i * 7919u >> 5);
    for (int i = 0; i < 288; i++) act[i] = (s8)(i * 31);
    double one = brain_rows(NULL, 1.0) * 288 / 1e6;
    say(-1, "Brain speed, one core", "%.0f million sums a second", one);
    // the other core is the system's; an app may borrow a share of it
    Result r = APT_SetAppCpuTimeLimit(80);
    if (R_FAILED(r)) r = APT_SetAppCpuTimeLimit(30);
    u32 share = 0;
    APT_GetAppCpuTimeLimit(&share);
    core1_go = 1;
    Thread t = threadCreate(core1_work, NULL, 16 * 1024, 0x30, 1, false);
    double both = one;
    if (t) {
        u64 t0 = svcGetSystemTick();
        int here = brain_rows(NULL, 1.0);
        core1_go = 0;
        threadJoin(t, U64_MAX);
        threadFree(t);
        both = (here + core1_rows) * 288 / 1e6 / since(t0);
    }
    say(t != NULL, "Brain speed, both cores", "%.0f million (%lu%% of core 2 allowed)", both, share);
    say(both / 15.2 >= 4, "Story model, 15M size", "about %.1f word pieces a second at best", both / 15.2);
    free(wgt);
    free(act);
}

// ------------------------------------------------------------------- the card
static void t_card(void)
{
    const int N = 4 << 20, B = 64 << 10;
    char *b = memalign(64, B);
    for (int i = 0; i < B; i++) b[i] = (char)(i * 37);
    u64 t0 = svcGetSystemTick();
    FILE *f = fopen("sdmc:/3ds-desktop-test.tmp", "wb");
    int ok = f != NULL;
    if (f) {
        setvbuf(f, NULL, _IONBF, 0);
        for (int i = 0; i < N && ok; i += B) ok = fwrite(b, 1, B, f) == (size_t)B;
        ok &= fclose(f) == 0;
    }
    double w = N / 1e6 / since(t0);
    t0 = svcGetSystemTick();
    if (ok && (f = fopen("sdmc:/3ds-desktop-test.tmp", "rb"))) {
        setvbuf(f, NULL, _IONBF, 0);
        for (int i = 0; i < N && ok; i += B) ok = fread(b, 1, B, f) == (size_t)B;
        fclose(f);
    }
    double r = N / 1e6 / since(t0);
    // the swap a safe save needs: is a rename over an existing file allowed?
    f = fopen("sdmc:/3ds-desktop-test.new", "wb");
    if (f) fclose(f);
    int swap = rename("sdmc:/3ds-desktop-test.new", "sdmc:/3ds-desktop-test.tmp") == 0;
    remove("sdmc:/3ds-desktop-test.new");
    remove("sdmc:/3ds-desktop-test.tmp");
    free(b);
    say(ok, "SD card", ok ? "writes %.1f MB/s, reads %.1f MB/s" : "could not write", w, r);
    say(-1, "Rename over a file", "%s", swap ? "works" : "refused, so remove first");
}

static void t_zip(void)
{
    const uLong N = 1 << 20;
    uLongf zn = compressBound(N), un = N;
    Bytef *a = malloc(N), *z = malloc(zn);
    static const char w[] = "the desk has a note about the owl and a list of things to do before the trip on saturday ";
    if (!a || !z) { say(0, "Zip", "not enough memory"); free(a); free(z); return; }
    u32 r = 1;
    for (uLong i = 0; i < N; i++) { r = r * 1103515245 + 12345; a[i] = (r >> 24) < 24 ? 'a' + (r >> 16) % 26 : w[i % (sizeof w - 1)]; }
    u64 t0 = svcGetSystemTick();
    int ok = compress2(z, &zn, a, N, 6) == Z_OK;
    double c = 1 / since(t0);
    t0 = svcGetSystemTick();
    ok &= uncompress(a, &un, z, zn) == Z_OK && un == N;
    say(ok, "Zip", "packs %.1f MB/s, unpacks %.1f MB/s", c, 1 / since(t0));
    free(a);
    free(z);
}

// ------------------------------------------------------- drawing with the GPU
// Six windows full of letters, drawn fresh for each eye, every frame.
static void t_windows(void)
{
    gfxSet3D(true);
    C3D_Init(C3D_DEFAULT_CMDBUF_SIZE * 4);
    C2D_Init(12288);
    C2D_Prepare();
    C3D_RenderTarget *eye[2] = { C2D_CreateScreenTarget(GFX_TOP, GFX_LEFT), C2D_CreateScreenTarget(GFX_TOP, GFX_RIGHT) };
    float cpu = 0, gpu = 0;
    u64 t0 = svcGetSystemTick();
    const int F = 120;
    for (int f = 0; f < F; f++) {
        C3D_FrameBegin(C3D_FRAME_SYNCDRAW);
        for (int e = 0; e < 2; e++) {
            C2D_TargetClear(eye[e], C2D_Color32(0x5B, 0x78, 0x94, 255));
            C2D_SceneBegin(eye[e]);
            for (int w = 0; w < 6; w++) {
                float x = 8 + w * 26 + (e ? -1 : 1) * w * .5f, y = 20 + w * 10;
                C2D_DrawRectSolid(x + 3, y + 4, 0, 240, 150, C2D_Color32(0x2F, 0x40, 0x52, 255));
                C2D_DrawRectSolid(x, y, 0, 240, 150, C2D_Color32(0x1F, 0x20, 0x24, 255));
                C2D_DrawRectSolid(x + 1, y + 1, 0, 238, 148, C2D_Color32(0xFB, 0xFB, 0xF8, 255));
                for (int i = 0; i < 480; i++)
                    C2D_DrawRectSolid(x + 6 + (i % 40) * 5.7f, y + 22 + (i / 40) * 10, 0, 4, 7, C2D_Color32(0x1F, 0x20, 0x24 + (f & 63), 255));
            }
            C2D_Flush();
        }
        C3D_FrameEnd(0);
        cpu += C3D_GetProcessingTime();
        gpu += C3D_GetDrawingTime();
    }
    double fps = F / since(t0);
    C2D_Fini();
    C3D_Fini();
    gfxSet3D(false);
    gfxSetScreenFormat(GFX_TOP, GSP_RGB565_OES);
    gfxSetScreenFormat(GFX_BOTTOM, GSP_RGB565_OES);
    say(fps > 50, "Six full windows in 3D", "%.0f a second (%.1f ms to plan, %.1f to draw)", fps, cpu / F, gpu / F);
}

// --------------------------------------------------------------------- video
static void t_video(void)
{
    VideoSpeed v;
    if (!video_speed("romfs:/clip.mpg", &v)) { say(0, "Video", "the clip didn't open"); return; }
    say(v.decode >= 30, "Video, unpacking only", "%.0f pictures a second, slowest %.0f ms", v.decode, v.worst_ms);
    say(v.show >= 28, "Video, with colours", "%.0f a second (needs 24 to 30)", v.show);
}

// --------------------------------------------------------------------- sound
static void t_sound(void)
{
    Result r = ndspInit();
    if (R_SUCCEEDED(r)) ndspExit();
    say(R_SUCCEEDED(r), "Sound chip", R_SUCCEEDED(r) ? "ready" : "missing sd:/3ds/dspfirm.cdc");
}

// --------------------------------------------------------- what is installed
static void t_titles(void)
{
    if (R_FAILED(amInit())) { say(0, "Installed games", "can't be read"); return; }
    u32 sd = 0, nand = 0;
    AM_GetTitleCount(MEDIATYPE_SD, &sd);
    AM_GetTitleCount(MEDIATYPE_NAND, &nand);
    u64 *ids = malloc((nand + 1) * sizeof *ids);
    u32 got = 0;
    int twl = 0;
    if (ids && R_SUCCEEDED(AM_GetTitleList(&got, MEDIATYPE_NAND, nand, ids)))
        for (u32 i = 0; i < got; i++) twl |= ids[i] == 0x0004800453524C41ULL;    // "SRLA"
    free(ids);
    amExit();
    say(-1, "Installed games and apps", "%lu on the card", sd);
    say(twl, "TWiLight Menu++", twl ? "installed, so DS games can start" : "not found, so no DS games yet");
}

// --------------------------------------------------------------------- Wi-Fi
static size_t swallow(char *p, size_t a, size_t b, void *n) { (void)p; *(size_t *)n += a * b; return a * b; }

static void t_wifi(void)
{
    u32 st = 0;
    acInit();
    ACU_GetWifiStatus(&st);
    acExit();
    if (!st) { say(0, "Wi-Fi", "off or not joined, so web tests were skipped"); return; }
    u32 *soc = memalign(0x1000, 0x80000);
    if (!soc || R_FAILED(socInit(soc, 0x80000))) { say(0, "Wi-Fi", "the network didn't start"); free(soc); return; }
    curl_global_init(CURL_GLOBAL_DEFAULT);
    static const struct { const char *name, *url; } sites[] = {
        { "https: example.com", "https://example.com/" },
        { "https: Wikipedia", "https://en.wikipedia.org/api/rest_v1/page/summary/Owl" },
        { "https: a search service", "https://api.tavily.com/" },
    };
    for (int i = 0; i < 3; i++) {
        CURL *c = curl_easy_init();
        char err[CURL_ERROR_SIZE] = "";
        size_t n = 0;
        long code = 0;
        curl_easy_setopt(c, CURLOPT_URL, sites[i].url);
        curl_easy_setopt(c, CURLOPT_CAINFO, "romfs:/cacert.pem");
        curl_easy_setopt(c, CURLOPT_USERAGENT, "3DS-Desktop-test/1");
        curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, swallow);
        curl_easy_setopt(c, CURLOPT_WRITEDATA, &n);
        curl_easy_setopt(c, CURLOPT_ERRORBUFFER, err);
        curl_easy_setopt(c, CURLOPT_TIMEOUT, 20L);
        curl_easy_setopt(c, CURLOPT_FOLLOWLOCATION, 1L);
        u64 t0 = svcGetSystemTick();
        CURLcode r = curl_easy_perform(c);
        curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &code);
        if (r == CURLE_OK) say(1, sites[i].name, "answered %ld in %.1f s, %u bytes", code, since(t0), (unsigned)n);
        else say(0, sites[i].name, "%.68s", err[0] ? err : curl_easy_strerror(r));
        curl_easy_cleanup(c);
    }
    curl_global_cleanup();
    socExit();
    free(soc);
}

// -------------------------------------------------------------------- report
void tests_run(void (*progress)(const char *, int, int))
{
    static const struct { const char *name; void (*run)(void); } t[] = {
        { "Looking at the console", t_machine }, { "Timing the SD card", t_card }, { "Zipping and unzipping", t_zip },
        { "Trying PopPol's sums", t_brain }, { "Drawing six windows", t_windows }, { "Unpacking video", t_video },
        { "Checking sound", t_sound }, { "Looking for games", t_titles }, { "Trying secure websites", t_wifi } };
    const int n = sizeof t / sizeof *t;
    nlines = 0;
    for (int i = 0; i < n; i++) { progress(t[i].name, i, n); t[i].run(); }
}

int report_save(void)
{
    FILE *f = fopen("sdmc:/3ds-desktop-test.txt", "w");
    if (!f) return 0;
    fprintf(f, "3DS Desktop TEST 1, results\n\n");
    for (int i = 0; i < nlines; i++)
        fprintf(f, "%s %-26s %s\n", lines[i].ok == 1 ? "[good]" : lines[i].ok == 0 ? "[look]" : "[fact]", lines[i].what, lines[i].got);
    return fclose(f) == 0;
}
