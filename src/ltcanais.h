// OS CANAIS DO LEGACYTUBE (visual "Canais"): a lista de um canal vira a grade de um dia.
//
// Puro: sem SDL, sem GL, sem relogio proprio. A mesma lista, no mesmo dia, da sempre a mesma grade,
// em qualquer aparelho: as duracoes tocam em volta, a partir da meia-noite local `dia`, comecando
// num ponto que depende do dia e da `semente` (a impressao do canal). Quem chega no meio entra no
// segundo certo (LtcnProg.ini diz quando o programa comecou).
#ifndef NV_LTCANAIS_H
#define NV_LTCANAIS_H
#include "legacytube.h"

#define LTCN_DIA 86400LL
#define LTCN_SEM_DUR 600L       // a video whose length the feed did not tell (the subscriptions)
#define LTCN_MIN_S 20L          // mais curto que isto nao e programa
#define LTCN_MAX_S (6L * 3600L) // mais longo que isto tomaria o dia

typedef struct { int idx; long long ini, fim; } LtcnProg;   // segundos Unix; [ini, fim)

unsigned ltcanais_semente(const char *chave);
// 1 = pode passar num canal: tem id e duracao conhecida, nao e ao vivo nem Short.
int  ltcanais_serve(const LtItem *it);
// Tira o que nao serve e os repetidos, corta em `max` e escreve as duracoes. Devolve quantos ficam.
int  ltcanais_limpar(LtItem *v, int n, int max, long *dur);
// The same. With next to nothing left, videos of unknown length come in too, as LTCN_SEM_DUR in the grid
// (LtItem.duracao stays 0: the page starts them from the beginning).
int  ltcanais_limpar_feed(LtItem *v, int n, int max, long *dur);
// O programa no ar em `t`. 0 = lista vazia.
int  ltcanais_em(const long *dur, int n, long long dia, unsigned semente, long long t, LtcnProg *out);
// Os programas que tocam em [de, ate), em ordem. Devolve quantos (ate `max`).
int  ltcanais_janela(const long *dur, int n, long long dia, unsigned semente,
                     long long de, long long ate, LtcnProg *out, int max);
// Com um programa ja tocando desde `ini` (a pessoa voltou ao comeco ou pulou para o proximo): ele e
// os que vem depois dele na lista, ate `ate`.
int  ltcanais_segue(const long *dur, int n, int idx, long long ini, long durAtual,
                    long long ate, LtcnProg *out, int max);
#endif
