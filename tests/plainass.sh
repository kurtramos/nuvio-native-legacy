#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
pkg-config --exists libass sdl2 fribidi
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
flags=()
if [ "${SANITIZE:-0}" = 1 ]; then
  flags=(-fsanitize=address,undefined -fno-omit-frame-pointer)
fi
cc -DNV_ASS_LIBASS -include tests/ass_pisca_gl.h -Isrc \
<<<<<<< 2a6f33c22
  "${flags[@]}" tests/plainass.c src/plainass.c src/legenda.c src/asssinais.c src/assrender.c src/fontefamilias.c src/assperf.c src/assfios.c src/memlog.c tests/ass_grupo_stub.c \
||||||| 20df29935
  "${flags[@]}" tests/plainass.c src/plainass.c src/legenda.c src/asssinais.c src/assrender.c src/assperf.c src/assfios.c src/memlog.c tests/ass_grupo_stub.c \
=======
  "${flags[@]}" tests/plainass.c src/plainass.c src/legenda.c src/asssinais.c src/assrender.c src/fontefamilias.c src/assperf.c src/assfios.c src/memlog.c tests/ass_grupo_stub.c src/asspeso.c \
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
  -o "$dir/test" $(pkg-config --cflags --libs libass sdl2 fribidi) -lm -pthread
"$dir/test"
