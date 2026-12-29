// The Stadium of the Legacy Arena: mixing the colours and the points of the court.
#include "arcena.h"
#include "jogos.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void) {
  // 2 x 2 pixels: neutral, home light, away light, both past white.
  const unsigned char n[12] = { 10, 20, 30, 10, 20, 30, 10, 20, 30, 250, 250, 250 };
  const unsigned char c[12] = { 0, 0, 0, 255, 0, 0, 0, 255, 0, 255, 255, 0 };
  const unsigned char casa[3] = { 100, 0, 50 }, fora[3] = { 0, 200, 0 };
  unsigned char s[16], u[4];
  float x, y, x2, y2;
  arcena_compor(n, c, 2, 2, 1, casa, fora, s);
  assert(s[0] == 10 && s[1] == 20 && s[2] == 30 && s[3] == 255);
  assert(s[4] == 110 && s[5] == 20 && s[6] == 80);
  assert(s[8] == 10 && s[9] == 220 && s[10] == 30);
  assert(s[12] == 255 && s[13] == 255 && s[14] == 255);   // never wraps around
  arcena_compor(n, c, 2, 2, 2, casa, fora, u);            // small devices: the four become one
  assert(u[3] == 255 && u[0] > 100 && u[0] < 130);
  assert(arcena_aspecto(ARCENA_CAPA, 0) > 1.7f && arcena_aspecto(ARCENA_CAPA_PE, 1) < 0.5f);
  for (int l = 0; l < ARCENA_CAPA; l++) {
    ArcQuadro q = arcena_quadro(l, 0), p = arcena_quadro(l, 1);
    assert(arcena_aspecto(l, 0) > 1.0f && q.x > 0 && q.x + q.w < 1 && p.x > 0 && p.x + p.w < 1);
  }
  assert(arcena_lugar(JG_ESP_BASQUETE) == ARCENA_QUADRA && arcena_lugar(JG_ESP_HOQUEI) == ARCENA_GELO && arcena_lugar(JG_ESP_FUTEBOL) == ARCENA_CAMPO);
  arcena_projetar(0, 0, 0, &x, &y); assert(x > 0.499f && x < 0.501f);          // the middle is the middle
  arcena_projetar(-47, 0, 25, &x, &y); arcena_projetar(47, 0, 25, &x2, &y2);
  assert(x > 0 && x2 < 1 && x + x2 > 0.999f && x + x2 < 1.001f && y > 0 && y < 1);   // mirrored and inside
  arcena_projetar(-47, 0, -25, &x2, &y2); assert(y2 < y && x2 > x);            // the far side is higher and narrower
  arcena_projetar(-41.8f, 10, 0, &x, &y); arcena_projetar(-41.8f, 0, 0, &x2, &y2); assert(y < y2);
  puts("arcena: ok");
  return 0;
}
