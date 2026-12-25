// O DESENHO DAS FOLHAS DO LEGACYTUBE (ajustes_ux_ltfeed.inc): a mesma ilha das
// outras folhas de Ajustes (cabecalho, linhas de 80 com o foco claro, dicas
// embaixo). Linhas que nao cabem rolam com o foco; no modo Mobile o dedo rola
// a lista (ajToqueRegistrar) e toca a linha ou o botao dela. Em pe, a ilha
// ocupa a largura da tela (ajCentraModal).
static void ltfPont(int i, int col) {
  if (!ltfFolha || teclado_aberto() || ltfPegou || i < 0 || i >= ltfLinhas()) return;
  ltfFoco = i;
  ltfCol = ltfFolha == LTF_ABAS ? col : 0;
}

static int ltfOp(void) {
  return ltfFolha == LTF_SB ? AJ_LT_SB_CATS : ltfFolha == LTF_PALAVRAS ? AJ_LT_PALAVRAS :
         ltfFolha == LTF_CANAIS ? AJ_LT_CANAIS : AJ_LT_ABAS;
}

// O botao redondo de uma linha (subir/descer das abas): cheio no acento com o foco.
static void ltfBotao(GfxRect b, const char *ic, int foco, int apagado, float topo, float base, int i, int col) {
  ponteiro_alvo_faixa(b.x, b.y, b.w, b.h, topo, base, ltfPont, NULL, i, col);
  if (foco) ajPilulaAcento(b, b.h * 0.5f, 1);
  else ajNeutro(b, b.h * 0.5f, 0.08f, AJ_CHIP_SOL, 1);
  if (foco) ajIconeT(ic, b.x + (b.w - 26.0f) * 0.5f, b.y + (b.h - 26.0f) * 0.5f, 26, apagado ? 0.3f : 1.0f);
  else ajIcone(ic, b.x + (b.w - 26.0f) * 0.5f, b.y + (b.h - 26.0f) * 0.5f, 26, apagado ? 0.3f : 0.85f);
}

static void desenhaFolhaLtFeed(void) {
  GfxRect m = { 460, 90, 1000, 900 };
  const LtBib *b = legacytube_bib();
  int op = ltfOp(), n = ltfLinhas(), i, mascara = ltf_sb_mascara(valor[AJ_LT_SB_CATS]);
  float topo, base, y, alvo, lh = 84.0f;
  const char *sub;
  char k[200];
  if (!ltfFolha) return;
  ponteiro_camada();
  ajVeuModal();
  ajCentraModal(&m);
  ajIlha(m, 36, 1, 1);
  { const char *bl = uxBloco(op);
    if (bl[0]) snprintf(k, sizeof k, "%s · %s", i18n(uxCaminho(op)), i18n(bl));
    else snprintf(k, sizeof k, "%s", i18n(uxCaminho(op))); }
  sub = ltfFolha == LTF_SB ? "O que o LegacyTube pula. Cada trecho aparece na barra do player com a cor dele."
      : ltfFolha == LTF_PALAVRAS ? "Vídeos com estas palavras no título somem do Início, das inscrições e da busca."
      : ltfFolha == LTF_CANAIS ? "Estes canais não aparecem no Início, nas inscrições nem na busca."
      : ltfPegou ? "Cima e baixo levam a aba; OK solta."
      : "Segure OK para pegar uma aba e mova com as setas. O Início fica sempre.";
  topo = ajCabecalhoFolha(m, k, OPCOES[op].rotulo, sub, 0, 1);
  base = m.y + m.h - 96.0f;
  alvo = ltfFoco * lh - (base - topo - (lh - 4.0f)) * 0.5f;
  if (alvo > n * lh - (base - topo)) alvo = n * lh - (base - topo);
  if (alvo < 0) alvo = 0;
#ifdef NV_TOUCH_UI
  if (ajTelaCheia()) {
    ajToqueCamada();
    alvo = ajToqueRegistrar(AJT_FONTES, (GfxRect){ m.x, topo, m.w, base - topo }, &ajToqueOffset[AJT_FONTES],
                            n * lh - (base - topo), alvo, 9000 + ltfFolha);
  }
#endif
  gfx_recorte(m.x, topo, m.w, base - topo);
  y = topo - alvo;
  for (i = 0; i < n; i++, y += lh) {
    GfxRect r = { m.x + 18, y, m.w - 36, lh - 4.0f };
    int f = i == ltfFoco, fLinha = f && (ltfFolha != LTF_ABAS || ltfCol == 0);
    float xt = r.x + 22, xDir = r.x + r.w - 22, yc = y + (lh - 4.0f) * 0.5f;
    if (y + lh < topo || y > base) continue;
    ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, topo, base, ltfPont, NULL, i, 0);
    if (fLinha || (f && ltfPegou)) ajFocoLinha(r, 22, 1, 1);
    if (ltfFolha == LTF_SB) {
      unsigned c = ltf_sb_cor(i);
      float cw = ajChipLiga(xDir, yc, (mascara >> i) & 1, 1);
      gfx_cor((GfxRect){ xt, yc - 9, 18, 18 }, 0.5f, ((c >> 16) & 255) / 255.0f, ((c >> 8) & 255) / 255.0f, (c & 255) / 255.0f, 1);
      { TxtLinha t = ajTxtC(TXT_AJ_ROTULO, ltf_sb_nome(i), xDir - cw - 24 - (xt + 34));
        txt_desenhar_alpha(t, xt + 34, yc - t.h * 0.5f, f ? 1.0f : 0.86f); }
    } else if (ltfFolha == LTF_PALAVRAS || ltfFolha == LTF_CANAIS) {
      if (i == 0) {
        TxtLinha t = ajTxtC(TXT_AJ_ROTULO, ltfFolha == LTF_PALAVRAS ? "Acrescentar palavra" : "Acrescentar canal pelo nome", r.w - 120);
        ajNeutro((GfxRect){ xt, y + 16, 48, 48 }, 14, 0.09f, AJ_CHIP_SOL, 1);
        ajIcone("aj_plus", xt + 12, y + 28, 24, 0.85f);
        txt_desenhar_alpha(t, xt + 48 + 16, yc - t.h * 0.5f, f ? 1.0f : 0.86f);
      } else {
        const char *nome = ltfFolha == LTF_PALAVRAS ? b->palavras[i - 1]
                         : (b->bloq[i - 1].nome[0] ? b->bloq[i - 1].nome : b->bloq[i - 1].url);
        float tw = xDir - 40 - (xt + 48 + 16);
        TxtLinha t = txt_linha_corta_cru(TXT_AJ_ROTULO, nome, AJ_TX, tw);   // a palavra digitada ou o nome do canal, sem i18n
        if (ltfFolha == LTF_CANAIS) ajRosto(nome, xt, y + 16, 48, 14, 0.09f, 0.85f, TXT_ILHA_INICIAL);
        else { ajNeutro((GfxRect){ xt, y + 16, 48, 48 }, 14, 0.09f, AJ_CHIP_SOL, 1); ajIcone("aj_type", xt + 12, y + 28, 24, 0.85f); }
        txt_desenhar_alpha(t, xt + 48 + 16, yc - t.h * 0.5f, f ? 1.0f : 0.86f);
        ajIcone("aj_x", xDir - 28, yc - 14, 28, f ? 0.9f : 0.4f);
      }
    } else {   // LTF_ABAS
      char l = ltfAbas[i];
      int vis = l >= 'a' && l <= 'z', inicio = l == 'i' || l == 'I';
      float bw = 56.0f, cw, xb;
      cw = ajChipLiga(xDir, yc, vis, inicio ? 0.5f : 1.0f);
      xb = xDir - cw - 16 - bw * 2 - 8;
      ltfBotao((GfxRect){ xb, yc - bw * 0.5f, bw, bw }, "aj_arrow-up", f && ltfCol == 1 && !ltfPegou, i == 0, topo, base, i, 1);
      ltfBotao((GfxRect){ xb + bw + 8, yc - bw * 0.5f, bw, bw }, "aj_arrow-down", f && ltfCol == 2 && !ltfPegou, i == n - 1, topo, base, i, 2);
      if (f && ltfPegou) ajPilulaAcento((GfxRect){ xt, y + 16, 48, 48 }, 14, 1);
      else ajNeutro((GfxRect){ xt, y + 16, 48, 48 }, 14, 0.09f, AJ_CHIP_SOL, 1);
      if (f && ltfPegou) ajIconeT("aj_arrow-up-down", xt + 12, y + 28, 24, 1);
      else ajIcone(ltf_aba_icone(l), xt + 12, y + 28, 24, vis ? 0.85f : 0.4f);
      { TxtLinha t = ajTxtC(TXT_AJ_ROTULO, ltf_aba_nome(l), xb - 24 - (xt + 48 + 16));
        txt_desenhar_alpha(t, xt + 48 + 16, yc - t.h * 0.5f, (f ? 1.0f : 0.86f) * (vis ? 1.0f : 0.6f)); }
    }
  }
  // As listas vazias: de onde vem o que entra nelas.
  if ((ltfFolha == LTF_PALAVRAS || ltfFolha == LTF_CANAIS) && n == 1) {
    float yy = topo - alvo + lh + 16.0f;
    ajBloco(TXT_AJ_SUB, ltfFolha == LTF_PALAVRAS ? "Nenhuma palavra ainda."
            : "Nenhum canal ainda. Segure OK num vídeo do LegacyTube e escolha \"Não mostrar este canal\".",
            m.x + 44, yy, m.w - 88, 26.6f, 0.5f, 3);
  }
  gfx_sem_recorte();
  if (ltfFolha == LTF_ABAS && ltfPegou) {
    AjDica d[2] = { { "↑ ↓", "Mover" }, { "OK", "Soltar" } };
    ajDicas(d, 2, m.x + 44, m.y + m.h - 36, m.w - 88, 1);
  } else if (ltfFolha == LTF_ABAS) {
    AjDica d[3] = { { "OK", "Mostrar ou esconder" }, { "Segure OK", "Mover" }, { "Voltar", "Fechar" } };
    ajDicas(d, 3, m.x + 44, m.y + m.h - 36, m.w - 88, 1);
  } else if (ltfFolha == LTF_SB) {
    AjDica d[2] = { { "OK", "Ligar ou desligar" }, { "Voltar", "Fechar" } };
    ajDicas(d, 2, m.x + 44, m.y + m.h - 36, m.w - 88, 1);
  } else {
    AjDica d[2] = { { "OK", ltfFoco == 0 ? "Acrescentar" : "Tirar da lista" }, { "Voltar", "Fechar" } };
    ajDicas(d, 2, m.x + 44, m.y + m.h - 36, m.w - 88, 1);
  }
  if (uxAviso[0]) {
    TxtLinha t = ajTxtC(TXT_AJ_SUB, uxAviso, 1100);
    txt_desenhar_alpha(t, (NV_VTELA_W - t.w) * 0.5f, NV_VTELA_H - 50, 0.8f);
  }
}
