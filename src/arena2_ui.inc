// LEGACY ARENA 2 (step 7): Pagina da Liga, PH Sports (EPG + API-Sports + YouTube
// live + Facebook QR/intent + Pilipinas Live + Editor de fontes), Fim de semana
// de corrida e Card de lutas. Incluido em arena_ui.inc.

static Qr    arFbQrCache;
static char  arFbQrCacheUrl[192];
static int   arMultiMostrarPrelims = 0;
static int   arMultiPrelimsVisivel = 0;
static char  arPilipinasPkg[48];

static void arFecharModal(void) {
  if (arModalPilhaN > 0) {
    arModal = arModalPilha[--arModalPilhaN];
    arFocoModal = 0;
    arRolarModal = 0.0f;
    arLivreModal = 0;
    arLigaPagFocoLemb = 0;
    return;
  }
  arModal = AR_MOD_NADA;
}

static void arAbrirPaginaLiga(int ligaIdx) {
  if (ligaIdx < 0 || ligaIdx >= ar_ligas_n()) return;
  arModalPilhaN = 0;
  arLigaPagIdx = ligaIdx;
  arLigaPagAba = 0;
  arLigaPagDia = 0;
  arLigaPagZona = 2;
  arLigaPagFocoLemb = 0;
  arFocoModal = 0;
  arRolarModal = 0.0f;
  arLivreModal = 0;
  arNLigaPagJogos = 0;
  arLigaPagCarreg = 1;
  arNLigaPagClassif = 0;
  arLigaPagClassifCarreg = 1;
  arNLigaPagTimes = 0;
  arLigaPagTimesCarreg = 1;
  arModal = AR_MOD_LIGA;
  arena_pedir_liga_dia(ligaIdx, 0);
  arena_pedir_classif(ligaIdx);
  arena_pedir_times(ligaIdx);
  arUltVersao = 0;
  arProxCopia = 0;
}

static void arAbrirMulti(const ArJogo *j) {
  if (!j) return;
  if (arModal == AR_MOD_LIGA) arModalEmpilhar(AR_MOD_LIGA);
  else arModalPilhaN = 0;
  arMultiJogo = *j;
  arMultiTem = 0;
  arMultiCarreg = 1;
  arMultiMostrarPrelims = 0;
  arMultiPrelimsVisivel = 0;
  memset(&arMultiCanal, 0, sizeof arMultiCanal);
  arena_casar_canal(j, &arMultiCanal);
  arena_pedir_multi(j->ligaIdx, j->id);
  arModal = AR_MOD_MULTI;
  arFocoModal = 0;
  arRolarModal = 0.0f;
  arLivreModal = 0;
  arUltVersao = 0;
  arProxCopia = 0;
}

static void arAbrirPhWatch(const ArJogo *j) {
  if (!j) return;
  if (arModal == AR_MOD_LIGA) arModalEmpilhar(AR_MOD_LIGA);
  else arModalPilhaN = 0;
  arPhWatchJogo = *j;
  memset(&arPhWatchCanal, 0, sizeof arPhWatchCanal);
  arena_casar_canal(j, &arPhWatchCanal);
  arModal = AR_MOD_PH_WATCH;
  arFocoModal = 0;
  arRolarModal = 0.0f;
  arLivreModal = 0;
}

static void arAbrirPhFontesModal(int a, int b) {
  (void)a; (void)b;
  arModalPilhaN = 0;
  arModal = AR_MOD_PH_FONTES;
  arFocoModal = 0;
  arRolarModal = 0.0f;
  arLivreModal = 0;
}

static void arTocarYtVivoPara(const char *ligaSlug, const char *casa, const char *fora) {
  ArPhFonte f;
  if (!legacytube_disponivel()) {
    ilha_avisar("arena", ILHA_INFO, "aj_play", i18n("Disponível no Android."), 2600u, 0);
    return;
  }
  if (!arena_ph_fonte_liga(ligaSlug, &f) || !f.ytCanais[0]) {
    ilha_avisar("arena", ILHA_INFO, "aj_play", i18n("Nenhuma transmissão ao vivo no YouTube agora."), 2800u, 0);
    return;
  }
  snprintf(arYtAlvoCasa, sizeof arYtAlvoCasa, "%s", casa ? casa : "");
  snprintf(arYtAlvoFora, sizeof arYtAlvoFora, "%s", fora ? fora : "");
  arEsperandoYtVivo = 1;
  legacytube_canal_vivo(f.ytCanais);
  ilha_avisar("arena", ILHA_INFO, "aj_play", i18n("Procurando transmissão ao vivo no YouTube…"), 2600u, 0);
}

static int arLigaTemFb(const char *ligaSlug, char *dst, size_t n) {
  ArPhFonte f;
  if (dst && n) dst[0] = 0;
  if (!arena_ph_fonte_liga(ligaSlug, &f) || !ar_fb_url_valida(f.fbUrl)) return 0;
  if (dst && n) snprintf(dst, n, "%s", f.fbUrl);
  return 1;
}

static void arAbrirFacebook(const char *ligaSlug) {
  char url[192];
  if (!arLigaTemFb(ligaSlug, url, sizeof url)) {
    ilha_avisar("arena", ILHA_INFO, "aj_globe", i18n("Página do Facebook não configurada para esta liga."), 2600u, 0);
    return;
  }
  if (celular()) {
    arena_abrir_url_externa(url);
    return;
  }
  if (arena_app_instalado("com.facebook.katana")) {
    arena_abrir_url_externa(url);
    return;
  }
  snprintf(arFbQrUrl, sizeof arFbQrUrl, "%s", url);
  if (arModal == AR_MOD_PH_WATCH) arModalEmpilhar(AR_MOD_PH_WATCH);
  else arModalPilhaN = 0;
  arModal = AR_MOD_FB_QR;
}

static int arTemPilipinasLive(void) {
  if (arPilipinasInst < 0) {
    // Pacote oficial no Google Play: tv.pilipinalive.app (integrado ao Cignal Play).
    static const char *const PKGS[] = {
      "tv.pilipinalive.app", "com.cignal.cignalplay",
      "com.cignal.pilipinaslive", "tv.pilipinaslive.app", NULL
    };
    int i;
    arPilipinasPkg[0] = 0;
    arPilipinasInst = 0;
    for (i = 0; PKGS[i]; i++) {
      if (arena_app_instalado(PKGS[i])) {
        snprintf(arPilipinasPkg, sizeof arPilipinasPkg, "%s", PKGS[i]);
        arPilipinasInst = 1;
        break;
      }
    }
  }
  return arPilipinasInst;
}

static void arAbrirPilipinasLive(void) {
  if (arTemPilipinasLive() && arPilipinasPkg[0]) arena_abrir_app(arPilipinasPkg);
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
  arLigaPagFocoLemb = 0;
  if (arLigaPagZona == 3) arLigaPagZona = 2;
  arFocoModal = 0; arRolarModal = 0.0f; arLivreModal = 0;
  if (a == 1) arena_pedir_classif(arLigaPagIdx);
  if (a == 2) arena_pedir_times(arLigaPagIdx);
}
static void arAtLigaPagDia(int d, int b) {
  (void)b;
  arLigaPagDia = d;
  arLigaPagFocoLemb = 0;
  arFocoModal = 0; arRolarModal = 0.0f; arLivreModal = 0;
  arNLigaPagJogos = 0; arLigaPagCarreg = 1;
  arena_pedir_liga_dia(arLigaPagIdx, d);
  arUltVersao = 0;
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
    const ArLigaInfo *li = ar_liga_info(g->ligaIdx);
    if (li && li->ehPh) arAbrirPhWatch(g);
    else if (g->tipoEvento == AR_EV_CORRIDA || g->tipoEvento == AR_EV_LUTA) arAbrirMulti(g);
    else arAbrirCentral(g);
  }
}
static void arAtLigaPagLemb(int idx, int b) {
  (void)b;
  if (idx >= 0 && idx < arNLigaPagJogos)
    arAvisarLembrete(arena_lembrete_alternar(&arLigaPagJogos[idx]));
}
static void arFcLigaPagJogo(int idx, int b) { (void)b; arLigaPagZona = 2; arFocoModal = idx; arLigaPagFocoLemb = 0; }
static void arFcLigaPagLemb(int idx, int b) { (void)b; arLigaPagZona = 2; arFocoModal = idx; arLigaPagFocoLemb = 1; }
static void arFcLigaPagMiniHdr(int a, int b) { (void)a; (void)b; arLigaPagZona = 3; arFocoModal = 0; arLigaPagFocoLemb = 0; }
static void arFcLigaPagMiniRow(int idx, int b) { (void)b; arLigaPagZona = 3; arFocoModal = idx + 1; arLigaPagFocoLemb = 0; }
static void arAtLigaPagClassifTime(int idx, int b) {
  (void)b;
  if (idx >= 0 && idx < arNLigaPagClassif) {
    const ArClassif *cl = &arLigaPagClassif[idx];
    ArSeguido s;
    memset(&s, 0, sizeof s);
    ar_chave_time(arLigaPagIdx, cl->id[0] ? cl->id : cl->nome, s.chave, sizeof s.chave);
    snprintf(s.nome, sizeof s.nome, "%s", cl->nome);
    snprintf(s.sigla, sizeof s.sigla, "%s", cl->sigla);
    s.ligaIdx = arLigaPagIdx;
    arAbrirTimeHub(&s);
  }
}
static void arAtLigaPagTime(int idx, int b) {
  (void)b;
  if (idx >= 0 && idx < arNLigaPagTimes) {
    const ArTime *tm = &arLigaPagTimes[idx];
    ArSeguido s;
    memset(&s, 0, sizeof s);
    ar_chave_time(arLigaPagIdx, tm->id[0] ? tm->id : tm->nome, s.chave, sizeof s.chave);
    snprintf(s.nome, sizeof s.nome, "%s", tm->nome);
    snprintf(s.sigla, sizeof s.sigla, "%s", tm->sigla);
    s.ligaIdx = arLigaPagIdx;
    arAbrirTimeHub(&s);
  }
}

static int arTeclaLigaPag(SDL_Keycode k, int voltar, int ok) {
  if (voltar) { arFecharModal(); return 1; }
  if (arLigaPagZona == 0) {
    if (k == SDLK_LEFT && arFocoModal > 0) arFocoModal = 0;
    else if (k == SDLK_RIGHT && arFocoModal < 1) arFocoModal = 1;
    else if (k == SDLK_DOWN) { arLigaPagZona = 1; arFocoModal = arLigaPagAba; }
    else if (ok) {
      if (arFocoModal == 0) arFecharModal();
      else arAtLigaPagFav(0, 0);
    }
    return 1;
  }
  if (arLigaPagZona == 1) {
    int maxSub = (arLigaPagAba == 0) ? 5 : 2;
    if (k == SDLK_LEFT && arFocoModal > 0) arFocoModal--;
    else if (k == SDLK_RIGHT && arFocoModal < maxSub) arFocoModal++;
    else if (k == SDLK_UP) { arLigaPagZona = 0; arFocoModal = 1; }
    else if (k == SDLK_DOWN) { arLigaPagZona = 2; arFocoModal = 0; arLigaPagFocoLemb = 0; }
    else if (ok) {
      if (arFocoModal <= 2) arAtLigaPagAba(arFocoModal, 0);
      else arAtLigaPagDia(arFocoModal - 4, 0);
    }
    return 1;
  }
  if (arLigaPagZona == 3) {
    // Cartao lateral de Classificacao compacta (TV): 0 = "Classificacao >", 1..ncMini = times.
    int ncMini = arNLigaPagClassif < 6 ? arNLigaPagClassif : 6;
    if (arEmpilhado() || arLigaPagAba != 0) { arLigaPagZona = 2; arFocoModal = 0; return 1; }
    if (arFocoModal > ncMini) arFocoModal = ncMini;
    if (k == SDLK_UP) {
      if (arFocoModal > 0) arFocoModal--;
      else { arLigaPagZona = 1; arFocoModal = 1; }
    } else if (k == SDLK_DOWN && arFocoModal < ncMini) {
      arFocoModal++;
    } else if (k == SDLK_LEFT) {
      arLigaPagZona = 2;
      arFocoModal = 0;
      arLigaPagFocoLemb = 0;
    } else if (ok) {
      if (arFocoModal == 0) arAtLigaPagAba(1, 0);
      else arAtLigaPagClassifTime(arFocoModal - 1, 0);
    }
    return 1;
  }
  if (arLigaPagAba == 0) {
    int n = arNLigaPagJogos;
    int temMini = !arEmpilhado();
    int temLemb = 0;
    if (arFocoModal >= n) arFocoModal = n > 0 ? n - 1 : 0;
    if (n > 0 && arLigaPagJogos[arFocoModal].estado == AR_ST_AGENDADO) temLemb = 1;
    if (!temLemb) arLigaPagFocoLemb = 0;
    if (k == SDLK_UP) {
      arLigaPagFocoLemb = 0;
      if (arFocoModal > 0) arFocoModal--; else { arLigaPagZona = 1; arFocoModal = 0; }
    } else if (k == SDLK_DOWN && arFocoModal + 1 < n) {
      arLigaPagFocoLemb = 0;
      arFocoModal++;
    } else if (k == SDLK_LEFT) {
      if (arLigaPagFocoLemb) arLigaPagFocoLemb = 0;
      else if (arLigaPagDia > -1) arAtLigaPagDia(arLigaPagDia - 1, 0);
    } else if (k == SDLK_RIGHT) {
      if (temLemb && !arLigaPagFocoLemb) arLigaPagFocoLemb = 1;
      else if (temMini) { arLigaPagZona = 3; arFocoModal = (arNLigaPagClassif > 0) ? 1 : 0; arLigaPagFocoLemb = 0; }
      else if (arLigaPagDia < 1) arAtLigaPagDia(arLigaPagDia + 1, 0);
    } else if (ok && n > 0) {
      if (arLigaPagFocoLemb) arAtLigaPagLemb(arFocoModal, 0);
      else arAtLigaPagJogo(arFocoModal, 0);
    }
  } else if (arLigaPagAba == 1) {
    int nc = arNLigaPagClassif;
    if (arFocoModal >= nc) arFocoModal = nc > 0 ? nc - 1 : 0;
    if (k == SDLK_UP) { if (arFocoModal > 0) arFocoModal--; else { arLigaPagZona = 1; arFocoModal = 1; } }
    else if (k == SDLK_DOWN && arFocoModal + 1 < nc) arFocoModal++;
    else if (ok && nc > 0) arAtLigaPagClassifTime(arFocoModal, 0);
  } else {
    int nt = arNLigaPagTimes, cols = arEmpilhado() ? 1 : 2;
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
  int nTimes = arNLigaPagTimes;
  float y = m.y + 24.0f, bh = chipH(), sr, sg, sb;
  int i;
  (void)agora;
  if (!li) return;
  arCorEsporte(li->esp, &sr, &sg, &sb);

  // Cabecalho: < Ligas | badge + nome + subtitulo ("Basquete · 30 times") | [star] Favorita
  {
    char vol[48], sub[96];
    const char *favLbl = i18n(fav ? "Favorita" : "Favoritar");
    const char *espNome = (li->esp > 0 && li->esp < JG_ESP_N) ? i18n(ESP_NOME[li->esp]) : li->esporte;
    float wVol, wFav, bx = m.x + 28.0f;
    int fVol = (arLigaPagZona == 0 && arFocoModal == 0);
    int fFav = (arLigaPagZona == 0 && arFocoModal == 1);
    snprintf(vol, sizeof vol, "< %s", i18n("Ligas"));
    if (nTimes > 0) snprintf(sub, sizeof sub, "%s \xc2\xb7 %d %s", espNome, nTimes, i18n("Times"));
    else snprintf(sub, sizeof sub, "%s", espNome);
    wVol = botao_largura(vol, NULL, 0);
    wFav = botao_largura(favLbl, NULL, fav) + 28.0f;
    botao_pilula((GfxRect){ bx, y, wVol, bh }, vol, NULL, fVol ? 1.0f : 0.0f, 0, 0, 1.0f);
    alvo((GfxRect){ bx, y, wVol, bh }, clip, NULL, arAtFecharModal, 0, 0);
    bx += wVol + 18.0f;

    {
      GfxRect br = { bx, y - 4.0f, bh + 12.0f, bh + 12.0f };
      char sig[8];
      jogos_iniciais(li->nome, sig, sizeof sig);
      gfx_cor(br, 14.0f / br.h, sr, sg, sb, 0.90f);
      {
        TxtLinha ts = txt_linha_cru(TXT_G16B, sig, 255, 255, 255, 255);
        txt_desenhar(ts, br.x + (br.w - ts.w) * 0.5f, br.y + (br.h - ts.h) * 0.5f);
      }
      bx += br.w + 16.0f;
    }
    {
      GfxRect rFav = { m.x + m.w - wFav - 28.0f, y, wFav, bh };
      TxtLinha tn = txt_linha_corta_cru(TXT_AJ_TIT28, li->nome, 248, 250, 252, 255, rFav.x - bx - 16.0f);
      TxtLinha tsub = txt_linha_corta(TXT_PG_FIM, sub, 169, 182, 198, 255, rFav.x - bx - 16.0f);
      txt_desenhar(tn, bx, y - 4.0f);
      txt_desenhar(tsub, bx, y + tn.h);
      if (fav) {
        gfx_cor(rFav, 0.5f, 0.96f, 0.78f, 0.22f, 0.96f);
        if (fFav) gfx_anel_fora(rFav, 0.5f, 3.0f, 2.5f, 1.0f, 1.0f, 1.0f, 0.90f);
        {
          TxtLinha tf = txt_linha(TXT_G16B, favLbl, 20, 20, 22, 255);
          float tx = rFav.x + (rFav.w - (tf.w + 24.0f)) * 0.5f;
          gfx_icone((GfxRect){ tx, rFav.y + (rFav.h - 18.0f) * 0.5f, 18.0f, 18.0f }, "pl_star-f", 0.08f, 0.08f, 0.09f, 1.0f);
          txt_desenhar(tf, tx + 24.0f, rFav.y + (rFav.h - tf.h) * 0.5f);
        }
      } else {
        gfx_cor(rFav, 0.5f, 1.0f, 1.0f, 1.0f, fFav ? 0.18f : 0.08f);
        gfx_anel(rFav, 0.5f, fFav ? 2.5f : 1.2f, 1.0f, 1.0f, 1.0f, fFav ? 0.85f : 0.18f);
        {
          TxtLinha tf = txt_linha(TXT_G16B, favLbl, 244, 247, 251, 255);
          float tx = rFav.x + (rFav.w - (tf.w + 24.0f)) * 0.5f;
          gfx_icone((GfxRect){ tx, rFav.y + (rFav.h - 18.0f) * 0.5f, 18.0f, 18.0f }, "aj_star", 0.96f, 0.80f, 0.28f, 0.95f);
          txt_desenhar(tf, tx + 24.0f, rFav.y + (rFav.h - tf.h) * 0.5f);
        }
      }
      alvo(rFav, clip, NULL, arAtLigaPagFav, 0, 0);
    }
  }
  y += bh + 24.0f;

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
        int focoLemb = (foco && arLigaPagFocoLemb && g->estado == AR_ST_AGENDADO);
        int vivo = (g->estado == AR_ST_VIVO), fim = (g->estado == AR_ST_FIM);
        char qdo[36], pc[20] = "", pf[20] = "", em[40] = "";
        if (r.y + r.h < y || r.y > vistaFim) continue;
        gfx_cor(r, 16.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? (focoLemb ? 0.08f : 0.14f) : 0.05f);
        gfx_anel(r, 16.0f / r.h, (foco && !focoLemb) ? 2.5f : 1.0f, 1.0f, 1.0f, 1.0f, (foco && !focoLemb) ? 0.85f : 0.10f);
        alvo(r, rclip, arFcLigaPagJogo, arAtLigaPagJogo, i, 0);
        if (vivo || fim) {
          ar_mascarar_placar(esc, g->casaPlacar, pc, sizeof pc);
          ar_mascarar_placar(esc, g->foraPlacar, pf, sizeof pf);
          snprintf(qdo, sizeof qdo, "%s", g->relogio[0] ? arRelogioFim(g->relogio) : i18n(vivo ? "AO VIVO" : "Fim de jogo"));
        } else {
          arAgendadoTexto(g, 0, qdo, sizeof qdo);
        }
        if (g->emissoras[0]) {
          char *bar;
          snprintf(em, sizeof em, "%s", g->emissoras);
          bar = strchr(em, '|'); if (bar) *bar = 0;
        }
        {
          TxtLinha tq = txt_linha_corta(TXT_G16B, qdo, vivo ? 255 : 169, vivo ? 110 : 182, vivo ? 110 : 198, 255, 108.0f);
          txt_desenhar(tq, r.x + 16.0f, r.y + (r.h - tq.h) * 0.5f);
        }
        arDesenharEscudo(r.x + 146.0f, r.y + 28.0f, 30.0f, g->casa, g->casaSigla, g->casaLogo, g->casaCor);
        arDesenharEscudo(r.x + 146.0f, r.y + r.h - 28.0f, 30.0f, g->fora, g->foraSigla, g->foraLogo, g->foraCor);
        {
          TxtLinha ta = txt_linha_corta_cru(TXT_G20M, g->casa, 248, 250, 252, 255, r.w - 340.0f);
          TxtLinha tb = txt_linha_corta_cru(TXT_G20M, g->fora, 212, 222, 234, 255, r.w - 340.0f);
          txt_desenhar(ta, r.x + 170.0f, r.y + 14.0f);
          txt_desenhar(tb, r.x + 170.0f, r.y + r.h - tb.h - 14.0f);
        }
        if (pc[0] || pf[0]) {
          float sx = r.x + r.w - (em[0] && vivo ? 156.0f : 24.0f);
          TxtLinha sa = txt_linha(TXT_G23B, pc[0] ? pc : "-", 255, 255, 255, 255);
          TxtLinha sb = txt_linha(TXT_G23B, pf[0] ? pf : "-", 201, 212, 225, 255);
          txt_desenhar(sa, sx - sa.w, r.y + 12.0f);
          txt_desenhar(sb, sx - sb.w, r.y + r.h - sb.h - 12.0f);
          if (em[0] && vivo) {
            char wt[56];
            snprintf(wt, sizeof wt, "%s \xc2\xb7 %.14s", i18n("Assistir"), em);
            {
              TxtLinha tw = txt_linha_corta(TXT_PG_FIM, wt, 61, 227, 150, 255, 134.0f);
              txt_desenhar(tw, r.x + r.w - tw.w - 14.0f, r.y + (r.h - tw.h) * 0.5f);
            }
          }
        } else {
          // Botao clicavel e focavel de Lembrete
          int lemb = arena_lembrete_ativo(g->id, NULL);
          const char *rl = i18n(lemb ? "Lembrete ligado" : "Lembrar");
          TxtLinha tl = txt_linha(TXT_PG_FIM, rl, lemb ? 246 : 201, lemb ? 200 : 212, lemb ? 70 : 225, 255);
          GfxRect br = { r.x + r.w - tl.w - 36.0f, r.y + (r.h - 36.0f) * 0.5f, tl.w + 22.0f, 36.0f };
          gfx_cor(br, 0.5f, lemb ? 0.96f : 1.0f, lemb ? 0.78f : 1.0f, lemb ? 0.22f : 1.0f, focoLemb ? 0.28f : (lemb ? 0.18f : 0.08f));
          if (focoLemb) gfx_anel_fora(br, 0.5f, 2.5f, 2.0f, 1.0f, 1.0f, 1.0f, 0.90f);
          txt_desenhar(tl, br.x + 11.0f, br.y + (br.h - tl.h) * 0.5f);
          alvo(br, rclip, arFcLigaPagLemb, arAtLigaPagLemb, i, 0);
        }
      }
      if (!n) {
        TxtLinha tv = txt_linha(TXT_G18M, i18n(arLigaPagCarreg ? "Carregando placares da Arena…" : "Nenhum jogo neste dia."), 169, 182, 198, 255);
        txt_desenhar(tv, m.x + 36.0f, y + 18.0f);
      }
      gfx_sem_recorte();

      // Cartao lateral de Classificacao compacta na TV (conferencia + linhas clicaveis/focaveis -> Team Hub)
      if (!emp && rightW > 220.0f) {
        const ArClassif *cl = arLigaPagClassif;
        int nc = arNLigaPagClassif < 6 ? arNLigaPagClassif : 6;
        GfxRect srCard = { rightX, y, rightW, 384.0f };
        const char *titGrp = (nc > 0 && cl[0].grupo[0]) ? cl[0].grupo : i18n("Classificação");
        int fHdr = (arLigaPagZona == 3 && arFocoModal == 0);
        gfx_cor(srCard, 20.0f / srCard.h, 1.0f, 1.0f, 1.0f, 0.045f);
        gfx_anel(srCard, 20.0f / srCard.h, arLigaPagZona == 3 ? 2.0f : 1.0f, 1.0f, 1.0f, 1.0f, arLigaPagZona == 3 ? 0.45f : 0.10f);
        {
          char verMais[48];
          GfxRect rHdr = { srCard.x + 6.0f, srCard.y + 6.0f, srCard.w - 12.0f, 42.0f };
          TxtLinha th = txt_linha_corta(TXT_G20M, titGrp, 248, 250, 252, 255, srCard.w - 140.0f);
          snprintf(verMais, sizeof verMais, "%s >", i18n("Classificação"));
          if (fHdr) {
            gfx_cor(rHdr, 10.0f / rHdr.h, 1.0f, 1.0f, 1.0f, 0.14f);
            gfx_anel(rHdr, 10.0f / rHdr.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.82f);
          }
          {
            TxtLinha tm = txt_linha(TXT_PG_FIM, verMais, 169, 182, 198, 255);
            txt_desenhar(th, srCard.x + 18.0f, srCard.y + 16.0f);
            txt_desenhar(tm, srCard.x + srCard.w - tm.w - 18.0f, srCard.y + 20.0f);
          }
          alvo(rHdr, clip, arFcLigaPagMiniHdr, arAtLigaPagAba, 1, 0);
        }
        for (i = 0; i < nc; i++) {
          GfxRect rr = { srCard.x + 10.0f, srCard.y + 58.0f + i * 50.0f, srCard.w - 20.0f, 44.0f };
          int seg = arena_segue_time(cl[i].nome);
          int fRow = (arLigaPagZona == 3 && arFocoModal == i + 1);
          char ps[10], rec[24];
          if (fRow) {
            gfx_cor(rr, 10.0f / rr.h, 1.0f, 1.0f, 1.0f, 0.16f);
            gfx_anel(rr, 10.0f / rr.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.85f);
          } else if (seg) {
            gfx_cor(rr, 10.0f / rr.h, 0.35f, 0.24f, 0.65f, 0.36f);
          }
          alvo(rr, clip, arFcLigaPagMiniRow, arAtLigaPagClassifTime, i, 0);
          snprintf(ps, sizeof ps, "%d", cl[i].pos);
          if (esc) rec[0] = 0;   // "Esconder placar": sem a campanha
          else snprintf(rec, sizeof rec, "%d-%d", cl[i].v, cl[i].d);
          {
            TxtLinha tp = txt_linha(TXT_G16B, ps, 169, 182, 198, 255);
            TxtLinha tn = txt_linha_corta_cru(TXT_G18M, cl[i].nome, 248, 250, 252, 255, rr.w - 120.0f);
            TxtLinha tr = txt_linha(TXT_G16B, rec, 156, 240, 201, 255);
            txt_desenhar(tp, rr.x + 10.0f, rr.y + (rr.h - tp.h) * 0.5f);
            txt_desenhar(tn, rr.x + 42.0f, rr.y + (rr.h - tn.h) * 0.5f);
            txt_desenhar(tr, rr.x + rr.w - tr.w - 10.0f, rr.y + (rr.h - tr.h) * 0.5f);
          }
        }
        if (!nc) {
          TxtLinha tv = txt_linha_corta(TXT_PG_FIM, i18n("Classificação indisponível para esta liga."), 150, 165, 184, 255, srCard.w - 36.0f);
          txt_desenhar(tv, srCard.x + 18.0f, srCard.y + 72.0f);
        }
      }
    } else if (arLigaPagAba == 1) {
      const ArClassif *cl = arLigaPagClassif;
      // "Esconder placar": a tabela inteira some (ela conta os resultados).
      int carreg = arLigaPagClassifCarreg, nc = esc ? 0 : arNLigaPagClassif, pct = arClassifComPct(cl, nc);
      float lh = 56.0f, passo = lh + 4.0f, tituloH = 44.0f, yRow[AR_MAX_CLASSIF], fimLista = 0.0f;
      for (i = 0; i < nc && i < AR_MAX_CLASSIF; i++) { if (arClassifTitulo(cl, nc, i)) fimLista += tituloH; yRow[i] = fimLista; fimLista += passo; }
      if (arLigaPagZona == 2 && nc > 0 && arFocoModal < nc)
        arRolagem(&arRolarModal, arLivreModal, y + yRow[arFocoModal] - (arClassifTitulo(cl, nc, arFocoModal) ? tituloH : 0.0f), y + yRow[arFocoModal] + lh,
                  y, vistaFim, y + fimLista + 16.0f);
      gfx_recorte(m.x + 16.0f, y, m.w - 32.0f, vistaFim - y);
      for (i = 0; i < nc && i < AR_MAX_CLASSIF; i++) {
        GfxRect r = { m.x + 28.0f, y + yRow[i] - arRolarModal, m.w - 56.0f, lh };
        GfxRect rclip = { m.x + 16.0f, y, m.w - 32.0f, vistaFim - y };
        int foco = (arLigaPagZona == 2 && arFocoModal == i), fx = arClassifFaixa(cl, nc, i, pct);
        char ps[10], ved[24], pts[12];
        if (arClassifTitulo(cl, nc, i) && r.y > y && r.y - tituloH < vistaFim) {
          TxtLinha tg = txt_linha_corta_cru(TXT_G16B, cl[i].grupo, 156, 240, 201, 255, r.w - 20.0f);
          txt_desenhar(tg, r.x + 4.0f, r.y - tituloH + (tituloH - tg.h) * 0.5f);
        }
        if (r.y + r.h < y || r.y > vistaFim) continue;
        gfx_cor(r, 12.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? 0.14f : (i % 2 ? 0.03f : 0.06f));
        if (foco) gfx_anel(r, 12.0f / r.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.72f);
        alvo(r, rclip, arFcModal, arAtLigaPagClassifTime, i, 0);
        snprintf(ps, sizeof ps, "%d", cl[i].pos);
        // NBA: campanha V-D e aproveitamento; futebol: V-E-D e pontos.
        if (pct) { snprintf(ved, sizeof ved, "%d-%d", cl[i].v, cl[i].d); snprintf(pts, sizeof pts, "%s", cl[i].pct[0] ? cl[i].pct : "-"); }
        else { snprintf(ved, sizeof ved, "%d-%d-%d", cl[i].v, cl[i].e, cl[i].d); snprintf(pts, sizeof pts, "%d", cl[i].pontos); }
        {
          TxtLinha tp = txt_linha(TXT_G18M, ps, fx == 1 ? 156 : 190, fx == 1 ? 240 : 200, fx == 1 ? 201 : 214, 255);
          TxtLinha tn = txt_linha_corta_cru(TXT_G20M, cl[i].nome, 248, 250, 252, 255, r.w - 260.0f);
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
        TxtLinha tv = txt_linha_corta(TXT_G18M, esc && arNLigaPagClassif ? i18n("Placar escondido: desligue \"Esconder placar\" para ver.")
                                      : i18n(carreg ? "Carregando classificação…" : "Classificação indisponível para esta liga."), 169, 182, 198, 255, m.w - 72.0f);
        txt_desenhar(tv, m.x + 36.0f, y + 18.0f);
      }
      gfx_sem_recorte();
    } else {
      const ArTime *tms = arLigaPagTimes;
      int carreg = arLigaPagTimesCarreg, nt = arNLigaPagTimes;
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
          TxtLinha tn = txt_linha_corta_cru(TXT_G20M, tms[i].nome, 248, 250, 252, 255, r.w - 92.0f);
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
  if (arMultiCanal.valido) { arModal = AR_MOD_NADA; arModalPilhaN = 0; arPedirCanal(&arMultiCanal); }
  else arAbrirLinksDe(-1, &arMultiJogo);
}
static void arAtMultiPrelims(int a, int b) { (void)a; (void)b; arMultiMostrarPrelims = !arMultiMostrarPrelims; }

static int arTeclaMulti(SDL_Keycode k, int voltar, int ok) {
  int maxBot = arMultiPrelimsVisivel ? 2 : 1;
  if (arFocoModal > maxBot) arFocoModal = maxBot;
  if (voltar) { arFecharModal(); return 1; }
  if (k == SDLK_UP) arRolarModal -= 80.0f;
  else if (k == SDLK_DOWN) arRolarModal += 80.0f;
  else if (k == SDLK_LEFT && arFocoModal > 0) arFocoModal--;
  else if (k == SDLK_RIGHT && arFocoModal < maxBot) arFocoModal++;
  else if (ok) {
    if (arFocoModal == 0) arAtMultiWatch(0, 0);
    else if (arFocoModal == 1) arAtMultiLemb(0, 0);
    else arAtMultiPrelims(0, 0);
  }
  return 1;
}

static void arDesenharModalMulti(GfxRect m, GfxRect clip) {
  int ehCorrida = (arMultiJogo.tipoEvento == AR_EV_CORRIDA);
  int lemb = arena_lembrete_ativo(arMultiJogo.id, NULL);
  int esc = ajustes_arena_esconder_placar();
  float y = m.y + 24.0f, bh = chipH();
  int i;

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

  // Botoes de acao (Assistir / Lembrar / +N preliminares)
  {
    char b0[96];
    const char *b1 = i18n(lemb ? "Lembrete ligado" : (ehCorrida ? "Lembrar corrida" : "Lembrar"));
    float w0, w1, bx = m.x + 28.0f;
    if (arMultiCanal.valido) snprintf(b0, sizeof b0, "%s \xc2\xb7 %.20s", i18n("Assistir"), arMultiCanal.nome);
    else snprintf(b0, sizeof b0, "%s", i18n("Ver links"));
    w0 = botao_largura(b0, "play", 1);
    w1 = botao_largura(b1, NULL, 0);
    botao_pilula((GfxRect){ bx, y, w0, bh }, b0, "play", arFocoModal == 0 ? 1.0f : 0.0f, 1, 0, 1.0f);
    alvo((GfxRect){ bx, y, w0, bh }, clip, arFcModal, arAtMultiWatch, 0, 0);
    bx += w0 + 12.0f;
    botao_pilula((GfxRect){ bx, y, w1, bh }, b1, NULL, arFocoModal == 1 ? 1.0f : 0.0f, lemb, 0, 1.0f);
    alvo((GfxRect){ bx, y, w1, bh }, clip, arFcModal, arAtMultiLemb, 1, 0);
    arMultiPrelimsVisivel = 0;
    if (!ehCorrida && arMultiTem && arMultiEv.nSessoes > 5) {
      int nPre = (arMultiEv.nSessoes - 5) + arMultiEv.nPrelimsExtra;
      char b2[48];
      float w2;
      snprintf(b2, sizeof b2, arMultiMostrarPrelims ? i18n("Ocultar preliminares") : i18n("+ %d preliminares"), nPre);
      w2 = botao_largura(b2, NULL, arMultiMostrarPrelims);
      bx += w1 + 12.0f;
      if (bx + w2 <= m.x + m.w - 28.0f) {
        arMultiPrelimsVisivel = 1;
        botao_pilula((GfxRect){ bx, y, w2, bh }, b2, NULL, arFocoModal == 2 ? 1.0f : 0.0f, arMultiMostrarPrelims, 0, 1.0f);
        alvo((GfxRect){ bx, y, w2, bh }, clip, arFcModal, arAtMultiPrelims, 2, 0);
      }
    }
  }
  y += bh + 20.0f;

  // Lista de sessoes (F1/MotoGP) ou lutas (UFC/PFL com cabecalhos MAIN EVENT / MAIN CARD / PRELIMS)
  {
    float vistaFim = m.y + m.h - 20.0f, lh = 64.0f, yy = y - arRolarModal;
    int ns = arMultiTem ? arMultiEv.nSessoes : 0;
    int visN = (!ehCorrida && !arMultiMostrarPrelims && ns > 5) ? 5 : ns;
    float estH = visN * (lh + 8.0f) + (!ehCorrida ? 96.0f : 24.0f);
    arRolagem(&arRolarModal, 1, 0.0f, 0.0f, y, vistaFim, y + estH);
    yy = y - arRolarModal;
    gfx_recorte(m.x + 16.0f, y, m.w - 32.0f, vistaFim - y);
    for (i = 0; i < visN; i++) {
      const ArSessao *s = &arMultiEv.sessoes[i];
      int vivo = (s->estado == AR_ST_VIVO);
      if (!ehCorrida && (i == 0 || i == 1 || i == 5)) {
        const char *sec = i == 0 ? i18n("EVENTO PRINCIPAL") : (i == 1 ? i18n("CARD PRINCIPAL") : i18n("PRELIMINARES"));
        if (yy + 24.0f >= y && yy <= vistaFim) {
          TxtLinha ts = txt_linha(TXT_PG_FIM, sec, 150, 165, 184, 255);
          txt_desenhar(ts, m.x + 30.0f, yy + 4.0f);
        }
        yy += 28.0f;
      }
      {
        GfxRect r = { m.x + 28.0f, yy, m.w - 56.0f, lh };
        if (r.y + r.h >= y && r.y <= vistaFim) {
          gfx_cor(r, 14.0f / r.h, vivo ? 0.24f : (s->ehPrincipal ? 0.16f : 1.0f),
                  vivo ? 0.08f : (s->ehPrincipal ? 0.09f : 1.0f),
                  vivo ? 0.10f : (s->ehPrincipal ? 0.11f : 1.0f),
                  vivo || s->ehPrincipal ? 0.85f : 0.045f);
          if (vivo || s->ehPrincipal)
            gfx_anel(r, 14.0f / r.h, vivo ? 2.0f : 1.2f, 1.0f, vivo ? 0.40f : 1.0f, vivo ? 0.40f : 1.0f, vivo ? 0.85f : 0.28f);

          if (ehCorrida) {
            char qdo[36], dir[80];
            arHoraCurta(s->inicio, qdo, sizeof qdo);
            if (esc && s->estado != AR_ST_AGENDADO)
              snprintf(dir, sizeof dir, "\xe2\x80\xa2");
            else
              snprintf(dir, sizeof dir, "%s", vivo ? (s->relogio[0] ? s->relogio : i18n("AO VIVO")) : s->fora);
            {
              TxtLinha tq = txt_linha(TXT_G16B, qdo, vivo ? 255 : 169, vivo ? 255 : 182, vivo ? 255 : 198, 255);
              TxtLinha tn = txt_linha_corta_cru(TXT_G20M, s->nome, 248, 250, 252, 255, r.w * 0.45f);
              TxtLinha td = txt_linha_corta(TXT_G18M, dir, vivo ? 156 : 201, vivo ? 240 : 212, vivo ? 201 : 225, 255, r.w * 0.34f);
              txt_desenhar(tq, r.x + 18.0f, r.y + (r.h - tq.h) * 0.5f);
              if (vivo) gfx_cor((GfxRect){ r.x + 178.0f, r.y + r.h * 0.5f - 5.0f, 10.0f, 10.0f }, 0.5f, 1.0f, 0.30f, 0.31f, 0.95f);
              txt_desenhar(tn, r.x + (vivo ? 198.0f : 178.0f), r.y + (r.h - tn.h) * 0.5f);
              if (dir[0]) txt_desenhar(td, r.x + r.w - td.w - 18.0f, r.y + (r.h - td.h) * 0.5f);
            }
          } else {
            TxtLinha ta = txt_linha_corta_cru(TXT_G20M, s->casa, 248, 250, 252, 255, r.w * 0.38f);
            TxtLinha tb = txt_linha_corta_cru(TXT_G20M, s->fora, 248, 250, 252, 255, r.w * 0.38f);
            const char *meio = s->peso[0] ? s->peso : "VS";
            TxtLinha tm = txt_linha(TXT_PG_FIM, meio, s->ehPrincipal ? 255 : 150, s->ehPrincipal ? 150 : 165, s->ehPrincipal ? 150 : 184, 255);
            txt_desenhar(ta, r.x + 20.0f, r.y + (r.h - ta.h) * 0.5f);
            txt_desenhar(tm, r.x + (r.w - tm.w) * 0.5f, r.y + (r.h - tm.h) * 0.5f);
            txt_desenhar(tb, r.x + r.w - tb.w - 20.0f, r.y + (r.h - tb.h) * 0.5f);
          }
        }
        yy += lh + 8.0f;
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

static int arPhWatchOpcoes(int *opts, int max) {
  const ArLigaInfo *li = ar_liga_info(arPhWatchJogo.ligaIdx);
  const char *slug = li ? li->liga : "ph.pba";
  int n = 0;
  if (arPhWatchCanal.valido && n < max) opts[n++] = 0;
  if (n < max) opts[n++] = 1;   // YouTube ao vivo
  if (arLigaTemFb(slug, NULL, 0) && n < max) opts[n++] = 2;   // Facebook
  if (arTemPilipinasLive() && n < max) opts[n++] = 4;         // Pilipinas Live
  if (n < max) opts[n++] = 3;   // Lembrar
  return n;
}

static void arAtPhWatchOpt(int opt, int b) {
  const ArLigaInfo *li = ar_liga_info(arPhWatchJogo.ligaIdx);
  const char *slug = li ? li->liga : "ph.pba";
  (void)b;
  if (opt == 0 && arPhWatchCanal.valido) { arModal = AR_MOD_NADA; arPedirCanal(&arPhWatchCanal); }
  else if (opt == 1) { arModal = AR_MOD_NADA; arTocarYtVivoPara(slug, arPhWatchJogo.casa, arPhWatchJogo.fora); }
  else if (opt == 2) { arAbrirFacebook(slug); }
  else if (opt == 3) { arAvisarLembrete(arena_lembrete_alternar(&arPhWatchJogo)); }
  else if (opt == 4) { arAbrirPilipinasLive(); }
}

static int arTeclaPhWatch(SDL_Keycode k, int voltar, int ok) {
  int opts[6], n = arPhWatchOpcoes(opts, 6);
  if (voltar) { arFecharModal(); return 1; }
  if (arFocoModal >= n) arFocoModal = n > 0 ? n - 1 : 0;
  if (k == SDLK_UP && arFocoModal > 0) arFocoModal--;
  else if (k == SDLK_DOWN && arFocoModal + 1 < n) arFocoModal++;
  else if (ok && n > 0) arAtPhWatchOpt(opts[arFocoModal], 0);
  return 1;
}

static void arAtPhHeroBtn(int opt, int jogoIdx) {
  if (jogoIdx >= 0 && jogoIdx < arNJogos) {
    const ArLigaInfo *li = ar_liga_info(arJogos[jogoIdx].ligaIdx);
    const char *slug = li ? li->liga : "ph.pba";
    if (opt == 0 && arPhHeroCanal.valido) arPedirCanal(&arPhHeroCanal);
    else if (opt == 1) arTocarYtVivoPara(slug, arJogos[jogoIdx].casa, arJogos[jogoIdx].fora);
    else if (opt == 2) arAbrirFacebook(slug);
    else if (opt == 3) arAbrirPilipinasLive();
    else if (opt == 4) arAbrirPhFontesModal(0, 0);
  } else {
    const ArLigaInfo *li = arPhFiltro >= 0 ? ar_liga_info(arPhFiltro) : ar_liga_info(ar_liga_por_slug("basketball", "ph.pba"));
    const char *slug = li ? li->liga : "ph.pba";
    if (opt == 1) arTocarYtVivoPara(slug, "", "");
    else if (opt == 2) arAbrirFacebook(slug);
    else if (opt == 3) arAbrirPilipinasLive();
    else if (opt == 4) arAbrirPhFontesModal(0, 0);
  }
}

static void arAtPhCard(int pos, int jogoIdx) {
  (void)pos;
  if (jogoIdx >= 0 && jogoIdx < arNJogos) arAbrirPhWatch(&arJogos[jogoIdx]);
}

static int arPhHeroOpcoes(int heroJ, int *opts, int max) {
  const ArLigaInfo *li = (heroJ >= 0 && heroJ < arNJogos) ? ar_liga_info(arJogos[heroJ].ligaIdx)
                       : (arPhFiltro >= 0 ? ar_liga_info(arPhFiltro) : ar_liga_info(ar_liga_por_slug("basketball", "ph.pba")));
  const char *slug = li ? li->liga : "ph.pba";
  int n = 0;
  if (arPhHeroCanal.valido && n < max) opts[n++] = 0;
  if (n < max) opts[n++] = 1;
  if (arLigaTemFb(slug, NULL, 0) && n < max) opts[n++] = 2;
  if (arTemPilipinasLive() && n < max) opts[n++] = 3;
  if (n < max) opts[n++] = 4;   // Editar fontes
  return n;
}

static void arDesenharPhSports(Uint32 agora, float topoY) {
  float x0 = xConteudo(), wTot = xFim() - x0, y = topoY;
  int emp = arEmpilhado(), esc = ajustes_arena_esconder_placar();
  int phIdx[64], nPh = arColetarPhJogos(phIdx, 64);
  int phLigas[8], nPhL = 0, i;
  const char *rot[8];
  char statusApi[128] = "";

  // Chips PH: Todos PH, PBA, MPBL, PVL, UAAP, PFL (PH)
  phLigas[nPhL] = -1; rot[nPhL] = i18n("Todos PH"); nPhL++;
  for (i = 0; i < ar_ligas_n() && nPhL < 8; i++) {
    const ArLigaInfo *li = ar_liga_info(i);
    if (li && li->ehPh) { phLigas[nPhL] = i; rot[nPhL] = li->nome; nPhL++; }
  }
  if (arena_apisports_tem_chave()) {
    int rest = 0, lim = 100;
    if (arena_apisports_cota(&rest, &lim))
      snprintf(statusApi, sizeof statusApi, i18n("Placares ao vivo · %d de %d chamadas restantes hoje"), rest, lim);
    else
      snprintf(statusApi, sizeof statusApi, "%s", i18n("Placares ao vivo · chave API-Sports"));
  } else {
    snprintf(statusApi, sizeof statusApi, "%s", i18n("Chave API-Sports opcional em Ajustes"));
  }

  {
    int ativo = 0, foco = (arZona == AR_ZONA_CHIPS) ? arFocoChip : -1;
    float limChips = xFim();
    for (i = 0; i < nPhL; i++) if (phLigas[i] == arPhFiltro) { ativo = i; break; }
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
  y += chipH() + 12.0f;
  // No celular/tela estreita mostra o contador API-Sports logo abaixo dos chips.
  if (emp && statusApi[0]) {
    TxtLinha ts = txt_linha_corta(TXT_PG_FIM, statusApi, arena_apisports_tem_chave() ? 156 : 169,
                                  arena_apisports_tem_chave() ? 240 : 182, arena_apisports_tem_chave() ? 201 : 198, 255, wTot - 12.0f);
    txt_desenhar(ts, x0, y);
    alvo((GfxRect){ x0, y - 4.0f, ts.w + 16.0f, 34.0f }, (GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, NULL, arAtAjustes, 0, 0);
    y += 28.0f;
  } else {
    y += 6.0f;
  }

  // Destaque PH + Lista "Hoje nos esportes PH" (com rolagem na TV e no celular!)
  {
    int heroJ = nPh > 0 ? phIdx[0] : -1;
    int opts[6], nB = arPhHeroOpcoes(heroJ, opts, 6);
    float leftW = emp ? wTot : (wTot * 0.55f);
    float heroH = emp ? 340.0f : 420.0f;
    float rightX = emp ? x0 : (x0 + leftW + 24.0f);
    float rightW = emp ? wTot : (wTot - leftW - 24.0f);
    float rightY = emp ? (y + heroH + 22.0f) : y;
    float vistaFim = NV_TELA_H - 16.0f;
    float fimCont = rightY + 44.0f + (nPh > 0 ? nPh * 88.0f : 56.0f) + 24.0f;
    GfxRect clip = { x0 - 12.0f, y - 8.0f, wTot + 24.0f, NV_TELA_H - y + 16.0f };

    // Atualiza casamento IPTV do jogo destaque PH apenas quando muda (limpa quando nao ha destaque)
    if (heroJ < 0) {
      arPhHeroId[0] = 0;
      memset(&arPhHeroCanal, 0, sizeof arPhHeroCanal);
    } else if (strcmp(arJogos[heroJ].id, arPhHeroId) != 0) {
      snprintf(arPhHeroId, sizeof arPhHeroId, "%s", arJogos[heroJ].id);
      arena_casar_canal(&arJogos[heroJ], &arPhHeroCanal);
    }

    // Rolagem acompanha o foco (MUST 3)
    {
      float f0 = y, f1 = y + 1.0f;
      if (arZona == AR_ZONA_HERO) { f0 = y; f1 = y + heroH; }
      else if (arZona == AR_ZONA_LISTA && nPh > 0) {
        if (arFocoLista >= nPh) arFocoLista = nPh - 1;
        f0 = rightY + 44.0f + arFocoLista * 88.0f;
        f1 = f0 + 80.0f;
      }
      arRolagem(&arRolarY, arLivreY, f0, f1, y, vistaFim, fimCont);
    }

    gfx_recorte(clip.x, y - 4.0f, clip.w, NV_TELA_H - y + 8.0f);

    // 1. Hero PH Sports
    {
      GfxRect hr = { x0, emp ? (y - arRolarY) : y, leftW, heroH };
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
        if (g->estado == AR_ST_AGENDADO) arAgendadoTexto(g, 1, pl, sizeof pl);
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
            TxtLinha tc = txt_linha_corta_cru(TXT_G20M, g->casa, 248, 250, 252, 255, hr.w * 0.30f);
            TxtLinha tf = txt_linha_corta_cru(TXT_G20M, g->fora, 248, 250, 252, 255, hr.w * 0.30f);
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

      // Opcoes de assistir no rodape do hero
      {
        float by = hr.y + hr.h - 110.0f, bh = 84.0f, gap = 10.0f;
        float bw = (hr.w - 48.0f - gap * (nB - 1)) / (float)(nB > 0 ? nB : 1);
        float bx = hr.x + 24.0f;
        TxtLinha tw = txt_linha(TXT_PG_FIM, i18n("ASSISTIR"), 150, 165, 184, 255);
        txt_desenhar(tw, hr.x + 24.0f, by - 24.0f);
        for (i = 0; i < nB; i++) {
          int opt = opts[i];
          GfxRect br = { bx, by, bw, bh };
          int f = (arZona == AR_ZONA_HERO && arFocoPhBot == i);
          const char *t1s = "", *t2s = "";
          if (opt == 0) {
            gfx_cor(br, 14.0f / bh, 0.24f, 0.86f, 0.59f, f ? 0.95f : 0.78f);
            t1s = arPhHeroCanal.nome; t2s = i18n("Sua IPTV");
          } else if (opt == 1) {
            gfx_cor(br, 14.0f / bh, 0.26f, 0.10f, 0.12f, f ? 0.95f : 0.80f);
            t1s = i18n("YouTube ao vivo"); t2s = i18n("Toca no LegacyTube");
          } else if (opt == 2) {
            gfx_cor(br, 14.0f / bh, 0.12f, 0.18f, 0.30f, f ? 0.95f : 0.80f);
            t1s = "Facebook"; t2s = i18n(celular() ? "Abrir no app" : "Escaneie com o celular");
          } else if (opt == 3) {
            gfx_cor(br, 14.0f / bh, 0.14f, 0.16f, 0.22f, f ? 0.95f : 0.80f);
            t1s = "Pilipinas Live"; t2s = i18n("Abrir no app");
          } else {
            gfx_cor(br, 14.0f / bh, 1.0f, 1.0f, 1.0f, f ? 0.16f : 0.07f);
            t1s = i18n("Editar fontes"); t2s = "YouTube / FB";
          }
          if (f) gfx_anel_fora(br, 14.0f / bh, 3.0f, 2.5f, 1.0f, 1.0f, 1.0f, 0.90f);
          {
            TxtLinha t1 = txt_linha_corta(TXT_G16B, t1s, opt == 0 ? 10 : 248, opt == 0 ? 18 : 250, opt == 0 ? 16 : 252, 255, bw - 18.0f);
            TxtLinha t2 = txt_linha_corta(TXT_PG_FIM, t2s, opt == 0 ? 18 : 190, opt == 0 ? 36 : 202, opt == 0 ? 28 : 216, 255, bw - 18.0f);
            txt_desenhar(t1, br.x + 10.0f, br.y + 18.0f);
            txt_desenhar(t2, br.x + 10.0f, br.y + 46.0f);
          }
          alvo(br, clip, arFcHero, arAtPhHeroBtn, opt, heroJ);
          bx += bw + gap;
        }
      }
    }

    // 2. Lista "Hoje nos esportes PH" (mostra horario + fontes disponiveis)
    {
      float ly = rightY - arRolarY;
      TxtLinha th = txt_linha(TXT_G23B, i18n("Hoje nos esportes PH"), 248, 250, 252, 255);
      if (ly + 36.0f >= y && ly <= NV_TELA_H) txt_desenhar(th, rightX, ly);
      ly += 44.0f;
      for (i = 0; i < nPh; i++) {
        const ArJogo *g = &arJogos[phIdx[i]];
        const ArLigaInfo *li = ar_liga_info(g->ligaIdx);
        GfxRect r = { rightX, ly + i * 88.0f, rightW, 80.0f };
        int foco = (arZona == AR_ZONA_LISTA && arFocoLista == i);
        int lemb = arena_lembrete_ativo(g->id, NULL);
        char tit[180], qdo[40], sub[128], em[40] = "";
        if (r.y + r.h < y || r.y > NV_TELA_H) continue;
        gfx_cor(r, 14.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? 0.14f : 0.045f);
        if (foco) gfx_anel(r, 14.0f / r.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.80f);
        alvo(r, clip, arFcLista, arAtPhCard, i, phIdx[i]);
        if (g->emissoras[0]) {
          char *bar;
          snprintf(em, sizeof em, "%s", g->emissoras);
          bar = strchr(em, '|'); if (bar) *bar = 0;
        }
        arHoraCurta(g->inicio, qdo, sizeof qdo);
        if (g->somenteAgenda)
          snprintf(sub, sizeof sub, "%s \xc2\xb7 %s", qdo, i18n("só agenda"));
        else if (em[0])
          snprintf(sub, sizeof sub, "%s \xc2\xb7 %.24s \xc2\xb7 YouTube", qdo, em);
        else if (li && arLigaTemFb(li->liga, NULL, 0))
          snprintf(sub, sizeof sub, "%s \xc2\xb7 YouTube \xc2\xb7 Facebook", qdo);
        else
          snprintf(sub, sizeof sub, "%s \xc2\xb7 YouTube", qdo);
        {
          TxtLinha tb = txt_linha_cru(TXT_PG_FIM, g->liga, 16, 20, 24, 255);
          GfxRect br = { r.x + 14.0f, r.y + (r.h - 28.0f) * 0.5f, tb.w + 16.0f, 28.0f };
          gfx_cor(br, 6.0f / br.h, 0.24f, 0.86f, 0.59f, 0.90f);
          txt_desenhar(tb, br.x + 8.0f, br.y + (br.h - tb.h) * 0.5f);
          snprintf(tit, sizeof tit, "%s vs %s", g->casa, g->fora);
          {
            TxtLinha tt = txt_linha_corta_cru(TXT_G20M, tit, 248, 250, 252, 255, r.w - br.w - 150.0f);
            TxtLinha tq = txt_linha_corta(TXT_PG_FIM, sub, 169, 182, 198, 255, r.w - br.w - 150.0f);
            TxtLinha tl = txt_linha(TXT_PG_FIM, i18n(lemb ? "Lembrete ligado" : "Lembrar"),
                                    lemb ? 246 : 169, lemb ? 200 : 182, lemb ? 70 : 198, 255);
            txt_desenhar(tt, br.x + br.w + 14.0f, r.y + 14.0f);
            txt_desenhar(tq, br.x + br.w + 14.0f, r.y + 46.0f);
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

// --- PH Watch sheet (TV D-pad + Phone mockup Phone-PH-game-Watch-options.png) ---
static void arDesenharModalPhWatch(GfxRect m, GfxRect clip) {
  float y = m.y + 24.0f, bh = 84.0f;
  int lemb = arena_lembrete_ativo(arPhWatchJogo.id, NULL);
  int esc = ajustes_arena_esconder_placar();
  int opts[6], n = arPhWatchOpcoes(opts, 6), i;

  // Cabecalho < PH Sports + jogo com escudos e placar
  {
    char vol[48], meta[96], pc[20], pf[20], pl[48];
    float wVol;
    snprintf(vol, sizeof vol, "< %s", i18n("PH Sports"));
    wVol = botao_largura(vol, NULL, 0);
    botao_pilula((GfxRect){ m.x + 28.0f, y, wVol, chipH() }, vol, NULL, 0.0f, 0, 0, 1.0f);
    alvo((GfxRect){ m.x + 28.0f, y, wVol, chipH() }, clip, NULL, arAtFecharModal, 0, 0);
    y += chipH() + 14.0f;

    snprintf(meta, sizeof meta, "%s \xc2\xb7 %s",
             arPhWatchJogo.estado == AR_ST_VIVO ? (arPhWatchJogo.relogio[0] ? arPhWatchJogo.relogio : i18n("AO VIVO")) : arPhWatchJogo.liga,
             arPhWatchJogo.liga);
    {
      TxtLinha tm = txt_linha_corta(TXT_G16B, meta, arPhWatchJogo.estado == AR_ST_VIVO ? 255 : 169,
                                    arPhWatchJogo.estado == AR_ST_VIVO ? 110 : 182, arPhWatchJogo.estado == AR_ST_VIVO ? 110 : 198, 255, m.w - 56.0f);
      txt_desenhar(tm, m.x + (m.w - tm.w) * 0.5f, y);
    }
    y += 30.0f;

    ar_mascarar_placar(esc, arPhWatchJogo.casaPlacar, pc, sizeof pc);
    ar_mascarar_placar(esc, arPhWatchJogo.foraPlacar, pf, sizeof pf);
    if (arPhWatchJogo.estado == AR_ST_AGENDADO) arHoraCurta(arPhWatchJogo.inicio, pl, sizeof pl);
    else snprintf(pl, sizeof pl, "%s \xe2\x80\x93 %s", pc[0] ? pc : "-", pf[0] ? pf : "-");
    arDesenharEscudo(m.x + m.w * 0.22f, y + 36.0f, 64.0f, arPhWatchJogo.casa, arPhWatchJogo.casaSigla, arPhWatchJogo.casaLogo, arPhWatchJogo.casaCor);
    arDesenharEscudo(m.x + m.w * 0.78f, y + 36.0f, 64.0f, arPhWatchJogo.fora, arPhWatchJogo.foraSigla, arPhWatchJogo.foraLogo, arPhWatchJogo.foraCor);
    {
      TxtLinha tp = txt_linha(TXT_AJ_TIT28, pl, 255, 255, 255, 255);
      TxtLinha tc = txt_linha_corta_cru(TXT_G18M, arPhWatchJogo.casa, 248, 250, 252, 255, m.w * 0.34f);
      TxtLinha tf = txt_linha_corta_cru(TXT_G18M, arPhWatchJogo.fora, 248, 250, 252, 255, m.w * 0.34f);
      txt_desenhar(tp, m.x + (m.w - tp.w) * 0.5f, y + 36.0f - tp.h * 0.5f);
      txt_desenhar(tc, m.x + m.w * 0.22f - tc.w * 0.5f, y + 74.0f);
      txt_desenhar(tf, m.x + m.w * 0.78f - tf.w * 0.5f, y + 74.0f);
    }
    y += 116.0f;
  }

  {
    TxtLinha tt = txt_linha(TXT_G23B, i18n("Assistir a este jogo"), 248, 250, 252, 255);
    txt_desenhar(tt, m.x + 28.0f, y);
    y += 46.0f;
  }

  for (i = 0; i < n; i++) {
    int opt = opts[i];
    GfxRect r = { m.x + 28.0f, y, m.w - 56.0f, bh };
    int foco = (arFocoModal == i);
    const char *ic = "aj_play", *t1s = "", *t2s = "";
    if (r.y + r.h > m.y + m.h - 12.0f) break;
    if (opt == 0) {
      gfx_cor(r, 16.0f / bh, 0.24f, 0.86f, 0.59f, 0.94f);
      ic = "aj_tv"; t1s = arPhWatchCanal.nome; t2s = i18n("Seu canal de IPTV");
    } else if (opt == 1) {
      gfx_cor(r, 16.0f / bh, 1.0f, 1.0f, 1.0f, foco ? 0.16f : 0.08f);
      ic = "aj_play"; t1s = i18n("YouTube ao vivo"); t2s = i18n("Toca no LegacyTube");
    } else if (opt == 2) {
      gfx_cor(r, 16.0f / bh, 1.0f, 1.0f, 1.0f, foco ? 0.16f : 0.08f);
      ic = "aj_globe"; t1s = "Facebook"; t2s = i18n(celular() ? "Abrir no app" : "Escaneie com o celular");
    } else if (opt == 4) {
      gfx_cor(r, 16.0f / bh, 1.0f, 1.0f, 1.0f, foco ? 0.16f : 0.08f);
      ic = "aj_monitor-play"; t1s = "Pilipinas Live"; t2s = i18n("Abrir no app");
    } else {
      gfx_cor(r, 16.0f / bh, 1.0f, 1.0f, 1.0f, foco ? 0.16f : 0.08f);
      ic = "aj_bell"; t1s = i18n(lemb ? "Lembrete ligado" : "Lembrar"); t2s = "";
    }
    if (foco) gfx_anel_fora(r, 16.0f / bh, 3.0f, 2.5f, 1.0f, 1.0f, 1.0f, 0.90f);
    alvo(r, clip, arFcModal, arAtPhWatchOpt, opt, 0);
    gfx_icone((GfxRect){ r.x + 20.0f, r.y + (r.h - 26.0f) * 0.5f, 26.0f, 26.0f }, ic,
              opt == 0 ? 0.04f : 0.96f, opt == 0 ? 0.08f : 0.97f, opt == 0 ? 0.06f : 0.99f, 0.95f);
    {
      TxtLinha t1 = txt_linha_corta(TXT_G20M, t1s, opt == 0 ? 10 : 248, opt == 0 ? 18 : 250, opt == 0 ? 16 : 252, 255, r.w - 84.0f);
      if (t2s[0]) {
        TxtLinha t2 = txt_linha_corta(TXT_PG_FIM, t2s, opt == 0 ? 18 : 169, opt == 0 ? 36 : 182, opt == 0 ? 28 : 198, 255, r.w - 84.0f);
        txt_desenhar(t1, r.x + 62.0f, r.y + 16.0f);
        txt_desenhar(t2, r.x + 62.0f, r.y + 46.0f);
      } else {
        txt_desenhar(t1, r.x + 62.0f, r.y + (r.h - t1.h) * 0.5f);
      }
    }
    y += bh + 12.0f;
  }
}

// --- Editor de fontes PH (YouTube / Facebook por liga) -------------------------
static void arAtPhEditarFonte(int idx, int campo) {
  ArPhFonte fs[AR_MAX_PH_LIGAS];
  int nf = arena_ph_fontes_obter(fs, AR_MAX_PH_LIGAS);
  if (idx < 0 || idx >= nf) return;
  arPhEditLiga = idx;
  arPhEditCampo = campo;
  teclado_abrir_com(campo == 0 ? "YouTube ao vivo" : "Facebook",
                    campo == 0 ? "URLs dos canais separados por | (vazio remove)." : "URL https://www.facebook.com/... (vazio remove).",
                    campo == 0 ? 240 : 150, TECLADO_ALFA_URL, campo == 0 ? fs[idx].ytCanais : fs[idx].fbUrl);
  teclado_permitir_vazio(1);
}

static int arTeclaPhFontes(SDL_Keycode k, int voltar, int ok) {
  int nf = arena_ph_fontes_obter(NULL, 0);
  int tot = nf * 2;
  if (voltar) { arFecharModal(); return 1; }
  if (arFocoModal >= tot) arFocoModal = tot > 0 ? tot - 1 : 0;
  if (k == SDLK_UP && arFocoModal >= 2) arFocoModal -= 2;
  else if (k == SDLK_DOWN && arFocoModal + 2 < tot) arFocoModal += 2;
  else if (k == SDLK_LEFT && (arFocoModal % 2) == 1) arFocoModal--;
  else if (k == SDLK_RIGHT && (arFocoModal % 2) == 0 && arFocoModal + 1 < tot) arFocoModal++;
  else if (ok && tot > 0) arAtPhEditarFonte(arFocoModal / 2, arFocoModal % 2);
  return 1;
}

static void arDesenharModalPhFontes(GfxRect m, GfxRect clip) {
  ArPhFonte fs[AR_MAX_PH_LIGAS];
  int nf = arena_ph_fontes_obter(fs, AR_MAX_PH_LIGAS), i;
  float y = m.y + 28.0f, lh = 96.0f;
  {
    TxtLinha tt = txt_linha_corta(TXT_G23B, i18n("Editar fontes"), 248, 250, 252, 255, m.w - 140.0f);
    txt_desenhar(tt, m.x + 28.0f, y);
    alvo((GfxRect){ m.x + m.w - 72.0f, y - 6.0f, 52.0f, 52.0f }, clip, NULL, arAtFecharModal, 0, 0);
    gfx_icone((GfxRect){ m.x + m.w - 58.0f, y + 4.0f, 28.0f, 28.0f }, "aj_x", 1.0f, 1.0f, 1.0f, 0.75f);
  }
  y += 56.0f;
  for (i = 0; i < nf; i++) {
    float half = (m.w - 68.0f) * 0.5f;
    GfxRect r0 = { m.x + 28.0f, y, half, lh };
    GfxRect r1 = { m.x + 40.0f + half, y, half, lh };
    int f0 = (arFocoModal == i * 2), f1 = (arFocoModal == i * 2 + 1);
    if (y + lh > m.y + m.h - 16.0f) break;
    gfx_cor(r0, 14.0f / lh, 1.0f, 1.0f, 1.0f, f0 ? 0.16f : 0.06f);
    if (f0) gfx_anel(r0, 14.0f / lh, 2.0f, 1.0f, 1.0f, 1.0f, 0.85f);
    alvo(r0, clip, arFcModal, arAtPhEditarFonte, i, 0);
    {
      char cab[48];
      snprintf(cab, sizeof cab, "%s \xc2\xb7 YouTube", fs[i].ligaSlug);
      TxtLinha t1 = txt_linha(TXT_G16B, cab, 248, 250, 252, 255);
      TxtLinha t2 = txt_linha_corta(TXT_PG_FIM, fs[i].ytCanais[0] ? fs[i].ytCanais : i18n("Não configurada"), 169, 182, 198, 255, r0.w - 28.0f);
      txt_desenhar(t1, r0.x + 14.0f, r0.y + 18.0f);
      txt_desenhar(t2, r0.x + 14.0f, r0.y + 52.0f);
    }
    gfx_cor(r1, 14.0f / lh, 1.0f, 1.0f, 1.0f, f1 ? 0.16f : 0.06f);
    if (f1) gfx_anel(r1, 14.0f / lh, 2.0f, 1.0f, 1.0f, 1.0f, 0.85f);
    alvo(r1, clip, arFcModal, arAtPhEditarFonte, i, 1);
    {
      char cab[48];
      snprintf(cab, sizeof cab, "%s \xc2\xb7 Facebook", fs[i].ligaSlug);
      TxtLinha t1 = txt_linha(TXT_G16B, cab, 248, 250, 252, 255);
      TxtLinha t2 = txt_linha_corta(TXT_PG_FIM, fs[i].fbUrl[0] ? fs[i].fbUrl : i18n("Não configurada"), 169, 182, 198, 255, r1.w - 28.0f);
      txt_desenhar(t1, r1.x + 14.0f, r1.y + 18.0f);
      txt_desenhar(t2, r1.x + 14.0f, r1.y + 52.0f);
    }
    y += lh + 12.0f;
  }
}

// --- TV Facebook QR popup (cached per URL, SHOULD 16) -------------------------
static void arDesenharModalFbQr(void) {
  float cw = 540.0f, ch = 220.0f;
  GfxRect card = { NV_TELA_W - cw - 48.0f, NV_TELA_H - ch - 48.0f, cw, ch };
  GfxRect tela = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H };
  ponteiro_camada();
  alvo(tela, tela, NULL, arAtFecharModal, 0, 0);
  alvo(card, tela, NULL, NULL, 0, 0);
  gfx_cor(tela, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f);
  gfx_cor(card, 22.0f / ch, 0.97f, 0.98f, 0.99f, 1.0f);

  if (strcmp(arFbQrCacheUrl, arFbQrUrl) != 0) {
    snprintf(arFbQrCacheUrl, sizeof arFbQrCacheUrl, "%s", arFbQrUrl);
    if (!qr_gerar(&arFbQrCache, arFbQrUrl)) arFbQrCache.lado = 0;
  }
  if (arFbQrCache.lado > 0) {
    float qSize = 168.0f, qx = card.x + 26.0f, qy = card.y + (ch - qSize) * 0.5f;
    float cel = qSize / (float)arFbQrCache.lado;
    int ix, iy;
    for (iy = 0; iy < arFbQrCache.lado; iy++) {
      for (ix = 0; ix < arFbQrCache.lado; ix++) {
        if (qr_modulo(&arFbQrCache, ix, iy))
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
