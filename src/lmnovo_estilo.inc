// LEGACYMUSIC V3: Player style (live, with the song that plays), What to show and Rotate.
//
// The previews are the player itself, drawn small in a target of its own: what is chosen here is
// exactly what one gets. Nothing is saved before "Use this".

static int esE, esD, esM;            // style, record and machine being tried
static float esPw;                   // how wide the one in the middle is
static float esX;                    // the one in the middle, sliding
static float esChips[2], esArr;         // a phone: the chips walked, the finger on the preview
static GfxMini miA, miL[LMV_ESTILOS], miG[3];
static Uint32 miEm[LMV_ESTILOS], miAEm; static int miPodre, miGFeito, miVez[LMV_ESTILOS];
static float mRol, mAlvo, mMax;   // the list of a menu (lmnovo_acoes.inc)
static Uint32 giroAte;   // "Can you read this?": what to go back to, and when

static const char *estNome(int e) {
  switch (e) { case LMV_CAPA: return i18n("Capa"); case LMV_VINIL: return i18n("Vinil"); case LMV_FIGURA: return i18n("Disco ilustrado"); case LMV_POSTER: return i18n("Pôster");
    case LMV_FOTO: return i18n("Foto inteira"); case LMV_FITA: return i18n("Fita cassete"); case LMV_CAIXA: return i18n("Alto-falante"); case LMV_TELE: return i18n("Televisão antiga"); default: return i18n("Hardware"); }
}
static const char *maqNome(int m) { return m == 0 ? i18n("Toca-fitas") : m == 1 ? i18n("Gravador de rolo") : m == 2 ? i18n("Toca-discos") : i18n("Rádio portátil"); }
static void folhaAbrir(int qual) {
  if (!curTem) return;
  if (ov == OV_NADA) focoFora = foco;
  ov = qual; fase++; okEm = 0; mRol = mAlvo = 0.0f; esArr = 0.0f;
  esE = lmvisual_estilo(); esD = lmvisual_disco(); esM = maqAgora(); esX = (float)esE;
  miPodre = 1; miGFeito = 0; miAEm = 0; memset(miEm, 0, sizeof miEm); memset(miVez, 0, sizeof miVez);
  foco = qual == OV_ESTILO ? S_EST + esE : qual == OV_MOSTRAR ? W_LETRA : qual == OV_PRIMEIRO ? V_CARD + ajustes_lm_versao() : qual == OV_ENCAIXE ? E_PRONTO : cel() ? R_CEL + lmvisual()->cel : R_TV + lmvisual()->tv;
}
static void miniLivre(void) { gfx_mini_liberar(&miA); for (int i = 0; i < LMV_ESTILOS; i++) gfx_mini_liberar(&miL[i]); for (int i = 0; i < 3; i++) gfx_mini_liberar(&miG[i]); }
static void folhaFechar(void) { ov = OV_NADA; foco = focoFora; fase++; okEm = 0; miniLivre(); }
static void estiloUsar(void) {
  if (esE == LMV_VINIL && esD != lmvisual_disco()) lmvisual_disco_por(esD);
  if (esE == LMV_MAQUINA && esM != ajustes_lm_maquina()) ajustes_lm_definir_maquina(esM);
  if (esE != lmvisual_estilo()) lmvisual_estilo_por(esE);
  folhaFechar();
}

// --- the small pictures -----------------------------------------------------------------------------
static int previa(GfxMini *m, int larguraPx, float cw, float ch, int pe, float un, int est, int espelho) {
  typeof(tela_) t0 = tela_;
  float u0 = U, bx = barX, bw = barW;
  int n0 = nIt, f0 = foco, s0 = semAlvo;
  if (gfx_mini_ativo() || !gfx_mini_alvo(m, larguraPx, (int)((float)larguraPx * ch / cw + 0.5f))) return 0;
  pv_.on = 1 + espelho; pv_.est = est; pv_.disco = esD; pv_.maq = esM;
  semAlvo = 1; foco = -1;
  gfx_mini_comecar(m, 0, 0, (float)larguraPx / cw);
  tela_.on = 1; tela_.pe = pe; tela_.w = cw; tela_.h = ch; U = un;
  telaToca();
  gfx_mini_terminar();
  tela_ = t0; U = u0; pv_.on = 0; semAlvo = s0; foco = f0; nIt = n0; barX = bx; barW = bw;
  return 1;
}
static float miPx(float w, int lim) { float p = w * laEsc() * gfx_px_por_unidade(); return p > (float)lim ? (float)lim : p < 64.0f ? 64.0f : p; }
static void folhaPrevias(float w0, float wl) {   // before the page: a target cannot be drawn inside another
  int pe = retr(), fraca = simples();
  if (ov == OV_ESTILO || (ov == OV_MOSTRAR && !cel())) {
    { if (previa(&miA, (int)miPx(w0, fraca ? 640 : 1280), LW, LH, pe, U, ov == OV_ESTILO ? esE : lmvisual_estilo(), lmvisual()->tv == LMV_LADO_DIR && !cel())) miAEm = agoraT ? agoraT : 1u; miPodre = 0; }
  }
  if (ov == OV_ESTILO) {   // the others: on a weak box a few times (their pictures arrive late) and no more, so nothing stumbles
    int q = -1;
    static char de[64];
    if (strcmp(de, curIt.id)) { snprintf(de, sizeof de, "%s", curIt.id); memset(miVez, 0, sizeof miVez); }
    for (int d = 1; d < 3 && q < 0; d++) for (int s = -1; s < 2; s += 2) { int i = esE + s * d; if (i >= 0 && i < LMV_ESTILOS && (!miEm[i] || (d == 1 && agoraT - miEm[i] > 1600u && (!fraca || miVez[i] < 3)))) { q = i; break; } }
    if (q >= 0 && previa(&miL[q], (int)miPx(wl, 560), LW, LH, pe, U, q, lmvisual()->tv == LMV_LADO_DIR && !cel())) { miEm[q] = agoraT ? agoraT : 1u; if (miVez[q] < 100) miVez[q]++; }
  }
  if (ov == OV_GIRAR && !cel() && (miGFeito < 3 || (miGFeito < 40 && agoraT - miAEm > 400u))) {   // the covers may still be on their way: again a few times
    int k = miGFeito % 3;
    if (k < 2) previa(&miG[k], (int)miPx(X(230), 480), NV_LAYOUT_REAL_W, NV_LAYOUT_REAL_H, 0, 1.5f, lmvisual_estilo(), k);
    else previa(&miG[2], (int)miPx(X(130), 320), NV_LAYOUT_REAL_H, NV_LAYOUT_REAL_W, 1, NV_LAYOUT_REAL_H / 430.0f, lmvisual_estilo(), 0);
    if (++miGFeito % 3 == 0) miAEm = agoraT;
  }
}
static void miniDes(const GfxMini *m, GfxRect r, float raio, float escuro, int aro) {
  if (!simples()) gfx_rect((GfxRect){ r.x - X(24), r.y - X(4), r.w + X(48), r.h + X(44) }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.12f, 0, 0, 0, 0.5f);
  if (m->tex) gfx_mini_desenhar(m, r, X(raio), 1.0f); else gfx_cor(r, X(raio) / r.h, pal.baixo[0] + 0.05f, pal.baixo[1] + 0.05f, pal.baixo[2] + 0.05f, 1);
  if (escuro > 0.0f) gfx_cor(r, X(raio) / r.h, 0, 0, 0, escuro);
  if (aro) gfx_anel_fora(r, X(raio) / r.h, X(1.0f), X(3.4f), 1, 1, 1, 1); else gfx_vidro_aro(r, X(raio) / r.h, 1.4f, 1, 1, 1, 0.14f);
}

// --- Player style ----------------------------------------------------------------------------------------
static float chip(int id, float x, float y, float h, const char *s, int on, float px, int medir) {
  TxtEstilo e = E(px, 1);
  float w = larg(e, s) + X(px * 2.3f);
  int f = emFoco(id);
  GfxRect r = { x, y, w, X(h) };
  if (medir || x + w < 0.0f || x > LW) return w;
  if (on || f) gfx_cor(r, 0.5f, 1, 1, 1, 1); else { gfx_cor(r, 0.5f, 1, 1, 1, 0.10f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.17f); }
  if (f) gfx_anel_fora(r, 0.5f, X(2.2f), X(2.4f), 1, 1, 1, 1);
  TT(e, s, x + w * 0.5f, y + (X(h) - altE(e)) * 0.5f, w - X(px), on || f ? CP : CW, 1.0f, 1);
  item(id, r);
  return w;
}
static float chips(float y, int id0, int n, int sel, const char *(*nome)(int), float h, float px, float g, float *anda) {   // centred; a phone walks them, a TV breaks them in two rows
  float w[LMV_ESTILOS], tot = 0.0f, x, lim = LW - X(retr() ? 32 : 112);
  while (px > 11.0f) { tot = -X(g); for (int i = 0; i < n; i++) { w[i] = chip(0, 0, 0, h, nome(i), 0, px, 1); tot += w[i] + X(g); } if (tot <= lim || retr()) break; px -= 0.5f; }
  if (retr() && tot > lim) {
    float c = 0.0f;
    for (int i = 0; i < sel; i++) c += w[i] + X(g);
    c = c + w[sel] * 0.5f - LW * 0.5f;
    *anda += (c - *anda) * (animRed() ? 1.0f : 0.22f);
    x = -*anda;
  } else x = (LW - tot) * 0.5f;
  if (!retr() && tot > lim) {   // two rows
    float a = 0.0f, yy = y;
    int m = (n + 1) / 2;
    for (int l = 0; l < 2; l++) { int i0 = l ? m : 0, i1 = l ? n : m; a = -X(g); for (int i = i0; i < i1; i++) a += w[i] + X(g); x = (LW - a) * 0.5f; for (int i = i0; i < i1; i++) x += chip(id0 + i, x, yy, h, nome(i), i == sel, px, 0) + X(g); yy += X(h + 8); }
    return X(h * 2.0f + 8.0f);
  }
  for (int i = 0; i < n; i++) x += chip(id0 + i, x, y, h, nome(i), i == sel, px, 0) + X(g);
  return X(h);
}
static float discos(float y, float d) {   // the colour of the cover and the 16 finishes, in one row or in two
  float g = d * 0.38f, lim = LW - X(retr() ? 36 : 112);
  int por = 17;
  if (retr()) { d = fminf(d, lim / U / (9.0f * 1.38f - 0.38f)); g = d * 0.38f; por = 9; }   // always two rows on a phone
  while (por > 6 && !retr() && X((d + g) * (float)por - g) > lim) por = por > 9 ? 9 : por - 1;
  for (int i = 0; i < 17; i++) {
    int l = i / por, nl = l == 16 / por ? 17 - l * por : por, f = emFoco(S_DISCO + i);
    float x = (LW - X((d + g) * (float)nl - g)) * 0.5f + X((d + g) * (float)(i % por)) + X(d) * 0.5f, cy = y + X(d) * 0.5f + X(d + g) * (float)l, R = X(d) * 0.5f, k[3];
    if (i == 0) corViva(k, 0.52f); else { const LmsVinil *v = &LMS_VINIL[i - 1]; k[0] = v->r * 0.86f + v->gr * 0.10f; k[1] = v->g * 0.86f + v->gg * 0.10f; k[2] = v->b * 0.86f + v->gb * 0.10f; }
    if (i == 10) capaRedonda(x, cy, R); else { bola(x, cy, R, k, 1); if (i == 9 || i == 11 || i == 12) AR(i == 9 ? "disco_prisma" : i == 11 ? "disco_carbono" : "disco_prata", (GfxRect){ x - R / 0.8068f, cy - R / 0.8068f, R / 0.4034f, R / 0.4034f }); capaRedonda(x, cy, R * 0.40f); }
    AR(i == 9 || i == 11 || i == 12 ? "disco_rotulo" : "disco", (GfxRect){ x - R / 0.8068f, cy - R / 0.8068f, R / 0.4034f, R / 0.4034f });
    if (f) gfx_anel_fora((GfxRect){ x - R, cy - R, R * 2.0f, R * 2.0f }, 0.5f, X(2.4f), X(2.6f), 1, 1, 1, 1);
    if (i == esD) { float q = X(d * 0.40f); GfxRect c = { x + R * 0.30f, cy + R * 0.30f, q, q }; gfx_cor(c, 0.5f, 1, 1, 1, 1); ico("aj_check", c.x + q * 0.5f, c.y + q * 0.5f, q * 0.7f, CP, 1.0f); }
    item(S_DISCO + i, (GfxRect){ x - R, cy - R, R * 2.0f, R * 2.0f });
  }
  return X(d) + X(d + g) * (float)(16 / por);
}
static const char *estDiz(char *b, size_t n) {   // one line about what is in the middle
  if (esE == LMV_VINIL) { if (esD) snprintf(b, n, i18n("Disco: %s"), ajustes_lm_vinil_nome(esD - 1)); else snprintf(b, n, "%s", i18n("Disco: a cor da capa")); return b; }
  return esE == LMV_CAPA ? i18n("A capa em destaque") : esE == LMV_FIGURA ? i18n("A capa enche o disco todo") : esE == LMV_POSTER ? i18n("A capa impressa num pôster na parede") : esE == LMV_FOTO ? i18n("A capa enche a tela, com a linha do tempo em curva")
       : esE == LMV_FITA ? i18n("Uma fita com a capa no rótulo") : esE == LMV_CAIXA ? i18n("Um alto-falante com a capa no centro") : esE == LMV_TELE ? i18n("Uma televisão antiga, onde passa o vídeo oficial") : i18n("Escolha a máquina");
}
static void folhaEstilo(void) {
  int pe = retr();
  float W1 = LW / U, H1 = LH / U, ph, pw, pcx = LW * 0.5f, py, ty, lado, es = pe ? 1.06f : 0.60f;
  char b[160];
  ambiente();
  gfx_cor((GfxRect){ 0, 0, LW, LH }, 0, 0, 0, 0, 0.38f);
  ponteiro_alvo(0, 0, LW, LH, NULL, NULL, 0, 0);
  if (pe) { TxtEstilo t = cabe(22, 14, 1, i18n("Estilo do player"), LW - X(100)); alca(); ty = X(34); TT(t, i18n("Estilo do player"), LW * 0.5f, ty, LW - X(100), CW, 1.0f, 1); py = X(74); ph = LH - py - X(40 + 22 + 22 + 96 + 52 + 40); if (H1 < 700.0f) ph = LH - py - X(40 + 14 + 18 + 84 + 48 + 26); pw = ph * LW / LH; if (pw > LW * 0.70f) { pw = LW * 0.70f; ph = pw * LH / LW; } }
  else {
    float dir = ilha_limite_dir(X(H1 < 560.0f ? 14 : 30), X(H1 < 560.0f ? 58 : 74), X(20), LW - mD()), wU, wC, wM, th;   // clear of the clock
    TxtEstilo t = E(30, 1), s = E(14, 0);
    const char *sU = i18n("Usar este estilo"), *sC = i18n("Cancelar"), *sM = i18n("O que mostrar");
    int curto = H1 < 560.0f;
    if (curto) t = E(22, 1);
    wU = btL(44, sU, 14.5f); wC = btL(44, sC, 14.5f) - X(20); wM = btL(44, sM, 14.5f);
    ty = X(curto ? 14 : 30); if (wU + wC + wM + X(24) > LW * 0.62f) { wM = X(44); }
    dir -= wU; bt(S_USAR, dir, ty, 44, sU, "aj_check", 1, wU); dir -= wC + X(12); bt(S_CANC, dir, ty, 44, sC, NULL, 0, wC); dir -= wM + X(12); bt(S_MOSTRA, dir, ty, 44, wM > X(45) ? sM : NULL, "aj_list-checks", 0, wM);
    TT(t, i18n("Estilo do player"), X(56), ty, dir - X(76), CW, 1.0f, 0); th = altE(t);
    if (!curto) TT(s, i18n("Prévia ao vivo, com a música que toca agora"), X(56), ty + th + X(3), dir - X(76), CW, 0.72f, 0);
    py = X(curto ? 66 : 112); ph = LH - py - X(curto ? 16 + 38 + 58 : 34 + 42 + 24 + 74); pw = ph * LW / LH;
    if (pw > LW * 0.56f) { pw = LW * 0.56f; ph = pw * LH / LW; }
  }
  (void)W1;
  lado = pe ? pw * es : pw * 0.70f; esPw = lado;
  { static Uint32 em; float ms = (float)(agoraT - em); em = agoraT; esX += ((float)esE - esX) * (discoPara() ? 1.0f : 1.0f - expf(-fminf(ms, 50.0f) / 75.0f)); }   // by the clock: the same glide at 30 and at 60 pictures a second
  if (fabsf(esX - (float)esE) < 0.004f) esX = (float)esE;
  for (int cam = 2; cam >= 0; cam--) for (int i = 0; i < LMV_ESTILOS; i++) {
    float d = (float)i - esX + esArr / fmaxf(1.0f, lado), q = fabsf(d), k, w, h, cx;
    if ((int)(q + 0.5f) != cam || q > 2.4f) continue;
    k = q < 1.0f ? 1.0f - 0.32f * q : 0.68f - 0.17f * fminf(1.0f, q - 1.0f);
    w = pw * k; h = ph * k;
    cx = pcx + (d < 0 ? -1.0f : 1.0f) * (q < 1.0f ? lado * q * (pe ? 0.86f : 0.82f) : (pe ? lado * 0.86f * q : lado * 0.82f + pw * 0.20f * (q - 1.0f)));
    { GfxRect r = { cx - w * 0.5f, py + (ph - h) * 0.5f, w, h };
      miniDes(i == esE ? &miA : &miL[i], r, (pe ? 30 : 20) * k, fminf(0.62f, q * 0.42f), i == esE && q < 0.5f);
      if (cel() && i != esE) ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, ptAtiva, S_EST + i, fase); }
  }
  { float y = py + ph + X(pe ? 18 : H1 < 560.0f ? 12 : 22), g;
    y += chips(y, S_EST, LMV_ESTILOS, esE, estNome, pe ? 40 : 42, pe ? 14.5f : 14, 9, &esChips[0]) + X(pe ? 12 : 14);
    { TxtEstilo s = cabe(14, 11, 0, estDiz(b, sizeof b), LW - X(40)); if (H1 >= 560.0f || pe) { TT(s, estDiz(b, sizeof b), LW * 0.5f, y, LW - X(40), CW, 0.74f, 1); y += altE(s) + X(pe ? 10 : 12); } }
    g = LH - y - X(pe ? 78 : 14);
    if (esE == LMV_VINIL) discos(y, pe ? fminf(30, g / U * 0.40f) : fminf(34, g / U * (X(34 * 17 * 1.38f) > LW - X(112) ? 0.42f : 0.9f)));
    else if (esE == LMV_MAQUINA) { chips(y, S_MAQ, 4, esM, maqNome, 40, 14, 9, &esChips[1]); } }
  if (pe) {
    float x = X(16), w = LW - X(32), a = (w - X(20)) * 0.40f, y = LH - X(52) - X(H1 < 700.0f ? 14 : 24);
    bt(S_CANC, x, y, 52, i18n("Cancelar"), NULL, 0, a); bt(S_USAR, x + a + X(10), y, 52, i18n("Usar este estilo"), "aj_check", 1, w - a - X(10));
    redondo(S_MOSTRA, LW - X(16) - X(20), ty + X(13), 40, "aj_list-checks", 0);
  }
}

// --- What to show --------------------------------------------------------------------------------------------
static int mostraIds(int *v) { int n = 0; v[n++] = W_LETRA; v[n++] = W_2A; v[n++] = W_NUM; v[n++] = W_ETQ; if (lmvisual_estilo() == LMV_FOTO) v[n++] = W_MARCAS; if (cel()) v[n++] = W_VOL; v[n++] = W_GIRA; v[n++] = W_VEL; v[n++] = W_MOVE; return n; }
static void mostraAcao(int id) {
  LmVisual v = *lmvisual();
  switch (id) {
    case W_LETRA: v.letra = v.letra == 3 ? 1 : v.letra == 1 ? 0 : 3; break;
    case W_2A: lmvisual_segunda_por((lmvisual_segunda() + 1) % 3); return;
    case W_NUM: v.numeros = !v.numeros; break;
    case W_ETQ: v.etiqueta = !v.etiqueta; break;
    case W_MARCAS: v.marcas = !v.marcas; break;
    case W_VOL: v.volume = !v.volume; break;
    case W_GIRA: v.botaoGirar = !v.botaoGirar; break;
    case W_VEL: lmaddontela_abrir_giro(); return;
    case W_MOVE: lmaddontela_abrir_capa(); return;
    default: return;
  }
  lmvisual_por(&v);
}
static void liga(float dir, float cy, int on, int claro) {   // the switch of these pages
  GfxRect k = { dir - X(48), cy - X(14), X(48), X(28) };
  if (on) gfx_cor(k, 0.5f, 0.31f, 0.80f, 0.56f, 1); else if (claro) gfx_cor(k, 0.5f, 0, 0, 0, 0.22f); else gfx_cor(k, 0.5f, 1, 1, 1, 0.22f);
  gfx_cor((GfxRect){ on ? k.x + k.w - X(25) : k.x + X(3), k.y + X(3), X(22), X(22) }, 0.5f, 1, 1, 1, 1);
}
static void folhaMostrar(void) {
  int pe = retr(), ids[10], n = mostraIds(ids), s2 = lmvisual_segunda();
  const LmVisual *v = lmvisual();
  float x, y, w, h, lh, H1 = LH / U, cab = X(pe ? 74 : 88);
  ponteiro_alvo(0, 0, LW, LH, NULL, ptAtiva, I_VOLTAR, fase);
  if (pe) { gfx_cor((GfxRect){ 0, 0, LW, LH }, 0, 0, 0, 0, 0.30f); lh = X(H1 < 700.0f ? 52 : 60); h = fminf(LH - X(90), cab + lh * (float)n + X(24)); lh = fminf(lh, (h - cab - X(24)) / (float)n); w = LW; x = 0; y = LH - h; }
  else {
    float mw;
    lh = fminf(X(60), (LH - X(40) - cab - X(16)) / (float)n); w = fminf(X(484), LW * 0.48f); x = LW - w - X(26); h = cab + lh * (float)n + X(18); y = (LH - h) * 0.5f;
    if (!cel()) ambiente();   // a phone changes the page itself, behind
    gfx_cor((GfxRect){ 0, 0, LW, LH }, 0, 0, 0, 0, 0.34f);
    mw = x - X(56); if (!cel()) { GfxRect r = { X(28), 0, mw, mw * LH / LW }; r.y = (LH - r.h) * 0.5f; miniDes(&miA, r, 22, 0, 0); }
  }
  { GfxRect r = { x, y, w, h + (pe ? X(26) : 0.0f) }; float k = ra(r, 28);
    gfx_cor(r, k, pal.baixo[0] * 0.6f + 0.066f, pal.baixo[1] * 0.6f + 0.070f, pal.baixo[2] * 0.6f + 0.086f, 1.0f); gfx_vidro_aro(r, k, 1.4f, 1, 1, 1, 0.14f); }
  ponteiro_alvo(x, y, w, h, NULL, NULL, 0, 0);
  if (pe) gfx_cor((GfxRect){ LW * 0.5f - X(20), y + X(9), X(40), X(4) }, 0.5f, 1, 1, 1, 0.3f);
  TT(cabe(23, 15, 1, i18n("O que mostrar"), w - X(48)), i18n("O que mostrar"), x + X(22), y + X(pe ? 26 : 22), w - X(44), CW, 1.0f, 0);
  if (!pe) TT(cabe(13.5f, 10, 0, i18n("O player muda enquanto você escolhe"), w - X(48)), i18n("O player muda enquanto você escolhe"), x + X(22), y + X(54), w - X(44), CW, 0.66f, 0);
  for (int i = 0; i < n; i++) {
    GfxRect r = { x + X(12), y + cab + lh * (float)i, w - X(24), lh - X(2) };
    int f = emFoco(ids[i]), on = -1;
    float cy = r.y + r.h * 0.5f, dir = r.x + r.w - X(14), tx = r.x + X(50), lim, fundo_ = 0, ls;
    const char *ic = "", *t = "", *s = NULL, *val = NULL;
    Cor c = f ? CP : CW;
    switch (ids[i]) {
      case W_LETRA: ic = "aj_quote"; t = i18n("Letra no player"); s = i18n("Palavra por palavra, com a próxima linha"); val = v->letra == 3 ? i18n("Três linhas") : v->letra ? i18n("Uma linha") : i18n("Desligado"); break;
      case W_2A: ic = "aj_languages"; t = i18n("Segunda linha"); s = i18n("O que quer dizer, ou como se lê"); val = s2 == LMV_2A_SENTIDO ? i18n("Tradução") : s2 == LMV_2A_LEITURA ? i18n("Como se lê") : i18n("Desligado"); break;
      case W_NUM: ic = "aj_gauge"; t = i18n("Números do som"); s = i18n("Formato, bits, kHz, kbps, estéreo"); on = v->numeros; break;
      case W_ETQ: ic = "aj_gem"; t = i18n("Selo de qualidade"); s = "Hi-Res Lossless, Lossless"; on = v->etiqueta; break;
      case W_MARCAS: ic = "aj_activity"; t = i18n("Riscos na linha do tempo"); s = i18n("Só enfeite, na Foto inteira"); on = v->marcas; break;
      case W_VOL: ic = "aj_volume-2"; t = i18n("Barra de volume"); s = i18n("No telefone e no tablet"); on = v->volume; break;
      case W_VEL: ic = "aj_disc-3"; t = i18n("Velocidade do disco"); s = i18n("Também a fita e os carretéis"); val = lmaddontela_giro_nome(); break;
      case W_MOVE: ic = "aj_film"; t = i18n("Capa que se move"); s = i18n("A capa viva, o seu vídeo ou o clipe"); val = lmaddontela_capa_nome(); break;
      default: ic = "aj_rotate-cw"; t = i18n("Botão de girar"); on = v->botaoGirar; break;
    }
    if (f) gfx_cor(r, ra(r, 16), 1, 1, 1, 1);
    ico(ic, r.x + X(26), cy, X(21), c, 1.0f);
    if (on >= 0) { liga(dir, cy, on, f); dir -= X(62); }
    else { TxtEstilo ev = cabe(14.5f, 10.5f, 1, val, r.w * 0.36f); int up = s && lh > X(44) && larg(E(13, 0), s) > dir - X(32) - fminf(larg(ev, val), r.w * 0.36f) - tx; float vy = up ? cy - X(9) : cy; fundo_ = up ? dir : 0.0f; ico("aj_chevron-right", dir - X(7), vy, X(16), c, 0.6f); dir -= X(20); dir -= TT(ev, val, dir, vy - altE(ev) * 0.5f, r.w * 0.36f, c, 1.0f, 2) + X(12); }
    lim = ls = dir - tx;
    // The small line may run under the value when it would not fit beside it.
    if (fundo_ > 0.0f) ls = fundo_ - tx;
    { TxtEstilo e = cabe(15.5f, 11, 1, t, lim), q = s ? cabe(13, 10, 0, s, ls) : e; float ht = altE(e), hs = s && lh > X(44) ? altE(q) + X(1) : 0.0f, yy = cy - (ht + hs) * 0.5f;
      TT(e, t, tx, yy, lim, c, 1.0f, 0); if (hs > 0.0f) TT(q, s, tx, yy + ht + X(1), ls, c, 0.62f, 0); }
    item(ids[i], r);
  }
}

// --- Rotate -----------------------------------------------------------------------------------------------------
static void folhaGirar(void) {
  int pe = retr();
  if (cel()) {   // three ways to hold it
    static const char *const IC3[3] = { "aj_rotate-cw", "aj_smartphone", "aj_tv" };
    const char *t[3] = { i18n("Automático"), i18n("Em pé"), i18n("Deitado") }, *s[3] = { i18n("Segue o jeito que você segura"), i18n("Sempre em pé"), i18n("Sempre deitado") };
    float w = pe ? LW : fminf(X(430), LW - X(40)), x = pe ? 0.0f : (LW - w) * 0.5f, lh = X(62), cab = X(100), h = cab + lh * 3.0f + X(24), y = pe ? LH - h : fmaxf(X(8), (LH - h) * 0.5f);
    gfx_cor((GfxRect){ 0, 0, LW, LH }, 0, 0, 0, 0, 0.45f);
    ponteiro_alvo(0, 0, LW, LH, NULL, ptAtiva, I_VOLTAR, fase);
    { GfxRect r = { x, y, w, h + (pe ? X(26) : 0.0f) }; float k = ra(r, 28); gfx_cor(r, k, pal.baixo[0] * 0.6f + 0.066f, pal.baixo[1] * 0.6f + 0.070f, pal.baixo[2] * 0.6f + 0.086f, 1.0f); gfx_vidro_aro(r, k, 1.4f, 1, 1, 1, 0.14f); }
    ponteiro_alvo(x, y, w, h, NULL, NULL, 0, 0);
    TT(E(22, 1), i18n("Girar o player"), x + X(22), y + X(24), w - X(44), CW, 1.0f, 0);
    { const char *d = i18n("Só na LegacyMusic. O resto do app fica como está."); TT(cabe(13.5f, 10, 0, d, w - X(44)), d, x + X(22), y + X(58), w - X(44), CW, 0.66f, 0); }
    for (int i = 0; i < 3; i++) { GfxRect r = { x + X(12), y + cab + lh * (float)i, w - X(24), lh - X(6) }; int on = lmvisual()->cel == i; Cor c = on ? CP : CW; float cy = r.y + r.h * 0.5f;
      if (on) gfx_cor(r, ra(r, 16), 1, 1, 1, 1); else gfx_cor(r, ra(r, 16), 1, 1, 1, 0.07f);
      ico(IC3[i], r.x + X(26), cy, X(21), c, 1.0f); TT(E(15.5f, 1), t[i], r.x + X(52), cy - altE(E(15.5f, 1)), r.w - X(70), c, 1.0f, 0); TT(cabe(13, 10, 0, s[i], r.w - X(70)), s[i], r.x + X(52), cy + X(1), r.w - X(70), c, 0.66f, 0);
      item(R_CEL + i, r); }
    return;
  }
  { const char *t[4] = { i18n("Imagem à esquerda"), i18n("Imagem à direita"), i18n("Girado à direita"), i18n("Girado à esquerda") }, *s[4] = { i18n("O normal"), i18n("Espelhado"), i18n("TV pendurada em pé"), i18n("TV em pé, para o outro lado") };
    float g = X(retr() ? 14 : 22), m = X(retr() ? 20 : 56), w, h, y0, y; int col = retr() ? 2 : 4;
    const char *d = i18n("Só na LegacyMusic. O resto do app fica como está."), *n = i18n("Depois de girar, a tela pergunta se dá para ler e volta sozinha em 15 segundos.");
    ambiente(); gfx_cor((GfxRect){ 0, 0, LW, LH }, 0, 0, 0, 0, 0.30f);
    y = X(44); TT(E(30, 1), i18n("Girar o player"), m, y, LW - m * 2.0f, CW, 1.0f, 0); y += altE(E(30, 1)) + X(4);
    TT(cabe(14.5f, 11, 0, d, LW - m * 2.0f), d, m, y, LW - m * 2.0f, CW, 0.72f, 0); y0 = y + X(44);
    w = (LW - m * 2.0f - g * (float)(col - 1)) / (float)col; h = X(retr() ? 220 : 300);
    for (int i = 0; i < 4; i++) {
      GfxRect r = { m + (w + g) * (float)(i % col), y0 + (h + g) * (float)(i / col), w, h };
      int f = emFoco(R_TV + i), on = lmvisual()->tv == i;
      const GfxMini *q = &miG[i < 2 ? i : 2];
      float pw = i < 2 ? w - X(40) : X(retr() ? 74 : 98), ph = i < 2 ? pw * 9.0f / 16.0f : pw * 16.0f / 9.0f, cy = r.y + (h - X(74)) * 0.5f + X(4);
      GfxRect p = { r.x + (w - pw) * 0.5f, cy - ph * 0.5f, pw, ph };
      TxtEstilo e = cabe(17, 11, 1, t[i], w - X(20)), z = cabe(13.5f, 10, 0, s[i], w - X(20));
      gfx_cor(r, ra(r, 22), 1, 1, 1, on ? 0.24f : 0.10f); gfx_vidro_aro(r, ra(r, 22), 1.4f, 1, 1, 1, on ? 0.5f : 0.17f);
      if (f) gfx_anel_fora(r, ra(r, 22), X(2.4f), X(2.8f), 1, 1, 1, 1);
      gfx_cor((GfxRect){ p.x - X(5), p.y - X(5), p.w + X(10), p.h + X(10) }, X(12) / (p.h + X(10)), 0.05f, 0.055f, 0.065f, 1);
      if (q->tex) gfx_mini_desenhar(q, p, X(7), 1.0f);
      if (i > 1) { float sx = i == 2 ? p.x + p.w + X(12) : p.x - X(20); ico(i == 2 ? "aj_rotate-cw" : "aj_undo-2", sx + X(4), p.y + X(12), X(20), CW, 0.8f); }
      TT(e, t[i], r.x + w * 0.5f, r.y + h - X(66), w - X(20), CW, 1.0f, 1); TT(z, s[i], r.x + w * 0.5f, r.y + h - X(40), w - X(20), CW, 0.7f, 1);
      item(R_TV + i, r);
    }
    y = y0 + (h + g) * (float)(4 / col) + X(14);
    P(E(14.5f, 0), n, m, y, LW - m * 2.0f, (Cor){ 206, 210, 218 }, 3); }
}
static void ir(int t, const char *id, const char *tit);
static void girarTv(int k) {
  LmVisual v = *lmvisual();
  int antes = v.tv;
  folhaFechar();
  if (k == antes) return;
  if (k < LMV_GIRO_DIR) { v.tv = k; lmvisual_por(&v); return; }
  if (tl.t != T_TOCA && tl.t != T_LETRA && tl.t != T_FILA) ir(T_TOCA, NULL, NULL);   // the question is asked on a page that turns
  { lmvisual_provar(k, antes >= LMV_GIRO_DIR ? LMV_LADO_ESQ : antes); giroAte = SDL_GetTicks() + 15000u; ov = OV_LER; focoFora = foco; foco = S_FICA; fase++; }
}
static void lerResposta(int fica) {
  ov = OV_NADA; fase++; foco = focoFora; giroAte = 0;
  lmvisual_provado(fica);
}
static void folhaLer(void) {
  float w = fminf(X(360), LW - X(40)), h, x = (LW - w) * 0.5f, y, r_ = giroAte > agoraT ? (float)(giroAte - agoraT) / 1000.0f : 0.0f;
  char t[120];
  const char *q = i18n("Dá para ler assim?");
  TxtEstilo e = cabe(24, 15, 1, q, w - X(48)), s = E(14, 0);
  float hp;
  snprintf(t, sizeof t, i18n("Volta sozinho em %d s"), (int)ceilf(r_));
  hp = altP(s, t, w - X(48), 2);
  h = X(28) + altE(e) + X(8) + hp + X(22) + X(50) + X(10) + X(50) + X(24); y = (LH - h) * 0.5f;
  gfx_cor((GfxRect){ 0, 0, LW, LH }, 0, 0, 0, 0, 0.55f);
  { GfxRect r = { x, y, w, h }; float k = ra(r, 26); gfx_cor(r, k, pal.baixo[0] * 0.6f + 0.066f, pal.baixo[1] * 0.6f + 0.070f, pal.baixo[2] * 0.6f + 0.086f, 1.0f); gfx_vidro_aro(r, k, 1.4f, 1, 1, 1, 0.16f); }
  y += X(28); TT(e, q, LW * 0.5f, y, w - X(48), CW, 1.0f, 1); y += altE(e) + X(8);
  PC(s, t, LW * 0.5f, y, w - X(48), (Cor){ 210, 214, 222 }); y += hp + X(22);
  bt(S_FICA, x + X(24), y, 50, i18n("Sim, deixar assim"), "aj_check", 1, w - X(48)); y += X(60);
  bt(S_VOLTA, x + X(24), y, 50, i18n("Não, voltar"), NULL, 0, w - X(48));
}

// --- what the remote and the finger do in them --------------------------------------------------------------------
static int ehFolha(void) { return ov == OV_ESTILO || ov == OV_MOSTRAR || ov == OV_GIRAR || ov == OV_LER || ov == OV_PAIS || ov == OV_HIT || ov == OV_PRIMEIRO || ov == OV_ENCAIXE; }
static void folhaPrimeiro(void); static void folhaEncaixe(void); static int vsAtivar(int id);   // lmnovo_versao.inc
static void folhaPais(void);
static void folhaHit(void);
static int chPainelAtivar(int id);
static int rolar(const PonteiroRolagem *e);
static void folhaDesenhar(void) {
  nIt = 0; cy0 = 0; cy1 = LH;
  ponteiro_camada();
  ponteiro_rolagem(rolar);   // the sheet's own: the styles are swiped, the countries scroll
  if (ov == OV_ESTILO) folhaEstilo(); else if (ov == OV_MOSTRAR) folhaMostrar(); else if (ov == OV_GIRAR) folhaGirar(); else if (ov == OV_PAIS) folhaPais(); else if (ov == OV_HIT) folhaHit(); else if (ov == OV_PRIMEIRO) folhaPrimeiro(); else if (ov == OV_ENCAIXE) folhaEncaixe(); else folhaLer();
}
static void folhaMudou(int e) { if (e < 0 || e >= LMV_ESTILOS || e == esE) return; esE = e; miPodre = 1; }
static void folhaAtivar(int id) {
  if (ov == OV_LER) { if (id == S_FICA || id == S_VOLTA) lerResposta(id == S_FICA); return; }
  if (id == I_VOLTAR || id == S_CANC) { folhaFechar(); return; }
  if (chPainelAtivar(id) || vsAtivar(id)) return;
  if (id == S_USAR) { estiloUsar(); return; }
  if (id == S_MOSTRA) { int de = focoFora; estiloUsar(); folhaAbrir(OV_MOSTRAR); focoFora = de; return; }
  if (id >= S_EST && id < S_EST + LMV_ESTILOS) { if (cel()) folhaMudou(id - S_EST); else estiloUsar(); return; }
  if (id >= S_DISCO && id < S_DISCO + 17) { esD = id - S_DISCO; miPodre = 1; if (!cel()) estiloUsar(); return; }
  if (id >= S_MAQ && id < S_MAQ + 4) { esM = id - S_MAQ; miPodre = 1; if (!cel()) estiloUsar(); return; }
  if (id >= W_LETRA && id <= W_MOVE) { mostraAcao(id); miPodre = 1; return; }
  if (id >= R_TV && id < R_TV + 4) { girarTv(id - R_TV); return; }
  if (id >= R_CEL && id < R_CEL + 3) { LmVisual v = *lmvisual(); v.cel = id - R_CEL; lmvisual_por(&v); folhaFechar(); }
}
static void folhaTecla(SDL_Keycode k) {   // the arrows
  int c = foco >= S_EST && foco < S_EST + LMV_ESTILOS, o = (foco >= S_DISCO && foco < S_DISCO + 17) || (foco >= S_MAQ && foco < S_MAQ + 4), dx = (k == SDLK_RIGHT) - (k == SDLK_LEFT), f0 = foco;
  if (ov == OV_ESTILO) {
    if (c) {
      if (dx) { if (esE + dx >= 0 && esE + dx < LMV_ESTILOS) { folhaMudou(esE + dx); foco = S_EST + esE; } }
      else if (k == SDLK_UP) foco = retr() ? S_MOSTRA : S_USAR;
      else if (k == SDLK_DOWN) foco = esE == LMV_VINIL ? S_DISCO + esD : esE == LMV_MAQUINA ? S_MAQ + esM : retr() ? S_USAR : foco;
      return;
    }
    if (!o && k == SDLK_DOWN) { if (!retr() || foco == S_MOSTRA) foco = S_EST + esE; return; }   // upright, the two buttons are the last row
    if (dx) navegar(dx, 0); else navegar(0, k == SDLK_DOWN ? 1 : -1);
    if (foco >= S_EST && foco < S_EST + LMV_ESTILOS) foco = S_EST + esE;   // the row is entered where the preview is
    if (foco >= S_DISCO && foco < S_DISCO + 17) esD = foco - S_DISCO; else if (foco >= S_MAQ && foco < S_MAQ + 4) esM = foco - S_MAQ;
    if (foco != f0) miPodre = 1;
    return;
  }
  if (ov == OV_MOSTRAR && dx) { if (foco == W_LETRA || foco == W_2A) { mostraAcao(foco); if (dx < 0) mostraAcao(foco); } return; }
  if (ov == OV_PRIMEIRO && dx && foco == V_QUAL) { ajustes_lm_definir_clipe_qualidade((ajustes_lm_clipe_qualidade() + 4 + dx) % 4); lmus_versao_mudou(); return; }
  if (ov == OV_PRIMEIRO && dx && foco == V_SAIR) { vsAtivar(V_SAIR); return; }
  if (dx) navegar(dx, 0); else navegar(0, k == SDLK_DOWN ? 1 : -1);
}
