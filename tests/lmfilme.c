// The person's own films for a cover: the same cover whatever its address, what is kept, and the square of a frame.
#include "lmfilme.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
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
  // The animated cover of an album: the films a page names, the square version, its one file, and what is remembered.
  { char l[3][LMF_ANIM_URL], v[LMF_ANIM_URL], u[LMF_ANIM_URL * 2], q[20];
    const char *P = "x\"https://mvod.itunes.apple.com/a/v4/T_default.m3u8\",\"https://mvod.itunes.apple.com/a/v4/S_default.m3u8\" \"https://mvod.itunes.apple.com/a/v4/T_default.m3u8\" \"https://mvod.itunes.apple.com/a/v4/S.mp4\" https://mvod.itunes.apple.com/";
#define VAR(t, r, c, u) "#EXT-X-STREAM-INF:AVERAGE-BANDWIDTH=" t ",_AVG-BANDWIDTH=9,BANDWIDTH=99999999,CODECS=\"" c "\",RESOLUTION=" r ",STABLE-VARIANT-ID=\"x\"\r\n" u "\r\n"
    const char *M = "#EXTM3U\r\n#EXT-X-I-FRAME-STREAM-INF:AVERAGE-BANDWIDTH=700000,CODECS=\"avc1.64001f\",RESOLUTION=486x486,URI=\"https://h/i.m3u8\"\r\n"
      VAR("2158840", "768x768", "avc1.64001f", "https://h/768.m3u8") VAR("257366", "360x360", "avc1.64001f", "https://h/360.m3u8") VAR("777775", "486x486", "avc1.64001f", "https://h/486a.m3u8")
      VAR("1113206", "486x486", "avc1.64001f", "https://h/486b.m3u8") VAR("1540718", "486x486", "avc1.64001f", "https://h/486c.m3u8") VAR("900000", "486x486", "hvc1.2", "https://h/h.m3u8") VAR("2956628", "960x960", "avc1.64001f", "https://h/960.m3u8")
      VAR("3882586", "1080x1080", "avc1.640020", "https://h/1080.m3u8") VAR("8306743", "2160x2160", "hvc1.2", "https://h/2160.m3u8");
    const char *F = "#EXTM3U\n#EXT-X-MAP:URI=\"c_-.mp4\",BYTERANGE=\"817@0\"\n#EXTINF:3.0,\t\n#EXT-X-BYTERANGE:44@817\nc_-.mp4\n#EXTINF:3.0,\t\nc_-.mp4\n#EXT-X-ENDLIST\n";
    CHECA(lmf_anim_links(P, l, 3) == 2 && !strcmp(l[0], "https://mvod.itunes.apple.com/a/v4/T_default.m3u8") && !strcmp(l[1], "https://mvod.itunes.apple.com/a/v4/S_default.m3u8"));
    CHECA(lmf_anim_links(P, l, 1) == 1 && lmf_anim_links("", l, 3) == 0 && lmf_anim_links(NULL, l, 3) == 0);
    CHECA(lmf_anim_variante(M, 500, 1300000, v, sizeof v) == 486 && !strcmp(v, "https://h/486b.m3u8"));
    CHECA(lmf_anim_variante(M, 800, 2600000, v, sizeof v) == 768 && !strcmp(v, "https://h/768.m3u8"));
    CHECA(lmf_anim_variante(M, 1080, 5000000, v, sizeof v) == 1080 && !strcmp(v, "https://h/1080.m3u8"));
    CHECA(lmf_anim_variante(M, 1080, 3000000, v, sizeof v) == 960);   // too heavy at 1080: the next one
    CHECA(lmf_anim_variante(VAR("900000", "486x648", "avc1.64001f", "https://h/t.m3u8"), 800, 2600000, v, sizeof v) == 0);   // the tall film
    CHECA(lmf_anim_variante(VAR("900000", "486x486", "avc1.64001f", "http://h/t.m3u8"), 800, 2600000, v, sizeof v) == 0 && lmf_anim_variante("#EXT-X-STREAM-INF:", 800, 1, v, sizeof v) == 0);
    CHECA(lmf_anim_arquivo(F, "https://h/a/v.m3u8", u, sizeof u) && !strcmp(u, "https://h/a/c_-.mp4"));
    CHECA(!lmf_anim_arquivo("#EXT-X-MAP:URI=\"i.mp4\"\n#EXTINF:3,\ns1.m4s\n", "https://h/a/v.m3u8", u, sizeof u) && !lmf_anim_arquivo("#EXTM3U\n#EXTINF:3,\ns1.ts\n", "https://h/a/v.m3u8", u, sizeof u));
    CHECA(!lmf_anim_arquivo("#EXT-X-KEY:METHOD=AES-128\n#EXT-X-MAP:URI=\"i.mp4\"\ni.mp4\n", "https://h/a/v.m3u8", u, sizeof u) && !lmf_anim_arquivo("#EXT-X-MAP:URI=\"file:x\"\nfile:x\n", "https://h/a/v", u, sizeof u));
    CHECA(lmf_anim_ler("0123456789abcdef fedcba9876543210 100\n1123456789abcdef - 100\n", "0123456789abcdef", 900, q, sizeof q) == 1 && !strcmp(q, "fedcba9876543210"));
    CHECA(lmf_anim_ler("1123456789abcdef - 100\n", "1123456789abcdef", 110, q, sizeof q) == 1 && !strcmp(q, "-") && !lmf_anim_ler("1123456789abcdef - 100\n", "1123456789abcdef", 115, q, sizeof q) && !lmf_anim_ler(NULL, "1", 1, q, sizeof q)); }
  // A film cut from a longer one: its clock starts at 0 afterwards, in both sizes of time, and a second turn changes nothing.
  { static const unsigned char MF[] = {
      0,0,0,16,'f','t','y','p','i','s','o','5',0,0,0,0,
      0,0,0,52,'m','o','o','f', 0,0,0,44,'t','r','a','f', 0,0,0,16,'t','f','h','d',0,0,0,0,0,0,0,1, 0,0,0,20,'t','f','d','t',1,0,0,0,0,0,0,0,0,0,0,250,
      0,0,0,12,'m','d','a','t',9,9,9,9,
      0,0,0,48,'m','o','o','f', 0,0,0,40,'t','r','a','f', 0,0,0,16,'t','f','h','d',0,0,0,0,0,0,0,1, 0,0,0,16,'t','f','d','t',0,0,0,0,0,0,1,77 };
    unsigned char d[sizeof MF];
    FILE *f = tmpfile();
    CHECA(f && fwrite(MF, 1, sizeof MF, f) == sizeof MF && lmf_anim_zero(f) == 1 && lmf_anim_zero(f) == 0);
    CHECA(!fseek(f, 0, SEEK_SET) && fread(d, 1, sizeof d, f) == sizeof d);
    CHECA(d[67] == 0 && d[66] == 0 && d[sizeof d - 1] == 83 && d[sizeof d - 2] == 0);
    d[67] = MF[67]; d[sizeof d - 1] = MF[sizeof d - 1]; d[sizeof d - 2] = MF[sizeof d - 2];
    CHECA(!memcmp(d, MF, sizeof d));   // nothing else was touched
    fclose(f); f = tmpfile();
    CHECA(f && fwrite("this is no film, only some words", 1, 32, f) == 32 && lmf_anim_zero(f) == -1);
    fclose(f); }
  puts("lmfilme: ok");
  return 0;
}
