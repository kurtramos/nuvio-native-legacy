#!/bin/bash
# Jogos (src/jogos_texto.c): canal x jogo, lados, mesmo jogo entre addons, hora.
set -eu
cd "$(dirname "$0")/.."
cc -Wall -Wextra src/jogos_texto.c tests/jogos.c -Isrc -lm -o /tmp/nuvio-jogos-tests -O1 -g
/tmp/nuvio-jogos-tests
