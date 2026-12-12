// Contas Google desta TV (lgdcontas.h): o indice, a migracao dos arquivos de
// uma conta so, a troca da ativa, a saida e o login repetido.
#include "../src/lgdcontas.h"
#include <stdio.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

int main(void) {
  static LgcIndice x, y;
  static char t[8192];
  int d, yt, a, b, c;
  char arq[64];

  // Sem indice: so o Drive antigo tinha token.
  lgc_zerar(&x);
  OK(lgc_migrar(&x, 1, 0, 1765500000LL, &d, &yt) == 1 && d == 1 && yt == 0, "migrar: so o drive");
  OK(x.ativa[0] == 1 && x.n[0] == 1 && x.ativa[1] == 0 && x.n[1] == 0 && x.prox == 2, "migrar: drive ativo, youtube vazio");
  lgc_arquivo(0, d, arq, sizeof arq);
  OK(!strcmp(arq, "legadrive-1.txt"), "arquivo do drive");
  lgc_arquivo(1, 7, arq, sizeof arq);
  OK(!strcmp(arq, "ytconta-token-7.txt"), "arquivo do youtube");

  // Os dois antigos.
  lgc_zerar(&x);
  OK(lgc_migrar(&x, 1, 1, 5, &d, &yt) == 2 && d == 1 && yt == 2 && x.ativa[0] == 1 && x.ativa[1] == 2, "migrar: os dois");
  OK(x.c[0][0].criada == 5, "migrar: data do vinculo");

  // Conta nova nao vira ativa sozinha; ativar troca; ids nunca repetem.
  a = lgc_novo(&x, 1, 10);
  OK(a == 3 && x.ativa[1] == 2 && x.n[1] == 2, "novo: id 3, a ativa continua");
  OK(lgc_ativar(&x, 1, a) && x.ativa[1] == 3 && !lgc_ativar(&x, 1, a), "ativar: troca uma vez");
  OK(!lgc_ativar(&x, 1, 99) && x.ativa[1] == 3, "ativar: id que nao existe nao muda nada");

  // Ida e volta pelo texto, com nomes que tem TAB e quebra de linha.
  lgc_identidade(&x, 1, 2, "UCaaaa", "Kurt\tRamos", NULL);
  lgc_identidade(&x, 0, 1, "kurt@example.com", "Kurt", "kurt@example.com");
  lgc_texto(&x, t, sizeof t);
  OK(lgc_ler(&y, t) == 1, "ler: e um indice");
  OK(y.n[0] == 1 && y.n[1] == 2 && y.ativa[0] == 1 && y.ativa[1] == 3 && y.prox == 4, "ler: listas, ativas e prox");
  OK(!strcmp(lgc_conta(&y, 1, 2)->nome, "Kurt Ramos") && !strcmp(lgc_conta(&y, 1, 2)->chave, "UCaaaa"), "ler: nome limpo e chave");
  OK(!strcmp(lgc_conta(&y, 0, 1)->email, "kurt@example.com") && lgc_conta(&y, 1, 3)->criada == 10, "ler: email e data");
  OK(!lgc_ler(&y, "legadrive\n") && !lgc_ler(&y, "") && !lgc_ler(&y, NULL), "ler: outro arquivo nao e indice");

  // Ativa que sumiu da lista: a primeira; prox acima de todo id.
  OK(lgc_ler(&y, "contas-google\t1\nprox\t2\nativa\tyoutube\t9\nconta\tyoutube\t5\t0\t\t\t\nconta\tyoutube\t6\t0\n") &&
     y.ativa[1] == 5 && y.prox == 7 && y.n[1] == 2, "ler: ativa invalida e prox corrigidos");
  OK(lgc_ler(&y, "contas-google\t1\nconta\tdrive\t3\t0\nconta\tdrive\t3\t0\nconta\tnada\t4\t0\n") && y.n[0] == 1 && y.n[1] == 0,
     "ler: id repetido e servico desconhecido ficam de fora");

  // Remover: a ativa passa para a seguinte, depois a anterior, depois nenhuma.
  lgc_zerar(&x);
  a = lgc_novo(&x, 1, 1); b = lgc_novo(&x, 1, 2); c = lgc_novo(&x, 1, 3);
  lgc_ativar(&x, 1, b);
  OK(lgc_remover(&x, 1, b) == c && x.n[1] == 2, "remover a ativa do meio: a seguinte");
  OK(lgc_remover(&x, 1, c) == a, "remover a ativa do fim: a anterior");
  OK(lgc_remover(&x, 1, 42) == a && x.n[1] == 1, "remover id que nao existe: nada muda");
  OK(lgc_remover(&x, 1, a) == 0 && x.n[1] == 0 && x.ativa[1] == 0, "remover a ultima: nenhuma");
  OK(lgc_novo(&x, 1, 4) == 4, "ids nao sao reusados");

  // Remover uma que nao e a ativa nao troca a ativa.
  lgc_zerar(&x);
  a = lgc_novo(&x, 0, 1); b = lgc_novo(&x, 0, 2);
  lgc_ativar(&x, 0, a);
  OK(lgc_remover(&x, 0, b) == a, "remover outra: a ativa fica");

  // Login repetido da mesma conta: a linha velha sai (quem chama apaga o token).
  lgc_zerar(&x);
  a = lgc_novo(&x, 1, 1); lgc_identidade(&x, 1, a, "UCcanal", "Canal", NULL);
  b = lgc_novo(&x, 1, 2); lgc_ativar(&x, 1, b);
  OK(lgc_identidade(&x, 1, b, "UCcanal", "Canal", NULL) == a && x.n[1] == 1 && x.ativa[1] == b, "repetido: a velha sai, a nova fica ativa");
  c = lgc_novo(&x, 1, 3);
  OK(lgc_identidade(&x, 1, c, "", "Outro", NULL) == 0 && x.n[1] == 2, "chave vazia nunca junta");
  // A mesma chave em outro servico nao e duplicata.
  d = lgc_novo(&x, 0, 4);
  OK(lgc_identidade(&x, 0, d, "UCcanal", NULL, NULL) == 0 && x.n[1] == 2, "outro servico nao junta");

  // Cheia.
  lgc_zerar(&x);
  for (a = 0; a < LGC_MAX; a++) lgc_novo(&x, 0, 0);
  OK(lgc_novo(&x, 0, 0) == 0 && x.n[0] == LGC_MAX, "cheia: nao cria");

  if (falhas) { printf("lgdcontas: %d falha(s)\n", falhas); return 1; }
  printf("lgdcontas: ok\n");
  return 0;
}
