// See arquivos.h.
#include "arquivos.h"
#include "js.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned arq_hash(const char *s) { unsigned h = 2166136261u; for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u; return h; }
static void aparar(char *s) {
  char *d = s;
  size_t n;
  while (*s == ' ' || *s == '-' || *s == '.') s++;
  memmove(d, s, strlen(s) + 1);
  for (n = strlen(d); n && (d[n - 1] == ' ' || d[n - 1] == '-' || d[n - 1] == '(' || d[n - 1] == '[' || d[n - 1] == ','); ) d[--n] = 0;
}
// Where the description of the copy begins: nothing after it is part of the title.
static const char *const COPIA[] = { "2160p", "1080p", "1080i", "720p", "576p", "480p", "4k", "uhd", "bluray", "blu-ray", "brrip", "bdrip", "bdremux", "webrip", "web-dl", "webdl", "web", "hdtv", "hdrip", "dvdrip", "dvd", "remux", "x264", "x265", "h264", "h265", "hevc", "avc", "hdr", "hdr10", "dv", "xvid", "divx", "10bit", "proper", "repack", "extended", "unrated", "multi", "dual", "dublado", "legendado", "aac", "ac3", "dts", "amzn", "nf", "dsnp", "atvp", "hmax" };
static int ehCopia(const char *p, size_t n) { for (size_t i = 0; i < sizeof COPIA / sizeof *COPIA; i++) if (strlen(COPIA[i]) == n && !strncasecmp(COPIA[i], p, n)) return 1; return 0; }
static int num(const char **p, int max) { int v = 0, k = 0; while (k < max && isdigit((unsigned char)**p)) { v = v * 10 + *(*p)++ - '0'; k++; } return k ? v : -1; }
static int episodio(const char *s, size_t *onde, int *t, int *e) {      // S01E04, s1 e4, 1x04
  for (size_t i = 0; s[i]; i++) {
    const char *p = s + i;
    int a, b;
    if (i && isalnum((unsigned char)s[i - 1])) continue;
    if ((*p == 'S' || *p == 's' || *p == 'T' || *p == 't') && isdigit((unsigned char)p[1])) {
      p++; a = num(&p, 4); while (*p == ' ' || *p == '-') p++;
      if ((*p == 'E' || *p == 'e') && (p[1] == ' ' || isdigit((unsigned char)p[1]))) { p++; if (*p == 'p' || *p == 'P') p++; while (*p == ' ') p++; if ((b = num(&p, 4)) >= 0) { *onde = i; *t = a; *e = b; return 1; } }
    } else if (isdigit((unsigned char)*p)) {
      a = num(&p, 2);
      if ((*p == 'x' || *p == 'X') && isdigit((unsigned char)p[1]) && isdigit((unsigned char)p[2])) { p++; b = num(&p, 3); if (!isalnum((unsigned char)*p)) { *onde = i; *t = a; *e = b; return 1; } }
    }
  }
  return 0;
}
static int pastaDeTemporada(const char *p, int *t) {                     // "Season 1", "Temporada 01", "S01"
  static const char *const N[] = { "season", "temporada", "staffel", "saison", "stagione", "series", "s" };
  for (size_t i = 0; i < sizeof N / sizeof *N; i++) {
    size_t n = strlen(N[i]);
    if (!strncasecmp(p, N[i], n)) { const char *q = p + n; int v; while (*q == ' ' || *q == '.' || *q == '_') q++; if ((v = num(&q, 3)) >= 0 && !isalnum((unsigned char)*q)) { *t = v; return 1; } }
  }
  return 0;
}
static void limpo(const char *s, char *d, size_t n) {   // dots and underscores are spaces; a group in front goes away
  size_t k = 0;
  while (*s == '[') { const char *f = strchr(s, ']'); if (!f || !f[1]) break; s = f + 1; while (*s == ' ' || *s == '_' || *s == '.') s++; }
  for (; *s && k + 1 < n; s++) { char c = *s == '.' || *s == '_' ? ' ' : *s; if (c == ' ' && k && d[k - 1] == ' ') continue; d[k++] = c; }
  d[k] = 0;
}
static void cortar(char *s, ArqNome *r, int soTitulo) {  // the year and the words about the copy leave the title
  size_t fim = strlen(s), ano = 0;
  for (size_t i = 0; s[i]; ) {
    size_t n;
    while (s[i] && !isalnum((unsigned char)s[i]) && (unsigned char)s[i] < 128) i++;
    for (n = 0; isalnum((unsigned char)s[i + n]) || (unsigned char)s[i + n] > 127 || s[i + n] == '-' || s[i + n] == '\''; n++) {}
    if (!n) break;
    if (n == 4 && (!strncmp(s + i, "19", 2) || !strncmp(s + i, "20", 2)) && isdigit((unsigned char)s[i + 2]) && isdigit((unsigned char)s[i + 3]) && i > 0) { ano = i; r->ano = atoi(s + i); }
    else if (i > 0 && ehCopia(s + i, n)) { fim = i; break; }
    i += n;
  }
  if (!soTitulo) { const char *q = s; static const struct { const char *s; int a; } A[] = { { "2160", 2160 }, { "4K", 2160 }, { "4k", 2160 }, { "UHD", 2160 }, { "1080", 1080 }, { "720", 720 }, { "576", 576 }, { "480", 480 } }; for (size_t i = 0; i < sizeof A / sizeof *A && !r->alt; i++) if (strstr(q, A[i].s)) r->alt = A[i].a; }
  if (ano && ano < fim) fim = ano;
  s[fim] = 0;
  aparar(s);
}
void arq_nome(const char *arquivo, const char *pastas, ArqNome *r) {
  char s[300], p1[140] = "", p2[140] = "";
  const char *pt = strrchr(arquivo, '.'), *b;
  size_t onde = 0;
  int grupo = arquivo[0] == '[', tPasta = -1;
  memset(r, 0, sizeof *r);
  { char a[300]; size_t n = pt ? (size_t)(pt - arquivo) : strlen(arquivo); if (n >= sizeof a) n = sizeof a - 1; memcpy(a, arquivo, n); a[n] = 0; limpo(a, s, sizeof s); }
  if (pastas && pastas[0]) {                       // the two folders above
    char a[400]; snprintf(a, sizeof a, "%s", pastas);
    { char *q = strrchr(a, '/'); limpo(q ? q + 1 : a, p1, sizeof p1); if (q) { *q = 0; q = strrchr(a, '/'); limpo(q ? q + 1 : a, p2, sizeof p2); } }
    if (pastaDeTemporada(p1, &tPasta)) snprintf(p1, sizeof p1, "%s", p2);
  }
  { char alto[300]; ArqNome z = { { 0 }, 0, 0, 0, 0 }; snprintf(alto, sizeof alto, "%s", s); cortar(alto, &z, 0); r->alt = z.alt; }
  if (episodio(s, &onde, &r->t, &r->e)) {
    s[onde] = 0;
    if (!r->t) r->t = 0;
  } else if (grupo && (b = strstr(s, " - ")) && isdigit((unsigned char)b[3])) {   // "[Group] Show - 05 [1080p]"
    const char *q = b + 3; r->e = num(&q, 4); r->t = tPasta > 0 ? tPasta : 1; s[b - s] = 0;
  } else if (tPasta >= 0 && isdigit((unsigned char)s[0])) {                       // "Season 1/04 - The name"
    const char *q = s; r->e = num(&q, 3); r->t = tPasta; s[0] = 0;
  } else if (tPasta >= 0 && (b = strstr(s, "pisod")) && (b = strpbrk(b, "0123456789"))) { const char *q = b; r->e = num(&q, 3); r->t = tPasta; s[0] = 0; }
  if (r->e > 0 && !r->t) r->t = tPasta > 0 ? tPasta : 1;
  cortar(s, r, 1);
  if (!s[0] || (r->e > 0 && p1[0] && strlen(s) < 3)) { snprintf(s, sizeof s, "%s", p1); cortar(s, r, 1); }
  if (!s[0]) { limpo(arquivo, s, sizeof s); }
  snprintf(r->titulo, sizeof r->titulo, "%.139s", s);
}
static void chaveDe(const ArqNome *n, char *d, size_t t) {
  char a[140]; size_t k = 0;
  for (const char *s = n->titulo; *s && k + 1 < sizeof a; s++) { unsigned char c = (unsigned char)*s; if (isalnum(c) || c > 127) a[k++] = (char)tolower(c); }
  a[k] = 0;
  if (n->e > 0) snprintf(d, t, "s|%s", a); else snprintf(d, t, "m|%s|%d", a, n->ano);
}
static int porObra(const void *a, const void *b) {
  const ArqVideo *x = a, *y = b;
  int c = strcasecmp(x->n.titulo, y->n.titulo);
  if (c) return c;
  if ((x->n.e > 0) != (y->n.e > 0)) return x->n.e > 0 ? 1 : -1;
  if (x->n.ano != y->n.ano && !(x->n.e > 0)) return x->n.ano - y->n.ano;
  return x->n.t != y->n.t ? x->n.t - y->n.t : x->n.e - y->n.e;
}
static char *copia(const char *s) { size_t n = strlen(s) + 1; char *d = malloc(n); if (d) memcpy(d, s, n); return d; }
int arq_ler(const char *json, ArqLista *l) {
  int cap = 0;
  arq_soltar(l);
  for (const char *b = js_array(json, NULL, "itens"); b; b = js_prox(js_fim(b))) {
    const char *f = js_fim(b);
    char n[300] = "", u[1400] = "", p[500] = "";
    ArqVideo *v;
    if (l->nv == cap) { ArqVideo *m = realloc(l->v, sizeof *m * (size_t)(cap = cap ? cap * 2 : 64)); if (!m) break; l->v = m; }
    v = &l->v[l->nv]; memset(v, 0, sizeof *v);
    js_texto(b, f, "n", n, sizeof n); js_texto(b, f, "u", u, sizeof u); js_texto(b, f, "p", p, sizeof p);
    if (!n[0] || !u[0]) continue;
    arq_nome(n, p, &v->n); v->tam = (long long)js_num(b, f, "t", 0); v->id = arq_hash(u);
    if (!(v->url = copia(u)) || !(v->arquivo = copia(n))) { free(v->url); break; }
    l->nv++;
  }
  if (!l->nv) return 0;
  qsort(l->v, (size_t)l->nv, sizeof *l->v, porObra);
  if (!(l->o = calloc((size_t)l->nv, sizeof *l->o))) { l->no = 0; return 0; }
  for (int i = 0; i < l->nv; i++) {
    char c[150];
    ArqObra *o = l->no ? &l->o[l->no - 1] : NULL;
    chaveDe(&l->v[i].n, c, sizeof c);
    if (!o || strcmp(o->chave, c)) {
      o = &l->o[l->no++];
      snprintf(o->chave, sizeof o->chave, "%s", c); snprintf(o->titulo, sizeof o->titulo, "%s", l->v[i].n.titulo);
      o->tipo = l->v[i].n.e > 0 ? 's' : 'm'; o->ano = l->v[i].n.ano; o->prim = i;
    }
    o->n++; l->v[i].obra = l->no - 1;
    if (l->v[i].n.alt > o->alt) o->alt = l->v[i].n.alt;
  }
  return l->no;
}
void arq_soltar(ArqLista *l) { for (int i = 0; i < l->nv; i++) { free(l->v[i].url); free(l->v[i].arquivo); } free(l->v); free(l->o); memset(l, 0, sizeof *l); }
