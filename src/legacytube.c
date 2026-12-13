// Ver legacytube.h.
#include "legacytube.h"
#include "addons.h"
#include "ajustes.h"
#include "catalogo.h"
#include "idioma.h"
#include "ilha.h"
#include "dados.h"
#include "js.h"
#include "ltbib.h"
#include "ltplayer.h"
#include "idiomacod.h"
#include "perfiltv.h"
#include "ondever.h"
#include "perfis.h"
#include "player.h"
#include "rede.h"
#include "video.h"
#include "velocidade.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef NV_ANDROID
#include <SDL2/SDL.h>
#include <jni.h>
#endif

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
// As listas da rede, uma por slot (inicio/busca, inscricoes, canal).
static struct {
  LtItem itens[LT_MAX_ITENS];
  int n, estado, geracao;
  char erro[200];
  char paisReserva[4];     // parada de outro pais (LegacyTube.kt "reserva": 1): "US"
} slots[LT_SLOTS];
static char erroTocar[200];
// O video que acabou no fim (reproducao automatica do "A seguir").
static char terminouId[24];
static int terminouPend;

// O que o fio de resolucao entrega ao fio da tela.
static struct {
  int pronto, falhou, resolvendo, modo, doInicio;
  char url[2048], ua[400], detalhe[48];
  LtItem it;               // o item como a tela tinha, com titulo/capa/duracao do resolver
  LtTrecho trechos[LT_MAX_TRECHOS];
  int nTrechos;
  int troca;               // step 3: outra qualidade/faixa do MESMO video (a fonte troca no player)
} pend;
// Os extras do player (ltplayer.h) do pedido e da reproducao em curso: grandes
// demais para irem dentro de pend/atual (o memcpy so acontece na abertura).
static LtpInfo pendInfo, atualInfo;

// A reproducao em curso (fio da tela).
static struct {
  char url[2048];
  LtTrecho trechos[LT_MAX_TRECHOS];
  int nTrechos, viuAberto, modo, retomou, indice, velAplicada;
  int legAplicada, quadrosProntos, velTroca;   // step 3: legendas ao abrir; a velocidade de antes da troca
  int itag;                // a qualidade escolhida no menu do player (0 = pela regra)
  char audio[48];          // a faixa escolhida no menu ("id:<faixa>"; "" = pelo ajuste)
  unsigned pulados;
  LtItem it;
  double retomar, ultPos, ultDur;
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

// --- listas (busca, inicio, inscricoes, canal) -------------------------------
typedef struct { int slot, ger; char acao[24]; char *arg; } Pedido;

static void textoJson(const char *json, const char *chave, char *dst, size_t n);

static void *fioLista(void *a) {
  Pedido *p = a;
  char *json = chamarKotlin(p->acao, p->arg), e[200] = "", pais[4] = "";
  LtItem *lido = calloc(LT_MAX_ITENS, sizeof *lido);
  int n = lido ? legacytube_ler_itens(json, lido, LT_MAX_ITENS, e, sizeof e) : -1;
  // PARADA DE OUTRO PAIS (LegacyTube.kt, kiosk): o Charts nao tem parada do
  // pais pedido e a fileira veio de um vizinho ou dos EUA; a tela mostra de onde.
  if (n > 0 && json && strstr(json, "\"reserva\":1")) {
    textoJson(json, "pais_usado", pais, sizeof pais);
    if (strlen(pais) != 2) pais[0] = 0;
  }
  pthread_mutex_lock(&trava);
  if (p->ger == slots[p->slot].geracao) {
    snprintf(slots[p->slot].paisReserva, sizeof slots[0].paisReserva, "%s", n > 0 ? pais : "");
    if (n >= 0) { memcpy(slots[p->slot].itens, lido, sizeof *lido * (size_t)n); slots[p->slot].n = n; slots[p->slot].estado = LT_PRONTO; }
    else { slots[p->slot].estado = LT_ERRO; snprintf(slots[p->slot].erro, sizeof slots[0].erro, "%s", e[0] ? e : "sem resposta"); }
  }
  pthread_mutex_unlock(&trava);
  printf("[legacytube] %s: %d item(ns)%s%s%s%s\n", p->acao, n, n < 0 ? " erro=" : "", n < 0 ? e : "",
         pais[0] ? " parada de " : "", pais);
  fflush(stdout);
  free(lido); free(json); free(p->arg); free(p);
  return NULL;
}

static void pedir(int slot, const char *acao, const char *arg) {
  Pedido *p;
  pthread_t t;
  int ger;
  pthread_mutex_lock(&trava);
  ger = ++slots[slot].geracao;
  slots[slot].estado = LT_CARREGANDO; slots[slot].n = 0; slots[slot].erro[0] = 0; slots[slot].paisReserva[0] = 0;
  pthread_mutex_unlock(&trava);
  if (!legacytube_disponivel()) {
    pthread_mutex_lock(&trava); slots[slot].estado = LT_ERRO; snprintf(slots[slot].erro, sizeof slots[0].erro, "android"); pthread_mutex_unlock(&trava);
    return;
  }
  p = calloc(1, sizeof *p);
  if (!p || !(p->arg = strdup(arg ? arg : ""))) {
    free(p);
    pthread_mutex_lock(&trava); slots[slot].estado = LT_ERRO; pthread_mutex_unlock(&trava);
    return;
  }
  p->slot = slot;
  snprintf(p->acao, sizeof p->acao, "%s", acao);
  p->ger = ger;
  if (pthread_create(&t, NULL, fioLista, p) != 0) {
    free(p->arg); free(p);
    pthread_mutex_lock(&trava); slots[slot].estado = LT_ERRO; pthread_mutex_unlock(&trava);
    return;
  }
  pthread_detach(t);
}

void legacytube_acao_pais(const char *acao, int modo, char *dst, size_t n) {
  const char *p = ajustes_legacytube_pais(modo == LT_MUSICA);
  if (p && p[0]) snprintf(dst, n, "%s@%s", acao, p);
  else {
    char reserva[4] = "";
    ondever_pais(reserva, sizeof reserva);
    snprintf(dst, n, "%s@~%s", acao, reserva);
  }
}

// O pais em vigor de cada modo (fio da tela): mudou, as prateleiras daquele
// modo esvaziam e a tela pede de novo (o estado volta a LT_PARADO).
static char paisVisto[2][4] = { "?", "?" };
static void esvaziar(int slot) {
  pthread_mutex_lock(&trava);
  slots[slot].geracao++; slots[slot].estado = LT_PARADO; slots[slot].n = 0; slots[slot].erro[0] = 0;
  slots[slot].paisReserva[0] = 0;
  pthread_mutex_unlock(&trava);
}
static void conferirPais(void) {
  for (int m = 0; m < 2; m++) {
    const char *p = ajustes_legacytube_pais(m);
    if (!p) p = "";
    if (!strcmp(paisVisto[m], p)) continue;
    if (strcmp(paisVisto[m], "?")) {
      printf("[legacytube] pais %s: %s -> %s\n", m ? "LegacyMusic" : "LegacyTube", paisVisto[m][0] ? paisVisto[m] : "auto",
             p[0] ? p : "auto");
      fflush(stdout);
      if (m == LT_MUSICA) esvaziar(LT_SLOT_KMUSICA);
      else for (int k = 0; k < LT_KIOSKS; k++) esvaziar(LT_SLOT_K0 + k);
    }
    snprintf(paisVisto[m], sizeof paisVisto[m], "%s", p);
  }
}

void legacytube_buscar(int modo, const char *consulta) {
  const char *c = consulta ? consulta : "";
  char acao[24];
  legacytube_acao_pais(c[0] ? (modo == LT_MUSICA ? "buscarMusica" : "buscar")
                            : (modo == LT_MUSICA ? "inicioMusica" : "inicio"), modo, acao, sizeof acao);
  pedir(LT_SLOT_INICIO, acao, c);
}

void legacytube_feed(const char *urls) {
  if (!urls || !urls[0]) {
    pthread_mutex_lock(&trava);
    slots[LT_SLOT_FEED].geracao++; slots[LT_SLOT_FEED].n = 0; slots[LT_SLOT_FEED].estado = LT_PRONTO;
    pthread_mutex_unlock(&trava);
    return;
  }
  pedir(LT_SLOT_FEED, "feed", urls);
}

void legacytube_canal(const char *canalUrl) { pedir(LT_SLOT_CANAL, "canal", canalUrl); }

void legacytube_kiosk(int k) {
  static const char *const ids[LT_KIOSKS] = LT_KIOSK_IDS;
  char acao[24];
  legacytube_acao_pais("kiosk", LT_VIDEOS, acao, sizeof acao);
  if (k >= 0 && k < LT_KIOSKS) pedir(LT_SLOT_K0 + k, acao, ids[k]);
}

void legacytube_kiosk_musica(void) {
  static const char *const ids[LT_KIOSKS] = LT_KIOSK_IDS;
  char acao[24];
  legacytube_acao_pais("kiosk", LT_MUSICA, acao, sizeof acao);
  pedir(LT_SLOT_KMUSICA, acao, ids[LT_K_MUSICA]);
}

void legacytube_relacionados(const char *id) {
  if (id && id[0]) pedir(LT_SLOT_RELAC, "relacionados", id);
}

int legacytube_estado_slot(int slot) {
  int e;
  if (slot < 0 || slot >= LT_SLOTS) return LT_PARADO;
  pthread_mutex_lock(&trava); e = slots[slot].estado; pthread_mutex_unlock(&trava);
  return e;
}
int legacytube_itens_slot(int slot, LtItem *out, int max) {
  int n;
  if (slot < 0 || slot >= LT_SLOTS) return 0;
  pthread_mutex_lock(&trava);
  n = slots[slot].n < max ? slots[slot].n : max;
  memcpy(out, slots[slot].itens, sizeof *out * (size_t)n);
  pthread_mutex_unlock(&trava);
  return n;
}
int legacytube_pais_reserva_slot(int slot, char *dst, size_t n) {
  int tem;
  if (n) dst[0] = 0;
  if (slot < 0 || slot >= LT_SLOTS || !n) return 0;
  pthread_mutex_lock(&trava);
  tem = slots[slot].n > 0 && slots[slot].paisReserva[0];
  if (tem) snprintf(dst, n, "%s", slots[slot].paisReserva);
  pthread_mutex_unlock(&trava);
  return tem;
}
const char *legacytube_erro_slot(int slot) { return slot >= 0 && slot < LT_SLOTS ? slots[slot].erro : ""; }
int legacytube_estado(void) { return legacytube_estado_slot(LT_SLOT_INICIO); }
int legacytube_itens(LtItem *out, int max) { return legacytube_itens_slot(LT_SLOT_INICIO, out, max); }
const char *legacytube_erro(void) { return legacytube_erro_slot(LT_SLOT_INICIO); }

// --- tocar ------------------------------------------------------------------
typedef struct {
  int modo, doInicio, qualidade, legendas, formato, fraco, itag, troca;
  char audio[48], traduzir[16];
  LtItem it;
} Tocar;

static void *fioTocar(void *a) {
  Tocar *t = a;
  char arg[200], *json;
  char url[2048] = "", ua[400] = "", e[200] = "", modo[48] = "", tit[200] = "", canal[100] = "", capa[600] = "",
       canalUrl[160] = "";
  LtTrecho tr[LT_MAX_TRECHOS];
  int nTr = 0;
  long dur = 0;
  LtpInfo *inf = NULL;
  // "id|altura|legendas|formato|fraco|itag|audio|traduzir" (ltplayer.h): a
  // qualidade padrao (0 = a tela), se as legendas do YouTube entram no .mpd,
  // o codec preferido, o modo aparelho fraco, a escolha do menu do player e o
  // idioma da legenda traduzida.
  ltp_arg_resolver(arg, sizeof arg, t->it.id, t->qualidade, t->legendas, t->formato, t->fraco, t->itag,
                   t->audio, t->traduzir);
  json = chamarKotlin(t->modo == LT_MUSICA ? "resolverMusica" : "resolver", arg);
  if (json && t->modo == LT_VIDEOS && (inf = malloc(sizeof *inf)) != NULL) ltp_ler_info(json, inf);
  if (json) {
    textoJson(json, "erro", e, sizeof e);
    textoJson(json, "url", url, sizeof url);
    textoJson(json, "ua", ua, sizeof ua);
    textoJson(json, "modo", modo, sizeof modo);
    textoJson(json, "titulo", tit, sizeof tit);
    textoJson(json, "canal", canal, sizeof canal);
    textoJson(json, "capa", capa, sizeof capa);
    textoJson(json, "canalUrl", canalUrl, sizeof canalUrl);
    { const char *d = strstr(json, "\"duracao\":"); if (d) dur = strtol(d + 10, NULL, 10); }
  }
  // SPONSORBLOCK: so os trechos que valem pular sem perguntar. Musica: o
  // trecho sem musica (conversa no clipe). 404 = o video nao tem trechos.
  if (url[0] && !e[0] && !t->troca) {   // a troca de qualidade mantem os trechos
    char q[400], *sb;
    snprintf(q, sizeof q, "https://sponsor.ajay.app/api/skipSegments?videoID=%s&categories=%s", t->it.id,
             t->modo == LT_MUSICA ? "%5B%22music_offtopic%22%2C%22sponsor%22%5D"
                                  : "%5B%22sponsor%22%2C%22selfpromo%22%2C%22interaction%22%5D");
    sb = rede_baixar(q, 8);
    nTr = legacytube_ler_trechos(sb, tr, LT_MAX_TRECHOS);
    free(sb);
  }
  printf("[legacytube] %s %s: %s%s, %d trecho(s) do SponsorBlock\n", t->troca ? "troca" : "resolver", t->it.id,
         url[0] && !e[0] ? modo : "falhou: ", url[0] && !e[0] ? "" : (e[0] ? e : "sem resposta"), nTr);
  fflush(stdout);
  pthread_mutex_lock(&trava);
  pend.resolvendo = 0;
  if (url[0] && !e[0]) {
    pend.pronto = 1; pend.falhou = 0; pend.modo = t->modo; pend.doInicio = t->doInicio;
    pend.it = t->it;
    snprintf(pend.url, sizeof pend.url, "%s", url);
    snprintf(pend.ua, sizeof pend.ua, "%s", ua);
    if (tit[0]) snprintf(pend.it.titulo, sizeof pend.it.titulo, "%s", tit);
    if (canal[0]) snprintf(pend.it.canal, sizeof pend.it.canal, "%s", canal);
    if (capa[0]) snprintf(pend.it.capa, sizeof pend.it.capa, "%s", capa);
    if (canalUrl[0]) snprintf(pend.it.canalUrl, sizeof pend.it.canalUrl, "%s", canalUrl);
    snprintf(pend.detalhe, sizeof pend.detalhe, "%s", modo);
    if (dur > 0) pend.it.duracao = dur;
    if (!t->troca) { memcpy(pend.trechos, tr, sizeof tr); pend.nTrechos = nTr; }
    pend.troca = t->troca;
    if (inf) pendInfo = *inf; else ltp_zerar(&pendInfo);
  } else {
    pend.falhou = 1;
    snprintf(erroTocar, sizeof erroTocar, "%s", e[0] ? e : "sem resposta");
  }
  pthread_mutex_unlock(&trava);
  free(inf); free(json); free(t);
  return NULL;
}

// O que os Ajustes do LegacyTube pedem ao "resolver" (ltplayer.h).
static void pedidoDosAjustes(Tocar *t) {
  const char *iso = idioma_iso(ajustes_idioma());
  const char *aud = ltp_audio_lingua(ajustes_lt_audio(), iso);
  t->qualidade = ltp_altura_do_ajuste(ajustes_lt_qualidade());
  t->legendas = legacytube_bib()->legendas;
  t->formato = ajustes_lt_formato();
  t->fraco = ltp_fraco(ajustes_lt_fraco(), ptv_gpu_fraca_atual());
  if (aud) snprintf(t->audio, sizeof t->audio, "lang:%s", aud);
  if (ajustes_lt_legendas() == 3 && iso && iso[0]) snprintf(t->traduzir, sizeof t->traduzir, "%s", iso);
}

static int disparar(Tocar *t) {
  pthread_t f;
  pthread_mutex_lock(&trava);
  if (pend.resolvendo) { pthread_mutex_unlock(&trava); free(t); return 0; }
  pend.resolvendo = 1; pend.pronto = pend.falhou = 0;
  pthread_mutex_unlock(&trava);
  if (pthread_create(&f, NULL, fioTocar, t) != 0) {
    free(t);
    pthread_mutex_lock(&trava); pend.resolvendo = 0; pthread_mutex_unlock(&trava);
    return 0;
  }
  pthread_detach(f);
  return 1;
}

void legacytube_tocar(int modo, const LtItem *it) { legacytube_tocar_de(modo, it, 0); }

void legacytube_tocar_de(int modo, const LtItem *it, int doInicio) {
  Tocar *t;
  if (!it || !it->id[0] || !legacytube_disponivel()) return;
  if (legacytube_resolvendo()) return;
  t = calloc(1, sizeof *t);
  if (!t) return;
  t->modo = modo; t->it = *it; t->doInicio = doInicio;
  pedidoDosAjustes(t);
  disparar(t);
}

// TROCA NO MENU DO PLAYER (step 3): a mesma pagina do YouTube (o Kotlin guarda
// o StreamInfo por 20 min), outro par video/audio no .mpd; o player troca a
// fonte e volta ao mesmo ponto (legacytube_passo).
int legacytube_trocar(int itag, const char *audioId) {
  Tocar *t;
  if (!atual.url[0] || atual.modo != LT_VIDEOS || atual.it.vivo || !legacytube_disponivel()) return 0;
  if (legacytube_resolvendo()) return 0;
  t = calloc(1, sizeof *t);
  if (!t) return 0;
  t->modo = LT_VIDEOS; t->it = atual.it; t->troca = 1;
  pedidoDosAjustes(t);
  if (itag >= 0) atual.itag = itag;
  if (audioId) {
    if (audioId[0]) snprintf(atual.audio, sizeof atual.audio, "id:%s", audioId);
    else atual.audio[0] = 0;
  }
  t->itag = atual.itag;
  if (atual.audio[0]) snprintf(t->audio, sizeof t->audio, "%s", atual.audio);
  return disparar(t);
}
int legacytube_trocando(void) {
  int r;
  pthread_mutex_lock(&trava); r = pend.resolvendo && atual.url[0]; pthread_mutex_unlock(&trava);
  return r;
}
int legacytube_escolha_itag(void) { return atual.itag; }
int legacytube_resolvendo(void) { int r; pthread_mutex_lock(&trava); r = pend.resolvendo; pthread_mutex_unlock(&trava); return r; }

// --- biblioteca ---------------------------------------------------------------
static LtBib *bib;
static int bibPerfil = -1000;

void legacytube_bib_nome(int p, char *dst, size_t n) { snprintf(dst, n, "legacytube-p%d.txt", p); }

static void bibCarregar(int p) {
  char nome[40], *txt;
  legacytube_bib_nome(p, nome, sizeof nome);
  txt = dados_ler(nome);
  ltbib_ler(bib, txt);
  free(txt);
  bibPerfil = p;
}

LtBib *legacytube_bib(void) {
  static LtBib vazia;   // so se faltar memoria: nunca devolve NULL
  int p = perfis_ativo();
  if (!bib && !(bib = malloc(sizeof *bib))) { ltbib_zerar(&vazia); return &vazia; }
  if (bibPerfil != p) bibCarregar(p);
  return bib;
}

void legacytube_bib_gravar(void) {
  char nome[40], *txt;
  if (!bib || bibPerfil == -1000) return;
  txt = ltbib_texto(bib);
  if (!txt) return;
  legacytube_bib_nome(bibPerfil, nome, sizeof nome);
  // Vazia de verdade: o arquivo sai (o LegaSync nao leva biblioteca vazia).
  if (ltbib_vazia(bib)) dados_apagar(nome);
  else dados_gravar(nome, txt);
  free(txt);
}

void legacytube_bib_recarregar(void) {
  if (bib) bibCarregar(perfis_ativo());
}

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
  snprintf(id, sizeof id, "yt:%s", pend.it.id);
  snprintf(c->imdb, sizeof c->imdb, "%s", id);
  snprintf(c->tipo, sizeof c->tipo, "%s", "movie");
  snprintf(c->titulo, sizeof c->titulo, "%s", pend.it.titulo);
  snprintf(c->poster, sizeof c->poster, "%s", pend.it.capa);
  snprintf(c->backdrop, sizeof c->backdrop, "%s", pend.it.capa);
  snprintf(c->genero, sizeof c->genero, "%s · %s", pend.modo == LT_MUSICA ? "LegacyMusic" : "LegacyTube", pend.it.canal);
  snprintf(c->sinopse, sizeof c->sinopse, "%s", pend.it.canal);
  if (pend.it.duracao > 0)
    snprintf(c->meta, sizeof c->meta, "%ld:%02ld", pend.it.duracao / 60, pend.it.duracao % 60);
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

static void tempoTxt(double s, char *d, size_t n) {
  long t = (long)s;
  if (t >= 3600) snprintf(d, n, "%ld:%02ld:%02ld", t / 3600, (t / 60) % 60, t % 60);
  else snprintf(d, n, "%ld:%02ld", t / 60, t % 60);
}

// A sessao acabou (ou comecou): o historico guarda o ponto.
static void registrarHistorico(void) {
  LtBib *b = legacytube_bib();
  ltbib_hist_registrar(b, atual.modo, &atual.it, atual.ultPos, atual.ultDur, (long long)time(NULL));
  legacytube_bib_gravar();
}

// O video do LegacyTube e o que o player toca agora?
static int tocandoNosso(void) {
  const char *u;
  if (!atual.url[0] || !player_aberto()) return 0;
  u = video_url_atual();
  return (u && !strcmp(u, atual.url)) || player_indice() == atual.indice;
}

int legacytube_trechos_de(const char *id, LtTrecho *out, int max) {
  int n;
  if (!id || !id[0] || strcmp(id, atual.it.id)) return 0;
  n = atual.nTrechos < max ? atual.nTrechos : max;
  if (n > 0) memcpy(out, atual.trechos, sizeof *out * (size_t)n);
  return n;
}

int legacytube_barra_trechos(float *ini, float *fim, int max) {
  double dur;
  if (!atual.nTrechos || !tocandoNosso()) return 0;
  dur = video_duracao();
  if (dur <= 0) dur = atual.ultDur;
  return legacytube_trechos_fracoes(atual.trechos, atual.nTrechos, dur, ini, fim, max);
}

// --- o player do LegacyTube (step 3, ltmenu.h) ---
int legacytube_tocando(void) { return atual.url[0] && atual.modo == LT_VIDEOS && tocandoNosso(); }
const LtpInfo *legacytube_info(void) { return &atualInfo; }
const LtItem *legacytube_item_atual(void) { return &atual.it; }
int legacytube_trecho_proximo(double pos, double janela, LtTrecho *t) {
  for (int i = 0; i < atual.nTrechos; i++) {
    if (atual.pulados & (1u << (i < 32 ? i : 31))) continue;
    if (atual.trechos[i].ini > pos && atual.trechos[i].ini - pos <= janela) { if (t) *t = atual.trechos[i]; return 1; }
  }
  return 0;
}
char *legacytube_chamar(const char *acao, const char *arg) { return legacytube_disponivel() ? chamarKotlin(acao, arg) : NULL; }

int legacytube_terminou(char *id, size_t n) {
  if (!terminouPend) return 0;
  terminouPend = 0;
  if (id && n) snprintf(id, n, "%s", terminouId);
  return 1;
}

void legacytube_passo(int naTela) {
  int abrir = 0, falhou = 0;
  conferirPais();
  pthread_mutex_lock(&trava);
  if (pend.pronto) { abrir = 1; pend.pronto = 0; }
  if (pend.falhou) { falhou = 1; pend.falhou = 0; }
  pthread_mutex_unlock(&trava);
  if (falhou) {
    char m[300];
    snprintf(m, sizeof m, i18n("Não deu para abrir este vídeo: %s"), erroTocar);
    ilha_avisar("legacytube", ILHA_ERRO, "aj_video", m, 5000u, 0);
  }
  // Saiu da tela do LegacyTube antes de o video resolver (voltou, abriu um
  // filme): o resultado atrasado nao toma o player.
  if (abrir && pend.troca) {
    // TROCA DE QUALIDADE/AUDIO (menu do player): a fonte nova entra na mesma
    // sessao do player, no mesmo ponto e na mesma velocidade.
    abrir = 0;
    if (atual.url[0] && player_aberto() && tocandoNosso()) {
      double pos = video_pronto() ? video_pos() : atual.ultPos;
      char cab[440];
      atual.velTroca = video_velocidade_atual();
      snprintf(cab, sizeof cab, "User-Agent: %s", pend.ua);
      video_definir_cabecalhos(pend.ua[0] ? cab : "");
      atualInfo = pendInfo;
      snprintf(atual.url, sizeof atual.url, "%s", pend.url);
      player_definir_retomada_fonte(pos > 0 ? pos : 0.0);
      player_voltar_a_esperar();
      player_definir_fonte(pend.url);
      atual.velAplicada = 0; atual.retomou = 1;
      printf("[legacytube] troca %s (%s) em %.1f s\n", atual.it.id, pend.detalhe, pos);
      fflush(stdout);
    } else printf("[legacytube] troca chegou com o player fechado: descartada\n");
  }
  if (abrir && !naTela) {
    printf("[legacytube] video resolvido depois de sair da tela: descartado\n");
    abrir = 0;
  }
  if (abrir) {
    int k;
    // Um video trocando por outro sem sair do player: o anterior fecha a sessao.
    if (atual.url[0] && atual.viuAberto) registrarHistorico();
    k = itemDoVideo();
    if (k >= 0) {
      char cab[440];
      const LtbEntrada *h = ltbib_hist_achar(legacytube_bib(), pend.it.id);
      snprintf(cab, sizeof cab, "User-Agent: %s", pend.ua);
      video_definir_cabecalhos(pend.ua[0] ? cab : "");
      memcpy(atual.trechos, pend.trechos, sizeof atual.trechos);
      atual.nTrechos = pend.nTrechos;
      atual.pulados = 0; atual.viuAberto = 0; atual.retomou = 0; atual.velAplicada = 0;
      atual.legAplicada = 0; atual.quadrosProntos = 0; atual.velTroca = 0; atual.itag = 0; atual.audio[0] = 0;
      atualInfo = pendInfo;
      terminouPend = 0;
      atual.modo = pend.modo;
      atual.it = pend.it;
      // Musica comeca sempre do inicio; video retoma de onde parou.
      atual.retomar = !pend.doInicio && pend.modo != LT_MUSICA && !pend.it.vivo && h ? ltbib_retomada(h->pos, h->dur) : 0.0;
      atual.ultPos = atual.retomar; atual.ultDur = (double)pend.it.duracao;
      snprintf(atual.url, sizeof atual.url, "%s", pend.url);
      atual.indice = k;
      registrarHistorico();   // ja aparece no historico, mesmo se o app cair
      printf("[legacytube] tocando %s (%s)%s\n", pend.it.id, pend.detalhe, atual.retomar > 0 ? " retomando" : "");
      fflush(stdout);
      addons_legendas_esquecer();   // as legendas do titulo anterior nao sao deste video
      player_abrir(k, pend.url);
      // 2. The player's own resume (catalog progress) never applies: LegacyTube
      // seeks itself, and "Assistir do comeco" and music start at 0.
      player_do_inicio();
    } else {
      char m[300];
      snprintf(m, sizeof m, i18n("Não deu para abrir este vídeo: %s"), pend.it.titulo);
      ilha_avisar("legacytube", ILHA_ERRO, "aj_video", m, 5000u, 0);
    }
  }
  // Durante a reproducao: so enquanto o player toca ESTA URL.
  if (atual.url[0]) {
    // A URL que o player toca, ou o item "yt:" dele (o player pode reescrever a URL).
    int nosso = tocandoNosso();
    if (nosso) atual.viuAberto = 1;
    else if (atual.viuAberto || !player_aberto()) {
      if (atual.viuAberto) {   // saiu do video: acabou a sessao
        registrarHistorico();
        // Parou no fim: a pagina do video pode tocar o primeiro do "A seguir".
        if (atual.modo == LT_VIDEOS && !atual.it.vivo && legacytube_regra_fim(atual.ultPos, atual.ultDur)) {
          snprintf(terminouId, sizeof terminouId, "%s", atual.it.id);
          terminouPend = 1;
        }
        atual.url[0] = 0;
      }
      return;
    }
    if (nosso && video_pronto()) {
      double pos = video_pos(), dur = video_duracao();
      // RETOMAR: uma vez, quando o player ja sabe a duracao.
      if (!atual.retomou && atual.retomar > 0 && dur > 0) {
        char t[24], m[80];
        atual.retomou = 1;
        if (atual.retomar < dur - 5.0) {
          video_buscar(atual.retomar);
          tempoTxt(atual.retomar, t, sizeof t);
          snprintf(m, sizeof m, i18n("Continuar de %s"), t);
          ilha_avisar("legacytube", ILHA_INFO, "aj_video", m, 2500u, 0);
          pos = atual.retomar;
        }
      } else if (!atual.retomou) atual.retomou = 1;
      // VELOCIDADE da pagina do video: uma vez, com o pipeline pronto (o
      // player volta a 1x a cada titulo; o painel de audio continua mandando).
      // Velocidade padrao (Ajustes > LegacyTube); depois de uma troca de
      // qualidade, a que estava valendo.
      if (!atual.velAplicada) {
        int v = atual.velTroca > 0 ? atual.velTroca : LTP_VEL[ajustes_lt_velocidade()];
        atual.velAplicada = 1; atual.velTroca = 0;
        if (atual.modo == LT_VIDEOS && !atual.it.vivo && v && v != VEL_NORMAL && video_velocidade_suportada())
          video_velocidade(v);
      }
      // LEGENDAS AO ABRIR (step 3): uma vez, quando as faixas chegam (ate ~6 s).
      if (!atual.legAplicada && atual.modo == LT_VIDEOS) {
        int modoLeg = ajustes_lt_legendas(), n = video_n_legenda();
        if (!modoLeg) atual.legAplicada = 1;
        else if (n > 0 || ++atual.quadrosProntos > 360) {
          atual.legAplicada = 1;
          if (modoLeg == 1) video_escolher_legenda(-1);
          else {
            const char *iso = idioma_iso(ajustes_idioma());
            size_t li = iso ? strlen(iso) : 0;
            for (int i = 0; li && i < n; i++) {
              const VideoFaixa *f = video_legenda(i);
              if (f && !strncmp(f->idioma, iso, li) && (f->idioma[li] == 0 || f->idioma[li] == '-')) {
                video_escolher_legenda(i);
                printf("[legacytube] legenda ao abrir: %s\n", f->rotulo);
                fflush(stdout);
                break;
              }
            }
          }
        }
      }
      if (pos > 0) atual.ultPos = pos;
      if (dur > 0) atual.ultDur = dur;
    }
    // SPONSORBLOCK.
    if (nosso && atual.nTrechos) {
      int q = -1;
      double fim = legacytube_trecho_em(atual.trechos, atual.nTrechos, video_pos(), &atual.pulados, &q);
      if (fim > 0) {
        // "Patrocinio pulado · 0:42": quanto tempo a pessoa ganhou.
        char m[120], t[24];
        video_buscar(fim);
        if (q >= 0) {
          tempoTxt(atual.trechos[q].fim - atual.trechos[q].ini, t, sizeof t);
          snprintf(m, sizeof m, "%s \xc2\xb7 %s", nomeTrecho(atual.trechos[q].categoria), t);
        } else snprintf(m, sizeof m, "%s", i18n("Trecho pulado"));
        ilha_avisar("sponsorblock", ILHA_INFO, "aj_fast-forward", m, 2500u, 0);
      }
    }
  }
}
