#!/bin/bash
# LegacyTube (src/legacytube_texto.c): the JSON of the extraction, the SponsorBlock segments, and
# when a video that stopped gets another source (the lines of src/legacytube.c that decide it).
# Then a video given up while it was still opening, with the request thread of src/legacytube.c.
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-legacytube.XXXXXX")
trap 'rm -rf "$dir"' EXIT
python3 - "$dir" <<'PY'
import sys
s = open('src/legacytube.c', encoding='utf-8').read().replace('\r\n', '\n')
def tira(de, ate, depois=0):
    i = s.index(de, depois)
    return s[i:s.index(ate, i) + len(ate)]
i = s.index('      Uint32 ag = SDL_GetTicks();\n      int cod = video_erro_codigo(), acao;')
open(sys.argv[1] + '/parou.inc', 'w', encoding='utf-8').write(s[i:s.index('      if (acao == LT_RENOVA) {', i)])
open(sys.argv[1] + '/pedido.inc', 'w', encoding='utf-8').write('\n'.join((
    tira('static struct {\n  int pronto, falhou, resolvendo', '} pend;\n'),
    tira('static void textoJson(const char *json, const char *chave, char *dst, size_t n) {', '\n}\n'),
    tira('typedef struct {\n  int modo, doInicio, qualidade', '} Tocar;\n'),
    # o teste espera por aqui: o fio ja entregou o que tinha
    tira('static void *fioTocar(', '\n}\n').replace('free(t);\n  return NULL;', 'free(t);\n  teste_fim();\n  return NULL;'),
    tira('static int disparar(', '\n}\n'),
    tira('int legacytube_recusado(LtItem *it) {', '\n}\n'),
    tira('int legacytube_abrindo(void) {', '\n}\n'),
    'static Uint32 esperaCatAte;\n' + tira('int legacytube_abertura_cancelar(void) {', '\n}\n'))))
PY
cc -Wall -Wextra src/legacytube_texto.c src/js.c tests/legacytube.c -Isrc -I"$dir" -o "$dir/teste" -O1 -g -lm
"$dir/teste"
cc -Wall -Wextra src/legacytube_texto.c src/js.c src/ltplayer.c src/ltfiltro.c src/ltbib.c tests/legacytube_cancelar.c \
   -Isrc -I"$dir" -o "$dir/cancelar" -O1 -g -lpthread -lm
"$dir/cancelar"
