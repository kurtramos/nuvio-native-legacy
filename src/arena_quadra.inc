// THE COURT (look V2 of the Legacy Arena): the tab "Shots" of the Match centre. Every shot where it was
// taken (home on the left, visitors on the right), the chance of winning as a wave under it, and
// "Replay from here": the shots come back one by one. Data: ArTiro (arena_texto.c). Included by
// jogosui.c after arena_central.inc.
static int    qdPos = -1;                // the shot in hand (index in mc.tiro); -1 = the newest
static int    qdToca;                    // replaying
static Uint32 qdEm;                      // when the shot in hand arrived (the ball in the air)
static int    qdSem[2], qdSoFeitos;      // chips: a team hidden, only the ones that went in
static char   qdJogo[32];

static int mcTemQuadra(void) { return ajustes_arena_design() > 0 && mc.nTiro > 0; }
// The tab takes the whole width, unless the game plays in the small window beside it.
static int qdTelaCheia(void) { return modo == MODO_JOGO && mcAba == MC_QUADRA && mcTemQuadra() && !player_mini_ativo(); }
// On a screen wider than tall the big header of the panel gives its place to the court: a back button
// for the finger and the score beside the tabs stay.
static int qdCompacto(void) { return qdTelaCheia() && NV_TELA_W > NV_TELA_H; }
static float qdCabecalho(float x, float y, float w, GfxRect clip) {   // returns how much the tabs move to the right
  char pc[20], pf[20];
  float rec = 0.0f, h = chipH(), lim;
  TxtLinha a, b, na, nb;
  if (celular()) {
    GfxRect r = { x, y + 2.0f, 60.0f, 60.0f };
    gfx_cor(r, 0.5f, 1, 1, 1, 0.08f); gfx_anel(r, 0.5f, 1.5f, 1, 1, 1, 0.16f);
    gfx_icone((GfxRect){ r.x + 17.0f, r.y + 17.0f, 26.0f, 26.0f }, "aj_chevron-left", 0.96f, 0.97f, 0.98f, 1.0f);
    if (!fechando) alvo((GfxRect){ r.x - 14.0f, r.y - 14.0f, 88.0f, 88.0f }, clip, NULL, ptFechar, 0, 0);
    rec = 80.0f;
  }
  ar_mascarar_placar(mcEsc(), mcJogo.casaPlacar, pc, sizeof pc); ar_mascarar_placar(mcEsc(), mcJogo.foraPlacar, pf, sizeof pf);
  a = txt_linha_cru(TXT_G30B, pc[0] ? pc : "-", TX); b = txt_linha_cru(TXT_G30B, pf[0] ? pf : "-", TX);
  na = esNome(TXT_G21B, &mcJogo, 0, 1, w * 0.13f); nb = esNome(TXT_G21B, &mcJogo, 1, 1, w * 0.13f);
  { float tot = 44.0f + na.w + 14.0f + a.w + 34.0f + b.w + 14.0f + nb.w + 44.0f + 30.0f, xx, cy = y + 60.0f + h * 0.5f;
    lim = limCabecalho(y + 60.0f, h, x + w);
    if (tot < w * 0.42f) {
      GfxRect r = { lim - tot, y + 60.0f + (h - 62.0f) * 0.5f, tot, 62.0f };
      esVidro(r, 31.0f, 0.90f);
      xx = r.x + 15.0f;
      arDesenharEscudo(xx + 18.0f, cy, 36.0f, mcJogo.casa, mcJogo.casaSigla, mcJogo.casaLogo, mcJogo.casaCor); xx += 44.0f;
      txt_desenhar(na, xx, cy - na.h * 0.5f); xx += na.w + 14.0f;
      txt_desenhar(a, xx, cy - a.h * 0.5f); xx += a.w + 10.0f;
      gfx_cor((GfxRect){ xx, cy - 2.0f, 14.0f, 4.0f }, 0.5f, 1, 1, 1, 0.5f); xx += 24.0f;
      txt_desenhar(b, xx, cy - b.h * 0.5f); xx += b.w + 14.0f;
      txt_desenhar(nb, xx, cy - nb.h * 0.5f); xx += nb.w + 8.0f;
      arDesenharEscudo(xx + 18.0f, cy, 36.0f, mcJogo.fora, mcJogo.foraSigla, mcJogo.foraLogo, mcJogo.foraCor);
    } }
  return rec;
}
static int qdVale(int i) {
  const ArTiro *T = &mc.tiro[i];
  return i >= 0 && i < mc.nTiro && !qdSem[T->lado == 2] && (!qdSoFeitos || T->feito);
}
static int qdVizinho(int i, int d) { for (i += d; i >= 0 && i < mc.nTiro; i += d) if (qdVale(i)) return i; return -1; }
static int qdAtual(void) {
  int i = qdPos < 0 || qdPos >= mc.nTiro ? mc.nTiro - 1 : qdPos;
  return qdVale(i) ? i : qdVizinho(i, -1) >= 0 ? qdVizinho(i, -1) : qdVizinho(i, 1);
}
static void qdIr(int i) { if (i < 0) return; qdPos = i; qdEm = agoraQ; }
static void qdTocar(void) {
  if (qdToca) { qdToca = 0; return; }
  if (qdVizinho(qdAtual(), 1) < 0) qdIr(qdVizinho(-1, 1));   // at the end: from the first shot
  else qdIr(qdAtual());
  qdToca = 1;
}
static int qdChips(char rot[][24]) {
  snprintf(rot[0], 24, "%s", i18n(qdToca ? "Pausar" : "Rever daqui"));
  snprintf(rot[1], 24, "%.23s", mc.lado[0].curto[0] ? mc.lado[0].curto : mcJogo.casa);
  snprintf(rot[2], 24, "%.23s", mc.lado[1].curto[0] ? mc.lado[1].curto : mcJogo.fora);
  snprintf(rot[3], 24, "%s", i18n("Só os convertidos"));
  return 4;
}
static int qdChipLigado(int i) { return i == 0 ? qdToca : i == 3 ? qdSoFeitos : !qdSem[i - 1]; }
static void qdAtivarChip(int i) {
  if (i == 0) qdTocar();
  else if (i == 3) qdSoFeitos = !qdSoFeitos;
  else { qdSem[i - 1] = !qdSem[i - 1]; if (qdSem[0] && qdSem[1]) qdSem[2 - i] = 0; }
}
static int qdTecla(SDL_Keycode k) {
  if (k == SDLK_LEFT || k == SDLK_RIGHT) { qdToca = 0; qdIr(qdVizinho(qdAtual(), k == SDLK_LEFT ? -1 : 1)); return 1; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { qdTocar(); return 1; }
  return k == SDLK_DOWN;
}
static void ptQdOnda(int a, int b) {   // a touch on the wave: the shot nearest to that moment
  int m = -1, d = 99999;
  (void)b;
  for (int i = 0; i < mc.nTiro; i++) if (qdVale(i) && abs(mc.tiro[i].ordem - a) < d) { d = abs(mc.tiro[i].ordem - a); m = i; }
  coluna = 2; mcNoChip = 0; qdToca = 0; qdIr(m);
}
static void qdPeriodo(int p, char *d, size_t n) {
  int quartos = mcJogo.esporte == JG_ESP_BASQUETE && !esUniversitario(&mcJogo);
  if (quartos && p > 4) snprintf(d, n, "OT%d", p - 4);
  else snprintf(d, n, quartos ? "Q%d" : "%d", p);
}
static void qdOnda(GfxRect r, int atual, const float *a, const float *b, GfxRect clip) {
  int fina = r.h < 110.0f;   // over the crowd of a short screen: only the wave
  float x0 = r.x + 96.0f, w = r.w - 120.0f, y0 = r.y + (fina ? 9.0f : 52.0f), h = r.h - (fina ? 18.0f : 52.0f + 34.0f), mid = y0 + h * 0.5f, xc = x0 + w * (float)mc.tiro[atual].ordem / 1000.0f;
  int foco = coluna == 2 && !mcNoChip, per = 0;
  TxtLinha t = txt_linha(TXT_G20B, i18n("Como o jogo andou"), TX), s;
  esVidro(r, 20.0f, 0.90f);
  if (foco) gfx_anel(r, 20.0f / r.h, 2.5f, 1, 1, 1, 0.85f);
  if (!fina) txt_desenhar(t, r.x + 22.0f, r.y + 14.0f);
  if (!fina && mc.nWp > 2) { s = txt_linha_corta(TXT_G16B, i18n("chance de vitória, lance a lance"), 169, 182, 198, 255, r.w - t.w - 60.0f); txt_desenhar(s, r.x + 22.0f + t.w + 14.0f, r.y + 14.0f + t.h - s.h - 2.0f); }
  for (float x = x0; x < x0 + w; x += 10.0f) gfx_cor((GfxRect){ x, mid, 4.0f, 1.0f }, 0.0f, 1, 1, 1, 0.20f);
  if (mc.nWp > 2) {
    float bw = w / (float)mc.nWp;
    int onde = (int)((long)mc.tiro[atual].ordem * (mc.nWp - 1) / 1000), v;
    for (int i = 0; i < mc.nWp; i++) {
      float va = (float)mc.wp[i] / 100.0f, vb = i + 1 < mc.nWp ? (float)mc.wp[i + 1] / 100.0f : va, ya = y0 + h * (1.0f - va), yb = y0 + h * (1.0f - vb), x = x0 + bw * (float)i;
      const float *c = va >= 0.5f ? a : b;
      float al = i <= onde ? 1.0f : 0.35f;
      gfx_cor((GfxRect){ x, fminf(ya, mid), bw + 0.5f, fabsf(mid - ya) }, 0.0f, c[0], c[1], c[2], 0.30f * al);
      gfx_cor((GfxRect){ x, fminf(ya, yb) - 1.5f, bw + 1.0f, fabsf(ya - yb) + 3.0f }, 0.0f, c[0], c[1], c[2], al);
      if (mc.wpPer[i] && mc.wpPer[i] != per) {
        char q[12];
        per = mc.wpPer[i]; qdPeriodo(per, q, sizeof q);
        if (i) gfx_cor((GfxRect){ x, y0, 1.0f, h }, 0.0f, 1, 1, 1, 0.12f);
        if (!fina) { TxtLinha tq = txt_linha_cru(TXT_G14B, q, 169, 182, 198, 255); txt_desenhar(tq, x + 6.0f, y0 + h + 8.0f); }
      }
    }
    v = mc.wp[onde < 0 ? 0 : onde];
    for (int sd = 0; sd < 2; sd++) {
      char q[24];
      const float *c = sd ? b : a;
      snprintf(q, sizeof q, "%s %d%%", mc.lado[sd].sigla, sd ? 100 - v : v);
      { TxtLinha tq = txt_linha_corta_cru(TXT_G14B, q, (int)(c[0] * 255), (int)(c[1] * 255), (int)(c[2] * 255), 255, 82.0f); txt_desenhar(tq, r.x + 14.0f, sd ? y0 + h - tq.h : y0); }
    }
  } else {   // hockey has no chance per play: the goals on the line
    gfx_cor((GfxRect){ x0, mid - 2.0f, w, 4.0f }, 0.5f, 1, 1, 1, 0.16f);
    for (int i = 0; i < mc.nTiro; i++) {
      const ArTiro *T = &mc.tiro[i];
      const float *c = T->lado == 2 ? b : a;
      float x = x0 + w * (float)T->ordem / 1000.0f, d = T->feito ? 11.0f : 3.0f;
      gfx_cor((GfxRect){ x - d, mid + (T->lado == 2 ? 14.0f : -14.0f) - d, 2.0f * d, 2.0f * d }, 0.5f, c[0], c[1], c[2], T->feito ? 1.0f : 0.55f);
      if (T->periodo != per) {
        char q[12];
        per = T->periodo; qdPeriodo(per, q, sizeof q);
        if (!fina) { TxtLinha tq = txt_linha_cru(TXT_G14B, q, 169, 182, 198, 255); txt_desenhar(tq, x, y0 + h + 8.0f); }
      }
    }
    for (int sd = 0; sd < 2; sd++) { TxtLinha tq = txt_linha_corta_cru(TXT_G14B, mc.lado[sd].sigla, TX, 80.0f); txt_desenhar(tq, r.x + 16.0f, mid + (sd ? 14.0f : -14.0f) - tq.h * 0.5f); }
  }
  gfx_cor((GfxRect){ xc - 1.5f, y0 - 6.0f, 3.0f, h + 12.0f }, 0.5f, 1, 1, 1, 1.0f);
  gfx_cor((GfxRect){ xc - 8.0f, mid - 8.0f, 16.0f, 16.0f }, 0.5f, 1, 1, 1, 1.0f);
  if (!fechando) for (int i = 0; i < 24; i++) alvo((GfxRect){ x0 + w * (float)i / 24.0f, r.y + (fina ? 0.0f : 44.0f), w / 24.0f, r.h - (fina ? 0.0f : 44.0f) }, clip, NULL, ptQdOnda, (i * 1000 + 500) / 24, 0);
}
static void mcQuadra(GfxRect r, GfxRect clip) {
  float a[3], b[3], hOnda = r.h > 700.0f ? 210.0f : 176.0f, hP, asp, h0, al, d;
  int fina = 0, atual, lugar = mc.tiroGelo ? ARCENA_CESTAS_GELO : ARCENA_CESTAS, mostra;
  GfxRect p;
  if (mcEsc()) { mcAvisoEscondido(r.x, r.y, r.w); return; }
  if (strcmp(qdJogo, mc.eventoId)) { snprintf(qdJogo, sizeof qdJogo, "%s", mc.eventoId); qdPos = -1; qdToca = 0; qdEm = agoraQ; qdSem[0] = qdSem[1] = qdSoFeitos = 0; }
  atual = qdAtual();
  if (atual < 0) return;
  if (qdToca && agoraQ - qdEm > 950u) { int s = qdVizinho(atual, 1); if (s < 0) { qdToca = 0; qdPos = -1; } else { qdIr(s); atual = s; } }
  esCores(&mcJogo, a, b);
  hP = fminf(r.h - hOnda - 14.0f, r.w * 9.0f / 16.0f * 0.985f);
  if (hP < r.w * 0.30f || hP < 260.0f) { fina = 1; hP = fminf(r.h, r.w * 9.0f / 16.0f); hOnda = fmaxf(50.0f, hP * 0.19f); }   // no room for both: a thin wave over the crowd
  // The whole court shows in the first 78 % of the picture: never cut more than the crowd in front.
  p = (GfxRect){ r.x, r.y, r.w, hP };
  if (hP < r.w * 9.0f / 16.0f * (fina ? 0.97f : 0.80f)) { p.w = hP / (9.0f / 16.0f * (fina ? 0.97f : 0.80f)); p.x = r.x + (r.w - p.w) * 0.5f; }
  asp = p.w / p.h; h0 = p.w * 9.0f / 16.0f;
  esTinta(p, 24.0f, a, b, 0.4f);
  { GLuint t = arcena_obter(lugar, 0, asp, p.w * gfx_px_por_unidade(), a, b, agoraQ, reduz(), &al);
    if (t) { gfx_tex_aspect_atual = asp; gfx_rect(p, t, GFX_ARTE_M6, 0, 0, 0, 24.0f / p.h, 1, 1, 1, al); gfx_tex_aspect_atual = 0.0f; } }
#define QD_XY(X_, H_, Z_, x_, y_) do { arcena_projetar(X_, H_, Z_, &x_, &y_); x_ = p.x + x_ * p.w; y_ = p.y + y_ * h0; } while (0)
  d = fmaxf(7.0f, p.w * 0.0062f);
  mostra = qdToca || qdPos >= 0;
  for (int i = 0; i <= (mostra ? atual : mc.nTiro - 1); i++) {
    const ArTiro *T = &mc.tiro[i];
    const float *c = T->lado == 2 ? b : a;
    float x, y;
    if (!qdVale(i)) continue;
    QD_XY(T->x * 0.1f, 0.0f, T->z * 0.1f, x, y);
    if (T->feito) {
      if (!gfx_efeitos_minimos()) gfx_cor((GfxRect){ x - d - 3.0f, y - d * 0.8f - 2.5f, 2.0f * d + 6.0f, 1.6f * d + 5.0f }, 0.5f, 1, 1, 1, 0.95f);
      gfx_cor((GfxRect){ x - d, y - d * 0.8f, 2.0f * d, 1.6f * d }, 0.5f, c[0], c[1], c[2], 1.0f);
    } else {
      gfx_cor((GfxRect){ x - d - 1.0f, y - d * 0.8f - 1.0f, 2.0f * d + 2.0f, 1.6f * d + 2.0f }, 0.5f, 0.02f, 0.02f, 0.04f, 0.42f);
      gfx_anel((GfxRect){ x - d, y - d * 0.8f, 2.0f * d, 1.6f * d }, 0.5f, 3.0f, c[0], c[1], c[2], 1.0f);
    }
  }
  // The shot in hand: a ring, the ball in the air, and what happened.
  { const ArTiro *T = &mc.tiro[atual];
    const float *c = T->lado == 2 ? b : a;
    float x, y, sx = T->x * 0.1f, sz = T->z * 0.1f, gx = T->lado == 2 ? 41.8f : -41.8f, alt = mc.tiroGelo ? 1.0f : 10.0f, f = reduz() ? 1.0f : fminf(1.0f, (float)(agoraQ - qdEm) / 700.0f);
    float dist = sqrtf((sx - gx) * (sx - gx) + sz * sz), pico = mc.tiroGelo ? 0.0f : 4.0f + dist * 0.28f;
    int pts = poucoEfeito() ? 12 : 26;
    if (mc.tiroGelo) gx = T->lado == 2 ? 41.4f : -41.4f;
    QD_XY(sx, 0.0f, sz, x, y);
    gfx_anel((GfxRect){ x - 2.1f * d, y - 1.7f * d, 4.2f * d, 3.4f * d }, 0.5f, 3.0f, 1, 1, 1, 0.95f);
    for (int i = 0; i <= pts; i++) {
      float u = f * (float)i / (float)pts, px, py, e = i == pts ? d * 1.25f : d * 0.30f;
      QD_XY(sx + (gx - sx) * u, (alt - 5.0f) * u + 5.0f * (mc.tiroGelo ? 0.0f : 1.0f) + pico * 4.0f * u * (1.0f - u), sz * (1.0f - u), px, py);
      if (i == pts) { if (f >= 1.0f && !T->feito) break;
        gfx_cor((GfxRect){ px - e - 1.5f, py - e - 1.5f, 2.0f * e + 3.0f, 2.0f * e + 3.0f }, 0.5f, 0.05f, 0.03f, 0.02f, 0.8f);
        if (mc.tiroGelo) gfx_cor((GfxRect){ px - e, py - e * 0.6f, 2.0f * e, 1.2f * e }, 0.5f, 0.08f, 0.08f, 0.10f, 1.0f);
        else gfx_cor((GfxRect){ px - e, py - e, 2.0f * e, 2.0f * e }, 0.5f, 0.95f, 0.45f, 0.16f, 1.0f); }
      else gfx_cor((GfxRect){ px - e, py - e, 2.0f * e, 2.0f * e }, 0.5f, 1, 1, 1, 0.25f + 0.65f * u / (f > 0.01f ? f : 1.0f));
    }
    { char q[12], s[64];
      float bw = fminf(p.w * 0.42f, 460.0f), bx = T->lado == 2 ? x - bw - 3.0f * d : x + 3.0f * d, by, linhas;
      TxtLinha t1 = txt_linha_cru(TXT_G18M, T->texto, TX), t2;
      linhas = t1.w > bw - 36.0f ? 2.0f : 1.0f;
      if (linhas < 2.0f) bw = t1.w + 36.0f;
      if (T->lado == 2) bx = x - bw - 3.0f * d;
      bx = fmaxf(p.x + 12.0f, fminf(bx, p.x + p.w - bw - 12.0f));
      by = fmaxf(p.y + 12.0f, fminf(y - 40.0f, p.y + p.h - 24.0f * linhas - 62.0f - (fina ? hOnda + 4.0f : 0.0f)));
      qdPeriodo(T->periodo, q, sizeof q);
      snprintf(s, sizeof s, "%s \xc2\xb7 %s", T->rel, q);
      esVidro((GfxRect){ bx, by, bw, 24.0f * linhas + 50.0f }, 16.0f, 0.90f);
      gfx_cor((GfxRect){ bx + 10.0f, by + 13.0f, 5.0f, 24.0f * linhas + 24.0f }, 0.5f, c[0], c[1], c[2], 1.0f);
      txt_bloco_corta_cru(TXT_G18M, T->texto, 244, 247, 251, bx + 24.0f, by + 12.0f, bw - 34.0f, 24.0f, 1.0f, 2);
      t2 = txt_linha_cru(TXT_G16B, s, 169, 182, 198, 255);
      txt_desenhar(t2, bx + 24.0f, by + 12.0f + 24.0f * linhas + 5.0f); } }
#undef QD_XY
  if (fina) qdOnda((GfxRect){ p.x + 10.0f, p.y + p.h - hOnda - 8.0f, p.w - 20.0f, hOnda }, atual, a, b, clip);
  else {   // right under the court, and taller when an upright phone has the room
    float y = p.y + hP + 14.0f;
    qdOnda((GfxRect){ r.x, y, r.w, fminf(r.y + r.h - y, fmaxf(hOnda, r.w * 0.62f)) }, atual, a, b, clip);
  }
}
