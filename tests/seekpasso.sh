#!/bin/bash
# Passo do avanco (src/seekpasso.h): indice -> segundos, parametros do gesto e o rotulo.
set -eu
cd "$(dirname "$0")/.."
out="${TMPDIR:-/tmp}/nuvio-seekpasso"
cc tests/seekpasso.c -o "$out" -O1 -g -Wall -lm && "$out"
