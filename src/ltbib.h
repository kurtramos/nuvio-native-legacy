// A BIBLIOTECA do LegacyTube/LegacyMusic: inscricoes, historico (com o ponto
// de retomada) e "Assistir depois" ("Salvas" na musica). Parte pura: le e
// escreve o texto do arquivo e mexe nas listas; quem le/grava o disco e
// legacytube.c. Ver legacytube.h.
//
// Formato (uma linha por registro, campos separados por TAB; TAB e quebra de
// linha dentro de um campo viram espaco):
//   q  <altura maxima do video: 1080|720|480>
//   a  <reproducao automatica do proximo: 0|1>     (so quando 0)
//   v  <velocidade em centesimos: 75..200>         (so quando nao e 100)
//   l  <legendas do YouTube no video: 0|1>         (so quando 0)
//   s  <canalUrl> <nome> <avatar> [c]             (c = veio da conta do YouTube, ytconta.h)
//   h  <modo> <id> <pos> <dur> <quando> <duracao> <titulo> <canal> <canalUrl> <capa>
//   d  <modo> <id> <pos> <dur> <quando> <duracao> <titulo> <canal> <canalUrl> <capa>
//   w  <palavra escondida>                         (filtros do feed, ltfiltro.h)
//   x  <canalUrl> <nome>                           (canal bloqueado: "Nao mostrar este canal")
//   t  <abas>                                      (ordem e visibilidade das abas, ltfiltro.h; so quando nao e a padrao)
// Linhas que nao entende sao ignoradas (versao nova numa TV velha).
#ifndef NV_LTBIB_H
#define NV_LTBIB_H
#include "legacytube.h"

#define LTB_HIST   100
#define LTB_DEPOIS 100
#define LTB_SUBS   200   // as da conta do YouTube entram aqui tambem (ytconta.h)
// FILTROS DO FEED (Ajustes > LegacyTube > Feed e abas): palavras escondidas,
// canais bloqueados e a ordem das abas. Por perfil, no mesmo arquivo: o
// LegaSync leva junto com a biblioteca.
#define LTB_PALAVRAS 40
#define LTB_PALAVRA_MAX 48
#define LTB_BLOQ 100
#define LTB_ABAS_MAX 16

typedef struct {
  int modo;            // LT_VIDEOS | LT_MUSICA
  LtItem it;
  double pos, dur;     // ponto de retomada (historico)
  long long quando;    // quando entrou/foi visto (segundos Unix)
} LtbEntrada;

// `conta` = a inscricao existe na conta do YouTube ligada nesta TV (veio de la
// ou foi feita aqui e la). Sumiu da conta, sai daqui na proxima leitura;
// sem a marca, e so local e fica.
typedef struct { char url[160], nome[100], avatar[300]; int conta; } LtbCanal;

typedef struct { char url[160], nome[100]; } LtbBloq;

typedef struct LtBib {
  LtbEntrada hist[LTB_HIST];   int nHist;     // mais recente primeiro
  LtbEntrada depois[LTB_DEPOIS]; int nDepois; // mais recente primeiro
  LtbCanal subs[LTB_SUBS];     int nSubs;     // ordem de inscricao
  int qualidade;                               // 1080 (padrao), 720, 480
  int autoplay;                                // 1 (padrao): o primeiro de "A seguir" toca no fim
  int velocidade;                              // centesimos (100 padrao), aplicada ao abrir
  int legendas;                                // 1 (padrao): as legendas entram no .mpd
  char palavras[LTB_PALAVRAS][LTB_PALAVRA_MAX]; int nPalavras;   // titulos com elas somem do feed
  LtbBloq bloq[LTB_BLOQ];      int nBloq;     // canais que nao aparecem no feed
  char abas[LTB_ABAS_MAX];                     // "" = a padrao (ltfiltro.h LTF_ABAS_PADRAO)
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

// Palavras escondidas: 1 quando entrou (repetida ou lista cheia: 0). O texto
// e aparado; vazia nao entra.
int  ltbib_palavra_add(LtBib *b, const char *p);
int  ltbib_palavra_tirar(LtBib *b, int i);
// Canais bloqueados (por URL; sem URL, pelo nome): 1 quando entrou.
int  ltbib_bloq_add(LtBib *b, const char *url, const char *nome);
int  ltbib_bloq_tirar(LtBib *b, int i);
int  ltbib_bloq_tem(const LtBib *b, const char *url, const char *nome);

// A proxima qualidade do botao (1080 -> 720 -> 480 -> 1080).
int  ltbib_qualidade_proxima(int q);
// 1 quando a biblioteca so tem os padroes (o arquivo pode sair do disco).
int  ltbib_vazia(const LtBib *b);

#endif
