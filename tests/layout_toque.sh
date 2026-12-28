#!/bin/sh
set -e
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-layout_toque"
cc -std=gnu11 -Wall -Wextra -Werror -UNDEBUG tests/layout_toque.c src/layout.c -Isrc -o "$out" -O1 -lm && "$out"
