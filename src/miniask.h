// "CONTINUAR ASSISTINDO?" — o cartao pequeno do "Perguntar" (mini player,
// sairmodo.h; mockup TvAsk). Abre no Voltar de um canal ou de um video do
// LegacyTube com "Ao sair" = Perguntar: Mini player / So audio / Parar e
// "Lembrar minha escolha" (grava a linha dos Ajustes). Na LegacyMusic
// ("Ao sair do app" = Perguntar) pergunta na volta ao app: Continuar tocando /
// Parar. D-pad e toque; Voltar no cartao = Parar (fecha, como sempre).
//
// O cartao so guarda a resposta: quem age e o app.c (miniask_tomar).
#ifndef NV_MINIASK_H
#define NV_MINIASK_H
#include <SDL2/SDL.h>

enum { MINIASK_CANAL = 0, MINIASK_LT = 1, MINIASK_LM = 2 };

void miniask_abrir(int secao);
int  miniask_aberto(void);
void miniask_evento(const SDL_Event *e);
void miniask_atualizar(float dt);
void miniask_desenhar(void);
// A resposta pendente: SAIR_* (canal, LegacyTube) ou SAIRM_* (LegacyMusic),
// com a secao em *secao; -1 sem resposta. Consome.
int  miniask_tomar(int *secao);

#endif
