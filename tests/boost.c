// The decisions of Legacy+ Boost (src/boostregra.c) against a pretend device.
#include "../src/boostregra.h"
#include <stdio.h>
#include <string.h>
static int falhas, val[BI_N], nPor;
#define OK(c) do { if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); falhas++; } } while (0)
static void por(int i, int v) { val[i] = v; nPor++; }
static double (*tv)(void);
static double globe(void) {            // the example of the mockup: 18 > 31 > 39 > 45
  double f = 18; if (val[0] >= 2) f += 13; if (!val[1]) f += 8; if (val[3] < 2) f += 6; return f; }
static double lisa(void) { return 59.4; }
static double teimosa(void) { return 21; }
static double enganosa(void) { static int n; n++; return n == 2 ? 30 : 20; }     // one lucky window, no real gain
static double esquenta(void) {         // nothing helps, Home only warms up (Globe box, 2026-12-26)
  static const double S[] = { 26, 29.5, 33, 36.5, 40, 42 }; static int n; double f = S[n]; if (n < 5) n++; return f; }
static double esfria(void) { static int n; return 40 - 0.5 * n++ + (val[0] >= 2 ? 12 : 0); }   // getting hot, one real gain
static double dois(void) { return val[0] == 3 ? 40 : val[0] == 2 ? 30 : 20; }
static double rapida(void) { return val[0] >= 2 ? 58 : 30; }
static BoostMotor M;
static int rodar(double (*f)(void), unsigned perm) {
  static const int A[BI_N] = { 1, 1, 0, 2, 0 };
  int n = 0;
  memset(&M, 0, sizeof M); memcpy(M.antes, A, sizeof A); memcpy(val, A, sizeof A);
  M.cand[0][0] = 2; M.cand[0][1] = 3; M.nCand[0] = 2; M.nCand[1] = 1; M.cand[2][0] = 3; M.nCand[2] = 1;
  M.cand[3][0] = 1; M.nCand[3] = 1; M.cand[4][0] = 1; M.nCand[4] = 1;
  M.permitido = perm; M.alvo = 60; M.por = por; tv = f; nPor = 0;
  boostr_comecar(&M);
  while (!M.fim && n < 50) { int antes = boostr_faltam(&M); boostr_medida(&M, tv()); n++; OK(M.fim || boostr_faltam(&M) < antes); }
  OK(n < 50); OK(boostr_faltam(&M) == 0);
  for (int i = 0; i < BI_N; i++) OK(val[i] == M.atual[i]);      // what is applied is what the page says
  return n;
}
int main(void) {
  OK(rodar(globe, BOOST_TODOS) == 12); OK(M.fim == BF_GANHOU); OK(M.fps0 == 18 && M.fps1 == 45);
  OK(val[0] == 2 && val[1] == 0 && val[2] == 0 && val[3] == 1 && val[4] == 0);
  OK(M.est[0] == BR_GANHOU && M.est[2] == BR_VOLTOU && M.est[4] == BR_VOLTOU); OK(M.ganho[0] == 13 && M.ganho[1] == 8 && M.ganho[3] == 6);
  boostr_desfazer(&M); OK(val[0] == 1 && val[1] == 1 && val[3] == 2);
  OK(rodar(lisa, BOOST_TODOS) == 1); OK(M.fim == BF_LISO && nPor == 0);
  rodar(teimosa, BOOST_TODOS); OK(M.fim == BF_NADA && M.fps1 == M.fps0); OK(val[0] == 1 && val[1] == 1 && val[4] == 0);
  rodar(enganosa, BOOST_TODOS); OK(M.fim == BF_NADA); OK(val[0] == 1 && M.est[0] == BR_VOLTOU);
  rodar(esquenta, BOOST_TODOS); OK(M.fim == BF_NADA && M.fps1 == M.fps0 && val[0] == 1 && val[3] == 2 && val[4] == 0);
  rodar(esfria, BOOST_TODOS); OK(M.fim == BF_GANHOU && val[0] == 2 && val[1] == 1 && M.fps1 > M.fps0 + 10);
  OK(!boostr_firme(26, 26, 1) && !boostr_firme(26, 30, 2) && boostr_firme(35, 36, 2) && boostr_firme(36, 33, 3) && boostr_firme(26, 40, BOOST_VOLTAS));
  rodar(dois, BOOST_TODOS); OK(M.fim == BF_GANHOU && val[0] == 3 && M.ganho[0] == 20);
  OK(rodar(rapida, BOOST_TODOS) == 5); OK(M.est[1] == BR_DISPENSOU && val[1] == 1);
  rodar(globe, BOOST_TODOS & ~1u); OK(val[0] == 1 && M.est[0] == BR_DISPENSOU && M.fps1 == 32);
  rodar(globe, 0); OK(M.fim == BF_NADA && nPor == 0);
  OK(!boostr_ganhou(20, 22.9) && boostr_ganhou(20, 23) && !boostr_ganhou(50, 54) && boostr_ganhou(50, 55.1));
  { float q[100]; for (int i = 0; i < 100; i++) q[i] = i % 25 == 3 ? 700.0f : 20.0f; double f = boostr_fps(q, 100); OK(f > 49.9 && f < 50.1); OK(boostr_fps(q, 0) == 0); }
  { BoostEstado a, b; char t[1500]; boostr_ler(&a, NULL); OK(a.sugerir && a.permitido == BOOST_TODOS && !a.ligado);
    a.ligado = 1; a.testando = 1; a.fps0 = 18; a.fps1 = 45; a.permitido = 5; a.sugerir = 0; a.semFosco = 1; a.oferta = 1766700000; a.rodou = 1766700001; a.passeio = 36;
    for (int i = 0; i < BI_N; i++) { a.mudou[i] = i & 1; a.antes[i] = i; a.depois[i] = i + 1; a.ganho[i] = 9 + i; a.ini[i] = 3; }
    boostr_escrever(&a, t, sizeof t); OK(strlen(t) < 900); boostr_ler(&b, t); OK(!memcmp(&a, &b, sizeof a));
    boostr_ler(&b, "versao=9\nligado=1\n"); OK(!b.ligado); boostr_ler(&b, "versao=1\nligado=1\n"); OK(!b.ligado); }
  { BoostEstado e; long long t = 1766700000; boostr_estado_padrao(&e);
    OK(boostr_sugerir(&e, t, 3) && !boostr_sugerir(&e, t, 2) && !boostr_sugerir(&e, 1000, 9));
    e.oferta = t; OK(!boostr_sugerir(&e, t + 86400, 9) && boostr_sugerir(&e, t + 8 * 86400, 9));
    e.rodou = t; OK(!boostr_sugerir(&e, t + 8 * 86400, 9) && boostr_sugerir(&e, t + 31LL * 86400, 9)); e.sugerir = 0; OK(!boostr_sugerir(&e, t + 99LL * 86400, 9)); }
  printf(falhas ? "boost: %d failures\n" : "boost: ok\n", falhas);
  return falhas != 0;
}
