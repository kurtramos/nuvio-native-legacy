#!/bin/bash
# LegacyTube, pular e limpar / feed e abas (src/ltfiltro.c): SponsorBlock,
# filtros do feed, abas, DeArrow e as listas da biblioteca (src/ltbib.c).
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-ltfiltro"
cc -Wall -Wextra src/ltfiltro.c src/ltbib.c src/legacytube_texto.c src/js.c tests/ltfiltro.c -Isrc -lm -o "$out" -O1 -g && "$out"
