#!/bin/sh
set -e
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-descanso-musica"
cc -std=gnu11 -UNDEBUG -DDESCANSO_SEM_GFX -DESMAECER_SEM_GFX src/descanso.c src/esmaecer.c tests/descanso_musica.c -Isrc -o "$out" -O1 -lm && "$out"
