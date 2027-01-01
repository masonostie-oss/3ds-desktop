# Design

Version 2, 2027-01-01. Where a line says **Decided**, Mason said it (see [CHAT.md](CHAT.md)).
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
- Less interested in: streaming from Navidrome, 3D photos.

**Carried over from DSi Desktop** (Mason's words there, 2026-12-10 and 2026-12-30)

- The arrows belong above the keyboard, not in a corner pad.
- Unsaved work always asks, every time.
- The desktop starts fresh. Icons, shortcuts and settings are kept; open windows aren't.

The first version of this file listed "open windows not restored" as a weak spot to fix. That went
against the last line, so it is out.

## The two screens

The top screen shows, the bottom screen does. Nothing you need to tap is ever on the top screen alone.

| | Top, 400 x 240 | Bottom, 320 x 240 |
|---|---|---|
| Always there | Menu bar, 18 dots | Four tabs, 24 dots: **Keys, Pad, Spaces, PopPol** |
| The rest | Desktop and windows | Whatever the chosen tab holds |
| Questions | Stays as it was | The question covers the tab, with big buttons |

The four tabs are DSi Desktop's own. The old mockups had two bottom screens that didn't match: one had
tabs and no dock, the other a dock and no tabs. Now there is one deck:

- **Pad:** the front app's own buttons (up to five), a trackpad, and your first six Spaces as a dock.
- **Keys:** a row that belongs to the front app, then the keyboard. Notebook gets Undo, Copy, Paste, Find and the arrows. Code gets Esc, Tab, Ctrl, the arrows and Run.
- **Spaces:** twelve tiles to a page, pinned first, then most used. Apps, games, files and folders. Hold a tile to pin it.
- **PopPol:** his face, his question with Yes and No, ideas to tap, and a line to type on.

An app may take the whole bottom screen when that is clearly better: Theater while playing, Paint while drawing.

## Buttons

Kept from DSi Desktop wherever the button exists there.

| Input | What it does |
|---|---|
| Circle Pad | Moves the pointer, slowly near the middle and fast at the edge |
| Trackpad | Moves the pointer like a laptop's pad. Tap to click |
| D-pad | Jumps to the next icon, row or button. Moves the text cursor while typing |
| A or L | Click. Twice to open, hold to drag |
| B | Back: closes a menu, a box, then nothing. It never closes a window with work in it |
| X | Next window. Hold for all open windows |
| Y | Options for what the pointer is on (a right click) |
| R + Circle Pad | Scrolls |
| SELECT | Tap: Keys or Pad. Hold: PopPol |
| START | Leave the desktop, restart or shut down (asks first) |
| L + R | Screenshot of both screens to Pictures |
| HOME | The 3DS's own HOME Menu, as always |

DSi Desktop scrolls with Y and B. Here they mean options and back, because the Circle Pad scrolls better.
That is the one habit that changes.

## The look

Classic Mac, one generation on: thin dark outlines, hard shadows, pinstripes, flat colour. No blur, no
gradients, no see-through. See [the mockups](../mockups/).

- **Whole dots only.** Text and icons sit on whole dots and are never scaled by halves. The old mockups were drawn at twice the size, and their 16-dot text would have been 8 blurry dots on the real screen.
- **Text:** our own font, 7 dots tall, with capitals and small letters, plain and bold, and doubled for headings. It is about 45% taller than DSi Desktop's. The Ostie Works kit fonts are not used: their licence keeps them out of a public MIT repo.
- **Icons:** 24 x 24 on the desktop, Spaces and dock; 11 x 11 in lists.
- **Colours by role** (paper, ink, highlight, gold, coral, mint and so on), so a theme is one short list. Classic is the default, then Ostie Works, Night and Mono.
- **Gold is the one thing to press.** Coral is for delete and stop. Blue marks what is chosen.
- **Sounds and pointers:** the Ostie Works tunes and the three pointers that DSi Desktop 1.2 already ships under MIT.
- **3D** is a light touch: the front window and the pointer lift a dot or three off the desktop, only while the slider is up. Small text in 3D may be tiring, so the test app asks about it. Off is always fine.

## Windows

- Red closes, yellow sends to the back, green fills the screen and goes back. The same order as the DSi.
- Drag the bottom right corner to resize. Drag a window to the left or right edge to fill that half.
- Up to eight open. Every app says its smallest size, and remembers its last size and place.
- Opening a ninth asks which one to close. DSi Desktop closes the one at the back by itself.
- The menu bar belongs to the front window. Its first word, in bold, is the app's name.

## Apps

Version 1 is the first six, as proposed in the chat. Names follow DSi Desktop unless a mockup Mason liked says otherwise.

| App | Version 1 does | Later |
|---|---|---|
| **Files** | Folders with a sidebar, grid and list, copy, move, rename, undo, Trash with Put back, search by name, Get info, Open with, zip and unzip | Search inside notes |
| **Notebook** | Text up to 1 MB, several notes open at once, find, undo, word count, backup against crashes | Simple headings and bold |
| **Arcade** | 3DS titles, DS and DSi games through TWiLight Menu++, GBA through the same, homebrew. Shelves, favourites, per-game options | Play time |
| **Theater** | A shelf, carry on where you stopped, captions, 10 seconds back and forward, screens that dim | 3D video |
| **PopPol** | Everything under PopPol below, up to web answers | Adventure, story model |
| **Code** | A Lua editor that runs what you write, with an output window and errors that name the line | Small windows and drawing from Lua |
| **Settings, Trash, Spaces** | Part of the system, needed from the first build | |
| Web | The curated list, pages with pictures, bookmarks, search | Downloads into Files |
| Listen | WAV, MP3 and OGG from the card, goes on with the lid shut | |
| Paint, Time, Calculator, Voice Memos, Camera | As on the DSi | Layers in Paint |
| Link | Files to and from DSi Desktop | Files to and from a PC |

The first plan left these out, and the system needs them: Settings, Trash, questions and warnings, the
clipboard, alarms, the lid, low battery, what happens when HOME is pressed, and a way to update.

Mason dropped MP3 and secure websites from DSi Desktop. They are proposed again here only because the 3DS does both
with ready-made parts, and both come after version 1.

**Zip** keeps standard `.zip` underneath, so the files open anywhere. **Open with** is a list in Settings
that says which app opens which kind of file.

## Nothing gets lost

These rules come from DSi Desktop 1.2 and hold for every app.

1. A file is written as `name.new` first, then swapped in. A half-written file never replaces a whole one.
2. Anything unsaved asks before it goes, on the bottom screen.
3. Notebook and Code keep a backup a few seconds after you stop typing. It is offered back only after a crash or a power cut.
4. Deleting means the Trash. Emptying it asks.
5. A file that is open, playing or being copied can't be moved or trashed.
6. When something fails, the message says why: the card is full, locked, missing or broken.

One new danger on the 3DS: from the HOME Menu, starting another game closes the desktop without asking.
So the backup in rule 3 is also written the moment HOME is pressed or the lid is shut.

## Living on the 3DS

- **Starting up:** Luma3DS can start the desktop when the console is switched on. Settings has the switch, off at first. The steps are in HARDWARE.md, with the way back.
- **After a game:** quitting a 3DS game lands on the HOME Menu. Quitting a DS game does too, or restarts. Opening the Homebrew app brings the desktop back.
- **The lid:** shut means sleep. Music, a copy and a download keep going, then it sleeps.
- **Wi-Fi:** the 3DS's own settings join networks, for every app. So the desktop needs no Wi-Fi page, only a sign that shows if it is on.
- **Nothing phones home:** no account, no tracking, no server of ours. The network is used only for what you ask for.
- **Files it makes:** `Documents`, `Pictures`, `Music`, `Videos`, `_trash`, and its own things in `3ds/3ds-desktop/`. The same folder names as the DSi, so a card can move between them.

## Theater and converting

The XL plays MPEG-1 at the full 400 x 240, so that is the one format. A Convert tab in Studio X makes it:
drop a video in, pick the card. Until that tab exists, this does the same:

```
ffmpeg -i in.mp4 -vf "fps=24,scale=400:240:force_original_aspect_ratio=decrease:force_divisible_by=2,pad=400:240:(ow-iw)/2:(oh-ih)/2" -c:v mpeg1video -b:v 1200k -maxrate 1500k -bufsize 400k -g 12 -bf 2 -c:a mp2 -b:a 128k -ar 44100 -ac 2 -f mpeg out.mpg
```

That is about 10 MB a minute, so a 24-minute episode is near 240 MB. Captions are a `.srt` file with the same name.

Our player uses [pl_mpeg](https://github.com/phoboslab/pl_mpeg), one small file under MIT. The existing
3DS video player is GPLv3; using its code would put the whole OS under GPLv3, so we don't. If pl_mpeg
turns out too slow, the next step is FFmpeg built with only its MPEG parts under the LGPL, which leaves our own code MIT.

## PopPol

Same robot, in three layers. Each works without the next one.

1. **He knows the system.** Every app tells him what it can do (see Actions in PLAN.md). He finds the action, fills in what it needs, asks Yes or No, and does it. He remembers what "them", "it" and "the last one" point to, and asks back when two things fit. This is rules, word lists and the DSi's small neural net, and it works offline.
2. **He looks things up** when you ask him to, and only then. First Wikipedia, which needs no account. Then, if you have put a key on the card, a search service that sends back a short answer with its pages. He always shows which page it came from. What you typed leaves the 3DS at that moment, and the screen says so.
3. **He tells stories.** Hand-written branching stories first, in plain text files that anyone can add to. A tiny story model second, only if the XL is fast enough.

What he remembers sits in plain text files you can open in Notebook, in the same format as on the DSi, so his facts and what he knows about you can be copied over.

He won't talk freely like a big model. He should feel smart by understanding you and getting things done.

**Which search service:** [Tavily](https://docs.tavily.com/documentation/api-credits.md) gives 1,000 searches a month free with no card, and can send a short written answer with its sources, which suits a small screen. The key belongs to whoever owns the 3DS. It lives in a file on their card and never in this repo.

### PopPol adventure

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

## Licence

**Decided:** MIT, like DSi Desktop (Mason, 2027-01-01). Parts we mean to use and their terms:

| Part | Licence | Effect |
|---|---|---|
| libctru, citro2d, citro3d, zlib | zlib | Keep the notice |
| pl_mpeg, Lua, stb | MIT or public domain | Keep the notice |
| curl | curl (MIT-like) | Keep the notice |
| mbedTLS | Apache 2.0 | Keep the notice |
| Certificates list | MPL 2.0 | Stays a separate file |
| FFmpeg, only if needed | LGPL 2.1 or later | Say so, and let people swap it |
| The existing 3DS video player | GPLv3 | **Not used** |
| libmad (MP3) | GPL | **Not used**; minimp3 (public domain) instead |
| Ostie Works fonts | All rights reserved | **Not used** |
