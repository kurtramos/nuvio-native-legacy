// O player do LegacyTube, parte pura (src/ltplayer.c): extras do "resolver",
// comentarios, votos do Return YouTube Dislike, numero curto, capitulos,
// storyboard e ajustes -> pedido.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/ltplayer.h"

static int falhas;
#define CHECK(c, ...) do { if (!(c)) { printf("FALHA: " __VA_ARGS__); printf("\n"); falhas++; } } while (0)

static void curto(long long n, const char *esperado) {
  char b[16];
  ltp_numero_curto(n, b, sizeof b);
  CHECK(!strcmp(b, esperado), "curto(%lld) = \"%s\", esperado \"%s\"", n, b, esperado);
}

// UTF-8 inteiro ate o fim: nenhum caractere partido no corte.
static int utf8Inteiro(const char *s) {
  const unsigned char *p = (const unsigned char *)s;
  while (*p) {
    int n = *p < 0x80 ? 0 : (*p & 0xE0) == 0xC0 ? 1 : (*p & 0xF0) == 0xE0 ? 2 : (*p & 0xF8) == 0xF0 ? 3 : -1;
    if (n < 0) return 0;
    for (p++; n > 0; n--, p++) if ((*p & 0xC0) != 0x80) return 0;
  }
  return 1;
}

// {"<antes>"<chave>":"<c repetido n vezes>"<depois>} (quem chama libera)
static char *jsonLongo(const char *antes, const char *c, int n, const char *depois) {
  size_t la = strlen(antes), lc = strlen(c), ld = strlen(depois);
  char *s = malloc(la + lc * (size_t)n + ld + 1), *p = s;
  if (!s) exit(2);
  memcpy(p, antes, la); p += la;
  for (int i = 0; i < n; i++) { memcpy(p, c, lc); p += lc; }
  memcpy(p, depois, ld + 1);
  return s;
}

static const char *RESOLVER =
  "{\"titulo\":\"Cable desk\",\"canal\":\"Kurt\",\"duracao\":1122,\"url\":\"file:///x.mpd\","
  "\"likes\":24180,\"views\":1500000,\"inscritos\":-1,\"fraco\":1,\"tela\":720,"
  "\"atualItag\":298,\"autoItag\":298,\"audioAtual\":\"en.4\","
  "\"descricao\":\"Linha 1\\nLinha 2 com \\\"aspas\\\"\","
  "\"qualidades\":[{\"itag\":298,\"h\":720,\"fps\":60,\"codec\":\"H.264\",\"hdr\":0},"
  "{\"itag\":135,\"h\":480,\"fps\":30,\"codec\":\"H.264\",\"hdr\":0},{\"itag\":0,\"h\":360}],"
  "\"audios\":[{\"id\":\"en.4\",\"nome\":\"English\",\"tipo\":\"original\"},"
  "{\"id\":\"es.3\",\"nome\":\"Espa\\u00f1ol\",\"tipo\":\"dublado\"},{\"id\":\"fil.3\",\"nome\":\"Filipino\",\"tipo\":\"auto\"}],"
  "\"capitulos\":[{\"t\":0,\"nome\":\"Intro\"},{\"t\":95,\"nome\":\"Desk\"},{\"t\":422,\"nome\":\"Under $20\"},{\"t\":400,\"nome\":\"fora de ordem\"}],"
  "\"sbW\":160,\"sbH\":90,\"sbN\":561,\"sbMs\":2000,\"sbX\":5,\"sbY\":5,"
  "\"sbUrls\":[\"https://i.ytimg.com/sb/a/M0.jpg?x=1\",\"https://i.ytimg.com/sb/a/M1.jpg\",\"https://i.ytimg.com/sb/a/M\\u0032.jpg\"]}";

int main(void) {
  static LtpInfo in;
  static LtpComent cs[8];
  char b[64];
  int f, c, l, n, mais, desl;
  long long tot, lk, dk;

  // --- extras do resolver ---
  CHECK(ltp_ler_info(RESOLVER, &in) == 1, "le os extras");
  CHECK(in.nq == 2, "duas qualidades validas (%d)", in.nq);
  CHECK(in.q[0].itag == 298 && in.q[0].altura == 720 && in.q[0].fps == 60 && !strcmp(in.q[0].codec, "H.264"), "720p60 H.264");
  CHECK(in.atualItag == 298 && ltp_qual_atual(&in) == 0, "a atual e a primeira");
  CHECK(in.na == 3 && !strcmp(in.a[1].nome, "Espa\xc3\xb1ol") && !strcmp(in.a[2].tipo, "auto"), "faixas de audio");
  CHECK(!strcmp(in.audioAtual, "en.4"), "audio atual");
  CHECK(in.nc == 3, "capitulos em ordem, o fora de ordem sai (%d)", in.nc);
  CHECK(in.likes == 24180 && in.views == 1500000 && in.inscritos == -1, "contagens");
  CHECK(in.fraco == 1 && in.tela == 720, "fraco e tela");
  CHECK(!strcmp(in.descricao, "Linha 1\nLinha 2 com \"aspas\""), "descricao com quebra (%s)", in.descricao);
  CHECK(in.nSb == 3 && !strcmp(in.sb[2], "https://i.ytimg.com/sb/a/M2.jpg") && !strcmp(in.sb[0], "https://i.ytimg.com/sb/a/M0.jpg?x=1"),
        "folhas do storyboard (%d)", in.nSb);
  CHECK(ltp_ler_info("{\"erro\":\"x\"}", &in) == 0 && in.nq == 0 && in.likes == -1, "erro = vazio");
  CHECK(ltp_ler_info(NULL, &in) == 0, "NULL");
  // A descricao inteira do YouTube (ate 5000 caracteres): o que o Kotlin manda
  // (11900 bytes) cabe; o que passar e cortado num caractere inteiro.
  { const char *ini = "{\"qualidades\":[{\"itag\":1,\"h\":1}],\"descricao\":\"", *fim = "\"}";
    char *j = jsonLongo(ini, "\xd0\xb6", 5950, fim);
    ltp_ler_info(j, &in);
    CHECK(strlen(in.descricao) == 11900 && utf8Inteiro(in.descricao), "descricao de 11900 bytes inteira (%d)", (int)strlen(in.descricao));
    free(j);
    j = jsonLongo(ini, "\xe3\x81\x82", 5000, fim);
    ltp_ler_info(j, &in);
    CHECK(strlen(in.descricao) > 11990 && strlen(in.descricao) < sizeof in.descricao && utf8Inteiro(in.descricao),
          "descricao longa demais cortada num caractere inteiro (%d)", (int)strlen(in.descricao));
    free(j); }

  // --- capitulo em tal ponto ---
  ltp_ler_info(RESOLVER, &in);
  CHECK(ltp_capitulo_em(in.c, in.nc, 0) == 0, "no zero, o primeiro");
  CHECK(ltp_capitulo_em(in.c, in.nc, 94.0) == 0, "antes do segundo");
  CHECK(ltp_capitulo_em(in.c, in.nc, 422) == 2, "o terceiro");
  CHECK(ltp_capitulo_em(in.c, 0, 50) == -1, "sem capitulos");
  { static LtpInfo um;
    ltp_ler_info("{\"capitulos\":[{\"t\":0,\"nome\":\"So um\"}],\"qualidades\":[{\"itag\":1,\"h\":1}]}", &um);
    CHECK(um.nc == 0, "um capitulo so nao conta"); }

  // --- storyboard ---
  CHECK(ltp_storyboard_quadro(&in, 0, &f, &c, &l) && f == 0 && c == 0 && l == 0, "quadro 0");
  CHECK(ltp_storyboard_quadro(&in, 13.0, &f, &c, &l) && f == 0 && c == 1 && l == 1, "13 s = quadro 6 (%d %d %d)", f, c, l);
  CHECK(ltp_storyboard_quadro(&in, 50.0, &f, &c, &l) && f == 1 && c == 0 && l == 0, "50 s = folha 1 (%d %d %d)", f, c, l);
  CHECK(ltp_storyboard_quadro(&in, 99999.0, &f, &c, &l) && f == 2, "alem do fim: a ultima folha que existe (%d)", f);
  { static LtpInfo sem; ltp_zerar(&sem); CHECK(!ltp_storyboard_quadro(&sem, 10, &f, &c, &l), "sem storyboard"); }

  // --- numero curto ---
  curto(-1, ""); curto(0, "0"); curto(999, "999"); curto(1000, "1K"); curto(1299, "1.2K");
  curto(24180, "24K"); curto(999999, "999K"); curto(1000000, "1M"); curto(3450000, "3.4M");
  curto(1100000000LL, "1.1B"); curto(25000000000LL, "25B");

  // --- rotulo e ajustes ---
  { LtpQual q = { 1, 1080, 60, 0, 0, "VP9" }; ltp_qual_rotulo(&q, b, sizeof b); CHECK(!strcmp(b, "1080p60"), "1080p60 (%s)", b); }
  { LtpQual q = { 1, 2160, 30, 1, 0, "VP9" }; ltp_qual_rotulo(&q, b, sizeof b); CHECK(!strcmp(b, "2160p HDR"), "2160p HDR (%s)", b); }
  { LtpQual q = { 1, 720, 25, 0, 0, "H.264" }; ltp_qual_rotulo(&q, b, sizeof b); CHECK(!strcmp(b, "720p"), "720p (%s)", b); }
  CHECK(ltp_altura_do_ajuste(0) == 0 && ltp_altura_do_ajuste(1) == 2160 && ltp_altura_do_ajuste(6) == 360 && ltp_altura_do_ajuste(9) == 0, "alturas");
  CHECK(LTP_VEL[ltp_vel_indice(100)] == 100 && LTP_VEL[ltp_vel_indice(130)] == 125 && LTP_VEL[ltp_vel_indice(10)] == 25, "velocidades");
  CHECK(ltp_audio_lingua(0, "pt") == NULL && !strcmp(ltp_audio_lingua(1, "pt"), "pt") && ltp_audio_lingua(1, "") == NULL &&
        !strcmp(ltp_audio_lingua(2, "pt"), "en") && !strcmp(ltp_audio_lingua(8, "pt"), "fil") && ltp_audio_lingua(40, "pt") == NULL, "idiomas do audio");
  CHECK(ltp_fraco(0, 1) == 1 && ltp_fraco(0, 0) == 2 && ltp_fraco(1, 0) == 1 && ltp_fraco(2, 1) == 0, "aparelho fraco");
  ltp_arg_resolver(b, sizeof b, "abc", 0, 1, 2, 1, 299, "id:en|4", "pt");
  CHECK(!strcmp(b, "abc|0|1|2|1|299|id:en4|pt"), "argumento sem '|' de fora (%s)", b);

  // --- comentarios ---
  n = ltp_ler_comentarios("{\"total\":1834,\"mais\":1,\"itens\":[{\"autor\":\"@ana\",\"texto\":\"Que mesa!\",\"likes\":1200,"
                          "\"respostas\":4,\"quando\":\"2 days ago\",\"fixado\":1,\"coracao\":0},{\"autor\":\"x\",\"texto\":\"\"}]}",
                          cs, 8, &tot, &mais, &desl);
  CHECK(n == 1 && tot == 1834 && mais == 1 && !desl, "pagina de comentarios (%d)", n);
  CHECK(!strcmp(cs[0].autor, "@ana") && cs[0].likes == 1200 && cs[0].respostas == 4 && cs[0].fixado && !cs[0].coracao, "campos");
  CHECK(!cs[0].avatar[0] && !cs[0].rid[0], "sem foto nem respostas quando o pedido nao traz");
  // Os paragrafos ficam, a foto e a chave das respostas vem, e uma pagina de
  // respostas (sem total) le igual.
  n = ltp_ler_comentarios("{\"total\":-1,\"mais\":0,\"itens\":[{\"autor\":\"@bia\",\"texto\":\"Um\\n\\nDois \\\"tres\\\"\",\"likes\":0,"
                          "\"respostas\":0,\"quando\":\"\",\"avatar\":\"https:\\/\\/yt3.example\\/a=s88\",\"rid\":\"r12\"},"
                          "{\"autor\":\"@caio\",\"texto\":\"so um\",\"respostas\":-1}]}", cs, 8, &tot, &mais, &desl);
  CHECK(n == 2 && tot == -1 && !mais, "duas respostas (%d)", n);
  CHECK(!strcmp(cs[0].texto, "Um\n\nDois \"tres\""), "paragrafos do comentario (%s)", cs[0].texto);
  CHECK(!strcmp(cs[0].avatar, "https://yt3.example/a=s88") && !strcmp(cs[0].rid, "r12"), "foto e chave (%s, %s)", cs[0].avatar, cs[0].rid);
  CHECK(!cs[1].avatar[0] && !cs[1].rid[0] && cs[1].respostas == -1 && cs[1].likes == -1, "o segundo nao herda nada do primeiro");
  { char *j = jsonLongo("{\"itens\":[{\"autor\":\"@longo\",\"texto\":\"", "\xf0\x9f\x8e\xb5", 700, "\",\"rid\":\"r9\"}]}");
    n = ltp_ler_comentarios(j, cs, 8, &tot, &mais, &desl);
    CHECK(n == 1 && strlen(cs[0].texto) > 1590 && strlen(cs[0].texto) < sizeof cs[0].texto && utf8Inteiro(cs[0].texto) && !strcmp(cs[0].rid, "r9"),
          "comentario longo cortado num caractere inteiro (%d)", (int)strlen(cs[0].texto));
    free(j); }
  CHECK(ltp_ler_comentarios("{\"erro\":\"x\"}", cs, 8, &tot, &mais, &desl) == -1, "erro");
  CHECK(ltp_ler_comentarios("{\"total\":-1,\"mais\":0,\"desligados\":1,\"itens\":[]}", cs, 8, &tot, &mais, &desl) == 0 && desl, "desligados");

  // --- votos ---
  CHECK(ltp_ler_votos("{\"id\":\"abc\",\"dateCreated\":\"x\",\"likes\":24180,\"dislikes\":1203,\"rating\":4.8,\"viewCount\":9}", &lk, &dk) &&
        lk == 24180 && dk == 1203, "votos");
  CHECK(!ltp_ler_votos("{\"title\":\"Not Found\",\"status\":404}", &lk, &dk), "404");

  if (falhas) { printf("%d falha(s)\n", falhas); return 1; }
  printf("ltplayer: ok\n");
  return 0;
}
