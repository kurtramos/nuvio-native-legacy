#!/bin/bash
# Addons de musica: o nucleo puro (src/lmaddon_core.c: link, manifest, busca, stream, a mesma musica, a ficha)
# e o fluxo inteiro (src/lmaddon.c) com rede, disco e relogio dublados.
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-lmaddon.XXXXXX")"
trap 'rm -rf "$d"' EXIT
CC="${CC:-cc}"
$CC ${CFLAGS_TESTE:-} -Wall -Wextra -Werror src/lmaddon_core.c src/lmstudio_core.c src/js.c tests/lmaddon.c -Isrc -lm -o "$d/nucleo" -O1 -g
"$d/nucleo"
mkdir -p "$d/inc/SDL2" "$d/dados"
printf 'typedef unsigned Uint32; typedef int Sint32;\nUint32 SDL_GetTicks(void); void SDL_Delay(Uint32 ms);\n' > "$d/inc/SDL2/SDL.h"
$CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra -Werror src/lmaddon.c src/lmaddon_core.c src/lmstudio_core.c src/js.c tests/lmaddon_rede.c \
  -I"$d/inc" -Isrc -lpthread -lm -o "$d/rede" -O1 -g
"$d/rede" "$d/dados" | grep -v '^\[lmaddon\]'
# O link pode levar uma chave da pessoa: nunca no log.
rm -rf "$d/dados"; mkdir "$d/dados"
! "$d/rede" "$d/dados" | grep -q 'SEGREDO\|OUTRO'
