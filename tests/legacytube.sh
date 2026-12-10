#!/bin/bash
# LegacyTube (src/legacytube_texto.c): JSON da extracao e trechos do SponsorBlock.
set -eu
cd "$(dirname "$0")/.."
cc -Wall -Wextra src/legacytube_texto.c src/js.c tests/legacytube.c -Isrc -o /tmp/nuvio-legacytube-tests -O1 -g
/tmp/nuvio-legacytube-tests
