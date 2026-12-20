// A TELA DA LEGACYMUSIC (Android): Inicio (Selecao rapida, Mixes para voce,
// Em alta), Em alta (a parada), Humores e Biblioteca (Salvas e Tocadas
// recentemente), a busca no alto, a mini barra do que toca embaixo e a tela
// Tocando agora (capa grande, controles e "A seguir"). O tocador e lmusica.h.
// Mesma tela do app (TELA_LEGACYTUBE) que o LegacyTube, no modo LT_MUSICA.
#ifndef NV_LMUSICAUI_H
#define NV_LMUSICAUI_H
#include <SDL2/SDL.h>

void lmusicaui_abrir(void);
void lmusicaui_retomar(void);   // volta dos Ajustes: como estava
void lmusicaui_evento(const SDL_Event *e);
void lmusicaui_atualizar(float dt, Uint32 agora);
void lmusicaui_desenhar(Uint32 agora);
int  lmusicaui_quer_sair(void);
int  lmusicaui_pediu_relogio(void);

#endif
