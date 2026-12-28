// AUDIO PATH: the way of the sound, from the file to the output, with a score. One page
// for the three LegacyMusic designs, each in its own look (approved drawings 21 to 24 and
// 29, 2026-12-27). It covers the whole screen; whoever opens it sends it the events, the
// steps and the drawing while lmcaminho_aberto() is 1.
//
// ONLY WHAT IS KNOWN IS SHOWN: a value nobody reported is a dash, and there is no level
// meter until the real level is known (niveis() in lmcaminho.c).
#ifndef NV_LMCAMINHO_H
#define NV_LMCAMINHO_H
#include <SDL2/SDL.h>

void lmcaminho_abrir(int visual);            // 1 V1 Classic, 2 V2 Studio, 3 V3
int  lmcaminho_aberto(void);
void lmcaminho_fechar(void);
void lmcaminho_evento(const SDL_Event *e);   // Back closes; OK too (Close is the only button)
void lmcaminho_atualizar(float dt, Uint32 agora);   // reads again every 2 s and on a new song
void lmcaminho_desenhar(Uint32 agora);       // the whole screen, opaque
// The colours of V2 and V3, from the cover: top, bottom, accent. Dark blue until called;
// V1 is always dark blue.
void lmcaminho_cores(const float alto[3], const float baixo[3], const float acento[3]);
// The score (0..100, -1 = not known) and its word ("" = nothing plays). With the page
// closed they read again when the last reading is older than 2 s.
int         lmcaminho_nota(void);
const char *lmcaminho_veredito(void);
// What the player itself reported, for the numbers the source did not tell (0 = not known).
void        lmcaminho_formato(int *hz, int *kbps, int *canais);
// The file of a picture of art/lm. The Android and Tizen packages carry them as PNG
// (tools/tizen-art.sh), the others as WebP: the one that is there is used.
void        lmcaminho_arte(const char *nome, char *dst, unsigned n);
// The two VU meters, moving with the song. Height: w * 0.338.
void        lmcaminho_vus(float x, float y, float w);
#endif
