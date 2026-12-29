// The sums of the Theatre look of LegacyTube (src/ltteatro.c): the room fits every page, the light
// has the colours of the video, the film strip fills its width, and the lists scroll no more than
// they need.
#include "ltteatro.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static void sala(void) {
  // TV, car, tablet, phone on its side; then upright phone, small phone, tablet.
  static const float P[7][3] = { { 1920, 1080, 0 }, { 1418, 831, 0 }, { 1108, 831, 0 }, { 1298, 600, 0 },
                                 { 600, 1298, 1 }, { 600, 1067, 1 }, { 831, 1108, 1 } };
  for (int i = 0; i < 7; i++) {
    LttSala s;
    float w = P[i][0], h = P[i][1], asp;
    ltteatro_sala(w, h, (int)P[i][2], &s);
    asp = s.tela.w / s.tela.h;
    assert(asp > 1.70f && asp < 1.85f);                               // a 16:9 picture is not cut
    assert(s.tela.x >= 0 && s.tela.y > 0 && s.tela.x + s.tela.w <= w && s.tela.y + s.tela.h <= h);
    assert(fabsf(s.tela.x + s.tela.w * 0.5f - w * 0.5f) < 3.0f);      // in the middle
    assert(P[i][2] || s.sala.h <= h + 0.01f);
    assert(s.topo > 0 && s.base > 0 && s.lado > 0 && s.topo + s.base < s.tela.h * 0.2f);
  }
}
static void pinta(unsigned char *c, int x0, int x1, int y0, int y1, int r, int g, int b) {
  for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
    unsigned char *p = c + (y * 16 + x) * 4;
    p[0] = (unsigned char)r; p[1] = (unsigned char)g; p[2] = (unsigned char)b; p[3] = 255;
  }
}
static void luz(void) {
  unsigned char c[1024], d[1024];
  float e[3], r[3], e2[3], r2[3];
  pinta(c, 0, 8, 0, 16, 200, 40, 30); pinta(c, 8, 16, 0, 16, 20, 60, 210);
  ltteatro_luz(c, e, r);
  assert(e[0] > e[1] && e[0] > e[2]);   // red at the left, blue at the right
  assert(r[2] > r[0] && r[2] > r[1]);
  memcpy(d, c, sizeof d);               // the black bars of a 4:3 thumbnail change nothing
  pinta(d, 0, 16, 0, 2, 0, 0, 0); pinta(d, 0, 16, 14, 16, 0, 0, 0);
  ltteatro_luz(d, e2, r2);
  for (int i = 0; i < 3; i++) assert(fabsf(e[i] - e2[i]) < 1e-5f && fabsf(r[i] - r2[i]) < 1e-5f);
  memset(c, 0, sizeof c);               // black or without alpha: no light, and no division by zero
  ltteatro_luz(c, e, r);
  for (int i = 0; i < 3; i++) assert(e[i] == 0.0f && r[i] == 0.0f);
  pinta(c, 0, 16, 0, 16, 0, 0, 0);
  ltteatro_luz(c, e, r);
  for (int i = 0; i < 3; i++) assert(e[i] >= 0.0f && e[i] <= 1.0f);
  pinta(c, 0, 16, 0, 16, 255, 255, 255);   // white: a light, but not a white wall
  ltteatro_luz(c, e, r);
  assert(fabsf(e[0] - e[2]) < 1e-4f && e[0] > 0.5f && e[0] < 0.9f);
}
static void tira(void) {
  float x[60], w[60], t;
  for (int n = 1; n <= 6; n++) for (int at = -1; at < n; at++) {
    t = ltteatro_tira(n, at, 1400, 8, 118, x, w);
    assert(fabsf(t - 1400.0f) < 0.1f && x[0] == 0.0f);
    for (int i = 0; i < n; i++) {
      if (i) assert(fabsf(x[i] - x[i - 1] - w[i - 1] - 8.0f) < 0.01f);
      if (at >= 0 && i != at) assert(w[at] > w[i] * 2.3f);
    }
  }
  t = ltteatro_tira(60, 30, 500, 8, 70, x, w);   // many: none too narrow, and it scrolls
  assert(t > 500 && w[0] == 70 && fabsf(w[30] - 168.0f) < 0.01f && fabsf(x[59] + w[59] - t) < 0.1f);
  assert(ltteatro_tira(0, 0, 500, 8, 70, x, w) == 0.0f);
  { const double c[3] = { 0, 100, 300 };
    assert(ltteatro_capitulo_frac(c, 3, 1, 400, 200) == 0.5f);
    assert(ltteatro_capitulo_frac(c, 3, 2, 400, 400) == 1.0f && ltteatro_capitulo_frac(c, 3, 0, 400, 400) == 1.0f);
    assert(ltteatro_capitulo_frac(c, 3, 1, 400, 20) == 0.0f);
    assert(ltteatro_capitulo_frac(c, 3, 2, 0, 350) == 0.0f); }   // the length is not known yet
}
static void rola(void) {
  int o[4];
  assert(ltteatro_rolar(0, 100, 50, 500, 2000, 20) == 0);        // already in view: does not move
  assert(ltteatro_rolar(0, 600, 50, 500, 2000, 20) == 170);      // just enough
  assert(ltteatro_rolar(900, 600, 50, 500, 2000, 20) == 580);
  assert(ltteatro_rolar(0, 1950, 50, 500, 2000, 20) == 1500);    // never past the end
  assert(ltteatro_rolar(300, 0, 50, 500, 400, 20) == 0);         // a short list does not scroll
  assert(ltteatro_seguir(5, 1, o, 2) == 2 && o[0] == 2 && o[1] == 3);
  assert(ltteatro_seguir(5, 4, o, 2) == 2 && o[0] == 0 && o[1] == 1);   // goes round
  assert(ltteatro_seguir(2, 0, o, 4) == 1 && o[0] == 1);                // never the one on the screen
  assert(ltteatro_seguir(1, 0, o, 2) == 0 && ltteatro_seguir(0, -1, o, 2) == 0);
  assert(ltteatro_seguir(3, -1, o, 2) == 2 && o[0] == 0 && o[1] == 1);
}
static void compoe(void) {
  const unsigned char n[6] = { 10, 20, 30, 250, 0, 0 }, c[6] = { 255, 0, 0, 128, 255, 0 }, e[3] = { 100, 0, 255 }, d[3] = { 0, 200, 0 };
  unsigned char o[8];
  ltteatro_compor(n, c, 2, e, d, o);
  assert(o[0] == 110 && o[1] == 20 && o[2] == 255 && o[3] == 255);   // the left light only, never past white
  assert(o[4] == 255 && o[5] == 200 && o[6] == 128 && o[7] == 255);
}
int main(void) {
  sala(); luz(); tira(); rola(); compoe();
  puts("ltteatro: ok");
  return 0;
}
