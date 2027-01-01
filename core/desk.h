// The system's own insides, shared between the files in core/.
#pragma once
#include "app.h"
#include "plat.h"

enum { TOP_W = 400, TOP_H = 240, BOT_W = 320, BOT_H = 240, MENU_H = 18, TITLE_H = 16, TAB_H = 24, WINS = 8, SPOTS = 64 };
#define HOME_DIR "/3ds/3ds-desktop"
#define VERSION "0.1"

typedef struct { s16 x, y, w, h; int id; } Spot;
typedef struct { Spot s[SPOTS]; int n, hot; } Spots;    // what can be pressed on one surface, and what is being pressed
extern Spots *spots_now;                                // where spot() puts them while something is being drawn
int  spots_at(const Spots *s, int x, int y);            // the id there, 0 = none

// ---- settings
typedef struct {
    u8 theme, wall, pointer, lights;
    u8 depth, lift, move, pad_speed, touch_speed;
    u8 sound, startup, clock24, last_tune;
} Settings;
extern Settings set;
extern const Settings set_normal;
enum { MOVE_PAD, MOVE_TOUCH, MOVE_BOTH };
enum { LIFT_BOTH, LIFT_POINTER, LIFT_STACK };
void settings_load(void);
void settings_apply(void);              // after a change: new colours, pointer, everything
void settings_changed(void);            // shows right away, and is saved a moment later
void settings_tick(void);
static inline void sound(int id) { if (set.sound) plat_sound(id); }

// ---- windows
typedef struct {
    const App *app;
    void *me;
    char title[48];
    s16 x, y, w, h;
    Area was;                           // before it filled the screen or a half
    u8 fit;                             // FREE, FULL, HALF_LEFT, HALF_RIGHT
    u8 star, dirty;
    Pic *pic;
    s16 pw, ph;                         // how big its picture's room is
    s16 dw, dh;                         // how big it was when it was drawn last, 0 = not yet
    u8 dfree;                           // and if it had a shadow then
    Spots spots;
} Win;
enum { FREE, FULL, HALF_LEFT, HALF_RIGHT };
extern Win *order[WINS];                // back to front
extern int nwins;
extern Win *cur;                        // whose call is running
static inline Win *front(void) { return nwins ? order[nwins - 1] : NULL; }
Area win_inside(const Win *w);          // on the screen
void win_raise(Win *w);
void win_to_back(Win *w);
void win_fit(Win *w, int fit);
void win_move(Win *w, int x, int y);
void win_size(Win *w, int wd, int h);
void win_shut(Win *w);                  // now, without asking
void win_ask_shut(Win *w);              // asks first when there is work in it
int  win_draw(Win *w);                  // 0 = no board left in this frame
Win *win_at(int x, int y);
int  win_part(const Win *w, int x, int y);  // P_...
enum { P_NONE, P_INSIDE, P_TITLE, P_CLOSE, P_BACK, P_FILL, P_GRIP };
int  win_event(Win *w, Event *e);       // turns screen places into window places
void side_by_side(void);
void close_all(void);

// ---- the top screen: desktop, menu bar, menus, pointer, notes
void top_dirty(void);                   // everything there, for a new theme
void top_forget(void);                  // lets go of its pictures
int  top_begin(void);
int  top_draw(void);                    // draws what changed. 0 = ran out of boards
int  top_scene(Sprite *s);              // gives back how many
void bar_dirty(void);
void desk_dirty(void);
void menu_popup(const Item *items, int n, int x, int y, void *me);
int  menu_open(void);
void menu_shut(void);
int  menu_click(int x, int y);          // 1 = it was for the menus
int  menu_hover(int x, int y);
int  desk_click(int x, int y, int twice);
void desk_options(int x, int y);
void top_tick(void);
extern float ptr_x, ptr_y;
extern int snap_hint;                   // while dragging to an edge: FREE or the fit it will get
int  top_spots(Spot *out, int most);    // everywhere the D-pad can jump to

// ---- the bottom screen
enum { TAB_KEYS, TAB_APP, TAB_SPACES, TAB_POPPOL };
extern int tab;
void deck_dirty(void);
void deck_forget(void);
int  deck_begin(void);
int  deck_draw(void);
int  deck_scene(Sprite *s);
void deck_touch(const Input *in, int was);      // was: the stylus was down in the frame before
int  deck_button(u32 down);             // a question or the window list takes the buttons first. 1 = taken
int  asking(void);
void deck_windows(int on);              // the list of open windows
int  deck_windows_on(void);
void key_send(int key);
void spaces_used(const App *a);
void spaces_load(const char *line);
int  spaces_line(char *out, int room);

// ---- work beside the screen, with word back when it is done
int  beside(int (*work)(void *), void (*then)(int result, void *arg), void *arg);   // 0 = too many at once
int  save_beside(const char *name, void *data, u32 n, void (*then)(int ok, void *arg), void *arg);  // data was malloc'ed, and is freed for you
void jobs_tick(void);
int  jobs_busy(void);
void jobs_finish(int most_ms);          // waits for them: before the screen or the card goes away
int  save_now(const char *name, const void *data, u32 n);

// ---- screenshots, and the rest
void shot_ask(void);
int  shot_tick(void);                   // 1 = show the same picture again, it is being copied
void leave_ask(void);
extern int leaving;
int  png_write(const char *name, const u16 *top, const u16 *bottom);
void tap_click(void);                   // a tap on the touch pad
extern int show_always;                 // even when nothing moved, for the speed test
int  bench_running(void);
void bench_tick(Input *in);
extern u32 now;                         // ms, the same for the whole frame
