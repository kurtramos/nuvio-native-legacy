// JOGOS: os jogos de hoje montados a partir dos CATALOGOS DE EVENTOS dos addons
// da pessoa (Nuvio Live Sports, HighFly, StremVerse...), com o mesmo jogo de
// addons diferentes juntado numa linha so. E a parte que o Nuvio One faz e a
// 2.1 nao faz: o hub de esportes da 2.1 casa o jogo com o CANAL do guia; aqui
// cada jogo traz as entradas de todos os addons que o transmitem.
//
// Sem placar externo de proposito: o scoreboard da ESPN recusou (403) a rede
// em que isto foi feito, e os addons ja dizem o que esta ao vivo e o que vem.
//
// Tela provisoria em jogosui.c. Este modulo nao desenha nada: rede em fios
// proprios, tudo sob uma trava, leitura por copia no fio da tela.
#ifndef NV_JOGOS_H
#define NV_JOGOS_H
#include <stddef.h>
#include <time.h>

#define JG_MAX_JOGOS    400
#define JG_MAX_ENTRADAS 3000
#define JG_MAX_ACHADOS  32

enum { JG_SEM_HORA = 0, JG_AO_VIVO = 1, JG_AGENDADO = 2 };

typedef struct {
  int  id;                 // estavel durante a sessao (indice do jogo)
  char titulo[160];        // "Utah State vs BYU" (o da primeira entrada, limpo)
  char liga[64];           // "NCAA Basketball", quando algum addon disse
  int  estado;             // JG_*
  time_t inicio;           // 0 = nao se sabe
  int  nAddons, nEntradas;
} JgJogo;

typedef struct {
  int  entrada;            // para jogos_item_da_entrada
  char addon[64];
  char titulo[160];        // como o addon escreveu
  int  aoVivo;
} JgAchado;

// Abre a sessao: le os catalogos de eventos de todos os addons ligados (em
// fundo, um fio por addon). Chamar de novo refaz do zero.
void jogos_abrir(void);
// Andamento: addons lidos de quantos. Devolve 1 quando todos responderam.
int  jogos_andamento(int *lidos, int *total);
// Copia os jogos (ao vivo primeiro, depois por horario, depois o resto; os
// achados em mais addons antes dentro de cada grupo). Devolve quantos.
int  jogos_lista(JgJogo *out, int max);
// As entradas do jogo `id`. Devolve quantas.
int  jogos_achados(int id, JgAchado *out, int max);
// Monta o CatItem da entrada (como a busca monta, com a origem do addon) e o
// acrescenta ao catalogo. Devolve o indice no catalogo, ou -1. Fio da tela.
int  jogos_item_da_entrada(int entrada);

// --- puro, exposto para teste ---------------------------------------------
// Minusculas ASCII, acento latino vira a letra, emoji e pontuacao viram
// espaco; espacos colapsados ("Fenerbahçe vs. Efes" -> "fenerbahce vs efes").
void jogos_normalizar(const char *s, char *dst, size_t n);
// 1 = titulo de CANAL ("📺 Sky Sports F1", "CA : TSN 1", "(4K) : SKY ..."),
// que fica no guia e nao vira jogo.
int  jogos_eh_canal(const char *titulo);
// Os dois lados de "A vs B" (tambem "vs.", " v ", " @ "), normalizados, sem o
// prefixo "LIVE", parenteses e o " - Day 2" do fim. 0 = nao e confronto.
int  jogos_lados(const char *titulo, char *a, char *b, size_t n);
// 1 quando os confrontos (a1,b1) e (a2,b2) sao o mesmo jogo, em qualquer
// ordem: cada lado divide uma palavra significativa com um lado do outro, e
// feminino ("W", "Women") so casa com feminino.
int  jogos_mesmo(const char *a1, const char *b1, const char *a2, const char *b2);
// "10 Dec 2026 · 02:30 UTC" (o releaseInfo do HighFly) em time_t; 0 se nao.
time_t jogos_hora_utc(const char *s);

#endif
