#!/bin/bash
# As 32 tabelas de idioma pelo caminho que o app usa: ordem, alinhamento e letra
# solta (uma chave "J" trocava a inicial de um nome e a tecla J por "GP"). Sem SDL
# nem GL: do ajustes.h o idioma.c so usa ajustes_idioma(). O tests/i18n.sh faz o
# mesmo com o SDL instalado e ainda varre os fontes.
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-idioma.XXXXXX")"
trap 'rm -rf "$d"' EXIT
printf '%s\n' '#define NV_AJUSTES_H' 'int ajustes_idioma(void);' 'int ajustes_idioma_ingles(void);' > "$d/ajustes_falso.h"
cc -Wall -include "$d/ajustes_falso.h" tests/idioma.c src/idioma.c -Isrc -lm -o "$d/t" -O1
"$d/t"
python3 tools/idiomas.py
