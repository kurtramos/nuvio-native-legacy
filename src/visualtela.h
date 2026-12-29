// "CHOOSE YOUR LOOK": the page behind the rows "Legacy Arena look" and "LegacyTube look" of Settings
// (Left/Right on the row still changes the value without it). Three pictures, "Use this look" and
// "Try it first". Trying only borrows the look: nothing is written, and Back from the page that was
// tried returns here with the old look in place.
//
// FULL SCREEN over Settings, as the Equalizer (eqtela.h): the host passes the events and draws it last.
#ifndef NV_VISUALTELA_H
#define NV_VISUALTELA_H
#include <SDL2/SDL.h>

enum { VT_ARENA = 0, VT_TUBE = 1 };

void visualtela_abrir(int qual);           // VT_*
void visualtela_fechar(void);              // closes it and ends a try
int  visualtela_aberta(void);
void visualtela_evento(const SDL_Event *e);
void visualtela_desenhar(Uint32 agora);
// The try. The look being tried (0..2), or -1: ajustes_arena_design / ajustes_lt_design ask here first.
int  visualtela_prova(int qual);
int  visualtela_pediu_prova(void);         // 1 = open the Arena, 2 = open LegacyTube (once)
int  visualtela_provando(void);
void visualtela_voltou(void);              // back in Settings: the old look, the page as it was
#endif
