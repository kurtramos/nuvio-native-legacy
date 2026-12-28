// The person's own films for a cover: the same cover whatever its address, what is kept, and the square of a frame.
#include "lmfilme.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "lmfilme_puro.inc"
#define CHECA(c) do { if (!(c)) { printf("lmfilme.c:%d: %s\n", __LINE__, #c); return 1; } } while (0)
static int igual(const char *a, const char *b) { char x[20], y[20]; lmf_chave(a, "", x, sizeof x); lmf_chave(b, "", y, sizeof y); return !strcmp(x, y); }
static int perto(float a, float b) { return fabsf(a - b) < 0.001f; }
int main(void) {
  LmfGuardado g[3], h[3];
  char t[400], a[20], b[20];
  float c[4];
  CHECA(igual("https://lh3.googleusercontent.com/abc=w60-h60-l90-rj", "https://lh3.googleusercontent.com/abc=w544-h544-l90-rj"));
  CHECA(!igual("https://lh3.googleusercontent.com/abc=w60-h60", "https://lh3.googleusercontent.com/abd=w60-h60"));
  CHECA(igual("https://i.ytimg.com/vi/AAAAAAAAAAA/mqdefault.jpg", "https://i.ytimg.com/vi/AAAAAAAAAAA/hqdefault.jpg?sqp=x"));
  CHECA(!igual("https://i.ytimg.com/vi/AAAAAAAAAAA/hqdefault.jpg", "https://i.ytimg.com/vi/AAAAAAAAAAB/hqdefault.jpg"));
  CHECA(igual("https://is1-ssl.mzstatic.com/image/thumb/a/b/100x100bb.jpg", "https://is1-ssl.mzstatic.com/image/thumb/a/b/600x600bb.jpg"));
  // A home server: a new password in each address, the same cover; another id is another cover.
  CHECA(igual("http://192.168.1.2/rest/getCoverArt?id=7&t=aa&s=1&size=300", "http://192.168.1.2/rest/getCoverArt?u=x&t=bb&s=2&id=7&size=600"));
  CHECA(!igual("http://192.168.1.2/rest/getCoverArt?id=7&t=aa", "http://192.168.1.2/rest/getCoverArt?id=8&t=aa"));
  lmf_chave("", "yt:1", a, sizeof a); lmf_chave(NULL, "yt:2", b, sizeof b); CHECA(strcmp(a, b) && strlen(a) == 16);

  memset(g, 0, sizeof g);
  strcpy(g[0].chave, a); g[0].ini = 1200; g[0].dur = 8000; g[0].cx = 0.25f; g[0].cy = 1.0f;
  strcpy(g[1].chave, b); g[1].dur = LMF_MAX_MS; g[1].cx = 0.5f;
  CHECA(lmf_escrever(g, 2, t, sizeof t) && lmf_ler(t, h, 3) == 2);
  CHECA(!strcmp(h[0].chave, a) && h[0].ini == 1200 && h[0].dur == 8000 && perto(h[0].cx, 0.25f) && perto(h[0].cy, 1.0f) && h[1].dur == LMF_MAX_MS);
  CHECA(!lmf_escrever(g, 2, t, 30));
  CHECA(lmf_ler(NULL, h, 3) == 0 && lmf_ler("", h, 3) == 0);
  CHECA(lmf_ler("../../x 0 8000 1 1\nzz\n0123456789abcdef -1 8000 0 0\n0123456789abcdef 0 99999 0 0\n0123456789abcdef 0 500 -4 5000\n", h, 3) == 1);   // only the last line is good
  CHECA(perto(h[0].cx, 0.0f) && perto(h[0].cy, 1.0f));
  CHECA(lmf_ler("0123456789abcdef 0 500 1 1\n0123456789abcdef 0 500 1 1\n0123456789abcdef 0 500 1 1\n0123456789abcdef 0 500 1 1\n", h, 3) == 3);

  lmf_quadrado(1.0f, 0.5f, 0.5f, c); CHECA(perto(c[0], 0) && perto(c[2], 1) && perto(c[3], 1));
  lmf_quadrado(2.0f, 1.0f, 0.5f, c); CHECA(perto(c[0], 0.5f) && perto(c[2], 0.5f) && perto(c[3], 1));
  lmf_quadrado(0.5f, 0.5f, 0.0f, c); CHECA(perto(c[1], 0) && perto(c[3], 0.5f) && perto(c[2], 1));
  lmf_quadrado(0.0f, 0.5f, 0.5f, c); CHECA(perto(c[2], 1) && perto(c[3], 1));
  puts("lmfilme: ok");
  return 0;
}
