// See lmnivel.h.
#include "lmnivel.h"
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <string.h>

#define N_ANEL 1024          // 16 s of sound
#define QUER_MS 1500u
#define PASSO_S 0.016f
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

typedef struct { float b0, b1, b2, a1, a2, z1, z2; } Bq;
typedef struct { int64_t us; LmNivel n; } Medida;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Medida anel[N_ANEL];
static int nAnel, iAnel;                 // iAnel: where the next one goes
static _Atomic unsigned quer;            // last read (ms, never 0); 0 = nobody
static int64_t posUs; static unsigned posEm; static int temPos;

// only the thread of the player
static int hzAt, nJan, cheio;
static Bq gr[3], fx[LMNIVEL_FAIXAS]; static int fxOn[LMNIVEL_FAIXAS];
static double sE, sD, sM, sG, sF[LMNIVEL_FAIXAS];
static float gLento, gPico, gEnv, fPico[LMNIVEL_FAIXAS], fEnv[LMNIVEL_FAIXAS];
static int64_t janUs;
static _Atomic int zerar;

int lmnivel_ha(void) {
#if defined(NV_ANDROID) || defined(LMNIVEL_TESTE)
  return 1;
#else
  return 0;
#endif
}

static float limita(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }
static void bq(Bq *q, int tipo, float hz, float f, float Q) {   // 0 low pass, 1 high pass, 2 band
  double w = 2.0 * M_PI * f / hz, c = cos(w), a = sin(w) / (2.0 * Q), a0 = 1.0 + a, b0, b1, b2;
  if (tipo == 0) { b1 = 1.0 - c; b0 = b2 = b1 * 0.5; }
  else if (tipo == 1) { b1 = -(1.0 + c); b0 = b2 = -b1 * 0.5; }
  else { b0 = a; b1 = 0.0; b2 = -a; }
  *q = (Bq){ (float)(b0 / a0), (float)(b1 / a0), (float)(b2 / a0), (float)(-2.0 * c / a0), (float)((1.0 - a) / a0), 0, 0 };
}
static inline float passa(Bq *q, float x) {
  float y = q->b0 * x + q->z1;
  q->z1 = q->b1 * x - q->a1 * y + q->z2;
  q->z2 = q->b2 * x - q->a2 * y;
  return y;
}
static void preparar(int hz) {
  static const float F[LMNIVEL_FAIXAS] = { 65, 150, 340, 750, 1600, 3400, 7000, 12500 };
  hzAt = hz; nJan = (int)((float)hz * PASSO_S); cheio = 0;
  bq(&gr[0], 1, (float)hz, 32.0f, 0.7f);
  bq(&gr[1], 0, (float)hz, 105.0f, 0.54f); bq(&gr[2], 0, (float)hz, 105.0f, 1.31f);   // together: steep
  for (int i = 0; i < LMNIVEL_FAIXAS; i++) { fxOn[i] = F[i] < (float)hz * 0.42f; if (fxOn[i]) bq(&fx[i], 2, (float)hz, F[i], 1.1f); fPico[i] = fEnv[i] = 0.0f; }
  sE = sD = sM = sG = 0.0; memset(sF, 0, sizeof sF);
  gLento = gPico = gEnv = 0.0f;
}
static float dB(double e) { return e > 1e-12 ? 10.0f * log10f((float)e) : -120.0f; }

static void fechar(void) {   // one window is full
  float n = (float)cheio, dt = n / (float)hzAt, g = sqrtf((float)(sG / n)), tot = sqrtf((float)(sM / n)), tem, golpe, alvo;
  Medida m;
  memset(&m, 0, sizeof m);
  m.us = janUs;
  m.n.esq = limita((dB(sE / n) + 38.0f) / 34.0f); m.n.dir = limita((dB(sD / n) + 38.0f) / 34.0f);
  // The bass: how much it jumps over its own usual, and only when it is a real part of the song.
  gPico = fmaxf(g, gPico * (1.0f - dt / 6.0f));
  { float teto = fmaxf(gPico, 0.030f);
    tem = limita((g / (tot + 1e-6f) - 0.16f) / 0.22f);
    golpe = limita((g - gLento) / (0.62f * teto));
    alvo = tem * limita(0.24f * (g / teto) * (g / teto) + 0.92f * golpe);
    gLento += (g - gLento) * fminf(1.0f, dt / 0.35f); }
  gEnv *= expf(-dt / 0.12f);
  if (alvo > gEnv) gEnv += (alvo - gEnv) * 0.75f;
  m.n.grave = gEnv < 0.01f ? 0.0f : gEnv;
  for (int i = 0; i < LMNIVEL_FAIXAS; i++) {
    float r = sqrtf((float)(sF[i] / n)), teto;
    fPico[i] = fmaxf(r, fPico[i] * (1.0f - dt / 5.0f)); teto = fmaxf(fPico[i], 0.0035f);
    fEnv[i] *= expf(-dt / 0.10f);
    m.n.faixa[i] = fxOn[i] && r > 0.0f ? limita(1.0f + 20.0f * log10f(r / teto) / 22.0f) : 0.0f;
    m.n.faixa[i] = fEnv[i] = fmaxf(fEnv[i], m.n.faixa[i]);
  }
  pthread_mutex_lock(&trava);
  anel[iAnel] = m; iAnel = (iAnel + 1) % N_ANEL; if (nAnel < N_ANEL) nAnel++;
  pthread_mutex_unlock(&trava);
  sE = sD = sM = sG = 0.0; memset(sF, 0, sizeof sF); cheio = 0;
}

int lmnivel_ativo(void) { return atomic_load(&quer) != 0; }
void lmnivel_som(const void *pcm, int bytes, int64_t us, int hz, int canais, int tipo) {
  int tam = tipo == LMNIVEL_FLOAT ? 4 : 2, n;
  const int16_t *s = pcm; const float *f = pcm;
  if (!pcm || hz < 8000 || hz > 400000 || canais < 1 || canais > 16 || !lmnivel_ativo()) return;
  if (hz != hzAt) preparar(hz);
  if (atomic_exchange(&zerar, 0)) preparar(hz);
  n = bytes / (tam * canais);
  for (int i = 0; i < n; i++) {
    float e, d, m, g;
    if (!cheio) janUs = us + (int64_t)i * 1000000 / hz;
    if (tipo == LMNIVEL_FLOAT) { e = f[i * canais]; d = canais > 1 ? f[i * canais + 1] : e; }
    else { e = (float)s[i * canais] / 32768.0f; d = canais > 1 ? (float)s[i * canais + 1] / 32768.0f : e; }
    if (!(e > -8.0f && e < 8.0f)) e = 0.0f;
    if (!(d > -8.0f && d < 8.0f)) d = 0.0f;
    m = (e + d) * 0.5f + 1e-12f;
    g = passa(&gr[2], passa(&gr[1], passa(&gr[0], m)));
    sE += (double)(e * e); sD += (double)(d * d); sM += (double)(m * m); sG += (double)(g * g);
    for (int k = 0; k < LMNIVEL_FAIXAS; k++) if (fxOn[k]) { float v = passa(&fx[k], m); sF[k] += (double)(v * v); }
    if (++cheio >= nJan) fechar();
  }
}
void lmnivel_relogio(int64_t us, unsigned agora) {
  if (!lmnivel_ativo()) return;
  if (agora - atomic_load(&quer) > QUER_MS && (int)(agora - atomic_load(&quer)) > 0) { atomic_store(&quer, 0); lmnivel_limpar(); return; }
  pthread_mutex_lock(&trava);
  if (!temPos || us != posUs) { posUs = us; posEm = agora; temPos = 1; }
  pthread_mutex_unlock(&trava);
}
void lmnivel_limpar(void) {
  pthread_mutex_lock(&trava);
  nAnel = iAnel = 0; temPos = 0;
  pthread_mutex_unlock(&trava);
  atomic_store(&zerar, 1);
}
int lmnivel_ler(unsigned agora, LmNivel *o) {
  int r = 0;
  memset(o, 0, sizeof *o);
  if (!lmnivel_ha()) return 0;
  atomic_store(&quer, agora ? agora : 1u);
  pthread_mutex_lock(&trava);
  if (temPos && nAnel) {
    unsigned faz = agora - posEm;
    if ((int)faz < 0) faz = 0;
    if (faz < 400u) {   // the clock stands still: paused, or waiting for data
      int64_t p = posUs + (int64_t)(faz > 120u ? 120u : faz) * 1000;
      for (int k = 1; k <= nAnel; k++) {
        const Medida *m = &anel[(iAnel - k + N_ANEL) % N_ANEL];
        if (m->us > p) continue;
        if (p - m->us < 200000) { *o = m->n; r = 1; }
        break;
      }
    }
  }
  pthread_mutex_unlock(&trava);
  return r;
}
