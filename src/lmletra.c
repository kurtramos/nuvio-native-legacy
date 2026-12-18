// Ver lmletra.h. A rede e o cache da letra; a parte pura esta em lmletra_texto.c.
#include "lmletra.h"
#include "ajustes.h"
#include "js.h"
#include "lmusica.h"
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
  int estado, ger, fontes;   // fontes: ajustes_lm_letras() do pedido
  Uint32 quando;      // do pedido (a falha de rede tenta de novo depois de 1 min)
  unsigned uso;       // a mais antiga sai primeiro
  LmLetra letra;      // so o fio da tela mexe
  LmLetra chegou;     // o fio da rede deixa aqui (com `chegouEstado`)
  int chegouEstado;
} Entrada;

static Entrada cache[LML_CACHE];
static unsigned relogio;
static int geracao;

typedef struct { char id[24], titulo[200], canal[100]; double dur; int ger, fontes; } Pedido;
enum { F_SINC = 1, F_SIMPLES = 2, F_YT = 4 };

// O objeto do LRCLIB tem letra simples e ela ficou para depois do YouTube?
static int temSimples(const char *ini, const char *fim, int fontes) {
  LmLetra t;
  int ok;
  if (!(fontes & F_SIMPLES) || !(fontes & F_YT)) return 0;
  ok = lmletra_ler_fontes(ini, fim, &t, 0, 1);
  lmletra_liberar(&t);
  return ok;
}

// As legendas feitas por gente do proprio video (LegacyTube.kt "letraYoutube").
static int letraYoutube(const char *id, LmLetra *le, int *respondeu) {
  char *json = lmus_kotlin("letraYoutube", id), *vtt;
  const char *v;
  int ok = 0;
  if (!json) return 0;
  *respondeu = 1;
  v = js_valor_raiz_em(json, json + strlen(json), "vtt");
  if (v && *v == '"' && (vtt = malloc(strlen(v) + 1))) {
    if (js_cadeia_exata(v, vtt, strlen(v) + 1)) ok = lmletra_de_vtt(vtt, le);
    free(vtt);
  }
  free(json);
  return ok;
}

static char *baixar(const char *url) {
  const char *cab[] = { LML_UA, "Accept: application/json", NULL };
  return rede_baixar_com(url, 10, cab);
}

static void *fioLetra(void *a) {
  Pedido *p = a;
  char tit[200], art[100], ct[400], ca[220], url[1100];
  char *r;
  LmLetra le;
  int achou = 0, respondeu = 0, lrclib = (p->fontes & (F_SINC | F_SIMPLES)) != 0;
  // Uma letra simples do LRCLIB guardada para depois da legenda do YouTube.
  char *simplesObj = NULL;
  memset(&le, 0, sizeof le);
  lmletra_limpar(p->titulo, p->canal, tit, sizeof tit, art, sizeof art);
  lmletra_url_cod(tit, ct, sizeof ct);
  lmletra_url_cod(art, ca, sizeof ca);
  // 1) A resposta exata: titulo, artista e duracao (o LRCLIB aceita 2 s de folga).
  if (lrclib && art[0] && p->dur > 0) {
    snprintf(url, sizeof url, "https://lrclib.net/api/get?track_name=%s&artist_name=%s&duration=%ld", ct, ca,
             (long)(p->dur + 0.5));
    if ((r = baixar(url))) {
      respondeu = 1;
      achou = lmletra_ler_fontes(r, NULL, &le, p->fontes & F_SINC, (p->fontes & F_SIMPLES) && !(p->fontes & F_YT));
      // So a simples aqui e o YouTube tambem vale: a legenda (com tempo) vem antes.
      if (!achou && temSimples(r, NULL, p->fontes)) simplesObj = r; else free(r);
    }
  }
  // 2) A busca por titulo e artista; 3) por texto livre. A duracao escolhe.
  for (int i = 0; i < 2 && !achou && lrclib && !simplesObj; i++) {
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
    if ((o = lmletra_escolher(r, p->dur, &f))) {
      achou = lmletra_ler_fontes(o, f, &le, p->fontes & F_SINC, (p->fontes & F_SIMPLES) && !(p->fontes & F_YT));
      if (!achou && !simplesObj && temSimples(o, f, p->fontes)) {
        size_t t = (size_t)(f - o);
        if ((simplesObj = malloc(t + 1))) { memcpy(simplesObj, o, t); simplesObj[t] = 0; }
      }
    }
    free(r);
  }
  // A legenda do YouTube (com tempo) e, por ultimo, a letra simples do LRCLIB.
  if (!achou && (p->fontes & F_YT) && strncmp(p->id, "loc:", 4) && strncmp(p->id, "sub:", 4))
    achou = letraYoutube(p->id, &le, &respondeu);
  if (!achou && simplesObj) achou = lmletra_ler_fontes(simplesObj, NULL, &le, 0, 1);
  free(simplesObj);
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
  int fontes = ajustes_lm_letras();
  if (!id || !id[0] || !titulo || !titulo[0]) return;
  pthread_mutex_lock(&trava);
  e = achar(id);
  if (e && e->fontes == fontes && e->estado != LML_BUSCANDO && !fontes) { e->uso = ++relogio; pthread_mutex_unlock(&trava); return; }
  if (e && e->fontes == fontes && (e->estado != LML_ERRO || agora - e->quando < 60u * 1000u)) {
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
  e->fontes = fontes;
  if (!fontes) {   // todas as fontes desligadas: "sem letra", sem rede
    lmletra_liberar(&e->letra);
    e->estado = LML_SEM;
    pthread_mutex_unlock(&trava);
    return;
  }
  p = calloc(1, sizeof *p);
  if (!p) { e->estado = LML_ERRO; pthread_mutex_unlock(&trava); return; }
  snprintf(p->id, sizeof p->id, "%s", id);
  snprintf(p->titulo, sizeof p->titulo, "%s", titulo);
  snprintf(p->canal, sizeof p->canal, "%s", canal ? canal : "");
  p->dur = dur;
  p->ger = e->ger;
  p->fontes = fontes;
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
