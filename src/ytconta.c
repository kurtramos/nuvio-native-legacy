// Ver ytconta.h. A rede, o cache e o que volta para a tela; a parte pura esta
// em ytconta_texto.c.
#include "ytconta.h"
#include "legadrive.h"
#include "ltbib.h"
#include "dados.h"
#include "idioma.h"
#include "ilha.h"
#include "perfis.h"
#include "js.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define ARQ_CACHE "ytconta.txt"     // desta TV: fora da lista do LegaSync (legasync.c listar)
#define API "https://www.googleapis.com/youtube/v3/"
#define IDADE_MAX (30 * 60)        // s: a leitura completa vale 30 min
#define INTERVALO_MIN 60000u       // ms entre dois pedidos (forcado ou depois de erro)
#define CURTIDOS_ID "*curtidos"    // a "playlist" dos curtidos (sem rede: vem do cache)

// Avisos que a rede deixa para o fio da tela (ilha so no fio da tela).
enum { AV_COTA = 1, AV_API = 2, AV_INSCR = 4, AV_CANC = 8, AV_CAIU = 16, AV_GOSTEI = 32 };

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static YtcCache *cache;            // o que a tela le (com a trava); NULL antes do disco
static int leuDisco, estado, ocupado, avisos, opsNoAr;
static Uint32 pedidoEm;
static unsigned gerConta, gerVista, subsGer, mescladoGer;
static int mescladoPerfil = -1000;
static int contaVista;             // fio da tela: a conta ativa (legadrive.h) da ultima olhada

// A playlist aberta (uma por vez; a ultima fica).
static char listaId[48];
static YtcVideo *listaItens;
static int nLista, listaEstado;
static unsigned listaGer;
static Uint32 listaEm;

// Resultado de inscrever/cancelar, aplicado na biblioteca pelo fio da tela.
typedef struct { char url[160], nome[100], avatar[200]; int inscrito, ok; } Op;
#define OPS_MAX 8
static Op feitas[OPS_MAX];
static int nFeitas;

static int hoje(void) { return (int)(time(NULL) / 86400); }

int ytconta_ligada(void) { return legadrive_tem_youtube(); }

// Com a trava. Grava o cache (desta TV). Copia o texto antes de soltar? Nao:
// dados_gravar e rapido e o arquivo e pequeno; a trava evita duas gravacoes cruzadas.
static void gravarCache(void) {
  char *t;
  if (!cache) return;
  if ((t = ytc_cache_texto(cache))) { dados_gravar(ARQ_CACHE, t); free(t); }
}

// Com a trava: o cache existe (lido do disco na primeira vez).
static int garantirCache(void) {
  if (!cache) {
    char *t;
    if (!(cache = calloc(1, sizeof *cache))) return 0;
    if (!leuDisco && (t = dados_ler(ARQ_CACHE))) { ytc_cache_ler(cache, t); free(t); subsGer++; }
    leuDisco = 1;
    if (cache->quando) estado = YTC_PRONTO;
  }
  return 1;
}

// Com a trava: a conta saiu. Tudo o que era dela sai da memoria e do disco.
#define GOSTOS_MAX 24
static struct { char id[16]; int sim, volta; } gostos[GOSTOS_MAX];   // likes pressed here since the last full reading
static int nGostos;
static void esquecer(void) {
  nGostos = 0;
  free(cache); cache = NULL;
  free(listaItens); listaItens = NULL; nLista = 0; listaId[0] = 0; listaEstado = YTC_NADA; listaGer++;
  estado = YTC_NADA; pedidoEm = 0; leuDisco = 1;
  mescladoGer = subsGer;
  dados_apagar(ARQ_CACHE);
}

void ytconta_esquecer(void) {
  unsigned g;
  lgd_carregar_se_preciso(LGD_YOUTUBE);
  lgd_caiu(LGD_YOUTUBE);             // um aviso de quem saiu
  g = lgd_geracao(LGD_YOUTUBE);
  pthread_mutex_lock(&mu);
  esquecer();
  nFeitas = avisos = 0;
  gerVista = g; gerConta = 0;
  contaVista = 0; mescladoPerfil = -1000;
  pthread_mutex_unlock(&mu);
}

// --- rede ------------------------------------------------------------------------
static char *texto(const RedeResposta *r) {
  char *t;
  if (!r->corpo || !r->n_corpo || !(t = malloc(r->n_corpo + 1))) return NULL;
  memcpy(t, r->corpo, r->n_corpo); t[r->n_corpo] = 0;
  return t;
}

// Um pedido da API. Devolve o corpo (200/201/204) ou NULL com `*erro` = YTC_E_*.
// No registro, so o status e o tipo do erro: nunca o corpo nem a URL inteira.
static char *chamar(const char *metodo, const char *url, const char *corpo, int *st, int *erro) {
  RedeResposta r;
  char *t;
  memset(&r, 0, sizeof r);
  *st = lgd_pedir(LGD_YOUTUBE, metodo, url, corpo ? "application/json; charset=UTF-8" : NULL, corpo, &r);
  t = texto(&r);
  rede_resposta_limpar(&r);
  if (*st >= 200 && *st < 300) { *erro = YTC_E_NADA; return t ? t : calloc(1, 1); }
  *erro = *st <= 0 ? YTC_E_OUTRO : ytc_erro(*st, t);
  { const char *rec = !strncmp(url, API, strlen(API)) ? url + strlen(API) : "?";
    printf("[legacytube] conta youtube: %s %.*s http=%d erro=%d\n", metodo ? metodo : "GET",
           (int)strcspn(rec, "?"), rec, *st, *erro); fflush(stdout); }
  free(t);
  return NULL;
}

// Com a trava: o que um erro faz (fora o token, que lgd_caiu avisa).
static void tratarErro(int erro) {
  if (!garantirCache()) return;
  if (erro == YTC_E_COTA) {
    // A cota zera a meia-noite do Pacifico; o cache fica. Um aviso por dia.
    if (cache->cotaDia != hoje()) { cache->cotaDia = hoje(); avisos |= AV_COTA; gravarCache(); }
  } else if (erro == YTC_E_API) {
    if (!cache->apiAvisada) { cache->apiAvisada = 1; avisos |= AV_API; gravarCache(); }
  }
  // YTC_E_TOKEN: se o Google recusou a renovacao, lgd_caiu avisa (uma vez).
}

typedef int (*LerPagina)(const char *json, void *out, int *n, int max);
static int lerSubs(const char *j, void *o, int *n, int m) { return ytc_ler_subs(j, o, n, m); }
static int lerListas(const char *j, void *o, int *n, int m) { return ytc_ler_listas(j, o, n, m); }
static int lerVideos(const char *j, void *o, int *n, int m) { return ytc_ler_videos(j, o, n, m); }
static int lerItens(const char *j, void *o, int *n, int m) { return ytc_ler_itens(j, o, n, m); }

// Pagina a pagina ate `max`. 1 = leu (com *completa = nao sobrou pagina); 0 = erro.
static int paginar(const char *base, LerPagina ler, void *out, int *n, int max, int *completa, int *erro) {
  char tok[160] = "", url[900];
  *completa = 0;
  for (int pag = 0; pag < 20; pag++) {
    int st;
    char *j;
    snprintf(url, sizeof url, "%s%s%s", base, tok[0] ? "&pageToken=" : "", tok);
    if (!(j = chamar("GET", url, NULL, &st, erro))) return 0;
    ler(j, out, n, max);
    if (!ytc_proxima(j, tok, sizeof tok)) { *completa = 1; free(j); return 1; }
    free(j);
    if (*n >= max) return 1;
  }
  return 1;
}

static void *fioLer(void *u) {
  YtcCache *novo = calloc(1, sizeof *novo);
  unsigned ger = (unsigned)(size_t)u;
  int erro = YTC_E_NADA, st, completa = 0, ok = 0, valeu = 0;
  int contaId = lgd_conta_ativa(LGD_YOUTUBE);   // de quem e esta leitura (o nome na lista de contas)
  char meuId[32] = "", meuNome[150] = "";
  char *j;
  if (!novo) goto fim;
  // 1) O canal da conta: o nome nos Ajustes. Conta sem canal do YouTube nao
  // tem inscricoes nem playlists (a API recusa): so os curtidos.
  if (!(j = chamar("GET", API "channels?part=snippet&mine=true", NULL, &st, &erro))) goto fim;
  ytc_ler_canal(j, novo->meuId, sizeof novo->meuId, novo->meuNome, sizeof novo->meuNome);
  free(j);
  if (novo->meuId[0]) {
    if (!paginar(API "subscriptions?part=snippet&mine=true&maxResults=50&order=alphabetical", lerSubs,
                 novo->subs, &novo->nSubs, YTC_SUBS, &novo->subsCompleta, &erro)) goto fim;
    if (!paginar(API "playlists?part=snippet,contentDetails&mine=true&maxResults=50", lerListas,
                 novo->listas, &novo->nListas, YTC_LISTAS, &completa, &erro)) goto fim;
  } else novo->subsCompleta = 1;
  if (!paginar(API "videos?part=snippet,contentDetails&myRating=like&maxResults=50", lerVideos,
               novo->curtidos, &novo->nCurtidos, YTC_CURTIDOS, &completa, &erro)) goto fim;
  ok = 1;
fim:
  pthread_mutex_lock(&mu);
  ocupado = 0;
  if (ger != lgd_geracao(LGD_YOUTUBE)) {
    // A conta mudou no meio: nada disto vale (o passo pede de novo).
  } else if (ok && garantirCache()) {
    novo->quando = (long long)time(NULL);
    novo->cotaDia = cache->cotaDia;
    novo->apiAvisada = 0;     // funcionou: se a API for desligada de novo, avisa de novo
    free(cache); cache = novo; novo = NULL;
    subsGer++;
    estado = YTC_PRONTO;
    gravarCache();
    snprintf(meuId, sizeof meuId, "%s", cache->meuId);
    snprintf(meuNome, sizeof meuNome, "%s", cache->meuNome);
    valeu = 1;
    printf("[legacytube] conta youtube: %d inscricoes%s, %d playlists, %d curtidos\n", cache->nSubs,
           cache->subsCompleta ? "" : " (cortadas)", cache->nListas, cache->nCurtidos); fflush(stdout);
  } else {
    tratarErro(erro);
    estado = cache && cache->quando ? YTC_PRONTO : YTC_ERRO;   // com cache, a tela segue com ele
  }
  pthread_mutex_unlock(&mu);
  free(novo);
  // O nome do canal na lista de contas (Ajustes); o id do canal junta um
  // login repetido da mesma conta. Conta sem canal: so fica sem nome.
  if (valeu && contaId && (meuId[0] || meuNome[0]))
    lgd_definir_identidade(LGD_YOUTUBE, contaId, meuId[0] ? meuId : NULL, meuNome, NULL);
  return NULL;
}

void ytconta_garantir(int forcar) {
  pthread_t f;
  Uint32 agora = SDL_GetTicks();
  long long idade;
  unsigned ger;
  if (!ytconta_ligada()) return;
  ger = lgd_geracao(LGD_YOUTUBE);
  pthread_mutex_lock(&mu);
  if (ocupado || !garantirCache()) { pthread_mutex_unlock(&mu); return; }
  idade = cache->quando ? (long long)time(NULL) - cache->quando : -1;
  if (pedidoEm && agora - pedidoEm < INTERVALO_MIN) { pthread_mutex_unlock(&mu); return; }
  if (!forcar && idade >= 0 && idade < IDADE_MAX) { pthread_mutex_unlock(&mu); return; }
  ocupado = 1; pedidoEm = agora ? agora : 1;
  if (!cache->quando) estado = YTC_CARREGANDO;
  pthread_mutex_unlock(&mu);
  if (pthread_create(&f, NULL, fioLer, (void *)(size_t)ger) == 0) pthread_detach(f);
  else { pthread_mutex_lock(&mu); ocupado = 0; pthread_mutex_unlock(&mu); }
}

// --- playlist aberta -----------------------------------------------------------------
typedef struct { char id[48]; unsigned ger; } PedLista;

static void *fioLista(void *u) {
  PedLista *p = u;
  YtcVideo *v = calloc(YTC_ITENS, sizeof *v);
  int n = 0, completa = 0, erro = YTC_E_NADA, ok = 0;
  char base[200];
  if (v) {
    snprintf(base, sizeof base, API "playlistItems?part=snippet,contentDetails&maxResults=50&playlistId=%s", p->id);
    ok = paginar(base, lerItens, v, &n, YTC_ITENS, &completa, &erro);
  }
  pthread_mutex_lock(&mu);
  if (p->ger == listaGer) {
    if (ok) { free(listaItens); listaItens = v; v = NULL; nLista = n; listaEstado = YTC_PRONTO; }
    else { listaEstado = YTC_ERRO; tratarErro(erro); }
  }
  pthread_mutex_unlock(&mu);
  free(v);
  free(p);
  return NULL;
}

// So os caracteres de um id de playlist (vai na URL).
static int idValido(const char *id) {
  if (!id || !id[0] || strlen(id) >= sizeof listaId) return 0;
  for (const char *c = id; *c; c++)
    if (!((*c >= 'a' && *c <= 'z') || (*c >= 'A' && *c <= 'Z') || (*c >= '0' && *c <= '9') || *c == '-' || *c == '_')) return 0;
  return 1;
}

void ytconta_abrir_lista(const char *id) {
  PedLista *p;
  pthread_t f;
  Uint32 agora = SDL_GetTicks();
  if (!id || !strcmp(id, CURTIDOS_ID) || !idValido(id) || !ytconta_ligada()) return;
  pthread_mutex_lock(&mu);
  if (!strcmp(listaId, id) && (listaEstado == YTC_CARREGANDO ||
      (listaEstado == YTC_PRONTO && agora - listaEm < (Uint32)IDADE_MAX * 1000u) ||
      (listaEstado == YTC_ERRO && agora - listaEm < INTERVALO_MIN))) { pthread_mutex_unlock(&mu); return; }
  if (!(p = calloc(1, sizeof *p))) { pthread_mutex_unlock(&mu); return; }
  if (strcmp(listaId, id)) { free(listaItens); listaItens = NULL; nLista = 0; }
  snprintf(listaId, sizeof listaId, "%s", id);
  listaEstado = YTC_CARREGANDO; listaEm = agora ? agora : 1;
  snprintf(p->id, sizeof p->id, "%s", id);
  p->ger = ++listaGer;
  pthread_mutex_unlock(&mu);
  if (pthread_create(&f, NULL, fioLista, p) == 0) pthread_detach(f);
  else { free(p); pthread_mutex_lock(&mu); listaEstado = YTC_ERRO; pthread_mutex_unlock(&mu); }
}

int ytconta_lista_estado(const char *id) {
  int e;
  if (!id) return YTC_NADA;
  if (!strcmp(id, CURTIDOS_ID)) return ytconta_estado();
  pthread_mutex_lock(&mu);
  e = !strcmp(listaId, id) ? listaEstado : YTC_NADA;
  pthread_mutex_unlock(&mu);
  return e;
}

int ytconta_lista_itens(const char *id, LtItem *out, int max) {
  int n = 0;
  if (!id) return 0;
  if (!strcmp(id, CURTIDOS_ID)) return ytconta_curtidos(out, max, 0);
  pthread_mutex_lock(&mu);
  if (!strcmp(listaId, id) && listaItens)
    for (int i = 0; i < nLista && n < max; i++) ytc_item(&listaItens[i], &out[n++]);
  pthread_mutex_unlock(&mu);
  return n;
}

// --- leitura pela tela ------------------------------------------------------------------
int ytconta_estado(void) {
  int e;
  if (!ytconta_ligada()) return YTC_NADA;
  pthread_mutex_lock(&mu); garantirCache(); e = estado; pthread_mutex_unlock(&mu);
  return e;
}

int ytconta_tem_dados(void) {
  int r;
  if (!ytconta_ligada()) return 0;
  pthread_mutex_lock(&mu); r = garantirCache() && cache->quando > 0; pthread_mutex_unlock(&mu);
  return r;
}

void ytconta_nome(char *dst, size_t n) {
  if (!n) return;
  dst[0] = 0;
  if (!ytconta_ligada()) return;
  pthread_mutex_lock(&mu);
  if (garantirCache()) snprintf(dst, n, "%s", cache->meuNome);
  pthread_mutex_unlock(&mu);
}

int ytconta_listas(YtcLista *out, int max) {
  int n = 0;
  if (!ytconta_ligada()) return 0;
  pthread_mutex_lock(&mu);
  if (garantirCache()) for (int i = 0; i < cache->nListas && n < max; i++) out[n++] = cache->listas[i];
  pthread_mutex_unlock(&mu);
  return n;
}

int ytconta_curtidos(LtItem *out, int max, int soMusica) {
  int n = 0;
  if (!ytconta_ligada()) return 0;
  pthread_mutex_lock(&mu);
  if (garantirCache())
    for (int i = 0; i < cache->nCurtidos && n < max; i++)
      if (!soMusica || cache->curtidos[i].cat == YTC_MUSICA) ytc_item(&cache->curtidos[i], &out[n++]);
  pthread_mutex_unlock(&mu);
  return n;
}

int ytconta_n_curtidos(int soMusica) {
  int n = 0;
  if (!ytconta_ligada()) return 0;
  pthread_mutex_lock(&mu);
  if (garantirCache())
    for (int i = 0; i < cache->nCurtidos; i++) n += !soMusica || cache->curtidos[i].cat == YTC_MUSICA;
  pthread_mutex_unlock(&mu);
  return n;
}

// --- inscrever / cancelar ---------------------------------------------------------------
typedef struct { char canalId[32]; Op op; unsigned ger; } PedOp;

// O id da inscricao no canal: do cache ou, sem ele, perguntando (1 unidade).
static int acharSub(const char *canalId, char *sub, size_t n, int *erro) {
  char url[300], *j;
  int st;
  sub[0] = 0;
  pthread_mutex_lock(&mu);
  for (int i = 0; cache && i < cache->nSubs; i++)
    if (!strcmp(cache->subs[i].canalId, canalId)) { snprintf(sub, n, "%s", cache->subs[i].subId); break; }
  pthread_mutex_unlock(&mu);
  if (sub[0]) return 1;
  snprintf(url, sizeof url, API "subscriptions?part=id&mine=true&forChannelId=%s", canalId);
  if (!(j = chamar("GET", url, NULL, &st, erro))) return 0;
  { const char *el = js_array(j, NULL, "items");
    if (el && *el == '{') js_texto_raiz_em(el, js_fim(el), "id", sub, n); }
  free(j);
  return 1;
}

static void *fioOp(void *u) {
  PedOp *p = u;
  char sub[64] = "", url[300], corpo[200], *j = NULL;
  int st = 0, erro = YTC_E_NADA, ok = 0;
  if (p->op.inscrito) {
    ytc_corpo_inscrever(p->canalId, corpo, sizeof corpo);
    j = chamar("POST", API "subscriptions?part=snippet", corpo, &st, &erro);
    if (j) { js_texto_raiz(j, "id", sub, sizeof sub); ok = 1; }
    // Ja inscrito (em outro aparelho): vale, e o id vem da busca.
    else if (st == 400) { erro = YTC_E_NADA; ok = acharSub(p->canalId, sub, sizeof sub, &erro) && sub[0]; }
  } else if (acharSub(p->canalId, sub, sizeof sub, &erro)) {
    if (!sub[0]) ok = 1;   // nao estava na conta: nada a cancelar
    else {
      snprintf(url, sizeof url, API "subscriptions?id=%s", sub);
      if ((j = chamar("DELETE", url, NULL, &st, &erro)) || st == 404) ok = 1;
    }
  }
  free(j);
  pthread_mutex_lock(&mu);
  opsNoAr--;
  if (p->ger == lgd_geracao(LGD_YOUTUBE) && garantirCache()) {
    // O cache acompanha (o mapa canal -> inscricao e a proxima mescla).
    int k = -1;
    for (int i = 0; i < cache->nSubs; i++) if (!strcmp(cache->subs[i].canalId, p->canalId)) { k = i; break; }
    if (ok && p->op.inscrito && k < 0 && cache->nSubs < YTC_SUBS) {
      YtcCanal *c = &cache->subs[cache->nSubs++];
      memset(c, 0, sizeof *c);
      snprintf(c->canalId, sizeof c->canalId, "%s", p->canalId);
      snprintf(c->subId, sizeof c->subId, "%s", sub);
      snprintf(c->nome, sizeof c->nome, "%s", p->op.nome);
      snprintf(c->avatar, sizeof c->avatar, "%s", p->op.avatar);
    } else if (ok && !p->op.inscrito && k >= 0) {
      memmove(&cache->subs[k], &cache->subs[k + 1], sizeof cache->subs[0] * (size_t)(cache->nSubs - k - 1));
      cache->nSubs--;
    }
    if (ok) gravarCache();
    if (!ok) tratarErro(erro);
    if (nFeitas < OPS_MAX) { feitas[nFeitas] = p->op; feitas[nFeitas].ok = ok; nFeitas++; }
  }
  pthread_mutex_unlock(&mu);
  printf("[legacytube] conta youtube: %s %s\n", p->op.inscrito ? "inscrever" : "cancelar", ok ? "ok" : "falhou");
  fflush(stdout);
  free(p);
  return NULL;
}

void ytconta_inscricao(const char *canalUrl, const char *nome, const char *avatar, int inscrito) {
  PedOp *p;
  pthread_t f;
  char id[32];
  if (!ytconta_ligada() || !ytc_canal_id(canalUrl, id, sizeof id) || !(p = calloc(1, sizeof *p))) return;
  snprintf(p->canalId, sizeof p->canalId, "%s", id);
  snprintf(p->op.url, sizeof p->op.url, "%s", canalUrl);
  snprintf(p->op.nome, sizeof p->op.nome, "%s", nome ? nome : "");
  snprintf(p->op.avatar, sizeof p->op.avatar, "%s", avatar ? avatar : "");
  p->op.inscrito = inscrito;
  p->ger = lgd_geracao(LGD_YOUTUBE);
  pthread_mutex_lock(&mu); opsNoAr++; pthread_mutex_unlock(&mu);
  if (pthread_create(&f, NULL, fioOp, p) == 0) pthread_detach(f);
  else { free(p); pthread_mutex_lock(&mu); opsNoAr--; pthread_mutex_unlock(&mu); }
}

// --- like -------------------------------------------------------------------------------
typedef struct { LtItem it; int sim; unsigned ger; } PedGosto;
static int gostoDe(const char *id) { for (int i = 0; i < nGostos; i++) if (!strcmp(gostos[i].id, id)) return i; return -1; }
static int curtidoNoCache(const char *id) {
  if (garantirCache()) for (int i = 0; i < cache->nCurtidos; i++) if (!strcmp(cache->curtidos[i].id, id)) return i;
  return -1;
}
int ytconta_gostei(const char *id) {
  int r = 0, k;
  if (!id || !id[0] || !ytconta_ligada()) return 0;
  pthread_mutex_lock(&mu);
  k = gostoDe(id);
  r = k >= 0 ? gostos[k].sim : curtidoNoCache(id) >= 0;
  pthread_mutex_unlock(&mu);
  return r;
}
static void *fioGosto(void *u) {
  PedGosto *p = u;
  char url[200], *j;
  int st = 0, erro = YTC_E_NADA, ok, k;
  snprintf(url, sizeof url, API "videos/rate?id=%s&rating=%s", p->it.id, p->sim ? "like" : "none");
  j = chamar("POST", url, "", &st, &erro);
  ok = j != NULL; free(j);
  pthread_mutex_lock(&mu);
  opsNoAr--;
  if (p->ger == lgd_geracao(LGD_YOUTUBE) && garantirCache()) {
    int c = curtidoNoCache(p->it.id);
    if (ok && p->sim && c < 0) {   // the list of the Library has it at once
      if (cache->nCurtidos >= YTC_CURTIDOS) cache->nCurtidos = YTC_CURTIDOS - 1;
      memmove(&cache->curtidos[1], &cache->curtidos[0], sizeof cache->curtidos[0] * (size_t)cache->nCurtidos);
      memset(&cache->curtidos[0], 0, sizeof cache->curtidos[0]);
      snprintf(cache->curtidos[0].id, sizeof cache->curtidos[0].id, "%s", p->it.id);
      snprintf(cache->curtidos[0].titulo, sizeof cache->curtidos[0].titulo, "%s", p->it.titulo);
      snprintf(cache->curtidos[0].canal, sizeof cache->curtidos[0].canal, "%s", p->it.canal);
      ytc_canal_id(p->it.canalUrl, cache->curtidos[0].canalId, sizeof cache->curtidos[0].canalId);
      cache->curtidos[0].dur = p->it.duracao > 0 ? p->it.duracao : 0;
      cache->curtidos[0].quando = p->it.quando;
      cache->nCurtidos++; gravarCache();
    } else if (ok && !p->sim && c >= 0) {
      memmove(&cache->curtidos[c], &cache->curtidos[c + 1], sizeof cache->curtidos[0] * (size_t)(cache->nCurtidos - c - 1));
      cache->nCurtidos--; gravarCache();
    }
    k = gostoDe(p->it.id);
    // Not accepted: as it was, unless it was pressed again meanwhile.
    if (!ok) { tratarErro(erro); avisos |= AV_GOSTEI; if (k >= 0 && gostos[k].sim == p->sim) gostos[k].sim = gostos[k].volta; }
  }
  pthread_mutex_unlock(&mu);
  printf("[legacytube] conta youtube: like %s\n", ok ? "ok" : "failed"); fflush(stdout);
  free(p);
  return NULL;
}
void ytconta_gostar(const LtItem *it, int sim) {
  PedGosto *p;
  pthread_t f;
  int k, antes;
  if (!it || strlen(it->id) >= sizeof gostos[0].id || !idValido(it->id) || !ytconta_ligada()) return;
  antes = ytconta_gostei(it->id);
  if (antes == !!sim || !(p = calloc(1, sizeof *p))) return;
  p->it = *it; p->sim = !!sim; p->ger = lgd_geracao(LGD_YOUTUBE);
  pthread_mutex_lock(&mu);
  k = gostoDe(it->id);
  if (k < 0) {
    if (nGostos >= GOSTOS_MAX) { memmove(&gostos[0], &gostos[1], sizeof gostos[0] * (GOSTOS_MAX - 1)); nGostos--; }
    k = nGostos++; snprintf(gostos[k].id, sizeof gostos[k].id, "%s", it->id);
  }
  gostos[k].sim = p->sim; gostos[k].volta = antes;
  opsNoAr++;
  pthread_mutex_unlock(&mu);
  if (pthread_create(&f, NULL, fioGosto, p) == 0) pthread_detach(f);
  else { free(p); pthread_mutex_lock(&mu); opsNoAr--; gostos[k].sim = antes; pthread_mutex_unlock(&mu); }
}

// --- fio da tela ------------------------------------------------------------------------
static void avisar(int a) {
  if (a & AV_CAIU)
    ilha_avisar("ytconta", ILHA_ERRO, "aj_user", i18n("Conta do YouTube desconectada"), 5000u, 0);
  if (a & AV_API)
    ilha_avisar("ytconta-api", ILHA_ERRO, "aj_video",
                i18n("Ative a YouTube Data API v3 no Google Cloud para ver sua conta"), 8000u, 0);
  if (a & AV_COTA)
    ilha_avisar("ytconta-cota", ILHA_INFO, "aj_video", i18n("Cota do YouTube esgotada hoje; a conta volta amanhã"), 6000u, 0);
  if (a & AV_INSCR)
    ilha_avisar("ytconta-op", ILHA_ERRO, "aj_bell", i18n("Não deu para inscrever na sua conta do YouTube"), 4000u, 0);
  if (a & AV_CANC)
    ilha_avisar("ytconta-op", ILHA_ERRO, "aj_bell", i18n("Não deu para cancelar na sua conta do YouTube"), 4000u, 0);
  if (a & AV_GOSTEI)
    ilha_avisar("ytconta-op", ILHA_ERRO, "aj_thumbs-up", i18n("Não deu para curtir na sua conta do YouTube"), 4000u, 0);
}

void ytconta_passo(void) {
  Op op[OPS_MAX];
  int nOp = 0, av, ligada, perfil, mesclar, conta, limpou = 0;
  unsigned g;
  lgd_carregar_se_preciso(LGD_YOUTUBE);
  g = lgd_geracao(LGD_YOUTUBE);
  ligada = legadrive_tem_youtube();
  conta = lgd_conta_ativa(LGD_YOUTUBE);
  av = lgd_caiu(LGD_YOUTUBE) ? AV_CAIU : 0;
  pthread_mutex_lock(&mu);
  if (g != gerVista) {
    // Login novo, saida, queda ou outros escopos. Sem o YouTube, o que era da
    // conta sai; com ele (login novo por cima), le de novo.
    int primeira = gerVista == 0;
    gerVista = g;
    if (!ligada) { if (cache || !primeira) esquecer(); }
    else {
      // OUTRA CONTA (troca, conta nova ou a seguinte depois de uma saida): o
      // cache e as inscricoes da anterior saem NA HORA, antes da leitura da
      // nova chegar; sem isso a Biblioteca mostrava a conta errada por um tempo.
      if (contaVista && conta && conta != contaVista) {
        LtBib *b = legacytube_bib();
        esquecer();
        limpou = ytc_limpar_conta(b);
        if (limpou) legacytube_bib_gravar();
        mescladoGer = subsGer; mescladoPerfil = -1000;
        printf("[legacytube] conta youtube: conta %d no lugar da %d; cache e %d inscricoes da anterior sairam\n",
               conta, contaVista, limpou);
        fflush(stdout);
      }
      if (!primeira || limpou) { pedidoEm = 0; gerConta = g; }
    }
  }
  if (ligada || !conta) contaVista = conta;
  av |= avisos; avisos = 0;
  if (nFeitas) { memcpy(op, feitas, sizeof op[0] * (size_t)nFeitas); nOp = nFeitas; nFeitas = 0; }
  perfil = perfis_ativo();
  mesclar = ligada && cache && cache->quando && !opsNoAr && !ocupado &&
            (subsGer != mescladoGer || perfil != mescladoPerfil);
  if (mesclar) {
    LtBib *b = legacytube_bib();
    int m = ytc_mesclar_subs(b, cache->subs, cache->nSubs, cache->subsCompleta);
    mescladoGer = subsGer; mescladoPerfil = perfil;
    if (m) { legacytube_bib_gravar(); printf("[legacytube] conta youtube: %d inscricoes mescladas\n", m); fflush(stdout); }
  }
  pthread_mutex_unlock(&mu);
  if (ligada && gerConta == g && g) { gerConta = 0; ytconta_garantir(1); }
  // Inscrever/cancelar que voltaram: a biblioteca bate com a conta.
  for (int i = 0; i < nOp; i++) {
    LtBib *b = legacytube_bib();
    int k = -1;
    for (int s = 0; s < b->nSubs; s++) if (!strcmp(b->subs[s].url, op[i].url)) { k = s; break; }
    if (op[i].inscrito && op[i].ok) {
      if (k >= 0 && !b->subs[k].conta) { b->subs[k].conta = 1; legacytube_bib_gravar(); }
    } else if (op[i].inscrito) {
      av |= AV_INSCR;   // fica inscrito so aqui (sem a marca)
    } else if (!op[i].ok) {
      // Continua na conta: volta para a biblioteca, marcada.
      av |= AV_CANC;
      if (k < 0 && ltbib_sub_alternar(b, op[i].url, op[i].nome, op[i].avatar)) {
        b->subs[b->nSubs - 1].conta = 1;
        legacytube_bib_gravar();
      }
    }
  }
  if (av) avisar(av);
}
