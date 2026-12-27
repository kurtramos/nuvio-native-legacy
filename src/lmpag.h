// THE PAGES OF LEGACYMUSIC'S THIRD LOOK: an artist, an album, a playlist, a search or the
// new albums, read from the public pages of YouTube Music. No account and no key: only
// the page's own id or the words searched go out, with the country of LegacyMusic.
//
// ONE SHAPE FOR ALL: songs, plus up to three rows of cards. The page an id brings:
//   "UC..."  an artist: popular songs; albums, singles, artists like this one
//   "MPRE..." an album; "VL..." a playlist: the songs, in order
//   "MPAD...\tparams" (LmpPagina.mais) every album of an artist: a row of cards
//   "?s:words" songs; "?v:words" videos; "?d:words" albums; "?a:words" artists; "?p:words" playlists
//   "novos"  the new albums
//
// Screen thread, except the thread of its own that asks. A page stays valid until the
// second lmp_passo after LMP_CACHE others were asked for.
#ifndef NV_LMPAG_H
#define NV_LMPAG_H
#include "legacytube.h"

#define LMP_CACHE 10
#define LMP_FX 100
#define LMP_CT 40

enum { LMP_ALBUNS = 0, LMP_SINGLES = 1, LMP_PARECIDOS = 2, LMP_FILEIRAS = 3 };
typedef struct {
  char id[64], tit[140], quem[100], capa[400];
  char tipo;       // 'd' album, 's' single, 'e' EP, 'p' playlist, 'a' artist, 'm' one song
  int  ano;        // 0 unknown
} LmpCartao;
typedef struct { LtItem it; char artId[32], albId[32], alb[120]; char clipe; } LmpFaixa;   // clipe: what YouTube says it is, LMK_* (lmclipe.h)
typedef struct {
  char id[300], tipo;       // 'a' artist, 'd'/'s'/'e' album, 'p' playlist, 'l' only lists
  char nome[140], quem[100], quemId[32], foto[400];
  char ouvintes[16];        // an artist's monthly listeners, as YouTube writes them ("495M")
  int  ano;
  LmpFaixa *fx; int nFx;
  LmpCartao *ct[LMP_FILEIRAS]; int nCt[LMP_FILEIRAS];
  char maisFx[80];          // the playlist with every popular song, "" none
  char mais[LMP_FILEIRAS][200];   // the page with the whole row, "" none
} LmpPagina;

void lmp_pedir(const char *id);                  // the same one again costs nothing; one that failed waits half a minute
void lmp_repetir(const char *id);                // the person asks: at once, even after a failure
int  lmp_estado(const char *id);                 // LT_PARADO, LT_CARREGANDO, LT_PRONTO, LT_ERRO
const LmpPagina *lmp_pagina(const char *id);     // NULL while it is not here
void lmp_passo(void);
long lmp_duracao(const LmpPagina *p);            // all its songs, in seconds

// Pure (tests/lmpag.c).
int  lmp_ler(const char *json, const char *id, LmpPagina *out);   // 1 with something to show
void lmp_liberar(LmpPagina *p);
size_t lmp_corpo(const char *id, const char *pais, char *metodo, size_t nm, char *dst, size_t n);
#endif
