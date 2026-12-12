// Ver lmletra.h. A rede e o cache da letra; a parte pura esta em lmletra_texto.c.
#include "lmletra.h"
#include "rede.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// O app se identifica, sem nada da pessoa (o LRCLIB pede um User-Agent proprio).
#define LML_UA "User-Agent: NuvioLegacy (https://github.com/kurtramos/nuvio-native-legacy)"

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
  char id[24];
  int estado, ger;
  Uint32 quando;      // do pedido (a falha de rede tenta de novo depois de 1 min)
  unsigned uso;       // a mais antiga sai primeiro
  LmLetra letra;      // so o fio da tela mexe
  LmLetra chegou;     // o fio da rede deixa aqui (com `chegouEstado`)
  int chegouEstado;
} Entrada;

static Entrada cache[LML_CACHE];
static unsigned relogio;
static int geracao;

typedef struct { char id[24], titulo[200], canal[100]; double dur; int ger; } Pedido;

static char *baixar(const char *url) {
  const char *cab[] = { LML_UA, "Accept: application/json", NULL };
  return rede_baixar_com(url, 10, cab);
}

static void *fioLetra(void *a) {
  Pedido *p = a;
  char tit[200], art[100], ct[400], ca[220], url[1100];
  char *r;
  LmLetra le;
  int achou = 0, respondeu = 0;
  memset(&le, 0, sizeof le);
  lmletra_limpar(p->titulo, p->canal, tit, sizeof tit, art, sizeof art);
  lmletra_url_cod(tit, ct, sizeof ct);
  lmletra_url_cod(art, ca, sizeof ca);
  // 1) A resposta exata: titulo, artista e duracao (o LRCLIB aceita 2 s de folga).
  if (art[0] && p->dur > 0) {
    snprintf(url, sizeof url, "https://lrclib.net/api/get?track_name=%s&artist_name=%s&duration=%ld", ct, ca,
             (long)(p->dur + 0.5));
    if ((r = baixar(url))) { respondeu = 1; achou = lmletra_ler(r, NULL, &le); free(r); }
  }
  // 2) A busca por titulo e artista; 3) por texto livre. A duracao escolhe.
  for (int i = 0; i < 2 && !achou; i++) {
    const char *o, *f;
    if (i == 0) {
      if (!art[0]) continue;
      snprintf(url, sizeof url, "https://lrclib.net/api/search?track_name=%s&artist_name=%s", ct, ca);
    } else {
      char q[600], cq[1000];
      snprintf(q, sizeof q, "%s %s", tit, art);
      lmletra_url_cod(q, cq, sizeof cq);
      snprintf(url, sizeof url, "https://lrclib.net/api/search?q=%s", cq);
    }
    if (!(r = baixar(url))) continue;
    respondeu = 1;
    if ((o = lmletra_escolher(r, p->dur, &f))) achou = lmletra_ler(o, f, &le);
    free(r);
  }
  printf("[legacymusic] letra %s: %s\n", p->id,
         achou ? (le.sincronizada ? "sincronizada" : "simples") : respondeu ? "nao encontrada" : "sem resposta");
  fflush(stdout);
  pthread_mutex_lock(&trava);
  { int guardou = 0;
    for (int i = 0; i < LML_CACHE; i++) {
      Entrada *e = &cache[i];
      if (e->ger == p->ger && !strcmp(e->id, p->id) && e->estado == LML_BUSCANDO) {
        lmletra_liberar(&e->chegou);
        e->chegou = le;
        e->chegouEstado = achou ? LML_PRONTA : respondeu ? LML_SEM : LML_ERRO;
        guardou = 1;
        break;
      }
    }
    if (!guardou) lmletra_liberar(&le); }
  pthread_mutex_unlock(&trava);
  free(p);
  return NULL;
}

// A entrada de `id` (com o que o fio deixou ja aplicado), ou NULL. Com a trava.
static Entrada *achar(const char *id) {
  for (int i = 0; i < LML_CACHE; i++) {
    Entrada *e = &cache[i];
    if (!e->id[0] || strcmp(e->id, id)) continue;
    if (e->chegouEstado) {
      lmletra_liberar(&e->letra);
      e->letra = e->chegou;
      memset(&e->chegou, 0, sizeof e->chegou);
      e->estado = e->chegouEstado;
      e->chegouEstado = 0;
    }
    return e;
  }
  return NULL;
}

void lmletra_pedir(const char *id, const char *titulo, const char *canal, double dur) {
  Entrada *e;
  Pedido *p;
  pthread_t t;
  Uint32 agora = SDL_GetTicks();
  if (!id || !id[0] || !titulo || !titulo[0]) return;
  pthread_mutex_lock(&trava);
  e = achar(id);
  if (e && (e->estado != LML_ERRO || agora - e->quando < 60u * 1000u)) {
    e->uso = ++relogio;
    pthread_mutex_unlock(&trava);
    return;
  }
  if (!e) {   // a mais antiga que nao esta buscando da o lugar
    for (int i = 0; i < LML_CACHE; i++) {
      Entrada *c = &cache[i];
      if (c->estado == LML_BUSCANDO) continue;
      if (!e || !c->id[0] || (e->id[0] && c->uso < e->uso)) e = c;
      if (!c->id[0]) break;
    }
    if (!e) { pthread_mutex_unlock(&trava); return; }   // todas buscando: na proxima
    lmletra_liberar(&e->letra);
    lmletra_liberar(&e->chegou);
    e->chegouEstado = 0;
    snprintf(e->id, sizeof e->id, "%s", id);
  }
  e->estado = LML_BUSCANDO;
  e->ger = ++geracao;
  e->quando = agora;
  e->uso = ++relogio;
  p = calloc(1, sizeof *p);
  if (!p) { e->estado = LML_ERRO; pthread_mutex_unlock(&trava); return; }
  snprintf(p->id, sizeof p->id, "%s", id);
  snprintf(p->titulo, sizeof p->titulo, "%s", titulo);
  snprintf(p->canal, sizeof p->canal, "%s", canal ? canal : "");
  p->dur = dur;
  p->ger = e->ger;
  pthread_mutex_unlock(&trava);
  if (pthread_create(&t, NULL, fioLetra, p) != 0) {
    free(p);
    pthread_mutex_lock(&trava);
    if ((e = achar(id)) && e->estado == LML_BUSCANDO) e->estado = LML_ERRO;
    pthread_mutex_unlock(&trava);
    return;
  }
  pthread_detach(t);
}

int lmletra_estado(const char *id) {
  Entrada *e;
  int s;
  if (!id || !id[0]) return LML_NADA;
  pthread_mutex_lock(&trava);
  e = achar(id);
  s = e ? e->estado : LML_NADA;
  pthread_mutex_unlock(&trava);
  return s;
}

const LmLetra *lmletra_de(const char *id) {
  Entrada *e;
  const LmLetra *l = NULL;
  if (!id || !id[0]) return NULL;
  pthread_mutex_lock(&trava);
  e = achar(id);
  if (e && e->estado == LML_PRONTA && e->letra.n > 0) l = &e->letra;
  pthread_mutex_unlock(&trava);
  return l;
}
