// A TELA DO EQUALIZADOR (Legacy+ step 3): por cima dos Ajustes (linha
// "Equalizador", tambem no hub Legacy+) ou da LegacyMusic (menu da musica).
// Quem a hospeda repassa os eventos e desenha por ultimo enquanto ela esta
// aberta; ela registra os proprios alvos de ponteiro (ponteiro_camada).
//
// O QUE TEM (mockup "Legacy+ Settings > LegacyMusic · Sound"): Ligado/Desligado,
// "Usar em" (LegacyMusic, LegacyTube, filmes e series), as predefinicoes em
// pilulas (a escolhida branca com texto escuro), a coluna PRE-AMP e as 10
// barras verticais (preenchimento rosa fino a partir do centro, bolinha
// branca com halo rosa, dB em cima e frequencia embaixo) com a curva de
// resposta atras, os botoes redondos de Graves e Agudos e o Limitador.
// Mexer numa banda vira Personalizado; trocar de predefinicao anima as barras.
//
// CONTROLE: CIMA/BAIXO entre as linhas (topo, predefinicoes, controles);
// nos controles ESQUERDA/DIREITA escolhem a barra (pre-amp, 10 bandas,
// graves, agudos, limitador) e CIMA/BAIXO mudam 1 dB. VOLTAR nos controles
// sobe para as predefinicoes; de novo fecha. TOQUE: arrastar uma barra ou um
// botao redondo muda o valor; tocar nas pilulas escolhe. Telas estreitas
// empilham as barras em duas linhas e a pagina rola com o dedo.
#ifndef NV_EQTELA_H
#define NV_EQTELA_H
#include <SDL2/SDL.h>

void eqtela_abrir(void);
void eqtela_fechar(void);
int  eqtela_aberta(void);
void eqtela_evento(const SDL_Event *e);
void eqtela_desenhar(Uint32 agora);

#endif
