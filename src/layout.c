#include "layout.h"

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

static void layoutAtualizar(void) {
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

void layout_modo_definir(int mobile) {
  modoMobile = mobile != 0;
  layoutAtualizar();
}
int layout_modo_mobile(void) { return modoMobile; }
#else
void layout_tela_definir(int width, int height) { (void)width; (void)height; }
void layout_modo_definir(int mobile) { (void)mobile; }
int layout_modo_mobile(void) { return 0; }
float layout_rodape_definir(float h) { (void)h; return 0.0f; }
float layout_rodape(void) { return 0.0f; }
#endif

