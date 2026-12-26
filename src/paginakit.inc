// THE PIECES OF A LEGACY+ PAGE: text, panels, buttons, switches and focus in the px of
// the approved drawings times `U`. Included by boost.c, botoesui.c and verdepois.c, which
// define before it: `fase`, `foco`, `U`, cel(), laEsc(), LW, LH, TOQUE_MIN and PK_PARADO
// (1 = draw without the costly effects).
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-const-variable"
typedef struct { int r, g, b; } Cor;
static const Cor C1 = { 245, 246, 248 }, C2 = { 211, 215, 223 }, C3 = { 190, 196, 207 }, CAV = { 255, 194, 122 };
static float ac[3];
static Cor cAcT, cTinta;
typedef struct { int id, off; GfxRect r; } Item;
#ifndef PK_ITENS
#define PK_ITENS 24
#endif
static Item it[PK_ITENS];
static int nIt, itFase;
static float cy0, cy1;

static void cores(void) {
  float t = ajustes_acento_tinta(&ac[0], &ac[1], &ac[2]);
  int *p = &cAcT.r;
  for (int i = 0; i < 3; i++) p[i] = (int)((ac[i] * 0.52f + 0.48f) * 255.0f + 0.5f);
  cTinta = t > 0.5f ? (Cor){ 255, 255, 255 } : (Cor){ 11, 12, 16 };
}
// The same drawing in every measurement: see boost.h.
static int simples(void) {
  return PK_PARADO || anim_politica_reduzida || ajustes_animacoes_reduzidas() || ptv_gpu_fraca_atual() || gfx_efeitos_minimos();
}
static TxtEstilo E(float px, int forte) {
  static const struct { int c; TxtEstilo e; } R[] = { { 16, TXT_ILHA_NUM }, { 17, TXT_ILHA_GENERO }, { 18, TXT_G18R }, { 19, TXT_ILHA_SUB },
    { 20, TXT_AJ_SUB }, { 22, TXT_AJ_TEXTO }, { 24, TXT_ILHA_CORPO }, { 25, TXT_DET_META }, { 28, TXT_G28R } };
  static const struct { int c; TxtEstilo e; } B[] = { { 16, TXT_G16B }, { 18, TXT_AJ_CHIP }, { 20, TXT_G20B }, { 21, TXT_G21B },
    { 22, TXT_ILHA_SECAO }, { 23, TXT_G23B }, { 24, TXT_ILHA_NOME }, { 25, TXT_AJ_NOME }, { 26, TXT_G26B }, { 28, TXT_G28B },
    { 30, TXT_G30B }, { 33, TXT_AJ_INSP }, { 36, TXT_ILHA_PERGUNTA }, { 40, TXT_ILHA_TITULO }, { 46, TXT_V2_A3TIT }, { 50, TXT_NOV_TITULO },
    { 57, TXT_TITULO2 }, { 64, TXT_AJ_NUM64 }, { 88, TXT_LOG_COD }, { 110, TXT_AJ_NUM110 }, { 150, TXT_V2_NUM150 } };
  float q = px * U + 0.6f;
  if (!forte && U > 2.2f && q > 31.0f) forte = 1;   // a TV on its side is drawn large, and the light letters stop at 28
  int n = forte ? (int)(sizeof B / sizeof *B) : (int)(sizeof R / sizeof *R), k = 0;
  for (int i = 0; i < n; i++) if ((float)(forte ? B[i].c : R[i].c) <= q) k = i;
  return forte ? B[k].e : R[k].e;
}
static float altE(TxtEstilo e) { return (float)txt_linha(e, "Ag", 255, 255, 255, 255).h; }
static float larg(TxtEstilo e, const char *s) { return (float)txt_largura(e, s); }
// The heaviest text of the approved size that still fits: other languages are longer.
static TxtEstilo cabe(float px, float min, int forte, const char *s, float lim) {
  while (px > min && larg(E(px, forte), s) > lim) px -= 1.0f;
  return E(px, forte);
}
static float T(TxtEstilo e, const char *s, float x, float y, float lim, Cor c) {
  TxtLinha l = txt_linha_corta(e, s, c.r, c.g, c.b, 255, lim);
  txt_desenhar_alpha(l, x, y, 1.0f);
  return (float)l.w;
}
static void TC(TxtEstilo e, const char *s, float cx, float y, float lim, Cor c) {
  TxtLinha l = txt_linha_corta(e, s, c.r, c.g, c.b, 255, lim);
  txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, y, 1.0f);
}
static float P(TxtEstilo e, const char *s, float x, float y, float w, Cor c, int max) {
  return txt_bloco_corta(e, s, c.r, c.g, c.b, x, y, w, altE(e) * 1.17f, 1.0f, max);
}
// Centred: up to four lines, broken at the spaces.
static float PC(TxtEstilo e, const char *s, float cx, float y, float w, Cor c) {
  char l[200] = "", t[400];
  float h = 0.0f;
  while (*s) {
    size_t n = strcspn(s, " ");
    snprintf(t, sizeof t, "%s%s%.*s", l, l[0] ? " " : "", (int)n, s);
    if (l[0] && (larg(e, t) > w || strlen(t) >= sizeof l)) { TC(e, l, cx, y + h, w, c); h += altE(e) * 1.17f; snprintf(l, sizeof l, "%.*s", (int)n, s); }
    else snprintf(l, sizeof l, "%s", t);
    s += n; while (*s == ' ') s++;
  }
  if (l[0]) { TC(e, l, cx, y + h, w, c); h += altE(e) * 1.17f; }
  return h;
}
static float altP(TxtEstilo e, const char *s, float w, int max) { return txt_bloco_corta(e, s, 0, 0, 0, 0, 0, w, altE(e) * 1.17f, 0.0f, max); }
static void IC(const char *n, float x, float y, float t, Cor c) { gfx_icone((GfxRect){ x, y, t, t }, n, c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, 1.0f); }
static float ra(GfxRect r, float px) { float m = fminf(r.w, r.h); return m > 1.0f ? fminf(0.5f, px * U / m) : 0.5f; }
static void painel(GfxRect r, float px) {
  float k = ra(r, px);
  gfx_cor(r, k, 1, 1, 1, 0.075f);
  if (!simples()) gfx_luz_canto(r, k, r.w * 0.10f, -r.h * 0.05f, fmaxf(r.w, r.h) * 0.75f, 1, 1, 1, 0.10f);
  gfx_vidro_aro(r, k, 1.5f, 1, 1, 1, 0.18f);
}
static void sub(GfxRect r, float px) { float k = ra(r, px); gfx_cor(r, k, 1, 1, 1, 0.07f); gfx_vidro_aro(r, k, 1.4f, 1, 1, 1, 0.14f); }
static int emFoco(int id) { return !cel() && foco == id; }
static void anel(GfxRect r, float px) { gfx_anel_fora(r, ra(r, px), 4.5f, 4.0f, 1, 1, 1, 0.96f); }

static void ativar(int id);
static void ptFoco(int id, int f) { if (f == fase) foco = id; }
static void ptAtiva(int id, int f) { if (f != fase) return; foco = id; ativar(id); }
static void item(int id, GfxRect r) {
  if (nIt < (int)(sizeof it / sizeof *it)) it[nIt++] = (Item){ id, 0, r };
  if (cel()) {
    float m = TOQUE_MIN / laEsc();
    if (r.w < m) { r.x -= (m - r.w) * 0.5f; r.w = m; }
    if (r.h < m) { r.y -= (m - r.h) * 0.5f; r.h = m; }
  }
  if (r.y < cy0) { r.h -= cy0 - r.y; r.y = cy0; }
  if (r.y + r.h > cy1) r.h = cy1 - r.y;
  if (r.h > 6.0f) ponteiro_alvo(r.x, r.y, r.w, r.h, ptFoco, ptAtiva, id, fase);
}
static float botao(int id, float x, float y, float w, float h, const char *s, const char *ic, int cheio) {
  float px = cel() ? 17.0f : cheio ? 20.0f : 19.0f, is = 20.0f * U, vi = ic ? is + 10.0f * U : 0.0f, tw;
  TxtEstilo e = E(px, 1);
  GfxRect r;
  Cor c = cheio ? (Cor){ 11, 12, 16 } : C1;
  if (w <= 0.0f) w = larg(e, s) + 76.0f * U + vi;
  r = (GfxRect){ x, y, w, h * U };
  e = cabe(px, 12.0f, 1, s, w - 24.0f * U - vi);
  if (cheio) gfx_cor(r, 0.5f, 0.961f, 0.965f, 0.973f, 1.0f);
  else { gfx_cor(r, 0.5f, 1, 1, 1, emFoco(id) ? 0.18f : 0.09f); gfx_vidro_aro(r, 0.5f, 1.5f, 1, 1, 1, 0.20f); }
  tw = fminf(larg(e, s), w - 24.0f * U - vi);
  { float tx = r.x + (r.w - tw - vi) * 0.5f;
    if (ic) { IC(ic, tx, r.y + (r.h - is) * 0.5f, is, c); tx += vi; }
    T(e, s, tx, r.y + (r.h - altE(e)) * 0.5f, tw + 2.0f, c); }
  if (emFoco(id)) anel(r, 100.0f);
  item(id, r);
  return w;
}
// The two buttons at the foot of a phone page: stacked, or side by side on its side.
static int baixo(void) { return LH < 560.0f * U; }
static float peDois(void) { return (baixo() ? 24.0f + 54.0f : 34.0f + 54.0f + 10.0f + 50.0f) * U; }
static void dois(float x, float y, float w, int a, const char *ta, int b, const char *tb, const char *ib) {
  float m = (w - 12.0f * U) * 0.5f;
  if (baixo()) { botao(a, x, y, m, 54, ta, NULL, 1); botao(b, x + m + 12.0f * U, y, m, 54, tb, ib, 0); return; }
  botao(a, x, y, w, 54, ta, NULL, 1);
  botao(b, x, y + 64.0f * U, w, 50, tb, ib, 0);
}
static void chave(float x, float yc, int on) {        // x = the right edge
  float w = (cel() ? 50.0f : 56.0f) * U, h = (cel() ? 30.0f : 32.0f) * U, k = h - 8.0f * U;
  GfxRect r = { x - w, yc - h * 0.5f, w, h };
  if (on) gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 1.0f);
  else { gfx_cor(r, 0.5f, 1, 1, 1, 0.16f); gfx_anel(r, 0.5f, 1.2f, 1, 1, 1, 0.20f); }
  { int ti = on && ac[0] > 0.9f && ac[1] > 0.9f && ac[2] > 0.9f;
    float v = ti ? 0.09f : on ? 1.0f : 0.80f;
    gfx_cor((GfxRect){ on ? r.x + r.w - k - 4.0f * U : r.x + 4.0f * U, r.y + 4.0f * U, k, k }, 0.5f, v, v, v, 1.0f); }
}
// The nearest thing in a direction. Id 1 is the back arrow of the phone pages.
static void navegar(int dx, int dy) {
  int a = -1, m = -1;
  float mc = 0.0f;
  if (itFase != fase) return;                         // the new page has not been drawn yet
  for (int i = 0; i < nIt; i++) if (it[i].id == foco) a = i;
  if (a < 0) { if (nIt) foco = it[0].id; return; }
  for (int i = 0; i < nIt; i++) {
    GfxRect p = it[a].r, q = it[i].r;
    float cx = q.x + q.w * 0.5f - p.x - p.w * 0.5f, cy = q.y + q.h * 0.5f - p.y - p.h * 0.5f, d;
    int cruzaX = q.x < p.x + p.w && p.x < q.x + q.w, cruzaY = q.y < p.y + p.h && p.y < q.y + q.h;
    if (i == a || (!cel() && it[i].id == 1)) continue;
    if (dy) { if (cy * (float)dy < 6.0f || cruzaY) continue; d = fabsf(cy) + fabsf(cx) * (cruzaX ? 0.05f : 3.0f); }
    else { if (cx * (float)dx < 6.0f || cruzaX) continue; d = fabsf(cx) * 0.2f + fabsf(cy) + (cruzaY ? 0.0f : 400.0f); }
    if (m < 0 || d < mc) { m = i; mc = d; }
  }
  if (m >= 0) foco = it[m].id;
}
#pragma GCC diagnostic pop
