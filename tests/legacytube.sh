#!/bin/bash
# LegacyTube (src/legacytube_texto.c): the JSON of the extraction, the SponsorBlock segments, and
# when a video that stopped gets another source (the lines of src/legacytube.c that decide it).
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-legacytube.XXXXXX")
trap 'rm -rf "$dir"' EXIT
python3 - "$dir/parou.inc" <<'PY'
import sys
s = open('src/legacytube.c', encoding='utf-8').read().replace('\r\n', '\n')
i = s.index('      Uint32 ag = SDL_GetTicks();\n      int cod = video_erro_codigo(), acao;')
open(sys.argv[1], 'w', encoding='utf-8').write(s[i:s.index('      if (acao == LT_RENOVA) {', i)])
PY
cc -Wall -Wextra src/legacytube_texto.c src/js.c tests/legacytube.c -Isrc -I"$dir" -o "$dir/teste" -O1 -g
"$dir/teste"
