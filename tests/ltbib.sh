#!/bin/bash
# Biblioteca do LegacyTube (src/ltbib.c): historico, Assistir depois, inscricoes, arquivo.
set -eu
cd "$(dirname "$0")/.."
cc -Wall -Wextra src/ltbib.c tests/ltbib.c -Isrc -o /tmp/nuvio-ltbib-tests -O1 -g
/tmp/nuvio-ltbib-tests
