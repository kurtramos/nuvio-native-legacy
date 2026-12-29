// THE FRONT PAGE: the look V3 of the Legacy Arena (Settings > Legacy Arena look). Two sheets in the
// colours of the two teams and the score in huge numbers. One picture and flat shapes: light on small
// boxes. The data, the zones, the buttons and what comes under the first screen are the ones of the
// Stadium (arena_estadio.inc, which includes nothing of its drawing here). Included after it.
//
// SIZES: as in the Stadium, AP() in the layer of esEscala().
static int esCapa(void) { return ajustes_arena_design() == 2; }
static int cpUmaLinha;       // buttons and games side by side (TVs)
static float cpBarra;        // height of the dark strip under the sheets

// A colour that white numbers can sit on: never too light, never black.
static void cpTom(const float *c, float *d) {
  float l = 0.30f * c[0] + 0.59f * c[1] + 0.11f * c[2], k = l > 0.60f ? 0.60f / l : 1.0f, m = l < 0.13f ? 0.13f - l : 0.0f;
  for (int i = 0; i < 3; i++) d[i] = fminf(1.0f, c[i] * k + m);
}
static void cpMedir(void) {   // the first screen: ES.q = the two sheets
  float w = acXf - acX0;
  if (ES.largo) {
    float base = ES.toque ? AP(9.0f) : acH - acFimY;
    ES.dobra = fmaxf(acH, ES.topo + AP(250.0f));
    cpUmaLinha = w >= AP(1000.0f);
    ES.bh = ES.toque ? AP(acBaixo ? 42.0f : 48.0f) : botaoH() + 8.0f;
    if (cpUmaLinha) {
      ES.cartH = AP(56.0f); cpBarra = AP(10.0f) + ES.cartH + base;
      ES.yFila = ES.dobra - base - ES.cartH; ES.yBot = ES.yFila + (ES.cartH - ES.bh) * 0.5f;
    } else {
      ES.cartH = AP(acBaixo ? 44.0f : 50.0f); cpBarra = AP(8.0f) + ES.bh + AP(6.0f) + ES.cartH + base;
      ES.yFila = ES.dobra - base - ES.cartH; ES.yBot = ES.dobra - cpBarra + AP(8.0f);
    }
    ES.q = (GfxRect){ 0, 0, acW, ES.dobra - cpBarra };
  } else {
    cpUmaLinha = 0; cpBarra = 0.0f;
    float livre = acH - ES.topo;   // a short screen (tablet, small phone): the sheets shrink until the first button shows
    ES.q = (GfxRect){ 0, ES.topo, acW, fmaxf(AP(298.0f), fminf(acW * 1.42f, fmaxf(livre - AP(158.0f), fminf(AP(400.0f), livre - AP(97.0f))))) };
  }
  ES.img = ES.q; ES.meioAbaixo = 1; ES.grande = 1;
}
static float cpMeio(void) { float y0 = ES.largo ? ES.topo - ES.rol : ES.q.y; return y0 + (ES.q.y + ES.q.h - y0) * 0.5f; }
static void cpFundo(Uint32 agora) {
  float a[3], b[3], yc = cpMeio(), fim = ES.q.y + ES.q.h, al = 0.0f;
  int lugar = ES.largo ? ARCENA_CAPA : ARCENA_CAPA_PE;
  GfxRect r;
  GLuint t;
  cpTom(ES.c1, a); cpTom(ES.c2, b);
  if (!ES.tem) for (int i = 0; i < 3; i++) { a[i] *= 0.30f; b[i] *= 0.30f; }   // no game: quiet
  if (fim <= 0.0f) return;
  if (ES.largo) {
    float iw = fmaxf(acW, ES.dobra * 16.0f / 9.0f), ih = iw * 9.0f / 16.0f, topo = ES.q.y;
    r = (GfxRect){ (acW - iw) * 0.5f, fminf(topo, fmaxf(yc - ih * 0.5f, topo + ES.q.h - ih)), iw, ih };
  } else { float ih = acW / arcena_aspecto(lugar, 0); r = (GfxRect){ 0, yc - ih * 0.5f, acW, ih }; }
  gfx_recorte(0, 0, acW, fim);
  t = arcena_obter(lugar, 0, r.w / r.h, r.w * gfx_px_por_unidade(), a, b, agora, reduz(), &al);
  if (!t || al < 1.0f) {   // while it is mixed (a moment): the two colours, flat
    if (ES.largo) { gfx_cor((GfxRect){ 0, 0, acW * 0.5f, fim }, 0, a[0] * 0.8f, a[1] * 0.8f, a[2] * 0.8f, 1); gfx_cor((GfxRect){ acW * 0.5f, 0, acW * 0.5f, fim }, 0, b[0] * 0.8f, b[1] * 0.8f, b[2] * 0.8f, 1); }
    else { gfx_cor((GfxRect){ 0, 0, acW, fmaxf(0.0f, yc) }, 0, a[0] * 0.8f, a[1] * 0.8f, a[2] * 0.8f, 1); gfx_cor((GfxRect){ 0, fmaxf(0.0f, yc), acW, fim - fmaxf(0.0f, yc) }, 0, b[0] * 0.8f, b[1] * 0.8f, b[2] * 0.8f, 1); }
  }
  if (t) { gfx_tex_aspect_atual = r.w / r.h; gfx_rect(r, t, GFX_ARTE_M6, 0, 0, 0, 0, 1, 1, 1, al); gfx_tex_aspect_atual = 0.0f; }
  gfx_sem_recorte();
  gfx_veu_css((GfxRect){ 0, 0, acW, ES.topo * 1.1f }, 1, 1.0f, 1.0f, 0.42f);   // the header stays readable
  if (ES.largo) {
    GfxRect k = { 0, fim, acW, cpBarra };
    gfx_cor(k, 0, 0.030f, 0.036f, 0.062f, 1.0f);
  }
}

// --- the numbers: the digits are pictures (icones/cp_0..9), sharp at any size ------------------------------
static int cpSoDigitos(const char *s) { size_t n = strlen(s); return n > 0 && n < 4 && strspn(s, "0123456789") == n; }
static float cpNumeroW(const char *s, float h) {   // h = height of the digits
  static const float L[10] = { 0.8938f, 0.535f, 0.8217f, 0.8514f, 0.9023f, 0.8238f, 0.8471f, 0.7558f, 0.8429f, 0.8471f };
  float w = 0.0f;
  for (; *s; s++) w += (L[*s - '0'] + 0.045f) * h;
  return w - 0.045f * h;
}
static void cpNumero(const char *s, float x, float y, float h) {
  float d = h / 0.9199f;
  char n[8] = "cp_0";
  for (; *s; s++) {
    char um[2] = { *s, 0 };
    float w = cpNumeroW(um, h);
    n[3] = *s;
    gfx_icone((GfxRect){ x + (w - d) * 0.5f, y - (d - h) * 0.5f, d, d }, n, 0.968f, 0.961f, 0.941f, 1.0f);
    x += w + 0.045f * h;
  }
}
static void cpMarca(const ArJogo *j, int sd, float cx, float cy, float d) {   // the crest behind the number
  const char *u = sd ? j->foraLogo : j->casaLogo;
  GLuint t = u[0] ? tex_obter_logo_larg(u, d) : 0;
  float asp, w = d, h = d;
  if (!t) return;
  asp = tex_aspecto(u);
  if (asp > 1.0f) h = d / asp; else if (asp > 0.05f) w = d * asp;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ cx - w * 0.5f, cy - h * 0.5f, w, h }, t, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, 0.20f);
}
static void cpParciais(const ArJogo *j, int sd, char *d, size_t n) {   // "28 · 24 · 23"
  size_t u = 0;
  d[0] = 0;
  for (int i = 0; i < j->nPer && u + 12 < n; i++) u += (size_t)snprintf(d + u, n - u, "%s%s", i ? " \xc2\xb7 " : "", sd ? j->foraPer[i] : j->casaPer[i]);
}
static void cpPilula(const ArJogo *j, float cx, float cy, float max, GfxRect clip, Uint32 agora) {
  float h = AP(acBaixo ? 38.0f : 46.0f);
  if (ES.ag || ES.esc) {   // the countdown, or "Show score"
    float w = fminf(max, AP(ES.ag ? 210.0f : 176.0f)), hh = AP(ES.ag ? 66.0f : 82.0f);
    esVidro((GfxRect){ cx - w * 0.5f, cy - hh * 0.5f, w, hh }, AP(22.0f), 0.86f);
    if (ES.ag) acMeio(j, cx, cy, w - AP(20.0f), ES.esc, clip, agora);
    else { esSeloVivo(cx, cy - hh * 0.5f + AP(6.0f), j, w - AP(16.0f), agora); acMeio(j, cx, cy + AP(13.0f), w - AP(16.0f), 1, clip, agora); }
    return;
  }
  { char rel[64];
    float pt = ES.vivo ? AP(16.0f) : 0.0f, w;
    TxtLinha t;
    GfxRect r;
    esRelogio(j, rel, sizeof rel);
    t = txt_linha_corta_cru(ES.largo && !acBaixo && max > AP(190.0f) ? TXT_G26B : TXT_CB_22B, rel, 16, 18, 26, 255, max - AP(36.0f) - pt);
    w = t.w + pt + AP(36.0f); r = (GfxRect){ cx - w * 0.5f, cy - h * 0.5f, w, h };
    if (!gfx_efeitos_minimos()) gfx_cor((GfxRect){ r.x - AP(3.0f), r.y + AP(3.0f), r.w + AP(6.0f), r.h + AP(4.0f) }, 0.5f, 0, 0, 0, 0.18f);
    gfx_cor(r, 0.5f, 0.99f, 0.99f, 0.985f, 1.0f);
    if (ES.vivo) { float d = AP(8.0f); gfx_cor((GfxRect){ r.x + AP(18.0f), cy - d * 0.5f, d, d }, 0.5f, 0.92f, 0.20f, 0.26f, reduz() ? 1.0f : 0.72f + 0.28f * sinf((float)agora * 0.004f)); }
    txt_desenhar(t, r.x + AP(18.0f) + pt, cy - t.h * 0.5f); }
}
static void cpFrente(const ArJogo *j, GfxRect clip, Uint32 agora) {
  float y0 = ES.largo ? ES.topo - ES.rol + AP(4.0f) : ES.q.y + AP(8.0f), y1 = ES.q.y + ES.q.h, a = y1 - y0, yc = cpMeio();
  float w = acXf - acX0, mw = ES.largo ? w * (cpUmaLinha ? 0.385f : w < AP(560.0f) ? 0.33f : 0.37f) : w * 0.70f, mn = ES.largo ? w * (w < AP(560.0f) ? 0.33f : 0.42f) : w * 0.80f;
  static const TxtEstilo NG[] = { TXT_LOG_COD, TXT_CB_64B, TXT_CB_52B, TXT_LOG_N44, TXT_V2_36B, TXT_G28B };
  int e0 = ES.largo ? (acBaixo ? 3 : ES.toque ? 2 : 0) : 2, numeros = !ES.ag && !ES.esc;
  float pe = numeros && j->temChance ? AP(12.0f) : 0.0f;   // the chance to win is written there
  float hMin = 1e9f;
  esPontos(j);
  for (int k = 0; k < 4; k++) {   // twice: first the size both numbers can have, then the drawing
    int sd = k & 1;
    const char *l = sd ? j->foraLider : j->casaLider, *rec = sd ? j->foraRec : j->casaRec, *pl = sd ? j->foraPlacar : j->casaPlacar;
    char nome[64], val[8], sub[112] = "", per[96] = "";
    int e = e0, dif = sd ? esPt.df : esPt.dc, junta;
    float x = sd ? acXf : acX0, yN, hTxt, hN, yD = 0.0f, x0;
    TxtLinha n, t1 = { 0 }, t2 = { 0 };
    while (e < 5 && acTxt(NG[e], sd ? j->fora : j->casa, 1, 0).w > mn) e++;
    n = esNome(NG[e], j, sd, 1, mn);
    if (numeros && esLider(l, nome, sizeof nome, val, sizeof val)) snprintf(sub, sizeof sub, "%s%s%s", nome, val[0] ? " \xc2\xb7 " : "", val);
    else snprintf(sub, sizeof sub, "%s", rec);
    if (numeros) cpParciais(j, sd, per, sizeof per);
    if (sub[0]) t1 = txt_linha_corta_cru(ES.largo && !ES.toque ? TXT_G26B : TXT_CB_22B, sub, 255, 255, 255, 255, mn);
    if (per[0]) t2 = txt_linha_corta_cru(ES.largo && !ES.toque ? TXT_CB_22B : TXT_G20B, per, 255, 255, 255, 255, mn);
    junta = t1.w > 0 && t2.w > 0 && t1.w + t2.w + AP(12.0f) <= mn && (sd || acBaixo || !ES.largo);   // leader and quarters on one line
    hTxt = n.h * 0.94f + (t1.w > 0 ? t1.h + AP(2.0f) : 0.0f) + (t2.w > 0 && !junta ? t2.h + AP(2.0f) : 0.0f);
    // Home: the name on top, the number under it. Visitors: the other way round.
    if (ES.largo) { hN = fminf(a * 0.62f, a * 0.93f - pe - hTxt - AP(12.0f)); yN = sd ? y1 - a * 0.045f - pe - hTxt : y0; }
    else {
      float meia = AP(acW > AP(330.0f) ? 30.0f : 24.0f);   // half of the clock pill, and air
      hN = fminf(a * 0.30f, a * 0.5f - meia - pe - hTxt - AP(14.0f)); yN = sd ? y1 - AP(10.0f) - pe - hTxt : y0; yD = sd ? yc + meia : yc - meia;
    }
    if (hN < AP(40.0f)) hN = AP(40.0f);
    if (numeros && cpSoDigitos(pl)) { float q = cpNumeroW(pl, 1.0f); if (q * hN > mw) hN = mw / q; }
    if (k < 2) { hMin = fminf(hMin, hN); continue; }
    hN = hMin;
    if (!ES.largo) { if (!sd) yD -= hN; }
    else { float de = sd ? y0 : y0 + hTxt + AP(6.0f), ate = sd ? yN - AP(6.0f) : y1 - a * 0.045f - pe; yD = de + (ate - de - hN) * 0.5f; }
    cpMarca(j, sd, ES.largo ? (sd ? acXf - w * 0.17f : acX0 + w * 0.17f) : (sd ? acX0 + w * 0.22f : acXf - w * 0.22f), ES.largo ? y0 + a * 0.52f : (sd ? yc + a * 0.24f : yc - a * 0.24f), ES.largo ? fminf(a * 0.95f, w * 0.42f) : a * 0.42f);
    if (numeros) {
      if (cpSoDigitos(pl)) { x0 = sd ? x - cpNumeroW(pl, hN) : x; cpNumero(pl, x0, yD, hN); }
      else {   // cricket, a dash: as text
        TxtLinha p = txt_linha_cru(TXT_V2_NUM150, pl[0] ? pl : "\xe2\x80\x93", 247, 245, 240, 255);
        if (p.w > mw) p = txt_linha_corta_cru(TXT_LOG_COD, pl, 247, 245, 240, 255, mw);
        txt_desenhar(p, sd ? x - p.w : x, yD + (hN - p.h) * 0.5f);
      }
      if (dif > 0 && esPt.em && agora - esPt.em < 1900u && !reduz()) {
        char q[12];
        float k = 1.0f - (float)(agora - esPt.em) / 1900.0f;
        TxtLinha p;
        snprintf(q, sizeof q, "+%d", dif);
        p = txt_linha_cru(NG[e0], q, 255, 255, 255, 255);
        txt_desenhar_alpha(p, sd ? x - n.w - p.w - AP(16.0f) : x + n.w + AP(16.0f), yN - AP(6.0f) * (1.0f - k), k > 0.5f ? 1.0f : k * 2.0f);
      }
    } else {
      float d = fminf(hN, mw * 0.8f);
      arDesenharEscudo(sd ? x - mw * 0.5f : x + mw * 0.5f, yD + hN * 0.5f, d, sd ? j->fora : j->casa, sd ? j->foraSigla : j->casaSigla, sd ? j->foraLogo : j->casaLogo, sd ? j->foraCor : j->casaCor);
    }
    txt_desenhar(n, sd ? x - n.w : x, yN); yN += n.h * 0.94f;
    if (junta) {
      float s = t1.w + AP(12.0f) + t2.w, xx = sd ? x - s : x;
      txt_desenhar_alpha(t1, xx, yN + AP(2.0f), 0.92f); txt_desenhar_alpha(t2, xx + t1.w + AP(12.0f), yN + AP(2.0f) + (t1.h - t2.h) * 0.5f, 0.78f);
    } else {
      if (t1.w > 0) { txt_desenhar_alpha(t1, sd ? x - t1.w : x, yN + AP(2.0f), 0.92f); yN += t1.h + AP(2.0f); }
      if (t2.w > 0) txt_desenhar_alpha(t2, sd ? x - t2.w : x, yN + AP(2.0f), 0.78f);
    }
  }
  cpPilula(j, acX0 + w * 0.5f, yc, ES.largo ? w * (w < AP(560.0f) ? 0.31f : 0.24f) : w * 0.72f, clip, agora);
  if (numeros && j->temChance) {   // the chance to win, along the foot of the sheets
    float f = (float)j->chanceCasa / 100.0f, h = AP(3.0f), y = y1 - h;
    char q[12];
    TxtLinha t;
    gfx_cor((GfxRect){ 0, y, acW * f - 2.0f, h }, 0, 1, 1, 1, 0.92f); gfx_cor((GfxRect){ acW * f + 2.0f, y, acW * (1.0f - f) - 2.0f, h }, 0, 1, 1, 1, 0.34f);
    snprintf(q, sizeof q, "%d%%", j->chanceCasa);
    t = acTxt(TXT_G16B, q, 1, 0);
    txt_desenhar_alpha(t, fmaxf(acX0, fminf(acW * f - t.w - AP(5.0f), acXf - t.w)), y - t.h - AP(1.0f), 0.9f);
  }
}
// --- a game of the strip: the clock, and under it crest, score, crest -------------------------------------------
static void cpJogo(GfxRect r, int i, GfxRect clip) {
  const ArJogo *g = &arJogos[ES.fila[i]];
  int foco = arZona == AR_ZONA_VIVO && arFocoVivo == i;
  float d = r.h * 0.50f, cy = r.y + r.h * 0.66f, vao = AP(6.0f), w, x;
  char rel[64], p[2][20], s[48];
  TxtLinha k, t;
  if (foco) { GfxRect f = { r.x - AP(7.0f), r.y - AP(3.0f), r.w + AP(14.0f), r.h + AP(6.0f) }; gfx_cor(f, AP(14.0f) / f.h, 1, 1, 1, 0.12f); gfx_anel(f, AP(14.0f) / f.h, 3.0f, 1, 1, 1, 0.95f); }
  esRelogio(g, rel, sizeof rel);
  k = ES.tipo == 1 ? txt_linha_corta_cru(TXT_G20M, rel, 255, 150, 151, 255, r.w) : txt_linha_corta_cru(TXT_G20M, rel, 61, 220, 151, 255, r.w);
  txt_desenhar(k, r.x + (r.w - k.w) * 0.5f, r.y + r.h * 0.17f - k.h * 0.5f);
  ar_mascarar_placar(ES.esc, g->casaPlacar, p[0], sizeof p[0]); ar_mascarar_placar(ES.esc, g->foraPlacar, p[1], sizeof p[1]);
  if (ES.tipo == 1) snprintf(s, sizeof s, "%s \xe2\x80\x93 %s", ES.esc ? "\xe2\x80\xa2" : p[0], ES.esc ? "\xe2\x80\xa2" : p[1]);
  else snprintf(s, sizeof s, "%s \xe2\x80\x93 %s", g->casaSigla, g->foraSigla);
  t = acTxt(TXT_G26B, s, 1, 0);
  if (t.w > r.w - 2.0f * (d + vao)) t = acTxt(TXT_CB_22B, s, 1, r.w - 2.0f * (d + vao));
  if (t.w >= r.w - 2.0f * (d + vao) - 1.0f) t = acTxt(TXT_G16B, s, 1, r.w - 2.0f * (d + vao));
  w = t.w + 2.0f * (d + vao); x = r.x + (r.w - w) * 0.5f;
  arDesenharEscudo(x + d * 0.5f, cy, d, g->casa, g->casaSigla, g->casaLogo, g->casaCor);
  txt_desenhar(t, x + d + vao, cy - t.h * 0.5f);
  arDesenharEscudo(x + w - d * 0.5f, cy, d, g->fora, g->foraSigla, g->foraLogo, g->foraCor);
  acAlvo(r, clip, arFcVivo, esAtFila, i, ES.fila[i]);
}
static void cpFila(float x0, GfxRect clip) {   // from x0 to the right edge, ending there
  int n = ES.nFila, cabe;
  float reg = acXf - x0, vao = AP(16.0f), min = AP(ES.tipo == 2 ? 190.0f : ES.tipo == 1 ? 128.0f : 150.0f), cw;
  cabe = (int)((reg + vao) / (min + vao)); if (cabe < 1) cabe = 1;
  if (n > cabe) n = cabe;
  acVivoVis = ES.tipo == 3 ? 0 : n;
  if (!n) { TxtLinha t = acTxt(TXT_CB_22M, i18n("Sem placares ao vivo agora"), 0, reg); txt_desenhar(t, cpUmaLinha ? acXf - t.w : x0, ES.yFila + (ES.cartH - t.h) * 0.5f); return; }
  cw = fminf((reg - vao * (float)(n - 1)) / (float)n, AP(ES.tipo == 2 ? 260.0f : 170.0f));
  if (cpUmaLinha) x0 = acXf - (float)n * (cw + vao) + vao; else cw = (reg - vao * (float)(n - 1)) / (float)n;
  for (int i = 0; i < n; i++) {
    GfxRect r = { x0 + (cw + vao) * (float)i, ES.yFila, cw, ES.cartH };
    if (ES.tipo == 2) esCartao(r, i, clip); else cpJogo(r, i, clip);
  }
}
