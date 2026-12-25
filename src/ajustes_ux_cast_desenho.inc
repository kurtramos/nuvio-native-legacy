// O DESENHO DA FOLHA "APARELHOS PAREADOS" (ajustes_ux_cast.inc): a mesma ilha
// das outras folhas de Ajustes (cabecalho, linhas de 84 com o foco claro, X
// para tirar, dicas embaixo). No modo Mobile o dedo rola a lista e toca a linha.
static void cpfPont(int i, int b) { (void)b; if (cpfAberta && i >= 0 && i < cpfN) cpfFoco = i; }
static void cpfPontTirar(int i, int b) { (void)b; if (cpfAberta && i >= 0 && i < cpfN) { cpfFoco = i; cpfOk(); } }

static void desenhaFolhaCastPares(void) {
  GfxRect m = { 460, 90, 1000, 900 };
  int i, n;
  float topo, base, y, alvo, lh = 96.0f;
  char k[200];
  if (!cpfAberta) return;
  cpfRecarregar();
  n = cpfN;
  ponteiro_camada();
  ajVeuModal();
  ajCentraModal(&m);
  ajIlha(m, 36, 1, 1);
  { const char *bl = uxBloco(AJ_CAST_PARES);
    if (bl[0]) snprintf(k, sizeof k, "%s · %s", i18n(uxCaminho(AJ_CAST_PARES)), i18n(bl));
    else snprintf(k, sizeof k, "%s", i18n(uxCaminho(AJ_CAST_PARES))); }
  topo = ajCabecalhoFolha(m, k, OPCOES[AJ_CAST_PARES].rotulo,
                          "Quem envia e recebe sem pedir o código. OK tira da lista.", 0, 1);
  base = m.y + m.h - 96.0f;
  alvo = cpfFoco * lh - (base - topo - (lh - 4.0f)) * 0.5f;
  if (alvo > n * lh - (base - topo)) alvo = n * lh - (base - topo);
  if (alvo < 0) alvo = 0;
#ifdef NV_TOUCH_UI
  if (ajTelaCheia()) {
    ajToqueCamada();
    alvo = ajToqueRegistrar(AJT_FONTES, (GfxRect){ m.x, topo, m.w, base - topo }, &ajToqueOffset[AJT_FONTES],
                            n * lh - (base - topo), alvo, 9100);
  }
#endif
  gfx_recorte(m.x, topo, m.w, base - topo);
  y = topo - alvo;
  for (i = 0; i < n; i++, y += lh) {
    const CpPar *p = &cpfLista[i];
    GfxRect r = { m.x + 18, y, m.w - 36, lh - 4.0f };
    int f = i == cpfFoco;
    float xt = r.x + 22, xDir = r.x + r.w - 22, yc = y + (lh - 4.0f) * 0.5f, tw;
    char sub[200];
    if (y + lh < topo || y > base) continue;
    ponteiro_alvo_faixa(r.x, r.y, r.w - 80, r.h, topo, base, cpfPont, NULL, i, 0);
    ponteiro_alvo_faixa(xDir - 64, r.y, 80, r.h, topo, base, cpfPont, cpfPontTirar, i, 0);
    if (f) ajFocoLinha(r, 22, 1, 1);
    ajNeutro((GfxRect){ xt, yc - 26, 52, 52 }, 16, 0.09f, AJ_CHIP_SOL, 1);
    ajIcone(p->papel == 't' ? "aj_tv" : "aj_smartphone", xt + 13, yc - 13, 26, 0.85f);
    tw = xDir - 48 - (xt + 52 + 18);
    { TxtLinha t = txt_linha_corta_cru(TXT_AJ_ROTULO, p->nome[0] ? p->nome : "?", AJ_TX, tw);   // o nome do aparelho ("Sala"), sem i18n
      txt_desenhar_alpha(t, xt + 52 + 18, yc - t.h - 1, f ? 1.0f : 0.9f); }
    snprintf(sub, sizeof sub, "%s%s%s", i18n(p->papel == 't' ? "TV para onde este aparelho envia" : "Celular aceito sem perguntar"),
             p->modelo[0] ? " · " : "", p->modelo);
    { TxtLinha t = txt_linha_corta(TXT_AJ_SUB, sub, AJ_TX, tw);
      txt_desenhar_alpha(t, xt + 52 + 18, yc + 3, 0.6f); }
    ajIcone("aj_x", xDir - 28, yc - 14, 28, f ? 0.9f : 0.4f);
  }
  if (!n)
    ajBloco(TXT_AJ_SUB, "Nenhum aparelho pareado ainda. No celular, toque em Enviar para a TV durante um vídeo; a TV mostra um código para conferir.",
            m.x + 44, topo + 16.0f, m.w - 88, 26.6f, 0.6f, 4);
  gfx_sem_recorte();
  { AjDica d[2] = { { "OK", "Tirar da lista" }, { "Voltar", "Fechar" } };
    ajDicas(d, 2, m.x + 44, m.y + m.h - 36, m.w - 88, 1); }
  if (uxAviso[0]) {
    TxtLinha t = ajTxtC(TXT_AJ_SUB, uxAviso, 1100);
    txt_desenhar_alpha(t, (NV_VTELA_W - t.w) * 0.5f, NV_VTELA_H - 50, 0.8f);
  }
}
