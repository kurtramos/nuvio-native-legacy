#!/bin/bash
# Contas Google por servico (src/lgdcontas.c): indice, migracao, troca e duplicatas.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-lgdcontas"
cc -Wall -Wextra src/lgdcontas.c tests/lgdcontas.c -Isrc -o "$out" -O1 -g && "$out"
