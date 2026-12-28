// THE PREVIEW ON A TOUCH SCREEN (approved mockup "Setting previews", page 1).
//
// The page of a category shows what the chosen setting does, with the same drawing as the TV: a card
// on top of the list on an upright phone, a column at its right on a phone or a car screen held
// sideways. A screen too small for both keeps the list alone, with the help inside the row, as before.
#define TC_M       24.0f                       // the margin of the card
#define TC_TEXTO_H (18.0f + 40.0f + 2 * 30.0f) // its title and two lines, upright
#define TC_RAZAO   (PV_HN1 / PV_W)

static float tcPreviaW(float w) {   // the drawing takes at most 22% of the height of an upright screen
  return ajRetrato() ? fminf(w - 2.0f * TC_M, 0.22f * NV_VTELA_H / TC_RAZAO) : w - 2.0f * TC_M;
}
static GfxRect tcCartaoR(void) {
  GfxRect r = { 0, 0, 0, 0 };
  float x0 = triX0(), xf = triXFim(), y0 = triIlhaTopo();
#ifdef NV_DESKTOP_UI
  return r;
#endif
  if (!ajTelaCheia() || triUtil) return r;
  if (ajRetrato()) {
    if (focoIndice) return r;
    r = (GfxRect){ x0, y0, xf - x0, tcPreviaW(xf - x0) * TC_RAZAO + TC_TEXTO_H + 2.0f * TC_M };
    if (TRI_BASE - y0 - r.h - TRI_VAO < TRI_LISTA_CAB + 260.0f) r.w = r.h = 0;
    return r;
  }
  { float livre = xf - x0 - TRI_SEC_W - 2.0f * TRI_VAO, w = triClamp(livre * 0.40f, 380.0f, 620.0f);
    if (livre - w < 480.0f) return r;
    return (GfxRect){ xf - w, y0, w, TRI_BASE - y0 }; }
}

// Two drawings, as on the TV: the new one is made off the screen and fades in over the old one.
static int tcC, tcTem;
static float tcK = 1.0f, tcEspera;
static unsigned tcPedida;
static int tcOpcao(void) {   // whose drawing: the setting, or the first one of a topic; -1 = the category
  if (focoIndice) return -1;
  if (focoOp >= 0) return focoOp;
  return focoItem >= 0 && triTopico(focoItem) ? pgPrimeiraOp(focoItem) : -1;
}
static int tcEstado(PvEst *e) {   // 0 = no drawing of its own: the picture of the category
  int op = tcOpcao();
  if (op < 0) return 0;
  pgPrevia(e, op, ajEditandoLinha(op) ? uxPendente : uxValorAtual(op), PV_HN1);
  return e->tipo != PV_NADA;
}
static void tcPreparar(void) {   // before anything of the frame is drawn
  GfxRect r = tcCartaoR();
  float dt = anim_dt_quadro;
  PvEst e;
  unsigned ch;
  PvCena *x;
  if (r.w <= 0.0f || !tcEstado(&e)) { tcTem = 0; tcK = 1.0f; tcPedida = 0; return; }
  ch = pvChaveDe(&e);
  tcEspera = ch == tcPedida ? tcEspera + dt : 0.0f;
  tcPedida = ch;
  tcK = ajustes_animacoes_reduzidas() ? 1.0f : fminf(1.0f, tcK + dt * 5.0f);
  pvCena[0].idade += dt; pvCena[1].idade += dt; pvRelogio += dt;
  if (tcTem && tcK < 1.0f) return;
  if (tcTem && pvCena[tcC].pronta && pvCena[tcC].chave == ch && !pvCena[tcC].faltas) return;
  x = &pvCena[1 - tcC];
  if (!pvPrepararEsc(x, &e, ch, tcPreviaW(r.w) / PV_W)) return;
  if (tcTem && x->faltas && (pvCena[tcC].chave == ch || tcEspera < 0.6f)) return;   // its pictures are on the way
  tcC = 1 - tcC; tcTem = tcTem ? 2 : 1; tcK = 0.0f;
}
static void tcPrevia(float x, float y, float w) {
  float k = anim_suave(tcK), raio = 20.0f * PV_W / w;
  if (!tcTem) { ajCenaTroca(AJ_TROCA_INSPETOR, secAtual, -1, x, y, w, 0); return; }
  pvEsc = w / PV_W;
  if (tcTem > 1 && tcK < 1.0f) pvMostrar(&pvCena[1 - tcC], x, y, PV_HN1, raio, 1.0f);
  pvMostrar(&pvCena[tcC], x, y, PV_HN1, raio, k);
  pvEsc = 1.0f;
}
static void tcDesenhar(void) {
  GfxRect r = tcCartaoR();
  int op = tcOpcao(), topico = focoOp < 0 && op >= 0, rtl = ajustes_idioma() == IDIOMA_AR;
  float x, y, w, pw;
  const char *t, *s;
  if (r.w <= 0.0f) return;
  ajIlha(r, 28.0f, 1, 0);
  ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  x = r.x + TC_M; y = r.y + TC_M; w = r.w - 2.0f * TC_M; pw = tcPreviaW(r.w);
  t = topico || (focoOp < 0 && !focoIndice && focoItem >= 0 && TELA[focoItem].tipo == IT_MAIS) ? TELA[focoItem].titulo
      : op >= 0 ? rotuloOpcao(op) : TELA[secIni[secAtual]].titulo;
  s = op >= 0 && !topico ? uxResumo(op) : SECAO_AJUDA[secAtual];
  { GfxRecorteAnt ra = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
    tcPrevia(x + (w - pw) * 0.5f, y, pw);
    y += pw * TC_RAZAO + 18.0f;
    if (ajRetrato()) {
      TxtLinha l = ajTxtC(TXT_V3_LN_B, t, w);
      txt_desenhar_alpha(l, rtl ? x + w - l.w : x, y, 1.0f);
      y += 40.0f;
      if (rtl) txt_bloco_dir(TXT_V3_SUB, s, 243, 242, 239, x + w, y, w, 30.0f, 0.70f, 2);
      else ajBloco(TXT_V3_SUB, s, x, y, w, 30.0f, 0.70f, 2);
    } else {
      float fim = r.y + r.h - TC_M;
      int maxL;
      y += 8.0f + ajBloco(TXT_V2_A3TIT, t, x, y, w, 52.0f, 1.0f, 2) + 10.0f;
      maxL = (int)((fim - y) / 37.0f);
      if (maxL > 6) maxL = 6;
      if (maxL > 0) {
        if (rtl) y += txt_bloco_dir(TXT_V3_INSP, s, 243, 242, 239, x + w, y, w, 37.0f, 0.70f, maxL);
        else y += ajBloco(TXT_V3_INSP, s, x, y, w, 37.0f, 0.70f, maxL);
      }
      if (focoOp >= 0 && !focoIndice && uxTemPadrao(focoOp) && y + 18.0f + 2 * 57.0f <= fim) {
        char b[160];
        uxValorTexto(focoOp, uxValorPadrao(focoOp), b, sizeof b);
        y += 18.0f;
        y += aj2Meta(i18n("Vale para"), i18n(uxEscopo(focoOp)), x, y, w, 1);
        aj2MetaRecomendado(b, x, y, w, 1);
      }
    }
    gfx_recorte_voltar(ra); }
}
