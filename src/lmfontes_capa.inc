// THE MOVING COVER, its three pages (included by lmaddontela.c): the movement, my own video for this
// cover, and the piece of the official video. What they choose is in lmvisual.h and lmfilme.h.

static const char *const FOR_N[LMM_FORCAS] = { "Desligada", "De leve", "Viva" };
static const char *const MOD_N[LMM_MODOS] = { "Deriva", "Água", "Luz", "Poeira" };
static const char *const MOD_S[LMM_MODOS] = { "Lenta e calma", "Ondula de leve", "Passa por cima", "Faíscas miúdas" };
const char *lmaddontela_capa_nome(void) {
  static char s[96];
  const LmVisual *v = lmvisual();
  if (v->capaViva == LMM_PARADA) return i18n(FOR_N[0]);
  snprintf(s, sizeof s, "%s · %s", i18n(MOD_N[v->capaModo & 3]), i18n(FOR_N[v->capaViva]));
  return s;
}

static int capaDaVez(LtItem *t, char *c, size_t n) {   // 1 = there is a song; c "" = without a cover
  if (!lmus_atual(t)) { c[0] = 0; return 0; }
  snprintf(c, n, "%s", t->capa);
  if (lmus_id_local(t->id)) lmstudio_lib_capa_url(t->id, c, n); else if (lmaddon_eh(t->id) && !c[0]) lmaddon_capa(t->id, c, n);
  return 1;
}
static void semCapa(GfxRect r, float raioPx) {
  deg2(r, raioPx, 0, H4(ac[0] * 0.75f, ac[1] * 0.75f, ac[2] * 0.75f, 1), H4(ac[0] * 0.22f, ac[1] * 0.22f, ac[2] * 0.22f, 1));
  IC("aj_music", r.x + r.w * 0.5f - r.h * 0.15f, r.y + r.h * 0.35f, r.h * 0.30f, C1, 0.7f);
}
// The cover of the song in r. quem: LMM_AMOSTRA + i, LMM_PROVA, or -1 for the still one.
static void capaProva(const char *c, GfxRect r, float raioPx, int quem, int modo, int forca) {
  char u[700];
  unsigned x;
  float asp;
  if (medindo) return;
  x = c[0] ? lmcapa_tex(c, fmaxf(r.w, r.h), u, sizeof u) : 0;
  if (!x) { semCapa(r, raioPx); return; }
  asp = tex_aspecto(u);
  if (quem >= 0) x = lmmove_amostra(quem, x, &asp, fmaxf(r.w, r.h), modo, forca);
  gfx_arte_cover(r, x, asp, raioPx, 0, 1.0f);
}
static void figuraJpg(const char *p, GfxRect r, float raioPx, float a) {
  unsigned t = p[0] ? tex_obter_larg(p, r.w) : 0;
  if (t) gfx_arte_cover(r, t, tex_aspecto(p), raioPx, 0, a); else gfx_cor(r, ra(r, raioPx / U), 1, 1, 1, 0.08f);
}
static void sombraCapa(GfxRect r) { if (!medindo && !fraco()) gfx_rect((GfxRect){ r.x - 24.0f * U, r.y + 10.0f * U, r.w + 48.0f * U, r.h + 40.0f * U }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.06f, 0, 0, 0, 0.45f); }

// --- the movement ------------------------------------------------------------------------------------
static int movProva(void) { const LmVisual *v = lmvisual(); return !cel() && foco >= C_M0 && foco < C_M0 + LMM_MODOS ? foco - C_M0 : v->capaModo; }
static float linhaLiga(int id, int idBot, float x, float y, float w, const char *ic, const char *t, const char *s, int on, int ultima) {
  int c = cel();
  float h = (c ? 64.0f : 60.0f) * U * (menor ? 0.9f : 1.0f), sw = (c ? 50.0f : 56.0f) * U, dir = x + w, tx = x + 36.0f * U, wb;
  TxtEstilo e1 = E(c ? 16.0f : 17.0f, 1), e2 = E(c ? 13.0f : 14.0f, 0);
  GfxRect r;
  if (c) h = fmaxf(h, altE(e1) + 15.0f * U + P(e2, s, 0, -9999.0f, w - 36.0f * U - sw - 12.0f * U - (idBot && on ? 54.0f * U : 0.0f), C2, 0.0f, 4));   // a phone shows the whole sentence
  r = (GfxRect){ x - 10.0f * U, y + 3.0f, w + 20.0f * U, h - 6.0f };
  if (medindo) return h;
  if (emFoco(id)) { gfx_cor(r, ra(r, 16), 1, 1, 1, 0.12f); gfx_anel(r, ra(r, 16), 3.5f, 1, 1, 1, 0.96f); }
  item(id, r, 0, 0);
  IC(ic, x, y + (h - 22.0f * U) * 0.5f, 22.0f * U, cAc, 1.0f);
  chave(dir, y + h * 0.5f, on, 1.0f); dir -= sw + 12.0f * U;
  if (idBot && on && c) {   // its own page; on a phone the words would eat the name of the row
    float d = 42.0f * U;
    GfxRect b = { dir - d, y + (h - d) * 0.5f, d, d };
    gfx_cor(b, 0.5f, 1, 1, 1, 0.10f); gfx_anel(b, 0.5f, 1.4f, 1, 1, 1, 0.20f);
    IC("aj_chevron-right", b.x + d * 0.27f, b.y + d * 0.27f, d * 0.46f, C1, 1.0f);
    item(idBot, b, 0, 0); dir -= d + 12.0f * U;
  } else if (idBot && on) {
    const char *b = i18n("Escolher");
    wb = fminf(botaoW(b, NULL, 34), w * 0.26f);
    botao(idBot, 0, dir - wb, y + (h - 34.0f * U) * 0.5f, wb, 34, b, NULL, B_VIDRO); dir -= wb + 12.0f * U;
  }
  if (largE(e1, t) > dir - tx) e1 = E(c ? 14.0f : 15.0f, 1);
  { float a = altE(e1), l = dir - tx, h2 = c ? P(e2, s, 0, -9999.0f, l, C2, 0.0f, 4) : medir2(e2, s, l, altE(e2) * 2.4f), yy = y + (h - a - h2 - 1.0f * U) * 0.5f;
    if (c && largE(e1, t) > l) e1 = E(12.5f, 1);
    T(e1, t, tx, yy, l, C1, 1.0f);
    if (c) P(e2, s, tx, yy + a + 1.0f * U, l, C2, 1.0f, 4); else T2(e2, s, tx, yy + a + 1.0f * U, l, altE(e2) * 2.4f, C2, 1.0f); }
  if (!ultima) gfx_cor((GfxRect){ x, y + h - 1.0f, w, 1.5f }, 0, 1, 1, 1, 0.10f);
  return h;
}
static float corpoMove(float x, float y, float w) {
  const LmVisual *v = lmvisual();
  int c = cel();
  float hs = (c ? 48.0f : 42.0f) * U, sw = c ? w : fminf(w * 0.62f, 330.0f * U), sx = x + w - sw, g = (c ? 10.0f : 14.0f) * U, q = (w - 3.0f * g) / 4.0f, y0 = y;
  TxtEstilo et = E(20, 1), es = E(c ? 14.0f : 15.0f, 1), en = E(c ? 14.0f : 15.5f, 1), ep = E(12.5f, 0);
  char cp[640];
  LtItem t;
  if (!c) { q = fminf(q, 116.0f * U * (menor ? 0.86f : 1.0f)); g = (w - 4.0f * q) / 3.0f; T(et, i18n("Movimento"), x, y + (hs - altE(et)) * 0.5f, sx - x - 10.0f * U, C1, 1.0f); }
  { GfxRect r = { sx, y, sw, hs };
    float k = (sw - 8.0f * U) / 3.0f;
    if (!medindo) { gfx_cor(r, 0.5f, 1, 1, 1, 0.08f); gfx_anel(r, 0.5f, 1.4f, 1, 1, 1, 0.16f); }
    for (int i = 0; i < LMM_FORCAS && !medindo; i++) {
      GfxRect b = { sx + 4.0f * U + k * (float)i, y + 4.0f * U, k, hs - 8.0f * U };
      int on = v->capaViva == i;
      TxtEstilo e = es;
      if (largE(e, i18n(FOR_N[i])) > k - 12.0f * U) e = E(12, 1);
      if (on) gfx_cor(b, 0.5f, 1, 1, 1, 1.0f);
      if (emFoco(C_F0 + i)) { if (!on) gfx_cor(b, 0.5f, 1, 1, 1, 0.14f); gfx_anel_fora(b, 0.5f, 3.0f, 3.5f, ac[0], ac[1], ac[2], 1.0f); }
      TC(e, i18n(FOR_N[i]), b.x + b.w * 0.5f, b.y + b.h * 0.5f, k - 8.0f * U, on ? CPRETO : C2, 1.0f);
      item(C_F0 + i, b, 0, 0);
    } }
  y += hs + vao(20);
  capaDaVez(&t, cp, sizeof cp);
  for (int i = 0; i < LMM_MODOS; i++) {
    GfxRect r = { x + (q + g) * (float)i, y, q, q };
    int on = v->capaModo == i, off = v->capaViva == LMM_PARADA;
    if (medindo) continue;
    gfx_opacidade_grupo = off ? 0.45f : 1.0f;
    capaProva(cp, r, 18.0f * U, off ? -1 : LMM_AMOSTRA + i, i, LMM_VIVA);
    if (on) gfx_anel_fora(r, ra(r, 18), 3.0f, 3.0f, ac[0], ac[1], ac[2], 1.0f);
    TC(en, i18n(MOD_N[i]), r.x + q * 0.5f, y + q + 10.0f * U + altE(en) * 0.5f, q + g - 4.0f, C1, 1.0f);
    if (!c) TC(ep, i18n(MOD_S[i]), r.x + q * 0.5f, y + q + 11.0f * U + altE(en) + altE(ep) * 0.5f, q + g - 4.0f, C2, 1.0f);
    if (on) { float d = 25.0f * U; gfx_cor((GfxRect){ r.x + q - d * 0.8f, r.y - d * 0.2f, d, d }, 0.5f, 1, 1, 1, 1); IC("aj_check", r.x + q - d * 0.8f + d * 0.22f, r.y - d * 0.2f + d * 0.22f, d * 0.56f, CPRETO, 1.0f); }
    if (emFoco(C_M0 + i)) anel(r, 18);
    gfx_opacidade_grupo = 1.0f;
    item(C_M0 + i, r, 0, off);
  }
  y += q + 11.0f * U + altE(en) + (c ? 0.0f : altE(ep)) + vao(c ? 12 : 14);
  y += linhaLiga(C_MEUS, C_ABREV, x, y, w, "aj_film", i18n("Meus vídeos primeiro"), i18n("Um vídeo curto ou GIF junto das músicas, ou do celular"), v->capaFilme, 0);
  y += linhaLiga(C_ANIM, 0, x, y, w, "aj_sparkles", i18n("Capa animada do álbum"), i18n("Automática, quando o álbum tem uma"), v->capaAnimada, 0);
  y += linhaLiga(C_PECA, C_ABREP, x, y, w, "aj_clapperboard", i18n("Trecho do clipe oficial"), i18n("Quando existe. Usa mais internet"), v->capaPeca, 0);
  y += linhaLiga(C_BATE, 0, x, y, w, "aj_activity", i18n("Mover com a batida"), i18n("Um empurrãozinho em cada grave, se a música tiver"), v->capaBatida, 1);
  return y - y0;
}
static void telaMove(void) {
  const LmVisual *v = lmvisual();
  int c = cel(), lado = !c || largo();
  float x = x0(), w = larg(), y, h = LH - (126.0f + 100.0f) * U, wl, xr, wr;
  char cp[640];
  const char *nota = ajustes_animacoes_reduzidas() ? i18n("As animações estão reduzidas nos Ajustes, então a capa fica parada.") : lmmove_lento() ? i18n("Este aparelho ficou lento, então a capa está parada por enquanto.") : i18n("Fica parada na pausa, nas listas longas e, sozinha, se o aparelho ficar lento.");
  LtItem t;
  LmfFonte f;
  int tem = capaDaVez(&t, cp, sizeof cp);
  // The preview shows what the player would: my own video, except while a movement is being looked at.
  if (tem && v->capaViva && v->capaFilme && !(foco >= C_M0 && foco < C_M0 + LMM_MODOS) && lmfilme_da_musica(&t, &f)) lmfilme_provar(&f); else lmfilme_provar(NULL);
  if (!c) {
    float hc;
    wl = fminf(w * 0.40f, h - 76.0f * U); xr = x + wl + 44.0f * U; wr = x + w - xr; y = 126.0f * U;
    { GfxRect r = { x, y, wl, wl }; sombraCapa(r); capaProva(cp, r, 30.0f * U, LMM_PROVA, movProva(), v->capaViva); gfx_vidro_aro(r, ra(r, 30), 1.4f, 1, 1, 1, 0.16f); }
    { float k = 56.0f * U, yy = y + wl + 20.0f * U; TxtEstilo e1 = E(16, 1), e2 = E(14, 0);
      capaProva(cp, (GfxRect){ x, yy, k, k }, 12.0f * U, -1, 0, 0);
      T(e1, i18n("A capa como ela é"), x + k + 14.0f * U, yy + (k - altE(e1) - altE(e2)) * 0.5f, wl - k - 14.0f * U, C1, 1.0f);
      T2(e2, i18n("A imagem nunca é alterada."), x + k + 14.0f * U, yy + (k - altE(e1) - altE(e2)) * 0.5f + altE(e1), wl - k - 14.0f * U, altE(e2) * 2.4f, C2, 1.0f); }
    hc = fminf(altCartao(corpoMove, wr, 30, 22), LH - 112.0f * U - 118.0f * U);
    cartao(corpoMove, xr, 112.0f * U, wr, hc, 30, 22, 34);
    IC("aj_info", xr + 2.0f * U, 112.0f * U + hc + 16.0f * U, 18.0f * U, cAc, 1.0f);
    P(E(14, 0), nota, xr + 31.0f * U, 112.0f * U + hc + 15.0f * U, wr - 31.0f * U, C2, 1.0f, 2);
    { const char *k[] = { "OK", i18n("Escolher"), i18n("Voltar"), soGiro ? i18n("Fechar") : i18n("Fontes de música"), NULL }; dicas(k); }
    return;
  }
  rolaComeco();
  y = yTopo + 18.0f * U - rol;
  wl = lado ? fminf(w * 0.40f, 420.0f * U) : fminf(w * 0.66f, 300.0f * U); xr = lado ? x + wl + 28.0f * U : x; wr = lado ? x + w - xr : w;
  { GfxRect r = { lado ? x : x + (w - wl) * 0.5f, y, wl, wl }; sombraCapa(r); capaProva(cp, r, 28.0f * U, LMM_PROVA, movProva(), v->capaViva); gfx_vidro_aro(r, ra(r, 28), 1.4f, 1, 1, 1, 0.16f); }
  if (!lado) y += wl + 24.0f * U;
  menor = 0;
  { float yb = y; y += corpoMove(xr, y, wr) + 14.0f * U;
    IC("aj_info", xr, y + 1.0f * U, 18.0f * U, cAc, 1.0f); y += P(E(14, 0), nota, xr + 30.0f * U, y, wr - 30.0f * U, C2, 1.0f, 4);
    if (lado) y = fmaxf(y, yb + wl); }
  rolaFimDe(y, 30.0f * U);
}

// --- the time line: which part plays ---------------------------------------------------------------------
static LmfFonte capF;                 // the film being looked at, with the part of now
static long capTotal;                 // its whole length, ms
static int capLarg, capAlt, capNovo;  // capNovo: it came now and is not kept yet
static float faixaX, faixaW, quadroW; // where the strip and the picture were drawn: for the finger
static int arrasta;                   // 1 the strip, 2 the picture
static float arrX, arrY;
static Uint32 capMexeu;
static LmfPecas capPe;
static void capTocar(void) { capMexeu = agoraQ ? agoraQ : 1; }   // the film follows a moment after the last change
static void capParte(long ini) {
  long m = capTotal - capF.dur;
  capF.ini = ini > m ? m : ini; if (capF.ini < 0) capF.ini = 0;
  capTocar();
}
static void capMostrar(void) {        // each frame of these two pages
  static LmfFonte v;
  if (capMexeu && agoraQ - capMexeu < 350u && v.uri[0] && !strcmp(v.uri, capF.uri)) { v.cx = capF.cx; v.cy = capF.cy; lmfilme_provar(&v); return; }
  capMexeu = 0; v = capF;
  lmfilme_provar(capF.uri[0] ? &v : NULL);
}
static void ptFaixa(int a, int b) {
  float px = ponteiro_x() / laEsc(), py = ponteiro_y() / laEsc();
  if (movendo) return;
  if (!cel()) { ptFoco(a, b); if (!ponteiro_arrastando()) return; }
  if (!ponteiro_arrastando()) { if (a == C_FAIXA && capTotal > 0 && faixaW > 1.0f) capParte((long)((px - faixaX) / faixaW * (float)capTotal) - capF.dur / 2); arrasta = 0; return; }
  if (a == C_FAIXA) { arrasta = 1; if (faixaW > 1.0f) capParte((long)((px - faixaX) / faixaW * (float)capTotal) - capF.dur / 2); return; }
  if (arrasta == 2 && quadroW > 1.0f) {
    float asp = capAlt > 0 ? (float)capLarg / (float)capAlt : 1.0f, k = asp > 1.0f ? asp - 1.0f : asp < 1.0f ? 1.0f / asp - 1.0f : 0.0f;   // how much of the frame is hidden
    if (k > 0.01f) { if (asp > 1.0f) capF.cx = anim_clamp(capF.cx - (px - arrX) / (quadroW * k), 0.0f, 1.0f); else capF.cy = anim_clamp(capF.cy - (py - arrY) / (quadroW * k), 0.0f, 1.0f); }
  }
  arrasta = 2; arrX = px; arrY = py;
}
static void faixaTempo(const char *jpg, float x, float y, float w, float h) {
  GfxRect r = { x, y, w, h }, s;
  float a = capTotal > 0 ? (float)capF.ini / (float)capTotal : 0.0f, k = capTotal > 0 ? fminf(1.0f, (float)capF.dur / (float)capTotal) : 1.0f;
  if (medindo) return;
  faixaX = x; faixaW = w;
  figuraJpg(jpg, r, 14.0f * U, 0.42f);
  s = (GfxRect){ x + w * a, y - 4.0f * U, fmaxf(w * k, 26.0f * U), h + 8.0f * U };
  if (s.x + s.w > x + w) s.x = x + w - s.w;
  { GfxRecorteAnt q = gfx_recorte_dentro(s.x, y, s.w, h); figuraJpg(jpg, r, 14.0f * U, 1.0f); gfx_recorte_voltar(q); }
  gfx_anel(s, ra(s, 14), 3.0f * U, ac[0], ac[1], ac[2], 1.0f);
  if (emFoco(C_FAIXA)) gfx_anel_fora(s, ra(s, 14), 4.0f, 3.5f, 1, 1, 1, 0.96f);
  if (nIt < (int)(sizeof it / sizeof *it)) it[nIt++] = (Item){ C_FAIXA, 0, 0, r };
  alvo((GfxRect){ x, y - 6.0f * U, w, h + 12.0f * U }, ptFaixa, ptFaixa, C_FAIXA, 0);
}
static void tempos(char *d, size_t n, long a, long b) {
  char p[16], q[16];
  plrui_tempo(p, sizeof p, (double)a / 1000.0); plrui_tempo(q, sizeof q, (double)b / 1000.0);
  snprintf(d, n, i18n("%s a %s"), p, q);
}

// --- my own video for this cover -----------------------------------------------------------------------------
static unsigned capQr;
static char capQrDe[96], capAviso[200];
static int capEspera, capMeu;         // the gallery of the phone is open; what the cover has now (LMF_*)
static char capDe[24];
static void capZerar(void) { memset(&capF, 0, sizeof capF); capF.cx = capF.cy = 0.5f; capTotal = 0; capLarg = capAlt = 0; capNovo = 0; capMexeu = 0; capAviso[0] = 0; arrasta = 0; }
static void capSair(void) {           // leaving any of the three pages
  lmfilme_provar(NULL);
  if (capQrDe[0]) { celular_fechar(); capQrDe[0] = 0; }
  if (capNovo) remove(lmfilme_chegada());
  capZerar(); capEspera = 0; capDe[0] = 0;
}
static void capLigarTelefone(void) {
  capQrDe[0] = 0;
  if (celb_disponivel() && celular_abrir_filme("Um vídeo para esta capa", lmfilme_chegada())) snprintf(capQrDe, sizeof capQrDe, "%s", "?");
}
static void irMove(void) { tela = T_MOVE; rol = 0.0f; modal = M_NADA; folha = 0; focar(C_F0 + lmvisual()->capaViva, 0); }
static void irMeuVideo(void) { capSair(); tela = T_MEUV; rol = 0.0f; if (!cel()) capLigarTelefone(); focar(cel() ? V_GALERIA : V_QR, 0); }
static void irPeca(void) { capSair(); tela = T_PECA; rol = 0.0f; focar(P_0, 0); }
static void capChegou(long ini, long dur, float cx, float cy) {
  capZerar(); capNovo = 1; capF.tipo = LMF_MEU; snprintf(capF.uri, sizeof capF.uri, "%s", lmfilme_chegada());
  capF.ini = ini; capF.dur = dur > LMF_MAX_MS ? LMF_MAX_MS : dur; capF.cx = cx; capF.cy = cy;
}
static void usarMeu(const LtItem *t) {
  if (capNovo) {
    if (!lmfilme_guardar(t, capF.ini, capF.dur, capF.cx, capF.cy)) { snprintf(capAviso, sizeof capAviso, "%s", i18n("Não deu para guardar. Remova o vídeo de outra capa e tente de novo.")); return; }
  } else lmfilme_mudar(t, capF.ini, capF.dur, capF.cx, capF.cy);
  capNovo = 0; capDe[0] = 0;
  snprintf(capAviso, sizeof capAviso, "%s", i18n("Pronto. Este vídeo toca no lugar da capa."));
}
static float cartaoQr(float x, float y, float w) {
  float q = 150.0f * U, tx = x + q + 26.0f * U, lw = w - q - 26.0f * U, and = celular_filme_andamento(), yy;
  int est = celular_estado(), ok = capQrDe[0] && (est == CEL_ESPERANDO || est == CEL_RECEBIDO) && celular_url()[0];
  TxtEstilo e1 = E(22, 1), e2 = E(15, 0), e3 = E(14, 1);
  const char *s = !ok ? i18n("Sem rede local, ou o endereço expirou. Aperte OK para pedir outro.") : and >= 0.0f ? i18n("O vídeo está chegando…") : i18n("Aponte a câmera, escolha um vídeo da galeria e a parte de que você gosta. Mesmo Wi-Fi desta tela.");
  if (medindo) return q;
  { GfxRect r = { x, y, q, q };
    if (ok) {
      if (strcmp(capQrDe, celular_url())) { snprintf(capQrDe, sizeof capQrDe, "%s", celular_url()); if (!qr_textura(&capQr, capQrDe)) capQr = 0; gfx_tex_esquecer(0); }
      gfx_cor(r, ra(r, 16), 1, 1, 1, 1);
      if (capQr) { gfx_tex_aspect_atual = 0; gfx_rect((GfxRect){ x + 7.0f * U, y + 7.0f * U, q - 14.0f * U, q - 14.0f * U }, capQr, GFX_SNAP, 0, 0, 0, 0, 0, 0, 0, 1); }
    } else { sub(r, 16, 1.0f); IC("aj_refresh-cw", x + q * 0.36f, y + q * 0.36f, q * 0.28f, C1, 0.9f); } }
  { float h = altE(e1) + 6.0f * U + P(e2, s, 0, -9999.0f, lw, C2, 0.0f, 5) + (ok ? altE(e3) + 10.0f * U : 0.0f);
    yy = y + fmaxf(0.0f, (q - h) * 0.5f); }
  T(e1, i18n("Enviar do celular"), tx, yy, lw, C1, 1.0f); yy += altE(e1) + 6.0f * U;
  yy += P(e2, s, tx, yy, lw, C2, 1.0f, 5) + 10.0f * U;
  if (and >= 0.0f) { gfx_cor((GfxRect){ tx, yy, lw, 8.0f * U }, 0.5f, 1, 1, 1, 0.14f); gfx_cor((GfxRect){ tx, yy, fmaxf(8.0f * U, lw * and), 8.0f * U }, 0.5f, ac[0], ac[1], ac[2], 1); }
  else if (ok) T(e3, celular_url(), tx, yy, lw, cAcT, 1.0f);
  return q;
}
static float corpoPasta(float x, float y, float w) {   // how it looks next to the songs
  static const struct { const char *ic, *t; } A[4] = { { "aj_folder", NULL }, { "aj_music", "01.flac" }, { "aj_image", "cover.jpg" }, { "aj_film", "cover.mp4" } };
  float h = (cel() ? 34.0f : 36.0f) * U * (menor ? 0.9f : 1.0f), y0 = y;
  TxtEstilo e = E(19, 1), e1 = E(15, 1), e2 = E(14, 0);
  T(e, i18n("Ou junto das suas músicas"), x, y, w, C1, 1.0f); y += altE(e) + vao(10);
  for (int i = 0; i < 4; i++, y += h) {
    GfxRect r = { x, y + 2.0f, w, h - 4.0f };
    float in = i ? 26.0f * U : 0.0f, wf;
    if (medindo) continue;
    if (i == 3) { gfx_cor(r, ra(r, 11), ac[0], ac[1], ac[2], 0.18f); gfx_anel(r, ra(r, 11), 1.5f, ac[0], ac[1], ac[2], 0.6f); }
    IC(A[i].ic, x + 10.0f * U + in, y + (h - 17.0f * U) * 0.5f, 17.0f * U, i == 3 ? cAc : C2, 1.0f);
    wf = i == 3 && capMeu == LMF_PASTA ? largE(e2, i18n("achado")) + 14.0f * U : 0.0f;
    T(e1, A[i].t ? A[i].t : i18n("A pasta do álbum"), x + 37.0f * U + in, y + (h - altE(e1)) * 0.5f, w - 47.0f * U - in - wf, C1, i == 3 ? 1.0f : 0.85f);
    if (wf > 0.0f) T(e2, i18n("achado"), x + w - wf, y + (h - altE(e2)) * 0.5f, wf, cAcT, 1.0f);
  }
  return y - y0;
}
static void telaMeuVideo(void) {
  int c = cel(), lado = !c || largo(), est = 0;
  float x = x0(), w = larg(), y, q, xr, wr, cx, cy;
  char cp[640], jpg[1100] = "", s[96];
  long ini, dur;
  LtItem t;
  int tem = capaDaVez(&t, cp, sizeof cp);
  if (celular_filme_pegar(&ini, &dur, &cx, &cy)) {   // sent from another phone: the part was chosen there
    capChegou(ini, dur, cx, cy);
    if (tem) usarMeu(&t); else snprintf(capAviso, sizeof capAviso, "%s", i18n("Toque uma música primeiro, depois volte aqui."));
  }
  if (capEspera) {
    int r = lmfilme_escolhido();
    if (r) capEspera = 0;
    if (r == 'R') capChegou(0, 8000, 0.5f, 0.5f);
    else if (r == 'G') snprintf(capAviso, sizeof capAviso, "%s", i18n("O arquivo é grande demais: até 80 MB."));
    else if (r == 'F') snprintf(capAviso, sizeof capAviso, "%s", i18n("Não deu para abrir esse arquivo."));
  }
  if (tem && !capNovo && strcmp(capDe, t.id)) {      // what this cover has
    LmfFonte f;
    char av[200];
    snprintf(av, sizeof av, "%s", capAviso);
    capZerar(); snprintf(capAviso, sizeof capAviso, "%s", av);
    if ((capMeu = lmfilme_da_musica(&t, &f)) != 0) capF = f;
    snprintf(capDe, sizeof capDe, "%s", t.id);
  }
  if (capF.uri[0]) {
    long d; int l, a;
    est = lmfilme_tira(capF.uri, jpg, sizeof jpg, &d, &l, &a);
    if (est == 1 && !capTotal) { capTotal = d; capLarg = l; capAlt = a; if (capF.dur > d) capF.dur = d; if (capNovo && d <= LMF_MAX_MS) capF.dur = d; capParte(capF.ini); }
    if (est < 0 && capNovo) { remove(lmfilme_chegada()); capZerar(); snprintf(capAviso, sizeof capAviso, "%s", i18n("Isso não é um vídeo nem um GIF que este aparelho consiga abrir.")); }
  }
  capMostrar();
  rolaComeco();
  y = c ? yTopo + 18.0f * U - rol : 126.0f * U;
  q = c ? (lado ? fminf(w * 0.40f, 420.0f * U) : fminf(fminf(w, 420.0f * U), LH * 0.44f)) : fminf(w * 0.40f, LH - 126.0f * U - 226.0f * U);
  xr = lado ? x + q + (c ? 28.0f : 44.0f) * U : x; wr = lado ? x + w - xr : w;
  { GfxRect r = { lado ? x : x + (w - q) * 0.5f, y, q, q };
    float yy = y + q;
    int muda = capF.tipo == LMF_MEU && est == 1, comTira = muda && capTotal > capF.dur + 400;
    const char *sel = i18n("O seu vídeo");
    sombraCapa(r); capaProva(cp, r, 28.0f * U, LMM_PROVA, lmvisual()->capaModo, lmvisual()->capaViva); gfx_vidro_aro(r, ra(r, 28), 1.4f, 1, 1, 1, 0.16f);
    quadroW = q;
    if (c && muda && abs(capLarg - capAlt) > capLarg / 50) { sel = i18n("Arraste para enquadrar"); alvo(r, ptFaixa, NULL, C_QUADRO, 0); }
    if (capF.uri[0]) { TxtEstilo e = E(14, 1); float wp = fminf(largE(e, sel) + 48.0f * U, q - 20.0f * U); GfxRect p = { r.x + (q - wp) * 0.5f, r.y + q - 48.0f * U, wp, 34.0f * U };
      gfx_cor(p, 0.5f, 0.03f, 0.03f, 0.05f, 0.72f); gfx_anel(p, 0.5f, 1.2f, 1, 1, 1, 0.2f); IC(muda && c ? "aj_crop" : "aj_film", p.x + 13.0f * U, p.y + 9.0f * U, 16.0f * U, cAc, 1.0f); T(e, sel, p.x + 36.0f * U, p.y + (p.h - altE(e)) * 0.5f, wp - 46.0f * U, C1, 1.0f); }
    if (comTira) {
      TxtEstilo e = E(14, 0);
      float h = (c ? 54.0f : 44.0f) * U, tx = lado ? x : x, tw = lado ? q : w;
      yy += 16.0f * U; faixaTempo(jpg, tx, yy, tw, h); yy += h + 10.0f * U;
      tempos(s, sizeof s, capF.ini, capF.ini + capF.dur);
      { char v[96]; snprintf(v, sizeof v, i18n("%d segundos, sem som"), (int)((capF.dur + 500) / 1000)); float ws = largE(e, s); T(e, v, tx, yy, tw - ws - 10.0f * U, C2, 1.0f); T(e, s, tx + tw - ws, yy, ws + 2.0f, C2, 1.0f); }
      yy += altE(e);
    }
    yy += 14.0f * U;
    if (!c && capF.tipo == LMF_MEU) {
      const char *b1 = i18n("Voltar para a capa"), *b2 = i18n("Usar esta parte");
      float w1 = fminf(botaoW(b1, "aj_image", 46), q);
      botao(V_TIRAR, 0, x, yy, w1, 46, b1, "aj_image", B_VIDRO);
      if (comTira) { float w2 = botaoW(b2, "aj_check", 46); if (w1 + w2 + 12.0f * U <= q) botao(V_USAR, 0, x + w1 + 12.0f * U, yy, w2, 46, b2, "aj_check", B_CHEIO); }
    }
    if (!lado) y = yy; }
  if (!c) {
    float h1 = 150.0f * U + 44.0f * U, yy = y;
    GfxRect r = { xr, yy, wr, h1 };
    vidro(r, 30); cartaoQr(xr + 22.0f * U, yy + 22.0f * U, wr - 44.0f * U);
    if (emFoco(V_QR)) anel(r, 30);
    item(V_QR, r, 0, 0);
    yy += h1 + 16.0f * U;
    r = cartao(corpoPasta, xr, yy, wr, 0, 26, 18, 30); yy += r.h + 14.0f * U;
    IC("aj_info", xr + 2.0f * U, yy, 18.0f * U, cAc, 1.0f);
    P(E(14, 0), capAviso[0] ? capAviso : !tem ? i18n("Toque uma música primeiro, depois volte aqui.") : i18n("MP4, WebM ou GIF, até 15 segundos. Fica só neste aparelho e não é enviado a ninguém."), xr + 31.0f * U, yy - 1.0f * U, wr - 31.0f * U, capAviso[0] ? cAcT : C2, 1.0f, 3);
    { const char *k[] = { "OK", foco == V_QR ? i18n("Novo código") : i18n("Escolher"), i18n("Voltar"), i18n("Capa que se move"), NULL }; dicas(k); }
    return;
  }
  if (capAviso[0] || !tem) y += P(E(15, 1), capAviso[0] ? capAviso : i18n("Toque uma música primeiro, depois volte aqui."), xr, y, wr, cAcT, 1.0f, 4) + 12.0f * U;
  int bar = tem && est == 1 && capF.tipo == LMF_MEU && (capNovo || capMexeu || capTotal > capF.dur + 400);
  if (bar && lado) { botao(V_USAR, 0, xr, y, wr, 52, i18n("Usar nesta capa"), "aj_check", B_CHEIO); y += 62.0f * U; }   // sideways a bar at the foot would cover the picture
  { const char *b = i18n("Escolher deste telefone"), *b2 = i18n("Voltar para a capa");
    botao(V_GALERIA, 0, xr, y, wr, 52, b, "aj_images", !tem ? B_OFF : capF.uri[0] ? B_VIDRO : B_CHEIO); y += 62.0f * U;
    if (capF.tipo == LMF_MEU && !capNovo) { botao(V_TIRAR, 0, xr, y, wr, 52, b2, "aj_image", B_VIDRO); y += 62.0f * U; } }
  { GfxRect r = cartao(corpoPasta, xr, y + 4.0f * U, wr, 0, 18, 16, 25); y += r.h + 18.0f * U; }
  y += P(E(14, 0), i18n("MP4, WebM ou GIF, até 15 segundos. Fica só neste aparelho e não é enviado a ninguém."), xr, y, wr, C3, 1.0f, 4);
  { bar = bar && !lado;
    rolaFimDe(lado ? fmaxf(y, yTopo + 18.0f * U - rol + q + 100.0f * U) : y, (bar ? 112.0f : 30.0f) * U);
    if (bar) { float yb = barraBaixo(0); botao(V_USAR, 0, x, yb, w, 52, i18n("Usar nesta capa"), "aj_check", B_CHEIO); } }
}

// --- the piece of the official video ------------------------------------------------------------------------------
static const char *const PEC_N[3] = { "Parte calma", "Refrão", "Fim da música" };
static void cartaPeca(int i, GfxRect r) {
  int f = emFoco(P_0 + i), on = capPe.ini[i] == capF.ini;
  float k = r.h - 16.0f * U, wi = k * 1.45f, tx = r.x + wi + 24.0f * U, dir = r.x + r.w - 14.0f * U;
  TxtEstilo e1 = E(cel() ? 16.0f : 17.0f, 1), e2 = E(14, 0);
  Cor c1 = f ? CPRETO : C1, c2 = f ? (Cor){ 70, 76, 88 } : C2;
  char s[60];
  if (f) { gfx_cor(r, ra(r, 18), 1, 1, 1, 1); anel(r, 18); } else { sub(r, 18, 1.0f); if (on) { gfx_cor(r, ra(r, 18), ac[0], ac[1], ac[2], 0.16f); gfx_anel(r, ra(r, 18), 1.6f, ac[0], ac[1], ac[2], 0.65f); } }
  figuraJpg(capPe.img[i], (GfxRect){ r.x + 8.0f * U, r.y + 8.0f * U, wi, k }, 12.0f * U, 1.0f);
  if (on) { IC("aj_check", dir - 20.0f * U, r.y + (r.h - 20.0f * U) * 0.5f, 20.0f * U, c1, 1.0f); dir -= 28.0f * U; }
  tempos(s, sizeof s, capPe.ini[i], capPe.ini[i] + 8000);
  { float y = r.y + (r.h - altE(e1) - altE(e2)) * 0.5f; T(e1, i18n(PEC_N[i]), tx, y, dir - tx, c1, 1.0f); T(e2, s, tx, y + altE(e1), dir - tx, c2, 1.0f); }
  item(P_0 + i, r, 0, 0);
}
static void telaPeca(void) {
  int c = cel(), lado = !c || largo(), e;
  float x = x0(), w = larg(), y, wl, xr, wr;
  LtItem t;
  char cp[640], s[60];
  int tem = capaDaVez(&t, cp, sizeof cp);
  TxtEstilo ep = E(14, 0);
  e = tem ? lmfilme_pecas(&t, &capPe) : -1;
  if (e == 1 && strcmp(capDe, capPe.id)) { snprintf(capDe, sizeof capDe, "%s", capPe.id); capF = capPe.f; capTotal = capPe.total; capLarg = capPe.larg; capAlt = capPe.alt; capMexeu = 0; }
  if (e == 1) capMostrar(); else lmfilme_provar(NULL);
  rolaComeco();
  y = c ? yTopo + 18.0f * U - rol : 126.0f * U;
  if (e != 1) {
    const char *m = !tem ? i18n("Toque uma música primeiro, depois volte aqui.") : e == 0 ? i18n("Procurando o clipe oficial desta música…")
                  : e == -1 ? i18n("Esta música não tem clipe oficial, ou não dá para ter certeza de qual é.") : i18n("Sem resposta agora. Nos dados do celular isto também fica desligado.");
    float q = (c ? 200.0f : 300.0f) * U;
    GfxRect r = { x + (w - q) * 0.5f, y + 10.0f * U, q, q };
    capaProva(cp, r, 28.0f * U, LMM_PROVA, lmvisual()->capaModo, lmvisual()->capaViva);
    if (e == 0) giro(x + w * 0.5f - 16.0f * U, r.y + q + 24.0f * U, 32.0f * U, cAc, 1.0f);
    y = r.y + q + 72.0f * U;
    { float wt = fminf(fminf(w, 620.0f * U), largE(E(17, 0), m) + 6.0f * U); y += P(E(17, 0), m, x + (w - wt) * 0.5f, y, wt, C1, 1.0f, 5) + 20.0f * U; }
    if (!c) botao(P_NAO, 0, x + (w - botaoW(i18n("Voltar"), NULL, 50)) * 0.5f, y, 0, 50, i18n("Voltar"), NULL, B_VIDRO);
    rolaFimDe(y, 30.0f * U);
    return;
  }
  wl = !c ? fminf(w * 0.62f, (LH - (126.0f + 200.0f) * U) * 16.0f / 9.0f) : lado ? fminf(w * 0.56f, fmaxf(w * 0.34f, (LH - yTopo - 240.0f * U) * 16.0f / 9.0f)) : w;
  xr = lado ? x + wl + 24.0f * U : x; wr = lado ? x + w - xr : w;
  { GfxRect r = { x, y, wl, wl * 9.0f / 16.0f };
    sombraCapa(r); capaProva(cp, r, 26.0f * U, LMM_PROVA, lmvisual()->capaModo, LMM_PARADA); gfx_vidro_aro(r, ra(r, 26), 1.4f, 1, 1, 1, 0.16f);
    if (lado) {
      float h = (r.h - 24.0f * U) / 3.0f; if (h > 92.0f * U) h = 92.0f * U; if (h < 58.0f * U) h = 58.0f * U;
      for (int i = 0; i < 3; i++) cartaPeca(i, (GfxRect){ xr, y + (h + 12.0f * U) * (float)i, wr, h });
      if (y + 3.0f * h + 36.0f * U + altE(ep) * 2.0f < y + r.h) P(ep, i18n("Escolhidas pelo quanto o fim encontra o começo."), xr + 4.0f * U, y + 3.0f * h + 38.0f * U, wr - 8.0f * U, C2, 1.0f, 3);
    }
    y += (lado ? fmaxf(r.h, 3.0f * 58.0f * U + 24.0f * U) : r.h) + (c ? 34.0f : 30.0f) * U; }
  { float h = (c ? 54.0f : 50.0f) * U, a = capTotal > 0 ? ((float)capF.ini + (float)capF.dur * 0.5f) / (float)capTotal : 0.5f, wt;
    TxtEstilo es = E(13, 1);
    tempos(s, sizeof s, capF.ini, capF.ini + capF.dur); wt = largE(es, s) + 22.0f * U;
    { GfxRect p = { anim_clamp(x + w * a - wt * 0.5f, x, x + w - wt), y - 28.0f * U, wt, 23.0f * U }; gfx_cor(p, 0.5f, ac[0], ac[1], ac[2], 1); TC(es, s, p.x + wt * 0.5f, p.y + p.h * 0.5f, wt, cTinta, 1.0f); }
    faixaTempo(capPe.tira, x, y, w, h); y += h + 16.0f * U; }
  if (!lado) for (int i = 0; i < 3; i++) { cartaPeca(i, (GfxRect){ x, y, w, 76.0f * U }); y += 86.0f * U; }
  { const char *n = i18n("Passa sem som, da internet, cada vez. Nada é guardado."), *b1 = i18n("Cancelar"), *b2 = i18n("Usar este trecho");
    if (!c) {
      float w2 = botaoW(b2, "aj_check", 48), w1 = botaoW(b1, NULL, 48);
      botao(P_USAR, 0, x + w - w2, y, w2, 48, b2, "aj_check", B_CHEIO); botao(P_NAO, 0, x + w - w2 - w1 - 12.0f * U, y, w1, 48, b1, NULL, B_VIDRO);
      P(ep, n, x, y + 12.0f * U, w - w1 - w2 - 40.0f * U, C2, 1.0f, 2);
      return;
    }
    y += P(ep, n, x, y, w, C3, 1.0f, 3);
    rolaFimDe(y, 112.0f * U);
    { float yb = barraBaixo(0), w1 = fminf(botaoW(b1, NULL, 52), w * 0.4f);
      botao(P_NAO, 0, x, yb, w1, 52, b1, NULL, B_VIDRO); botao(P_USAR, 0, x + w1 + 10.0f * U, yb, w - w1 - 10.0f * U, 52, b2, "aj_check", B_CHEIO); } }
}

// --- what a press does; 1 = it was for these pages ---------------------------------------------------------------------
static int capaAtivar(int id) {
  LmVisual v = *lmvisual();
  LtItem t;
  if (id >= C_F0 && id < C_F0 + LMM_FORCAS) { v.capaViva = id - C_F0; lmvisual_por(&v); return 1; }
  if (id >= C_M0 && id < C_M0 + LMM_MODOS) { v.capaModo = id - C_M0; lmvisual_por(&v); return 1; }
  if (id >= P_0 && id < P_0 + 3) { if (capF.ini == capPe.ini[id - P_0]) focar(P_USAR, 0); else { capParte(capPe.ini[id - P_0]); capMexeu = 0; } return 1; }
  switch (id) {
    case C_MEUS: v.capaFilme = !v.capaFilme; lmvisual_por(&v); return 1;
    case C_ANIM: v.capaAnimada = !v.capaAnimada; lmvisual_por(&v); lmfilme_rever(); return 1;
    case C_PECA: v.capaPeca = !v.capaPeca; lmvisual_por(&v); lmfilme_rever(); return 1;
    case C_BATE: v.capaBatida = !v.capaBatida; lmvisual_por(&v); return 1;
    case C_ABREV: irMeuVideo(); return 1;
    case C_ABREP: irPeca(); return 1;
    case C_FAIXA: focar(tela == T_PECA ? P_USAR : V_USAR, 0); return 1;
    case V_QR: capLigarTelefone(); return 1;
    case V_GALERIA: capAviso[0] = 0; capEspera = 1; lmfilme_escolher(); return 1;
    case V_USAR: if (lmus_atual(&t)) usarMeu(&t); return 1;
    case V_TIRAR: if (lmus_atual(&t)) { lmfilme_tirar(&t); capNovo = 0; capDe[0] = 0; snprintf(capAviso, sizeof capAviso, "%s", i18n("A capa voltou.")); if (!cel()) focar(V_QR, 0); } return 1;
    case P_USAR: lmfilme_peca_escolher(capPe.id, capF.ini); capSair(); irMove(); focar(C_ABREP, 0); return 1;
    case P_NAO: capSair(); irMove(); focar(C_ABREP, 0); return 1;
    default: return 0;
  }
}
