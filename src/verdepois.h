// WHAT TO WATCH NEXT, over the playing video (approved mockup "Remote buttons and
// watch next"): Down twice in the player, a swipe up on a phone, or a remote button.
// Continue Watching, titles like the one playing, and Popular. The video goes on.
// app.c opens what was chosen; nothing here plays or saves.
#ifndef NV_VERDEPOIS_H
#define NV_VERDEPOIS_H
#include <SDL2/SDL.h>
typedef struct { char id[64], tipo[16], titulo[160]; int temporada, episodio, detalhes; } VdPedido;
int  verdepois_aberto(void);
int  verdepois_abrir(int indice);                          // the title playing (cat_item). 0 = nothing to show
void verdepois_fechar(void);
void verdepois_anterior(const char *id, const char *tipo, int t, int e);   // the title just left: first in the row
int  verdepois_pediu(VdPedido *p);
void verdepois_evento(const SDL_Event *e);
void verdepois_desenhar(Uint32 agora);
#endif
