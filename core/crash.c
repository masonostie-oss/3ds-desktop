// SPDX-License-Identifier: MIT
//
// The page for when the desktop itself has gone wrong. It is drawn inside the
// processor's error handler, where nothing can be trusted: no files, no memory
// from malloc, no printf. Only dots.
#include "desk.h"

static void hex_line(int x, int y, const char *name, u32 v)
{
    char s[9];
    for (int i = 0; i < 8; i++) s[i] = "0123456789ABCDEF"[v >> (28 - i * 4) & 15];
    s[8] = 0;
    text(x, y, name, DIM, 0);
    text(x + 24, y, s, INK, 0);
}

// regs: r0 to r15, then the address it reached for
int desk_draw_crash(u16 *px, int stride, int bottom, const char *kind, const u32 *regs)
{
    theme_apply(TH_CLASSIC);
    if (!bottom) {
        cv_begin(px, stride, TOP_W, TOP_H);
        rect(0, 0, TOP_W, TOP_H, DESK);
        rbox(53, 54, 300, 134, SHADOW, 0, WINDOW_CORNER);
        rbox(50, 50, 300, 134, PAPER, INK, WINDOW_CORNER);
        icon_big(IC_POPPOL, 66, 70, 2);
        text(128, 68, "The desktop stopped", INK, T_BOLD | T_BIG);
        para(128, 94, "Sorry. Something went wrong inside it. What you saved is on the card, and what you were typing has a backup.", 206, INK, 0, 12);
        rbox(128, 146, 100, 24, GOLD, INK, BY_SIZE);
        text(178, 154, "A: start again", ongold(), T_MID | T_BOLD);
        text(238, 154, "B: restart the 3DS", DIM, 0);
        return TOP_W;
    }
    cv_begin(px, stride, BOT_W, BOT_H);
    rect(0, 0, BOT_W, BOT_H, PAPER);
    text(12, 12, "A photo of this page helps to fix it.", INK, T_BOLD);
    rect(12, 25, BOT_W - 24, 1, INK);
    text(12, 34, "3DS Desktop " VERSION " of " __DATE__, INK, 0);
    text(12, 47, kind, INK, 0);
    hex_line(12, 66, "PC", regs[15]);
    hex_line(112, 66, "LR", regs[14]);
    hex_line(212, 66, "SP", regs[13]);
    hex_line(12, 79, "AT", regs[16]);
    static const char *const rn[13] = { "R0", "R1", "R2", "R3", "R4", "R5", "R6", "R7", "R8", "R9", "R10", "R11", "R12" };
    for (int i = 0; i < 13; i++) hex_line(12 + i % 3 * 100, 98 + i / 3 * 13, rn[i], regs[i]);
    text(12, 220, "If nothing helps, hold the power button.", DIM, 0);
    return BOT_W;
}
