// The sound that moves the needles and the speakers (src/lmnivel.h): real beats push, a song
// without bass never does, and what is read is what is HEARD, not what was handed over.
#include "lmnivel.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define HZ 48000
#define SEG 8
static float s[HZ * SEG * 2];
static float mx[64];
static unsigned T = 1000;   // the clock of the screen
enum { BUMBO, AGUDO, VOZ, ZUMBIDO, NADA };
static void fazer(int q) {
  unsigned r = 7;
  for (int i = 0; i < HZ * SEG; i++) {
    double t = (double)i / HZ, b = fmod(t, 0.5), v = 0;
    r = r * 1103515245u + 12345u;
    if (q == BUMBO) v = 0.6 * exp(-b / 0.09) * sin(2 * M_PI * 58 * b) + 0.08 * sin(2 * M_PI * 900 * t);
    if (q == AGUDO) v = 0.5 * exp(-b / 0.03) * (((double)(r >> 16 & 32767) / 16384.0 - 1.0)) * 0.6 + 0.3 * sin(2 * M_PI * 1200 * t) * exp(-b / 0.2);
    if (q == VOZ) v = 0.3 * (0.6 + 0.4 * sin(2 * M_PI * 3 * t)) * (sin(2 * M_PI * 220 * t) + 0.5 * sin(2 * M_PI * 440 * t) + 0.3 * sin(2 * M_PI * 1300 * t));
    if (q == ZUMBIDO) v = 0.4 * sin(2 * M_PI * 60 * t);
    s[i * 2] = (float)v; s[i * 2 + 1] = (float)(v * 0.5);
  }
}
static float tocar(int q, int tipo, float *min, LmNivel *fim) {   // the sound is 700 ms ahead of the ear
  static short p16[2048];
  float mxg = 0; int64_t base = 1000000000000LL;
  LmNivel n;
  fazer(q); lmnivel_limpar(); lmnivel_ler(T, &n);
  *min = 9;
  for (int i = 0, k = 0; i + 1024 <= HZ * SEG; i += 1024, k++) {
    int64_t us = base + (int64_t)i * 1000000 / HZ;
    if (tipo == LMNIVEL_FLOAT) lmnivel_som(s + i * 2, 1024 * 8, us, HZ, 2, tipo);
    else { for (int j = 0; j < 2048; j++) p16[j] = (short)(s[i * 2 + j] * 32767.0f); lmnivel_som(p16, 4096, us, HZ, 2, tipo); }
    T += 21;
    lmnivel_relogio(us - 700000, T);
    if (lmnivel_ler(T, &n) && i > HZ * 3) {
      if (n.grave > mxg) mxg = n.grave;
      if (n.grave < *min) *min = n.grave;
      *fim = n;
    }
  }
  return mxg;
}
int main(void) {
  float mi, ma; LmNivel n;
  (void)mx;
  assert(lmnivel_ler(5, &n) == 0 && n.grave == 0.0f);
  ma = tocar(BUMBO, LMNIVEL_FLOAT, &mi, &n); printf("kick  %.2f..%.2f  L %.2f R %.2f\n", mi, ma, n.esq, n.dir); assert(ma > 0.6f && mi < 0.12f);
  ma = tocar(BUMBO, LMNIVEL_PCM16, &mi, &n); assert(ma > 0.6f && mi < 0.12f);
  ma = tocar(AGUDO, LMNIVEL_FLOAT, &mi, &n); printf("treble %.3f\n", ma); assert(ma < 0.03f);   // loud beats, no bass: no push
  ma = tocar(VOZ, LMNIVEL_FLOAT, &mi, &n); printf("voice %.3f  L %.2f R %.2f\n", ma, n.esq, n.dir); assert(ma < 0.05f && n.esq > n.dir && n.dir > 0.2f);
  ma = tocar(ZUMBIDO, LMNIVEL_FLOAT, &mi, &n); printf("drone %.2f..%.2f\n", mi, ma); assert(ma - mi < 0.1f && ma < 0.4f);   // held, not beaten
  ma = tocar(NADA, LMNIVEL_FLOAT, &mi, &n); assert(ma == 0.0f && n.esq == 0.0f && n.faixa[3] == 0.0f);
  // What is heard: a click handed over now is only seen when the ear gets there.
  { static float z[HZ * 2 * 2]; int64_t b = 5000000; int viu = -1;
    memset(z, 0, sizeof z); for (int i = 0; i < 4800; i++) z[(HZ + i) * 2] = z[(HZ + i) * 2 + 1] = 0.5f * sinf((float)i * 0.3f);
    lmnivel_limpar(); lmnivel_ler(T, &n); lmnivel_som(z, sizeof z, b, HZ, 2, LMNIVEL_FLOAT);
    for (int ms = 0; ms < 1900; ms += 10) { T += 10; lmnivel_relogio(b + ms * 1000, T); if (lmnivel_ler(T, &n) && n.esq > 0.3f && viu < 0) viu = ms; }
    printf("click seen at %d ms\n", viu); assert(viu >= 980 && viu <= 1020);
    T += 1000; assert(!lmnivel_ler(T, &n) && n.esq == 0.0f);   // paused: everything rests
    lmnivel_limpar(); assert(!lmnivel_ler(T, &n)); }
  // Nobody reads: the work stops.
  T += 5000; lmnivel_relogio(1, T); assert(!lmnivel_ativo());
  lmnivel_ler(T, &n); lmnivel_som(s, 7, 0, HZ, 2, LMNIVEL_FLOAT); lmnivel_som(NULL, 99, 0, HZ, 2, 0); lmnivel_som(s, 64, 0, 1, 2, 0);
  puts("ok lmnivel");
  return 0;
}
