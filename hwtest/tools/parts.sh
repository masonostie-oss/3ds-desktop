#!/bin/sh
# Fetches and builds the two borrowed parts, at fixed versions, into hwtest/parts/ (which git ignores).
# Run it inside devkitARM with libctru, once, before make. Both are LGPL 2.1 or later.
#   FFmpeg n7.1.3: only the pieces that open and unpack our kind of video
#   QuickNES:      the last version in which every file is LGPL or MIT
set -e
here=$(cd "$(dirname "$0")/.." && pwd)
parts=$here/parts
mkdir -p "$parts/src" "$parts/nes_emu"
cd "$parts/src"

fetch() {       # folder, address, tag or commit
    [ -d "$1" ] && return
    git init -q "$1"
    git -C "$1" fetch -q --depth 1 "$2" "$3"
    git -C "$1" checkout -q FETCH_HEAD
}
fetch quicknes https://github.com/libretro/QuickNES_Core.git 44676f43c96c7ce0e4c74e0ac13c7db20c8ea2c9
fetch ffmpeg https://github.com/FFmpeg/FFmpeg.git f46e514491172d15bd74b4abb1814cd2f05a763e

cp quicknes/nes_emu/*.[ch] "$parts/nes_emu/"
for h in retro_inline.h retro_endianness.h retro_common_api.h; do
    f=$(find quicknes -name $h | head -1)
    [ -z "$f" ] || cp "$f" "$parts/nes_emu/"
done

[ -f "$parts/lib/libavcodec.a" ] && exit 0
export PATH=$PATH:$DEVKITARM/bin
mkdir -p build
cd build
arch="-march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft"
ctru=${CTRULIB:-$DEVKITPRO/libctru}
../ffmpeg/configure --prefix="$parts" --enable-cross-compile --cross-prefix=arm-none-eabi- --arch=arm --cpu=armv6k \
    --target-os=none --disable-everything --disable-programs --disable-doc --disable-avdevice --disable-avfilter \
    --disable-swscale --disable-swresample --disable-network --disable-pthreads --disable-iconv --disable-zlib \
    --disable-runtime-cpudetect --disable-neon --disable-debug --disable-thumb --enable-vfp --enable-armv6 --enable-armv5te \
    --enable-decoder=mpeg4,mp3 --enable-parser=mpeg4video,mpegaudio --enable-demuxer=avi --enable-protocol=file \
    --extra-cflags="$arch -O3 -mword-relocations -ffunction-sections -D__3DS__ -Wno-incompatible-pointer-types -I$ctru/include" \
    --extra-ldflags="-specs=3dsx.specs $arch -L$ctru/lib" --extra-libs="-lctru -lm"
make -j4
make install
