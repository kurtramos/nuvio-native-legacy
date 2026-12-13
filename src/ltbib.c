// Ver ltbib.h.
#include "ltbib.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void ltbib_zerar(LtBib *b) {
  memset(b, 0, sizeof *b);
  b->qualidade = 1080;
  b->autoplay = 1;
  b->velocidade = 100;
  b->legendas = 1;
}

// Copia um campo para o arquivo: TAB, CR e LF viram espaco.
static void campo(char *d, size_t n, const char *s) {
  size_t i = 0;
  for (; s && *s && i + 1 < n; s++) d[i++] = (*s == '\t' || *s == '\n' || *s == '\r') ? ' ' : *s;
  if (n) d[i] = 0;
}

// Parte `linha` (ja sem '\n') nos TABs, no lugar. Devolve quantos campos.
static int partir(char *linha, char **f, int max) {
  int n = 0;
  char *p = linha;
  while (n < max) {
    char *t = strchr(p, '\t');
    f[n++] = p;
    if (!t) break;
    *t = 0;
    p = t + 1;
  }
  return n;
}

static int lerEntrada(LtbEntrada *e, char **f, int n) {
  if (n < 11 || !f[2][0]) return 0;
  memset(e, 0, sizeof *e);
  e->modo = atoi(f[1]) == LT_MUSICA ? LT_MUSICA : LT_VIDEOS;
  snprintf(e->it.id, sizeof e->it.id, "%s", f[2]);
  e->pos = strtod(f[3], NULL);
  e->dur = strtod(f[4], NULL);
  e->quando = strtoll(f[5], NULL, 10);
  e->it.duracao = strtol(f[6], NULL, 10);
  snprintf(e->it.titulo, sizeof e->it.titulo, "%s", f[7]);
  snprintf(e->it.canal, sizeof e->it.canal, "%s", f[8]);
  snprintf(e->it.canalUrl, sizeof e->it.canalUrl, "%s", f[9]);
  snprintf(e->it.capa, sizeof e->it.capa, "%s", f[10]);
  return 1;
}

void ltbib_ler(LtBib *b, const char *texto) {
  char *copia, *s;
  ltbib_zerar(b);
  if (!texto || !(copia = strdup(texto))) return;
  for (s = copia; s && *s;) {
    char *fim = strchr(s, '\n'), *f[12];
    int n;
    if (fim) *fim = 0;
    { size_t l = strlen(s); if (l && s[l - 1] == '\r') s[l - 1] = 0; }
    n = partir(s, f, 12);
    if (n >= 2 && !strcmp(f[0], "q")) {
      int q = atoi(f[1]);
      b->qualidade = q == 720 || q == 480 ? q : 1080;
    } else if (n >= 2 && !strcmp(f[0], "a")) {
      b->autoplay = atoi(f[1]) ? 1 : 0;
    } else if (n >= 2 && !strcmp(f[0], "v")) {
      int v = atoi(f[1]);
      b->velocidade = v >= 50 && v <= 300 ? v : 100;
    } else if (n >= 2 && !strcmp(f[0], "l")) {
      b->legendas = atoi(f[1]) ? 1 : 0;
    } else if (n >= 2 && !strcmp(f[0], "s") && f[1][0] && b->nSubs < LTB_SUBS) {
      LtbCanal *c = &b->subs[b->nSubs++];
      snprintf(c->url, sizeof c->url, "%s", f[1]);
      snprintf(c->nome, sizeof c->nome, "%s", n > 2 ? f[2] : "");
      snprintf(c->avatar, sizeof c->avatar, "%s", n > 3 ? f[3] : "");
      c->conta = n > 4 && !strcmp(f[4], "c");
    } else if (n >= 2 && !strcmp(f[0], "w")) {
      ltbib_palavra_add(b, f[1]);
    } else if (n >= 2 && !strcmp(f[0], "x")) {
      ltbib_bloq_add(b, f[1], n > 2 ? f[2] : "");
    } else if (n >= 2 && !strcmp(f[0], "t")) {
      snprintf(b->abas, sizeof b->abas, "%s", f[1]);
    } else if (!strcmp(f[0], "h") && b->nHist < LTB_HIST) {
      if (lerEntrada(&b->hist[b->nHist], f, n)) b->nHist++;
    } else if (!strcmp(f[0], "d") && b->nDepois < LTB_DEPOIS) {
      if (lerEntrada(&b->depois[b->nDepois], f, n)) b->nDepois++;
    }
    s = fim ? fim + 1 : NULL;
  }
  free(copia);
}

static size_t escreverEntrada(char *d, size_t n, char tipo, const LtbEntrada *e) {
  char tit[200], can[100], url[160], capa[600];
  campo(tit, sizeof tit, e->it.titulo);
  campo(can, sizeof can, e->it.canal);
  campo(url, sizeof url, e->it.canalUrl);
  campo(capa, sizeof capa, e->it.capa);
  return (size_t)snprintf(d, n, "%c\t%d\t%s\t%.0f\t%.0f\t%lld\t%ld\t%s\t%s\t%s\t%s\n", tipo, e->modo, e->it.id,
                          e->pos, e->dur, e->quando, e->it.duracao, tit, can, url, capa);
}

char *ltbib_texto(const LtBib *b) {
  // Por registro: os campos inteiros + numeros cabem em 1400 / 600 bytes.
  size_t cap = 96 + (size_t)(b->nHist + b->nDepois) * 1400 + (size_t)b->nSubs * 600 +
               (size_t)b->nPalavras * (LTB_PALAVRA_MAX + 4) + (size_t)b->nBloq * 270, k = 0;
  char *r = malloc(cap);
  if (!r) return NULL;
  k += (size_t)snprintf(r + k, cap - k, "q\t%d\n", b->qualidade ? b->qualidade : 1080);
  // So o que difere do padrao: o arquivo de quem nunca mexeu fica igual (o
  // LegaSync nao ve mudanca) e a TV com versao velha ignora estas linhas.
  if (!b->autoplay) k += (size_t)snprintf(r + k, cap - k, "a\t0\n");
  if (b->velocidade && b->velocidade != 100) k += (size_t)snprintf(r + k, cap - k, "v\t%d\n", b->velocidade);
  if (!b->legendas) k += (size_t)snprintf(r + k, cap - k, "l\t0\n");
  for (int i = 0; i < b->nSubs; i++) {
    char url[160], nome[100], av[300];
    campo(url, sizeof url, b->subs[i].url);
    campo(nome, sizeof nome, b->subs[i].nome);
    campo(av, sizeof av, b->subs[i].avatar);
    k += (size_t)snprintf(r + k, cap - k, "s\t%s\t%s\t%s%s\n", url, nome, av, b->subs[i].conta ? "\tc" : "");
    if (k >= cap) k = cap - 1;
  }
  // Filtros do feed (antes do historico: uma TV velha ignora estas linhas).
  if (b->abas[0]) {
    char a[LTB_ABAS_MAX];
    campo(a, sizeof a, b->abas);
    k += (size_t)snprintf(r + k, cap - k, "t\t%s\n", a);
    if (k >= cap) k = cap - 1;
  }
  for (int i = 0; i < b->nPalavras && k + 1 < cap; i++) {
    char w[LTB_PALAVRA_MAX];
    campo(w, sizeof w, b->palavras[i]);
    k += (size_t)snprintf(r + k, cap - k, "w\t%s\n", w);
    if (k >= cap) k = cap - 1;
  }
  for (int i = 0; i < b->nBloq && k + 1 < cap; i++) {
    char url[160], nome[100];
    campo(url, sizeof url, b->bloq[i].url);
    campo(nome, sizeof nome, b->bloq[i].nome);
    k += (size_t)snprintf(r + k, cap - k, "x\t%s\t%s\n", url[0] ? url : "-", nome);
    if (k >= cap) k = cap - 1;
  }
  for (int i = 0; i < b->nHist && k + 1 < cap; i++) {
    k += escreverEntrada(r + k, cap - k, 'h', &b->hist[i]);
    if (k >= cap) k = cap - 1;
  }
  for (int i = 0; i < b->nDepois && k + 1 < cap; i++) {
    k += escreverEntrada(r + k, cap - k, 'd', &b->depois[i]);
    if (k >= cap) k = cap - 1;
  }
  return r;
}

// Tira o indice `i` de uma lista de entradas.
static void tirar(LtbEntrada *v, int *n, int i) {
  if (i < 0 || i >= *n) return;
  memmove(&v[i], &v[i + 1], sizeof *v * (size_t)(*n - i - 1));
  (*n)--;
}
static int achar(const LtbEntrada *v, int n, const char *id) {
  for (int i = 0; i < n; i++) if (!strcmp(v[i].it.id, id)) return i;
  return -1;
}
// Poe no topo (o mais velho cai quando a lista esta cheia).
static void noTopo(LtbEntrada *v, int *n, int max, const LtbEntrada *e) {
  if (*n >= max) *n = max - 1;
  memmove(&v[1], &v[0], sizeof *v * (size_t)*n);
  v[0] = *e;
  (*n)++;
}

void ltbib_hist_registrar(LtBib *b, int modo, const LtItem *it, double pos, double dur, long long quando) {
  LtbEntrada e;
  int i;
  if (!it || !it->id[0]) return;
  i = achar(b->hist, b->nHist, it->id);
  memset(&e, 0, sizeof e);
  e.modo = modo;
  e.it = *it;
  // Item que chegou sem detalhe (do feed, sem duracao) nao apaga o que ja havia.
  if (i >= 0) {
    if (!e.it.titulo[0]) snprintf(e.it.titulo, sizeof e.it.titulo, "%s", b->hist[i].it.titulo);
    if (!e.it.capa[0]) snprintf(e.it.capa, sizeof e.it.capa, "%s", b->hist[i].it.capa);
    if (e.it.duracao <= 0) e.it.duracao = b->hist[i].it.duracao;
    tirar(b->hist, &b->nHist, i);
  }
  e.pos = pos > 0 ? pos : 0;
  e.dur = dur > 0 ? dur : (double)e.it.duracao;
  e.quando = quando;
  noTopo(b->hist, &b->nHist, LTB_HIST, &e);
}

int ltbib_hist_remover(LtBib *b, const char *id) {
  int i = id ? achar(b->hist, b->nHist, id) : -1;
  tirar(b->hist, &b->nHist, i);
  return i >= 0;
}

const LtbEntrada *ltbib_hist_achar(const LtBib *b, const char *id) {
  int i = id ? achar(b->hist, b->nHist, id) : -1;
  return i >= 0 ? &b->hist[i] : NULL;
}

double ltbib_retomada(double pos, double dur) {
  if (pos < 30.0 || dur <= 0.0 || pos > dur - 30.0 || pos > dur * 0.95) return 0.0;
  return pos;
}

int ltbib_depois_tem(const LtBib *b, const char *id) {
  return id && achar(b->depois, b->nDepois, id) >= 0;
}

int ltbib_depois_alternar(LtBib *b, int modo, const LtItem *it, long long quando) {
  LtbEntrada e;
  int i;
  if (!it || !it->id[0]) return 0;
  i = achar(b->depois, b->nDepois, it->id);
  if (i >= 0) { tirar(b->depois, &b->nDepois, i); return 0; }
  memset(&e, 0, sizeof e);
  e.modo = modo; e.it = *it; e.quando = quando;
  noTopo(b->depois, &b->nDepois, LTB_DEPOIS, &e);
  return 1;
}

int ltbib_sub_tem(const LtBib *b, const char *url) {
  if (!url || !url[0]) return 0;
  for (int i = 0; i < b->nSubs; i++) if (!strcmp(b->subs[i].url, url)) return 1;
  return 0;
}

int ltbib_sub_alternar(LtBib *b, const char *url, const char *nome, const char *avatar) {
  if (!url || !url[0]) return 0;
  for (int i = 0; i < b->nSubs; i++)
    if (!strcmp(b->subs[i].url, url)) {
      memmove(&b->subs[i], &b->subs[i + 1], sizeof b->subs[0] * (size_t)(b->nSubs - i - 1));
      b->nSubs--;
      return 0;
    }
  if (b->nSubs >= LTB_SUBS) return 0;
  snprintf(b->subs[b->nSubs].url, sizeof b->subs[0].url, "%s", url);
  snprintf(b->subs[b->nSubs].nome, sizeof b->subs[0].nome, "%s", nome ? nome : "");
  snprintf(b->subs[b->nSubs].avatar, sizeof b->subs[0].avatar, "%s", avatar ? avatar : "");
  b->subs[b->nSubs].conta = 0;
  b->nSubs++;
  return 1;
}

char *ltbib_subs_urls(const LtBib *b) {
  size_t cap = 1 + (size_t)b->nSubs * 162, k = 0;
  char *r = malloc(cap);
  if (!r) return NULL;
  r[0] = 0;
  for (int i = 0; i < b->nSubs; i++)
    k += (size_t)snprintf(r + k, cap - k, "%s%s", i ? "\n" : "", b->subs[i].url);
  return r;
}

int ltbib_qualidade_proxima(int q) {
  return q == 1080 ? 720 : q == 720 ? 480 : 1080;
}

int ltbib_vazia(const LtBib *b) {
  return !b->nHist && !b->nDepois && !b->nSubs && b->qualidade == 1080 && b->autoplay &&
         (b->velocidade == 100 || !b->velocidade) && b->legendas &&
         !b->nPalavras && !b->nBloq && !b->abas[0];
}

// --- filtros do feed ---------------------------------------------------------
// Aparar espacos nas pontas (e TAB/quebra viram espaco, como no arquivo).
static void aparado(char *d, size_t n, const char *s) {
  size_t l;
  while (s && (*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r')) s++;
  campo(d, n, s ? s : "");
  l = strlen(d);
  while (l && d[l - 1] == ' ') d[--l] = 0;
}

int ltbib_palavra_add(LtBib *b, const char *p) {
  char w[LTB_PALAVRA_MAX];
  aparado(w, sizeof w, p);
  if (!w[0] || b->nPalavras >= LTB_PALAVRAS) return 0;
  for (int i = 0; i < b->nPalavras; i++) if (!strcmp(b->palavras[i], w)) return 0;
  snprintf(b->palavras[b->nPalavras++], LTB_PALAVRA_MAX, "%s", w);
  return 1;
}

int ltbib_palavra_tirar(LtBib *b, int i) {
  if (i < 0 || i >= b->nPalavras) return 0;
  memmove(b->palavras[i], b->palavras[i + 1], LTB_PALAVRA_MAX * (size_t)(b->nPalavras - i - 1));
  b->nPalavras--;
  return 1;
}

int ltbib_bloq_tem(const LtBib *b, const char *url, const char *nome) {
  for (int i = 0; i < b->nBloq; i++) {
    const LtbBloq *c = &b->bloq[i];
    if (url && url[0] && c->url[0] && !strcmp(c->url, url)) return 1;
    if ((!c->url[0] || !url || !url[0]) && nome && nome[0] && c->nome[0] && !strcmp(c->nome, nome)) return 1;
  }
  return 0;
}

int ltbib_bloq_add(LtBib *b, const char *url, const char *nome) {
  char u[160], nm[100];
  aparado(u, sizeof u, url);
  if (!strcmp(u, "-")) u[0] = 0;
  aparado(nm, sizeof nm, nome);
  if ((!u[0] && !nm[0]) || b->nBloq >= LTB_BLOQ || ltbib_bloq_tem(b, u, nm)) return 0;
  snprintf(b->bloq[b->nBloq].url, sizeof b->bloq[0].url, "%s", u);
  snprintf(b->bloq[b->nBloq].nome, sizeof b->bloq[0].nome, "%s", nm);
  b->nBloq++;
  return 1;
}

int ltbib_bloq_tirar(LtBib *b, int i) {
  if (i < 0 || i >= b->nBloq) return 0;
  memmove(&b->bloq[i], &b->bloq[i + 1], sizeof b->bloq[0] * (size_t)(b->nBloq - i - 1));
  b->nBloq--;
  return 1;
}
