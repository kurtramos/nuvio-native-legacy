// Ver outraver_cartao.sh. Um quadro do teste = o passo e o desenho do cartao, a 60 por segundo.
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "anim.h"
#include "outraver.h"

static int falhas;
#define CHECA(x) do { if (!(x)) { printf("FALHOU linha %d (%s): %s\n", __LINE__, caso, #x); falhas++; } } while (0)
static const char *caso = "";

// --- o que os Ajustes, o texto e o desenho dao ao cartao --------------------------
typedef struct { float x, y, w, h; } GfxRect;
typedef struct { int w, h; } TxtLinha;
typedef enum { TXT_V2_24, TXT_AJ_SUB, TXT_AJ_TIT28, TXT_AJ_TEXTO, TXT_ILHA_SECAO } TxtEstilo;
typedef struct { int fase, eixoY; float delta, velocidade, x, y; } PonteiroRolagem;
enum { PONT_ROL_INICIO, PONT_ROL_MOVER, PONT_ROL_SOLTAR, PONT_ROL_INERCIA, PONT_ROL_FIM, PONT_ROL_CANCELAR };
typedef struct { const char *k, *l; } AjDica;
enum { AJ_OV_ESTAVEL, AJ_OV_NAMER, AJ_N };
static const struct { const char *rotulo; } OPCOES[AJ_N] = { { "original" }, { "prebuild" } };
#define AJ_TX 243, 242, 239, 255
#ifndef NV_MOLA2_SCROLL
#define NV_MOLA2_SCROLL 11.5f
#endif
static Uint32 relogio = 1000;
static Uint64 perf;
Uint32 SDL_GetTicks(void) { return relogio; }
Uint64 SDL_GetPerformanceCounter(void) { return perf; }
Uint64 SDL_GetPerformanceFrequency(void) { return 1000000; }
static int celular, reduzida;            // a interface Movel; "animacoes reduzidas"
static float largura = 1232.0f;          // do texto do cartao
static int ajTelaCheia(void) { return celular; }
static int layout_modo_mobile(void) { return celular; }
static int layout_rolagem_livre(void) { return celular; }
static int layout_desktop_ativo(void) { return 0; }
static float layout_scroll_delta(float v, float d, float lo, float hi) { return fmaxf(lo, fminf(hi, v - d)); }
static int ajustes_animacoes_reduzidas(void) { return reduzida; }
static int ajustes_idioma(void) { return 0; }
static void ajustes_acento(float *r, float *g, float *b) { *r = *g = *b = 1.0f; }
static const char *avisoLongo;
static const char *i18n(const char *s) { return avisoLongo && !strncmp(s, "Baixado e conferido. Remova", 27) ? avisoLongo : s; }
static float gfx_escala(void) { return 1.0f; }
static void gfx_recorte(float x, float y, float w, float h) { (void)x; (void)y; (void)w; (void)h; }
static void gfx_sem_recorte(void) {}
static void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) { (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca; }
static void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) { (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)ca; }
// Cada letra tem 11 px. Medir custa tempo: e o que faz a quebra do texto durar varios quadros.
static int letras(const char *s) { int n = 0; for (; *s; s++) n += (*s & 0xC0) != 0x80; return n; }
static int txt_largura(TxtEstilo e, const char *s) { (void)e; perf += 40; return letras(s) * 11; }
static size_t txt_token_tam(const char *s) { size_t n = 0; while (s[n] && s[n] != ' ') n++; return n; }
static int desenhadas;
static TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { (void)e; (void)s; (void)r; (void)g; (void)b; (void)a; (void)w; return (TxtLinha){ 10, 10 }; }
__attribute__((unused)) static TxtLinha txt_linha_corta_cru(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { return txt_linha_corta(e, s, r, g, b, a, w); }
static TxtLinha txt_linha_cru(TxtEstilo e, const char *s, int r, int g, int b, int a) { (void)e; (void)r; (void)g; (void)b; (void)a; desenhadas++; return (TxtLinha){ letras(s) * 11, 24 }; }
static void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) { (void)l; (void)x; (void)y; (void)a; }
static TxtLinha ajTxt(TxtEstilo e, const char *s) { (void)e; return (TxtLinha){ letras(s) * 11, 24 }; }
static TxtLinha ajTxtC(TxtEstilo e, const char *s, float w) { (void)w; return ajTxt(e, s); }
static int linhasDe(const char *s, float w) { int n = 1, x = 0; while (*s) { size_t k = txt_token_tam(s); char p[200]; int q; snprintf(p, sizeof p, "%.*s", (int)k, s); q = letras(p) * 11; if (x && x + 11 + q > (int)w) { n++; x = 0; } x += (x ? 11 : 0) + q; s += k; while (*s == ' ') s++; } return n; }
static int precisa, cabe;                // linhas que o aviso tem, e as que o desenho deixa sair
static float txt_bloco(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float w, float lh, float a, int max) {
  int n = linhasDe(s, w);
  (void)e; (void)r; (void)g; (void)b; (void)x; (void)y; (void)a;
  return (float)(n < max ? n : max) * lh;
}
static float ajBloco(TxtEstilo e, const char *s, float x, float y, float w, float lh, float a, int max) { precisa = linhasDe(s, w); cabe = max; return txt_bloco(e, s, 0, 0, 0, x, y, w, lh, a, max); }
static void ajVeuModal(void) {}
static void ajCentraModal(GfxRect *m) { m->x = 0; m->w = largura + 88.0f; }
static void ajIlha(GfxRect r, float raio, float a, int modal) { (void)r; (void)raio; (void)a; (void)modal; }
static float ajCabecalhoFolha(GfxRect m, const char *k, const char *t, const char *s, int a, int b) { (void)k; (void)t; (void)s; (void)a; (void)b; return m.y + 160.0f; }
static float ajDicasLinha(const AjDica *d, int n, float x, float y, float a) { (void)d; (void)n; (void)x; (void)a; return y; }
static float ajBotaoLargura(const char *r) { return 56.0f + (float)letras(r) * 11.0f; }
static void ajBotaoLargo(const char *r, float x, float y, float w, int f) { (void)r; (void)x; (void)y; (void)w; (void)f; }
static float ajBotao(const char *r, const char *i, float x, float y, int f, float a) { (void)i; (void)x; (void)y; (void)f; (void)a; return ajBotaoLargura(r); }
static void ponteiro_alvo(float x, float y, float w, float h, void (*f)(int, int), void (*g)(int, int), int a, int b) { (void)x; (void)y; (void)w; (void)h; (void)f; (void)g; (void)a; (void)b; }
static void ponteiro_camada(void) {}
typedef int (*Rolar)(const PonteiroRolagem *);
static Rolar rolar;
static void ponteiro_rolagem(Rolar f) { rolar = f; }
int cwo_data_curta(long long ms, long long agora, int idioma, int maiusc, char *d, size_t n);
int cwo_data_curta(long long ms, long long agora, int idioma, int maiusc, char *d, size_t n) { (void)ms; (void)agora; (void)idioma; (void)maiusc; snprintf(d, n, "3 dez"); return 1; }

// --- o motor (src/outraver.c), de mentira -----------------------------------------
static OvInfo info;
static char texto[60000];
void outraver_info(int i, OvInfo *o) { (void)i; *o = info; }
char *outraver_log(int i) { (void)i; return strdup(texto); }
int outraver_botoes(const OvInfo *o, int b[OV_BOTOES]) { (void)o; b[0] = OVB_ATUALIZAR; b[1] = OVB_ABRIR; return 2; }
void outraver_apertar(int i, int b) { (void)i; (void)b; }
void outraver_cartao(int i) { (void)i; }
void outraver_passo(Uint32 a, int n, int c) { (void)a; (void)n; (void)c; }

#include "ajtoque.inc"
#include "ajustes_ux_outraver.inc"
#include "ajustes_ux_outraver_desenho.inc"
static void uxCancelar(void) {}

// --- ajuda ------------------------------------------------------------------------
static void quadro(void) { relogio += 16; ovPasso(1.0f / 60.0f, relogio); desenhaOutraVersao(); }
static void quadros(int n) { while (n-- > 0) quadro(); }
static void tecla(SDL_Keycode k) { ajToqueLimpar(); ovEvento(k); }   // ajustes_evento: a tecla solta a rolagem livre
static int dedo(int fase, float delta) { PonteiroRolagem e = { fase, 1, delta, 0.0f, largura * 0.5f, 400.0f }; return rolar && rolar(&e); }
static int perto(float a, float b) { return fabsf(a - b) < 1.0f; }
static void escrever(int itens) {
  size_t k = (size_t)snprintf(texto, sizeof texto, "%c10\tNuvio 2.0.9\n", OV_L_VERSAO);
  for (int i = 0; i < itens; i++) k += (size_t)snprintf(texto + k, sizeof texto - k, "%citem numero %d com algumas palavras a mais para passar de uma linha quando o cartao fica estreito\n", OV_L_ITEM, i);
}
static void abrir(const char *nome, int movel, float w) {
  caso = nome; celular = movel; largura = w; reduzida = 0; avisoLongo = NULL; rolar = NULL;
  memset(&info, 0, sizeof info);
  snprintf(info.instalada, sizeof info.instalada, "2.0.8"); snprintf(info.nova, sizeof info.nova, "2.0.9");
  info.acao = OVA_ATUALIZAR; info.lista = OVC_OK; info.logGer = 1;
  escrever(200);
  ovFechar(); ovAbrir(AJ_OV_NAMER); quadros(200);
}

int main(void) {
  int movel;
  float antes, fim;
  for (movel = 0; movel < 2; movel++) {
    abrir(movel ? "setas no celular" : "setas na TV", movel, movel ? 497.0f : 1232.0f);
    CHECA(ovMax > 3000.0f && ovRolar == 0.0f && desenhadas > 5);
    tecla(SDLK_DOWN); quadro(); CHECA(ovRolar > 0.0f && ovRolar < 60.0f);          // anda aos poucos, nao salta
    quadros(90); CHECA(perto(ovRolar, 102.0f));
    tecla(SDLK_DOWN); tecla(SDLK_DOWN); quadros(90); CHECA(perto(ovRolar, 306.0f));  // a roda do mouse sao setas seguidas
    tecla(SDLK_UP); quadros(90); CHECA(perto(ovRolar, 204.0f));
    { int k; for (k = 0; k < 6; k++) tecla(SDLK_UP); quadros(90); CHECA(perto(ovRolar, 0.0f)); }
    { int k; for (k = 0; k < 2000; k++) tecla(SDLK_DOWN); quadros(200); CHECA(perto(ovRolar, ovMax) && ovAlvo <= ovMax); }
    reduzida = 1; tecla(SDLK_UP); quadro(); CHECA(perto(ovRolar, ovMax - 102.0f));   // sem animacao: num quadro so
  }
  abrir("o dedo", 1, 497.0f);
  CHECA(dedo(PONT_ROL_INICIO, 0.0f)); CHECA(dedo(PONT_ROL_MOVER, -200.0f)); quadro(); CHECA(perto(ovRolar, 200.0f));
  CHECA(dedo(PONT_ROL_INERCIA, -50.0f)); quadro(); CHECA(perto(ovRolar, 250.0f)); dedo(PONT_ROL_FIM, 0.0f);
  quadros(60); CHECA(perto(ovRolar, 250.0f));
  ajToqueLimpar(); quadros(60); CHECA(perto(ovRolar, 250.0f) && perto(ovAlvo, 250.0f));   // tocou num botao: o texto fica
  tecla(SDLK_DOWN); quadros(90); CHECA(perto(ovRolar, 352.0f));                     // e a seta segue dali
  { int k; for (k = 0; k < 10; k++) tecla(SDLK_DOWN); quadros(3); antes = ovRolar; }  // o dedo pega o texto que a seta ainda levava
  dedo(PONT_ROL_INICIO, 0.0f); dedo(PONT_ROL_MOVER, -10.0f); quadro(); CHECA(perto(ovRolar, antes + 10.0f)); dedo(PONT_ROL_FIM, 0.0f);
  quadros(90); CHECA(perto(ovRolar, antes + 10.0f));

  for (movel = 0; movel < 2; movel++) {
    int k, pulou = 0;
    abrir(movel ? "girou o celular lendo" : "chegou outro texto lendo", movel, movel ? 497.0f : 1232.0f);
    for (k = 0; k < 30; k++) tecla(SDLK_DOWN);
    quadros(200); antes = ovRolar; CHECA(perto(antes, 3060.0f));
    if (movel) largura = 700.0f; else { escrever(210); info.logGer++; }
    quadro(); CHECA(ovT.p != NULL);                                                 // a quebra leva mais de um quadro
    for (k = 0; k < 300; k++) { if (ovRolar < antes - 1.0f) pulou = 1; if (k == 2) tecla(SDLK_DOWN); quadro(); }
    fim = antes + 102.0f;
    CHECA(!pulou && !ovT.p && perto(ovRolar, fim) && ovMax > fim);
    escrever(8); info.logGer++; quadros(300); CHECA(ovRolar <= ovMax && ovAlvo <= ovMax && ovMax < 3060.0f);   // mais curto: vai so ate o fim dele
  }
  abrir("o aviso inteiro", 1, 497.0f);
  info.estado = OVE_REMOVER;
  avisoLongo = "Um aviso de seis linhas numa tela estreita com o texto grande, como sai em russo, em grego, em bulgaro e em hungaro, que diz o que a pessoa perde ao "
               "remover a versao antiga deste aparelho, e que nao pode acabar no meio da frase sem ninguem notar.";
  quadro(); CHECA(precisa >= 6 && precisa <= cabe);
  ovFechar(); CHECA(!ovT.txt && !ovT.l);
  if (falhas) { printf("outraver_cartao: %d falha(s)\n", falhas); return 1; }
  printf("outraver_cartao ok\n");
  return 0;
}
