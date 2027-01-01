# Build plan

Version 2, 2027-01-01. Goes with [DESIGN.md](DESIGN.md) and [HARDWARE.md](HARDWARE.md).

## Rules for every build

1. Each build ends in one file Mason can copy to the card and try, with three or four things to check.
2. It runs on the PC test first, then in the Azahar emulator, then on the XL. Only the XL counts for speed and feel.
3. Work goes on a branch with one pull request. Merging to main waits for Mason.
4. No app is named in the system's code. If the system needs to know something about an app, it goes in that app's `App`.
5. No number about speed or memory goes in the docs unless it was measured, with where.

## Code layout

C, like DSi Desktop and Voxel X, split the way Voxel X is: a core that knows no console, and a thin layer for each place it runs.

| Path | Holds | May use |
|---|---|---|
| `core/` | Drawing calls, windows, menus, the deck, questions, files, settings, messages, jobs | Standard C only |
| `apps/` | One file for each app, ending in its `App` | `core/` |
| `poppol/` | Words, actions, memory, lookups, stories, adventure | `core/` |
| `plat/3ds/` | Screens (citro2d), input, sound, network, starting games | libctru |
| `plat/pc/` | The same calls for the PC test, drawing into a picture | Standard C |
| `assets/` | Font, icons, sounds, PopPol's texts | |
| `tools/` | Packing assets, the PC test, story checker | Python |
| `hwtest/` | The hardware test, kept as its own small app | |

About 25 calls make up `plat.h`: fill a box, draw a piece of the icon sheet, draw letters, clip, read input, open a folder,
play a sound, fetch a page, start a title and so on. Everything above it runs on a PC, which is how DSi Desktop's bugs were found.

**From DSi Desktop:** copy these in and change them here, rather than sharing one library between two repos:
PopPol's rules, facts and neural net, the calculator, the notebook's editing, the safe file code, the messages,
the tunes, and the PC test's idea of playing back button presses and comparing pictures. Its drawing, input, sound
and network code is made for the DSi and is written new.

## The app interface

DSi Desktop 1.2's `App`, plus what this design needs. Everything but the title, size and `draw` can be left out.

```c
typedef struct {                        // something PopPol, a menu or a button can do
    const char *name;                   // "zip"
    const char *ask;                    // "zip {files} | pack {files} | make a zip of {files}"
    const char *confirm;                // "Make {out} from {n} files?"  none = just does it
    int  (*can)(const Args *a);         // is it possible right now?
    void (*run)(const Args *a);
    int  undoable;
} Action;

typedef struct App {
    const char *title;                  // the window's name, and how everyone calls it
    u8  icon;                           // its place on the icon sheet
    s16 w, h, min_w, min_h;
    const char *opens;                  // "txt md log"  file kinds, for Open with
    u32 memory;                         // the most it may use; the system says no early

    const Menu   *menus;                // the menu bar while it is in front
    const Button *pad;                  // up to five on the Pad tab
    const Key    *keys;                 // up to eight above the keyboard
    const Action *actions;              // what PopPol may do with it

    void *(*open)(const char *file);    // its own data for this window, so two can be open
    void  (*close)(void *me);
    int   (*unsaved)(void *me);         // 1 = ask first
    void  (*backup)(void *me);          // called when typing stops, HOME is pressed or the lid shuts
    void  (*draw)(void *me, Area a);
    void  (*draw_bottom)(void *me);     // only if it takes the whole bottom screen
    int   (*event)(void *me, const Event *e);   // click, key, drag, drop, scroll
    int   (*tick)(void *me);            // 1 = draw again
} App;
```

What is new against the DSi: each window has its own data, sizes can change, and menus, buttons and PopPol all
use the same list of actions. Write an action once and it works in all three.

## How it runs

- **Drawing:** the GPU draws from one icon and letter sheet. The screen is only drawn again when something changed, which saves the battery. Draw twice only while the 3D slider is up.
- **Turns, not threads:** copying, zipping and emptying the Trash do a small step each frame. That was enough on the DSi and it can't tangle. Real threads are for three things only: video, sound and the network.
- **Memory, planned for 64 MB:**

| Use | At most |
|---|---|
| Program, icons, letters | 6 MB |
| Screens and drawing | 8 MB |
| Windows and open files | 12 MB |
| Front app (a video, a web page, a picture) | 16 MB |
| PopPol, with room for a 15 MB story model | 18 MB |
| Kept free | 4 MB |

The story model and a playing video never run together. An app that would go over its limit gets a clear "no room" message.

## The builds

| Build | What you get | Done when |
|---|---|---|
| **0. Test app** | The new look on the real screens, and the numbers | The report from the XL is in HARDWARE.md |
| **1. Shell** | Menu bar, windows you can move, resize and snap, the deck with Keys, Pad and Spaces, questions, Settings, themes, screenshots, PC test | Two windows side by side feel good, and ten minutes of random input on the PC finds nothing |
| **2. Files and Notebook** | Both apps, Trash, zip, Open with, shortcuts, safe saves and backups | A day's notes can be written, zipped, trashed and put back, and pulling the battery loses at most a few seconds |
| **3. Arcade** | Shelves, starting 3DS titles, homebrew and DS games | One of each starts, and the desktop comes back |
| **4. Theater** | The shelf and the player | A 20-minute video plays through without losing its sound |
| **5. PopPol** | Actions, follow-ups, his memory, tips, Wikipedia, then search with a key | "find my notes about the XL", "zip them", "send it to the DSi" works |
| **6. Code** | The Lua editor and output | A small game can be written and run on the XL |
| **1.0** | The six apps, polished, with an installing guide | Mason says ship it |
| **7. Link and Web** | DSi files, the curated list, pages with pictures | A note goes to the DSi and back |
| **8. The rest** | Listen, Paint, Time, Calculator, Voice Memos, Camera, autoboot switch, updates | |
| **9. PopPol adventure** | Chapter one, then all three with the final boss | One short world can be finished |
| **10. Story model** | Only if build 0 says it is fast enough | It tells a better story than the hand-written ones |

Arcade comes before Theater because it is the smaller risk and makes the desktop useful every day.
The Convert tab is work for the Studio X project, and can happen any time before build 4.

## What could go wrong

| Risk | How we find out | What then |
|---|---|---|
| Video is too slow with pl_mpeg | Build 0 | The four steps in HARDWARE.md, the last being FFmpeg under the LGPL |
| Small text is hard to read in 3D | Build 0 | 3D only for the pointer and wallpaper, or off |
| HOME, then another game, ends us without warning | Build 2 | The backup on HOME. Tested by doing exactly that |
| Starting DS games through TWiLight changes its settings | Build 3 | Change four lines only, keep a copy, put the run-by-itself line back at the next start |
| An autoboot gone wrong | Build 8 | Off by default, and the way back is shown before it is switched on |
| PopPol does the wrong thing | Build 5 | He asks first, and every action he may do alone can be undone |
| Someone else's key ends up in the repo | Always | Keys are only read from the card, and the PC test fails if one is in the code |

## For whoever builds this

- Build with devkitPro's `devkitpro/devkitarm` image plus libctru 2.7.1 or newer (the image had 2.7.0 on 2027-01-01). See [hwtest/README.md](../hwtest/README.md).
- Azahar runs the result without a 3DS, and can act as an old XL. Don't trust its speed.
- The mockups are drawn by `mockups/src/`. Its `px.py` and `ui.py` already hold every size and colour, so build 1 can start as a translation of them.
