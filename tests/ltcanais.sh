#!/bin/bash
# A grade dos canais do LegacyTube (src/ltcanais.c).
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ltcanais.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
cc -Wall -Wextra src/ltcanais.c src/ltfiltro.c src/ltbib.c src/legacytube_texto.c src/js.c tests/ltcanais.c -Isrc -lm -o "$work/t" -O1 -g && "$work/t"
