#!/bin/bash
# The song and its official video: finding one from the other, and a place in one as a place in the other.
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-lmclipe.XXXXXX")"
trap 'rm -rf "$d"' EXIT
mkdir -p "$d/inc/SDL2"
printf 'typedef unsigned Uint32; typedef int Sint32;\nUint32 SDL_GetTicks(void); void SDL_Delay(Uint32 ms);\n' > "$d/inc/SDL2/SDL.h"
${CC:-cc} -std=gnu11 -Wall -Wextra -Werror=implicit-function-declaration -UNDEBUG src/lmclipe.c src/lmpag.c src/lmaddon_core.c src/lmstudio_core.c src/js.c tests/lmclipe.c -I"$d/inc" -Isrc -lpthread -lm -o "$d/t" -O1
"$d/t" "$@" > "$d/s" 2>&1 || { cat "$d/s"; exit 1; }
grep -v '^\[legacymusic\]' "$d/s"
