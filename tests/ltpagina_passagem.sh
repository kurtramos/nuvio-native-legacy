#!/bin/bash
# A pagina do video do LegacyTube e quem passa por cima dela: um titulo aberto pela busca rapida,
# o dedo durante a contagem do "A seguir", VOLTAR no "Abrindo…" e o trailer de um filme. As funcoes
# de verdade de src/app.c, legacytubeui.c, player.c e detail.c, com o video de mentira.
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ltpagina-passagem.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
python3 - "$work" <<'PY'
from pathlib import Path
import re, sys
def ler(p): return Path(p).read_text(encoding='utf-8').replace('\r\n', '\n')
def funcao(s, assinatura):
    ini = s.index('\n' + assinatura + '(') + 1
    while s[s.index(')', ini):][:3].rstrip() == ');':   # so a declaracao
        ini = s.index('\n' + assinatura + '(', ini) + 1
    fim = s.index('{', ini) + 1
    nivel = 1
    while nivel:
        nivel += (s[fim] == '{') - (s[fim] == '}')
        fim += 1
    return s[ini:fim]
def trecho(s, de, ate):
    i = s.index(de)
    return s[i:s.index(ate, i) + len(ate)]
out = Path(sys.argv[1])
s = ler('src/player.c')
(out / 'player.h').write_text('\n'.join(funcao(s, f) for f in (
    'static float aspectoQuadro', 'static PlrRect miniDestino', 'static void aplicarAspecto',
    'static PlrRect telaCheia', 'static void janelaMandar', 'static void janelaAnimar',
    'static void janelaAnimarPagina', 'static void janelaPasso',
    'void player_pagina_caixa', 'int player_para_pagina', 'int player_pagina_para_canto',
    'void player_restaurar')) + '\n', encoding='utf-8')
s = ler('src/app.c')
(out / 'app.h').write_text('\n'.join(funcao(s, f) for f in (
    'static int ltPaginaNaTela', 'static int ltCoberta', 'static void ltDestinoDoCanto',
    'static void ltPaginaPasso')) + '\n', encoding='utf-8')
s = ler('src/legacytubeui.c')
(out / 'ui.h').write_text('static int coberta;\n' + '\n'.join(funcao(s, f) for f in (
    'void legacytubeui_coberta', 'static void fecharPagina', 'static int noAr', 'static void tocarItem',
    'static void tocarProximo', 'static void seguirVideo', 'static void toquePagina')) +
    '\nstatic void contagem(Uint32 agora) {\n' +
    re.search(r'\n(  if \(!legacytube_\w+\(\)\) abrindoId\[0\] = 0;)', s).group(1) + '\n' +
    trecho(s, '  if (pag.contaFim && coberta)', 'tocarProximo(1);\n') + '}\n', encoding='utf-8')
s = ler('src/detail.c')
cond = trecho(s, '    if (!trailer_aberto() && !trailerTentado', 'ajustes_trailer_auto())')
(out / 'detail.h').write_text(funcao(s, 'static void soltarCanto') + '\n' + funcao(s, 'static int tocarTrailerCheioSom') + '\n' + funcao(s, 'static int tocarTrailerCheio') +
    '\nstatic int trailerSozinho(Uint32 agora, int topo) {\n' + cond + ' return 1;\n  return 0;\n}\n', encoding='utf-8')
PY
cc -Wall -Wextra -Wno-unused-function -DNV_TRAILERIO -I"$work" tests/ltpagina_passagem.c -o "$work/t" -O1 -g -lm && "$work/t"
