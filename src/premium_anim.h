// MOVIMENTO "PREMIUM" (LegacyTube; feito para servir tambem as outras telas
// novas): o nivel de movimento que a TV aguenta e algumas contas de
// animacao com relogio proprio, sem estado global e sem alocacao.
//
// NIVEL (pa_nivel), decidido a cada chamada pelos Ajustes e pela GPU:
//   PA_PARADO  "Animacoes reduzidas" (da pessoa ou do degrau 3 do governador,
//              gpunivel.h): nada se move sozinho; troca direta.
//   PA_LEVE    GPU fraca (ptv_gpu_fraca_atual: Mali-4xx/Midgard, a caixa de
//              1 GB com Mali-450) ou EFEITOS LEVES/MINIMOS: so esvanecer e
//              deslizar curto. Sem Ken Burns, sem copia desfocada, sem luz
//              varrendo, sem sombra grande: nada que reamostre imagem de tela
//              cheia a cada quadro.
//   PA_RICO    o resto: tudo.
// O que anima por mola continua obedecendo anim_politica_reduzida (anim.h).
#ifndef NV_PREMIUM_ANIM_H
#define NV_PREMIUM_ANIM_H
#include "gfx.h"
#include <SDL2/SDL.h>

enum { PA_PARADO = 0, PA_LEVE = 1, PA_RICO = 2 };
int pa_nivel(void);

// Saida cubica (parte rapido, assenta devagar, sem repique) e a suave.
float pa_saida(float t);
float pa_suave(float t);

// Progresso 0..1 (ja suavizado na saida) de uma entrada que comeca em
// `inicio` + `atrasoMs` e dura `durMs`. `inicio` pode estar no futuro (atraso
// de fileira). inicio 0 ou PA_PARADO = 1 (ja entrou).
float pa_entrada(Uint32 inicio, float atrasoMs, float durMs, Uint32 agora);

// KEN BURNS: o retangulo onde desenhar a arte que cobre `area`, com zoom de
// 1+zoomIni ate 1+zoomFim e deslize (dx, dy) em px, ida e volta em
// `periodoMs` cada perna (suave nas pontas). `desde` = quando a arte entrou.
// Fora de PA_RICO devolve a area com o zoom inicial, parada.
GfxRect pa_ken_burns(GfxRect area, Uint32 desde, Uint32 agora, float periodoMs,
                     float zoomIni, float zoomFim, float dx, float dy);

// Interpolacao de retangulos (o "elemento compartilhado": a capa que cresce
// do cartao ate o lugar do player).
GfxRect pa_rect_mistura(GfxRect a, GfxRect b, float t);
// Escala em torno do centro e sobe `dy` px (o cartao em foco que cresce e se
// levanta).
GfxRect pa_rect_escala(GfxRect r, float s, float dy);

// O ANEL DA CONTAGEM ("toca em seguida"): trilho apagado, arco branco que
// avanca `frac` (0..1) a partir do topo e o triangulo de play no meio. `d` =
// diametro em px, centro (cx, cy).
void pa_anel_contagem(float cx, float cy, float d, float frac, float a);

#endif
