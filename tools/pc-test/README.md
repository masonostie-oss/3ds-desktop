# Trying the desktop on a PC

This runs the real desktop, all of `core/` and `apps/`, as a PC program with a pretend 3DS under it: two screens, a card (a folder), a clock and buttons.
Windows are drawn by the same code as on the console, so its pictures are the console's pictures, dot for dot.
It can't say anything about speed, sound, 3D you can feel, the HOME button or the lid. Those need the XL.

Needs Linux with gcc, zlib, Python 3 and Pillow.

```
python3 tools/pc-test/test.py
```

That takes about a minute and checks:

- **Visits.** Each file in [visits/](visits/) is played back button by button. Pictures of the steps end up in `build/pc-test/pictures`.
- **The power going off** at every single step of saving over a note. One whole copy has to be there each time.
- **Crashes.** An unsaved note comes back, and two bad starts give the plain page.
- **Random presses** for ten minutes, with pauses, a full card, a low battery and, in one of the four runs, no memory now and then.
- **The rules.** Memory ends where it ends on the console. A file may never grow past the room it asked for. A dot that nobody drew may never show. A pause keeps no pictures. Nothing in `core/` or `apps/` opens a file by itself. No key and no Ostie Works font is in the repo.

## What a visit can say

| Line | Does |
|---|---|
| `wait 30` | 30 frames |
| `press A`, `hold X`, `release X` | Buttons: A B X Y L R START SELECT UP DOWN LEFT RIGHT |
| `to 120 76` | Puts the pointer there |
| `pad 100 -100 20` | The Circle Pad, for 20 frames |
| `tap 80 42`, `touch 80 42 30`, `lift` | The stylus |
| `type Hello\|there` | Types. `\|` is Enter |
| `open Speed`, `load /Documents/note.txt` | Opens an app or a note |
| `slider 100`, `battery 9`, `full 1`, `pause`, `resume` | Things that happen to a 3DS |
| `shot name` | A picture of both screens |
| `windows 2`, `front New note`, `asking 1`, `file /x`, `still 30` | Checks. `still`: nothing may be drawn for 30 frames |
| `monkey 7 9000` | Random presses, number 7, for 9000 frames |
