// A BIBLIOTECA do LegacyTube/LegacyMusic: inscricoes, historico (com o ponto
// de retomada) e "Assistir depois" ("Salvas" na musica). Parte pura: le e
// escreve o texto do arquivo e mexe nas listas; quem le/grava o disco e
// legacytube.c. Ver legacytube.h.
//
// Formato (uma linha por registro, campos separados por TAB; TAB e quebra de
// linha dentro de um campo viram espaco):
//   q  <altura maxima do video: 1080|720|480>
//   s  <canalUrl> <nome> <avatar>
//   h  <modo> <id> <pos> <dur> <quando> <duracao> <titulo> <canal> <canalUrl> <capa>
//   d  <modo> <id> <pos> <dur> <quando> <duracao> <titulo> <canal> <canalUrl> <capa>
// Linhas que nao entende sao ignoradas (versao nova numa TV velha).
#ifndef NV_LTBIB_H
#define NV_LTBIB_H
#include "legacytube.h"

#define LTB_HIST   100
#define LTB_DEPOIS 100
#define LTB_SUBS   100

typedef struct {
  int modo;            // LT_VIDEOS | LT_MUSICA
  LtItem it;
  double pos, dur;     // ponto de retomada (historico)
  long long quando;    // quando entrou/foi visto (segundos Unix)
} LtbEntrada;

typedef struct { char url[160], nome[100], avatar[300]; } LtbCanal;

typedef struct LtBib {
  LtbEntrada hist[LTB_HIST];   int nHist;     // mais recente primeiro
  LtbEntrada depois[LTB_DEPOIS]; int nDepois; // mais recente primeiro
  LtbCanal subs[LTB_SUBS];     int nSubs;     // ordem de inscricao
  int qualidade;                               // 1080 (padrao), 720, 480
} LtBib;

void ltbib_zerar(LtBib *b);
void ltbib_ler(LtBib *b, const char *texto);    // zera e le (NULL = vazia)
char *ltbib_texto(const LtBib *b);              // quem chama libera

// Historico: entra (ou sobe) no topo com o ponto atual.
void ltbib_hist_registrar(LtBib *b, int modo, const LtItem *it, double pos, double dur, long long quando);
int  ltbib_hist_remover(LtBib *b, const char *id);
const LtbEntrada *ltbib_hist_achar(const LtBib *b, const char *id);
// O ponto de onde retomar, ou 0: so depois de 30 s e antes dos ultimos 30 s /
// 95% (o fim de um video e "assistido", comeca de novo).
double ltbib_retomada(double pos, double dur);

// Assistir depois / Salvas: 1 quando ficou na lista, 0 quando saiu.
int  ltbib_depois_tem(const LtBib *b, const char *id);
int  ltbib_depois_alternar(LtBib *b, int modo, const LtItem *it, long long quando);

// Inscricoes: 1 quando ficou inscrito, 0 quando cancelou.
int  ltbib_sub_tem(const LtBib *b, const char *url);
int  ltbib_sub_alternar(LtBib *b, const char *url, const char *nome, const char *avatar);
// As canalUrl separadas por '\n' (para legacytube_feed). Quem chama libera.
char *ltbib_subs_urls(const LtBib *b);

// A proxima qualidade do botao (1080 -> 720 -> 480 -> 1080).
int  ltbib_qualidade_proxima(int q);

#endif
