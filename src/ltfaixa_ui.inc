// THE DOWN ROW AND THE V3 CONTROLS OF LEGACYTUBE (included by legacytubeui.c; mockup "LegacyTube V3 player",
// approved on 30/12/2026).
//
// THE ROW: Down on a full-screen video slides the suggested videos in at the bottom, and the video stays
// full screen. Left alone, the row goes away. Down again gives it the focus: Left and Right move, OK plays,
// Up goes to the tabs (Up next, Comments, and On this channel in V3 or the video page in V1 and V2). The
// comments open beside the video. The same row serves the full-screen player (player.c sends the keys and
// app.c draws it over the player) and the V3 channel (drawn here).
//
// THE CONTROLS OF V3 ("Player controls" in its menu): over the same full-screen video, never the player of
// V1. Back only hides them. On an upright phone they are a page: the picture on top, the lists below it.
#define FX_SOME_MS  6500u     // the row nobody uses goes away
#define FX_PARA_MS  45000u    // and the one with the focus, much later
#define FX_BRANCO   243, 242, 239
enum { FX_FORA, FX_VISTA, FX_FILEIRA, FX_ABAS, FX_COMENT };
enum { FT_SEGUIR, FT_COMENT, FT_CANAL, FT_PAGINA, FT_N };
static struct {
  int est, aba, foco, dedo;
  int fcom;                   // the comment in focus
  float extra, comY, comH, comUtil, comAlt, rolC;   // inside a tall comment; measures of the last drawing
  float entra, grande, painel, rolX, dt;
  Uint32 ate, lido;
  char id[24];                // the video the lists are of
  int n, est2, idx[CAN_ITENS];   // est2: LT_CARREGANDO, LT_PRONTO, LT_ERRO; idx: place in the channel's list
  LtItem v[CAN_ITENS];
} fx;
enum { CB_ANT, CB_PAUSA, CB_PROX, CB_LEG, CB_QUAL, CB_VEL, CB_GOSTO, CB_MAIS, CB_N };
static struct {
  int on, barra, bt;          // barra: the focus is on the time bar
  Uint32 ate;
  float a;
  double alvo;                // where Left/Right on the bar are taking the video (-1 = nowhere)
  Uint32 alvoEm;
  int mandou, passos;
} ct = { .alvo = -1.0 };
#ifdef NV_TOUCH_UI
static ToqueRolagem toqFxH, toqFxV;
static float fxArrasto;
static int fxPuxa;
static void fxSoltar(void) { toquerol_limpar(&toqFxH); toquerol_limpar(&toqFxV); }
#else
static void fxSoltar(void) { }
#endif

static int faixaV3(void) { return canNaTela() && !player_aberto(); }
static const char *faixaVideo(void) { return fx.est || (ct.on && canNaTela()) ? fx.id : NULL; }
static int faixaAbas(int *v) {
  int n = 0;
  v[n++] = FT_SEGUIR; v[n++] = FT_COMENT; v[n++] = faixaV3() ? FT_CANAL : FT_PAGINA;
  return n;
}
static void faixaTempo(void) {
  Uint32 a = SDL_GetTicks();
  fx.ate = (a + (fx.est == FX_VISTA ? FX_SOME_MS : FX_PARA_MS)) | 1u;
}
static void faixaFechar(void) { fx.est = FX_FORA; }
static void ctlSair(void) { ct.on = 0; ct.alvo = -1.0; }
static void ctlTempo(void) { Uint32 a = SDL_GetTicks(); ct.ate = (a + CAN_OV_MS) | 1u; }
static void ctlEntrar(void) {
  ct.on = 1; ct.barra = 0; ct.bt = CB_PAUSA; ct.alvo = -1.0;
  can.ovAte = 0; fx.aba = FT_SEGUIR; fx.lido = 0; fx.dedo = movel(); fx.rolC = 0.0f;
  fxSoltar();
  ctlTempo();
}
static int ctlEmPeOn(void) { return ct.on && canNaTela() && canVista == 1 && retrato(); }

static int faixaSegura(void) { return ct.on || fx.est; }
static int ctlNaTela(void) { return ct.on || fx.est || ct.a > 0.01f || fx.entra > 0.01f; }

// --- the lists -----------------------------------------------------------------------------------
static void faixaLer(Uint32 agora) {
  const LtItem *a = legacytube_item_atual();
  if (a->id[0] && strcmp(a->id, fx.id)) {
    snprintf(fx.id, sizeof fx.id, "%s", a->id);
    fx.foco = fx.fcom = 0; fx.extra = fx.rolC = fx.rolX = 0.0f; fx.lido = 0;
    memset(comAberto, 0, sizeof comAberto);
    fxSoltar();
    legacytube_relacionados_garantir(fx.id);
  }
  if (!fx.id[0]) return;
  ltcom_video(fx.id);
  if (fx.lido && idadeMs(agora, fx.lido) < 400u) return;
  fx.lido = agora ? agora : 1u;
  if (fx.aba == FT_CANAL && faixaV3()) {
    CanLista *l = canLista(can.sel, agora);
    int i0 = -1, n = 0;
    fx.est2 = l ? l->est : LT_ERRO;
    if (l && l->est == LT_PRONTO) {
      if (can.idx >= 0 && can.idx < l->n && !strcmp(l->v[can.idx].id, fx.id)) i0 = can.idx;
      for (int k = 1; k <= l->n && n < CAN_ITENS; k++) {
        int i = (i0 + k + l->n) % l->n;
        if (!strcmp(l->v[i].id, fx.id)) continue;
        fx.v[n] = l->v[i]; fx.idx[n++] = i;
      }
    }
    fx.n = n;
  } else {
    fx.n = legacytubeui_a_seguir(fx.v, CAN_ITENS);
    fx.est2 = fx.n ? LT_PRONTO : legacytube_estado_slot(LT_SLOT_RELAC);
  }
  if (fx.foco >= fx.n) fx.foco = fx.n > 0 ? fx.n - 1 : 0;
}
static void faixaAba(int a) {
  if (fx.aba == a) return;
  fx.aba = a; fx.foco = 0; fx.rolX = 0.0f; fx.lido = 0;
  if (ctlEmPeOn()) fx.rolC = 0.0f;
  fxSoltar();
  faixaLer(SDL_GetTicks());
}
int legacytubeui_faixa_abrir(void) {
  if (!legacytube_tocando() || (!player_aberto() && !canNaTela())) return 0;
  if (fx.est) return 1;
  fx.est = movel() ? FX_FILEIRA : FX_VISTA;
  fx.dedo = movel(); fx.aba = FT_SEGUIR; fx.foco = 0; fx.rolX = 0.0f; fx.lido = 0;
  fx.fcom = 0; fx.extra = fx.rolC = 0.0f;
  fxSoltar();
  faixaLer(SDL_GetTicks());
  faixaTempo();
  printf("[legacytube] down row: open (%s)\n", faixaV3() ? "V3" : "player"); fflush(stdout);
  return 1;
}
int legacytubeui_faixa_aberta(void) { return fx.est != FX_FORA; }
void legacytubeui_faixa_fechar(void) { faixaFechar(); fx.entra = fx.grande = fx.painel = 0.0f; }

// A video of the row: in the V3 channel it is the one on the screen from now on; in the full-screen player,
// the same path as "Up next" of its menu, still full screen.
static void canPorVideo(const LtItem *it, int idx) {
  Uint32 a = SDL_GetTicks();
  can.it = *it; can.idx = idx; can.ini = (long long)time(NULL); can.doInicio = 1;
  can.quer = 1; can.querEm = a; can.espera = can.falhas = 0; can.pediuEm = 0;
  can.trocaEm = a ? a : 1u;
  canMostrar();
}
static void faixaTocar(int i) {
  LtItem c;
  if (i < 0 || i >= fx.n) return;
  c = fx.v[i];
  if (faixaV3()) { faixaFechar(); canPorVideo(&c, fx.aba == FT_CANAL ? fx.idx[i] : -1); return; }
  if (legacytubeui_tocar_item(&c)) faixaFechar();
}
static int faixaNComent(LtcEstado *e) { ltcom_estado(e); return e->n + (e->mais || e->estado == LTCOM_ERRO); }
static void faixaComentario(int i) {
  LtcEstado e;
  ltcom_estado(&e);
  if (i >= e.n) { ltcom_mais(); return; }
  if (i < 0 || i >= LTCOM_MAX) return;
  comAberto[i] = !comAberto[i];
  if (ltcom_item(i)->rid[0] && ltcom_respostas_aberta(i) != comAberto[i]) ltcom_respostas_alternar(i);
}
static void faixaAbaOk(int a) {
  if (a == FT_PAGINA) { faixaFechar(); player_pedir_pagina(); return; }
  faixaAba(a);
  if (a == FT_COMENT && !ctlEmPeOn()) { fx.est = FX_COMENT; fx.fcom = 0; fx.extra = fx.rolC = 0.0f; fxSoltar(); }
}

// --- the video, wherever it plays ----------------------------------------------------------------
static int fxTocando(void) { return player_aberto() ? !player_pausado() : noAr(&can.it) && player_mini_pagina_ativo() && player_tocando_agora(); }
static const LtItem *fxItem(void) { return player_aberto() ? legacytube_item_atual() : &can.it; }
static double fxDur(void) {
  double d;
  if (!player_aberto()) return (double)canDurAtual();
  d = video_pronto() ? video_duracao() : 0.0;
  return d > 1.0 ? d : (double)legacytube_item_atual()->duracao;
}
static int fxPodeBuscar(void) { return legacytube_tocando() && (player_aberto() || (noAr(&can.it) && !can.quer)) && video_pronto() && !fxItem()->vivo && fxDur() > 1.0; }
static double fxPos(void) {
  double p, d = fxDur();
  if (ct.alvo >= 0.0) p = ct.alvo;
  else if (!player_aberto() && (!noAr(&can.it) || can.quer)) p = 0.0;
  else p = video_pronto() ? video_pos() : 0.0;
  return p < 0.0 ? 0.0 : d > 0.0 && p > d ? d : p;
}
static void fxBuscar(double t, int ja) {
  double d = fxDur();
  if (!fxPodeBuscar()) return;
  if (t > d - 2.0) t = d - 2.0;
  if (t < 0.0) t = 0.0;
  ct.alvo = t; ct.alvoEm = SDL_GetTicks(); ct.mandou = 0;
  if (ja) { ct.mandou = 1; video_buscar(t); }
}
// One search when the presses stop; the bar stays where it was sent until the video is there.
static void fxBuscaPasso(Uint32 agora) {
  if (ct.alvo < 0.0) return;
  if (!fxPodeBuscar()) { if (idadeMs(agora, ct.alvoEm) > 1500u) ct.alvo = -1.0; return; }
  if (!ct.mandou) {
    if (idadeMs(agora, ct.alvoEm) < 380u) return;
    ct.mandou = 1; ct.passos = 0; ct.alvoEm = agora;
    video_buscar(ct.alvo);
  } else if (fabs(video_pos() - ct.alvo) < 3.0 || idadeMs(agora, ct.alvoEm) > 2500u) ct.alvo = -1.0;
}
static void fxGostar(void) {
  const LtItem *it = fxItem();
  if (!it->id[0]) return;
  if (ytconta_ligada()) { ytconta_gostar(it, !ytconta_gostei(it->id)); return; }
  // Without the YouTube account there is nobody to like as: the button is Watch later.
  { LtItem c = *it;
    ltbib_depois_alternar(legacytube_bib(), modo, &c, (long long)time(NULL));
    legacytube_bib_gravar(); proximaCopia = 0; }
}
static void ctlAcao(int b) {
  switch (b) {
    case CB_ANT: if (player_aberto()) fxBuscar(0.0, 1); else canAnterior(); break;
    case CB_PAUSA: if (player_aberto()) player_alternar_pausa(); else canPausar(); break;
    case CB_PROX: if (!player_aberto()) canProximo(0); else if (fx.aba != FT_CANAL && fx.n > 0) faixaTocar(0); break;
    case CB_LEG: ltmenu_abrir_em(LTM_AB_LEGENDAS); break;
    case CB_QUAL: ltmenu_abrir_em(LTM_AB_QUALIDADE); break;
    case CB_VEL: ltmenu_abrir_em(LTM_AB_VELOCIDADE); break;
    case CB_GOSTO: fxGostar(); break;
    default: canMenu(); break;
  }
  ctlTempo();
}

// --- keys ----------------------------------------------------------------------------------------
static int fxVolta(SDL_Keycode k) { return k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE; }
static int faixaTecla(const SDL_Event *e) {   // 1 = the key was of the row
  SDL_Keycode k;
  int ok, rep, v[FT_N], n = faixaAbas(v), i = 0;
  if (!fx.est || ltmenu_aberto() || e->type != SDL_KEYDOWN) return 0;
  k = e->key.keysym.sym; rep = e->key.repeat != 0;
  ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  if (!ok && !fxVolta(k) && k != SDLK_UP && k != SDLK_DOWN && k != SDLK_LEFT && k != SDLK_RIGHT) {
    // The Menu key opens what it always opens; Play, Pause and the volume are nobody's here.
    if (!e->key.repeat && (k == SDLK_MENU || k == SDLK_APPLICATION || k == SDLK_F10)) faixaFechar();
    return 0;
  }
  if (rep && (ok || fxVolta(k))) return 1;
  fx.dedo = 0;
  fxSoltar();
  while (i < n && v[i] != fx.aba) i++;
  if (fxVolta(k)) {   // one step at a time: the comments, then the row
    if (fx.est == FX_COMENT) { fx.est = FX_ABAS; faixaTempo(); } else faixaFechar();
    return 1;
  }
  switch (fx.est) {
    case FX_VISTA:
      if (k == SDLK_DOWN) { if (rep) return 1; fx.est = fx.n > 0 ? FX_FILEIRA : FX_ABAS; break; }
      faixaFechar();
      if (k == SDLK_UP) return 1;
      if (faixaV3()) { ctlEntrar(); return 1; }
      return 0;   // Left, Right and OK do in the player what they always do
    case FX_FILEIRA:
      if (k == SDLK_LEFT) { if (fx.foco > 0) fx.foco--; }
      else if (k == SDLK_RIGHT) { if (fx.foco < fx.n - 1) fx.foco++; }
      else if (k == SDLK_UP) fx.est = FX_ABAS;
      else if (ok) { faixaTocar(fx.foco); return 1; }
      break;
    case FX_ABAS:
      if (k == SDLK_LEFT) { if (i > 0) faixaAba(v[i - 1]); }
      else if (k == SDLK_RIGHT) { if (i < n - 1) faixaAba(v[i + 1]); }
      else if (k == SDLK_UP) { if (!rep) faixaFechar(); return 1; }
      else if (fx.aba == FT_COMENT || fx.aba == FT_PAGINA) { if (ok || (!rep && fx.aba == FT_COMENT)) faixaAbaOk(fx.aba); }
      else if (fx.n > 0 && !rep) fx.est = FX_FILEIRA;
      break;
    default: {
      LtcEstado c;
      int nc = faixaNComent(&c);
      float resto = fx.comH - fx.comUtil;
      if (k == SDLK_DOWN) {
        if (resto > 0.0f && fx.extra < resto - 1.0f) fx.extra = fminf(resto, fx.extra + fx.comUtil * 0.7f);
        else if (fx.fcom < nc - 1) { fx.fcom++; fx.extra = 0.0f; fx.comH = 0.0f; }
        if (fx.fcom >= c.n - 4 && c.mais && !c.carregando && c.estado == LTCOM_PRONTO) ltcom_mais();
      } else if (k == SDLK_UP) {
        if (fx.extra > 1.0f) fx.extra = fmaxf(0.0f, fx.extra - fx.comUtil * 0.7f);
        else if (fx.fcom > 0) { fx.fcom--; fx.extra = 0.0f; fx.comH = 0.0f; }
      } else if (k == SDLK_LEFT) { if (!rep) fx.est = FX_ABAS; }
      else if (ok) faixaComentario(fx.fcom);
      break; }
  }
  faixaTempo();
  return 1;
}
int legacytubeui_faixa_evento(const SDL_Event *e) { return player_aberto() ? faixaTecla(e) : 0; }

static int ctlTecla(const SDL_Event *e) {   // 1 = the key was of the V3 controls
  SDL_Keycode k;
  int ok, rep;
  if (!ct.on || !canNaTela() || canVista != 1 || e->type != SDL_KEYDOWN) return 0;
  k = e->key.keysym.sym; rep = e->key.repeat != 0;
  ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  if (rep && (ok || fxVolta(k))) return 1;
  if (fxVolta(k)) { ctlSair(); return 1; }
  if (k == SDLK_MENU || k == SDLK_APPLICATION || k == SDLK_F10) { if (!e->key.repeat) canMenu(); return 1; }
  ctlTempo();
  if (ctlEmPeOn()) return 1;   // the page of the upright phone is for the finger
  fx.dedo = 0;
  if (ct.barra) {
    double p = ct.alvo >= 0.0 ? ct.alvo : fxPos();
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      double d = ++ct.passos > 24 ? 60.0 : ct.passos > 8 ? 30.0 : 10.0;
      fxBuscar(p + (k == SDLK_LEFT ? -d : d), 0);
    } else if (k == SDLK_DOWN) ct.barra = 0;
    else if (k == SDLK_UP) { if (!rep) ctlSair(); }
    else if (ok) { if (ct.alvo >= 0.0 && !ct.mandou) fxBuscar(ct.alvo, 1); else ctlAcao(CB_PAUSA); }
    return 1;
  }
  switch (k) {
    case SDLK_LEFT: if (ct.bt > 0) ct.bt--; break;
    case SDLK_RIGHT: if (ct.bt < CB_N - 1) ct.bt++; break;
    case SDLK_UP:
      if (rep) break;
      if (fxPodeBuscar()) { ct.barra = 1; ct.passos = 0; } else ctlSair();
      break;
    case SDLK_DOWN: if (!rep) legacytubeui_faixa_abrir(); break;
    default: if (ok) ctlAcao(ct.bt); break;
  }
  return 1;
}

// --- each frame ----------------------------------------------------------------------------------
static void ctlPasso(float dt, Uint32 agora) {
  if (canVista != 1 || coberta || player_aberto()) { ctlSair(); }
  if (ct.on) {
    can.ovAte = 0;
    if (fx.est) ctlSair();   // the row takes the place of the controls
    else if (!noAr(&can.it) || !player_tocando_agora() || ltmenu_aberto() || menuAberto || ct.alvo >= 0.0 || retrato()) ctlTempo();
    else if ((Sint32)(agora - ct.ate) >= 0) ctlSair();
  }
  fxBuscaPasso(agora);
  ct.a = aproxima(ct.a, ct.on ? 1.0f : 0.0f, dt * 0.8f);
  if (ct.a > 0.995f) ct.a = 1.0f;
  if (ct.a < 0.005f) ct.a = 0.0f;
}
static void faixaPasso(float dt, Uint32 agora) {
  fx.dt = dt;
  if (fx.est && (!legacytube_tocando() || (!player_aberto() && (!canNaTela() || canVista != 1 || coberta)))) faixaFechar();
  if (fx.est) {
    if (player_aberto()) { pausao_activity(); fxBuscaPasso(agora); }
    if (menuAberto || ltmenu_aberto()) faixaTempo();
    faixaLer(agora);
    if (!fx.dedo && fx.est != FX_COMENT && (Sint32)(agora - fx.ate) >= 0) faixaFechar();
  }
  fx.entra = aproxima(fx.entra, fx.est ? 1.0f : 0.0f, dt * 0.75f);
  if (fx.est) fx.grande = aproxima(fx.grande, fx.est > FX_VISTA ? 1.0f : 0.0f, dt * 0.85f);
  fx.painel = aproxima(fx.painel, fx.est == FX_COMENT ? 1.0f : 0.0f, dt * 0.75f);
  if (fx.entra < 0.005f && !fx.est) fx.entra = fx.grande = fx.painel = 0.0f;
  if (fx.entra > 0.995f) fx.entra = 1.0f;
  if (fx.painel < 0.005f) fx.painel = 0.0f;
}

// --- touch ---------------------------------------------------------------------------------------
enum { FQ_FECHA, FQ_ABA, FQ_CARTAO, FQ_COMENT, FQ_BARRA, FQ_BOTAO, FQ_VOLTAR, FQ_ABRIR, FQ_NADA };
static float fxBarX, fxBarW, fxBarE = 1.0f;
static void toqueFx(int q, int i) {
  if (!toqueLivre() || contaModal || (!fx.est && !ct.on)) return;
  fx.dedo = 1;
  if (fx.est) faixaTempo();
  ctlTempo();
  switch (q) {
    case FQ_FECHA:
      if (fx.est == FX_COMENT) fx.est = FX_ABAS;
      else if (fx.est) faixaFechar();
      else ctlSair();
      break;
    case FQ_ABA: faixaAbaOk(i); break;
    case FQ_CARTAO: faixaTocar(i); break;
    case FQ_COMENT: faixaComentario(i); break;
    case FQ_BARRA: if (fxBarW > 1.0f) fxBuscar((double)anim_clamp((ponteiro_x() / fxBarE - fxBarX) / fxBarW, 0.0f, 1.0f) * fxDur(), 0); break;
    case FQ_BOTAO: ctlAcao(i); break;
    case FQ_VOLTAR: if (fx.est) faixaFechar(); else ctlSair(); break;
    case FQ_ABRIR: legacytubeui_faixa_abrir(); break;
    default: break;
  }
}
#ifdef NV_TOUCH_UI
// Up opens the row and down closes it (in place of the Down key); on a list, the finger scrolls it.
static int fxRolar(const PonteiroRolagem *e) {
  if (e->fase == PONT_ROL_INICIO) {
    fxPuxa = 0; fxArrasto = 0.0f;
    if (toquerol_evento(&toqFxV, e) || toquerol_evento(&toqFxH, e)) { if (fx.est) faixaTempo(); return 1; }
    if (!e->eixoY || ctlEmPeOn()) return 0;
    fxPuxa = 1;
    return 1;
  }
  if (!fxPuxa) return toqFxV.livre && toqFxV.eixoY == e->eixoY ? toquerol_evento(&toqFxV, e) : toquerol_evento(&toqFxH, e);
  if (e->fase == PONT_ROL_MOVER) fxArrasto += e->delta;
  else if (e->fase == PONT_ROL_SOLTAR || e->fase == PONT_ROL_FIM) {
    float mn = 0.06f * NV_TELA_H;
    if (fxArrasto < -mn) legacytubeui_faixa_abrir();
    else if (fxArrasto > mn) toqueFx(FQ_FECHA, 0);
    fxArrasto = 0.0f;
  } else if (e->fase == PONT_ROL_INERCIA) return 0;
  else fxArrasto = 0.0f;
  return 1;
}
#endif

// --- drawing -------------------------------------------------------------------------------------
static void fxTxtD(TxtEstilo e, const char *s, float xd, float yc, float w, float a) {   // right-aligned
  TxtLinha l = txt_linha_corta_cru(e, s, CAN_BRANCO, w);
  txt_desenhar_alpha(l, xd - (float)l.w, yc - (float)l.h * 0.5f, a);
}
static void fxRelogio(float xd, float a) {
  char h[24];
  if (!ajustes_relogio_ligado() || plrilha_relogio_no_ar()) return;
  canHora((long long)time(NULL), h, sizeof h);
  fxTxtD(TXT_PAPEL_T34B, h, xd, 71.0f, 300.0f, a);
}
// The channel on the screen: "03 Slow travel".
static void fxPilulaCanal(float x, float y, float h, float wMax, float a) {
  char num[8];
  TxtLinha n, l;
  snprintf(num, sizeof num, "%02d", can.sel + 1);
  n = txt_linha_cru(TXT_PAPEL_T34B, num, CAN_BRANCO);
  l = txt_linha_corta_cru(TXT_G23B, canNome(can.sel), CAN_BRANCO, wMax - (float)n.w - 68.0f);
  canVidro((GfxRect){ x, y, (float)(n.w + l.w) + 68.0f, h }, h * 0.5f, a);
  txt_desenhar_alpha(n, x + 26.0f, y + (h - n.h) * 0.5f, a);
  txt_desenhar_alpha(l, x + 42.0f + n.w, y + (h - l.h) * 0.5f, a);
}
// A pill or a disc: glass; `cheio` = white with dark text (the one that holds); `foco` = white ring.
static float fxBotao(float x, float y, float h, const char *ic, const char *rot, int cheio, int foco, float wMax, float a) {
  float g = h * 0.40f, w = h, ar = 1.0f, ag = 1.0f, ab = 1.0f;
  TxtLinha l = { 0 };
  GfxRect r;
  int ti = cheio ? 0x12 : 243, tj = cheio ? 0x13 : 242, tk = cheio ? 0x16 : 239;
  if (rot && rot[0]) {
    l = txt_linha_corta_cru(TXT_G23B, rot, ti, tj, tk, 255, wMax - (ic ? g + 12.0f : 0.0f) - h * 0.80f);
    w = (float)l.w + (ic ? g + 12.0f : 0.0f) + h * 0.80f;
  }
  r = (GfxRect){ x, y, w, h };
  if (cheio == 2) { ajustes_acento(&ar, &ag, &ab); gfx_cor(r, 0.5f, 0.55f * ar + 0.45f, 0.55f * ag + 0.45f, 0.55f * ab + 0.45f, a); }
  else if (cheio) gfx_cor(r, 0.5f, 0.984f, 0.972f, 0.960f, a);
  else canVidro(r, h * 0.5f, a);
  if (foco) gfx_anel_fora(r, 0.5f, 3.0f, 4.0f, 1, 1, 1, 0.98f * a);
  if (rot && rot[0]) {
    if (ic) gfx_icone((GfxRect){ x + h * 0.40f, y + (h - g) * 0.5f, g, g }, ic, ti / 255.0f, tj / 255.0f, tk / 255.0f, a);
    txt_desenhar_alpha(l, x + h * 0.40f + (ic ? g + 12.0f : 0.0f), y + (h - l.h) * 0.5f, a);
  } else if (ic) gfx_icone((GfxRect){ x + (h - g) * 0.5f, y + (h - g) * 0.5f, g, g }, ic, ti / 255.0f, tj / 255.0f, tk / 255.0f, a);
  return w;
}
static float fxBotaoW(float h, const char *ic, const char *rot, float wMax) {
  float g = h * 0.40f, x = (ic ? g + 12.0f : 0.0f) + h * 0.80f;
  return !rot || !rot[0] ? h : fminf(wMax, (float)txt_largura_cru(TXT_G23B, rot) + x);
}
// The time bar, with the light colour of the video, the chapters and the marked parts.
static void fxBarra(float x, float yc, float w, int foco, float a) {
  float ar, ag, ab, h = foco ? 12.0f : 8.0f, d = foco ? 32.0f : 24.0f, f, tk[64], ti[LT_MAX_TRECHOS], tf[LT_MAX_TRECHOS];
  double dur = fxDur();
  MkvCap c[64];
  LtTrecho tr[LT_MAX_TRECHOS];
  int n, k = 0;
  if (w < 40.0f) return;
  f = dur > 1.0 ? (float)(fxPos() / dur) : 0.0f;
  ajustes_acento(&ar, &ag, &ab);
  gfx_cor((GfxRect){ x, yc - h * 0.5f, w, h }, 0.5f, 1, 1, 1, 0.34f * a);
  if (w * f > 1.0f) gfx_cor((GfxRect){ x, yc - h * 0.5f, fmaxf(h, w * f), h }, 0.5f, 0.55f * ar + 0.45f, 0.55f * ag + 0.45f, 0.55f * ab + 0.45f, a);
  if (dur > 1.0) {
    n = legacytube_trechos_fracoes(tr, legacytube_trechos_de(fxItem()->id, tr, LT_MAX_TRECHOS), dur, ti, tf, LT_MAX_TRECHOS);
    if (n > 0) plrui_barra_trechos(x, yc - 3.0f, w, foco, ti, tf, n, a);
    n = ltmenu_capitulos(c, 64);
    for (int i = 0; i < n; i++) if (c[i].inicio > 1.0 && c[i].inicio < dur) tk[k++] = (float)(c[i].inicio / dur);
    for (int i = 0; i < k; i++) gfx_cor((GfxRect){ x + w * tk[i] - 2.0f, yc - h * 0.5f, 4.0f, h }, 0.0f, 0.07f, 0.07f, 0.09f, 0.85f * a);
  }
  gfx_cor((GfxRect){ x + w * f - d * 0.5f, yc - d * 0.5f, d, d }, 0.5f, 1, 1, 1, a);
  if (toqueLivre() && fxPodeBuscar()) {
    fxBarX = x; fxBarW = w; fxBarE = gfx_escala();
    ponteiro_alvo(x - 10.0f, yc - 28.0f, w + 20.0f, 56.0f, NULL, toqueFx, FQ_BARRA, 0);
    ponteiro_alvo_arrastavel();
  }
}
static void fxBarraTempos(float x0, float xd, float yc, int foco, float a) {
  char t1[24], t2[24];
  float w;
  if (fxItem()->vivo) { selo(xd, yc + 18.0f, i18n("AO VIVO"), 0.80f, 0.10f, 0.12f, 0.95f); return; }
  tempoTxt(fxPos(), t1, sizeof t1); tempoTxt(fxDur(), t2, sizeof t2);
  w = (float)txt_largura_cru(TXT_G23B, t2);   // the bar does not move as the time grows
  { TxtLinha l = txt_linha_cru(TXT_G23B, t1, CAN_BRANCO);
    float e = fmaxf(w, (float)l.w);
    txt_desenhar_alpha(l, x0, yc - l.h * 0.5f, a);
    fxTxtD(TXT_G23B, t2, xd, yc, 200.0f, 0.85f * a);
    fxBarra(x0 + e + 24.0f, yc, xd - x0 - 2.0f * e - 48.0f, foco, a); }
}
// "Quiet Maps · Chapter 2 of 4: The ridge"
static void fxMeta(char *d, size_t n) {
  const LtItem *it = fxItem();
  MkvCap c[64];
  int nc = ltmenu_capitulos(c, 64), i = -1;
  char cap[200];
  double p = fxPos();
  for (int k = 0; k < nc; k++) if (c[k].inicio <= p + 0.5) i = k;
  snprintf(d, n, "%s", it->canal);
  if (i < 0) return;
  snprintf(cap, sizeof cap, i18n("Capítulo %d de %d"), i + 1, nc);
  snprintf(d, n, "%s%s%s%s%s", it->canal, it->canal[0] ? " \xc2\xb7 " : "", cap, c[i].nome[0] ? ": " : "", c[i].nome);
}
static const char *fxLegenda(void) {
  int i = video_legenda_atual();
  const VideoFaixa *f = i >= 0 && i < video_n_legenda() ? video_legenda(i) : NULL;
  if (!f) return i18n("Legendas");
  return f->rotulo[0] ? f->rotulo : f->idioma[0] ? f->idioma : i18n("Legendas");
}
static const char *fxRotulo(int b, char *d, size_t n) {
  const LtpInfo *in = legacytube_info();
  int k;
  d[0] = 0;
  switch (b) {
    case CB_LEG: return fxLegenda();
    case CB_QUAL:
      k = ltp_qual_atual(in);
      if (k < 0) return i18n("Qualidade");
      ltp_qual_rotulo(&in->q[k], d, n);
      return d;
    case CB_VEL: vel_rotulo(d, n, video_velocidade_atual()); return d;
    default: return "";
  }
}
static const char *fxIcone(int b) {
  switch (b) {
    case CB_ANT: return "aj_skip-back";
    case CB_PAUSA: return fxTocando() ? "aj_pause" : "aj_play";
    case CB_PROX: return "aj_skip-forward";
    case CB_LEG: return "aj_captions";
    case CB_QUAL: return "aj_sliders-horizontal";
    case CB_VEL: return "aj_gauge";
    case CB_GOSTO: return ytconta_ligada() ? "aj_thumbs-up" : ltbib_depois_tem(legacytube_bib(), fxItem()->id) ? "aj_check" : "aj_clock";
    default: return "aj_ellipsis";
  }
}
static int fxAceso(int b) { return b == CB_GOSTO && (ytconta_ligada() ? ytconta_gostei(fxItem()->id) : ltbib_depois_tem(legacytube_bib(), fxItem()->id)); }

// --- the comments --------------------------------------------------------------------------------
// From y down (already scrolled), only what passes in [y0, y1]. Returns where it ends.
static float fxComentarios(float x, float y, float w, float y0, float y1, int foco, float a) {
  LtcEstado e;
  const char *msg = NULL;
  float yi = y;
  int n = faixaNComent(&e);
  lttexto_faixa(y0, y1);
  if (e.desligados && !e.n) msg = i18n("Comentários desativados neste vídeo.");
  else if (e.estado == LTCOM_ERRO) msg = i18n("Não deu para carregar");
  else if (e.estado != LTCOM_PRONTO) msg = i18n("Carregando…");
  else if (!e.n) msg = i18n("Nada por aqui ainda");
  if (msg) {
    TxtLinha m = txt_linha_corta(TXT_CAPTION, msg, 243, 242, 239, 255, w - 24.0f);
    txt_desenhar_alpha(m, x + 14.0f, y + 12.0f, 0.7f * a);
    y += m.h + 28.0f;
  }
  if (fx.fcom >= n) fx.fcom = n > 0 ? n - 1 : 0;
  for (int i = 0; i < n; i++) {
    int mais = i >= e.n, f = foco && i == fx.fcom;
    float h = mais ? 68.0f : comentarioH(i, w);
    GfxRect r = { x, y, w, h };
    if (f) { fx.comY = y - yi; fx.comH = h; }
    if (y + h >= y0 && y <= y1) {
      float k = fminf(0.5f, 24.0f / fminf(w, h));
      if (f) { gfx_cor(r, k, 1, 1, 1, 0.13f * a); gfx_anel(r, k, 4.0f, 1, 1, 1, 0.98f * a); }
      if (mais) {
        TxtLinha l = txt_linha_corta(TXT_ILHA_ITEM, e.carregando ? i18n("Carregando…") : e.estado == LTCOM_ERRO ? i18n("Tentar de novo") : i18n("Carregar mais"),
                                     243, 242, 239, 255, w - 40.0f);
        if (!f) gfx_cor(r, k, 1, 1, 1, 0.08f * a);
        txt_desenhar_alpha(l, x + (w - l.w) * 0.5f, y + (h - l.h) * 0.5f, 0.9f * a);
      } else comentarioCorpo(i, x, y, w, a);
      if (toqueLivre()) ponteiro_alvo_faixa(x, y, w, h, y0, y1, NULL, toqueFx, FQ_COMENT, i);
    }
    y += h + 8.0f;
  }
  return y;
}
static void fxPainel(float px, float py, float pw, float ph, float a) {
  float mg = 22.0f, y0 = py + 92.0f, y1 = py + ph - 16.0f, fim, mx;
  GfxRect r = { px, py, pw, ph };
  LtcEstado e;
  char t[96], num[24];
  TxtLinha l;
  gfx_cor(r, 36.0f / fminf(pw, ph), 0.075f, 0.075f, 0.115f, (canFraca() ? 0.90f : 0.80f) * a);
  gfx_anel(r, 36.0f / fminf(pw, ph), 1.5f, 1, 1, 1, 0.16f * a);
  if (toqueLivre()) ponteiro_alvo(px, py, pw, ph, NULL, toqueFx, FQ_NADA, 0);
  ltcom_estado(&e);
  l = txt_linha_corta(TXT_PAPEL_T34B, i18n("Comentários"), 243, 242, 239, 255, pw * 0.5f);
  txt_desenhar_alpha(l, px + 42.0f, py + 56.0f - l.h * 0.5f, a);
  t[0] = 0;
  if (e.total > 0) { ltp_numero_curto(e.total, num, sizeof num); snprintf(t, sizeof t, "%s \xc2\xb7 %s", num, i18n("Principais comentários")); }
  else if (e.n) snprintf(t, sizeof t, "%s", i18n("Principais comentários"));
  if (t[0]) {
    float w = pw - 84.0f - (float)l.w - 24.0f;
    if ((float)txt_largura_cru(TXT_G22M, t) > w && e.total > 0) snprintf(t, sizeof t, "%s", num);
    fxTxtD(TXT_G22M, t, px + pw - 42.0f, py + 56.0f, w, 0.72f * a);
  }
  { GfxRecorteAnt ant = gfx_recorte_dentro(px, y0 - 4.0f, pw, y1 - y0 + 4.0f);
    fim = fxComentarios(px + mg, y0 - fx.rolC, pw - 2.0f * mg, y0, y1, !fx.dedo && fx.est == FX_COMENT, a);
    gfx_recorte_voltar(ant); }
  fx.comUtil = y1 - y0; fx.comAlt = fim + fx.rolC - y0;
  mx = fmaxf(0.0f, fx.comAlt - fx.comUtil);
#ifdef NV_TOUCH_UI
  toquerol_vincular(&toqFxV, (GfxRect){ px, y0, pw, y1 - y0 }, gfx_escala(), 0.0f, mx, 1, &fx.rolC);
  if (toquerol_livre(&toqFxV)) return;
#endif
  if (fx.dedo) return;
  { float alvo = fx.rolC;
    if (fx.comH > fx.comUtil) alvo = fx.comY + fx.extra;
    else if (fx.comH <= 0.0f) return;
    else if (fx.comY < alvo) alvo = fx.comY;
    else if (fx.comY + fx.comH > alvo + fx.comUtil) alvo = fx.comY + fx.comH - fx.comUtil;
    fx.rolC = aproxima(fx.rolC, anim_clamp(alvo, 0.0f, mx), fx.dt); }
}

// --- the row -------------------------------------------------------------------------------------
static const char *fxAbaNome(int a, int curto, char *d, size_t n) {
  LtcEstado e;
  char num[24];
  switch (a) {
    case FT_SEGUIR: return i18n("A seguir");
    case FT_CANAL: return curto ? i18n("Canal") : i18n("Neste canal");
    case FT_PAGINA: return i18n("Página do vídeo");
    default:
      ltcom_estado(&e);
      if (curto || e.total <= 0) return i18n("Comentários");
      ltp_numero_curto(e.total, num, sizeof num);
      snprintf(d, n, "%s \xc2\xb7 %s", i18n("Comentários"), num);
      return d;
  }
}
static const char *fxAbaIcone(int a) { return a == FT_SEGUIR ? "aj_list" : a == FT_COMENT ? "aj_message-square" : a == FT_CANAL ? "aj_tv" : "aj_info"; }
static float fxDesenharAbas(float x, float y, float h, float xd, int icones, float a) {
  int v[FT_N], n = faixaAbas(v), curto = 0;
  char t[96];
  float tot = 0.0f;
  // Without room, first the count of the comments goes, then the drawings.
  for (int p = 0; p < 3; p++) {
    tot = 0.0f;
    for (int i = 0; i < n; i++) tot += fxBotaoW(h, icones ? fxAbaIcone(v[i]) : NULL, fxAbaNome(v[i], curto, t, sizeof t), 600.0f) + 12.0f;
    if (tot <= xd - x) break;
    if (!curto) curto = 1; else icones = 0;
  }
  for (int i = 0; i < n; i++) {
    int sel = v[i] == fx.aba, foco = sel && fx.est == FX_ABAS && !fx.dedo;
    float w = fxBotao(x, y, h, icones ? fxAbaIcone(v[i]) : NULL, fxAbaNome(v[i], curto, t, sizeof t), sel, foco, (xd - x), a);
    if (toqueLivre()) alvoToque((GfxRect){ x, y, w, h }, NULL, toqueFx, FQ_ABA, v[i]);
    x += w + 12.0f;
  }
  return x;
}
static void fxCartao(const LtItem *it, GfxRect r, int foco, int texto, float a) {
  float k = 20.0f / r.h, og = gfx_opacidade_grupo;
  char d[24], m[200];
  gfx_opacidade_grupo = og * a;
  arte(r, it->capa, CARD_W, 0.0f, k, 1, NULL);
  if (it->vivo) selo(r.x + r.w - 10.0f, r.y + r.h - 10.0f, i18n("AO VIVO"), 0.80f, 0.10f, 0.12f, 0.95f);
  else if (it->duracao > 0) { tempoTxt((double)it->duracao, d, sizeof d); selo(r.x + r.w - 10.0f, r.y + r.h - 10.0f, d, 0.05f, 0.05f, 0.07f, 0.80f); }
  if (foco) gfx_anel_fora(r, k, 4.0f, 4.0f, 1, 1, 1, 0.98f);
  if (texto) {
    TxtLinha l = txt_linha_corta_cru(TXT_G23B, it->titulo, CAN_BRANCO, r.w);
    float y = r.y + r.h + 13.0f;
    txt_desenhar(l, r.x, y);
    metaQueCabe(TXT_G18R, it, 1, r.w, m, sizeof m);
    canTxt(TXT_G18R, m, r.x, y + l.h + 3.0f, r.w, 0.72f);
  }
  gfx_opacidade_grupo = og;
}
// Tabs at yTab, cards at yCard. x0..xd is the page's margin; the cards go on to the edge of the screen.
static void fxFileira(float W, float x0, float xd, float yCard, float cw, float gap, int texto, float a) {
  float passo = cw + gap, ch = cw * 9.0f / 16.0f, mx, x;
  if (fx.aba == FT_PAGINA) {
    TxtLinha l = txt_linha_corta(TXT_G22M, i18n("A seguir e comentários"), 243, 242, 239, 255, xd - x0);
    txt_desenhar_alpha(l, x0, yCard + 8.0f, 0.7f * a);
    return;
  }
  if (fx.aba == FT_COMENT) {   // a taste of them; OK or Down opens the panel
    LtcEstado e;
    ltcom_estado(&e);
    if (!e.n) { fxComentarios(x0, yCard, xd - x0, yCard, yCard + 80.0f, 0, a); return; }
    x = x0;
    for (int i = 0; i < e.n && x < W; i++, x += passo) {
      const LtpComent *c = ltcom_item(i);
      GfxRect r = { x, yCard, cw, ch };
      canVidro(r, 20.0f, a);
      discoFoto((GfxRect){ x + 20.0f, yCard + 18.0f, 40.0f, 40.0f }, c->avatar, c->autor, a);
      canTxt(TXT_G20B, c->autor, x + 72.0f, yCard + 24.0f, cw - 92.0f, a);
      { int li = (int)((ch - 82.0f) / 29.0f);
        txt_bloco_corta_cru(TXT_G22M, c->texto, FX_BRANCO, x + 20.0f, yCard + 72.0f, cw - 40.0f, 29.0f, 0.88f * a, li < 1 ? 1 : li); }
      if (toqueLivre()) alvoToque(r, NULL, toqueFx, FQ_ABA, FT_COMENT);
    }
    return;
  }
  if (!fx.n) {
    if (fx.est2 == LT_CARREGANDO || fx.est2 == LT_PARADO) {
      for (x = x0; x < W; x += passo) gfx_esqueleto((GfxRect){ x, yCard, cw, ch }, 20.0f / ch, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 0.75f * a);
    } else {
      TxtLinha l = txt_linha_corta(TXT_G22M, i18n("Nada por aqui ainda"), 243, 242, 239, 255, xd - x0);
      txt_desenhar_alpha(l, x0, yCard + 12.0f, 0.7f * a);
    }
    return;
  }
  mx = fmaxf(0.0f, (float)fx.n * passo - gap - (xd - x0));
#ifdef NV_TOUCH_UI
  toquerol_vincular(&toqFxH, (GfxRect){ 0.0f, yCard - 10.0f, W, ch + 90.0f }, gfx_escala(), 0.0f, mx, 0, &fx.rolX);
  if (!toquerol_livre(&toqFxH) && !fx.dedo)
#endif
    fx.rolX = aproxima(fx.rolX, anim_clamp((float)(fx.foco - 1) * passo, 0.0f, mx), fx.dt);
  for (int i = 0; i < fx.n; i++) {
    GfxRect r = { x0 + (float)i * passo - fx.rolX, yCard, cw, ch };
    if (r.x + cw < 0.0f) continue;
    if (r.x > W) break;
    fxCartao(&fx.v[i], r, fx.est == FX_FILEIRA && i == fx.foco && !fx.dedo, texto, a);
    if (toqueLivre()) alvoToque((GfxRect){ r.x, r.y, cw, ch + (texto ? 70.0f : 0.0f) }, NULL, toqueFx, FQ_CARTAO, i);
  }
}
// Sideways on a phone or a tablet: Back and the title on top, the three buttons in the middle.
static void fxTopoDeitado(const CanGeo *g, float yBtn, float a) {
  float d = g->hBt, D = d * 1.28f, c = g->W * 0.5f, x = g->x0 + d + 18.0f, vao = d * 0.55f, lim = ilha_limite_dir(g->topo, g->topo + d, 14.0f, g->xd);
  TxtLinha l = txt_linha_corta_cru(TXT_G28B, fxItem()->titulo, CAN_BRANCO, lim - x - 10.0f);
  GfxRect v = { g->x0, g->topo, d, d }, b[3] = { { c - D * 0.5f - vao - d, yBtn - d * 0.5f, d, d }, { c - D * 0.5f, yBtn - D * 0.5f, D, D }, { c + D * 0.5f + vao, yBtn - d * 0.5f, d, d } };
  static const int q[3] = { CB_ANT, CB_PAUSA, CB_PROX };
  fxBotao(v.x, v.y, d, "aj_chevron-left", NULL, 0, 0, d, a);
  if (toqueLivre()) alvoToque(v, NULL, toqueFx, FQ_VOLTAR, 0);
  txt_desenhar_alpha(l, x, g->topo + (d - l.h) * 0.5f, a);
  for (int i = 0; i < 3; i++) {
    fxBotao(b[i].x, b[i].y, b[i].h, fxIcone(q[i]), NULL, i == 1, 0, D, a);
    if (toqueLivre()) alvoToque(b[i], NULL, toqueFx, FQ_BOTAO, q[i]);
  }
}
typedef struct { float yTab, hTab, yCard, cw, gap; int texto; } FxGeo;
static FxGeo fxGeo(const CanGeo *g) {
  FxGeo f;
  float t = fx.grande;
  if (!g->mv) {
    f.yTab = 690.0f - 56.0f * t; f.hTab = 56.0f; f.yCard = 776.0f - 52.0f * t;
    f.cw = 352.0f + 88.0f * t; f.gap = 28.0f + 2.0f * t; f.texto = 1;
    return f;
  }
  f.hTab = fminf(g->hBt, 68.0f); f.gap = 18.0f;
  if (g->ret) { f.cw = g->W * 0.44f; f.texto = 1; }
  else if (g->H < 700.0f) { f.cw = fminf(292.0f, g->H * 0.487f); f.texto = 0; }
  else { f.cw = 330.0f; f.texto = 1; }
  f.yCard = g->H - 20.0f - f.cw * 9.0f / 16.0f - (f.texto ? 74.0f : 0.0f);
  f.yTab = f.yCard - f.hTab - 20.0f;
  return f;
}
// Where the subtitles have to end (0 = the row is closed). In px of the screen.
float legacytubeui_faixa_topo(void) {
  CanGeo g;
  if (!fx.est) return 0.0f;
  g = canGeo();
  if (fx.est == FX_COMENT) return !g.mv ? 940.0f : 0.0f;
  { FxGeo f = fxGeo(&g);
    return (f.yTab - (!g.mv ? (fx.est > FX_VISTA ? 118.0f : 20.0f) : g.ret ? 20.0f : 76.0f)) * g.e; }
}
static void faixaCorpo(const CanGeo *g) {
  float a = fx.entra, sobe = (1.0f - fx.entra) * 90.0f, b = a * (1.0f - fx.painel), p = a * fx.painel;
  FxGeo f = fxGeo(g);
  char t[96], t1[24], t2[24];
  if (a <= 0.01f) return;
  ponteiro_camada();
  if (toqueLivre()) {
    ponteiro_alvo(0.0f, 0.0f, g->W, g->H, NULL, toqueFx, FQ_FECHA, 0);
#ifdef NV_TOUCH_UI
    ponteiro_rolagem(fxRolar);
#endif
  }
#ifdef NV_TOUCH_UI
  toqFxH.offset = toqFxV.offset = NULL;
#endif
  if (b > 0.01f) {
    float yv = f.yTab - (g->mv ? 120.0f : 260.0f);
    gfx_veu_css((GfxRect){ 0.0f, yv, g->W, g->H - yv + 1.0f }, 0, 0.0f, 1.0f, 0.86f * b);
    if (g->mv && !g->ret) {
      gfx_veu_css((GfxRect){ 0.0f, 0.0f, g->W, 150.0f }, 1, 0.0f, 1.0f, 0.5f * b);
      { float yBar = f.yTab - 34.0f, yb = (g->topo + g->hBt + yBar - 20.0f) * 0.5f;
        fxTopoDeitado(g, yb, b);
        fxBarraTempos(g->x0, g->xd, yBar, 0, b); }
    } else if (g->mv) fxBotao(g->x0, g->topo, g->hBt, "aj_chevron-left", NULL, 0, 0, g->hBt, b);
    if (!g->mv && fx.grande > 0.01f) {
      const LtItem *it = fxItem();
      TxtLinha l = txt_linha_corta_cru(TXT_PAPEL_T34B, it->titulo, CAN_BRANCO, g->xd - g->x0);
      if (it->vivo || fxDur() < 1.0) snprintf(t, sizeof t, "%s", i18n("Tocando agora"));
      else { tempoTxt(fxPos(), t1, sizeof t1); tempoTxt(fxDur(), t2, sizeof t2); snprintf(t, sizeof t, "%s \xc2\xb7 %s / %s", i18n("Tocando agora"), t1, t2); }
      canTxt(TXT_G22M, t, g->x0, f.yTab - 106.0f + sobe, g->xd - g->x0, 0.80f * b * fx.grande);
      txt_desenhar_alpha(l, g->x0, f.yTab - 72.0f + sobe, b * fx.grande);
    }
    { float xe = fxDesenharAbas(g->x0, f.yTab + sobe, f.hTab, g->xd, !g->mv, b);
      if (!g->mv && fx.grande < 0.99f) {
        TxtLinha l = txt_linha_corta(TXT_G23B, i18n("Aperte de novo para escolher"), 243, 242, 239, 255, fmaxf(60.0f, g->xd - xe - 60.0f));
        float k = b * (1.0f - fx.grande), yc = f.yTab + f.hTab * 0.5f + sobe;
        txt_desenhar_alpha(l, g->xd - l.w, yc - l.h * 0.5f, k);
        gfx_icone((GfxRect){ g->xd - l.w - 38.0f, yc - 13.0f, 26.0f, 26.0f }, "aj_chevron-down", 1, 1, 1, k);
      } }
    fxFileira(g->W, g->x0, g->xd, f.yCard + sobe, f.cw, f.gap, f.texto, b);
  }
  if (!g->mv && faixaV3()) fxPilulaCanal(g->x0, 44.0f, 64.0f, 640.0f, a);
  if (p > 0.01f) {
    GfxRect r;
    if (g->ret) r = (GfxRect){ 12.0f, g->H * 0.36f, g->W - 24.0f, g->H * 0.64f - 12.0f };
    else if (g->mv) { float w = anim_clamp(g->W * 0.48f, 430.0f, 640.0f); r = (GfxRect){ g->W - w - 16.0f, 16.0f, w, g->H - 32.0f }; }
    else r = (GfxRect){ 1240.0f, 40.0f, 640.0f, 1000.0f };
    if (!g->mv) {
      TxtLinha l = txt_linha_corta_cru(TXT_PAPEL_T34B, fxItem()->titulo, CAN_BRANCO, 1100.0f);
      gfx_veu_css((GfxRect){ 0.0f, 860.0f, g->W, 221.0f }, 0, 0.0f, 1.0f, 0.70f * p);
      txt_desenhar_alpha(l, g->x0, 978.0f - l.h * 0.5f, p);
      if (!fxItem()->vivo) fxBarra(g->x0, 1017.0f, 1100.0f, 0, p);
    }
    fxPainel(r.x + (1.0f - fx.painel) * 80.0f, r.y, r.w, r.h, p);
  }
  if (!g->mv) fxRelogio(g->xd - fx.painel * (g->xd - 1190.0f), a);
}
// Over the full-screen player (app.c). The V3 channel draws its own.
void legacytubeui_faixa_desenhar(Uint32 agora) {
  static Uint32 antes;
  float dt = antes ? (float)(agora - antes) / 1000.0f : 0.0f, ant = gfx_escala();
  CanGeo g;
  antes = agora;
  // The player closed with the row open: it does not wait there for the next video.
  if (!player_aberto()) { if (!canNaTela()) legacytubeui_faixa_fechar(); return; }
  if (dt > 0.1f) dt = 0.1f;
  agoraQuadro = agora;
  faixaPasso(dt, agora);
  if (fx.entra <= 0.01f) return;
  g = canGeo();
  gfx_escala_sair(g.e);
  faixaCorpo(&g);
  gfx_escala_sair(ant);
}

// --- the V3 controls -----------------------------------------------------------------------------
static void ctlTv(const CanGeo *g, float a) {
  char t[300], d[64];
  float h = 68.0f, y = 806.0f, x = g->x0, xd = g->xd;
  gfx_veu_css((GfxRect){ 0.0f, 470.0f, g->W, g->H - 469.0f }, 0, 0.0f, 1.0f, 0.86f * a);
  gfx_veu_css((GfxRect){ 0.0f, 0.0f, g->W, 170.0f }, 1, 0.0f, 1.0f, 0.42f * a);
  fxPilulaCanal(x, 44.0f, 64.0f, 700.0f, a);
  fxRelogio(xd, a);
  { TxtLinha l = txt_linha_corta_cru(TXT_AJ_NUM64, can.it.titulo, CAN_BRANCO, xd - x);
    txt_desenhar_alpha(l, x, 645.0f - l.h * 0.5f, a); }
  fxMeta(t, sizeof t);
  { TxtLinha l = txt_linha_corta_cru(TXT_V2_26, t, CAN_BRANCO, xd - x);
    txt_desenhar_alpha(l, x, 703.0f - l.h * 0.5f, 0.82f * a); }
  fxBarraTempos(x, xd, 761.0f, ct.barra, a);
  for (int b = CB_ANT; b <= CB_PROX; b++) {
    fxBotao(x, y, h, fxIcone(b), NULL, b == CB_PAUSA ? 2 : 0, !ct.barra && ct.bt == b, h, a);
    if (toqueLivre()) alvoToque((GfxRect){ x, y, h, h }, NULL, toqueFx, FQ_BOTAO, b);
    x += h + 16.0f;
  }
  for (int b = CB_MAIS; b >= CB_LEG; b--) {
    const char *r = fxRotulo(b, d, sizeof d);
    float w = fxBotaoW(h, fxIcone(b), r, 380.0f);
    xd -= w;
    fxBotao(xd, y, h, fxIcone(b), r, fxAceso(b) ? 2 : 0, !ct.barra && ct.bt == b, 380.0f, a);
    if (toqueLivre()) alvoToque((GfxRect){ xd, y, w, h }, NULL, toqueFx, FQ_BOTAO, b);
    xd -= 16.0f;
  }
  { TxtLinha l = txt_linha_corta(TXT_G23B, i18n("A seguir e comentários"), 243, 242, 239, 255, 900.0f);
    float w = (float)l.w + 38.0f, lx = (g->W - w) * 0.5f;
    gfx_icone((GfxRect){ lx, 1007.0f, 26.0f, 26.0f }, "aj_chevron-down", 1, 1, 1, a);
    txt_desenhar_alpha(l, lx + 38.0f, 1020.0f - l.h * 0.5f, a);
    if (toqueLivre()) alvoToque((GfxRect){ lx - 20.0f, 994.0f, w + 40.0f, 52.0f }, NULL, toqueFx, FQ_ABRIR, 0); }
}
// The chips of the phone: subtitles, quality, speed, like and the rest. `w` = the width they fill (0 = as wide as they are).
static void ctlChips(float x, float y, float h, float w, float a) {
  char d[64];
  float gap = 12.0f, cheia = w > 0.0f ? (w - 2.0f * (h + gap) - 2.0f * gap) / 3.0f : 0.0f;
  for (int b = CB_LEG; b <= CB_MAIS; b++) {
    const char *r = fxRotulo(b, d, sizeof d);
    float bw = !r[0] ? h : cheia > 0.0f ? cheia : fxBotaoW(h, fxIcone(b), r, 330.0f);
    if (r[0] && cheia > 0.0f) {
      TxtLinha l = txt_linha_corta_cru(TXT_G23B, r, CAN_BRANCO, bw - 24.0f);
      canVidro((GfxRect){ x, y, bw, h }, h * 0.5f, a);
      txt_desenhar_alpha(l, x + (bw - l.w) * 0.5f, y + (h - l.h) * 0.5f, a);
    } else fxBotao(x, y, h, fxIcone(b), r, fxAceso(b) ? 2 : 0, 0, 330.0f, a);
    if (toqueLivre()) alvoToque((GfxRect){ x, y, bw, h }, NULL, toqueFx, FQ_BOTAO, b);
    x += bw + gap;
  }
}
static void ctlDeitado(const CanGeo *g, float a) {
  float h = fminf(g->hBt, 68.0f), yc = g->H - 24.0f - h, yBar = yc - 40.0f, yb = (g->topo + g->hBt + yBar - 20.0f) * 0.5f, w;
  const char *r = i18n("A seguir e comentários");
  gfx_veu_css((GfxRect){ 0.0f, yBar - 150.0f, g->W, g->H - yBar + 151.0f }, 0, 0.0f, 1.0f, 0.82f * a);
  gfx_veu_css((GfxRect){ 0.0f, 0.0f, g->W, 150.0f }, 1, 0.0f, 1.0f, 0.5f * a);
  fxTopoDeitado(g, yb, a);
  fxBarraTempos(g->x0, g->xd, yBar, 0, a);
  ctlChips(g->x0, yc, h, 0.0f, a);
  // At the right, the row; without room for the words, its drawing. The swipe up opens it too.
  { char d[64];
    float x = g->x0;
    for (int b = CB_LEG; b <= CB_MAIS; b++) x += fxBotaoW(h, fxIcone(b), fxRotulo(b, d, sizeof d), 330.0f) + 12.0f;
    w = fxBotaoW(h, "aj_chevron-up", r, 420.0f);
    if (x + w > g->xd) { r = NULL; w = h; }
    if (x + w <= g->xd + 1.0f) {
      fxBotao(g->xd - w, yc, h, "aj_chevron-up", r, 0, 0, 420.0f, a);
      if (toqueLivre()) alvoToque((GfxRect){ g->xd - w, yc, w, h }, NULL, toqueFx, FQ_ABRIR, 0);
    } }
}

// The upright phone: the picture on top, still, and the page scrolling under it.
static void ctlLinha(int i, GfxRect r) {
  const LtItem *it = &fx.v[i];
  float tw = seguirThW(r.w) * 1.05f, th = tw * 9.0f / 16.0f, x = r.x + tw + 18.0f, w = r.x + r.w - x, y;
  GfxRect c = { r.x, r.y, tw, th };
  char d[24], m[200];
  int li = lttexto_linhas(TXT_G26B, it->titulo, w);
  if (li > 2) li = 2;
  arte(c, it->capa, CARD_W, 0.0f, 18.0f / th, 1, NULL);
  if (it->vivo) selo(c.x + c.w - 8.0f, c.y + c.h - 8.0f, i18n("AO VIVO"), 0.80f, 0.10f, 0.12f, 0.95f);
  else if (it->duracao > 0) { tempoTxt((double)it->duracao, d, sizeof d); selo(c.x + c.w - 8.0f, c.y + c.h - 8.0f, d, 0.05f, 0.05f, 0.07f, 0.80f); }
  y = r.y + (th - (float)li * 32.0f - 28.0f) * 0.5f;
  if (y < r.y) y = r.y;
  txt_bloco_corta_cru(TXT_G26B, it->titulo, FX_BRANCO, x, y, w, 32.0f, 1.0f, 2);
  metaQueCabe(TXT_G20M, it, 1, w, m, sizeof m);
  canTxt(TXT_G20M, m, x, y + (float)li * 32.0f + 6.0f, w, 0.70f);
}
static void ctlEmPe(const CanGeo *g) {
  GfxRect b = g->box;
  float x = g->x0, w = g->W - 2.0f * x, y0 = b.y + b.h, y = y0 + 26.0f - fx.rolC, yi = y0 - fx.rolC, d = g->hBt, D = d * 1.28f, c = b.x + b.w * 0.5f, m = b.y + b.h * 0.5f;
  char t[300];
  int video, li;
  faixaLer(agoraQuadro);
  ponteiro_camada();
#ifdef NV_TOUCH_UI
  if (toqueLivre()) ponteiro_rolagem(fxRolar);
  toqFxH.offset = NULL;
#endif
  gfx_cor((GfxRect){ 0.0f, 0.0f, g->W, g->H }, 0.0f, 0.075f, 0.072f, 0.110f, 1.0f);
  // The page.
  gfx_recorte(0.0f, y0, g->W, g->H - y0);
  li = lttexto_linhas(TXT_PAPEL_T34B, can.it.titulo, w);
  if (li > 2) li = 2;
  txt_bloco_corta_cru(TXT_PAPEL_T34B, can.it.titulo, FX_BRANCO, x, y, w, 42.0f, 1.0f, 2);
  y += (float)li * 42.0f + 4.0f;
  snprintf(t, sizeof t, "%s%s%02d %s", can.it.canal, can.it.canal[0] ? " \xc2\xb7 " : "", can.sel + 1, canNome(can.sel));
  canTxt(TXT_V2_26, t, x, y, w, 0.72f);
  y += 52.0f;
  ctlChips(x, y, 72.0f, w, 1.0f);
  y += 72.0f + 24.0f;
  { int v[FT_N], n = faixaAbas(v);
    float cw = (w - 12.0f) / (float)n;
    canVidro((GfxRect){ x, y, w, 78.0f }, 39.0f, 1.0f);
    for (int i = 0; i < n; i++) {
      GfxRect r = { x + 6.0f + (float)i * cw, y + 6.0f, cw, 66.0f };
      int sel = v[i] == fx.aba;
      TxtLinha l = txt_linha_corta_cru(TXT_G23B, fxAbaNome(v[i], 1, t, sizeof t), sel ? 0x12 : 243, sel ? 0x13 : 242, sel ? 0x16 : 239, 255, cw - 20.0f);
      if (sel) gfx_cor(r, 0.5f, 0.984f, 0.972f, 0.960f, 1.0f);
      txt_desenhar(l, r.x + (cw - l.w) * 0.5f, r.y + (r.h - l.h) * 0.5f);
      if (toqueLivre()) ponteiro_alvo_faixa(r.x, y, cw, 78.0f, y0, g->H, NULL, toqueFx, FQ_ABA, v[i]);
    } }
  y += 78.0f + 22.0f;
  if (fx.aba == FT_COMENT) y = fxComentarios(x - 10.0f, y, w + 20.0f, y0, g->H, 0, 1.0f);
  else if (!fx.n) {
    float lh = seguirThW(w) * 1.05f * 9.0f / 16.0f;
    if (fx.est2 == LT_CARREGANDO || fx.est2 == LT_PARADO)
      for (int i = 0; i < 4; i++, y += lh + 22.0f) gfx_esqueleto((GfxRect){ x, y, w, lh }, 18.0f / lh, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 0.6f);
    else { TxtLinha l = txt_linha_corta(TXT_G22M, i18n("Nada por aqui ainda"), 243, 242, 239, 255, w); txt_desenhar_alpha(l, x, y + 8.0f, 0.6f); y += 60.0f; }
  } else {
    float lh = seguirThW(w) * 1.05f * 9.0f / 16.0f;
    for (int i = 0; i < fx.n; i++, y += lh + 22.0f) {
      if (y + lh < y0 || y > g->H) continue;
      ctlLinha(i, (GfxRect){ x, y, w, lh });
      if (toqueLivre()) ponteiro_alvo_faixa(x, y, w, lh, y0, g->H, NULL, toqueFx, FQ_CARTAO, i);
    }
  }
  gfx_sem_recorte();
  fx.comAlt = y - yi + 40.0f;
#ifdef NV_TOUCH_UI
  toquerol_vincular(&toqFxV, (GfxRect){ 0.0f, y0, g->W, g->H - y0 }, gfx_escala(), 0.0f, fmaxf(0.0f, fx.comAlt - (g->H - y0)), 1, &fx.rolC);
#endif
  // The picture and what is over it.
  video = canImagem(b, 0.0f);
  gfx_veu_css((GfxRect){ b.x, b.y, b.w, b.h }, 0, 0.0f, 1.0f, 0.45f);
  if (video) canLegenda(b, b.y + b.h - 26.0f);
  { float vao = d * 0.5f, cx[3] = { c - D * 0.5f - vao - d, c - D * 0.5f, c + D * 0.5f + vao };
    static const int q[3] = { CB_ANT, CB_PAUSA, CB_PROX };
    for (int i = 0; i < 3; i++) {
      float s = i == 1 ? D : d;
      GfxRect r = { cx[i], m - s * 0.5f, s, s };
      fxBotao(r.x, r.y, s, fxIcone(q[i]), NULL, i == 1, 0, s, 1.0f);
      if (toqueLivre()) alvoToque(r, NULL, toqueFx, FQ_BOTAO, q[i]);
    } }
  { GfxRect r = { g->x0, b.y + 14.0f, d * 0.8f, d * 0.8f };
    fxBotao(r.x, r.y, r.h, "aj_chevron-left", NULL, 0, 0, r.h, 1.0f);
    if (toqueLivre()) alvoToque(r, NULL, toqueFx, FQ_VOLTAR, 0); }
  if (!can.it.vivo && fxDur() > 1.0) fxBarra(b.x, b.y + b.h - 4.0f, b.w, 0, 1.0f);
  canPilulaPular(g->x0 + d, b.y + b.h - 80.0f);
}
// Over the V3 picture: the controls, then the row. 1 = one of them has the touch.
static void ctlDesenhar(const CanGeo *g) {
  if (ct.a > 0.01f && !g->ret) {
    if (ct.on) {
      ponteiro_camada();
      if (toqueLivre()) {
        ponteiro_alvo(0.0f, 0.0f, g->W, g->H, NULL, toqueFx, FQ_FECHA, 0);
#ifdef NV_TOUCH_UI
        toqFxH.offset = toqFxV.offset = NULL;
        ponteiro_rolagem(fxRolar);
#endif
      }
    }
    if (g->mv) ctlDeitado(g, ct.a); else ctlTv(g, ct.a);
    if (ct.on) canPilulaPular(g->x0, g->mv ? g->topo + g->hBt + 20.0f : 540.0f);
  }
  if (fx.entra > 0.01f && !player_aberto()) faixaCorpo(g);
}
static float ctlLegenda(const CanGeo *g, float y) {   // the base of the subtitles
  float t = legacytubeui_faixa_topo();
  if (t > 0.0f) return fminf(y, t / g->e);
  return ct.on && !g->ret ? (g->mv ? g->H - 24.0f - 68.0f - 90.0f : 580.0f) : y;
}
