// Everything the desktop asks of the machine it runs on. Each place it runs has its own
// version of these: plat/3ds for the console, plat/pc for the test. Above this line nothing
// knows what a 3DS is, which is how the whole desktop can be tried on a PC.
#pragma once
#include "types.h"

// ---- the six calls: the place we run tells the desktop, never the other way round
int  desk_begin(void);          // 0 = there wasn't enough room to start
void desk_pause(void);          // HOME, or something else takes the screen: backups, then hands off
void desk_resume(void);         // we have it back: every picture is drawn again
void desk_sleep(void);          // the lid is shut
void desk_low_battery(int pct);
void desk_end(void);

// ---- one turn of the desktop
enum { B_A = 1, B_B = 2, B_X = 4, B_Y = 8, B_L = 16, B_R = 32, B_START = 64, B_SELECT = 128, B_UP = 256, B_DOWN = 512, B_LEFT = 1024, B_RIGHT = 2048 };
typedef struct {
    u32 held;                   // B_..., down right now
    s16 cx, cy;                 // Circle Pad, -156 to 156, up is plus
    s16 tx, ty;                 // the stylus on the bottom screen
    u8  touch;
    u8  slider;                 // the 3D slider, 0 to 100
} Input;
enum { GO_ON, LEAVE, RESTART, SWITCH_OFF };
int desk_frame(const Input *in);        // one of the above
int desk_draw_crash(u16 *px, int stride, int bottom, const char *kind, const u32 *regs);    // one screen of the page for when it's all gone wrong

// ---- pictures: drawn on a board by the core, kept by the machine, shown as often as you like
typedef struct Pic Pic;
Pic *pic_new(int w, int h);             // up to 512 x 256; NULL = no room
void pic_free(Pic *p);
u16 *pic_board(const Pic *p, int *stride);  // somewhere to draw this picture anew; NULL = not any more in this frame
void pic_put(Pic *p, int w, int h);     // what was drawn on that board is now this picture

typedef struct {
    Pic *pic;                           // none = a plain box
    s16 x, y, w, h;                     // where on the screen, and how big
    s16 sx, sy;                         // from where in the picture
    u16 fill;
    s8  lift;                           // how many dots it comes forward, for each eye
} Sprite;
void plat_show(const Sprite *top, int ntop, const Sprite *bottom, int nbottom, int eyes);   // eyes: 1 or 2
void plat_rest(int ms);
void plat_idle(void);                   // nothing changed: wait for the next frame
int  plat_grab(u16 *top, u16 *bottom);  // what is on the screens: 400 x 240 and 320 x 240, across then down

extern int pics_changed;                // pic_put counts here, so a frame with nothing new can be skipped

// ---- what the machine says about itself
typedef struct { u8 hour, min, day, month, battery, charging, wifi; u16 year; } Status;    // battery 0 to 100, wifi 0 to 3
void plat_status(Status *s);
u32  plat_ms(void);
typedef struct { u32 shown, passed; float cpu, gpu; } Speed;    // frames shown and screen turns passed since the start; ms of the last frame
void plat_speed(Speed *s);
typedef struct { u32 heap, heap_max, pics, pics_max, vram; } Memory;
void plat_memory(Memory *m);

// ---- files. Names are whole, from the card's root: "/Documents/note.txt"
typedef struct Out Out;
Out *out_open(const char *name, u32 size);          // sets the whole room aside before the first byte. 0 = size not known
int  out_write(Out *o, const void *data, u32 n);    // collects small bits, writes up to 512 KB at a time
int  out_done(Out *o);                              // cuts off what wasn't used, closes, and only then swaps it in
void out_drop(Out *o);                              // stopped or failed: nothing is left behind
enum { FE_NONE, FE_FULL, FE_LOCKED, FE_CARD, FE_NAME };
int  out_why(void);                                 // what went wrong last, FE_...
const char *out_words(int why);                     // in words for a person

void *file_read(const char *name, u32 *size, u32 most);     // the whole file and a 0 after it; free() it. NULL = can't
int  file_exists(const char *name);
int  file_remove(const char *name);
int  folder_make(const char *name);
typedef struct { char name[64]; u32 size; u8 folder; } Entry;
int  folder_list(const char *name, Entry *e, int most);     // also tidies what a cut-short save left behind
void card_room(u64 *free_bytes, u64 *all_bytes);

// ---- work beside the screen. One at a time, in order, last in line for the processor
int  plat_job(void (*work)(void *), void *arg);     // 0 = the line is full. Use beside() in desk.h

// ---- sound
enum { SND_SUNRISE, SND_NIGHT_OWL, SND_FIRST_CHIME, SND_DONE, SND_ERROR, SND_TICK, SND_N };
void plat_sound(int id);                // the core asks set.sound first: see sound() in desk.h

// ---- the one thing that leaves
const char *plat_name(void);                        // "3DS, as a program"
void plat_crash_test(void);
