// Ver ltpagina_janela.sh: partes.h sao funcoes tiradas do src/player.c.
#include <math.h>
#include <stdio.h>
#include <string.h>

#define NV_TELA_W 1920.0f
#define NV_TELA_H 1080.0f
#define PLR_PIP_H 270.0f
#define PLR_ENC_PASSOS 12
#define PLR_ENC_MS 38u
#define PLR_ASP_ORIGINAL 0
typedef unsigned Uint32;
typedef struct { float x, y, w, h; } PlrRect;
typedef struct { float x, y, w, h; } GfxRect;
enum { PA_PARADO = 0, PA_LEVE = 1, PA_RICO = 2 };

static int nivel = PA_RICO, comVideo = 1, canalSessao, retido, aberto, mini, miniVideo, miniGuia, soAudio, miniFocoBtn;
static int visivel, soBarra, saindo, pediuSair, aspecto, aspPendente, cheiaAvisos;
static int miniPagina, pagArmada, pedPagina, janAtiva, qw = 1920, qh = 1080;
static float entrada, janT;
static Uint32 janEm, ultimoInput, relogio = 1000;
static PlrRect janDe, janPara, janAgora, miniGuiaCaixa = { 1040, 108, 800, 450 };
static struct { float x, y, w, h; } pagCaixa;

// O que chegou ao video: o ultimo retangulo e quantos pedidos.
static int jx, jy, jw, jh, pedidos;
static void video_janela(int x, int y, int w, int h) { jx = x; jy = y; jw = w; jh = h; pedidos++; }
static void video_janela_fonte(int sx, int sy, int sw, int sh, int x, int y, int w, int h) { (void)sx; (void)sy; (void)sw; (void)sh; video_janela(x, y, w, h); }
static int video_largura(void) { return qw; }
static int video_altura(void) { return qh; }
static int video_recorte_fonte(void) { return 1; }
static int modoPrecisaRecorte(int m) { (void)m; return 0; }
static PlrRect aspectoRect(int m) { (void)m; return (PlrRect){ 0, 0, 1920, 1080 }; }
static PlrRect aspectoVisivel(int m) { return aspectoRect(m); }
static PlrRect destinoComRecuo(PlrRect r) { return r; }
static float miniEscala(void) { return 1.0f; }
static GfxRect miniIlha(void) { return (GfxRect){ 1380, 60, 500, 400 }; }
static int pa_nivel(void) { return nivel; }
static Uint32 SDL_GetTicks(void) { return relogio; }
static void avisarCascaAberto(int a) { cheiaAvisos += a ? 1 : -1; }
static void tex_pressao_reproducao(int a) { (void)a; }
static void pausao_fechar(void) {}
static void episodios_fechar(void) {}
static void posplay_fechar(void) {}
static void avancoAntesDeSair(void) {}   // ltpagina_estado.sh
static void janelaMandar(PlrRect r);
// 2.1: as medidas do quadro vem do decodificador, e o aspecto recebe a proporcao pronta.
static Uint32 janMs;
static int miniGuiaPreencher;
static int decoderDimensoesVideo(int *w, int *h) { *w = video_largura(); *h = video_altura(); return 1; }
static float aspectoQuadroDim(int w, int h) { return h > 0 ? (float)w / (float)h : 0.0f; }
static PlrRect aspectoRectQ(int m, float q) { (void)q; return aspectoRect(m); }
static PlrRect aspectoVisivelQ(int m, float q) { (void)q; return aspectoVisivel(m); }
// A previa da proporcao na Ilha: aqui nunca aberta, vale a proporcao guardada.
static struct { int ativa; } aspIlha;
static int aspectoVideo(void) { return aspecto; }
static int playerAnimReduzida(void) { return nivel == PA_PARADO; }
static float telaMenorK(void) { return 1.0f; }   // o Tamanho da interface tem teste proprio
#include "partes.h"

static int falhas;
#define CHECK(c, ...) do { if (!(c)) { printf("FALHA: " __VA_ARGS__); printf("\n"); falhas++; } } while (0)
#define EM(x, y, w, h) (jx == (x) && jy == (y) && jw == (w) && jh == (h))

// Anda ate a janela assentar; confere que nunca volta para tras. Devolve os degraus.
static int andar(const char *oque, int cresce) {
  int n = 0, antes = jw;
  while (janAtiva && n < 100) {
    relogio += PLR_ENC_MS;
    janelaPasso(relogio);
    CHECK(n == 0 || (cresce ? jw >= antes : jw <= antes), "%s: o tamanho voltou para tras (%d -> %d)", oque, antes, jw);
    antes = jw; n++;
  }
  CHECK(!janAtiva, "%s: a janela nao assentou", oque);
  return n;
}
static void cheia(void) {
  mini = miniVideo = miniPagina = janAtiva = soAudio = 0; aberto = 1; cheiaAvisos = 1; aspPendente = 0; pagArmada = 0;
  video_janela(0, 0, 1920, 1080);
}

int main(void) {
  // Tela cheia -> pagina -> tela cheia -> pagina -> canto -> pagina, animando.
  cheia();
  CHECK(!player_para_pagina() && aberto && !mini, "sem a pagina armada, nada muda");
  player_pagina_caixa(1, 217, 134, 1056, 594);
  CHECK(player_para_pagina() && mini && miniVideo && miniPagina && !aberto, "tela cheia -> pagina");
  CHECK(player_janela_animando(NULL, NULL, NULL, NULL), "a janela anda");
  { int n = andar("para a caixa", 0);   // a soma de 1/12 pode pedir um degrau a mais
    CHECK((n == PLR_ENC_PASSOS || n == PLR_ENC_PASSOS + 1) && EM(217, 134, 1056, 594), "assenta na caixa em %d (%d,%d %dx%d)", n, jx, jy, jw, jh); }
  { int p = pedidos; CHECK(player_para_pagina() == 1 && pedidos == p && !janAtiva, "ja na pagina: nem um pedido a mais"); }
  player_restaurar();
  CHECK(aberto && !mini && !miniPagina && janAtiva, "pagina -> tela cheia");
  andar("para a tela cheia", 1);
  CHECK(EM(0, 0, 1920, 1080), "assenta na tela cheia (%d,%d %dx%d)", jx, jy, jw, jh);
  CHECK(player_para_pagina(), "de volta a pagina"); andar("para a caixa", 0);
  CHECK(player_pagina_para_canto() && mini && miniVideo && !miniPagina && !aberto, "pagina -> canto");
  andar("para o canto", 0);
  CHECK(EM(1390, 70, 480, 270), "assenta no canto (%d,%d %dx%d)", jx, jy, jw, jh);
  CHECK(!player_pagina_para_canto(), "no canto, nao ha pagina para deixar");
  CHECK(player_para_pagina(), "canto -> pagina"); andar("do canto para a caixa", 1);
  CHECK(EM(217, 134, 1056, 594), "do canto, assenta na caixa");

  // ANIMACOES REDUZIDAS: um pedido so, direto ao lugar.
  nivel = PA_PARADO; cheia(); player_pagina_caixa(1, 217, 134, 1056, 594);
  { int p = pedidos;
    CHECK(player_para_pagina() && !janAtiva && pedidos == p + 1 && EM(217, 134, 1056, 594), "reduzida: direto a caixa");
    player_restaurar();
    CHECK(aberto && !janAtiva && pedidos == p + 2 && EM(0, 0, 1920, 1080), "reduzida: direto a tela cheia");
    // Nasceu na caixa: o modo de proporcao ainda esta pendente na tela cheia.
    CHECK(player_para_pagina(), "reduzida: pagina de novo"); aspPendente = 1; player_restaurar();
    CHECK(!janAtiva && EM(0, 0, 1920, 1080), "reduzida, modo pendente: tela cheia na hora (%dx%d)", jw, jh);
    aspPendente = 0; CHECK(player_para_pagina() && player_pagina_para_canto() && EM(1390, 70, 480, 270), "reduzida: direto ao canto"); }

  // 21:9 e 4:3 cabem inteiros na caixa, no meio dela.
  nivel = PA_RICO; cheia(); player_pagina_caixa(1, 200, 100, 1600, 900); qw = 2560; qh = 1080;
  player_para_pagina(); andar("21:9", 0);
  CHECK(EM(200, 213, 1600, 675), "21:9 no meio da caixa (%d,%d %dx%d)", jx, jy, jw, jh);
  cheia(); player_pagina_caixa(1, 200, 100, 1600, 900); qw = 640; qh = 480;
  player_para_pagina(); andar("4:3", 0);
  CHECK(EM(400, 100, 1200, 900), "4:3 no meio da caixa (%d,%d %dx%d)", jx, jy, jw, jh);
  qw = 1920; qh = 1080;

  // Canal de TV, sessao guardada, sem video ou caixa sem tamanho: nada muda.
  cheia(); player_pagina_caixa(1, 217, 134, 1056, 594);
  canalSessao = 1; CHECK(!player_para_pagina() && aberto, "canal ao vivo nao vai para a pagina"); canalSessao = 0;
  retido = 1; CHECK(!player_para_pagina() && aberto, "sessao guardada nao vai"); retido = 0;
  comVideo = 0; CHECK(!player_para_pagina() && aberto, "sem video nao vai"); comVideo = 1;
  player_pagina_caixa(1, 0, 0, 0, 0); CHECK(!player_para_pagina() && aberto, "caixa sem tamanho nao arma");

  // O PREVIEW DO GUIA continua como era: anda sempre, mesmo com animacoes reduzidas.
  nivel = PA_PARADO; cheia(); mini = miniGuia = 1; aberto = 0; player_restaurar();
  CHECK(janAtiva && aberto && !miniGuia, "o guia continua crescendo"); andar("guia", 1);
  printf(falhas ? "ltpagina_janela: %d falha(s)\n" : "ltpagina_janela: ok\n", falhas);
  return falhas != 0;
}
