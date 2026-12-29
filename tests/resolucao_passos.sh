#!/bin/bash
# The sizes of "Interface resolution": pure functions, no TV and no SDL.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-resolucao-passos"
cc -std=gnu11 -Wall -Wextra -Werror -UNDEBUG tests/resolucao_passos.c -Isrc -o "$out" -O1 && "$out"
