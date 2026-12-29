// See visualtela.h. MEASURES: px of the approved drawing (TV 1280x720, phone 390 wide) times U, as in
// lmaddontela.c. Wide screens: three cards side by side, the chosen one larger. Upright: the chosen one
// large on top, three rows under it. Everything is measured to fit, so nothing scrolls.
#include "visualtela.h"
#include "ajustes.h"
#include "anim.h"
#include "escala.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "ponteiro.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static int aberta, qual, sel, noBotao, botao;   // noBotao: the focus is on the two buttons (0 = use, 1 = try)
static int prova = -1, pediu;                   // the look on loan
static float vk[3];                             // 0..1: how much each card is the chosen one
static Uint32 antes;

static int cel(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile();
#else
  return 0;
#endif
}
static float esc(void) { return cel() ? escala_min(1.75f) * layout_toque_fator() : 1.0f; }
static float U = 1.5f;

static int atual(void) { return qual == VT_TUBE ? ajustes_lt_design() : ajustes_arena_design(); }
void visualtela_abrir(int q) {
  aberta = 1; qual = q == VT_TUBE; prova = -1; pediu = 0; antes = 0;
  sel = atual(); noBotao = botao = 0;
  for (int i = 0; i < 3; i++) vk[i] = i == sel;
}
void visualtela_fechar(void) { aberta = 0; prova = -1; pediu = 0; }
int  visualtela_aberta(void) { return aberta && prova < 0; }
int  visualtela_prova(int q) { return prova >= 0 && q == qual ? prova : -1; }
int  visualtela_provando(void) { return prova >= 0; }
int  visualtela_pediu_prova(void) { int v = pediu; pediu = 0; return v; }
void visualtela_voltou(void) { if (prova >= 0) { noBotao = 1; botao = 0; } prova = -1; pediu = 0; antes = 0; }

static void usar(void) {
  if (qual == VT_TUBE) ajustes_lt_design_definir(sel); else ajustes_arena_design_definir(sel);
  visualtela_fechar();
}
static void ativar(int b) { if (!b) usar(); else { prova = sel; pediu = 1 + qual; } }
static void escolher(int i) { sel = i < 0 ? 0 : i > 2 ? 2 : i; }

void visualtela_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  if (nv_tecla_voltar(e)) { visualtela_fechar(); return; }
  switch (k) {
    case SDLK_LEFT:  if (noBotao) botao = 0; else escolher(sel - 1); break;
    case SDLK_RIGHT: if (noBotao) botao = 1; else escolher(sel + 1); break;
    case SDLK_UP:    noBotao = 0; break;
    case SDLK_DOWN:  if (!noBotao) { noBotao = 1; botao = 0; } break;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (e->key.repeat) break;
      if (noBotao) ativar(botao); else { noBotao = 1; botao = 0; }   // the buttons say what comes next
      break;
    default: break;
  }
}

// --- drawing ---------------------------------------------------------------------------------------------
static const char *const NOME[2][3] = { { "V1 · Clássico", "V2 · Estádio", "V3 · Capa de jornal" }, { "V1 · Clássico", "V2 · Cinema", "V3 · Canais" } };
static const char *const TEXTO[2][3] = {
  { "O que você tem hoje, sem tirar nada.", "O próprio estádio, nas cores dos times.", "Números enormes. Leve nas caixinhas simples." },
  { "O que você tem hoje, sem tirar nada.", "Um cinema iluminado pelo vídeo que você escolhe.", "Não aperte nada. Seus canais já começam tocando." } };

static void ptCartao(int i, int b) { (void)b; escolher(i); }
static void ptBotao(int i, int b) { (void)b; noBotao = 1; botao = i; ativar(i); }
static void ptFoco(int i, int b) { (void)b; noBotao = 1; botao = i; }
static void ptVoltar(int a, int b) { (void)a; (void)b; visualtela_fechar(); }

static TxtEstilo G(float px) {   // bold, the nearest below
  static const struct { int c; TxtEstilo e; } B[] = { { 18, TXT_AJ_CHIP }, { 20, TXT_G20B }, { 22, TXT_ILHA_SECAO }, { 24, TXT_ILHA_NOME },
    { 26, TXT_G26B }, { 28, TXT_G28B }, { 30, TXT_G30B }, { 33, TXT_AJ_INSP }, { 36, TXT_ILHA_PERGUNTA }, { 40, TXT_ILHA_TITULO }, { 50, TXT_NOV_TITULO } };
  int k = 0;
  for (int i = 0; i < (int)(sizeof B / sizeof *B); i++) if ((float)B[i].c <= px * U + 0.6f) k = i;
  return B[k].e;
}
static TxtEstilo M(float px) { float q = px * U + 0.6f; return q >= 28 ? TXT_G28R : q >= 25 ? TXT_DET_META : q >= 24 ? TXT_ILHA_CORPO : q >= 22 ? TXT_AJ_TEXTO : TXT_AJ_SUB; }
static float altLinha(TxtEstilo e) { return (float)txt_linha(e, "Ag", 255, 255, 255, 255).h; }
// A paragraph, centred when it is one line, else to the left of `x`. Returns its height.
static float par(TxtEstilo e, const char *s, float x, float y, float w, int centro, float a, int max) {
  float lh = altLinha(e) * 1.16f;
  if ((float)txt_largura(e, s) <= w || max < 2) {
    TxtLinha t = txt_linha_corta(e, s, 214, 218, 226, 255, w);
    txt_desenhar_alpha(t, centro ? x + (w - t.w) * 0.5f : x, y, a);
    return lh;
  }
  if (centro) {   // two balanced lines, each in the middle
    char b[2][220];
    size_t n = strlen(s), m = 0;
    for (size_t i = 0; i < n && i < 200; i++) if (s[i] == ' ' && (!m || (i > n / 2 ? i - n / 2 : n / 2 - i) < (m > n / 2 ? m - n / 2 : n / 2 - m))) m = i;
    if (m) {
      snprintf(b[0], sizeof b[0], "%.*s", (int)m, s); snprintf(b[1], sizeof b[1], "%s", s + m + 1);
      for (int i = 0; i < 2; i++) { TxtLinha t = txt_linha_corta(e, b[i], 214, 218, 226, 255, w); txt_desenhar_alpha(t, x + (w - t.w) * 0.5f, y + lh * (float)i, a); }
      return lh * 2.0f;
    }
  }
  return txt_bloco_corta(e, s, 214, 218, 226, x, y, w, lh, a, max);
}
static void foto(GfxRect r, int i, float raio, float a) {
  char rel[64], p[1024];
  GLuint t;
  gfx_cor(r, raio / r.h, 0.07f, 0.08f, 0.11f, a);
  snprintf(rel, sizeof rel, "guia20/visual-%s-%d.jpg", qual ? "tube" : "arena", i + 1);
  gfx_arte_caminho(rel, p, sizeof p);
  if ((t = tex_obter_larg(p, r.w))) {
    gfx_tex_aspect_atual = 16.0f / 9.0f;
    gfx_rect(r, t, GFX_ARTE_M6, 0, 0, 0, raio / r.h, 1, 1, 1, a);
    gfx_tex_aspect_atual = 0.0f;
  }
  gfx_anel(r, raio / r.h, 1.5f, 1, 1, 1, 0.20f * a);
}
static void alvo(GfxRect r, PonteiroFn f, PonteiroFn at, int a) {
  if (cel()) {
    float m = 132.0f * layout_toque_fator() / esc();
    if (r.h < m) { r.y -= (m - r.h) * 0.5f; r.h = m; }
    if (r.w < m) { r.x -= (m - r.w) * 0.5f; r.w = m; }
  }
  ponteiro_alvo(r.x, r.y, r.w, r.h, f, at, a, 0);
}
// "V2" in a pill and the name: "V2 · Estádio" cut at the dot. `cx` = the middle, or the left edge.
static float nome(int i, float cx, float y, float max, int centro, TxtEstilo e, float a) {
  const char *s = i18n(NOME[qual][i]), *p = strstr(s, "\xc2\xb7");
  char v[8] = "";
  TxtLinha tv, t;
  float pw, h = altLinha(e), x, ph;
  if (p && p - s < 7) { snprintf(v, sizeof v, "%.*s", (int)(p - s), s); while (v[0] && v[strlen(v) - 1] == ' ') v[strlen(v) - 1] = 0; for (s = p + 2; *s == ' ';) s++; }
  tv = txt_linha(G(12.0f), v, 236, 239, 244, 255);
  pw = v[0] ? tv.w + 18.0f * U : 0.0f; ph = tv.h + 7.0f * U;
  t = txt_linha_corta(e, s, 246, 247, 249, 255, max - pw - 9.0f * U);
  x = centro ? cx - (pw + 9.0f * U + t.w) * 0.5f : cx;
  if (v[0]) {
    GfxRect r = { x, y + (h - ph) * 0.5f, pw, ph };
    gfx_cor(r, 0.5f, 1, 1, 1, 0.12f * a); gfx_anel(r, 0.5f, 1.5f, 1, 1, 1, 0.26f * a);
    txt_desenhar_alpha(tv, x + 9.0f * U, y + (h - tv.h) * 0.5f, a);
    x += pw + 9.0f * U;
  }
  txt_desenhar_alpha(t, x, y, a);
  return h;
}
static float botaoW(int b, float h) { return (float)txt_largura(G(16.0f), i18n(b ? "Testar primeiro" : sel == atual() ? "Continuar com este" : "Usar este visual")) + 26.0f * U + h * 0.9f; }
static void desBotao(int b, GfxRect r) {
  const char *s = i18n(b ? "Testar primeiro" : sel == atual() ? "Continuar com este" : "Usar este visual");
  int c = b ? 246 : 14;
  float is = 18.0f * U, vao = 9.0f * U, x;
  TxtLinha t = txt_linha_corta(G(16.0f), s, c, c, c + 4, 255, r.w - is - vao - 20.0f * U);
  if (!b) gfx_cor(r, 0.5f, 0.968f, 0.968f, 0.958f, 1.0f);
  else { gfx_cor(r, 0.5f, 1, 1, 1, 0.12f); gfx_anel(r, 0.5f, 1.5f, 1, 1, 1, 0.24f); }
  x = r.x + (r.w - t.w - is - vao) * 0.5f;
  gfx_icone((GfxRect){ x, r.y + (r.h - is) * 0.5f, is, is }, b ? "aj_play" : "aj_check", c / 255.0f, c / 255.0f, c / 255.0f, 1.0f);
  txt_desenhar(t, x + is + vao, r.y + (r.h - t.h) * 0.5f);
  if (!cel() && noBotao && botao == b) gfx_anel_fora(r, 0.5f, 4.5f, 4.0f, 1, 1, 1, 0.96f);
  alvo(r, ptFoco, ptBotao, b);
}
static void botoes(float cx, float y, float h, float max) {
  float w0 = botaoW(0, h), w1 = botaoW(1, h), vao = 12.0f * U, x;
  if (w0 + w1 + vao > max || max < 520.0f * U) { float f = (max - vao) / (w0 + w1); w0 *= f; w1 *= f; }   // narrow: the whole width
  x = cx - (w0 + w1 + vao) * 0.5f;
  desBotao(0, (GfxRect){ x, y, w0, h }); desBotao(1, (GfxRect){ x + w0 + vao, y, w1, h });
}
static void desenhar(Uint32 agora) {
  float W = NV_LAYOUT_REAL_W / esc(), H = NV_LAYOUT_REAL_H / esc(), dt = antes ? fminf(0.05f, (float)(agora - antes) / 1000.0f) : 1.0f;
  float m, topo, bh, ac[3];
  int emPe = W < H * 1.02f && W < 900.0f * U, baixo = H < 480.0f * U, peq = baixo || W < 940.0f * U;
  TxtEstilo eT, eS;
  const char *tit = i18n(qual ? "Escolha o seu LegacyTube" : "Escolha a sua Legacy Arena"), *subt = i18n("Três visuais, os mesmos botões e nada se perde. Mude quando quiser; cada perfil tem o seu.");
  antes = agora;
  for (int i = 0; i < 3; i++) vk[i] = ajustes_animacoes_reduzidas() ? (float)(i == sel) : anim_mola(vk[i], (float)(i == sel), dt, 14.0f);
  ponteiro_camada();
  ponteiro_alvo(0, 0, W, H, NULL, NULL, 0, 0);
  // The room: dark, with two lights: the live colour of the app and the one of this area.
  gfx_cor((GfxRect){ 0, 0, W, H }, 0, 0.026f, 0.030f, 0.046f, 1.0f);
  ajustes_acento_tinta(&ac[0], &ac[1], &ac[2]);
  if (!gfx_efeitos_minimos()) {
    gfx_luz_canto((GfxRect){ 0, 0, W, H }, 0, W * 0.10f, 0, fmaxf(W, H) * 0.62f, ac[0], ac[1], ac[2], 0.20f);
    if (qual) gfx_luz_canto((GfxRect){ 0, 0, W, H }, 0, W * 0.85f, H, fmaxf(W, H) * 0.60f, 0.06f, 0.55f, 0.46f, 0.24f);
    else gfx_luz_canto((GfxRect){ 0, 0, W, H }, 0, W * 0.85f, H, fmaxf(W, H) * 0.60f, 0.85f, 0.42f, 0.10f, 0.22f);
  }
  m = fmaxf((emPe ? 18.0f : cel() ? 28.0f : 48.0f) * U, fmaxf(nv_inset_e, nv_inset_d) / esc() + 14.0f * U);
  topo = nv_inset_t / esc() + (baixo || emPe ? 12.0f : 58.0f) * U;
  bh = (cel() ? 48.0f : 52.0f) * U;
  if (cel()) {   // a way back for the finger
    GfxRect r = { m, topo, 40.0f * U, 40.0f * U };
    gfx_cor(r, 0.5f, 1, 1, 1, 0.09f); gfx_anel(r, 0.5f, 1.5f, 1, 1, 1, 0.18f);
    gfx_icone((GfxRect){ r.x + 11.0f * U, r.y + 11.0f * U, 18.0f * U, 18.0f * U }, "aj_chevron-left", 0.96f, 0.97f, 0.98f, 1.0f);
    alvo(r, NULL, ptVoltar, 0);
  }
  if (emPe) {
    float w = W - 2.0f * m, base = H - nv_inset_b / esc() - 16.0f * U, y = topo, rh, ph, h, yb = base - bh;
    TxtLinha t;
    eT = G(22.0f); while (eT != G(16.0f) && (float)txt_largura(eT, tit) > w - 52.0f * U) eT = eT == G(22.0f) ? G(19.0f) : G(16.0f);
    t = txt_linha_corta(eT, tit, 247, 248, 250, 255, w - 52.0f * U);
    txt_desenhar(t, m + 52.0f * U, y + (40.0f * U - t.h) * 0.5f);
    y += 40.0f * U + 10.0f * U;
    y += par(M(14.0f), subt, m, y, w, 0, 0.86f, 3) + 14.0f * U;
    rh = fminf(96.0f * U, fmaxf(68.0f * U, (yb - y) * 0.17f));
    ph = fminf(w * 9.0f / 16.0f, yb - y - 3.0f * (rh + 8.0f * U) - 22.0f * U);
    if (ph > 90.0f * U) {   // the chosen one, large
      GfxRect r = { m + (w - ph * 16.0f / 9.0f) * 0.5f, y, ph * 16.0f / 9.0f, ph };
      foto(r, sel, 16.0f * U, 1.0f);
      y += ph + 14.0f * U;
    }
    for (int i = 0; i < 3; i++) {
      GfxRect r = { m, y, w, rh }, f;
      float raio = 16.0f * U / rh, fh = rh - 16.0f * U, x;
      gfx_cor(r, raio, 1, 1, 1, i == sel ? 0.13f : 0.06f);
      if (i == sel) gfx_anel(r, raio, 2.0f * U, 1, 1, 1, 0.92f); else gfx_anel(r, raio, 1.5f, 1, 1, 1, 0.14f);
      f = (GfxRect){ r.x + 8.0f * U, r.y + 8.0f * U, fh * 16.0f / 9.0f, fh };
      foto(f, i, 9.0f * U, 1.0f);
      x = f.x + f.w + 12.0f * U;
      h = altLinha(G(16.0f)) + altLinha(M(13.0f)) * 1.16f * ((float)txt_largura(M(13.0f), i18n(TEXTO[qual][i])) > r.x + r.w - 10.0f * U - x ? 2.0f : 1.0f);
      nome(i, x, r.y + (rh - h) * 0.5f, r.x + r.w - 10.0f * U - x, 0, G(16.0f), 1.0f);
      par(M(13.0f), i18n(TEXTO[qual][i]), x, r.y + (rh - h) * 0.5f + altLinha(G(16.0f)) + 1.0f * U, r.x + r.w - 10.0f * U - x, 0, 0.80f, 2);
      alvo(r, NULL, ptCartao, i);
      y += rh + 8.0f * U;
    }
    botoes(W * 0.5f, fminf(yb, y + 14.0f * U), bh, w);
    return;
  }
  { float w = W - 2.0f * m, vao = (baixo ? 18.0f : 32.0f) * U, base = H - nv_inset_b / esc() - (baixo ? 12.0f : cel() ? 26.0f : 60.0f) * U, y = topo, hT, wB, x, yC, yb, meio;
    TxtLinha t;
    eT = G(baixo ? 20.0f : 33.0f); eS = M(peq ? 14.0f : 17.0f);
    t = txt_linha_corta(eT, tit, 247, 248, 250, 255, w - (cel() ? 110.0f * U : 0.0f));
    txt_desenhar(t, (W - t.w) * 0.5f, y); y += t.h + (baixo ? 2.0f : 10.0f) * U;
    y += par(eS, subt, m + (cel() ? 52.0f * U : 0.0f), y, w - (cel() ? 104.0f * U : 0.0f), 1, 0.80f, 2) + (baixo ? 10.0f : 26.0f) * U;
    hT = (baixo ? 8.0f : 18.0f) * U + altLinha(G(peq ? 16.0f : 22.0f)) + 4.0f * U + altLinha(eS) * 1.16f * 2.0f;   // name and two lines
    yb = base - bh;
    wB = (w - 2.0f * vao) / (1.0f + 2.0f * 0.785f);
    wB = fminf(wB, fmaxf(120.0f * U, yb - (baixo ? 8.0f : 22.0f) * U - y - hT) * 16.0f / 9.0f);
    { float hC = wB * 9.0f / 16.0f, sobra = yb - 22.0f * U - y - hT - hC; if (sobra > 0.0f) { y += sobra * 0.42f; yb -= sobra * 0.30f; } meio = y + hC * 0.5f; yC = y + hC; }
    { float tot = 2.0f * vao; for (int i = 0; i < 3; i++) tot += wB * (0.785f + 0.215f * vk[i]); x = (W - tot) * 0.5f; }
    for (int i = 0; i < 3; i++) {
      float cw = wB * (0.785f + 0.215f * vk[i]), ch = cw * 9.0f / 16.0f, a = 0.72f + 0.28f * vk[i], yn = yC + (baixo ? 8.0f : 18.0f) * U;
      GfxRect r = { x, meio - ch * 0.5f, cw, ch };
      foto(r, i, 16.0f * U, a);
      if (i == sel) gfx_anel_fora(r, 16.0f * U / ch, !noBotao && !cel() ? 5.0f : 3.0f, 4.0f, 1, 1, 1, !noBotao || cel() ? 0.96f : 0.55f);
      nome(i, x + cw * 0.5f, yn, cw + vao * 0.8f, 1, G(peq ? 16.0f : 22.0f), a);
      par(eS, i18n(TEXTO[qual][i]), x - vao * 0.35f, yn + altLinha(G(peq ? 16.0f : 22.0f)) + 4.0f * U, cw + vao * 0.7f, 1, a * 0.82f, 2);
      ponteiro_alvo(r.x, r.y, r.w, r.h + hT, NULL, ptCartao, i, 0);
      x += cw + vao;
    }
    botoes(W * 0.5f, yb, bh, w); }
}
void visualtela_desenhar(Uint32 agora) {
  float fora = gfx_escala();
  if (!visualtela_aberta()) return;
  U = cel() ? 3.0f / 1.75f : 1.5f;
  gfx_escala_sair(esc());
  desenhar(agora);
  gfx_escala_sair(fora);
}
