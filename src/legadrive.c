// Ver legadrive.h. O fluxo de login e a renovacao do token seguem minidrive.c
// (feat/tpk-local-thumbs, Namer03), que ja provou o formato dos pedidos.
#include "legadrive.h"
#include "lgdcontas.h"
#include "ytconta.h"
#include "dados.h"
#include "js.h"
#include "rede.h"
#include <ctype.h>
#include <stdint.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#ifndef NV_GDRIVE_CLIENT_ID
#define NV_GDRIVE_CLIENT_ID ""
#endif
#ifndef NV_GDRIVE_CLIENT_SECRET
#define NV_GDRIVE_CLIENT_SECRET ""
#endif

// UM escopo por login: o Google recusa drive.file e youtube no mesmo pedido de
// codigo ("scopes that cannot be requested together"). Os dois sao aceitos no
// fluxo de dispositivo, cada um no seu login (mesmo cliente OAuth).
#define ESCOPO_DRIVE "https://www.googleapis.com/auth/drive.file"   // ver PASTA, abaixo
#define ESCOPO_YT    "https://www.googleapis.com/auth/youtube"       // ytconta.h
#define FALHA "Não foi possível agora. Tente novamente."

// Um servico Google desta TV: o Drive do LegaSync ou o YouTube. Escopo e o
// prefixo do registro sao fixos; o resto muda com a trava `mu` (uma so para
// os dois: os pedidos sao poucos e curtos). VARIAS CONTAS por servico
// (lgdcontas.h, 12/2026): aqui mora so a ATIVA (`contaId`, o token dela em
// legadrive-<id>.txt / ytconta-token-<id>.txt); trocar le o token da outra.
typedef struct {
  int serv;                   // LGD_DRIVE / LGD_YOUTUBE (o indice de lgdcontas)
  const char *escopo, *reg, *nome;
  LgdEstado estado;
  char codigo[32], urlVerif[128], erro[160];
  char refresh[512];
  char escopos[400];          // o "scope" que o Google devolveu com o token
  char acesso[2048];
  time_t acessoAte;
  int fioVivo, carregou, caiu;
  int ytCopiado;              // so o Drive: o YouTube do login antigo ja foi copiado
  int contaId;                // a conta ativa (lgdcontas.h); 0 = nenhuma
  int saiu;                   // saiu da conta do Nuvio com o login no ar: a resposta nao entra
  unsigned geracao;           // muda a cada login, troca, saida e queda do token
  volatile int cancelar;
} Conta;

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static Conta contas[LGD_N] = {
  [LGD_DRIVE]   = { .serv = LGD_DRIVE,   .escopo = ESCOPO_DRIVE, .reg = "[legasync]",   .nome = "google drive" },
  [LGD_YOUTUBE] = { .serv = LGD_YOUTUBE, .escopo = ESCOPO_YT,    .reg = "[legacytube]", .nome = "conta youtube" },
};
_Static_assert(LGD_DRIVE == 0 && LGD_YOUTUBE == 1 && LGD_N == LGC_SERV, "lgdcontas indexes services like LGD_*");
// O indice das contas (contas-google.txt), com a trava `mu`.
static LgcIndice idx;
static int idxLido;
#define DRIVE (&contas[LGD_DRIVE])
#define YT    (&contas[LGD_YOUTUBE])

static Conta *conta(int c) { return &contas[c == LGD_YOUTUBE ? LGD_YOUTUBE : LGD_DRIVE]; }

int legadrive_disponivel(void) { return NV_GDRIVE_CLIENT_ID[0] != 0; }
int lgd_ligado(int c) { int r; pthread_mutex_lock(&mu); r = conta(c)->refresh[0] != 0; pthread_mutex_unlock(&mu); return r; }
LgdEstado lgd_estado(int c) { LgdEstado e; pthread_mutex_lock(&mu); e = conta(c)->estado; pthread_mutex_unlock(&mu); return e; }
const char *lgd_codigo(int c) { return conta(c)->codigo; }
const char *lgd_url(int c) { return conta(c)->urlVerif; }
const char *lgd_erro(int c) { return conta(c)->erro[0] ? conta(c)->erro : NULL; }

int legadrive_ligado(void) { return lgd_ligado(LGD_DRIVE); }
LgdEstado legadrive_estado(void) { return lgd_estado(LGD_DRIVE); }
const char *legadrive_codigo(void) { return lgd_codigo(LGD_DRIVE); }
const char *legadrive_url(void) { return lgd_url(LGD_DRIVE); }
const char *legadrive_erro(void) { return lgd_erro(LGD_DRIVE); }

// Com a trava: o indice (so nesta TV; o LegaSync nao o leva).
static void gravarIndice(void) {
  char t[LGC_SERV * LGC_MAX * 420 + 128];
  lgc_texto(&idx, t, sizeof t);
  dados_gravar(LGC_ARQ_INDICE, t);
}

// Com a trava: o indice lido, uma vez. Sem ele, os arquivos de uma conta so
// de antes (legadrive.txt, ytconta-token.txt) viram a conta ativa de cada
// servico: o texto vai inteiro para o arquivo novo (com a marca "yt copiado"
// do Drive) e o antigo sai so depois de gravado o novo.
static void indiceGarantir(void) {
  char *t;
  if (idxLido) return;
  idxLido = 1;
  t = dados_ler(LGC_ARQ_INDICE);
  if (!t || !lgc_ler(&idx, t)) {
    const char *antigo[LGC_SERV] = { LGC_ARQ_DRIVE_ANTIGO, LGC_ARQ_YT_ANTIGO };
    char *txt[LGC_SERV], ref[600], esc[400];
    int tem[LGC_SERV], id[LGC_SERV], cp;
    for (int s = 0; s < LGC_SERV; s++) {
      txt[s] = dados_ler(antigo[s]);
      tem[s] = ytc_token_ler(txt[s], ref, sizeof ref, esc, sizeof esc, &cp);
    }
    memset(ref, 0, sizeof ref);
    lgc_zerar(&idx);
    lgc_migrar(&idx, tem[LGD_DRIVE], tem[LGD_YOUTUBE], (long long)time(NULL), &id[LGD_DRIVE], &id[LGD_YOUTUBE]);
    for (int s = 0; s < LGC_SERV; s++) {
      char arq[48];
      if (!id[s]) { free(txt[s]); continue; }
      lgc_arquivo(s, id[s], arq, sizeof arq);
      if (dados_gravar(arq, txt[s])) dados_apagar(antigo[s]);
      else lgc_remover(&idx, s, id[s]);   // o antigo fica (e volta na proxima abertura)
      free(txt[s]);
    }
    if (idx.n[LGD_DRIVE] || idx.n[LGD_YOUTUBE]) {
      gravarIndice();
      printf("[google] contas: arquivos de uma conta passaram para o indice (drive %d, youtube %d)\n",
             idx.ativa[LGD_DRIVE], idx.ativa[LGD_YOUTUBE]);
      fflush(stdout);
    }
  } else {
    // Quem saiu da conta com o disco cheio: o login foi apagado, e o indice nao pode ser
    // regravado (esquecerContas). A conta, com o nome ou o e-mail dele, ficava na lista.
    int fora = 0;
    for (int s = 0; s < LGC_SERV; s++)
      for (int i = idx.n[s] - 1; i >= 0; i--) {
        char arq[48], *login;
        lgc_arquivo(s, idx.c[s][i].id, arq, sizeof arq);
        if ((login = dados_ler(arq))) { free(login); continue; }
        lgc_remover(&idx, s, idx.c[s][i].id);
        fora++;
      }
    if (fora) gravarIndice();
  }
  free(t);
}

// Com a trava: o arquivo do token da conta ativa (so nesta TV).
static void gravarToken(Conta *k) {
  char t[sizeof k->refresh + sizeof k->escopos + 32], arq[48];
  if (!k->contaId) return;
  lgc_arquivo(k->serv, k->contaId, arq, sizeof arq);
  ytc_token_texto(k->refresh, k->escopos, k->ytCopiado, t, sizeof t);
  dados_gravar(arq, t);
}

// Com a trava: o token da conta `k->contaId` na memoria (0 = nenhuma: limpa).
// Arquivo: 1a linha o token de renovacao; 2a linha "scope <escopos>" (desde o
// YouTube). Arquivo antigo sem a 2a linha = o escopo do proprio login.
static void lerToken(Conta *k) {
  char *t = NULL, arq[48];
  if (k->contaId) { lgc_arquivo(k->serv, k->contaId, arq, sizeof arq); t = dados_ler(arq); }
  ytc_token_ler(t, k->refresh, sizeof k->refresh, k->escopos, sizeof k->escopos, &k->ytCopiado);
  if (k->refresh[0] && !k->escopos[0]) snprintf(k->escopos, sizeof k->escopos, "%s", k->escopo);
  k->acesso[0] = 0; k->acessoAte = 0;
  if (!k->fioVivo) k->estado = k->refresh[0] ? LGD_LIGADO : LGD_PARADO;
  if (t) { memset(t, 0, strlen(t)); free(t); }
}

static void carregar(Conta *k) {
  char antes[sizeof k->refresh + sizeof k->escopos + 16];
  int idAntes;
  pthread_mutex_lock(&mu);
  indiceGarantir();
  snprintf(antes, sizeof antes, "%s %s", k->refresh, k->escopos);
  idAntes = k->contaId;
  k->contaId = idx.ativa[k->serv];
  lerToken(k);
  { char depois[sizeof antes];
    snprintf(depois, sizeof depois, "%s %s", k->refresh, k->escopos);
    // ler de novo o mesmo nao e login novo
    if (!k->carregou || strcmp(antes, depois) || idAntes != k->contaId) k->geracao++;
    memset(depois, 0, sizeof depois); }
  memset(antes, 0, sizeof antes);
  k->carregou = 1;
  pthread_mutex_unlock(&mu);
}

// Uma vez por TV: o login antigo (Drive e YouTube juntos) da o mesmo token de
// renovacao ao YouTube, que passa a ter a sua conta. Desconectar um nao
// desconecta o outro; a marca no do Drive impede a copia de voltar.
static void migrarYoutube(void) {
  int fez = 0, id;
  pthread_mutex_lock(&mu);
  if (ytc_migrar_youtube(YT->refresh[0] != 0, DRIVE->refresh, DRIVE->escopos, DRIVE->ytCopiado) && !YT->fioVivo &&
      (id = lgc_novo(&idx, LGD_YOUTUBE, (long long)time(NULL)))) {
    lgc_ativar(&idx, LGD_YOUTUBE, id);
    YT->contaId = id;
    snprintf(YT->refresh, sizeof YT->refresh, "%s", DRIVE->refresh);
    snprintf(YT->escopos, sizeof YT->escopos, "%s", DRIVE->escopos);
    YT->acesso[0] = 0; YT->acessoAte = 0;
    YT->estado = LGD_LIGADO; YT->geracao++;
    gravarToken(YT);
    DRIVE->ytCopiado = 1;
    gravarToken(DRIVE);
    gravarIndice();
    fez = 1;
  }
  pthread_mutex_unlock(&mu);
  if (fez) { printf("[legacytube] conta youtube: login antigo da conta google passou para o youtube\n"); fflush(stdout); }
}

void legadrive_carregar(void) { carregar(DRIVE); }

void lgd_carregar_se_preciso(int c) {
  int feito[LGD_N];
  pthread_mutex_lock(&mu); feito[0] = DRIVE->carregou; feito[1] = YT->carregou; pthread_mutex_unlock(&mu);
  if (!feito[0]) carregar(DRIVE);
  if (c == LGD_YOUTUBE && !feito[1]) { carregar(YT); migrarYoutube(); }
}

int legadrive_tem_youtube(void) {
  int r;
  pthread_mutex_lock(&mu); r = YT->refresh[0] && ytc_escopo_youtube(YT->escopos); pthread_mutex_unlock(&mu);
  return r;
}
unsigned lgd_geracao(int c) { unsigned g; pthread_mutex_lock(&mu); g = conta(c)->geracao; pthread_mutex_unlock(&mu); return g; }
int lgd_caiu(int c) { int r; Conta *k = conta(c); pthread_mutex_lock(&mu); r = k->caiu; k->caiu = 0; pthread_mutex_unlock(&mu); return r; }

// --- as contas de cada servico ------------------------------------------------------
int lgd_conta_ativa(int c) {
  int id;
  lgd_carregar_se_preciso(c);
  pthread_mutex_lock(&mu); id = conta(c)->contaId; pthread_mutex_unlock(&mu);
  return id;
}

int lgd_contas(int c, LgdConta *out, int max) {
  Conta *k = conta(c);
  int n = 0;
  lgd_carregar_se_preciso(c);
  pthread_mutex_lock(&mu);
  for (int i = 0; i < idx.n[k->serv] && n < max; i++) {
    const LgcConta *a = &idx.c[k->serv][i];
    LgdConta *o = &out[n++];
    memset(o, 0, sizeof *o);
    o->id = a->id; o->ativa = a->id == k->contaId; o->criada = a->criada; o->ordem = i + 1;
    snprintf(o->nome, sizeof o->nome, "%s", a->nome);
    snprintf(o->email, sizeof o->email, "%s", a->email);
  }
  pthread_mutex_unlock(&mu);
  return n;
}

// Com a trava: tira a conta `id` do servico (o arquivo do token sai). Era a
// ativa: a seguinte da lista toma o lugar. 1 quando a ativa mudou.
static int tirarConta(Conta *k, int id) {
  char arq[48];
  int antes = k->contaId;
  if (lgc_pos(&idx, k->serv, id) < 0) return 0;
  lgc_arquivo(k->serv, id, arq, sizeof arq);
  dados_apagar(arq);
  lgc_remover(&idx, k->serv, id);
  gravarIndice();
  if (antes != id) return 0;
  k->contaId = idx.ativa[k->serv];
  lerToken(k);
  k->erro[0] = 0;
  k->geracao++;
  return 1;
}

void lgd_desconectar_conta(int c, int id) {
  Conta *k = conta(c);
  int resto;
  lgd_carregar_se_preciso(c);
  pthread_mutex_lock(&mu);
  if (!id) id = k->contaId;
  tirarConta(k, id);
  resto = idx.n[k->serv];
  pthread_mutex_unlock(&mu);
  printf("%s %s: conta %d desligada nesta TV (%d na lista)\n", k->reg, k->nome, id, resto); fflush(stdout);
}
void lgd_desconectar(int c) { lgd_desconectar_conta(c, 0); }
void legadrive_desconectar(void) { lgd_desconectar(LGD_DRIVE); }

int lgd_usar(int c, int id) {
  Conta *k = conta(c);
  lgd_carregar_se_preciso(c);
  pthread_mutex_lock(&mu);
  if (id == k->contaId || !lgc_ativar(&idx, k->serv, id)) { pthread_mutex_unlock(&mu); return 0; }
  gravarIndice();
  k->contaId = id;
  lerToken(k);
  k->erro[0] = 0;
  k->geracao++;
  pthread_mutex_unlock(&mu);
  printf("%s %s: conta ativa agora e a %d\n", k->reg, k->nome, id); fflush(stdout);
  return 1;
}

int lgd_contas_cheias(int c) {
  int r;
  lgd_carregar_se_preciso(c);
  pthread_mutex_lock(&mu); r = idx.n[conta(c)->serv] >= LGC_MAX; pthread_mutex_unlock(&mu);
  return r;
}

void lgd_definir_identidade(int c, int id, const char *chave, const char *nome, const char *email) {
  Conta *k = conta(c);
  const LgcConta *a;
  int saiu = 0;
  pthread_mutex_lock(&mu);
  if ((a = lgc_conta(&idx, k->serv, id)) &&
      ((chave && strcmp(a->chave, chave)) || (nome && strcmp(a->nome, nome)) || (email && strcmp(a->email, email)))) {
    saiu = lgc_identidade(&idx, k->serv, id, chave, nome, email);
    if (saiu) { char arq[48]; lgc_arquivo(k->serv, saiu, arq, sizeof arq); dados_apagar(arq); }
    gravarIndice();
  }
  pthread_mutex_unlock(&mu);
  if (saiu) { printf("%s %s: login repetido da mesma conta, a linha %d saiu\n", k->reg, k->nome, saiu); fflush(stdout); }
}

// --- pedidos --------------------------------------------------------------------
static void codificar(const char *s, char *d, size_t n) {
  static const char hex[] = "0123456789ABCDEF";
  size_t k = 0;
  for (; *s && k + 4 < n; s++) {
    unsigned char c = (unsigned char)*s;
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') d[k++] = (char)c;
    else { d[k++] = '%'; d[k++] = hex[c >> 4]; d[k++] = hex[c & 15]; }
  }
  d[k] = 0;
}

static char *postarForm(const char *url, const char *corpo, int *st) {
  const char *cab[] = { "Content-Type: application/x-www-form-urlencoded", NULL };
  return rede_postar_st(url, 15, cab, corpo, st);
}

// `esperada`: a conta para quem o pedido e (0 = a ativa, seja qual for). Se a
// ativa mudou no meio, o pedido nao sai: o Drive de uma rodada nunca escreve
// na conta que entrou depois dela.
static int token(Conta *k, int esperada, char *cab, size_t n) {
  char r[sizeof k->refresh], corpo[1600], id[256], sec[256], rc[1100], tok[2048] = "";
  int st = 0, dona;
  double exp = 0;
  char *resp;
  pthread_mutex_lock(&mu);
  if (esperada && k->contaId != esperada) { pthread_mutex_unlock(&mu); return -1; }
  dona = k->contaId;
  if (k->acesso[0] && time(NULL) < k->acessoAte - 60) {
    snprintf(cab, n, "Authorization: Bearer %s", k->acesso);
    pthread_mutex_unlock(&mu);
    return 0;
  }
  snprintf(r, sizeof r, "%s", k->refresh);
  pthread_mutex_unlock(&mu);
  if (!r[0]) return -1;
  codificar(NV_GDRIVE_CLIENT_ID, id, sizeof id);
  codificar(NV_GDRIVE_CLIENT_SECRET, sec, sizeof sec);
  codificar(r, rc, sizeof rc);
  snprintf(corpo, sizeof corpo, "client_id=%s&client_secret=%s&refresh_token=%s&grant_type=refresh_token", id, sec, rc);
  resp = postarForm("https://oauth2.googleapis.com/token", corpo, &st);
  if (resp && st == 200) {
    char esc[sizeof k->escopos] = "";
    js_texto(resp, NULL, "access_token", tok, sizeof tok);
    exp = js_num(resp, NULL, "expires_in", 3600);
    // O Google diz o que este token vale: a pessoa pode ter tirado o acesso
    // em myaccount.google.com. Mudou, grava.
    if (js_texto(resp, NULL, "scope", esc, sizeof esc) && esc[0]) {
      pthread_mutex_lock(&mu);
      if (k->contaId == dona && !strcmp(k->refresh, r) && strcmp(k->escopos, esc)) {
        snprintf(k->escopos, sizeof k->escopos, "%s", esc);
        gravarToken(k);
        k->geracao++;
      }
      pthread_mutex_unlock(&mu);
    }
  }
  if (st == 400 && resp && strstr(resp, "invalid_grant")) {
    // Revogado, ou expirado (cliente OAuth em "Teste" expira em 7 dias).
    printf("%s %s: login vencido, conecte de novo nos Ajustes\n", k->reg, k->nome); fflush(stdout);
    pthread_mutex_lock(&mu);
    if (k->contaId == dona && !strcmp(k->refresh, r)) {   // um login novo ou uma troca no meio nao e derrubado
      // So esta conta sai; outra da lista vira a ativa (tirarConta).
      tirarConta(k, dona);
      k->caiu = 1;
    }
    pthread_mutex_unlock(&mu);
  }
  free(resp);
  memset(r, 0, sizeof r); memset(rc, 0, sizeof rc); memset(corpo, 0, sizeof corpo);
  if (!tok[0]) return -1;
  pthread_mutex_lock(&mu);
  if (k->contaId != dona) { pthread_mutex_unlock(&mu); return -1; }   // trocou de conta durante a renovacao
  snprintf(k->acesso, sizeof k->acesso, "%s", tok);
  k->acessoAte = time(NULL) + (time_t)exp;
  snprintf(cab, n, "Authorization: Bearer %s", k->acesso);
  pthread_mutex_unlock(&mu);
  return 0;
}

static int pedirUma(Conta *k, int esperada, const char *metodo, const char *url, const char *tipo, const char *corpo, RedeResposta *r) {
  char auth[2100], ct[160];
  const char *cab[3] = { auth, NULL, NULL };
  RedePedido p;
  if (token(k, esperada, auth, sizeof auth) < 0) return -1;
  if (tipo) { snprintf(ct, sizeof ct, "Content-Type: %s", tipo); cab[1] = ct; }
  memset(&p, 0, sizeof p);
  p.metodo = metodo; p.url = url; p.cabecalhos = cab;
  p.corpo = corpo; p.n_corpo = corpo ? strlen(corpo) : 0;
  p.prazo_ms = 20000; p.max_bytes = 4u * 1024u * 1024u; p.seguir = 1;
  if (!rede_pedir(&p, r) && !r->status) return -1;
  return r->status;
}

// 401: o token de acesso venceu antes da hora (ou foi revogado). Esquece o
// de acesso, renova e tenta UMA vez; se o Google recusar a renovacao, token()
// derruba o login (lgd_caiu).
static int pedir(Conta *k, int esperada, const char *metodo, const char *url, const char *tipo, const char *corpo, RedeResposta *r) {
  int st = pedirUma(k, esperada, metodo, url, tipo, corpo, r);
  if (st != 401) return st;
  pthread_mutex_lock(&mu); if (!esperada || k->contaId == esperada) { k->acesso[0] = 0; k->acessoAte = 0; } pthread_mutex_unlock(&mu);
  rede_resposta_limpar(r);
  memset(r, 0, sizeof *r);
  return pedirUma(k, esperada, metodo, url, tipo, corpo, r);
}

int lgd_pedir(int c, const char *metodo, const char *url, const char *tipo, const char *corpo, RedeResposta *r) {
  return pedir(conta(c), 0, metodo, url, tipo, corpo, r);
}

// QUEM E A CONTA DO DRIVE (so para a tela): drive.file deixa ler o about com
// o usuario (displayName, emailAddress), sem escopo novo. Recusado, a tela
// mostra "Conta N" com a data do vinculo. Uma tentativa por conta e abertura.
static char *texto(const RedeResposta *r);
static int identTentada[LGC_SERV * LGC_MAX * 4 + 1];
static void identidadeDrive(int id) {
  RedeResposta r;
  int st;
  memset(&r, 0, sizeof r);
  st = pedir(DRIVE, id, "GET", "https://www.googleapis.com/drive/v3/about?fields=user(displayName,emailAddress)", NULL, NULL, &r);
  if (st == 200) {
    char *t = texto(&r), nome[100] = "", email[120] = "", chave[120];
    if (t) {
      js_texto(t, NULL, "displayName", nome, sizeof nome);
      js_texto(t, NULL, "emailAddress", email, sizeof email);
    }
    free(t);
    snprintf(chave, sizeof chave, "%s", email);
    for (char *c = chave; *c; c++) *c = (char)tolower((unsigned char)*c);
    if (nome[0] || email[0]) lgd_definir_identidade(LGD_DRIVE, id, chave, nome, email);
  }
  printf("[legasync] google drive: quem e a conta %d: http %d\n", id, st); fflush(stdout);
  rede_resposta_limpar(&r);
}
static void *fioIdentidade(void *a) { identidadeDrive((int)(intptr_t)a); return NULL; }

void lgd_identidade_garantir(int c) {
  int id, falta = 0;
  pthread_t t;
  if (c != LGD_DRIVE) return;   // o YouTube vem do channels.list da ytconta
  lgd_carregar_se_preciso(c);
  pthread_mutex_lock(&mu);
  id = DRIVE->contaId;
  if (id > 0 && DRIVE->refresh[0] && id < (int)(sizeof identTentada / sizeof *identTentada) && !identTentada[id]) {
    const LgcConta *a = lgc_conta(&idx, LGD_DRIVE, id);
    falta = a && !a->email[0] && !a->nome[0];
    identTentada[id] = 1;
  }
  pthread_mutex_unlock(&mu);
  if (falta && pthread_create(&t, NULL, fioIdentidade, (void *)(intptr_t)id) == 0) pthread_detach(t);
}

// --- login (fluxo de dispositivo) -------------------------------------------------
static void definir(Conta *k, LgdEstado e, const char *msg) {
  pthread_mutex_lock(&mu);
  k->estado = e;
  snprintf(k->erro, sizeof k->erro, "%s", msg ? msg : "");
  pthread_mutex_unlock(&mu);
}

static void *fluxo(void *u) {
  Conta *k = u;
  char corpo[1400], id[256], sec[256], esc[300], dev[512] = "";
  int st = 0;
  double intervalo = 5, expira = 600;
  char *r;
  time_t fimEm;
  codificar(NV_GDRIVE_CLIENT_ID, id, sizeof id);
  codificar(NV_GDRIVE_CLIENT_SECRET, sec, sizeof sec);
  codificar(k->escopo, esc, sizeof esc);
  snprintf(corpo, sizeof corpo, "client_id=%s&scope=%s", id, esc);
  r = postarForm("https://oauth2.googleapis.com/device/code", corpo, &st);
  if (!r || st != 200) {
    char ge[64] = "";
    if (r) js_texto(r, NULL, "error", ge, sizeof ge);   // so o codigo curto do Google, nunca o corpo
    printf("%s %s: pedido de codigo falhou http=%d erro=%s\n", k->reg, k->nome, st, ge[0] ? ge : "-");
    fflush(stdout);
    definir(k, LGD_ERRO, FALHA);
    free(r); goto fim;
  }
  pthread_mutex_lock(&mu);
  js_texto(r, NULL, "user_code", k->codigo, sizeof k->codigo);
  if (!js_texto(r, NULL, "verification_url", k->urlVerif, sizeof k->urlVerif))
    js_texto(r, NULL, "verification_uri", k->urlVerif, sizeof k->urlVerif);
  pthread_mutex_unlock(&mu);
  js_texto(r, NULL, "device_code", dev, sizeof dev);
  intervalo = js_num(r, NULL, "interval", 5);
  expira = js_num(r, NULL, "expires_in", 600);
  free(r);
  if (!dev[0] || !k->codigo[0]) { definir(k, LGD_ERRO, FALHA); goto fim; }
  definir(k, LGD_AGUARDANDO, NULL);
  { char dc[700]; codificar(dev, dc, sizeof dc);
    snprintf(corpo, sizeof corpo,
             "client_id=%s&client_secret=%s&device_code=%s&grant_type=urn%%3Aietf%%3Aparams%%3Aoauth%%3Agrant-type%%3Adevice_code",
             id, sec, dc); }
  fimEm = time(NULL) + (time_t)expira;
  while (!k->cancelar && time(NULL) < fimEm) {
    char e[64] = "";
    for (int i = 0; i < (int)(intervalo * 10) && !k->cancelar; i++) usleep(100000);
    if (k->cancelar) break;
    st = 0;
    r = postarForm("https://oauth2.googleapis.com/token", corpo, &st);
    if (r && st == 200) {
      char ref[sizeof k->refresh] = "", ac[2048] = "", escR[sizeof k->escopos] = "";
      double exp;
      js_texto(r, NULL, "refresh_token", ref, sizeof ref);
      js_texto(r, NULL, "access_token", ac, sizeof ac);
      // O que a pessoa liberou de fato; sem o campo, vale o que foi pedido.
      if (!js_texto(r, NULL, "scope", escR, sizeof escR) || !escR[0]) snprintf(escR, sizeof escR, "%s", k->escopo);
      exp = js_num(r, NULL, "expires_in", 3600);
      free(r);
      if (!ref[0]) { definir(k, LGD_ERRO, FALHA); goto fim; }
      // Um login novo e uma CONTA NOVA da lista (lgdcontas.h), e vira a
      // ativa; as outras ficam. A mesma conta Google de novo junta quando a
      // identidade chegar (lgd_definir_identidade).
      { int novo, saiu;
        pthread_mutex_lock(&mu);
        indiceGarantir();
        saiu = k->saiu;
        novo = saiu ? 0 : lgc_novo(&idx, k->serv, (long long)time(NULL));
        if (novo) {
          lgc_ativar(&idx, k->serv, novo);
          k->contaId = novo;
          k->ytCopiado = 0;
          snprintf(k->refresh, sizeof k->refresh, "%s", ref);
          snprintf(k->escopos, sizeof k->escopos, "%s", escR);
          snprintf(k->acesso, sizeof k->acesso, "%s", ac);
          k->acessoAte = time(NULL) + (time_t)exp;
          k->estado = LGD_LIGADO; k->erro[0] = 0;
          gravarToken(k);
          gravarIndice();
          k->geracao++;
        }
        pthread_mutex_unlock(&mu);
        memset(ref, 0, sizeof ref); memset(ac, 0, sizeof ac);
        if (!novo) { if (!saiu) definir(k, LGD_ERRO, FALHA); goto fim; }
        printf("%s %s conectado (conta %d)\n", k->reg, k->nome, novo); fflush(stdout);
        if (k->serv == LGD_DRIVE) { identTentada[novo < (int)(sizeof identTentada / sizeof *identTentada) ? novo : 0] = 1; identidadeDrive(novo); }
      }
      goto fim;
    }
    if (r) js_texto(r, NULL, "error", e, sizeof e);
    free(r);
    if (!strcmp(e, "authorization_pending")) continue;
    if (!strcmp(e, "slow_down")) { intervalo += 5; continue; }
    if (!strcmp(e, "expired_token")) break;
    if (st == 0 || st >= 500) continue;
    printf("%s %s: login falhou http=%d erro=%s\n", k->reg, k->nome, st, e[0] ? e : "-"); fflush(stdout);
    definir(k, LGD_ERRO, FALHA);
    goto fim;
  }
  if (!k->cancelar) definir(k, LGD_ERRO, "o código expirou — OK pede outro");
fim:
  pthread_mutex_lock(&mu);
  if (k->cancelar && k->estado != LGD_LIGADO) k->estado = k->refresh[0] ? LGD_LIGADO : LGD_PARADO;
  k->fioVivo = 0;
  pthread_mutex_unlock(&mu);
  return NULL;
}

void lgd_comecar(int c) {
  Conta *k = conta(c);
  pthread_t f;
  if (!legadrive_disponivel()) { definir(k, LGD_ERRO, "indisponível nesta versão"); return; }
  lgd_carregar_se_preciso(c);   // o login novo nao pode ser sobrescrito por uma leitura atrasada
  pthread_mutex_lock(&mu);
  if (k->fioVivo) { pthread_mutex_unlock(&mu); return; }
  k->fioVivo = 1; k->cancelar = 0; k->saiu = 0; k->estado = LGD_PEDINDO; k->codigo[0] = 0; k->urlVerif[0] = 0; k->erro[0] = 0;
  pthread_mutex_unlock(&mu);
  if (pthread_create(&f, NULL, fluxo, k) == 0) pthread_detach(f);
  else { pthread_mutex_lock(&mu); k->fioVivo = 0; k->estado = LGD_ERRO; pthread_mutex_unlock(&mu); }
}

void lgd_cancelar(int c) {
  Conta *k = conta(c);
  k->cancelar = 1;
  pthread_mutex_lock(&mu);
  if (k->estado != LGD_LIGADO) k->estado = k->refresh[0] ? LGD_LIGADO : LGD_PARADO;
  pthread_mutex_unlock(&mu);
}

void legadrive_comecar(void) { lgd_comecar(LGD_DRIVE); }
void legadrive_cancelar(void) { lgd_cancelar(LGD_DRIVE); }

// Nenhuma conta deste servico fica nesta TV, e um login ainda a espera do codigo nao entra
// depois. `prefixo`: tambem um token fora do indice (o app caiu no meio de um login).
static void esquecerContas(Conta *k, const char *prefixo, const char *antigo) {
  int n = 0;
  lgd_carregar_se_preciso(LGD_YOUTUBE);   // antes: o login antigo dos dois da ao YouTube a copia dele (migrarYoutube)
  k->cancelar = 1;
  pthread_mutex_lock(&mu);
  k->saiu = 1;
  for (; idx.n[k->serv]; n++) {
    // A ativa por ultimo: nenhuma outra chega a tomar o lugar dela.
    int i = idx.n[k->serv] > 1 && idx.c[k->serv][0].id == k->contaId;
    tirarConta(k, idx.c[k->serv][i].id);
  }
  k->estado = LGD_PARADO; k->erro[0] = 0;
  dados_apagar_prefixo(prefixo);
  dados_apagar(antigo);
  pthread_mutex_unlock(&mu);
  if (n) { printf("%s %s: a pessoa saiu, %d conta(s) desligada(s) nesta TV\n", k->reg, k->nome, n); fflush(stdout); }
}
void legadrive_esquecer(void) { esquecerContas(DRIVE, "legadrive-", LGC_ARQ_DRIVE_ANTIGO); }
void lgd_esquecer_youtube(void) { esquecerContas(YT, "ytconta-token-", LGC_ARQ_YT_ANTIGO); }

// --- a copia no Drive ---------------------------------------------------------------
// O corpo como texto (copia com NUL; o corpo de rede_pedir e binario).
static char *texto(const RedeResposta *r) {
  char *t;
  if (!r->corpo || !r->n_corpo) return NULL;
  t = malloc(r->n_corpo + 1);
  if (!t) return NULL;
  memcpy(t, r->corpo, r->n_corpo); t[r->n_corpo] = 0;
  return t;
}

// drive.file (12/12/2026): o Google recusa drive.appdata no fluxo de TV
// ("Invalid device flow scope", embora a documentacao ainda o liste). Com
// drive.file o app so ve o que ELE criou: a pasta "Nuvio LegaSync" no Meu
// Drive e as copias dentro dela. TV e celular usam o mesmo cliente, e se veem.
#define PASTA "Nuvio LegaSync"
static char pastaId[160];          // so o fio do Drive mexe (uma rodada por vez)
static int pastaConta;             // de qual conta e a pasta acima (trocou: procura de novo)

// Primeiro arquivo (ou pasta) com a consulta `q`; id vazio = nao existe.
// 1 = o Drive respondeu.
static int achar(int conta, const char *q, char *id, size_t nid) {
  char qc[600], url[900];
  RedeResposta r;
  int st;
  id[0] = 0;
  codificar(q, qc, sizeof qc);
  snprintf(url, sizeof url, "https://www.googleapis.com/drive/v3/files?q=%s&fields=files(id)&orderBy=createdTime&pageSize=5", qc);
  memset(&r, 0, sizeof r);
  st = pedir(DRIVE, conta, "GET", url, NULL, NULL, &r);
  if (st != 200) {
    printf("[legasync] google drive: lista falhou http=%d\n", st); fflush(stdout);
    rede_resposta_limpar(&r);
    return 0;
  }
  { char *t = texto(&r);
    const char *f = t ? js_array(t, NULL, "files") : NULL;
    if (f && *f == '{') js_texto(f, js_fim(f), "id", id, nid);
    free(t); }
  rede_resposta_limpar(&r);
  return 1;
}

static int pasta(int conta) {
  RedeResposta r;
  int st;
  if (pastaConta != conta) { pastaId[0] = 0; pastaConta = conta; }
  if (pastaId[0]) return 1;
  if (!achar(conta, "name = '" PASTA "' and mimeType = 'application/vnd.google-apps.folder' and trashed = false",
             pastaId, sizeof pastaId)) return 0;
  if (pastaId[0]) return 1;
  memset(&r, 0, sizeof r);
  st = pedir(DRIVE, conta, "POST", "https://www.googleapis.com/drive/v3/files?fields=id", "application/json; charset=UTF-8",
             "{\"name\":\"" PASTA "\",\"mimeType\":\"application/vnd.google-apps.folder\"}", &r);
  if (st == 200) { char *t = texto(&r); if (t) js_texto(t, NULL, "id", pastaId, sizeof pastaId); free(t); }
  rede_resposta_limpar(&r);
  if (!pastaId[0]) { printf("[legasync] google drive: pasta nao criada (http %d)\n", st); fflush(stdout); }
  return pastaId[0] != 0;
}

static void nomeCopia(int perfil, char *nome, size_t n) {
  snprintf(nome, n, "legasync-livetv-p%d.json", perfil > 0 ? perfil : 1);
}

int legadrive_baixar(int perfil, char **remoto, char *id, size_t nid, int conta) {
  char nome[64], q[200], url[600];
  RedeResposta r;
  *remoto = NULL; id[0] = 0;
  if (!legadrive_ligado() || !conta) return 0;
  nomeCopia(perfil, nome, sizeof nome);
  snprintf(q, sizeof q, "name = '%s' and trashed = false", nome);
  if (!achar(conta, q, id, nid)) return 0;
  if (!id[0]) return 1;                      // ainda nao ha copia: conversou, nada a trazer
  snprintf(url, sizeof url, "https://www.googleapis.com/drive/v3/files/%s?alt=media", id);
  memset(&r, 0, sizeof r);
  if (pedir(DRIVE, conta, "GET", url, NULL, NULL, &r) != 200) { rede_resposta_limpar(&r); return 0; }
  *remoto = texto(&r);
  if (*remoto && (*remoto)[0] != '{') { free(*remoto); *remoto = NULL; }
  rede_resposta_limpar(&r);
  return 1;
}

int legadrive_enviar(int perfil, const char *id, const char *corpoJson, int conta) {
  char nome[64], url[600];
  RedeResposta r;
  int st;
  if (!legadrive_ligado() || !corpoJson || !conta) return 0;
  memset(&r, 0, sizeof r);
  if (id && id[0]) {
    snprintf(url, sizeof url, "https://www.googleapis.com/upload/drive/v3/files/%s?uploadType=media", id);
    st = pedir(DRIVE, conta, "PATCH", url, "application/json; charset=UTF-8", corpoJson, &r);
  } else {
    size_t n = strlen(corpoJson) + 900;
    char *corpo;
    if (!pasta(conta)) return 0;
    nomeCopia(perfil, nome, sizeof nome);
    if (!(corpo = malloc(n))) return 0;
    snprintf(corpo, n,
             "--nvlegasync\r\nContent-Type: application/json; charset=UTF-8\r\n\r\n"
             "{\"name\":\"%s\",\"parents\":[\"%s\"],\"mimeType\":\"application/json\"}\r\n"
             "--nvlegasync\r\nContent-Type: application/json; charset=UTF-8\r\n\r\n%s\r\n--nvlegasync--\r\n",
             nome, pastaId, corpoJson);
    st = pedir(DRIVE, conta, "POST", "https://www.googleapis.com/upload/drive/v3/files?uploadType=multipart&fields=id",
               "multipart/related; boundary=nvlegasync", corpo, &r);
    free(corpo);
  }
  printf("[legasync] google drive: copia %s (http %d)\n", st == 200 ? "enviada" : "nao enviada", st);
  fflush(stdout);
  rede_resposta_limpar(&r);
  return st == 200;
}
