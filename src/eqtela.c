// Ver eqtela.h.
//
// DESEMPENHO (caixa de 1 GB com Mali-450): nenhum vidro desfocado, so
// retangulos de cor, arcos e a curva em segmentos (GFX_LINHA). Os pontos da
// curva sao recalculados so quando os valores exibidos mudam. Animacoes reduzidas (ou
// GPU fraca): as barras pulam direto para o valor e o halo do foco some.
//
// TAMANHOS: desenha numa tela virtual (eqEsc): TV em 1920x1080; no modo
// celular um piso de 125% para o toque (como a LegacyMusic). Largura curta:
// as barras viram duas linhas (pre-amp + 31..500 Hz, 1k..16k Hz); altura
// curta: a pagina rola (dedo ou foco).
#include "eqtela.h"
#include "som.h"
#include "someq.h"
#include "ajustes.h"
#include "anim.h"
#include "escala.h"
#include "gfx.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "lmanim.h"
#include "perfiltv.h"
#include "ponteiro.h"
#include "teclavoltar.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static float eqEsc(void);
#undef NV_TELA_W
#undef NV_TELA_H
#define NV_TELA_W (NV_LAYOUT_REAL_W / eqEsc())
#define NV_TELA_H (NV_LAYOUT_REAL_H / eqEsc())

#define TX 243, 242, 239, 255
#define N_CTRL 14            // pre-amp, 10 bandas, graves, agudos, limitador
#define C_PREAMP 0
#define C_BANDA0 1
#define C_GRAVES 11
#define C_AGUDOS 12
#define C_LIMITADOR 13
#define TOQUE_MIN (132.0f * layout_toque_fator())     // 44 dp no telefone (1080 = lado curto)

enum { Z_TOPO, Z_PRESET, Z_CTRL };
enum { T_LIGA, T_MUSICA, T_TUBE, T_FILMES, N_TOPO };

static int aberta, zona, foco[3], rolando;
static float rolY, rolAlvoY, dv[13];
static Uint32 ultimo;
// O layout do ultimo quadro (os alvos de ponteiro usam estes retangulos).
typedef struct {
  float x0, w, conteudoH;
  GfxRect fechar, topo[N_TOPO], preset[SEQ_N_PRESETS], cartao, trilho[11], knob[2], lim;
  float colX[11], linhaY[2];
  int linhas, nLinhaPreset;
} Lay;
static Lay L;

static int modoCelular(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile();
#else
  return 0;
#endif
}
static float eqEsc(void) { return modoCelular() ? fmaxf(fmaxf(escala_min(1.25f), 1.25f) * layout_toque_fator(), 1.0f) : 1.0f; }
static int baixo(void) {
  return anim_politica_reduzida || ajustes_animacoes_reduzidas() || ptv_gpu_fraca_atual() || gfx_efeitos_minimos();
}

// --- valores ------------------------------------------------------------------
static int valorCtrl(int c) {
  SomEq *e = som_eq();
  if (c == C_PREAMP) return e->preamp;
  if (c >= C_BANDA0 && c < C_BANDA0 + SEQ_BANDAS) return e->banda[c - C_BANDA0];
  if (c == C_GRAVES) return e->graves;
  if (c == C_AGUDOS) return e->agudos;
  return 0;
}
static void definirCtrl(int c, int v) {
  SomEq *e = som_eq();
  if (v < -SEQ_MAX_DB) v = -SEQ_MAX_DB;
  if (v > SEQ_MAX_DB) v = SEQ_MAX_DB;
  if (v == valorCtrl(c)) return;
  if (c == C_PREAMP) e->preamp = v;
  else if (c >= C_BANDA0 && c < C_BANDA0 + SEQ_BANDAS) someq_definir_banda(e, c - C_BANDA0, v);
  else if (c == C_GRAVES) someq_definir_graves(e, v);
  else if (c == C_AGUDOS) someq_definir_agudos(e, v);
  else return;
  som_eq_mudou();
}
static void aplicarPreset(int p) {
  SomEq *e = som_eq();
  someq_preset(e, p);
  som_eq_mudou();
}
static void alternarTopo(int t) {
  SomEq *e = som_eq();
  static const int BIT[N_TOPO] = { 0, SEQ_USO_MUSICA, SEQ_USO_TUBE, SEQ_USO_FILMES };
  if (t == T_LIGA) e->ligado = !e->ligado;
  else if (t > 0 && t < N_TOPO) e->uso ^= BIT[t];
  som_eq_mudou();
}
static void alternarLimitador(void) { SomEq *e = som_eq(); e->limitador = !e->limitador; som_eq_mudou(); }

static void dbTexto(float v, char *d, size_t n) {
  int i = (int)lroundf(v);
  if (i > 0) snprintf(d, n, "+%d dB", i);
  else if (i < 0) snprintf(d, n, "\xe2\x88\x92%d dB", -i);   // U+2212
  else snprintf(d, n, "0 dB");
}
static const char *freqTexto(int b) {
  static const char *F[SEQ_BANDAS] = { "31", "62", "125", "250", "500", "1k", "2k", "4k", "8k", "16k" };
  return b >= 0 && b < SEQ_BANDAS ? F[b] : "";
}

// --- abrir / fechar ----------------------------------------------------------------
void eqtela_abrir(void) {
  SomEq *e = som_eq();
  aberta = 1; zona = Z_PRESET; foco[Z_TOPO] = T_LIGA; foco[Z_PRESET] = e->preset; foco[Z_CTRL] = C_BANDA0;
  rolY = rolAlvoY = 0.0f; rolando = 0; ultimo = 0;
  for (int c = 0; c < 13; c++) dv[c] = (float)valorCtrl(c);
}
void eqtela_fechar(void) { aberta = 0; som_passo(); }
int eqtela_aberta(void) { return aberta; }

// --- layout ------------------------------------------------------------------------
static float pilulaW(const char *s) { return (float)txt_largura(TXT_G21B, i18n(s)) + 52.0f; }

static void montarLayout(void) {
  float W = NV_TELA_W, H = NV_TELA_H, y, x, trackH, colW, gap = 12.0f;
  int mobile = modoCelular(), retrato = W < H;
  memset(&L, 0, sizeof L);
  // A barra lateral fixa (quando ha) fica a esquerda, como na LegacyMusic.
  L.x0 = retrato ? 32.0f : (mobile ? 32.0f : 64.0f) + ajustes_rail_largura_fixa() / eqEsc();
  L.w = W - 2.0f * L.x0;
  if (L.w > 1600.0f) { L.x0 += (L.w - 1600.0f) * 0.5f; L.w = 1600.0f; }
  y = 36.0f;
  // Cabecalho: voltar, titulo, chave Ligado.
  L.fechar = (GfxRect){ L.x0, y, 56.0f, 56.0f };
  // A chave Ligado fica a esquerda da pilula do relogio (e do medidor de
  // desempenho), que mora no alto a direita (ilha.h).
  { float xr = ilha_limite_dir(y - rolY, y - rolY + 56.0f, 20.0f, L.x0 + L.w);
    L.topo[T_LIGA] = (GfxRect){ xr - 84.0f, y + 8.0f, 84.0f, 44.0f }; }
  y += 56.0f + 22.0f;
  // "Usar em": tres fichas (quebram linha se faltar largura).
  { static const char *N[3] = { "LegacyMusic", "LegacyTube", "Filmes e séries" };
    float xr = L.x0 + (float)txt_largura(TXT_ILHA_SECAO, i18n("USAR EM")) + 20.0f, h = 48.0f;
    x = xr;
    for (int i = 0; i < 3; i++) {
      float w = (float)txt_largura(TXT_G21B, i18n(N[i])) + 72.0f;
      if (x + w > L.x0 + L.w && x > xr) { x = xr; y += h + gap; }
      L.topo[T_MUSICA + i] = (GfxRect){ x, y, w, h };
      x += w + gap;
    }
    y += h + 26.0f; }
  // Predefinicoes em pilulas (quebram linha).
  { float h = 52.0f;
    x = L.x0; L.nLinhaPreset = 1;
    for (int p = 0; p < SEQ_N_PRESETS; p++) {
      float w = pilulaW(someq_preset_nome(p));
      if (x + w > L.x0 + L.w && x > L.x0) { x = L.x0; y += h + gap; L.nLinhaPreset++; }
      L.preset[p] = (GfxRect){ x, y, w, h };
      x += w + gap;
    }
    y += h + 28.0f; }
  // O cartao das barras: uma linha (pre-amp + 10) ou duas (pre-amp + 5 / 5).
  trackH = mobile ? 230.0f : (H >= 1000.0f ? 300.0f : 240.0f);
  colW = (L.w - 48.0f - 28.0f) / 11.0f;
  L.linhas = colW >= 64.0f ? 1 : 2;
  { float linhaH = trackH + 116.0f, pad = 24.0f;
    L.cartao = (GfxRect){ L.x0, y, L.w, pad * 2.0f + linhaH * (float)L.linhas + (L.linhas - 1) * 12.0f };
    if (L.linhas == 2) colW = (L.w - 48.0f - 28.0f) / 6.0f;
    for (int c = 0; c < 11; c++) {
      int lin = L.linhas == 2 && c >= 6 ? 1 : 0, col = L.linhas == 2 && c >= 6 ? c - 5 : c;
      float cx = L.x0 + 24.0f + colW * ((float)col + 0.5f) + (col > 0 ? 28.0f : 0.0f);
      float ty = y + pad + (float)lin * (linhaH + 12.0f) + 52.0f;
      L.colX[c] = cx;
      L.linhaY[lin] = ty;
      L.trilho[c] = (GfxRect){ cx - colW * 0.5f, ty, colW, trackH };
    }
    y += L.cartao.h + 28.0f; }
  // Graves, Agudos e o Limitador.
  { float d = mobile ? 116.0f : 128.0f, lw = 280.0f, tot = d * 2.0f + 64.0f + lw;
    float bx = L.x0;
    L.knob[0] = (GfxRect){ bx, y, d, d };
    L.knob[1] = (GfxRect){ bx + d + 64.0f, y, d, d };
    if (bx + tot + 40.0f <= L.x0 + L.w) L.lim = (GfxRect){ bx + d * 2.0f + 128.0f, y + d * 0.5f - 30.0f, lw, 60.0f };
    else L.lim = (GfxRect){ bx, y + d + 72.0f, lw, 60.0f };
    y = fmaxf(y + d + 64.0f, L.lim.y + L.lim.h + 16.0f) + 40.0f; }
  L.conteudoH = y;
}

// O retangulo do que esta em foco (para a pagina rolar ate ele).
static GfxRect focoRect(void) {
  if (zona == Z_TOPO) return L.topo[foco[Z_TOPO]];
  if (zona == Z_PRESET) return L.preset[foco[Z_PRESET]];
  { int c = foco[Z_CTRL];
    if (c <= 10) return (GfxRect){ L.trilho[c].x, L.trilho[c].y - 52.0f, L.trilho[c].w, L.trilho[c].h + 100.0f };
    if (c == C_GRAVES) return L.knob[0];
    if (c == C_AGUDOS) return L.knob[1];
    return L.lim; }
}
static void seguirFoco(void) {
  GfxRect r = focoRect();
  float H = NV_TELA_H, max = L.conteudoH - H;
  if (max <= 0.0f) { rolAlvoY = 0.0f; return; }
  if (zona == Z_TOPO) { rolAlvoY = 0.0f; return; }
  if (r.y - 24.0f < rolAlvoY) rolAlvoY = r.y - 24.0f;
  if (r.y + r.h + 24.0f > rolAlvoY + H) rolAlvoY = r.y + r.h + 24.0f - H;
  rolAlvoY = anim_clamp(rolAlvoY, 0.0f, max);
}

// --- eventos -------------------------------------------------------------------------
static void mover(int dz) {
  int z = zona + dz;
  if (z < Z_TOPO || z > Z_CTRL) return;
  zona = z;
  if (zona == Z_PRESET) foco[Z_PRESET] = som_eq()->preset;
  rolando = 0;
}

void eqtela_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!aberta || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (nv_tecla_voltar(e)) {
    if (zona == Z_CTRL) { zona = Z_PRESET; foco[Z_PRESET] = som_eq()->preset; rolando = 0; }
    else eqtela_fechar();
    return;
  }
  rolando = 0;
  if (zona == Z_CTRL) {
    int c = foco[Z_CTRL];
    switch (k) {
      case SDLK_LEFT: if (c > 0) foco[Z_CTRL]--; return;
      case SDLK_RIGHT: if (c < N_CTRL - 1) foco[Z_CTRL]++; return;
      case SDLK_UP:
        if (c == C_LIMITADOR) { mover(-1); return; }
        definirCtrl(c, valorCtrl(c) + 1); return;
      case SDLK_DOWN:
        if (c == C_LIMITADOR) return;
        definirCtrl(c, valorCtrl(c) - 1); return;
      case SDLK_RETURN: case SDLK_KP_ENTER:
        if (!e->key.repeat && c == C_LIMITADOR) alternarLimitador();
        return;
      default: return;
    }
  }
  if (e->key.repeat && (k == SDLK_RETURN || k == SDLK_KP_ENTER)) return;
  switch (k) {
    case SDLK_LEFT: if (foco[zona] > 0) foco[zona]--; return;
    case SDLK_RIGHT: if (foco[zona] < (zona == Z_TOPO ? N_TOPO : SEQ_N_PRESETS) - 1) foco[zona]++; return;
    case SDLK_UP: mover(-1); return;
    case SDLK_DOWN: mover(1); return;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (zona == Z_TOPO) alternarTopo(foco[Z_TOPO]);
      else aplicarPreset(foco[Z_PRESET]);
      return;
    default: return;
  }
}

// --- ponteiro ------------------------------------------------------------------------
static void alvo(GfxRect r, PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (modoCelular()) {
    float m = TOQUE_MIN / eqEsc();
    if (r.w < m) { r.x -= (m - r.w) * 0.5f; r.w = m; }
    if (r.h < m) { r.y -= (m - r.h) * 0.5f; r.h = m; }
  }
  ponteiro_alvo(r.x, r.y - rolY, r.w, r.h, focar, ativar, a, b);
}
static void pfFoco(int z, int i) { zona = z; foco[z] = i; }
static void paFechar(int a, int b) { (void)a; (void)b; eqtela_fechar(); }
static void paTopo(int a, int b) { (void)b; pfFoco(Z_TOPO, a); alternarTopo(a); }
static void paPreset(int a, int b) { (void)b; pfFoco(Z_PRESET, a); aplicarPreset(a); }
static void paLim(int a, int b) { (void)a; (void)b; pfFoco(Z_CTRL, C_LIMITADOR); alternarLimitador(); }
// Arrastar numa barra ou num botao redondo: a altura do dedo vira o valor
// (em cima +12, embaixo -12).
static void paValor(int c, int b) {
  float y = ponteiro_y() / eqEsc() + rolY, topo, alt;
  (void)b;
  pfFoco(Z_CTRL, c);
  if (c <= 10) { topo = L.trilho[c].y; alt = L.trilho[c].h; }
  else { GfxRect r = L.knob[c == C_GRAVES ? 0 : 1]; topo = r.y; alt = r.h; }
  if (alt <= 0.0f) return;
  definirCtrl(c, (int)lroundf((0.5f - (y - topo) / alt) * 2.0f * SEQ_MAX_DB));
}
static int rolar(const PonteiroRolagem *e) {
  float max = L.conteudoH - NV_TELA_H;
  switch (e->fase) {
    case PONT_ROL_INICIO: return e->eixoY && max > 0.0f;
    case PONT_ROL_MOVER: case PONT_ROL_INERCIA: {
      float n = anim_clamp(rolY - e->delta / eqEsc(), 0.0f, max), antes = rolY;
      rolY = rolAlvoY = n; rolando = 1;
      return !(e->fase == PONT_ROL_INERCIA && fabsf(n - antes) < 0.01f); }
    default: return 0;
  }
}

// --- desenho ---------------------------------------------------------------------------
static void linha(float x0, float y0, float x1, float y1, float esp, float halo, float r, float g, float b, float a) {
  GfxRect q;
  if (a <= 0.004f) return;
  q.x = fminf(x0, x1) - halo; q.y = fminf(y0, y1) - halo;
  q.w = fabsf(x1 - x0) + 2.0f * halo; q.h = fabsf(y1 - y0) + 2.0f * halo;
  gfx_rect(q, 0, GFX_LINHA, esp / q.h, ((x1 - x0) * (y1 - y0) < 0.0f) ? 1.0f : 0.0f, 0, halo / q.h, r, g, b, a);
}
static void texto(TxtEstilo est, const char *s, float x, float y, float a) {
  txt_desenhar_alpha(txt_linha(est, s, TX), x, y, a);
}
static void textoCentro(TxtEstilo est, const char *s, float cx, float y, float a) {
  TxtLinha l = txt_linha(est, s, TX);
  txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, y, a);
}

static void chave(GfxRect r, int ligado, int focado) {
  float d = r.h - 8.0f, kx = ligado ? r.x + r.w - d - 4.0f : r.x + 4.0f;
  if (ligado) gfx_cor(r, 0.5f, LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, 1.0f);
  else gfx_cor(r, 0.5f, 1, 1, 1, 0.18f);
  gfx_cor((GfxRect){ kx, r.y + 4.0f, d, d }, 0.5f, 1, 1, 1, 1.0f);
  if (focado) gfx_anel_fora(r, 0.5f, 5.0f, 3.0f, 1, 1, 1, 1);
}

static void desenharTopo(const SomEq *e) {
  static const char *N[3] = { "LegacyMusic", "LegacyTube", "Filmes e séries" };
  static const int BIT[3] = { SEQ_USO_MUSICA, SEQ_USO_TUBE, SEQ_USO_FILMES };
  GfxRect f = L.fechar;
  char sub[200];
  f.y -= rolY;
  gfx_cor(f, 0.5f, 1, 1, 1, 0.10f);
  gfx_icone((GfxRect){ f.x + 14.0f, f.y + 14.0f, 28.0f, 28.0f }, "aj_chevron-left", 0.953f, 0.949f, 0.937f, 1.0f);
  alvo(L.fechar, NULL, paFechar, 0, 0);
  texto(TXT_ILHA_TITULO, i18n("Equalizador"), f.x + 76.0f, f.y - 2.0f, 1.0f);
  // "Ligado · Usar em: LegacyMusic · LegacyTube · Filmes e series"
  { size_t k = 0; int n = 0;
    k += (size_t)snprintf(sub + k, sizeof sub - k, "%s · %s ", i18n(e->ligado ? "Ligado" : "Desligado"), i18n("Usar em:"));
    for (int i = 0; i < 3 && k < sizeof sub; i++)
      if (e->uso & BIT[i]) k += (size_t)snprintf(sub + k, sizeof sub - k, "%s%s", n++ ? " · " : "", i18n(N[i]));
    if (!n && k < sizeof sub) snprintf(sub + k, sizeof sub - k, "%s", i18n("nada"));
    txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_SUB, sub, TX, L.topo[T_LIGA].x - f.x - 96.0f), f.x + 78.0f, f.y + 40.0f, 0.62f); }
  { GfxRect r = L.topo[T_LIGA]; r.y -= rolY;
    chave(r, e->ligado, zona == Z_TOPO && foco[Z_TOPO] == T_LIGA);
    alvo(L.topo[T_LIGA], NULL, paTopo, T_LIGA, 0); }
  texto(TXT_ILHA_SECAO, i18n("USAR EM"), L.x0, L.topo[T_MUSICA].y - rolY + 12.0f, 0.55f);
  for (int i = 0; i < 3; i++) {
    GfxRect r = L.topo[T_MUSICA + i];
    int on = (e->uso & BIT[i]) != 0, fo = zona == Z_TOPO && foco[Z_TOPO] == T_MUSICA + i;
    TxtLinha t = txt_linha(TXT_G21B, N[i], TX);
    r.y -= rolY;
    if (on) gfx_cor(r, 0.5f, LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, 0.22f);
    else gfx_cor(r, 0.5f, 1, 1, 1, 0.07f);
    gfx_anel(r, 0.5f, 1.5f, on ? LM_ROSA_R : 1, on ? LM_ROSA_G : 1, on ? LM_ROSA_B : 1, on ? 0.9f : 0.16f);
    if (on) gfx_icone((GfxRect){ r.x + 18.0f, r.y + 14.0f, 20.0f, 20.0f }, "aj_check", LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, 1.0f);
    txt_desenhar_alpha(t, r.x + 46.0f, r.y + (r.h - (float)t.h) * 0.5f, on ? 1.0f : 0.6f);
    if (fo) gfx_anel_fora(r, 0.5f, 5.0f, 3.0f, 1, 1, 1, 1);
    alvo(L.topo[T_MUSICA + i], NULL, paTopo, T_MUSICA + i, 0);
  }
}

static void desenharPresets(const SomEq *e) {
  for (int p = 0; p < SEQ_N_PRESETS; p++) {
    GfxRect r = L.preset[p];
    int sel = e->preset == p, fo = zona == Z_PRESET && foco[Z_PRESET] == p;
    TxtLinha t;
    r.y -= rolY;
    if (sel) {
      gfx_cor(r, 0.5f, 1, 1, 1, 0.97f);
      t = txt_linha(TXT_G21B, someq_preset_nome(p), 18, 22, 32, 255);
    } else {
      gfx_cor(r, 0.5f, 1, 1, 1, 0.08f);
      t = txt_linha(TXT_G21B, someq_preset_nome(p), TX);
    }
    txt_desenhar(t, r.x + (r.w - (float)t.w) * 0.5f, r.y + (r.h - (float)t.h) * 0.5f);
    if (fo) gfx_anel_fora(r, 0.5f, 5.0f, 3.0f, 1, 1, 1, 1);
    alvo(L.preset[p], NULL, paPreset, p, 0);
  }
}

// A curva de uma linha de barras: das bandas `b0` a `b1` (inclusive), com
// as prateleiras de graves e agudos, sobre o centro das barras. Os dB de
// cada ponto ficam guardados ate os valores exibidos mudarem.
#define CURVA_MAX 48
static float curvaDb[2][CURVA_MAX + 1], curvaDv[13];
static int curvaN[2] = { -1, -1 }, curvaB0[2];

static void curvaLinha(int lin, int b0, int b1, float yc, float meia, float pa) {
  float xa = L.colX[C_BANDA0 + b0], xb = L.colX[C_BANDA0 + b1];
  float dx = b1 > b0 ? (xb - xa) / (float)(b1 - b0) : 60.0f;
  float x0 = xa - dx * 0.5f, x1 = xb + dx * 0.5f, px = 0, py = 0;
  int n = baixo() ? 24 : CURVA_MAX;
  if (curvaN[lin] != n || curvaB0[lin] != b0 || memcmp(curvaDv, dv, sizeof dv)) {
    float b[SEQ_BANDAS + 2];
    for (int i = 0; i < SEQ_BANDAS; i++) b[i] = dv[C_BANDA0 + i];
    b[SEQ_BANDAS] = dv[C_GRAVES]; b[SEQ_BANDAS + 1] = dv[C_AGUDOS];
    for (int i = 0; i <= n; i++) {
      double f = (double)SEQ_FREQ[b0] * pow(2.0, (double)((float)(b1 - b0 + 1) * (float)i / (float)n - 0.5f));
      curvaDb[lin][i] = anim_clamp((float)someq_curva_db(b, f, 48000.0), -18.0f, 18.0f);
    }
    curvaN[lin] = n; curvaB0[lin] = b0;
    if (lin == L.linhas - 1) memcpy(curvaDv, dv, sizeof dv);
  }
  for (int i = 0; i <= n; i++) {
    float x = x0 + (x1 - x0) * (float)i / (float)n;
    float y = yc - curvaDb[lin][i] / (float)SEQ_MAX_DB * meia;
    if (i) {
      float topo = fminf(y, yc), base = fmaxf(y, yc);
      gfx_cor((GfxRect){ px, topo, x - px + 0.5f, base - topo }, 0, LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, 0.07f * pa);
      linha(px, py, x, y, 1.6f, baixo() ? 0.0f : 3.0f, LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, 0.85f * pa);
    }
    px = x; py = y;
  }
}

static void barra(int c, int fo, float pa) {
  GfxRect t = L.trilho[c];
  float cx = L.colX[c], meia = t.h * 0.5f, yc = t.y - rolY + meia, v = dv[c];
  float yv = yc - v / (float)SEQ_MAX_DB * meia, d = fo ? 34.0f : 28.0f;
  char db[24];
  gfx_cor((GfxRect){ cx - 3.0f, t.y - rolY, 6.0f, t.h }, 0.5f, 1, 1, 1, 0.14f);
  gfx_cor((GfxRect){ cx - 11.0f, yc - 1.0f, 22.0f, 2.0f }, 0, 1, 1, 1, 0.28f);
  if (fabsf(yv - yc) > 0.5f)
    gfx_cor((GfxRect){ cx - 3.0f, fminf(yv, yc), 6.0f, fabsf(yv - yc) }, 0.5f, LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, pa);
  if (fo && !baixo()) gfx_cor((GfxRect){ cx - d * 0.5f - 12.0f, yv - d * 0.5f - 12.0f, d + 24.0f, d + 24.0f }, 0.5f,
                              LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, 0.30f);
  gfx_cor((GfxRect){ cx - d * 0.5f, yv - d * 0.5f, d, d }, 0.5f, 1, 1, 1, 1.0f);
  if (fo) gfx_anel_fora((GfxRect){ cx - d * 0.5f, yv - d * 0.5f, d, d }, 0.5f, 4.0f, 2.5f, 1, 1, 1, 1);
  dbTexto(v, db, sizeof db);
  textoCentro(fo ? TXT_G20B : TXT_G18R, db, cx, t.y - rolY - 44.0f, fo ? 1.0f : 0.72f);
  textoCentro(fo ? TXT_G20B : TXT_G18R, c == C_PREAMP ? i18n("PRÉ-AMP") : freqTexto(c - C_BANDA0), cx,
              t.y - rolY + t.h + 18.0f, fo ? 1.0f : 0.55f);
  alvo((GfxRect){ t.x, t.y - 20.0f, t.w, t.h + 40.0f }, NULL, paValor, c, 0);
  ponteiro_alvo_arrastavel();
}

static void knob(int i, int fo) {
  int c = i ? C_AGUDOS : C_GRAVES;
  GfxRect r = L.knob[i];
  float v = dv[c], f = fabsf(v) / (float)SEQ_MAX_DB * 0.375f, ang, raio, cx, cy;
  char db[24];
  r.y -= rolY;
  cx = r.x + r.w * 0.5f; cy = r.y + r.h * 0.5f; raio = r.w * 0.5f - 12.0f;
  gfx_cor(r, 0.5f, 1, 1, 1, 0.06f);
  gfx_arco(r, 6.0f, 0.625f, 0.75f, 1, 1, 1, 0.16f);
  if (f > 0.002f) gfx_arco(r, 6.0f, v >= 0 ? 0.0f : 1.0f - f, f, LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, 1.0f);
  ang = v / (float)SEQ_MAX_DB * 2.356194f;   // 135 graus
  gfx_cor((GfxRect){ cx + raio * sinf(ang) - 9.0f, cy - raio * cosf(ang) - 9.0f, 18.0f, 18.0f }, 0.5f, 1, 1, 1, 1.0f);
  dbTexto(v, db, sizeof db);
  textoCentro(TXT_G20B, db, cx, cy - 13.0f, 1.0f);
  textoCentro(TXT_G18R, i ? i18n("Agudos") : i18n("Graves"), cx, r.y + r.h + 12.0f, fo ? 1.0f : 0.6f);
  if (fo) gfx_anel_fora(r, 0.5f, 6.0f, 3.0f, 1, 1, 1, 1);
  alvo(L.knob[i], NULL, paValor, c, 0);
  ponteiro_alvo_arrastavel();
}

static void limitador(const SomEq *e, int fo) {
  GfxRect r = L.lim, sw;
  r.y -= rolY;
  sw = (GfxRect){ r.x, r.y + 10.0f, 76.0f, 40.0f };
  chave(sw, e->limitador, fo);
  texto(TXT_G21B, i18n("Limitador"), r.x + 96.0f, r.y + 4.0f, 1.0f);
  texto(TXT_ILHA_HORA, i18n("Evita distorção"), r.x + 96.0f, r.y + 34.0f, 0.55f);
  alvo(L.lim, NULL, paLim, 0, 0);
}

void eqtela_desenhar(Uint32 agora) {
  SomEq *e;
  float escAnt, dt, k, pa;
  GfxRect tela;
  if (!aberta) return;
  e = som_eq();
  dt = ultimo ? (float)(agora - ultimo) / 1000.0f : 0.0f;
  if (dt > 0.1f) dt = 0.1f;
  ultimo = agora;
  som_passo();   // grava o pendente e manda ao player sem esperar outro quadro
  escAnt = gfx_escala();
  gfx_escala_sair(eqEsc());
  montarLayout();
  // As barras andam ate o valor (troca de predefinicao anima); reduzidas: pulam.
  k = baixo() ? 1.0f : fminf(1.0f, dt * 14.0f);
  for (int c = 0; c < 13; c++) {
    float alvoV = (float)valorCtrl(c);
    dv[c] += (alvoV - dv[c]) * k;
    if (fabsf(alvoV - dv[c]) < 0.02f) dv[c] = alvoV;
  }
  if (!rolando) seguirFoco();
  if (rolY != rolAlvoY) {
    float kr = baixo() ? 1.0f : fminf(1.0f, dt * 12.0f);
    rolY += (rolAlvoY - rolY) * kr;
    if (fabsf(rolAlvoY - rolY) < 0.5f) rolY = rolAlvoY;
  }
  ponteiro_camada();
  ponteiro_rolagem(rolar);
  // Fundo opaco (nada por tras precisa ser desenhado): azul-marinho e duas luzes.
  tela = (GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H };
  gfx_cor(tela, 0, 0.027f, 0.063f, 0.102f, 1.0f);
  gfx_luz_canto(tela, 0, NV_TELA_W * 0.85f, 40.0f, 700.0f, 0.357f, 0.137f, 0.275f, 0.55f);
  gfx_luz_canto(tela, 0, NV_TELA_W * 0.08f, NV_TELA_H, 640.0f, 0.086f, 0.196f, 0.310f, 0.75f);
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);   // anteparo: nada por tras recebe o toque
  desenharTopo(e);
  desenharPresets(e);
  pa = e->ligado ? 1.0f : 0.35f;
  { GfxRect c = L.cartao; c.y -= rolY;
    gfx_cor(c, 28.0f / c.h, 1, 1, 1, 0.045f);
    gfx_anel(c, 28.0f / c.h, 1.0f, 1, 1, 1, 0.08f);
    // O divisor entre o pre-amp e as bandas.
    { float xd = (L.colX[0] + L.colX[1]) * 0.5f + 14.0f;
      gfx_cor((GfxRect){ xd - 1.0f, L.trilho[0].y - rolY - 20.0f, 2.0f, L.trilho[0].h + 40.0f }, 0, 1, 1, 1, 0.08f); } }
  if (L.linhas == 1) curvaLinha(0, 0, SEQ_BANDAS - 1, L.trilho[1].y - rolY + L.trilho[1].h * 0.5f, L.trilho[1].h * 0.5f, pa);
  else {
    curvaLinha(0, 0, 4, L.trilho[1].y - rolY + L.trilho[1].h * 0.5f, L.trilho[1].h * 0.5f, pa);
    curvaLinha(1, 5, 9, L.trilho[6].y - rolY + L.trilho[6].h * 0.5f, L.trilho[6].h * 0.5f, pa);
  }
  for (int c = 0; c <= 10; c++) barra(c, zona == Z_CTRL && foco[Z_CTRL] == c, pa);
  knob(0, zona == Z_CTRL && foco[Z_CTRL] == C_GRAVES);
  knob(1, zona == Z_CTRL && foco[Z_CTRL] == C_AGUDOS);
  limitador(e, zona == Z_CTRL && foco[Z_CTRL] == C_LIMITADOR);
  // A dica do controle (TV), embaixo a direita quando cabe.
  if (!modoCelular() && L.conteudoH <= NV_TELA_H) {
    const char *d = zona == Z_CTRL ? i18n("Setas: escolher e mudar 1 dB · Voltar sobe") : i18n("OK escolhe · Voltar fecha");
    TxtLinha t = txt_linha(TXT_ILHA_HORA, d, TX);
    txt_desenhar_alpha(t, L.x0 + L.w - (float)t.w, NV_TELA_H - 40.0f, 0.5f);
  }
  gfx_escala_sair(escAnt);
}
