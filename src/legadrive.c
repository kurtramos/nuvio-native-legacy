// Ver legadrive.h. O fluxo de login e a renovacao do token seguem minidrive.c
// (feat/tpk-local-thumbs, Namer03), que ja provou o formato dos pedidos.
#include "legadrive.h"
#include "ytconta.h"
#include "dados.h"
#include "js.h"
#include "rede.h"
#include <ctype.h>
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

// Uma conta Google desta TV: o Drive do LegaSync ou o YouTube. Arquivo, escopo
// e o prefixo do registro sao fixos; o resto muda com a trava `mu` (uma so
// para as duas: os pedidos sao poucos e curtos).
typedef struct {
  const char *arq, *escopo, *reg, *nome;
  LgdEstado estado;
  char codigo[32], urlVerif[128], erro[160];
  char refresh[512];
  char escopos[400];          // o "scope" que o Google devolveu com o token
  char acesso[2048];
  time_t acessoAte;
  int fioVivo, carregou, caiu;
  int ytCopiado;              // so o Drive: o YouTube do login antigo ja foi copiado
  unsigned geracao;           // muda a cada login, saida e queda do token
  volatile int cancelar;
} Conta;

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static Conta contas[LGD_N] = {
  [LGD_DRIVE]   = { .arq = "legadrive.txt",     .escopo = ESCOPO_DRIVE, .reg = "[legasync]",   .nome = "google drive" },
  [LGD_YOUTUBE] = { .arq = "ytconta-token.txt", .escopo = ESCOPO_YT,    .reg = "[legacytube]", .nome = "conta youtube" },
};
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

// Com a trava: o arquivo do token (so nesta TV; o LegaSync nao o leva).
static void gravarToken(Conta *k) {
  char t[sizeof k->refresh + sizeof k->escopos + 32];
  ytc_token_texto(k->refresh, k->escopos, k->ytCopiado, t, sizeof t);
  dados_gravar(k->arq, t);
}

// Arquivo: 1a linha o token de renovacao; 2a linha "scope <escopos>" (desde o
// YouTube). Arquivo antigo sem a 2a linha = o escopo do proprio login.
static void carregar(Conta *k) {
  char *t = dados_ler(k->arq), antes[sizeof k->refresh + sizeof k->escopos];
  pthread_mutex_lock(&mu);
  snprintf(antes, sizeof antes, "%s %s", k->refresh, k->escopos);
  ytc_token_ler(t, k->refresh, sizeof k->refresh, k->escopos, sizeof k->escopos, &k->ytCopiado);
  if (k->refresh[0] && !k->escopos[0]) snprintf(k->escopos, sizeof k->escopos, "%s", k->escopo);
  if (!k->fioVivo) k->estado = k->refresh[0] ? LGD_LIGADO : LGD_PARADO;
  { char depois[sizeof antes];
    snprintf(depois, sizeof depois, "%s %s", k->refresh, k->escopos);
    if (!k->carregou || strcmp(antes, depois)) k->geracao++; }   // ler de novo o mesmo nao e login novo
  k->carregou = 1;
  pthread_mutex_unlock(&mu);
  free(t);
}

// Uma vez por TV: o login antigo (Drive e YouTube juntos) da o mesmo token de
// renovacao ao YouTube, que passa a ter o seu arquivo. Desconectar um nao
// desconecta o outro; a marca no do Drive impede a copia de voltar.
static void migrarYoutube(void) {
  int fez = 0;
  pthread_mutex_lock(&mu);
  if (ytc_migrar_youtube(YT->refresh[0] != 0, DRIVE->refresh, DRIVE->escopos, DRIVE->ytCopiado) && !YT->fioVivo) {
    snprintf(YT->refresh, sizeof YT->refresh, "%s", DRIVE->refresh);
    snprintf(YT->escopos, sizeof YT->escopos, "%s", DRIVE->escopos);
    YT->acesso[0] = 0; YT->acessoAte = 0;
    YT->estado = LGD_LIGADO; YT->geracao++;
    gravarToken(YT);
    DRIVE->ytCopiado = 1;
    gravarToken(DRIVE);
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

void lgd_desconectar(int c) {
  Conta *k = conta(c);
  pthread_mutex_lock(&mu);
  k->refresh[0] = 0; k->escopos[0] = 0; k->acesso[0] = 0; k->acessoAte = 0; k->estado = LGD_PARADO; k->erro[0] = 0;
  k->geracao++;
  pthread_mutex_unlock(&mu);
  dados_apagar(k->arq);
  printf("%s %s desligado nesta TV\n", k->reg, k->nome); fflush(stdout);
}
void legadrive_desconectar(void) { lgd_desconectar(LGD_DRIVE); }

static char *postarForm(const char *url, const char *corpo, int *st);
static void codificar(const char *s, char *d, size_t n);

// REVOGAR NO GOOGLE (12/2026): o "Desconectar" dos Ajustes tambem tira o
// acesso da conta Google (POST /revoke com o token de renovacao), para o app
// nao ficar em "Apps com acesso a sua conta". Melhor esforco: num fio, sem
// esperar, falha ignorada; o token nunca vai para o registro. O Google revoga
// a AUTORIZACAO do cliente inteira (todos os escopos da conta), entao com a
// outra conta Google desta TV ainda ligada (mesmo cliente OAuth, talvez a
// mesma conta, ou o mesmo token copiado do login antigo) so esquece aqui.
static void *fioRevogar(void *a) {
  char *corpo = a;
  int st = 0;
  char *r = postarForm("https://oauth2.googleapis.com/revoke", corpo, &st);
  printf("[google] acesso revogado na conta: HTTP %d\n", r ? st : -1); fflush(stdout);
  free(r);
  memset(corpo, 0, strlen(corpo));
  free(corpo);
  return NULL;
}

void lgd_desconectar_revogar(int c) {
  Conta *k = conta(c), *outra = conta(c == LGD_YOUTUBE ? LGD_DRIVE : LGD_YOUTUBE);
  char r[sizeof k->refresh];
  int outraLigada;
  lgd_carregar_se_preciso(LGD_YOUTUBE);   // le os dois arquivos (a outra conta tambem)
  pthread_mutex_lock(&mu);
  snprintf(r, sizeof r, "%s", k->refresh);
  outraLigada = outra->refresh[0] != 0;
  pthread_mutex_unlock(&mu);
  lgd_desconectar(c);
  if (r[0] && !outraLigada) {
    size_t n = sizeof r * 3 + 16;
    char *corpo = malloc(n);
    pthread_t t;
    if (corpo) {
      memcpy(corpo, "token=", 7);
      codificar(r, corpo + 6, n - 6);
      if (pthread_create(&t, NULL, fioRevogar, corpo) == 0) pthread_detach(t);
      else { memset(corpo, 0, n); free(corpo); }
    }
  } else if (r[0]) { printf("%s %s: a outra conta google desta TV segue ligada, acesso mantido na conta\n", k->reg, k->nome); fflush(stdout); }
  memset(r, 0, sizeof r);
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

static int token(Conta *k, char *cab, size_t n) {
  char r[sizeof k->refresh], corpo[1600], id[256], sec[256], rc[1100], tok[2048] = "";
  int st = 0;
  double exp = 0;
  char *resp;
  pthread_mutex_lock(&mu);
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
      if (!strcmp(k->refresh, r) && strcmp(k->escopos, esc)) {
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
    if (!strcmp(k->refresh, r)) {   // um login novo no meio nao e derrubado
      k->refresh[0] = 0; k->escopos[0] = 0; k->acesso[0] = 0; k->acessoAte = 0;
      if (k->estado == LGD_LIGADO) k->estado = LGD_PARADO;
      k->caiu = 1; k->geracao++;
      dados_apagar(k->arq);
    }
    pthread_mutex_unlock(&mu);
  }
  free(resp);
  if (!tok[0]) return -1;
  pthread_mutex_lock(&mu);
  snprintf(k->acesso, sizeof k->acesso, "%s", tok);
  k->acessoAte = time(NULL) + (time_t)exp;
  snprintf(cab, n, "Authorization: Bearer %s", k->acesso);
  pthread_mutex_unlock(&mu);
  return 0;
}

static int pedirUma(Conta *k, const char *metodo, const char *url, const char *tipo, const char *corpo, RedeResposta *r) {
  char auth[2100], ct[160];
  const char *cab[3] = { auth, NULL, NULL };
  RedePedido p;
  if (token(k, auth, sizeof auth) < 0) return -1;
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
static int pedir(Conta *k, const char *metodo, const char *url, const char *tipo, const char *corpo, RedeResposta *r) {
  int st = pedirUma(k, metodo, url, tipo, corpo, r);
  if (st != 401) return st;
  pthread_mutex_lock(&mu); k->acesso[0] = 0; k->acessoAte = 0; pthread_mutex_unlock(&mu);
  rede_resposta_limpar(r);
  memset(r, 0, sizeof *r);
  return pedirUma(k, metodo, url, tipo, corpo, r);
}

int lgd_pedir(int c, const char *metodo, const char *url, const char *tipo, const char *corpo, RedeResposta *r) {
  return pedir(conta(c), metodo, url, tipo, corpo, r);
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
      // Um login novo SUBSTITUI o anterior desta conta (a outra nao muda).
      pthread_mutex_lock(&mu);
      snprintf(k->refresh, sizeof k->refresh, "%s", ref);
      snprintf(k->escopos, sizeof k->escopos, "%s", escR);
      snprintf(k->acesso, sizeof k->acesso, "%s", ac);
      k->acessoAte = time(NULL) + (time_t)exp;
      k->estado = LGD_LIGADO; k->erro[0] = 0;
      gravarToken(k);
      k->geracao++;
      pthread_mutex_unlock(&mu);
      printf("%s %s conectado\n", k->reg, k->nome); fflush(stdout);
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
  k->fioVivo = 1; k->cancelar = 0; k->estado = LGD_PEDINDO; k->codigo[0] = 0; k->urlVerif[0] = 0; k->erro[0] = 0;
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

// Primeiro arquivo (ou pasta) com a consulta `q`; id vazio = nao existe.
// 1 = o Drive respondeu.
static int achar(const char *q, char *id, size_t nid) {
  char qc[600], url[900];
  RedeResposta r;
  int st;
  id[0] = 0;
  codificar(q, qc, sizeof qc);
  snprintf(url, sizeof url, "https://www.googleapis.com/drive/v3/files?q=%s&fields=files(id)&orderBy=createdTime&pageSize=5", qc);
  memset(&r, 0, sizeof r);
  st = pedir(DRIVE, "GET", url, NULL, NULL, &r);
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

static int pasta(void) {
  RedeResposta r;
  int st;
  if (pastaId[0]) return 1;
  if (!achar("name = '" PASTA "' and mimeType = 'application/vnd.google-apps.folder' and trashed = false",
             pastaId, sizeof pastaId)) return 0;
  if (pastaId[0]) return 1;
  memset(&r, 0, sizeof r);
  st = pedir(DRIVE, "POST", "https://www.googleapis.com/drive/v3/files?fields=id", "application/json; charset=UTF-8",
             "{\"name\":\"" PASTA "\",\"mimeType\":\"application/vnd.google-apps.folder\"}", &r);
  if (st == 200) { char *t = texto(&r); if (t) js_texto(t, NULL, "id", pastaId, sizeof pastaId); free(t); }
  rede_resposta_limpar(&r);
  if (!pastaId[0]) { printf("[legasync] google drive: pasta nao criada (http %d)\n", st); fflush(stdout); }
  return pastaId[0] != 0;
}

static void nomeCopia(int perfil, char *nome, size_t n) {
  snprintf(nome, n, "legasync-livetv-p%d.json", perfil > 0 ? perfil : 1);
}

int legadrive_baixar(int perfil, char **remoto, char *id, size_t nid) {
  char nome[64], q[200], url[600];
  RedeResposta r;
  *remoto = NULL; id[0] = 0;
  if (!legadrive_ligado()) return 0;
  nomeCopia(perfil, nome, sizeof nome);
  snprintf(q, sizeof q, "name = '%s' and trashed = false", nome);
  if (!achar(q, id, nid)) return 0;
  if (!id[0]) return 1;                      // ainda nao ha copia: conversou, nada a trazer
  snprintf(url, sizeof url, "https://www.googleapis.com/drive/v3/files/%s?alt=media", id);
  memset(&r, 0, sizeof r);
  if (pedir(DRIVE, "GET", url, NULL, NULL, &r) != 200) { rede_resposta_limpar(&r); return 0; }
  *remoto = texto(&r);
  if (*remoto && (*remoto)[0] != '{') { free(*remoto); *remoto = NULL; }
  rede_resposta_limpar(&r);
  return 1;
}

int legadrive_enviar(int perfil, const char *id, const char *corpoJson) {
  char nome[64], url[600];
  RedeResposta r;
  int st;
  if (!legadrive_ligado() || !corpoJson) return 0;
  memset(&r, 0, sizeof r);
  if (id && id[0]) {
    snprintf(url, sizeof url, "https://www.googleapis.com/upload/drive/v3/files/%s?uploadType=media", id);
    st = pedir(DRIVE, "PATCH", url, "application/json; charset=UTF-8", corpoJson, &r);
  } else {
    size_t n = strlen(corpoJson) + 900;
    char *corpo;
    if (!pasta()) return 0;
    nomeCopia(perfil, nome, sizeof nome);
    if (!(corpo = malloc(n))) return 0;
    snprintf(corpo, n,
             "--nvlegasync\r\nContent-Type: application/json; charset=UTF-8\r\n\r\n"
             "{\"name\":\"%s\",\"parents\":[\"%s\"],\"mimeType\":\"application/json\"}\r\n"
             "--nvlegasync\r\nContent-Type: application/json; charset=UTF-8\r\n\r\n%s\r\n--nvlegasync--\r\n",
             nome, pastaId, corpoJson);
    st = pedir(DRIVE, "POST", "https://www.googleapis.com/upload/drive/v3/files?uploadType=multipart&fields=id",
               "multipart/related; boundary=nvlegasync", corpo, &r);
    free(corpo);
  }
  printf("[legasync] google drive: copia %s (http %d)\n", st == 200 ? "enviada" : "nao enviada", st);
  fflush(stdout);
  rede_resposta_limpar(&r);
  return st == 200;
}
