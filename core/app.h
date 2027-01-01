// What an app is to the system. No app is named in the system's code: what it needs to know is in here.
// Everything but the title, size and draw can be left out. All calls are about the window they are for.
#pragma once
#include "draw.h"

enum { K_LEFT = 0x100, K_RIGHT, K_UP, K_DOWN, K_ENTER, K_BACK, K_UNDO, K_CUT, K_COPY, K_PASTE, K_ALL, K_SAVE, K_TAB };

typedef struct { void *me; const char *text; int n; } Args;
typedef struct {                        // something PopPol, a menu or a button can do
    const char *name;                   // "save"
    const char *ask;                    // how people say it, for PopPol: "save {file} | keep {file}"
    const char *confirm;                // none = just does it
    int  (*can)(const Args *a);         // is it possible right now?
    void (*run)(const Args *a);
    int  undoable;
} Action;

typedef struct { const char *label; const Action *act; const char *hint; } Item;    // no label = a line
typedef struct { const char *title; const Item *items; int n; } Menu;
enum { BT_PLAIN, BT_MAIN, BT_GOLD, BT_BAD, BT_KEY, BT_OFF };
typedef struct { const char *label; int kind; const Action *act; } Button;
typedef struct { const char *label; int key; } Key;

enum { E_CLICK, E_DOUBLE, E_DRAG, E_DROP, E_KEY, E_SCROLL };
typedef struct {
    int kind;
    int x, y;                           // in the window; for scrolling, y is how far
    int id;                             // the spot that was pressed, 0 = none
    int key;
} Event;

typedef struct {                        // the App tab's closer look
    char title[48];
    struct { const char *what; char is[64]; } line[5];
    int lines;
    const char *hint;
} About;

typedef struct App {
    const char *title;                  // the window's name, and how everyone calls it
    u8  icon;
    s16 w, h, min_w, min_h;
    const char *opens;                  // "txt md log"  file kinds, for Open with
    u32 memory;                         // the most it may use
    u8  hidden;                         // not in Spaces or on the desktop
    u8  one;                            // only one window of it

    const Menu   *menus;   int nmenus;
    const Button *buttons; int nbuttons;
    const Key    *keys;    int nkeys;   // above the keyboard. An app with keys gets what is typed
    const Action *actions; int nactions;
    void (*about)(void *me, About *out);

    void *(*open)(const char *file);
    void  (*close)(void *me);
    int   (*unsaved)(void *me);
    int   (*save)(void *me);            // for the question before it closes. 1 = saved, or on its way
    void  (*backup)(void *me);
    void  (*draw)(void *me, Area a);    // a.x and a.y are 0: the origin is the window's own corner
    void  (*draw_deck)(void *me, Area a);   // the closer look drawn by the app itself
    int   (*event)(void *me, const Event *e);   // 1 = draw again
    int   (*tick)(void *me);
} App;

extern const App *const apps[];
extern const int napps;
const App *app_named(const char *title);

// ---- for an app, while one of its calls runs
void win_title(const char *name);
void win_star(int on);                  // the mark for work that isn't saved
void win_redraw(void);
void win_close(void);                   // without asking
int  win_front(void);                   // is this window the one in front?
void spot(int x, int y, int w, int h, int id);      // while drawing: this can be pressed
int  pressed(int id);                   // is it being pressed right now?

// ---- pieces everyone uses
void button(int x, int y, int w, int h, const char *label, int kind, int id);
void choices(int x, int y, int w, const char *const *items, int n, int on, int id);     // one of a few; ids go up
void scrollbar(int x, int y, int h, int at, int shown, int all);

// ---- for everyone
int  app_open(const App *a, const char *file);      // 0 = no room, and it has said so
void say(const char *words, int good);              // a line at the bottom of the top screen. good: -1 is bad news
typedef void (*Answer)(int which, void *arg);       // 0 is the first button, -1 is Cancel or B
void ask(int ic, const char *title, const char *words, const char *const *buttons, int n, Answer then, void *arg);
void ask_list(const char *title, const char (*names)[40], int n, Answer then, void *arg);   // pick one of up to 8
