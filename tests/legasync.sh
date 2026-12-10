#!/bin/bash
# LegaSync (src/legasync_texto.c): nomes da Live TV entre perfis e impressao digital.
set -eu
cd "$(dirname "$0")/.."
cc -Wall -Wextra src/legasync_texto.c tests/legasync.c -Isrc -o /tmp/nuvio-legasync-tests -O1 -g
/tmp/nuvio-legasync-tests
