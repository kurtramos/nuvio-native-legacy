// MY LIVE CHANNELS (drawings 1 and 16): the card on Home and the small page that moves or removes
// one (OK held on a card, or the row in the page of My channels). The list is in casavivo.c.
#include "casavivo.h"
enum { CV_LISTA = P27_CASAVIVO * 10 };
enum { CI_ESQ = 10, CI_DIR, CI_TIRA, CI_ABRE, CI_ITEM = 40 };
static int cvSel;
static int casaRadio(const RadEst *e, int muda) {
  char id[24];
  if (!muda) { radio_id(e, id); return casavivo_tem(id); }
  { int r = casavivo_radio(e); return r > 0; }
}
static void cvArte(int i, GfxRect r, float px, float a) {
  const CasaVivo *v = casavivo(i);
  GLuint t;
  float k = ra(r, px), asp, w, h;
  if (!v) return;
  gfx_cor(r, k, 0.085f, 0.09f, 0.115f, a);
  if (!simples()) gfx_luz_canto(r, k, r.x + r.w, r.y, r.w * 0.8f, ac[0], ac[1], ac[2], 0.30f * a);
  if (!(t = v->logo[0] ? tex_obter_larg(v->logo, r.w * 0.5f) : 0)) { IC(v->radio ? "aj_radio-tower" : "aj_tv", r.x + r.w * 0.5f - r.h * 0.16f, r.y + r.h * 0.26f, r.h * 0.32f, C2); return; }
  asp = tex_aspecto(v->logo); if (asp < 0.2f) asp = 1.0f;
  w = r.w * 0.44f; h = w / asp; if (h > r.h * 0.42f) { h = r.h * 0.42f; w = h * asp; }
  gfx_logo((GfxRect){ r.x + (r.w - w) * 0.5f, r.y + r.h * 0.40f - h * 0.5f, w, h }, t, a);
}
void casavivo_cartao(const ColFolder *f, GfxRect r, float alfa) {
  int i = casavivo_indice(f);
  float u = U, pad, y, fr, w;
  const CasaVivo *v = casavivo(i);
  char p[200], ate[12], m[80], s[240];
  TxtEstilo e1, e2, b;
  if (!v || alfa < 0.05f) return;
  cores();
  U = anim_clamp(r.w / 370.0f, 0.75f, 2.4f); pad = 15.0f * U; w = r.w - 2.0f * pad;
  casavivo_agora(i, p, sizeof p, ate, sizeof ate, &fr);
  if (!f->cover[0] || !tex_obter_larg(f->cover, r.w)) cvArte(i, r, 14, 1.0f);
  degrade((GfxRect){ r.x, r.y + r.h * 0.40f, r.w, r.h * 0.60f }, 0.0f, 0.93f);
  b = E(12.0f, 1); idioma_maiusc(m, sizeof m, i18n(v->radio ? "Rádio" : "Ao vivo"));
  { float lw = larg(b, m) + 32.0f * U, h = 23.0f * U; GfxRect c = { r.x + 12.0f * U, r.y + 12.0f * U, lw, h };
    gfx_cor(c, ra(c, 7), 0.90f, 0.15f, 0.18f, 1); gfx_cor((GfxRect){ c.x + 10.0f * U, c.y + h * 0.5f - 3.0f * U, 6.0f * U, 6.0f * U }, 0.5f, 1, 1, 1, 0.85f);
    T(b, m, c.x + 22.0f * U, c.y + (h - altE(b)) * 0.5f, lw, C1); }
  y = r.y + r.h - 13.0f * U;
  if (p[0]) { y -= 4.0f * U; gfx_cor((GfxRect){ r.x + pad, y, w, 4.0f * U }, 0.5f, 1, 1, 1, 0.28f); gfx_cor((GfxRect){ r.x + pad, y, fmaxf(4.0f * U, w * anim_clamp(fr, 0, 1)), 4.0f * U }, 0.5f, 1, 1, 1, 1); y -= 7.0f * U; }
  if (v->radio) snprintf(s, sizeof s, "%s", v->est.lugar[0] ? v->est.lugar : v->est.genero);
  else if (p[0]) { char z[40]; snprintf(z, sizeof z, i18n("até %s"), ate); snprintf(s, sizeof s, "%s · %s", p, z); } else s[0] = 0;
  e2 = E(12.5f, 0);
  if (s[0]) { y -= altE(e2); T(e2, s, r.x + pad, y, w, C2); }
  e1 = cabe(18, 13, 1, v->nome, w);
  T(e1, v->nome, r.x + pad, y - altE(e1) - 1.0f * U, w, C1);
  U = u;
}
static int cvTem(void) { return 1; }
static void cvAbrirEm(int i) { cvSel = i >= 0 && i < casavivo_n() ? i : 0; irPara(CV_LISTA, CI_ITEM + cvSel); }
static void cvAbrir(void) { cvAbrirEm(0); }
static void cvDesenhar(int p) {
  float x, w, y, y0, h = 66.0f * U;
  int n = casavivo_n();
  const CasaVivo *v;
  (void)p;
  fundo(NULL, 0);
  y0 = y = topo(i18n("Início"), i18n("Meus canais ao vivo")); x = x0(); w = cel() ? lar() : Q(1120);
  if (!n) { P(E(18, 0), i18n("No Guia de TV, segure OK num canal e escolha Mostrar no Início."), x, y + 10.0f * U, w, C2, 4); pe(i18n("Voltar")); return; }
  if (cvSel >= n) cvSel = n - 1;
  if (!cel() && foco >= CI_ITEM) cvSel = foco - CI_ITEM;
  v = casavivo(cvSel);
  { float by = cel() ? y : Q(150), bx = cel() ? x : x + w + Q(40), bw = cel() ? (w - 12.0f * U) * 0.5f : LW - x0() - bx, bh = 48.0f;
    const char *a = i18n("Mover para a esquerda"), *b = i18n("Mover para a direita"), *c = i18n("Tirar do Início"), *d = i18n("Assistir");
    if (!cel()) {
      GfxRect r = { bx, by, bw, bw * 9.0f / 16.0f };
      char q[200], ate[12];
      cvArte(cvSel, r, 20, 1); gfx_vidro_aro(r, ra(r, 20), 1.4f, 1, 1, 1, 0.18f); by += r.h + 14.0f * U;
      casavivo_agora(cvSel, q, sizeof q, ate, sizeof ate, NULL);
      T(E(22, 1), v->nome, bx, by, bw, C1); by += 32.0f * U;
      T(E(15, 0), q[0] ? q : v->radio ? v->est.lugar : i18n("Ao vivo"), bx, by, bw, C3); by += 40.0f * U;
      botao(CI_ABRE, bx, by, bw, bh, d, "aj_play", 1); by += 58.0f * U;
      botao(CI_ESQ, bx, by, bw, bh, a, "aj_arrow-left", 0); by += 58.0f * U;
      botao(CI_DIR, bx, by, bw, bh, b, "aj_arrow-right", 0); by += 58.0f * U;
      botao(CI_TIRA, bx, by, bw, bh, c, "aj_trash-2", 0);
    } else {
      botao(CI_ABRE, x, y, bw, bh, d, "aj_play", 1); botao(CI_TIRA, x + bw + 12.0f * U, y, bw, bh, c, "aj_trash-2", 0); y += 58.0f * U;
      botao(CI_ESQ, x, y, bw, bh, a, "aj_arrow-up", 0); botao(CI_DIR, x + bw + 12.0f * U, y, bw, bh, b, "aj_arrow-down", 0); y += 64.0f * U; y0 = y;
    } }
  gfx_recorte(0, y0 - 4, cel() ? LW : x + w + Q(20), LH - y0 - (cel() ? 0.0f : 54.0f * U)); cy0 = y0; cy1 = LH - (cel() ? 0.0f : 54.0f * U);
  for (int i = 0; i < n; i++) {
    const CasaVivo *q = casavivo(i);
    char pr[200], ate[12], num[8];
    float ly = y + h * (float)i - rol;
    if (ly + h < y0 - h || ly > LH) continue;
    casavivo_agora(i, pr, sizeof pr, ate, sizeof ate, NULL); snprintf(num, sizeof num, "%d", i + 1);
    if (i == cvSel) gfx_cor((GfxRect){ x, ly, w, h }, ra((GfxRect){ x, ly, w, h }, 13), 1, 1, 1, 0.08f);
    linha(CI_ITEM + i, x, ly, w, h, q->radio ? "aj_radio-tower" : "aj_tv", q->nome, pr[0] ? pr : q->radio ? q->est.lugar : NULL, num, -1);
  }
  rolMax = fmaxf(0.0f, h * (float)n - (cy1 - y0)); gfx_sem_recorte();
  if (foco >= CI_ITEM) seguir(cy0, cy1);
  cy0 = 0; cy1 = LH;
  pe(i18n("OK assiste · ▶ mover ou tirar · Voltar"));
}
static void cvVoltar(int p) { (void)p; if (!cel() && foco < CI_ITEM && casavivo_n()) { foco = CI_ITEM + cvSel; return; } p27_fechar(); }
static void cvTocar(int i) {
  const CasaVivo *v = casavivo(i);
  if (!v) return;
  if (v->radio) { LtItem it[CASAVIVO_MAX]; int n = 0, k = 0; for (int j = 0; j < casavivo_n(); j++) if (casavivo(j)->radio) { if (j == i) k = n; radio_item(&casavivo(j)->est, &it[n++]); } lmus_tocar_lista(it, n, k); irPara(RD_TOCA, RI_PLAY); return; }
  ped.que = P27P_CANAL; snprintf(ped.id, sizeof ped.id, "%s", v->id); snprintf(ped.titulo, sizeof ped.titulo, "%s", v->nome); snprintf(ped.url, sizeof ped.url, "%s", v->base);
}
static void cvAtivar(int p, int id) {
  (void)p;
  if (id >= CI_ITEM) { if (cel()) { cvSel = id - CI_ITEM; return; } cvTocar(id - CI_ITEM); return; }
  if (id == CI_ABRE) cvTocar(cvSel);
  else if (id == CI_ESQ) { casavivo_mover(cvSel, -1); if (cvSel) cvSel--; }
  else if (id == CI_DIR) { casavivo_mover(cvSel, 1); if (cvSel + 1 < casavivo_n()) cvSel++; }
  else if (id == CI_TIRA) { casavivo_tirar(cvSel); p27_avisar(i18n("Saiu do Início")); foco = casavivo_n() ? CI_ITEM + (cvSel < casavivo_n() ? cvSel : casavivo_n() - 1) : I_VOLTAR; }
}
// Called each frame, open or not.
static void cvPasso(Uint32 agora) {
  int v;
  casavivo_passo(agora);
  if (!(v = casavivo_pediu())) return;
  if (v < 0) cvAbrirEm(-v - 1); else cvTocar(v - 1);
}
