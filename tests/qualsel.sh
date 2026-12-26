#!/bin/bash
# Quality badges: which ones show, which are faded, and the state of the line.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-qualsel"
cc -Wall -Wextra -Werror src/qualsel.c tests/qualsel.c -Isrc -o "$out" -O1 && "$out"
