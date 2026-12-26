#!/bin/sh
set -e
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-lmvisual"
cc -std=gnu11 -Wall -Wextra -Werror -UNDEBUG src/lmvisual.c tests/lmvisual.c -Isrc -o "$out" -O1 && "$out"
