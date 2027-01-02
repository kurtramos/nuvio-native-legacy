// MY CHANNELS: the person's own 24/7 channels (drawing 8). A channel is a list of films and shows
// that plays round and round since a moment; who tunes in joins the programme that is on. A show
// gives its next episode each time its turn comes. Per profile: canais-meus-p<N>.txt.
#ifndef NV_CANALMEU_H
#define NV_CANALMEU_H
#include <stddef.h>
#define MC_CANAIS 6
#define MC_ITENS 40
#define MC_TEMP 40
#define MC_ID "meutv:"
#define MC_NUMERO 901
typedef struct { char tipo; long tmdb; char imdb[24], titulo[120], fundo[120], logo[120]; int min, ep0, nT; unsigned short eps[MC_TEMP]; } McItem;   // tipo 'm' film, 's' show; eps[i] = episodes of season i + 1
typedef struct { char nome[60]; unsigned id; int creditos; long long ini; int n; McItem v[MC_ITENS]; } McCanal;
typedef struct { int idx, t, e; long long ini, fim; } McProg;

// Pure (tests/canalmeu.c).
int  mc_prog(const McCanal *c, long long t, McProg *p);             // what is on at `t`; 0 = empty channel
int  mc_janela(const McCanal *c, long long de, long long ate, McProg *v, int max);
void mc_assentar(McCanal *c, long long t);                          // the turn that is on becomes the first one: before any change of the list
int  mc_por(McCanal *c, int onde, const McItem *it, long long t);   // what is on goes on. 0 = full
void mc_tirar(McCanal *c, int i, long long t);
void mc_mover(McCanal *c, int i, int dir, long long t);
void mc_misturar(McCanal *c, unsigned semente, long long t);        // shuffles what comes after what is on
int  mc_ler(const char *txt, McCanal *v, int max);
char *mc_texto(const McCanal *v, int n);                            // free()
int  mc_detalhe(const char *json, char tipo, McItem *it);           // the answer of TMDB about one title. 0 = it has nothing to show yet

// The channels of the profile in use (screen thread).
int  canalmeu_n(void);
McCanal *canalmeu(int i);
int  canalmeu_criar(const char *nome);                              // its index, -1 = no more room
void canalmeu_apagar(int i);
void canalmeu_gravar(void);
unsigned canalmeu_revisao(void);
int  canalmeu_indice(const char *id);                               // "meutv:<id>" -> index, -1
// For the TV Guide. canalmeu_guia: any thread.
int  canalmeu_guia(int i, char *id, size_t ni, char *nome, size_t nn, char *logo, size_t nl);
int  canalmeu_grade(const char *id, long long de, long long ate, int pular, long long *ini, long long *fim, const char **tit, int cap);
// Watching one. canalmeu_ligar gives the link of what is on, at the right second.
int  canalmeu_ligar(int i, char *link, size_t n);
int  canalmeu_no_ar(const char *imdb);                              // 1 = this is what the channel put on
int  canalmeu_creditos(void);                                       // 1 = the next one may start at the credits
int  canalmeu_seguir(const char *imdb, int acabou, char *link, size_t n);   // the player closed: 1 = the next programme
#endif
