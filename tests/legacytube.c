// tests/legacytube.sh: a parte pura do LegacyTube (src/legacytube_texto.c) —
// o JSON que o LegacyTube.kt devolve e a resposta do SponsorBlock.
#include "../src/legacytube.h"
#include "../src/video_reconexao.h"
#undef NDEBUG
#include <assert.h>
#include <stdio.h>
#include <string.h>

static int falhas;
#define OK(c, m) do { if (c) printf("ok  %s\n", m); else { printf("FALHOU %s\n", m); falhas++; } } while (0)

static void parou(void) {
  // Tudo bem, ou ainda abrindo.
  assert(legacytube_regra_parou(0, 0, 0, 0, 0, 0) == LT_SEGUE);
  assert(legacytube_regra_parou(0, 0, 44999, 0, 0, 0) == LT_SEGUE);
  // Recusado no meio do video, com o player ainda esperando para reabrir o mesmo link: renova ja.
  assert(legacytube_regra_parou(2004, 0, 0, 0, 0, 0) == LT_RENOVA);
  // Aberto num ponto que o YouTube recusa: o player desiste na hora.
  assert(legacytube_regra_parou(2004, 1, 900, 0, 0, 0) == LT_RENOVA);
  // A fonte nova ainda entra: espera. Depois a segunda vez, e entao desiste.
  assert(legacytube_regra_parou(2004, 1, 900, 1, 4999, 0) == LT_SEGUE);
  assert(legacytube_regra_parou(2004, 1, 900, 1, 5000, 0) == LT_RENOVA);
  assert(legacytube_regra_parou(2004, 1, 900, 2, 5000, 0) == LT_DESISTE);
  // A rede caiu: as reaberturas do player primeiro.
  assert(legacytube_regra_parou(2001, 0, 0, 0, 0, 0) == LT_SEGUE);
  assert(legacytube_regra_parou(2001, 1, 0, 0, 0, 0) == LT_RENOVA);
  // Nunca abre e nunca da erro: renova, e um dia desiste.
  assert(legacytube_regra_parou(0, 0, 45000, 0, 0, 0) == LT_RENOVA);
  assert(legacytube_regra_parou(0, 0, 45000, 2, 60000, 0) == LT_DESISTE);
  // Formato que a TV nao toca, e ao vivo: outra fonte nao muda nada.
  assert(legacytube_regra_parou(4001, 1, 0, 0, 0, 0) == LT_DESISTE);
  assert(legacytube_regra_parou(2004, 0, 0, 0, 0, 1) == LT_SEGUE);
  assert(legacytube_regra_parou(2004, 1, 0, 0, 0, 1) == LT_DESISTE);
}

// --- A REDE CAI NO MEIO DE UM VIDEO ----------------------------------------------------------
// A conta e a de src/legacytube.c (parou.inc) e a reconexao e a de src/video_reconexao.h. O resto
// repete src/video_android.c: quando ha imagem, qual e o erro e quando a sessao reabre.
typedef unsigned Uint32;
static unsigned agora, caiu, voltou, abreEm;      // a rede falta em [caiu, voltou)
static int abrindo, prontoLoad, falhou, reconErroPend, reconErroCod;
static NvReconexao recon;
static double pos;
static struct { int renovou, modo; Uint32 renovouMs, abriuMs; double ultPos, renovouPos; struct { int vivo; } it; } atual;
static int recusado;                              // o YouTube recusa o link daqui em diante (403)
static Uint32 SDL_GetTicks(void) { return agora; }
static int video_pronto(void) { return prontoLoad; }
static int video_falhou(void) { return falhou; }
static int video_erro_codigo(void) { return falhou || recon.pendente ? reconErroCod : 0; }
static int video_reconectando(void) { return nv_recon_ativa(&recon) && (recon.pendente || !prontoLoad) ? recon.tentativa : 0; }
static int decide(void) {
#include "parou.inc"
  return acao;
}
static int comRede(void) { return agora < caiu || agora >= voltou; }
static void abrir(void) { prontoLoad = falhou = 0; abrindo = 1; abreEm = agora; }
static void erro(int cod) { reconErroCod = cod; reconErroPend = 1; }
static void player(void) {
  if (abrindo && comRede() && !recusado && agora - abreEm >= 1500) { abrindo = 0; prontoLoad = 1; }
  else if (abrindo && (!comRede() || recusado) && agora - abreEm >= 6000) { abrindo = 0; erro(recusado ? 2004 : 2001); }
  else if (prontoLoad && !recon.pendente && !falhou) {
    if (!comRede() || recusado) erro(recusado ? 2004 : 2001); else pos += 0.016;
  }
  if (prontoLoad) nv_recon_progresso(&recon, pos);
  if (!falhou && !prontoLoad && nv_recon_expirou(&recon, agora)) erro(2002);
  if (reconErroPend) {
    reconErroPend = 0;
    if (!nv_recon_erro(&recon, 1, agora, pos)) falhou = 1;
  }
  if (nv_recon_vencida(&recon, agora)) abrir();
}
// 0 = o video seguiu; 1 = ficou sem imagem; negativo = o segundo em que fechou (-1 = na hora).
static int renovacoes; static unsigned primeiraEm;
static int queda(unsigned quedaMs, int vivo, int recusa, int recarrega) {
  const unsigned t0 = 600000;                     // dez minutos de video
  memset(&atual, 0, sizeof atual); memset(&recon, 0, sizeof recon);
  prontoLoad = 1; falhou = reconErroPend = reconErroCod = abrindo = recusado = 0;
  pos = 600.0; atual.modo = LT_VIDEOS; atual.it.vivo = vivo;
  caiu = t0; voltou = t0 + quedaMs; renovacoes = 0; primeiraEm = 0;
  for (agora = t0 - 1000; agora < t0 + 180000; agora += 16) {
    if (recusa && agora >= t0 && !renovacoes) recusado = 1;
    if (recarrega && agora >= t0 && agora < t0 + 16) abrir();   // "recarregar o video", pelo menu do player
    player();
    if (prontoLoad) atual.ultPos = pos;
    int acao = decide();
    if (acao == LT_DESISTE) return -1 - (int)((agora - t0) / 1000);
    if (acao == LT_RENOVA) {
      if (!renovacoes++) primeiraEm = agora - t0;
      atual.renovou++; atual.renovouMs = agora; atual.renovouPos = atual.ultPos;
      if (comRede()) { recusado = 0; memset(&recon, 0, sizeof recon); abrir(); atual.abriuMs = agora; }
    }
  }
  return prontoLoad ? 0 : 1;
}
static void quedas(void) {
  int r;
  OK(!queda(2000, 0, 0, 0) && !renovacoes, "rede: 2 s sem ela no meio do video, ele continua sem pedir outra fonte");
  OK(!queda(20000, 0, 0, 0) && !renovacoes, "rede: 20 s sem ela, o player volta sozinho");
  OK(!queda(40000, 0, 0, 0) && !renovacoes, "rede: 40 s sem ela, tambem");
  OK(!queda(2000, 1, 0, 0) && !renovacoes, "rede: 2 s sem ela num canal ao vivo, ele nao fecha");
  OK(!queda(20000, 1, 0, 0) && !renovacoes, "rede: 20 s, ao vivo");
  OK(!queda(0, 0, 0, 1) && !renovacoes, "recarregar no meio do video nao pede outra fonte");
  OK(!queda(0, 1, 0, 1) && !renovacoes, "recarregar um canal ao vivo nao o fecha");
  r = queda(170000, 0, 0, 0);
  OK(r < -40 && r > -120, "rede: se nao volta, o app desiste e diz, sem ficar em Abrindo para sempre");
  OK(!queda(0, 0, 1, 0) && renovacoes == 1 && primeiraEm < 100, "link recusado no meio do video: outra fonte na hora");
}

int main(void) {
  parou();
  quedas();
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
