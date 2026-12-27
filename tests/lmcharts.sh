#!/bin/bash
# The charts of LegacyMusic's third look: reading each source, yesterday against today, finding the song.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-lmcharts"
cc -std=gnu11 -Wall -Wextra -Werror -UNDEBUG src/lmcharts.c src/lmpag.c src/js.c tests/lmcharts.c -Isrc -lpthread -o "$out" -O1 && "$out" "$@"
