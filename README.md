# 3DS Desktop (OWL 3DS)

A proper little OS for an original (not New) 3DS XL that is already modded: windows, files, notes,
games, video, a code editor, the web and PopPol, across two screens. The follow-up to
[DSi Desktop](https://github.com/masonostie-oss/dsi-desktop).

**Status:** designed and planned, and tried on the real XL with a small test app. The desktop itself isn't built yet. It starts as an ordinary program; the goal is that
the HOME button opens it, with only files on the SD card.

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
| [mockups/](mockups/) | 21 mockups. Open `mockups/index.html`, or look in `mockups/screens/` |
| [hwtest/](hwtest/) | The test app for the real 3DS, now TEST 2 |
| [tools/for-theater.py](tools/for-theater.py) | Makes a film or a whole season fit Theater |

New here, or another AI picking this up? Read DESIGN first, then PLAN. In DESIGN, **Decided** means
Mason said it. Everything else is a proposal that stands until he says otherwise.

## License

MIT. See [LICENSE](LICENSE). The parts by others inside the test app have their own notices in [docs/THIRD-PARTY.md](docs/THIRD-PARTY.md).
