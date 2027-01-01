# 3DS Desktop TEST 1

A small app for the real 3DS XL. It answers what the plan still guesses: see "Still to measure" in
[docs/HARDWARE.md](../docs/HARDWARE.md).

## Trying it

1. Copy `3ds-desktop-test.3dsx` to `sd:/3ds/`.
2. Open the Homebrew Menu and start **3DS Desktop test**.
3. Look at the new look, try the pointer and the video, then choose **Measure everything**.
4. Take a photo of the results, or send `3ds-desktop-test.txt` from the card.

It changes no settings. Measuring writes that text file, uses a 4 MB file and deletes it again, and opens three
websites (example.com, Wikipedia and Tavily) to see if secure pages work.

## Building it

Needs devkitPro with libctru 2.7.1 or newer, and the 3DS versions of curl, mbedTLS and zlib.

```
python3 mockups/src/make.py
python3 hwtest/tools/pack.py
make -C hwtest
```

`romfs/` holds the packed mockups, a ten-second test clip drawn for this, and Mozilla's list of certificates.

Parts by others: `source/pl_mpeg.h` by Dominic Szablewski (MIT), `romfs/cacert.pem` from Mozilla (MPL 2.0), and, built in,
libctru, citro2d, citro3d and zlib (zlib licence), curl (curl licence) and mbedTLS (Apache 2.0).
