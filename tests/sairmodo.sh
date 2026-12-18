#!/bin/bash
# Ao sair de um video (mini player): a parte pura (src/sairmodo.c).
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-sairmodo"
cc -Wall -Wextra src/sairmodo.c tests/sairmodo.c -Isrc -o "$out" -O1 -g && "$out"
