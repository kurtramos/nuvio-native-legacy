// Ver lmanim.h.
#include "lmanim.h"
#include <math.h>

#define LM_PI 3.14159265f

float lmanim_onda(double t, float periodo) {
  double f;
  if (periodo <= 0.0f) return 0.0f;
  f = fmod(t, (double)periodo) / (double)periodo;
  return 0.5f - 0.5f * cosf(2.0f * LM_PI * (float)f);
}

float lmanim_respira(double t) { return lmanim_onda(t, 2.4f); }

// Os periodos e fases do mockup (.9 s, .7 s +.2, 1 s +.1, .8 s +.3): cada
// barra no seu passo, entao o conjunto nunca "pulsa" junto.
float lmanim_eq(double t, int i, float energia) {
  static const float PER[4] = { 0.9f, 0.7f, 1.0f, 0.8f }, FASE[4] = { 0.0f, 0.2f, 0.1f, 0.3f };
  float o;
  if (energia <= 0.0f) return 0.3f;
  if (energia > 1.0f) energia = 1.0f;
  i &= 3;
  o = lmanim_onda(t + (double)FASE[i], PER[i]);
  return 0.3f + 0.7f * o * energia;
}

// --- cores da capa ------------------------------------------------------------------
static void hsv(float r, float g, float b, float *h, float *s, float *v) {
  float mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
  float mn = r < g ? (r < b ? r : b) : (g < b ? g : b), d = mx - mn;
  *v = mx;
  *s = mx > 0.0f ? d / mx : 0.0f;
  if (d <= 0.0f) { *h = 0.0f; return; }
  if (mx == r) *h = (g - b) / d;
  else if (mx == g) *h = 2.0f + (b - r) / d;
  else *h = 4.0f + (r - g) / d;
  *h /= 6.0f;
  if (*h < 0.0f) *h += 1.0f;
}
static LmCor rgb(float h, float s, float v) {
  float f, p, q, t;
  int i;
  LmCor c;
  h = h - floorf(h);
  h *= 6.0f; i = (int)h; f = h - (float)i;
  p = v * (1.0f - s); q = v * (1.0f - s * f); t = v * (1.0f - s * (1.0f - f));
  switch (i % 6) {
    case 0: c.r = v; c.g = t; c.b = p; break;
    case 1: c.r = q; c.g = v; c.b = p; break;
    case 2: c.r = p; c.g = v; c.b = t; break;
    case 3: c.r = p; c.g = q; c.b = v; break;
    case 4: c.r = t; c.g = p; c.b = v; break;
    default: c.r = v; c.g = p; c.b = q; break;
  }
  return c;
}
// Clara e saturada o bastante para virar luz, sem estourar.
static LmCor viva(LmCor c) {
  float h, s, v;
  hsv(c.r, c.g, c.b, &h, &s, &v);
  if (s > 0.08f) { s *= 1.25f; if (s < 0.45f) s = 0.45f; if (s > 0.92f) s = 0.92f; }
  if (v < 0.50f) v = 0.50f;
  if (v > 0.95f) v = 0.95f;
  return rgb(h, s, v);
}

#define LM_CAIXAS 12
void lmanim_cores(const unsigned char *px16, LmCor out[3]) {
  float peso[LM_CAIXAS] = { 0 }, soma[LM_CAIXAS][3] = { { 0 } }, tot[3] = { 0 }, nTot = 0.0f, vivo = 0.0f;
  int esc[3] = { -1, -1, -1 };
  if (!px16) {
    out[0] = (LmCor){ LM_ROSA_R, LM_ROSA_G, LM_ROSA_B };
    out[1] = (LmCor){ 0.357f, 0.165f, 0.525f };   // #5B2A86
    out[2] = (LmCor){ 0.086f, 0.196f, 0.310f };   // #16324F
    return;
  }
  for (int i = 0; i < 256; i++) {
    float r = px16[i * 4] / 255.0f, g = px16[i * 4 + 1] / 255.0f, b = px16[i * 4 + 2] / 255.0f, h, s, v, w;
    int k;
    hsv(r, g, b, &h, &s, &v);
    tot[0] += r; tot[1] += g; tot[2] += b; nTot += 1.0f;
    if (v < 0.10f || s < 0.12f) continue;   // preto, cinza: nao e cor
    w = s * s * (0.35f + v);
    k = (int)(h * LM_CAIXAS) % LM_CAIXAS;
    peso[k] += w; soma[k][0] += r * w; soma[k][1] += g * w; soma[k][2] += b * w;
    vivo += w;
  }
  // A mais forte; depois a mais forte a 2+ caixas (60 graus) das escolhidas.
  for (int n = 0; n < 3; n++) {
    float melhor = 0.0f;
    for (int k = 0; k < LM_CAIXAS; k++) {
      int perto = 0;
      if (peso[k] <= 0.0f) continue;
      for (int j = 0; j < n; j++) {
        int d;
        if (esc[j] < 0) continue;
        d = k > esc[j] ? k - esc[j] : esc[j] - k;
        if (d > LM_CAIXAS / 2) d = LM_CAIXAS - d;
        perto |= d < 2;
      }
      if (!perto && peso[k] > melhor) { melhor = peso[k]; esc[n] = k; }
    }
    // Uma cor que mal aparece na capa nao vira bolha.
    if (esc[n] >= 0 && n > 0 && peso[esc[n]] < vivo * 0.06f) esc[n] = -1;
  }
  if (esc[0] < 0) {
    // Capa cinza (ou quase): o tom medio dela, e o rosa e o marinho do app.
    LmCor m = { nTot > 0 ? tot[0] / nTot : 0.3f, nTot > 0 ? tot[1] / nTot : 0.3f, nTot > 0 ? tot[2] / nTot : 0.3f };
    float h, s, v;
    hsv(m.r, m.g, m.b, &h, &s, &v);
    out[0] = (LmCor){ LM_ROSA_R, LM_ROSA_G, LM_ROSA_B };
    out[1] = rgb(h, s, v < 0.35f ? 0.35f : v > 0.70f ? 0.70f : v);
    out[2] = (LmCor){ 0.086f, 0.196f, 0.310f };
    return;
  }
  for (int n = 0; n < 3; n++) {
    if (esc[n] >= 0) {
      float w = peso[esc[n]];
      out[n] = viva((LmCor){ soma[esc[n]][0] / w, soma[esc[n]][1] / w, soma[esc[n]][2] / w });
    } else {
      // Capa de uma cor so: a mesma, girada e mais escura, para as bolhas
      // nao sairem iguais.
      float h, s, v;
      hsv(out[0].r, out[0].g, out[0].b, &h, &s, &v);
      out[n] = rgb(h + (n == 1 ? 0.08f : -0.10f), s, v * (n == 1 ? 0.62f : 0.80f));
    }
  }
}
