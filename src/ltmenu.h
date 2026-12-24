// O MENU DO PLAYER DO LEGACYTUBE (Nuvio Legacy+, step 3; mockup "LegacyTube
// player menu"): uma folha que sobe por cima do video com titulo, canal,
// visualizacoes, curtidas e "nao gostei" (Return YouTube Dislike), o capitulo
// que toca, o proximo trecho do SponsorBlock, o tempo, e as abas Qualidade,
// Audio, Legendas, Velocidade, Capitulos, Comentarios e Mais.
//
// ABRE: OK com os controles escondidos (pausa e abre: a folha fica sobre o
// video pausado), a tecla Menu, ou o botao "Opcoes" da fileira do player
// (toque no celular). VOLTAR fecha (e retoma, se foi a pausa que abriu).
// TV: abas com ESQUERDA/DIREITA, BAIXO entra no conteudo; cartoes em grade,
// linhas em lista. Celular: toque e arrasto. Foco = cartao branco com texto
// escuro (1.04 no movimento completo); o que esta valendo leva um tom azul.
//
// O que troca a fonte (qualidade, faixa de audio) passa por
// legacytube_trocar: o player abre o .mpd novo no mesmo ponto. Velocidade,
// legenda e capitulo mexem no player na hora.
//
// Tambem daqui: os capitulos do YouTube na fileira de capitulos do player
// (ltmenu_capitulos) e a previa do storyboard na barra (ltmenu_previa), que
// some no modo aparelho fraco.
#ifndef NV_LTMENU_H
#define NV_LTMENU_H
#include <SDL2/SDL.h>
#include "mkv.h"

// O que o player faz depois de um gesto no menu (ltmenu_pedido).
enum { LTM_NADA = 0, LTM_FECHOU = 1, LTM_RETOMAR = 2, LTM_ALTERNAR = 3 };

// 1 quando o player toca um video do LegacyTube (o menu pode abrir).
int  ltmenu_disponivel(void);
// dePausa = 1: abriu porque a pessoa pausou (VOLTAR retoma).
void ltmenu_abrir(int dePausa);
// Pela pagina do video, com o video na caixa dela: abre ja nesta aba.
enum { LTM_AB_QUALIDADE = 0, LTM_AB_LEGENDAS = 2, LTM_AB_VELOCIDADE = 3 };
void ltmenu_abrir_em(int aba);
// Ate onde a folha sobe nessa pagina com o celular em pe: o pe da caixa do video
// (px da tela real; 0 = livre). So vale com o video na caixa.
void ltmenu_teto(float y);
int  ltmenu_aberto(void);
void ltmenu_fechar(void);
// Com o menu aberto, a tecla e dele: 1 = consumiu.
int  ltmenu_evento(const SDL_Event *e);
// O pedido ao player (LTM_*), lido uma vez por quadro pelo player.
int  ltmenu_pedido(void);
void ltmenu_atualizar(float dt, Uint32 agora);
void ltmenu_desenhar(Uint32 agora);

// Os capitulos do video do LegacyTube que toca, no formato da fileira de
// capitulos do player. 0 = nenhum (ou nao e LegacyTube).
int  ltmenu_capitulos(MkvCap *c, int max);
// PREVIA DO STORYBOARD na busca: desenha o quadro de `pos` sobre a barra
// (bx, bw, yBarra na tela virtual do player; frac = posicao do botao). 1 =
// desenhou (o player nao desenha a sua).
int  ltmenu_previa(float bx, float bw, float frac, float yBarra, double pos, float a);

#endif
