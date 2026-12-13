// Ver ltdearrow.h.
#include "ltdearrow.h"
#include "ltfiltro.h"
#include "rede.h"
#include "tex_cache.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DA_CACHE 512   // potencia de 2; esvazia inteiro quando passa de 3/4
#define DA_FILA  48

enum { DA_VAZIO = 0, DA_PEDIDO, DA_PRONTO };

typedef struct {
  char id[24];
  int estado, tem;            // tem: bits de ltf_dearrow_ler (1 titulo, 2 capa)
  char titulo[200];
  char capa[160];
} DaEntrada;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static DaEntrada cache[DA_CACHE];
static char fila[DA_FILA][24];
static int filaIni, filaN, fioVivo, nCache;

static unsigned hashId(const char *s) {
  unsigned h = 2166136261u;
  for (; *s; s++) { h ^= (unsigned char)*s; h *= 16777619u; }
  return h & (DA_CACHE - 1);
}

// Enderecamento aberto: a posicao do id ou a vazia onde ele entraria (NULL so
// com a tabela cheia, o que o esvaziar a 3/4 evita). Ja na trava.
static DaEntrada *achar(const char *id) {
  unsigned h = hashId(id);
  for (int k = 0; k < DA_CACHE; k++) {
    DaEntrada *e = &cache[(h + (unsigned)k) & (DA_CACHE - 1)];
    if (!e->id[0] || !strcmp(e->id, id)) return e;
  }
  return NULL;
}

static void *fio(void *a) {
  (void)a;
  for (;;) {
    char id[24], q[160], tit[200] = "", capa[160] = "";
    double tempo = -1.0;
    int tem;
    char *json;
    pthread_mutex_lock(&trava);
    if (!filaN) { fioVivo = 0; pthread_mutex_unlock(&trava); return NULL; }
    snprintf(id, sizeof id, "%s", fila[filaIni]);
    filaIni = (filaIni + 1) % DA_FILA; filaN--;
    pthread_mutex_unlock(&trava);
    snprintf(q, sizeof q, "https://sponsor.ajay.app/api/branding?videoID=%s", id);
    json = rede_baixar(q, 6);
    tem = ltf_dearrow_ler(json, tit, sizeof tit, &tempo);
    free(json);
    if (tem & 2) ltf_dearrow_capa_url(id, tempo, capa, sizeof capa);
    pthread_mutex_lock(&trava);
    { DaEntrada *e = achar(id);
      // O cache pode ter sido esvaziado enquanto este baixava.
      if (e && e->id[0]) {
        e->estado = DA_PRONTO; e->tem = tem;
        snprintf(e->titulo, sizeof e->titulo, "%s", tit);
        snprintf(e->capa, sizeof e->capa, "%s", capa);
      } }
    pthread_mutex_unlock(&trava);
  }
}

// Ja na trava. A fila tem lugar (quem chama conferiu).
static void pedir(const char *id) {
  snprintf(fila[(filaIni + filaN) % DA_FILA], sizeof fila[0], "%s", id);
  filaN++;
  if (!fioVivo) {
    pthread_t t;
    fioVivo = 1;
    // Sem fio agora: a fila espera o proximo pedido tentar de novo.
    if (pthread_create(&t, NULL, fio, NULL) != 0) { fioVivo = 0; return; }
    pthread_detach(t);
  }
}

void ltda_aplicar(LtItem *v, int n, int titulos, int capas) {
  if (!v || n <= 0 || (!titulos && !capas)) return;
  pthread_mutex_lock(&trava);
  for (int i = 0; i < n; i++) {
    DaEntrada *e;
    if (!v[i].id[0] || strlen(v[i].id) >= sizeof e->id || v[i].vivo) continue;
    e = achar(v[i].id);
    if (!e) continue;
    if (!e->id[0]) {
      if (filaN >= DA_FILA) continue;   // fila cheia: pede na proxima copia da tela
      // Muito video visto nesta sessao: comeca de novo (os da tela voltam a
      // ser pedidos aos poucos; o original vale enquanto isso).
      if (nCache >= DA_CACHE * 3 / 4) {
        memset(cache, 0, sizeof cache); nCache = 0;
        e = achar(v[i].id);
      }
      nCache++;
      memset(e, 0, sizeof *e);
      snprintf(e->id, sizeof e->id, "%s", v[i].id);
      e->estado = DA_PEDIDO;
      pedir(v[i].id);
      continue;
    }
    if (e->estado != DA_PRONTO) continue;
    if (titulos && (e->tem & 1)) snprintf(v[i].titulo, sizeof v[i].titulo, "%s", e->titulo);
    if (capas && (e->tem & 2) && e->capa[0] && !tex_falhou(e->capa)) snprintf(v[i].capa, sizeof v[i].capa, "%s", e->capa);
  }
  pthread_mutex_unlock(&trava);
}
