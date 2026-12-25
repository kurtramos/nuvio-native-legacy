#!/bin/bash
# A janela do video entre a caixa da pagina do LegacyTube, a tela cheia e o
# canto: as funcoes de verdade do src/player.c, com o video de mentira.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ltpagina-janela.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
python3 - "$work/partes.h" <<'PY'
from pathlib import Path
import sys
s = Path('src/player.c').read_text(encoding='utf-8')
def funcao(assinatura):
    ini = s.index('\n' + assinatura + '(') + 1
    while s[s.index(')', ini):][:3].rstrip() == ');':   # so a declaracao
        ini = s.index('\n' + assinatura + '(', ini) + 1
    fim = s.index('{', ini) + 1
    nivel = 1
    while nivel:
        nivel += (s[fim] == '{') - (s[fim] == '}')
        fim += 1
    return s[ini:fim]
Path(sys.argv[1]).write_text('\n'.join(funcao(f) for f in (
    'static float aspectoQuadro', 'static PlrRect miniDestino', 'static void aplicarAspecto',
    'static PlrRect telaCheia', 'static void janelaMandar', 'static void janelaAnimar',
    'static void janelaAnimarPagina', 'static void janelaPasso', 'int player_janela_animando',
    'void player_pagina_caixa', 'int player_para_pagina', 'int player_pagina_para_canto',
    'void player_restaurar')) + '\n', encoding='utf-8')
PY
cc -Wall -Wextra -Wno-unused-function -I"$work" tests/ltpagina_janela.c -o "$work/t" -O1 -g -lm && "$work/t"
