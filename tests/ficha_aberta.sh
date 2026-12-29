#!/bin/bash
# The open title keeps its synopsis when the Home rows are rebuilt under it (tests/ficha_aberta.c).
set -euo pipefail
cd "$(dirname "$0")/.."
bin="${TMPDIR:-/tmp}/nuvio-ficha-aberta"
cc src/catalogo.c src/cwordem.c tests/ficha_aberta.c src/cotacat.c \
  src/js.c src/metaep.c src/metaprov.c src/colecoes.c src/redeurl.c src/catordem.c src/artefontes.c \
  -Isrc -I/opt/homebrew/include -L/opt/homebrew/lib -o "$bin" -O1 -g -pthread -lSDL2 -lm -Wall -Wno-deprecated-declarations -Wno-macro-redefined
"$bin"
