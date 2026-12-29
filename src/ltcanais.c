// Ver ltcanais.h.
#include "ltcanais.h"
#include "ltfiltro.h"
#include <string.h>

unsigned ltcanais_semente(const char *chave) {
  unsigned h = 2166136261u;
  for (const char *p = chave ? chave : ""; *p; p++) { h ^= (unsigned char)*p; h *= 16777619u; }
  return h;
}

int ltcanais_serve(const LtItem *it) {
  return it && it->id[0] && !it->vivo && !ltf_eh_short(it) && it->duracao >= LTCN_MIN_S && it->duracao <= LTCN_MAX_S;
}

static int semDur(const LtItem *it) { return it->id[0] && !it->vivo && !ltf_eh_short(it) && it->duracao <= 0; }
static int limpar(LtItem *v, int n, int max, long *dur, int todos) {
  int m = 0;
  for (int i = 0; i < n && m < max; i++) {
    int tem = 0;
    if (!ltcanais_serve(&v[i]) && !(todos && semDur(&v[i]))) continue;
    for (int k = 0; k < m && !tem; k++) tem = !strcmp(v[k].id, v[i].id);
    if (tem) continue;
    if (m != i) v[m] = v[i];
    dur[m] = v[m].duracao > 0 ? v[m].duracao : LTCN_SEM_DUR;
    m++;
  }
  return m;
}
int ltcanais_limpar(LtItem *v, int n, int max, long *dur) { return limpar(v, n, max, dur, 0); }
int ltcanais_limpar_feed(LtItem *v, int n, int max, long *dur) {
  int serve = 0;
  for (int i = 0; i < n; i++) serve += ltcanais_serve(&v[i]);
  return limpar(v, n, max, dur, serve < 4);
}

// O comeco do dia em que `t` cai, contado de `dia`.
static long long diaDe(long long dia, long long t) {
  long long d = (t - dia) / LTCN_DIA;
  if (t < dia && (t - dia) % LTCN_DIA) d--;
  return dia + d * LTCN_DIA;
}

int ltcanais_em(const long *dur, int n, long long dia, unsigned semente, long long t, LtcnProg *out) {
  long long ciclo = 0, d0, fase, p, ini;
  if (!dur || !out || n <= 0) return 0;
  for (int i = 0; i < n; i++) { if (dur[i] <= 0) return 0; ciclo += dur[i]; }
  d0 = diaDe(dia, t);
  // A fase muda de dia para dia, para o mesmo video nao passar sempre na mesma hora. Conta os dias
  // com folga de meio dia: a meia-noite local anda uma hora no horario de verao.
  fase = (long long)(((unsigned long long)semente * 2654435761ULL +
                      (unsigned long long)((d0 + LTCN_DIA / 2) / LTCN_DIA) * 40503ULL * 97ULL) % (unsigned long long)ciclo);
  p = (t - d0 + fase) % ciclo;
  ini = t - p;
  for (int i = 0; i < n; i++) {
    if (p < dur[i]) {
      out->idx = i; out->ini = ini; out->fim = ini + dur[i];
      if (out->fim > d0 + LTCN_DIA) out->fim = d0 + LTCN_DIA;   // a grade do dia seguinte comeca a meia-noite
      return 1;
    }
    p -= dur[i]; ini += dur[i];
  }
  return 0;
}

int ltcanais_janela(const long *dur, int n, long long dia, unsigned semente,
                    long long de, long long ate, LtcnProg *out, int max) {
  int k = 0;
  while (k < max && de < ate) {
    if (!ltcanais_em(dur, n, dia, semente, de, &out[k])) break;
    de = out[k].fim;
    k++;
  }
  return k;
}

int ltcanais_segue(const long *dur, int n, int idx, long long ini, long durAtual,
                   long long ate, LtcnProg *out, int max) {
  int k = 0;
  if (!dur || n <= 0 || idx < 0 || idx >= n) return 0;
  while (k < max && ini < ate) {
    long d = k == 0 && durAtual > 0 ? durAtual : dur[idx];
    if (d <= 0) break;
    out[k].idx = idx; out[k].ini = ini; out[k].fim = ini + d;
    ini += d; idx = (idx + 1) % n; k++;
  }
  return k;
}
