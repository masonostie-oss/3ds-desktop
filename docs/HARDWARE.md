# What an original 3DS XL can do

Checked on 2027-01-01. **Checked** means a source or its code says so. **Measured** means TEST 1 or [TEST 2](../hwtest/)
ran it on Mason's own 3DS XL that day, or build 1's Speed app did. **On a real XL** means it is still open.

## What the tests measured

Where both tests asked the same, this is TEST 2's answer. They agree within 5%, apart from writing to the card.

| | On the real XL | In the emulator | What it changes |
|---|---|---|---|
| Memory | 64 MB, 58 to 60 of it really free in two halves: about 29 ordinary, 30 for screen and sound | 96 MB | Enough for the big programs, as long as no single thing wants more than about 28. The desktop itself stays under 20 in all, for the HOME Menu's place |
| The card | 63.8 GB, 16.3 free, handed out in pieces of 32 KB | | The season, two films and a 3D film (5.6 GB) fit without removing a game |
| SD card, reading | 7.6 MB a second | | Plenty. A film needs 0.1 |
| SD card, writing a file that grows | **0.02 MB a second** in 64 KB steps, **0.34** in 512 KB steps | 30 and up | Never done. See "Writing to the card" |
| SD card, writing with the room set aside first | **4.56 MB a second** with 2 MB, **5.8** with 20 MB in build 1 | 79 | The one way everything is written |
| The same, size not known first (4 MB at a time, the rest cut off) | **4.8 MB a second** | | Good enough for zips, recordings and pages |
| One safe save of 16 KB | 94 ms, slowest 102 | | A note saves in a blink, but it is six frames, so it stays on its own thread |
| Renaming over a file | **Refused** | Works | Safe saves remove the old file first |
| Zip | packs 0.3, unpacks 11.5 MB a second | 1.2 and 17.8 | Packing a big folder takes a while: a bar, and a Stop. Films, music and pictures go in as they are, since they don't get smaller |
| Six full windows in 3D, all drawn fresh | **46 a second** (5.8 ms to plan, 14.9 to draw) | 60 | Each window is drawn once and kept. See PLAN.md, "Six windows at 60" |
| The same in build 1, windows kept as pictures | **59.8 a second, none late** | 59.8 | Solved. See "Build 1's speed" |
| Video, unpacking only | **64 a second**, slowest picture 28 ms | 108 | 2.7 times what a film needs |
| Video in 3D, unpacking only | **50 a second**, slowest picture 38 ms | 85 | Twice what a film needs |
| The video's sound | 11% of one core | 6% | Fine |
| Little sums, one core and both | 63 and 108 million a second | 86 and 156 | A 15M story model: about 7 pieces of words a second at best |
| Second processor | 80% of it may be borrowed | | Sound gets it |
| Games and apps | 36 on the card, TWiLight Menu++ installed, sound chip ready | | DS games can start |

**Two rules of thumb from this:** the real XL does about 0.73 of what the emulator does for plain sums, and about **0.6** for work that moves a lot of
memory, like video. For emulators, count on 0.6.
Mason's words on the feel in TEST 1: the Circle Pad is much nicer than the touch pad, touch speed 2 is nice, 3D depth 1 is good.

## Writing to the card

TEST 1 wrote at 0.1 MB a second. It isn't the card: the same card takes 4.56 as soon as the file gets its full size before the first byte goes in. Same data, same 512 KB steps,
**13 times as fast**, and over 200 times as fast as small steps. What costs the time is the file growing. Why that is so slow isn't known, and it doesn't matter as long as no file grows.

What that means in practice, worked out from the numbers:

| | Growing in small steps | Room set aside |
|---|---|---|
| A screenshot, 0.3 MB | about 15 seconds | well under half a second |
| A song, 5 MB | about 4 minutes | about a second |
| Copying an episode on the card, 150 MB | | about a minute, reading included |

TEST 2 tried files of 2 MB. Build 1 wrote 20 MB on the same card in 3.6 seconds: 0.04 to set the room aside, 3.53 to write, 0.06 to close. So a big file is faster, not slower, and setting
room aside costs next to nothing with 16 GB free. A nearly full card hasn't been tried.

## Build 1's speed

The Speed app on Mason's XL, in 3D, 2027-01-01. A frame has 16.7 ms. The screen of a 3DS runs at 59.8, so that is the most there is.

| Six windows open, and | Frames a second | Late | The desktop's work, average and most | The GPU's, average and most |
|---|---|---|---|---|
| one is moved | 59.8 | 0 | 0.8 ms, 1.9 | 7.0 ms, 7.3 |
| one is typed in while another moves | 59.8 | 0 | 1.2 ms, 4.9 | 7.2 ms, 8.0 |
| all six change at once | 59.8 | 0 | 5.7 ms, 7.7 | 9.2 ms, 9.7 |

The two work at the same time, so even the hardest case leaves 7 ms of a frame unused. Afterwards, with one window open, it used 0.1 MB of ordinary memory, 3.3 for pictures and sounds, and 0.5 of the GPU's own.
HOME pauses it, seen in a photo. Asked whether coming back from HOME, the lid and the crash page worked too, Mason said: "I think everything's good".

## What the first plan got wrong or missed

| First plan | Now |
|---|---|
| Homebrew gets about 64 MB | True by default. Luma3DS 13.5 can start homebrew with **96 MB** on an old 3DS. We don't use it: the console has to restart into the bigger mode, the system's own apps get less room, and the HOME Menu's place gets far less |
| Video on the XL means using a GPLv3 player | Not needed. FFmpeg's own MPEG-4 and MP3 parts can be built under the LGPL |
| Secure websites unknown | The toolkit has curl with TLS 1.2, so most secure sites should open directly, without FrogFind in between |
| A DS game needs its own launcher on the HOME Menu | TWiLight Menu++ can start a game by itself from two settings we write. Found in its code, not tried yet |
| The mockups show the real thing | They were drawn at twice the size. Their text would have been 8 dots, blurred |
| A tiny story model is a long shot | It can run, at a slow reading pace. See below |
| Video should be MPEG-1 | MPEG-4, through FFmpeg, is about 2.5 times as fast |
| A new file can be swapped in by renaming it | Not on the 3DS. The old one has to go first |

## The machine

| | | Status |
|---|---|---|
| Processor | Two ARM11 cores, 268 MHz. The second belongs to the system, and an app may borrow a share of it | Checked |
| Memory | 128 MB. A program gets 64. The HOME Menu's place gets about 38 of the system's 44, and about 22 beside the biggest games | Checked ([Luma's settings](https://3ds.hacks.guide/assets/config.ini), [3dbrew](https://www.3dbrew.org/wiki/Memory_map)) |
| Picture memory | 6 MB. The GPU can only draw into this kind, and reads pictures from either ([said by citro3d's maker](https://devkitpro.org/viewtopic.php?p=17091)). The system's own screens use parts of it ([3dbrew](https://www.3dbrew.org/wiki/Memory_map)) | Checked. How much is ours beside a paused game: build 1H |
| Top screen | 400 x 240, or 800 x 240 flat, or 3D. Never 800 and 3D together | Checked (libctru) |
| Bottom screen | 320 x 240, one touch at a time, pressure type | Checked |
| Dot size on an XL | About 3.8 dots to a millimetre, close to a DSi's 3.9 | Worked out from the screen sizes |
| Sound | Its own chip, 24 channels. Homebrew needs `sd:/3ds/dspfirm.cdc`, which Luma's Rosalina menu can save | Checked |
| No | Bluetooth, USB data, video out. NFC only with the add-on | Checked |
| Missing on the old XL | ZL, ZR, the C-stick and the fast mode, so no feature may need them | Checked |

## Video

From the existing [3DS player's own table](https://github.com/Core-2-Extreme/Video_player_for_3DS), for old models, comfortable playback:

| Format | Size and speed |
|---|---|
| MPEG-1, MPEG-2 | 400 x 240 at 30 |
| H.263+ | 400 x 240 at 24 |
| H.264 | 256 x 144 at 24 |
| H.265 | 256 x 144 at 10 |

TEST 1's player (pl_mpeg, plain C) was too slow on the real XL. So FFmpeg itself was built for the 3DS, with only its
MPEG-4 and MP3 parts, and timed with the same clip:

| Ten seconds of our clip, unpacking only | Pictures a second, in the emulator | On the XL, measured |
|---|---|---|
| pl_mpeg, MPEG-1, 400 x 240 | 41 | 30 |
| **FFmpeg, MPEG-4, 400 x 240** | **108** | **64** |
| **FFmpeg, MPEG-4 in 3D, two eyes of 400 x 168** | **85** | **50** |
| MP3 sound | 6% of one core | 11% of one core |

A film needs 24, a show 24 or 30. The colours are done by the console's own colour chip (Y2R), and the picture is put on the
screen by the GPU, so neither costs the processor much. Even the slowest single picture, 38 ms in 3D, is shorter than a film's 42 ms, and the player
works a few pictures ahead. A show at 30 leaves less to spare in 3D, where that one picture is longer than its turn. TEST 2 plays both clips and counts late pictures. The fine-tuning of picture and sound comes with build 4, as Mason chose.
It also plays any `.avi` from `sd:/Videos` that [tools/for-theater.py](../tools/for-theater.py) made.

What this is not: H.264 and H.265 stay too slow on an old XL, so a file from a phone or the web always has to be converted first.

## Older consoles

| | Speed in the emulator, with sound (60 needed) | On the XL, at 0.6, a guess | Licence |
|---|---|---|---|
| NES, QuickNES | 380 to 580 | 220 and up | LGPL 2.1 or later. Newer files in its repo carry no notice, so the version is fixed before them |
| Game Boy and Color, Walnut-CGB | 110 | **about 65, so tight** | MIT |

Others were read about, not tried: the makers of [emus3ds](https://github.com/bubble2k16/emus3ds) say their NES runs almost every game at full speed on an old
3DS, and their Mega Drive and PC Engine are tuned for it.
**On a real XL:** TEST 2 plays NES games from `sd:/roms/nes` and shows the speed left over.

## A tiny brain

A 15-million-number story model needs about 15 million sums for each piece of a word. The XL manages 108 million a second
with both cores, so about 7 pieces a second at best, more likely 4 or 5 in real use. That is a slow reading pace, in about 15 MB of
memory. Good enough to try last, and not something to lean on: PopPol's hand-written stories come first.

## Web and search

- curl 8.4 and mbedTLS 2.28 come with devkitPro. mbedTLS 2.28 is past its support date and has no TLS 1.3, so a site that demands 1.3 won't open. Most still take 1.2. **On a real XL:** whether the three test sites answer.
- The 3DS's clock must be right, or every secure site is refused. The message should say that.
- Nothing here runs JavaScript, so many modern pages show little. Web says so.

| Search for PopPol | Price, checked 2026-12 to 2027-01 | Fit |
|---|---|---|
| Wikipedia | Free, no key | First stop for facts |
| [Tavily](https://docs.tavily.com/documentation/api-credits.md) | 1,000 a month free, no card, then $0.008 each | **Pick.** Short answer plus pages in one reply |
| [Brave](https://api-dashboard.search.brave.com/documentation/pricing) | $5 per 1,000, with $5 of credit a month | Good second |
| [Gemini with Google Search](https://ai.google.dev/gemini-api/docs/pricing) | The free tier has no Google Search for current models | No |

## Starting things

- **The desktop at power-on, step by step.** Copy the desktop to `sd:/boot.3dsx` (keep the old Homebrew Menu as `sd:/3ds/homebrew-menu.3dsx`). Then hold SELECT while switching on, and set **Hbmenu autoboot** to 3DS in Luma's own menu. That is all. (It is `autoboot_mode = 3ds` in `sd:/luma/config.ini`, which the switch in Settings will write from build 3 on.)
  - **The way back:** hold SELECT while switching on, and set **Hbmenu autoboot** to Off in Luma's own menu (Luma 13.5). No PC needed. With the card in a PC, writing `off` again does the same. Nothing on the console itself is changed.
  - Leave `autoboot_3ds_use_ns = 0`. Then the HOME Menu starts first and hands over, so the HOME button keeps working. With 1, and more memory switched on, Luma's own notes say the HOME Menu would crash ([its settings file](https://3ds.hacks.guide/assets/config.ini)).
  - Checked in Luma's code and settings; **on a real XL:** how it feels, and how long it takes.
- **Coming back:** the same part of Luma opens `sd:/boot.3dsx` whenever a homebrew program ends. So if the desktop is that file, homebrew ends in the desktop. Read in the code; build 3 tries it.
- **In the HOME Menu's place:** possible with the normal Luma3DS, from files on the card. All of it is in [HOME-MENU.md](HOME-MENU.md).
- **An icon of its own:** a `.cia` needs a tool that isn't in devkitPro (makerom), and FBI or similar to install it. Installed apps end on the HOME Menu, not in our desktop. Later, if at all.
- **Starting homebrew and 3DS titles:** we tell Luma which `.3dsx` comes next, with the file to open as its argument, and leave. Our own big programs start this way too. 3DS titles start through libctru. The Homebrew Menu does both the same way.
- **DS and DSi games:** write `ROM_PATH`, `PREVIOUS_USED_DEVICE = 0`, `LAUNCH_TYPE = 1` and `AUTORUNGAME = 1` to `sd:/_nds/TWiLightMenu/settings.ini`, then start TWiLight Menu++ (title `0004800453524C41`). It goes straight to that game. Put `AUTORUNGAME` back the next time the desktop starts, or TWiLight would keep skipping its menu. Read in TWiLight's code; **on a real XL:** whether it works.

## Still to measure

TEST 2 answered the card, its size, the video's speed and the sums. What is left:

1. Are any pictures late while a clip plays, and does the sound hold? The speed is there; the fine-tuning by eye and ear is part of build 4.
2. Does a real episode, made with the converter, look and sound right? TEST 2, or build 4.
3. How much speed does a NES game leave over? TEST 2, or build 4b. The Game Boy is tight by the sums, so it is tried on the XL before its player is built.
4. Do secure sites answer? TEST 2 with Wi-Fi on. Its lines come after the ones in the photo. Needed by build 5.
5. Which font is nicer on the real screen for window titles? Build 1's download has the Ostie Works ones, with OW Sys 16 for titles.
6. Is setting room aside still quick on a nearly full card? Later, when the card is.
