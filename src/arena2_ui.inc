// LEGACY ARENA 2 (step 7): Pagina da Liga, PH Sports (EPG + API-Sports + YouTube
// live + Facebook QR/intent + Pilipinas Live), Fim de semana de corrida e Card de
// lutas. Incluido em arena_ui.inc.

static void arAbrirPaginaLiga(int ligaIdx) {
  if (ligaIdx < 0 || ligaIdx >= ar_ligas_n()) return;
  arLigaPagIdx = ligaIdx;
  arLigaPagAba = 0;
  arLigaPagDia = 0;
  arLigaPagZona = 2;
  arFocoModal = 0;
  arRolarModal = 0.0f;
  arLivreModal = 0;
  arNLigaPagJogos = 0;
  arLigaPagCarreg = 1;
  arModal = AR_MOD_LIGA;
  arena_pedir_liga_dia(ligaIdx, 0);
  arena_pedir_classif(ligaIdx);
  arena_pedir_times(ligaIdx);
  arProxCopia = 0;
}

static void arAbrirMulti(const ArJogo *j) {
  if (!j) return;
  arMultiJogo = *j;
  arMultiTem = 0;
  arMultiCarreg = 1;
  memset(&arMultiCanal, 0, sizeof arMultiCanal);
  arena_casar_canal(j, &arMultiCanal);
  arena_pedir_multi(j->ligaIdx, j->id);
  arModal = AR_MOD_MULTI;
  arFocoModal = 0;
  arRolarModal = 0.0f;
  arLivreModal = 0;
  arProxCopia = 0;
}

static void arAbrirPhWatch(const ArJogo *j) {
  if (!j) return;
  arPhWatchJogo = *j;
  memset(&arPhCanal, 0, sizeof arPhCanal);
  arena_casar_canal(j, &arPhCanal);
  arModal = AR_MOD_PH_WATCH;
  arFocoModal = 0;
  arRolarModal = 0.0f;
  arLivreModal = 0;
}

static void arTocarYtVivo(const char *ligaSlug) {
  ArPhFonte f;
  if (!legacytube_disponivel()) {
    ilha_avisar("arena", ILHA_INFO, "aj_play", i18n("Disponível no Android."), 2600u, 0);
    return;
  }
  if (!arena_ph_fonte_liga(ligaSlug, &f) || !f.ytCanais[0]) {
    ilha_avisar("arena", ILHA_INFO, "aj_play", i18n("Nenhuma transmissão ao vivo no YouTube agora."), 2800u, 0);
    return;
  }
  arEsperandoYtVivo = 1;
  legacytube_canal_vivo(f.ytCanais);
  ilha_avisar("arena", ILHA_INFO, "aj_play", i18n("Procurando transmissão ao vivo no YouTube…"), 2600u, 0);
}

static void arAbrirFacebook(const char *ligaSlug) {
  ArPhFonte f;
  if (!arena_ph_fonte_liga(ligaSlug, &f) || !f.fbUrl[0]) return;
  if (celular()) {
    arena_abrir_url_externa(f.fbUrl);
    return;
  }
  // Na TV: se o app do Facebook estiver instalado, abre; senao mostra o QR.
  if (arena_app_instalado("com.facebook.katana")) {
    arena_abrir_url_externa(f.fbUrl);
    return;
  }
  snprintf(arFbQrUrl, sizeof arFbQrUrl, "%s", f.fbUrl);
  arModal = AR_MOD_FB_QR;
}

static int arTemPilipinasLive(void) {
  if (arPilipinasInst < 0) arPilipinasInst = arena_app_instalado("com.cignal.pilipinaslive");
  return arPilipinasInst;
}

static void arAbrirPilipinasLive(void) {
  arena_abrir_app("com.cignal.pilipinaslive");
}

// Coleta os chips de liga para Ao vivo / Agenda: indice 0 = "Todas as ligas N",
// demais = ligas com jogos na aba. Devolve o numero de chips.
static int arMontarChipsLigas(int *ligaIds, int *conts, int max) {
  int i, k, n = 0, tot = 0;
  if (max <= 0) return 0;
  ligaIds[0] = -1;
  conts[0] = 0;
  n = 1;
  for (i = 0; i < arNJogos; i++) {
    if (arAba == AR_ABA_VIVO && arJogos[i].estado != AR_ST_VIVO) continue;
    tot++;
    for (k = 1; k < n; k++) if (ligaIds[k] == arJogos[i].ligaIdx) { conts[k]++; break; }
    if (k == n && n < max) {
      ligaIds[n] = arJogos[i].ligaIdx;
      conts[n] = 1;
      n++;
    }
  }
  conts[0] = tot;
  return n;
}

static void arFcChip(int i, int b) { (void)b; arZona = AR_ZONA_CHIPS; arFocoChip = i; }
static void arAtChip(int i, int ligaId) {
  (void)i;
  if (ligaId == -2) {
    // Alterna "Mostrar todas as ligas"
    ajustes_arena_todas_ligas_alternar();
    arena_pedir_dia(arAba == AR_ABA_AGENDA ? arDia : 0);
    return;
  }
  if (arAba == AR_ABA_PH) {
    arPhFiltro = ligaId;
  } else {
    arFiltroLiga = ligaId;
  }
  arFocoLista = 0; arRolarY = 0.0f; arLivreY = 0;
}

static void arAtAbrirLiga(int l, int b) { (void)b; arAbrirPaginaLiga(l); }

// --- Pagina da Liga (AR_MOD_LIGA, mockup TV-League-page-NBA.png) ---------------
static void arAtLigaPagAba(int a, int b) {
  (void)b;
  arLigaPagAba = a;
  arFocoModal = 0; arRolarModal = 0.0f; arLivreModal = 0;
  if (a == 1) arena_pedir_classif(arLigaPagIdx);
  if (a == 2) arena_pedir_times(arLigaPagIdx);
}
static void arAtLigaPagDia(int d, int b) {
  (void)b;
  arLigaPagDia = d;
  arFocoModal = 0; arRolarModal = 0.0f; arLivreModal = 0;
  arNLigaPagJogos = 0; arLigaPagCarreg = 1;
  arena_pedir_liga_dia(arLigaPagIdx, d);
  arProxCopia = 0;
}
static void arAtLigaPagFav(int a, int b) {
  (void)a; (void)b;
  arena_liga_favorita_alternar(arLigaPagIdx);
  arena_pedir_liga(arLigaPagIdx);
}
static void arAtLigaPagJogo(int idx, int b) {
  (void)b;
  if (idx >= 0 && idx < arNLigaPagJogos) {
    const ArJogo *g = &arLigaPagJogos[idx];
    if (g->tipoEvento == AR_EV_CORRIDA || g->tipoEvento == AR_EV_LUTA) arAbrirMulti(g);
    else arAbrirCentral(g);
  }
}
static void arAtLigaPagTime(int idx, int b) {
  ArTime tms[AR_MAX_TIMES_LIGA];
  int nt = arena_times(arLigaPagIdx, tms, AR_MAX_TIMES_LIGA, NULL);
  (void)b;
  if (idx >= 0 && idx < nt) {
    ArSeguido s;
    memset(&s, 0, sizeof s);
    ar_chave_time(arLigaPagIdx, tms[idx].id[0] ? tms[idx].id : tms[idx].nome, s.chave, sizeof s.chave);
    snprintf(s.nome, sizeof s.nome, "%s", tms[idx].nome);
    snprintf(s.sigla, sizeof s.sigla, "%s", tms[idx].sigla);
    s.ligaIdx = arLigaPagIdx;
    arAbrirTimeHub(&s);
  }
}

static int arTeclaLigaPag(SDL_Keycode k, int voltar, int ok) {
  if (voltar) { arModal = AR_MOD_NADA; return 1; }
  if (arLigaPagZona == 0) {
    // Cabecalho: 0 = < Ligas, 1 = Favorita
    if (k == SDLK_LEFT && arFocoModal > 0) arFocoModal = 0;
    else if (k == SDLK_RIGHT && arFocoModal < 1) arFocoModal = 1;
    else if (k == SDLK_DOWN) { arLigaPagZona = 1; arFocoModal = arLigaPagAba; }
    else if (ok) {
      if (arFocoModal == 0) arModal = AR_MOD_NADA;
      else arAtLigaPagFav(0, 0);
    }
    return 1;
  }
  if (arLigaPagZona == 1) {
    // Sub-abas: 0=Jogos, 1=Classificacao, 2=Times, [3=Ontem, 4=Hoje, 5=Amanha]
    int maxSub = (arLigaPagAba == 0) ? 5 : 2;
    if (k == SDLK_LEFT && arFocoModal > 0) arFocoModal--;
    else if (k == SDLK_RIGHT && arFocoModal < maxSub) arFocoModal++;
    else if (k == SDLK_UP) { arLigaPagZona = 0; arFocoModal = 1; }
    else if (k == SDLK_DOWN) { arLigaPagZona = 2; arFocoModal = 0; }
    else if (ok) {
      if (arFocoModal <= 2) arAtLigaPagAba(arFocoModal, 0);
      else arAtLigaPagDia(arFocoModal - 4, 0);   // 3->-1, 4->0, 5->+1
    }
    return 1;
  }
  // Zona 2: conteudo da sub-aba
  if (arLigaPagAba == 0) {
    int n = arNLigaPagJogos;
    if (arFocoModal >= n) arFocoModal = n > 0 ? n - 1 : 0;
    if (k == SDLK_UP) { if (arFocoModal > 0) arFocoModal--; else { arLigaPagZona = 1; arFocoModal = 0; } }
    else if (k == SDLK_DOWN && arFocoModal + 1 < n) arFocoModal++;
    else if (k == SDLK_LEFT && arLigaPagDia > -1) arAtLigaPagDia(arLigaPagDia - 1, 0);
    else if (k == SDLK_RIGHT && arLigaPagDia < 1) arAtLigaPagDia(arLigaPagDia + 1, 0);
    else if (ok && n > 0) arAtLigaPagJogo(arFocoModal, 0);
  } else if (arLigaPagAba == 1) {
    ArClassif cl[AR_MAX_CLASSIF];
    int nc = arena_classif(arLigaPagIdx, cl, AR_MAX_CLASSIF, NULL);
    if (arFocoModal >= nc) arFocoModal = nc > 0 ? nc - 1 : 0;
    if (k == SDLK_UP) { if (arFocoModal > 0) arFocoModal--; else { arLigaPagZona = 1; arFocoModal = 1; } }
    else if (k == SDLK_DOWN && arFocoModal + 1 < nc) arFocoModal++;
  } else {
    ArTime tms[AR_MAX_TIMES_LIGA];
    int nt = arena_times(arLigaPagIdx, tms, AR_MAX_TIMES_LIGA, NULL), cols = arEmpilhado() ? 1 : 2;
    if (arFocoModal >= nt) arFocoModal = nt > 0 ? nt - 1 : 0;
    if (k == SDLK_UP) { if (arFocoModal >= cols) arFocoModal -= cols; else { arLigaPagZona = 1; arFocoModal = 2; } }
    else if (k == SDLK_DOWN) { if (arFocoModal + cols < nt) arFocoModal += cols; else if (arFocoModal + 1 < nt) arFocoModal = nt - 1; }
    else if (k == SDLK_LEFT && cols > 1 && (arFocoModal % cols) > 0) arFocoModal--;
    else if (k == SDLK_RIGHT && cols > 1 && (arFocoModal % cols) + 1 < cols && arFocoModal + 1 < nt) arFocoModal++;
    else if (ok && nt > 0) arAtLigaPagTime(arFocoModal, 0);
  }
  return 1;
}

static void arDesenharModalLiga(GfxRect m, GfxRect clip, Uint32 agora) {
  const ArLigaInfo *li = ar_liga_info(arLigaPagIdx);
  int fav = arena_liga_favorita(arLigaPagIdx);
  int emp = arEmpilhado(), esc = ajustes_arena_esconder_placar();
  float y = m.y + 24.0f, bh = chipH(), sr, sg, sb;
  int i;
  (void)agora;
  if (!li) return;
  arCorEsporte(li->esp, &sr, &sg, &sb);

  // Cabecalho: < Ligas | badge + nome | ★ Favorita
  {
    char vol[48], favTxt[48];
    float wVol, wFav, bx = m.x + 28.0f;
    int fVol = (arLigaPagZona == 0 && arFocoModal == 0);
    int fFav = (arLigaPagZona == 0 && arFocoModal == 1);
    snprintf(vol, sizeof vol, "< %s", i18n("Ligas"));
    snprintf(favTxt, sizeof favTxt, "%s %s", fav ? "\xe2\x98\x85" : "\xe2\x98\x86", i18n(fav ? "Favorita" : "Favoritar"));
    wVol = botao_largura(vol, NULL, 0);
    wFav = botao_largura(favTxt, NULL, fav);
    botao_pilula((GfxRect){ bx, y, wVol, bh }, vol, NULL, fVol ? 1.0f : 0.0f, 0, 0, 1.0f);
    alvo((GfxRect){ bx, y, wVol, bh }, clip, NULL, arAtFecharModal, 0, 0);
    bx += wVol + 18.0f;

    // Badge quadrado da liga + titulo
    {
      GfxRect br = { bx, y - 4.0f, bh + 8.0f, bh + 8.0f };
      char sig[8];
      jogos_iniciais(li->nome, sig, sizeof sig);
      gfx_cor(br, 14.0f / br.h, sr, sg, sb, 0.90f);
      {
        TxtLinha ts = txt_linha(TXT_G16B, sig, 255, 255, 255, 255);
        txt_desenhar(ts, br.x + (br.w - ts.w) * 0.5f, br.y + (br.h - ts.h) * 0.5f);
      }
      bx += br.w + 16.0f;
    }
    {
      GfxRect rFav = { m.x + m.w - wFav - 28.0f, y, wFav, bh };
      TxtLinha tn = txt_linha_corta(TXT_AJ_TIT28, li->nome, 248, 250, 252, 255, rFav.x - bx - 16.0f);
      txt_desenhar(tn, bx, y + (bh - tn.h) * 0.5f);
      if (fav) {
        gfx_cor(rFav, 0.5f, 0.96f, 0.78f, 0.22f, 0.96f);
        if (fFav) gfx_anel_fora(rFav, 0.5f, 3.0f, 2.5f, 1.0f, 1.0f, 1.0f, 0.90f);
        {
          TxtLinha tf = txt_linha(TXT_G16B, favTxt, 20, 20, 22, 255);
          txt_desenhar(tf, rFav.x + (rFav.w - tf.w) * 0.5f, rFav.y + (rFav.h - tf.h) * 0.5f);
        }
      } else {
        botao_pilula(rFav, favTxt, NULL, fFav ? 1.0f : 0.0f, 0, 0, 1.0f);
      }
      alvo(rFav, clip, NULL, arAtLigaPagFav, 0, 0);
    }
  }
  y += bh + 20.0f;

  // Sub-abas: Jogos | Classificacao | Times  |  Ontem | Hoje | Amanha
  {
    static const char *const SUBS[3] = { "Jogos", "Classificação", "Times" };
    static const char *const DIAS3[3] = { "Ontem", "Hoje", "Amanhã" };
    float sx = m.x + 28.0f;
    for (i = 0; i < 3; i++) {
      float bw = botao_largura(i18n(SUBS[i]), NULL, arLigaPagAba == i);
      int f = (arLigaPagZona == 1 && arFocoModal == i);
      botao_pilula((GfxRect){ sx, y, bw, bh }, i18n(SUBS[i]), NULL, f ? 1.0f : 0.0f, arLigaPagAba == i, 0, 1.0f);
      alvo((GfxRect){ sx, y, bw, bh }, clip, NULL, arAtLigaPagAba, i, 0);
      sx += bw + 10.0f;
    }
    if (arLigaPagAba == 0) {
      if (emp) { y += bh + 10.0f; sx = m.x + 28.0f; }
      else {
        gfx_cor((GfxRect){ sx + 6.0f, y + 10.0f, 1.0f, bh - 20.0f }, 0.0f, 1.0f, 1.0f, 1.0f, 0.16f);
        sx += 18.0f;
      }
      for (i = 0; i < 3; i++) {
        int d = i - 1;
        float bw = botao_largura(i18n(DIAS3[i]), NULL, arLigaPagDia == d);
        int f = (arLigaPagZona == 1 && arFocoModal == 3 + i);
        botao_pilula((GfxRect){ sx, y, bw, bh }, i18n(DIAS3[i]), NULL, f ? 1.0f : 0.0f, arLigaPagDia == d, 0, 1.0f);
        alvo((GfxRect){ sx, y, bw, bh }, clip, NULL, arAtLigaPagDia, d, 0);
        sx += bw + 10.0f;
      }
    }
  }
  y += bh + 18.0f;

  // Conteudo da sub-aba
  {
    float vistaFim = m.y + m.h - 20.0f;
    if (arLigaPagAba == 0) {
      // TV larga: 60% jogos a esquerda + 38% tabela compacta a direita
      float leftW = emp ? (m.w - 56.0f) : ((m.w - 76.0f) * 0.61f);
      float rightX = m.x + 28.0f + leftW + 20.0f;
      float rightW = m.x + m.w - 28.0f - rightX;
      float lh = 96.0f, passo = lh + 10.0f;
      int n = arNLigaPagJogos;
      if (arLigaPagZona == 2 && n > 0)
        arRolagem(&arRolarModal, arLivreModal, y + arFocoModal * passo, y + arFocoModal * passo + lh,
                  y, vistaFim, y + n * passo + 16.0f);
      else
        arRolagem(&arRolarModal, 1, 0.0f, 0.0f, y, vistaFim, y + n * passo + 16.0f);

      gfx_recorte(m.x + 16.0f, y, leftW + 24.0f, vistaFim - y);
      for (i = 0; i < n; i++) {
        const ArJogo *g = &arLigaPagJogos[i];
        GfxRect r = { m.x + 28.0f, y + i * passo - arRolarModal, leftW, lh };
        GfxRect rclip = { m.x + 16.0f, y, leftW + 24.0f, vistaFim - y };
        int foco = (arLigaPagZona == 2 && arFocoModal == i);
        int vivo = (g->estado == AR_ST_VIVO), fim = (g->estado == AR_ST_FIM);
        char qdo[36], pc[20] = "", pf[20] = "";
        if (r.y + r.h < y || r.y > vistaFim) continue;
        gfx_cor(r, 16.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? 0.14f : 0.05f);
        gfx_anel(r, 16.0f / r.h, foco ? 2.5f : 1.0f, 1.0f, 1.0f, 1.0f, foco ? 0.85f : 0.10f);
        alvo(r, rclip, arFcModal, arAtLigaPagJogo, i, 0);
        if (vivo || fim) {
          ar_mascarar_placar(esc, g->casaPlacar, pc, sizeof pc);
          ar_mascarar_placar(esc, g->foraPlacar, pf, sizeof pf);
          snprintf(qdo, sizeof qdo, "%s", g->relogio[0] ? g->relogio : i18n(vivo ? "AO VIVO" : "Fim de jogo"));
        } else {
          arHoraSo(g->inicio, qdo, sizeof qdo);
        }
        {
          TxtLinha tq = txt_linha_corta(TXT_G16B, qdo, vivo ? 255 : 169, vivo ? 110 : 182, vivo ? 110 : 198, 255, 108.0f);
          txt_desenhar(tq, r.x + 16.0f, r.y + (r.h - tq.h) * 0.5f);
        }
        arDesenharEscudo(r.x + 146.0f, r.y + 28.0f, 30.0f, g->casa, g->casaSigla, g->casaLogo, g->casaCor);
        arDesenharEscudo(r.x + 146.0f, r.y + r.h - 28.0f, 30.0f, g->fora, g->foraSigla, g->foraLogo, g->foraCor);
        {
          TxtLinha ta = txt_linha_corta(TXT_G20M, g->casa, 248, 250, 252, 255, r.w - 280.0f);
          TxtLinha tb = txt_linha_corta(TXT_G20M, g->fora, 212, 222, 234, 255, r.w - 280.0f);
          txt_desenhar(ta, r.x + 170.0f, r.y + 14.0f);
          txt_desenhar(tb, r.x + 170.0f, r.y + r.h - tb.h - 14.0f);
        }
        if (pc[0] || pf[0]) {
          TxtLinha sa = txt_linha(TXT_G23B, pc[0] ? pc : "-", 255, 255, 255, 255);
          TxtLinha sb = txt_linha(TXT_G23B, pf[0] ? pf : "-", 201, 212, 225, 255);
          txt_desenhar(sa, r.x + r.w - sa.w - 20.0f, r.y + 12.0f);
          txt_desenhar(sb, r.x + r.w - sb.w - 20.0f, r.y + r.h - sb.h - 12.0f);
        } else {
          int lemb = arena_lembrete_ativo(g->id, NULL);
          TxtLinha tl = txt_linha(TXT_PG_FIM, i18n(lemb ? "Lembrete ligado" : "Lembrar"),
                                  lemb ? 246 : 169, lemb ? 200 : 182, lemb ? 70 : 198, 255);
          txt_desenhar(tl, r.x + r.w - tl.w - 18.0f, r.y + (r.h - tl.h) * 0.5f);
        }
      }
      if (!n) {
        TxtLinha tv = txt_linha(TXT_G18M, i18n(arLigaPagCarreg ? "Carregando placares da Arena…" : "Nenhum jogo neste dia."), 169, 182, 198, 255);
        txt_desenhar(tv, m.x + 36.0f, y + 18.0f);
      }
      gfx_sem_recorte();

      // Cartao lateral de Classificacao compacta na TV
      if (!emp && rightW > 220.0f) {
        ArClassif cl[AR_MAX_CLASSIF];
        int nc = arena_classif(arLigaPagIdx, cl, 6, NULL);
        GfxRect srCard = { rightX, y, rightW, 380.0f };
        gfx_cor(srCard, 20.0f / srCard.h, 1.0f, 1.0f, 1.0f, 0.045f);
        gfx_anel(srCard, 20.0f / srCard.h, 1.0f, 1.0f, 1.0f, 1.0f, 0.10f);
        {
          TxtLinha th = txt_linha(TXT_G20M, i18n("Classificação"), 248, 250, 252, 255);
          txt_desenhar(th, srCard.x + 18.0f, srCard.y + 16.0f);
          alvo((GfxRect){ srCard.x, srCard.y, srCard.w, 48.0f }, clip, NULL, arAtLigaPagAba, 1, 0);
        }
        for (i = 0; i < nc; i++) {
          float ry = srCard.y + 60.0f + i * 50.0f;
          int seg = arena_segue_time(cl[i].nome);
          char ps[10], rec[24];
          if (seg) gfx_cor((GfxRect){ srCard.x + 10.0f, ry - 4.0f, srCard.w - 20.0f, 44.0f }, 10.0f / 44.0f, 0.35f, 0.24f, 0.65f, 0.36f);
          snprintf(ps, sizeof ps, "%d", cl[i].pos);
          snprintf(rec, sizeof rec, "%d-%d", cl[i].v, cl[i].d);
          {
            TxtLinha tp = txt_linha(TXT_G16B, ps, 169, 182, 198, 255);
            TxtLinha tn = txt_linha_corta(TXT_G18M, cl[i].nome, 248, 250, 252, 255, srCard.w - 130.0f);
            TxtLinha tr = txt_linha(TXT_G16B, rec, 156, 240, 201, 255);
            txt_desenhar(tp, srCard.x + 20.0f, ry + 8.0f);
            txt_desenhar(tn, srCard.x + 54.0f, ry + 6.0f);
            txt_desenhar(tr, srCard.x + srCard.w - tr.w - 18.0f, ry + 8.0f);
          }
        }
        if (!nc) {
          TxtLinha tv = txt_linha_corta(TXT_PG_FIM, i18n("Classificação indisponível para esta liga."), 150, 165, 184, 255, srCard.w - 36.0f);
          txt_desenhar(tv, srCard.x + 18.0f, srCard.y + 72.0f);
        }
      }
    } else if (arLigaPagAba == 1) {
      ArClassif cl[AR_MAX_CLASSIF];
      int carreg = 0, nc = arena_classif(arLigaPagIdx, cl, AR_MAX_CLASSIF, &carreg);
      float lh = 56.0f, passo = lh + 4.0f;
      if (arLigaPagZona == 2 && nc > 0)
        arRolagem(&arRolarModal, arLivreModal, y + arFocoModal * passo, y + arFocoModal * passo + lh,
                  y, vistaFim, y + nc * passo + 16.0f);
      gfx_recorte(m.x + 16.0f, y, m.w - 32.0f, vistaFim - y);
      for (i = 0; i < nc; i++) {
        GfxRect r = { m.x + 28.0f, y + i * passo - arRolarModal, m.w - 56.0f, lh };
        int foco = (arLigaPagZona == 2 && arFocoModal == i);
        char ps[10], ved[24], pts[12];
        if (r.y + r.h < y || r.y > vistaFim) continue;
        gfx_cor(r, 12.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? 0.14f : (i % 2 ? 0.03f : 0.06f));
        if (foco) gfx_anel(r, 12.0f / r.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.72f);
        snprintf(ps, sizeof ps, "%d", cl[i].pos);
        snprintf(ved, sizeof ved, "%d-%d-%d", cl[i].v, cl[i].e, cl[i].d);
        snprintf(pts, sizeof pts, "%d", cl[i].pontos);
        {
          TxtLinha tp = txt_linha(TXT_G18M, ps, i < 4 ? 156 : 190, i < 4 ? 240 : 200, i < 4 ? 201 : 214, 255);
          TxtLinha tn = txt_linha_corta(TXT_G20M, cl[i].nome, 248, 250, 252, 255, r.w - 260.0f);
          TxtLinha tv = txt_linha(TXT_G18M, ved, 185, 198, 214, 255);
          TxtLinha tpt = txt_linha(TXT_G20M, pts, 255, 255, 255, 255);
          txt_desenhar(tp, r.x + 18.0f, r.y + (r.h - tp.h) * 0.5f);
          arDesenharEscudo(r.x + 68.0f, r.y + r.h * 0.5f, 30.0f, cl[i].nome, cl[i].sigla, cl[i].logo, NULL);
          txt_desenhar(tn, r.x + 96.0f, r.y + (r.h - tn.h) * 0.5f);
          txt_desenhar(tv, r.x + r.w - 110.0f - tv.w, r.y + (r.h - tv.h) * 0.5f);
          txt_desenhar(tpt, r.x + r.w - tpt.w - 18.0f, r.y + (r.h - tpt.h) * 0.5f);
        }
      }
      if (!nc) {
        TxtLinha tv = txt_linha(TXT_G18M, i18n(carreg ? "Carregando classificação…" : "Classificação indisponível para esta liga."), 169, 182, 198, 255);
        txt_desenhar(tv, m.x + 36.0f, y + 18.0f);
      }
      gfx_sem_recorte();
    } else {
      ArTime tms[AR_MAX_TIMES_LIGA];
      int carreg = 0, nt = arena_times(arLigaPagIdx, tms, AR_MAX_TIMES_LIGA, &carreg);
      int cols = emp ? 1 : 2;
      float gap = 12.0f, cw = (m.w - 56.0f - gap * (cols - 1)) / (float)cols, ch = 72.0f, passo = ch + gap;
      int lins = (nt + cols - 1) / cols;
      if (arLigaPagZona == 2 && nt > 0)
        arRolagem(&arRolarModal, arLivreModal, y + (arFocoModal / cols) * passo, y + (arFocoModal / cols) * passo + ch,
                  y, vistaFim, y + lins * passo + 16.0f);
      gfx_recorte(m.x + 16.0f, y, m.w - 32.0f, vistaFim - y);
      for (i = 0; i < nt; i++) {
        GfxRect r = { m.x + 28.0f + (i % cols) * (cw + gap), y + (i / cols) * passo - arRolarModal, cw, ch };
        GfxRect rclip = { m.x + 16.0f, y, m.w - 32.0f, vistaFim - y };
        int seg = arena_segue_time(tms[i].nome), foco = (arLigaPagZona == 2 && arFocoModal == i);
        if (r.y + r.h < y || r.y > vistaFim) continue;
        gfx_cor(r, 14.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? 0.16f : (seg ? 0.09f : 0.04f));
        if (foco || seg) gfx_anel(r, 14.0f / r.h, foco ? 2.5f : 1.2f, foco ? 1.0f : 0.24f, foco ? 1.0f : 0.86f, foco ? 1.0f : 0.59f, foco ? 0.85f : 0.45f);
        alvo(r, rclip, arFcModal, arAtLigaPagTime, i, 0);
        arDesenharEscudo(r.x + 36.0f, r.y + r.h * 0.5f, 40.0f, tms[i].nome, tms[i].sigla, tms[i].logo, tms[i].cor);
        {
          TxtLinha tn = txt_linha_corta(TXT_G20M, tms[i].nome, 248, 250, 252, 255, r.w - 92.0f);
          txt_desenhar(tn, r.x + 68.0f, r.y + (r.h - tn.h) * 0.5f);
        }
      }
      if (!nt) {
        TxtLinha tv = txt_linha(TXT_G18M, i18n(carreg ? "Carregando times…" : "Nenhum time listado."), 169, 182, 198, 255);
        txt_desenhar(tv, m.x + 36.0f, y + 18.0f);
      }
      gfx_sem_recorte();
    }
  }
}

// --- Fim de semana de corrida & Card de lutas (AR_MOD_MULTI) -------------------
static void arAtMultiLemb(int a, int b) { (void)a; (void)b; arAvisarLembrete(arena_lembrete_alternar(&arMultiJogo)); }
static void arAtMultiWatch(int a, int b) {
  (void)a; (void)b;
  if (arMultiCanal.valido) { arModal = AR_MOD_NADA; arPedirCanal(&arMultiCanal); }
  else arAbrirLinksDe(-1, &arMultiJogo);
}

static int arTeclaMulti(SDL_Keycode k, int voltar, int ok) {
  if (voltar) { arModal = AR_MOD_NADA; return 1; }
  if (k == SDLK_UP) arRolarModal -= 80.0f;
  else if (k == SDLK_DOWN) arRolarModal += 80.0f;
  else if (k == SDLK_LEFT && arFocoModal > 0) arFocoModal--;
  else if (k == SDLK_RIGHT && arFocoModal < 1) arFocoModal++;
  else if (ok) {
    if (arFocoModal == 0) arAtMultiWatch(0, 0);
    else arAtMultiLemb(0, 0);
  }
  return 1;
}

static void arDesenharModalMulti(GfxRect m, GfxRect clip) {
  int ehCorrida = (arMultiJogo.tipoEvento == AR_EV_CORRIDA);
  int lemb = arena_lembrete_ativo(arMultiJogo.id, NULL);
  float y = m.y + 24.0f, bh = chipH();
  int i;

  // Cabecalho: badge F1/MotoGP/UFC + titulo + botao Lembrar / Assistir
  {
    const char *badge = ehCorrida ? (arMultiJogo.casaSigla[0] ? arMultiJogo.casaSigla : "GP") : arMultiJogo.liga;
    TxtLinha tb = txt_linha(TXT_G16B, badge, 255, 255, 255, 255);
    GfxRect br = { m.x + 28.0f, y + 4.0f, tb.w + 22.0f, 36.0f };
    const char *tit = (arMultiTem && arMultiEv.titulo[0]) ? arMultiEv.titulo :
                      (ehCorrida ? arMultiJogo.casa : (arMultiJogo.rodada[0] ? arMultiJogo.rodada : arMultiJogo.liga));
    gfx_cor(br, 8.0f / br.h, ehCorrida ? 0.90f : 0.85f, 0.14f, 0.18f, 0.96f);
    txt_desenhar(tb, br.x + 11.0f, br.y + (br.h - tb.h) * 0.5f);
    {
      TxtLinha tt = txt_linha_corta(TXT_AJ_TIT28, tit, 248, 250, 252, 255, m.w - br.w - 130.0f);
      txt_desenhar(tt, br.x + br.w + 14.0f, y);
    }
    alvo((GfxRect){ m.x + m.w - 72.0f, y - 6.0f, 52.0f, 52.0f }, clip, NULL, arAtFecharModal, 0, 0);
    gfx_icone((GfxRect){ m.x + m.w - 58.0f, y + 4.0f, 28.0f, 28.0f }, "aj_x", 1.0f, 1.0f, 1.0f, 0.75f);
  }
  y += 46.0f;
  {
    char sub[160];
    snprintf(sub, sizeof sub, "%s%s%s",
             arMultiTem && arMultiEv.subtitulo[0] ? arMultiEv.subtitulo : arMultiJogo.estadio,
             (arMultiJogo.estadio[0] || (arMultiTem && arMultiEv.subtitulo[0])) ? " \xc2\xb7 " : "",
             ehCorrida ? i18n("horários no seu fuso") : i18n("Card de lutas"));
    TxtLinha ts = txt_linha_corta(TXT_G16B, sub, 169, 182, 198, 255, m.w - 64.0f);
    txt_desenhar(ts, m.x + 28.0f, y);
  }
  y += 34.0f;

  // Botoes de acao (Assistir / Lembrar)
  {
    char b0[96];
    const char *b1 = i18n(lemb ? "Lembrete ligado" : (ehCorrida ? "Lembrar corrida" : "Lembrar"));
    float w0, w1;
    if (arMultiCanal.valido) snprintf(b0, sizeof b0, "%s \xc2\xb7 %.20s", i18n("Assistir"), arMultiCanal.nome);
    else snprintf(b0, sizeof b0, "%s", i18n("Ver links"));
    w0 = botao_largura(b0, "play", 1);
    w1 = botao_largura(b1, NULL, 0);
    botao_pilula((GfxRect){ m.x + 28.0f, y, w0, bh }, b0, "play", arFocoModal == 0 ? 1.0f : 0.0f, 1, 0, 1.0f);
    alvo((GfxRect){ m.x + 28.0f, y, w0, bh }, clip, arFcModal, arAtMultiWatch, 0, 0);
    botao_pilula((GfxRect){ m.x + 40.0f + w0, y, w1, bh }, b1, NULL, arFocoModal == 1 ? 1.0f : 0.0f, lemb, 0, 1.0f);
    alvo((GfxRect){ m.x + 40.0f + w0, y, w1, bh }, clip, arFcModal, arAtMultiLemb, 1, 0);
  }
  y += bh + 20.0f;

  // Lista de sessoes (F1/MotoGP) ou lutas (UFC/PFL)
  {
    float vistaFim = m.y + m.h - 20.0f, lh = 66.0f, passo = lh + 8.0f;
    int ns = arMultiTem ? arMultiEv.nSessoes : 0;
    arRolagem(&arRolarModal, 1, 0.0f, 0.0f, y, vistaFim, y + ns * passo + 24.0f);
    gfx_recorte(m.x + 16.0f, y, m.w - 32.0f, vistaFim - y);
    for (i = 0; i < ns; i++) {
      const ArSessao *s = &arMultiEv.sessoes[i];
      GfxRect r = { m.x + 28.0f, y + i * passo - arRolarModal, m.w - 56.0f, lh };
      int vivo = (s->estado == AR_ST_VIVO);
      if (r.y + r.h < y || r.y > vistaFim) continue;
      gfx_cor(r, 14.0f / r.h, vivo ? 0.24f : (s->ehPrincipal ? 0.16f : 1.0f),
              vivo ? 0.08f : (s->ehPrincipal ? 0.09f : 1.0f),
              vivo ? 0.10f : (s->ehPrincipal ? 0.11f : 1.0f),
              vivo || s->ehPrincipal ? 0.85f : 0.045f);
      if (vivo || s->ehPrincipal)
        gfx_anel(r, 14.0f / r.h, vivo ? 2.0f : 1.2f, 1.0f, vivo ? 0.40f : 1.0f, vivo ? 0.40f : 1.0f, vivo ? 0.85f : 0.28f);

      if (ehCorrida) {
        char qdo[36], dir[80];
        arHoraCurta(s->inicio, qdo, sizeof qdo);
        snprintf(dir, sizeof dir, "%s", vivo ? (s->relogio[0] ? s->relogio : i18n("AO VIVO")) : s->fora);
        {
          TxtLinha tq = txt_linha(TXT_G16B, qdo, vivo ? 255 : 169, vivo ? 255 : 182, vivo ? 255 : 198, 255);
          TxtLinha tn = txt_linha_corta(TXT_G20M, s->nome, 248, 250, 252, 255, r.w * 0.45f);
          TxtLinha td = txt_linha_corta(TXT_G18M, dir, vivo ? 156 : 201, vivo ? 240 : 212, vivo ? 201 : 225, 255, r.w * 0.34f);
          txt_desenhar(tq, r.x + 18.0f, r.y + (r.h - tq.h) * 0.5f);
          if (vivo) gfx_cor((GfxRect){ r.x + 178.0f, r.y + r.h * 0.5f - 5.0f, 10.0f, 10.0f }, 0.5f, 1.0f, 0.30f, 0.31f, 0.95f);
          txt_desenhar(tn, r.x + (vivo ? 198.0f : 178.0f), r.y + (r.h - tn.h) * 0.5f);
          if (dir[0]) txt_desenhar(td, r.x + r.w - td.w - 18.0f, r.y + (r.h - td.h) * 0.5f);
        }
      } else {
        // Card de lutas: lutador 1 | peso/vs | lutador 2
        TxtLinha ta = txt_linha_corta(TXT_G20M, s->casa, 248, 250, 252, 255, r.w * 0.38f);
        TxtLinha tb = txt_linha_corta(TXT_G20M, s->fora, 248, 250, 252, 255, r.w * 0.38f);
        const char *meio = s->peso[0] ? s->peso : "VS";
        TxtLinha tm = txt_linha(TXT_PG_FIM, meio, s->ehPrincipal ? 255 : 150, s->ehPrincipal ? 150 : 165, s->ehPrincipal ? 150 : 184, 255);
        txt_desenhar(ta, r.x + 20.0f, r.y + (r.h - ta.h) * 0.5f);
        txt_desenhar(tm, r.x + (r.w - tm.w) * 0.5f, r.y + (r.h - tm.h) * 0.5f);
        txt_desenhar(tb, r.x + r.w - tb.w - 20.0f, r.y + (r.h - tb.h) * 0.5f);
      }
    }
    if (!ns) {
      const char *msg = arMultiCarreg ? i18n("Carregando placares da Arena…")
                                      : (arMultiJogo.somenteAgenda ? i18n("Agenda e resultados via TheSportsDB.")
                                                                   : i18n("Detalhes indisponíveis agora."));
      TxtLinha tv = txt_linha_corta(TXT_G18M, msg, 169, 182, 198, 255, m.w - 72.0f);
      txt_desenhar(tv, m.x + 36.0f, y + 18.0f);
    }
    gfx_sem_recorte();
  }
}

// --- PH Sports (AR_ABA_PH, mockup TV-PH-Sports.png & Phone-PH-game-Watch-options.png) ---
static int arColetarPhJogos(int *idx, int max) {
  int i, n = 0;
  for (i = 0; i < arNJogos && n < max; i++) {
    const ArLigaInfo *li = ar_liga_info(arJogos[i].ligaIdx);
    if (!li || !li->ehPh) continue;
    if (arPhFiltro >= 0 && arJogos[i].ligaIdx != arPhFiltro) continue;
    idx[n++] = i;
  }
  return n;
}

static void arAtPhWatchOpt(int opt, int b) {
  const ArLigaInfo *li = ar_liga_info(arPhWatchJogo.ligaIdx);
  const char *slug = li ? li->liga : "ph.pba";
  (void)b;
  if (opt == 0 && arPhCanal.valido) { arModal = AR_MOD_NADA; arPedirCanal(&arPhCanal); }
  else if (opt == 1) { arModal = AR_MOD_NADA; arTocarYtVivo(slug); }
  else if (opt == 2) { arAbrirFacebook(slug); }
  else if (opt == 3) { arAvisarLembrete(arena_lembrete_alternar(&arPhWatchJogo)); }
  else if (opt == 4) { arAbrirPilipinasLive(); }
}

static void arAtPhHeroBtn(int opt, int jogoIdx) {
  if (jogoIdx >= 0 && jogoIdx < arNJogos) {
    const ArLigaInfo *li = ar_liga_info(arJogos[jogoIdx].ligaIdx);
    const char *slug = li ? li->liga : "ph.pba";
    if (opt == 0 && arPhCanal.valido) arPedirCanal(&arPhCanal);
    else if (opt == 1) arTocarYtVivo(slug);
    else if (opt == 2) arAbrirFacebook(slug);
    else if (opt == 3) arAbrirPilipinasLive();
  } else {
    // Mesmo sem jogo carregado hoje, permite testar YouTube live / Facebook da liga
    const ArLigaInfo *li = arPhFiltro >= 0 ? ar_liga_info(arPhFiltro) : ar_liga_info(ar_liga_por_slug("basketball", "ph.pba"));
    const char *slug = li ? li->liga : "ph.pba";
    if (opt == 1) arTocarYtVivo(slug);
    else if (opt == 2) arAbrirFacebook(slug);
    else if (opt == 3) arAbrirPilipinasLive();
  }
}

static void arAtPhCard(int pos, int jogoIdx) {
  (void)pos;
  if (jogoIdx >= 0 && jogoIdx < arNJogos) {
    if (celular()) arAbrirPhWatch(&arJogos[jogoIdx]);
    else arAvisarLembrete(arena_lembrete_alternar(&arJogos[jogoIdx]));
  }
}

static void arDesenharPhSports(Uint32 agora, float topoY) {
  float x0 = xConteudo(), wTot = xFim() - x0, y = topoY;
  int emp = arEmpilhado(), esc = ajustes_arena_esconder_placar();
  int phIdx[64], nPh = arColetarPhJogos(phIdx, 64);
  int phLigas[8], nPhL = 0, i;
  const char *rot[8];
  char statusApi[128] = "";

  // Chips PH: Todos PH, PBA, MPBL, PVL, UAAP, PFL
  phLigas[nPhL] = -1; rot[nPhL] = i18n("Todos PH"); nPhL++;
  for (i = 0; i < ar_ligas_n() && nPhL < 8; i++) {
    const ArLigaInfo *li = ar_liga_info(i);
    if (li && li->ehPh) { phLigas[nPhL] = i; rot[nPhL] = li->nome; nPhL++; }
  }
  {
    int ativo = 0, foco = (arZona == AR_ZONA_CHIPS) ? arFocoChip : -1;
    float limChips = xFim();
    for (i = 0; i < nPhL; i++) if (phLigas[i] == arPhFiltro) { ativo = i; break; }
    // Status da chave API-Sports a direita dos chips (TV larga)
    if (arena_apisports_tem_chave()) {
      int rest = 0, lim = 100;
      if (arena_apisports_cota(&rest, &lim))
        snprintf(statusApi, sizeof statusApi, i18n("Placares ao vivo · %d de %d chamadas hoje"), rest, lim);
      else
        snprintf(statusApi, sizeof statusApi, "%s", i18n("Placares ao vivo · chave API-Sports"));
    } else {
      snprintf(statusApi, sizeof statusApi, "%s", i18n("Chave API-Sports opcional em Ajustes"));
    }
    if (!emp && statusApi[0]) {
      TxtLinha ts = txt_linha_corta(TXT_PG_FIM, statusApi, arena_apisports_tem_chave() ? 156 : 169,
                                    arena_apisports_tem_chave() ? 240 : 182, arena_apisports_tem_chave() ? 201 : 198, 255, wTot * 0.42f);
      float sx = xFim() - ts.w;
      if (arena_apisports_tem_chave())
        gfx_cor((GfxRect){ sx - 16.0f, y + (chipH() - 8.0f) * 0.5f, 8.0f, 8.0f }, 0.5f, 0.24f, 0.86f, 0.59f, 0.95f);
      txt_desenhar(ts, sx, y + (chipH() - ts.h) * 0.5f);
      alvo((GfxRect){ sx - 20.0f, y, ts.w + 24.0f, chipH() }, (GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, NULL, arAtAjustes, 0, 0);
      limChips = sx - 28.0f;
    }
    arPilulas(AR_FX_CHIPS, x0, y, limChips, nPhL, rot, ativo, foco, foco >= 0 ? foco : ativo, -1, agora, arFcChip, NULL);
    // Re-registra alvos de clique com o ligaIdx real
    {
      float xs = x0 - arRolarX[AR_FX_CHIPS], h = chipH();
      GfxRect clipC = { x0 - 6.0f, y - 8.0f, limChips - x0 + 12.0f, h + 16.0f };
      for (i = 0; i < nPhL; i++) {
        float bw = botao_largura(rot[i], NULL, i == ativo);
        alvo((GfxRect){ xs, y, bw, h }, clipC, arFcChip, arAtChip, i, phLigas[i]);
        xs += bw + 10.0f;
      }
    }
  }
  y += chipH() + 18.0f;

  // Destaque PH + Lista "Hoje nos esportes PH"
  {
    int heroJ = nPh > 0 ? phIdx[0] : -1;
    int temPilipinas = arTemPilipinasLive();
    float leftW = emp ? wTot : (wTot * 0.55f);
    float heroH = emp ? 340.0f : 420.0f;
    float rightX = emp ? x0 : (x0 + leftW + 24.0f);
    float rightW = emp ? wTot : (wTot - leftW - 24.0f);
    float rightY = emp ? (y + heroH + 22.0f) : y;
    GfxRect clip = { x0 - 12.0f, y - 8.0f, wTot + 24.0f, NV_TELA_H - y + 16.0f };

    // Atualiza casamento IPTV do jogo destaque PH quando muda
    if (heroJ >= 0 && strcmp(arJogos[heroJ].id, arPhHeroId) != 0) {
      snprintf(arPhHeroId, sizeof arPhHeroId, "%s", arJogos[heroJ].id);
      arena_casar_canal(&arJogos[heroJ], &arPhCanal);
    }

    gfx_recorte(clip.x, y - 4.0f, clip.w, NV_TELA_H - y + 8.0f);

    // 1. Hero PH Sports
    {
      GfxRect hr = { x0, y - arRolarY, leftW, heroH };
      gfx_cor(hr, 24.0f / hr.h, 0.058f, 0.072f, 0.112f, 0.94f);
      if (!gfx_efeitos_minimos()) {
        gfx_luz_canto(hr, 24.0f / hr.h, hr.w * 0.18f, hr.h * 0.35f, hr.h * 0.90f, 0.92f, 0.22f, 0.24f, 0.22f);
        gfx_luz_canto(hr, 24.0f / hr.h, hr.w * 0.82f, hr.h * 0.35f, hr.h * 0.90f, 0.95f, 0.72f, 0.18f, 0.20f);
      }
      gfx_anel(hr, 24.0f / hr.h, arZona == AR_ZONA_HERO ? 2.5f : 1.5f, 1.0f, 1.0f, 1.0f, arZona == AR_ZONA_HERO ? 0.55f : 0.14f);

      if (heroJ >= 0) {
        const ArJogo *g = &arJogos[heroJ];
        int vivo = (g->estado == AR_ST_VIVO);
        char pc[20], pf[20], pl[48], meta[120];
        ar_mascarar_placar(esc, g->casaPlacar, pc, sizeof pc);
        ar_mascarar_placar(esc, g->foraPlacar, pf, sizeof pf);
        if (g->estado == AR_ST_AGENDADO) arHoraCurta(g->inicio, pl, sizeof pl);
        else snprintf(pl, sizeof pl, "%s \xe2\x80\x93 %s", pc[0] ? pc : "-", pf[0] ? pf : "-");
        snprintf(meta, sizeof meta, "%s%s%s", vivo ? (g->relogio[0] ? g->relogio : i18n("AO VIVO")) : g->liga,
                 vivo ? " \xc2\xb7 " : "", vivo ? g->liga : g->estadio);
        {
          TxtLinha tm = txt_linha_corta(TXT_G16B, meta, vivo ? 255 : 169, vivo ? 110 : 182, vivo ? 110 : 198, 255, hr.w - 56.0f);
          txt_desenhar(tm, hr.x + 24.0f, hr.y + 22.0f);
        }
        {
          float cy = hr.y + 122.0f;
          arDesenharEscudo(hr.x + 62.0f, cy, 68.0f, g->casa, g->casaSigla, g->casaLogo, g->casaCor);
          arDesenharEscudo(hr.x + hr.w - 62.0f, cy, 68.0f, g->fora, g->foraSigla, g->foraLogo, g->foraCor);
          {
            TxtLinha tp = txt_linha(TXT_AJ_TIT28, pl, 255, 255, 255, 255);
            TxtLinha tc = txt_linha_corta(TXT_G20M, g->casa, 248, 250, 252, 255, hr.w * 0.30f);
            TxtLinha tf = txt_linha_corta(TXT_G20M, g->fora, 248, 250, 252, 255, hr.w * 0.30f);
            txt_desenhar(tp, hr.x + (hr.w - tp.w) * 0.5f, cy - tp.h * 0.5f);
            txt_desenhar(tc, hr.x + 24.0f, cy + 44.0f);
            txt_desenhar(tf, hr.x + hr.w - tf.w - 24.0f, cy + 44.0f);
          }
        }
      } else {
        TxtLinha t1 = txt_linha_corta(TXT_G23B, i18n("PH Sports · PBA, MPBL, PVL, UAAP e PFL"), 248, 250, 252, 255, hr.w - 48.0f);
        TxtLinha t2 = txt_linha_corta(TXT_G16B, i18n("Jogos da sua IPTV (One Sports, TV5, PBA Rush) e placares via API-Sports."), 169, 182, 198, 255, hr.w - 48.0f);
        txt_desenhar(t1, hr.x + 24.0f, hr.y + 52.0f);
        txt_desenhar(t2, hr.x + 24.0f, hr.y + 92.0f);
      }

      // Opcoes de assistir no rodape do hero (IPTV, YouTube live, Facebook, Pilipinas Live)
      {
        float by = hr.y + hr.h - 112.0f, bh = 86.0f, gap = 12.0f;
        int nB = 2 + (arPhCanal.valido ? 1 : 0) + (temPilipinas ? 1 : 0);
        float bw = (hr.w - 48.0f - gap * (nB - 1)) / (float)nB;
        float bx = hr.x + 24.0f;
        int bIdx = 0;
        TxtLinha tw = txt_linha(TXT_PG_FIM, i18n("ASSISTIR"), 150, 165, 184, 255);
        txt_desenhar(tw, hr.x + 24.0f, by - 24.0f);

        if (arPhCanal.valido) {
          GfxRect br = { bx, by, bw, bh };
          int f = (arZona == AR_ZONA_HERO && arFocoPhBot == bIdx);
          gfx_cor(br, 14.0f / bh, 0.24f, 0.86f, 0.59f, f ? 0.95f : 0.78f);
          if (f) gfx_anel_fora(br, 14.0f / bh, 3.0f, 2.5f, 1.0f, 1.0f, 1.0f, 0.90f);
          {
            TxtLinha t1 = txt_linha_corta(TXT_G18M, arPhCanal.nome, 10, 18, 16, 255, bw - 20.0f);
            TxtLinha t2 = txt_linha_corta(TXT_PG_FIM, i18n("Sua IPTV"), 18, 36, 28, 255, bw - 20.0f);
            txt_desenhar(t1, br.x + 12.0f, br.y + 18.0f);
            txt_desenhar(t2, br.x + 12.0f, br.y + 46.0f);
          }
          alvo(br, clip, arFcHero, arAtPhHeroBtn, 0, heroJ);
          bx += bw + gap; bIdx++;
        }
        {
          GfxRect br = { bx, by, bw, bh };
          int f = (arZona == AR_ZONA_HERO && arFocoPhBot == bIdx);
          gfx_cor(br, 14.0f / bh, 0.26f, 0.10f, 0.12f, f ? 0.95f : 0.80f);
          if (f) gfx_anel_fora(br, 14.0f / bh, 3.0f, 2.5f, 1.0f, 1.0f, 1.0f, 0.90f);
          {
            TxtLinha t1 = txt_linha_corta(TXT_G18M, i18n("YouTube ao vivo"), 248, 250, 252, 255, bw - 20.0f);
            TxtLinha t2 = txt_linha_corta(TXT_PG_FIM, i18n("Toca no LegacyTube"), 201, 212, 225, 255, bw - 20.0f);
            txt_desenhar(t1, br.x + 12.0f, br.y + 18.0f);
            txt_desenhar(t2, br.x + 12.0f, br.y + 46.0f);
          }
          alvo(br, clip, arFcHero, arAtPhHeroBtn, 1, heroJ);
          bx += bw + gap; bIdx++;
        }
        {
          GfxRect br = { bx, by, bw, bh };
          int f = (arZona == AR_ZONA_HERO && arFocoPhBot == bIdx);
          gfx_cor(br, 14.0f / bh, 0.12f, 0.18f, 0.30f, f ? 0.95f : 0.80f);
          if (f) gfx_anel_fora(br, 14.0f / bh, 3.0f, 2.5f, 1.0f, 1.0f, 1.0f, 0.90f);
          {
            TxtLinha t1 = txt_linha_corta(TXT_G18M, "Facebook", 248, 250, 252, 255, bw - 20.0f);
            TxtLinha t2 = txt_linha_corta(TXT_PG_FIM, i18n(celular() ? "Abrir no app" : "Escaneie com o celular"), 201, 212, 225, 255, bw - 20.0f);
            txt_desenhar(t1, br.x + 12.0f, br.y + 18.0f);
            txt_desenhar(t2, br.x + 12.0f, br.y + 46.0f);
          }
          alvo(br, clip, arFcHero, arAtPhHeroBtn, 2, heroJ);
          bx += bw + gap; bIdx++;
        }
        if (temPilipinas) {
          GfxRect br = { bx, by, bw, bh };
          int f = (arZona == AR_ZONA_HERO && arFocoPhBot == bIdx);
          gfx_cor(br, 14.0f / bh, 0.14f, 0.16f, 0.22f, f ? 0.95f : 0.80f);
          if (f) gfx_anel_fora(br, 14.0f / bh, 3.0f, 2.5f, 1.0f, 1.0f, 1.0f, 0.90f);
          {
            TxtLinha t1 = txt_linha_corta(TXT_G18M, "Pilipinas Live", 248, 250, 252, 255, bw - 20.0f);
            TxtLinha t2 = txt_linha_corta(TXT_PG_FIM, i18n("Abrir no app"), 201, 212, 225, 255, bw - 20.0f);
            txt_desenhar(t1, br.x + 12.0f, br.y + 18.0f);
            txt_desenhar(t2, br.x + 12.0f, br.y + 46.0f);
          }
          alvo(br, clip, arFcHero, arAtPhHeroBtn, 3, heroJ);
        }
      }
    }

    // 2. Lista "Hoje nos esportes PH"
    {
      float ly = rightY - arRolarY;
      TxtLinha th = txt_linha(TXT_G23B, i18n("Hoje nos esportes PH"), 248, 250, 252, 255);
      txt_desenhar(th, rightX, ly);
      ly += 44.0f;
      for (i = 0; i < nPh; i++) {
        const ArJogo *g = &arJogos[phIdx[i]];
        GfxRect r = { rightX, ly + i * 86.0f, rightW, 78.0f };
        int foco = (arZona == AR_ZONA_LISTA && arFocoLista == i);
        int lemb = arena_lembrete_ativo(g->id, NULL);
        char tit[180], qdo[48];
        if (r.y + r.h < y || r.y > NV_TELA_H) continue;
        gfx_cor(r, 14.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? 0.14f : 0.045f);
        if (foco) gfx_anel(r, 14.0f / r.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.80f);
        alvo(r, clip, arFcLista, arAtPhCard, i, phIdx[i]);
        {
          TxtLinha tb = txt_linha(TXT_PG_FIM, g->liga, 16, 20, 24, 255);
          GfxRect br = { r.x + 14.0f, r.y + (r.h - 28.0f) * 0.5f, tb.w + 16.0f, 28.0f };
          gfx_cor(br, 6.0f / br.h, 0.24f, 0.86f, 0.59f, 0.90f);
          txt_desenhar(tb, br.x + 8.0f, br.y + (br.h - tb.h) * 0.5f);
          snprintf(tit, sizeof tit, "%s vs %s", g->casa, g->fora);
          arHoraCurta(g->inicio, qdo, sizeof qdo);
          {
            TxtLinha tt = txt_linha_corta(TXT_G20M, tit, 248, 250, 252, 255, r.w - br.w - 150.0f);
            TxtLinha tq = txt_linha_corta(TXT_PG_FIM, qdo, 169, 182, 198, 255, r.w - br.w - 150.0f);
            TxtLinha tl = txt_linha(TXT_PG_FIM, i18n(lemb ? "Lembrete ligado" : "Lembrar"),
                                    lemb ? 246 : 169, lemb ? 200 : 182, lemb ? 70 : 198, 255);
            txt_desenhar(tt, br.x + br.w + 14.0f, r.y + 14.0f);
            txt_desenhar(tq, br.x + br.w + 14.0f, r.y + 44.0f);
            txt_desenhar(tl, r.x + r.w - tl.w - 16.0f, r.y + (r.h - tl.h) * 0.5f);
          }
        }
      }
      if (!nPh) {
        TxtLinha tv = txt_linha_corta(TXT_G18M, i18n("Nenhum jogo PH encontrado no EPG ou API-Sports agora."), 169, 182, 198, 255, rightW - 20.0f);
        txt_desenhar(tv, rightX, ly + 12.0f);
      }
    }
    gfx_sem_recorte();
  }
}

// --- Phone PH Watch sheet (AR_MOD_PH_WATCH) & TV Facebook QR (AR_MOD_FB_QR) ----
static void arDesenharModalPhWatch(GfxRect m, GfxRect clip) {
  float y = m.y + 28.0f, bh = 86.0f;
  int lemb = arena_lembrete_ativo(arPhWatchJogo.id, NULL);
  int temPil = arTemPilipinasLive();
  TxtLinha tt = txt_linha(TXT_G23B, i18n("Assistir a este jogo"), 248, 250, 252, 255);
  txt_desenhar(tt, m.x + 28.0f, y);
  alvo((GfxRect){ m.x + m.w - 72.0f, y - 6.0f, 52.0f, 52.0f }, clip, NULL, arAtFecharModal, 0, 0);
  gfx_icone((GfxRect){ m.x + m.w - 58.0f, y + 4.0f, 28.0f, 28.0f }, "aj_x", 1.0f, 1.0f, 1.0f, 0.75f);
  y += 56.0f;

  if (arPhCanal.valido) {
    GfxRect r = { m.x + 28.0f, y, m.w - 56.0f, bh };
    gfx_cor(r, 16.0f / bh, 0.24f, 0.86f, 0.59f, 0.94f);
    alvo(r, clip, NULL, arAtPhWatchOpt, 0, 0);
    {
      TxtLinha t1 = txt_linha_corta(TXT_G21B, arPhCanal.nome, 10, 18, 16, 255, r.w - 40.0f);
      TxtLinha t2 = txt_linha(TXT_PG_FIM, i18n("Seu canal de IPTV"), 18, 36, 28, 255);
      txt_desenhar(t1, r.x + 20.0f, r.y + 16.0f);
      txt_desenhar(t2, r.x + 20.0f, r.y + 48.0f);
    }
    y += bh + 12.0f;
  }
  {
    GfxRect r = { m.x + 28.0f, y, m.w - 56.0f, bh };
    gfx_cor(r, 16.0f / bh, 1.0f, 1.0f, 1.0f, 0.08f);
    alvo(r, clip, NULL, arAtPhWatchOpt, 1, 0);
    {
      TxtLinha t1 = txt_linha(TXT_G21B, i18n("YouTube ao vivo"), 248, 250, 252, 255);
      TxtLinha t2 = txt_linha(TXT_PG_FIM, i18n("Toca no LegacyTube"), 169, 182, 198, 255);
      txt_desenhar(t1, r.x + 20.0f, r.y + 16.0f);
      txt_desenhar(t2, r.x + 20.0f, r.y + 48.0f);
    }
    y += bh + 12.0f;
  }
  {
    GfxRect r = { m.x + 28.0f, y, m.w - 56.0f, bh };
    gfx_cor(r, 16.0f / bh, 1.0f, 1.0f, 1.0f, 0.08f);
    alvo(r, clip, NULL, arAtPhWatchOpt, 2, 0);
    {
      TxtLinha t1 = txt_linha(TXT_G21B, "Facebook", 248, 250, 252, 255);
      TxtLinha t2 = txt_linha(TXT_PG_FIM, i18n("Abrir no app"), 169, 182, 198, 255);
      txt_desenhar(t1, r.x + 20.0f, r.y + 16.0f);
      txt_desenhar(t2, r.x + 20.0f, r.y + 48.0f);
    }
    y += bh + 12.0f;
  }
  if (temPil) {
    GfxRect r = { m.x + 28.0f, y, m.w - 56.0f, bh };
    gfx_cor(r, 16.0f / bh, 1.0f, 1.0f, 1.0f, 0.08f);
    alvo(r, clip, NULL, arAtPhWatchOpt, 4, 0);
    {
      TxtLinha t1 = txt_linha(TXT_G21B, "Pilipinas Live", 248, 250, 252, 255);
      TxtLinha t2 = txt_linha(TXT_PG_FIM, i18n("Abrir no app"), 169, 182, 198, 255);
      txt_desenhar(t1, r.x + 20.0f, r.y + 16.0f);
      txt_desenhar(t2, r.x + 20.0f, r.y + 48.0f);
    }
    y += bh + 12.0f;
  }
  {
    GfxRect r = { m.x + 28.0f, y, m.w - 56.0f, bh };
    gfx_cor(r, 16.0f / bh, 1.0f, 1.0f, 1.0f, 0.08f);
    alvo(r, clip, NULL, arAtPhWatchOpt, 3, 0);
    {
      TxtLinha t1 = txt_linha(TXT_G21B, i18n(lemb ? "Lembrete ligado" : "Lembrar"), lemb ? 246 : 248, lemb ? 200 : 250, lemb ? 70 : 252, 255);
      txt_desenhar(t1, r.x + 20.0f, r.y + (r.h - t1.h) * 0.5f);
    }
  }
}

static void arDesenharModalFbQr(void) {
  Qr q;
  float cw = 540.0f, ch = 220.0f;
  GfxRect card = { NV_TELA_W - cw - 48.0f, NV_TELA_H - ch - 48.0f, cw, ch };
  GfxRect tela = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H };
  ponteiro_camada();
  alvo(tela, tela, NULL, arAtFecharModal, 0, 0);
  alvo(card, tela, NULL, NULL, 0, 0);
  gfx_cor(tela, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f);
  gfx_cor(card, 22.0f / ch, 0.97f, 0.98f, 0.99f, 1.0f);

  if (qr_gerar(&q, arFbQrUrl) && q.lado > 0) {
    float qSize = 168.0f, qx = card.x + 26.0f, qy = card.y + (ch - qSize) * 0.5f;
    float cel = qSize / (float)q.lado;
    int ix, iy;
    for (iy = 0; iy < q.lado; iy++) {
      for (ix = 0; ix < q.lado; ix++) {
        if (qr_modulo(&q, ix, iy))
          gfx_cor((GfxRect){ qx + ix * cel, qy + iy * cel, cel + 0.5f, cel + 0.5f }, 0.0f, 0.05f, 0.07f, 0.10f, 1.0f);
      }
    }
  }
  {
    float tx = card.x + 216.0f, tw = card.w - 236.0f;
    TxtLinha t1 = txt_linha_corta(TXT_G21B, i18n("Assistir no Facebook"), 14, 18, 24, 255, tw);
    TxtLinha t2 = txt_linha_corta(TXT_G16B, i18n("Escaneie com o celular para abrir a transmissão ao vivo."), 62, 72, 86, 255, tw);
    TxtLinha t3 = txt_linha_corta(TXT_PG_FIM, i18n("Pressione Voltar para fechar."), 98, 108, 122, 255, tw);
    txt_desenhar(t1, tx, card.y + 42.0f);
    txt_desenhar(t2, tx, card.y + 84.0f);
    txt_desenhar(t3, tx, card.y + 132.0f);
  }
}
