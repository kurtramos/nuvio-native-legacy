#!/bin/bash
# What the person keeps in LegacyMusic's third look.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-lmcol"
cc -std=gnu11 -Wall -Wextra -Werror -UNDEBUG src/lmcol.c tests/lmcol.c -Isrc -o "$out" -O1 && "$out"
