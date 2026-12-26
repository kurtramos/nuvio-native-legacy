#!/bin/bash
# The artist, album and search pages of LegacyMusic's third look.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-lmpag"
cc -std=gnu11 -Wall -Wextra -Werror -UNDEBUG src/lmpag.c src/js.c tests/lmpag.c -Isrc -lpthread -o "$out" -O1 && "$out"
