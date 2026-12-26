// Ver vodaddons.h.
#include "vodaddons.h"
#include "addons.h"
#include "addonurl.h"
#include "dados.h"
#include "descoberta.h"
#include "fontesmortas.h"
#include "jogos.h"
#include "js.h"
#include "jsw.h"
#include "rede.h"
#include "streams.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#define LISTAS_MAX   1200
#define ITENS_MAX    100
#define EPS_MAX      600
#define LINKS_MAX    60
#define FIOS_MANI    4
#define FIOS_LISTA   3
#define VALE_MS      (30u * 60000u)   /* pagina reaberta depois disto: le de novo */
#define REPETE_MS    60000u           /* o que falhou, ao reabrir a pagina */
#define ID_TAM       1024

typedef struct {
  char *id, *nome, *poster, *fundo, *desc, *tipo;
  char ano[8], nota[6], genero[64];
  short dur;
  unsigned char serie, outro, adulto;
} Item;
typedef struct { int estado, n; Item *v; } Itens;
typedef struct {
  char chave[12], tipo[24], nome[64], genero[96];
  char *id;
  int fonte, filmes, series, soCateg, so_busca, pesquisa, naBusca;
  Itens r[2];       // [0] a lista, [1] a busca atual
} Lista;
typedef struct {
  char base[NV_ADDON_URL_MAX], nome[64], chave[12];
  int estado, desligada, pediu, listas, mostradas;
} Fonte;

enum { T_MANIFESTO, T_LISTA, T_META, T_LINKS };
typedef struct Tarefa {
  struct Tarefa *prox;
  int tipo, ger, fonte, lista, busca, ordem;
  unsigned versao;
  char base[NV_ADDON_URL_MAX], nome[64], tipoCat[24], genero[96], termo[96];
  char id[ID_TAM];
  // a resposta
  int ok, n;
  Item *itens;
  Lista *listas;
  G5Item *meta;
  struct Ep *eps;
  Stream *links;
} Tarefa;
typedef struct Ep { char *id; char nome[120]; int t, e; } Ep;

static Fonte *fontes;   static int nFontes;
static Lista *listas;   static int nListas;
static int *ordem;
static int modo, perfilAtual = -1;
static unsigned versaoAtual, rev = 1;
static int fiosMani, fiosLista;
static _Atomic int ger, gerBusca;
static Uint32 lidoEm, abertoEm;
static char termo[96];
static char offs[VAD_FONTES_MAX][12]; static int nOffs;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Tarefa *prontas;

static uint64_t fnv(const char *s, uint64_t h) {
  for (; s && *s; s++) h = (h ^ (unsigned char)*s) * UINT64_C(1099511628211);
  return h;
}
#define FNV0 UINT64_C(1469598103934665603)

// --- soltar ------------------------------------------------------------------
static void itensSoltar(Item *v, int n) {
  for (int i = 0; i < n; i++) { free(v[i].id); free(v[i].nome); free(v[i].poster); free(v[i].fundo); free(v[i].desc); free(v[i].tipo); }
  free(v);
}
static void listaZerar(Itens *r) { itensSoltar(r->v, r->n); memset(r, 0, sizeof *r); }
static void epsSoltar(Ep *v, int n) { for (int i = 0; i < n; i++) free(v[i].id); free(v); }
static void tarefaSoltar(Tarefa *t) {
  if (!t) return;
  if (t->itens) itensSoltar(t->itens, t->n);
  if (t->listas) { for (int i = 0; i < t->n; i++) free(t->listas[i].id); free(t->listas); }
  if (t->eps) epsSoltar(t->eps, t->n);
  free(t->meta); free(t->links); free(t);
}
static void tudoSoltar(void) {
  for (int i = 0; i < nListas; i++) { free(listas[i].id); listaZerar(&listas[i].r[0]); listaZerar(&listas[i].r[1]); }
  nListas = nFontes = 0;
  ger++; gerBusca++; rev++;
}

// --- a escolha da pagina, por perfil -------------------------------------------
static void arquivo(char *d, size_t n) { snprintf(d, n, "vod-fontes-p%d.txt", perfilAtual); }
static void escolhaLer(void) {
  char f[48], *b, *p;
  modo = VAD_TUDO; nOffs = 0;
  arquivo(f, sizeof f);
  b = dados_ler(f);
  for (p = b; p && *p;) {
    int v; char c[12];
    if (sscanf(p, "modo %d", &v) == 1 && v >= VAD_TUDO && v <= VAD_SO_ADDONS) modo = v;
    else if (sscanf(p, "off %11s", c) == 1 && nOffs < VAD_FONTES_MAX) snprintf(offs[nOffs++], sizeof offs[0], "%s", c);
    p = strchr(p, '\n'); if (p) p++;
  }
  free(b);
}
static void escolhaGravar(void) {
  char f[48], b[32 + VAD_FONTES_MAX * 18];
  int k = snprintf(b, sizeof b, "modo %d\n", modo);
  for (int i = 0; i < nOffs; i++) k += snprintf(b + k, sizeof b - (size_t)k, "off %s\n", offs[i]);
  arquivo(f, sizeof f);
  dados_gravar(f, b);
}
static int offAchar(const char *c) { for (int i = 0; i < nOffs; i++) if (!strcmp(offs[i], c)) return i; return -1; }

int vad_modo(void) { return modo; }
void vad_modo_definir(int m) {
  if (m < VAD_TUDO || m > VAD_SO_ADDONS || m == modo) return;
  modo = m; rev++; escolhaGravar();
}
void vad_fonte_alternar(int i) {
  int k;
  if (i < 0 || i >= nFontes || fontes[i].estado != VAD_F_OK) return;
  k = offAchar(fontes[i].chave);
  if (k >= 0) { offs[k][0] = 0; if (k != nOffs - 1) memcpy(offs[k], offs[nOffs - 1], sizeof offs[0]); nOffs--; }
  else if (nOffs < VAD_FONTES_MAX) snprintf(offs[nOffs++], sizeof offs[0], "%s", fontes[i].chave);
  fontes[i].desligada = offAchar(fontes[i].chave) >= 0;
  rev++; escolhaGravar();
}

// --- leitura (fios) ------------------------------------------------------------
static int tipoFilme(const char *t) { return !strcasecmp(t, "movie") || !strcasecmp(t, "movies") || !strcasecmp(t, "film"); }
static int tipoSerie(const char *t) {
  return !strcasecmp(t, "series") || !strcasecmp(t, "show") || !strcasecmp(t, "shows") || !strcasecmp(t, "tvshow");
}
static int tipoMisto(const char *t) { return !strcasecmp(t, "other") || !strcasecmp(t, "anime"); }

static char *cortado(const char *s, size_t max) {
  size_t n = strlen(s);
  char *d;
  if (n > max) { n = max; while (n && ((unsigned char)s[n] & 0xC0) == 0x80) n--; }
  d = malloc(n + 1);
  if (d) { memcpy(d, s, n); d[n] = 0; }
  return d;
}
// So endereco http(s): o texto vem de fora e vai para o carregador de imagem.
static char *arte(const char *p, const char *f, const char *chave) {
  char u[2048];
  if (!js_texto_raiz_em(p, f, chave, u, sizeof u) || strlen(u) == sizeof u - 1) return strdup("");
  if (strncmp(u, "http://", 7) && strncmp(u, "https://", 8)) return strdup("");
  return strdup(u);
}
static void generos(const char *p, const char *f, char *d, size_t n) {
  const char *g = js_valor_raiz_em(p, f, "genres");
  char um[48];
  int k = 0;
  d[0] = 0;
  if (!g || *g != '[') { js_texto_raiz_em(p, f, "genre", d, n); return; }
  for (g++; *g && *g != ']' && k < 2; ) {
    size_t w = 0;
    while (*g == ' ' || *g == ',' || *g == '\n' || *g == '\r' || *g == '\t') g++;
    if (*g != '"') break;
    js_cadeia(g, um, sizeof um);
    for (g++; *g && *g != '"'; g++) if (*g == '\\' && g[1]) g++;
    if (*g == '"') g++;
    if (!um[0]) continue;
    w = strlen(d);
    snprintf(d + w, n - w, "%s%s", w ? ", " : "", desc_genero_pt(um));
    k++;
  }
}
static void anoDe(const char *p, const char *f, const char *nome, char *ano, size_t n) {
  char t[48] = "";
  ano[0] = 0;
  if (!js_texto_raiz_em(p, f, "releaseInfo", t, sizeof t) || !t[0]) js_texto_raiz_em(p, f, "year", t, sizeof t);
  if (strspn(t, "0123456789") < 4) {   // "King (2026) Hindi…"
    const char *q = nome;
    t[0] = 0;
    while ((q = strchr(q, '(')) != NULL) {
      q++;
      if (strspn(q, "0123456789") == 4 && q[4] == ')' && (q[0] == '1' || q[0] == '2')) { snprintf(t, sizeof t, "%.4s", q); break; }
    }
  }
  if (strspn(t, "0123456789") >= 4) snprintf(ano, n, "%.4s", t);
}
static void notaDe(const char *p, const char *f, char *d, size_t n) {
  char t[24] = "";
  double v;
  d[0] = 0;
  if (js_texto_raiz_em(p, f, "imdbRating", t, sizeof t) && t[0]) v = atof(t);
  else v = js_valor_raiz_em(p, f, "imdbRating") ? js_num(p, f, "imdbRating", 0) : 0;
  if (v > 0.0 && v <= 10.0) snprintf(d, n, "%.1f", v);
}
static int duracaoDe(const char *p, const char *f) {   // "120 min", "2h 10min", 120
  char t[32] = "";
  int h = 0, m = 0;
  if (!js_texto_raiz_em(p, f, "runtime", t, sizeof t) || !t[0]) return 0;
  if (sscanf(t, "%dh%d", &h, &m) == 2 || sscanf(t, "%dh %d", &h, &m) == 2) m += h * 60;
  else if (strchr(t, 'h') && sscanf(t, "%d", &h) == 1) m = h * 60;
  else if (sscanf(t, "%d", &m) != 1) m = 0;
  return m > 0 && m < 1000 ? m : 0;
}
static int itemLer(const char *p, const char *f, const char *tipoCat, Item *it) {
  char nome[300] = "", id[ID_TAM] = "", tipo[24] = "", desc[700] = "";
  memset(it, 0, sizeof *it);
  if (!js_texto_raiz_em(p, f, "name", nome, sizeof nome) || !nome[0]) return 0;
  if (!js_texto_raiz_em(p, f, "id", id, sizeof id) || !id[0] || strlen(id) == sizeof id - 1) return 0;
  js_texto_raiz_em(p, f, "type", tipo, sizeof tipo);
  if (!tipo[0] || strpbrk(tipo, "/?#")) snprintf(tipo, sizeof tipo, "%s", tipoCat);
  js_texto_raiz_em(p, f, "description", desc, sizeof desc);
  it->serie = (unsigned char)tipoSerie(tipo);
  it->outro = (unsigned char)(!it->serie && !tipoFilme(tipo));
  it->adulto = (unsigned char)(js_valor_raiz_em(p, f, "adult") && !strncmp(js_valor_raiz_em(p, f, "adult"), "true", 4));
  anoDe(p, f, nome, it->ano, sizeof it->ano);
  notaDe(p, f, it->nota, sizeof it->nota);
  generos(p, f, it->genero, sizeof it->genero);
  it->dur = (short)duracaoDe(p, f);
  it->id = strdup(id); it->nome = cortado(nome, 139); it->tipo = strdup(tipo); it->desc = cortado(desc, 400);
  it->poster = arte(p, f, "poster"); it->fundo = arte(p, f, "background");
  if (it->id && it->nome && it->tipo && it->desc && it->poster && it->fundo) return 1;
  free(it->id); free(it->nome); free(it->tipo); free(it->desc); free(it->poster); free(it->fundo);
  memset(it, 0, sizeof *it);
  return 0;
}
static char *baixar(const char *base, const char *nome, int seg, const char *fmt, const char *a, const char *b, const char *c) {
  char *url = malloc(NV_ADDON_PEDIDO_MAX), *r = NULL;
  int w;
  if (!url) return NULL;
  w = nv_addon_url(url, NV_ADDON_PEDIDO_MAX, base, fmt, a, b, c);
  if (nv_addon_pedido_coube(nome, w, NV_ADDON_PEDIDO_MAX)) r = rede_baixar(url, seg);
  free(url);
  return r;
}
static void percento(char *d, size_t n, const char *s) {   // o valor de um extra
  static const char H[] = "0123456789ABCDEF";
  size_t k = 0;
  for (; *s && k + 4 < n; s++) {
    unsigned char c = (unsigned char)*s;
    if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.') d[k++] = (char)c;
    else { d[k++] = '%'; d[k++] = H[c >> 4]; d[k++] = H[c & 15]; }
  }
  d[k] = 0;
}
static void lerLista(Tarefa *t) {
  char id[3 * ID_TAM + 1], v[300], extra[340] = "", *corpo;
  const char *p;
  int cap = 0;
  if (!nv_addon_id(id, sizeof id, t->id)) return;
  if (t->termo[0]) { percento(v, sizeof v, t->termo); snprintf(extra, sizeof extra, "/search=%s", v); }
  else if (t->genero[0]) { percento(v, sizeof v, t->genero); snprintf(extra, sizeof extra, "/genre=%s", v); }
  corpo = baixar(t->base, t->nome, 15, "/catalog/%s/%s%s.json", t->tipoCat, id, extra);
  if (!corpo) return;
  t->ok = js_array_presente(corpo, NULL, "metas");
  for (p = js_array(corpo, NULL, "metas"); p && t->n < ITENS_MAX; ) {
    const char *f = js_fim(p);
    Item it;
    if (!f || *p != '{') break;
    if (itemLer(p, f, t->tipoCat, &it)) {
      if (t->n == cap) {
        Item *m = realloc(t->itens, sizeof *m * (size_t)(cap + 25));
        if (!m) { free(it.id); free(it.nome); free(it.tipo); free(it.desc); free(it.poster); free(it.fundo); break; }
        t->itens = m; cap += 25;
      }
      t->itens[t->n++] = it;
    }
    p = js_prox(f);
  }
  free(corpo);
}
static int extraLer(const char *c, const char *cf, Lista *l) {   // 0 = pede algo que nao sabemos dar
  const char *e;
  int busca = 0;
  for (e = js_array(c, cf, "extra"); e && e < cf; ) {
    const char *ef = js_fim(e), *q;
    char nome[32] = "";
    int obrig;
    if (!ef || *e != '{') break;
    js_texto_raiz_em(e, ef, "name", nome, sizeof nome);
    q = js_valor_raiz_em(e, ef, "isRequired");
    obrig = q && !strncmp(q, "true", 4);
    if (!strcmp(nome, "search")) { l->pesquisa = 1; busca |= obrig; }
    else if (obrig && !strcmp(nome, "genre")) {
      const char *o = js_valor_raiz_em(e, ef, "options");
      if (o && *o == '[') { o++; while (*o == ' ' || *o == '\n' || *o == '\r' || *o == '\t') o++; if (*o == '"') js_cadeia(o, l->genero, sizeof l->genero); }
      if (!l->genero[0]) return 0;
    } else if (obrig && strcmp(nome, "skip")) return 0;
    e = js_prox(ef);
  }
  { // o formato antigo: listas de nomes
    const char *q = js_valor_raiz_em(c, cf, "extraRequired"), *s = js_valor_raiz_em(c, cf, "extraSupported");
    char pc[400];
    if (q && *q == '[') {
      const char *z = strchr(q, ']');
      snprintf(pc, sizeof pc, "%.*s", z ? (int)(z - q) : 0, q);
      if (strstr(pc, "\"search\"")) busca = 1;
      else if (strchr(pc, '"') && !l->genero[0]) return 0;
    }
    if (s && *s == '[') {
      const char *z = strchr(s, ']');
      snprintf(pc, sizeof pc, "%.*s", z ? (int)(z - s) : 0, s);
      if (strstr(pc, "\"search\"")) l->pesquisa = 1;
    } }
  if (busca) { l->pesquisa = l->so_busca = 1; }
  return 1;
}
static void lerManifesto(Tarefa *t) {
  char url[NV_ADDON_PEDIDO_MAX], *m;
  const char *c;
  int cap = 0;
  if (!nv_addon_pedido_coube(t->nome, nv_addon_url(url, sizeof url, t->base, "/manifest.json"), sizeof url)) return;
  m = desc_manifesto_cache_obter(url, t->versao);
  if (!m) m = rede_baixar(url, 8);
  if (!m) return;
  t->ok = 1;
  for (c = js_array(m, NULL, "catalogs"); c && t->n < LISTAS_MAX / 2; ) {
    const char *cf = js_fim(c);
    char id[ID_TAM] = "", nome[160] = "";
    Lista l;
    if (!cf || *c != '{') break;
    memset(&l, 0, sizeof l);
    js_texto_raiz_em(c, cf, "type", l.tipo, sizeof l.tipo);
    js_texto_raiz_em(c, cf, "id", id, sizeof id);
    js_texto_raiz_em(c, cf, "name", nome, sizeof nome);
    l.filmes = tipoFilme(l.tipo) || tipoMisto(l.tipo);
    l.series = tipoSerie(l.tipo) || tipoMisto(l.tipo);
    if ((l.filmes || l.series) && id[0] && strlen(id) < sizeof id - 1 && !strpbrk(l.tipo, "/?#") && extraLer(c, cf, &l)) {
      size_t k;
      char suf[32];
      // O CNCVerse poe o tipo no nome: "BollyFlix (other)".
      snprintf(suf, sizeof suf, " (%s)", l.tipo);
      k = strlen(nome);
      if (k > strlen(suf) && !strcasecmp(nome + k - strlen(suf), suf)) nome[k - strlen(suf)] = 0;
      { char *x = cortado(nome[0] ? nome : id, sizeof l.nome - 1);
        snprintf(l.nome, sizeof l.nome, "%s", x ? x : ""); free(x); }
      l.fonte = t->fonte;
      snprintf(l.chave, sizeof l.chave, "\x02%08x", (unsigned)(fnv(id, fnv(l.tipo, fnv(t->base, FNV0))) >> 16));
      if (t->n == cap) {
        Lista *v = realloc(t->listas, sizeof *v * (size_t)(cap + 32));
        if (!v) break;
        t->listas = v; cap += 32;
      }
      l.id = strdup(id);
      if (l.id) t->listas[t->n++] = l;
    }
    c = js_prox(cf);
  }
  free(m);
}
static void lerMeta(Tarefa *t) {
  char id[3 * ID_TAM + 1], *corpo;
  const char *m, *mf, *v;
  int cap = 0;
  if (!nv_addon_id(id, sizeof id, t->id)) return;
  corpo = baixar(t->base, t->nome, 20, "/meta/%s/%s%s.json", t->tipoCat, id, "");
  if (!corpo) return;
  m = js_valor_raiz_em(corpo, corpo + strlen(corpo), "meta");
  mf = m && *m == '{' ? js_fim(m) : NULL;
  if (mf && (t->meta = calloc(1, sizeof *t->meta))) {
    G5Item *g = t->meta;
    char u[2048];
    g->age = -1;
    js_texto_raiz_em(m, mf, "name", g->name, sizeof g->name);
    if (!strcasecmp(g->name, "null")) g->name[0] = 0;   // o HDrezka responde name:"null"
    js_texto_raiz_em(m, mf, "description", g->plot, sizeof g->plot);
    anoDe(m, mf, g->name, g->year, sizeof g->year);
    notaDe(m, mf, g->rating, sizeof g->rating);
    generos(m, mf, g->genre, sizeof g->genre);
    g->duration = duracaoDe(m, mf);
    if (js_texto_raiz_em(m, mf, "background", u, sizeof u) && strlen(u) < sizeof g->backdrop && !strncmp(u, "http", 4))
      snprintf(g->backdrop, sizeof g->backdrop, "%s", u);
    t->ok = 1;
    for (v = js_array(m, mf, "videos"); v && v < mf && t->n < EPS_MAX; ) {
      const char *vf = js_fim(v);
      char vid[ID_TAM] = "";
      Ep e;
      if (!vf || *v != '{') break;
      memset(&e, 0, sizeof e);
      js_texto_raiz_em(v, vf, "id", vid, sizeof vid);
      if (!js_texto_raiz_em(v, vf, "title", e.nome, sizeof e.nome) || !e.nome[0]) js_texto_raiz_em(v, vf, "name", e.nome, sizeof e.nome);
      e.t = js_int(v, vf, "season", 1);
      e.e = js_int(v, vf, "episode", 0);
      if (e.e <= 0) e.e = js_int(v, vf, "number", t->n + 1);
      if (vid[0] && strlen(vid) < sizeof vid - 1) {
        if (t->n == cap) {
          Ep *q = realloc(t->eps, sizeof *q * (size_t)(cap + 40));
          if (!q) break;
          t->eps = q; cap += 40;
        }
        e.id = strdup(vid);
        if (e.id) t->eps[t->n++] = e;
      }
      v = js_prox(vf);
    }
  }
  free(corpo);
}
static void lerLinks(Tarefa *t) {
  char id[3 * ID_TAM + 1], chave[FONTEFALHA_CHAVE], *corpo;
  Stream *v = NULL;
  int n, k = 0;
  if (!nv_addon_id(id, sizeof id, t->id)) return;
  corpo = baixar(t->base, t->nome, 40, "/stream/%s/%s%s.json", t->tipoCat, id, "");
  if (!corpo) return;
  t->ok = 1;
  n = stream_extrair(corpo, t->nome, &v);
  free(corpo);
  fontefalha_addon_chave(t->base, chave, sizeof chave);
  for (int i = 0; v && i < n && k < LINKS_MAX; i++) {
    char tx[1200];
    int dup = 0;
    if (strncmp(v[i].url, "http://", 7) && strncmp(v[i].url, "https://", 8)) continue;   // o player daqui abre link, nao torrent
    snprintf(tx, sizeof tx, "%s\n%s", v[i].rotulo, v[i].descricao);
    if (jogos_nao_e_link(tx) || jogos_link_aviso(v[i].rotulo, v[i].descricao)) continue;
    for (int j = 0; j < k && !dup; j++) dup = !strcmp(v[j].url, v[i].url);
    if (dup) continue;
    if (k != i) v[k] = v[i];
    snprintf(v[k].addonChave, sizeof v[k].addonChave, "%s", chave);
    v[k].addonOrdem = t->ordem;
    k++;
  }
  if (!k) { free(v); v = NULL; }
  t->links = v; t->n = k;
}
static void *fio(void *arg) {
  Tarefa *t = arg;
  if (t->ger == ger && (t->tipo != T_LISTA || !t->busca || t->busca == gerBusca)) {
    if (t->tipo == T_MANIFESTO) lerManifesto(t);
    else if (t->tipo == T_LISTA) lerLista(t);
    else if (t->tipo == T_META) lerMeta(t);
    else lerLinks(t);
  }
  pthread_mutex_lock(&trava);
  t->prox = prontas; prontas = t;
  pthread_mutex_unlock(&trava);
  return NULL;
}
static int largar(Tarefa *t) {
  pthread_t f;
  if (pthread_create(&f, NULL, fio, t)) { tarefaSoltar(t); return 0; }
  pthread_detach(f);
  return 1;
}
static Tarefa *nova(int tipo, int f) {
  Tarefa *t = calloc(1, sizeof *t);
  if (!t) return NULL;
  t->tipo = tipo; t->ger = ger; t->fonte = f; t->ordem = f; t->versao = versaoAtual;
  snprintf(t->base, sizeof t->base, "%s", fontes[f].base);
  snprintf(t->nome, sizeof t->nome, "%s", fontes[f].nome);
  return t;
}

// --- a pagina do titulo so do addon ----------------------------------------------
static struct {
  int aberto, fonte, detalhe, nEps, ep, estado, n, serie;
  int pedido;           // descarta resposta de um pedido anterior
  char *id, tipo[24];
  G5Item it;
  Ep *eps;
  Stream *v;
} tit;
static int pedidos;

// --- tabelas (fio da tela) -------------------------------------------------------
static int cmpOrdem(const void *a, const void *b) {
  int x = *(const int *)a, y = *(const int *)b;
  if (listas[x].fonte != listas[y].fonte) return listas[x].fonte - listas[y].fonte;
  return x - y;
}
static void manifestoEntrou(Tarefa *t) {
  Fonte *f = &fontes[t->fonte];
  int fi = 0, se = 0, cheias = 0;
  for (int i = 0; i < t->n; i++) cheias += !t->listas[i].so_busca;
  if (!t->ok) { f->estado = VAD_F_MUDO; return; }
  if (!t->n) { f->estado = VAD_F_SEM_VOD; return; }
  f->estado = VAD_F_OK; f->listas = cheias;
  f->mostradas = cheias > VAD_GRANDE ? VAD_GRANDE_N : 0;
  for (int i = 0, b = 0; i < t->n && nListas < LISTAS_MAX; i++) {
    Lista *l = &listas[nListas];
    *l = t->listas[i]; t->listas[i].id = NULL;
    if (f->mostradas && !l->so_busca) {
      // As primeiras de cada tipo ficam na pagina; o resto em Categorias.
      if (l->filmes) l->soCateg = fi++ >= VAD_GRANDE_N;
      else l->soCateg = se++ >= VAD_GRANDE_N;
    }
    // Um addon com dezenas de listas nao vira dezenas de buscas.
    l->naBusca = l->pesquisa && b < 8;
    b += l->naBusca;
    ordem[nListas] = nListas;
    nListas++;
  }
  qsort(ordem, (size_t)nListas, sizeof *ordem, cmpOrdem);
}
static void entrar(Tarefa *t) {
  if (t->tipo == T_MANIFESTO) fiosMani--;
  else if (t->tipo == T_LISTA) fiosLista--;
  if (t->ger != ger) { tarefaSoltar(t); return; }
  rev++;
  if (t->tipo == T_MANIFESTO) manifestoEntrou(t);
  else if (t->tipo == T_LISTA) {
    Itens *r = &listas[t->lista].r[t->busca ? 1 : 0];
    if (t->busca && t->busca != gerBusca) { tarefaSoltar(t); return; }
    itensSoltar(r->v, r->n);
    r->v = t->itens; r->n = t->n; r->estado = t->ok ? VAD_L_PRONTA : VAD_L_FALHOU;
    t->itens = NULL; t->n = 0;
    printf("[vod-addons] %s / %s: %d titulo(s)%s\n", fontes[t->fonte].nome, listas[t->lista].nome, r->n, t->ok ? "" : " (sem resposta)");
    fflush(stdout);
  } else if (tit.aberto && t->lista == tit.pedido) {
    if (t->tipo == T_META) {
      tit.detalhe = t->ok ? 1 : 2;
      if (t->meta) {
        const G5Item *g = t->meta;
        if (g->plot[0]) snprintf(tit.it.plot, sizeof tit.it.plot, "%s", g->plot);
        if (g->year[0]) snprintf(tit.it.year, sizeof tit.it.year, "%s", g->year);
        if (g->rating[0]) snprintf(tit.it.rating, sizeof tit.it.rating, "%s", g->rating);
        if (g->genre[0]) snprintf(tit.it.genre, sizeof tit.it.genre, "%s", g->genre);
        if (g->backdrop[0]) snprintf(tit.it.backdrop, sizeof tit.it.backdrop, "%s", g->backdrop);
        if (g->duration > 0) tit.it.duration = g->duration;
      }
      tit.eps = t->eps; tit.nEps = t->n; t->eps = NULL; t->n = 0;
      // Um video so e o filme; dois ou mais sao episodios e a pessoa escolhe.
      if (tit.nEps > 1) { tit.it.kind = G5_SERIES; tit.serie = 1; tit.estado = VAD_L_PENDENTE; }
      else vad_ep_escolher(tit.nEps == 1 ? 0 : -1);
    } else {
      free(tit.v);
      tit.v = t->links; tit.n = t->n; tit.estado = t->ok ? VAD_L_PRONTA : VAD_L_FALHOU;
      t->links = NULL; t->n = 0;
    }
  }
  tarefaSoltar(t);
}
static void refazer(int perfil) {
  int n;
  tudoSoltar();
  perfilAtual = perfil; versaoAtual = addons_versao(); lidoEm = SDL_GetTicks();
  termo[0] = 0;
  vad_titulo_fechar();
  escolhaLer();
  if (!fontes) fontes = calloc(VAD_FONTES_MAX, sizeof *fontes);
  if (!listas) listas = calloc(LISTAS_MAX, sizeof *listas);
  if (!ordem) ordem = calloc(LISTAS_MAX, sizeof *ordem);
  if (!fontes || !listas || !ordem) return;
  n = addons_n();
  for (int i = 0; i < n && nFontes < VAD_FONTES_MAX; i++) {
    const char *b = addons_base(i), *nm = addons_nome(i);
    Fonte *f = &fontes[nFontes];
    if (!b || !b[0] || strlen(b) >= sizeof f->base) continue;
    // So fonte de links (Torrentio e afins) nao e lugar de catalogo: nem aparece.
    if (addons_sondado(i) && !addons_fornece(i, ADD_CATALOGO)) continue;
    memset(f, 0, sizeof *f);
    snprintf(f->base, sizeof f->base, "%s", b);
    snprintf(f->nome, sizeof f->nome, "%s", nm && nm[0] ? nm : "Add-on");
    snprintf(f->chave, sizeof f->chave, "%08x", (unsigned)(fnv(b, FNV0) >> 16));
    f->desligada = offAchar(f->chave) >= 0;
    f->estado = !addons_ativo(i) || addons_base_desligada(b) ? VAD_F_DESLIGADO : VAD_F_LENDO;
    nFontes++;
  }
}
unsigned vad_passo(int perfil) {
  Tarefa *t;
  if (perfil != perfilAtual || !fontes || versaoAtual != addons_versao()) refazer(perfil);
  if (!fontes || !listas || !ordem) return rev;
  pthread_mutex_lock(&trava); t = prontas; prontas = NULL; pthread_mutex_unlock(&trava);
  while (t) { Tarefa *p = t->prox; t->prox = NULL; entrar(t); t = p; }
  for (int i = 0; i < nFontes && fiosMani < FIOS_MANI; i++)
    if (fontes[i].estado == VAD_F_LENDO && !fontes[i].pediu) {
      fontes[i].pediu = 1;
      if ((t = nova(T_MANIFESTO, i)) && largar(t)) fiosMani++;
      else fontes[i].estado = VAD_F_MUDO;
    }
  return rev;
}
unsigned vad_revisao(void) { return rev; }
void vad_abrir(void) {
  Uint32 a = SDL_GetTicks();
  if (!fontes) return;
  if (a - lidoEm > VALE_MS) { perfilAtual = -1; return; }
  if (abertoEm && a - abertoEm < REPETE_MS) return;
  abertoEm = a ? a : 1;
  for (int i = 0; i < nFontes; i++) if (fontes[i].estado == VAD_F_MUDO) { fontes[i].estado = VAD_F_LENDO; fontes[i].pediu = 0; }
  for (int i = 0; i < nListas; i++) if (listas[i].r[0].estado == VAD_L_FALHOU) { listas[i].r[0].estado = VAD_L_PENDENTE; rev++; }
}
int vad_fontes_n(void) { return nFontes; }
int vad_fonte(int i, VadFonte *f) {
  if (i < 0 || i >= nFontes) return 0;
  snprintf(f->nome, sizeof f->nome, "%s", fontes[i].nome);
  f->estado = fontes[i].estado; f->ligada = !fontes[i].desligada;
  f->listas = fontes[i].listas; f->mostradas = fontes[i].mostradas;
  return 1;
}
int vad_lendo_fontes(void) { for (int i = 0; i < nFontes; i++) if (fontes[i].estado == VAD_F_LENDO) return 1; return 0; }
int vad_listas_n(void) { return nListas; }
int vad_ordem(int k) { return k >= 0 && k < nListas ? ordem[k] : -1; }
int vad_lista(int i, int busca, VadLista *l) {
  const Lista *x;
  if (i < 0 || i >= nListas) return 0;
  x = &listas[i];
  if (modo == VAD_SO_IPTV || fontes[x->fonte].desligada) return 0;
  if (busca ? !x->naBusca || !termo[0] : x->so_busca) return 0;
  memcpy(l->chave, x->chave, sizeof l->chave);
  snprintf(l->nome, sizeof l->nome, "%s", x->nome);
  snprintf(l->addon, sizeof l->addon, "%s", fontes[x->fonte].nome);
  l->fonte = x->fonte; l->filmes = x->filmes; l->series = x->series; l->soCategoria = x->soCateg;
  l->estado = x->r[!!busca].estado; l->n = x->r[!!busca].n;
  return 1;
}
static int daChave(const char *c) {
  static int ult;
  if (!c || c[0] != '\x02') return -1;
  if (ult < nListas && !strcmp(listas[ult].chave, c)) return ult;
  for (int i = 0; i < nListas; i++) if (!strcmp(listas[i].chave, c)) return ult = i;
  return -1;
}
const char *vad_nome_da_chave(const char *c) { int i = daChave(c); return i < 0 ? "" : listas[i].nome; }
const char *vad_addon_da_chave(const char *c) { int i = daChave(c); return i < 0 ? "" : fontes[listas[i].fonte].nome; }
const char *vad_addon_da_fonte(const char *s) {
  if (strncmp(s, "vad:", 4)) return "";
  for (int i = 0; i < nFontes; i++) if (!strcmp(fontes[i].chave, s + 4)) return fontes[i].nome;
  return "";
}
void vad_pedir(int i, int busca) {
  Itens *r;
  Tarefa *t;
  if (i < 0 || i >= nListas || fiosLista >= FIOS_LISTA) return;
  r = &listas[i].r[!!busca];
  if (r->estado != VAD_L_PENDENTE) return;
  t = nova(T_LISTA, listas[i].fonte);
  if (!t) return;
  t->lista = i; t->busca = busca ? gerBusca : 0;
  snprintf(t->tipoCat, sizeof t->tipoCat, "%s", listas[i].tipo);
  snprintf(t->id, sizeof t->id, "%s", listas[i].id);
  if (busca) snprintf(t->termo, sizeof t->termo, "%s", termo);
  else snprintf(t->genero, sizeof t->genero, "%s", listas[i].genero);
  if (largar(t)) { r->estado = VAD_L_LENDO; fiosLista++; }
  else r->estado = VAD_L_FALHOU;
}
void vad_buscar(const char *q) {
  char novo[sizeof termo];
  snprintf(novo, sizeof novo, "%s", q ? q : "");
  if (!strcmp(novo, termo)) return;
  snprintf(termo, sizeof termo, "%s", novo);
  gerBusca++; if (!gerBusca) gerBusca = 1;
  for (int i = 0; i < nListas; i++) listaZerar(&listas[i].r[1]);
  rev++;
}
int vad_busca_tem(int i) { return i >= 0 && i < nListas && listas[i].naBusca; }

int vad_ref(int l, int busca, int item) { return VAD_REF + (busca ? 0x08000000 : 0) + l * 128 + item; }
int vad_e_ref(int r) { return r >= VAD_REF; }
static const Item *itemDe(int ref, int *lista) {
  int busca, l, k;
  if (ref < VAD_REF) return NULL;
  ref -= VAD_REF; busca = ref >= 0x08000000; if (busca) ref -= 0x08000000;
  l = ref / 128; k = ref % 128;
  if (l >= nListas || k >= listas[l].r[busca].n) return NULL;
  *lista = l;
  return &listas[l].r[busca].v[k];
}
static void preencher(const Item *x, int l, G5Item *it) {
  memset(it, 0, sizeof *it);
  it->age = -1; it->adult = x->adulto;
  it->kind = x->serie ? G5_SERIES : G5_MOVIE;
  snprintf(it->source, sizeof it->source, "vad:%s", fontes[listas[l].fonte].chave);
  if (strlen(x->id) < sizeof it->id) snprintf(it->id, sizeof it->id, "%s", x->id);
  else snprintf(it->id, sizeof it->id, "h:%016llx", (unsigned long long)fnv(x->id, FNV0));
  snprintf(it->name, sizeof it->name, "%s", x->nome);
  snprintf(it->group, sizeof it->group, "%s", listas[l].chave);
  if (strlen(x->poster) < sizeof it->poster) snprintf(it->poster, sizeof it->poster, "%s", x->poster);
  if (strlen(x->fundo) < sizeof it->backdrop) snprintf(it->backdrop, sizeof it->backdrop, "%s", x->fundo);
  if (!strncmp(x->id, "tt", 2) && strspn(x->id + 2, "0123456789") == strlen(x->id + 2)) {
    if (!it->poster[0]) snprintf(it->poster, sizeof it->poster, "https://images.metahub.space/poster/medium/%.20s/img", x->id);
    if (!it->backdrop[0]) snprintf(it->backdrop, sizeof it->backdrop, "https://images.metahub.space/background/medium/%.20s/img", x->id);
  }
  snprintf(it->plot, sizeof it->plot, "%s", x->desc);
  snprintf(it->year, sizeof it->year, "%s", x->ano);
  snprintf(it->rating, sizeof it->rating, "%s", x->nota);
  snprintf(it->genre, sizeof it->genre, "%s", x->genero);
  it->duration = x->dur;
}
int vad_item(int ref, G5Item *it) {
  int l;
  const Item *x = itemDe(ref, &l);
  if (!x) return 0;
  preencher(x, l, it);
  return 1;
}
int vad_so_do_addon(int ref) {
  int l;
  const Item *x = itemDe(ref, &l);
  return x && (x->outro || !strncmp(x->id, "cnc:", 4));
}
int vad_cat_item(int ref, CatItem *it) {
  int l, ok = 0;
  const Item *x = itemDe(ref, &l);
  const char *s, *tipo;
  G5Item g;
  Jsw w;
  if (!x) return 0;
  preencher(x, l, &g);
  tipo = x->serie ? "series" : "movie";
  jsw_iniciar(&w); jsw_obj_ini(&w);
  jsw_cs(&w, "id", x->id); jsw_cs(&w, "type", tipo); jsw_cs(&w, "name", x->nome);
  if (x->poster[0] || g.poster[0]) jsw_cs(&w, "poster", x->poster[0] ? x->poster : g.poster);
  if (g.backdrop[0]) jsw_cs(&w, "background", g.backdrop);
  if (x->desc[0]) jsw_cs(&w, "description", x->desc);
  if (x->ano[0]) jsw_cs(&w, "releaseInfo", x->ano);
  if (x->nota[0]) jsw_cs(&w, "imdbRating", x->nota);
  jsw_obj_fim(&w);
  s = jsw_texto_final(&w);
  if (s) ok = desc_item_de_meta_addon(s, s + strlen(s), tipo, fontes[listas[l].fonte].base, it);
  jsw_livre(&w);
  return ok && it->imdb[0] && (it->poster[0] || it->backdrop[0]);
}

// --- titulo ------------------------------------------------------------------------
void vad_titulo_fechar(void) {
  epsSoltar(tit.eps, tit.nEps); free(tit.v); free(tit.id);
  memset(&tit, 0, sizeof tit);
  tit.ep = -1;
}
int vad_titulo_abrir(int ref) {
  int l;
  const Item *x = itemDe(ref, &l);
  Tarefa *t;
  if (!x) return 0;
  vad_titulo_fechar();
  preencher(x, l, &tit.it);
  tit.id = strdup(x->id);
  if (!tit.id) return 0;
  snprintf(tit.tipo, sizeof tit.tipo, "%s", x->tipo);
  tit.aberto = 1; tit.fonte = listas[l].fonte; tit.pedido = ++pedidos; tit.estado = VAD_L_LENDO;
  t = nova(T_META, tit.fonte);
  if (t) {
    t->lista = tit.pedido;
    snprintf(t->tipoCat, sizeof t->tipoCat, "%s", tit.tipo);
    snprintf(t->id, sizeof t->id, "%s", tit.id);
  }
  if (!t || !largar(t)) { tit.detalhe = 2; vad_ep_escolher(-1); }
  return 1;
}
const G5Item *vad_titulo(void) { return tit.aberto ? &tit.it : NULL; }
int vad_titulo_detalhe(void) { return tit.detalhe; }
int vad_eps_n(void) { return tit.serie ? tit.nEps : 0; }
int vad_ep(int i, VadEp *e) {
  if (!tit.serie || i < 0 || i >= tit.nEps) return 0;
  snprintf(e->nome, sizeof e->nome, "%s", tit.eps[i].nome);
  e->temporada = tit.eps[i].t; e->episodio = tit.eps[i].e;
  return 1;
}
int vad_ep_atual(void) { return tit.serie ? tit.ep : -1; }
void vad_ep_escolher(int i) {
  Tarefa *t;
  if (!tit.aberto) return;
  free(tit.v); tit.v = NULL; tit.n = 0;
  if (i >= tit.nEps) i = -1;
  tit.ep = i; tit.pedido = ++pedidos;
  if (i < 0 && tit.serie) { tit.estado = VAD_L_PENDENTE; return; }
  tit.estado = VAD_L_FALHOU;
  t = nova(T_LINKS, tit.fonte);
  if (!t) return;
  t->lista = tit.pedido;
  snprintf(t->tipoCat, sizeof t->tipoCat, "%s", tit.tipo);
  snprintf(t->id, sizeof t->id, "%s", i >= 0 ? tit.eps[i].id : tit.id);
  if (largar(t)) tit.estado = VAD_L_LENDO;
}
int vad_links_estado(void) { return tit.estado; }
int vad_links_n(void) { return tit.n; }
int vad_link(int i, VadLink *l) {
  const Stream *s;
  if (i < 0 || i >= tit.n) return 0;
  s = &tit.v[i];
  memset(l, 0, sizeof *l);
  jogos_link_texto(s->rotulo, s->descricao, fontes[tit.fonte].nome, l->nome, sizeof l->nome, l->detalhe, sizeof l->detalhe);
  snprintf(l->addon, sizeof l->addon, "%s", fontes[tit.fonte].nome);
  l->altura = s->altura;
  return 1;
}
void vad_links_repetir(void) { if (tit.aberto && tit.estado != VAD_L_LENDO) vad_ep_escolher(tit.ep); }
int vad_links_tocar(CatItem *it, struct Stream **out) {
  *out = NULL;
  if (!tit.aberto || tit.n < 1) return 0;
  *out = malloc(sizeof **out * (size_t)tit.n);
  if (!*out) return 0;
  memcpy(*out, tit.v, sizeof **out * (size_t)tit.n);
  memset(it, 0, sizeof *it);
  // "g5-" = titulo do Guia: o ponto fica nesta TV, como o do IPTV. O id do
  // addon passa de 63 bytes; o resumo dele e estavel.
  snprintf(it->imdb, sizeof it->imdb, "g5-vad:%016llx", (unsigned long long)fnv(tit.id, fnv(fontes[tit.fonte].base, FNV0)));
  snprintf(it->titulo, sizeof it->titulo, "%s", tit.it.name);
  snprintf(it->tipo, sizeof it->tipo, "%s", tit.serie ? "series" : "movie");
  snprintf(it->poster, sizeof it->poster, "%s", tit.it.poster);
  snprintf(it->backdrop, sizeof it->backdrop, "%s", tit.it.backdrop[0] ? tit.it.backdrop : tit.it.poster);
  snprintf(it->meta, sizeof it->meta, "%s", tit.it.year);
  snprintf(it->sinopse, sizeof it->sinopse, "%s", tit.it.plot);
  if (tit.serie && tit.ep >= 0) {
    it->temporada = tit.eps[tit.ep].t; it->episodio = tit.eps[tit.ep].e;
    snprintf(it->nomeEpisodio, sizeof it->nomeEpisodio, "%s", tit.eps[tit.ep].nome);
  }
  return tit.n;
}
