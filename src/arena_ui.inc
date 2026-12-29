// LEGACY ARENA: interface TV (docs/mockups/Arena.dc.html) e Celular
// (ArenaPhone.dc.html), incluida em jogosui.c. Reaproveita o painel de links
// dos addons (desenharJogo / abrirJogo), cores/iniciais de escudos e helpers de
// toque/foco de jogosui.c.
//
// PONTEIRO: todo alvo tem `focar` = so poe o foco (passar o cursor do Magic
// Remote por cima nunca faz nada) e `ativar` = a acao (clique/toque faz UMA
// coisa, sem OK extra entregue ao teclado). As folhas (Central do jogo, Seguir
// times) abrem uma camada propria: o toque nao vaza para tras.
//
// ROLAGEM: as fileiras de pilulas (abas, ligas) rolam de lado, nada some por
// falta de espaco; as listas acompanham o foco do D-pad e o dedo rola livre
// ate a proxima tecla.

enum { AR_ABA_MINHA = 0, AR_ABA_VIVO, AR_ABA_AGENDA, AR_ABA_LIGAS, AR_ABA_PH, AR_ABA_CLASSIF, AR_ABA_ADDONS, AR_ABA_N };
enum { AR_MOD_NADA = 0, AR_MOD_CENTRAL = 1, AR_MOD_TIMES = 2, AR_MOD_TIME = 3,
       AR_MOD_LIGA = 4, AR_MOD_MULTI = 5, AR_MOD_PH_WATCH = 6, AR_MOD_FB_QR = 7, AR_MOD_PH_FONTES = 8 };
// AR_ZONA_SEGS: as pilulas dos times seguidos (abrem o Team Hub), entre o
// "+ Seguir times" e os cartoes de "Proximos dos seus times".
// AR_ZONA_CHIPS: fileira de chips de liga em Ao vivo, Agenda e PH Sports.
// AR_ZONA_DEST: a fileira "Destaques agora" (clipes da ESPN) da Minha Arena.
enum { AR_ZONA_ABAS = 0, AR_ZONA_HERO, AR_ZONA_VIVO, AR_ZONA_PROX, AR_ZONA_LISTA, AR_ZONA_SEGS, AR_ZONA_CHIPS, AR_ZONA_DEST };
enum { AR_FX_ABAS = 0, AR_FX_LIGAS = 1, AR_FX_TIMES = 2, AR_FX_SEGS = 3, AR_FX_CHIPS = 4, AR_FX_DEST = 5, AR_FX_N };
#define AR_VIVO_N   5         // placares ao vivo na Minha Arena (desenho e teclas usam o mesmo)
#define AR_PROX_N   4         // "Proximos dos seus times"
#define AR_SEG_N    6         // pilulas de times seguidos (Team Hub) na Minha Arena
#define AR_STATUS_H 30.0f     // linha de andamento dos addons (aba Add-ons)

// DESTAQUES AGORA e o JOGO FIXADO no destaque (dono, 22/12/2026).
#define AR_DEST_N   4
static ArClipe arDest[8];
static int     arNDest, arFocoDest;
static unsigned arDestVer;
static char    arDestPedido[24];          // o clipe cujo link esta sendo resolvido
static Uint32  arDestPedidoEm;
static char    arHeroFixo[32];            // id do jogo fixado (OK em Placares ao vivo); "" = automatico
static int     arAba = AR_ABA_MINHA;
static int     arModal = AR_MOD_NADA;
static int     arZona = AR_ZONA_HERO;
static int     arFocoAba, arFocoHero, arFocoVivo, arFocoProx, arFocoLista;
static int     arDia = 0;                 // 0 = hoje, 1 = amanha, 2 = +2d
static int     arLigaSel = 0;             // liga selecionada em Classificacao / Seguir times
static int     arFiltroLiga = -1;         // -1 = Todas as ligas (em Ao vivo / Agenda)
static int     arFocoChip = 0;            // foco na fileira de chips de liga (AR_ZONA_CHIPS)
static int     arPhFiltro = -1;           // -1 = Todos PH, ou ligaIdx PH especifica
static int     arFocoPhBot = 0;           // botoes de assistir no hero PH Sports
static int     arLigaPagIdx = 0;          // liga aberta na pagina da liga (AR_MOD_LIGA)
static int     arLigaPagAba = 0;          // 0 = Jogos, 1 = Classificacao, 2 = Times
static int     arLigaPagDia = 0;          // -1 = Ontem, 0 = Hoje, 1 = Amanha
static int     arLigaPagZona = 1;         // 0 = cabecalho (< Ligas / Favorita), 1 = sub-abas, 2 = lista, 3 = mini-classif
static int     arLigaPagFocoLemb = 0;     // 1 = foco no botao Lembrar da linha (AR_MOD_LIGA Jogos)
static ArJogo  arLigaPagJogos[64];
static int     arNLigaPagJogos, arLigaPagCarreg;
static ArClassif arLigaPagClassif[AR_MAX_CLASSIF];
static int     arNLigaPagClassif, arLigaPagClassifCarreg;
static ArTime  arLigaPagTimes[AR_MAX_TIMES_LIGA];
static int     arNLigaPagTimes, arLigaPagTimesCarreg;
static int     arFocoLivePhPill = -1;     // -1 = cartao, 0..2 = pilula de acao no cartao PH ao vivo
static ArJogo  arMultiJogo;               // corrida ou luta aberta em AR_MOD_MULTI
static ArMultiEvento arMultiEv;
static int     arMultiTem, arMultiCarreg;
static ArCanal arMultiCanal;
static ArJogo  arPhWatchJogo;             // jogo PH aberto no sheet (AR_MOD_PH_WATCH)
static ArCanal arPhHeroCanal, arPhWatchCanal;
static char    arPhHeroId[32];
static char    arFbQrUrl[192];            // URL para o QR do Facebook na TV (AR_MOD_FB_QR)
static int     arEsperandoYtVivo;         // 1 = checando aba Ao vivo do canal YouTube via NewPipe
static char    arYtAlvoCasa[64], arYtAlvoFora[64];
static int     arPilipinasInst = -1;      // cache por sessao de arena_app_instalado
static int     arModalPilha[4];           // pilha Voltar (Liga -> Team Hub -> Central)
static int     arModalPilhaN = 0;
static unsigned arUltVersao;
static int     arGearVisivel = 1;
static int     arPhEditLiga = -1, arPhEditCampo = 0;
static int     arFocoModal;
static float   arRolarY, arRolarModal;
static int     arLivreY, arLivreModal;    // o dedo rolou: o foco nao puxa a rolagem ate a proxima tecla
static float   arRolarX[AR_FX_N];         // fileiras de pilulas (abas, ligas da Classificacao, ligas da folha)
static int     arLivreX[AR_FX_N];
static float   arFxY[AR_FX_N], arFxH[AR_FX_N], arFxX0[AR_FX_N], arFxX1[AR_FX_N];
static ArJogo  arJogos[AR_MAX_JOGOS];
static int     arNJogos;
static char    arBusca[48];      // a busca da Arena (arAtBusca); "" = nenhuma
static char    arBuscaN[48];     // ela sem caixa e sem acento, como arContem compara
static int     arPedindoBusca;
static void arTrocarAba(int i);
static int  arContem(const char *t, const char *q);
// 0 = jogo de time seguido, 1 = de liga favorita, 2 = os outros (arPrioCalcular).
static unsigned char arPrioJ[AR_MAX_JOGOS];
static ArJogo  arProxJ[AR_PROX_N];   // "Proximos dos seus times"
static int     arNProxJ;
static void arPrioCalcular(void) {
  for (int i = 0; i < arNJogos; i++)
    arPrioJ[i] = arena_jogo_de_seguido(&arJogos[i]) ? 0 : arena_liga_favorita(arJogos[i].ligaIdx) ? 1 : 2;
}
// O jogo no estado `st` com a prioridade `p`: o primeiro ao vivo, ou o
// agendado mais cedo. -1 = nenhum.
static int arMelhorDe(int st, int p) {
  int b = -1;
  for (int i = 0; i < arNJogos; i++) {
    if (arJogos[i].estado != st || arPrioJ[i] != p) continue;
    if (st != AR_ST_AGENDADO) return i;
    if (b < 0 || (arJogos[i].inicio && arJogos[i].inicio < arJogos[b].inicio)) b = i;
  }
  return b;
}
static ArJogo  arCentralJogo;
static int     arCentralAddonId = -1;     // id do jogo nos addons (lista[].id), nunca o indice
static ArCanal arCentralCanal;
static ArCanal arPedidoCanal;
static int     arTemPedidoCanal;
static char    arPedidoHighlights[160];
static int     arWizPasso = 0;            // 0 = Passo 1 (Ligas), 1 = Passo 2 (Times)
static ArSeguido arTimeHub;               // time selecionado no Team Hub (AR_MOD_TIME)
static char    arTimeHubId[32];           // id ESPN do time no Team Hub
static int     arTimeHubAba = 0;          // 0 = Proximos, 1 = Passados
static int     arFocoHubSino;             // Team Hub: 1 = o foco esta no sino da linha (nao na linha)
static ArJogo  arTj[AR_MAX_TIME_JOGOS];   // agenda do time no Team Hub (copiada em arAtualizarDados)
static int     arNTj, arTjCarreg;
static int     arFocoSeg;                 // pilula de time seguido em foco (AR_ZONA_SEGS)
static int     arFocoVazio;               // Ao vivo vazio: 0 = "Ver Ao vivo nos Add-ons", 1 = "Ver Agenda de hoje"
static Uint32  arProxCopia;
static int     arHeroIdx = -1;            // indice em arJogos[] (refeito a cada copia)
static char    arHeroId[32];              // id ESPN do destaque: o casamento so refaz quando ele muda
static int     arHeroAddonId = -1;        // id do jogo nos addons (lista[].id)
static ArCanal arHeroCanal;
static Uint32  arHeroCasadoEm;
static int     arHeroNBot = 3;            // botoes do destaque desenhados no ultimo quadro
static int     arEscVisivel = 1;          // botao "Esconder placar" desenhado no ultimo quadro

static int toqueRolar(const PonteiroRolagem *e);   // jogosui.c (a folha registra de novo na camada dela)

static void arResetar(void) {
  int k;
  arPartidaId[0] = 0;
  arAba = AR_ABA_MINHA; arModal = AR_MOD_NADA; arZona = AR_ZONA_HERO;
  arFocoAba = arFocoHero = arFocoVivo = arFocoProx = arFocoLista = arFocoModal = 0;
  arRolarY = arRolarModal = 0.0f; arLivreY = arLivreModal = 0;
  for (k = 0; k < AR_FX_N; k++) { arRolarX[k] = 0.0f; arLivreX[k] = 0; arFxH[k] = 0.0f; }
  arDia = 0; arFiltroLiga = -1; arFocoChip = 0; arPhFiltro = -1; arFocoPhBot = 0;
  arLigaPagIdx = 0; arLigaPagAba = 0; arLigaPagDia = 0; arLigaPagZona = 1; arLigaPagFocoLemb = 0;
  arNLigaPagJogos = 0; arLigaPagCarreg = 0;
  arNLigaPagClassif = 0; arLigaPagClassifCarreg = 0;
  arNLigaPagTimes = 0; arLigaPagTimesCarreg = 0;
  arFocoLivePhPill = -1;
  arMultiTem = 0; arMultiCarreg = 0; arFbQrUrl[0] = 0; arEsperandoYtVivo = 0;
  arYtAlvoCasa[0] = 0; arYtAlvoFora[0] = 0;
  arPilipinasInst = -1; arModalPilhaN = 0; arUltVersao = 0;
  arPhHeroId[0] = 0; memset(&arPhHeroCanal, 0, sizeof arPhHeroCanal);
  memset(&arPhWatchCanal, 0, sizeof arPhWatchCanal);
  arTemPedidoCanal = 0; arPedidoHighlights[0] = 0; arProxCopia = 0;
  arWizPasso = 0; arTimeHubAba = 0; arTimeHubId[0] = 0;
  arFocoHubSino = 0; arNTj = 0; arTjCarreg = 0; arFocoSeg = 0; arFocoVazio = 0;
  arHeroIdx = -1; arHeroId[0] = 0; arHeroAddonId = -1; arHeroCasadoEm = 0;
  arCentralAddonId = -1;
  memset(&arHeroCanal, 0, sizeof arHeroCanal);
}

// --- geometria ------------------------------------------------------------------
// Fim do cabecalho da Arena: uma linha (marca + abas) na TV larga; duas na
// estreita/celular (marca em cima, abas embaixo).
static float acCabFim(void);   // arena_celular.inc: the touch screens
#define AC_U 1.6f
#define AP(v) ((v) * AC_U)
static float acQ = 1.0f;
static int   acLargo;   // side by side
static int   acEmPe(void);
static float arCabFim(void) {
  if (celular()) return acCabFim();
  float y = NV_CHROME_TOP + 10.0f, h = chipH();
  return estreita() ? y + h + 14.0f + h : y + h;
}
// Na aba Add-ons o painel de sempre (filtros em TOPO) desce para baixo do
// cabecalho da Arena e da linha de andamento ("Lendo os addons... N de M").
static float arTopoExtra(void) {
  float t;
  if (arAba != AR_ABA_ADDONS) return 0.0f;
  t = arCabFim() + 10.0f;
  t += lmilha_descer(t) + AR_STATUS_H + 12.0f;
  return t > 120.0f ? t - 120.0f : 0.0f;
}
// Onde comeca o conteudo das outras abas: abaixo do cabecalho e, com a musica tocando, da ilha dela.
static float arTopoY(void) {
  float y = arCabFim();   // sets acQ
  y += celular() ? acQ * AP(acLargo ? 11.0f : 14.0f) : estreita() ? 18.0f : 22.0f;
  return y + lmilha_descer(y);
}
static int acVisiveis(void);   // live rows on a touch screen
static int arEmpilhado(void) { return estreita() || celular(); }
// O visual Estadio (arena_estadio.inc).
static int  esLigado(void);
static int  esPagina(void);
static int  esTecla(SDL_Keycode k, int ok);
static int  esLadrilhosN(const int *itens, int n);
static int  esAndar(SDL_Keycode k, int n);
static void esOrdenar(int *itens, int n);
// Onde a fileira [y0, y0 + h) do cabecalho para, para nao passar por baixo da
// ilha (relogio, aviso, o que toca em segundo plano). `lim` = o fim sem ilha.
static float arLimIlha(float y0, float h, float lim) {
  return ilha_limite_dir(y0 - 6.0f, y0 + h + 6.0f, 24.0f, lim);
}
static int arNaFaixa(int k, float x, float y) {
  return k >= 0 && k < AR_FX_N && arFxH[k] > 0.0f && y >= arFxY[k] - 14.0f && y <= arFxY[k] + arFxH[k] + 14.0f &&
         x >= arFxX0[k] - 8.0f && x <= arFxX1[k] + 8.0f;
}
// A rolagem acompanha o foco: o item [y0,y1) (coordenadas sem rolagem) cabe na
// janela [v0,v1). `livre` (o dedo rolou) deixa como esta. Depois limita a
// [0, fimConteudo - v1].
static void arRolagem(float *rolar, int livre, float y0, float y1, float v0, float v1, float fimConteudo) {
  float pad = 24.0f, maxR = fimConteudo - v1;
  if (maxR < 0.0f) maxR = 0.0f;
  if (!livre && y1 > y0) {
    if (y1 - *rolar > v1 - pad) *rolar = y1 - (v1 - pad);
    if (y0 - *rolar < v0 + pad) *rolar = y0 - (v0 + pad);
  }
  if (*rolar > maxR) *rolar = maxR;
  if (*rolar < 0.0f) *rolar = 0.0f;
}

// --- dados -----------------------------------------------------------------------
static int arAddonIdx(int id) {
  int i;
  if (id < 0) return -1;
  for (i = 0; i < nLista; i++) if (lista[i].id == id) return i;
  return -1;
}
static int arJogoPorId(const char *id) {
  int i;
  if (!id || !id[0]) return -1;
  for (i = 0; i < arNJogos; i++) if (!strcmp(arJogos[i].id, id)) return i;
  return -1;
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
static void arHoraSo(time_t t, char *dst, size_t n) {
  struct tm lt;
  if (!t) { snprintf(dst, n, "\xe2\x80\x93"); return; }
#ifdef _WIN32
  localtime_s(&lt, &t);
#else
  localtime_r(&t, &lt);
#endif
  snprintf(dst, n, "%02d:%02d", lt.tm_hour, lt.tm_min);
}
// PLACAR "casa – fora" EM TRES PECAS (teste do dono, 21/12/2026: o destaque da
// Minha Arena mostrava "88" num jogo da NBA com os dois placares nos dados — a
// linha unica "88  –  75" saia so com o primeiro numero). Cada numero e uma
// linha propria e o traco e um retangulo, entao nada depende de a fonte
// desenhar o "–". Mede sem desenhar com `desenhar` 0; devolve a largura e a
// altura das pecas. (cx, cy) e o centro do conjunto.
static float arPlacarPecas(TxtEstilo est, const char *pc, const char *pf, float cx, float cy,
                           float alpha, int desenhar, float *altura) {
  TxtLinha tc = txt_linha(est, pc && pc[0] ? pc : "-", 255, 255, 255, 255);
  TxtLinha tf = txt_linha(est, pf && pf[0] ? pf : "-", 255, 255, 255, 255);
  float h = tc.h > tf.h ? tc.h : tf.h;
  float traco = h * 0.42f, vao = h * 0.36f, esp = traco * 0.16f;
  float w = tc.w + vao + traco + vao + tf.w, x = cx - w * 0.5f;
  if (esp < 2.0f) esp = 2.0f;
  if (altura) *altura = h;
  if (!desenhar) return w;
  txt_desenhar_alpha(tc, x, cy - tc.h * 0.5f, alpha);
  gfx_cor((GfxRect){ x + tc.w + vao, cy - esp * 0.5f, traco, esp }, 0.5f, 1.0f, 1.0f, 1.0f, 0.85f * alpha);
  txt_desenhar_alpha(tf, x + tc.w + vao + traco + vao, cy - tf.h * 0.5f, alpha);
  return w;
}
// O texto de status da ESPN para um jogo encerrado e "Final", que tambem e uma
// chave do dicionario (o "Final" de temporada de serie): o desenho traduz toda
// linha e virava "Finale". Jogo encerrado mostra a nossa palavra.
static const char *arRelogioFim(const char *rel) {
  return !strcmp(rel, "Final") ? i18n("Encerrado") : rel;
}
static void arAgendadoTexto(const ArJogo *g, int comDia, char *dst, size_t n) {
  if (g && !strcmp(g->relogio, "Cancelled")) { snprintf(dst, n, "%s", i18n("Cancelado")); return; }
  if (g && !strcmp(g->relogio, "Suspended")) { snprintf(dst, n, "%s", i18n("Suspenso")); return; }
  if (g && !strcmp(g->relogio, "Postponed")) { snprintf(dst, n, "%s", i18n("Adiado")); return; }
  if (comDia) arHoraCurta(g ? g->inicio : 0, dst, n);
  else arHoraSo(g ? g->inicio : 0, dst, n);
}
static void arModalEmpilhar(int ant) {
  if (ant == AR_MOD_NADA) return;
  if (arModalPilhaN > 0 && arModalPilha[arModalPilhaN - 1] == ant) return;
  if (arModalPilhaN < 4) arModalPilha[arModalPilhaN++] = ant;
}

static void arAbrirCentral(const ArJogo *j);
// The game asked from the TV's home screen: today's list, else the league's own
// page of today and tomorrow (ESPN's day turns at midnight in the USA).
static void arPartidaPasso(Uint32 agora) {
  static ArJogo tmp[64];
  if (!arPartidaId[0]) return;
  int k = arJogoPorId(arPartidaId);
  if (k >= 0) { ArJogo j = arJogos[k]; arPartidaId[0] = 0; arAbrirCentral(&j); return; }
  Uint32 dt = agora - arPartidaEm;
  if (dt > 30000u) { arPartidaId[0] = 0; return; }   // gone: the Arena stays open
  if (dt < 3000u) return;
  int dia = (dt / 6000u) & 1, c = 0;
  arena_pedir_liga_dia(arPartidaLiga, dia);
  int n = arena_liga_jogos(arPartidaLiga, dia, tmp, 64, &c);
  for (k = 0; k < n; k++)
    if (!strcmp(tmp[k].id, arPartidaId)) { arPartidaId[0] = 0; arAbrirCentral(&tmp[k]); return; }
}

static void arAtualizarDados(Uint32 agora) {
  int best = -1, i;
  unsigned v;
  // Resultado do teclado da busca: filtra e vai para a Agenda.
  if (arPedindoBusca && !teclado_aberto()) {
    arPedindoBusca = 0;
    if (teclado_resultado() == TECLADO_PRONTO) {
      teclado_texto_aparado(arBusca, sizeof arBusca);
      busca_normalizar(arBusca, arBuscaN, sizeof arBuscaN);
      if (arBusca[0]) { arFiltroLiga = -1; arTrocarAba(AR_ABA_AGENDA); arZona = AR_ZONA_LISTA; arFocoLista = 0; }
    }
  }
  // Resultado do teclado no editor de fontes PH (YouTube / Facebook)
  if (arModal == AR_MOD_PH_FONTES) {
    int tr = teclado_resultado();
    if (tr == TECLADO_PRONTO && arPhEditLiga >= 0) {
      ArPhFonte fs[AR_MAX_PH_LIGAS];
      int nf = arena_ph_fontes_obter(fs, AR_MAX_PH_LIGAS);
      const char *tx = teclado_texto();
      if (arPhEditLiga < nf) {
        if (arPhEditCampo == 0) {
          snprintf(fs[arPhEditLiga].ytCanais, sizeof fs[arPhEditLiga].ytCanais, "%s", tx ? tx : "");
          arena_ph_fontes_salvar(fs, nf);
        } else {
          if (!tx || !tx[0] || ar_fb_url_valida(tx)) {
            snprintf(fs[arPhEditLiga].fbUrl, sizeof fs[arPhEditLiga].fbUrl, "%s", tx ? tx : "");
            arena_ph_fontes_salvar(fs, nf);
          } else {
            ilha_avisar("arena", ILHA_INFO, "aj_globe", i18n("Use uma URL https://www.facebook.com/..."), 2800u, 0);
          }
        }
      }
      arPhEditLiga = -1;
    } else if (tr == TECLADO_CANCELOU) {
      arPhEditLiga = -1;
    }
  }
  if (arEsperandoYtVivo) {
    int st = legacytube_estado_slot(LT_SLOT_CANAL);
    if (st == LT_PRONTO) {
      LtItem it[16];
      int ni = legacytube_itens_slot(LT_SLOT_CANAL, it, 16), escIdx = 0;
      arEsperandoYtVivo = 0;
      if (ni > 0) {
        if (arYtAlvoCasa[0] || arYtAlvoFora[0]) {
          int k;
          char cNorm[64] = "", fNorm[64] = "", tNorm[200];
          jogos_normalizar(arYtAlvoCasa, cNorm, sizeof cNorm);
          jogos_normalizar(arYtAlvoFora, fNorm, sizeof fNorm);
          for (k = 0; k < ni; k++) {
            jogos_normalizar(it[k].titulo, tNorm, sizeof tNorm);
            if ((cNorm[0] && strstr(tNorm, cNorm)) || (fNorm[0] && strstr(tNorm, fNorm))) { escIdx = k; break; }
          }
        }
        legacytube_tocar_em(&it[escIdx], 0.0);
      } else {
        ilha_avisar("arena", ILHA_INFO, "aj_play", i18n("Nenhuma transmissão ao vivo no YouTube agora."), 2800u, 0);
      }
    } else if (st == LT_ERRO) {
      arEsperandoYtVivo = 0;
      ilha_avisar("arena", ILHA_INFO, "aj_play", i18n("Nenhuma transmissão ao vivo no YouTube agora."), 2800u, 0);
    }
  }
  if (arProxCopia && agora < arProxCopia) return;
  arProxCopia = agora + 500u;
  arena_pedir_prox_seguidos();   // barato: so refaz de 30 em 30 min
  // Uma lista so na arena.c: fora da Agenda ela e sempre a de hoje (Ao vivo,
  // Minha Arena e o polling ao vivo dependem disso).
  if (arAba != AR_ABA_AGENDA && arena_dia() != 0) arena_pedir_dia(0);
  // Atualiza pagina da liga e corrida/luta se os dados ficaram velhos (SHOULD 10).
  if (arModal == AR_MOD_LIGA) arena_pedir_liga_dia(arLigaPagIdx, arLigaPagDia);
  if (arModal == AR_MOD_MULTI) arena_pedir_multi(arMultiJogo.ligaIdx, arMultiJogo.id);

  // Copia sob trava SO quando a versao dos dados mudou (SHOULD 17).
  v = arena_versao();
  if (v != arUltVersao) {
    arUltVersao = v;
    arNJogos = arena_jogos(arJogos, AR_MAX_JOGOS);
    arNProxJ = arena_prox_seguidos(arProxJ, AR_PROX_N);
    if (arModal == AR_MOD_TIME) {
      int c = 0;
      arNTj = arena_time_jogos(arTimeHub.ligaIdx, arTimeHubId, arTj, AR_MAX_TIME_JOGOS, &c);
      arTjCarreg = c;
    }
    if (arModal == AR_MOD_LIGA) {
      int c = 0;
      arNLigaPagJogos = arena_liga_jogos(arLigaPagIdx, arLigaPagDia, arLigaPagJogos, 64, &c);
      arLigaPagCarreg = c;
      c = 0;
      arNLigaPagClassif = arena_classif(arLigaPagIdx, arLigaPagClassif, AR_MAX_CLASSIF, &c);
      arLigaPagClassifCarreg = c;
      c = 0;
      arNLigaPagTimes = arena_times(arLigaPagIdx, arLigaPagTimes, AR_MAX_TIMES_LIGA, &c);
      arLigaPagTimesCarreg = c;
    }
    if (arModal == AR_MOD_MULTI) {
      int c = 0;
      arMultiTem = arena_multi(arMultiJogo.id, &arMultiEv, &c);
      arMultiCarreg = c;
    }
  }

  arPartidaPasso(agora);

  // A Central mostra o placar de agora, nao o da hora em que abriu.
  if (arModal == AR_MOD_CENTRAL) {
    int k = arJogoPorId(arCentralJogo.id);
    if (k >= 0) arCentralJogo = arJogos[k];
  }

  // DESTAQUES AGORA: o /news das ligas da ESPN com jogo ao vivo ou encerrado hoje.
  if (arAba == AR_ABA_MINHA) {
    int ls[3], nl = 0;
    for (i = 0; i < arNJogos && nl < 3; i++) {
      const ArLigaInfo *li = ar_liga_info(arJogos[i].ligaIdx);
      int ja = 0;
      if (!li || li->fonte != AR_FONTE_ESPN || arJogos[i].estado == AR_ST_AGENDADO) continue;
      for (int k = 0; k < nl; k++) ja |= ls[k] == arJogos[i].ligaIdx;
      if (!ja) ls[nl++] = arJogos[i].ligaIdx;
    }
    if (nl) arena_pedir_destaques(ls, nl);
    if (arena_destaques_versao() != arDestVer) {
      ArClipe tmp[16];
      int nt = arena_destaques(tmp, 16), k = 0;
      arDestVer = arena_destaques_versao();
      // Os clipes de um jogo do placar de hoje primeiro (titulo com os dois times).
      for (int pass = 0; pass < 2; pass++)
        for (int c = 0; c < nt && k < 8; c++) {
          int casa = 0;
          for (int g = 0; g < arNJogos && !casa; g++)
            casa = arJogos[g].casa[0] && arJogos[g].fora[0] && strstr(tmp[c].titulo, arJogos[g].casa) && strstr(tmp[c].titulo, arJogos[g].fora);
          if (casa == (pass == 0)) arDest[k++] = tmp[c];
        }
      arNDest = k;
      if (arFocoDest >= arNDest) arFocoDest = arNDest ? arNDest - 1 : 0;
    }
  }
  // O clipe escolhido: com o link resolvido, a app toca (jogosui_pediu_video).
  if (arDestPedido[0]) {
    char u[300];
    int e = arena_clipe_url(arDestPedido, u, sizeof u);
    if (e == 2) {
      for (i = 0; i < arNDest; i++)
        if (!strcmp(arDest[i].id, arDestPedido)) { snprintf(mcPedidoTit, sizeof mcPedidoTit, "%s", arDest[i].titulo); break; }
      snprintf(mcPedidoUrl, sizeof mcPedidoUrl, "%s", u);
      arDestPedido[0] = 0;
    } else if (e == -1 || agora - arDestPedidoEm > 15000u) {
      ilha_avisar("arena", ILHA_INFO, "aj_circle-alert", i18n("Não foi possível abrir o clipe."), 2600u, 0);
      arDestPedido[0] = 0;
    }
  }

  // Destaque: o jogo FIXADO (OK em Placares ao vivo) enquanto nao acaba; senao
  // primeiro ao vivo de time seguido, senao primeiro ao vivo, senao o primeiro.
  if (arHeroFixo[0]) {
    int k = arJogoPorId(arHeroFixo);
    if (k >= 0 && arJogos[k].estado != AR_ST_FIM) best = k;
    else arHeroFixo[0] = 0;
  }
  // FAVORITOS (dono, TCL: so NBA favorita e times da NBA seguidos, e o
  // destaque mostrava NFL e futebol): ao vivo de time seguido, ao vivo de liga
  // favorita, o proximo de time seguido, o proximo de liga favorita; so entao
  // os outros ao vivo e o resto.
  arPrioCalcular();
  if (best < 0) best = arMelhorDe(AR_ST_VIVO, 0);
  if (best < 0) best = arMelhorDe(AR_ST_VIVO, 1);
  if (best < 0) best = arMelhorDe(AR_ST_AGENDADO, 0);
  if (best < 0) best = arMelhorDe(AR_ST_AGENDADO, 1);
  if (best < 0) best = arMelhorDe(AR_ST_VIVO, 2);
  if (best < 0) for (i = 0; i < arNJogos; i++) if (arPrioJ[i] < 2) { best = i; break; }
  if (best < 0 && arNJogos > 0) best = 0;
  arHeroIdx = best;
  if (best < 0) {
    arHeroId[0] = 0; arHeroAddonId = -1;
    memset(&arHeroCanal, 0, sizeof arHeroCanal);
    return;
  }
  // O casamento com a IPTV (varre a lista de canais) so refaz quando o jogo em
  // destaque muda, e de tempos em tempos para o EPG que vira (20 s enquanto
  // nada casou: o guia pode ainda estar carregando).
  {
    int novo = strcmp(arJogos[best].id, arHeroId) != 0;
    Uint32 cada = arHeroCanal.valido ? 120000u : 20000u;
    if (novo || !arHeroCasadoEm || agora - arHeroCasadoEm > cada) {
      snprintf(arHeroId, sizeof arHeroId, "%s", arJogos[best].id);
      arHeroCasadoEm = agora ? agora : 1u;
      arena_casar_canal(&arJogos[best], &arHeroCanal);
      if (novo) arHeroAddonId = -1;
    }
  }
  // O jogo dos addons (para "Todos os N links") por id; procurado enquanto os
  // addons ainda chegam. Os links NAO sao pedidos aqui: o achador guarda os de
  // um jogo so, e pedir os do destaque soltaria os do painel aberto.
  if (arHeroAddonId < 0) {
    int ai = arena_vincular_addon(&arJogos[best], lista, nLista);
    if (ai >= 0) arHeroAddonId = lista[ai].id;
  }
}

static void arAbrirCentral(const ArJogo *j) {
  int ai;
  const ArLigaInfo *li;
  if (!j) return;
  // CENTRAL DA PARTIDA (dono, 22/12/2026): jogo da ESPN abre a tela inteira
  // (abas Lances, Box score, Estatisticas, Informacoes, Destaques e Links) no
  // lugar do modal; agendado abre em Informacoes. O modal de baixo (liga,
  // Team Hub) fica: o Voltar do painel cai nele de novo. As outras fontes
  // (TheSportsDB, API-Sports, EPG PH) seguem no modal antigo.
  li = ar_liga_info(j->ligaIdx);
  if (li && li->fonte == AR_FONTE_ESPN) {
    arCentralJogo = *j;
    ai = arena_vincular_addon(j, lista, nLista);
    arCentralAddonId = ai >= 0 ? lista[ai].id : -1;
    memset(&arCentralCanal, 0, sizeof arCentralCanal);
    arena_casar_canal(j, &arCentralCanal);
    if (arModal == AR_MOD_CENTRAL) arModal = AR_MOD_NADA;
    if (ai >= 0) abrirJogo(lista[ai].id); else abrirJogoEspera(j);
    mcDefinir(j, j->estado == AR_ST_AGENDADO ? MC_INFO : MC_LANCES);
    coluna = -2;
    return;
  }
  if (arModal == AR_MOD_LIGA || arModal == AR_MOD_TIME) arModalEmpilhar(arModal);
  else arModalPilhaN = 0;
  arCentralJogo = *j;
  ai = arena_vincular_addon(j, lista, nLista);
  arCentralAddonId = ai >= 0 ? lista[ai].id : -1;
  memset(&arCentralCanal, 0, sizeof arCentralCanal);
  arena_casar_canal(j, &arCentralCanal);
  arena_pedir_resumo(j->ligaIdx, j->id);
  arModal = AR_MOD_CENTRAL;
  arFocoModal = 0;
  arRolarModal = 0.0f; arLivreModal = 0;
}

static void arAbrirTimesModal(void) {
  ArSeguido tmp[1];
  arModal = AR_MOD_TIMES;
  arWizPasso = arena_seguidos(tmp, 1) > 0 ? 1 : 0;
  arFocoModal = 0;
  arRolarModal = 0.0f; arLivreModal = 0;
  if (arWizPasso == 1) {
    if (!arena_liga_favorita(arLigaSel)) {
      int l;
      for (l = 0; l < ar_ligas_n(); l++) if (arena_liga_favorita(l)) { arLigaSel = l; break; }
    }
    arena_pedir_times(arLigaSel);
  }
}

// Abre o painel de links do jogo dos addons `id`. Sem jogo casado ainda (os
// addons ainda chegando), o painel abre do mesmo jeito, procurando o jogo da
// ESPN `j` nos addons a cada copia (abrirJogoEspera): nunca mais a aba Add-ons
// no lugar dos links. Sem `j`, a aba Add-ons, como antes.
static void arAbrirLinksDe(int id, const ArJogo *j) {
  arModal = AR_MOD_NADA;
  if (arAddonIdx(id) >= 0) {
    abrirJogo(id);
    if (j) mcDefinir(j, MC_LINKS);   // a central conhece o jogo da ESPN (abas)
  } else if (j) {
    abrirJogoEspera(j);
  } else {
    arAba = AR_ABA_ADDONS;
    arZona = AR_ZONA_LISTA;
  }
}
// WATCH: o painel de links e, chegando os links, o melhor toca sozinho
// (autoTocar em jogosui.c). Sem par nos addons ainda, o painel procura (esperaLinks).
static void arAssistirDe(int id, const ArJogo *j) {
  arAbrirLinksDe(id, j);
  if (modo == MODO_JOGO) { autoTocar = 1; autoDesde = 0; }
}
// O botao do painel sem links: fecha o painel e vai para a aba Add-ons.
static void arIrAddons(void) {
  voltarAoPainel();
  arModal = AR_MOD_NADA;
  arAba = AR_ABA_ADDONS; arFocoAba = AR_ABA_ADDONS;
  arZona = AR_ZONA_LISTA;
}

static void arPedirCanal(const ArCanal *c) {
  if (!c || !c->valido) return;
  arPedidoCanal = *c;
  arTemPedidoCanal = 1;
}

static void arAvisarLembrete(int r) {
  const char *m = r > 0 ? "Lembrete ativado." : r < 0 ? "Lista de lembretes cheia." : "Lembrete removido.";
  ilha_avisar("arena", ILHA_INFO, "aj_bell", i18n(m), 2600u, 0);
}

// Placares ao vivo da faixa. O destaque entra nela quando o botao "Central do
// jogo" dele nao cabe (celular, tela estreita): senao a Central dele ficaria
// sem caminho.
static int arColetarAoVivo(int *idx, int max) {
  int i, n = 0, comHero = arHeroNBot < 3;
  if (comHero && arHeroIdx >= 0 && arHeroIdx < arNJogos && arJogos[arHeroIdx].estado == AR_ST_VIVO && max > 0)
    idx[n++] = arHeroIdx;
  for (int p = 0; p < 3; p++)
    for (i = 0; i < arNJogos && n < max; i++)
      if (arJogos[i].estado == AR_ST_VIVO && i != arHeroIdx && arPrioJ[i] == p) idx[n++] = i;
  if (!n && arHeroIdx >= 0 && arHeroIdx < arNJogos && arJogos[arHeroIdx].estado == AR_ST_VIVO && max > 0)
    idx[n++] = arHeroIdx;
  return n;
}

// PROXIMOS DOS SEUS TIMES: o proximo jogo de cada time seguido, da agenda de
// cada um (arena_prox_seguidos: pode ser daqui a dias). Sem time seguido, os
// agendados de hoje, liga favorita primeiro. idx[] aponta para arProxJ.
static int arColetarProximos(int *idx, int max) {
  ArSeguido um[1];
  int i, n = 0;
  if (arena_seguidos(um, 1) <= 0) {
    arNProxJ = 0;
    for (int p = 1; p < 3; p++)
      for (i = 0; i < arNJogos && arNProxJ < AR_PROX_N; i++)
        if (arJogos[i].estado == AR_ST_AGENDADO && (arPrioJ[i] ? arPrioJ[i] : 1) == p) arProxJ[arNProxJ++] = arJogos[i];
  }
  for (i = 0; i < arNProxJ && n < max; i++) idx[n++] = i;
  return n;
}

static int arListaItens(int *itens, int max) {
  int i, n = 0;
  for (i = 0; i < arNJogos && n < max; i++) {
    if (arAba == AR_ABA_VIVO && arJogos[i].estado != AR_ST_VIVO) continue;
    if (arFiltroLiga >= 0 && arJogos[i].ligaIdx != arFiltroLiga) continue;
    if (arBuscaN[0] && !arContem(arJogos[i].casa, arBuscaN) && !arContem(arJogos[i].fora, arBuscaN) &&
        !arContem(arJogos[i].liga, arBuscaN)) continue;
    itens[n++] = i;
  }
  if (arAba == AR_ABA_VIVO && esLigado()) esOrdenar(itens, n);
  return n;
}

// --- acoes -----------------------------------------------------------------------
static void arTrocarAba(int i) {
  if (i < 0 || i >= AR_ABA_N) return;
  if (arAba == AR_ABA_AGENDA && i != AR_ABA_AGENDA) arena_pedir_dia(0);
  arAba = i; arFocoAba = i; arRolarY = 0.0f; arLivreY = 0; arFocoLista = 0;
  arFiltroLiga = -1; arFocoChip = 0; arFocoLivePhPill = -1;
  if (arAba == AR_ABA_CLASSIF) arena_pedir_classif(arLigaSel);
  if (arAba == AR_ABA_AGENDA) arena_pedir_dia(arDia);
  if (arAba == AR_ABA_PH) arena_atualizar_epg_ph();
}
static void arEsconderAlternar(void) { ajustes_arena_esconder_placar_alternar(); }

static int  acBotaoAcao(int i);
static void acAcaoHero(int a);
static void arPtHeroBtn(int i, int b) {
  (void)b;
  if (arHeroIdx < 0 || arHeroIdx >= arNJogos) {
    if (destaque >= 0) abrirJogo(lista[destaque].id);
    return;
  }
  if ((celular() || esPagina()) && (i = acBotaoAcao(i)) > 3) { acAcaoHero(i); return; }
  if (i == 0) {
    if (arHeroCanal.valido) arPedirCanal(&arHeroCanal);
    else arAssistirDe(arHeroAddonId, &arJogos[arHeroIdx]);
  } else if (i == 1) {
    arAbrirLinksDe(arHeroAddonId, &arJogos[arHeroIdx]);
  } else if (i == 2) {
    arAbrirCentral(&arJogos[arHeroIdx]);
  } else if (i == 3) {
    arAbrirCentral(&arJogos[arHeroIdx]);
    if (modo == MODO_JOGO && mcTem) mcAba = MC_VIDEOS;   // Destaques
  }
}
static void arAlternarLembreteProx(int i) {
  if (i >= 0 && i < arNProxJ) arAvisarLembrete(arena_lembrete_alternar(&arProxJ[i]));
}
static void arAbrirCentral(const ArJogo *j);
// No celular o cartao abre o jogo e o sino (44 px, a parte) liga o lembrete.
static void arAtProxAbrir(int pos, int j) { (void)pos; if (j >= 0 && j < arNProxJ) arAbrirCentral(&arProxJ[j]); }
static void arAtProxSino(int pos, int j)  { (void)pos; arAlternarLembreteProx(j); }
static void arPtCentralBtn(int i, int b) {
  (void)b;
  if (i == -1) { arModal = AR_MOD_NADA; return; }
  if (i == 0) {
    if (arCentralCanal.valido) { arModal = AR_MOD_NADA; arPedirCanal(&arCentralCanal); }
    else arAssistirDe(arCentralAddonId, &arCentralJogo);
  } else if (i == 1) {
    arAbrirLinksDe(arCentralAddonId, &arCentralJogo);
  } else if (i == 2) {
    arAvisarLembrete(arena_lembrete_alternar(&arCentralJogo));
  } else if (i == 3) {
    char ch[48];
    snprintf(ch, sizeof ch, "%d:%s", arCentralJogo.ligaIdx, arCentralJogo.casaId[0] ? arCentralJogo.casaId : arCentralJogo.casa);
    arena_seguir_alternar(ch, arCentralJogo.casa, arCentralJogo.casaSigla, arCentralJogo.ligaIdx);
  } else if (i == 4) {
    char ch[48];
    snprintf(ch, sizeof ch, "%d:%s", arCentralJogo.ligaIdx, arCentralJogo.foraId[0] ? arCentralJogo.foraId : arCentralJogo.fora);
    arena_seguir_alternar(ch, arCentralJogo.fora, arCentralJogo.foraSigla, arCentralJogo.ligaIdx);
  } else if (i == 5) {
    snprintf(arPedidoHighlights, sizeof arPedidoHighlights, "%s vs %s highlights", arCentralJogo.casa, arCentralJogo.fora);
    arModal = AR_MOD_NADA;
  }
}
static void arAbrirTimeHub(const ArSeguido *s) {
  const char *dp;
  if (!s) return;
  if (arModal == AR_MOD_LIGA) arModalEmpilhar(AR_MOD_LIGA);
  else arModalPilhaN = 0;
  arTimeHub = *s;
  dp = strchr(s->chave, ':');
  snprintf(arTimeHubId, sizeof arTimeHubId, "%s", dp ? dp + 1 : s->chave);
  // Time seguido sem id numerico da ESPN (so o nome): sem agenda (a folha
  // mostra o vazio) e o nome nunca vai na URL.
  if (!ar_id_numerico(arTimeHubId)) arTimeHubId[0] = 0;
  arTimeHubAba = 0; arFocoHubSino = 0;
  arNTj = 0; arTjCarreg = arTimeHubId[0] != 0;
  arModal = AR_MOD_TIME;
  arFocoModal = 0; arRolarModal = 0.0f; arLivreModal = 0;
  if (arTimeHubId[0]) arena_pedir_time_jogos(s->ligaIdx, arTimeHubId);
  arProxCopia = 0;   // a copia da agenda ja no proximo quadro
}
static void arAtWizPasso(int passo, int b) {
  (void)b;
  arWizPasso = passo ? 1 : 0;
  arFocoModal = 0; arRolarModal = 0.0f; arLivreModal = 0;
  if (arWizPasso == 1) {
    // Pula para a primeira liga favorita (ex.: NBA) se a atual nao for favorita.
    if (!arena_liga_favorita(arLigaSel)) {
      int l;
      for (l = 0; l < ar_ligas_n(); l++) if (arena_liga_favorita(l)) { arLigaSel = l; break; }
    }
    arena_pedir_times(arLigaSel);
  }
}
static void arAtTimeHubAba(int aba, int b) {
  (void)b;
  arTimeHubAba = aba ? 1 : 0;
  arFocoModal = 0; arRolarModal = 0.0f; arLivreModal = 0; arFocoHubSino = 0;
}
// Indice em arTj do `idx`-esimo jogo da aba do Team Hub (Proximos/Passados), ou -1.
static int arTjDaAba(int idx) {
  int k = 0, i;
  for (i = 0; i < arNTj; i++) {
    int passado = (arTj[i].estado == AR_ST_FIM);
    if ((arTimeHubAba == 1 && !passado) || (arTimeHubAba == 0 && passado)) continue;
    if (k == idx) return i;
    k++;
  }
  return -1;
}
static int arTjNaAba(void) {
  int n = 0, i;
  for (i = 0; i < arNTj; i++) {
    int passado = (arTj[i].estado == AR_ST_FIM);
    if ((arTimeHubAba == 1 && passado) || (arTimeHubAba == 0 && !passado)) n++;
  }
  return n;
}
static void arAtTimeHubSeg(int idx, int b) {
  ArSeguido segs[AR_SEG_N];
  int ns = arena_seguidos(segs, AR_SEG_N);
  (void)b;
  if (idx >= 0 && idx < ns) arAbrirTimeHub(&segs[idx]);
}
static void arAtTimeHubJogo(int idx, int b) {
  int i = arTjDaAba(idx);
  (void)b;
  if (i >= 0) arAbrirCentral(&arTj[i]);
}
static void arAtTimeHubLemb(int idx, int b) {
  int i = arTjDaAba(idx);
  (void)b;
  if (i >= 0) arAvisarLembrete(arena_lembrete_alternar(&arTj[i]));
}
static void arSelLigaTimes(int l) {
  if (l < 0 || l >= ar_ligas_n()) return;
  arLigaSel = l; arFocoModal = 0; arRolarModal = 0.0f; arLivreModal = 0;
  arena_pedir_times(l);
}
static void arSeguirTime(int i) {
  ArTime tms[AR_MAX_TIMES_LIGA];
  int nt = arena_times(arLigaSel, tms, AR_MAX_TIMES_LIGA, NULL);
  if (i >= 0 && i < nt) {
    char ch[48];
    snprintf(ch, sizeof ch, "%d:%s", tms[i].ligaIdx, tms[i].id[0] ? tms[i].id : tms[i].nome);
    arena_seguir_alternar(ch, tms[i].nome, tms[i].sigla, tms[i].ligaIdx);
  }
}
static void arSelLigaClassif(int l) {
  if (l < 0 || l >= ar_ligas_n()) return;
  arLigaSel = l; arFocoLista = 0; arRolarY = 0.0f; arLivreY = 0;
  arena_pedir_classif(l);
}
static void arAlternarLigaFav(int l) {
  if (l < 0 || l >= ar_ligas_n()) return;
  arena_liga_favorita_alternar(l);
  arena_pedir_liga(l);
}
static void arTrocarDia(int d) {
  if (d < 0 || d > 2) return;
  arDia = d; arFiltroLiga = -1; arFocoChip = 0; arFocoLista = 0; arRolarY = 0.0f; arLivreY = 0;
  arena_pedir_dia(d);
}

// --- ponteiro: focar (so foco) e ativar (a acao) ----------------------------------
static void arFcAba(int i, int b)   { (void)b; arZona = AR_ZONA_ABAS; arFocoAba = i; }
static void arFcHero(int i, int b)  { (void)b; arZona = AR_ZONA_HERO; arFocoHero = i; }
static void arFcVivo(int i, int b)  { (void)b; arZona = AR_ZONA_VIVO; arFocoVivo = i; }
static void arAbrirLinksDe(int id, const ArJogo *j);
// AO VIVO NOS ADD-ONS (dono, Globe: "No live scores" com a NBA ao vivo nos
// addons): sem jogo ao vivo na ESPN, a caixa mostra os ao vivo dos addons
// (indices de lista[]); OK abre os links do jogo.
static int arAddonsAoVivo(int *idx, int max) {
  int n = 0;
  for (int i = 0; i < nLista && n < max; i++) if (lista[i].estado == JG_AO_VIVO) idx[n++] = i;
  return n;
}
static void arAtAddVivo(int pos, int id) { (void)pos; arAbrirLinksDe(id, NULL); }
// "LAL · IND" quando o titulo do clipe tem os dois times de um jogo do placar;
// senao o nome curto da liga.
static void arTagClipe(const ArClipe *c, char *d, size_t n) {
  const ArLigaInfo *li = ar_liga_info(c->ligaIdx);
  d[0] = 0;
  for (int g = 0; g < arNJogos; g++)
    if (arJogos[g].casa[0] && arJogos[g].fora[0] && strstr(c->titulo, arJogos[g].casa) && strstr(c->titulo, arJogos[g].fora)) {
      snprintf(d, n, "%.8s \xc2\xb7 %.8s", arJogos[g].casaSigla, arJogos[g].foraSigla);
      return;
    }
  if (li && li->nome) snprintf(d, n, "%.40s", li->nome);
}
static void arFcDest(int i, int b) { (void)b; arZona = AR_ZONA_DEST; arFocoDest = i; }
// OK num clipe: pede o link (o fio resolve) e a atualizacao manda tocar.
static void arAtDest(int i, int b) {
  (void)b;
  if (i < 0 || i >= arNDest) return;
  arZona = AR_ZONA_DEST; arFocoDest = i;
  snprintf(arDestPedido, sizeof arDestPedido, "%s", arDest[i].id);
  arDestPedidoEm = SDL_GetTicks();
  arena_pedir_clipe(arDest[i].id);
}
// OK num placar ao vivo: o jogo vai para o destaque e fica la (fixado) ate acabar.
static void arFixarHero(int pos, int j) {
  (void)pos;
  if (j < 0 || j >= arNJogos) return;
  snprintf(arHeroFixo, sizeof arHeroFixo, "%s", arJogos[j].id);
  arZona = AR_ZONA_HERO; arFocoHero = 0;
  arRolarY = 0.0f;
}
static void arFcProx(int i, int b)  { (void)b; arZona = AR_ZONA_PROX; arFocoProx = i; }
static void arFcLista(int i, int b) { (void)b; arZona = AR_ZONA_LISTA; arFocoLista = i; arFocoLivePhPill = -1; }
static void arFcModal(int i, int b) { (void)b; arFocoModal = i; }
static void arFcSeg(int i, int b)   { (void)b; arZona = AR_ZONA_SEGS; arFocoSeg = i; }
static void arFcVazio(int a, int b) { (void)b; arZona = AR_ZONA_LISTA; arFocoVazio = (a == AR_ABA_AGENDA) ? 1 : 0; }
static void arFcHubJogo(int i, int b) { (void)b; arFocoModal = i; arFocoHubSino = 0; }
static void arFcHubSino(int i, int b) { (void)b; arFocoModal = i; arFocoHubSino = 1; }

static void arAtAba(int i, int b)        { (void)b; arTrocarAba(i); }
static void arAtEsconder(int a, int b)   { (void)a; (void)b; arEsconderAlternar(); }
static void arAtAjustes(int a, int b)    { (void)a; (void)b; ajustes_pedir_abrir_modulo(2); }
// BUSCA NA ARENA (Studio 2 / mockup "Arena on a phone", 22/12/2026): o botao
// de lupa abre o teclado; o texto filtra a Agenda e o Ao vivo por time ou liga.
// Buscar de novo com o campo vazio limpa.
static void arAtBusca(int a, int b) {
  (void)a; (void)b;
  arPedindoBusca = 1;
  teclado_abrir_com(i18n("Buscar jogos e times"), i18n("Time ou liga"), 40, TECLADO_ALFA_BUSCA, arBusca);
  teclado_permitir_vazio(1);
  teclado_aceitar_utf8(1);
}
// `q` (arBuscaN, ja normalizada) aparece em `t`? Sem caixa e sem acento: "sao paulo" e
// "São Paulo" acham o mesmo time.
static int arContem(const char *t, const char *q) {
  char a[160];
  busca_normalizar(t ? t : "", a, sizeof a);
  return strstr(a, q) != NULL;
}
static void arAbrirMulti(const ArJogo *j);
static void arAbrirPhWatch(const ArJogo *j);
static int  arLigaTemFb(const char *ligaSlug, char *dst, size_t n);
static void arTocarYtVivoPara(const char *ligaSlug, const char *casa, const char *fora);
static void arAbrirFacebook(const char *ligaSlug);
static void arAtJogo(int pos, int j)     {
  (void)pos;
  if (j >= 0 && j < arNJogos) {
    const ArLigaInfo *li = ar_liga_info(arJogos[j].ligaIdx);
    if (li && li->ehPh) arAbrirPhWatch(&arJogos[j]);
    else if (arJogos[j].tipoEvento == AR_EV_CORRIDA || arJogos[j].tipoEvento == AR_EV_LUTA) arAbrirMulti(&arJogos[j]);
    else arAbrirCentral(&arJogos[j]);
  }
}
static int arPhLiveCardOpcoes(const ArJogo *g, int *opts, int max) {
  const ArLigaInfo *li;
  int n = 0;
  if (!g || !opts || max <= 0) return 0;
  li = ar_liga_info(g->ligaIdx);
  if (!li || !li->ehPh || g->estado != AR_ST_VIVO) return 0;
  if (g->emissoras[0] && n < max) opts[n++] = 0;   // Assistir · IPTV
  if (n < max) opts[n++] = 1;                       // YouTube ao vivo
  if (arLigaTemFb(li->liga, NULL, 0) && n < max) opts[n++] = 2; // Facebook
  return n;
}
static void arFcLivePhPill(int packed, int j) {
  (void)j;
  arZona = AR_ZONA_LISTA;
  arFocoLista = packed >> 4;
  arFocoLivePhPill = (packed >> 2) & 3;
}
static void arAtLivePhPill(int packed, int j) {
  int opt = packed & 3;
  if (j < 0 || j >= arNJogos) return;
  {
    const ArJogo *g = &arJogos[j];
    const ArLigaInfo *li = ar_liga_info(g->ligaIdx);
    if (opt == 0) {
      ArCanal c;
      memset(&c, 0, sizeof c);
      if (arena_casar_canal(g, &c) && c.valido) arPedirCanal(&c);
      else arAbrirPhWatch(g);
    } else if (opt == 1 && li) {
      arTocarYtVivoPara(li->liga, g->casa, g->fora);
    } else if (opt == 2 && li) {
      arAbrirFacebook(li->liga);
    }
  }
}
static void arAtProx(int pos, int j)     { (void)pos; if (j < 0) arAbrirTimesModal(); else arAlternarLembreteProx(j); }
static void arAtDia(int d, int b)        { (void)b; arTrocarDia(d); }
static void arAtLigaFav(int l, int b)    { (void)b; arAlternarLigaFav(l); }
static void arAtLigaClassif(int l, int b){ (void)b; arSelLigaClassif(l); }
static void arAtLigaTimes(int l, int b)  { (void)b; arSelLigaTimes(l); }
static void arAtTime(int i, int b)       { (void)b; arSeguirTime(i); }
static void arFecharModal(void);
static void arAtFecharModal(int a, int b){ (void)a; (void)b; arFecharModal(); }

// Step 7 (arena2_ui.inc)
static void arAbrirPaginaLiga(int ligaIdx);
static void arAbrirPhWatch(const ArJogo *j);
static int  arMontarChipsLigas(int *ligaIds, int *conts, int max);
static void arFcChip(int i, int b);
static void arAtChip(int i, int ligaId);
static void arAtAbrirLiga(int l, int b);
static int  arTeclaLigaPag(SDL_Keycode k, int voltar, int ok);
static int  arTeclaMulti(SDL_Keycode k, int voltar, int ok);
static int  arTeclaPhWatch(SDL_Keycode k, int voltar, int ok);
static int  arTeclaPhFontes(SDL_Keycode k, int voltar, int ok);
static int  arColetarPhJogos(int *idx, int max);
static int  arPhHeroOpcoes(int heroJ, int *opts, int max);
static void arAtPhHeroBtn(int opt, int jogoIdx);
static void arAtPhCard(int pos, int jogoIdx);
static int  arLigaTemFb(const char *ligaSlug, char *dst, size_t n);
static void arTocarYtVivoPara(const char *ligaSlug, const char *casa, const char *fora);
static void arAbrirFacebook(const char *ligaSlug);
static void arDesenharModalLiga(GfxRect m, GfxRect clip, Uint32 agora);
static void arDesenharModalMulti(GfxRect m, GfxRect clip);
static void arDesenharPhSports(Uint32 agora, float topoY);
static void arDesenharModalPhWatch(GfxRect m, GfxRect clip);
static void arDesenharModalPhFontes(GfxRect m, GfxRect clip);
static void arDesenharModalFbQr(void);

// --- teclado (D-pad) da Legacy Arena ------------------------------------------
static int arTecla(SDL_Keycode k) {
  int voltar = (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE);
  int ok = (k == SDLK_RETURN || k == SDLK_KP_ENTER);
  int q;
  // Uma tecla devolve a rolagem ao foco.
  arLivreY = arLivreModal = 0;
  for (q = 0; q < AR_FX_N; q++) arLivreX[q] = 0;

  if (arModal == AR_MOD_LIGA) return arTeclaLigaPag(k, voltar, ok);
  if (arModal == AR_MOD_MULTI) return arTeclaMulti(k, voltar, ok);
  if (arModal == AR_MOD_PH_WATCH) return arTeclaPhWatch(k, voltar, ok);
  if (arModal == AR_MOD_PH_FONTES) return arTeclaPhFontes(k, voltar, ok);
  if (arModal == AR_MOD_FB_QR) {
    if (voltar) { arFecharModal(); return 1; }
    return 1;
  }
  if (arModal == AR_MOD_CENTRAL) {
    if (voltar) { arFecharModal(); return 1; }
    if (k == SDLK_LEFT && arFocoModal > 0) arFocoModal--;
    else if (k == SDLK_RIGHT && arFocoModal < 5) arFocoModal++;
    else if (k == SDLK_UP) arRolarModal -= 80.0f;     // limitado no desenho
    else if (k == SDLK_DOWN) arRolarModal += 80.0f;
    else if (ok) arPtCentralBtn(arFocoModal, 0);
    return 1;
  }
  if (arModal == AR_MOD_TIMES) {
    if (voltar) {
      if (arWizPasso == 1) { arAtWizPasso(0, 0); return 1; }
      arModal = AR_MOD_NADA; return 1;
    }
    // O botao de acao ("Proximo" no passo 1, "Concluir" no passo 2, no alto a
    // direita do titulo) e a parada de foco de indice n (n = ligas / times):
    // Cima na primeira fileira ou Baixo na ultima chegam nele.
    if (arWizPasso == 0) {
      int nL = ar_ligas_n(), cols = estreita() ? 2 : 3;
      int ultLin = nL > 0 ? (nL - 1) / cols : 0;
      if (arFocoModal >= nL) {
        arFocoModal = nL;
        if (k == SDLK_DOWN && nL > 0) arFocoModal = 0;
        else if (ok) arAtWizPasso(1, 0);
        return 1;
      }
      if (k == SDLK_LEFT && arFocoModal > 0) arFocoModal--;
      else if (k == SDLK_RIGHT && arFocoModal + 1 < nL) arFocoModal++;
      else if (k == SDLK_UP) arFocoModal = arFocoModal >= cols ? arFocoModal - cols : nL;
      else if (k == SDLK_DOWN) {
        if (arFocoModal + cols < nL) arFocoModal += cols;
        else if (arFocoModal / cols < ultLin) arFocoModal = nL - 1;
        else arFocoModal = nL;
      }
      else if (ok) arAlternarLigaFav(arFocoModal);
      return 1;
    } else {
      ArTime tms[AR_MAX_TIMES_LIGA];
      int nt = arena_times(arLigaSel, tms, AR_MAX_TIMES_LIGA, NULL), cols = estreita() ? 1 : 2;
      int ultLin = nt > 0 ? (nt - 1) / cols : 0;
      if (arFocoModal >= nt) {   // "Concluir"
        arFocoModal = nt;
        if (k == SDLK_DOWN && nt > 0) arFocoModal = 0;
        else if (k == SDLK_LEFT && arLigaSel > 0) arSelLigaTimes(arLigaSel - 1);
        else if (k == SDLK_RIGHT && arLigaSel + 1 < ar_ligas_n()) arSelLigaTimes(arLigaSel + 1);
        else if (ok) arModal = AR_MOD_NADA;
        return 1;
      }
      if (k == SDLK_LEFT) {
        if (cols > 1 && (arFocoModal % cols) > 0) arFocoModal--;
        else if (arLigaSel > 0) arSelLigaTimes(arLigaSel - 1);
      } else if (k == SDLK_RIGHT) {
        if (cols > 1 && (arFocoModal % cols) + 1 < cols && arFocoModal + 1 < nt) arFocoModal++;
        else if (arLigaSel + 1 < ar_ligas_n()) arSelLigaTimes(arLigaSel + 1);
      } else if (k == SDLK_UP) arFocoModal = arFocoModal >= cols ? arFocoModal - cols : nt;
      else if (k == SDLK_DOWN) {
        if (arFocoModal + cols < nt) arFocoModal += cols;
        else if (arFocoModal / cols < ultLin) arFocoModal = nt - 1;
        else arFocoModal = nt;
      }
      else if (ok) arSeguirTime(arFocoModal);
      return 1;
    }
  }
  if (arModal == AR_MOD_TIME) {
    // Proximos: Direita vai da linha ao sino (lembrete) dela; Direita no sino
    // (ou sem jogo) passa para Passados; Esquerda volta.
    int nf = arTjNaAba();
    if (arFocoModal >= nf) arFocoModal = nf > 0 ? nf - 1 : 0;
    if (arTimeHubAba != 0 || !nf) arFocoHubSino = 0;
    if (voltar) { arFecharModal(); return 1; }
    if (k == SDLK_LEFT) {
      if (arFocoHubSino) arFocoHubSino = 0;
      else if (arTimeHubAba > 0) arAtTimeHubAba(0, 0);
    } else if (k == SDLK_RIGHT) {
      if (arTimeHubAba == 0 && nf > 0 && !arFocoHubSino) arFocoHubSino = 1;
      else if (arTimeHubAba == 0) arAtTimeHubAba(1, 0);
    }
    else if (k == SDLK_UP && arFocoModal > 0) arFocoModal--;
    else if (k == SDLK_DOWN && arFocoModal + 1 < nf) arFocoModal++;
    else if (ok && nf > 0) {
      if (arFocoHubSino) arAtTimeHubLemb(arFocoModal, 0);
      else arAtTimeHubJogo(arFocoModal, 0);
    }
    return 1;
  }
  if (arAba == AR_ABA_ADDONS) {
    int maxA = arGearVisivel ? AR_ABA_N + 2 : (arEscVisivel ? AR_ABA_N : AR_ABA_N - 1);
    if (k == SDLK_UP && fileira == R_FILTROS && arZona != AR_ZONA_ABAS) { arZona = AR_ZONA_ABAS; arFocoAba = AR_ABA_ADDONS; return 1; }
    if (arZona == AR_ZONA_ABAS) {
      if (k == SDLK_LEFT) {
        if (arFocoAba == AR_ABA_N + 1 && !arEscVisivel) arFocoAba = AR_ABA_N - 1;
        else if (arFocoAba > 0) arFocoAba--;
        else sair = 1;
      } else if (k == SDLK_RIGHT) {
        if (arFocoAba == AR_ABA_N - 1 && !arEscVisivel && arGearVisivel) arFocoAba = AR_ABA_N + 1;
        else if (arFocoAba < maxA) arFocoAba++;
        else pediuRelogio = 1;
      } else if (k == SDLK_DOWN) arZona = AR_ZONA_LISTA;
      else if (ok) {
        if (arFocoAba == AR_ABA_N + 2) arAtAjustes(0, 0);
        else if (arFocoAba == AR_ABA_N + 1) arAtBusca(0, 0);
        else if (arFocoAba == AR_ABA_N) arEsconderAlternar();
        else arTrocarAba(arFocoAba);
      }
      else if (voltar) sair = 1;
      return 1;
    }
    return 0;   // jogosui.c trata o painel de addons normalmente
  }

  // Voltar: do conteudo sobe para as abas; das abas sai da tela.
  if (voltar) {
    if (arZona != AR_ZONA_ABAS) { arZona = AR_ZONA_ABAS; arFocoAba = arAba; }
    else sair = 1;
    return 1;
  }

  if (arZona == AR_ZONA_ABAS) {
    int maxA = arGearVisivel ? AR_ABA_N + 2 : (arEscVisivel ? AR_ABA_N : AR_ABA_N - 1);
    if (arFocoAba > maxA) arFocoAba = maxA;
    if (k == SDLK_LEFT) {
      if (arFocoAba == AR_ABA_N + 1 && !arEscVisivel) arFocoAba = AR_ABA_N - 1;
      else if (arFocoAba > 0) arFocoAba--;
      else sair = 1;
    } else if (k == SDLK_RIGHT) {
      if (arFocoAba == AR_ABA_N - 1 && !arEscVisivel && arGearVisivel) arFocoAba = AR_ABA_N + 1;
      else if (arFocoAba < maxA) arFocoAba++;
      else pediuRelogio = 1;
    } else if (k == SDLK_DOWN) {
      if (arAba == AR_ABA_MINHA) arZona = AR_ZONA_HERO;
      else if (arAba == AR_ABA_VIVO || arAba == AR_ABA_AGENDA || arAba == AR_ABA_PH) { arZona = AR_ZONA_CHIPS; arFocoChip = 0; }
      else arZona = AR_ZONA_LISTA;
    } else if (ok) {
      if (arFocoAba == AR_ABA_N + 2) arAtAjustes(0, 0);
        else if (arFocoAba == AR_ABA_N + 1) arAtBusca(0, 0);
      else if (arFocoAba == AR_ABA_N) arEsconderAlternar();
      else arTrocarAba(arFocoAba);
    }
    return 1;
  }

  if (esPagina()) return esTecla(k, ok);
  if (arAba == AR_ABA_MINHA) {
    int vivoIdx[8], nVivo = arColetarAoVivo(vivoIdx, AR_VIVO_N);
    int proxIdx[8], nProx = arColetarProximos(proxIdx, AR_PROX_N);
    int emp = celular() ? acEmPe() : arEmpilhado();
    int nSeg = arena_seguidos(NULL, 0);
    int addVivo[8], nAddV = nVivo ? 0 : arAddonsAoVivo(addVivo, AR_VIVO_N);
    if (nAddV) nVivo = nAddV;   // as linhas da caixa sao as dos addons
    int nDestK = celular() ? arNDest : arNDest < (emp ? 2 : AR_DEST_N) ? arNDest : (emp ? 2 : AR_DEST_N);
    if (nSeg > AR_SEG_N) nSeg = AR_SEG_N;
    if (celular() && nVivo > acVisiveis()) nVivo = acVisiveis();
    if (arZona == AR_ZONA_VIVO && !nVivo) arZona = AR_ZONA_HERO;
    if (arZona == AR_ZONA_SEGS && !nSeg) { arZona = AR_ZONA_PROX; arFocoProx = nProx; }
    if (arFocoVivo >= nVivo) arFocoVivo = nVivo > 0 ? nVivo - 1 : 0;
    if (arFocoProx > nProx) arFocoProx = nProx;   // nProx = "editar"
    if (arFocoSeg >= nSeg) arFocoSeg = nSeg > 0 ? nSeg - 1 : 0;
    if (arZona == AR_ZONA_HERO) {
      if (arFocoHero >= arHeroNBot) arFocoHero = arHeroNBot > 0 ? arHeroNBot - 1 : 0;
      if (k == SDLK_UP) arZona = AR_ZONA_ABAS;
      else if (k == SDLK_DOWN) {
        if (emp && nVivo > 0) { arZona = AR_ZONA_VIVO; arFocoVivo = 0; }
        else if (nDestK > 0) { arZona = AR_ZONA_DEST; if (arFocoDest >= nDestK) arFocoDest = 0; }
        else { arZona = AR_ZONA_PROX; arFocoProx = nProx > 0 ? 0 : nProx; }
      } else if (k == SDLK_LEFT) { if (arFocoHero > 0) arFocoHero--; else sair = 1; }
      else if (k == SDLK_RIGHT) {
        if (arFocoHero + 1 < arHeroNBot) arFocoHero++;
        else if (!emp && nVivo > 0) { arZona = AR_ZONA_VIVO; arFocoVivo = 0; }
      } else if (ok) arPtHeroBtn(arFocoHero, 0);
    } else if (arZona == AR_ZONA_VIVO) {
      if (k == SDLK_LEFT) { if (!emp) arZona = AR_ZONA_HERO; else sair = 1; }
      else if (k == SDLK_UP) { if (arFocoVivo > 0) arFocoVivo--; else arZona = emp ? AR_ZONA_HERO : AR_ZONA_ABAS; }
      else if (k == SDLK_DOWN) {
        if (arFocoVivo + 1 < nVivo) arFocoVivo++;
        else if (nDestK > 0) { arZona = AR_ZONA_DEST; if (arFocoDest >= nDestK) arFocoDest = 0; }
        else { arZona = AR_ZONA_PROX; arFocoProx = nProx > 0 ? 0 : nProx; }
      } else if (ok && arFocoVivo < nVivo) {
        if (nAddV) arAtAddVivo(arFocoVivo, lista[addVivo[arFocoVivo]].id);   // links do jogo dos addons
        else arFixarHero(arFocoVivo, vivoIdx[arFocoVivo]);   // fixa no destaque
      }
    } else if (arZona == AR_ZONA_DEST) {   // Destaques agora
      if (arFocoDest >= nDestK) arFocoDest = nDestK ? nDestK - 1 : 0;
      if (!nDestK) arZona = AR_ZONA_PROX;
      else if (k == SDLK_LEFT) { if (arFocoDest > 0) arFocoDest--; else sair = 1; }
      else if (k == SDLK_RIGHT) { if (arFocoDest + 1 < nDestK) arFocoDest++; }
      else if (k == SDLK_UP) { if (emp && nVivo > 0) { arZona = AR_ZONA_VIVO; arFocoVivo = nVivo - 1; } else arZona = AR_ZONA_HERO; }
      else if (k == SDLK_DOWN) { arZona = AR_ZONA_PROX; arFocoProx = nProx > 0 ? 0 : nProx; }
      else if (ok) arAtDest(arFocoDest, 0);
    } else if (arZona == AR_ZONA_SEGS) {   // pilulas dos times seguidos -> Team Hub
      if (k == SDLK_LEFT) { if (arFocoSeg > 0) arFocoSeg--; else sair = 1; }
      else if (k == SDLK_RIGHT) { if (arFocoSeg + 1 < nSeg) arFocoSeg++; }
      else if (k == SDLK_UP) { arZona = AR_ZONA_PROX; arFocoProx = nProx; }
      else if (k == SDLK_DOWN) { if (nProx > 0) { arZona = AR_ZONA_PROX; arFocoProx = 0; } }
      else if (ok) arAtTimeHubSeg(arFocoSeg, 0);
    } else {   // AR_ZONA_PROX: "editar" (arFocoProx == nProx) fica em cima das pilulas e dos cartoes
      int naEdicao = arFocoProx >= nProx;
      int zonaCima = nDestK > 0 ? AR_ZONA_DEST : (emp && nVivo > 0) ? AR_ZONA_VIVO : AR_ZONA_HERO;
      if (naEdicao) {
        if (k == SDLK_UP) { arZona = zonaCima; if (zonaCima == AR_ZONA_VIVO) arFocoVivo = nVivo - 1; }
        else if (k == SDLK_DOWN && nSeg > 0) { arZona = AR_ZONA_SEGS; arFocoSeg = 0; }
        else if (k == SDLK_DOWN && nProx > 0) arFocoProx = 0;
        else if (k == SDLK_LEFT) sair = 1;
        else if (ok) arAbrirTimesModal();
      } else if (emp) {   // cartoes um embaixo do outro
        if (k == SDLK_UP) {
          if (arFocoProx > 0) arFocoProx--;
          else if (nSeg > 0) arZona = AR_ZONA_SEGS;
          else arFocoProx = nProx;
        }
        else if (k == SDLK_DOWN) { if (arFocoProx + 1 < nProx) arFocoProx++; }
        else if (k == SDLK_LEFT) sair = 1;
        else if (ok) arAlternarLembreteProx(proxIdx[arFocoProx]);
      } else {            // cartoes lado a lado
        if (k == SDLK_UP) { if (nSeg > 0) arZona = AR_ZONA_SEGS; else arFocoProx = nProx; }
        else if (k == SDLK_LEFT) { if (arFocoProx > 0) arFocoProx--; else sair = 1; }
        else if (k == SDLK_RIGHT) { if (arFocoProx + 1 < nProx) arFocoProx++; }
        else if (ok) arAlternarLembreteProx(proxIdx[arFocoProx]);
      }
    }
    return 1;
  }

  // Abas de grade/lista: Ao vivo (2 col), Agenda (2 col), Ligas (3 col), PH Sports, Classificacao.
  if (arAba == AR_ABA_VIVO || arAba == AR_ABA_AGENDA) {
    int itens[AR_MAX_JOGOS], nIt = arListaItens(itens, AR_MAX_JOGOS);
    int cols = arEmpilhado() ? 1 : 2, nLad = arAba == AR_ABA_VIVO ? esLadrilhosN(itens, nIt) : 0;   // nLad = os cartoes grandes do Estadio
    if (arZona == AR_ZONA_CHIPS) {
      int lids[32], cnts[32], nC = arMontarChipsLigas(lids, cnts, 31);
      int temTodasBtn = !ajustes_arena_todas_ligas();
      int totC = nC + (temTodasBtn ? 1 : 0);
      if (arFocoChip >= totC) arFocoChip = totC > 0 ? totC - 1 : 0;
      if (k == SDLK_UP) arZona = AR_ZONA_ABAS;
      else if (k == SDLK_DOWN) arZona = AR_ZONA_LISTA;
      else if (k == SDLK_LEFT) { if (arFocoChip > 0) arFocoChip--; else sair = 1; }
      else if (k == SDLK_RIGHT && arFocoChip + 1 < totC) arFocoChip++;
      else if (ok && totC > 0) arAtChip(arFocoChip, (temTodasBtn && arFocoChip == nC) ? -2 : lids[arFocoChip]);
      return 1;
    }
    if (arFocoLista >= nIt) { arFocoLista = nIt > 0 ? nIt - 1 : 0; arFocoLivePhPill = -1; }
    // Ao vivo sem jogo: os dois botoes do vazio ("Ver Ao vivo nos Add-ons" e
    // "Ver Agenda de hoje") sao paradas de foco, lado a lado ou empilhados.
    if (!nIt && arAba == AR_ABA_VIVO) {
      if (k == SDLK_UP) { if (arFocoVazio > 0) arFocoVazio = 0; else arZona = AR_ZONA_CHIPS; }
      else if (k == SDLK_DOWN || k == SDLK_RIGHT) arFocoVazio = 1;
      else if (k == SDLK_LEFT) { if (arFocoVazio > 0) arFocoVazio = 0; else sair = 1; }
      else if (ok) arTrocarAba(arFocoVazio ? AR_ABA_AGENDA : AR_ABA_ADDONS);
      return 1;
    }
    // Estadio: dos cartoes grandes de cima, a seta vai ao cartao mais perto.
    if (arAba == AR_ABA_VIVO && arFocoLista < nLad + cols && arFocoLivePhPill < 0 && nLad && !ok &&
        (arFocoLista < nLad || k == SDLK_UP)) {
      if (!esAndar(k, nIt)) { if (k == SDLK_UP) arZona = AR_ZONA_CHIPS; else if (k == SDLK_LEFT) sair = 1; }
      return 1;
    }
    // Cartao PH ao vivo: D-pad entra nas pilulas de acao (Assistir / YouTube / Facebook).
    {
      int pOpts[3], nP = (arAba == AR_ABA_VIVO && nIt > 0) ? arPhLiveCardOpcoes(&arJogos[itens[arFocoLista]], pOpts, 3) : 0;
      if (nP <= 0) arFocoLivePhPill = -1;
      else if (arFocoLivePhPill >= nP) arFocoLivePhPill = nP - 1;
      if (arFocoLivePhPill >= 0) {
        if (k == SDLK_LEFT) {
          if (arFocoLivePhPill > 0) arFocoLivePhPill--;
          else { arFocoLivePhPill = -1; if (cols > 1 && ((arFocoLista - nLad) % cols) > 0) arFocoLista--; else sair = 1; }
        } else if (k == SDLK_RIGHT) {
          if (arFocoLivePhPill + 1 < nP) arFocoLivePhPill++;
          else if (cols > 1 && ((arFocoLista - nLad) % cols) + 1 < cols && arFocoLista + 1 < nIt) { arFocoLivePhPill = -1; arFocoLista++; }
        } else if (k == SDLK_UP) {
          arFocoLivePhPill = -1;
        } else if (k == SDLK_DOWN) {
          arFocoLivePhPill = -1;
          if (arFocoLista + cols < nIt) arFocoLista += cols;
          else if (arFocoLista + 1 < nIt) arFocoLista = nIt - 1;
        } else if (ok) {
          arAtLivePhPill(pOpts[arFocoLivePhPill], itens[arFocoLista]);
        }
        return 1;
      }
      if (k == SDLK_DOWN && nP > 0) { arFocoLivePhPill = 0; return 1; }
    }
    if (k == SDLK_UP) { if (arFocoLista >= cols) arFocoLista -= cols; else arZona = AR_ZONA_CHIPS; }
    else if (k == SDLK_DOWN) {
      if (arFocoLista + cols < nIt) arFocoLista += cols;
      else if (arFocoLista + 1 < nIt) arFocoLista = nIt - 1;
    } else if (k == SDLK_LEFT) {
      if (cols > 1 && ((arFocoLista - nLad) % cols) > 0) arFocoLista--;
      else if (arAba == AR_ABA_AGENDA && arDia > 0) arTrocarDia(arDia - 1);
      else sair = 1;
    } else if (k == SDLK_RIGHT) {
      if (cols > 1 && ((arFocoLista - nLad) % cols) + 1 < cols && arFocoLista + 1 < nIt) arFocoLista++;
      else if (arAba == AR_ABA_AGENDA && arDia < 2) arTrocarDia(arDia + 1);
    } else if (ok && arFocoLista < nIt) {
      arAtJogo(arFocoLista, itens[arFocoLista]);
    }
    return 1;
  }
  if (arAba == AR_ABA_PH) {
    int phIdx[64], nPh = arColetarPhJogos(phIdx, 64);
    int heroJ = nPh > 0 ? phIdx[0] : -1;
    int phLigas[8], nPhL = 0, i;
    phLigas[nPhL++] = -1;
    for (i = 0; i < ar_ligas_n() && nPhL < 8; i++) {
      const ArLigaInfo *li = ar_liga_info(i);
      if (li && li->ehPh) phLigas[nPhL++] = i;
    }
    if (arZona == AR_ZONA_CHIPS) {
      if (arFocoChip >= nPhL) arFocoChip = nPhL > 0 ? nPhL - 1 : 0;
      if (k == SDLK_UP) arZona = AR_ZONA_ABAS;
      else if (k == SDLK_DOWN) { arZona = AR_ZONA_HERO; arFocoPhBot = 0; }
      else if (k == SDLK_LEFT) { if (arFocoChip > 0) arFocoChip--; else sair = 1; }
      else if (k == SDLK_RIGHT && arFocoChip + 1 < nPhL) arFocoChip++;
      else if (ok && nPhL > 0) arAtChip(arFocoChip, phLigas[arFocoChip]);
      return 1;
    }
    if (arZona == AR_ZONA_HERO) {
      int opts[6], nB = arPhHeroOpcoes(heroJ, opts, 6);
      if (arFocoPhBot >= nB) arFocoPhBot = nB > 0 ? nB - 1 : 0;
      if (k == SDLK_UP) arZona = AR_ZONA_CHIPS;
      else if (k == SDLK_DOWN && nPh > 0) { arZona = AR_ZONA_LISTA; arFocoLista = 0; }
      else if (k == SDLK_LEFT) { if (arFocoPhBot > 0) arFocoPhBot--; else sair = 1; }
      else if (k == SDLK_RIGHT) {
        if (arFocoPhBot + 1 < nB) arFocoPhBot++;
        else if (!arEmpilhado() && nPh > 0) { arZona = AR_ZONA_LISTA; arFocoLista = 0; }
      } else if (ok && nB > 0) arAtPhHeroBtn(opts[arFocoPhBot], heroJ);
      return 1;
    }
    if (arFocoLista >= nPh) arFocoLista = nPh > 0 ? nPh - 1 : 0;
    if (k == SDLK_UP) {
      if (arFocoLista > 0) arFocoLista--;
      else arZona = arEmpilhado() ? AR_ZONA_HERO : AR_ZONA_CHIPS;
    }
    else if (k == SDLK_DOWN && arFocoLista + 1 < nPh) arFocoLista++;
    else if (k == SDLK_LEFT) arZona = AR_ZONA_HERO;
    else if (ok && nPh > 0) arAtPhCard(arFocoLista, phIdx[arFocoLista]);
    return 1;
  }
  if (arAba == AR_ABA_LIGAS) {
    int nL = ar_ligas_n(), cols = arEmpilhado() ? 2 : 3;
    if (arFocoLista >= nL) arFocoLista = nL > 0 ? nL - 1 : 0;
    if (k == SDLK_UP) { if (arFocoLista >= cols) arFocoLista -= cols; else arZona = AR_ZONA_ABAS; }
    else if (k == SDLK_DOWN) {
      if (arFocoLista + cols < nL) arFocoLista += cols;
      else if (arFocoLista + 1 < nL) arFocoLista = nL - 1;
    } else if (k == SDLK_LEFT) {
      if ((arFocoLista % cols) > 0) arFocoLista--; else sair = 1;
    } else if (k == SDLK_RIGHT) {
      if ((arFocoLista % cols) + 1 < cols && arFocoLista + 1 < nL) arFocoLista++;
    } else if (ok) arAbrirPaginaLiga(arFocoLista);
    return 1;
  }
  if (arAba == AR_ABA_CLASSIF) {
    ArClassif cl[AR_MAX_CLASSIF];
    int nc = arena_classif(arLigaSel, cl, AR_MAX_CLASSIF, NULL);
    if (arFocoLista >= nc) arFocoLista = nc > 0 ? nc - 1 : 0;
    if (k == SDLK_UP) { if (arFocoLista > 0) arFocoLista--; else arZona = AR_ZONA_ABAS; }
    else if (k == SDLK_DOWN && arFocoLista + 1 < nc) arFocoLista++;
    else if (k == SDLK_LEFT) { if (arLigaSel > 0) arSelLigaClassif(arLigaSel - 1); else sair = 1; }
    else if (k == SDLK_RIGHT && arLigaSel + 1 < ar_ligas_n()) arSelLigaClassif(arLigaSel + 1);
    return 1;
  }
  return 1;
}

// --- desenho da Legacy Arena ---------------------------------------------------
static int arHexDig(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}
static void arCorTime(const char *hex, const char *nome, float *r, float *g, float *b) {
  if (hex) {
    const char *p = (*hex == '#') ? hex + 1 : hex;
    int a = arHexDig(p[0]), c = arHexDig(p[1]), d = arHexDig(p[2]), e = arHexDig(p[3]), f = arHexDig(p[4]), h = arHexDig(p[5]);
    if (a >= 0 && c >= 0 && d >= 0 && e >= 0 && f >= 0 && h >= 0) {
      float rr = (a * 16 + c) / 255.0f, gg = (d * 16 + e) / 255.0f, bb = (f * 16 + h) / 255.0f;
      // Garante luminosidade minima no fundo escuro (times pretos/azul-marinho ainda brilham).
      float lum = 0.299f * rr + 0.587f * gg + 0.114f * bb;
      if (lum < 0.22f) {
        float k = (0.22f - lum);
        rr = fminf(1.0f, rr + k); gg = fminf(1.0f, gg + k); bb = fminf(1.0f, bb + k);
      }
      *r = rr; *g = gg; *b = bb;
      return;
    }
  }
  corTime(nome, r, g, b);
}

static void arDesenharEscudo(float cx, float cy, float d, const char *nome, const char *sigla,
                             const char *logoUrl, const char *corHex) {
  float r, g, b;
  char ini[8];
  GLuint tex = (logoUrl && logoUrl[0]) ? tex_obter_logo_larg(logoUrl, d) : 0;
  arCorTime(corHex, nome, &r, &g, &b);
  if (tex) {
    float asp = tex_aspecto(logoUrl);
    float inner = d * 0.80f, lw = inner, lh = inner;
    if (asp > 0.05f && asp < 20.0f) {
      if (asp >= 1.0f) lh = inner / asp;
      else lw = inner * asp;
    }
    // Halo suave na cor oficial do time atras do escudo transparente da ESPN.
    gfx_cor((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, r, g, b, d >= 70.0f ? 0.22f : 0.14f);
    if (d >= 60.0f)
      gfx_anel((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, 1.5f, 1.0f, 1.0f, 1.0f, 0.16f);
    gfx_tex_aspect_atual = 0.0f;
    gfx_rect((GfxRect){ cx - lw * 0.5f, cy - lh * 0.5f, lw, lh }, tex, GFX_TEXTO, 0, 0, 0, 0.0f, 1, 1, 1, 1.0f);
    return;
  }
  gfx_cor((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, r, g, b, 0.92f);
  gfx_anel((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, d >= 60.0f ? 2.0f : 1.0f, 1.0f, 1.0f, 1.0f, 0.24f);
  if (sigla && sigla[0]) snprintf(ini, sizeof ini, "%.4s", sigla);
  else jogos_iniciais(nome, ini, sizeof ini);
  {
    TxtEstilo st = d >= 76.0f ? TXT_G21B : d >= 34.0f ? TXT_G16B : TXT_PG_FIM;
    TxtLinha t = txt_linha_cru(st, ini, 255, 255, 255, 255);
    if (t.w <= d - 4.0f) txt_desenhar(t, cx - t.w * 0.5f, cy - t.h * 0.5f);
  }
}

// Pontos coloridos de forma (W verde, D ambar/cinza, L vermelho) centrados em cx.
static void arDesenharFormaDots(float cx, float y, const char *forma) {
  char itens[6];
  int n = 0, i;
  float dot = 10.0f, gap = 7.0f, tot, x;
  if (!forma || !forma[0]) return;
  for (i = 0; forma[i] && n < 5; i++) {
    char c = forma[i];
    if (c == 'W' || c == 'D' || c == 'L' || c == 'V' || c == 'E') itens[n++] = c;
  }
  if (!n) return;
  tot = n * dot + (n - 1) * gap;
  x = cx - tot * 0.5f;
  for (i = 0; i < n; i++, x += dot + gap) {
    float rr = 0.58f, gg = 0.64f, bb = 0.72f;
    if (itens[i] == 'W' || itens[i] == 'V') { rr = 0.24f; gg = 0.86f; bb = 0.59f; }
    else if (itens[i] == 'L') { rr = 0.96f; gg = 0.34f; bb = 0.36f; }
    else { rr = 0.92f; gg = 0.72f; bb = 0.26f; }
    gfx_cor((GfxRect){ x, y, dot, dot }, 0.5f, rr, gg, bb, 0.95f);
  }
}

// Fileira de pilulas que rola de lado (k = AR_FX_*). `manter` fica visivel
// enquanto o dedo nao rolou; `pontoVivo` ganha o ponto vermelho pulsante.
static void arPilulas(int k, float x, float y, float lim, int n, const char *const *rot,
                      int ativo, int foco, int manter, int pontoVivo, Uint32 agora,
                      PonteiroFn focar, PonteiroFn ativar) {
  float h = chipH(), w[32], tot = 0.0f, vis = lim - x, maxR, xs;
  GfxRect clip;
  int i;
  if (n > 32) n = 32;
  if (vis < 40.0f) { arFxH[k] = 0.0f; return; }
  // Rotulo pronto (i18n no chamador): nome de liga e de jogador vai cru.
  i18n_pausar(1);
  for (i = 0; i < n; i++) { w[i] = botao_largura(rot[i], NULL, i == ativo); tot += w[i] + (i ? 10.0f : 0.0f); }
  i18n_pausar(0);
  maxR = tot > vis ? tot - vis : 0.0f;
  if (!arLivreX[k] && manter >= 0 && manter < n) {
    float a = 0.0f, pad = 40.0f;
    for (i = 0; i < manter; i++) a += w[i] + 10.0f;
    if (a + w[manter] - arRolarX[k] > vis - pad) arRolarX[k] = a + w[manter] - vis + pad;
    if (a - arRolarX[k] < pad) arRolarX[k] = a - pad;
  }
  if (arRolarX[k] > maxR) arRolarX[k] = maxR;
  if (arRolarX[k] < 0.0f) arRolarX[k] = 0.0f;
  arFxY[k] = y; arFxH[k] = h; arFxX0[k] = x; arFxX1[k] = lim;
  clip = (GfxRect){ x - 6.0f, y - 8.0f, vis + 12.0f, h + 16.0f };
  gfx_recorte(clip.x, clip.y, clip.w, clip.h);
  xs = x - arRolarX[k];
  for (i = 0; i < n; i++) {
    GfxRect r = { xs, y, w[i], h };
    if (r.x + r.w > clip.x && r.x < clip.x + clip.w) {
      i18n_pausar(1);
      botao_pilula(r, rot[i], NULL, foco == i ? 1.0f : 0.0f, i == ativo, 0, 1.0f);
      i18n_pausar(0);
      if (i == pontoVivo && !reduz()) {
        float pul = 0.55f + 0.45f * sinf((float)agora * 0.006f);
        gfx_cor((GfxRect){ r.x + 10.0f, r.y + h * 0.5f - 4.0f, 8.0f, 8.0f }, 0.5f, 1.0f, 0.30f, 0.31f, pul);
      }
      alvo(r, clip, focar, ativar, i, 0);
    }
    xs += w[i] + 10.0f;
  }
  gfx_sem_recorte();
}

#include "arena_celular.inc"
#include "arcena.h"
#include "arena_estadio.inc"
#include "arena_capa.inc"

static void arDesenharCabecalho(Uint32 agora) {
  if (celular()) { acCabecalho(agora); goto addons; }
  float x = xConteudo(), lim = xRelogio(), y = NV_CHROME_TOP + 10.0f, h = chipH();
  int nVivo = arena_contar_ao_vivo(), esc = ajustes_arena_esconder_placar();
  float limAbas2 = 0.0f;   // > 0: Ajustes/Esconder placar desceram para a linha das abas (tela estreita)
  static const char *const ABAS[AR_ABA_N] = { "Minha Arena", "Ao vivo", "Agenda", "Ligas", "PH Sports", "Tabela", "Add-ons" };
  int i;

  // Brilho de fundo sutil (verde esmeralda + azul do mockup Arena.dc.html)
  // (the Stadium page has its own light: over it these two strips were a band with a hard edge)
  if (!gfx_efeitos_minimos() && !esPagina()) {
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

  // Botao rapido de Ajustes (engrenagem) + "Esconder placar", sempre a
  // esquerda da ilha (lim = xRelogio: o relogio, um aviso ou o que toca em
  // segundo plano, que e bem mais largo). Na tela estreita (duas linhas), sem
  // lugar ao lado da marca, os dois descem para a ponta direita da linha das
  // abas, que fica abaixo da ilha.
  {
    char rot[64];
    float bw, yB = y, limB = lim, piso;
    int focoEsc = (arZona == AR_ZONA_ABAS && arFocoAba == AR_ABA_N), desce;
    GfxRect clipB;
    snprintf(rot, sizeof rot, "%s \xc2\xb7 %s", i18n("Esconder placar"), i18n(esc ? "Ligado" : "Desligado"));
    bw = botao_largura(rot, NULL, esc);
    desce = estreita() && lim - (h + 10.0f + bw) < x + 24.0f;
    if (desce) {
      yB = y + h + 14.0f;
      limB = arLimIlha(yB, h, xFim());
      piso = xConteudo() + 160.0f;   // as abas (que rolam) ainda ficam com um pedaco
    } else {
      piso = x + (estreita() ? 24.0f : 120.0f);
    }
    clipB = (GfxRect){ 0.0f, yB - 8.0f, NV_TELA_W, h + 16.0f };
    {
      GfxRect sr = { limB - h, yB, h, h };
      int focoGear = (arZona == AR_ZONA_ABAS && arFocoAba == AR_ABA_N + 2);
      arGearVisivel = (sr.x > (desce ? xConteudo() : x) + 40.0f);
      if (arGearVisivel) {
        gfx_cor(sr, 0.5f, 1.0f, 1.0f, 1.0f, focoGear ? 0.22f : 0.08f);
        gfx_anel(sr, 0.5f, focoGear ? 2.5f : 1.0f, 1.0f, 1.0f, 1.0f, focoGear ? 0.90f : 0.16f);
        gfx_icone((GfxRect){ sr.x + (sr.w - 22.0f) * 0.5f, sr.y + (sr.h - 22.0f) * 0.5f, 22.0f, 22.0f }, "aj_settings-2", 0.95f, 0.96f, 0.98f, 0.92f);
        alvo(sr, clipB, arFcAba, arAtAjustes, AR_ABA_N + 2, 0);
        limB = sr.x - 10.0f;
        // A lupa, ao lado da engrenagem: cheia no realce com uma busca ativa.
        { GfxRect lr = { limB - h, yB, h, h };
          int focoB = (arZona == AR_ZONA_ABAS && arFocoAba == AR_ABA_N + 1);
          float ar_, ag_, ab_;
          ajustes_acento(&ar_, &ag_, &ab_);
          if (arBusca[0]) gfx_cor(lr, 0.5f, ar_, ag_, ab_, 0.95f);
          else gfx_cor(lr, 0.5f, 1.0f, 1.0f, 1.0f, focoB ? 0.22f : 0.08f);
          gfx_anel(lr, 0.5f, focoB ? 2.5f : 1.0f, 1.0f, 1.0f, 1.0f, focoB ? 0.90f : 0.16f);
          { int t = arBusca[0] ? ajustes_tinta_foco() : 242;
            gfx_icone((GfxRect){ lr.x + (lr.w - 22.0f) * 0.5f, lr.y + (lr.h - 22.0f) * 0.5f, 22.0f, 22.0f }, "aj_search",
                      t / 255.0f, t / 255.0f, t / 255.0f, 0.95f); }
          alvo(lr, clipB, arFcAba, arAtBusca, AR_ABA_N + 1, 0);
          limB = lr.x - 10.0f; }
      } else if (arFocoAba == AR_ABA_N + 2) {
        arFocoAba = AR_ABA_N - 1;
      }
    }
    arEscVisivel = (limB - bw > piso);
    if (arEscVisivel) {
      GfxRect br = { limB - bw, yB, bw, h };
      botao_pilula(br, rot, NULL, focoEsc ? 1.0f : 0.0f, esc, 0, 1.0f);
      alvo(br, clipB, arFcAba, arAtEsconder, AR_ABA_N, 0);
      limB = br.x - 16.0f;
    } else if (arFocoAba == AR_ABA_N) {
      arFocoAba = AR_ABA_N - 1;
    }
    if (desce) limAbas2 = limB;
    else lim = limB;
  }

  // Pilulas das abas: rolam de lado quando nao cabem (a ultima, Add-ons, e o
  // achador de links dos addons: nunca pode sumir).
  {
    char buf[AR_ABA_N][64];
    const char *rot[AR_ABA_N];
    float cx = estreita() ? xConteudo() : x;
    float cy = estreita() ? (y + h + 14.0f) : y;
    float cLim = estreita() ? (limAbas2 > 0.0f ? limAbas2 : arLimIlha(cy, h, xFim())) : lim;
    int foco = arZona == AR_ZONA_ABAS && arFocoAba < AR_ABA_N ? arFocoAba : -1;
    for (i = 0; i < AR_ABA_N; i++) {
      if (i == AR_ABA_VIVO && nVivo > 0) snprintf(buf[i], sizeof buf[i], "%s %d", i18n(ABAS[i]), nVivo);
      else snprintf(buf[i], sizeof buf[i], "%s", i18n(ABAS[i]));
      rot[i] = buf[i];
    }
    arPilulas(AR_FX_ABAS, cx, cy, cLim, AR_ABA_N, rot, arAba, foco, foco >= 0 ? foco : arAba,
              nVivo > 0 ? AR_ABA_VIVO : -1, agora, arFcAba, arAtAba);
  }

addons:
  // Aba Add-ons: a linha de andamento e a frase do antigo cabecalho de Jogos.
  if (arAba == AR_ABA_ADDONS) {
    int lidos = 0, total = 0, pronto = jogos_andamento(&lidos, &total);
    float sx = xConteudo(), slim = xFim(), sy = arCabFim() + 10.0f;
    sy += lmilha_descer(sy);
    char st[96];
    if (!pronto) snprintf(st, sizeof st, i18n("Lendo os addons… %d de %d"), lidos, total);
    else if (total) snprintf(st, sizeof st, i18n("%d jogos em %d addons"), nLista, total);
    else st[0] = 0;
    if (st[0] && slim - sx > 60.0f) {
      TxtLinha ts = txt_linha_corta(TXT_AJ_ESTADO, st, TX, slim - sx);
      txt_desenhar_alpha(ts, slim - ts.w, sy + (AR_STATUS_H - ts.h) * 0.5f, 0.55f);
      slim -= ts.w + 28.0f;
    }
    if (slim - sx > 160.0f) {
      TxtLinha s = txt_linha_corta(TXT_AJ_ESTADO, i18n("Os jogos dos seus addons de esporte, juntos por partida."), TX, slim - sx);
      txt_desenhar_alpha(s, sx, sy + (AR_STATUS_H - s.h) * 0.5f, 0.62f);
    }
  }
}

// O DESTAQUE COM O DETALHE DA ESPN no layout exato do mockup aprovado da Minha
// Arena (22/12/2026), no cartao de 580 de altura: escudos de 124 em y 92,
// nome (26) e "campanha · cestinha" (16); no meio o placar grande, a barra da
// chance de vitoria (240) e as porcentagens; a fileira de y 352 com o quadro
// de parciais (Q1..Q4, T) e o ultimo lance. Os botoes seguem no lugar.
static void arHeroDetalhe(GfxRect hr, const ArJogo *j, Uint32 agora, float cr1, float cg1, float cb1, float cr2, float cg2, float cb2) {
  float ix = hr.x + 60.0f, iw = hr.w - 120.0f, c1 = ix + iw / 6.0f, c2 = ix + iw * 0.5f, c3 = ix + iw * 5.0f / 6.0f;
  float crY = hr.y + 92.0f + 62.0f, d = 124.0f;
  char pCasa[20], pFora[20], t[160];
  int vivo = j->estado == AR_ST_VIVO;
  int quartos = j->esporte == JG_ESP_BASQUETE || j->esporte == JG_ESP_AMERICANO;
  ar_mascarar_placar(0, j->casaPlacar, pCasa, sizeof pCasa);
  ar_mascarar_placar(0, j->foraPlacar, pFora, sizeof pFora);
  for (int sd = 0; sd < 2; sd++) {
    float cc = sd ? c3 : c1;
    const char *rec = sd ? j->foraRec : j->casaRec, *lid = sd ? j->foraLider : j->casaLider;
    if (sd) arDesenharEscudo(c3, crY, d, j->fora, j->foraSigla, j->foraLogo, j->foraCor);
    else arDesenharEscudo(c1, crY, d, j->casa, j->casaSigla, j->casaLogo, j->casaCor);
    // Nome de time vai sempre sem traducao: um time pode ter o nome de uma chave.
    { TxtLinha tn = txt_linha_corta_cru(TXT_G26B, sd ? j->fora : j->casa, 248, 250, 252, 255, iw / 3.0f - 12.0f);
      txt_desenhar(tn, cc - tn.w * 0.5f, crY + d * 0.5f + 10.0f); }
    snprintf(t, sizeof t, "%s%s%s", rec, rec[0] && lid[0] ? " \xc2\xb7 " : "", lid);
    if (t[0]) { TxtLinha ts = txt_linha_cru(TXT_G16B, t, 169, 182, 198, 255);
                if (ts.w > iw / 3.0f) ts = txt_linha_corta_cru(TXT_G16B, lid, 169, 182, 198, 255, iw / 3.0f);
                txt_desenhar(ts, cc - ts.w * 0.5f, crY + d * 0.5f + 48.0f); }
  }
  // O placar grande; um gol/cesta acende um brilho dourado por 1,8 s.
  { float sy = hr.y + 158.0f;
    if (!reduz() && j->placarMudouEm && agora - j->placarMudouEm < 1800u) {
      float a = 1.0f - (float)(agora - j->placarMudouEm) / 1800.0f;
      gfx_cor((GfxRect){ c2 - 150.0f, sy - 56.0f, 300.0f, 112.0f }, 0.3f, 0.95f, 0.76f, 0.19f, 0.30f * a);
    }
    arPlacarPecas(TXT_LOG_COD, pCasa, pFora, c2, sy, 1.0f, 1, NULL);
    if (j->temChance) {
      float bw = 240.0f, bx = c2 - bw * 0.5f, k = (float)j->chanceCasa / 100.0f, by = sy + 56.0f;
      char pa[12], pb[12];
      gfx_cor((GfxRect){ bx, by, bw * k, 8.0f }, 0.5f, cr1, cg1, cb1, 1.0f);
      gfx_cor((GfxRect){ bx + bw * k, by, bw * (1.0f - k), 8.0f }, 0.5f, cr2, cg2, cb2, 1.0f);
      snprintf(pa, sizeof pa, "%d%%", j->chanceCasa);
      snprintf(pb, sizeof pb, "%d%%", 100 - j->chanceCasa);
      { TxtLinha ta = txt_linha_cru(TXT_G14B, pa, 169, 182, 198, 255), tb = txt_linha_cru(TXT_G14B, pb, 169, 182, 198, 255);
        txt_desenhar(ta, bx, by + 14.0f); txt_desenhar(tb, bx + bw - tb.w, by + 14.0f); }
    } }
  // A fileira de baixo: parciais e ultimo lance (caixas escuras de raio 16).
  { float ry = hr.y + 352.0f, rx = ix, rh = 94.0f, rFim = ix + iw;
    if (j->nPer > 0) {
      int np = j->nPer > 6 ? 6 : j->nPer;
      float nw = 76.0f, cw = 40.0f, tw = 46.0f, gw = 16.0f + nw + cw * (float)np + tw + 16.0f;
      GfxRect g = { rx, ry, gw, rh };
      gfx_cor(g, 16.0f / rh, 0.02f, 0.03f, 0.05f, 0.45f);
      for (int k = 0; k <= np; k++) {
        char h[8];
        float colx = k < np ? g.x + 16.0f + nw + cw * (float)k : g.x + 16.0f + nw + cw * (float)np, colw = k < np ? cw : tw;
        int atual = vivo && k == np - 1;
        TxtLinha th;
        if (k == np) snprintf(h, sizeof h, "T");
        else if (quartos) snprintf(h, sizeof h, "Q%d", k + 1);
        else snprintf(h, sizeof h, "%d", k + 1);
        th = atual ? txt_linha_cru(TXT_G16B, h, 61, 220, 151, 255) : txt_linha_cru(TXT_G16B, h, 169, 182, 198, 255);
        txt_desenhar(th, colx + (colw - th.w) * 0.5f, g.y + 10.0f);
        for (int sd = 0; sd < 2; sd++) {
          const char *v = k < np ? (sd ? j->foraPer[k] : j->casaPer[k]) : (sd ? j->foraPlacar : j->casaPlacar);
          TxtLinha tv = txt_linha_cru(k == np ? TXT_G18M : TXT_G16B, v[0] ? v : "-", 244, 247, 251, 255);
          txt_desenhar(tv, colx + (colw - tv.w) * 0.5f, g.y + 10.0f + 26.0f * (float)(sd + 1));
        }
      }
      for (int sd = 0; sd < 2; sd++) {
        TxtLinha tn = txt_linha_cru(TXT_G16B, sd ? j->foraSigla : j->casaSigla, 244, 247, 251, 255);
        txt_desenhar(tn, g.x + 16.0f, g.y + 10.0f + 26.0f * (float)(sd + 1));
      }
      rx += gw + 14.0f;
    }
    if (j->ultimoLance[0] && rFim - rx > 160.0f) {
      GfxRect u = { rx, ry, rFim - rx, rh };
      char k[96], rel[32], *traco;
      snprintf(rel, sizeof rel, "%s", j->relogio);
      traco = strstr(rel, " - ");
      if (traco) *traco = 0;
      idioma_maiusc(k, sizeof k, i18n("Último lance"));
      if (rel[0] && vivo) { size_t n = strlen(k); snprintf(k + n, sizeof k - n, " \xc2\xb7 %s", rel); }
      gfx_cor(u, 16.0f / rh, 0.02f, 0.03f, 0.05f, 0.45f);
      { TxtLinha tk = txt_linha_cru(TXT_G14B, k, 169, 182, 198, 255); txt_desenhar(tk, u.x + 18.0f, u.y + 14.0f); }
      txt_bloco_corta_cru(TXT_G18M, j->ultimoLance, 244, 247, 251, u.x + 18.0f, u.y + 40.0f, u.w - 36.0f, 24.0f, 1.0f, 2);
    } }
}

static void arDesenharMinhaArena(Uint32 agora, float topoY) {
  float x0 = xConteudo(), wTot = xFim() - x0;
  int emp = arEmpilhado();
  int esc = ajustes_arena_esconder_placar();
  float heroW = emp ? wTot : (wTot * 0.63f);
  // MINHA ARENA COM DETALHE DA ESPN (mockup aprovado 22/12/2026): com parciais
  // ou ultimo lance, o destaque ganha uma fileira (quadro de parciais + ultimo
  // lance); a coluna "Placares ao vivo" ao lado cresce junto.
  const ArJogo *hj = (arHeroIdx >= 0 && arHeroIdx < arNJogos) ? &arJogos[arHeroIdx] : NULL;
  float heroExtra = (!emp && hj && hj->estado != AR_ST_AGENDADO && !esc && (hj->nPer > 0 || hj->ultimoLance[0])) ? 112.0f : 0.0f;
  float heroH = emp ? 380.0f : 468.0f + heroExtra;
  float vivoX = emp ? x0 : (x0 + heroW + 24.0f);
  float vivoW = emp ? wTot : (wTot - heroW - 24.0f);
  float vivoY = emp ? (topoY + heroH + 22.0f) : topoY;
  float rh = emp ? 82.0f : 78.0f;
  float vistaFim = NV_TELA_H - 16.0f;
  GfxRect clip = { x0 - 12.0f, topoY - 8.0f, wTot + 24.0f, NV_TELA_H - topoY + 16.0f };
  int vivoIdx[8], nVivo = arColetarAoVivo(vivoIdx, AR_VIVO_N);
  int proxIdx[8], nProx = arColetarProximos(proxIdx, AR_PROX_N);
  // DESTAQUES AGORA entre o destaque/placares e "Proximos dos seus times" (mockup).
  int destCols = emp ? 2 : AR_DEST_N, nDestV = arNDest < destCols ? arNDest : destCols;
  float destCw = (wTot - 20.0f * (float)(destCols - 1)) / (float)destCols, destCardH = destCw * 9.0f / 16.0f + 78.0f;
  float destY0 = emp ? (vivoY + 60.0f + (nVivo > 0 ? nVivo : 1) * rh + 26.0f) : (topoY + heroH + 28.0f);
  float destH = nDestV ? 52.0f + destCardH + 34.0f : 0.0f;
  float proxY0 = destY0 + destH;
  float ch = emp ? 146.0f : 244.0f;
  // Pilulas dos times seguidos (abrem o Team Hub): uma fileira propria que
  // rola de lado, entre o titulo e os cartoes, na TV e no celular.
  ArSeguido segs[AR_SEG_N];
  int ns = arena_seguidos(segs, AR_SEG_N);
  float segH = ns > 0 ? chipH() + 14.0f : 0.0f;
  float fimConteudo = proxY0 + 46.0f + segH + (nProx > 0 ? (emp ? nProx * (ch + 12.0f) : ch) : 30.0f) + 24.0f;
  int i;

  // A rolagem acompanha o foco (coordenadas sem rolagem).
  {
    float f0 = topoY, f1 = topoY + 1.0f;
    if (arZona == AR_ZONA_HERO) { f0 = topoY; f1 = topoY + heroH; }
    else if (arZona == AR_ZONA_VIVO && arFocoVivo < nVivo) { f0 = vivoY + 50.0f + arFocoVivo * rh; f1 = f0 + rh; }
    else if (arZona == AR_ZONA_SEGS && ns > 0) { f0 = proxY0 + 46.0f; f1 = f0 + chipH(); }
    else if (arZona == AR_ZONA_DEST && nDestV) { f0 = destY0 - 6.0f; f1 = destY0 + destH; }
    else if (arZona == AR_ZONA_PROX) {
      if (arFocoProx >= nProx) { f0 = proxY0 - 6.0f; f1 = proxY0 + 44.0f; }
      else if (emp) { f0 = proxY0 + 46.0f + segH + arFocoProx * (ch + 12.0f); f1 = f0 + ch; }
      else { f0 = proxY0 + 46.0f + segH; f1 = f0 + ch; }
    }
    arRolagem(&arRolarY, arLivreY, f0, f1, topoY, vistaFim, fimConteudo);
  }

  gfx_recorte(clip.x, clip.y, clip.w, clip.h);

  // 1. DESTAQUE AO VIVO (Hero broadcast com escudos reais e brilho das duas cores)
  {
    GfxRect hr = { x0, topoY - arRolarY, heroW, heroH };
    float cr1 = 0.24f, cg1 = 0.86f, cb1 = 0.59f, cr2 = 0.31f, cg2 = 0.52f, cb2 = 1.0f;
    if (arHeroIdx >= 0 && arHeroIdx < arNJogos) {
      arCorTime(arJogos[arHeroIdx].casaCor, arJogos[arHeroIdx].casa, &cr1, &cg1, &cb1);
      arCorTime(arJogos[arHeroIdx].foraCor, arJogos[arHeroIdx].fora, &cr2, &cg2, &cb2);
    }
    gfx_cor(hr, 28.0f / hr.h, 0.055f, 0.070f, 0.105f, 0.94f);
    if (!gfx_efeitos_minimos()) {
      gfx_luz_canto(hr, 28.0f / hr.h, hr.w * 0.16f, hr.h * 0.44f, hr.h * 0.95f, cr1, cg1, cb1, 0.30f);
      gfx_luz_canto(hr, 28.0f / hr.h, hr.w * 0.84f, hr.h * 0.44f, hr.h * 0.95f, cr2, cg2, cb2, 0.30f);
    }
    gfx_anel(hr, 28.0f / hr.h, arZona == AR_ZONA_HERO ? 2.5f : 1.5f, 1.0f, 1.0f, 1.0f, arZona == AR_ZONA_HERO ? 0.48f : 0.14f);
    if (arHeroIdx >= 0 && arHeroIdx < arNJogos) {
      const ArJogo *j = &arJogos[arHeroIdx];
      int agendado = j->estado == AR_ST_AGENDADO;
      char pCasa[20], pFora[20], meta[160], ordC[16] = "", ordF[16] = "";
      float cy = hr.y + (emp ? 172.0f : 216.0f), crestD = emp ? 82.0f : 124.0f;
      float bh = botaoH(), by = hr.y + hr.h - bh - 22.0f, bx = hr.x + 28.0f;
      ar_mascarar_placar(esc, j->casaPlacar, pCasa, sizeof pCasa);
      ar_mascarar_placar(esc, j->foraPlacar, pFora, sizeof pFora);

      // Linha superior: selo LIVE pulsante (ou hora) + liga + selo IPTV ou emissora
      {
        float tx = hr.x + 28.0f, ty = hr.y + 22.0f;
        char selo[48];
        int vivo = j->estado == AR_ST_VIVO;
        if (vivo)
          snprintf(selo, sizeof selo, "%s%s%s", i18n("AO VIVO"), j->relogio[0] ? " \xc2\xb7 " : "", j->relogio);
        // Encerrado mostra "Encerrado", nao a hora em que comecou (TCL 22/12/2026:
        // "Today 08:00" num jogo que ja tinha acabado).
        else if (j->estado == AR_ST_FIM)
          snprintf(selo, sizeof selo, "%s", i18n("Encerrado"));
        else
          arHoraCurta(j->inicio, selo, sizeof selo);
        {
          TxtLinha ts = txt_linha(TXT_G16B, selo, 255, 255, 255, 255);
          float dotPad = vivo ? 16.0f : 0.0f;
          GfxRect sr = { tx, ty, ts.w + 24.0f + dotPad, 34.0f };
          gfx_cor(sr, 0.5f, vivo ? 0.94f : 0.24f, vivo ? 0.23f : 0.86f, vivo ? 0.26f : 0.59f, vivo ? 0.95f : 0.22f);
          if (!vivo) gfx_anel(sr, 0.5f, 1.0f, 0.24f, 0.86f, 0.59f, 0.55f);
          if (vivo) {
            float pul = (!reduz() && !gfx_efeitos_minimos()) ? 0.55f + 0.45f * sinf((float)agora * 0.006f) : 1.0f;
            gfx_cor((GfxRect){ sr.x + 12.0f, sr.y + sr.h * 0.5f - 4.0f, 8.0f, 8.0f }, 0.5f, 1.0f, 1.0f, 1.0f, pul);
          }
          txt_desenhar(ts, sr.x + 12.0f + dotPad, sr.y + (sr.h - ts.h) * 0.5f);
          tx += sr.w + 14.0f;
        }
        // Fixado pela pessoa (OK em Placares ao vivo): o alfinete ao lado do selo.
        if (arHeroFixo[0] && !strcmp(arHeroFixo, j->id)) {
          gfx_icone((GfxRect){ tx, ty + 6.0f, 22.0f, 22.0f }, "aj_pin", 0.953f, 0.949f, 0.937f, 0.95f);
          tx += 34.0f;
        }
        snprintf(meta, sizeof meta, "%s%s%s", j->liga, j->rodada[0] ? " \xc2\xb7 " : "", j->rodada);
        {
          TxtLinha tm = txt_linha_corta_cru(TXT_G18M, meta, 221, 229, 238, 255, hr.x + hr.w - tx - 28.0f);
          txt_desenhar(tm, tx, ty + (34.0f - tm.h) * 0.5f);
          tx += tm.w + 14.0f;
        }
        if (arHeroCanal.valido && hr.x + hr.w - tx > 180.0f) {
          char ip[180];
          snprintf(ip, sizeof ip, "%s \xc2\xb7 %s", i18n("Na sua IPTV"), arHeroCanal.nome);
          {
            TxtLinha ti = txt_linha_corta(TXT_G16B, ip, 156, 240, 201, 255, hr.x + hr.w - tx - 44.0f);
            GfxRect ir = { hr.x + hr.w - ti.w - 50.0f, ty, ti.w + 22.0f, 34.0f };
            if (ir.x < tx) ir.x = tx;
            gfx_cor(ir, 0.5f, 0.24f, 0.86f, 0.59f, 0.18f);
            gfx_anel(ir, 0.5f, 1.0f, 0.24f, 0.86f, 0.59f, 0.42f);
            txt_desenhar(ti, ir.x + 11.0f, ir.y + (ir.h - ti.h) * 0.5f);
          }
        } else if (j->emissoras[0] && hr.x + hr.w - tx > 110.0f) {
          char em[64], *bar;
          snprintf(em, sizeof em, "%s", j->emissoras);
          bar = strchr(em, '|');
          if (bar) *bar = 0;
          {
            TxtLinha ti = txt_linha_corta_cru(TXT_G16B, em, 201, 212, 225, 255, hr.x + hr.w - tx - 44.0f);
            GfxRect ir = { hr.x + hr.w - ti.w - 50.0f, ty, ti.w + 22.0f, 34.0f };
            if (ir.x >= tx) {
              gfx_cor(ir, 0.5f, 1.0f, 1.0f, 1.0f, 0.08f);
              txt_desenhar(ti, ir.x + 11.0f, ir.y + (ir.h - ti.h) * 0.5f);
            }
          }
        }
      }

      // 3 colunas: Casa | Placar (ou hora/VS) + estadio | Fora. Com o detalhe
      // da ESPN, o layout exato do mockup da Minha Arena (arHeroDetalhe).
      if (heroExtra > 0.0f) arHeroDetalhe(hr, j, agora, cr1, cg1, cb1, cr2, cg2, cb2);
      else
      {
        float c1 = hr.x + hr.w * 0.21f, c2 = hr.x + hr.w * 0.50f, c3 = hr.x + hr.w * 0.79f;
        float nomeY = cy + crestD * 0.5f - 6.0f;
        arDesenharEscudo(c1, cy - 22.0f, crestD, j->casa, j->casaSigla, j->casaLogo, j->casaCor);
        arDesenharEscudo(c3, cy - 22.0f, crestD, j->fora, j->foraSigla, j->foraLogo, j->foraCor);
        {
          char nC[96], nF[96];
          ar_ord_pos(j->casaRank, ordC, sizeof ordC);
          ar_ord_pos(j->foraRank, ordF, sizeof ordF);
          snprintf(nC, sizeof nC, "%s%s%s", ordC, ordC[0] ? " " : "", j->casa);
          snprintf(nF, sizeof nF, "%s%s%s", ordF, ordF[0] ? " " : "", j->fora);
          TxtLinha tc = txt_linha_corta_cru(TXT_V2_28, nC, 248, 250, 252, 255, hr.w * 0.30f);
          TxtLinha tf = txt_linha_corta_cru(TXT_V2_28, nF, 248, 250, 252, 255, hr.w * 0.30f);
          txt_desenhar(tc, c1 - tc.w * 0.5f, nomeY);
          txt_desenhar(tf, c3 - tf.w * 0.5f, nomeY);
        }
        if (!emp) {
          // O cestinha/artilheiro de cada lado (scoreboard); sem ele, a forma.
          if (!esc && !agendado && (j->casaLider[0] || j->foraLider[0])) {
            TxtLinha la = txt_linha_corta_cru(TXT_G16B, j->casaLider, 169, 182, 198, 255, hr.w * 0.30f);
            TxtLinha lb = txt_linha_corta_cru(TXT_G16B, j->foraLider, 169, 182, 198, 255, hr.w * 0.30f);
            txt_desenhar(la, c1 - la.w * 0.5f, nomeY + 40.0f);
            txt_desenhar(lb, c3 - lb.w * 0.5f, nomeY + 40.0f);
          } else {
            arDesenharFormaDots(c1, nomeY + 38.0f, j->casaForma);
            arDesenharFormaDots(c3, nomeY + 38.0f, j->foraForma);
          }
        }
        // Placar central em pilula de vidro (pisca em dourado por 1.8 s quando ha gol).
        {
          char pl[48];
          int pisca = (!esc && !agendado && !reduz() && j->placarMudouEm && agora - j->placarMudouEm < 1800u);
          if (agendado) arHoraSo(j->inicio, pl, sizeof pl);
          {
            TxtLinha tp = { 0, 0, 0, 0, 0 };
            float tpw, tph = 0.0f;
            if (agendado) { tp = txt_linha(TXT_AJ_TIT28, pl, 255, 255, 255, 255); tpw = (float)tp.w; tph = (float)tp.h; }
            else tpw = arPlacarPecas(TXT_AJ_TIT28, pCasa, pFora, 0.0f, 0.0f, 1.0f, 0, &tph);
            GfxRect pr = { c2 - tpw * 0.5f - 24.0f, cy - tph * 0.5f - 26.0f, tpw + 48.0f, tph + 24.0f };
            if (pisca) {
              float a = 1.0f - (float)(agora - j->placarMudouEm) / 1800.0f;
              gfx_cor(pr, 18.0f / pr.h, 0.95f, 0.76f, 0.19f, 0.45f * a);
            } else {
              gfx_cor(pr, 18.0f / pr.h, 1.0f, 1.0f, 1.0f, 0.07f);
              gfx_anel(pr, 18.0f / pr.h, 1.0f, 1.0f, 1.0f, 1.0f, 0.14f);
            }
            if (agendado) txt_desenhar(tp, c2 - tp.w * 0.5f, pr.y + (pr.h - tp.h) * 0.5f);
            else arPlacarPecas(TXT_AJ_TIT28, pCasa, pFora, c2, pr.y + pr.h * 0.5f, 1.0f, 1, NULL);
            { float ey = pr.y + pr.h + 10.0f;
              // Chance de vitoria (situation.lastPlay.probability) numa barra nas duas cores.
              if (!esc && !agendado && j->temChance) {
                float bw = 220.0f, bx2 = c2 - bw * 0.5f, k = (float)j->chanceCasa / 100.0f;
                char pa[12], pb[12];
                gfx_cor((GfxRect){ bx2, ey + 4.0f, bw * k, 8.0f }, 0.5f, cr1, cg1, cb1, 1.0f);
                gfx_cor((GfxRect){ bx2 + bw * k, ey + 4.0f, bw * (1.0f - k), 8.0f }, 0.5f, cr2, cg2, cb2, 1.0f);
                snprintf(pa, sizeof pa, "%d%%", j->chanceCasa);
                snprintf(pb, sizeof pb, "%d%%", 100 - j->chanceCasa);
                { TxtLinha ta = txt_linha(TXT_G14B, pa, 201, 212, 225, 255), tb = txt_linha(TXT_G14B, pb, 201, 212, 225, 255);
                  txt_desenhar(ta, bx2, ey + 16.0f); txt_desenhar(tb, bx2 + bw - tb.w, ey + 16.0f); }
                ey += 40.0f;
              }
              if (!esc && !agendado && j->evento[0]) {
                TxtLinha te = txt_linha_corta_cru(TXT_G16B, j->evento, 201, 212, 225, 255, hr.w * 0.34f);
                txt_desenhar(te, c2 - te.w * 0.5f, ey);
              } else if (j->estadio[0]) {
                TxtLinha te = txt_linha_corta_cru(TXT_G16B, j->estadio, 169, 182, 198, 255, hr.w * 0.34f);
                txt_desenhar(te, c2 - te.w * 0.5f, ey);
              } }
          }
        }
      }

      // Divisor sutil + botoes de acao
      gfx_cor((GfxRect){ hr.x + 28.0f, by - 14.0f, hr.w - 56.0f, 1.0f }, 0.0f, 1.0f, 1.0f, 1.0f, 0.08f);
      {
        char b0[120], b1[64], b2[48];
        float w0, w1, w2;
        int ai = arAddonIdx(arHeroAddonId);
        if (arHeroCanal.valido) snprintf(b0, sizeof b0, "%s \xc2\xb7 %.24s", i18n("Assistir"), arHeroCanal.nome);
        else if (heroExtra > 0.0f) snprintf(b0, sizeof b0, "%s", i18n("Assistir · melhor link"));
        else snprintf(b0, sizeof b0, "%s", i18n("Assistir"));
        if (celular() && castui_pode_enviar()) snprintf(b1, sizeof b1, "%s", i18n("Enviar para a TV"));
        else if (ai >= 0 && lista[ai].nLinks > 0) snprintf(b1, sizeof b1, i18n("Todos os %d links"), lista[ai].nLinks);
        else snprintf(b1, sizeof b1, "%s", i18n("Ver links"));
        snprintf(b2, sizeof b2, "%s", i18n("Central do jogo"));

        w0 = botao_largura(b0, "play", 1);
        w1 = botao_largura(b1, NULL, 0);
        w2 = botao_largura(b2, NULL, 0);
        if (emp) { w0 = (hr.w - 68.0f) * 0.5f; w1 = w0; }
        botao_pilula((GfxRect){ bx, by, w0, bh }, b0, "play", arZona == AR_ZONA_HERO && arFocoHero == 0 ? 1.0f : 0.0f, 1, 0, 1.0f);
        alvo((GfxRect){ bx, by, w0, bh }, clip, arFcHero, arPtHeroBtn, 0, 0);
        bx += w0 + 12.0f;
        botao_pilula((GfxRect){ bx, by, w1, bh }, b1, NULL, arZona == AR_ZONA_HERO && arFocoHero == 1 ? 1.0f : 0.0f, 0, 0, 1.0f);
        alvo((GfxRect){ bx, by, w1, bh }, clip, arFcHero, arPtHeroBtn, 1, 0);
        arHeroNBot = 2;
        if (!emp && bx + w1 + 12.0f + w2 <= hr.x + hr.w - 20.0f) {
          bx += w1 + 12.0f;
          botao_pilula((GfxRect){ bx, by, w2, bh }, b2, NULL, arZona == AR_ZONA_HERO && arFocoHero == 2 ? 1.0f : 0.0f, 0, 0, 1.0f);
          alvo((GfxRect){ bx, by, w2, bh }, clip, arFcHero, arPtHeroBtn, 2, 0);
          arHeroNBot = 3;
          // "Destaques": a central da partida na aba dos clipes (so ligas da ESPN).
          { const ArLigaInfo *li = ar_liga_info(j->ligaIdx);
            const char *b3 = i18n("Destaques");
            float w3 = botao_largura(b3, NULL, 0);
            if (li && li->fonte == AR_FONTE_ESPN && bx + w2 + 12.0f + w3 <= hr.x + hr.w - 20.0f) {
              bx += w2 + 12.0f;
              botao_pilula((GfxRect){ bx, by, w3, bh }, b3, NULL, arZona == AR_ZONA_HERO && arFocoHero == 3 ? 1.0f : 0.0f, 0, 0, 1.0f);
              alvo((GfxRect){ bx, by, w3, bh }, clip, arFcHero, arPtHeroBtn, 3, 0);
              arHeroNBot = 4;
            } }
        }
      }
    } else {
      const char *msg = arena_carregando() ? i18n("Carregando placares da Arena…")
                                           : i18n("Nenhum jogo ao vivo agora. Abra Add-ons ou Agenda.");
      TxtLinha tm = txt_linha_corta(TXT_V2_24, msg, 201, 212, 225, 255, hr.w - 64.0f);
      txt_desenhar(tm, hr.x + 32.0f, hr.y + hr.h * 0.5f - tm.h * 0.5f);
      arHeroNBot = 0;
    }
  }

  // 2. PLACARES AO VIVO (ou PROXIMOS DE HOJE quando nao ha jogo ao vivo — nunca uma caixa vazia!)
  {
    int listaDir[8], nDir = nVivo, modoUpNext = 0, addVivo[8], nAddV = nVivo ? 0 : arAddonsAoVivo(addVivo, AR_VIVO_N);
    if (nVivo > 0) memcpy(listaDir, vivoIdx, (size_t)nVivo * sizeof(int));
    else if (nAddV) nDir = nAddV;
    else {
      // Sem jogo ao vivo agora: mostra os proximos jogos do dia com escudos e horarios.
      modoUpNext = 1;
      for (int p = 0; p < 3; p++)
        for (i = 0; i < arNJogos && nDir < AR_VIVO_N; i++)
          if (arJogos[i].estado == AR_ST_AGENDADO && arPrioJ[i] == p) listaDir[nDir++] = i;
    }
    float vh = emp ? (60.0f + (nDir > 0 ? nDir : 1) * rh) : heroH;
    GfxRect vr = { vivoX, vivoY - arRolarY, vivoW, vh };
    gfx_cor(vr, 24.0f / vr.h, 0.055f, 0.070f, 0.105f, 0.88f);
    gfx_anel(vr, 24.0f / vr.h, 1.5f, 1.0f, 1.0f, 1.0f, 0.12f);
    {
      const char *cabDir = modoUpNext ? i18n("PRÓXIMOS DE HOJE") : nAddV ? i18n("AO VIVO NOS ADD-ONS") : i18n("PLACARES AO VIVO");
      TxtLinha tt = txt_linha(TXT_G16B, cabDir, modoUpNext ? 156 : 255, modoUpNext ? 240 : 122, modoUpNext ? 201 : 123, 255);
      if (!modoUpNext)
        gfx_cor((GfxRect){ vr.x + 22.0f, vr.y + 23.0f, 8.0f, 8.0f }, 0.5f, 1.0f, 0.30f, 0.31f, 0.95f);
      txt_desenhar(tt, vr.x + (modoUpNext ? 22.0f : 38.0f), vr.y + 18.0f);
    }
    for (i = 0; i < nAddV; i++) {   // ao vivo nos addons: titulo, liga e minuto
      const JgJogo *a = &lista[addVivo[i]];
      GfxRect r = { vr.x + 14.0f, vr.y + 52.0f + i * rh, vr.w - 28.0f, rh - 6.0f };
      int foco = arZona == AR_ZONA_VIVO && arFocoVivo == i;
      if (!emp && r.y + r.h > vr.y + vr.h - 6.0f) break;
      gfx_cor(r, 14.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? 0.15f : (i % 2 == 0 ? 0.055f : 0.025f));
      if (foco) gfx_anel(r, 14.0f / r.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.58f);
      alvo(r, clip, arFcVivo, arAtAddVivo, i, a->id);
      { TxtLinha tk = txt_linha_corta(TXT_G16B, a->statusTxt[0] ? a->statusTxt : i18n("AO VIVO"), 255, 122, 123, 255, 150.0f);
        TxtLinha tt = txt_linha_corta_cru(TXT_G20M, a->titulo, 244, 247, 251, 255, r.w - tk.w - 46.0f);
        TxtLinha tl = txt_linha_corta_cru(TXT_G16B, a->liga, 169, 182, 198, 255, r.w - tk.w - 46.0f);
        txt_desenhar(tt, r.x + 16.0f, r.y + 8.0f);
        txt_desenhar(tl, r.x + 16.0f, r.y + r.h - tl.h - 8.0f);
        txt_desenhar(tk, r.x + r.w - tk.w - 14.0f, r.y + (r.h - tk.h) * 0.5f); }
    }
    for (i = 0; i < nDir && !nAddV; i++) {
      const ArJogo *g = &arJogos[listaDir[i]];
      GfxRect r = { vr.x + 14.0f, vr.y + 52.0f + i * rh, vr.w - 28.0f, rh - 6.0f };
      int foco = (!modoUpNext && arZona == AR_ZONA_VIVO && arFocoVivo == i);
      char pc[20], pf[20], hora[24];
      if (!emp && r.y + r.h > vr.y + vr.h - 6.0f) break;
      ar_mascarar_placar(esc, g->casaPlacar, pc, sizeof pc);
      ar_mascarar_placar(esc, g->foraPlacar, pf, sizeof pf);
      if (foco) {
        gfx_cor(r, 14.0f / r.h, 1.0f, 1.0f, 1.0f, 0.15f);
        gfx_anel(r, 14.0f / r.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.58f);
      } else {
        gfx_cor(r, 14.0f / r.h, 1.0f, 1.0f, 1.0f, i % 2 == 0 ? 0.055f : 0.025f);
      }
      alvo(r, clip, modoUpNext ? NULL : arFcVivo, modoUpNext ? arAtJogo : arFixarHero, i, listaDir[i]);
      arDesenharEscudo(r.x + 26.0f, r.y + 20.0f, 26.0f, g->casa, g->casaSigla, g->casaLogo, g->casaCor);
      arDesenharEscudo(r.x + 26.0f, r.y + r.h - 20.0f, 26.0f, g->fora, g->foraSigla, g->foraLogo, g->foraCor);
      if (modoUpNext) {
        arHoraCurta(g->inicio, hora, sizeof hora);
        {
          TxtLinha th = txt_linha(TXT_G16B, hora, 156, 240, 201, 255);
          TxtLinha ta = txt_linha_corta_cru(TXT_G20M, g->casa, 244, 247, 251, 255, r.w - th.w - 82.0f);
          TxtLinha tb = txt_linha_corta_cru(TXT_G20M, g->fora, 201, 212, 225, 255, r.w - th.w - 82.0f);
          txt_desenhar(ta, r.x + 48.0f, r.y + 8.0f);
          txt_desenhar(tb, r.x + 48.0f, r.y + r.h - tb.h - 8.0f);
          txt_desenhar(th, r.x + r.w - th.w - 14.0f, r.y + (r.h - th.h) * 0.5f);
        }
      } else {
        // O RELOGIO INTEIRO (dono, TCL 22/12/2026: "5:03 -..." perdia o quarto):
        // "5:03 - 3rd" vira duas linhas, tempo em cima e periodo embaixo; sem o
        // " - " ("End of 1st", "Halftime") fica numa linha de ate 150 px. Os
        // nomes encolhem pelo que o relogio ocupa de fato.
        char k1[32], k2[32];
        const char *rel = g->relogio[0] ? g->relogio : i18n("AO VIVO");
        const char *sep = strstr(rel, " - ");
        TxtLinha sa = txt_linha(TXT_G20M, pc, 244, 247, 251, 255);
        TxtLinha sb = txt_linha(TXT_G20M, pf, 201, 212, 225, 255);
        float wPl = (sa.w > sb.w ? sa.w : sb.w) + 14.0f, xk;
        TxtLinha tk, tk2 = { 0 };
        if (sep) {
          size_t n1 = (size_t)(sep - rel);
          if (n1 >= sizeof k1) n1 = sizeof k1 - 1;
          memcpy(k1, rel, n1); k1[n1] = 0;
          { size_t n2 = strlen(sep + 3);
            if (n2 >= sizeof k2) n2 = sizeof k2 - 1;
            memcpy(k2, sep + 3, n2); k2[n2] = 0; }
          tk = txt_linha_corta(TXT_G16B, k1, 255, 122, 123, 255, 110.0f);
          tk2 = txt_linha_corta(TXT_G16B, k2, 255, 122, 123, 255, 110.0f);
        } else tk = txt_linha_corta(TXT_G16B, rel, 255, 122, 123, 255, 150.0f);
        { float wk = tk.w > tk2.w ? tk.w : tk2.w;
          xk = r.x + r.w - wPl - 16.0f - wk;
          { TxtLinha ta = txt_linha_corta_cru(TXT_G20M, g->casa, 244, 247, 251, 255, xk - 14.0f - (r.x + 48.0f));
            TxtLinha tb = txt_linha_corta_cru(TXT_G20M, g->fora, 201, 212, 225, 255, xk - 14.0f - (r.x + 48.0f));
            txt_desenhar(ta, r.x + 48.0f, r.y + 8.0f);
            txt_desenhar(tb, r.x + 48.0f, r.y + r.h - tb.h - 8.0f); }
          if (sep) {
            float hT = tk.h + 2.0f + tk2.h, y0 = r.y + (r.h - hT) * 0.5f;
            txt_desenhar(tk, xk + wk - tk.w, y0);
            txt_desenhar(tk2, xk + wk - tk2.w, y0 + tk.h + 2.0f);
          } else txt_desenhar(tk, xk + wk - tk.w, r.y + (r.h - tk.h) * 0.5f); }
        txt_desenhar(sa, r.x + r.w - sa.w - 14.0f, r.y + 8.0f);
        txt_desenhar(sb, r.x + r.w - sb.w - 14.0f, r.y + r.h - sb.h - 8.0f);
      }
    }
    if (!nDir) {
      TxtLinha tv = txt_linha_corta(TXT_G18M, i18n("Sem placares ao vivo agora"), 169, 182, 198, 255, vr.w - 40.0f);
      txt_desenhar(tv, vr.x + 22.0f, vr.y + 62.0f);
    }
  }

  // 2b. DESTAQUES AGORA: os clipes da ESPN dos jogos de hoje (OK toca).
  if (nDestV) {
    float dy = destY0 - arRolarY;
    { TxtLinha th = txt_linha(TXT_G23B, i18n("Destaques agora"), 244, 247, 251, 255);
      TxtLinha ts = txt_linha_corta(TXT_G18M, i18n("Da ESPN · jogos de hoje"), 169, 182, 198, 255, wTot - th.w - 20.0f);
      txt_desenhar(th, x0, dy);
      txt_desenhar(ts, x0 + th.w + 16.0f, dy + th.h - ts.h - 2.0f); }
    for (i = 0; i < nDestV; i++) {
      const ArClipe *c = &arDest[i];
      GfxRect cr = { x0 + (destCw + 20.0f) * (float)i, dy + 52.0f, destCw, destCardH };
      float th = destCw * 9.0f / 16.0f;
      int foco = arZona == AR_ZONA_DEST && arFocoDest == i, buscando = arDestPedido[0] && !strcmp(arDestPedido, c->id);
      GLuint tex = c->thumb[0] ? tex_obter_larg(c->thumb, destCw) : 0;
      char tag[48];
      gfx_cor(cr, 20.0f / cr.h, 1, 1, 1, 0.04f);
      if (tex) gfx_rect((GfxRect){ cr.x, cr.y, cr.w, th }, tex, GFX_CARD, 0, 0, 0, 20.0f / th, 1, 1, 1, 1.0f);
      else gfx_cor((GfxRect){ cr.x, cr.y, cr.w, th }, 20.0f / th, 0.11f, 0.16f, 0.24f, 1.0f);
      arTagClipe(c, tag, sizeof tag);
      if (tag[0]) {
        TxtLinha tt = txt_linha_cru(TXT_G14B, tag, 244, 247, 251, 255);
        gfx_cor((GfxRect){ cr.x + 14.0f, cr.y + 14.0f, tt.w + 18.0f, 28.0f }, 0.3f, 0.02f, 0.03f, 0.05f, 0.75f);
        txt_desenhar(tt, cr.x + 23.0f, cr.y + 28.0f - tt.h * 0.5f);
      }
      gfx_cor((GfxRect){ cr.x + cr.w * 0.5f - 28.0f, cr.y + th * 0.5f - 28.0f, 56.0f, 56.0f }, 0.5f, 0.02f, 0.03f, 0.05f, buscando ? 0.85f : 0.6f);
      if (buscando) gfx_arco((GfxRect){ cr.x + cr.w * 0.5f - 18.0f, cr.y + th * 0.5f - 18.0f, 36.0f, 36.0f }, 3.0f, (float)(agora % 1000u) / 1000.0f, 0.3f, 1, 1, 1, 1.0f);
      else gfx_icone((GfxRect){ cr.x + cr.w * 0.5f - 12.0f, cr.y + th * 0.5f - 12.0f, 24.0f, 24.0f }, "aj_play", 1, 1, 1, 1);
      txt_bloco_corta_cru(TXT_G18M, c->titulo, 244, 247, 251, cr.x + 16.0f, cr.y + th + 12.0f, cr.w - 32.0f, 24.0f, 1.0f, 2);
      if (foco) gfx_anel(cr, 20.0f / cr.h, 2.5f, 1, 1, 1, 0.85f);
      alvo(cr, clip, arFcDest, arAtDest, i, 0);
    }
  }

  // 3. PROXIMOS DOS SEUS TIMES (pilulas dos times seguidos -> Team Hub + botao "+ Seguir times")
  {
    float py = proxY0 - arRolarY;
    {
      TxtLinha th = txt_linha_corta(TXT_G23B, i18n("Próximos dos seus times"), 244, 247, 251, 255, wTot * 0.42f);
      float px = x0 + th.w + 18.0f;
      int focoEd = (arZona == AR_ZONA_PROX && arFocoProx >= nProx);
      txt_desenhar(th, x0, py);
      {
        char ed[64];
        TxtLinha te;
        GfxRect er;
        snprintf(ed, sizeof ed, "+ %s", i18n("Seguir times"));
        te = txt_linha(TXT_G16B, ed, focoEd ? 18 : 156, focoEd ? 19 : 240, focoEd ? 22 : 201, 255);
        er = (GfxRect){ px + 4.0f, py - 4.0f, te.w + 26.0f, th.h + 8.0f };
        if (er.x + er.w > x0 + wTot) er.x = x0 + wTot - er.w;
        if (focoEd) {
          gfx_cor(er, 0.5f, 0.953f, 0.949f, 0.937f, 1.0f);
          gfx_anel_fora(er, 0.5f, 3.0f, 2.5f, 1.0f, 1.0f, 1.0f, 0.85f);
        } else {
          gfx_cor(er, 0.5f, 0.24f, 0.86f, 0.59f, 0.16f);
          gfx_anel(er, 0.5f, 1.2f, 0.24f, 0.86f, 0.59f, 0.48f);
        }
        txt_desenhar(te, er.x + 13.0f, er.y + (er.h - te.h) * 0.5f);
        alvo(er, clip, arFcProx, arAtProx, nProx, -1);
      }
    }
    py += 50.0f;
    // Pilulas de cada time seguido (D-pad: AR_ZONA_SEGS; dedo: toque abre o
    // Team Hub, arrastar de lado rola a fileira). So desenhadas inteiras dentro
    // da area da Minha Arena: a fileira tem recorte proprio.
    arFxH[AR_FX_SEGS] = 0.0f;
    if (ns > 0) {
      const char *rot[AR_SEG_N];
      int foco = arZona == AR_ZONA_SEGS ? arFocoSeg : -1;
      for (i = 0; i < ns; i++) rot[i] = segs[i].nome;
      if (py >= topoY - 2.0f && py + chipH() <= NV_TELA_H) {
        arPilulas(AR_FX_SEGS, x0, py, x0 + wTot, ns, rot, -1, foco, foco >= 0 ? foco : 0, -1, agora,
                  arFcSeg, arAtTimeHubSeg);
        gfx_recorte(clip.x, clip.y, clip.w, clip.h);   // arPilulas solta o recorte da Minha Arena
      }
      py += segH;
    }
    if (nProx > 0) {
      int cols = emp ? 1 : (nProx < AR_PROX_N ? nProx : AR_PROX_N);
      float gap = 18.0f, cw = (wTot - gap * (cols - 1)) / (float)cols;
      for (i = 0; i < nProx; i++) {
        const ArJogo *g = &arProxJ[proxIdx[i]];
        GfxRect r = emp ? (GfxRect){ x0, py + i * (ch + 12.0f), cw, ch }
                        : (GfxRect){ x0 + i * (cw + gap), py, cw, ch };
        int foco = (arZona == AR_ZONA_PROX && arFocoProx == i);
        int autoS = 0, lemb = arena_lembrete_ativo(g->id, &autoS);
        char qdo[40];
        float cr, cg, cb;
        if (r.y > NV_TELA_H || r.y + r.h < topoY) continue;
        arCorTime(g->casaCor, g->casa, &cr, &cg, &cb);
        arHoraCurta(g->inicio, qdo, sizeof qdo);
        gfx_cor(r, 20.0f / r.h, 0.060f, 0.075f, 0.110f, foco ? 0.96f : 0.86f);
        if (!gfx_efeitos_minimos())
          gfx_luz_canto(r, 20.0f / r.h, r.w * 0.12f, r.h * 0.10f, r.h * 0.85f, cr, cg, cb, foco ? 0.26f : 0.14f);
        gfx_anel(r, 20.0f / r.h, foco ? 2.5f : 1.5f, 1.0f, 1.0f, 1.0f, foco ? 0.78f : 0.12f);
        if (emp) {
          // CELULAR: o cartao abre o jogo; o sino e um botao proprio de 44 px.
          GfxRect sino = { r.x + r.w - 58.0f, r.y + (r.h - 44.0f) * 0.5f, 44.0f, 44.0f };
          alvo(r, clip, arFcProx, arAtProxAbrir, i, proxIdx[i]);
          if (lemb) gfx_cor(sino, 0.5f, 0.24f, 0.86f, 0.59f, 1.0f);
          else { gfx_cor(sino, 0.5f, 1, 1, 1, 0.10f); gfx_anel(sino, 0.5f, 1.0f, 1, 1, 1, 0.2f); }
          gfx_icone((GfxRect){ sino.x + 12.0f, sino.y + 12.0f, 20.0f, 20.0f }, "aj_bell",
                    lemb ? 0.02f : 0.96f, lemb ? 0.14f : 0.96f, lemb ? 0.10f : 0.96f, 1.0f);
          alvo(sino, clip, arFcProx, arAtProxSino, i, proxIdx[i]);
        } else alvo(r, clip, arFcProx, arAtProx, i, proxIdx[i]);
        {
          TxtLinha tq = txt_linha(TXT_G16B, qdo, 156, 240, 201, 255);
          TxtLinha tl = txt_linha_corta_cru(TXT_G16B, g->liga, 169, 182, 198, 255, r.w - tq.w - 70.0f);
          txt_desenhar(tl, r.x + 18.0f, r.y + 18.0f);
          gfx_cor((GfxRect){ r.x + r.w - tq.w - 34.0f, r.y + 12.0f, tq.w + 20.0f, 30.0f }, 0.5f, 0.24f, 0.86f, 0.59f, 0.16f);
          txt_desenhar(tq, r.x + r.w - tq.w - 24.0f, r.y + 12.0f + (30.0f - tq.h) * 0.5f);
        }
        if (emp) {   // cartao baixo do celular: escudos + dois times numa linha
          char tit[180];
          TxtLinha tt;
          arDesenharEscudo(r.x + 30.0f, r.y + 66.0f, 26.0f, g->casa, g->casaSigla, g->casaLogo, g->casaCor);
          snprintf(tit, sizeof tit, "%s  \xe2\x80\x93  %s", g->casa, g->fora);
          tt = txt_linha_corta_cru(TXT_G21B, tit, 244, 247, 251, 255, r.w - 64.0f);
          txt_desenhar(tt, r.x + 50.0f, r.y + 52.0f);
        } else {
          arDesenharEscudo(r.x + 38.0f, r.y + 84.0f, 38.0f, g->casa, g->casaSigla, g->casaLogo, g->casaCor);
          arDesenharEscudo(r.x + 38.0f, r.y + 134.0f, 38.0f, g->fora, g->foraSigla, g->foraLogo, g->foraCor);
          TxtLinha ta = txt_linha_corta_cru(TXT_G23B, g->casa, 244, 247, 251, 255, r.w - 86.0f);
          TxtLinha tb = txt_linha_corta_cru(TXT_G23B, g->fora, 201, 212, 225, 255, r.w - 86.0f);
          txt_desenhar(ta, r.x + 68.0f, r.y + 84.0f - ta.h * 0.5f);
          txt_desenhar(tb, r.x + 68.0f, r.y + 134.0f - tb.h * 0.5f);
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

static void arCorEsporte(int esp, float *r, float *g, float *b) {
  switch (esp) {
    case JG_ESP_FUTEBOL:   *r = 0.24f; *g = 0.86f; *b = 0.59f; break;
    case JG_ESP_BASQUETE:  *r = 0.98f; *g = 0.45f; *b = 0.09f; break;
    case JG_ESP_AMERICANO: *r = 0.23f; *g = 0.51f; *b = 0.96f; break;
    case JG_ESP_HOQUEI:    *r = 0.13f; *g = 0.83f; *b = 0.93f; break;
    case JG_ESP_BEISEBOL:  *r = 0.94f; *g = 0.27f; *b = 0.27f; break;
    case JG_ESP_TENIS:     *r = 0.64f; *g = 0.90f; *b = 0.21f; break;
    case JG_ESP_LUTA:      *r = 0.96f; *g = 0.25f; *b = 0.37f; break;
    case JG_ESP_MOTOR:     *r = 0.96f; *g = 0.62f; *b = 0.04f; break;
    default:               *r = 0.45f; *g = 0.62f; *b = 0.92f; break;
  }
}

static void arDesenharListaJogos(float topoY, Uint32 agora) {
  float x0 = xConteudo(), wTot = xFim() - x0, y = topoY;
  int esc = ajustes_arena_esconder_placar();
  GfxRect clip;
  int itens[AR_MAX_JOGOS], nIt, i;

  if (arAba == AR_ABA_AGENDA) {
    static const char *const DIAS[3] = { "Hoje", "Amanhã", "+2 dias" };
    float cx = x0, h = chipH();
    GfxRect cclip = { x0 - 12.0f, y - 8.0f, wTot + 24.0f, h + 16.0f };
    for (i = 0; i < 3; i++) {
      float bw = botao_largura(i18n(DIAS[i]), NULL, arDia == i);
      botao_pilula((GfxRect){ cx, y, bw, h }, i18n(DIAS[i]), NULL, 0.0f, arDia == i, 0, 1.0f);
      alvo((GfxRect){ cx, y, bw, h }, cclip, NULL, arAtDia, i, 0);
      cx += bw + 10.0f;
    }
    y += h + 14.0f;
  }

  // Chips de liga (Todas as ligas N + cada liga com jogo)
  {
    int lids[32], cnts[32], nC = arMontarChipsLigas(lids, cnts, 31);
    int temTodasBtn = !ajustes_arena_todas_ligas();
    int totC = nC + (temTodasBtn ? 1 : 0);
    char bufs[32][64];
    const char *rot[32];
    int ativo = 0, foco = (arZona == AR_ZONA_CHIPS) ? arFocoChip : -1;
    for (i = 0; i < nC; i++) {
      if (lids[i] == -1) snprintf(bufs[i], sizeof bufs[i], "%s %d", i18n("Todas as ligas"), cnts[i]);
      else snprintf(bufs[i], sizeof bufs[i], "%s %d", ar_liga_info(lids[i])->nome, cnts[i]);
      rot[i] = bufs[i];
      if (lids[i] == arFiltroLiga) ativo = i;
    }
    if (temTodasBtn && nC < 32) {
      snprintf(bufs[nC], sizeof bufs[nC], "+ %s", i18n("Todas as ligas"));
      rot[nC] = bufs[nC];
    }
    arPilulas(AR_FX_CHIPS, x0, y, xFim(), totC, rot, ativo, foco, foco >= 0 ? foco : ativo, -1, agora, arFcChip, NULL);
    {
      float xs = x0 - arRolarX[AR_FX_CHIPS], h = chipH();
      GfxRect cclip = { x0 - 6.0f, y - 8.0f, wTot + 12.0f, h + 16.0f };
      for (i = 0; i < totC; i++) {
        float bw = botao_largura(rot[i], NULL, i == ativo);
        alvo((GfxRect){ xs, y, bw, h }, cclip, arFcChip, arAtChip, i, (temTodasBtn && i == nC) ? -2 : lids[i]);
        xs += bw + 10.0f;
      }
    }
    y += chipH() + 16.0f;
  }

  nIt = arListaItens(itens, AR_MAX_JOGOS);
  clip = (GfxRect){ x0 - 12.0f, y - 8.0f, wTot + 24.0f, NV_TELA_H - y + 16.0f };
  {
    int cols = arEmpilhado() ? 1 : 2;
    float gap = 18.0f, cw = (wTot - gap * (cols - 1)) / (float)cols;
    float ch = arEmpilhado() ? 156.0f : 178.0f, passo = ch + gap, vistaFim = NV_TELA_H - 16.0f;
    int nT = arAba == AR_ABA_VIVO ? esLadrilhosN(itens, nIt) : 0, linhasTot = (nIt - nT + cols - 1) / cols;
    float yT = y;   // o Estadio: os jogos mais disputados em cartoes grandes, a lista de sempre embaixo
    if (nT) y += esLadrilhosH(nT, wTot, nIt > nT);
    if (arFocoLista >= nIt) arFocoLista = nIt > 0 ? nIt - 1 : 0;
    if (arZona == AR_ZONA_LISTA && nIt > 0) {
      int rF = (arFocoLista - nT) / cols;
      GfxRect rt = { 0 };
      if (arFocoLista < nT) rt = esLadrilhoRet(arFocoLista, nT, x0, yT, wTot);
      arRolagem(&arRolarY, arLivreY, arFocoLista < nT ? (arFocoLista ? rt.y : yT) : y + rF * passo, arFocoLista < nT ? rt.y + rt.h + 8.0f : y + rF * passo + ch, yT, vistaFim, y + linhasTot * passo + 16.0f);
    } else {
      arRolagem(&arRolarY, 1, 0.0f, 0.0f, yT, vistaFim, y + linhasTot * passo + 16.0f);
    }
    gfx_recorte(clip.x, yT, clip.w, NV_TELA_H - yT);
    if (nT) esLadrilhos(itens, nT, x0, yT, wTot, nIt > nT, clip, agora);
    for (i = nT; i < nIt; i++) {
      const ArJogo *g = &arJogos[itens[i]];
      int col = (i - nT) % cols, lin = (i - nT) / cols;
      GfxRect r = { x0 + col * (cw + gap), y + lin * passo - arRolarY, cw, ch };
      int foco = (arZona == AR_ZONA_LISTA && arFocoLista == i);
      if (nT && i < AR_MAX_JOGOS) esLR[i] = r;
      int vivo = (g->estado == AR_ST_VIVO), fim = (g->estado == AR_ST_FIM);
      char qdo[40], pc[20] = "", pf[20] = "", em[64] = "";
      float cr1, cg1, cb1, cr2, cg2, cb2;
      if (r.y + r.h < yT || r.y > NV_TELA_H) continue;
      arCorTime(g->casaCor, g->casa, &cr1, &cg1, &cb1);
      arCorTime(g->foraCor, g->fora, &cr2, &cg2, &cb2);
      gfx_cor(r, 20.0f / r.h, 0.058f, 0.072f, 0.108f, foco ? 0.96f : 0.88f);
      if (!gfx_efeitos_minimos()) {
        gfx_luz_canto(r, 20.0f / r.h, r.w * 0.12f, r.h * 0.45f, r.h * 0.95f, cr1, cg1, cb1, foco ? 0.26f : 0.14f);
        gfx_luz_canto(r, 20.0f / r.h, r.w * 0.88f, r.h * 0.45f, r.h * 0.95f, cr2, cg2, cb2, foco ? 0.22f : 0.11f);
      }
      gfx_anel(r, 20.0f / r.h, foco ? 2.5f : 1.2f, 1.0f, 1.0f, 1.0f, foco ? 0.82f : 0.12f);
      alvo(r, clip, arFcLista, arAtJogo, i, itens[i]);
      if (vivo || fim) {
        ar_mascarar_placar(esc, g->casaPlacar, pc, sizeof pc);
        ar_mascarar_placar(esc, g->foraPlacar, pf, sizeof pf);
        snprintf(qdo, sizeof qdo, "%s", g->relogio[0] ? arRelogioFim(g->relogio) : i18n(vivo ? "AO VIVO" : "Fim de jogo"));
      } else {
        arAgendadoTexto(g, 1, qdo, sizeof qdo);
      }
      if (g->emissoras[0]) {
        char *bar;
        snprintf(em, sizeof em, "%s", g->emissoras);
        bar = strchr(em, '|'); if (bar) *bar = 0;
      }
      // Topo do cartao: liga a esquerda, pilula de status/hora a direita.
      {
        TxtLinha tq = txt_linha(TXT_G16B, qdo, vivo ? 255 : 156, vivo ? 255 : 240, vivo ? 255 : 201, 255);
        GfxRect sr = { r.x + r.w - tq.w - 36.0f, r.y + 14.0f, tq.w + 22.0f, 28.0f };
        TxtLinha tl = txt_linha_corta_cru(TXT_G16B, g->liga, 169, 182, 198, 255, sr.x - r.x - 28.0f);
        txt_desenhar(tl, r.x + 20.0f, r.y + 18.0f);
        gfx_cor(sr, 0.5f, vivo ? 0.94f : 0.24f, vivo ? 0.23f : 0.86f, vivo ? 0.26f : 0.59f, vivo ? 0.92f : 0.16f);
        txt_desenhar(tq, sr.x + 11.0f, sr.y + (sr.h - tq.h) * 0.5f);
      }
      // Corrida (F1/IndyCar/NASCAR): top 3 pilotos com barra de cor (mascarado com Esconder placar) + botao Fim de semana
      if (g->tipoEvento == AR_EV_CORRIDA && g->nPilotos > 0) {
        int p;
        for (p = 0; p < g->nPilotos && p < 3; p++) {
          float py = r.y + 52.0f + p * 28.0f;
          float pr, pg, pb;
          char posS[6];
          const char *pilTxt = esc ? "\xe2\x80\xa2" : g->piloto[p];
          const char *gapTxt = esc ? "\xe2\x80\xa2" : g->pilotoGap[p];
          arCorTime(g->pilotoCor[p], g->piloto[p], &pr, &pg, &pb);
          snprintf(posS, sizeof posS, "%d", p + 1);
          gfx_cor((GfxRect){ r.x + 42.0f, py + 4.0f, 4.0f, 18.0f }, 0.5f, pr, pg, pb, 0.95f);
          {
            TxtLinha tp = txt_linha(TXT_G16B, posS, 169, 182, 198, 255);
            TxtLinha tn = txt_linha_corta_cru(TXT_G18M, pilTxt, 248, 250, 252, 255, r.w - 190.0f);
            TxtLinha tg = txt_linha(TXT_G16B, gapTxt, 169, 182, 198, 255);
            txt_desenhar(tp, r.x + 20.0f, py + 3.0f);
            txt_desenhar(tn, r.x + 56.0f, py + 1.0f);
            txt_desenhar(tg, r.x + r.w - tg.w - 22.0f, py + 3.0f);
          }
        }
        {
          TxtLinha trw = txt_linha(TXT_PG_FIM, i18n("Fim de semana"), 240, 244, 248, 255);
          GfxRect brw = { r.x + 20.0f, r.y + r.h - 36.0f, trw.w + 24.0f, 28.0f };
          gfx_cor(brw, 0.5f, 1.0f, 1.0f, 1.0f, 0.14f);
          gfx_anel(brw, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f, 0.24f);
          txt_desenhar(trw, brw.x + 12.0f, brw.y + (brw.h - trw.h) * 0.5f);
          alvo(brw, clip, arFcLista, arAtJogo, i, itens[i]);
        }
      } else {
        // Dois times em linhas proprias com escudos reais de 36 px e placar alinhado a direita.
        float y1 = r.y + 72.0f, y2 = r.y + 118.0f, maxNW = r.w - (pc[0] || pf[0] ? 150.0f : 92.0f);
        arDesenharEscudo(r.x + 38.0f, y1, 36.0f, g->casa, g->casaSigla, g->casaLogo, g->casaCor);
        arDesenharEscudo(r.x + 38.0f, y2, 36.0f, g->fora, g->foraSigla, g->foraLogo, g->foraCor);
        {
          TxtLinha ta = txt_linha_corta_cru(TXT_G21B, g->casa, 248, 250, 252, 255, maxNW);
          TxtLinha tb = txt_linha_corta_cru(TXT_G21B, g->fora, 212, 222, 234, 255, maxNW);
          txt_desenhar(ta, r.x + 66.0f, y1 - ta.h * 0.5f);
          txt_desenhar(tb, r.x + 66.0f, y2 - tb.h * 0.5f);
        }
        if (pc[0] || pf[0]) {
          TxtLinha sa = txt_linha(TXT_G23B, pc[0] ? pc : "-", 255, 255, 255, 255);
          TxtLinha sb = txt_linha(TXT_G23B, pf[0] ? pf : "-", 212, 222, 234, 255);
          txt_desenhar(sa, r.x + r.w - sa.w - 22.0f, y1 - sa.h * 0.5f);
          txt_desenhar(sb, r.x + r.w - sb.w - 22.0f, y2 - sb.h * 0.5f);
        }
      }
      // Rodape: botoes PH ao vivo (YouTube / Facebook) ou emissora + estado de lembrete.
      if (g->tipoEvento != AR_EV_CORRIDA) {
        const ArLigaInfo *li = ar_liga_info(g->ligaIdx);
        int lemb = arena_lembrete_ativo(g->id, NULL);
        if (li && li->ehPh && vivo) {
          float bx = r.x + 20.0f, by = r.y + r.h - 34.0f;
          int pIdx = 0;
          if (em[0]) {
            char wt[48];
            int fP = (foco && arFocoLivePhPill == pIdx);
            snprintf(wt, sizeof wt, "%s \xc2\xb7 %.14s", i18n("Assistir"), em);
            {
              TxtLinha tw = txt_linha(TXT_PG_FIM, wt, 10, 18, 16, 255);
              GfxRect bw = { bx, by, tw.w + 18.0f, 26.0f };
              gfx_cor(bw, 0.5f, 0.24f, 0.86f, 0.59f, fP ? 1.0f : 0.92f);
              if (fP) gfx_anel_fora(bw, 0.5f, 2.5f, 2.0f, 1.0f, 1.0f, 1.0f, 0.92f);
              txt_desenhar(tw, bw.x + 9.0f, bw.y + (bw.h - tw.h) * 0.5f);
              alvo(bw, clip, arFcLivePhPill, arAtLivePhPill, (i << 4) | (pIdx << 2) | 0, itens[i]);
              bx += bw.w + 8.0f;
            }
            pIdx++;
          }
          {
            int fP = (foco && arFocoLivePhPill == pIdx);
            TxtLinha ty = txt_linha(TXT_PG_FIM, i18n("YouTube ao vivo"), 248, 250, 252, 255);
            GfxRect byr = { bx, by, ty.w + 18.0f, 26.0f };
            if (byr.x + byr.w < r.x + r.w - 16.0f) {
              gfx_cor(byr, 0.5f, 0.34f, 0.12f, 0.14f, fP ? 1.0f : 0.92f);
              if (fP) gfx_anel_fora(byr, 0.5f, 2.5f, 2.0f, 1.0f, 1.0f, 1.0f, 0.92f);
              txt_desenhar(ty, byr.x + 9.0f, byr.y + (byr.h - ty.h) * 0.5f);
              alvo(byr, clip, arFcLivePhPill, arAtLivePhPill, (i << 4) | (pIdx << 2) | 1, itens[i]);
              bx += byr.w + 8.0f;
            }
            pIdx++;
          }
          if (arLigaTemFb(li->liga, NULL, 0)) {
            int fP = (foco && arFocoLivePhPill == pIdx);
            TxtLinha tf = txt_linha(TXT_PG_FIM, "Facebook", 248, 250, 252, 255);
            GfxRect bfr = { bx, by, tf.w + 18.0f, 26.0f };
            if (bfr.x + bfr.w < r.x + r.w - 16.0f) {
              gfx_cor(bfr, 0.5f, 0.14f, 0.22f, 0.38f, fP ? 1.0f : 0.92f);
              if (fP) gfx_anel_fora(bfr, 0.5f, 2.5f, 2.0f, 1.0f, 1.0f, 1.0f, 0.92f);
              txt_desenhar(tf, bfr.x + 9.0f, bfr.y + (bfr.h - tf.h) * 0.5f);
              alvo(bfr, clip, arFcLivePhPill, arAtLivePhPill, (i << 4) | (pIdx << 2) | 2, itens[i]);
            }
          }
        } else {
          if (em[0]) {
            TxtLinha te = txt_linha_corta_cru(TXT_PG_FIM, em, 150, 165, 184, 255, r.w * 0.55f);
            txt_desenhar(te, r.x + 20.0f, r.y + r.h - te.h - 10.0f);
          }
          if (lemb) {
            TxtLinha tl = txt_linha(TXT_PG_FIM, i18n("Lembrete ligado"), 156, 240, 201, 255);
            txt_desenhar(tl, r.x + r.w - tl.w - 20.0f, r.y + r.h - tl.h - 10.0f);
          }
        }
      }
    }
    if (!nIt) {
      if (arAba == AR_ABA_VIVO && !arena_carregando()) {
        // Os dois botoes sao paradas de foco (arFocoVazio); sem lugar lado a
        // lado (celular, tela estreita) um fica embaixo do outro.
        float bh = botaoH(), maxW = wTot - 64.0f;
        float w1 = botao_largura(i18n("Ver Agenda de hoje"), NULL, 0);
        float w2 = botao_largura(i18n("Ver Ao vivo nos Add-ons"), NULL, 1);
        int pilha = w2 + 14.0f + w1 > maxW;
        GfxRect er = { x0, y + 10.0f, wTot, pilha ? 220.0f + bh + 12.0f : 220.0f };
        float bx = er.x + 32.0f, by = er.y + er.h - bh - 28.0f;
        GfxRect r2, r1;
        int focoL = arZona == AR_ZONA_LISTA;
        if (w1 > maxW) w1 = maxW;
        if (w2 > maxW) w2 = maxW;
        if (pilha) {
          r2 = (GfxRect){ bx, by - bh - 12.0f, w2, bh };
          r1 = (GfxRect){ bx, by, w1, bh };
        } else {
          r2 = (GfxRect){ bx, by, w2, bh };
          r1 = (GfxRect){ bx + w2 + 14.0f, by, w1, bh };
        }
        gfx_cor(er, 24.0f / er.h, 0.058f, 0.072f, 0.108f, 0.90f);
        gfx_anel(er, 24.0f / er.h, 1.5f, 1.0f, 1.0f, 1.0f, 0.12f);
        {
          char vazioTit[128];
          const ArLigaInfo *fli = arFiltroLiga >= 0 ? ar_liga_info(arFiltroLiga) : NULL;
          if (fli) snprintf(vazioTit, sizeof vazioTit, i18n("Nenhum jogo ao vivo em %s agora."), fli->nome);
          else snprintf(vazioTit, sizeof vazioTit, "%s", i18n("Nenhum jogo ao vivo na ESPN agora."));
          TxtLinha t1 = txt_linha_corta(TXT_G23B, vazioTit, 244, 247, 251, 255, er.w - 64.0f);
          txt_desenhar(t1, er.x + 32.0f, er.y + 34.0f);
        }
        botao_pilula(r2, i18n("Ver Ao vivo nos Add-ons"), NULL, focoL && arFocoVazio == 0 ? 1.0f : 0.0f, 1, 0, 1.0f);
        alvo(r2, clip, arFcVazio, arAtAba, AR_ABA_ADDONS, 0);
        botao_pilula(r1, i18n("Ver Agenda de hoje"), NULL, focoL && arFocoVazio == 1 ? 1.0f : 0.0f, 0, 0, 1.0f);
        alvo(r1, clip, arFcVazio, arAtAba, AR_ABA_AGENDA, 0);
      } else {
        TxtLinha tv = txt_linha_corta(TXT_V2_24, i18n(arena_carregando() ? "Carregando placares da Arena…" : "Nenhum jogo nesta aba agora."),
                                      169, 182, 198, 255, wTot - 40.0f);
        txt_desenhar(tv, x0 + 10.0f, y + 24.0f);
      }
    }
  }
  gfx_sem_recorte();
}

static void arDesenharLigas(float topoY) {
  float x0 = xConteudo(), wTot = xFim() - x0;
  int cols = arEmpilhado() ? 2 : 3, i, nL = ar_ligas_n();
  float gap = 18.0f, cw = (wTot - gap * (cols - 1)) / (float)cols, ch = 128.0f, passo = ch + gap;
  int linhasTot = (nL + cols - 1) / cols;
  GfxRect clip = { x0 - 12.0f, topoY - 8.0f, wTot + 24.0f, NV_TELA_H - topoY + 16.0f };
  if (arFocoLista >= nL) arFocoLista = nL - 1;
  if (arZona == AR_ZONA_LISTA) {
    int rF = arFocoLista / cols;
    arRolagem(&arRolarY, arLivreY, topoY + rF * passo, topoY + rF * passo + ch, topoY, NV_TELA_H - 16.0f, topoY + linhasTot * passo + 16.0f);
  } else {
    arRolagem(&arRolarY, 1, 0.0f, 0.0f, topoY, NV_TELA_H - 16.0f, topoY + linhasTot * passo + 16.0f);
  }
  gfx_recorte(clip.x, clip.y, clip.w, clip.h);
  for (i = 0; i < nL; i++) {
    const ArLigaInfo *li = ar_liga_info(i);
    int col = i % cols, lin = i / cols, cnt = 0, k;
    GfxRect r = { x0 + col * (cw + gap), topoY + lin * passo - arRolarY, cw, ch };
    int fav = arena_liga_favorita(i), foco = (arZona == AR_ZONA_LISTA && arFocoLista == i);
    float sr, sg, sb;
    if (r.y + r.h < topoY || r.y > NV_TELA_H) continue;
    for (k = 0; k < arNJogos; k++) if (arJogos[k].ligaIdx == i) cnt++;
    arCorEsporte(li->esp, &sr, &sg, &sb);
    gfx_cor(r, 20.0f / r.h, 0.058f, 0.072f, 0.108f, foco ? 0.96f : 0.86f);
    if (!gfx_efeitos_minimos())
      gfx_luz_canto(r, 20.0f / r.h, r.w * 0.12f, r.h * 0.18f, r.h * 1.05f, sr, sg, sb, foco ? 0.34f : (fav ? 0.22f : 0.10f));
    gfx_anel(r, 20.0f / r.h, foco ? 2.5f : 1.2f, foco ? 1.0f : sr, foco ? 1.0f : sg, foco ? 1.0f : sb, foco ? 0.85f : (fav ? 0.42f : 0.14f));
    alvo(r, clip, arFcLista, arAtAbrirLiga, i, 0);
    {
      const char *espNome = li->esp > 0 && li->esp < JG_ESP_N ? i18n(ESP_NOME[li->esp]) : li->esporte;
      TxtLinha te = txt_linha_corta(TXT_PG_FIM, espNome, (int)(sr * 255), (int)(sg * 255), (int)(sb * 255), 255, r.w - 130.0f);
      TxtLinha tf = txt_linha(TXT_G16B, i18n(fav ? "Favorita" : "Seguir"), fav ? 156 : 180, fav ? 240 : 192, fav ? 201 : 208, 255);
      TxtLinha tn = txt_linha_corta_cru(TXT_G23B, li->nome, 248, 250, 252, 255, r.w - 36.0f);
      GfxRect pr = { r.x + r.w - tf.w - 36.0f, r.y + 14.0f, tf.w + 22.0f, 30.0f };
      txt_desenhar(te, r.x + 20.0f, r.y + 18.0f);
      gfx_cor(pr, 0.5f, fav ? 0.24f : 1.0f, fav ? 0.86f : 1.0f, fav ? 0.59f : 1.0f, fav ? 0.20f : 0.08f);
      if (fav) gfx_anel(pr, 0.5f, 1.0f, 0.24f, 0.86f, 0.59f, 0.48f);
      txt_desenhar(tf, pr.x + 11.0f, pr.y + (pr.h - tf.h) * 0.5f);
      txt_desenhar(tn, r.x + 20.0f, r.y + 52.0f);
      if (cnt > 0) {
        char sc[40];
        snprintf(sc, sizeof sc, "%d %s", cnt, i18n("Hoje"));
        TxtLinha tc = txt_linha(TXT_PG_FIM, sc, 169, 182, 198, 255);
        txt_desenhar(tc, r.x + 20.0f, r.y + r.h - tc.h - 14.0f);
      }
    }
  }
  gfx_sem_recorte();
}

// CLASSIFICACAO POR ESPORTE (dono, TCL item 4): com aproveitamento (NBA,
// NFL, MLB) as colunas sao V | D | % | JA; no futebol J | V-E-D | SG | PTS.
static int arClassifComPct(const ArClassif *cl, int nc) {
  for (int i = 0; i < nc; i++) if (cl[i].pct[0]) return 1;
  return 0;
}
// SIGLA CURTA NAO E CHAVE. text.c traduz toda linha desenhada: com "J", "D" e
// "V" na tabela, a inicial de um nome, a tecla J do teclado e o "D" de uma letra
// de musica saiam como a coluna ("GP", "L", "W"). A chave diz o que a coluna e;
// em portugues, que nao tem tabela, vale a sigla `pt`.
static const char *arColuna(const char *pt, const char *chave) {
  const char *t = i18n(chave);
  return strcmp(t, chave) ? t : pt;
}
static void arClassifCab(int pct, const char **h) {
  h[0] = pct ? arColuna("V", "Coluna: vitórias") : arColuna("J", "Coluna: jogos");
  h[1] = pct ? arColuna("D", "Coluna: derrotas") : i18n("V-E-D");
  h[2] = pct ? arColuna("%V", "Coluna: aproveitamento") : arColuna("SG", "Coluna: saldo de gols");
  h[3] = pct ? arColuna("JA", "Coluna: jogos atrás") : i18n("PTS");
}
static void arClassifVals(const ArClassif *c, int pct, char v[4][24]) {
  if (pct) {
    snprintf(v[0], 24, "%d", c->v); snprintf(v[1], 24, "%d", c->d);
    snprintf(v[2], 24, "%s", c->pct[0] ? c->pct : "-"); snprintf(v[3], 24, "%s", c->gb[0] ? c->gb : "-");
  } else {
    snprintf(v[0], 24, "%d", c->jogos); snprintf(v[1], 24, "%d-%d-%d", c->v, c->e, c->d);
    snprintf(v[2], 24, "%+d", c->saldo); snprintf(v[3], 24, "%d", c->pontos);
  }
}
// Titulo de grupo (conferencia) antes da linha i: quando ha mais de um grupo.
static int arClassifTitulo(const ArClassif *cl, int nc, int i) {
  int varios = 0;
  for (int k = 1; k < nc && !varios; k++) varios = strcmp(cl[k].grupo, cl[0].grupo) != 0;
  return varios && cl[i].grupo[0] && (i == 0 || strcmp(cl[i].grupo, cl[i - 1].grupo));
}
// A faixa colorida da linha: futebol, 4 primeiros verde e 3 ultimos vermelho;
// NBA, 1-6 verde (playoffs) e 7-10 ambar (play-in).
static int arClassifFaixa(const ArClassif *cl, int nc, int i, int pct) {
  if (pct) return cl[i].pos >= 1 && cl[i].pos <= 6 ? 1 : cl[i].pos >= 7 && cl[i].pos <= 10 ? 3 : 0;
  return i < 4 ? 1 : (nc >= 12 && i >= nc - 3) ? 2 : 0;
}

static void arDesenharClassif(float topoY, Uint32 agora) {
  float x0 = xConteudo(), wTot = xFim() - x0, y = topoY;
  GfxRect clip;
  ArClassif cl[AR_MAX_CLASSIF];
  int carreg = 0, nc = arena_classif(arLigaSel, cl, AR_MAX_CLASSIF, &carreg), i, pct;
  int escPl = ajustes_arena_esconder_placar();
  const char *cab[4];
  float yRow[AR_MAX_CLASSIF], tituloH = 46.0f;

  // Seletor de liga: rola de lado, todas as 19 ao alcance do dedo.
  {
    const char *rot[32];
    int nL = ar_ligas_n();
    if (nL > 32) nL = 32;
    for (i = 0; i < nL; i++) rot[i] = ar_liga_info(i)->nome;
    arPilulas(AR_FX_LIGAS, x0, y, xFim(), nL, rot, arLigaSel, -1, arLigaSel, -1, agora, NULL, arAtLigaClassif);
    y += chipH() + 14.0f;
  }

  // ESCONDER PLACAR vale tambem para a classificacao (a tabela conta os resultados).
  if (escPl && nc > 0) {
    TxtLinha te = txt_linha_corta(TXT_V2_24, i18n("Placar escondido: desligue \"Esconder placar\" para ver."), 169, 182, 198, 255, wTot - 40.0f);
    txt_desenhar(te, x0 + 10.0f, y + 20.0f);
    return;
  }
  // Cabecalho de colunas alinhado (# | TIME | J | V-E-D | SG | PTS, ou V | D | % | JA).
  pct = arClassifComPct(cl, nc);
  arClassifCab(pct, cab);
  if (nc > 0) {
    float cPts = x0 + wTot - 24.0f, cSg = cPts - 84.0f, cVed = cSg - 110.0f, cJ = cVed - 84.0f;
    GfxRect hr = { x0, y, wTot, 40.0f };
    gfx_cor(hr, 12.0f / hr.h, 0.08f, 0.10f, 0.14f, 0.92f);
    {
      TxtLinha h0 = txt_linha(TXT_PG_FIM, "#", 135, 150, 168, 255);
      TxtLinha h1 = txt_linha(TXT_PG_FIM, i18n("TIME"), 135, 150, 168, 255);
      TxtLinha h2 = txt_linha(TXT_PG_FIM, cab[0], 135, 150, 168, 255);
      TxtLinha h3 = txt_linha(TXT_PG_FIM, cab[1], 135, 150, 168, 255);
      TxtLinha h4 = txt_linha(TXT_PG_FIM, cab[2], 135, 150, 168, 255);
      TxtLinha h5 = txt_linha(TXT_PG_FIM, cab[3], 156, 240, 201, 255);
      txt_desenhar(h0, x0 + 22.0f, hr.y + (hr.h - h0.h) * 0.5f);
      txt_desenhar(h1, x0 + 110.0f, hr.y + (hr.h - h1.h) * 0.5f);
      txt_desenhar(h2, cJ - h2.w, hr.y + (hr.h - h2.h) * 0.5f);
      txt_desenhar(h3, cVed - h3.w, hr.y + (hr.h - h3.h) * 0.5f);
      txt_desenhar(h4, cSg - h4.w, hr.y + (hr.h - h4.h) * 0.5f);
      txt_desenhar(h5, cPts - h5.w, hr.y + (hr.h - h5.h) * 0.5f);
    }
    y += 46.0f;
  }

  clip = (GfxRect){ x0 - 12.0f, y - 4.0f, wTot + 24.0f, NV_TELA_H - y + 12.0f };
  {
    float lh = 60.0f, passo = lh + 4.0f, fimLista = 0.0f;
    float cPts = x0 + wTot - 24.0f, cSg = cPts - 84.0f, cVed = cSg - 110.0f, cJ = cVed - 84.0f;
    // A posicao de cada linha, com o titulo da conferencia antes do grupo.
    for (i = 0; i < nc; i++) { if (arClassifTitulo(cl, nc, i)) fimLista += tituloH; yRow[i] = fimLista; fimLista += passo; }
    if (arFocoLista >= nc) arFocoLista = nc > 0 ? nc - 1 : 0;
    if (arZona == AR_ZONA_LISTA && nc > 0)
      arRolagem(&arRolarY, arLivreY, y + yRow[arFocoLista] - (arClassifTitulo(cl, nc, arFocoLista) ? tituloH : 0.0f), y + yRow[arFocoLista] + lh, y, NV_TELA_H - 16.0f, y + fimLista + 16.0f);
    else
      arRolagem(&arRolarY, 1, 0.0f, 0.0f, y, NV_TELA_H - 16.0f, y + fimLista + 16.0f);
    gfx_recorte(clip.x, y, clip.w, NV_TELA_H - y);
    for (i = 0; i < nc; i++) {
      GfxRect r = { x0, y + yRow[i] - arRolarY, wTot, lh };
      int foco = (i == arFocoLista && arZona == AR_ZONA_LISTA), fx = arClassifFaixa(cl, nc, i, pct);
      char posS[12], vals[4][24];
      if (arClassifTitulo(cl, nc, i) && r.y - tituloH < NV_TELA_H && r.y > y) {
        TxtLinha tg = txt_linha_corta_cru(TXT_G16B, cl[i].grupo, 156, 240, 201, 255, wTot - 40.0f);
        txt_desenhar(tg, x0 + 8.0f, r.y - tituloH + (tituloH - tg.h) * 0.5f);
      }
      if (r.y + r.h < y || r.y > NV_TELA_H) continue;
      gfx_cor(r, 12.0f / r.h, 0.06f, 0.08f, 0.12f, foco ? 0.96f : (i % 2 ? 0.62f : 0.80f));
      if (foco) gfx_anel(r, 12.0f / r.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.72f);
      if (fx)
        gfx_cor((GfxRect){ r.x + 4.0f, r.y + 10.0f, 5.0f, r.h - 20.0f }, 0.5f, fx == 1 ? 0.24f : fx == 2 ? 0.96f : 0.96f,
                fx == 1 ? 0.86f : fx == 2 ? 0.34f : 0.64f, fx == 1 ? 0.59f : fx == 2 ? 0.36f : 0.04f, 0.92f);
      alvo(r, clip, arFcLista, NULL, i, 0);
      snprintf(posS, sizeof posS, "%d", cl[i].pos);
      arClassifVals(&cl[i], pct, vals);
      {
        TxtLinha tp = txt_linha(TXT_G18M, posS, fx == 1 ? 156 : 201, fx == 1 ? 240 : 212, fx == 1 ? 201 : 225, 255);
        TxtLinha tn = txt_linha_corta_cru(TXT_G20M, cl[i].nome, 248, 250, 252, 255, cJ - x0 - 160.0f);
        TxtLinha tj = txt_linha(TXT_G18M, vals[0], 185, 198, 214, 255);
        TxtLinha tv = txt_linha(TXT_G18M, vals[1], 185, 198, 214, 255);
        int sr = pct ? 0 : cl[i].saldo;
        TxtLinha ts = txt_linha(TXT_G18M, vals[2], sr > 0 ? 156 : (sr < 0 ? 252 : 185),
                                sr > 0 ? 240 : (sr < 0 ? 165 : 198),
                                sr > 0 ? 201 : (sr < 0 ? 165 : 214), 255);
        TxtLinha tpt = txt_linha(TXT_G21B, vals[3], 255, 255, 255, 255);
        txt_desenhar(tp, r.x + 22.0f, r.y + (r.h - tp.h) * 0.5f);
        arDesenharEscudo(r.x + 78.0f, r.y + r.h * 0.5f, 34.0f, cl[i].nome, cl[i].sigla, cl[i].logo, NULL);
        txt_desenhar(tn, r.x + 110.0f, r.y + (r.h - tn.h) * 0.5f);
        txt_desenhar(tj, cJ - tj.w, r.y + (r.h - tj.h) * 0.5f);
        txt_desenhar(tv, cVed - tv.w, r.y + (r.h - tv.h) * 0.5f);
        txt_desenhar(ts, cSg - ts.w, r.y + (r.h - ts.h) * 0.5f);
        txt_desenhar(tpt, cPts - tpt.w, r.y + (r.h - tpt.h) * 0.5f);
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

#include "arena2_ui.inc"

static void arDesenharModal(Uint32 agora) {
  float mw, mh;
  GfxRect m, clip, tela = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H };
  if (arModal == AR_MOD_FB_QR) { arDesenharModalFbQr(); return; }
  mw = estreita() ? (NV_TELA_W - 60.0f) : (arModal == AR_MOD_LIGA ? 1280.0f : 960.0f);
  if (mw > NV_TELA_W - 60.0f) mw = NV_TELA_W - 60.0f;
  mh = NV_TELA_H - 120.0f;
  m = (GfxRect){ (NV_TELA_W - mw) * 0.5f, 60.0f, mw, mh };
  clip = m;

  // Camada propria: os alvos de tras deixam de valer. Fundo escurecido fecha;
  // o corpo da folha absorve o toque que nao cai num botao.
  ponteiro_camada();
  ponteiro_rolagem(toqueRolar);
  alvo(tela, tela, NULL, arAtFecharModal, 0, 0);
  alvo(m, tela, NULL, NULL, 0, 0);

  gfx_cor(tela, 0.0f, 0.0f, 0.0f, 0.0f, 0.72f);
  gfx_cor(m, 26.0f / m.h, 0.06f, 0.09f, 0.14f, 0.98f);
  gfx_anel(m, 26.0f / m.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.16f);

  if (arModal == AR_MOD_LIGA) { arDesenharModalLiga(m, clip, agora); return; }
  if (arModal == AR_MOD_MULTI) { arDesenharModalMulti(m, clip); return; }
  if (arModal == AR_MOD_PH_WATCH) { arDesenharModalPhWatch(m, clip); return; }
  if (arModal == AR_MOD_PH_FONTES) { arDesenharModalPhFontes(m, clip); return; }
  if (arModal == AR_MOD_CENTRAL) {
    ArResumo res;
    int carreg = 0, temRes = arena_resumo(arCentralJogo.id, &res, &carreg);
    int esc = ajustes_arena_esconder_placar();
    int lemb = arena_lembrete_ativo(arCentralJogo.id, NULL);
    char pc[20], pf[20], pl[48];
    float y = m.y + 28.0f, bh = botaoH();
    ar_mascarar_placar(esc, arCentralJogo.casaPlacar, pc, sizeof pc);
    ar_mascarar_placar(esc, arCentralJogo.foraPlacar, pf, sizeof pf);
    int mcAgendado = arCentralJogo.estado == AR_ST_AGENDADO;
    pl[0] = 0;
    if (mcAgendado) arHoraCurta(arCentralJogo.inicio, pl, sizeof pl);

    {
      TxtLinha tt = txt_linha_corta(TXT_G21B, i18n("Central do jogo"), 244, 247, 251, 255, m.w - 140.0f);
      txt_desenhar(tt, m.x + 28.0f, y);
      alvo((GfxRect){ m.x + m.w - 72.0f, y - 6.0f, 52.0f, 52.0f }, clip, NULL, arPtCentralBtn, -1, 0);
      gfx_icone((GfxRect){ m.x + m.w - 58.0f, y + 4.0f, 28.0f, 28.0f }, "aj_x", 1.0f, 1.0f, 1.0f, 0.75f);
    }
    y += 58.0f;
    {
      float mcY = y + 36.0f;
      arDesenharEscudo(m.x + m.w * 0.20f, mcY, 68.0f, arCentralJogo.casa, arCentralJogo.casaSigla, arCentralJogo.casaLogo, arCentralJogo.casaCor);
      arDesenharEscudo(m.x + m.w * 0.80f, mcY, 68.0f, arCentralJogo.fora, arCentralJogo.foraSigla, arCentralJogo.foraLogo, arCentralJogo.foraCor);
      {
        TxtLinha tc = txt_linha_corta_cru(TXT_G21B, arCentralJogo.casa, 244, 247, 251, 255, m.w * 0.30f);
        TxtLinha tf = txt_linha_corta_cru(TXT_G21B, arCentralJogo.fora, 244, 247, 251, 255, m.w * 0.30f);
        if (mcAgendado) {
          TxtLinha ts = txt_linha_corta(TXT_AJ_TIT28, pl, 255, 255, 255, 255, m.w * 0.38f);
          txt_desenhar(ts, m.x + (m.w - ts.w) * 0.5f, mcY - ts.h * 0.5f);
        } else arPlacarPecas(TXT_AJ_TIT28, pc, pf, m.x + m.w * 0.5f, mcY, 1.0f, 1, NULL);
        txt_desenhar(tc, m.x + m.w * 0.20f - tc.w * 0.5f, mcY + 42.0f);
        txt_desenhar(tf, m.x + m.w * 0.80f - tf.w * 0.5f, mcY + 42.0f);
      }
      y += 116.0f;
    }
    // Botoes (inclui "Ver melhores momentos" -> busca highlights no LegacyTube)
    {
      float bx = m.x + 28.0f;
      const char *rot[6];
      char b0[96], b1[64], b3[96], b4[96];
      int i;
      if (arCentralCanal.valido) snprintf(b0, sizeof b0, "%s \xc2\xb7 %.18s", i18n("Assistir"), arCentralCanal.nome);
      else snprintf(b0, sizeof b0, "%s", i18n("Assistir"));
      snprintf(b1, sizeof b1, "%s", i18n("Ver links"));
      snprintf(b3, sizeof b3, "%s %.16s", i18n(arena_segue_time(arCentralJogo.casa) ? "Seguindo" : "Seguir"), arCentralJogo.casa);
      snprintf(b4, sizeof b4, "%s %.16s", i18n(arena_segue_time(arCentralJogo.fora) ? "Seguindo" : "Seguir"), arCentralJogo.fora);
      rot[0] = b0; rot[1] = b1; rot[2] = i18n(lemb ? "Lembrete ligado" : "Lembrar"); rot[3] = b3; rot[4] = b4;
      rot[5] = i18n("Ver melhores momentos");
      for (i = 0; i < 6; i++) {
        float bw = botao_largura(rot[i], NULL, i == 0 || (i == 5 && arCentralJogo.estado == AR_ST_FIM));
        if (bw > m.w - 56.0f) bw = m.w - 56.0f;
        if (bx + bw > m.x + m.w - 24.0f) { bx = m.x + 28.0f; y += bh + 10.0f; }
        botao_pilula((GfxRect){ bx, y, bw, bh }, rot[i], NULL, arFocoModal == i ? 1.0f : 0.0f,
                     i == 0 || (i == 5 && arCentralJogo.estado == AR_ST_FIM), 0, 1.0f);
        alvo((GfxRect){ bx, y, bw, bh }, clip, arFcModal, arPtCentralBtn, i, 0);
        bx += bw + 10.0f;
      }
      y += bh + 22.0f;
    }
    {
      float vistaH = m.y + m.h - y - 20.0f, conteudoH = 60.0f;
      if (temRes) conteudoH = res.nEstat * 40.0f + ((!esc && res.nEventos > 0) ? 16.0f + res.nEventos * 38.0f : 0.0f);
      arRolagem(&arRolarModal, 1, 0.0f, 0.0f, 0.0f, vistaH, conteudoH);
      gfx_recorte(m.x + 16.0f, y, m.w - 32.0f, vistaH);
      if (temRes) {
        int i;
        float yy = y - arRolarModal;
        for (i = 0; i < res.nEstat; i++, yy += 40.0f) {
          TxtLinha tc = txt_linha(TXT_G18M, res.estatCasa[i], 244, 247, 251, 255);
          TxtLinha tn = txt_linha_corta_cru(TXT_G16B, res.estatNome[i], 169, 182, 198, 255, m.w * 0.45f);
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
            TxtLinha te = txt_linha_corta_cru(TXT_G16B, ln, 221, 229, 238, 255, m.w - 72.0f);
            txt_desenhar(te, m.x + 36.0f, yy);
          }
        }
      } else {
        TxtLinha tv = txt_linha(TXT_G18M, i18n(carreg ? "Carregando estatísticas…" : "Sem estatísticas disponíveis."), 169, 182, 198, 255);
        txt_desenhar(tv, m.x + 36.0f, y + 12.0f);
      }
      gfx_sem_recorte();
    }
  } else if (arModal == AR_MOD_TIMES) {
    // Assistente em 2 passos: Passo 1 (Escolher ligas) -> Passo 2 (Seguir times com escudos reais)
    float y = m.y + 24.0f, bh = chipH();
    int i;
    // Passo 2: os times da liga (o botao de acao e a parada de foco de indice nt).
    ArTime tms[AR_MAX_TIMES_LIGA];
    int carreg = 0, nt = arWizPasso == 1 ? arena_times(arLigaSel, tms, AR_MAX_TIMES_LIGA, &carreg) : 0;
    int idxAct = arWizPasso == 0 ? ar_ligas_n() : nt;   // indice do botao "Proximo"/"Concluir" no foco
    {
      const char *tit = arWizPasso == 0 ? i18n("Passo 1: Escolha suas ligas") : i18n("Passo 2: Escolha seus times");
      TxtLinha tt = txt_linha_corta(TXT_G23B, tit, 248, 250, 252, 255, m.w - 260.0f);
      float wAct = botao_largura(arWizPasso == 0 ? i18n("Próximo") : i18n("Concluir"), NULL, 1);
      GfxRect rAct = { m.x + m.w - 86.0f - wAct, y - 4.0f, wAct, bh };
      txt_desenhar(tt, m.x + 28.0f, y + (bh - tt.h) * 0.5f - 4.0f);
      botao_pilula(rAct, arWizPasso == 0 ? i18n("Próximo") : i18n("Concluir"), NULL, arFocoModal == idxAct ? 1.0f : 0.0f, 1, 0, 1.0f);
      alvo(rAct, clip, arFcModal, arWizPasso == 0 ? arAtWizPasso : arAtFecharModal, idxAct, 0);
      alvo((GfxRect){ m.x + m.w - 72.0f, y - 6.0f, 52.0f, 52.0f }, clip, NULL, arAtFecharModal, 0, 0);
      gfx_icone((GfxRect){ m.x + m.w - 58.0f, y + 4.0f, 28.0f, 28.0f }, "aj_x", 1.0f, 1.0f, 1.0f, 0.75f);
    }
    y += bh + 14.0f;
    if (arWizPasso == 0) {
      int nL = ar_ligas_n(), cols = estreita() ? 2 : 3;
      float gap = 12.0f, cw = (m.w - 56.0f - gap * (cols - 1)) / (float)cols, ch = 88.0f, passo = ch + gap;
      float vistaFim = m.y + m.h - 20.0f;
      int lins = (nL + cols - 1) / cols;
      if (arFocoModal > nL) arFocoModal = nL;   // nL = o botao "Proximo"
      arRolagem(&arRolarModal, arLivreModal || arFocoModal >= nL, y + (arFocoModal / cols) * passo, y + (arFocoModal / cols) * passo + ch,
                y, vistaFim, y + lins * passo + 16.0f);
      gfx_recorte(m.x + 16.0f, y, m.w - 32.0f, vistaFim - y);
      for (i = 0; i < nL; i++) {
        const ArLigaInfo *li = ar_liga_info(i);
        GfxRect r = { m.x + 28.0f + (i % cols) * (cw + gap), y + (i / cols) * passo - arRolarModal, cw, ch };
        GfxRect rclip = { m.x + 16.0f, y, m.w - 32.0f, vistaFim - y };
        int fav = arena_liga_favorita(i), foco = (arFocoModal == i);
        float sr, sg, sb;
        if (r.y + r.h < y || r.y > vistaFim) continue;
        arCorEsporte(li->esp, &sr, &sg, &sb);
        gfx_cor(r, 16.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? 0.16f : (fav ? 0.09f : 0.04f));
        gfx_anel(r, 16.0f / r.h, foco ? 2.5f : 1.0f, foco ? 1.0f : sr, foco ? 1.0f : sg, foco ? 1.0f : sb, foco ? 0.85f : (fav ? 0.50f : 0.14f));
        alvo(r, rclip, arFcModal, arAtLigaFav, i, 0);
        {
          TxtLinha tn = txt_linha_corta_cru(TXT_G18M, li->nome, 248, 250, 252, 255, r.w - 28.0f);
          TxtLinha tf = txt_linha(TXT_PG_FIM, i18n(fav ? "Favorita" : "Seguir"), fav ? 156 : 169, fav ? 240 : 182, fav ? 201 : 198, 255);
          txt_desenhar(tn, r.x + 14.0f, r.y + 16.0f);
          txt_desenhar(tf, r.x + 14.0f, r.y + r.h - tf.h - 12.0f);
        }
      }
      gfx_sem_recorte();
    } else {
      int cols = estreita() ? 1 : 2;
      {
        const char *rot[32];
        int nL = ar_ligas_n();
        if (nL > 32) nL = 32;
        for (i = 0; i < nL; i++) rot[i] = ar_liga_info(i)->nome;
        arPilulas(AR_FX_TIMES, m.x + 28.0f, y, m.x + m.w - 28.0f, nL, rot, arLigaSel, -1, arLigaSel, -1, agora, NULL, arAtLigaTimes);
      }
      y += chipH() + 14.0f;
      {
        float gap = 12.0f, cw = (m.w - 56.0f - gap * (cols - 1)) / (float)cols, ch = 74.0f, passo = ch + gap;
        float vistaFim = m.y + m.h - 20.0f;
        int lins = (nt + cols - 1) / cols;
        if (arFocoModal > nt) arFocoModal = nt;   // nt = o botao "Concluir"
        arRolagem(&arRolarModal, arLivreModal || arFocoModal >= nt, y + (arFocoModal / cols) * passo, y + (arFocoModal / cols) * passo + ch,
                  y, vistaFim, y + lins * passo + 16.0f);
        gfx_recorte(m.x + 16.0f, y, m.w - 32.0f, vistaFim - y);
        for (i = 0; i < nt; i++) {
          GfxRect r = { m.x + 28.0f + (i % cols) * (cw + gap), y + (i / cols) * passo - arRolarModal, cw, ch };
          GfxRect rclip = { m.x + 16.0f, y, m.w - 32.0f, vistaFim - y };
          int seg = arena_segue_time(tms[i].nome), foco = (arFocoModal == i);
          if (r.y + r.h < y || r.y > vistaFim) continue;
          gfx_cor(r, 16.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? 0.16f : (seg ? 0.09f : 0.04f));
          if (foco || seg) gfx_anel(r, 16.0f / r.h, foco ? 2.5f : 1.2f, foco ? 1.0f : 0.24f, foco ? 1.0f : 0.86f, foco ? 1.0f : 0.59f, foco ? 0.85f : 0.50f);
          alvo(r, rclip, arFcModal, arAtTime, i, 0);
          {
            TxtLinha ts = txt_linha(TXT_G16B, i18n(seg ? "Seguindo" : "Seguir"), seg ? 156 : 169, seg ? 240 : 182, seg ? 201 : 198, 255);
            TxtLinha tn = txt_linha_corta_cru(TXT_G20M, tms[i].nome, 248, 250, 252, 255, r.w - ts.w - 110.0f);
            arDesenharEscudo(r.x + 38.0f, r.y + r.h * 0.5f, 44.0f, tms[i].nome, tms[i].sigla, tms[i].logo, tms[i].cor);
            txt_desenhar(tn, r.x + 70.0f, r.y + (r.h - tn.h) * 0.5f);
            if (seg) gfx_cor((GfxRect){ r.x + r.w - ts.w - 32.0f, r.y + (r.h - 30.0f) * 0.5f, ts.w + 20.0f, 30.0f }, 0.5f, 0.24f, 0.86f, 0.59f, 0.20f);
            txt_desenhar(ts, r.x + r.w - ts.w - 22.0f, r.y + (r.h - ts.h) * 0.5f);
          }
        }
        if (!nt) {
          TxtLinha tv = txt_linha(TXT_G18M, i18n(carreg ? "Carregando times…" : "Nenhum time listado."), 169, 182, 198, 255);
          txt_desenhar(tv, m.x + 36.0f, y + 16.0f);
        }
        gfx_sem_recorte();
      }
    }
  } else if (arModal == AR_MOD_TIME) {
    // Team Hub: jogos passados (box score + melhores momentos) e futuros (sino + links de addons)
    // arTj: a copia feita em arAtualizarDados (nada de 40 jogos na pilha por quadro).
    const ArJogo *tj = arTj;
    int carreg = arTjCarreg, nt = arNTj, i, nf = 0;
    int idxF[AR_MAX_TIME_JOGOS];
    int esc = ajustes_arena_esconder_placar();
    float y = m.y + 24.0f, bh = chipH();
    for (i = 0; i < nt && nf < AR_MAX_TIME_JOGOS; i++) {
      int passado = (tj[i].estado == AR_ST_FIM);
      if ((arTimeHubAba == 1 && passado) || (arTimeHubAba == 0 && !passado)) idxF[nf++] = i;
    }
    {
      TxtLinha tt = txt_linha_corta_cru(TXT_G23B, arTimeHub.nome, 248, 250, 252, 255, m.w - 140.0f);
      txt_desenhar(tt, m.x + 28.0f, y);
      alvo((GfxRect){ m.x + m.w - 72.0f, y - 6.0f, 52.0f, 52.0f }, clip, NULL, arAtFecharModal, 0, 0);
      gfx_icone((GfxRect){ m.x + m.w - 58.0f, y + 4.0f, 28.0f, 28.0f }, "aj_x", 1.0f, 1.0f, 1.0f, 0.75f);
    }
    y += 48.0f;
    {
      float w0 = botao_largura(i18n("Próximos"), NULL, arTimeHubAba == 0);
      float w1 = botao_largura(i18n("Passados"), NULL, arTimeHubAba == 1);
      botao_pilula((GfxRect){ m.x + 28.0f, y, w0, bh }, i18n("Próximos"), NULL, 0.0f, arTimeHubAba == 0, 0, 1.0f);
      alvo((GfxRect){ m.x + 28.0f, y, w0, bh }, clip, NULL, arAtTimeHubAba, 0, 0);
      botao_pilula((GfxRect){ m.x + 38.0f + w0, y, w1, bh }, i18n("Passados"), NULL, 0.0f, arTimeHubAba == 1, 0, 1.0f);
      alvo((GfxRect){ m.x + 38.0f + w0, y, w1, bh }, clip, NULL, arAtTimeHubAba, 1, 0);
    }
    y += bh + 16.0f;
    {
      float lh = 86.0f, passo = lh + 10.0f, vistaFim = m.y + m.h - 20.0f;
      if (arFocoModal >= nf) arFocoModal = nf > 0 ? nf - 1 : 0;
      arRolagem(&arRolarModal, arLivreModal, y + arFocoModal * passo, y + arFocoModal * passo + lh,
                y, vistaFim, y + nf * passo + 16.0f);
      gfx_recorte(m.x + 16.0f, y, m.w - 32.0f, vistaFim - y);
      for (i = 0; i < nf; i++) {
        const ArJogo *g = &tj[idxF[i]];
        GfxRect r = { m.x + 28.0f, y + i * passo - arRolarModal, m.w - 56.0f, lh };
        GfxRect rclip = { m.x + 16.0f, y, m.w - 32.0f, vistaFim - y };
        int foco = (arFocoModal == i), passado = (g->estado == AR_ST_FIM);
        int focoSino = foco && arFocoHubSino && !passado;   // o sino (lembrete) em foco, nao a linha
        char qdo[40], pl[48] = "";
        if (r.y + r.h < y || r.y > vistaFim) continue;
        gfx_cor(r, 16.0f / r.h, 1.0f, 1.0f, 1.0f, foco ? (focoSino ? 0.09f : 0.16f) : 0.05f);
        if (foco && !focoSino) gfx_anel(r, 16.0f / r.h, 2.0f, 1.0f, 1.0f, 1.0f, 0.72f);
        alvo(r, rclip, arFcHubJogo, arAtTimeHubJogo, i, 0);
        arHoraCurta(g->inicio, qdo, sizeof qdo);
        if (passado) {
          char pc[20], pf[20];
          ar_mascarar_placar(esc, g->casaPlacar, pc, sizeof pc);
          ar_mascarar_placar(esc, g->foraPlacar, pf, sizeof pf);
          snprintf(pl, sizeof pl, "%s \xe2\x80\x93 %s", pc[0] ? pc : "-", pf[0] ? pf : "-");
        }
        arDesenharEscudo(r.x + 36.0f, r.y + r.h * 0.5f, 34.0f, g->casa, g->casaSigla, g->casaLogo, g->casaCor);
        arDesenharEscudo(r.x + 74.0f, r.y + r.h * 0.5f, 34.0f, g->fora, g->foraSigla, g->foraLogo, g->foraCor);
        {
          char tit[180];
          snprintf(tit, sizeof tit, "%s vs %s", g->casa, g->fora);
          TxtLinha tn = txt_linha_corta_cru(TXT_G20M, tit, 248, 250, 252, 255, r.w - 310.0f);
          TxtLinha tq = txt_linha_corta(TXT_PG_FIM, qdo, 156, 240, 201, 255, 220.0f);
          txt_desenhar(tn, r.x + 104.0f, r.y + 18.0f);
          txt_desenhar(tq, r.x + 104.0f, r.y + r.h - tq.h - 14.0f);
        }
        if (passado) {
          TxtLinha tp = txt_linha(TXT_G21B, pl, 255, 255, 255, 255);
          txt_desenhar(tp, r.x + r.w - tp.w - 22.0f, r.y + (r.h - tp.h) * 0.5f);
        } else {
          int lemb = arena_lembrete_ativo(g->id, NULL);
          GfxRect br = { r.x + r.w - 58.0f, r.y + (r.h - 44.0f) * 0.5f, 44.0f, 44.0f };
          gfx_cor(br, 0.5f, lemb ? 0.24f : 1.0f, lemb ? 0.86f : 1.0f, lemb ? 0.59f : 1.0f, focoSino ? 0.30f : (lemb ? 0.25f : 0.08f));
          if (focoSino) gfx_anel_fora(br, 0.5f, 3.0f, 2.5f, 1.0f, 1.0f, 1.0f, 0.85f);
          gfx_icone((GfxRect){ br.x + 11.0f, br.y + 11.0f, 22.0f, 22.0f }, "aj_bell", 1.0f, 1.0f, 1.0f, lemb || focoSino ? 1.0f : 0.7f);
          alvo(br, rclip, arFcHubSino, arAtTimeHubLemb, i, 0);
        }
      }
      if (!nf) {
        TxtLinha tv = txt_linha(TXT_G18M, i18n(carreg ? "Carregando placares da Arena…" : "Nenhum jogo nesta aba agora."), 169, 182, 198, 255);
        txt_desenhar(tv, m.x + 36.0f, y + 16.0f);
      }
      gfx_sem_recorte();
    }
  }
}

static void arDesenharTela(Uint32 agora) {
  float topoY = arTopoY();
  if (arAba != AR_ABA_CLASSIF) arFxH[AR_FX_LIGAS] = 0.0f;
  if (arAba != AR_ABA_MINHA) arFxH[AR_FX_SEGS] = arFxH[AR_FX_DEST] = 0.0f;
  if (arAba != AR_ABA_VIVO && arAba != AR_ABA_AGENDA && arAba != AR_ABA_PH) arFxH[AR_FX_CHIPS] = 0.0f;
  if (arModal != AR_MOD_TIMES) arFxH[AR_FX_TIMES] = 0.0f;
  if (esPagina()) esFundo(agora, topoY);   // o lugar do jogo, atras do cabecalho
  arDesenharCabecalho(agora);
  if (esPagina()) esMinha(agora);
  else if (arAba == AR_ABA_MINHA && celular()) acMinha(agora, topoY);
  else if (arAba == AR_ABA_MINHA) arDesenharMinhaArena(agora, topoY);
  else if (arAba == AR_ABA_VIVO || arAba == AR_ABA_AGENDA) arDesenharListaJogos(topoY, agora);
  else if (arAba == AR_ABA_LIGAS) arDesenharLigas(topoY);
  else if (arAba == AR_ABA_PH) arDesenharPhSports(agora, topoY);
  else if (arAba == AR_ABA_CLASSIF) arDesenharClassif(topoY, agora);
  if (arModal != AR_MOD_NADA) arDesenharModal(agora);
}
