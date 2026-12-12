// Ver lgdcontas.h.
#include "lgdcontas.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const SERV[LGC_SERV] = { "drive", "youtube" };

static int servico(const char *s, size_t n) {
  for (int i = 0; i < LGC_SERV; i++)
    if (strlen(SERV[i]) == n && !strncmp(s, SERV[i], n)) return i;
  return -1;
}

// Copia limpa: TAB, CR e LF viram espaco (o indice e por linha e por TAB).
static void copiar(char *d, size_t n, const char *s, size_t ns) {
  size_t k = 0;
  if (!n) return;
  for (size_t i = 0; s && i < ns && s[i] && k + 1 < n; i++) {
    char c = s[i];
    d[k++] = (c == '\t' || c == '\r' || c == '\n') ? ' ' : c;
  }
  d[k] = 0;
}

void lgc_zerar(LgcIndice *x) {
  memset(x, 0, sizeof *x);
  x->prox = 1;
}

int lgc_pos(const LgcIndice *x, int s, int id) {
  if (s < 0 || s >= LGC_SERV || id <= 0) return -1;
  for (int i = 0; i < x->n[s]; i++) if (x->c[s][i].id == id) return i;
  return -1;
}

const LgcConta *lgc_conta(const LgcIndice *x, int s, int id) {
  int p = lgc_pos(x, s, id);
  return p < 0 ? NULL : &x->c[s][p];
}

// Os campos de uma linha separados por TAB: ate `max`, cada um (inicio, tamanho).
static int campos(const char *l, size_t nl, const char **ini, size_t *tam, int max) {
  int k = 0;
  size_t a = 0;
  for (size_t i = 0; i <= nl && k < max; i++) {
    if (i == nl || l[i] == '\t') { ini[k] = l + a; tam[k] = i - a; k++; a = i + 1; }
  }
  return k;
}

static long long numero(const char *s, size_t n) {
  char b[24];
  if (n >= sizeof b) n = sizeof b - 1;
  memcpy(b, s, n); b[n] = 0;
  return strtoll(b, NULL, 10);
}

int lgc_ler(LgcIndice *x, const char *txt) {
  const char *l = txt;
  int primeira = 1, eh = 0, ativa[LGC_SERV] = { 0 };
  lgc_zerar(x);
  if (!txt) return 0;
  while (*l) {
    size_t nl = strcspn(l, "\r\n"), tam[8];
    const char *ini[8];
    int k = campos(l, nl, ini, tam, 8);
    if (primeira) {
      if (k < 1 || tam[0] != 13 || strncmp(ini[0], "contas-google", 13)) return 0;
      eh = 1; primeira = 0;
    } else if (k >= 2 && tam[0] == 4 && !strncmp(ini[0], "prox", 4)) {
      long long p = numero(ini[1], tam[1]);
      if (p > x->prox && p < 1000000) x->prox = (int)p;
    } else if (k >= 3 && tam[0] == 5 && !strncmp(ini[0], "ativa", 5)) {
      int s = servico(ini[1], tam[1]);
      if (s >= 0) ativa[s] = (int)numero(ini[2], tam[2]);
    } else if (k >= 4 && tam[0] == 5 && !strncmp(ini[0], "conta", 5)) {
      int s = servico(ini[1], tam[1]);
      long long id = numero(ini[2], tam[2]);
      if (s >= 0 && id > 0 && id < 1000000 && x->n[s] < LGC_MAX && lgc_pos(x, s, (int)id) < 0) {
        LgcConta *c = &x->c[s][x->n[s]++];
        memset(c, 0, sizeof *c);
        c->id = (int)id;
        c->criada = numero(ini[3], tam[3]);
        if (k >= 5) copiar(c->chave, sizeof c->chave, ini[4], tam[4]);
        if (k >= 6) copiar(c->nome, sizeof c->nome, ini[5], tam[5]);
        if (k >= 7) copiar(c->email, sizeof c->email, ini[6], tam[6]);
        if (c->id >= x->prox) x->prox = c->id + 1;
      }
    }
    l += nl;
    while (*l == '\r' || *l == '\n') l++;
  }
  for (int s = 0; s < LGC_SERV; s++)
    x->ativa[s] = lgc_pos(x, s, ativa[s]) >= 0 ? ativa[s] : (x->n[s] ? x->c[s][0].id : 0);
  return eh;
}

size_t lgc_texto(const LgcIndice *x, char *dst, size_t n) {
  size_t w = 0;
  if (!n) return 0;
  dst[0] = 0;
#define ESC(...) do { if (w < n) { int r = snprintf(dst + w, n - w, __VA_ARGS__); if (r > 0) w += (size_t)r; } } while (0)
  ESC("contas-google\t1\nprox\t%d\n", x->prox);
  for (int s = 0; s < LGC_SERV; s++) {
    if (x->ativa[s]) ESC("ativa\t%s\t%d\n", SERV[s], x->ativa[s]);
    for (int i = 0; i < x->n[s]; i++) {
      const LgcConta *c = &x->c[s][i];
      ESC("conta\t%s\t%d\t%lld\t%s\t%s\t%s\n", SERV[s], c->id, c->criada, c->chave, c->nome, c->email);
    }
  }
#undef ESC
  if (w >= n) w = n - 1;
  return w;
}

void lgc_arquivo(int s, int id, char *dst, size_t n) {
  snprintf(dst, n, s == 1 ? "ytconta-token-%d.txt" : "legadrive-%d.txt", id);
}

int lgc_novo(LgcIndice *x, int s, long long agora) {
  LgcConta *c;
  if (s < 0 || s >= LGC_SERV || x->n[s] >= LGC_MAX) return 0;
  if (x->prox < 1) x->prox = 1;
  c = &x->c[s][x->n[s]++];
  memset(c, 0, sizeof *c);
  c->id = x->prox++;
  c->criada = agora;
  return c->id;
}

int lgc_ativar(LgcIndice *x, int s, int id) {
  if (s < 0 || s >= LGC_SERV || (id && lgc_pos(x, s, id) < 0) || x->ativa[s] == id) return 0;
  x->ativa[s] = id;
  return 1;
}

int lgc_remover(LgcIndice *x, int s, int id) {
  int p = lgc_pos(x, s, id);
  if (p < 0) return s >= 0 && s < LGC_SERV ? x->ativa[s] : 0;
  memmove(&x->c[s][p], &x->c[s][p + 1], sizeof x->c[s][0] * (size_t)(x->n[s] - p - 1));
  x->n[s]--;
  if (x->ativa[s] == id) {
    // A seguinte na lista toma o lugar; sem seguinte, a anterior.
    x->ativa[s] = !x->n[s] ? 0 : x->c[s][p < x->n[s] ? p : x->n[s] - 1].id;
  }
  return x->ativa[s];
}

int lgc_identidade(LgcIndice *x, int s, int id, const char *chave, const char *nome, const char *email) {
  int p = lgc_pos(x, s, id), saiu = 0;
  LgcConta *c;
  if (p < 0) return 0;
  c = &x->c[s][p];
  if (chave) copiar(c->chave, sizeof c->chave, chave, strlen(chave));
  if (nome) copiar(c->nome, sizeof c->nome, nome, strlen(nome));
  if (email) copiar(c->email, sizeof c->email, email, strlen(email));
  if (c->chave[0]) {
    char k[sizeof c->chave];
    snprintf(k, sizeof k, "%s", c->chave);
    for (int i = 0; i < x->n[s]; i++) {
      if (x->c[s][i].id == id || strcmp(x->c[s][i].chave, k)) continue;
      saiu = x->c[s][i].id;
      lgc_remover(x, s, saiu);
      break;
    }
  }
  return saiu;
}

int lgc_migrar(LgcIndice *x, int temDrive, int temYt, long long agora, int *idDrive, int *idYt) {
  int n = 0, d = 0, y = 0;
  if (temDrive && (d = lgc_novo(x, 0, agora))) { lgc_ativar(x, 0, d); n++; }
  if (temYt && (y = lgc_novo(x, 1, agora))) { lgc_ativar(x, 1, y); n++; }
  if (idDrive) *idDrive = d;
  if (idYt) *idYt = y;
  return n;
}
