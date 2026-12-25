#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-guia-busca-step.XXXXXX")
trap 'rm -rf "$work"' EXIT
flags=(-DNV_ANDROID -ffunction-sections -fdata-sections)
if [ "$(uname -s)" = Darwin ]; then flags+=(-Wl,-dead_strip); else flags+=(-Wl,--gc-sections); fi
if [ "${SANITIZE:-0}" = 1 ]; then flags+=(-fsanitize=address,undefined -fno-omit-frame-pointer); fi
backup_extra=()
if [ -f src/backupcategories.c ]; then backup_extra+=(src/backupcategories.c); fi
<<<<<<< 2a6f33c22
cc ${backup_extra[@]+"${backup_extra[@]}"} tests/guiabusca_incremental.c src/ltv.c src/urlredir.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -O1 -g "${flags[@]}" -lpthread -lm -o "$work/test"
||||||| 20df29935
cc ${backup_extra[@]+"${backup_extra[@]}"} tests/guiabusca_incremental.c src/ltv.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -O1 -g "${flags[@]}" -lpthread -lm -o "$work/test"
=======
cc ${backup_extra[@]+"${backup_extra[@]}"} tests/guiabusca_incremental.c src/ltv.c src/guiav5ui.c src/guiav5.c src/buscanorm.c -Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2 -O1 -g "${flags[@]}" -lpthread -lm -o "$work/test"
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
"$work/test"
