// MULTIVIEW (NOSSO, ANTES DA 2.1 DO UPSTREAM): 2 a 4 canais/links ao vivo na
// tela ao mesmo tempo. Ver o comentario no alto de multivisao.c e a secao
// "Multiview (ours, pre-2.1)" em docs/KURT-FORK.md (o que reconciliar quando
// o multiview do iqui27 chegar).
//
// Quem pede: o guia (opcoes do canal, "Adicionar ao multiview") e a Arena
// (segurar OK num link). O pedido fica aqui; app.c o atende no passo seguinte
// (para o player principal, semeia o que estava tocando e abre a tela).
// FIO PRINCIPAL em tudo.
#ifndef NV_MULTIVISAO_H
#define NV_MULTIVISAO_H
#include <SDL2/SDL.h>
#include <stddef.h>
#include "mediaurl.h"

#define MV_MAX 4
enum { MV_ORIG_NADA = 0, MV_ORIG_CANAL = 1, MV_ORIG_LINK = 2, MV_ORIG_TUBE = 3 };

// Uma fonte de quadro: de onde veio (para voltar a tela cheia pelo caminho
// normal) e a URL ja resolvida com os cabecalhos ("Nome: valor" por linha).
typedef struct {
  int  origem;                    // MV_ORIG_*
  char id[1024];                  // canal: o id do guia
  char nome[160];                 // o que o quadro mostra
  char base[2048];                // canal: a base do addon (NV_ADDON_URL_MAX; nunca no log)
  int  entrada, link;             // link da Arena (jogos.h)
  char url[NV_MEDIA_URL_MAX];
  char cab[512];
} MvFonte;

// 1 nesta plataforma ha multiview (Android). Fora dele o item nem aparece.
int  mv_disponivel(void);
// O rotulo do item no guia/Arena: "Adicionar ao multiview" ou, depois de
// "Trocar canal" no multiview, "Trocar no multiview".
const char *mv_rotulo_acao(void);

// Pedidos (guia, Arena). Ficam guardados ate app.c atender.
void mv_pedir_canal(const char *id, const char *nome, const char *base);
void mv_pedir_tube(void);   // the live video of LegacyTube that plays
void mv_pedir_link(int entrada, int link, const char *titulo);

// app.c: o pedido pendente (1 = havia; ele sai da fila).
int  mv_pedido(MvFonte *f);
// Preenche f->url quando da para resolver aqui (Xtream, lista M3U, link da
// Arena). 1 = tem URL.
int  mv_resolver(MvFonte *f);
// 1 = cabe mais este quadro (mostra o motivo na ilha quando nao cabe). `extra`
// = quadros que entram junto (o que tocava, semeado).
int  mv_cabe(const MvFonte *f, int extra);
// Acrescenta (ou troca, depois de "Trocar canal") o quadro. 1 = entrou.
int  mv_adicionar(const MvFonte *f);
int  mv_n(void);
void mv_abrir(void);
int  mv_aberto(void);
void mv_encerrar(void);   // o perfil ou a conta saiu: fecha e esquece os canais, que eram dele

// Tela (app.c roteia enquanto mv_aberto()).
void mv_evento(const SDL_Event *e);
void mv_atualizar(float dt, Uint32 agora);
void mv_desenhar(Uint32 agora);

// Saidas para app.c: tela cheia de um quadro (o multiview ja fechou) e ir ao
// guia escolher um canal (trocar/acrescentar).
int  mv_pediu_tela_cheia(MvFonte *f);
int  mv_pediu_guia(void);
// guia.c, ao abrir: 1 = o guia vem para escolher um canal deste multiview (o de
// antes, com "Adicionar ao multiview" nas opcoes; o Guia v5 tem o multiview
// dele). Consome.
int  mv_guia_escolher(void);
#endif
