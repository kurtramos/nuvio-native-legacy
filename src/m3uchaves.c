// Ver m3uchaves.h.
#include "m3uchaves.h"
#include "clearkey.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

#define MC_CAP 8192   // potencia de 2; listas maiores: o resto fica sem chave
static struct { unsigned long long h; char *pares; } tab[MC_CAP];
static int usados;
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

static unsigned long long hashUrl(const char *s) {
  unsigned long long h = 1469598103934665603ULL;
  for (; *s; s++) { h ^= (unsigned char)*s; h *= 1099511628211ULL; }
  return h ? h : 1;
}

void m3uchaves_guardar(const char *url, const char *pares) {
  unsigned long long h;
  unsigned i;
  if (!url || !*url || !pares || !*pares) return;
  h = hashUrl(url);
  pthread_mutex_lock(&trava);
  for (i = (unsigned)h & (MC_CAP - 1); tab[i].h && tab[i].h != h; i = (i + 1) & (MC_CAP - 1)) {}
  if (tab[i].h == h) {
    if (strcmp(tab[i].pares, pares)) { char *d = strdup(pares); if (d) { free(tab[i].pares); tab[i].pares = d; } }
  } else if (usados < MC_CAP * 3 / 4) {
    char *d = strdup(pares);
    if (d) { tab[i].h = h; tab[i].pares = d; usados++; }
  }
  pthread_mutex_unlock(&trava);
}

int m3uchaves_registrar(const char *url) {
  char pares[640];
  unsigned long long h;
  unsigned i;
  pares[0] = 0;
  if (!url || !*url) return 0;
  h = hashUrl(url);
  pthread_mutex_lock(&trava);
  for (i = (unsigned)h & (MC_CAP - 1); tab[i].h; i = (i + 1) & (MC_CAP - 1))
    if (tab[i].h == h) {
      size_t k = strlen(tab[i].pares);
      if (k < sizeof pares) memcpy(pares, tab[i].pares, k + 1);
      break;
    }
  pthread_mutex_unlock(&trava);
  return pares[0] ? clearkey_registrar(url, pares) : 0;
}
