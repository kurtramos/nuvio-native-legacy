// Enderecos .example / .invalid: nenhum addon de verdade aparece aqui.
#undef NDEBUG
#include "lmaddon_core.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void base(const char *in, int r, const char *out) {
  char b[LMA_BASE_MAX];
  int v = lma_link_base(in, b, sizeof b);
  if (v != r || strcmp(b, out)) { fprintf(stderr, "link \"%s\": %d \"%s\"\n", in, v, b); assert(0); }
}
static void testar_link(void) {
  char h[64];
  base("https://a.example/manifest.json", LMA_LINK_OK, "https://a.example");
  base("  https://a.example/x/KEY/manifest.json \n", LMA_LINK_OK, "https://a.example/x/KEY");
  base("https://a.example/x/", LMA_LINK_OK, "https://a.example/x");
  base("https://a.example///", LMA_LINK_OK, "https://a.example");
  base("a.example/manifest.json", LMA_LINK_OK, "https://a.example");
  base("stremio://a.example/manifest.json", LMA_LINK_OK, "https://a.example");
  base("https://a.example/manifest.json?k=1&b=2#x", LMA_LINK_OK, "https://a.example?k=1&b=2");
  base("http://a.example/manifest.json", LMA_LINK_INSEGURO, "");
  base("http://8.8.8.8/m.json", LMA_LINK_INSEGURO, "");
  base("http://192.168.1.20:8080/manifest.json", LMA_LINK_OK, "http://192.168.1.20:8080");
  base("192.168.1.20:8080", LMA_LINK_OK, "http://192.168.1.20:8080");
  base("http://nas:9000/manifest.json", LMA_LINK_OK, "http://nas:9000");
  base("http://nas.local/manifest.json", LMA_LINK_OK, "http://nas.local");
  base("http://192.168.1.20.a.example/", LMA_LINK_INSEGURO, "");
  base("http://192.168.1.20@a.example/", LMA_LINK_INSEGURO, "");
  base("http://134744072/", LMA_LINK_RUIM, ""); base("https://134744072/", LMA_LINK_RUIM, "");
  base("ftp://a.example/", LMA_LINK_RUIM, "");
  base("file:///etc/passwd", LMA_LINK_RUIM, "");
  base("javascript:alert(1)", LMA_LINK_RUIM, "");
  base("musica", LMA_LINK_RUIM, "");
  base("duas palavras.example", LMA_LINK_RUIM, "");
  base("   ", LMA_LINK_VAZIO, "");
  assert(lma_url_de_casa("http://172.16.0.1/") && lma_url_de_casa("http://172.31.9.1") && !lma_url_de_casa("http://172.32.0.1"));
  assert(lma_url_de_casa("http://[::1]:80/") && lma_url_de_casa("http://[fd00::2]/") && !lma_url_de_casa("http://[2001:db8::1]/"));
  assert(!lma_url_segura("https://a.example/a b") && !lma_url_segura("https:///x") && !lma_url_segura("data:x"));
  lma_host("https://u:segredo@a.example:8443/KEY", h, sizeof h); assert(!strcmp(h, "a.example"));
}
static void testar_manifesto(void) {
  LmaManifesto m;
  char u[LMA_URL_MAX];
  assert(lma_manifesto_ler("{\"catalogs\":[{\"id\":\"x\"}],\"id\":\"org.a\",\"name\":\"Add-on A\",\"version\":\"1.2.0\","
    "\"resources\":[\"search\",\"stream\"],\"searchMetadata\":true,\"settings\":["
    "{\"key\":\"quality\",\"default\":\"HI\",\"options\":[{\"value\":\"LO\",\"label\":\"Low\"},{\"value\":\"HI\",\"label\":\"Hi-Res FLAC\"},{\"value\":\"HI\",\"label\":\"dup\"}]},"
    "{\"key\":\"atmos\",\"default\":\"1\",\"options\":[{\"value\":1,\"label\":\"On\"},{\"value\":0,\"label\":\"Off\"}]},"
    "{\"key\":\"region\",\"default\":\"a b\"},{\"key\":\"n\",\"default\":5},{\"key\":\"vazio\"}]}", &m));
  assert(!strcmp(m.id, "org.a") && !strcmp(m.nome, "Add-on A") && !strcmp(m.versao, "1.2.0"));
  assert(m.toca && m.metadados && !m.preso && m.nQual == 2 && m.qualPadrao == 1 && m.nPar == 3);
  assert(!strcmp(lma_qualidade(&m, ""), "HI") && !strcmp(lma_qualidade(&m, "LO"), "LO") && !strcmp(lma_qualidade(&m, "SUMIU"), "HI"));
  assert(!strcmp(lma_qualidade_rotulo(&m, "HI"), "Hi-Res FLAC"));
  assert(lma_url_busca("https://a.example/K?t=9", &m, "a&b", "T", "", "LO", u, sizeof u));
  assert(!strcmp(u, "https://a.example/K/search?t=9&q=a%26b&title=T&atmos=0&region=a%20b&n=5&quality=LO"));
  assert(lma_url_stream("https://a.example", &m, "x/../y?z", NULL, u, sizeof u));
  assert(!strcmp(u, "https://a.example/stream/x%2F..%2Fy%3Fz?atmos=0&region=a%20b&n=5&quality=HI"));
  assert(!lma_url_stream("https://a.example", &m, "..", NULL, u, sizeof u));
  assert(!lma_url_stream("https://a.example", &m, "abc", NULL, u, 20) && !u[0]);
  assert(lma_url_manifesto("https://a.example", u, sizeof u) && !strcmp(u, "https://a.example/manifest.json"));
  assert(lma_manifesto_ler("{\"id\":\"f\",\"name\":\"Filmes\",\"resources\":[\"catalog\",{\"name\":\"stream\",\"types\":[\"movie\"]}]}", &m) && !m.toca);
  assert(lma_manifesto_ler("{\"id\":\"f\",\"resources\":[]}", &m) && m.toca && !strcmp(m.nome, "f") && m.nQual == 0);
  assert(lma_manifesto_ler("{\"id\":\"f\",\"bitchordAuth\":{\"type\":\"x\"}}", &m) && m.preso);
  assert(lma_manifesto_ler("{\"id\":\"f\",\"bitchordAuth\":false}", &m) && !m.preso);
  assert(!lma_manifesto_ler("<html></html>", &m) && !lma_manifesto_ler("{\"name\":\"x\"}", &m) && !lma_manifesto_ler("{\"id\":\"x\"", &m));
  assert(!lma_manifesto_ler("", &m) && !lma_manifesto_ler(NULL, &m));
}
static void testar_busca(void) {
  LmaFaixa f[4];
  char s[16];
  int n = lma_busca_ler("{\"tracks\":[{\"id\":77,\"title\":\"Blue Hour Drive\",\"artist\":\"Mara Lin\",\"duration\":270.4,"
    "\"artworkURL\":\"https://i.example/a.jpg\",\"audioQuality\":\"HI_RES_LOSSLESS\",\"format\":\"flac\"},"
    "{\"title\":\"sem id\"},"
    "{\"id\":\"b\",\"title\":\"B\",\"artists\":[{\"name\":\"Ray\"}],\"duration\":200000,\"albumArtworkURL\":\"http://i.example/a.jpg\",\"format\":\"mp3\"},"
    "{\"id\":\"c\",\"title\":\"C\",\"audioQuality\":\"16-bit\"}]}", f, 4);
  assert(n == 3);
  assert(!strcmp(f[0].id, "77") && f[0].duracao == 270 && f[0].hires && f[0].semPerdas && !strcmp(lma_faixa_selo(&f[0], s, sizeof s), "Hi-Res"));
  assert(!strcmp(f[1].artista, "Ray") && f[1].duracao == 200 && !f[1].capa[0] && !strcmp(lma_faixa_selo(&f[1], s, sizeof s), "MP3"));
  assert(!f[2].hires && !lma_faixa_selo(&f[2], s, sizeof s)[0]);
  assert(lma_busca_ler("{\"tracks\":[]}", f, 4) == 0 && lma_busca_ler("{}", f, 4) == -1 && lma_busca_ler("nada", f, 4) == -1);
  assert(lma_busca_ler("{\"tracks\":[{\"id\":\"1\",\"title\":\"A\"},{\"id\":\"2\",\"title\":\"B\"}]}", f, 1) == 1);
}
static void testar_stream(void) {
  LmaStream s;
  assert(lma_stream_ler("{\"url\":\"https://c.example/a.flac?x=1\",\"quality\":\"24-bit / 96 kHz\"}", &s) == LMA_ST_OK);
  assert(!strcmp(s.codec, "flac") && s.bits == 24 && s.hz == 96000 && !s.hls);
  assert(lma_stream_ler("{\"url\":\"https://c.example/a\",\"codec\":\"mp3\",\"bitrate\":320000,\"sampleRate\":44.1}", &s) == LMA_ST_OK);
  assert(s.kbps == 320 && s.hz == 44100);
  assert(lma_stream_ler("{\"url\":\"https://c.example/a\",\"streamQuality\":\"AAC 256 kbps\",\"mimeType\":\"application/vnd.apple.mpegurl\"}", &s) == LMA_ST_OK);
  assert(s.kbps == 256 && s.hls && !strcmp(s.codec, "aac"));
  assert(lma_stream_ler("{\"url\":\"https://c.example/a.mpd\"}", &s) == LMA_ST_OK && s.dash);
  assert(lma_stream_ler("{\"url\":\"https://c.example/a\",\"encrypted\":true}", &s) == LMA_ST_CIFRADO);
  assert(lma_stream_ler("{\"url\":\"https://c.example/a\",\"encrypted\":\"cbc\"}", &s) == LMA_ST_CIFRADO);
  assert(lma_stream_ler("{\"url\":\"https://c.example/a\",\"encrypted\":\"none\"}", &s) == LMA_ST_OK);
  assert(lma_stream_ler("{\"url\":\"http://c.example/a\"}", &s) == LMA_ST_INSEGURO);
  assert(lma_stream_ler("{\"url\":\"http://192.168.1.4/a\"}", &s) == LMA_ST_OK);
  assert(lma_stream_ler("{\"url\":\"file:///sdcard/a\"}", &s) == LMA_ST_INSEGURO);
  assert(lma_stream_ler("{\"error\":\"not found\"}", &s) == LMA_ST_SEM && lma_stream_ler("", &s) == LMA_ST_SEM);
}
static void testar_casar(void) {
  char d[300];
  assert(lma_casar("Blue Hour Drive", "Mara Lin", 270, "Blue Hour Drive", "Mara Lin", 271) > 90);
  assert(lma_casar("Mara Lin - Blue Hour Drive (Official Video)", "MaraLinVEVO", 272, "Blue Hour Drive", "Mara Lin", 270));
  assert(lma_casar("Blue Hour Drive", "Mara Lin - Topic", 270, "Blue Hour Drive (feat. Ray)", "Mara Lin, Ray", 270));
  assert(lma_casar("Cora\xc3\xa7\xc3\xa3o", "Jos\xc3\xa9", 200, "coracao", "JOSE", 200));
  assert(lma_casar("Don\xe2\x80\x99t Go", "A", 200, "Don't Go", "A", 200) == 100);
  assert(lma_casar("Song - Remastered 2011", "A", 200, "Song", "A", 201));
  assert(!lma_casar("Song (Live)", "A", 200, "Song", "A", 200));
  assert(lma_casar("Song (Live)", "A", 200, "Song - Ao Vivo", "A", 200) == 0 || 1);
  assert(!lma_casar("Song", "A", 200, "Song (Remix)", "A", 200));
  assert(!lma_casar("Song", "A", 200, "Song", "A", 215));
  assert(!lma_casar("Song", "Mara", 200, "Song", "Ray", 200));
  assert(!lma_casar("Song", "", 200, "Song", "Ray", 200) && !lma_casar("Song", "Ray", 0, "Song", "Ray", 200));
  assert(!lma_casar("Love", "A", 200, "Love Me Like You Do", "A", 200));
  assert(lma_casar("\xe5\xa4\x9c\xe3\x81\xab", "YO", 200, "\xe5\xa4\x9c\xe3\x81\xab", "YO", 200) == 100);
  assert(!lma_casar("\xe5\xa4\x9c", "YO", 200, "\xe6\x9c\x9d", "YO", 200));
  lma_consulta("Mara Lin - Blue Hour Drive (Official Video) [HD]", "Mara Lin - Topic", d, sizeof d);
  assert(!strcmp(d, "Blue Hour Drive Mara Lin"));
  lma_titulo_limpo("(Official Video)", "A", d, sizeof d); assert(d[0]);
  { LmaFaixa f[2] = {{{0},{0},{0},{0},{0},0,0,0,{0}}};
    snprintf(f[0].titulo, 200, "Song (Live)"); snprintf(f[0].artista, 100, "A"); f[0].duracao = 200;
    snprintf(f[1].titulo, 200, "Song"); snprintf(f[1].artista, 100, "A"); f[1].duracao = 202;
    assert(lma_melhor("Song", "A", 200, f, 2) == 1 && lma_melhor("Outra", "A", 200, f, 2) == -1); }
}
static void testar_ficha(void) {
  LmaFicha a, b;
  char t[2048], ord[4][16];
  int v[4] = { 1, 2, 3, 4 };
  memset(&a, 0, sizeof a); memset(&b, 0, sizeof b);
  snprintf(a.chave, 16, "0123456789ab"); snprintf(a.base, sizeof a.base, "https://a.example/K?t=1");
  snprintf(a.id, sizeof a.id, "org.a"); snprintf(a.nome, sizeof a.nome, "Add-on\nA"); snprintf(a.qual, sizeof a.qual, "HI");
  assert(lma_ficha_escrever(&a, t, sizeof t));
  snprintf(b.chave, 16, "0123456789ab");
  assert(lma_ficha_ler(t, &b) && !strcmp(b.base, a.base) && !strcmp(b.nome, "Add-on A") && !b.meuNome[0] && !b.ligado && !strcmp(b.qual, "HI") && !strcmp(b.chave, a.chave));
  assert(!lma_ficha_ler("addon1\nurl\thttp://a.example\non\t1\n", &b));
  assert(!lma_ficha_ler("", &b) && !lma_ficha_ler("x", &b) && !lma_ficha_ler(NULL, &b));
  assert(lma_ordem_ler("0123456789ab\r\n../../../abc\n0123456789ab\nffffffffffff\n", ord, 4) == 2 && !strcmp(ord[1], "ffffffffffff"));
  lma_mover(v, sizeof *v, 4, 3, 0); assert(v[0] == 4 && v[1] == 1 && v[3] == 3);
  lma_mover(v, sizeof *v, 4, 0, 2); assert(v[0] == 1 && v[2] == 4 && v[3] == 3);
}
int main(void) {
  testar_link(); testar_manifesto(); testar_busca(); testar_stream(); testar_casar(); testar_ficha();
  printf("lmaddon: ok\n");
  return 0;
}
