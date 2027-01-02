// LEGACYMUSIC, V3 NEW LOOK: large covers, artist and album pages, own playlists. The same
// entrances as lmusicaui.h and lmstudio_ui.h; the player underneath is the same one too.
//
// The pages come from lmpag.h, what the person keeps from lmcol.h. The player and its eight
// styles are its own (lmnovo_toca.inc, lmnovo_obj.inc, lmnovo_estilo.inc; choices in lmvisual.h),
// and so is the Audio path (lmcaminho.h, shared by the three looks). My server's form, "Play
// from" and the lyric card are still Studio's windows (lmstudio_ui_sobre_abrir).
#ifndef NV_LMNOVO_UI_H
#define NV_LMNOVO_UI_H
#include <SDL2/SDL.h>

void lmnovo_ui_abrir(void);
void lmnovo_ui_ir(const char *id, const char *nome);   // the page of an album, an artist or a playlist, over the first one
void lmnovo_ui_retomar(void);
void lmnovo_ui_evento(const SDL_Event *e);
void lmnovo_ui_atualizar(float dt, Uint32 agora);
void lmnovo_ui_desenhar(Uint32 agora);
void lmnovo_ui_fundo(void);    // every picture, open or not: the charts, and the queue that is still filling
void lmnovo_ui_soltar(void);   // left for another page: the big pictures go
int  lmnovo_ui_quer_sair(void);
int  lmnovo_ui_pediu_relogio(void);
int  lmnovo_ui_pediu_radio(void);        // once: 1 = open the world radio, 2 = the station that plays
int  lmnovo_ui_tela_cheia(void);   // the official video fills the screen: 1 with its buttons, 2 alone (the clock goes too)
// The music screensaver (lmnovo_descanso.inc), whatever the design in use. idade: seconds since it came.
int  lmnovo_descanso_pode(void);
void lmnovo_descanso_passo(float dt, Uint32 agora, float idade);
void lmnovo_descanso_desenhar(Uint32 agora, float a, const char *hora, const char *suf, const char *data);
#endif
