// A tela do LegacyTube e do LegacyMusic (mesma tela, modo diferente). Ver
// legacytube.h.
#ifndef NV_LEGACYTUBEUI_H
#define NV_LEGACYTUBEUI_H
#include <SDL2/SDL.h>
#include "legacytube.h"

void legacytubeui_abrir(int modo);     // LT_VIDEOS ou LT_MUSICA
void legacytubeui_retomar(void);       // volta dos Ajustes: como estava
void legacytubeui_abrir_lista(const char *id, const char *nome);   // a playlist of the YouTube account
void legacytubeui_abrir_busca(const char *q); // abre LegacyTube ja buscando `q` (ex. highlights da Arena)
void legacytubeui_evento(const SDL_Event *e);
void legacytubeui_atualizar(float dt, Uint32 agora);
void legacytubeui_desenhar(Uint32 agora);
int  legacytubeui_quer_sair(void);
int  legacytubeui_pediu_relogio(void);
// O menu do player (ltmenu.c), aba "A seguir": a lista da pagina do video com
// os mesmos filtros (o primeiro e o da reproducao automatica) e o toque num
// deles pelo mesmo caminho da pagina. tocar_item: 0 = nao deu agora.
int  legacytubeui_a_seguir(LtItem *out, int max);
int  legacytubeui_tocar_item(const LtItem *it);
// A PAGINA DO VIDEO, onde ele toca numa caixa (app.c, ltPaginaPasso). aberta: 1 =
// na tela. do_atual: a pagina passa a ser a do video que o player tem (abre se
// preciso); `aSeguir` = o foco ja na lista. 0 = nao ha pagina para ele.
int  legacytubeui_pagina_aberta(void);   // a pagina do video ou, no visual Canais, o canal na tela
int  legacytubeui_canais(void);          // o canal (ou o Teatro, sempre 1) ocupa a tela: 1 = com os controles, 2 = so o video ou a programacao (o relogio sai: a hora esta nela), 0 = nao
int  legacytubeui_pagina_do_atual(int aSeguir);
// THE DOWN ROW (ltfaixa_ui.inc): the suggested videos and the comments over the full-screen video, which
// stays full screen. abrir: 0 = no LegacyTube video. evento: 1 = the key was of the row (it is open).
// desenhar: over the player, each frame. topo: where the subtitles must end (px; 0 = no row).
int   legacytubeui_faixa_abrir(void);
int   legacytubeui_faixa_aberta(void);
void  legacytubeui_faixa_fechar(void);
int   legacytubeui_faixa_evento(const SDL_Event *e);
void  legacytubeui_faixa_desenhar(Uint32 agora);
float legacytubeui_faixa_topo(void);
// 1 = um titulo ou uma lista cobre a pagina (app.c, antes de cada _atualizar): o
// video fica no canto e a contagem do "A seguir" espera a pagina voltar a vista.
void legacytubeui_coberta(int sim);

#endif
