#!/bin/bash
# A TECLA MENU DO ANDROID: o controle manda Menu e Guia como F10 (NuvioActivity.kt). Quem le
# SDLK_MENU tem de ler SDLK_F10 no mesmo lugar, senao a tecla que o app promete ("OK ou Menu abre
# o menu") nao faz nada na TV. Fora a LegacyMusic classica: la o app.c abre o guia antes.
set -eu
cd "$(dirname "$0")/.."
python3 - "${FONTES:-src}" <<'PY'
from pathlib import Path
import re, sys
kt = Path('android/app/src/main/java/space/nuvio/nativelegacy/NuvioActivity.kt').read_text(encoding='utf-8')
assert re.search(r'KEYCODE_GUIDE, KeyEvent\.KEYCODE_MENU -> KeyEvent\.KEYCODE_F10', kt), 'o Menu do controle ja nao chega como F10: rever este teste'
ruins = lidos = 0
for f in sorted(Path(sys.argv[1]).glob('*.c')) + sorted(Path(sys.argv[1]).glob('*.inc')):
    if f.name == 'lmusicaui.c': continue
    ls = f.read_text(encoding='utf-8').replace('\r\n', '\n').split('\n')
    for i, l in enumerate(ls):
        if 'SDLK_MENU' not in l.split('//')[0]: continue
        lidos += 1
        if not any('SDLK_F10' in x.split('//')[0] for x in ls[max(0, i - 1):i + 2]):
            ruins += 1
            print('FALHA: %s:%d le SDLK_MENU e nao SDLK_F10: %s' % (f.name, i + 1, l.strip()[:110]))
        # Segurada, a tecla repete: quem abre um menu com ela so ouve o primeiro toque.
        if re.search(r'if \(.*SDLK_MENU.*SDLK_F10', l) and 'repeat' not in ''.join(ls[i:i + 3]):
            ruins += 1
            print('FALHA: %s:%d abre um menu a cada repeticao da tecla: %s' % (f.name, i + 1, l.strip()[:110]))
# A regra do app.c (F10 abre o guia) deixa a tecla passar com video na tela, na pagina ou no canto.
app = (Path(sys.argv[1]) / 'app.c').read_text(encoding='utf-8').replace('\r\n', '\n')
i = app.index('if (e->type == SDL_KEYDOWN && e->key.keysym.sym == SDLK_F10 &&')
regra = app[i:app.index('{', i)]
for precisa in ('!player_aberto()', '!player_mini_video_ativo()'):
    if precisa not in regra: ruins += 1; print('FALHA: app.c, F10 abre o guia sem olhar ' + precisa)
if app.index('if (mv_aberto()) { mv_evento(e); return; }') > i: ruins += 1; print('FALHA: app.c, o guia passa na frente da multivisao')
# The blue key must not arrive as the letter S: typing "s" in a search box opened Sense.
assert not re.search(r'-> KeyEvent\.KEYCODE_S\b', kt) and 'KEYCODE_BOOKMARK -> KeyEvent.KEYCODE_BOOKMARK' in kt, 'the blue key arrives as a letter'
main = (Path(sys.argv[1]) / 'main.c').read_text(encoding='utf-8')
assert re.search(r'SDLK_AC_BOOKMARKS\) \{\s*e->key\.keysym\.sym = SDLK_s; e->key\.keysym\.scancode = \(SDL_Scancode\)NV_SCANCODE_BLUE', main), 'main.c no longer makes Bookmark the blue key'
assert lidos >= 6, 'poucas leituras da tecla Menu: %d' % lidos
if ruins: sys.exit(1)
print('tecla_menu: ok (%d leituras)' % lidos)
PY
