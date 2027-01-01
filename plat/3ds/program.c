// SPDX-License-Identifier: MIT
//
// Running as an ordinary program, from the Homebrew Menu or at power-on. The
// HOME Menu's place gets a file like this one of its own later.
#include "n3ds.h"
#include <stdio.h>
#include <stdlib.h>

// The desktop's own limit, even while 64 MB are free: see "20 MB, always" in docs/HOME-MENU.md.
u32 __ctru_heap_size = 7 << 20;
u32 __ctru_linear_heap_size = 13 << 19;     // 6.5 MB: the screens and every picture
u32 __stacksize__ = 64 << 10;

static int asleep;

static void system_says(APT_HookType what, void *a)
{
    (void)a;
    if (what == APTHOOK_ONSUSPEND) desk_pause();
    else if (what == APTHOOK_ONRESTORE) desk_resume();
    else if (what == APTHOOK_ONSLEEP && !asleep++) desk_sleep();
    else if (what == APTHOOK_ONWAKEUP) asleep = 0;
}

static void look(Input *in)
{
    static const u32 key[12] = { KEY_A, KEY_B, KEY_X, KEY_Y, KEY_L, KEY_R, KEY_START, KEY_SELECT, KEY_DUP, KEY_DDOWN, KEY_DLEFT, KEY_DRIGHT };
    hidScanInput();
    const u32 h = hidKeysHeld();
    in->held = 0;
    for (int i = 0; i < 12; i++) if (h & key[i]) in->held |= 1u << i;
    circlePosition c;
    hidCircleRead(&c);
    in->cx = c.dx;
    in->cy = c.dy;
    in->touch = (h & KEY_TOUCH) != 0;
    if (in->touch) {
        touchPosition t;
        hidTouchRead(&t);
        in->tx = t.px;
        in->ty = t.py;
    }
    in->slider = (u8)(osGet3DSliderState() * 100 + .5f);
}

static void sorry(const char *what)         // too early for anything nicer
{
    gfxInitDefault();
    consoleInit(GFX_TOP, NULL);
    printf("3DS Desktop couldn't start:\n%s\n\nPress START.\n", what);
    while (aptMainLoop()) {
        hidScanInput();
        if (hidKeysDown() & KEY_START) break;
        gspWaitForVBlank();
    }
    gfxExit();
}

int main(int argc, char **argv)
{
    const char *self = argc > 0 && argv[0] ? argv[0] : "";
    if (!card_begin()) { sorry("the SD card can't be read"); return 0; }
    if (!screen_begin()) { sorry("not enough memory for the screens"); return 0; }
    machine_begin(self);
    int how = GO_ON;
    aptHookCookie hook;
    if (desk_begin()) {
        aptHook(&hook, system_says, NULL);
        Input in = { 0 };
        while (aptMainLoop() && how == GO_ON) {
            look(&in);
            how = desk_frame(&in);
        }
        aptUnhook(&hook);
    }
    desk_end();
    if (how == RESTART) start_next(self);
    if (how == SWITCH_OFF && R_SUCCEEDED(ptmSysmInit())) {
        PTMSYSM_ShutdownAsync(0);
        ptmSysmExit();
    }
    machine_end();
    screen_end();
    card_end();
    return 0;
}
