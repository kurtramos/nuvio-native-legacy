#!/bin/bash
# LegacyMusic covers: the sharp address for each size.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-lmcapa"
cc -Wall -Wextra -Werror src/lmcapa.c tests/lmcapa.c -Isrc -o "$out" -O1 -lm && "$out"
