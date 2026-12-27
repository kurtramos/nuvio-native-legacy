// tests/lmpag.sh: the pages of LegacyMusic's third look. Without arguments it reads the small
// answers below, in the shape YouTube Music sends; with "file id" it shows a real one.
#include "lmpag.h"
#include "rede.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static int falhas;
int lmk_tipo_nome(const char *s) { return strstr(s, "_OMV") ? 2 : 1; }
void lmk_saber(const char *id, int t) { (void)id; (void)t; }
#define CHECA(x) do { if (!(x)) { printf("FAILED line %d: %s\n", __LINE__, #x); falhas++; } } while (0)
char *rede_postar_st(const char *u, int s, const char *const *c, const char *b, int *st) { (void)u; (void)s; (void)c; (void)b; *st = 0; return NULL; }
void legacytube_acao_pais(const char *a, int m, char *d, size_t n) { (void)m; snprintf(d, n, "%s@PH", a); }

#define RUN(t) "{\"runs\":[{\"text\":\"" t "\"}]}"
#define LINK(t, id) "{\"text\":\"" t "\",\"navigationEndpoint\":{\"browseEndpoint\":{\"browseId\":\"" id "\"}}}"
#define COL(t) "{\"musicResponsiveListItemFlexColumnRenderer\":{\"text\":" t "}}"
#define FOTO "\"thumbnail\":{\"musicThumbnailRenderer\":{\"thumbnail\":{\"thumbnails\":[{\"url\":\"https://x/s\"},{\"url\":\"https://x/g\"}]}}}"
#define VID(id) "\"overlay\":{\"watchEndpoint\":{\"videoId\":\"" id "\"}}"
#define FX(m) "{\"musicResponsiveListItemRenderer\":{" m "}}"
#define SEP "{\"text\":\" \xE2\x80\xA2 \"}"
static const char BUSCA[] = "{\"contents\":[" FX(FOTO "," VID("vid1") ",\"flexColumns\":[" COL(RUN("Say \\\"hi\\\"")) ","
  COL("{\"runs\":[" LINK("Ana", "UC1") ",{\"text\":\" & \"}," LINK("Bea", "UC2") "," SEP "," LINK("Night", "MPREb_1") "," SEP ",{\"text\":\"1:03:31\"}]}") "," COL(RUN("2B plays")) "]")
  "," FX(FOTO ",\"flexColumns\":[" COL(RUN("no video")) "]") "]}";
static const char DISCO[] = "{\"a\":{\"musicResponsiveHeaderRenderer\":{" FOTO ",\"buttons\":[{\"title\":" RUN("Save this for later") "}],\"title\":" RUN("Night") ",\"subtitle\":{\"runs\":[{\"text\":\"EP\"}," SEP ",{\"text\":\"2024\"}]},"
  "\"straplineTextOne\":{\"runs\":[" LINK("Ana", "UC1") "]}}},\"b\":{\"musicShelfRenderer\":{\"contents\":["
  FX(VID("v1") ",\"flexColumns\":[" COL(RUN("One")) "," COL("{}") "],\"fixedColumns\":[{\"musicResponsiveListItemFixedColumnRenderer\":{\"text\":" RUN("2:05") "}}]") ","
  FX(VID("v2") ",\"flexColumns\":[" COL(RUN("Two")) "," COL("{\"runs\":[" LINK("Bea", "UC2") "]}") "],\"fixedColumns\":[{\"musicResponsiveListItemFixedColumnRenderer\":{\"text\":" RUN("3:00") "}}]") "]}}}";
#define CART(t, s, id) "{\"musicTwoRowItemRenderer\":{\"title\":{\"runs\":[" LINK(t, id) "]},\"subtitle\":{\"runs\":[" s "]}}}"
static const char ARTISTA[] = "{\"h\":{\"musicImmersiveHeaderRenderer\":{\"title\":" RUN("Ana") "," FOTO ",\"monthlyListenerCount\":" RUN("495M monthly audience") "}},"
  "\"c\":[{\"musicShelfRenderer\":{\"contents\":[" FX(VID("v1") ",\"flexColumns\":[" COL(RUN("One")) "," COL(RUN("3B plays")) "]") "],\"bottomEndpoint\":{\"browseEndpoint\":{\"browseId\":\"VLtop\"}}}},"
  "{\"musicCarouselShelfRenderer\":{\"header\":{\"title\":" RUN("Videos") "},\"contents\":[" CART("Clip", "{\"text\":\"x\"}", "MPREb_9") "]}},"
  "{\"musicCarouselShelfRenderer\":{\"header\":{\"musicCarouselShelfBasicHeaderRenderer\":{\"title\":" RUN("Albums") ",\"more\":{\"browseEndpoint\":{\"browseId\":\"MPADUC1\",\"params\":\"pp%3D\"}}}},\"contents\":[" CART("Night", "{\"text\":\"2024\"}", "MPREb_1") "]}},"
  "{\"musicCarouselShelfRenderer\":{\"header\":{\"title\":" RUN("Singles & EPs") "},\"contents\":[" CART("Song", "{\"text\":\"Single\"}," SEP ",{\"text\":\"2025\"}", "MPREb_2") "]}},"
  "{\"musicCarouselShelfRenderer\":{\"header\":{\"musicCarouselShelfBasicHeaderRenderer\":{\"title\":" RUN("Fans might also like") "}},\"contents\":[" CART("Bea", "{\"text\":\"1M monthly audience\"}", "UC2") "]}}]}";

static void mostrar(const LmpPagina *p) {
  printf("%c '%s' '%s' %s %d ouv=%s min=%ld maisFx=%s\n  %s\n", p->tipo, p->nome, p->quem, p->quemId, p->ano, p->ouvintes, lmp_duracao(p) / 60, p->maisFx, p->foto);
  for (int i = 0; i < p->nFx; i++) if (i < 3 || i == p->nFx - 1) { const LmpFaixa *f = &p->fx[i]; printf("  %d %s '%s' - '%s' (%s) %lds alb '%s' %s capa %.40s\n", i, f->it.id, f->it.titulo, f->it.canal, f->artId, f->it.duracao, f->alb, f->albId, f->it.capa); }
  for (int q = 0; q < LMP_FILEIRAS; q++) for (int i = 0; i < p->nCt[q]; i++) if (i < 2 || i == p->nCt[q] - 1) { const LmpCartao *c = &p->ct[q][i]; printf("  row %d/%d %c '%s' '%s' %d %s %.40s | %s\n", q, i, c->tipo, c->tit, c->quem, c->ano, c->id, c->capa, p->mais[q]); }
}
int main(int argc, char **argv) {
  LmpPagina p;
  char m[16], c[900];
  if (argc == 3) {
    FILE *f = fopen(argv[1], "rb");
    char *b = calloc(1, 4u << 20);
    if (!f || !b) return 2;
    b[fread(b, 1, (4u << 20) - 1, f)] = 0; fclose(f);
    if (lmp_ler(b, argv[2], &p)) mostrar(&p); else printf("nothing\n");
    free(b); lmp_liberar(&p);
    return 0;
  }
  CHECA(lmp_ler(BUSCA, "?s:x", &p));
  CHECA(p.nFx == 1 && !strcmp(p.fx[0].it.titulo, "Say \"hi\"") && !strcmp(p.fx[0].it.canal, "Ana & Bea") && p.fx[0].it.duracao == 3811);
  CHECA(p.nFx == 1 && !strcmp(p.fx[0].alb, "Night") && !strcmp(p.fx[0].albId, "MPREb_1") && !strcmp(p.fx[0].artId, "UC1") && !strcmp(p.fx[0].it.capa, "https://x/g"));
  lmp_liberar(&p);
  CHECA(lmp_ler(DISCO, "MPREb_1", &p));
  CHECA(p.tipo == 'e' && p.ano == 2024 && !strcmp(p.nome, "Night") && !strcmp(p.quem, "Ana") && !strcmp(p.quemId, "UC1") && p.nFx == 2 && lmp_duracao(&p) == 305);
  CHECA(p.nFx == 2 && !strcmp(p.fx[0].it.canal, "Ana") && !strcmp(p.fx[1].it.canal, "Bea") && !strcmp(p.fx[1].artId, "UC2") && !strcmp(p.fx[0].it.capa, "https://x/g") && !strcmp(p.fx[0].alb, "Night"));
  lmp_liberar(&p);
  CHECA(lmp_ler(ARTISTA, "UC1", &p));
  CHECA(p.tipo == 'a' && !strcmp(p.nome, "Ana") && !strcmp(p.ouvintes, "495M") && !strcmp(p.maisFx, "VLtop") && p.nFx == 1 && !strcmp(p.fx[0].it.canal, "Ana"));
  CHECA(p.nCt[0] == 1 && p.nCt[1] == 1 && p.nCt[2] == 1 && p.ct[0][0].ano == 2024 && p.ct[1][0].tipo == 's' && p.ct[2][0].tipo == 'a' && !p.ct[2][0].quem[0]);
  CHECA(!strcmp(p.mais[0], "MPADUC1\tpp%3D") && !strcmp(p.ct[1][0].quem, "Ana"));
  lmp_liberar(&p);
  CHECA(!lmp_ler("{\"error\":{}}", "UC1", &p) && !lmp_ler("", "UC1", &p) && !lmp_ler("{\"musicShelfRenderer\":{\"contents\":[{\"musicResponsiveListItemRenderer\":{", "MPREb_1", &p));
  CHECA(lmp_corpo("?a:say \"x\"", "PH", m, sizeof m, c, sizeof c) && !strcmp(m, "search") && strstr(c, "\"query\":\"say \\\"x\\\"\"") && strstr(c, "\"gl\":\"PH\""));
  CHECA(lmp_corpo("MPADUC1\tpp%3D", "", m, sizeof m, c, sizeof c) && !strcmp(m, "browse") && strstr(c, "\"browseId\":\"MPADUC1\",\"params\":\"pp%3D\"") && strstr(c, "\"gl\":\"US\""));
  CHECA(lmp_corpo("novos", "PH", m, sizeof m, c, sizeof c) && strstr(c, "FEmusic_new_releases_albums"));
  printf(falhas ? "%d failure(s)\n" : "lmpag: ok\n", falhas);
  return falhas != 0;
}
