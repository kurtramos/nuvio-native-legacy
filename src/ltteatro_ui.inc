// THE "THEATRE" LOOK OF LEGACYTUBE (Settings > LegacyTube > Look; included by legacytubeui.c).
//
// HOME is a cinema. The chosen video is on the big screen and its colours light the walls
// (ltteatro.h); the tabs are a list at the left, "Up next" is at the right and the shelves are
// below. Resting on a card puts it on the screen; nothing plays by itself. SUBSCRIPTIONS is a hall
// of posters with the channels under it. The VIDEO PAGE keeps the picture big, with the chapters as
// a strip of film, the comments at the left and Up next at the right; "Lights" darkens everything
// around the video. The other tabs are the Classic ones, inside the dark room.
//
// Sizes are those of the video page (pagEsc): one drawing, measured on a virtual screen. Upright,
// every tab has the same header and the bar of tabs at the bottom.
#define TEA_REPOUSO  350u     // on a card this long before the screen changes
#define TEA_TROCA_MS 380.0f
#define TEA_OV_MS    8000u    // the title over the video goes away
#define TEA_LD(e_)   ((e_) == TXT_AJ_NUM64 ? 72.0f : (e_) == TXT_V2_TIT ? 62.0f : (e_) == TXT_LOG_N44 ? 51.0f : (e_) == TXT_G26B ? 32.0f : 40.0f)

enum { TZ_TOPO, TZ_LISTA, TZ_SEG, TZ_BT, TZ_FILA };   // the zones; TZ_FILA is the content (Z_CONTEUDO)
enum { TS_POSTER, TS_BT, TS_CHIP };                   // in the hall
static struct {
  int z, topo, lista, seg, bt, dedo, entra, abaAnt;
  LtItem it, ant;                 // on the screen, and what was there before
  Uint32 trocaEm;
  char cand[24]; Uint32 candEm;
  int nSeg, segS[2], segI[2];     // Up next: section and column
  float yFilas, listaRol;
  // the light
  char corDe[24];
  float a1[3], a2[3], c1[3], c2[3];
  // the hall
  int hz, hbt, chip;
  float pRol, chipRol;
  // the video page
  int painel, volta, luzes, com, comTopo, cap;
  float capRol, luz, ov;
  Uint32 ovAte, luzEm;
  char pagId[24];
} tea;
#ifdef NV_TOUCH_UI
static ToqueRolagem toqTeaP, toqTeaC, toqTeaL, toqTeaT;   // posters, chips, list, film strip
#endif

static int teaLigado(void) { return modo == LT_VIDEOS && ajustes_lt_design() == 1 && legacytube_disponivel(); }
static int teaInicio(void) { return teaLigado() && aba == ABA_INICIO && !consulta[0]; }
static int teaSala(void) { return teaLigado() && aba == ABA_INSCRICOES && nGrade > 0; }
static int teaPe(void) { return teaLigado() && retrato(); }
static int teaCheio(void) { return teaLigado() && (pag.aberta || teaInicio() || teaSala()); }
static int teaFraca(void) { return ptv_gpu_fraca_atual() || gfx_efeitos_minimos(); }
static int teaCapitulos(void);
static int teaZ(void) {
  if (zona == Z_CONTEUDO) return TZ_FILA;
  if (teaInicio()) return tea.z != TZ_FILA ? tea.z : TZ_BT;
  return tea.z == TZ_LISTA ? TZ_LISTA : TZ_TOPO;   // the other tabs have only the header and the bar
}
static int teaFoco(int z) { return teaZ() == z && !tea.dedo && !menuAberto && !pag.aberta && !teclado_aberto() && !contaModal; }
static void teaSoltarDedo(void) {
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toqTeaP); toquerol_limpar(&toqTeaC); toquerol_limpar(&toqTeaL); toquerol_limpar(&toqTeaT);
#endif
}
static void teaZerar(void) {
  memset(&tea, 0, sizeof tea);
  tea.z = TZ_BT; tea.dedo = movel(); tea.abaAnt = -1;
  teaSoltarDedo();
}
#ifdef NV_TOUCH_UI
// What only this look scrolls. 1 = it took the finger.
static int teaRolar(const PonteiroRolagem *e) {
  ToqueRolagem *t[2] = { NULL, NULL };
  int r = 0;
  if (!teaLigado()) return 0;
  if (pag.aberta) t[0] = teaCapitulos() ? &toqTeaT : NULL;
  else if (teaSala()) { t[0] = &toqTeaP; t[1] = &toqTeaC; }
  else if (teaInicio() && !teaPe()) t[0] = &toqTeaL;
  tea.dedo = movel();
  for (int i = 0; i < 2 && !r; i++)
    if (t[i] && (e->fase == PONT_ROL_INICIO || t[i]->livre)) r = toquerol_evento(t[i], e);
  if (e->fase == PONT_ROL_FIM || e->fase == PONT_ROL_CANCELAR) {   // stops on a poster, on a shelf
    toquerol_limpar(&toqTeaP);
    if (teaInicio() && !teaPe()) toquerol_limpar(&toqV);
  }
  return r;
}
#endif

// --- measures -------------------------------------------------------------------------------
typedef struct {
  float e, W, H, x0, xf;
  int pe, tv;
  LttSala s;
  float hBt, yBt;                     // the row of the title and the buttons
  float cw, ch, gap, cap, txt, rowH, yFila;
  GfxRect lista, seg, topo, barra;    // topo: the first button of the corner (or the upright header)
  float passoL, hL;
} TeaGeo;
static float teaTopoH(void) { return fminf(ALVO_MIN / pagEsc(), 66.0f); }
static float teaCabY(void) { return (NV_CHROME_TOP + NV_CHROME_H + 8.0f) / pagEsc(); }   // under the clock
static float teaTopoY(void) { return (teaCabY() + teaTopoH() + 14.0f) * pagEsc(); }       // upright: where the tabs begin
static GfxRect teaBarra(void) {
  float e = pagEsc(), W = NV_TELA_W / e, H = NV_TELA_H / e, w = fminf(W - 44.0f, 760.0f);
  return (GfxRect){ (W - w) * 0.5f, H - 20.0f - 88.0f, w, 88.0f };
}
static float teaBarraH(void) { return (20.0f + 88.0f + 14.0f) * pagEsc(); }
static TeaGeo teaGeo(void) {
  TeaGeo g;
  memset(&g, 0, sizeof g);
  g.e = pagEsc(); g.W = NV_TELA_W / g.e; g.H = NV_TELA_H / g.e;
  g.pe = retrato(); g.tv = !movel();
  if (g.pe) {
    float pw = g.W * 1.24f, mx = 0.52f * g.H / (0.5541f * 1040.0f / 864.0f);
    if (pw > mx) pw = fmaxf(mx, g.W);
    ltteatro_sala(pw, g.H, 1, &g.s);
    g.s.sala.x = (g.W - pw) * 0.5f; g.s.tela.x += g.s.sala.x;
    g.x0 = 26.0f; g.xf = g.W - 26.0f;
    g.hBt = fminf(ALVO_MIN / g.e, 78.0f);
    g.gap = 18.0f; g.cw = fminf(300.0f, (g.W - 68.0f) / 1.8f); g.ch = g.cw * 9.0f / 16.0f;
    g.cap = 50.0f; g.txt = 72.0f; g.rowH = g.cap + g.ch + g.txt + 26.0f;
    g.topo = (GfxRect){ g.x0, teaCabY(), teaTopoH(), teaTopoH() };
    g.barra = teaBarra();
    return g;
  }
  { int baixo = g.H < 700.0f;   // a phone on its side
    g.x0 = g.tv ? 64.0f : baixo ? 54.0f : 28.0f; g.xf = g.W - g.x0;
    g.hBt = g.tv ? 80.0f : fminf(ALVO_MIN / g.e, 84.0f);
    g.gap = g.tv ? 26.0f : 18.0f;
    g.cw = g.tv ? 304.0f : baixo ? 190.0f : 250.0f; g.ch = g.cw * 9.0f / 16.0f;
    g.cap = baixo ? 30.0f : 34.0f; g.txt = baixo ? 32.0f : 38.0f;
    g.rowH = g.cap + g.ch + g.txt + (g.tv ? 40.0f : 12.0f);
    g.yFila = g.tv ? 808.0f : g.H - g.cap - g.ch - g.txt - 6.0f;
    g.yBt = g.tv ? 706.0f : g.yFila - 8.0f - g.hBt;
    ltteatro_sala(g.W, (g.yBt + (g.tv ? 0.0f : 8.0f)) / 0.644f, 0, &g.s);
    // A square tablet: the screen is as wide as it can be, so everything comes up to it.
    { float y = g.s.tela.y + g.s.tela.h + 16.0f;
      if (!g.tv && y < g.yBt) { g.yFila -= g.yBt - y; g.yBt = y; } }
    g.hL = g.tv ? 62.0f : fminf(ALVO_MIN / g.e, 78.0f);
    g.lista = (GfxRect){ g.tv ? 44.0f : g.x0, g.tv ? 122.0f : 16.0f, g.s.tela.x - (g.tv ? 44.0f : g.x0) - 16.0f, 0.0f };
    g.lista.h = g.yBt - (g.tv ? 26.0f : 16.0f) - g.lista.y;
    g.seg = (GfxRect){ 1650.0f, 138.0f, g.tv ? 230.0f : 0.0f, 0.0f };
    { float d = g.tv ? 56.0f : g.hBt, ant = gfx_escala(), y = g.tv ? 34.0f : (NV_CHROME_TOP + NV_CHROME_H) / g.e + 14.0f, x;
      gfx_escala_sair(g.e);
      x = g.tv ? ilha_limite_dir(0.0f, 100.0f, 22.0f, g.xf) - 2.0f * d - 12.0f : g.xf - d;
      gfx_escala_sair(ant);
      g.topo = (GfxRect){ x, y, d, d }; } }
  return g;
}
static float contY0(void) { return teaPe() ? teaTopoY() : CONT_Y0; }
static float baseY(void) { return teaPe() ? NV_TELA_H - teaBarraH() : BASE_Y; }
static float topoVisY(void) { return teaPe() ? teaTopoY() - 6.0f : NV_CHROME_TOP + NV_CHROME_H + 8.0f; }

// --- the screen -----------------------------------------------------------------------------
static void teaTrocar(const LtItem *it, Uint32 agora) {
  if (!strcmp(it->id, tea.it.id)) return;
  tea.ant = tea.it; tea.it = *it;
  tea.trocaEm = agora ? agora : 1u;
}
static LtItem *teaCartaoFocado(void) {
  Secao *s = fSec >= 0 && fSec < nSecs ? &secs[fSec] : NULL;
  return s && s->col >= 0 && s->col < s->n ? &s->itens[s->col] : NULL;
}
static void teaIr(int z) {
  if (teaInicio() && teaZ() == TZ_FILA && z != TZ_FILA && !tea.dedo) {   // the buttons are about this card, already
    LtItem *c = teaCartaoFocado();
    if (c) teaTrocar(c, SDL_GetTicks());
  }
  if (z == TZ_FILA && !temConteudo()) return;
  tea.z = z; zona = z == TZ_FILA ? Z_CONTEUDO : Z_TOPO;
}
// "Up next": what comes after the video of the screen in its shelf (or the first of the first ones).
static void teaSeguir(void) {
  int s0 = -1, c0 = -1, ix[2], n;
  tea.nSeg = 0;
  for (int s = 0; s < nSecs && s0 < 0; s++)
    for (int i = 0; i < secs[s].n; i++) if (!strcmp(secs[s].itens[i].id, tea.it.id)) { s0 = s; c0 = i; break; }
  for (int s = 0; s < nSecs && s0 < 0; s++) if (secs[s].n) s0 = s;
  if (s0 < 0) return;
  n = ltteatro_seguir(secs[s0].n, c0, ix, 2);
  for (int i = 0; i < n; i++) { tea.segS[tea.nSeg] = s0; tea.segI[tea.nSeg++] = ix[i]; }
  for (int s = 0; s < nSecs && tea.nSeg < 2; s++)   // a short shelf: the next one completes it
    if (s != s0 && secs[s].n && strcmp(secs[s].itens[0].id, tea.it.id)) { tea.segS[tea.nSeg] = s; tea.segI[tea.nSeg++] = 0; }
  if (tea.seg >= tea.nSeg) tea.seg = tea.nSeg ? tea.nSeg - 1 : 0;
}
static const LtItem *teaSegItem(int i) { return &secs[tea.segS[i]].itens[tea.segI[i]]; }

static int teaCapitulos(void) {
  const LtpInfo *in;
  if (!tocandoNaPagina()) return 0;
  in = legacytube_info();
  return in && in->nc > 1 ? in->nc : 0;
}
static int teaTocaVista(void) { return tocandoNaPagina() && video_pronto() && player_tocando_agora(); }
static void teaAcordar(void) { Uint32 a = SDL_GetTicks(); tea.ovAte = (a + TEA_OV_MS) | 1u; tea.luzEm = a | 1u; }

static void teaPasso(float dt, Uint32 agora) {
  const LtItem *luz = NULL;
  if (!teaLigado()) return;
  // A video opens and closes the page: its own state starts again.
  if (!pag.aberta) { tea.pagId[0] = 0; tea.painel = tea.luzes = 0; tea.luz = 0.0f; }
  else if (strcmp(tea.pagId, pag.it.id)) {
    if (!tea.pagId[0]) tea.painel = tea.luzes = 0;
    snprintf(tea.pagId, sizeof tea.pagId, "%s", pag.it.id);
    tea.com = tea.comTopo = tea.cap = 0; tea.capRol = 0.0f;
    teaAcordar();
  }
  if (tea.abaAnt != aba) {
    if (aba == ABA_INICIO && tea.abaAnt >= 0) { tea.lista = 0; tea.z = TZ_LISTA; }
    if (aba == ABA_INSCRICOES) { tea.hz = TS_POSTER; tea.pRol = 0.0f; }
    tea.abaAnt = aba;
  }
  if (tea.entra && temConteudo()) { zona = Z_CONTEUDO; tea.z = TZ_FILA; tea.entra = 0; }
  if (pag.aberta) {
    PagGeo g = geoPagina();
    int nc = teaCapitulos();
    luz = &pag.it;
    if (!g.ret) {
      if (!tea.painel && (pag.zona == PZ_ABAS || (pag.zona == PZ_LISTA && (!g.col || pag.aba != PAB_SEGUIR)))) { tea.painel = 1; tea.volta = PZ_ACOES; }
      if (tea.painel && pag.zona != PZ_LISTA && pag.zona != PZ_ABAS && !pagDedo) { tea.painel = 0; pag.zona = tea.volta; pag.aba = PAB_SEGUIR; }
    }
    if (pag.zona == PZ_TCAP && !nc) pag.zona = PZ_ACOES;
    if (nc && tea.cap >= nc) tea.cap = nc - 1;
    if (nc) {
      const LtpInfo *in = legacytube_info();
      static float x[LTP_CAP_MAX], w[LTP_CAP_MAX];
      int at = ltp_capitulo_em(in->c, nc, video_pos()), al;
      float tot, vis = g.tira.w;
      if (pag.zona != PZ_TCAP || pagDedo) tea.cap = at < 0 ? 0 : at;
      al = tea.cap;
      tot = ltteatro_tira(nc, at, vis, 8.0f, g.mv && g.e > 1.5f ? 70.0f : 118.0f, x, w);
#ifdef NV_TOUCH_UI
      if (!toquerol_livre(&toqTeaT))
#endif
        tea.capRol = aproxima(tea.capRol, ltteatro_rolar(tea.capRol, x[al], w[al], vis, tot, 40.0f), dt);
    }
    if (!teaTocaVista() || menuAberto || ltmenu_aberto()) tea.ovAte = (agora + TEA_OV_MS) | 1u;
    if (tea.ovAte && (Sint32)(agora - tea.ovAte) >= 0) tea.ovAte = 0;
    tea.ov = aproxima(tea.ov, tea.ovAte ? 1.0f : 0.0f, dt * 0.6f);
    // Lights off: dark, and lighter for a moment after a key, to find the buttons.
    { float q = !tea.luzes ? 0.0f : menuAberto || tea.painel || agora - tea.luzEm < 4000u ? 0.58f : 0.90f;
      tea.luz = aproxima(tea.luz, q, dt * 0.5f); }
  } else if (teaSala()) {
    luz = &grade[fIdx];
#ifdef NV_TOUCH_UI
    if (!toquerol_livre(&toqTeaP))
#endif
      tea.pRol = aproxima(tea.pRol, (float)fIdx, dt * 0.8f);
    if (fabsf(tea.pRol - (float)fIdx) < 0.002f) tea.pRol = (float)fIdx;
    { int n = legacytube_bib()->nSubs;
      if (tea.chip >= n) tea.chip = n ? n - 1 : 0;
      if (tea.hz == TS_CHIP && !n) tea.hz = TS_BT; }
  } else if (teaInicio()) {
    TeaGeo g = teaGeo();
    LtItem *c = teaZ() == TZ_FILA && !tea.dedo ? teaCartaoFocado() : NULL;
    float passo = g.cw + g.gap, larg = g.xf - g.x0, alvo = rolY, mx;
    if (!tea.it.id[0]) {
      LtItem um;
      if (legacytube_bib()->nSubs && primeiroLimpo(LT_SLOT_FEED, &um)) teaTrocar(&um, agora);
      else for (int s = 0; s < nSecs; s++) if (secs[s].n) { teaTrocar(&secs[s].itens[0], agora); break; }
    } else if (c && strcmp(c->id, tea.it.id)) {   // rests on it, and only then
      if (strcmp(tea.cand, c->id)) { snprintf(tea.cand, sizeof tea.cand, "%s", c->id); tea.candEm = agora; }
      else if (agora - tea.candEm >= TEA_REPOUSO) teaTrocar(c, agora);
    } else tea.cand[0] = 0;
    teaSeguir();
    luz = &tea.it;
    if (g.pe) {
      if (teaZ() == TZ_FILA) alvo = tea.yFilas + (float)fSec * g.rowH - g.H * 0.36f;
      else if (teaZ() != TZ_LISTA) alvo = 0.0f;
      mx = tea.yFilas + (float)nSecs * g.rowH + teaBarraH() / g.e - g.H;
    } else {
      if (teaZ() == TZ_FILA) alvo = (float)fSec * g.rowH;
      mx = g.tv ? (float)(nSecs - 1) * g.rowH : (float)nSecs * g.rowH - (g.H - g.yFila);
    }
#ifdef NV_TOUCH_UI
    if (toquerol_livre(&toqV)) alvo = rolY;
    else if (tea.dedo) alvo = g.pe ? rolY : floorf(rolY / g.rowH + 0.5f) * g.rowH;   // the finger left it between two shelves
#endif
    if (alvo > mx) alvo = mx;
    if (alvo < 0.0f) alvo = 0.0f;
    alvoY = alvo; rolY = aproxima(rolY, alvo, dt);
    for (int i = 0; i < nSecs; i++) {
#ifdef NV_TOUCH_UI
      if (toquerol_livre(&toqH[i]) || tea.dedo) continue;
#endif
      secs[i].rolX = aproxima(secs[i].rolX, ltteatro_rolar(secs[i].rolX, (float)secs[i].col * passo, g.cw, larg, (float)secs[i].n * passo - g.gap, passo * 0.5f), dt);
    }
  }
  // The light: the colours of what is on the screen. It stays while the next picture comes.
  if (luz && luz->id[0] && luz->capa[0] && strcmp(tea.corDe, luz->id)) {
    unsigned char px[16 * 16 * 4];
    tex_obter_larg(luz->capa, CARD_W);
    if (tex_cores(luz->capa, px)) { ltteatro_luz(px, tea.a1, tea.a2); snprintf(tea.corDe, sizeof tea.corDe, "%s", luz->id); }
  }
  for (int i = 0; i < 3; i++) { tea.c1[i] = aproxima(tea.c1[i], tea.a1[i], dt * 0.35f); tea.c2[i] = aproxima(tea.c2[i], tea.a2[i], dt * 0.35f); }
}

// --- actions --------------------------------------------------------------------------------
static int teaNLista(void) { int v[ABAS_MAX]; return abasDoModo(v) + (teaPe() ? 0 : 1); }   // + the search, but upright it is in the header
static void teaDepois(const LtItem *it) {
  ltbib_depois_alternar(legacytube_bib(), modo, it, (long long)time(NULL));
  legacytube_bib_gravar(); proximaCopia = 0;
}
static void teaAbrirLista(int i) {
  int v[ABAS_MAX], n = abasDoModo(v);
  Uint32 agora = SDL_GetTicks();
  if (i >= n) { if (aba != ABA_INICIO) irAba(ABA_INICIO); abrirBusca(); return; }
  if (v[i] == ABA_INICIO) {
    if (aba != ABA_INICIO) { irAba(ABA_INICIO); if (teaPe()) { tea.abaAnt = aba; tea.lista = i; } }
    else if (consulta[0]) { consulta[0] = 0; proximaCopia = 0; recomecarEntrada(); }
    else {
      for (int k = LT_K_MUSICA; k < LT_KIOSKS; k++) if (kioskPedido[k]) garantirKiosk(k, agora, 1);
      if (teaPe()) rolY = 0.0f;
    }
    zona = Z_TOPO;
    return;
  }
  if (aba == v[i]) { garantirAba(v[i], agora, 1); if (v[i] == ABA_BIBLIOTECA) ytconta_garantir(1); }
  else { consulta[0] = 0; irAba(v[i]); }
  zona = Z_TOPO; cursorTopo = i; tea.entra = !tea.dedo;
}
static void teaTopoOk(int i) {
  if (teaPe()) {
    if (i == 0) {   // the same as Back
      if (abaEmpilhada()) voltarDaPilha();
      else if (consulta[0]) { consulta[0] = 0; proximaCopia = 0; recomecarEntrada(); }
      else sair = 1;
      return;
    }
    if (i == 1) { if (aba != ABA_INICIO) irAba(ABA_INICIO); abrirBusca(); return; }
    i -= 2;
  }
  if (i == 0) ajustes_pedir_abrir_modulo(3); else abrirContaModal();
}
static void teaBotaoOk(int i) {
  LtItem c = tea.it;
  if (!c.id[0]) return;
  if (i == 0) tocarItem(&c, 0);
  else if (i == 1) teaDepois(&c);
  else abrirMenu(&c);
}
// OK on the content of a Theatre page (the hold of the OK is common to all looks). 1 = it was here.
static int teaOk(void) {
  LtItem c;
  if (!teaSala()) return 0;
  c = grade[fIdx];
  if (tea.hz == TS_POSTER || (tea.hz == TS_BT && tea.hbt == 0)) tocarItem(&c, 0);
  else if (tea.hz == TS_BT && tea.hbt == 1) teaDepois(&c);
  else if (tea.hz == TS_BT) abrirCanal(&c);
  else {
    LtBib *b = legacytube_bib();
    if (tea.chip < b->nSubs) abrirCanalDe(b->subs[tea.chip].url, b->subs[tea.chip].nome, b->subs[tea.chip].avatar);
  }
  return 1;
}

static void teaEventoSala(SDL_Keycode k) {
  int nb = 2 + (grade[fIdx].canalUrl[0] != 0), n = legacytube_bib()->nSubs;
  int *i = tea.hz == TS_POSTER ? &fIdx : tea.hz == TS_BT ? &tea.hbt : &tea.chip, m = tea.hz == TS_POSTER ? nGrade : tea.hz == TS_BT ? nb : n;
  if (tea.hbt >= nb) tea.hbt = nb - 1;
  switch (k) {
    case SDLK_LEFT: if (*i > 0) (*i)--; else sair = 1; break;
    case SDLK_RIGHT: if (*i < m - 1) (*i)++; break;
    case SDLK_UP:
      if (tea.hz == TS_POSTER) { irParaTopo(); tea.z = TZ_TOPO; tea.topo = 1; }
      else tea.hz = tea.hz == TS_CHIP ? TS_BT : TS_POSTER;
      break;
    case SDLK_DOWN:
      if (tea.hz == TS_POSTER) { tea.hz = TS_BT; tea.hbt = 0; }
      else if (tea.hz == TS_BT && n) tea.hz = TS_CHIP;
      else if (teaPe()) teaIr(TZ_LISTA);
      break;
    default: break;
  }
}
// The keys of the Theatre pages outside the video page. 1 = used.
static int teaEvento(SDL_Keycode k) {
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER, pe = teaPe(), z, nl, v[ABAS_MAX];
  if (!teaLigado()) return 0;
  if (!ok) { tea.dedo = 0; tea.entra = 0; teaSoltarDedo(); }
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE) return 0;
  z = teaZ(); nl = teaNLista();
  if (!teaInicio()) {
    if (zona == Z_CONTEUDO) {
      if (teaSala()) { if (!ok) teaEventoSala(k); else teaOk(); return 1; }
      if (k == SDLK_DOWN && pe) {   // past the last row: the bar
        int a = fIdx, b = fSec;
        eventoConteudo(k);
        if (a == fIdx && b == fSec) teaIr(TZ_LISTA);
        return 1;
      }
      return 0;
    }
    if (!pe) return 0;   // the Classic bar at the top
  }
  if (ok) {
    if (z == TZ_TOPO) teaTopoOk(tea.topo);
    else if (z == TZ_LISTA) teaAbrirLista(tea.lista);
    else if (z == TZ_SEG) { if (tea.seg < tea.nSeg) { LtItem c = *teaSegItem(tea.seg); tocarItem(&c, 0); } }
    else if (z == TZ_BT) teaBotaoOk(tea.bt);
    else return 0;
    return 1;
  }
  if (pe) {
    int nt = 4, base = teaInicio() ? TZ_BT : TZ_FILA;
    switch (z) {
      case TZ_TOPO:
        if (k == SDLK_LEFT) { if (tea.topo > 0) tea.topo--; else sair = 1; }
        else if (k == SDLK_RIGHT) { if (tea.topo < nt - 1) tea.topo++; }
        else if (k == SDLK_UP) pediuRelogio = 1;
        else if (k == SDLK_DOWN) { if (base == TZ_FILA && !temConteudo()) teaIr(TZ_LISTA); else teaIr(base); }
        break;
      case TZ_LISTA:
        if (k == SDLK_LEFT) { if (tea.lista > 0) tea.lista--; else sair = 1; }
        else if (k == SDLK_RIGHT) { if (tea.lista < nl - 1) tea.lista++; }
        else if (k == SDLK_UP) { if (temConteudo()) teaIr(TZ_FILA); else teaIr(teaInicio() ? TZ_BT : TZ_TOPO); }
        break;
      default:
        if (z == TZ_FILA) {
          Secao *s = fSec < nSecs ? &secs[fSec] : NULL;
          if (k == SDLK_UP) { if (fSec > 0) fSec--; else teaIr(TZ_BT); }
          else if (k == SDLK_DOWN) { if (fSec < nSecs - 1) fSec++; else { int n = abasDoModo(v); (void)n; teaIr(TZ_LISTA); } }
          else if (k == SDLK_LEFT) { if (s && s->col > 0) s->col--; else sair = 1; }
          else if (k == SDLK_RIGHT) { if (s && s->col < s->n - 1) s->col++; }
        } else {
          if (k == SDLK_LEFT) { if (tea.bt > 0) tea.bt--; else sair = 1; }
          else if (k == SDLK_RIGHT) { if (tea.bt < 2) tea.bt++; }
          else if (k == SDLK_UP) { teaIr(TZ_TOPO); tea.topo = 1; }
          else if (k == SDLK_DOWN) teaIr(temConteudo() ? TZ_FILA : TZ_LISTA);
        }
        break;
    }
    return 1;
  }
  { int tv = !movel(), seg = tv && tea.nSeg > 0;
    switch (z) {
      case TZ_LISTA:
        if (k == SDLK_UP) { if (tea.lista > 0) tea.lista--; else pediuRelogio = 1; }
        else if (k == SDLK_DOWN) { if (tea.lista < nl - 1) tea.lista++; else teaIr(TZ_BT), tea.bt = 0; }
        else if (k == SDLK_RIGHT) { teaIr(TZ_BT); tea.bt = 0; }
        else if (k == SDLK_LEFT) sair = 1;
        break;
      case TZ_TOPO:
        if (k == (tv ? SDLK_LEFT : SDLK_UP)) { if (tea.topo > 0) tea.topo--; else if (tv) teaIr(TZ_LISTA); else pediuRelogio = 1; }
        else if (k == (tv ? SDLK_RIGHT : SDLK_DOWN)) { if (tea.topo < 1) tea.topo++; else if (!tv) { teaIr(TZ_BT); tea.bt = 2; } }
        else if (k == SDLK_LEFT) teaIr(TZ_LISTA);
        else if (k == SDLK_UP) pediuRelogio = 1;
        else if (k == SDLK_DOWN) { if (seg) { teaIr(TZ_SEG); tea.seg = 0; } else teaIr(TZ_BT); }
        break;
      case TZ_SEG:
        if (k == SDLK_UP) { if (tea.seg > 0) tea.seg--; else { teaIr(TZ_TOPO); tea.topo = 1; } }
        else if (k == SDLK_DOWN) { if (tea.seg < tea.nSeg - 1) tea.seg++; else { teaIr(TZ_BT); tea.bt = 2; } }
        else if (k == SDLK_LEFT) { teaIr(TZ_BT); tea.bt = 0; }
        break;
      case TZ_BT:
        if (k == SDLK_LEFT) { if (tea.bt > 0) tea.bt--; else teaIr(TZ_LISTA); }
        else if (k == SDLK_RIGHT) { if (tea.bt < 2) tea.bt++; else if (seg) { teaIr(TZ_SEG); tea.seg = tea.nSeg - 1; } else { teaIr(TZ_TOPO); tea.topo = 1; } }
        else if (k == SDLK_UP) { if (seg) { teaIr(TZ_SEG); tea.seg = tea.nSeg - 1; } else { teaIr(TZ_TOPO); tea.topo = 1; } }
        else if (k == SDLK_DOWN) teaIr(TZ_FILA);
        break;
      default: {
        Secao *s = fSec < nSecs ? &secs[fSec] : NULL;
        if (k == SDLK_UP) { if (fSec > 0) fSec--; else { teaIr(TZ_BT); tea.bt = 0; } }
        else if (k == SDLK_DOWN) { if (fSec < nSecs - 1) fSec++; }
        else if (k == SDLK_LEFT) { if (s && s->col > 0) s->col--; else teaIr(TZ_LISTA); }
        else if (k == SDLK_RIGHT) { if (s && s->col < s->n - 1) s->col++; }
        break; }
    } }
  return 1;
}

// What the menu key (or the held OK) is about when the focus is not on a card.
static LtItem *teaItem(void) {
  int z = teaZ();
  if (!teaInicio() || pag.aberta) return NULL;
  if (z == TZ_SEG && tea.seg < tea.nSeg) return (LtItem *)teaSegItem(tea.seg);
  return z == TZ_BT && tea.it.id[0] ? &tea.it : NULL;
}
// Changes with the focus: the glow of the focus starts again.
static unsigned teaChaveFoco(void) {
  const int k[] = { teaZ(), tea.topo, tea.lista, tea.seg, tea.bt, tea.hz, tea.hbt, tea.chip, tea.com, tea.cap, tea.painel };
  unsigned h = 2166136261u;
  if (!teaLigado()) return 0;
  for (size_t i = 0; i < sizeof k / sizeof *k; i++) h = (h ^ (unsigned)k[i]) * 16777619u;
  return h;
}

// --- pieces ---------------------------------------------------------------------------------
static unsigned teaRgba(const float c[3], float k, float a) {
  unsigned r = (unsigned)(fminf(1.0f, c[0] * k) * 255.0f), g = (unsigned)(fminf(1.0f, c[1] * k) * 255.0f), b = (unsigned)(fminf(1.0f, c[2] * k) * 255.0f);
  return r << 24 | g << 16 | b << 8 | (unsigned)(a * 255.0f);
}
static float teaTxW(TxtEstilo e, const char *s) { return (float)txt_largura_familia(e, s, txt_fonte_interface()); }   // as it is, never translated again
static void teaVidro(GfxRect r, float raio, float a) {   // the glass of the buttons
  gfx_cor(r, raio, 0.055f, 0.055f, 0.085f, 0.62f * a);
  gfx_anel(r, raio, 1.5f, 1, 1, 1, 0.20f * a);
}
static void teaAro(GfxRect r, float raioPx, float f) {   // the focus: a white line around
  if (f > 0.01f) gfx_anel_fora(r, raioPx / fminf(r.w, r.h), 3.0f, 4.0f, 1, 1, 1, f);
}
static float teaBotaoW(const char *rot, const char *ic, float h, TxtEstilo est) {
  if (!rot) return h;
  return teaTxW(est, rot) + (ic ? h * 0.34f + 13.0f : 0.0f) + h * 0.76f;
}
// A pill (rot) or a disc: `cheio` = the white one. The text shrinks before it is cut.
static void teaBotao(GfxRect r, const char *rot, const char *ic, TxtEstilo est, int cheio, float f, float a) {
  float k = cheio ? 0.06f : 0.957f, d = rot ? r.h * 0.34f : r.h * 0.38f, tw = 0.0f, x;
  TxtLinha l = { 0 };
  int t = cheio ? 0x12 : 243;
  if (cheio) gfx_cor(r, 0.5f, 1, 1, 1, a); else { teaVidro(r, 0.5f, a); if (f > 0.01f) gfx_cor(r, 0.5f, 1, 1, 1, 0.16f * f * a); }
  teaAro(r, r.h * 0.5f, f * a);
  if (rot) {
    float mx = r.w - r.h * 0.5f - (ic ? d + 12.0f : 0.0f);
    if (teaTxW(est, rot) > mx) est = TXT_G20B;
    l = txt_linha_corta_cru(est, rot, t, t, t, 255, mx); tw = (float)l.w + (ic ? 12.0f : 0.0f);
  }
  x = r.x + (r.w - tw - (ic ? d : 0.0f)) * 0.5f;
  if (ic) { gfx_icone((GfxRect){ x, r.y + (r.h - d) * 0.5f, d, d }, ic, k, k, k, a); x += d + 12.0f; }
  if (rot) txt_desenhar_alpha(l, x, r.y + (r.h - l.h) * 0.5f, a);
}
static float teaKick(const char *s, float x, float y, float w, float a) {   // a small grey heading, in capitals
  char up[160];
  TxtEstilo est = TXT_V2_KICK;
  idioma_maiusc_em(ajustes_idioma(), up, sizeof up, s);
  if (txt_tracking(est, up, 243, 242, 239, x, y, 0.0f, 2.0f) > w) { txt_desenhar_alpha(txt_linha_corta_cru(TXT_G18R, s, 243, 242, 239, 255, w), x, y, 0.62f * a); return w; }
  return txt_tracking(est, up, 243, 242, 239, x, y, 0.62f * a, 2.0f);
}
static void teaSelo(GfxRect r, const LtItem *it, float prog) {
  char d[24];
  if (it->vivo) selo(r.x + r.w - 9.0f, r.y + r.h - 9.0f, i18n("AO VIVO"), 0.80f, 0.10f, 0.12f, 0.95f);
  else if (it->duracao > 0) { tempoTxt((double)it->duracao, d, sizeof d); selo(r.x + r.w - 9.0f, r.y + r.h - (prog > 0.01f ? 20.0f : 9.0f), d, 0, 0, 0, 0.72f); }
  if (!it->vivo && prog > 0.01f) {
    GfxRect b = { r.x + 14.0f, r.y + r.h - 13.0f, r.w - 28.0f, 5.0f };
    gfx_cor(b, 0.5f, 1, 1, 1, 0.34f);
    b.w = fmaxf(b.h, b.w * fminf(1.0f, prog));
    gfx_cor(b, 0.5f, 1, 1, 1, 1.0f);
  }
}
static void teaAbrindo(GfxRect r, float raio, const LtItem *it) {
  if (!abrindoId[0] || strcmp(abrindoId, it->id) || !legacytube_abrindo()) return;
  gfx_cor(r, raio, 0, 0, 0, 0.55f);
  plrui_anel(r.x + r.w * 0.5f, r.y + r.h * 0.5f, fminf(60.0f, r.h * 0.4f), 0, agoraQuadro, 1.0f);
}
static void teaMiniatura(GfxRect r, const LtItem *it, float prog, float raioPx, float larg, float f, RevelaArte *ra) {
  float k = raioPx / r.h;
  GfxRect c = pa_rect_escala(r, 1.0f + 0.035f * f, 0.0f);
  sombraFoco(c, f);
  arte(c, it->capa, larg, 0.0f, k, 1, ra);
  teaAro(c, raioPx, f);
  if (f > 0.0f) { focoRect = rectReal(c); focoRectEm = agoraQuadro ? agoraQuadro : 1u; }
  teaSelo(c, it, prog);
  teaAbrindo(c, k, it);
}
static float teaProg(const LtItem *it) {
  const LtbEntrada *h = ltbib_hist_achar(legacytube_bib(), it->id);
  return h && h->dur > 0 ? (float)(h->pos / h->dur) : 0.0f;
}
static void teaFocar(int z, int i) {   // the finger or the pointer; the OK comes next
  if (pag.aberta || !toqueLivre()) return;
  tea.dedo = movel(); tea.entra = 0;
  if (z == TZ_FILA) {
    if (i / 64 >= nSecs || i % 64 >= secs[i / 64].n) return;
    tea.z = z; zona = Z_CONTEUDO; fSec = i / 64; secs[fSec].col = i % 64;
    return;
  }
  tea.z = z; zona = Z_TOPO;
  if (z == TZ_TOPO) tea.topo = i; else if (z == TZ_LISTA) tea.lista = i; else if (z == TZ_SEG) tea.seg = i; else tea.bt = i;
}
// A target cut to [x0, x1]: what a sideways scroll hid takes no touch.
static void teaAlvoX(GfxRect r, float x0, float x1, PonteiroFn f, int a, int b) {
  float x = fmaxf(r.x, x0), w = fminf(r.x + r.w, x1) - x;
  if (w >= 8.0f) { r.x = x; r.w = w; alvoToque(r, f, NULL, a, b); }
}
static void teaMascaras(const LttSala *s, int pe, float dy) {
  unsigned m[4];
  GfxRect t = { s->tela.x - 1.0f, s->tela.y + dy - 1.0f, s->tela.w + 2.0f, s->tela.h + 2.0f };
  if (!ltteatro_mascaras(pe, m)) return;
  gfx_rect((GfxRect){ t.x, t.y, t.w, s->topo + 1.0f }, m[0], GFX_MARCA, 0, 0, 0, 0, 0, 0, 0, 1);
  gfx_rect((GfxRect){ t.x, t.y + t.h - s->base - 1.0f, t.w, s->base + 1.0f }, m[1], GFX_MARCA, 0, 0, 0, 0, 0, 0, 0, 1);
  gfx_rect((GfxRect){ t.x, t.y + s->topo, s->lado + 1.0f, t.h - s->topo - s->base }, m[2], GFX_MARCA, 0, 0, 0, 0, 0, 0, 0, 1);
  gfx_rect((GfxRect){ t.x + t.w - s->lado - 1.0f, t.y + s->topo, s->lado + 1.0f, t.h - s->topo - s->base }, m[3], GFX_MARCA, 0, 0, 0, 0, 0, 0, 0, 1);
}
static int teaImagem(GfxRect r, const LtItem *it, float a) {
  float asp = 0.0f;
  GLuint t = it->id[0] ? heroiTex(it, &asp) : 0;
  if (!t || a <= 0.01f) return t != 0;
  gfx_tex_aspect_atual = asp; gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(r, t, GFX_CARD, 0, 0, 0, 0, 0, 0, 0, a);
  gfx_card_forcar_cover_atual = 0.0f; gfx_tex_aspect_atual = 0.0f;
  return 1;
}
// The room, `dy` lower, at `a` of its light; with `tela`, the chosen video on the screen.
static void teaSalaDesenhar(const TeaGeo *g, float dy, float a, int tela) {
  unsigned antes, t;
  float mix, y1;
  GfxRect r = { g->s.sala.x, g->s.sala.y + dy, g->s.sala.w, g->s.sala.h };
  gfx_cor((GfxRect){ 0, 0, g->W, g->H }, 0.0f, 0.008f, 0.008f, 0.014f, 1.0f);
  if (r.y + r.h <= 0.0f) return;
  t = ltteatro_textura(g->pe, tea.a1, tea.a2, agoraQuadro, ajustes_animacoes_reduzidas() || teaFraca(), &antes, &mix);
  if (tea.corDe[0] || tea.a1[0] > 0.0f) {
    gfx_tex_aspect_atual = r.w / r.h;
    if (antes) gfx_rect(r, antes, GFX_ARTE_M6, 0, 0, 0, 0, 1, 1, 1, a);
    if (t) gfx_rect(r, t, GFX_ARTE_M6, 0, 0, 0, 0, 1, 1, 1, a * mix);
    gfx_tex_aspect_atual = 0.0f;
    if (!t && !teaFraca()) {   // while it is painted
      gfx_luz_canto((GfxRect){ 0, 0, g->W, g->H }, 0.0f, 0.0f, g->H * 0.3f, g->W * 0.4f, tea.c1[0], tea.c1[1], tea.c1[2], 0.3f * a);
      gfx_luz_canto((GfxRect){ 0, 0, g->W, g->H }, 0.0f, g->W, g->H * 0.3f, g->W * 0.4f, tea.c2[0], tea.c2[1], tea.c2[2], 0.3f * a);
    }
  }
  if (r.x > 1.0f && t) {   // narrower than the page: the walls end in the dark
    unsigned cor[2] = { 0x020204ffu, 0x02020400u }, inv[2] = { 0x02020400u, 0x020204ffu };
    float p[2] = { 0.0f, 1.0f };
    gfx_degrade((GfxRect){ r.x - 1.0f, 0.0f, 150.0f, r.h }, 0.0f, 1, 2, p, cor);
    gfx_degrade((GfxRect){ r.x + r.w - 149.0f, 0.0f, 150.0f, r.h }, 0.0f, 1, 2, p, inv);
  }
  if (tela) {
    GfxRect s = { g->s.tela.x, g->s.tela.y + dy, g->s.tela.w, g->s.tela.h };
    float p = ajustes_animacoes_reduzidas() || teaFraca() || !tea.ant.id[0] ? 1.0f : pa_suave((float)(agoraQuadro - tea.trocaEm) / TEA_TROCA_MS);
    if (p < 1.0f) teaImagem(s, &tea.ant, 1.0f);
    if (!teaImagem(s, &tea.it, p) && p >= 1.0f) gfx_cor(s, 0.0f, tea.c1[0] * 0.18f, tea.c1[1] * 0.18f, tea.c1[2] * 0.18f, 1.0f);
    teaMascaras(&g->s, g->pe, dy);
    teaAbrindo(s, 0.0f, &tea.it);
  }
  // The floor and the seats go down into the dark, under the title and the cards.
  y1 = g->s.tela.y + dy + g->s.tela.h * (g->pe ? 1.0f : 0.93f);
  { float h = r.y + r.h + 2.0f - y1;
    unsigned c[4] = { 0x02020400u, 0x02020466u, 0x020204ccu, 0x020204ffu };
    float p[4] = { 0.0f, 0.18f, 0.5f, 1.0f };
    if (h > 0.0f) gfx_degrade((GfxRect){ 0.0f, y1, g->W, h }, 0.0f, 0, 4, p, c); }
}

// The upright header and the bar of tabs, on every tab.
static void teaPeca(GfxRect r, const char *ic, int z, int i, float a) {
  teaBotao(r, NULL, ic, TXT_G22M, 0, teaFoco(z) && (z == TZ_TOPO ? tea.topo : tea.lista) == i ? focoT : 0.0f, a);
  if (toqueLivre()) alvoToque(r, teaFocar, NULL, z, i);
}
static void teaConta(GfxRect r, int i) {
  desenharAvatar(r, 1.0f);
  if (ytconta_ligada()) gfx_cor((GfxRect){ r.x + r.w - 14.0f, r.y + r.h - 14.0f, 12.0f, 12.0f }, 0.5f, 0.22f, 0.85f, 0.48f, 1.0f);
  teaAro(r, r.h * 0.5f, teaFoco(TZ_TOPO) && tea.topo == i ? focoT : 0.0f);
  if (toqueLivre()) alvoToque(r, teaFocar, NULL, TZ_TOPO, i);
}
static void teaCabecalho(float fundo) {
  float e = pagEsc(), ant = gfx_escala(), W = NV_TELA_W / e, d = teaTopoH(), y = teaCabY(), x = 26.0f, xd = W - 26.0f, hf = y + d + 60.0f;
  gfx_escala_sair(e);
  if (fundo > 0.01f) {
    unsigned c[3] = { 0x020204f2u, 0x020204ccu, 0x02020400u };
    float p[3] = { 0.0f, 0.62f, 1.0f };
    for (int i = 0; i < 3; i++) c[i] = (c[i] & ~255u) | (unsigned)((float)(c[i] & 255u) * fundo);
    gfx_degrade((GfxRect){ 0, 0, W, hf }, 0.0f, 0, 3, p, c);
  }
  teaPeca((GfxRect){ x, y, d, d }, "aj_chevron-left", TZ_TOPO, 0, 1.0f);
  xd -= d; teaConta((GfxRect){ xd, y, d, d }, 3);
  xd -= d + 12.0f; teaPeca((GfxRect){ xd, y, d, d }, "aj_settings-2", TZ_TOPO, 2, 1.0f);
  xd -= d + 12.0f; teaPeca((GfxRect){ xd, y, d, d }, "aj_search", TZ_TOPO, 1, 1.0f);
  { TxtLinha l = txt_linha_cru(TXT_AJ_TIT28, nomeMarca(), 243, 242, 239, 255);
    if (l.w <= xd - 12.0f - (x + d + 16.0f)) txt_desenhar(l, x + d + 16.0f, y + (d - l.h) * 0.5f); }
  gfx_escala_sair(ant);
}
static void teaBarraDesenhar(void) {
  int v[ABAS_MAX], n = abasDoModo(v), sel = 0;
  float e = pagEsc(), ant = gfx_escala(), p, W = NV_TELA_W / e;
  GfxRect b = teaBarra();
  static float rol;
  for (int i = 0; i < n; i++) if (v[i] == abaDeBaixo()) sel = i;
  gfx_escala_sair(e);
  { unsigned c[2] = { 0x02020400u, 0x020204f0u };
    float q[2] = { 0.0f, 1.0f };
    gfx_degrade((GfxRect){ 0, b.y - 50.0f, W, NV_TELA_H / e - b.y + 50.0f }, 0.0f, 0, 2, q, c); }
  gfx_vidro_ou_solido(b, 0.5f, GFX_VIDRO_DENS, 1.0f, 0.082f, 0.086f, 0.102f, 0.96f);
  gfx_anel(b, 0.5f, 1.5f, 1, 1, 1, 0.16f);
  p = fmaxf((b.w - 16.0f) / (float)n, 84.0f);
  { float mx = fmaxf(0.0f, p * (float)n - (b.w - 16.0f)), alvo = ltteatro_rolar(rol, p * (float)(teaFoco(TZ_LISTA) ? tea.lista : sel), p, b.w - 16.0f, p * (float)n, p * 0.5f);
    if (alvo > mx) alvo = mx;
#ifdef NV_TOUCH_UI
    toquerol_vincular(&toqTopo, b, gfx_escala(), 0.0f, mx, 0, &rol);
    if (!toquerol_livre(&toqTopo))
#endif
      rol += (alvo - rol) * 0.25f;
    if (rol > mx) rol = mx; }
  gfx_recorte(b.x + 6.0f, b.y - 8.0f, b.w - 12.0f, b.h + 16.0f);
  for (int i = 0; i < n; i++) {
    GfxRect r = { b.x + 8.0f + p * (float)i - rol, b.y, p, b.h };
    float d = b.h - 16.0f, f = teaFoco(TZ_LISTA) && tea.lista == i ? focoT : 0.0f, k = f > 0.5f ? 0.07f : 0.957f;
    GfxRect c = { r.x + (p - d) * 0.5f, b.y + 8.0f, d, d };
    if (r.x + r.w < b.x || r.x > b.x + b.w) continue;
    if (f > 0.0f) gfx_cor(c, 0.5f, 0.953f, 0.949f, 0.937f, f);
    else if (i == sel) gfx_cor(c, 0.5f, 1, 1, 1, 0.20f);
    gfx_icone((GfxRect){ c.x + (d - 30.0f) * 0.5f, c.y + (d - 30.0f) * 0.5f, 30.0f, 30.0f }, iconeAba(v[i]), k, k, k, i == sel || f > 0.0f ? 1.0f : 0.78f);
    if (toqueLivre()) teaAlvoX(r, b.x, b.x + b.w, teaFocar, TZ_LISTA, i);
  }
  gfx_sem_recorte();
  if (teaFoco(TZ_LISTA) && tea.lista < n) {   // the name of the tab in focus
    TxtLinha l = txt_linha_cru(TXT_ILHA_NOME, nomeAba(v[tea.lista]), 243, 242, 239, 255);
    float cx = anim_clamp(b.x + 8.0f + p * ((float)tea.lista + 0.5f) - rol, 26.0f + l.w * 0.5f + 18.0f, W - 26.0f - l.w * 0.5f - 18.0f);
    GfxRect r = { cx - l.w * 0.5f - 18.0f, b.y - 56.0f, l.w + 36.0f, 46.0f };
    gfx_cor(r, 0.5f, 0.06f, 0.06f, 0.09f, 0.94f);
    txt_desenhar(l, r.x + 18.0f, r.y + (r.h - l.h) * 0.5f);
  }
  gfx_escala_sair(ant);
}

// --- Home -----------------------------------------------------------------------------------
// The list at the left: words with an icon on the TV, glass pills for the finger.
static void teaLista(const TeaGeo *g) {
  int v[ABAS_MAX], n = abasDoModo(v), nl = n + 1, so = 0, f = teaFoco(TZ_LISTA);
  static const TxtEstilo ES[4] = { TXT_ILHA_NOME, TXT_ILHA_ITEM, TXT_G20B, TXT_LOG_18B };
  const char *nome[ABAS_MAX + 1];
  float mw = 0.0f, h = g->hL, gap = g->tv ? 6.0f : 14.0f, pad = g->tv ? 20.0f : 24.0f, d = g->tv ? 25.0f : 28.0f, w, passo;
  int k = 0;
  for (int i = 0; i < nl; i++) nome[i] = i < n ? nomeAba(v[i]) : i18n("Buscar");
  for (; k < 4; k++) {
    mw = 0.0f;
    for (int i = 0; i < nl; i++) mw = fmaxf(mw, teaTxW(ES[k], nome[i]));
    if (pad * 2.0f + d + 16.0f + mw <= g->lista.w) break;
  }
  if (k == 4) { k = 3; so = !g->tv; }   // no room for the words beside the screen: icons, and the name of the one in focus
  w = so ? h : fminf(g->lista.w, pad * 2.0f + d + 16.0f + mw + 6.0f);
  passo = h + gap;
  if (g->tv && passo * (float)nl - gap > g->lista.h) { passo = g->lista.h / (float)nl; h = fminf(h, passo - 3.0f); }
  { float tot = passo * (float)nl - gap, mx = fmaxf(0.0f, tot - g->lista.h), alvo = tea.listaRol;
    int at = 0;
    for (int i = 0; i < n; i++) if (v[i] == aba) at = i;
    if (!tea.dedo) alvo = ltteatro_rolar(tea.listaRol, passo * (float)(f ? tea.lista : at), h, g->lista.h, tot, passo * 0.5f);
#ifdef NV_TOUCH_UI
    toquerol_vincular(&toqTeaL, (GfxRect){ g->lista.x, g->lista.y, w, g->lista.h }, gfx_escala(), 0.0f, mx, 1, &tea.listaRol);
    if (!toquerol_livre(&toqTeaL))
#endif
      tea.listaRol += (alvo - tea.listaRol) * 0.3f;
    if (tea.listaRol > mx) tea.listaRol = mx;
    if (mx > 0.0f) gfx_recorte(g->lista.x - 10.0f, g->lista.y - 6.0f, g->W, g->lista.h + 12.0f);
    for (int i = 0; i < nl; i++) {
      GfxRect r = { g->lista.x, g->lista.y + passo * (float)i - tea.listaRol, w, h };
      float ff = f && tea.lista == i ? focoT : 0.0f, c = ff > 0.5f ? 0.07f : 0.957f, y0, y1;
      int t = ff > 0.5f ? 0x12 : 243, sel = i < n && v[i] == aba;
      if (r.y + r.h < g->lista.y - 6.0f || r.y > g->lista.y + g->lista.h + 6.0f) continue;
      if (!g->tv) teaVidro(r, 0.5f, 1.0f);
      if (ff > 0.0f) gfx_cor(r, g->tv ? 16.0f / h : 0.5f, 0.953f, 0.949f, 0.937f, ff);
      else if (sel) { gfx_cor(r, g->tv ? 16.0f / h : 0.5f, 1, 1, 1, 0.18f); if (g->tv) gfx_anel(r, 16.0f / h, 1.5f, 1, 1, 1, 0.14f); }
      gfx_icone((GfxRect){ so ? r.x + (w - d) * 0.5f : r.x + pad, r.y + (h - d) * 0.5f, d, d }, i < n ? iconeAba(v[i]) : "aj_search", c, c, c, 0.95f);
      if (!so) {
        TxtLinha l = txt_linha_corta_cru(ES[k], nome[i], t, t, t, 255, w - pad * 1.6f - d - 16.0f);
        txt_desenhar_alpha(l, r.x + pad + d + 16.0f, r.y + (h - l.h) * 0.5f, sel || ff > 0.0f ? 1.0f : 0.92f);
      } else if (ff > 0.5f) {
        TxtLinha l = txt_linha_cru(TXT_ILHA_NOME, nome[i], 243, 242, 239, 255);
        GfxRect q = { r.x + w + 12.0f, r.y + (h - 50.0f) * 0.5f, l.w + 36.0f, 50.0f };
        gfx_cor(q, 0.5f, 0.06f, 0.06f, 0.09f, 0.92f);
        txt_desenhar(l, q.x + 18.0f, q.y + (q.h - l.h) * 0.5f);
      }
      y0 = fmaxf(r.y - gap * 0.4f, g->lista.y - 6.0f); y1 = fminf(r.y + h + gap * 0.4f, g->lista.y + g->lista.h + 6.0f);
      if (toqueLivre() && y1 - y0 > 10.0f) ponteiro_alvo(r.x, y0, r.w, y1 - y0, teaFocar, NULL, TZ_LISTA, i);
    }
    if (mx > 0.0f) gfx_sem_recorte(); }
}
// The biggest title that fits in one line; the last size takes two. Returns the height.
static float teaTitulo(const char *s, const TxtEstilo *est, int n, float x, float y, float w, float a) {
  for (int i = 0; i < n; i++)
    if (teaTxW(est[i], s) <= w || i == n - 1)
      return txt_bloco_corta_cru(est[i], s, 243, 242, 239, x, y, w, TEA_LD(est[i]), a, teaTxW(est[i], s) <= w ? 1 : 2);
  return 0.0f;
}
static const char *teaRotTocar(const LtItem *it, char *d, size_t n) {
  double r = retomadaDe(it);
  char t[24];
  if (r <= 0) return i18n("Tocar");
  tempoTxt(r, t, sizeof t);
  snprintf(d, n, i18n("Continuar de %s"), t);
  return d;
}
static void teaInfo(const TeaGeo *g, float dy) {
  const LtItem *it = &tea.it;
  char rot[96], meta[200];
  int dep = ltbib_depois_tem(legacytube_bib(), it->id), fz = teaFoco(TZ_BT);
  const char *s0 = teaRotTocar(it, rot, sizeof rot), *s1 = dep ? i18n("Tirar de Assistir depois") : i18n("Assistir depois"), *i1 = dep ? "aj_check" : "aj_clock";
  float h = g->hBt, w0 = teaBotaoW(s0, "aj_play", h, TXT_V2_LN_B) + (g->tv ? 20.0f : 26.0f), w1 = teaBotaoW(s1, i1, h, TXT_ILHA_NOME), gap = 18.0f, tw, x, y;
  float p = ajustes_animacoes_reduzidas() || !tea.ant.id[0] ? 1.0f : pa_suave((float)(agoraQuadro - tea.trocaEm) / TEA_TROCA_MS);
  GfxRect b[3];
  if (!it->id[0]) {
    y = g->pe ? g->s.tela.y + dy + g->s.tela.h + 40.0f : g->yBt;
    gfx_esqueleto((GfxRect){ g->x0, y, (g->xf - g->x0) * 0.42f, 44.0f }, 0.5f, 1, 1, 1, 0.08f);
    gfx_esqueleto((GfxRect){ g->x0, y + 60.0f, (g->xf - g->x0) * 0.26f, 20.0f }, 0.5f, 1, 1, 1, 0.06f);
    if (g->pe) tea.yFilas = y - dy + 190.0f;
    return;
  }
  if (g->pe) {
    static const TxtEstilo ES[2] = { TXT_LOG_N44, TXT_LOG_T34 };
    gfx_recorte(0.0f, teaTopoY() / g->e - 6.0f, g->W, g->H);   // under the header nothing shows
    float w = g->xf - g->x0;
    x = g->x0; y = g->s.tela.y + dy + g->s.tela.h + 40.0f;
    y += teaTitulo(it->titulo, ES, 2, x, y, w, p) + 6.0f;
    metaQueCabe(TXT_HERO_META_G, it, 1, w, meta, sizeof meta);
    txt_desenhar_alpha(txt_linha_corta_cru(TXT_HERO_META_G, meta, 243, 242, 239, 255, w), x, y, 0.66f * p);
    y += 52.0f;
    b[0] = (GfxRect){ x, y, w - 2.0f * (h + 14.0f), h };
    b[1] = (GfxRect){ x + w - 2.0f * h - 14.0f, y, h, h };
    b[2] = (GfxRect){ x + w - h, y, h, h };
    tea.yFilas = y + h - dy + 40.0f;
  } else {
    static const TxtEstilo ES[6] = { TXT_AJ_NUM64, TXT_V2_TIT, TXT_LOG_N44, TXT_LOG_T34, TXT_LOG_T31, TXT_G26B };
    int baixo = g->H < 700.0f, i0 = g->tv ? 0 : baixo ? 3 : 2, n = g->tv ? 4 : baixo ? 3 : 4, disco = !g->tv || w1 > 420.0f;
    float bloco, hm;
    if (disco) w1 = h;
    x = g->xf - h; y = g->yBt;
    b[2] = (GfxRect){ x, y, h, h }; x -= gap + w1;
    b[1] = (GfxRect){ x, y, w1, h }; x -= gap + w0;
    b[0] = (GfxRect){ x, y, w0, h };
    tw = x - 44.0f - g->x0;
    hm = baixo ? 26.0f : 32.0f;
    for (; n > 1 && teaTxW(ES[i0], it->titulo) > tw; n--) i0++;
    bloco = (teaTxW(ES[i0], it->titulo) <= tw ? 1.0f : 2.0f) * TEA_LD(ES[i0]);
    // Two lines are higher than the buttons: they grow upwards, never into the name of the shelf.
    y += teaTxW(ES[i0], it->titulo) <= tw ? (h - bloco - hm) * 0.5f : fminf((h - bloco - hm) * 0.5f, h - bloco - hm);
    teaTitulo(it->titulo, &ES[i0], 1, g->x0, y, tw, p);
    y += bloco + 2.0f;
    metaQueCabe(baixo ? TXT_G20M : TXT_HERO_META_G, it, 1, tw, meta, sizeof meta);
    txt_desenhar_alpha(txt_linha_corta_cru(baixo ? TXT_G20M : TXT_HERO_META_G, meta, 243, 242, 239, 255, tw), g->x0, y, 0.68f * p);
  }
  teaBotao(b[0], s0, "aj_play", TXT_V2_LN_B, 1, fz && tea.bt == 0 ? focoT : 0.0f, 1.0f);
  teaBotao(b[1], b[1].w > h + 1.0f ? s1 : NULL, i1, TXT_ILHA_NOME, 0, fz && tea.bt == 1 ? focoT : 0.0f, 1.0f);
  teaBotao(b[2], NULL, "aj_ellipsis", TXT_ILHA_NOME, 0, fz && tea.bt == 2 ? focoT : 0.0f, 1.0f);
  if (g->pe) gfx_sem_recorte();
  if (fz) { focoRect = rectReal((GfxRect){ g->s.tela.x, g->s.tela.y + dy, g->s.tela.w, g->s.tela.h }); focoRectEm = agoraQuadro ? agoraQuadro : 1u; }
  if (toqueLivre()) {
    if (movel() && g->s.tela.y + dy + g->s.tela.h > 160.0f)   // the screen itself plays too
      ponteiro_alvo_faixa(g->s.tela.x, g->s.tela.y + dy, g->s.tela.w, g->s.tela.h, g->pe ? teaTopoY() / g->e : 0.0f, g->H, teaFocar, NULL, TZ_BT, 0);
    for (int i = 0; i < 3; i++)
      if (g->pe) ponteiro_alvo_faixa(b[i].x, b[i].y - 4.0f, b[i].w, b[i].h + 8.0f, teaTopoY() / g->e, g->barra.y, teaFocar, NULL, TZ_BT, i);
      else alvoToque(b[i], teaFocar, NULL, TZ_BT, i);
  }
}
static void teaColunaSeguir(const TeaGeo *g) {
  float y = g->seg.y, w = g->seg.w, h = w * 9.0f / 16.0f;
  if (!tea.nSeg) return;
  teaKick(i18n("A seguir"), g->seg.x, y, w, 1.0f);
  y += 32.0f;
  for (int i = 0; i < tea.nSeg; i++, y += h + 72.0f) {
    const LtItem *it = teaSegItem(i);
    float f = teaFoco(TZ_SEG) && tea.seg == i ? focoT : 0.0f;
    GfxRect r = { g->seg.x, y, w, h };
    teaMiniatura(r, it, 0.0f, 16.0f, g->cw, f, NULL);
    txt_desenhar_alpha(txt_linha_corta_cru(TXT_G20B, it->titulo, 243, 242, 239, 255, w), r.x, y + h + 10.0f, 0.95f);
    txt_desenhar_alpha(txt_linha_corta_cru(TXT_ILHA_GENERO, it->canal, 243, 242, 239, 255, w), r.x, y + h + 36.0f, 0.60f);
    if (toqueLivre()) alvoToque((GfxRect){ r.x, r.y, w, h + 60.0f }, teaFocar, NULL, TZ_SEG, i);
  }
}
static void teaFilas(const TeaGeo *g, float y0, float yMin, float yMax) {
  float passo = g->cw + g->gap, larg = g->xf - g->x0, og = gfx_opacidade_grupo;
  int fz = teaFoco(TZ_FILA);
  for (int i = 0; i < nSecs; i++) {
    Secao *s = &secs[i];
    float y = y0 + (float)i * g->rowH, yc = y + g->cap, ph = pa_entrada(s->entraEm, 0.0f, ENTRA_MS, agoraQuadro), a = 1.0f;
    TxtLinha t;
    if (y + g->rowH < yMin || y > yMax) continue;
    if (g->tv) a = anim_clamp(1.0f - fabsf((float)i * g->rowH - rolY) / g->rowH * 1.3f, 0.0f, 1.0f);   // one shelf at a time
    if (a <= 0.01f) continue;
    gfx_recorte(0.0f, fmaxf(yMin - 9.0f, y - 9.0f), g->W, yMax - fmaxf(yMin - 9.0f, y - 9.0f));
    gfx_opacidade_grupo = og * a * ph;
    if (g->pe) {
      t = txt_linha_corta_cru(TXT_ILHA_NOME_L, s->titulo, 243, 242, 239, 255, larg);
      txt_desenhar(t, g->x0, y + 2.0f);
    } else {
      t = txt_linha_corta_cru(g->tv ? TXT_ILHA_ITEM : TXT_G20B, s->titulo, 243, 242, 239, 255, larg * 0.5f);
      txt_desenhar_alpha(t, g->x0, y, 0.88f);
      if (g->tv && i + 1 < nSecs) {   // what Down brings
        TxtLinha q = txt_linha_corta_cru(TXT_G20M, secs[i + 1].titulo, 243, 242, 239, 255, larg * 0.4f);
        gfx_icone((GfxRect){ g->xf - 20.0f, y + 2.0f, 20.0f, 20.0f }, "aj_chevron-down", 1, 1, 1, 0.5f);
        txt_desenhar_alpha(q, g->xf - 28.0f - q.w, y + 1.0f, 0.5f);
      }
    }
    if (s->kicker[0] && larg * (g->tv ? 0.55f : 1.0f) - t.w > 130.0f)
      txt_desenhar_alpha(txt_linha_corta_cru(TXT_G18R, s->kicker, 243, 242, 239, 255, larg * (g->tv ? 0.55f : 1.0f) - t.w - 18.0f), g->x0 + t.w + 18.0f, y + (t.h - 22.0f) * 0.5f, 0.6f);
#ifdef NV_TOUCH_UI
    toquerol_vincular(&toqH[i], (GfxRect){ 0.0f, fmaxf(yc, yMin), g->W, fminf(yc + g->ch + g->txt, yMax) - fmaxf(yc, yMin) }, gfx_escala(), 0.0f, fmaxf(0.0f, (float)s->n * passo - g->gap - larg), 0, &s->rolX);
#endif
    if (s->carregando)
      for (int k = 0; (float)k * passo < larg + passo; k++) gfx_esqueleto((GfxRect){ g->x0 + (float)k * passo, yc, g->cw, g->ch }, 20.0f / g->ch, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 0.75f);
    for (int k = 0; k < s->n; k++) {
      GfxRect r = { g->x0 + (float)k * passo - s->rolX, yc, g->cw, g->ch };
      float f = fz && fSec == i && s->col == k ? focoT : 0.0f;
      const LtItem *it = &s->itens[k];
      if (r.x + r.w < -20.0f || r.x > g->W + 20.0f) continue;
      teaMiniatura(r, it, s->prog[k], 20.0f, g->cw, f, &s->ra[k]);
      txt_desenhar_alpha(txt_linha_corta_cru(g->tv ? TXT_ILHA_ITEM : TXT_G20B, it->titulo, 243, 242, 239, 255, g->cw), r.x, yc + g->ch + 10.0f, f > 0.0f ? 1.0f : 0.92f);
      if (g->pe) txt_desenhar_alpha(txt_linha_corta_cru(TXT_G18R, it->canal, 243, 242, 239, 255, g->cw), r.x, yc + g->ch + 38.0f, 0.58f);
      if (toqueLivre()) ponteiro_alvo_faixa(r.x, yc, r.w, g->ch + g->txt, yMin, yMax, teaFocar, NULL, TZ_FILA, i * 64 + k);
    }
    gfx_opacidade_grupo = og;
    gfx_sem_recorte();
  }
}
static void teaHome(void) {
  TeaGeo g = teaGeo();
  float ant = gfx_escala(), dy = g.pe ? -rolY : 0.0f;
  gfx_escala_sair(g.e);
  teaSalaDesenhar(&g, dy, 1.0f, 1);
#ifdef NV_TOUCH_UI
  { float mx = g.pe ? tea.yFilas + (float)nSecs * g.rowH + teaBarraH() / g.e - g.H : (float)nSecs * g.rowH - (g.H - g.yFila);
    if (g.tv) mx = (float)(nSecs - 1) * g.rowH;
    toquerol_vincular(&toqV, (GfxRect){ 0.0f, 0.0f, g.W, g.H }, gfx_escala(), 0.0f, fmaxf(0.0f, mx), 1, &rolY);
    if (toqueLivre()) ponteiro_rolagem(toqueRolar); }
#endif
  teaInfo(&g, dy);
  if (g.pe) teaFilas(&g, tea.yFilas + dy, teaTopoY() / g.e - 6.0f, g.H);
  else {
    teaFilas(&g, g.yFila - rolY, g.yFila, g.H);
    teaLista(&g);
    if (g.tv) {
      txt_desenhar(txt_linha_cru(TXT_AJ_TIT28, nomeMarca(), 243, 242, 239, 255), 44.0f, 44.0f);
      teaColunaSeguir(&g);
    }
    teaPeca(g.topo, "aj_settings-2", TZ_TOPO, 0, 1.0f);
    teaConta((GfxRect){ g.topo.x + (g.tv ? g.topo.w + 12.0f : 0.0f), g.topo.y + (g.tv ? 0.0f : g.topo.h + 12.0f), g.topo.w, g.topo.h }, 1);
  }
  if (!nSecs && !tea.it.id[0]) txt_desenhar_alpha(txt_linha_cru(TXT_BODY, i18n("Carregando…"), 243, 242, 239, 255), g.x0, g.pe ? tea.yFilas + dy : g.yFila, 0.55f);
  gfx_escala_sair(ant);
}
// The other tabs: the same room, dark, behind the Classic lists.
static void teaFundoAbas(void) {
  TeaGeo g = teaGeo();
  float ant = gfx_escala();
  gfx_escala_sair(g.e);
  teaSalaDesenhar(&g, 0.0f, 0.55f, 0);
  gfx_escala_sair(ant);
}

// --- the hall -------------------------------------------------------------------------------
typedef struct { float e, W, H, y0, pw, ph, sw, sh, g1, gap, yPe, yBt, hBt, yChip, hChip, x0; int tv, pe; } SalaGeo;
static SalaGeo salaGeo(void) {
  SalaGeo g;
  float topo, fim, k, g1, g2;
  memset(&g, 0, sizeof g);
  g.e = pagEsc(); g.W = NV_TELA_W / g.e; g.H = NV_TELA_H / g.e; g.tv = !movel(); g.pe = retrato();
  g.x0 = g.tv ? 64.0f : 26.0f;
  topo = g.tv ? 111.0f : g.pe ? teaTopoY() / g.e + 4.0f : (NV_CHROME_TOP + NV_CHROME_H + 16.0f) / g.e;
  fim = g.tv ? 1005.0f : g.pe ? teaBarra().y - 12.0f : g.H - 12.0f;
  g.hBt = g.tv ? 80.0f : fminf(ALVO_MIN / g.e, 76.0f); g.hChip = g.tv ? 58.0f : fminf(ALVO_MIN / g.e, 64.0f);
  g1 = g.tv ? 89.0f : 28.0f; g2 = g.tv ? 35.0f : 14.0f;
  g.ph = fminf(632.0f, fim - g.hChip - g2 - g.hBt - g1 - topo);
  g.y0 = topo;
  if (!g.tv) { float s = fim - g.hChip - g2 - g.hBt - g1 - topo - g.ph; g.y0 += s * 0.35f; g1 += s * 0.10f; }
  k = g.ph / 632.0f;
  // A phone on its side: low posters, so wider ones, or the names have no room.
  g.pw = g.ph * (g.ph < 460.0f ? 1.10f : 0.748f); g.sw = g.pw * (g.ph < 460.0f ? 0.56f : 0.495f); g.sh = g.ph * 0.76f; g.g1 = 54.0f * k; g.gap = 30.0f * k;
  if (g.pe) g.g1 = 26.0f;
  g.yPe = g.y0 + g.ph; g.yBt = g.yPe + g1; g.yChip = g.yBt + g.hBt + g2;
  return g;
}
static void teaTocarSala(int z, int i) {
  if (pag.aberta || !toqueLivre()) return;
  tea.dedo = movel(); zona = Z_CONTEUDO; tea.z = TZ_FILA; tea.hz = z;
  if (z == TS_POSTER) fIdx = i; else if (z == TS_BT) tea.hbt = i; else tea.chip = i;
#ifdef NV_TOUCH_UI
  if (z == TS_POSTER) toquerol_limpar(&toqTeaP);
#endif
}
static void teaTrazer(int i, int b) { (void)b; teaTocarSala(TS_POSTER, i); }   // a poster at the side: comes to the middle
static GfxRect posterRect(const SalaGeo *g, int i) {
  float d = (float)i - tea.pRol, ad = fabsf(d), t = fminf(1.0f, ad), c1 = (g->pw + g->sw) * 0.5f + g->g1;
  float w = g->pw + (g->sw - g->pw) * t, h = g->ph + (g->sh - g->ph) * t, off = ad <= 1.0f ? ad * c1 : c1 + (ad - 1.0f) * (g->sw + g->gap);
  return (GfxRect){ g->W * 0.5f + (d < 0 ? -off : off) - w * 0.5f, g->yPe + 12.0f * t - h, w, h };
}
static void posterDesenhar(const SalaGeo *g, int i, float f) {
  const LtItem *it = &grade[i];
  GfxRect r = posterRect(g, i);
  float t = fminf(1.0f, fabsf((float)i - tea.pRol)), raio = 22.0f, pad = 18.0f + 10.0f * (1.0f - t), asp = 0.0f, x = r.x + pad, w = r.w - 2.0f * pad, y, ht;
  int perto = t < 0.5f;
  char m[180], d[24] = "";
  TxtEstilo est = perto ? g->tv || g->ph > 520.0f ? TXT_LOG_T34 : TXT_G26B : g->ph > 520.0f ? TXT_G23B : TXT_LOG_18B;
  float ld = perto ? (est == TXT_LOG_T34 ? 41.0f : 32.0f) : est == TXT_G23B ? 28.0f : 22.0f;
  GLuint tx;
  if (r.x > g->W || r.x + r.w < 0.0f) return;
  if (!teaFraca()) gfx_rect((GfxRect){ r.x - 40.0f, r.y - 10.0f, r.w + 80.0f, r.h + 60.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.2f, 0, 0, 0, 0.5f);
  tx = perto ? heroiTex(it, &asp) : 0;
  if (tx) {
    gfx_tex_aspect_atual = asp; gfx_card_forcar_cover_atual = 1.0f;
    gfx_rect(r, tx, GFX_CARD, 0, 0, 0, raio / r.h, 0, 0, 0, 1);
    gfx_card_forcar_cover_atual = 0.0f; gfx_tex_aspect_atual = 0.0f;
  } else arte(r, it->capa, g->sh * 16.0f / 9.0f, 0.0f, raio / r.h, 1, NULL);
  if (t > 0.0f) gfx_cor(r, raio / r.h, 0, 0, 0, 0.16f * t);
  gfx_veu_base(r, raio / r.h, 0.46f, 0.88f);
  gfx_anel(r, raio / fminf(r.w, r.h), 1.5f, 1, 1, 1, 0.22f + 0.6f * (1.0f - t));
  teaAro(r, raio, f);
  if (f > 0.0f || (perto && tea.dedo)) { focoRect = rectReal(r); focoRectEm = agoraQuadro ? agoraQuadro : 1u; }
  // Name, channel and length at the foot.
  if (it->vivo) snprintf(d, sizeof d, "%s", i18n("AO VIVO")); else if (it->duracao > 0) tempoTxt((double)it->duracao, d, sizeof d);
  snprintf(m, sizeof m, "%s%s%s", it->canal, it->canal[0] && d[0] ? " \xc2\xb7 " : "", d);
  { TxtEstilo em = !perto ? TXT_ILHA_GENERO : g->ph < 460.0f ? TXT_G18R : TXT_ILHA_CORPO;
    TxtLinha l;
    if (teaTxW(em, m) > w && d[0]) {   // the length stays, the name of the channel gives way
      float wd = teaTxW(em, d) + teaTxW(em, " \xc2\xb7 ");
      TxtLinha q = txt_linha_cru(em, d, 243, 242, 239, 255);
      l = txt_linha_corta_cru(em, it->canal, 243, 242, 239, 255, w - wd);
      y = r.y + r.h - pad + 2.0f - l.h;
      txt_desenhar_alpha(q, x + l.w + (wd - q.w), y, 0.72f);
    } else { l = txt_linha_cru(em, m, 243, 242, 239, 255); y = r.y + r.h - pad + 2.0f - l.h; }
    txt_desenhar_alpha(l, x, y, 0.72f);
    ht = txt_bloco_corta_cru(est, it->titulo, 243, 242, 239, x, 0.0f, w, ld, 0.0f, perto ? 3 : 2);
    txt_bloco_corta_cru(est, it->titulo, 243, 242, 239, x, y - ht - 5.0f, w, ld, 1.0f, perto ? 3 : 2); }
  if (gradeProg[i] > 0.01f && !it->vivo) {
    GfxRect b = { x, r.y + r.h - 12.0f, w, 5.0f };
    gfx_cor(b, 0.5f, 1, 1, 1, 0.3f); b.w *= fminf(1.0f, gradeProg[i]); gfx_cor(b, 0.5f, 1, 1, 1, 1.0f);
  }
  teaAbrindo(r, raio / r.h, it);
}
static void teaSalaPosters(void) {
  SalaGeo g = salaGeo();
  LtBib *b = legacytube_bib();
  const LtItem *it = &grade[fIdx];
  float ant = gfx_escala(), chao = g.yPe + 15.0f, x, tot;
  int fz = zona == Z_CONTEUDO && !tea.dedo && !menuAberto && !pag.aberta && !contaModal, c = (int)(tea.pRol + 0.5f), nb = 2 + (it->canalUrl[0] != 0);
  gfx_escala_sair(g.e);
  // The wall takes the light of the poster in the middle; the floor is dark.
  { float md[3], p[3] = { 0.0f, 0.5f, 1.0f }, v[3] = { 0.0f, 0.55f, 1.0f };
    unsigned h[3], w[3] = { 0x00000099u, 0x00000033u, 0x00000000u }, f[2];
    for (int i = 0; i < 3; i++) md[i] = (tea.c1[i] + tea.c2[i]) * 0.5f;
    h[0] = teaRgba(tea.c1, 0.42f, 1.0f); h[1] = teaRgba(md, 0.58f, 1.0f); h[2] = teaRgba(tea.c2, 0.42f, 1.0f);
    gfx_degrade((GfxRect){ 0, 0, g.W, chao }, 0.0f, 1, 3, p, h);
    gfx_degrade((GfxRect){ 0, 0, g.W, chao }, 0.0f, 0, 3, v, w);
    f[0] = teaRgba(md, 0.10f, 1.0f); f[1] = 0x030306ffu;
    { float q[2] = { 0.0f, 0.55f };
      gfx_degrade((GfxRect){ 0, chao, g.W, g.H - chao }, 0.0f, 0, 2, q, f); }
    gfx_cor((GfxRect){ 0, chao, g.W, 2.0f }, 0.0f, md[0] * 0.9f, md[1] * 0.9f, md[2] * 0.9f, 0.55f);
    if (!teaFraca()) gfx_rect((GfxRect){ g.W * 0.5f - g.pw, chao - 30.0f, g.pw * 2.0f, 130.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, md[0], md[1], md[2], 0.30f); }
  // From the sides to the middle: the one in the middle is on top.
  for (int d = 8; d >= 0; d--) for (int k = -1; k <= 1; k += 2) {
    int i = c + d * k;
    GfxRect r;
    if ((!d && k > 0) || i < 0 || i >= nGrade) continue;
    posterDesenhar(&g, i, fz && tea.hz == TS_POSTER && i == fIdx ? focoT : 0.0f);
    r = posterRect(&g, i);
    if (toqueLivre() && r.x < g.W && r.x + r.w > 0.0f) {
      if (i == c) ponteiro_alvo(r.x, r.y, r.w, r.h, teaTocarSala, NULL, TS_POSTER, i);
      else ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, teaTrazer, i, 0);
    }
  }
#ifdef NV_TOUCH_UI
  { static float px;   // the drag, in px of the posters
    float passo = g.sw + g.gap;
    if (!toquerol_livre(&toqTeaP)) px = tea.pRol * passo;
    toquerol_vincular(&toqTeaP, (GfxRect){ 0, g.y0, g.W, g.ph + 10.0f }, gfx_escala(), 0.0f, (float)(nGrade - 1) * passo, 0, &px);
    if (toquerol_livre(&toqTeaP)) {
      tea.pRol = px / passo; fIdx = (int)(tea.pRol + 0.5f);
      if (fIdx >= nGrade) fIdx = nGrade - 1;
    } }
#endif
  // The buttons.
  { char r0[96], r2[160];
    const char *s[3] = { teaRotTocar(it, r0, sizeof r0), ltbib_depois_tem(b, it->id) ? i18n("Tirar de Assistir depois") : i18n("Assistir depois"), r2 };
    const char *ic[3] = { "aj_play", ltbib_depois_tem(b, it->id) ? "aj_check" : "aj_clock", "aj_user" };
    float w[3], gap = 14.0f, mx = g.W - 2.0f * g.x0;
    int disco[3] = { 0, 0, 0 };
    snprintf(r2, sizeof r2, i18n("Abrir %s"), it->canal);
    for (;;) {
      tot = gap * (float)(nb - 1);
      for (int i = 0; i < nb; i++) tot += w[i] = disco[i] ? g.hBt : teaBotaoW(s[i], i == 2 ? NULL : ic[i], g.hBt, i ? TXT_ILHA_NOME : TXT_V2_LN_B) + (i ? 0.0f : 18.0f);
      if (tot <= mx) break;
      if (!disco[1]) disco[1] = 1; else if (nb > 2 && !disco[2]) disco[2] = 1; else break;
    }
    x = (g.W - tot) * 0.5f;
    for (int i = 0; i < nb; x += w[i] + gap, i++) {
      GfxRect r = { x, g.yBt, w[i], g.hBt };
      teaBotao(r, disco[i] ? NULL : s[i], disco[i] || i < 2 ? ic[i] : NULL, i ? TXT_ILHA_NOME : TXT_V2_LN_B, !i, fz && tea.hz == TS_BT && tea.hbt == i ? focoT : 0.0f, 1.0f);
      if (toqueLivre()) alvoToque(r, teaTocarSala, NULL, TS_BT, i);
    } }
  // The channels.
  { float xs[LTB_SUBS], ws[LTB_SUBS], av = g.hChip - 14.0f, vis = g.W - 2.0f * g.x0, off;
    TxtEstilo est = g.tv ? TXT_G21B : TXT_G20B;
    int n = b->nSubs < LTB_SUBS ? b->nSubs : LTB_SUBS;
    tot = 0.0f;
    for (int i = 0; i < n; i++) {   // measured once each: the list may be long
      static float mw[LTB_SUBS]; static unsigned mc[LTB_SUBS];
      unsigned h = 2166136261u ^ (unsigned)est;
      for (const char *q = b->subs[i].nome; *q; q++) h = (h ^ (unsigned char)*q) * 16777619u;
      if (mc[i] != h) { mw[i] = fminf(320.0f, teaTxW(est, b->subs[i].nome)); mc[i] = h; }
      ws[i] = mw[i] + av + 7.0f + 12.0f + 24.0f; xs[i] = tot; tot += ws[i] + 14.0f;
    }
    tot -= 14.0f; off = fmaxf(0.0f, (vis - tot) * 0.5f);
    if (n) {
#ifdef NV_TOUCH_UI
      toquerol_vincular(&toqTeaC, (GfxRect){ 0, g.yChip - 6.0f, g.W, g.hChip + 12.0f }, gfx_escala(), 0.0f, fmaxf(0.0f, tot - vis), 0, &tea.chipRol);
      if (!toquerol_livre(&toqTeaC) && !tea.dedo)
#endif
        tea.chipRol += (ltteatro_rolar(tea.chipRol, xs[tea.chip], ws[tea.chip], vis, tot, 60.0f) - tea.chipRol) * 0.25f;
      if (off > 0.0f) tea.chipRol = 0.0f;
    }
    for (int i = 0; i < n; i++) {
      GfxRect r = { g.x0 + off + xs[i] - tea.chipRol, g.yChip, ws[i], g.hChip };
      float f = fz && tea.hz == TS_CHIP && tea.chip == i ? focoT : 0.0f;
      TxtLinha l;
      if (r.x + r.w < 0.0f || r.x > g.W) continue;
      teaVidro(r, 0.5f, 1.0f);
      if (f > 0.0f) gfx_cor(r, 0.5f, 1, 1, 1, 0.16f * f);
      teaAro(r, r.h * 0.5f, f);
      discoFoto((GfxRect){ r.x + 7.0f, r.y + 7.0f, av, av }, b->subs[i].avatar, b->subs[i].nome, 1.0f);
      l = txt_linha_corta_cru(est, b->subs[i].nome, 243, 242, 239, 255, ws[i] - av - 40.0f);
      txt_desenhar_alpha(l, r.x + 7.0f + av + 12.0f, r.y + (r.h - l.h) * 0.5f, 0.95f);
      if (toqueLivre()) alvoToque(r, teaTocarSala, NULL, TS_CHIP, i);
    } }
#ifdef NV_TOUCH_UI
  toquerol_vincular(&toqV, (GfxRect){ 0, 0, 0, 0 }, 1.0f, 0.0f, 0.0f, 1, &rolY);
  if (toqueLivre()) ponteiro_rolagem(toqueRolar);
#endif
  gfx_escala_sair(ant);
}

// --- the video page ---------------------------------------------------------------------------
static void teaGeoPagina(PagGeo *g) {
  float hA, tH, mg;
  g->tea = 1; g->linhas = 2;
  if (g->ret) {
    g->hAcao = fminf(ALVO_MIN / g->e, 78.0f);
    g->box = (GfxRect){ 18.0f, (NV_CHROME_TOP + NV_CHROME_H + 12.0f) / g->e, g->W - 36.0f, (g->W - 36.0f) * 9.0f / 16.0f };
    if (g->box.h > g->H * 0.40f) { g->box.h = g->H * 0.40f; g->box.w = g->box.h * 16.0f / 9.0f; g->box.x = (g->W - g->box.w) * 0.5f; }
    g->tira = (GfxRect){ g->box.x, g->box.y + g->box.h + 14.0f, g->box.w, teaCapitulos() ? 92.0f : 30.0f };
    g->x0 = 26.0f; g->colW = g->W - 52.0f; g->yTexto = g->tira.y + g->tira.h + 18.0f;
    return;
  }
  if (!g->mv) {
    g->box = (GfxRect){ 260.0f, 44.0f, 1400.0f, 788.0f }; g->tira = (GfxRect){ 260.0f, 862.0f, 1400.0f, 111.0f };
    g->hAcao = 58.0f; g->yTexto = 1000.0f; g->colW = 1400.0f; g->x0 = 260.0f; g->hTopo = 0.0f;
    g->col = 1; g->wCol = 190.0f; g->xCom = 38.0f; g->xSeg = 1692.0f; g->yCol = 104.0f;
    g->painel = (GfxRect){ g->W - 36.0f - 620.0f, 36.0f, 620.0f, g->H - 72.0f };
    return;
  }
  { float y0 = 14.0f, w, h, wM, r;
    mg = g->e > 1.5f ? 54.0f : 20.0f;
    hA = fminf(ALVO_MIN / g->e, 78.0f); tH = g->H < 700.0f ? 62.0f : 88.0f;
    g->col = g->W / g->H >= 1.6f; g->hTopo = hA; g->hAcao = hA;
    if (!g->col) y0 = 16.0f + hA + 12.0f;
    wM = g->col ? g->W - 2.0f * (mg + 190.0f + 18.0f) : g->W - 2.0f * mg;
    h = g->H - y0 - 12.0f - tH - 12.0f - hA - 14.0f; w = h * 16.0f / 9.0f;
    if (w > wM) { w = wM; h = w * 9.0f / 16.0f; }
    r = g->H - y0 - h - 12.0f - tH - 12.0f - hA - 14.0f;
    y0 += r * 0.35f;
    g->box = (GfxRect){ (g->W - w) * 0.5f, y0, w, h };
    g->tira = (GfxRect){ g->box.x, y0 + h + 12.0f, w, tH };
    g->yTexto = g->tira.y + tH + 12.0f + r * 0.3f;
    g->x0 = mg; g->colW = g->W - 2.0f * mg;
    if (g->col) { g->wCol = fminf(g->box.x - mg - 18.0f, 240.0f); g->xCom = mg; g->xSeg = g->box.x + w + 18.0f; g->yCol = 16.0f + hA + 14.0f; }
    { float pw = fminf(g->W * 0.56f, 620.0f);
      g->painel = (GfxRect){ g->W - mg - pw, 14.0f, pw, g->H - 28.0f }; } }
}
static void teaAbrirPainel(int a) {
  if (retrato()) { irAbaPagina(a); if (!pagDedo) focarLista(); return; }
  tea.painel = 1; tea.volta = pag.zona == PZ_LISTA || pag.zona == PZ_ABAS ? PZ_ACOES : pag.zona;
  irAbaPagina(a);
  pag.zona = PZ_ABAS;
  if (!pagDedo) focarLista();
}
static void teaFecharPainel(void) { tea.painel = 0; pag.zona = tea.volta; pag.aba = PAB_SEGUIR; pag.extra = 0.0f; }
// With the lights off the ring around the picture goes out too.
static float teaAroCaixa(void) { return !teaLigado() ? 1.0f : 1.0f - anim_clamp((tea.luz - 0.6f) / 0.25f, 0.0f, 1.0f); }
static void teaAlternarLuzes(void) { tea.luzes = !tea.luzes; teaAcordar(); }
// "..." of the page: what is not in the row of buttons here.
static void teaAoMenu(void) {
  int toca = tocandoNaPagina();
  if (toca && pag.nRel > 0 && !acaoNaLinha(AP_PROXIMO)) menuAcoes[menuN++] = AC_PROXIMO;
  if (toca && !acaoNaLinha(AP_LUZES)) menuAcoes[menuN++] = AC_LUZES;
  if (retrato()) return;   // the three tabs are on the page
  if (!acaoNaLinha(AP_COMENT)) menuAcoes[menuN++] = AC_COMENT;
  if (!acaoNaLinha(AP_SEGUIR)) menuAcoes[menuN++] = AC_SEGUIR;
  menuAcoes[menuN++] = AC_DETALHES;
}
static int teaNCom(void) { LtcEstado e; ltcom_estado(&e); return e.n < LTCOM_MAX ? e.n : LTCOM_MAX; }

// The buttons, in order; those that do not fit go to "..." (abrirMenu).
static int teaAcoes(AcaoPos *v, const PagGeo *g, int toca, int canal) {
  int n = 0;
#define POR(a, d) do { v[n].ap = (a); v[n].disco = (d); n++; } while (0)
  if (g->ret) {
    if (canal) POR(AP_INSCREVER, 0);
    if (toca) POR(AP_PAUSA, 1);
    POR(AP_TOCAR, 0);
    if (toca) POR(AP_LUZES, 0);
    POR(AP_DEPOIS, 1); POR(AP_QUALIDADE, 1); POR(AP_LEGENDAS, 1);
  } else {
    int curta = g->mv;   // wide buttons, a short row: the lights before what "..." has too
    if (toca) { POR(AP_PAUSA, 1); if (pag.nRel > 0) POR(AP_PROXIMO, 0); }
    POR(AP_TOCAR, 0);
    if (toca && curta) POR(AP_LUZES, 0);
    if (canal) POR(AP_INSCREVER, 0);
    POR(AP_COMENT, 0);
    if (!g->col) POR(AP_SEGUIR, 0);
    POR(AP_QUALIDADE, 0);
    if (toca && !curta) POR(AP_LUZES, 0);
    POR(AP_DEPOIS, 1);
    if (!toca) { POR(AP_LEGENDAS, 1); POR(AP_VELOCIDADE, 1); }
  }
#undef POR
  return n;
}
// The page keys that only this look has. 1 = used; 0 = the common ones follow (eventoPagina).
static int teaEventoPagina(SDL_Keycode t, int ok) {
  PagGeo g = geoPagina();
  int nc = teaCapitulos(), volta = t == SDLK_AC_BACK || t == SDLK_ESCAPE || t == SDLK_BACKSPACE;
  AcaoPos v[AP_N];
  teaAcordar(); teaSoltarDedo();
  if (!g.ret && tea.painel) { if (volta || (t == SDLK_LEFT && pag.zona == PZ_LISTA)) { teaFecharPainel(); return 1; } return 0; }
  if (volta) return 0;
  switch (pag.zona) {
    case PZ_VIDEO:
      if (t == SDLK_DOWN && nc) { pag.zona = PZ_TCAP; return 1; }
      if (g.ret || !g.col) return 0;
      if (t == SDLK_RIGHT) { pag.aba = PAB_SEGUIR; focarLista(); return 1; }
      if (t == SDLK_LEFT && teaNCom()) { pag.zona = PZ_TCOM; return 1; }
      return 0;
    case PZ_TCAP:
      if (ok) { const LtpInfo *in = legacytube_info(); if (nc) video_buscar(in->c[tea.cap].t); }
      else if (t == SDLK_LEFT) { if (tea.cap > 0) tea.cap--; else if (g.col && !g.ret && teaNCom()) pag.zona = PZ_TCOM; }
      else if (t == SDLK_RIGHT) { if (tea.cap < nc - 1) tea.cap++; else if (g.col && !g.ret) { pag.aba = PAB_SEGUIR; focarLista(); } }
      else if (t == SDLK_UP) pag.zona = PZ_VIDEO;
      else if (t == SDLK_DOWN) { pag.zona = PZ_ACOES; pag.acao = 0; }
      return 1;
    case PZ_TCOM: {
      int n = teaNCom();
      if (tea.com >= n) tea.com = n ? n - 1 : 0;
      if (ok) { int i = tea.com; teaAbrirPainel(PAB_COMENT); if (n) focarItem(i); }
      else if (t == SDLK_UP) { if (tea.com > 0) tea.com--; }
      else if (t == SDLK_DOWN) { if (tea.com < n - 1) tea.com++; else { ltcom_mais(); pag.zona = PZ_ACOES; pag.acao = 0; } }
      else if (t == SDLK_RIGHT) pag.zona = PZ_VIDEO;
      else if (t == SDLK_LEFT) fecharPagina();
      return 1; }
    case PZ_ACOES:
      if (t == SDLK_UP && nc) { pag.zona = PZ_TCAP; return 1; }
      if (g.ret || !g.col) return 0;
      if (t == SDLK_LEFT && pag.acao == 0) { if (teaNCom()) pag.zona = PZ_TCOM; else fecharPagina(); return 1; }
      if (t == SDLK_RIGHT && pag.acao >= acoesPagina(v) - 1) { pag.aba = PAB_SEGUIR; focarLista(); return 1; }
      return 0;
    case PZ_LISTA:
      if (g.ret || !g.col) return 0;
      if (t == SDLK_UP && pag.foco[PAB_SEGUIR] == 0) return 1;
      if (t == SDLK_DOWN && pag.foco[PAB_SEGUIR] >= pag.nRel) { pag.zona = PZ_ACOES; pag.acao = 0; return 1; }
      return 0;
    default: return 0;
  }
}
static void teaToquePag(int z, int i) {
  if (!pag.aberta || !toqueLivre()) return;
  pag.contaFim = 0; pagDedo = movel();
  teaAcordar();
  if (z == PZ_TCAP) { const LtpInfo *in = legacytube_info(); if (i < teaCapitulos()) video_buscar(in->c[i].t); }
  else if (z == PZ_TCOM) { tea.com = i; pag.zona = PZ_ACOES; teaAbrirPainel(PAB_COMENT); }
  else teaFecharPainel();
}

// A frame of the video for a chapter, from the sheets the player already has.
static int teaQuadro(GfxRect r, const LtpInfo *in, int i, double dur, float raio, float a) {
  int folha, col, lin, lf;
  double t = in->c[i].t, f = i + 1 < in->nc ? in->c[i + 1].t : dur;
  float asp, fa, ca = r.w / r.h, kw = 1.0f, kh = 1.0f;
  GLuint tex;
  if (in->nSb <= 0 || in->fraco || teaFraca() || ajustes_lt_fraco() == 1) return 0;
  t += f > t ? fmin(20.0, (f - t) * 0.4) : 0.0;
  if (!ltp_storyboard_quadro(in, t, &folha, &col, &lin)) return 0;
  tex = tex_obter_larg(in->sb[folha], (float)(in->sbW * in->sbX));
  asp = tex ? tex_aspecto(in->sb[folha]) : 0.0f;
  if (asp <= 0.0f || in->sbH <= 0) return 0;
  lf = (int)floorf((float)(in->sbX * in->sbW) / (asp * (float)in->sbH) + 0.5f);   // the last sheet may be shorter
  if (lf < 1) lf = 1;
  if (lf > in->sbY) lf = in->sbY;
  if (lin >= lf) lin = lf - 1;
  fa = (float)in->sbW / (float)in->sbH;
  if (ca < fa) kw = ca / fa; else kh = fa / ca;
  kw *= 0.97f; kh *= 0.97f;
  gfx_janela_atual[0] = ((float)col + (1.0f - kw) * 0.5f) / (float)in->sbX; gfx_janela_atual[1] = ((float)lin + (1.0f - kh) * 0.5f) / (float)lf;
  gfx_janela_atual[2] = kw / (float)in->sbX; gfx_janela_atual[3] = kh / (float)lf;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, tex, GFX_JANELA, 0, 0, 0, raio / r.h, 1, 1, 1, a);
  gfx_janela_atual[0] = gfx_janela_atual[1] = 0.0f; gfx_janela_atual[2] = gfx_janela_atual[3] = 1.0f;
  return 1;
}
// THE FILM STRIP: a frame of each chapter, the current one wide with the playhead. Without
// chapters, the plain bar (with what SponsorBlock marks).
static void teaTira(const PagGeo *g) {
  static float x[LTP_CAP_MAX], w[LTP_CAP_MAX];
  static double ini[LTP_CAP_MAX];
  const LtpInfo *in = legacytube_info();
  int nc = teaCapitulos(), at, toca = tocandoNaPagina();
  const LtbEntrada *h = ltbib_hist_achar(legacytube_bib(), pag.it.id);
  double dur = toca ? video_duracao() : 0.0, pos = toca ? video_pos() : h ? h->pos : 0.0;
  GfxRect t = g->tira;
  if (dur <= 0) dur = h && h->dur > 0 ? h->dur : (double)pag.it.duracao;
  if (pos > dur) pos = dur;
  if (!nc) {
    LtTrecho tr[LT_MAX_TRECHOS];
    float ti[LT_MAX_TRECHOS], tf[LT_MAX_TRECHOS], y = t.y + (g->ret ? t.h * 0.5f : fminf(t.h * 0.5f, 34.0f));
    int nt;
    if (pag.it.vivo || dur <= 0) return;
    plrui_barra(t.x, y - 3.0f, t.w, (float)(pos / dur), 0.0f, 0, NULL, 0, 1.0f);
    nt = legacytube_trechos_fracoes(tr, legacytube_trechos_de(pag.it.id, tr, LT_MAX_TRECHOS), dur, ti, tf, LT_MAX_TRECHOS);
    if (nt > 0) plrui_barra_trechos(t.x, y - 3.0f, t.w, 0, ti, tf, nt, 1.0f);
    if (pos > 0) gfx_cor((GfxRect){ t.x + t.w * (float)(pos / dur) - 9.0f, y - 9.0f, 18.0f, 18.0f }, 0.5f, 1, 1, 1, 1.0f);
    return;
  }
  for (int i = 0; i < nc; i++) ini[i] = in->c[i].t;
  at = ltp_capitulo_em(in->c, nc, pos);
  { float tot = ltteatro_tira(nc, at, t.w, 8.0f, g->mv && g->e > 1.5f ? 70.0f : 118.0f, x, w);
#ifdef NV_TOUCH_UI
    toquerol_vincular(&toqTeaT, t, gfx_escala(), 0.0f, fmaxf(0.0f, tot - t.w), 0, &tea.capRol);
#else
    (void)tot;
#endif
  }
  gfx_recorte(t.x - 9.0f, t.y - 9.0f, t.w + 18.0f, t.h + 18.0f);
  for (int p = 0; p < 2; p++) for (int i = 0; i < nc; i++) {
    GfxRect r = { t.x + x[i] - tea.capRol, t.y, w[i], t.h };
    int f = focoDaPagina(PZ_TCAP) && tea.cap == i;
    float raio = fminf(18.0f, w[i] * 0.25f), k = raio / fminf(r.w, r.h);
    if (f != p || r.x + r.w < t.x || r.x > t.x + t.w) continue;
    if (!teaQuadro(r, in, i, dur, raio, 1.0f)) arte(r, pag.it.capa, CARD_W, 0.0f, raio / r.h, 0, NULL);
    if (i != at) gfx_cor(r, k, 0, 0, 0.02f, f ? 0.15f : 0.45f);
    gfx_veu_base(r, k, 0.6f, 0.75f);
    if (i == at) {
      float px = r.x + r.w * ltteatro_capitulo_frac(ini, nc, i, dur, pos);
      gfx_cor((GfxRect){ anim_clamp(px, r.x + 5.0f, r.x + r.w - 9.0f), r.y + 4.0f, 4.0f, r.h - 8.0f }, 0.5f, 1, 1, 1, 1.0f);
      gfx_anel(r, k, 3.0f, 1, 1, 1, f ? 1.0f : 0.88f);
    }
    if (f) teaAro(r, raio, focoT);
    if (i == at || r.w >= 104.0f) {
      TxtLinha l = txt_linha_corta_cru(g->mv ? TXT_G16B : i == at ? TXT_LOG_19B : TXT_LOG_18B, in->c[i].nome, 243, 242, 239, 255, r.w - 26.0f);
      txt_desenhar_alpha(l, r.x + 15.0f, r.y + r.h - l.h - 10.0f, i == at || f ? 1.0f : 0.74f);
    }
    if (toqueLivre()) {
      float a0 = fmaxf(r.x, t.x), a1 = fminf(r.x + r.w, t.x + t.w);
      if (a1 - a0 > 8.0f) ponteiro_alvo(a0, r.y, a1 - a0, r.h, NULL, teaToquePag, PZ_TCAP, i);
    }
  }
  gfx_sem_recorte();
  if (focoDaPagina(PZ_TCAP) && w[tea.cap] < 420.0f && teaTxW(TXT_LOG_18B, in->c[tea.cap].nome) > w[tea.cap] - 26.0f) {   // the whole name of a narrow one
    TxtLinha l = txt_linha_corta_cru(TXT_ILHA_ITEM, in->c[tea.cap].nome, 243, 242, 239, 255, t.w - 60.0f);
    float cx = anim_clamp(t.x + x[tea.cap] - tea.capRol + w[tea.cap] * 0.5f, t.x + l.w * 0.5f + 20.0f, t.x + t.w - l.w * 0.5f - 20.0f);
    GfxRect r = { cx - l.w * 0.5f - 18.0f, t.y - 62.0f, l.w + 36.0f, 46.0f };
    gfx_cor(r, 0.5f, 0.05f, 0.05f, 0.08f, 0.94f);
    txt_desenhar(l, r.x + 18.0f, r.y + (r.h - l.h) * 0.5f);
  }
}
// Title, channel with the chapter, and the time, over the picture. Returns the line the subtitles
// must stay above.
static float teaPorCima(GfxRect c, float raio, const LtItem *it) {
  const LtpInfo *in = legacytube_info();
  int nc = teaCapitulos(), grande = c.w > 1000.0f;
  float a = tea.ov, pad = grande ? 38.0f : 24.0f, x = c.x + pad, w = c.w - 2.0f * pad, y = c.y + c.h - (grande ? 34.0f : 20.0f);
  int toca = tocandoNaPagina() && video_pronto();
  double dur = toca ? video_duracao() : (double)it->duracao, pos = toca ? video_pos() : retomadaDe(it);
  char m[260] = "", t[64] = "", p[24], q[24];
  TxtEstilo em = grande ? TXT_HERO_META_G : TXT_G20M;
  TxtLinha l, lt = { 0 };
  if (a <= 0.02f) return c.y + c.h - 24.0f;
  gfx_veu_base(c, raio, retrato() ? 0.30f : 0.40f, 0.72f * a);
  if (it->vivo) snprintf(t, sizeof t, "%s", i18n("AO VIVO"));
  else if (dur > 0) { plrui_tempo(p, sizeof p, pos > dur ? dur : pos); plrui_tempo(q, sizeof q, dur); snprintf(t, sizeof t, "%s / %s", p, q); }
  if (t[0]) { lt = txt_linha_cru(grande ? TXT_ILHA_NOME : TXT_G20B, t, 243, 242, 239, 255); txt_desenhar_alpha(lt, c.x + c.w - pad - lt.w, y - lt.h, a); }
  if (retrato()) {   // the title is below; here the whole name of the chapter
    int i = nc ? ltp_capitulo_em(in->c, nc, pos) : -1;
    if (i >= 0) { l = txt_linha_corta_cru(TXT_G20B, in->c[i].nome, 243, 242, 239, 255, w - lt.w - 24.0f); txt_desenhar_alpha(l, x, y - l.h, a); }
    return y - lt.h - 6.0f;
  }
  { size_t k = (size_t)snprintf(m, sizeof m, "%s", it->canal);
    if (nc && k < sizeof m - 60) {
      int i = ltp_capitulo_em(in->c, nc, pos);
      k += (size_t)snprintf(m + k, sizeof m - k, "%s", k ? " \xc2\xb7 " : "");
      snprintf(m + k, sizeof m - k, i18n("Capítulo %d de %d"), i < 0 ? 1 : i + 1, nc);
    } }
  l = txt_linha_corta_cru(em, m, 243, 242, 239, 255, w - lt.w - 30.0f);
  y -= l.h; txt_desenhar_alpha(l, x, y, 0.74f * a);
  { TxtEstilo e = grande ? TXT_LOG_N44 : TXT_LOG_T31;
    l = txt_linha_corta_cru(e, it->titulo, 243, 242, 239, 255, w);
    if (teaTxW(e, it->titulo) > w) { e = grande ? TXT_LOG_T34 : TXT_G26B; l = txt_linha_corta_cru(e, it->titulo, 243, 242, 239, 255, w); }
    y -= l.h + 6.0f; txt_desenhar_alpha(l, x, y, a); }
  return y - 4.0f;
}
// The light of the page: the two colours of the video, and its glow around the picture.
static void teaLuzPagina(const PagGeo *g) {
  float md[3], p[3] = { 0.0f, 0.5f, 1.0f }, v[3] = { 0.0f, 0.35f, 1.0f };
  unsigned h[3], w[3] = { 0x00000000u, 0x0000001au, 0x000000d0u };
  for (int i = 0; i < 3; i++) md[i] = (tea.c1[i] + tea.c2[i]) * 0.5f;
  h[0] = teaRgba(tea.c1, 0.34f, 1.0f); h[1] = teaRgba(md, 0.40f, 1.0f); h[2] = teaRgba(tea.c2, 0.34f, 1.0f);
  if (teaFraca()) { gfx_cor((GfxRect){ 0, 0, g->W, g->H }, 0.0f, md[0] * 0.14f, md[1] * 0.14f, md[2] * 0.14f, 1.0f); return; }
  gfx_degrade((GfxRect){ 0, 0, g->W, g->H }, 0.0f, 1, 3, p, h);
  gfx_degrade((GfxRect){ 0, 0, g->W, g->H }, 0.0f, 0, 3, v, w);
  { float m = 90.0f;
    GfxRect r = { g->box.x - m, g->box.y - m, g->box.w + 2.0f * m, g->box.h + 2.0f * m };
    gfx_rect(r, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.12f, md[0] * 1.1f, md[1] * 1.1f, md[2] * 1.2f, 0.62f); }
}
static float comCartaoH(int i, float w, int max) {
  int n = lttexto_linhas(TXT_G18R, ltcom_item(i)->texto, w - 30.0f);
  return 14.0f + 26.0f + (float)(n < 1 ? 1 : n > max ? max : n) * 23.0f + 14.0f;
}
static void teaColunaComent(const PagGeo *g) {
  LtcEstado e;
  float x = g->xCom, w = g->wCol, y = g->yCol, fim = g->tira.y + g->tira.h;
  int n = teaNCom(), vis = 0, max = 4;
  ltcom_estado(&e);
  teaKick(i18n("Comentários"), x, y, w, 1.0f);
  y += 40.0f;
  if (!n) {
    const char *m = e.desligados ? i18n("Comentários desativados neste vídeo.") : e.estado == LTCOM_ERRO ? i18n("Não deu para carregar")
                  : e.estado == LTCOM_PRONTO ? i18n("Nada por aqui ainda") : tocandoNaPagina() ? i18n("Carregando…") : "";
    if (m[0]) txt_bloco_corta_cru(TXT_G18R, m, 243, 242, 239, x, y, w, 24.0f, 0.55f, 4);
    return;
  }
  if (tea.com >= n) tea.com = n - 1;
  if (tea.com < tea.comTopo) tea.comTopo = tea.com;
  for (;;) {   // the one in focus whole
    float yy = y;
    for (int i = tea.comTopo; i <= tea.com; i++) yy += comCartaoH(i, w, max) + 14.0f;
    if (yy - 14.0f <= fim || tea.comTopo >= tea.com) break;
    tea.comTopo++;
  }
  lttexto_faixa(0.0f, g->H);
  for (int i = tea.comTopo; i < n; i++) {
    const LtpComent *c = ltcom_item(i);
    float h = comCartaoH(i, w, max), f = focoDaPagina(PZ_TCOM) && tea.com == i ? focoT : 0.0f;
    GfxRect r = { x, y, w, h };
    if (y + h > fim && vis) break;
    teaVidro(r, 20.0f / fminf(w, h), 1.0f);
    if (f > 0.0f) gfx_cor(r, 20.0f / fminf(w, h), 1, 1, 1, 0.12f * f);
    teaAro(r, 20.0f, f);
    txt_desenhar(txt_linha_corta_cru(TXT_LOG_18B, c->autor, 243, 242, 239, 255, w - 30.0f), x + 15.0f, y + 12.0f);
    lttexto(TXT_G18R, c->texto, 243, 242, 239, x + 15.0f, y + 39.0f, w - 30.0f, 23.0f, 0.74f, max);
    if (toqueLivre()) ponteiro_alvo(x, y, w, h + 10.0f, NULL, teaToquePag, PZ_TCOM, i);
    y += h + 14.0f; vis++;
  }
}
static void teaChave(GfxRect c, int lig) {
  float ar, ag, ab, d = c.h - 8.0f;
  ajustes_acento(&ar, &ag, &ab);
  if (lig) gfx_cor(c, 0.5f, ar, ag, ab, 1.0f); else gfx_cor(c, 0.5f, 1, 1, 1, 0.22f);
  gfx_cor((GfxRect){ lig ? c.x + c.w - 4.0f - d : c.x + 4.0f, c.y + 4.0f, d, d }, 0.5f, 1, 1, 1, lig ? 1.0f : 0.75f);
}
// Up next, at the right: the switch of the autoplay is in the heading.
static void teaColunaSeg(const PagGeo *g) {
  float x = g->xSeg, w = g->wCol, y = g->yCol, th = w * 9.0f / 16.0f, passo = th + 74.0f, yl, *rol = &pag.rol[PAB_SEGUIR];
  GfxRect c = { x + w - 50.0f, y - 4.0f, 50.0f, 28.0f };
  int f0 = focoDaPagina(PZ_LISTA) && !tea.painel && pag.foco[PAB_SEGUIR] == 0;
  teaKick(i18n("A seguir"), x, y, w - 60.0f, 1.0f);
  teaChave(c, ajustes_lt_autoplay());
  if (toqueLivre()) alvoToque((GfxRect){ x, y - 12.0f, w, 44.0f }, (PonteiroFn)toquePagina, NULL, PZ_LISTA, 0);
  yl = y + 40.0f;
  if (!tea.painel) { pagUtil = g->tira.y + g->tira.h - yl; pagAltura = (float)pag.nRel * passo; if (f0) marcarFoco(0.0f, 0.0f); }
  if (!pag.nRel) {
    int carrega = pag.estRel == LT_CARREGANDO || pag.estRel == LT_PARADO;
    if (carrega) for (int i = 0; i < 4; i++) gfx_esqueleto((GfxRect){ x, yl + (float)i * passo, w, th }, 14.0f / th, 1, 1, 1, 0.08f);
    else txt_bloco_corta_cru(TXT_G18R, pag.estRel == LT_ERRO ? i18n("Não deu para carregar") : i18n("Nada por aqui ainda"), 243, 242, 239, x, yl, w, 24.0f, 0.55f, 3);
  }
  gfx_recorte(x - 9.0f, yl - 9.0f, w + 18.0f, g->tira.y + g->tira.h - yl + 9.0f);
  for (int i = 0; i < pag.nRel; i++) {
    const LtItem *it = &pag.rel[i];
    int f = focoDaPagina(PZ_LISTA) && !tea.painel && pag.foco[PAB_SEGUIR] == i + 1;
    GfxRect r = { x, yl + (float)i * passo - *rol, w, th };
    if (f) marcarFoco((float)i * passo, passo - 12.0f);
    if (r.y + passo < yl - 9.0f || r.y > g->tira.y + g->tira.h) continue;
    teaMiniatura(r, it, 0.0f, 14.0f, 230.0f, f ? focoT : 0.0f, NULL);
    if (i == 0) { rel0Rect = rectReal(r); rel0RectEm = agoraQuadro ? agoraQuadro : 1u; }
    txt_desenhar_alpha(txt_linha_corta_cru(TXT_LOG_18B, it->titulo, 243, 242, 239, 255, w), x, r.y + th + 8.0f, 0.95f);
    txt_desenhar_alpha(txt_linha_corta_cru(TXT_ILHA_GENERO, it->canal, 243, 242, 239, 255, w), x, r.y + th + 32.0f, 0.60f);
    if (toqueLivre()) ponteiro_alvo_faixa(x, r.y, w, passo - 8.0f, yl, g->tira.y + g->tira.h, (PonteiroFn)toquePagina, NULL, PZ_LISTA, i + 1);
  }
  gfx_sem_recorte();
#ifdef NV_TOUCH_UI
  if (!tea.painel) toquerol_vincular(&toqLista, (GfxRect){ x - 10.0f, yl, w + 20.0f, pagUtil }, gfx_escala(), 0.0f, fmaxf(0.0f, pagAltura - pagUtil), 1, rol);
#endif
  if (f0) {   // what the switch is, in words
    TxtLinha l = txt_linha_cru(TXT_ILHA_ITEM, i18n("Tocar o próximo sozinho"), 243, 242, 239, 255);
    GfxRect r = { x - 20.0f - l.w - 36.0f, c.y - 9.0f, l.w + 36.0f, 46.0f };
    teaAro(c, c.h * 0.5f, focoT);
    gfx_cor(r, 0.5f, 0.05f, 0.05f, 0.08f, 0.94f);
    txt_desenhar(l, r.x + 18.0f, r.y + (r.h - l.h) * 0.5f);
  }
}
static void teaBotoesPagina(const PagGeo *g, float y0, float yMin) {
  AcaoPos v[AP_N];
  int n = acoesPagina(v);
  for (int i = 0; i < n; i++) {
    GfxRect r = { g->x0 + v[i].x, y0 + v[i].y, v[i].w, g->hAcao };
    float f = focoDaPagina(PZ_ACOES) && pag.acao == i ? focoT : 0.0f;
    int ap = v[i].ap, cheio = ap == AP_PAUSA || (ap == AP_TOCAR && !tocandoNaPagina());
    char rot[96];
    const char *s = v[i].curto && !v[i].disco ? rotuloCurto(ap, rot, sizeof rot) : rotuloAcaoPagina(ap, rot, sizeof rot);
    teaBotao(r, v[i].disco ? NULL : s, iconeAcaoPagina(ap), TXT_G21B, cheio, f, 1.0f);
    if (ap == AP_LUZES && tea.luzes) gfx_anel(r, 0.5f, 3.0f, 1, 1, 1, 0.85f);
    if (v[i].disco && f > 0.5f) {   // a disc in focus says what it is
      TxtLinha l = txt_linha_corta_cru(TXT_G20B, s, 243, 242, 239, 255, g->W - 80.0f);
      GfxRect q = { anim_clamp(r.x + (r.w - l.w) * 0.5f - 16.0f, 12.0f, g->W - l.w - 44.0f), r.y - 50.0f, l.w + 32.0f, 42.0f };
      gfx_cor(q, 0.5f, 0.05f, 0.05f, 0.08f, 0.94f);
      txt_desenhar(l, q.x + 16.0f, q.y + (q.h - l.h) * 0.5f);
    }
    if (pag.zona == PZ_ACOES && pag.acao == i && g->ret) marcarFoco(r.y - (g->yTexto - pag.rolPag), g->hAcao);
    if (toqueLivre()) ponteiro_alvo_faixa(r.x - 4.0f, r.y - 6.0f, r.w + 8.0f, r.h + 12.0f, yMin, g->H, (PonteiroFn)toquePagina, NULL, PZ_ACOES, i);
  }
}
static void teaChips(GfxRect r, float yMin) {   // Up next, Comments, Details: three pills
  const char *s[PAB_N] = { i18n("A seguir"), i18n("Comentários"), i18n("Detalhes") };
  static const TxtEstilo ES[3] = { TXT_ILHA_ITEM, TXT_G20B, TXT_LOG_18B };
  float pad = 26.0f, tot = 0.0f, x = r.x;
  int k = 0;
  for (; k < 3; k++) {
    pad = k == 2 ? 15.0f : 26.0f - 4.0f * (float)k; tot = 2.0f * 12.0f;
    for (int i = 0; i < PAB_N; i++) tot += teaTxW(ES[k], s[i]) + 2.0f * pad;
    if (tot <= r.w) break;
  }
  if (k == 3) k = 2;
  for (int i = 0; i < PAB_N; i++) {
    float w = teaTxW(ES[k], s[i]) * (tot > r.w ? (r.w - 24.0f - 6.0f * pad) / (tot - 24.0f - 6.0f * pad) : 1.0f) + 2.0f * pad;
    GfxRect b = { x, r.y, w, r.h };
    int f = pag.aba == i && focoDaPagina(PZ_ABAS), t = f ? 0x12 : 243;
    TxtLinha l = txt_linha_corta_cru(ES[k], s[i], t, t, t, 255, w - 2.0f * pad + 2.0f);
    if (f) gfx_cor(b, 0.5f, 0.953f, 0.949f, 0.937f, 1.0f); else { teaVidro(b, 0.5f, 1.0f); if (pag.aba == i) gfx_cor(b, 0.5f, 1, 1, 1, 0.24f); }
    txt_desenhar_alpha(l, b.x + (w - l.w) * 0.5f, b.y + (b.h - l.h) * 0.5f, pag.aba == i ? 1.0f : 0.85f);
    if (toqueLivre()) ponteiro_alvo_faixa(b.x - 5.0f, b.y - 5.0f, b.w + 10.0f, b.h + 10.0f, yMin, 99999.0f, NULL, (PonteiroFn)toquePagina, PZ_ABAS, i);
    x += w + 12.0f;
  }
}
static void teaColunaPe(const PagGeo *g) {   // upright: everything scrolls under the picture and the strip
  const LtItem *it = &pag.it;
  float topo = g->tira.y + g->tira.h + 6.0f, yIni = g->yTexto - pag.rolPag, y = yIni, x = g->x0, w = g->colW, hC = fminf(ALVO_MIN / g->e, 66.0f), yb;
  AcaoPos v[AP_N];
  char meta[200];
  int n = acoesPagina(v), canal = n && v[0].ap == AP_INSCREVER;
  static const TxtEstilo ES[2] = { TXT_LOG_T34, TXT_LOG_T31 };
  pagUtil = g->H - g->yTexto - 16.0f;
  gfx_recorte(0.0f, topo, g->W, g->H - topo);
  y += teaTitulo(it->titulo, ES, 2, x, y, w, 1.0f) + 12.0f;
  yb = y;
  if (canal) {
    float d = 60.0f, tx = x + d + 16.0f, tw = w - v[0].w - (tx - x) - 14.0f, yc = y + g->hAcao * 0.5f;
    TxtLinha a = txt_linha_corta_cru(TXT_ILHA_ITEM, it->canal, 243, 242, 239, 255, tw), b;
    metaQueCabe(TXT_G18R, it, 0, tw, meta, sizeof meta);
    b = txt_linha_corta_cru(TXT_G18R, meta, 243, 242, 239, 255, tw);
    discoFoto((GfxRect){ x, yc - d * 0.5f, d, d }, it->avatar, it->canal, 1.0f);
    txt_desenhar(a, tx, meta[0] ? yc - a.h + 1.0f : yc - a.h * 0.5f);
    if (meta[0]) txt_desenhar_alpha(b, tx, yc + 4.0f, 0.62f);
    if (toqueLivre()) ponteiro_alvo_faixa(x, y, w - v[0].w - 14.0f, g->hAcao, topo, g->H, NULL, toqueCanalPagina, 0, 0);
  } else {
    metaQueCabe(TXT_HERO_META_G, it, 1, w, meta, sizeof meta);
    if (meta[0]) { txt_desenhar_alpha(txt_linha_corta_cru(TXT_HERO_META_G, meta, 243, 242, 239, 255, w), x, y, 0.64f); yb += 44.0f; }
  }
  teaBotoesPagina(g, yb, topo);
  y = yb + (n ? v[n - 1].y : 0.0f) + g->hAcao + 26.0f;
  pagAbasY = y - yIni;
  if (pag.zona == PZ_ABAS) marcarFoco(y - yIni, hC);
  teaChips((GfxRect){ x, y, w, hC }, topo);
  y += hC + 14.0f;
  y = conteudoAba(16.0f, y, g->W - 32.0f, topo, g->H, yIni);
  gfx_sem_recorte();
  pagAltura = fmaxf(y - yIni + 28.0f, pagAbasY + pagUtil);
#ifdef NV_TOUCH_UI
  toquerol_vincular(&toqPag, (GfxRect){ 0.0f, topo, g->W, g->H - topo }, gfx_escala(), 0.0f, fmaxf(0.0f, pagAltura - pagUtil), 1, &pag.rolPag);
#endif
}
static void teaTopoPag(int a, int b) {   // 0 = back, 1 = search
  (void)b;
  if (!pag.aberta || !toqueLivre()) return;
  if (tea.painel) { teaFecharPainel(); if (!a) return; }
  toqueTopoPagina(a, 0);
}
static void teaEscuro(const PagGeo *g) {   // the lights are off: all but the picture
  GfxRect b = g->box;
  float a = tea.luz;
  if (a <= 0.01f) return;
  gfx_cor((GfxRect){ 0, 0, g->W, b.y }, 0.0f, 0, 0, 0, a);
  gfx_cor((GfxRect){ 0, b.y + b.h, g->W, g->H - b.y - b.h }, 0.0f, 0, 0, 0, a);
  gfx_cor((GfxRect){ 0, b.y, b.x, b.h }, 0.0f, 0, 0, 0, a);
  gfx_cor((GfxRect){ b.x + b.w, b.y, g->W - b.x - b.w, b.h }, 0.0f, 0, 0, 0, a);
}
static void teaPagina(const PagGeo *g) {   // in the scale of the page
  teaLuzPagina(g);
  if (g->ret) teaColunaPe(g);
  else {
    if (g->col) { teaColunaComent(g); teaColunaSeg(g); }
    teaBotoesPagina(g, g->yTexto, 0.0f);
    if (g->mv && g->col) {
      GfxRect v = { g->xCom, 14.0f, g->hTopo, g->hTopo }, b = { g->xCom + g->hTopo + 14.0f, 14.0f, g->hTopo, g->hTopo };
      teaBotao(v, NULL, "aj_chevron-left", TXT_G21B, 0, 0.0f, 1.0f);
      teaBotao(b, NULL, "aj_search", TXT_G21B, 0, 0.0f, 1.0f);
      if (toqueLivre()) { alvoToque(v, NULL, teaTopoPag, 0, 0); alvoToque(b, NULL, teaTopoPag, 1, 0); }
    }
  }
  teaTira(g);
  if (g->mv && !g->ret && !g->col) desenharTopoPagina();
#ifdef NV_TOUCH_UI
  if (toqueLivre()) ponteiro_rolagem(toqueRolar);
#endif
  teaEscuro(g);
  desenharCaixa(g);
  if (!g->ret && tea.painel) {
    if (toqueLivre()) ponteiro_alvo(0, 0, g->painel.x, g->H, NULL, teaToquePag, PZ_VIDEO, 0);   // outside: closes it
    if (toqueLivre()) ponteiro_alvo(g->painel.x, g->painel.y, g->painel.w, g->painel.h, NULL, NULL, 0, 0);
    desenharPainel(g);
  }
}

// --- the common pieces ------------------------------------------------------------------------
static void teaDesenhar(void) {   // what is behind and what this look owns whole
  if (teaInicio()) teaHome();
  else if (teaSala()) teaSalaPosters();
  else teaFundoAbas();
}
static void teaDesenharTopo(void) {
  if (teaPe()) { teaCabecalho(teaInicio() ? anim_clamp(rolY / 60.0f, 0.0f, 1.0f) : teaSala() ? 0.0f : 1.0f); teaBarraDesenhar(); }
}
