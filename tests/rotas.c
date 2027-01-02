// Road maps engine: the ready lists, progress, orders, skips, own maps, the text file.
#include "rotas.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static char vistos[40][48]; static int nV;
static unsigned long long epB[ROTA_TEMPS + 1]; static char epId[48];
static struct { char id[48]; int t, e, pct, falta; } pt;
static int titulo(const char *id, char tipo) { (void)tipo; for (int i = 0; i < nV; i++) if (!strcmp(vistos[i], id)) return 1; return 0; }
static void eps(const char *id, const RotaParada *p, unsigned long long b[ROTA_TEMPS + 1]) { (void)p; if (!strcmp(id, epId)) memcpy(b, epB, sizeof epB); }
static int ponto(const char *id, char tipo, int temp, int *t, int *e, int *pct, int *f) { (void)tipo; (void)temp; if (strcmp(id, pt.id)) return 0; *t = pt.t; *e = pt.e; *pct = pt.pct; *f = pt.falta; return 1; }
static void viu(const char *id) { strcpy(vistos[nV++], id); }
static const RotaParada *no(int m, const char *id, int temp) { Rota *r = rota(m); for (int k = 0; k < r->n; k++) if (!strcmp(r->p[k].id, id) && r->p[k].temp == temp) return &r->p[k]; return NULL; }
int main(void) {
  const RotaFonte f = { titulo, eps, ponto };
  static char a[60000], b[60000];
  int H = 20261226, m, x, y, z, ix[ROTA_MAX], own, nReady;
  rotas_fonte(&f); rotas_ler(NULL);
  nReady = rotas_n();
  assert(nReady == 21);
  for (int i = 0; i < nReady; i++) {   // every ready map: sound data
    Rota *r = rota(i); assert(r->n >= 4 && r->nCap >= 1 && r->n < ROTA_PARADAS);
    for (int k = 0; k < r->n; k++) { const RotaParada *p = &r->p[k]; int tot = 0; assert(!strncmp(p->id, "tt", 2) && p->rel > 19700101 && p->rel < 20300101 && p->min > 0 && p->cap >= 0);
      for (int t = 0; t <= ROTA_TEMPS; t++) tot += p->ep[t];
      assert((p->tipo == 's') == (tot > 0));
      for (int j = 0; j < k; j++) assert(strcmp(r->p[j].id, p->id) || r->p[j].temp != p->temp); }
  }
  m = rota_achar("doomsday"); rota_calcular(m, H);
  assert(rota(m)->nVis == 17 && rota(m)->contam == 17 && !rota(m)->feitas && rota(m)->atual == 0);
  assert(!strcmp(rota_vis(rota(m), 0)->id, "tt0120903") && !strcmp(rota_vis(rota(m), 16)->id, "tt21357150"));
  rota_calcular(m, 20261001);                      // before VisionQuest and Doomsday came out
  assert(rota(m)->nVis == 15);
  rotas_definir_esconde_futuro(0); rota_calcular(m, 20261001);
  assert(rota(m)->nVis == 17 && rota(m)->contam == 15 && rota_vis(rota(m), 16)->estado == RP_FUTURO);
  rotas_definir_esconde_futuro(1);
  // progress: X-Men watched, X2 skipped, half of the next one
  viu("tt0120903"); strcpy(pt.id, "tt0458339"); pt.pct = 50; pt.falta = 62;
  rota_pular(m, no(m, "tt0290334", 0), 1); rota_calcular(m, H);
  assert(rota(m)->feitas == 1 && rota(m)->contam == 16 && rota(m)->atual == 2 && rota_vis(rota(m), 2)->pct == 50 && rota_vis(rota(m), 1)->estado == RP_PULADO);
  // a season on its own: Loki 1 seen in the MCU map, Loki 2 not
  strcpy(epId, "tt9140554"); epB[1] = 0x3f; epB[2] = 0x3;
  x = rota_achar("mcu"); rota_calcular(x, H);
  assert(no(x, "tt9140554", 1)->estado == RP_VISTO && no(x, "tt9140554", 2)->vistos == 2 && no(x, "tt9140554", 2)->t == 2 && no(x, "tt9140554", 2)->e == 3);
  rota_calcular(m, H); assert(no(m, "tt9140554", 0)->vistos == 8 && no(m, "tt9140554", 0)->total == 12 && no(m, "tt9140554", 0)->e == 3);
  epB[1] = 0x3d; epB[2] = 0; rota_calcular(m, H); assert(no(m, "tt9140554", 0)->t == 2 && no(m, "tt9140554", 0)->e == 1);
  // extras, release order
  y = rota(x)->nVis; rotas_definir_extras(1); rota_calcular(x, H); assert(rota(x)->nVis == y + 4); rotas_definir_extras(0);
  rotas_definir_ordem(ROTA_LANCAMENTO); rota_calcular(x, H); assert(!strcmp(rota_vis(rota(x), 0)->id, "tt0371746"));
  for (int k = 1; k < rota(x)->nVis; k++) assert(rota_vis(rota(x), k)->rel >= rota_vis(rota(x), k - 1)->rel);
  rotas_definir_ordem(ROTA_HISTORIA);
  // hide what was watched
  rotas_definir_so_faltam(1); rota_calcular(m, H); assert(rota(m)->nVis == 16 && rota(m)->feitas == 1); rotas_definir_so_faltam(0);
  // Home: under way first
  for (int i = 0; i < nReady; i++) rota_calcular(i, H);
  assert(rotas_na_home(ix, ROTA_MAX) == 8 && ix[0] == m && ix[1] == x);
  // what comes after a film; X2 is skipped
  assert(rotas_seguinte("tt0120903", 'm', 0, &x, &y, &z) && x == m && y == 0 && !strcmp(rota_vis(rota(x), z)->id, "tt0458339"));
  assert(rotas_seguinte("tt9140554", 's', 1, &x, &y, &z));
  assert(!rotas_seguinte("tt21357150", 'm', 0, &x, &y, &z) && !rotas_seguinte("tt9999999", 'm', 0, &x, &y, &z));
  // own maps
  own = rota_nova("My | horror\nnights"); assert(own == nReady && !strcmp(rota(own)->nome, "My   horror nights"));
  assert(rota_por(own, "tt5814060", 'm', "The Nun", 0, 0) && rota_por(own, "tt1234567", 's', "Some | show", 20200101, 40) && rota_por(own, "tt1457767", 'm', "x", 0, 0));
  assert(!rota_por(own, "tt5814060", 'm', "The Nun", 0, 0) && no(own, "tt5814060", 0)->min == 96);
  rota_mover(own, 2, 0); assert(!strcmp(rota(own)->p[0].id, "tt1457767")); rota_mover(own, 0, 2); assert(!strcmp(rota(own)->p[2].id, "tt1457767"));
  x = rota_copiar(rota_achar("starwars"), "Mine"); assert(x == own + 1 && rota(x)->n == 21 && rota(x)->nCap == 5);
  rota_tirar(x, 0); assert(rota(x)->n == 20);
  // a map for a friend: name, titles, seasons, order and cover; any damage is refused
  { char cod[ROTA_CODIGO], nm[64], lk[600]; RotaItem it[ROTA_PARADAS]; int cp, k = rota_achar("mcu"), q;
    rota_definir_capa(own, "tt1234567");
    assert(rota_codigo(own, cod, sizeof cod) == 3 && rota_codigo_ler(cod, nm, it, ROTA_PARADAS, &cp) == 3);
    assert(!strcmp(nm, "My   horror nights") && cp == 1 - 0 && !strcmp(it[cp].id, "tt1234567") && it[cp].tipo == 's' && !strcmp(it[0].id, rota(own)->p[0].id));
    snprintf(lk, sizeof lk, "nuvio-legacy://map/%s\n", cod); assert(rota_codigo_ler(lk, nm, it, ROTA_PARADAS, &cp) == 3);
    for (size_t i = 0; i < strlen(cod); i++) { char d[ROTA_CODIGO]; strcpy(d, cod); d[i] = d[i] == 'Q' ? 'R' : 'Q'; if (strcmp(d, cod)) (void)rota_codigo_ler(d, nm, it, ROTA_PARADAS, &cp); d[i] = 0; assert(!rota_codigo_ler(d, nm, it, ROTA_PARADAS, &cp)); }
    assert(!rota_codigo_ler("", nm, it, ROTA_PARADAS, &cp) && !rota_codigo_ler("https://example.com/x", nm, it, ROTA_PARADAS, &cp));
    q = rota_codigo(k, cod, sizeof cod); assert(q >= 40 && rota_codigo_ler(cod, nm, it, ROTA_PARADAS, &cp) == q && cp == -1);
    { int s2 = 0; for (int i = 0; i < q; i++) s2 += it[i].temp == 2 && !strcmp(it[i].id, "tt9140554"); assert(s2 == 1); }
    assert(rota_por_temp(own, "tt9140554", 's', 2, "x", 0, 0) && rota_por_temp(own, "tt9140554", 's', 1, "x", 0, 0) && !rota_por(own, "tt9140554", 's', "x", 0, 0));
    assert(rota_nome_pronto("tt9140554") && !rota_nome_pronto("tt1")); }
  rota_escolher(rota_achar("alien"), 0); rota_escolher(rota_achar("dune"), 1); rotas_definir_ordem(1);
  assert(rotas_mudou() && !rotas_mudou());
  assert(rotas_escrever(a, sizeof a) && !rotas_escrever(b, 200));
  rotas_ler(a); assert(!rotas_mudou() && rotas_escrever(b, sizeof b) && !strcmp(a, b));
  assert(rotas_n() == nReady + 2 && rotas_ordem() == 1 && !rota(rota_achar("alien"))->na && rota(rota_achar("dune"))->na && rota_pulada(m, no(m, "tt0290334", 0)));
  rota_pular(m, no(m, "tt0290334", 0), 0); assert(!rota_pulada(m, no(m, "tt0290334", 0)));
  rota_apagar(own); assert(rotas_n() == nReady + 1); rota_apagar(0); assert(rotas_n() == nReady + 1);
  for (int i = 0; i < 20; i++) rota_nova("n");
  assert(rotas_n() == nReady + ROTA_PROPRIAS);
  x = rotas_n() - 1; for (int i = 0; i < 100; i++) { char d[20]; snprintf(d, sizeof d, "tt77%05d", i); assert(rota_por(x, d, 'm', "f", 0, 0) == (i < ROTA_PARADAS)); }
  { char cod[ROTA_CODIGO], nm[64]; RotaItem it[ROTA_PARADAS]; rota_renomear(x, "A name that is really much longer than thirty"); assert(rota_codigo(x, cod, sizeof cod) == ROTA_PARADAS && strlen(cod) < 490 && rota_codigo_ler(cod, nm, it, ROTA_PARADAS, NULL) == ROTA_PARADAS); }
  for (int i = 0; i < 70; i++) rota_tirar(x, 0);
  for (int i = 0; i < 30; i++) { char d[20]; snprintf(d, sizeof d, "tt88%05d", i); rota_por(x, d, 's', "g", 0, 0); }
  rota_calcular(x, H); assert(rota(x)->nVis == 40);
  rotas_ler("garbage\n|||\nF|\nS|tt1|m\nF|a|b\nS|tt1|q|1|1|||n|\nS|tt1|s99|1|1|99:9+1:999||n|\nP|\nE|zz|1\nH");
  assert(rotas_n() == nReady + 1 && rota(nReady)->n == 1 && rota(nReady)->p[0].ep[1] == 64);
  puts("rotas ok");
  return 0;
}
