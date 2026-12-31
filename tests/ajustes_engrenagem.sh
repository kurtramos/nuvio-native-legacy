#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Voltar dos Ajustes abertos pela engrenagem de uma aba devolve a aba.
#
#   bash tests/ajustes_engrenagem.sh
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/ajustes.c) continue;; esac
  sources+=("$source")
done
cc -DNV_TOUCH_UI "${sources[@]}" tests/ajustes_engrenagem.c -Isrc -o ${TMPDIR:-/tmp}/nuvio-ajustes-engrenagem \
  -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
  -Wno-deprecated-declarations -Wno-macro-redefined
${TMPDIR:-/tmp}/nuvio-ajustes-engrenagem
