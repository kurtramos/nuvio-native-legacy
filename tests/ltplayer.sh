#!/bin/bash
# O player do LegacyTube, parte pura (src/ltplayer.c): extras, comentarios, votos, storyboard.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-ltplayer"
cc -Wall -Wextra src/ltplayer.c src/js.c tests/ltplayer.c -Isrc -lm -o "$out" -O1 -g && "$out"
