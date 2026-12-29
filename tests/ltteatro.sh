#!/bin/bash
# The sums of the Theatre look of LegacyTube (src/ltteatro.c).
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ltteatro.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
cc -Wall -Wextra -DLTTEATRO_SO_CONTAS src/ltteatro.c tests/ltteatro.c -Isrc -lm -o "$work/t" -O1 -g && "$work/t"
