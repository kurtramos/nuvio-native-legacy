#!/bin/bash
# De quem e a lista de fontes: um canal aberto por cima da pagina de um filme nunca toca no Play
# desse filme nem aparece na folha de Fontes dele, e uma busca largada no meio nao deixa meia lista
# em nome do filme. A busca (addons.c), o carimbo da lista (streams.c), os canais, o Play e o botao
# Fontes (app.c) sao os de verdade; rede, add-ons, player e tela sao dublados.
#
#   bash tests/canal_lista.sh
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-canallista.XXXXXX")
trap 'rm -rf "$dir"' EXIT
FONTES="${FONTES:-src}"      # para provar que o teste ve um defeito antigo
python3 - "$FONTES" "$dir" <<'PY'
import sys
fontes, dst = sys.argv[1:3]
ler = lambda p: open(fontes + '/' + p, encoding='utf-8').read().replace('\r\n', '\n')
def bloco(t, assinatura):
    i = t.index('\n' + assinatura) + 1
    p = t.index('{', i); n, f = 1, p + 1
    while n:
        n += (t[f] == '{') - (t[f] == '}'); f += 1
    return t[i:f]
def por(nome, partes): open(dst + '/' + nome, 'w', encoding='utf-8').write('\n'.join(partes) + '\n')
# A busca, inteira, como em tests/buscalarga.sh.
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
for s in ('static int cancelarBusca(void *u) {', 'static void dispararBusca(void) {', 'void addons_definir_origem(const char *base) {',
          'static void buscarPedido('):
    partes.append(bloco(a, s))
i = a.index('void addons_buscar(const char *imdb'); f = a.index('void addons_encerrar(void) {', i)
partes.append(a[i:f])
por('busca.inc', partes)
# O carimbo da lista.
s = ler('streams.c')
carimbo = 'snprintf(alvoLista, sizeof alvoLista, "%s", alvoPedido);'
assert s.count(carimbo) == 1, 'o carimbo da lista mudou: rever este teste'
partes = ['#define CARIMBO ' + carimbo, bloco(s, 'void stream_definir_alvo(const char *id) {'), bloco(s, 'int stream_lista_do_alvo(const char *id) {')]
if 'int stream_alvo_atendido(' in s: partes.append(bloco(s, 'int stream_alvo_atendido('))
por('lista.inc', partes)
# Os canais, o Play e o botao Fontes da pagina.
p = ler('app.c')
partes = ['static char paginaAlvo[64];']
if 'static void definirListaDoCanal(' in p: partes.append(bloco(p, 'static void definirListaDoCanal('))
partes.append('#define XT_VARIANTES_MAX 3')
for s in ('static void ultimoCanalDefinir(', 'static void alvoPlayer(char *alvo, size_t tam) {', 'static void renovarListaDoPlayer(void) {',
          'static int montarCanalStalker(const char *id, const char *url) {', 'static int resolverCanalXtream(void) {',
          'static int resolverCanalM3u(void) {', 'static void tocarCanal(const CatItem *it) {'):
    partes.append(bloco(p, s))
i = p.index('if (detail_pediu_fontes()) {')
b = '\n' + p[i:p.index('\n    }\n', i) + 7]
b = b[:b.index('      idBaseDoTitulo(base')]
partes.append('static void botaoFontes(void) {\n' + b + '      stream_folha_abrir();\n    }\n}')
por('app.inc', partes)
PY
cc ${CFLAGS_TESTE:-} -std=gnu11 -O1 -g -Isrc -I"$dir" -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable \
  tests/canal_lista.c -lm -o "$dir/teste"
"$dir/teste"
