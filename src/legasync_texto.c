// Ver legasync.h: a parte pura (hash e nomes por perfil).
#include "legasync.h"
#include <stdio.h>
#include <string.h>

unsigned long long legasync_hash(unsigned long long h, const char *s) {
  if (!h) h = 1469598103934665603ULL;
  for (const unsigned char *p = (const unsigned char *)(s ? s : ""); *p; p++) { h ^= *p; h *= 1099511628211ULL; }
  h ^= 0xff; h *= 1099511628211ULL;   // separador: "ab"+"c" != "a"+"bc"
  return h;
}

// Troca a primeira ocorrencia de `de` por `para`; sem `de`, copia.
static void trocar(const char *s, const char *de, const char *para, char *dst, unsigned n) {
  const char *p = de[0] ? strstr(s, de) : NULL;
  if (!n) return;
  if (!p) { snprintf(dst, n, "%s", s); return; }
  snprintf(dst, n, "%.*s%s%s", (int)(p - s), s, para, p + strlen(de));
}

void legasync_nome_generico(const char *nome, int perfil, char *dst, unsigned n) {
  char de[24];
  snprintf(de, sizeof de, "-p%d", perfil);
  // "-p3-" ou "-p3." (nunca o "-p3" de "-p31"): o perfil termina no '-' ou '.'.
  { char a[28], b[28];
    snprintf(a, sizeof a, "%s-", de); snprintf(b, sizeof b, "%s.", de);
    if (strstr(nome, a)) { trocar(nome, a, "-p{P}-", dst, n); return; }
    if (strstr(nome, b)) { trocar(nome, b, "-p{P}.", dst, n); return; } }
  snprintf(dst, n, "%s", nome);
}

void legasync_nome_local(const char *generico, int perfil, char *dst, unsigned n) {
  char para[24];
  snprintf(para, sizeof para, "-p%d", perfil);
  trocar(generico, "-p{P}", para, dst, n);
}
