// LEGACYMUSIC V3: colours of the cover, text, buttons, pictures, song lines and cards.

static const Cor COURO = { 255, 212, 148 };   // the gold of the charts
static const Cor CW = { 255, 255, 255 }, CP = { 12, 15, 20 };
// --- the colours ---------------------------------------------------------------------------
typedef struct { float alto[3], baixo[3], ac[3]; } Pal;
static Pal pal = { { 0.17f, 0.20f, 0.26f }, { 0.035f, 0.04f, 0.055f }, { 0.66f, 0.83f, 1.0f } }, palAlvo;
static char palDe[700];
static int palTem;
static void ambFazer(const unsigned char *px);   // the light of the room (lmnovo_obj.inc)
static void corPedir(const char *capa0) {
  static const Pal P0 = { { 0.17f, 0.20f, 0.26f }, { 0.035f, 0.04f, 0.055f }, { 0.66f, 0.83f, 1.0f } };
  unsigned char px[16 * 16 * 4];
  char b[640], u[700];
  const char *url = urlDe(capa0 ? capa0 : "", b, sizeof b);
  if (!palTem) { palAlvo = P0; palTem = 1; }
  if (!ajustes_lm_cores_capa() || !url[0]) { palAlvo = P0; if (palDe[0]) ambFazer(NULL); palDe[0] = 0; return; }
  if (!strcmp(palDe, url)) return;
  if (!lmcapa_tex(url, X(176), u, sizeof u) || !tex_cores(u, px)) return;   // not here yet: the colours of before stay
  snprintf(palDe, sizeof palDe, "%s", url);
  ambFazer(px);
  { float s[3] = { 0, 0, 0 }, l, k;
    LmsPaleta p;
    for (int i = 0; i < 256; i++) for (int c = 0; c < 3; c++) s[c] += (float)px[i * 4 + c] / (255.0f * 256.0f);
    l = s[0] * 0.30f + s[1] * 0.59f + s[2] * 0.11f;
    for (int c = 0; c < 3; c++) s[c] = fmaxf(0.0f, l + (s[c] - l) * 1.35f);
    // White text goes over it: a light cover gives a dark page of the same colour.
    k = l > 0.01f ? anim_clamp(l, 0.13f, 0.25f) / l : 1.0f;
    for (int c = 0; c < 3; c++) { palAlvo.alto[c] = fminf(0.52f, s[c] * k + 0.012f); palAlvo.baixo[c] = palAlvo.alto[c] * 0.22f + 0.012f; }
    lms_cores_capa(px, &p);
    for (int c = 0; c < 3; c++) palAlvo.ac[c] = p.acento[c] + (1.0f - p.acento[c]) * 0.52f; }
}
static void corPasso(float dt) {
  float k = animRed() ? 1.0f : fminf(1.0f, dt * 4.0f), *a = pal.alto, *b = palAlvo.alto;
  if (palTem) for (int i = 0; i < 9; i++) a[i] += (b[i] - a[i]) * k;
}
static unsigned H4(const float *c, float a) {
  unsigned v = 0;
  for (int i = 0; i < 3; i++) v = v << 8 | (unsigned)(anim_clamp(c[i], 0.0f, 1.0f) * 255.0f + 0.5f);
  return v << 8 | (unsigned)(anim_clamp(a, 0.0f, 1.0f) * 255.0f + 0.5f);
}
static Cor CA(void) { return (Cor){ (int)(pal.ac[0] * 255.0f), (int)(pal.ac[1] * 255.0f), (int)(pal.ac[2] * 255.0f) }; }
// One opaque pass: the page's colour, flat down to `ate` (so a picture melts into it).
static void fundo(float ate) {
  float amp, o = lmmove_onda(&amp);
  const float p[3] = { 0.0f, anim_clamp(ate / LH + 0.05f * o, 0.02f, 0.95f), 1.0f };
  const unsigned c[3] = { H4(pal.alto, 1), H4(pal.alto, 1), H4(pal.baixo, 1) };
  gfx_degrade((GfxRect){ 0, 0, LW, LH }, 0, 0, 3, p, c);
}

// --- text ----------------------------------------------------------------------------------
// al: 0 left, 1 centred on x, 2 right edge at x. Returns the width.
static float TT(TxtEstilo e, const char *s, float x, float y, float lim, Cor c, float a, int al) {
  TxtLinha l;
  if (!s || !s[0] || lim < 6.0f) return 0.0f;
  l = txt_linha_corta(e, s, c.r, c.g, c.b, 255, lim);
  txt_desenhar_alpha(l, x - (al == 1 ? (float)l.w * 0.5f : al == 2 ? (float)l.w : 0.0f), y, a);
  return (float)l.w;
}
// A long name walks from side to side on "Now playing"; with animations reduced it is cut.
static void corrida(TxtEstilo e, const char *s, float x, float y, float lim, Cor c, int meio) {
  float w = larg(e, s), k, sobra = w - lim;
  if (sobra <= 1.0f || animRed() || w * gfx_px_por_unidade() > 2000.0f) { TT(e, s, meio ? x + lim * 0.5f : x, y, lim, c, 1.0f, meio); return; }
  { float seg = sobra / X(34) + 2.6f, t = fmodf((float)(agoraT % 3600000u) / 1000.0f, seg * 2.0f);
    if (t > seg) t = seg * 2.0f - t;
    k = anim_clamp((t - 1.3f) / (seg - 2.6f), 0.0f, 1.0f); }
  { GfxRecorteAnt r = gfx_recorte_dentro(x, y - X(4), lim, altE(e) + X(8));
    txt_desenhar_alpha(txt_linha(e, s, c.r, c.g, c.b, 255), x - sobra * k, y, 1.0f);
    gfx_recorte_voltar(r); }
}
static void tempo(long s, char *d, size_t n) { if (s < 0) s = 0; if (s >= 3600) snprintf(d, n, "%ld:%02ld:%02ld", s / 3600, s / 60 % 60, s % 60); else snprintf(d, n, "%ld:%02ld", s / 60, s % 60); }

// --- pieces ----------------------------------------------------------------------------------
static void vidro(GfxRect r, float px, int escuro) {
  float k = ra(r, px);
  if (escuro) gfx_cor(r, k, pal.baixo[0] * 0.8f + 0.055f, pal.baixo[1] * 0.8f + 0.06f, pal.baixo[2] * 0.8f + 0.075f, 0.985f);
  else gfx_cor(r, k, 1, 1, 1, 0.105f);
  gfx_vidro_aro(r, k, 1.4f, 1, 1, 1, escuro ? 0.13f : 0.16f);
}
static void ptMenuFaixa(int id, int f);
// A glyph drawn filled ("play", "pause"...) or a line icon of the pack, by its file name.
static void ico(const char *n, float cx, float cy, float t, Cor c, float a) {
  float r = (float)c.r / 255.0f, g = (float)c.g / 255.0f, b = (float)c.b / 255.0f;
  if (!strcmp(n, "aj_play")) { gfx_rect((GfxRect){ cx - t * 0.40f, cy - t * 0.46f, t * 0.92f, t * 0.92f }, 0, GFX_PLAY, 0, 0, 0, 0, r, g, b, a); return; }
  if (!strcmp(n, "aj_pause")) { for (int i = 0; i < 2; i++) gfx_cor((GfxRect){ cx + t * (i ? 0.10f : -0.34f), cy - t * 0.40f, t * 0.24f, t * 0.80f }, 0.09f, r, g, b, a); return; }
  gfx_icone((GfxRect){ cx - t * 0.5f, cy - t * 0.5f, t, t }, n, r, g, b, a);
}
static float btL(float h, const char *s, float px) { return s && s[0] ? larg(E(px, 1), s) + X(h * 0.42f) + X(9) + X(h * 0.92f) : X(h); }
// tipo: 0 glass, 1 white, 2 on (tinted). `w` 0 = by its text; with a text too long it shrinks.
static float bt(int id, float x, float y, float h, const char *s, const char *ic, int tipo, float w) {
  float px = h >= 46.0f ? 15.5f : 14.5f, t = X(h * 0.42f), v = s && s[0] ? X(9) : 0.0f, tw;
  int f = emFoco(id), claro = tipo == 1 || f;
  Cor c = claro ? CP : tipo == 2 ? CA() : CW;
  GfxRect r;
  TxtEstilo e = E(px, 1);
  if (w <= 0.0f) w = btL(h, s, px);
  r = (GfxRect){ x, y, w, X(h) };
  if (s && s[0]) while (px > 10.5f && larg(e, s) + (ic ? t + v : 0.0f) + X(14) > w) { px -= 1.0f; e = E(px, 1); }
  if (s && s[0] && ic && larg(e, s) + t + v + X(14) > w) { ic = NULL; px = h >= 46.0f ? 15.5f : 14.5f; do { e = E(px, 1); px -= 1.0f; } while (px > 9.5f && larg(e, s) + X(14) > w); }   // the word matters more than its icon
  if (claro) gfx_cor(r, 0.5f, 1, 1, 1, tipo == 1 && !f ? 0.95f : 1.0f);
  else { gfx_cor(r, 0.5f, 1, 1, 1, tipo == 2 ? 0.20f : 0.115f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.17f); }
  if (f) gfx_anel_fora(r, 0.5f, X(2.2f), X(2.4f), 1, 1, 1, 1.0f);
  tw = s && s[0] ? fminf(larg(e, s), w - X(12) - (ic ? t + v : 0.0f)) : 0.0f;
  { float tx = x + (w - tw - (ic ? t + v : 0.0f)) * 0.5f, cy = y + X(h) * 0.5f;
    if (ic) { ico(ic, tx + t * 0.5f, cy, t, c, 1.0f); tx += t + v; }
    if (tw > 0.0f) TT(e, s, tx, cy - altE(e) * 0.5f, tw + 2.0f, c, 1.0f, 0); }
  item(id, r);
  return w;
}
static float progresso(void);   // played, 0..1 (lmnovo_telas.inc)
static LmNivel som_;   // the song as it is heard now, softened (vuPasso)
static void barras(float x, float cy, float t, Cor c, int anda) {   // the three little bars of the song that plays
  static const float H0[3] = { 0.55f, 0.95f, 0.72f };
  static const int F0[3] = { 0, 3, 5 };   // low, middle and high of the song itself
  for (int i = 0; i < 3; i++) {
    float k = !anda || discoPara() ? H0[i] : lmnivel_ha() ? 0.16f + 0.84f * fmaxf(som_.faixa[F0[i]], som_.faixa[F0[i] + 1] * 0.8f) : 0.35f + 0.6f * fabsf(sinf((float)(agoraT % 100000u) * 0.0042f + (float)i * 1.9f)), h = t * k;
    gfx_cor((GfxRect){ x + t * 0.36f * (float)i, cy + t * 0.5f - h, t * 0.22f, h }, fminf(0.5f, t * 0.09f / h), (float)c.r / 255.0f, (float)c.g / 255.0f, (float)c.b / 255.0f, 1.0f);
  }
}
// A cover, square. `redondo` for a person. alto = 1: the upper part of a tall crop shows.
static int fotoAnda;   // the next one is the large cover of a page: it may move
static void foto(const char *capa0, GfxRect r, float raio, int redondo) {
  char b[640], u[700];
  const char *url = urlDe(capa0 ? capa0 : "", b, sizeof b);
  GLuint t = r.y < LH && r.y + r.h > 0.0f && r.x < LW && r.x + r.w > 0.0f ? lmcapa_tex(url, r.w, u, sizeof u) : 0;
  if (r.y >= LH || r.y + r.h <= 0.0f || r.x >= LW || r.x + r.w <= 0.0f) return;
  if (redondo) raio = 0.5f;
  if (t) {
    float asp = tex_aspecto(u);
    if (fotoAnda) t = lmmove_capa(LMM_ALBUM, t, &asp, r.w);
    fotoAnda = 0;
    gfx_tex_aspect_atual = asp;
    gfx_card_forcar_cover_atual = 1.0f;
    gfx_rect(r, t, GFX_CARD, 0, 0, 0, raio, 1, 1, 1, 1);
    gfx_card_forcar_cover_atual = 0.0f; gfx_tex_aspect_atual = 0.0f;
  } else {
    gfx_cor(r, raio, pal.alto[0] * 0.8f + 0.09f, pal.alto[1] * 0.8f + 0.09f, pal.alto[2] * 0.8f + 0.10f, 1.0f);
    ico(redondo ? "aj_user" : "aj_music", r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w * 0.34f, CW, 0.34f);
  }
  gfx_vidro_aro(r, raio, 1.2f, 1, 1, 1, 0.10f);
}
static void sombra(GfxRect r, float raio, float t) { if (!simples()) gfx_rect((GfxRect){ r.x - t * 0.6f, r.y + t * 0.25f, r.w + t * 1.2f, r.h + t }, 0, GFX_SOMBRA, 1.0f, 0, 0, raio, 0, 0, 0, 0.42f); }
// The large picture that melts into the page: from the right on a TV, from the top on a phone.
static void sangra(const char *capa0, float w, float h) {
  char b[640], u[700];
  const char *url = urlDe(capa0 ? capa0 : "", b, sizeof b);
  GLuint t = capaTem(url) ? lmcapa_tex(url, w, u, sizeof u) : 0;
  float x = LW - w, y = -tl.rol;
  static const float PH[3] = { 0.0f, 0.10f, 0.62f }, PV[3] = { 0.40f, 0.94f, 1.0f };
  if (!t || y + h <= 0.0f) return;
  gfx_recorte(x, fmaxf(0.0f, y), w, h + fminf(0.0f, y));
  gfx_tex_aspect_atual = tex_aspecto(u); gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect((GfxRect){ x, y - (w - h) * 0.20f, w, w }, t, GFX_CARD, 0, 0, 0, 0.0f, 1, 1, 1, 1);
  gfx_card_forcar_cover_atual = 0.0f; gfx_tex_aspect_atual = 0.0f;
  gfx_sem_recorte();
  { const unsigned c[3] = { H4(pal.alto, 1), H4(pal.alto, 1), H4(pal.alto, 0) }, v[3] = { H4(pal.alto, 0), H4(pal.alto, 1), H4(pal.alto, 1) };
    if (!retr()) gfx_degrade((GfxRect){ x - 2.0f, y - 2.0f, w + 4.0f, h + 4.0f }, 0, 1, 3, PH, c);
    gfx_degrade((GfxRect){ x - 2.0f, y, w + 4.0f, h + 3.0f }, 0, 0, 3, PV, v); }
}
static int tocaAgora(const char *id) { LtItem c; return lmus_atual(&c) && !strcmp(c.id, id); }

static float titulo(int fil, const char *s, float x, float y, float w, int mais) {   // a row's name; "See all" when there is a page
  TxtEstilo e = E(retr() ? 20 : 21, 1);
  float h = altE(e), vw = 0.0f;
  if (mais) {
    const char *t = i18n("Ver tudo");
    TxtEstilo v = E(14, 1);
    int f = emFoco(I_TUDO + fil);
    vw = larg(v, t) + X(36);
    { GfxRect r = { x + w - vw, y + h * 0.5f - X(15), vw, X(30) };
      if (f) { gfx_cor(r, 0.5f, 1, 1, 1, 1); gfx_anel_fora(r, 0.5f, X(2), X(2.2f), 1, 1, 1, 1); }
      TT(v, t, r.x + X(12), r.y + (r.h - altE(v)) * 0.5f, vw, f ? CP : CW, f ? 1.0f : 0.66f, 0);
      ico("aj_chevron-right", r.x + r.w - X(14), r.y + r.h * 0.5f, X(15), f ? CP : CW, f ? 1.0f : 0.6f);
      item(I_TUDO + fil, r); }
  }
  TT(cabe(retr() ? 20 : 21, 14, 1, s, w - vw - X(10)), s, x, y, w - vw - X(10), CW, 1.0f, 0);
  return h + X(15);
}
// One song. num < 0: no number. Returns nothing: the line is `h` px high.
enum { FL_CAPA = 1, FL_MOVE = 2, FL_SEMSUB = 4, FL_PARA = 8 };
static void linha(int id, const LmpFaixa *f, float x, float y, float w, float h, int num, int fl, const char *subT) {
  GfxRect r = { x, y, w, X(h) };
  int fo = emFoco(id), toca = tocaAgora(f->it.id), para = !strcmp(lmus_para_depois(), f->it.id) && f->it.id[0];
  Cor c = fo ? CP : CW;
  float a2 = fo ? 0.72f : 0.64f, px = x + X(fl & FL_CAPA ? 8 : 14), dir = x + w - X(14), cy = y + X(h) * 0.5f, xm = 0.0f;
  char t[32], b[640], sub[260];
  item(id, r);
  if (y > LH || y + X(h) < 0.0f) return;
  if (fo) { gfx_cor(r, ra(r, 14), 1, 1, 1, 1.0f); }
  else if (pega >= 0 && (fl & FL_MOVE) && id == ID(0, pega)) gfx_anel(r, ra(r, 14), 2.0f, 1, 1, 1, 0.8f);
  if (num >= 0) {
    if (toca) barras(px + X(4), cy, X(16), fo ? CP : CA(), lmus_estado() == LM_TOCANDO);
    else { snprintf(t, sizeof t, "%d", num + 1); TT(E(15, 1), t, px + X(12), cy - altE(E(15, 1)) * 0.5f, X(34), c, a2, 1); }
    px += X(24) + X(14);
  }
  if (fl & FL_CAPA) {
    float q = X(h - 16);
    foto(capaTem(f->it.capa) ? f->it.capa : capaDe(&f->it, b, sizeof b), (GfxRect){ px, cy - q * 0.5f, q, q }, X(8) / q, 0);
    if (toca && num < 0) { gfx_cor((GfxRect){ px, cy - q * 0.5f, q, q }, X(8) / q, 0, 0, 0, 0.55f); barras(px + q * 0.5f - X(7), cy, X(16), CA(), lmus_estado() == LM_TOCANDO); }
    px += q + X(14);
  }
  // On a phone the three dots open the menu; on a TV it is holding OK.
  xm = dir - X(19);
  ico(fl & FL_MOVE ? "aj_menu" : "aj_ellipsis", xm + X(9.5f), cy, X(19), c, fo ? 0.9f : 0.45f);
  if (cel()) { float m = fmaxf(X(44), TOQUE_MIN / laEsc() * 0.8f); ponteiro_alvo(x + w - m, y, m, X(h), NULL, ptMenuFaixa, id, fase); }
  dir = xm - X(12);
  if (para) { ico("aj_square", dir - X(8), cy, X(16), fo ? CP : CA(), 1.0f); dir -= X(28); }
  if (f->it.duracao > 0 && w > X(260) && !(para && retr())) { tempo(f->it.duracao, t, sizeof t); dir -= TT(E(14, 0), t, dir, cy - altE(E(14, 0)) * 0.5f, X(70), c, a2, 2) + X(12); }
  snprintf(sub, sizeof sub, "%s", para ? i18n("Para depois desta música") : subT ? subT : f->it.canal);
  { TxtEstilo e = E(15.5f, 1), s = para ? cabe(13.5f, 9.5f, 0, sub, dir - px) : E(13.5f, 0);
    float ht = altE(e), hs = (fl & FL_SEMSUB) && !para ? 0.0f : altE(s) + X(2), ty = cy - (ht + hs) * 0.5f;
    TT(e, f->it.titulo, px, ty, dir - px, toca && !fo ? CA() : c, 1.0f, 0);
    if (hs > 0.0f) TT(s, sub, px, ty + ht + X(2), dir - px, c, a2, 0); }
}
static const char *tipoTxt(char t) { return t == 'a' ? i18n("Artista") : t == 'p' ? "Playlist" : t == 's' ? i18n("Single") : t == 'e' ? "EP" : t == 'd' ? i18n("Álbum") : i18n("Música"); }
static void subCartao(const LmpCartao *c, int comTipo, char *d, size_t n) {
  char a[12] = "";
  size_t k = 0;
  if (c->ano > 1000) snprintf(a, sizeof a, "%d", c->ano);
  d[0] = 0;
  if (c->quem[0]) k = (size_t)snprintf(d, n, "%s", c->quem);
  if ((comTipo || !k) && k < n) k += (size_t)snprintf(d + k, n - k, "%s%s", k ? " · " : "", tipoTxt(c->tipo));
  if (a[0] && (comTipo || !c->quem[0]) && k < n) snprintf(d + k, n - k, " · %s", a);
}
static float altCartao(float w) { return w + X(12) + altE(E(w > X(150) ? 15 : 14, 1)) + X(3) + altE(E(13.5f, 0)); }
static void cartao(int id, const LmpCartao *c, float x, float y, float w) {
  int f = emFoco(id), red = c->tipo == 'a';
  GfxRect r = { x, y, w, w };
  TxtEstilo e = E(w > X(150) ? 15 : 14, 1);
  char s[220];
  item(id, (GfxRect){ x, y, w, altCartao(w) });
  if (cel()) ponteiro_alvo_segurar(ptMenuFaixa);
  if (x > LW || x + w < 0.0f || y > LH || y + altCartao(w) < 0.0f) return;
  if (f) sombra(r, red ? 0.5f : 0.06f, X(26));
  if (c->tipo == 'F') {   // the liked songs: a picture of their own
    static const float P[2] = { 0, 1 }; static const unsigned V[2] = { 0xFF7D9CFFu, 0x7A3CF0FFu };
    gfx_degrade(r, X(12), 0, 2, P, V);
    ico("lms_heart", x + w * 0.5f, y + w * 0.5f, w * 0.34f, CW, 1.0f);
  } else foto(c->capa, r, X(red ? 0 : 10) / w, red);
  if (f) gfx_anel_fora(r, red ? 0.5f : X(10) / w, X(2.4f), X(2.8f), 1, 1, 1, 1.0f);
  if (c->tipo == 'd') {
    const char *q = seloDe(c->id);
    if (q[0]) { TxtEstilo z = E(11.5f, 1); float qw = larg(z, q) + X(14); GfxRect k = { x + X(8), y + w - X(8) - X(23), qw, X(23) }; gfx_cor(k, 0.3f, 0.03f, 0.035f, 0.045f, 0.78f); TT(z, q, k.x + X(7), k.y + (k.h - altE(z)) * 0.5f, qw, CW, 0.95f, 0); }
  }
  if (c->tipo == 'm' && tocaAgora(c->id)) { gfx_cor((GfxRect){ x + w - X(40), y + w - X(40), X(32), X(32) }, 0.5f, 0, 0, 0, 0.62f); barras(x + w - X(31), y + w - X(24), X(15), CA(), lmus_estado() == LM_TOCANDO); }
  if (c->tipo == 'F') snprintf(s, sizeof s, c->ano == 1 ? i18n("%d música") : i18n("%d músicas"), c->ano); else subCartao(c, 0, s, sizeof s);
  y += w + X(f ? 14 : 12);
  if (red) { TT(e, c->tit, x + w * 0.5f, y, w, CW, 1.0f, 1); TT(E(13.5f, 0), s, x + w * 0.5f, y + altE(e) + X(3), w, CW, 0.62f, 1); }
  else { TT(e, c->tit, x, y, w, CW, 1.0f, 0); TT(E(13.5f, 0), s, x, y + altE(e) + X(3), w, CW, 0.62f, 0); }
}
// A row that walks sideways. Its cards or its songs are remembered for OK and the menu.
static float fileira(int fil, const char *nome, const LmpCartao *c, const LmpFaixa *f, int n, float y, float w, int mais, const LmpPagina *p) {
  float x0 = mE(), g = X(retr() ? 14 : 22), y0 = y, max;
  if (n <= 0 || fil >= FILEIRAS) return 0.0f;
  fon[fil].c = c; fon[fil].f = f; fon[fil].n = n; fon[fil].nome = nome; fon[fil].p = p; fon[fil].propria = -1;
  if (nome) y += titulo(fil, nome, x0, y, LW - x0 - mD(), mais);
  max = fmaxf(0.0f, (float)n * (w + g) - g - (LW - x0 - mD()));
  if (tl.h[fil] > max) tl.h[fil] = max;
  if (tl.h[fil] < 0.0f) tl.h[fil] = 0.0f;
  for (int i = 0; i < n; i++) {
    float x = x0 + (w + g) * (float)i - tl.h[fil];
    LmpCartao q;
    if (x < -LW * 0.6f || x > LW * 1.5f) continue;
    if (f) cartaoDaFaixa(&f[i], &q);
    cartao(ID(fil, i), f ? &q : &c[i], x, y, w);
  }
  return y - y0 + altCartao(w);
}
static void vazio(const char *ic, const char *s, float y) {
  float w = fminf(X(520), LW - X(60));
  TxtEstilo e = E(16, 0);
  ico(ic, LW * 0.5f, y + X(20), X(40), CW, 0.5f);
  PC(e, s, LW * 0.5f, y + X(56), w, (Cor){ 214, 218, 226 });
}
static void esperando(float y) {   // what is on its way: a ring of dots, still with animations reduced
  for (int i = 0; i < 8; i++) {
    float a = (float)i * 0.7854f, k = animRed() ? 0.6f : 0.25f + 0.75f * fmodf(1.0f - (float)i / 8.0f + (float)(agoraT % 900u) / 900.0f, 1.0f);
    gfx_cor((GfxRect){ LW * 0.5f + cosf(a) * X(17) - X(2.5f), y + sinf(a) * X(17) - X(2.5f), X(5), X(5) }, 0.5f, 1, 1, 1, k);
  }
}
