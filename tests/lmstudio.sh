#!/bin/bash
# LegacyMusic Studio (src/lmstudio_core.c): CUE, M3U/PLS, Subsonic MD5/URL/JSON, cores da capa, romanizacao e offsets.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-lmstudio"
# Um aviso a mais de outro compilador nao para o teste; uma funcao que nao existe, sim.
AVISOS="-Wall -Wextra -Werror=implicit-function-declaration"
${CC:-cc} ${CFLAGS_TESTE:-} $AVISOS src/lmstudio_core.c src/js.c tests/lmstudio.c -Isrc -lm -o "$out" -O1 -g && "$out"
# Meu servidor de ponta a ponta (src/lmstudio_lib.c), com a rede dublada.
inc="${TMPDIR:-/tmp}/nuvio-lmstudio-inc"
mkdir -p "$inc/SDL2"
printf '#include <stdint.h>\ntypedef uint32_t Uint32; typedef int32_t Sint32; typedef uint8_t Uint8;\nUint32 SDL_GetTicks(void);\n' > "$inc/SDL2/SDL.h"
${CC:-cc} ${CFLAGS_TESTE:-} -std=gnu11 $AVISOS -Wno-unused-variable src/lmstudio_lib.c src/lmstudio_core.c src/lmaddon_core.c src/js.c tests/lmstudio_srv.c -I"$inc" -Isrc -lpthread -lm -o "$out-srv" -O1 -g
"$out-srv" > "$out-srv.txt" || { cat "$out-srv.txt"; exit 1; }
tail -n 1 "$out-srv.txt"
