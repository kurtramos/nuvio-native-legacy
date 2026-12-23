// Ver fios.h.
#undef pthread_create
#include <stdlib.h>
#include <string.h>
#include <time.h>
#ifdef _WIN32
#include <process.h>
#endif

typedef struct { void *(*f)(void *); void *p; } Fio;
static pthread_mutex_t tf = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t mudou = PTHREAD_COND_INITIALIZER;
static int ativos;
static const int *espera[64];        // o que cada fio preso espera; NULL = vago

static void contar(int n) { pthread_mutex_lock(&tf); ativos += n; pthread_cond_broadcast(&mudou); pthread_mutex_unlock(&tf); }
static void *rodar(void *a) { Fio f = *(Fio *)a; free(a); f.f(f.p); contar(-1); return NULL; }
#ifdef _WIN32
// Para rodar os testes no Windows: a biblioteca de fios de la (winpthreads) as
// vezes perde um fio criado e solto em seguida.
static unsigned __stdcall porta(void *a) { rodar(a); return 0; }
static int criar(pthread_t *t, const pthread_attr_t *a, void *x) { (void)a; memset(t, 0, sizeof *t); return _beginthreadex(NULL, 0, porta, x, 0, NULL) ? 0 : 11; }
#else
static int criar(pthread_t *t, const pthread_attr_t *a, void *x) { return pthread_create(t, a, rodar, x); }
#endif
int conta_create(pthread_t *t, const pthread_attr_t *a, void *(*f)(void *), void *p) {
  Fio *x = malloc(sizeof *x);
  int e;
  if (!x) return 11;
  x->f = f; x->p = p; contar(1);
  if ((e = criar(t, a, x)) != 0) { contar(-1); free(x); }
  return e;
}
static int esperar(void) {           // com a trava; 0 = 30 s sem nada mudar
  struct timespec t;
  clock_gettime(CLOCK_REALTIME, &t); t.tv_sec += 30;
  return pthread_cond_timedwait(&mudou, &tf, &t) == 0;
}
// Quem ja pode andar conta como trabalhando, mesmo que ainda nao tenha acordado.
static int presos(void) { int n = 0; for (int i = 0; i < 64; i++) n += espera[i] && *espera[i]; return n; }
void assentar(void) { pthread_mutex_lock(&tf); while (ativos > presos() && esperar()) {} pthread_mutex_unlock(&tf); }
void fio_preso(const int *enquanto) {
  int i = 0;
  pthread_mutex_lock(&tf);
  while (i < 63 && espera[i]) i++;
  if (*enquanto) { espera[i] = enquanto; pthread_cond_broadcast(&mudou); while (*enquanto && esperar()) {} espera[i] = NULL; }
  pthread_mutex_unlock(&tf);
}
void fio_mudar(int *v, int valor) { pthread_mutex_lock(&tf); *v = valor; pthread_cond_broadcast(&mudou); pthread_mutex_unlock(&tf); }
