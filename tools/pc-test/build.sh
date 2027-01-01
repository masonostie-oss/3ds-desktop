#!/bin/sh
# Builds the PC test:  tools/pc-test/build.sh [where]      OW_FONTS=... uses the Ostie Works fonts
set -e
cd "$(dirname "$0")/../.."
out=${1:-build/pc}
mkdir -p "$out/gen"
python3 tools/pack.py "$out/gen" >/dev/null
${CC:-gcc} -std=gnu11 -g -O1 -Wall -Wextra -Werror -Wno-missing-field-initializers -Wno-format-truncation -Wno-stringop-truncation \
    ${SAN--fsanitize=address,undefined -fno-sanitize-recover=undefined} -Wl,--wrap=malloc,--wrap=calloc,--wrap=realloc,--wrap=free \
    -Icore -I"$out/gen" core/*.c apps/*.c plat/pc/*.c -lz -lm -o "$out/desk"
