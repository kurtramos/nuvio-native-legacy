// See lmpag.h.
#include "lmpag.h"
#include "js.h"
#include "lmclipe.h"
#include "rede.h"
#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// --- reading -----------------------------------------------------------------------
typedef struct { const char *a, *b; } Trecho;

// The object or array after the next `"chave":` inside [p, fim).
static int achar(const char *p, const char *fim, const char *chave, Trecho *t) {
  size_t n = strlen(chave);
  while (p && p + n + 3 < fim && (p = memchr(p, '"', (size_t)(fim - p))) != NULL) {
    if (p + n + 3 < fim && !strncmp(p + 1, chave, n) && p[n + 1] == '"' && p[n + 2] == ':') {
      const char *v = p + n + 3;
      while (v < fim && isspace((unsigned char)*v)) v++;
      if (v < fim && (*v == '{' || *v == '[')) { t->a = v; t->b = js_fim(v); if (t->b > fim) t->b = fim; return 1; }
    }
    p++;
  }
  return 0;
}
// Every "text" of the runs in a text object, joined.
static void texto(Trecho t, char *d, size_t n) {
  Trecho r;
  size_t k = 0;
  d[0] = 0;
  if (!achar(t.a, t.b, "runs", &r)) return;
  for (const char *p = js_array(t.a, t.b, "runs"); p && p < r.b && k + 1 < n; p = js_prox(js_fim(p))) {
    char q[200] = "";
    js_texto(p, js_fim(p), "text", q, sizeof q);
    snprintf(d + k, n - k, "%s", q);
    k += strlen(d + k);
  }
}
static void textoDe(const char *a, const char *b, const char *chave, char *d, size_t n) {
  Trecho t;
  // The object's own one: a header also carries buttons, and they have titles too.
  const char *v = js_valor_raiz_em(a, b, chave);
  d[0] = 0;
  if (!v || *v != '{') return;
  t.a = v; t.b = js_fim(v);
  texto(t, d, n);
}
// The first browseId in [a, b) that starts with `pre`.
static int pagina(const char *a, const char *b, const char *pre, char *d, size_t n) {
  size_t k = strlen(pre);
  while (a < b && (a = strstr(a, "\"browseId\"")) != NULL && a < b) {
    char q[80] = "";
    if (js_texto(a, b, "browseId", q, sizeof q) && !strncmp(q, pre, k)) { snprintf(d, n, "%s", q); return 1; }
    a += 10;
  }
  return 0;
}
// The largest picture listed (the last one).
static void capa(const char *a, const char *b, char *d, size_t n) {
  Trecho t;
  d[0] = 0;
  if (!achar(a, b, "thumbnails", &t)) return;
  for (const char *p = js_array(a, b, "thumbnails"); p && p < t.b; p = js_prox(js_fim(p))) js_texto(p, js_fim(p), "url", d, n);
}
static long relogio(const char *s) {   // "3:31", "1:02:45"; 0 when it is not a length
  long v = 0, k = 0;
  int pontos = 0;
  if (!isdigit((unsigned char)*s)) return 0;
  for (; *s; s++) {
    if (isdigit((unsigned char)*s)) k = k * 10 + (*s - '0');
    else if (*s == ':') { v = (v + k) * 60; k = 0; pontos++; }
    else return 0;
    if (k > 9999) return 0;
  }
  return pontos ? v + k : 0;
}
static int anoDe(const char *s) {
  for (int i = 0; i < 4; i++) if (!isdigit((unsigned char)s[i])) return 0;
  return s[4] ? 0 : atoi(s);
}
static int termina(const char *s, const char *f) { size_t a = strlen(s), b = strlen(f); return a >= b && !strcmp(s + a - b, f); }
// "Single • Billie Eilish • 2020": the page is asked for in English, so the kind is known.
static void miolo(char *s, char *tipo, int *ano, char *quem, size_t nq) {
  static const char SEP[] = " \xE2\x80\xA2 ";
  while (s && *s) {
    char *p = strstr(s, SEP);
    if (p) *p = 0;
    if (!strcmp(s, "Album")) *tipo = 'd';
    else if (!strcmp(s, "Single")) *tipo = 's';
    else if (!strcmp(s, "EP")) *tipo = 'e';
    else if (!strcmp(s, "Playlist")) *tipo = 'p';
    else if (!strcmp(s, "Artist")) *tipo = 'a';
    else if (anoDe(s)) *ano = anoDe(s);
    else if (!quem[0] && !termina(s, " views") && !termina(s, " songs") && !termina(s, " audience")) snprintf(quem, nq, "%s", s);
    s = p ? p + sizeof SEP - 1 : NULL;
  }
}

static int faixa(const char *a, const char *b, LmpFaixa *f) {
  Trecho c;
  const char *p = a;
  char s[400];
  int k = 0;
  memset(f, 0, sizeof *f);
  if (js_texto(a, b, "musicVideoType", s, sizeof s)) f->clipe = (char)lmk_tipo_nome(s);
  if (!js_texto(a, b, "videoId", f->it.id, sizeof f->it.id) || !f->it.id[0]) return 0;
  for (; achar(p, b, "musicResponsiveListItemFlexColumnRenderer", &c); p = c.b, k++) {
    if (!k) { texto(c, f->it.titulo, sizeof f->it.titulo); continue; }
    texto(c, s, sizeof s);
    // The names between the bullets: the album has a page, the length is a clock, the
    // plays and the likes stay out, and the first one left is who sings.
    { int temAlb = !f->albId[0] && pagina(c.a, c.b, "MPRE", f->albId, sizeof f->albId);
      Trecho r;
      if (!f->artId[0]) pagina(c.a, c.b, "UC", f->artId, sizeof f->artId);
      if (temAlb && achar(c.a, c.b, "runs", &r))
        for (const char *q = js_array(c.a, c.b, "runs"); q && q < r.b; q = js_prox(js_fim(q))) {
          char id[40];
          if (pagina(q, js_fim(q), "MPRE", id, sizeof id)) js_texto(q, js_fim(q), "text", f->alb, sizeof f->alb);
        }
      for (char *q = s; q && *q; ) {
        char *x = strstr(q, " \xE2\x80\xA2 ");
        if (x) *x = 0;
        if (relogio(q)) f->it.duracao = relogio(q);
        else if (!f->it.canal[0] && strcmp(q, f->alb) && strcmp(q, "Song") && strcmp(q, "Video") &&
                 !termina(q, " plays") && !termina(q, " views") && !termina(q, " likes")) snprintf(f->it.canal, sizeof f->it.canal, "%.99s", q);
        q = x ? x + 5 : NULL;
      } }
  }
  if (achar(a, b, "musicResponsiveListItemFixedColumnRenderer", &c)) { texto(c, s, sizeof s); if (relogio(s)) f->it.duracao = relogio(s); }
  { Trecho t; if (achar(a, b, "thumbnail", &t)) capa(t.a, t.b, f->it.capa, sizeof f->it.capa); }
  if (f->artId[0]) snprintf(f->it.canalUrl, sizeof f->it.canalUrl, "https://www.youtube.com/channel/%s", f->artId);
  return f->it.titulo[0] != 0;
}
static int cartao(const char *a, const char *b, int linha, LmpCartao *c) {
  Trecho t;
  char s[300] = "";
  memset(c, 0, sizeof *c);
  c->tipo = 'd';
  if (pagina(a, b, "MPRE", c->id, sizeof c->id)) c->tipo = 'd';
  else if (pagina(a, b, "VL", c->id, sizeof c->id)) c->tipo = 'p';
  else if (pagina(a, b, "UC", c->id, sizeof c->id)) c->tipo = 'a';
  else return 0;
  if (linha) {
    const char *p = a;
    for (int k = 0; k < 2 && achar(p, b, "musicResponsiveListItemFlexColumnRenderer", &t); k++, p = t.b) {
      if (!k) texto(t, c->tit, sizeof c->tit); else texto(t, s, sizeof s);
    }
  } else { textoDe(a, b, "title", c->tit, sizeof c->tit); textoDe(a, b, "subtitle", s, sizeof s); }
  { char tp = c->tipo; miolo(s, &tp, &c->ano, c->quem, sizeof c->quem); if (c->tipo == 'd' && (tp == 's' || tp == 'e')) c->tipo = tp; }
  capa(a, b, c->capa, sizeof c->capa);
  return c->tit[0] != 0;
}
static void lerFaixas(const char *a, const char *b, LmpPagina *o, int max) {
  Trecho t;
  LmpFaixa f, *v;
  if (!(v = realloc(o->fx, sizeof *v * (size_t)(o->nFx + max)))) return;
  o->fx = v;
  for (int k = 0; k < max && achar(a, b, "musicResponsiveListItemRenderer", &t); a = t.b)
    if (faixa(t.a, t.b, &f)) { o->fx[o->nFx++] = f; k++; }
  if (!o->nFx) { free(o->fx); o->fx = NULL; }
  else if ((v = realloc(o->fx, sizeof *v * (size_t)o->nFx)) != NULL) o->fx = v;
}
static void lerCartoes(const char *a, const char *b, int linha, LmpPagina *o, int fil) {
  Trecho t;
  LmpCartao c, *v = o->ct[fil] ? NULL : malloc(sizeof *v * LMP_CT), *w;
  int n = 0;
  if (!v) return;
  for (; n < LMP_CT && achar(a, b, linha ? "musicResponsiveListItemRenderer" : "musicTwoRowItemRenderer", &t); a = t.b)
    if (cartao(t.a, t.b, linha, &c)) v[n++] = c;
  if (!n) { free(v); return; }
  w = realloc(v, sizeof *v * (size_t)n);
  o->ct[fil] = w ? w : v; o->nCt[fil] = n;
}

void lmp_liberar(LmpPagina *p) {
  if (!p) return;
  free(p->fx);
  for (int i = 0; i < LMP_FILEIRAS; i++) free(p->ct[i]);
  memset(p, 0, sizeof *p);
}
static int temAlgo(const LmpPagina *o) { return o->nFx || o->nCt[0] || o->nCt[1] || o->nCt[2]; }

static void artista(const char *a, const char *b, LmpPagina *o) {
  Trecho h, t;
  char s[80];
  o->tipo = 'a';
  if (!achar(a, b, "musicImmersiveHeaderRenderer", &h) && !achar(a, b, "musicVisualHeaderRenderer", &h)) return;
  textoDe(h.a, h.b, "title", o->nome, sizeof o->nome);
  capa(h.a, h.b, o->foto, sizeof o->foto);
  textoDe(h.a, h.b, "monthlyListenerCount", s, sizeof s);
  if (termina(s, " monthly audience") || termina(s, " monthly listeners")) snprintf(o->ouvintes, sizeof o->ouvintes, "%.*s", (int)strcspn(s, " "), s);
  if (achar(a, b, "musicShelfRenderer", &t)) {
    Trecho e;
    lerFaixas(t.a, t.b, o, 20);
    if (achar(t.a, t.b, "bottomEndpoint", &e)) pagina(e.a, e.b, "VL", o->maisFx, sizeof o->maisFx);
  }
  for (int i = 0; i < o->nFx; i++) if (!o->fx[i].it.canal[0]) snprintf(o->fx[i].it.canal, sizeof o->fx[i].it.canal, "%.99s", o->nome);
  for (const char *p = a; achar(p, b, "musicCarouselShelfRenderer", &t); p = t.b) {
    Trecho cab, e;
    char tit[80] = "";
    int fil;
    if (!achar(t.a, t.b, "header", &cab)) continue;
    achar(cab.a, cab.b, "musicCarouselShelfBasicHeaderRenderer", &cab);   // the title is inside this one, when it comes
    textoDe(cab.a, cab.b, "title", tit, sizeof tit);
    fil = !strcmp(tit, "Albums") ? LMP_ALBUNS : !strncmp(tit, "Singles", 7) ? LMP_SINGLES : !strcmp(tit, "Fans might also like") ? LMP_PARECIDOS : -1;
    if (fil < 0) continue;
    lerCartoes(t.a, t.b, 0, o, fil);
    if (fil != LMP_PARECIDOS) for (int i = 0; i < o->nCt[fil]; i++) if (!o->ct[fil][i].quem[0]) snprintf(o->ct[fil][i].quem, sizeof o->ct[fil][i].quem, "%.99s", o->nome);
    if (fil != LMP_PARECIDOS && achar(cab.a, cab.b, "browseEndpoint", &e)) {
      char id[80] = "", pr[110] = "";
      js_texto(e.a, e.b, "browseId", id, sizeof id); js_texto(e.a, e.b, "params", pr, sizeof pr);
      if (id[0] && pr[0]) snprintf(o->mais[fil], sizeof o->mais[fil], "%s\t%s", id, pr);
    }
  }
}
static void disco(const char *a, const char *b, LmpPagina *o) {
  Trecho h;
  char s[200] = "";
  o->tipo = o->id[0] == 'V' ? 'p' : 'd';
  if (achar(a, b, "musicResponsiveHeaderRenderer", &h)) {
    textoDe(h.a, h.b, "title", o->nome, sizeof o->nome);
    textoDe(h.a, h.b, "subtitle", s, sizeof s);
    { char x[100] = ""; miolo(s, &o->tipo, &o->ano, x, sizeof x); }
    textoDe(h.a, h.b, "straplineTextOne", o->quem, sizeof o->quem);
    { Trecho t; if (achar(h.a, h.b, "straplineTextOne", &t)) pagina(t.a, t.b, "UC", o->quemId, sizeof o->quemId); }
    { Trecho t; if (achar(h.a, h.b, "thumbnail", &t)) capa(t.a, t.b, o->foto, sizeof o->foto); }
  }
  // A playlist has suggestions below: only its own songs count.
  { Trecho t;
    if (achar(a, b, "musicPlaylistShelfRenderer", &t) || achar(a, b, "musicShelfRenderer", &t)) lerFaixas(t.a, t.b, o, LMP_FX); }
  if (o->tipo != 'p') for (int i = 0; i < o->nFx; i++) {
    LmpFaixa *f = &o->fx[i];
    if (!f->it.canal[0]) snprintf(f->it.canal, sizeof f->it.canal, "%s", o->quem);
    if (!f->artId[0]) snprintf(f->artId, sizeof f->artId, "%s", o->quemId);
    if (f->artId[0]) snprintf(f->it.canalUrl, sizeof f->it.canalUrl, "https://www.youtube.com/channel/%s", f->artId);
    if (!f->it.capa[0]) snprintf(f->it.capa, sizeof f->it.capa, "%s", o->foto);
    snprintf(f->alb, sizeof f->alb, "%.119s", o->nome);
    snprintf(f->albId, sizeof f->albId, "%.31s", o->id);
  }
}
int lmp_ler(const char *json, const char *id, LmpPagina *o) {
  const char *fim;
  memset(o, 0, sizeof *o);
  if (!json || !json[0]) return 0;
  fim = json + strlen(json);
  snprintf(o->id, sizeof o->id, "%s", id);
  o->tipo = 'l';
  if (id[0] == '?') { if (id[1] == 's' || id[1] == 'v') lerFaixas(json, fim, o, 20); else lerCartoes(json, fim, 1, o, 0); }
  else if (!strncmp(id, "MPRE", 4) || !strncmp(id, "VL", 2)) disco(json, fim, o);
  else if (!strncmp(id, "UC", 2) && !strchr(id, '\t')) artista(json, fim, o);
  else lerCartoes(json, fim, 0, o, 0);
  if (!temAlgo(o)) { lmp_liberar(o); return 0; }
  return 1;
}
long lmp_duracao(const LmpPagina *p) { long s = 0; for (int i = 0; p && i < p->nFx; i++) s += p->fx[i].it.duracao > 0 ? p->fx[i].it.duracao : 0; return s; }

// --- asking ------------------------------------------------------------------------
static void escapar(const char *s, char *d, size_t n) {
  size_t k = 0;
  for (; *s && k + 7 < n; s++) {
    unsigned char c = (unsigned char)*s;
    if (c == '"' || c == '\\') { d[k++] = '\\'; d[k++] = (char)c; }
    else if (c < 32) d[k++] = ' ';
    else d[k++] = (char)c;
  }
  d[k] = 0;
}
size_t lmp_corpo(const char *id, const char *pais, char *metodo, size_t nm, char *d, size_t n) {
  char a[400], par[160] = "";
  const char *chave = "browseId", *t;
  int k;
  if (id[0] == '?') {
    chave = "query";
    snprintf(par, sizeof par, ",\"params\":\"%s\"", id[1] == 's' ? "EgWKAQIIAWoKEAkQBRAKEAMQBA%3D%3D" : id[1] == 'v' ? "EgWKAQIQAWoKEAkQChAFEAMQBA%3D%3D" : id[1] == 'd' ? "EgWKAQIYAWoKEAkQChAFEAMQBA%3D%3D"
             : id[1] == 'a' ? "EgWKAQIgAWoKEAkQChAFEAMQBA%3D%3D" : "EgeKAQQoADgBagwQDhAKEAMQBRAJEAQ%3D");
    escapar(strlen(id) > 3 ? id + 3 : "", a, sizeof a);
  } else if (!strcmp(id, "novos")) snprintf(a, sizeof a, "FEmusic_new_releases_albums");
  else if ((t = strchr(id, '\t')) != NULL) {
    char p[130];
    snprintf(a, sizeof a, "%.*s", (int)(t - id), id);
    escapar(t + 1, p, sizeof p);
    snprintf(par, sizeof par, ",\"params\":\"%s\"", p);
  } else escapar(id, a, sizeof a);
  snprintf(metodo, nm, "%s", id[0] == '?' ? "search" : "browse");
  k = snprintf(d, n, "{\"context\":{\"client\":{\"clientName\":\"WEB_REMIX\",\"clientVersion\":\"1.20241202.01.00\",\"hl\":\"en\",\"gl\":\"%s\"}},\"%s\":\"%s\"%s}",
               pais && strlen(pais) == 2 ? pais : "US", chave, a, par);
  return k > 0 && (size_t)k < n ? (size_t)k : 0;
}

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static struct { char id[300]; int estado; unsigned uso, quando; LmpPagina *p, *novo; } cache[LMP_CACHE];
static unsigned conta;
typedef struct { char id[300], pais[8]; } Pedido;
#define ESPERA_ERRO 30u   // seconds before a page that failed is asked for by itself again
// A page that gives its place away may still be on the screen: it goes two lmp_passo later.
static LmpPagina *lixo[2][32]; static int nLixo[2];
static void jogar(LmpPagina *p) { if (p) lixo[0][nLixo[0]++] = p; }

static void *fio(void *a) {
  static const char *const CAB[] = { "Content-Type: application/json", "Origin: https://music.youtube.com", "Referer: https://music.youtube.com/", NULL };
  Pedido *p = a;
  LmpPagina *o = calloc(1, sizeof *o);
  char m[16], url[96], c[900], *j = NULL;
  int st = 0, ok = 0, ficou = 0, n = 0;
  if (o && lmp_corpo(p->id, p->pais, m, sizeof m, c, sizeof c)) {
    snprintf(url, sizeof url, "https://music.youtube.com/youtubei/v1/%s?prettyPrint=false", m);
    j = rede_postar_st(url, 20, CAB, c, &st);
    ok = st == 200 && lmp_ler(j, p->id, o);
    n = ok ? o->nFx : 0;
    for (int i = 0; i < n; i++) lmk_saber(o->fx[i].it.id, o->fx[i].clipe);
  }
  free(j);
  pthread_mutex_lock(&trava);
  for (int i = 0; i < LMP_CACHE && !ficou; i++) if (cache[i].estado == LT_CARREGANDO && !strcmp(cache[i].id, p->id)) {
    // An answer without anything in it is an answer: "nothing found".
    if (ok || (st == 200 && p->id[0] == '?')) { snprintf(o->id, sizeof o->id, "%s", p->id); if (!ok) o->tipo = 'l'; cache[i].novo = o; ficou = 1; }
    else { cache[i].estado = LT_ERRO; cache[i].quando = (unsigned)time(NULL); }
    break;
  }
  pthread_mutex_unlock(&trava);
  printf("[legacymusic] page %.4s: http %d, %d song(s)\n", p->id, st, n);   // never the words searched
  fflush(stdout);
  if (!ficou && o) { lmp_liberar(o); free(o); }
  free(p);
  return NULL;
}
static int lugar(const char *id) { for (int i = 0; i < LMP_CACHE; i++) if (cache[i].id[0] && !strcmp(cache[i].id, id)) return i; return -1; }
void lmp_pedir(const char *id) {
  int k;
  Pedido *p;
  pthread_t t;
  char pais[24];
  const char *arroba;
  if (!id || !id[0]) return;
  pthread_mutex_lock(&trava);
  k = lugar(id);
  if (k >= 0) {
    cache[k].uso = ++conta;
    if (cache[k].estado == LT_PRONTO || cache[k].estado == LT_CARREGANDO || (cache[k].estado == LT_ERRO && (unsigned)time(NULL) - cache[k].quando < ESPERA_ERRO)) { pthread_mutex_unlock(&trava); return; }
  } else {
    for (int i = 0; i < LMP_CACHE; i++) if (cache[i].estado != LT_CARREGANDO && (k < 0 || cache[i].uso < cache[k].uso)) k = i;
    if (k < 0 || nLixo[0] + 2 > 32) { pthread_mutex_unlock(&trava); return; }   // ten at once: the page asks again
  }
  jogar(cache[k].p); jogar(cache[k].novo);
  memset(&cache[k], 0, sizeof cache[k]);
  snprintf(cache[k].id, sizeof cache[k].id, "%s", id);
  cache[k].uso = ++conta; cache[k].estado = LT_CARREGANDO;
  pthread_mutex_unlock(&trava);
  if ((p = calloc(1, sizeof *p)) != NULL) {
    snprintf(p->id, sizeof p->id, "%s", id);
    legacytube_acao_pais("x", LT_MUSICA, pais, sizeof pais);   // "x@PH" chosen, "x@~BR" found out
    arroba = strchr(pais, '@');
    if (arroba) { arroba += arroba[1] == '~' ? 2 : 1; snprintf(p->pais, sizeof p->pais, "%.2s", arroba); }
    if (!pthread_create(&t, NULL, fio, p)) { pthread_detach(t); return; }
    free(p);
  }
  pthread_mutex_lock(&trava); cache[k].estado = LT_ERRO; cache[k].quando = (unsigned)time(NULL); pthread_mutex_unlock(&trava);
}
void lmp_repetir(const char *id) {
  int k;
  pthread_mutex_lock(&trava); k = lugar(id); if (k >= 0 && cache[k].estado == LT_ERRO) cache[k].quando = (unsigned)time(NULL) - ESPERA_ERRO; pthread_mutex_unlock(&trava);
  lmp_pedir(id);
}
int lmp_estado(const char *id) {
  int k, e;
  pthread_mutex_lock(&trava); k = lugar(id); e = k < 0 ? LT_PARADO : cache[k].estado; pthread_mutex_unlock(&trava);
  return e;
}
const LmpPagina *lmp_pagina(const char *id) {
  int k = lugar(id);   // ids change only on this thread
  if (k < 0 || !cache[k].p) return NULL;
  cache[k].uso = ++conta;
  return cache[k].p;
}
void lmp_passo(void) {
  for (int i = 0; i < nLixo[1]; i++) { lmp_liberar(lixo[1][i]); free(lixo[1][i]); }
  memcpy(lixo[1], lixo[0], sizeof lixo[0]); nLixo[1] = nLixo[0]; nLixo[0] = 0;
  pthread_mutex_lock(&trava);
  for (int i = 0; i < LMP_CACHE; i++) if (cache[i].novo) { cache[i].p = cache[i].novo; cache[i].novo = NULL; cache[i].estado = LT_PRONTO; }
  pthread_mutex_unlock(&trava);
}
