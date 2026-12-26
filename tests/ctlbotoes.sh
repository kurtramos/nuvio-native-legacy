#!/bin/bash
# Remote buttons: press, hold, two remotes as one, the file and the way back.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-ctlbotoes"
cc -Wall -Wextra -Werror -Wno-format-extra-args src/ctlbotoes.c tests/ctlbotoes.c -Isrc -o "$out" -O1 -g && "$out"
