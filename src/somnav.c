// See somnav.h.
#include "somnav.h"
#include <math.h>
#include <string.h>

// A click = a breath of noise + two tones that die out. `eco` = the key coming back up.
static const struct { float dur, ruido, tauR, lp, f1, a1, t1, f2, a2, t2, sobe, eco, ecoA; } S[SN_N] = {
  [SN_TECLA]     = { 0.085f, 0.60f, 0.0025f, 0.00f, 1900, 0.32f, 0.006f,  420, 0.28f, 0.012f, 0, 0.042f, 0.34f },
  [SN_SUAVE]     = { 0.035f, 0.10f, 0.0015f, 0.00f, 2400, 0.40f, 0.004f, 1200, 0.12f, 0.006f, 0, 0, 0 },
  [SN_NITIDO]    = { 0.035f, 0.75f, 0.0012f, 0.00f, 3200, 0.36f, 0.003f,  900, 0.18f, 0.006f, 0, 0, 0 },
  [SN_BRILHANTE] = { 0.055f, 0.10f, 0.0010f, 0.00f, 4200, 0.36f, 0.007f, 2800, 0.24f, 0.010f, 0, 0, 0 },
  [SN_MADEIRA]   = { 0.080f, 0.30f, 0.0020f, 0.35f,  820, 0.62f, 0.013f, 1650, 0.24f, 0.007f, 0, 0, 0 },
  [SN_GRAVE]     = { 0.110f, 0.35f, 0.0030f, 0.20f,  240, 0.72f, 0.022f,  480, 0.24f, 0.010f, 0, 0, 0 },
  [SN_BOLHA]     = { 0.110f, 0.00f, 0.0010f, 0.00f,  420, 0.60f, 0.024f,    0, 0.00f, 0.010f, 9.0f, 0, 0 },
  [SN_ABAFADO]   = { 0.045f, 1.20f, 0.0040f, 0.15f,  320, 0.34f, 0.010f,    0, 0.00f, 0.010f, 0, 0, 0 },
  [SN_FELTRO]    = { 0.070f, 1.60f, 0.0090f, 0.06f,  160, 0.40f, 0.018f,    0, 0.00f, 0.010f, 0, 0, 0 },
};
static float golpe(int id, float t, float r, float hp, float *lp) {
  const float PI2 = 6.2831853f;
  float v;
  *lp += (r - *lp) * S[id].lp;
  v = S[id].ruido * (S[id].lp > 0.0f ? *lp : hp) * expf(-t / S[id].tauR);
  v += S[id].a1 * sinf(PI2 * S[id].f1 * (t + 0.5f * S[id].sobe * t * t)) * expf(-t / S[id].t1);
  return v + S[id].a2 * sinf(PI2 * S[id].f2 * t) * expf(-t / S[id].t2);
}
int somnav_gerar(int id, short *out, int max) {
  unsigned sem = 0x9E3779B9u + (unsigned)id * 7919u;
  float ant = 0.0f, hp = 0.0f, lp = 0.0f, lp2 = 0.0f;
  int n;
  if (id <= SN_NADA || id >= SN_SISTEMA || !out || max <= 0) return 0;
  n = (int)(S[id].dur * SOMNAV_HZ);
  if (n > max) n = max;
  for (int i = 0; i < n; i++) {
    float t = (float)i / SOMNAV_HZ, r, v, fim = (float)(n - i) / (0.003f * SOMNAV_HZ), ini = (float)i / 6.0f;
    sem = sem * 1664525u + 1013904223u;
    r = (float)((sem >> 9) & 0x7FFFu) / 16383.5f - 1.0f;
    hp = r - ant + 0.92f * hp; ant = r;
    v = golpe(id, t, r, hp, &lp);
    if (S[id].eco > 0.0f && t >= S[id].eco) v += S[id].ecoA * golpe(id, t - S[id].eco, r, hp, &lp2);
    if (fim < 1.0f) v *= fim;                             // no crack at the cut
    if (ini < 1.0f) v *= ini;
    out[i] = (short)((v > 1.0f ? 1.0f : v < -1.0f ? -1.0f : v) * 24000.0f);
  }
  return n;
}

#ifdef NV_ANDROID
#include "ajustes.h"
#include "dados.h"
#include "lmusica.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
static int pronto = -1, visto = -1;                       // the sound Kotlin has; the last choice seen
static Uint32 tocou;
static void u32(unsigned char *p, unsigned v) { for (int i = 0; i < 4; i++) p[i] = (unsigned char)(v >> (8 * i)); }
static void preparar(int id, int tocar) {
  char arq[600], a[700];
  pronto = id;
  if (id == SN_SISTEMA) { snprintf(a, sizeof a, "%d %d", tocar ? ajustes_som_nav_vol() : 0, id); free(lmus_kotlin("somNavCarregar", a)); return; }
  { short *b = malloc(sizeof *b * SOMNAV_MAX);
    int n = b ? somnav_gerar(id, b, SOMNAV_MAX) : 0;
    unsigned char c[44] = "RIFF....WAVEfmt ";
    FILE *f;
    const char *d = dados_dir();
    if (!n || !d || !d[0]) { free(b); return; }
    u32(c + 4, 36u + (unsigned)n * 2u); u32(c + 16, 16); u32(c + 20, 1u | (1u << 16)); u32(c + 24, SOMNAV_HZ); u32(c + 28, SOMNAV_HZ * 2u);
    u32(c + 32, 2u | (16u << 16)); memcpy(c + 36, "data", 4); u32(c + 40, (unsigned)n * 2u);
    snprintf(arq, sizeof arq, "%s/somnav.wav", d);
    f = fopen(arq, "wb");
    if (f) { int ok = fwrite(c, 1, 44, f) == 44 && fwrite(b, 2, (size_t)n, f) == (size_t)n; if (fclose(f) == 0 && ok) { snprintf(a, sizeof a, "%d %d %s", tocar ? ajustes_som_nav_vol() : 0, id, arq); free(lmus_kotlin("somNavCarregar", a)); } }
    free(b); }
}
void somnav_mover(int quieto) {
  int id = ajustes_som_nav();
  Uint32 g = SDL_GetTicks();
  char a[16];
  if (id == SN_NADA || quieto || (tocou && g - tocou < 60u)) return;
  tocou = g ? g : 1;
  if (pronto != id) { preparar(id, 1); return; }
  snprintf(a, sizeof a, "%d", ajustes_som_nav_vol());
  free(lmus_kotlin("somNav", a));
}
void somnav_passo(void) {
  int id = ajustes_som_nav() * 1000 + ajustes_som_nav_vol();
  if (visto >= 0 && visto != id && id >= 1000) { if (pronto != id / 1000) preparar(id / 1000, 1); else { tocou = 0; somnav_mover(0); } }
  visto = id;
}
#else
void somnav_mover(int quieto) { (void)quieto; }
void somnav_passo(void) {}
#endif
