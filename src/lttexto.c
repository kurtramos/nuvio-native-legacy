// Ver lttexto.h.
#include "lttexto.h"
#include <string.h>

#define TEXTOS 128   // uma lista cheia de comentarios, com respostas
typedef struct { unsigned chave, uso; int n; unsigned short ini[LTTX_LINHAS], tam[LTTX_LINHAS]; } Quebra;
static float faixa0 = -1e9f, faixa1 = 1e9f;

void lttexto_faixa(float y0, float y1) { faixa0 = y0; faixa1 = y1; }

static float largura(TxtEstilo est, const char *s, size_t n) {
  char t[512];
  if (n >= sizeof t) return 1e9f;
  memcpy(t, s, n); t[n] = 0;
  return (float)txt_largura_familia(est, t, txt_fonte_interface());
}
// Quantos bytes da palavra cabem na linha: pelo menos um caractere inteiro.
static size_t pedacoQueCabe(TxtEstilo est, const char *s, size_t n, float w) {
  size_t k = n < 500 ? n : 500, m;
  float tot = largura(est, s, k);
  if (tot > w) k = (size_t)((float)k * w / tot);
  while (k > 0 && ((unsigned char)s[k] & 0xC0) == 0x80) k--;
  while (k > 0 && largura(est, s, k) > w) do k--; while (k > 0 && ((unsigned char)s[k] & 0xC0) == 0x80);
  for (;;) {
    for (m = k + 1; m < n && ((unsigned char)s[m] & 0xC0) == 0x80; m++) {}
    if (m > n || (k && largura(est, s, m) > w)) return k;
    k = m;
  }
}
static const Quebra *quebrar(TxtEstilo est, const char *s, float w) {
  static Quebra c[TEXTOS];
  static unsigned vez;
  Quebra *q = &c[0];
  unsigned h = 2166136261u;
  const char *p;
  for (p = s; *p; p++) h = (h ^ (unsigned char)*p) * 16777619u;
  h = (h ^ (unsigned)(int)w) * 16777619u;
  h = (h ^ (unsigned)est) * 16777619u;
  h = (h ^ (unsigned)largura(est, "Mwg", 3)) * 16777619u;   // outra fonte ou outro tamanho de texto
  if (!h) h = 1u;
  vez++;
  for (int i = 0; i < TEXTOS; i++) {
    if (c[i].chave == h) { c[i].uso = vez; return &c[i]; }
    if (c[i].uso < q->uso) q = &c[i];
  }
  q->chave = h; q->uso = vez; q->n = 0;
  for (p = s; *p && q->n < LTTX_LINHAS; ) {
    const char *ini, *fim;
    while (*p == ' ') p++;
    ini = fim = p;
    while (*p && *p != '\n') {
      const char *t = p;
      size_t k;
      while (*t == ' ') t++;
      if (!(k = txt_token_tam(t))) { p = t; break; }
      if (largura(est, ini, (size_t)(t + k - ini)) > w) {
        if (fim == ini) fim = p = ini + pedacoQueCabe(est, ini, k, w);
        break;
      }
      fim = p = t + k;
    }
    // Varias linhas em branco seguidas viram uma.
    if (fim > ini || (q->n && q->tam[q->n - 1])) {
      q->ini[q->n] = (unsigned short)(ini - s); q->tam[q->n] = (unsigned short)(fim - ini); q->n++;
    }
    while (*p == ' ') p++;
    if (*p == '\n') p++;
  }
  while (q->n && !q->tam[q->n - 1]) q->n--;
  return q;
}

int lttexto_linhas(TxtEstilo est, const char *s, float w) {
  return s && *s && w >= 20.0f ? quebrar(est, s, w)->n : 0;
}
int lttexto_linha(TxtEstilo est, const char *s, float w, int i, char *dst, size_t n) {
  const Quebra *q;
  size_t k;
  if (!dst || !n) return 0;
  dst[0] = 0;
  if (!s || !*s || w < 20.0f || i < 0 || i >= (q = quebrar(est, s, w))->n) return 0;
  k = q->tam[i];
  if (k >= n) { k = n - 1; while (k > 0 && ((unsigned char)s[q->ini[i] + k] & 0xC0) == 0x80) k--; }
  memcpy(dst, s + q->ini[i], k); dst[k] = 0;
  return (int)k;
}

float lttexto(TxtEstilo est, const char *s, int r, int g, int b, float x, float y, float w, float ld, float a, int max) {
  const Quebra *q;
  int n;
  if (!s || !*s || w < 20.0f) return 0.0f;
  q = quebrar(est, s, w);
  n = q->n < max ? q->n : max;
  for (int i = 0; i < n && a > 0.0f; i++) {
    char t[516];
    size_t k = q->tam[i] < 508 ? q->tam[i] : 508;
    float yy = y + (float)i * ld;
    if (!k || yy + ld < faixa0 || yy > faixa1) continue;
    memcpy(t, s + q->ini[i], k); t[k] = 0;
    if (i == n - 1 && q->n > max) {
      for (;;) {
        memcpy(t + k, "\xe2\x80\xa6", 4);
        if (k == 0 || largura(est, t, k + 3) <= w) break;
        do k--; while (k > 0 && ((unsigned char)t[k] & 0xC0) == 0x80);
      }
    }
    txt_desenhar_alpha(txt_linha_cru(est, t, r, g, b, 255), x, yy, a);
  }
  return (float)n * ld;
}
