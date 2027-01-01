# What an original 3DS XL can do

Checked on 2027-01-01. **Checked** means a source or its code says so. **Measured** means TEST 1
ran it on Mason's own 3DS XL that day. **On a real XL** means it is still open; [TEST 2](../hwtest/) answers those.

## What TEST 1 measured

| | On the real XL | In the emulator | What it changes |
|---|---|---|---|
| Memory | 64 MB, 60 of it really free in two halves: 30 ordinary, 30 for screen and sound | 96 MB | Enough for the big programs, as long as no single thing wants more than 30. The desktop itself stays under 20 in all, for the HOME Menu's place |
| SD card, reading | 7.5 MB a second | | Plenty. A film needs 0.1 |
| SD card, writing | **0.1 MB a second** | 30 and up | Saving goes on a thread with a sign. TEST 2 finds out if it is the card or the way a file grows |
| Renaming over a file | **Refused** | Works | Safe saves remove the old file first, and look for a leftover `.new` |
| Zip | packs 0.3, unpacks 11.5 MB a second | 1.2 and 17.8 | Packing a big folder takes a while: a bar, and a Stop |
| Six full windows in 3D | 44 a second (5.8 ms to plan, 14.8 to draw) | 60 | Draw only what changed. Windows that are covered aren't drawn |
| Video, TEST 1's player | Unpacks 30 a second, slowest picture 115 ms, **19 a second with colours** | 41 and 31 | Not enough for 24. A new player, below |
| Little sums, one core and both | 63 and 107 million a second | 86 and 156 | A 15M story model: about 7 pieces of words a second at best |
| Second processor | 80% of it may be borrowed | | Sound gets it |
| Sound, TWiLight Menu++ | Ready, installed | | DS games can start |
| Wi-Fi | Was off | | Web tests again in TEST 2 |

**A rule of thumb from this:** the real XL does about 0.73 of what the emulator does, for work the processor does alone.
Mason's words on the feel: the Circle Pad is much nicer than the touch pad, touch speed 2 is nice, 3D depth 1 is good.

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
| Picture memory | 6 MB | Checked |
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
MPEG-4 and MP3 parts, and timed in the emulator with the same clip:

| Ten seconds of our clip, in the emulator | Pictures a second | On the XL, by the rule of thumb |
|---|---|---|
| pl_mpeg, MPEG-1, 400 x 240 | 41 | 30 (measured) |
| **FFmpeg, MPEG-4, 400 x 240** | **108** | about 78 |
| **FFmpeg, MPEG-4 in 3D, two eyes of 400 x 168** | **85** | about 60 |
| MP3 sound | 6% of one core | about 8% |

A film needs 24, a show 24 or 30. The colours are done by the console's own colour chip (Y2R), and the picture is put on the
screen by the GPU, so neither costs the processor much. **On a real XL:** TEST 2 plays both clips and counts late pictures.
It also plays any `.avi` from `sd:/Videos` that [tools/for-theater.py](../tools/for-theater.py) made.

What this is not: H.264 and H.265 stay too slow on an old XL, so a file from a phone or the web always has to be converted first.

## Older consoles

| | Speed in the emulator, with sound (60 needed) | On the XL, by the rule of thumb | Licence |
|---|---|---|---|
| NES, QuickNES | 380 to 580 | 280 and up | LGPL 2.1 or later. Newer files in its repo carry no notice, so the version is fixed before them |
| Game Boy and Color, Walnut-CGB | 110 | about 80 | MIT |

Others were read about, not tried: the makers of [emus3ds](https://github.com/bubble2k16/emus3ds) say their NES runs almost every game at full speed on an old
3DS, and their Mega Drive and PC Engine are tuned for it.
**On a real XL:** TEST 2 plays NES games from `sd:/roms/nes` and shows the speed left over.

## A tiny brain

A 15-million-number story model needs about 15 million sums for each piece of a word. The XL manages 107 million a second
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

Run [TEST 2](../hwtest/) once. It answers these:

1. Do the flat and the 3D clip play without late pictures, and does the sound hold?
2. Does a real episode, made with the converter, look and sound right?
3. Why is the card slow to write: the card, or how a file grows? How long does one safe save of a note take?
4. How big is the card, and how much is free?
5. How much speed does a NES game leave over?
6. Do secure sites answer? (Wi-Fi on, please.)
7. Which font is nicer on the real screen, ours or Ostie Works'?
