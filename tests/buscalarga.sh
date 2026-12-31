#!/bin/bash
# A film's add-on search is let go when a channel, a match link or a clip opens: the channel does
# not wait for it, and its late answers never enter the new list. The real search code of
# src/addons.c; the add-ons, the thread and the list are stand-ins. No network.
#
#   bash tests/buscalarga.sh
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-buscalarga.XXXXXX")
trap 'rm -rf "$dir"' EXIT
FONTES="${FONTES:-src}"      # para provar que o teste ve um defeito antigo
python3 - "$FONTES" "$dir/busca.inc" <<'PY'
import sys
ler = lambda p: open(sys.argv[1] + '/' + p, encoding='utf-8').read()
def bloco(t, assinatura):
    i = t.index('\n' + assinatura) + 1
    p = t.index('{', i); n, f = 1, p + 1
    while n:
        n += (t[f] == '{') - (t[f] == '}'); f += 1
    return t[i:f]
a = ler('addons.c')
i = a.index('static _Atomic AddEstado estado = ADD_PARADO;'); f = a.index('static void dispararBusca(void);', i)
partes = [a[i:f], 'static void dispararBusca(void);\nstatic void progDrenar(void);']
i = a.index('#define ADD_EXTRA_MAX 400'); f = a.index('\n// O nome do manifesto', i)
partes.append(a[i:f])
for s in ('static void progLimpar(void) {', 'static int mesmaIdentidadeBusca(', 'static int escopoAindaAtual(', 'static int alvoVod(void) {', 'static int idOpaco(',
          'AddEstado addons_estado(void) {', 'static void progDrenar(void) {', 'static void progRepublicar(void) {',
          'int addons_busca_parcial(void) {'):
    partes.append(bloco(a, s))
i = a.index('typedef struct {\n  char id[64], tipo[16], base[NV_ADDON_URL_MAX];\n  FontecacheEscopo escopo;')
partes.append(a[i:a.index('} PedidoBusca;', i)] + '} PedidoBusca;')
for s in ('static int cancelarBusca(void *u) {', 'static void dispararBusca(void) {', 'static void buscarPedido('):
    partes.append(bloco(a, s))
i = a.index('void addons_buscar(const char *imdb'); f = a.index('void addons_encerrar(void) {', i)
partes.append(a[i:f])
open(sys.argv[2], 'w', encoding='utf-8').write('\n'.join(partes) + '\n')
# Quem abre com lista propria larga a busca antes de publicar a sua.
app, faltam = ler('app.c'), 0
for s, lista in (('static void tocarCanal(const CatItem *it) {', 'aguardandoFonte = 1;'),
                 ('static void castTocarExato(', 'stream_definir_lista(s, 1);'),
                 ('static void tocarClipeEspn(', 'stream_definir_lista(&s, 1);'),
                 ('static void tocarLinkDoJogo(int entrada, int link) {', 'stream_definir_lista(l, n);')):
    b = bloco(app, s)
    if not 0 <= b.find('addons_busca_largar()') < b.index(lista):
        faltam += 1; print('app.c: "%s" does not let the running search go' % s)
sys.exit(1 if faltam else 0)
PY
cc -std=gnu11 -O1 -g -Isrc -I"$dir" -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable \
  tests/buscalarga.c -lm -o "$dir/teste"
"$dir/teste"
