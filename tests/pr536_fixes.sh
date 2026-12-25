#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d /tmp/nuvio-pr536.XXXXXX)
trap 'rm -rf "$work"' EXIT
flags=(-Isrc -I/opt/homebrew/include -I/opt/homebrew/include/SDL2
  -ffunction-sections -fdata-sections -Wl,-dead_strip -Wno-deprecated-declarations)
<<<<<<< 2a6f33c22
cc "${flags[@]}" -DTEST_SHEET tests/pr536_fixes.c -o "$work/sheet"
cc "${flags[@]}" -DNV_ASS_LIBASS tests/pr536_fixes.c src/assperf.c src/fontefamilias.c src/assfios.c src/memlog.c \
||||||| 20df29935
cc "${flags[@]}" -DTEST_SHEET tests/pr536_fixes.c -o "$work/sheet"
cc "${flags[@]}" -DNV_ASS_LIBASS tests/pr536_fixes.c src/assperf.c src/assfios.c src/memlog.c \
=======
cc "${flags[@]}" -DTEST_SHEET tests/pr536_fixes.c src/assperf.c src/fontefamilias.c -o "$work/sheet"
cc "${flags[@]}" -DNV_ASS_LIBASS tests/pr536_fixes.c src/assperf.c \
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
  $(pkg-config --cflags --libs libass) -o "$work/shadow"
rc=0
"$work/sheet" || rc=1
"$work/shadow" || rc=1
exit "$rc"
