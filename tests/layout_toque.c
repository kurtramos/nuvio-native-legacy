// The size of the touch pages on a phone, a car screen and a tablet (layout_toque_fator_dp).
#include "../src/layout.h"
#include <stdio.h>
static int falhas;
#define CONFERE(c, m) do { if (!(c)) { printf("FALHA: %s\n", m); falhas++; } } while (0)
int main(void) {
  float ant = 1.0f, visto = 0.0f;
  CONFERE(layout_toque_fator_dp(0.0f) == 1.0f, "unknown size: as before");
  CONFERE(layout_toque_fator_dp(320.0f) == 1.0f && layout_toque_fator_dp(412.0f) == 1.0f, "phones keep their size");
  CONFERE(layout_toque_fator_dp(600.0f) < 0.63f && layout_toque_fator_dp(600.0f) > 0.61f, "1024x600 car screen");
  CONFERE(layout_toque_fator_dp(1200.0f) == layout_toque_fator_dp(600.0f), "a big tablet never gets tiny");
  for (float dp = 300.0f; dp <= 1000.0f; dp += 1.0f) {
    float k = layout_toque_fator_dp(dp), v = 360.0f / k;
    CONFERE(k <= ant && ant - k < 0.01f, "no jumps");
    CONFERE(v >= visto && (dp < 420.0f || v <= dp), "never smaller than the real thing");
    ant = k; visto = v;
  }
  printf(falhas ? "layout_toque: %d falhas\n" : "layout_toque: ok\n", falhas);
  return falhas != 0;
}
