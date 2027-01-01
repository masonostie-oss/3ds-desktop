# Taking the HOME Menu's place

Checked on 2027-01-01, after Mason sent a blueprint from another AI chat. **The goal is Mason's:** HOME opens our desktop, also in the
middle of a game. This page says whether that can be done, what it costs, and in which order. Nothing here has been tried on a console by us.

## The short answer

**Yes, it can be done, on an old XL, with the normal Luma3DS and only files on the SD card.** Two open projects have each shown part of it, and nobody has
finished one. So the desktop is built as an ordinary program first, in a shape that fits the HOME Menu's place, and a tiny test goes there
right after build 1, before we depend on it.

## How it works

Luma3DS loads a program from `sd:/luma/titles/<number>/` in place of the one in the console. For an American console the HOME Menu is
`0004003000008F02`. Put our `code.bin` and `exheader.bin` there, switch on "Enable game patching", and the console starts our desktop as its HOME Menu.

## Who has done it

| Project | What it showed | What is missing | Licence |
|---|---|---|---|
| [Pomelo](https://github.com/ron-popov/3ds-Pomelo), 2026 | Its own menu in HOME's place, listing and starting games. Its makers say it runs on real American consoles | Early. HOME closes the game rather than pausing it | Apache 2.0, so we may learn from it and use parts, with credit |
| [tervetuloa](https://github.com/Pixel-Pop/tervetuloa), 2022 | Pausing a game and going back to it, from its own menu | Two days of work, "unreliable on New systems" | None given, so **ideas only** |
| [Mivuu](https://github.com/Z1qwerwe/Mivuu), 2026 | Looks like a HOME Menu, but is a program started at power-on. HOME in a game **restarts the console** to get back, and anything unsaved is lost | It isn't the real thing | None found, so **ideas only** |
| HomeMen3D, pest-menu | Stopped at a first sketch in 2019 and 2016 | | |

On [GBAtemp](https://gbatemp.net/threads/how-possible-is-a-3ds-home-menu-and-firmware-replacement.646617/) people who know the system call it possible and a huge amount of work. Take that seriously.

## The blueprint, claim by claim

| Claim | Verdict |
|---|---|
| Our menu can load from the card with nothing written to the console | **True.** Luma's code does exactly that |
| The program file must not be packed | **True.** Luma reads it as it is |
| Luma crashes on a menu that isn't Nintendo's | **True.** It looks for pieces of Nintendo's code to change, and stops when they aren't there |
| So we need our own changed Luma | **False, and this is the good news.** Pomelo gives the program version number 0, which skips one check, and adds two small decoys for the other two. We replayed Luma's three checks on a PC: a plain program fails, one with the decoys passes, and Luma then only writes over the decoy. Normal Luma, normal updates |
| HOME pauses the game and comes back at once | **True in principle.** It is how Nintendo's works, and tervetuloa did it. The hardest part to get right |
| The HOME Menu may never crash | **True.** If it is gone when a game wants to go back, the console stops with an error |
| The memory sizes: 44 MB for the system beside 64 for a game, 36 beside 72, 28 beside 80, 12 beside 96 | **True** ([3dbrew](https://www.3dbrew.org/wiki/Memory_map)) |
| The numbers of those modes (`APPMEMTYPE` 1 to 4) | **Mixed up.** Those are the numbers in Luma's settings file. Inside the system they are 2 to 5. Code written from the table would pick the wrong mode |
| The system header must ask for version 2.44 or newer | **Likely.** Both projects do. Not tried |
| Drawing breaks past a certain address | **True on a New 3DS only.** Pomelo found it. An old XL isn't touched |
| `0x213` is the lid closing, `0x214` opening | **The wrong way round.** 0x213 is opening |
| `0x207` to `0x20B` tell us about the card | **Careful.** Several of those are sent *by* the HOME Menu, so others may wait for us to send them |
| Trim the system's own modules to win memory | **No.** It frees the system's memory, not a game's, and can break the shop, updates and online play |
| A mode that closes the desktop for 108 MB | **No.** It needs a changed Luma, and nothing of ours wants it |
| `homemenu.rsf` and `luma3ds_patcher.diff` | Not in the file, and not found anywhere public. If they exist, they are with Mason or in that other chat. With Pomelo's way we don't need the second one |

## What it gives, against starting at power-on

| | At power-on | In HOME's place |
|---|---|---|
| HOME in a 3DS game | Nintendo's menu | **Our desktop**, with the game paused |
| Back to the game | From Nintendo's menu | From our desktop |
| Switching on | HOME Menu first, then us | Straight to us |
| After a 3DS game | Nintendo's menu | Our desktop |
| DS and GBA games | HOME works as it does today. They run outside the 3DS system | The same |
| Memory for us | 64 MB, all ours | About 38 MB, next to a paused game. About 22 MB while one of the few very big games runs |
| If we crash | Back to Nintendo's menu | The console stops, and has to be switched off |

## What it costs

- **Memory.** Luma's own sums give the menu 38 MB of the 44, and keep 6 for Nintendo's keyboard and other small screens that games open. The desktop itself was planned at 26 MB and fits. It has to fit in **20 MB** to stay under the big games too. Video, the NES and Game Boy, PopPol's story model and his adventure don't fit beside it.
- **So the big things become programs of their own,** which the desktop starts. That also keeps them free to use 64 MB. The price: the console runs one such program at a time, so starting Theater closes a paused game. The desktop asks first.
- **Duties of Nintendo's menu that become ours:** starting and closing games, pausing, sleep when the lid shuts, the power button, switching to another game when one asks for it, cartridges, a card pulled out, and the restart that the biggest games need.
- **Things of Nintendo's menu that go away** while ours is in place: its themes and folders, notifications, the friends list, game notes and the small web browser over a game. System Settings, the eShop and Nintendo's keyboard are programs of their own, and we can start them. The eShop still gives back old purchases and updates.
- **Time.** This is the biggest single risk in the plan. Getting games to pause, sleep and come back without fail is most of it.

## What could go wrong, and the way back

- **Our menu crashes or freezes at the start.** The screen shows Luma's error page, or stays black, and nothing else starts. Hold the power button to switch off.
- **Way back without a PC:** hold SELECT while switching on. Luma's own menu opens, before any of our code. Turn off **Enable game patching**, press START, and Nintendo's menu is back. (That switch also turns off other changes Luma makes to games.)
- **Way back with a PC:** delete the folder `luma/titles/0004003000008F02` from the card.
- **By itself:** our menu counts its starts. If two in a row don't get as far as the desktop, the third shows one plain page with "Use Nintendo's menu", which renames that folder and restarts.
- **The console's own memory:** nothing of ours is ever put there, so this can't break the console the way a bad system file can. One care: a program in HOME's place is *allowed* to change Nintendo's menu settings and the list of installed games. Ours must never do either, and the code that talks to them is kept to one file that is easy to check.
- **A game crashes, or the card comes out,** while a game is paused: unsaved play is lost, as today.
- **A system update** replaces Nintendo's menu inside the console. Ours on the card still comes first.

## The order

1. **Build 1, as an ordinary program.** Same desktop, built to the rules below. It runs from the Homebrew Menu, then at power-on.
2. **The HOME test, right after build 1.** One bare screen in HOME's place, made by us, with only this: show a picture, list games, start one, HOME back, go on with it, close it, lid, power button. First on the PC, then on the XL, **only when Mason says so** and with the way back in hand.
3. **It passes:** the desktop moves there once Drives, Notebook and Arcade are solid. Both ways of starting stay, as two files from the same code.
   **It fails on something we can't fix:** we stay at power-on, with the same desktop. Nothing built is lost.
4. **Not planned:** other memory modes, trimmed system modules, a changed Luma.

## What build 1 does differently

1. **The core doesn't know where it runs.** Starting, pausing, coming back, sleep and switching off go through six calls in `plat.h`, with one file for each place: program, HOME Menu, PC test.
2. **20 MB, always.** The core sets its own limit there even while 64 is free, and the PC test fails above it.
3. **Pausing is normal, not special.** On pause the core lets go of the screen and the sound completely. On return it builds every picture again. The PC test does this at random moments.
4. **Big things are separate `.3dsx` files** in `3ds/3ds-desktop/parts/`: the video player, each built-in console, the story model and the adventure. The same files work in both places. Starting one is the same call as starting a game.
5. **One call starts anything:** a part, homebrew, a 3DS title, a DS game.
6. **The core never ends by itself,** and nothing in it may wait for ever on the card or the network.
7. **The start counter** from the way back is in from the first build.

## Good ideas from the blueprint that go in either way

- **One file for all game icons,** read in one go at the start, and only redone when games come or go. Reading hundreds of small files would be slow, and TEST 1 showed the card likes big reads.
- **One picture for icons, letters and the pointer,** kept in the graphics memory. Already our plan.
- **A "paused game" sign** in the menu bar, which takes you back with one tap.
- **A small window with what is running and how much memory is left,** in Settings.
- **Desks (workspaces).** Three desks to put windows on. Worth trying after build 1, on a button that is still free, since L clicks and L with R takes a screenshot.
- **Left out:** bringing windows back after a restart. Mason wants a fresh desktop each time.
