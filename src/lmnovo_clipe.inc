// LEGACYMUSIC V3: the official video in the player.
//
// The switch Song | Video, the picture in the place of the cover, the television, and the whole
// screen. What plays and from where is lmusica.h (lmus_versao); here it is only shown. The video
// is a layer of the hardware UNDER the page: the page is told where to leave a hole (videoEm).
// Until its first picture is there, the hole shows the still of the video. A preview, a TV that
// hangs on its side and the screensaver show the cover: nothing can be cut out of a small target.

static int desc_;   // drawing the screensaver: 1 = no button, its own words
static float cvT; static char cvDe[64];   // 0 the cover ... 1 the video, while it turns over
static Uint32 clMexeu; static int clCanta;   // the whole screen: the last key or finger, and "Sing along"

static void cvPasso(float dt) {
  int v = curTem && lmus_versao() == LMK_CLIPE;
  if (strcmp(cvDe, curIt.id)) { snprintf(cvDe, sizeof cvDe, "%s", curIt.id); cvT = (float)v; }
  else if (discoPara()) cvT = (float)v;
  else { float d = fminf(dt, 0.05f) / 0.70f; cvT = anim_clamp(cvT + (v ? d : -d), 0.0f, 1.0f); }
}
static float cvSuave(void) { return cvT * cvT * (3.0f - 2.0f * cvT); }
static int cvVideo(void) { return !semAlvo && !pv_.on && cvT >= 0.5f; }   // the page is the one of the video
static const char *clipeFoto(void) {
  static char u[96];
  const char *id = lmus_clipe_id();
  if (!id[0] && lmus_versao() == LMK_CLIPE && strlen(curIt.id) == 11) id = curIt.id;
  if (!id[0]) return "";
  snprintf(u, sizeof u, "https://i.ytimg.com/vi/%s/hqdefault.jpg", id);   // lmcapa.h asks for the sharp one
  return u;
}
// The page keeps the picture alive even while a sheet covers it, so it does not load again.
static void corDaTela(const char *capa) { const char *f = cvVideo() ? clipeFoto() : ""; corPedir(f[0] ? f : capa); }   // the room takes the colours of the video

// A picture squeezed into `r` as it turns: `pr` is the proportion of the whole thing.
static void fotoVirada(const char *url, GfxRect r, float raioPx, float pr) {
  char u[700], b[640];
  const char *q = urlDe(url, b, sizeof b);
  GLuint t = q[0] ? lmcapa_tex(q, r.h, u, sizeof u) : 0;
  if (t) gfx_arte_cover(r, t, tex_aspecto(u) * (r.w / fmaxf(1.0f, r.h)) / pr, fminf(raioPx, r.w * 0.5f), 0, 1.0f);
  else gfx_cor(r, fminf(0.5f, raioPx / fmaxf(1.0f, r.h)), pal.ac[0] * 0.20f, pal.ac[1] * 0.20f, pal.ac[2] * 0.20f, 1);
}
// The video in `r`. enche = 1: it fills `r` even when that cuts its sides (an old screen is not 16:9).
static void videoEm(GfxRect r, float raioPx, int enche) {
  if (semAlvo) return;
  lmus_clipe_ver();
  if (!lmus_clipe_imagem()) { fotoVirada(clipeFoto(), r, raioPx, r.w / fmaxf(1.0f, r.h)); return; }
  { float e = laEsc();
    GfxRect j = r;
    if (enche) { float w = r.h * 16.0f / 9.0f, h = r.w * 9.0f / 16.0f; if (w > r.w) { j.w = w; j.x -= (w - r.w) * 0.5f; } else { j.h = h; j.y -= (h - r.h) * 0.5f; } }
    video_janela((int)(j.x * e + 0.5f), (int)(j.y * e + 0.5f), (int)(j.w * e + 0.5f), (int)(j.h * e + 0.5f)); }
  if (raioPx > 0.0f) gfx_furo_raio(r, raioPx / r.h); else gfx_furo(r);
}
static void vidroBola(int id, float cx, float cy, float d, const char *ic) {   // a round button over a picture
  GfxRect r = { cx - X(d) * 0.5f, cy - X(d) * 0.5f, X(d), X(d) };
  int f = emFoco(id);
  if (f) { gfx_cor(r, 0.5f, 1, 1, 1, 1); gfx_anel_fora(r, 0.5f, X(2.2f), X(2.4f), 1, 1, 1, 1); }
  else { gfx_cor(r, 0.5f, 0.045f, 0.05f, 0.07f, 0.66f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.24f); }
  ico(ic, cx, cy, X(d * 0.42f), f ? CP : CW, 1.0f);
  item(id, r);
}
// THE COVER TURNS OVER: `a` is the cover, `b` the video. The first half is the back of one, the second the other.
static void vira(GfxRect a, GfxRect b, float raioA, float raioB) {
  float t = cvSuave(), k = fmaxf(0.015f, fabsf(cosf(t * 3.1415927f))), cx = a.x + a.w * 0.5f, cy = a.y + a.h * 0.5f, w, h;
  int lado = t >= 0.5f;
  GfxRect r;
  cx += (b.x + b.w * 0.5f - cx) * t; cy += (b.y + b.h * 0.5f - cy) * t;
  w = (a.w + (b.w - a.w) * t) * k; h = a.h + (b.h - a.h) * t;
  r = (GfxRect){ cx - w * 0.5f, cy - h * 0.5f, w, h };
  if (k < 0.35f && !simples()) gfx_rect((GfxRect){ cx - X(90), cy - h * 0.66f, X(180), h * 1.32f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, pal.ac[0], pal.ac[1], pal.ac[2], (0.35f - k) * 1.5f);   // the light on its edge
  fotoVirada(lado ? clipeFoto() : estArte, r, raioA + (raioB - raioA) * t, lado ? b.w / b.h : a.w / a.h);
  gfx_cor(r, fminf(0.5f, raioB / fmaxf(1.0f, r.h)), 0, 0, 0, (1.0f - k) * 0.45f);
}
// Another style than the cover: the thing goes back into the room, and the video comes out of it.
static void someNoQuarto(GfxRect r) {
  float a = anim_clamp(cvSuave() * 2.0f, 0.0f, 1.0f);
  GfxRecorteAnt q = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  if (ambT[ambK]) gfx_logo((GfxRect){ 0, 0, LW, LH }, ambT[ambK], a); else gfx_cor(r, 0, pal.alto[0], pal.alto[1], pal.alto[2], a);
  gfx_recorte_voltar(q);
}
static float etq(int id, float x, float y, const char *ic, const char *s, Cor c, float px, int medir) {   // a small glass label; `id` 0 = only to read
  TxtEstilo e = E(px, 1);
  float w = larg(e, s) + X(px * 2.0f) + X(px * 1.25f);
  GfxRect r = { x, y, w, X(px * 2.36f) };
  int f = id && emFoco(id);
  if (medir) return w;
  if (f) { gfx_cor(r, 0.5f, 1, 1, 1, 1); gfx_anel_fora(r, 0.5f, X(2.2f), X(2.4f), 1, 1, 1, 1); c = CP; }
  else { gfx_cor(r, 0.5f, 1, 1, 1, 0.10f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.17f); }
  ico(ic, x + X(px * 1.30f), y + r.h * 0.5f, X(px * 1.12f), c, 1.0f);
  TT(e, s, x + X(px * 2.15f), y + (r.h - altE(e)) * 0.5f, w, c, 1.0f, 0);
  if (id) item(id, r);
  return w;
}
// How the words stand with what plays: 2 they move with it, 1 only to read, 0 none, -1 on their way.
static int letraJunta(void) {
  const LmLetra *l = lmletra_de(lmus_letra_id());
  int e;
  if (l && l->n) return l->sincronizada ? 2 : 1;
  if (!lmus_letra_id()[0]) return -1;
  e = lmletra_estado(lmus_letra_id());
  return e == LML_BUSCANDO || e == LML_NADA ? -1 : 0;
}
static void selosDoVideo(float x, float y, float w, float px, int soUm) {
  const char *a = i18n("Vídeo oficial"), *b = letraJunta() == 2 ? i18n("Letra no tempo deste vídeo") : i18n("Letra sem tempo");
  float wa;
  int temB = !soUm && letraJunta() > 0;
  while (px > 10.0f && etq(0, 0, 0, "aj_badge-check", a, CA(), px, 1) + (temB ? X(10) + etq(0, 0, 0, "aj_quote", b, CW, px, 1) : 0.0f) > w) px -= 0.5f;
  wa = etq(0, x, y, "aj_badge-check", a, CA(), px, 0);
  if (temB && wa + X(10) + etq(0, 0, 0, "aj_quote", b, CW, px, 1) <= w + 1.0f) etq(N_ENC, x + wa + X(10), y, "aj_quote", b, CW, px, 0);
}
static void painelVideo(GfxRect r, float raioPx, float canto_) {   // the picture, its light on the wall and the way to the whole screen
  if (!simples()) gfx_rect((GfxRect){ r.x - r.w * 0.16f, r.y - r.h * 0.26f, r.w * 1.32f, r.h * 1.52f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.12f, pal.ac[0], pal.ac[1], pal.ac[2], 0.34f);
  videoEm(r, raioPx, 0);
  gfx_vidro_aro(r, raioPx / r.h, 1.4f, 1, 1, 1, raioPx > 0.0f ? 0.16f : 0.0f);
  vidroBola(N_CHEIA, r.x + r.w - X(16 + canto_ * 0.5f), r.y + r.h - X(16 + canto_ * 0.5f), canto_, "aj_maximize-2");
}

// THE OLD TELEVISION. The picture tele.webp is the body with a hole and the glass over it: 840 x 660, the body at (70,150), 700 wide.
static void tele(float l, float t, float w) {
  float s = w / 700.0f, k = fabsf(2.0f * cvT - 1.0f);
  GfxRect sc = { l + 35.0f * s, t + 42.0f * s, 531.0f * s, 352.0f * s };
  int v = !semAlvo && cvT >= 0.5f && lmus_versao() == LMK_CLIPE;
  if (!simples()) gfx_rect((GfxRect){ l + 20 * s, t - 40 * s, w * 0.86f, w * 0.72f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.2f, pal.ac[0], pal.ac[1], pal.ac[2], 0.36f);
  if (v) videoEm(sc, 42.0f * s, 1);
  else {   // a song: its cover, like the card a station shows
    float q = sc.h * 0.84f;
    GfxRect c = { sc.x + (sc.w - q) * 0.5f, sc.y + (sc.h - q) * 0.5f, q, q };
    fotoVirada(estArte, sc, 42.0f * s, sc.w / sc.h);
    gfx_cor(sc, 42.0f * s / sc.h, pal.baixo[0] * 0.5f, pal.baixo[1] * 0.5f, pal.baixo[2] * 0.5f, 0.74f);
    capaEm(c, 10.0f * s);
  }
  if (!semAlvo && k < 1.0f) {   // the channel changes: the picture falls to a line and opens again
    gfx_cor(sc, 42.0f * s / sc.h, 0.01f, 0.012f, 0.016f, anim_clamp((1.0f - k) * 1.8f, 0.0f, 1.0f));
    { float lw = sc.w * (0.35f + 0.6f * k), lh = 3.0f * s + sc.h * 0.30f * k * k; gfx_cor((GfxRect){ sc.x + (sc.w - lw) * 0.5f, sc.y + (sc.h - lh) * 0.5f, lw, lh }, 0.4f, 1, 1, 1, 0.75f * (1.0f - k)); }
  }
  AR("tele", (GfxRect){ l - 70.0f * s, t - 150.0f * s, 840.0f * s, 660.0f * s });
  if (v) vidroBola(N_CHEIA, sc.x + sc.w - 42.0f * s, sc.y + sc.h - 40.0f * s, fmaxf(30.0f, 40.0f * s / U), "aj_maximize-2");
}

// The song itself, next to its video. "Música" already means music in the other languages.
static const char *soMusica(void) { return ajustes_idioma() == IDIOMA_PT ? "Música" : i18n("A música"); }
// --- Song | Video ------------------------------------------------------------------------------------
static int temDuas(void) { return !semAlvo && lmus_versoes(); }
static float interruptor(float x, float y, float h, float px, int al) {   // al 1: centred on x, 2: ends at x. Returns the width
  const char *s[2] = { soMusica(), i18n("Vídeo") };
  static const char *const IC[2] = { "aj_music", "aj_clapperboard" };
  static const int I[2] = { N_SW_M, N_SW_V };
  float w[2], t = cvSuave(), p = X(4), tot;
  TxtEstilo e = E(px, 1);
  GfxRect r;
  for (int i = 0; i < 2; i++) w[i] = X(h * 0.38f) + X(8) + larg(e, s[i]) + X(h * 0.84f);
  tot = w[0] + w[1] + X(2) + p * 2.0f;
  if (al < 0) return tot;
  x -= al == 1 ? tot * 0.5f : al == 2 ? tot : 0.0f;
  r = (GfxRect){ x, y, tot, X(h) };
  gfx_cor(r, 0.5f, pal.baixo[0] * 0.7f + 0.03f, pal.baixo[1] * 0.7f + 0.03f, pal.baixo[2] * 0.7f + 0.04f, 0.50f);
  gfx_cor(r, 0.5f, 1, 1, 1, 0.11f); gfx_vidro_aro(r, 0.5f, 1.5f, 1, 1, 1, 0.24f);
  gfx_cor((GfxRect){ x + p + (w[0] + X(2)) * t, y + p, w[0] + (w[1] - w[0]) * t, X(h) - p * 2.0f }, 0.5f, 1, 1, 1, 1);
  for (int i = 0; i < 2; i++) {
    GfxRect q = { x + p + (i ? w[0] + X(2) : 0.0f), y + p, w[i], X(h) - p * 2.0f };
    int f = emFoco(I[i]), on = (t >= 0.5f) == i;
    Cor c = on ? CP : CW;
    if (f) { if (!on) gfx_cor(q, 0.5f, 1, 1, 1, 0.18f); gfx_anel_fora(q, 0.5f, X(on ? 1.6f : 0.0f), X(2.8f), 1, 1, 1, 1); }
    ico(IC[i], q.x + X(h * 0.42f) + X(h * 0.19f), q.y + q.h * 0.5f, X(h * 0.38f), c, 1.0f);
    TT(e, s[i], q.x + X(h * 0.80f) + X(8), q.y + (q.h - altE(e)) * 0.5f, w[i], c, on || f ? 1.0f : 0.80f, 0);
    item(I[i], q);
  }
  return tot;
}

// --- the whole screen --------------------------------------------------------------------------------
#define CL_FICA 5000u   // the buttons go away by themselves
static int clControles(void) { return ov || !lmus_clipe_imagem() || lmus_estado() != LM_TOCANDO || (Sint32)(agoraT - clMexeu) < (Sint32)CL_FICA;   /* a key of this very frame is newer than agoraT */ }
static void ptMostra(int i, int f) { (void)i; if (f != fase) return; clMexeu = clControles() ? agoraT - CL_FICA : agoraT; }
static void cantaJunto(void) {   // "Sing along": the line in large letters, the one before and the one after
  const LmLetra *l = lmletra_de(lmus_letra_id());
  static const float P[3] = { 0, 0.42f, 1 }; static const unsigned V[3] = { 0x05060840u, 0x05060838u, 0x050608EEu };
  float m = X(retr() ? 22 : 60), w = LW - m * 2.0f, g = X(retr() ? 14 : 18), fs = retr() ? 38 : cel() ? 46 : 74, hP, hG, y, cx = LW * 0.5f;
  TxtEstilo p, e;
  int i, a, d;
  Cor c0 = cantoC;
  gfx_degrade((GfxRect){ 0, 0, LW, LH }, 0, 0, 3, P, V);
  if (!l || !l->sincronizada) return;
  i = lmletra_linha_em(l->linhas, l->n, posLetra());
  for (a = i - 1; a >= 0 && !linhaTxt(l, a)[0]; a--) { }
  for (d = i + 1; d < l->n && !linhaTxt(l, d)[0]; d++) { }
  p = E(retr() ? 19 : cel() ? 18 : 27, 1); hP = altE(p);
  e = cabeVerso(fs, w, 2, i >= 0 && linhaTxt(l, i)[0] ? linhaTxt(l, i) : "Ag");
  hG = altE(e) * 1.06f * (float)(i >= 0 && linhaTxt(l, i)[0] ? quebra(e, linhaTxt(l, i), w, 2)->n : 1);
  y = LH - X(cel() ? 44 : 64) - hP - g - hG;
  if (retr()) y = LH * 0.66f;
  if (a >= 0) TT(cabe(retr() ? 19 : cel() ? 18 : 27, 11, 1, linhaTxt(l, a), w), linhaTxt(l, a), cx, y - g - hP, w, CW, 0.5f, 1);
  if (i >= 0 && linhaTxt(l, i)[0]) { cantoC = CA(); canto(e, l, i, cx, y, w, 0.52f, 2, 1); cantoC = c0; }
  if (d < l->n) TT(cabe(retr() ? 19 : cel() ? 18 : 27, 11, 1, linhaTxt(l, d), w), linhaTxt(l, d), cx, y + hG + g, w, CW, 0.5f, 1);
  gfx_cor((GfxRect){ 0, LH - X(4), LW, X(4) }, 0, 1, 1, 1, 0.20f);
  gfx_cor((GfxRect){ 0, LH - X(4), LW * progresso(), X(4) }, 0, pal.ac[0], pal.ac[1], pal.ac[2], 1);
}
static float telaClipe(void) {
  GfxRect r = { 0, 0, LW, LH };
  char b[640], quem[200];
  const char *capa = capaDe(&curIt, b, sizeof b);
  int junto = letraJunta() == 2, canta = clCanta && junto, grande = canta && !clControles();   // the large words and the buttons never share the screen
  float m = X(retr() ? 20 : cel() ? 34 : 56), y;
  if (!curTem) return telaToca();
  snprintf(estArte, sizeof estArte, "%s", capa);
  corDaTela(capa);
  lmus_clipe_ver();
  if (lmus_clipe_imagem()) { float e = laEsc(); video_janela(0, 0, (int)(LW * e + 0.5f), (int)(LH * e + 0.5f)); gfx_furo(r); }
  else {
    float w = fminf(LW, LH * 16.0f / 9.0f), h = w * 9.0f / 16.0f;
    gfx_cor(r, 0, 0, 0, 0, 1); fotoVirada(clipeFoto(), (GfxRect){ (LW - w) * 0.5f, (LH - h) * 0.5f, w, h }, 0.0f, 16.0f / 9.0f);
  }
  ponteiro_alvo(0, 0, LW, LH, NULL, ptMostra, 0, fase);
  if (grande) cantaJunto();
  if (!clControles()) { it[nIt++] = (Item){ N_PLAY, 1, { LW * 0.5f - X(36), LH * 0.5f - X(36), X(72), X(72) } }; return LH; }
  { static const float P[4] = { 0, 0.22f, 0.62f, 1 }; static const unsigned V[4] = { 0x050608A8u, 0x05060814u, 0x05060880u, 0x050608F0u };
    gfx_degrade(r, 0, 0, 4, P, V); }
  quemAgora(quem, sizeof quem);
  { float q = X(cel() ? 40 : 54), ty = X(retr() ? 50 : cel() ? 18 : 36), dir = LW - m, sh = cel() ? 40 : 46, sw = temDuas() ? interruptor(0, 0, sh, cel() ? 13.5f : 15, -1) : 0.0f, lim;
    if (!cel()) dir = fminf(dir, ilha_limite_dir(ty, ty + q, X(16), dir));
    if (sw > 0.0f) interruptor(dir, ty + (q - X(sh)) * 0.5f, sh, cel() ? 13.5f : 15, 2);
    lim = dir - sw - m - q - X(32);
    foto(capa, (GfxRect){ m, ty, q, q }, 0.20f, 0);
    { TxtEstilo e = cabe(cel() ? 18 : 23, 13, 1, curIt.titulo, lim); float h1 = altE(e); TT(e, curIt.titulo, m + q + X(14), ty + (q - h1 - X(20)) * 0.5f, lim, CW, 1.0f, 0); TT(E(cel() ? 13 : 15, 0), quem, m + q + X(14), ty + (q - h1 - X(20)) * 0.5f + h1 + X(1), lim, CW, 0.78f, 0); } }
  if (cel()) {
    float ya = LH - X(retr() ? 60 : 36), h = letras(0, 0, LW - m * 2.0f, retr() ? 22 : 24, 3, 1, 1), bx = LW - m;
    transporte(LW * 0.5f - X(170), (LH - X(72)) * 0.5f, X(340), 0);
    if (h > 0.0f) letras(LW * 0.5f, ya - X(34) - h, LW - m * 2.0f, retr() ? 22 : 24, 3, 1, 0);
    bx -= X(18); vidroBola(N_FECHA, bx, ya, 36, "aj_x"); bx -= X(18 + 10);
    if (junto) { bx -= X(18); vidroBola(N_CANTA, bx, ya, 36, canta ? "aj_captions" : "aj_mic"); bx -= X(18 + 10); }
    linhaHoras(m, ya, bx - m - X(4));
    return LH;
  }
  y = LH - X(104) - X(34);
  { float h = letras(0, 0, LW - m * 2.0f, 38, 3, 1, 1); if (h > 0.0f) letras(LW * 0.5f, y - X(30) - h, LW - m * 2.0f, 38, 3, 1, 0); }
  barra(m, y, LW - m * 2.0f);
  { float by = LH - X(26) - X(46), a = m, d = LW - m;
    int salva = lmus_salva(curIt.id);
    transporte(LW * 0.5f - X(180), by - X(16), X(360), 1);
    if (junto) a += bt(N_CANTA, a, by, 46, canta ? i18n("Letra normal") : i18n("Cantar junto"), "aj_mic", canta ? 2 : 0, fminf(btL(46, canta ? i18n("Letra normal") : i18n("Cantar junto"), 15.5f), LW * 0.5f - X(170) - m - X(60))) + X(11);
    bt(N_CORACAO, a, by, 46, NULL, salva ? "lms_heart" : "aj_heart", salva ? 2 : 0, 0);
    d -= X(46); bt(N_FECHA, d, by, 46, NULL, "aj_x", 0, 0);
    { float fw = fminf(btL(46, i18n("Fila"), 15.5f), d - X(12) - LW * 0.5f - X(180)); d -= X(12) + fw; bt(N_FILA, d, by, 46, i18n("Fila"), "aj_list-music", 0, fw); } }
  return LH;
}
