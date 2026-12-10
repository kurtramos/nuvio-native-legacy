// Ver jogos.h.
#include "jogos.h"
#include "js.h"
#include "rede.h"
#include "addons.h"
#include "catalogo.h"
#include "descoberta.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

// --- sessao ----------------------------------------------------------------
typedef struct {
  char base[256], addon[64], tipo[24];
  char titulo[160], a[96], b[96], liga[64];
  int aoVivo;
  time_t inicio;
  char *meta;          // o objeto do item, para montar o CatItem ao abrir
  int jogo;
} Entrada;
typedef struct {
  char titulo[160], a[96], b[96], liga[64];
  int aoVivo, nEntradas, nAddons;
  time_t inicio;
  char addons[8][64];  // para contar addons distintos
} Jogo;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Entrada *ents;
static Jogo *jogos;
static int nEnts, nJogos, lidos, total, geracao;

static void limpar(void) {
  for (int i = 0; i < nEnts; i++) free(ents[i].meta);
  nEnts = nJogos = lidos = total = 0;
}

// Liga ("League: X" da Nuvio Live Sports) da descricao.
static void ligaDaDescricao(const char *d, char *dst, size_t n) {
  const char *p = d ? strstr(d, "League:") : NULL;
  size_t k = 0;
  dst[0] = 0;
  if (!p) return;
  p += 7;
  while (*p == ' ') p++;
  while (p[k] && p[k] != '\n' && p[k] != '\r' && k + 1 < n) k++;
  memcpy(dst, p, k); dst[k] = 0;
}

static int catalogoObrigatorio(const char *c, const char *f) {
  for (const char *p = c; p + 12 < f; p++) {
    if (*p != '"') continue;
    if (!strncmp(p, "\"isRequired\"", 12)) {
      const char *q = p + 12;
      while (q < f && (*q == ' ' || *q == ':')) q++;
      if (q + 4 <= f && !strncmp(q, "true", 4)) return 1;
    }
    if (!strncmp(p, "\"extraRequired\"", 15)) {
      const char *q = p + 15;
      while (q < f && (*q == ' ' || *q == ':')) q++;
      if (q < f && *q == '[' && q + 1 < f && q[1] != ']') return 1;
    }
  }
  return 0;
}

// Uma entrada nova vai para o jogo igual (mesmo confronto e, quando os dois
// tem hora, ate 6 h de diferenca) ou abre um jogo. Sob a trava.
static void agrupar(int e) {
  Entrada *x = &ents[e];
  int j;
  for (j = 0; j < nJogos; j++) {
    Jogo *g = &jogos[j];
    if (x->inicio && g->inicio && (x->inicio > g->inicio ? x->inicio - g->inicio : g->inicio - x->inicio) > 6 * 3600) continue;
    if (jogos_mesmo(g->a, g->b, x->a, x->b)) break;
  }
  if (j == nJogos) {
    if (nJogos >= JG_MAX_JOGOS) { x->jogo = -1; return; }
    memset(&jogos[j], 0, sizeof jogos[j]);
    snprintf(jogos[j].a, sizeof jogos[j].a, "%s", x->a);
    snprintf(jogos[j].b, sizeof jogos[j].b, "%s", x->b);
    nJogos++;
  }
  { Jogo *g = &jogos[j];
    int k, visto = 0;
    x->jogo = j;
    g->nEntradas++;
    if (x->aoVivo) g->aoVivo = 1;
    if (!g->inicio && x->inicio) g->inicio = x->inicio;
    if (!g->liga[0] && x->liga[0]) snprintf(g->liga, sizeof g->liga, "%s", x->liga);
    // O titulo mais limpo: o primeiro sem prefixo de emoji/LIVE.
    if (!g->titulo[0] || ((unsigned char)g->titulo[0] >= 0x80 && (unsigned char)x->titulo[0] < 0x80))
      snprintf(g->titulo, sizeof g->titulo, "%s", x->titulo);
    for (k = 0; k < g->nAddons && k < 8; k++) if (!strcmp(g->addons[k], x->addon)) visto = 1;
    if (!visto) {
      if (g->nAddons < 8) snprintf(g->addons[g->nAddons], sizeof g->addons[0], "%s", x->addon);
      g->nAddons++;
    } }
}

typedef struct { int ger; char base[256], nome[64]; } Tarefa;

static void lerCatalogo(const Tarefa *t, const char *tipo, const char *id) {
  char url[1400], *corpo;
  const char *p;
  int n = 0, aoVivoCat = strstr(id, "live") != NULL;
  snprintf(url, sizeof url, "%s/catalog/%s/%s.json", t->base, tipo, id);
  corpo = rede_baixar(url, 12);
  if (!corpo) return;
  for (p = js_array(corpo, NULL, "metas"); p && n < 300; p = js_prox(js_fim(p)), n++) {
    const char *f = js_fim(p);
    char nome[200] = "", a[96], b[96], desc[400] = "", rel[64] = "";
    Entrada x;
    if (!f || *p != '{') break;
    if (!js_texto_raiz_em(p, f, "name", nome, sizeof nome) || jogos_eh_canal(nome)) continue;
    if (!jogos_lados(nome, a, b, sizeof a)) continue;
    js_texto_raiz_em(p, f, "description", desc, sizeof desc);
    js_texto_raiz_em(p, f, "releaseInfo", rel, sizeof rel);
    memset(&x, 0, sizeof x);
    snprintf(x.base, sizeof x.base, "%s", t->base);
    snprintf(x.addon, sizeof x.addon, "%s", t->nome);
    snprintf(x.tipo, sizeof x.tipo, "%s", tipo);
    snprintf(x.titulo, sizeof x.titulo, "%s", nome);
    snprintf(x.a, sizeof x.a, "%s", a);
    snprintf(x.b, sizeof x.b, "%s", b);
    ligaDaDescricao(desc, x.liga, sizeof x.liga);
    x.aoVivo = aoVivoCat || !strcasecmp(rel, "LIVE") || strstr(nome, "LIVE") || strstr(desc, "LIVE NOW");
    x.inicio = jogos_hora_utc(rel);
    x.meta = malloc((size_t)(f - p) + 1);
    if (!x.meta) continue;
    memcpy(x.meta, p, (size_t)(f - p)); x.meta[f - p] = 0;
    pthread_mutex_lock(&trava);
    if (t->ger == geracao && nEnts < JG_MAX_ENTRADAS) {
      // A mesma entrada em dois catalogos do addon (Live Now e Basketball)
      // conta uma vez.
      int dup = 0;
      for (int i = 0; i < nEnts && !dup; i++)
        dup = !strcmp(ents[i].base, x.base) && !strcmp(ents[i].titulo, x.titulo);
      if (!dup) { ents[nEnts] = x; agrupar(nEnts); nEnts++; x.meta = NULL; }
    }
    pthread_mutex_unlock(&trava);
    free(x.meta);
  }
  free(corpo);
}

static void *fioAddon(void *arg) {
  Tarefa *t = arg;
  char url[1400], *man;
  snprintf(url, sizeof url, "%s/manifest.json", t->base);
  man = rede_baixar(url, 10);
  if (man) {
    int nCat = 0;
    for (const char *c = js_array(man, NULL, "catalogs"); c && nCat < 24; c = js_prox(js_fim(c))) {
      const char *cf = js_fim(c);
      char tipo[24] = "", id[200] = "";
      if (!cf || *c != '{') break;
      js_texto_raiz_em(c, cf, "type", tipo, sizeof tipo);
      js_texto_raiz_em(c, cf, "id", id, sizeof id);
      if (!tipo[0] || !id[0] || !strcmp(tipo, "movie") || !strcmp(tipo, "series") ||
          !strcmp(tipo, "anime") || catalogoObrigatorio(c, cf)) continue;
      if (strpbrk(id, "/?#") || strpbrk(tipo, "/?#")) continue;
      { int atual; pthread_mutex_lock(&trava); atual = t->ger == geracao; pthread_mutex_unlock(&trava);
        if (!atual) break; }
      lerCatalogo(t, tipo, id);
      nCat++;
    }
    free(man);
  }
  pthread_mutex_lock(&trava);
  if (t->ger == geracao) lidos++;
  pthread_mutex_unlock(&trava);
  free(t);
  return NULL;
}

void jogos_abrir(void) {
  int n = addons_n(), ger;
  pthread_mutex_lock(&trava);
  if (!ents) ents = calloc(JG_MAX_ENTRADAS, sizeof *ents);
  if (!jogos) jogos = calloc(JG_MAX_JOGOS, sizeof *jogos);
  limpar();
  ger = ++geracao;
  pthread_mutex_unlock(&trava);
  if (!ents || !jogos) return;
  for (int i = 0; i < n && i < 32; i++) {
    const char *b = addons_base(i);
    Tarefa *t;
    pthread_t fio;
    if (!b || !b[0] || addons_base_desligada(b)) continue;
    t = calloc(1, sizeof *t);
    if (!t) continue;
    t->ger = ger;
    snprintf(t->base, sizeof t->base, "%s", b);
    { const char *nm = addons_nome_por_id(addons_id_manifesto(i));
      snprintf(t->nome, sizeof t->nome, "%s", nm && nm[0] ? nm : b); }
    pthread_mutex_lock(&trava);
    total++;
    pthread_mutex_unlock(&trava);
    if (pthread_create(&fio, NULL, fioAddon, t) != 0) {
      pthread_mutex_lock(&trava); total--; pthread_mutex_unlock(&trava);
      free(t);
      continue;
    }
    pthread_detach(fio);
  }
}

int jogos_andamento(int *l, int *t) {
  int r;
  pthread_mutex_lock(&trava);
  if (l) *l = lidos;
  if (t) *t = total;
  r = lidos >= total;
  pthread_mutex_unlock(&trava);
  return r;
}

static int ordem(const void *x, const void *y) {
  const JgJogo *a = x, *b = y;
  int ga = a->estado == JG_AO_VIVO ? 0 : a->estado == JG_AGENDADO ? 1 : 2;
  int gb = b->estado == JG_AO_VIVO ? 0 : b->estado == JG_AGENDADO ? 1 : 2;
  if (ga != gb) return ga - gb;
  if (ga == 1 && a->inicio != b->inicio) return a->inicio < b->inicio ? -1 : 1;
  if (a->nAddons != b->nAddons) return b->nAddons - a->nAddons;
  return a->id - b->id;
}
int jogos_lista(JgJogo *out, int max) {
  int n = 0;
  pthread_mutex_lock(&trava);
  for (int j = 0; j < nJogos && n < max; j++) {
    const Jogo *g = &jogos[j];
    JgJogo *o = &out[n++];
    memset(o, 0, sizeof *o);
    o->id = j;
    snprintf(o->titulo, sizeof o->titulo, "%s", g->titulo);
    snprintf(o->liga, sizeof o->liga, "%s", g->liga);
    o->estado = g->aoVivo ? JG_AO_VIVO : g->inicio ? JG_AGENDADO : JG_SEM_HORA;
    o->inicio = g->inicio;
    o->nAddons = g->nAddons;
    o->nEntradas = g->nEntradas;
  }
  pthread_mutex_unlock(&trava);
  qsort(out, (size_t)n, sizeof *out, ordem);
  return n;
}

int jogos_achados(int id, JgAchado *out, int max) {
  int n = 0;
  pthread_mutex_lock(&trava);
  for (int i = 0; i < nEnts && n < max; i++) {
    if (ents[i].jogo != id) continue;
    out[n].entrada = i;
    snprintf(out[n].addon, sizeof out[n].addon, "%s", ents[i].addon);
    snprintf(out[n].titulo, sizeof out[n].titulo, "%s", ents[i].titulo);
    out[n].aoVivo = ents[i].aoVivo;
    n++;
  }
  pthread_mutex_unlock(&trava);
  return n;
}

int jogos_item_da_entrada(int e) {
  CatItem *it;
  char *meta = NULL, base[256], tipo[24];
  int k = -1;
  pthread_mutex_lock(&trava);
  if (e >= 0 && e < nEnts && ents[e].meta) {
    meta = strdup(ents[e].meta);
    snprintf(base, sizeof base, "%s", ents[e].base);
    snprintf(tipo, sizeof tipo, "%s", ents[e].tipo);
  }
  pthread_mutex_unlock(&trava);
  if (!meta) return -1;
  it = malloc(sizeof *it);
  if (it && desc_item_de_meta_addon(meta, meta + strlen(meta), tipo, base, it)) {
    // A pagina do titulo so abre com alguma arte; jogo sem cartaz usa o logo.
    if (!it->poster[0] && !it->backdrop[0] && it->logo[0])
      snprintf(it->poster, sizeof it->poster, "%s", it->logo);
    k = cat_indice_por_imdb_tipo(it->imdb, it->tipo);
    if (k < 0) k = cat_acrescentar(it);
  }
  free(it);
  free(meta);
  return k;
}
