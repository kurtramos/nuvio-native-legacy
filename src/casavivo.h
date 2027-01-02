// MY LIVE CHANNELS: the channels (and radio stations) the person put on Home from the TV Guide
// and from World radio, by profile. Each is a folder of the group "live_channels" that Home
// already knows how to draw; its card shows what is on air. Main thread only.
#ifndef NV_CASAVIVO_H
#define NV_CASAVIVO_H
#include <SDL2/SDL.h>
#include <stddef.h>
#include "colecoes.h"
#include "addonurl.h"
#include "gfx.h"
#include "radio.h"
#define CASAVIVO_GRUPO "live_channels"
#define CASAVIVO_MAX 24
typedef struct { int radio; char id[96], nome[140], base[NV_ADDON_URL_MAX], logo[480]; RadEst est; } CasaVivo;
int  casavivo_n(void);
const CasaVivo *casavivo(int i);
int  casavivo_tem(const char *id);
int  casavivo_canal(const char *id, const char *nome, const char *base, const char *logo);   // in or out: 1 = it is there now, -1 = full
int  casavivo_radio(const RadEst *e);                                                        // the same
void casavivo_mover(int i, int d);
void casavivo_tirar(int i);
void casavivo_passo(Uint32 agora);
int  casavivo_pasta(const ColFolder *f);
void casavivo_cartao(const ColFolder *f, GfxRect r, float a);
int  casavivo_banner(const ColFolder *f, char *meta, size_t nm, char *linha, size_t nl);
void casavivo_abrir(const ColFolder *f);      // OK on the card
void casavivo_gerir(const ColFolder *f);      // OK held
int  casavivo_indice(const ColFolder *f);      // its place in the row, -1 = none
int  casavivo_pediu(void);                    // the index to open + 1, or -(index + 1) to manage; 0 = nothing
void casavivo_agora(int i, char *prog, size_t n, char *ate, size_t na, float *f);   // what is on air; "" = not known
#endif
