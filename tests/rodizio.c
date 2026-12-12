// tests/rodizio.sh: o rodizio dos links de um jogo (src/rodizio.h) — o link
// que morre da a vez ao seguinte na ordem da tela, dando a volta e pulando os
// ja tentados; e quando o fim de um fluxo e queda e nao fim de verdade.
#include "../src/rodizio.h"
#include <stdio.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

int main(void) {
  unsigned char p[8];

  memset(p, 0, sizeof p);
  OK(nv_rodizio_proxima(0, 0, p) == -1, "lista vazia: nenhuma");
  OK(nv_rodizio_proxima(5, 0, NULL) == -1, "sem marcas: nenhuma");
  OK(nv_rodizio_proxima(5, 1, p) == 2, "a seguinte na ordem");
  OK(nv_rodizio_proxima(5, 4, p) == 0, "do fim volta ao inicio");
  OK(nv_rodizio_proxima(5, -1, p) == 0, "atual fora da lista: a primeira");
  OK(nv_rodizio_proxima(5, 9, p) == 0, "atual alem do fim: a primeira");
  OK(nv_rodizio_proxima(1, 0, p) == -1, "um link so: nao ha seguinte");

  // O dono escolhe o 3o de 5 links; todos morrem: 4, 5, 1, 2 e o erro.
  {
    int ordem[5], k = 0, at = 2;
    memset(p, 0, sizeof p);
    p[at] = 1;
    for (;;) {
      int prox = nv_rodizio_proxima(5, at, p);
      if (prox < 0) break;
      ordem[k++] = prox; p[prox] = 1; at = prox;
      if (k > 5) break;
    }
    OK(k == 4 && ordem[0] == 3 && ordem[1] == 4 && ordem[2] == 0 && ordem[3] == 1,
       "escolhido o 3o: 4o, 5o, 1o, 2o e acabou");
  }

  // Ja tentados (ou recusados pela sonda) ficam de fora, inclusive na volta.
  memset(p, 0, sizeof p);
  p[0] = p[3] = 1;
  OK(nv_rodizio_proxima(5, 2, p) == 4, "pula o tentado adiante");
  OK(nv_rodizio_proxima(5, 4, p) == 1, "na volta pula o tentado do inicio");
  p[1] = p[2] = p[4] = 1;
  OK(nv_rodizio_proxima(5, 4, p) == -1, "todos tentados: acabou");

  // A atual nao volta como "seguinte" mesmo sem marca (o vigia mede a atual).
  memset(p, 0, sizeof p);
  p[1] = p[2] = 1;
  OK(nv_rodizio_proxima(3, 0, p) == -1, "so a atual sobrou: acabou");

  // Fim do fluxo: ao vivo (sem duracao) e queda; com duracao, so longe do fim.
  OK(nv_rodizio_fim_inesperado(0.0, 125.0), "ao vivo sem duracao: queda");
  OK(nv_rodizio_fim_inesperado(-1.0, 10.0), "duracao desconhecida: queda");
  OK(nv_rodizio_fim_inesperado(INFINITY, 10.0), "duracao infinita: queda");
  OK(nv_rodizio_fim_inesperado(NAN, 10.0), "duracao NaN: queda");
  OK(nv_rodizio_fim_inesperado(7200.0, 1800.0), "replay que parou na metade: queda");
  OK(!nv_rodizio_fim_inesperado(7200.0, 7190.0), "replay no fim: fim de verdade");
  OK(!nv_rodizio_fim_inesperado(7200.0, 7140.0), "no ultimo minuto: fim de verdade");
  OK(nv_rodizio_fim_inesperado(7200.0, NAN), "posicao invalida: queda");

  if (falhas) { printf("%d falha(s)\n", falhas); return 1; }
  printf("rodizio: tudo ok\n");
  return 0;
}
