// Ver legasync.h: a parte pura (hash e nomes por perfil).
#include "legasync.h"
#include "js.h"
#include "jsw.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

unsigned long long legasync_hash(unsigned long long h, const char *s) {
  if (!h) h = 1469598103934665603ULL;
  for (const unsigned char *p = (const unsigned char *)(s ? s : ""); *p; p++) { h ^= *p; h *= 1099511628211ULL; }
  h ^= 0xff; h *= 1099511628211ULL;   // separador: "ab"+"c" != "a"+"bc"
  return h;
}

// Troca a primeira ocorrencia de `de` por `para`; sem `de`, copia.
static void trocar(const char *s, const char *de, const char *para, char *dst, unsigned n) {
  const char *p = de[0] ? strstr(s, de) : NULL;
  if (!n) return;
  if (!p) { snprintf(dst, n, "%s", s); return; }
  snprintf(dst, n, "%.*s%s%s", (int)(p - s), s, para, p + strlen(de));
}

void legasync_nome_generico(const char *nome, int perfil, char *dst, unsigned n) {
  char de[24];
  snprintf(de, sizeof de, "-p%d", perfil);
  // "-p3-" ou "-p3." (nunca o "-p3" de "-p31"): o perfil termina no '-' ou '.'.
  { char a[28], b[28];
    snprintf(a, sizeof a, "%s-", de); snprintf(b, sizeof b, "%s.", de);
    if (strstr(nome, a)) { trocar(nome, a, "-p{P}-", dst, n); return; }
    if (strstr(nome, b)) { trocar(nome, b, "-p{P}.", dst, n); return; } }
  snprintf(dst, n, "%s", nome);
}

void legasync_nome_local(const char *generico, int perfil, char *dst, unsigned n) {
  char para[24];
  snprintf(para, sizeof para, "-p%d", perfil);
  trocar(generico, "-p{P}", para, dst, n);
}

// --- copia por arquivo (v3) ----------------------------------------------------
// Ver legasync.h ("POR ARQUIVO"). Tudo aqui e puro: sem disco, sem rede.

void ls_copia_limpar(LsCopia *c) {
  if (!c) return;
  for (int i = 0; i < c->n; i++) { free(c->a[i].c); c->a[i].c = NULL; }
  c->n = 0; c->conta = 0;
  c->desligado = 0; c->ajChaves = c->ajPerfil = 0;
}

LsArq *ls_achar(LsCopia *c, const char *g) {
  for (int i = 0; c && g && i < c->n; i++) if (!strcmp(c->a[i].g, g)) return &c->a[i];
  return NULL;
}

LsArq *ls_por(LsCopia *c, const char *g) {
  LsArq *e = ls_achar(c, g);
  if (e) return e;
  if (!c || !g || !g[0] || strlen(g) >= sizeof c->a[0].g || c->n >= LS_MAX_ENT) return NULL;
  e = &c->a[c->n++];
  memset(e, 0, sizeof *e);
  snprintf(e->g, sizeof e->g, "%s", g);
  return e;
}

LsArq *ls_por_vivo(LsCopia *c, const char *g) {
  LsArq *e = ls_por(c, g);
  if (e || !c || !g || !g[0] || strlen(g) >= sizeof c->a[0].g) return e;
  for (int i = 0; i < c->n; i++) if (!c->a[i].h && (!e || c->a[i].t < e->t)) e = &c->a[i];
  if (!e) return NULL;
  free(e->c);
  memset(e, 0, sizeof *e);
  snprintf(e->g, sizeof e->g, "%s", g);
  return e;
}

int ls_nome_extra(const char *g) {
  static const char *const extras[] = { "legacytube-", "fileirasui-", "fontepref-", "salvos-org-",
                                        "arte-escolhida-", "lembretes-", "guia-lembretes-", "ajustes-tv-", "posteres-p",
                                        "arena-times-", "arena-ligas-", "arena-lembretes-", "lm-addon-", "rotas-p", "legacymusic-colecao-p" };
  for (unsigned i = 0; g && i < sizeof extras / sizeof *extras; i++)
    if (!strncmp(g, extras[i], strlen(extras[i]))) return 1;
  return 0;
}

int ls_nome_permitido(const char *n) {
  static const char *const pre[] = {
    "livetv-contas-", "m3u-", "xtream-", "stalker-", "ltv-urls", "ltv-fontes", "guia-categorias-",
    "guia-ltv-fav-", "guia-addons-", "ltv-epgmapa", "legacytube-", "fileirasui-", "fontepref-p",
    "salvos-org-", "arte-escolhida-", "lembretes-", "guia-filtro-", "guia-lembretes-", "ajustes-tv-", "posteres-p",
    "arena-times-", "arena-ligas-", "arena-lembretes-", "lm-addon-", "rotas-p", "legacymusic-colecao-p" };
  if (!n || !n[0] || strchr(n, '/') || strchr(n, '\\') || strstr(n, "..")) return 0;
  if (!strncmp(n, "m3u-cache", 9) || !strncmp(n, "arena-cache", 11)) return 0;          // cache de lista/arena nunca viaja
  for (unsigned i = 0; i < sizeof pre / sizeof *pre; i++)
    if (!strncmp(n, pre[i], strlen(pre[i]))) return 1;
  return 0;
}

int ls_vence(const LsArq *local, const LsArq *remoto) {
  long long lt;
  if (!remoto) return 0;
  if (local && local->h == remoto->h) return 0;      // ja igual (ou os dois apagados)
  if (remoto->h && !remoto->c) return 0;              // marca sem conteudo ("fora"): nada a aplicar
  lt = local ? local->t : -1;                         // ausente perde de qualquer marca
  return remoto->t > lt;
}

static int copiarArq(LsArq *dst, const LsArq *src) {
  char *c = NULL;
  if (src->c && !(c = strdup(src->c))) return 0;
  free(dst->c);
  dst->c = c; dst->h = src->h; dst->t = src->t;
  return 1;
}

int ls_mesclar(LsCopia *base, const LsCopia *outra) {
  int n = 0;
  for (int i = 0; outra && i < outra->n; i++) {
    const LsArq *r = &outra->a[i];
    LsArq *l = ls_achar(base, r->g);
    if (l && l->h == r->h) {                          // o mesmo conteudo: vale a marca mais nova
      if (r->t > l->t) l->t = r->t;
      if (!l->c && r->c) l->c = strdup(r->c);         // o daqui sumiu depois da conferencia (exportarCom)
      continue;
    }
    if (!ls_vence(l, r)) continue;
    if (!l && !(l = ls_por(base, r->g))) continue;
    if (copiarArq(l, r)) n++;
  }
  return n;
}

unsigned long long ls_impressao(const LsCopia *c) {
  unsigned long long soma = 0;
  for (int i = 0; c && i < c->n; i++) {
    char hx[20];
    if (!c->a[i].h) continue;
    snprintf(hx, sizeof hx, "%llx", c->a[i].h);
    soma += legasync_hash(legasync_hash(0, c->a[i].g), hx);   // soma: a ordem nao conta
  }
  return soma;
}

// Fim da string JSON que comeca na aspa `p` (aponta para a aspa de fechamento).
static const char *fimCadeia(const char *p, const char *f) {
  for (p++; p < f && *p; p++) {
    if (*p == '\\' && p + 1 < f) { p++; continue; }
    if (*p == '"') return p;
  }
  return NULL;
}

// Cada par "chave":"valor" de um objeto plano [o, of). 0 = parou no meio.
typedef void (*LsPar)(void *u, const char *chave, const char *v, const char *vf);
static int pares(const char *o, const char *of, LsPar cb, void *u) {
  const char *k = o + 1;
  while (k < of) {
    const char *kf, *v, *vf;
    char chave[96];
    while (k < of && *k != '"') k++;
    if (k >= of) return 1;
    if (!(kf = fimCadeia(k, of))) return 0;
    if ((size_t)(kf - k - 1) >= sizeof chave) {          // chave longa demais: pula o par
      v = kf + 1;
      while (v < of && (*v == ' ' || *v == ':')) v++;
      if (v >= of || *v != '"' || !(vf = fimCadeia(v, of))) return 0;
      k = vf + 1; continue;
    }
    if (!js_cadeia_exata(k, chave, sizeof chave)) return 0;
    v = kf + 1;
    while (v < of && (*v == ' ' || *v == ':')) v++;
    if (v >= of || *v != '"' || !(vf = fimCadeia(v, of))) return 0;
    cb(u, chave, v, vf);
    k = vf + 1;
  }
  return 1;
}

typedef struct { LsCopia *c; long long t; int falhou; } LeituraCopia;
static void parArquivo(void *u, const char *g, const char *v, const char *vf) {
  LeituraCopia *l = u;
  LsArq *e;
  char *val = malloc((size_t)(vf - v) + 1);
  if (!val) { l->falhou = 1; return; }
  if (!js_cadeia_exata(v, val, (size_t)(vf - v) + 1) || !(e = ls_por(l->c, g))) { free(val); l->falhou = 1; return; }
  free(e->c);
  e->c = val;
  e->h = val[0] ? legasync_hash(0, val) : 0;
  e->t = l->t;
}
static void parMarca(void *u, const char *g, const char *v, const char *vf) {
  LeituraCopia *l = u;
  char m[64];
  unsigned long long h = 0;
  long long t = 0;
  LsArq *e;
  (void)vf;
  if (!js_cadeia_exata(v, m, sizeof m) || sscanf(m, "%llx:%lld", &h, &t) != 2) return;
  e = ls_achar(l->c, g);
  if (e && e->c) { e->t = t; return; }                // o conteudo diz o hash; a marca, quando
  if (!e && !(e = ls_por(l->c, g))) return;
  e->h = h; e->t = t;                                 // sem conteudo: apagado (h 0) ou "fora"
}

int ls_copia_ler(const char *o, LsCopia *c) {
  const char *of, *arq, *af, *mar, *mf;
  LeituraCopia l;
  int v;
  ls_copia_limpar(c);
  if (!o || *o != '{' || !(of = js_fim(o))) return 0;
  v = (int)js_num(o, of, "v", 1);
  memset(&l, 0, sizeof l);
  l.c = c;
  // v1/v2 (betas antigos): sem marca por arquivo. Conta como a de uma TV que
  // migrou (t 1): so preenche o que falta, nunca troca o que esta aqui.
  l.t = v >= 3 ? (long long)js_num(o, of, "t", 0) : 1;
  arq = js_valor_raiz_em(o, of, "arquivos");
  if (!arq || *arq != '{' || !(af = js_fim(arq))) return 0;
  if (!pares(arq, af, parArquivo, &l) || l.falhou) { ls_copia_limpar(c); return 0; }
  if (v >= 3 && (mar = js_valor_raiz_em(o, of, "marcas")) && *mar == '{' && (mf = js_fim(mar)))
    if (!pares(mar, mf, parMarca, &l)) { ls_copia_limpar(c); return 0; }
  return 1;
}

char *ls_copia_texto(const LsCopia *c, const char *de, size_t maxBytes) {
  Jsw w;
  size_t total = 0;
  long long tMax = 0;
  char hx[24], *r = NULL;
  int fora = 0;
  unsigned char vai[LS_MAX_ENT];
  if (!c) return NULL;
  memset(vai, 0, sizeof vai);
  // Live TV primeiro: vai sempre (passou do teto = nao envia nada); extras
  // enquanto cabem. O extra que nao coube leva so a marca, e o nome em "fora".
  for (int pass = 0; pass < 2; pass++)
    for (int i = 0; i < c->n; i++) {
      const LsArq *e = &c->a[i];
      size_t k;
      if (!e->h || !e->c || ls_nome_extra(e->g) != pass) continue;
      k = strlen(e->c);
      if (pass && total + k > maxBytes) { fora++; continue; }
      total += k; vai[i] = 1;
    }
  if (total > maxBytes) return NULL;
  for (int i = 0; i < c->n; i++) if (c->a[i].t > tMax) tMax = c->a[i].t;
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_ci(&w, "v", 3);          // 3: marca por arquivo ("marcas")
  jsw_ci(&w, "t", tMax);
  snprintf(hx, sizeof hx, "%llx", ls_impressao(c));
  jsw_cs(&w, "h", hx);
  jsw_cs(&w, "de", de ? de : "");
  jsw_chave(&w, "arquivos");
  jsw_obj_ini(&w);
  for (int i = 0; i < c->n; i++) if (vai[i]) jsw_cs(&w, c->a[i].g, c->a[i].c);
  jsw_obj_fim(&w);
  jsw_chave(&w, "marcas");
  jsw_obj_ini(&w);
  for (int i = 0; i < c->n; i++) {
    char m[48];
    snprintf(m, sizeof m, "%llx:%lld", c->a[i].h, c->a[i].t);
    jsw_cs(&w, c->a[i].g, m);
  }
  jsw_obj_fim(&w);
  // Os betas da 2.0.9 (copia v2) apagam o extra ausente que nao esteja aqui.
  if (fora) {
    jsw_chave(&w, "fora");
    jsw_arr_ini(&w);
    for (int i = 0; i < c->n; i++)
      if (!vai[i] && c->a[i].h && c->a[i].c && ls_nome_extra(c->a[i].g)) jsw_str(&w, c->a[i].g);
    jsw_arr_fim(&w);
  }
  jsw_obj_fim(&w);
  if (jsw_texto_final(&w)) r = strdup(jsw_texto_final(&w));
  jsw_livre(&w);
  return r;
}

// Estado local: "v\t3", "recebido\t0|1", "conta\t<hash>", "desligado\t1" e
// "ajustes\t<chaves>\t<do perfil>" quando ha, e uma linha por arquivo
// "m\t<hash>\t<t>\t<nome generico>". O formato antigo ("hash\t..\nt\t..")
// vira tLegado: a TV ja trocava copias com a conta.
int ls_estado_ler(const char *s, LsCopia *m, int *recebido, long long *tLegado) {
  unsigned long long h = 0, hp = 0;
  long long t = 0;
  ls_copia_limpar(m);
  if (recebido) *recebido = 0;
  if (tLegado) *tLegado = 0;
  if (!s || !*s) return 0;
  if (!strncmp(s, "hash\t", 5)) {
    if (sscanf(s, "hash\t%llx\nt\t%lld", &h, &t) == 2 && h) {
      if (recebido) *recebido = 1;
      if (tLegado) *tLegado = t > 1 ? t : 1;
    }
    return 1;
  }
  for (const char *l = s; l && *l;) {
    const char *f = strchr(l, '\n');
    size_t n = f ? (size_t)(f - l) : strlen(l);
    char linha[160], g[96];
    int r;
    if (n < sizeof linha) {
      memcpy(linha, l, n); linha[n] = 0;
      if (sscanf(linha, "recebido\t%d", &r) == 1) { if (recebido) *recebido = r != 0; }
      else if (sscanf(linha, "conta\t%llx", &h) == 1) m->conta = h;
      else if (sscanf(linha, "desligado\t%d", &r) == 1) m->desligado = r != 0;
      else if (sscanf(linha, "ajustes\t%llx\t%llx", &h, &hp) == 2) { m->ajChaves = h; m->ajPerfil = hp; }
      else if (sscanf(linha, "m\t%llx\t%lld\t%95[^\n]", &h, &t, g) == 3) {
        LsArq *e = ls_por(m, g);
        if (e) { e->h = h; e->t = t; }
      }
    }
    l = f ? f + 1 : NULL;
  }
  return 1;
}

char *ls_estado_texto(const LsCopia *m, int recebido) {
  size_t cap = 144 + (size_t)(m ? m->n : 0) * 120;
  char *s = malloc(cap);
  size_t w;
  if (!s) return NULL;
  w = (size_t)snprintf(s, cap, "v\t3\nrecebido\t%d\n", recebido ? 1 : 0);
  if (m && m->conta) w += (size_t)snprintf(s + w, cap - w, "conta\t%llx\n", m->conta);
  if (m && m->desligado) w += (size_t)snprintf(s + w, cap - w, "desligado\t1\n");
  if (m && m->ajChaves) w += (size_t)snprintf(s + w, cap - w, "ajustes\t%llx\t%llx\n", m->ajChaves, m->ajPerfil);
  for (int i = 0; m && i < m->n && w < cap; i++)
    w += (size_t)snprintf(s + w, cap - w, "m\t%llx\t%lld\t%s\n", m->a[i].h, m->a[i].t, m->a[i].g);
  return s;
}
