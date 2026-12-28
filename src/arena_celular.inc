// LEGACY ARENA ON A TOUCH SCREEN (approved mockup "My Arena on phones", 29/12/2026).
//
// The header of every tab and the whole My Arena page: upright phones and tablets in one column, a
// phone or a car screen held sideways with the live scores beside the featured game. The TV keeps
// arDesenharCabecalho / arDesenharMinhaArena. Included by arena_ui.inc.
//
// SIZES: the pixels of the mockup (a phone 390 wide) times AC_U, in a layer of its own (acE), the
// same size rule as Settings and LegacyMusic: a car screen shows more, not bigger. arRolarY and
// arRolarX stay in the units of the Arena layer (the finger of jogosui.c writes them): acQ converts.
// AC_U, AP and acQ are in arena_ui.inc, before arTopoY.
static float acE(void) { return escala_min(1.75f) * layout_toque_fator(); }
static float acW, acH, acX0, acXf, acTopo0, acFimY;   // the page, in units here
static int   acBaixo;                           // side by side and short: a phone held sideways
static int   acBot[6], acNBot;                  // the buttons of the featured game, in order (AC_B_*)
static int   acVivoVis = AR_VIVO_N;             // live rows on the screen (side by side they can be fewer)
enum { AC_B_VER = 0, AC_B_LINKS, AC_B_CENTRAL, AC_B_CLIPES, AC_B_LEMBRAR, AC_B_TV };

static void acMedir(float escFora) {
  float e = acE(), m;
  acQ = e / escFora;
  acW = NV_LAYOUT_REAL_W / e; acH = NV_LAYOUT_REAL_H / e;
  acLargo = acW >= AP(640.0f);
  acBaixo = acLargo && acH < AP(480.0f);
  m = AP(acLargo ? 22.0f : acW < AP(350.0f) ? 12.0f : 16.0f);
  acX0 = fmaxf(ajustes_rail_largura_fixa(), nv_inset_e) / e + m;
  acXf = acW - nv_inset_d / e - m;
  acTopo0 = (nv_inset_t + 26.0f) / e;
  acFimY = acH - fmaxf(nv_inset_b / e, AP(12.0f));
}
static int acVisiveis(void) { return acVivoVis; }
static int acBotaoAcao(int i) { return i >= 0 && i < acNBot ? acBot[i] : 0; }
static int acEmPe(void) { acMedir(gfx_escala()); return !acLargo; }
static float acCabFim(void) {
  acMedir(gfx_escala());
  return (acTopo0 + AP(44.0f) + (acLargo ? 0.0f : AP(14.0f + 40.0f))) * acQ;
}

// --- pieces ----------------------------------------------------------------------
static TxtLinha acTxt(TxtEstilo e, const char *s, int claro, float max) {
  int v = claro ? 244 : 169;
  return max > 0.0f ? txt_linha_corta_cru(e, s, v, claro ? 247 : 182, claro ? 251 : 198, 255, max)
                    : txt_linha_cru(e, s, v, claro ? 247 : 182, claro ? 251 : 198, 255);
}
static void acAlvo(GfxRect r, GfxRect clip, PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  float x0 = fmaxf(r.x, clip.x), y0 = fmaxf(r.y, clip.y), m = AP(44.0f);
  float x1 = fminf(r.x + r.w, clip.x + clip.w), y1 = fminf(r.y + r.h, clip.y + clip.h);
  if (x1 - x0 < 4.0f || y1 - y0 < 4.0f) return;
  if (r.h < m) { y0 -= (m - r.h) * 0.5f; y1 += (m - r.h) * 0.5f; }
  if (r.w < m) { x0 -= (m - r.w) * 0.5f; x1 += (m - r.w) * 0.5f; }
  ponteiro_alvo(x0, y0, x1 - x0, y1 - y0, focar, ativar, a, b);
}
static void acVidro(GfxRect r, float raio, float foco) {
  gfx_cor(r, raio / r.h, 1.0f, 1.0f, 1.0f, 0.07f + 0.10f * foco);
  gfx_anel(r, raio / r.h, foco > 0.5f ? 3.0f : 1.5f, 1.0f, 1.0f, 1.0f, 0.14f + 0.62f * foco);
}
enum { AC_P_VIDRO = 0, AC_P_CHEIA, AC_P_LIGADA, AC_P_BRANCA };
// An icon and a label in the middle of a pill. `rot` is ready (already translated, or a name).
static void acPil(GfxRect r, const char *ic, const char *rot, TxtEstilo e, int tipo, int foco) {
  float ti = ic ? AP(rot ? 17.0f : 20.0f) : 0.0f, vao = ic && rot ? AP(7.0f) : 0.0f, w, x;
  float cr = tipo == AC_P_LIGADA ? 0.24f : tipo ? 0.02f : 0.96f, cg = tipo == AC_P_LIGADA ? 0.86f : tipo ? 0.07f : 0.97f;
  float cb = tipo == AC_P_LIGADA ? 0.59f : tipo ? 0.05f : 0.98f;
  TxtLinha t = { 0 };
  if (rot) t = txt_linha_corta_cru(e, rot, (int)(cr * 255.0f), (int)(cg * 255.0f), (int)(cb * 255.0f), 255, r.w - ti - vao - AP(8.0f));
  if (tipo == AC_P_CHEIA) gfx_cor(r, 0.5f, 0.24f, 0.86f, 0.59f, 1.0f);
  else if (tipo == AC_P_BRANCA) gfx_cor(r, 0.5f, 0.97f, 0.97f, 0.96f, 1.0f);
  else if (tipo == AC_P_LIGADA) { gfx_cor(r, 0.5f, 0.24f, 0.86f, 0.59f, 0.18f); gfx_anel(r, 0.5f, 1.5f, 0.24f, 0.86f, 0.59f, 0.50f); }
  else acVidro(r, r.h * 0.5f, 0.0f);
  if (foco) gfx_anel_fora(r, 0.5f, 3.0f, 3.0f, 1.0f, 1.0f, 1.0f, 0.85f);
  w = ti + vao + (float)t.w; x = r.x + (r.w - w) * 0.5f;
  if (ic) gfx_icone((GfxRect){ x, r.y + (r.h - ti) * 0.5f, ti, ti }, ic, cr, cg, cb, 0.96f);
  if (rot) txt_desenhar(t, x + ti + vao, r.y + (r.h - t.h) * 0.5f);
}

// A row of pills that the finger scrolls. rot[i] NULL = a round button with the icon ics[i].
static void acTira(int k, float x, float y, float lim, int n, const char *const *rot, const char *const *ics, const int *ids,
                   int ativo, int foco, int manter, int vivo, Uint32 agora, PonteiroFn focar, PonteiroFn ativar) {
  float h = AP(40.0f), vao = AP(8.0f), w[16], tot = 0.0f, vis = lim - x, rol = arRolarX[k] / acQ, xs, maxR;
  GfxRect clip = { x - 6.0f, y - AP(5.0f), vis + 12.0f, h + AP(10.0f) };
  if (n > 16) n = 16;
  arFxH[k] = 0.0f;
  if (vis < AP(40.0f)) return;
  for (int i = 0; i < n; i++) {
    w[i] = rot[i] ? (float)txt_linha_cru(TXT_CB_22B, rot[i], 244, 247, 251, 255).w + AP(32.0f) : h;
    if (w[i] > vis) w[i] = vis;
    tot += w[i] + (i ? vao : 0.0f);
  }
  maxR = fmaxf(0.0f, tot - vis);
  if (!arLivreX[k] && manter >= 0 && manter < n) {
    float a = 0.0f, pad = AP(28.0f);
    for (int i = 0; i < manter; i++) a += w[i] + vao;
    if (a + w[manter] - rol > vis - pad) rol = a + w[manter] - vis + pad;
    if (a - rol < pad) rol = a - pad;
  }
  rol = fmaxf(0.0f, fminf(rol, maxR));
  arRolarX[k] = rol * acQ;
  arFxY[k] = y * acQ; arFxH[k] = h * acQ; arFxX0[k] = x * acQ; arFxX1[k] = lim * acQ;
  gfx_recorte(clip.x, clip.y, clip.w, clip.h);
  xs = x - rol;
  for (int i = 0; i < n; i++) {
    GfxRect r = { xs, y, w[i], h };
    int id = ids ? ids[i] : i;
    if (r.x + r.w > clip.x && r.x < clip.x + clip.w) {
      acPil(r, rot[i] ? NULL : ics[i], rot[i], TXT_CB_22B, i == ativo ? AC_P_LIGADA : AC_P_VIDRO, foco == id);
      if (i == vivo && !reduz())
        gfx_cor((GfxRect){ r.x + AP(7.0f), r.y + h * 0.5f - 4.0f, 8.0f, 8.0f }, 0.5f, 1.0f, 0.30f, 0.31f, 0.55f + 0.45f * sinf((float)agora * 0.006f));
      acAlvo(r, clip, focar, ativar, id, 0);
    }
    xs += w[i] + vao;
  }
  gfx_sem_recorte();
}

// --- the header --------------------------------------------------------------------
static void acAtSair(int a, int b) { (void)a; (void)b; sair = 1; }
static void acAtIcone(int id, int b) {
  if (id == AR_ABA_N) arAtEsconder(0, b);
  else if (id == AR_ABA_N + 1) arAtBusca(0, b);
  else if (id == AR_ABA_N + 2) arAtAjustes(0, b);
  else arAtAba(id, b);
}
static void acCabecalho(Uint32 agora) {
  static const char *const ABAS[AR_ABA_N] = { "Minha Arena", "Ao vivo", "Agenda", "Ligas", "PH Sports", "Tabela", "Add-ons" };
  float fora = gfx_escala(), h = AP(44.0f), y, x, lim, yT, xT;
  int nVivo = arena_contar_ao_vivo(), esc = ajustes_arena_esconder_placar(), foco, n = 0, nIc = 0;
  char buf[AR_ABA_N][64];
  const char *rot[AR_ABA_N + 3], *ics[AR_ABA_N + 3];
  int ids[AR_ABA_N + 3];
  const char *IC[3] = { esc ? "aj_eye-off" : "aj_eye", "aj_search", "aj_settings-2" };   // AR_ABA_N, + 1, + 2
  GfxRect tudo;
  acMedir(fora);
  gfx_escala_sair(acE());
  y = acTopo0; x = acX0; tudo = (GfxRect){ 0, 0, acW, acH };
  foco = arZona == AR_ZONA_ABAS ? arFocoAba : -1;
  if (!gfx_efeitos_minimos())
    gfx_luz_canto((GfxRect){ 0, 0, acW, AP(260.0f) }, 0.0f, acW * 0.08f, 0.0f, AP(250.0f), 0.24f, 0.86f, 0.59f, 0.17f);
  { GfxRect r = { x, y, h, h }; acPil(r, "aj_chevron-left", NULL, TXT_CB_22B, AC_P_VIDRO, 0); acAlvo(r, tudo, NULL, acAtSair, 0, 0); }
  x += h + AP(10.0f);
  lim = ilha_limite_dir(y, y + h, AP(8.0f), acXf);
  { TxtEstilo e = acLargo ? TXT_G28B : TXT_LOG_T34;
    TxtLinha a = acTxt(e, "LEGACY ", 1, 0), b = txt_linha_cru(e, "ARENA", 61, 220, 151, 255);
    // Beside the clock, or a playing song, there may be room only for the second word.
    if (x + a.w + b.w <= lim) { txt_desenhar(a, x, y + (h - a.h) * 0.5f); x += a.w; }
    if (x + b.w <= lim) { txt_desenhar(b, x, y + (h - b.h) * 0.5f); x += b.w; } }
  // Hide scores, search and settings: beside the name while they fit, the rest at the end of the tabs.
  { float piso = x + (acLargo ? AP(200.0f) : AP(8.0f));
    while (nIc < 3 && lim - h >= piso) {
      GfxRect r = { lim - h, y, h, h };
      int liga = (nIc == 0 && esc) || (nIc == 1 && arBusca[0]);
      acPil(r, IC[nIc], NULL, TXT_CB_22B, liga ? AC_P_LIGADA : AC_P_VIDRO, foco == AR_ABA_N + nIc);
      acAlvo(r, tudo, arFcAba, acAtIcone, AR_ABA_N + nIc, 0);
      lim = r.x - AP(8.0f); nIc++;
    } }
  arEscVisivel = arGearVisivel = 1;
  yT = acLargo ? y + AP(2.0f) : y + h + AP(14.0f);
  xT = acLargo ? x + AP(16.0f) : acX0;
  if (!acLargo) {
    lim = ilha_limite_dir(yT, yT + AP(40.0f), AP(8.0f), acXf);
    if (!nIc) {   // hide scores never leaves the screen: fixed at the right of the tabs
      GfxRect r = { lim - AP(40.0f), yT, AP(40.0f), AP(40.0f) };
      acPil(r, IC[0], NULL, TXT_CB_22B, esc ? AC_P_LIGADA : AC_P_VIDRO, foco == AR_ABA_N);
      acAlvo(r, tudo, arFcAba, acAtIcone, AR_ABA_N, 0);
      lim = r.x - AP(8.0f); nIc = 1;
    }
  }
  for (; n < AR_ABA_N; n++) {
    if (n == AR_ABA_VIVO && nVivo > 0) snprintf(buf[n], sizeof buf[n], "%s \xc2\xb7 %d", i18n(ABAS[n]), nVivo);
    else snprintf(buf[n], sizeof buf[n], "%s", i18n(ABAS[n]));
    rot[n] = buf[n]; ics[n] = NULL; ids[n] = n;
  }
  for (; nIc < 3; nIc++, n++) { rot[n] = NULL; ics[n] = IC[nIc]; ids[n] = AR_ABA_N + nIc; }
  { int manter = arAba;
    for (int i = 0; i < n; i++) if (ids[i] == foco) manter = i;
    acTira(AR_FX_ABAS, xT, yT, lim, n, rot, ics, ids, arAba, foco, manter, nVivo > 0 ? AR_ABA_VIVO : -1, agora, arFcAba, acAtIcone); }
  gfx_escala_sair(fora);
}

// --- the featured game --------------------------------------------------------------
static void acAcaoHero(int a) {   // the two buttons only a touch screen has
  if (a == AC_B_TV) castui_abrir_envio();
  else if (a == AC_B_LEMBRAR) arAvisarLembrete(arena_lembrete_alternar(&arJogos[arHeroIdx]));
}
typedef struct { int id; const char *ic; char t[96]; float w; } AcBotao;
static int acBotoes(const ArJogo *j, AcBotao *b) {
  const ArLigaInfo *li = ar_liga_info(j->ligaIdx);
  int n = 0, ai = arAddonIdx(arHeroAddonId), ag = j->estado == AR_ST_AGENDADO, lemb = ag && arena_lembrete_ativo(j->id, NULL);
#define AC_BT(i_, ic_, ...) do { b[n].id = (i_); b[n].ic = (ic_); snprintf(b[n].t, sizeof b[n].t, __VA_ARGS__); n++; } while (0)
  if (ag) AC_BT(AC_B_LEMBRAR, lemb ? "aj_bell-ring" : "aj_bell", "%s", i18n(lemb ? "Lembrete ligado" : "Lembrar"));
  else if (arHeroCanal.valido) AC_BT(AC_B_VER, "aj_play", "%s \xc2\xb7 %.24s", i18n("Assistir"), arHeroCanal.nome);
  else AC_BT(AC_B_VER, "aj_play", "%s", i18n("Assistir · melhor link"));
  if (ag && arHeroCanal.valido) AC_BT(AC_B_VER, "aj_play", "%s", i18n("Assistir"));
  if (ai >= 0 && lista[ai].nLinks > 0) AC_BT(AC_B_LINKS, "aj_link", i18n("%d links"), lista[ai].nLinks);
  else AC_BT(AC_B_LINKS, "aj_link", "%s", i18n("Ver links"));
  AC_BT(AC_B_CENTRAL, "aj_layout-panel-top", "%s", i18n("Central do jogo"));
  if (!ag && li && li->fonte == AR_FONTE_ESPN) AC_BT(AC_B_CLIPES, "aj_film", "%s", i18n("Destaques"));
#undef AC_BT
  return n;
}
static void acBotaoHero(GfxRect r, GfxRect clip, const AcBotao *b, int i, TxtEstilo e, int icone) {
  int est = ajustes_arena_design() == 1;   // over the court: dark glass, and a white first button
  if (est && i) gfx_cor(r, 0.5f, 0.035f, 0.045f, 0.085f, 0.66f);
  acPil(r, icone ? b->ic : NULL, b->t, e, i ? AC_P_VIDRO : est ? AC_P_BRANCA : AC_P_CHEIA, arZona == AR_ZONA_HERO && arFocoHero == i);
  acAlvo(r, clip, arFcHero, arPtHeroBtn, i, 0);
}
// The buttons from `y` down (upright) or ending at `y` (sideways). Returns their height.
static float acBotoesHero(const ArJogo *j, float x, float y, float w, GfxRect clip, int d) {
  AcBotao b[6];
  int n = acBotoes(j, b), tv = castui_pode_enviar(), ic = 1;
  float vao = AP(8.0f), hP = AP(acLargo ? (acBaixo ? 46.0f : 52.0f) : 50.0f), hS = AP(46.0f), wTv = tv ? hP + vao : 0.0f, soma, alt;
  TxtEstilo e = TXT_CB_22B;
  if (d) { acNBot = 0; for (int i = 0; i < n; i++) acBot[acNBot++] = b[i].id; if (tv) acBot[acNBot++] = AC_B_TV; arHeroNBot = acNBot; }
#define AC_LARG(pad_) for (int i = 0; i < n; i++) b[i].w = (float)txt_linha_cru(i ? e : TXT_G26B, b[i].t, 0, 0, 0, 255).w + (ic || !i ? AP(24.0f) : 0.0f) + 2.0f * AP(pad_)
#define AC_SOMA(de_) do { soma = 0.0f; for (int i = (de_); i < n; i++) soma += b[i].w + (i > (de_) ? vao : 0.0f); } while (0)
  if (acLargo) {   // one row: the first button takes what is left
    AC_LARG(13.0f); AC_SOMA(0);
    if (soma + wTv > w && b[0].id == AC_B_VER) { snprintf(b[0].t, sizeof b[0].t, "%s", i18n("Assistir")); AC_LARG(13.0f); AC_SOMA(0); }
    if (soma + wTv > w) { ic = 0; AC_LARG(10.0f); AC_SOMA(0); }
    if (soma + wTv > w) { e = TXT_G20B; AC_LARG(7.0f); AC_SOMA(0); }
    if (soma + wTv > w) for (int i = 0; i < n; i++) b[i].w *= (w - wTv - vao * (float)(n - 1)) / (soma - vao * (float)(n - 1));
    else b[0].w += w - wTv - soma;
    if (d) {
      for (int i = 0; i < n; i++) {
        acBotaoHero((GfxRect){ x, y - hP, b[i].w, hP }, clip, &b[i], i, i ? e : TXT_G26B, ic || !i);
        x += b[i].w + vao;
        if (!i && tv) {
          GfxRect r = { x, y - hP, hP, hP };
          acPil(r, "aj_cast", NULL, e, AC_P_VIDRO, arZona == AR_ZONA_HERO && arFocoHero == n);
          acAlvo(r, clip, arFcHero, arPtHeroBtn, n, 0); x += hP + vao;
        }
      }
    }
    return hP;
  }
  if (d) {
    acBotaoHero((GfxRect){ x, y, w - wTv, hP }, clip, &b[0], 0, TXT_G26B, 1);
    if (tv) {
      GfxRect r = { x + w - hP, y, hP, hP };
      acPil(r, "aj_cast", NULL, e, AC_P_VIDRO, arZona == AR_ZONA_HERO && arFocoHero == n);
      acAlvo(r, clip, arFcHero, arPtHeroBtn, n, 0);
    }
  }
  alt = hP + AP(9.0f);
  AC_LARG(8.0f); AC_SOMA(1);
  if (soma > w) { e = TXT_G20B; AC_LARG(4.0f); AC_SOMA(1); }
  if (soma > w) { ic = 0; AC_LARG(7.0f); AC_SOMA(1); }
  if (soma > w) { ic = 1; e = TXT_CB_22B; AC_LARG(8.0f); }   // long words: a second row
  for (int i = 1; i < n; ) {
    int f = i; float s = 0.0f, bx = x;
    while (f < n && (f == i || s + vao + b[f].w <= w)) { s += b[f].w + (f > i ? vao : 0.0f); f++; }
    for (int k = i; k < f; k++) {
      float bw = b[k].w + (w - s) / (float)(f - i);
      if (d) acBotaoHero((GfxRect){ bx, y + alt, bw, hS }, clip, &b[k], k, e, ic);
      bx += bw + vao;
    }
    alt += hS + (f < n ? vao : 0.0f);
    i = f;
  }
#undef AC_LARG
#undef AC_SOMA
  return alt;
}

static void acEstrelaForma(const char *forma, char *d, size_t n) {   // "WWLWW" -> "W W L W W"
  size_t k = 0;
  for (int i = 0, c = 0; forma[i] && c < 5 && k + 3 < n; i++)
    if (strchr("WDLVE", forma[i])) { if (c) d[k++] = ' '; d[k++] = forma[i]; c++; }
  d[k] = 0;
}
// The quarters (or halves, periods, innings): the last six, and the total.
static float acParciais(const ArJogo *j, GfxRect r, int d) {
  int quartos = j->esporte == JG_ESP_BASQUETE || j->esporte == JG_ESP_AMERICANO;
  int np = j->nPer > 8 ? 8 : j->nPer, cols = quartos && np < 4 ? 4 : np > 6 ? 6 : np, de = np > 6 ? np - 6 : 0;
  float lin = AP(22.0f), nw = AP(50.0f), cw = (r.w - AP(28.0f) - nw) / (float)(cols + 1);
  r.h = AP(18.0f) + 3.0f * lin;
  if (!d) return r.h;
  gfx_cor(r, AP(14.0f) / r.h, 0.02f, 0.03f, 0.05f, 0.45f);
  for (int k = 0; k <= cols; k++) {
    char h[12];
    int p = de + k, tot = k == cols, atual = !tot && j->estado == AR_ST_VIVO && p == np - 1;
    float cx = r.x + AP(14.0f) + nw + cw * ((float)k + 0.5f);
    TxtLinha th;
    if (tot) snprintf(h, sizeof h, "T"); else snprintf(h, sizeof h, quartos ? "Q%d" : "%d", p + 1);
    th = atual ? txt_linha_cru(TXT_G20B, h, 61, 220, 151, 255) : acTxt(TXT_G20M, h, 0, 0);
    txt_desenhar(th, cx - th.w * 0.5f, r.y + AP(9.0f) + (lin - th.h) * 0.5f);
    for (int sd = 0; sd < 2; sd++) {
      const char *v = tot ? (sd ? j->foraPlacar : j->casaPlacar) : p < np ? (sd ? j->foraPer[p] : j->casaPer[p]) : "";
      TxtLinha tv = acTxt(tot ? TXT_CB_22X : TXT_G20M, v[0] ? v : "\xe2\x80\x93", tot || p < np, 0);
      txt_desenhar(tv, cx - tv.w * 0.5f, r.y + AP(9.0f) + lin * (float)(sd + 1) + (lin - tv.h) * 0.5f);
    }
  }
  for (int sd = 0; sd < 2; sd++) {
    TxtLinha tn = acTxt(TXT_G20B, sd ? j->foraSigla : j->casaSigla, 1, nw);
    txt_desenhar(tn, r.x + AP(14.0f), r.y + AP(9.0f) + lin * (float)(sd + 1) + (lin - tn.h) * 0.5f);
  }
  return r.h;
}
// The last play. A game that needed two lines once keeps them: the buttons under it never jump.
static float acLance(const ArJogo *j, GfxRect r, int d) {
  static char id[32];
  static int duas;
  const char *t = j->ultimoLance[0] ? j->ultimoLance : j->evento;
  float w = r.w - AP(28.0f);
  if (strcmp(id, j->id)) { snprintf(id, sizeof id, "%s", j->id); duas = 0; }
  if ((float)txt_linha_cru(TXT_CB_22B, t, 0, 0, 0, 255).w > w) duas = 1;
  if (r.h <= 0.0f) r.h = AP(10.0f + 15.0f + 5.0f + 10.0f) + AP(19.0f) * (duas ? 2.0f : 1.0f);
  if (d) {
    char k[96], rel[32], *traco;
    snprintf(rel, sizeof rel, "%s", j->relogio);
    if ((traco = strstr(rel, " - "))) *traco = 0;
    idioma_maiusc(k, sizeof k, i18n("Último lance"));
    if (rel[0] && j->estado == AR_ST_VIVO) { size_t n = strlen(k); snprintf(k + n, sizeof k - n, " \xc2\xb7 %s", rel); }
    gfx_cor(r, AP(14.0f) / r.h, 0.02f, 0.03f, 0.05f, 0.45f);
    { TxtLinha tk = acTxt(TXT_V2_KBD18, k, 0, w); txt_desenhar(tk, r.x + AP(14.0f), r.y + AP(10.0f)); }
    txt_bloco_corta_cru(TXT_CB_22B, t, 244, 247, 251, r.x + AP(14.0f), r.y + AP(30.0f), w, AP(19.0f), 1.0f, 2);
  }
  return r.h;
}
static float acBarra(const ArJogo *j, float cx, float y, float w, const float *c1, const float *c2, int d) {
  if (d) {
    float k = (float)j->chanceCasa / 100.0f, x = cx - w * 0.5f, h = AP(7.0f);
    char a[12], b[12];
    TxtLinha ta, tb;
    snprintf(a, sizeof a, "%d%%", j->chanceCasa); snprintf(b, sizeof b, "%d%%", 100 - j->chanceCasa);
    gfx_cor((GfxRect){ x, y, w * k, h }, 0.5f, c1[0], c1[1], c1[2], 1.0f);
    gfx_cor((GfxRect){ x + w * k, y, w * (1.0f - k), h }, 0.5f, c2[0], c2[1], c2[2], 1.0f);
    ta = acTxt(TXT_G20M, a, 0, 0); tb = acTxt(TXT_G20M, b, 0, 0);
    txt_desenhar(ta, x, y + h + AP(4.0f)); txt_desenhar(tb, x + w - tb.w, y + h + AP(4.0f));
  }
  return AP(7.0f + 4.0f + 16.0f);
}
// The middle: the score, the countdown, or the button that shows the hidden score.
static void acMeio(const ArJogo *j, float cx, float cy, float w, int esc, GfxRect clip, Uint32 agora) {
  if (j->estado == AR_ST_AGENDADO) {
    char t[48], s[48];
    time_t ag = time(NULL);
    long falta = j->inicio ? (long)(j->inicio - ag) : 0;
    int conta = falta > 0 && falta < 86400 && strcmp(j->relogio, "Cancelled") && strcmp(j->relogio, "Postponed") && strcmp(j->relogio, "Suspended");
    TxtLinha a, b;
    if (conta) { snprintf(t, sizeof t, "%ld:%02ld:%02ld", falta / 3600, falta / 60 % 60, falta % 60); snprintf(s, sizeof s, "%s", i18n("até começar")); }
    else {
      char *esp;
      arAgendadoTexto(j, 0, t, sizeof t); arHoraCurta(j->inicio, s, sizeof s);
      if ((esp = strrchr(s, ' '))) *esp = 0;   // the time is already above
    }
    a = acTxt(TXT_LOG_N44, t, 1, 0);
    if (a.w > w) a = acTxt(TXT_G28B, t, 1, w);
    b = acTxt(TXT_G20M, s, 0, w);
    txt_desenhar(a, cx - a.w * 0.5f, cy - a.h * 0.5f - AP(7.0f));
    txt_desenhar(b, cx - b.w * 0.5f, cy + a.h * 0.5f - AP(5.0f));
    return;
  }
  if (esc) {
    const char *t = i18n("Mostrar placar");
    float mais = AP(17.0f + 7.0f + 14.0f), pw;
    if ((float)txt_linha_cru(TXT_CB_22B, t, 0, 0, 0, 255).w + mais > w) t = i18n("Mostrar");
    pw = fminf(w, (float)txt_linha_cru(TXT_CB_22B, t, 0, 0, 0, 255).w + mais);
    GfxRect r = { cx - pw * 0.5f, cy - AP(22.0f), pw, AP(44.0f) };
    acPil(r, "aj_eye", t, TXT_CB_22B, AC_P_VIDRO, 0);
    acAlvo(r, clip, NULL, arAtEsconder, 0, 0);
    return;
  }
  { static const TxtEstilo TAM[] = { TXT_LOG_COD, TXT_CB_64B, TXT_CB_52B, TXT_LOG_N44, TXT_V2_36B, TXT_G28B };
    int k = acLargo && !acBaixo ? 0 : 1;
    float alt = 0.0f, pw;
    while ((pw = arPlacarPecas(TAM[k], j->casaPlacar, j->foraPlacar, cx, cy, 1.0f, 0, &alt)) > w && k < 5) k++;
    if (!reduz() && j->placarMudouEm && agora - j->placarMudouEm < 1800u)
      gfx_cor((GfxRect){ cx - pw * 0.5f - AP(8.0f), cy - alt * 0.55f, pw + AP(16.0f), alt * 1.1f }, 0.3f, 0.95f, 0.76f, 0.19f,
              0.30f * (1.0f - (float)(agora - j->placarMudouEm) / 1800.0f));
    arPlacarPecas(TAM[k], j->casaPlacar, j->foraPlacar, cx, cy, 1.0f, 1, NULL); }
}
static void acTime(const ArJogo *j, int sd, float cx, float y, float d, float w, int esc) {
  const char *nome = sd ? j->fora : j->casa, *lid = sd ? j->foraLider : j->casaLider, *rec = sd ? j->foraRec : j->casaRec;
  const char *sub = !esc && j->estado != AR_ST_AGENDADO && lid[0] ? lid : rec;
  char ord[16], n[104];
  TxtLinha t;
  arDesenharEscudo(cx, y + d * 0.5f, d, nome, sd ? j->foraSigla : j->casaSigla, sd ? j->foraLogo : j->casaLogo, sd ? j->foraCor : j->casaCor);
  ar_ord_pos(sd ? j->foraRank : j->casaRank, ord, sizeof ord);
  snprintf(n, sizeof n, "%s%s%s", ord, ord[0] ? " " : "", nome);
  t = acTxt(TXT_G26B, n, 1, 0);
  if (t.w > w) t = acTxt(TXT_CB_22B, n, 1, 0);
  if (t.w > w) t = acTxt(TXT_V2_KBD18, n, 1, w);
  txt_desenhar(t, cx - t.w * 0.5f, y + d + AP(6.0f) + (AP(21.0f) - t.h) * 0.5f);
  if (sub[0]) { t = acTxt(TXT_G20M, sub, 0, w); txt_desenhar(t, cx - t.w * 0.5f, y + d + AP(29.0f)); }
}
// The whole card. `r.h` <= 0 = measure (upright). Returns the height it needs.
static float acHero(GfxRect r, GfxRect clip, Uint32 agora, int d) {
  const ArJogo *j = &arJogos[arHeroIdx];
  int esc = ajustes_arena_esconder_placar(), vivo = j->estado == AR_ST_VIVO, ag = j->estado == AR_ST_AGENDADO;
  int temPer = !ag && !esc && j->nPer > 0, temLance = !ag && !esc && (j->ultimoLance[0] || j->evento[0]), temBarra = !ag && !esc && j->temChance;
  float pad = AP(acBaixo ? 13.0f : acLargo ? 18.0f : 16.0f), x = r.x + pad, w = r.w - 2.0f * pad, y = r.y + pad;
  float c1[3], c2[3], raio = AP(26.0f);
  char onde[200] = "", *bar;
  arCorTime(j->casaCor, j->casa, &c1[0], &c1[1], &c1[2]);
  arCorTime(j->foraCor, j->fora, &c2[0], &c2[1], &c2[2]);
  // Where: your own channel, else who broadcasts it, and the stadium.
  if (arHeroCanal.valido) snprintf(onde, sizeof onde, "%s \xc2\xb7 %s", i18n("Na sua IPTV"), arHeroCanal.nome);
  else {
    snprintf(onde, sizeof onde, "%s", j->emissoras);
    if ((bar = strchr(onde, '|'))) *bar = 0;
    if (j->estadio[0]) { size_t n = strlen(onde); snprintf(onde + n, sizeof onde - n, "%s%s", n ? " \xc2\xb7 " : "", j->estadio); }
  }
  if (d) {
    gfx_cor(r, raio / r.h, 0.043f, 0.063f, 0.125f, 0.96f);
    if (!gfx_efeitos_minimos()) {
      float al = acLargo ? r.w * 0.52f : r.w * 0.62f, ly = r.y + (acLargo ? r.h * 0.36f : AP(100.0f));
      gfx_luz_canto(r, raio / r.h, r.w * 0.10f, ly - r.y, al, c1[0], c1[1], c1[2], 0.50f);
      gfx_luz_canto(r, raio / r.h, r.w * 0.91f, ly - r.y, al, c2[0], c2[1], c2[2], 0.44f);
    }
    gfx_anel(r, raio / r.h, 1.5f, 1.0f, 1.0f, 1.0f, 0.18f);
    // LIVE and the clock (or the day and the time), the pin, the league.
    { char selo[48], rel[48];
      TxtLinha ts, tr, tm;
      GfxRect s = { x, y, 0, AP(26.0f) };
      char meta[160];
      float fim = x + w;
      if (vivo) {   // "5:23 - 3rd" -> "5:23 · 3rd"
        const char *sep = strstr(j->relogio, " - ");
        snprintf(selo, sizeof selo, "%s", i18n("AO VIVO"));
        if (sep) snprintf(rel, sizeof rel, "%.*s \xc2\xb7 %s", (int)(sep - j->relogio), j->relogio, sep + 3);
        else snprintf(rel, sizeof rel, "%s", j->relogio);
      }
      else if (!ag) { snprintf(selo, sizeof selo, "%s", i18n("Encerrado")); rel[0] = 0; }
      else {
        arHoraCurta(j->inicio, selo, sizeof selo);
        if ((bar = strrchr(selo, ' '))) *bar = 0;
        arAgendadoTexto(j, 0, rel, sizeof rel);
      }
      ts = vivo ? txt_linha_cru(TXT_G20B, selo, 255, 255, 255, 255) : txt_linha_cru(TXT_G20B, selo, 61, 220, 151, 255);
      s.w = ts.w + AP(22.0f);
      if (selo[0]) {
        if (vivo) gfx_cor(s, 0.5f, 0.90f, 0.28f, 0.30f, !reduz() ? 0.86f + 0.14f * sinf((float)agora * 0.004f) : 1.0f);
        else { gfx_cor(s, 0.5f, 0.24f, 0.86f, 0.59f, 0.18f); gfx_anel(s, 0.5f, 1.5f, 0.24f, 0.86f, 0.59f, 0.50f); }
        txt_desenhar(ts, s.x + AP(11.0f), s.y + (s.h - ts.h) * 0.5f);
        s.x += s.w + AP(9.0f);
      }
      tr = acTxt(TXT_CB_22B, rel, 1, w * 0.45f);
      txt_desenhar(tr, s.x, s.y + (s.h - tr.h) * 0.5f); s.x += tr.w + AP(8.0f);
      if (arHeroFixo[0] && !strcmp(arHeroFixo, j->id)) {
        gfx_icone((GfxRect){ s.x, s.y + AP(6.0f), AP(14.0f), AP(14.0f) }, "aj_pin", 0.95f, 0.95f, 0.94f, 0.95f);
        s.x += AP(22.0f);
      }
      snprintf(meta, sizeof meta, "%s%s%s", j->liga, j->rodada[0] ? " \xc2\xb7 " : "", j->rodada);
      if (fim - s.x > AP(40.0f)) { tm = acTxt(TXT_G20M, meta, 0, fim - s.x); txt_desenhar(tm, fim - tm.w, s.y + (s.h - tm.h) * 0.5f); }
    }
  }
  if (acLargo) {
    int linha = !acBaixo && (temPer || temLance);
    float bh = acBotoesHero(j, x, r.y + r.h - pad, w, clip, d), hBaixo = linha ? acParciais(j, (GfxRect){ 0, 0, AP(270.0f), 0 }, 0) + AP(13.0f) : 0.0f;
    float dd = AP(acBaixo ? 60.0f : 84.0f), cw = fminf(dd + AP(56.0f), w * 0.30f), blocoH = dd + AP(46.0f), y0 = y + AP(26.0f), y1 = r.y + r.h - pad - bh - hBaixo;
    float cy = (y0 + y1) * 0.5f, precisa = 2.0f * pad + AP(26.0f + 12.0f) + blocoH + AP(12.0f) + hBaixo + bh;
    if (!d) return precisa;
    acTime(j, 0, x + cw * 0.5f + w * 0.03f, cy - blocoH * 0.5f, dd, cw, esc);
    acTime(j, 1, x + w - cw * 0.5f - w * 0.03f, cy - blocoH * 0.5f, dd, cw, esc);
    acMeio(j, x + w * 0.5f, cy - (temBarra ? AP(17.0f) : 0.0f), w * 0.94f - 2.0f * cw - AP(16.0f), esc, clip, agora);
    if (temBarra) acBarra(j, x + w * 0.5f, cy + AP(acBaixo ? 18.0f : 28.0f), fminf(AP(200.0f), w * 0.94f - 2.0f * cw - AP(16.0f)), c1, c2, 1);
    else if (onde[0] && !esc) { TxtLinha t = acTxt(TXT_G20M, onde, 0, w * 0.94f - 2.0f * cw - AP(16.0f)); txt_desenhar(t, x + w * 0.5f - t.w * 0.5f, cy + AP((acBaixo ? 26.0f : 38.0f) + (ag ? 8.0f : 0.0f))); }
    if (linha) {
      GfxRect q = { x, r.y + r.h - pad - bh - hBaixo, 0, hBaixo - AP(13.0f) };
      if (temPer) { q.w = temLance ? fminf(AP(270.0f), w * 0.5f) : w; acParciais(j, q, 1); q.x += q.w + AP(9.0f); }
      if (temLance) { q.w = x + w - q.x; acLance(j, q, 1); }
    }
    return precisa;
  }
  y += AP(26.0f + 16.0f);
  { float dd = AP(w < AP(300.0f) ? 62.0f : 76.0f), cw = fminf(dd + AP(26.0f), w * 0.31f), bl = dd + AP(46.0f);
    if (d) {
      acTime(j, 0, x + cw * 0.5f, y, dd, cw, esc);
      acTime(j, 1, x + w - cw * 0.5f, y, dd, cw, esc);
      acMeio(j, x + w * 0.5f, y + bl * 0.5f - AP(4.0f), w - 2.0f * cw - AP(10.0f), esc, clip, agora);
    }
    y += bl; }
  if (temBarra) y += AP(12.0f) + acBarra(j, x + w * 0.5f, y + AP(12.0f), fminf(AP(236.0f), w), c1, c2, d);
  if (temPer) y += AP(12.0f) + acParciais(j, (GfxRect){ x, y + AP(12.0f), w, 0 }, d);
  if (temLance) y += AP(8.0f) + acLance(j, (GfxRect){ x, y + AP(8.0f), w, 0 }, d);
  if (esc && !ag) {
    const char *t = i18n("Placares escondidos. As parciais e o último lance também.");
    float lin = AP(18.0f), n = ceilf((float)txt_linha_cru(TXT_G20M, t, 0, 0, 0, 255).w / w);
    if (n > 2.0f) n = 2.0f;
    if (d) {
      if (n <= 1.0f) { TxtLinha l = acTxt(TXT_G20M, t, 0, w); txt_desenhar(l, x + (w - l.w) * 0.5f, y + AP(14.0f)); }
      else txt_bloco_corta_cru(TXT_G20M, t, 169, 182, 198, x, y + AP(14.0f), w, lin, 1.0f, 2);
    }
    y += AP(14.0f) + n * lin;
  }
  if (ag && (j->casaForma[0] || j->foraForma[0])) {
    GfxRect q = { x, y + AP(14.0f), w, AP(60.0f) };
    if (d) {
      gfx_cor(q, AP(14.0f) / q.h, 0.02f, 0.03f, 0.05f, 0.45f);
      for (int sd = 0; sd < 2; sd++) {
        char k[64], f[16];
        TxtLinha a, b;
        acEstrelaForma(sd ? j->foraForma : j->casaForma, f, sizeof f);
        if (!f[0]) continue;
        idioma_maiusc(k, sizeof k, i18n("Últimos 5 jogos"));
        a = acTxt(TXT_V2_KBD18, k, 0, w * 0.5f - AP(18.0f)); b = acTxt(TXT_CB_22B, f, 1, 0);
        txt_desenhar(a, sd ? q.x + q.w - AP(14.0f) - a.w : q.x + AP(14.0f), q.y + AP(11.0f));
        txt_desenhar(b, sd ? q.x + q.w - AP(14.0f) - b.w : q.x + AP(14.0f), q.y + AP(31.0f));
      }
    }
    y += AP(14.0f) + q.h;
  }
  if (onde[0]) {
    if (d) { TxtLinha t = acTxt(TXT_G20M, onde, 0, w); txt_desenhar(t, x + (w - t.w) * 0.5f, y + AP(11.0f)); }
    y += AP(11.0f + 17.0f);
  }
  y += AP(14.0f);
  y += acBotoesHero(j, x, y, w, clip, d);
  return y + pad - r.y;
}

// --- live scores, highlights, coming up -----------------------------------------------
static void acAtVerVivo(int a, int b) { (void)a; (void)b; arTrocarAba(AR_ABA_VIVO); }
static void acLinhaTime(float x, float cy, float w, const char *n, const char *s, const char *l, const char *c, int claro) {
  TxtLinha t = acTxt(TXT_CB_22B, n, claro, w - AP(31.0f));
  arDesenharEscudo(x + AP(11.0f), cy, AP(22.0f), n, s, l, c);
  txt_desenhar(t, x + AP(31.0f), cy - t.h * 0.5f);
}
// Returns the height; `cabe` > 0 = the room of the column beside the featured game.
static float acVivos(float x, float y, float w, float cabe, const int *vivoIdx, int nVivo, GfxRect clip, int d) {
  int addVivo[8], nAdd = nVivo ? 0 : arAddonsAoVivo(addVivo, AR_VIVO_N), prox[AR_VIVO_N], nProx = 0;
  int esc = ajustes_arena_esconder_placar(), n, cols = cabe <= 0.0f && w >= AP(560.0f) ? 2 : 1, total = arena_contar_ao_vivo();
  float hT = AP(35.0f), h = AP(acLargo && !acBaixo ? 72.0f : acBaixo ? 62.0f : 66.0f), vao = AP(8.0f), cw = (w - vao * (float)(cols - 1)) / (float)cols;
  if (!nVivo && !nAdd)
    for (int p = 0; p < 3; p++)
      for (int i = 0; i < arNJogos && nProx < AR_VIVO_N; i++)
        if (arJogos[i].estado == AR_ST_AGENDADO && arPrioJ[i] == p && i != arHeroIdx) prox[nProx++] = i;
  n = nVivo ? nVivo : nAdd ? nAdd : nProx;
  if (cabe > 0.0f) while (n > 1 && hT + (float)n * (h + vao) - vao > cabe) n--;
  acVivoVis = nVivo || nAdd ? n : 0;
  if (!d) return hT + (n ? ceilf((float)n / (float)cols) * (h + vao) - vao : AP(26.0f));
  { char q[48], cab[64];
    float tx = x;
    TxtLinha t, c;
    // The two uppercase keys of the TV list, written as a title here.
    snprintf(cab, sizeof cab, "%s", nVivo ? i18n("Placares ao vivo") : nAdd ? i18n("AO VIVO NOS ADD-ONS") : nProx ? i18n("Próximos jogos") : i18n("Placares ao vivo"));
    if (nVivo || nAdd) { gfx_cor((GfxRect){ x, y + AP(8.0f), AP(8.0f), AP(8.0f) }, 0.5f, 1.0f, 0.35f, 0.37f, 1.0f); tx += AP(15.0f); }
    snprintf(q, sizeof q, i18n("%d jogos"), total);
    c = acTxt(TXT_G20M, nVivo && total > 1 ? q : "", 0, 0);
    t = acTxt(TXT_G28B, cab, 1, 0);
    if (tx + t.w > x + w - c.w - AP(24.0f)) t = acTxt(TXT_CB_24B, cab, 1, x + w - tx - c.w - AP(24.0f));
    txt_desenhar(t, tx, y + AP(12.0f) - t.h * 0.5f);
    if (c.w > 0) {
      GfxRect r = { x + w - c.w - AP(14.0f), y, c.w + AP(14.0f), AP(24.0f) };
      txt_desenhar(c, r.x, y + AP(12.0f) - c.h * 0.5f);
      gfx_icone((GfxRect){ x + w - AP(12.0f), y + AP(6.0f), AP(12.0f), AP(12.0f) }, "aj_chevron-right", 0.66f, 0.71f, 0.78f, 0.9f);
      acAlvo(r, clip, NULL, acAtVerVivo, 0, 0);
    } }
  if (!n) { TxtLinha t = acTxt(TXT_CB_22M, i18n("Sem placares ao vivo agora"), 0, w); txt_desenhar(t, x, y + hT); }
  for (int i = 0; i < n; i++) {
    GfxRect r = { x + (cw + vao) * (float)(i % cols), y + hT + (h + vao) * (float)(i / cols), cw, h };
    int foco = arZona == AR_ZONA_VIVO && arFocoVivo == i && !nProx;
    float ix = r.x + AP(14.0f), c0 = r.y + h * 0.5f - AP(12.5f), c1 = r.y + h * 0.5f + AP(12.5f), fim = r.x + r.w - AP(14.0f), xk;
    if (r.y > acH || r.y + r.h < clip.y) continue;
    acVidro(r, AP(18.0f), foco ? 1.0f : 0.0f);
    if (nAdd) {
      const JgJogo *a = &lista[addVivo[i]];
      TxtLinha tk = txt_linha_corta_cru(TXT_G20B, a->statusTxt[0] ? a->statusTxt : i18n("AO VIVO"), 255, 130, 131, 255, w * 0.34f);
      TxtLinha tt = acTxt(TXT_CB_22B, a->titulo, 1, fim - tk.w - AP(10.0f) - ix), tl = acTxt(TXT_G20M, a->liga, 0, fim - tk.w - AP(10.0f) - ix);
      txt_desenhar(tk, fim - tk.w, r.y + (h - tk.h) * 0.5f);
      txt_desenhar(tt, ix, c0 - tt.h * 0.5f); txt_desenhar(tl, ix, c1 - tl.h * 0.5f);
      acAlvo(r, clip, arFcVivo, arAtAddVivo, i, a->id);
      continue;
    }
    { int gi = nVivo ? vivoIdx[i] : prox[i];
      const ArJogo *g = &arJogos[gi];
      if (!nVivo) {
        char hora[40];
        TxtLinha th;
        arHoraCurta(g->inicio, hora, sizeof hora);
        th = txt_linha_cru(TXT_G20B, hora, 61, 220, 151, 255);
        txt_desenhar(th, fim - th.w, r.y + (h - th.h) * 0.5f);
        xk = fim - th.w - AP(12.0f);
        acAlvo(r, clip, NULL, arAtJogo, i, gi);
      } else {
        // "5:03 - 3rd" in two lines, "Halftime" in one; the scores in a column of their own.
        char k1[32], pc[20], pf[20];
        const char *rel = g->relogio[0] ? g->relogio : i18n("AO VIVO"), *sep = strstr(rel, " - ");
        int salto = 3;
        TxtLinha a, b = { 0 }, sa, sb;
        float wk;
        if (!sep && w < AP(300.0f) && strlen(rel) > 8 && (sep = strrchr(rel, ' '))) salto = 1;   // "End of 1st": room for the names
        snprintf(k1, sizeof k1, "%.*s", sep ? (int)(sep - rel) : 31, rel);
        a = txt_linha_corta_cru(TXT_CB_22B, k1, 255, 130, 131, 255, AP(84.0f));
        if (sep) b = txt_linha_corta_cru(TXT_G20M, sep + salto, 255, 130, 131, 255, AP(84.0f));
        wk = fmaxf(AP(46.0f), (float)(a.w > b.w ? a.w : b.w));
        txt_desenhar(a, fim - a.w, sep ? c0 - a.h * 0.5f + AP(2.0f) : r.y + (h - a.h) * 0.5f);
        if (sep) txt_desenhar(b, fim - b.w, c1 - b.h * 0.5f - AP(2.0f));
        xk = fim - wk - AP(14.0f);
        ar_mascarar_placar(esc, g->casaPlacar, pc, sizeof pc); ar_mascarar_placar(esc, g->foraPlacar, pf, sizeof pf);
        sa = acTxt(TXT_G26B, esc ? "\xe2\x80\x93" : pc, 1, 0); sb = acTxt(TXT_G26B, esc ? "\xe2\x80\x93" : pf, 0, 0);
        txt_desenhar(sa, xk - sa.w, c0 - sa.h * 0.5f); txt_desenhar(sb, xk - sb.w, c1 - sb.h * 0.5f);
        xk -= (float)(sa.w > sb.w ? sa.w : sb.w) + AP(8.0f);
        acAlvo(r, clip, arFcVivo, arFixarHero, i, gi);
      }
      acLinhaTime(ix, c0, xk - ix, g->casa, g->casaSigla, g->casaLogo, g->casaCor, 1);
      acLinhaTime(ix, c1, xk - ix, g->fora, g->foraSigla, g->foraLogo, g->foraCor, 0); }
  }
  return hT + ceilf((float)n / (float)cols) * (h + vao) - vao;
}
static float acDestCw(void) {   // the Stadium on a wide screen: four cards fill the row
  float todos = (acXf - acX0 - AP(10.0f) * 3.0f) * 0.25f;
  return ajustes_arena_design() == 1 && acLargo && arNDest >= 4 ? fmaxf(AP(228.0f), fminf(todos, AP(300.0f))) : AP(228.0f);
}
static float acDestH(void) { return arNDest ? AP(35.0f + 60.0f) + acDestCw() * 128.0f / 228.0f : 0.0f; }
static void acDest(float x, float y, float w, GfxRect clip, Uint32 agora) {
  float cw = acDestCw(), th = cw * 128.0f / 228.0f, ch = th + AP(60.0f), vao = AP(10.0f), tot = (cw + vao) * (float)arNDest - vao;
  float rol = arRolarX[AR_FX_DEST] / acQ, yc = y + AP(35.0f), y0, y1;
  { TxtLinha t = acTxt(TXT_G28B, i18n("Destaques agora"), 1, w), s;
    txt_desenhar(t, x, y + AP(12.0f) - t.h * 0.5f);
    if (w - t.w > AP(90.0f)) { s = acTxt(TXT_G20M, i18n("Da ESPN · jogos de hoje"), 0, w - t.w - AP(10.0f)); txt_desenhar(s, x + t.w + AP(10.0f), y + AP(13.0f) - s.h * 0.5f); } }
  if (!arLivreX[AR_FX_DEST] && arZona == AR_ZONA_DEST) {
    float a = (cw + vao) * (float)arFocoDest;
    if (a + cw - rol > w) rol = a + cw - w;
    if (a < rol) rol = a;
  }
  rol = fmaxf(0.0f, fminf(rol, tot - w));
  arRolarX[AR_FX_DEST] = rol * acQ;
  arFxY[AR_FX_DEST] = yc * acQ; arFxH[AR_FX_DEST] = ch * acQ; arFxX0[AR_FX_DEST] = x * acQ; arFxX1[AR_FX_DEST] = (x + w) * acQ;
  y0 = fmaxf(clip.y, yc - 6.0f); y1 = fminf(clip.y + clip.h, yc + ch + 6.0f);
  if (y1 <= y0) return;
  { GfxRect c2 = { x - 6.0f, y0, w + 12.0f + (acXf + AP(16.0f) >= acW ? AP(16.0f) : 0.0f), y1 - y0 };   // to the edge of the screen
    gfx_recorte(c2.x, c2.y, c2.w, c2.h);
    for (int i = 0; i < arNDest; i++) {
      const ArClipe *c = &arDest[i];
      GfxRect r = { x + (cw + vao) * (float)i - rol, yc, cw, ch };
      int buscando = arDestPedido[0] && !strcmp(arDestPedido, c->id);
      GLuint tex;
      char tag[48];
      if (r.x > c2.x + c2.w || r.x + r.w < c2.x) continue;
      tex = c->thumb[0] ? tex_obter_larg(c->thumb, cw) : 0;
      acVidro(r, AP(18.0f), 0.0f);
      if (tex) gfx_rect((GfxRect){ r.x, r.y, cw, th }, tex, GFX_CARD, 0, 0, 0, AP(18.0f) / th, 1, 1, 1, 1.0f);
      else gfx_cor((GfxRect){ r.x, r.y, cw, th }, AP(18.0f) / th, 0.11f, 0.16f, 0.24f, 1.0f);
      arTagClipe(c, tag, sizeof tag);
      if (tag[0]) {
        TxtLinha t = acTxt(TXT_V2_KBD18, tag, 1, cw - AP(30.0f));
        gfx_cor((GfxRect){ r.x + AP(9.0f), r.y + AP(9.0f), t.w + AP(14.0f), AP(21.0f) }, 0.33f, 0.02f, 0.03f, 0.05f, 0.76f);
        txt_desenhar(t, r.x + AP(16.0f), r.y + AP(19.5f) - t.h * 0.5f);
      }
      { float px = r.x + cw * 0.5f, py = r.y + th * 0.5f, m = AP(22.0f), q = AP(9.0f);
        gfx_cor((GfxRect){ px - m, py - m, 2.0f * m, 2.0f * m }, 0.5f, 0.02f, 0.03f, 0.05f, buscando ? 0.85f : 0.60f);
        if (buscando) gfx_arco((GfxRect){ px - AP(13.0f), py - AP(13.0f), AP(26.0f), AP(26.0f) }, 3.0f, (float)(agora % 1000u) / 1000.0f, 0.3f, 1, 1, 1, 1.0f);
        else gfx_icone((GfxRect){ px - q, py - q, 2.0f * q, 2.0f * q }, "aj_play", 1, 1, 1, 1); }
      txt_bloco_corta_cru(TXT_CB_22B, c->titulo, 244, 247, 251, r.x + AP(13.0f), r.y + th + AP(10.0f), cw - AP(26.0f), AP(19.0f), 1.0f, 2);
      if (arZona == AR_ZONA_DEST && arFocoDest == i) gfx_anel(r, AP(18.0f) / r.h, 3.0f, 1, 1, 1, 0.85f);
      acAlvo(r, c2, arFcDest, arAtDest, i, 0);
    } }
  gfx_recorte(clip.x, clip.y, clip.w, clip.h);
}
static float acProxH(int n, int ns, int cols) {
  return AP(47.0f) + (ns ? AP(52.0f) : 0.0f) + (n ? ceilf((float)n / (float)cols) * AP(75.0f) : AP(24.0f));
}
static void acProx(float x, float y, float w, int cols, const int *idx, int n, const ArSeguido *segs, int ns, GfxRect clip, Uint32 agora) {
  float vao = AP(9.0f), h = AP(66.0f), cw = (w - vao * (float)(cols - 1)) / (float)cols;
  { char ed[80];
    GfxRect r = { 0, y, 0, AP(36.0f) };
    TxtLinha t;
    snprintf(ed, sizeof ed, "+ %s", i18n("Seguir times"));
    r.w = fminf((float)txt_linha_cru(TXT_G20B, ed, 0, 0, 0, 255).w + AP(26.0f), w * 0.5f); r.x = x + w - r.w;
    t = acTxt(TXT_G28B, i18n("Próximos dos seus times"), 1, 0);
    if (t.w > r.x - x - AP(10.0f)) t = acTxt(TXT_CB_22B, i18n("Próximos dos seus times"), 1, r.x - x - AP(10.0f));
    txt_desenhar(t, x, y + (r.h - t.h) * 0.5f);
    acPil(r, NULL, ed, TXT_G20B, AC_P_LIGADA, arZona == AR_ZONA_PROX && arFocoProx >= n);
    acAlvo(r, clip, arFcProx, arAtProx, n, -1); }
  y += AP(47.0f);
  arFxH[AR_FX_SEGS] = 0.0f;
  if (ns) {
    const char *rot[AR_SEG_N];
    for (int i = 0; i < ns; i++) rot[i] = segs[i].nome;
    if (y >= clip.y && y < clip.y + clip.h) {   // the row has a clip of its own: only whole, under the header
      int foco = arZona == AR_ZONA_SEGS ? arFocoSeg : -1;
      acTira(AR_FX_SEGS, x, y, x + w, ns, rot, NULL, NULL, -1, foco, foco >= 0 ? foco : 0, -1, agora, arFcSeg, arAtTimeHubSeg);
      gfx_recorte(clip.x, clip.y, clip.w, clip.h);
    }
    y += AP(52.0f);
  }
  if (!n) { TxtLinha t = acTxt(TXT_CB_22M, i18n("Nenhum jogo nesta aba agora."), 0, w); txt_desenhar(t, x, y); }
  for (int i = 0; i < n; i++) {
    const ArJogo *g = &arProxJ[idx[i]];
    GfxRect r = { x + (cw + vao) * (float)(i % cols), y + (h + vao) * (float)(i / cols), cw, h };
    GfxRect s = { r.x + r.w - AP(56.0f), r.y + AP(11.0f), AP(44.0f), AP(44.0f) };
    int lemb = arena_lembrete_ativo(g->id, NULL);
    float tx = r.x + AP(12.0f + 34.0f + 25.0f + 12.0f), tw = s.x - AP(8.0f) - tx;
    char t[180], q[48];
    TxtLinha a, b, c;
    if (r.y > acH || r.y + r.h < clip.y) continue;
    acVidro(r, AP(18.0f), arZona == AR_ZONA_PROX && arFocoProx == i ? 1.0f : 0.0f);
    arDesenharEscudo(r.x + AP(12.0f + 17.0f), r.y + h * 0.5f, AP(34.0f), g->casa, g->casaSigla, g->casaLogo, g->casaCor);
    arDesenharEscudo(r.x + AP(12.0f + 17.0f + 25.0f), r.y + h * 0.5f, AP(34.0f), g->fora, g->foraSigla, g->foraLogo, g->foraCor);
    snprintf(t, sizeof t, "%s \xe2\x80\x93 %s", g->casa, g->fora);
    arHoraCurta(g->inicio, q, sizeof q);
    a = acTxt(TXT_CB_24B, t, 1, 0);
    if (a.w > tw) a = acTxt(TXT_G20B, t, 1, tw);
    b = txt_linha_corta_cru(TXT_G20M, q, 61, 220, 151, 255, tw);
    txt_desenhar(a, tx, r.y + h * 0.5f - AP(10.0f) - a.h * 0.5f);
    txt_desenhar(b, tx, r.y + h * 0.5f + AP(11.0f) - b.h * 0.5f);
    if (tw - b.w > AP(40.0f)) { snprintf(t, sizeof t, " \xc2\xb7 %s", g->liga); c = acTxt(TXT_G20M, t, 0, tw - b.w); txt_desenhar(c, tx + b.w, r.y + h * 0.5f + AP(11.0f) - c.h * 0.5f); }
    acAlvo(r, clip, arFcProx, arAtProxAbrir, i, idx[i]);
    acPil(s, lemb ? "aj_bell-ring" : "aj_bell", NULL, TXT_CB_22B, lemb ? AC_P_CHEIA : AC_P_VIDRO, 0);
    acAlvo(s, clip, arFcProx, arAtProxSino, i, idx[i]);
  }
}

static void acMinha(Uint32 agora, float topoY) {
  float fora = gfx_escala(), topo, rol, w, hW, hH, vH, yD, yP, pH, fim, vao = AP(24.0f);
  int vivoIdx[8], nVivo = arColetarAoVivo(vivoIdx, AR_VIVO_N), proxIdx[8], nProx = arColetarProximos(proxIdx, AR_PROX_N);
  int tem = arHeroIdx >= 0 && arHeroIdx < arNJogos, cols, ns;
  ArSeguido segs[AR_SEG_N];
  GfxRect clip, hr;
  acMedir(fora);
  gfx_escala_sair(acE());
  topo = topoY / acQ; rol = arRolarY / acQ; w = acXf - acX0;
  ns = arena_seguidos(segs, AR_SEG_N);
  if (ns > AR_SEG_N) ns = AR_SEG_N;
  cols = w >= AP(560.0f) ? 2 : 1;
  clip = (GfxRect){ acX0 - 8.0f, topo - 6.0f, w + 16.0f, acH - topo + 6.0f };
  hW = acLargo ? floorf(w * 0.625f) : w;
  hH = tem ? acHero((GfxRect){ acX0, 0, hW, 0 }, clip, agora, 0) : AP(150.0f);
  if (acLargo) hH = fmaxf(hH, acFimY - topo);
  if (acLargo) { vH = hH; yD = topo + hH + vao; }
  else { vH = acVivos(0, 0, w, 0.0f, vivoIdx, nVivo, clip, 0); yD = topo + hH + vao + vH + vao; }
  yP = yD + (arNDest ? acDestH() + vao : 0.0f);
  pH = acProxH(nProx, ns, cols);
  fim = yP + pH + AP(8.0f);
  { float f0 = topo, f1 = topo + 1.0f, yV = acLargo ? topo : topo + hH + vao, hv = AP(74.0f), yC = yP + AP(47.0f) + (ns ? AP(52.0f) : 0.0f);
    if (arZona == AR_ZONA_HERO) f1 = topo + hH;
    else if (arZona == AR_ZONA_VIVO && !acLargo) { f0 = yV + AP(35.0f) + (float)(arFocoVivo / cols) * hv; f1 = f0 + hv; }
    else if (arZona == AR_ZONA_DEST) { f0 = yD; f1 = yD + acDestH(); }
    else if (arZona == AR_ZONA_SEGS) { f0 = yP; f1 = yP + AP(95.0f); }
    else if (arZona == AR_ZONA_PROX) {
      if (arFocoProx >= nProx) { f0 = yP; f1 = yP + AP(47.0f); }
      else { f0 = yC + (float)(arFocoProx / cols) * AP(75.0f); f1 = f0 + AP(66.0f); }
    }
    arRolagem(&rol, arLivreY, f0, f1, topo, acFimY, fim);
    arRolarY = rol * acQ; }
  gfx_recorte(clip.x, clip.y, clip.w, clip.h);
  hr = (GfxRect){ acX0, topo - rol, hW, hH };
  if (tem) { if (hr.y + hr.h > clip.y) acHero(hr, clip, agora, 1); }
  else {
    const char *msg = arena_carregando() ? i18n("Carregando placares da Arena…") : i18n("Nenhum jogo ao vivo agora. Abra Add-ons ou Agenda.");
    gfx_cor(hr, AP(26.0f) / hr.h, 0.043f, 0.063f, 0.125f, 0.96f);
    gfx_anel(hr, AP(26.0f) / hr.h, 1.5f, 1.0f, 1.0f, 1.0f, 0.18f);
    txt_bloco_corta_cru(TXT_CB_24M, msg, 201, 212, 225, hr.x + AP(18.0f), hr.y + hr.h * 0.5f - AP(22.0f), hr.w - AP(36.0f), AP(22.0f), 1.0f, 3);
    arHeroNBot = acNBot = 0;
  }
  if (acLargo) acVivos(acX0 + hW + AP(14.0f), topo - rol, w - hW - AP(14.0f), hH, vivoIdx, nVivo, clip, 1);
  else acVivos(acX0, topo + hH + vao - rol, w, 0.0f, vivoIdx, nVivo, clip, 1);
  arFxH[AR_FX_DEST] = 0.0f;
  if (arNDest) acDest(acX0, yD - rol, w, clip, agora);
  acProx(acX0, yP - rol, w, cols, proxIdx, nProx, segs, ns, clip, agora);
  gfx_sem_recorte();
  gfx_escala_sair(fora);
}
