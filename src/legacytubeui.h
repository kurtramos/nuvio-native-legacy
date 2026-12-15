// A tela do LegacyTube e do LegacyMusic (mesma tela, modo diferente). Ver
// legacytube.h.
#ifndef NV_LEGACYTUBEUI_H
#define NV_LEGACYTUBEUI_H
#include <SDL2/SDL.h>

void legacytubeui_abrir(int modo);     // LT_VIDEOS ou LT_MUSICA
void legacytubeui_abrir_busca(const char *q); // abre LegacyTube ja buscando `q` (ex. highlights da Arena)
void legacytubeui_evento(const SDL_Event *e);
void legacytubeui_atualizar(float dt, Uint32 agora);
void legacytubeui_desenhar(Uint32 agora);
int  legacytubeui_quer_sair(void);
int  legacytubeui_pediu_relogio(void);

#endif
