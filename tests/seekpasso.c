// Passo do avanco (seekpasso.h): o ajuste sobre o gesto de busca (seekgesto.h).
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../src/seekpasso.h"

static int falhas;
#define CHECK(c, ...) do { if (!(c)) { printf("FALHA: " __VA_ARGS__); printf("\n"); falhas++; } } while (0)
#define PERTO(a, b) (fabsf((a) - (b)) < 0.01f)

static void rotulo(float s, const char *esperado) {
  char b[32];
  seekpasso_rotulo(s, b, sizeof b);
  CHECK(!strcmp(b, esperado), "rotulo(%.1f) = \"%s\", esperado \"%s\"", s, b, esperado);
}

int main(void) {
  const SeekParams outros = SEEKG_OUTROS, padrao = SEEKG_PADRAO;
  const int seg[SEEKPASSO_N] = { 0, 1, 5, 10, 15, 30, 60, 300, 1800, 120 };
  int i;
  // Indice gravado -> segundos; fora da lista = Automatico.
  for (i = 0; i < SEEKPASSO_N; i++) CHECK(seekpasso_seg(i) == seg[i], "seg(%d) = %d", i, seekpasso_seg(i));
  CHECK(seekpasso_seg(-1) == 0 && seekpasso_seg(SEEKPASSO_N) == 0 && seekpasso_seg(99) == 0, "fora da lista = automatico");
  CHECK(!seekpasso_exato(0) && seekpasso_exato(1) && seekpasso_exato(8), "so o passo fixo e exato");

  // Automatico + acelerar = exatamente os parametros da plataforma.
  { SeekParams p = seekpasso_params(outros, 0, 1);
    CHECK(!memcmp(&p, &outros, sizeof p), "automatico acelerando = SEEKG_OUTROS");
    p = seekpasso_params(padrao, 0, 1);
    CHECK(!memcmp(&p, &padrao, sizeof p), "automatico acelerando = SEEKG_PADRAO"); }

  // Passo fixo, acelerando: o primeiro toque anda o passo, os seguintes crescem 28%.
  { SeekParams p = seekpasso_params(outros, 5, 1); SeekGesto g; float a, b;
    CHECK(p.tapS == 30 && p.growthPct == outros.growthPct && p.minPressMs == outros.minPressMs, "30 s acelerando");
    seekgesto_zerar(&g);
    a = seekgesto_tecla(&g, &p, 1, 1000, 7200.0f, NULL);
    b = seekgesto_tecla(&g, &p, 1, 1400, 7200.0f, NULL);
    CHECK(PERTO(a, 30.0f), "1o toque = +30 s (%.2f)", a);
    CHECK(PERTO(b, 38.4f), "2o toque = +38,4 s (%.2f)", b); }

  // Passo fixo sem acelerar: todo toque e toda repeticao andam o mesmo passo.
  { SeekParams p = seekpasso_params(outros, 3, 0); SeekGesto g; int t, n = 0; float tot = 0;
    CHECK(p.tapS == 10 && p.growthPct == 0, "10 s fixo");
    seekgesto_zerar(&g);
    for (t = 0; t < 2000; t += 110) { float s = seekgesto_tecla(&g, &p, 1, 1000 + t, 7200.0f, NULL); if (s != 0.0f) { n++; tot += s; CHECK(PERTO(s, 10.0f), "repeticao %d = %.2f", n, s); } }
    CHECK(PERTO(tot, n * 10.0f), "segurando: %d x 10 s = %.1f", n, tot);
    // Virar a direcao tambem anda o passo inteiro.
    { float v = seekgesto_tecla(&g, &p, -1, 5000, 7200.0f, NULL); CHECK(PERTO(v, -10.0f), "virada = -10 s (%.2f)", v); } }

  // 1 s fixo: menos que a grade de 10 s, e o pouso e exato.
  { SeekParams p = seekpasso_params(outros, 1, 0); SeekGesto g; float s;
    seekgesto_zerar(&g);
    s = seekgesto_tecla(&g, &p, -1, 1000, 600.0f, NULL);
    CHECK(PERTO(s, -1.0f), "1 s para tras = %.2f", s); }

  // 30 min num video curto: o passo nao encolhe (o player prende na barra).
  { SeekParams p = seekpasso_params(outros, 8, 1); SeekGesto g; float s;
    seekgesto_zerar(&g);
    s = seekgesto_tecla(&g, &p, 1, 1000, 1200.0f, NULL);
    CHECK(PERTO(s, 1800.0f), "30 min = %.1f", s); }

  // .tpk segurando com passo fixo e sem acelerar: o deslize anda passo por tick, sem crescer.
  { SeekParams p = seekpasso_params(padrao, 4, 0); SeekGesto g;
    seekgesto_zerar(&g);
    seekgesto_tecla(&g, &p, 1, 1000, 7200.0f, NULL);
    seekgesto_tecla(&g, &p, 1, 1040, 7200.0f, NULL);
    seekgesto_tecla(&g, &p, 1, 1200, 7200.0f, NULL);
    CHECK(g.segurando && PERTO(g.passo, 15.0f), "deslize de 15 s fixo (passo %.2f)", g.passo); }

  rotulo(10.0f, "+10 s");
  rotulo(-30.0f, "\xe2\x88\x92" "30 s");
  rotulo(60.0f, "+1 min");
  rotulo(300.0f, "+5 min");
  rotulo(1800.0f, "+30 min");
  rotulo(90.0f, "+1:30");
  rotulo(12.8f, "+13 s");
  rotulo(3600.0f, "+1 h");
  rotulo(3725.0f, "+1:02:05");
  rotulo(0.2f, "");

  if (falhas) { printf("seekpasso: %d falha(s)\n", falhas); return 1; }
  printf("seekpasso: ok\n");
  return 0;
}
