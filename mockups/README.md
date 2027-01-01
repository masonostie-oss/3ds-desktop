# Mockups

Open `index.html` in any browser, or look through `screens/`. Each mockup is there as both screens together
at twice the size, and as each screen at its real size (`-top`, `-bottom`).

Everything is drawn dot for dot at 400 x 240 and 320 x 240, with our own 7-dot font. Nothing is running code,
and every file, game and page name is made up.

To change one, edit `src/screens.py` and run `python3 mockups/src/make.py` (needs Pillow).

Downloads we build use the Ostie Works fonts, which can't be in this MIT repo. With that library on your computer, this
draws the same mockups with them, in a folder of their own:

```
OW_FONTS=/path/to/Ostie-Works-Library/Fonts python3 mockups/src/make.py /some/folder
```

`first-takes/` has the two earlier sketches as they were, for reference.
