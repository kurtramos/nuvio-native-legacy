// Ver lmilha.h.
#define NV_TELA_INTEIRA   // a barra do pe mora fora da altura das paginas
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
#include <math.h>
#include <stdio.h>
#include <string.h>

#define PIL_H   NV_ILHA_H   // a altura do relogio, na mesma linha dele
#define PIL_VAO 12.0f       // da barra da tela ate ela, e dela ate o conteudo

static int ocupado, escondida, curta;
static float vagaX;               // px reais; ver lmilha_vaga
static float barraFim, espaco;   // espaco 0..1: o conteudo volta a subir quando a musica para
static Uint32 antes;
static int foco, pediuAbrir, pediuTocando;
static float focoT[LMILHA_PARAR + 1];   // 0..1 per stop; [0] = the whole pill

// As medidas da barra do pe (mockup do celular: 390 de largura = 1080 aqui). Num tablet em pe a
// mesma medida seria enorme: encolhe.
static float barraK(void) {
  float r = NV_TELA_H / NV_TELA_W, k = r >= 1.6f ? 1.0f : 0.74f, e = gfx_escala_ui();
  return k * (e < 1.0f ? 1.0f : e > 1.15f ? 1.15f : e);
}

static GfxRect pilula(void);
void lmilha_curta(int sim) { curta = sim; }
float lmilha_vaga(void) { return vagaX; }
void lmilha_definir(int ocupa, int coberta, float fim, Uint32 agora) {
  float dt = antes && agora > antes ? (float)(agora - antes) / 1000.0f : 0.0f;
  antes = agora;
  ocupado = ocupa; escondida = coberta; barraFim = fim;
  if (!ocupa) pediuAbrir = 0;
  if (ocupa) espaco = 1.0f;
  else if (ajustes_animacoes_reduzidas()) espaco = 0.0f;
  else { espaco -= espaco * fminf(1.0f, dt * 14.0f); if (espaco < 0.01f) espaco = 0.0f; }
  for (int i = 0; i <= LMILHA_PARAR; i++) {
    float alvo = i ? foco == i : foco != 0;
    if (ajustes_animacoes_reduzidas()) focoT[i] = alvo;
    else focoT[i] += (alvo - focoT[i]) * fminf(1.0f, dt * 18.0f);
  }
  layout_rodape_definir(ocupa ? 219.0f * barraK() : 0.0f);
  vagaX = ocupa && fim <= 0.0f && layout_rodape() <= 0.0f ? pilula().x * gfx_escala() : 0.0f;
}

// Por cima da barra da tela (LegacyTube, Legacy Arena, o menu no alto) ela tapava as abas, a busca
// e os Ajustes, e o dedo que ia neles parava a musica: fica logo abaixo dela.
static float pilulaY(void) {
  if (barraFim <= 0.0f) return NV_ILHA_Y;
  return barraFim + (layout_modo_mobile() ? 8.0f : PIL_VAO);   // no toque `fim` ja tem a folga do dedo
}
static GfxRect pilula(void) {
  float y = pilulaY(), dir = ilha_limite_dir(y, y + PIL_H, 18.0f, NV_TELA_W - 40.0f);
  float w = layout_modo_mobile() ? 620.0f : 470.0f, x;
  if (curta) w = 14.0f + (PIL_H - 16.0f) + 16.0f + 44.0f + (layout_modo_mobile() ? 40.0f : 8.0f) + 44.0f + 8.0f;
  // Ao lado do titulo da tela ela nao passa do meio para a esquerda.
  if (barraFim <= 0.0f) w = fminf(w, dir - NV_TELA_W * 0.46f);
  x = dir - w;
  if (x < 24.0f) { x = 24.0f; w = dir - x; }
  return (GfxRect){ x, y, w, PIL_H };
}

float lmilha_descer(float topo) {
  float e = gfx_escala(), d;
  if (espaco <= 0.0f || layout_rodape() > 0.0f) return 0.0f;
  if (e <= 0.01f) e = 1.0f;
  d = pilulaY() + PIL_H + PIL_VAO - topo * e;
  return d > 0.0f ? d * espaco / e : 0.0f;
}
float lmilha_limite(float y0, float y1, float xPadrao) {
  GfxRect r;
  if (!ocupado || escondida || layout_rodape() > 0.0f) return xPadrao;
  r = pilula();
  return y0 < r.y + r.h && y1 > r.y ? fminf(xPadrao, r.x - 24.0f) : xPadrao;
}

int  lmilha_visivel(void) { return ocupado && !escondida && layout_rodape() <= 0.0f && lmus_tem(); }
void lmilha_focar(int parada) { foco = parada; }
void lmilha_acionar(int parada) {
  if (parada == LMILHA_MUSICA) pediuAbrir = 1;
  else if (parada == LMILHA_PAUSA) lmus_alternar_pausa();
  else if (parada == LMILHA_PARAR) lmus_parar();
}
int  lmilha_pediu_abrir(void) { int p = pediuAbrir; pediuAbrir = 0; return p; }
void lmilha_abrindo(int sim) { pediuTocando = sim; }
int  lmilha_pediu_tocando(void) { int p = pediuTocando; pediuTocando = 0; return p; }

void lmilha_tempo(GfxRect r, float raio, float esp, float k, float cr, float cg, float cb, float a) {
  float R = fminf(raio, fminf(r.w, r.h) * 0.5f), h = r.w - 2.0f * R, v = r.h - 2.0f * R, q = 1.5707963f * (R - esp * 0.5f), d = 2.0f * R, falta;
  // the nine pieces: half of the top, a corner, a side... and the other half of the top
  const float L[9] = { h * 0.5f, q, v, q, h, q, v, q, h * 0.5f };
  float tot = 0.0f, px = r.x + r.w * 0.5f, py = r.y + esp * 0.5f;
  for (int i = 0; i < 9; i++) tot += L[i];
  for (int passo = 0; passo < 2; passo++) {
    float R_ = passo ? cr : 1, G_ = passo ? cg : 1, B_ = passo ? cb : 1, A_ = passo ? a : 0.13f * a;
    falta = passo ? tot * (k < 0.0f ? 0.0f : k > 1.0f ? 1.0f : k) : tot;
    if (falta < 0.5f) return;
    for (int i = 0; i < 9 && falta > 0.0f; i++) {
      float t = fminf(falta, L[i]), f = L[i] > 0.01f ? t / L[i] : 1.0f, g;
      falta -= L[i];
      if (L[i] < 0.01f) continue;
      switch (i) {
        case 0: gfx_cor((GfxRect){ r.x + r.w * 0.5f, r.y, t + 0.5f, esp }, 0, R_, G_, B_, A_); px = r.x + r.w * 0.5f + t; py = r.y + esp * 0.5f; break;
        case 2: gfx_cor((GfxRect){ r.x + r.w - esp, r.y + R, esp, t }, 0, R_, G_, B_, A_); px = r.x + r.w - esp * 0.5f; py = r.y + R + t; break;
        case 4: gfx_cor((GfxRect){ r.x + r.w - R - t, r.y + r.h - esp, t, esp }, 0, R_, G_, B_, A_); px = r.x + r.w - R - t; py = r.y + r.h - esp * 0.5f; break;
        case 6: gfx_cor((GfxRect){ r.x, r.y + r.h - R - t, esp, t }, 0, R_, G_, B_, A_); px = r.x + esp * 0.5f; py = r.y + r.h - R - t; break;
        case 8: gfx_cor((GfxRect){ r.x + R, r.y, t, esp }, 0, R_, G_, B_, A_); px = r.x + R + t; py = r.y + esp * 0.5f; break;
        default: {
          int c = i / 2;   // 0 top right, 1 bottom right, 2 bottom left, 3 top left
          GfxRect o = { c == 0 || c == 1 ? r.x + r.w - d : r.x, c == 1 || c == 2 ? r.y + r.h - d : r.y, d, d };
          gfx_arco(o, esp, 0.25f * (float)c, 0.25f * f, R_, G_, B_, A_);
          g = ((float)c + f) * 1.5707963f;
          px = o.x + R + sinf(g) * (R - esp * 0.5f); py = o.y + R - cosf(g) * (R - esp * 0.5f); }
      }
    }
  }
  { float m = esp * 5.0f, p = esp * 2.1f;   // where the song is now: a small light
    gfx_rect((GfxRect){ px - m, py - m, m * 2.0f, m * 2.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, cr, cg, cb, 0.45f * a);
    gfx_cor((GfxRect){ px - p * 0.5f, py - p * 0.5f, p, p }, 0.5f, 1, 1, 1, a); }
}
static float parte(void) { double d = lmus_dur(), p = lmus_pos(); return d > 0.5 && p > 0.0 ? (float)fmin(1.0, p / d) : 0.0f; }

static void ptMusica(int a, int b) { (void)a; (void)b; lmilha_acionar(LMILHA_MUSICA); }
static void ptPausa(int a, int b) { (void)a; (void)b; lmilha_acionar(LMILHA_PAUSA); }
static void ptParar(int a, int b) { (void)a; (void)b; lmilha_acionar(LMILHA_PARAR); }

// Um botao redondo de vidro (ou cheio, o de parar) com o icone no meio.
static void botao(GfxRect r, const char *icone, int cheio) {
  if (cheio) gfx_cor(r, 0.5f, 0.96f, 0.965f, 0.97f, 1.0f);
  else { gfx_cor(r, 0.5f, 1, 1, 1, 0.12f); gfx_anel(r, 0.5f, 1.0f, 1, 1, 1, 0.18f); }
  { float c = cheio ? 0.05f : 0.96f, d = r.w * 0.40f;
    gfx_icone((GfxRect){ r.x + (r.w - d) * 0.5f, r.y + (r.h - d) * 0.5f, d, d }, icone, c, c, c, 1.0f); }
}
static const char *iconePausa(void) { return lmus_estado() == LM_TOCANDO ? "aj_pause" : "aj_play"; }

// A capa, com a cor viva por tras quando nao ha imagem.
static void capa(GfxRect r, const LtItem *it) {
  float ar, ag, ab;
  GLuint tex = it->capa[0] ? tex_obter(it->capa) : 0;
  if (tex) { gfx_rect(r, tex, GFX_CARD, 0, 0, 0, 0.21f, 1, 1, 1, 1.0f); return; }
  ajustes_acento(&ar, &ag, &ab);
  gfx_cor(r, 0.21f, ar, ag, ab, 0.85f);
  gfx_icone((GfxRect){ r.x + r.w * 0.28f, r.y + r.w * 0.28f, r.w * 0.44f, r.w * 0.44f }, "aj_music", 1, 1, 1, 0.95f);
}

// Under the pill, with the focus on the song: what OK and RIGHT do. Left out where it does not fit.
static void dica(GfxRect c, float a) {
  TxtLinha t[2], ok;
  float h = 44.0f, d = 28.0f, w, x, y = c.y + c.h + 12.0f, wOk;
  int al = (int)(255.0f * a);
  if (a <= 0.02f || layout_modo_mobile()) return;
  ok = txt_linha_corta(TXT_G16B, i18n("Ok"), 245, 246, 248, al, 80.0f);
  t[0] = txt_linha_corta(TXT_G16B, i18n("Abrir a LegacyMusic"), 214, 218, 226, al, 420.0f);
  t[1] = txt_linha_corta(TXT_G16B, i18n("Pausar e Parar"), 214, 218, 226, al, 420.0f);
  wOk = fmaxf(d, ok.w + 16.0f);
  w = 14.0f + wOk + 8.0f + t[0].w + 20.0f + d + 8.0f + t[1].w + 18.0f;
  if (w > NV_TELA_W - 48.0f || y + h > NV_TELA_H - 24.0f) return;
  x = fmaxf(24.0f, fminf(c.x, NV_TELA_W - 24.0f - w));
  gfx_vidro_material((GfxRect){ x, y, w, h }, 0.5f, GFX_VIDRO_DENS, a);
  gfx_cor((GfxRect){ x, y, w, h }, 0.5f, 0.03f, 0.035f, 0.045f, 0.55f * a);
  gfx_anel((GfxRect){ x, y, w, h }, 0.5f, 1.0f, 1, 1, 1, 0.16f * a);
  x += 14.0f; y += (h - d) * 0.5f;
  for (int i = 0; i < 2; i++) {
    GfxRect tecla = { x, y, i ? d : wOk, d };
    gfx_cor(tecla, 0.3f, 1, 1, 1, 0.14f * a);
    if (i) gfx_icone((GfxRect){ x + 6.0f, y + 6.0f, d - 12.0f, d - 12.0f }, "aj_chevron-right", 0.96f, 0.965f, 0.97f, a);
    else txt_desenhar(ok, x + (wOk - ok.w) * 0.5f, y + (d - ok.h) * 0.5f);
    x += tecla.w + 8.0f;
    txt_desenhar(t[i], x, y + (d - t[i].h) * 0.5f);
    x += t[i].w + 20.0f;
  }
}

void lmilha_desenhar(void) {
  LtItem it;
  int dedo = layout_modo_mobile();
  float ar, ag, ab, bd = 44.0f, vao = dedo ? 40.0f : 8.0f, raio = 0.5f, cy, bx, tx, tw, fm = focoT[LMILHA_MUSICA];
  int esc = fm > 0.5f, n1 = esc ? 18 : 245, n2 = esc ? 20 : 246, n3 = esc ? 26 : 248;   // dark names on the white pill
  int s1 = esc ? 76 : 185, s2 = esc ? 80 : 190, s3 = esc ? 90 : 201;
  GfxRect c, mus;
  if (!ocupado || escondida || layout_rodape() > 0.0f || !lmus_tem() || !lmus_atual(&it)) return;
  c = pilula(); cy = c.y + c.h * 0.5f;
  ajustes_acento(&ar, &ag, &ab);
  // VIDRO na cor viva: sombra macia, o material do app, o fio de luz no alto.
  gfx_rect((GfxRect){ c.x - 14.0f, c.y - 6.0f, c.w + 28.0f, c.h + 28.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, raio, 0, 0, 0, 0.40f);
  gfx_vidro_material(c, raio, GFX_VIDRO_DENS, 1.0f);
  gfx_luz_canto(c, raio, c.w * 0.1f, -c.h * 0.4f, c.w * 0.7f, ar, ag, ab, 0.14f);
  gfx_cor((GfxRect){ c.x + c.w * 0.08f, c.y, c.w * 0.84f, 1.5f }, 0.5f, 1, 1, 1, 0.4f);
  if (focoT[0] > 0.01f) gfx_anel_fora(c, raio, 2.0f, 2.0f, 1, 1, 1, 0.55f * focoT[0]);   // outside: the line of the time is on the edge
  lmilha_tempo(c, c.h * 0.5f, 3.0f, parte(), ar * 0.75f + 0.25f, ag * 0.75f + 0.25f, ab * 0.75f + 0.25f, 1.0f);
  bx = c.x + c.w - 8.0f - bd;
  mus = (GfxRect){ c.x + 5.0f, c.y + 4.0f, bx - bd - vao - 8.0f - c.x - 5.0f, c.h - 8.0f };
  if (fm > 0.01f) gfx_cor(mus, raio, 0.96f, 0.965f, 0.97f, fm);
  capa((GfxRect){ c.x + 14.0f, c.y + 8.0f, c.h - 16.0f, c.h - 16.0f }, &it);
  tx = c.x + 14.0f + (c.h - 16.0f) + 14.0f;
  tw = bx - bd - vao - 16.0f - tx;
  if (esc && !curta && tw > 110.0f) {
    tw -= 30.0f;
    gfx_icone((GfxRect){ mus.x + mus.w - 32.0f, cy - 10.0f, 20.0f, 20.0f }, "aj_chevron-right", 0.07f, 0.08f, 0.10f, fm);
  }
  if (curta) {
    // Sem lugar para o nome: a capa diz qual e.
  } else if (dedo) {
    // De perto e pequeno: uma linha so, maior; o artista entra se couber ao lado.
    TxtLinha t = txt_linha_corta_cru(TXT_G28B, it.titulo, n1, n2, n3, 255, tw);
    txt_desenhar(t, tx, cy - t.h * 0.5f);
    if (it.canal[0] && tw - t.w - 14.0f > 90.0f) {
      TxtLinha a = txt_linha_corta_cru(TXT_G28R, it.canal, s1, s2, s3, 255, tw - t.w - 14.0f);
      txt_desenhar(a, tx + t.w + 14.0f, cy - a.h * 0.5f);
    }
  } else {
    TxtLinha t = txt_linha_corta_cru(TXT_G20B, it.titulo, n1, n2, n3, 255, tw);
    TxtLinha a = txt_linha_corta_cru(TXT_G16B, it.canal, s1, s2, s3, 255, tw);
    float h = t.h + (it.canal[0] ? a.h - 3.0f : 0.0f), y = cy - h * 0.5f;
    txt_desenhar(t, tx, y);
    if (it.canal[0]) txt_desenhar(a, tx, y + t.h - 3.0f);
  }
  botao((GfxRect){ bx, cy - bd * 0.5f, bd, bd }, "aj_square", 1);
  botao((GfxRect){ bx - bd - vao, cy - bd * 0.5f, bd, bd }, iconePausa(), 0);
  for (int i = LMILHA_PAUSA; i <= LMILHA_PARAR; i++)
    if (focoT[i] > 0.01f)
      gfx_anel_fora((GfxRect){ i == LMILHA_PARAR ? bx : bx - bd - vao, cy - bd * 0.5f, bd, bd }, 0.5f, 2.0f, 3.0f, 1, 1, 1, focoT[i]);
  dica(c, fm);
  if (ponteiro_ativo()) {
    // O alvo do dedo passa da pilula: para cima ate a barra (ou a borda) e para baixo ate o
    // primeiro alvo da tela. Os dois se encontram no meio do vao.
    float y0 = c.y, h = c.h, meio = vao * 0.5f;
    if (dedo) {
      y0 = barraFim > 0.0f ? barraFim : 0.0f;
      h = c.y + c.h - y0 + ponteiro_vao_abaixo(bx - bd - vao - meio, c.y + c.h, 2.0f * bd + 2.0f * vao, 28.0f);
    }
    ponteiro_alvo(c.x, c.y, c.w, c.h, NULL, ptMusica, 0, 0);   // the rest of it is the song
    ponteiro_alvo(bx - bd - vao - meio, y0, bd + vao, h, NULL, ptPausa, 0, 0);
    ponteiro_alvo(bx - meio, y0, bd + meio + 8.0f, h, NULL, ptParar, 0, 0);
  }
}

void lmilha_desenhar_rodape(void) {
  LtItem it;
  float alt = layout_rodape(), k = barraK(), y = NV_TELA_H - alt, m = 28.0f * k, bd = 122.0f * k, tx, tw, cy, bx, h;
  GfxRect c, art;
  TxtLinha t, a;
  if (alt <= 0.0f) return;
  // A faixa e so dela: opaca, e o dedo que erra um botao nao chega a pagina.
  gfx_cor((GfxRect){ 0.0f, y, NV_TELA_W, alt }, 0, NV_COR_FUNDO_R, NV_COR_FUNDO_G, NV_COR_FUNDO_B, 1.0f);
  if (ponteiro_ativo()) ponteiro_alvo(0.0f, y, NV_TELA_W, alt, NULL, NULL, 0, 0);
  if (!lmus_tem() || !lmus_atual(&it)) return;
  c = (GfxRect){ m, y + 14.0f * k, NV_TELA_W - 2.0f * m, 177.0f * k };
  gfx_cor(c, 0.28f, 0.157f, 0.165f, 0.188f, 1.0f);
  gfx_anel(c, 0.28f, 1.5f, 1, 1, 1, 0.12f);
  { float ar, ag, ab; ajustes_acento(&ar, &ag, &ab); lmilha_tempo(c, c.h * 0.28f, 5.0f * k, parte(), ar * 0.75f + 0.25f, ag * 0.75f + 0.25f, ab * 0.75f + 0.25f, 1.0f); }
  cy = c.y + c.h * 0.5f;
  art = (GfxRect){ c.x + 22.0f * k, c.y + 22.0f * k, 133.0f * k, 133.0f * k };
  capa(art, &it);
  bx = c.x + c.w - 28.0f * k - bd;
  tx = art.x + art.w + 28.0f * k;
  tw = bx - bd - 28.0f * k - 24.0f * k - tx;
  if (tw > 300.0f * k) {   // it opens upwards
    float d = 44.0f * k;
    gfx_icone((GfxRect){ tx + tw - d, cy - d * 0.5f, d, d }, "aj_chevron-up", 0.96f, 0.965f, 0.97f, 0.7f);
    tw -= d + 16.0f * k;
  }
  t = txt_linha_corta_cru(k >= 1.0f ? TXT_ILHA_TITULO : TXT_G30B, it.titulo, 245, 246, 248, 255, tw);
  a = txt_linha_corta_cru(k >= 1.0f ? TXT_V2_ROT : TXT_G28R, it.canal, 185, 190, 201, 255, tw);
  h = t.h + (it.canal[0] ? a.h + 2.0f : 0.0f);
  txt_desenhar(t, tx, cy - h * 0.5f);
  if (it.canal[0]) txt_desenhar(a, tx, cy - h * 0.5f + t.h + 2.0f);
  botao((GfxRect){ bx, cy - bd * 0.5f, bd, bd }, "aj_square", 1);
  botao((GfxRect){ bx - bd - 28.0f * k, cy - bd * 0.5f, bd, bd }, iconePausa(), 0);
  if (ponteiro_ativo()) {
    float meio = 14.0f * k;
    ponteiro_alvo(c.x, c.y, bx - bd - 28.0f * k - meio - c.x, c.h, NULL, ptMusica, 0, 0);
    ponteiro_alvo(bx - bd - 28.0f * k - meio, c.y, bd + 2.0f * meio, c.h, NULL, ptPausa, 0, 0);
    ponteiro_alvo(bx - meio, c.y, bd + 2.0f * meio, c.h, NULL, ptParar, 0, 0);
  }
}
