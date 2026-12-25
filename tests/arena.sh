#!/bin/bash
# Legacy Arena (src/arena_texto.c): ESPN JSON, deteccao de gol, casamento IPTV e preferencias.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-arena"
cc -Wall -Wextra -Werror src/arena_texto.c src/jogos_texto.c src/js.c tests/arena.c -Isrc -lm -o "$out" -O1 -g && "$out"
