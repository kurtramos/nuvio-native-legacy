// See lmcapa.h.
#include "lmcapa.h"
#include <stdio.h>
#include <string.h>

// From tex_cache.h and gfx.h, without the GL headers: the test runs where there are none.
unsigned tex_obter_larg(const char *caminho, float largLayout);
int tex_falhou(const char *caminho);
float gfx_px_por_unidade(void);

static const char *trocarFim(const char *u, size_t ate, const char *fim, char *dst, size_t n) {
  if (ate + strlen(fim) + 1 > n) return u;
  snprintf(dst, n, "%.*s%s", (int)ate, u, fim);
  return dst;
}

const char *lmcapa_url(const char *u, int px, char *dst, size_t n) {
  const char *p, *b;
  char fim[48];
  if (!u || !u[0]) return "";
  // YouTube Music and the photos of channels: the size is written at the end.
  if ((p = strstr(u, "googleusercontent.com")) || (p = strstr(u, "ggpht.com"))) {
    const char *eq = strrchr(u, '=');
    int d = px <= 226 ? 226 : px <= 360 ? 360 : px <= 544 ? 544 : 800;
    if (!eq || eq < p || (eq[1] != 'w' && eq[1] != 's')) return u;
    snprintf(fim, sizeof fim, "=w%d-h%d-l90-rj", d, d);
    return trocarFim(u, (size_t)(eq - u), fim, dst, n);
  }
  // A video: 320x180 has 180 useful lines, 1280x720 has 720. Both without black bars.
  if ((p = strstr(u, "i.ytimg.com/vi/")) != NULL && (b = strrchr(u, '/')) > p + 14)
    return trocarFim(u, (size_t)(b - u), px <= 180 ? "/mqdefault.jpg" : "/maxresdefault.jpg", dst, n);
  // Apple's and Deezer's covers, the ones music add-ons usually send.
  if (strstr(u, "mzstatic.com") && (b = strrchr(u, '/')) != NULL && strstr(b, "bb.") && b[1] >= '1' && b[1] <= '9') {
    snprintf(fim, sizeof fim, "/%dx%dbb.jpg", px <= 300 ? 300 : 600, px <= 300 ? 300 : 600);
    return trocarFim(u, (size_t)(b - u), fim, dst, n);
  }
  if (strstr(u, "dzcdn.net/images/") && (b = strrchr(u, '/')) != NULL && b[1] >= '1' && b[1] <= '9' && (p = strchr(b, '-')) != NULL) {
    snprintf(fim, sizeof fim, "/%dx%d%s", px <= 250 ? 250 : 500, px <= 250 ? 250 : 500, "-000000-80-0-0.jpg");
    return trocarFim(u, (size_t)(b - u), fim, dst, n);
  }
  return u;
}

// A wide picture cropped to a square needs its HEIGHT to cover the square, and
// tex_obter_larg counts the width.
static unsigned pedir(const char *u, float larg) {
  return tex_obter_larg(u, strstr(u, "i.ytimg.com/vi/") ? larg * 16.0f / 9.0f : larg);
}

unsigned lmcapa_tex(const char *url, float larg, char *usada, size_t n) {
  char g[700];
  const char *melhor;
  unsigned t;
  float px = larg * gfx_px_por_unidade();
  if (n) usada[0] = 0;
  if (!url || !url[0]) return 0;
  melhor = lmcapa_url(url, (int)(px + 0.5f), g, sizeof g);
  if (!tex_falhou(melhor) && (t = pedir(melhor, larg)) != 0) { snprintf(usada, n, "%s", melhor); return t; }
  if (!strcmp(melhor, url)) return 0;
  { char m[700];   // a video without the large picture: the 16:9 small one, then the list's own
    const char *med = lmcapa_url(url, 1, m, sizeof m);
    if (strstr(url, "i.ytimg.com/vi/") && !tex_falhou(med)) url = med;
    if ((t = pedir(url, larg)) != 0) snprintf(usada, n, "%s", url);
    return t; }
}
