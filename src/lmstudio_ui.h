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

// ABERTO POR CIMA DE OUTRO DESENHO (lmnovo_ui.c): so o Tocando agora do Studio (Poster,
// Fita e Hardware) ou so uma janela dele, sobre a pagina que ja esta desenhada.
enum { LMS_S_NADA = 0, LMS_S_TOCANDO, LMS_S_CAMINHO, LMS_S_TOCAR_DE, LMS_S_CARTAO, LMS_S_SERVIDOR, LMS_S_CONTA };
void lmstudio_ui_sobre_abrir(int qual);
int  lmstudio_ui_sobre(void);            // LMS_S_* aberto agora
int  lmstudio_ui_sobre_quis_fila(void);  // fechou porque a pessoa pediu a fila (uma vez)
void lmstudio_ui_sobre_desenhar(Uint32 agora);
int  lmstudio_ui_da_para_tocar_de(void); // "Tocar de" tem o que oferecer para a atual

void lmstudio_ui_som_preparar(void);   // makes those sounds ready, on a thread
void lmstudio_ui_som_tecla(int i);   // the sound of a key of the machine (1 play, 0 the others), when the person wants them
#endif
