#!/bin/bash
# When Play starts, with the real decision code of src/app.c: add-ons that answer at different
# times, dead links, links that open and fail, the automatic failover, and what stays behind when a
# film is left with Back (the next film, a channel, a video with its own link). No network, no player.
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-playespera.XXXXXX")
trap 'rm -rf "$dir"' EXIT
python3 - "$dir/app.inc" <<'PY'
import sys
app = open('src/app.c', encoding='utf-8').read()
def bloco(assinatura):
    i = app.index('\n' + assinatura) + 1
    while app[app.index(')', i):][:2] == ');':   # so a declaracao
        i = app.index('\n' + assinatura, i) + 1
    p = app.index('{', i)
    n, f = 1, p + 1
    while n:
        n += (app[f] == '{') - (app[f] == '}')
        f += 1
    return app[i:f]
partes = ['static int fonteJobCancelado(void *u);', app[app.index('typedef struct {\n  _Atomic int estado;'):app.index('} FonteJob;')] + '} FonteJob;\nstatic FonteJob fonteJob;',
          # adaptive quality is not in this test: the same empty pair src/app.c has without it
          'static void renovarPrazoAdaptavel(void) {}', 'static int menorNaoAbriu(void) { return 0; }']
for s in ('static Uint32 inicioPrazoFonte(void) {',
          'static OrigemPedidoFonte origemPedidoFonte(',
          'static int jobDeEntradaVOD(',
          'static int jobDeTrocaVOD(',
          'static void largarFonteParcial(',
          'static void limparTrocaCurta(',
          'static int trocaCurtaPendente(',
          'static int origemCurtaMudou(',
          'static int trocaCurtaValida(',
          'static void encerrarPedidoVencido(',
          'static void recusarTrocaCurta(',
          'static void encerrarRecuperacaoVencida(',
          'static int fonteParcialValida(',
          'static int adotarPoliticaFonte(',
          'static int memoriaParaReabrir(',
          'static int recuperacaoVencida(',
          'static void registrarFalhaVOD(',
          'static int validarOrigemVOD(',
          'static int validarOrigemEntregaVOD(',
          'static int origemCurtaRespondeu(',
          'static void confirmarTrocaCurta(',
          'static void validarEntregaVOD(',
          'static int descartarFonteJobVencido(',
          'static int politicaPodeRetomar(',
          'static int pedirFonteJobNaOrigem(',
          'static void retomarPoliticaFonte(',
          'static int falhaTemSaida(',
          'static int travadaTemProxima(',
          'static int decisaoParcialPronta(',
          'static void iniciarPoliticaAutomatica(', 'static double posicaoRecuperacaoVOD(', 'static int esperarRecuperacaoVOD(void) {',
          'static void retentarFonteTocada(', 'static void concluirProximaVOD(', 'static int autoParcialPronto(void) {', 'static void *escolherFonte(', 'static void *escolherProximaVOD(',
          'static int fonteJobCancelado(', 'static void *escolherFonteFalha(', 'static unsigned novaGeracaoFonte(',
          'static void limparFontePendente(', 'static void limparFonteVOD(void) {', 'static int listaCompletaAgora(',
          'static int podeVirFonte(', 'static int iniciarFonteJob(', 'static int pedirFonteJob(',
          'static int iniciarPoliticaFonte(', 'static void processarFonteJob(void) {', 'static void cancelarFonteSeSaiu(void) {',
          'static int aberturaVencida(Uint32 desde) {', 'static int pedirProximaFonteVOD(', 'static int esperarOutrosAddons(', 'static void tentarProximaFonteVOD(void) {'):
    partes.append(bloco(s))
i = app.index('  if (aguardandoFonte == 1 &&')
f = app.index('\n  // Fonte de canal que nao abre', i)
partes.append('static void decidirFonte(void) {\n  FonteFalhaSessao *previaFonte = NULL;\n' + app[i:f] + '\n}')
# app.c declares some of them further up: here every one is declared first.
decl = [p[:p.index('{')].rstrip() + ';' for p in partes[2:]]
partes[2:2] = decl
open(sys.argv[1], 'w', encoding='utf-8').write('\n'.join(partes) + '\n')
PY
cc -std=gnu11 -O1 -g -Isrc -I"$dir" -Wall -Wno-unused-function -Wno-unused-variable -Wno-unused-but-set-variable \
  tests/playespera.c src/fonteauto.c src/inicio.c src/fontefalha.c src/fontefiltro.c src/linguas.c -lm -o "$dir/teste"
"$dir/teste" "$dir"
