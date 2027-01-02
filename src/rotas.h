// FRANCHISE ROAD MAPS (approved mockup "Franchise road maps"): what to watch, in which
// order, and where the person is. The ready lists are in rotas_dados.inc, our own; the
// person's maps and choices are one text per profile (rotas-p<N>.txt, goes with LegaSync).
// No drawing, no network, no app calls: what was watched comes through RotaFonte, so
// tests/rotas.c runs this file alone. rotasui.c is the page. Main thread only.
#ifndef NV_ROTAS_H
#define NV_ROTAS_H
#include <stddef.h>

#define ROTA_MAX      48
#define ROTA_PROPRIAS 12      // maps the person makes
#define ROTA_PARADAS  80      // stops of one map
#define ROTA_TEMPS    12

enum { ROTA_HISTORIA = 0, ROTA_LANCAMENTO };                       // order
enum { RP_NADA = 0, RP_AGORA, RP_VISTO, RP_PULADO, RP_FUTURO };    // state of a stop

typedef struct {
  char id[48], tipo;            // 'm' film, 's' series
  int temp;                     // 0 = the whole series, else one season
  int rel, min;                 // yyyymmdd (0 = unknown); minutes of the film or of one episode
  unsigned char ep[ROTA_TEMPS + 1];   // episodes already out, per season
  int extra, cap;               // short extra; index of its chapter (-1 = none)
  char nome[100], gente[100];   // `gente`: who appears here for the first time
  int estado, vistos, total;    // RP_*; episodes watched and out (films: 0 or 1 of 1)
  int t, e, pct, falta;         // where to go on: episode, percent and minutes left
} RotaParada;
typedef struct {
  char id[40], nome[64], cat[12];
  int propria, na, n, nCap;     // `na` = chosen for Home
  char capa[48];                // own maps: the title whose picture it wears ("" = the one under way)
  RotaParada *p;
  char (*cap)[64];
  // what rota_calcular leaves: the visible stops in the order in use
  int vis[ROTA_PARADAS], nVis, feitas, contam, faltaMin, atual;   // atual: index in vis, -1 = finished
} Rota;

// 1 = watched, 0 = not, -1 = unknown. `eps`: bit e-1 of bits[t] = that episode was watched.
typedef struct {
  int  (*titulo)(const char *id, char tipo);
  void (*eps)(const char *id, const RotaParada *p, unsigned long long bits[ROTA_TEMPS + 1]);
  // progress of the title (films: t = e = 0). 1 = there is one; minutes left in *falta
  int  (*ponto)(const char *id, char tipo, int temp, int *t, int *e, int *pct, int *falta);
} RotaFonte;
void rotas_fonte(const RotaFonte *f);

void rotas_ler(const char *texto);                    // NULL or "" = as new; the ready ones are always there
int  rotas_escrever(char *dst, size_t n);             // 1 = it fitted
int  rotas_mudou(void);                               // 1 = something to save since the last call
unsigned rotas_revisao(void);

int   rotas_n(void);
Rota *rota(int i);
int   rota_achar(const char *id);
void  rota_calcular(int i, int hoje);                 // hoje: yyyymmdd
const RotaParada *rota_vis(const Rota *r, int k);

int  rotas_home(void);      void rotas_definir_home(int v);
int  rotas_ordem(void);     void rotas_definir_ordem(int v);
int  rotas_extras(void);    void rotas_definir_extras(int v);
int  rotas_esconde_futuro(void); void rotas_definir_esconde_futuro(int v);
int  rotas_so_faltam(void); void rotas_definir_so_faltam(int v);        // "hide what I watched"
void rota_escolher(int i, int v);
int  rota_pulada(int i, const RotaParada *p);
void rota_pular(int i, const RotaParada *p, int v);
// Home: the chosen maps, the ones under way first and the finished last.
int  rotas_na_home(int *idx, int max);
// The map and the place in `vis` where a title just finished stands, with the stop that
// comes after it. A chosen map only. 1 = found.
int  rotas_seguinte(const char *id, char tipo, int temp, int *mapa, int *agora, int *depois);

// The person's own maps.
int  rota_nova(const char *nome);                     // index, -1 = full
int  rota_copiar(int de, const char *nome);
void rota_apagar(int i);
void rota_renomear(int i, const char *nome);
int  rota_por(int i, const char *id, char tipo, const char *nome, int rel, int min);
void rota_tirar(int i, int k);                        // k = index in p
void rota_mover(int i, int k, int para);
void rota_definir_capa(int i, const char *id);        // the same id again or "" = automatic

// A map for a friend: its name, its titles, their order and the cover. Never what was
// watched, nor by whom. The text is letters, digits, '-' and '_' only, and it always fits
// `nuvio-legacy://map/<code>` and one QR (80 stops: under 490 characters).
#define ROTA_CODIGO 500
typedef struct { char id[16], tipo; int temp; } RotaItem;
int rota_codigo(int i, char *d, size_t n);            // stops in it; 0 = nothing to share
int rota_codigo_ler(const char *cod, char nome[64], RotaItem *it, int max, int *capa);   // stops, 0 = not one of ours; capa: index or -1
const char *rota_nome_pronto(const char *id);         // the name of a title the ready maps know, NULL = none
int rota_por_temp(int i, const char *id, char tipo, int temp, const char *nome, int rel, int min);
#endif
