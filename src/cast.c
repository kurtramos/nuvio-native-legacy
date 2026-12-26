// Ver cast.h. O protocolo (rotas, campos, pareamento) esta em castproto.h e
// em docs/KURT-FORK.md, "Send to TV (step 4)".
#include "cast.h"
#include <string.h>

#ifndef NV_ANDROID
int  cast_disponivel(void) { return 0; }
void cast_iniciar(void) {}
void cast_passo(void) {}
void cast_fundo(int f) { (void)f; }
void cast_encerrar(void) {}
const char *cast_meu_nome(void) { return ""; }
void cast_nome_definir(const char *n) { (void)n; }
const char *cast_meu_nome_sistema(void) { return ""; }
int  cast_recebendo(void) { return 0; }
int  cast_porta(void) { return 0; }
const char *cast_meu_ip(void) { return ""; }
int  cast_pares(CpPar *o, int m) { (void)o; (void)m; return 0; }
int  cast_par_remover(const char *id, char p) { (void)id; (void)p; return 0; }
int  cast_tv_pergunta(CastPergunta *o) { if (o) memset(o, 0, sizeof *o); return 0; }
void cast_tv_responder(int d) { (void)d; }
int  cast_tv_pedido(CastPedido *o) { (void)o; return 0; }
void cast_tv_publicar(const CastEstado *e) { (void)e; }
void cast_tv_publicar_faixas(const CastFaixas *f) { (void)f; }
int  cast_tv_comando(CastCmd *o) { (void)o; return 0; }
int  cast_tv_sessao(char *d, size_t n) { if (d && n) d[0] = 0; return 0; }
void cast_tv_sessao_fim(void) {}
void cast_tv_esquecer(void) {}
void cast_tv_campo(int campo) { (void)campo; }
int  cast_tv_texto(char *d, size_t n) { (void)d; (void)n; return 0; }
int  cast_digitar_abrir(const char *id) { (void)id; return 0; }
void cast_digitar_texto(const char *t) { (void)t; }
int  cast_digitar_campo(void) { return -1; }
void cast_digitar_fechar(void) {}
void cast_descobrir(int l) { (void)l; }
int  cast_procurando(void) { return 0; }
int  cast_sondar_ip(const char *h) { (void)h; return 0; }
int  cast_tvs(CastTv *o, int m) { (void)o; (void)m; return 0; }
void cast_enviar(const char *t, const CastPedido *p) { (void)t; (void)p; }
int  cast_envio(CastEnvio *o) { if (o) memset(o, 0, sizeof *o); return 0; }
void cast_envio_cancelar(void) {}
int  cast_remoto_ativo(void) { return 0; }
int  cast_remoto_estado(CastEstado *o, char *t, size_t n) { (void)o; if (t && n) t[0] = 0; return 0; }
void cast_remoto_cmd(int c, int i, double s) { (void)c; (void)i; (void)s; }
void cast_remoto_pedir_faixas(void) {}
int  cast_remoto_faixas(CastFaixas *o) { (void)o; return 0; }
int  cast_remoto_trouxe(double *p, CastPedido *q) { (void)p; (void)q; return 0; }
void cast_remoto_encerrar(void) {}
#else

#include "ajustes.h"
#include "dados.h"
#include "resolucao.h"
#include <SDL2/SDL.h>
#include <jni.h>
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>

#define ARQ_ID     "transmissao-id.txt"
#define ARQ_PARES  "transmissao-pares.txt"
#define CAB_MAX    4096
#define CORPO_MAX  8192
#define PRAZO_MS   3000           // um pedido inteiro, nos dois lados
#define PERGUNTA_S 60             // o cartao da TV espera isto
#define BLOQUEIO_S 300            // "Recusar" segura o celular por 5 min
#define SESSAO_S   (6 * 3600)     // "So desta vez" vale no maximo isto
#define UDP_PERGUNTA "NVLEGACY1?"

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

int cast_disponivel(void) { return 1; }

// --- Kotlin (NuvioActivity.transmissao) ----------------------------------------------
static char *kotlin(const char *acao, const char *arg) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = env ? (jobject)SDL_AndroidGetActivity() : NULL;
  jclass cls = NULL;
  jmethodID m = NULL;
  jbyteArray jr = NULL;
  char *r = NULL;
  if (!env || !act) return NULL;
  cls = (*env)->GetObjectClass(env, act);
  if (cls) m = (*env)->GetMethodID(env, cls, "transmissao", "(Ljava/lang/String;Ljava/lang/String;)[B");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); m = NULL; }
  if (m) {
    jstring ja = (*env)->NewStringUTF(env, acao);
    jstring jb = (*env)->NewStringUTF(env, arg ? arg : "");
    if (ja && jb && !(*env)->ExceptionCheck(env))
      jr = (jbyteArray)(*env)->CallObjectMethod(env, act, m, ja, jb);
    if (ja) (*env)->DeleteLocalRef(env, ja);
    if (jb) (*env)->DeleteLocalRef(env, jb);
  }
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); jr = NULL; }
  if (jr) {
    jsize k = (*env)->GetArrayLength(env, jr);
    r = (char *)malloc((size_t)k + 1);
    if (r) { (*env)->GetByteArrayRegion(env, jr, 0, k, (jbyte *)r); r[k] = 0; }
    (*env)->DeleteLocalRef(env, jr);
  }
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return r;
}

// --- apoio ------------------------------------------------------------------------------
static long long agoraS(void) { return (long long)time(NULL); }
static long long agoraMs(void) {
  struct timeval tv;
  gettimeofday(&tv, NULL);
  return (long long)tv.tv_sec * 1000LL + tv.tv_usec / 1000;
}
static int aleatorio(unsigned char *p, size_t n) {
  int f = open("/dev/urandom", O_RDONLY);
  size_t k = 0;
  if (f < 0) return 0;
  while (k < n) {
    ssize_t r = read(f, p + k, n - k);
    if (r <= 0) { close(f); return 0; }
    k += (size_t)r;
  }
  close(f);
  return 1;
}

// JSON de saida: objeto plano montado aos pedacos.
typedef struct { char *b; size_t n, k; int primeiro; } Jb;
static void jbIni(Jb *j, char *b, size_t n) { j->b = b; j->n = n; j->k = 0; j->primeiro = 1; if (n > 1) { b[0] = '{'; b[1] = 0; j->k = 1; } }
static void jbBruto(Jb *j, const char *s) {
  size_t m = strlen(s);
  if (j->k + m + 2 >= j->n) return;
  memcpy(j->b + j->k, s, m); j->k += m; j->b[j->k] = 0;
}
static void jbChave(Jb *j, const char *c) {
  char t[48];
  snprintf(t, sizeof t, "%s\"%s\":", j->primeiro ? "" : ",", c);
  j->primeiro = 0;
  jbBruto(j, t);
}
static void jbTxt(Jb *j, const char *c, const char *v) {
  jbChave(j, c);
  jbBruto(j, "\"");
  if (j->k + 4 < j->n) cp_json_esc(j->b, j->n - 2, &j->k, v ? v : "");
  jbBruto(j, "\"");
}
static void jbNum(Jb *j, const char *c, double v) {
  char t[48];
  jbChave(j, c);
  if (v == (long long)v) snprintf(t, sizeof t, "%lld", (long long)v); else snprintf(t, sizeof t, "%.3f", v);
  jbBruto(j, t);
}
static void jbLista(Jb *j, const char *c, char (*itens)[72], int n) {
  int i;
  jbChave(j, c);
  jbBruto(j, "[");
  for (i = 0; i < n; i++) {
    if (i) jbBruto(j, ",");
    jbBruto(j, "\"");
    if (j->k + 4 < j->n) cp_json_esc(j->b, j->n - 2, &j->k, itens[i]);
    jbBruto(j, "\"");
  }
  jbBruto(j, "]");
}
static void jbFim(Jb *j) { if (j->k + 1 < j->n) { j->b[j->k++] = '}'; j->b[j->k] = 0; } }

// --- este aparelho ------------------------------------------------------------------------
static char meuId[CP_ID_N], meuNomeAjuste[CP_NOME_N], meuNomeSis[CP_NOME_N], meuModelo[CP_NOME_N];
static int iniciado;
static CpPar pares[CP_PARES_MAX];
static int nPares, paresSujos, idSujo;

const char *cast_meu_nome_sistema(void) { return meuNomeSis[0] ? meuNomeSis : "Android"; }
const char *cast_meu_nome(void) { return meuNomeAjuste[0] ? meuNomeAjuste : cast_meu_nome_sistema(); }
void cast_nome_definir(const char *nome) {
  pthread_mutex_lock(&trava);
  cp_nome_limpo(nome, meuNomeAjuste, sizeof meuNomeAjuste);
  idSujo = 1;
  pthread_mutex_unlock(&trava);
}

static void gravarId(void) {
  char t[200];
  snprintf(t, sizeof t, "id %s\nnome %s\n", meuId, meuNomeAjuste);
  dados_gravar(ARQ_ID, t);
}
static void lerId(void) {
  char *t = dados_ler(ARQ_ID), *l;
  meuId[0] = meuNomeAjuste[0] = 0;
  for (l = t; l && *l;) {
    char *f = strchr(l, '\n');
    if (f) *f = 0;
    if (!strncmp(l, "id ", 3) && strlen(l + 3) == 32) snprintf(meuId, sizeof meuId, "%s", l + 3);
    else if (!strncmp(l, "nome ", 5)) cp_nome_limpo(l + 5, meuNomeAjuste, sizeof meuNomeAjuste);
    l = f ? f + 1 : NULL;
  }
  free(t);
  if (!meuId[0]) {
    unsigned char b[16];
    if (!aleatorio(b, sizeof b)) { unsigned long long x = (unsigned long long)agoraMs() * 2654435761ULL; memcpy(b, &x, 8); memcpy(b + 8, &x, 8); }
    cc_hex(b, sizeof b, meuId);
    gravarId();
  }
}

// Pares: a copia em memoria manda; cast_passo grava quando muda.
static CpPar *parDe(const char *id, char papel) {
  int i;
  for (i = 0; i < nPares; i++) if (pares[i].papel == papel && !strcmp(pares[i].id, id)) return &pares[i];
  return NULL;
}
static void parGuardar(const CpPar *p) {
  CpPar *q = parDe(p->id, p->papel);
  if (!q) {
    if (nPares >= CP_PARES_MAX) {   // cheio: sai o mais antigo do mesmo papel
      int i, k = -1;
      for (i = 0; i < nPares; i++) if (pares[i].papel == p->papel && (k < 0 || pares[i].quando < pares[k].quando)) k = i;
      if (k < 0) k = 0;
      cc_zerar(&pares[k], sizeof pares[k]);
      memmove(&pares[k], &pares[k + 1], sizeof *pares * (size_t)(nPares - k - 1));
      nPares--;
    }
    q = &pares[nPares++];
  }
  *q = *p;
  paresSujos = 1;
}
int cast_pares(CpPar *out, int max) {
  int i, n = 0;
  pthread_mutex_lock(&trava);
  for (i = 0; i < nPares && n < max; i++) { out[n] = pares[i]; cc_zerar(out[n].segredo, 32); n++; }
  pthread_mutex_unlock(&trava);
  return n;
}
int cast_par_remover(const char *id, char papel) {
  int i, r = 0;
  pthread_mutex_lock(&trava);
  for (i = 0; i < nPares; i++)
    if (pares[i].papel == papel && !strcmp(pares[i].id, id)) {
      cc_zerar(&pares[i], sizeof pares[i]);
      memmove(&pares[i], &pares[i + 1], sizeof *pares * (size_t)(nPares - i - 1));
      nPares--; paresSujos = 1; r = 1;
      break;
    }
  pthread_mutex_unlock(&trava);
  if (r) printf("[cast] par removido (%s)\n", papel == 't' ? "TV" : "celular");
  return r;
}

// --- sockets --------------------------------------------------------------------------------
static void enviarTudo(int c, const char *b, size_t n) {
  while (n) {
    ssize_t w = send(c, b, n, MSG_NOSIGNAL);
    if (w <= 0) return;
    b += w; n -= (size_t)w;
  }
}
// Le ate `fim` (ms absolutos): 1 = legivel. `acorda` (-1 = nenhum) interrompe.
static int esperar(int fd, long long fim, int acorda) {
  for (;;) {
    struct pollfd p[2];
    long long falta = fim - agoraMs();
    int r, n = 1;
    if (falta <= 0) return 0;
    p[0].fd = fd; p[0].events = POLLIN; p[0].revents = 0;
    if (acorda >= 0) { p[1].fd = acorda; p[1].events = POLLIN; p[1].revents = 0; n = 2; }
    r = poll(p, (nfds_t)n, (int)(falta > 500 ? 500 : falta));
    if (r < 0 && errno == EINTR) continue;
    if (r < 0 || (n == 2 && (p[1].revents & POLLIN))) return 0;
    if (p[0].revents & (POLLIN | POLLHUP | POLLERR)) return 1;
  }
}
static int cabecalho(const char *cab, const char *nome, char *dst, size_t n) {
  size_t m = strlen(nome);
  const char *p = cab;
  while ((p = strstr(p, "\r\n")) != NULL) {
    p += 2;
    if (!strncasecmp(p, nome, m) && p[m] == ':') {
      const char *v = p + m + 1, *f;
      while (*v == ' ' || *v == '\t') v++;
      f = strstr(v, "\r\n");
      if (!f) f = v + strlen(v);
      snprintf(dst, n, "%.*s", (int)(f - v), v);
      return 1;
    }
  }
  return 0;
}

// Le um pedido/resposta HTTP inteiro: cabecalho (ate CAB_MAX) + corpo
// (Content-Length, ate CORPO_MAX). `cab` recebe o cabecalho com NUL no fim.
// 1 = leu; 0 = prazo/erro/grande demais (*grande = 1 no ultimo caso).
static int lerHttp(int c, char *cab, char *corpo, size_t *nCorpo, long long fim, int acorda, int *grande, int exigeTamanho) {
  size_t n = 0, fimCab, tem;
  char *sep = NULL, tam[24];
  long cl = -1;
  *grande = 0; *nCorpo = 0;
  for (;;) {
    ssize_t k;
    if (n >= CAB_MAX) { *grande = 1; return 0; }
    if (!esperar(c, fim, acorda)) return 0;
    k = recv(c, cab + n, CAB_MAX - n, 0);
    if (k <= 0) return 0;
    n += (size_t)k; cab[n] = 0;
    if ((sep = strstr(cab, "\r\n\r\n")) != NULL) break;
  }
  fimCab = (size_t)(sep - cab) + 4;
  tem = n - fimCab;
  *sep = 0;
  if (cabecalho(cab, "Content-Length", tam, sizeof tam)) cl = strtol(tam, NULL, 10);
  else if (exigeTamanho) cl = 0;
  if (cl > CORPO_MAX) { *grande = 1; return 0; }
  if (cl >= 0 && tem > (size_t)cl) tem = (size_t)cl;
  if (tem > CORPO_MAX) { *grande = 1; return 0; }
  memcpy(corpo, sep + 4, tem);
  for (;;) {
    ssize_t k;
    if (cl >= 0 && (long)tem >= cl) break;
    if (tem >= CORPO_MAX) { if (cl < 0) break; *grande = 1; return 0; }
    if (!esperar(c, fim, acorda)) { if (cl < 0) break; return 0; }
    k = recv(c, corpo + tem, (cl >= 0 ? (size_t)cl : CORPO_MAX) - tem, 0);
    if (k < 0) return 0;
    if (k == 0) { if (cl < 0) break; return 0; }
    tem += (size_t)k;
  }
  corpo[tem] = 0;
  *nCorpo = tem;
  return 1;
}

// ===================================================================================
// TV: o servidor
// ===================================================================================
enum { PE_NADA = 0, PE_NONCE, PE_PERGUNTANDO, PE_SEMPRE, PE_AGORA, PE_RECUSOU, PE_EXPIROU };
static struct {
  int noAr, tcp, udp, acorda[2], porta, fioVivo, querLigado, emFundo, anunciado, perguntar;
  pthread_t fio;
  // O pareamento em curso (um por vez).
  struct {
    int estado;
    char sid[17], pid[CP_ID_N], pnome[CP_NOME_N];
    unsigned char pkP[32], skT[32], pkT[32], nT[CP_NONCE_N], nP[CP_NONCE_N], seg[32];
    long long criado, aprovadoAte;
    uint32_t ip;
  } par;
  // O cartao na tela (pareamento ou "Perguntar sempre").
  CastPergunta perg;
  int pergDoPar;                 // 1 = do pareamento; 0 = transmissao de um pareado
  CastPedido pergPed;            // o pedido que espera a resposta (pergDoPar = 0)
  char pergPid[CP_ID_N];
  int pergDecidiu;               // a resposta do cartao do pareado: 1 sim, 2 nao
  // Celulares do "So desta vez".
  struct { char pid[CP_ID_N], nome[CP_NOME_N]; unsigned char seg[32]; long long ultimo, expira; } sess[4];
  struct { char pid[CP_ID_N]; long long ultimo; } ctr[CP_PARES_MAX];
  struct { uint32_t ip; char pid[CP_ID_N]; long long ate; } bloq[8];
  CpLimite limPar;
  int falhasAuth; long long falhasDesde;
  // A transmissao aceita (o fio da tela executa) e o controle.
  CastPedido ped; int temPed;
  struct { int ativo; char pid[CP_ID_N], nome[CP_NOME_N]; int recusou; } ctl;
  CastEstado est;
  CastFaixas fx;
  CastCmd cmds[8]; int nCmd;
  int campo;                       // o campo de texto aberto (CELB_*), 0 = nenhum
  char texto[2048]; int temTexto;  // o que o celular pareado digitou
} tv = { .tcp = -1, .udp = -1, .acorda = { -1, -1 } };

int cast_recebendo(void) { return tv.noAr; }
int cast_porta(void) { return tv.noAr ? tv.porta : 0; }

static int bloqueado(uint32_t ip, const char *pid) {
  long long t = agoraS();
  int i;
  for (i = 0; i < 8; i++)
    if (tv.bloq[i].ate > t && ((ip && tv.bloq[i].ip == ip) || (pid && pid[0] && !strcmp(tv.bloq[i].pid, pid)))) return 1;
  return 0;
}
static void bloquear(uint32_t ip, const char *pid) {
  int i, k = 0;
  for (i = 1; i < 8; i++) if (tv.bloq[i].ate < tv.bloq[k].ate) k = i;
  tv.bloq[k].ip = ip;
  snprintf(tv.bloq[k].pid, sizeof tv.bloq[k].pid, "%s", pid ? pid : "");
  tv.bloq[k].ate = agoraS() + BLOQUEIO_S;
}

// O segredo e o ultimo contador de um celular (pareado ou "so desta vez").
static int segredoDe(const char *pid, unsigned char seg[32], long long **ultimo, char *nome, size_t nn, int *pareado) {
  CpPar *p = parDe(pid, 'c');
  int i;
  *pareado = 0;
  if (p) {
    memcpy(seg, p->segredo, 32);
    if (nome) snprintf(nome, nn, "%s", p->nome);
    *pareado = 1;
    for (i = 0; i < CP_PARES_MAX; i++) if (!strcmp(tv.ctr[i].pid, pid)) { *ultimo = &tv.ctr[i].ultimo; return 1; }
    for (i = 0; i < CP_PARES_MAX; i++) if (!tv.ctr[i].pid[0]) break;
    if (i == CP_PARES_MAX) i = 0;
    snprintf(tv.ctr[i].pid, sizeof tv.ctr[i].pid, "%s", pid);
    tv.ctr[i].ultimo = 0;
    *ultimo = &tv.ctr[i].ultimo;
    return 1;
  }
  for (i = 0; i < 4; i++)
    if (tv.sess[i].pid[0] && tv.sess[i].expira > agoraS() && !strcmp(tv.sess[i].pid, pid)) {
      memcpy(seg, tv.sess[i].seg, 32);
      if (nome) snprintf(nome, nn, "%s", tv.sess[i].nome);
      *ultimo = &tv.sess[i].ultimo;
      return 1;
    }
  return 0;
}

static void responder(int c, int cod, const char *corpo, const unsigned char *seg, long long ctr) {
  char cab[512], sig[65];
  const char *txt = cod == 200 ? "OK" : cod == 400 ? "Bad Request" : cod == 401 ? "Unauthorized"
                  : cod == 403 ? "Forbidden" : cod == 404 ? "Not Found" : cod == 409 ? "Conflict"
                  : cod == 413 ? "Payload Too Large" : cod == 429 ? "Too Many Requests" : "Error";
  size_t n = corpo ? strlen(corpo) : 0;
  int k;
  sig[0] = 0;
  if (seg) cp_assinar_resposta(seg, ctr, corpo, n, sig);
  k = snprintf(cab, sizeof cab,
    "HTTP/1.1 %d %s\r\nContent-Type: application/json\r\nContent-Length: %zu\r\nCache-Control: no-store\r\n"
    "X-Content-Type-Options: nosniff\r\n%s%s%sConnection: close\r\n\r\n",
    cod, txt, n, sig[0] ? "X-NV-Sig: " : "", sig, sig[0] ? "\r\n" : "");
  enviarTudo(c, cab, (size_t)k);
  if (n) enviarTudo(c, corpo, n);
}

// O pedido do celular (JSON) -> CastPedido.
static void lerPedido(const char *j, CastPedido *p) {
  double d;
  memset(p, 0, sizeof *p);
  if (cp_json_num(j, "tipo", &d)) p->tipo = (int)d;
  cp_json_txt(j, "imdb", p->imdb, sizeof p->imdb);
  cp_json_txt(j, "cat", p->tipoCat, sizeof p->tipoCat);
  if (cp_json_num(j, "t", &d)) p->temporada = (int)d;
  if (cp_json_num(j, "e", &d)) p->episodio = (int)d;
  cp_json_txt(j, "titulo", p->titulo, sizeof p->titulo);
  cp_json_txt(j, "sub", p->sub, sizeof p->sub);
  if (cp_json_num(j, "pos", &d) && d > 0 && d < 1e7) p->pos = d;
  if (cp_json_num(j, "dur", &d) && d > 0 && d < 1e7) p->dur = d;
  if (cp_json_num(j, "exato", &d)) p->exato = d != 0;
  cp_json_txt(j, "url", p->url, sizeof p->url);
  cp_json_txt(j, "cabs", p->cabs, sizeof p->cabs);
  cp_json_txt(j, "cid", p->canalId, sizeof p->canalId);
  cp_json_txt(j, "cnome", p->canalNome, sizeof p->canalNome);
  cp_json_txt(j, "cbase", p->canalBase, sizeof p->canalBase);
  cp_json_txt(j, "yt", p->yt, sizeof p->yt);
  cp_json_txt(j, "ytc", p->ytCanal, sizeof p->ytCanal);
  if (p->tipo < CAST_VOD || p->tipo > CAST_YT) p->tipo = 0;
  // So link http(s) entra no player; o resto e descartado.
  if (p->url[0] && strncmp(p->url, "http://", 7) && strncmp(p->url, "https://", 8)) { p->url[0] = 0; p->exato = 0; }
  if (!p->url[0]) p->exato = 0;
}
static void escreverPedido(Jb *j, const CastPedido *p) {
  jbNum(j, "tipo", p->tipo);
  if (p->imdb[0]) jbTxt(j, "imdb", p->imdb);
  if (p->tipoCat[0]) jbTxt(j, "cat", p->tipoCat);
  if (p->temporada || p->episodio) { jbNum(j, "t", p->temporada); jbNum(j, "e", p->episodio); }
  jbTxt(j, "titulo", p->titulo);
  if (p->sub[0]) jbTxt(j, "sub", p->sub);
  jbNum(j, "pos", (double)(long long)p->pos);
  if (p->dur > 0) jbNum(j, "dur", (double)(long long)p->dur);
  if (p->exato && p->url[0]) { jbNum(j, "exato", 1); jbTxt(j, "url", p->url); if (p->cabs[0]) jbTxt(j, "cabs", p->cabs); }
  if (p->canalId[0]) jbTxt(j, "cid", p->canalId);
  if (p->canalNome[0]) jbTxt(j, "cnome", p->canalNome);
  if (p->canalBase[0]) jbTxt(j, "cbase", p->canalBase);
  if (p->yt[0]) jbTxt(j, "yt", p->yt);
  if (p->ytCanal[0]) jbTxt(j, "ytc", p->ytCanal);
}

static void aceitarTransmissao(const CastPedido *p, const char *pid, const char *nome) {
  tv.ped = *p;
  snprintf(tv.ped.deNome, sizeof tv.ped.deNome, "%s", nome);
  tv.temPed = 1;
  tv.ctl.ativo = 1; tv.ctl.recusou = 0;
  snprintf(tv.ctl.pid, sizeof tv.ctl.pid, "%s", pid);
  snprintf(tv.ctl.nome, sizeof tv.ctl.nome, "%s", nome);
  memset(&tv.est, 0, sizeof tv.est);
  tv.est.fase = CE_CARREGANDO;
  snprintf(tv.est.titulo, sizeof tv.est.titulo, "%s", p->titulo);
  snprintf(tv.est.sub, sizeof tv.est.sub, "%s", p->sub);
  tv.est.vel = 100;
  memset(&tv.fx, 0, sizeof tv.fx);
  tv.nCmd = 0;
}

static void infoJson(char *b, size_t n) {
  Jb j;
  pthread_mutex_lock(&trava);
  jbIni(&j, b, n);
  jbNum(&j, "v", 1);
  jbTxt(&j, "id", meuId);
  jbTxt(&j, "nome", cast_meu_nome());
  jbTxt(&j, "modelo", meuModelo);
  jbTxt(&j, "app", NV_VERSAO);
  jbNum(&j, "agora", (double)agoraS());
  jbNum(&j, "porta", tv.porta);
  jbFim(&j);
  pthread_mutex_unlock(&trava);
}

// Rotas que nao precisam de assinatura: info e pareamento.
static void rotaParInicio(int c, const char *corpo, uint32_t ip) {
  char pid[CP_ID_N] = "", pnome[CP_NOME_N * 2] = "", pk[80] = "", resp[600], hexT[65], hexC[65];
  unsigned char cmt[32], sidb[8];
  double d;
  Jb j;
  long long t = agoraS();
  cp_json_txt(corpo, "pid", pid, sizeof pid);
  cp_json_txt(corpo, "pnome", pnome, sizeof pnome);
  cp_json_txt(corpo, "pk", pk, sizeof pk);
  if (strlen(pid) != 32 || !cp_json_txt(corpo, "pk", pk, sizeof pk)) { responder(c, 400, "{\"erro\":\"campos\"}", NULL, 0); return; }
  pthread_mutex_lock(&trava);
  if (bloqueado(ip, pid)) { pthread_mutex_unlock(&trava); responder(c, 403, "{\"erro\":\"bloqueado\"}", NULL, 0); return; }
  if (!cp_limite(&tv.limPar, t, 4, 60)) { pthread_mutex_unlock(&trava); responder(c, 429, "{\"erro\":\"limite\"}", NULL, 0); return; }
  // Outro celular pareando agora: espera a vez (o mesmo celular recomeca).
  if (tv.par.estado == PE_PERGUNTANDO && strcmp(tv.par.pid, pid) && t - tv.par.criado < PERGUNTA_S) {
    pthread_mutex_unlock(&trava); responder(c, 409, "{\"erro\":\"ocupada\"}", NULL, 0); return;
  }
  if (tv.perg.ativo && !tv.pergDoPar) { pthread_mutex_unlock(&trava); responder(c, 409, "{\"erro\":\"ocupada\"}", NULL, 0); return; }
  cc_zerar(&tv.par, sizeof tv.par);
  if (!cc_de_hex(pk, tv.par.pkP, 32) || !aleatorio(tv.par.skT, 32) || !aleatorio(tv.par.nT, CP_NONCE_N) ||
      !aleatorio(sidb, sizeof sidb)) {
    cc_zerar(&tv.par, sizeof tv.par);
    pthread_mutex_unlock(&trava); responder(c, 400, "{\"erro\":\"chave\"}", NULL, 0); return;
  }
  cc_x25519_base(tv.par.pkT, tv.par.skT);
  cc_hex(sidb, sizeof sidb, tv.par.sid);
  snprintf(tv.par.pid, sizeof tv.par.pid, "%s", pid);
  cp_nome_limpo(pnome, tv.par.pnome, sizeof tv.par.pnome);
  if (!tv.par.pnome[0]) snprintf(tv.par.pnome, sizeof tv.par.pnome, "%s", "Android");
  tv.par.estado = PE_NONCE;
  tv.par.criado = t;
  tv.par.ip = ip;
  // O resumo do que vai tocar (so para o cartao).
  memset(&tv.pergPed, 0, sizeof tv.pergPed);
  cp_json_txt(corpo, "titulo", tv.pergPed.titulo, sizeof tv.pergPed.titulo);
  cp_json_txt(corpo, "sub", tv.pergPed.sub, sizeof tv.pergPed.sub);
  if (cp_json_num(corpo, "pos", &d) && d > 0 && d < 1e7) tv.pergPed.pos = d;
  if (cp_json_num(corpo, "tipo", &d)) tv.pergPed.tipo = (int)d;
  cp_compromisso(tv.par.nT, tv.par.pkT, tv.par.pkP, cmt);
  cc_hex(tv.par.pkT, 32, hexT);
  cc_hex(cmt, 32, hexC);
  jbIni(&j, resp, sizeof resp);
  jbTxt(&j, "sid", tv.par.sid);
  jbTxt(&j, "tid", meuId);
  jbTxt(&j, "tnome", cast_meu_nome());
  jbTxt(&j, "tk", hexT);
  jbTxt(&j, "c", hexC);
  jbFim(&j);
  pthread_mutex_unlock(&trava);
  puts("[cast] pareamento: pedido recebido");
  responder(c, 200, resp, NULL, 0);
}
static void rotaParNonce(int c, const char *corpo) {
  char sid[24] = "", np[40] = "", resp[200], hexN[40];
  unsigned char dh[32];
  Jb j;
  cp_json_txt(corpo, "sid", sid, sizeof sid);
  cp_json_txt(corpo, "np", np, sizeof np);
  pthread_mutex_lock(&trava);
  if (tv.par.estado != PE_NONCE || strcmp(sid, tv.par.sid) || !cc_de_hex(np, tv.par.nP, CP_NONCE_N) ||
      agoraS() - tv.par.criado > PERGUNTA_S) {
    pthread_mutex_unlock(&trava); responder(c, 409, "{\"erro\":\"sessao\"}", NULL, 0); return;
  }
  cc_x25519(dh, tv.par.skT, tv.par.pkP);
  cp_segredo(dh, tv.par.pkP, tv.par.pkT, tv.par.nP, tv.par.nT, tv.par.pid, meuId, tv.par.seg);
  cc_zerar(dh, sizeof dh);
  cc_zerar(tv.par.skT, sizeof tv.par.skT);
  tv.par.estado = PE_PERGUNTANDO;
  // O cartao na TV, com o codigo.
  memset(&tv.perg, 0, sizeof tv.perg);
  tv.perg.ativo = 1; tv.perg.comCodigo = 1;
  cp_codigo_texto(cp_codigo(tv.par.pkP, tv.par.pkT, tv.par.nP, tv.par.nT), tv.perg.codigo);
  snprintf(tv.perg.deNome, sizeof tv.perg.deNome, "%s", tv.par.pnome);
  snprintf(tv.perg.titulo, sizeof tv.perg.titulo, "%s", tv.pergPed.titulo);
  snprintf(tv.perg.sub, sizeof tv.perg.sub, "%s", tv.pergPed.sub);
  tv.perg.pos = tv.pergPed.pos;
  tv.perg.tipo = tv.pergPed.tipo;
  tv.perg.desde = SDL_GetTicks();
  tv.pergDoPar = 1;
  cc_hex(tv.par.nT, CP_NONCE_N, hexN);
  jbIni(&j, resp, sizeof resp);
  jbTxt(&j, "nt", hexN);
  jbFim(&j);
  pthread_mutex_unlock(&trava);
  responder(c, 200, resp, NULL, 0);
}
static void rotaParEstado(int c, const char *corpo) {
  char sid[24] = "", resp[200], conf[65];
  const char *e;
  Jb j;
  cp_json_txt(corpo, "sid", sid, sizeof sid);
  pthread_mutex_lock(&trava);
  if (!sid[0] || strcmp(sid, tv.par.sid) || tv.par.estado < PE_PERGUNTANDO) {
    pthread_mutex_unlock(&trava); responder(c, 409, "{\"erro\":\"sessao\"}", NULL, 0); return;
  }
  if (tv.par.estado == PE_PERGUNTANDO && agoraS() - tv.par.criado > PERGUNTA_S + 10) {
    tv.par.estado = PE_EXPIROU;
    if (tv.pergDoPar) tv.perg.ativo = 0;
  }
  e = tv.par.estado == PE_PERGUNTANDO ? "perguntando" : tv.par.estado == PE_SEMPRE ? "sempre"
    : tv.par.estado == PE_AGORA ? "agora" : tv.par.estado == PE_RECUSOU ? "recusou" : "expirou";
  jbIni(&j, resp, sizeof resp);
  jbTxt(&j, "e", e);
  if (tv.par.estado == PE_SEMPRE || tv.par.estado == PE_AGORA) {
    cp_confirmacao(tv.par.seg, tv.par.sid, conf);
    jbTxt(&j, "m", conf);
  }
  jbFim(&j);
  // Resposta entregue: o segredo da sessao de pareamento ja foi guardado onde vale.
  if (tv.par.estado >= PE_SEMPRE) { cc_zerar(tv.par.seg, sizeof tv.par.seg); tv.par.sid[0] = 0; }
  pthread_mutex_unlock(&trava);
  responder(c, 200, resp, NULL, 0);
}

// Rotas assinadas.
static void rotaTransmitir(int c, const char *corpo, const char *pid, const char *nome, int pareado,
                           const unsigned char *seg, long long ctr) {
  CastPedido p;
  lerPedido(corpo, &p);
  if (!p.tipo) { responder(c, 400, "{\"erro\":\"pedido\"}", seg, ctr); return; }
  // A fonte exata pode levar o token do debrid: so para quem e pareado.
  if (p.exato && !pareado) { responder(c, 403, "{\"erro\":\"exato\"}", seg, ctr); return; }
  pthread_mutex_lock(&trava);
  if (pareado && tv.perguntar && !(tv.par.aprovadoAte > agoraS() && !strcmp(tv.par.pid, pid))) {
    if (tv.perg.ativo) { pthread_mutex_unlock(&trava); responder(c, 409, "{\"erro\":\"ocupada\"}", seg, ctr); return; }
    memset(&tv.perg, 0, sizeof tv.perg);
    tv.perg.ativo = 1;
    snprintf(tv.perg.deNome, sizeof tv.perg.deNome, "%s", nome);
    snprintf(tv.perg.titulo, sizeof tv.perg.titulo, "%s", p.titulo);
    snprintf(tv.perg.sub, sizeof tv.perg.sub, "%s", p.sub);
    tv.perg.pos = p.pos; tv.perg.tipo = p.tipo;
    tv.perg.desde = SDL_GetTicks();
    tv.pergDoPar = 0; tv.pergDecidiu = 0;
    tv.pergPed = p;
    snprintf(tv.pergPid, sizeof tv.pergPid, "%s", pid);
    // Ate a resposta, o controle deste celular ve "perguntando".
    tv.ctl.ativo = 0;
    snprintf(tv.ctl.pid, sizeof tv.ctl.pid, "%s", pid);
    tv.ctl.recusou = 0;
    pthread_mutex_unlock(&trava);
    responder(c, 200, "{\"e\":\"perguntando\"}", seg, ctr);
    return;
  }
  tv.par.aprovadoAte = 0;
  aceitarTransmissao(&p, pid, nome);
  pthread_mutex_unlock(&trava);
  printf("[cast] transmissao aceita (%s)\n", p.tipo == CAST_LIVE ? "canal" : p.tipo == CAST_YT ? "LegacyTube" : "titulo");
  responder(c, 200, "{\"e\":\"ok\"}", seg, ctr);
}
static void rotaEstado(int c, const char *pid, const unsigned char *seg, long long ctr) {
  char resp[900];
  Jb j;
  int fase;
  pthread_mutex_lock(&trava);
  if (tv.perg.ativo && !tv.pergDoPar && !strcmp(tv.pergPid, pid)) fase = CE_PERGUNTANDO;
  else if (!strcmp(tv.ctl.pid, pid) && tv.ctl.recusou) fase = CE_RECUSOU;
  else if (tv.ctl.ativo && !strcmp(tv.ctl.pid, pid)) fase = tv.est.fase ? tv.est.fase : CE_CARREGANDO;
  else fase = CE_PAROU;
  jbIni(&j, resp, sizeof resp);
  jbNum(&j, "fase", fase);
  if (fase >= CE_CARREGANDO && fase <= CE_ACABOU) {
    jbNum(&j, "pos", (double)(long long)(tv.est.pos * 10.0) / 10.0);
    jbNum(&j, "dur", (double)(long long)tv.est.dur);
    jbNum(&j, "vel", tv.est.vel);
    jbTxt(&j, "titulo", tv.est.titulo);
    jbTxt(&j, "sub", tv.est.sub);
    jbTxt(&j, "info", tv.est.info);
    jbNum(&j, "ger", tv.est.gerFaixas);
  }
  jbFim(&j);
  pthread_mutex_unlock(&trava);
  responder(c, 200, resp, seg, ctr);
}
static void rotaFaixas(int c, const char *pid, const unsigned char *seg, long long ctr) {
  static char resp[CORPO_MAX];
  Jb j;
  pthread_mutex_lock(&trava);
  if (!tv.ctl.ativo || strcmp(tv.ctl.pid, pid)) { pthread_mutex_unlock(&trava); responder(c, 409, "{\"erro\":\"sessao\"}", seg, ctr); return; }
  jbIni(&j, resp, sizeof resp);
  jbLista(&j, "aud", tv.fx.audN, tv.fx.nAud); jbNum(&j, "a", tv.fx.aud);
  jbLista(&j, "leg", tv.fx.legN, tv.fx.nLeg); jbNum(&j, "l", tv.fx.leg);
  jbLista(&j, "fon", tv.fx.fonN, tv.fx.nFon); jbNum(&j, "f", tv.fx.fon);
  jbNum(&j, "vel", tv.fx.vel);
  jbFim(&j);
  pthread_mutex_unlock(&trava);
  responder(c, 200, resp, seg, ctr);
}
// DIGITAR NA TV: so celular pareado de verdade (nao a sessao de uma vez), e
// so com um campo de texto aberto. O texto nao vai para o log, so o tamanho.
static void rotaCampo(int c, int pareado, const unsigned char *seg, long long ctr) {
  char resp[32];
  int k;
  pthread_mutex_lock(&trava);
  k = pareado ? tv.campo : 0;
  pthread_mutex_unlock(&trava);
  snprintf(resp, sizeof resp, "{\"campo\":%d}", k);
  responder(c, 200, resp, seg, ctr);
}
static void rotaTexto(int c, const char *corpo, int pareado, const unsigned char *seg, long long ctr) {
  static char t[2048];
  if (!pareado) { responder(c, 403, "{\"erro\":\"par\"}", seg, ctr); return; }
  t[0] = 0;
  cp_json_txt(corpo, "t", t, sizeof t);
  pthread_mutex_lock(&trava);
  if (!tv.campo) { pthread_mutex_unlock(&trava); memset(t, 0, sizeof t); responder(c, 409, "{\"erro\":\"campo\"}", seg, ctr); return; }
  snprintf(tv.texto, sizeof tv.texto, "%s", t);
  tv.temTexto = 1;
  pthread_mutex_unlock(&trava);
  printf("[cast] texto do celular pareado (%zu bytes)\n", strlen(t));
  memset(t, 0, sizeof t);
  responder(c, 200, "{\"e\":\"ok\"}", seg, ctr);
}
void cast_tv_campo(int campo) {
  pthread_mutex_lock(&trava);
  tv.campo = campo;
  if (!campo && tv.temTexto) { memset(tv.texto, 0, sizeof tv.texto); tv.temTexto = 0; }
  pthread_mutex_unlock(&trava);
}
int cast_tv_texto(char *dst, size_t n) {
  int r = 0;
  pthread_mutex_lock(&trava);
  if (tv.temTexto) {
    if (dst && n) snprintf(dst, n, "%s", tv.texto);
    memset(tv.texto, 0, sizeof tv.texto);
    tv.temTexto = 0;
    r = 1;
  }
  pthread_mutex_unlock(&trava);
  return r;
}

static void rotaCmd(int c, const char *corpo, const char *pid, const unsigned char *seg, long long ctr) {
  char nome[16] = "", resp[96];
  double d;
  CastCmd k = { CC_NADA, 0, 0.0 };
  cp_json_txt(corpo, "c", nome, sizeof nome);
  if (cp_json_num(corpo, "i", &d)) k.i = (int)d;
  if (cp_json_num(corpo, "s", &d) && d > -1e7 && d < 1e7) k.s = d;
  k.cmd = !strcmp(nome, "alternar") ? CC_ALTERNAR : !strcmp(nome, "tocar") ? CC_TOCAR : !strcmp(nome, "pausar") ? CC_PAUSAR
        : !strcmp(nome, "ir") ? CC_IR : !strcmp(nome, "pular") ? CC_PULAR : !strcmp(nome, "audio") ? CC_AUDIO
        : !strcmp(nome, "leg") ? CC_LEG : !strcmp(nome, "vel") ? CC_VEL : !strcmp(nome, "fonte") ? CC_FONTE
        : !strcmp(nome, "parar") ? CC_PARAR : !strcmp(nome, "trazer") ? CC_TRAZER : CC_NADA;
  if (!k.cmd) { responder(c, 400, "{\"erro\":\"cmd\"}", seg, ctr); return; }
  pthread_mutex_lock(&trava);
  if (!tv.ctl.ativo || strcmp(tv.ctl.pid, pid)) { pthread_mutex_unlock(&trava); responder(c, 409, "{\"erro\":\"sessao\"}", seg, ctr); return; }
  if (tv.nCmd < 8) tv.cmds[tv.nCmd++] = k;
  snprintf(resp, sizeof resp, "{\"ok\":1,\"pos\":%.1f}", tv.est.pos);
  if (k.cmd == CC_TRAZER || k.cmd == CC_PARAR) { tv.ctl.ativo = 0; tv.est.fase = CE_PAROU; }
  pthread_mutex_unlock(&trava);
  responder(c, 200, resp, seg, ctr);
}

// Atende UMA conexao.
static void atender(int c, uint32_t ip) {
  static char cab[CAB_MAX + 1], corpo[CORPO_MAX + 1];
  char metodo[8], caminho[64], tipo[64], auth[200], orig[8], id[CP_ID_N], hex[65], nome[CP_NOME_N];
  unsigned char seg[32];
  long long ctr = 0, hora = 0, *ultimo = NULL;
  size_t nCorpo = 0;
  int grande = 0, pareado = 0, r;
  if (!lerHttp(c, cab, corpo, &nCorpo, agoraMs() + PRAZO_MS, tv.acorda[0], &grande, 1)) {
    if (grande) responder(c, 413, NULL, NULL, 0);
    return;
  }
  if (sscanf(cab, "%7s %63s", metodo, caminho) != 2) { responder(c, 400, NULL, NULL, 0); return; }
  // NAVEGADOR NENHUM: um site aberto no celular nao fala com a TV. Pedido de
  // navegador traz Origin; e JSON entre origens pede pre-voo, que aqui e 405.
  if (cabecalho(cab, "Origin", orig, sizeof orig)) { responder(c, 403, NULL, NULL, 0); return; }
  if (!strcmp(metodo, "GET") && !strcmp(caminho, "/v1/info")) {
    char b[400];
    infoJson(b, sizeof b);
    responder(c, 200, b, NULL, 0);
    return;
  }
  if (strcmp(metodo, "POST")) { responder(c, 404, NULL, NULL, 0); return; }
  if (!cabecalho(cab, "Content-Type", tipo, sizeof tipo) || strncasecmp(tipo, "application/json", 16)) {
    responder(c, 400, NULL, NULL, 0); return;
  }
  if (!strcmp(caminho, "/v1/par/inicio")) { rotaParInicio(c, corpo, ip); return; }
  if (!strcmp(caminho, "/v1/par/nonce")) { rotaParNonce(c, corpo); return; }
  if (!strcmp(caminho, "/v1/par/estado")) { rotaParEstado(c, corpo); return; }
  // O resto e assinado.
  if (!cabecalho(cab, "X-NV-Auth", auth, sizeof auth) || !cp_auth_ler(auth, id, &ctr, &hora, hex)) {
    responder(c, 401, "{\"erro\":\"auth\"}", NULL, 0); return;
  }
  pthread_mutex_lock(&trava);
  if (bloqueado(ip, id)) { pthread_mutex_unlock(&trava); responder(c, 403, NULL, NULL, 0); return; }
  nome[0] = 0;
  if (!segredoDe(id, seg, &ultimo, nome, sizeof nome, &pareado)) {
    pthread_mutex_unlock(&trava);
    responder(c, 401, "{\"erro\":\"desconhecido\"}", NULL, 0);
    return;
  }
  r = cp_conferir(seg, metodo, caminho, id, ctr, hora, hex, corpo, nCorpo, agoraS(), ultimo);
  if (r != CP_OK) {
    long long t = agoraS();
    if (t - tv.falhasDesde > 60) { tv.falhasDesde = t; tv.falhasAuth = 0; }
    if (++tv.falhasAuth >= 20) bloquear(ip, NULL);
    pthread_mutex_unlock(&trava);
    printf("[cast] pedido recusado (%s)\n", r == CP_ASSINATURA ? "assinatura" : r == CP_FORA_DA_HORA ? "hora" : r == CP_REPETIDO ? "repetido" : "formato");
    cc_zerar(seg, sizeof seg);
    responder(c, 401, r == CP_FORA_DA_HORA ? "{\"erro\":\"hora\"}" : "{\"erro\":\"auth\"}", NULL, 0);
    return;
  }
  pthread_mutex_unlock(&trava);
  if (!strcmp(caminho, "/v1/transmitir")) rotaTransmitir(c, corpo, id, nome, pareado, seg, ctr);
  else if (!strcmp(caminho, "/v1/estado")) rotaEstado(c, id, seg, ctr);
  else if (!strcmp(caminho, "/v1/faixas")) rotaFaixas(c, id, seg, ctr);
  else if (!strcmp(caminho, "/v1/cmd")) rotaCmd(c, corpo, id, seg, ctr);
  else if (!strcmp(caminho, "/v1/campo")) rotaCampo(c, pareado, seg, ctr);
  else if (!strcmp(caminho, "/v1/texto")) rotaTexto(c, corpo, pareado, seg, ctr);
  else responder(c, 404, NULL, seg, ctr);
  cc_zerar(seg, sizeof seg);
  memset(corpo, 0, nCorpo);
}

// O broadcast do celular: responde so a quem esta na rede local.
static void atenderUdp(void) {
  char b[64], resp[400];
  struct sockaddr_in de;
  socklen_t t = sizeof de;
  ssize_t k = recvfrom(tv.udp, b, sizeof b - 1, 0, (struct sockaddr *)&de, &t);
  if (k <= 0) return;
  b[k] = 0;
  if (strncmp(b, UDP_PERGUNTA, strlen(UDP_PERGUNTA)) || !cp_ip_local(ntohl(de.sin_addr.s_addr))) return;
  infoJson(resp, sizeof resp);
  sendto(tv.udp, resp, strlen(resp), 0, (struct sockaddr *)&de, t);
}

static void *servir(void *arg) {
  (void)arg;
  for (;;) {
    struct pollfd p[3];
    int n = 0, r, iUdp = -1;
    p[n].fd = tv.acorda[0]; p[n].events = POLLIN; p[n].revents = 0; n++;
    p[n].fd = tv.tcp; p[n].events = POLLIN; p[n].revents = 0; n++;
    if (tv.udp >= 0) { iUdp = n; p[n].fd = tv.udp; p[n].events = POLLIN; p[n].revents = 0; n++; }
    r = poll(p, (nfds_t)n, 1000);
    if (r < 0 && errno == EINTR) continue;
    if (r < 0 || (p[0].revents & POLLIN)) break;
    if (iUdp >= 0 && (p[iUdp].revents & POLLIN)) atenderUdp();
    if (p[1].revents & POLLIN) {
      struct sockaddr_in de;
      socklen_t t = sizeof de;
      int c = accept(tv.tcp, (struct sockaddr *)&de, &t);
      uint32_t ip;
      if (c < 0) continue;
      ip = ntohl(de.sin_addr.s_addr);
      if (de.sin_family != AF_INET || !cp_ip_local(ip)) { close(c); continue; }   // so a rede de casa
      atender(c, ip);
      close(c);
    }
  }
  return NULL;
}

static void anunciar(int ligar) {
  if (ligar) {
    char a[300], *r;
    snprintf(a, sizeof a, "%d\t%s\t%s\t%s\t%s", tv.porta, cast_meu_nome(), meuId, meuModelo, NV_VERSAO);
    r = kotlin("anunciar", a);
    free(r);
    tv.anunciado = 1;
  } else if (tv.anunciado) {
    free(kotlin("parar_anuncio", ""));
    tv.anunciado = 0;
  }
}

static void servidorParar(void) {
  if (tv.fioVivo) {
    if (tv.acorda[1] >= 0) { char b = 1; ssize_t w = write(tv.acorda[1], &b, 1); (void)w; }
    pthread_join(tv.fio, NULL);
    tv.fioVivo = 0;
  }
  if (tv.tcp >= 0) { close(tv.tcp); tv.tcp = -1; }
  if (tv.udp >= 0) { close(tv.udp); tv.udp = -1; }
  if (tv.acorda[0] >= 0) { close(tv.acorda[0]); close(tv.acorda[1]); tv.acorda[0] = tv.acorda[1] = -1; }
  if (tv.noAr) puts("[cast] servidor parado");
  anunciar(0);
  tv.noAr = 0;
  pthread_mutex_lock(&trava);
  tv.perg.ativo = 0;
  tv.par.estado = PE_NADA;
  cc_zerar(&tv.par, sizeof tv.par);
  pthread_mutex_unlock(&trava);
}

static int servidorSubir(void) {
  struct sockaddr_in a;
  int um = 1, porta;
  if (pipe(tv.acorda)) { tv.acorda[0] = tv.acorda[1] = -1; return 0; }
  tv.tcp = socket(AF_INET, SOCK_STREAM, 0);
  if (tv.tcp < 0) { servidorParar(); return 0; }
  setsockopt(tv.tcp, SOL_SOCKET, SO_REUSEADDR, &um, sizeof um);
  for (porta = CAST_PORTA_TCP; porta < CAST_PORTA_TCP + 10; porta++) {
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    a.sin_port = htons((unsigned short)porta);
    if (!bind(tv.tcp, (struct sockaddr *)&a, sizeof a)) break;
  }
  if (porta >= CAST_PORTA_TCP + 10 || listen(tv.tcp, 4)) {
    printf("[cast] servidor nao subiu (errno %d)\n", errno);
    servidorParar();
    return 0;
  }
  tv.porta = porta;
  // O broadcast: se a porta estiver ocupada, fica so o mDNS.
  tv.udp = socket(AF_INET, SOCK_DGRAM, 0);
  if (tv.udp >= 0) {
    setsockopt(tv.udp, SOL_SOCKET, SO_REUSEADDR, &um, sizeof um);
    memset(&a, 0, sizeof a);
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    a.sin_port = htons(CAST_PORTA_UDP);
    if (bind(tv.udp, (struct sockaddr *)&a, sizeof a)) { close(tv.udp); tv.udp = -1; }
  }
  if (pthread_create(&tv.fio, NULL, servir, NULL)) { servidorParar(); return 0; }
  tv.fioVivo = 1;
  tv.noAr = 1;
  printf("[cast] recebendo transmissoes (porta %d%s)\n", porta, tv.udp >= 0 ? ", broadcast" : "");
  anunciar(1);
  return 1;
}

// --- TV: o fio da tela -----------------------------------------------------------------
int cast_tv_pergunta(CastPergunta *out) {
  int r;
  pthread_mutex_lock(&trava);
  // Ninguem respondeu: some sozinho.
  if (tv.perg.ativo && SDL_GetTicks() - tv.perg.desde > PERGUNTA_S * 1000u) {
    tv.perg.ativo = 0;
    if (tv.pergDoPar && tv.par.estado == PE_PERGUNTANDO) tv.par.estado = PE_EXPIROU;
    if (!tv.pergDoPar) tv.ctl.recusou = 1;
  }
  r = tv.perg.ativo;
  if (out) *out = tv.perg;
  pthread_mutex_unlock(&trava);
  return r;
}
void cast_tv_responder(int d) {
  CpPar p;
  pthread_mutex_lock(&trava);
  if (!tv.perg.ativo) { pthread_mutex_unlock(&trava); return; }
  tv.perg.ativo = 0;
  if (tv.pergDoPar) {
    if (tv.par.estado == PE_PERGUNTANDO) {
      if (d == CAST_SEMPRE) {
        memset(&p, 0, sizeof p);
        p.papel = 'c';
        snprintf(p.id, sizeof p.id, "%s", tv.par.pid);
        snprintf(p.nome, sizeof p.nome, "%s", tv.par.pnome);
        memcpy(p.segredo, tv.par.seg, 32);
        p.quando = agoraS();
        parGuardar(&p);
        cc_zerar(&p, sizeof p);
        tv.par.estado = PE_SEMPRE;
      } else if (d == CAST_SO_AGORA) {
        int i, k = -1;
        for (i = 0; i < 4 && k < 0; i++) if (!strcmp(tv.sess[i].pid, tv.par.pid)) k = i;
        if (k < 0) { k = 0; for (i = 1; i < 4; i++) if (tv.sess[i].expira < tv.sess[k].expira) k = i; }
        snprintf(tv.sess[k].pid, sizeof tv.sess[k].pid, "%s", tv.par.pid);
        snprintf(tv.sess[k].nome, sizeof tv.sess[k].nome, "%s", tv.par.pnome);
        memcpy(tv.sess[k].seg, tv.par.seg, 32);
        tv.sess[k].ultimo = 0;
        tv.sess[k].expira = agoraS() + SESSAO_S;
        tv.par.estado = PE_AGORA;
      } else {
        tv.par.estado = PE_RECUSOU;
        bloquear(tv.par.ip, tv.par.pid);
      }
      // Aceito: a transmissao que vem logo em seguida nao pergunta de novo.
      if (tv.par.estado == PE_SEMPRE || tv.par.estado == PE_AGORA) tv.par.aprovadoAte = agoraS() + 60;
    }
  } else {
    if (d == CAST_RECUSAR) { tv.ctl.recusou = 1; tv.ctl.ativo = 0; }
    else {
      char nome[CP_NOME_N];
      CpPar *q = parDe(tv.pergPid, 'c');
      snprintf(nome, sizeof nome, "%s", q ? q->nome : tv.perg.deNome);
      aceitarTransmissao(&tv.pergPed, tv.pergPid, nome);
    }
  }
  pthread_mutex_unlock(&trava);
  printf("[cast] resposta da TV: %s\n", d == CAST_SEMPRE ? "sempre" : d == CAST_SO_AGORA ? "desta vez" : "recusou");
}
int cast_tv_pedido(CastPedido *out) {
  int r;
  pthread_mutex_lock(&trava);
  r = tv.temPed;
  if (r && out) *out = tv.ped;
  tv.temPed = 0;
  cc_zerar(tv.ped.url, sizeof tv.ped.url); cc_zerar(tv.ped.cabs, sizeof tv.ped.cabs);
  pthread_mutex_unlock(&trava);
  return r;
}
void cast_tv_publicar(const CastEstado *e) {
  pthread_mutex_lock(&trava);
  if (tv.ctl.ativo && e) tv.est = *e;
  pthread_mutex_unlock(&trava);
}
void cast_tv_publicar_faixas(const CastFaixas *f) {
  pthread_mutex_lock(&trava);
  if (tv.ctl.ativo && f) tv.fx = *f;
  pthread_mutex_unlock(&trava);
}
int cast_tv_comando(CastCmd *out) {
  int r = 0;
  pthread_mutex_lock(&trava);
  if (tv.nCmd > 0) {
    if (out) *out = tv.cmds[0];
    memmove(tv.cmds, tv.cmds + 1, sizeof *tv.cmds * (size_t)(tv.nCmd - 1));
    tv.nCmd--;
    r = 1;
  }
  pthread_mutex_unlock(&trava);
  return r;
}
int cast_tv_sessao(char *nome, size_t n) {
  int r;
  pthread_mutex_lock(&trava);
  r = tv.ctl.ativo;
  if (nome && n) snprintf(nome, n, "%s", r ? tv.ctl.nome : "");
  pthread_mutex_unlock(&trava);
  return r;
}
void cast_tv_sessao_fim(void) {
  int i;
  pthread_mutex_lock(&trava);
  if (tv.ctl.ativo) puts("[cast] fim da transmissao");
  // "So desta vez" morre com a transmissao.
  for (i = 0; i < 4; i++) if (!strcmp(tv.sess[i].pid, tv.ctl.pid)) { cc_zerar(&tv.sess[i], sizeof tv.sess[i]); }
  tv.ctl.ativo = 0;
  tv.est.fase = CE_PAROU;
  tv.nCmd = 0;
  pthread_mutex_unlock(&trava);
}
// Um pedido aceito na tela de login (ou ainda sem resposta) era para quem usava esta TV:
// tocaria na conta de quem acabou de entrar.
void cast_tv_esquecer(void) {
  pthread_mutex_lock(&trava);
  tv.temPed = 0;
  cc_zerar(&tv.ped, sizeof tv.ped);
  if (tv.perg.ativo && !tv.pergDoPar) { tv.perg.ativo = 0; tv.ctl.recusou = 1; }
  cc_zerar(&tv.pergPed, sizeof tv.pergPed);
  pthread_mutex_unlock(&trava);
  cast_tv_sessao_fim();
}

// ===================================================================================
// CELULAR
// ===================================================================================
static struct {
  int fioVivo, procurando, udp;
  pthread_t fio;
  pthread_cond_t cond;
  CastTv tvs[CAST_TV_MAX];
  int nTvs;
  long long ultBroadcast, ultNsd, ultSonda;
  // envio
  int envioPedido, cancelar;
  char envioTv[CP_ID_N];
  CastPedido envioPed;
  CastEnvio env;
  // controle
  int remoto, sessaoUnica, falhas;
  CastTv alvo;
  unsigned char seg[32];
  long long delta, ctr, ultEstado;
  CastEstado est;
  CastFaixas fx;
  int temFx, pedirFx;
  CastCmd fila[8];
  int nFila;
  int trouxe;
  double trouxePos;
  CastPedido ultimoPed;
  // digitar na TV pareada
  int dig, digFechando, digCampo;
  char digHost[48];
  int digPorta;
  unsigned char digSeg[32];
  char digTexto[2048];
  unsigned digGer, digEnviado;
  long long digUlt;
} cel = { .udp = -1, .cond = PTHREAD_COND_INITIALIZER, .digCampo = -1 };

// Pedido HTTP do celular a TV. `resp` recebe o corpo; *status o codigo; com
// segredo, a assinatura da resposta e conferida (falsa = 0).
static int http(const char *host, int porta, const char *metodo, const char *caminho, const char *corpo,
                const unsigned char *seg, char *resp, size_t nResp, int *status) {
  static char cab[CAB_MAX + 1], rc[CORPO_MAX + 1];
  struct sockaddr_in a;
  char auth[200], linha[600], sig[80];
  size_t nc = corpo ? strlen(corpo) : 0, nr = 0;
  long long ctr = 0, fim = agoraMs() + PRAZO_MS;
  int s, grande, ok = 0;
  *status = 0;
  if (resp && nResp) resp[0] = 0;
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  a.sin_port = htons((unsigned short)porta);
  if (inet_pton(AF_INET, host, &a.sin_addr) != 1 || !cp_ip_local(ntohl(a.sin_addr.s_addr))) return 0;
  s = socket(AF_INET, SOCK_STREAM, 0);
  if (s < 0) return 0;
  { int fl = fcntl(s, F_GETFL, 0);
    fcntl(s, F_SETFL, fl | O_NONBLOCK);
    if (connect(s, (struct sockaddr *)&a, sizeof a) && errno != EINPROGRESS) { close(s); return 0; }
    { struct pollfd p; int e = 0; socklen_t te = sizeof e;
      p.fd = s; p.events = POLLOUT; p.revents = 0;
      if (poll(&p, 1, 2000) <= 0 || getsockopt(s, SOL_SOCKET, SO_ERROR, &e, &te) || e) { close(s); return 0; } }
    fcntl(s, F_SETFL, fl); }
  auth[0] = 0;
  if (seg) {
    long long agora = agoraMs();
    pthread_mutex_lock(&trava);
    cel.ctr = cel.ctr + 1 > agora ? cel.ctr + 1 : agora;
    ctr = cel.ctr;
    pthread_mutex_unlock(&trava);
    cp_auth_montar(auth, sizeof auth, seg, metodo, caminho, meuId, ctr, agoraS() + cel.delta, corpo, nc);
  }
  { int k = snprintf(linha, sizeof linha,
      "%s %s HTTP/1.1\r\nHost: %s:%d\r\nUser-Agent: NuvioLegacyPlus\r\nContent-Type: application/json\r\n"
      "Content-Length: %zu\r\n%s%s%sConnection: close\r\n\r\n",
      metodo, caminho, host, porta, nc, auth[0] ? "X-NV-Auth: " : "", auth, auth[0] ? "\r\n" : "");
    enviarTudo(s, linha, (size_t)k);
    if (nc) enviarTudo(s, corpo, nc); }
  if (lerHttp(s, cab, rc, &nr, fim, -1, &grande, 0)) {
    if (sscanf(cab, "HTTP/%*s %d", status) == 1) {
      ok = 1;
      if (seg && *status == 200) {
        char esperado[65];
        cp_assinar_resposta(seg, ctr, rc, nr, esperado);
        if (!cabecalho(cab, "X-NV-Sig", sig, sizeof sig) || strlen(sig) != 64 || !cc_igual(sig, esperado, 64)) {
          puts("[cast] resposta sem assinatura valida: descartada");
          ok = 0; *status = 0;
        }
      }
      if (ok && resp && nResp) snprintf(resp, nResp, "%s", rc);
    }
  }
  memset(rc, 0, nr);
  close(s);
  return ok;
}

static CastTv *tvDe(const char *id) {
  int i;
  for (i = 0; i < cel.nTvs; i++) if (!strcmp(cel.tvs[i].id, id)) return &cel.tvs[i];
  return NULL;
}
// Uma TV vista (mDNS, broadcast ou resposta da info). Sob a trava.
static void tvVista(const char *id, const char *nome, const char *modelo, const char *host, int porta, int acessivel) {
  CastTv *t;
  if (strlen(id) != 32 || !strcmp(id, meuId)) return;
  t = tvDe(id);
  if (!t) {
    if (cel.nTvs >= CAST_TV_MAX) return;
    t = &cel.tvs[cel.nTvs++];
    memset(t, 0, sizeof *t);
    snprintf(t->id, sizeof t->id, "%s", id);
  }
  if (nome && nome[0]) cp_nome_limpo(nome, t->nome, sizeof t->nome);
  if (modelo && modelo[0]) cp_nome_limpo(modelo, t->modelo, sizeof t->modelo);
  if (host && host[0]) snprintf(t->host, sizeof t->host, "%s", host);
  if (porta > 0) t->porta = porta;
  t->pareada = parDe(id, 't') != NULL;
  if (acessivel && !t->acessivel) { t->acessivel = 1; t->visto = SDL_GetTicks(); }
  if (!t->visto && acessivel) t->visto = SDL_GetTicks();
}

static int udpAbrir(void) {
  int um = 1;
  if (cel.udp >= 0) return 1;
  cel.udp = socket(AF_INET, SOCK_DGRAM, 0);
  if (cel.udp < 0) return 0;
  setsockopt(cel.udp, SOL_SOCKET, SO_BROADCAST, &um, sizeof um);
  return 1;
}
static void broadcast(void) {
  struct sockaddr_in a;
  struct ifaddrs *lista = NULL, *i;
  memset(&a, 0, sizeof a);
  a.sin_family = AF_INET;
  a.sin_port = htons(CAST_PORTA_UDP);
  a.sin_addr.s_addr = htonl(INADDR_BROADCAST);
  sendto(cel.udp, UDP_PERGUNTA, strlen(UDP_PERGUNTA), 0, (struct sockaddr *)&a, sizeof a);
  // O broadcast da sub-rede de cada interface (alguns roteadores nao repassam o 255.255.255.255).
  if (!getifaddrs(&lista)) {
    for (i = lista; i; i = i->ifa_next) {
      if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET || !(i->ifa_flags & IFF_UP) ||
          (i->ifa_flags & IFF_LOOPBACK) || !(i->ifa_flags & IFF_BROADCAST) || !i->ifa_broadaddr) continue;
      a.sin_addr = ((struct sockaddr_in *)i->ifa_broadaddr)->sin_addr;
      if (cp_ip_local(ntohl(((struct sockaddr_in *)i->ifa_addr)->sin_addr.s_addr)))
        sendto(cel.udp, UDP_PERGUNTA, strlen(UDP_PERGUNTA), 0, (struct sockaddr *)&a, sizeof a);
    }
    freeifaddrs(lista);
  }
}
static void udpLer(int esperaMs) {
  struct pollfd p;
  if (cel.udp < 0) return;
  p.fd = cel.udp; p.events = POLLIN; p.revents = 0;
  while (poll(&p, 1, esperaMs) > 0 && (p.revents & POLLIN)) {
    char b[512], id[CP_ID_N + 4] = "", nome[CP_NOME_N] = "", modelo[CP_NOME_N] = "", host[48];
    struct sockaddr_in de;
    socklen_t t = sizeof de;
    double porta = 0;
    ssize_t k = recvfrom(cel.udp, b, sizeof b - 1, 0, (struct sockaddr *)&de, &t);
    esperaMs = 0;
    if (k <= 0) break;
    b[k] = 0;
    if (!cp_ip_local(ntohl(de.sin_addr.s_addr))) continue;
    inet_ntop(AF_INET, &de.sin_addr, host, sizeof host);
    cp_json_txt(b, "id", id, sizeof id);
    cp_json_txt(b, "nome", nome, sizeof nome);
    cp_json_txt(b, "modelo", modelo, sizeof modelo);
    cp_json_num(b, "porta", &porta);
    if (porta < 1 || porta > 65535) continue;
    pthread_mutex_lock(&trava);
    tvVista(id, nome, modelo, host, (int)porta, 1);
    pthread_mutex_unlock(&trava);
  }
}
// A lista do mDNS (Kotlin): "id\tnome\tmodelo\thost\tporta" por linha.
static void nsdLer(void) {
  char *t = kotlin("lista", ""), *l;
  for (l = t; l && *l;) {
    char *f = strchr(l, '\n'), *c[5];
    int n = 0;
    if (f) *f = 0;
    c[n++] = l;
    { char *p = l; while ((p = strchr(p, '\t')) != NULL && n < 5) { *p++ = 0; c[n++] = p; } }
    if (n == 5) {
      struct in_addr ip;
      if (inet_pton(AF_INET, c[3], &ip) == 1 && cp_ip_local(ntohl(ip.s_addr))) {
        pthread_mutex_lock(&trava);
        // O mDNS diz que existe; quem marca "aberto" e a sonda da info.
        tvVista(c[0], c[1], c[2], c[3], atoi(c[4]), 0);
        pthread_mutex_unlock(&trava);
      }
    }
    l = f ? f + 1 : NULL;
  }
  free(t);
}
// Pergunta /v1/info as TVs que ainda nao responderam (e as pareadas pelo ultimo
// endereco). Uma por volta, para o laco nao travar.
static void sondar(void) {
  char host[48] = "", resp[600], id[CP_ID_N + 4] = "", nome[CP_NOME_N] = "", modelo[CP_NOME_N] = "";
  int porta = 0, st = 0, i;
  static int vez;
  double agoraTv = 0, p = 0;
  pthread_mutex_lock(&trava);
  for (i = 0; i < cel.nTvs; i++) {
    CastTv *t = &cel.tvs[(vez + i) % cel.nTvs];
    // Quem nao respondeu e tentado de novo a cada 4 s (o connect espera ate 2 s).
    if (!t->acessivel && t->host[0] && t->porta > 0 && (!t->sondaEm || SDL_GetTicks() - t->sondaEm > 4000u)) {
      t->sondaEm = SDL_GetTicks();
      snprintf(host, sizeof host, "%s", t->host); porta = t->porta;
      vez = (vez + i + 1) % (cel.nTvs ? cel.nTvs : 1);
      break;
    }
  }
  pthread_mutex_unlock(&trava);
  if (!host[0]) return;
  if (!http(host, porta, "GET", "/v1/info", NULL, NULL, resp, sizeof resp, &st) || st != 200) return;
  cp_json_txt(resp, "id", id, sizeof id);
  cp_json_txt(resp, "nome", nome, sizeof nome);
  cp_json_txt(resp, "modelo", modelo, sizeof modelo);
  if (cp_json_num(resp, "porta", &p) && p > 0 && p < 65536) porta = (int)p;
  cp_json_num(resp, "agora", &agoraTv);
  pthread_mutex_lock(&trava);
  // Remove marcador manual deste host antes de gravar a TV real com seu id.
  for (i = 0; i < cel.nTvs; i++) {
    if (!strncmp(cel.tvs[i].id, "manual-", 7) && !strcmp(cel.tvs[i].host, host)) {
      memmove(&cel.tvs[i], &cel.tvs[i + 1], (size_t)(cel.nTvs - i - 1) * sizeof cel.tvs[0]);
      cel.nTvs--;
      break;
    }
  }
  tvVista(id, nome, modelo, host, porta, 1);
  pthread_mutex_unlock(&trava);
}

static void envioErro(const char *msg) {
  pthread_mutex_lock(&trava);
  cel.env.fase = CEV_ERRO;
  snprintf(cel.env.erro, sizeof cel.env.erro, "%s", msg);
  cel.envioPedido = 0;
  pthread_mutex_unlock(&trava);
  printf("[cast] envio: %s\n", msg);
}
static int cancelado(void) {
  int c;
  pthread_mutex_lock(&trava);
  c = cel.cancelar;
  pthread_mutex_unlock(&trava);
  return c;
}
static void dormir(int ms) {
  struct timespec ts;
  ts.tv_sec = ms / 1000; ts.tv_nsec = (long)(ms % 1000) * 1000000L;
  nanosleep(&ts, NULL);
}

// O pareamento. 1 = segredo em `seg` (e `*sempre`).
static int parear(const CastTv *t, const CastPedido *p, const char *tid, unsigned char seg[32], int *sempre) {
  unsigned char skP[32], pkP[32], pkT[32], nP[CP_NONCE_N], nT[CP_NONCE_N], c[32], c2[32], dh[32];
  char corpo[900], resp[900], hex[80], sid[24] = "", tk[80] = "", ch[80] = "", nt[40] = "", e[24], m[80], conf[65];
  char tnome[CP_NOME_N] = "", tid2[CP_ID_N + 4] = "";
  int st = 0;
  Jb j;
  long long ate;
  if (!aleatorio(skP, 32) || !aleatorio(nP, CP_NONCE_N)) { envioErro("Não foi possível parear agora."); return 0; }
  cc_x25519_base(pkP, skP);
  cc_hex(pkP, 32, hex);
  jbIni(&j, corpo, sizeof corpo);
  jbTxt(&j, "pid", meuId);
  jbTxt(&j, "pnome", cast_meu_nome());
  jbTxt(&j, "pk", hex);
  jbNum(&j, "tipo", p->tipo);
  jbTxt(&j, "titulo", p->titulo);
  jbTxt(&j, "sub", p->sub);
  jbNum(&j, "pos", (double)(long long)p->pos);
  jbFim(&j);
  if (!http(t->host, t->porta, "POST", "/v1/par/inicio", corpo, NULL, resp, sizeof resp, &st)) { envioErro("A TV não respondeu. Abra o Nuvio Legacy+ nela."); goto fim; }
  if (st == 403) { envioErro("A TV recusou este celular por alguns minutos."); goto fim; }
  if (st == 429) { envioErro("Tentativas demais. Espere um minuto."); goto fim; }
  if (st == 409) { envioErro("A TV está ocupada com outro pedido."); goto fim; }
  if (st != 200 || !cp_json_txt(resp, "sid", sid, sizeof sid) || !cp_json_txt(resp, "tk", tk, sizeof tk) ||
      !cp_json_txt(resp, "c", ch, sizeof ch) || !cc_de_hex(tk, pkT, 32) || !cc_de_hex(ch, c, 32)) {
    envioErro("Não foi possível parear agora."); goto fim;
  }
  cp_json_txt(resp, "tnome", tnome, sizeof tnome);
  cp_json_txt(resp, "tid", tid2, sizeof tid2);
  if (strcmp(tid2, tid)) { envioErro("Não foi possível parear agora."); goto fim; }
  cc_hex(nP, CP_NONCE_N, hex);
  jbIni(&j, corpo, sizeof corpo);
  jbTxt(&j, "sid", sid);
  jbTxt(&j, "np", hex);
  jbFim(&j);
  if (!http(t->host, t->porta, "POST", "/v1/par/nonce", corpo, NULL, resp, sizeof resp, &st) || st != 200 ||
      !cp_json_txt(resp, "nt", nt, sizeof nt) || !cc_de_hex(nt, nT, CP_NONCE_N)) {
    envioErro("Não foi possível parear agora."); goto fim;
  }
  // O compromisso: a TV escolheu nT antes de ver nP.
  cp_compromisso(nT, pkT, pkP, c2);
  if (!cc_igual(c, c2, 32)) { envioErro("Pareamento interrompido: alguém na rede mexeu no pedido."); goto fim; }
  cc_x25519(dh, skP, pkT);
  cp_segredo(dh, pkP, pkT, nP, nT, meuId, tid, seg);
  pthread_mutex_lock(&trava);
  cel.env.fase = CEV_CODIGO;
  cp_codigo_texto(cp_codigo(pkP, pkT, nP, nT), cel.env.codigo);
  pthread_mutex_unlock(&trava);
  puts("[cast] pareamento: esperando a resposta na TV");
  // A resposta na TV.
  ate = agoraMs() + (PERGUNTA_S + 8) * 1000LL;
  while (agoraMs() < ate) {
    if (cancelado()) goto fim;
    jbIni(&j, corpo, sizeof corpo);
    jbTxt(&j, "sid", sid);
    jbFim(&j);
    if (http(t->host, t->porta, "POST", "/v1/par/estado", corpo, NULL, resp, sizeof resp, &st) && st == 200 &&
        cp_json_txt(resp, "e", e, sizeof e)) {
      if (!strcmp(e, "sempre") || !strcmp(e, "agora")) {
        cp_confirmacao(seg, sid, conf);
        if (!cp_json_txt(resp, "m", m, sizeof m) || strlen(m) != 64 || !cc_igual(m, conf, 64)) {
          envioErro("Pareamento interrompido: alguém na rede mexeu no pedido."); goto fim;
        }
        *sempre = !strcmp(e, "sempre");
        cc_zerar(skP, sizeof skP); cc_zerar(dh, sizeof dh);
        return 1;
      }
      if (!strcmp(e, "recusou")) {
        pthread_mutex_lock(&trava);
        cel.env.fase = CEV_RECUSADO; cel.envioPedido = 0;
        pthread_mutex_unlock(&trava);
        goto fim;
      }
      if (!strcmp(e, "expirou")) { envioErro("Ninguém respondeu na TV."); goto fim; }
    } else if (st == 409) { envioErro("Ninguém respondeu na TV."); goto fim; }
    dormir(700);
  }
  envioErro("Ninguém respondeu na TV.");
fim:
  cc_zerar(skP, sizeof skP); cc_zerar(dh, sizeof dh); cc_zerar(seg, 32);
  return 0;
}

static void pedidoJson(const CastPedido *p, char *b, size_t n) {
  Jb j;
  jbIni(&j, b, n);
  escreverPedido(&j, p);
  jbFim(&j);
}

static void executarEnvio(void) {
  static char corpo[CORPO_MAX];
  char resp[600], tid[CP_ID_N + 4] = "", nome[CP_NOME_N] = "", modelo[CP_NOME_N] = "", e[24];
  CastTv t;
  CastPedido p;
  unsigned char seg[32];
  double agoraTv = 0, d;
  int st = 0, sempre = 0, tentou = 0, achou;
  CpPar *par;
  pthread_mutex_lock(&trava);
  p = cel.envioPed;
  { CastTv *q = tvDe(cel.envioTv);
    achou = q != NULL;
    if (q) t = *q; }
  cel.cancelar = 0;
  cel.env.fase = CEV_CONECTANDO;
  pthread_mutex_unlock(&trava);
  if (!achou || !t.host[0]) { envioErro("A TV não respondeu. Abra o Nuvio Legacy+ nela."); return; }
de_novo:
  // 1. A TV esta ai? (e o relogio dela, para a assinatura)
  if (!http(t.host, t.porta, "GET", "/v1/info", NULL, NULL, resp, sizeof resp, &st) || st != 200 ||
      !cp_json_txt(resp, "id", tid, sizeof tid) || strcmp(tid, t.id)) {
    envioErro("A TV não respondeu. Abra o Nuvio Legacy+ nela."); return;
  }
  cp_json_txt(resp, "nome", nome, sizeof nome);
  cp_json_txt(resp, "modelo", modelo, sizeof modelo);
  if (cp_json_num(resp, "agora", &agoraTv) && agoraTv > 1e9) cel.delta = (long long)agoraTv - agoraS();
  pthread_mutex_lock(&trava);
  if (nome[0]) cp_nome_limpo(nome, t.nome, sizeof t.nome);
  snprintf(cel.env.tv, sizeof cel.env.tv, "%s", t.nome);
  snprintf(cel.env.tvId, sizeof cel.env.tvId, "%s", t.id);
  par = parDe(t.id, 't');
  if (par) { memcpy(seg, par->segredo, 32); snprintf(par->host, sizeof par->host, "%s", t.host); par->porta = t.porta; }
  pthread_mutex_unlock(&trava);
  // 2. Primeira vez: o pareamento (codigo nas duas telas).
  cel.sessaoUnica = 0;
  if (!par) {
    if (!parear(&t, &p, t.id, seg, &sempre)) return;
    if (sempre) {
      CpPar q;
      memset(&q, 0, sizeof q);
      q.papel = 't';
      snprintf(q.id, sizeof q.id, "%s", t.id);
      snprintf(q.nome, sizeof q.nome, "%s", t.nome);
      snprintf(q.modelo, sizeof q.modelo, "%s", modelo);
      memcpy(q.segredo, seg, 32);
      snprintf(q.host, sizeof q.host, "%s", t.host);
      q.porta = t.porta; q.quando = agoraS();
      pthread_mutex_lock(&trava);
      parGuardar(&q);
      { CastTv *v = tvDe(t.id); if (v) v->pareada = 1; }
      pthread_mutex_unlock(&trava);
      cc_zerar(&q, sizeof q);
    } else cel.sessaoUnica = 1;
  }
  // A fonte exata so vai para TV pareada (a TV confere de novo).
  if (cel.sessaoUnica) p.exato = 0;
  if (cancelado()) { cc_zerar(seg, sizeof seg); return; }
  // 3. O pedido.
  pedidoJson(&p, corpo, sizeof corpo);
  pthread_mutex_lock(&trava);
  cel.env.fase = CEV_ESPERANDO;
  pthread_mutex_unlock(&trava);
  if (!http(t.host, t.porta, "POST", "/v1/transmitir", corpo, seg, resp, sizeof resp, &st)) {
    memset(corpo, 0, sizeof corpo);
    envioErro("A TV não respondeu. Abra o Nuvio Legacy+ nela."); cc_zerar(seg, sizeof seg); return;
  }
  memset(corpo, 0, sizeof corpo);
  if (st == 401 && par && !tentou) {
    // A TV esqueceu este celular (tirou dos pareados): pareia de novo, uma vez.
    tentou = 1;
    cast_par_remover(t.id, 't');
    puts("[cast] a TV nao conhece mais este celular: pareando de novo");
    goto de_novo;
  }
  if (st == 403 && strstr(resp, "exato")) { envioErro("Para enviar a fonte exata, escolha \"Sempre permitir\" na TV."); cc_zerar(seg, sizeof seg); return; }
  if (st == 409) { envioErro("A TV está ocupada com outro pedido."); cc_zerar(seg, sizeof seg); return; }
  if (st == 401 && strstr(resp, "hora")) { envioErro("O relógio da TV e o do celular não batem."); cc_zerar(seg, sizeof seg); return; }
  if (st != 200 || !cp_json_txt(resp, "e", e, sizeof e)) { envioErro("A TV recusou o pedido."); cc_zerar(seg, sizeof seg); return; }
  // 4. Aceito (ou perguntando na TV): o controle assume e consulta o estado.
  pthread_mutex_lock(&trava);
  cel.alvo = t;
  memcpy(cel.seg, seg, 32);
  cel.remoto = 1; cel.falhas = 0; cel.trouxe = 0; cel.temFx = 0; cel.nFila = 0;
  memset(&cel.est, 0, sizeof cel.est);
  cel.est.fase = !strcmp(e, "perguntando") ? CE_PERGUNTANDO : CE_CARREGANDO;
  snprintf(cel.est.titulo, sizeof cel.est.titulo, "%s", p.titulo);
  snprintf(cel.est.sub, sizeof cel.est.sub, "%s", p.sub);
  cel.est.pos = p.pos; cel.est.dur = p.dur; cel.est.vel = 100;
  cel.ultimoPed = p;
  cc_zerar(cel.ultimoPed.url, sizeof cel.ultimoPed.url); cc_zerar(cel.ultimoPed.cabs, sizeof cel.ultimoPed.cabs);
  cel.ultimoPed.exato = 0;
  cel.env.fase = cel.est.fase == CE_PERGUNTANDO ? CEV_ESPERANDO : CEV_ENVIADO;
  cel.envioPedido = 0;
  cel.ultEstado = 0;
  pthread_mutex_unlock(&trava);
  cc_zerar(seg, sizeof seg);
  cc_zerar(&p, sizeof p);
  (void)d;
  puts("[cast] enviado: o celular e o controle");
}

static void cmdJson(const CastCmd *k, char *b, size_t n) {
  static const char *N[] = { "", "alternar", "tocar", "pausar", "ir", "pular", "audio", "leg", "vel", "fonte", "parar", "trazer" };
  snprintf(b, n, "{\"c\":\"%s\",\"i\":%d,\"s\":%.1f}", k->cmd > 0 && k->cmd <= CC_TRAZER ? N[k->cmd] : "", k->i, k->s);
}

static void acordarFio(void);
// DIGITAR NA TV: manda o texto quando muda e pergunta o campo a cada segundo.
static void passoDigitar(void) {
  static char corpo[2200], resp[256];
  char host[48];
  unsigned char seg[32];
  int porta, st = 0, mandar, fechando;
  unsigned ger;
  long long t = agoraMs();
  pthread_mutex_lock(&trava);
  if (!cel.dig) { pthread_mutex_unlock(&trava); return; }
  snprintf(host, sizeof host, "%s", cel.digHost); porta = cel.digPorta;
  memcpy(seg, cel.digSeg, 32);
  mandar = cel.digGer != cel.digEnviado;
  ger = cel.digGer;
  fechando = cel.digFechando;
  if (mandar) {
    size_t k = 0;
    corpo[k++] = '{'; memcpy(corpo + k, "\"t\":\"", 5); k += 5;
    cp_json_esc(corpo, sizeof corpo - 3, &k, cel.digTexto);
    corpo[k++] = '"'; corpo[k++] = '}'; corpo[k] = 0;
  }
  pthread_mutex_unlock(&trava);
  if (mandar) {
    int ok = http(host, porta, "POST", "/v1/texto", corpo, seg, resp, sizeof resp, &st) && st == 200;
    memset(corpo, 0, sizeof corpo);
    pthread_mutex_lock(&trava);
    if (ok || st == 409) cel.digEnviado = ger;   // 409: sem campo aberto; o proximo texto tenta de novo
    if (st == 409) cel.digCampo = 0;
    pthread_mutex_unlock(&trava);
  }
  if (fechando && (!mandar || st)) {
    pthread_mutex_lock(&trava);
    if (cel.digGer == cel.digEnviado || !st) {
      cel.dig = cel.digFechando = 0; cel.digCampo = -1;
      cc_zerar(cel.digSeg, sizeof cel.digSeg);
      memset(cel.digTexto, 0, sizeof cel.digTexto);
    }
    pthread_mutex_unlock(&trava);
    cc_zerar(seg, sizeof seg);
    return;
  }
  if (t - cel.digUlt >= 1000) {
    double d;
    int campo = -1;
    cel.digUlt = t;
    if (http(host, porta, "POST", "/v1/campo", "{}", seg, resp, sizeof resp, &st) && st == 200 && cp_json_num(resp, "campo", &d))
      campo = (int)d;
    pthread_mutex_lock(&trava);
    cel.digCampo = campo;
    pthread_mutex_unlock(&trava);
  }
  cc_zerar(seg, sizeof seg);
}
int cast_digitar_abrir(const char *tvId) {
  CpPar *p;
  int ok = 0;
  if (!tvId || !tvId[0]) return 0;
  pthread_mutex_lock(&trava);
  p = parDe(tvId, 't');
  if (p) {
    snprintf(cel.digHost, sizeof cel.digHost, "%s", p->host); cel.digPorta = p->porta;
    // O endereco de agora (a TV pode ter trocado de IP desde o pareamento).
    for (int i = 0; i < cel.nTvs; i++)
      if (!strcmp(cel.tvs[i].id, tvId) && cel.tvs[i].host[0]) { snprintf(cel.digHost, sizeof cel.digHost, "%s", cel.tvs[i].host); cel.digPorta = cel.tvs[i].porta; }
    memcpy(cel.digSeg, p->segredo, 32);
    memset(cel.digTexto, 0, sizeof cel.digTexto);
    cel.digGer = cel.digEnviado = 0; cel.digCampo = -1; cel.digUlt = 0; cel.digFechando = 0;
    cel.dig = 1; ok = 1;
    acordarFio();
  }
  pthread_mutex_unlock(&trava);
  if (ok) puts("[cast] digitar na TV: aberto");
  return ok;
}
void cast_digitar_texto(const char *t) {
  pthread_mutex_lock(&trava);
  if (cel.dig && strcmp(cel.digTexto, t ? t : "")) {
    snprintf(cel.digTexto, sizeof cel.digTexto, "%s", t ? t : "");
    cel.digGer++;
    pthread_cond_signal(&cel.cond);
  }
  pthread_mutex_unlock(&trava);
}
int cast_digitar_campo(void) {
  int k;
  pthread_mutex_lock(&trava);
  k = cel.dig ? cel.digCampo : -1;
  pthread_mutex_unlock(&trava);
  return k;
}
void cast_digitar_fechar(void) {
  pthread_mutex_lock(&trava);
  if (cel.dig) { cel.digFechando = 1; pthread_cond_signal(&cel.cond); }
  pthread_mutex_unlock(&trava);
}

static void passoRemoto(void) {
  char resp[CORPO_MAX + 1], host[48], b[96];
  unsigned char seg[32];
  int porta, st = 0, temCmd = 0, pedirFx;
  CastCmd k;
  long long t = agoraMs();
  pthread_mutex_lock(&trava);
  if (!cel.remoto) { pthread_mutex_unlock(&trava); return; }
  snprintf(host, sizeof host, "%s", cel.alvo.host); porta = cel.alvo.porta;
  memcpy(seg, cel.seg, 32);
  if (cel.nFila) { k = cel.fila[0]; memmove(cel.fila, cel.fila + 1, sizeof *cel.fila * (size_t)(cel.nFila - 1)); cel.nFila--; temCmd = 1; }
  pedirFx = cel.pedirFx;
  pthread_mutex_unlock(&trava);
  if (temCmd) {
    cmdJson(&k, b, sizeof b);
    if (http(host, porta, "POST", "/v1/cmd", b, seg, resp, sizeof resp, &st) && st == 200) {
      if (k.cmd == CC_TRAZER || k.cmd == CC_PARAR) {
        double pos = 0;
        cp_json_num(resp, "pos", &pos);
        pthread_mutex_lock(&trava);
        cel.remoto = 0;
        if (k.cmd == CC_TRAZER) { cel.trouxe = 1; cel.trouxePos = pos; }
        if (cel.sessaoUnica) cc_zerar(cel.seg, sizeof cel.seg);
        pthread_mutex_unlock(&trava);
        printf("[cast] %s\n", k.cmd == CC_TRAZER ? "trazido de volta para o celular" : "transmissao parada");
      }
    } else if (k.cmd == CC_TRAZER || k.cmd == CC_PARAR) {
      // A TV sumiu: o celular para de controlar mesmo assim.
      pthread_mutex_lock(&trava);
      cel.remoto = 0;
      if (k.cmd == CC_TRAZER) { cel.trouxe = 1; cel.trouxePos = cel.est.pos; }
      pthread_mutex_unlock(&trava);
    }
    cc_zerar(seg, sizeof seg);
    return;
  }
  if (pedirFx) {
    if (http(host, porta, "POST", "/v1/faixas", "{}", seg, resp, sizeof resp, &st) && st == 200) {
      CastFaixas f;
      double d;
      int i;
      memset(&f, 0, sizeof f);
      for (i = 0; i < CAST_LISTA_MAX && cp_json_lista(resp, "aud", i, f.audN[i], sizeof f.audN[i]); i++) f.nAud++;
      for (i = 0; i < CAST_LISTA_MAX && cp_json_lista(resp, "leg", i, f.legN[i], sizeof f.legN[i]); i++) f.nLeg++;
      for (i = 0; i < CAST_LISTA_MAX && cp_json_lista(resp, "fon", i, f.fonN[i], sizeof f.fonN[i]); i++) f.nFon++;
      f.aud = cp_json_num(resp, "a", &d) ? (int)d : -1;
      f.leg = cp_json_num(resp, "l", &d) ? (int)d : -1;
      f.fon = cp_json_num(resp, "f", &d) ? (int)d : -1;
      f.vel = cp_json_num(resp, "vel", &d) ? (int)d : 100;
      pthread_mutex_lock(&trava);
      cel.fx = f; cel.temFx = 1; cel.pedirFx = 0;
      pthread_mutex_unlock(&trava);
    } else {
      pthread_mutex_lock(&trava);
      cel.pedirFx = 0;
      pthread_mutex_unlock(&trava);
    }
  }
  if (t - cel.ultEstado < 1000) { cc_zerar(seg, sizeof seg); return; }
  cel.ultEstado = t;
  if (http(host, porta, "POST", "/v1/estado", "{}", seg, resp, sizeof resp, &st) && st == 200) {
    CastEstado e;
    double d;
    memset(&e, 0, sizeof e);
    e.fase = cp_json_num(resp, "fase", &d) ? (int)d : CE_NADA;
    if (cp_json_num(resp, "pos", &d)) e.pos = d;
    if (cp_json_num(resp, "dur", &d)) e.dur = d;
    e.vel = cp_json_num(resp, "vel", &d) ? (int)d : 100;
    if (cp_json_num(resp, "ger", &d)) e.gerFaixas = (unsigned)d;
    cp_json_txt(resp, "titulo", e.titulo, sizeof e.titulo);
    cp_json_txt(resp, "sub", e.sub, sizeof e.sub);
    cp_json_txt(resp, "info", e.info, sizeof e.info);
    pthread_mutex_lock(&trava);
    if (!e.titulo[0]) { snprintf(e.titulo, sizeof e.titulo, "%s", cel.est.titulo); snprintf(e.sub, sizeof e.sub, "%s", cel.est.sub); }
    if (e.gerFaixas != cel.est.gerFaixas && cel.temFx) cel.pedirFx = 1;
    cel.est = e;
    cel.falhas = 0;
    if (e.fase == CE_PAROU || e.fase == CE_RECUSOU) {
      cel.remoto = 0;
      if (e.fase == CE_RECUSOU) { cel.env.fase = CEV_RECUSADO; }
      if (cel.sessaoUnica) cc_zerar(cel.seg, sizeof cel.seg);
      printf("[cast] a TV %s\n", e.fase == CE_RECUSOU ? "recusou" : "encerrou a transmissao");
    } else if (e.fase >= CE_CARREGANDO && cel.env.fase == CEV_ESPERANDO) cel.env.fase = CEV_ENVIADO;
    pthread_mutex_unlock(&trava);
  } else {
    pthread_mutex_lock(&trava);
    cel.falhas++;
    // ~30 s sem resposta: a TV fechou o app ou saiu da rede.
    if (cel.falhas >= 30) { cel.remoto = 0; cel.est.fase = CE_PAROU; puts("[cast] a TV parou de responder"); }
    pthread_mutex_unlock(&trava);
  }
  cc_zerar(seg, sizeof seg);
}

static void *fioCelular(void *a) {
  long long ocioso = 0;
  (void)a;
  for (;;) {
    int procurando, envio, remoto, dig;
    long long t = agoraMs();
    pthread_mutex_lock(&trava);
    procurando = cel.procurando; envio = cel.envioPedido; remoto = cel.remoto; dig = cel.dig;
    if (!procurando && !envio && !remoto && !dig) {
      if (!ocioso) ocioso = t;
      if (t - ocioso > 5000) {
        cel.fioVivo = 0;
        pthread_mutex_unlock(&trava);
        break;
      }
    } else ocioso = 0;
    pthread_mutex_unlock(&trava);
    if (procurando) {
      if (udpAbrir() && t - cel.ultBroadcast > 2500) { cel.ultBroadcast = t; broadcast(); }
      if (t - cel.ultNsd > 1000) { cel.ultNsd = t; nsdLer(); }
      if (t - cel.ultSonda > 400) { cel.ultSonda = t; sondar(); }
    }
    if (envio) executarEnvio();
    if (remoto) passoRemoto();
    if (dig) passoDigitar();
    if (procurando && cel.udp >= 0) udpLer(150);
    else {
      struct timespec ts;
      struct timeval agora;
      gettimeofday(&agora, NULL);
      ts.tv_sec = agora.tv_sec; ts.tv_nsec = (long)agora.tv_usec * 1000L + 150L * 1000000L;
      if (ts.tv_nsec >= 1000000000L) { ts.tv_sec++; ts.tv_nsec -= 1000000000L; }
      pthread_mutex_lock(&trava);
      if (!cel.envioPedido && !(cel.remoto && cel.nFila) && !(cel.dig && (cel.digGer != cel.digEnviado || cel.digFechando)))
        pthread_cond_timedwait(&cel.cond, &trava, &ts);
      pthread_mutex_unlock(&trava);
    }
  }
  if (cel.udp >= 0) { close(cel.udp); cel.udp = -1; }
  return NULL;
}
// Sob a trava: garante o fio e o acorda.
static void acordarFio(void) {
  if (!cel.fioVivo) {
    if (cel.fio) pthread_join(cel.fio, NULL);
    cel.fio = 0;
    if (!pthread_create(&cel.fio, NULL, fioCelular, NULL)) cel.fioVivo = 1;
  }
  pthread_cond_signal(&cel.cond);
}

void cast_descobrir(int ligar) {
  int i;
  pthread_mutex_lock(&trava);
  if (ligar && !cel.procurando) {
    // A lista recomeca com as TVs pareadas (as que nao responderem ficam
    // "pareada · fora do alcance").
    cel.nTvs = 0;
    for (i = 0; i < nPares && cel.nTvs < CAST_TV_MAX; i++)
      if (pares[i].papel == 't') {
        CastTv *t = &cel.tvs[cel.nTvs++];
        memset(t, 0, sizeof *t);
        snprintf(t->id, sizeof t->id, "%s", pares[i].id);
        snprintf(t->nome, sizeof t->nome, "%s", pares[i].nome);
        snprintf(t->modelo, sizeof t->modelo, "%s", pares[i].modelo);
        snprintf(t->host, sizeof t->host, "%s", pares[i].host);
        t->porta = pares[i].porta;
        t->pareada = 1;
      }
    cel.ultBroadcast = cel.ultNsd = cel.ultSonda = 0;
    cel.procurando = 1;
    acordarFio();
    pthread_mutex_unlock(&trava);
    free(kotlin("descobrir", ""));
    puts("[cast] procurando TVs");
    return;
  }
  if (!ligar && cel.procurando) {
    cel.procurando = 0;
    pthread_mutex_unlock(&trava);
    free(kotlin("parar_descoberta", ""));
    return;
  }
  pthread_mutex_unlock(&trava);
}
int cast_procurando(void) { return cel.procurando; }
int cast_sondar_ip(const char *hostPorta) {
  char ip[48], *dp;
  int porta = CAST_PORTA_TCP, i;
  struct in_addr in;
  if (!hostPorta) return 0;
  while (*hostPorta == ' ' || *hostPorta == '\t') hostPorta++;
  snprintf(ip, sizeof ip, "%s", hostPorta);
  for (i = (int)strlen(ip) - 1; i >= 0 && (ip[i] == ' ' || ip[i] == '\t'); i--) ip[i] = 0;
  dp = strchr(ip, ':');
  if (dp) {
    *dp++ = 0;
    porta = atoi(dp);
    if (porta < 1 || porta > 65535) porta = CAST_PORTA_TCP;
  }
  if (inet_pton(AF_INET, ip, &in) != 1 || !cp_ip_local(ntohl(in.s_addr))) return 0;
  pthread_mutex_lock(&trava);
  for (i = 0; i < cel.nTvs; i++) {
    if (!strcmp(cel.tvs[i].host, ip)) {
      cel.tvs[i].porta = porta;
      cel.tvs[i].sondaEm = 0;
      cel.tvs[i].acessivel = 0;
      break;
    }
  }
  if (i == cel.nTvs && cel.nTvs < CAST_TV_MAX) {
    CastTv *t = &cel.tvs[cel.nTvs++];
    memset(t, 0, sizeof *t);
    snprintf(t->id, sizeof t->id, "manual-%s", ip);
    snprintf(t->host, sizeof t->host, "%s", ip);
    t->porta = porta;
  }
  cel.ultSonda = 0;
  acordarFio();
  pthread_mutex_unlock(&trava);
  return 1;
}
const char *cast_meu_ip(void) {
  static char ip[48];
  static Uint32 em;
  Uint32 agora = SDL_GetTicks();
  struct ifaddrs *lista = NULL, *i;
  if (ip[0] && agora - em < 5000u) return ip;
  ip[0] = 0; em = agora;
  if (!getifaddrs(&lista)) {
    for (i = lista; i; i = i->ifa_next) {
      if (!i->ifa_addr || i->ifa_addr->sa_family != AF_INET || !(i->ifa_flags & IFF_UP) ||
          (i->ifa_flags & IFF_LOOPBACK)) continue;
      if (cp_ip_local(ntohl(((struct sockaddr_in *)i->ifa_addr)->sin_addr.s_addr))) {
        inet_ntop(AF_INET, &((struct sockaddr_in *)i->ifa_addr)->sin_addr, ip, sizeof ip);
        break;
      }
    }
    freeifaddrs(lista);
  }
  return ip;
}
int cast_tvs(CastTv *out, int max) {
  int i, n = 0;
  pthread_mutex_lock(&trava);
  // Primeiro as que responderam (na ordem em que apareceram), depois as pareadas fora do alcance.
  for (i = 0; i < cel.nTvs && n < max; i++) if (cel.tvs[i].acessivel) out[n++] = cel.tvs[i];
  for (i = 0; i < cel.nTvs && n < max; i++) if (!cel.tvs[i].acessivel && cel.tvs[i].pareada) out[n++] = cel.tvs[i];
  pthread_mutex_unlock(&trava);
  return n;
}

void cast_enviar(const char *tvId, const CastPedido *p) {
  if (!tvId || !p) return;
  pthread_mutex_lock(&trava);
  if (cel.envioPedido) { pthread_mutex_unlock(&trava); return; }
  memset(&cel.env, 0, sizeof cel.env);
  cel.env.fase = CEV_CONECTANDO;
  snprintf(cel.envioTv, sizeof cel.envioTv, "%s", tvId);
  { CastTv *t = tvDe(tvId); if (t) snprintf(cel.env.tv, sizeof cel.env.tv, "%s", t->nome); }
  cel.envioPed = *p;
  cel.envioPedido = 1;
  cel.cancelar = 0;
  acordarFio();
  pthread_mutex_unlock(&trava);
}
int cast_envio(CastEnvio *out) {
  int r;
  pthread_mutex_lock(&trava);
  r = cel.env.fase;
  if (out) *out = cel.env;
  pthread_mutex_unlock(&trava);
  return r;
}
void cast_envio_cancelar(void) {
  pthread_mutex_lock(&trava);
  cel.cancelar = 1;
  memset(&cel.env, 0, sizeof cel.env);
  pthread_mutex_unlock(&trava);
}

int cast_remoto_ativo(void) { return cel.remoto; }
int cast_remoto_estado(CastEstado *out, char *tvNome, size_t n) {
  int r;
  pthread_mutex_lock(&trava);
  r = cel.remoto;
  if (out) *out = cel.est;
  if (tvNome && n) snprintf(tvNome, n, "%s", cel.alvo.nome);
  pthread_mutex_unlock(&trava);
  return r;
}
void cast_remoto_cmd(int cmd, int i, double s) {
  pthread_mutex_lock(&trava);
  if (cel.remoto) {
    // Toques seguidos de +10/-10 viram um so (a fila nao cresce sem fim).
    if (cmd == CC_PULAR && cel.nFila && cel.fila[cel.nFila - 1].cmd == CC_PULAR) cel.fila[cel.nFila - 1].s += s;
    else if (cel.nFila < 8) { cel.fila[cel.nFila].cmd = cmd; cel.fila[cel.nFila].i = i; cel.fila[cel.nFila].s = s; cel.nFila++; }
    // O que o controle mostra ja muda (a TV confirma no proximo estado).
    if (cmd == CC_ALTERNAR) cel.est.fase = cel.est.fase == CE_PAUSADO ? CE_TOCANDO : cel.est.fase == CE_TOCANDO ? CE_PAUSADO : cel.est.fase;
    if (cmd == CC_PULAR) { cel.est.pos += s; if (cel.est.pos < 0) cel.est.pos = 0; if (cel.est.dur > 0 && cel.est.pos > cel.est.dur) cel.est.pos = cel.est.dur; }
    if (cmd == CC_IR) cel.est.pos = s;
    if (cmd == CC_VEL) cel.est.vel = i;
    acordarFio();
  }
  pthread_mutex_unlock(&trava);
}
void cast_remoto_pedir_faixas(void) {
  pthread_mutex_lock(&trava);
  if (cel.remoto) { cel.pedirFx = 1; cel.temFx = 0; acordarFio(); }
  pthread_mutex_unlock(&trava);
}
int cast_remoto_faixas(CastFaixas *out) {
  int r;
  pthread_mutex_lock(&trava);
  r = cel.temFx;
  if (r && out) *out = cel.fx;
  pthread_mutex_unlock(&trava);
  return r;
}
int cast_remoto_trouxe(double *pos, CastPedido *p) {
  int r;
  pthread_mutex_lock(&trava);
  r = cel.trouxe;
  if (r) { if (pos) *pos = cel.trouxePos; if (p) *p = cel.ultimoPed; cel.trouxe = 0; }
  pthread_mutex_unlock(&trava);
  return r;
}
void cast_remoto_encerrar(void) { cast_remoto_cmd(CC_PARAR, 0, 0.0); }

// --- vida ----------------------------------------------------------------------------------
void cast_iniciar(void) {
  char *t;
  if (iniciado) return;
  iniciado = 1;
  lerId();
  t = dados_ler(ARQ_PARES);
  pthread_mutex_lock(&trava);
  nPares = t ? cp_pares_ler(t, pares, CP_PARES_MAX) : 0;
  pthread_mutex_unlock(&trava);
  if (t) { cc_zerar(t, strlen(t)); free(t); }
  t = kotlin("nome", "");
  cp_nome_limpo(t ? t : "", meuNomeSis, sizeof meuNomeSis);
  free(t);
  t = kotlin("modelo", "");
  cp_nome_limpo(t ? t : "", meuModelo, sizeof meuModelo);
  free(t);
  printf("[cast] pronto: %d par(es)\n", nPares);
}

void cast_passo(void) {
  int quer;
  if (!iniciado) cast_iniciar();
  // Grava o que mudou (no fio da tela: dados_gravar nao e dos fios).
  if (paresSujos) {
    static char txt[CP_PARES_MAX * 320];
    int ok;
    pthread_mutex_lock(&trava);
    paresSujos = 0;
    ok = cp_pares_texto(pares, nPares, txt, sizeof txt);
    pthread_mutex_unlock(&trava);
    if (ok) dados_gravar(ARQ_PARES, txt);
    cc_zerar(txt, sizeof txt);
  }
  if (idSujo) {
    int renomeou;
    pthread_mutex_lock(&trava);
    idSujo = 0;
    pthread_mutex_unlock(&trava);
    gravarId();
    // O nome mudou com o servidor no ar: o anuncio do mDNS vai com o novo.
    renomeou = tv.noAr;
    if (renomeou) { anunciar(0); anunciar(1); }
  }
  tv.perguntar = ajustes_cast_perguntar();
  quer = ajustes_cast_receber() && !tv.emFundo;
  if (quer && !tv.noAr) {
    // Uma tentativa a cada 10 s quando a porta nao abre.
    static Uint32 ultimaTentativa;
    Uint32 agora = SDL_GetTicks();
    if (!ultimaTentativa || agora - ultimaTentativa > 10000u) { ultimaTentativa = agora; servidorSubir(); }
  } else if (!quer && tv.noAr) servidorParar();
}

void cast_fundo(int emFundo) {
  tv.emFundo = emFundo;
  if (emFundo) {
    if (tv.noAr) servidorParar();
    if (cel.procurando) cast_descobrir(0);
  }
}

void cast_encerrar(void) {
  servidorParar();
  pthread_mutex_lock(&trava);
  cel.procurando = 0; cel.envioPedido = 0; cel.remoto = 0; cel.cancelar = 1;
  pthread_cond_signal(&cel.cond);
  pthread_mutex_unlock(&trava);
  if (cel.fio) { pthread_join(cel.fio, NULL); cel.fio = 0; cel.fioVivo = 0; }
}
#endif
