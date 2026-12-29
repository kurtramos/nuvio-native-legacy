// See ltfaixa.sh: faixa.h is the state, the lists and the keys taken from src/ltfaixa_ui.inc.
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

typedef unsigned Uint32;
typedef int Sint32;
typedef int SDL_Keycode;
enum { SDL_KEYDOWN = 1, SDL_KEYUP };
enum { SDLK_UP = 1, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT, SDLK_RETURN, SDLK_KP_ENTER, SDLK_AC_BACK, SDLK_ESCAPE, SDLK_BACKSPACE,
       SDLK_MENU, SDLK_APPLICATION, SDLK_F10, SDLK_SPACE };
typedef struct { int type; struct { int repeat; struct { int sym; } keysym; } key; } SDL_Event;
typedef struct { float x, y, w, h; } GfxRect;
typedef struct { char id[24], titulo[40]; int vivo; long duracao; long long quando; } LtItem;
typedef struct { int estado, n, mais, desligados, carregando; long long total; } LtcEstado;
typedef struct { char rid[8]; } LtpComent;
typedef struct { unsigned chave; int n, est; LtItem v[24]; long dur[24]; } CanLista;
#define CAN_ITENS 24
#define CAN_OV_MS 6500u
#define LTCOM_MAX 100
enum { LTCOM_NADA, LTCOM_LENDO, LTCOM_PRONTO, LTCOM_ERRO = -1 };
enum { LT_PARADO, LT_CARREGANDO, LT_PRONTO, LT_ERRO };
enum { LT_SLOT_RELAC = 5 };
enum { LTM_AB_QUALIDADE = 0, LTM_AB_LEGENDAS = 2, LTM_AB_VELOCIDADE = 3 };

static Uint32 relogio = 1000;
static Uint32 SDL_GetTicks(void) { return relogio; }
static Uint32 idadeMs(Uint32 a, Uint32 de) { Sint32 d = (Sint32)(a - de); return d > 0 ? (Uint32)d : 0u; }
static float aproxima(float de, float para, float dt) { (void)de; (void)dt; return para; }
static struct { LtItem it; int sel, idx, doInicio, quer, espera, falhas; Uint32 querEm, pediuEm, trocaEm, ovAte; long long ini; } can;
static int canVista, coberta, menuAberto, modo, proximaCopia, contaModal;
static unsigned char comAberto[LTCOM_MAX];
static LtItem atual;
static int cheio, celular, emPe, toca = 1, menuLt, menuEm = -1, nMenu, nRel = 5, pausas, ants, proxs, pagina, tocou, buscas, liga, gostou, depois, pediuMais;
static double pos = 100.0, buscou = -1.0;
static CanLista lista;
static LtcEstado com = { LTCOM_PRONTO, 6, 1, 0, 0, 214 };
static LtpComent umCom = { "r" };
static int respostas;
static int canNaTela(void) { return canVista != 0; }
static int player_aberto(void) { return cheio; }
static int movel(void) { return celular; }
static int retrato(void) { return celular && emPe; }
static const LtItem *legacytube_item_atual(void) { return &atual; }
static int legacytube_tocando(void) { return toca; }
static void legacytube_relacionados_garantir(const char *id) { (void)id; }
static int legacytube_estado_slot(int s) { (void)s; return LT_CARREGANDO; }
static void ltcom_video(const char *id) { (void)id; }
static void ltcom_estado(LtcEstado *e) { *e = com; }
static void ltcom_mais(void) { pediuMais++; }
static const LtpComent *ltcom_item(int i) { (void)i; return &umCom; }
static int ltcom_respostas_aberta(int i) { (void)i; return respostas; }
static void ltcom_respostas_alternar(int i) { (void)i; respostas = !respostas; }
static CanLista *canLista(int ch, Uint32 a) { (void)ch; (void)a; return &lista; }
static int legacytubeui_a_seguir(LtItem *o, int max) {
  for (int i = 0; i < nRel && i < max; i++) { memset(&o[i], 0, sizeof o[i]); snprintf(o[i].id, sizeof o[i].id, "rel%d", i); }
  return nRel;
}
static char tocado[24];
static int legacytubeui_tocar_item(const LtItem *it) { tocou++; snprintf(tocado, sizeof tocado, "%s", it->id); return 1; }
static int faixaSegura(void);
static void canMostrar(void) { if (!faixaSegura()) can.ovAte = 1; }
static void canMenu(void) { nMenu++; menuAberto = 1; }
static void canAnterior(void) { ants++; }
static void canProximo(int s) { (void)s; proxs++; }
static void canPausar(void) { pausas++; }
static long canDurAtual(void) { return 2000; }
static int noAr(const LtItem *it) { return toca && !strcmp(it->id, atual.id); }
static int player_pausado(void) { return 0; }
static int player_tocando_agora(void) { return 1; }
static int player_mini_pagina_ativo(void) { return !cheio; }
static void player_alternar_pausa(void) { pausas++; }
static void player_pedir_pagina(void) { pagina++; }
static int video_pronto(void) { return 1; }
static double video_duracao(void) { return 2000.0; }
static double video_pos(void) { return pos; }
static void video_buscar(double t) { buscas++; buscou = t; pos = t; }
static int ltmenu_aberto(void) { return menuLt; }
static void ltmenu_abrir_em(int a) { menuEm = a; }
static int ytconta_ligada(void) { return liga; }
static int ytconta_gostei(const char *id) { (void)id; return gostou; }
static void ytconta_gostar(const LtItem *it, int s) { (void)it; gostou = s; }
static void *legacytube_bib(void) { return NULL; }
static void ltbib_depois_alternar(void *b, int m, const LtItem *it, long long t) { (void)b; (void)m; (void)it; (void)t; depois++; }
static void legacytube_bib_gravar(void) {}
static void pausao_activity(void) {}
#include "faixa.h"

static int ruim;
#define V(c) do { if (!(c)) { printf("FAILED line %d: %s\n", __LINE__, #c); ruim = 1; } } while (0)
static int tecla(int k, int rep) {
  SDL_Event e = { SDL_KEYDOWN, { rep, { k } } };
  relogio += 50;
  return player_aberto() ? legacytubeui_faixa_evento(&e) : faixaTecla(&e) || ctlTecla(&e);
}
static void quadro(Uint32 ms) { relogio += ms; faixaPasso(0.016f, relogio); if (canNaTela()) ctlPasso(0.016f, relogio); }
static void zera(void) {
  legacytubeui_faixa_fechar(); ctlSair(); ct.a = 0; fx.id[0] = 0;
  menuAberto = menuLt = tocou = pausas = ants = proxs = pagina = buscas = nMenu = 0; toca = 1; can.ovAte = 0; can.quer = 0;
}

int main(void) {
  snprintf(atual.id, sizeof atual.id, "now");
  lista.est = LT_PRONTO; lista.n = 4;
  for (int i = 0; i < 4; i++) snprintf(lista.v[i].id, sizeof lista.v[i].id, i == 1 ? "now" : "can%d", i);

  // The full-screen player (V1, V2).
  cheio = 1;
  V(!tecla(SDLK_LEFT, 0));                         // closed: every key is the player's
  V(legacytubeui_faixa_abrir() && fx.est == FX_VISTA && fx.n == 5);
  V(tecla(SDLK_DOWN, 1) && fx.est == FX_VISTA);    // Down held does not walk into it
  V(!tecla(SDLK_LEFT, 0) && !fx.est);              // Left seeks, as always
  legacytubeui_faixa_abrir(); quadro(3000); V(fx.est == FX_VISTA); quadro(4000); V(!fx.est);   // alone, it goes away
  legacytubeui_faixa_abrir(); tecla(SDLK_DOWN, 0); V(fx.est == FX_FILEIRA);
  quadro(10000); V(fx.est == FX_FILEIRA);
  tecla(SDLK_LEFT, 0); V(fx.foco == 0);
  tecla(SDLK_RIGHT, 0); tecla(SDLK_RIGHT, 0); V(fx.foco == 2);
  V(tecla(SDLK_RETURN, 0) && tocou == 1 && !strcmp(tocado, "rel2") && !fx.est);
  legacytubeui_faixa_abrir(); tecla(SDLK_DOWN, 0); for (int i = 0; i < 9; i++) tecla(SDLK_RIGHT, 1);
  V(fx.foco == 4);
  tecla(SDLK_UP, 0); V(fx.est == FX_ABAS);
  tecla(SDLK_RIGHT, 0); V(fx.aba == FT_COMENT);
  tecla(SDLK_DOWN, 0); V(fx.est == FX_COMENT);
  tecla(SDLK_DOWN, 0); V(fx.fcom == 1);
  fx.comUtil = 500; fx.comH = 900; tecla(SDLK_DOWN, 0); V(fx.fcom == 1 && fx.extra > 0);   // a tall one is read before the next
  tecla(SDLK_DOWN, 0); tecla(SDLK_DOWN, 0); V(fx.fcom == 2 && fx.extra == 0);
  tecla(SDLK_RETURN, 0); V(comAberto[2] && respostas == 1);
  V(pediuMais > 0);
  tecla(SDLK_LEFT, 0); V(fx.est == FX_ABAS);
  tecla(SDLK_RIGHT, 0); V(fx.aba == FT_PAGINA && !pagina);
  tecla(SDLK_RETURN, 0); V(pagina == 1 && !fx.est);   // the page of 24 December
  legacytubeui_faixa_abrir(); tecla(SDLK_DOWN, 0); V(tecla(SDLK_AC_BACK, 0) && !fx.est);
  V(!tecla(SDLK_AC_BACK, 0));                      // the next Back is the player's
  // Back goes one step at a time, also after a long time in the comments (the clock of the row had passed).
  legacytubeui_faixa_abrir(); tecla(SDLK_DOWN, 0); tecla(SDLK_UP, 0); tecla(SDLK_RIGHT, 0); tecla(SDLK_DOWN, 0); V(fx.est == FX_COMENT);
  quadro(60000); V(fx.est == FX_COMENT);
  V(tecla(SDLK_AC_BACK, 0) && fx.est == FX_ABAS); quadro(16); V(fx.est == FX_ABAS);
  V(tecla(SDLK_AC_BACK, 0) && !fx.est);
  legacytubeui_faixa_abrir(); V(!tecla(SDLK_SPACE, 0) && fx.est);   // Play/Pause passes and the row stays
  toca = 0; quadro(16); V(!fx.est);                // the video ended
  zera(); nRel = 0; legacytubeui_faixa_abrir(); tecla(SDLK_DOWN, 0); V(fx.est == FX_ABAS); nRel = 5;   // nothing to choose
  zera();

  // The V3 channel.
  cheio = 0; canVista = 1; can.it = atual; can.idx = 1;
  V(!tecla(SDLK_DOWN, 0));                         // without the controls the keys change channel
  ctlEntrar(); V(ct.on && ct.bt == CB_PAUSA);
  tecla(SDLK_RETURN, 0); V(pausas == 1);
  tecla(SDLK_LEFT, 0); tecla(SDLK_RETURN, 0); V(ants == 1);
  tecla(SDLK_RIGHT, 0); tecla(SDLK_RIGHT, 0); tecla(SDLK_RETURN, 0); V(proxs == 1);
  tecla(SDLK_RIGHT, 0); tecla(SDLK_RETURN, 0); V(menuEm == LTM_AB_LEGENDAS);
  tecla(SDLK_RIGHT, 0); tecla(SDLK_RETURN, 0); V(menuEm == LTM_AB_QUALIDADE);
  tecla(SDLK_RIGHT, 0); tecla(SDLK_RETURN, 0); V(menuEm == LTM_AB_VELOCIDADE);
  tecla(SDLK_RIGHT, 0); tecla(SDLK_RETURN, 0); V(depois == 1);
  liga = 1; tecla(SDLK_RETURN, 0); V(gostou == 1 && depois == 1);
  tecla(SDLK_RIGHT, 0); tecla(SDLK_RIGHT, 0); V(ct.bt == CB_MAIS);
  tecla(SDLK_RETURN, 0); V(nMenu == 1); menuAberto = 0;
  pos = 100; tecla(SDLK_UP, 0); V(ct.barra);
  tecla(SDLK_RIGHT, 0); tecla(SDLK_RIGHT, 0); V(!buscas && fabs(ct.alvo - 120) < 0.1);   // one search, when it stops
  quadro(100); V(!buscas); quadro(500); V(buscas == 1 && fabs(buscou - 120) < 0.1);
  quadro(16); V(ct.alvo < 0);
  tecla(SDLK_DOWN, 0); V(!ct.barra && ct.on);
  V(tecla(SDLK_AC_BACK, 0) && !ct.on && toca);     // Back only hides them
  V(!tecla(SDLK_AC_BACK, 0));
  ctlEntrar(); quadro(7000); V(!ct.on);            // left alone
  ctlEntrar(); tecla(SDLK_DOWN, 0); V(fx.est == FX_VISTA); quadro(16); V(!ct.on);
  tecla(SDLK_RIGHT, 0); V(!fx.est && ct.on);       // from the row nobody chose in, the controls again
  tecla(SDLK_DOWN, 0); tecla(SDLK_DOWN, 0); tecla(SDLK_UP, 0); tecla(SDLK_RIGHT, 0); tecla(SDLK_RIGHT, 0);
  V(fx.aba == FT_CANAL && fx.n == 3 && !strcmp(fx.v[0].id, "can2") && !strcmp(fx.v[2].id, "can0"));   // from the next one on
  tecla(SDLK_DOWN, 0); tecla(SDLK_RIGHT, 0); tecla(SDLK_RETURN, 0);
  V(!fx.est && !strcmp(can.it.id, "can3") && can.idx == 3 && can.quer && can.doInicio && !tocou);
  zera(); can.it = atual;
  ctlEntrar(); coberta = 1; quadro(16); V(!ct.on); coberta = 0;
  printf(ruim ? "ltfaixa: FAILED\n" : "ltfaixa: ok\n");
  return ruim;
}
