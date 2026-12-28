// The arithmetic of the moving cover: how strong, which part of the picture, the beat, and the watch for slowness.
#include "lmmove.h"
#include <math.h>
#include <stdio.h>
#include "lmmove_puro.inc"
#define CHECA(c) do { if (!(c)) { printf("lmmove.c:%d: %s\n", __LINE__, #c); return 1; } } while (0)
static int perto(float a, float b) { return fabsf(a - b) < 0.001f; }
int main(void) {
  float x, y, p = 0, m, r;
  int i;
  CHECA(lmm_forca(LMM_PARADA) == 0.0f && lmm_forca(LMM_SUAVE) > 0.0f && lmm_forca(LMM_VIVA) > lmm_forca(LMM_SUAVE) && lmm_forca(9) == 0.0f);
  lmm_corte(1.0f, 1.0f, &x, &y); CHECA(perto(x, 1) && perto(y, 1));
  lmm_corte(16.0f / 9.0f, 1.0f, &x, &y); CHECA(perto(x, 9.0f / 16.0f) && perto(y, 1));
  lmm_corte(0.5f, 1.0f, &x, &y); CHECA(perto(x, 1) && perto(y, 0.5f));
  lmm_corte(0.0f, 1.0f, &x, &y); CHECA(perto(x, 1) && perto(y, 1));
  // The beat: without bass nothing moves; a hit goes in at once and dies slowly, all the way to zero.
  for (i = 0; i < 60; i++) p = lmm_ritmo(p, 0.0f, 0.016f);
  CHECA(p == 0.0f);
  for (i = 0; i < 6; i++) p = lmm_ritmo(p, 1.0f, 0.016f);
  CHECA(p > 0.7f && p <= 1.0f);
  x = p; for (i = 0; i < 6; i++) p = lmm_ritmo(p, 0.0f, 0.016f);
  CHECA(p > 0.5f && p < x);
  for (i = 0; i < 200; i++) p = lmm_ritmo(p, 0.0f, 0.016f);
  CHECA(p == 0.0f);
  CHECA(lmm_ritmo(0.0f, 50.0f, 5.0f) <= 1.0f && lmm_ritmo(0.5f, -3.0f, 5.0f) == 0.0f);
  // The watch: 60 and 30 pictures a second are fine for ever, one hiccup too; 15 stops it after some seconds, not at once.
  m = r = 0; for (i = 0; i < 6000; i++) CHECA(!lmm_vigia(&m, &r, 0.0167f));
  CHECA(!lmm_vigia(&m, &r, 0.4f)); for (i = 0; i < 600; i++) CHECA(!lmm_vigia(&m, &r, 0.0167f));
  m = r = 0; for (i = 0; i < 6000; i++) CHECA(!lmm_vigia(&m, &r, 0.0334f));
  m = r = 0; for (i = 0; i < 45; i++) CHECA(!lmm_vigia(&m, &r, 0.0667f));
  for (i = 0; i < 60 && !lmm_vigia(&m, &r, 0.0667f); i++) { }
  CHECA(i < 60);
  CHECA(!lmm_vigia(&m, &r, 0.0f));
  puts("lmmove: ok");
  return 0;
}
