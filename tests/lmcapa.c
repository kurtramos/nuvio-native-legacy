#include "lmcapa.h"
#include "tex_cache.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
GLuint tex_obter_larg(const char *c, float l) { (void)l; return strstr(c, "maxres") ? 0 : 7; }
int tex_falhou(const char *c) { return strstr(c, "maxres") != NULL; }
float gfx_px_por_unidade(void) { return 1.0f; }
#define E(u, px, q) do { char b[700]; const char *r = lmcapa_url(u, px, b, sizeof b); if (strcmp(r, q)) { printf("FAIL %s -> %s\n", u, r); return 1; } } while (0)
int main(void) {
  char usada[700];
  E("https://lh3.googleusercontent.com/abc=w60-h60-l90-rj", 500, "https://lh3.googleusercontent.com/abc=w544-h544-l90-rj");
  E("https://lh3.googleusercontent.com/abc=w120-h120-l90-rj", 100, "https://lh3.googleusercontent.com/abc=w226-h226-l90-rj");
  E("https://yt3.ggpht.com/xyz=s88-c-k", 300, "https://yt3.ggpht.com/xyz=w360-h360-l90-rj");
  E("https://lh3.googleusercontent.com/abc", 500, "https://lh3.googleusercontent.com/abc");
  E("https://i.ytimg.com/vi/AAAAAAAAAAA/hqdefault.jpg", 520, "https://i.ytimg.com/vi/AAAAAAAAAAA/maxresdefault.jpg");
  E("https://i.ytimg.com/vi/AAAAAAAAAAA/hqdefault.jpg?sqp=x&rs=y", 64, "https://i.ytimg.com/vi/AAAAAAAAAAA/mqdefault.jpg");
  E("https://is1-ssl.mzstatic.com/image/thumb/a/b/100x100bb.jpg", 400, "https://is1-ssl.mzstatic.com/image/thumb/a/b/600x600bb.jpg");
  E("https://e-cdns-images.dzcdn.net/images/cover/1a/56x56-000000-80-0-0.jpg", 400, "https://e-cdns-images.dzcdn.net/images/cover/1a/500x500-000000-80-0-0.jpg");
  E("http://192.168.1.2/rest/getCoverArt?id=1&size=300", 500, "http://192.168.1.2/rest/getCoverArt?id=1&size=300");
  E("", 500, "");
  assert(lmcapa_tex("https://i.ytimg.com/vi/AAAAAAAAAAA/hqdefault.jpg", 500, usada, sizeof usada) == 7);
  assert(!strcmp(usada, "https://i.ytimg.com/vi/AAAAAAAAAAA/mqdefault.jpg"));   // no large one: without bars
  assert(lmcapa_tex("", 500, usada, sizeof usada) == 0 && !usada[0]);
  puts("lmcapa ok");
  return 0;
}
