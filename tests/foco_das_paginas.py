#!/usr/bin/env python3
"""O FOCO DAS PAGINAS DO LEGACY+ (gfx.h, GFX_FOCO_NOSSO).

O estilo de foco da 2.1 (branco ou discreto) troca aneis e placas coloridas na app inteira. As
paginas do Legacy+ foram desenhadas com o anel e a cor viva: cada uma e desenhada dentro de
GFX_FOCO_NOSSO, e o player so muda de foco com o visual V2.

  python3 tests/foco_das_paginas.py
"""
import os, re, sys

R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
PAGINAS = '''legacytubeui_desenhar legacytubeui_faixa_desenhar lmui_desenhar jogosui_desenhar ltmenu_desenhar
verdepois_desenhar rotasui_desenhar rotasui_fim_desenhar mv_desenhar boost_desenhar botoesui_desenhar miniask_desenhar
lmilha_desenhar castui_desenhar dvrui_desenhar lmaddontela_desenhar visualtela_desenhar eqtela_desenhar
lmnovo_descanso_desenhar'''.split()
ONDE = ('app.c', 'ajustes.c', 'descanso.c', 'main.c', 'player.c')
falhas = []


def ler(nome):
    with open(os.path.join(R, 'src', nome), encoding='utf-8') as f:
        return re.sub(r'//[^\n]*', '', f.read())


vistas = {p: 0 for p in PAGINAS}
for nome in ONDE:
    for n, linha in enumerate(ler(nome).split('\n'), 1):
        if re.match(r'\s*(extern|static|void|int|float)\b', linha):
            continue   # declaracao ou definicao
        for p in PAGINAS:
            for m in re.finditer(r'\b' + p + r'\s*\(', linha):
                vistas[p] += 1
                antes = linha[:m.start()]
                k = antes.rfind('GFX_FOCO_NOSSO(')
                if k < 0 or antes.count('(', k) - antes.count(')', k) < 1:
                    falhas.append(f'src/{nome}:{n}: {p} sem GFX_FOCO_NOSSO')
for p, n in vistas.items():
    if not n:
        falhas.append(f'{p}: ninguem a desenha; o nome mudou?')

app = ler('app.c')
m = re.search(r'ajustes_player_foco = [^;]*player_visivel\(\)[^;]*;', app)
if not m or 'ajustes_player_design()' not in m.group(0):
    falhas.append('src/app.c: o foco da 2.1 no player nao depende do visual V2')
with open(os.path.join(R, 'src', 'gfx.h'), encoding='utf-8') as f:
    g = f.read()
m = re.search(r'#define GFX_FOCO_NOSSO\(x\)(.*?)while \(0\)', g, re.S)
if not m or not re.search(r'= ajustes_player_foco; ajustes_player_foco = 0;.*\bx;\s*ajustes_player_foco = \w+;', m.group(1), re.S):
    falhas.append('src/gfx.h: GFX_FOCO_NOSSO nao desliga o estilo antes, ou nao o devolve depois')

for f in falhas:
    print('FALHOU:', f)
print('foco_das_paginas:', 'FALHOU' if falhas else 'ok', f'({sum(vistas.values())} desenhos)')
sys.exit(1 if falhas else 0)
