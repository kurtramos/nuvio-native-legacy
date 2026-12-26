// LEGACYMUSIC, V3 NEW LOOK: large covers, artist and album pages, own playlists. The same
// entrances as lmusicaui.h and lmstudio_ui.h; the player underneath is the same one too.
//
// The pages come from lmpag.h, what the person keeps from lmcol.h. My server's form, the
// audio path, "Play from", the lyric card and the Poster, Tape and Hardware players are
// Studio's own windows, opened over this look (lmstudio_ui_sobre_abrir).
#ifndef NV_LMNOVO_UI_H
#define NV_LMNOVO_UI_H
#include <SDL2/SDL.h>

void lmnovo_ui_abrir(void);
void lmnovo_ui_retomar(void);
void lmnovo_ui_evento(const SDL_Event *e);
void lmnovo_ui_atualizar(float dt, Uint32 agora);
void lmnovo_ui_desenhar(Uint32 agora);
int  lmnovo_ui_quer_sair(void);
int  lmnovo_ui_pediu_relogio(void);
#endif
