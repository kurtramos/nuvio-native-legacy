#!/bin/bash
# Franchise road maps: engine and ready lists.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-rotas"
cc -Wall -Wextra -Werror src/rotas.c tests/rotas.c -Isrc -o "$out" -O1 && "$out"
