// See boostregra.h.
#include "boostregra.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int boostr_ganhou(double antes, double depois) { return depois >= antes * 1.10 && depois >= antes + 3.0; }
int boostr_liso(double fps, double alvo) { return fps >= alvo - 5.0; }

static void proximo(BoostMotor *m) {
  int i, algum = 0;
  while (++m->item < BI_N) {
    i = m->item;
    if (!(m->permitido & (1u << i)) || boostr_liso(m->ref, m->alvo)) { m->est[i] = BR_DISPENSOU; continue; }
    if (m->nCand[i] <= 0) { m->est[i] = BR_JA_LEVE; continue; }
    m->c = 0; m->est[i] = BR_TESTANDO;
    m->por(i, m->cand[i][0]);
    return;
  }
  for (i = 0; i < BI_N; i++) algum |= m->est[i] == BR_GANHOU;
  if (!algum) { m->fps1 = m->fps0; m->fim = BF_NADA; }
}

void boostr_comecar(BoostMotor *m) {
  int i;
  for (i = 0; i < BI_N; i++) { m->atual[i] = m->antes[i]; m->est[i] = BR_ESPERA; m->ganho[i] = 0; }
  m->ref = m->fps0 = m->fps1 = 0;
  m->item = -1; m->c = 0; m->fim = BF_NAO;
}

void boostr_desfazer(BoostMotor *m) {
  int i;
  for (i = BI_N - 1; i >= 0; i--) {
    if (m->est[i] != BR_GANHOU && m->est[i] != BR_TESTANDO) continue;
    m->atual[i] = m->antes[i]; m->ganho[i] = 0; m->est[i] = BR_VOLTOU;
    m->por(i, m->antes[i]);
  }
}

int boostr_medida(BoostMotor *m, double fps) {
  int i = m->item;
  if (m->fim) return m->fim;
  if (i < 0) {
    m->fps0 = m->fps1 = m->ref = fps;
    if (boostr_liso(fps, m->alvo)) {
      for (i = 0; i < BI_N; i++) m->est[i] = BR_DISPENSOU;
      m->fim = BF_LISO;
    } else proximo(m);
    return m->fim;
  }
  if (i >= BI_N) {
    m->fps1 = fps;
    if (boostr_ganhou(m->fps0, fps)) m->fim = BF_GANHOU;
    else { boostr_desfazer(m); m->fps1 = m->fps0; m->fim = BF_NADA; }
    return m->fim;
  }
  if (boostr_ganhou(m->ref, fps)) {
    m->atual[i] = m->cand[i][m->c];
    m->ganho[i] += fps - m->ref; m->ref = fps; m->est[i] = BR_GANHOU;
    if (m->c + 1 < m->nCand[i] && !boostr_liso(fps, m->alvo)) {
      m->est[i] = BR_TESTANDO; m->por(i, m->cand[i][++m->c]);
      return m->fim;
    }
  } else {
    m->por(i, m->atual[i]);
    m->est[i] = m->atual[i] != m->antes[i] ? BR_GANHOU : BR_VOLTOU;
  }
  proximo(m);
  return m->fim;
}

int boostr_faltam(const BoostMotor *m) {
  int i, n = 1;                                       // the final check
  if (m->fim) return 0;
  if (m->item >= BI_N) return 1;
  if (m->item < 0) n++;
  else n += m->nCand[m->item] - m->c;
  for (i = m->item + 1; i < BI_N; i++) if (m->permitido & (1u << i)) n += m->nCand[i];
  return n;
}
int boostr_passo(const BoostMotor *m) { return m->item < 0 ? 1 : m->item >= BI_N ? BI_N : m->item + 1; }

static int cmp(const void *a, const void *b) { float x = *(const float *)a, y = *(const float *)b; return x < y ? -1 : x > y; }
double boostr_fps(float *ms, int n) {
  double s = 0;
  int i, k;
  if (n <= 0) return 0;
  qsort(ms, (size_t)n, sizeof *ms, cmp);
  k = n - n * 8 / 100;
  for (i = 0; i < k; i++) s += ms[i];
  return s > 0 ? k * 1000.0 / s : 0;
}

void boostr_estado_padrao(BoostEstado *e) { memset(e, 0, sizeof *e); e->permitido = BOOST_TODOS; e->sugerir = 1; }

static long long num(const char *t, const char *ch, long long padrao) {
  size_t n = strlen(ch);
  while (t && *t) {
    if (!strncmp(t, ch, n) && t[n] == '=') return strtoll(t + n + 1, NULL, 10);
    t = strchr(t, '\n'); if (t) t++;
  }
  return padrao;
}
void boostr_ler(BoostEstado *e, const char *t) {
  int i, algum = 0;
  char ch[16];
  boostr_estado_padrao(e);
  if (!t || num(t, "versao", 0) != 1) return;
  e->ligado = num(t, "ligado", 0) == 1; e->testando = num(t, "testando", 0) == 1;
  e->fps0 = (int)num(t, "fps0", 0); e->fps1 = (int)num(t, "fps1", 0);
  e->permitido = (unsigned)num(t, "permitido", BOOST_TODOS) & BOOST_TODOS;
  e->sugerir = num(t, "sugerir", 1) != 0; e->semFosco = num(t, "semFosco", 0) == 1;
  e->oferta = num(t, "oferta", 0); e->rodou = num(t, "rodou", 0);
  for (i = 0; i < BI_N; i++) {
#define CAMPO(nome, c) snprintf(ch, sizeof ch, nome "%d", i); e->c[i] = (int)num(t, ch, 0)
    CAMPO("mudou", mudou); CAMPO("antes", antes); CAMPO("depois", depois); CAMPO("ganho", ganho); CAMPO("ini", ini);
#undef CAMPO
    algum |= e->mudou[i];
  }
  if (!algum) e->ligado = 0;
}
void boostr_escrever(const BoostEstado *e, char *d, size_t n) {
  int i;
  size_t k = (size_t)snprintf(d, n, "versao=1\nligado=%d\ntestando=%d\nfps0=%d\nfps1=%d\npermitido=%u\nsugerir=%d\nsemFosco=%d\noferta=%lld\nrodou=%lld\n",
                              e->ligado, e->testando, e->fps0, e->fps1, e->permitido, e->sugerir, e->semFosco, e->oferta, e->rodou);
  for (i = 0; i < BI_N && k < n; i++)
    k += (size_t)snprintf(d + k, n - k, "mudou%d=%d\nantes%d=%d\ndepois%d=%d\nganho%d=%d\nini%d=%d\n",
                          i, e->mudou[i], i, e->antes[i], i, e->depois[i], i, e->ganho[i], i, e->ini[i]);
}

int boostr_sugerir(const BoostEstado *e, long long agora, int lentas) {
  if (!e->sugerir || lentas < 3 || agora < 1700000000LL) return 0;      // no clock yet: do not guess
  if (e->oferta && agora - e->oferta < BOOST_SEMANA && agora >= e->oferta) return 0;
  if (e->rodou && agora - e->rodou < 30LL * 86400 && agora >= e->rodou) return 0;
  return 1;
}
