// DVR (nosso, pre-2.1) — a tela "Gravações": a lista das gravacoes (em curso
// com o ponto vermelho e o tempo, agendadas com Cancelar, prontas com
// Assistir/Apagar), o espaco usado/livre e o aviso de que a agenda so grava
// com o app aberto. Ver dvrlegacy.h (motor e nota do merge com o upstream).
//
// E uma CAMADA do app (app.c chama evento/desenho por cima de qualquer tela),
// aberta pela linha "Gravações" dos Ajustes (TV ao vivo e hub Legacy+), pelas
// opcoes do canal no guia (segurar OK) e pelo player. Assistir pede ao app
// (dvrl_pedir_tocar) e fecha; o app abre o player normal, com busca.
//
// CONTROLE: CIMA/BAIXO entre as gravacoes, ESQUERDA/DIREITA entre os botoes
// da linha, OK aperta (Apagar pede um segundo OK), VOLTAR fecha. TOQUE: cada
// botao e alvo proprio (>= 44 dp no modo Celular), o X fecha, arrastar rola.
#ifndef NV_DVRUI_H
#define NV_DVRUI_H
#include <SDL2/SDL.h>

void dvrui_abrir(void);
void dvrui_fechar(void);
int  dvrui_aberta(void);
void dvrui_evento(const SDL_Event *e);
void dvrui_desenhar(Uint32 agora);

#endif
