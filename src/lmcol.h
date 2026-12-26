// WHAT THE PERSON KEEPS IN LEGACYMUSIC'S THIRD LOOK: the albums, playlists and artists
// opened last ("Jump back in"), the ones with a heart, and playlists of their own.
// Per profile: legacymusic-colecao-p<N>.txt goes with LegaSync; what was opened last stays on
// this device, in legacymusic-recentes-p<N>.txt.
//
// The liked songs and the artists followed are the ones of always (ltbib.h, lmparavoce.h).
// A song of an add-on never goes in as such: its link may carry a key (lmus_salvavel).
#ifndef NV_LMCOL_H
#define NV_LMCOL_H
#include "lmpag.h"

#define LMCOL_RECENTES 16
#define LMCOL_SALVOS 100
#define LMCOL_LISTAS 20
#define LMCOL_FX 50
typedef struct { char chave[16], nome[100]; LmpFaixa *fx; int n; } LmcolLista;

const LmpCartao *lmcol_recentes(int *n);          // the newest first
void lmcol_abriu(const LmpCartao *c);
const LmpCartao *lmcol_salvos(int *n);
int  lmcol_salvo(const char *id);
int  lmcol_salvar_alternar(const LmpCartao *c);   // 1 = kept now
int  lmcol_listas(void);
const LmcolLista *lmcol_lista(int i);             // NULL out of range
int  lmcol_achar(const char *chave);              // -1 none
int  lmcol_criar(const char *nome);               // its index, -1 when there are LMCOL_LISTAS
int  lmcol_por(int i, const LmpFaixa *v, int n);  // how many went in (no repeats, up to LMCOL_FX)
void lmcol_tirar(int i, int k);
void lmcol_mover(int i, int k, int dir);
void lmcol_renomear(int i, const char *nome);
void lmcol_apagar(int i);
void lmcol_passo(void);                           // writes what changed
void lmcol_recarregar(void) __attribute__((weak));   // the file changed from outside

// Pure (tests/lmcol.c).
void lmcol_ler(const char *txt);
char *lmcol_texto(void);                          // the caller frees
#endif
