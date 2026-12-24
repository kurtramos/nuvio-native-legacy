// Ver ltcoment.h.
#include "ltcoment.h"
#include "legacytube.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define POR_PAGINA 40

typedef struct { int estado, n, aberta; LtpComent v[LTCOM_RESP]; } Resp;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static LtpComent coms[LTCOM_MAX];
static Resp *resp[LTCOM_MAX];           // so dos comentarios que a pessoa abriu
static struct { int estado, n, mais, desligados, carregando, ger; long long total; char id[24]; } com = { .total = -1 };

typedef struct { char id[24], rid[64]; int mais, ger, i; } Pedido;

static void *fioComent(void *a) {
  Pedido *p = a;
  char arg[48], *json;
  LtpComent *tmp = calloc(POR_PAGINA, sizeof *tmp);
  long long total = -1;
  int mais = 0, desl = 0, n;
  snprintf(arg, sizeof arg, "%s|%d", p->id, p->mais ? 1 : 0);
  json = legacytube_chamar("comentarios", arg);
  n = tmp ? ltp_ler_comentarios(json, tmp, POR_PAGINA, &total, &mais, &desl) : -1;
  pthread_mutex_lock(&trava);
  if (p->ger == com.ger) {
    com.carregando = 0;
    if (n < 0) { if (!p->mais) com.estado = LTCOM_ERRO; }
    else {
      for (int i = 0; i < n && com.n < LTCOM_MAX; i++) coms[com.n++] = tmp[i];
      com.estado = LTCOM_PRONTO; com.mais = mais && com.n < LTCOM_MAX; com.desligados = desl;
      if (total >= 0) com.total = total;
    }
  }
  pthread_mutex_unlock(&trava);
  printf("[legacytube] comentarios %s%s: %d\n", p->id, p->mais ? " (mais)" : "", n);
  fflush(stdout);
  free(json); free(tmp); free(p);
  return NULL;
}

static void *fioRespostas(void *a) {
  Pedido *p = a;
  char arg[96], *json;
  LtpComent *tmp = calloc(LTCOM_RESP, sizeof *tmp);
  long long total;
  int mais, desl, n;
  snprintf(arg, sizeof arg, "%s|%s", p->id, p->rid);
  json = legacytube_chamar("respostas", arg);
  n = tmp ? ltp_ler_comentarios(json, tmp, LTCOM_RESP, &total, &mais, &desl) : -1;
  pthread_mutex_lock(&trava);
  if (p->ger == com.ger && resp[p->i]) {
    Resp *r = resp[p->i];
    if (n > 0) memcpy(r->v, tmp, sizeof *tmp * (size_t)n);
    r->n = n > 0 ? n : 0;
    r->estado = n < 0 ? LTCOM_ERRO : LTCOM_PRONTO;
  }
  pthread_mutex_unlock(&trava);
  printf("[legacytube] respostas %s: %d\n", p->id, n);
  fflush(stdout);
  free(json); free(tmp); free(p);
  return NULL;
}

// Com a trava na mao: os dois pedidos saem por aqui. 0 = nao deu para comecar.
static int disparar(void *(*fio)(void *), int mais, int i) {
  Pedido *p = calloc(1, sizeof *p);
  pthread_t t;
  if (!p) return 0;
  snprintf(p->id, sizeof p->id, "%s", com.id);
  p->mais = mais; p->ger = com.ger; p->i = i;
  if (i >= 0) snprintf(p->rid, sizeof p->rid, "%s", coms[i].rid);
  if (pthread_create(&t, NULL, fio, p) != 0) { free(p); return 0; }
  pthread_detach(t);
  return 1;
}

static void pedirPagina(int mais) {   // com a trava
  if (com.carregando || !com.id[0]) return;
  com.carregando = 1;
  if (!mais) com.estado = LTCOM_LENDO;
  if (!disparar(fioComent, mais, -1)) { com.carregando = 0; if (!mais) com.estado = LTCOM_ERRO; }
}

void ltcom_video(const char *id) {
  if (!id) id = "";
  pthread_mutex_lock(&trava);
  if (strcmp(com.id, id)) {
    com.ger++; com.n = 0; com.estado = LTCOM_NADA; com.mais = com.carregando = com.desligados = 0; com.total = -1;
    snprintf(com.id, sizeof com.id, "%s", id);
    for (int i = 0; i < LTCOM_MAX; i++) { free(resp[i]); resp[i] = NULL; }
    pedirPagina(0);
  }
  pthread_mutex_unlock(&trava);
}

void ltcom_estado(LtcEstado *e) {
  pthread_mutex_lock(&trava);
  e->estado = com.estado; e->n = com.n; e->mais = com.mais; e->desligados = com.desligados;
  e->carregando = com.carregando; e->total = com.total;
  pthread_mutex_unlock(&trava);
}

void ltcom_mais(void) {
  pthread_mutex_lock(&trava);
  if (com.estado == LTCOM_ERRO) pedirPagina(0);
  else if (com.estado == LTCOM_PRONTO && com.mais) pedirPagina(1);
  pthread_mutex_unlock(&trava);
}

const LtpComent *ltcom_item(int i) { return i >= 0 && i < LTCOM_MAX ? &coms[i] : NULL; }

int ltcom_respostas_aberta(int i) {
  int r;
  if (i < 0 || i >= LTCOM_MAX) return 0;
  pthread_mutex_lock(&trava);
  r = resp[i] && resp[i]->aberta;
  pthread_mutex_unlock(&trava);
  return r;
}

void ltcom_respostas_alternar(int i) {
  pthread_mutex_lock(&trava);
  if (i >= 0 && i < com.n && coms[i].rid[0]) {
    if (!resp[i]) resp[i] = calloc(1, sizeof *resp[i]);
    if (resp[i]) {
      Resp *r = resp[i];
      r->aberta = !r->aberta;
      // Fechou e abriu depois de um erro: tenta de novo.
      if (r->aberta && (r->estado == LTCOM_NADA || r->estado == LTCOM_ERRO)) {
        r->estado = LTCOM_LENDO;
        if (!disparar(fioRespostas, 0, i)) r->estado = LTCOM_ERRO;
      }
    }
  }
  pthread_mutex_unlock(&trava);
}

int ltcom_respostas(int i, const LtpComent **v, int *n) {
  int e = LTCOM_NADA;
  *v = NULL; *n = 0;
  if (i < 0 || i >= LTCOM_MAX) return e;
  pthread_mutex_lock(&trava);
  if (resp[i]) { e = resp[i]->estado; *v = resp[i]->v; *n = resp[i]->n; }
  pthread_mutex_unlock(&trava);
  return e;
}
