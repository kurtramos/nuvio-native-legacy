// O texto livre do LegacyTube (src/lttexto.c): quebra em linhas sem perder nada.
// O text.h de verdade pede OpenGL: aqui, so o que o modulo usa, com uma fonte de
// mentira em que cada caractere mede 10.
#define NV_TEXT_H
#include <stdio.h>
#include <string.h>
typedef int TxtEstilo;
typedef int TxtFamilia;
typedef struct { int w, h; } TxtLinha;

static char saida[64][600];
static int nSaida, medidas;
static float ultY;
static TxtFamilia txt_fonte_interface(void) { return 0; }
static int txt_largura_familia(TxtEstilo e, const char *s, TxtFamilia f) {
  int n = 0;
  (void)f;
  medidas++;
  for (; *s; s++) if (((unsigned char)*s & 0xC0) != 0x80) n++;
  return n * (e ? e : 10);
}
static size_t txt_token_tam(const char *s) { size_t n = 0; while (s[n] && s[n] != ' ' && s[n] != '\n') n++; return n; }
static TxtLinha txt_linha_cru(TxtEstilo e, const char *s, int r, int g, int b, int a) {
  TxtLinha l = { 0, 20 };
  (void)r; (void)g; (void)b; (void)a;
  if (nSaida < 64) snprintf(saida[nSaida++], sizeof saida[0], "%s", s);
  l.w = txt_largura_familia(e, s, 0);
  return l;
}
static void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)a; ultY = y; }
#include "../src/lttexto.c"

static int falhas;
#define CHECK(c, ...) do { if (!(c)) { printf("FALHA: " __VA_ARGS__); printf("\n"); falhas++; } } while (0)

static float por(const char *s, float w, int max) { nSaida = 0; return lttexto(10, s, 1, 2, 3, 0, 0, w, 30, 1, max); }
static void linhas(const char *oque, const char *s, float w, int n, const char *const *v) {
  por(s, w, LTTX_LINHAS);
  CHECK(nSaida == n, "%s: %d linhas, esperado %d", oque, nSaida, n);
  for (int i = 0; i < n && i < nSaida; i++) CHECK(!strcmp(saida[i], v[i]), "%s: linha %d = \"%s\", esperado \"%s\"", oque, i, saida[i], v[i]);
}

int main(void) {
  { const char *v[] = { "um dois", "tres" }; linhas("palavras", "um dois tres", 80, 2, v); }
  { const char *v[] = { "um", "dois" }; linhas("quebra do texto", "um\ndois", 400, 2, v); }
  // Um link mais largo que a coluna quebra, e o que vem depois dele continua.
  { const char *v[] = { "veja", "https://ex", "emplo.org/", "abc", "fim" }; linhas("link comprido", "veja https://exemplo.org/abc\nfim", 100, 5, v); }
  { const char *v[] = { "aaaa", "bbbb" }; linhas("espacos de sobra", "  aaaa   \n   bbbb  ", 40, 2, v); }
  { const char *v[] = { "\xc3\xa9\xc3\xa9\xc3\xa9", "\xc3\xa9\xc3\xa9" }; linhas("acento inteiro", "\xc3\xa9\xc3\xa9\xc3\xa9\xc3\xa9\xc3\xa9", 30, 2, v); }
  // Um paragrafo em branco fica; varios seguidos viram um; no fim, nenhum.
  CHECK(por("a\n\nb", 400, 99) == 90 && nSaida == 2, "uma linha em branco (%d)", nSaida);
  CHECK(por("a\n\n\n\n b", 400, 99) == 90, "varias em branco viram uma");
  CHECK(por("a\n\n\n", 400, 99) == 30, "nenhuma em branco no fim");
  // O corte: a ultima linha leva "…" e continua cabendo.
  CHECK(por("aaaa bbbb cccc dddd", 40, 2) == 60 && nSaida == 2 && !strcmp(saida[1], "bbb\xe2\x80\xa6"), "corte com reticencias (%s)", saida[1]);
  CHECK(por("aaaa bbbb", 40, 2) == 60 && !strcmp(saida[1], "bbbb"), "sem corte quando cabe (%s)", saida[1]);
  // Medir nao desenha; a faixa pula o que esta fora da vista.
  nSaida = 0;
  CHECK(lttexto(10, "aaaa bbbb cccc", 1, 2, 3, 0, 0, 40, 30, 0, 99) == 90 && nSaida == 0, "so mede");
  CHECK(lttexto_linhas(10, "aaaa bbbb cccc", 40) == 3 && lttexto_linhas(10, "", 40) == 0 && lttexto_linhas(10, NULL, 40) == 0, "conta as linhas");
  lttexto_faixa(70, 100); por("aaaa bbbb cccc dddd eeee", 40, 99);
  CHECK(nSaida == 2 && !strcmp(saida[0], "cccc") && !strcmp(saida[1], "dddd") && ultY == 90, "so a faixa da vista (%d)", nSaida);
  lttexto_faixa(-1e9f, 1e9f);
  // As linhas ficam guardadas por texto, largura e estilo.
  { char s[] = "aaaa bbbb cccc"; int n;
    lttexto_linhas(10, s, 95); medidas = 0; lttexto_linhas(10, s, 95); n = medidas;
    CHECK(n <= 1, "guardado: mediu %d vezes de novo", n);
    CHECK(lttexto_linhas(10, s, 45) == 3 && lttexto_linhas(20, s, 95) == 3, "outra largura e outro estilo quebram de novo");
    s[4] = '\n'; CHECK(lttexto_linhas(10, s, 95) == 2 && lttexto_linhas(10, s, 400) == 2, "o mesmo lugar com outro texto quebra de novo"); }
  // Linha por linha (a legenda na caixa do video): as mesmas de quem desenha tudo.
  { const char *s = "uma fala comprida numa linha so\n- outra\n\n\xc3\xa9\xc3\xa9"; char l[64], c[4];
    int n = lttexto_linhas(10, s, 120);
    por(s, 120, 99);
    CHECK(n == 7 && nSaida == 6, "a fala comprida continua na linha de baixo (%d linhas, %d com texto)", n, nSaida);
    for (int i = 0, k = 0; i < n; i++)
      if (lttexto_linha(10, s, 120, i, l, sizeof l)) { CHECK(k < nSaida && !strcmp(l, saida[k]), "linha %d = \"%s\"", i, l); k++; }
    CHECK(lttexto_linha(10, s, 120, 5, l, sizeof l) == 0 && !l[0], "a linha em branco vem vazia");
    CHECK(lttexto_linha(10, s, 120, n, l, sizeof l) == 0 && lttexto_linha(10, s, 120, -1, l, sizeof l) == 0 &&
          lttexto_linha(10, "", 120, 0, l, sizeof l) == 0 && lttexto_linha(10, NULL, 120, 0, l, sizeof l) == 0, "fora do texto: nada");
    CHECK(lttexto_linha(10, s, 120, 6, c, sizeof c) == 2 && !strcmp(c, "\xc3\xa9"), "um destino pequeno corta no caractere inteiro"); }
  { static char g[12001]; int n;   // uma descricao inteira, sem estourar
    for (int i = 0; i < 12000; i++) g[i] = i % 8 == 7 ? ' ' : 'x';
    n = lttexto_linhas(10, g, 70);
    CHECK(n == LTTX_LINHAS, "texto enorme para no limite (%d)", n);
    CHECK(por(g, 700, 99) == 99 * 30 && nSaida == 64, "e desenha ate o pedido"); }
  for (int i = 0; i < 400; i++) { char s[32]; snprintf(s, sizeof s, "texto %d", i); CHECK(lttexto_linhas(10, s, 60) == 2, "o %d", i); }

  if (falhas) { printf("%d falha(s)\n", falhas); return 1; }
  printf("lttexto: ok\n");
  return 0;
}
