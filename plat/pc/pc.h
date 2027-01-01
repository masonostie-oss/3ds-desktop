#pragma once
#include "../../core/desk.h"
// What the desktop may use on the console. The program itself takes about 1 MB more.
enum { HEAP_MAX = 7 << 20, PICS_MAX = 7 << 19 };
extern u16 pc_top[2][400 * 240], pc_bottom[320 * 240];
extern u32 pc_ms, pc_shown, pc_passed;
extern int pc_battery, pc_cut, pc_ops, pc_full, pc_scarce;
extern char pc_root[256];
extern const char *pc_bad;
size_t pc_heap_now(void), pc_pics_now(void), pc_most(void);
