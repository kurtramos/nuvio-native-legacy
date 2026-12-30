#!/bin/bash
# Pictures of the channel list and its sheets: TV, phone (upright, on its side, small) and tablet.
#   bash tests/canallista_celular_shot.sh <prefix> [tv|fone|deitado|pequeno|pequenodeitado|tablet|dobravel]
# NUVIO_TELA_DP=800 draws the tablet with its real size.
set -eu
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-canallista-shot.XXXXXX")
trap 'rm -rf "$work"' EXIT
if [ "$(uname -s)" = Darwin ]; then
  flags="-I/opt/homebrew/include -I/opt/homebrew/include/SDL2"
  read -r -a libs <<< "-L/opt/homebrew/lib -lSDL2 -lSDL2_image -lSDL2_ttf -lz -framework OpenGL"
else
  flags="-DNV_LINUX_DESKTOP $(pkg-config --cflags sdl2 SDL2_image SDL2_ttf)"
  read -r -a libs <<< "$(pkg-config --libs sdl2 SDL2_image SDL2_ttf) -lz -lGLESv2 -lEGL -pthread -lm -ldl"
fi
src=(tests/canallista_celular_shot.c)
for f in src/*.c src/dts/*.c; do
  case "$f" in src/main.c|src/canallista.c) continue;; esac
  src+=("$f")
done
make -s -f tools/native-objects.mk -j "${JOBS:-4}" CC=cc OBJDIR="$work" SOURCES="${src[*]}" \
  NATIVE_FLAGS="-std=gnu11 -O1 -w -DNV_SHOT_HOOKS -DNV_TOUCH_UI -Isrc $flags"
objects=("${src[@]/%.c/.o}")
cc "${objects[@]/#/$work/}" -o "$work/test" "${libs[@]}"
export NUVIO_DADOS="$work/dados" LIBGL_ALWAYS_SOFTWARE="${LIBGL_ALWAYS_SOFTWARE:-1}" SDL_AUDIODRIVER=dummy
mkdir -p "$NUVIO_DADOS"
if [ "$(uname -s)" != Darwin ] && [ -z "${DISPLAY:-}" ]; then
  SDL_VIDEODRIVER=x11 xvfb-run -a -s "-screen 0 2560x2560x24" "$work/test" "$@"
else "$work/test" "$@"; fi
