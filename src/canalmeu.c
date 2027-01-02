#include "canalmeu.h"
#include "js.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- pure ------------------------------------------------------------------------------------------
static int dur(const McItem *v) { return (v->min < 3 ? 3 : v->min > 400 ? 400 : v->min) * 60; }
static long volta(const McCanal *c) { long s = 0; for (int i = 0; i < c->n; i++) s += dur(&c->v[i]); return s; }
static int totalEps(const McItem *v) { int s = 0; for (int i = 0; i < v->nT; i++) s += v->eps[i]; return s; }
static int mesma(const McItem *a, const McItem *b) { return a->tipo == b->tipo && (a->tmdb ? a->tmdb == b->tmdb : !strcmp(a->imdb, b->imdb)); }
static void episodio(const McCanal *c, int i, long long v, McProg *p) {
  const McItem *s = &c->v[i];
  int tot = totalEps(s), vezes = 0, antes = 0;
  long long k;
  p->t = p->e = 0;
  if (s->tipo != 's' || tot < 1) return;
  for (int j = 0; j < c->n; j++) if (mesma(&c->v[j], s)) { vezes++; if (j < i) antes++; }
  k = (s->ep0 + v * vezes + antes) % tot; if (k < 0) k += tot;
  for (int t = 0; t < s->nT; t++) { if (k < s->eps[t]) { p->t = t + 1; p->e = (int)k + 1; return; } k -= s->eps[t]; }
}
static long long voltaDe(const McCanal *c, long long t, long tot) { long long d = t - c->ini, v = d / tot; if (d < 0 && d % tot) v--; return v; }
int mc_prog(const McCanal *c, long long t, McProg *p) {
  long tot = volta(c);
  long long v, x;
  memset(p, 0, sizeof *p);
  if (c->n < 1 || tot < 1) return 0;
  v = voltaDe(c, t, tot); x = c->ini + v * tot;
  for (int i = 0; i < c->n; i++) {
    int d = dur(&c->v[i]);
    if (t < x + d) { p->idx = i; p->ini = x; p->fim = x + d; episodio(c, i, v, p); return 1; }
    x += d;
  }
  return 0;
}
int mc_janela(const McCanal *c, long long de, long long ate, McProg *v, int max) {
  int n = 0;
  while (de < ate && n < max && mc_prog(c, de, &v[n])) de = v[n++].fim;
  return n;
}
void mc_assentar(McCanal *c, long long t) {
  long tot = volta(c);
  long long v;
  if (c->n < 1 || tot < 1) { c->ini = t; return; }
  v = voltaDe(c, t, tot);
  for (int i = 0; i < c->n; i++) {
    int q = totalEps(&c->v[i]), vezes = 0;
    if (c->v[i].tipo != 's' || q < 1) continue;
    for (int j = 0; j < c->n; j++) vezes += mesma(&c->v[j], &c->v[i]);
    c->v[i].ep0 = (int)((((c->v[i].ep0 + v * vezes) % q) + q) % q);
  }
  c->ini += v * tot;
}
static void encaixar(McCanal *c, int i, long long ini) { for (int j = 0; j < i; j++) ini -= dur(&c->v[j]); c->ini = ini; }   // item i begins at `ini`
int mc_por(McCanal *c, int onde, const McItem *it, long long t) {
  McProg p;
  int ha;
  if (c->n >= MC_ITENS) return 0;
  mc_assentar(c, t);
  ha = mc_prog(c, t, &p);
  if (onde < 0 || onde > c->n) onde = c->n;
  if (ha && onde <= p.idx) onde = p.idx + 1;
  memmove(&c->v[onde + 1], &c->v[onde], sizeof *c->v * (size_t)(c->n - onde));
  c->v[onde] = *it; c->n++;
  for (int j = 0; j < c->n; j++) if (j != onde && mesma(&c->v[j], it)) { c->v[onde].ep0 = c->v[j].ep0; break; }
  if (ha) encaixar(c, p.idx, p.ini); else c->ini = t;
  return 1;
}
void mc_tirar(McCanal *c, int i, long long t) {
  McProg p;
  int ha;
  if (i < 0 || i >= c->n) return;
  mc_assentar(c, t); ha = mc_prog(c, t, &p);
  memmove(&c->v[i], &c->v[i + 1], sizeof *c->v * (size_t)(--c->n - i));
  if (!ha || !c->n) { c->ini = t; return; }
  if (i == p.idx) encaixar(c, i < c->n ? i : 0, t); else encaixar(c, p.idx - (i < p.idx), p.ini);
}
void mc_mover(McCanal *c, int i, int dir, long long t) {
  McProg p;
  McItem m;
  int j = i + dir, no;
  if (i < 0 || i >= c->n || j < 0 || j >= c->n) return;
  mc_assentar(c, t); if (!mc_prog(c, t, &p)) return;
  m = c->v[i]; c->v[i] = c->v[j]; c->v[j] = m;
  no = p.idx == i ? j : p.idx == j ? i : p.idx;
  encaixar(c, no, p.ini);
}
void mc_misturar(McCanal *c, unsigned s, long long t) {
  McProg p;
  McItem m;
  mc_assentar(c, t); if (!mc_prog(c, t, &p)) return;
  if (p.idx) { m = c->v[0]; c->v[0] = c->v[p.idx]; c->v[p.idx] = m; }
  for (int i = c->n - 1; i > 1; i--) { int j; s = s * 1103515245u + 12345u; j = 1 + (int)((s >> 16) % (unsigned)i); m = c->v[i]; c->v[i] = c->v[j]; c->v[j] = m; }
  encaixar(c, 0, p.ini);
}
static void limpo(char *d, size_t n, const char *s) { size_t k = 0; for (; *s && k + 1 < n; s++) d[k++] = (unsigned char)*s < 32 ? ' ' : *s; d[k] = 0; }
int mc_ler(const char *txt, McCanal *v, int max) {
  int n = 0;
  char *t = txt ? strdup(txt) : NULL;
  for (char *l = t; l && *l; ) {
    char *f = strchr(l, '\n'), *c[11] = { 0 };
    int k = 0;
    if (f) *f = 0;
    for (char *p = l; p && k < 11; ) { c[k++] = p; if ((p = strchr(p, '\t'))) *p++ = 0; }
    if (!strcmp(c[0], "C") && k >= 5 && n < max) {
      McCanal *m = &v[n++];
      memset(m, 0, sizeof *m);
      m->id = (unsigned)strtoul(c[1], NULL, 16); m->ini = atoll(c[2]); m->creditos = atoi(c[3]); limpo(m->nome, sizeof m->nome, c[4]);
    } else if (!strcmp(c[0], "I") && k >= 10 && n && v[n - 1].n < MC_ITENS) {
      McItem *i = &v[n - 1].v[v[n - 1].n];
      memset(i, 0, sizeof *i);
      i->tipo = c[1][0] == 's' ? 's' : 'm'; i->tmdb = atol(c[2]); snprintf(i->imdb, sizeof i->imdb, "%s", c[3]); i->min = atoi(c[4]); i->ep0 = atoi(c[5]); if (i->ep0 < 0) i->ep0 = 0;
      for (char *p = c[6]; *p && i->nT < MC_TEMP; ) { i->eps[i->nT++] = (unsigned short)strtoul(p, &p, 10); if (*p == ',') p++; else break; }
      limpo(i->titulo, sizeof i->titulo, c[7]); limpo(i->fundo, sizeof i->fundo, c[8]); limpo(i->logo, sizeof i->logo, c[9]);
      if (!strncmp(i->imdb, "tt", 2) && i->titulo[0]) v[n - 1].n++;
    }
    l = f ? f + 1 : NULL;
  }
  free(t);
  return n;
}
char *mc_texto(const McCanal *v, int n) {
  size_t cap = 64, k = 0;
  char *t;
  for (int i = 0; i < n; i++) cap += 160 + (size_t)v[i].n * (480 + MC_TEMP * 6);
  if (!(t = malloc(cap))) return NULL;
  t[0] = 0;
  for (int i = 0; i < n; i++) {
    const McCanal *c = &v[i];
    k += (size_t)snprintf(t + k, cap - k, "C\t%x\t%lld\t%d\t%s\n", c->id, c->ini, c->creditos, c->nome);
    for (int j = 0; j < c->n; j++) {
      const McItem *m = &c->v[j];
      k += (size_t)snprintf(t + k, cap - k, "I\t%c\t%ld\t%s\t%d\t%d\t", m->tipo, m->tmdb, m->imdb, m->min, m->ep0);
      for (int q = 0; q < m->nT; q++) k += (size_t)snprintf(t + k, cap - k, q ? ",%d" : "%d", m->eps[q]);
      k += (size_t)snprintf(t + k, cap - k, "\t%s\t%s\t%s\n", m->titulo, m->fundo, m->logo);
    }
  }
  return t;
}
int mc_detalhe(const char *j, char tipo, McItem *it) {
  const char *f, *b;
  char d[200] = "";
  if (!j || !(j = strchr(j, '{'))) return 0;
  f = js_fim(j);
  memset(it, 0, sizeof *it);
  it->tipo = tipo; it->tmdb = (long)js_num(j, f, "id", 0);
  if (js_texto_raiz_em(j, f, tipo == 's' ? "name" : "title", d, sizeof d)) limpo(it->titulo, sizeof it->titulo, d);
  js_texto_raiz_em(j, f, "backdrop_path", it->fundo, sizeof it->fundo);
  if (!js_texto_raiz_em(j, f, "imdb_id", it->imdb, sizeof it->imdb)) { const char *x = strstr(j, "\"external_ids\""); if (x) js_texto(x, f, "imdb_id", it->imdb, sizeof it->imdb); }
  for (b = (b = strstr(j, "\"logos\"")) ? js_array(b, f, "logos") : NULL; b; b = js_prox(js_fim(b))) {   // a PNG: the app cannot draw an SVG
    char p[120] = ""; size_t z;
    js_texto(b, js_fim(b), "file_path", p, sizeof p); z = strlen(p);
    if (z > 4 && !strcmp(p + z - 4, ".png")) { snprintf(it->logo, sizeof it->logo, "%s", p); break; }
  }
  if (tipo == 's') {
    const char *u = js_valor_raiz_em(j, f, "last_episode_to_air"), *uf = u && *u == '{' ? js_fim(u) : NULL;
    int ut = uf ? (int)js_num(u, uf, "season_number", 0) : 0, ue = uf ? (int)js_num(u, uf, "episode_number", 0) : 0;
    it->min = uf ? (int)js_num(u, uf, "runtime", 0) : 0;
    if (it->min < 3) { const char *r = js_valor_raiz_em(j, f, "episode_run_time"); if (r && *r == '[') it->min = atoi(r + 1); }
    if (it->min < 3) it->min = 40;
    if (ut < 1) return 0;                                              // nothing of it was shown yet
    for (b = js_array(j, f, "seasons"); b; b = js_prox(js_fim(b))) {
      const char *bf = js_fim(b);
      int s = (int)js_num(b, bf, "season_number", 0), q = (int)js_num(b, bf, "episode_count", 0);
      if (s < 1 || s > MC_TEMP || s > ut) continue;
      if (s == ut && ue > 0 && ue < q) q = ue;
      it->eps[s - 1] = (unsigned short)(q < 0 ? 0 : q > 2000 ? 2000 : q);
      if (s > it->nT) it->nT = s;
    }
    if (totalEps(it) < 1) return 0;
  } else if ((it->min = (int)js_num(j, f, "runtime", 0)) < 3) it->min = 100;
  return it->titulo[0] && !strncmp(it->imdb, "tt", 2);
}

#ifndef MC_SO_PURO
#include "dados.h"
#include "perfis.h"
#include <pthread.h>
#include <time.h>
static McCanal *L; static int nL, dono = -99; static unsigned rev = 1;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static struct { char id[24], nome[60], logo[200]; } G[MC_CANAIS]; static int nG;    // what the guide's own thread may read
static struct { int canal; char imdb[24]; McProg p; } ar = { -1, "", { 0, 0, 0, 0, 0 } };
static void paraGuia(void) {
  pthread_mutex_lock(&trava);
  nG = 0;
  for (int i = 0; i < nL; i++) if (L[i].n) {
    snprintf(G[nG].id, sizeof G[nG].id, MC_ID "%x", L[i].id); snprintf(G[nG].nome, sizeof G[nG].nome, "%s", L[i].nome);
    G[nG].logo[0] = 0; if (L[i].v[0].logo[0]) snprintf(G[nG].logo, sizeof G[nG].logo, "https://image.tmdb.org/t/p/w300%s", L[i].v[0].logo);
    nG++;
  }
  pthread_mutex_unlock(&trava);
}
static void nomeArq(char *d, size_t n) { snprintf(d, n, "canais-meus-p%d.txt", dono > 0 ? dono : 1); }
static void ler(void) {
  char a[40], *t;
  if (dono == perfis_ativo() && L) return;
  if (!L && !(L = calloc(MC_CANAIS, sizeof *L))) return;
  dono = perfis_ativo(); rev++; ar.canal = -1; ar.imdb[0] = 0;
  nomeArq(a, sizeof a); t = dados_ler(a); nL = mc_ler(t, L, MC_CANAIS); free(t);
  paraGuia();
}
int canalmeu_n(void) { ler(); return nL; }
McCanal *canalmeu(int i) { ler(); return i >= 0 && i < nL ? &L[i] : NULL; }
unsigned canalmeu_revisao(void) { ler(); return rev; }
void canalmeu_gravar(void) { char a[40], *t = mc_texto(L, nL); nomeArq(a, sizeof a); if (t) dados_gravar(a, t); free(t); rev++; paraGuia(); }
int canalmeu_criar(const char *nome) {
  McCanal *c;
  ler();
  if (!L || nL >= MC_CANAIS) return -1;
  c = &L[nL]; memset(c, 0, sizeof *c);
  c->ini = (long long)time(NULL); c->creditos = 1;
  for (c->id = (unsigned)c->ini; ; c->id++) { int ja = 0; for (int i = 0; i < nL; i++) ja |= L[i].id == c->id; if (!ja) break; }
  limpo(c->nome, sizeof c->nome, nome);
  nL++; canalmeu_gravar();
  return nL - 1;
}
void canalmeu_apagar(int i) { ler(); if (i < 0 || i >= nL) return; memmove(&L[i], &L[i + 1], sizeof *L * (size_t)(--nL - i)); ar.canal = -1; canalmeu_gravar(); }
int canalmeu_indice(const char *id) {
  unsigned x;
  if (!id || strncmp(id, MC_ID, sizeof MC_ID - 1)) return -1;
  ler(); x = (unsigned)strtoul(id + sizeof MC_ID - 1, NULL, 16);
  for (int i = 0; i < nL; i++) if (L[i].id == x) return i;
  return -1;
}
int canalmeu_guia(int i, char *id, size_t ni, char *nome, size_t nn, char *logo, size_t nl) {
  int ok;
  pthread_mutex_lock(&trava);
  if ((ok = i >= 0 && i < nG)) { snprintf(id, ni, "%s", G[i].id); snprintf(nome, nn, "%s", G[i].nome); snprintf(logo, nl, "%s", G[i].logo); }
  pthread_mutex_unlock(&trava);
  return ok;
}
// The guide keeps the text only for a moment: each one has a place in a wheel.
int canalmeu_grade(const char *id, long long de, long long ate, int pular, long long *ini, long long *fim, const char **tit, int cap) {
  static char R[512][150]; static int r;
  const McCanal *c = canalmeu(canalmeu_indice(id));
  McProg p;
  int n = 0;
  if (!c) return 0;
  for (int k = 0; de < ate && k < 400 && mc_prog(c, de, &p); de = p.fim, k++) {
    const McItem *m = &c->v[p.idx];
    if (pular-- > 0) continue;
    if (n < cap && ini) {
      r = (r + 1) % 512;
      if (p.e) snprintf(R[r], sizeof R[r], "%s · S%d E%d", m->titulo, p.t, p.e); else snprintf(R[r], sizeof R[r], "%s", m->titulo);
      ini[n] = p.ini; fim[n] = p.fim; tit[n] = R[r];
    }
    n++;
    if (ini && n >= cap) break;
  }
  return n;
}
static int link_(const McCanal *c, const McProg *p, long long agora, char *s, size_t n) {
  const McItem *m = &c->v[p->idx];
  long long em = agora - p->ini;
  if (em < 1) em = 1;                                                  // the link's own moment, never where they stopped last time
  if (m->tipo == 's') snprintf(s, n, "nuvio-legacy://play/series/%s/%d/%d?t=%lld", m->imdb, p->t, p->e, em);
  else snprintf(s, n, "nuvio-legacy://play/movie/%s?t=%lld", m->imdb, em);
  ar.p = *p; snprintf(ar.imdb, sizeof ar.imdb, "%s", m->imdb);
  return 1;
}
int canalmeu_ligar(int i, char *s, size_t n) {
  const McCanal *c = canalmeu(i);
  McProg p;
  long long t = (long long)time(NULL);
  if (!c || !mc_prog(c, t, &p)) return 0;
  ar.canal = i;
  return link_(c, &p, t, s, n);
}
int canalmeu_no_ar(const char *imdb) { return (long long)time(NULL) < ar.p.fim + 7200 && ar.canal >= 0 && ar.canal < nL && imdb && ar.imdb[0] && !strcmp(imdb, ar.imdb); }
int canalmeu_creditos(void) { return ar.canal >= 0 && ar.canal < nL && L[ar.canal].creditos; }
int canalmeu_seguir(const char *imdb, int acabou, char *s, size_t n) {
  long long t = (long long)time(NULL);
  const McCanal *c;
  McProg p;
  { static long long ult; if (!canalmeu_no_ar(imdb) || (acabou && t - ult < 15)) return 0; if (acabou) ult = t; }   // once for each end, also when the next is the same show
  if (!acabou || !(c = canalmeu(ar.canal))) { ar.canal = -1; return 0; }   // the person left: the channel is off
  if (!mc_prog(c, ar.p.fim, &p)) return 0;
  if (t > p.fim - 60) { if (!mc_prog(c, t, &p)) return 0; }            // it ran late: what is on now
  else if (t < p.ini + 90) return link_(c, &p, p.ini, s, n);           // early, or just on time: from its beginning
  return link_(c, &p, t, s, n);
}
#endif
