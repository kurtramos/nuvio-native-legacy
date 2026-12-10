// LEGACYTUBE e LEGACYMUSIC: YouTube e YouTube Music dentro do app, com o
// SponsorBlock pulando patrocinio. A extracao e do NewPipeExtractor, no lado
// Kotlin (LegacyTube.kt) — por isso so existe no Android por enquanto; nos
// outros alvos legacytube_disponivel() da 0 e a tela explica.
//
// Fluxo: a tela pede busca/inicio (fio proprio, resposta em JSON), a pessoa
// escolhe, o fio resolve a URL (DASH local 1080p, audio M4A na musica, HLS ao
// vivo) e pede os trechos ao SponsorBlock; legacytube_passo, no fio da tela,
// abre o player e pula os trechos durante a reproducao.
#ifndef NV_LEGACYTUBE_H
#define NV_LEGACYTUBE_H
#include <stddef.h>

enum { LT_VIDEOS = 0, LT_MUSICA = 1 };
enum { LT_PARADO = 0, LT_CARREGANDO = 1, LT_PRONTO = 2, LT_ERRO = -1 };

#define LT_MAX_ITENS 40
#define LT_MAX_TRECHOS 32

typedef struct {
  char id[24];
  char titulo[200], canal[100], capa[600];
  long duracao;            // segundos; <= 0 ao vivo ou desconhecida
} LtItem;

typedef struct { double ini, fim; char categoria[24]; } LtTrecho;

int  legacytube_disponivel(void);
// Busca (consulta "" = o inicio: em alta). Em fundo; legacytube_estado diz.
void legacytube_buscar(int modo, const char *consulta);
int  legacytube_estado(void);
int  legacytube_itens(LtItem *out, int max);
const char *legacytube_erro(void);    // texto curto da ultima falha
// Resolve e toca o item (em fundo). 1 enquanto resolve.
void legacytube_tocar(int modo, const LtItem *it);
int  legacytube_resolvendo(void);
// Fio da tela, todo quadro: abre o player quando a URL chega e pula os
// trechos do SponsorBlock. Barato quando nada esta pendente.
void legacytube_passo(void);

// --- puro, exposto para teste ---------------------------------------------
// {"itens":[{"id","titulo","canal","duracao","capa"}]} ou {"erro":"..."}.
// Devolve quantos itens leu, -1 com erro (copiado em `erro`).
int  legacytube_ler_itens(const char *json, LtItem *out, int max, char *erro, size_t nErro);
// Resposta do /api/skipSegments: so os de actionType "skip" das categorias
// pedidas. Devolve quantos.
int  legacytube_ler_trechos(const char *json, LtTrecho *out, int max);
// O fim do trecho em que `pos` caiu (com folga de 0,4 s no fim), ou -1.
// `pulado` marca cada trecho ja pulado (uma vez por trecho).
double legacytube_trecho_em(const LtTrecho *t, int n, double pos, unsigned *pulado, int *qual);

#endif
