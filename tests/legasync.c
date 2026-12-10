// tests/legasync.sh: a parte pura do LegaSync (src/legasync_texto.c) — nomes
// dos arquivos da Live TV entre perfis e a impressao digital.
#include "../src/legasync.h"
#include <stdio.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

int main(void) {
  char g[80], l[80];
  legasync_nome_generico("xtream-p3-s7.txt", 3, g, sizeof g);
  OK(!strcmp(g, "xtream-p{P}-s7.txt"), "generico: conta Xtream");
  legasync_nome_local(g, 5, l, sizeof l);
  OK(!strcmp(l, "xtream-p5-s7.txt"), "local: outro numero de perfil");
  legasync_nome_generico("livetv-contas-p3.txt", 3, g, sizeof g);
  OK(!strcmp(g, "livetv-contas-p{P}.txt"), "generico: cadastro");
  legasync_nome_generico("m3u-p31-s2.txt", 3, g, sizeof g);
  OK(!strcmp(g, "m3u-p31-s2.txt"), "perfil 3 nao casa com o 31");
  legasync_nome_generico("ltv-urls.txt", 0, g, sizeof g);
  OK(!strcmp(g, "ltv-urls.txt"), "sem perfil fica como esta");
  { unsigned long long a = legasync_hash(legasync_hash(0, "ab"), "c");
    unsigned long long b = legasync_hash(legasync_hash(0, "a"), "bc");
    OK(a && b && a != b, "hash separa nome de conteudo");
    OK(legasync_hash(0, "x") == legasync_hash(0, "x"), "hash estavel"); }
  printf("%s (%d falha(s))\n", falhas ? "FALHOU" : "tudo ok", falhas);
  return falhas ? 1 : 0;
}
