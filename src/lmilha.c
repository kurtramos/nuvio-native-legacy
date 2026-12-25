// Ver lmilha.h.
#include "lmilha.h"
#include "lmusica.h"
#include "legacytube.h"
#include "gfx.h"
#include "text.h"
#include "tex_cache.h"
#include "ilha.h"
#include "ajustes.h"
#include "idioma.h"
#include "ponteiro.h"
#include "layout.h"
#include <stdio.h>
#include <string.h>

static int visivel;
static float barraFim;
void lmilha_definir(int v, float fim) { visivel = v; barraFim = fim; }

static void ptPausa(int a, int b) { (void)a; (void)b; lmus_alternar_pausa(); }
static void ptParar(int a, int b) { (void)a; (void)b; lmus_parar(); }

// Um botao redondo de vidro (ou cheio, o de parar) com o icone no meio.
static void botao(GfxRect r, const char *icone, int cheio, PonteiroFn fn) {
  if (cheio) gfx_cor(r, 0.5f, 0.96f, 0.965f, 0.97f, 1.0f);
  else { gfx_cor(r, 0.5f, 1, 1, 1, 0.12f); gfx_anel(r, 0.5f, 1.0f, 1, 1, 1, 0.18f); }
  { float c = cheio ? 0.05f : 0.96f, d = r.w * 0.40f;
    gfx_icone((GfxRect){ r.x + (r.w - d) * 0.5f, r.y + (r.h - d) * 0.5f, d, d }, icone, c, c, c, 1.0f); }
  if (ponteiro_ativo()) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, fn, 0, 0);
}

void lmilha_desenhar(void) {
  LtItem it;
  // No toque (carro, celular) os dois botoes sao de dedo: 96, e a altura toda de alvo.
  float w = 470.0f, h = 92.0f, bd = 52.0f, x, y = 40.0f, ar, ag, ab;
  GfxRect c, art;
  GLuint tex = 0;
  if (!visivel || !lmus_tem() || !lmus_atual(&it)) return;
  if (layout_modo_mobile()) {
    w = NV_TELA_W - 48.0f < 640.0f ? NV_TELA_W - 48.0f : 640.0f; h = 124.0f; bd = 96.0f;
  }
  // Por cima da barra da tela (LegacyTube, Legacy Arena, o menu no alto) ela tapava as abas, a
  // busca e os Ajustes, e o dedo que ia neles parava a musica: fica logo abaixo dela.
  if (barraFim > 0.0f) y = barraFim + (layout_modo_mobile() ? 8.0f : 12.0f);
  x = ilha_limite_dir(y, y + h, 18.0f, NV_TELA_W - 40.0f) - w;
  if (x < 24.0f) x = 24.0f;
  c = (GfxRect){ x, y, w, h };
  ajustes_acento(&ar, &ag, &ab);
  // VIDRO na cor viva: sombra macia, o material do app, o fio de luz no alto.
  gfx_rect((GfxRect){ x - 16.0f, y - 6.0f, w + 32.0f, h + 34.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.45f);
  gfx_vidro_material(c, 28.0f / h, GFX_VIDRO_DENS, 1.0f);
  gfx_luz_canto(c, 28.0f / h, w * 0.1f, -h * 0.4f, w * 0.7f, ar, ag, ab, 0.14f);
  gfx_cor((GfxRect){ x + w * 0.08f, y, w * 0.84f, 1.5f }, 0.5f, 1, 1, 1, 0.4f);
  // A capa, com a cor viva por tras quando nao ha imagem.
  art = (GfxRect){ x + 14.0f, y + 14.0f, h - 28.0f, h - 28.0f };
  if (it.capa[0]) tex = tex_obter(it.capa);
  if (tex) gfx_rect(art, tex, GFX_CARD, 0, 0, 0, 0.25f, 1, 1, 1, 1.0f);
  else {
    gfx_cor(art, 0.25f, ar, ag, ab, 0.85f);
    gfx_icone((GfxRect){ art.x + art.w * 0.28f, art.y + art.w * 0.28f, art.w * 0.44f, art.w * 0.44f }, "aj_music", 1, 1, 1, 0.95f);
  }
  { float tx = art.x + art.w + 14.0f, tw = w - (tx - x) - 2 * bd - 34.0f, ty = y + (h - 92.0f) * 0.5f;
    TxtLinha k = txt_linha_corta(TXT_G14B, "LEGACYMUSIC", (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), 255, tw);
    TxtLinha t1 = txt_linha_corta_cru(TXT_G20B, it.titulo, 245, 246, 248, 255, tw);
    TxtLinha t2 = txt_linha_corta_cru(TXT_G16B, it.canal, 185, 190, 201, 255, tw);
    txt_desenhar(k, tx, ty + 14.0f);
    txt_desenhar(t1, tx, ty + 34.0f);
    txt_desenhar(t2, tx, ty + 62.0f); }
  { float by = y + (h - bd) * 0.5f, bx = x + w - 14.0f - bd;
    botao((GfxRect){ bx, by, bd, bd }, "aj_square", 1, ptParar);
    botao((GfxRect){ bx - bd - 10.0f, by, bd, bd }, lmus_estado() == LM_TOCANDO ? "aj_pause" : "aj_play", 0, ptPausa); }
}
