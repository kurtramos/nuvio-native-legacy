#!/bin/sh
set -e
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-lmfilme"
cc -std=gnu11 -Wall -Wextra -Werror -UNDEBUG tests/lmfilme.c -Isrc -o "$out" -O1 -lm && "$out"
