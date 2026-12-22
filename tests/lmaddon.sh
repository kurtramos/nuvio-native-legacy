#!/bin/bash
# Addons de musica (src/lmaddon_core.c): link, manifest, busca, stream, a mesma musica e a ficha.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-lmaddon"
cc -Wall -Wextra -Werror src/lmaddon_core.c src/lmstudio_core.c src/js.c tests/lmaddon.c -Isrc -lm -o "$out" -O1 -g && "$out"
