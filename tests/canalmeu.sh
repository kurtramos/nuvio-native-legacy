#!/bin/bash
# My channels: the grid of the person's own channels.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-canalmeu"
cc -D_GNU_SOURCE -DMC_SO_PURO -Wall -Wextra -Werror src/canalmeu.c src/js.c tests/canalmeu.c -Isrc -o "$out" -O1 -lm && "$out"
