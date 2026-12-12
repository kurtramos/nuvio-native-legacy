#!/bin/bash
# Rodizio dos links de um jogo (src/rodizio.h): proxima com volta, fim cedo.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-rodizio-tests"
cc -Wall -Wextra tests/rodizio.c -Isrc -o "$out" -O1 -g -lm
"$out"
