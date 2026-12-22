// LEGACYMUSIC STUDIO (V2, step 6): mesma interface de entrada que lmusicaui.h,
// escolhida em Ajustes > LegacyMusic > Design (V1 Classico / V2 Studio).
// V1 (src/lmusicaui.c) fica intocado.
#ifndef NV_LMSTUDIO_UI_H
#define NV_LMSTUDIO_UI_H
#include <SDL2/SDL.h>

void lmstudio_ui_abrir(void);
void lmstudio_ui_retomar(void);   // volta dos Ajustes: como estava
void lmstudio_ui_evento(const SDL_Event *e);
void lmstudio_ui_atualizar(float dt, Uint32 agora);
void lmstudio_ui_desenhar(Uint32 agora);
int  lmstudio_ui_quer_sair(void);
int  lmstudio_ui_pediu_relogio(void);

#endif
