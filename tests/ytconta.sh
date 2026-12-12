#!/bin/bash
# Conta do YouTube (src/ytconta_texto.c): escopos, erros, paginas da API, cache e mescla das inscricoes.
set -eu
cd "$(dirname "$0")/.."
cc -Wall -Wextra src/ytconta_texto.c src/ltbib.c src/js.c tests/ytconta.c -Isrc -o /tmp/nuvio-ytconta-tests -O1 -g -lm
/tmp/nuvio-ytconta-tests
