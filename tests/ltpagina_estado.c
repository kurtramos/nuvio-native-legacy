// Ver ltpagina_estado.sh: partes.h = funcoes tiradas do src/player.c. O video e de mentira, com as
// regras do NvPlayer.kt:
//  - pausar chega ao video uns quadros depois do pedido e avisa "pausado";
//  - carregar sozinho nao muda video_tocando(); so quando a imagem corre ele avisa "tocando";
//  - Home (onPause) pausa sem passar pelo app.
#include <math.h>
#include <stdio.h>
#include <string.h>

#define NV_ANDROID 1
#define NV_TELA_W 1920.0f
#define NV_TELA_H 1080.0f
#define PLR_PIP_H 270.0f
#define PLR_ENC_PASSOS 12
#define PLR_ENC_MS 38u
#define PLR_ASP_ORIGINAL 0
#define SEEKENCAIXE_LEAD_S 0.5
#define SEEKENCAIXE_LEAD_ANDROID_S 0.2
typedef unsigned Uint32;
typedef struct { float x, y, w, h; } PlrRect;
typedef struct { float x, y, w, h; } GfxRect;
enum { PA_PARADO = 0, PA_LEVE = 1, PA_RICO = 2 };

static int nivel = PA_RICO, comVideo = 1, canalSessao, retido, aberto, mini, miniVideo, miniGuia, soAudio, miniFocoBtn;
static int visivel, soBarra, saindo, pediuSair, aspecto, aspPendente;
static int miniPagina, pagArmada, pedPagina, janAtiva, qw = 1920, qh = 1080;
static float entrada, janT;
static Uint32 janEm, ultimoInput, relogio = 1000;
static PlrRect janDe, janPara, janAgora, miniGuiaCaixa = { 1040, 108, 800, 450 };
static struct { float x, y, w, h; } pagCaixa;
static int tocando = 1, pausaPessoa, retomandoSalto;
static int scrubbing, scrubPassos, scrubTocava, scrubToque, scrubSoFrente, capFoco, seekExato;
static float scrubUltSalto, scrubPicoVel, scrubMaiorSalto, posSeg, duracaoSeg = 600.0f;
static double scrubInicio, centroCue;
static Uint32 scrubUltimo;
static struct { int contadas; } gesto;
static int seekParScrub, creditosAuto;

// --- o video de mentira ---
#define ATRASO_MS 60u                // do pedido ate o video obedecer (o fio principal do Android)
static int querTocar = 1, corre = 1, avisou = 1, pedido = -1, caiu, pausas;
static double vpos = 100.0, busca = -1.0;
static Uint32 carregaAte, pedidoEm;
static void video_janela(int x, int y, int w, int h) { (void)x; (void)y; (void)w; (void)h; }
static void video_janela_fonte(int a, int b, int c, int d, int e, int f, int g, int h) { (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; (void)g; (void)h; }
static void video_pausar(int p) { pedido = p; pedidoEm = relogio; pausas += p; }
static void buscarUsuario(double s) { busca = s; }
static double video_pos(void) { return vpos; }
static int video_tocando(void) { return avisou; }
static int video_ativo(void) { return 1; }
static int prontoV = 1;
static int video_pronto(void) { return prontoV; }
static unsigned video_bufferando_ms(void) { return relogio < carregaAte && querTocar ? 100u : 0u; }
static int video_reconectando(void) { return caiu; }
static void umQuadroDoVideo(void) {
  int antes = corre;
  if (busca >= 0) { vpos = busca; busca = -1; carregaAte = relogio + 800u; }   // 0,8 s de rede depois da busca
  if (pedido >= 0 && relogio - pedidoEm >= ATRASO_MS) { querTocar = !pedido; if (!querTocar) avisou = 0; pedido = -1; }
  corre = querTocar && !caiu && relogio >= carregaAte;
  if (corre && !antes) avisou = 1;
  if (corre) vpos += 0.016;
}
static void home(void) { querTocar = corre = avisou = 0; pedido = -1; }   // onPause: o sistema pausa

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
static void avisarCascaAberto(int a) { (void)a; }
static void tex_pressao_reproducao(int a) { (void)a; }
static void pausao_fechar(void) {}
static void episodios_fechar(void) {}
static void posplay_fechar(void) {}
static void posplay_busca_usuario(void) {}
static void seekgesto_zerar(void *g) { (void)g; }
static int seekParAtual(void) { return 0; }
static int seekpasso_exato(int a) { (void)a; return 1; }
static int ajustes_seek_passo(void) { return 1; }
static void recuarAutomatico(double a, double b) { (void)a; (void)b; }
static void seekr_ocioso(void) {}
static int saltoOutraParte(double s) { (void)s; return 0; }
static int scrubParado(double s) { return fabs(s - scrubInicio) < 0.01; }
static int scrubIntro(double s) { (void)s; return 1; }
static double encaixarBusca(double a, double b, double c) { (void)b; (void)c; return a; }
static double pisoScrub(void) { return 0; }
static double cartaoDe(double a) { return a; }
static float anim_clamp(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
static void creditosauto_buscar(int *c, double s) { (void)c; (void)s; }
static int ehCanal(void) { return 0; }
static int avPodePausar(void) { return 1; }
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
static int recuperacaoSemVideo(void) { return 0; }   // nenhuma troca de fonte no meio
static int playerAnimReduzida(void) { return nivel == PA_PARADO; }
#define TSR_PAUSA_MAX_S 1
static int avTsUsado;
static void avSinalizarSemUsb(void) {}
static int avTsLocal(void) { return 0; }
static double avAtrasoS(Uint32 a) { (void)a; return 0; }
static int avTsAbrir(double a) { (void)a; return 0; }
static void avRecuperarSemUsb(int a) { (void)a; }
static void proxyts_timeshift_segurar(int s) { (void)s; }
static int juntos_ao_alternar(int t) { (void)t; return 0; }
static int juntos_ao_buscar(double s) { (void)s; return 0; }
static void legTempBusca(double a, double b) { (void)a; (void)b; }
static float posVis, posVisV; static int posVisSolto; static unsigned fonteAcaoGeracao;
static struct { int direct, shown, stale; unsigned generation; Uint32 when; double cursor, pts; } seekPreviewAudit;
static const char *miniatura_provedor(void) { return ""; }
static int miniatura_direto(void) { return 0; }
static int seekr_provedor_e(const char *p) { (void)p; return 0; }
static double seekpreview_confirmar(void *a, double c, double d, unsigned g, Uint32 t) { (void)a; (void)d; (void)g; (void)t; return c; }
static void novoSaltoPrevia(void) {}   // the "no thumbnails" notice of a jump
static float telaMenorK(void) { return 1.0f; }   // o Tamanho da interface tem teste proprio
// O ponto pela legenda (ponto da fala) fica de fora: nenhum pedido em espera.
static int pfSegurando, pfDevido, pfDevolver;
static void pfCancelar(void) {}
static void pfDesfeita(void) {}
static double pfIntervir(void) { return -1.0; }
static void pfContinuar(void) {}
#include "partes.h"

static int falhas;
#define CHECK(c, ...) do { if (!(c)) { printf("FALHA (linha %d): ", __LINE__); printf(__VA_ARGS__); printf("\n"); falhas++; } } while (0)

// Um quadro do app: o que vale fora da tela cheia, e com ela aberta o fim do avanco e o estado.
static int trocas;   // quantas vezes o botao mudou
static void quadro(void) {
  int antes = tocando;
  foraDaTelaCheia(relogio);
  if (aberto) {
    if (scrubbing && relogio - scrubUltimo > 1000u) terminarSalto();
    tocando = video_tocando();
    if (tocando && !scrubbing) retomandoSalto = 0;
  }
  trocas += tocando != antes;
}
static void andar(Uint32 ms) { Uint32 ate = relogio + ms; while (relogio < ate) { relogio += 16; umQuadroDoVideo(); quadro(); } }
static void comecar(int cheia) {
  mini = miniVideo = miniPagina = !cheia; aberto = cheia; janAtiva = 0; soAudio = 0;
  scrubbing = 0; tocando = 1; retomandoSalto = pausaPessoa = 0; caiu = 0; pausas = 0;
  querTocar = corre = avisou = 1; pedido = -1; busca = -1; carregaAte = 0; vpos = 100.0; posSeg = 100.0f;
  player_pagina_caixa(1, 217, 134, 1056, 594);
  andar(500);
}
static void direita(void) { if (!scrubbing) iniciarSalto(0); posSeg += 30.0f; scrubUltimo = relogio; }
// O botao diz a verdade: "Pausar" com a imagem andando, "Continuar" com ela parada.
#define CERTO(oque) CHECK(player_tocando_agora() == corre && player_pausado() == !corre, "%s: o botao diz %s e o video esta %s", oque, \
                          player_tocando_agora() ? "Pausar" : "Continuar", corre ? "tocando" : "parado")

int main(void) {
  // 1. Home e volta, com o video na pagina e no canto: parado, e um toque continua.
  for (int canto = 0; canto < 2; canto++) {
    comecar(0);
    if (canto) { player_pagina_para_canto(); andar(800); CHECK(mini && !miniPagina, "o video devia estar no canto"); }
    home(); andar(1000);
    CERTO(canto ? "no canto, de volta do Home" : "na pagina, de volta do Home");
    CHECK(player_pausado() && !pausaPessoa, "a pausa do sistema nao e da pessoa");
    player_mini_alternar_pausa(); andar(1000);
    CHECK(corre, "o primeiro toque devia continuar o video"); CERTO("depois do toque");
  }
  // 2. Um toque: o botao muda uma vez so, sem piscar enquanto o video obedece.
  comecar(0); trocas = 0;
  player_mini_alternar_pausa(); trocas++; andar(1500);
  CHECK(!corre && trocas == 1, "pausar: o botao mudou %d vezes", trocas); CERTO("pausado na pagina");
  trocas = 0; player_mini_alternar_pausa(); trocas++; andar(1500);
  CHECK(corre && trocas == 1, "continuar: o botao mudou %d vezes", trocas); CERTO("de novo na pagina");
  // 3. Carregando ou reconectando na pagina: ninguem pausou, o botao fica.
  comecar(0); trocas = 0; carregaAte = relogio + 3000u; andar(2500);
  CHECK(!corre && player_tocando_agora() && !trocas, "carregar na pagina nao e pausa");
  andar(1500); CERTO("depois de carregar");
  comecar(0); trocas = 0; caiu = 1; avisou = 0; andar(4000);
  CHECK(player_tocando_agora() && !trocas, "a rede caiu: nao e pausa");
  caiu = 0; andar(1000); CERTO("a rede voltou");
  // 4. Avanco na tela cheia e, em menos de 1 s, a pagina (BAIXO, BAIXO) ou o canto: o ponto vale e o video anda.
  for (int canto = 0; canto < 2; canto++) {
    comecar(1); direita(); andar(400);
    CHECK(scrubbing && !corre, "ainda escolhendo o ponto");
    CHECK(canto ? player_minimizar_video() : player_para_pagina(), "o video devia sair da tela cheia");
    CHECK(!scrubbing && player_tocando_agora(), "na chegada: escolhendo %d, botao %d", scrubbing, player_tocando_agora());
    andar(3000);
    CHECK(corre && vpos > 129.5 && vpos < 134.0, "%s: %s em %.1f s, o ponto era 130", canto ? "canto" : "pagina", corre ? "tocando" : "PARADO", vpos);
    CERTO(canto ? "avanco, no canto" : "avanco, na pagina");
  }
  // 5. O avanco ja valeu e o video ainda carrega quando a pessoa volta para a pagina.
  comecar(1); direita(); andar(1300);
  CHECK(!scrubbing && !corre && retomandoSalto, "a busca devia estar carregando");
  player_para_pagina(); trocas = 0; andar(16);
  CHECK(player_tocando_agora(), "carregando depois do avanco: o botao diz Continuar");
  andar(3000); CHECK(corre && !trocas, "o botao mudou %d vezes", trocas); CERTO("carregou na pagina");
  CHECK(!retomandoSalto, "o avanco acabou");
  // 6. Pausado pela pessoa, avanca e vai para a pagina: continua pausado, no ponto novo.
  comecar(1); alternarTocando(); andar(500); direita(); andar(300);
  player_para_pagina(); andar(2500);
  CHECK(!corre && player_pausado() && fabs(vpos - 130.0) < 0.5, "pausado: %s em %.1f s", corre ? "TOCANDO" : "parado", vpos);
  // 7. Da pagina para a tela cheia e de volta, sem avanco: nada muda.
  comecar(0); pausas = 0; player_restaurar(); andar(1000); player_para_pagina(); andar(1000);
  CHECK(corre && !pausas, "ir e voltar pausou o video"); CERTO("ir e voltar");
  // 8. Um video novo na pagina, e a TV troca de frequencia: o primeiro quadro espera 5 s. Ninguem pausou.
  comecar(0); prontoV = 0; querTocar = corre = avisou = 0; trocas = 0; andar(700);
  prontoV = 1; andar(5000);
  CHECK(player_tocando_agora() && !trocas, "a TV troca de frequencia: o botao mudou %d vez(es)", trocas);
  querTocar = 1; andar(1000); CHECK(corre && !trocas, "comecou: o botao mudou %d vez(es)", trocas); CERTO("comecou");
  //    Depois que ele andou, Home aparece no botao como antes; e parado antes de andar, acaba aparecendo.
  home(); andar(1000); CHECK(player_pausado(), "Home depois de comecar: o botao diz Pausar");
  comecar(0); prontoV = 0; querTocar = corre = avisou = 0; andar(300); prontoV = 1; andar(7000);
  CHECK(player_pausado(), "parado ha 7 s: o botao diz Pausar");

  if (falhas) { printf("ltpagina_estado: %d falha(s)\n", falhas); return 1; }
  puts("ltpagina_estado: ok");
  return 0;
}
