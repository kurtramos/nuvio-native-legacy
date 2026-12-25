#!/bin/bash
# "Enviar para a TV" (src/castcripto.c, src/castproto.c): criptografia contra
# os vetores das RFCs, pareamento, pedidos assinados, JSON e arquivo dos pares.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-castproto"
cc -Wall -Wextra -Werror src/castcripto.c src/castproto.c tests/castproto.c -Isrc -lm -o "$out" -O1 -g && "$out"
