#!/bin/bash
# Interface resolution: migration + 4K watch (src/resolucao.h). See the .c.
#
#   bash tests/resolucao.sh
set -eu
cd "$(dirname "$0")/.."
sources=()
for source in src/*.c src/dts/*.c; do
  case "$source" in src/main.c|src/ajustes.c) continue;; esac
  sources+=("$source")
done
if [ "$(uname -s)" = Darwin ]; then
  cc "${sources[@]}" tests/resolucao.c -Isrc -o "${TMPDIR:-/tmp}/nuvio-resolucao-teste" \
    -O1 -g -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
    -L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL \
    -Wno-deprecated-declarations -Wno-macro-redefined
else
  ${CC:-gcc} "${sources[@]}" tests/resolucao.c -Isrc -Itests -o "${TMPDIR:-/tmp}/nuvio-resolucao-teste" -O1 -g -w -D_GNU_SOURCE \
    $(pkg-config --cflags --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -lm -lpthread -ldl
fi
# The panel is read once per process: a 4K TV, a 1080p TV, a tablet and a 720p box.
for panel in 3840x2160 1920x1080 1920x1200 1280x720; do
  NUVIO_PANEL_SIZE=$panel "${TMPDIR:-/tmp}/nuvio-resolucao-teste"
done
