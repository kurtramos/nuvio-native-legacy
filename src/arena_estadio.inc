// THE STADIUM: the look V2 of the Legacy Arena (Settings > Legacy Arena look). My Arena as a place:
// the score hangs over the court or the field of that sport, the crowd wears the colours of the two
// teams (arcena.c paints it), and everything of the Classic page is still here. TVs, car screens and
// phones held sideways share esLarga; an upright phone or tablet has esEmPe. Included by arena_ui.inc
// after arena_celular.inc, whose pieces (acTxt, acPil, acBotoes, acDest, acProx...) it uses.
//
// SIZES: units of the 1080p mockup. Touch screens draw in the layer of acE(), like the Classic touch
// page; TVs in the Arena's own layer with acQ = 1.
static int  esLigado(void) { return ajustes_arena_design() == 1; }
static int  esPagina(void) { return ajustes_arena_design() > 0 && arAba == AR_ABA_MINHA; }
static int  esCapa(void);                  // the Front page (arena_capa.inc) shares this page: its own first screen
static void cpMedir(void), cpFundo(Uint32 agora), cpFrente(const ArJogo *j, GfxRect clip, Uint32 agora), cpFila(float x0, GfxRect clip);
static int  cpUmaLinha;
static void mcCor(const char *hex, const char *nome, float *r, float *g, float *b);   // arena_central.inc

typedef struct {
  int toque, largo, ag, vivo, esc, tem;    // tem = a featured game
  int lugar, grande;                       // grande = a board with room for names and clock
  float c1[3], c2[3];
  GfxRect img, q;                          // the picture and its board, already scrolled
  float topo, rol, dobra;                  // top of the page, scroll, end of the first screen
  int   tipo, nFila, fila[8];              // the row of games: 1 live, 2 live in the add-ons, 3 next today
  float cartH, yFila, yBot, bh, yMeio, yLeg, legH;
  int   meioAbaixo;                        // the quarters did not fit over the crowd: under the first screen
} EsPag;
static EsPag ES;
static ArResumo esRes;                     // goals and cards (soccer), averages of the season (before the game)
static int  esTemRes;

// --- colours and names ---------------------------------------------------------------
// The colour of a team as light: navy becomes a strong blue, never grey. 0 = black, white or grey, no hue to show.
static int esViva(const char *hex, float *c) {
  unsigned v;
  float mx, mn;
  if (hex[0] == '#') hex++;
  if (strspn(hex, "0123456789abcdefABCDEF") != 6 || hex[6]) return 0;
  v = (unsigned)strtoul(hex, NULL, 16);
  c[0] = (float)(v >> 16) / 255.0f; c[1] = (float)(v >> 8 & 255u) / 255.0f; c[2] = (float)(v & 255u) / 255.0f;
  mx = fmaxf(c[0], fmaxf(c[1], c[2])); mn = fminf(c[0], fminf(c[1], c[2]));
  if (mx < 0.14f || (mx - mn) < mx * 0.28f) return 0;
  if (mx < 0.66f) for (int k = 0; k < 3; k++) c[k] *= 0.66f / mx;
  return 1;
}
static float esLonge(const float *a, const float *b) { return fabsf(a[0] - b[0]) + fabsf(a[1] - b[1]) + fabsf(a[2] - b[2]); }
static void esCores(const ArJogo *j, float *a, float *b) {
  float x[3];
  if (!esViva(j->casaCor, a) && !esViva(j->casaCor2, a)) mcCor(j->casaCor, j->casa, &a[0], &a[1], &a[2]);
  if (!esViva(j->foraCor, b) && !esViva(j->foraCor2, b)) mcCor(j->foraCor, j->fora, &b[0], &b[1], &b[2]);
  if (esLonge(a, b) >= 0.45f) return;   // two blues: the visitors wear their second colour, or go lighter
  if (esViva(j->foraCor2, x) && esLonge(a, x) >= 0.45f) memcpy(b, x, sizeof x);
  else for (int k = 0; k < 3; k++) b[k] += (0.94f - b[k]) * 0.58f;
}
static int esUniversitario(const ArJogo *j) {
  const ArLigaInfo *li = ar_liga_info(j->ligaIdx);
  return li && strstr(li->liga, "college") != NULL;
}
// The whole name; without room "Warriors" instead of "Golden State W...", or the three letters.
static TxtLinha esNome(TxtEstilo e, const ArJogo *j, int sd, int claro, float max) {
  const char *n = sd ? j->fora : j->casa, *s = sd ? j->foraSigla : j->casaSigla, *u = strrchr(n, ' ');
  int eua = j->esporte == JG_ESP_BASQUETE || j->esporte == JG_ESP_HOQUEI || j->esporte == JG_ESP_AMERICANO || j->esporte == JG_ESP_BEISEBOL;
  TxtLinha t = acTxt(e, n, claro, 0);
  if (t.w <= max) return t;
  if (eua && u && !esUniversitario(j)) { t = acTxt(e, u + 1, claro, 0); if (t.w <= max) return t; }
  if (s[0]) { t = acTxt(e, s, claro, 0); if (t.w <= max) return t; }
  return acTxt(e, n, claro, max);
}
static void esVidro(GfxRect r, float raio, float a) {   // dark glass: readable over the crowd and the wood
  gfx_cor(r, raio / r.h, 0.035f, 0.045f, 0.085f, a);
  gfx_anel(r, raio / r.h, 1.5f, 1.0f, 1.0f, 1.0f, 0.15f);
}
static void esTinta(GfxRect r, float raio, const float *a, const float *b, float f) {   // the two colours, from the two sides
  gfx_cor(r, raio / r.h, 0.030f, 0.038f, 0.070f, 0.90f);
  if (!gfx_efeitos_minimos()) {
    gfx_luz_canto(r, raio / r.h, 0.0f, r.h * 0.5f, r.w * 0.55f, a[0], a[1], a[2], f);
    gfx_luz_canto(r, raio / r.h, r.w, r.h * 0.5f, r.w * 0.55f, b[0], b[1], b[2], f);
  }
}
static void esRelogio(const ArJogo *j, char *d, size_t n) {   // "5:23 - 3rd" -> "5:23 · 3rd"
  const char *sep = strstr(j->relogio, " - ");
  if (j->estado == AR_ST_FIM) snprintf(d, n, "%s", i18n("Encerrado"));
  else if (j->estado == AR_ST_AGENDADO) arHoraCurta(j->inicio, d, n);
  else if (sep) snprintf(d, n, "%.*s \xc2\xb7 %s", (int)(sep - j->relogio), j->relogio, sep + 3);
  else snprintf(d, n, "%s", j->relogio[0] ? j->relogio : i18n("AO VIVO"));
}
// "G. Antetokounmpo 24" -> the name and the number.
static int esLider(const char *l, char *nome, size_t n, char *val, size_t nv) {
  const char *u = strrchr(l, ' ');
  if (!l[0]) return 0;
  if (u && u[1] >= '0' && u[1] <= '9' && strlen(u + 1) < 5) { snprintf(nome, n, "%.*s", (int)(u - l), l); snprintf(val, nv, "%s", u + 1); }
  else { snprintf(nome, n, "%s", l); val[0] = 0; }
  return 1;
}

// --- the page: measures, scroll, background ----------------------------------------------
// The picture fills `d`; its colours enter softly. 0 = still being painted.
static int esImagem(GfxRect d, int lugar, int emPe, const float *a, const float *b, float raio, Uint32 agora) {
  float al = 0.0f;
  GLuint t = arcena_obter(lugar, emPe, d.w / d.h, d.w * gfx_px_por_unidade(), a, b, agora, reduz(), &al);
  if (!t) return 0;
  gfx_tex_aspect_atual = d.w / d.h;
  gfx_rect(d, t, GFX_ARTE_M6, 0, 0, 0, raio, 1, 1, 1, al);
  gfx_tex_aspect_atual = 0.0f;
  return 1;
}
static int esFila(void) {   // the row of games of the first screen (keys and drawing use the same)
  int max = ES.largo ? AR_VIVO_N : AR_VIVO_N, add[8];
  ES.nFila = arColetarAoVivo(ES.fila, max); ES.tipo = 1;
  if (!ES.nFila && (ES.nFila = arAddonsAoVivo(add, max))) { ES.tipo = 2; memcpy(ES.fila, add, sizeof add); }
  if (!ES.nFila) {
    ES.tipo = 3;
    for (int p = 0; p < 3; p++)
      for (int i = 0; i < arNJogos && ES.nFila < 4; i++)
        if (arJogos[i].estado == AR_ST_AGENDADO && arPrioJ[i] == p && i != arHeroIdx) ES.fila[ES.nFila++] = i;
  }
  return ES.nFila;
}
static void esMedir(void) {
  float fora = gfx_escala();
  ES.toque = celular() || estreita();
  if (ES.toque) acMedir(fora);
  else {
    acQ = 1.0f; acW = NV_TELA_W; acH = NV_TELA_H; acX0 = xConteudo(); acXf = xFim(); acFimY = acH - 34.0f; acLargo = 1; acBaixo = 0;
  }
  ES.largo = acLargo || (esCapa() && acW > acH * 1.15f);   // the two sheets side by side on any screen held sideways
}
static float esEscala(void) { return ES.toque ? acE() : gfx_escala(); }
static float esExtraH(const ArJogo *j) {   // quarters + last play, in one row or in two
  int per = j->nPer > 0, lan = j->ultimoLance[0] || j->evento[0];
  if (!ES.tem || ES.ag || ES.esc || (!per && !lan)) return 0.0f;
  if (ES.largo) return AP(18.0f + 66.0f);
  return (per ? AP(84.0f) : 0.0f) + (per && lan ? AP(8.0f) : 0.0f) + (lan ? acLance(j, (GfxRect){ 0, 0, acXf - acX0, 0 }, 0) : 0.0f);
}
static int esTemposN(void) {
  int n = 0;
  if (esTemRes) for (int i = 0; i < esRes.nEventos; i++) n += esRes.eventos[i].lado > 0;
  return ES.tem && !ES.ag && !ES.esc && arJogos[arHeroIdx].esporte == JG_ESP_FUTEBOL ? n : 0;
}
static float esAbaixoH(void) {   // what sits between the first screen and the highlights
  float h = 0.0f;
  if (!ES.tem || !ES.largo) return 0.0f;
  if (esCapa()) h += 36.0f + AP(14.0f);
  if (ES.meioAbaixo && esExtraH(&arJogos[arHeroIdx]) > 0.0f) h += esExtraH(&arJogos[arHeroIdx]) + AP(14.0f);
  if (esTemposN()) h += AP(78.0f) + AP(14.0f);
  return h;
}
// The first screen, the scroll and the picture. Runs before the header (the picture is behind it).
static float esYDest, esYProx, esYVivoPe, esYExtraPe;
static ArSeguido esSegs[AR_SEG_N];
static int esNSeg, esProx[8], esNProx, esColsProx;
static float esHeroPe(GfxRect r, GfxRect clip, Uint32 agora, int d);
static void esPreparar(Uint32 agora, float topoY) {
  const ArJogo *j = NULL;
  ArcQuadro b;
  float w, iw, ih, s, fim, f0, f1, vao = AP(24.0f);   // esFundo measured already, in the outer layer (acQ)
  ES.tem = arHeroIdx >= 0 && arHeroIdx < arNJogos;
  ES.esc = ajustes_arena_esconder_placar();
  if (ES.tem) j = &arJogos[arHeroIdx];
  ES.ag = j && j->estado == AR_ST_AGENDADO; ES.vivo = j && j->estado == AR_ST_VIVO;
  if (j) esCores(j, ES.c1, ES.c2);
  else { ES.c1[0] = 0.24f; ES.c1[1] = 0.86f; ES.c1[2] = 0.59f; ES.c2[0] = 0.25f; ES.c2[1] = 0.42f; ES.c2[2] = 0.95f; }
  ES.lugar = ES.ag && ES.largo ? ARCENA_ANTES : arcena_lugar(j ? j->esporte : JG_ESP_OUTRO);
  ES.grande = ES.lugar <= ARCENA_LISO || !ES.largo;
  esFila();
  esNSeg = arena_seguidos(esSegs, AR_SEG_N); if (esNSeg > AR_SEG_N) esNSeg = AR_SEG_N;
  esNProx = arColetarProximos(esProx, AR_PROX_N);
  w = acXf - acX0;
  esColsProx = !ES.largo ? (w >= AP(560.0f) ? 2 : 1) : w >= AP(900.0f) ? (esNProx > 2 ? 3 : 2) : 2;
  ES.topo = topoY / acQ; ES.rol = arRolarY / acQ;
  if (esCapa()) cpMedir();
  else {
  // The picture: as wide as the screen, the board just under the header.
  b = arcena_quadro(ES.lugar, !ES.largo);
  iw = acW * (ES.largo ? 1.0f : 1.24f); ih = iw / arcena_aspecto(ES.lugar, !ES.largo); s = 1.0f;
  if (ES.lugar == ARCENA_ANTES) ES.img = (GfxRect){ 0, 0, iw, ih };
  else {
    float by = b.y * ih, quer = ES.topo - (ES.toque ? 0.0f : 10.0f);
    if (ES.largo && by < quer) { s = fminf(quer / by, 1.10f); iw *= s; ih *= s; by *= s; }
    ES.img = (GfxRect){ (acW - iw) * 0.5f, quer > by ? quer - by : ES.largo ? 0.0f : quer - by, iw, ih };
  }
  ES.q = (GfxRect){ ES.img.x + b.x * iw, ES.img.y + b.y * ih, b.w * iw, b.h * ih };
  }
  if (ES.largo && esCapa()) esYDest = ES.dobra + vao + esAbaixoH();
  else if (ES.largo) {
    float exh = j ? esExtraH(j) : 0.0f;
    ES.dobra = fmaxf(acFimY, ES.topo + AP(300.0f));
    ES.cartH = AP(acBaixo ? 57.0f : 72.0f); ES.yFila = ES.dobra - ES.cartH;
    ES.bh = ES.toque ? AP(acBaixo ? 44.0f : 50.0f) : botaoH() + 8.0f;
    ES.yBot = ES.yFila - AP(22.0f) - AP(acBaixo ? 5.0f : 16.0f) - ES.bh;
    ES.legH = ES.grande ? 36.0f : 84.0f;
    ES.yLeg = ES.q.y + ES.q.h + (acBaixo ? 6.0f : ES.grande ? 12.0f : 18.0f);
    ES.yMeio = ES.yLeg + ES.legH + 14.0f;
    ES.meioAbaixo = ES.yMeio + AP(84.0f) > ES.yBot - 10.0f;
    if (!ES.meioAbaixo) ES.yMeio += fminf(24.0f, (ES.yBot - 10.0f - ES.yMeio - fmaxf(exh, AP(74.0f))) * 0.35f);
    esYDest = ES.dobra + vao + esAbaixoH();
  } else {
    float hh = ES.tem ? esHeroPe((GfxRect){ acX0, ES.q.y, w, 0 }, (GfxRect){ 0 }, agora, 0) : ES.q.h + AP(120.0f);
    ES.cartH = AP(66.0f);
    esYVivoPe = ES.q.y + hh + vao;
    ES.dobra = ES.q.y + hh;
    esYDest = esYVivoPe + AP(35.0f) + (float)(ES.nFila ? ES.nFila : 1) * (ES.cartH + AP(8.0f)) - AP(8.0f) + vao;
    if (esTemposN()) esYDest += AP(92.0f);
  }
  esYProx = esYDest + (arNDest ? acDestH() + vao : 0.0f);
  fim = esYProx + acProxH(esNProx, esNSeg, esColsProx) + AP(10.0f);
  f0 = ES.topo; f1 = ES.topo + 1.0f;
  if (arZona == AR_ZONA_VIVO && !ES.largo) { f0 = esYVivoPe + AP(35.0f) + (float)arFocoVivo * (ES.cartH + AP(8.0f)); f1 = f0 + ES.cartH; }
  else if (arZona == AR_ZONA_DEST) { f0 = esYDest; f1 = esYDest + acDestH(); }
  else if (arZona == AR_ZONA_SEGS) { f0 = esYProx; f1 = esYProx + AP(95.0f); }
  else if (arZona == AR_ZONA_PROX) {
    if (arFocoProx >= esNProx) { f0 = esYProx; f1 = esYProx + AP(47.0f); }
    else { f0 = esYProx + AP(47.0f) + (esNSeg ? AP(52.0f) : 0.0f) + (float)(arFocoProx / esColsProx) * AP(75.0f); f1 = f0 + AP(66.0f); }
  }
  arRolagem(&ES.rol, arLivreY, f0, f1, ES.topo, acFimY, fim);
  arRolarY = ES.rol * acQ;
  ES.img.y -= ES.rol; ES.q.y -= ES.rol; ES.dobra -= ES.rol; ES.yFila -= ES.rol; ES.yBot -= ES.rol; ES.yLeg -= ES.rol; ES.yMeio -= ES.rol;
  esYDest -= ES.rol; esYProx -= ES.rol; esYVivoPe -= ES.rol;
}
static void esFundo(Uint32 agora, float topoY) {
  float fora = gfx_escala();
  int ok = 0;
  esMedir();
  gfx_escala_sair(esEscala());
  esPreparar(agora, topoY);
  gfx_cor((GfxRect){ 0, 0, acW, acH }, 0.0f, 0.012f, 0.016f, 0.036f, 1.0f);
  if (esCapa()) cpFundo(agora);
  else if (ES.img.y + ES.img.h > 0.0f) {
    ok = esImagem(ES.img, ES.lugar, !ES.largo, ES.c1, ES.c2, 0.0f, agora);
    if (!ok && !gfx_efeitos_minimos()) {   // while it is painted: the two lights
      gfx_luz_canto((GfxRect){ 0, 0, acW, acH }, 0.0f, 0.0f, ES.q.y + ES.q.h, acW * 0.5f, ES.c1[0], ES.c1[1], ES.c1[2], 0.35f);
      gfx_luz_canto((GfxRect){ 0, 0, acW, acH }, 0.0f, acW, ES.q.y + ES.q.h, acW * 0.5f, ES.c2[0], ES.c2[1], ES.c2[2], 0.35f);
    }
    if (ok) {   // the bottom melts into the page, and the header stays readable
      float hv = ES.img.h * (ES.largo ? 0.42f : 0.30f), y1 = ES.img.y + ES.img.h * (ES.largo ? 1.0f : 0.868f);   // the floor ends there in the upright pictures
      if (!ES.largo) gfx_cor((GfxRect){ 0, y1, acW, ES.img.y + ES.img.h + 2.0f - y1 }, 0.0f, 0.012f, 0.016f, 0.036f, 1.0f);
      gfx_veu_css((GfxRect){ 0, y1 - hv, acW, hv + 2.0f }, 0, 1.0f, 1.0f, ES.largo && ES.lugar != ARCENA_ANTES ? 0.93f : 0.99f);
      gfx_veu_css((GfxRect){ 0, fmaxf(0.0f, ES.img.y - 1.0f), acW, ES.topo * 1.15f }, 1, 1.0f, 1.0f, ES.lugar >= ARCENA_CAMPO && ES.lugar <= ARCENA_GRAMA ? 0.88f : ES.img.y > 1.0f ? 0.85f : 0.62f);
      if (!poucoEfeito() && ES.lugar != ARCENA_ANTES)   // cameras flashing in the crowd
        for (int i = 0; i < 7; i++) {
          Uint32 t = agora + (Uint32)i * 731u, v = t / 2600u, f = t % 2600u;
          unsigned h = (v * 2654435761u) ^ ((unsigned)i * 40503u);
          float a = f < 260u ? 1.0f - fabsf((float)f - 130.0f) / 130.0f : 0.0f, d = AP(4.0f);
          float px = ES.img.x + ES.img.w * (0.04f + 0.92f * (float)(h % 997u) / 997.0f), py = ES.img.y + ES.img.h * (0.40f + 0.22f * (float)(h / 997u % 991u) / 991.0f);
          if (a > 0.05f && fabsf(px - acW * 0.5f) > ES.q.w * 0.55f) {
            gfx_cor((GfxRect){ px - 3.0f * d, py - 3.0f * d, 6.0f * d, 6.0f * d }, 0.5f, 1, 1, 1, 0.14f * a);
            gfx_cor((GfxRect){ px - d, py - d, 2.0f * d, 2.0f * d }, 0.5f, 1, 1, 1, 0.9f * a);
          }
        }
    }
    // Scrolled: the place steps back, so what is read now (highlights, next games) does not lie over the crowd.
    if (ES.largo && ES.rol > 1.0f && ES.q.h > 1.0f)
      gfx_cor((GfxRect){ 0, 0, acW, acH }, 0.0f, 0.012f, 0.016f, 0.036f, 0.82f * fminf(1.0f, ES.rol / (ES.q.h * 0.6f)));
  }
  gfx_escala_sair(fora);
}

// --- the board ------------------------------------------------------------------------
static struct { char id[32]; int casa, fora, dc, df; unsigned em; } esPt;   // how many points came in
static void esPontos(const ArJogo *j) {
  int c = atoi(j->casaPlacar), f = atoi(j->foraPlacar);
  if (strcmp(esPt.id, j->id)) { snprintf(esPt.id, sizeof esPt.id, "%s", j->id); esPt.casa = c; esPt.fora = f; esPt.dc = esPt.df = 0; esPt.em = 0; return; }
  if (c == esPt.casa && f == esPt.fora) return;
  esPt.dc = c - esPt.casa; esPt.df = f - esPt.fora; esPt.casa = c; esPt.fora = f; esPt.em = j->placarMudouEm;
}
// The score with a short dash (arPlacarPecas keeps wide gaps for the cards): bigger digits on the board.
static float esPecas(TxtEstilo e, const char *a, const char *b, float cx, float cy, int d, float *alt) {
  TxtLinha ta = txt_linha_cru(e, a && a[0] ? a : "-", 255, 255, 255, 255), tb = txt_linha_cru(e, b && b[0] ? b : "-", 255, 255, 255, 255);
  float h = ta.h > tb.h ? ta.h : tb.h, tr = h * 0.20f, v = h * 0.13f, w = ta.w + tb.w + tr + 2.0f * v, x = cx - w * 0.5f, m = ta.w > tb.w ? ta.w : tb.w;
  if (alt) *alt = h;
  if (!d) return 2.0f * m + tr + 2.0f * v;
  x = cx - tr * 0.5f - v;   // the dash in the exact middle of the board
  txt_desenhar(ta, x - ta.w, cy - ta.h * 0.5f);
  gfx_cor((GfxRect){ cx - tr * 0.5f, cy - fmaxf(2.0f, h * 0.025f), tr, fmaxf(4.0f, h * 0.05f) }, 0.5f, 1, 1, 1, 0.55f);
  txt_desenhar(tb, cx + tr * 0.5f + v, cy - tb.h * 0.5f);
  return w;
}
static void esSeloVivo(float cx, float y, const ArJogo *j, float max, Uint32 agora) {   // LIVE + the clock
  char rel[64];
  TxtLinha a = { 0 }, b;
  GfxRect s = { 0, y, 0, AP(23.0f) };
  float w;
  if (ES.vivo) { a = acTxt(TXT_G20B, i18n("AO VIVO"), 1, 0); s.w = a.w + AP(18.0f); }
  esRelogio(j, rel, sizeof rel);
  b = acTxt(TXT_CB_22B, rel, 1, max - s.w - AP(10.0f));
  w = s.w + (s.w > 0 ? AP(8.0f) : 0.0f) + b.w;
  s.x = cx - w * 0.5f;
  if (ES.vivo) {
    gfx_cor(s, 0.5f, 0.93f, 0.22f, 0.27f, !reduz() ? 0.84f + 0.16f * sinf((float)agora * 0.004f) : 1.0f);
    txt_desenhar(a, s.x + AP(9.0f), s.y + (s.h - a.h) * 0.5f);
  }
  txt_desenhar(b, cx + w * 0.5f - b.w, s.y + (s.h - b.h) * 0.5f);
}
static void esPlacar(const ArJogo *j, GfxRect q, GfxRect clip, Uint32 agora) {
  static const TxtEstilo TAM[] = { TXT_V2_NUM150, TXT_W20_HERO, TXT_LOG_COD, TXT_CB_64B, TXT_CB_52B, TXT_LOG_N44, TXT_V2_36B, TXT_G28B };
  float cx = q.x + q.w * 0.5f, d = q.h * (ES.grande ? 0.36f : 0.52f), ex = q.w * (ES.grande ? 0.145f : 0.16f);
  float cy = q.y + q.h * (ES.grande ? (ES.ag ? 0.46f : 0.50f) : 0.5f), larg;
  int barra = ES.grande && !ES.ag && !ES.esc && j->temChance, k = 0;
  if (d > q.w * 0.24f) { d = q.w * 0.24f; ex = q.w * 0.15f; }
  if (ES.grande && ES.largo) cy -= q.h * 0.02f;
  larg = q.w - 2.0f * (ex + d * 0.5f) - AP(12.0f);
  // Points: the half of the board of who scored lights up.
  esPontos(j);
  if (!ES.esc && !ES.ag && !reduz() && esPt.em && agora - esPt.em < 1900u) {
    float a = 1.0f - (float)(agora - esPt.em) / 1900.0f;
    for (int sd = 0; sd < 2; sd++) {
      const float *c = sd ? ES.c2 : ES.c1;
      int dif = sd ? esPt.df : esPt.dc;
      char t[12];
      TxtLinha m;
      float x = sd ? q.x + q.w - ex : q.x + ex;
      if (dif <= 0) continue;
      gfx_cor((GfxRect){ sd ? q.x + q.w * 0.5f : q.x, q.y, q.w * 0.5f, q.h }, 0.0f, c[0], c[1], c[2], 0.55f * a);
      snprintf(t, sizeof t, "+%d", dif);
      m = txt_linha_cru(ES.grande ? TXT_LOG_N44 : TXT_V2_36B, t, 255, 255, 255, 255);
      txt_desenhar_alpha(m, x - m.w * 0.5f, cy - d * 0.55f - m.h - AP(10.0f) * (1.0f - a), a > 0.5f ? 1.0f : a * 2.0f);
    }
  }
  for (int sd = 0; sd < 2; sd++) {
    float x = sd ? q.x + q.w - ex : q.x + ex;
    arDesenharEscudo(x, cy - (ES.grande ? q.h * 0.02f : 0.0f), d, sd ? j->fora : j->casa, sd ? j->foraSigla : j->casaSigla, sd ? j->foraLogo : j->casaLogo, sd ? j->foraCor : j->casaCor);
    if (ES.grande) {
      TxtLinha t = esNome(ES.largo && !acBaixo ? TXT_G26B : TXT_CB_22B, j, sd, 1, 2.0f * ex - AP(8.0f));
      txt_desenhar(t, x - t.w * 0.5f, cy + d * 0.5f + AP(3.0f));
    }
  }
  if (ES.ag) { acMeio(j, cx, cy, larg, ES.esc, clip, agora); return; }
  if (ES.grande) esSeloVivo(cx, q.y + q.h * (acBaixo ? 0.08f : 0.11f), j, q.w - AP(20.0f), agora);
  if (ES.esc) acMeio(j, cx, cy + (ES.grande ? AP(6.0f) : 0.0f), larg, 1, clip, agora);
  else {
    float alt = 0.0f, teto = q.h * (ES.grande ? 0.66f : 1.15f);
    while (k < 7 && (esPecas(TAM[k], j->casaPlacar, j->foraPlacar, 0, 0, 0, &alt) > larg || alt > teto)) k++;
    esPecas(TAM[k], j->casaPlacar, j->foraPlacar, cx, cy + (ES.grande ? q.h * 0.03f : 0.0f), 1, NULL);
  }
  if (barra) {
    float bw = fminf(larg * 0.94f, AP(200.0f)), x = cx - bw * 0.5f, y = q.y + q.h * (acBaixo ? 0.80f : 0.785f), h = AP(5.0f), f = (float)j->chanceCasa / 100.0f;
    char a[12], b[12];
    TxtLinha ta, tb;
    gfx_cor((GfxRect){ x, y, bw * f - 2.0f, h }, 0.5f, ES.c1[0], ES.c1[1], ES.c1[2], 1.0f);
    gfx_cor((GfxRect){ x + bw * f + 2.0f, y, bw * (1.0f - f) - 2.0f, h }, 0.5f, ES.c2[0], ES.c2[1], ES.c2[2], 1.0f);
    snprintf(a, sizeof a, "%d%%", j->chanceCasa); snprintf(b, sizeof b, "%d%%", 100 - j->chanceCasa);
    ta = acTxt(TXT_G16B, a, 1, 0); tb = acTxt(TXT_G16B, b, 1, 0);
    txt_desenhar(ta, x, y + h + AP(2.0f)); txt_desenhar(tb, x + bw - tb.w, y + h + AP(2.0f));
  }
}
// The league, the round, your own channel or who broadcasts it, the stadium; the pin.
static void esOnde(const ArJogo *j, char *d, size_t n) {
  char em[180], *bar;
  if (arHeroCanal.valido) snprintf(em, sizeof em, "%s \xc2\xb7 %s", i18n("Na sua IPTV"), arHeroCanal.nome);
  else { snprintf(em, sizeof em, "%s", j->emissoras); if ((bar = strchr(em, '|'))) *bar = 0; }
  snprintf(d, n, "%s%s%s%s%s%s%s", j->liga, j->rodada[0] ? " \xc2\xb7 " : "", j->rodada, em[0] ? " \xc2\xb7 " : "", em, j->estadio[0] ? " \xc2\xb7 " : "", j->estadio);
}
static float esPino(float x, float cy, const ArJogo *j) {
  if (!arHeroFixo[0] || strcmp(arHeroFixo, j->id)) return 0.0f;
  gfx_icone((GfxRect){ x, cy - AP(6.5f), AP(13.0f), AP(13.0f) }, "aj_pin", 0.95f, 0.95f, 0.94f, 0.95f);
  return AP(19.0f);
}
static void esLegenda(const ArJogo *j, float cx, float y, float max, Uint32 agora) {
  char o[320];
  int pin = arHeroFixo[0] && !strcmp(arHeroFixo, j->id);
  TxtLinha t;
  esOnde(j, o, sizeof o);
  if (ES.grande || ES.ag) {
    GfxRect r = { 0, y, 0, 36.0f };
    t = acTxt(TXT_G20M, o, 1, max - AP(40.0f));
    r.w = t.w + AP(26.0f) + (pin ? AP(19.0f) : 0.0f); r.x = cx - r.w * 0.5f;
    esVidro(r, r.h * 0.5f, 0.70f);
    esPino(r.x + AP(13.0f), y + r.h * 0.5f, j);
    txt_desenhar(t, r.x + r.w - AP(13.0f) - t.w, y + (r.h - t.h) * 0.5f);
    return;
  }
  { GfxRect r = { cx - fminf(max, 760.0f) * 0.5f, y, fminf(max, 760.0f), 84.0f };   // small board: the names and the clock are here
    TxtLinha a = esNome(TXT_G26B, j, 0, 1, r.w * 0.5f - AP(100.0f)), b = esNome(TXT_G26B, j, 1, 1, r.w * 0.5f - AP(100.0f));
    float cy = y + 25.0f;
    esVidro(r, 24.0f, 0.74f);
    esSeloVivo(cx, cy - AP(11.5f), j, AP(170.0f), agora);
    gfx_cor((GfxRect){ r.x + AP(12.0f), cy - AP(8.0f), 6.0f, AP(16.0f) }, 0.5f, ES.c1[0], ES.c1[1], ES.c1[2], 1.0f);
    gfx_cor((GfxRect){ r.x + r.w - AP(12.0f) - 6.0f, cy - AP(8.0f), 6.0f, AP(16.0f) }, 0.5f, ES.c2[0], ES.c2[1], ES.c2[2], 1.0f);
    txt_desenhar(a, r.x + AP(21.0f), cy - a.h * 0.5f);
    txt_desenhar(b, r.x + r.w - AP(21.0f) - b.w, cy - b.h * 0.5f);
    t = acTxt(TXT_G20M, o, 0, r.w - AP(24.0f) - (pin ? AP(19.0f) : 0.0f));
    { float x = cx - (t.w + (pin ? AP(19.0f) : 0.0f)) * 0.5f; x += esPino(x, y + 60.0f, j); txt_desenhar(t, x, y + 60.0f - t.h * 0.5f); }
    if (!ES.esc && j->temChance) {
      float f = (float)j->chanceCasa / 100.0f, bw = r.w - 48.0f;
      gfx_cor((GfxRect){ r.x + 24.0f, y + r.h - 7.0f, bw * f - 2.0f, 5.0f }, 0.5f, ES.c1[0], ES.c1[1], ES.c1[2], 1.0f);
      gfx_cor((GfxRect){ r.x + 24.0f + bw * f + 2.0f, y + r.h - 7.0f, bw * (1.0f - f) - 2.0f, 5.0f }, 0.5f, ES.c2[0], ES.c2[1], ES.c2[2], 1.0f);
    } }
}
// Who leads each team: the number in the team colour, the name, the record of the season.
static int esLideres(const ArJogo *j, GfxRect a, GfxRect b, int d) {
  int tem = 0;
  for (int sd = 0; sd < 2; sd++) {
    GfxRect r = sd ? b : a;
    const float *c = sd ? ES.c2 : ES.c1;
    const char *rec = sd ? j->foraRec : j->casaRec;
    char nome[64], val[8], sub[80];
    float x = r.x + AP(12.0f);
    TxtLinha t;
    if (ES.ag || ES.esc || !esLider(sd ? j->foraLider : j->casaLider, nome, sizeof nome, val, sizeof val)) continue;
    tem = 1;
    if (!d) continue;
    esVidro(r, AP(16.0f), 0.74f);
    if (val[0]) {
      t = txt_linha_cru(r.h > AP(60.0f) ? TXT_V2_NUM : TXT_LOG_N44, val, (int)(c[0] * 255), (int)(c[1] * 255), (int)(c[2] * 255), 255);
      if (t.w > r.w * 0.36f) t = txt_linha_cru(TXT_G28B, val, (int)(c[0] * 255), (int)(c[1] * 255), (int)(c[2] * 255), 255);
      txt_desenhar(t, x, r.y + (r.h - t.h) * 0.5f); x += t.w + AP(10.0f);
    }
    snprintf(sub, sizeof sub, "%s%s%s", sd ? j->foraSigla : j->casaSigla, rec[0] ? " \xc2\xb7 " : "", rec);
    if (r.h > AP(60.0f)) {
      char k[64];
      idioma_maiusc(k, sizeof k, i18n("Em destaque"));
      t = acTxt(TXT_G16B, k, 0, r.x + r.w - AP(10.0f) - x); txt_desenhar(t, x, r.y + AP(11.0f));
      t = acTxt(TXT_CB_22B, nome, 1, r.x + r.w - AP(10.0f) - x); txt_desenhar(t, x, r.y + r.h * 0.5f - t.h * 0.5f + AP(2.0f));
      t = acTxt(TXT_G18M, sub, 0, r.x + r.w - AP(10.0f) - x); txt_desenhar(t, x, r.y + r.h - AP(11.0f) - t.h);
    } else {
      t = acTxt(TXT_CB_22B, nome, 1, r.x + r.w - AP(8.0f) - x);
      if (t.w > r.x + r.w - AP(9.0f) - x) t = acTxt(TXT_V2_KBD18, nome, 1, r.x + r.w - AP(8.0f) - x);
      txt_desenhar(t, x, r.y + r.h * 0.5f - AP(9.0f) - t.h * 0.5f);
      t = acTxt(TXT_G18M, sub, 0, r.x + r.w - AP(8.0f) - x); txt_desenhar(t, x, r.y + r.h * 0.5f + AP(10.0f) - t.h * 0.5f);
    }
  }
  return tem;
}
static void esExtra(const ArJogo *j, GfxRect r) {   // quarters | last play
  int per = j->nPer > 0, lan = j->ultimoLance[0] || j->evento[0];
  GfxRect a = { r.x, r.y, per && lan ? fminf(AP(270.0f), r.w * 0.56f) : r.w, 0 };
  if (per && !lan) { a.w = fminf(r.w, AP(300.0f)); a.x = r.x + (r.w - a.w) * 0.5f; }
  if (!per) {   // only the last play: as wide as its words, one line when it fits
    float tw = (float)txt_linha_cru(TXT_CB_22B, j->ultimoLance[0] ? j->ultimoLance : j->evento, 0, 0, 0, 255).w + AP(32.0f);
    a.w = fminf(r.w, fmaxf(tw, AP(170.0f)));
    acLance(j, (GfxRect){ r.x + (r.w - a.w) * 0.5f, r.y, a.w, tw > r.w ? AP(84.0f) : AP(60.0f) }, 1);
    return;
  }
  esVidro((GfxRect){ per && !lan ? a.x : r.x, r.y, per && !lan ? a.w : r.w, AP(84.0f) }, AP(16.0f), 0.62f);
  if (per) acParciais(j, a, 1);
  if (lan) acLance(j, (GfxRect){ per ? a.x + a.w + 4.0f : r.x, r.y, per ? r.w - a.w - 4.0f : r.w, AP(84.0f) }, 1);
}
// Soccer: goals, cards and changes on a line of the match.
static void esTempos(GfxRect r) {
  const ArJogo *j = &arJogos[arHeroIdx];
  float x0 = r.x + AP(20.0f), w = r.w - AP(40.0f), y = r.y + r.h * 0.5f, max = 90.0f, ate = (float)atoi(j->relogio), ult[2] = { -1e9f, -1e9f };
  if (j->estado == AR_ST_FIM || !ate) ate = 90.0f;
  if (!strcmp(j->relogio, "HT") || !strncmp(j->relogio, "Half", 4)) ate = 45.0f;
  for (int i = 0; i < esRes.nEventos; i++) if ((float)atoi(esRes.eventos[i].minuto) > max) max = (float)atoi(esRes.eventos[i].minuto);
  if (ate > max) max = ate;
  esVidro(r, AP(18.0f), 0.80f);
  gfx_cor((GfxRect){ x0, y - 3.0f, w, 6.0f }, 0.5f, 1, 1, 1, 0.14f);
  gfx_cor((GfxRect){ x0, y - 3.0f, w * ate / max, 6.0f }, 0.5f, 1, 1, 1, 0.75f);
  for (int i = 0; i < esRes.nEventos; i++) {
    const ArEvento *e = &esRes.eventos[i];
    const float *c = e->lado == 2 ? ES.c2 : ES.c1;
    float x = x0 + w * fminf(1.0f, (float)atoi(e->minuto) / max), d = AP(5.0f), tx;
    char t[170];
    TxtLinha tl;
    int s = e->lado == 2;
    if (e->lado <= 0) continue;
    gfx_cor((GfxRect){ x - d - 2.0f, y - d - 2.0f, 2.0f * d + 4.0f, 2.0f * d + 4.0f }, 0.5f, 1, 1, 1, 1.0f);
    gfx_cor((GfxRect){ x - d, y - d, 2.0f * d, 2.0f * d }, 0.5f, c[0], c[1], c[2], 1.0f);
    snprintf(t, sizeof t, "%s %s", e->minuto, e->texto);
    tl = acTxt(TXT_G18M, t, 1, AP(150.0f));
    tx = fmaxf(x0 - AP(8.0f), fminf(x - tl.w * 0.5f, x0 + w + AP(8.0f) - tl.w));
    if (tx < ult[s] + AP(10.0f)) continue;   // no room: the dot stays
    ult[s] = tx + tl.w;
    txt_desenhar(tl, tx, s ? y + AP(10.0f) : y - AP(10.0f) - tl.h);   // home above, away below
  }
}

// --- the buttons in one row ---------------------------------------------------------------
static float esBotW;   // how wide the row came out
static void esBotoes(const ArJogo *j, float cx, float y, float max, float h, GfxRect clip) {
  AcBotao b[6];
  int n = acBotoes(j, b), tv = castui_pode_enviar(), ic = 1;
  float vao = AP(7.0f), s = 0.0f, x;
  TxtEstilo e = ES.toque ? TXT_CB_22B : TXT_G26B;
  for (int t = 0; t < 4; t++) {
    s = tv ? h + vao : 0.0f;
    for (int i = 0; i < n; i++) {
      b[i].w = (float)txt_linha_cru(i ? e : TXT_G26B, b[i].t, 0, 0, 0, 255).w + (ic || !i ? AP(24.0f) : 0.0f) + 2.0f * AP(t < 2 ? 16.0f : 9.0f);
      s += b[i].w + (i ? vao : 0.0f);
    }
    if (s <= max) break;
    if (t == 0) { e = TXT_CB_22B; if (b[0].id == AC_B_VER) snprintf(b[0].t, sizeof b[0].t, "%s", i18n("Assistir")); }
    if (t == 1) ic = 0;
    if (t == 2) e = TXT_G20B;
  }
  if (s > max) { float k = (max - (tv ? h + vao : 0.0f) - vao * (float)(n - 1)) / (s - (tv ? h + vao : 0.0f) - vao * (float)(n - 1)); for (int i = 0; i < n; i++) b[i].w *= k; s = max; }
  acNBot = 0;
  for (int i = 0; i < n; i++) acBot[acNBot++] = b[i].id;
  if (tv) acBot[acNBot++] = AC_B_TV;
  arHeroNBot = acNBot;
  x = cx < 0.0f ? acX0 : cx - s * 0.5f; esBotW = s;   // cx < 0: from the left edge
  for (int i = 0; i < acNBot; i++) {
    GfxRect r = { x, y, i < n ? b[i].w : h, h };
    int foco = arZona == AR_ZONA_HERO && arFocoHero == i;
    if (i) gfx_cor(r, 0.5f, 0.035f, 0.045f, 0.085f, 0.66f);
    if (i < n) acPil(r, ic || !i ? b[i].ic : NULL, b[i].t, i ? e : TXT_G26B, i ? AC_P_VIDRO : AC_P_BRANCA, foco);
    else acPil(r, "aj_cast", NULL, e, AC_P_VIDRO, foco);
    acAlvo(r, clip, arFcHero, arPtHeroBtn, i, 0);
    x += r.w + vao;
  }
}

// --- the row of games -----------------------------------------------------------------------
static void esAtFila(int pos, int k) { if (ES.tipo == 1) arFixarHero(pos, k); else if (ES.tipo == 2) arAtAddVivo(pos, k); else arAtJogo(pos, k); }
static const char *esFilaTitulo(void) { return ES.tipo == 1 ? i18n("Placares ao vivo") : ES.tipo == 2 ? i18n("AO VIVO NOS ADD-ONS") : i18n("Próximos jogos"); }
static void esCartao(GfxRect r, int i, GfxRect clip) {
  int foco = arZona == AR_ZONA_VIVO && arFocoVivo == i;
  float raio = AP(16.0f), pad = AP(12.0f);
  if (r.y > acH || r.y + r.h < clip.y) return;
  if (ES.tipo == 2) {
    const JgJogo *a = &lista[ES.fila[i]];
    TxtLinha tk = txt_linha_corta_cru(TXT_G20B, a->statusTxt[0] ? a->statusTxt : i18n("AO VIVO"), 255, 130, 131, 255, r.w * 0.4f);
    esVidro(r, raio, 0.86f);
    { TxtLinha t = acTxt(TXT_CB_22B, a->titulo, 1, r.w - 2.0f * pad); txt_desenhar(t, r.x + pad, r.y + r.h * 0.32f - t.h * 0.5f);
      t = acTxt(TXT_G20M, a->liga, 0, r.w - 3.0f * pad - tk.w); txt_desenhar(t, r.x + pad, r.y + r.h * 0.70f - t.h * 0.5f); }
    txt_desenhar(tk, r.x + r.w - pad - tk.w, r.y + r.h * 0.70f - tk.h * 0.5f);
  } else {
    const ArJogo *g = &arJogos[ES.fila[i]];
    float a[3], b[3];
    char rel[64], p[2][20];
    TxtLinha k;
    esCores(g, a, b);
    esRelogio(g, rel, sizeof rel);
    esTinta(r, raio, a, b, foco ? 0.62f : 0.42f);
    gfx_anel(r, raio / r.h, 1.5f, 1, 1, 1, 0.14f);
    ar_mascarar_placar(ES.esc, g->casaPlacar, p[0], sizeof p[0]); ar_mascarar_placar(ES.esc, g->foraPlacar, p[1], sizeof p[1]);
    if (ES.largo) {   // the clock above, the two teams one under the other
      k = ES.tipo == 1 ? txt_linha_corta_cru(TXT_G20M, rel, 255, 150, 151, 255, r.w - AP(20.0f)) : txt_linha_corta_cru(TXT_G20M, rel, 61, 220, 151, 255, r.w - AP(20.0f));
      gfx_cor((GfxRect){ r.x, r.y - AP(21.5f), k.w + AP(ES.tipo == 1 ? 22.0f : 12.0f), AP(19.0f) }, 0.5f, 0.03f, 0.035f, 0.07f, 0.72f);
      if (ES.tipo == 1) gfx_cor((GfxRect){ r.x + AP(5.0f), r.y - AP(12.0f) - 4.0f, 8.0f, 8.0f }, 0.5f, 1.0f, 0.33f, 0.36f, 1.0f);
      txt_desenhar(k, r.x + AP(ES.tipo == 1 ? 14.0f : 5.0f), r.y - AP(12.0f) - k.h * 0.5f);
      for (int sd = 0; sd < 2; sd++) {
        float cy = r.y + r.h * (sd ? 0.72f : 0.28f), xf = r.x + r.w - pad;
        if (ES.tipo == 1) {
          TxtLinha s = acTxt(TXT_G26B, ES.esc ? "\xe2\x80\x93" : p[sd], !sd, 0);
          txt_desenhar(s, xf - s.w, cy - s.h * 0.5f); xf -= s.w + AP(8.0f);
        }
        arDesenharEscudo(r.x + pad + AP(11.0f), cy, AP(22.0f), sd ? g->fora : g->casa, sd ? g->foraSigla : g->casaSigla, sd ? g->foraLogo : g->casaLogo, sd ? g->foraCor : g->casaCor);
        { TxtLinha t = esNome(TXT_CB_22B, g, sd, !sd || ES.tipo != 1, xf - r.x - pad - AP(30.0f)); txt_desenhar(t, r.x + pad + AP(30.0f), cy - t.h * 0.5f); }
      }
    } else {          // crest, score | clock, names | score, crest
      float cy = r.y + r.h * 0.5f, lado = AP(12.0f + 34.0f + 8.0f), cx = r.x + r.w * 0.5f, m;
      TxtLinha s[2] = { { 0 }, { 0 } }, nm;
      char ns[176];
      for (int sd = 0; sd < 2; sd++) {
        float ex = sd ? r.x + r.w - AP(29.0f) : r.x + AP(29.0f);
        arDesenharEscudo(ex, cy, AP(34.0f), sd ? g->fora : g->casa, sd ? g->foraSigla : g->casaSigla, sd ? g->foraLogo : g->casaLogo, sd ? g->foraCor : g->casaCor);
        if (ES.tipo == 1) { s[sd] = acTxt(TXT_LOG_N44, ES.esc ? "\xe2\x80\x93" : p[sd], !sd, 0); if (s[sd].w > r.w * 0.2f) s[sd] = acTxt(TXT_G28B, p[sd], !sd, 0);
          txt_desenhar(s[sd], sd ? r.x + r.w - lado - s[sd].w : r.x + lado, cy - s[sd].h * 0.5f); }
      }
      m = r.w - 2.0f * lado - 2.0f * (float)(s[0].w > s[1].w ? s[0].w : s[1].w) - AP(14.0f);
      k = ES.tipo == 1 ? txt_linha_corta_cru(TXT_G20B, rel, 255, 150, 151, 255, m) : txt_linha_corta_cru(TXT_G20B, rel, 61, 220, 151, 255, m);
      txt_desenhar(k, cx - k.w * 0.5f, cy - AP(9.0f) - k.h * 0.5f);
      nm = esNome(TXT_G20M, g, 0, 0, m * 0.5f - AP(5.0f));
      { TxtLinha nb = esNome(TXT_G20M, g, 1, 0, m * 0.5f - AP(5.0f)), pt = acTxt(TXT_G20M, " \xc2\xb7 ", 0, 0);
        float w = nm.w + pt.w + nb.w, x = cx - w * 0.5f;
        (void)ns;
        txt_desenhar(nm, x, cy + AP(10.0f) - nm.h * 0.5f); txt_desenhar(pt, x + nm.w, cy + AP(10.0f) - pt.h * 0.5f); txt_desenhar(nb, x + nm.w + pt.w, cy + AP(10.0f) - nb.h * 0.5f); }
    }
  }
  if (foco) gfx_anel_fora(r, raio / r.h, 3.0f, 3.0f, 1, 1, 1, 0.9f);
  acAlvo(r, clip, arFcVivo, esAtFila, i, ES.tipo == 2 ? lista[ES.fila[i]].id : ES.fila[i]);
}

// --- before the game: the crests, the countdown, the numbers of the season -------------------------
static void esNumeros(const ArJogo *j, GfxRect r) {
  char rot[4][64], va[4][24], vb[4][24];
  int n = 0, max = r.w < AP(400.0f) ? 1 : r.w < AP(600.0f) ? 2 : 4;
#define ES_NUM(k_, a_, b_) do { if (n < max && (a_)[0] && (b_)[0]) { snprintf(rot[n], 64, "%s", k_); snprintf(va[n], 24, "%s", a_); snprintf(vb[n], 24, "%s", b_); n++; } } while (0)
  { char f1[16], f2[16];
    acEstrelaForma(j->casaForma, f1, sizeof f1); acEstrelaForma(j->foraForma, f2, sizeof f2);
    ES_NUM(i18n("Últimos 5 jogos"), f1, f2); }
  if (esTemRes) for (int i = 0; i < esRes.nEstat; i++) ES_NUM(esRes.estatNome[i], esRes.estatCasa[i], esRes.estatFora[i]);
#undef ES_NUM
  if (!n) return;
  esVidro(r, AP(18.0f), 0.74f);
  for (int i = 0; i < n; i++) {
    float cw = (r.w - AP(16.0f)) / (float)n, x = r.x + AP(8.0f) + cw * (float)i + AP(10.0f), w = cw - AP(20.0f), y = r.y + r.h * 0.40f, k = 0.5f;
    double a = atof(va[i]), b = atof(vb[i]);
    char up[72];
    TxtLinha ta = acTxt(TXT_CB_22B, va[i], 1, w * 0.4f), tb = acTxt(TXT_CB_22B, vb[i], 1, w * 0.4f), tr;
    idioma_maiusc(up, sizeof up, rot[i]);
    tr = acTxt(TXT_G14B, up, 0, w - ta.w - tb.w - AP(12.0f));
    if (strchr("WDLVE", va[i][0])) { a = b = 0.001; for (const char *p = va[i]; *p; p++) a += *p == 'W' || *p == 'V'; for (const char *p = vb[i]; *p; p++) b += *p == 'W' || *p == 'V'; }
    if (a + b > 0.0) k = (float)(a / (a + b));
    k = fmaxf(0.06f, fminf(0.94f, k));
    txt_desenhar(ta, x, y - ta.h * 0.5f); txt_desenhar(tb, x + w - tb.w, y - tb.h * 0.5f);
    txt_desenhar(tr, x + (w - tr.w) * 0.5f, y - tr.h * 0.5f);
    gfx_cor((GfxRect){ x, r.y + r.h * 0.72f, w * k - 1.5f, 6.0f }, 0.5f, ES.c1[0], ES.c1[1], ES.c1[2], 1.0f);
    gfx_cor((GfxRect){ x + w * k + 1.5f, r.y + r.h * 0.72f, w * (1.0f - k) - 1.5f, 6.0f }, 0.5f, ES.c2[0], ES.c2[1], ES.c2[2], 1.0f);
  }
}
static void esAntes(const ArJogo *j, GfxRect clip) {
  float w = acXf - acX0, cx = acX0 + w * 0.5f, y0 = ES.topo - ES.rol, y1 = ES.yBot, hN = AP(58.0f), d, meio, cy;
  char t[48], s[80];
  long falta = j->inicio ? (long)(j->inicio - time(NULL)) : 0;
  int conta = falta > 0 && falta < 86400 && strcmp(j->relogio, "Cancelled") && strcmp(j->relogio, "Postponed") && strcmp(j->relogio, "Suspended");
  int numeros = !acBaixo && y1 - y0 > AP(330.0f);
  TxtLinha a, b;
  if (numeros) { esNumeros(j, (GfxRect){ acX0, ES.yFila - AP(22.0f) - AP(14.0f) - hN, w, hN }); y1 = ES.yFila - AP(22.0f + 14.0f + 16.0f) - hN; }
  else y1 = ES.yBot + (ES.toque ? -AP(6.0f) : ES.bh);   // touch: the buttons have a row of their own
  d = fminf(AP(156.0f), (y1 - y0) * 0.52f);
  cy = y0 + (y1 - y0 - AP(58.0f)) * 0.5f;
  for (int sd = 0; sd < 2; sd++) {
    float x = sd ? acXf - w * 0.165f : acX0 + w * 0.165f;
    const char *rec = sd ? j->foraRec : j->casaRec;
    arDesenharEscudo(x, cy, d, sd ? j->fora : j->casa, sd ? j->foraSigla : j->casaSigla, sd ? j->foraLogo : j->casaLogo, sd ? j->foraCor : j->casaCor);
    a = esNome(acBaixo ? TXT_G28B : TXT_V2_NUM, j, sd, 1, w * 0.31f);
    txt_desenhar(a, x - a.w * 0.5f, cy + d * 0.5f + AP(4.0f));
    if (rec[0]) {
      float ry = cy + d * 0.5f + AP(7.0f) + a.h;
      b = acTxt(TXT_CB_22M, rec, 1, 0);
      gfx_cor((GfxRect){ x - b.w * 0.5f - AP(10.0f), ry - 2.0f, b.w + AP(20.0f), b.h + 4.0f }, 0.5f, 0.035f, 0.045f, 0.085f, 0.70f);
      txt_desenhar(b, x - b.w * 0.5f, ry);
    }
  }
  meio = w * 0.34f;
  if (conta) { snprintf(t, sizeof t, "%ld:%02ld:%02ld", falta / 3600, falta / 60 % 60, falta % 60); }
  else arAgendadoTexto(j, 0, t, sizeof t);
  a = txt_linha_cru(acBaixo ? TXT_LOG_COD : TXT_W20_HERO, t, 250, 250, 252, 255);
  if (a.w > meio) a = txt_linha_cru(TXT_LOG_COD, t, 250, 250, 252, 255);
  if (a.w > meio) a = txt_linha_corta_cru(TXT_V2_NUM, t, 250, 250, 252, 255, meio);
  arHoraCurta(j->inicio, s, sizeof s);
  if (conta) { size_t n = strlen(s); snprintf(s + n, sizeof s - n, " \xc2\xb7 %s", i18n("até começar")); }
  b = acTxt(TXT_CB_22M, s, 1, meio);
  { int linha = ES.toque && !numeros;
    float alto = 36.0f + AP(8.0f) + a.h + b.h + (linha ? 0.0f : AP(14.0f) + ES.bh), y = y0 + fmaxf(4.0f, (y1 - y0 - alto) * 0.5f);
    esLegenda(j, cx, y, meio + AP(40.0f), 0); y += 36.0f + AP(8.0f);
    txt_desenhar(a, cx - a.w * 0.5f, y); y += a.h;
    txt_desenhar_alpha(b, cx - b.w * 0.5f, y, 0.85f); y += b.h + AP(14.0f);
    esBotoes(j, cx, linha ? ES.yBot : y, linha ? w : w * 0.42f, ES.bh, clip); }
}

// --- upright: everything one under the other --------------------------------------------------------
static float esHeroPe(GfxRect r, GfxRect clip, Uint32 agora, int d) {
  const ArJogo *j = &arJogos[arHeroIdx];
  int capa = esCapa();   // the leaders are on the sheets
  float y = r.y + ES.q.h + AP(capa ? 14.0f : 8.0f), hL = AP(52.0f), e;
  GfxRect a = { r.x, 0, (r.w - AP(8.0f)) * 0.5f, hL }, b = { r.x + (r.w + AP(8.0f)) * 0.5f, 0, (r.w - AP(8.0f)) * 0.5f, hL };
  if (d) esLegenda(j, r.x + r.w * 0.5f, y, r.w, agora);
  y += 36.0f + AP(capa ? 12.0f : ES.ag ? 20.0f : 78.0f);
  a.y = b.y = y;
  if (!capa && esLideres(j, a, b, d)) y += hL + AP(12.0f);
  y += acBotoesHero(j, r.x, y, r.w, clip, d) + AP(14.0f);
  if (ES.ag && (j->casaForma[0] || esTemRes)) { if (d) esNumeros(j, (GfxRect){ r.x, y, r.w, AP(58.0f) }); y += AP(58.0f + 14.0f); }
  e = esExtraH(j);
  if (e > 0.0f) {
    if (d) {
      GfxRect q = { r.x, y, r.w, 0 };
      esVidro((GfxRect){ r.x, y, r.w, e }, AP(16.0f), 0.80f);
      if (j->nPer > 0) q.y += acParciais(j, q, 1) + AP(8.0f);
      if (j->ultimoLance[0] || j->evento[0]) acLance(j, (GfxRect){ r.x, q.y, r.w, 0 }, 1);
    }
    y += e + AP(14.0f);
  }
  if (ES.esc && !ES.ag) {
    if (d) {
      esVidro((GfxRect){ r.x, y, r.w, AP(52.0f) }, AP(16.0f), 0.74f);
      txt_bloco_corta_cru(TXT_G20M, i18n("Placares escondidos. As parciais e o último lance também."), 214, 222, 234, r.x + AP(14.0f), y + AP(8.0f), r.w - AP(28.0f), AP(18.0f), 1.0f, 2);
    }
    y += AP(66.0f);
  }
  return y - AP(14.0f) - r.y;
}

// WHAT GOES UP UNDER THE HEADER MELTS. The board stands on a picture that goes on behind the header, so
// a score cut in half by a straight line looked broken on the way down to the highlights. How much of a
// piece that starts at `y` (already scrolled) and is `h` tall is still there.
static float esResta(float y, float h) {
  float passou = ES.topo - y, antes = ES.topo - (y + ES.rol);   // some places start a little under the header by design
  if (antes > 0.0f) passou -= antes;
  if (passou <= 0.0f || h <= 0.0f) return 1.0f;
  passou /= h * 0.5f;
  return passou >= 1.0f ? 0.0f : 1.0f - passou * passou * (3.0f - 2.0f * passou);
}
#define ES_MELT(Y_, H_, O_QUE) do { float r_ = ES.largo ? esResta(Y_, H_) : 1.0f, o_ = gfx_opacidade_grupo; \
  if (r_ > 0.01f) { gfx_opacidade_grupo = o_ * r_; O_QUE; gfx_opacidade_grupo = o_; } } while (0)

static void esMinha(Uint32 agora) {
  float fora = gfx_escala(), w, y;
  const ArJogo *j = ES.tem ? &arJogos[arHeroIdx] : NULL;
  GfxRect clip;
  gfx_escala_sair(esEscala());
  w = acXf - acX0;
  clip = (GfxRect){ 0.0f, ES.topo - (ES.toque ? 6.0f : 12.0f), acW, acH - ES.topo + 12.0f };
  gfx_recorte(clip.x, clip.y, clip.w, clip.h);
  if (!j) {
    const char *msg = arena_carregando() ? i18n("Carregando placares da Arena…") : i18n("Nenhum jogo ao vivo agora. Abra Add-ons ou Agenda.");
    TxtLinha m = acTxt(TXT_CB_22B, msg, 1, 0);
    if (m.w <= ES.q.w - AP(28.0f)) txt_desenhar(m, ES.q.x + (ES.q.w - m.w) * 0.5f, ES.q.y + (ES.q.h - m.h) * 0.5f);
    else txt_bloco_corta_cru(TXT_CB_22B, msg, 244, 247, 251, ES.q.x + AP(16.0f), ES.q.y + ES.q.h * 0.5f - AP(28.0f), ES.q.w - AP(32.0f), AP(20.0f), 1.0f, 4);
    arHeroNBot = acNBot = 0;
  } else if (!ES.largo) { if (esCapa()) cpFrente(j, clip, agora); else esPlacar(j, ES.q, clip, agora); esHeroPe((GfxRect){ acX0, ES.q.y, w, 0 }, clip, agora, 1); }
  else if (esCapa()) {
    ES_MELT(ES.q.y, ES.q.h, cpFrente(j, clip, agora));
    ES_MELT(ES.yBot, ES.bh, esBotoes(j, cpUmaLinha ? -1.0f : acX0 + w * 0.5f, ES.yBot, cpUmaLinha ? w * 0.52f : w, ES.bh, clip));
  }
  else if (ES.ag) ES_MELT(ES.topo - ES.rol, ES.yFila + ES.rol - ES.topo, esAntes(j, clip));
  else {
    float lw = fminf(AP(225.0f), w * 0.20f), cw = fminf(AP(480.0f), w - 2.0f * lw - AP(36.0f)), xh = esExtraH(j);
    ES_MELT(ES.q.y, ES.q.h, esPlacar(j, ES.q, clip, agora));
    ES_MELT(ES.yLeg, ES.legH, esLegenda(j, acX0 + w * 0.5f, ES.yLeg, w * 0.66f, agora));
    if (!ES.meioAbaixo) {
      float resta = esResta(ES.yMeio, AP(74.0f)), og = gfx_opacidade_grupo;
      gfx_opacidade_grupo = og * resta;
      esLideres(j, (GfxRect){ acX0, ES.yMeio, lw, AP(74.0f) }, (GfxRect){ acXf - lw, ES.yMeio, lw, AP(74.0f) }, 1);
      if (xh > 0.0f) esExtra(j, (GfxRect){ acX0 + (w - cw) * 0.5f, ES.yMeio, cw, xh });
      else if (ES.esc) { TxtLinha t = acTxt(TXT_G20M, i18n("Placares escondidos. As parciais e o último lance também."), 1, w * 0.6f); esVidro((GfxRect){ acX0 + (w - t.w) * 0.5f - AP(14.0f), ES.yMeio, t.w + AP(28.0f), AP(34.0f) }, AP(17.0f), 0.72f); txt_desenhar(t, acX0 + (w - t.w) * 0.5f, ES.yMeio + (AP(34.0f) - t.h) * 0.5f); }
      gfx_opacidade_grupo = og;
    } else if (acBaixo) {   // a phone held sideways: the leaders on the two sides of the board
      float lb = fminf(AP(190.0f), ES.q.x - acX0 - AP(12.0f)), ly = ES.q.y + ES.q.h - AP(56.0f);
      if (lb > AP(110.0f)) esLideres(j, (GfxRect){ acX0, ly, lb, AP(52.0f) }, (GfxRect){ acXf - lb, ly, lb, AP(52.0f) }, 1);
    }
    ES_MELT(ES.yBot, ES.bh, esBotoes(j, acX0 + w * 0.5f, ES.yBot, w, ES.bh, clip));
  }
  // The row of games.
  if (ES.largo && esCapa()) {
    cpFila(cpUmaLinha && j ? acX0 + esBotW + AP(30.0f) : acX0, clip);
    y = ES.dobra + AP(24.0f);
    if (j) { esLegenda(j, acX0 + w * 0.5f, y, w, agora); y += 36.0f + AP(14.0f); }
    if (j && esExtraH(j) > 0.0f) { esExtra(j, (GfxRect){ acX0, y, w, 0 }); y += AP(84.0f + 14.0f); }
    if (esTemposN()) esTempos((GfxRect){ acX0, y, w, AP(78.0f) });
  } else if (ES.largo) {
    int n = ES.nFila, cols = n < 4 ? 4 : n;
    float vao = AP(13.0f), cw = (w - vao * (float)(cols - 1)) / (float)cols;
    if (cw < AP(150.0f)) { cols = (int)((w + vao) / (AP(150.0f) + vao)); if (cols < 1) cols = 1; if (n > cols) n = cols; cw = (w - vao * (float)(cols - 1)) / (float)cols; }
    float filaOg = gfx_opacidade_grupo;
    acVivoVis = ES.tipo == 3 ? 0 : n;
    gfx_opacidade_grupo = filaOg * esResta(ES.yFila, ES.cartH);
    if (ES.tipo == 2 || (ES.tipo == 3 && n)) { TxtLinha t = acTxt(TXT_G20B, esFilaTitulo(), 1, w); if (ES.tipo == 2) txt_desenhar(t, acX0 + AP(4.0f), ES.yFila - AP(12.0f) - t.h * 0.5f); }
    for (int i = 0; i < n; i++) esCartao((GfxRect){ acX0 + (cw + vao) * (float)i, ES.yFila, cw, ES.cartH }, i, clip);
    gfx_opacidade_grupo = filaOg;
    if (!n) { TxtLinha t = acTxt(TXT_CB_22M, i18n("Sem placares ao vivo agora"), 1, w); txt_desenhar(t, acX0 + (w - t.w) * 0.5f, ES.yFila + ES.cartH * 0.5f - t.h * 0.5f); }
    y = ES.dobra + AP(24.0f);
    if (j && ES.meioAbaixo && esExtraH(j) > 0.0f) { esExtra(j, (GfxRect){ acX0, y, w, 0 }); y += AP(84.0f + 14.0f); }
    if (esTemposN()) esTempos((GfxRect){ acX0, y, w, AP(78.0f) });
  } else {
    TxtLinha t = acTxt(TXT_G28B, esFilaTitulo(), 1, w);
    acVivoVis = ES.tipo == 3 ? 0 : ES.nFila;
    y = esYVivoPe;
    txt_desenhar(t, acX0, y + AP(12.0f) - t.h * 0.5f);
    if (ES.tipo == 1) {
      char q[48];
      TxtLinha c;
      GfxRect r;
      snprintf(q, sizeof q, i18n("%d jogos"), arena_contar_ao_vivo());
      c = acTxt(TXT_G20M, q, 0, 0); r = (GfxRect){ acXf - c.w - AP(14.0f), y, c.w + AP(14.0f), AP(24.0f) };
      txt_desenhar(c, r.x, y + AP(12.0f) - c.h * 0.5f);
      gfx_icone((GfxRect){ acXf - AP(12.0f), y + AP(6.0f), AP(12.0f), AP(12.0f) }, "aj_chevron-right", 0.66f, 0.71f, 0.78f, 0.9f);
      acAlvo(r, clip, NULL, acAtVerVivo, 0, 0);
    }
    y += AP(35.0f);
    if (!ES.nFila) { t = acTxt(TXT_CB_22M, i18n("Sem placares ao vivo agora"), 0, w); txt_desenhar(t, acX0, y); }
    for (int i = 0; i < ES.nFila; i++) esCartao((GfxRect){ acX0, y + (float)i * (ES.cartH + AP(8.0f)), w, ES.cartH }, i, clip);
    if (esTemposN()) esTempos((GfxRect){ acX0, y + (float)ES.nFila * (ES.cartH + AP(8.0f)) + AP(8.0f), w, AP(78.0f) });
  }
  arFxH[AR_FX_DEST] = 0.0f;
  if (arNDest) acDest(acX0, esYDest, w, clip, agora);
  acProx(acX0, esYProx, w, esColsProx, esProx, esNProx, esSegs, esNSeg, clip, agora);
  gfx_sem_recorte();
  gfx_escala_sair(fora);
}

// Goals and averages of the featured game: asked for once, again every minute while it is live.
static void esDados(Uint32 agora) {
  static char id[32];
  static Uint32 em;
  const ArJogo *j;
  const ArLigaInfo *li;
  if (!esPagina() || arModal != AR_MOD_NADA || modo == MODO_JOGO || arHeroIdx < 0 || arHeroIdx >= arNJogos) return;
  j = &arJogos[arHeroIdx]; li = ar_liga_info(j->ligaIdx);
  if (!li || li->fonte != AR_FONTE_ESPN || (j->estado != AR_ST_AGENDADO && j->esporte != JG_ESP_FUTEBOL)) { esTemRes = 0; return; }
  if (strcmp(id, j->id)) { snprintf(id, sizeof id, "%s", j->id); em = agora; esTemRes = 0; arena_pedir_resumo(j->ligaIdx, j->id); }
  else if (j->estado == AR_ST_VIVO && agora - em > 60000u) { em = agora; arena_renovar_resumo(j->ligaIdx, j->id); }
  if (arena_resumo(j->id, &esRes, NULL)) esTemRes = 1;
}

// --- D-pad: buttons, row of games, highlights, follow teams, their next games -----------------------------
static void esBaixoDaFila(int nDest, int nProx) {
  if (nDest) { arZona = AR_ZONA_DEST; if (arFocoDest >= nDest) arFocoDest = 0; }
  else { arZona = AR_ZONA_PROX; arFocoProx = nProx > 0 ? 0 : nProx; }
}
static int esTecla(SDL_Keycode k, int ok) {
  int n, nP, nS, nD = arNDest, cols, l = k == SDLK_LEFT, r = k == SDLK_RIGHT, u = k == SDLK_UP, b = k == SDLK_DOWN;
  int lado;   // Front page on a TV: buttons and games in one row
  esMedir(); esFila();
  lado = esCapa() && ES.largo && cpUmaLinha;
  n = ES.tipo == 3 ? ES.nFila : ES.nFila < acVisiveis() || !acVisiveis() ? ES.nFila : acVisiveis();
  nP = arColetarProximos(esProx, AR_PROX_N);
  nS = arena_seguidos(NULL, 0); if (nS > AR_SEG_N) nS = AR_SEG_N;
  cols = esColsProx > 0 ? esColsProx : 1;
  if (arZona == AR_ZONA_VIVO && !n) arZona = AR_ZONA_HERO;
  if (arFocoVivo >= n) arFocoVivo = n ? n - 1 : 0;
  if (arFocoProx > nP) arFocoProx = nP;
  if (arFocoSeg >= nS) arFocoSeg = nS ? nS - 1 : 0;
  if (arFocoDest >= nD) arFocoDest = nD ? nD - 1 : 0;
  switch (arZona) {
    case AR_ZONA_HERO:
      if (arFocoHero >= arHeroNBot) arFocoHero = arHeroNBot > 0 ? arHeroNBot - 1 : 0;
      if (u) arZona = AR_ZONA_ABAS;
      else if (b) { if (n && !lado) { arZona = AR_ZONA_VIVO; if (!ES.largo) arFocoVivo = 0; } else esBaixoDaFila(nD, nP); }
      else if (r && lado && n && arFocoHero + 1 >= arHeroNBot) { arZona = AR_ZONA_VIVO; arFocoVivo = 0; }
      else if (l) { if (arFocoHero > 0) arFocoHero--; else sair = 1; }
      else if (r) { if (arFocoHero + 1 < arHeroNBot) arFocoHero++; }
      else if (ok) arPtHeroBtn(arFocoHero, 0);
      break;
    case AR_ZONA_VIVO:
      if (ok) esAtFila(arFocoVivo, ES.tipo == 2 ? lista[ES.fila[arFocoVivo]].id : ES.fila[arFocoVivo]);
      else if (ES.largo) {
        if (l) { if (arFocoVivo > 0) arFocoVivo--; else if (lado) { arZona = AR_ZONA_HERO; arFocoHero = arHeroNBot > 0 ? arHeroNBot - 1 : 0; } else sair = 1; }
        else if (r) { if (arFocoVivo + 1 < n) arFocoVivo++; }
        else if (u) arZona = lado ? AR_ZONA_ABAS : AR_ZONA_HERO;
        else if (b) esBaixoDaFila(nD, nP);
      } else {
        if (l) sair = 1;
        else if (u) { if (arFocoVivo > 0) arFocoVivo--; else arZona = AR_ZONA_HERO; }
        else if (b) { if (arFocoVivo + 1 < n) arFocoVivo++; else esBaixoDaFila(nD, nP); }
      }
      break;
    case AR_ZONA_DEST:
      if (l) { if (arFocoDest > 0) arFocoDest--; else sair = 1; }
      else if (r) { if (arFocoDest + 1 < nD) arFocoDest++; }
      else if (u) { if (n) { arZona = AR_ZONA_VIVO; if (!ES.largo) arFocoVivo = n - 1; } else arZona = AR_ZONA_HERO; }
      else if (b) { arZona = AR_ZONA_PROX; arFocoProx = nP > 0 ? 0 : nP; }
      else if (ok && nD) arAtDest(arFocoDest, 0);
      break;
    case AR_ZONA_SEGS:
      if (l) { if (arFocoSeg > 0) arFocoSeg--; else sair = 1; }
      else if (r) { if (arFocoSeg + 1 < nS) arFocoSeg++; }
      else if (u) { arZona = AR_ZONA_PROX; arFocoProx = nP; }
      else if (b) { if (nP) { arZona = AR_ZONA_PROX; arFocoProx = 0; } }
      else if (ok && nS) arAtTimeHubSeg(arFocoSeg, 0);
      break;
    default:
      arZona = AR_ZONA_PROX;
      if (arFocoProx >= nP) {   // "+ Follow teams"
        if (u) { if (nD) arZona = AR_ZONA_DEST; else if (n) { arZona = AR_ZONA_VIVO; if (!ES.largo) arFocoVivo = n - 1; } else arZona = AR_ZONA_HERO; }
        else if (b) { if (nS) { arZona = AR_ZONA_SEGS; arFocoSeg = 0; } else if (nP) arFocoProx = 0; }
        else if (l) sair = 1;
        else if (ok) arAbrirTimesModal();
      } else {
        if (u) { if (arFocoProx >= cols) arFocoProx -= cols; else if (nS) arZona = AR_ZONA_SEGS; else arFocoProx = nP; }
        else if (b) { if (arFocoProx + cols < nP) arFocoProx += cols; else if (arFocoProx / cols < (nP - 1) / cols) arFocoProx = nP - 1; }
        else if (l) { if (arFocoProx % cols) arFocoProx--; else sair = 1; }
        else if (r) { if (arFocoProx % cols + 1 < cols && arFocoProx + 1 < nP) arFocoProx++; }
        else if (ok) arAlternarLembreteProx(esProx[arFocoProx]);
      }
  }
  return 1;
}

// --- BEST RIGHT NOW (Live tab): the closest games in large tiles, the usual list under them -------------------
static GfxRect esLR[AR_MAX_JOGOS];         // where each game of the list is (the arrows go to the nearest)
static int esServe(const ArJogo *g) {      // two teams and a score: a tile. Races, fights and PH games keep their card
  const ArLigaInfo *li = ar_liga_info(g->ligaIdx);
  return g->estado == AR_ST_VIVO && g->tipoEvento != AR_EV_CORRIDA && g->tipoEvento != AR_EV_LUTA && !(li && li->ehPh) &&
         g->casa[0] && g->fora[0] && g->casaPlacar[0] >= '0' && g->casaPlacar[0] <= '9' && g->foraPlacar[0] >= '0' && g->foraPlacar[0] <= '9';
}
static int esNota(const ArJogo *g, int prio) {   // 0..100+: how close, how late, whose team
  int esc = ajustes_arena_esconder_placar(), dif = abs(atoi(g->casaPlacar) - atoi(g->foraPlacar)), tot, per = g->nPer;
  float passo, fim;
  if (!esServe(g)) return -1;
  if (esc) return prio == 0 ? 20 : prio == 1 ? 10 : 0;   // the order would tell the score
  switch (g->esporte) {
    case JG_ESP_BASQUETE:  passo = 3.4f; tot = 4; break;
    case JG_ESP_AMERICANO: passo = 4.5f; tot = 4; break;
    case JG_ESP_HOQUEI:    passo = 22.0f; tot = 3; break;
    case JG_ESP_BEISEBOL:  passo = 14.0f; tot = 9; break;
    case JG_ESP_FUTEBOL:   passo = 26.0f; tot = 90; per = atoi(g->relogio); break;
    default:               passo = 12.0f; tot = 4; break;
  }
  fim = fminf(1.0f, (float)per / (float)tot);
  { float n = 74.0f - passo * (float)dif + 26.0f * fim; return (int)(n < 0.0f ? 0.0f : n) + (prio == 0 ? 12 : prio == 1 ? 4 : 0); }
}
// The order is taken once and kept while the list has the focus: a game never moves under the finger.
static char esOrd[64][32];
static int  esOrdN;
static Uint32 esOrdEm;
static void esOrdenar(int *itens, int n) {
  int saida[AR_MAX_JOGOS], m = 0, velho = !esOrdN || (arZona != AR_ZONA_LISTA && agoraQ - esOrdEm > 10000u);
  static unsigned char posto[AR_MAX_JOGOS];
  if (n <= 0) return;
  if (velho) {
    int nota[AR_MAX_JOGOS];
    for (int i = 0; i < n; i++) nota[i] = esNota(&arJogos[itens[i]], arPrioJ[itens[i]]);
    esOrdN = 0; esOrdEm = agoraQ;
    for (int k = 0; k < 3 && k < n; k++) {
      int b = -1;
      for (int i = 0; i < n; i++) if (nota[i] >= 0 && (b < 0 || nota[i] > nota[b])) b = i;
      if (b < 0) break;
      nota[b] = -1; snprintf(esOrd[esOrdN++], 32, "%s", arJogos[itens[b]].id);
    }
  }
  memset(posto, 0, sizeof posto);
  for (int k = 0; k < esOrdN; k++)
    for (int i = 0; i < n; i++) if (!posto[i] && !strcmp(arJogos[itens[i]].id, esOrd[k]) && esServe(&arJogos[itens[i]])) { saida[m++] = itens[i]; posto[i] = 1; break; }
  for (int i = 0; i < n; i++) if (!posto[i]) saida[m++] = itens[i];
  memcpy(itens, saida, (size_t)n * sizeof *itens);
}
static int esLadrilhosN(const int *itens, int n) {
  int k = 0;
  if (!esLigado() || arBuscaN[0]) return 0;
  while (k < 3 && k < n && k < esOrdN && !strcmp(arJogos[itens[k]].id, esOrd[k]) && esServe(&arJogos[itens[k]])) k++;
  return k;
}
static int esLadLargo(float w) { return w / (acQ > 0.0f ? acQ : 1.0f) >= AP(560.0f); }
static float esLadTit(void) { return ES.toque ? AP(36.0f) * acQ : 58.0f; }
// The tile `i` of `n`, in units of the Arena layer (without the scroll).
static GfxRect esLadrilhoRet(int i, int n, float x, float y, float w) {
  float vao = 22.0f, w0 = floorf(w * 0.565f), h0 = fminf(w0 * 9.0f / 16.0f, NV_TELA_H * 0.56f);
  y += esLadTit();
  if (!esLadLargo(w)) { float h = floorf(w * 0.60f); return (GfxRect){ x, y + (float)i * (h + vao), w, h }; }
  if (n == 1) return (GfxRect){ x, y, w, h0 };
  if (n == 2) return (GfxRect){ x + (float)i * (w + vao) * 0.5f, y, (w - vao) * 0.5f, h0 * 0.88f };
  if (!i) return (GfxRect){ x, y, w0, h0 };
  return (GfxRect){ x + w0 + vao, y + (float)(i - 1) * (h0 + vao) * 0.5f, w - w0 - vao, (h0 - vao) * 0.5f };
}
static float esLadrilhosH(int n, float w, int resto) {
  GfxRect r = esLadrilhoRet(n - 1, n, 0, 0, w);
  return r.y + r.h + (resto ? 22.0f + esLadTit() : 24.0f);
}
static void esLadrilho(GfxRect r, const ArJogo *g, int foco, Uint32 agora) {   // in the layer of acE() on touch
  int lugar = arcena_lugar(g->esporte), esc = ajustes_arena_esconder_placar(), menor = r.h < AP(150.0f);
  float a[3], b[3], raio = AP(20.0f), h0, pad = AP(menor ? 12.0f : 16.0f);
  ArcQuadro bq = arcena_quadro(lugar, 0);
  GfxRect q;
  char rel[64], t[180], pc[20], pf[20];
  TxtLinha k, n1, n2;
  static const TxtEstilo TAM[] = { TXT_LOG_COD, TXT_CB_64B, TXT_CB_52B, TXT_LOG_N44, TXT_V2_36B, TXT_G28B, TXT_G21B };
  int e = 0;
  esCores(g, a, b);
  esTinta(r, raio, a, b, 0.55f);
  esImagem(r, lugar, 0, a, b, raio / r.h, agora);
  h0 = r.w / arcena_aspecto(lugar, 0);
  q = (GfxRect){ r.x + bq.x * r.w, r.y + bq.y * h0, bq.w * r.w, bq.h * h0 };
  if (lugar >= ARCENA_CAMPO || menor) {   // the far screen of a stadium is too small here, and on a small card the names need the room: a glass over it
    float cx = lugar >= ARCENA_CAMPO ? q.x + q.w * 0.5f : r.x + r.w * 0.5f; q.w = r.w * 0.42f; q.h = fminf(r.h * 0.34f, q.w * 0.42f); q.x = cx - q.w * 0.5f; q.y = r.y + AP(9.0f);
    esVidro(q, AP(12.0f), 0.80f);
  }
  { float hv = r.h * (menor ? 0.62f : 0.46f); gfx_veu_css((GfxRect){ r.x + 2.0f, r.y + r.h - hv, r.w - 4.0f, hv - 2.0f }, 0, 1.0f, 1.0f, 0.94f); }
  ar_mascarar_placar(esc, g->casaPlacar, pc, sizeof pc); ar_mascarar_placar(esc, g->foraPlacar, pf, sizeof pf);
  { float d = fminf(q.h * 0.62f, q.w * 0.20f), cy = q.y + q.h * 0.5f, alt = 0.0f, larg = q.w - 2.0f * d - q.w * 0.10f;
    arDesenharEscudo(q.x + q.w * 0.04f + d * 0.5f, cy, d, g->casa, g->casaSigla, g->casaLogo, g->casaCor);
    arDesenharEscudo(q.x + q.w * 0.96f - d * 0.5f, cy, d, g->fora, g->foraSigla, g->foraLogo, g->foraCor);
    while (e < 6 && (esPecas(TAM[e], pc, pf, 0, 0, 0, &alt) > larg || alt > q.h * 1.05f)) e++;
    esPecas(TAM[e], pc, pf, q.x + q.w * 0.5f, cy, 1, NULL); }
  // LIVE clock, top left.
  esRelogio(g, rel, sizeof rel);
  k = acTxt(menor ? TXT_G18M : TXT_G20B, rel, 1, q.x - r.x - pad - AP(20.0f));
  if (k.w > 0) {
    GfxRect s = { r.x + pad - AP(2.0f), r.y + pad - AP(2.0f), k.w + AP(16.0f), AP(menor ? 21.0f : 25.0f) };
    gfx_cor(s, 0.5f, 0.93f, 0.22f, 0.27f, 0.95f); txt_desenhar(k, s.x + AP(8.0f), s.y + (s.h - k.h) * 0.5f);
  }
  // The names, and why it is here.
  { TxtEstilo en = menor ? TXT_G26B : ES.toque ? TXT_G28B : TXT_LOG_T34;
    float y2 = r.y + r.h - pad - AP(8.0f), y1 = y2 - AP(menor ? 22.0f : 27.0f), x = r.x + pad, m = (r.w - 2.0f * pad) * 0.5f - AP(10.0f);
    int pcn = atoi(g->casaPlacar), pfn = atoi(g->foraPlacar), nota = esNota(g, 2), chama = esc ? 0 : nota >= 88 ? 3 : nota >= 66 ? 2 : nota >= 45 ? 1 : 0;
    TxtLinha tr = acTxt(en, " \xe2\x80\x93 ", 1, 0);
    n1 = esNome(en, g, 0, 1, m); n2 = esNome(en, g, 1, 1, m);
    txt_desenhar(n1, x, y1 - n1.h * 0.5f); txt_desenhar(tr, x + n1.w, y1 - tr.h * 0.5f); txt_desenhar(n2, x + n1.w + tr.w, y1 - n2.h * 0.5f);
    if (esc) snprintf(t, sizeof t, "%s", g->liga);
    else {
      if (pcn == pfn) snprintf(t, sizeof t, "%s", i18n("Empatado"));
      else snprintf(t, sizeof t, i18n("%s na frente por %d"), pcn > pfn ? (g->casaSigla[0] ? g->casaSigla : g->casa) : (g->foraSigla[0] ? g->foraSigla : g->fora), abs(pcn - pfn));
      { size_t l = strlen(t); snprintf(t + l, sizeof t - l, " \xc2\xb7 %s", g->liga); }
    }
    for (int i = 0; i < chama; i++, x += AP(15.0f)) gfx_icone((GfxRect){ x, y2 - AP(6.5f), AP(13.0f), AP(13.0f) }, "aj_flame", 1.0f, 0.62f, 0.22f, 1.0f);
    if (chama) x += AP(4.0f);
    k = acTxt(menor ? TXT_G18M : TXT_CB_22M, t, 1, r.x + r.w - pad - x); txt_desenhar_alpha(k, x, y2 - k.h * 0.5f, 0.88f); }
  gfx_anel(r, raio / r.h, 1.5f, 1, 1, 1, 0.16f);
  if (foco) gfx_anel_fora(r, raio / r.h, 4.0f, 3.0f, 1, 1, 1, 0.95f);
}
static void esLadrilhos(const int *itens, int n, float x, float y, float w, int resto, GfxRect clip, Uint32 agora) {
  float fora = gfx_escala(), q;
  int esc = ajustes_arena_esconder_placar();
  esMedir(); q = acQ;
  gfx_escala_sair(esEscala());
  { TxtLinha t = acTxt(TXT_G28B, i18n(esc ? "Ao vivo agora" : "Melhores agora"), 1, w / q), s;
    float cy = (y - arRolarY) / q + AP(13.0f);
    txt_desenhar(t, x / q, cy - t.h * 0.5f);
    if (!esc) { s = acTxt(TXT_G20M, i18n("os mais disputados primeiro"), 0, w / q - t.w - AP(12.0f)); txt_desenhar(s, x / q + t.w + AP(11.0f), cy + AP(2.0f) - s.h * 0.5f); }
    if (resto) {
      GfxRect u = esLadrilhoRet(n - 1, n, x, y, w);
      if (!esLadLargo(w) || n != 3) t = acTxt(TXT_G26B, i18n("Também ao vivo"), 1, w / q);
      else { u = esLadrilhoRet(0, n, x, y, w); t = acTxt(TXT_G26B, i18n("Também ao vivo"), 1, w / q); }
      txt_desenhar(t, x / q, (u.y + u.h + 22.0f - arRolarY) / q + AP(11.0f) - t.h * 0.5f);
    } }
  for (int i = 0; i < n; i++) {
    GfxRect r = esLadrilhoRet(i, n, x, y, w), c;
    r.y -= arRolarY;
    if (i < AR_MAX_JOGOS) esLR[i] = r;
    if (r.y > NV_TELA_H * 1.5f || r.y + r.h < 0.0f) continue;
    c = (GfxRect){ r.x / q, r.y / q, r.w / q, r.h / q };
    esLadrilho(c, &arJogos[itens[i]], arZona == AR_ZONA_LISTA && arFocoLista == i, agora);
  }
  gfx_escala_sair(fora);
  gfx_recorte(clip.x, y, clip.w, NV_TELA_H - y);
  for (int i = 0; i < n; i++) alvo(esLR[i], clip, arFcLista, arAtJogo, i, itens[i]);
}
// The arrows by position: the nearest card on that side. 0 = nothing there.
static int esAndar(SDL_Keycode k, int n) {
  GfxRect a;
  int b = -1;
  float melhor = 1e18f;
  if (arFocoLista < 0 || arFocoLista >= n || arFocoLista >= AR_MAX_JOGOS) return 0;
  a = esLR[arFocoLista];
  for (int i = 0; i < n && i < AR_MAX_JOGOS; i++) {
    GfxRect r = esLR[i];
    float dx = (r.x + r.w * 0.5f) - (a.x + a.w * 0.5f), dy = (r.y + r.h * 0.5f) - (a.y + a.h * 0.5f), d, fora;
    int serve = k == SDLK_UP ? r.y + r.h <= a.y + 4.0f : k == SDLK_DOWN ? r.y >= a.y + a.h - 4.0f : k == SDLK_LEFT ? r.x + r.w <= a.x + 4.0f : k == SDLK_RIGHT ? r.x >= a.x + a.w - 4.0f : 0;
    if (i == arFocoLista || !serve || r.w <= 0.0f) continue;
    if (k == SDLK_UP || k == SDLK_DOWN) { d = fabsf(dy); fora = fmaxf(0.0f, fabsf(dx) - (a.w + r.w) * 0.5f + 8.0f); d += fora * 4.0f + fabsf(r.x - a.x) * 0.02f; }
    else { fora = fmaxf(0.0f, fabsf(dy) - (a.h + r.h) * 0.5f + 8.0f); if (fora > 0.0f) continue; d = fabsf(dx) + fabsf(r.y - a.y) * 0.05f; }
    if (d < melhor) { melhor = d; b = i; }
  }
  if (b < 0) return 0;
  arFocoLista = b;
  return 1;
}
