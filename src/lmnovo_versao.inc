// LEGACYMUSIC V3: "What plays first" and "Lyrics that fit".

static const char *vsNome(int i) { return i == 0 ? soMusica() : i == 1 ? i18n("Vídeo oficial") : i18n("O que eu escolhi"); }
static const char *vsQual(void) { int q = ajustes_lm_clipe_qualidade(); return q == 1 ? "480p" : q == 2 ? "720p" : q == 3 ? "1080p" : i18n("Automática"); }
static const char *vsSair(void) { return ajustes_lm_clipe_sair() ? i18n("Manter o vídeo pronto") : i18n("Só o som"); }
static const char *const VS_IC[3] = { "aj_music", "aj_clapperboard", "aj_shuffle" };

static void vsDesenho(int i, GfxRect r) {   // what each choice shows: the cover and its words, the video, or half of each
  float raio = X(16);
  static const float PV[2] = { 0, 1 };
  const char *v = clipeFoto();
  if (i == 0) {
    float q = r.h * 0.75f, x = r.x + r.h * 0.13f, bx = x + q + X(20), bw = r.x + r.w - bx - X(18);
    const unsigned V[2] = { H4(pal.alto, 1), H4(pal.baixo, 1) };
    gfx_degrade(r, raio, 0, 2, PV, V);
    capaEm((GfxRect){ x, r.y + (r.h - q) * 0.5f, q, q }, X(11));
    for (int k = 0; k < 3; k++) gfx_cor((GfxRect){ bx, r.y + r.h * 0.33f + X(22) * (float)k, bw * (k == 0 ? 1.0f : k == 1 ? 0.75f : 0.87f), X(10) }, 0.5f, 1, 1, 1, k ? 0.36f : 1.0f);
    return;
  }
  if (i == 1) { fotoVirada(v[0] ? v : estArte, r, raio, r.w / r.h); gfx_cor((GfxRect){ r.x + r.w * 0.21f, r.y + r.h - X(25), r.w * 0.58f, X(10) }, 0.5f, 1, 1, 1, 1); return; }
  fotoVirada(v[0] ? v : estArte, r, raio, r.w / r.h);
  { enum { N = 56 };   // the edge between the two leans
    for (int k = 0; k < N; k++) {
      GfxRecorteAnt q = gfx_recorte_dentro(r.x, r.y + r.h * (float)k / N, r.w * (0.56f - 0.12f * ((float)k + 0.5f) / N), r.h / N + 1.0f);
      fotoVirada(estArte, r, raio, r.w / r.h);
      gfx_recorte_voltar(q);
      gfx_cor((GfxRect){ r.x + r.w * (0.56f - 0.12f * ((float)k + 0.5f) / N) - X(1.5f), r.y + r.h * (float)k / N, X(3), r.h / N + 0.5f }, 0, 1, 1, 1, 1);
    } }
}
static const char *vsDiz(int i, int curto) {
  if (curto) return i == 0 ? i18n("A letra encaixa melhor, gasta menos internet") : i == 1 ? i18n("Quando existe, senão a música") : i18n("A música ou o vídeo, exatamente como você abriu.");
  return i == 0 ? i18n("A versão do álbum, com a capa. A letra encaixa melhor e gasta menos internet.") : i == 1 ? i18n("O vídeo quando existe, senão a música. Gasta mais internet.") : i18n("A música ou o vídeo, exatamente como você abriu.");
}
// A small line that may take two: `y` is its middle when alone, or both keep the title company.
static float duas(const char *t, float x, float y, float lim, Cor c, int medir) {
  TxtEstilo e = E(13, 0);
  if (larg(e, t) > lim) e = E(12, 0);
  if (medir) return altP(e, t, lim, 2);
  return P(e, t, x, y, lim, c, 2);
}
static void vsLinha(int id, GfxRect r, const char *t, const char *s, const char *val, int on) {   // on < 0: a value to walk; else a switch
  int f = emFoco(id);
  Cor c = f ? CP : CW;
  float dir = r.x + r.w - X(18), cy = r.y + r.h * 0.5f, lim;
  if (f) { gfx_cor(r, ra(r, 18), 1, 1, 1, 1); } else { gfx_cor(r, ra(r, 18), 1, 1, 1, 0.055f); gfx_vidro_aro(r, ra(r, 18), 1.4f, 1, 1, 1, 0.09f); }
  if (on >= 0) { liga(dir, cy, on, f); dir -= X(62); }
  else { TxtEstilo v = cabe(15, 11, 1, val, r.w * 0.40f); ico("aj_chevron-right", dir - X(6), cy, X(16), c, 0.55f); dir -= X(24); dir -= TT(v, val, dir, cy - altE(v) * 0.5f, r.w * 0.40f, f ? CP : CA(), 1.0f, 2) + X(12); }
  lim = dir - r.x - X(20);
  { TxtEstilo a = cabe(16, 11.5f, 1, t, lim), b = cabe(13.5f, 10, 0, s, lim); int dois = larg(b, s) <= lim + 1.0f; float h = altE(a) + (dois ? X(1) + altE(b) : 0.0f), y = cy - h * 0.5f; TT(a, t, r.x + X(20), y, lim, c, 1.0f, 0); if (dois) TT(b, s, r.x + X(20), y + altE(a) + X(1), lim, c, 0.66f, 0); }
  item(id, r);
}
static void folhaPrimeiro(void) {
  int v = ajustes_lm_versao(), pe = retr();
  const char *t = i18n("O que toca primeiro"), *s1 = i18n("Um aparelho fraco começa mais baixo."), *s2 = i18n("O vídeo para, a música segue."), *s2b = i18n("A imagem volta mais depressa.");
  if (pe) {   // a sheet from below
    float pop = X(LH / U < 720.0f ? 62 : 72), g = X(9), lh = X(56), h = X(34) + altE(E(23, 1)) + X(12) + pop * 3.0f + g * 2.0f + X(14) + (lh + X(6)) * 3.0f + X(26), y = LH - h, x = X(16), w = LW - X(32);
    folhaFundo((GfxRect){ 0, y, LW, h + X(40) }, 30, 0.62f);
    gfx_cor((GfxRect){ LW * 0.5f - X(21), y + X(12), X(42), X(5) }, 0.5f, 1, 1, 1, 0.3f);
    y += X(34); TT(cabe(23, 15, 1, t, w - X(8)), t, x + X(4), y, w, CW, 1.0f, 0); y += altE(E(23, 1)) + X(12);
    for (int i = 0; i < 3; i++) {
      GfxRect r = { x, y, w, pop }, q = { x + X(14), y + (pop - X(42)) * 0.5f, X(42), X(42) };
      int on = v == i, f = emFoco(V_CARD + i);
      float lim = w - X(70 + (on ? 44 : 16));
      gfx_cor(r, ra(r, 20), 1, 1, 1, on ? 0.15f : 0.05f); gfx_vidro_aro(r, ra(r, 20), 1.4f, 1, 1, 1, on ? 0.23f : 0.08f);
      if (f) gfx_anel_fora(r, ra(r, 20), X(2), X(2.4f), 1, 1, 1, 1);
      gfx_cor(q, 0.5f, 1, 1, 1, on ? 1.0f : 0.11f); ico(VS_IC[i], q.x + q.w * 0.5f, q.y + q.h * 0.5f, X(19), on ? CP : CW, 1.0f);
      { TxtEstilo a = cabe(16, 12, 1, vsNome(i), lim); float hh = altE(a) + X(1) + duas(vsDiz(i, 1), 0, 0, lim, CW, 1), yy = y + (pop - hh) * 0.5f; TT(a, vsNome(i), x + X(70), yy, lim, CW, 1.0f, 0); duas(vsDiz(i, 1), x + X(70), yy + altE(a) + X(1), lim, (Cor){ 178, 183, 194 }, 0); }
      if (on) ico("aj_check", x + w - X(26), y + pop * 0.5f, X(20), CA(), 1.0f);
      item(V_CARD + i, r);
      y += pop + g;
    }
    y += X(5);
    if (cel()) { vsLinha(V_WIFI, (GfxRect){ x, y, w, lh }, i18n("Vídeo da música só no Wi-Fi"), i18n("Nos dados móveis toca a música."), NULL, ajustes_lm_clipe_so_wifi()); y += lh + X(6); }
    vsLinha(V_QUAL, (GfxRect){ x, y, w, lh }, i18n("Qualidade do vídeo"), s1, vsQual(), -1); y += lh + X(6);
    vsLinha(V_SAIR, (GfxRect){ x, y, w, lh }, i18n("Ao sair do player"), ajustes_lm_clipe_sair() ? s2b : s2, vsSair(), -1);
    return;
  }
  { float m = X(cel() ? 34 : 64), w = LW - m * 2.0f, y = X(cel() ? 18 : 44), g = X(20), cw = (w - g * 2.0f) / 3.0f, hT, hS, lh = X(cel() ? 54 : 66), n = cel() ? 3 : 2, hc, ph;
    TxtEstilo e = cabe(cel() ? 25 : 34, 18, 1, t, w - X(60)), es = E(16, 0), ec = E(14, 0);
    const char *sub = i18n("Vale para as três aparências, e cada perfil tem a sua escolha.");
    ambiente(); gfx_cor((GfxRect){ 0, 0, LW, LH }, 0, 0, 0, 0, 0.30f);
    ponteiro_alvo(0, 0, LW, LH, NULL, NULL, 0, 0);
    hT = altE(e); hS = cel() ? 0.0f : altE(es) + X(6);
    TT(e, t, m, y, w - X(200), CW, 1.0f, 0);
    if (hS > 0.0f) TT(cabe(16, 12, 0, sub, w), sub, m, y + hT + X(6), w, CW, 0.72f, 0);
    if (cel()) bt(I_VOLTAR, LW - m - X(40), y - X(4), 40, NULL, "aj_x", 0, 0);
    y += hT + hS + X(cel() ? 14 : 24);
    if (cel()) { lh = X(48); }
    hc = X(16) + X(14) + altE(E(19, 1)) + X(5) + altE(ec) * 1.17f * 2.0f + X(18);
    { float baixo = cel() ? lh + X(12) + X(16) : X(24) + lh * n + X(10) + X(40); ph = fminf(X(178), LH - y - hc - baixo); if (ph < X(56)) ph = 0.0f; }
    for (int i = 0; i < 3; i++) {
      GfxRect r = { m + (cw + g) * (float)i, y, cw, hc + ph };
      int on = v == i, f = emFoco(V_CARD + i);
      float ty = y + X(16) + ph + (ph > 0.0f ? X(14) : 0.0f), lim = cw - X(40) - X(30) - (on ? X(28) : 0.0f);
      gfx_cor(r, ra(r, 26), 1, 1, 1, on ? 0.15f : 0.055f); gfx_vidro_aro(r, ra(r, 26), 1.5f, 1, 1, 1, on ? 0.23f : 0.10f);
      if (f) gfx_anel_fora(r, ra(r, 26), X(2.6f), X(3.4f), 1, 1, 1, 1);
      if (ph > 0.0f) vsDesenho(i, (GfxRect){ r.x + X(16), y + X(16), cw - X(32), ph });
      { TxtEstilo a = cabe(19, 13, 1, vsNome(i), lim); ico(VS_IC[i], r.x + X(30), ty + altE(E(19, 1)) * 0.5f, X(20), CW, 1.0f); TT(a, vsNome(i), r.x + X(50), ty + (altE(E(19, 1)) - altE(a)) * 0.5f, lim, CW, 1.0f, 0); }
      if (on) ico("aj_check", r.x + cw - X(30), ty + altE(E(19, 1)) * 0.5f, X(20), CA(), 1.0f);
      { const char *d = vsDiz(i, 0); float px = 14; while (px > 10.0f && altP(E(px, 0), d, cw - X(40), 9) > altE(ec) * 1.17f * 2.0f + 1.0f) px -= 0.5f; P(E(px, 0), d, r.x + X(20), ty + altE(E(19, 1)) + X(5), cw - X(40), (Cor){ 206, 210, 218 }, 3); }
      item(V_CARD + i, r);
    }
    y += hc + ph + X(cel() ? 12 : 24);
    if (cel()) {   // a phone on its side: the three small ones in one row
      vsLinha(V_WIFI, (GfxRect){ m, y, cw, lh }, i18n("Vídeo da música só no Wi-Fi"), i18n("Nos dados móveis toca a música."), NULL, ajustes_lm_clipe_so_wifi());
      vsLinha(V_QUAL, (GfxRect){ m + cw + g, y, cw, lh }, i18n("Qualidade do vídeo"), s1, vsQual(), -1);
      vsLinha(V_SAIR, (GfxRect){ m + (cw + g) * 2.0f, y, cw, lh }, i18n("Ao sair do player"), ajustes_lm_clipe_sair() ? s2b : s2, vsSair(), -1);
    } else {
      vsLinha(V_QUAL, (GfxRect){ m, y, w, lh }, i18n("Qualidade do vídeo"), s1, vsQual(), -1); y += lh + X(10);
      vsLinha(V_SAIR, (GfxRect){ m, y, w, lh }, i18n("Ao sair do player"), ajustes_lm_clipe_sair() ? s2b : s2, vsSair(), -1);
    } }
}

// --- Lyrics that fit: the song and the video side by side -------------------------------------------------
static void encFaixa(float x, float y, float w, float h, const char *n, double seg, double tot, const LtTrecho *t, int nt, const float *c, float colN) {
  char s[24];
  float bx = x + colN, bw = (w - colN) * (float)(tot > 0.0 ? seg / tot : 1.0);
  TxtEstilo a = cabe(15, 11, 1, n, colN - X(8)), b = E(13, 0);
  tempo((long)(seg + 0.5), s, sizeof s);
  TT(a, n, x, y + (h - altE(a) - altE(b)) * 0.5f, colN - X(6), CW, 1.0f, 0);
  if (seg > 0.0) TT(b, s, x, y + (h - altE(a) - altE(b)) * 0.5f + altE(a), colN, CW, 0.66f, 0);
  if (seg <= 0.0) { gfx_cor((GfxRect){ bx, y, w - colN, h }, X(11) / h, 1, 1, 1, 0.08f); return; }
  gfx_cor((GfxRect){ bx, y, bw, h }, X(11) / h, c[0], c[1], c[2], 0.62f);
  for (int i = 0; i < nt; i++) if (!strcmp(t[i].categoria, "music_offtopic")) {   // the parts that are not the song
    float a0 = bw * (float)anim_clamp((float)(t[i].ini / seg), 0, 1), a1 = bw * (float)anim_clamp((float)(t[i].fim / seg), 0, 1);
    if (a1 - a0 < 2.0f) continue;
    gfx_cor((GfxRect){ bx + a0 - (a0 > 1.0f ? X(3) : 0.0f), y, a1 - a0 + X(a0 > 1.0f ? 6 : 3), h }, 0, pal.baixo[0] * 0.6f + 0.066f, pal.baixo[1] * 0.6f + 0.070f, pal.baixo[2] * 0.6f + 0.086f, 1);
    gfx_cor((GfxRect){ bx + a0, y, a1 - a0, h }, fminf(0.5f, X(9) / h), 1, 1, 1, 0.13f);
  }
}
static void folhaEncaixe(void) {
  static const float AZ[3] = { 0.60f, 0.68f, 0.92f };
  LmusEncaixe z;
  int pe = retr(), j = letraJunta(), dif, aj = lmus_letra_ajuste();
  const char *t = i18n("Letra que encaixa"), *info = NULL, *b1 = i18n("Tocar a música"), *b2 = i18n("Achar outra letra"), *b3 = i18n("Pronto");
  char s[160], v[32];
  float w = pe ? LW : fminf(X(800), LW - X(40)), m = X(pe ? 20 : 34), lh = X(44), h, x, y, iw, hs, colN = X(pe ? 84 : 118), hh, hb;
  TxtEstilo eT = E(27, 1), eS = E(15, 0);
  if (!lmus_encaixe(&z)) { folhaFechar(); return; }
  dif = (int)(z.clipe - z.musica + (z.clipe > z.musica ? 0.5 : -0.5));
  if (z.musica <= 0.0) snprintf(s, sizeof s, "%s", i18n("Não se sabe quanto dura a música sozinha."));
  else if (abs(dif) <= 1) snprintf(s, sizeof s, "%s", i18n("O vídeo dura o mesmo que a música."));
  else snprintf(s, sizeof s, dif > 0 ? abs(dif) == 1 ? i18n("O vídeo tem %d segundo a mais que a música.") : i18n("O vídeo tem %d segundos a mais que a música.") : i18n("O vídeo tem %d segundos a menos que a música."), abs(dif));
  if (z.casa && z.fora > 1.0) info = i18n("As partes sem música não têm letra"); else if (j == 1) info = i18n("Esta letra não casa com o vídeo: fica parada, só para ler"); else if (!z.casa && j == 2) info = i18n("A letra tem a duração deste vídeo");
  hh = LH / U < 560.0f ? 0.6f : 1.0f;
  iw = w - m * 2.0f;
  { int emUma = btL(46, b1, 14.5f) + btL(46, b2, 14.5f) + btL(46, b3, 14.5f) + X(24) <= iw; hb = emUma ? X(46) : X(46) * 3.0f + X(20); }
  hs = altP(eS, s, iw - X(pe ? 0 : 130), 2);
  h = X(30) * hh + altE(eT) + X(5) + hs + (pe ? X(44) : 0.0f) + X(24) * hh + lh * 2.0f + X(12) + (info ? X(12) + altP(E(13, 0), info, iw - X(24), 2) : 0.0f) + X(24) * hh + X(18) * hh + X(48) + X(26) * hh + hb + X(32) * hh;
  x = (LW - w) * 0.5f; y = pe ? LH - h : (LH - h) * 0.42f; if (y < X(8) && !pe) y = X(8);
  folhaFundo((GfxRect){ x, y, w, h + (pe ? X(40) : 0.0f) }, 32, 0.62f);
  x += m; y += X(30) * hh;
  TT(cabe(27, 17, 1, t, iw - X(pe ? 0 : 130)), t, x, y, iw - X(pe ? 0 : 130), CW, 1.0f, 0);
  { const char *q = j == 2 ? i18n("No tempo") : j == 1 ? i18n("Letra sem tempo") : j == 0 ? i18n("Sem letra") : i18n("Buscando letra…"); Cor c = j == 2 ? (Cor){ 141, 240, 180 } : (Cor){ 255, 206, 138 }; const char *ic = j == 2 ? "aj_check" : "aj_info";
    float qw = etq(0, 0, 0, ic, q, c, 13.5f, 1);
    if (pe) etq(0, x, y + altE(eT) + X(5) + hs + X(10), ic, q, c, 13.5f, 0); else etq(0, x + iw - qw, y + X(6), ic, q, c, 13.5f, 0); }
  y += altE(eT) + X(5); P(eS, s, x, y, iw - X(pe ? 0 : 130), (Cor){ 196, 201, 211 }, 2); y += hs + (pe ? X(44) : 0.0f) + X(24) * hh;
  { double tot = z.clipe > z.musica ? z.clipe : z.musica;
    encFaixa(x, y, iw, lh, soMusica(), z.musica, tot, NULL, 0, AZ, colN); y += lh + X(12);
    encFaixa(x, y, iw, lh, i18n("Vídeo"), z.clipe, tot, z.t, z.n, pal.ac, colN); y += lh; }
  if (info) { y += X(12); ico("aj_info", x + X(8), y + altE(E(13, 0)) * 0.5f, X(15), CW, 0.7f); y += P(E(13, 0), info, x + X(24), y, iw - X(24), (Cor){ 180, 186, 197 }, 2); }
  y += X(24) * hh; gfx_cor((GfxRect){ x, y, iw, 1.5f }, 0, 1, 1, 1, 0.11f); y += X(18) * hh;
  { float d = 48, bx = x + iw - X(d), lim;
    int pode = j == 2;
    snprintf(v, sizeof v, aj ? "%+.1f s" : "%.1f s", (double)aj / 1000.0);
    if (pode) { bt(E_MAIS, bx, y, d, NULL, "aj_plus", 0, 0); bx -= X(pe ? 74 : 92); TT(E(pe ? 19 : 23, 1), v, bx + X(pe ? 37 : 46), y + (X(d) - altE(E(pe ? 19 : 23, 1))) * 0.5f, X(90), CW, 1.0f, 1); bx -= X(d); bt(E_MENOS, bx, y, d, NULL, "aj_minus", 0, 0); }
    lim = (pode ? bx - X(14) : x + iw) - x;
    { const char *a = i18n("Mover a letra"), *b = pode ? i18n("Lembrado só para este vídeo") : i18n("Só uma letra com tempos se move"); TxtEstilo ea = cabe(16.5f, 11, 1, a, lim), eb = E(14, 0); int dl = larg(eb, b) > lim; float q = altE(ea) + X(2) + (dl ? duas(b, 0, 0, lim, CW, 1) : altE(eb)); TT(ea, a, x, y + (X(d) - q) * 0.5f, lim, CW, 1.0f, 0); if (dl) duas(b, x, y + (X(d) - q) * 0.5f + altE(ea) + X(2), lim, (Cor){ 178, 183, 194 }, 0); else TT(eb, b, x, y + (X(d) - q) * 0.5f + altE(ea) + X(2), lim, CW, 0.66f, 0); }
    y += X(d) + X(26) * hh; }
  { static const int I[3] = { E_MUSICA, E_OUTRA, E_PRONTO }; static const char *const IC[3] = { "aj_music", "aj_search", "aj_check" }; const char *B_[3] = { b1, b2, b3 };
    int emUma = hb < X(50);
    float bx = x;
    for (int i = 0; i < 3; i++) { if (emUma) bx += bt(I[i], bx, y, 46, B_[i], IC[i], 0, btL(46, B_[i], 14.5f)) + X(12); else { bt(I[i], x, y, 46, B_[i], IC[i], 0, iw); y += X(56); } } }
}
static int vsAtivar(int id) {   // 1 = it was one of these
  if (id >= V_CARD && id < V_CARD + 3) { if (ajustes_lm_versao() != id - V_CARD) { ajustes_lm_definir_versao(id - V_CARD); lmus_versao_mudou(); } return 1; }
  switch (id) {
    case V_QUAL: ajustes_lm_definir_clipe_qualidade((ajustes_lm_clipe_qualidade() + 1) % 4); lmus_versao_mudou(); return 1;
    case V_SAIR: ajustes_lm_definir_clipe_sair(!ajustes_lm_clipe_sair()); return 1;
    case V_WIFI: ajustes_lm_definir_clipe_so_wifi(!ajustes_lm_clipe_so_wifi()); lmus_versao_mudou(); return 1;
    case E_MENOS: case E_MAIS: lmus_letra_ajustar(lmus_letra_ajuste() + (id == E_MAIS ? 100 : -100)); return 1;
    case E_MUSICA: folhaFechar(); lmus_versao_trocar(LMK_MUSICA); return 1;
    case E_OUTRA: lmletra_outra(lmus_letra_id()); return 1;
    case E_PRONTO: folhaFechar(); return 1;
    default: return 0;
  }
}
