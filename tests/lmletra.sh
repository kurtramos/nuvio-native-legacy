#!/bin/bash
# Letra da LegacyMusic (src/lmletra_texto.c): limpar o titulo, LRC e LRCLIB.
set -eu
cd "$(dirname "$0")/.."
cc -Wall -Wextra src/lmletra_texto.c src/js.c tests/lmletra.c -Isrc -lm -o /tmp/nuvio-lmletra-tests -O1 -g
/tmp/nuvio-lmletra-tests
