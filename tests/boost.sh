#!/bin/bash
# Legacy+ Boost: what it keeps, what it puts back, boost.txt and when it may be suggested.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-boost"
cc -Wall -Wextra -Werror -Wno-format-extra-args src/boostregra.c tests/boost.c -Isrc -lm -o "$out" -O1 -g && "$out"
