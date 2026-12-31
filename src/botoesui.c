// See botoesui.h. Sizes are the px of the approved drawing times `U` (paginakit.inc).
#include "botoesui.h"
#include "ajustes.h"
#include "anim.h"
#include "ctlbotoes.h"
#include "catalogo.h"
#include "dados.h"
#include "escala.h"
#include "gfx.h"
#include "gpunivel.h"
#include "idioma.h"
#include "layout.h"
#include "perfiltv.h"
#include "perfis.h"
#include "pessoas.h"
#include "ponteiro.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include "text.h"
#ifdef NV_ANDROID
#include "android.h"
#endif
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
#define TOQUE_MIN (132.0f * layout_toque_fator())
static float U = 1.5f;
enum { F_FECHADO = 0, F_LISTA, F_REMOTO, F_CONFERE, F_TRABALHO, F_REPOR };
enum { I_VOLTAR = 1, I_CONFERE, I_REPOR, I_MUDAR, I_SO_TECLA, I_SO_ESTE, I_TODOS, I_CANCELAR, I_PROPRIO, I_BASICO, I_CURTO, I_LONGO, I_BAIXO,
       I_ABA = 20, I_REM = 30, I_IGUAL = 50, I_ACAO = 70, I_LINHA = 120 };
static int fase, foco, volta;        // volta = the page the reset question came from
static int sel, ctx, tecla, segurar; // the remote, the place, the button and press/hold being looked at
static int usado = -1, provaRem = -1, provaTecla;
static float rol, rolMax;
static Uint32 okEm;                 // OK went down on a button of the list: hold = back to its default
static char marcaTv[8];             // the maker of the TV on the HDMI cable, "SNY"
#define PK_PARADO 0
#define PK_ITENS 110
#define txt_linha txt_linha_cru
#define txt_linha_corta txt_linha_corta_cru
#define txt_largura txt_largura_cru
#define txt_bloco_corta txt_bloco_corta_cru
#include "paginakit.inc"

// --- file and device ----------------------------------------------------------------
#define ARQ "botoes.txt"
static int confereDito = -1;
void botoesui_iniciar(void) {
  char *t = dados_ler(ARQ);
  bt_ler(t);
  free(t);
  confereDito = -1;
}
void botoesui_passo(void) {
  int c = botoesui_conferindo(), m = bt_mudou();
  if (!m && c == confereDito) return;
  ajustes_botoes_estado(bt_mudados(-1, 0));
  if (m) { char *t = malloc(40000); if (t && bt_escrever(t, 40000)) dados_gravar(ARQ, t); free(t); }
  confereDito = c;
#ifdef NV_ANDROID
  { char *t = malloc(60000);
    if (t) { snprintf(t, 4, "%d\n", c); bt_presos(t + 2, 60000 - 2); android_botoes_definir(t); free(t); } }
#endif
}
int botoesui_mudados(void) { return bt_mudados(-1, 0); }
int botoesui_aberto(void) { return fase != F_FECHADO; }
int botoesui_conferindo(void) { return fase == F_CONFERE; }
void botoesui_usado(const char *nome) { int i = bt_ver(nome, 0); if (i >= 0) usado = i; }
void botoesui_tecla(const char *nome, int k) { int i = bt_ver(nome, k); if (i >= 0) { usado = provaRem = i; provaTecla = bt_grupo(k); } }

static int globo(int i) { const BtRemoto *r = bt_remoto(i); return r && !strcmp(r->nome, "B07A"); }
void botoesui_tv(const char *m) { snprintf(marcaTv, sizeof marcaTv, "%s", m ? m : ""); }
static const char *marcaNome(void) {
  static const char *const M[][2] = { { "SNY", "Sony" }, { "TCL", "TCL" }, { "SAM", "Samsung" }, { "GSM", "LG" }, { "LGE", "LG" }, { "PHL", "Philips" }, { "SHP", "Sharp" }, { "MEI", "Panasonic" }, { "TSB", "Toshiba" }, { "HIS", "Hisense" }, { "HEC", "Hisense" }, { "XMD", "Xiaomi" }, { "SKY", "Skyworth" }, { "HAI", "Haier" } };
  for (size_t i = 0; i < sizeof M / sizeof *M; i++) if (!strcmp(M[i][0], marcaTv)) return M[i][1];
  return NULL;
}
static int hdmi(int i) { const BtRemoto *r = bt_remoto(i); return r && strstr(r->nome, "cec"); }
static int virtualDe(int i) { const BtRemoto *r = bt_remoto(i); return r && !strcmp(r->nome, "Virtual"); }
// Keys sent by an app (a phone, a computer) are no remote in the hand: they only show
// while that is what is being used, or when somebody gave them jobs.
static int aparece(int i) { return bt_n() == 1 || !virtualDe(i) || usado == i || bt_mudados(i, 0) > 0; }
static int teclado(const char *n) { return strstr(n, "eyboard") || strstr(n, "Composite"); }
static const char *nomeDe(int i) {
  const BtRemoto *r = bt_remoto(i);
  if (!r) return "";
  if (globo(i)) return i18n("Controle da Globe");
  if (hdmi(i)) {
    static char t[64];
    const char *m = marcaNome();
    if (!m) return i18n("Controle da TV, pelo HDMI");
    snprintf(t, sizeof t, i18n("Controle da TV %s"), m);
    return t;
  }
  if (!strcmp(r->nome, "Virtual")) return i18n("Controle pelo celular");
  if (teclado(r->nome)) return i18n("Mini teclado");
  return r->nome;
}
static const char *mudadosTxt(int n, char *d, size_t t) {
  if (!n) return i18n("nada mudado");
  if (n == 1) return i18n("1 mudado");
  snprintf(d, t, i18n("%d mudados"), n);
  return d;
}
static void irPara(int f, int alvo) { fase = f; foco = alvo; rol = 0.0f; }
void botoesui_abrir(void) { sel = usado >= 0 ? usado : 0; okEm = 0; ctx = BT_PLAYER; provaRem = -1; irPara(F_LISTA, bt_n() ? I_REM + sel : I_CONFERE); }
void botoesui_fechar(void) { fase = F_FECHADO; }

// --- drawing ------------------------------------------------------------------------
static const float CORES[4][3] = { { 0.85f, 0.25f, 0.29f }, { 0.15f, 0.54f, 0.35f }, { 0.93f, 0.82f, 0.17f }, { 0.23f, 0.45f, 0.77f } };
static const char *iconeTecla(int k) {
  switch (k) {
    case 82: return "aj_menu"; case 172: return "aj_tv-minimal-play"; case 165: return "aj_info"; case 174: return "aj_bookmark"; 
    case 130: case 173: return "aj_circle-dot"; case 85: case 126: return "aj_play"; case 127: return "aj_pause"; case 86: return "aj_square"; case 89: case 88: return "aj_skip-back";
    case 90: case 87: return "aj_skip-forward"; case 166: return "aj_chevron-up"; case 167: return "aj_chevron-down"; case 84: return "aj_search"; case 175: return "aj_captions";
    case 222: return "aj_audio-lines"; case 176: return "aj_settings"; case 229: return "aj_undo-2"; case 178: return "aj_log-in"; default: return NULL;
  }
}
static void botaoTecla(int k, float cx, float cy, float d) {
  static const Cor PRETO = { 35, 38, 44 };
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  const char *ic = iconeTecla(k);
  if (k >= 183 && k <= 186) { gfx_cor(r, 0.5f, CORES[k - 183][0], CORES[k - 183][1], CORES[k - 183][2], 1.0f); return; }
  r.x -= d * (ic ? 0.09f : 0.2f); r.w = d * (ic ? 1.18f : 1.4f);
  gfx_cor(r, 0.5f, 0.95f, 0.945f, 0.925f, 1.0f);
  if (ic) IC(ic, cx - d * 0.29f, cy - d * 0.29f, d * 0.58f, PRETO);
  else { char q[16]; const char *t = k == BT_NUM ? "1–9" : k == 170 || k == 232 ? "TV" : bt_tecla_nome(k, q, sizeof q); TxtEstilo e = cabe(13, 9, 1, t, r.w - 4.0f * U); TC(e, t, cx, cy - altE(e) * 0.5f, r.w, PRETO); }
}
static const char *teclaTxt(int k, char *d, size_t n) { return i18n(bt_tecla_nome(k, d, n)); }

static float x0(void) { return cel() ? fmaxf(16.0f * U, (LW - 560.0f * U) * 0.5f) : 48.0f * U; }
// The remotes, drawn from photos of the real ones (art/controles). Units: the picture's own.
enum { FT_GLOBE = 0, FT_SONY, FT_TV, FT_TECLADO, FT_N };
static const struct { const char *arq; float w, h; } FOTO[FT_N] = {
  { "controles/globe.png", 180, 650 }, { "controles/sony.png", 160, 650 }, { "controles/tv.png", 150, 650 }, { "controles/teclado.png", 600, 410 } };
// Where each button is, to light it up.
static const struct { unsigned char f; int k; short x, y, w, h; } LUGAR[] = {
  { FT_GLOBE, 183, 38, 82, 29, 29 }, { FT_GLOBE, 184, 73, 82, 29, 29 }, { FT_GLOBE, 185, 107, 82, 29, 29 }, { FT_GLOBE, 186, 142, 82, 29, 29 },
  { FT_GLOBE, 165, 142, 36, 32, 32 }, { FT_GLOBE, 170, 38, 338, 34, 34 }, { FT_GLOBE, 232, 38, 338, 34, 34 }, { FT_GLOBE, 85, 90, 338, 34, 34 }, { FT_GLOBE, 82, 142, 338, 34, 34 },
  { FT_GLOBE, 130, 38, 514, 34, 34 }, { FT_GLOBE, 86, 142, 514, 34, 34 },
  { FT_SONY, 183, 29, 212, 25, 10 }, { FT_SONY, 184, 63, 212, 25, 10 }, { FT_SONY, 185, 97, 212, 25, 10 }, { FT_SONY, 186, 131, 212, 25, 10 }, { FT_SONY, 178, 32, 30, 30, 24 },
  { FT_SONY, 172, 124, 296, 30, 40 }, { FT_SONY, 82, 124, 346, 30, 40 }, { FT_SONY, 165, 71, 268, 13, 12 }, { FT_SONY, 166, 128, 420, 26, 26 }, { FT_SONY, 167, 128, 450, 26, 26 },
  { FT_SONY, 222, 32, 490, 30, 12 }, { FT_SONY, 175, 80, 492, 34, 13 }, { FT_SONY, 89, 32, 518, 30, 14 }, { FT_SONY, 126, 80, 520, 46, 17 }, { FT_SONY, 85, 80, 520, 46, 17 }, { FT_SONY, 90, 128, 518, 30, 14 },
  { FT_SONY, 88, 32, 543, 30, 14 }, { FT_SONY, 127, 80, 546, 34, 15 }, { FT_SONY, 87, 128, 543, 30, 14 }, { FT_SONY, 86, 80, 570, 34, 15 },
  { FT_TV, 174, 34, 80, 30, 30 }, { FT_TV, 176, 116, 80, 30, 30 }, { FT_TV, 170, 116, 252, 30, 30 }, { FT_TV, 178, 34, 296, 30, 30 }, { FT_TV, 82, 34, 337, 30, 30 },
  { FT_TV, 166, 116, 296, 28, 28 }, { FT_TV, 167, 116, 337, 28, 28 } };
static int fotoDe(int i) {
  const BtRemoto *r = bt_remoto(i);
  if (globo(i)) return FT_GLOBE;
  if (r && teclado(r->nome)) return FT_TECLADO;
  return hdmi(i) && !strcmp(marcaTv, "SNY") ? FT_SONY : FT_TV;
}
static void aceso(int f, float x, float y, float u, float bx, float by, float bw, float bh) {
  GfxRect r = { x + (bx - bw * 0.5f) * u, y + (by - bh * 0.5f) * u, bw * u, bh * u };
  (void)f;
  gfx_anel_fora(r, 0.5f, 3.0f, 9.0f, ac[0], ac[1], ac[2], 0.28f);
  gfx_anel_fora(r, 0.5f, 3.0f, 4.0f, ac[0], ac[1], ac[2], 1.0f);
}
// `h` tall, its left top at x, y. `k` = the button to light up, 0 = none.
static void desenharFoto(int f, float x, float y, float h, int k) {
  char p[1100];
  float u = h / FOTO[f].h, w = FOTO[f].w * u;
  GfxRect r = { x, y, w, h };
  GLuint t;
  gfx_arte_caminho(FOTO[f].arq, p, sizeof p);
  t = tex_obter_larg(p, w > h * 1.78f ? w : h * 1.78f);
  if (!t) { gfx_cor(r, f == FT_TECLADO ? 0.2f : 0.14f, 0.16f, 0.17f, 0.20f, 0.6f); return; }
  gfx_tex_aspect_atual = tex_aspecto(p);
  gfx_rect(r, t, GFX_ARTE, 0, 0, 0, 0, 1, 1, 1, 1);
  gfx_tex_aspect_atual = 0;
  if (!k) return;
  for (size_t i = 0; i < sizeof LUGAR / sizeof *LUGAR; i++) if (LUGAR[i].f == f && LUGAR[i].k == k) { aceso(f, x, y, u, LUGAR[i].x, LUGAR[i].y, LUGAR[i].w, LUGAR[i].h); return; }
  if (k == BT_NUM && (f == FT_GLOBE || f == FT_SONY)) for (int i = 0; i < 10; i++) {
    if (f == FT_GLOBE) aceso(f, x, y, u, i == 9 ? 90.0f : 38.0f + 52.0f * (float)(i % 3), i == 9 ? 514.0f : 382.0f + 44.0f * (float)(i / 3), 34, 34);
    else aceso(f, x, y, u, i == 9 ? 80.0f : 32.0f + 48.0f * (float)(i % 3), i == 9 ? 184.0f : 94.0f + 30.0f * (float)(i / 3), 34, 22);
  }
}
// The picture of a remote inside a box `h` tall, centred at cx, cy.
static void miniatura(int i, float cx, float cy, float h) {
  int f = fotoDe(i);
  float w;
  if (virtualDe(i)) { IC("aj_smartphone", cx - h * 0.28f, cy - h * 0.28f, h * 0.56f, C2); return; }
  if (f == FT_TECLADO) h *= 0.62f;
  w = h * FOTO[f].w / FOTO[f].h;
  desenharFoto(f, cx - w * 0.5f, cy - h * 0.5f, h, 0);
}
// The big one at the left of a page, in the 252 the drawing keeps for it.
static void fotoGrande(int i, float y0, int k) {
  float x = x0(), h = LH - y0 - 56.0f * U;
  int f = fotoDe(i);
  if (virtualDe(i)) { IC("aj_smartphone", x + 78.0f * U, y0 + 120.0f * U, 140.0f * U, C3); return; }
  if (f == FT_TECLADO) { float w = 300.0f * U; desenharFoto(f, x, y0 + 60.0f * U, w * FOTO[f].h / FOTO[f].w, k); return; }
  desenharFoto(f, x + (300.0f * U - h * FOTO[f].w / FOTO[f].h) * 0.5f, y0, h, k);
}

static void fundo(void) {
  GfxRect t = { 0, 0, LW, LH };
  float g = fmaxf(LW, LH);
  gfx_cor(t, 0, 0.027f, 0.031f, 0.043f, 1.0f);
  gfx_luz_canto(t, 0, LW * 0.04f, 0.0f, g * 0.50f, ac[0], ac[1], ac[2], 0.24f);
  gfx_luz_canto(t, 0, LW, LH, g * 0.45f, ac[0] * 0.8f, ac[1] * 0.8f, ac[2] * 0.8f, 0.18f);
}
static float topo(const char *cima, const char *titulo) {
  float x = x0(), y = (cel() ? 20.0f : 24.0f) * U;
  TxtEstilo c = E(cel() ? 14.0f : 16.0f, 1), t = cabe(cel() ? 21.0f : 28.0f, 16, 1, titulo, LW - 2.0f * x - (cel() ? 58.0f : 200.0f) * U);
  if (cel()) {
    float b = 44.0f * U;
    GfxRect r = { x, y, b, b };
    gfx_cor(r, 0.5f, 1, 1, 1, 0.09f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.18f);
    IC("aj_chevron-left", x + 11.0f * U, y + 11.0f * U, 22.0f * U, C1);
    item(I_VOLTAR, r);
    T(c, cima, x + 58.0f * U, y, LW - 2.0f * x - 58.0f * U, C3);
    T(t, titulo, x + 58.0f * U, y + altE(c), LW - 2.0f * x - 58.0f * U, C1);
    return y + fmaxf(b, altE(c) + altE(t)) + 14.0f * U;
  }
  T(c, cima, x, y, LW - 2.0f * x - 200.0f * U, C3);
  T(t, titulo, x, y + altE(c) + 2.0f * U, LW - 2.0f * x - 200.0f * U, C1);
  { TxtEstilo h = E(19, 1);
    char hm[16];
    time_t a = time(NULL);
    struct tm *l = localtime(&a);
    if (l && ajustes_relogio_ligado()) {
      if (ajustes_relogio_12h()) snprintf(hm, sizeof hm, "%d:%02d %s", l->tm_hour % 12 ? l->tm_hour % 12 : 12, l->tm_min, l->tm_hour < 12 ? "AM" : "PM");
      else snprintf(hm, sizeof hm, "%02d:%02d", l->tm_hour, l->tm_min);
      { const ContaPerfil *pf = perfis_item_ativo();
        float av = pf ? 26.0f * U : 0.0f, w = larg(h, hm) + 36.0f * U + (pf ? av + 6.0f * U : 0.0f); GfxRect r = { LW - x - w, 22.0f * U, w, 42.0f * U };
        gfx_cor(r, 0.5f, 0.04f, 0.043f, 0.06f, 0.7f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.14f);
        T(h, hm, r.x + 18.0f * U, r.y + (r.h - altE(h)) * 0.5f, w, C1);
        if (pf) pessoas_avatar((GfxRect){ r.x + r.w - av - 10.0f * U, r.y + (r.h - av) * 0.5f, av, av }, pf->avatarUrl, pf->nome, 0x4A5568u, E(12, 1), 1.0f); } } }
  return 104.0f * U;
}
static void pe(const char *s) { if (!cel()) { TxtEstilo e = cabe(16, 12, 0, s, LW - 2.0f * x0()); T(e, s, x0(), LH - 40.0f * U, LW - 2.0f * x0(), C3); } }
static void fundoLinha(int id, GfxRect r) { if (emFoco(id)) gfx_cor(r, ra(r, 13), ac[0], ac[1], ac[2], 0.36f); item(id, r); }
// One row: title, a line under it, and what stands at its right.
static void linha(int id, float x, float y, float w, float h, const char *a, const char *b, const char *v, const char *ic) {
  GfxRect r = { x, y, w, h };
  float pad = 14.0f * U, fim = x + w - pad, vw = 0.0f, lim;
  TxtEstilo e1, e2, ev = E(cel() ? 14.0f : 16.0f, 1);
  fundoLinha(id, r);
  if (ic) { IC(ic, fim - 16.0f * U, y + h * 0.5f - 8.0f * U, 16.0f * U, C3); fim -= 26.0f * U; }
  if (v && v[0]) { vw = fminf(larg(ev, v), w * 0.45f); T(ev, v, fim - vw, y + (h - altE(ev)) * 0.5f, vw + 2.0f, C3); fim -= vw + 14.0f * U; }
  lim = fim - x - pad;
  e1 = cabe(cel() ? 16.0f : 17.0f, 13, 1, a, lim); e2 = E(cel() ? 13.5f : 14.5f, 0);
  { float h2 = b && b[0] ? altP(e2, b, lim, 2) : 0.0f, y1 = y + (h - altE(e1) - h2) * 0.5f;
    T(e1, a, x + pad, y1, lim, C1);
    if (h2 > 0.0f) P(e2, b, x + pad, y1 + altE(e1), lim, C3, 2); }
}
static void radio(int id, float x, float y, float w, float h, const char *a, const char *b, int on) {
  float d = 20.0f * U, bx = x + 14.0f * U;
  GfxRect r = { x, y, w, h }, o = { bx, y + (h - d) * 0.5f, d, d };
  TxtEstilo e1 = cabe(cel() ? 16.0f : 17.0f, 13, 1, a, w - 62.0f * U), e2 = E(cel() ? 13.5f : 14.5f, 0);
  float h2 = altP(e2, b, w - 62.0f * U, 2), y1 = y + (h - altE(e1) - h2) * 0.5f;
  fundoLinha(id, r);
  gfx_anel(o, 0.5f, 2.2f * U, on ? ac[0] : 1.0f, on ? ac[1] : 1.0f, on ? ac[2] : 1.0f, on ? 1.0f : 0.40f);
  if (on) gfx_cor((GfxRect){ o.x + d * 0.26f, o.y + d * 0.26f, d * 0.48f, d * 0.48f }, 0.5f, ac[0], ac[1], ac[2], 1.0f);
  T(e1, a, bx + d + 14.0f * U, y1, w - 62.0f * U, C1);
  P(e2, b, bx + d + 14.0f * U, y1 + altE(e1), w - 62.0f * U, C3, 2);
}
static float rotulo(float x, float y, float w, const char *s) {   // small capitals over a list
  char m[160];
  TxtEstilo e;
  idioma_maiusc(m, sizeof m, s);
  e = cabe(13.5f, 10, 1, m, w);
  T(e, m, x, y, w, C3);
  return altE(e);
}
static float pilula(int id, float x, float y, const char *s, int on) {
  TxtEstilo e = E(cel() ? 15.0f : 16.0f, 1);
  float w = larg(e, s) + 32.0f * U, h = 36.0f * U;
  GfxRect r = { x, y, w, h };
  if (on) gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 0.92f); else gfx_cor(r, 0.5f, 1, 1, 1, 0.09f);
  T(e, s, x + 16.0f * U, y + (h - altE(e)) * 0.5f, w, on ? cTinta : C1);
  if (emFoco(id)) anel(r, 100.0f);
  item(id, r);
  return w;
}
static const char *lugar(int c) { return i18n(c == BT_HOME ? "Início" : c == BT_PLAYER ? "Player" : "Guia de TV"); }
static float abas(float x, float y, int direita) {
  float w = 0.0f, xx;
  TxtEstilo e = E(cel() ? 15.0f : 16.0f, 1);
  for (int i = 0; i < BT_CTX_N; i++) w += larg(e, lugar(i)) + 40.0f * U;
  xx = direita ? x - w + 8.0f * U : x;
  for (int i = 0; i < BT_CTX_N; i++) xx += pilula(I_ABA + i, xx, y, lugar(i), ctx == i) + 8.0f * U;
  return w;
}
// The list follows the focus on a TV. Call it after the rows between y0 and y1 were drawn.
static void seguir(float y0, float y1) {
  if (cel()) return;
  for (int i = 0; i < nIt; i++) if (it[i].id == foco && it[i].r.x < LW) {
    GfxRect r = it[i].r;
    if (r.y < y0) rol -= y0 - r.y; else if (r.y + r.h > y1) rol += r.y + r.h - y1;
  }
  if (rol < 0.0f) rol = 0.0f;
}
// What a button does, in words: "as always" says what that is.
static const char *fazTxt(int k, int s, char *d, size_t n) {
  int a = bt_job(sel, ctx, k, s), p;
  if (a != BA_PADRAO) return i18n(bt_acao_nome(a));
  if (s) return "–";
  p = bt_acao_padrao(k, ctx);
  (void)d; (void)n;
  return i18n(p < 0 ? "Como sempre" : bt_acao_nome(p));
}

static int igualServe(int i) {      // can `sel` act as one with this one?
  return i != sel && aparece(i) && !(bt_remoto(i)->modo == BT_IGUAL && strcmp(bt_remoto(sel)->igual, bt_remoto(i)->nome));
}
static float modos(float x, float y, float w) {
  const BtRemoto *r = bt_remoto(sel);
  float h = (cel() ? 66.0f : 62.0f) * U;
  int n = 0;
  char a[160];
  if (!r) return y;
  for (int i = 0; i < bt_n() && n < 3; i++) {
    if (!igualServe(i)) continue;
    snprintf(a, sizeof a, i18n("Igual a: %s"), nomeDe(i));
    radio(I_IGUAL + i, x, y, w, h, a, i18n("Os dois funcionam como um. Mudou em um, muda no outro."), r->modo == BT_IGUAL && !strcmp(r->igual, bt_remoto(i)->nome));
    y += h; n++;
  }
  radio(I_PROPRIO, x, y, w, h, i18n("Botões próprios"), i18n("Cada botão pode fazer algo diferente aqui."), r->modo == BT_PROPRIO); y += h;
  radio(I_BASICO, x, y, w, h, i18n("Desligar os botões extras"), i18n("Só as setas, o OK e o Voltar funcionam."), r->modo == BT_BASICO);
  return y + h;
}
static void sobreRemoto(int i, char *d, size_t n) {
  const BtRemoto *r = bt_remoto(i);
  char m[60];
  if (r->modo == BT_IGUAL && bt_dono(i) != i) snprintf(d, n, i18n("Igual a: %s"), nomeDe(bt_dono(i)));
  else if (r->modo == BT_BASICO) snprintf(d, n, "%s", i18n("Botões extras desligados"));
  else snprintf(d, n, "%s · %s", i18n("Botões próprios"), mudadosTxt(bt_mudados(i, 0), m, sizeof m));
}
static void telaLista(void) {
  float x = x0(), y0 = topo(i18n("Ajustes › Legacy+"), i18n("Botões do controle")), w = cel() ? LW - 2.0f * x : 620.0f * U, fim = cel() ? LH : LH - 56.0f * U, y = y0 - rol, h = (cel() ? 84.0f : 94.0f) * U;
  char a[200], m[60];
  int n = bt_n(), nv = 0;
  for (int i = 0; i < n; i++) nv += aparece(i);
  if (!cel() && foco >= I_REM && foco < I_REM + n) sel = foco - I_REM;
  if (sel >= n) sel = 0;
  gfx_recorte(0, y0 - 6.0f, LW, fim - y0 + 6.0f); cy0 = y0; cy1 = fim;
  { float hp = n ? (float)nv * h + 54.0f * U : 96.0f * U;
    painel((GfxRect){ x, y, w, hp }, 24);
    if (!n) P(E(17, 0), i18n("Aperte qualquer botão do controle. Ele aparece aqui sozinho."), x + 24.0f * U, y + 24.0f * U, w - 48.0f * U, C2, 3);
    else rotulo(x + 30.0f * U, y + 20.0f * U, w - 60.0f * U, i18n("Controles que este aparelho conhece"));
    for (int i = 0, l = 0; i < n; i++) {
      GfxRect r = { x + 12.0f * U, y + 44.0f * U + (float)l * h, w - 24.0f * U, h };
      TxtEstilo e1, e2 = E(cel() ? 13.5f : 15.0f, 0), g = E(cel() ? 12.5f : 14.0f, 1);
      float tx = r.x + 104.0f * U, lim = r.w - 104.0f * U - 36.0f * U, sw = usado == i ? larg(g, i18n("Em uso")) + 18.0f * U : 0.0f, h2, y1;
      if (!aparece(i)) continue;
      l++;
      fundoLinha(I_REM + i, r);
      miniatura(i, r.x + 52.0f * U, r.y + h * 0.5f, h - 18.0f * U);
      sobreRemoto(i, a, sizeof a);
      e1 = cabe(cel() ? 17.0f : 19.0f, 13, 1, nomeDe(i), lim - sw - 10.0f * U);
      h2 = altP(e2, a, lim, 2); y1 = r.y + (h - altE(e1) - h2) * 0.5f;
      { float tw = T(e1, nomeDe(i), tx, y1, lim - sw - 10.0f * U, C1);
        if (sw > 0.0f) { GfxRect q = { tx + tw + 10.0f * U, y1 + (altE(e1) - 22.0f * U) * 0.5f, sw, 22.0f * U }; gfx_cor(q, 0.36f, 0.15f, 0.69f, 0.42f, 1.0f); T(g, i18n("Em uso"), q.x + 9.0f * U, q.y + (q.h - altE(g)) * 0.5f, sw, C1); } }
      P(e2, a, tx, y1 + altE(e1), lim, C3, 2);
      IC("aj_chevron-right", r.x + r.w - 30.0f * U, r.y + h * 0.5f - 9.0f * U, 18.0f * U, C3);
    }
    y += hp + 14.0f * U; }
  { float hl = (cel() ? 56.0f : 54.0f) * U, hp = 3.0f * hl + 16.0f * U;
    painel((GfxRect){ x, y, w, hp }, 24);
    linha(I_CONFERE, x + 10.0f * U, y + 8.0f * U, w - 20.0f * U, hl, i18n("Conferir um botão"), cel() ? i18n("Aperte e veja qual chegou") : NULL, cel() ? NULL : i18n("Aperte e veja qual chegou"), "aj_chevron-right");
    linha(I_REPOR, x + 10.0f * U, y + 8.0f * U + hl, w - 20.0f * U, hl, i18n("Voltar aos botões de fábrica"), NULL, mudadosTxt(bt_mudados(-1, 0), m, sizeof m), "aj_chevron-right");
    { const char *v = i18n(ajustes_baixo_depois() ? "O que ver depois" : "Esconder os controles");
      linha(I_BAIXO, x + 10.0f * U, y + 8.0f * U + 2.0f * hl, w - 20.0f * U, hl, i18n("Para baixo duas vezes no player"), cel() ? v : NULL, cel() ? NULL : v, "aj_chevron-right"); }
    y += hp + 12.0f * U; }
  if (cel() || !n) y += P(E(15, 0), cel() ? i18n("Ligue um controle ou teclado a este aparelho e aperte um botão. Ele aparece aqui.") : i18n("Um controle novo aparece aqui no primeiro botão que você apertar."), x + 12.0f * U, y, w - 24.0f * U, C3, 3);
  rolMax = fmaxf(0.0f, y + rol + 16.0f * U - fim);
  gfx_sem_recorte(); cy0 = 0; cy1 = LH;
  seguir(y0 + 2.0f, fim - 4.0f);
  if (!cel() && n) {
    float xx = 692.0f * U, ww = LW - 48.0f * U - xx, k = 0;
    TxtEstilo e = cabe(23, 16, 1, nomeDe(sel), ww - 150.0f * U);
    for (int i = 0, j = 0; i < n && j < 3; i++) if (igualServe(i)) { k++; j++; }
    painel((GfxRect){ xx, y0, ww, 150.0f * U + (k + 2.0f) * 62.0f * U }, 24);
    miniatura(sel, xx + 64.0f * U, y0 + 72.0f * U, 108.0f * U);
    T(e, nomeDe(sel), xx + 120.0f * U, y0 + 30.0f * U, ww - 150.0f * U, C1);
    P(E(16, 0), i18n(hdmi(sel) ? "Chega ao aparelho pelo cabo HDMI: só parte dos botões passa." : "OK abre os botões deste controle."), xx + 120.0f * U, y0 + 36.0f * U + altE(e), ww - 150.0f * U, C3, 3);
    modos(xx + 12.0f * U, y0 + 138.0f * U, ww - 24.0f * U);
    P(E(15, 0), i18n("Um controle novo aparece aqui no primeiro botão que você apertar."), xx + 14.0f * U, y0 + 170.0f * U + (k + 2.0f) * 62.0f * U, ww - 28.0f * U, C3, 3);
  }
  pe(i18n("OK abre · Direita: como este controle funciona · Voltar sai"));
}
static void telaRemoto(void) {
  const BtRemoto *r = bt_remoto(bt_dono(sel));
  float x = x0(), y0 = topo(i18n("Ajustes › Legacy+ › Botões do controle"), nomeDe(sel)), fim = cel() ? LH : LH - 56.0f * U, w, y, h = (cel() ? 60.0f : 50.0f) * U, t0;
  char d[100], q[16];
  if (!r) { irPara(F_LISTA, I_CONFERE); return; }
  if (!cel() && foco >= I_LINHA && (foco - I_LINHA) / 2 < r->nTeclas) tecla = r->teclas[(foco - I_LINHA) / 2];
  if (cel()) { abas(x, y0, 0); y0 += 50.0f * U; w = LW - 2.0f * x; }
  else {
    fotoGrande(sel, y0, tecla); x += 324.0f * U;
    w = LW - 48.0f * U - x;
    painel((GfxRect){ x, y0, w, fim - y0 }, 24);
    T(E(16, 0), i18n("O que os botões fazem em:"), x + 28.0f * U, y0 + 28.0f * U, w * 0.45f, C3);
    abas(x + w - 24.0f * U, y0 + 20.0f * U, 1);
    y0 += 68.0f * U;
    { float a = rotulo(x + 88.0f * U, y0, 150.0f * U, i18n("Botão"));
      rotulo(x + 250.0f * U, y0, 200.0f * U, i18n("Toque")); rotulo(x + w - 270.0f * U, y0, 240.0f * U, i18n("Segurar"));
      y0 += a + 6.0f * U; }
    fim -= 10.0f * U;
  }
  t0 = y0; y = y0 - rol;
  gfx_recorte(0, t0 - 2.0f, LW, fim - t0 + 2.0f); cy0 = t0; cy1 = fim;
  if (cel()) painel((GfxRect){ x, y, w, (float)r->nTeclas * h + 16.0f * U }, 24);
  if (cel()) y += 8.0f * U;
  for (int i = 0; i < r->nTeclas; i++, y += h) {
    int k = r->teclas[i], muda = bt_job(sel, ctx, k, 0) != BA_PADRAO, mudaS = bt_job(sel, ctx, k, 1) != BA_PADRAO;
    if (cel()) {
      GfxRect l = { x + 6.0f * U, y, w - 12.0f * U, h };
      char b[160];
      snprintf(b, sizeof b, "%s · %s: %s", teclaTxt(k, q, sizeof q), i18n("Segurar"), fazTxt(k, 1, d, sizeof d));
      if (y + h > t0 && y < fim) {
        botaoTecla(k, x + 34.0f * U, y + h * 0.5f, 28.0f * U);
        T(cabe(16, 13, 1, fazTxt(k, 0, d, sizeof d), w - 120.0f * U), fazTxt(k, 0, d, sizeof d), x + 66.0f * U, y + 10.0f * U, w - 120.0f * U, muda || mudaS ? cAcT : C1);
        T(cabe(14, 11, 0, b, w - 104.0f * U), b, x + 66.0f * U, y + 33.0f * U, w - 104.0f * U, C3);
        IC("aj_chevron-right", x + w - 32.0f * U, y + h * 0.5f - 8.0f * U, 16.0f * U, C3);
      }
      item(I_LINHA + i * 2, l);
    } else {
      GfxRect a = { x + 236.0f * U, y, w - 520.0f * U, h }, b = { x + w - 280.0f * U, y, 264.0f * U, h };
      const char *s;
      if (emFoco(I_LINHA + i * 2) || emFoco(I_LINHA + i * 2 + 1)) { GfxRect t = { x + 16.0f * U, y, w - 32.0f * U, h }; gfx_cor(t, ra(t, 13), ac[0], ac[1], ac[2], 0.16f); }
      fundoLinha(I_LINHA + i * 2, a); fundoLinha(I_LINHA + i * 2 + 1, b);
      if (y + h < t0 || y > fim) continue;
      botaoTecla(k, x + 50.0f * U, y + h * 0.5f, 28.0f * U);
      s = teclaTxt(k, q, sizeof q); { TxtEstilo e = cabe(17, 12, 1, s, 144.0f * U); T(e, s, x + 82.0f * U, y + (h - altE(e)) * 0.5f, 148.0f * U, C1); }
      s = fazTxt(k, 0, d, sizeof d); { TxtEstilo e = cabe(17, 12, 1, s, a.w - 44.0f * U); float tw = T(e, s, a.x + 14.0f * U, y + (h - altE(e)) * 0.5f, a.w - 44.0f * U, C1);
        if (muda) gfx_cor((GfxRect){ a.x + 24.0f * U + tw, y + h * 0.5f - 4.0f * U, 8.0f * U, 8.0f * U }, 0.5f, cAcT.r / 255.0f, cAcT.g / 255.0f, cAcT.b / 255.0f, 1.0f); }
      s = fazTxt(k, 1, d, sizeof d); { TxtEstilo e = cabe(16, 12, mudaS, s, b.w - 24.0f * U); T(e, s, b.x + 10.0f * U, y + (h - altE(e)) * 0.5f, b.w - 16.0f * U, mudaS ? cAcT : C3); }
    }
  }
  if (!r->nTeclas) y += P(E(17, 0), i18n("Aperte os botões deste controle em Conferir um botão. Eles aparecem aqui."), x + 28.0f * U, y + 10.0f * U, w - 56.0f * U, C2, 3) + 20.0f * U;
  if (cel()) {
    y += 22.0f * U;
    { float a = y; int n = 0; for (int i = 0; i < bt_n() && n < 3; i++) if (igualServe(i)) n++;
      painel((GfxRect){ x, a, w, (float)(n + 2) * 66.0f * U + 16.0f * U }, 24); y = modos(x + 6.0f * U, a + 8.0f * U, w - 12.0f * U) + 22.0f * U; }
    painel((GfxRect){ x, y, w, 66.0f * U }, 24);
  }
  linha(I_REPOR, x + (cel() ? 6.0f : 16.0f) * U, y + (cel() ? 5.0f : 0.0f) * U, w - (cel() ? 12.0f : 32.0f) * U, 56.0f * U, i18n("Voltar aos botões de fábrica"), NULL, mudadosTxt(bt_mudados(sel, 0), d, sizeof d), "aj_chevron-right");
  y += 76.0f * U;
  rolMax = fmaxf(0.0f, y + rol - fim);
  gfx_sem_recorte(); cy0 = 0; cy1 = LH;
  seguir(t0 + 2.0f, fim - 4.0f);
  pe(i18n("O ponto marca o que você mudou · OK muda · Segure OK: volta ao de fábrica · Setas, OK e Voltar nunca mudam"));
}
static void telaConfere(void) {
  float x = x0(), y0 = topo(i18n("Ajustes › Legacy+ › Botões do controle"), i18n("Conferir um botão")), w, y, h;
  int k = provaTecla, salvo = sel, c = ctx;
  char q[16], d[80];
  if (cel()) w = LW - 2.0f * x;
  else { if (provaRem >= 0) { fotoGrande(provaRem, y0, k); x += 324.0f * U; } w = LW - 48.0f * U - x; }
  y = y0;
  if (provaRem < 0) {
    TxtEstilo t = E(cel() ? 21.0f : 30.0f, 1);
    h = (cel() ? 190.0f : 240.0f) * U;
    painel((GfxRect){ x, y, w, h }, 24);
    IC("aj_gamepad-2", x + w * 0.5f - 22.0f * U, y + 34.0f * U, 44.0f * U, C2);
    PC(t, i18n("Aperte um botão do controle"), x + w * 0.5f, y + 96.0f * U, w - 60.0f * U, C1);
  } else {
    const char *n = teclaTxt(k, q, sizeof q);
    TxtEstilo t = cabe(cel() ? 24.0f : 32.0f, 16, 1, n, w - 140.0f * U), s = E(16, 0), l = E(14, 1);
    float cx = x + 32.0f * U, cw;
    h = (cel() ? 330.0f : 316.0f) * U;
    painel((GfxRect){ x, y, w, h }, 24);
    T(l, i18n("Este botão chegou"), cx, y + 28.0f * U, w - 64.0f * U, C3);
    botaoTecla(k, cx + 28.0f * U, y + 88.0f * U, 50.0f * U);
    T(t, n, cx + 78.0f * U, y + 60.0f * U, w - 140.0f * U, C1);
    T(s, nomeDe(provaRem), cx + 78.0f * U, y + 62.0f * U + altE(t), w - 140.0f * U, C3);
    cw = (w - 64.0f * U - 24.0f * U) / 3.0f;
    sel = provaRem;
    for (int i = 0; i < BT_CTX_N; i++) {
      GfxRect r = cel() ? (GfxRect){ cx, y + (128.0f + (float)i * 44.0f) * U, w - 64.0f * U, 40.0f * U } : (GfxRect){ cx + (float)i * (cw + 12.0f * U), y + 136.0f * U, cw, 74.0f * U };
      const char *f;
      ctx = i; f = fazTxt(k, 0, d, sizeof d);
      sub(r, 14);
      if (cel()) { T(l, lugar(i), r.x + 14.0f * U, r.y + (r.h - altE(l)) * 0.5f, r.w * 0.36f, C3); T(cabe(15, 11, 1, f, r.w * 0.56f), f, r.x + r.w * 0.40f, r.y + (r.h - altE(E(15, 1))) * 0.5f, r.w * 0.58f, C1); }
      else { T(l, lugar(i), r.x + 16.0f * U, r.y + 12.0f * U, r.w - 32.0f * U, C3); T(cabe(17, 12, 1, f, r.w - 32.0f * U), f, r.x + 16.0f * U, r.y + 36.0f * U, r.w - 32.0f * U, C1); }
    }
    sel = salvo; ctx = c;
    botao(I_MUDAR, cx, y + h - 66.0f * U, 0, 46, cel() ? i18n("Mudar este botão") : i18n("OK muda este botão"), "aj_pencil", 1);
  }
  y += h + 18.0f * U;
  { TxtEstilo t = E(17, 1), e = E(cel() ? 14.5f : 16.0f, 0);
    const char *a = i18n("Apertou e nada mudou aqui?"), *b = i18n("A TV ou o aparelho guarda alguns botões para si: Início, Ligar, Assistente, Entrada e os de Netflix ou YouTube. Nenhum app pode mudar esses.");
    h = altE(t) + altP(e, b, w - 60.0f * U, 5) + 46.0f * U;
    painel((GfxRect){ x, y, w, h }, 24);
    T(t, a, x + 30.0f * U, y + 18.0f * U, w - 60.0f * U, C1); P(e, b, x + 30.0f * U, y + 24.0f * U + altE(t), w - 60.0f * U, C3, 5); }
  pe(i18n("Aperte qualquer botão para testar · Voltar sai"));
}
static void capa(const char *url, GfxRect r, float raio, float a) {
  GLuint t = url && url[0] ? tex_obter_larg(url, r.w) : 0;
  if (!t) { gfx_cor(r, raio, 1, 1, 1, 0.07f * a); return; }
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(r, t, GFX_CARD, 0, 0, 0, raio, 0, 0, 0, a);
  gfx_card_forcar_cover_atual = 0.0f; gfx_tex_aspect_atual = 0.0f;
}
// What the job looks like: a picture from the person's own catalogue with it on top.
static void previa(int a, GfxRect r) {
  const CatItem *c = cat_n() ? cat_item(0) : NULL;
  TxtEstilo e = E(19, 1);
  const char *n = i18n(bt_acao_nome(a));
  float w = fminf(larg(e, n), r.w - 120.0f * U) + 68.0f * U;
  GfxRect p = { r.x + (r.w - w) * 0.5f, r.y + (r.h - 50.0f * U) * 0.5f, w, 50.0f * U };
  capa(c ? (c->backdrop[0] ? c->backdrop : c->poster) : NULL, r, ra(r, 16), 1.0f);
  gfx_cor(r, ra(r, 16), 0, 0, 0, 0.38f);
  if (a == BA_CONTINUAR) {
    float cw = (r.w - 60.0f * U) / 6.0f;
    p.y = r.y + 40.0f * U;
    for (int i = 0; i < 6; i++) { const CatItem *q = i < cat_n() ? cat_item(i) : NULL; GfxRect z = { r.x + 15.0f * U + (float)i * (cw + 6.0f * U), r.y + r.h - cw * 1.5f - 16.0f * U, cw, cw * 1.5f }; capa(q ? q->poster : NULL, z, ra(z, 8), 1.0f); if (!i) gfx_anel_fora(z, ra(z, 8), 2.0f, 3.0f, 1, 1, 1, 1.0f); }
  }
  gfx_cor(p, 0.5f, 0.05f, 0.055f, 0.075f, 0.86f); gfx_vidro_aro(p, 0.5f, 1.5f, 1, 1, 1, 0.24f);
  IC(bt_acao_icone(a), p.x + 18.0f * U, p.y + 15.0f * U, 20.0f * U, C1);
  T(e, n, p.x + 48.0f * U, p.y + (p.h - altE(e)) * 0.5f, w - 64.0f * U, C1);
}
static void telaTrabalho(void) {
  char cima[260], q[16], tit[80];
  float x = x0(), y0, fim = cel() ? LH : LH - 56.0f * U, w, y, h = (cel() ? 58.0f : 51.0f) * U, t0;
  int agora = bt_job(sel, ctx, tecla, segurar), vista = foco >= I_ACAO && foco < I_ACAO + BA_N ? foco - I_ACAO : agora;
  snprintf(cima, sizeof cima, "%s › %s", nomeDe(sel), lugar(ctx));
  snprintf(tit, sizeof tit, "%s", teclaTxt(tecla, q, sizeof q));
  y0 = topo(cima, tit);
  w = cel() ? LW - 2.0f * x : 500.0f * U;
  if (!cel()) painel((GfxRect){ x, y0, w, fim - y0 }, 24);
  y = y0 + (cel() ? 0.0f : 14.0f) * U;
  { float a = x + (cel() ? 0.0f : 18.0f) * U; a += pilula(I_CURTO, a, y, i18n("Toque"), !segurar) + 8.0f * U; pilula(I_LONGO, a, y, i18n("Segurar"), segurar); }
  y += 48.0f * U; t0 = y; y -= rol; fim -= cel() ? 0.0f : 10.0f * U;
  gfx_recorte(0, t0 - 2.0f, LW, fim - t0 + 2.0f); cy0 = t0; cy1 = fim;
  for (int a = 0; a < BA_N; a++) {
    GfxRect r = { x + (cel() ? 0.0f : 12.0f) * U, y, w - (cel() ? 0.0f : 24.0f) * U, h };
    const char *n = i18n(bt_acao_nome(a));
    TxtEstilo e = cabe(cel() ? 16.0f : 17.0f, 12, 1, n, r.w - 96.0f * U);
    if (!bt_acao_serve(a, ctx, tecla) || (segurar && a == BA_NADA)) continue;
    y += h;
    fundoLinha(I_ACAO + a, r);
    if (r.y + h < t0 || r.y > fim) continue;
    IC(bt_acao_icone(a), r.x + 14.0f * U, r.y + h * 0.5f - 9.0f * U, 18.0f * U, C1);
    if (cel()) { TxtEstilo s = cabe(13.5f, 10, 0, i18n(bt_acao_sobre(a)), r.w - 90.0f * U); T(e, n, r.x + 46.0f * U, r.y + 9.0f * U, r.w - 90.0f * U, C1); T(s, i18n(bt_acao_sobre(a)), r.x + 46.0f * U, r.y + 32.0f * U, r.w - 90.0f * U, C3); }
    else T(e, n, r.x + 46.0f * U, r.y + (h - altE(e)) * 0.5f, r.w - 90.0f * U, C1);
    if (a == agora) IC("aj_check", r.x + r.w - 34.0f * U, r.y + h * 0.5f - 9.0f * U, 18.0f * U, cAcT);
  }
  rolMax = fmaxf(0.0f, y + rol + 16.0f * U - fim);
  gfx_sem_recorte(); cy0 = 0; cy1 = LH;
  seguir(t0 + 2.0f, fim - 4.0f);
  if (!cel()) {
    float xx = 572.0f * U, ww = LW - 48.0f * U - xx, yy;
    int p = bt_acao_padrao(tecla, ctx), mostra = vista == BA_PADRAO && !segurar && p > 0 ? p : vista;
    GfxRect r = { xx + 20.0f * U, y0 + 20.0f * U, ww - 40.0f * U, (ww - 40.0f * U) * 9.0f / 16.0f };
    TxtEstilo t = cabe(23, 15, 1, i18n(bt_acao_nome(mostra)), r.w), e = E(16, 0), k = E(15, 1);
    painel((GfxRect){ xx, y0, ww, LH - 56.0f * U - y0 }, 24);
    previa(mostra, r);
    yy = r.y + r.h + 16.0f * U;
    T(t, i18n(bt_acao_nome(mostra)), r.x, yy, r.w, C1); yy += altE(t) + 6.0f * U;
    yy += P(e, i18n(bt_acao_sobre(mostra)), r.x, yy, r.w, C2, 2) + 10.0f * U;
    snprintf(cima, sizeof cima, "%s: %s", i18n("De fábrica"), segurar ? "–" : i18n(p < 0 ? "Como sempre" : bt_acao_nome(p)));
    T(k, cima, r.x, yy, r.w, C3); yy += altE(k) + 4.0f * U;
    { char l[300]; int n = 0;
      l[0] = 0;
      for (int i = 0; i < bt_n(); i++) if (bt_dono(i) == bt_dono(sel) && aparece(i)) { size_t z = strlen(l); snprintf(l + z, sizeof l - z, "%s%s", n++ ? ", " : "", nomeDe(i)); }
      snprintf(cima, sizeof cima, i18n("Vale para: %s"), l);
      T(k, cima, r.x, yy, r.w, C3); }
  }
  pe(i18n("OK escolhe · Voltar sai sem mudar"));
}
static void telaRepor(void) {
  float w = cel() ? LW - 2.0f * x0() : 620.0f * U, x = (LW - w) * 0.5f, pad = (cel() ? 18.0f : 26.0f) * U, y, h, tw = w - 2.0f * pad;
  char a[200], m[60], q[16];
  int so = volta == F_REMOTO && tecla > 0 && bt_mudados(sel, tecla) > 0;
  const char *s = i18n("Os botões voltam a fazer o que sempre fizeram. Filmes, listas e outros ajustes ficam como estão."), *l = i18n("Setas, OK e Voltar nunca mudam: você sempre consegue chegar aqui.");
  TxtEstilo t = cabe(cel() ? 22.0f : 27.0f, 15, 1, i18n("Voltar aos botões de fábrica"), tw), e = E(16, 0);
  h = pad * 2.0f + altE(t) + 10.0f * U + altP(e, s, tw, 4) + 14.0f * U + (float)(3 + so) * 60.0f * U + 14.0f * U + altP(e, l, tw - 40.0f * U, 3) + 26.0f * U;
  y = fmaxf(10.0f * U, (LH - h) * 0.5f);
  painel((GfxRect){ x, y, w, h }, 24);
  y += pad;
  T(t, i18n("Voltar aos botões de fábrica"), x + pad, y, tw, C1); y += altE(t) + 10.0f * U;
  y += P(e, s, x + pad, y, tw, C3, 4) + 14.0f * U;
  if (so) { snprintf(a, sizeof a, i18n("Só o botão: %s"), teclaTxt(tecla, q, sizeof q)); linha(I_SO_TECLA, x + pad - 14.0f * U, y, tw + 28.0f * U, 60.0f * U, a, NULL, mudadosTxt(bt_mudados(sel, tecla), m, sizeof m), NULL); y += 60.0f * U; }
  snprintf(a, sizeof a, i18n("Só este: %s"), nomeDe(sel));
  linha(I_SO_ESTE, x + pad - 14.0f * U, y, tw + 28.0f * U, 60.0f * U, a, NULL, mudadosTxt(bt_mudados(sel, 0), m, sizeof m), NULL); y += 60.0f * U;
  linha(I_TODOS, x + pad - 14.0f * U, y, tw + 28.0f * U, 60.0f * U, i18n("Todos os controles"), NULL, mudadosTxt(bt_mudados(-1, 0), m, sizeof m), NULL); y += 60.0f * U;
  linha(I_CANCELAR, x + pad - 14.0f * U, y, tw + 28.0f * U, 60.0f * U, i18n("Cancelar"), NULL, NULL, NULL); y += 60.0f * U + 14.0f * U;
  { GfxRect r = { x + pad, y, tw, altP(e, l, tw - 40.0f * U, 3) + 26.0f * U }; sub(r, 14); P(e, l, r.x + 20.0f * U, r.y + 13.0f * U, tw - 40.0f * U, C2, 3); }
}
static int rolar(const PonteiroRolagem *e) {
  if (e->fase == PONT_ROL_INICIO) return e->eixoY && rolMax > 0.0f;
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    float antes = rol;
    rol = anim_clamp(rol - e->delta / laEsc(), 0.0f, rolMax);
    return !(e->fase == PONT_ROL_INERCIA && fabsf(rol - antes) < 0.01f);
  }
  return 0;
}
// OK held on a button of the list: that button goes back to its default, there and then.
static void okSegurado(void) {
  const BtRemoto *r = bt_remoto(bt_dono(sel));
  int i = (foco - I_LINHA) / 2;
  if (!okEm || SDL_GetTicks() - okEm < BT_SEGURAR_MS) return;
  okEm = 0;
  if (fase == F_REMOTO && foco >= I_LINHA && r && i < r->nTeclas) bt_definir(sel, ctx, r->teclas[i], (foco - I_LINHA) & 1, BA_PADRAO);
}
void botoesui_desenhar(Uint32 agora) {
  float ant;
  (void)agora;
  if (fase == F_FECHADO) return;
  okSegurado();
  U = cel() ? 3.0f / 1.75f : 1.5f;
  cores();
  ant = gfx_escala();
  gfx_escala_sair(laEsc());
  nIt = 0; itFase = fase; cy0 = 0; cy1 = LH; rolMax = 0;
  ponteiro_camada();
  ponteiro_alvo(0, 0, LW, LH, NULL, NULL, 0, 0);
  ponteiro_rolagem(rolar);
  fundo();
  switch (fase) {
    case F_LISTA: telaLista(); break;
    case F_REMOTO: telaRemoto(); break;
    case F_CONFERE: telaConfere(); break;
    case F_TRABALHO: telaTrabalho(); break;
    default: telaRepor(); break;
  }
  if (rol > rolMax) rol = rolMax;
  gfx_escala_sair(ant);
}

// --- actions and keys ----------------------------------------------------------------
static int linhaDa(int k) { const BtRemoto *r = bt_remoto(bt_dono(sel)); for (int i = 0; r && i < r->nTeclas; i++) if (r->teclas[i] == k) return i; return 0; }
static void aoRemoto(void) { irPara(F_REMOTO, I_LINHA + linhaDa(tecla) * 2 + (cel() ? 0 : segurar)); }
static void ativar(int id) {
  if (id >= I_LINHA) {
    const BtRemoto *r = bt_remoto(bt_dono(sel));
    int i = (id - I_LINHA) / 2;
    if (!r || i >= r->nTeclas) return;
    tecla = r->teclas[i]; segurar = (id - I_LINHA) & 1;
    irPara(F_TRABALHO, I_ACAO + bt_job(sel, ctx, tecla, segurar));
    return;
  }
  if (id >= I_ACAO) { bt_definir(sel, ctx, tecla, segurar, id - I_ACAO); aoRemoto(); return; }
  if (id >= I_IGUAL) { const BtRemoto *r = bt_remoto(id - I_IGUAL); if (r) bt_modo(sel, BT_IGUAL, r->nome); return; }
  if (id >= I_REM) { sel = id - I_REM; tecla = 0; segurar = 0; ctx = BT_PLAYER; irPara(F_REMOTO, I_LINHA); return; }
  if (id >= I_ABA) { ctx = id - I_ABA; return; }
  switch (id) {
    case I_VOLTAR: { SDL_Event e; SDL_zero(e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_AC_BACK; botoesui_evento(&e); return; }
    case I_CONFERE: provaRem = -1; irPara(F_CONFERE, I_MUDAR); return;
    case I_REPOR: volta = fase; irPara(F_REPOR, I_SO_ESTE); return;
    case I_MUDAR: if (provaRem < 0) return; sel = provaRem; tecla = provaTecla; segurar = 0; aoRemoto(); return;
    case I_PROPRIO: bt_modo(sel, BT_PROPRIO, NULL); return;
    case I_BAIXO: ajustes_definir_baixo_depois(!ajustes_baixo_depois()); return;
    case I_BASICO: bt_modo(sel, BT_BASICO, NULL); return;
    case I_CURTO: case I_LONGO: segurar = id == I_LONGO; rol = 0.0f; return;
    case I_SO_TECLA: bt_repor(sel, tecla); break;
    case I_SO_ESTE: bt_repor(sel, 0); break;
    case I_TODOS: bt_repor(-1, 0); break;
    case I_CANCELAR: break;
    default: return;
  }
  if (volta == F_REMOTO) aoRemoto(); else irPara(F_LISTA, I_REPOR);
}
void botoesui_evento(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  if (ok && e->type == SDL_KEYUP) { int era = okEm != 0; okEm = 0; if (era && fase == F_REMOTO && itFase == fase) ativar(foco); return; }
  if (fase == F_FECHADO || e->type != SDL_KEYDOWN) return;
  if (nv_tecla_voltar(e)) {
    if (e->key.repeat) return;
    if (fase == F_LISTA) fase = F_FECHADO;
    else if (fase == F_REMOTO) irPara(F_LISTA, I_REM + sel);
    else if (fase == F_CONFERE) irPara(F_LISTA, I_CONFERE);
    else if (fase == F_TRABALHO) aoRemoto();
    else if (volta == F_REMOTO) irPara(F_REMOTO, I_REPOR);
    else irPara(F_LISTA, I_REPOR);
    return;
  }
  if (ok) {
    if (e->key.repeat) okSegurado();
    else if (itFase == fase) { if (fase == F_REMOTO && foco >= I_LINHA) { okEm = SDL_GetTicks(); if (!okEm) okEm = 1; } else ativar(foco); }
    return;
  }
  okEm = 0;
  if (k == SDLK_UP) navegar(0, -1);
  else if (k == SDLK_DOWN) navegar(0, 1);
  else if (k == SDLK_LEFT) navegar(-1, 0);
  else if (k == SDLK_RIGHT) navegar(1, 0);
}
