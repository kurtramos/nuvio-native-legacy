#include "tvhomemais.h"
#include "dados.h"
#include "lmcol.h"
#include "lmparavoce.h"
#include "lmusica.h"
#include "ltbib.h"
#include "radio.h"
#include "ytconta.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int thm_id_ok(char kind, const char *id, size_t n) {
  if (!strchr("rmcvl", kind) || !kind || n < 1 || n > 63) return 0;
  for (size_t i = 0; i < n; i++) {
    char c = id[i];
    if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == ':' || c == '.')) return 0;
  }
  return 1;
}
static unsigned hs(unsigned h, const char *s) { for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u; return h * 31u + 7u; }
static int clean(char *s) { for (; *s; s++) if (*s == '\t' || *s == '\n' || *s == '\r') *s = ' '; return 1; }

// What is missing is asked for once every half hour: the rows must not wait for the pages to be opened.
static void ask(unsigned now) {
  static unsigned at;
  const LtBib *b;
  if (!legacytube_disponivel() || now < 45000u || (at && now - at < 30u * 60000u)) return;   // after the app itself is up
  at = now;
  b = legacytube_bib();
  ytconta_garantir(0);
  if (b && b->nSubs && legacytube_estado_slot(LT_SLOT_FEED) != LT_CARREGANDO) { char *u = ltbib_subs_urls(b); if (u) legacytube_feed(u); free(u); }
  lmpv_pedir();
}
unsigned thm_rev(unsigned now) {
  unsigned h = 2166136261u;
  const LtBib *b;
  int n = 0;
  const LmpCartao *rc;
  ask(now);
  h = h * 31u + radio_meus_revisao();
  rc = lmcol_recentes(&n);
  h = h * 31u + (unsigned)n;
  for (int i = 0; rc && i < n && i < 6; i++) h = hs(h, rc[i].id);
  h = h * 31u + (unsigned)lmus_lista_estado(LM_L_PARAVOCE);
  h = hs(h, lmus_lista_arg(LM_L_PARAVOCE));
  h = h * 31u + (unsigned)legacytube_estado_slot(LT_SLOT_FEED);
  h = h * 31u + (unsigned)(ytconta_ligada() ? ytconta_estado() + 2 : 0);
  if ((b = legacytube_bib())) { h = h * 31u + (unsigned)b->nSubs; if (b->nHist) h = hs(h, b->hist[0].it.id); if (b->nDepois) h = hs(h, b->depois[0].it.id); }
  return h;
}

static ThmItem *L; static int nL;
static ThmItem *add(char kind, const char *id) {
  if (!thm_id_ok(kind, id, strlen(id)) || nL >= THM_MAX * 3) return NULL;
  for (int i = 0; i < nL; i++) if (L[i].kind == kind && !strcmp(L[i].id, id)) return NULL;
  memset(&L[nL], 0, sizeof *L);
  L[nL].kind = kind; snprintf(L[nL].id, sizeof L[nL].id, "%s", id);
  return &L[nL++];
}
static int addItem(char kind, const LtItem *it) {
  ThmItem *t;
  if (!it->titulo[0] || lmus_id_local(it->id) || radio_eh(it->id) || strchr(it->id, ':') || !(t = add(kind, it->id))) return 0;   // a file, a server or an add-on's song stays inside
  t->it = *it; snprintf(t->title, sizeof t->title, "%.159s", it->titulo); snprintf(t->sub, sizeof t->sub, "%s", it->canal); snprintf(t->art, sizeof t->art, "%s", it->capa);
  return 1;
}
static void out(Jsw *w, const char *key, int from) {
  jsw_chave(w, key); jsw_arr_ini(w);
  for (int i = from; i < nL; i++) {
    char id[70];
    snprintf(id, sizeof id, "%c/%s", L[i].kind, L[i].id);
    jsw_obj_ini(w); jsw_cs(w, "id", id); jsw_cs(w, "title", L[i].title); jsw_cs(w, "sub", L[i].sub);
    jsw_cs(w, L[i].kind == 'r' ? "logo" : "image", L[i].art); jsw_obj_fim(w);
  }
  jsw_arr_fim(w);
}
void thm_write(Jsw *w, int profile) {
  LtItem *q = calloc(LT_MAX_ITENS, sizeof *q);
  YtcLista *ls = calloc(YTC_LISTAS, sizeof *ls);
  RadEst *re = calloc(RAD_MEUS, sizeof *re);
  const LtBib *b = legacytube_bib();
  int from, n, k, nLs = 0;
  L = calloc(THM_MAX * 3, sizeof *L); nL = 0;
  if (!q || !ls || !re || !L) goto end;
  if (ytconta_ligada()) nLs = ytconta_listas(ls, YTC_LISTAS);

  n = radio_meus(re, RAD_MEUS);
  for (int i = 0; i < n && nL < THM_MAX; i++) {
    LtItem it; ThmItem *t;
    radio_item(&re[i], &it);
    if ((t = add('r', it.id))) { t->it = it; snprintf(t->title, sizeof t->title, "%s", re[i].nome); snprintf(t->sub, sizeof t->sub, "%s", re[i].lugar); snprintf(t->art, sizeof t->art, "%s", re[i].capa); }
  }
  out(w, "radio", 0);

  if (!legacytube_disponivel()) goto save;
  from = nL;                                              // LegacyMusic: back to what was playing, then what suits the person
  { const LmpCartao *rc = lmcol_recentes(&n);
    for (int i = 0; rc && i < n && nL - from < 6; i++) {
      ThmItem *t;
      if (strchr("LMS", rc[i].id[0]) && rc[i].id[1] == ':') continue;             // the device's own files
      if (!rc[i].tit[0] || !(t = add('c', rc[i].id))) continue;
      snprintf(t->title, sizeof t->title, "%s", rc[i].tit); snprintf(t->sub, sizeof t->sub, "%s", rc[i].quem);
      if (!strncmp(rc[i].capa, "https://", 8)) snprintf(t->art, sizeof t->art, "%s", rc[i].capa);
    } }
  n = lmus_lista_itens(LM_L_PARAVOCE, q, LT_MAX_ITENS);
  for (int i = 0; i < n && nL - from < 14; i++) addItem('m', &q[i]);
  n = ytconta_ligada() ? ytconta_curtidos(q, LT_MAX_ITENS, 1) : 0;
  for (int i = 0; i < n && nL - from < 17; i++) addItem('m', &q[i]);
  for (int i = 0; b && i < b->nDepois && nL - from < THM_MAX; i++) if (b->depois[i].modo == LT_MUSICA) addItem('m', &b->depois[i].it);
  out(w, "music", from);

  from = nL; k = 0;                                       // LegacyTube: half seen, new from the subscriptions, watch later, playlists
  for (int i = 0; b && i < b->nHist && k < 3; i++) {
    const LtbEntrada *h = &b->hist[i];
    if (h->modo == LT_VIDEOS && ltbib_retomada(h->pos, h->dur) > 0.0) k += addItem('v', &h->it);
  }
  n = b && b->nSubs ? legacytube_itens_slot(LT_SLOT_FEED, q, LT_MAX_ITENS) : 0;
  for (int i = 0; i < n && nL - from < 13; i++) if (!q[i].curto) addItem('v', &q[i]);
  for (int i = 0; b && i < b->nDepois && nL - from < 16; i++) if (b->depois[i].modo == LT_VIDEOS) addItem('v', &b->depois[i].it);
  for (int i = 0; i < nLs && nL - from < THM_MAX; i++) {
    ThmItem *t;
    if (ls[i].n < 1 || !(t = add('l', ls[i].id))) continue;
    snprintf(t->title, sizeof t->title, "%s", ls[i].titulo); snprintf(t->art, sizeof t->art, "%s", ls[i].capa);
  }
  out(w, "tube", from);
save:
  { size_t cap = (size_t)nL * 1500 + 32, z = 0;
    char *t = malloc(cap), name[40];
    if (t) {
      z = (size_t)snprintf(t, cap, "v1\n");
      for (int i = 0; i < nL; i++) {
        LtItem *v = &L[i].it;
        clean(L[i].title); clean(v->titulo); clean(v->canal); clean(v->capa); clean(v->canalUrl);
        z += (size_t)snprintf(t + z, cap - z, "%c\t%s\t%s\t%s\t%s\t%s\t%ld\t%d\n", L[i].kind, L[i].id, L[i].title, v->canal, v->capa, v->canalUrl, v->duracao, v->vivo);
      }
      snprintf(name, sizeof name, "tv-home-mais-p%d.txt", profile);
      dados_gravar_leve(name, t); free(t);
    } }
end:
  free(q); free(ls); free(re); free(L); L = NULL; nL = 0;
}
int thm_find(int profile, char kind, const char *id, ThmItem *o) {
  char name[40], *t;
  int found = 0;
  memset(o, 0, sizeof *o);
  snprintf(name, sizeof name, "tv-home-mais-p%d.txt", profile);
  if (!(t = dados_ler(name))) return 0;
  for (char *l = t; l && *l && !found; ) {
    char *f = strchr(l, '\n'), *c[8] = { 0 };
    int k = 0;
    if (f) *f = 0;
    for (char *p = l; p && k < 8; ) { c[k++] = p; if ((p = strchr(p, '\t'))) *p++ = 0; }
    if (k == 8 && c[0][0] == kind && !strcmp(c[1], id)) {
      found = 1; o->kind = kind;
      snprintf(o->id, sizeof o->id, "%s", id); snprintf(o->title, sizeof o->title, "%s", c[2]);
      if (kind != 'c' && kind != 'l') snprintf(o->it.id, sizeof o->it.id, "%.23s", id);
      snprintf(o->it.titulo, sizeof o->it.titulo, "%s", c[2]); snprintf(o->it.canal, sizeof o->it.canal, "%s", c[3]);
      snprintf(o->it.capa, sizeof o->it.capa, "%s", c[4]); snprintf(o->it.canalUrl, sizeof o->it.canalUrl, "%s", c[5]);
      o->it.duracao = atol(c[6]); o->it.vivo = atoi(c[7]);
    }
    l = f ? f + 1 : NULL;
  }
  free(t);
  return found;
}
