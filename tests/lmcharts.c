// tests/lmcharts.sh. With "source file" it shows how a real answer is read (0 Apple, 1 Spotify,
// 2 YouTube Music, 3 Deezer; 9 the charts page of YouTube Music).
#include "lmcharts.h"
#include "rede.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static int falhas;
int lmk_tipo_nome(const char *s) { return strstr(s, "_OMV") ? 2 : 1; }
void lmk_saber(const char *id, int t) { (void)id; (void)t; }
#define CHECA(x) do { if (!(x)) { printf("FAILED line %d: %s\n", __LINE__, #x); falhas++; } } while (0)
#define SEP "\xE2\x80\xA2"
static const char APPLE[] = "{\"feed\":{\"title\":\"Top Songs\",\"results\":[{\"artistName\":\"SHEAN\",\"id\":\"1\",\"genres\":[{\"name\":\"Pop\"}],\"name\":\"Ako ang bagyo\",\"artworkUrl100\":\"https://is1-ssl.mzstatic.com/a/100x100bb.jpg\"},"
  "{\"artistName\":\"Gdee\",\"name\":\"Alice\",\"artworkUrl100\":\"https://x/100x100bb.jpg\"},{\"artistName\":\"Uncle Dags\",\"name\":\"Weng Weng (feat. Gaspari)\"}]}}";
static const char APPLE2[] = "{\"feed\":{\"results\":[{\"artistName\":\"Gdee\",\"name\":\"Alice\"},{\"artistName\":\"New One\",\"name\":\"Fresh\"},{\"artistName\":\"SHEAN\",\"name\":\"Ako ang bagyo\"}]}}";
#define TR(p, m, a, t, d) "<tr><td class=\"np\">" p "</td>\n<td class=\"np\">" m "</td>\n<td class=\"text mp\"><div><a href=\"../artist/x.html\">" a "</a> - <a href=\"../track/y.html\">" t "</div></td>\n<td>" d "</td>\n<td>1</td></tr>\n"
static const char SPOT[] = "<table><thead><tr><th>Pos</th></tr></thead><tbody>\n" TR("1", "=", "GDEE", "Alice</a>", "37") TR("2", "<span class=\"g\">+4</span>", "Simon &amp; Me", "It&#39;s - a</a> (w/ <a href=\"z\">Fern.</a>)", "12") TR("3", "-2", "SHEAN", "ako ang bagyo</a>", "78") TR("4", "NEW", "X", "Y</a>", "1") "</tbody></table><tr><td>not a line</td></tr>";
static const char DEEZER[] = "{\"data\":[{\"id\":1,\"title\":\"All I Want\",\"duration\":241,\"artist\":{\"id\":2,\"name\":\"Mariah\"},\"album\":{\"id\":3,\"title\":\"Merry\",\"cover_big\":\"https://cdn-images.dzcdn.net/images/cover/a/500x500-000000-80-0-0.jpg\"},\"type\":\"track\"}],\"total\":1}";
#define CART(t, id) "{\"musicTwoRowItemRenderer\":{\"thumb\":{\"browseId\":\"UCx\"},\"title\":{\"runs\":[{\"text\":\"" t "\",\"navigationEndpoint\":{\"browseEndpoint\":{\"browseId\":\"" id "\"}}}]}}}"
static const char YT[] = "{\"c\":[" CART("Top 100 Music Videos Philippines", "VLtop") "," CART("Daily Top Music Videos - Philippines", "VLday") "," CART("Trending 20 Philippines", "VLtrend") "," CART("Top 50 Jazz", "VLjazz") "]}";
#define RUN(t) "{\"runs\":[{\"text\":\"" t "\"}]}"
#define COL(t) "{\"musicResponsiveListItemFlexColumnRenderer\":{\"text\":" t "}}"
#define FX(id, t, a) "{\"musicResponsiveListItemRenderer\":{\"overlay\":{\"watchEndpoint\":{\"videoId\":\"" id "\"}},\"flexColumns\":[" COL(RUN(t)) "," COL("{\"runs\":[{\"text\":\"" a "\",\"navigationEndpoint\":{\"browseEndpoint\":{\"browseId\":\"UC1\"}}},{\"text\":\" " SEP " \"},{\"text\":\"3:05\"}]}") "]}}"

// The world outside: files in memory, answers by address.
static struct { char n[64], *t; } arq[40]; static int nArq, pedidos, postados, cair;
char *dados_ler(const char *n) { for (int i = 0; i < nArq; i++) if (!strcmp(arq[i].n, n)) return strdup(arq[i].t); return NULL; }
int dados_gravar_leve(const char *n, const char *t) { int i = 0; for (; i < nArq && strcmp(arq[i].n, n); i++) { } if (i == nArq) { snprintf(arq[nArq].n, 64, "%s", n); nArq++; } else free(arq[i].t); arq[i].t = strdup(t); return 1; }
char *rede_baixar_st(const char *u, int s, const char *const *c, int *st) {
  (void)s; (void)c; __atomic_add_fetch(&pedidos, 1, __ATOMIC_SEQ_CST);
  *st = 200;
  if (cair) { *st = 0; return NULL; }
  if (strstr(u, "apple") && strstr(u, "/ph/")) return strdup(APPLE);
  if (strstr(u, "kworb") && strstr(u, "/ph_")) return strdup(SPOT);
  if (strstr(u, "kworb") && strstr(u, "/global_")) return strdup(SPOT);
  if (strstr(u, "deezer")) return strdup(DEEZER);
  *st = 404; return strdup("no");
}
char *rede_postar_st(const char *u, int s, const char *const *c, const char *b, int *st) {
  (void)s; (void)c; __atomic_add_fetch(&postados, 1, __ATOMIC_SEQ_CST);
  *st = 200;
  if (cair) { *st = 0; return NULL; }
  if (strstr(u, "search")) return strdup(strstr(b, "alice") ? "{\"c\":[" FX("vKar", "Alice (Karaoke)", "Gdee") "," FX("vOther", "Alice", "Tom") "," FX("vAlice", "Alice", "GDEE") "]}" : "{\"c\":[" FX("vNo", "Something else", "Nobody") "]}");
  if (strstr(b, "FEmusic_charts")) return strdup(YT);
  *st = 500; return NULL;
}
void legacytube_acao_pais(const char *a, int m, char *d, size_t n) { (void)m; snprintf(d, n, "%s@PH", a); }
static const LmcLista *espera(int fonte, int tipo, const char *p) { for (int i = 0; i < 300; i++) { const LmcLista *l = lmc_ver(fonte, tipo, p); if (l) return l; if (lmc_estado(fonte, tipo, p) == LT_ERRO) return NULL; usleep(5000); lmc_passo(); } return NULL; }

int main(int argc, char **argv) {
  LmcLista a, b, c;
  if (argc == 3) {
    FILE *f = fopen(argv[2], "rb"); char *t = calloc(1, 8 << 20); if (!f || !t) return 2;
    if (!fread(t, 1, (8 << 20) - 1, f)) return 2;
    if (atoi(argv[1]) == 9) { char id[64]; printf("%d %s\n", lmc_yt_lista(t, id, sizeof id), id); return 0; }
    printf("%d lines\n", lmc_ler(atoi(argv[1]), LMC_MUSICAS, t, &a));
    for (int i = 0; i < a.n; i++) if (i < 8 || i > a.n - 3) printf("%2d  %s | %s | mud %d dias %d novo %d | %.50s\n", i + 1, a.fx[i].it.titulo, a.fx[i].it.canal, a.lg[i].mud, a.lg[i].dias, a.lg[i].novo, a.fx[i].it.capa);
    return 0;
  }
  // each source
  CHECA(lmc_ler(LMC_APPLE, LMC_MUSICAS, APPLE, &a) == 3);
  CHECA(!strcmp(a.fx[0].it.titulo, "Ako ang bagyo") && !strcmp(a.fx[0].it.canal, "SHEAN") && strstr(a.fx[0].it.capa, "mzstatic") && a.lg[0].mud == LMC_SEM && !a.fx[0].it.id[0]);
  CHECA(lmc_ler(LMC_DEEZER, LMC_MUSICAS, DEEZER, &b) == 1 && !strcmp(b.fx[0].it.titulo, "All I Want") && !strcmp(b.fx[0].it.canal, "Mariah") && b.fx[0].it.duracao == 241 && strstr(b.fx[0].it.capa, "500x500")); lmc_liberar(&b);
  CHECA(lmc_ler(LMC_SPOTIFY, LMC_MUSICAS, SPOT, &b) == 4);
  CHECA(b.lg[0].mud == 0 && b.lg[0].dias == 37 && b.lg[1].mud == 4 && b.lg[2].mud == -2 && b.lg[3].novo && !b.lg[2].novo);
  CHECA(!strcmp(b.fx[1].it.titulo, "It's - a (w/ Fern.)") && !strcmp(b.fx[1].it.canal, "Simon & Me") && !strcmp(b.fx[0].it.titulo, "Alice")); lmc_liberar(&b);
  CHECA(lmc_ler(LMC_APPLE, LMC_MUSICAS, "<html>403</html>", &b) == 0); lmc_liberar(&b);
  CHECA(lmc_ler(LMC_SPOTIFY, LMC_MUSICAS, "<tbody><tr><td>1</td><td>", &b) == 0); lmc_liberar(&b);
  { char id[64]; CHECA(lmc_yt_lista(YT, id, sizeof id) && !strcmp(id, "VLtrend")); CHECA(!lmc_yt_lista("{\"x\":1}", id, sizeof id) && !id[0]); }
  // yesterday and today
  a.dia = 100; a.em = 1000;
  CHECA(lmc_ler(LMC_APPLE, LMC_MUSICAS, APPLE2, &b) == 3); b.dia = 101; b.em = 2000;
  lmc_comparar(&b, &a);
  CHECA(b.lg[0].mud == 1 && !b.lg[0].novo && b.lg[1].novo && b.lg[2].mud == -2 && b.baseDia == 100);
  { char *t = lmc_texto(&b); LmcLista d;
    memset(&d, 0, sizeof d); CHECA(t && lmc_do_texto(t, &d) == 3 && d.nBase == 3 && d.em == 2000 && d.dia == 101 && d.baseDia == 100 && d.lg[2].mud == -2 && d.lg[1].novo && !strcmp(d.fx[0].it.titulo, "Alice"));
    CHECA(lmc_ler(LMC_APPLE, LMC_MUSICAS, APPLE, &c) == 3); c.dia = 101; lmc_comparar(&c, &d);   // again on the same day: still against yesterday
    CHECA(c.lg[0].mud == 0 && !c.lg[0].novo && c.lg[1].mud == 0 && c.baseDia == 100);
    free(t); lmc_liberar(&d); lmc_liberar(&c); }
  { LmcLista d; memset(&d, 0, sizeof d); CHECA(!lmc_do_texto("garbage", &d) && !lmc_do_texto("1\t5", &d)); lmc_liberar(&d); }
  lmc_liberar(&a); lmc_liberar(&b);
  // the same song under other names
  CHECA(lmc_mesma("Alice", "Gdee", "ALICE", "GDEE"));
  CHECA(lmc_mesma("Weng Weng (feat. Gaspari)", "Uncle Dags", "Weng Weng (w/ Gaspari)", "Uncle Dags"));
  CHECA(lmc_mesma("Uncle Dags - Weng Weng (Official Video)", "Some channel", "Weng Weng (w/ Gaspari)", "Uncle Dags"));
  CHECA(lmc_mesma("D\xC3\xA9j\xC3\xA0 vu", "Beyonc\xC3\xA9", "Deja Vu", "BEYONC\xC3\x89, JAY-Z"));
  CHECA(lmc_mesma("Don\xE2\x80\x99t", "A", "Don't", "A"));
  CHECA(!lmc_mesma("Alice", "Gdee", "Alice", "Tom Waits") && !lmc_mesma("Alice (Remix)", "Gdee", "Alice", "Gdee") && !lmc_mesma("", "", "", ""));
  CHECA(!lmc_mesma("\xE6\x84\x9B", "A", "\xE5\xA4\xA2", "A") && lmc_mesma("\xE6\x84\x9B", "A", "\xE6\x84\x9B", "A"));
  // which list exists
  CHECA(lmc_existe(LMC_APPLE, LMC_ALBUNS, "PH") && !lmc_existe(LMC_APPLE, LMC_MUSICAS, LMC_MUNDO) && !lmc_existe(LMC_SPOTIFY, LMC_ALBUNS, "PH") && lmc_existe(LMC_DEEZER, LMC_MUSICAS, LMC_MUNDO) && !lmc_existe(LMC_DEEZER, LMC_MUSICAS, "IN") && !lmc_existe(LMC_APPLE, LMC_MUSICAS, ""));
  // the whole way: asked for once, kept, the songs found
  { const LmcLista *l = espera(LMC_APPLE, LMC_MUSICAS, "PH"), *s;
    LmpFaixa f; LmcOnde w[4]; int r = 0, p0 = pedidos, e, n;
    CHECA(l && l->n == 3 && !strcmp(l->pais, "PH"));
    for (int i = 0; i < 20; i++) { lmc_ver(LMC_APPLE, LMC_MUSICAS, "PH"); lmc_passo(); }
    CHECA(pedidos == p0);
    l = lmc_ver(LMC_APPLE, LMC_MUSICAS, "PH");
    for (int i = 0; l && i < 300 && !(r = lmc_par(&l->fx[1], &f)); i++) { usleep(5000); lmc_passo(); l = lmc_ver(LMC_APPLE, LMC_MUSICAS, "PH"); }
    CHECA(r == 1 && !strcmp(f.it.id, "vAlice") && !strcmp(f.it.titulo, "Alice") && f.it.duracao == 185);   // not the karaoke, not Tom's
    lmc_passo(); l = lmc_ver(LMC_APPLE, LMC_MUSICAS, "PH"); CHECA(l && !strcmp(l->fx[1].it.id, "vAlice"));
    r = 0; for (int i = 0; l && i < 300 && !(r = lmc_par(&l->fx[0], &f)); i++) { usleep(5000); lmc_passo(); }
    CHECA(r == -1);
    n = postados; CHECA(lmc_par(&l->fx[0], &f) == -1 && postados == n);   // not asked again at once
    s = espera(LMC_SPOTIFY, LMC_MUSICAS, "PH");
    CHECA(s && s->n == 4 && !strcmp(s->fx[0].it.id, "vAlice") && strstr(s->fx[2].it.capa, "mzstatic"));   // the song and the picture came from the other list
    n = lmc_onde("Ako ang bagyo", "SHEAN", w, 4); CHECA(n == 2 && w[0].pos == 1 && w[0].fonte == LMC_APPLE && w[1].pos == 3 && w[1].dias == 78);
    n = lmc_onde("Ako ang bagyo", "SHEAN", w, 1); CHECA(n == 1 && w[0].pos == 1);
    CHECA(lmc_onde("Nothing", "Nobody", w, 4) == 0);
    CHECA(espera(LMC_APPLE, LMC_MUSICAS, "JP") == NULL && lmc_estado(LMC_APPLE, LMC_MUSICAS, "JP") == LT_ERRO);
    for (int i = 0; i < 300 && !lmc_melhor(LMC_APPLE, "JP", &e); i++) { usleep(5000); lmc_passo(); }
    CHECA(lmc_melhor(LMC_APPLE, "JP", &e) && e == LT_PRONTO && lmc_melhor(LMC_APPLE, "JP", &e)->fonte == LMC_DEEZER);   // Apple and Spotify had none
    for (int i = 0; i < 300 && !lmc_melhor(LMC_APPLE, LMC_MUNDO, &e); i++) { usleep(5000); lmc_passo(); }
    CHECA(lmc_melhor(LMC_APPLE, LMC_MUNDO, &e) && lmc_melhor(LMC_APPLE, LMC_MUNDO, &e)->fonte == LMC_SPOTIFY);
    // more countries than places: the first ones come back from the device, without a network
    for (int i = 0; i < lmc_paises(); i++) { lmc_ver(LMC_DEEZER, LMC_MUSICAS, lmc_pais_cod(i)); usleep(3000); lmc_passo(); }
    for (int i = 0; i < 60; i++) { usleep(3000); lmc_passo(); }
    cair = 1; lmc_passo(); lmc_passo();
    l = lmc_ver(LMC_APPLE, LMC_MUSICAS, "PH"); CHECA(l && l->n == 3 && !strcmp(l->fx[1].it.id, "vAlice"));
  }
  if (!falhas) printf("lmcharts: ok\n");
  return falhas != 0;
}
