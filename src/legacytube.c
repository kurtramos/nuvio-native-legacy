// Ver legacytube.h.
#include "legacytube.h"
#include "catalogo.h"
#include "idioma.h"
#include "ilha.h"
#include "js.h"
#include "player.h"
#include "rede.h"
#include "video.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef NV_ANDROID
#include <SDL2/SDL.h>
#include <jni.h>
#endif

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static LtItem itens[LT_MAX_ITENS];
static int nItens, estado, geracao;
static char erroTxt[200];

// O que o fio de resolucao entrega ao fio da tela.
static struct {
  int pronto, falhou, resolvendo, modo;
  char id[24], url[2048], ua[400], titulo[200], canal[100], capa[600], detalhe[48];
  long duracao;
  LtTrecho trechos[LT_MAX_TRECHOS];
  int nTrechos;
} pend;

// A reproducao em curso (fio da tela).
static struct {
  char url[2048];
  LtTrecho trechos[LT_MAX_TRECHOS];
  int nTrechos, viuAberto;
  unsigned pulados;
} atual;

int legacytube_disponivel(void) {
#ifdef NV_ANDROID
  return 1;
#else
  return 0;
#endif
}

#ifdef NV_ANDROID
// NuvioActivity.legacyTube(acao, arg): JSON em byte[] (UTF-8 inteiro).
static char *chamarKotlin(const char *acao, const char *arg) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = env ? (jobject)SDL_AndroidGetActivity() : NULL;
  jclass cls = NULL;
  jmethodID m = NULL;
  jbyteArray jr = NULL;
  char *r = NULL;
  if (!env || !act) return NULL;
  cls = (*env)->GetObjectClass(env, act);
  if (cls) m = (*env)->GetMethodID(env, cls, "legacyTube", "(Ljava/lang/String;Ljava/lang/String;)[B");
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
#else
static char *chamarKotlin(const char *acao, const char *arg) { (void)acao; (void)arg; return NULL; }
#endif

// --- busca ------------------------------------------------------------------
typedef struct { int ger, modo; char consulta[200]; } Pedido;

static void *fioBusca(void *a) {
  Pedido *p = a;
  const char *acao = p->consulta[0] ? (p->modo == LT_MUSICA ? "buscarMusica" : "buscar")
                                    : (p->modo == LT_MUSICA ? "inicioMusica" : "inicio");
  char *json = chamarKotlin(acao, p->consulta), e[200] = "";
  LtItem *lido = calloc(LT_MAX_ITENS, sizeof *lido);
  int n = lido ? legacytube_ler_itens(json, lido, LT_MAX_ITENS, e, sizeof e) : -1;
  pthread_mutex_lock(&trava);
  if (p->ger == geracao) {
    if (n >= 0) { memcpy(itens, lido, sizeof *lido * (size_t)n); nItens = n; estado = LT_PRONTO; }
    else { estado = LT_ERRO; snprintf(erroTxt, sizeof erroTxt, "%s", e[0] ? e : "sem resposta"); }
  }
  pthread_mutex_unlock(&trava);
  printf("[legacytube] %s: %d item(ns)%s%s\n", acao, n, n < 0 ? " erro=" : "", n < 0 ? e : "");
  fflush(stdout);
  free(lido); free(json); free(p);
  return NULL;
}

void legacytube_buscar(int modo, const char *consulta) {
  Pedido *p = calloc(1, sizeof *p);
  pthread_t t;
  if (!p) return;
  pthread_mutex_lock(&trava);
  p->ger = ++geracao;
  estado = LT_CARREGANDO; nItens = 0; erroTxt[0] = 0;
  pthread_mutex_unlock(&trava);
  p->modo = modo;
  snprintf(p->consulta, sizeof p->consulta, "%s", consulta ? consulta : "");
  if (!legacytube_disponivel()) {
    pthread_mutex_lock(&trava); estado = LT_ERRO; snprintf(erroTxt, sizeof erroTxt, "android"); pthread_mutex_unlock(&trava);
    free(p); return;
  }
  if (pthread_create(&t, NULL, fioBusca, p) != 0) { free(p); pthread_mutex_lock(&trava); estado = LT_ERRO; pthread_mutex_unlock(&trava); return; }
  pthread_detach(t);
}

int legacytube_estado(void) { int e; pthread_mutex_lock(&trava); e = estado; pthread_mutex_unlock(&trava); return e; }
int legacytube_itens(LtItem *out, int max) {
  int n;
  pthread_mutex_lock(&trava);
  n = nItens < max ? nItens : max;
  memcpy(out, itens, sizeof *out * (size_t)n);
  pthread_mutex_unlock(&trava);
  return n;
}
const char *legacytube_erro(void) { return erroTxt; }

// --- tocar ------------------------------------------------------------------
typedef struct { int modo; LtItem it; } Tocar;

static void textoJson(const char *json, const char *chave, char *dst, size_t n);

static void *fioTocar(void *a) {
  Tocar *t = a;
  char *json = chamarKotlin(t->modo == LT_MUSICA ? "resolverMusica" : "resolver", t->it.id);
  char url[2048] = "", ua[400] = "", e[200] = "", modo[48] = "", tit[200] = "", canal[100] = "", capa[600] = "";
  LtTrecho tr[LT_MAX_TRECHOS];
  int nTr = 0;
  long dur = 0;
  if (json) {
    textoJson(json, "erro", e, sizeof e);
    textoJson(json, "url", url, sizeof url);
    textoJson(json, "ua", ua, sizeof ua);
    textoJson(json, "modo", modo, sizeof modo);
    textoJson(json, "titulo", tit, sizeof tit);
    textoJson(json, "canal", canal, sizeof canal);
    textoJson(json, "capa", capa, sizeof capa);
    { const char *d = strstr(json, "\"duracao\":"); if (d) dur = strtol(d + 10, NULL, 10); }
  }
  // SPONSORBLOCK: so os trechos que valem pular sem perguntar. Musica: o
  // trecho sem musica (conversa no clipe). 404 = o video nao tem trechos.
  if (url[0] && !e[0]) {
    char q[400], *sb;
    snprintf(q, sizeof q, "https://sponsor.ajay.app/api/skipSegments?videoID=%s&categories=%s", t->it.id,
             t->modo == LT_MUSICA ? "%5B%22music_offtopic%22%2C%22sponsor%22%5D"
                                  : "%5B%22sponsor%22%2C%22selfpromo%22%2C%22interaction%22%5D");
    sb = rede_baixar(q, 8);
    nTr = legacytube_ler_trechos(sb, tr, LT_MAX_TRECHOS);
    free(sb);
  }
  printf("[legacytube] resolver %s: %s%s, %d trecho(s) do SponsorBlock\n", t->it.id,
         url[0] && !e[0] ? modo : "falhou: ", url[0] && !e[0] ? "" : (e[0] ? e : "sem resposta"), nTr);
  fflush(stdout);
  pthread_mutex_lock(&trava);
  pend.resolvendo = 0;
  if (url[0] && !e[0]) {
    pend.pronto = 1; pend.falhou = 0; pend.modo = t->modo;
    snprintf(pend.id, sizeof pend.id, "%s", t->it.id);
    snprintf(pend.url, sizeof pend.url, "%s", url);
    snprintf(pend.ua, sizeof pend.ua, "%s", ua);
    snprintf(pend.titulo, sizeof pend.titulo, "%s", tit[0] ? tit : t->it.titulo);
    snprintf(pend.canal, sizeof pend.canal, "%s", canal[0] ? canal : t->it.canal);
    snprintf(pend.capa, sizeof pend.capa, "%s", capa[0] ? capa : t->it.capa);
    snprintf(pend.detalhe, sizeof pend.detalhe, "%s", modo);
    pend.duracao = dur > 0 ? dur : t->it.duracao;
    memcpy(pend.trechos, tr, sizeof tr);
    pend.nTrechos = nTr;
  } else {
    pend.falhou = 1;
    snprintf(erroTxt, sizeof erroTxt, "%s", e[0] ? e : "sem resposta");
  }
  pthread_mutex_unlock(&trava);
  free(json); free(t);
  return NULL;
}

void legacytube_tocar(int modo, const LtItem *it) {
  Tocar *t;
  pthread_t f;
  if (!it || !it->id[0] || !legacytube_disponivel()) return;
  pthread_mutex_lock(&trava);
  if (pend.resolvendo) { pthread_mutex_unlock(&trava); return; }
  pend.resolvendo = 1; pend.pronto = pend.falhou = 0;
  pthread_mutex_unlock(&trava);
  t = calloc(1, sizeof *t);
  if (!t) { pthread_mutex_lock(&trava); pend.resolvendo = 0; pthread_mutex_unlock(&trava); return; }
  t->modo = modo; t->it = *it;
  if (pthread_create(&f, NULL, fioTocar, t) != 0) {
    free(t);
    pthread_mutex_lock(&trava); pend.resolvendo = 0; pthread_mutex_unlock(&trava);
    return;
  }
  pthread_detach(f);
}
int legacytube_resolvendo(void) { int r; pthread_mutex_lock(&trava); r = pend.resolvendo; pthread_mutex_unlock(&trava); return r; }

static void textoJson(const char *json, const char *chave, char *dst, size_t n) {
  if (n) dst[0] = 0;
  js_texto_raiz(json, chave, dst, n);
}

// O item do catalogo que o player mostra (titulo, arte, canal). "yt:<id>" nao
// e imdb: Trakt e metadados nao acham nada e seguem.
static int itemDoVideo(void) {
  CatItem *c = calloc(1, sizeof *c);
  int k = -1;
  char id[40];
  if (!c) return -1;
  snprintf(id, sizeof id, "yt:%s", pend.id);
  snprintf(c->imdb, sizeof c->imdb, "%s", id);
  snprintf(c->tipo, sizeof c->tipo, "%s", "movie");
  snprintf(c->titulo, sizeof c->titulo, "%s", pend.titulo);
  snprintf(c->poster, sizeof c->poster, "%s", pend.capa);
  snprintf(c->backdrop, sizeof c->backdrop, "%s", pend.capa);
  snprintf(c->genero, sizeof c->genero, "%s · %s", pend.modo == LT_MUSICA ? "LegacyMusic" : "LegacyTube", pend.canal);
  snprintf(c->sinopse, sizeof c->sinopse, "%s", pend.canal);
  if (pend.duracao > 0)
    snprintf(c->meta, sizeof c->meta, "%ld:%02ld", pend.duracao / 60, pend.duracao % 60);
  k = cat_indice_por_imdb_tipo(c->imdb, c->tipo);
  if (k < 0) k = cat_acrescentar(c);
  free(c);
  return k;
}

static const char *nomeTrecho(const char *cat) {
  if (!strcmp(cat, "sponsor")) return i18n("Patrocínio pulado");
  if (!strcmp(cat, "selfpromo")) return i18n("Autopromoção pulada");
  if (!strcmp(cat, "interaction")) return i18n("Pedido de inscrição pulado");
  if (!strcmp(cat, "music_offtopic")) return i18n("Trecho sem música pulado");
  return i18n("Trecho pulado");
}

void legacytube_passo(void) {
  int abrir = 0, falhou = 0;
  pthread_mutex_lock(&trava);
  if (pend.pronto) { abrir = 1; pend.pronto = 0; }
  if (pend.falhou) { falhou = 1; pend.falhou = 0; }
  pthread_mutex_unlock(&trava);
  if (falhou) {
    char m[300];
    snprintf(m, sizeof m, i18n("Não deu para abrir este vídeo: %s"), erroTxt);
    ilha_avisar("legacytube", ILHA_ERRO, "aj_video", m, 5000u, 0);
  }
  if (abrir) {
    int k = itemDoVideo();
    if (k >= 0) {
      char cab[440];
      snprintf(cab, sizeof cab, "User-Agent: %s", pend.ua);
      video_definir_cabecalhos(pend.ua[0] ? cab : "");
      memcpy(atual.trechos, pend.trechos, sizeof atual.trechos);
      atual.nTrechos = pend.nTrechos;
      atual.pulados = 0; atual.viuAberto = 0;
      snprintf(atual.url, sizeof atual.url, "%s", pend.url);
      printf("[legacytube] tocando %s (%s)\n", pend.id, pend.detalhe);
      fflush(stdout);
      player_abrir(k, pend.url);
    }
  }
  // SPONSORBLOCK durante a reproducao: so enquanto o player toca ESTA URL.
  if (atual.url[0]) {
    const char *u = video_url_atual();
    int nosso = player_aberto() && u && !strcmp(u, atual.url);
    if (nosso) atual.viuAberto = 1;
    else if (atual.viuAberto || !player_aberto()) {
      if (atual.viuAberto) atual.url[0] = 0;   // saiu do video: acabou a sessao
      return;
    }
    if (nosso && atual.nTrechos) {
      int q = -1;
      double fim = legacytube_trecho_em(atual.trechos, atual.nTrechos, video_pos(), &atual.pulados, &q);
      if (fim > 0) {
        video_buscar(fim);
        ilha_avisar("sponsorblock", ILHA_INFO, "aj_fast-forward",
                    q >= 0 ? nomeTrecho(atual.trechos[q].categoria) : i18n("Trecho pulado"), 2500u, 0);
      }
    }
  }
}
