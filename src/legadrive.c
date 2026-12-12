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

#define ARQ_TOKEN "legadrive.txt"
// Drive (ver PASTA, abaixo) e YouTube (ytconta.h) no mesmo login: UMA conta
// Google por TV. O escopo "youtube" e aceito no fluxo de dispositivo.
#define ESCOPO_DRIVE "https://www.googleapis.com/auth/drive.file"
#define ESCOPO ESCOPO_DRIVE " https://www.googleapis.com/auth/youtube"
#define FALHA "Não foi possível agora. Tente novamente."

static pthread_mutex_t mu = PTHREAD_MUTEX_INITIALIZER;
static LgdEstado estado;
static char codigo[32], urlVerif[128], erro[160];
static char refresh[512];
static char escopos[400];          // o "scope" que o Google devolveu com o token
static char acesso[2048];
static time_t acessoAte;
static int fioVivo, carregou, caiu;
static unsigned geracao;           // muda a cada login, saida e queda do token
static volatile int cancelar;

int legadrive_disponivel(void) { return NV_GDRIVE_CLIENT_ID[0] != 0; }
int legadrive_ligado(void) { int r; pthread_mutex_lock(&mu); r = refresh[0] != 0; pthread_mutex_unlock(&mu); return r; }
LgdEstado legadrive_estado(void) { LgdEstado e; pthread_mutex_lock(&mu); e = estado; pthread_mutex_unlock(&mu); return e; }
const char *legadrive_codigo(void) { return codigo; }
const char *legadrive_url(void) { return urlVerif; }
const char *legadrive_erro(void) { return erro[0] ? erro : NULL; }

// legadrive.txt: 1a linha o token de renovacao; 2a linha "scope <escopos>"
// (desde o YouTube). Arquivo antigo sem a 2a linha = so o Drive.
void legadrive_carregar(void) {
  char *t = dados_ler(ARQ_TOKEN), antes[sizeof refresh + sizeof escopos];
  pthread_mutex_lock(&mu);
  snprintf(antes, sizeof antes, "%s %s", refresh, escopos);
  refresh[0] = 0; escopos[0] = 0;
  if (t) {
    size_t n = strcspn(t, "\r\n");
    const char *l2 = t + n;
    if (n < sizeof refresh) { memcpy(refresh, t, n); refresh[n] = 0; }
    while (*l2 == '\r' || *l2 == '\n') l2++;
    if (!strncmp(l2, "scope ", 6)) {
      size_t m = strcspn(l2 + 6, "\r\n");
      if (m < sizeof escopos) { memcpy(escopos, l2 + 6, m); escopos[m] = 0; }
    }
    if (refresh[0] && !escopos[0]) snprintf(escopos, sizeof escopos, "%s", ESCOPO_DRIVE);
  }
  estado = refresh[0] ? LGD_LIGADO : LGD_PARADO;
  { char depois[sizeof antes];
    snprintf(depois, sizeof depois, "%s %s", refresh, escopos);
    if (!carregou || strcmp(antes, depois)) geracao++; }   // ler de novo o mesmo nao e login novo
  carregou = 1;
  pthread_mutex_unlock(&mu);
  free(t);
}

void legadrive_carregar_se_preciso(void) {
  int c;
  pthread_mutex_lock(&mu); c = carregou; pthread_mutex_unlock(&mu);
  if (!c) legadrive_carregar();
}

// Com a trava: o arquivo do token (so nesta TV; o LegaSync nao o leva).
static void gravarToken(void) {
  char t[sizeof refresh + sizeof escopos + 16];
  snprintf(t, sizeof t, "%s\nscope %s\n", refresh, escopos);
  dados_gravar(ARQ_TOKEN, t);
}

int legadrive_tem_youtube(void) {
  int r;
  pthread_mutex_lock(&mu); r = refresh[0] && ytc_escopo_youtube(escopos); pthread_mutex_unlock(&mu);
  return r;
}
int legadrive_so_drive(void) {
  int r;
  pthread_mutex_lock(&mu); r = refresh[0] && !ytc_escopo_youtube(escopos); pthread_mutex_unlock(&mu);
  return r;
}
unsigned legadrive_geracao(void) { unsigned g; pthread_mutex_lock(&mu); g = geracao; pthread_mutex_unlock(&mu); return g; }
int legadrive_caiu(void) { int c; pthread_mutex_lock(&mu); c = caiu; caiu = 0; pthread_mutex_unlock(&mu); return c; }

void legadrive_desconectar(void) {
  pthread_mutex_lock(&mu);
  refresh[0] = 0; escopos[0] = 0; acesso[0] = 0; acessoAte = 0; estado = LGD_PARADO; erro[0] = 0;
  geracao++;
  pthread_mutex_unlock(&mu);
  dados_apagar(ARQ_TOKEN);
  printf("[legasync] conta google desligada nesta TV\n"); fflush(stdout);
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

static int token(char *cab, size_t n) {
  char r[sizeof refresh], corpo[1600], id[256], sec[256], rc[1100], tok[2048] = "";
  int st = 0;
  double exp = 0;
  char *resp;
  pthread_mutex_lock(&mu);
  if (acesso[0] && time(NULL) < acessoAte - 60) {
    snprintf(cab, n, "Authorization: Bearer %s", acesso);
    pthread_mutex_unlock(&mu);
    return 0;
  }
  snprintf(r, sizeof r, "%s", refresh);
  pthread_mutex_unlock(&mu);
  if (!r[0]) return -1;
  codificar(NV_GDRIVE_CLIENT_ID, id, sizeof id);
  codificar(NV_GDRIVE_CLIENT_SECRET, sec, sizeof sec);
  codificar(r, rc, sizeof rc);
  snprintf(corpo, sizeof corpo, "client_id=%s&client_secret=%s&refresh_token=%s&grant_type=refresh_token", id, sec, rc);
  resp = postarForm("https://oauth2.googleapis.com/token", corpo, &st);
  if (resp && st == 200) {
    char esc[sizeof escopos] = "";
    js_texto(resp, NULL, "access_token", tok, sizeof tok);
    exp = js_num(resp, NULL, "expires_in", 3600);
    // O Google diz o que este token vale: a pessoa pode ter tirado o YouTube
    // (ou o Drive) em myaccount.google.com. Mudou, grava.
    if (js_texto(resp, NULL, "scope", esc, sizeof esc) && esc[0]) {
      pthread_mutex_lock(&mu);
      if (!strcmp(refresh, r) && strcmp(escopos, esc)) {
        snprintf(escopos, sizeof escopos, "%s", esc);
        gravarToken();
        geracao++;
      }
      pthread_mutex_unlock(&mu);
    }
  }
  if (st == 400 && resp && strstr(resp, "invalid_grant")) {
    // Revogado, ou expirado (cliente OAuth em "Teste" expira em 7 dias).
    printf("[legasync] conta google: login vencido, conecte de novo nos Ajustes\n"); fflush(stdout);
    pthread_mutex_lock(&mu);
    if (!strcmp(refresh, r)) {   // um login novo no meio nao e derrubado
      refresh[0] = 0; escopos[0] = 0; acesso[0] = 0; acessoAte = 0;
      if (estado == LGD_LIGADO) estado = LGD_PARADO;
      caiu = 1; geracao++;
      dados_apagar(ARQ_TOKEN);
    }
    pthread_mutex_unlock(&mu);
  }
  free(resp);
  if (!tok[0]) return -1;
  pthread_mutex_lock(&mu);
  snprintf(acesso, sizeof acesso, "%s", tok);
  acessoAte = time(NULL) + (time_t)exp;
  snprintf(cab, n, "Authorization: Bearer %s", acesso);
  pthread_mutex_unlock(&mu);
  return 0;
}

static int pedirUma(const char *metodo, const char *url, const char *tipo, const char *corpo, RedeResposta *r) {
  char auth[2100], ct[160];
  const char *cab[3] = { auth, NULL, NULL };
  RedePedido p;
  if (token(auth, sizeof auth) < 0) return -1;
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
// derruba o login (legadrive_caiu).
static int pedir(const char *metodo, const char *url, const char *tipo, const char *corpo, RedeResposta *r) {
  int st = pedirUma(metodo, url, tipo, corpo, r);
  if (st != 401) return st;
  pthread_mutex_lock(&mu); acesso[0] = 0; acessoAte = 0; pthread_mutex_unlock(&mu);
  rede_resposta_limpar(r);
  memset(r, 0, sizeof *r);
  return pedirUma(metodo, url, tipo, corpo, r);
}

int legadrive_pedir(const char *metodo, const char *url, const char *tipo, const char *corpo, RedeResposta *r) {
  return pedir(metodo, url, tipo, corpo, r);
}

// --- login (fluxo de dispositivo) -------------------------------------------------
static void definir(LgdEstado e, const char *msg) {
  pthread_mutex_lock(&mu);
  estado = e;
  snprintf(erro, sizeof erro, "%s", msg ? msg : "");
  pthread_mutex_unlock(&mu);
}

static void *fluxo(void *u) {
  char corpo[1400], id[256], sec[256], esc[300], dev[512] = "";
  int st = 0;
  double intervalo = 5, expira = 600;
  char *r;
  time_t fimEm;
  (void)u;
  codificar(NV_GDRIVE_CLIENT_ID, id, sizeof id);
  codificar(NV_GDRIVE_CLIENT_SECRET, sec, sizeof sec);
  codificar(ESCOPO, esc, sizeof esc);
  snprintf(corpo, sizeof corpo, "client_id=%s&scope=%s", id, esc);
  r = postarForm("https://oauth2.googleapis.com/device/code", corpo, &st);
  if (!r || st != 200) {
    char ge[64] = "";
    if (r) js_texto(r, NULL, "error", ge, sizeof ge);   // so o codigo curto do Google, nunca o corpo
    printf("[legasync] google drive: pedido de codigo falhou http=%d erro=%s\n", st, ge[0] ? ge : "-");
    fflush(stdout);
    definir(LGD_ERRO, FALHA);
    free(r); goto fim;
  }
  pthread_mutex_lock(&mu);
  js_texto(r, NULL, "user_code", codigo, sizeof codigo);
  if (!js_texto(r, NULL, "verification_url", urlVerif, sizeof urlVerif))
    js_texto(r, NULL, "verification_uri", urlVerif, sizeof urlVerif);
  pthread_mutex_unlock(&mu);
  js_texto(r, NULL, "device_code", dev, sizeof dev);
  intervalo = js_num(r, NULL, "interval", 5);
  expira = js_num(r, NULL, "expires_in", 600);
  free(r);
  if (!dev[0] || !codigo[0]) { definir(LGD_ERRO, FALHA); goto fim; }
  definir(LGD_AGUARDANDO, NULL);
  { char dc[700]; codificar(dev, dc, sizeof dc);
    snprintf(corpo, sizeof corpo,
             "client_id=%s&client_secret=%s&device_code=%s&grant_type=urn%%3Aietf%%3Aparams%%3Aoauth%%3Agrant-type%%3Adevice_code",
             id, sec, dc); }
  fimEm = time(NULL) + (time_t)expira;
  while (!cancelar && time(NULL) < fimEm) {
    char e[64] = "";
    for (int k = 0; k < (int)(intervalo * 10) && !cancelar; k++) usleep(100000);
    if (cancelar) break;
    st = 0;
    r = postarForm("https://oauth2.googleapis.com/token", corpo, &st);
    if (r && st == 200) {
      char ref[sizeof refresh] = "", ac[2048] = "", escR[sizeof escopos] = "";
      double exp;
      int yt;
      js_texto(r, NULL, "refresh_token", ref, sizeof ref);
      js_texto(r, NULL, "access_token", ac, sizeof ac);
      // O que a pessoa liberou de fato: na tela de consentimento ela pode
      // desmarcar o YouTube (ou o Drive). Sem o campo, vale o que foi pedido.
      if (!js_texto(r, NULL, "scope", escR, sizeof escR) || !escR[0]) snprintf(escR, sizeof escR, "%s", ESCOPO);
      exp = js_num(r, NULL, "expires_in", 3600);
      free(r);
      if (!ref[0]) { definir(LGD_ERRO, FALHA); goto fim; }
      // Um login novo SUBSTITUI o anterior (o "Permitir YouTube" de uma TV
      // que so tinha o Drive passa por aqui sem desconectar antes).
      pthread_mutex_lock(&mu);
      snprintf(refresh, sizeof refresh, "%s", ref);
      snprintf(escopos, sizeof escopos, "%s", escR);
      snprintf(acesso, sizeof acesso, "%s", ac);
      acessoAte = time(NULL) + (time_t)exp;
      estado = LGD_LIGADO; erro[0] = 0;
      gravarToken();
      geracao++;
      yt = ytc_escopo_youtube(escopos);
      pthread_mutex_unlock(&mu);
      printf("[legasync] conta google conectada (youtube: %s)\n", yt ? "sim" : "nao"); fflush(stdout);
      goto fim;
    }
    if (r) js_texto(r, NULL, "error", e, sizeof e);
    free(r);
    if (!strcmp(e, "authorization_pending")) continue;
    if (!strcmp(e, "slow_down")) { intervalo += 5; continue; }
    if (!strcmp(e, "expired_token")) break;
    if (st == 0 || st >= 500) continue;
    printf("[legasync] google drive: login falhou http=%d erro=%s\n", st, e[0] ? e : "-"); fflush(stdout);
    definir(LGD_ERRO, FALHA);
    goto fim;
  }
  if (!cancelar) definir(LGD_ERRO, "o código expirou — OK pede outro");
fim:
  pthread_mutex_lock(&mu);
  if (cancelar && estado != LGD_LIGADO) estado = refresh[0] ? LGD_LIGADO : LGD_PARADO;
  fioVivo = 0;
  pthread_mutex_unlock(&mu);
  return NULL;
}

void legadrive_comecar(void) {
  pthread_t f;
  if (!legadrive_disponivel()) { definir(LGD_ERRO, "indisponível nesta versão"); return; }
  pthread_mutex_lock(&mu);
  if (fioVivo) { pthread_mutex_unlock(&mu); return; }
  fioVivo = 1; cancelar = 0; estado = LGD_PEDINDO; codigo[0] = 0; urlVerif[0] = 0; erro[0] = 0;
  pthread_mutex_unlock(&mu);
  if (pthread_create(&f, NULL, fluxo, NULL) == 0) pthread_detach(f);
  else { pthread_mutex_lock(&mu); fioVivo = 0; estado = LGD_ERRO; pthread_mutex_unlock(&mu); }
}

void legadrive_cancelar(void) {
  cancelar = 1;
  pthread_mutex_lock(&mu);
  if (estado != LGD_LIGADO) estado = refresh[0] ? LGD_LIGADO : LGD_PARADO;
  pthread_mutex_unlock(&mu);
}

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
  st = pedir("GET", url, NULL, NULL, &r);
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
  st = pedir("POST", "https://www.googleapis.com/drive/v3/files?fields=id", "application/json; charset=UTF-8",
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
  if (pedir("GET", url, NULL, NULL, &r) != 200) { rede_resposta_limpar(&r); return 0; }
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
    st = pedir("PATCH", url, "application/json; charset=UTF-8", corpoJson, &r);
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
    st = pedir("POST", "https://www.googleapis.com/upload/drive/v3/files?uploadType=multipart&fields=id",
               "multipart/related; boundary=nvlegasync", corpo, &r);
    free(corpo);
  }
  printf("[legasync] google drive: copia %s (http %d)\n", st == 200 ? "enviada" : "nao enviada", st);
  fflush(stdout);
  rede_resposta_limpar(&r);
  return st == 200;
}
