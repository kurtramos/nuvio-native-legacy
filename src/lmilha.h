// A ILHA DA MUSICA (Studio 2 / mockup "Music on other tabs", 22/12/2026): com
// a LegacyMusic tocando FORA da aba dela (lmForaOk em app.c), uma ilha pequena
// no alto a direita mostra a capa, o nome e dois botoes, Pausar/Tocar e Parar.
// Antes nao havia como parar a musica sem voltar para a aba. As teclas de
// midia do controle (Play/Pause, Stop) valem em qualquer aba (app.c).
#ifndef NV_LMILHA_H
#define NV_LMILHA_H
void lmilha_definir(int visivel);   // a cada quadro, pelo app.c
void lmilha_desenhar(void);
#endif
