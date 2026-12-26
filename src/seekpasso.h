// PASSO DO AVANCO (Nuvio Legacy+, 12/2026): o ajuste "Passo do avanço" e o
// "Acelerar ao segurar" (Ajustes › Reprodução e Ajustes › Legacy+) mudam o
// gesto de busca do player (seekgesto.h) para todo video: filmes, series,
// LegacyTube e o que mais tocar pelo player.c.
//
//  - Automatico (indice 0): o gesto de sempre, os numeros do dono
//    (SEEKG_PADRAO / SEEKG_OUTROS), com os pousos na grade de 10 s das
//    miniaturas (seekencaixe.h) e o pulo de abertura de 5 toques (1:27).
//  - Um passo fixo (1 s ... 30 min): o primeiro toque anda exatamente esse
//    passo e o pouso e o ponto exato (sem a grade de 10 s: um passo de 1 s ou
//    5 s nao caberia nela).
//  - "Acelerar ao segurar" ligado: a mesma aceleracao de hoje (+28% por toque
//    contado, teto de 4% da duracao), so que partindo do passo escolhido.
//    Desligado: o passo fica fixo em toda repeticao, segurando ou nao.
//
// Puro (sem SDL nem globais): tests/seekpasso.c.
#ifndef NV_SEEKPASSO_H
#define NV_SEEKPASSO_H
#include <stddef.h>
#include <stdio.h>
#include <math.h>
#include "seekgesto.h"

// O indice gravado (seekPassoLocal) e o passo em segundos; 0 = Automatico.
// "2 min" (dono, 22/12/2026) entra no FIM: o indice e o valor gravado.
#define SEEKPASSO_N 10
static inline int seekpasso_seg(int idx) {
  static const int S[SEEKPASSO_N] = { 0, 1, 5, 10, 15, 30, 60, 300, 1800, 120 };
  return idx > 0 && idx < SEEKPASSO_N ? S[idx] : 0;
}

// Os parametros do gesto para o passo escolhido. `base` e o da plataforma
// (SEEKG_PADRAO no .tpk, SEEKG_OUTROS no LG/Android); o ritmo (tick, segurar,
// minimo entre toques) e o teto continuam os dela.
static inline SeekParams seekpasso_params(SeekParams base, int idx, int acelerar) {
  int s = seekpasso_seg(idx);
  if (s > 0) base.tapS = s;
  if (!acelerar) { base.growthPct = 0; base.flipPct = 100; }
  return base;
}

// 1 = os pousos sao o ponto exato (passo fixo): sem a grade de 10 s.
static inline int seekpasso_exato(int idx) { return seekpasso_seg(idx) > 0; }

// O rotulo do salto na tela: "+10 s", "−30 s", "+1 min", "+1:30", "+5 min",
// "+1 h". `s` em segundos (com sinal); arredonda ao segundo. 0 = "".
static inline void seekpasso_rotulo(float s, char *dst, size_t n) {
  const char *sinal = s < 0 ? "\xe2\x88\x92" : "+";   // o menos tipografico (U+2212)
  long v = lroundf(fabsf(s));
  if (!n) return;
  dst[0] = 0;
  if (v <= 0) return;
  if (v < 60) snprintf(dst, n, "%s%ld s", sinal, v);
  else if (v % 3600 == 0) snprintf(dst, n, "%s%ld h", sinal, v / 3600);
  else if (v % 60 == 0) snprintf(dst, n, "%s%ld min", sinal, v / 60);
  else if (v < 3600) snprintf(dst, n, "%s%ld:%02ld", sinal, v / 60, v % 60);
  else snprintf(dst, n, "%s%ld:%02ld:%02ld", sinal, v / 3600, (v / 60) % 60, v % 60);
}

#endif
