// Ver lmaddon.h.
#include "lmaddon.h"
#include "dados.h"
#include "idioma.h"
#include "lmstudio_core.h"
#include "lmusica.h"
#include "perfis.h"
#include "rede.h"
#include "sync.h"
#include <SDL2/SDL.h>
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define PULA_MS   (5u * 60u * 1000u)
#define T_BUSCA   5000u
#define T_STREAM  8000u
#define T_CHEQUE  10000u
#define CORPO_MAX (2u * 1024u * 1024u)
#define N_CACHE   128
#define N_ADN     400      // o mapa das musicas de addon (id curto -> faixa)
#define N_TOCOU   200      // destas, quantas do historico vao para o disco
#define N_ACH     60
#define N_ESC     300

typedef struct {
  LmaFicha f;
  LmaManifesto man;
  int estado, checando, temMan;
  unsigned ms;
  long long em;            // time() da ultima verificacao
  Uint32 pulaDesde;        // 0 = nao pulado
} Addon;
typedef struct { char musica[24], chave[16], faixa[400]; } Casado;
typedef struct { char id[24], chave[16], yt[24]; int ytNao, tocou; unsigned vez; LmaFaixa f; } Adn;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static Addon lista[LMA_MAX];
static int nLista, perfilCarregado = -999;
static unsigned geracao = 1;
static Casado *cache; static int iCache;
static Adn *adn; static unsigned vezAdn;
static struct { char id[24], chave[16]; } esc[N_ESC]; static int nEsc;

static void toca(void) { geracao++; }
int lmaddon_eh(const char *id) { return id && !strncmp(id, "adn:", 4); }

// --- disco ----------------------------------------------------------------------
static void nomeFicha(int p, const char *chave, char *d, size_t n) { snprintf(d, n, "lm-addon-p%d-%s.txt", p, chave); }
static void nomeOrdem(int p, char *d, size_t n) { snprintf(d, n, "lm-addon-ordem-p%d.txt", p); }
static void nomeMan(int p, const char *chave, char *d, size_t n) { snprintf(d, n, "legacymusic-addon-man-p%d-%s.json", p, chave); }
static void nomeLocal(int p, const char *o, char *d, size_t n) { snprintf(d, n, "legacymusic-%s-p%d.txt", o, p); }

static void salvarFicha(const Addon *a) {
  char nome[64], *t = malloc(LMA_BASE_MAX + 1024);
  nomeFicha(perfilCarregado, a->f.chave, nome, sizeof nome);
  if (t && lma_ficha_escrever(&a->f, t, LMA_BASE_MAX + 1024)) dados_gravar(nome, t);
  free(t);
}
static void salvarOrdem(void) {
  char nome[64], t[LMA_MAX * 16 + 1] = "";
  size_t j = 0;
  for (int i = 0; i < nLista; i++) j += (size_t)snprintf(t + j, sizeof t - j, "%s\n", lista[i].f.chave);
  nomeOrdem(perfilCarregado, nome, sizeof nome);
  dados_gravar(nome, t);
}
static void salvarLocal(void) {
  char nome[64], t[LMA_MAX * 80 + 1] = "";
  size_t j = 0;
  for (int i = 0; i < nLista; i++)
    j += (size_t)snprintf(t + j, sizeof t - j, "%s\t%d\t%u\t%lld\n", lista[i].f.chave, lista[i].estado, lista[i].ms, lista[i].em);
  nomeLocal(perfilCarregado, "addons", nome, sizeof nome);
  dados_gravar(nome, t);
}
static void salvarEsc(void) {
  char nome[64], *t = malloc(N_ESC * 48 + 1);
  size_t j = 0;
  if (!t) return;
  t[0] = 0;
  for (int i = 0; i < nEsc; i++) j += (size_t)snprintf(t + j, N_ESC * 48 + 1 - j, "%s\t%s\n", esc[i].id, esc[i].chave);
  nomeLocal(perfilCarregado, "fonte", nome, sizeof nome);
  dados_gravar(nome, t);
  free(t);
}
static void semTab(char *s) { for (; *s; s++) if ((unsigned char)*s < 32) *s = ' '; }
static void salvarAdn(void) {
  char nome[64], *t;
  size_t max = 1, j = 0;
  if (!adn) return;
  for (int i = 0; i < N_ADN; i++) if (adn[i].tocou) max += sizeof(Adn) + 32;
  if (!(t = malloc(max))) return;
  t[0] = 0;
  // Da que tocou ha mais tempo para a mais nova: a leitura refaz a mesma ordem.
  for (unsigned ult = 0; ; ) {
    Adn *a = NULL;
    for (int k = 0; k < N_ADN; k++) if (adn[k].tocou && adn[k].id[0] && adn[k].vez > ult && (!a || adn[k].vez < a->vez)) a = &adn[k];
    if (!a) break;
    ult = a->vez;
    j += (size_t)snprintf(t + j, max - j, "%s\t%s\t%s\t%ld\t%s\t%s\t%s\t%s\n", a->id, a->chave, a->yt, a->f.duracao,
                          a->f.id, a->f.titulo, a->f.artista, a->f.capa);
  }
  nomeLocal(perfilCarregado, "adn", nome, sizeof nome);
  dados_gravar(nome, t);
  free(t);
}
// Campo `k` de uma linha separada por TAB.
static void campoTab(const char *l, size_t t, int k, char *d, size_t n) {
  const char *p = l, *f = l + t, *q;
  for (; k > 0 && p; k--) { p = memchr(p, '\t', (size_t)(f - p)); if (p) p++; }
  d[0] = 0;
  if (!p) return;
  q = memchr(p, '\t', (size_t)(f - p));
  snprintf(d, n, "%.*s", (int)((q ? q : f) - p), p);
}
// Um lugar no mapa: um vazio, senao a busca mais antiga que nunca tocou (as do
// historico so saem em adnTocou).
static Adn *adnNovo(void) {
  Adn *a = NULL;
  if (!adn && !(adn = calloc(N_ADN, sizeof *adn))) return NULL;
  for (int i = 0; i < N_ADN; i++) {
    if (!adn[i].id[0]) { a = &adn[i]; break; }
    if (!adn[i].tocou && (!a || adn[i].vez < a->vez)) a = &adn[i];
  }
  if (!a) return NULL;
  memset(a, 0, sizeof *a);
  a->vez = ++vezAdn;
  return a;
}
static void adnTocou(Adn *a) {
  Adn *v = NULL;
  int n = 0;
  a->tocou = 1; a->vez = ++vezAdn;
  for (int i = 0; i < N_ADN; i++) if (adn[i].tocou) { n++; if (!v || adn[i].vez < v->vez) v = &adn[i]; }
  if (n > N_TOCOU && v) v->tocou = 0;
}
static Adn *adnDe(const char *id) {
  for (int i = 0; adn && i < N_ADN; i++) if (adn[i].id[0] && !strcmp(adn[i].id, id)) return &adn[i];
  return NULL;
}

static int achar(const char *chave) {
  for (int i = 0; i < nLista; i++) if (!strcmp(lista[i].f.chave, chave)) return i;
  return -1;
}

// As chaves do perfil: a ordem gravada e, no fim, fichas que chegaram pela
// LegaSync e a ordem de la ainda nao traz.
static int chaves(int p, char (*ch)[16]) {
  char nome[64], pre[32], *t;
  int n;
  DIR *d;
  nomeOrdem(p, nome, sizeof nome);
  t = dados_ler(nome);
  n = lma_ordem_ler(t, ch, LMA_MAX);
  free(t);
  snprintf(pre, sizeof pre, "lm-addon-p%d-", p);
  if (dados_dir() && (d = opendir(dados_dir()))) {
    struct dirent *e;
    size_t k = strlen(pre);
    while (n < LMA_MAX && (e = readdir(d))) {
      char c[16];
      int i;
      if (strncmp(e->d_name, pre, k) || strlen(e->d_name) != k + 16 || strcmp(e->d_name + k + 12, ".txt")) continue;
      snprintf(c, sizeof c, "%.12s", e->d_name + k);
      if (!lma_chave_valida(c)) continue;
      for (i = 0; i < n && strcmp(ch[i], c); i++) {}
      if (i == n) snprintf(ch[n++], 16, "%s", c);
    }
    closedir(d);
  }
  return n;
}
void lmaddon_nomes(int p, void (*cb)(void *, const char *), void *u) {
  char ch[LMA_MAX][16], nome[64];
  int n = chaves(p, ch);
  for (int i = 0; i < n; i++) { nomeFicha(p, ch[i], nome, sizeof nome); cb(u, nome); }
  nomeOrdem(p, nome, sizeof nome); cb(u, nome);
}

// Com a trava. Le o perfil da vez se ele ainda nao esta na memoria.
static void carregar(void) {
  int p = perfis_ativo(), n;
  char ch[LMA_MAX][16], nome[64], *t;
  if (p == perfilCarregado) return;
  if (p != perfilCarregado && perfilCarregado != -999) { free(adn); adn = NULL; vezAdn = 0; free(cache); cache = NULL; iCache = 0; }
  perfilCarregado = p; nLista = 0; nEsc = 0;
  n = chaves(p, ch);
  for (int i = 0; i < n; i++) {
    Addon *a = &lista[nLista];
    memset(a, 0, sizeof *a);
    snprintf(a->f.chave, sizeof a->f.chave, "%s", ch[i]);
    nomeFicha(p, ch[i], nome, sizeof nome);
    t = dados_ler(nome);
    if (t && lma_ficha_ler(t, &a->f)) {
      char *m;
      nomeMan(p, ch[i], nome, sizeof nome);
      m = dados_ler(nome);
      a->temMan = m && lma_manifesto_ler(m, &a->man);
      free(m);
      nLista++;
    }
    free(t);
  }
  nomeLocal(p, "addons", nome, sizeof nome);
  t = dados_ler(nome);
  for (const char *l = t; l && *l; ) {
    char c[16]; int e = 0, i; unsigned ms = 0; long long em = 0;
    if (sscanf(l, "%15s\t%d\t%u\t%lld", c, &e, &ms, &em) == 4 && (i = achar(c)) >= 0 && e >= LMAE_NOVO && e <= LMAE_PRESO) {
      lista[i].estado = e; lista[i].ms = ms; lista[i].em = em;
    }
    l = strchr(l, '\n'); if (l) l++;
  }
  free(t);
  nomeLocal(p, "fonte", nome, sizeof nome);
  t = dados_ler(nome);
  for (const char *l = t; l && *l && nEsc < N_ESC; ) {
    size_t k = strcspn(l, "\n");
    campoTab(l, k, 0, esc[nEsc].id, sizeof esc[0].id);
    campoTab(l, k, 1, esc[nEsc].chave, sizeof esc[0].chave);
    if (esc[nEsc].id[0] && esc[nEsc].chave[0]) nEsc++;
    l += k; if (*l) l++;
  }
  free(t);
  nomeLocal(p, "adn", nome, sizeof nome);
  t = dados_ler(nome);
  for (const char *l = t; l && *l; ) {
    size_t k = strcspn(l, "\n");
    char d[24];
    Adn *a;
    if (!strncmp(l, "adn:", 4) && (a = adnNovo())) {
      campoTab(l, k, 0, a->id, sizeof a->id); campoTab(l, k, 1, a->chave, sizeof a->chave);
      campoTab(l, k, 2, a->yt, sizeof a->yt); campoTab(l, k, 3, d, sizeof d);
      a->f.duracao = strtol(d, NULL, 10);
      campoTab(l, k, 4, a->f.id, sizeof a->f.id); campoTab(l, k, 5, a->f.titulo, sizeof a->f.titulo);
      campoTab(l, k, 6, a->f.artista, sizeof a->f.artista); campoTab(l, k, 7, a->f.capa, sizeof a->f.capa);
      adnTocou(a);
    }
    l += k; if (*l) l++;
  }
  free(t);
  toca();
}
static void entrar(void) { pthread_mutex_lock(&trava); carregar(); }
static void sair(void) { pthread_mutex_unlock(&trava); }
void lmaddon_recarregar(void) {
  pthread_mutex_lock(&trava);
  if (perfilCarregado != -999 && perfilCarregado == perfis_ativo()) {
    // O mapa, o que ja casou e a pausa de 5 minutos valem: so a lista vem do disco.
    static Addon velha[LMA_MAX];
    Adn *g = adn; unsigned v = vezAdn;
    int nv = nLista;
    memcpy(velha, lista, sizeof velha);
    adn = NULL; vezAdn = 0;
    perfilCarregado = -999; carregar();
    if (g) { free(adn); adn = g; vezAdn = v; }
    for (int i = 0; i < nLista; i++)
      for (int k = 0; k < nv; k++)
        if (!strcmp(lista[i].f.chave, velha[k].f.chave)) {
          lista[i].checando = velha[k].checando;
          if (!strcmp(lista[i].f.base, velha[k].f.base)) lista[i].pulaDesde = velha[k].pulaDesde;
        }
    for (int k = 0; k < nv; k++) if (achar(velha[k].f.chave) < 0) {      // removido em outro aparelho
      char nome[64];
      nomeMan(perfilCarregado, velha[k].f.chave, nome, sizeof nome); dados_apagar(nome);
    }
  }
  sair();
}

// --- lista ----------------------------------------------------------------------
static int pulando(const Addon *a) { return a->pulaDesde && SDL_GetTicks() - a->pulaDesde < PULA_MS; }
static void pular(Addon *a, int sim) { Uint32 t = SDL_GetTicks(); a->pulaDesde = !sim ? 0 : t ? t : 1u; }
static const char *nomeDe(const Addon *a) { return a->f.meuNome[0] ? a->f.meuNome : a->f.nome[0] ? a->f.nome : i18n("Addon de música"); }

int lmaddon_n(void) { int n; entrar(); n = nLista; sair(); return n; }
int lmaddon_resumo(int *lig) {
  int n, l = 0;
  entrar(); n = nLista;
  for (int i = 0; i < n; i++) l += lista[i].f.ligado;
  sair();
  if (lig) *lig = l;
  return n;
}
unsigned lmaddon_geracao(void) { unsigned g; entrar(); g = geracao; sair(); return g; }
int lmaddon_lista(LmaVista *o, int max) {
  int n;
  long long agora = (long long)time(NULL);
  entrar();
  n = nLista < max ? nLista : max;
  for (int i = 0; i < n; i++) {
    const Addon *a = &lista[i];
    LmaVista *v = &o[i];
    memset(v, 0, sizeof *v);
    snprintf(v->chave, sizeof v->chave, "%s", a->f.chave);
    snprintf(v->nome, sizeof v->nome, "%s", nomeDe(a));
    snprintf(v->nomeAddon, sizeof v->nomeAddon, "%s", a->f.nome);
    snprintf(v->versao, sizeof v->versao, "%s", a->man.versao);
    lma_host(a->f.base, v->host, sizeof v->host);
    snprintf(v->qualRotulo, sizeof v->qualRotulo, "%s", lma_qualidade_rotulo(&a->man, a->f.qual));
    v->nQual = a->man.nQual;
    for (int k = 0; k < a->man.nQual; k++) if (!strcmp(a->man.qual[k].valor, lma_qualidade(&a->man, a->f.qual))) v->qual = k;
    v->ligado = a->f.ligado; v->estado = a->estado; v->checando = a->checando;
    v->pulando = pulando(a); v->casa = lma_url_de_casa(a->f.base);
    v->ms = a->ms; v->haSeg = a->em ? (long)(agora > a->em ? agora - a->em : 0) : -1;
  }
  sair();
  return n;
}
int lmaddon_qualidades(int i, LmaOpcao *o, int max) {
  int n = 0;
  entrar();
  if (i >= 0 && i < nLista) { n = lista[i].man.nQual < max ? lista[i].man.nQual : max; memcpy(o, lista[i].man.qual, sizeof *o * (size_t)n); }
  sair();
  return n;
}
#define NA_LISTA(i) ((i) >= 0 && (i) < nLista)
static void mudou(void) { toca(); sync_marcar_ajustes_sujos(); }
void lmaddon_ligar(int i, int l) {
  entrar();
  if (NA_LISTA(i)) { lista[i].f.ligado = l != 0; lista[i].pulaDesde = 0; salvarFicha(&lista[i]); mudou(); }
  sair();
}
void lmaddon_renomear(int i, const char *nome) {
  entrar();
  if (NA_LISTA(i)) {
    char n[80];
    snprintf(n, sizeof n, "%s", nome ? nome : ""); semTab(n);
    if (!strcmp(n, lista[i].f.nome)) n[0] = 0;
    snprintf(lista[i].f.meuNome, sizeof lista[i].f.meuNome, "%s", n);
    salvarFicha(&lista[i]); mudou();
  }
  sair();
}
void lmaddon_qualidade(int i, int q) {
  entrar();
  if (NA_LISTA(i) && q >= 0 && q < lista[i].man.nQual) {
    snprintf(lista[i].f.qual, sizeof lista[i].f.qual, "%s", lista[i].man.qual[q].valor);
    salvarFicha(&lista[i]); mudou();
  }
  sair();
}
void lmaddon_mover(int de, int para) {
  entrar();
  if (NA_LISTA(de) && NA_LISTA(para) && de != para) { lma_mover(lista, sizeof *lista, nLista, de, para); salvarOrdem(); mudou(); }
  sair();
}
void lmaddon_remover(int i) {
  char nome[64];
  entrar();
  if (NA_LISTA(i)) {
    nomeFicha(perfilCarregado, lista[i].f.chave, nome, sizeof nome); dados_apagar(nome);
    nomeMan(perfilCarregado, lista[i].f.chave, nome, sizeof nome); dados_apagar(nome);
    for (int k = 0; k < nEsc; ) {
      if (!strcmp(esc[k].chave, lista[i].f.chave)) esc[k] = esc[--nEsc]; else k++;
    }
    memmove(&lista[i], &lista[i + 1], sizeof *lista * (size_t)(nLista - i - 1));
    nLista--;
    salvarOrdem(); salvarLocal(); salvarEsc(); mudou();
  }
  sair();
}

// --- pedidos --------------------------------------------------------------------
enum { P_OK = 0, P_SEM, P_PRESO, P_NAOE, P_PAROU };
typedef struct { int (*f)(void *); void *u; } Parar;
static int parou(const Parar *p) { return p && p->f && p->f(p->u); }
static int pedir(const char *url, unsigned prazo, const Parar *pr, RedeResposta *r) {
  static const char *const cab[] = { "Accept: application/json", NULL };
  Uint32 ini = SDL_GetTicks();
  for (int vez = 0; ; vez++) {
    RedePedido p = {0};
    Uint32 gasto = SDL_GetTicks() - ini;
    int ok, s;
    memset(r, 0, sizeof *r);
    if (parou(pr)) return P_PAROU;
    if (gasto + 200 >= prazo) return P_SEM;
    p.url = url; p.cabecalhos = cab; p.prazo_ms = prazo - gasto; p.max_bytes = CORPO_MAX; p.seguir = 1;
    if (pr) { p.parar = pr->f; p.parar_usuario = pr->u; }
    ok = rede_pedir(&p, r); s = r->status;
    if (ok && s >= 200 && s < 300 && r->corpo && (!r->final[0] || lma_url_segura(r->final))) return P_OK;
    if (s == 429 && vez < 2) {
      Uint32 esp = r->retry_after_s > 0 ? (Uint32)r->retry_after_s * 1000u : 500u << vez, t0 = SDL_GetTicks();
      if (esp > 8000u) esp = 8000u;
      rede_resposta_limpar(r);
      if (SDL_GetTicks() - ini + esp + 200 >= prazo) return P_SEM;
      while (SDL_GetTicks() - t0 < esp) { if (parou(pr)) return P_PAROU; SDL_Delay(50); }
      continue;
    }
    rede_resposta_limpar(r);
    if (parou(pr)) return P_PAROU;
    if (s == 401 || s == 403) return P_PRESO;
    if (s >= 400 && s < 500 && s != 408 && s != 429) return P_NAOE;
    return P_SEM;
  }
}
// O manifest e uma busca de prova. LMC_*; `man` e o texto cru (free).
static int provar(const char *base, LmaManifesto *m, char **cru, unsigned *ms, const Parar *pr) {
  char *url = malloc(LMA_URL_MAX);
  LmaFaixa *f = calloc(5, sizeof *f);
  RedeResposta r;
  Uint32 ini = SDL_GetTicks(), t;
  int e = LMC_SEM, c;
  *cru = NULL;
  if (!url || !f || !lma_url_manifesto(base, url, LMA_URL_MAX)) goto fim;
  c = pedir(url, T_CHEQUE, pr, &r);
  if (c != P_OK) { e = c == P_PRESO ? LMC_PRESO : c == P_NAOE ? LMC_NAOE : c == P_PAROU ? LMC_NADA : LMC_SEM; goto fim; }
  if (!lma_manifesto_ler(r.corpo, m)) { rede_resposta_limpar(&r); e = LMC_NAOE; goto fim; }
  *cru = r.n_corpo < 256u * 1024u ? strdup(r.corpo) : NULL;
  rede_resposta_limpar(&r);
  if (m->preso) { e = LMC_PRESO; goto fim; }
  if (!m->toca) { e = LMC_FILMES; goto fim; }
  t = SDL_GetTicks();
  if (t - ini >= T_CHEQUE || !lma_url_busca(base, m, "music", NULL, NULL, NULL, url, LMA_URL_MAX)) goto fim;
  c = pedir(url, T_CHEQUE - (t - ini), pr, &r);
  if (c != P_OK) { e = c == P_PRESO ? LMC_PRESO : c == P_PAROU ? LMC_NADA : LMC_SEM; goto fim; }
  *ms = SDL_GetTicks() - t;
  e = lma_busca_ler(r.corpo, f, 5) >= 0 ? LMC_OK : LMC_SEM;
  rede_resposta_limpar(&r);
fim:
  free(url); free(f);
  if (e != LMC_OK) { free(*cru); *cru = NULL; }
  return e;
}
static int estadoDoCheque(int c) { return c == LMC_OK ? LMAE_OK : c == LMC_PRESO ? LMAE_PRESO : c == LMC_NAOE || c == LMC_FILMES ? LMAE_QUEBRADO : LMAE_SEM; }

static void soltar(void *(*f)(void *), void *a, void (*sem)(void *)) {
  pthread_t t;
  if (pthread_create(&t, NULL, f, a) == 0) pthread_detach(t);
  else if (sem) sem(a);
}

// --- verificar um que ja esta na lista -------------------------------------------
typedef struct { char chave[16], base[LMA_BASE_MAX]; int p; } PedR;
static void gravarProva(int i, int c, const LmaManifesto *m, const char *cru, unsigned ms) {
  char nome[64];
  Addon *a = &lista[i];
  a->estado = estadoDoCheque(c); a->em = (long long)time(NULL);
  pular(a, a->estado == LMAE_SEM || a->estado == LMAE_PRESO);
  if (c == LMC_OK) {
    a->man = *m; a->temMan = 1; a->ms = ms;
    nomeMan(perfilCarregado, a->f.chave, nome, sizeof nome);
    if (cru) dados_gravar(nome, cru);
    if (strcmp(a->f.nome, m->nome) || strcmp(a->f.id, m->id)) {
      snprintf(a->f.nome, sizeof a->f.nome, "%s", m->nome); snprintf(a->f.id, sizeof a->f.id, "%s", m->id);
      salvarFicha(a); sync_marcar_ajustes_sujos();
    }
  }
  salvarLocal(); toca();
}
static void *fioRechecar(void *arg) {
  PedR *p = arg;
  LmaManifesto *m = calloc(1, sizeof *m);
  char *cru = NULL;
  unsigned ms = 0;
  int c = m ? provar(p->base, m, &cru, &ms, NULL) : LMC_SEM, i;
  pthread_mutex_lock(&trava);
  if (p->p == perfilCarregado && (i = achar(p->chave)) >= 0) {
    lista[i].checando = 0;
    if (!strcmp(lista[i].f.base, p->base)) gravarProva(i, c, m, cru, ms);
  }
  pthread_mutex_unlock(&trava);
  printf("[lmaddon] verificacao: %s\n", c == LMC_OK ? "ok" : "falhou"); fflush(stdout);
  free(m); free(cru); free(p);
  return NULL;
}
static void rechecarI(int i) {      // com a trava
  PedR *p;
  if (!NA_LISTA(i) || lista[i].checando || !(p = calloc(1, sizeof *p))) return;
  lista[i].checando = 1; toca();
  snprintf(p->chave, sizeof p->chave, "%s", lista[i].f.chave);
  snprintf(p->base, sizeof p->base, "%s", lista[i].f.base);
  p->p = perfilCarregado;
  { pthread_t t;
    if (pthread_create(&t, NULL, fioRechecar, p) == 0) pthread_detach(t);
    else { lista[i].checando = 0; free(p); } }
}
void lmaddon_rechecar(int i) { entrar(); rechecarI(i); sair(); }
void lmaddon_checar_novos(void) {
  entrar();
  for (int i = 0; i < nLista; i++) if (lista[i].f.ligado && (lista[i].estado == LMAE_NOVO || !lista[i].temMan)) {
    // Um que ja falhou sem nunca responder: tenta de novo so depois de 5 min.
    if (lista[i].estado != LMAE_NOVO && (long long)time(NULL) - lista[i].em < 300) continue;
    rechecarI(i);
  }
  sair();
}

// --- verificar um link novo -------------------------------------------------------
static LmaCheque cheque;
static LmaManifesto chequeMan;
static char chequeBase[LMA_BASE_MAX], *chequeCru;
static int chequeGer, chequeTroca = -1;
static char chequeQual[48];           // a qualidade escolhida antes de adicionar
static char chequeTrocaCh[16];
typedef struct { int ger; char base[LMA_BASE_MAX]; } PedC;
static int pararCheque(void *u) { int r; pthread_mutex_lock(&trava); r = ((PedC *)u)->ger != chequeGer; pthread_mutex_unlock(&trava); return r; }
static void *fioCheque(void *arg) {
  PedC *p = arg;
  Parar pr = { pararCheque, p };
  LmaManifesto *m = calloc(1, sizeof *m);
  char *cru = NULL;
  unsigned ms = 0;
  int c = m ? provar(p->base, m, &cru, &ms, &pr) : LMC_SEM;
  pthread_mutex_lock(&trava);
  if (p->ger == chequeGer) {
    cheque.estado = c; cheque.ms = ms;
    if (c == LMC_OK) {
      chequeMan = *m; free(chequeCru); chequeCru = cru; cru = NULL;
      snprintf(cheque.nome, sizeof cheque.nome, "%s", m->nome);
      snprintf(cheque.versao, sizeof cheque.versao, "%s", m->versao);
      snprintf(cheque.qualRotulo, sizeof cheque.qualRotulo, "%s", lma_qualidade_rotulo(m, NULL));
      cheque.nQual = m->nQual;
      for (int i = 0; i < nLista; i++)
        if (!strcmp(lista[i].f.id, m->id) && strcmp(lista[i].f.chave, chequeTrocaCh)) { cheque.estado = LMC_JATEM; cheque.ja = i; snprintf(cheque.nome, sizeof cheque.nome, "%s", nomeDe(&lista[i])); break; }
    }
  }
  pthread_mutex_unlock(&trava);
  printf("[lmaddon] link verificado: %d\n", c); fflush(stdout);
  free(m); free(cru); free(p);
  return NULL;
}
void lmaddon_checar(const char *link, int troca) {
  PedC *p = NULL;
  int l;
  entrar();
  chequeGer++; chequeQual[0] = 0;
  memset(&cheque, 0, sizeof cheque); cheque.ja = -1;
  chequeTroca = NA_LISTA(troca) ? troca : -1;
  snprintf(chequeTrocaCh, sizeof chequeTrocaCh, "%s", chequeTroca >= 0 ? lista[chequeTroca].f.chave : "");
  l = lma_link_base(link, chequeBase, sizeof chequeBase);
  if (l == LMA_LINK_INSEGURO) cheque.estado = LMC_INSEGURO;
  else if (l != LMA_LINK_OK) cheque.estado = LMC_NAOE;
  else {
    lma_host(chequeBase, cheque.host, sizeof cheque.host);
    cheque.casa = lma_url_de_casa(chequeBase);
    for (int i = 0; i < nLista; i++) if (!strcmp(lista[i].f.base, chequeBase)) {
      cheque.estado = LMC_JATEM_IGUAL; cheque.ja = i; snprintf(cheque.nome, sizeof cheque.nome, "%s", nomeDe(&lista[i]));
    }
    if (cheque.estado == LMC_NADA && chequeTroca < 0 && nLista >= LMA_MAX) cheque.estado = LMC_CHEIO;
    if (cheque.estado == LMC_NADA) {
      cheque.estado = LMC_RODANDO;
      if ((p = calloc(1, sizeof *p))) { p->ger = chequeGer; snprintf(p->base, sizeof p->base, "%s", chequeBase); }
      else cheque.estado = LMC_SEM;
    }
  }
  sair();
  if (p) {
    pthread_t t;
    if (pthread_create(&t, NULL, fioCheque, p) == 0) pthread_detach(t);
    else { free(p); entrar(); cheque.estado = LMC_SEM; sair(); }
  }
}
void lmaddon_checar_parar(void) { entrar(); chequeGer++; memset(&cheque, 0, sizeof cheque); cheque.ja = -1; sair(); }
void lmaddon_cheque(LmaCheque *o) { entrar(); *o = cheque; sair(); }
int lmaddon_cheque_qualidades(LmaOpcao *o, int max, int *sel) {
  int n = 0;
  entrar();
  if (sel) *sel = 0;
  if (cheque.estado == LMC_OK) {
    n = chequeMan.nQual < max ? chequeMan.nQual : max;
    memcpy(o, chequeMan.qual, sizeof *o * (size_t)n);
    for (int k = 0; sel && k < n; k++) if (!strcmp(o[k].valor, lma_qualidade(&chequeMan, chequeQual))) *sel = k;
  }
  sair();
  return n;
}
void lmaddon_cheque_qualidade(int q) {
  entrar();
  if (cheque.estado == LMC_OK && q >= 0 && q < chequeMan.nQual) {
    snprintf(chequeQual, sizeof chequeQual, "%s", chequeMan.qual[q].valor);
    snprintf(cheque.qualRotulo, sizeof cheque.qualRotulo, "%s", lma_qualidade_rotulo(&chequeMan, chequeQual));
  }
  sair();
}
static int porLink(int i) {         // com a trava: o link e a prova vao para lista[i]
  snprintf(lista[i].f.base, sizeof lista[i].f.base, "%s", chequeBase);
  snprintf(lista[i].f.id, sizeof lista[i].f.id, "%s", chequeMan.id);
  snprintf(lista[i].f.nome, sizeof lista[i].f.nome, "%s", chequeMan.nome);
  if (chequeQual[0]) snprintf(lista[i].f.qual, sizeof lista[i].f.qual, "%s", chequeQual);
  salvarFicha(&lista[i]);
  gravarProva(i, LMC_OK, &chequeMan, chequeCru, cheque.ms);
  sync_marcar_ajustes_sujos();
  memset(&cheque, 0, sizeof cheque); cheque.ja = -1;
  free(cache); cache = NULL; iCache = 0;
  return i;
}
int lmaddon_adicionar(void) {
  int i = -1;
  entrar();
  if (cheque.estado == LMC_OK) {
    if (chequeTrocaCh[0]) { if ((i = achar(chequeTrocaCh)) >= 0) i = porLink(i); }
    else if (nLista < LMA_MAX) {
      char ch[16];
      lms_id_curto("", chequeBase, ch, sizeof ch);
      // A chave de um addon que trocou de link pode ser a deste link.
      for (int k = 0; achar(ch) >= 0 && k < 32; k++) { char s[LMA_BASE_MAX + 8]; snprintf(s, sizeof s, "%s#%d", chequeBase, k); lms_id_curto("", s, ch, sizeof ch); }
      memset(&lista[nLista], 0, sizeof *lista);
      snprintf(lista[nLista].f.chave, sizeof lista[0].f.chave, "%s", ch);
      lista[nLista].f.ligado = 1;
      i = porLink(nLista++);
      salvarOrdem(); salvarLocal();
    }
  }
  sair();
  return i;
}
int lmaddon_usar_link_novo(void) {
  int i = -1;
  entrar();
  if (cheque.estado == LMC_JATEM && NA_LISTA(cheque.ja)) i = porLink(cheque.ja);
  sair();
  return i;
}

// --- perguntar a um addon ---------------------------------------------------------
typedef struct { char chave[16], nome[80], qual[48], base[LMA_BASE_MAX]; LmaManifesto man; int temMan, p; } Alvo;
static void copiarAlvo(const Addon *a, Alvo *o) {   // com a trava
  snprintf(o->chave, sizeof o->chave, "%s", a->f.chave); snprintf(o->nome, sizeof o->nome, "%s", nomeDe(a));
  snprintf(o->qual, sizeof o->qual, "%s", a->f.qual); snprintf(o->base, sizeof o->base, "%s", a->f.base);
  o->man = a->man; o->temMan = a->temMan; o->p = perfilCarregado;
}
static void anotar(const Alvo *al, int c) {         // o que a rede disse deste addon
  int i;
  if (c == P_PAROU || c == P_NAOE) return;          // 404 de uma musica nao e falha do addon
  pthread_mutex_lock(&trava);
  if (al->p == perfilCarregado && (i = achar(al->chave)) >= 0) {
    Addon *a = &lista[i];
    int e = c == P_OK ? LMAE_OK : c == P_PRESO ? LMAE_PRESO : LMAE_SEM;
    pular(a, c != P_OK);
    if (a->estado != e) { a->estado = e; a->em = (long long)time(NULL); salvarLocal(); toca(); }
    else if (c != P_OK) toca();
  }
  pthread_mutex_unlock(&trava);
}
// O manifest que a LegaSync nao traz: buscado na primeira vez que faz falta.
static int comManifesto(Alvo *al, const Parar *pr) {
  char url[LMA_BASE_MAX + 32];
  RedeResposta r;
  int c, i;
  if (al->temMan) return P_OK;
  if (!lma_url_manifesto(al->base, url, sizeof url)) return P_NAOE;
  c = pedir(url, T_BUSCA, pr, &r);
  if (c != P_OK) { anotar(al, c == P_NAOE ? P_SEM : c); return c; }
  al->temMan = lma_manifesto_ler(r.corpo, &al->man) && al->man.toca && !al->man.preso;
  if (al->temMan) {
    pthread_mutex_lock(&trava);
    if (al->p == perfilCarregado && (i = achar(al->chave)) >= 0) {
      char nome[64];
      lista[i].man = al->man; lista[i].temMan = 1;
      nomeMan(perfilCarregado, al->chave, nome, sizeof nome); dados_gravar(nome, r.corpo);
    }
    pthread_mutex_unlock(&trava);
  }
  rede_resposta_limpar(&r);
  return al->temMan ? P_OK : P_NAOE;
}
static int buscarEm(Alvo *al, const char *q, const char *tit, const char *art, LmaFaixa *f, int max, int *n, const Parar *pr) {
  char *url = malloc(LMA_URL_MAX);
  RedeResposta r;
  int c = comManifesto(al, pr);
  *n = 0;
  if (c != P_OK || !url || !lma_url_busca(al->base, &al->man, q, tit, art, al->qual, url, LMA_URL_MAX)) { free(url); return c == P_OK ? P_NAOE : c; }
  c = pedir(url, T_BUSCA, pr, &r);
  free(url);
  if (c == P_NAOE) c = P_SEM;                        // sem /search ele nao serve para nada
  if (c == P_OK) { *n = lma_busca_ler(r.corpo, f, max); if (*n < 0) { *n = 0; c = P_SEM; } rede_resposta_limpar(&r); }
  anotar(al, c);
  return c;
}

// --- a musica de um addon ("adn:") ------------------------------------------------
static void idAdn(const char *chave, const char *faixa, char *d, size_t n) {
  char s[440];
  snprintf(s, sizeof s, "%s/%s", chave, faixa);
  lms_id_curto("adn:", s, d, n);
}
static void registrarAdn(const char *chave, const LmaFaixa *f, LtItem *it) {   // com a trava
  Adn *a;
  memset(it, 0, sizeof *it);
  idAdn(chave, f->id, it->id, sizeof it->id);
  snprintf(it->titulo, sizeof it->titulo, "%s", f->titulo);
  snprintf(it->canal, sizeof it->canal, "%s", f->artista);
  snprintf(it->capa, sizeof it->capa, "%s", f->capa);
  it->duracao = f->duracao;
  if ((a = adnDe(it->id))) { a->vez = a->tocou ? a->vez : ++vezAdn; return; }
  if (!(a = adnNovo())) return;
  snprintf(a->id, sizeof a->id, "%s", it->id);
  snprintf(a->chave, sizeof a->chave, "%s", chave);
  a->f = *f;
  semTab(a->f.titulo); semTab(a->f.artista); semTab(a->f.id); semTab(a->f.capa);
}
void lmaddon_tocou(const char *id) {
  Adn *a;
  if (!lmaddon_eh(id)) return;
  entrar();
  if ((a = adnDe(id))) { adnTocou(a); salvarAdn(); }
  sair();
}

// --- tocar ------------------------------------------------------------------------
static char perguntaA[80];
static unsigned perguntaVez;       // um pedido antigo nao apaga o nome do novo
int lmaddon_perguntando(char *nome, size_t n) {
  int r;
  pthread_mutex_lock(&trava); r = perguntaA[0] != 0; if (nome && n) snprintf(nome, n, "%s", perguntaA); pthread_mutex_unlock(&trava);
  return r;
}
static void avisarNome(unsigned vez, const char *s) { pthread_mutex_lock(&trava); if (vez == perguntaVez) snprintf(perguntaA, sizeof perguntaA, "%s", s); pthread_mutex_unlock(&trava); }
static int jaTentou(const LmaQuero *q, const char *ch) { for (int i = 0; i < q->nTent; i++) if (!strcmp(q->tent[i], ch)) return 1; return 0; }

static int cacheLer(const char *mus, const char *ch, char *faixa, size_t n) {
  int r = 0;
  pthread_mutex_lock(&trava);
  for (int i = 0; cache && i < N_CACHE && !r; i++)
    if (!strcmp(cache[i].musica, mus) && !strcmp(cache[i].chave, ch)) { snprintf(faixa, n, "%s", cache[i].faixa); r = 1; }
  pthread_mutex_unlock(&trava);
  return r;
}
static void cachePor(const char *mus, const char *ch, const char *faixa) {
  pthread_mutex_lock(&trava);
  if (cache || (cache = calloc(N_CACHE, sizeof *cache))) {
    Casado *c = &cache[iCache]; iCache = (iCache + 1) % N_CACHE;
    snprintf(c->musica, sizeof c->musica, "%s", mus); snprintf(c->chave, sizeof c->chave, "%s", ch); snprintf(c->faixa, sizeof c->faixa, "%s", faixa);
  }
  pthread_mutex_unlock(&trava);
}
// Que faixa deste addon e a musica. P_OK com faixa[0] = achou.
static int faixaEm(Alvo *al, const char *id, const char *tit, const char *art, long dur, char *faixa, size_t nf, LmaFaixa *info, const Parar *pr) {
  LmaFaixa *f;
  char q[400];
  int n = 0, c, k;
  faixa[0] = 0;
  if (!art[0] || dur <= 0) return P_OK;              // sem artista e duracao nao da para ter certeza
  if (!(f = calloc(20, sizeof *f))) return P_OK;
  lma_consulta(tit, art, q, sizeof q);
  { char t[260], a[160];
    lma_titulo_limpo(tit, art, t, sizeof t); lma_artista_limpo(art, a, sizeof a);
    c = buscarEm(al, q, t, a, f, 20, &n, pr); }
  if (c == P_OK && (k = lma_melhor(tit, art, dur, f, n)) >= 0) {
    snprintf(faixa, nf, "%s", f[k].id);
    if (info) *info = f[k];
    if (id && id[0]) cachePor(id, al->chave, faixa);
  }
  free(f);
  return c;
}
static int tocarDe(Alvo *al, const LmaQuero *q, const char *direta, LmaToca *r, const Parar *pr) {
  char faixa[400] = "", *url;
  LmaStream *s;
  RedeResposta rr;
  int c, ok = 0;
  if (direta && direta[0]) snprintf(faixa, sizeof faixa, "%s", direta);
  else if (!cacheLer(q->id, al->chave, faixa, sizeof faixa)) faixaEm(al, q->id, q->titulo, q->artista, q->dur, faixa, sizeof faixa, NULL, pr);
  if (!faixa[0] || parou(pr) || comManifesto(al, pr) != P_OK) return 0;
  url = malloc(LMA_URL_MAX); s = calloc(1, sizeof *s);
  if (url && s && lma_url_stream(al->base, &al->man, faixa, al->qual, url, LMA_URL_MAX)) {
    c = pedir(url, T_STREAM, pr, &rr);
    anotar(al, c);
    if (c == P_OK) {
      if (lma_stream_ler(rr.corpo, s) == LMA_ST_OK) {
        // O tocador reconhece HLS e DASH pelo nome do arquivo; sem ele, uma
        // ancora (que nunca vai na rede) diz o formato.
        const char *anc = strchr(s->url, '#') ? "" : s->hls && !strstr(s->url, ".m3u8") ? "#a.m3u8" : s->dash && !strstr(s->url, ".mpd") ? "#a.mpd" : "";
        memset(r, 0, sizeof *r);
        ok = snprintf(r->url, sizeof r->url, "%s%s", s->url, anc) < (int)sizeof r->url;
        snprintf(r->codec, sizeof r->codec, "%s", s->codec[0] ? s->codec : s->hls ? "hls" : s->dash ? "dash" : "audio");
        snprintf(r->chave, sizeof r->chave, "%s", al->chave); snprintf(r->nome, sizeof r->nome, "%s", al->nome);
        r->bits = s->bits; r->hz = s->hz; r->kbps = s->kbps;
      }
      rede_resposta_limpar(&rr);
    }
  }
  free(url); free(s);
  return ok;
}
// Com a trava. A escolha que vale para esta musica: a de agora (o grupo da busca)
// ou a guardada em "Tocar de".
static const char *escolhaDe(const LmaQuero *q) {
  if (q->agora[0]) return q->agora;
  for (int i = 0; i < nEsc; i++) if (!strcmp(esc[i].id, q->id)) return esc[i].chave;
  return "";
}
int lmaddon_quer_yt(const LmaQuero *q) {
  int r;
  entrar(); r = !strcmp(escolhaDe(q), LMA_YT) && !jaTentou(q, LMA_YT); sair();
  return r;
}
int lmaddon_resolver(const LmaQuero *q, int avisar, LmaToca *r, int (*fp)(void *), void *u) {
  Parar pr = { fp, u };
  Alvo *al;
  char escolha[16], origem[16] = "", direta[400] = "";
  unsigned vez = 0;
  int n = 0, ok = 0;
  if (!lmaddon_n() || !(al = calloc(LMA_MAX, sizeof *al))) return 0;
  entrar();
  if (avisar) { vez = ++perguntaVez; perguntaA[0] = 0; }
  snprintf(escolha, sizeof escolha, "%s", escolhaDe(q));
  if (lmaddon_eh(q->id)) { Adn *a = adnDe(q->id); if (a) { snprintf(origem, sizeof origem, "%s", a->chave); snprintf(direta, sizeof direta, "%s", a->f.id); } }
  if (strcmp(escolha, LMA_YT) || jaTentou(q, LMA_YT)) {
    // A escolha da pessoa; sem ela, a ordem da lista.
    for (int passo = 0; passo < 2; passo++)
      for (int i = 0; i < nLista; i++) {
        const char *ch = lista[i].f.chave;
        int ja = 0;
        if (!passo && strcmp(ch, escolha)) continue;
        for (int k = 0; k < n; k++) ja |= !strcmp(al[k].chave, ch);
        if (ja || !lista[i].f.ligado || lista[i].estado == LMAE_QUEBRADO || pulando(&lista[i]) || jaTentou(q, ch)) continue;
        copiarAlvo(&lista[i], &al[n++]);
      }
  }
  sair();
  for (int i = 0; i < n && !ok && !parou(&pr); i++) {
    int dir = origem[0] && !strcmp(al[i].chave, origem) && direta[0];
    if (!dir && (!q->artista[0] || q->dur <= 0)) continue;
    if (avisar) avisarNome(vez, al[i].nome);
    ok = tocarDe(&al[i], q, dir ? direta : NULL, r, &pr);
  }
  if (avisar) avisarNome(vez, "");
  free(al);
  return ok;
}

// --- o par no YouTube Music ---------------------------------------------------------
int lmaddon_yt_agora(const char *id, const char *tit, const char *art, long dur, char *yt, size_t n) {
  LtItem *v = calloc(LT_MAX_ITENS, sizeof *v);
  char q[400], acao[24], e[200] = "", *json;
  int k, m = -1, mn = 0, respondeu = 0;
  Adn *a;
  yt[0] = 0;
  entrar();
  if ((a = adnDe(id))) { snprintf(yt, n, "%s", a->yt); }
  sair();
  if (yt[0] || !v) { free(v); return yt[0] != 0; }
  lma_consulta(tit, art, q, sizeof q);
  legacytube_acao_pais("buscarMusica", LT_MUSICA, acao, sizeof acao);
  json = lmus_kotlin(acao, q);
  k = legacytube_ler_itens(json, v, LT_MAX_ITENS, e, sizeof e);
  free(json);
  respondeu = k >= 0;
  for (int i = 0; i < k; i++) {
    int s = lma_casar(tit, art, dur, v[i].titulo, v[i].canal, v[i].duracao);
    if (s > mn) { mn = s; m = i; }
  }
  if (m >= 0) snprintf(yt, n, "%s", v[m].id);
  entrar();
  if (!(a = adnDe(id)) && (a = adnNovo())) {       // veio dos favoritos e o mapa ja a esqueceu
    snprintf(a->id, sizeof a->id, "%s", id); a->f.duracao = dur;
    snprintf(a->f.titulo, sizeof a->f.titulo, "%s", tit); snprintf(a->f.artista, sizeof a->f.artista, "%s", art);
    semTab(a->f.titulo); semTab(a->f.artista);
  }
  if (a) {
    if (yt[0]) snprintf(a->yt, sizeof a->yt, "%s", yt); else a->ytNao = respondeu;
    if (yt[0] && a->tocou) salvarAdn();
  }
  sair();
  free(v);
  return yt[0] != 0;
}
int lmaddon_yt_sabido(const char *id, char *yt, size_t n) {
  Adn *a;
  yt[0] = 0;
  entrar(); if ((a = adnDe(id))) snprintf(yt, n, "%s", a->yt); sair();
  return yt[0] != 0;
}
void lmaddon_capa(const char *id, char *d, size_t n) {
  Adn *a;
  if (!n) return;
  d[0] = 0;
  entrar(); if ((a = adnDe(id))) snprintf(d, n, "%s", a->f.capa); sair();
}
static char ytPedido[24]; static int ytRodando;
static void *fioYt(void *arg) {
  LtItem *it = arg;
  char yt[24];
  lmaddon_yt_agora(it->id, it->titulo, it->canal, it->duracao, yt, sizeof yt);
  pthread_mutex_lock(&trava);
  ytRodando = 0;
  if (!yt[0]) snprintf(ytPedido, sizeof ytPedido, "%s", it->id);
  pthread_mutex_unlock(&trava);
  free(it);
  return NULL;
}
int lmaddon_yt(const LtItem *it, char *yt, size_t n) {
  Adn *a;
  int r = 0, sai = 0;
  LtItem *c;
  yt[0] = 0;
  entrar();
  a = adnDe(it->id);
  if (a && a->yt[0]) { snprintf(yt, n, "%s", a->yt); r = 1; }
  else if ((a && a->ytNao) || (!ytRodando && !strcmp(ytPedido, it->id))) r = -1;
  else if (!ytRodando) { ytRodando = 1; sai = 1; }
  sair();
  if (sai) {
    pthread_t t;
    if ((c = malloc(sizeof *c))) *c = *it;
    if (c && pthread_create(&t, NULL, fioYt, c) == 0) pthread_detach(t);
    else { free(c); pthread_mutex_lock(&trava); ytRodando = 0; pthread_mutex_unlock(&trava); r = -1; }
  }
  return r;
}

// --- busca ------------------------------------------------------------------------
static LmaAchado *ach; static int nAch, faltam, gerBusca;
static unsigned gerAch;
static int respB;                    // addons que responderam a esta busca
static char buscaQ[300];
typedef struct { Alvo al; char q[300]; int ger; } PedB;
static int pararBusca(void *u) { int r; pthread_mutex_lock(&trava); r = ((PedB *)u)->ger != gerBusca; pthread_mutex_unlock(&trava); return r; }
static void *fioBusca(void *arg) {
  PedB *p = arg;
  Parar pr = { pararBusca, p };
  LmaFaixa *f = calloc(20, sizeof *f);
  char contou[N_ACH] = {0};
  int n = 0, c = P_SEM;
  if (f) c = buscarEm(&p->al, p->q, NULL, NULL, f, 20, &n, &pr);
  pthread_mutex_lock(&trava);
  if (p->ger == gerBusca) {
    for (int i = 0; i < n && ach; i++) {
      int k;
      // A mesma musica noutro addon: conta no "+N" da que ja esta na tela
      // (nada muda de lugar com o foco em cima).
      for (k = 0; k < nAch; k++)
        if (strcmp(ach[k].chave, p->al.chave) && lma_casar(ach[k].it.titulo, ach[k].it.canal, ach[k].it.duracao, f[i].titulo, f[i].artista, f[i].duracao) >= 80) break;
      if (k < nAch) { if (!contou[k]) { contou[k] = 1; ach[k].mais++; } continue; }
      if (nAch >= N_ACH) break;
      registrarAdn(p->al.chave, &f[i], &ach[nAch].it);
      snprintf(ach[nAch].chave, sizeof ach[0].chave, "%s", p->al.chave);
      snprintf(ach[nAch].fonte, sizeof ach[0].fonte, "%s", p->al.nome);
      lma_faixa_selo(&f[i], ach[nAch].selo, sizeof ach[0].selo);
      ach[nAch].mais = 0;
      nAch++;
    }
    if (c == P_OK || c == P_NAOE) respB++;
    faltam--; gerAch++;
  }
  pthread_mutex_unlock(&trava);
  free(f); free(p);
  return NULL;
}
static void buscaSem(void *arg) {
  PedB *p = arg;
  pthread_mutex_lock(&trava); if (p->ger == gerBusca) { faltam--; gerAch++; } pthread_mutex_unlock(&trava);
  free(p);
}
void lmaddon_buscar(const char *q) {
  PedB *p[LMA_MAX];
  int n = 0;
  entrar();
  if (!ach) ach = calloc(N_ACH, sizeof *ach);
  gerBusca++; gerAch++; nAch = 0; faltam = 0; respB = 0;
  snprintf(buscaQ, sizeof buscaQ, "%s", q ? q : "");
  for (int i = 0; buscaQ[0] && ach && i < nLista; i++) {
    if (!lista[i].f.ligado || lista[i].estado == LMAE_QUEBRADO || pulando(&lista[i])) continue;
    if (!(p[n] = calloc(1, sizeof **p))) continue;
    copiarAlvo(&lista[i], &p[n]->al);
    snprintf(p[n]->q, sizeof p[n]->q, "%s", buscaQ); p[n]->ger = gerBusca;
    n++;
  }
  faltam = n;
  sair();
  for (int i = 0; i < n; i++) soltar(fioBusca, p[i], buscaSem);
}
int lmaddon_buscando(void) { int r; pthread_mutex_lock(&trava); r = faltam; pthread_mutex_unlock(&trava); return r; }
int lmaddon_achados_n(void) { int r; pthread_mutex_lock(&trava); r = nAch; pthread_mutex_unlock(&trava); return r; }
int lmaddon_busca_muda(void) { int r; pthread_mutex_lock(&trava); r = !faltam && !respB; pthread_mutex_unlock(&trava); return r; }
unsigned lmaddon_busca_geracao(void) { unsigned r; pthread_mutex_lock(&trava); r = gerAch; pthread_mutex_unlock(&trava); return r; }
int lmaddon_achados(LmaAchado *o, int max) {
  int n;
  pthread_mutex_lock(&trava);
  n = nAch < max ? nAch : max;
  if (n > 0) memcpy(o, ach, sizeof *o * (size_t)n);
  pthread_mutex_unlock(&trava);
  return n;
}

// --- Tocar de ---------------------------------------------------------------------
static LmaFonte fontes[LMA_MAX]; static int nFontes, gerFontes;
typedef struct { Alvo al; LtItem it; int ger, k; } PedF;
static int pararFonte(void *u) { int r; pthread_mutex_lock(&trava); r = ((PedF *)u)->ger != gerFontes; pthread_mutex_unlock(&trava); return r; }
static void fonteDiz(const PedF *p, int e, const char *selo) {
  pthread_mutex_lock(&trava);
  if (p->ger == gerFontes) { fontes[p->k].estado = e; snprintf(fontes[p->k].selo, sizeof fontes[0].selo, "%s", selo); }
  pthread_mutex_unlock(&trava);
}
static void *fioFonte(void *arg) {
  PedF *p = arg;
  Parar pr = { pararFonte, p };
  LmaFaixa *info = calloc(1, sizeof *info);
  char faixa[400], selo[16] = "";
  int c = P_SEM, e;
  if (info) {
    c = faixaEm(&p->al, p->it.id, p->it.titulo, p->it.canal, p->it.duracao, faixa, sizeof faixa, info, &pr);
    e = c == P_OK ? (faixa[0] ? LMF_TEM : LMF_NAO) : LMF_SEM;
    if (e == LMF_TEM) lma_faixa_selo(info, selo, sizeof selo);
  } else e = LMF_SEM;
  fonteDiz(p, e, selo);
  free(info); free(p);
  return NULL;
}
static void fonteSem(void *arg) { fonteDiz(arg, LMF_SEM, ""); free(arg); }
void lmaddon_fontes_pedir(const LtItem *it) {
  PedF *p[LMA_MAX];
  int n = 0;
  entrar();
  gerFontes++; nFontes = 0;
  for (int i = 0; i < nLista; i++) {
    LmaFonte *f = &fontes[nFontes];
    Adn *a = lmaddon_eh(it->id) ? adnDe(it->id) : NULL;
    if (!lista[i].f.ligado) continue;
    memset(f, 0, sizeof *f);
    snprintf(f->chave, sizeof f->chave, "%s", lista[i].f.chave); snprintf(f->nome, sizeof f->nome, "%s", nomeDe(&lista[i]));
    if (a && !strcmp(a->chave, f->chave)) { f->estado = LMF_TEM; lma_faixa_selo(&a->f, f->selo, sizeof f->selo); }
    else if (lista[i].estado == LMAE_QUEBRADO || pulando(&lista[i])) f->estado = LMF_SEM;
    else if ((p[n] = calloc(1, sizeof **p))) {
      copiarAlvo(&lista[i], &p[n]->al); p[n]->it = *it; p[n]->ger = gerFontes; p[n]->k = nFontes; n++;
    } else f->estado = LMF_SEM;
    nFontes++;
  }
  sair();
  for (int i = 0; i < n; i++) soltar(fioFonte, p[i], fonteSem);
}
int lmaddon_fontes(LmaFonte *o, int max) {
  int n;
  pthread_mutex_lock(&trava);
  n = nFontes < max ? nFontes : max;
  memcpy(o, fontes, sizeof *o * (size_t)n);
  pthread_mutex_unlock(&trava);
  return n;
}
void lmaddon_escolha(const char *id, char *d, size_t n) {
  if (!n) return;
  d[0] = 0;
  entrar();
  for (int i = 0; i < nEsc; i++) if (!strcmp(esc[i].id, id) && (!strcmp(esc[i].chave, LMA_YT) || achar(esc[i].chave) >= 0)) snprintf(d, n, "%s", esc[i].chave);
  sair();
}
void lmaddon_escolher(const char *id, const char *chave) {
  if (!id || !id[0]) return;
  entrar();
  for (int i = 0; i < nEsc; i++) if (!strcmp(esc[i].id, id)) { memmove(&esc[i], &esc[i + 1], sizeof *esc * (size_t)(nEsc - i - 1)); nEsc--; break; }
  if (chave && chave[0]) {
    if (nEsc >= N_ESC) { memmove(esc, esc + 1, sizeof *esc * (N_ESC - 1)); nEsc--; }
    snprintf(esc[nEsc].id, sizeof esc[0].id, "%s", id); snprintf(esc[nEsc].chave, sizeof esc[0].chave, "%s", chave); nEsc++;
  }
  salvarEsc();
  sair();
}
int lmaddon_nome_de(const char *chave, char *d, size_t n) {
  int i;
  entrar();
  i = achar(chave);
  snprintf(d, n, "%s", i >= 0 ? nomeDe(&lista[i]) : "");
  sair();
  return i >= 0;
}
