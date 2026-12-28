// LEGACYMUSIC, MOVING COVER: the still cover of the player and of the album page, gently alive.
//
// The picture itself is never changed: each frame it is drawn, moved, into a picture of its own
// before the page is drawn (no change of target in the middle of the page), and the page shows
// that one instead. The movement is worked out per point of a grid, in the vertex shader: exact
// on GPUs whose fragment shaders have little precision, and cheap on all of them.
//
// Who asks, gets the still one back when nothing moves: Off, reduced animations, the device got
// slow, the first frame of a new cover, no GPU support. Asking every frame keeps it alive.
#ifndef NV_LMMOVE_H
#define NV_LMMOVE_H

enum { LMM_PARADA = 0, LMM_SUAVE, LMM_VIVA, LMM_FORCAS };
enum { LMM_DERIVA = 0, LMM_AGUA, LMM_LUZ, LMM_POEIRA, LMM_MODOS };
// Who is asking. The song's own cover stops with the song, and may be a film (lmfilme.h).
enum { LMM_TOCA = 0, LMM_ALBUM, LMM_AMOSTRA, LMM_PROVA = LMM_AMOSTRA + LMM_MODOS, LMM_N };

void lmmove_quadro(unsigned agora);      // app.c, before anything of the frame is drawn
// `tex` with aspect *asp, about to be drawn `larg` layout units wide -> what to draw, and its aspect.
unsigned lmmove_capa(int quem, unsigned tex, float *asp, float larg);
// The page of the setting: a movement and strength that are not the chosen ones.
unsigned lmmove_amostra(int quem, unsigned tex, float *asp, float larg, int modo, int forca);
int   lmmove_lento(void);                // 1 = it stopped by itself, the device is slow
float lmmove_onda(float *amp);           // slow, -amp..amp: what is behind the cover follows it. 0 when still
void  lmmove_soltar(void);               // left LegacyMusic: the pictures go

// Pure (tests/lmmove.c).
float lmm_forca(int forca);                                    // 0..1
void  lmm_corte(float aspFonte, float aspAlvo, float *ex, float *ey);   // the part of the source that fills the target
float lmm_ritmo(float antes, float grave, float dt);           // the push of the beat: fast in, slow out, 0 without bass
int   lmm_vigia(float *media, float *ruim, float dt);          // 1 = slow for long enough
#endif
