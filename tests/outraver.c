// O fluxo inteiro das outras versoes do Nuvio (src/outraver.c): a lista, o
// download em pedacos, a conferencia, o instalador do Android e o que os botoes
// oferecem. A rede, o Android, o espaco livre e o relogio sao de mentira; os
// arquivos sao de verdade, numa pasta do teste.
#ifndef OUTRAVER_C
#define OUTRAVER_C "../src/outraver.c"
#endif
#include OUTRAVER_C
#include <dirent.h>
#include <pthread.h>
#include <time.h>
#ifdef _WIN32
#include <direct.h>
#endif

static int falhas;
static const char *caso = "";
#define CHECA(x) do { if (!(x)) { printf("FALHOU linha %d (%s): %s\n", __LINE__, caso, #x); falhas++; } } while (0)

// --- SDL ------------------------------------------------------------------------
struct SDL_mutex { pthread_mutex_t m; };
struct SDL_Thread { int x; };
static pthread_mutex_t tr = PTHREAD_MUTEX_INITIALIZER;
static Uint32 relogio;
static unsigned dormiu;                 // o quanto o fio esperou entre tentativas; o relogio dos quadros nao anda com isso
static int fiosNascidos, semFio;
Uint32 SDL_GetTicks(void) { Uint32 r; pthread_mutex_lock(&tr); r = relogio; pthread_mutex_unlock(&tr); return r; }
void SDL_Delay(Uint32 ms) { pthread_mutex_lock(&tr); dormiu += ms; pthread_mutex_unlock(&tr); }
SDL_mutex *SDL_CreateMutex(void) { SDL_mutex *m = malloc(sizeof *m); if (m) pthread_mutex_init(&m->m, NULL); return m; }
int SDL_LockMutex(SDL_mutex *m) { return pthread_mutex_lock(&m->m); }
int SDL_UnlockMutex(SDL_mutex *m) { return pthread_mutex_unlock(&m->m); }
typedef struct { int (*f)(void *); void *p; } FioSdl;
static void *rodaFio(void *a) { FioSdl x = *(FioSdl *)a; free(a); x.f(x.p); return NULL; }
SDL_Thread *SDL_CreateThread(int (*f)(void *), const char *nome, void *p) {
  static SDL_Thread um;
  pthread_t t;
  FioSdl *x;
  (void)nome;
  if (semFio || !(x = malloc(sizeof *x))) return NULL;
  x->f = f; x->p = p; fiosNascidos++;
  if (pthread_create(&t, NULL, rodaFio, x)) { free(x); return NULL; }
  pthread_detach(t);
  return &um;
}
void SDL_DetachThread(SDL_Thread *t) { (void)t; }

// --- o disco e o espaco ---------------------------------------------------------
static char pasta[300];
static long long livre;
char *dados_caminho(char *dst, unsigned tam, const char *nome) { snprintf(dst, tam, "%s/%s", pasta, nome); return dst; }
int statvfs(const char *c, struct statvfs *s) { (void)c; memset(s, 0, sizeof *s); s->f_frsize = 4096; s->f_bavail = (unsigned long)(livre / 4096); return 0; }
// Quantos arquivos ha na pasta do download; `limpar` apaga todos.
static int naPasta(int limpar) {
  char dir[400], c[900];
  int n = 0, achou = 1;
  snprintf(dir, sizeof dir, "%s/atualizacao", pasta);
  while (achou) {
    DIR *d = opendir(dir);
    struct dirent *e;
    achou = 0; n = 0;
    while (d && (e = readdir(d))) {
      if (e->d_name[0] == '.') continue;
      n++;
      if (!limpar) continue;
      snprintf(c, sizeof c, "%s/%s", dir, e->d_name);
      if (remove(c) && rmdir(c)) { printf("nao deu para limpar a pasta do teste\n"); exit(2); }
      achou = 1;
      break;
    }
    if (d) closedir(d);
    if (!limpar) break;
  }
  return n;
}
static int existe(const char *nome) { char c[700]; struct stat s; snprintf(c, sizeof c, "%s/atualizacao/%s", pasta, nome); return stat(c, &s) == 0; }

// --- as duas paginas do GitHub --------------------------------------------------
#define ESTE "c3c967d4fac138de15126da01ea3ae43b52e6aa23106e336c2acc607ae0f2add"
#define CERTO1 "1111111111111111111111111111111111111111111111111111111111111111"
#define CERTO2 "2222222222222222222222222222222222222222222222222222222222222222"
enum { ARQ_A, ARQ_B, ARQ_C, ARQ_D, ARQ_N };   // A: tres pedacos; os outros: dois, todos do mesmo tamanho
static struct { unsigned char *p; long long n; char hash[65]; } arq[ARQ_N];
enum { PAG_OK, PAG_FORA, PAG_403, PAG_CORTADA, PAG_VAZIA };
static struct { int modo, arquivo; char versao[32]; const char *quando; } pag[OV_N];
static int listas[OV_N], listasAndroid, listaPresa;

static int pedacos(int i) { return (int)((arq[pag[i].arquivo].n + (8 << 20) - 1) / (8 << 20)); }
static void urlDe(int i, char *d, size_t n) {
  snprintf(d, n, "%sv%s/Nuvio-%s%s", ov_fonte(i)->base, pag[i].versao, pag[i].versao, ov_fonte(i)->sufixo);
}
static char *paginaDe(int i) {
  char *b = malloc(4096), url[512];
  size_t k;
  if (!b) exit(2);
  if (pag[i].modo == PAG_403) { strcpy(b, "{\"message\":\"API rate limit exceeded\"}"); return b; }
  if (pag[i].modo == PAG_VAZIA) { strcpy(b, "[]"); return b; }
  urlDe(i, url, sizeof url);
  k = (size_t)snprintf(b, 4096, "[{\"tag_name\":\"v%s\",\"name\":\"Nuvio %s\",\"draft\":false,\"prerelease\":false,\"published_at\":\"2026-12-01T10:00:00Z\","
    "\"assets\":[{\"state\":\"uploaded\",\"size\":%lld,\"digest\":\"sha256:%s\",\"updated_at\":\"%s\",\"browser_download_url\":\"%s\"}],\"body\":\"- novo %s\"}]",
    pag[i].versao, pag[i].versao, arq[pag[i].arquivo].n, arq[pag[i].arquivo].hash, pag[i].quando, url, arq[pag[i].arquivo].hash);
  if (pag[i].modo == PAG_CORTADA) b[k - 20] = 0;
  return b;
}
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  int i = 0;
  memset(r, 0, sizeof *r);
  while (i < OV_N && strcmp(p->url, ov_fonte(i)->lista)) i++;
  if (i == OV_N) { printf("FALHOU: pediu %s\n", p->url); falhas++; return 0; }
  // A conexao tem de ser a verificada: e dela que sai o sha256.
  if (p->tls_pessoal || p->ca_arquivo || !p->seguir || (p->metodo && strcmp(p->metodo, "GET"))) { printf("FALHOU: o pedido da lista mudou\n"); falhas++; }
  pthread_mutex_lock(&tr); listas[i]++; pthread_mutex_unlock(&tr);
  fio_preso(&listaPresa);
  if (pag[i].modo == PAG_FORA) { r->erro = REDE_TRANSPORTE; return 0; }
  r->status = pag[i].modo == PAG_403 ? 403 : 200;
  r->corpo = paginaDe(i); r->n_corpo = strlen(r->corpo);
  return 1;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); memset(r, 0, sizeof *r); }
static int semLibcurl;                   // so a pilha do Android responde
char *android_http(const char *verbo, const char *url, const char *cabs, const char *corpo, int prazoMs, int *status, int *retryAfter, long *n, char *erro, size_t nErro) {
  int i = strcmp(url, ov_fonte(0)->lista) ? 1 : 0;
  (void)cabs; (void)corpo; (void)prazoMs; (void)retryAfter; (void)erro; (void)nErro;
  if (strcmp(verbo, "GET") || strcmp(url, ov_fonte(i)->lista)) { printf("FALHOU: android_http %s %s\n", verbo, url); falhas++; }
  pthread_mutex_lock(&tr); listasAndroid++; pthread_mutex_unlock(&tr);
  *status = 0;
  if (!semLibcurl) return NULL;
  *status = 200;
  { int m = pag[i].modo; char *c; pag[i].modo = PAG_OK; c = paginaDe(i); pag[i].modo = m; *n = (long)strlen(c); return c; }
}

// --- o download -----------------------------------------------------------------
// Sem plano, o servidor entrega o pedaco pedido (206). Com plano, cada pedido
// gasta uma linha: o status e quantos bytes manda antes de a conexao cair (-1 =
// tudo). Num 200 ele ignora a faixa e manda o arquivo desde o comeco. Com o
// status MUDO ele aceita a conexao e nao manda nada, ate alguem desistir.
#define MUDO (-1)
typedef struct { int st; long long manda; } Plano;
static Plano plano[24];
static int nPlano, iPlano, servido[OV_N];  // servido: o arquivo que o servidor entrega, se nao for o da lista (+1)
typedef struct { int i; long long de, ate; } Pedido;
static Pedido pedidos[80];
static int nPedidos, corpoPreso, mudoMs;  // mudoMs: quanto o ultimo pedido sem resposta durou
static long long entregues;               // bytes que chegaram ao app
static void planejar(const Plano *p, int n) { memcpy(plano, p, (size_t)n * sizeof *p); nPlano = n; iPlano = 0; }
#define PLANO(...) do { static const Plano p_[] = { __VA_ARGS__ }; planejar(p_, (int)(sizeof p_ / sizeof *p_)); } while (0)

static void dormirMs(int ms) { struct timespec t = { 0, ms * 1000000L }; nanosleep(&t, NULL); }
int rede_baixar_fluxo_ate(const char *url, int segundos, const char *const *cab, int (*cb)(const char *, size_t, void *), void *u, long long maxBytes, volatile int *cancelar, int *status, long long *bytes) {
  int i = strstr(url, "/iqui27/") ? OV_ESTAVEL : OV_NAMER, k, inteiro;
  Plano p = { 206, -1 };
  char certa[512];
  long long de = -1, ate = -1, n, foi = 0;
  const unsigned char *dados;
  static const char pagina[] = "<html>504 Gateway Time-out</html>";
  (void)segundos;
  *status = 0;
  if (bytes) *bytes = 0;
  for (k = 0; cab && cab[k]; k++) if (sscanf(cab[k], "Range: bytes=%lld-%lld", &de, &ate) != 2) { printf("FALHOU: cabecalho %s\n", cab[k]); falhas++; }
  pthread_mutex_lock(&tr);
  if (nPedidos < 80) { pedidos[nPedidos].i = i; pedidos[nPedidos].de = de; pedidos[nPedidos++].ate = ate; }
  if (iPlano < nPlano) p = plano[iPlano++];
  k = servido[i] ? servido[i] - 1 : pag[i].arquivo;
  pthread_mutex_unlock(&tr);
  urlDe(i, certa, sizeof certa);
  if (strcmp(url, certa)) { *status = 404; return 0; }          // a pagina trocou de versao
  if (de < 0 || ate < de || maxBytes != arq[pag[i].arquivo].n - de) { printf("FALHOU: pediu %lld-%lld (teto %lld)\n", de, ate, maxBytes); falhas++; }
  if (p.st == MUDO) { for (mudoMs = 0; mudoMs < 3000 && !(cancelar && *cancelar); mudoMs++) dormirMs(1); return 0; }
  *status = p.st;
  if (!p.st) return 0;
  if (p.st >= 400) { cb(pagina, sizeof pagina - 1, u); return 0; }
  if (p.st == 200) { de = 0; ate = arq[k].n - 1; }
  if (ate >= arq[k].n) ate = arq[k].n - 1;
  dados = arq[k].p + de; n = ate - de + 1;
  inteiro = p.manda < 0 || p.manda >= n;
  if (!inteiro) n = p.manda;
  while (foi < n) {
    long long q = n - foi < 16384 ? n - foi : 16384;
    if (foi + q > maxBytes) return 0;                            // o teto da rede de verdade
    if (!cb((const char *)dados + foi, (size_t)q, u)) return 1;  // cortado de proposito
    foi += q; entregues += q;
    fio_preso(&corpoPreso);
  }
  if (bytes) *bytes = foi;
  return inteiro;
}
int rede_baixar_fluxo(const char *url, int segundos, const char *const *cab, int (*cb)(const char *, size_t, void *), void *u, long long maxBytes, int *status, long long *bytes) {
  return rede_baixar_fluxo_ate(url, segundos, cab, cb, u, maxBytes, NULL, status, bytes);
}

// --- o Android ------------------------------------------------------------------
static struct { int tem; char versao[40]; const char *cert; long long ms; char arquivo[700]; } inst[OV_N];
static int leituras[OV_N], instalacoes[OV_N], remocoes[OV_N], aberturas[OV_N], pedePermissao, podeInstalar, instalaRet, removeRet;
static const char *apkPacote[OV_N], *apkCert[OV_N];   // o que ha dentro do APK que o servidor entrega
static struct { int arquivo; char versao[32]; } entrega[OV_N];   // o que deve ir ao instalador, se nao for o da pagina (+1)
static int doPacote(const char *p) { int i; for (i = 0; i < OV_N; i++) if (!strcmp(p, ov_fonte(i)->pacote)) return i; printf("FALHOU: pacote %s\n", p); falhas++; return 0; }
int android_app_versao(const char *pacote, char *dst, size_t n) {
  int i = doPacote(pacote);
  leituras[i]++;
  dst[0] = 0;
  if (!inst[i].tem) return 0;
  snprintf(dst, n, "%s\t%s\t%lld\t%s", inst[i].versao, inst[i].cert, inst[i].ms, inst[i].arquivo);
  return 1;
}
int android_apk_dados(const char *caminho, char *dst, size_t n) {
  int i = strstr(caminho, "/outra-estavel-") ? OV_ESTAVEL : OV_NAMER;
  struct stat s;
  dst[0] = 0;
  if (stat(caminho, &s)) return 0;
  snprintf(dst, n, "%s\t%s\t%s", apkPacote[i], pag[i].versao, apkCert[i]);
  return 1;
}
int android_pode_instalar(void) { pedePermissao++; return podeInstalar; }
int android_instalar_outro_apk(const char *caminho) {
  int i = strstr(caminho, "/outra-estavel-") ? OV_ESTAVEL : OV_NAMER;
  char nome[200];
  static unsigned char b[1 << 16];
  int q = entrega[i].arquivo ? entrega[i].arquivo - 1 : pag[i].arquivo;
  long long n = arq[q].n, lido = 0;
  size_t k;
  FILE *f = fopen(caminho, "rb");
  snprintf(nome, sizeof nome, "/atualizacao/outra-%s-%s.apk", ov_fonte(i)->id, entrega[i].arquivo ? entrega[i].versao : pag[i].versao);
  while (f && (k = fread(b, 1, sizeof b, f)) > 0) { if (lido + (long long)k > n || memcmp(b, arq[q].p + lido, k)) break; lido += (long long)k; }
  if (f) fclose(f);
  if (!strstr(caminho, nome) || lido != n) { printf("FALHOU (%s): ao instalador foi %s\n", caso, caminho); falhas++; }
  instalacoes[i]++;
  return instalaRet;
}
int android_remover_app(const char *pacote) { remocoes[doPacote(pacote)]++; return removeRet; }
int android_abrir_app(const char *pacote) { aberturas[doPacote(pacote)]++; return 1; }

// --- ajuda ----------------------------------------------------------------------
static OvInfo o;
static int bt[OV_BOTOES];
static OvInfo *ver(int i) { outraver_info(i, &o); return &o; }
static int botoesSao(int i, int a, int b, int c) {
  int n = outraver_botoes(ver(i), bt), quer = (a != 0) + (b != 0) + (c != 0);
  return n == quer && (n < 1 || bt[0] == a) && (n < 2 || bt[1] == b) && (n < 3 || bt[2] == c);
}
static void passo(Uint32 ms, int naTela, int cartao) {
  Uint32 t;
  pthread_mutex_lock(&tr); relogio += ms; t = relogio; pthread_mutex_unlock(&tr);
  outraver_passo(t, naTela, cartao);
}
static void quadros(int cartao) { int k; for (k = 0; k < 3; k++) { passo(16, 1, cartao); assentar(); } }
static void instalar(int i, const char *versao, const char *cert, long long ms, const char *arquivo) {
  inst[i].tem = 1; inst[i].cert = cert; inst[i].ms = ms;
  snprintf(inst[i].versao, sizeof inst[i].versao, "%s", versao);
  snprintf(inst[i].arquivo, sizeof inst[i].arquivo, "%s", arquivo);
}
static void zerar(const char *nome) {
  int i;
  assentar();
  caso = nome;
  for (i = 0; i < OV_N; i++) free(ov[i].log);
  memset(ov, 0, sizeof ov);
  temPasso = 0; cartaoAgora = -1; ultPasso = 0;
  naPasta(1);
  relogio += 100000; dormiu = 0; fiosNascidos = semFio = 0;
  livre = 1LL << 40;
  memset(pag, 0, sizeof pag); memset(listas, 0, sizeof listas); listasAndroid = listaPresa = semLibcurl = 0;
  strcpy(pag[0].versao, "2.0.8"); pag[0].arquivo = ARQ_D; pag[0].quando = "2026-11-01T10:00:00Z";
  strcpy(pag[1].versao, "2.0.9"); pag[1].arquivo = ARQ_B; pag[1].quando = "2026-12-03T10:00:00Z";
  nPlano = iPlano = nPedidos = corpoPreso = mudoMs = 0; entregues = 0; memset(servido, 0, sizeof servido); memset(entrega, 0, sizeof entrega);
  memset(inst, 0, sizeof inst); memset(leituras, 0, sizeof leituras); memset(instalacoes, 0, sizeof instalacoes);
  memset(remocoes, 0, sizeof remocoes); memset(aberturas, 0, sizeof aberturas);
  pedePermissao = 0; podeInstalar = instalaRet = removeRet = 1;
  apkPacote[0] = ov_fonte(0)->pacote; apkPacote[1] = ov_fonte(1)->pacote; apkCert[0] = ESTE; apkCert[1] = CERTO2;
}
// Abre o cartao da versao i, com a lista ja lida.
static void cartao(int i) { quadros(-1); outraver_cartao(i); quadros(i); }
static void apertar(int i, int b) { outraver_apertar(i, b); assentar(); }
static int faixa(int n, long long de) { return n < nPedidos && pedidos[n].de == de; }
#define MB (1LL << 20)

// --- os casos ---------------------------------------------------------------------
static void soComALinhaNaTela(void) {
  char *l;
  Uint32 t;
  int k;
  zerar("fora da tela");
  for (k = 0; k < 5; k++) passo(16, 0, -1);
  assentar();
  CHECA(!listas[0] && !listas[1] && !leituras[0] && !leituras[1] && !fiosNascidos);
  // A busca dos Ajustes mostra a linha fora da pagina: le o que esta instalado, e so.
  ver(0); CHECA(leituras[0] == 1 && !listas[0] && o.lista == OVC_NUNCA && o.acao == OVA_NADA && !o.instalada[0] && !o.nova[0]);
  CHECA(botoesSao(0, 0, 0, 0) && !outraver_log(0));
  quadros(-1);
  CHECA(listas[0] == 1 && listas[1] == 1);
  ver(0); CHECA(o.lista == OVC_OK && o.acao == OVA_INSTALAR && !strcmp(o.nova, "2.0.8") && o.mb == 8 && !o.tiraAntes && o.novaMs == 1793527200000LL);
  ver(1); CHECA(o.lista == OVC_OK && o.acao == OVA_INSTALAR && !strcmp(o.nova, "2.0.9") && !o.tiraAntes);
  l = outraver_log(0); CHECA(l && strstr(l, "Nuvio 2.0.8") && strstr(l, "novo")); free(l);
  CHECA(!nPedidos && !pedePermissao && !instalacoes[0] && !instalacoes[1]);

  // Uma lista por hora, e nenhuma com a linha fora da tela.
  for (k = 0; k < 3590; k++) passo(1000, 1, -1);
  assentar(); CHECA(listas[0] == 1 && listas[1] == 1);
  for (k = 0; k < 40; k++) passo(1000, 0, -1);
  assentar(); CHECA(listas[0] == 1);
  for (k = 0; k < 20; k++) { passo(1000, 1, -1); assentar(); }
  CHECA(listas[0] == 2 && listas[1] == 2);
  // Sem resposta: fica o que ja se sabia, e a proxima pergunta e em 10 minutos.
  pag[0].modo = pag[1].modo = PAG_FORA;
  for (k = 0; k < 3700; k++) { passo(1000, 1, -1); assentar(); if (listas[0] == 3) break; }
  CHECA(listas[0] == 3 && listasAndroid && ver(0)->lista == OVC_SEM_RESPOSTA && !strcmp(o.nova, "2.0.8") && o.acao == OVA_INSTALAR);
  for (k = 0; k < 590; k++) passo(1000, 1, -1);
  assentar(); CHECA(listas[0] == 3);
  for (k = 0; k < 20; k++) { passo(1000, 1, -1); assentar(); }
  CHECA(listas[0] == 4);

  // O fio carimba a lista DEPOIS de o quadro comecar: isso nao e uma lista de 49 dias atras.
  zerar("carimbo do fio");
  listaPresa = 1; passo(16, 1, -1); t = SDL_GetTicks();
  pthread_mutex_lock(&tr); relogio += 50; pthread_mutex_unlock(&tr);
  fio_mudar(&listaPresa, 0); assentar();
  outraver_passo(t + 16, 1, -1); assentar();
  CHECA(listas[0] == 1 && listas[1] == 1 && ver(0)->lista == OVC_OK);

  // A TV que nunca desliga: 30 dias depois, tudo e consultado de novo (o relogio de 32 bits
  // passa da metade, e a diferenca com sinal dizia que ainda nao era hora).
  zerar("um mes sem abrir os Ajustes");
  quadros(-1); CHECA(listas[0] == 1); k = leituras[0];
  instalar(0, "2.0.7", ESTE, 1, "/nao/existe"); strcpy(pag[0].versao, "2.0.10");
  passo(30u * 86400u * 1000u, 1, -1); assentar();
  CHECA(leituras[0] > k && listas[0] == 2 && !strcmp(ver(0)->instalada, "2.0.7") && !strcmp(o.nova, "2.0.10") && o.acao == OVA_ATUALIZAR);
}

static void aListaQueNaoVem(void) {
  static const int modos[] = { PAG_FORA, PAG_403, PAG_CORTADA };
  int k;
  for (k = 0; k < 3; k++) {
    zerar("lista ruim");
    pag[0].modo = modos[k];
    quadros(-1);
    ver(0); CHECA(o.lista == OVC_SEM_RESPOSTA && !o.nova[0] && o.acao == OVA_NADA);
    // So quem nao respondeu nada e perguntado de novo pela pilha do Android.
    CHECA(listasAndroid == (modos[k] == PAG_FORA));
    CHECA(botoesSao(0, OVB_REPETIR, 0, 0));
    pag[0].modo = PAG_OK;
    cartao(0);                            // abrir o cartao ja pergunta de novo
    CHECA(ver(0)->lista == OVC_OK && botoesSao(0, OVB_INSTALAR, 0, 0) && listas[0] == 2);
  }
  zerar("tentar de novo so a lista");
  pag[0].modo = PAG_FORA; cartao(0); k = listas[0];
  apertar(0, OVB_REPETIR); CHECA(listas[0] == k + 1 && ver(0)->estado == OVE_PARADO && !nPedidos && !pedePermissao);
  instalar(0, "2.0.7", ESTE, 1, "/nao/existe"); quadros(0); passo(2100, 1, 0); assentar();
  CHECA(botoesSao(0, OVB_ABRIR, OVB_REPETIR, 0));
  zerar("sem libcurl");
  pag[0].modo = PAG_FORA; semLibcurl = 1; quadros(-1);
  CHECA(ver(0)->lista == OVC_OK && !strcmp(o.nova, "2.0.8") && listasAndroid == 1);
  zerar("pagina sem APK");
  pag[0].modo = PAG_VAZIA; quadros(-1);
  CHECA(ver(0)->lista == OVC_OK && !o.nova[0] && o.acao == OVA_NADA && botoesSao(0, 0, 0, 0));
  // O cartao aberto de novo com uma lista de poucos minutos nao pergunta outra vez; depois de 5, sim.
  zerar("lista fresca");
  cartao(0); CHECA(listas[0] == 1);
  for (k = 0; k < 200; k++) passo(1000, 1, -1);
  outraver_cartao(0); assentar(); CHECA(listas[0] == 1);
  for (k = 0; k < 200; k++) passo(1000, 1, -1);
  outraver_cartao(0); assentar(); CHECA(listas[0] == 2);
}

static void instalarDoZero(void) {
  zerar("instalar");
  pag[0].arquivo = ARQ_A; cartao(0);
  CHECA(botoesSao(0, OVB_INSTALAR, 0, 0));
  corpoPreso = 1; outraver_apertar(0, OVB_INSTALAR); assentar();
  CHECA(ver(0)->estado == OVE_BAIXANDO && botoesSao(0, OVB_CANCELAR, 0, 0) && existe("outra-estavel-parcial.apk"));
  fio_mudar(&corpoPreso, 0); assentar();
  // Em pedacos de 8 MB, sem buraco nem repeticao.
  CHECA(nPedidos == 3 && faixa(0, 0) && pedidos[0].ate == 8 * MB - 1 && faixa(1, 8 * MB) && faixa(2, 16 * MB) && pedidos[2].ate == arq[ARQ_A].n - 1 && !dormiu);
  CHECA(ver(0)->estado == OVE_PRONTO && existe("outra-estavel-2.0.8.apk") && !existe("outra-estavel-parcial.apk") && !instalacoes[0]);
  quadros(0);
  CHECA(instalacoes[0] == 1 && ver(0)->estado == OVE_PRONTO && botoesSao(0, OVB_INSTALAR, 0, 0));   // o instalador abriu, uma vez so
  // Voltou sem confirmar: o botao abre o instalador outra vez, sem baixar.
  passo(9000, 1, 0); quadros(0); CHECA(instalacoes[0] == 1);
  apertar(0, OVB_INSTALAR); CHECA(instalacoes[0] == 2 && nPedidos == 3);
  // Instalou: em dia, e o arquivo sai do disco. O hash e o do APK entregue: nem precisa ler o instalado.
  instalar(0, "2.0.8", ESTE, 5000, "/nao/existe"); passo(2100, 1, 0); assentar();
  CHECA(ver(0)->estado == OVE_PARADO && o.acao == OVA_ABRIR && !strcmp(o.instalada, "2.0.8") && !strcmp(ov[0].inst.hash, arq[ARQ_A].hash) && naPasta(0) == 0);
  CHECA(botoesSao(0, OVB_ABRIR, 0, 0));
  apertar(0, OVB_ABRIR); CHECA(aberturas[0] == 1 && !aberturas[1]);
  CHECA(listas[0] == 1 && !remocoes[0]);

  zerar("pos outra a mao");                // a assinatura e a mesma, e nao e o APK que saiu daqui
  cartao(0); apertar(0, OVB_INSTALAR); quadros(0); CHECA(instalacoes[0] == 1);
  instalar(0, "2.0.7", ESTE, 5, "/nao/existe"); passo(3000, 1, 0); assentar(); quadros(0);
  CHECA(ver(0)->estado == OVE_PRONTO && o.acao == OVA_ATUALIZAR && !strcmp(o.instalada, "2.0.7") && existe("outra-estavel-2.0.8.apk") && botoesSao(0, OVB_ATUALIZAR, OVB_ABRIR, 0));
  apertar(0, OVB_ATUALIZAR); CHECA(instalacoes[0] == 2 && nPedidos == 2);
  instalar(0, "2.0.8", ESTE, 6, "/nao/existe"); passo(3000, 1, 0); assentar(); CHECA(ver(0)->acao == OVA_ABRIR && naPasta(0) == 0);

  zerar("ja baixado");                    // o arquivo certo ja esta la: nenhum pedido
  { char c[700]; FILE *f; cartao(0); snprintf(c, sizeof c, "%s/atualizacao/outra-estavel-2.0.8.apk", pasta); f = fopen(c, "wb"); if (!f) exit(2);
    fwrite(arq[ARQ_D].p, 1, (size_t)arq[ARQ_D].n, f); fclose(f); }
  livre = 0; apertar(0, OVB_INSTALAR); CHECA(!nPedidos && ver(0)->estado == OVE_PRONTO);
}

static void permissao(void) {
  zerar("permissao");
  cartao(0); podeInstalar = 2;
  apertar(0, OVB_INSTALAR);
  CHECA(pedePermissao == 1 && ver(0)->estado == OVE_PERMISSAO && !nPedidos && botoesSao(0, OVB_INSTALAR, 0, 0));   // antes de baixar
  passo(5000, 1, 0); quadros(0); CHECA(ver(0)->estado == OVE_PERMISSAO);   // voltou sem permitir: o recado fica
  podeInstalar = 1; apertar(0, OVB_INSTALAR); CHECA(ver(0)->estado == OVE_PRONTO && nPedidos == pedacos(0));
  quadros(0); CHECA(instalacoes[0] == 1);
  // Tirou a permissao com o arquivo ja baixado: ele espera.
  instalaRet = 2; apertar(0, OVB_INSTALAR); CHECA(ver(0)->estado == OVE_PERMISSAO && existe("outra-estavel-2.0.8.apk"));
  instalaRet = 1; apertar(0, OVB_INSTALAR); CHECA(ver(0)->estado == OVE_PRONTO && nPedidos == pedacos(0) && instalacoes[0] == 3);
  zerar("o recado da permissao");
  cartao(0); podeInstalar = 2; apertar(0, OVB_INSTALAR); CHECA(ver(0)->estado == OVE_PERMISSAO);
  passo(16, 1, -1); passo(3000, 1, -1); CHECA(ver(0)->estado == OVE_PARADO);   // saiu do cartao e voltou: o recado ja foi lido
  // Nenhuma tela abriu (o aparelho nao tem, ou o perfil nao instala apps): dizer "permita" nao leva a lugar nenhum.
  zerar("sem tela de permissao");
  cartao(0); podeInstalar = 0; apertar(0, OVB_INSTALAR); CHECA(ver(0)->estado == OVE_FALHOU && !nPedidos && botoesSao(0, OVB_REPETIR, 0, 0));
  podeInstalar = 1; apertar(0, OVB_REPETIR); quadros(0); CHECA(ver(0)->estado == OVE_PRONTO && instalacoes[0] == 1);
  zerar("o instalador nao abriu");
  cartao(0); instalaRet = 0; apertar(0, OVB_INSTALAR); quadros(0);
  CHECA(ver(0)->estado == OVE_FALHOU && naPasta(0) == 0 && botoesSao(0, OVB_REPETIR, 0, 0));
  instalaRet = 1; apertar(0, OVB_REPETIR); quadros(0); CHECA(nPedidos == 2 * pedacos(0) && ver(0)->estado == OVE_PRONTO && instalacoes[0] == 2 && listas[0] == 2);
}

static void sairDoCartao(void) {
  zerar("saiu durante o download");
  cartao(0); corpoPreso = 1; outraver_apertar(0, OVB_INSTALAR); assentar();
  passo(16, 1, -1); fio_mudar(&corpoPreso, 0); assentar(); quadros(-1);
  CHECA(ver(0)->estado == OVE_PRONTO && !instalacoes[0]);
  outraver_cartao(0); quadros(0); CHECA(!instalacoes[0] && botoesSao(0, OVB_INSTALAR, 0, 0));    // reaberto, espera o botao
  apertar(0, OVB_INSTALAR); CHECA(instalacoes[0] == 1 && nPedidos == pedacos(0));
  zerar("saiu do app durante o download");
  cartao(0); corpoPreso = 1; outraver_apertar(0, OVB_INSTALAR); assentar(); fio_mudar(&corpoPreso, 0); assentar();
  passo(60000, 1, 0); quadros(0); CHECA(ver(0)->estado == OVE_PRONTO && !instalacoes[0]);
  zerar("outro cartao aberto");
  cartao(0); corpoPreso = 1; outraver_apertar(0, OVB_INSTALAR); assentar();
  outraver_cartao(1); passo(16, 1, 1); fio_mudar(&corpoPreso, 0); assentar(); quadros(1);
  CHECA(ver(0)->estado == OVE_PRONTO && !instalacoes[0]);
}

static void cancelar(void) {
  zerar("cancelar");
  cartao(0); corpoPreso = 1; outraver_apertar(0, OVB_INSTALAR); assentar();
  outraver_apertar(0, OVB_INSTALAR); outraver_apertar(0, OVB_REPETIR);       // nada disto vale agora
  outraver_apertar(0, OVB_CANCELAR); fio_mudar(&corpoPreso, 0); assentar(); quadros(0);
  CHECA(ver(0)->estado == OVE_PARADO && nPedidos == 1 && entregues < MB && naPasta(0) == 0 && !instalacoes[0] && botoesSao(0, OVB_INSTALAR, 0, 0));
  apertar(0, OVB_INSTALAR); quadros(0); CHECA(ver(0)->estado == OVE_PRONTO && nPedidos == 1 + pedacos(0) && instalacoes[0] == 1);
  outraver_apertar(0, OVB_CANCELAR); CHECA(ver(0)->estado == OVE_PRONTO);
  zerar("abrir o que ha durante o download");
  instalar(1, "2.0.8", CERTO1, 1, "/nao/existe"); cartao(1); corpoPreso = 1; outraver_apertar(1, OVB_ATUALIZAR); assentar();
  CHECA(botoesSao(1, OVB_CANCELAR, OVB_ABRIR, 0)); outraver_apertar(1, OVB_ABRIR); CHECA(aberturas[1] == 1 && ver(1)->estado == OVE_BAIXANDO);
  outraver_apertar(1, OVB_CANCELAR); fio_mudar(&corpoPreso, 0); assentar(); CHECA(ver(1)->estado == OVE_PARADO);
  zerar("cancelar com o servidor mudo");    // nenhum byte chega para o recebedor ver o cancelar
  { int k; cartao(0); PLANO({ MUDO, 0 }); outraver_apertar(0, OVB_INSTALAR);
    for (k = 0; k < 2000 && !nPedidos; k++) dormirMs(1);
    outraver_apertar(0, OVB_CANCELAR); assentar();
    CHECA(ver(0)->estado == OVE_PARADO && nPedidos == 1 && mudoMs < 2000 && botoesSao(0, OVB_INSTALAR, 0, 0) && naPasta(0) == 0); }
  zerar("cancelar o Tentar de novo com o GitHub mudo");   // antes do download o fio pede a lista outra vez
  { int antes; cartao(0); PLANO({ 0, 0 }, { 0, 0 }, { 0, 0 }); apertar(0, OVB_INSTALAR); quadros(0);
    CHECA(ver(0)->estado == OVE_FALHOU && botoesSao(0, OVB_REPETIR, 0, 0)); antes = nPedidos;
    listaPresa = 1; outraver_apertar(0, OVB_REPETIR); assentar(); CHECA(ver(0)->estado == OVE_BAIXANDO);
    outraver_apertar(0, OVB_CANCELAR); CHECA(ver(0)->estado == OVE_PARADO && botoesSao(0, OVB_INSTALAR, 0, 0));   // na hora
    fio_mudar(&listaPresa, 0); assentar(); quadros(0);
    CHECA(ver(0)->estado == OVE_PARADO && nPedidos == antes && !instalacoes[0]);
    // Cancelar e pedir de novo com a lista ainda a caminho: um download so.
    listaPresa = 1; passo(OV_VELHA_MS + 1000, 1, 0); outraver_cartao(0); passo(16, 1, 0);
    outraver_apertar(0, OVB_INSTALAR); outraver_apertar(0, OVB_CANCELAR); outraver_apertar(0, OVB_INSTALAR);
    CHECA(ver(0)->estado == OVE_BAIXANDO); fio_mudar(&listaPresa, 0); assentar(); quadros(0);
    CHECA(ver(0)->estado == OVE_PRONTO && nPedidos == antes + pedacos(0) && instalacoes[0] == 1); }
}

static void redeRuim(void) {
  zerar("cai no meio");
  pag[0].arquivo = ARQ_A; cartao(0); PLANO({ 206, 3 * MB }, { 206, 5 * MB }, { 206, 2 * MB }, { 206, 2 * MB }, { 206, 2 * MB }, { 206, 2 * MB });
  apertar(0, OVB_INSTALAR); quadros(0);
  CHECA(ver(0)->estado == OVE_PRONTO && instalacoes[0] == 1 && nPedidos == 7 && !dormiu);   // cada um andou: nenhuma espera, nenhum recomeco
  CHECA(faixa(1, 3 * MB) && faixa(2, 8 * MB) && faixa(3, 10 * MB) && faixa(6, 16 * MB));
  zerar("a pagina do 504 no meio");
  cartao(0); PLANO({ 206, 3 * MB }, { 504, 0 }, { 503, 0 });
  apertar(0, OVB_INSTALAR); quadros(0);
  CHECA(ver(0)->estado == OVE_PRONTO && instalacoes[0] == 1 && faixa(1, 3 * MB) && faixa(2, 3 * MB) && faixa(3, 3 * MB) && dormiu == 12000);
  zerar("o 504 no comeco");
  cartao(0); PLANO({ 504, 0 }); apertar(0, OVB_INSTALAR); quadros(0);
  CHECA(ver(0)->estado == OVE_PRONTO && instalacoes[0] == 1 && faixa(0, 0) && faixa(1, 0) && dormiu == 4000);
  zerar("nao vem nada");
  cartao(0); PLANO({ 0, 0 }, { 0, 0 }, { 0, 0 }, { 0, 0 }); apertar(0, OVB_INSTALAR); quadros(0);
  CHECA(ver(0)->estado == OVE_FALHOU && nPedidos == 3 && naPasta(0) == 0 && !instalacoes[0] && botoesSao(0, OVB_REPETIR, 0, 0));
  zerar("vem aos pinguinhos");             // menos de 1 MB tres vezes seguidas ainda anda; parado, nao
  cartao(0); PLANO({ 206, 600000 }, { 206, 600000 }, { 206, 600000 }, { 206, 600000 }); apertar(0, OVB_INSTALAR);
  CHECA(ver(0)->estado == OVE_PRONTO);
  zerar("quem ignora a faixa");            // 200 com o arquivo inteiro logo no primeiro pedido
  cartao(0); PLANO({ 200, -1 }); apertar(0, OVB_INSTALAR); quadros(0);
  CHECA(ver(0)->estado == OVE_PRONTO && nPedidos == 1 && instalacoes[0] == 1);
  zerar("quem ignora a faixa e cai");      // 200 a quem pediu o resto: comeca de novo, sem emendar errado
  cartao(0); PLANO({ 200, 3 * MB }, { 200, -1 }, { 200, -1 }); apertar(0, OVB_INSTALAR); quadros(0);
  CHECA(ver(0)->estado == OVE_PRONTO && nPedidos == 3 && faixa(1, 3 * MB) && faixa(2, 0) && instalacoes[0] == 1);
  zerar("quem ignora a faixa e sempre cai"); // nao anda para sempre
  cartao(0); { static Plano p[24]; int k; for (k = 0; k < 24; k++) p[k] = (Plano){ 200, 3 * MB }; planejar(p, 24); } apertar(0, OVB_INSTALAR);
  CHECA(ver(0)->estado == OVE_FALHOU && nPedidos <= 6 && naPasta(0) == 0);
}

static void arquivoErrado(void) {
  zerar("outro conteudo");
  cartao(1); servido[1] = ARQ_C + 1; apertar(1, OVB_INSTALAR); quadros(1);
  CHECA(ver(1)->estado == OVE_NAO_CONFERE && nPedidos == 2 && naPasta(0) == 0 && !instalacoes[1] && botoesSao(1, OVB_REPETIR, 0, 0));
  // Era a pagina que tinha trocado o arquivo: tentar de novo le a lista antes, e entao confere.
  servido[1] = 0; pag[1].arquivo = ARQ_C; pag[1].quando = "2026-12-05T10:00:00Z";
  apertar(1, OVB_REPETIR); quadros(1);
  CHECA(listas[1] == 2 && ver(1)->estado == OVE_PRONTO && instalacoes[1] == 1 && !strcmp(ov[1].arqHash, arq[ARQ_C].hash));
  zerar("outro app dentro do APK");
  apkPacote[0] = "space.nuvio.legacyplus"; cartao(0); apertar(0, OVB_INSTALAR); quadros(0);
  CHECA(ver(0)->estado == OVE_NAO_CONFERE && naPasta(0) == 0 && !instalacoes[0]);
  zerar("outra pessoa assinou");
  apkCert[0] = CERTO1; cartao(0); apertar(0, OVB_INSTALAR); quadros(0);
  CHECA(ver(0)->estado == OVE_NAO_CONFERE && naPasta(0) == 0 && !instalacoes[0]);
  zerar("sem assinatura");
  apkCert[1] = ""; cartao(1); apertar(1, OVB_INSTALAR); quadros(1); CHECA(ver(1)->estado == OVE_NAO_CONFERE && naPasta(0) == 0);
  // O recado some quando a pessoa sai e volta, ou reabre o cartao.
  outraver_cartao(1); CHECA(ver(1)->estado == OVE_PARADO);
}

static void espaco(void) {
  long long quer;
  zerar("sem espaco");
  quer = arq[ARQ_D].n * 3 + 16 * MB;
  cartao(0); livre = quer - 8192; apertar(0, OVB_INSTALAR); quadros(0);
  CHECA(ver(0)->estado == OVE_SEM_ESPACO && !nPedidos && naPasta(0) == 0 && o.faltaMb == (int)(quer >> 20) + 1 && botoesSao(0, OVB_REPETIR, 0, 0));
  livre = quer + 8192; apertar(0, OVB_REPETIR); quadros(0); CHECA(ver(0)->estado == OVE_PRONTO && instalacoes[0] == 1);
  zerar("a pasta nao grava");
  { char c[700]; cartao(0); snprintf(c, sizeof c, "%s/atualizacao/outra-estavel-parcial.apk", pasta); mkdir(c, 0755);
    snprintf(c + strlen(c), sizeof c - strlen(c), "/x"); mkdir(c, 0755);
    apertar(0, OVB_INSTALAR); quadros(0); CHECA(ver(0)->estado == OVE_FALHOU && !nPedidos && !instalacoes[0]); rmdir(c); }
}

// A pagina troca o arquivo e o cartao aberto a consulta de novo, uma hora depois.
static void outroArquivo(int i) {
  int k;
  pag[i].arquivo = ARQ_C; pag[i].quando = "2026-12-05T10:00:00Z"; listas[i] = 0;
  for (k = 0; k < 3700 && !listas[i]; k++) { passo(1000, 1, i); if (k > 3500) assentar(); }
  assentar(); CHECA(listas[i] == 1);
}
// Com a nova baixada e a antiga ainda por sair: ela so sai se a nova puder entrar.
static void nuncaSemNenhuma(void) {
  char c[700];
  FILE *f;
  int k, m;
#define ATE_REMOVER() do { instalar(1, "2.0.8-strictdebug", CERTO1, 1, "/nao/existe"); cartao(1); apertar(1, OVB_ATUALIZAR); quadros(1); CHECA(ver(1)->estado == OVE_REMOVER); } while (0)
  for (m = 0; m < 3; m++) {
    zerar(m == 0 ? "limparam o cache antes de a antiga sair" : m == 1 ? "o arquivo foi cortado" : "limparam o cache com o cartao aberto");
    ATE_REMOVER();
    snprintf(c, sizeof c, "%s/atualizacao/outra-prebuild-2.0.9.apk", pasta);
    CHECA(existe("outra-prebuild-2.0.9.apk"));
    if (m == 1) { if (!(f = fopen(c, "wb"))) exit(2); fputs("PK", f); fclose(f); } else remove(c);
    if (m == 2) { passo(2100, 1, 1); assentar(); CHECA(ver(1)->estado == OVE_PARADO); }   // o cartao ja nao diz "Baixado e conferido"
    apertar(1, OVB_REMOVER); quadros(1);
    CHECA(!remocoes[1] && !instalacoes[1] && ver(1)->estado == OVE_PARADO && o.tiraAntes && botoesSao(1, OVB_ATUALIZAR, OVB_ABRIR, 0));
    apertar(1, OVB_ATUALIZAR); quadros(1); CHECA(ver(1)->estado == OVE_REMOVER && nPedidos == 4 && existe("outra-prebuild-2.0.9.apk"));
    apertar(1, OVB_REMOVER); inst[1].tem = 0; passo(4000, 1, 1); assentar(); CHECA(remocoes[1] == 1 && instalacoes[1] == 1);
  }
  zerar("limparam o cache com o instalador por abrir");
  cartao(0); apertar(0, OVB_INSTALAR); quadros(0); CHECA(instalacoes[0] == 1);
  naPasta(1); passo(2100, 1, 0); assentar(); CHECA(ver(0)->estado == OVE_PARADO && botoesSao(0, OVB_INSTALAR, 0, 0));
  apertar(0, OVB_INSTALAR); quadros(0); CHECA(ver(0)->estado == OVE_PRONTO && nPedidos == 2 * pedacos(0) && instalacoes[0] == 2);

  // Tiraram a permissao de instalar depois do download. No Android 11 em diante conceder fecha o
  // app, e o arquivo sai no arranque: a antiga tem de continuar aqui.
  zerar("sem permissao na hora de remover");
  ATE_REMOVER(); podeInstalar = 2; apertar(1, OVB_REMOVER); CHECA(!remocoes[1] && ver(1)->estado == OVE_PERMISSAO);
  passo(4000, 1, 1); assentar(); CHECA(ver(1)->estado == OVE_REMOVER);
  podeInstalar = 0; apertar(1, OVB_REMOVER); CHECA(!remocoes[1] && ver(1)->estado == OVE_FALHOU && botoesSao(1, OVB_REPETIR, OVB_ABRIR, 0));
  podeInstalar = 1; apertar(1, OVB_REPETIR); CHECA(ver(1)->estado == OVE_REMOVER && nPedidos == 2);
  apertar(1, OVB_REMOVER); inst[1].tem = 0; passo(4000, 1, 1); assentar(); CHECA(remocoes[1] == 1 && instalacoes[1] == 1);

  // A lista chega com a tela de remover aberta, e a pagina ja tem outro arquivo: entra o que
  // esta aqui, conferido. (0) antes de a pessoa voltar; (1) depois; (2) a pagina ficou sem APK.
  for (m = 0; m < 3; m++) {
    zerar(m == 0 ? "a pagina mudou com a tela de remover aberta" : m == 1 ? "a lista chega depois de a antiga sair" : "a pagina ficou vazia com a tela de remover aberta");
    ATE_REMOVER();
    entrega[1].arquivo = ARQ_B + 1; strcpy(entrega[1].versao, "2.0.9");
    for (k = 0; k < 400; k++) passo(1000, 1, -1);
    fio_mudar(&listaPresa, 1); outraver_cartao(1); passo(16, 1, 1);
    if (m == 2) pag[1].modo = PAG_VAZIA; else { pag[1].arquivo = ARQ_C; pag[1].quando = "2026-12-05T10:00:00Z"; }
    outraver_apertar(1, OVB_REMOVER); CHECA(remocoes[1] == 1 && ver(1)->lista == OVC_PROCURANDO);
    if (m != 1) { fio_mudar(&listaPresa, 0); assentar(); CHECA(ver(1)->estado == OVE_REMOVER); }
    inst[1].tem = 0; passo(4000, 1, 1);
    if (m == 1) { CHECA(ver(1)->estado == OVE_PRONTO); fio_mudar(&listaPresa, 0); }
    assentar(); quadros(1);
    CHECA(ver(1)->estado == OVE_PRONTO && instalacoes[1] == 1 && nPedidos == 2);
    // Fechou o instalador sem confirmar: o botao o abre de novo, com o mesmo arquivo.
    passo(4000, 1, 1); assentar(); CHECA(botoesSao(1, OVB_INSTALAR, 0, 0)); apertar(1, OVB_INSTALAR); CHECA(instalacoes[1] == 2 && nPedidos == 2);
    instalar(1, "2.0.9-strictdebug", CERTO2, 9, "/nao/existe"); passo(4000, 1, 1); assentar(); CHECA(naPasta(0) == 0 && ver(1)->estado == OVE_PARADO);
    CHECA(ver(1)->acao == (m == 2 ? OVA_ABRIR : OVA_ATUALIZAR));                // e a da pagina segue a oferta
  }
  // Disse nao na tela do Android, ou saiu do cartao: vale a regra de sempre, a antiga nao sai para entrar uma ja trocada.
  for (m = 0; m < 2; m++) {
    zerar(m ? "a pagina mudou e a pessoa fechou o cartao" : "a pagina mudou e a pessoa nao removeu");
    ATE_REMOVER();
    for (k = 0; k < 400; k++) passo(1000, 1, -1);
    fio_mudar(&listaPresa, 1); outraver_cartao(1); passo(16, 1, 1);
    pag[1].arquivo = ARQ_C; pag[1].quando = "2026-12-05T10:00:00Z";
    outraver_apertar(1, OVB_REMOVER); fio_mudar(&listaPresa, 0); assentar(); CHECA(ver(1)->estado == OVE_REMOVER);
    if (m) { passo(16, 1, -1); outraver_cartao(1); passo(16, 1, 1); } else passo(4000, 1, 1);
    assentar(); CHECA(ver(1)->estado == OVE_PARADO && botoesSao(1, OVB_ATUALIZAR, OVB_ABRIR, 0) && !instalacoes[1]);
    apertar(1, OVB_ATUALIZAR); quadros(1); CHECA(ver(1)->estado == OVE_REMOVER && !strcmp(ov[1].arqHash, arq[ARQ_C].hash));
  }
  // Depois que a remocao acabou, de um jeito ou de outro, a regra de sempre volta a valer.
  zerar("o instalador abriu e a pagina mudou");
  ATE_REMOVER(); apertar(1, OVB_REMOVER); inst[1].tem = 0; passo(4000, 1, 1); assentar(); CHECA(instalacoes[1] == 1);
  outroArquivo(1); CHECA(ver(1)->estado == OVE_PARADO);
  zerar("a tela de remover nao abriu e a pagina mudou");
  ATE_REMOVER(); removeRet = 0; apertar(1, OVB_REMOVER); apertar(1, OVB_REPETIR); CHECA(ver(1)->estado == OVE_REMOVER);
  outroArquivo(1); CHECA(ver(1)->estado == OVE_PARADO);
  zerar("o arquivo sumiu com a tela de remover aberta, e baixou de novo");
  ATE_REMOVER(); apertar(1, OVB_REMOVER); naPasta(1); apertar(1, OVB_ABRIR); CHECA(ver(1)->estado == OVE_PARADO);
  apertar(1, OVB_ATUALIZAR); quadros(1); CHECA(ver(1)->estado == OVE_REMOVER);
  outroArquivo(1); CHECA(ver(1)->estado == OVE_PARADO);
}

static void trocarDeAssinatura(void) {
  zerar("a antiga sai primeiro");
  instalar(1, "2.0.8-strictdebug", CERTO1, 1, "/nao/existe"); cartao(1);
  CHECA(ver(1)->acao == OVA_ATUALIZAR && o.tiraAntes && !strcmp(o.instalada, "2.0.8") && botoesSao(1, OVB_ATUALIZAR, OVB_ABRIR, 0));
  apertar(1, OVB_ATUALIZAR); quadros(1);
  CHECA(ver(1)->estado == OVE_REMOVER && o.tiraAntes && !instalacoes[1] && !remocoes[1] && botoesSao(1, OVB_REMOVER, OVB_ABRIR, 0));
  apertar(1, OVB_REMOVER); CHECA(remocoes[1] == 1 && !remocoes[0]);
  passo(4000, 1, 1); quadros(1); CHECA(ver(1)->estado == OVE_REMOVER && !instalacoes[1]);   // disse nao na tela do Android
  apertar(1, OVB_REMOVER); inst[1].tem = 0; passo(4000, 1, 1); assentar();
  CHECA(remocoes[1] == 2 && instalacoes[1] == 1 && ver(1)->estado == OVE_PRONTO && botoesSao(1, OVB_INSTALAR, 0, 0));   // saiu: o instalador abre
  instalar(1, "2.0.9-strictdebug", CERTO2, 9, "/nao/existe"); passo(4000, 1, 1); assentar();
  CHECA(ver(1)->estado == OVE_PARADO && o.acao == OVA_ABRIR && !o.tiraAntes && naPasta(0) == 0 && nPedidos == 2);

  zerar("removeu e foi embora");
  instalar(1, "2.0.8-strictdebug", CERTO1, 1, "/nao/existe"); cartao(1); apertar(1, OVB_ATUALIZAR); quadros(1); apertar(1, OVB_REMOVER);
  inst[1].tem = 0; passo(16, 1, -1); passo(4000, 1, -1); assentar(); CHECA(ver(1)->estado == OVE_PRONTO && !instalacoes[1]);
  outraver_cartao(1); quadros(1); CHECA(!instalacoes[1]); apertar(1, OVB_INSTALAR); CHECA(instalacoes[1] == 1);

  zerar("a tela de remover nao abriu");
  instalar(1, "2.0.8-strictdebug", CERTO1, 1, "/nao/existe"); cartao(1); apertar(1, OVB_ATUALIZAR); quadros(1);
  removeRet = 0; apertar(1, OVB_REMOVER); CHECA(ver(1)->estado == OVE_FALHOU);
  removeRet = 1; apertar(1, OVB_REPETIR); CHECA(ver(1)->estado == OVE_REMOVER && nPedidos == 2);   // o arquivo ja esta ai
  removeRet = 0; apertar(1, OVB_REMOVER); outraver_cartao(1);                                       // aberto de novo, diz que a antiga sai
  CHECA(ver(1)->estado == OVE_PARADO && o.tiraAntes && botoesSao(1, OVB_ATUALIZAR, OVB_ABRIR, 0));

  zerar("o original com outra assinatura"); // a compilacao de alguem com o mesmo pacote
  instalar(0, "2.0.7", CERTO1, 1, "/nao/existe"); cartao(0); CHECA(ver(0)->tiraAntes);
  apertar(0, OVB_ATUALIZAR); quadros(0); CHECA(ver(0)->estado == OVE_REMOVER && !instalacoes[0]);
  zerar("o original por cima");
  instalar(0, "2.0.7", ESTE, 1, "/nao/existe"); cartao(0); CHECA(ver(0)->acao == OVA_ATUALIZAR && !o.tiraAntes);
  apertar(0, OVB_ATUALIZAR); quadros(0); CHECA(ver(0)->estado == OVE_PRONTO && instalacoes[0] == 1 && !remocoes[0] && botoesSao(0, OVB_ATUALIZAR, OVB_ABRIR, 0));
  passo(3000, 1, 0); CHECA(ver(0)->estado == OVE_PRONTO && existe("outra-estavel-2.0.8.apk"));   // ainda a antiga
  instalar(0, "2.0.8", ESTE, 2, "/nao/existe"); passo(3000, 1, 0); CHECA(ver(0)->estado == OVE_PARADO && o.acao == OVA_ABRIR && naPasta(0) == 0);
  // Alguem trocou o app por fora, com o APK ja baixado: volta a pedir a remocao.
  zerar("mudou por fora");
  cartao(1); apertar(1, OVB_INSTALAR); quadros(1); CHECA(instalacoes[1] == 1);
  instalar(1, "2.0.7-strictdebug", CERTO1, 1, "/nao/existe"); passo(3000, 1, 1); assentar(); CHECA(ver(1)->estado == OVE_REMOVER && instalacoes[1] == 1);
}

// Os betas do Legacy+ ate a 2.0.9.38 saiam com o ID de app do prebuild, e ficaram na TV de
// quem passou para o Legacy+: a linha do Namer dizia "Em dia (2.0.9.37)".
static void betaAntigoDoLegacy(void) {
  zerar("beta antigo do Legacy+");
  instalar(1, "2.0.9.37-strictdebug", CERTO1, 1, "/nao/existe"); cartao(1);
  CHECA(ver(1)->acao == OVA_TROCAR && o.tiraAntes && !strcmp(o.instalada, "2.0.9.37") && !strcmp(o.nova, "2.0.9") && botoesSao(1, OVB_INSTALAR, OVB_ABRIR, 0));
  podeInstalar = 2; apertar(1, OVB_INSTALAR); CHECA(ver(1)->estado == OVE_PERMISSAO && !nPedidos && botoesSao(1, OVB_INSTALAR, OVB_ABRIR, 0));
  podeInstalar = 1; apertar(1, OVB_INSTALAR); quadros(1);
  CHECA(ver(1)->estado == OVE_REMOVER && !instalacoes[1] && !remocoes[1] && botoesSao(1, OVB_REMOVER, OVB_ABRIR, 0));
  apertar(1, OVB_ABRIR); CHECA(aberturas[1] == 1);
  apertar(1, OVB_REMOVER); inst[1].tem = 0; passo(4000, 1, 1); assentar();
  CHECA(remocoes[1] == 1 && instalacoes[1] == 1 && ver(1)->estado == OVE_PRONTO && o.acao == OVA_INSTALAR && botoesSao(1, OVB_INSTALAR, 0, 0));
  instalar(1, "2.0.9-strictdebug", CERTO2, 9, "/nao/existe"); passo(4000, 1, 1); assentar();
  CHECA(ver(1)->estado == OVE_PARADO && o.acao == OVA_ABRIR && !o.tiraAntes && !strcmp(o.instalada, "2.0.9") && naPasta(0) == 0);

  // O Android nao volta a um numero menor, nem com a mesma assinatura.
  zerar("beta antigo com a assinatura do APK");
  instalar(1, "2.0.9.32-strictdebug", CERTO2, 1, "/nao/existe"); cartao(1); CHECA(ver(1)->tiraAntes);
  apertar(1, OVB_INSTALAR); quadros(1); CHECA(ver(1)->estado == OVE_REMOVER && !instalacoes[1]);
  passo(4000, 1, 1); assentar(); CHECA(ver(1)->estado == OVE_REMOVER);                      // disse nao na tela do Android
  removeRet = 0; apertar(1, OVB_REMOVER); outraver_cartao(1); CHECA(ver(1)->estado == OVE_PARADO && o.tiraAntes);
  apertar(1, OVB_INSTALAR); quadros(1); CHECA(ver(1)->estado == OVE_REMOVER && !instalacoes[1] && nPedidos == 2);
  zerar("beta antigo posto com o APK ja baixado");
  cartao(1); apertar(1, OVB_INSTALAR); quadros(1); CHECA(instalacoes[1] == 1);
  instalar(1, "2.0.9.32-strictdebug", CERTO2, 1, "/nao/existe"); passo(3000, 1, 1); assentar();
  CHECA(ver(1)->estado == OVE_REMOVER && instalacoes[1] == 1);
}

static void mesmoNumero(void) {
  char c[700];
  FILE *f;
  int k, n;
  snprintf(c, sizeof c, "%s/base.apk", pasta);
  if (!(f = fopen(c, "wb"))) exit(2);
  fwrite(arq[ARQ_B].p, 1, (size_t)arq[ARQ_B].n, f); fclose(f);
  zerar("o mesmo arquivo da pagina");
  instalar(1, "2.0.9-strictdebug", CERTO2, 1, c); passo(16, 1, -1);
  // Enquanto o fio ainda le o arquivo, a linha nao anuncia o que nao sabe.
  CHECA(ver(1)->acao == OVA_ABRIR); assentar(); quadros(-1);
  CHECA(ver(1)->acao == OVA_ABRIR && !o.outraBuild && !strcmp(ov[1].inst.hash, arq[ARQ_B].hash));
  zerar("o arquivo mudou, o numero nao");
  instalar(1, "2.0.9-strictdebug", CERTO2, 1, c); pag[1].arquivo = ARQ_C; passo(16, 1, -1); assentar();
  CHECA(ver(1)->acao == OVA_ATUALIZAR && o.outraBuild); cartao(1);     // a linha ja nasce certa
  CHECA(ver(1)->acao == OVA_ATUALIZAR && o.outraBuild && o.tiraAntes && botoesSao(1, OVB_ATUALIZAR, OVB_ABRIR, 0));
  apertar(1, OVB_ATUALIZAR); quadros(1); CHECA(ver(1)->estado == OVE_PRONTO && instalacoes[1] == 1);   // aqui a assinatura calhou de ser a mesma
  passo(3000, 1, 1); assentar(); CHECA(ver(1)->estado == OVE_PRONTO && existe("outra-prebuild-2.0.9.apk"));   // a pessoa ainda nao confirmou
  instalar(1, "2.0.9-strictdebug", CERTO2, 2, "/nao/existe"); passo(3000, 1, 1); assentar(); quadros(1);
  CHECA(ver(1)->acao == OVA_ABRIR && !o.outraBuild);
  zerar("o instalado nao se deixa ler");
  instalar(1, "2.0.9-strictdebug", CERTO2, 1, "/nao/existe"); quadros(-1); n = fiosNascidos;
  for (k = 0; k < 10; k++) { passo(2500, 1, -1); assentar(); }
  CHECA(fiosNascidos == n && ver(1)->acao == OVA_ABRIR);             // uma vez basta
  // Instalado com a pagina aberta, com a lista ja lida: o hash vem por conta propria.
  zerar("instalado depois da lista");
  quadros(-1); pag[1].arquivo = ARQ_B; instalar(1, "2.0.9-strictdebug", CERTO2, 1, c); passo(2100, 1, -1); assentar();
  CHECA(!strcmp(ov[1].inst.hash, arq[ARQ_B].hash) && listas[1] == 1 && ver(1)->acao == OVA_ABRIR);
  remove(c);
}

static void aPaginaMudou(void) {
  int k;
  zerar("versao nova com a antiga ja baixada");
  cartao(0); corpoPreso = 1; outraver_apertar(0, OVB_INSTALAR); assentar(); passo(16, 1, -1); fio_mudar(&corpoPreso, 0); assentar(); quadros(-1);
  CHECA(existe("outra-estavel-2.0.8.apk") && !instalacoes[0]);
  strcpy(pag[0].versao, "2.0.10"); pag[0].arquivo = ARQ_C;
  for (k = 0; k < 400; k++) passo(1000, 1, -1);
  outraver_cartao(0); quadros(0); CHECA(!strcmp(ver(0)->nova, "2.0.10"));
  nPedidos = 0; apertar(0, OVB_INSTALAR); quadros(0);
  CHECA(nPedidos == 2 && instalacoes[0] == 1 && existe("outra-estavel-2.0.10.apk") && !existe("outra-estavel-2.0.8.apk") && naPasta(0) == 1);
  // Mudou de novo, e o OK vem com outra consulta a caminho: ela nao tira do download o que ele ja comecou.
  strcpy(pag[0].versao, "2.0.11"); pag[0].arquivo = ARQ_D;
  for (k = 0; k < 400; k++) passo(1000, 1, -1);
  outraver_cartao(0); quadros(0); CHECA(ver(0)->estado == OVE_PARADO && !strcmp(o.nova, "2.0.11"));
  for (k = 0; k < 400; k++) passo(1000, 1, -1);
  fio_mudar(&listaPresa, 1); outraver_cartao(0); passo(16, 1, 0); outraver_apertar(0, OVB_INSTALAR); fio_mudar(&listaPresa, 0); assentar(); quadros(0);
  CHECA(ver(0)->estado == OVE_PRONTO && instalacoes[0] == 2);
  // Baixada, e a antiga ainda por sair: ela nao sai para entrar um arquivo que a pagina ja trocou.
  zerar("o arquivo mudou antes de a antiga sair");
  instalar(1, "2.0.8-strictdebug", CERTO1, 1, "/nao/existe"); cartao(1); apertar(1, OVB_ATUALIZAR); quadros(1); CHECA(ver(1)->estado == OVE_REMOVER);
  pag[1].modo = PAG_FORA; for (k = 0; k < 400; k++) passo(1000, 1, -1);
  outraver_cartao(1); quadros(1); CHECA(listas[1] == 2 && ver(1)->estado == OVE_REMOVER);       // sem resposta, vale o que se sabe
  pag[1].modo = PAG_OK; pag[1].arquivo = ARQ_C; pag[1].quando = "2026-12-05T10:00:00Z";
  outraver_cartao(1); quadros(1); CHECA(ver(1)->estado == OVE_PARADO && o.tiraAntes && !remocoes[1] && botoesSao(1, OVB_ATUALIZAR, OVB_ABRIR, 0));
  apertar(1, OVB_ATUALIZAR); quadros(1); CHECA(ver(1)->estado == OVE_REMOVER && !strcmp(ov[1].arqHash, arq[ARQ_C].hash) && naPasta(0) == 1);
  zerar("o arquivo mudou, e a assinatura da vez calhava");
  instalar(1, "2.0.8-strictdebug", CERTO2, 1, "/nao/existe"); cartao(1); apertar(1, OVB_ATUALIZAR); quadros(1); CHECA(ver(1)->estado == OVE_PRONTO && instalacoes[1] == 1 && !o.tiraAntes);
  passo(16, 1, -1); pag[1].arquivo = ARQ_C; for (k = 0; k < 400; k++) passo(1000, 1, -1);
  outraver_cartao(1); quadros(1); CHECA(ver(1)->estado == OVE_PARADO && o.tiraAntes && instalacoes[1] == 1);   // a do novo ainda nao se sabe
  zerar("versao nova no meio do caminho");  // o endereco antigo da 404; tentar de novo acha o novo
  cartao(0); strcpy(pag[0].versao, "2.0.10"); apertar(0, OVB_INSTALAR); CHECA(ver(0)->estado == OVE_FALHOU && nPedidos == OV_TENTATIVAS);
  apertar(0, OVB_REPETIR); quadros(0); CHECA(ver(0)->estado == OVE_PRONTO && instalacoes[0] == 1 && existe("outra-estavel-2.0.10.apk"));
  // A versao nova saiu da pagina: o que sobrou nela e a instalada, ou mais velha. Nada a baixar, e a instalada nao sai.
  for (k = 0; k < 3; k++) {
    zerar(k == 0 ? "a nova saiu da pagina, ficou a mesma" : k == 1 ? "a nova saiu da pagina, ficou uma mais velha" : "a nova saiu da pagina, que ficou vazia");
    instalar(1, "2.0.9-strictdebug", CERTO1, 1, "/nao/existe"); strcpy(pag[1].versao, "2.0.10"); cartao(1); CHECA(ver(1)->acao == OVA_ATUALIZAR);
    if (k == 2) pag[1].modo = PAG_VAZIA; else strcpy(pag[1].versao, k ? "2.0.8" : "2.0.9");
    if (k < 2) { apertar(1, OVB_ATUALIZAR); CHECA(ver(1)->estado == OVE_FALHOU && nPedidos == OV_TENTATIVAS); }
    else { PLANO({ 404, 0 }, { 404, 0 }, { 404, 0 }); apertar(1, OVB_ATUALIZAR); CHECA(ver(1)->estado == OVE_FALHOU); }
    nPedidos = 0; apertar(1, OVB_REPETIR); quadros(1);
    CHECA(!nPedidos && ver(1)->estado == OVE_PARADO && o.acao == OVA_ABRIR && !o.tiraAntes && !remocoes[1] && !instalacoes[1] && botoesSao(1, OVB_ABRIR, 0, 0));
  }
}

static void asDuasAoMesmoTempo(void) {
  zerar("as duas");
  cartao(0); corpoPreso = 1; outraver_apertar(0, OVB_INSTALAR); outraver_cartao(1); passo(16, 1, 1); outraver_apertar(1, OVB_INSTALAR); assentar();
  CHECA(ver(0)->estado == OVE_BAIXANDO && ver(1)->estado == OVE_BAIXANDO);
  fio_mudar(&corpoPreso, 0); assentar(); quadros(1);
  CHECA(ver(0)->estado == OVE_PRONTO && ver(1)->estado == OVE_PRONTO && !instalacoes[0] && instalacoes[1] == 1 && naPasta(0) == 2);
  zerar("sem fio");
  semFio = 1; quadros(-1); CHECA(ver(0)->lista == OVC_SEM_RESPOSTA && !listas[0]);
  semFio = 0; cartao(0); semFio = 1; apertar(0, OVB_INSTALAR); CHECA(ver(0)->estado == OVE_FALHOU && !nPedidos);
  semFio = 0; apertar(0, OVB_REPETIR); quadros(0); CHECA(instalacoes[0] == 1);
  // Fora do lugar, nada acontece.
  outraver_apertar(OV_N, OVB_INSTALAR); outraver_apertar(-1, OVB_ABRIR); outraver_cartao(OV_N); outraver_info(OV_N, &o); CHECA(!o.nova[0] && !outraver_log(-1));
}

int main(int argc, char **argv) {
  int i;
  char dir[400];
  if (argc < 2) return 2;
  snprintf(pasta, sizeof pasta, "%s", argv[1]);
  snprintf(dir, sizeof dir, "%s/atualizacao", pasta);
  mkdir(dir, 0755);
  relogio = 0xFFFFFFFFu - 300000u;       // o relogio da a volta no meio dos casos
  for (i = 0; i < ARQ_N; i++) {
    unsigned char h[CC_SHA_N];
    unsigned s = 77u + (unsigned)i;
    long long k;
    arq[i].n = i == ARQ_A ? 17 * MB + 5 : 8 * MB + 9;
    if (!(arq[i].p = malloc((size_t)arq[i].n))) return 2;
    for (k = 0; k < arq[i].n; k++) { s = s * 1103515245u + 12345u; arq[i].p[k] = (unsigned char)(s >> 16); }
    cc_sha256(arq[i].p, (size_t)arq[i].n, h); cc_hex(h, CC_SHA_N, arq[i].hash);
  }
  soComALinhaNaTela();
  aListaQueNaoVem();
  instalarDoZero();
  permissao();
  sairDoCartao();
  cancelar();
  redeRuim();
  arquivoErrado();
  espaco();
  nuncaSemNenhuma();
  trocarDeAssinatura();
  betaAntigoDoLegacy();
  mesmoNumero();
  aPaginaMudou();
  asDuasAoMesmoTempo();
  zerar("fim");
  if (falhas) { printf("outraver: %d falha(s)\n", falhas); return 1; }
  printf("outraver ok\n");
  return 0;
}
