// Ver jogos.h.
#include "jogos.h"
#include "js.h"
#include "rede.h"
#include "addons.h"
#include "catalogo.h"
#include "descoberta.h"
#include "addonurl.h"
#include "streams.h"
#include "fontesmortas.h"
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
  int stTipo;          // JG_ST_* do "Status:" da descricao
  char stTxt[24];
  time_t inicio;
  char *meta;          // o objeto do item, para montar o CatItem ao abrir
  int jogo;
  int ordem;           // posicao do addon na lista da pessoa
  int esporte;         // JG_ESP_*
  unsigned long idHash;// "id" do meta (0 = sem id): a mesma entrada em dois catalogos
} Entrada;
typedef struct {
  char titulo[160], a[96], b[96], liga[64];
  int aoVivo, nEntradas, nAddons, esporte;
  int stTipo;
  char stTxt[24];
  time_t inicio;
  char addons[8][64];  // para contar addons distintos
} Jogo;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Entrada *ents;
static Jogo *jogos;
static int nEnts, nJogos, lidos, total, geracao;

// Os links do jogo em foco (ver jogos.h). Um slot por entrada consultada.
typedef struct {
  int entrada;
  int pronto;          // a resposta veio (com ou sem fonte)
  Stream *f;           // as fontes que ficaram (malloc), na ordem do addon
  int n;
  int velMs[JG_LINKS_POR_ENTRADA];
} LinkEnt;
static LinkEnt lk[JG_LINK_ENTRADAS];
static int nLk, lkJogo = -1, lkGer, sondaAtiva;
static time_t lkEm;

static int refsDoJogo(JgRef *r);
static JgRef refs[JG_LINK_ENTRADAS * JG_LINKS_POR_ENTRADA];   // so o fio da tela usa

static void linksSoltar(void) {
  for (int i = 0; i < nLk; i++) free(lk[i].f);
  memset(lk, 0, sizeof lk);
  nLk = 0; lkJogo = -1; lkEm = 0;
  lkGer++;             // fio ainda no ar descarta o que trouxer
}

static void limpar(void) {
  for (int i = 0; i < nEnts; i++) free(ents[i].meta);
  nEnts = nJogos = lidos = total = 0;
  linksSoltar();
}

static unsigned long hashTexto(const char *s) {
  unsigned long h = 5381;
  for (; *s; s++) h = h * 33 + (unsigned char)*s;
  return h ? h : 1;
}

// Liga e estado da descricao ("League: X Category: Y Status: Z" da Nuvio Live
// Sports): jogos_liga_limpar. Descricao sem rotulo nenhum nao e liga (era
// assim: so "League:" contava).
static void ligaDaDescricao(const char *d, char *dst, size_t n, int *stTipo, char *st, size_t ns) {
  char status[64];
  if (!jogos_liga_limpar(d, dst, n, status, sizeof status)) dst[0] = 0;
  *stTipo = jogos_status(status, st, ns);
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
    // O estado mais util: ao vivo antes dos outros, e o que traz o minuto.
    if (x->stTipo && (!g->stTipo || (x->stTipo == JG_ST_VIVO && g->stTipo != JG_ST_VIVO) ||
                      (x->stTipo == g->stTipo && !g->stTxt[0] && x->stTxt[0]))) {
      g->stTipo = x->stTipo;
      snprintf(g->stTxt, sizeof g->stTxt, "%s", x->stTxt);
    }
    if (!g->esporte) g->esporte = x->esporte;
    // O titulo mais limpo: o primeiro sem prefixo de emoji/LIVE.
    if (!g->titulo[0] || ((unsigned char)g->titulo[0] >= 0x80 && (unsigned char)x->titulo[0] < 0x80))
      snprintf(g->titulo, sizeof g->titulo, "%s", x->titulo);
    for (k = 0; k < g->nAddons && k < 8; k++) if (!strcmp(g->addons[k], x->addon)) visto = 1;
    if (!visto) {
      if (g->nAddons < 8) snprintf(g->addons[g->nAddons], sizeof g->addons[0], "%s", x->addon);
      g->nAddons++;
    } }
}

typedef struct { int ger, ordem; char base[256], nome[64]; } Tarefa;

static void lerCatalogo(const Tarefa *t, const char *tipo, const char *id, const char *nomeCat) {
  char url[1400], *corpo, textoCat[300];
  const char *p;
  int n = 0, aoVivoCat = strstr(id, "live") != NULL, esporteCat;
  // O esporte do catalogo ("NBA", "Basketball") vale para o item que nao diz o dele.
  snprintf(textoCat, sizeof textoCat, "%s %s", id, nomeCat);
  esporteCat = jogos_esporte(textoCat);
  snprintf(url, sizeof url, "%s/catalog/%s/%s.json", t->base, tipo, id);
  corpo = rede_baixar(url, 12);
  if (!corpo) return;
  for (p = js_array(corpo, NULL, "metas"); p && n < 300; p = js_prox(js_fim(p)), n++) {
    const char *f = js_fim(p);
    char nome[200] = "", a[96], b[96], desc[600] = "", rel[64] = "", idMeta[512] = "";
    Entrada x;
    if (!f || *p != '{') break;
    if (!js_texto_raiz_em(p, f, "name", nome, sizeof nome) || jogos_eh_canal(nome)) continue;
    if (!jogos_lados(nome, a, b, sizeof a)) continue;
    js_texto_raiz_em(p, f, "description", desc, sizeof desc);
    js_texto_raiz_em(p, f, "releaseInfo", rel, sizeof rel);
    js_texto_raiz_em(p, f, "id", idMeta, sizeof idMeta);
    memset(&x, 0, sizeof x);
    x.ordem = t->ordem;
    x.idHash = idMeta[0] ? hashTexto(idMeta) : 0;
    snprintf(x.base, sizeof x.base, "%s", t->base);
    snprintf(x.addon, sizeof x.addon, "%s", t->nome);
    snprintf(x.tipo, sizeof x.tipo, "%s", tipo);
    snprintf(x.titulo, sizeof x.titulo, "%s", nome);
    snprintf(x.a, sizeof x.a, "%s", a);
    snprintf(x.b, sizeof x.b, "%s", b);
    ligaDaDescricao(desc, x.liga, sizeof x.liga, &x.stTipo, x.stTxt, sizeof x.stTxt);
    x.aoVivo = aoVivoCat || !strcasecmp(rel, "LIVE") || strstr(nome, "LIVE") || strstr(desc, "LIVE NOW") ||
               x.stTipo == JG_ST_VIVO;
    x.inicio = jogos_hora_utc(rel);
    { char tx[400];
      snprintf(tx, sizeof tx, "%s %s", x.liga, nome);
      x.esporte = jogos_esporte(tx);
      if (!x.esporte) x.esporte = esporteCat; }
    x.meta = malloc((size_t)(f - p) + 1);
    if (!x.meta) continue;
    memcpy(x.meta, p, (size_t)(f - p)); x.meta[f - p] = 0;
    pthread_mutex_lock(&trava);
    if (t->ger == geracao && nEnts < JG_MAX_ENTRADAS) {
      // A mesma entrada em dois catalogos do addon (Live Now e Basketball)
      // conta uma vez: mesmo addon e mesmo id. Era pelo TITULO, e duas
      // entradas do mesmo jogo com ids diferentes (o addon lista o jogo duas
      // vezes, cada uma com as suas fontes) viravam uma so. Sem id, o titulo.
      int dup = 0;
      for (int i = 0; i < nEnts && !dup; i++)
        dup = !strcmp(ents[i].base, x.base) &&
              (x.idHash ? ents[i].idHash == x.idHash : !strcmp(ents[i].titulo, x.titulo));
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
      char tipo[24] = "", id[200] = "", nomeCat[120] = "";
      if (!cf || *c != '{') break;
      js_texto_raiz_em(c, cf, "type", tipo, sizeof tipo);
      js_texto_raiz_em(c, cf, "id", id, sizeof id);
      js_texto_raiz_em(c, cf, "name", nomeCat, sizeof nomeCat);
      if (!tipo[0] || !id[0] || !strcmp(tipo, "movie") || !strcmp(tipo, "series") ||
          !strcmp(tipo, "anime") || catalogoObrigatorio(c, cf)) continue;
      if (strpbrk(id, "/?#") || strpbrk(tipo, "/?#")) continue;
      { int atual; pthread_mutex_lock(&trava); atual = t->ger == geracao; pthread_mutex_unlock(&trava);
        if (!atual) break; }
      lerCatalogo(t, tipo, id, nomeCat);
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
    t->ordem = i;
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
    o->esporte = g->esporte;
    o->nLinks = -1;
    o->status = g->stTipo;
    snprintf(o->statusTxt, sizeof o->statusTxt, "%s", g->stTxt);
  }
  // Os links lidos (so os do jogo em foco ficam guardados).
  if (lkJogo >= 0)
    for (int i = 0; i < n; i++) if (out[i].id == lkJogo) {
      int nr = refsDoJogo(refs);
      out[i].nLinks = nr;
      for (int k = 0; k < nr; k++) if (refs[k].altura > out[i].alturaMax) out[i].alturaMax = refs[k].altura;
      break;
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

// --- links -------------------------------------------------------------------
typedef struct {
  int ger, slot, entrada, ordem;
  char base[256], nome[64], tipo[24], tipoCat[24], id[512];
} LinkTarefa;

static char *pedirStreams(const LinkTarefa *t, const char *tipo) {
  char idUrl[3 * 512 + 1], url[NV_ADDON_PEDIDO_MAX];
  if (!tipo[0] || strpbrk(tipo, "/?#") || !nv_addon_id(idUrl, sizeof idUrl, t->id) || !idUrl[0]) return NULL;
  if (!nv_addon_pedido_coube(t->nome, nv_addon_url(url, sizeof url, t->base, "/stream/%s/%s.json", tipo, idUrl),
                             sizeof url)) return NULL;
  return rede_baixar(url, 12);
}

static void *fioLinks(void *arg) {
  LinkTarefa *t = arg;
  Stream *v = NULL;
  int n = 0, k = 0;
  char *corpo = pedirStreams(t, t->tipo);
  if (corpo) n = stream_extrair(corpo, t->nome, &v);
  // O tipo do meta nao respondeu: o do catalogo (como o addons.c tenta outro nome).
  if (n <= 0 && strcmp(t->tipo, t->tipoCat)) {
    free(v); v = NULL; free(corpo);
    corpo = pedirStreams(t, t->tipoCat);
    n = corpo ? stream_extrair(corpo, t->nome, &v) : 0;
  }
  free(corpo);
  if (n < 0) n = 0;
  if (v) {
    char chave[FONTEFALHA_CHAVE];
    fontefalha_addon_chave(t->base, chave, sizeof chave);
    for (int i = 0; i < n && k < JG_LINKS_POR_ENTRADA; i++) {
      char texto[1200];
      int dup = 0;
      // So o que toca daqui: link http(s). Torrent sem link fica para a pagina
      // do evento; "Support us" nao e o jogo.
      if (strncmp(v[i].url, "http://", 7) && strncmp(v[i].url, "https://", 8)) continue;
      snprintf(texto, sizeof texto, "%s\n%s", v[i].rotulo, v[i].descricao);
      // Aviso do addon ("Tip: Use an external player...") tambem nao e link.
      if (jogos_nao_e_link(texto) || jogos_link_aviso(v[i].rotulo, v[i].descricao)) continue;
      for (int j = 0; j < k && !dup; j++) dup = !strcmp(v[j].url, v[i].url);
      if (dup) continue;
      if (k != i) v[k] = v[i];
      snprintf(v[k].addonChave, sizeof v[k].addonChave, "%s", chave);
      v[k].addonOrdem = t->ordem;
      k++;
    }
    if (!k) { free(v); v = NULL; }
    else { Stream *menor = realloc(v, sizeof *v * (size_t)k); if (menor) v = menor; }
  }
  pthread_mutex_lock(&trava);
  if (t->ger == lkGer && t->slot < nLk && lk[t->slot].entrada == t->entrada) {
    lk[t->slot].f = v; lk[t->slot].n = k; lk[t->slot].pronto = 1;
    v = NULL;
  }
  pthread_mutex_unlock(&trava);
  printf("[jogos] %s: %d link(s) do evento\n", t->nome, k);
  fflush(stdout);
  free(v);
  free(t);
  return NULL;
}

// As entradas do jogo na ordem da tela: addon da pessoa, depois a chegada
// (insercao estavel; com o teto cheio, fica o comeco da ordem). Sob a trava.
static int entradasDoJogo(int id, int *out, int max) {
  int n = 0;
  if (max <= 0) return 0;
  for (int i = 0; i < nEnts; i++) {
    int j;
    if (ents[i].jogo != id) continue;
    if (n == max && ents[i].ordem >= ents[out[n - 1]].ordem) continue;
    j = n < max ? n++ : n - 1;
    while (j > 0 && ents[out[j - 1]].ordem > ents[i].ordem) { out[j] = out[j - 1]; j--; }
    out[j] = i;
  }
  return n;
}

void jogos_links_pedir(int id) {
  LinkTarefa *novas[JG_LINK_ENTRADAS];
  int nNovas = 0, es[JG_LINK_ENTRADAS], ne;
  time_t agora = time(NULL);
  pthread_mutex_lock(&trava);
  if (id < 0 || id >= nJogos) { pthread_mutex_unlock(&trava); return; }
  if (id != lkJogo || agora - lkEm > JG_LINKS_VALIDADE_S || agora < lkEm) {
    linksSoltar();
    lkJogo = id; lkEm = agora;
  }
  ne = entradasDoJogo(id, es, JG_LINK_ENTRADAS);
  for (int i = 0; i < ne && nLk < JG_LINK_ENTRADAS; i++) {
    const Entrada *e = &ents[es[i]];
    LinkTarefa *t;
    int tem = 0;
    // A entrada ja pedida nesta rodada nao sai de novo; a que chegou depois
    // (addon mais lento) sai agora.
    for (int s = 0; s < nLk && !tem; s++) tem = lk[s].entrada == es[i];
    if (tem || !e->meta) continue;
    t = calloc(1, sizeof *t);
    if (!t) break;
    t->ger = lkGer; t->slot = nLk; t->entrada = es[i]; t->ordem = e->ordem;
    snprintf(t->base, sizeof t->base, "%s", e->base);
    snprintf(t->nome, sizeof t->nome, "%s", e->addon);
    snprintf(t->tipoCat, sizeof t->tipoCat, "%s", e->tipo);
    { const char *f = e->meta + strlen(e->meta);
      if (!js_texto_raiz_em(e->meta, f, "id", t->id, sizeof t->id) || !t->id[0] ||
          strlen(t->id) == sizeof t->id - 1) { free(t); continue; }
      if (!js_texto_raiz_em(e->meta, f, "type", t->tipo, sizeof t->tipo) || !t->tipo[0])
        snprintf(t->tipo, sizeof t->tipo, "%s", e->tipo); }
    memset(&lk[nLk], 0, sizeof lk[nLk]);
    lk[nLk].entrada = es[i];
    nLk++;
    novas[nNovas++] = t;
  }
  pthread_mutex_unlock(&trava);
  for (int i = 0; i < nNovas; i++) {
    pthread_t fio;
    if (pthread_create(&fio, NULL, fioLinks, novas[i]) != 0) {
      pthread_mutex_lock(&trava);
      if (novas[i]->ger == lkGer && novas[i]->slot < nLk) lk[novas[i]->slot].pronto = 1;
      pthread_mutex_unlock(&trava);
      free(novas[i]);
      continue;
    }
    pthread_detach(fio);
  }
}

// Os links guardados do jogo em foco, ordenados e sem repeticao. Sob a trava.
static int refsDoJogo(JgRef *r) {
  int n = 0;
  for (int s = 0; s < nLk; s++)
    for (int i = 0; i < lk[s].n; i++) {
      r[n].ordemAddon = ents[lk[s].entrada].ordem;
      r[n].entrada = lk[s].entrada;
      r[n].pos = i;
      r[n].url = lk[s].f[i].url;
      r[n].rotulo = lk[s].f[i].rotulo;
      r[n].descricao = lk[s].f[i].descricao;
      r[n].altura = lk[s].f[i].altura;
      n++;
    }
  return jogos_links_ordem(r, n, JG_MAX_LINKS, JG_LINKS_POR_ADDON);
}
// Link de outro esporte ou de evento encerrado (jogos_link_outro), para o jogo
// `id`. Sob a trava.
static int linkOutro(const Stream *f, int id) {
  char texto[1200];
  if (!f || id < 0 || id >= nJogos) return 0;
  snprintf(texto, sizeof texto, "%s\n%s", f->rotulo, f->descricao);
  return jogos_link_outro(texto, jogos[id].esporte, jogos[id].titulo);
}
static const Stream *linkDe(int entrada, int pos) {
  for (int s = 0; s < nLk; s++)
    if (lk[s].entrada == entrada) return pos >= 0 && pos < lk[s].n ? &lk[s].f[pos] : NULL;
  return NULL;
}

// A URL do link (entrada, posicao) ja lido: a central acha qual linha toca
// comparando com a fonte atual do player. 1 = achou.
int jogos_link_url(int entrada, int link, char *url, size_t n) {
  const Stream *f;
  int ok = 0;
  if (!url || !n) return 0;
  url[0] = 0;
  pthread_mutex_lock(&trava);
  f = linkDe(entrada, link);
  if (f && f->url[0]) { snprintf(url, n, "%s", f->url); ok = 1; }
  pthread_mutex_unlock(&trava);
  return ok;
}

int jogos_linhas(int id, JgLinha *out, int max) {
  int es[JG_MAX_ACHADOS], ne, nr = 0, n = 0;
  pthread_mutex_lock(&trava);
  ne = id >= 0 && id < nJogos ? entradasDoJogo(id, es, JG_MAX_ACHADOS) : 0;
  if (id >= 0 && id == lkJogo) nr = refsDoJogo(refs);
  for (int i = 0; i < ne && n < max; i++) {
    const Entrada *e = &ents[es[i]];
    int slot = -1;
    if (id == lkJogo)
      for (int s = 0; s < nLk; s++) if (lk[s].entrada == es[i]) { slot = s; break; }
    if (slot >= 0 && lk[slot].pronto && lk[slot].n > 0) {
      for (int k = 0; k < nr && n < max; k++) {
        const Stream *f;
        JgLinha *o;
        if (refs[k].entrada != es[i]) continue;
        f = &lk[slot].f[refs[k].pos];
        o = &out[n++];
        memset(o, 0, sizeof *o);
        o->tipo = JG_LINHA_LINK; o->entrada = es[i]; o->link = refs[k].pos; o->aoVivo = e->aoVivo;
        snprintf(o->addon, sizeof o->addon, "%s", e->addon);
        jogos_link_texto(f->rotulo, f->descricao, e->addon, o->rotulo, sizeof o->rotulo,
                         o->detalhe, sizeof o->detalhe);
        o->altura = f->altura;
        o->outro = linkOutro(f, id);
        o->falhou = fontesmortas_idade(f) >= 0;
        o->velMs = refs[k].pos >= 0 && refs[k].pos < JG_LINKS_POR_ENTRADA ? lk[slot].velMs[refs[k].pos] : 0;
        if (stream_faixas_texto(f, 0, o->idioma, sizeof o->idioma) > 0) {
          char *v = strstr(o->idioma, ", ");
          if (v) *v = 0;
        }
      }
      // Todos repetidos de outro addon (ou alem do teto): a entrada nao vira linha.
      continue;
    }
    { JgLinha *o = &out[n++];
      memset(o, 0, sizeof *o);
      o->tipo = slot >= 0 && !lk[slot].pronto ? JG_LINHA_BUSCANDO : JG_LINHA_ENTRADA;
      o->entrada = es[i]; o->link = -1; o->aoVivo = e->aoVivo;
      snprintf(o->addon, sizeof o->addon, "%s", e->addon);
      snprintf(o->rotulo, sizeof o->rotulo, "%s", e->titulo); }
  }
  pthread_mutex_unlock(&trava);
  return n;
}

// MEDICAO DE VELOCIDADE DOS LINKS (HEAD, seguindo redirecionamentos), so com
// "Melhores primeiro" (jogosui.c). Um HEAD num link de resolver/debrid pode
// fazer o servidor do addon resolver o arquivo de verdade: esses links nunca
// sao medidos (velMs -3), nem nada que nao seja http(s). Teto de
// JG_SONDA_MAX medicoes por lista de links (lkGer) ou abertura do painel. URLs
// nunca vao para o log.
#define JG_SONDA_MAX 24
static int sondaGer = -1, sondasFeitas;   // sob a trava

static int sondaPulavel(const char *url) {
  static const char *const MARCAS[] = {
    "resolve", "debrid", "/play/", "realdebrid", "real-debrid", "alldebrid", "premiumize", "torbox",
    "magnet:", "offcloud", "easydebrid"
  };
  char low[512];
  size_t i, n;
  if (!url || !url[0]) return 1;
  for (i = 0; url[i] && i < sizeof low - 1; i++) {
    char c = url[i];
    low[i] = (c >= 'A' && c <= 'Z') ? (char)(c - 'A' + 'a') : c;
  }
  low[i] = 0;
  if (strncmp(low, "http://", 7) && strncmp(low, "https://", 8)) return 1;
  n = sizeof MARCAS / sizeof *MARCAS;
  for (i = 0; i < n; i++) if (strstr(low, MARCAS[i])) return 1;
  return 0;
}

// Sob a trava: o contador vale para a lista de links atual.
static int sondaResta(void) {
  if (sondaGer != lkGer) { sondaGer = lkGer; sondasFeitas = 0; }
  return sondasFeitas < JG_SONDA_MAX;
}

void jogos_links_sondar_zerar(void) {
  pthread_mutex_lock(&trava);
  sondaGer = lkGer; sondasFeitas = 0;
  pthread_mutex_unlock(&trava);
}

typedef struct { int ger; } SondaArgs;
static void *fioSondaLinks(void *arg) {
  SondaArgs *sa = (SondaArgs *)arg;
  int ger = sa->ger;
  free(sa);
  for (;;) {
    char url[1024] = "";
    int slot = -1, pos = -1;
    pthread_mutex_lock(&trava);
    if (ger != lkGer || !sondaResta()) { sondaAtiva = 0; pthread_mutex_unlock(&trava); return NULL; }
    for (int s = 0; s < nLk && slot < 0; s++) {
      if (!lk[s].pronto || !lk[s].f) continue;
      for (int i = 0; i < lk[s].n && i < JG_LINKS_POR_ENTRADA; i++) {
        if (lk[s].velMs[i] != 0 || !lk[s].f[i].url[0]) continue;
        if (sondaPulavel(lk[s].f[i].url)) { lk[s].velMs[i] = -3; continue; }   // nunca medido
        slot = s; pos = i;
        snprintf(url, sizeof url, "%s", lk[s].f[i].url);
        lk[s].velMs[i] = -2;   // em andamento
        sondasFeitas++;
        break;
      }
    }
    if (slot < 0) { sondaAtiva = 0; pthread_mutex_unlock(&trava); return NULL; }
    pthread_mutex_unlock(&trava);
    {
      RedePedido p;
      RedeResposta r;
      int res = -1;
      memset(&p, 0, sizeof p);
      memset(&r, 0, sizeof r);
      p.metodo = "HEAD";
      p.url = url;
      p.prazo_ms = 1800;
      p.seguir = 1;
      if (rede_pedir(&p, &r) && r.erro == REDE_OK && r.status > 0 && r.status < 500)
        res = (int)(r.ms > 0 ? r.ms : 1);
      rede_resposta_limpar(&r);
      pthread_mutex_lock(&trava);
      if (ger == lkGer && slot < nLk && pos < lk[slot].n && pos < JG_LINKS_POR_ENTRADA)
        lk[slot].velMs[pos] = res;
      pthread_mutex_unlock(&trava);
    }
  }
}

void jogos_links_sondar(int id) {
  pthread_t th;
  SondaArgs *sa;
  pthread_mutex_lock(&trava);
  if (id < 0 || id != lkJogo || sondaAtiva || !sondaResta()) { pthread_mutex_unlock(&trava); return; }
  {
    int pend = 0;
    for (int s = 0; s < nLk && !pend; s++)
      if (lk[s].pronto && lk[s].f)
        for (int i = 0; i < lk[s].n && i < JG_LINKS_POR_ENTRADA; i++)
          if (lk[s].velMs[i] == 0 && lk[s].f[i].url[0]) { pend = 1; break; }
    if (!pend) { pthread_mutex_unlock(&trava); return; }
  }
  sa = malloc(sizeof *sa);
  if (!sa) { pthread_mutex_unlock(&trava); return; }
  sa->ger = lkGer;
  sondaAtiva = 1;
  pthread_mutex_unlock(&trava);
  if (pthread_create(&th, NULL, fioSondaLinks, sa) == 0) pthread_detach(th);
  else {
    free(sa);
    pthread_mutex_lock(&trava); sondaAtiva = 0; pthread_mutex_unlock(&trava);
  }
}

// A ORIGEM DE CADA FONTE TOCADA (central da partida, 22/12/2026): no momento em
// que a lista de fontes do player e montada, cada URL (pelo hash) fica ligada a
// sua linha (entrada, posicao). Os addons renovam o token DENTRO do caminho da
// URL a cada leitura, entao comparar com a lista atual nao serve.
#define JG_SNAP_MAX 128
// A LINHA nao e a posicao: o addon reordena a resposta entre leituras (TCL:
// o mesmo indice virou "Soccer PPV 46"). Vale o addon (entrada) mais a
// ASSINATURA do link (nome + descricao), que nao muda quando o token muda.
static unsigned long long snapHash[JG_SNAP_MAX], snapAss[JG_SNAP_MAX];
static int snapEnt[JG_SNAP_MAX], nSnap;
static unsigned long long hashUrl(const char *s) {
  unsigned long long h = 1469598103934665603ULL;
  for (; s && *s; s++) h = (h ^ (unsigned char)*s) * 1099511628211ULL;
  return h;
}
static unsigned long long assinatura(const Stream *f) {
  return f ? hashUrl(f->rotulo) * 31ULL ^ hashUrl(f->descricao) : 0ULL;
}
int jogos_fonte_origem(const char *url, int *entrada, unsigned long long *ass) {
  unsigned long long h = hashUrl(url);
  int ok = 0;
  pthread_mutex_lock(&trava);
  for (int i = 0; i < nSnap && !ok; i++)
    if (snapHash[i] == h) { if (entrada) *entrada = snapEnt[i]; if (ass) *ass = snapAss[i]; ok = 1; }
  pthread_mutex_unlock(&trava);
  return ok;
}
unsigned long long jogos_link_assinatura(int entrada, int link) {
  unsigned long long a;
  pthread_mutex_lock(&trava);
  a = assinatura(linkDe(entrada, link));
  pthread_mutex_unlock(&trava);
  return a;
}

int jogos_links_fontes(int entrada, int link, Stream **out, int *escolhida) {
  return jogos_links_fontes_ordem(entrada, link, NULL, NULL, 0, out, escolhida);
}
int jogos_links_fontes_ordem(int entrada, int link, const int *ordEnt, const int *ordLnk, int nOrd,
                             Stream **out, int *escolhida) {
  Stream *v = NULL;
  int nr, n = 0, esc = -1, usar = 0;
  unsigned char posto[JG_MAX_LINKS];
  *out = NULL; *escolhida = -1;
  pthread_mutex_lock(&trava);
  if (lkJogo >= 0 && entrada >= 0 && entrada < nEnts && ents[entrada].jogo == lkJogo &&
      linkDe(entrada, link)) {
    nr = refsDoJogo(refs);
    v = nr > 0 ? malloc(sizeof *v * (size_t)nr) : NULL;
    nSnap = 0;
    memset(posto, 0, sizeof posto);
    // A ordem da tela so vale se a escolhida esta nela (o painel e deste jogo).
    for (int i = 0; ordEnt && ordLnk && i < nOrd && !usar; i++) usar = ordEnt[i] == entrada && ordLnk[i] == link;
    for (int i = 0; usar && v && i < nOrd; i++)
      for (int k = 0; k < nr; k++) {
        const Stream *f;
        if (posto[k] || refs[k].entrada != ordEnt[i] || refs[k].pos != ordLnk[i]) continue;
        if ((f = linkDe(refs[k].entrada, refs[k].pos)) == NULL) break;
        posto[k] = 1;
        if (refs[k].entrada == entrada && refs[k].pos == link) esc = n;
        if (n < JG_SNAP_MAX) { snapHash[n] = hashUrl(f->url); snapEnt[n] = refs[k].entrada; snapAss[n] = assinatura(f); }
        v[n++] = *f;
        break;
      }
    // Duas passadas: os links do jogo primeiro, os de "Outros canais" (outro
    // esporte, evento encerrado) no fim. O pulo automatico segue esta ordem,
    // entao so chega neles quando nao sobra mais nada.
    for (int passo = 0; passo < 2; passo++)
      for (int k = 0; v && k < nr; k++) {
        const Stream *f = linkDe(refs[k].entrada, refs[k].pos);
        if (!f || posto[k] || linkOutro(f, lkJogo) != passo) continue;
        if (refs[k].entrada == entrada && refs[k].pos == link) esc = n;
        if (n < JG_SNAP_MAX) { snapHash[n] = hashUrl(f->url); snapEnt[n] = refs[k].entrada; snapAss[n] = assinatura(f); }
        v[n++] = *f;
      }
  }
  nSnap = n < JG_SNAP_MAX ? n : JG_SNAP_MAX;
  pthread_mutex_unlock(&trava);
  if (esc < 0) { free(v); return 0; }
  *out = v; *escolhida = esc;
  return n;
}
