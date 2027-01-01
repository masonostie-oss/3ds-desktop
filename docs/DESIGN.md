# Design notes, as of 2026-12-31

## What the owner wants
- A proper OS of our own, almost a mini PC: what a real PC of this power could do, with modern-ish 3DS features.
- A generational jump from DSi Desktop's early Mac/Windows style. Needs a whole redesign for two screens of different sizes. Optimize and polish.
- Top bar like a Mac. Take 2's top screen is liked ("nice and clean").
- Theater app beside Arcade: a few select videos shrunk for the 3DS. A live Jellyfin client can be dropped.
- Own toolkits (zipping and so on), with a PC converter .exe where needed.
- Web browser with more features and a curated site list. Modern web not needed.
- Multitasking mainly for multiple windows. Background work is not a priority.
- A more capable PopPol.
- Less interested in Navidrome streaming or 3D photos.

## Proposed, not yet agreed
- Toolchain: devkitPro, libctru, citro2d/citro3d (BlocksDS is DS/DSi only).
- Port DSi Desktop with a new platform layer, not a rewrite.
- One "OWL Converter" on the PC. Own zip UI over standard .zip.
- Version 1: Files, Notebook, Theater, Arcade, PopPol, code editor (Lua or BASIC).
- Boot straight to the desktop with Luma3DS autoboot (untested).

## Hardware budget
- Original 3DS XL: two ARM11 cores at 268 MHz, 128 MB RAM, homebrew gets about 64 MB by default.
- Screens: top 400x240, bottom 320x240 (touch).
- No Bluetooth, USB data or video out.
- Video (from Core-2-Extreme/Video_player_for_3DS): smooth on old models at MPEG-1/2 400x240@30, H.264 only 256x144@24. That player is GPLv3; DSi Desktop is MIT.

## DSi Desktop weak spots to fix
Fixed window sizes; WAV and BMP only; no "Open with"; open windows not restored; app special cases and large files; text-only web.
(From the feature list and a partial code read of the v1.2 branch, not a full audit.)

## Open questions and next steps
1. Feedback on the keyboard mockup.
2. Test on hardware: screens, 3D, input, memory, video.

## Decided later on 2026-12-31
- **Spaces keeps its name** (not "Apps"). It is its own thing: shortcuts sorted by most used, with pinning as in DSi Desktop (pinned stay first; apps and Arcade games). It may gain more functions later.

## PopPol on 3DS (Claude's proposal, not yet agreed)
- Same character as DSi, as a pocket version: on-device brain and editable facts file first, so he works offline.
- Bigger brain if hardware tests allow; he still won't chat like a large model.
- Can act across the OS (find files, change settings, set alarms, chain steps), asking before he does anything.
- Remembers you, with memory kept in plain files on the SD card.

## PopPol direction (Mason, 2027-01-01; replaces the home-server idea above)
- Smarter about the system and more general use: multi-turn talks, better stories, maybe web search.
- No calling the home server.

Claude's proposed approach (untested):
1. System skills: actions and answers about the OS, with follow-ups ("zip those", "now move it").
2. Web lookup when asked: search, then quote the best passage and name the page.
3. Stories: hand-written branching story files first; test a tiny story-only model second.
