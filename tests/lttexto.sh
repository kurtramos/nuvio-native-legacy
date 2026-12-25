#!/bin/bash
# O texto livre do LegacyTube (src/lttexto.c): comentarios e descricao em linhas.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-lttexto"
cc -Wall -Wextra tests/lttexto.c -Isrc -lm -o "$out" -O1 -g && "$out"
