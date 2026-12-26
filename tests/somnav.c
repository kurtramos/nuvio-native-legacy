// Sounds when moving: every one is short, heard, and ends in silence (no crack).
#include "../src/somnav.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc, char **argv) {
  short b[SOMNAV_MAX], ant[SOMNAV_MAX];
  int falhas = 0;
  for (int id = 0; id <= SN_N; id++) {
    int n = somnav_gerar(id, b, SOMNAV_MAX), pico = 0, corte = 0;
    if (id == SN_NADA || id >= SN_SISTEMA) { falhas += n != 0; continue; }
    for (int i = 0; i < n; i++) { if (abs(b[i]) > pico) pico = abs(b[i]); if (abs(b[i]) >= 24000) corte++; }
    if (n < 500 || pico < 2400 || corte > 12 || abs(b[n - 1]) > 600 || abs(b[0]) > 600 || (id > 1 && !memcmp(b, ant, 1000))) { printf("FAIL %d n=%d peak=%d cut=%d end=%d\n", id, n, pico, corte, b[n - 1]); falhas++; }
    printf("%d n=%d peak=%d cut=%d\n", id, n, pico, corte);
    memcpy(ant, b, sizeof ant);
    if (argc > 1) { char a[600]; FILE *f; snprintf(a, sizeof a, "%s/%d.raw", argv[1], id); f = fopen(a, "wb"); if (f) { fwrite(b, 2, (size_t)n, f); fclose(f); } }
  }
  if (!falhas) puts("somnav: PASS");
  return falhas != 0;
}
