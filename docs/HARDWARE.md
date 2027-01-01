# What an original 3DS XL can do

Checked on 2027-01-01. **Checked** means a source or its code says so. **On a real XL** means nobody
has measured it for us yet; the app in [hwtest/](../hwtest/) does that.

## What the first plan got wrong or missed

| First plan | Now |
|---|---|
| Homebrew gets about 64 MB | True by default. Luma3DS 13.5 can start homebrew with **96 MB** on an old 3DS. We plan for 64 and treat the rest as a bonus: the console has to restart into the bigger mode, the system's own apps get less room, and it needs libctru 2.7.1 |
| Video on the XL means using a GPLv3 player | Not needed. pl_mpeg is MIT, and FFmpeg's MPEG parts can be built under the LGPL |
| Secure websites unknown | The toolkit has curl with TLS 1.2, so most secure sites should open directly, without FrogFind in between |
| A DS game needs its own launcher on the HOME Menu | TWiLight Menu++ can start a game by itself from two settings we write. Found in its code, not tried yet |
| The mockups show the real thing | They were drawn at twice the size. Their text would have been 8 dots, blurred |
| A tiny story model is a long shot | Likelier than it sounded. See below |

## The machine

| | | Status |
|---|---|---|
| Processor | Two ARM11 cores, 268 MHz. The second belongs to the system, and an app may borrow a share of it | Checked |
| Memory | 128 MB. For us: 64 MB, or 72, 80 or 96 with Luma's autoboot | Checked ([Luma's settings](https://3ds.hacks.guide/assets/config.ini), [3dbrew](https://www.3dbrew.org/wiki/Memory_map)) |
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

So MPEG-1 it is. Those figures come from FFmpeg, tuned by hand for this processor. pl_mpeg is plain C.
In the emulator our test clip unpacked at about 41 pictures a second, 31 with the colours done by the
processor. An emulator is a poor judge of speed, so **on a real XL this is the biggest open question**. If it is
tight, in this order: let the 3DS's own colour converter (Y2R) do the colours, tune pl_mpeg's two busiest
loops, use the second core, then FFmpeg under the LGPL.

## A tiny brain

A 15-million-number story model needs about 15 million sums for each piece of a word. The emulator
managed about 86 million a second on one core and 156 on both, in 8-bit sums. Even at half that, it would write
at a slow reading pace, in about 15 MB of memory. Whether its stories are any good is a separate question.
**On a real XL:** the speed.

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

- **The desktop at power-on:** in `sd:/luma/config.ini` set `autoboot_mode = 3ds`. Luma then starts `sd:/boot.3dsx`, so the desktop goes there and the Homebrew Menu moves to `sd:/3ds/`. **The way back:** put the card in a PC and set `autoboot_mode = off`. That setting isn't in Luma's own start-up menu, so the PC is the only way. Checked in Luma's code; **on a real XL:** how it feels.
- **Homebrew and 3DS titles:** libctru can name what starts next when we leave. The Homebrew Menu does the same.
- **DS and DSi games:** write `ROM_PATH`, `PREVIOUS_USED_DEVICE = 0`, `LAUNCH_TYPE = 1` and `AUTORUNGAME = 1` to `sd:/_nds/TWiLightMenu/settings.ini`, then start TWiLight Menu++ (title `0004800453524C41`). It goes straight to that game. Put `AUTORUNGAME` back the next time the desktop starts, or TWiLight would keep skipping its menu. Read in TWiLight's code; **on a real XL:** whether it works.

## Still to measure

Run [the test app](../hwtest/) once. It answers all of these:

1. Is the text comfortable to read, flat and in 3D?
2. Does the trackpad feel right, and at which speed?
3. Does pl_mpeg play 400 x 240 at 24 a second without gaps?
4. How much memory is really free?
5. How fast are the card, zip, six windows in 3D, and both cores?
6. Do secure sites answer?
7. Are `dspfirm.cdc` and TWiLight Menu++ there?
