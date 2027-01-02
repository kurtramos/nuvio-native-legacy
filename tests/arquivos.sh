#!/bin/bash
# My Files: what a video is, from its name.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-arquivos"
cc -D_GNU_SOURCE -Wall -Wextra -Werror src/arquivos.c src/js.c tests/arquivos.c -Isrc -o "$out" -O1 -lm && "$out"
