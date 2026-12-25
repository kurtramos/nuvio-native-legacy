#!/bin/bash
# Painel de links dos jogos (src/jogos_texto.c): link de outro esporte ou de
# evento encerrado ("Outros canais") e linha de aviso do addon ("Tip: ...").
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-linksordem"
cc -Wall -Wextra -Werror src/jogos_texto.c tests/linksordem.c -Isrc -lm -o "$out" -O1 -g && "$out"
