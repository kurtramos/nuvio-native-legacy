#!/bin/bash
# Movimento da LegacyMusic (src/lmanim.c): curvas, equalizador e cores da capa.
set -eu
cd "$(dirname "$0")/.."
cc -Wall -Wextra src/lmanim.c tests/lmanim.c -Isrc -o /tmp/nuvio-lmanim-tests -O1 -g -lm
/tmp/nuvio-lmanim-tests
