// LEGACYMUSIC V3: Home, Explore, Library, My server, Search, the page of an artist, album
// or playlist, and the grid behind "See all". Everything is drawn at y - tl.rol; what stays
// in place while the list walks is marked with fixar().

static void fixar(int de) { for (int i = de; i < nIt; i++) it[i].off = 1; }
static float dockH(void) { return X(62); }
static LtItem curIt; static int curTem;
static float peH(void) {   // what the dock and the mini player cover at the foot of a phone
  if (!retr()) return X(28);   // a phone on its side has the pill on top, like the TV
  return X(12) + dockH() + (curTem ? X(66) : 0.0f) + X(18);
}

// The charts (lmnovo_charts.inc).
static const LmcLista *chLista(int f, const char *p, int *est);
static const char *chMeu(void);
static float chFileira(float y);
static float chCartoes(float y);
static float chPilula(int id, float x, float y, float lim, const char *s, float px, int centro);
static void chLugarTxt(const LmcOnde *o, char *d, size_t n);

// --- navigation -----------------------------------------------------------------------------
static void circulo(int id, float cx, float cy, float d, const char *ic, int tipo);
static int abaDe(int t) { return t == T_INICIO ? 0 : t == T_EXPLORA ? 1 : t == T_CHARTS ? 2 : t == T_BIBLIO ? 3 : t == T_SERV ? 4 : -1; }
static const int ABA_ID[6] = { I_ABA, I_ABA + 1, I_ABA_CH, I_ABA + 2, I_ABA + 3, I_ABA_RD };   // the tabs of a TV
static float servConectar(float y, float x0, float w0);
static float topoTV(void) {   // the glass pill of the TV and the song on the right; returns where the page begins
  const char *n[6] = { i18n("Início"), i18n("Explorar"), i18n("Paradas"), i18n("Biblioteca"), i18n("Meu servidor"), i18n("Rádio") };
  int nA = p27_tem(P27_RADIO) ? 6 : 5;   // the radio is a page of its own (p27_radio.inc)
  float x = mE(), y = X(30) - tl.rol, h = X(48), px = 14.5f, w, dir = LW - mD();
  TxtEstilo e = E(px, 1);
  float lw[6], s;
  if (cel()) { circulo(I_AJ, dir - X(21), y + h * 0.5f, 42, "aj_settings", 0); dir -= X(54); }
  else dir = fminf(dir, ilha_limite_dir(X(30), X(78), X(20), LW - mD()));
  for (;;) {   // long languages: smaller letters before anything is cut
    s = X(56);
    for (int i = 0; i < nA; i++) { lw[i] = larg(e, n[i]) + X(px > 13.0f ? 36 : 26); s += lw[i]; }
    if (px <= 11.0f || s < (dir - x) * (curTem ? 0.72f : 0.98f)) break;
    px -= 1.0f; e = E(px, 1);
  }
  w = s;
  vidro((GfxRect){ x, y, w, h }, 24, 0);
  { int f = emFoco(I_BUSCA), at = tl.t == T_BUSCA;
    GfxRect r = { x + X(4), y + X(4), X(48), X(40) };
    if (f || at) gfx_cor(r, 0.5f, 1, 1, 1, f ? 1.0f : 0.92f);
    if (f) gfx_anel_fora(r, 0.5f, X(2), X(2.2f), 1, 1, 1, 1);
    ico("aj_search", r.x + r.w * 0.5f, r.y + r.h * 0.5f, X(18), f || at ? CP : CW, 1.0f);
    item(I_BUSCA, r); }
  x += X(54);
  for (int i = 0; i < nA; i++) {
    int at = abaDe(tl.t) == i, f = emFoco(ABA_ID[i]);
    GfxRect r = { x, y + X(4), lw[i], X(40) };
    if (at || f) gfx_cor(r, 0.5f, 1, 1, 1, f ? 1.0f : 0.92f);
    if (f) gfx_anel_fora(r, 0.5f, X(2), X(2.2f), 1, 1, 1, 1);
    TT(e, n[i], x + lw[i] * 0.5f, r.y + (r.h - altE(e)) * 0.5f, lw[i] - X(10), at || f ? CP : CW, 1.0f, 1);
    item(ABA_ID[i], r);
    x += lw[i];
  }
  if (curTem && dir - x > X(110)) {
    TxtEstilo t = E(13, 1);
    float mw = fminf(dir - x - X(14), fminf(X(300), larg(t, curIt.titulo) + X(92)));
    GfxRect r = { dir - mw, y, mw, h };
    char b[640];
    int f = emFoco(I_MINI);
    vidro(r, 24, 1);
    if (f) gfx_anel_fora(r, 0.5f, X(2.2f), X(2.6f), 1, 1, 1, 1);
    foto(capaDe(&curIt, b, sizeof b), (GfxRect){ r.x + X(6), r.y + X(6), X(36), X(36) }, 0, 1);
    if (!f) lmilha_tempo(r, r.h * 0.5f, X(2.4f), progresso(), pal.ac[0], pal.ac[1], pal.ac[2], 1.0f);
    barras(r.x + X(52), r.y + h * 0.5f, X(14), CA(), lmus_estado() == LM_TOCANDO);
    TT(t, curIt.titulo, r.x + X(74), r.y + (h - altE(t)) * 0.5f, r.w - X(90), CW, 1.0f, 0);
    item(I_MINI, r);
  }
  return X(30 + 48 + 26);
}
static float progresso(void) { double d = lmus_dur(), p = lmus_pos(); return d > 0.5 ? anim_clamp((float)(p / d), 0.0f, 1.0f) : 0.0f; }
static void doca(void) {   // the foot of a phone: the song that plays and the tabs
  static const char *IC4[5] = { "aj_house", "aj_compass", "aj_library", "aj_search", "aj_radio" };
  const char *n[5] = { i18n("Início"), i18n("Explorar"), i18n("Biblioteca"), i18n("Buscar"), i18n("Rádio") };
  static const int ids[5] = { I_ABA, I_ABA + 1, I_ABA + 2, I_BUSCA, I_ABA_RD };
  const int nA = p27_tem(P27_RADIO) ? 5 : 4;
  float w = fminf(LW - X(24), X(520)), x = (LW - w) * 0.5f, y = LH - X(12) - dockH();
  int de = nIt, at = tl.t == T_BUSCA ? 3 : tl.t == T_SERV || tl.t == T_BIBLIO ? 2 : tl.t == T_EXPLORA || tl.t == T_CHARTS ? 1 : tl.t == T_INICIO ? 0 : -1;
  static const float P[2] = { 0, 1 }; const unsigned V[2] = { H4(pal.baixo, 0), H4(pal.baixo, 0.92f) };
  gfx_degrade((GfxRect){ 0, LH - peH() - X(30), LW, peH() + X(30) }, 0, 0, 2, P, V);
  cy1 = LH;
  ponteiro_alvo(0, y - (curTem ? X(66) : 0.0f), LW, LH, NULL, NULL, 0, 0);
  vidro((GfxRect){ x, y, w, dockH() }, 31, 1);
  for (int i = 0; i < nA; i++) {
    float cw = (w - X(16)) / (float)nA, cx = x + X(8) + cw * ((float)i + 0.5f), px = 11.0f;
    Cor c = i == at ? CA() : CW;
    while (px > 8.0f && larg(E(px, 1), n[i]) > cw - X(4)) px -= 1.0f;
    ico(IC4[i], cx, y + X(22), X(21), c, i == at ? 1.0f : 0.72f);
    TT(E(px, 1), n[i], cx, y + X(37), cw - X(2), c, i == at ? 1.0f : 0.72f, 1);
    item(ids[i], (GfxRect){ cx - cw * 0.5f, y, cw, dockH() });
  }
  if (curTem) {
    GfxRect r = { x, y - X(66), w, X(58) };
    char b[640];
    vidro(r, 18, 1);
    foto(capaDe(&curIt, b, sizeof b), (GfxRect){ r.x + X(8), r.y + X(8), X(42), X(42) }, 0.2f, 0);
    TT(E(14.5f, 1), curIt.titulo, r.x + X(62), r.y + X(10), r.w - X(160), CW, 1.0f, 0);
    TT(E(12.5f, 0), curIt.canal, r.x + X(62), r.y + X(31), r.w - X(160), CW, 0.66f, 0);
    lmilha_tempo(r, X(18), X(2.4f), progresso(), pal.ac[0], pal.ac[1], pal.ac[2], 1.0f);
    item(I_MINI, (GfxRect){ r.x, r.y, r.w - X(96), r.h });
    ico(lmus_estado() == LM_PAUSADO ? "aj_play" : "aj_pause", r.x + r.w - X(70), r.y + r.h * 0.5f, X(24), CW, 1.0f);
    item(N_PLAY, (GfxRect){ r.x + r.w - X(92), r.y, X(44), r.h });
    ico("lms_forward", r.x + r.w - X(28), r.y + r.h * 0.5f, X(24), CW, 1.0f);
    item(N_PROX, (GfxRect){ r.x + r.w - X(48), r.y, X(44), r.h });
  }
  fixar(de);
}
static void circulo(int id, float cx, float cy, float d, const char *ic, int tipo) {   // a round button
  GfxRect r = { cx - X(d) * 0.5f, cy - X(d) * 0.5f, X(d), X(d) };
  int f = emFoco(id), claro = tipo == 1 || f;
  if (claro) gfx_cor(r, 0.5f, 1, 1, 1, 1);
  else { gfx_cor(r, 0.5f, pal.baixo[0] + 0.12f, pal.baixo[1] + 0.12f, pal.baixo[2] + 0.12f, 0.62f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.18f); }
  if (f) gfx_anel_fora(r, 0.5f, X(2.2f), X(2.4f), 1, 1, 1, 1);
  ico(ic, cx, cy, X(d * 0.44f), claro ? CP : tipo == 2 ? CA() : CW, 1.0f);
  item(id, r);
}
static int pilVer;   // the chosen one comes into view
static const char *const *pilIc;   // an icon for each, when set
static float pilL(const char *s, int i) { return btL(40, s, 14.5f) - X(pilIc && pilIc[i] ? 0 : 20); }
static float pilulas(const char *const *s, int n, int sel, float x, float y, float lim, int idBase) {   // filters; a phone walks them sideways
  float g = X(10), px = x - (retr() ? tl.h[FILEIRAS - 1] : 0.0f), tot = 0.0f, ini = y;
  for (int i = 0; i < n; i++) {
    float w = pilL(s[i], i);
    if (retr() && pilVer && i == sel) { float *h = &tl.h[FILEIRAS - 1]; if (tot + w > lim + *h - X(30)) *h = tot + w - lim + X(30); if (tot < *h) *h = fmaxf(0.0f, tot - X(30)); px = x - *h; }
    tot += w + g;
  }
  pilVer = 0;
  if (retr()) { float m = fmaxf(0.0f, tot - g - lim); if (tl.h[FILEIRAS - 1] > m) tl.h[FILEIRAS - 1] = m; }
  for (int i = 0; i < n; i++) {
    float w = pilL(s[i], i);
    if (!retr() && px > x && px + w > x + lim) { px = x; y += X(50); }
    bt(idBase + i, px, y, 40, s[i], pilIc ? pilIc[i] : NULL, i == sel, w);
    px += w + g;
  }
  return y - ini + X(40);
}
static int grid(const LmpCartao *c, int n, float y, int largo) {   // cards in columns; the liked songs take two. Returns the rows
  float x0 = mE(), w = LW - x0 - mD(), g = X(retr() ? 14 : 22), cw, ch;
  int col = retr() ? (int)fmaxf(2.0f, w / X(140)) : (int)fmaxf(3.0f, (w + g) / X(198)), k = 0, lin = 0;
  cw = (w - g * (float)(col - 1)) / (float)col;
  ch = altCartao(cw) + X(retr() ? 20 : 26);
  naGrade = n; grade = c;
  if (largo && n && c[0].tipo == 'F') {
    float lw = retr() ? w : cw * 2.0f + g, h = retr() ? X(132) : cw;
    GfxRect r = { x0, y, lw, h };
    static const float P[2] = { 0, 1 }; static const unsigned V[2] = { 0xFF7D9CFFu, 0x7A3CF0FFu };
    char t[60];
    int f = emFoco(I_GRADE);
    if (y < LH && y + h > 0.0f) {
      gfx_degrade(r, X(14), 1, 2, P, V);
      if (f) gfx_anel_fora(r, ra(r, 14), X(2.4f), X(2.8f), 1, 1, 1, 1);
      ico("lms_heart", x0 + X(34), y + X(36), X(28), CW, 1.0f);
      snprintf(t, sizeof t, c[0].ano == 1 ? i18n("%d música") : i18n("%d músicas"), c[0].ano);
      TT(cabe(22, 13, 1, c[0].tit, lw - X(110)), c[0].tit, x0 + X(20), y + h - X(68), lw - X(110), CW, 1.0f, 0);
      TT(E(14, 0), t, x0 + X(20), y + h - X(36), lw - X(110), CW, 0.86f, 0);
      gfx_cor((GfxRect){ x0 + lw - X(70), y + h - X(70), X(52), X(52) }, 0.5f, 1, 1, 1, 1);
      ico("aj_play", x0 + lw - X(43), y + h - X(44), X(22), CP, 1.0f);
    }
    item(I_GRADE, r);
    k = 1;
    if (retr()) { y += h + X(20); }
  }
  for (int i = k; i < n; i++) {
    int p = retr() ? i - k : i + k;   // on a wide screen the tile took one more place
    float x = x0 + (cw + g) * (float)(p % col), yy;
    lin = p / col;
    yy = y + ch * (float)lin;
    if (yy > LH * 2.2f || yy + ch < -LH) { if (yy > LH * 2.2f) { lin = (n - 1 + (retr() ? -k : k)) / col; break; } continue; }
    cartao(I_GRADE + i, &c[i], x, yy, cw);
  }
  rolMax = y + ch * (float)(lin + 1) + tl.rol;   // the caller adds the foot
  return lin + 1;
}
static float cartW(void) { return retr() ? X(145) : X(176); }

// --- Home -------------------------------------------------------------------------------------
static LmpCartao her; static int herFaixa;   // the picture on top; herFaixa: it is a song, not a page
static float telaInicio(void) {
  int nR, i0 = nIt;
  const LmpCartao *rc = lmcol_recentes(&nR);
  float y, x = mE(), hh = retr() ? fminf(LW * 0.98f, X(430)) : fminf(X(470), LH * 0.92f);
  char s[260];
  const LmcLista *numero1 = NULL;
  memset(&her, 0, sizeof her); herFaixa = 0;
  { const LmcLista *ch = chLista(0, chMeu(), NULL);   // the number 1 of the country
    if (ch && ch->n) { cartaoDaFaixa(&ch->fx[0], &her); snprintf(her.id, sizeof her.id, "chart"); herFaixa = 4; numero1 = ch; } }
  if (herFaixa == 4) { }
  else if (nR) her = rc[0];
  else if (lRec.n) { cartaoDaFaixa(&lRec.v[0], &her); herFaixa = 1; }
  else if (lPV.n) { cartaoDaFaixa(&lPV.v[0], &her); herFaixa = 2; }
  else if (lAlta.n) { cartaoDaFaixa(&lAlta.v[0], &her); herFaixa = 3; }
  corPedir(her.capa);
  fundo(hh);
  if (her.capa[0]) sangra(her.capa, retr() ? LW : fminf(X(720), LW * 0.62f), hh);
  (void)i0;
  if (!retr()) { y = topoTV(); }
  else {
    time_t t = time(NULL); struct tm *l = localtime(&t);
    int h = l ? l->tm_hour : 12;
    y = X(46) - tl.rol;
    { static const float P[2] = { 0, 1 }; static const unsigned V[2] = { 0x00000099u, 0x00000000u };
      if (her.capa[0]) gfx_degrade((GfxRect){ 0, -tl.rol, LW, X(150) }, 0, 0, 2, P, V); }
    TT(E(24, 1), h < 5 || h >= 18 ? i18n("Boa noite") : h < 12 ? i18n("Bom dia") : i18n("Boa tarde"), x, y, LW - x * 2.0f - X(50), CW, 1.0f, 0);
    circulo(I_AJ, LW - mD() - X(20), y + X(15), 40, "aj_settings", 0);
  }
  if (!her.id[0]) {
    y = LH * 0.36f;
    if (!legacytube_disponivel()) vazio("aj_music", i18n("Catálogo online disponível no Android; use Biblioteca ou Meu servidor."), y);
    else if (legacytube_estado_slot(LT_SLOT_KMUSICA) == LT_ERRO) { vazio("aj_music", i18n("Sem conexão"), y); }
    else esperando(y + X(40));
    return LH;
  }
  { float w = retr() ? LW - x * 2.0f : fminf(X(640), LW - x - X(420)), by;
    const char *kc = herFaixa >= 2 ? i18n("Para você") : i18n("Continuar ouvindo");
    TxtEstilo k = E(14.5f, 1), sb = E(retr() ? 15 : 18, 0), t = cabe(retr() ? 32 : 56, retr() ? 22 : 30, 1, her.tit, w);
    float lh_ = numero1 ? X(33) : altE(k);   // the gold label is taller than the plain line
    if (numero1) snprintf(s, sizeof s, "%s", her.quem); else subCartao(&her, 1, s, sizeof s);
    y = (retr() ? hh - X(64) - altE(t) - altE(sb) - lh_ : X(numero1 ? 122 : 148)) - tl.rol;
    if (numero1) { LmcOnde o = { numero1->fonte, 1, 0, 0, "" }; char q[160]; snprintf(o.pais, sizeof o.pais, "%s", numero1->pais); chLugarTxt(&o, q, sizeof q); chPilula(0, x, y, w, q, 14.5f, 0); }
    else TT(k, kc, x, y, w, CA(), 1.0f, 0);
    y += lh_ + X(numero1 ? 10 : 5);
    TT(t, her.tit, x, y, w, CW, 1.0f, 0); y += altE(t) + X(4);
    TT(sb, s, x, y, w, CW, 0.74f, 0); y += altE(sb) + X(18);
    by = y;
    { float bx = x + bt(I_TOCAR, x, by, 50, i18n("Tocar"), "aj_play", 1, 0) + X(14);
      if (numero1) bt(C_ABRE, bx, by, 50, i18n("Abrir a parada"), "aj_trending-up", 0, fminf(btL(50, i18n("Abrir a parada"), 15.5f), LW - mD() - bx));
      else if (!herFaixa) bx += bt(I_ALEA, bx, by, 50, i18n("Aleatório"), "aj_shuffle", 0, 0) + X(14);
      else bx += bt(I_RADIO, bx, by, 50, i18n("Rádio"), "aj_radio", 0, 0) + X(14);
      if (!herFaixa) bt(I_CORACAO, bx, by, 50, NULL, lmcol_salvo(her.id) ? "lms_heart" : "aj_heart", lmcol_salvo(her.id) ? 2 : 0, 0); }
    y = by + X(50) + X(retr() ? 28 : 42); }
  if (!retr() && y < X(398) - tl.rol) y = X(398) - tl.rol;
  { float cw = cartW(), g = X(retr() ? 26 : 34), a;
    a = numero1 ? chFileira(y) : 0.0f; if (a > 0.0f) y += a + g;
    a = fileira(0, i18n("Voltar a ouvir"), rc, NULL, nR, y, cw, 0, NULL); if (a > 0.0f) y += a + g;
    a = fileira(1, i18n("Feito para você"), NULL, lPV.v, lPV.n, y, cw, 0, NULL); if (a > 0.0f) y += a + g;
    a = fileira(2, i18n("Tocadas recentemente"), NULL, lRec.v, lRec.n, y, cw, 0, NULL); if (a > 0.0f) y += a + g;
    a = fileira(3, i18n("Músicas em alta"), NULL, lAlta.v, lAlta.n, y, cw, 0, NULL); if (a > 0.0f) y += a + g;
    if (!lPV.n) { PC(E(14, 0), i18n("Salve músicas, siga artistas ou comece um rádio para montar esta fileira."), LW * 0.5f, y, fminf(X(560), LW - X(50)), (Cor){ 205, 210, 220 }); y += X(60); } }
  return y + tl.rol;
}

// --- Explore ----------------------------------------------------------------------------------
static const char *const HUMQ[8] = { "chill lo-fi", "focus study", "workout energy", "party dance hits", "acoustic indie", "late night jazz", "lo-fi beats", "classical piano" };
static const char *humorNome(int i) {
  switch (i) { case 0: return i18n("Calmo"); case 1: return i18n("Foco"); case 2: return i18n("Treino"); case 3: return i18n("Festa");
    case 4: return i18n("Acústico"); case 5: return "Jazz"; case 6: return "Lo-Fi"; default: return i18n("Clássicos"); }
}
static float humores(float y) {
  static const char *const MI[8] = { "aj_leaf", "aj_target", "aj_flame", "aj_party-popper", "aj_music-2", "aj_audio-lines", "aj_moon", "aj_music" };
  static const unsigned MC[8][2] = { { 0x35B7A6FFu, 0x15585BFFu }, { 0x4A93EEFFu, 0x1F3F8CFFu }, { 0xFF7A66FFu, 0x9C2536FFu }, { 0xE067D8FFu, 0x6A2AA0FFu },
    { 0xF2A950FFu, 0x8E4A1CFFu }, { 0x6E7BE8FFu, 0x2E3178FFu }, { 0x9A74E6FFu, 0x452A86FFu }, { 0xB9A66EFFu, 0x5E4C26FFu } };
  static const float P[2] = { 0, 1 };
  float x0 = mE(), w = LW - x0 - mD(), g = X(retr() ? 12 : 18), h = X(retr() ? 82 : 104), cw;
  int col = retr() ? 2 : 4;
  cw = (w - g * (float)(col - 1)) / (float)col;
  for (int i = 0; i < 8; i++) {
    GfxRect r = { x0 + (cw + g) * (float)(i % col), y + (h + g) * (float)(i / col), cw, h };
    TxtEstilo e = cabe(retr() ? 17 : 21, 12, 1, humorNome(i), cw - X(36));
    int f = emFoco(I_HUMOR + i);
    item(I_HUMOR + i, r);
    if (r.y > LH || r.y + h < 0.0f) continue;
    gfx_degrade(r, X(16), 1, 2, P, MC[i]);
    ico(MI[i], r.x + cw - X(34), r.y + h - X(32), X(44), CW, 0.34f);
    TT(e, humorNome(i), r.x + X(18), r.y + X(14), cw - X(36), CW, 1.0f, 0);
    if (f) gfx_anel_fora(r, ra(r, 16), X(2.4f), X(2.8f), 1, 1, 1, 1);
  }
  return (h + g) * (float)(8 / col);
}
static void cabTab(const char *t, float *y) {   // the head of a tab: the pill on a TV, the name on a phone
  if (!retr()) { *y = topoTV() - tl.rol; return; }
  *y = X(46) - tl.rol;
  TT(cabe(26, 15, 1, t, LW - mE() * 2.0f - X(20)), t, mE(), *y, LW - mE() * 2.0f - X(20), CW, 1.0f, 0);
  *y += X(50);
}
static float telaExplora(void) {
  const LmpPagina *nv;
  float y, a, g = X(34);
  corPedir(curTem ? curIt.capa : NULL);
  fundo(LH * 0.3f);
  cabTab(i18n("Explorar"), &y);
  y += titulo(9, i18n("Paradas"), mE(), y, LW - mE() - mD(), 1);
  y += chCartoes(y) + g;
  if (legacytube_disponivel()) lmp_pedir("novos");
  nv = lmp_pagina("novos");
  if (nv) { a = fileira(0, i18n("Novos álbuns"), nv->ct[LMP_ALBUNS], NULL, nv->nCt[LMP_ALBUNS], y, cartW(), nv->nCt[LMP_ALBUNS] > 6, nv); if (a > 0.0f) y += a + g; }
  y += titulo(FILEIRAS - 1, i18n("Humores e gêneros"), mE(), y, LW - mE() - mD(), 0);
  y += humores(y) + g - X(12);
  a = fileira(1, i18n("Músicas em alta"), NULL, lAlta.v, lAlta.n, y, cartW(), 0, NULL); if (a > 0.0f) y += a + g;
  if (!legacytube_disponivel()) { vazio("aj_music", i18n("Catálogo online disponível no Android; use Biblioteca ou Meu servidor."), y); y += X(130); }
  else if (!nv && !lAlta.n && lmp_estado("novos") != LT_ERRO) { esperando(y + X(40)); y += X(90); }
  return y + tl.rol;
}

// --- Library and My server --------------------------------------------------------------------
static float acoesLib(float y, const int *id, const char *const *s, const char *const *ic, int n) {   // small buttons in a line, broken when they do not fit
  float x = mE();
  for (int i = 0; i < n; i++) {
    float w = fminf(btL(40, s[i], 14.5f), LW - mE() - mD());
    if (x > mE() && x + w > LW - mD()) { x = mE(); y += X(50); }
    bt(id[i], x, y, 40, s[i], ic[i], 0, w);
    x += w + X(10);
  }
  return y + X(40);
}
static float servConectar(float y, float x0, float w0) {
    float w = fminf(X(560), w0), x = retr() ? x0 : x0 + (w0 - w) * 0.5f, h, t;
    TxtEstilo e = E(16, 0), k = E(24, 1);
    const char *d = i18n("Navidrome, Jellyfin com Subsonic ou outro servidor Subsonic: suas músicas, com álbuns e artistas.");
    y += X(40);
    t = altP(e, d, w - X(56), 4);
    h = X(28) + X(44) + X(16) + altE(k) + X(10) + t + X(24) + X(50) + X(28);
    painel((GfxRect){ x, y, w, h }, 22);
    ico("aj_server", x + X(50), y + X(50), X(38), CA(), 1.0f);
    y += X(28) + X(44) + X(16);
    TT(cabe(24, 15, 1, i18n("Conectar ao meu servidor"), w - X(56)), i18n("Conectar ao meu servidor"), x + X(28), y, w - X(56), CW, 1.0f, 0); y += altE(k) + X(10);
    P(e, d, x + X(28), y, w - X(56), (Cor){ 214, 218, 226 }, 4); y += t + X(24);
    bt(B_SERV, x + X(28), y, 50, i18n("Conectar"), "aj_plus", 1, 0);
    return y + X(110);
}
static float bibNada(float y, int est) {   // why there is nothing here
  int serv = bFonte == FT_SERV, meu = bFonte == FT_USB || bFonte == FT_DISP;
  static LmsServidorCfg c;
  lmstudio_lib_servidor_obter(&c);
  if ((serv && est == LT_CARREGANDO) || (meu && lmstudio_lib_estado_local() == LT_CARREGANDO)) { esperando(y + X(60)); return y + X(120); }
  vazio(serv ? "aj_server" : meu ? "aj_folder-open" : "aj_library",
        serv ? c.erro[0] ? c.erro : est == LT_ERRO ? i18n("Sem resposta") : i18n("Nenhuma faixa encontrada nesta fonte.")
        : !meu ? i18n("Nada por aqui ainda") : lmstudio_lib_permissao_audio() ? i18n("Nenhuma faixa encontrada nesta fonte.") : i18n("Permita acesso ao áudio local para ver suas músicas FLAC/MP3."), y + X(50));
  return y + X(220);
}
#define AC(i, t, c) (id[n] = i, s[n] = t, ic[n] = c, n++)
static void milhar(int v, char *d, size_t n) { if (v >= 1000) snprintf(d, n, "%d,%03d", v / 1000, v % 1000); else snprintf(d, n, "%d", v); }
static const char *fonteNome(int i) {
  switch (i) { case FT_USB: return i18n("Pendrive USB"); case FT_DISP: return i18n("Este aparelho"); case FT_SERV: return i18n("Meu servidor"); case FT_YT: return "YouTube Music"; case FT_N: return i18n("Fontes"); default: return i18n("Tudo"); }
}
static int fonteConta(int i) {
  int u = 0, d = 0, v = 0, nS = 0;
  int t = lmstudio_lib_contagens(NULL, &u, &d, &v);
  if (i == FT_N) return lmaddon_n();
  if (i == FT_YT || i == FT_TODAS) (void)lmcol_salvos(&nS);
  if (i == FT_YT) { const LmpPagina *p = locPagina("F:"); return (p ? p->nFx : 0) + nS; }
  (void)nS;
  return i == FT_USB ? u : i == FT_DISP ? d : i == FT_SERV ? v : t;
}
static void fontes(float x, float y, float w, float h, int col, int serv) {   // where the music is: a column on a TV, tiles on a phone
  static const char *const IC6[6] = { "aj_library", "aj_usb", "aj_smartphone", "aj_server", "aj_music", "aj_puzzle" };
  float g = X(9), cw = (w - g * (float)(col - 1)) / (float)col;
  for (int i = 0; i <= FT_N; i++) {
    GfxRect r = { x + (cw + g) * (float)(i % col), y + (col > 1 ? (h + g) * (float)(i / col) : h * (float)i + (i == FT_N ? X(18) : 0.0f)), cw, h - (col > 1 ? 0.0f : X(4)) };
    int f = emFoco(B_FONTE + i), on = i == bFonte && i != FT_N;
    Cor c = f ? CP : CW;
    char n[20];
    TxtEstilo e, k = E(13.5f, 0);
    float kw, lim, k_ = ra(r, 16), cy = r.y + r.h * 0.5f;
    milhar(fonteConta(i), n, sizeof n);
    if (i == FT_N && col == 1) gfx_cor((GfxRect){ x + X(14), r.y - X(11), w - X(28), 1.5f }, 0, 1, 1, 1, 0.14f);
    if (f) { gfx_cor(r, k_, 1, 1, 1, 1); gfx_anel_fora(r, k_, X(2.2f), X(2.6f), 1, 1, 1, 1); }
    else if (on) { gfx_cor(r, k_, 1, 1, 1, 0.24f); gfx_vidro_aro(r, k_, 1.4f, 1, 1, 1, 0.24f); }
    else if (col > 1) { gfx_cor(r, k_, 1, 1, 1, 0.09f); gfx_vidro_aro(r, k_, 1.4f, 1, 1, 1, 0.12f); }
    ico(IC6[i], r.x + X(col > 1 ? 22 : 24), cy, X(19), c, 1.0f);
    kw = larg(k, n);
    TT(k, n, r.x + r.w - X(14), cy - altE(k) * 0.5f, kw + 2.0f, c, 0.62f, 2);
    lim = r.w - X(col > 1 ? 42 : 48) - X(14) - kw - X(8);
    if (i == FT_SERV && serv) { gfx_cor((GfxRect){ r.x + r.w - X(14) - kw - X(16), cy - X(3.5f), X(7), X(7) }, 0.5f, 0.36f, 0.90f, 0.62f, 1); lim -= X(16); }
    e = cabe(14.5f, 10.5f, 1, fonteNome(i), lim);
    TT(e, fonteNome(i), r.x + X(col > 1 ? 40 : 46), cy - altE(e) * 0.5f, lim, c, 1.0f, 0);
    item(B_FONTE + i, r);
  }
}
static int bibAcoes(int *id, const char **s, const char **ic, const char *url) {   // what can be done with this source
  int n = 0, meu = bFonte != FT_SERV && bFonte != FT_YT;
  if (bFonte == FT_TODAS || bFonte == FT_YT || tl.filtro == BF_LISTAS) AC(B_NOVA, i18n("Nova playlist"), "aj_plus");
  if (meu && !lmstudio_lib_permissao_audio()) AC(B_PERM, i18n("Permitir áudio"), "aj_music");
  if (meu) AC(B_USB, i18n("Adicionar pasta do USB"), "aj_folder");
  if (meu) AC(B_VARRE, i18n("Escanear novamente"), "aj_refresh-cw");
  if (bFonte == FT_YT || bFonte == FT_TODAS) AC(B_CONTA, i18n("Conta do YouTube"), "aj_user-round");
  if (bFonte == FT_SERV && url[0]) AC(B_VARRE, i18n("Atualizar"), "aj_refresh-cw");
  if ((bFonte == FT_SERV || bFonte == FT_TODAS) && url[0]) { AC(B_SERV, i18n("Editar servidor"), "aj_pencil"); if (bFonte == FT_SERV) AC(B_SAIR, i18n("Desconectar"), "aj_unplug"); }
  return n;
}
static void pastaCartao(int id, const BPasta *p, GfxRect r) {
  int f = emFoco(id);
  float k = ra(r, 16), h = r.h - X(26), w = h * 1.2f, x = r.x + X(14), y = r.y + X(13);
  static const float P[2] = { 0, 1 }; static const unsigned V[2] = { 0x9CC8FFFFu, 0x5B93EAFFu };
  char t[40];
  item(id, r);
  if (r.y > LH || r.y + r.h < 0.0f) return;
  gfx_cor(r, k, 1, 1, 1, f ? 0.26f : 0.11f); gfx_vidro_aro(r, k, 1.4f, 1, 1, 1, f ? 0.4f : 0.15f);
  if (f) gfx_anel_fora(r, k, X(2.2f), X(2.6f), 1, 1, 1, 1);
  gfx_cor((GfxRect){ x, y, w * 0.46f, h * 0.4f }, 0.22f, 0.29f, 0.50f, 0.86f, 1);
  gfx_degrade((GfxRect){ x, y + h * 0.14f, w, h * 0.86f }, X(6), 0, 2, P, V);
  foto(p->capa, (GfxRect){ x + w - h * 0.62f, y + h * 0.40f, h * 0.52f, h * 0.52f }, 0.14f, 0);
  x += w + X(14);
  { TxtEstilo e = E(15.5f, 1), s = E(13.5f, 0); float y0 = r.y + (r.h - altE(e) - altE(s) - X(2)) * 0.5f, lim = r.x + r.w - X(12) - x;
    snprintf(t, sizeof t, p->n == 1 ? i18n("%d música") : i18n("%d músicas"), p->n);
    TT(e, p->nome, x, y0, lim, CW, 1.0f, 0); TT(s, t, x, y0 + altE(e) + X(2), lim, CW, 0.62f, 0); }
}
static float bibMusicasDes(float y, float x, float w) {   // the songs: only what is near the screen is there
  float h = X(retr() ? 60 : 62);
  if ((float)nBFx * h + y < LH * 2.5f && nBFx < totBFx) bibMusicas(200);
  for (int r = 0; r * 1000 < nBFx && r < 20; r++) { fon[r].c = NULL; fon[r].f = bFx + r * 1000; fon[r].n = nBFx - r * 1000 > 1000 ? 1000 : nBFx - r * 1000; fon[r].nome = i18n("Biblioteca"); fon[r].p = NULL; fon[r].propria = -1; }
  for (int i = 0; i < nBFx && i < 20000; i++) { float yy = y + h * (float)i; if (yy < -h * 4.0f || yy > LH + h * 4.0f) continue; linha(ID(i / 1000, i % 1000), &bFx[i], x, yy, w, retr() ? 60 : 62, -1, FL_CAPA, NULL); }
  return h * (float)nBFx;
}
static float lista(int fil, const char *nome, const LmpFaixa *f, int n, int max, float x, float y, float w, int colunas, int fl, int mais, const LmpPagina *p);
static float telaBiblio(void) {
  int semPasta = bFonte == FT_SERV || bFonte == FT_YT, nF = semPasta ? BF_N - 1 : BF_N, sel = semPasta && tl.filtro == BF_LISTAS ? 3 : tl.filtro;   // folders are of files
  const char *f[BF_N] = { i18n("Álbuns"), i18n("Artistas"), i18n("Músicas"), semPasta ? i18n("Playlists") : i18n("Pastas"), i18n("Playlists") };
  static LmsServidorCfg c;
  float y, x0 = mE(), H1 = LH / U, x, w, topo;
  int lado = !retr() && !cel() && H1 >= 560.0f, est = lmstudio_lib_estado_servidor(), semServ, i0;
  int id[8], n; const char *s[8], *ic[8];
  lmstudio_lib_servidor_obter(&c);
  semServ = bFonte == FT_SERV && !c.url[0];
  bibMontar(bFonte, tl.filtro);
  if (!bEscolhi) {   // the first time: a page that has something
    bEscolhi = 1;
    if (!nBib && tl.filtro == BF_ALBUNS) { tl.filtro = BF_LISTAS; bibMontar(bFonte, tl.filtro); }
  }
  corPedir(curTem ? curIt.capa : nBib > 1 ? bib[1].capa : NULL);
  fundo(LH * 0.3f);
  cabTab(i18n("Biblioteca"), &y);
  topo = y; x = x0; w = LW - x0 - mD();
  n = bibAcoes(id, s, ic, c.url);
  if (lado) {   // a TV: the column stays while the page walks
    float cw = X(282), lh = X(38), yy = fmaxf(y, X(24)), ch = LH - yy - X(30), falta = X(24) + X(50) * 6.0f + X(18) + lh * (float)n + X(14);
    GfxRect r = { x0, yy, cw, ch };
    i0 = nIt;
    if (falta > ch) lh = fmaxf(X(30), lh - (falta - ch) / fmaxf(1.0f, (float)n));
    vidro(r, 24, 0);
    fontes(x0 + X(12), yy + X(12), cw - X(24), X(50), 1, est == LT_PRONTO && c.url[0]);
    for (int i = 0; i < n; i++) {
      GfxRect b = { x0 + X(12), yy + ch - X(12) - lh * (float)(n - i), cw - X(24), lh - X(3) };
      int fo = emFoco(id[i]);
      TxtEstilo e = cabe(13.5f, 10, 0, s[i], b.w - X(50));
      if (fo) { gfx_cor(b, 0.5f, 1, 1, 1, 1); gfx_anel_fora(b, 0.5f, X(2), X(2.2f), 1, 1, 1, 1); }
      ico(ic[i], b.x + X(22), b.y + b.h * 0.5f, X(16), fo ? CP : CW, fo ? 1.0f : 0.8f);
      TT(e, s[i], b.x + X(40), b.y + (b.h - altE(e)) * 0.5f, b.w - X(50), fo ? CP : CW, fo ? 1.0f : 0.84f, 0);
      item(id[i], b);
    }
    fixar(i0);
    x = x0 + cw + X(28); w = LW - x - mD();
  } else {
    int col = retr() ? 2 : 3;
    float h = X(retr() ? 52 : 48);
    if (!retr()) circulo(B_MENU, x0 + w - X(24), y + h * 0.5f, 44, "aj_ellipsis", 0);
    fontes(x0, y, retr() ? w : w - X(58), h, col, est == LT_PRONTO && c.url[0]);
    y += (h + X(9)) * (float)(6 / col) + X(9);
  }
  if (!lado && n) { if (retr()) circulo(B_MENU, LW - mD() - X(20), topo - X(50) + X(15), 40, "aj_ellipsis", 0); }
  bibX = x;
  if (!semServ) {
    float dir = x + w, tw, pw;
    const char *so = i18n("Só Hi-Res"), *or = ordemAZ ? "A-Z" : i18n("Recentes");
    pw = btL(40, so, 14.5f) - X(4); tw = btL(40, or, 14.5f) - X(4);
    if (!retr() && w - pw - tw - X(20) > X(470)) {
      float yb = y;
      if (bFonte != FT_YT) { bt(B_HI, dir - pw - tw - X(10), yb, 40, so, "aj_gem", bHi ? 1 : 0, pw); }
      bt(B_ORDEM, dir - tw, yb, 40, or, "aj_arrow-up-down", 0, tw);
      y += pilulas(f, nF, sel, x, y, w - pw - tw - X(26), I_FILTRO) + X(24);
    } else {
      y += pilulas(f, nF, sel, x, y, w, I_FILTRO) + X(12);
      { float bx = x; if (bFonte != FT_YT) bx += bt(B_HI, bx, y, 40, so, "aj_gem", bHi ? 1 : 0, pw) + X(10); bt(B_ORDEM, bx, y, 40, or, "aj_arrow-up-down", 0, tw); }
      y += X(40) + X(14);
    }
  }
  if (!lado) y += X(6);
  if (semServ) { y = servConectar(y, x, w); }
  else if (tl.filtro == BF_LISTAS || tl.filtro == BF_ALBUNS || tl.filtro == BF_ARTISTAS) {
    if (nBib) { grid(bib, nBib, y, tl.filtro == BF_LISTAS); bibX = 0.0f; return rolMax; }
    y = bibNada(y, est);
  } else if (bFonte == FT_YT) {   // of YouTube there are the liked songs, and no folders
    const LmpPagina *p = tl.filtro == BF_MUSICAS ? locPagina("F:") : NULL;
    if (p && p->nFx) y += lista(0, NULL, p->fx, p->nFx, p->nFx, x, y, w, 1, FL_CAPA, 0, p); else y = bibNada(y, est);
  } else {
    if (tl.filtro == BF_PASTAS) {
      if (bPasta[0]) {   // where we are; a step back is one folder up
        TxtEstilo e = E(14.5f, 0), eb = E(14.5f, 1);
        const char *u = strrchr(bPasta, '/');
        int fo = emFoco(B_SUBIR);
        GfxRect r = { x, y, X(40), X(40) };
        float tx = x + X(52);
        if (fo) { gfx_cor(r, 0.5f, 1, 1, 1, 1); gfx_anel_fora(r, 0.5f, X(2), X(2.2f), 1, 1, 1, 1); } else { gfx_cor(r, 0.5f, 1, 1, 1, 0.115f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.17f); }
        ico("aj_arrow-left", r.x + r.w * 0.5f, r.y + r.h * 0.5f, X(18), fo ? CP : CW, 1.0f); item(B_SUBIR, r);
        tx += TT(e, fonteNome(bFonte), tx, y + (X(40) - altE(e)) * 0.5f, w * 0.4f, CW, 0.66f, 0) + X(8);
        ico("aj_chevron-right", tx + X(7), y + X(20), X(14), CW, 0.5f); tx += X(22);
        TT(eb, u ? u + 1 : bPasta, tx, y + (X(40) - altE(eb)) * 0.5f, x + w - tx, CW, 1.0f, 0);
        y += X(40) + X(16);
      }
      if (nBPst) {
        int col = retr() ? 1 : (int)fmaxf(2.0f, w / X(290));
        float g = X(retr() ? 10 : 14), cw = (w - g * (float)(col - 1)) / (float)col, h = X(76);
        for (int i = 0; i < nBPst; i++) { GfxRect r = { x + (cw + g) * (float)(i % col), y + (h + g) * (float)(i / col), cw, h }; if (r.y > -h * 3.0f && r.y < LH + h * 3.0f) pastaCartao(ID(FILEIRAS - 2, i), &bPst[i], r); }
        y += (h + g) * (float)((nBPst + col - 1) / col) + X(14);
      }
      if (nBPst && totBFx) y += titulo(FILEIRAS - 1, i18n("Músicas desta pasta"), x, y, w, 0) - X(4);
    }
    if (totBFx) y += bibMusicasDes(y, x, w); else if (tl.filtro == BF_MUSICAS || !nBPst) y = bibNada(y, est);
  }
  bibX = 0.0f;
  return y + tl.rol;
}
static float telaServ(void) {
  static LmsServidorCfg c;
  float y;
  int id[4], n = 0; const char *s[4], *ic[4];
  int est = lmstudio_lib_estado_servidor();
  lmstudio_lib_servidor_obter(&c);
  if (c.url[0]) { bHi = 0; bibMontar(FT_SERV, tl.filtro ? BF_ARTISTAS : BF_ALBUNS); }
  corPedir(curTem ? curIt.capa : c.url[0] && nBib ? bib[0].capa : NULL);
  fundo(LH * 0.3f);
  cabTab(i18n("Meu servidor"), &y);
  if (!c.url[0]) {
    return servConectar(y, mE(), LW - mE() - mD()) + tl.rol;
  }
  { const char *f[2] = { i18n("Álbuns"), i18n("Artistas") };
    y += pilulas(f, 2, tl.filtro, mE(), y, LW - mE() - mD(), I_FILTRO) + X(14); }
  AC(B_ORDEM, ordemAZ ? "A-Z" : i18n("Recentes"), "aj_sliders-horizontal");
  AC(B_VARRE, i18n("Atualizar"), "aj_refresh-cw");
  AC(B_SERV, i18n("Editar servidor"), "aj_pencil");
  AC(B_SAIR, i18n("Desconectar"), "aj_log-out");
  y = acoesLib(y, id, s, ic, n) + X(24);
#undef AC
  if (nBib) { grid(bib, nBib, y, 0); return rolMax; }
  if (est == LT_CARREGANDO) { esperando(y + X(60)); return LH; }
  vazio("aj_server", c.erro[0] ? c.erro : est == LT_ERRO ? i18n("Sem resposta") : i18n("Nenhuma faixa encontrada nesta fonte."), y + X(50));
  return y + X(220) + tl.rol;
}

// --- Search -------------------------------------------------------------------------------------
static LmpFaixa lLoc[6]; static int nLoc; static char locDe[160]; static unsigned locGer;
static char bChave[4][180]; static LmpCartao melhor; static int melhorTem; static char melhorDe[160];
static int contem(const char *a, const char *b) {   // without case, letters as they are
  size_t n = strlen(b);
  for (; *a; a++) if (!strncasecmp(a, b, n)) return 1;
  return !n;
}
static void buscaLocal(void) {
  if (!strcmp(locDe, busca) && locGer == lmstudio_lib_geracao()) return;
  snprintf(locDe, sizeof locDe, "%s", busca); locGer = lmstudio_lib_geracao(); nLoc = 0;
  libLer();
  for (int i = 0; busca[0] && i < nLib && nLoc < 6; i++) if (contem(lib[i].titulo, busca) || contem(lib[i].artista, busca) || contem(lib[i].album, busca)) daLib(&lib[i], &lLoc[nLoc++]);
}
static float lista(int fil, const char *nome, const LmpFaixa *f, int n, int max, float x, float y, float w, int colunas, int fl, int mais, const LmpPagina *p) {
  float y0 = y, g = X(24), cw = (w - g * (float)(colunas - 1)) / (float)colunas, h = retr() ? 60 : 62;
  int m = n < max ? n : max;
  if (!m) return 0.0f;
  fon[fil].c = NULL; fon[fil].f = f; fon[fil].n = n; fon[fil].nome = nome; fon[fil].p = p; fon[fil].propria = -1;
  if (nome) y += titulo(fil, nome, x, y, w, mais) - X(4);
  for (int i = 0; i < m; i++) linha(ID(fil, i), &f[i], x + (cw + g) * (float)(i % colunas), y + X(h) * (float)(i / colunas), cw, h, (fl & 16) ? i : -1, fl & 15, NULL);
  return y - y0 + X(h) * (float)((m + colunas - 1) / colunas);
}
static float campoBusca(float y) {
  int f = emFoco(I_CAMPO);
  float x = mE(), w = retr() ? LW - x - mD() : X(560);
  GfxRect r = { x, y, w, X(54) };
  TxtEstilo e = busca[0] ? E(17, 1) : cabe(17, 12, 1, i18n("Música, artista ou álbum"), w - X(112));
  vidro(r, 27, 0);
  if (f) gfx_anel_fora(r, 0.5f, X(2.2f), X(2.6f), 1, 1, 1, 1);
  ico("aj_search", x + X(30), y + X(27), X(20), CW, 0.86f);
  TT(e, busca[0] ? busca : i18n("Música, artista ou álbum"), x + X(54), y + (X(54) - altE(e)) * 0.5f, w - X(112), CW, busca[0] ? 1.0f : 0.6f, 0);
  item(I_CAMPO, (GfxRect){ x, y, busca[0] ? w - X(58) : w, r.h });
  if (busca[0]) {
    int l = emFoco(I_LIMPA);
    if (l) gfx_cor((GfxRect){ x + w - X(49), y + X(7), X(40), X(40) }, 0.5f, 1, 1, 1, 1);
    ico("aj_x", x + w - X(29), y + X(27), X(19), l ? CP : CW, l ? 1.0f : 0.8f);
    item(I_LIMPA, (GfxRect){ x + w - X(49), y + X(7), X(40), X(40) });
  }
  return r.h;
}
static float melhorCartao(float x, float y, float w) {   // the best match
  const LmpCartao *m = &melhor;
  int f = emFoco(I_TUDO + 19), red = m->tipo == 'a';
  float h = retr() ? X(104) : X(282);
  GfxRect r = { x, y, w, h };
  char s[220];
  painel(r, 20);
  if (f) gfx_anel_fora(r, ra(r, 20), X(2.4f), X(2.8f), 1, 1, 1, 1);
  subCartao(m, 1, s, sizeof s);
  if (retr()) {
    foto(m->capa, (GfxRect){ x + X(14), y + X(14), X(76), X(76) }, 0.12f, red);
    TT(E(19, 1), m->tit, x + X(106), y + X(28), w - X(180), CW, 1.0f, 0);
    TT(E(14, 0), s, x + X(106), y + X(56), w - X(180), CW, 0.7f, 0);
  } else {
    foto(m->capa, (GfxRect){ x + X(24), y + X(24), X(120), X(120) }, 0.1f, red);
    TT(E(27, 1), m->tit, x + X(24), y + X(162), w - X(48), CW, 1.0f, 0);
    TT(E(15, 0), s, x + X(24), y + h - X(48), w - X(110), CW, 0.72f, 0);
  }
  item(I_TUDO + 19, r);
  circulo(I_TOCAR, x + w - X(44), y + (retr() ? h * 0.5f : h - X(44)), 50, "aj_play", 1);
  return h;
}
static const LmpPagina *buscaPag(int k) {   // 0 songs, 1 albums, 2 artists, 3 playlists
  static const char L[4] = { 's', 'd', 'a', 'p' };
  snprintf(bChave[k], sizeof bChave[k], "?%c:%s", L[k], busca);
  if (!legacytube_disponivel()) return NULL;
  lmp_pedir(bChave[k]);
  return lmp_pagina(bChave[k]);
}
static void acharMelhor(const LmpPagina *a, const LmpPagina *s, const LmpPagina *d) {
  static const LmpPagina *va, *vs, *vd;
  if (va == a && vs == s && vd == d && !strcmp(melhorDe, busca)) return;
  va = a; vs = s; vd = d; snprintf(melhorDe, sizeof melhorDe, "%s", busca);
  melhorTem = 0;
  if (a && a->nCt[0] && (contem(a->ct[0][0].tit, busca) || contem(busca, a->ct[0][0].tit))) { melhor = a->ct[0][0]; melhorTem = 1; }
  else if (d && d->nCt[0] && !strcasecmp(d->ct[0][0].tit, busca)) { melhor = d->ct[0][0]; melhorTem = 1; }
  else if (s && s->nFx) { cartaoDaFaixa(&s->fx[0], &melhor); melhorTem = 1; }
}
static float telaBusca(void) {
  const char *f[5] = { i18n("Tudo"), i18n("Músicas"), i18n("Álbuns"), i18n("Artistas"), i18n("Playlists") };
  const LmpPagina *p[4] = { 0 };
  float x = mE(), w = LW - x - mD(), y, g = X(retr() ? 24 : 32), a;
  int sel = tl.filtro, algum = 0;
  corPedir(melhorTem && busca[0] ? melhor.capa : curTem ? curIt.capa : NULL);
  fundo(LH * 0.3f);
  if (retr()) y = X(46) - tl.rol; else y = topoTV() - tl.rol;
  y += campoBusca(y) + X(16);
  if (!busca[0]) {
    melhorTem = 0; melhorDe[0] = 0;
    y += X(14) + titulo(FILEIRAS - 1, i18n("Humores e gêneros"), x, y + X(14), w, 0);
    y += humores(y) + g;
    a = fileira(0, i18n("Tocadas recentemente"), NULL, lRec.v, lRec.n, y, cartW(), 0, NULL);
    return y + a + X(20) + tl.rol;
  }
  y += pilulas(f, 5, sel, x, y, w, I_FILTRO) + X(24);
  if (sel >= 2) {
    const LmpPagina *q = buscaPag(sel - 1);
    if (q && q->nCt[0]) { grid(q->ct[0], q->nCt[0], y, 0); return rolMax; }
    if (!q && lmp_estado(bChave[sel - 1]) != LT_ERRO && legacytube_disponivel()) esperando(y + X(60)); else vazio("aj_search", i18n("Nenhum resultado encontrado."), y + X(40));
    return y + X(200) + tl.rol;
  }
  for (int i = 0; i < (sel ? 1 : 4); i++) p[i] = buscaPag(i);
  buscaLocal();
  if (sel == 1) {
    a = p[0] ? lista(0, NULL, p[0]->fx, p[0]->nFx, LMP_FX, x, y, w, retr() ? 1 : 2, FL_CAPA, 0, NULL) : 0.0f;
    if (a > 0.0f) return y + a + X(20) + tl.rol;
    if (legacytube_disponivel() && lmp_estado(bChave[0]) != LT_ERRO && !p[0]) esperando(y + X(60)); else vazio("aj_search", i18n("Nenhum resultado encontrado."), y + X(40));
    return y + X(200) + tl.rol;
  }
  acharMelhor(p[2], p[0], p[1]);
  if (melhorTem) {
    float bw = retr() ? w : fminf(X(392), w * 0.38f), bh = melhorCartao(x, y, bw), lh = 0.0f;
    algum = 1;
    if (retr()) { y += bh + g; if (p[0]) { a = lista(0, i18n("Músicas"), p[0]->fx, p[0]->nFx, 4, x, y, w, 1, FL_CAPA, p[0]->nFx > 4, NULL); y += a + g; } }
    else { if (p[0]) lh = lista(0, i18n("Músicas"), p[0]->fx, p[0]->nFx, 4, x + bw + X(30), y, w - bw - X(30), 1, FL_CAPA, p[0]->nFx > 4, NULL); y += fmaxf(bh, lh) + g; }
  } else if (p[0]) { a = lista(0, i18n("Músicas"), p[0]->fx, p[0]->nFx, 4, x, y, w, retr() ? 1 : 2, FL_CAPA, p[0]->nFx > 4, NULL); if (a > 0.0f) { y += a + g; algum = 1; } }
  a = lista(1, i18n("Sua biblioteca"), lLoc, nLoc, 6, x, y, w, retr() ? 1 : 2, FL_CAPA, 0, NULL); if (a > 0.0f) { y += a + g; algum = 1; }
  if (lmaddon_buscando() && !lAdn.n) { TT(E(15, 0), i18n("Perguntando aos seus addons…"), x, y, w, CW, 0.7f, 0); y += X(44); }
  if (lAdn.n) { a = lista(2, i18n("Addons de música"), lAdn.v, lAdn.n, 12, x, y, w, retr() ? 1 : 2, FL_CAPA, 0, NULL); y += a + g; algum = 1; }
  { static const char *const N[3] = { "Álbuns", "Artistas", "Playlists" };
    for (int k = 1; k < 4; k++) if (p[k]) { a = fileira(2 + k, i18n(N[k - 1]), p[k]->ct[0], NULL, p[k]->nCt[0], y, cartW(), p[k]->nCt[0] > 5, NULL); if (a > 0.0f) { y += a + g; algum = 1; } } }
  if (!algum) {
    int vem = lmaddon_buscando();
    for (int k = 0; k < 4 && legacytube_disponivel(); k++) vem |= !p[k] && lmp_estado(bChave[k]) != LT_ERRO;
    if (vem) esperando(y + X(60)); else vazio("aj_search", i18n("Nenhum resultado encontrado."), y + X(40));
    y += X(180);
  }
  return y + tl.rol;
}

// --- the page of an artist, an album or a playlist ----------------------------------------------
static void faixaTopo(const LmpPagina *p, float passou) {   // the name stays on top when the page walked
  float a = anim_clamp(passou / X(60), 0.0f, 1.0f), h = X(retr() ? 96 : 84);
  static const float P[3] = { 0, 0.72f, 1 };
  const unsigned V[3] = { H4(pal.alto, a), H4(pal.alto, a), H4(pal.alto, 0) };
  if (a <= 0.02f) return;
  gfx_degrade((GfxRect){ 0, 0, LW, h }, 0, 0, 3, P, V);
  { float x = mE() + (cel() ? X(52) : 0.0f), cy = retr() ? X(56) : X(40), d = X(34);
    if (!retr()) { foto(p->foto, (GfxRect){ x, cy - d * 0.5f, d, d }, 0.14f, p->tipo == 'a'); x += d + X(12); }
    if (a > 0.6f) TT(E(18, 1), p->nome, x, cy - altE(E(18, 1)) * 0.5f, LW - x - mD() - X(cel() ? 60 : 340), CW, 1.0f, 0); }
}
static void voltarCel(float dir) {   // back and "..." of a phone page, always there
  int de = nIt;
  float y = retr() ? X(56) : X(40);
  if (!cel()) return;
  circulo(I_VOLTAR, mE() + X(18), y, 38, "aj_chevron-left", 0);
  if (dir > 0.0f) circulo(N_MAIS, LW - mD() - X(18), y, 38, "aj_ellipsis", 0);
  if (!retr() && curTem && (tl.t == T_PAG || tl.t == T_GRADE)) {   // no dock here: the song that plays is its cover
    GfxRect r = { LW - mD() - X(dir > 0.0f ? 87 : 37), y - X(19), X(38), X(38) };
    char b[640];
    foto(capaDe(&curIt, b, sizeof b), r, 0, 1);
    lmilha_tempo((GfxRect){ r.x - X(3), r.y - X(3), r.w + X(6), r.h + X(6) }, r.h * 0.5f + X(3), X(2.2f), progresso(), pal.ac[0], pal.ac[1], pal.ac[2], 1.0f);
    gfx_cor(r, 0.5f, 0, 0, 0, 0.45f); barras(r.x + X(12), y, X(15), CA(), lmus_estado() == LM_TOCANDO);
    item(I_MINI, r);
  }
  fixar(de);
}
static void seguirItem(const LmpPagina *p, LtItem *o) {
  memset(o, 0, sizeof *o);
  if (p->nFx) snprintf(o->id, sizeof o->id, "%s", p->fx[0].it.id);
  snprintf(o->titulo, sizeof o->titulo, "%s", p->nome); snprintf(o->canal, sizeof o->canal, "%.99s", p->nome);
  if (!strncmp(p->id, "UC", 2)) snprintf(o->canalUrl, sizeof o->canalUrl, "https://www.youtube.com/channel/%.40s", p->id);
  snprintf(o->avatar, sizeof o->avatar, "%.299s", p->foto);
}
static float artista(const LmpPagina *p) {
  float x = mE(), w = LW - x - mD(), hh = retr() ? fminf(LW * 1.02f, X(440)) : fminf(X(470), LH * 0.92f), y, tw = retr() ? w : fminf(X(640), LW - x - X(400)), a, g = X(retr() ? 26 : 34);
  TxtEstilo t = cabe(retr() ? 38 : 76, retr() ? 24 : 34, 1, p->nome, tw), sb = E(retr() ? 14 : 16, 0);
  char s[160] = "";
  int loc_ = ehLocal(p->id);
  LtItem si;
  corPedir(p->foto);
  fundo(hh);
  if (p->foto[0]) sangra(p->foto, retr() ? LW : fminf(X(720), LW * 0.62f), hh);
  y = (retr() ? hh - X(76) - altE(t) - altE(sb) : X(112)) - tl.rol;
  if (!retr()) { TT(E(14.5f, 1), i18n("Artista"), x, y - altE(E(14.5f, 1)) - X(6), tw, CA(), 1.0f, 0); }
  TT(t, p->nome, x, y, tw, CW, 1.0f, 0); y += altE(t) + X(4);
  if (p->ouvintes[0]) snprintf(s, sizeof s, i18n("%s ouvintes por mês"), p->ouvintes);
  else if (loc_) snprintf(s, sizeof s, p->nFx == 1 ? i18n("%d música") : i18n("%d músicas"), p->nFx);
  TT(sb, s, x, y, tw, CW, 0.74f, 0); y += altE(sb) + X(18);
  { float bx = x, bh = 50;
    const char *tR = i18n("Rádio"), *tS;
    int seg = 0;
    seguirItem(p, &si); seg = lmpv_segue(&si);
    tS = seg ? i18n("Seguindo") : i18n("Seguir");
    bx += bt(I_TOCAR, bx, y, bh, i18n("Tocar"), "aj_play", 1, 0) + X(12);
    if (!loc_ && p->nFx) bx += bt(I_RADIO, bx, y, bh, tR, "aj_radio", 0, 0) + X(12);
    if (!loc_) { int curto = bx + btL(bh, tS, 15.5f) + X(62) > LW - mD(); bx += bt(I_SEGUIR, bx, y, bh, curto ? NULL : tS, seg ? "aj_check" : "aj_user-plus", seg ? 2 : 0, 0) + X(12); }
    if (bx + X(50) <= LW - mD() + 1.0f) bt(I_ALEA, bx, y, bh, NULL, "aj_shuffle", 0, 0); }
  y += X(50) + X(retr() ? 28 : 40);
  a = lista(0, loc_ ? i18n("Músicas") : i18n("Músicas populares"), p->fx, p->nFx, loc_ ? LMP_FX : retr() ? 5 : 6, x, y, w, retr() ? 1 : 2, FL_CAPA | 16, p->maisFx[0] != 0, p);
  for (int i = 0; i < nIt; i++) if (it[i].id == I_TUDO) it[i].off = 0;
  if (a > 0.0f) y += a + g;
  { static const char *const N[3] = { "Álbuns", "Singles e EPs", "Você também pode gostar" };
    for (int k = 0; k < 3; k++) { a = fileira(1 + k, i18n(N[k]), p->ct[k], NULL, p->nCt[k], y, cartW(), p->mais[k][0] != 0, p); if (a > 0.0f) y += a + g; } }
  faixaTopo(p, tl.rol - (retr() ? hh - X(170) : X(cel() ? 66 : 150)));
  voltarCel(1.0f);
  return y + tl.rol;
}
static void resumo(const LmpPagina *p, char *s, size_t n) {   // "2024 · 10 songs · 43 min"
  size_t k = 0;
  long m = lmp_duracao(p) / 60;
  s[0] = 0;
  if (p->ano) k = (size_t)snprintf(s, n, "%d · ", p->ano);
  k += (size_t)snprintf(s + k, n - k, p->nFx == 1 ? i18n("%d música") : i18n("%d músicas"), p->nFx);
  if (m > 0 && k < n) snprintf(s + k, n - k, m >= 60 ? " · %ld h %02ld min" : " · %ld min", m >= 60 ? m / 60 : m, m % 60);
}
static int propriaDe(const char *id) { return id[0] == 'C' && id[1] == ':' ? lmcol_achar(id + 2) : -1; }
static float album(const LmpPagina *p) {
  int f = retr(), prop = propriaDe(p->id), guardavel = !ehLocal(p->id), comCapa = p->tipo == 'p' || p->id[0] == 'C';
  float x = mE(), y, cw = f ? fminf(X(232), LW * 0.62f) : fminf(X(360), LH - X(300)), lx, lw, de;
  char s[120];
  corPedir(p->foto);
  fundo(LH * 0.30f);
  if (cw < X(120)) cw = X(120);
  lx = f ? X(12) : x + fmaxf(cw, X(300)) + X(56); lw = f ? LW - X(24) : LW - lx - mD();
  resumo(p, s, sizeof s);
  fon[0].c = NULL; fon[0].f = p->fx; fon[0].n = p->nFx; fon[0].nome = p->nome; fon[0].p = p; fon[0].propria = prop;
  if (f) {
    GfxRect r = { (LW - cw) * 0.5f, X(62) - tl.rol, cw, cw };
    TxtEstilo t = cabe(24, 17, 1, p->nome, LW - X(40)), q = E(15, 1), m = E(13.5f, 0);
    y = r.y + cw + X(20);
    sombra(r, 0.06f, X(26)); fotoAnda = 1; foto(p->foto, r, 0.06f, 0); fotoAnda = 0;
    TT(t, p->nome, LW * 0.5f, y, LW - X(40), CW, 1.0f, 1); y += altE(t) + X(4);
    if (p->quem[0]) { TT(q, p->quem, LW * 0.5f, y, LW - X(60), CA(), 1.0f, 1); if (p->quemId[0]) item(I_ARTISTA, (GfxRect){ LW * 0.25f, y - X(2), LW * 0.5f, altE(q) + X(4) }); y += altE(q) + X(4); }
    TT(m, s, LW * 0.5f, y, LW - X(40), CW, 0.7f, 1); y += altE(m) + X(16);
    { int nx = guardavel ? 1 : prop >= 0 ? 2 : 0;
      float g = X(10), tot = LW - X(40), bw = (tot - (X(50) + g) * (float)nx - g) * 0.5f, bx = X(20);
      bt(I_TOCAR, bx, y, 50, i18n("Tocar"), "aj_play", 1, bw); bx += bw + g;
      bt(I_ALEA, bx, y, 50, i18n("Aleatório"), "aj_shuffle", 0, bw); bx += bw + g;
      if (guardavel) bt(I_CORACAO, bx, y, 50, NULL, lmcol_salvo(p->id) ? "lms_heart" : "aj_heart", lmcol_salvo(p->id) ? 2 : 0, 0);
      else if (prop >= 0) { bt(I_RENOMEAR, bx, y, 50, NULL, "aj_pencil", 0, 0); bt(I_APAGAR, bx + X(50) + g, y, 50, NULL, "aj_trash-2", 0, 0); } }
    y += X(50) + X(22);
  } else {
    int d0 = nIt;
    float cy = cel() ? X(66) : X(72), tw = fmaxf(cw, X(300));
    GfxRect r = { x, cy, cw, cw };
    TxtEstilo t = cabe(27, 17, 1, p->nome, tw), q = E(15.5f, 1), m = E(14, 0);
    sombra(r, 0.05f, X(30)); fotoAnda = 1; foto(p->foto, r, X(16) / cw, 0); fotoAnda = 0;
    cy += cw + X(20);
    TT(t, p->nome, x, cy, tw, CW, 1.0f, 0); cy += altE(t) + X(5);
    if (p->quem[0]) {
      int fo = emFoco(I_ARTISTA) && p->quemId[0];
      float qw = fminf(larg(q, p->quem), tw - X(24));
      GfxRect a = { x - X(10), cy - X(3), qw + X(44), altE(q) + X(6) };
      if (fo) gfx_cor(a, 0.5f, 1, 1, 1, 1);
      TT(q, p->quem, x, cy, tw - X(24), fo ? CP : CA(), 1.0f, 0);
      if (p->quemId[0]) { ico("aj_chevron-right", x + qw + X(14), cy + altE(q) * 0.5f, X(15), fo ? CP : CA(), 1.0f); item(I_ARTISTA, a); }
      cy += altE(q) + X(5);
    }
    TT(m, s, x, cy, tw, CW, 0.7f, 0); cy += altE(m) + X(16);
    { float bx = x;
      bx += bt(I_TOCAR, bx, cy, 48, i18n("Tocar"), "aj_play", 1, 0) + X(11);
      { float wA = btL(48, i18n("Aleatório"), 15.5f); int curto = bx + wA + X(guardavel ? 59 : prop >= 0 ? 118 : 0) > lx - X(16);
        bx += bt(I_ALEA, bx, cy, 48, curto ? NULL : i18n("Aleatório"), "aj_shuffle", 0, 0) + X(11); }
      if (guardavel) bt(I_CORACAO, bx, cy, 48, NULL, lmcol_salvo(p->id) ? "lms_heart" : "aj_heart", lmcol_salvo(p->id) ? 2 : 0, 0);
      else if (prop >= 0) { bx += bt(I_RENOMEAR, bx, cy, 48, NULL, "aj_pencil", 0, 0) + X(11); bt(I_APAGAR, bx, cy, 48, NULL, "aj_trash-2", 0, 0); } }
    fixar(d0);
    y = X(56) - tl.rol;
  }
  de = y;
  if (!p->nFx) vazio("aj_list-music", prop >= 0 ? i18n("Playlist vazia. Segure OK numa música e escolha Adicionar à playlist.") : i18n("Nada por aqui ainda"), f ? y + X(20) : LH * 0.4f);
  for (int i = 0; i < p->nFx; i++) {
    float h = f ? 58 : 60;
    const LmpFaixa *q = &p->fx[i];
    linha(ID(0, i), q, lx, y, lw, h, i, comCapa ? FL_CAPA : !strcmp(q->it.canal, p->quem) || !q->it.canal[0] ? FL_SEMSUB : 0, NULL);
    y += X(h);
  }
  (void)de;
  if (f) faixaTopo(p, tl.rol - cw - X(40));
  voltarCel(1.0f);
  return y + tl.rol + X(f ? 0 : 20);
}
static float telaPag(void) {
  const LmpPagina *p;
  int e;
  pedirPagina(tl.id);
  p = paginaDe(tl.id);
  if (p) return p->tipo == 'a' ? artista(p) : album(p);
  e = estadoDe(tl.id);
  fundo(LH * 0.3f);
  if (e == LT_ERRO) { vazio("aj_music", i18n("Não deu para carregar. Tente de novo."), LH * 0.34f); bt(I_TUDO + 18, (LW - btL(48, i18n("Tentar de novo"), 15.5f)) * 0.5f, LH * 0.34f + X(150), 48, i18n("Tentar de novo"), "aj_refresh-cw", 0, 0); }
  else esperando(LH * 0.45f);
  voltarCel(0.0f);
  return LH;
}
static float telaGrade(void) {   // "See all": a whole row as a grid, or all the songs
  const LmpPagina *p;
  float y;
  corPedir(curTem ? curIt.capa : NULL);
  fundo(LH * 0.3f);
  pedirPagina(tl.id);
  p = paginaDe(tl.id);
  y = X(retr() ? 42 : cel() ? 22 : 40) - tl.rol;
  TT(cabe(retr() ? 22 : 34, 16, 1, tl.tit, LW - mE() * 2.0f - X(90)), tl.tit, mE() + (cel() ? X(52) : 0.0f), y, LW - mE() - mD() - X(cel() ? 60 : 0), CW, 1.0f, 0);
  y += X(retr() ? 58 : 68);
  if (p && p->nCt[0]) { grid(p->ct[0], p->nCt[0], y, 0); voltarCel(0.0f); return rolMax; }
  if (p && p->nFx) { y += lista(0, NULL, p->fx, p->nFx, LMP_FX, mE(), y, LW - mE() - mD(), retr() ? 1 : 2, FL_CAPA, 0, p); voltarCel(0.0f); return y + tl.rol; }
  if (!p && estadoDe(tl.id) != LT_ERRO) esperando(LH * 0.45f); else vazio("aj_search", i18n("Nenhum resultado encontrado."), LH * 0.36f);
  voltarCel(0.0f);
  return LH;
}
