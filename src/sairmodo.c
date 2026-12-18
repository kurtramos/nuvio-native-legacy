// AO SAIR DE UM VIDEO: ver sairmodo.h.
#include "sairmodo.h"
#include <stdio.h>

int sairmodo_de_pipmodo(const char *conteudo) {
  if (!conteudo) return -1;
  while (*conteudo == ' ' || *conteudo == '\t' || *conteudo == '\r' || *conteudo == '\n') conteudo++;
  if (*conteudo == '1') return SAIR_MINI;
  if (*conteudo == '0') return SAIR_PARAR;
  return -1;
}

const char *sairmodo_para_pipmodo(int modo) {
  if (modo == SAIR_MINI) return "1\n";
  if (modo == SAIR_PARAR) return "0\n";
  return NULL;
}

int sairmodo_manter_no_fundo(int soAudioAtivo, int musicaTocando, int modoMusica) {
  if (soAudioAtivo) return 1;
  return musicaTocando && modoMusica == SAIRM_CONTINUAR;
}

int sairmodo_canto(float cx, float cy, float w, float h) {
  int direita = cx >= w * 0.5f, baixo = cy >= h * 0.5f;
  return (baixo ? 2 : 0) + (direita ? 1 : 0);
}

static void tempoUm(double s, char *dst, int n) {
  long t = s > 0 ? (long)s : 0;
  if (t >= 3600) snprintf(dst, (size_t)n, "%ld:%02ld:%02ld", t / 3600, (t / 60) % 60, t % 60);
  else snprintf(dst, (size_t)n, "%ld:%02ld", t / 60, t % 60);
}

void sairmodo_tempo(double pos, double dur, char *dst, int n) {
  char a[24], b[24];
  if (!dst || n <= 0) return;
  tempoUm(pos, a, sizeof a);
  if (dur > 0) {
    tempoUm(dur, b, sizeof b);
    snprintf(dst, (size_t)n, "%s / %s", a, b);
  } else snprintf(dst, (size_t)n, "%s", a);
}
