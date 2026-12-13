// LEGACY ARENA: interface TV (docs/mockups/Arena.dc.html) e Celular
// (ArenaPhone.dc.html), incluida em jogosui.c. Reaproveita o painel de links
// dos addons (desenharJogo / abrirJogo), cores/iniciais de escudos e helpers de
// toque/foco de jogosui.c.

enum { AR_ABA_MINHA = 0, AR_ABA_VIVO, AR_ABA_AGENDA, AR_ABA_LIGAS, AR_ABA_CLASSIF, AR_ABA_ADDONS, AR_ABA_N };
enum { AR_MOD_NADA = 0, AR_MOD_CENTRAL = 1, AR_MOD_TIMES = 2 };
enum { AR_ZONA_ABAS = 0, AR_ZONA_HERO, AR_ZONA_VIVO, AR_ZONA_PROX, AR_ZONA_LISTA };

static int     arAba = AR_ABA_MINHA;
static int     arModal = AR_MOD_NADA;
static int     arZona = AR_ZONA_HERO;
static int     arFocoAba, arFocoHero, arFocoVivo, arFocoProx, arFocoLista;
static int     arDia = 0;                 // 0 = hoje, 1 = amanha, 2 = +2d
static int     arLigaSel = 0;             // liga selecionada em Classificacao / Seguir times
static int     arFocoModal;
static float   arRolarY, arRolarModal;
static ArJogo  arJogos[AR_MAX_JOGOS];
static int     arNJogos;
static ArJogo  arCentralJogo;
static int     arCentralAddon = -1;
static ArCanal arCentralCanal;
static ArCanal arPedidoCanal;
static int     arTemPedidoCanal;
static Uint32  arProxCopia;
static int     arHeroIdx = -1;            // indice em arJogos[]
static int     arHeroAddon = -1;          // indice em lista[] (addons)
static ArCanal arHeroCanal;
static Uint32  arHeroCanalEm;

static void arResetar(void) {
  arAba = AR_ABA_MINHA; arModal = AR_MOD_NADA; arZona = AR_ZONA_HERO;
  arFocoAba = arFocoHero = arFocoVivo = arFocoProx = arFocoLista = arFocoModal = 0;
  arRolarY = arRolarModal = 0.0f;
  arDia = 0; arTemPedidoCanal = 0; arProxCopia = 0; arHeroCanalEm = 0;
}

// Helpers de texto/formatacao da Arena.
static void arHoraCurta(time_t t, char *dst, size_t n) {
  struct tm lt, agoraTm;
  time_t ag = time(NULL);
  if (!t) { dst[0] = 0; return; }
#ifdef _WIN32
  localtime_s(&lt, &t);
  localtime_s(&agoraTm, &ag);
#else
  localtime_r(&t, &lt);
  localtime_r(&ag, &agoraTm);
#endif
  if (lt.tm_yday == agoraTm.tm_yday && lt.tm_year == agoraTm.tm_year)
    snprintf(dst, n, "%s %02d:%02d", i18n("Hoje"), lt.tm_hour, lt.tm_min);
  else {
    static const char *const dias[] = { "Dom", "Seg", "Ter", "Qua", "Qui", "Sex", "Sáb" };
    int d = (lt.tm_wday >= 0 && lt.tm_wday < 7) ? lt.tm_wday : 0;
    snprintf(dst, n, "%s %02d:%02d", i18n(dias[d]), lt.tm_hour, lt.tm_min);
  }
}

static void arAtualizarDados(Uint32 agora) {
  if (arProxCopia && agora < arProxCopia) return;
  arProxCopia = agora + 500u;
  arNJogos = arena_jogos(arJogos, AR_MAX_JOGOS);

  // Escolhe o jogo em destaque: primeiro ao vivo de time seguido, senao primeiro ao vivo,
  // senao primeiro agendado.
  {
    int best = -1, i;
    for (i = 0; i < arNJogos; i++)
      if (arJogos[i].estado == AR_ST_VIVO && arena_jogo_de_seguido(&arJogos[i])) { best = i; break; }
    if (best < 0)
      for (i = 0; i < arNJogos; i++)
        if (arJogos[i].estado == AR_ST_VIVO) { best = i; break; }
    if (best < 0 && arNJogos > 0) best = 0;
    if (best != arHeroIdx || !arHeroCanalEm || agora - arHeroCanalEm > 5000u) {
      arHeroIdx = best;
      arHeroCanalEm = agora;
      memset(&arHeroCanal, 0, sizeof arHeroCanal);
      arHeroAddon = -1;
      if (arHeroIdx >= 0) {
        arena_casar_canal(&arJogos[arHeroIdx], &arHeroCanal);
        arHeroAddon = arena_vincular_addon(&arJogos[arHeroIdx], lista, nLista);
        if (arHeroAddon >= 0) jogos_links_pedir(lista[arHeroAddon].id);
      }
    }
  }
}

static void arAbrirCentral(const ArJogo *j) {
  if (!j) return;
  arCentralJogo = *j;
  arCentralAddon = arena_vincular_addon(j, lista, nLista);
  if (arCentralAddon >= 0) jogos_links_pedir(lista[arCentralAddon].id);
  memset(&arCentralCanal, 0, sizeof arCentralCanal);
  arena_casar_canal(j, &arCentralCanal);
  arena_pedir_resumo(j->ligaIdx, j->id);
  arModal = AR_MOD_CENTRAL;
  arFocoModal = 0;
  arRolarModal = 0.0f;
}

static void arAbrirTimesModal(void) {
  arModal = AR_MOD_TIMES;
  arFocoModal = 0;
  arRolarModal = 0.0f;
  arena_pedir_times(arLigaSel);
}

static void arAbrirLinksDe(int addonIdx) {
  if (addonIdx >= 0 && addonIdx < nLista) {
    arModal = AR_MOD_NADA;
    abrirJogo(lista[addonIdx].id);
  } else {
    arModal = AR_MOD_NADA;
    arAba = AR_ABA_ADDONS;
    arZona = AR_ZONA_LISTA;
  }
}

static void arPedirCanal(const ArCanal *c) {
  if (!c || !c->valido) return;
  arPedidoCanal = *c;
  arTemPedidoCanal = 1;
}

static int arColetarAoVivo(int *idx, int max) {
  int i, n = 0;
  for (i = 0; i < arNJogos && n < max; i++)
    if (arJogos[i].estado == AR_ST_VIVO && i != arHeroIdx) idx[n++] = i;
  if (!n && arHeroIdx >= 0 && arJogos[arHeroIdx].estado == AR_ST_VIVO && max > 0)
    idx[n++] = arHeroIdx;
  return n;
}

static int arColetarProximos(int *idx, int max) {
  int i, n = 0;
  // Primeiro jogos agendados de times seguidos, depois outros agendados.
  for (i = 0; i < arNJogos && n < max; i++)
    if (arJogos[i].estado == AR_ST_AGENDADO && arena_jogo_de_seguido(&arJogos[i])) idx[n++] = i;
  for (i = 0; i < arNJogos && n < max; i++)
    if (arJogos[i].estado == AR_ST_AGENDADO && !arena_jogo_de_seguido(&arJogos[i])) idx[n++] = i;
  return n;
}

// --- clique/toque ponteiro ----------------------------------------------------
static void arPtAba(int i, int b) {
  (void)b;
  if (i == AR_ABA_N) {
    ajustes_arena_esconder_placar_alternar();
    return;
  }
  if (i >= 0 && i < AR_ABA_N) {
    arAba = i; arFocoAba = i; arRolarY = 0.0f; arFocoLista = 0;
    if (arAba == AR_ABA_CLASSIF) arena_pedir_classif(arLigaSel);
    if (arAba == AR_ABA_AGENDA) arena_pedir_dia(arDia);
  }
}
static void arPtHeroBtn(int i, int b) {
  (void)b;
  if (arHeroIdx < 0) {
    if (destaque >= 0) abrirJogo(lista[destaque].id);
    return;
  }
  if (i == 0) {
    if (arHeroCanal.valido) arPedirCanal(&arHeroCanal);
    else if (arHeroAddon >= 0) arAbrirLinksDe(arHeroAddon);
    else arAbrirCentral(&arJogos[arHeroIdx]);
  } else if (i == 1) {
    if (celular() && castui_pode_enviar()) castui_abrir_envio();
    else arAbrirLinksDe(arHeroAddon);
  } else if (i == 2) {
    arAbrirCentral(&arJogos[arHeroIdx]);
  }
}
static void arPtVivo(int i, int b) { (void)b; if (i >= 0 && i < arNJogos) arAbrirCentral(&arJogos[i]); }
static void arPtProx(int i, int b) {
  (void)b;
  if (i == -1) { arAbrirTimesModal(); return; }
  if (i >= 0 && i < arNJogos) {
    int lig = arena_lembrete_alternar(&arJogos[i]);
    ilha_avisar("arena", ILHA_INFO, "aj_bell",
                i18n(lig ? "Lembrete ativado." : "Lembrete removido."), 2600u, 0);
  }
}
static void arPtDia(int d, int b) { (void)b; arDia = d; arFocoLista = 0; arRolarY = 0.0f; arena_pedir_dia(d); }
static void arPtLiga(int idx, int b) {
  (void)b;
  if (idx < 0 || idx >= ar_ligas_n()) return;
  if (arAba == AR_ABA_LIGAS) {
    arena_liga_favorita_alternar(idx);
    arena_pedir_liga(idx);
  } else {
    arLigaSel = idx;
    arena_pedir_classif(idx);
  }
}
static void arPtCentralBtn(int i, int b) {
  (void)b;
  if (i == -1) { arModal = AR_MOD_NADA; return; }
  if (i == 0) {
    if (arCentralCanal.valido) { arModal = AR_MOD_NADA; arPedirCanal(&arCentralCanal); }
    else arAbrirLinksDe(arCentralAddon);
  } else if (i == 1) {
    arAbrirLinksDe(arCentralAddon);
  } else if (i == 2) {
    int lig = arena_lembrete_alternar(&arCentralJogo);
    ilha_avisar("arena", ILHA_INFO, "aj_bell",
                i18n(lig ? "Lembrete ativado." : "Lembrete removido."), 2600u, 0);
  } else if (i == 3) {
    char ch[48];
    snprintf(ch, sizeof ch, "%d:%s", arCentralJogo.ligaIdx, arCentralJogo.casaId[0] ? arCentralJogo.casaId : arCentralJogo.casa);
    arena_seguir_alternar(ch, arCentralJogo.casa, arCentralJogo.casaSigla, arCentralJogo.ligaIdx);
  } else if (i == 4) {
    char ch[48];
    snprintf(ch, sizeof ch, "%d:%s", arCentralJogo.ligaIdx, arCentralJogo.foraId[0] ? arCentralJogo.foraId : arCentralJogo.fora);
    arena_seguir_alternar(ch, arCentralJogo.fora, arCentralJogo.foraSigla, arCentralJogo.ligaIdx);
  }
}
static void arPtTime(int i, int b) {
  ArTime tms[AR_MAX_TIMES_LIGA];
  int nt = arena_times(arLigaSel, tms, AR_MAX_TIMES_LIGA, NULL);
  (void)b;
  if (i == -2) { arModal = AR_MOD_NADA; return; }
  if (i < -10) {
    int l = -(i + 11);
    if (l >= 0 && l < ar_ligas_n()) { arLigaSel = l; arFocoModal = 0; arRolarModal = 0.0f; arena_pedir_times(l); }
    return;
  }
  if (i >= 0 && i < nt) {
    char ch[48];
    snprintf(ch, sizeof ch, "%d:%s", tms[i].ligaIdx, tms[i].id[0] ? tms[i].id : tms[i].nome);
    arena_seguir_alternar(ch, tms[i].nome, tms[i].sigla, tms[i].ligaIdx);
  }
}

// --- teclado (D-pad) da Legacy Arena ------------------------------------------
static int arTecla(SDL_Keycode k) {
  if (arModal == AR_MOD_CENTRAL) {
    if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE) { arModal = AR_MOD_NADA; return 1; }
    if (k == SDLK_LEFT && arFocoModal > 0) arFocoModal--;
    else if (k == SDLK_RIGHT && arFocoModal < 4) arFocoModal++;
    else if (k == SDLK_UP) { arRolarModal -= 80.0f; if (arRolarModal < 0.0f) arRolarModal = 0.0f; }
    else if (k == SDLK_DOWN) arRolarModal += 80.0f;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) arPtCentralBtn(arFocoModal, 0);
    return 1;
  }
  if (arModal == AR_MOD_TIMES) {
    ArTime tms[AR_MAX_TIMES_LIGA];
    int nt = arena_times(arLigaSel, tms, AR_MAX_TIMES_LIGA, NULL);
    if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE) { arModal = AR_MOD_NADA; return 1; }
    if (k == SDLK_LEFT && arLigaSel > 0) { arLigaSel--; arFocoModal = 0; arRolarModal = 0.0f; arena_pedir_times(arLigaSel); }
    else if (k == SDLK_RIGHT && arLigaSel + 1 < ar_ligas_n()) { arLigaSel++; arFocoModal = 0; arRolarModal = 0.0f; arena_pedir_times(arLigaSel); }
    else if (k == SDLK_UP && arFocoModal > 0) arFocoModal--;
    else if (k == SDLK_DOWN && arFocoModal + 1 < nt) arFocoModal++;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) arPtTime(arFocoModal, 0);
    return 1;
  }
  if (arAba == AR_ABA_ADDONS) {
    if (k == SDLK_UP && fileira == R_FILTROS) { arZona = AR_ZONA_ABAS; arFocoAba = AR_ABA_ADDONS; return 1; }
    if (arZona == AR_ZONA_ABAS) {
      if (k == SDLK_LEFT) { if (arFocoAba > 0) arFocoAba--; else sair = 1; return 1; }
      if (k == SDLK_RIGHT && arFocoAba < AR_ABA_N) { arFocoAba++; return 1; }
      if (k == SDLK_DOWN) { arZona = AR_ZONA_LISTA; return 1; }
      if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { arPtAba(arFocoAba, 0); return 1; }
      if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE) { sair = 1; return 1; }
    }
    return 0;   // jogosui.c trata o painel de addons normalmente
  }

  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE) { sair = 1; return 1; }

  if (arZona == AR_ZONA_ABAS) {
    if (k == SDLK_LEFT) { if (arFocoAba > 0) arFocoAba--; else sair = 1; }
    else if (k == SDLK_RIGHT) { if (arFocoAba < AR_ABA_N) arFocoAba++; else pediuRelogio = 1; }
    else if (k == SDLK_DOWN) { arZona = (arAba == AR_ABA_MINHA) ? AR_ZONA_HERO : AR_ZONA_LISTA; }
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) arPtAba(arFocoAba, 0);
    return 1;
  }

  if (arAba == AR_ABA_MINHA) {
    int vivoIdx[8], nVivo = arColetarAoVivo(vivoIdx, 6);
    int proxIdx[8], nProx = arColetarProximos(proxIdx, 4);
    if (arZona == AR_ZONA_HERO) {
      if (k == SDLK_UP) arZona = AR_ZONA_ABAS;
      else if (k == SDLK_DOWN) arZona = nProx > 0 ? AR_ZONA_PROX : (nVivo > 0 ? AR_ZONA_VIVO : AR_ZONA_HERO);
      else if (k == SDLK_LEFT) { if (arFocoHero > 0) arFocoHero--; else sair = 1; }
      else if (k == SDLK_RIGHT) {
        int maxB = celular() ? 1 : 2;
        if (arFocoHero < maxB) arFocoHero++;
        else if (!estreita() && nVivo > 0) { arZona = AR_ZONA_VIVO; arFocoVivo = 0; }
      } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) arPtHeroBtn(arFocoHero, 0);
    } else if (arZona == AR_ZONA_VIVO) {
      if (k == SDLK_LEFT) arZona = AR_ZONA_HERO;
      else if (k == SDLK_UP) { if (arFocoVivo > 0) arFocoVivo--; else arZona = AR_ZONA_ABAS; }
      else if (k == SDLK_DOWN) { if (arFocoVivo + 1 < nVivo) arFocoVivo++; else if (nProx > 0) arZona = AR_ZONA_PROX; }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { if (arFocoVivo < nVivo) arAbrirCentral(&arJogos[vivoIdx[arFocoVivo]]); }
    } else {   // AR_ZONA_PROX
      if (k == SDLK_UP) arZona = AR_ZONA_HERO;
      else if (k == SDLK_LEFT) { if (arFocoProx > 0) arFocoProx--; else sair = 1; }
      else if (k == SDLK_RIGHT) { if (arFocoProx < nProx) arFocoProx++; }   // nProx = "editar times"
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        if (arFocoProx < nProx) arPtProx(proxIdx[arFocoProx], 0);
        else arAbrirTimesModal();
      }
    }
    return 1;
  }

  // Abas de lista: Ao vivo, Agenda, Ligas, Classificacao.
  if (arAba == AR_ABA_VIVO || arAba == AR_ABA_AGENDA) {
    int itens[AR_MAX_JOGOS], nIt = 0, i;
    for (i = 0; i < arNJogos && nIt < AR_MAX_JOGOS; i++) {
      if (arAba == AR_ABA_VIVO && arJogos[i].estado != AR_ST_VIVO) continue;
      itens[nIt++] = i;
    }
    if (k == SDLK_UP) { if (arFocoLista > 0) arFocoLista--; else arZona = AR_ZONA_ABAS; }
    else if (k == SDLK_DOWN && arFocoLista + 1 < nIt) arFocoLista++;
    else if (k == SDLK_LEFT) {
      if (arAba == AR_ABA_AGENDA && arDia > 0) { arPtDia(arDia - 1, 0); }
      else sair = 1;
    } else if (k == SDLK_RIGHT && arAba == AR_ABA_AGENDA && arDia < 2) {
      arPtDia(arDia + 1, 0);
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (arFocoLista < nIt) arAbrirCentral(&arJogos[itens[arFocoLista]]);
    }
    return 1;
  }
  if (arAba == AR_ABA_LIGAS) {
    int nL = ar_ligas_n();
    if (k == SDLK_UP) { if (arFocoLista > 0) arFocoLista--; else arZona = AR_ZONA_ABAS; }
    else if (k == SDLK_DOWN && arFocoLista + 1 < nL) arFocoLista++;
    else if (k == SDLK_LEFT) sair = 1;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) arPtLiga(arFocoLista, 0);
    return 1;
  }
  if (arAba == AR_ABA_CLASSIF) {
    int nc = arena_classif(arLigaSel, NULL, 0, NULL);
    (void)nc;
    if (k == SDLK_UP) { if (arFocoLista > 0) arFocoLista--; else arZona = AR_ZONA_ABAS; }
    else if (k == SDLK_DOWN && arFocoLista + 1 < AR_MAX_CLASSIF) arFocoLista++;
    else if (k == SDLK_LEFT) { if (arLigaSel > 0) arPtLiga(arLigaSel - 1, 0); else sair = 1; }
    else if (k == SDLK_RIGHT && arLigaSel + 1 < ar_ligas_n()) arPtLiga(arLigaSel + 1, 0);
    return 1;
  }
  return 1;
}

// --- desenho da Legacy Arena ---------------------------------------------------
static void arDesenharEscudo(float cx, float cy, float d, const char *nome, const char *sigla) {
  float r, g, b;
  char ini[8];
  corTime(nome, &r, &g, &b);
  gfx_cor((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, r, g, b, 0.95f);
  gfx_anel((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, 2.5f, 1.0f, 1.0f, 1.0f, 0.24f);
  if (sigla && sigla[0]) snprintf(ini, sizeof ini, "%.4s", sigla);
  else jogos_iniciais(nome, ini, sizeof ini);
  {
    TxtLinha t = txt_linha(d >= 80.0f ? TXT_G21B : TXT_G16B, ini, 255, 255, 255, 255);
    txt_desenhar(t, cx - t.w * 0.5f, cy - t.h * 0.5f);
  }
}

static void arDesenharCabecalho(Uint32 agora) {
  float x = xConteudo(), lim = xRelogio(), y = NV_CHROME_TOP + 10.0f, h = chipH();
  int nVivo = arena_contar_ao_vivo(), esc = ajustes_arena_esconder_placar();
  GfxRect clip = { x - 8.0f, y - 8.0f, lim - x + 16.0f, h + 16.0f };
  static const char *const ABAS[AR_ABA_N] = { "Minha Arena", "Ao vivo", "Agenda", "Ligas", "Classificação", "Add-ons" };
  int i;

  // Brilho de fundo sutil (verde esmeralda + azul do mockup Arena.dc.html)
  if (!gfx_efeitos_minimos()) {
    gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W * 0.55f, 220.0f }, 0.0f, 0.24f, 0.86f, 0.59f, 0.05f);
    gfx_cor((GfxRect){ NV_TELA_W * 0.55f, 0.0f, NV_TELA_W * 0.45f, 220.0f }, 0.0f, 0.31f, 0.48f, 1.0f, 0.06f);
  }

  // Marca "LEGACY ARENA"
  {
    GfxRect ic = { x, y + (h - 42.0f) * 0.5f, 42.0f, 42.0f };
    TxtLinha t1 = txt_linha(TXT_G21B, "LEGACY ", 244, 247, 251, 255);
    TxtLinha t2 = txt_linha(TXT_G21B, "ARENA", 61, 220, 151, 255);
    gfx_cor(ic, 0.30f, 0.24f, 0.86f, 0.59f, 1.0f);
    gfx_icone((GfxRect){ ic.x + 9.0f, ic.y + 9.0f, 24.0f, 24.0f }, "aj_trophy", 0.03f, 0.06f, 0.10f, 0.95f);
    txt_desenhar(t1, ic.x + ic.w + 12.0f, y + (h - t1.h) * 0.5f);
    txt_desenhar(t2, ic.x + ic.w + 12.0f + t1.w, y + (h - t2.h) * 0.5f);
    x = ic.x + ic.w + 12.0f + t1.w + t2.w + 26.0f;
  }

  // Botao "Esconder placar · Off/On" a direita (antes do relogio)
  if (!celular()) {
    char rot[64];
    float bw;
    int focoEsc = (arZona == AR_ZONA_ABAS && arFocoAba == AR_ABA_N);
    snprintf(rot, sizeof rot, "%s \xc2\xb7 %s", i18n("Esconder placar"), i18n(esc ? "Ligado" : "Desligado"));
    bw = botao_largura(rot, NULL, esc);
    if (lim - bw > x + 120.0f) {
      GfxRect br = { lim - bw, y, bw, h };
      botao_pilula(br, rot, NULL, focoEsc ? 1.0f : 0.0f, esc, 0, 1.0f);
      alvo(br, clip, arPtAba, NULL, AR_ABA_N, 0);
      lim = br.x - 16.0f;
    }
  }

  // Pilulas das abas
  {
    float cx = estreita() ? xConteudo() : x;
    float cy = estreita() ? (y + h + 14.0f) : y;
    float cLim = estreita() ? xFim() : lim;
    GfxRect abClip = { cx - 8.0f, cy - 8.0f, cLim - cx + 16.0f, h + 16.0f };
    for (i = 0; i < AR_ABA_N; i++) {
      char rot[64];
      float bw;
      int ativo = (arAba == i), foco = (arZona == AR_ZONA_ABAS && arFocoAba == i);
      if (i == AR_ABA_VIVO && nVivo > 0) snprintf(rot, sizeof rot, "%s %d", i18n(ABAS[i]), nVivo);
      else snprintf(rot, sizeof rot, "%s", i18n(ABAS[i]));
      bw = botao_largura(rot, NULL, ativo);
      if (cx + bw > cLim) break;
      botao_pilula((GfxRect){ cx, cy, bw, h }, rot, NULL, foco ? 1.0f : 0.0f, ativo, 0, 1.0f);
      if (i == AR_ABA_VIVO && nVivo > 0 && !reduz()) {
        float pul = 0.55f + 0.45f * sinf((float)agora * 0.006f);
        gfx_cor((GfxRect){ cx + 10.0f, cy + h * 0.5f - 4.0f, 8.0f, 8.0f }, 0.5f, 1.0f, 0.30f, 0.31f, pul);
      }
      alvo((GfxRect){ cx, cy, bw, h }, abClip, arPtAba, NULL, i, 0);
      cx += bw + 10.0f;
    }
  }
}

static void arDesenharMinhaArena(Uint32 agora, float topoY) {
  float x0 = xConteudo(), wTot = xFim() - x0;
  int emp = estreita() || celular();
  int esc = ajustes_arena_esconder_placar();
  float heroW = emp ? wTot : (wTot * 0.64f);
  float heroH = emp ? 360.0f : 420.0f;
  float vivoX = emp ? x0 : (x0 + heroW + 24.0f);
  float vivoW = emp ? wTot : (wTot - heroW - 24.0f);
  float vivoY = emp ? (topoY + heroH + 22.0f) : topoY;
  GfxRect clip = { x0 - 12.0f, topoY - 8.0f, wTot + 24.0f, NV_TELA_H - topoY + 16.0f };
  int vivoIdx[8], nVivo = arColetarAoVivo(vivoIdx, 5);
  int proxIdx[8], nProx = arColetarProximos(proxIdx, 4);
  int i;

  gfx_recorte(clip.x, clip.y, clip.w, clip.h);

  // 1. DESTAQUE AO VIVO (Hero)
  {
    GfxRect hr = { x0, topoY - arRolarY, heroW, heroH };
    gfx_cor(hr, 26.0f / hr.h, 0.11f, 0.22f, 0.42f, 0.85f);
    gfx_anel(hr, 26.0f / hr.h, 2.0f, 1.0f, 1.0f, 1.0f, arZona == AR_ZONA_HERO ? 0.35f : 0.14f);
    if (arHeroIdx >= 0) {
      const ArJogo *j = &arJogos[arHeroIdx];
      char pCasa[20], pFora[20], meta[160], rkC[48] = "", rkF[48] = "", ord[12];
      float cy = hr.y + (emp ? 168.0f : 196.0f), crestD = emp ? 74.0f : 96.0f;
      float bh = botaoH(), by = hr.y + hr.h - bh - 24.0f, bx = hr.x + 28.0f;
      ar_mascarar_placar(esc, j->casaPlacar[0] ? j->casaPlacar : "0", pCasa, sizeof pCasa);
      ar_mascarar_placar(esc, j->foraPlacar[0] ? j->foraPlacar : "0", pFora, sizeof pFora);

      // Linha superior: selo LIVE + liga + selo IPTV
      {
        float tx = hr.x + 28.0f, ty = hr.y + 24.0f;
        char selo[48];
        if (j->estado == AR_ST_VIVO)
          snprintf(selo, sizeof selo, "%s%s%s", i18n("AO VIVO"), j->relogio[0] ? " \xc2\xb7 " : "", j->relogio);
        else
          arHoraCurta(j->inicio, selo, sizeof selo);
        {
          TxtLinha ts = txt_linha(TXT_G16B, selo, 255, 255, 255, 255);
          GfxRect sr = { tx, ty, ts.w + 22.0f, 34.0f };
          gfx_cor(sr, 0.25f, j->estado == AR_ST_VIVO ? 1.0f : 0.24f, j->estado == AR_ST_VIVO ? 0.30f : 0.86f,
                  j->estado == AR_ST_VIVO ? 0.31f : 0.59f, 0.95f);
          txt_desenhar(ts, sr.x + 11.0f, sr.y + (sr.h - ts.h) * 0.5f);
          tx += sr.w + 14.0f;
        }
        snprintf(meta, sizeof meta, "%s%s%s", j->liga, j->rodada[0] ? " \xc2\xb7 " : "", j->rodada);
        {
          TxtLinha tm = txt_linha_corta(TXT_G18M, meta, 221, 229, 238, 255, hr.x + hr.w - tx - 28.0f);
          txt_desenhar(tm, tx, ty + (34.0f - tm.h) * 0.5f);
          tx += tm.w + 14.0f;
        }
        if (arHeroCanal.valido && hr.x + hr.w - tx > 180.0f) {
          char ip[180];
          snprintf(ip, sizeof ip, "%s \xc2\xb7 %s", i18n("Na sua IPTV"), arHeroCanal.nome);
          {
            TxtLinha ti = txt_linha_corta(TXT_G16B, ip, 156, 240, 201, 255, hr.x + hr.w - tx - 44.0f);
            GfxRect ir = { tx, ty, ti.w + 22.0f, 34.0f };
            gfx_cor(ir, 0.5f, 0.24f, 0.86f, 0.59f, 0.18f);
            txt_desenhar(ti, ir.x + 11.0f, ir.y + (ir.h - ti.h) * 0.5f);
          }
        }
      }

      // 3 colunas: Casa | Placar + evento | Fora
      {
        float c1 = hr.x + hr.w * 0.20f, c2 = hr.x + hr.w * 0.50f, c3 = hr.x + hr.w * 0.80f;
        arDesenharEscudo(c1, cy - 22.0f, crestD, j->casa, j->casaSigla);
        arDesenharEscudo(c3, cy - 22.0f, crestD, j->fora, j->foraSigla);
        {
          TxtLinha tc = txt_linha_corta(TXT_G21B, j->casa, 244, 247, 251, 255, hr.w * 0.30f);
          TxtLinha tf = txt_linha_corta(TXT_G21B, j->fora, 244, 247, 251, 255, hr.w * 0.30f);
          txt_desenhar(tc, c1 - tc.w * 0.5f, cy + crestD * 0.5f - 8.0f);
          txt_desenhar(tf, c3 - tf.w * 0.5f, cy + crestD * 0.5f - 8.0f);
        }
        if (!emp) {
          ar_ord_pos(j->casaRank, ord, sizeof ord);
          snprintf(rkC, sizeof rkC, "%s%s%s", ord, (ord[0] && j->casaForma[0]) ? " \xc2\xb7 " : "", j->casaForma);
          ar_ord_pos(j->foraRank, ord, sizeof ord);
          snprintf(rkF, sizeof rkF, "%s%s%s", ord, (ord[0] && j->foraForma[0]) ? " \xc2\xb7 " : "", j->foraForma);
          if (rkC[0]) {
            TxtLinha t = txt_linha_corta(TXT_G16B, rkC, 201, 212, 225, 255, hr.w * 0.30f);
            txt_desenhar(t, c1 - t.w * 0.5f, cy + crestD * 0.5f + 22.0f);
          }
          if (rkF[0]) {
            TxtLinha t = txt_linha_corta(TXT_G16B, rkF, 201, 212, 225, 255, hr.w * 0.30f);
            txt_desenhar(t, c3 - t.w * 0.5f, cy + crestD * 0.5f + 22.0f);
          }
        }
        // Placar central (pisca em dourado por 1.8 s quando ha gol)
        {
          char pl[48];
          int pisca = (!esc && !reduz() && j->placarMudouEm && agora - j->placarMudouEm < 1800u);
          snprintf(pl, sizeof pl, "%s  \xe2\x80\x93  %s", pCasa, pFora);
          {
            TxtLinha tp = txt_linha(TXT_AJ_TIT28, pl, 255, 255, 255, 255);
            if (pisca) {
              float a = 1.0f - (float)(agora - j->placarMudouEm) / 1800.0f;
              gfx_cor((GfxRect){ c2 - tp.w * 0.5f - 16.0f, cy - tp.h * 0.5f - 20.0f, tp.w + 32.0f, tp.h + 16.0f },
                      0.3f, 0.95f, 0.76f, 0.19f, 0.45f * a);
            }
            txt_desenhar(tp, c2 - tp.w * 0.5f, cy - tp.h * 0.5f - 12.0f);
          }
          if (!esc && j->evento[0]) {
            TxtLinha te = txt_linha_corta(TXT_G16B, j->evento, 201, 212, 225, 255, hr.w * 0.42f);
            txt_desenhar(te, c2 - te.w * 0.5f, cy + 28.0f);
          }
        }
      }

      // Botoes de acao
      {
        char b0[120], b1[64], b2[48];
        float w0, w1, w2;
        if (arHeroCanal.valido) snprintf(b0, sizeof b0, "%s \xc2\xb7 %.24s", i18n("Assistir"), arHeroCanal.nome);
        else snprintf(b0, sizeof b0, "%s", i18n("Assistir"));
        if (celular() && castui_pode_enviar()) snprintf(b1, sizeof b1, "%s", i18n("Enviar para a TV"));
        else if (arHeroAddon >= 0 && lista[arHeroAddon].nLinks > 0)
          snprintf(b1, sizeof b1, i18n("Todos os %d links"), lista[arHeroAddon].nLinks);
        else snprintf(b1, sizeof b1, "%s", i18n("Ver links"));
        snprintf(b2, sizeof b2, "%s", i18n("Central do jogo"));

        w0 = botao_largura(b0, "play", 1);
        w1 = botao_largura(b1, NULL, 0);
        w2 = botao_largura(b2, NULL, 0);
        if (emp) { w0 = (hr.w - 68.0f) * 0.5f; w1 = w0; }
        botao_pilula((GfxRect){ bx, by, w0, bh }, b0, "play", arZona == AR_ZONA_HERO && arFocoHero == 0 ? 1.0f : 0.0f, 1, 0, 1.0f);
        alvo((GfxRect){ bx, by, w0, bh }, clip, arPtHeroBtn, NULL, 0, 0);
        bx += w0 + 12.0f;
        botao_pilula((GfxRect){ bx, by, w1, bh }, b1, NULL, arZona == AR_ZONA_HERO && arFocoHero == 1 ? 1.0f : 0.0f, 0, 0, 1.0f);
        alvo((GfxRect){ bx, by, w1, bh }, clip, arPtHeroBtn, NULL, 1, 0);
        if (!emp && bx + w1 + 12.0f + w2 <= hr.x + hr.w - 20.0f) {
          bx += w1 + 12.0f;
          botao_pilula((GfxRect){ bx, by, w2, bh }, b2, NULL, arZona == AR_ZONA_HERO && arFocoHero == 2 ? 1.0f : 0.0f, 0, 0, 1.0f);
          alvo((GfxRect){ bx, by, w2, bh }, clip, arPtHeroBtn, NULL, 2, 0);
        }
      }
    } else {
      const char *msg = arena_carregando() ? i18n("Carregando placares da Arena…")
                                           : i18n("Nenhum jogo ao vivo agora. Abra Add-ons ou Agenda.");
      TxtLinha tm = txt_linha_corta(TXT_V2_24, msg, 201, 212, 225, 255, hr.w - 64.0f);
      txt_desenhar(tm, hr.x + 32.0f, hr.y + hr.h * 0.5f - tm.h * 0.5f);
    }
  }

  // 2. PLACARES AO VIVO (coluna direita na TV, bloco empilhado no celular)
  {
    float rh = emp ? 78.0f : 68.0f;
    float vh = emp ? (60.0f + (nVivo > 0 ? nVivo : 1) * rh) : heroH;
    GfxRect vr = { vivoX, vivoY - arRolarY, vivoW, vh };
    gfx_cor(vr, 24.0f / vr.h, 1.0f, 1.0f, 1.0f, 0.05f);
    gfx_anel(vr, 24.0f / vr.h, 1.5f, 1.0f, 1.0f, 1.0f, 0.12f);
    {
      TxtLinha tt = txt_linha(TXT_G16B, i18n("PLACARES AO VIVO"), 135, 150, 168, 255);
      txt_desenhar(tt, vr.x + 22.0f, vr.y + 18.0f);
    }
    for (i = 0; i < nVivo; i++) {
      const ArJogo *g = &arJogos[vivoIdx[i]];
      GfxRect r = { vr.x + 14.0f, vr.y + 50.0f + i * rh, vr.w - 28.0f, rh - 6.0f };
      int foco = (arZona == AR_ZONA_VIVO && arFocoVivo == i);
      char pc[20], pf[20];
      ar_mascarar_placar(esc, g->casaPlacar, pc, sizeof pc);
      ar_mascarar_placar(esc, g->foraPlacar, pf, sizeof pf);
      if (foco) {
        gfx_cor(r, 14.0f / r.h, 1.0f, 1.0f, 1.0f, 0.14f);
        gfx_anel(r, 14.0f / r.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.55f);
      } else if (i == 0) {
        gfx_cor(r, 14.0f / r.h, 1.0f, 1.0f, 1.0f, 0.06f);
      }
      alvo(r, clip, arPtVivo, NULL, vivoIdx[i], 0);
      {
        TxtLinha tk = txt_linha_corta(TXT_G16B, g->relogio[0] ? g->relogio : i18n("AO VIVO"), 255, 122, 123, 255, 86.0f);
        TxtLinha ta = txt_linha_corta(TXT_G18M, g->casa, 244, 247, 251, 255, r.w - 156.0f);
        TxtLinha tb = txt_linha_corta(TXT_G18M, g->fora, 201, 212, 225, 255, r.w - 156.0f);
        TxtLinha sa = txt_linha(TXT_G18M, pc, 244, 247, 251, 255);
        TxtLinha sb = txt_linha(TXT_G18M, pf, 201, 212, 225, 255);
        txt_desenhar(tk, r.x + 12.0f, r.y + (r.h - tk.h) * 0.5f);
        txt_desenhar(ta, r.x + 102.0f, r.y + 8.0f);
        txt_desenhar(tb, r.x + 102.0f, r.y + r.h - tb.h - 8.0f);
        txt_desenhar(sa, r.x + r.w - sa.w - 14.0f, r.y + 8.0f);
        txt_desenhar(sb, r.x + r.w - sb.w - 14.0f, r.y + r.h - sb.h - 8.0f);
      }
    }
    if (!nVivo) {
      TxtLinha tv = txt_linha_corta(TXT_G18M, i18n("Sem placares ao vivo agora"), 169, 182, 198, 255, vr.w - 40.0f);
      txt_desenhar(tv, vr.x + 22.0f, vr.y + 62.0f);
    }
  }

  // 3. PROXIMOS DOS SEUS TIMES
  {
    float py = (emp ? (vivoY + 60.0f + (nVivo > 0 ? nVivo : 1) * 78.0f + 26.0f) : (topoY + heroH + 34.0f)) - arRolarY;
    ArSeguido segs[4];
    int ns = arena_seguidos(segs, 4);
    char resumoSeg[180] = "";
    for (i = 0; i < ns; i++) {
      size_t u = strlen(resumoSeg);
      snprintf(resumoSeg + u, sizeof resumoSeg - u, "%s%s", i ? " \xc2\xb7 " : "", segs[i].nome);
    }
    {
      TxtLinha th = txt_linha(TXT_G21B, i18n("Próximos dos seus times"), 244, 247, 251, 255);
      char ed[64];
      TxtLinha te;
      txt_desenhar(th, x0, py);
      snprintf(ed, sizeof ed, "%s%s%s", resumoSeg, resumoSeg[0] ? " \xc2\xb7 " : "", i18n("editar"));
      te = txt_linha_corta(TXT_G18M, ed, 135, 150, 168, 255, wTot - th.w - 28.0f);
      txt_desenhar(te, x0 + th.w + 16.0f, py + (th.h - te.h) * 0.5f);
      alvo((GfxRect){ x0 + th.w + 10.0f, py - 6.0f, te.w + 20.0f, th.h + 12.0f }, clip, arPtProx, NULL, -1, 0);
    }
    py += 46.0f;
    if (nProx > 0) {
      int cols = emp ? 1 : (nProx < 4 ? nProx : 4);
      float gap = 18.0f, cw = (wTot - gap * (cols - 1)) / (float)cols, ch = emp ? 132.0f : 210.0f;
      for (i = 0; i < nProx; i++) {
        const ArJogo *g = &arJogos[proxIdx[i]];
        GfxRect r = emp ? (GfxRect){ x0, py + i * (ch + 12.0f), cw, ch }
                        : (GfxRect){ x0 + i * (cw + gap), py, cw, ch };
        int foco = (arZona == AR_ZONA_PROX && arFocoProx == i);
        int autoS = 0, lemb = arena_lembrete_ativo(g->id, &autoS);
        char qdo[40];
        arHoraCurta(g->inicio, qdo, sizeof qdo);
        gfx_cor(r, 20.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? 0.14f : 0.05f);
        gfx_anel(r, 20.0f / r.h, foco ? 2.5f : 1.5f, 1.0f, 1.0f, 1.0f, foco ? 0.70f : 0.11f);
        alvo(r, clip, arPtProx, NULL, proxIdx[i], 0);
        {
          TxtLinha tl = txt_linha_corta(TXT_G16B, g->liga, 169, 182, 198, 255, r.w * 0.55f);
          TxtLinha tq = txt_linha(TXT_G16B, qdo, 156, 240, 201, 255);
          txt_desenhar(tl, r.x + 18.0f, r.y + 18.0f);
          gfx_cor((GfxRect){ r.x + r.w - tq.w - 34.0f, r.y + 12.0f, tq.w + 20.0f, 30.0f }, 0.5f, 0.24f, 0.86f, 0.59f, 0.16f);
          txt_desenhar(tq, r.x + r.w - tq.w - 24.0f, r.y + 12.0f + (30.0f - tq.h) * 0.5f);
        }
        {
          TxtLinha ta = txt_linha_corta(TXT_G21B, g->casa, 244, 247, 251, 255, r.w - 36.0f);
          TxtLinha tb = txt_linha_corta(TXT_G21B, g->fora, 201, 212, 225, 255, r.w - 36.0f);
          txt_desenhar(ta, r.x + 18.0f, r.y + 58.0f);
          txt_desenhar(tb, r.x + 18.0f, r.y + 88.0f);
        }
        {
          const char *nota = lemb ? (autoS ? i18n("Lembrete ligado · sintonizar") : i18n("Lembrete ligado"))
                                  : i18n("Lembrar");
          TxtLinha tn = txt_linha_corta(TXT_G16B, nota, lemb ? 156 : 201, lemb ? 240 : 212, lemb ? 201 : 225, 255, r.w - 58.0f);
          gfx_icone((GfxRect){ r.x + 18.0f, r.y + r.h - 36.0f, 20.0f, 20.0f }, "aj_bell", 1.0f, 1.0f, 1.0f, lemb ? 0.95f : 0.65f);
          txt_desenhar(tn, r.x + 44.0f, r.y + r.h - 36.0f + (20.0f - tn.h) * 0.5f);
        }
      }
    }
  }
  gfx_sem_recorte();
}

static void arDesenharListaJogos(float topoY) {
  float x0 = xConteudo(), wTot = xFim() - x0, y = topoY;
  int esc = ajustes_arena_esconder_placar();
  GfxRect clip = { x0 - 12.0f, topoY - 8.0f, wTot + 24.0f, NV_TELA_H - topoY + 16.0f };
  int itens[AR_MAX_JOGOS], nIt = 0, i;

  if (arAba == AR_ABA_AGENDA) {
    static const char *const DIAS[3] = { "Hoje", "Amanhã", "+2 dias" };
    float cx = x0, h = chipH();
    for (i = 0; i < 3; i++) {
      float bw = botao_largura(i18n(DIAS[i]), NULL, arDia == i);
      botao_pilula((GfxRect){ cx, y, bw, h }, i18n(DIAS[i]), NULL, 0.0f, arDia == i, 0, 1.0f);
      alvo((GfxRect){ cx, y, bw, h }, clip, arPtDia, NULL, i, 0);
      cx += bw + 10.0f;
    }
    y += h + 18.0f;
  }

  for (i = 0; i < arNJogos && nIt < AR_MAX_JOGOS; i++) {
    if (arAba == AR_ABA_VIVO && arJogos[i].estado != AR_ST_VIVO) continue;
    itens[nIt++] = i;
  }

  gfx_recorte(clip.x, y, clip.w, NV_TELA_H - y);
  {
    float lh = linhaH() + 12.0f;
    for (i = 0; i < nIt; i++) {
      const ArJogo *g = &arJogos[itens[i]];
      GfxRect r = { x0, y + i * (lh + 8.0f) - arRolarY, wTot, lh };
      int foco = (arZona == AR_ZONA_LISTA && arFocoLista == i);
      char pl[48], qdo[40], tit[180];
      if (r.y + r.h < y || r.y > NV_TELA_H) continue;
      gfx_cor(r, 16.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? 0.14f : 0.05f);
      gfx_anel(r, 16.0f / r.h, foco ? 2.5f : 1.0f, 1.0f, 1.0f, 1.0f, foco ? 0.70f : 0.10f);
      alvo(r, clip, arPtVivo, NULL, itens[i], 0);
      if (g->estado == AR_ST_VIVO) {
        char pc[20], pf[20];
        ar_mascarar_placar(esc, g->casaPlacar, pc, sizeof pc);
        ar_mascarar_placar(esc, g->foraPlacar, pf, sizeof pf);
        snprintf(pl, sizeof pl, "%s – %s", pc, pf);
        snprintf(qdo, sizeof qdo, "%s", g->relogio[0] ? g->relogio : i18n("AO VIVO"));
      } else {
        arHoraCurta(g->inicio, qdo, sizeof qdo);
        pl[0] = 0;
      }
      snprintf(tit, sizeof tit, "%s  vs  %s", g->casa, g->fora);
      {
        TxtLinha tq = txt_linha_corta(TXT_G16B, qdo, g->estado == AR_ST_VIVO ? 255 : 156,
                                      g->estado == AR_ST_VIVO ? 122 : 240, g->estado == AR_ST_VIVO ? 123 : 201, 255, 130.0f);
        TxtLinha tt = txt_linha_corta(TXT_G21B, tit, 244, 247, 251, 255, r.w - 300.0f);
        TxtLinha tl = txt_linha_corta(TXT_G16B, g->liga, 169, 182, 198, 255, r.w - 300.0f);
        txt_desenhar(tq, r.x + 18.0f, r.y + (r.h - tq.h) * 0.5f);
        txt_desenhar(tt, r.x + 156.0f, r.y + 14.0f);
        txt_desenhar(tl, r.x + 156.0f, r.y + r.h - tl.h - 14.0f);
        if (pl[0]) {
          TxtLinha tp = txt_linha(TXT_G21B, pl, 255, 255, 255, 255);
          txt_desenhar(tp, r.x + r.w - tp.w - 22.0f, r.y + (r.h - tp.h) * 0.5f);
        }
      }
    }
    if (!nIt) {
      TxtLinha tv = txt_linha_corta(TXT_V2_24, i18n(arena_carregando() ? "Carregando placares da Arena…" : "Nenhum jogo nesta aba agora."),
                                    169, 182, 198, 255, wTot - 40.0f);
      txt_desenhar(tv, x0 + 10.0f, y + 24.0f);
    }
  }
  gfx_sem_recorte();
}

static void arDesenharLigas(float topoY) {
  float x0 = xConteudo(), wTot = xFim() - x0, lh = linhaH();
  GfxRect clip = { x0 - 12.0f, topoY - 8.0f, wTot + 24.0f, NV_TELA_H - topoY + 16.0f };
  int i, nL = ar_ligas_n();
  gfx_recorte(clip.x, clip.y, clip.w, clip.h);
  for (i = 0; i < nL; i++) {
    const ArLigaInfo *li = ar_liga_info(i);
    GfxRect r = { x0, topoY + i * (lh + 8.0f) - arRolarY, wTot, lh };
    int fav = arena_liga_favorita(i), foco = (arZona == AR_ZONA_LISTA && arFocoLista == i);
    if (r.y + r.h < topoY || r.y > NV_TELA_H) continue;
    gfx_cor(r, 16.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? 0.14f : 0.05f);
    gfx_contorno(r, 16.0f / r.h, foco ? 2.5f : 1.0f, 1.0f, 1.0f, 1.0f, foco ? 0.70f : 0.10f);
    alvo(r, clip, arPtLiga, NULL, i, 0);
    {
      TxtLinha tn = txt_linha_corta(TXT_G21B, li->nome, 244, 247, 251, 255, r.w - 220.0f);
      TxtLinha tf = txt_linha(TXT_G16B, i18n(fav ? "Favorita" : "Seguir"), fav ? 156 : 169, fav ? 240 : 182, fav ? 201 : 198, 255);
      txt_desenhar(tn, r.x + 22.0f, r.y + (r.h - tn.h) * 0.5f);
      if (fav) gfx_cor((GfxRect){ r.x + r.w - tf.w - 42.0f, r.y + (r.h - 34.0f) * 0.5f, tf.w + 24.0f, 34.0f }, 0.5f, 0.24f, 0.86f, 0.59f, 0.18f);
      txt_desenhar(tf, r.x + r.w - tf.w - 30.0f, r.y + (r.h - tf.h) * 0.5f);
    }
  }
  gfx_sem_recorte();
}

static void arDesenharClassif(float topoY) {
  float x0 = xConteudo(), wTot = xFim() - x0, y = topoY;
  GfxRect clip = { x0 - 12.0f, topoY - 8.0f, wTot + 24.0f, NV_TELA_H - topoY + 16.0f };
  ArClassif cl[AR_MAX_CLASSIF];
  int carreg = 0, nc = arena_classif(arLigaSel, cl, AR_MAX_CLASSIF, &carreg), i;

  // Seletor rapido de liga
  {
    float cx = x0, h = chipH();
    for (i = 0; i < ar_ligas_n(); i++) {
      const ArLigaInfo *li = ar_liga_info(i);
      float bw = botao_largura(li->nome, NULL, arLigaSel == i);
      if (cx + bw > xFim()) break;
      botao_pilula((GfxRect){ cx, y, bw, h }, li->nome, NULL, 0.0f, arLigaSel == i, 0, 1.0f);
      alvo((GfxRect){ cx, y, bw, h }, clip, arPtLiga, NULL, i, 0);
      cx += bw + 10.0f;
    }
    y += h + 18.0f;
  }

  gfx_recorte(clip.x, y, clip.w, NV_TELA_H - y);
  {
    float lh = 56.0f;
    for (i = 0; i < nc; i++) {
      GfxRect r = { x0, y + i * (lh + 4.0f) - arRolarY, wTot, lh };
      char posS[12], nums[64];
      if (r.y + r.h < y || r.y > NV_TELA_H) continue;
      gfx_cor(r, 12.0f / r.h, 1.0f, 1.0f, 1.0f, (i == arFocoLista && arZona == AR_ZONA_LISTA) ? 0.14f : (i % 2 ? 0.03f : 0.06f));
      snprintf(posS, sizeof posS, "%d", cl[i].pos);
      snprintf(nums, sizeof nums, "%2d  %2d-%d-%d  %+3d  %3d", cl[i].jogos, cl[i].v, cl[i].e, cl[i].d, cl[i].saldo, cl[i].pontos);
      {
        TxtLinha tp = txt_linha(TXT_G18M, posS, 156, 240, 201, 255);
        TxtLinha tn = txt_linha_corta(TXT_G18M, cl[i].nome, 244, 247, 251, 255, r.w - 320.0f);
        TxtLinha td = txt_linha(TXT_G18M, nums, 201, 212, 225, 255);
        txt_desenhar(tp, r.x + 18.0f, r.y + (r.h - tp.h) * 0.5f);
        txt_desenhar(tn, r.x + 64.0f, r.y + (r.h - tn.h) * 0.5f);
        txt_desenhar(td, r.x + r.w - td.w - 20.0f, r.y + (r.h - td.h) * 0.5f);
      }
    }
    if (!nc) {
      TxtLinha tv = txt_linha_corta(TXT_V2_24, i18n(carreg ? "Carregando classificação…" : "Classificação indisponível para esta liga."),
                                    169, 182, 198, 255, wTot - 40.0f);
      txt_desenhar(tv, x0 + 10.0f, y + 20.0f);
    }
  }
  gfx_sem_recorte();
}

static void arDesenharModal(void) {
  float mw = estreita() ? (NV_TELA_W - 60.0f) : 960.0f, mh = NV_TELA_H - 120.0f;
  GfxRect m = { (NV_TELA_W - mw) * 0.5f, 60.0f, mw, mh };
  GfxRect clip = m;
  gfx_cor((GfxRect){ 0.0f, 0.0f, NV_TELA_W, NV_TELA_H }, 0.0f, 0.0f, 0.0f, 0.0f, 0.72f);
  gfx_cor(m, 26.0f / m.h, 0.06f, 0.09f, 0.14f, 0.98f);
  gfx_anel(m, 26.0f / m.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.16f);

  if (arModal == AR_MOD_CENTRAL) {
    ArResumo res;
    int carreg = 0, temRes = arena_resumo(arCentralJogo.id, &res, &carreg);
    int esc = ajustes_arena_esconder_placar();
    int lemb = arena_lembrete_ativo(arCentralJogo.id, NULL);
    char pc[20], pf[20], pl[48];
    float y = m.y + 28.0f, bh = botaoH();
    ar_mascarar_placar(esc, arCentralJogo.casaPlacar, pc, sizeof pc);
    ar_mascarar_placar(esc, arCentralJogo.foraPlacar, pf, sizeof pf);
    snprintf(pl, sizeof pl, "%s  \xe2\x80\x93  %s", pc[0] ? pc : "-", pf[0] ? pf : "-");

    {
      TxtLinha tt = txt_linha_corta(TXT_G21B, i18n("Central do jogo"), 244, 247, 251, 255, m.w - 140.0f);
      txt_desenhar(tt, m.x + 28.0f, y);
      alvo((GfxRect){ m.x + m.w - 72.0f, y - 6.0f, 52.0f, 52.0f }, clip, arPtCentralBtn, NULL, -1, 0);
      gfx_icone((GfxRect){ m.x + m.w - 58.0f, y + 4.0f, 28.0f, 28.0f }, "aj_x", 1.0f, 1.0f, 1.0f, 0.75f);
    }
    y += 58.0f;
    {
      char sub[180];
      snprintf(sub, sizeof sub, "%s  %s  %s", arCentralJogo.casa, pl, arCentralJogo.fora);
      TxtLinha ts = txt_linha_corta(TXT_AJ_TIT28, sub, 255, 255, 255, 255, m.w - 56.0f);
      txt_desenhar(ts, m.x + (m.w - ts.w) * 0.5f, y);
      y += ts.h + 22.0f;
    }
    // Botoes
    {
      float bx = m.x + 28.0f;
      const char *rot[5];
      char b0[96], b1[64], b3[96], b4[96];
      int i;
      if (arCentralCanal.valido) snprintf(b0, sizeof b0, "%s \xc2\xb7 %.18s", i18n("Assistir"), arCentralCanal.nome);
      else snprintf(b0, sizeof b0, "%s", i18n("Assistir"));
      snprintf(b1, sizeof b1, "%s", i18n("Ver links"));
      snprintf(b3, sizeof b3, "%s %.16s", i18n(arena_segue_time(arCentralJogo.casa) ? "Seguindo" : "Seguir"), arCentralJogo.casa);
      snprintf(b4, sizeof b4, "%s %.16s", i18n(arena_segue_time(arCentralJogo.fora) ? "Seguindo" : "Seguir"), arCentralJogo.fora);
      rot[0] = b0; rot[1] = b1; rot[2] = i18n(lemb ? "Lembrete ligado" : "Lembrar"); rot[3] = b3; rot[4] = b4;
      for (i = 0; i < 5; i++) {
        float bw = botao_largura(rot[i], NULL, i == 0);
        if (bx + bw > m.x + m.w - 24.0f) { bx = m.x + 28.0f; y += bh + 10.0f; }
        botao_pilula((GfxRect){ bx, y, bw, bh }, rot[i], NULL, arFocoModal == i ? 1.0f : 0.0f, i == 0, 0, 1.0f);
        alvo((GfxRect){ bx, y, bw, bh }, clip, arPtCentralBtn, NULL, i, 0);
        bx += bw + 10.0f;
      }
      y += bh + 22.0f;
    }
    gfx_recorte(m.x + 16.0f, y, m.w - 32.0f, m.y + m.h - y - 20.0f);
    if (temRes) {
      int i;
      float yy = y - arRolarModal;
      for (i = 0; i < res.nEstat; i++, yy += 40.0f) {
        TxtLinha tc = txt_linha(TXT_G18M, res.estatCasa[i], 244, 247, 251, 255);
        TxtLinha tn = txt_linha_corta(TXT_G16B, res.estatNome[i], 169, 182, 198, 255, m.w * 0.45f);
        TxtLinha tf = txt_linha(TXT_G18M, res.estatFora[i], 201, 212, 225, 255);
        txt_desenhar(tc, m.x + 36.0f, yy);
        txt_desenhar(tn, m.x + (m.w - tn.w) * 0.5f, yy + 2.0f);
        txt_desenhar(tf, m.x + m.w - tf.w - 36.0f, yy);
      }
      if (!esc && res.nEventos > 0) {
        yy += 16.0f;
        for (i = 0; i < res.nEventos; i++, yy += 38.0f) {
          char ln[160];
          snprintf(ln, sizeof ln, "%s%s%s", res.eventos[i].minuto, res.eventos[i].minuto[0] ? " \xc2\xb7 " : "", res.eventos[i].texto);
          TxtLinha te = txt_linha_corta(TXT_G16B, ln, 221, 229, 238, 255, m.w - 72.0f);
          txt_desenhar(te, m.x + 36.0f, yy);
        }
      }
    } else {
      TxtLinha tv = txt_linha(TXT_G18M, i18n(carreg ? "Carregando estatísticas…" : "Sem estatísticas disponíveis."), 169, 182, 198, 255);
      txt_desenhar(tv, m.x + 36.0f, y + 12.0f);
    }
    gfx_sem_recorte();
  } else if (arModal == AR_MOD_TIMES) {
    ArTime tms[AR_MAX_TIMES_LIGA];
    int carreg = 0, nt = arena_times(arLigaSel, tms, AR_MAX_TIMES_LIGA, &carreg), i;
    float y = m.y + 26.0f, cx = m.x + 28.0f, ch = chipH();
    {
      TxtLinha tt = txt_linha(TXT_G21B, i18n("Seguir times"), 244, 247, 251, 255);
      txt_desenhar(tt, m.x + 28.0f, y);
      alvo((GfxRect){ m.x + m.w - 72.0f, y - 6.0f, 52.0f, 52.0f }, clip, arPtTime, NULL, -2, 0);
      gfx_icone((GfxRect){ m.x + m.w - 58.0f, y + 4.0f, 28.0f, 28.0f }, "aj_x", 1.0f, 1.0f, 1.0f, 0.75f);
    }
    y += 52.0f;
    for (i = 0; i < ar_ligas_n(); i++) {
      const ArLigaInfo *li = ar_liga_info(i);
      float bw = botao_largura(li->nome, NULL, arLigaSel == i);
      if (cx + bw > m.x + m.w - 28.0f) break;
      botao_pilula((GfxRect){ cx, y, bw, ch }, li->nome, NULL, 0.0f, arLigaSel == i, 0, 1.0f);
      alvo((GfxRect){ cx, y, bw, ch }, clip, arPtTime, NULL, -(i + 11), 0);
      cx += bw + 8.0f;
    }
    y += ch + 16.0f;
    gfx_recorte(m.x + 16.0f, y, m.w - 32.0f, m.y + m.h - y - 20.0f);
    for (i = 0; i < nt; i++) {
      float lh = 64.0f;
      GfxRect r = { m.x + 24.0f, y + i * (lh + 6.0f) - arRolarModal, m.w - 48.0f, lh };
      int seg = arena_segue_time(tms[i].nome), foco = (arFocoModal == i);
      if (r.y + r.h < y || r.y > m.y + m.h) continue;
      gfx_cor(r, 14.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? 0.14f : 0.05f);
      alvo(r, clip, arPtTime, NULL, i, 0);
      {
        TxtLinha tn = txt_linha_corta(TXT_G18M, tms[i].nome, 244, 247, 251, 255, r.w - 180.0f);
        TxtLinha ts = txt_linha(TXT_G16B, i18n(seg ? "Seguindo" : "Seguir"), seg ? 156 : 169, seg ? 240 : 182, seg ? 201 : 198, 255);
        txt_desenhar(tn, r.x + 18.0f, r.y + (r.h - tn.h) * 0.5f);
        txt_desenhar(ts, r.x + r.w - ts.w - 18.0f, r.y + (r.h - ts.h) * 0.5f);
      }
    }
    if (!nt) {
      TxtLinha tv = txt_linha(TXT_G18M, i18n(carreg ? "Carregando times…" : "Nenhum time listado."), 169, 182, 198, 255);
      txt_desenhar(tv, m.x + 36.0f, y + 16.0f);
    }
    gfx_sem_recorte();
  }
}

static void arDesenharTela(Uint32 agora) {
  float topoY = NV_CHROME_TOP + chipH() + (estreita() ? (chipH() + 42.0f) : 32.0f);
  arDesenharCabecalho(agora);
  if (arAba == AR_ABA_MINHA) arDesenharMinhaArena(agora, topoY);
  else if (arAba == AR_ABA_VIVO || arAba == AR_ABA_AGENDA) arDesenharListaJogos(topoY);
  else if (arAba == AR_ABA_LIGAS) arDesenharLigas(topoY);
  else if (arAba == AR_ABA_CLASSIF) arDesenharClassif(topoY);
  if (arModal != AR_MOD_NADA) arDesenharModal();
}
