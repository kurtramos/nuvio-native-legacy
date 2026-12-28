// A PAGINA "ADDONS DE MUSICA" (Ajustes > LegacyMusic) e as pecas que o Studio
// tambem usa. O app nao traz nem sugere addon nenhum: ver lmaddon.h.
//
// TELA CHEIA por cima dos Ajustes, como a do Equalizador (eqtela.h): quem a
// hospeda repassa os eventos, chama lmaddontela_atualizar antes de ler o
// teclado, desenha a pagina por ultimo e o teclado por cima dela.
//
// CONTROLE: CIMA/BAIXO na lista, DIREITA ou OK abre as opcoes do addon,
// SEGURAR OK pega para mover (setas movem, OK solta, Voltar cancela).
// TOQUE: tocar abre a folha de opcoes; arrastar pelos pontos move.
#ifndef NV_LMADDONTELA_H
#define NV_LMADDONTELA_H
#include <SDL2/SDL.h>
#include "gfx.h"

void lmaddontela_abrir(void);             // as fontes: servidor, pendrive, addons, YouTube Music
void lmaddontela_abrir_capa(void);        // so a capa que se move
const char *lmaddontela_capa_nome(void);  // a escolha de agora, traduzida
void lmaddontela_abrir_giro(void);        // so a velocidade do disco (V2 e V3)
float lmaddontela_giro_volta(void);         // segundos de uma volta
const char *lmaddontela_giro_nome(void);  // a escolha de agora, traduzida
void lmaddontela_fechar(void);
int  lmaddontela_aberta(void);
void lmaddontela_evento(const SDL_Event *e);
void lmaddontela_atualizar(void);        // o que o teclado e o celular mandaram
void lmaddontela_desenhar(Uint32 agora);

// O ladrilho de um addon: a primeira letra do nome, com a cor tirada do nome
// (eles nao trazem figura). nome == NULL = YouTube Music (a nota).
void lmaddon_ladrilho(GfxRect r, const char *nome, float a);

#endif
