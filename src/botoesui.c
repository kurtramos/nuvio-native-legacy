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
static float laEsc(void) { return cel() ? escala_min(1.75f) : 1.0f; }
#define LW (NV_LAYOUT_REAL_W / laEsc())
#define LH (NV_LAYOUT_REAL_H / laEsc())
#define TOQUE_MIN 132.0f
static float U = 1.5f;
enum { F_FECHADO = 0, F_LISTA, F_REMOTO, F_CONFERE, F_TRABALHO, F_REPOR };
enum { I_VOLTAR = 1, I_CONFERE, I_REPOR, I_MUDAR, I_SO_TECLA, I_SO_ESTE, I_TODOS, I_CANCELAR, I_PROPRIO, I_BASICO, I_CURTO, I_LONGO,
       I_ABA = 20, I_REM = 30, I_IGUAL = 50, I_ACAO = 70, I_LINHA = 120 };
static int fase, foco, volta;        // volta = the page the reset question came from
static int sel, ctx, tecla, segurar; // the remote, the place, the button and press/hold being looked at
static int usado = -1, provaRem = -1, provaTecla;
static float rol, rolMax;
#define PK_PARADO 0
#define PK_ITENS 110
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
static int teclado(const char *n) { return strstr(n, "eyboard") || strstr(n, "Composite"); }
static const char *nomeDe(int i) {
  const BtRemoto *r = bt_remoto(i);
  if (!r) return "";
  if (globo(i)) return i18n("Controle da Globe");
  if (strstr(r->nome, "cec")) return i18n("Controle da TV, pelo HDMI");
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
void botoesui_abrir(void) { sel = usado >= 0 ? usado : 0; ctx = BT_PLAYER; provaRem = -1; irPara(F_LISTA, bt_n() ? I_REM + sel : I_CONFERE); }
void botoesui_fechar(void) { fase = F_FECHADO; }

// --- drawing ------------------------------------------------------------------------
static const float CORES[4][3] = { { 0.85f, 0.25f, 0.29f }, { 0.15f, 0.54f, 0.35f }, { 0.93f, 0.82f, 0.17f }, { 0.23f, 0.45f, 0.77f } };
static const char *iconeTecla(int k) {
  switch (k) {
    case 82: return "aj_menu"; case 172: return "aj_tv-minimal-play"; case 165: return "aj_info"; case 174: return "aj_bookmark"; case 170: case 232: return "aj_tv";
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
  if (!ic) { r.x -= d * 0.2f; r.w = d * 1.4f; }
  gfx_cor(r, 0.5f, 0.95f, 0.945f, 0.925f, 1.0f);
  if (ic) IC(ic, cx - d * 0.29f, cy - d * 0.29f, d * 0.58f, PRETO);
  else { char q[16]; const char *t = k == BT_NUM ? "1–9" : bt_tecla_nome(k, q, sizeof q); TxtEstilo e = cabe(13, 9, 1, t, r.w - 4.0f * U); TC(e, t, cx, cy - altE(e) * 0.5f, r.w, PRETO); }
}
static const char *teclaTxt(int k, char *d, size_t n) { return i18n(bt_tecla_nome(k, d, n)); }

// The white Globe remote, `h` tall. `k` = the button to light up.
static void desenharGlobe(float x, float y, float h, int k) {
  static const Cor PR = { 35, 38, 44 };
  static const struct { short x, y, d, k; const char *ic; } B[] = {
    { 38, 36, 32, 0, "aj_power" }, { 142, 36, 32, 165, "aj_info" }, { 38, 126, 32, 0, "aj_arrow-left" }, { 142, 126, 32, 0, "aj_house" },
    { 38, 290, 32, 0, "aj_volume-1" }, { 90, 296, 32, 0, "aj_mic" }, { 142, 290, 32, 0, "aj_volume-2" }, { 38, 338, 34, 232, "aj_tv" }, { 90, 338, 34, 85, "aj_play" },
    { 142, 338, 34, 82, "aj_menu" }, { 38, 514, 34, 130, "aj_circle-dot" }, { 142, 514, 34, 86, "aj_square" } };
  float u = h / 650.0f, w = 180.0f * u;
  GfxRect c = { x, y, w, h };
  int grande = h > 200.0f * U;
  gfx_cor(c, 26.0f / 180.0f, 0.955f, 0.945f, 0.92f, 1.0f);
#define RODA(X, Y, D, R_, G_, B_, ACESA) do { GfxRect q_ = { x + ((X) - (D) * 0.5f) * u, y + ((Y) - (D) * 0.5f) * u, (D) * u, (D) * u }; \
    gfx_cor(q_, 0.5f, R_, G_, B_, 1.0f); if (grande) gfx_anel(q_, 0.5f, 1.2f, 0, 0, 0, 0.18f); \
    if (ACESA) gfx_anel_fora(q_, 0.5f, 4.0f, 4.0f, ac[0], ac[1], ac[2], 1.0f); } while (0)
  RODA(90, 204, 132, 0.985f, 0.98f, 0.965f, 0); RODA(90, 204, 60, 0.985f, 0.98f, 0.965f, 0);
  for (int i = 0; i < 4; i++) RODA(38.0f + i * 34.7f, 82, 29, CORES[i][0], CORES[i][1], CORES[i][2], k == 183 + i);
  for (size_t i = 0; i < sizeof B / sizeof *B; i++) {
    int acesa = k && (B[i].k == k || (B[i].k == 232 && k == 170));
    RODA(B[i].x, B[i].y, B[i].d, 0.985f, 0.98f, 0.965f, acesa);
    if (grande) IC(B[i].ic, x + (B[i].x - 8.0f) * u, y + (B[i].y - 8.0f) * u, 16.0f * u, PR);
  }
  for (int i = 0; i < 10; i++) {
    float bx = i == 9 ? 90.0f : 38.0f + 52.0f * (float)(i % 3), by = i == 9 ? 514.0f : 382.0f + 44.0f * (float)(i / 3);
    RODA(bx, by, 34, 0.985f, 0.98f, 0.965f, k == BT_NUM);
    if (grande) { char t[2] = { (char)(i == 9 ? '0' : '1' + i), 0 }; TxtEstilo e = E(14, 1); TC(e, t, x + bx * u, y + by * u - altE(e) * 0.5f, 60.0f, PR); }
  }
  if (grande) {
    TxtEstilo e = E(16, 1);
    TC(e, "OK", x + 90.0f * u, y + 204.0f * u - altE(e) * 0.5f, 120.0f, PR);
    IC("aj_chevron-up", x + 81.0f * u, y + 145.0f * u, 18.0f * u, PR); IC("aj_chevron-down", x + 81.0f * u, y + 245.0f * u, 18.0f * u, PR);
    IC("aj_chevron-left", x + 31.0f * u, y + 195.0f * u, 18.0f * u, PR); IC("aj_chevron-right", x + 131.0f * u, y + 195.0f * u, 18.0f * u, PR);
  }
#undef RODA
}
static void miniatura(int i, float cx, float cy, float h) {
  const BtRemoto *r = bt_remoto(i);
  if (!r) return;
  if (globo(i)) { desenharGlobe(cx - h * 90.0f / 650.0f, cy - h * 0.5f, h, 0); return; }
  if (teclado(r->nome)) {
    float w = h * 0.86f, a = h * 0.50f, d = (w - 12.0f) / 8.0f;
    GfxRect q = { cx - w * 0.5f, cy - a * 0.5f, w, a };
    gfx_cor(q, 0.14f, 0.13f, 0.14f, 0.17f, 1.0f); gfx_vidro_aro(q, 0.14f, 1.4f, 1, 1, 1, 0.25f);
    for (int k = 0; k < 24; k++) gfx_cor((GfxRect){ q.x + 7.0f + (float)(k % 8) * d, q.y + 7.0f + (float)(k / 8) * (a - 12.0f) / 3.0f, d - 3.0f, (a - 12.0f) / 3.0f - 4.0f }, 0.2f, 1, 1, 1, 0.34f);
    return;
  }
  { GfxRect q = { cx - h * 0.145f, cy - h * 0.5f, h * 0.29f, h };
    gfx_cor(q, 0.26f, 0.13f, 0.14f, 0.17f, 1.0f); gfx_vidro_aro(q, 0.26f, 1.4f, 1, 1, 1, 0.25f);
    gfx_anel((GfxRect){ cx - h * 0.095f, cy - h * 0.40f, h * 0.19f, h * 0.19f }, 0.5f, 2.0f, 1, 1, 1, 0.45f);
    for (int k = 0; k < 4; k++) gfx_cor((GfxRect){ cx - h * 0.09f, cy - h * 0.10f + (float)k * h * 0.10f, h * 0.18f, h * 0.035f }, 0.4f, 1, 1, 1, 0.34f); }
}

static float x0(void) { return cel() ? fmaxf(16.0f * U, (LW - 560.0f * U) * 0.5f) : 48.0f * U; }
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
      { float w = larg(h, hm) + 36.0f * U; GfxRect r = { LW - x - w, 22.0f * U, w, 42.0f * U };
        gfx_cor(r, 0.5f, 0.04f, 0.043f, 0.06f, 0.7f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.14f);
        T(h, hm, r.x + 18.0f * U, r.y + (r.h - altE(h)) * 0.5f, w, C1); } } }
  return 104.0f * U;
}
static void pe(const char *s) { if (!cel()) { TxtEstilo e = cabe(16, 12, 0, s, LW - 2.0f * x0()); T(e, s, x0(), LH - 40.0f * U, LW - 2.0f * x0(), C3); } }
static void fundoLinha(int id, GfxRect r) { if (emFoco(id)) { gfx_cor(r, ra(r, 13), ac[0], ac[1], ac[2], 0.34f); gfx_vidro_aro(r, ra(r, 13), 1.6f, 1, 1, 1, 0.45f); } item(id, r); }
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

static float modos(float x, float y, float w) {
  const BtRemoto *r = bt_remoto(sel);
  float h = (cel() ? 66.0f : 62.0f) * U;
  int n = 0;
  char a[160];
  if (!r) return y;
  radio(I_PROPRIO, x, y, w, h, i18n("Botões próprios"), i18n("Cada botão pode fazer algo diferente aqui."), r->modo == BT_PROPRIO); y += h;
  for (int i = 0; i < bt_n() && n < 3; i++) {
    if (i == sel || (bt_remoto(i)->modo == BT_IGUAL && strcmp(r->igual, bt_remoto(i)->nome))) continue;
    snprintf(a, sizeof a, i18n("Igual a: %s"), nomeDe(i));
    radio(I_IGUAL + i, x, y, w, h, a, i18n("Os dois funcionam como um. Mudou em um, muda no outro."), r->modo == BT_IGUAL && !strcmp(r->igual, bt_remoto(i)->nome));
    y += h; n++;
  }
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
  float x = x0(), y0 = topo(i18n("Ajustes › Legacy+"), i18n("Botões do controle")), w = cel() ? LW - 2.0f * x : 620.0f * U, fim = cel() ? LH : LH - 56.0f * U, y = y0 - rol, h = (cel() ? 84.0f : 88.0f) * U;
  char a[200], m[60];
  int n = bt_n();
  if (!cel() && foco >= I_REM && foco < I_REM + n) sel = foco - I_REM;
  if (sel >= n) sel = 0;
  gfx_recorte(0, y0 - 6.0f, LW, fim - y0 + 6.0f); cy0 = y0; cy1 = fim;
  { float hp = n ? (float)n * h + 20.0f * U : 96.0f * U;
    painel((GfxRect){ x, y, w, hp }, 24);
    if (!n) P(E(17, 0), i18n("Aperte qualquer botão do controle. Ele aparece aqui sozinho."), x + 24.0f * U, y + 24.0f * U, w - 48.0f * U, C2, 3);
    for (int i = 0; i < n; i++) {
      GfxRect r = { x + 10.0f * U, y + 10.0f * U + (float)i * h, w - 20.0f * U, h };
      TxtEstilo e1, e2 = E(cel() ? 13.5f : 15.0f, 0), g = E(cel() ? 12.5f : 14.0f, 1);
      float tx = r.x + 84.0f * U, lim = r.w - 84.0f * U - 36.0f * U, sw = usado == i ? larg(g, i18n("Em uso")) + 18.0f * U : 0.0f, h2, y1;
      fundoLinha(I_REM + i, r);
      miniatura(i, r.x + 44.0f * U, r.y + h * 0.5f, h - 16.0f * U);
      sobreRemoto(i, a, sizeof a);
      e1 = cabe(cel() ? 17.0f : 19.0f, 13, 1, nomeDe(i), lim - sw - 10.0f * U);
      h2 = altP(e2, a, lim, 2); y1 = r.y + (h - altE(e1) - h2) * 0.5f;
      { float tw = T(e1, nomeDe(i), tx, y1, lim - sw - 10.0f * U, C1);
        if (sw > 0.0f) { GfxRect q = { tx + tw + 10.0f * U, y1 + (altE(e1) - 22.0f * U) * 0.5f, sw, 22.0f * U }; gfx_cor(q, 0.36f, 0.15f, 0.69f, 0.42f, 1.0f); T(g, i18n("Em uso"), q.x + 9.0f * U, q.y + (q.h - altE(g)) * 0.5f, sw, C1); } }
      P(e2, a, tx, y1 + altE(e1), lim, C3, 2);
      IC("aj_chevron-right", r.x + r.w - 30.0f * U, r.y + h * 0.5f - 9.0f * U, 18.0f * U, C3);
    }
    y += hp + 14.0f * U; }
  { float hl = 56.0f * U, hp = 2.0f * hl + 16.0f * U;
    painel((GfxRect){ x, y, w, hp }, 24);
    linha(I_CONFERE, x + 10.0f * U, y + 8.0f * U, w - 20.0f * U, hl, i18n("Conferir um botão"), cel() ? i18n("Aperte e veja qual chegou") : NULL, cel() ? NULL : i18n("Aperte e veja qual chegou"), "aj_chevron-right");
    linha(I_REPOR, x + 10.0f * U, y + 8.0f * U + hl, w - 20.0f * U, hl, i18n("Voltar aos botões de fábrica"), NULL, mudadosTxt(bt_mudados(-1, 0), m, sizeof m), "aj_chevron-right");
    y += hp + 12.0f * U; }
  y += P(E(15, 0), cel() ? i18n("Ligue um controle ou teclado a este aparelho e aperte um botão. Ele aparece aqui.") : i18n("Um controle novo aparece aqui no primeiro botão que você apertar."), x + 12.0f * U, y, w - 24.0f * U, C3, 3);
  rolMax = fmaxf(0.0f, y + rol + 16.0f * U - fim);
  gfx_sem_recorte(); cy0 = 0; cy1 = LH;
  seguir(y0 + 2.0f, fim - 4.0f);
  if (!cel() && n) {
    float xx = 692.0f * U, ww = LW - 48.0f * U - xx, k = 0;
    TxtEstilo e = cabe(23, 16, 1, nomeDe(sel), ww - 150.0f * U);
    for (int i = 0, j = 0; i < n && j < 3; i++) if (i != sel && !(bt_remoto(i)->modo == BT_IGUAL && strcmp(bt_remoto(sel)->igual, bt_remoto(i)->nome))) { k++; j++; }
    painel((GfxRect){ xx, y0, ww, 150.0f * U + (k + 2.0f) * 62.0f * U }, 24);
    miniatura(sel, xx + 64.0f * U, y0 + 72.0f * U, 108.0f * U);
    T(e, nomeDe(sel), xx + 120.0f * U, y0 + 30.0f * U, ww - 150.0f * U, C1);
    P(E(16, 0), i18n(strstr(bt_remoto(sel)->nome, "cec") ? "Chega ao aparelho pelo cabo HDMI: só parte dos botões passa." : "OK abre os botões deste controle."), xx + 120.0f * U, y0 + 36.0f * U + altE(e), ww - 150.0f * U, C3, 3);
    modos(xx + 12.0f * U, y0 + 138.0f * U, ww - 24.0f * U);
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
    if (globo(sel) || globo(bt_dono(sel))) { desenharGlobe(x + 72.0f * U, y0, LH - y0 - 56.0f * U, tecla); x += 324.0f * U; }
    w = LW - 48.0f * U - x;
    painel((GfxRect){ x, y0, w, fim - y0 }, 24);
    T(E(16, 0), i18n("O que os botões fazem em:"), x + 28.0f * U, y0 + 28.0f * U, w * 0.45f, C3);
    abas(x + w - 24.0f * U, y0 + 20.0f * U, 1);
    y0 += 68.0f * U;
    { TxtEstilo e = E(14, 1); T(e, i18n("Botão"), x + 82.0f * U, y0, 150.0f * U, C3); T(e, i18n("Toque"), x + 250.0f * U, y0, 200.0f * U, C3); T(e, i18n("Segurar"), x + w - 270.0f * U, y0, 240.0f * U, C3); y0 += altE(e) + 6.0f * U; }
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
    { float a = y; int n = 0; for (int i = 0; i < bt_n() && n < 3; i++) if (i != sel && !(bt_remoto(i)->modo == BT_IGUAL && strcmp(bt_remoto(sel)->igual, bt_remoto(i)->nome))) n++;
      painel((GfxRect){ x, a, w, (float)(n + 2) * 66.0f * U + 16.0f * U }, 24); y = modos(x + 6.0f * U, a + 8.0f * U, w - 12.0f * U) + 22.0f * U; }
    painel((GfxRect){ x, y, w, 66.0f * U }, 24);
  }
  linha(I_REPOR, x + (cel() ? 6.0f : 16.0f) * U, y + (cel() ? 5.0f : 0.0f) * U, w - (cel() ? 12.0f : 32.0f) * U, 56.0f * U, i18n("Voltar aos botões de fábrica"), NULL, mudadosTxt(bt_mudados(sel, 0), d, sizeof d), "aj_chevron-right");
  y += 76.0f * U;
  rolMax = fmaxf(0.0f, y + rol - fim);
  gfx_sem_recorte(); cy0 = 0; cy1 = LH;
  seguir(t0 + 2.0f, fim - 4.0f);
  pe(i18n("OK muda · Setas, OK e Voltar nunca mudam · O ponto marca o que você mudou"));
}
static void telaConfere(void) {
  float x = x0(), y0 = topo(i18n("Ajustes › Legacy+ › Botões do controle"), i18n("Conferir um botão")), w, y, h;
  int g = provaRem >= 0 && globo(provaRem), k = provaTecla, salvo = sel, c = ctx;
  char q[16], d[80];
  if (cel()) w = LW - 2.0f * x;
  else { if (g) { desenharGlobe(x + 72.0f * U, y0, LH - y0 - 56.0f * U, k); x += 324.0f * U; } w = LW - 48.0f * U - x; }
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
    T(k, cima, r.x, yy, r.w, C3);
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
void botoesui_desenhar(Uint32 agora) {
  float ant;
  (void)agora;
  if (fase == F_FECHADO) return;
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
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { if (!e->key.repeat && itFase == fase) ativar(foco); return; }
  if (k == SDLK_UP) navegar(0, -1);
  else if (k == SDLK_DOWN) navegar(0, 1);
  else if (k == SDLK_LEFT) navegar(-1, 0);
  else if (k == SDLK_RIGHT) navegar(1, 0);
}
