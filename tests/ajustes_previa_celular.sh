#!/bin/bash
# The preview card of Settings on touch screens, drawn for real (pictures in ./shots).
set -eu
cd "$(dirname "$0")/.."
NUVIO_DADOS="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ajustes-previa-celular.XXXXXX")"
export NUVIO_DADOS TMPDIR="${TMPDIR:-/tmp}"
trap 'rm -rf "$NUVIO_DADOS"' EXIT
mkdir -p shots "$NUVIO_DADOS/o"
flags="$(pkg-config --cflags sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -DNV_TOUCH_UI -DAJUSTES_TESTE -D_GNU_SOURCE -Isrc -Itests -O1 -g -w"
export flags
ls src/*.c src/dts/*.c | grep -v '^src/main.c$\|^src/ajustes.c$' |
  xargs -P "$(nproc)" -I{} sh -c 'cc $flags -c "{}" -o "$NUVIO_DADOS/o/$(echo "{}" | tr / _).o"'
cc $flags "$NUVIO_DADOS"/o/*.o tests/ajustes_previa_celular.c -o "$NUVIO_DADOS/teste" \
  $(pkg-config --libs sdl2 SDL2_image SDL2_ttf glesv2 egl zlib) -lm -lpthread -ldl
x=()
if [ -z "${DISPLAY:-}" ] && command -v xvfb-run >/dev/null; then x=(xvfb-run -a -s "-screen 0 1920x1920x24"); fi
timeout 600 "${x[@]}" "$NUVIO_DADOS/teste" shots
