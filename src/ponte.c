// See ponte.h.
#include "ponte.h"
#include "rede.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <SDL2/SDL.h>
#ifdef NV_ANDROID
#include <jni.h>
int ponte_existe(void) { return 1; }
char *ponte(const char *acao, const char *arg) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act = env ? (jobject)SDL_AndroidGetActivity() : NULL;
  jclass cls;
  jmethodID m = NULL;
  jbyteArray jr = NULL;
  char *r = NULL;
  if (!env || !act) return NULL;
  cls = (*env)->GetObjectClass(env, act);
  if (cls) m = (*env)->GetMethodID(env, cls, "legacyMais", "(Ljava/lang/String;Ljava/lang/String;)[B");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); m = NULL; }
  if (m) {
    jstring ja = (*env)->NewStringUTF(env, acao), jb = (*env)->NewStringUTF(env, arg ? arg : "");
    if (ja && jb && !(*env)->ExceptionCheck(env)) jr = (jbyteArray)(*env)->CallObjectMethod(env, act, m, ja, jb);
    if (ja) (*env)->DeleteLocalRef(env, ja);
    if (jb) (*env)->DeleteLocalRef(env, jb);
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
#else
int ponte_existe(void) { return 0; }
char *ponte(const char *acao, const char *arg) { (void)acao; (void)arg; return NULL; }
#endif

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static struct { unsigned ger; int indo; char *r; } L[PONTE_LINHAS];
typedef struct { int k; unsigned ger; char acao[32]; char arg[]; } Ped;

static void *fio(void *a) {
  Ped *p = a;
  char *r = strcmp(p->acao, "GET") ? ponte(p->acao, p->arg) : rede_baixar(p->arg, 20);
  if (!r) r = calloc(1, 1);
  pthread_mutex_lock(&trava);
  if (L[p->k].ger == p->ger) { free(L[p->k].r); L[p->k].r = r; L[p->k].indo = 0; r = NULL; }
  pthread_mutex_unlock(&trava);
  free(r); free(p);
  return NULL;
}
void ponte_pedir(int k, const char *acao, const char *arg) {
  size_t n = strlen(arg ? arg : "") + 1;
  Ped *p;
  pthread_t t;
  if (k < 0 || k >= PONTE_LINHAS || !(p = calloc(1, sizeof *p + n))) return;
  p->k = k; strncpy(p->acao, acao, sizeof p->acao - 1); memcpy(p->arg, arg ? arg : "", n);
  pthread_mutex_lock(&trava);
  free(L[k].r); L[k].r = NULL; p->ger = ++L[k].ger; L[k].indo = 1;
  pthread_mutex_unlock(&trava);
  if (pthread_create(&t, NULL, fio, p)) { free(p); pthread_mutex_lock(&trava); L[k].indo = 0; L[k].r = calloc(1, 1); pthread_mutex_unlock(&trava); }
  else pthread_detach(t);
}
int ponte_espera(int k) { int v; pthread_mutex_lock(&trava); v = L[k].indo; pthread_mutex_unlock(&trava); return v; }
char *ponte_pegar(int k) { char *r; pthread_mutex_lock(&trava); r = L[k].r; L[k].r = NULL; pthread_mutex_unlock(&trava); return r; }
