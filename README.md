# 3DS Desktop (OWL 3DS)

A proper little OS for an original (not New) 3DS XL that is already modded: windows, files, notes,
games, video, a code editor, the web and PopPol, across two screens. The follow-up to
[DSi Desktop](https://github.com/masonostie-oss/dsi-desktop).

**Status:** build 1, the shell: windows, the menu bar, the bottom screen's tabs, Settings, a first small Notebook and a speed test. On the real XL six open windows in 3D move at 59.8 frames a second,
with none late. It's an ordinary program for now; the goal is that the HOME button opens it, with only files on the SD card.

![Build 1, from the PC test](docs/pictures/build-1.png)

*Build 1, dot for dot, from the PC test.*

![DSi Desktop beside the 3DS Desktop mockup](mockups/screens/00-next-to-dsi-desktop.png)

*DSi Desktop 1.2 on the left, the 3DS Desktop mockup on the right. Both are drawn dot for dot, and a dot is nearly the same size on both consoles.*

## Where to look

| Path | What it is |
|---|---|
| [docs/DESIGN.md](docs/DESIGN.md) | What it is, how it looks, how every part behaves |
| [docs/PLAN.md](docs/PLAN.md) | How the code is laid out, and what to build in which order |
| [docs/HARDWARE.md](docs/HARDWARE.md) | What the 3DS can do: checked, wrong before, and still to measure |
| [docs/HOME-MENU.md](docs/HOME-MENU.md) | How HOME can open our desktop, what it costs, and the way back |
| [docs/CHAT.md](docs/CHAT.md) | The conversation it all came from, word for word |
| `core/`, `apps/`, `plat/` | The desktop itself: the system, the apps, and the thin layer for the 3DS or the PC test |
| [tools/pc-test/](tools/pc-test/) | Runs the whole desktop on a PC and checks it |
| [mockups/](mockups/) | 21 mockups. Open `mockups/index.html`, or look in `mockups/screens/` |
| [hwtest/](hwtest/) | The test app for the real 3DS, now TEST 2 |
| [tools/for-theater.py](tools/for-theater.py) | Makes a film or a whole season fit Theater |

New here, or another AI picking this up? Read DESIGN first, then PLAN. In DESIGN, **Decided** means
Mason said it. Everything else is a proposal that stands until he says otherwise.

## Trying it

Copy `3ds-desktop.3dsx` to `sd:/3ds/` and start **3DS Desktop** from the Homebrew Menu. It changes nothing on the console. On the card it makes
`3ds/3ds-desktop/`, and `Documents` and `Pictures` once you save something there.

## Building it

With devkitPro's `devkitpro/devkitarm` image and libctru 2.7.1 or newer, and Python 3 with Pillow for the letters and icons:

```
make                                                        the free font
OW_FONTS=/path/to/Ostie-Works-Library/Fonts make            the Ostie Works fonts, for our own downloads
python3 tools/pc-test/test.py                               the PC test, no 3DS tools needed
```

Without Pillow in the image, run `python3 tools/pack.py build/3ds/gen` outside it first.

## License

MIT. See [LICENSE](LICENSE). The parts by others inside the desktop and the test app have their own notices in [docs/THIRD-PARTY.md](docs/THIRD-PARTY.md).
