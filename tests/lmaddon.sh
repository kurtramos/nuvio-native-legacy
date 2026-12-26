#!/bin/bash
# Addons de musica: o nucleo puro (src/lmaddon_core.c: link, manifest, busca, stream, a mesma musica, a ficha)
# e o fluxo inteiro (src/lmaddon.c) com rede, disco e relogio dublados.
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-lmaddon.XXXXXX")"
trap 'rm -rf "$d"' EXIT
CC="${CC:-cc}"
# Um aviso a mais de outro compilador nao para o teste; uma funcao que nao existe, sim.
AVISOS="-Wall -Wextra -Werror=implicit-function-declaration"
$CC ${CFLAGS_TESTE:-} $AVISOS src/lmaddon_core.c src/lmstudio_core.c src/js.c tests/lmaddon.c -Isrc -lm -o "$d/nucleo" -O1 -g
"$d/nucleo"
mkdir -p "$d/inc/SDL2" "$d/dados"
printf 'typedef unsigned Uint32; typedef int Sint32;\nUint32 SDL_GetTicks(void); void SDL_Delay(Uint32 ms);\n' > "$d/inc/SDL2/SDL.h"
LMADDON="${LMADDON:-src/lmaddon.c}"      # para provar que o teste ve um defeito antigo
$CC ${CFLAGS_TESTE:-} -std=gnu11 $AVISOS -include tests/fios.h "$LMADDON" src/lmaddon_core.c src/lmstudio_core.c src/js.c src/redeurl.c tests/fios.c tests/lmaddon_rede.c \
  -I"$d/inc" -Isrc -lpthread -lm -o "$d/rede" -O1 -g
# A saida vai para um arquivo: num cano, o codigo de erro do teste se perderia.
"$d/rede" "$d/dados" > "$d/saida" 2>&1 || { cat "$d/saida"; exit 1; }
grep -v '^\[lmaddon\]' "$d/saida"
# O link pode levar uma chave da pessoa: nunca no log.
if grep -q 'SEGREDO\|OUTRO' "$d/saida"; then echo "lmaddon: um link apareceu no log"; exit 1; fi
