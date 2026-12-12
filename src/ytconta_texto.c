// Ver ytconta.h: a parte pura (sem rede, sem GL), testada em tests/ytconta.c.
#include "ytconta.h"
#include "ltbib.h"
#include "js.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int ytc_escopo_youtube(const char *esc) {
  static const char *const aceitos[] = { "https://www.googleapis.com/auth/youtube",
                                         "https://www.googleapis.com/auth/youtube.force-ssl" };
  const char *p = esc;
  if (!esc) return 0;
  while (*p) {
    size_t n;
    while (*p == ' ' || *p == ',') p++;
    n = strcspn(p, " ,");
    for (unsigned i = 0; n && i < sizeof aceitos / sizeof *aceitos; i++)
      if (strlen(aceitos[i]) == n && !strncmp(p, aceitos[i], n)) return 1;
    p += n;
  }
  return 0;
}

int ytc_token_ler(const char *txt, char *ref, size_t nRef, char *esc, size_t nEsc, int *copiado) {
  const char *l = txt;
  if (nRef) ref[0] = 0;
  if (nEsc) esc[0] = 0;
  if (copiado) *copiado = 0;
  if (!txt || !nRef || !nEsc) return 0;
  while (*l) {
    size_t n = strcspn(l, "\r\n");
    if (l == txt) { if (n < nRef) { memcpy(ref, l, n); ref[n] = 0; } }
    else if (n > 6 && !strncmp(l, "scope ", 6)) { if (n - 6 < nEsc) { memcpy(esc, l + 6, n - 6); esc[n - 6] = 0; } }
    else if (n == 10 && !strncmp(l, "yt copiado", 10)) { if (copiado) *copiado = 1; }
    l += n;
    while (*l == '\r' || *l == '\n') l++;
  }
  return ref[0] != 0;
}

void ytc_token_texto(const char *ref, const char *esc, int copiado, char *dst, size_t n) {
  if (!n) return;
  snprintf(dst, n, "%s\nscope %s\n%s", ref ? ref : "", esc ? esc : "", copiado ? "yt copiado\n" : "");
}

int ytc_migrar_youtube(int temYt, const char *refDrive, const char *escDrive, int copiado) {
  return !temYt && !copiado && refDrive && refDrive[0] && ytc_escopo_youtube(escDrive);
}

int ytc_canal_id(const char *url, char *id, size_t n) {
  const char *p;
  size_t k = 0;
  if (n) id[0] = 0;
  if (!url || !n || !(p = strstr(url, "/channel/"))) return 0;
  p += 9;
  while ((isalnum((unsigned char)p[k]) || p[k] == '-' || p[k] == '_') && k + 1 < n) { id[k] = p[k]; k++; }
  id[k] = 0;
  // Id de canal: "UC" + 22 caracteres. Outro formato nao vai para a API.
  if (k < 3 || strncmp(id, "UC", 2)) { id[0] = 0; return 0; }
  return 1;
}

void ytc_canal_url(const char *id, char *dst, size_t n) {
  snprintf(dst, n, "https://www.youtube.com/channel/%s", id ? id : "");
}

long ytc_duracao_iso(const char *s) {
  long tot = 0, v = 0;
  int tempo = 0, temNum = 0;
  if (!s || *s != 'P') return 0;
  for (s++; *s; s++) {
    if (*s >= '0' && *s <= '9') { v = v * 10 + (*s - '0'); temNum = 1; continue; }
    if (*s == 'T') { tempo = 1; continue; }
    if (!temNum) return 0;
    switch (*s) {
      case 'W': tot += v * 7 * 86400; break;
      case 'D': tot += v * 86400; break;
      case 'H': tot += v * 3600; break;
      case 'M': tot += tempo ? v * 60 : 0; break;   // mes (antes do T) nao existe em video
      case 'S': tot += v; break;
      case '.': while (s[1] >= '0' && s[1] <= '9') s++; tot += v; v = 0; temNum = 0; if (s[1] == 'S') s++; continue;
      default: return 0;
    }
    v = 0; temNum = 0;
  }
  return tot;
}

// O Google manda {"error":{"code":403,"errors":[{"reason":"quotaExceeded"}],
// "status":"PERMISSION_DENIED","details":[{"reason":"SERVICE_DISABLED"}]}}.
int ytc_erro(int status, const char *json) {
  const char *j = json ? json : "";
  if (status >= 200 && status < 300) return YTC_E_NADA;
  if (status == 401) return YTC_E_TOKEN;
  if (strstr(j, "\"quotaExceeded\"") || strstr(j, "\"dailyLimitExceeded\"") || strstr(j, "\"rateLimitExceeded\"") ||
      strstr(j, "\"RATE_LIMIT_EXCEEDED\""))
    return YTC_E_COTA;
  if (strstr(j, "\"accessNotConfigured\"") || strstr(j, "\"SERVICE_DISABLED\"")) return YTC_E_API;
  if (strstr(j, "\"insufficientPermissions\"") || strstr(j, "\"ACCESS_TOKEN_SCOPE_INSUFFICIENT\"")) return YTC_E_ESCOPO;
  if (status == 403 && strstr(j, "\"forbidden\"") && strstr(j, "\"usageLimits\"")) return YTC_E_COTA;
  return YTC_E_OUTRO;
}

int ytc_proxima(const char *json, char *tok, size_t n) {
  if (n) tok[0] = 0;
  return json && js_texto_raiz(json, "nextPageToken", tok, n) && tok[0];
}

// O objeto `chave` da raiz de [ini,fim) e o fim dele. NULL sem ele.
static const char *objeto(const char *ini, const char *fim, const char *chave, const char **oFim) {
  const char *v = js_valor_raiz_em(ini, fim, chave);
  if (!v || *v != '{') return NULL;
  *oFim = js_fim(v);
  return v;
}

// A melhor miniatura que nao e grande demais: medium (240/320), high, default.
static void miniatura(const char *sn, const char *snFim, char *dst, size_t n) {
  static const char *const ordem[] = { "medium", "high", "default" };
  const char *tf, *t = objeto(sn, snFim, "thumbnails", &tf);
  if (n) dst[0] = 0;
  for (unsigned i = 0; t && i < sizeof ordem / sizeof *ordem; i++) {
    const char *of, *o = objeto(t, tf, ordem[i], &of);
    if (o && js_texto_raiz_em(o, of, "url", dst, n) && dst[0]) return;
  }
}

// Texto da raiz de um objeto, sem guardar lixo quando falta.
static void raiz(const char *ini, const char *fim, const char *chave, char *dst, size_t n) {
  if (!js_texto_raiz_em(ini, fim, chave, dst, n)) dst[0] = 0;
}

int ytc_ler_canal(const char *json, char *id, size_t nId, char *nome, size_t nNome) {
  const char *el = json ? js_array(json, NULL, "items") : NULL, *f, *sn, *snf;
  if (nId) id[0] = 0;
  if (nNome) nome[0] = 0;
  if (!el || *el != '{') return 0;
  f = js_fim(el);
  raiz(el, f, "id", id, nId);
  if ((sn = objeto(el, f, "snippet", &snf))) raiz(sn, snf, "title", nome, nNome);
  return id[0] != 0;
}

int ytc_ler_subs(const char *json, YtcCanal *out, int *n, int max) {
  int lidos = 0;
  for (const char *el = json ? js_array(json, NULL, "items") : NULL; el && *el == '{'; el = js_prox(js_fim(el))) {
    const char *f = js_fim(el), *sn, *snf, *rs, *rsf;
    YtcCanal c;
    memset(&c, 0, sizeof c);
    raiz(el, f, "id", c.subId, sizeof c.subId);
    if (!(sn = objeto(el, f, "snippet", &snf))) continue;
    raiz(sn, snf, "title", c.nome, sizeof c.nome);
    // resourceId.channelId e o canal seguido; snippet.channelId e o da pessoa.
    if ((rs = objeto(sn, snf, "resourceId", &rsf))) raiz(rs, rsf, "channelId", c.canalId, sizeof c.canalId);
    miniatura(sn, snf, c.avatar, sizeof c.avatar);
    if (!c.canalId[0] || !c.subId[0]) continue;
    { int rep = 0;
      for (int i = 0; i < *n && !rep; i++) rep = !strcmp(out[i].canalId, c.canalId);
      if (rep) continue; }
    if (*n >= max) break;
    out[(*n)++] = c;
    lidos++;
  }
  return lidos;
}

int ytc_ler_listas(const char *json, YtcLista *out, int *n, int max) {
  int lidos = 0;
  for (const char *el = json ? js_array(json, NULL, "items") : NULL; el && *el == '{'; el = js_prox(js_fim(el))) {
    const char *f = js_fim(el), *sn, *snf, *cd, *cdf;
    YtcLista l;
    memset(&l, 0, sizeof l);
    raiz(el, f, "id", l.id, sizeof l.id);
    if ((sn = objeto(el, f, "snippet", &snf))) {
      raiz(sn, snf, "title", l.titulo, sizeof l.titulo);
      miniatura(sn, snf, l.capa, sizeof l.capa);
    }
    if ((cd = objeto(el, f, "contentDetails", &cdf))) l.n = (int)js_num(cd, cdf, "itemCount", 0);
    if (!l.id[0]) continue;
    if (*n >= max) break;
    out[(*n)++] = l;
    lidos++;
  }
  return lidos;
}

static long long quandoIso(const char *s) { long long ms = js_ms_iso(s); return ms > 0 ? ms / 1000 : 0; }

int ytc_ler_itens(const char *json, YtcVideo *out, int *n, int max) {
  int lidos = 0;
  for (const char *el = json ? js_array(json, NULL, "items") : NULL; el && *el == '{'; el = js_prox(js_fim(el))) {
    const char *f = js_fim(el), *sn, *snf, *cd, *cdf, *rs, *rsf;
    char data[40] = "";
    YtcVideo v;
    memset(&v, 0, sizeof v);
    if (!(sn = objeto(el, f, "snippet", &snf))) continue;
    raiz(sn, snf, "title", v.titulo, sizeof v.titulo);
    // O dono do video (videoOwner*); channelTitle/channelId sao os da playlist.
    raiz(sn, snf, "videoOwnerChannelTitle", v.canal, sizeof v.canal);
    raiz(sn, snf, "videoOwnerChannelId", v.canalId, sizeof v.canalId);
    if ((rs = objeto(sn, snf, "resourceId", &rsf))) raiz(rs, rsf, "videoId", v.id, sizeof v.id);
    if ((cd = objeto(el, f, "contentDetails", &cdf))) {
      if (!v.id[0]) raiz(cd, cdf, "videoId", v.id, sizeof v.id);
      raiz(cd, cdf, "videoPublishedAt", data, sizeof data);
      v.quando = quandoIso(data);
    }
    // Video apagado ou privado: sem dono e com titulo "Deleted/Private video".
    if (!v.id[0] || !v.canalId[0]) continue;
    if (*n >= max) break;
    out[(*n)++] = v;
    lidos++;
  }
  return lidos;
}

int ytc_ler_videos(const char *json, YtcVideo *out, int *n, int max) {
  int lidos = 0;
  for (const char *el = json ? js_array(json, NULL, "items") : NULL; el && *el == '{'; el = js_prox(js_fim(el))) {
    const char *f = js_fim(el), *sn, *snf, *cd, *cdf;
    char data[40] = "", dur[40] = "", cat[12] = "";
    YtcVideo v;
    memset(&v, 0, sizeof v);
    raiz(el, f, "id", v.id, sizeof v.id);
    if ((sn = objeto(el, f, "snippet", &snf))) {
      raiz(sn, snf, "title", v.titulo, sizeof v.titulo);
      raiz(sn, snf, "channelTitle", v.canal, sizeof v.canal);
      raiz(sn, snf, "channelId", v.canalId, sizeof v.canalId);
      raiz(sn, snf, "publishedAt", data, sizeof data);
      raiz(sn, snf, "categoryId", cat, sizeof cat);
      v.quando = quandoIso(data);
      v.cat = atoi(cat);
    }
    if ((cd = objeto(el, f, "contentDetails", &cdf))) { raiz(cd, cdf, "duration", dur, sizeof dur); v.dur = ytc_duracao_iso(dur); }
    if (!v.id[0] || !v.titulo[0]) continue;
    if (*n >= max) break;
    out[(*n)++] = v;
    lidos++;
  }
  return lidos;
}

void ytc_item(const YtcVideo *v, LtItem *it) {
  memset(it, 0, sizeof *it);
  snprintf(it->id, sizeof it->id, "%s", v->id);
  snprintf(it->titulo, sizeof it->titulo, "%s", v->titulo);
  snprintf(it->canal, sizeof it->canal, "%s", v->canal);
  // A capa do proprio id (o cartao corta as faixas da hqdefault em "cover").
  snprintf(it->capa, sizeof it->capa, "https://i.ytimg.com/vi/%s/hqdefault.jpg", v->id);
  if (v->canalId[0]) ytc_canal_url(v->canalId, it->canalUrl, sizeof it->canalUrl);
  it->duracao = v->dur > 0 ? v->dur : 0;
  it->quando = v->quando;
}

// --- cache --------------------------------------------------------------------
// Formato (uma linha por registro, TAB entre os campos; TAB/quebra viram espaco):
//   ytc 1
//   t  <quando> <subsCompleta> <cotaDia> <apiAvisada>
//   c  <meuId> <meuNome>
//   s  <canalId> <subId> <nome> <avatar>
//   p  <id> <n> <titulo> <capa>
//   l  <id> <dur> <quando> <cat> <canalId> <titulo> <canal>
static void campo(char *d, size_t n, const char *s) {
  size_t i = 0;
  for (; s && *s && i + 1 < n; s++) d[i++] = (*s == '\t' || *s == '\n' || *s == '\r') ? ' ' : *s;
  if (n) d[i] = 0;
}

char *ytc_cache_texto(const YtcCache *c) {
  size_t cap = 512 + (size_t)c->nSubs * 420 + (size_t)c->nListas * 420 + (size_t)c->nCurtidos * 400, k = 0;
  char *r = malloc(cap), a[260], b[260];
  if (!r) return NULL;
#define POR(...) do { if (k < cap) { int w_ = snprintf(r + k, cap - k, __VA_ARGS__); if (w_ > 0) k += (size_t)w_; if (k >= cap) k = cap - 1; } } while (0)
  POR("ytc\t1\n");
  POR("t\t%lld\t%d\t%d\t%d\n", c->quando, c->subsCompleta ? 1 : 0, c->cotaDia, c->apiAvisada ? 1 : 0);
  campo(a, sizeof a, c->meuNome);
  if (c->meuId[0]) POR("c\t%s\t%s\n", c->meuId, a);
  for (int i = 0; i < c->nSubs; i++) {
    campo(a, sizeof a, c->subs[i].nome);
    campo(b, sizeof b, c->subs[i].avatar);
    POR("s\t%s\t%s\t%s\t%s\n", c->subs[i].canalId, c->subs[i].subId, a, b);
  }
  for (int i = 0; i < c->nListas; i++) {
    campo(a, sizeof a, c->listas[i].titulo);
    campo(b, sizeof b, c->listas[i].capa);
    POR("p\t%s\t%d\t%s\t%s\n", c->listas[i].id, c->listas[i].n, a, b);
  }
  for (int i = 0; i < c->nCurtidos; i++) {
    const YtcVideo *v = &c->curtidos[i];
    campo(a, sizeof a, v->titulo);
    campo(b, sizeof b, v->canal);
    POR("l\t%s\t%ld\t%lld\t%d\t%s\t%s\t%s\n", v->id, v->dur, v->quando, v->cat, v->canalId, a, b);
  }
#undef POR
  return r;
}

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

#define COPIA(d, s) snprintf((d), sizeof(d), "%s", (s))

int ytc_cache_ler(YtcCache *c, const char *txt) {
  char *copia, *s;
  int ok = 0;
  memset(c, 0, sizeof *c);
  if (!txt || strncmp(txt, "ytc\t", 4) || !(copia = strdup(txt))) return 0;
  for (s = copia; s && *s;) {
    char *fim = strchr(s, '\n'), *f[9];
    int n;
    if (fim) *fim = 0;
    { size_t l = strlen(s); if (l && s[l - 1] == '\r') s[l - 1] = 0; }
    n = partir(s, f, 9);
    if (!strcmp(f[0], "ytc")) ok = 1;
    else if (!strcmp(f[0], "t") && n >= 2) {
      c->quando = strtoll(f[1], NULL, 10);
      c->subsCompleta = n > 2 && atoi(f[2]);
      c->cotaDia = n > 3 ? atoi(f[3]) : 0;
      c->apiAvisada = n > 4 && atoi(f[4]);
    } else if (!strcmp(f[0], "c") && n >= 2) {
      COPIA(c->meuId, f[1]);
      if (n > 2) COPIA(c->meuNome, f[2]);
    } else if (!strcmp(f[0], "s") && n >= 3 && f[1][0] && c->nSubs < YTC_SUBS) {
      YtcCanal *k = &c->subs[c->nSubs++];
      COPIA(k->canalId, f[1]); COPIA(k->subId, f[2]);
      if (n > 3) COPIA(k->nome, f[3]);
      if (n > 4) COPIA(k->avatar, f[4]);
    } else if (!strcmp(f[0], "p") && n >= 3 && f[1][0] && c->nListas < YTC_LISTAS) {
      YtcLista *l = &c->listas[c->nListas++];
      COPIA(l->id, f[1]); l->n = atoi(f[2]);
      if (n > 3) COPIA(l->titulo, f[3]);
      if (n > 4) COPIA(l->capa, f[4]);
    } else if (!strcmp(f[0], "l") && n >= 7 && f[1][0] && c->nCurtidos < YTC_CURTIDOS) {
      YtcVideo *v = &c->curtidos[c->nCurtidos++];
      COPIA(v->id, f[1]); v->dur = strtol(f[2], NULL, 10); v->quando = strtoll(f[3], NULL, 10);
      v->cat = atoi(f[4]); COPIA(v->canalId, f[5]); COPIA(v->titulo, f[6]);
      if (n > 7) COPIA(v->canal, f[7]);
    }
    s = fim ? fim + 1 : NULL;
  }
  free(copia);
  if (!ok) memset(c, 0, sizeof *c);
  return ok;
}

void ytc_corpo_inscrever(const char *canalId, char *dst, size_t n) {
  char id[40];
  size_t k = 0;
  // So os caracteres de um id de canal: nada que feche a aspa do JSON.
  for (const char *p = canalId ? canalId : ""; *p && k + 1 < sizeof id; p++)
    if (isalnum((unsigned char)*p) || *p == '-' || *p == '_') id[k++] = *p;
  id[k] = 0;
  snprintf(dst, n, "{\"snippet\":{\"resourceId\":{\"kind\":\"youtube#channel\",\"channelId\":\"%s\"}}}", id);
}

int ytc_limpar_conta(struct LtBib *b) {
  int saiu = 0;
  for (int k = 0; k < b->nSubs;) {
    if (!b->subs[k].conta) { k++; continue; }
    memmove(&b->subs[k], &b->subs[k + 1], sizeof b->subs[0] * (size_t)(b->nSubs - k - 1));
    b->nSubs--;
    saiu++;
  }
  return saiu;
}

int ytc_mesclar_subs(struct LtBib *b, const YtcCanal *v, int n, int completa) {
  int mudou = 0;
  char url[160];
  // 1) As da conta: marca as que ja estao, acrescenta as que faltam.
  for (int i = 0; i < n; i++) {
    int achou = 0;
    ytc_canal_url(v[i].canalId, url, sizeof url);
    for (int k = 0; k < b->nSubs; k++) {
      LtbCanal *c = &b->subs[k];
      if (strcmp(c->url, url)) continue;
      achou = 1;
      if (!c->conta) { c->conta = 1; mudou++; }
      if (!c->nome[0] && v[i].nome[0]) { COPIA(c->nome, v[i].nome); mudou++; }
      if (!c->avatar[0] && v[i].avatar[0]) { COPIA(c->avatar, v[i].avatar); mudou++; }
      break;
    }
    if (achou || b->nSubs >= LTB_SUBS) continue;
    { LtbCanal *c = &b->subs[b->nSubs++];
      memset(c, 0, sizeof *c);
      COPIA(c->url, url); COPIA(c->nome, v[i].nome); COPIA(c->avatar, v[i].avatar);
      c->conta = 1;
      mudou++; }
  }
  // 2) As marcadas que sairam da conta (cancelada no celular): saem daqui.
  // So com a lista inteira na mao; uma leitura cortada nao apaga nada.
  if (completa)
    for (int k = 0; k < b->nSubs;) {
      LtbCanal *c = &b->subs[k];
      int esta = 0;
      if (c->conta) {
        char id[40];
        if (ytc_canal_id(c->url, id, sizeof id))
          for (int i = 0; i < n && !esta; i++) esta = !strcmp(v[i].canalId, id);
        else esta = 1;   // url sem id de canal nunca veio da conta: fica
      }
      if (!c->conta || esta) { k++; continue; }
      memmove(&b->subs[k], &b->subs[k + 1], sizeof b->subs[0] * (size_t)(b->nSubs - k - 1));
      b->nSubs--;
      mudou++;
    }
  return mudou;
}
