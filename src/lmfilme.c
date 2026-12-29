// See lmfilme.h.
#include "lmfilme.h"
#include "dados.h"
#include "gfx.h"
#include "js.h"
#include "lmaddon_core.h"
#include "androidcache.h"
#include "lmclipe.h"
#include "lmmove.h"
#include "lmstudio_lib.h"
#include "lmusica.h"
#include "lmvisual.h"
#include "perfis.h"
#include "perfiltv.h"
#include "rede.h"
#include <SDL2/SDL.h>
#include <dirent.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <utime.h>
#ifdef NV_ANDROID
#include <jni.h>
#endif

#include "lmfilme_puro.inc"

#define N_GUARDA 60
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

// --- the bridge (CapaViva.kt) --------------------------------------------------------------------
#ifdef NV_ANDROID
static char *kotlin(const char *acao, const char *arg) {   // any thread; free()
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = env ? (jobject)SDL_AndroidGetActivity() : NULL;
  jclass cls = NULL;
  jmethodID m = NULL;
  jbyteArray jr = NULL;
  char *r = NULL;
  if (!env || !act) return NULL;
  cls = (*env)->GetObjectClass(env, act);
  if (cls) m = (*env)->GetMethodID(env, cls, "capaViva", "(Ljava/lang/String;Ljava/lang/String;)[B");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); m = NULL; }
  if (m) {
    jstring a = (*env)->NewStringUTF(env, acao), b = (*env)->NewStringUTF(env, arg);
    if (a && b && !(*env)->ExceptionCheck(env)) jr = (jbyteArray)(*env)->CallObjectMethod(env, act, m, a, b);
    if (a) (*env)->DeleteLocalRef(env, a);
    if (b) (*env)->DeleteLocalRef(env, b);
  }
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); jr = NULL; }
  if (jr) {
    jsize k = (*env)->GetArrayLength(env, jr);
    if ((r = malloc((size_t)k + 1))) { (*env)->GetByteArrayRegion(env, jr, 0, k, (jbyte *)r); r[k] = 0; }
    (*env)->DeleteLocalRef(env, jr);
  }
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return r;
}
static int quadroDe(unsigned tex, float *m) {   // the GL thread; m[18]
  static jmethodID id;
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = env ? (jobject)SDL_AndroidGetActivity() : NULL;
  jfloatArray a;
  int r = 4;
  if (!act) return 4;
  if (!id) { jclass c = (*env)->GetObjectClass(env, act); id = (*env)->GetMethodID(env, c, "capaVivaQuadro", "(I[F)I"); (*env)->DeleteLocalRef(env, c); }
  if (id && !(*env)->ExceptionCheck(env) && (a = (*env)->NewFloatArray(env, 18))) {
    r = (*env)->CallIntMethod(env, act, id, (jint)tex, a);
    if (!(*env)->ExceptionCheck(env)) (*env)->GetFloatArrayRegion(env, a, 0, 18, m);
    (*env)->DeleteLocalRef(env, a);
  }
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionDescribe(env); (*env)->ExceptionClear(env); r = 4; }   // said in the log: silent, it cost three builds
  (*env)->DeleteLocalRef(env, act);
  return r;
}
#define TEX_EXT 0x8D65
#else
static char *kotlin(const char *acao, const char *arg) { (void)acao; (void)arg; return NULL; }
static int quadroDe(unsigned tex, float *m) { (void)tex; (void)m; return 4; }
#endif

static void aspas(const char *s, char *d, size_t n) {   // for a JSON text
  size_t k = 0;
  for (; *s && k + 3 < n; s++) { if (*s == '"' || *s == '\\') d[k++] = '\\'; if ((unsigned char)*s >= 32) d[k++] = *s; }
  d[k] = 0;
}

// --- what is kept ----------------------------------------------------------------------------------
static LmfGuardado gua[N_GUARDA];
static int nGua, donoG = -1000;
static void nomes(int p, char *d, size_t n) { snprintf(d, n, "legacymusic-capas-p%d.txt", p); }
static void carregar(void) {
  int p = perfis_ativo();
  char a[48], *t;
  if (p == donoG) return;
  nomes(p, a, sizeof a); t = dados_ler(a);
  nGua = lmf_ler(t, gua, N_GUARDA); free(t); donoG = p;
}
static void gravar(void) {
  char a[48], *t = malloc(8192);
  nomes(donoG, a, sizeof a);
  if (t && lmf_escrever(gua, nGua, t, 8192)) dados_gravar(a, t);
  free(t);
}
static const char *pasta(void) {
  static char d[1024];
  if (!d[0] && dados_dir()[0]) { snprintf(d, sizeof d, "%s/capas-vivas", dados_dir()); mkdir(d, 0700); }
  return d;
}
static void arquivo(const char *ch, char *d, size_t n) { snprintf(d, n, "%s/p%d-%s.film", pasta(), donoG, ch); }
static int gualugar(const char *ch) { for (int i = 0; i < nGua; i++) if (!strcmp(gua[i].chave, ch)) return i; return -1; }
static void chaveDe(const LtItem *it, char *d, size_t n) {
  char c[640];
  snprintf(c, sizeof c, "%s", it->capa);
  if (lmus_id_local(it->id)) lmstudio_lib_capa_url(it->id, c, sizeof c);
  lmf_chave(c, it->id, d, n);
}
const char *lmfilme_chegada(void) { static char d[1100]; snprintf(d, sizeof d, "%s/chegada.tmp", pasta()); return d; }

static void esquecerFonte(void);
int lmfilme_guardar(const LtItem *it, long ini, long dur, float cx, float cy) {
  LmfGuardado g = { .ini = ini < 0 ? 0 : ini, .dur = dur < 1000 ? 1000 : dur > LMF_MAX_MS ? LMF_MAX_MS : dur, .cx = cx, .cy = cy };
  char a[1200];
  int i;
  carregar();
  chaveDe(it, g.chave, sizeof g.chave);
  i = gualugar(g.chave);
  if (i < 0 && nGua >= N_GUARDA) return 0;
  arquivo(g.chave, a, sizeof a);
  lmfilme_provar(NULL);
  if (rename(lmfilme_chegada(), a)) return 0;
  if (i < 0) i = nGua++;
  gua[i] = g; gravar(); esquecerFonte();
  return 1;
}
void lmfilme_mudar(const LtItem *it, long ini, long dur, float cx, float cy) {
  char c[20];
  int i;
  carregar(); chaveDe(it, c, sizeof c);
  if ((i = gualugar(c)) < 0) return;
  gua[i].ini = ini; gua[i].dur = dur > LMF_MAX_MS ? LMF_MAX_MS : dur; gua[i].cx = cx; gua[i].cy = cy;
  gravar(); esquecerFonte();
}
void lmfilme_tirar(const LtItem *it) {
  char c[20], a[1200];
  int i;
  carregar(); chaveDe(it, c, sizeof c);
  if ((i = gualugar(c)) < 0) return;
  arquivo(c, a, sizeof a); lmfilme_provar(NULL); remove(a);
  memmove(&gua[i], &gua[i + 1], sizeof *gua * (size_t)(--nGua - i));
  gravar(); esquecerFonte();
}
static long pecaIni(const char *id, long padrao) {   // "id start", one per line
  char *t = dados_ler("legacymusic-pecas.txt"), b[16];
  long v, r = padrao;
  for (const char *p = t; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL) if (sscanf(p, "%15s %ld", b, &v) == 2 && !strcmp(b, id)) { r = v; break; }
  free(t);
  return r;
}
static LmfPecas pecas;   // of `pecasDe`
static char pecasDe[64];
static int pecasEst;     // 0 none, 2 being asked, 1 ready, -1, -2
static Uint32 pecasEm;
void lmfilme_peca_escolher(const char *id, long ini) {
  char *t = dados_ler("legacymusic-pecas.txt"), *n = malloc(12000);
  size_t k;
  int linhas = 0;
  if (n) {
    k = (size_t)snprintf(n, 12000, "%s %ld\n", id, ini);
    for (const char *p = t; p && *p && linhas < 400;) {
      const char *f = strchr(p, '\n');
      size_t l = f ? (size_t)(f - p + 1) : strlen(p);
      if (strncmp(p, id, strlen(id)) && k + l < 11999) { memcpy(n + k, p, l); k += l; linhas++; }
      p = f ? f + 1 : NULL;
    }
    n[k] = 0;
    dados_gravar("legacymusic-pecas.txt", n);
  }
  free(t); free(n);
  pthread_mutex_lock(&trava); if (!strcmp(pecas.id, id)) pecas.f.ini = ini; pthread_mutex_unlock(&trava);
  esquecerFonte();
}

// --- looking for the film of a song ------------------------------------------------------------------
typedef struct { LtItem it; int pecaTambem, ger, soPecas, animada; } Pedido;
static LmfFonte fonte;          // of `fonteDe`
static char fonteDe[64];
static int fonteEst, gerF;      // 0 not asked, 2 being asked, 1 known
static void esquecerFonte(void) { pthread_mutex_lock(&trava); fonteDe[0] = 0; fonteEst = 0; gerF++; pthread_mutex_unlock(&trava); }

#include "lmfilme_animada.inc"

void lmfilme_rever(void) { esquecerFonte(); }
static int acharPecas(const LtItem *it, LmfPecas *o) {   // a thread that may wait
  LmkPar par;
  char *j, k[12];
  const char *f;
  memset(o, 0, sizeof *o);
  if (lmus_id_local(it->id) && !it->titulo[0]) return -1;
  j = legacytube_chamar("redeCelular", "");
  if (j && strstr(j, "\"v\":1")) { free(j); return -2; }   // mobile data: only what the song needs
  free(j);
  lmk_par_agora(it, 0, 1, &par);
  if (!par.clipe.id[0]) return -1;
  if (!(j = legacytube_chamar("pecas", par.clipe.id))) return -2;
  f = j + strlen(j);
  if (!js_texto(j, f, "url", o->f.uri, sizeof o->f.uri)) { free(j); return -2; }
  js_texto(j, f, "ua", o->f.ua, sizeof o->f.ua); js_texto(j, f, "tira", o->tira, sizeof o->tira);
  o->total = (long)js_num(j, f, "dur", 0); o->larg = js_int(j, f, "larg", 0); o->alt = js_int(j, f, "alt", 0);
  for (int i = 0; i < 3; i++) {
    snprintf(k, sizeof k, "img%d", i); js_texto(j, f, k, o->img[i], sizeof o->img[i]);
    snprintf(k, sizeof k, "ini%d", i); o->ini[i] = (long)js_num(j, f, k, 0);
  }
  free(j);
  snprintf(o->id, sizeof o->id, "%.15s", par.clipe.id);
  o->f.tipo = LMF_PECA; o->f.dur = 8000; o->f.cx = o->f.cy = 0.5f;
  o->f.ini = pecaIni(o->id, o->ini[0]);
  return 1;
}
static void *fio(void *a) {
  Pedido *p = a;
  LmfFonte f;
  memset(&f, 0, sizeof f);
  if (!p->soPecas && !strncmp(p->it.id, "loc:", 4)) {
    char url[1100] = "", c[16], o[24], *r;
    int b, h, k;
    double i0, i1;
    if (lmstudio_lib_resolver(p->it.id, url, sizeof url, c, sizeof c, &b, &h, &k, o, sizeof o, &i0, &i1) && url[0] && (r = kotlin("aolado", url))) {
      if (r[0]) { f.tipo = LMF_PASTA; snprintf(f.uri, sizeof f.uri, "%s", r); f.dur = LMF_MAX_MS; f.cx = f.cy = 0.5f; }
      free(r);
    }
  }
  if (!f.tipo && !p->soPecas && p->animada) acharAnimada(&p->it, p->ger, &f);
  if (!f.tipo && p->pecaTambem) {
    LmfPecas *q = malloc(sizeof *q);
    int e = q ? acharPecas(&p->it, q) : -2;
    pthread_mutex_lock(&trava);
    if (!strcmp(pecasDe, p->it.id)) { pecasEst = e; pecasEm = SDL_GetTicks(); if (e == 1) pecas = *q; }
    pthread_mutex_unlock(&trava);
    if (e == 1) f = q->f;
    free(q);
  }
  pthread_mutex_lock(&trava);
  if (!p->soPecas && p->ger == gerF && !strcmp(fonteDe, p->it.id)) { fonte = f; fonteEst = 1; }
  if (pecasEst == 2 && !p->soPecas && !strcmp(pecasDe, p->it.id)) pecasEst = 0;   // there was another film: nobody asked about the official one
  pthread_mutex_unlock(&trava);
  free(p);
  return NULL;
}
static int lancar(const LtItem *it, int pecaTambem, int ger, int soPecas, int animada) {
  Pedido *p = malloc(sizeof *p);
  pthread_t t;
  if (!p) return 0;
  *p = (Pedido){ *it, pecaTambem, ger, soPecas, animada };
  if (pthread_create(&t, NULL, fio, p)) { free(p); return 0; }
  pthread_detach(t);
  return 1;
}
int lmfilme_da_musica(const LtItem *it, LmfFonte *f) {
  char c[20];
  int i, r = 0;
  carregar(); chaveDe(it, c, sizeof c);
  if ((i = gualugar(c)) >= 0) {
    struct stat s;
    memset(f, 0, sizeof *f);
    arquivo(c, f->uri, sizeof f->uri);
    if (!stat(f->uri, &s) && s.st_size > 0) { f->tipo = LMF_MEU; f->ini = gua[i].ini; f->dur = gua[i].dur; f->cx = gua[i].cx; f->cy = gua[i].cy; return LMF_MEU; }
  }
  pthread_mutex_lock(&trava);
  if (fonteEst == 1 && fonte.tipo == LMF_PASTA && !strcmp(fonteDe, it->id)) { *f = fonte; r = LMF_PASTA; }
  pthread_mutex_unlock(&trava);
  return r;
}
int lmfilme_pecas(const LtItem *it, LmfPecas *p) {
  int e, pedir = 0;
  pthread_mutex_lock(&trava);
  if (strcmp(pecasDe, it->id)) { snprintf(pecasDe, sizeof pecasDe, "%s", it->id); pecasEst = 0; }
  if (pecasEst == -2 && SDL_GetTicks() - pecasEm > 15000u) pecasEst = 0;
  if (pecasEst == 1 && SDL_GetTicks() - pecasEm > 3u * 3600u * 1000u) pecasEst = 0;   // the link is about to expire
  if (!pecasEst) { pecasEst = 2; pedir = 1; }
  e = pecasEst;
  if (e == 1) *p = pecas;
  pthread_mutex_unlock(&trava);
  if (pedir && !lancar(it, 1, 0, 1, 0)) { pthread_mutex_lock(&trava); pecasEst = -2; pecasEm = SDL_GetTicks(); pthread_mutex_unlock(&trava); }
  return e == 2 ? 0 : e;
}

// --- the picture ---------------------------------------------------------------------------------------
static GLuint tex;
static unsigned texGer;
static LmfFonte aberta, prova;
static int temAberta, temProva, falha, voltaV, parado;
static Uint32 voltaEm, fechaEm;
static int mostrando;   // LMF_* on the cover of the song

static int mesma(const LmfFonte *a, const LmfFonte *b) { return a->ini == b->ini && a->dur == b->dur && !strcmp(a->uri, b->uri); }
static void fechar(void) {
  if (temAberta) free(kotlin("fechar", ""));
  temAberta = 0; voltaV = 0; falha = 0; parado = 0;
}
static void abrir(const LmfFonte *f) {
  char *a = malloc(4096), u[2400], ua[260];
  aspas(f->uri, u, sizeof u); aspas(f->ua, ua, sizeof ua);
  if (a) { snprintf(a, 4096, "{\"uri\":\"%s\",\"ua\":\"%s\",\"ini\":%ld,\"dur\":%ld}", u, ua, f->ini, f->dur); free(kotlin("abrir", a)); free(a); }
  aberta = *f; temAberta = 1; falha = 0; voltaV = 0; parado = 0;
}
void lmfilme_provar(const LmfFonte *f) {
  if (f) { prova = *f; temProva = 1; } else temProva = 0;
}
int lmfilme_agora(void) { return mostrando; }
void lmfilme_parar(void) { fechar(); mostrando = 0; }

// Which film the cover of the song should be now; 0 = none.
static int querido(LmfFonte *f) {
  const LmVisual *v = lmvisual();
  LtItem it;
  int pedir = 0, r = 0, g = 0;
  if (v->capaViva == LMM_PARADA || (!v->capaFilme && !v->capaPeca && !v->capaAnimada) || !lmus_atual(&it) || !it.id[0]) return 0;
  if (lmus_versao() == LMK_CLIPE && (lmus_estado() == LM_TOCANDO || lmus_estado() == LM_PAUSADO)) return 0;   // the official video itself is on: one decoder is enough
  if (v->capaFilme && lmfilme_da_musica(&it, f)) return f->tipo;
  if (!v->capaPeca && !v->capaAnimada && strncmp(it.id, "loc:", 4)) return 0;
  if (lmus_estado() == LM_RESOLVENDO) return 0;   // the song first
  pthread_mutex_lock(&trava);
  if (strcmp(fonteDe, it.id)) { snprintf(fonteDe, sizeof fonteDe, "%s", it.id); fonteEst = 2; g = ++gerF; pedir = 1;
    if (v->capaPeca) { snprintf(pecasDe, sizeof pecasDe, "%s", it.id); pecasEst = 2; } }
  else if (fonteEst == 1 && fonte.tipo && (fonte.tipo == LMF_PASTA ? v->capaFilme : fonte.tipo == LMF_ANIMADA ? v->capaAnimada : v->capaPeca)) { *f = fonte; r = fonte.tipo; }
  pthread_mutex_unlock(&trava);
  if (pedir) lancar(&it, v->capaPeca, g, 0, v->capaAnimada);
  return r;
}

// A film that has just opened needs its first picture, even with the song paused.
static Uint32 abriuEm;
static int descansa(Uint32 agora) { return agora - abriuEm > 3000u; }
int lmfilme_passo(unsigned agora, int toca, int provaQuer, LmfQuadro *q) {
  LmfFonte f;
  float m[18];
  int quer = provaQuer && temProva ? 2 : toca && querido(&f) ? 1 : 0, r;
  mostrando = 0;
  if (quer == 2) f = prova;
  if (!quer) { if (temAberta) { if (!fechaEm) fechaEm = agora; if (agora - fechaEm > 1500u) { fechar(); fechaEm = 0; } } return 0; }
  fechaEm = 0;
  if (!tex || texGer != gfx_ctx_geracao()) {
    free(kotlin("contexto", "")); temAberta = 0;   // a new GL context: what the decoder drew on is gone
    glGenTextures(1, &tex); texGer = gfx_ctx_geracao();
#ifdef NV_ANDROID
    glActiveTexture(GL_TEXTURE0); glBindTexture(TEX_EXT, tex);
    glTexParameteri(TEX_EXT, GL_TEXTURE_MIN_FILTER, GL_LINEAR); glTexParameteri(TEX_EXT, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(TEX_EXT, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(TEX_EXT, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glBindTexture(TEX_EXT, 0);
#endif
  }
  if (!temAberta || !mesma(&aberta, &f)) { abrir(&f); abriuEm = agora; }
  else if (falha) return 0;
  aberta.cx = f.cx; aberta.cy = f.cy;
  { int p = quer == 1 && lmus_estado() != LM_TOCANDO && descansa(agora);   // paused: the picture stays, the decoder rests
    if (p != parado) { parado = p; free(kotlin(p ? "parar" : "andar", "")); } }
  r = quadroDe(tex, m);
  if (r & 4) { falha = 1; printf("[movingcover] the film does not play here\n"); fflush(stdout); return 0; }
  if (!(r & 1)) return 0;
  if (r & 2) { voltaV = 1; voltaEm = agora; }
  q->tex = tex; memcpy(q->m, m, sizeof q->m);
  { float asp = m[17] > 0.0f ? m[16] / m[17] : 1.0f;
    if (f.tipo == LMF_PECA) { q->corte[0] = q->corte[1] = 0.0f; q->corte[2] = q->corte[3] = 1.0f; q->asp = asp; }
    else { lmf_quadrado(asp, f.cx, f.cy, q->corte); q->asp = 1.0f; } }
  q->volta = 1.0f;
  if (voltaV && f.tipo != LMF_ANIMADA) { if (agora - voltaEm < 700u) q->volta = 0.14f; else voltaV = 0; }
  if (quer == 1) mostrando = f.tipo;
  return quer;
}

// --- a file: its strip; the gallery -----------------------------------------------------------------------
static struct { char uri[1100], jpg[1100]; int est; long dur; int larg, alt; } tir;   // est 0 none, 2 making, 1, -1
static void *fioTira(void *a) {
  char *arg = a, *r = kotlin("tira", arg);
  const char *f = r ? r + strlen(r) : NULL;
  pthread_mutex_lock(&trava);
  if (r && r[0]) { tir.dur = (long)js_num(r, f, "dur", 0); tir.larg = js_int(r, f, "larg", 0); tir.alt = js_int(r, f, "alt", 0); }
  tir.est = r && r[0] && tir.dur > 0 && tir.larg > 0 && tir.alt > 0 ? 1 : -1;
  pthread_mutex_unlock(&trava);
  free(r); free(arg);
  return NULL;
}
int lmfilme_tira(const char *uri, char *dst, size_t n, long *dur, int *larg, int *alt) {
  static int vez;
  int e;
  char k[1200];
  struct stat s;
  pthread_t t;
  // A new film may come under the same name: its size and time are part of what is remembered.
  if (uri[0] == '/' && !stat(uri, &s)) snprintf(k, sizeof k, "%s#%ld.%ld", uri, (long)s.st_size, (long)s.st_mtime); else snprintf(k, sizeof k, "%s", uri);
  pthread_mutex_lock(&trava);
  if (tir.est != 2 && strncmp(tir.uri, k, sizeof tir.uri - 1)) {
    char *a = malloc(4096), u[2400], d[2400];
    if (tir.jpg[0]) remove(tir.jpg);
    snprintf(tir.uri, sizeof tir.uri, "%s", k); snprintf(tir.jpg, sizeof tir.jpg, "%s/tira%d.jpg", pasta(), ++vez);
    aspas(uri, u, sizeof u); aspas(tir.jpg, d, sizeof d);
    tir.est = 2;
    if (a) snprintf(a, 4096, "{\"uri\":\"%s\",\"dst\":\"%s\"}", u, d);
    if (!a || pthread_create(&t, NULL, fioTira, a)) { tir.est = -1; free(a); } else pthread_detach(t);
  }
  e = tir.est;
  if (e == 1) { snprintf(dst, n, "%s", tir.jpg); *dur = tir.dur; *larg = tir.larg; *alt = tir.alt; }
  pthread_mutex_unlock(&trava);
  return e == 2 ? 0 : e;
}
void lmfilme_escolher(void) { free(kotlin("escolher", lmfilme_chegada())); }
int lmfilme_escolhido(void) { char *r = kotlin("escolhido", ""); int c = r ? r[0] : 0; free(r); return c; }
