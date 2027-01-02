#include "../src/liveturbo.c"
#include <assert.h>
#include <stdio.h>
/* O teste e das regras puras: a rede fica de fora. */
#include "../src/rede.h"
int ajustes_livetv_resolucao(void) { return 0; }
int ajustes_livetv_turbo(void) { return 0; }
int rede_pedir(const RedePedido *p, RedeResposta *r) { (void)p; (void)r; return 0; }
void rede_resposta_limpar(RedeResposta *r) { (void)r; }
int rede_baixar_fluxo(const char *u, int s, const char *const *c, int (*cb)(const char *, size_t, void *), void *x, long long m, int *st, long long *b) {
  (void)u; (void)s; (void)c; (void)cb; (void)x; (void)m; (void)st; (void)b; return 0; }
char *dados_ler(const char *n) { (void)n; return NULL; }
int clearkey_da_fonte(const char *u, ClearKeys *ck) { memset(ck, 0, sizeof *ck); return ck->n = strstr(u, "locked") != NULL; }
int dados_gravar(const char *n, const char *c) { (void)n; (void)c; return 1; }
static void limites_playlist(void) {
  LtSessao s = {0};
  int alvo;
  char lista[8192] = "#EXTM3U\n";
  const char *base = "https://example.invalid/list.m3u8";
  for (int i = 0; i < LT_SEGS; i++)
    snprintf(lista + strlen(lista), sizeof lista - strlen(lista), "#EXTINF:4,\n%d.ts\n", i);
  assert(midia(&s, lista, base, &alvo) > 0);
  assert(s.nSegs == LT_SEGS && s.segs[0]->id == 1);
  strcat(lista, "#EXTINF:4,\nextra.ts\n");
  assert(midia(&s, lista, base, &alvo) == -1);
  assert(s.segs[0]->id == 1);

  // A janela encolhe e mantém os oito primeiros segmentos.
  strcpy(lista, "#EXTM3U\n");
  for (int i = 0; i < 8; i++)
    snprintf(lista + strlen(lista), sizeof lista - strlen(lista),
             "#EXT-X-MAP:URI=\"init%d.mp4\"\n#EXTINF:4,\n%d.ts\n", i, i);
  assert(midia(&s, lista, base, &alvo) == 0);
  assert(temSeg(&s, "https://example.invalid/0.ts") >= 0);
  assert(midia(&s, lista, base, &alvo) == 0);
  assert(s.nChaves == 8 && strstr(s.txt, "/k0-0\""));
  strcat(lista, "#EXT-X-MAP:URI=\"extra.mp4\"\n#EXTINF:4,\nextra.ts\n");
  assert(midia(&s, lista, base, &alvo) == -1);
  assert(!strcmp(s.chaves[0], "https://example.invalid/init0.mp4"));
  while (s.nSegs) segSoltar(s.segs[--s.nSegs]);
  free(s.txt);
}

// Legacy+: what never goes through the local address, and what the provider never sees.
static void direto(void) {
  const char *hls = "https://example.invalid/live/1.m3u8", *preso = "https://example.invalid/locked/1.m3u8";
  char b[96], longo[700];
  liveturbo_definir_cabecalhos("User-Agent: VLC\r\nX-Nuvio-Ao-Vivo: 1\nReferer: http://a.b/\n");
  assert(!strcmp(cabsProx, "User-Agent: VLC\nReferer: http://a.b/") && !cabsNaoCabem);
  // The keys of a locked channel are filed under its own address: the player opens that one.
  assert(liveturbo_resolver(preso, b, sizeof b) == preso && !atual);
  assert(liveturbo_resolver(hls, b, sizeof b) == b && !strncmp(b, "http://127.0.0.1:", 17) && atual);
  // The next channel ends the session: the local address is worth nothing after that.
  assert(liveturbo_resolver(preso, b, sizeof b) == preso && !atual);
  // A cookie that does not fit is never cut in half: that channel opens directly.
  memset(longo, 'a', sizeof longo); memcpy(longo, "Cookie: ", 8); longo[sizeof longo - 1] = 0;
  liveturbo_definir_cabecalhos(longo);
  assert(cabsNaoCabem && liveturbo_resolver(hls, b, sizeof b) == hls && !atual);
  liveturbo_definir_cabecalhos("");
  assert(!cabsNaoCabem && !cabsProx[0]);
}
// A master with a real choice of quality goes to a player that chooses by itself.
static void mestres(void) {
  const char *tres = "#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH=800000,RESOLUTION=640x360\na.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=3000000,RESOLUTION=1280x720\nb.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=6000000,RESOLUTION=1920x1080\nc.m3u8\n";
  const char *uma = "#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH=6000000,RESOLUTION=1920x1080\nchunks.m3u8\n";
  const char *espelho = "#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH=6000000,RESOLUTION=1920x1080\na.m3u8\n"
    "#EXT-X-STREAM-INF:BANDWIDTH=6100000,RESOLUTION=1920x1080\nb.m3u8\n";
  const char *semAltura = "#EXTM3U\n#EXT-X-STREAM-INF:BANDWIDTH=6000000\na.m3u8\n#EXT-X-STREAM-INF:BANDWIDTH=900000\nb.m3u8\n";
  char u[NV_MEDIA_URL_MAX];
  assert(qualidades(tres) == 3 && qualidades(uma) == 1 && qualidades(espelho) == 1 && qualidades(semAltura) == 2);
  assert(mestreDireto(tres, 1) && mestreDireto(semAltura, 1) && !mestreDireto(uma, 1) && !mestreDireto(espelho, 1));
  assert(!mestreDireto(tres, 0));                          // LG, Samsung: chosen here, as before
  assert(mestre(tres, "https://example.invalid/x/m.m3u8", u, sizeof u) && !strcmp(u, "https://example.invalid/x/c.m3u8"));
}

// Legacy+: a server that signs every address again at each reading is not sending new segments.
static void assinados(void) {
  LtSessao s = {0}; int alvo; char l[4096]; unsigned id3;
  const char *base = "https://example.invalid/a/list.m3u8";
  s.seqLista = -1;
  for (int volta = 0; volta < 5; volta++) {
    snprintf(l, sizeof l, "#EXTM3U\n#EXT-X-MEDIA-SEQUENCE:%d\n", 40 + volta);
    for (int i = 0; i < 6; i++)
      snprintf(l + strlen(l), sizeof l - strlen(l), "#EXTINF:10.0,\n/r/tok%d%d/live_%d.ts?sig=%d\n", volta, i, 40 + volta + i, volta * 100 + i);
    int novos = midia(&s, l, base, &alvo);
    if (volta) assert(novos == 1);                         // one new segment a turn, not six
    assert(s.proxId == (unsigned)(6 + volta));
    // the address kept is the fresh one
    assert(strstr(s.segs[s.nSegs - 1]->url, volta == 0 ? "sig=5" : volta == 1 ? "sig=105" : volta == 2 ? "sig=205" : volta == 3 ? "sig=305" : "sig=405"));
    for (int i = 0; i < s.nSegs; i++) if (s.segs[i]->pego == 0) { s.segs[i]->pego = 1; s.segs[i]->fim = 1; }
  }
  // Refused, then listed again with a new address: asked for again. One that came stays as it is.
  s.segs[s.nSegs - 1]->erro = 1; id3 = s.segs[s.nSegs - 1]->id;
  for (char *p = l; (p = strstr(p, "sig=4")); p += 5) p[4] = '9';
  assert(midia(&s, l, base, &alvo) == 0);
  assert(s.segs[s.nSegs - 1]->id == id3 && !s.segs[s.nSegs - 1]->pego && !s.segs[s.nSegs - 1]->erro && s.segs[s.nSegs - 2]->pego);
  // The channel started over: the same small numbers are other pictures.
  snprintf(l, sizeof l, "#EXTM3U\n#EXT-X-MEDIA-SEQUENCE:1\n#EXTINF:10.0,\n/z/x1.ts\n#EXTINF:10.0,\n/z/x2.ts\n");
  assert(midia(&s, l, base, &alvo) == 2);
  while (s.nSegs) { s.segs[s.nSegs - 1]->refs = 1; segSoltar(s.segs[--s.nSegs]); }
  free(s.txt);
}

int main(void) {
  limites_playlist();
  assinados();
  direto();
  mestres();
  // O limite e da conta: canais dela dividem a chave, outra conta no mesmo servidor nao.
  assert(liveturbo_chave("http://a.b:80/live/u/s/1.m3u8") == liveturbo_chave("http://a.b:80/live/u/s/2.m3u8?x=1"));
  assert(liveturbo_chave("http://a.b:80/u/s/1.m3u8") != liveturbo_chave("http://a.b:80/v/s/1.m3u8"));
  assert(liveturbo_chave("http://a.b/globo/index.m3u8") == liveturbo_chave("http://a.b/sbt/index.m3u8"));
  assert(liveturbo_chave("http://a.b/x.m3u8") != liveturbo_chave("http://c.d/x.m3u8") && !liveturbo_chave(NULL));
  assert(!liveturbo_disponivel());                        // nas TVs, so com o ajuste ligado
  assert(liveturbo_paralelos_regra(3, 5, 90, 0) == 4);    // apertado: soma uma conexao
  assert(liveturbo_paralelos_regra(5, 5, 90, 0) == 5);    // nunca passa do teto
  assert(liveturbo_paralelos_regra(3, 5, 250, 0) == 3);   // com folga, nao pede mais
  assert(liveturbo_paralelos_regra(3, 5, 0, 3) == 2);     // tres recusas: menos uma
  assert(liveturbo_paralelos_regra(1, 5, 0, 9) == 1);     // nunca zero
  assert(liveturbo_esconder_regra(10, 2) == 2);
  assert(liveturbo_esconder_regra(4, 2) == 1);            // o player precisa de 3
  assert(liveturbo_esconder_regra(3, 2) == 0 && liveturbo_esconder_regra(1, 2) == 0);
  puts("liveturbo: ok");
  return 0;
}
