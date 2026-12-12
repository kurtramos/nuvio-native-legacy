// tests/lmanim.sh: as contas puras do movimento da LegacyMusic (src/lmanim.c).
#include "../src/lmanim.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

// Uma capa 16x16 de duas cores: metade de cima `a`, metade de baixo `b`.
static void capa2(unsigned char *px, const unsigned char a[3], const unsigned char b[3]) {
  for (int i = 0; i < 256; i++) {
    const unsigned char *c = i < 128 ? a : b;
    px[i * 4] = c[0]; px[i * 4 + 1] = c[1]; px[i * 4 + 2] = c[2]; px[i * 4 + 3] = 255;
  }
}
static int domina(LmCor c, int canal) {
  float v[3] = { c.r, c.g, c.b };
  return v[canal] > v[(canal + 1) % 3] && v[canal] > v[(canal + 2) % 3];
}

int main(void) {
  unsigned char px[16 * 16 * 4];
  LmCor c[3];
  int ok;

  OK(fabsf(lmanim_onda(0.0, 16.0f)) < 1e-5f && fabsf(lmanim_onda(8.0, 16.0f) - 1.0f) < 1e-4f &&
     fabsf(lmanim_onda(16.0, 16.0f)) < 1e-4f, "onda: 0 no inicio, 1 na metade, volta ao fim");
  OK(fabsf(lmanim_respira(1.2) - 1.0f) < 1e-4f, "respira: cheia em 1,2 s (ciclo de 2,4 s)");
  ok = 1;
  for (int i = 0; i < 4; i++) for (double t = 0.0; t < 3.0; t += 0.037) {
    float h = lmanim_eq(t, i, 1.0f);
    ok &= h >= 0.3f - 1e-5f && h <= 1.0f + 1e-5f;
  }
  OK(ok, "eq: alturas entre 0,3 e 1");
  OK(lmanim_eq(0.45, 0, 0.0f) == 0.3f, "eq: sem energia (pausa) fica no minimo");
  OK(lmanim_eq(0.45, 0, 1.0f) != lmanim_eq(0.45, 1, 1.0f), "eq: barras fora de fase");

  lmanim_cores(NULL, c);
  OK(c[0].r == LM_ROSA_R && c[0].g == LM_ROSA_G, "cores: sem capa = o rosa da LegacyMusic");

  { const unsigned char ver[3] = { 220, 30, 40 }, azul[3] = { 20, 40, 210 };
    capa2(px, ver, azul);
    lmanim_cores(px, c);
    OK((domina(c[0], 0) && domina(c[1], 2)) || (domina(c[0], 2) && domina(c[1], 0)),
       "cores: capa vermelha e azul da as duas"); }
  { const unsigned char cinza[3] = { 120, 120, 120 }, preto[3] = { 5, 5, 5 };
    capa2(px, cinza, preto);
    lmanim_cores(px, c);
    OK(c[0].r == LM_ROSA_R, "cores: capa cinza cai no rosa"); }
  { const unsigned char verde[3] = { 30, 200, 60 };
    capa2(px, verde, verde);
    lmanim_cores(px, c);
    ok = domina(c[0], 1) && memcmp(&c[1], &c[0], sizeof c[0]) && memcmp(&c[2], &c[0], sizeof c[0]);
    OK(ok, "cores: capa de uma cor da tres tons diferentes"); }
  ok = 1;
  for (int i = 0; i < 3; i++) ok &= c[i].r >= 0 && c[i].r <= 1 && c[i].g >= 0 && c[i].g <= 1 && c[i].b >= 0 && c[i].b <= 1;
  OK(ok, "cores: dentro de 0..1");

  if (falhas) { printf("%d falha(s)\n", falhas); return 1; }
  printf("tudo ok\n");
  return 0;
}
