# Design

Version 4, 2027-01-01, after TEST 1 ran on the real XL and with HOME as the goal. Where a line says **Decided**, Mason said it (see [CHAT.md](CHAT.md)).
The rest is a proposal, filled in so that building can start, and any of it can change.

## What it is

**Decided**

- A proper OS of our own for a modded, original 3DS XL, "like it's a mini PC almost".
- The next generation after DSi Desktop, the way one Windows follows another. A whole redesign, not a stretched copy.
- The menu bar stays on top, like a Mac. Take 2's top screen is liked: "nice and clean".
- Several windows at once. Background work only where it makes sense.
- A Theater app beside Arcade, for a few videos shrunk for the 3DS. No Jellyfin.
- Our own toolkits, such as zipping, with a converter on the PC where needed. Converting lives in Studio X.
- Web with more features and a curated list. The modern web isn't the goal.
- **Spaces** keeps its name. It sorts by use, can pin, and may grow.
- PopPol gets smarter about the system, holds a conversation, tells better stories and may search the web. He never calls a home server.
- PopPol adventure: a game mode where he is the dungeon master, with Voxel X as the inspiration.
- It should feel a little connected to DSi Desktop.
- **After TEST 1:** the Circle Pad moves the pointer. The touch pad stays as an option, at speed 2. 3D depth 1 with the slider all the way up is the normal, and Settings offers the others.
- Theater holds a season of a show, heavily shrunk, and a film or two, in 3D where there is one, with room left for games. The card is 32 or 64 GB.
- Arcade plays older consoles too. NES and Game Boy are built in. No SNES.
- The HOME button should open our desktop too, so taking the HOME Menu's place is the goal. Until then it starts at power-on.
- The file manager is called Drives.
- The Ostie Works look: its corners and its OW Pixel UI 8 font.
- Less interested in: streaming from Navidrome, 3D photos.

**Carried over from DSi Desktop** (Mason's words there, 2026-12-10 and 2026-12-30)

- The arrows belong above the keyboard, not in a corner pad.
- Unsaved work always asks, every time.
- After switching off, the desktop starts fresh. Icons, shortcuts and settings are kept; open windows aren't. After a film or a built-in console game they come back.

The first version of this file listed "open windows not restored" as a weak spot to fix. That went
against the last line, so it is out.

## The two screens

The top screen shows, the bottom screen does. Nothing you need to tap is ever on the top screen alone.

| | Top, 400 x 240 | Bottom, 320 x 240 |
|---|---|---|
| Always there | Menu bar, 18 dots | Four tabs, 24 dots: **Keys, App, Spaces, PopPol** |
| The rest | Desktop and windows | Whatever the chosen tab holds |
| Questions | Stays as it was | The question covers the tab, with big buttons |

One deck, always the same four tabs:

- **App:** up to five buttons of the front app, then a closer look at the thing you chose (a picture, its size, what opens it), and your first six Spaces as a dock. On the DSi this tab is the touch pad. Now that the Circle Pad does the pointing, that space can tell you something. With the touch pad switched on in Settings, it is a pad again.
- **Keys:** a row that belongs to the front app, then the keyboard. Notebook gets Undo, Copy, Paste, Find and the arrows. Code gets Esc, Tab, Ctrl, the arrows and Run.
- **Spaces:** twelve tiles to a page, pinned first, then most used. Apps, games, files and folders. Hold a tile to pin it.
- **PopPol:** his face, his question with Yes and No, ideas to tap, and a line to type on.

An app may take the whole bottom screen when that is clearly better, like Paint while drawing. A film, a built-in console and the adventure
take both screens: they are programs of their own (next section), so the tabs, Spaces and PopPol aren't there until you leave.

## One desktop, and a few big programs

The HOME Menu's place has less memory than a game gets, so the desktop itself stays **under 20 MB**, from the first build on. What needs more is a program of its own that comes in the same download:

| In the desktop, always there | A program of its own, one at a time |
|---|---|
| Windows, Drives, Notebook, Arcade's and Theater's shelves, PopPol and his hand-written stories, Code, Web, Settings and the small apps | The film player, the NES, the Game Boy, the PopPol adventure with its story model |

What you see:

- **Opening one** looks like opening anything else: press Play, the screen shows its name for a moment, and it runs.
- **Leaving one** brings you back to the shelf you came from, on the same episode or game, with your other windows where you left them, unsaved text included. Until the move the desktop puts them back itself; after it they simply stay open.
- **The 3DS runs one big thing at a time.** Once HOME is ours, a paused 3DS game counts too. So opening a film with a game paused asks first: go back and save, close it, or cancel. It never closes a game by itself.
- **Before the desktop hands over the screen,** it saves the backups. A copy or a zip that is still busy finishes first, or you stop it.
- HOME works in them as in a game, so a film can wait while you write something down.

## Buttons

Kept from DSi Desktop wherever the button exists there.

| Input | What it does |
|---|---|
| Circle Pad | Moves the pointer, slowly near the middle and fast at the edge. Four speeds |
| Touch | Taps buttons, tiles and keys. As a touch pad for the pointer only if you switch that on, at speed 2 |
| D-pad | Jumps to the next icon, row or button. Moves the text cursor while typing |
| A or L | Click. Twice to open, hold to drag |
| B | Back: closes a menu, a box, then nothing. It never closes a window with work in it |
| X | Next window, the last one you used first. Hold for all open windows |
| Y | Options for what the pointer is on (a right click) |
| R + Circle Pad | Scrolls |
| SELECT | Tap: Keys or App. Hold: PopPol |
| START | Restart, shut down, or leave for the old Homebrew Menu (asks first) |
| L + R | Screenshot of both screens to Pictures |
| HOME | In a game or a film: our desktop, with the game paused. On the desktop: back to that game. Until the move in [HOME-MENU.md](HOME-MENU.md), it opens Nintendo's HOME Menu, as today |

DSi Desktop scrolls with Y and B. Here they mean options and back, because the Circle Pad scrolls better.
That is the one habit that changes.

## The look

Classic Mac, one generation on: thin dark outlines, hard shadows, pinstripes, flat colour. No blur, no
gradients, no see-through. See [the mockups](../mockups/).

- **Whole dots only.** Text and icons sit on whole dots and are never scaled by halves. The old mockups were drawn at twice the size, and their 16-dot text would have been 8 blurry dots on the real screen.
- **Text:** our own font, 7 dots tall, with capitals and small letters, plain and bold, and doubled for headings. It is about 45% taller than DSi Desktop's. **Downloads we build** use Ostie Works' OW Pixel UI 8 in its place, and OW Sys 16 for window titles (the titles are a proposal). Those fonts are all rights reserved, so they never go in this MIT repo. The build picks them up from a folder beside it, and without them it uses our own font, so anyone can still build it. Our font and theirs are both 7 dots tall, so nothing moves. The kit has no bold here and a faked one is not allowed, so nothing may lean on bold alone.
- **Corners** follow the Ostie Works house style, cut in whole dots by how tall a thing is: 1 up to 15 dots, 2-1 up to 31, 3-1-1 above that, and 5-3-2-1-1 for windows. A shadow has the same corner, and what is behind shows through the cut.
- **Room to press:** gaps are 2, 4 or 8 dots, and nothing you tap is under 20 dots tall, or 17 for a row in a list.
- **Chosen is never only a colour.** It also gets a filled shape, a frame or a mark.
- **Icons:** 24 x 24 on the desktop, Spaces and dock; 11 x 11 in lists.
- **Colours by role** (paper, ink, highlight, gold, coral, mint and so on), so a theme is one short list. Classic is the default, then Ostie Works, Night and Mono.
- **Gold is the one thing to press.** Coral is for delete and stop. Blue marks what is chosen.
- **Sounds and pointers:** the Ostie Works tunes and the three pointers that DSi Desktop 1.2 already ships under MIT.
- **3D** is a light touch: the front window and the pointer lift off the desktop while the slider is up. Depth 1, one dot for each eye, is the normal. Settings has Off and 1 to 6. With the slider down nothing is drawn twice.

## Windows

- Red closes, yellow sends to the back, green fills the screen and goes back. The same order as the DSi.
- Drag the bottom right corner to resize. Drag a window to the left or right edge to fill that half.
- Up to eight open, inside the 20 MB. Every app says its smallest size, and remembers its last size and place.
- Opening a ninth asks which one to close. DSi Desktop closes the one at the back by itself.
- The menu bar belongs to the front window. Its first word, in bold, is the app's name.

## Apps

Version 1 is the first six, as proposed in the chat. The file manager is **Drives**, as on the DSi (Mason, 2027-01-01). Other names follow DSi Desktop unless a mockup Mason liked says otherwise.

| App | Version 1 does | Later |
|---|---|---|
| **Drives** | Folders with a sidebar, grid and list, copy, move, rename, undo, Trash with Put back, search by name, Get info, Open with, zip and unzip | Search inside notes |
| **Notebook** | Text up to 1 MB, several notes open at once, find, undo, word count, backup against crashes | Simple headings and bold |
| **Arcade** | 3DS titles, DS and DSi games through TWiLight Menu++, GBA through the same, NES and Game Boy with our own players, others through emulators you install, homebrew. Shelves, favourites, per-game options | Play time, more consoles |
| **Theater** | Shows with seasons, films, 3D films, carry on where you stopped, the next episode by itself, captions, 10 seconds back and forward, screens that dim | Listening with the lid shut |
| **PopPol** | Everything under PopPol below, up to web answers, and hand-written stories | The adventure, with the story model |
| **Code** | A Lua editor that runs what you write, with an output window and errors that name the line. A program that runs away is stopped, so it can't freeze the desktop | Small windows and drawing from Lua |
| **Settings, Trash, Spaces** | Part of the system, needed from the first build | |
| Web | The curated list, pages with pictures shrunk as they come in, bookmarks, search. A page too big for the memory shows its start and says so | Downloads into Drives |
| Listen | WAV, MP3 and OGG from the card, goes on with the lid shut. It stops when a game or a film starts | |
| Paint, Time, Calculator, Voice Memos, Camera | As on the DSi | Layers in Paint |
| Link | Files to and from DSi Desktop | Files to and from a PC |

**The small system things**, so nobody has to guess:

- **Clipboard:** one thing at a time, text or a list of files. It lasts until you copy something else or switch off.
- **Low battery:** at 10% the menu bar says so and the backups are written. At 5% it asks you to charge, and saves again.
- **The card pulled out:** everything stops, one screen asks for it back, and nothing is written until it is.
- **Alarms** from Time ring while the 3DS is awake and the desktop is on the screen. With the lid shut they can't, and Time says so.
- **Updating:** copy the new files over the old ones. Settings, About, shows the version. Later a button looks for a new one, only when you press it.
- **About** also has a page with what is running and how much memory is left, as on the DSi.
- **Nintendo's System Settings** have a tile in ours, for what only they can do, like lining up the touch screen or 3D.

Mason dropped MP3 and secure websites from DSi Desktop. They are proposed again here only because the 3DS does both
with ready-made parts, and both come after version 1.

**Zip** keeps standard `.zip` underneath, so the files open anywhere. Films, music and pictures go in unsqueezed: they don't get smaller, and squeezing runs at only 0.3 MB a second. **Open with** is a list in Settings
that says which app opens which kind of file.

## Nothing gets lost

These rules come from DSi Desktop 1.2 and hold for every app.

1. A file is written beside the old one first, as `name.3dd-part`. Only when it is whole it becomes `name.3dd-new`, the old one is removed, and it gets the real name. The XL refuses to rename over a file that exists, so there is a moment with only `name.3dd-new` on the card. Opening a folder looks for that and puts it right. A half-written file never replaces a whole one.
   Every file gets its whole room on the card before the first byte. That is 13 times as fast and more on the XL (TEST 2), and a full card is known at the start and not halfway. Saving still happens beside everything else, with "Saving" in the title bar.
2. Anything unsaved asks before it goes, on the bottom screen.
3. Notebook and Code keep a backup a few seconds after you stop typing. It is offered back only after a crash or a power cut.
4. Deleting means the Trash. Emptying it asks.
5. A file that is open, playing or being copied can't be moved or trashed.
6. When something fails, the message says why: the card is full, locked, missing or broken.

7. Two bad starts in a row, and the third opens one plain page instead: try again, start without your settings, or go back to the normal HOME Menu.

One more danger on the 3DS: as long as HOME is still Nintendo's, starting another game from there closes the desktop without asking.
So the backup in rule 3 is also written the moment HOME is pressed, the lid is shut, or a game or big program starts.

## Living on the 3DS

**How it takes the place of the normal start**

| | How it starts | Good | Not so good |
|---|---|---|---|
| **1. At power-on** (for now) | The desktop is `sd:/boot.3dsx`, and Luma3DS starts it when the console comes on | It is simply there, like a PC. HOME still opens the HOME Menu. Homebrew and 3DS-made emulators come back to the desktop when they end | HOME opens Nintendo's menu, not our desktop |
| **2. From the Homebrew app** | The same file, opened by pressing Homebrew on the HOME Menu | Nothing to change. The best way to try it first | One more press |
| **3. An icon of its own** | Installed as an app (`.cia`) | Its own icon and banner on the HOME Menu | Each update must be installed again, it needs an extra tool to build, and ending a game doesn't bring it back |

**The goal is a fourth way: HOME itself opens our desktop**, because it has taken the HOME Menu's place. It can be done with the normal Luma3DS and only files on the card. How, what it costs and
in which order is in [HOME-MENU.md](HOME-MENU.md). Nothing on the console changes before Mason says so.

Until then: start with 2, move to 1 when you like it. Both are the same file. The exact steps and the way back are in [HARDWARE.md](HARDWARE.md). 3 is only worth it if HOME turns out too hard.

- **After a game:** our own programs and homebrew come back to the desktop by themselves (read in Luma's code, and build 3 proves it). A 3DS game ends on Nintendo's menu until the move, and in our desktop after it. DS and GBA games run outside the 3DS system, so leaving one restarts the console, as today, and that brings the desktop back with way 1 or after the move.
- **The lid:** shut means sleep. Music, a copy and a download keep going, then it sleeps.
- **Wi-Fi:** the 3DS's own settings join networks, for every app. So the desktop needs no Wi-Fi page, only a sign that shows if it is on.
- **Nothing phones home:** no account, no tracking, no server of ours. The network is used only for what you ask for.
- **Files it makes:** `Documents`, `Pictures`, `Music`, `Videos`, `_trash`, and its own things in `3ds/3ds-desktop/`. The same folder names as the DSi, so a card can move between them.

## Theater

**It fits, on either card.** Sizes are measured from files our converter made, at 6 MB a minute, or 3.5 for small:

| | Normal | Small |
|---|---|---|
| One 22-minute episode | 131 MB | 77 MB |
| A season of 24 | 3.2 GB | 1.9 GB |
| A 2-hour film | 0.7 GB | 0.4 GB |
| A 2-hour film in 3D | 1.0 GB | 0.6 GB |

**Mason's card** is 64 GB with 16.3 GB free, next to 36 installed games and apps (TEST 2). The first row below fits today, with about 10 GB left over, and taking games off makes more room if it's ever needed. For an empty card:

| The card | 32 GB (about 31 to use) | 64 GB (about 62 to use) |
|---|---|---|
| A season, two films, one 3D film | 5.6 GB | 5.6 GB |
| DS games and older consoles | 4 GB | 4 GB |
| The desktop, notes, music, pictures | 3 GB | 3 GB |
| **Left for 3DS games** | **about 18 GB** | **about 49 GB** |

A 3DS game takes from under 1 to about 4 GB.

**The format** is now MPEG-4 in an `.avi`, with MP3 sound, unpacked by FFmpeg's own decoder. On the XL it unpacks 64 pictures a second,
more than twice TEST 1's player (see HARDWARE.md). Black bars are never stored: a 16:9 film is 400 x 224, an old 4:3 show is 320 x 240.

**The shelf is in the desktop, the player is a program of its own.** It notes where you are when you pause or stop, and once a minute, so a dead battery costs a minute at most.

**Sound has a thread of its own** on the second processor, and the picture follows the sound's clock. If the XL
falls behind, a picture is left out and the sound never breaks. That was TEST 1's mistake: both took turns in one loop.

**3D films** hold both eyes, one above the other, the left eye on top. Each eye gets the whole picture, at full width. The XL
then unpacks more dots, and still manages 50 a second where 24 are needed (TEST 2). With the slider down you see the left eye only.

**Making the files:** [tools/for-theater.py](../tools/for-theater.py) does one file, or a whole season at once, and sorts out the shape by itself.
A small OWL Converter for the PC comes with Theater (build 4), and can move into Studio X later.

```
python3 for-theater.py "Season 1"/*.mkv
python3 for-theater.py --3d side film.mkv
```

A folder in `Videos` is a show. A number in a file's name is its episode. Captions are a `.srt` with the same name, and `3D` in the name means 3D.

**Where 3D films come from**

- **Free and made to be shared:** [Big Buck Bunny in 3D](http://bbb3d.renderfarming.net/download.html), Creative Commons, with each eye in full. Use `--3d stack-full`. The Blender films have [Elephants Dream in 3D](https://orange.blender.org/blog/elephants-dream-in-stereoscopic-3d) too.
- **Your own:** the XL's Camera app records 3D video with its two outer cameras.
- **Discs you own:** 3D Blu-rays are still sold, new and used. Know that copying a locked disc, even your own, isn't allowed everywhere, the United States included. The same goes for a show on DVD. The converter only takes files that are already open.
- Films bought online almost never come in 3D, and they are locked to their own apps.

## Arcade and the older consoles

The rule: **build it in** when it runs with room to spare and its licence fits beside MIT code. **Start a good emulator that exists** when it
doesn't. Either way the game sits on a shelf and one press plays it.

| Console | How | Why |
|---|---|---|
| **NES** | Built in, as a player of ours around QuickNES | 6 times the speed it needs in the emulator. LGPL, so it stays a separate part, and our code stays MIT |
| **Game Boy, Game Boy Color** | Built in, as a player of ours around Walnut-CGB | MIT. In the emulator close to twice the speed it needs, but tight on the XL by the sums, so it is tried there first |
| **Mega Drive, Master System, Game Gear** | Start PicoDrive, from [emus3ds](https://github.com/bubble2k16/emus3ds) | Tuned for the old 3DS. CD games are slower |
| **PC Engine** | Start TemperPCE, from the same | About full speed |
| **Game Boy Advance** | Through TWiLight Menu++, as planned | The DS side of the console does this better than any emulator on the 3DS side |
| **DS, DSi** | TWiLight Menu++ | The real thing |
| SNES | Left out | Mason's choice. Its good emulator can't go inside an MIT program |
| PlayStation, N64 | Left out | Too slow on an old XL |

- **Built in** means it comes in our download and is one press away. Each player is a program of its own, for the memory and so that a crash in a game can't take the desktop with it.
- They save by themselves, keep up to six moments with a picture, and go straight back to Arcade.
- Games are your own files, in `roms/nes`, `roms/gb` and so on. Arcade ships with none, and links to none.
- The screen is real size by default. Stretched is a choice.

## Ideas from others

Looked at on 2027-01-01. Ideas only: no code and no art was taken. "Blueprint" is the plan from another AI chat that Mason sent; HOME-MENU.md checks its claims.

| Idea | Seen in | Here |
|---|---|---|
| The next window is the last one you used, and small ones are in the list too | FRANK OS, and every PC | X button |
| Come back after a crash with a note of what happened, not a frozen screen | FRANK OS, and our own DSi Desktop 1.2 | Build 1 |
| The desktop is there again after a program | SylphideOS | You land on the shelf you came from, with your windows back after our own programs. After a restart it is fresh, both as you chose |
| Folders on the game shelf, and sorting by last played | uLaunch for the Switch | Build 3 |
| A theme may bring its own sounds | uLaunch | One short list a theme, with sounds optional |
| Add-ons as small scripts | Sunshell for the 3DS | Lua files in `apps/` show up in Spaces, build 6 |
| HOME opens our desktop and the game waits | Blueprint, Pomelo, tervetuloa | The goal, in steps |
| A sign for the paused game, one press from anywhere | Blueprint | Gold, in the menu bar and on the App tab |
| One file for all game icons, read in one go | Blueprint | Arcade opens at once. It is redone only when games come or go |
| Everything small in one picture in the graphics memory | Blueprint | Icons, letters and pointers: fewer steps for each frame |
| Nearly no work while nothing moves | Blueprint | Draw only what changed. It saves the battery |
| What is running, and the memory left | Blueprint | A page in About, as on the DSi |
| Nintendo's System Settings within reach | Blueprint | A tile in Settings |
| A plain page after two bad starts | Mivuu | Rule 7 under "Nothing gets lost" |

**Left out, and why:**

- **Windows that come back after a restart** (blueprint): you want a fresh desktop.
- **Moving a window to the bottom screen** (blueprint): the top shows and the bottom does. Mixing them would hide the buttons.
- **Workspaces on L and R** (blueprint): L clicks and R scrolls here, and eight windows with X to switch is enough for a screen this size. Worth another look after 1.0.
- **A command box** (blueprint): that is PopPol.
- **Trimming the 3DS's own modules, bigger memory modes, our own Luma, a helper that runs during games** (blueprint): risk or upkeep, and nothing of ours needs them.
- **A store and moving backgrounds** (others): work and battery for little.

## PopPol

Same robot, in three layers. Each works without the next one.

1. **He knows the system.** Every app tells him what it can do (see Actions in PLAN.md). He finds the action, fills in what it needs, asks Yes or No, and does it. He remembers what "them", "it" and "the last one" point to, and asks back when two things fit. This is rules, word lists and the DSi's small neural net, and it works offline.
2. **He looks things up** when you ask him to, and only then. First Wikipedia, which needs no account. Then, if you have put a key on the card, a search service that sends back a short answer with its pages. He always shows which page it came from. What you typed leaves the 3DS at that moment, and the screen says so.
3. **He tells stories.** Hand-written branching stories, in plain text files that anyone can add to. They are in the desktop. A tiny story model comes last, and lives in the adventure's program, since the desktop has no room for it.

What he remembers sits in plain text files you can open in Notebook, in the same format as on the DSi, so his facts and what he knows about you can be copied over.

He won't talk freely like a big model. He should feel smart by understanding you and getting things done.

**Which search service:** [Tavily](https://docs.tavily.com/documentation/api-credits.md) gives 1,000 searches a month free with no card, and can send a short written answer with its sources, which suits a small screen. The key belongs to whoever owns the 3DS. It lives in a file on their card and never in this repo.

### PopPol adventure

A program of its own, opened from PopPol or Arcade. It uses both screens and the same PopPol, and it saves after every turn.

- The **game** keeps the facts: map, day, health, what you carry, dice, quests, who is alive, the final boss. PopPol only tells it, so he can't forget your sword.
- A world grows from a number (a seed). Lands, creatures and things come from Voxel X: the Ashlands, Ghosts, Revenant Raiders and the rest. Three chapters lead to the final boss, and after that the world goes on.
- Each turn offers two or three choices on the bottom screen, or you type your own. What you type is matched to an action the game knows; if nothing fits, he says so and keeps the choices up.
- Pictures are made on the PC from Voxel X's art and packed small: about 40 lands, 30 creatures and 60 things come to a few MB.
- Text is built from hand-written pieces first. The story model, if it works, only changes the wording.

## Connected to DSi Desktop

- The same tunes, pointers, PopPol, tabs, Trash and folder names.
- **Link:** DSi Desktop's File Transfer is a small web server. Link talks to it as it is, so the DSi needs no change: it can list a folder, get a file, send a file and make a folder. It can't delete or rename there, which is a good limit. You start File Transfer on the DSi and type its number once; Link remembers it.
- **Bring things over:** copies notes, pinned Spaces and PopPol's files across. Nothing on the DSi changes.
- **Voxel X:** its DSi build should run through TWiLight Menu++. Two-player co-op is planned for Voxel X 5.0 and isn't built yet, so nothing here counts on it.

## Still Mason's to choose

| Question | Pick |
|---|---|
| Window titles in OW Sys 16, or in the same small font as the rest | OW Sys 16, if it looks good on the XL (TEST 2, press Y in the looks) |
| A search key for PopPol, from Tavily | Decide at build 5. Without one he still has Wikipedia |

## Licence

**Decided:** MIT, like DSi Desktop (Mason, 2027-01-01). Parts we mean to use and their terms:

| Part | Licence | Effect |
|---|---|---|
| libctru, citro2d, citro3d, zlib | zlib | Keep the notice |
| Lua, stb, Walnut-CGB (Game Boy) | MIT or public domain | Keep the notice |
| curl | curl (MIT-like) | Keep the notice |
| mbedTLS | Apache 2.0 | Keep the notice |
| Certificates list | MPL 2.0 | Stays a separate file |
| FFmpeg, only its MPEG-4 and MP3 parts | LGPL 2.1 or later | Not in the repo. A script fetches and builds it at a fixed version. Say so, and let people swap it: our source is open, so they can |
| QuickNES | LGPL 2.1 or later | The same. Fixed at the last version where that is clear for every file, before newer parts without a notice came in |
| The existing 3DS video player | GPLv3 | **Not used** |
| libmad (MP3) | GPL | **Not used**; the film player has FFmpeg's, and Listen gets a small one in the public domain |
| Ostie Works fonts | All rights reserved | Only in downloads we build, never in this repo. About says: "The Ostie Works fonts in this program aren't under MIT." |
