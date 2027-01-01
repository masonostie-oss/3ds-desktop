// Drawing into a picture: 16-bit colour, whole dots only, nothing blended.
// The same code runs on the 3DS and in the PC test, so a picture from the test
// is the picture on the screen, dot for dot.
#pragma once
#include "types.h"

typedef struct { u8 w, h; u16 at; } Glyph;
typedef struct { s8 x, y; u8 w, h; u16 at; } Art;

enum { R_PAPER, R_BAR, R_BAR2, R_INK, R_DIM, R_DESK, R_DESK2, R_SIDE, R_HI, R_HIINK, R_GOLD, R_CORAL, R_MINT, R_SILVER, R_SILVER2, R_DECK, R_SHADOW, R_N };
enum { IC_FILES, IC_NOTEBOOK, IC_THEATER, IC_ARCADE, IC_CODE, IC_WEB, IC_POPPOL, IC_PAINT, IC_LISTEN, IC_TIME, IC_CALCULATOR, IC_SETTINGS, IC_CAMERA,
       IC_TRASH, IC_MEMOS, IC_LINK, IC_OWLZIP, IC_FOLDER, IC_PAGE, IC_VIDEO, IC_SPEED, IC_OWL, IC_MINI_FOLDER, IC_MINI_PAGE, IC_MINI_VIDEO,
       IC_MINI_PICTURE, IC_MINI_SONG, IC_MINI_TRASH, IC_MINI_GAME, IC_N };

// Colours: 5 bits each and one that says "there is something here". 0 is see-through.
#define NONE 0
#define RGB(h) ((u16)((((h) >> 19) & 31) << 11 | (((h) >> 11) & 31) << 6 | (((h) >> 3) & 31) << 1 | 1))
extern u16 pal[R_N];                    // the theme, by role: code names a role, never a colour
#define PAPER   pal[R_PAPER]
#define BAR     pal[R_BAR]
#define BAR2    pal[R_BAR2]
#define INK     pal[R_INK]
#define DIM     pal[R_DIM]
#define DESK    pal[R_DESK]
#define DESK2   pal[R_DESK2]
#define SIDE    pal[R_SIDE]
#define HI      pal[R_HI]
#define HIINK   pal[R_HIINK]
#define GOLD    pal[R_GOLD]
#define CORAL   pal[R_CORAL]
#define MINT    pal[R_MINT]
#define SILVER  pal[R_SILVER]
#define SILVER2 pal[R_SILVER2]
#define DECK    pal[R_DECK]
#define SHADOW  pal[R_SHADOW]
int fonts_are_ours(void);               // built with the Ostie Works fonts?
u16 ongold(void);                       // letters on gold and coral, dark in every theme

enum { TH_CLASSIC, TH_OSTIE, TH_NIGHT, TH_MONO, TH_N };
extern const char *const theme_names[TH_N];
void theme_apply(int t);
u16  theme_peek(int t, int role);       // another theme's colour, for its little picture in Settings

// Where drawing goes. Everything is measured from the origin and stays inside the clip.
void cv_begin(u16 *px, int stride, int w, int h);
void cv_origin(int x, int y);           // moves the origin there, from where it is now
Area cv_clip(int x, int y, int w, int h);   // makes the clip smaller; gives back the old one
void cv_unclip(Area old);

void dot(int x, int y, u16 c);
void rect(int x, int y, int w, int h, u16 c);
void frame(int x, int y, int w, int h, u16 c);
void stripes(int x, int y, int w, int h, u16 a, u16 b);
void shade(int x, int y, int w, int h, u16 c);      // every second dot
void circle(int cx, int cy, int r, u16 fill, u16 line);

// A box with the house corners. SQUARE, BY_SIZE or WINDOW_CORNER.
enum { SQUARE, BY_SIZE, WINDOW_CORNER };
void rbox(int x, int y, int w, int h, u16 fill, u16 line, int corner);
void round_off(int x, int y, int w, int h, u16 line, u16 right);    // cuts a window's bottom corners after its inside was drawn.
                                                                    // right: what shows through there, the shadow or NONE

void icon(int id, int x, int y);
void icon_big(int id, int x, int y, int k);

// Letters. y is the top of the capitals, which are 7 dots tall.
enum { T_BOLD = 1, T_MID = 2, T_RIGHT = 4, T_BIG = 8 };
int  text(int x, int y, const char *s, u16 c, int how);             // gives back where it ends
int  text_in(int x, int y, const char *s, u16 c, int how, int w);   // cut off with .. if it is wider than w
int  text_w(const char *s, int how);
int  char_w(const char **s, int how);                               // one letter and the gap after it; moves s on
int  title(int mid, int y, const char *s, u16 c);                   // a window's title; gives back its width
int  title_w(const char *s);
int  para(int x, int y, const char *s, int w, u16 c, int how, int line);    // wrapped; gives back the next y
