#!/bin/sh
set -e
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-lmnivel"
cc -std=gnu11 -Wall -Wextra -Werror -UNDEBUG -DLMNIVEL_TESTE src/lmnivel.c tests/lmnivel.c -Isrc -o "$out" -O1 -lm -lpthread && "$out"
