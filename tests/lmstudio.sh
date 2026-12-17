#!/bin/bash
# LegacyMusic Studio (src/lmstudio_core.c): CUE, M3U/PLS, Subsonic MD5/URL/JSON, cores da capa, romanizacao e offsets.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-lmstudio"
cc -Wall -Wextra -Werror src/lmstudio_core.c src/js.c tests/lmstudio.c -Isrc -lm -o "$out" -O1 -g && "$out"
