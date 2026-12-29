// The sizes of "Interface resolution" (src/resolucao.h): the list, the lines of
// each choice, the shape of the surface and the notes of a size that did not hold.
#include "resolucao.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
  int i, v, seen = 0, last = 0;
  // Saved values never move: 0 to 3 are from before 900p and 1440p.
  assert(RES_AUTO == 0 && RES_1080 == 1 && RES_4K == 2 && RES_720 == 3 && RES_900 == 4 && RES_1440 == 5 && RES_N == 6);
  // The list has every value once: Automatic, then from light to sharp, 4K last.
  for (i = 0; i < RES_N; i++) {
    v = res_lista_valor(i);
    assert(v >= 0 && v < RES_N && !(seen & (1 << v)));
    seen |= 1 << v;
    assert(res_lista_indice(v) == i);
    if (i && v != RES_4K) { assert(res_linhas(v, 1) > last); last = res_linhas(v, 1); }
  }
  assert(res_lista_valor(0) == RES_AUTO && res_lista_valor(RES_N - 1) == RES_4K);
  assert(res_lista_valor(-1) == -1 && res_lista_valor(RES_N) == RES_N && res_lista_indice(99) == 99);
  puts("ok  the list goes from light to sharp and saved values stay");

  assert(!res_linhas(RES_AUTO, 1) && !res_linhas(RES_4K, 1));
  assert(res_linhas(RES_720, 0) == 720 && res_linhas(RES_900, 0) == 900 && res_linhas(RES_1080, 0) == 1080);
  assert(res_linhas(RES_1440, 1) == 1440 && res_linhas(RES_1440, 0) == 1080);
  puts("ok  1440p only where the panel has more than 1080 lines");

  assert(res_largura(720, 1920, 1080) == 1280 && res_largura(900, 1920, 1080) == 1600 && res_largura(1440, 3840, 2160) == 2560);
  assert(res_largura(900, 0, 0) == 1600 && res_largura(900, 1080, 2400) == 1600);   // unknown or upright: 16:9
  assert(res_largura(900, 4096, 2160) == 1706 && res_largura(720, 1920, 720) == 1920);
  for (i = 600; i < 4200; i += 7) assert(!(res_largura(900, i, 1080) & 1));
  puts("ok  the surface has the shape of the screen and an even width");

  assert(!res_recuou(NULL, 1440) && !res_recuou(NULL, 2160));
  assert(res_recuou("1\n", 2160) && !res_recuou("1\n", 1440));        // 4K did not hold: 1440p may still try
  assert(res_recuou("1440\n", 1440) && res_recuou("1440\n", 2160));   // 1440p did not hold: neither does 4K
  puts("ok  a size that did not hold");

  assert(res_linhas_boost(RES_1440, "1440\n") == 1080);               // Boost goes back to what the session had
  assert(res_linhas_boost(RES_1440, NULL) == 1440 && res_linhas_boost(RES_1440, "1\n") == 1440);
  assert(res_linhas_boost(RES_900, "1440\n") == 900 && !res_linhas_boost(RES_4K, "1440\n") && !res_linhas_boost(RES_AUTO, NULL));
  puts("ok  Boost never brings back a 1440p that did not hold");
  return 0;
}
