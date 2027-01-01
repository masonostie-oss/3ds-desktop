# 3DS Desktop TEST 2

A small app for the real 3DS XL. It answers what the plan still guesses: see "Still to measure" in
[docs/HARDWARE.md](../docs/HARDWARE.md). TEST 1's answers are there too.

## Trying it

1. Copy `3ds-desktop-test.3dsx` to `sd:/3ds/`.
2. Open the Homebrew Menu and start **3DS Desktop test**. Turn Wi-Fi on first.
3. **Play the video**, then **Play the video in 3D** with the slider up. Each says how many pictures came late.
4. If you like: put an episode made with [for-theater.py](../tools/for-theater.py) in `sd:/Videos` and a NES game of your own in `sd:/roms/nes`, and choose **Play from your card**.
5. **Measure everything**, then take a photo of the results, or send `3ds-desktop-test.txt` from the card.

It changes no settings. Measuring writes that text file, uses files of at most 2 MB and deletes them again, and opens three
websites (example.com, Wikipedia and Tavily) to see if secure pages work. NES games aren't saved yet.

## Building it

Needs devkitPro with libctru 2.7.1 or newer, and the 3DS versions of curl, mbedTLS and zlib.

```
python3 mockups/src/make.py
python3 hwtest/tools/pack.py
sh hwtest/tools/parts.sh
make -C hwtest
```

`parts.sh` fetches and builds FFmpeg's few parts and QuickNES, once. `romfs/` holds the packed mockups, two ten-second test clips drawn for
this, and Mozilla's list of certificates. The parts by others, and their terms, are in [docs/THIRD-PARTY.md](../docs/THIRD-PARTY.md).
