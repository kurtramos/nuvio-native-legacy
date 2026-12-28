#include "layout.h"
#include <math.h>
#include <stdlib.h>

float layout_toque_fator_dp(float dp) {
  // A phone (up to 420 dp) keeps its size. From there to 600 dp, a car screen or a small tablet, the
  // page grows from 360 to 580 dp, close to the real thing. Above that it stops: never tiny.
  float v = dp <= 420.0f ? 360.0f : dp >= 600.0f ? 580.0f : 360.0f + (dp - 420.0f) * 220.0f / 180.0f;
  return 360.0f / v;
}
float layout_toque_fator(void) {
#ifdef NV_TOUCH_UI
  static float k = 0.0f;
  if (k <= 0.0f) { const char *e = getenv("NUVIO_TELA_DP"); k = layout_toque_fator_dp(e ? (float)atof(e) : 0.0f); }
  return k;
#else
  return 1.0f;
#endif
}

int layout_modo_resolver(int preferencia, int automaticoMobile) {
  if (preferencia == 0) return 0;
  if (preferencia == 1) return 1;
  return automaticoMobile != 0;
}


#ifdef NV_TOUCH_UI
float nv_layout_w = NV_TELA_BASE_W;
float nv_layout_h = NV_TELA_BASE_H;
float nv_layout_tela_h = NV_TELA_BASE_H;
static float rodapePedido, rodape;
static int telaW = (int)NV_TELA_BASE_W;
static int telaH = (int)NV_TELA_BASE_H;
static int modoMobile;
#ifdef NV_DESKTOP_UI
static int janelaW = NV_DESKTOP_WINDOW_W, janelaH = NV_DESKTOP_WINDOW_H;
float nv_desktop_sidebar = NV_DESKTOP_SIDEBAR_W;
Uint32 nv_desktop_wheel_until;
int nv_desktop_scroll_active;
#endif
float nv_inset_e, nv_inset_t, nv_inset_d, nv_inset_b;
static float insetFr[4];

static void layoutAtualizar(void) {
#ifdef NV_DESKTOP_UI
  modoMobile = janelaW < NV_DESKTOP_BREAKPOINT;
  if (!modoMobile) {
    // One uniform transform: fit the 1920x1080 design, extend the other axis.
    float scale = layout_window_units(janelaW,janelaH);
    nv_layout_w = janelaW * scale;
    nv_layout_tela_h = janelaH * scale;
  } else
#endif
  if (modoMobile) {
    float shortEdge = (float)(telaW < telaH ? telaW : telaH);
    nv_layout_w = NV_TELA_BASE_H * (float)telaW / shortEdge;
    nv_layout_tela_h = NV_TELA_BASE_H * (float)telaH / shortEdge;
  } else {
    nv_layout_w = NV_TELA_BASE_W;
    nv_layout_tela_h = NV_TELA_BASE_H;
  }
  // As paginas escolhem o desenho "em pe" por altura > largura: a faixa so entra quando o que sobra
  // continua em pe com folga.
  rodape = modoMobile && rodapePedido > 0.0f && nv_layout_tela_h - rodapePedido >= nv_layout_w * 1.08f
           ? rodapePedido : 0.0f;
  nv_layout_h = nv_layout_tela_h - rodape;
  nv_inset_e = insetFr[0] * nv_layout_w;
  nv_inset_t = insetFr[1] * nv_layout_tela_h;
  nv_inset_d = insetFr[2] * nv_layout_w;
  // A faixa do rodape ja cobre a borda de baixo.
  nv_inset_b = insetFr[3] * nv_layout_tela_h - rodape;
  if (nv_inset_b < 0.0f) nv_inset_b = 0.0f;
}

void layout_insets_definir(float e, float t, float d, float b) {
  insetFr[0] = e; insetFr[1] = t; insetFr[2] = d; insetFr[3] = b;
  layoutAtualizar();
}

float layout_rodape_definir(float h) {
  if (h != rodapePedido) { rodapePedido = h > 0.0f ? h : 0.0f; layoutAtualizar(); }
  return rodape;
}
float layout_rodape(void) { return rodape; }

void layout_tela_definir(int width, int height) {
  if (width > 0 && height > 0) {
    telaW = width;
    telaH = height;
    layoutAtualizar();
  }
}

void layout_janela_definir(int width, int height) {
#ifdef NV_DESKTOP_UI
  if (width > 0 && height > 0) { janelaW = width; janelaH = height; layoutAtualizar(); }
#else
  (void)width; (void)height;
#endif
}

void layout_modo_definir(int mobile) {
  modoMobile = mobile != 0;
  layoutAtualizar();
}
int layout_modo_mobile(void) { return modoMobile; }
#else
void layout_janela_definir(int width, int height) { (void)width; (void)height; }
void layout_tela_definir(int width, int height) { (void)width; (void)height; }
void layout_modo_definir(int mobile) { (void)mobile; }
int layout_modo_mobile(void) { return 0; }
void layout_insets_definir(float e, float t, float d, float b) { (void)e; (void)t; (void)d; (void)b; }
float layout_rodape_definir(float h) { (void)h; return 0.0f; }
float layout_rodape(void) { return 0.0f; }
#endif

