// A ILHA DA MUSICA (Studio 2 / mockup "Music on other tabs", 22/12/2026): com
// a LegacyMusic tocando FORA da aba dela (lmForaOk em app.c), a capa, o nome e
// dois botoes, Pausar/Tocar e Parar. Antes nao havia como parar a musica sem
// voltar para a aba. As teclas de midia do controle (Play/Pause, Stop) valem
// em qualquer aba (app.c).
//
// DOIS LUGARES, e em nenhum ela tapa a tela (25/12/2026):
//   - TV e telas deitadas: uma pilula da altura do relogio, ao lado dele. Onde
//     a tela tem uma barra no alto (`fim`) ela fica embaixo da barra, e quem
//     teria coisa ali desce com lmilha_descer (Busca, Legacy Arena).
//   - Celular e tablet EM PE: uma barra no pe da tela, numa faixa so dela
//     (layout_rodape_definir): as paginas ficam mais baixas.
#ifndef NV_LMILHA_H
#define NV_LMILHA_H
#include <SDL2/SDL.h>
#include "gfx.h"
// A cada quadro, pelo app.c, antes de desenhar as telas. `ocupa` = ha musica fora da aba, e o lugar
// dela fica guardado; `coberta` = ha um painel ou uma folha na frente: a pilula nao aparece (a
// barra do pe fica, nada passa por cima dela). `fim` = onde acaba (y, com os alvos do dedo) a barra
// fixa que a tela tem no alto com abas e botoes ate a direita; 0 = nao tem.
void lmilha_definir(int ocupa, int coberta, float fim, Uint32 agora);
// Antes de lmilha_definir: 1 = a tela tem controles ate o relogio (Agenda, Ajustes, Biblioteca...):
// a pilula fica curta, so a capa e os dois botoes, e eles param antes dela (lmilha_vaga).
void lmilha_curta(int sim);
// Onde comeca (px reais) o lugar da pilula na linha do relogio, tambem com um painel por cima; 0 = nao ha.
float lmilha_vaga(void);
void lmilha_desenhar(void);          // a pilula; nada com a tela em pe
void lmilha_desenhar_rodape(void);   // a barra do pe, por cima de tudo; nada com a tela deitada
// Quanto o que comeca em `topo` (px da camada ativa) desce para ficar abaixo da pilula; 0 sem ela.
float lmilha_descer(float topo);
// Focus by remote (app.c, next to the clock): the pill is on screen and takes the keys.
enum { LMILHA_SEM_FOCO, LMILHA_MUSICA, LMILHA_PAUSA, LMILHA_PARAR };
int  lmilha_visivel(void);
void lmilha_focar(int parada);
void lmilha_acionar(int parada);     // OK or a tap on that stop
// The song was picked: app.c opens LegacyMusic. Reads and clears.
int  lmilha_pediu_abrir(void);
// app.c, around that open: 1 before the page opens, 0 when it did not open.
void lmilha_abrindo(int sim);
// 1 once after LegacyMusic was opened from the song: the page lands on Now playing. Reads and clears.
int  lmilha_pediu_tocando(void);
// The time of the song as a line that runs round `r`, from the middle of the top, clockwise.
// raio in px, k 0..1. Used by every pill of the song.
void lmilha_tempo(GfxRect r, float raio, float esp, float k, float cr, float cg, float cb, float a);
// Ate onde vai um texto da linha [y0, y1) que correria para baixo da pilula.
float lmilha_limite(float y0, float y1, float xPadrao);
#endif
