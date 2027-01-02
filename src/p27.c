// See p27.h. Sizes are the px of the approved drawings: `U` times 1/1.5 on the TV (Q), `U` on phones.
#include "p27.h"
#include "ajustes.h"
#include "anim.h"
#include "celbotao.h"
#include "celular.h"
#include "dados.h"
#include "escala.h"
#include "globo.h"
#include "gpunivel.h"
#include "idioma.h"
#include "ilha.h"
#include "js.h"
#include "layout.h"
#include "lmaddon_core.h"
#include "lmcaminho.h"
#include "lmnivel.h"
#include "lmusica.h"
#include "perfilinfantil.h"
#include "perfiltv.h"
#include "perfis.h"
#include "pessoas.h"
#include "ponte.h"
#include "ponteiro.h"
#include "radio.h"
#include "rede.h"
#include "teclado.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include "text.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int cel(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile();
#else
  return 0;
#endif
}
static float laEsc(void) { return cel() ? escala_min(1.75f) * layout_toque_fator() : 1.0f; }
#define LW (NV_LAYOUT_REAL_W / laEsc())
#define LH (NV_LAYOUT_REAL_H / laEsc())
#define TOQUE_MIN (120.0f * layout_toque_fator())
#define PK_PARADO 0
#define PK_ITENS 140
#define Q(v) ((v) / 1.5f * U)           // px of a 1920 drawing
static float U = 1.5f;
// `fase` is page * 10 + its step: the kit drops touches of a step already left.
static int fase, foco;
enum { I_VOLTAR = 1 };
#define txt_linha txt_linha_cru
#define txt_linha_corta txt_linha_corta_cru
#define txt_largura txt_largura_cru
#define txt_bloco_corta txt_bloco_corta_cru
#include "paginakit.inc"
static float rol, rolMax;
static int focarFoco;
static char aviso[200];
static Uint32 avisoEm, okEm;
#include "paginakit2.inc"

static P27Pedido ped;
static char arteDir[256];
void p27_arte(const char *dir) { snprintf(arteDir, sizeof arteDir, "%s", dir ? dir : ""); }
static void (*aoDigitar)(const char *);
static void (*aoSegurar)(int id);       // hold OK on an item; NULL = this step has none
static void irPara(int f, int alvo) { fase = f; foco = alvo; rol = 0.0f; okEm = 0; focarFoco = 1; aoSegurar = NULL; }
void p27_avisar(const char *s) { snprintf(aviso, sizeof aviso, "%s", s); avisoEm = SDL_GetTicks(); if (!avisoEm) avisoEm = 1; }
static void digitar(const char *titulo, const char *dica, int max, const char *ini, int senha, void (*fn)(const char *)) {
  aoDigitar = fn;
  teclado_abrir_com(titulo, dica, max, "abcdefghijklmnopqrstuvwxyz0123456789 '&-.,:!?@_/#$%*()+=", ini);
  teclado_aceitar_utf8(1);
  if (senha) teclado_mascarar(1);
}
// A title, a line of text, the big page name; returns where the page may go on.
static float cabeca(float x, float y, float w, const char *cima, const char *tit, float px) {
  char m[160];
  TxtEstilo e = E(px, 1);
  if (cima) { TxtEstilo k = E(cel() ? 13.0f : 13.5f, 1); idioma_maiusc(m, sizeof m, cima); T(k, m, x, y, w, cAcT); y += altE(k) + 2.0f * U; }
  e = cabe(px, px * 0.5f, 1, tit, w);
  T(e, tit, x, y, w, C1);
  return y + altE(e);
}
// A round button with only its picture.
static float redondo(int id, float x, float y, float d, const char *ic, int on) {
  GfxRect r = { x, y, d, d };
  if (on) gfx_cor(r, 0.5f, 0.961f, 0.965f, 0.973f, 1.0f);
  else { gfx_cor(r, 0.5f, 1, 1, 1, emFoco(id) ? 0.20f : 0.09f); gfx_vidro_aro(r, 0.5f, 1.5f, 1, 1, 1, 0.18f); }
  IC(ic, x + d * 0.29f, y + d * 0.29f, d * 0.42f, on ? TINTA : C1);
  if (emFoco(id)) anel(r, 100.0f);
  item(id, r);
  return d;
}
static void migalhas(const char *a, const char *b, const char *c) {
  char s[240];
  TxtEstilo e = E(17, 0), f = E(17, 1);
  float x = Q(160), y = Q(54), w;
  if (cel()) return;
  snprintf(s, sizeof s, "%s  ›  %s  ›  ", i18n(a), i18n(b));
  w = T(e, s, x, y, LW * 0.5f, C3);
  T(f, i18n(c), x + w, y, LW * 0.4f, C1);
  relogio();
}
static float aba(float *x, float y, int id, const char *s, int on) {   // one capsule of a row of them
  TxtEstilo e = E(cel() ? 15.5f : 17.0f, 1);
  float w = larg(e, s) + 34.0f * U, h = (cel() ? 40.0f : 38.0f) * U;
  GfxRect r = { *x, y, w, h };
  if (on) gfx_cor(r, 0.5f, 0.961f, 0.965f, 0.973f, 1.0f); else { gfx_cor(r, 0.5f, 1, 1, 1, emFoco(id) ? 0.18f : 0.07f); gfx_vidro_aro(r, 0.5f, 1.3f, 1, 1, 1, 0.13f); }
  T(e, s, r.x + 17.0f * U, r.y + (h - altE(e)) * 0.5f, w, on ? TINTA : C2);
  if (emFoco(id)) anel(r, 100.0f);
  item(id, r);
  *x += w + 8.0f * U;
  return h;
}

#include "p27_vpn.inc"
static int casaRadio(const RadEst *e, int muda);
#include "p27_radio.inc"
#include "p27_casa.inc"
static void arSegurou(int id);
#include "p27_arquivos.inc"
static void mcSegurou(int id);
#include "p27_canais.inc"
#include "p27_chat.inc"
#include "p27_tv.inc"
#include "p27_anime.inc"
#include "p27_controle.inc"
#include "p27_lastfm.inc"

typedef struct { int (*tem)(void); void (*abrir)(void); void (*desenhar)(int passo); void (*ativar)(int passo, int id); void (*voltar)(int passo); int (*tecla)(int passo, SDL_Keycode k, int desce); void (*passo)(Uint32 agora); const char *(*estado)(void); } Pagina;
static const Pagina PAG[P27_N] = {
  [P27_VPN] = { vpTem, vpAbrir, vpDesenhar, vpAtivar, vpVoltar, NULL, vpPasso, vpEstado },
  [P27_RADIO] = { rdTem, rdAbrir, rdDesenhar, rdAtivar, rdVoltar, rdTecla, rdPasso, rdEstado },
  [P27_ARQUIVOS] = { arTem, arAbrir, arDesenhar, arAtivar, arVoltar, NULL, arPasso, NULL },
  [P27_CANAIS] = { mcTem, mcAbrir, mcDesenhar, mcAtivar, mcVoltar, NULL, mcPasso, mcEstado },
  [P27_CONTROLE] = { coTem, coAbrir, coDesenhar, coAtivar, coVoltar, coTeclaFisica, coPasso, coEstado },
  [P27_LASTFM] = { lfTem, lfAbrir, lfDesenhar, lfAtivar, lfVoltar, NULL, lfPasso, lfEstado },
  [P27_CASA] = { tvTem, tvAbrir, tvDesenhar, tvAtivar, tvVoltar, NULL, tvPasso, tvEstado },
  [P27_ANIME] = { anTem, anAbrir, anDesenhar, anAtivar, anVoltar, anTecla, anPasso, NULL },
  [P27_CASAVIVO] = { cvTem, cvAbrir, cvDesenhar, cvAtivar, cvVoltar, NULL, cvPasso, NULL },
};
static const Pagina *atual(void) { int p = fase / 10; return p > 0 && p < P27_N && PAG[p].desenhar ? &PAG[p] : NULL; }
int  p27_tem(int p) { return p > 0 && p < P27_N && PAG[p].desenhar && PAG[p].tem(); }
int  p27_aberto(void) { return fase != 0; }
void p27_abrir(int p) { if (p27_tem(p)) { avisoEm = 0; PAG[p].abrir(); } }
void p27_fechar(void) { if (fase) { fase = 0; okEm = 0; aoDigitar = NULL; globo_soltar(); celular_fechar(); } }
const char *p27_estado(int p) { return p27_tem(p) && PAG[p].estado ? PAG[p].estado() : ""; }
int  p27_pediu(P27Pedido *p) { if (!ped.que) return 0; *p = ped; ped.que = 0; return 1; }
static void ativar(int id) { const Pagina *p = atual(); if (!p) return; if (id == I_VOLTAR) p->voltar(fase % 10); else p->ativar(fase % 10, id); }
static int rolar(const PonteiroRolagem *e) {
  if (fase == RD_CASA && rdArrasta(e)) return 1;       // a finger turns the globe
  if (fase == CO_REM && coArrasta(e)) return 1;
  if (fase == AN_PAG && anArrasta(e)) return 1;        // or moves the line between before and after
  if (e->fase == PONT_ROL_INICIO) return e->eixoY && rolMax > 0.0f;
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    float antes = rol;
    rol = anim_clamp(rol - e->delta / laEsc(), 0.0f, rolMax);
    return !(e->fase == PONT_ROL_INERCIA && fabsf(rol - antes) < 0.01f);
  }
  return 0;
}

void p27_passo(Uint32 agora) {
  static int perfil = -1;
  if (perfis_ativo() != perfil) { if (perfil >= 0) p27_fechar(); perfil = perfis_ativo(); }
  if (aoDigitar && !teclado_aberto()) {
    void (*f)(const char *) = aoDigitar;
    char s[400];
    aoDigitar = NULL;
    if (teclado_resultado() == TECLADO_PRONTO) { teclado_texto_aparado(s, sizeof s); if (fase) f(s); }
    teclado_esquecer();
  }
  for (int i = 1; i < P27_N; i++) if (PAG[i].passo && PAG[i].tem()) PAG[i].passo(agora);
}
void p27_desenhar(Uint32 agora) {
  const Pagina *p = atual();
  float ant = gfx_escala();
  if (!p) return;
  if (okEm && SDL_GetTicks() - okEm >= 550u) { okEm = 0; if (aoSegurar) aoSegurar(foco); if (!(p = atual())) return; }
  U = cel() ? 3.0f / 1.75f : 1.5f;
  cores();
  gfx_escala_sair(laEsc());
  nIt = 0; itFase = fase; cy0 = 0; cy1 = LH; rolMax = 0;
  ponteiro_camada();
  ponteiro_alvo(0, 0, LW, LH, NULL, NULL, 0, 0); ponteiro_rolagem(rolar);
  p->desenhar(fase % 10);
  avisoDesenhar();
  if (rol > rolMax) rol = rolMax;
  focarFoco = 0;
  gfx_escala_sair(ant);
  if (teclado_aberto()) teclado_desenhar(agora);
}
void p27_evento(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  const Pagina *p = atual();
  if (teclado_aberto()) { teclado_evento(e); return; }
  if (ok && e->type == SDL_KEYUP) { int era = okEm != 0; okEm = 0; if (era && itFase == fase) ativar(foco); return; }
  if (!p || e->type != SDL_KEYDOWN) return;
  if (nv_tecla_voltar(e)) { if (!e->key.repeat) p->voltar(fase % 10); return; }
  if (ok) {
    if (e->key.repeat || itFase != fase) return;
    if (aoSegurar) { okEm = SDL_GetTicks(); if (!okEm) okEm = 1; } else ativar(foco);
    return;
  }
  okEm = 0;
  if (p->tecla && p->tecla(fase % 10, k, 1)) return;
  focarFoco = 1;
  if (k == SDLK_UP) navegar(0, -1);
  else if (k == SDLK_DOWN) navegar(0, 1);
  else if (k == SDLK_LEFT) navegar(-1, 0);
  else if (k == SDLK_RIGHT) navegar(1, 0);
}
