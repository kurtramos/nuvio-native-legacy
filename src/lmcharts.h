// THE CHARTS OF LEGACYMUSIC'S THIRD LOOK: what is a hit now, in a country or in the world.
//
// A chart gives NAMES AND PLACES only: the title, who sings it, its place and, when the source
// has them, how many places it moved and for how many days it is there. No account, no key, and
// nothing about the person goes out: only the country of the list.
//   LMC_APPLE    Apple's public feed: songs and albums, nearly every country
//   LMC_SPOTIFY  the daily list, through kworb.net (a page of somebody else: it may stop)
//   LMC_YOUTUBE  YouTube Music's own charts page: the trending songs of a country
//   LMC_DEEZER   the "Top <country>" playlists of Deezer
//
// THE SONG ITSELF is looked for on YouTube Music by its name (lmc_par), once, and what was found
// is kept: from there it plays from the person's own sources, like any other song.
//
// A list is asked for again after LMC_VALE at most, and the last one is kept on the device, so the
// page opens at once and without a network. Apple and Deezer do not say who went up: today's
// list is compared with the one kept from the last day before.
//
// Screen thread, except the threads of its own that ask. What lmc_ver returns stays valid until
// the second lmc_passo after it was replaced.
#ifndef NV_LMCHARTS_H
#define NV_LMCHARTS_H
#include "lmpag.h"
#include <time.h>

enum { LMC_APPLE = 0, LMC_SPOTIFY, LMC_YOUTUBE, LMC_DEEZER, LMC_FONTES };
enum { LMC_MUSICAS = 0, LMC_ALBUNS };
#define LMC_MAX 50
#define LMC_CACHE 16
#define LMC_VALE (4 * 3600)
#define LMC_MUNDO "ZZ"                    // the whole world, where a country goes
#define LMC_SEM (-9999)                   // LmcLugar.mud: not known

typedef struct { int mud, dias; unsigned char novo; } LmcLugar;   // mud > 0 went up; dias 0 unknown
typedef struct {
  int fonte, tipo, n;
  char pais[3];
  LmpFaixa *fx;                           // it.id "" until the song was looked for
  LmcLugar *lg;
  long long em;                           // when it was asked for
  int dia, baseDia;                       // lmc_dia() of it, and of the list it was compared with (0 none)
  struct LmcBase { unsigned h; int pos; } *base; int nBase;
} LmcLista;
typedef struct { int fonte, pos, mud, dias; char pais[3]; } LmcOnde;

int lmc_existe(int fonte, int tipo, const char *pais);          // the source has a list for it
const LmcLista *lmc_ver(int fonte, int tipo, const char *pais); // asks when it is time; NULL while there is none
int lmc_estado(int fonte, int tipo, const char *pais);          // LT_CARREGANDO, LT_PRONTO, LT_ERRO
// The songs of a country from the source the person chose or, when that one has none, another.
const LmcLista *lmc_melhor(int fonte, const char *pais, int *estado);
void lmc_repetir(void);                                         // the person asks: what failed, at once
unsigned lmc_geracao(void);                                     // changes with every list and song found
void lmc_passo(void);

// The song of a line. 1 = `o` is ready to play, 0 = being looked for (call again), -1 = not found.
int lmc_par(const LmpFaixa *f, LmpFaixa *o);
// Where a song is in the lists that are here, best place first.
int lmc_onde(const char *titulo, const char *quem, LmcOnde *v, int max);

int lmc_paises(void);
const char *lmc_pais_cod(int i);
const char *lmc_pais_nome(const char *cod);                     // to be given to i18n(); the code itself when unknown

// Pure (tests/lmcharts.c).
int  lmc_ler(int fonte, int tipo, const char *corpo, LmcLista *o);      // how many lines
int  lmc_yt_lista(const char *json, char *dst, size_t n);               // the "VL..." of the trending songs
void lmc_comparar(LmcLista *nova, const LmcLista *velha);
char *lmc_texto(const LmcLista *l);                                     // the caller frees
int  lmc_do_texto(const char *t, LmcLista *o);
void lmc_liberar(LmcLista *l);
int  lmc_dia(long long em);
int  lmc_mesma(const char *t1, const char *q1, const char *t2, const char *q2);
int  lmc_escolher(const LmpPagina *p, const char *titulo, const char *quem);   // -1 none
#endif
