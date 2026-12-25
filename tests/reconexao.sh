#!/bin/bash
export TMPDIR="${TMPDIR:-/tmp}"
TMPDIR="${TMPDIR%/}"
# Reconexao quando a rede cai no meio do video (src/video_reconexao.h).
set -eu
cd "$(dirname "$0")/.."
cc -O1 -g -Wall -Wextra -Werror tests/reconexao.c -lm -o ${TMPDIR:-/tmp}/nuvio-reconexao-tests
${TMPDIR:-/tmp}/nuvio-reconexao-tests
# O passo de verdade do video_bombear (src/video_android.c) com um ao vivo: a posicao dentro da
# janela fica no lugar, e uma pausa curta depois de uma queda nao pode contar como outra queda.
d=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-reconexao.XXXXXX")
trap 'rm -rf "$d"' EXIT
python3 - "$d/passo.inc" "${FONTES:-src}/video_android.c" <<'PY'
import sys
s = open(sys.argv[2], encoding='utf-8').read().replace('\r\n', '\n')
i = s.index('  if (prontoLoad && pos > 0.5) reconIniciou = 1;\n')
open(sys.argv[1], 'w', encoding='utf-8').write(s[i:s.index('#ifdef NV_AND_DOADOR\n  NV_PASSO("video: doaBombearTudo")', i)])
PY
cc -O1 -g -Wall -Wextra -Isrc -I"$d" tests/reconexao_vivo.c -lm -o "$d/vivo"
"$d/vivo"
