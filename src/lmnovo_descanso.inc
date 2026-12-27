// THE MUSIC SCREENSAVER: what the screen shows when nobody touches it and a song plays.
//
// The big thing of the player that was chosen (record, speaker, tape, machine...), moving with the
// song, the light of its cover, the time of day, the name, the words being sung and what comes
// next. No button. For the panel's sake nothing stays: every DM_CICLO_S all of it fades, and
// comes back on the other side. descanso.c says when; the hour and the date come from there.

#define DM_CICLO_S 75.0f
#define DM_TROCA_S 1.5f
static char dmHora[12], dmSuf[8], dmData[96];
static float dmIdade;

static void colunaDescanso(float x, float w, float fs, int arcoT) {
  static LtItem prox; static Uint32 proxEm; static int temProx;
  TxtEstilo eH = E(LH < X(560) ? 44 : 64, 1), eS = E(16, 1), eD = E(16, 0), eK = E(14, 1), eT = cabe(LH < X(560) ? 30 : 42, 22, 1, curIt.titulo, w), eA = E(20, 0), eP = E(15, 0);
  float hl, y, tot, wh, g = LH < X(560) ? 0.6f : 1.0f;
  char de[200];
  int nL;
  if (!proxEm || agoraT - proxEm > 900u) { proxEm = agoraT ? agoraT : 1u; temProx = lmus_a_seguir(&prox, 1) > 0; }
  for (nL = 3; ; nL -= 2) {   // a low screen gives up lines of the song first
    hl = nL > 0 ? letras(0, 0, w, fs, nL, 0, 1) : 0.0f;
    tot = altE(eH) + altE(eD) + X(34) * g + altE(eK) + X(6) + altE(eT) + X(4) + altE(eA) + X(22) * g + (hl > 0.0f ? hl + X(24) * g : 0.0f) + (arcoT ? 0.0f : X(41) + X(18) * g) + (temProx ? altE(eP) : 0.0f);
    if (tot < LH - X(60) || nL <= 0) break;
  }
  y = (LH - tot) * 0.5f;
  wh = TT(eH, dmHora, x - X(2), y, w, CW, 0.96f, 0);
  if (dmSuf[0]) TT(eS, dmSuf, x + wh + X(8), y + altE(eH) * 0.20f, X(80), CW, 0.7f, 0);
  y += altE(eH);
  TT(eD, dmData, x, y, w, CW, 0.66f, 0); y += altE(eD) + X(34) * g;
  deTexto(de, sizeof de);
  barras(x, y + altE(eK) * 0.5f, X(14), CA(), lmus_estado() == LM_TOCANDO);
  TT(eK, de, x + X(24), y, w - X(24), CA(), 0.95f, 0); y += altE(eK) + X(6);
  corrida(eT, curIt.titulo, x, y, w, CW, 0); y += altE(eT) + X(4);
  TT(eA, curIt.canal, x, y, w, CA(), 1.0f, 0); y += altE(eA) + X(22) * g;
  if (hl > 0.0f) { letras(x, y, w, fs, nL, 0, 0); y += hl + X(24) * g; }
  if (!arcoT) {
    char a[24], b[28];
    TxtEstilo e = E(14, 1);
    linhaTempo(x, y, w, 6); horas(a, sizeof a, b, sizeof b);
    TT(e, a, x, y + X(15), w * 0.5f, CW, 0.72f, 0); TT(e, b, x + w, y + X(15), w * 0.5f, CW, 0.72f, 2);
    y += X(41) + X(18) * g;
  }
  if (temProx) {
    const char *s = i18n("A seguir");
    float l = TT(eP, s, x, y, w * 0.5f, CA(), 0.85f, 0) + X(12);
    TT(eP, prox.titulo, x + l, y, w - l, CW, 0.80f, 0);
  }
}
// A phone or a TV that stands: the thing on top, the words in the middle under it.
static void descansoPe(void) {
  int e = estAgora(), m = maqAgora(), arcoT = 0, nL = 3;
  float cx = LW * 0.5f, y = X(LH / U < 700.0f ? 74 : 104), w = LW - X(48), larg_ = fminf(LW, LH * 0.52f), R, a, b, hl, fim;
  TxtEstilo eH = E(40, 1), eD = E(14, 0), eT = cabe(28, 18, 1, curIt.titulo, w), eA = E(17, 0);
  static const float FH[4] = { 5.9f, 7.4f, 6.0f, 6.0f };
  TT(eH, dmHora, cx, y - X(46), w, CW, 0.95f, 1);
  y += altE(eH) - X(46); TT(eD, dmData, cx, y, w, CW, 0.66f, 1); y += altE(eD) + X(20);
  arcOn = curOn = 0;
  if (e == LMV_VINIL || e == LMV_FIGURA) { float W = larg_ * 1.12f; vinilCheio(cx - 3.112f * W / 7.4f, y - 0.6f * W / 7.4f, W, e == LMV_FIGURA, &a, &b, &R); fim = b + R + X(20); }
  else if (e == LMV_CAIXA) { float W = larg_ * 0.80f; y += X(34); ondas(cx, y + W * 0.5f, W * 0.486f, 1, X(14)); caixaSom(cx, y + W * 0.5f, W); fim = y + W + X(46); }
  else if (e == LMV_TELE) { float W = larg_ * 0.90f; y += W * 0.10f; tele(cx - W * 0.5f, y, W); fim = y + W * 0.70f + X(14); }
  else if (e == LMV_FITA) { float W = larg_ * 0.98f; fita(cx - W * 0.5f, y, W, 1); fim = y + W * 5.0f / 7.4f + X(20); }
  else if (e == LMV_MAQUINA) { float W = larg_ * (m == 1 ? 0.86f : 0.98f); maquina(m, cx - W * 0.5f, y, W); fim = y + W * FH[m] / 7.4f + X(14); }
  else if (e == LMV_POSTER) { float W = larg_ * 0.80f; poster(cx - W * 0.5f, y - X(20), W); fim = y + W * 7.2f / 5.6f - X(30); }
  else { float W = larg_ * 0.82f; GfxRect r = { cx - W * 0.5f, y, W, W }; sombra(r, 0.05f, X(40)); capaEm(r, X(22)); gfx_vidro_aro(r, X(22) / W, 1.4f, 1, 1, 1, 0.15f); fim = y + W + X(24); }
  y = fim; (void)arcoT;
  corrida(eT, curIt.titulo, cx - w * 0.5f, y, w, CW, 1); y += altE(eT) + X(2);
  TT(eA, curIt.canal, cx, y, w, CA(), 1.0f, 1); y += altE(eA) + X(16);
  { char t[24], u[28]; TxtEstilo e2 = E(12.5f, 1); float bw = fminf(w, X(420));
    linhaTempo(cx - bw * 0.5f, y, bw, 5); horas(t, sizeof t, u, sizeof u);
    TT(e2, t, cx - bw * 0.5f, y + X(12), bw * 0.5f, CW, 0.7f, 0); TT(e2, u, cx + bw * 0.5f, y + X(12), bw * 0.5f, CW, 0.7f, 2); y += X(46); }
  for (; nL > 0; nL -= 2) { hl = letras(0, 0, w, 22, nL, 1, 1); if (hl > 0.0f && y + hl < LH - X(24)) { letras(cx, y, w, 22, nL, 1, 0); break; } }
}
static void descansoPagina(int lado) {
  typeof(pv_) p0 = pv_;
  int n0 = nIt, f0 = foco, s0 = semAlvo;
  float bx = barX, bw = barW;
  char b[640];
  snprintf(estArte, sizeof estArte, "%s", capaDe(&curIt, b, sizeof b));
  corPedir(estArte);
  pv_.est = lmvisual_estilo(); pv_.disco = lmvisual_disco(); pv_.maq = ajustes_lm_maquina(); pv_.on = 1 + lado;
  semAlvo = 1; foco = -1; desc_ = 1;
  ambiente();
  if (retr()) descansoPe(); else deitado();
  desc_ = 0; pv_ = p0; semAlvo = s0; foco = f0; nIt = n0; barX = bx; barW = bw;
}
int lmnovo_descanso_pode(void) { LtItem t; return lmus_tem() && lmus_atual(&t); }
void lmnovo_descanso_passo(float dt, Uint32 agora, float idade) {
  agoraT = agora; dmIdade = idade;
  curTem = lmus_atual(&curIt);
  if (!curTem) return;
  lmus_letra_pedir();
  passoCena(dt, agora);
}
void lmnovo_descanso_desenhar(Uint32 agora, float a, const char *hora, const char *suf, const char *data) {
  float ant = gfx_escala(), f = fmodf(dmIdade, DM_CICLO_S), k = 1.0f;
  int n = (int)(dmIdade / DM_CICLO_S), lado = ((lmvisual()->tv == LMV_LADO_DIR && !cel()) + n) & 1;
  agoraT = agora;
  if (!curTem) return;
  ctxVer();
  snprintf(dmHora, sizeof dmHora, "%s", hora); snprintf(dmSuf, sizeof dmSuf, "%s", suf); snprintf(dmData, sizeof dmData, "%s", data);
  if (f > DM_CICLO_S - DM_TROCA_S) k = (DM_CICLO_S - f) / DM_TROCA_S; else if (n && f < DM_TROCA_S) k = f / DM_TROCA_S;
  k = k * k * (3.0f - 2.0f * k) * a;
  medir();
  cores();
  if (!cel() && lmvisual()->tv >= LMV_GIRO_DIR && gfx_mini_alvo(&miGiro, (int)(NV_LAYOUT_REAL_H * gfx_px_por_unidade()), (int)(NV_LAYOUT_REAL_W * gfx_px_por_unidade()))) {   // the TV hangs on its side
    float w = NV_LAYOUT_REAL_H, h = NV_LAYOUT_REAL_W;
    tela_.on = tela_.pe = 1; tela_.w = w; tela_.h = h; U = w / 430.0f;
    gfx_mini_comecar(&miGiro, 0, 0, (float)miGiro.w / w);
    descansoPagina(0);
    gfx_mini_terminar();
    tela_.on = 0;
    gfx_girar((lmvisual()->tv == LMV_GIRO_DIR ? 1.0f : -1.0f) * 1.5707963f, h * 0.5f, w * 0.5f);
    gfx_mini_desenhar(&miGiro, (GfxRect){ (h - w) * 0.5f, (w - h) * 0.5f, w, h }, 0.0f, 1.0f);
    gfx_sem_girar();
  } else descansoPagina(lado);
  // A little darker than the page: it stays on for hours. And the fades, over all of it.
  gfx_cor((GfxRect){ 0, 0, NV_LAYOUT_REAL_W / laEsc(), NV_LAYOUT_REAL_H / laEsc() }, 0, 0, 0, 0, 1.0f - 0.86f * k);
  gfx_escala_sair(ant);
}
