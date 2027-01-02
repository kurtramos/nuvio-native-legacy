// THE SECOND HALF OF THE PAGE KIT (paginakit.inc): header, clock, capsules, rows, pictures and
// the scroll that follows the focus. Taken out of the road maps for p27.c to use too. Whoever
// includes it defines before: I_VOLTAR, rol, focarFoco, aviso, avisoEm.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-const-variable"
#define HEX(r, g, b, a) (((unsigned)(r) << 24) | ((unsigned)(g) << 16) | ((unsigned)(b) << 8) | (unsigned)((a) * 255.0f + 0.5f))
static const Cor CEU = { 141, 189, 255 }, TINTA = { 11, 12, 16 };
static float ir(float de, float para) { float d = para - de; return anim_politica_reduzida || fabsf(d) < 1.0f ? para : de + d * 0.24f; }
static Cor cAc(void) { Cor c = cAcT; (void)CEU; return c; }
static void barra(float x, float y, float w, float h, float f) {
  GfxRect r = { x, y, w, h };
  gfx_cor(r, 0.5f, 1, 1, 1, 0.20f);
  r.w = w * anim_clamp(f, 0.0f, 1.0f);
  if (r.w > h) gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 1.0f);
}
static void capa(const char *url, GfxRect r, float px, float a) {
  GLuint t = url[0] ? tex_obter_larg(url, r.w) : 0;
  float k = ra(r, px);
  if (!t) { gfx_cor(r, k, 0.16f, 0.17f, 0.20f, 0.92f * a); return; }
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(r, t, GFX_CARD, 0, 0, 0, k, 0, 0, 0, a);
  gfx_card_forcar_cover_atual = 0.0f; gfx_tex_aspect_atual = 0.0f;
}
static void degrade(GfxRect r, float a0, float a1) {
  static const float PT[2] = { 0.0f, 1.0f };
  const unsigned c[2] = { HEX(5, 7, 11, a0), HEX(5, 7, 11, a1) };
  gfx_degrade(r, 0, 0, 2, PT, c);
}
static float selo(float x, float y, const char *s, const char *ic, int cheio) {
  TxtEstilo e = E(cel() ? 13.0f : 13.5f, 1);
  float h = 26.0f * U, vi = ic ? 19.0f * U : 0.0f, w = larg(e, s) + vi + 22.0f * U;
  GfxRect r = { x, y, w, h };
  Cor c = cheio ? cTinta : C1;
  if (cheio) gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 1.0f); else gfx_cor(r, 0.5f, 0.17f, 0.18f, 0.21f, 0.88f);
  if (ic) IC(ic, x + 10.0f * U, y + 6.5f * U, 13.0f * U, c);
  T(e, s, x + 11.0f * U + vi, y + (h - altE(e)) * 0.5f, w, c);
  return w;
}
static float x0(void) { return cel() ? fmaxf(16.0f * U, (LW - 560.0f * U) * 0.5f) : 56.0f * U; }
static float lar(void) { return LW - 2.0f * x0(); }
static void fundo(const char *arte, float forca) {
  GfxRect t = { 0, 0, LW, LH };
  float g = fmaxf(LW, LH);
  gfx_cor(t, 0, 0.027f, 0.031f, 0.043f, 1.0f);
  if (arte && arte[0]) {
    float h = cel() ? fminf(LH * 0.42f, LW * 0.75f) : LH;
    capa(arte, (GfxRect){ 0, 0, LW, h }, 0, forca);
    degrade((GfxRect){ 0, 0, LW, h * 0.6f }, 0.60f, 0.90f);
    degrade((GfxRect){ 0, h * 0.6f, LW, h * 0.4f + 1.0f }, 0.90f, 1.0f);
    return;
  }
  gfx_luz_canto(t, 0, LW * 0.04f, 0.0f, g * 0.50f, ac[0], ac[1], ac[2], 0.24f);
  gfx_luz_canto(t, 0, LW, LH, g * 0.45f, ac[0] * 0.8f, ac[1] * 0.8f, ac[2] * 0.8f, 0.18f);
}
static void relogio(void) {
  TxtEstilo h = E(19, 1);
  char hm[16];
  time_t a = time(NULL);
  struct tm *l = localtime(&a);
  const ContaPerfil *pf = perfis_item_ativo();
  float av = pf ? 26.0f * U : 0.0f, w;
  GfxRect r;
  if (!l || cel() || !ajustes_relogio_ligado()) return;
  if (ajustes_relogio_12h()) snprintf(hm, sizeof hm, "%d:%02d %s", l->tm_hour % 12 ? l->tm_hour % 12 : 12, l->tm_min, l->tm_hour < 12 ? "AM" : "PM");
  else snprintf(hm, sizeof hm, "%02d:%02d", l->tm_hour, l->tm_min);
  w = larg(h, hm) + 36.0f * U + (pf ? av + 6.0f * U : 0.0f); r = (GfxRect){ LW - 32.0f * U - w, 20.0f * U, w, 42.0f * U };
  gfx_cor(r, 0.5f, 0.04f, 0.043f, 0.06f, 0.7f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.14f);
  T(h, hm, r.x + 18.0f * U, r.y + (r.h - altE(h)) * 0.5f, w, C1);
  if (pf) pessoas_avatar((GfxRect){ r.x + r.w - av - 10.0f * U, r.y + (r.h - av) * 0.5f, av, av }, pf->avatarUrl, pf->nome, 0x4A5568u, E(12, 1), 1.0f);
}
static float setaVoltar(float x, float y) {
  float b = 44.0f * U;
  GfxRect r = { x, y, b, b };
  if (!cel()) return 0.0f;
  gfx_cor(r, 0.5f, 1, 1, 1, 0.09f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.18f);
  IC("aj_chevron-left", x + 11.0f * U, y + 11.0f * U, 22.0f * U, C1);
  item(I_VOLTAR, r);
  return b + 14.0f * U;
}
static float topo(const char *cima, const char *titulo) {
  float x = x0(), y = (cel() ? 20.0f : 24.0f) * U, dx = setaVoltar(x, y), w = lar() - dx - (cel() ? 0.0f : 160.0f * U);
  TxtEstilo c = E(cel() ? 13.5f : 14.0f, 1), t = cabe(cel() ? 23.0f : 28.0f, 15, 1, titulo, w);
  T(c, cima, x + dx, y, w, C3);
  T(t, titulo, x + dx, y + altE(c) + 2.0f * U, w, C1);
  relogio();
  return cel() ? y + fmaxf(44.0f * U, altE(c) + altE(t)) + 14.0f * U : 104.0f * U;
}
static void pe(const char *s) { if (!cel()) { TxtEstilo e = cabe(15, 11, 0, s, lar()); T(e, s, x0(), LH - 40.0f * U, lar(), C3); } }
static void avisoDesenhar(void) {
  TxtEstilo e = E(16, 1);
  float w;
  GfxRect r;
  if (!avisoEm || SDL_GetTicks() - avisoEm > 3500u) { avisoEm = 0; return; }
  w = fminf(larg(e, aviso) + 44.0f * U, LW - 32.0f * U);
  r = (GfxRect){ (LW - w) * 0.5f, LH - 112.0f * U, w, 46.0f * U };
  gfx_cor(r, 0.5f, 0.09f, 0.10f, 0.13f, 0.97f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.22f);
  T(e, aviso, r.x + 22.0f * U, r.y + (r.h - altE(e)) * 0.5f, w - 40.0f * U, C1);
}
static void linhaFundo(int id, GfxRect r) { if (emFoco(id)) gfx_cor(r, ra(r, 13), ac[0], ac[1], ac[2], 0.34f); item(id, r); }
// icon, title, a line under it; `sw` 0/1 = a switch, -1 = none; `v` = a value at the right
static void linha(int id, float x, float y, float w, float h, const char *ic, const char *a, const char *b, const char *v, int sw) {
  GfxRect r = { x, y, w, h };
  float pad = 16.0f * U, tx = x + pad, fim = x + w - pad, lim;
  TxtEstilo e1, e2 = E(cel() ? 13.5f : 13.0f, 0), ev = E(14, 1);
  linhaFundo(id, r);
  if (ic) { IC(ic, tx, y + h * 0.5f - 10.0f * U, 20.0f * U, C1); tx += 34.0f * U; }
  if (sw >= 0) { chave(fim, y + h * 0.5f, sw); fim -= 70.0f * U; }
  if (v && v[0]) { float vw = fminf(larg(ev, v), w * 0.45f); T(ev, v, fim - vw, y + (h - altE(ev)) * 0.5f, vw + 2.0f, C3); fim -= vw + 12.0f * U; }
  lim = fim - tx;
  e1 = cabe(cel() ? 16.5f : 16.0f, 12, 1, a, lim);
  { float h2 = b && b[0] ? altP(e2, b, lim, 2) : 0.0f, y1 = y + (h - altE(e1) - h2) * 0.5f;
    T(e1, a, tx, y1, lim, C1);
    if (h2 > 0.0f) P(e2, b, tx, y1 + altE(e1), lim, C3, 2); }
}
static float rotulo(float x, float y, float w, const char *s) {
  char m[160];
  TxtEstilo e;
  idioma_maiusc(m, sizeof m, s);
  e = cabe(13, 10, 1, m, w);
  T(e, m, x, y, w, C3);
  return altE(e);
}
static void seguir(float y0, float y1) {
  if (cel() && !focarFoco) return;
  for (int i = 0; i < nIt; i++) if (it[i].id == foco && !cel()) {
    GfxRect r = it[i].r;
    if (r.y < y0) rol -= y0 - r.y; else if (r.y + r.h > y1) rol += r.y + r.h - y1;
  }
  if (rol < 0.0f) rol = 0.0f;
}
#pragma GCC diagnostic pop
