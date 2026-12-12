// tests/legacytube.sh: a parte pura do LegacyTube (src/legacytube_texto.c) —
// o JSON que o LegacyTube.kt devolve e a resposta do SponsorBlock.
#include "../src/legacytube.h"
#include <stdio.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

int main(void) {
  LtItem it[4];
  LtTrecho tr[8];
  char e[100];
  int n;
  n = legacytube_ler_itens("{\"itens\":[{\"id\":\"dQw4w9WgXcQ\",\"titulo\":\"Never Gonna \\u2764\",\"canal\":\"Rick\","
                           "\"duracao\":213,\"capa\":\"https://i.ytimg.com/a.jpg\"},{\"id\":\"\",\"titulo\":\"sem id\"}]}",
                           it, 4, e, sizeof e);
  OK(n == 1 && !strcmp(it[0].id, "dQw4w9WgXcQ") && it[0].duracao == 213 && strstr(it[0].titulo, "\xe2\x9d\xa4"),
     "itens: le id, duracao, emoji; sem id fica de fora");
  n = legacytube_ler_itens("{\"itens\":[{\"id\":\"abcdefghijk\",\"titulo\":\"Ao vivo\",\"canal\":\"C\",\"duracao\":-1,"
                           "\"vivo\":1,\"quando\":1765000000,\"canalUrl\":\"https://www.youtube.com/channel/UCx\","
                           "\"avatar\":\"https://yt3.ggpht.com/a\"}]}", it, 4, e, sizeof e);
  OK(n == 1 && it[0].vivo == 1 && it[0].quando == 1765000000LL && !strcmp(it[0].canalUrl, "https://www.youtube.com/channel/UCx") &&
     it[0].avatar[0], "itens: ao vivo, data, canal e avatar");
  OK(legacytube_ler_itens("{\"erro\":\"ReCaptchaException: reCaptcha\"}", it, 4, e, sizeof e) == -1 &&
     !strncmp(e, "ReCaptcha", 9), "itens: erro do Kotlin");
  OK(legacytube_ler_itens(NULL, it, 4, e, sizeof e) == -1, "itens: sem resposta");

  n = legacytube_ler_trechos("[{\"category\":\"sponsor\",\"actionType\":\"skip\",\"segment\":[30.5,62.25],\"UUID\":\"x\"},"
                             "{\"category\":\"selfpromo\",\"actionType\":\"mute\",\"segment\":[100,110]},"
                             "{\"category\":\"interaction\",\"actionType\":\"skip\",\"segment\":[200,200.5]},"
                             "{\"category\":\"selfpromo\",\"actionType\":\"skip\",\"segment\":[300,320]}]", tr, 8);
  OK(n == 2 && tr[0].ini == 30.5 && tr[0].fim == 62.25 && !strcmp(tr[1].categoria, "selfpromo"),
     "trechos: so skip, sem os de menos de 1 s");
  OK(legacytube_ler_trechos("Not Found", tr, 8) == 0 && legacytube_ler_trechos(NULL, tr, 8) == 0, "trechos: 404");

  { unsigned pulados = 0; int q = -1;
    OK(legacytube_trecho_em(tr, n, 10.0, &pulados, &q) < 0, "fora de trecho nao pula");
    OK(legacytube_trecho_em(tr, n, 31.0, &pulados, &q) == 62.25 && q == 0, "dentro do trecho pula para o fim");
    OK(legacytube_trecho_em(tr, n, 40.0, &pulados, &q) < 0, "o mesmo trecho so pula uma vez (voltar atras e ver)");
    OK(legacytube_trecho_em(tr, n, 319.8, &pulados, &q) < 0, "no fim do trecho (folga) nao pula"); }

  { LtTrecho t[3] = { { 30.0, 60.0, "sponsor" }, { -5.0, 10.0, "intro" }, { 590.0, 700.0, "outro" } };
    float a[3], b[3];
    int nf = legacytube_trechos_fracoes(t, 3, 600.0, a, b, 3);
    OK(nf == 3 && a[0] > 0.0499f && a[0] < 0.0501f && b[0] > 0.0999f && b[0] < 0.1001f, "fracoes: trecho no meio");
    OK(a[1] == 0.0f && b[2] == 1.0f, "fracoes: cortadas em 0 e 1");
    OK(legacytube_trechos_fracoes(t, 3, 0.0, a, b, 3) == 0, "fracoes: sem duracao, nada");
    OK(legacytube_trechos_fracoes(t, 3, 600.0, a, b, 1) == 1, "fracoes: respeita o maximo"); }
  OK(legacytube_regra_fim(590, 600) && legacytube_regra_fim(960, 1000), "fim: ultimos 20 s ou 95%");
  OK(!legacytube_regra_fim(300, 600) && !legacytube_regra_fim(0, 600) && !legacytube_regra_fim(20, 25),
     "fim: no meio, sem posicao ou video curtissimo nao");

  printf("%s (%d falha(s))\n", falhas ? "FALHOU" : "tudo ok", falhas);
  return falhas ? 1 : 0;
}
