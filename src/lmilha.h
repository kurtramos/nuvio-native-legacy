// A ILHA DA MUSICA (Studio 2 / mockup "Music on other tabs", 22/12/2026): com
// a LegacyMusic tocando FORA da aba dela (lmForaOk em app.c), uma ilha pequena
// no alto a direita mostra a capa, o nome e dois botoes, Pausar/Tocar e Parar.
// Antes nao havia como parar a musica sem voltar para a aba. As teclas de
// midia do controle (Play/Pause, Stop) valem em qualquer aba (app.c).
#ifndef NV_LMILHA_H
#define NV_LMILHA_H
// A cada quadro, pelo app.c. `barraFim` = onde acaba (y, com os alvos do dedo) a barra fixa que a
// tela tem no alto com abas e botoes ate a direita; 0 = nao tem, a ilha fica ao lado do relogio.
void lmilha_definir(int visivel, float barraFim);
void lmilha_desenhar(void);
#endif
