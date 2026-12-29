// LEGACYMUSIC, MOVING COVER: which film takes the place of the cover of the song that plays.
//
//   1. the person's own: sent from the phone (kept for that cover, in this app only), or
//      cover.mp4 / cover.webm / cover.gif in the folder of a song of this device;
//   2. the animated cover that the record company made for the album, when there is one;
//   3. a piece of the official video, silent, when the person turned that on;
//   4. none: lmmove.c moves the cover itself.
//
// The films of the person are never sent anywhere, and neither are their names (LegaSync does not
// know this file). Of an official video only where the chosen piece starts is kept. To look for an
// animated cover the title and the artist go to Apple's public music pages; nothing about the person.
#ifndef NV_LMFILME_H
#define NV_LMFILME_H
#include <stddef.h>
#include <stdio.h>
#include "legacytube.h"

enum { LMF_NENHUM = 0, LMF_MEU, LMF_PASTA, LMF_PECA, LMF_ANIMADA };
#define LMF_MAX_MS 15000
#define LMF_ANIM_URL 400
typedef struct { unsigned tex; float asp, corte[4], volta, m[16]; } LmfQuadro;
typedef struct {
  int tipo;                 // LMF_*
  char uri[1600], ua[200];  // where it is; a link of YouTube lasts some hours
  long ini, dur;            // the part that plays, ms; dur 0 = all of it
  float cx, cy;             // which square of a frame that is not square: 0..1
} LmfFonte;
// What the page of the official video shows.
typedef struct { LmfFonte f; long total; char id[16], tira[400], img[3][400]; long ini[3]; int larg, alt; } LmfPecas;

// --- each frame, from lmmove.c ---
// toca: the cover of the song is on the screen; prova: the page tries a film. 0 none, 1 the song's, 2 the page's.
int  lmfilme_passo(unsigned agora, int toca, int prova, LmfQuadro *q);
void lmfilme_parar(void);
int  lmfilme_agora(void);                          // LMF_*: what the cover of the song is now

// --- the pages ---
void lmfilme_provar(const LmfFonte *f);            // NULL = stop trying
int  lmfilme_da_musica(const LtItem *it, LmfFonte *f);   // the person's own for this cover (LMF_MEU or LMF_PASTA)
int  lmfilme_pecas(const LtItem *it, LmfPecas *p); // 1 ready, 0 looking, -1 there is no official video, -2 no answer
void lmfilme_rever(void);                          // a choice changed: look for the film of the song again
void lmfilme_peca_escolher(const char *id, long ini);
// The file being received: a path to write to; then kept for the cover of `it`. 1 = kept.
const char *lmfilme_chegada(void);
int  lmfilme_guardar(const LtItem *it, long ini, long dur, float cx, float cy);
void lmfilme_mudar(const LtItem *it, long ini, long dur, float cx, float cy);
void lmfilme_tirar(const LtItem *it);
int  lmfilme_tira(const char *uri, char *dst, size_t n, long *dur, int *larg, int *alt);   // the strip of a file: 1 ready, 0 being made, -1 not a film
void lmfilme_escolher(void);                       // the gallery of this phone, into lmfilme_chegada
int  lmfilme_escolhido(void);                      // 'R' it is there, 'C' cancelled, 'F' failed, 'G' too large, 0 not yet

// Pure (tests/lmfilme.c).
void lmf_chave(const char *capa, const char *id, char *d, size_t n);   // the same cover, whatever the size of its address
typedef struct { char chave[20]; long ini, dur; float cx, cy; } LmfGuardado;
int  lmf_ler(const char *t, LmfGuardado *g, int max);
int  lmf_escrever(const LmfGuardado *g, int n, char *t, size_t max);
void lmf_quadrado(float asp, float cx, float cy, float *c);            // the square of a frame
int  lmf_anim_links(const char *t, char (*d)[LMF_ANIM_URL], int max);
int  lmf_anim_variante(const char *m3u8, int teto, long taxa, char *url, size_t n);
int  lmf_anim_arquivo(const char *m3u8, const char *base, char *url, size_t n);
int  lmf_anim_zero(FILE *f);   // the clock of a film cut from a longer one starts at 0; 1 changed, 0 it already did, -1 not a film in pieces
int  lmf_anim_ler(const char *t, const char *ch, long hoje, char *arq, size_t n);
#endif
