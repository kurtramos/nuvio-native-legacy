// See casavivo.h. The card is drawn in p27_casa.inc.
#include "casavivo.h"
#include "dados.h"
#include "descoberta.h"
#include "guia.h"
#include "idioma.h"
#include "js.h"
#include "perfilinfantil.h"
#include "perfis.h"
#include "ponte.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#define LINHA 11                         // of ponte.h
static CasaVivo L[CASAVIVO_MAX]; static int n, dono = -99, pedido, mudou = 1;
static struct { char prog[200], ate[12], arte[200], buscado[200]; float f; } P[CASAVIVO_MAX];
static ColFolder casaP[CASAVIVO_MAX]; static ColSource casaF[CASAVIVO_MAX];

static void arquivo(char *d, size_t t) { snprintf(d, t, "casavivo-p%d.txt", dono > 0 ? dono : 1); }
static void ler(void) {
  char a[40], *t;
  if (dono == perfis_ativo()) return;
  dono = perfis_ativo(); n = 0; mudou = 1; memset(P, 0, sizeof P);
  arquivo(a, sizeof a);
  if (!(t = dados_ler(a))) return;
  for (char *l = t; l && *l && n < CASAVIVO_MAX;) {
    char *f = strchr(l, '\n'), *c[12] = { 0 };
    int k = 0;
    CasaVivo *v = &L[n];
    if (f) *f = 0;
    for (char *p = l; p && k < 12;) { c[k++] = p; if ((p = strchr(p, '\t'))) *p++ = 0; }
    memset(v, 0, sizeof *v);
    if (!strcmp(c[0], "C") && k >= 5) {
      snprintf(v->id, sizeof v->id, "%s", c[1]); snprintf(v->nome, sizeof v->nome, "%s", c[2]); snprintf(v->base, sizeof v->base, "%s", c[3]); snprintf(v->logo, sizeof v->logo, "%s", c[4]);
      if (v->id[0]) n++;
    } else if (!strcmp(c[0], "R") && k >= 9) {
      RadEst *e = &v->est;
      LtItem it;
      snprintf(e->uuid, sizeof e->uuid, "%s", c[1]); snprintf(e->nome, sizeof e->nome, "%s", c[2]); snprintf(e->lugar, sizeof e->lugar, "%s", c[3]); snprintf(e->genero, sizeof e->genero, "%s", c[4]);
      snprintf(e->url, sizeof e->url, "%s", c[5]); snprintf(e->capa, sizeof e->capa, "%s", c[6]); snprintf(e->codec, sizeof e->codec, "%s", c[7]); snprintf(e->cc, sizeof e->cc, "%s", c[8]);
      e->kbps = k > 9 ? atoi(c[9]) : 0; e->lat = e->lon = 999.0f; e->mhz = radio_frequencia(e->nome);
      radio_item(e, &it);
      v->radio = 1; snprintf(v->id, sizeof v->id, "%s", it.id); snprintf(v->nome, sizeof v->nome, "%s", e->nome); snprintf(v->logo, sizeof v->logo, "%s", e->capa);
      if (e->url[0]) n++;
    }
    l = f ? f + 1 : NULL;
  }
  free(t);
}
static void gravar(void) {
  size_t cap = 1, k = 0;
  char a[40], *t;
  mudou = 1; memset(P, 0, sizeof P);
  for (int i = 0; i < n; i++) cap += strlen(L[i].id) + strlen(L[i].nome) + strlen(L[i].base) + strlen(L[i].logo) + sizeof(RadEst) + 64;
  if (!(t = malloc(cap))) return;
  t[0] = 0;
  for (int i = 0; i < n; i++) {
    const CasaVivo *v = &L[i]; const RadEst *e = &v->est;
    k += (size_t)(v->radio ? snprintf(t + k, cap - k, "R\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%s\t%d\n", e->uuid, e->nome, e->lugar, e->genero, e->url, e->capa, e->codec, e->cc, e->kbps)
                           : snprintf(t + k, cap - k, "C\t%s\t%s\t%s\t%s\n", v->id, v->nome, v->base, v->logo));
  }
  arquivo(a, sizeof a); dados_gravar(a, t); free(t);
}
int casavivo_n(void) { ler(); return n; }
const CasaVivo *casavivo(int i) { ler(); return i >= 0 && i < n ? &L[i] : NULL; }
static int achar(const char *id) { ler(); for (int i = 0; i < n; i++) if (!strcmp(L[i].id, id)) return i; return -1; }
int casavivo_tem(const char *id) { return id && achar(id) >= 0; }
void casavivo_tirar(int i) { ler(); if (i < 0 || i >= n) return; memmove(&L[i], &L[i + 1], sizeof *L * (size_t)(--n - i)); gravar(); }
void casavivo_mover(int i, int d) { CasaVivo t; ler(); if (i < 0 || i >= n || i + d < 0 || i + d >= n) return; t = L[i]; L[i] = L[i + d]; L[i + d] = t; gravar(); }
static CasaVivo *primeiro(void) {        // a new one goes first in the row
  if (n >= CASAVIVO_MAX) return NULL;
  memmove(&L[1], &L[0], sizeof *L * (size_t)n); n++;
  memset(&L[0], 0, sizeof L[0]);
  return &L[0];
}
static void semTab(char *s) { for (; *s; s++) if ((unsigned char)*s < 32) *s = ' '; }
int casavivo_canal(const char *id, const char *nome, const char *base, const char *logo) {
  int i = achar(id);
  CasaVivo *v;
  if (i >= 0) { casavivo_tirar(i); return 0; }
  if (!(v = primeiro())) return -1;
  snprintf(v->id, sizeof v->id, "%s", id); snprintf(v->nome, sizeof v->nome, "%s", nome ? nome : ""); snprintf(v->base, sizeof v->base, "%s", base ? base : ""); snprintf(v->logo, sizeof v->logo, "%s", logo ? logo : "");
  semTab(v->nome); gravar();
  return 1;
}
int casavivo_radio(const RadEst *e) {
  char id[24];
  int i;
  CasaVivo *v;
  radio_id(e, id);
  if ((i = achar(id)) >= 0) { casavivo_tirar(i); return 0; }
  if (!(v = primeiro())) return -1;
  v->radio = 1; v->est = *e; snprintf(v->id, sizeof v->id, "%s", id); snprintf(v->nome, sizeof v->nome, "%s", e->nome); snprintf(v->logo, sizeof v->logo, "%s", e->capa);
  gravar();
  return 1;
}

// --- what is on air, and its picture ------------------------------------------------------------
static void liso(char *d, size_t t, const char *s) { size_t k = 0; for (; *s && k + 1 < t; s++) if (isalnum((unsigned char)*s) || (unsigned char)*s > 127) d[k++] = (char)tolower((unsigned char)*s); d[k] = 0; }
// "Lost S1 E4" and "Lost: Pilot (HD)" are looked for as "Lost" and "Lost: Pilot".
static void nomeBusca(char *d, size_t t, const char *s) {
  char *p;
  snprintf(d, t, "%s", s);
  if ((p = strpbrk(d, "([")) && p > d) *p = 0;
  for (p = d; *p; p++) if (p > d && p[-1] == ' ' && (*p == 'S' || *p == 'T') && isdigit((unsigned char)p[1])) { *p = 0; break; }
  for (size_t k = strlen(d); k && (d[k - 1] == ' ' || d[k - 1] == '-' || d[k - 1] == ':'); ) d[--k] = 0;
}
static void arteVeio(int i, const char *r) {
  char quer[200], a[200], q[200];
  nomeBusca(q, sizeof q, P[i].buscado); liso(quer, sizeof quer, q);
  for (const char *b = js_array(r, NULL, "results"); b; b = js_prox(js_fim(b))) {
    const char *f = js_fim(b);
    char c[120] = "";
    int ok = 0;
    static const char *const K[4] = { "title", "name", "original_title", "original_name" };
    for (int k = 0; k < 4 && !ok; k++) { a[0] = 0; js_texto(b, f, K[k], a, sizeof a); liso(q, sizeof q, a); ok = quer[0] && !strcmp(q, quer); }
    js_texto(b, f, "backdrop_path", c, sizeof c);
    if (!ok || c[0] != '/' || js_num(b, f, "vote_count", 0) < 15) continue;
    snprintf(P[i].arte, sizeof P[i].arte, "https://image.tmdb.org/t/p/w1280%s", c); mudou = 1;
    return;
  }
}
static void noAr(void) {
  time_t t = time(NULL);
  for (int i = 0; i < n; i++) {
    EpgProg p;
    if (L[i].radio) continue;
    if (!guia_programa_agora(L[i].id, t, &p) || !p.titulo) { P[i].prog[0] = P[i].ate[0] = 0; P[i].f = 0; continue; }
    if (strcmp(P[i].prog, p.titulo)) { snprintf(P[i].prog, sizeof P[i].prog, "%s", p.titulo); P[i].arte[0] = 0; P[i].buscado[0] = 0; mudou = 1; }
    P[i].f = p.fim > p.ini ? (float)(t - p.ini) / (float)(p.fim - p.ini) : 0.0f;
    { struct tm *m = localtime(&p.fim); if (m) strftime(P[i].ate, sizeof P[i].ate, "%H:%M", m); }
  }
}
void casavivo_agora(int i, char *prog, size_t np, char *ate, size_t na, float *f) {
  if (prog) snprintf(prog, np, "%s", i >= 0 && i < n ? P[i].prog : "");
  if (ate) snprintf(ate, na, "%s", i >= 0 && i < n ? P[i].ate : "");
  if (f) *f = i >= 0 && i < n ? P[i].f : 0.0f;
}
static void passar(void) {
  int m = perfil_infantil_ativo() ? 0 : n;
  memset(casaP, 0, sizeof casaP); memset(casaF, 0, sizeof casaF);
  for (int k = 0; k < m; k++) {
    ColFolder *v = &casaP[k];
    unsigned h = 2166136261u;
    for (const char *s = L[k].id; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
    snprintf(v->group, sizeof v->group, "%s", i18n("Meus canais ao vivo"));
    snprintf(v->groupId, sizeof v->groupId, CASAVIVO_GRUPO);
    snprintf(v->id, sizeof v->id, "live_%08x", h);
    snprintf(v->title, sizeof v->title, "%s", L[k].nome);
    snprintf(v->cover, sizeof v->cover, "%s", P[k].arte); snprintf(v->hero, sizeof v->hero, "%s", P[k].arte);
    v->hideTitle = 1; v->forma = COL_FORMA_PAISAGEM; v->sources = &casaF[k]; v->nSources = 1;
    snprintf(casaF[k].prov, sizeof casaF[k].prov, "live"); snprintf(casaF[k].catId, sizeof casaF[k].catId, "%s", v->id); snprintf(casaF[k].title, sizeof casaF[k].title, "%s", v->title); snprintf(casaF[k].midia, sizeof casaF[k].midia, "TV");
  }
  col_extra_definir_grupo(CASAVIVO_GRUPO, casaP, m);
}
void casavivo_passo(Uint32 agora) {
  static Uint32 quando, feito; static int lista, pedI = -1, tinha; static char pedP[200];
  char *r;
  ler();
  if (!n && !tinha) return;
  tinha = 1;
  if (!lista && n && agora > 9000u) { lista = 1; guia_preparar_busca(); }     // the channels kept from the last time
  if (agora - quando > 5000u || !quando) { quando = agora ? agora : 1; noAr(); }
  if ((r = ponte_pegar(LINHA))) { if (pedI >= 0 && pedI < n && !strcmp(P[pedI].buscado, pedP)) arteVeio(pedI, r); free(r); pedI = -1; }
  if (pedI < 0 && agora > 6000u) for (int i = 0; i < n; i++) if (P[i].prog[0] && !P[i].buscado[0]) {
    const char *ch = desc_chave_tmdb();
    char q[200], e[600], u[900]; size_t k = 0;
    snprintf(P[i].buscado, sizeof P[i].buscado, "%s", P[i].prog);
    nomeBusca(q, sizeof q, P[i].prog);
    if (!ch || !ch[0] || strlen(q) < 3) break;
    for (const char *s = q; *s && k + 4 < sizeof e; s++) { unsigned char c = (unsigned char)*s; if (isalnum(c)) e[k++] = (char)c; else k += (size_t)snprintf(e + k, sizeof e - k, "%%%02X", c); }
    e[k] = 0;
    snprintf(u, sizeof u, "https://api.themoviedb.org/3/search/multi?api_key=%s&language=%s&query=%s", ch, desc_tmdb_idioma(), e);
    pedI = i; snprintf(pedP, sizeof pedP, "%s", P[i].buscado); ponte_pedir(LINHA, "GET", u);
    break;
  }
  // Home is rebuilt when the list changes, and for a new picture at most every 20 seconds.
  { static int nAntes = -1; static unsigned hAntes; unsigned h = (unsigned)dono * 31u + (unsigned)perfil_infantil_ativo();
    for (int i = 0; i < n; i++) for (const char *s = L[i].id; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
    if (nAntes != n || h != hAntes || (mudou && agora - feito > 20000u)) { nAntes = n; hAntes = h; feito = agora; mudou = 0; passar(); } }
}
int casavivo_pasta(const ColFolder *f) { return f && !strcmp(f->groupId, CASAVIVO_GRUPO); }
static int daPasta(const ColFolder *f) { if (casavivo_pasta(f)) for (int k = 0; k < n; k++) if (!strcmp(casaP[k].id, f->id)) return k; return -1; }
int casavivo_indice(const ColFolder *f) { return daPasta(f); }
int casavivo_banner(const ColFolder *f, char *meta, size_t nm, char *linha, size_t nl) {
  int i = daPasta(f);
  if (i < 0) return 0;
  if (L[i].radio) { snprintf(meta, nm, "%s%s%s", i18n("Rádio ao vivo"), L[i].est.lugar[0] ? " · " : "", L[i].est.lugar); snprintf(linha, nl, "%s", L[i].est.genero); return 1; }
  if (P[i].prog[0]) { char a[60]; snprintf(a, sizeof a, i18n("Até %s"), P[i].ate); snprintf(meta, nm, "%s · %s", i18n("Ao vivo"), a); snprintf(linha, nl, "%s", P[i].prog); }
  else { snprintf(meta, nm, "%s", i18n("Ao vivo")); linha[0] = 0; }
  return 1;
}
void casavivo_abrir(const ColFolder *f) { int i = daPasta(f); if (i >= 0) pedido = i + 1; }
void casavivo_gerir(const ColFolder *f) { int i = daPasta(f); if (i >= 0) pedido = -(i + 1); }
int  casavivo_pediu(void) { int v = pedido; pedido = 0; return v; }
