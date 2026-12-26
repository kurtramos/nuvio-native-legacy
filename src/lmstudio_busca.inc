// --- RESULTADOS DA BUSCA, em grupos ------------------------------------------------
// Sua biblioteca, Addons de musica (so nas buscas digitadas, com algum addon
// ligado) e YouTube Music. Uma musica toca do grupo em que foi escolhida
// (lmus_tocar_lista_de). Os addons respondem cada um no seu tempo: enquanto
// isso os lugares deles dizem "Perguntando…", as musicas so entram no fim, e o
// grupo so encolhe quando o foco nao esta abaixo dele — o item em foco nunca
// sai do lugar. Sem addon na busca, a lista de sempre: sem os nomes dos grupos.
enum { BI_LOC = 0, BI_ADN, BI_TODAS, BI_YT };
typedef struct { int tipo, k; GfxRect r; } BuscaItem;     // r na pagina, sem a rolagem
#define BUSCA_LOC 6
#define BUSCA_ADN 60
static BuscaItem buscaIt[BUSCA_LOC + BUSCA_ADN + 1 + 24];
static int buscaItN = 0;
static int buscaFocoT = -1, buscaFocoK = 0;              // -1: o primeiro que houver
static int buscaTodas = 0;                               // "Mostrar todas": so os addons
static int buscaReserva = 0;                             // linhas guardadas para o grupo dos addons
static float buscaAltura = -1.0f;                        // a altura delas na tela (fecha devagar no telefone); -1 = ja no lugar
static Uint32 buscaQuando = 0;
static float buscaVoltaScroll = 0.0f;
static LmaAchado buscaAch[BUSCA_ADN];
static int buscaAchN = 0;
static unsigned buscaAchGer = 0;
static int buscaLocIdx[BUSCA_LOC];

static void buscaComecar(int digitada) {
  int lig = 0;
  lmaddon_resumo(&lig);
  buscaAddons = digitada && lig > 0;
  lmaddon_buscar(buscaAddons ? buscaTxt : "");
  if (legacytube_disponivel()) lmus_lista_pedir(LM_L_HUMOR, "buscarMusica", buscaTxt);
  buscaAtiva = 1; aba = ST_INICIO; zona = ST_Z_CONTEUDO; focoIdx = 0;
  buscaFocoT = -1; buscaFocoK = 0; buscaTodas = 0; buscaScroll = 0.0f;
  buscaReserva = buscaAddons ? (modoCelular() ? 4 : 2) : 0;   // tres e "Mostrar todas"
  buscaAltura = -1.0f;
  buscaAchN = 0;
}
static void buscaFechar(void) { buscaAtiva = 0; lmaddon_buscar(""); }
// Voltar: das "todas" para os grupos, dos grupos para o Inicio.
static void buscaVoltar(void) {
  if (buscaTodas) { buscaTodas = 0; buscaAltura = -1.0f; buscaScroll = buscaVoltaScroll; buscaFocoT = BI_TODAS; buscaFocoK = 0; focoMudou = 1; }
  else buscaFechar();
}

static void ptBuscaItem(int tipo, int k) {
  buscaFocoT = tipo; buscaFocoK = k;
  if (tipo == BI_LOC) { if (k >= 0 && k < BUSCA_LOC) ptFaixaLib(buscaLocIdx[k], 0); }
  else if (tipo == BI_TODAS) { buscaTodas = 1; buscaAltura = -1.0f; buscaVoltaScroll = buscaScroll; buscaScroll = 0.0f; buscaFocoT = BI_ADN; buscaFocoK = 0; }
  else if (tipo == BI_YT) {
    LtItem v[48];
    int n = lmus_lista_itens(LM_L_HUMOR, v, 48);
    if (k >= 0 && k < n) { lmus_tocar_lista_de(v, n, k, buscaAddons ? LMA_YT : ""); irParaAba(ST_TOCANDO); }
  } else if (k >= 0 && k < buscaAchN) {
    LtItem v[LM_FILA_MAX];
    int ini = k >= LM_FILA_MAX ? k - LM_FILA_MAX + 1 : 0, n = 0;
    for (int i = ini; i < buscaAchN && n < LM_FILA_MAX; i++) v[n++] = buscaAch[i].it;
    lmus_tocar_lista_de(v, n, k - ini, buscaAch[k].chave);
    irParaAba(ST_TOCANDO);
  }
}

static int buscaEmFoco(int tipo, int k) { return zona == ST_Z_CONTEUDO && buscaFocoT == tipo && buscaFocoK == k; }
static void buscaPor(int tipo, int k, GfxRect r) {
  if (buscaItN < (int)(sizeof buscaIt / sizeof *buscaIt)) buscaIt[buscaItN++] = (BuscaItem){ tipo, k, r };
}

static float buscaGrupo(const char *icone, const char *t, float x, float y, float dy) {
  TxtLinha l = txt_linha(TXT_G26B, t, 236, 246, 242, 255);
  const float *ac = palAtual.acento;
  gfx_icone((GfxRect){ x, y + dy + ((float)l.h - 29.0f) * 0.5f, 29.0f, 29.0f }, icone, ac[0], ac[1], ac[2], 1.0f);
  txt_desenhar(l, x + 44.0f, y + dy);
  return y + (float)l.h + 14.0f;
}

// Uma musica: capa, titulo e artista, o selo e de onde ela vem. No telefone o
// selo e a origem ficam um sobre o outro.
static void buscaMusica(GfxRect r, const char *capa, const char *tit, const char *art, const char *selo,
                        const char *fonte, const char *iconeFonte, int mais, int foc) {
  const float *ac = palAtual.acento;
  float ad = r.h - (modoCelular() ? 20.0f : 20.0f), dir = r.x + r.w - 18.0f, h1 = altTxt(TXT_G21B), h2 = altTxt(TXT_CAPTION);
  float tx = r.x + 12.0f + ad + 20.0f, ty = r.y + (r.h - h1 - h2 - 2.0f) * 0.5f, limT = dir, limA = dir, wf = 0.0f, ld = 32.0f;
  char m[16] = "";
  if (foc) brilhoAtras(r, 0.24f, 16.0f, palAtual.brilho[0], palAtual.brilho[1], palAtual.brilho[2], 0.45f);
  gfx_cor(r, 0.24f, 0.86f, 1.0f, 0.94f, foc ? 0.17f : 0.06f);
  gfx_anel(r, 0.24f, 1.2f, 1, 1, 1, 0.07f);
  if (foc) gfx_anel_fora(r, 0.24f, 4.0f, 4.0f, 1, 1, 1, 0.98f);
  desenharCapa((GfxRect){ r.x + 12.0f, r.y + (r.h - ad) * 0.5f, ad, ad }, 0.18f, capa, 0);
  if (mais > 0) snprintf(m, sizeof m, "+%d", mais);
  if (fonte) {
    float maxF = modoCelular() ? r.w * 0.40f : 236.0f;
    TxtLinha lm = txt_linha(TXT_CAPTION, m[0] ? m : " ", 169, 198, 188, 235);
    TxtLinha lf = txt_linha_corta_cru(TXT_CAPTION, fonte, 207, 231, 221, 240, maxF - ld - 10.0f - (m[0] ? (float)lm.w + 8.0f : 0.0f));
    float cy, x;
    wf = ld + 10.0f + (float)lf.w + (m[0] ? (float)lm.w + 8.0f : 0.0f);
    if (modoCelular()) { cy = ty + h1 + 2.0f + h2 * 0.5f; x = dir - wf; limA = x - 14.0f; }
    else { cy = r.y + r.h * 0.5f; x = dir - maxF; limT = limA = x - 18.0f; }
    { GfxRect q = { x, cy - ld * 0.5f, ld, ld };
      if (iconeFonte) gfx_icone((GfxRect){ q.x + 2.0f, q.y + 2.0f, ld - 4.0f, ld - 4.0f }, iconeFonte, 0.81f, 0.91f, 0.87f, 0.95f);
      else lmaddon_ladrilho(q, fonte, 1.0f); }
    txt_desenhar(lf, x + ld + 10.0f, cy - (float)lf.h * 0.5f);
    if (m[0]) txt_desenhar(lm, x + ld + 18.0f + (float)lf.w, cy - (float)lm.h * 0.5f); }
  if (selo && selo[0]) {
    TxtLinha s = txt_linha(TXT_G18M, selo, 7, 21, 19, 255);
    float sw = (float)s.w + 22.0f, sh = (float)s.h + 10.0f;
    float sx = (modoCelular() ? dir : limT) - sw, sy = modoCelular() ? ty + h1 * 0.5f - sh * 0.5f : r.y + (r.h - sh) * 0.5f;
    gfx_cor((GfxRect){ sx, sy, sw, sh }, 0.28f, ac[0], ac[1], ac[2], 0.96f);
    txt_desenhar(s, sx + 11.0f, sy + 5.0f);
    limT = sx - 14.0f;
    if (!modoCelular()) limA = limT;
  }
  dTxtLim(TXT_G21B, tit, tx, ty, fmaxf(60.0f, limT - tx), 240, 250, 246, 255);
  dTxtLim(TXT_CAPTION, art, tx, ty + h1 + 2.0f, fmaxf(60.0f, limA - tx), 169, 198, 188, 235);
}

static const char *buscaFonteLoc(const LmsFaixa *f, char *buf, size_t n, const char **ic) {
  *ic = f->origem == LMS_FONT_USB ? "aj_memory-stick" : f->origem == LMS_FONT_SERV ? "aj_server" : "aj_smartphone";
  if (f->origem == LMS_FONT_SERV) {
    LmsServidorCfg c;
    lmstudio_lib_servidor_obter(&c);
    snprintf(buf, n, "%s", c.nome[0] ? nomeOrigem(c.nome) : i18n("Meu servidor"));
  } else snprintf(buf, n, "%s", f->origem == LMS_FONT_USB ? "USB" : i18n("Este aparelho"));
  return buf;
}

static void desenharBusca(float W, float H, float topo) {
  static LtItem yt[24];
  int cel = modoCelular(), cols = cel || !buscaAddons ? 1 : 2, nYt, est, falta, nLoc = 0;
  float lx = x0(), larg = W - lx - (cel ? lx : 48.0f), gap = cel ? 14.0f : 18.0f;
  float rowH = cel ? fmaxf(112.0f, toqueMin() * 0.94f) : 90.0f, colW = (larg - gap * (float)(cols - 1)) / (float)cols;
  float pe = cel ? dockCelTopo(H, lmus_tem()) - 12.0f : H - 14.0f, y, dy, y0;   // o fim da pagina passa do mini player
  char tit[220], cbuf[640], fb[96];
  if (cel) rowH = fmaxf(rowH, toqueMin());
  if (!buscaAddons) { rowH = fmaxf(altTxt(TXT_G21B) + altTxt(TXT_CAPTION) + 24.0f, toqueMin()); gap = 8.0f; }

  // O titulo e Limpar ficam; os grupos rolam por baixo.
  snprintf(tit, sizeof tit, "%s: %s", i18n("Resultados"), buscaTxt);
  { float hP = fmaxf(54.0f, toqueMin()), limW = largPilula("aj_x", i18n("Limpar"), hP);
    float tecW = cel || buscaTodas ? 0.0f : largTxt(TXT_G18M, i18n("Voltar")) + 26.0f;   // na TV, a tecla que faz o mesmo
    GfxRect p = { lx + larg - limW - (tecW > 0.0f ? tecW : 0.0f), topo, limW + tecW, hP };
    TxtLinha tl = txt_linha_corta(cel ? TXT_G26B : TXT_G30B, tit, 245, 248, 250, 255, larg - p.w - 24.0f);
    txt_desenhar(tl, lx, topo + (hP - (float)tl.h) * 0.5f);
    if (tecW <= 0.0f) desenharPilulaIc(p, "aj_x", i18n("Limpar"), 0, 0, ptLimparBusca, 0, 0);
    else {
      float claro[3], is = fminf(hP * 0.46f, 30.0f);
      GfxRect q = { p.x + p.w - tecW - 10.0f, topo + (hP - 38.0f) * 0.5f, tecW, 38.0f };
      TxtLinha l, t = txt_linha(TXT_G18M, i18n("Voltar"), 246, 250, 249, 255);
      tomClaro(0.35f, claro);
      l = txt_linha(TXT_BODY, i18n("Limpar"), c255(claro[0]), c255(claro[1]), c255(claro[2]), 255);
      desenharPilulaIc(p, NULL, NULL, 0, 0, ptLimparBusca, 0, 0);
      gfx_icone((GfxRect){ p.x + 22.0f, topo + (hP - is) * 0.5f, is, is }, "aj_x", claro[0], claro[1], claro[2], 1.0f);
      txt_desenhar(l, p.x + 32.0f + is, topo + (hP - (float)l.h) * 0.5f);
      gfx_cor(q, 0.28f, 1, 1, 1, 0.12f); gfx_anel(q, 0.28f, 1.2f, 1, 1, 1, 0.16f);
      txt_desenhar(t, q.x + (q.w - (float)t.w) * 0.5f, q.y + (q.h - (float)t.h) * 0.5f);
    }
    y0 = topo + hP + 14.0f; }

  nYt = legacytube_disponivel() ? lmus_lista_itens(LM_L_HUMOR, yt, 24) : 0;
  est = legacytube_disponivel() ? lmus_lista_estado(LM_L_HUMOR) : LT_PRONTO;
  falta = buscaAddons ? lmaddon_buscando() : 0;
  { unsigned g = lmaddon_busca_geracao();
    if (buscaAddons && g != buscaAchGer) { buscaAchN = lmaddon_achados(buscaAch, BUSCA_ADN); buscaAchGer = g; } }
  atualizarLibCache();
  buscaItN = 0;
  dy = -buscaScroll;
  y = y0;
  gfx_recorte(0, y0 - 8.0f, W, H - y0 + 8.0f);
  #define NA_TELA(r) ((r).y + dy + (r).h > y0 - 8.0f && (r).y + dy < H)
  #define TOQUE(r, t, k) do { GfxRect q_ = { (r).x, (r).y + dy, (r).w, (r).h }; \
    if (q_.y < y0) { q_.h -= y0 - q_.y; q_.y = y0; } \
    if (q_.y + q_.h > pe) q_.h = pe - q_.y; \
    if (q_.h > 8.0f) ponteiro_alvo(q_.x, q_.y, q_.w, q_.h, NULL, ptBuscaItem, t, k); } while (0)

  // Sua biblioteca
  if (!buscaTodas) {
    // Milhares de faixas: so procura de novo quando o texto ou a biblioteca muda.
    static char locTxt[sizeof buscaTxt]; static unsigned locVer; static int locN;
    if (locVer != libCacheVer || strcmp(locTxt, buscaTxt)) {
      locVer = libCacheVer; snprintf(locTxt, sizeof locTxt, "%s", buscaTxt); locN = 0;
      for (int i = 0; i < libCacheN && locN < BUSCA_LOC; i++)
        if (contemSemCaixa(libCache[i].titulo, buscaTxt) || contemSemCaixa(libCache[i].artista, buscaTxt) ||
            contemSemCaixa(libCache[i].album, buscaTxt)) buscaLocIdx[locN++] = i;
    }
    nLoc = buscaAddons || locN < 5 ? locN : 5;
    if (nLoc) {
      if (buscaAddons) y = buscaGrupo("aj_library", i18n("Sua biblioteca"), lx, y, dy);
      for (int k = 0; k < nLoc; k++) {
        const LmsFaixa *f = &libCache[buscaLocIdx[k]];
        GfxRect r = { lx + (float)(k % cols) * (colW + gap), y + (float)(k / cols) * (rowH + gap), colW, rowH };
        buscaPor(BI_LOC, k, r);
        if (NA_TELA(r)) {
          char selo[64]; const char *ic;
          lms_badge_qualidade(f->codec, f->bits, f->hz, f->kbps, 0, 0, selo, sizeof selo);
          buscaFonteLoc(f, fb, sizeof fb, &ic);
          buscaMusica((GfxRect){ r.x, r.y + dy, r.w, r.h }, lmstudio_lib_capa_url(f->id, cbuf, sizeof cbuf) ? cbuf : "",
                      f->titulo, f->artista, buscaAddons ? selo : "", buscaAddons ? fb : NULL, ic, 0, buscaEmFoco(BI_LOC, k));
          TOQUE(r, BI_LOC, k);
        }
      }
      y += (float)((nLoc + cols - 1) / cols) * (rowH + gap) + 10.0f;
    }
  }

  // Addons de musica: tres, e "Mostrar todas" com mais que isso.
  if (buscaAddons) {
    int mostra = buscaTodas ? buscaAchN : buscaAchN > 3 ? 3 : buscaAchN;
    int botao = !buscaTodas && buscaAchN > 3, fant = falta && !buscaTodas ? 3 - mostra : 0;
    int celulas = mostra + botao + (fant > 0 ? fant : 0), linhas = (celulas + cols - 1) / cols;
    float hB = cel ? fmaxf(96.0f, toqueMin()) : rowH;
    y = buscaGrupo("aj_puzzle", i18n("Addons de música"), lx, y, dy);
    if (!celulas) {
      dTxtLim(TXT_BODY, lmaddon_busca_muda() ? i18n("Nenhum dos seus addons respondeu agora.") : i18n("Nenhum dos seus addons tem isto."), lx, y + dy + 8.0f, larg, 185, 205, 198, 230);
      linhas = 1;
    }
    for (int k = 0; k < celulas; k++) {
      int ehB = botao && k == mostra;
      GfxRect r = { lx + (float)(k % cols) * (colW + gap), y + (float)(k / cols) * (rowH + gap), colW, ehB ? hB : rowH };
      GfxRect d = { r.x, r.y + dy, r.w, r.h };
      if (k < mostra || ehB) buscaPor(ehB ? BI_TODAS : BI_ADN, ehB ? 0 : k, r);
      if (!NA_TELA(r)) continue;
      if (k < mostra) {
        const LmaAchado *a = &buscaAch[k];
        buscaMusica(d, a->it.capa, a->it.titulo, a->it.canal, a->selo, a->fonte, NULL, a->mais, buscaEmFoco(BI_ADN, k));
        TOQUE(r, BI_ADN, k);
      } else if (ehB) {
        char t[80];
        int foc = buscaEmFoco(BI_TODAS, 0);
        snprintf(t, sizeof t, i18n("Mostrar as %d músicas"), buscaAchN);
        gfx_cor(d, 0.24f, 0.86f, 1.0f, 0.94f, foc ? 0.17f : 0.03f);
        gfx_anel(d, 0.24f, 1.8f, 0.86f, 1.0f, 0.94f, 0.26f);
        if (foc) gfx_anel_fora(d, 0.24f, 4.0f, 4.0f, 1, 1, 1, 0.98f);
        { TxtLinha l = txt_linha_corta(TXT_G21B, t, 234, 247, 242, 255, d.w - 90.0f);
          float x = d.x + (d.w - (float)l.w - 38.0f) * 0.5f;
          txt_desenhar(l, x, d.y + (d.h - (float)l.h) * 0.5f);
          gfx_icone((GfxRect){ x + (float)l.w + 12.0f, d.y + (d.h - 26.0f) * 0.5f, 26.0f, 26.0f }, "aj_chevron-right", 0.81f, 0.91f, 0.87f, 1.0f); }
        TOQUE(r, BI_TODAS, 0);
      } else {
        float p = animRed() ? 0.5f : 0.5f + 0.5f * sinf((float)SDL_GetTicks() * 0.004f + (float)k);
        gfx_cor(d, 0.24f, 0.86f, 1.0f, 0.94f, 0.03f + 0.03f * p);
        gfx_anel(d, 0.24f, 1.2f, 1, 1, 1, 0.07f);
        TxtLinha l = txt_linha(TXT_BODY, i18n("Perguntando…"), 169, 198, 188, 255);
        txt_desenhar_alpha(l, d.x + 26.0f, d.y + (d.h - (float)l.h) * 0.5f, 0.65f + 0.35f * p);
      }
    }
    // As linhas guardadas so se vao quando todos responderam e ninguem esta
    // abaixo delas: na TV, o foco no YouTube Music; no telefone, a pagina rolada
    // ou um dedo agora mesmo na tela.
    if (!buscaTodas && (linhas > buscaReserva || (!falta && (cel ? buscaScroll < 1.0f && (Uint32)(SDL_GetTicks() - ponteiro_last_motion()) > 600u
                                                                : !buscaEmFoco(BI_YT, buscaFocoK))))) buscaReserva = linhas;
    { float alvoH = (float)(buscaTodas ? linhas : buscaReserva) * (rowH + gap), dt = fminf(0.05f, (float)(Uint32)(SDL_GetTicks() - buscaQuando) / 1000.0f);
      buscaQuando = SDL_GetTicks();
      if (!cel || animRed() || buscaAltura < 0.0f || alvoH > buscaAltura || buscaAltura - alvoH < 1.0f) buscaAltura = alvoH;
      else buscaAltura += (alvoH - buscaAltura) * fminf(1.0f, dt * 9.0f);
      y += buscaAltura + 10.0f; }
  }

  // YouTube Music
  if (!buscaTodas) {
    int cy = cel ? 2 : 6;
    float g = cel ? 28.0f : 39.0f, cw, rot = alturaRotulosCartao();
    if (cel) g = 20.0f;
    cw = (larg - g * (float)(cy - 1)) / (float)cy;
    // Deitado, duas por linha dariam uma capa mais alta do que se ve de uma vez.
    for (float cabe = dockCelTopo(H, 1) - 12.0f - y0; cel && cy < 8 && cw + rot > cabe; cw = (larg - g * (float)(cy - 1)) / (float)cy) cy++;
    if (buscaAddons && (nYt || est == LT_CARREGANDO || est == LT_ERRO)) y = buscaGrupo("aj_music", "YouTube Music", lx, y, dy);
    if (!nYt && est == LT_CARREGANDO) { dTxt(TXT_BODY, i18n("Buscando músicas..."), lx, y + dy + 8.0f, 195, 210, 205, 230); y += 60.0f; }
    for (int i = 0; i < nYt; i++) {
      GfxRect r = { lx + (float)(i % cy) * (cw + g), y + (float)(i / cy) * (cw + rot + 22.0f), cw, cw + rot };
      buscaPor(BI_YT, i, r);
      if (!NA_TELA(r)) continue;
      cartaoArte((GfxRect){ r.x, r.y + dy, cw, cw }, yt[i].capa, yt[i].titulo, yt[i].canal, NULL, buscaEmFoco(BI_YT, i));
      TOQUE(r, BI_YT, i);
    }
    y += (float)((nYt + cy - 1) / cy) * (cw + rot + 22.0f);
    // Sem rede (ou o YouTube recusou) nao e "nenhum resultado".
    if (!nYt && est == LT_ERRO) {
      char t[200];
      snprintf(t, sizeof t, i18n("Não deu para carregar: %s"), "YouTube Music");
      dTxtLim(TXT_BODY, t, lx, y + dy + 12.0f, larg, 185, 198, 195, 230);
      y += 60.0f;
    } else if (!nLoc && !nYt && !buscaAddons && est != LT_CARREGANDO)
      dTxt(TXT_BODY, i18n("Nenhum resultado encontrado."), lx, y + dy + 12.0f, 185, 198, 195, 230);
  }
  #undef NA_TELA
  #undef TOQUE
  gfx_sem_recorte();

  buscaMaxScroll = fmaxf(0.0f, y - pe);
  if (buscaFocoT < 0 && buscaItN) { buscaFocoT = buscaIt[0].tipo; buscaFocoK = buscaIt[0].k; }
  if (focoMudou) {
    focoMudou = 0;
    for (int i = 0; i < buscaItN; i++) if (buscaIt[i].tipo == buscaFocoT && buscaIt[i].k == buscaFocoK) {
      GfxRect r = buscaIt[i].r;
      if (!i || r.y - y0 < 60.0f) buscaScroll = 0.0f;
      else if (r.y - buscaScroll < y0 + 70.0f) buscaScroll = r.y - y0 - 70.0f;      // com o nome do grupo a vista
      else if (r.y + r.h - buscaScroll > pe - 12.0f) buscaScroll = r.y + r.h - pe + 12.0f;
    }
  }
  if (buscaScroll > buscaMaxScroll) buscaScroll = buscaMaxScroll;
  if (buscaScroll < 0.0f) buscaScroll = 0.0f;
}

static void buscaTecla(SDL_Keycode k) {
  const BuscaItem *a = NULL, *m = NULL;
  float best = 1e9f;
  for (int i = 0; i < buscaItN; i++) if (buscaIt[i].tipo == buscaFocoT && buscaIt[i].k == buscaFocoK) a = &buscaIt[i];
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { if (a) ptBuscaItem(a->tipo, a->k); return; }
  if (!a && buscaItN && k != SDLK_UP) m = &buscaIt[0];
  for (int i = 0; a && i < buscaItN; i++) {
    const BuscaItem *b = &buscaIt[i];
    float dx = (b->r.x + b->r.w * 0.5f) - (a->r.x + a->r.w * 0.5f), dl = b->r.y - a->r.y, n;
    if (k == SDLK_UP || k == SDLK_DOWN) {
      if (k == SDLK_UP ? dl > -8.0f : dl < 8.0f) continue;
      n = fabsf(dl) * 100.0f + fabsf(b->r.x - a->r.x);     // a linha mais perto, a mesma coluna
    } else if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      if (fabsf(dl) > 8.0f || (k == SDLK_LEFT ? dx > -8.0f : dx < 8.0f)) continue;
      n = fabsf(dx);
    } else return;
    if (n < best) { best = n; m = b; }
  }
  if (m) { buscaFocoT = m->tipo; buscaFocoK = m->k; focoMudou = 1; }
  else if (k == SDLK_UP) { zona = ST_Z_TOPO; cursorTopo = 5; }
}
