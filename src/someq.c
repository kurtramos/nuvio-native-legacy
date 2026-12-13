// Ver someq.h. A conta dos filtros e a do Kotlin (EqMath.kt): a curva da tela
// e o som batem.
#include "someq.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const int SEQ_FREQ[SEQ_BANDAS] = { 31, 62, 125, 250, 500, 1000, 2000, 4000, 8000, 16000 };

// Bandas, graves, agudos. A MESMA tabela de EqMath.PRESETS (Kotlin).
static const signed char PRESETS[SEQ_PERSONALIZADO][SEQ_BANDAS + 2] = {
  { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },          // Plano
  { 7, 6, 5, 3, 1, 0, 0, 0, 0, 0, 7, 0 },          // Reforco de graves
  { -2, -2, -1, 1, 3, 4, 4, 2, 0, -1, 0, 2 },      // Voz
  { 5, 4, 2, -1, -2, -1, 2, 4, 5, 5, 4, 4 },       // Rock
  { -1, 1, 3, 4, 3, 0, -1, -1, 1, 2, 1, 1 },       // Pop
  { 4, 3, 2, 1, 0, 0, -1, 1, 2, 3, 2, 2 },         // Classica
  { 3, 2, 1, 0, -1, -1, 0, 1, 1, 0, 2, 0 },        // Noite
};

static int lim(int v) { return v < -SEQ_MAX_DB ? -SEQ_MAX_DB : v > SEQ_MAX_DB ? SEQ_MAX_DB : v; }

void someq_padrao(SomEq *e) {
  memset(e, 0, sizeof *e);
  e->ligado = 1; e->preset = SEQ_PLANO; e->limitador = 1; e->uso = SEQ_USO_TODOS;
}

void someq_preset(SomEq *e, int p) {
  if (p < 0 || p >= SEQ_N_PRESETS) return;
  e->preset = p;
  if (p == SEQ_PERSONALIZADO) return;
  for (int i = 0; i < SEQ_BANDAS; i++) e->banda[i] = PRESETS[p][i];
  e->graves = PRESETS[p][SEQ_BANDAS];
  e->agudos = PRESETS[p][SEQ_BANDAS + 1];
}

const char *someq_preset_nome(int p) {
  static const char *N[SEQ_N_PRESETS] = { "Plano", "Reforço de graves", "Voz", "Rock", "Pop", "Clássica",
                                          "Noite", "Personalizado" };
  return p >= 0 && p < SEQ_N_PRESETS ? N[p] : N[SEQ_PERSONALIZADO];
}

int someq_preset_igual(const SomEq *e) {
  for (int p = 0; p < SEQ_PERSONALIZADO; p++) {
    int ok = e->graves == PRESETS[p][SEQ_BANDAS] && e->agudos == PRESETS[p][SEQ_BANDAS + 1];
    for (int i = 0; ok && i < SEQ_BANDAS; i++) ok = e->banda[i] == PRESETS[p][i];
    if (ok) return p;
  }
  return SEQ_PERSONALIZADO;
}

static void mexeu(SomEq *e) { e->preset = someq_preset_igual(e); }
void someq_definir_banda(SomEq *e, int b, int db) {
  if (b < 0 || b >= SEQ_BANDAS) return;
  e->banda[b] = lim(db); mexeu(e);
}
void someq_definir_graves(SomEq *e, int db) { e->graves = lim(db); mexeu(e); }
void someq_definir_agudos(SomEq *e, int db) { e->agudos = lim(db); mexeu(e); }

int someq_plano(const SomEq *e) {
  if (e->preamp || e->graves || e->agudos) return 0;
  for (int i = 0; i < SEQ_BANDAS; i++) if (e->banda[i]) return 0;
  return 1;
}

int someq_vale(const SomEq *e, int ctx) {
  int bit = ctx == SOM_CTX_MUSICA ? SEQ_USO_MUSICA : ctx == SOM_CTX_TUBE ? SEQ_USO_TUBE : SEQ_USO_FILMES;
  return e->ligado && (e->uso & bit);
}

// --- a curva (Audio EQ Cookbook, como EqMath.kt) ---------------------------
enum { T_PICO, T_GRAVE, T_AGUDA };
#define Q_BANDA 1.41

static void coef(int tipo, double f0, double db, double fs, double c[5]) {
  double a = pow(10.0, db / 40.0), w0, cw, sw, b0, b1, b2, a0, a1, a2;
  if (f0 > fs * 0.45) f0 = fs * 0.45;
  w0 = 2.0 * M_PI * f0 / fs; cw = cos(w0); sw = sin(w0);
  if (tipo == T_PICO) {
    double al = sw / (2.0 * Q_BANDA);
    b0 = 1 + al * a; b1 = -2 * cw; b2 = 1 - al * a; a0 = 1 + al / a; a1 = -2 * cw; a2 = 1 - al / a;
  } else {
    double al = sw / 2.0 * sqrt(2.0), ra = 2.0 * sqrt(a) * al;
    if (tipo == T_GRAVE) {
      b0 = a * ((a + 1) - (a - 1) * cw + ra); b1 = 2 * a * ((a - 1) - (a + 1) * cw); b2 = a * ((a + 1) - (a - 1) * cw - ra);
      a0 = (a + 1) + (a - 1) * cw + ra; a1 = -2 * ((a - 1) + (a + 1) * cw); a2 = (a + 1) + (a - 1) * cw - ra;
    } else {
      b0 = a * ((a + 1) + (a - 1) * cw + ra); b1 = -2 * a * ((a - 1) + (a + 1) * cw); b2 = a * ((a + 1) + (a - 1) * cw - ra);
      a0 = (a + 1) - (a - 1) * cw + ra; a1 = 2 * ((a - 1) - (a + 1) * cw); a2 = (a + 1) - (a - 1) * cw - ra;
    }
  }
  c[0] = b0 / a0; c[1] = b1 / a0; c[2] = b2 / a0; c[3] = a1 / a0; c[4] = a2 / a0;
}

static double respostaDb(const double c[5], double f, double fs) {
  double w = 2.0 * M_PI * f / fs, c1 = cos(w), s1 = sin(w), c2 = cos(2 * w), s2 = sin(2 * w);
  double nr = c[0] + c[1] * c1 + c[2] * c2, ni = -(c[1] * s1 + c[2] * s2);
  double dr = 1.0 + c[3] * c1 + c[4] * c2, di = -(c[3] * s1 + c[4] * s2);
  double num = nr * nr + ni * ni, den = dr * dr + di * di;
  if (num < 1e-30) num = 1e-30;
  if (den < 1e-30) den = 1e-30;
  return 10.0 * log10(num / den);
}

double someq_curva_db(const float b[SEQ_BANDAS + 2], double f, double fs) {
  double t = 0.0, c[5];
  for (int i = 0; i < SEQ_BANDAS + 2; i++) {
    int tipo = i == 0 || i == SEQ_BANDAS ? T_GRAVE : (i == SEQ_BANDAS - 1 || i == SEQ_BANDAS + 1) ? T_AGUDA : T_PICO;
    double f0 = i == SEQ_BANDAS ? 100.0 : i == SEQ_BANDAS + 1 ? 10000.0 : (double)SEQ_FREQ[i];
    if (fabsf(b[i]) < 0.001f) continue;
    coef(tipo, f0, b[i], fs, c);
    t += respostaDb(c, f, fs);
  }
  return t;
}

void someq_vetor(const SomEq *e, int ctx, int reforcoDb, int normalizar, int pularSilencio, int v[SOMV_N]) {
  int eq = someq_vale(e, ctx);
  memset(v, 0, sizeof(int) * SOMV_N);
  v[SOMV_EQ] = eq;
  if (eq) {
    v[SOMV_PREAMP] = lim(e->preamp) * 10;
    for (int i = 0; i < SEQ_BANDAS; i++) v[SOMV_BANDA0 + i] = lim(e->banda[i]) * 10;
    v[SOMV_GRAVES] = lim(e->graves) * 10;
    v[SOMV_AGUDOS] = lim(e->agudos) * 10;
    v[SOMV_LIMITADOR] = e->limitador ? 1 : 0;
    if (someq_plano(e)) v[SOMV_EQ] = 0;   // nada a fazer: o Kotlin fica no atalho
  }
  v[SOMV_REFORCO] = reforcoDb > 0 ? (reforcoDb > 12 ? 120 : reforcoDb * 10) : 0;
  v[SOMV_NORMALIZAR] = normalizar ? 1 : 0;
  v[SOMV_PULAR_SILENCIO] = pularSilencio ? 1 : 0;
}

// --- arquivo ------------------------------------------------------------------
void someq_ler(SomEq *e, const char *txt) {
  const char *p = txt;
  someq_padrao(e);
  while (p && *p) {
    char chave[24];
    int v[SEQ_BANDAS], n = 0;
    const char *fim = strchr(p, '\n'), *q;
    size_t len = fim ? (size_t)(fim - p) : strlen(p);
    if (sscanf(p, "%23s", chave) == 1) {
      q = p + strlen(chave);
      while (n < SEQ_BANDAS && q < p + len) {
        char *f;
        long x = strtol(q, &f, 10);
        if (f == q) break;
        v[n++] = (int)x; q = f;
      }
      if (!strcmp(chave, "ligado") && n) e->ligado = v[0] != 0;
      else if (!strcmp(chave, "preset") && n && v[0] >= 0 && v[0] < SEQ_N_PRESETS) e->preset = v[0];
      else if (!strcmp(chave, "bandas") && n == SEQ_BANDAS) for (int i = 0; i < n; i++) e->banda[i] = lim(v[i]);
      else if (!strcmp(chave, "preamp") && n) e->preamp = lim(v[0]);
      else if (!strcmp(chave, "graves") && n) e->graves = lim(v[0]);
      else if (!strcmp(chave, "agudos") && n) e->agudos = lim(v[0]);
      else if (!strcmp(chave, "limitador") && n) e->limitador = v[0] != 0;
      else if (!strcmp(chave, "uso") && n) e->uso = v[0] & SEQ_USO_TODOS;
    }
    p = fim ? fim + 1 : NULL;
  }
  // Uma predefinicao que nao bate com os valores (arquivo mexido a mao) vira Personalizado.
  if (e->preset != SEQ_PERSONALIZADO && someq_preset_igual(e) != e->preset) e->preset = SEQ_PERSONALIZADO;
}

size_t someq_texto(const SomEq *e, char *dst, size_t n) {
  int k;
  if (!dst || !n) return 0;
  k = snprintf(dst, n, "ligado %d\npreset %d\nbandas", e->ligado ? 1 : 0, e->preset);
  for (int i = 0; i < SEQ_BANDAS && k > 0 && (size_t)k < n; i++) k += snprintf(dst + k, n - (size_t)k, " %d", e->banda[i]);
  if (k > 0 && (size_t)k < n)
    k += snprintf(dst + k, n - (size_t)k, "\npreamp %d\ngraves %d\nagudos %d\nlimitador %d\nuso %d\n",
                  e->preamp, e->graves, e->agudos, e->limitador ? 1 : 0, e->uso);
  return k < 0 ? 0 : (size_t)k < n ? (size_t)k : n - 1;
}
