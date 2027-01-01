// Ver ltpagina_passagem.sh: player.h, app.h, ui.h e detail.h sao funcoes tiradas do codigo.
#include <math.h>
#include <stdio.h>
#include <string.h>

#define NV_TELA_W 1920.0f
#define NV_TELA_H 1080.0f
#define PLR_PIP_H 270.0f
#define PLR_ENC_PASSOS 12
#define PLR_ENC_MS 38u
#define PLR_ASP_ORIGINAL 0
#define NV_TRAILER_ESPERA_MS 2500u
#define CONTA_MS 8000u
typedef unsigned Uint32;
typedef int Sint32;
typedef struct { float x, y, w, h; } PlrRect;
typedef struct { float x, y, w, h; } GfxRect;
typedef struct { char id[24], titulo[40]; int vivo; } LtItem;
typedef struct { const char *imdb, *tipo; } CatItem;
enum { PA_PARADO = 0, PA_LEVE = 1, PA_RICO = 2 };
enum { SAIR_MINI = 0, SAIR_PERGUNTAR = 1, SAIR_AUDIO = 2, SAIR_PARAR = 3 };
enum { TELA_HOME, TELA_LEGACYTUBE };
enum { LT_VIDEOS, LT_MUSICA };
enum { PZ_VIDEO, PZ_ACOES, PZ_ABAS, PZ_LISTA };
enum { PAB_SEGUIR, PAB_COMENT, PAB_DETALHES, PAB_N };
enum { TRF_AUTO, TRF_APPLE, TRF_IMDB, TRF_YOUTUBE, TRF_TRAILERIO };
enum { MINIASK_LT = 1 };

// --- o player (src/player.c) ---
static int nivel = PA_LEVE, comVideo, canalSessao, retido, aberto, mini, miniVideo, miniGuia, soAudio, miniFocoBtn;
static int visivel, soBarra, saindo, pediuSair, aspecto, aspPendente;
static int miniPagina, pagArmada, pedPagina, janAtiva, terminou;
static float entrada, janT;
static Uint32 janEm, ultimoInput, relogio = 1000;
static PlrRect janDe, janPara, janAgora, miniGuiaCaixa;
static struct { float x, y, w, h; } pagCaixa;
static int jx, jy, jw, jh, fechou, embaixo;
static void video_janela(int x, int y, int w, int h) { jx = x; jy = y; jw = w; jh = h; }
static void video_janela_fonte(int sx, int sy, int sw, int sh, int x, int y, int w, int h) { (void)sx; (void)sy; (void)sw; (void)sh; video_janela(x, y, w, h); }
static int video_largura(void) { return 1920; }
static int video_altura(void) { return 1080; }
static int video_recorte_fonte(void) { return 1; }
static int modoPrecisaRecorte(int m) { (void)m; return 0; }
static PlrRect aspectoRect(int m) { (void)m; return (PlrRect){ 0, 0, 1920, 1080 }; }
static PlrRect aspectoVisivel(int m) { return aspectoRect(m); }
static PlrRect destinoComRecuo(PlrRect r) { return r; }
static float miniEscala(void) { return 1.0f; }
static GfxRect miniIlha(void) { return (GfxRect){ 1380, 60, 500, 400 }; }
static int pa_nivel(void) { return nivel; }
static Uint32 SDL_GetTicks(void) { return relogio; }
static void avisarCascaAberto(int a) { (void)a; }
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
#include "player.h"
static int player_aberto(void) { return aberto; }
static int player_quer_sair(void) { return pediuSair; }
static int player_com_video(void) { return comVideo; }
static int player_mini_ativo(void) { return mini; }
static int player_mini_video_ativo(void) { return mini && miniVideo; }
static int player_mini_pagina_ativo(void) { return mini && miniPagina; }
static int player_so_audio_ativo(void) { return mini && soAudio; }
static void player_so_audio(int s) { soAudio = s; }
static void player_pagina_embaixo(int s) { embaixo = s; }
static int player_pediu_pagina(void) { return pedPagina; }
static char noPlayer[24];   // o video do LegacyTube no player ("" = nenhum)
static void player_fechar_mini(void) { if (!mini) return; mini = miniPagina = miniVideo = janAtiva = comVideo = 0; noPlayer[0] = 0; fechou++; }
static int video_terminou(void) { return terminou; }
static int video_falhou(void) { return 0; }
static void video_buscar(double p) { (void)p; }

// --- o app (src/app.c) ---
static int tela = TELA_LEGACYTUBE, ltModo = LT_VIDEOS, titulo, lista, aoSair = SAIR_MINI, perguntas;
static int detail_aberto(void) { return titulo; }
static int vertudo_aberta(void) { return lista; }
static int ajustes_sair_lt(void) { return aoSair; }
static void miniask_abrir(int s) { (void)s; perguntas++; }
static int legacytubeui_pagina_aberta(void);
static int legacytubeui_pagina_do_atual(int s) { (void)s; return 1; }
static int legacytube_tocando(void) { return noPlayer[0] != 0; }
static int legacytube_video_saindo(void) { return noPlayer[0] != 0; }
static Uint32 ltProvaFimEm;   // o fim do "Experimentar" do LegacyTube (voltarTela)
static int escolhendo;        // a pagina de escolher o visual esta aberta
static int visualtela_aberta(void) { return escolhendo; }
#include "app.h"

// --- a tela do LegacyTube (src/legacytubeui.c) ---
static struct {
  int aberta, zona, acao, aba, foco[PAB_N], nRel;
  LtItem it, rel[24];
  Uint32 contaFim;
  float alvoPag;
} pag;
static int pagDedo, proxCheio, naCaixa, acabouCheio, modo = LT_VIDEOS, menuAberto;
static Uint32 proximaCopia, focoRectEm, rel0RectEm;
static GfxRect focoRect, rel0Rect;
static char abrindoId[24];
static int resolvendo, esperaCat, doCelular, cancelados, pedidos;   // esperaCat: o link chegou, o catalogo do perfil ainda nao
static LtItem noArItem;
static int legacytubeui_pagina_aberta(void) { return pag.aberta; }
static const LtItem *legacytube_item_atual(void) { snprintf(noArItem.id, sizeof noArItem.id, "%s", noPlayer); return &noArItem; }
static int legacytube_resolvendo(void) { return resolvendo; }
static int legacytube_abrindo(void) { return resolvendo || esperaCat; }
static int legacytube_abertura_cancelar(void) { if (doCelular) return 0; cancelados++; resolvendo = esperaCat = 0; return 1; }
static void legacytube_tocar_de(int m, const LtItem *it, int ini) { (void)m; (void)it; (void)ini; if (resolvendo) return; resolvendo = 1; esperaCat = 0; pedidos++; }
static void legacytube_autoplay_marcar(const char *id) { (void)id; }
static void ltcom_video(const char *id) { (void)id; }
static int movel(void) { return 1; }
static int toqueLivre(void) { return !menuAberto; }
static void irAbaPagina(int a) { pag.aba = a; }
static void focarItem(int i) { pag.foco[pag.aba] = i; }
static void trocarVideoDaPagina(const LtItem *it) { pag.it = *it; pag.contaFim = 0; }
static void abrirPagina(const LtItem *it) { pag.aberta = 1; pag.it = *it; pag.contaFim = 0; pag.zona = PZ_VIDEO; }
static int tocandoNaPagina(void) { return pag.aberta && player_mini_pagina_ativo() && legacytube_tocando(); }
static void armarCaixa(int sim) { player_pagina_caixa(sim, 96, 120, 1120, 630); }
#include "ui.h"

// --- o trailer de um titulo (src/detail.c) ---
static int trailerTentado, trailerEtapa, trailerAberto, trailerAuto = 1, idx, trailerNoCanto;
static Uint32 trailerDesde, trailerPrazo;
static CatItem filme = { "tt1", "movie" };
static int trailer_aberto(void) { return trailerAberto; }
static int ajustes_trailer_auto(void) { return trailerAuto; }
static int ajustes_trailer_som(void) { return 1; }
static int fonteDoTrailer = TRF_AUTO, temTrailerio, temUrl = 1;
static int trailerfonte_ajuste(void) { return fonteDoTrailer; }
static const CatItem *cat_item(int i) { (void)i; return &filme; }
static int trailerio_id(const char *id, const char *tipo) { (void)id; (void)tipo; return temTrailerio; }
static int trailer_suportado(void) { return 1; }
// 2.1: o tipo do fluxo do YouTube e a busca local do cartao (aqui desligada).
enum { TRYT_TIPO_DESCONHECIDO, TRYT_TIPO_DASH, TRYT_TIPO_HLS, TRYT_TIPO_MP4 };
static int trailerCartaoPend = -1;
static int trailerfonte_yt_local(void) { return 0; }
static int trailer_abrir_yt_local(int k, GfxRect r, int som) { (void)k; (void)r; (void)som; return 0; }
static int trailer_sem_fonte(void) { return 0; }
static int extras_n_trailers(void) { return 0; }
static const char *extras_trailer_yt(int k) { (void)k; return ""; }
static void trailerCheioFonte(int f, int k) { (void)f; (void)k; }
static void video_definir_cabecalhos(const char *c) { (void)c; }
static void video_definir_dv(int d) { (void)d; }
static void video_definir_mp4(int d) { (void)d; }
static const char *trailerFonte(int k, int *q, int cheia, int *tipo, int *espera) { (void)k; (void)cheia; (void)tipo; (void)espera; *q = 0; return temUrl ? "http://x" : NULL; }
static void trailer_abrir(const char *u, GfxRect r, int som, int cheia) { (void)u; (void)r; (void)som; (void)cheia; trailerNoCanto += mini; trailerAberto = 1; }
static int trailer_abrir_trailerio(const char *id, const char *tipo, GfxRect r, int som, int a) { (void)id; (void)tipo; (void)a; trailer_abrir("t", r, som, 1); return 1; }
static int foraDoApp;
static void extras_trailer_abrir(int k) { (void)k; foraDoApp++; }
#include "detail.h"

static int falhas;
#define CHECK(c, ...) do { if (!(c)) { printf("FALHA: " __VA_ARGS__); printf("\n"); falhas++; } } while (0)

// Um quadro do app: as passagens, depois a tela do LegacyTube (como em app_atualizar).
static int idas, voltas;   // da pagina para o canto e do canto para a pagina
static void quadros(int n) {
  while (n--) {
    int antes = mini && miniPagina;
    relogio += 16;
    ltPaginaPasso();
    if (antes && mini && !miniPagina) idas++;
    antes = mini && miniPagina;
    if (tela == TELA_LEGACYTUBE) {
      legacytubeui_coberta(ltCoberta());
      seguirVideo(relogio);
      contagem(relogio);
    }
    if (!antes && mini && miniPagina) voltas++;
    if (janAtiva) janelaPasso(relogio);
  }
}
static void abrirVideo(const char *id) {   // o video resolvido abre (player_abrir)
  resolvendo = 0; snprintf(noPlayer, sizeof noPlayer, "%s", id);
  comVideo = 1; terminou = 0; pediuSair = 0;
  if (pagArmada) { mini = miniPagina = miniVideo = 1; aberto = 0; } else { mini = miniPagina = miniVideo = 0; aberto = 1; }
  abrindoId[0] = 0;
}
static void comecar(void) {
  memset(&pag, 0, sizeof pag);
  tela = TELA_LEGACYTUBE; titulo = lista = 0; aoSair = SAIR_MINI;
  mini = miniPagina = miniVideo = soAudio = aberto = comVideo = janAtiva = terminou = pediuSair = pagArmada = 0;
  noPlayer[0] = abrindoId[0] = 0; resolvendo = esperaCat = doCelular = cancelados = pedidos = fechou = idas = voltas = perguntas = 0;
  trailerTentado = trailerAberto = foraDoApp = trailerNoCanto = 0; proxCheio = 0; menuAberto = 0;
  pag.aberta = 1; snprintf(pag.it.id, sizeof pag.it.id, "A");
  pag.nRel = 4;
  for (int i = 0; i < 4; i++) snprintf(pag.rel[i].id, sizeof pag.rel[i].id, "R%d", i);
  quadros(2); abrirVideo("A"); quadros(4);
  CHECK(mini && miniPagina && !aberto && idas == 0, "o video comeca na caixa");
}
static LtItem item(const char *id) { LtItem i; memset(&i, 0, sizeof i); snprintf(i.id, sizeof i.id, "%s", id); return i; }

int main(void) {
  // 1. Um titulo (ou uma lista) por cima: o video vai UMA vez para o canto e volta UMA vez.
  for (int qual = 0; qual < 2; qual++) {
    int *quem = qual ? &lista : &titulo;
    comecar(); *quem = 1; quadros(200);
    CHECK(mini && !miniPagina && idas == 1 && voltas == 0, "%s por cima: no canto, uma vez so (%d idas, %d voltas)", qual ? "lista" : "titulo", idas, voltas);
    CHECK(!pagArmada, "coberta: a pagina nao arma a caixa");
    CHECK(jw < 600, "o quadro esta no tamanho do canto (%d)", jw);
    *quem = 0; quadros(200);
    CHECK(mini && miniPagina && idas == 1 && voltas == 1, "fechou: de volta na pagina, uma vez so (%d idas, %d voltas)", idas, voltas);
    CHECK(jw == 1120 && jh == 630, "e no tamanho da caixa (%dx%d)", jw, jh);
  }
  // O que a pessoa escolheu em "Ao sair de um video" vale aqui tambem.
  comecar(); aoSair = SAIR_PARAR; titulo = 1; quadros(50);
  CHECK(!mini && fechou == 1, "Parar: o video fecha (%d)", fechou);
  comecar(); aoSair = SAIR_AUDIO; titulo = 1; quadros(50);
  CHECK(mini && soAudio && !miniPagina, "So audio: o canto so com som");
  titulo = 0; quadros(50);
  CHECK(mini && soAudio && !miniPagina, "So audio: fechar o titulo nao traz a imagem de volta");
  // BAIXO na tela cheia so leva a uma pagina que se ve.
  comecar(); player_restaurar(); quadros(3);
  CHECK(aberto && embaixo, "tela cheia: BAIXO vai para a pagina");
  titulo = 1; quadros(3);
  CHECK(!embaixo, "coberta: BAIXO nao leva a uma pagina que ninguem ve");
  // VOLTAR na tela cheia, por cima de um titulo: a pagina coberta nao recebe o video.
  pediuSair = 1; quadros(1);
  CHECK(!(mini && miniPagina), "coberta: VOLTAR nao leva o video a pagina");

  // 2. O video acabou no canto, com a pagina coberta: a contagem espera por ela.
  comecar(); titulo = 1; quadros(5);
  player_fechar_mini(); pag.contaFim = relogio + CONTA_MS;
  quadros(2000);
  CHECK(pedidos == 0 && pag.contaFim, "coberta: o proximo nao toca escondido (%d pedidos)", pedidos);
  titulo = 0; quadros(30);
  CHECK(pedidos == 0 && pag.contaFim > relogio + 7000u, "de volta: a contagem comeca de novo");
  quadros(600);
  CHECK(pedidos == 1 && !strcmp(abrindoId, "R0"), "e o proximo toca (%d pedidos, %s)", pedidos, abrindoId);

  // 3. O dedo durante a contagem: vale o que ele tocou.
  comecar(); player_fechar_mini(); pag.contaFim = relogio + CONTA_MS;
  toquePagina(PZ_LISTA, 4);
  CHECK(!pag.contaFim && pag.zona == PZ_LISTA && pag.foco[PAB_SEGUIR] == 4, "o toque na 4a linha: foco nela e contagem cancelada");
  pag.contaFim = relogio + CONTA_MS; toquePagina(PZ_ACOES, 2);
  CHECK(!pag.contaFim && pag.zona == PZ_ACOES && pag.acao == 2, "o toque num botao: idem");
  menuAberto = 1; pag.contaFim = relogio + CONTA_MS; toquePagina(PZ_ACOES, 0);
  CHECK(pag.contaFim && pag.acao == 2, "com o menu aberto o toque e do menu");

  // 4. Desistir de um video que ainda esta abrindo.
  { LtItem b = item("B"), c = item("C");
    comecar(); tocarItem(&b, 0);
    CHECK(pedidos == 1 && !strcmp(abrindoId, "B") && !strcmp(pag.it.id, "A"), "escolheu B: A segue na caixa");
    tocarItem(&b, 0);
    CHECK(pedidos == 1 && !cancelados, "B de novo: ja esta abrindo");
    tocarItem(&c, 0);
    CHECK(pedidos == 2 && cancelados == 1 && !strcmp(abrindoId, "C"), "C no meio: vale o ultimo (%d pedidos, %d cancelados)", pedidos, cancelados);
    fecharPagina();
    CHECK(cancelados == 2 && !resolvendo && !abrindoId[0] && !pag.aberta, "VOLTAR: o que abria nao abre mais");
    quadros(20);
    CHECK(mini && !miniPagina && idas == 1, "e o que tocava segue no canto");
    comecar(); fecharPagina();
    CHECK(cancelados == 0, "sem nada abrindo, VOLTAR nao cancela pedido nenhum (uma troca de qualidade, por exemplo)");
    comecar(); resolvendo = 1; doCelular = 1; tocarItem(&c, 0);
    CHECK(pedidos == 0 && !abrindoId[0], "um video enviado do celular fica");
    // O link de B ja chegou e espera o catalogo do perfil (ate 45 s): ainda da para desistir dele.
    comecar(); tocarItem(&b, 0); resolvendo = 0; esperaCat = 1; quadros(30);
    CHECK(!strcmp(abrindoId, "B"), "na espera do catalogo, B ainda esta abrindo (\"%s\")", abrindoId);
    tocarItem(&b, 0);
    CHECK(pedidos == 1 && esperaCat, "B de novo na espera: ja vai abrir (%d pedidos)", pedidos);
    fecharPagina();
    CHECK(cancelados == 1 && !esperaCat && !abrindoId[0], "VOLTAR na espera: B nao abre por cima da lista (%d)", cancelados);
    comecar(); tocarItem(&b, 0); resolvendo = 0; esperaCat = 1; quadros(5); tocarItem(&c, 0);
    CHECK(pedidos == 2 && cancelados == 1 && !strcmp(abrindoId, "C"), "C na espera de B: vale o ultimo (%d pedidos)", pedidos);
    comecar(); esperaCat = doCelular = 1; tocarItem(&c, 0);
    CHECK(pedidos == 1 && !strcmp(abrindoId, "C"), "o do celular na espera: o escolhido na TV passa na frente"); }

  // 5. O trailer de um titulo e o video do canto usam o mesmo player.
  comecar(); titulo = 1; quadros(20); trailerDesde = relogio; relogio += 5000;
  CHECK(!trailerSozinho(relogio, 1), "com video no canto o trailer nao comeca sozinho");
  player_fechar_mini();
  CHECK(trailerSozinho(relogio, 1), "canto fechado: o trailer comeca");
  CHECK(!trailerSozinho(relogio, 0), "fora do topo, nao");
  for (int t = 0; t < 3; t++) {
    comecar(); titulo = 1; quadros(20); fechou = 0;
    temTrailerio = t == 1; temUrl = t != 2;
    tocarTrailerCheio(0);
    if (t < 2) CHECK(fechou == 1 && trailerAberto && !trailerNoCanto, "Assistir trailer (%d): o canto fecha antes (%d)", t, fechou);
    else CHECK(!fechou && foraDoApp == 1 && mini, "trailer que abre fora do app: o canto fica");
  }

  // 6. O fim do "Experimentar" do LegacyTube: o video acaba com ele, e so esse video.
  comecar(); relogio &= ~1u; tela = TELA_HOME; ltProvaFimEm = relogio | 1u; ltPaginaPasso();
  CHECK(ltProvaFimEm && mini, "no mesmo milissegundo a marca nao se perde");
  escolhendo = 1; quadros(2);
  CHECK(!mini && fechou == 1 && !ltProvaFimEm, "a pagina de escolher voltou: o video fecha (%d)", fechou);
  escolhendo = 0; tela = TELA_LEGACYTUBE; quadros(1); abrirVideo("B"); quadros(2);
  escolhendo = 1; tela = TELA_HOME; quadros(200);
  CHECK(mini && fechou == 1, "sem o fim de um experimentar, o canto fica (%d)", fechou);
  escolhendo = 0; comecar(); tela = TELA_HOME; ltProvaFimEm = relogio | 1u; quadros(120);
  CHECK(mini && !fechou && !ltProvaFimEm, "a marca vence sozinha: o canto fica (%d)", fechou);

  if (falhas) { printf("%d falha(s)\n", falhas); return 1; }
  printf("ltpagina_passagem: ok\n");
  return 0;
}
