// RODIZIO DOS LINKS DE UM JOGO (dono, 12/12/2026). O link escolhido na tela de
// Jogos que nao abre ou morre da a vez ao SEGUINTE na ordem da tela (a lista
// de fontes do player e a dos links do jogo, na mesma ordem), dando a volta ao
// fim da lista e pulando os ja tentados; tentados todos, o cartao de erro.
// Quem detecta a morte e o mesmo vigia de sempre (o de canal, ou o automatico
// de filme em tentarProximaFonteVOD); aqui fica so a parte pura, testada em
// tests/rodizio.c.
#ifndef NV_RODIZIO_H
#define NV_RODIZIO_H

#include <math.h>

// A proxima depois de `atual` (exclusive), dando a volta, sem `pular[i]`.
// `atual` fora da lista comeca do inicio. -1 = nenhuma sobrou.
static inline int nv_rodizio_proxima(int n, int atual, const unsigned char *pular) {
  int k, i;
  if (n <= 0 || !pular) return -1;
  if (atual < 0 || atual >= n) {
    for (i = 0; i < n; i++) if (!pular[i]) return i;
    return -1;
  }
  for (k = 1; k < n; k++) {
    i = (atual + k) % n;
    if (!pular[i]) return i;
  }
  return -1;
}

// O fluxo de um jogo chegou ao fim (EOS) sem erro: fim de verdade ou queda?
// Ao vivo nao tem duracao (ou ela e infinita): fim e queda. Com duracao, so e
// fim quando passou perto dela (o ultimo minuto); antes disso o fluxo caiu.
#define NV_RODIZIO_FIM_FOLGA_S 60.0
static inline int nv_rodizio_fim_inesperado(double duracao, double pos) {
  if (!(duracao > 1.0) || !isfinite(duracao)) return 1;
  if (!(pos >= 0.0) || !isfinite(pos)) return 1;
  return pos < duracao - NV_RODIZIO_FIM_FOLGA_S;
}

#endif
