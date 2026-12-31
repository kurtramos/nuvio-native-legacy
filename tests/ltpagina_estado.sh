#!/bin/bash
# O estado Pausar/Continuar e o avanco de um video do LegacyTube quando ele sai da tela cheia para a
# pagina dele ou para o canto, e quando o sistema o para (Home). As funcoes de verdade do
# src/player.c, com o video de mentira (as regras do NvPlayer.kt).
set -euo pipefail
cd "$(dirname "$0")/.."
work=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ltpagina-estado.XXXXXXXX")
trap 'rm -rf "$work"' EXIT
python3 - "$work/partes.h" "${FONTES:-src}/player.c" <<'PY'
from pathlib import Path
import re, sys
s = Path(sys.argv[2]).read_text(encoding='utf-8').replace('\r\n', '\n')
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
# O corpo de player_atualizar: do passo da janela ate o fim do trecho que vale fora da tela cheia, e
# a unica linha que acerta o estado com ela aberta. Nada antes disso mexe em `tocando`.
ip = s.index('\nvoid player_atualizar(float dt, Uint32 agora) {')
at = s[ip:s.index('\n}\n', s.index('    tocando = video_tocando();', ip))]
i = at.index('  janelaPasso(agora);\n')
f = at.index('  if (!aberto) return;\n', i)
assert not re.search(r'(?<![A-Za-z_])tocando\s*=[^=]', re.sub(r'//[^\n]*|/\*.*?\*/', '', at[:i], flags=re.S)), 'o estado muda antes do passo da janela'
assert at.count('tocando = video_tocando();') == 1
fora = 'static void foraDaTelaCheia(Uint32 agora) {\n' + at[i:f] + '}\n'
Path(sys.argv[1]).write_text('static void terminarSalto(void);\n' + '\n'.join(funcao(x) for x in (
    'static float aspectoQuadro', 'static PlrRect miniDestino', 'static void aplicarAspecto',
    'static PlrRect telaCheia', 'static void janelaMandar', 'static void janelaAnimar',
    'static void janelaAnimarPagina', 'static void janelaPasso', 'int player_janela_animando',
    'int   player_pausado', 'int  player_tocando_agora', 'static void alternarTocando',
    'void player_mini_alternar_pausa', 'static void iniciarSalto', 'static void terminarSaltoEm', 'static void terminarSalto',
    'static void avancoAntesDeSair', 'int player_minimizar_video',
    'void player_pagina_caixa', 'int player_para_pagina', 'int player_pagina_para_canto',
    'void player_restaurar')) + '\n' + fora, encoding='utf-8')
PY
cc -Wall -Wextra -Wno-unused-function -Wno-unused-variable -I"$work" tests/ltpagina_estado.c -o "$work/t" -O1 -g -lm && "$work/t"
