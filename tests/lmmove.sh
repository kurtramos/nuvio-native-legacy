#!/bin/sh
set -e
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-lmmove"
cc -std=gnu11 -Wall -Wextra -Werror -UNDEBUG tests/lmmove.c -Isrc -o "$out" -O1 -lm && "$out"
