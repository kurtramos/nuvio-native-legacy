#!/bin/bash
# Sounds when moving: the samples themselves.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-somnav"
cc -Wall -Wextra -Werror src/somnav.c tests/somnav.c -Isrc -o "$out" -O1 -lm && "$out"
