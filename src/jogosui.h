// LEGACY ARENA (Nuvio Legacy+ step 5, rebrand de Jogos): placares ao vivo e
// agenda da ESPN (site.web.api.espn.com, arena.h), casamento com canais de IPTV
// (guia.h), times seguidos, lembretes, classificacao e TODOS os links dos
// addons de esporte (jogos.h).
#ifndef NV_JOGOSUI_H
#define NV_JOGOSUI_H
#include <SDL2/SDL.h>
#include "arena.h"

void jogosui_abrir(void);
// Os links do painel do jogo NA ORDEM DA TELA (com o filtro e "Melhores
// primeiro"), para o pulo automatico seguir a mesma ordem. 0 = sem painel.
int jogosui_ordem_links(int *entrada, int *link, int max);
// A game of the TV's home screen: its page opens as soon as the Arena has read it.
void jogosui_abrir_partida(int ligaIdx, const char *eventoId);
void jogosui_retomar(void);   // volta dos Ajustes: como estava
void jogosui_fechar(void);
void jogosui_evento(const SDL_Event *e);
void jogosui_atualizar(float dt, Uint32 agora);
void jogosui_em_espera(void);  // video na tela cheia cobre a Arena: o passo dela fica parado
void jogosui_desenhar(Uint32 agora);
int  jogosui_quer_sair(void);
int  jogosui_pediu_relogio(void);
// Indice no catalogo do item a abrir (OK numa entrada), uma vez; -1 sem pedido.
int  jogosui_pediu_abrir(void);
// O link escolhido (entrada e posicao, ver jogos_links_fontes), uma vez; 0 sem pedido.
int  jogosui_pediu_link(int *entrada, int *link);
// O painel de links de um jogo esta aberto (o mini player vai para a esquerda).
int  jogosui_painel_links_aberto(void);
// Onde acaba o cabecalho fixo da Arena (marca, abas e botoes), com os alvos do dedo.
float jogosui_cabecalho_fim(void);
// DIREITA no painel de links sem para onde andar (a lista, o fim das pilulas):
// com o mini player no ar, ela devolve a tela cheia (dono, 22/12/2026).
int  jogosui_direita_livre(void);
// Canal de IPTV casado escolhido na Legacy Arena ("Assistir · <canal>"), uma vez.
int  jogosui_pediu_canal(ArCanal *out);
// Busca de melhores momentos no LegacyTube escolhida na Legacy Arena, uma vez.
int  jogosui_pediu_highlights(char *out, size_t n);
// Um clipe da ESPN escolhido na aba Destaques da central (URL https e titulo).
int  jogosui_pediu_video(char *url, size_t nu, char *titulo, size_t nt);

#endif
