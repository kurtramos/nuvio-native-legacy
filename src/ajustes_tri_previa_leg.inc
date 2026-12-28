// PREVIEWS OF THE LEGACY+ SETTINGS (approved mockup "Setting previews", 83 drawings).
//
// Same canvas as the level 1 scenes (840 x 460; 408 and 300 show the middle), so all
// that matters stays between y 100 and 360. Each one follows the value being looked at
// (pvE->v): the choices come from the setting itself, never a list of its own.
static float lgA[3];               // the accent
static int lgTinta[3];             // what reads on top of it
#define LG_B 243, 242, 239
#define LG_M 179, 191, 210
#define LG_E 16, 28, 40
static void lgComecar(void) {
  unsigned t = ajustes_tinta_sobre_acento();
  ajustes_acento(&lgA[0], &lgA[1], &lgA[2]);
  lgTinta[0] = (int)((t >> 16) & 255); lgTinta[1] = (int)((t >> 8) & 255); lgTinta[2] = (int)(t & 255);
}
static void lgFundo(void) { pvGradCena(PV_N1R, 0, PV_HEX(30, 34, 48, 1), PV_HEX(12, 14, 20, 1)); }
// Text with its middle at cy. al: -1 from x, 0 around x, 1 up to x. Returns its width.
static float lgT(TxtEstilo e, const char *s, int r, int g, int b, float x, float cy, float maxW, int al, float a) {
  TxtLinha t;
  if (!s || !s[0]) return 0;
  t = maxW > 0 ? txt_linha_corta(e, s, r, g, b, 255, maxW) : txt_linha(e, s, r, g, b, 255);
  txt_desenhar_alpha(t, x - (al < 0 ? 0 : al ? t.w : t.w * 0.5f), cy - t.h * 0.5f, a);
  return t.w;
}
static float lgLarg(TxtEstilo e, const char *s) { return (float)txt_largura_familia(e, s, txt_fonte_interface()); }
static void lgI(const char *n, float cx, float cy, float d, float a) { pvIc(n, cx - d * 0.5f, cy - d * 0.5f, d, LG_B, a); }
static void lgCx(GfxRect r, float raio, float a) { gfx_cor(r, raio / r.h, 1, 1, 1, a); }
static void lgAc(GfxRect r, float raio) { gfx_cor(r, raio / r.h, lgA[0], lgA[1], lgA[2], 1); }
static void lgFoto(const char *arq, float veu) {
  pvImg(arq, (GfxRect){ 0, -6, PV_W, 472 }, 0, 1);
  gfx_cor(PV_N1R, 0, 0.02f, 0.03f, 0.05f, veu);
  pvVert((GfxRect){ 0, 200, PV_W, 260 }, PV_HEX(5, 7, 11, 0), PV_HEX(5, 7, 11, 0.85f));
}
// A pill around cx; on = accent, 2 = white, 0 = glass, -1 = dark (over a picture). Returns its width.
static float lgPilMede(const char *s, const char *ic) { return lgLarg(TXT_VOD_22S, s) + 40 + (ic ? 34 : 0); }
static float lgPil(const char *s, const char *ic, float x, float cy, int on) {
  float w = lgPilMede(s, ic), tx = x + 20;
  GfxRect r = { x, cy - 24, w, 48 };
  int c[3] = { LG_B };
  if (on == 1) { lgAc(r, 24); memcpy(c, lgTinta, sizeof c); }
  else if (on == 2) { gfx_cor(r, 0.5f, 0.957f, 0.961f, 0.969f, 1); c[0] = 16; c[1] = 28; c[2] = 40; }
  else if (on < 0) gfx_cor(r, 0.5f, 0.04f, 0.05f, 0.08f, 0.86f);
  else lgCx(r, 24, 0.12f);
  if (ic) { pvIc(ic, tx, cy - 12, 24, c[0], c[1], c[2], 1); tx += 34; }
  lgT(TXT_VOD_22S, s, c[0], c[1], c[2], tx, cy, 0, -1, 1);
  return w;
}
static void lgPils(const char *const *s, int n, int on, float cx, float cy, int foto) {
  float w = 0, x;
  for (int i = 0; i < n; i++) w += lgPilMede(s[i], NULL) + (i ? 14 : 0);
  x = cx - w * 0.5f;
  for (int i = 0; i < n; i++) x += lgPil(s[i], NULL, x, cy, i == on ? 1 : foto ? -1 : 0) + 14;
}
// The setting's own choices, the one being looked at lit: as many around it as fit.
static void lgOpcoes(float cx, float cy, int foto) {
  char t[5][96];
  const char *p[5];
  int n = nValores(pvE->op), v = pvE->v, q = n < 5 ? n : 5, ini;
  if (n < 2) return;
  for (;; q--) {
    float w = 0;
    ini = v - q / 2; if (ini > n - q) ini = n - q; if (ini < 0) ini = 0;
    for (int i = 0; i < q; i++) { uxValorTexto(pvE->op, ini + i, t[i], sizeof t[i]); p[i] = t[i]; w += lgPilMede(t[i], NULL) + (i ? 14 : 0); }
    if (w <= PV_W - 60 || q <= 1) break;
  }
  lgPils(p, q, v - ini, cx, cy, foto);
}
static void lgChave(float xd, float cy, int on) {
  GfxRect r = { xd - 66, cy - 18, 66, 36 };
  if (on) lgAc(r, 18); else lgCx(r, 18, 0.20f);
  gfx_cor((GfxRect){ on ? r.x + 34 : r.x + 4, r.y + 4, 28, 28 }, 0.5f, 1, 1, 1, 1);
}
typedef struct { const char *ic, *t, *d; int est; } LgLin;   // est: 0 plain, 1 accent, 2 white, 3 faded, 4 switch on, 5 switch off
static void lgLinhas(const LgLin *l, int n, float cx, float cy, float w) {
  float h = 72, y = cy - (n * h + (n - 1) * 12) * 0.5f;
  for (int i = 0; i < n; i++, y += h + 12) {
    GfxRect r = { cx - w * 0.5f, y, w, h };
    int e = l[i].est, c[3] = { LG_B }, m[3] = { LG_M };
    float a = e == 3 ? 0.38f : 1, dw = 0;
    if (e == 1) { lgAc(r, 18); memcpy(c, lgTinta, sizeof c); memcpy(m, c, sizeof m); }
    else if (e == 2) { gfx_cor(r, 18 / h, 0.957f, 0.961f, 0.969f, 1); c[0] = m[0] = 16; c[1] = m[1] = 28; c[2] = m[2] = 40; }
    else lgCx(r, 18, 0.10f * a);
    if (l[i].ic) pvIc(l[i].ic, r.x + 24, y + 21, 30, c[0], c[1], c[2], a);
    if (e >= 4) { lgChave(r.x + w - 22, y + h * 0.5f, e == 4); dw = 88; }
    else if (l[i].d) dw = lgT(TXT_VOD_20M, l[i].d, m[0], m[1], m[2], r.x + w - 24, y + h * 0.5f, w * 0.42f, 1, a) + 20;
    lgT(TXT_VOD_24S, l[i].t, c[0], c[1], c[2], r.x + (l[i].ic ? 72 : 26), y + h * 0.5f, w - (l[i].ic ? 100 : 54) - dw, -1, a);
  }
}
// Two halves, the one that is chosen lit and the other under a veil; names at the foot.
static void lgMeio(const char *a, const char *b, int qual) {
  const char *s[2] = { a, b };
  gfx_cor((GfxRect){ qual ? 0.0f : 421.0f, 0, 419, PV_HN1 }, 0, 0.03f, 0.035f, 0.05f, 0.45f);
  gfx_cor((GfxRect){ 419, 0, 3, PV_HN1 }, 0, 1, 1, 1, 0.40f);
  for (int i = 0; i < 2; i++) lgPil(s[i], NULL, 210.0f + 420.0f * i - lgPilMede(s[i], NULL) * 0.5f, 350, qual == i ? 1 : -1);
}
static void lgMeioLiga(int v) { lgMeio(i18n("Desligado"), i18n("Ligado"), v == 0); }
static void lgCapa(int k, float x, float y, float d, float raio) {
  static const unsigned C[4][2] = { { PV_HEX(255, 122, 89, 1), PV_HEX(123, 47, 247, 1) }, { PV_HEX(23, 195, 178, 1), PV_HEX(28, 63, 170, 1) },
    { PV_HEX(249, 199, 79, 1), PV_HEX(209, 73, 91, 1) }, { PV_HEX(184, 192, 255, 1), PV_HEX(90, 24, 154, 1) } };
  pvGrad2((GfxRect){ x, y, d, d }, raio, 215, C[k & 3][0], C[k & 3][1]);
}
static void lgDisco(float cx, float cy, float d, unsigned cor, int capa) {
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  int n = (int)(d * 0.30f / 8), i;
  float claro = ((cor >> 24) & 255) * 0.3f + ((cor >> 16) & 255) * 0.59f + ((cor >> 8) & 255) * 0.11f, s = claro > 110 ? 0 : 1;
  pvCor3(r, d * 0.5f, (int)(cor >> 24) & 255, (int)(cor >> 16) & 255, (int)(cor >> 8) & 255, 1);
  gfx_anel(r, 0.5f, 1.5f, 1, 1, 1, 0.22f);
  for (i = 1; i <= n; i++) { float e = 8.0f * i; gfx_anel((GfxRect){ r.x + e, r.y + e, d - 2 * e, d - 2 * e }, 0.5f, 1, s, s, s, 0.17f); }
  lgCapa(capa, cx - d * 0.18f, cy - d * 0.18f, d * 0.36f, d * 0.18f);
  gfx_cor((GfxRect){ cx - 4, cy - 4, 8, 8 }, 0.5f, 0.05f, 0.05f, 0.07f, 1);
}
static void lgOnda(float cx, float cy, const unsigned char *h, int n, float larg, float vao, float r, float g, float b, float a) {
  float x = cx - (n * larg + (n - 1) * vao) * 0.5f;
  for (int i = 0; i < n; i++) gfx_cor((GfxRect){ x + i * (larg + vao), cy - h[i] * 0.5f, larg, h[i] }, 0.5f * larg / (h[i] > larg ? h[i] : larg), r, g, b, a);
}
static const unsigned char LG_ON[36] = { 110,72,44,88,124,76,50,96,118,64,56,100,102,60,64,112,92,54,72,122,84,48,80,116,74,46,92,126,66,58,98,120,70,50,104,86 };
#define lgOndaAc(cx, cy, n, w, v) lgOnda((cx), (cy), LG_ON, (n), (w), (v), lgA[0], lgA[1], lgA[2], 1)
static void lgAparelho(GfxRect r, int tv) {
  float raio = tv ? 14 : 26;
  gfx_cor(r, raio / r.h, 0.06f, 0.075f, 0.10f, 1);
  gfx_anel(r, raio / r.h, 5, 0.81f, 0.84f, 0.89f, 1);
}
static void lgBarra(float x, float y, float w, float h, float p, int ac) {
  lgCx((GfxRect){ x, y, w, h }, h * 0.5f, 0.24f);
  if (p <= 0.01f) return;
  if (ac) lgAc((GfxRect){ x, y, w * p, h }, h * 0.5f); else lgCx((GfxRect){ x, y, w * p, h }, h * 0.5f, 1);
}
static void lgAviso(const char *s, const char *ic) {
  float w = lgPilMede(s, ic);
  if (w > 700) w = 700;
  gfx_cor((GfxRect){ 806 - w, 78, w, 56 }, 0.5f, 0.106f, 0.122f, 0.161f, 0.96f);
  pvIc(ic, 826 - w, 94, 24, LG_B, 1);
  lgT(TXT_VOD_22S, s, LG_B, 860 - w, 106, w - 72, -1, 1);
}
static void lgVideo(const char *arq, float x, float y, float w, const char *t, const char *s, float a) {
  float h = w * 0.5625f;
  pvImg(arq, (GfxRect){ x, y, w, h }, 14, a);
  lgT(TXT_VOD_20S, t, LG_B, x, y + h + 24, w, -1, a);
  if (s) lgT(TXT_VOD_18R, s, LG_M, x, y + h + 52, w, -1, a);
}
static void lgTime(const char *sg, const char *id, float cx, float cy, float d, int cr, int cg, int cb) {
  char u[160];
  GLuint t;
  float w = d, h = d, asp;
  snprintf(u, sizeof u, "https://a.espncdn.com/i/teamlogos/nba/500/%s.png", id);
  t = tex_obter_logo_larg(u, d);
  if (!t) {   // the drawing never waits for the network: a disc with the letters
    if (!tex_falhou(u)) ajCenaFaltas++;
    pvCor3((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, d * 0.5f, cr, cg, cb, 1);
    lgT(TXT_VOD_18B, sg, 255, 255, 255, cx, cy, d - 4, 0, 1);
    return;
  }
  asp = tex_aspecto(u);
  if (asp > 1) h = w / asp; else if (asp > 0) w = h * asp;
  gfx_tex_aspect_atual = asp;
  gfx_rect((GfxRect){ cx - w * 0.5f, cy - h * 0.5f, w, h }, t, GFX_ARTE, 0, 0, 0, 0, 1, 1, 1, 1);
  gfx_tex_aspect_atual = 0;
}
#define LG_GSW(x, y, d) lgTime("GSW", "gs", (x), (y), (d), 29, 66, 138)
#define LG_DEN(x, y, d) lgTime("DEN", "den", (x), (y), (d), 14, 34, 64)
#define LG_LAL(x, y, d) lgTime("LAL", "lal", (x), (y), (d), 85, 37, 130)
#define LG_BOS(x, y, d) lgTime("BOS", "bos", (x), (y), (d), 0, 122, 51)
static void lgJogo(float cx, float cy, float w, const char *a, const char *b, const char *m, int caixa) {
  if (caixa) gfx_cor((GfxRect){ cx - w * 0.5f, cy - 44, w, 88 }, 22.0f / 88, 0.106f, 0.122f, 0.161f, 0.96f);
  LG_GSW(cx - w * 0.5f + 44, cy, 52); LG_DEN(cx + w * 0.5f - 44, cy, 52);
  lgT(TXT_VOD_30B, a, LG_B, cx - w * 0.5f + 104, cy, 0, 0, 1); lgT(TXT_VOD_30B, b, LG_B, cx + w * 0.5f - 104, cy, 0, 0, 1);
  lgT(TXT_VOD_18M, m, LG_M, cx, cy, w - 270, 0, 1);
}
static void lgCartao(float x, float y, float w, float h, int k, int foco) {   // one Now Playing look
  static const unsigned F[5][2] = { { PV_HEX(44, 48, 60, 1), PV_HEX(30, 33, 42, 1) }, { PV_HEX(59, 42, 30, 1), PV_HEX(27, 18, 12, 1) }, { PV_HEX(66, 34, 72, 1), PV_HEX(26, 16, 40, 1) },
    { PV_HEX(90, 70, 50, 1), PV_HEX(43, 33, 24, 1) }, { PV_HEX(196, 176, 138, 1), PV_HEX(120, 102, 70, 1) } };
  float cx = x + w * 0.5f, cy = y + h * 0.5f, d = w * 0.68f;
  GfxRect r = { x, y, w, h };
  pvGrad2(r, 20, 180, F[k][0], F[k][1]);
  switch (k) {
    case 0: lgCapa(0, cx - d * 0.5f, cy - d * 0.62f, d, 14); lgBarra(cx - d * 0.5f, cy + d * 0.62f, d, 7, 0.4f, 0); break;
    case 1: lgDisco(cx, cy, d * 1.15f, PV_HEX(21, 22, 26, 1), 0); break;
    case 2: lgCapa(3, x + 14, y + 14, w - 28, 12); lgCx((GfxRect){ x + 20, y + h - 46, w - 40, 9 }, 4, 0.9f); lgCx((GfxRect){ x + 20, y + h - 28, w - 70, 9 }, 4, 0.4f); break;
    case 3: lgI("cassette-tape", cx, cy, d, 0.92f); break;
    default: lgDisco(x + w * 0.40f, cy, d * 0.86f, PV_HEX(21, 22, 26, 1), 1); gfx_cor((GfxRect){ x + w - 30, cy - 46, 9, 92 }, 0.5f, 0.94f, 0.91f, 0.86f, 1); break;
  }
  if (foco) gfx_anel_fora(r, 20 / h, 4, 5, lgA[0], lgA[1], lgA[2], 1);
}
static void lgNovo(float x, float y, float w, float h, int foco) {   // the third LegacyMusic look: the cover fills the page, a glass pill on top
  GfxRect r = { x, y, w, h };
  pvGrad2(r, 20, 180, PV_HEX(150, 58, 92, 1), PV_HEX(24, 14, 30, 1));
  pvGrad2((GfxRect){ x + w * 0.42f, y, w * 0.58f, h * 0.56f }, 20, 90, PV_HEX(255, 122, 89, 0), PV_HEX(255, 142, 99, 0.95f));
  lgCx((GfxRect){ x + 14, y + 14, w * 0.56f, 18 }, 9, 0.24f); lgCx((GfxRect){ x + 17, y + 17, 34, 12 }, 6, 0.95f);
  lgCx((GfxRect){ x + 14, y + 62, w * 0.46f, 13 }, 5, 0.95f); lgCx((GfxRect){ x + 14, y + 82, w * 0.30f, 8 }, 4, 0.5f);
  lgCx((GfxRect){ x + 14, y + 100, 46, 19 }, 9.5f, 0.95f); lgCx((GfxRect){ x + 66, y + 100, 46, 19 }, 9.5f, 0.22f);
  for (int i = 0; i < 3; i++) lgCapa(i + 1, x + 14 + 56.0f * i, y + h - 72, 50, 8);
  if (foco) gfx_anel_fora(r, 20 / h, 4, 5, lgA[0], lgA[1], lgA[2], 1);
}
// The two looks of Legacy Arena (tube = 0) or LegacyTube, side by side, the chosen one ringed.
static void lgDoisVisuais(int tube, int v) {
  const float w = 340, h = 191, y = 104;
  for (int k = 0; k < 2; k++) {
    GfxRect r = { k ? 432.0f : 68.0f, y, w, h };
    if (!k) {
      pvGrad2(r, 16, 180, PV_HEX(28, 32, 44, 1), PV_HEX(14, 16, 24, 1));
      if (tube) for (int i = 0; i < 6; i++) {
        GfxRect c = { r.x + 14 + 106.0f * (i % 3), y + 16 + 88.0f * (i / 3), 98, 55 };
        pvImg(i % 3 == 0 ? "lt-canais" : i % 3 == 1 ? "arrival-hero" : "the-batman-hero", c, 8, 0.85f);
        lgCx((GfxRect){ c.x, c.y + 62, 74, 7 }, 3, 0.5f);
      }
      else {
        LG_GSW(r.x + 74, y + 56, 62); LG_DEN(r.x + w - 74, y + 56, 62);
        lgT(TXT_VOD_36B, "98 – 101", LG_B, r.x + w * 0.5f, y + 56, 0, 0, 1);
        for (int i = 0; i < 3; i++) lgCx((GfxRect){ r.x + 14 + 106.0f * i, y + 116, 98, 58 }, 10, 0.10f);
      }
    } else if (tube) {
      pvImg("lt-canais", r, 16, 1);
      for (int i = 0; i < 3; i++) {
        char n[4]; snprintf(n, sizeof n, "0%d", i + 3);
        if (i == 1) lgCx((GfxRect){ r.x + 12, y + 50, 150, 40 }, 10, 0.28f);
        lgT(i == 1 ? TXT_VOD_26B : TXT_VOD_20B, n, LG_B, r.x + 24, y + 32 + 38.0f * i, 0, -1, i == 1 ? 1 : 0.6f);
        lgCx((GfxRect){ r.x + 70, y + 28 + 38.0f * i, 74, 8 }, 4, i == 1 ? 0.95f : 0.5f);
      }
      for (int i = 0; i < 3; i++) gfx_cor((GfxRect){ r.x + 12 + 108.0f * i, y + h - 42, 100, 30 }, 0.3f, 0.04f, 0.05f, 0.08f, 0.8f);
      lgBarra(r.x + 12, y + h - 54, w - 24, 5, 0.4f, 1);
    } else {
      GfxRect q = { r.x + w * 0.2927f, y + h * 0.0919f, w * 0.4102f, h * 0.2737f };   // the board of the picture (arcena_quadro)
      pvImg("arena-estadio", r, 16, 1);
      lgT(TXT_VOD_26B, "98 – 101", LG_B, q.x + q.w * 0.5f, q.y + q.h * 0.5f, q.w - 8, 0, 1);
      gfx_cor((GfxRect){ r.x + w * 0.5f - 50, y + h - 40, 100, 26 }, 0.5f, 0.957f, 0.961f, 0.969f, 1);
    }
    if (k == v) gfx_anel_fora(r, 16 / h, 4, 5, lgA[0], lgA[1], lgA[2], 1);
  }
}
static const unsigned LG_VINIL[16] = { PV_HEX(21, 22, 26, 1), PV_HEX(34, 128, 92, 1), PV_HEX(66, 38, 112, 1), PV_HEX(204, 122, 34, 1), PV_HEX(28, 84, 150, 1), PV_HEX(190, 152, 66, 1), PV_HEX(232, 222, 200, 1), PV_HEX(134, 28, 48, 1),
  PV_HEX(150, 160, 210, 1), PV_HEX(190, 96, 130, 1), PV_HEX(44, 46, 52, 1), PV_HEX(178, 184, 194, 1), PV_HEX(150, 196, 166, 1), PV_HEX(52, 78, 48, 1), PV_HEX(72, 46, 34, 1), PV_HEX(48, 52, 138, 1) };
static void lgMaquina(int k) {
  GfxRect c = { 120, 100, 600, 250 };
  pvGrad2(c, 26, 180, PV_HEX(201, 180, 141, 1), PV_HEX(139, 118, 80, 1));
  if (k == 2) {   // turntable
    lgDisco(262, 225, 216, PV_HEX(21, 22, 26, 1), 0);
    for (int i = 0; i < 2; i++) pvN1Bola(450, 126 + 96.0f * i, 72, PV_HEX(48, 48, 50, 1));
    gfx_cor((GfxRect){ 600, 128, 14, 180 }, 0.5f, 0.94f, 0.91f, 0.86f, 1); gfx_cor((GfxRect){ 586, 290, 42, 34 }, 0.3f, 0.94f, 0.91f, 0.86f, 1);
    return;
  }
  if (k == 1) {   // reel to reel
    for (int i = 0; i < 2; i++) { lgDisco(256 + 328.0f * i, 214, 196, PV_HEX(70, 50, 38, 1), i); }
    gfx_cor((GfxRect){ 360, 304, 120, 28 }, 0.3f, 0.12f, 0.12f, 0.13f, 1);
    return;
  }
  if (k == 3) for (int i = 0; i < 2; i++) for (int j = 0; j < 4; j++) {   // boombox: the speakers
    float d = 176 - 44.0f * j;
    gfx_cor((GfxRect){ 222 + 396.0f * i - d * 0.5f, 225 - d * 0.5f, d, d }, 0.5f, 0.10f + 0.07f * (j & 1), 0.10f + 0.07f * (j & 1), 0.12f + 0.07f * (j & 1), 1);
  }
  { float w = k == 3 ? 180 : 340, h = k == 3 ? 104 : 150;   // the cassette behind its window
    GfxRect j = { 420 - w * 0.5f, 214 - h * 0.5f, w, h };
    gfx_cor(j, 14 / h, 0.10f, 0.10f, 0.12f, 1);
    for (int i = 0; i < 2; i++) { float d = h * 0.52f, x = 420 + (i ? 1 : -1) * w * 0.23f; gfx_cor((GfxRect){ x - d * 0.5f, 214 - d * 0.5f, d, d }, 0.5f, 0.80f, 0.76f, 0.68f, 1); gfx_cor((GfxRect){ x - d * 0.2f, 214 - d * 0.2f, d * 0.4f, d * 0.4f }, 0.5f, 0.10f, 0.10f, 0.12f, 1); }
    for (int i = 0; i < 5; i++) gfx_cor((GfxRect){ 420 - 112 + 46.0f * i, 310, 38, 20 }, 0.3f, 0.14f, 0.14f, 0.15f, 1); }
}
static void lgSegmentos(void) {
  static const float W[5] = { 148, 74, 296, 74, 148 };
  float x = 46;
  for (int i = 0; i < 5; i++) {
    GfxRect r = { x, 334, W[i], 14 };
    if (i == 1) gfx_cor(r, 0.5f, 0.18f, 0.80f, 0.44f, 1); else if (i == 3) gfx_cor(r, 0.5f, 0.945f, 0.77f, 0.06f, 1); else lgCx(r, 7, i ? 0.30f : 1);
    x += W[i] + 2;
  }
}
static void lgSair(int k, int tv) {   // what stays when leaving: small window, a question, only the sound, nothing
  GfxRect r = { 160, 84, 420, 236 };
  if (tv) r.x = 210;
  lgAparelho(r, 1);
  for (int i = 0; i < 6; i++) lgCx((GfxRect){ r.x + 28 + 124.0f * (i % 3), r.y + 28 + 78.0f * (i / 3), 112, 64 }, 8, 0.10f);
  if (k == 0) { GfxRect j = { r.x + 224, r.y + 118, 176, 99 }; pvImg("blade-runner-2049-hero", j, 10, 1); gfx_anel_fora(j, 10.0f / 99, 0, 3, 1, 1, 1, 1); }
  else if (k == 1) { gfx_cor((GfxRect){ r.x + 100, r.y + 70, 220, 100 }, 0.16f, 0.14f, 0.16f, 0.21f, 1); lgI("circle-help", r.x + 210, r.y + 120, 56, 1); }
  else if (k == 2) { gfx_cor((GfxRect){ r.x + 130, r.y + 74, 160, 92 }, 0.2f, 0.14f, 0.16f, 0.21f, 1); lgI("headphones", r.x + 210, r.y + 120, 56, 1); }
}
static void lgLetra(const char *a, const char *b, float cy, float al) {
  lgT(TXT_VOD_34B, a, LG_B, 420, cy, 760, 0, al);
  lgT(TXT_VOD_22M, b, LG_M, 420, cy + 38, 760, 0, al);
}
static void pvLegacy(void) {
  int v = pvE->v, op = pvE->op, liga = v == 0, i;   // V_LIGA: 0 = on
  char b[160];
  lgComecar(); lgFundo();
  switch (op) {
    // --- the title page: the badges, the line under the buttons ---
    case AJ_QUAL_SELOS: case AJ_QUAL_ESTILO: case AJ_QUAL_APAGADOS: case AJ_QUAL_FONTE: case AJ_QUAL_SERIES: case AJ_QUAL_HOME: {
      int est = op == AJ_QUAL_ESTILO ? v : ajustes_qualidade_estilo(), casa = op == AJ_QUAL_HOME;
      int selos = op == AJ_QUAL_SELOS || op == AJ_QUAL_SERIES || casa ? liga : 1;
      lgFoto(op == AJ_QUAL_SERIES ? "severance-hero" : "dune-part-two-hero", 0.42f);
      lgT(TXT_VOD_34B, op == AJ_QUAL_SERIES ? "Severance" : "Dune: Part Two", LG_B, 60, 150, 700, -1, 1);
      snprintf(b, sizeof b, i18n("T%d:E%d"), 1, 7);
      lgT(TXT_VOD_22M, op == AJ_QUAL_SERIES ? b : "2024", LG_M, 60, 190, 700, -1, 1);
      if (selos) qualidade_amostra(est, op == AJ_QUAL_APAGADOS ? (v == 0 ? 2 : 1) : 0, 60, 212, 740, 46, 1);
      lgPil(i18n(casa ? "Ver título" : "Assistir"), casa ? NULL : "play", 60, 292, 2);
      if (op == AJ_QUAL_FONTE && liga) {
        snprintf(b, sizeof b, "%s  \xc2\xb7  Remux  \xc2\xb7  24.6 GB", i18n("Melhor para esta TV"));
        lgPil(b, "check", 60, 348, 0);
      }
      break;
    }
    // --- Home: a road map, three stops, the second one is next ---
    case AJ_ROTAS: {
      static const char *const A[3] = { "dune-part-two-hero", "the-batman-hero", "blade-runner-2049-hero" };
      gfx_cor((GfxRect){ 40, 246, 760, 6 }, 0.5f, 1, 1, 1, 0.22f); lgAc((GfxRect){ 40, 246, 380, 6 }, 3);
      for (i = 0; i < 3; i++) {
        GfxRect r = { 50 + 256.0f * i, 92, 228, 128 };
        float cx = r.x + 114;
        pvImg(A[i], r, 16, i == 0 ? 0.55f : 1);
        if (i == 1) gfx_anel_fora(r, 16.0f / 128, 4, 4, lgA[0], lgA[1], lgA[2], 1);
        lgAc((GfxRect){ cx - 20, 229, 40, 40 }, 20);
        if (i == 2) gfx_cor((GfxRect){ cx - 17, 232, 34, 34 }, 0.5f, 0.10f, 0.11f, 0.14f, 1);
        snprintf(b, sizeof b, "%d", i + 1);
        if (i == 0) lgI("check", cx, 249, 24, 1);
        else lgT(TXT_VOD_22S, b, i == 1 ? (int)lgTinta[0] : 243, i == 1 ? (int)lgTinta[1] : 242, i == 1 ? (int)lgTinta[2] : 239, cx, 249, 0, 0, 1);
      }
      lgT(TXT_VOD_24S, i18n("A seguir"), LG_B, 420, 306, 300, 0, 1);
      break; }
    // --- player ---
    case AJ_FONTE_ICONES: {
      static const char *const IC[3] = { "play", "captions", "settings" };
      static const unsigned C[3] = { PV_HEX(79, 155, 255, 1), PV_HEX(38, 162, 105, 1), PV_HEX(138, 92, 246, 1) };
      for (i = 0; i < 3; i++) { GfxRect r = { 78 + 92.0f * i, 176, 80, 80 }; pvCor3(r, 20, (int)(C[i] >> 24), (int)(C[i] >> 16) & 255, (int)(C[i] >> 8) & 255, 1); lgI(IC[i], r.x + 40, 216, 42, 1); lgI(IC[i], 540 + 92.0f * i, 216, 58, 0.95f); }
      { char q[2][64]; uxValorTexto(op, 0, q[0], 64); uxValorTexto(op, 1, q[1], 64); lgMeio(q[0], q[1], v); } break; }
    case AJ_MINI_QUALIDADE: {
      GfxRect a = { 60, 116, 330, 186 }, c = { 450, 116, 330, 186 };
      pvImgFosca("dune-part-two-hero", a, a, 16, 16); pvImg("dune-part-two-hero", c, 16, 1);
      gfx_anel_fora(v == 3 ? a : c, 16.0f / 186, 4, 4, lgA[0], lgA[1], lgA[2], v == 0 || v == 2 ? 0 : 1);
      lgOpcoes(420, 352, 0); break; }
    case AJ_MINI_DECODER: lgI(v ? "zap" : "cpu", 236, 210, 110, 1); lgI("arrow-right", 364, 210, 44, 0.5f); pvImg("the-batman-hero", (GfxRect){ 440, 122, 312, 176 }, 16, 1); lgOpcoes(420, 352, 0); break;
    case AJ_SEEK_PASSO: {
      const char *p = v ? pvE->val : "10 s";   // automatic starts at ten seconds
      float w;
      lgFoto("dune-part-two-hero", 0.12f);
      w = lgLarg(TXT_VOD_36B, p) + 118;
      for (i = 0; i < 2; i++) { float x = i ? 432 : 408 - w; gfx_cor((GfxRect){ x, 182, w, 88 }, 0.5f, 0, 0, 0, 0.66f); lgI(i ? "rotate-cw" : "rotate-ccw", i ? x + w - 52 : x + 52, 226, 44, 1); lgT(TXT_VOD_36B, p, LG_B, i ? x + 34 : x + w - 34, 226, 0, i ? -1 : 1, 1); }
      lgBarra(46, 342, 748, 10, 0.46f, 0); break; }
    case AJ_SEEK_ACELERAR: {
      static const char *const S[4] = { "10 s", "20 s", "40 s", "80 s" };
      lgFoto("dune-part-two-hero", 0.12f);
      if (liga) lgPils(S, 4, 3, 420, 226, 1); else lgPils((const char *const[]){ "10 s", "10 s", "10 s", "10 s" }, 4, -1, 420, 226, 1);
      lgBarra(46, 342, 748, 10, liga ? 0.72f : 0.30f, 0); break; }
    case AJ_QUADROS_TAXA: pvImg("dune-part-two-hero", (GfxRect){ 110, 132, 280, 158 }, 16, 1); lgPil("24 fps", NULL, 126, 256, -1); lgI("arrow-right", 436, 211, 44, 0.5f); lgAparelho((GfxRect){ 484, 118, 300, 186 }, 1);
      lgT(TXT_VOD_58B, v == 2 ? "60p" : "24p", LG_B, 634, 211, 0, 0, 1); lgOpcoes(420, 354, 0); break;
    case AJ_ABERTURA_ANIM:
      gfx_degrade_radial((GfxRect){ 120, -110, 600, 600 }, 0.5f, 0.5f, 0.5f, 0.5f, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ PV_HEX(36, 64, 122, 0.9f), PV_HEX(36, 64, 122, 0) });
      for (i = 0; i < 3 && v != 4; i++) { float d = 190 + 40.0f * i; gfx_anel((GfxRect){ 420 - d * 0.5f, 190 - d * 0.5f, d, d }, 0.5f, 4, lgA[0], lgA[1], lgA[2], 0.55f - 0.17f * i); }
      { float w = lgLarg(TXT_VOD_40B, "Legacy"), p = lgLarg(TXT_VOD_40B, "+"); lgT(TXT_VOD_40B, "Legacy", LG_B, 420 - p * 0.5f, 190, 0, 0, 1); lgT(TXT_VOD_40B, "+", (int)(lgA[0] * 255), (int)(lgA[1] * 255), (int)(lgA[2] * 255), 420 + w * 0.5f, 190, 0, 0, 1); }
      lgOpcoes(420, 354, 0); break;
    case AJ_DESCANSO_PAUSA:
      lgFoto(v == 0 ? "interstellar-hero" : "the-batman-hero", v == 0 ? 0.05f : v == 1 ? 0.60f : 0.90f);
      if (v == 0) { lgT(TXT_VOD_46B, "Interstellar", LG_B, 46, 268, 700, -1, 1); }
      else { lgT(v == 1 ? TXT_VOD_112S : TXT_VOD_30B, "19:04", LG_B, 420, v == 1 ? 196 : 216, 0, 0, v == 1 ? 1 : 0.6f); if (v == 1) lgT(TXT_VOD_22M, i18n("Pausado"), LG_M, 420, 274, 0, 0, 1); }
      lgOpcoes(420, 354, 1); break;
    case AJ_DESCANSO_MUSICA:   // the record with its cover and the hour; or what the usual screensaver shows
      if (v == 0) {
        gfx_cor((GfxRect){ 0, 0, 840, PV_HN1 }, 0, 0.055f, 0.035f, 0.055f, 1);
        gfx_cor((GfxRect){ -70, 20, 400, 400 }, 0.5f, 0.10f, 0.09f, 0.11f, 1);
        for (i = 0; i < 4; i++) { float d = 384 - 44.0f * i; gfx_anel((GfxRect){ 130 - d * 0.5f, 220 - d * 0.5f, d, d }, 0.5f, 1.5f, 1, 1, 1, 0.10f); }
        lgCapa(0, 60, 150, 140, 70);
        lgT(TXT_VOD_58B, "19:04", LG_B, 400, 118, 0, -1, 1);
        lgT(TXT_VOD_22M, i18n("Tocando agora"), (int)(lgA[0] * 255), (int)(lgA[1] * 255), (int)(lgA[2] * 255), 400, 196, 380, -1, 1);
        gfx_cor((GfxRect){ 400, 226, 250, 20 }, 0.5f, 1, 1, 1, 0.92f); gfx_cor((GfxRect){ 400, 258, 160, 12 }, 0.5f, 1, 1, 1, 0.45f);
        gfx_cor((GfxRect){ 400, 292, 360, 6 }, 0.5f, 1, 1, 1, 0.2f); gfx_cor((GfxRect){ 400, 292, 150, 6 }, 0.5f, lgA[0], lgA[1], lgA[2], 1);
      } else {
        lgFoto(v == 1 ? "interstellar-hero" : "the-batman-hero", v == 1 ? 0.05f : v == 2 ? 0.60f : 0.90f);
        if (v == 1) lgT(TXT_VOD_46B, "Interstellar", LG_B, 46, 268, 700, -1, 1); else lgT(v == 2 ? TXT_VOD_112S : TXT_VOD_30B, "19:04", LG_B, 420, v == 2 ? 196 : 216, 0, 0, v == 2 ? 1 : 0.6f);
      }
      lgOpcoes(420, 354, 1); break;
    // --- LegacyMusic ---
    case AJ_LM_DESIGN: lgCartao(70, 92, 190, 214, 0, v == 0); lgCartao(325, 92, 190, 214, 1, v == 1); lgNovo(580, 92, 190, 214, v == 2); lgOpcoes(420, 354, 0); break;
    case AJ_ARENA_DESIGN: case AJ_LT_DESIGN: lgDoisVisuais(op == AJ_LT_DESIGN, v); lgOpcoes(420, 354, 0); break;
    case AJ_LM_ADDONS: { const LgLin l[3] = { { "music", "YouTube Music", NULL, 4 }, { "puzzle", i18n("Fontes de música"), NULL, 4 }, { "plus", i18n("Adicionar"), NULL, 2 } }; lgLinhas(l, 3, 420, 230, 620); break; }
    case AJ_LM_SKIN: for (i = 0; i < 5; i++) lgCartao(38 + 156.0f * i, 104, 140, 200, i, i == v); lgOpcoes(420, 358, 0); break;
    case AJ_LM_GIRO: lgDisco(420, 196, 250, LG_VINIL[valor[AJ_LM_VINIL] & 15], 0); gfx_arco((GfxRect){ 283, 59, 274, 274 }, 6, 0, fminf(1.0f, 1.0f / lmaddontela_giro_volta()), lgA[0], lgA[1], lgA[2], 1); lgT(TXT_VOD_24S, lmaddontela_giro_nome(), LG_B, 420, 358, 700, 0, 1); break;
    case AJ_LM_CAPA_VIVA: { const LmVisual *q = lmvisual();
      lgCapa(0, 90, 130, 120, 18); lgCapa(0, 300, 66, 240, 26); lgCapa(0, 630, 130, 120, 18);
      for (i = 0; i < 3; i++) gfx_anel((GfxRect){ 300 - 9.0f * (float)i, 66 - 9.0f * (float)i, 240 + 18.0f * (float)i, 240 + 18.0f * (float)i }, 0.11f, 3, lgA[0], lgA[1], lgA[2], q->capaViva ? 0.8f - 0.26f * (float)i : 0.12f);
      lgT(TXT_VOD_24S, lmaddontela_capa_nome(), LG_B, 420, 358, 700, 0, 1); break; }
    case AJ_LM_VINIL: lgDisco(150, 210, 170, LG_VINIL[(v + 15) & 15], 1); lgDisco(690, 210, 170, LG_VINIL[(v + 1) & 15], 2); lgDisco(420, 206, 226, LG_VINIL[v & 15], 0); lgT(TXT_VOD_24S, pvE->val, LG_B, 420, 354, 700, 0, 1); break;
    case AJ_LM_CORES_CAPA: pvGrad2((GfxRect){ 420, 0, 420, PV_HN1 }, 0, 215, PV_HEX(164, 80, 63, 1), PV_HEX(64, 32, 138, 1)); lgCapa(0, 120, 118, 180, 22); lgCapa(0, 540, 118, 180, 22); lgMeioLiga(v); break;
    case AJ_LM_AUTOPLAY_ESTILO: {
      static const char *const N[3] = { "Midnight Drive", "Blue Hour", "Paper Planes" };
      lgT(TXT_VOD_20M, i18n("A seguir"), LG_M, 130, 88, 0, -1, 1);
      for (i = 0; i < 3; i++) { lgCapa(v ? i + 1 : i, 130, 110 + 72.0f * i, 60, 12); lgT(TXT_VOD_24S, N[i], LG_B, 212, 140 + 72.0f * i, 400, -1, 1); lgI(v ? "sparkles" : "heart", 690, 140 + 72.0f * i, 30, 0.85f); }
      lgOpcoes(420, 360, 0); break; }
    case AJ_LM_ROMANIZAR: lgT(TXT_VOD_46B, "오늘도 너를 기다려", LG_B, 420, liga ? 190 : 226, 760, 0, 1); if (liga) lgT(TXT_VOD_30S, "oneuldo neoreul gidaryeo", (int)(lgA[0] * 255), (int)(lgA[1] * 255), (int)(lgA[2] * 255), 420, 256, 760, 0, 1); break;
    case AJ_LM_ESTILO_LETRA: {
      static const char *const L[4] = { "I ", "hear ", "you ", "call my name" };
      lgT(TXT_VOD_24S, "Under the city lights", LG_B, 420, 128, 0, 0, 0.35f); lgT(TXT_VOD_24S, "And every road I follow", LG_B, 420, 284, 0, 0, 0.35f);
      if (v == 1) gfx_degrade_radial((GfxRect){ 130, 130, 580, 150 }, 0.5f, 0.5f, 0.5f, 0.5f, 2, (const float[2]){ 0, 1 }, (const unsigned[2]){ PV_HEX(255, 255, 255, 0.20f), PV_HEX(255, 255, 255, 0) });
      if (v < 2) lgT(v ? TXT_VOD_40B : TXT_VOD_34B, "I hear you call my name", LG_B, 420, v ? 198 : 206, 0, 0, 1);
      else { float w = 0, x; for (i = 0; i < 4; i++) w += lgLarg(TXT_VOD_36B, L[i]); x = 420 - w * 0.5f;
        for (i = 0; i < 4; i++) { if (i == 2) lgT(TXT_VOD_36B, L[i], (int)(lgA[0] * 255), (int)(lgA[1] * 255), (int)(lgA[2] * 255), x, 192, 0, -1, 1); else lgT(TXT_VOD_36B, L[i], LG_B, x, 208, 0, -1, i < 2 ? 1 : 0.4f); x += lgLarg(TXT_VOD_36B, L[i]); } }
      lgOpcoes(420, 358, 0); break; }
    case AJ_LM_TRADUZIR: if (liga) { lgLetra("Quédate conmigo", "Stay with me", 160, 1); lgLetra("hasta que salga el sol", "until the sun comes up", 266, 0.4f); } else { lgT(TXT_VOD_34B, "Quédate conmigo", LG_B, 420, 190, 0, 0, 1); lgT(TXT_VOD_34B, "hasta que salga el sol", LG_B, 420, 256, 0, 0, 0.4f); } break;
    case AJ_LM_TROCAR_TRAD: for (i = 0; i < 2; i++) { lgT(TXT_VOD_30B, i ? "Stay with me" : "Quédate conmigo", LG_B, 210 + 420.0f * i, 196, 390, 0, 1); lgT(TXT_VOD_22M, i ? "Quédate conmigo" : "Stay with me", LG_M, 210 + 420.0f * i, 238, 390, 0, 1); } lgMeioLiga(v); break;
    case AJ_LM_MAQUINA: lgMaquina(v); break;
    case AJ_LM_SOM_MEC: { static const unsigned char H[9] = { 28, 124, 62, 24, 16, 16, 82, 36, 20 }; lgI("cassette-tape", 270, 226, 176, liga ? 1 : 0.4f); if (liga) lgOnda(560, 226, H, 9, 14, 10, lgA[0], lgA[1], lgA[2], 1); else lgI("volume-x", 560, 226, 90, 0.6f); break; }
    case AJ_LM_SOM_MEC_VOL: lgI("volume-1", 170, 220, 52, 1); lgBarra(220, 210, 400, 20, 0.25f * (v + 1), 1); lgI("volume-2", 674, 220, 52, 1); lgT(TXT_VOD_30B, pvE->val, LG_B, 420, 286, 0, 0, 1); break;
    case AJ_LM_QUALIDADE: { int n = v == 0 ? 36 : v == 1 ? 22 : 12; lgOndaAc(420, 200, n, v == 0 ? 10 : v == 1 ? 14 : 22, v == 0 ? 8 : v == 1 ? 15 : 31); lgOpcoes(420, 354, 0); break; }
    case AJ_LM_VERSAO: case AJ_LM_CLIPE_SAIR: case AJ_LM_CLIPE_WIFI: {   // the cover, the picture of a video, or half of each
      int clipe = op == AJ_LM_VERSAO ? v == 1 : op == AJ_LM_CLIPE_SAIR ? v == 1 : !liga, meio = op == AJ_LM_VERSAO && v == 2;
      if (clipe || meio) { lgFoto("blade-runner-2049-hero", 0.12f); }
      if (!clipe) { if (meio) { gfx_cor((GfxRect){ 0, 0, 420, 480 }, 0, 0.09f, 0.10f, 0.15f, 1); lgCapa(0, 116, 116, 196, 18); gfx_cor((GfxRect){ 418, 0, 4, 480 }, 0, 1, 1, 1, 0.9f); } else lgCapa(0, 306, 70, 228, 20); }
      if (op == AJ_LM_CLIPE_SAIR && !clipe) lgOndaAc(700, 184, 12, 11, 9);
      { const char *s[2]; s[0] = i18n("A música"); s[1] = i18n("Vídeo"); lgPils(s, 2, meio ? -1 : clipe, 420, 372, clipe || meio); }
      break; }
    case AJ_LM_CLIPE_QUAL: lgFoto("blade-runner-2049-hero", 0.30f); lgT(TXT_VOD_66B, pvE->val, LG_B, 420, 196, 760, 0, 1); lgOpcoes(420, 316, 1); break;
    case AJ_LM_ENTRE: {
      int cruza = v >= 1 && v <= 6, k;
      float q = cruza ? 40.0f + 26.0f * v : v == 7 ? -60 : 0;
      lgCapa(0, 60, 136, 150, 18); lgCapa(1, 630, 136, 150, 18);
      for (k = 0; k < 2; k++) for (i = 0; i < 40; i++) {   // the sound of each song; where they cross, one falls as the other rises
        float x = 232 + i * 9.4f, m = 420, f = k ? (x - (m - q * 0.5f)) / (q > 0 ? q : 1) : ((m + q * 0.5f) - x) / (q > 0 ? q : 1), h = LG_ON[i % 36] * 0.95f;
        if (q <= 0 && (k ? x < m - q * 0.5f : x > m + q * 0.5f)) continue;
        f = f < 0 ? 0 : f > 1 ? 1 : f; h *= f;
        if (h < 5) continue;
        if (k) gfx_cor((GfxRect){ x, 211 - h * 0.5f, 6, h }, 3 / h, 0.09f, 0.76f, 0.70f, 0.85f); else gfx_cor((GfxRect){ x, 211 - h * 0.5f, 6, h }, 3 / h, 1, 0.48f, 0.35f, 0.85f);
      }
      lgOpcoes(420, 356, 0); break; }
    case AJ_LM_NORMALIZAR: {
      static const unsigned char A1[12] = { 28, 36, 26, 32, 160, 184, 150, 176, 50, 58, 44, 50 }, A2[12] = { 96, 106, 90, 100, 110, 116, 104, 114, 100, 106, 94, 104 };
      lgOnda(210, 200, A1, 12, 12, 9, 0.56f, 0.64f, 0.75f, 1); lgOnda(630, 200, A2, 12, 12, 9, lgA[0], lgA[1], lgA[2], 1); lgMeioLiga(v); break; }
    case AJ_LM_PULAR_SILENCIO: lgOndaAc(liga ? 230 : 200, 220, 12, 11, 9); lgOndaAc(liga ? 610 : 640, 220, 12, 11, 9);
      if (liga) { gfx_anel((GfxRect){ 366, 166, 108, 108 }, 0.18f, 3, 1, 1, 1, 0.40f); lgI("skip-forward", 420, 220, 48, 1); } else { static const unsigned char Z[11] = { 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5 }; lgOnda(420, 220, Z, 11, 11, 9, 1, 1, 1, 0.35f); } break;
    case AJ_LM_VELOCIDADE: case AJ_LT_VELOCIDADE: if (op == AJ_LT_VELOCIDADE) lgFoto("blade-runner-2049-hero", 0.25f); lgT(TXT_VOD_66B, pvE->val, LG_B, 420, 196, 760, 0, 1); lgOpcoes(420, 316, op == AJ_LT_VELOCIDADE); break;
    case AJ_LM_TIMER: pvVert(PV_N1R, PV_HEX(22, 30, 58, 1), PV_HEX(7, 8, 14, 1)); lgI("moon", 270, 206, 128, v ? 1 : 0.4f); lgT(TXT_VOD_46B, pvE->val, LG_B, 376, 206, 420, -1, 1); lgOpcoes(420, 354, 0); break;
    case AJ_LM_LETRAS: {   // V_LM_LETRAS: all, synced only, LRCLIB only, captions only, off
      char t[2][120];
      LgLin q[3] = { { "file-text", t[0], NULL, v < 3 ? 4 : 5 }, { "file-text", t[1], NULL, v == 0 || v == 2 ? 4 : 5 }, { "captions", b, NULL, v == 0 || v == 1 || v == 3 ? 4 : 5 } };
      snprintf(t[0], sizeof t[0], "LRCLIB · %s", i18n("Sincronizada")); snprintf(t[1], sizeof t[1], "LRCLIB · %s", i18n("Texto simples")); snprintf(b, sizeof b, "YouTube · %s", i18n("Legendas"));
      lgLinhas(q, 3, 420, 230, 640); break; }
    case AJ_LM_RADIO_FIM: lgCapa(0, 150, 100, 72, 14); lgT(TXT_VOD_24S, "Midnight Drive", LG_B, 244, 136, 0, -1, 1); lgI(liga ? "radio" : "square", 186, 212, 40, 1); lgT(TXT_VOD_24S, i18n(liga ? "Rádio" : "Parar"), LG_B, 244, 212, 400, -1, 1);
      for (i = 0; i < 4 && liga; i++) lgCapa(i + 1, 150 + 92.0f * i, 262, 78, 14); break;
    case AJ_EQ: { static const float Y[8] = { 30, 62, 118, 142, 112, 74, 44, 32 }; for (i = 0; i < 8; i++) { lgCx((GfxRect){ 206 + 58.0f * i, 90, 14, 272 }, 7, 0.14f); lgCx((GfxRect){ 192 + 58.0f * i, 90 + Y[i], 42, 42 }, 21, 1); } break; }
    case AJ_SAIR_LM: lgAparelho((GfxRect){ 100, 104, 400, 224 }, 1); lgI("house", 300, 216, 76, 0.9f);
      if (v < 2) { lgCx((GfxRect){ 530, 180, 240, 72 }, 36, 0.14f); lgCapa(0, 546, 190, 52, 12); lgI(v ? "circle-help" : "volume-2", 680, 216, 40, 1); } else lgI("volume-x", 650, 216, 90, 0.6f);
      lgOpcoes(420, 372, 0); break;
    // --- LegacyTube ---
    case AJ_LT_QUALIDADE: lgFoto("blade-runner-2049-hero", 0.10f); lgOpcoes(420, 230, 1); break;
    case AJ_LT_FORMATO: {
      LgLin l[3] = { { "film", "AV1", NULL, 0 }, { "film", "VP9", NULL, 0 }, { "film", "H.264", NULL, 0 } };
      int q = v == 0 ? 1 : v == 2 ? 0 : 2;
      l[q].est = 1; if (v == 3) l[0].est = l[1].est = 3;
      lgLinhas(l, 3, 420, 230, 620); break; }
    case AJ_LT_FRACO: { lgAparelho((GfxRect){ 96, 110, 330, 200 }, 1); lgI("tv", 261, 210, 84, 0.9f); lgPil("720p", NULL, 470, 160, v == 1); lgPil("H.264", NULL, 470, 222, v == 1); lgPil(i18n("Animações"), "minus", 470, 284, v == 1); lgOpcoes(420, 364, 0); break; }
    case AJ_LT_AUTOPLAY: lgFoto("blade-runner-2049-hero", 0.32f); if (!liga) { lgBarra(46, 342, 748, 10, 1, 0); lgI("rotate-ccw", 420, 216, 92, 1); break; }
      gfx_cor((GfxRect){ 206, 146, 428, 156 }, 0.18f, 0.06f, 0.075f, 0.10f, 0.95f); pvImg("the-batman-hero", (GfxRect){ 230, 168, 200, 112 }, 12, 1); lgT(TXT_VOD_20M, i18n("A seguir"), LG_M, 454, 192, 120, -1, 1); lgT(TXT_VOD_52B, "5", LG_B, 454, 244, 0, -1, 1); lgI("skip-forward", 586, 224, 52, 1); break;
    case AJ_LT_LEGENDAS: lgFoto("blade-runner-2049-hero", 0.10f); if (v != 1) { float w = lgLarg(TXT_VOD_30S, "Hello and welcome back!") + 56; gfx_cor((GfxRect){ 420 - w * 0.5f, 236, w, 62 }, 0.2f, 0, 0, 0, 0.72f); lgT(TXT_VOD_30S, "Hello and welcome back!", LG_B, 420, 267, 0, 0, 1); } lgT(TXT_VOD_22S, pvE->val, LG_B, 420, 354, 760, 0, 1); break;
    case AJ_LT_AUDIO: { LgLin l[2] = { { "languages", pvE->val, NULL, 1 }, { "languages", NULL, NULL, 0 } }; uxValorTexto(op, v ? 0 : 2, b, sizeof b); l[1].t = b; lgFoto("blade-runner-2049-hero", 0.45f); lgLinhas(l, 2, 420, 230, 520); break; }
    case AJ_LT_DISLIKE: lgPil("128K", "thumbs-up", 250, 224, 0); { GfxRect r = { 420, 180, 230, 88 }; if (liga) lgAc(r, 44); else lgCx(r, 44, 0.12f); pvIc("thumbs-down", 452, 202, 44, liga ? lgTinta[0] : 243, liga ? lgTinta[1] : 242, liga ? lgTinta[2] : 239, 1); if (liga) lgT(TXT_VOD_36B, "2.1K", lgTinta[0], lgTinta[1], lgTinta[2], 514, 224, 0, -1, 1); } break;
    case AJ_LT_REFORCO: lgI("volume-2", 170, 210, 74, 1); lgBarra(230, 198, 470, 24, 0, 0); lgCx((GfxRect){ 230, 198, 310, 24 }, 12, 1); if (v) lgAc((GfxRect){ 540, 198, 53.0f * v, 24 }, 12); lgT(TXT_VOD_20M, "100%", LG_M, 540, 252, 0, 0, 1); lgOpcoes(420, 344, 0); break;
    case AJ_SAIR_LT: case AJ_SAIR_CANAL: lgSair(v, op == AJ_SAIR_CANAL); lgOpcoes(420, 364, 0); break;
    case AJ_LT_SB_CATS: lgFoto("blade-runner-2049-hero", 0.10f); lgSegmentos(); lgAviso(i18n("Patrocínio pulado"), "fast-forward"); break;
    case AJ_LT_SB_PERGUNTAR: lgFoto("blade-runner-2049-hero", 0.10f); lgSegmentos(); if (liga) lgPil(i18n("Pular"), "skip-forward", 794 - lgPilMede(i18n("Pular"), "x"), 282, 2); else lgAviso(i18n("Patrocínio pulado"), "fast-forward"); break;
    case AJ_LT_DEARROW_TIT: lgVideo("blade-runner-2049-hero", 50, 88, 320, "YOU WON'T BELIEVE THIS!!!", NULL, 1); lgVideo("blade-runner-2049-hero", 470, 88, 320, "How a jet engine is tested", NULL, 1); lgMeioLiga(v); break;
    case AJ_LT_DEARROW_CAPA: lgVideo("blade-runner-2049-hero", 50, 88, 320, "How a jet engine is tested", NULL, 1); gfx_cor((GfxRect){ 50, 88, 320, 180 }, 14.0f / 180, 1, 0.17f, 0.17f, 0.42f); lgT(TXT_VOD_66B, "WOW!", 255, 230, 0, 210, 178, 0, 0, 1); lgVideo("blade-runner-2049-hero", 470, 88, 320, "How a jet engine is tested", NULL, 1); lgMeioLiga(v); break;
    case AJ_LT_SEM_SHORTS: lgVideo("arrival-hero", 60, 156, 250, "City walk at night", NULL, 1); lgVideo("the-batman-hero", 530, 156, 250, "Best street food", NULL, 1); pvImg("talk-to-me-poster", (GfxRect){ 344, 104, 152, 252 }, 16, liga ? 0.28f : 1); if (liga) { gfx_anel((GfxRect){ 344, 104, 152, 252 }, 16.0f / 252, 3, 1, 1, 1, 0.45f); lgI("eye-off", 420, 230, 60, 1); } break;
    case AJ_LT_SEM_VISTOS: lgVideo("the-batman-hero", 70, 126, 330, "Best street food", NULL, 1); lgVideo("arrival-hero", 440, 126, 330, "City walk at night", NULL, liga ? 0.28f : 1); gfx_cor((GfxRect){ 440, 304, 330, 8 }, 0.5f, 0.90f, 0.20f, 0.20f, liga ? 0.4f : 1); if (liga) lgI("eye-off", 605, 218, 64, 1); break;
    case AJ_LT_PALAVRAS: { static const char *const W[3] = { "spoiler  ×", "reaction  ×", "leak  ×" }; const LgLin l[1] = { { "eye-off", "Ending explained (spoiler)", i18n("Oculto"), 3 } }; float x = 420 - (lgPilMede(W[0], NULL) + lgPilMede(W[1], NULL) + lgPilMede(W[2], NULL) + 28) * 0.5f; for (i = 0; i < 3; i++) x += lgPil(W[i], NULL, x, 170, 1) + 14; lgLinhas(l, 1, 420, 262, 640); break; }
    case AJ_LT_CANAIS: { const LgLin l[3] = { { "circle-user", "Daily Cooking", NULL, 0 }, { "ban", "Clickbait Central", i18n("Oculto"), 3 }, { "circle-user", "Space Today", NULL, 0 } }; lgLinhas(l, 3, 420, 230, 620); break; }
    case AJ_LT_ABAS: {
      const char *s[4] = { i18n("Início"), i18n("Música"), i18n("Ao vivo"), i18n("Biblioteca") };
      float w = 34 + 42, x;
      for (i = 0; i < 4; i++) w += lgPilMede(s[i], NULL);
      x = 420 - w * 0.5f; lgCx((GfxRect){ x - 18, 186, w + 36, 84 }, 42, 0.10f);
      for (i = 0; i < 4; i++) x += lgPil(s[i], i == 2 ? "move-horizontal" : NULL, x, i == 2 ? 206 : 228, i == 2 ? 2 : 0) + 14;
      break; }
    case AJ_LT_PAIS: case AJ_LM_PAIS: { const LgLin l[2] = { { op == AJ_LM_PAIS ? "music" : "trending-up", i18n("Em alta"), NULL, 1 }, { "sparkles", i18n("Novidades"), NULL, 0 } }; lgI("globe", 200, 210, 156, 0.95f); lgLinhas(l, 2, 536, 196, 470); lgT(TXT_VOD_26S, pvE->val, LG_B, 536, 316, 470, 0, 1); break; }
    // --- Live TV and recording ---
    case AJ_IPTVORG: { static const char *const IC[6] = { "newspaper", "music", "trophy", "film", "globe", "tv" }; for (i = 0; i < 6; i++) { GfxRect r = { 126 + 204.0f * (i % 3), 100 + 134.0f * (i / 3), 180, 114 }; lgCx(r, 20, 0.11f); lgI(IC[i], r.x + 90, r.y + 57, 54, 1); } break; }
    case AJ_LEGASYNC_LIVETV: lgAparelho((GfxRect){ 130, 140, 290, 172 }, 1); lgI("tv", 275, 226, 66, 1); lgI("refresh-cw", 500, 226, 74, liga ? 1 : 0.25f); lgAparelho((GfxRect){ 590, 116, 116, 220 }, 0); lgI("smartphone", 648, 226, 52, 1); break;
    case AJ_LEGASYNC_DRIVE: lgAparelho((GfxRect){ 126, 140, 290, 172 }, 1); lgI("settings", 271, 226, 66, 1); lgI("arrow-right", 476, 226, 52, 0.6f); lgI("cloud-upload", 632, 226, 156, 1); break;
    case AJ_YT_CONTA: { const LgLin l[2] = { { "users", i18n("Inscrições"), NULL, 0 }, { "history", i18n("Histórico"), NULL, 0 } }; lgCapa(1, 110, 96, 76, 38); lgT(TXT_VOD_26B, "YouTube", LG_B, 206, 134, 0, -1, 1); lgI("circle-check", 700, 134, 44, 1); lgLinhas(l, 2, 420, 278, 620); break; }
    case AJ_LEGASYNC_AGORA: lgI("refresh-cw", 420, 186, 132, 1); lgPil(i18n("Atualizado"), "check", 420 - lgPilMede(i18n("Atualizado"), "check") * 0.5f, 310, 1); break;
    case AJ_LIVETV_FONTES: {   // all, lists and IPTV only, add-ons only
      const LgLin l[3] = { { "list-video", "M3U", NULL, v < 2 ? 4 : 5 }, { "server", "Xtream · Stalker", NULL, v < 2 ? 4 : 5 }, { "puzzle", i18n("Addons"), NULL, v != 1 ? 4 : 5 } };
      lgLinhas(l, 3, 420, 230, 620); break; }
    case AJ_DVR_GRAVACOES: { char s[64]; snprintf(s, sizeof s, "%s · 42 min", i18n("Hoje")); lgVideo("the-batman-hero", 70, 112, 330, "Evening news", s, 1); snprintf(b, sizeof b, "%s · 110 min", i18n("Ontem")); lgVideo("arrival-hero", 440, 112, 330, "Late movie", b, 1); gfx_cor((GfxRect){ 86, 128, 76, 40 }, 0.5f, 0.85f, 0.25f, 0.29f, 1); lgT(TXT_VOD_20B, "REC", 255, 255, 255, 124, 148, 0, 0, 1); break; }
    case AJ_DVR_ESPACO: { static const int G[4] = { 2, 5, 10, 20 }; float p = 1.4f / G[v & 3]; lgI("hard-drive", 150, 156, 74, 1); snprintf(b, sizeof b, "1.4 / %d GB", G[v & 3]); lgT(TXT_VOD_36B, b, LG_B, 212, 156, 500, -1, 1); lgBarra(114, 218, 612, 28, p, 1); lgOpcoes(420, 324, 0); break; }
    case AJ_DVR_MARGEM: { static const int M[5] = { 0, 1, 2, 5, 10 }; float w = M[v % 5] ? 56 + 8.0f * M[v % 5] : 0; GfxRect r = { 90, 150, 660, 96 }; lgCx(r, 20, 0.08f); if (w > 0) { gfx_cor(r, 20.0f / 96, lgA[0], lgA[1], lgA[2], 0.55f); snprintf(b, sizeof b, "+%d", M[v % 5]); lgT(TXT_VOD_24S, b, LG_B, 90 + w * 0.5f, 198, 0, 0, 1); lgT(TXT_VOD_24S, b, LG_B, 750 - w * 0.5f, 198, 0, 0, 1); } gfx_cor((GfxRect){ 90 + w, 150, 660 - 2 * w, 96 }, w > 0 ? 0.04f : 20.0f / 96, 0.85f, 0.25f, 0.29f, 1); lgT(TXT_VOD_26B, "Evening news", 255, 255, 255, 420, 198, 0, 0, 1); lgOpcoes(420, 324, 0); break; }
    case AJ_LIVETV_ADDONS: { char s[2][64]; const LgLin l[3] = { { "puzzle", "Sports TV", s[0], 0 }, { "puzzle", "World TV", s[1], 0 }, { "arrow-right", i18n("Guia de TV"), NULL, 1 } }; snprintf(s[0], 64, "400 %s", i18n("canais")); snprintf(s[1], 64, "120 %s", i18n("canais")); lgLinhas(l, 3, 420, 230, 620); break; }
    case AJ_LIVETV_CONTAS_IR: { const LgLin l[3] = { { "list-video", "M3U", NULL, 4 }, { "server", "Xtream", NULL, 4 }, { "satellite-dish", "Stalker", NULL, 5 } }; lgLinhas(l, 3, 420, 230, 620); break; }
    // --- Legacy Arena ---
    case AJ_ARENA_ESCONDER_PLACAR: lgJogo(210, 206, 376, "98", "101", "Q3", 1); lgJogo(630, 206, 376, "–", "–", i18n("Oculto"), 1); lgMeioLiga(v); break;
    case AJ_ARENA_LEMBRETE_SINTONIA: lgFoto("the-batman-hero", 0.62f); gfx_cor((GfxRect){ 220, 112, 400, 232 }, 0.12f, 0.06f, 0.075f, 0.10f, 0.96f); LG_GSW(330, 190, 96); LG_DEN(510, 190, 96); if (liga) { lgI("tv", 380, 296, 44, 1); lgT(TXT_VOD_36B, "5", LG_B, 440, 296, 0, 0, 1); } else lgI("bell", 420, 296, 48, 1); break;
    case AJ_ARENA_TIMES: for (i = 0; i < 3; i++) { float x = 200 + 220.0f * i; lgCx((GfxRect){ x - 86, 140, 172, 172 }, 86, 0.10f); if (i == 0) LG_GSW(x, 226, 112); else if (i == 1) LG_LAL(x, 226, 112); else LG_BOS(x, 226, 112); lgAc((GfxRect){ x + 34, 260, 52, 52 }, 26); pvIc("star", x + 46, 272, 28, lgTinta[0], lgTinta[1], lgTinta[2], 1); } break;
    case AJ_ARENA_LIGAS: { const LgLin l[3] = { { "star", "NBA", NULL, 1 }, { "star", "PBA", NULL, 1 }, { "trophy", "Premier League", NULL, 0 } }; lgLinhas(l, 3, 420, 230, 620); break; }
    case AJ_ARENA_LEMBRETES: lgFoto("blade-runner-2049-hero", 0.10f); snprintf(b, sizeof b, "Lakers x Celtics · 10 min"); lgAviso(b, "bell"); lgBarra(46, 342, 748, 10, 0.5f, 0); break;
    case AJ_ARENA_ALERTAS: lgFoto("blade-runner-2049-hero", 0.10f); if (v) lgJogo(560, 128, 470, "98", "101", "Q4 1:20", 1); lgOpcoes(420, 354, 1); break;
    case AJ_ARENA_TODAS_LIGAS: { static const char *const L[9] = { "NBA", "PBA", "EPL", "La Liga", "UFC", "F1", "MLB", "NHL", "ATP" }; for (i = 0; i < 9; i++) { GfxRect r = { 150 + 184.0f * (i % 3), 116 + 82.0f * (i / 3), 170, 64 }; int on = liga || i < 3; if (on) lgAc(r, 32); else lgCx(r, 32, 0.07f); lgT(TXT_VOD_24S, L[i], on ? lgTinta[0] : 243, on ? lgTinta[1] : 242, on ? lgTinta[2] : 239, r.x + 85, r.y + 32, 150, 0, on ? 1 : 0.4f); } break; }
    case AJ_ARENA_APISPORTS: { const LgLin l[3] = { { "key", "•••• •••• ••••", NULL, 0 }, { "trophy", "PBA", NULL, 1 }, { "trophy", "MPBL · PVL", NULL, 0 } }; lgLinhas(l, 3, 420, 230, 620); break; }
    // --- this device and Legacy+ ---
    case AJ_CAST_RECEBER: lgAparelho((GfxRect){ 120, 104, 118, 214 }, 0); lgI("play", 179, 211, 54, 1); lgI("cast", 340, 211, 90, v == 2 ? 0.25f : 1); lgAparelho((GfxRect){ 440, 112, 336, 200 }, 1); if (v != 2) pvImg("blade-runner-2049-hero", (GfxRect){ 446, 118, 324, 188 }, 9, 1); else lgI("tv", 608, 212, 76, 0.4f); lgOpcoes(420, 366, 0); break;
    case AJ_CAST_PERGUNTAR:
      if (liga) { gfx_cor((GfxRect){ 190, 118, 460, 224 }, 0.12f, 0.106f, 0.122f, 0.161f, 1); lgI("smartphone", 366, 184, 64, 1); lgI("arrow-right", 420, 184, 32, 0.6f); lgI("tv", 478, 184, 64, 1);
        { float w = lgPilMede(i18n("Permitir"), NULL), x = 420 - (w + lgPilMede(i18n("Agora não"), NULL) + 14) * 0.5f; lgPil(i18n("Permitir"), NULL, x, 284, 2); lgPil(i18n("Agora não"), NULL, x + w + 14, 284, 0); } }
      else { lgAparelho((GfxRect){ 220, 104, 400, 240 }, 1); pvImg("blade-runner-2049-hero", (GfxRect){ 226, 110, 388, 228 }, 9, 1); } break;
    case AJ_CAST_PARES: { const LgLin l[3] = { { "smartphone", i18n("Celular"), i18n("Pareado"), 0 }, { "laptop", "Tablet", i18n("Pareado"), 0 }, { "trash-2", i18n("Remover"), NULL, 0 } }; lgLinhas(l, 3, 420, 230, 620); break; }
    case AJ_CAST_NOME: lgAparelho((GfxRect){ 96, 124, 330, 200 }, 1); lgI("tv", 261, 224, 84, 1); lgT(TXT_VOD_40B, i18n("Sala"), LG_B, 466, 224, 340, -1, 1); break;
    case AJ_CEL_MODO: if (v < 2) { lgI("qr-code", 280, 206, 168, 1); if (v == 0) lgT(TXT_VOD_58B, "4826", LG_B, 560, 206, 0, 0, 1); else { lgI("link", 520, 206, 72, 1); lgT(TXT_VOD_36B, "5:00", LG_B, 620, 206, 0, 0, 1); } } else { lgI("qr-code", 420, 206, 150, 0.2f); lgI("ban", 420, 206, 90, 1); } lgOpcoes(420, 356, 0); break;
    case AJ_CEL_PAREADOS: lgAparelho((GfxRect){ 120, 96, 146, 268 }, 0); lgI("keyboard", 193, 230, 66, liga ? 1 : 0.3f); lgI("arrow-right", 326, 230, 50, liga ? 0.6f : 0.2f); { float w; lgCx((GfxRect){ 386, 184, 380, 92 }, 24, 0.12f); lgI("search", 428, 230, 38, 1); w = liga ? lgT(TXT_VOD_28S, "dune part two", LG_B, 462, 230, 0, -1, 1) : 0; lgAc((GfxRect){ 468 + w, 208, 4, 44 }, 2); } break;
    case AJ_CEL_PORTA: lgI("router", 260, 200, 132, 1); lgT(TXT_VOD_88B, pvE->val, LG_B, 370, 200, 0, -1, 1); lgOpcoes(420, 340, 0); break;
    case AJ_NUVIO_CODIGO: for (i = 0; i < 6; i++) { char c[2] = { "4K7QX2"[i], 0 }; lgCx((GfxRect){ 126 + 100.0f * i, 160, 86, 120 }, 20, 0.14f); lgT(TXT_VOD_52B, c, LG_B, 169 + 100.0f * i, 220, 0, 0, 1); } lgI("smartphone", 420, 330, 48, 0.8f); break;
    case AJ_ATUALIZAR_BETA: { const LgLin l[1] = { { "download", "Nuvio Legacy+ beta", NULL, 0 } }; lgLinhas(l, 1, 420, 200, 640); lgPil(i18n("Baixar"), "download", 420 - lgPilMede(i18n("Baixar"), "x") * 0.5f, 288, 1); break; }
    case AJ_OV_ESTAVEL: case AJ_OV_NAMER: { const char *n = op == AJ_OV_NAMER ? "Namer's Nuvio Legacy" : "Nuvio Legacy"; lgI(op == AJ_OV_NAMER ? "flask-conical" : "shield-check", 200, 220, 140, 1); lgT(TXT_VOD_36B, n, LG_B, 306, 200, 500, -1, 1); lgT(TXT_VOD_22M, i18n(op == AJ_OV_NAMER ? "Em teste" : "Original"), LG_M, 306, 250, 500, -1, 1); break; }
    default: break;
  }
}
// The settings drawn here.
static int lgTem(int op) {
  switch (op) {
    case AJ_FONTE_ICONES: case AJ_MINI_QUALIDADE: case AJ_MINI_DECODER: case AJ_SEEK_PASSO: case AJ_SEEK_ACELERAR: case AJ_QUADROS_TAXA: case AJ_ABERTURA_ANIM: case AJ_DESCANSO_PAUSA: case AJ_DESCANSO_MUSICA:
    case AJ_LM_DESIGN: case AJ_LM_GIRO: case AJ_LM_CAPA_VIVA: case AJ_LM_ADDONS: case AJ_LM_SKIN: case AJ_LM_VINIL: case AJ_LM_CORES_CAPA: case AJ_LM_AUTOPLAY_ESTILO: case AJ_LM_ROMANIZAR: case AJ_LM_ESTILO_LETRA: case AJ_LM_TRADUZIR:
    case AJ_LM_TROCAR_TRAD: case AJ_LM_MAQUINA: case AJ_LM_SOM_MEC: case AJ_LM_SOM_MEC_VOL: case AJ_LM_QUALIDADE: case AJ_LM_VERSAO: case AJ_LM_CLIPE_QUAL: case AJ_LM_CLIPE_SAIR: case AJ_LM_CLIPE_WIFI: case AJ_LM_ENTRE: case AJ_LM_NORMALIZAR: case AJ_LM_PULAR_SILENCIO: case AJ_LM_VELOCIDADE:
    case AJ_LM_TIMER: case AJ_LM_LETRAS: case AJ_LM_RADIO_FIM: case AJ_EQ: case AJ_SAIR_LM:
    case AJ_LT_QUALIDADE: case AJ_LT_FORMATO: case AJ_LT_FRACO: case AJ_LT_AUTOPLAY: case AJ_LT_VELOCIDADE: case AJ_LT_LEGENDAS: case AJ_LT_AUDIO: case AJ_LT_DISLIKE: case AJ_LT_REFORCO: case AJ_SAIR_LT:
    case AJ_LT_SB_CATS: case AJ_LT_SB_PERGUNTAR: case AJ_LT_DEARROW_TIT: case AJ_LT_DEARROW_CAPA: case AJ_LT_SEM_SHORTS: case AJ_LT_SEM_VISTOS: case AJ_LT_PALAVRAS: case AJ_LT_CANAIS: case AJ_LT_ABAS:
    case AJ_LT_PAIS: case AJ_LM_PAIS:
    case AJ_IPTVORG: case AJ_LEGASYNC_LIVETV: case AJ_LEGASYNC_DRIVE: case AJ_YT_CONTA: case AJ_LEGASYNC_AGORA: case AJ_SAIR_CANAL: case AJ_LIVETV_FONTES: case AJ_DVR_GRAVACOES: case AJ_DVR_ESPACO:
    case AJ_DVR_MARGEM: case AJ_LIVETV_ADDONS: case AJ_LIVETV_CONTAS_IR:
    case AJ_ARENA_DESIGN: case AJ_LT_DESIGN:
    case AJ_ARENA_ESCONDER_PLACAR: case AJ_ARENA_LEMBRETE_SINTONIA: case AJ_ARENA_TIMES: case AJ_ARENA_LIGAS: case AJ_ARENA_LEMBRETES: case AJ_ARENA_ALERTAS: case AJ_ARENA_TODAS_LIGAS: case AJ_ARENA_APISPORTS:
    case AJ_CAST_RECEBER: case AJ_CAST_PERGUNTAR: case AJ_CAST_PARES: case AJ_CAST_NOME: case AJ_CEL_MODO: case AJ_CEL_PAREADOS: case AJ_CEL_PORTA: case AJ_NUVIO_CODIGO: case AJ_ATUALIZAR_BETA:
    case AJ_ROTAS:
    case AJ_QUAL_SELOS: case AJ_QUAL_ESTILO: case AJ_QUAL_APAGADOS: case AJ_QUAL_FONTE: case AJ_QUAL_SERIES: case AJ_QUAL_HOME:
    case AJ_OV_ESTAVEL: case AJ_OV_NAMER: return 1;
    default: return 0;
  }
}
