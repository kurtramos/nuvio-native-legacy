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
  base("http://nas/manifest.json", LMA_LINK_OK, "http://nas"); base("nas/manifest.json", LMA_LINK_OK, "http://nas"); base("https://nas/manifest.json", LMA_LINK_OK, "https://nas");
  base("http://nas", LMA_LINK_OK, "http://nas"); base("nas", LMA_LINK_RUIM, ""); base("localhost:9000", LMA_LINK_OK, "http://localhost:9000");
  base("a.example/cfg?u=https://b.example/y", LMA_LINK_OK, "https://a.example/cfg?u=https://b.example/y"); base("a.example/https://b.example/y", LMA_LINK_OK, "https://a.example/https://b.example/y");
  base("veja:https://a.example/x", LMA_LINK_RUIM, ""); base("(https://a.example/x)", LMA_LINK_RUIM, ""); base("://a.example", LMA_LINK_RUIM, ""); base("https://", LMA_LINK_RUIM, "");
  base("http://192.168.1.20.a.example/", LMA_LINK_INSEGURO, "");
  // usuario:senha@ nao vai no pedido: recusado aqui, e nao "sem resposta" depois.
  base("http://192.168.1.20@a.example/", LMA_LINK_RUIM, "");
  base("https://eu:SEGREDO@a.example/manifest.json", LMA_LINK_RUIM, "");
  base("http://eu:SEGREDO@192.168.1.20:8080", LMA_LINK_RUIM, "");
  base("https://a.example/u@b/manifest.json?m=c@d", LMA_LINK_OK, "https://a.example/u@b?m=c@d");
  base("http://[fd00::20]:8080/manifest.json", LMA_LINK_OK, "http://[fd00::20]:8080");
  base("http://[fd]a.example/", LMA_LINK_RUIM, "");
  base("http://010.8.8.8/manifest.json", LMA_LINK_INSEGURO, "");
  base("http://134744072/", LMA_LINK_RUIM, ""); base("https://134744072/", LMA_LINK_RUIM, "");
  base("ftp://a.example/", LMA_LINK_RUIM, "");
  base("file:///etc/passwd", LMA_LINK_RUIM, "");
  base("javascript:alert(1)", LMA_LINK_RUIM, "");
  base("musica", LMA_LINK_RUIM, "");
  // O "https://" de um link la dentro nao muda o endereco de casa.
  base("192.168.1.20:7000/cfg?u=https://b.example", LMA_LINK_OK, "http://192.168.1.20:7000/cfg?u=https://b.example");
  base("duas palavras.example", LMA_LINK_RUIM, "");
  base("   ", LMA_LINK_VAZIO, "");
  assert(lma_url_de_casa("http://172.16.0.1/") && lma_url_de_casa("http://172.31.9.1") && !lma_url_de_casa("http://172.32.0.1"));
  assert(lma_url_de_casa("http://[::1]:80/") && lma_url_de_casa("http://[fd00::2]/") && !lma_url_de_casa("http://[2001:db8::1]/"));
  // Escritas que outro programa pode ler como um endereco de fora.
  assert(!lma_url_de_casa("http://010.8.8.8/") && !lma_url_de_casa("http://10.8.8.010/") && !lma_url_de_casa("http://+10.0.0.1/"));
  assert(!lma_url_de_casa("http://10.0.0.256/") && !lma_url_de_casa("http://10.0.0/") && !lma_url_de_casa("http://10.0.0.1.2/") && lma_url_de_casa("http://10.0.0.0/"));
  assert(!lma_url_de_casa("http://[fd]a.example/") && !lma_url_de_casa("http://[fc.example]/") && !lma_url_de_casa("http://[fd::1]/"));
  assert(!lma_url_de_casa("http://[fd00::1/") && !lma_url_segura("https://[fd00::1]x/") && lma_url_de_casa("http://[fe80::1%25wlan0]:80/"));
  assert(!lma_url_segura("https://a.example/a b") && !lma_url_segura("https:///x") && !lma_url_segura("data:x"));
  lma_host("https://u:segredo@a.example:8443/KEY", h, sizeof h); assert(!strcmp(h, "a.example"));
}
// O link no meio do que foi colado.
static void texto(const char *in, int r, const char *out) {
  char b[1100];
  int v = lma_link_do_texto(in, b, sizeof b);
  if (v != r || strcmp(b, out)) { fprintf(stderr, "texto \"%s\": %d \"%s\"\n", in, v, b); assert(0); }
}
static void testar_texto(void) {
  // Colado de um forum, de uma conversa ou de uma pagina.
  texto("[url]https://a.example/x[/url]", 1, "https://a.example/x");
  texto("[url=https://a.example/x]Add-on[/url]", 1, "https://a.example/x");
  texto("<https://a.example/x|Add-on>", 1, "https://a.example/x");
  texto("|https://a.example/x|Add-on|", 1, "https://a.example/x"); texto("Add-on|https://a.example/x|home", 1, "https://a.example/x"); texto("https://a.example/x|", 1, "https://a.example/x"); texto("https://a.example/x|https://b.example/y", 1, "https://a.example/x");
  texto("https://a.example|Add-on", 1, "https://a.example"); texto("192.168.1.20:7000|Add-on", 1, "192.168.1.20:7000");
  // O "|" dos ajustes que o addon escreve no link fica, inteiro.
  texto("https://a.example/sort=quality|limit=5", 1, "https://a.example/sort=quality|limit=5"); texto("https://a.example/sort=quality|limit=5/configure", 1, "https://a.example/sort=quality|limit=5/configure");
  texto("<https://a.example/sort=quality|limit=5/manifest.json|Add-on>", 1, "https://a.example/sort=quality|limit=5/manifest.json");
  texto("_https://a.example/x_", 1, "https://a.example/x");
  texto("&lt;https://a.example/x&gt;", 1, "https://a.example/x");
  texto("https://a.example/x\\n", 1, "https://a.example/x");
  texto("https://a.example/x\xec\x9e\x85\xeb\x8b\x88\xeb\x8b\xa4", 1, "https://a.example/x");
  texto("FLAC 44.1/16: a.example/x", 1, "a.example/x");
  texto("24.12.2026/14:05 a.example/x", 1, "a.example/x");
#define M "https://a.example/K-e_y=/manifest.json"
  char g[3000];
  // Um link limpo nao muda.
  static const char *const LIMPO[] = { M, "http://192.168.1.20:7000/k/manifest.json", "stremio://a.example/manifest.json", "a.example/x", "nas:9000",
    "nas/manifest.json", "http://[fd00::20]:8080/manifest.json", "[fd00::20]:8080/x", "https://a.example/a=1|b=2/manifest.json", "https://a.example/manifest.json?k=1&b=(2)#x",
    "https://a.example/cfg?u=https://b.example/manifest.json", "a.example/cfg?u=https://b.example/y", "https://p.example/https://a.example/x", "https://a.example/x?t=abc==",
    "https://a.example/manifest.json/", "http://a.example/manifest.json", "https://a.example/\xc3\xa9/x", "https://a.example/~u/$x/m-_" };
  for (size_t i = 0; i < sizeof LIMPO / sizeof *LIMPO; i++) {
    char b[LMA_BASE_MAX], d[LMA_BASE_MAX];
    int r = lma_link_base(LIMPO[i], b, sizeof b);
    texto(LIMPO[i], 1, LIMPO[i]);
    // O que se guarda e lido de novo sem mudar.
    if (r == LMA_LINK_OK) assert(lma_link_base(b, d, sizeof d) == LMA_LINK_OK && !strcmp(b, d)); else assert(r == LMA_LINK_INSEGURO);
  }
  // Uma mensagem inteira, com o que cerca o link.
  texto("  Here it is: " M " enjoy!", 1, M); texto("\n" M "\r\n", 1, M);
  texto("(" M ")", 1, M); texto("[Add-on](" M ")", 1, M); texto("[a.b/c](" M ").", 1, M); texto("<" M ">", 1, M); texto("\"" M "\",", 1, M);
  texto("'" M "'", 1, M); texto("`" M "`", 1, M); texto("**" M "**", 1, M); texto("_" M "_", 1, M); texto(M ":", 1, M); texto(M "?", 1, M); texto(M "...", 1, M);
  texto("veja:" M, 1, M); texto("Link" M, 1, M); texto("1." M, 1, M); texto("HTTPS://A.example/Manifest.JSON!", 1, "HTTPS://A.example/Manifest.JSON");
  texto("(a.example/x)", 1, "a.example/x"); texto("https://a.example/x.", 1, "https://a.example/x"); texto("https://a.example/x_(1).", 1, "https://a.example/x_(1)");
  // Pontuacao de outras escritas e espacos que nao se ve.
  texto(M "\xe3\x80\x82", 1, M); texto("\xe3\x80\x8c" M "\xe3\x80\x8d", 1, M); texto("\xef\xbc\x88" M "\xef\xbc\x89", 1, M); texto(M "\xe3\x82\x92\xe8\xbf\xbd\xe5\x8a\xa0", 1, M);
  texto("\xef\xbb\xbf" M, 1, M); texto(M "\xc2\xa0oi", 1, M); texto(M "\xe2\x80\x8b", 1, M); texto("\xe2\x80\x9c" M "\xe2\x80\x9d", 1, M); texto("\xc2\xab" M "\xc2\xbb", 1, M);
  // Varios links: o que termina em manifest.json, depois o que tem https.
  texto("Site: https://site.example  Addon: " M, 1, M); texto(M " https://b.example/manifest.json", 1, M); texto("https://site.example https://b.example", 1, "https://site.example");
  texto("a.example/K/manifest.json\nhttps://chat.example/x", 1, "a.example/K/manifest.json"); texto("a.example/K/manifest.json " M, 1, M);
  texto("It ends in manifest.json: https://a.example/x", 1, "https://a.example/x"); texto("https://chat.example/x and/or a.example/y", 1, "https://chat.example/x");
  texto("ftp://b.example/x a.example/y", 1, "a.example/y"); texto("Try a.example/y and/or b.example/z", 1, "a.example/y"); texto("http://a.example/manifest.json", 1, "http://a.example/manifest.json");
  // Um endereco com porta ou caminho vale mais do que uma palavra com ponto; e o https, mais do que o mesmo http.
  texto("The add-on (v1.2) runs on 192.168.1.20:7000", 1, "192.168.1.20:7000"); texto("Use a home address, e.g. 192.168.1.20:7000", 1, "192.168.1.20:7000");
  texto("Music add-on 2.0: a.example/KEY", 1, "a.example/KEY"); texto("Open x.apk then add nas:7000", 1, "nas:7000"); texto("It is a.example", 1, "a.example");
  texto("http://a.example/x https://a.example/x", 1, "https://a.example/x"); texto("http://a.example/K/manifest.json " M, 1, M);
  // Colado na palavra de antes, ou com um rotulo.
  texto("Do you have the link?" M, 1, M); texto("addon=" M, 1, M); texto("addon/" M, 1, M); texto("#" M, 1, M); texto("https://" M, 1, M);
  texto("Link:a.example/x", 1, "a.example/x"); texto("IP=192.168.1.20:7000", 1, "192.168.1.20:7000"); texto("ip:nas:7000", 1, "nas:7000"); texto("- a.example/x", 1, "a.example/x");
  // Dois links sem espaco entre eles: o primeiro.
  texto(M "," M, 1, M); texto("https://a.example/x,https://b.example/y", 1, "https://a.example/x"); texto("[https://a.example/x](https://a.example/x)", 1, "https://a.example/x");
  texto("192.168.1.2:80,192.168.1.3:80", 1, "192.168.1.2:80"); texto("https://a.example/x=1,y=2;z", 1, "https://a.example/x=1,y=2;z");
  // Setas, emojis e a pontuacao arabe e hindi nao sao do link.
  texto("\xe2\x86\x92" "a.example/x\xf0\x9f\x98\x80", 1, "a.example/x"); texto("https://a.example/x\xe2\x9c\x85\xef\xb8\x8f", 1, "https://a.example/x");
  texto("https://a.example/x\xd8\x8c", 1, "https://a.example/x"); texto("https://a.example/x\xd8\x9f", 1, "https://a.example/x"); texto("https://a.example/x\xe0\xa5\xa4", 1, "https://a.example/x");
  // Com usuario e senha nao se usa, e fica como veio.
  texto("u:p@a.example/x", 0, "u:p@a.example/x"); texto("https://u:p@a.example/x", 0, "https://u:p@a.example/x");
  // Sem link: a primeira palavra (ou a que mais parece um), e a tela diz o que faltou.
  texto("", 0, ""); texto(NULL, 0, ""); texto(" \n\xc2\xa0 ", 0, ""); texto("...", 0, ""); texto("ola mundo", 0, "ola"); texto("and/or", 0, "and/or"); texto("https://", 0, "https:/" "/"); texto("oi ftp://b.example/x", 0, "ftp://b.example/x"); texto("://", 0, "://"); texto("x://", 0, "x://");
  // Comprido demais nao vira outro link, e nada passa do lugar que tem.
  memset(g, 'a', sizeof g - 1); g[sizeof g - 1] = 0; memcpy(g, "https://a.example/", 18);
  { char b[1100], c[8] = "1234567"; assert(!lma_link_do_texto(g, b, sizeof b) && strlen(b) == LMA_BASE_MAX - 1); assert(lma_link_do_texto(M, c, sizeof c) == 1 && !strcmp(c, "https:/")); }
  g[2000] = ' '; memcpy(g + 2001, M, sizeof M); texto(g, 1, M);
#undef M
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
// Os dois titulos, nos dois sentidos: a nota esperada (0 = nao sao a mesma gravacao).
static int errosPar;
static void par(const char *a, const char *aa, long da, const char *b, const char *ab, long db, int nota) {
  int v = lma_casar(a, aa, da, b, ab, db), w = lma_casar(b, ab, db, a, aa, da);
  if (v != nota || w != nota) { fprintf(stderr, "par \"%s\" / %s e \"%s\" / %s: %d %d, esperava %d\n", a, aa, b, ab, v, w, nota); errosPar++; }
}
static void consulta(const char *t, const char *a, const char *q) {
  char d[300];
  lma_consulta(t, a, d, sizeof d);
  if (strcmp(d, q)) { fprintf(stderr, "consulta \"%s\" / %s: \"%s\", esperava \"%s\"\n", t, a, d, q); errosPar++; }
}
static void testar_pares(void) {
  static const char *const MN = "Night Crew, Mila";
  // A versao escrita na frente, com o nome do artista.
  par("Mara Lin Unplugged - Blue Hour", "Mara Lin", 276, "Blue Hour", "Mara Lin", 273, 0);
  par("Mara Lin Live at the Hall - Blue Hour", "Mara Lin", 288, "Blue Hour", "Mara Lin", 285, 0);
  par("Mara Lin (Live) - Blue Hour", "Mara Lin", 285, "Blue Hour", "Mara Lin", 285, 0);
  par("Mara Lin in Concert - Blue Hour", "Mara Lin", 285, "Blue Hour", "Mara Lin", 285, 0);
  par("Mara Lin Session - Blue Hour", "Mara Lin", 285, "Blue Hour", "Mara Lin", 285, 0);
  par("Simon & Lin Live - Blue Hour", "Simon & Lin", 310, "Blue Hour", "Simon & Lin", 308, 0);
  par("Live Live - Blue Hour", "Live", 285, "Blue Hour", "Live", 285, 0);
  par("The Cover Kids - Blue Hour", "Cover Kids", 285, "Blue Hour", "The Cover Kids", 285, 100);
  // O convidado na frente do traco: "Fire" e o titulo, nao o artista.
  par("Fire ft Mila - Radio Edit", MN, 200, "Water ft Mila - Radio Edit", MN, 204, 0);
  par("Fire feat. Mila - Radio Edit", MN, 200, "Water feat. Mila - Radio Edit", MN, 204, 0);
  par("Fire feat. Mila - Live", MN, 200, "Water feat. Mila - Live", MN, 204, 0);
  par("Fire with Mila - Live", MN, 200, "Water with Mila - Live", MN, 204, 0);
  par("Fire ft Mila - Radio Edit", MN, 200, "Fire (feat. Mila) [Radio Edit]", MN, 200, 100);
  par("Mila (Official) - Blue Hour", "Mila", 200, "Blue Hour", "Mila", 200, 100);
  // O que vem depois do convidado ainda diz qual e a gravacao.
  par("Fire feat. Mila (Spanish Version)", MN, 200, "Fire", MN, 200, 0);
  par("Fire feat. Mila - Club Mix", MN, 200, "Fire", MN, 200, 0);
  par("Fire feat. Mila - Club Mix", MN, 200, "Fire (feat. Mila) - Club Mix", MN, 200, 100);
  par("Fire feat. Mila (Official Video)", MN, 200, "Fire", MN, 200, 100);
  par("Fire feat. Ray", MN, 200, "Fire", MN, 200, 75);      // so um dos lados diz o Ray: toca, mas a busca nao junta
  // Um enfeite no mesmo pedaco nao esconde a regravacao, a parte, a lingua.
  par("Blue Hour (Re-Recorded / Remastered)", "A", 192, "Blue Hour", "A", 192, 0);
  par("Blue Hour (Rerecorded) [Remastered]", "A", 192, "Blue Hour (Re-Recorded)", "A", 192, 96);      // a mesma regravacao, escrita de outro jeito
  par("The Four Winds - Winter HD", "A", 200, "The Four Winds - Summer HD", "A", 204, 0);
  par("The Four Winds - Winter Official Audio", "A", 200, "The Four Winds", "A", 200, 0);
  par("Song (Part 1 Official Video)", "A", 200, "Song (Part 2 Official Video)", "A", 201, 0);
  par("Song (Spanish Version Official Video)", "A", 200, "Song", "A", 200, 0);
  par("Song (Official Japanese Video)", "A", 200, "Song", "A", 200, 0);
  par("Song (2023 Version Official Video)", "A", 200, "Song", "A", 200, 0);
  par("Song (Take 2 / Remastered)", "A", 200, "Song", "A", 200, 0);
  par("Song (Stripped Official Video)", "A", 200, "Song", "A", 200, 0);
  // E o que e so enfeite continua a cair.
  par("Song - 24-Bit Digital Remaster", "A", 200, "Song", "A", 200, 100);
  par("Song - 40th Anniversary Version / 2010 Remastered", "A", 200, "Song", "A", 200, 100);
  par("Song - Single Version / Remastered 2011", "A", 200, "Song", "A", 200, 100);
  par("Song (Remastered 2009 Version)", "A", 200, "Song", "A", 200, 100);
  par("Song - The Official Video", "A", 200, "Song", "A", 200, 100);
  par("Song (Clip Officiel)", "A", 200, "Song", "A", 200, 100);
  par("Song (2012 - Remaster)", "A", 254, "Song", "A", 254, 100);
  par("Song - 1998 - Remaster", "A", 254, "Song", "A", 254, 100);
  par("Song - 1998", "A", 254, "Song", "A", 254, 0);
  par("Mara Lin Blue Hour Drive Official Video", "Mara Lin", 270, "Blue Hour Drive", "Mara Lin", 270, 70);
  // A mesma parte, escrita de dois jeitos.
  par("Song, Pt. 2", "A", 239, "Song, Part 2", "A", 239, 100);
  par("Song (Pts. 1-5)", "A", 239, "Song (Parts 1-5)", "A", 239, 100);
  par("Song, Pt. 1", "A", 239, "Song, Part 2", "A", 239, 0);
  // O titulo e um ano, ou "Audio", com um convidado depois.
  par("Big Town - 1999 ft. Ray (Official Video)", "Big Town", 189, "1999", "Big Town, Ray", 189, 100);
  par("Big Town - 1999 feat. Ray", "Big Town", 189, "1999 (feat. Ray)", "Big Town, Ray", 189, 100);
  par("Big Town - Audio (Official Video) ft. Ray, Ana", "Big Town", 206, "Audio", "Big Town, Ray, Ana", 206, 100);
  par("Big Town - Official Audio ft. Ray", "Big Town", 206, "Big Town", "Big Town", 206, 75);
  // O filme diz qual "Main Title" e; o mesmo filme, escrito de outro jeito, nao separa.
  par("Main Title (From \"The Long Road\")", "Jo Vale", 150, "Main Title (From \"Glass City\")", "Jo Vale", 152, 0);
  par("Main Title (From \"The Long Road\")", "Jo Vale", 150, "Main Title (From the Motion Picture \"The Long Road\")", "Jo Vale", 150, 100);
  par("Blue Hour (From \"The Long Road: Part 1\")", "Jo Vale", 150, "Blue Hour", "Jo Vale", 150, 100);
  // Artistas: um pedaco de "X With Y" ou "X y Y" nao vale no meio de outro nome.
  par("Blue Hour", "Sleeping With Wolves", 200, "Blue Hour", "Sleeping at Noon", 200, 0);
  par("Blue Hour", "Angel y Luis", 200, "Blue Hour", "Angel Moreno", 200, 0);
  par("Blue Hour", "Angel y Luis", 200, "Blue Hour", "Luis", 200, 100);
  par("Mara Lin - Blue Hour", "MaraLinVevo", 200, "Blue Hour", "Mara Lin", 200, 100);
  // Nomes: outro convidado, outro regente, um sobrenome em comum, quem toca as musicas dos outros.
  par("Blue Hour (feat. Ana Reis)", "Mara Lin", 200, "Blue Hour (feat. Bob Sol)", "Mara Lin", 200, 0);
  par("Blue Hour", "Mara Lin, Ana Reis", 200, "Blue Hour", "Mara Lin, Bob Sol", 200, 0);
  par("Symphony No. 5", "City Orchestra, Ana Reis", 440, "Symphony No. 5", "City Orchestra, Bob Sol", 440, 0);
  par("Blue Hour", "Lin & Reis", 200, "Blue Hour", "Ana Lin", 200, 0);
  par("Blue Hour", "Lin & Reis", 200, "Blue Hour", "Mara Lin & Ana Reis", 200, 100);
  par("Blue Hour", "Mara Lin & Tom Reis", 200, "Blue Hour", "Mara Lin, Antonio Carlos Reis", 200, 100);
  par("Blue Hour", "Mara Lin", 200, "Blue Hour", "A Tribute to Mara Lin", 200, 0);
  par("Blue Hour", "Mara Lin", 200, "Blue Hour", "The Great Mara Lin Show", 200, 0);
  par("Blue Hour", "acdcVEVO", 200, "Blue Hour", "AC/DC", 200, 100);
  // A orquestra no titulo e uma regravacao, menos se o outro lado a diz no artista.
  par("Blue Hour (with The City Philharmonic Orchestra)", "Mara Lin", 200, "Blue Hour", "Mara Lin", 200, 0);
  par("Blue Hour (with The City Philharmonic Orchestra)", "Mara Lin", 200, "Blue Hour", "Mara Lin, The City Philharmonic Orchestra", 200, 100);
  par("Blue Hour", "Mara Lin", 200, "Blue Hour", "Mara Lin, City Symphony Orchestra", 200, 100);
  // Entre parenteses, uma palavra desconhecida pode ser outra gravacao.
  par("Blue Hour (Club Mix feat. Ray)", "Mara Lin", 200, "Blue Hour (feat. Ray)", "Mara Lin", 200, 0);
  par("Blue Hour (Official Piano Video)", "Mara Lin", 200, "Blue Hour", "Mara Lin", 200, 0);
  par("Blue Hour (New Recording / Remastered)", "Mara Lin", 200, "Blue Hour", "Mara Lin", 200, 0);
  par("Blue Hour (From the Basement)", "Mara Lin", 200, "Blue Hour", "Mara Lin", 200, 0);
  par("Blue Hour (Love Theme from \"Glass City\")", "Mara Lin", 200, "Blue Hour", "Mara Lin", 200, 100);
  par("Blue Hour (Official Video) [4K 60fps Upgrade]", "Mara Lin", 200, "Blue Hour", "Mara Lin", 200, 100);
  par("Blue Hour (The Official 2010 City Cup Song)", "Mara Lin", 200, "Blue Hour", "Mara Lin", 200, 100);
  par("Mara Lin Piano Tutorial - Blue Hour", "Mara Lin", 200, "Blue Hour", "Mara Lin", 200, 0);
  // A mesma palavra escrita de outro jeito.
  par("Rock & Blue", "Mara Lin", 200, "Rock and Blue", "Mara Lin", 200, 100);
  par("Sol & Mar", "Mara Lin", 200, "Sol e Mar", "Mara Lin", 200, 100);
  par("Rock n Blue", "Mara Lin", 200, "Rock and Blue", "Mara Lin", 200, 100);
  par("T.N.X.", "Mara Lin", 200, "TNX", "Mara Lin", 200, 96);
  par("Blue Hour, Pt. II", "Mara Lin", 200, "Blue Hour (Part 2)", "Mara Lin", 200, 100);
  par("Blue Hour, Pt. I", "Mara Lin", 200, "Blue Hour (Part 2)", "Mara Lin", 200, 0);
  par("Bl!ng", "Li$a", 200, "Bling", "Lisa", 200, 100);
  par("Blue Hour (part. Ana Reis)", "Mara Lin", 200, "Blue Hour", "Mara Lin, Ana Reis", 200, 100);
  par("Blue Hour (Participa\xc3\xa7\xc3\xa3o Especial de Ana Reis)", "Mara Lin", 200, "Blue Hour", "Mara Lin, Ana Reis", 200, 100);
  par("Blue Hour (7\" Version)", "Mara Lin", 200, "Blue Hour", "Mara Lin", 200, 75);
  par("\xeb\xb4\x84\xeb\x82\xa0 (Spring Day)", "Mara Lin", 200, "Spring Day", "Mara Lin", 200, 70);
  // De dois que servem, o que diz os mesmos nomes.
  { LmaFaixa f[2] = { { .titulo = "Blue Hour (feat. Ana Reis)", .artista = "Mara Lin, Ana Reis", .duracao = 200 }, { .titulo = "Blue Hour", .artista = "Mara Lin", .duracao = 201 } };
    if (lma_melhor("Blue Hour", "Mara Lin", 200, f, 2) != 1 || lma_melhor("Blue Hour (feat. Ana Reis)", "Mara Lin", 201, f, 2) != 0) { fprintf(stderr, "melhor: o outro\n"); errosPar++; } }
  // O que se pergunta ao addon.
  consulta("Fire ft Mila - Radio Edit", MN, "Fire Night Crew, Mila");
  consulta("Fire (feat. Mila) - Club Mix", MN, "Fire - Club Mix Night Crew, Mila");
  consulta("Big Town - 1999 ft. Ray", "Big Town", "1999 Big Town");
  consulta("Song (2012 - Remaster)", "A", "Song A");
  consulta("Red Queen - Take 2", "Queen", "Red Queen - Take 2 Queen");
  consulta("Red Queen - Spanish Version", "Queen", "Red Queen - Spanish Version Queen");
  consulta("The Mara Lin Experience - Purple Rain - Take 2", "Mara Lin", "Purple Rain - Take 2 Mara Lin");
  assert(!errosPar);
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
  assert(!lma_casar("Song", "A", 200, "Song (Remix)", "A", 200));
  assert(!lma_casar("Song", "A", 200, "Song", "A", 215));
  assert(!lma_casar("Song", "Mara", 200, "Song", "Ray", 200));
  assert(!lma_casar("Song", "", 200, "Song", "Ray", 200) && !lma_casar("Song", "Ray", 0, "Song", "Ray", 200));
  assert(!lma_casar("Love", "A", 200, "Love Me Like You Do", "A", 200));
  // Um titulo dentro do outro: so quando o que sobra e enfeite.
  assert(!lma_casar("I Want You", "A", 200, "I Want You Back", "A", 201) && !lma_casar("Interlude", "A", 60, "Interlude 2", "A", 62));
  assert(!lma_casar("We Are Never Coming Home", "A", 193, "We Are Never Coming Home (A's Version)", "A", 193));
  assert(!lma_casar("Dance the Night", "A", 200, "Dance the Night With Me", "A", 200) && !lma_casar("Song, Pt. 1", "A", 200, "Song, Pt. 2", "A", 200));
  assert(lma_casar("Blue Hour Drive Official Video", "Mara Lin", 271, "Blue Hour Drive", "Mara Lin", 270) == 67);
  assert(lma_casar("Hi", "A", 200, "Hi (Remastered 2011)", "A", 200) == 100 && lma_casar("Hi Remastered 2011", "A", 200, "Hi", "A", 200) == 70);
  assert(lma_casar("Blue Hour Drive feat. Ray", "Mara Lin", 270, "Blue Hour Drive", "Mara Lin", 270) == 75);
  assert(lma_casar("Blue Hour Drive Mara Lin", "Mara Lin", 270, "Blue Hour Drive", "Mara Lin", 270) == 70);
  // O nome do artista no titulo: a banda "Live", a musica com o nome da banda, "Red Queen" do "Queen".
  assert(lma_casar("Live - Blue Hour", "Live", 325, "Blue Hour", "Live", 325) == 100 && !lma_casar("Live - Blue Hour (Live)", "Live", 325, "Blue Hour", "Live", 325));
  assert(lma_casar("Red Queen - Remastered 2011", "Queen", 180, "Red Queen", "Queen", 180) == 100);
  assert(!lma_casar("Red Queen - Live", "Queen", 180, "Red Queen", "Queen", 180) && !lma_casar("Red Queen - Remastered 2011", "Queen", 180, "White Queen - Remastered 2011", "Queen", 180));
  assert(lma_casar("Big Town - 2015 Remaster", "Big Town", 280, "Big Town (2015 Remaster)", "Big Town", 280) == 100);
  assert(!lma_casar("Song - Part 1 - Remastered 2011", "A", 280, "Song - Part 2 - Remastered 2011", "A", 280));
  assert(lma_casar("Song (feat. Ray) (Live)", "A", 200, "Song", "A", 200) == 0 && lma_casar("Song feat. Ray (Live)", "A", 200, "Song", "A", 200) == 0);
  assert(lma_casar("The Lins - Song", "Lins", 200, "Song", "The Lins", 200) == 100 && lma_casar("Song", "A & Ray", 200, "Song", "Ray", 200) == 100);
  // O canal junta o nome ("TheNightOwlsVEVO") e os videos juntam artistas de varios jeitos.
  assert(lma_casar("The Night Owls - Blue Hour (Official Video)", "TheNightOwlsVEVO", 262, "Blue Hour", "The Night Owls", 260) == 94);
  assert(lma_casar("Earth, Fire & Rain - May (Official HD Video)", "EarthFireandRainVEVO", 215, "May", "Earth, Fire & Rain", 215) == 100);
  assert(lma_casar("Ana y Luis - Corre! (Video Oficial)", "Ana & Luis", 270, "\xc2\xa1""Corre!", "Ana & Luis", 270) == 100);
  { static const char *const J[] = { "Mara Lin y Ray Sol", "Mara Lin ft Ray Sol", "Mara Lin ft. Ray Sol", "Mara Lin vs. Ray Sol", "Mara Lin vs Ray Sol feat. Ana", "Mara Lin with Ray Sol", "Mara Lin X Ray Sol", "Mara Lin, Ray Sol" };
    for (size_t i = 0; i < sizeof J / sizeof *J; i++) {
      char t[120];
      snprintf(t, sizeof t, "%s - Blue Hour (Official Video)", J[i]);
      { int v = lma_casar(t, "Mara Lin", 200, "Blue Hour", "Mara Lin, Ray Sol", 200), q = strstr(t, "Ana") ? 75 : 100;     // a Ana nao esta do outro lado
        if (v != q) { fprintf(stderr, "%s: %d\n", t, v); assert(0); } }
      lma_consulta(t, "Mara Lin", d, sizeof d); assert(!strcmp(d, "Blue Hour Mara Lin"));
    } }
  // A frente so contem o artista: vale de um lado por vez, com um pouco menos de certeza.
  assert(lma_casar("The Mara Lin Experience - Purple Rain (Official Audio)", "Mara Lin", 171, "Purple Rain", "Mara Lin", 171) == 95);
  assert(!lma_casar("Red Queen - Single Night", "Queen", 180, "White Queen - Single Night", "Queen", 180));
  assert(!lma_casar("Red Queen - Single Version", "Queen", 180, "White Queen - Single Version", "Queen", 180) && lma_casar("Red Queen - Single Version", "Queen", 180, "Red Queen", "Queen", 180) == 100);
  // As partes de uma obra nao sao enfeite, mesmo com um enfeite entre parenteses depois.
  assert(!lma_casar("The Four Winds - Winter (Official Audio)", "A", 210, "The Four Winds - Autumn (Official Audio)", "A", 212));
  assert(lma_casar("Ana - The Four Winds - Winter (Official Audio)", "Ana", 210, "The Four Winds - Winter", "Ana", 210) == 100);
  assert(lma_casar("Big Town - Song - Part 2 (Official Video)", "Big Town", 240, "Song - Part 2", "Big Town", 240) == 100);
  assert(!lma_casar("Song - (Part 1)", "A", 200, "Song - (Part 2)", "A", 200) && lma_casar("Song - (Official Video)", "A", 200, "Song", "A", 200) == 100);
  assert(!lma_casar("Hello - With You", "A", 190, "Hello", "A", 190) && !lma_casar("Hello (With You)", "A", 190, "Hello", "A", 190) && lma_casar("Hello (with Ray Sol)", "A", 190, "Hello", "A", 190) == 75);
  // Um numero e do nome; um ano perto de um enfeite, nao.
  // The next copy asked for in an addon: the single is the same song, the version with another singer is not.
  assert(lma_casar("Blue Hour", "Mara Lin, Ray Sol", 233, "Blue Hour (Single Version)", "Mara Lin", 233) >= 60);
  assert(!lma_casar("Blue Hour", "Mara Lin, Ray Sol", 233, "Blue Hour (ANA Version)", "Mara Lin", 233) && !lma_casar("Blue Hour", "Mara Lin, Ray Sol", 233, "Blue Hour (Ray Sol Version)", "Mara Lin", 233));
  assert(!lma_casar("Interlude 2 Official Audio", "A", 60, "Interlude", "A", 61) && !lma_casar("Interlude 2 (Official Audio)", "A", 60, "Interlude", "A", 61));
  assert(lma_casar("Big Town - 1999 (2019 Remaster)", "Big Town", 379, "1999", "Big Town", 379) == 100 && lma_casar("Big Town - Audio (Official Video)", "Big Town", 200, "Audio", "Big Town", 200) == 100);
  assert(lma_casar("Big Town - 2009 Remastered Version", "Big Town", 380, "Big Town", "Big Town", 380) == 100 && lma_casar("Big Town - 1998 Digital Remaster", "Big Town", 380, "Big Town", "Big Town", 380) == 100);
  // Outra mistura da mesma gravacao: so com a duracao de perto, e a igual vem primeiro. Regravada nao vale.
  { static const char *const M[] = { "Blue Hour (Original Mix)", "Blue Hour (2019 Mix)", "Blue Hour (Mono)", "Blue Hour - Mono Version", "Blue Hour (Edit)", "Blue Hour - 2009 Stereo Mix" };
    for (size_t i = 0; i < sizeof M / sizeof *M; i++) assert(lma_casar(M[i], "A", 186, "Blue Hour", "A", 187) == 72 && !lma_casar(M[i], "A", 186, "Blue Hour", "A", 191) && lma_casar(M[i], "A", 186, M[i], "A", 191) == 85); }
  assert(!lma_casar("Blue Hour (2023 Version)", "A", 186, "Blue Hour", "A", 186) && !lma_casar("Blue Hour (Extended Mix)", "A", 186, "Blue Hour", "A", 186) && !lma_casar("Blue Hour (Mix)", "A", 186, "Blue Hour", "A", 186));
  // Nomes feitos so de sinais valem como estao escritos.
  assert(lma_casar("Burn", "\xc2\xa5$", 191, "Burn", "\xc2\xa5$", 191) == 100 && lma_casar("\xc2\xa5$ - Burn (Official Audio)", "\xc2\xa5$", 191, "Burn", "\xc2\xa5$, Ray Sol", 191) == 100);
  assert(!lma_casar("Burn", "\xc2\xa5$", 191, "Burn", "\xc2\xa3$", 191) && !lma_casar("Burn", "\xc2\xa5$", 191, "Burn", "Ray", 191));
  assert(lma_casar("\xc3\xb7", "A", 191, "\xc3\xb7", "A", 191) == 100 && !lma_casar("\xc3\xb7", "A", 191, "\xc2\xbf", "A", 191) && !lma_casar("\xc3\xb7", "A", 191, "Song", "A", 191));
  // Maiusculas e acentos fora do latim comum: cirilico, grego (sem acento em maiusculas), vietnamita, romeno, acento solto.
  assert(lma_casar("\xd0\x93\xd1\x80\xd1\x83\xd0\xbf\xd0\xbf\xd0\xb0", "A", 200, "\xd0\x93\xd0\xa0\xd0\xa3\xd0\x9f\xd0\x9f\xd0\x90", "A", 200) == 100);
  assert(lma_casar("\xd0\x81\xd0\xbb\xd0\xba\xd0\xb0", "A", 200, "\xd0\x95\xd0\x9b\xd0\x9a\xd0\x90", "A", 200) == 100);
  assert(lma_casar("\xce\x9a\xce\xb1\xce\xbb\xcf\x8c\xcf\x82", "A", 200, "\xce\x9a\xce\x91\xce\x9b\xce\x9f\xce\xa3", "A", 200) == 100);
  assert(lma_casar("N\xc6\xa1i n\xc3\xa0y", "A", 200, "N\xc6\xa0I N\xc3\x80Y", "A", 200) == 100 && lma_casar("\xe1\xba\xbf", "A", 200, "\xe1\xba\xbe", "A", 200) == 100);
  assert(lma_casar("\xc8\x98i", "A", 200, "\xc5\x9fi", "A", 200) == 100 && lma_casar("Caf\xc3\xa9", "A", 200, "Cafe\xcc\x81", "A", 200) == 100);
  assert(!lma_casar("\xd0\x90\xd0\x91", "A", 200, "\xd0\x90\xd0\x92", "A", 200) && lma_casar("Blue\xc2\xa0Hour", "A", 200, "Blue Hour", "A", 200) == 100);
  // UTF-8 cortado no fim nao le alem do texto.
  assert(!lma_casar("Song \xe1\xba", "A", 200, "Outra", "A", 200) && !lma_casar("Song \xd0", "A", 200, "Outra", "A", 200) && !lma_casar("Song \xc2", "A", 200, "Outra", "A", 200));
  assert(lma_casar("\xe5\xa4\x9c\xe3\x81\xab", "YO", 200, "\xe5\xa4\x9c\xe3\x81\xab", "YO", 200) == 100);
  assert(!lma_casar("\xe5\xa4\x9c", "YO", 200, "\xe6\x9c\x9d", "YO", 200));
  lma_consulta("Mara Lin - Blue Hour Drive (Official Video) [HD]", "Mara Lin - Topic", d, sizeof d);
  assert(!strcmp(d, "Blue Hour Drive Mara Lin"));
  lma_titulo_limpo("(Official Video)", "A", d, sizeof d); assert(d[0]);
  { LmaFaixa f[2] = {{{0},{0},{0},{0},{0},0,0,0,{0}}};
    snprintf(f[0].titulo, 200, "Song (Live)"); snprintf(f[0].artista, 100, "A"); f[0].duracao = 200;
    snprintf(f[1].titulo, 200, "Song"); snprintf(f[1].artista, 100, "A"); f[1].duracao = 202;
    assert(lma_melhor("Song", "A", 200, f, 2) == 1 && lma_melhor("Outra", "A", 200, f, 2) == -1);
    snprintf(f[0].titulo, 200, "Song (2019 Mix)"); f[1].duracao = 200;      // a mesma mistura vem primeiro
    assert(lma_melhor("Song", "A", 200, f, 2) == 1 && lma_melhor("Song - 2019 Mix", "A", 200, f, 2) == 0); }
}
// Cada etiqueta ao lado do titulo puro, com a mesma duracao: as que so enfeitam, em
// qualquer lingua, dao 100; as que dizem que a gravacao e outra, 0.
static void testar_etiquetas(void) {
  static const char *const ENFEITE[] = {
    "High Quality", "Official Audio Stream", "Official Video with Lyrics", "with Lyrics", "w/ Lyrics", "Lyrics on Screen", "Audio Only", "Only Audio",
    "Lyrics Only", "Official Animated Video", "Official Vertical Video", "Official Static Video", "Official Pseudo Video", "Official Mood Video",
    "Official Visuals", "Official Promo Video", "Official Musicvideo", "Dirty", "Uncensored Version", "Official World Premiere", "OUT NOW",
    "Fan-Made Music Video", "Unofficial Music Video", "4K Upscale", "4K Ultra HD", "CD Quality Audio", "FLAC", "Hi-Res", "24bit Audio", "320kbps",
    "Produced by Ana Reis", "Official Video Directed by Ana Reis", "Lyric Video by Ana Reis", "Title Track", "Hidden Track", "with English Subtitles",
    "Eng Subs", "Color Coded Lyrics Eng/Rom/Han", "Full Song", "Dolby Atmos", "Offical Video", "Official Lyrical Video", "Short Film",
    "Official Dance Video", "Dance Practice", "Video Musical Oficial", "Visualizador", "Canción Oficial", "Estreno", "Subtitulado en Español",
    "Letra e Tradução", "Legendado PT-BR", "Lançamento 2023", "Clipe Oficial", "Vidéo officielle", "Paroles officielles", "Version remasterisée",
    "Offizielles Musikvideo", "Offizieller Videoclip", "Mit Songtext", "Officiële Muziekvideo", "Met Tekst", "Video con testo", "Rimasterizzato 2011",
    "Oficjalny Teledysk", "Z tekstem", "Oficiální videoklip", "S textem", "Hivatalos Szöveges Video", "Versuri", "Officiell Musikvideo",
    "Officiella videon", "Offisiell musikkvideo", "Virallinen musiikkivideo", "Službeni Spot", "Zvanični video", "Uradni videospot",
    "Resmi Müzik Videosu", "Şarkı Sözleri", "Official Video Klip", "Video Lirik Resmi", "Επίσημο Βίντεο Κλιπ", "Στίχοι", "Официальный клип",
    "Премьера клипа, 2021", "Текст песни", "Офіційне відео", "Прем'єра пісні", "Официално видео", "公式ミュージックビデオ", "歌詞付き", "リリックビデオ", "공식 뮤직비디오", "가사",
    "官方MV", "官方 Music Video", "24-Bit Mastering", "1999 Digital Remaster/24-Bit Mastering", "New Remaster", "2011 New Digital Remaster",
    "Original Recording Remastered", "Remastered 2003/Rudy Van Gelder Edition", "RVG Edition", "50th Anniversary Edition", "Collector's Edition",
    "Japanese Bonus Track", "Non-Album Single", "B-Side", "Amended Album Version", "2021 Remaster by Ana Reis", "96kHz/24-bit Remaster",
    "From Studio 54", "Original 1965 Recording Remastered", "24-Bit Digitally Remastered 02" };
  static const char *const OUTRA[] = {
    "Official Live Video", "Official Video - Live", "Official Livestream", "Official Audio from the Tiny Desk Concert", "From THE FIRST TAKE",
    "From the Basement", "From the Studio", "From the Desk", "In the Studio", "Official Video in the Studio", "Official Studio Performance",
    "Studio Session Video", "Official One Take Video", "Official Vevo Performance", "Official TV Performance", "TV Version", "Official Tour Video",
    "Official Acoustic Video", "Official Piano Video", "Official Guitar Video", "Official Strings Video", "Official Choir Video",
    "With Backing Vocals", "with strings", "with piano", "Official Instrumental Video", "Karaoke Video with Lyrics", "Instrumental with Lyrics",
    "Official Karaoke Video", "Official Demo Audio", "Early Take / Remastered", "Take 5 Remastered", "Remastered Rehearsal Audio",
    "Official Remix Video", "Remixed by Ana Reis", "Official Ana Reis Edit", "Remix with Lyrics", "Official Club Video", "Official Festival Mix",
    "Dance Version", "Official Dance Mix", "Soundtrack Mix", "Promo Edit", "Sped-Up Audio", "Slowed Audio", "Bass Boosted Audio", "8 Bit Audio",
    "8-Bit Version", "Lofi Audio", "Official Cover Video", "Official Kids Video", "English Audio", "Official Spanish Video", "New Version Audio",
    "New Recording", "New Official Recording", "2012 Recording", "Newly Recorded", "Mara's Version Lyric Video", "Official Solo Version",
    "Official Duet Video", "Duet Version", "Official Home Video", "Home Version", "Official Snippet", "Official Video Teaser", "Audio Preview",
    "Making of the Video", "Video Tutorial", "Remastered Live Version", "Alternate Mix / Remastered", "Rough Mix Remastered", "Mono Alternate Take",
    "Outtake / Remastered", "Official 12\" Mix", "New Mix Remaster", "Unofficial Remix", "Fan Made Remix", "Uncensored Live", "Vertical Live Video",
    "Animated Cover", "Bonus Track Live", "Bonus Track Demo", "B-Side Remix", "Title Track Reprise", "Full Song Remix",
    "Rudy Van Gelder Alternate Take", "Original Recording Session", "Officiell Akustisk Video", "Offizielles Live Video", "Clip Officiel Remix",
    "Clipe Oficial Ao Vivo", "Lirik Karaoke", "公式ライブ", "공식 라이브", "官方现场版", "Премьера ремикса" };
  char t[200];
  for (size_t i = 0; i < sizeof ENFEITE / sizeof *ENFEITE; i++) {
    snprintf(t, sizeof t, "Mara Lin - Blue Hour (%s)", ENFEITE[i]);
    par(t, "Mara Lin", 200, "Blue Hour", "Mara Lin", 200, 100);
    consulta(t, "Mara Lin", "Blue Hour Mara Lin");
    snprintf(t, sizeof t, "Blue Hour [%s] (Live)", ENFEITE[i]);                 // e nao escondem a versao que vem junto
    par(t, "Mara Lin", 200, "Blue Hour", "Mara Lin", 200, 0);
  }
  for (size_t i = 0; i < sizeof OUTRA / sizeof *OUTRA; i++) {
    snprintf(t, sizeof t, "Mara Lin - Blue Hour (%s)", OUTRA[i]);
    par(t, "Mara Lin", 200, "Blue Hour", "Mara Lin", 200, 0);
    snprintf(t, sizeof t, "Blue Hour (%s) [Official Video]", OUTRA[i]);
    par(t, "Mara Lin", 200, "Blue Hour (Official Audio)", "Mara Lin", 200, 0);
  }
  assert(!errosPar);
}
// Quem toca: canais, nomes trocados, orquestras, duetos, listas cortadas. E os numeros.
static void testar_nomes(void) {
  static const char *const MESMO[][2] = { { "Mara Lin Official", "Mara Lin" }, { "MaraLinOfficialVEVO", "Mara Lin" }, { "MaraLinOfficial", "Mara Lin" },
    { "Mara Lin Official Channel", "Mara Lin" }, { "Mara Lin (Official)", "Mara Lin" }, { "Mara Lin Oficial", "Mara Lin" }, { "Mara Lin Music", "Mara Lin" },
    { "Mara Lin TV", "Mara Lin" }, { "DJ Mara Lin", "Mara Lin" }, { "Ma\xc3\xaetre Mara Lin", "Mara Lin" }, { "Young Mara Lin", "Mara Lin" }, { "Lin Mara", "Mara Lin" },
    { "Grupo Sol e Mar", "Sol e Mar" }, { "Ye", "Kanye West" }, { "Mara Lin & Ye", "Mara Lin, Kanye West" }, { "Tupac", "2Pac" }, { "The Chicks", "Dixie Chicks" },
    { "Berliner Philharmoniker", "Berlin Philharmonic Orchestra" }, { "Wiener Philharmoniker", "Vienna Philharmonic" }, { "Wiener Symphoniker", "Vienna Symphony" },
    { "M\xc3\xbcnchner Philharmoniker", "Munich Philharmonic" }, { "Royal Concertgebouw Orchestra", "Concertgebouworkest" },
    { "Gewandhausorchester Leipzig", "Leipzig Gewandhaus Orchestra" } };
  static const char *const DIFERENTE[][2] = { { "Ana Reis", "Ana Lin" }, { "DJ Ana", "DJ Rui" }, { "Lil Ana", "Lil Rui" }, { "Ana Official", "Rui Official" },
    { "Grupo Sol", "Grupo Mar" }, { "The Mara Lin Tribute", "Mara Lin" }, { "Mara Lin Cover Band", "Mara Lin" }, { "Ye", "Yes" }, { "The Music", "The Band" },
    { "Wiener Philharmoniker", "Wiener Symphoniker" }, { "Wiener Philharmoniker", "Berlin Philharmonic" }, { "Berliner Philharmoniker", "Philharmonia Orchestra" },
    { "City Symphony Orchestra", "City Philharmonic Orchestra" }, { "Berliner Philharmoniker & Ana Reis", "Berliner Philharmoniker & Rui Sol" },
    { "Ana Reis, Berliner Philharmoniker", "Ana Reis, Wiener Philharmoniker" } };
  static const char *const FRENTE[] = { "Glenn Lin & His Orchestra", "Glenn Lin Orchestra", "The Glenn Lin Orchestra", "Glenn Lin & His Famous Orchestra",
    "Glenn Lin y su Orquesta", "Glenn Lin et son orchestre", "Glenn Lin und sein Orchester", "Orquesta Glenn Lin" };
  static const char *const CANAL[] = { "Glenn Lin", "GlennLinVEVO", "Glenn Lin - Topic", "Glenn Lin & His Orchestra", "Glenn Lin Orchestra" };
  char t[200], d[200];
  for (size_t i = 0; i < sizeof MESMO / sizeof *MESMO; i++) par("Blue Hour", MESMO[i][0], 200, "Blue Hour", MESMO[i][1], 200, 100);
  for (size_t i = 0; i < sizeof DIFERENTE / sizeof *DIFERENTE; i++) par("Blue Hour", DIFERENTE[i][0], 200, "Blue Hour", DIFERENTE[i][1], 200, 0);
  // O canal, sem o que diz que ele e o canal. "Unofficial" e do nome.
  { static const char *const C[][2] = { { "Mara Lin - Topic", "Mara Lin" }, { "Queen Official", "Queen" }, { "QueenOfficialVEVO", "Queen" }, { "Queen (Official)", "Queen" },
      { "Mara Lin Unofficial", "Mara Lin Unofficial" }, { "Official", "Official" }, { "VEVO", "VEVO" }, { "", "" } };
    for (size_t i = 0; i < sizeof C / sizeof *C; i++) { lma_artista_limpo(C[i][0], d, sizeof d); if (strcmp(d, C[i][1])) { fprintf(stderr, "canal \"%s\": \"%s\"\n", C[i][0], d); errosPar++; } } }
  // A orquestra dele e o artista, escrita de qualquer jeito dos dois lados...
  for (size_t f = 0; f < sizeof FRENTE / sizeof *FRENTE; f++) for (size_t c = 0; c < sizeof CANAL / sizeof *CANAL; c++) for (size_t o = 0; o < sizeof CANAL / sizeof *CANAL; o++) {
    int v, w;
    snprintf(t, sizeof t, "%s - Blue Hour (Official Audio)", FRENTE[f]);
    v = lma_casar(t, CANAL[c], 216, "Blue Hour", CANAL[o], 216); w = lma_casar("Blue Hour", CANAL[o], 216, t, CANAL[c], 216);
    if (v < 95 || w < 95) { fprintf(stderr, "orquestra \"%s\" / %s e %s: %d %d\n", t, CANAL[c], CANAL[o], v, w); errosPar++; }
    v = lma_casar(t, CANAL[c], 216, "Blue Hour (Live)", CANAL[o], 216) + lma_casar(t, CANAL[c], 216, "Red Hour", CANAL[o], 216);
    if (v) { fprintf(stderr, "orquestra \"%s\" / %s: outra musica\n", t, CANAL[c]); errosPar++; }
  }
  par("Electric Sky Orchestra - Blue Hour (Official Video)", "ElectricSkyOrchestraVEVO", 200, "Blue Hour", "Electric Sky Orchestra", 200, 100);
  // ... e a dos outros, uma regravacao, menos quando o outro lado tambem a diz.
  par("Mara Lin with The City Philharmonic Orchestra - Blue Hour", "Mara Lin", 200, "Blue Hour", "Mara Lin", 200, 0);
  par("Mara Lin & The City Philharmonic Orchestra - Blue Hour", "MaraLinVEVO", 200, "Blue Hour", "Mara Lin", 200, 0);
  par("Mara Lin & The City Philharmonic Orchestra - Blue Hour", "Mara Lin", 200, "Blue Hour", "Mara Lin, The City Philharmonic Orchestra", 200, 100);
  par("Ray Sol & His Orchestra - Blue Hour", "Glenn Lin", 200, "Blue Hour", "Glenn Lin", 200, 0);
  par("Glenn Lin & His Orchestra - Blue Hour (Orchestral Version)", "Glenn Lin", 200, "Blue Hour", "Glenn Lin", 200, 0);
  // Quem canta junto. "(with lyrics)" nao e ninguem.
  par("Blue Hour (Duet with Ray Sol)", "Mara Lin", 200, "Blue Hour", "Mara Lin, Ray Sol", 200, 100);
  par("Blue Hour (Duet with Ray Sol)", "Mara Lin", 200, "Blue Hour", "Mara Lin", 200, 75);
  par("Blue Hour (Duet with Ray Sol)", "Mara Lin", 200, "Blue Hour (feat. Ana Reis)", "Mara Lin", 200, 0);
  par("Mara Lin - Blue Hour (with lyrics)", "Mara Lin", 200, "Blue Hour", "Mara Lin, Ray Sol", 200, 100);
  par("Mara Lin - Blue Hour ft. Ray Sol, Kanye West", "MaraLinVEVO", 200, "Blue Hour", "Mara Lin, Ray Sol, Ye", 200, 100);
  // Um elenco inteiro nao cabe em LmaFaixa.artista: o nome cortado no fim nao separa.
  { static const char TODOS[] = "Ana Reis, Ray Sol, Lia Mar, Teo Luz, Ivo Paz, Eva Rio, Leo Sal, Gil Cruz, Nina Flor, Hugo Vale, Zara Vento, Bia Sul";
    char corte[100];
    snprintf(corte, sizeof corte, "%s", TODOS);
    par("Blue Hour", corte, 200, "Blue Hour", TODOS, 200, 100);
    par("Blue Hour (feat. Bia Sul)", corte, 200, "Blue Hour", TODOS, 200, 100);
    par("Blue Hour", corte, 200, "Blue Hour", "Zoe Um, Zoe Dois", 200, 0); }
  // Entre dois numeros o espaco conta; a virgula dos milhares, nao.
  par("Stage 1-1", "Mara Lin", 120, "Stage 11", "Mara Lin", 120, 0);
  par("Psalm 11:9", "Mara Lin", 180, "Psalm 119", "Mara Lin", 180, 0);
  par("Chapter 1.12", "Mara Lin", 180, "Chapter 11.2", "Mara Lin", 180, 0);
  par("Symphony No. 4: 1. Allegro", "City Orchestra", 400, "Symphony No. 41: Allegro", "City Orchestra", 400, 0);
  par("10,000 Nights", "Mara Lin", 200, "10000 Nights", "Mara Lin", 200, 100);
  par("1, 2, 3", "Mara Lin", 200, "1 2 3", "Mara Lin", 200, 100);
  par("1, 2, 3", "Mara Lin", 200, "123", "Mara Lin", 200, 0);
  assert(!errosPar);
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
static void testar_links(void) {
  static char out[4][LMA_BASE_MAX];
  assert(lma_links_do_texto("https://a.test/manifest.json\nhttps://b.test/u/1/manifest.json  oi\r\nhttps://a.test/manifest.json", out, 4) == 2);
  assert(strstr(out[0], "a.test") && strstr(out[1], "b.test"));
  assert(lma_links_do_texto("nada aqui", out, 4) == 0 && lma_links_do_texto("", out, 4) == 0);
  assert(lma_links_do_texto("https://a.test https://b.test https://c.test", out, 2) == 2);
}
int main(void) {
  testar_links();
  testar_link();
  testar_texto(); testar_manifesto(); testar_busca(); testar_stream(); testar_casar(); testar_pares(); testar_etiquetas(); testar_nomes(); testar_ficha();
  printf("lmaddon: ok\n");
  return 0;
}
