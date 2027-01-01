# Build plan

Version 6, 2027-01-01, with build 1 done and measured on the XL. Goes with [DESIGN.md](DESIGN.md), [HARDWARE.md](HARDWARE.md) and [HOME-MENU.md](HOME-MENU.md).

**The story in five lines:** a desktop under 20 MB, as an ordinary program (build 1). A bare test of the HOME Menu's place, on Mason's word (1H). Drives, Notebook, Arcade, Theater and the consoles (2 to 4b). The move to HOME's place if the test passed (4c). PopPol and Code, then 1.0.

## Rules for every build

1. Each build ends in something Mason can copy to the card in one go and try, with three or four things to check. Until build 3 that is one file, after it one folder.
2. It runs on the PC test first, then in the Azahar emulator, then on the XL. Only the XL counts for speed and feel.
3. Work goes on a branch with one pull request. Merging to main waits for Mason.
4. No app is named in the system's code. If the system needs to know something about an app, it goes in that app's `App`.
5. No number about speed or memory goes in the docs unless it was measured, with where. Guesses say so.
6. The desktop stays under 20 MB and can be paused at any moment. The PC test checks both, every time.

## Code layout

C, like DSi Desktop and Voxel X, split the way Voxel X is: a core that knows no console, and a thin layer for each place it runs.

| Path | Holds | May use |
|---|---|---|
| `core/` | Drawing calls, windows, menus, the deck, questions, files, settings, messages, jobs | Standard C, and zlib for pictures and zip |
| `apps/` | One file for each app, ending in its `App` | `core/` |
| `poppol/` | Words, actions, memory, lookups, stories, adventure | `core/` |
| `plat/3ds/` | Screens (citro2d), input, sound, network, starting games. One file each for running as a program (`program.c`) and, later, as the HOME Menu | libctru |
| `plat/pc/` | The same calls for the PC test, drawing into a picture | Standard C |
| `big/` | The programs that run on their own: `player`, `nes`, `gb`, `adventure`. Each ends up as its own `.3dsx` | `core/` drawing and files, `plat/3ds/`, `parts/` |
| `parts/` | FFmpeg, QuickNES and Walnut-CGB, fetched at fixed versions by a script. Ignored by git. Only `big/` may use them | |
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
    const Button *buttons;              // up to five on the App tab
    void (*about)(void *me, About *out);    // what the App tab says of the thing you chose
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

**Big programs aren't an `App`.** The shelf that opens them is. Everything that leaves the desktop goes through one call:

```c
typedef enum { RUN_OURS, RUN_HOMEBREW, RUN_TITLE, RUN_DS } RunKind;

typedef struct {
    RunKind kind;
    const char *what;                   // "player", a .3dsx, a title number, or a .nds
    const char *file;                   // what it should open, if it takes one
    const char *name;                   // for the screen: "Night Owls, episode 8"
} Run;

int run(const Run *r);                  // the only way out of the desktop
```

`run` does the same five things each time, so no app can forget one: wait for or stop busy jobs, ask if a paused game would close, write
the backups, let go of screen and sound, start it.

**Coming back:** a program of ours writes `3ds/3ds-desktop/back.txt` with three lines: who it was, what it had open, and where it stopped. The desktop reads it once at
its start, opens that shelf on that item, and removes it. When it is missing, the desktop starts fresh. Someone else's homebrew writes none, so it lands on a fresh desktop.

**The other windows come back too** (Mason's choice), until the move makes this unneeded. Just before `run` starts a program of ours, the desktop writes `3ds/3ds-desktop/windows.txt`: one line for each window, back to front,
with its app, its file, its place and size, and how far it was scrolled. Unsaved text comes from the backups `run` has just written, and still counts as unsaved. At its start the desktop uses the list only if `back.txt` is there too, and removes both before it opens anything.
So switching off in the middle of a film still gives a fresh desktop, and a window that crashes can't come back forever. A file that is gone is skipped.

**Where it runs** is hidden behind six calls in `plat.h`, which the place we run in makes to the desktop: `desk_begin`, `desk_pause`, `desk_resume`, `desk_sleep`, `desk_low_battery`, `desk_end`. There is one file for each place: the program, the PC test, and later the HOME Menu's.

## How it runs

- **Six windows at 60.** A frame has 16.7 ms. TEST 2 drew six full windows fresh, letter by letter, for each eye: 5.8 ms to plan and 14.9 to draw, one after the other, 20.7 in all. So 46 a second. The way under it, in this order:
  1. **Draw a window once, into a picture of its own,** and again only when something in it changed. Both eyes use the same picture, moved a little sideways. Typing in one window redraws one, and the other five cost nothing.
  2. **A frame only puts pictures together:** the wallpaper, a shadow and a picture for each window, the menu bar, the pointer. A few dozen boxes instead of almost six thousand. Measured on the XL: 7 to 9 ms of the GPU's time for six windows in 3D.
  3. **At most two windows are redrawn in one frame,** the front one first. A new theme changes all eight, and then they follow within four frames, which nobody sees.
  4. **What is covered isn't drawn,** neither into its picture nor onto the screen.
  5. **Apps do their thinking while the GPU draws,** not before it. In build 1 that includes drawing the windows: the processor does it, in ordinary memory, while the GPU is still busy with the frame before. On the XL that is 0.8 ms on average while one window moves, and 7.7 at the very most, with all six changing.
  6. Nothing moving means nothing drawn, which saves the battery.

  **It works:** 59.8 a second on the XL, all the screen can show, and not one late frame ([HARDWARE.md](HARDWARE.md), "Build 1's speed"). If a later build slips, the 3D depth of windows goes off while one is being dragged. The Speed app stays in, so a slow build is seen at once.
- **Picture memory:** the GPU can only draw into its own 6 MB, and in the HOME Menu's place a paused game may own most of that. So only the three screens live there, 0.5 MB. The core draws a window on a board in ordinary memory, and the GPU's copier turns that into a picture, in ordinary memory too, which the GPU reads just as well. There are four boards of 256 KB: two for this frame, and two that may still be being copied. Eight windows are 2 MB at most, inside "Screens and drawing" below. The same in both places, so nothing changes at the move.
  The plan was to let the GPU draw the windows. The processor turned out simpler: no second way of drawing, nothing of ours in the GPU's memory but the screens, and the PC test draws exactly the same dots.
- **Writing to the card: one door.** All writing goes through a single call in `plat.h`, and nothing else may open a file to write. TEST 2: a growing file gets 0.02 to 0.34 MB a second, one with its room set aside 4.56. Build 1 wrote 20 MB at 5.8.

```c
typedef struct Out Out;
Out *out_open(const char *name, u32 size);      // sets the whole room aside before the first byte
int  out_write(Out *o, const void *data, u32 n);    // collects small bits, writes up to 512 KB at a time
int  out_done(Out *o);                          // cuts off what wasn't used, closes, and only then swaps it in
void out_drop(Out *o);                          // stopped or failed: nothing is left behind
```

  - When the size isn't known (a zip, a recording, a page from the Web), it takes 4 MB at a time and cuts the rest off at the end.
  - **Too full is known at the start,** not halfway: no room, no first byte.
  - While it is being written the file is called `name.3dd-part`. With its room set aside an unfinished file has the full size already, so size can't tell a whole one from a broken one. The name does.
  - Logs and `back.txt` are written in one go as well. Nothing is ever added to the end of a file on the card.
- **Turns, and few threads:** copying, zipping and emptying the Trash do a small step each frame. Real threads are for these only:

| Thread | In | Processor | Why |
|---|---|---|---|
| The screen and the apps | Both | 1 | |
| Saving and the network | The desktop | 1, last in line | Even a small save takes about 0.1 seconds (TEST 2), and may not freeze the pointer |
| Sound | Both | 2, up to 80% | It must never wait for a picture, a save or a window |
| Unpacking video | The player | 1, whenever the screen has nothing to do | It works a few pictures ahead |

In the HOME Menu's place the processors are shared out differently. 1H measures how, before anything leans on it.
- **Lua on a leash:** a program in Code gets 2 MB and is stopped after half a second without drawing or asking for input. It can't freeze the desktop.

- **Safe saving:** write `name.3dd-part`, close it, call it `name.3dd-new`, remove the old one, give it its name. Leftovers, when a folder opens: a `.3dd-new` is always whole, so it gets its name back; a `.3dd-part` never is, so it goes. The endings are our own, so a file of yours that happens to end in `.part` is never touched. The PC test stops it at every step and checks that one whole copy is always there. It also refuses to let a file grow, so a slow write shows up on the PC.
- **Memory.** The desktop is meant to take the HOME Menu's place later, where there is less of it ([HOME-MENU.md](HOME-MENU.md)). So it is planned in two halves:

| The core, always there | At most |
|---|---|
| Program, icons, letters | 5 MB |
| Screens and drawing | 6 MB |
| Windows, open files, a web page, a Lua program, the shelves, PopPol's own rules and facts | 7 MB |
| Kept free | 2 MB |
| **Together** | **20 MB** |

| The big programs, one at a time | At most |
|---|---|
| Film player, NES, Game Boy, PopPol adventure with the story model | 60 MB, in two halves of about 30: ordinary, and screen and sound (measured, TEST 1) |

Build 1 asks the system for 14.2 MB and can't get more: 0.6 for the program, 6.5 for screens, pictures and sounds, 7 for everything else, and a little for threads. With one window open it used 3.4 of the 13.5 (XL). On the PC, random presses with up to eight windows never needed more than 2.6 MB beside the screens. So there are almost 6 MB for the apps to come. Something that would go over its limit gets a clear "no room" message.

## The builds

| Build | What you get | Done when |
|---|---|---|
| **0. Test app** | TEST 1: the new look and the numbers. **Done.** TEST 2: the new video player, a NES game, the card again. **Done** | The TEST 2 report from the XL is in HARDWARE.md: it is |
| **1. Shell** | Menu bar, windows you can move, resize and snap, the deck with Keys, App and Spaces, Circle Pad pointer, 3D depth, questions, Settings, themes, house corners, screenshots, a crash screen, the plain page after two bad starts, the one door for writing, PC test. First of all a bare frame with six windows and the speed on screen, before anything is built on it. Built to the rules in HOME-MENU.md: under 20 MB, paused at any moment | **Done.** On the XL: six open windows in 3D stay at 59.8 a second while you type in one and drag another, 20 MB is written at 5.8 MB a second (3 was the goal), HOME pauses it, and Mason says everything's good. On the PC: ten minutes of random input with random pauses finds nothing. The memory it uses is above |
| **1H. HOME test** | One bare screen in the HOME Menu's place: start a game, HOME back, go on, close, lid, power. It also measures the memory, the picture memory, the processors and the sound there. Only when Mason says so | It does all of that twenty times in a row on the XL, and the way back was tried first |
| **2. Drives and Notebook** | Drives, and Notebook grown up from build 1's small one (32 KB, no finding words yet), Trash, zip, Open with, shortcuts, safe saves and backups | A day's notes can be written, zipped, trashed and put back, and pulling the battery loses at most a few seconds |
| **3. Arcade** | `run` and the way back, shelves with one icon file, 3DS titles, DS games, homebrew and the emulators you have, the switch in Settings for starting at power-on | One of each starts, and homebrew ends back in the desktop |
| **4. Theater** | The shelf with shows, films and 3D films, the player from TEST 2 as the first big program, and the windows coming back after it. For the PC, **OWL Converter** (below). Then picture and sound are dialled in on the XL with Mason | A 22-minute episode plays to the end, then the next one starts, with no broken sound |
| **4b. Built-in consoles** | NES, then Game Boy and Color, each a program of its own, with saves and moments | An evening of one game, lid shut and opened, with the save still there |
| **4c. The move** | If 1H passed, and only on Mason's word: the desktop in the HOME Menu's place, as a second file from the same code. The paused game's sign, closing and going back | A week of normal use without a crash, and the way back tried once more |
| **5. PopPol** | Actions, follow-ups, his memory, tips, hand-written stories, Wikipedia, then search with a key. Pages show as text in his window until Web is there | "find my notes about the XL", "zip them", "put the old one in the Trash" works |
| **6. Code** | The Lua editor and output | A small game can be written and run on the XL |
| **1.0** | The six apps, polished, with an installing guide and the Ostie Works fonts in the download | Mason says ship it |
| **7. Link and Web** | DSi files, PopPol's "send it to the DSi", the curated list, pages with pictures | A note goes to the DSi and back, by hand and by asking PopPol |
| **8. The rest** | Listen, Paint, Time, Calculator, Voice Memos, Camera, looking for updates | Each does what it did on the DSi |
| **9. PopPol adventure** | A program of its own. Chapter one, then all three with the final boss | One short world can be finished |
| **10. Story model** | Inside the adventure. The XL can do about 7 pieces of a word a second at best, so it comes last | It tells a better story than the hand-written ones |

Arcade comes before Theater because it is the smaller risk and makes the desktop useful every day.

**OWL Converter,** with build 4: one small `OWL Converter.exe` for Mason's PC, so nobody has to type a command. Drop films or episodes on its window, pick **Normal** or **Small**, and for a 3D film how its two
eyes are stored. It uses exactly the settings of [tools/for-theater.py](../tools/for-theater.py), shows how far along it is, and puts each `.avi` next to its original, which it never touches. The converting is kept apart from the window, so it can move into Studio X later.
FFmpeg comes with it, in a build whose licence allows that, named in THIRD-PARTY.md.

## What could go wrong

| Risk | How we find out | What then |
|---|---|---|
| The desktop doesn't fit in 20 MB | Build 1, and every build after | Fewer windows at once first, then pictures of windows only for the ones you can see. Code or Web can still become a program of its own |
| ~~The new video player is too slow~~ | TEST 2 | It has 2.7 times what a film needs, and twice in 3D |
| ~~The card stays this slow to write~~ | TEST 2 | It was the way a file grows. With the room set aside it is 13 times as fast and more |
| ~~Six windows in 3D don't reach 60~~ | Build 1 | 59.8 on the XL, none late, with 7 ms of a frame to spare |
| Setting room aside is slow on a nearly full card. For big files it isn't: 0.04 seconds for 20 MB | When the card is nearly full | Smaller steps, a bar, and a Stop. Small saves don't notice |
| The Game Boy is too slow: about 65 by the sums, and 60 needed | A bare test before build 4b | Draw every second picture at full game speed. If that isn't enough, start a good emulator instead |
| Cutting the power between removing the old file and renaming the new one | Build 2 | The leftover `.3dd-new` is found and put back. The PC test tries exactly that |
| An emulator of someone else's changes how it is started | Build 3 | Each one is a few lines in a text file: where it is, and whether it takes a game's name |
| A part under the LGPL is used wrongly | Before 1.0 | Fixed versions, a script that fetches them, notices in THIRD-PARTY.md, no changes hidden |
| Until the move: HOME, then another game, ends us without warning | Build 2 | The backup on HOME. Tested by doing exactly that |
| Starting DS games through TWiLight changes its settings | Build 3 | Change four lines only, keep a copy, put the run-by-itself line back at the next start |
| The HOME Menu's place turns out too hard | 1H, right after build 1 | Stay at power-on with the same desktop. Nothing built is lost |
| A crash in the HOME Menu's place | 1H, 4c | Hold SELECT at power-on and turn off game patching. After two bad starts our menu offers Nintendo's by itself |
| Starting at power-on goes wrong | Build 3 | Off by default, and the way back is shown before it is switched on |
| PopPol does the wrong thing | Build 5 | He asks first, and every action he may do alone can be undone |
| Someone else's key ends up in the repo | Always | Keys are only read from the card, and the PC test fails if one is in the code |

## For whoever builds this

- Build with devkitPro's `devkitpro/devkitarm` image plus libctru 2.7.1 or newer (the image had 2.7.0 on 2027-01-01). See [hwtest/README.md](../hwtest/README.md).
- Azahar runs the result without a 3DS, and can act as an old XL. Don't trust its speed.
- The mockups are drawn by `mockups/src/`. `core/draw.c` and the rest are a translation of its `px.py` and `ui.py`, and `tools/pack.py` turns its letters and icons into C. Change an icon there and both change.
- Every change goes through [the PC test](../tools/pc-test/README.md) first. Add a visit for what you build.
