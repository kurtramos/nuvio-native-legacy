#!/bin/bash
# Canais gratuitos do iptv-org: caminhos e URLs das listas (src/iptvorg.c).
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-iptvorg"
cc -Wall -Wextra -Werror src/iptvorg.c tests/iptvorg.c -Isrc -lm -o "$out" -O1 -g && "$out"
