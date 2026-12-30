#!/bin/bash
# Channel list and its sheets on phones and tablets, driven by a finger; the TV stays where it was.
#   bash tests/canallista_celular.sh
set -euo pipefail
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-canallista-cel.XXXXXX")
trap 'rm -rf "$dir"' EXIT
cc -std=gnu11 -O1 -g -Wall -Isrc $(sdl2-config --cflags) -DNV_TOUCH_UI -DNV_LINUX_DESKTOP -Wno-unused-function \
  -Wno-deprecated-declarations -Wno-macro-redefined \
  tests/canallista_celular.c src/ponteiro.c src/layout.c -o "$dir/teste" -lSDL2 -lm -lpthread
# A phone, a small tablet (480 dp) and a large one (800 dp): the last two draw everything smaller.
for dp in 0 480 800; do echo "== $dp dp"; NUVIO_TELA_DP=$dp "$dir/teste" | grep -v '^\[ponteiro\]'; done
