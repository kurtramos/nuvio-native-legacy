// Ver lmusica.h.
#include "radio.h"
#include "lmusica.h"
#include "ajustes.h"
#include "lmaddon.h"
#include "lmclipe.h"
#include "lmletra.h"
#include "lmstudio_lib.h"
#include "lmparavoce.h"
#include "som.h"
#include "idioma.h"
#include "ilha.h"
#include "js.h"
#include "ltbib.h"
#include "perfiltv.h"
#include "perfis.h"
#include "player.h"
#include "rede.h"
#include "sessao.h"
#include "trailer.h"
#include "video.h"
#include <SDL2/SDL.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef NV_ANDROID
#include <jni.h>
#endif

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

// --- a ponte com o Kotlin (a mesma de legacytube.c: NuvioActivity.legacyTube) ---
#ifdef NV_ANDROID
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
char *lmus_kotlin(const char *acao, const char *arg) { return chamarKotlin(acao, arg); }

// --- listas -----------------------------------------------------------------------
// Os slots LM_LISTAS e seguinte sao internos: o radio da fila e a continuacao
// automatica (a fila acabou: musicas parecidas com a ultima).
#define L_RADIO LM_LISTAS
#define L_CONT (LM_LISTAS + 1)
static struct {
  LtItem itens[LT_MAX_ITENS];
  int n, estado, geracao;
  char acao[24], arg[640];
  Uint32 quando;
} listas[LM_LISTAS + 2];

typedef struct { int slot, ger; char acao[24], arg[640]; } PedidoL;

static void *fioLista(void *a) {
  PedidoL *p = a;
  char *json = chamarKotlin(p->acao, p->arg), e[200] = "";
  LtItem *lido = calloc(LT_MAX_ITENS, sizeof *lido);
  int n = lido ? legacytube_ler_itens(json, lido, LT_MAX_ITENS, e, sizeof e) : -1;
  pthread_mutex_lock(&trava);
  if (p->ger == listas[p->slot].geracao) {
    if (n >= 0) { memcpy(listas[p->slot].itens, lido, sizeof *lido * (size_t)n); listas[p->slot].n = n; listas[p->slot].estado = LT_PRONTO; }
    else listas[p->slot].estado = LT_ERRO;
  }
  pthread_mutex_unlock(&trava);
  printf("[legacymusic] %s: %d item(ns)%s%s\n", p->acao, n, n < 0 ? " erro=" : "", n < 0 ? e : "");
  fflush(stdout);
  free(lido); free(json); free(p);
  return NULL;
}

static void listaPedir(int slot, const char *acao0, const char *arg) {
  PedidoL *p;
  pthread_t t;
  Uint32 agora = SDL_GetTicks();
  char acao[24];
  if (slot < 0 || slot > L_CONT) return;
  // Toda lista daqui e do YouTube Music: vai com o pais da LegacyMusic (o
  // pais faz parte da acao, entao trocar o pais pede de novo).
  legacytube_acao_pais(acao0, LT_MUSICA, acao, sizeof acao);
  pthread_mutex_lock(&trava);
  // O mesmo pedido: so de novo se falhou ou passou meia hora.
  if (!strcmp(listas[slot].acao, acao) && !strcmp(listas[slot].arg, arg ? arg : "") &&
      (listas[slot].estado == LT_CARREGANDO ||
       (listas[slot].estado == LT_PRONTO && agora - listas[slot].quando < 30u * 60u * 1000u))) {
    pthread_mutex_unlock(&trava);
    return;
  }
  listas[slot].geracao++;
  listas[slot].estado = LT_CARREGANDO; listas[slot].n = 0; listas[slot].quando = agora;
  snprintf(listas[slot].acao, sizeof listas[slot].acao, "%s", acao);
  snprintf(listas[slot].arg, sizeof listas[slot].arg, "%s", arg ? arg : "");
  if (!legacytube_disponivel() || !(p = calloc(1, sizeof *p))) {
    listas[slot].estado = LT_ERRO;
    pthread_mutex_unlock(&trava);
    return;
  }
  p->slot = slot; p->ger = listas[slot].geracao;
  snprintf(p->acao, sizeof p->acao, "%s", acao);
  snprintf(p->arg, sizeof p->arg, "%s", arg ? arg : "");
  pthread_mutex_unlock(&trava);
  if (pthread_create(&t, NULL, fioLista, p) != 0) {
    free(p);
    pthread_mutex_lock(&trava); listas[slot].estado = LT_ERRO; pthread_mutex_unlock(&trava);
    return;
  }
  pthread_detach(t);
}

void lmus_lista_pedir(int lista, const char *acao, const char *arg) {
  if (lista >= 0 && lista < LM_LISTAS) listaPedir(lista, acao, arg);
}
int lmus_lista_estado(int lista) {
  int e;
  if (lista < 0 || lista > L_CONT) return LT_PARADO;
  pthread_mutex_lock(&trava); e = listas[lista].estado; pthread_mutex_unlock(&trava);
  return e;
}
int lmus_lista_itens(int lista, LtItem *out, int max) {
  int n;
  if (lista < 0 || lista > L_CONT) return 0;
  pthread_mutex_lock(&trava);
  n = listas[lista].n < max ? listas[lista].n : max;
  memcpy(out, listas[lista].itens, sizeof *out * (size_t)n);
  pthread_mutex_unlock(&trava);
  return n;
}
const char *lmus_lista_arg(int lista) { return lista >= 0 && lista < LM_LISTAS ? listas[lista].arg : ""; }
void lmus_listas_esquecer(void) {
  pthread_mutex_lock(&trava);
  for (int i = 0; i <= L_CONT; i++) {
    listas[i].geracao++;   // o que ainda vem da rede nao entra
    listas[i].n = 0; listas[i].estado = LT_PARADO; listas[i].acao[0] = listas[i].arg[0] = 0;
  }
  pthread_mutex_unlock(&trava);
}

// --- fila -----------------------------------------------------------------------------
static LtItem fila[LM_FILA_MAX];
static int nFila, ordem[LM_FILA_MAX], pos, aleat, repet, estado, falhas, radioPend;
static char radioId[24];
static unsigned semente = 2463534242u;
// CONTINUACAO AUTOMATICA (Reproducao automatica, ajustes_lm_radio_fim): com a
// ultima da fila tocando, o
// radio dela e pedido em fundo; quando chega, as musicas novas entram no fim
// da fila e a reproducao segue sem parar. `contDe` = a semente ja pedida (uma
// vez por musica, inclusive quando falha); `contEsperando` = a fila acabou
// antes de a continuacao chegar; `contAviso` = a posicao da primeira musica
// acrescentada (o aviso sai quando ela comeca).
// INDEPENDENTE DO REPETIR (Studio 2): "Repetir tudo" nao desliga nem esconde a
// continuacao. Com as duas ligadas, as musicas parecidas seguem entrando no fim
// da fila; a fila so volta ao comeco quando nada mais vem (reproducao
// automatica desligada, faixa local ou do servidor, a continuacao falhou ou nao
// trouxe nenhuma nova). "Repetir uma" repete a faixa e nada termina. So o
// controle da Reproducao automatica a desliga.
static int contPend, contEsperando, contAviso = -1;
// A musica de um addon nao tem id do YouTube: o radio e a continuacao dela
// esperam o par no YouTube Music (lmaddon_yt).
static int radioYt, contYt;
static char contDe[24];
// As tocadas nesta sessao do app (as ultimas LM_TOCADAS): a continuacao evita
// repeti-las enquanto houver outras.
#define LM_TOCADAS 200
static char tocadas[LM_TOCADAS][24];
static int nTocadas, iTocadas;

static void marcarTocada(const char *id) {
  for (int i = 0; i < nTocadas; i++) if (!strcmp(tocadas[i], id)) return;
  snprintf(tocadas[iTocadas], sizeof tocadas[0], "%s", id);
  iTocadas = (iTocadas + 1) % LM_TOCADAS;
  if (nTocadas < LM_TOCADAS) nTocadas++;
}
static char pararDe[24];                 // "Parar depois desta musica"
static int jaTocada(const char *id) {
  for (int i = 0; i < nTocadas; i++) if (!strcmp(tocadas[i], id)) return 1;
  return 0;
}
static void contEsquecer(void) { contPend = contEsperando = contYt = 0; contAviso = -1; contDe[0] = 0; }

static int naFila(const char *id) {
  for (int i = 0; i < nFila; i++) if (!strcmp(fila[i].id, id)) return 1;
  return 0;
}
static int atualIdx(void) { return nFila > 0 && pos >= 0 && pos < nFila ? ordem[pos] : -1; }

static unsigned sorteio(void) {   // xorshift: o aleatorio nao precisa de mais
  semente ^= semente << 13; semente ^= semente >> 17; semente ^= semente << 5;
  return semente;
}

// A ordem de tocar com `ci` na posicao atual. Com aleatorio: `ci`, depois
// `fixa` (a "Tocar a seguir"), depois o resto sorteado; sem: a lista como e.
static void refazerOrdem(int ci, int fixa) {
  int k = 0;
  if (!aleat || (nFila && radio_eh(fila[0].id))) {   // stations stay in their places on the dial
    for (int i = 0; i < nFila; i++) ordem[i] = i;
    pos = ci >= 0 ? ci : 0;
    return;
  }
  if (ci >= 0) ordem[k++] = ci;
  if (fixa >= 0 && fixa != ci) ordem[k++] = fixa;
  { int ini = k;
    for (int i = 0; i < nFila; i++) if (i != ci && i != fixa) ordem[k++] = i;
    for (int i = k - 1; i > ini; i--) {
      int j = ini + (int)(sorteio() % (unsigned)(i - ini + 1)), t = ordem[i];
      ordem[i] = ordem[j]; ordem[j] = t;
    } }
  pos = 0;
}

// --- resolucao ---------------------------------------------------------------------------
// `res` e a musica que vai tocar agora; `pre` e a PROXIMA, resolvida antes do
// fim da atual (Entre as musicas: sem intervalo ou transicao), para ela
// comecar sem esperar o YouTube.
typedef struct {
  int ger, pronto, falhou;
  char id[64], fonte[16];
  char url[LMA_URL_MAX], ua[400], titulo[200], canal[100], capa[600], erro[200], codec[16], origem[96];
  long dur;
  int kbps, bits, hz;
  double iniSeg, fimSeg;
  Uint32 quando;
  LtTrecho tr[LT_MAX_TRECHOS];
  int nTr;
  int versao;           // LMK_MUSICA or LMK_CLIPE
  LmkPar par;
} Resolvido;
static Resolvido res, pre, tsRes;
static int gerRes, gerPre, gerTroca;
enum { D_RES = 0, D_PRE, D_TROCA };   // which resolve slot a request fills
static int gerDest(int d) { return d == D_PRE ? gerPre : d == D_TROCA ? gerTroca : gerRes; }
static LmusResolvedorExt resolvedorExt;
static LmusHistExt histExt;

void lmus_definir_resolvedor_externo(LmusResolvedorExt fn) { resolvedorExt = fn; }
void lmus_definir_hist_externo(LmusHistExt fn) { histExt = fn; }

int lmus_id_local(const char *id) { return id && (!strncmp(id, "loc:", 4) || !strncmp(id, "sub:", 4) || radio_eh(id)); }   // a station is never looked for on YouTube either

typedef struct { int ger, qualidade, destino, quer; char id[64], yt[24]; LmaQuero q; LtItem it; } PedidoR;   // yt: the song that plays in the place of `id`
static int resolverParou(void *u) {
  const PedidoR *p = u;
  int r;
  pthread_mutex_lock(&trava); r = p->ger != gerDest(p->destino); pthread_mutex_unlock(&trava);
  return r;
}

// Os addons de musica (lmaddon.h), na ordem da pessoa. Nas duas aparencias; sem
// addon nenhum isto volta na hora.
static int porAddon(PedidoR *p, Resolvido *r) {
  LmaToca *t = calloc(1, sizeof *t);
  int ok = t && lmaddon_resolver(&p->q, p->destino == D_RES, t, resolverParou, p);
  if (ok) {
    memset(r, 0, sizeof *r);
    snprintf(r->url, sizeof r->url, "%s", t->url); snprintf(r->codec, sizeof r->codec, "%s", t->codec);
    snprintf(r->origem, sizeof r->origem, "%s", t->nome); snprintf(r->fonte, sizeof r->fonte, "%s", t->chave);
    r->bits = t->bits; r->hz = t->hz; r->kbps = t->kbps;
  }
  free(t);
  return ok;
}
// SPONSORBLOCK: the parts of a video without music, and what somebody paid for.
static void trechosDe(const char *yt, Resolvido *r) {
  char q[300], *sb;
  snprintf(q, sizeof q, "https://sponsor.ajay.app/api/skipSegments?videoID=%s&categories=%s", yt,
           "%5B%22music_offtopic%22%2C%22sponsor%22%5D");
  sb = rede_baixar(q, 8);
  r->nTr = legacytube_ler_trechos(sb, r->tr, LT_MAX_TRECHOS);
  free(sb);
}
static void lerResolvido(const char *json, Resolvido *r) {
  const char *d, *k;
  js_texto_raiz(json, "erro", r->erro, sizeof r->erro);
  js_texto_raiz(json, "url", r->url, sizeof r->url);
  js_texto_raiz(json, "ua", r->ua, sizeof r->ua);
  js_texto_raiz(json, "titulo", r->titulo, sizeof r->titulo);
  js_texto_raiz(json, "canal", r->canal, sizeof r->canal);
  js_texto_raiz(json, "capa", r->capa, sizeof r->capa);
  js_texto_raiz(json, "codec", r->codec, sizeof r->codec);
  if ((d = strstr(json, "\"duracao\":"))) r->dur = strtol(d + 10, NULL, 10);
  if ((k = strstr(json, "\"kbps\":"))) r->kbps = (int)strtol(k + 7, NULL, 10);
}
// The official video, with its picture. A weak box starts at 720p or less (LegacyTube.kt decides).
static int porClipe(PedidoR *p, Resolvido *r, const LmkPar *par) {
  static const int ALT[4] = { 0, 480, 720, 1080 };
  char arg[96], *json;
  int q = ajustes_lm_clipe_qualidade();
  memset(r, 0, sizeof *r);
  if (!par->clipe.id[0] || resolverParou(p)) return 0;
  snprintf(arg, sizeof arg, "%s|%d|0|0|2|0||", par->clipe.id, ALT[q < 0 || q > 3 ? 0 : q]);
  snprintf(r->fonte, sizeof r->fonte, LMA_YT);
  if (!(json = chamarKotlin("resolver", arg))) return 0;
  lerResolvido(json, r);
  free(json);
  if (!r->url[0] || r->erro[0]) { r->erro[0] = 0; return 0; }
  trechosDe(par->clipe.id, r);
  r->titulo[0] = r->canal[0] = r->capa[0] = 0;   // the names in the queue are better than a video's title
  r->versao = LMK_CLIPE;
  return 1;
}
static int porYouTube(PedidoR *p, Resolvido *r) {
  char arg[96], yt[64], *json;
  int ehAdn = lmaddon_eh(p->id);
  memset(r, 0, sizeof *r);
  if (p->yt[0]) snprintf(yt, sizeof yt, "%s", p->yt);
  else if (!ehAdn) snprintf(yt, sizeof yt, "%s", p->id);
  else if (!lmaddon_yt_agora(p->id, p->q.titulo, p->q.artista, p->q.dur, yt, sizeof yt)) {
    snprintf(r->erro, sizeof r->erro, "nenhum lugar tem");
    return 0;
  }
  if (resolverParou(p)) return 0;
  snprintf(arg, sizeof arg, "%s|1080|0|%d", yt, p->qualidade);
  snprintf(r->fonte, sizeof r->fonte, LMA_YT);
  json = chamarKotlin("resolverMusica", arg);
  if (json) { lerResolvido(json, r); free(json); }
  if (!r->url[0] || r->erro[0]) return 0;
  // SPONSORBLOCK na musica: o trecho sem musica do clipe (e patrocinio).
  trechosDe(yt, r);
  if (ehAdn) r->titulo[0] = 0;   // o titulo do addon fica
  return 1;
}

static void juntarTentada(LmaQuero *q, const char *ch) {
  if (ch[0] && q->nTent <= LMA_TODAS) snprintf(q->tent[q->nTent++], sizeof q->tent[0], "%s", ch);
}
static void *fioResolver(void *a) {
  PedidoR *p = a;
  Resolvido *r = calloc(1, sizeof *r), *alvo = p->destino == D_PRE ? &pre : p->destino == D_TROCA ? &tsRes : &res;
  int ok = 0, ytJa = 0;
  LmkPar par;
  memset(&par, 0, sizeof par);
  if (!r) goto fim;
  // THE SONG OR ITS OFFICIAL VIDEO: which of the two this id is, and the other one when that is what is wanted.
  if (!lmus_id_local(p->id) && legacytube_disponivel()) {
    int adn = lmaddon_eh(p->id);
    if (!(adn && p->quer != LMK_CLIPE)) lmk_par_agora(&p->it, p->quer == LMK_MUSICA, p->quer == LMK_CLIPE, &par);
    if (p->quer == LMK_MUSICA && par.tipo == LMK_CLIPE && par.musica.id[0]) {   // the add-ons are asked for the song too
      snprintf(p->yt, sizeof p->yt, "%s", par.musica.id);
      snprintf(p->q.id, sizeof p->q.id, "%s", par.musica.id); snprintf(p->q.titulo, sizeof p->q.titulo, "%s", par.musica.titulo);
      snprintf(p->q.artista, sizeof p->q.artista, "%s", par.musica.canal); p->q.dur = par.musica.dur;
    }
    if (p->quer == LMK_CLIPE || (p->quer != LMK_MUSICA && par.tipo == LMK_CLIPE)) {
      if ((ok = porClipe(p, r, &par))) goto pronto;
      if (resolverParou(p)) goto pronto;
    }
  }
  for (int i = 0; i < p->q.nTent; i++) ytJa |= !strcmp(p->q.tent[i], LMA_YT);
  if (radio_eh(p->id)) {
    RadEst e;
    if ((ok = radio_achar(p->id, &e))) { snprintf(r->url, sizeof r->url, "%s", e.url); snprintf(r->codec, sizeof r->codec, "%s", e.codec); r->kbps = e.kbps; }
  } else if (lmus_id_local(p->id)) {
    // Faixa local Hi-Res / .cue ou Subsonic (My server): nunca cai no NewPipe.
    ok = resolvedorExt && resolvedorExt(p->id, r->url, sizeof r->url, r->codec, sizeof r->codec, &r->bits, &r->hz, &r->kbps,
                                        r->origem, sizeof r->origem, &r->iniSeg, &r->fimSeg);
    if (!ok) snprintf(r->erro, sizeof r->erro, "%s", i18n("Faixa indisponível"));
  } else if (!(ok = porAddon(p, r)) && !resolverParou(p)) {
    int antesDaOrdem = lmaddon_quer_yt(&p->q);
    // YouTube Music, sempre o ultimo (ou antes da ordem, se foi a escolha).
    if (!ytJa) ok = porYouTube(p, r);
    // A escolha era ele e nao tocou: a ordem da pessoa vale.
    if (!ok && antesDaOrdem && !resolverParou(p)) {
      juntarTentada(&p->q, LMA_YT); juntarTentada(&p->q, p->q.agora);
      ok = porAddon(p, r);
    }
  }
pronto:
  ok = ok && r->url[0] && !r->erro[0];
  if (!r->versao) r->versao = LMK_MUSICA;
  r->par = par;
  printf("[legacymusic] resolver %s%s: %s%s, %d trecho(s)%s%s\n", p->destino == D_PRE ? "(proxima) " : p->destino == D_TROCA ? "(troca) " : "", p->id,
         ok ? (r->versao == LMK_CLIPE ? "video" : "audio") : "falhou: ", ok ? "" : (r->erro[0] ? r->erro : "sem resposta"), r->nTr,
         r->codec[0] ? " " : "", r->codec);
  fflush(stdout);
  if (!ok && !r->erro[0]) snprintf(r->erro, sizeof r->erro, "sem resposta");
fim:
  pthread_mutex_lock(&trava);
  if (p->ger == gerDest(p->destino)) {
    if (ok) {
      *alvo = *r;
      alvo->pronto = 1;
      snprintf(alvo->id, sizeof alvo->id, "%s", p->id);
      alvo->quando = SDL_GetTicks();
    } else {
      alvo->falhou = 1; alvo->pronto = 0;
      snprintf(alvo->erro, sizeof alvo->erro, "%s", r ? r->erro : "memoria");
    }
    alvo->ger = p->ger;
  }
  pthread_mutex_unlock(&trava);
  free(r); free(p);
  return NULL;
}

// As fontes que ja falharam na musica ATUAL (o addon deu um link que nao toca).
static char tentadas[LMA_TODAS + 1][16];
static int nTentadas;
// Uma musica tocada de um grupo da busca toca desse grupo (so desta vez).
static char agoraId[24], agoraFonte[16];
// The switch, for one song: what the person wants to play of `querId`. What plays, and its pair.
static char querId[64]; static int querDela;
static int tocaVersao = LMK_MUSICA; static LmkPar tocaPar; static int parSabido;
static LtTrecho clT[LT_MAX_TRECHOS]; static int nClT; static double clDur;   // the parts of the video that plays
static int semImagem; static Uint32 vistoEm, imagemEm;
static int querDe(const char *id) {
  int q = ajustes_lm_versao();   // 0 the song, 1 the official video, 2 what was opened
  if (querDela && !strcmp(querId, id)) return querDela;
  return q == 1 ? LMK_CLIPE : q == 2 ? LMK_NAO_SEI : LMK_MUSICA;
}

static void montarQuero(const LtItem *it, LmaQuero *q) {
  memset(q, 0, sizeof *q);
  snprintf(q->id, sizeof q->id, "%s", it->id);
  snprintf(q->titulo, sizeof q->titulo, "%s", it->titulo);
  snprintf(q->artista, sizeof q->artista, "%s", it->canal);
  q->dur = it->duracao;
  if (agoraFonte[0] && !strcmp(agoraId, it->id)) snprintf(q->agora, sizeof q->agora, "%s", agoraFonte);
}

static int redeCelular(void) {
  char *r = chamarKotlin("redeCelular", "");
  int s = r && strstr(r, "\"v\":1");
  free(r);
  return s;
}
static int pedirResolver(const LtItem *it, int destino, int forcarQuer) {
  PedidoR *p = calloc(1, sizeof *p);
  pthread_t t;
  if (!p) return 0;
  pthread_mutex_lock(&trava);
  if (destino == D_PRE) { gerPre++; pre.pronto = pre.falhou = 0; pre.id[0] = 0; p->ger = gerPre; }
  else if (destino == D_TROCA) { gerTroca++; tsRes.pronto = tsRes.falhou = 0; tsRes.id[0] = 0; p->ger = gerTroca; }
  else p->ger = gerRes;
  pthread_mutex_unlock(&trava);
  p->destino = destino;
  p->qualidade = ajustes_lm_qualidade();
  snprintf(p->id, sizeof p->id, "%s", it->id);
  p->it = *it; p->quer = forcarQuer ? forcarQuer : querDe(it->id);
  // On a phone away from Wi-Fi the setting gives the song; the switch still obeys the person.
  if (!forcarQuer && p->quer != LMK_MUSICA && !(querDela && !strcmp(querId, it->id)) && ajustes_lm_clipe_so_wifi() && redeCelular()) p->quer = LMK_MUSICA;
  montarQuero(it, &p->q);
  if (destino == D_RES) { memcpy(p->q.tent, tentadas, sizeof tentadas); p->q.nTent = nTentadas; }
  if (pthread_create(&t, NULL, fioResolver, p) != 0) { free(p); return 0; }
  pthread_detach(t);
  return 1;
}

// --- sessao de som (fio da tela) ---------------------------------------------------------------
static char urlAtual[LMA_URL_MAX], fonteAtual[16];
static double voltarSeg;       // a mesma musica noutra fonte: continua de onde estava
static int voltarPausado;      // e pausada, se estava pausada
static LtTrecho trechos[LT_MAX_TRECHOS];
static int nTrechos, volumePronto;
static unsigned pulados;
// LEGACY+ STEP 3. O volume que a LegacyMusic pediu ao backend (transicoes e o
// fim do timer), a velocidade dela, o audio que toca e o timer para dormir.
static int volEnviado = -1, velAplicada = 100, kbpsAtual, bitsAtual, hzAtual;
static double iniSegPend = -1.0;   // o lugar a que ela ainda tem de chegar (-1 = nenhum)
static Uint32 iniSegEm;            // quando o salto para la foi mandado (0 = ainda nao)
static double iniSegAntes = -1.0;  // o que o tocador dizia nesse momento (-1 = nada foi mandado)
static char preId[64];         // a proxima ja pedida ao resolver (uma vez por musica)
static char codecAtual[16], origemAtual[96];
static unsigned timerGer;
static int timerModo;          // 0 desligado, 1..4 minutos, 5 fim da musica
static Uint32 timerFim;        // SDL_GetTicks do fim (minutos)
static int timerParando;       // o volume ja esta descendo para parar

#ifdef NV_ANDROID
static void trocaSuaveCancelar(void);
#endif
static void pararSom(void) {
#ifdef NV_ANDROID
  trocaSuaveCancelar();
#endif
  if (urlAtual[0]) {
    const char *u = video_url_atual();
    if (u && !strcmp(u, urlAtual)) video_parar();
    // A velocidade da musica nao pode ficar para o proximo dono do backend.
    if (velAplicada != 100) { video_velocidade(100); velAplicada = 100; }
  }
  urlAtual[0] = 0;
  if (semImagem || tocaVersao == LMK_CLIPE) { video_so_som(0); semImagem = 0; }
  nClT = 0; clDur = 0.0;
  fonteAtual[0] = 0; codecAtual[0] = 0; origemAtual[0] = 0; kbpsAtual = 0; bitsAtual = 0; hzAtual = 0;
  iniSegPend = -1.0; iniSegEm = 0;
}

static void daVersao(const LmkVersao *v, LtItem *o) {
  snprintf(o->id, sizeof o->id, "%s", v->id); snprintf(o->titulo, sizeof o->titulo, "%s", v->titulo);
  snprintf(o->canal, sizeof o->canal, "%s", v->canal); o->duracao = v->dur;
}
// A video was opened and its song is known: the queue shows the song's name and its square cover.
static void nomesDaMusica(int ci, const LmkVersao *v) {
  snprintf(fila[ci].titulo, sizeof fila[ci].titulo, "%s", v->titulo); snprintf(fila[ci].canal, sizeof fila[ci].canal, "%s", v->canal);
  if (v->capa[0]) snprintf(fila[ci].capa, sizeof fila[ci].capa, "%s", v->capa);
}
static void resolverAtual(void) {
  int ci = atualIdx();
  pararSom();
  nTentadas = 0; voltarSeg = 0.0; voltarPausado = 0;
  if (ci < 0) { estado = LM_PARADO; return; }
  if (querDela && strcmp(querId, fila[ci].id)) querDela = 0;   // the switch was for the song before
  memset(&tocaPar, 0, sizeof tocaPar); parSabido = 0;
  { int q = querDe(fila[ci].id); if (q == LMK_NAO_SEI) q = lmk_tipo_sabido(fila[ci].id); tocaVersao = q == LMK_CLIPE ? LMK_CLIPE : LMK_MUSICA; }
  // O historico guarda a de um addon sem a capa (e do addon): a do mapa, so na memoria.
  if (!fila[ci].capa[0] && lmaddon_eh(fila[ci].id)) lmaddon_capa(fila[ci].id, fila[ci].capa, sizeof fila[ci].capa);
  if (contAviso >= 0 && pos >= contAviso) {
    contAviso = -1;
    ilha_avisar("legacymusic", ILHA_INFO, "aj_radio", i18n("Continuando com músicas parecidas"), 3500u, 0);
  }
  pthread_mutex_lock(&trava);
  gerRes++; res.pronto = res.falhou = 0;
  // A PROXIMA JA RESOLVIDA (sem intervalo / transicao): entra na hora. A URL
  // do googlevideo vale horas; 20 min de folga sobram.
  if (pre.pronto && !strcmp(pre.id, fila[ci].id) && SDL_GetTicks() - pre.quando < 20u * 60u * 1000u) {
    res = pre; res.ger = gerRes; res.pronto = 1;
    pre.pronto = 0; pre.id[0] = 0; preId[0] = 0;
  }
  pthread_mutex_unlock(&trava);
  estado = LM_RESOLVENDO;
  if (res.pronto) return;
  if (!pedirResolver(&fila[ci], D_RES, 0)) estado = LM_PARADO;
}
// A mesma musica, de novo, por outro lugar. `falhouAtual` = o de agora nao serviu.
// (voltarSeg is always a place in the SONG; the video that opens turns it into its own.)
static double lugarNaMusica(void) {
  double p = lmus_pos();
  return estado != LM_RESOLVENDO && tocaVersao == LMK_CLIPE ? lmk_para_musica(clT, nClT, p) : p;
}
static int outraFonte(int falhouAtual) {
  int ci = atualIdx();
  double onde = lugarNaMusica();   // o lugar pedido, se ela ainda nao chegou la
  if (ci < 0) return 0;
  if (estado != LM_RESOLVENDO && onde < 3.0) onde = 0.0;
  if (falhouAtual && tocaVersao == LMK_CLIPE) {   // the video did not open: its song
    snprintf(querId, sizeof querId, "%s", fila[ci].id); querDela = LMK_MUSICA; tocaVersao = LMK_MUSICA; nTentadas = 0;
    ilha_avisar("legacymusic", ILHA_INFO, "aj_music", i18n("O vídeo não abriu. Toca a música."), 3500u, 0);
  } else if (falhouAtual) {
    if (!fonteAtual[0] || nTentadas >= LMA_TODAS) return 0;
    if (!strcmp(fonteAtual, LMA_YT)) {   // o ultimo da fila de fontes, salvo se foi a escolha
      LmaQuero q;
      montarQuero(&fila[ci], &q);
      memcpy(q.tent, tentadas, sizeof tentadas); q.nTent = nTentadas;
      if (!lmaddon_quer_yt(&q)) return 0;
    }
    snprintf(tentadas[nTentadas++], sizeof tentadas[0], "%s", fonteAtual);
  } else nTentadas = 0;
  if (estado == LM_PAUSADO) voltarPausado = 1;
  pararSom();
  pthread_mutex_lock(&trava); gerRes++; res.pronto = res.falhou = 0; pthread_mutex_unlock(&trava);
  voltarSeg = onde;
  estado = LM_RESOLVENDO;
  if (pedirResolver(&fila[ci], D_RES, 0)) return 1;
  estado = LM_PARADO;
  return 0;
}
// --- the song or its official video -------------------------------------------------------------
int lmus_versao(void) { return tocaVersao; }
// The pair, once it is known; until then it is looked for (only while a page asks).
static int parDaAtual(void) {
  int ci = atualIdx(), r;
  LmkPar o;
  if (ci < 0 || lmus_id_local(fila[ci].id) || !legacytube_disponivel()) return -1;
  if (parSabido) return 1;
  if (estado == LM_RESOLVENDO && !tocaPar.tipo) return 0;   // the opening thread is asking the same
  if ((r = lmk_par(&fila[ci], &o)) == 1) {
    tocaPar = o; parSabido = 1;
    if (o.tipo == LMK_CLIPE && o.musica.id[0]) nomesDaMusica(ci, &o.musica);
  }
  return r;
}
int lmus_versoes(void) {
  if (parDaAtual() != 1) return 0;
  return tocaPar.clipe.id[0] && (tocaPar.musica.id[0] || tocaPar.tipo == LMK_MUSICA);
}
const char *lmus_clipe_id(void) { return tocaPar.clipe.id; }
#ifdef NV_ANDROID
// --- SEAMLESS SONG <-> VIDEO SWITCH ------------------------------------------------
// Instead of stopping the sound and opening the other version from cold (a gap of a
// second or two), the other version is resolved and warmed up in a second pipeline
// while the current one keeps playing; the swap happens only when it is ready
// (video_precarregar_adotar, adopted by the ordinary apply block). Anything not ready
// in time, or that fails, falls back to trocarImediato (the old, brief cut). Off on
// weak boxes (one video decoder at a time) and when source preloading is turned off.
static int      tsVer;         // target version (0 = no switch in flight)
static char     tsId[64];      // the song being switched
static unsigned tsTok;         // the preload token (0 = not preloading yet)
static Uint32   tsDesde;       // when it started, for the timeout
static int      tsFase;        // 0 resolving, 1 preloading
static double   tsPos;         // where to continue, in the song's timeline
static void trocarImediato(int v);
static void trocaSuaveCancelar(void) {
  if (!tsVer) return;
  if (tsTok) video_precarregar_cancelar(tsTok);
  pthread_mutex_lock(&trava); gerTroca++; tsRes.pronto = tsRes.falhou = 0; tsRes.id[0] = 0; pthread_mutex_unlock(&trava);
  tsVer = 0; tsTok = 0; tsFase = 0;
}
static int trocaSuaveIniciar(int v, int ci) {
  if (ptv_gpu_fraca_atual() || !ajustes_fonte_precarregar()) return 0;
  tsVer = v; tsFase = 0; tsTok = 0; tsPos = lugarNaMusica(); tsDesde = SDL_GetTicks() | 1u;
  snprintf(tsId, sizeof tsId, "%s", fila[ci].id);
  if (!pedirResolver(&fila[ci], D_TROCA, v)) { tsVer = 0; return 0; }
  return 1;
}
static void trocaSuaveFalhou(void) { int v = tsVer; trocaSuaveCancelar(); trocarImediato(v); }
static void trocaSuavePasso(int naTela) {
  int ci = atualIdx();
  if (!tsVer) return;
  // The ground moved under it: give up quietly (a later tap still works).
  if (!naTela || ci < 0 || strcmp(fila[ci].id, tsId) || estado != LM_TOCANDO || !urlAtual[0] || player_aberto() || trailer_aberto()) { trocaSuaveCancelar(); return; }
  if (SDL_GetTicks() - tsDesde > 9000u) { trocaSuaveFalhou(); return; }
  if (tsFase == 0) {
    int pronto = 0, falhou = 0;
    pthread_mutex_lock(&trava);
    if (tsRes.ger == gerTroca) { if (tsRes.pronto) pronto = 1; else if (tsRes.falhou) falhou = 1; }
    pthread_mutex_unlock(&trava);
    if (falhou) { trocaSuaveFalhou(); return; }
    if (pronto) {
      double pos = tsPos;
      char cab[440];
      unsigned tok = (SDL_GetTicks() | 1u) & 0x7fffffffu;
      if (tsRes.versao == LMK_CLIPE) { pos = lmk_para_clipe(tsRes.tr, tsRes.nTr, tsPos); if (tsRes.dur > 8 && pos > (double)tsRes.dur - 4.0) pos = (double)tsRes.dur - 4.0; }
      else { double fim = tsRes.dur > 0 ? (double)tsRes.dur : (double)tocaPar.musica.dur; if (fim > 8.0 && pos > fim - 4.0) pos = pos > fim + 10.0 ? 0.0 : fim - 4.0; }
      snprintf(cab, sizeof cab, "User-Agent: %s", tsRes.ua);
      if (!tok || !video_precarregar(tsRes.url, tsRes.ua[0] ? cab : "", pos, 0.0, 0, 0, tok, "", tsRes.kbps)) { trocaSuaveFalhou(); return; }
      tsTok = tok; tsFase = 1;
    }
  } else {
    int st = video_precarregar_estado(tsTok);
    if (st == 2) {   // warmed up: prime the apply block to adopt it this frame, without cutting the sound first
      voltarSeg = tsPos; querId[0] = 0; querDela = 0; preId[0] = 0;
      pthread_mutex_lock(&trava); tsRes.ger = ++gerRes; res = tsRes; res.pronto = 1; res.falhou = 0; pthread_mutex_unlock(&trava);
      estado = LM_RESOLVENDO;
      video_precarregar_adotar(tsTok);
      tsVer = 0; tsTok = 0; tsFase = 0;
    } else if (st != 1) {   // 0 gone or -1 failed
      trocaSuaveFalhou();
    }
  }
}
#endif
static void trocarImediato(int v) {
  int ci = atualIdx();
  if (ci < 0) return;
  snprintf(querId, sizeof querId, "%s", fila[ci].id); querDela = v;
  if (!strcmp(preId, fila[ci].id)) lmus_versao_mudou();
  if (estado == LM_PARADO) { tocaVersao = v; return; }
  outraFonte(0);
  tocaVersao = v;
}
void lmus_versao_trocar(int v) {
  int ci = atualIdx();
  if (ci < 0 || (v != LMK_MUSICA && v != LMK_CLIPE) || v == tocaVersao) return;
#ifdef NV_ANDROID
  if (tsVer == v) return;                                 // already on its way
  trocaSuaveCancelar();
  if (estado == LM_TOCANDO && urlAtual[0] && trocaSuaveIniciar(v, ci)) return;   // keep the sound, warm up the other one, then swap
#endif
  trocarImediato(v);
}
void lmus_versao_mudou(void) {   // the setting changed: the next one was made ready by the old rule
  pthread_mutex_lock(&trava); gerPre++; pre.pronto = pre.falhou = 0; pre.id[0] = 0; pthread_mutex_unlock(&trava);
  preId[0] = 0;
}
void lmus_clipe_ver(void) { vistoEm = SDL_GetTicks() | 1u; }
int lmus_clipe_imagem(void) {
#ifdef NV_ANDROID
  return tocaVersao == LMK_CLIPE && urlAtual[0] && (estado == LM_TOCANDO || estado == LM_PAUSADO) && !semImagem &&
         video_quadro_visto() && (!imagemEm || SDL_GetTicks() - imagemEm > 1200u);
#else
  return 0;
#endif
}
int lmus_clipe_visivel(void) { return lmus_clipe_imagem() && estado == LM_TOCANDO && vistoEm && SDL_GetTicks() - vistoEm < 700u; }
// Nobody looks at the picture: it is not downloaded nor decoded, and the sound goes on without a gap.
static void imagemPasso(void) {
  static int regra = -1;   // the setting may change in Settings too
  int r = ajustes_lm_versao() | ajustes_lm_clipe_qualidade() << 2 | ajustes_lm_clipe_so_wifi() << 4;
  Uint32 ag = SDL_GetTicks();
  int olha = vistoEm && ag - vistoEm < 1500u;
  if (regra >= 0 && r != regra) lmus_versao_mudou();
  regra = r;
  if (tocaVersao != LMK_CLIPE) return;
  if (!olha && !semImagem && ajustes_lm_clipe_sair() == 0) { semImagem = 1; video_so_som(1); }
  else if (olha && semImagem) { semImagem = 0; imagemEm = ag | 1u; video_so_som(0); }
}

// --- the words of what plays ----------------------------------------------------------------------
// 1 = the words of the song at the song's own time, 0 = the words of this very recording, -1 = not known yet.
static int letraModo(LtItem *o) {
  int ci = atualIdx(), r;
  if (ci < 0) return -1;
  *o = fila[ci];
  if (radio_eh(o->id)) return -1;        // a station has no words
  if (lmus_id_local(o->id)) return 1;
  r = parDaAtual();
  if (tocaVersao != LMK_CLIPE) {
    if (tocaPar.tipo == LMK_CLIPE && tocaPar.musica.id[0]) { daVersao(&tocaPar.musica, o); return 1; }
    if (tocaPar.tipo == LMK_MUSICA || lmaddon_eh(o->id)) return 1;
    return r == 0 ? -1 : 0;   // somebody's upload, or a video whose song nobody found: only words of the same length
  }
  if (estado == LM_RESOLVENDO || r == 0) return -1;
  { LtItem m = *o;
    double dv = clDur > 0.0 ? clDur : (double)tocaPar.clipe.dur;
    if (tocaPar.musica.id[0]) daVersao(&tocaPar.musica, &m);
    if (r == 1 && (tocaPar.musica.id[0] || tocaPar.tipo == LMK_MUSICA) && lmk_casa(clT, nClT, dv, (double)m.duracao)) { *o = m; return 1; }
    *o = m;
    if (tocaPar.clipe.id[0]) snprintf(o->id, sizeof o->id, "%s", tocaPar.clipe.id);
    o->duracao = (long)(dv + 0.5); }
  return 0;
}
static char letraId[64]; static int letraM = -1;
void lmus_letra_pedir(void) {
  static char de[64]; static int deV;
  LtItem it;
  int ci = atualIdx(), m = letraModo(&it);
  // Looking for the pair again after no answer: the words on the screen stay.
  if (m < 0 && letraM >= 0 && ci >= 0 && estado != LM_RESOLVENDO && deV == tocaVersao && !strcmp(de, fila[ci].id)) return;
  if (m >= 0 && ci >= 0) { snprintf(de, sizeof de, "%s", fila[ci].id); deV = tocaVersao; }
  letraM = m;
  if (letraM < 0) { letraId[0] = 0; return; }
  snprintf(letraId, sizeof letraId, "%s", it.id);
  if (estado == LM_RESOLVENDO && !it.duracao) return;
  if (letraM) lmletra_pedir(it.id, it.titulo, it.canal, (double)it.duracao);
  else lmletra_pedir_desta(it.id, it.titulo, it.canal, (double)it.duracao);
}
const char *lmus_letra_id(void) { return letraId; }
static const char *ajusteId(void) { int ci = atualIdx(); if (tocaVersao != LMK_CLIPE && tocaPar.tipo == LMK_CLIPE && tocaPar.musica.id[0]) return tocaPar.musica.id; return tocaVersao == LMK_CLIPE && tocaPar.clipe.id[0] ? tocaPar.clipe.id : ci >= 0 ? fila[ci].id : ""; }
int lmus_letra_ajuste(void) { return lmstudio_lib_offset_obter(ajusteId()); }
void lmus_letra_ajustar(int ms) { lmstudio_lib_offset_definir(ajusteId(), ms > 9900 ? 9900 : ms < -9900 ? -9900 : ms); }
int lmus_letra_ms(void) {
  double p = lmus_pos();
  if (estado != LM_RESOLVENDO && tocaVersao == LMK_CLIPE && letraM == 1) p = lmk_para_musica(clT, nClT, p);
  return (int)(p * 1000.0) + lmus_letra_ajuste();
}
void lmus_letra_ir(int ms) {
  double s = (double)(ms - lmus_letra_ajuste()) / 1000.0;
  if (s < 0.0) s = 0.0;
  if (estado != LM_RESOLVENDO && tocaVersao == LMK_CLIPE && letraM == 1) s = lmk_para_clipe(clT, nClT, s);
  lmus_buscar(s);
}
int lmus_encaixe(LmusEncaixe *e) {
  int ci = atualIdx();
  memset(e, 0, sizeof *e);
  if (ci < 0 || tocaVersao != LMK_CLIPE || !urlAtual[0]) return 0;
  e->clipe = clDur > 0.0 ? clDur : (double)tocaPar.clipe.dur;
  e->musica = tocaPar.musica.id[0] ? (double)tocaPar.musica.dur : tocaPar.tipo == LMK_MUSICA ? (double)fila[ci].duracao : 0.0;
  e->t = clT; e->n = nClT; e->fora = lmk_fora(clT, nClT, e->clipe);
  e->casa = lmk_casa(clT, nClT, e->clipe, e->musica);
  return 1;
}
int lmus_salvavel(const LtItem *it, LtItem *out) {
  char yt[24];
  int r;
  if (!lmaddon_eh(it->id)) { *out = *it; return 1; }
  if ((r = lmaddon_yt(it, yt, sizeof yt)) <= 0) return r;
  memset(out, 0, sizeof *out);
  snprintf(out->id, sizeof out->id, "%s", yt);
  snprintf(out->titulo, sizeof out->titulo, "%s", it->titulo);
  snprintf(out->canal, sizeof out->canal, "%s", it->canal);
  snprintf(out->capa, sizeof out->capa, "https://i.ytimg.com/vi/%s/hqdefault.jpg", yt);
  out->duracao = it->duracao;
  return 1;
}
int lmus_salva(const char *id) {
  const LtBib *b = legacytube_bib();
  char yt[24];
  if (!b) return 0;
  if (!lmaddon_eh(id)) return ltbib_depois_tem(b, id);
  return lmaddon_yt_sabido(id, yt, sizeof yt) && ltbib_depois_tem(b, yt);
}
// OS CORACOES QUE ESPERAM: o par no YouTube Music de cada musica demora uns segundos,
// e nesse tempo a pessoa pode salvar outra. Cada um guarda de quem e (o perfil e a
// conta: todo mundo tem um perfil 1), e outra pessoa nao recebe a musica.
#define N_SALVAR 16
static struct { LtItem it; char de[100]; } salvar[N_SALVAR];
static int nSalvar;
static void quemSalva(char *d, size_t n) { snprintf(d, n, "%d %s", perfis_ativo(), sessao_usuario()); }
// `r` e o de lmus_salvavel (-2 = de quem ja saiu). Quem esperou viu o coracao vazio e
// pediu para SALVAR: se outra copia da mesma musica ja a salvou, trocar de novo tirava-a.
static int acabarCoracao(int r, const LtItem *it, int esperou) {
  if (r == -1) ilha_avisar("legacymusic", ILHA_INFO, "aj_heart", i18n("Não dá para salvar: esta música não está no YouTube Music"), 3500u, 0);
  if (r <= 0 || (esperou && ltbib_depois_tem(legacytube_bib(), it->id))) return 0;
  ltbib_depois_alternar(legacytube_bib(), LT_MUSICA, it, (long long)time(NULL));
  return 1;
}
int lmus_salvar_passo(void) {
  char quem[sizeof salvar[0].de];
  int mudou = 0;
  if (!nSalvar) return 0;
  quemSalva(quem, sizeof quem);
  for (int i = 0; i < nSalvar; ) {
    LtItem it;
    int r = strcmp(salvar[i].de, quem) ? -2 : lmus_salvavel(&salvar[i].it, &it);
    if (!r) { i++; continue; }                         // procurando: tenta de novo no quadro seguinte
    memmove(&salvar[i], &salvar[i + 1], sizeof *salvar * (size_t)(--nSalvar - i));
    mudou |= acabarCoracao(r, &it, 1);
  }
  if (mudou) legacytube_bib_gravar();
  return mudou;
}
int lmus_salvar_alternar(const LtItem *it) {
  char quem[sizeof salvar[0].de];
  LtItem x;
  int i, r, mudou = 0;
  quemSalva(quem, sizeof quem);
  for (i = 0; i < nSalvar && (strcmp(salvar[i].it.id, it->id) || strcmp(salvar[i].de, quem)); i++) {}
  if (i < nSalvar) return lmus_salvar_passo();         // a mesma, ainda a espera: um coracao so
  if ((r = lmus_salvavel(it, &x))) { if ((mudou = acabarCoracao(r, &x, 0))) legacytube_bib_gravar(); }
  else if (nSalvar < N_SALVAR) {
    salvar[nSalvar].it = *it; snprintf(salvar[nSalvar].de, sizeof salvar[0].de, "%s", quem); nSalvar++;
  } else ilha_avisar("legacymusic", ILHA_INFO, "aj_heart", i18n("Muitas tentativas. Espere um minuto e tente de novo."), 3500u, 0);
  return lmus_salvar_passo() | mudou;
}
// --- upgrade the current song to a lossless source ------------------------------------
static char melhorarId[64];        // the song being upgraded ("" = none)
static Uint32 melhorarDesde;       // when the ask started
static int seloSemPerdas(const char *s) {
  if (strstr(s, "Hi-Res") || strstr(s, "Lossless")) return 1;
  { char c[16]; size_t i; for (i = 0; i + 1 < sizeof c && s[i] && s[i] != ' '; i++) c[i] = s[i]; c[i] = 0; return lms_codec_sem_perdas(c); }
}
int lmus_pode_melhorar(void) {
  int ci = atualIdx();
  if (ci < 0 || (estado != LM_TOCANDO && estado != LM_PAUSADO)) return 0;
  if (tocaVersao != LMK_MUSICA || lmus_id_local(fila[ci].id)) return 0;
  if (!codecAtual[0] || (lms_codec_sem_perdas(codecAtual) && bitsAtual >= 16)) return 0;   // nothing known, or already lossless
  return lmaddon_n() > 0;   // some music source to try
}
void lmus_melhorar(void) {
  int ci = atualIdx();
  if (!lmus_pode_melhorar() || ci < 0) return;
  snprintf(melhorarId, sizeof melhorarId, "%s", fila[ci].id);
  melhorarDesde = SDL_GetTicks() | 1u;
  lmaddon_fontes_pedir(&fila[ci]);
  ilha_avisar("lmupgrade", ILHA_INFO, "aj_gem", i18n("Procurando uma fonte sem perdas…"), 20000u, 0);
}
static void passoMelhorar(void) {
  LmaFonte f[LMA_TODAS];
  int n, ci = atualIdx(), melhor = -1, pend = 0;
  const char *atual;
  if (!melhorarDesde) return;
  if (ci < 0 || strcmp(fila[ci].id, melhorarId)) { melhorarDesde = 0; ilha_retirar("lmupgrade"); return; }
  n = lmaddon_fontes(f, LMA_TODAS);
  atual = lmus_fonte();
  for (int i = 0; i < n; i++) {
    if (f[i].estado == LMF_PERGUNTANDO) pend = 1;
    else if (melhor < 0 && f[i].estado == LMF_TEM && seloSemPerdas(f[i].selo) && strcmp(f[i].chave, atual)) melhor = i;
  }
  if (melhor >= 0) {
    char msg[90];
    snprintf(msg, sizeof msg, i18n("Melhorando para %s"), f[melhor].selo[0] ? f[melhor].selo : i18n("sem perdas"));
    lmaddon_escolher(melhorarId, f[melhor].chave);
    melhorarDesde = 0;
    ilha_avisar("lmupgrade", ILHA_OK, "aj_gem", msg, 3000u, 0);
    lmus_fonte_mudou();
  } else if (!pend || SDL_GetTicks() - melhorarDesde > 15000u) {
    melhorarDesde = 0;
    ilha_avisar("lmupgrade", ILHA_INFO, "aj_info", i18n("Nenhuma fonte com melhor qualidade"), 3000u, 0);
  }
}
void lmus_fonte_mudou(void) {
  agoraFonte[0] = 0;
  pthread_mutex_lock(&trava); gerPre++; pre.pronto = pre.falhou = 0; pre.id[0] = 0; pthread_mutex_unlock(&trava);
  preId[0] = 0;
  if (estado == LM_TOCANDO || estado == LM_PAUSADO || estado == LM_RESOLVENDO) outraFonte(0);
}
int lmus_so_desta_vez(void) {
  int ci = atualIdx();
  return ci >= 0 && agoraFonte[0] && !strcmp(agoraId, fila[ci].id);
}
const char *lmus_fonte(void) { return fonteAtual; }
const char *lmus_texto_abrindo(char *dst, size_t n) {
  char nome[80];
  if (lmaddon_perguntando(nome, sizeof nome)) snprintf(dst, n, i18n("Perguntando a %s…"), nome);
  else snprintf(dst, n, "%s", i18n("Abrindo…"));
  return dst;
}

// Sai da musica atual por vontade da pessoa: se era ela a marcada, ja nao vale.
static void largarMarcada(void) {
  int ci = atualIdx();
  if (pararDe[0] && ci >= 0 && !strcmp(fila[ci].id, pararDe)) pararDe[0] = 0;
}
void lmus_parar_depois(const char *id) {
  if (!id || !id[0] || !strcmp(pararDe, id)) { pararDe[0] = 0; return; }
  if (naFila(id)) snprintf(pararDe, sizeof pararDe, "%s", id);
}
const char *lmus_para_depois(void) { return pararDe; }
// A marcada acabou: silencio, com a proxima pronta para o Tocar.
static int parouNaMarcada(void) {
  int ci = atualIdx();
  if (!pararDe[0] || ci < 0 || strcmp(fila[ci].id, pararDe)) return 0;
  pararDe[0] = 0;
  pararSom(); estado = LM_PARADO;
  if (pos + 1 < nFila) pos++;
  printf("[legacymusic] parou depois da marcada\n");
  fflush(stdout);
  ilha_avisar("legacymusic", ILHA_INFO, "aj_square", i18n("A música parou, como você pediu"), 4000u, 0);
  return 1;
}

static int naRadio(void) { int ci = atualIdx(); return ci >= 0 && radio_eh(fila[ci].id); }
// Fim da faixa (`auto`) ou "Proxima". 0 = acabou a fila.
static int avancar(int automatico) {
  if (!nFila) return 0;
  largarMarcada();
  if (naRadio()) { if (!automatico) pos = (pos + 1) % nFila; resolverAtual(); return 1; }
  if (automatico && repet == LM_REP_UMA) { resolverAtual(); return 1; }
  if (pos + 1 < nFila) pos++;
  else if (repet == LM_REP_TUDO && !contPend) { if (aleat) refazerOrdem(-1, -1); pos = 0; }
  else return 0;
  resolverAtual();
  return 1;
}

static void tocarLista(const LtItem *v, int n, int k) {
  if (n > LM_FILA_MAX) {   // a janela de 50 em volta da escolhida
    int ini = k - LM_FILA_MAX / 2;
    if (ini < 0) ini = 0;
    if (ini > n - LM_FILA_MAX) ini = n - LM_FILA_MAX;
    v += ini; k -= ini; n = LM_FILA_MAX;
  }
  if (k < 0 || k >= n) k = 0;
  memcpy(fila, v, sizeof *fila * (size_t)n);
  nFila = n; falhas = 0; radioPend = 0; pararDe[0] = 0;
  contEsquecer();
  semente ^= SDL_GetTicks();
  refazerOrdem(k, -1);
  resolverAtual();
}
void lmus_tocar_lista(const LtItem *v, int n, int k) {
  if (!v || n <= 0) return;
  agoraFonte[0] = 0;   // o "so desta vez" era da outra lista
  tocarLista(v, n, k);
}
void lmus_tocar_lista_de(const LtItem *v, int n, int k, const char *fonte) {
  if (!v || n <= 0) return;
  if (k < 0 || k >= n) k = 0;
  snprintf(agoraId, sizeof agoraId, "%s", v[k].id); snprintf(agoraFonte, sizeof agoraFonte, "%s", fonte ? fonte : "");
  // Ela podia ja estar pronta como a proxima, vinda de outro lugar.
  pthread_mutex_lock(&trava); gerPre++; pre.pronto = pre.falhou = 0; pre.id[0] = 0; pthread_mutex_unlock(&trava);
  preId[0] = 0;
  tocarLista(v, n, k);
}

void lmus_tocar_a_seguir(const LtItem *it) {
  int ci = atualIdx(), novo;
  if (!it) return;
  if (ci < 0) { lmus_tocar_lista(it, 1, 0); return; }
  if (nFila >= LM_FILA_MAX) {   // cheia: sai a ultima que nao e a atual
    if (ci == nFila - 1) return;
    nFila--;
  }
  memmove(&fila[ci + 2], &fila[ci + 1], sizeof *fila * (size_t)(nFila - ci - 1));
  fila[ci + 1] = *it;
  nFila++;
  novo = ci + 1;
  if (aleat) refazerOrdem(ci, novo);
  else refazerOrdem(ci, -1);
}

void lmus_radio(const LtItem *semente0) {
  if (!semente0 || !semente0->id[0]) return;
  if (lmus_id_local(semente0->id)) {
    lmus_tocar_lista(semente0, 1, 0);
    return;
  }
  if (!lmaddon_eh(semente0->id)) lmpv_radio_iniciado(semente0);   // "Para voce": os radios que a pessoa comeca
  lmus_tocar_lista(semente0, 1, 0);
  snprintf(radioId, sizeof radioId, "%s", semente0->id);
  radioPend = 1;
  radioYt = lmaddon_eh(semente0->id);
  if (!radioYt) listaPedir(L_RADIO, "radioMusica", semente0->id);
}
int lmus_radio_carregando(void) { return radioPend && (radioYt || lmus_lista_estado(L_RADIO) == LT_CARREGANDO); }

// 1 se `v` e a musica `a` de um addon, na versao do YouTube Music.
static int parDoAddon(const LtItem *a, const LtItem *v) {
  return lmaddon_eh(a->id) && lma_casar(a->titulo, a->canal, a->duracao, v->titulo, v->canal, v->duracao) >= 80;
}

// A mistura chegou: a fila vira atual + mistura (sem repetir a atual).
static void radioAplicar(void) {
  static LtItem v[LT_MAX_ITENS];
  int n = lmus_lista_itens(L_RADIO, v, LT_MAX_ITENS), ci = atualIdx();
  LtItem cur;
  if (ci < 0) return;
  cur = fila[ci];
  if (strcmp(cur.id, radioId)) return;   // a pessoa ja trocou de musica
  fila[0] = cur; nFila = 1;
  for (int i = 0; i < n && nFila < LM_FILA_MAX; i++)
    if (strcmp(v[i].id, cur.id) && !parDoAddon(&cur, &v[i])) fila[nFila++] = v[i];
  refazerOrdem(0, -1);
  contEsquecer();
}

// Poe `v` no fim da ordem de tocar. Sem lugar, saem as ja tocadas mais
// antigas (a ordem que falta tocar fica como esta, com ou sem aleatorio).
// Devolve quantas entraram.
static int filaAcrescentar(const LtItem *v, int n) {
  static LtItem nova[LM_FILA_MAX];
  int livres = LM_FILA_MAX - nFila, ini;
  if (n > livres && pos > 0) {
    int sai = n - livres, k = 0;
    if (sai > pos) sai = pos;
    for (int p = sai; p < nFila; p++) nova[k++] = fila[ordem[p]];
    memcpy(fila, nova, sizeof *fila * (size_t)k);
    for (int i = 0; i < k; i++) ordem[i] = i;
    nFila = k; pos -= sai;
  }
  ini = nFila;
  for (int i = 0; i < n && nFila < LM_FILA_MAX; i++) { fila[nFila] = v[i]; ordem[nFila] = nFila; nFila++; }
  return nFila - ini;
}

// "Repetir tudo" sem continuacao: a fila volta ao comeco e toca.
static void voltarAoComeco(void) {
  if (!nFila) return;
  if (aleat) refazerOrdem(-1, -1);
  pos = 0; falhas = 0;
  resolverAtual();
}

// Pede a continuacao a partir da atual (a ultima da fila).
static void contPedir(void) {
  int ci = atualIdx();
  if (ci < 0 || !legacytube_disponivel() || !ajustes_lm_radio_fim()) return;   // "Radio depois da fila"
  if (lmus_id_local(fila[ci].id)) return;
  snprintf(contDe, sizeof contDe, "%s", fila[ci].id);
  contPend = 1;
  contYt = lmaddon_eh(fila[ci].id);
  if (!contYt) listaPedir(L_CONT, "radioMusica", fila[ci].id);
}

// A continuacao chegou: as que nao estao na fila e nao tocaram nesta sessao
// vao para o fim; sem nenhuma assim, as que so ja tocaram (nunca a fila de novo).
static void contAplicar(void) {
  static LtItem v[LT_MAX_ITENS], novas[LT_MAX_ITENS];
  int n = lmus_lista_itens(L_CONT, v, LT_MAX_ITENS), k = 0, entrou;
  if (!ajustes_lm_radio_fim()) n = 0;   // a reproducao automatica foi desligada no caminho
  for (int passada = 0; passada < 2 && !k; passada++)
    for (int i = 0; i < n && k < LT_MAX_ITENS; i++) {
      int rep = 0;
      if (!v[i].id[0] || v[i].vivo || naFila(v[i].id) || (!passada && jaTocada(v[i].id))) continue;
      for (int j = 0; j < k; j++) rep |= !strcmp(novas[j].id, v[i].id);
      for (int j = 0; j < nFila && !rep; j++) rep = parDoAddon(&fila[j], &v[i]);
      if (!rep) novas[k++] = v[i];
    }
  entrou = k ? filaAcrescentar(novas, k) : 0;
  printf("[legacymusic] continuacao de %s: %d de %d musica(s)\n", contDe, entrou, n);
  fflush(stdout);
  if (!entrou) {
    if (contEsperando && repet == LM_REP_TUDO) { contEsperando = 0; voltarAoComeco(); return; }
    contEsperando = 0; return;
  }
  contAviso = nFila - entrou;
  if (contEsperando) { contEsperando = 0; falhas = 0; avancar(1); }
}

void lmus_alternar_pausa(void) {
  if (estado == LM_TOCANDO) { video_pausar(1); estado = LM_PAUSADO; }
  else if (estado == LM_PAUSADO) { video_pausar(0); estado = LM_TOCANDO; }
  else if (estado == LM_RESOLVENDO) voltarPausado = 0;   // trocava de fonte pausada: Tocar vale
  else if (estado == LM_PARADO && atualIdx() >= 0) { falhas = 0; contEsperando = 0; resolverAtual(); }
}
void lmus_proxima(void) {
  falhas = 0;
  // No fim da fila com a continuacao a caminho: ela toca assim que chegar.
  if (!avancar(0) && contPend) contEsperando = 1;
}
void lmus_anterior(void) {
  if (atualIdx() < 0) return;
  if (naRadio()) { pos = (pos + nFila - 1) % nFila; falhas = 0; resolverAtual(); return; }   // the dial goes round
  if (estado != LM_PARADO && lmus_pos() > 3.0) { lmus_buscar(0.0); return; }
  largarMarcada();
  if (pos > 0) pos--;
  falhas = 0;
  resolverAtual();
}
void lmus_ir(int k) {
  if (k < 0 || pos + 1 + k >= nFila) return;
  largarMarcada();
  pos += 1 + k; falhas = 0;
  resolverAtual();
}
// O tocador ja ouve o que se manda? No Android basta tocar (o "pronto" de so
// audio chega segundos depois). Na LG "tocando" vem logo com a tecla Tocar,
// antes de ele abrir, e o que se manda entao perde-se.
static int tocadorOuve(void) {
#ifdef NV_ANDROID
  return video_pronto() || video_tocando();
#else
  return video_pronto();
#endif
}
static void mandarSalto(void) {
  iniSegEm = SDL_GetTicks() | 1u;
  iniSegAntes = video_pos();
  video_buscar(iniSegPend);
  // Pausada continua pausada: o tocador podia voltar a tocar depois do seek
  // com a tecla mostrando Tocar (TCL, Hardware). Reafirma a pausa (idempotente).
  if (estado == LM_PAUSADO) video_pausar(1);
}
void lmus_buscar(double seg) {
  double d = lmus_dur();
  if (d > 0.0 && seg > d) seg = d;
  if (seg < 0) seg = 0;
  if (estado == LM_RESOLVENDO) { voltarSeg = seg; return; }   // ainda procurada: abre la
  if (estado != LM_TOCANDO && estado != LM_PAUSADO) return;
  // Ate la chegar, este e o lugar dela: para a barra, para o salto seguinte e
  // para a fonte que assumir se esta nao tocar.
  iniSegPend = seg; iniSegEm = 0;
#ifdef NV_ANDROID
  mandarSalto();
  if (!volumePronto) iniSegEm = 0;      // ele guarda-o ate abrir: confere-se entao
#else
  if (tocadorOuve()) mandarSalto();     // senao vai quando ele abrir
#endif
}
void lmus_aleatorio_alternar(void) { aleat = !aleat; refazerOrdem(atualIdx(), -1); }
void lmus_repetir_ciclar(void) { repet = (repet + 1) % 3; }
void lmus_parar(void) {
  pararSom();
  pthread_mutex_lock(&trava); gerRes++; pthread_mutex_unlock(&trava);
  nFila = 0; pos = 0; estado = LM_PARADO; radioPend = 0; pararDe[0] = 0;
  contEsquecer();
}

int lmus_estado(void) { return estado; }
// A fila acabou e a continuacao (musicas parecidas) ainda vem: vai tocar.
int lmus_esperando_continuacao(void) { return contEsperando && contPend; }
int lmus_tem(void) { return atualIdx() >= 0; }
int lmus_atual(LtItem *out) {
  int ci = atualIdx();
  if (ci < 0) return 0;
  if (out) *out = fila[ci];
  return 1;
}
int lmus_abrindo_id(const char *id) {
  int ci = atualIdx();
  return id && ci >= 0 && estado == LM_RESOLVENDO && !strcmp(fila[ci].id, id);
}
// Ha quantos segundos o salto foi mandado (o |1 pode estar 1 ms a frente do relogio).
static double saltoHa(void) {
  Sint32 d = iniSegEm ? (Sint32)(SDL_GetTicks() - iniSegEm) : 0;
  return d > 0 ? d / 1000.0 : 0.0;
}
// O tocador ja diz o lugar pedido (ou o que tocou desde entao)? Na Samsung o que ele
// diz fica parado no lugar antigo ate o salto acabar, e num salto lento para tras
// (-10) esse lugar passava por "o que tocou desde entao".
static int chegou(double p) {
#ifndef NV_ANDROID
  if (iniSegEm && iniSegAntes >= 0.0 && fabs(p - iniSegAntes) < 0.01 && fabs(iniSegAntes - iniSegPend) > 0.5) return 0;
#endif
  return p > iniSegPend - 2.5 && p < iniSegPend + 2.5 + saltoHa();
}
// Enquanto outra fonte e procurada e abre, o lugar em que ela vai continuar; e
// enquanto um salto nao acaba, o lugar dele.
double lmus_pos(void) {
  double p;
  if (estado == LM_RESOLVENDO) return voltarSeg;
  if (estado != LM_TOCANDO && estado != LM_PAUSADO) return 0.0;
  p = video_pos();
  return iniSegPend >= 0.0 && !chegou(p) ? iniSegPend : p;
}
double lmus_dur(void) {
  int ci = atualIdx();
  double d = (estado == LM_TOCANDO || estado == LM_PAUSADO) ? video_duracao() : 0.0;
  return d > 0 ? d : (ci >= 0 ? (double)fila[ci].duracao : 0.0);
}
int lmus_aleatorio(void) { return aleat; }
int lmus_repeticao(void) { return repet; }
int lmus_a_seguir(LtItem *out, int max) {
  int n = 0;
  for (int p = pos + 1; p < nFila && n < max; p++) out[n++] = fila[ordem[p]];
  return n;
}

static int temRede(void) {
  char *j = chamarKotlin("temRede", "");
  int r = !j || !strstr(j, "\"v\":0");
  free(j);
  return r;
}
static void falhou(const char *porque) {
  char m[300];
  int pausada = voltarPausado || estado == LM_PAUSADO;
  int ci = atualIdx(), semRede = ci >= 0 && !lmus_id_local(fila[ci].id) && !temRede();
  pararSom();
  snprintf(m, sizeof m, "%s", semRede ? i18n("Sem internet. Toque em Tocar quando ela voltar.")
           : naRadio() ? i18n("Esta rádio não respondeu. Tente outra.") : legacytube_bloqueio(porque) ? i18n(LT_MSG_BLOQUEIO) : i18n("Não deu para tocar esta música"));
  printf("[legacymusic] falha: %s\n", porque ? porque : "?");
  fflush(stdout);
  ilha_avisar("legacymusic", ILHA_ERRO, "aj_music", m, 4000u, 0);
  // Pula para a proxima, ate tres seguidas (rede caida nao vira laco). Pausada,
  // nada comeca sozinho: fica nesta, e Tocar tenta de novo.
  // Sem rede nenhuma a fila espera nesta musica: Tocar tenta de novo quando ela voltar.
  if (!naRadio() && !pausada && !semRede && ++falhas < 3 && avancar(1)) return;
  estado = LM_PARADO;
}

static const char *nomeTrecho(const char *cat) {
  if (!strcmp(cat, "sponsor")) return i18n("Patrocínio pulado");
  if (!strcmp(cat, "music_offtopic")) return i18n("Trecho sem música pulado");
  return i18n("Trecho pulado");
}

static void registrarHistorico(void) {
  int ci = atualIdx();
  if (ci < 0 || radio_eh(fila[ci].id)) return;
  marcarTocada(fila[ci].id);
  // Faixas locais ("loc:") ou de servidor proprio ("sub:") nunca entram no
  // historico compartilhado com a V1 nem no arquivo sincronizado pelo LegaSync.
  // As de addon ("adn:") tambem nao: a capa e o id delas sao do addon.
  lmaddon_tocou(fila[ci].id);
  if (lmus_id_local(fila[ci].id) || lmaddon_eh(fila[ci].id)) {
    if (histExt) histExt(&fila[ci]);
    return;
  }
  ltbib_hist_registrar(legacytube_bib(), LT_MUSICA, &fila[ci], 0.0, (double)fila[ci].duracao, (long long)time(NULL));
  legacytube_bib_gravar();
}

int lmus_audio_info(char *dst, size_t n) {
  if (!dst || !n) return 0;
  dst[0] = 0;
  if (!urlAtual[0] || !codecAtual[0] || (estado != LM_TOCANDO && estado != LM_PAUSADO)) return 0;
  if (kbpsAtual > 0) snprintf(dst, n, "%s %d kbps", codecAtual, kbpsAtual);
  else snprintf(dst, n, "%s", codecAtual);
  return 1;
}
int lmus_timer_restante_min(void) {
  Sint32 f;
  if (timerModo < 1 || timerModo > 4 || !timerFim) return 0;
  f = (Sint32)(timerFim - SDL_GetTicks());
  return f <= 0 ? 0 : (int)((f + 59999) / 60000);
}

// A PROXIMA da fila sem andar (a mesma conta de avancar(1)); NULL nenhuma ou
// imprevisivel (repetir tudo com aleatorio sorteia de novo).
static const LtItem *proximaDaFila(void) {
  int ci = atualIdx();
  if (ci < 0) return NULL;
  if (pararDe[0] && !strcmp(fila[ci].id, pararDe)) return NULL;
  if (repet == LM_REP_UMA) return &fila[ci];
  if (pos + 1 < nFila) return &fila[ordem[pos + 1]];
  if (repet == LM_REP_TUDO && !aleat && nFila > 0 && !contPend) return &fila[ordem[0]];
  return NULL;
}

// O TIMER PARA DORMIR (Ajustes > LegacyMusic): escolher arma de novo.
static void timerVigiar(void) {
  unsigned g = ajustes_lm_timer_geracao();
  int m = ajustes_lm_timer();
  if (g == timerGer && m == timerModo) return;
  timerGer = g; timerModo = m; timerParando = 0;
  timerFim = m >= 1 && m <= 4 ? SDL_GetTicks() + (Uint32)(m * 15) * 60u * 1000u : 0;
  printf("[legacymusic] timer: %s\n", m == 0 ? "desligado" : m == 5 ? "fim da musica" : "armado");
  fflush(stdout);
}
static void timerDisparou(void) {
  printf("[legacymusic] timer: parou a musica\n");
  fflush(stdout);
  if (estado == LM_TOCANDO) { video_pausar(1); estado = LM_PAUSADO; }
  ajustes_lm_timer_desligar();
  timerModo = 0; timerFim = 0; timerParando = 0; timerGer = ajustes_lm_timer_geracao();
  ilha_avisar("legacymusic", ILHA_INFO, "aj_moon", i18n("Timer para dormir: música pausada"), 4000u, 0);
}

// O VOLUME DA MUSICA (0..100), recalculado todo quadro: a transicao entre
// musicas (fade de entrada e de saida, metade do tempo escolhido cada) e os
// ultimos 10 s do timer. So manda ao backend quando muda.
static float rampa(double t, double dur) { float f = dur > 0 ? (float)(t / dur) : 1.0f; f = f < 0 ? 0 : f > 1 ? 1 : f; return f * f; }
static void volumeMusica(void) {
  double posS = video_pos(), dur = video_duracao();
  int entre = ajustes_lm_entre();
  float v = 1.0f;
  int alvo;
  if (entre > 0 && dur > (double)entre * 2.0 + 4.0) {
    double meia = entre * 0.5;
    v = fminf(v, rampa(posS, meia));
    if (proximaDaFila()) v = fminf(v, rampa(dur - posS, meia));
  }
  if (timerModo >= 1 && timerModo <= 4 && timerFim) {
    Sint32 falta = (Sint32)(timerFim - SDL_GetTicks());
    if (falta <= 10000) v = fminf(v, rampa(falta > 0 ? falta : 0, 10000.0));
  } else if (timerModo == 5 && dur > 12.0) v = fminf(v, rampa(dur - posS, 10.0));
  alvo = (int)(v * 100.0f + 0.5f);
  if (alvo != volEnviado && (abs(alvo - volEnviado) >= 2 || alvo == 0 || alvo == 100)) {
    video_volume(alvo);
    volEnviado = alvo;
  }
}

// Um addon pode nao dizer a duracao. A do tocador serve assim que se sabe: com
// ela e certo qual e a mesma musica no YouTube Music e nos outros addons.
static void duracaoDoTocador(void) {
  int ci = atualIdx();
  const char *u;
  double d;
  if (tocaVersao == LMK_CLIPE) return;   // the length of the video is not the length of the song
  if (ci < 0 || fila[ci].duracao > 0 || !urlAtual[0] || (estado != LM_TOCANDO && estado != LM_PAUSADO) || !lmaddon_eh(fila[ci].id)) return;
  if (!(u = video_url_atual()) || strcmp(u, urlAtual)) return;
  if ((d = video_duracao()) >= 1.0) fila[ci].duracao = (long)(d + 0.5);
}
// Ainda vale esperar por ela? Depois dos primeiros segundos, ou parada, nao.
static int esperaDuracao(int ci) {
  return fila[ci].duracao <= 0 && (estado == LM_RESOLVENDO || ((estado == LM_TOCANDO || estado == LM_PAUSADO) && !video_pronto()));
}
// Ela ja esta no lugar pedido? (Uma casca antiga pode recusar a posicao da
// abertura; o salto pedido antes do pronto o Android faz.)
static int abriuNoLugar(void) {
#ifdef NV_ANDROID
  if (video_retomada_inicial_estado() == 1) return 1;
#endif
  return fabs(video_pos() - iniSegPend) < 1.0;
}
// Leva a musica ao lugar pedido e espera que ela la chegue. A Samsung diz o
// lugar antigo ate o salto acabar, e a de 2018 a 2020, pausada, so salta quando
// volta a tocar: ha um prazo (a tocar), e se ela recusar o salto volta a valer o
// lugar dela. O Android so demora um instante depois do pronto: o que ele diz a
// seguir vale logo (uma fonte que nao salta recomeca do 0:00, e a barra tambem).
static void chegarAoLugar(void) {
  double p = video_pos();
  int certo = chegou(p);
#ifdef NV_ANDROID
  certo |= p > 0.5;
#endif
  if (iniSegPend < 0.0) return;
  if (!iniSegEm) {
    if (abriuNoLugar()) { iniSegEm = SDL_GetTicks() | 1u; iniSegAntes = -1.0; }
    else mandarSalto();
  } else if (certo) iniSegPend = -1.0;
  else if (estado == LM_PAUSADO) iniSegEm = SDL_GetTicks() | 1u;
  else if (saltoHa() > 8.0) iniSegPend = -1.0;
}

void lmus_passo(int naTela) {
  int pronto = 0, falha = 0;
  char erro[200] = "";
  timerVigiar();
  duracaoDoTocador();
#ifdef NV_ANDROID
  trocaSuavePasso(naTela);
#endif
  // YouTube did not answer about the video: its song plays, instead of a wheel that turns for ever.
  { static int g; static Uint32 desde;
    if (g != gerRes) { g = gerRes; desde = SDL_GetTicks(); }
    if (estado == LM_RESOLVENDO && tocaVersao == LMK_CLIPE && SDL_GetTicks() - desde > 25000u) { printf("[legacymusic] the video took too long\n"); fflush(stdout); if (!outraFonte(1)) falhou("video"); } }
  // O radio (ou a continuacao) da musica de um addon: primeiro o par dela no
  // YouTube Music, procurado em fundo.
  if ((radioPend && radioYt) || (contPend && contYt)) {
    int ci = atualIdx(), ehRadio = radioPend && radioYt, r = -1;
    char yt[24];
    if (ci >= 0 && !strcmp(fila[ci].id, ehRadio ? radioId : contDe)) r = esperaDuracao(ci) ? 0 : lmaddon_yt(&fila[ci], yt, sizeof yt);
    if (r > 0) {
      if (ehRadio) { radioYt = 0; listaPedir(L_RADIO, "radioMusica", yt); }
      else { contYt = 0; listaPedir(L_CONT, "radioMusica", yt); }
    } else if (r < 0) {
      if (ehRadio) { radioYt = 0; radioPend = 0; }
      else {
        int volta = contEsperando && naTela && repet == LM_REP_TUDO;
        // A pessoa saiu dela no meio da procura: quando voltar, pede de novo.
        if (ci < 0 || strcmp(fila[ci].id, contDe)) contDe[0] = 0;
        contYt = 0; contPend = 0; contEsperando = 0;
        if (volta) voltarAoComeco();
      }
    }
  }
  // O radio da fila chega mesmo com a tela fechada (vale na proxima vez).
  if (radioPend && !radioYt) {
    int e = lmus_lista_estado(L_RADIO);
    if (e == LT_PRONTO) { radioPend = 0; radioAplicar(); }
    else if (e == LT_ERRO) radioPend = 0;
  }
  if (contPend && !contYt) {
    int e = lmus_lista_estado(L_CONT);
    if (e == LT_PRONTO) { contPend = 0; if (!naTela) contEsperando = 0; contAplicar(); }   // fora da tela nada toca
    else if (e == LT_ERRO) {   // sem continuacao: para, como antes (com Repetir tudo, volta ao comeco)
      int volta = contEsperando && naTela && repet == LM_REP_TUDO;
      contPend = 0; contEsperando = 0;
      if (volta) voltarAoComeco();
    }
  }
  if (!naTela) {
    // Fora da LegacyMusic: o som para, a fila fica (Tocar retoma a atual).
    if (estado != LM_PARADO) {
      pararSom();
      pthread_mutex_lock(&trava); gerRes++; pthread_mutex_unlock(&trava);
      estado = LM_PARADO;
    }
    return;
  }
  // Outro dono tomou o backend (o player, um trailer): a musica cede.
  if (urlAtual[0]) {
    const char *u = video_url_atual();
    if (player_aberto() || trailer_aberto() || !u || strcmp(u, urlAtual)) {
      urlAtual[0] = 0;
      if (velAplicada != 100) { video_velocidade(100); velAplicada = 100; }
      if (estado == LM_TOCANDO || estado == LM_PAUSADO) estado = LM_PARADO;
    }
  }
  pthread_mutex_lock(&trava);
  if (res.ger == gerRes && estado == LM_RESOLVENDO) {
    if (res.pronto) { pronto = 1; res.pronto = 0; }
    else if (res.falhou) { falha = 1; res.falhou = 0; snprintf(erro, sizeof erro, "%s", res.erro); }
  }
  pthread_mutex_unlock(&trava);
  if (falha) { falhou(erro); return; }
  if (pronto) {
    int ci = atualIdx(), abriu;
    char cab[440];
    if (ci < 0 || !video_iniciar_auto()) { falhou("sem backend"); return; }
    // A escolha da pessoa libera o backend: mini-player de canal, video retido, trailer.
    if (player_mini_ativo()) player_fechar_mini();
    if (player_retido()) player_descartar_retido();
    if (trailer_aberto()) trailer_fechar();
    if (video_ativo()) video_parar();
    tocaVersao = res.versao;
    if (res.par.tipo && !parSabido) tocaPar = res.par;
    nClT = 0; clDur = 0.0; semImagem = 0; imagemEm = 0;
    if (tocaVersao == LMK_CLIPE) {   // its own places: they turn a place of the song into one of the video
      memcpy(clT, res.tr, sizeof clT); nClT = res.nTr; clDur = (double)res.dur;
      if (voltarSeg > 0.5) { voltarSeg = lmk_para_clipe(clT, nClT, voltarSeg); if (clDur > 8.0 && voltarSeg > clDur - 4.0) voltarSeg = clDur - 4.0; }
    } else {   // from a longer video: never past the end of the song, which would skip it
      double fim = res.dur > 0 ? (double)res.dur : (double)tocaPar.musica.dur;
      if (fim > 8.0 && voltarSeg > fim - 4.0) voltarSeg = voltarSeg > fim + 10.0 ? 0.0 : fim - 4.0;
    }
    snprintf(cab, sizeof cab, "User-Agent: %s", res.ua);
    video_definir_cabecalhos(res.ua[0] ? cab : "");
    video_definir_dv(0);
    video_definir_mp4(1);
    snprintf(fonteAtual, sizeof fonteAtual, "%s", res.fonte);
    som_musica_url(res.url);   // o som desta abertura e o da LegacyMusic (som.h)
    som_musica_id(fila[ci].id);   // um volume so por musica
#ifdef NV_ANDROID
    video_definir_recorte_tempo(res.url, res.iniSeg, res.fimSeg);
#endif
#ifdef NV_ANDROID
    // A mesma musica noutra fonte abre ja no lugar, sem tocar o comeco antes.
    abriu = voltarSeg > 0.5 ? video_tocar_posicao(res.url, voltarSeg) : video_tocar(res.url);
#else
    abriu = video_tocar(res.url);
#endif
    if (!abriu) {
#ifdef NV_ANDROID
      video_definir_recorte_tempo("", 0.0, 0.0);
#endif
      if (tocaVersao == LMK_CLIPE) voltarSeg = lmk_para_musica(clT, nClT, voltarSeg);   // a place in the song again
      if (outraFonte(1)) return;
      falhou("video_tocar"); return;
    }
    snprintf(urlAtual, sizeof urlAtual, "%s", res.url);
    snprintf(codecAtual, sizeof codecAtual, "%s", res.codec);
    snprintf(origemAtual, sizeof origemAtual, "%s", res.origem);
    kbpsAtual = res.kbps; bitsAtual = res.bits; hzAtual = res.hz;
    iniSegPend = -1.0; iniSegEm = 0;
#ifndef NV_ANDROID
    if (res.iniSeg > 0.5) iniSegPend = res.iniSeg;
#endif
    if (voltarSeg > 0.5) iniSegPend = voltarSeg;
    voltarSeg = 0.0;
    volEnviado = -1;
    // VELOCIDADE (Ajustes > LegacyMusic), mantendo o tom; o backend aplica
    // quando o pipeline fica pronto.
    velAplicada = naRadio() ? 100 : ajustes_lm_velocidade();
    if (velAplicada != 100 && video_velocidade_suportada()) video_velocidade(velAplicada);
    else velAplicada = 100;
    memcpy(trechos, res.tr, sizeof trechos);
    nTrechos = res.nTr; pulados = 0; volumePronto = 0;
    if (tocaVersao == LMK_CLIPE) {   // the story of the video is watched, not skipped; only what was paid for goes
      nTrechos = 0;
      for (int i = 0; i < res.nTr; i++) if (strcmp(res.tr[i].categoria, "music_offtopic")) trechos[nTrechos++] = res.tr[i];
    }
    // O resolver traz titulo, artista, capa e duracao melhores que a lista.
    if (res.titulo[0]) snprintf(fila[ci].titulo, sizeof fila[ci].titulo, "%s", res.titulo);
    if (!fila[ci].canal[0] && res.canal[0]) snprintf(fila[ci].canal, sizeof fila[ci].canal, "%s", res.canal);
    if (!fila[ci].capa[0] && res.capa[0]) snprintf(fila[ci].capa, sizeof fila[ci].capa, "%s", res.capa);
    if (tocaPar.tipo == LMK_CLIPE && tocaPar.musica.id[0]) nomesDaMusica(ci, &tocaPar.musica);
    if (res.dur > 0 && (tocaVersao != LMK_CLIPE || tocaPar.tipo == LMK_CLIPE)) fila[ci].duracao = res.dur;
    estado = LM_TOCANDO;
    registrarHistorico();
    printf("[legacymusic] tocando %s\n", fila[ci].id);
    fflush(stdout);
    if (voltarPausado) { voltarPausado = 0; video_pausar(1); estado = LM_PAUSADO; }   // trocou de fonte pausada
    return;
  }
  if (!urlAtual[0] || (estado != LM_TOCANDO && estado != LM_PAUSADO)) return;
  // O trailer mudo de antes pode ter deixado o volume em 0: o volume da musica
  // e mandado assim que o backend fica pronto, e depois so quando muda.
  if (tocadorOuve()) {
    // A LG e a Samsung nao ouvem a pausa pedida antes do pronto.
    if (!volumePronto && estado == LM_PAUSADO) video_pausar(1);
    volumePronto = 1; volumeMusica();
    chegarAoLugar();
  }
  if (video_falhou()) { if (outraFonte(1)) return; falhou("backend"); return; }
  imagemPasso();
  // O timer para dormir (minutos): o volume ja desceu nos ultimos 10 s.
  if (estado == LM_TOCANDO && timerModo >= 1 && timerModo <= 4 && timerFim &&
      (Sint32)(SDL_GetTicks() - timerFim) >= 0) { timerDisparou(); return; }
  if (naRadio() && video_terminou()) {   // a station never ends: it was cut, and comes back
    static Uint32 voltou;
    if (!voltou || SDL_GetTicks() - voltou > 90000u) falhas = 0;
    voltou = SDL_GetTicks();
    if (++falhas > 3) falhou("radio"); else resolverAtual();
    return;
  }
  if (video_terminou()) {
    falhas = 0;
    if (timerModo == 5) {   // "Fim da musica": para aqui, sem a proxima
      pararSom(); estado = LM_PARADO; timerDisparou();
      return;
    }
    if (parouNaMarcada()) return;
    if (!avancar(1)) {
      // Fim da fila sem repetir: segue com musicas parecidas com a ultima
      // (o pedido normalmente ja saiu quando ela comecou; se nao, sai agora).
      if (!contPend && !radioPend && repet != LM_REP_UMA && strcmp(contDe, fila[atualIdx()].id)) contPedir();
      if (contPend) contEsperando = 1;
      pararSom(); estado = LM_PARADO;
    }
    return;
  }
  // SEM INTERVALO / TRANSICAO: a proxima e resolvida nos ultimos 30 s.
  if (estado == LM_TOCANDO && ajustes_lm_entre() >= 0 && timerModo != 5) {
    double d = video_duracao(), ps = video_pos();
    const LtItem *px = proximaDaFila();
    if (px && px->id[0] && d > 0 && d - ps < 30.0 && d - ps > 1.0 && strcmp(preId, px->id)) {
      snprintf(preId, sizeof preId, "%s", px->id);   // uma vez por musica (falhou: resolve na hora)
      pedirResolver(px, D_PRE, 0);
    }
  }
  // A ultima da fila tocando: a continuacao e pedida ja, para nao haver pausa.
  if (estado == LM_TOCANDO && !contPend && !radioPend && repet != LM_REP_UMA && nFila > 0 && pos == nFila - 1 &&
      strcmp(contDe, fila[atualIdx()].id))
    contPedir();
  // Enquanto ela nao chega ao lugar certo, o que o tocador diz nao conta.
  if (estado == LM_TOCANDO && nTrechos && iniSegPend < 0.0) {
    int q = -1;
    double fim = legacytube_trecho_em(trechos, nTrechos, video_pos(), &pulados, &q);
    if (fim > 0) {
      video_buscar(fim);
      ilha_avisar("sponsorblock", ILHA_INFO, "aj_fast-forward",
                  q >= 0 ? nomeTrecho(trechos[q].categoria) : i18n("Trecho pulado"), 2500u, 0);
    }
  }
  passoMelhorar();
}

int lmus_audio_detalhe(char *codec, size_t nc, int *bits, int *hz, int *kbps,
                       char *origem, size_t no) {
  if (!codecAtual[0]) return 0;
  if (codec && nc) snprintf(codec, nc, "%s", codecAtual);
  if (bits) *bits = bitsAtual;
  if (hz) *hz = hzAtual;
  if (kbps) *kbps = kbpsAtual;
  if (origem && no) snprintf(origem, no, "%s", origemAtual);
  return 1;
}

int lmus_fila_mover(int kAseguir, int dir) {
  int i1 = pos + 1 + kAseguir;
  int i2 = i1 + (dir < 0 ? -1 : 1);
  if (i1 <= pos || i1 >= nFila || i2 <= pos || i2 >= nFila) return 0;
  if (!aleat) {   // sem aleatorio a lista E a ordem: mudar so `ordem` perdia-se na proxima vez que ela fosse refeita
    LtItem t = fila[ordem[i1]];
    fila[ordem[i1]] = fila[ordem[i2]]; fila[ordem[i2]] = t;
    return 1;
  }
  int tmp = ordem[i1];
  ordem[i1] = ordem[i2];
  ordem[i2] = tmp;
  return 1;
}

int lmus_fila_adicionar(const LtItem *it) {
  if (!it || !it->id[0]) return 0;
  if (atualIdx() < 0) { lmus_tocar_lista(it, 1, 0); return 1; }
  return filaAcrescentar(it, 1);
}
int lmus_fila_tirar(int k) {
  int o = pos + 1 + k, i;
  if (k < 0 || o >= nFila) return 0;
  i = ordem[o];
  if (!strcmp(fila[i].id, pararDe)) pararDe[0] = 0;
  memmove(&fila[i], &fila[i + 1], sizeof *fila * (size_t)(nFila - i - 1));
  memmove(&ordem[o], &ordem[o + 1], sizeof *ordem * (size_t)(nFila - o - 1));
  nFila--;
  for (int j = 0; j < nFila; j++) if (ordem[j] > i) ordem[j]--;
  return 1;
}
