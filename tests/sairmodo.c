// tests/sairmodo.sh: a parte pura do "Ao sair" (src/sairmodo.c): a migracao
// do pip-modo.txt, quando o player fica tocando com o app fechado, o canto do
// mini player e o tempo da barra.
#include "../src/sairmodo.h"
#include <stdio.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

int main(void) {
  char t[48];

  // --- pip-modo.txt -> Ao sair de um canal ---
  OK(sairmodo_de_pipmodo(NULL) == -1, "pip: sem arquivo = nunca escolheu");
  OK(sairmodo_de_pipmodo("") == -1, "pip: vazio = nunca escolheu");
  OK(sairmodo_de_pipmodo("1\n") == SAIR_MINI, "pip: 1 = Mini player");
  OK(sairmodo_de_pipmodo("0\n") == SAIR_PARAR, "pip: 0 = Parar");
  OK(sairmodo_de_pipmodo(" 1\r\n") == SAIR_MINI, "pip: espacos e CRLF");
  OK(sairmodo_de_pipmodo("x") == -1, "pip: lixo = nunca escolheu");
  OK(!strcmp(sairmodo_para_pipmodo(SAIR_MINI), "1\n"), "pip: Mini grava 1");
  OK(!strcmp(sairmodo_para_pipmodo(SAIR_PARAR), "0\n"), "pip: Parar grava 0");
  OK(sairmodo_para_pipmodo(SAIR_PERGUNTAR) == NULL, "pip: Perguntar nao grava");
  OK(sairmodo_para_pipmodo(SAIR_AUDIO) == NULL, "pip: So audio nao grava");
  { int m;
    for (m = 0; m < SAIR_N; m++) {
      const char *s = sairmodo_para_pipmodo(m);
      if (s) OK(sairmodo_de_pipmodo(s) == m, "pip: ida e volta");
    } }

  // --- tocar com o app fechado ---
  OK(sairmodo_manter_no_fundo(1, 0, SAIRM_PARAR), "fundo: so audio sempre toca");
  OK(!sairmodo_manter_no_fundo(0, 0, SAIRM_CONTINUAR), "fundo: nada tocando = pausa");
  OK(sairmodo_manter_no_fundo(0, 1, SAIRM_CONTINUAR), "fundo: musica + continuar = toca");
  OK(!sairmodo_manter_no_fundo(0, 1, SAIRM_PERGUNTAR), "fundo: musica + perguntar = pausa");
  OK(!sairmodo_manter_no_fundo(0, 1, SAIRM_PARAR), "fundo: musica + parar = pausa");

  // --- canto mais perto ---
  OK(sairmodo_canto(100, 100, 1920, 1080) == 0, "canto: cima-esquerda");
  OK(sairmodo_canto(1800, 100, 1920, 1080) == 1, "canto: cima-direita");
  OK(sairmodo_canto(100, 1000, 1920, 1080) == 2, "canto: baixo-esquerda");
  OK(sairmodo_canto(1800, 1000, 1920, 1080) == 3, "canto: baixo-direita");
  OK(sairmodo_canto(960, 540, 1920, 1080) == 3, "canto: o centro vai para baixo-direita");

  // --- tempo ---
  sairmodo_tempo(210, 1477, t, sizeof t);
  OK(!strcmp(t, "3:30 / 24:37"), "tempo: 3:30 / 24:37");
  sairmodo_tempo(3723, 7200, t, sizeof t);
  OK(!strcmp(t, "1:02:03 / 2:00:00"), "tempo: com horas");
  sairmodo_tempo(65, 0, t, sizeof t);
  OK(!strcmp(t, "1:05"), "tempo: sem duracao");
  sairmodo_tempo(-4, 10, t, sizeof t);
  OK(!strcmp(t, "0:00 / 0:10"), "tempo: negativo vira zero");

  printf(falhas ? "\n%d FALHA(S)\n" : "\ntudo ok\n", falhas);
  return falhas ? 1 : 0;
}
