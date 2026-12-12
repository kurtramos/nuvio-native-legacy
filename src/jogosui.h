// JOGOS (tela provisoria): os jogos que os addons de esporte listam, o mesmo
// jogo de addons diferentes numa linha, e a direita TODOS os links que os
// addons devolvem para ele (jogos.h). OK num link toca (app.c poe os links do
// jogo na lista de fontes, para a folha do player trocar entre eles); OK numa
// entrada sem link abre a pagina dela, como antes. Provisoria: quando a 2.1
// sair, o achador entra no hub dela.
#ifndef NV_JOGOSUI_H
#define NV_JOGOSUI_H
#include <SDL2/SDL.h>

void jogosui_abrir(void);
void jogosui_evento(const SDL_Event *e);
void jogosui_atualizar(float dt, Uint32 agora);
void jogosui_desenhar(Uint32 agora);
int  jogosui_quer_sair(void);
int  jogosui_pediu_relogio(void);
// Indice no catalogo do item a abrir (OK numa entrada), uma vez; -1 sem pedido.
int  jogosui_pediu_abrir(void);
// O link escolhido (entrada e posicao, ver jogos_links_fontes), uma vez; 0 sem pedido.
int  jogosui_pediu_link(int *entrada, int *link);

#endif
