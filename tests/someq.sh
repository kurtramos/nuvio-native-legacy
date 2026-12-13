#!/bin/bash
# Equalizador do Legacy+ (src/someq.c): predefinicoes, curva, vetor e arquivo.
set -eu
cd "$(dirname "$0")/.."
cc -Wall -Wextra src/someq.c tests/someq.c -Isrc -o /tmp/nuvio-someq-tests -O1 -g -lm
/tmp/nuvio-someq-tests
