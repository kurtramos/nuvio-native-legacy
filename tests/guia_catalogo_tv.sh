#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d ${TMPDIR:-/tmp}/nuvio-guia-catalogo-tv.XXXXXX)
trap 'rm -rf "$work"' EXIT
flags=(-ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
<<<<<<< 2a6f33c22
cc tests/guia_catalogo_tv.c src/ltv.c src/urlredir.c src/js.c src/idcanal.c src/guiafiltro.c -Isrc \
||||||| 20df29935
cc tests/guia_catalogo_tv.c src/ltv.c src/js.c src/idcanal.c src/guiafiltro.c -Isrc \
=======
cc tests/guia_catalogo_tv.c src/ltv.c src/js.c src/idcanal.c src/guiafiltro.c src/guiav5ui.c src/guiav5.c src/buscanorm.c -Isrc \
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
  -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 \
  -O1 -g -Wno-macro-redefined "${flags[@]}" -lm -o "$work/test"
"$work/test"
