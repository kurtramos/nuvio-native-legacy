#!/bin/bash
# The Stadium of the Legacy Arena (src/arcena.c): only the sums, no window.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-arcena"
cc -Wall -Wextra -Werror -DARCENA_SO_CONTAS src/arcena.c tests/arcena.c -Isrc -lm -o "$out" -O1 -g && "$out"
