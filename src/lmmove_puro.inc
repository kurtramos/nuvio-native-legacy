// The arithmetic of lmmove.c, without GL (tests/lmmove.c includes it alone).
float lmm_forca(int f) { return f == LMM_SUAVE ? 0.8f : f == LMM_VIVA ? 1.35f : 0.0f; }
void lmm_corte(float s, float d, float *ex, float *ey) {
  *ex = *ey = 1.0f;
  if (s < 0.01f || d < 0.01f) return;
  if (s > d) *ex = d / s; else *ey = s / d;
}
float lmm_ritmo(float antes, float grave, float dt) {
  float alvo = grave < 0.0f ? 0.0f : grave > 1.0f ? 1.0f : grave, k = dt * (alvo > antes ? 16.0f : 4.0f), r;
  r = antes + (alvo - antes) * (k > 1.0f ? 1.0f : k);
  return r < 0.002f ? 0.0f : r;
}
// Slow = on average fewer than ~22 pictures a second, for four seconds in a row.
int lmm_vigia(float *media, float *ruim, float dt) {
  if (dt <= 0.0f) return 0;
  *media = *media <= 0.0f ? dt : *media + (dt - *media) * 0.06f;
  *ruim = *media > 0.045f ? *ruim + dt : 0.0f;
  return *ruim > 4.0f;
}
