// O VISUAL "CANAIS" DO LEGACYTUBE (Ajustes > LegacyTube > Visual; incluido por legacytubeui.c).
//
// O LegacyTube abre JA TOCANDO, como uma televisao: a esquerda os canais (Para voce, Inscricoes, os
// assuntos e cada canal inscrito), atras o programa de agora na tela inteira, embaixo o que vem
// depois. CIMA/BAIXO troca de canal, DIREITA vai para o proximo video, ESQUERDA volta ao comeco, OK
// mostra os controles e, com eles na tela, abre o menu (a programacao, os controles do player, a
// pagina do video, a busca, a biblioteca, os ajustes, a conta: tudo o que o visual Classico tem).
//
// O VIDEO usa a mesma caixa da pagina do video (player_pagina_caixa), aqui do tamanho da tela: um
// destino do mini player como os outros, com as mesmas regras ao sair (Ajustes > Ao sair de um
// video). A GRADE vem de ltcanais.h: a mesma o dia inteiro. As listas sao as que as abas ja pedem,
// com os mesmos filtros, copiadas uma vez por canal (a rede que chega depois nao muda o que passa).
//
// NADA TOCA SOZINHO se outra coisa esta em uso ao entrar (um canal no canto, musica tocando): a
// tela espera o OK. Trocar de canal e um pedido da pessoa e segue o caminho de escolher um video.
#define CAN_ITENS   24        // programas por canal
#define CAN_CACHE   10        // canais com a lista na memoria (~35 KB cada um)
#define CAN_MAX     (LTB_SUBS + 12)
#define CAN_ZAP_MS  650u      // parado num canal antes de ele abrir
#define CAN_OV_MS   6500u     // os controles somem
#define CAN_FALHAS  3         // videos que nao abriram, seguidos, antes de esperar a pessoa

enum { CN_VOCE, CN_SUBS, CN_SLOT, CN_CANAL };
typedef struct { int tipo, slot, sub; unsigned chave; } CanCh;
typedef struct {
  unsigned chave;
  int n, est;                 // LT_CARREGANDO, LT_PRONTO, LT_ERRO (nada para passar)
  Uint32 uso, desde, olhou;
  long long dia;
  LtItem v[CAN_ITENS];
  long dur[CAN_ITENS];
} CanLista;

static CanCh canCh[CAN_MAX];
static CanLista *canCache[CAN_CACHE];
static unsigned canPed;       // o canal inscrito cuja lista esta sendo pedida (LT_SLOT_CANAL e um so)
static Uint32 canPedEm, canPedPronto;   // when it was asked for; when its list came and nobody took it
static struct {
  int n, sel;
  unsigned subs, chave;       // a impressao das inscricoes; o canal escolhido (o indice muda com elas)
  LtItem it;                  // o programa escolhido (id vazio = a lista ainda nao chegou)
  int idx, doInicio, forca;   // forca: o item da lista pedido na programacao (-1 = o de agora)
  long long ini;              // quando ele comecou
  int quer, espera, falhas;   // quer: abrir em querEm; espera: so com o OK
  Uint32 querEm, pediuEm, ovAte;
  float ov, rol, entra;       // os controles, a lista de canais (em linhas) e a troca
  Uint32 trocaEm;
  int inteira;                // em pe: a imagem inteira, em vez de encher a tela
  // A programacao.
  int gl;
  long long gt;               // o instante em foco: o programa que o contem
  float gRol, gX;             // linhas e minutos rolados
  int gLivre;                 // o dedo rolou: o foco nao puxa a lista
} can;
#ifdef NV_TOUCH_UI
static ToqueRolagem toqCanL, toqCanV, toqCanH;
static float canArrasto;
static int canArrastando;
#endif

static int canFraca(void) { return ptv_gpu_fraca_atual() || gfx_efeitos_minimos(); }
static long long canDia(long long t) {
  time_t s = (time_t)t;
  struct tm l;
  localtime_r(&s, &l);
  l.tm_hour = l.tm_min = l.tm_sec = 0; l.tm_isdst = -1;
  return (long long)mktime(&l);
}
static void canHora(long long t, char *d, size_t n) {
  time_t s = (time_t)t;
  struct tm l;
  localtime_r(&s, &l);
  if (ajustes_relogio_12h()) snprintf(d, n, "%d:%02d %s", l.tm_hour % 12 ? l.tm_hour % 12 : 12, l.tm_min, l.tm_hour < 12 ? "AM" : "PM");
  else snprintf(d, n, "%02d:%02d", l.tm_hour, l.tm_min);
}

// --- os canais ---------------------------------------------------------------------------
static const char *canNome(int i) {
  const CanCh *c;
  if (i < 0 || i >= can.n) return "";
  c = &canCh[i];
  switch (c->tipo) {
    case CN_VOCE: return i18n("Para você");
    case CN_SUBS: return i18n("Inscrições");
    case CN_CANAL: return c->sub < legacytube_bib()->nSubs ? legacytube_bib()->subs[c->sub].nome : "";
    default: break;
  }
  switch (c->slot) {
    case LT_SLOT_K0 + LT_K_MUSICA: return i18n("Música");
    case LT_SLOT_K0 + LT_K_GAMES: return i18n("Games");
    case LT_SLOT_K0 + LT_K_PODCASTS: return i18n("Podcasts");
    case LT_SLOT_K0 + LT_K_FILMES: return i18n("Filmes e séries");
    case LT_SLOT_T0 + LT_T_NOTICIAS: return i18n("Notícias");
    default: return i18n("Esportes");
  }
}
static void canPor(int tipo, int slot, int sub, const char *chave) {
  if (can.n >= CAN_MAX) return;
  canCh[can.n] = (CanCh){ tipo, slot, sub, ltcanais_semente(chave) };
  can.n++;
}
// As abas que o perfil escondeu nao viram canal; podcasts e filmes nao tem aba (sao do Inicio).
static void canMontar(void) {
  LtBib *b = legacytube_bib();
  int v[ABAS_MAX], n = abasDoModo(v), sel = 0;
  can.n = 0;
  canPor(CN_VOCE, 0, 0, "voce");
  if (b->nSubs) canPor(CN_SUBS, 0, 0, "inscricoes");
  for (int i = 0; i < n; i++) switch (v[i]) {
    case ABA_MUSICA: canPor(CN_SLOT, LT_SLOT_K0 + LT_K_MUSICA, 0, "musica"); break;
    case ABA_JOGOS: canPor(CN_SLOT, LT_SLOT_K0 + LT_K_GAMES, 0, "jogos"); break;
    case ABA_NOTICIAS: canPor(CN_SLOT, LT_SLOT_T0 + LT_T_NOTICIAS, 0, "noticias"); break;
    case ABA_ESPORTES: canPor(CN_SLOT, LT_SLOT_T0 + LT_T_ESPORTES, 0, "esportes"); break;
    default: break;
  }
  canPor(CN_SLOT, LT_SLOT_K0 + LT_K_PODCASTS, 0, "podcasts");
  canPor(CN_SLOT, LT_SLOT_K0 + LT_K_FILMES, 0, "filmes");
  for (int i = 0; i < b->nSubs; i++) canPor(CN_CANAL, 0, i, b->subs[i].url);
  can.subs = impressaoSubs(b);
  for (int i = 0; i < can.n; i++) if (canCh[i].chave == can.chave) sel = i;
  can.sel = sel; can.chave = canCh[sel].chave;
  if (can.gl >= can.n) can.gl = can.n - 1;
}

static int canEstSlot(int slot, Uint32 agora) {
  if (slot == LT_SLOT_FEED) garantirFeed(agora, 0);
  else if (slot >= LT_SLOT_T0) garantirTopico(slot - LT_SLOT_T0, agora, 0);
  else garantirKiosk(slot - LT_SLOT_K0, agora, 0);
  return legacytube_estado_slot(slot);
}
// Le a lista de um canal quando ela chega. A que ja esta pronta fica como esta ate o dia virar.
static void canEncher(CanLista *l, int ch, Uint32 agora) {
  static LtItem tmp[LT_MAX_ITENS], voce[LT_MAX_ITENS];
  const CanCh *c = &canCh[ch];
  long long dia = canDia((long long)time(NULL));
  int n = 0, est = LT_CARREGANDO;
  if (l->est == LT_PRONTO && l->dia == dia) return;
  if (l->est == LT_ERRO && idadeMs(agora, l->desde) < 60000u) return;
  if (l->olhou && idadeMs(agora, l->olhou) < 200u) return;
  l->olhou = agora ? agora : 1u;
  if (l->est != LT_CARREGANDO) { l->est = LT_CARREGANDO; l->desde = agora; }
  if (c->tipo == CN_VOCE) {
    // Um das inscricoes, um do que esta em alta, e de novo: o que cada lista tem de melhor primeiro.
    static const int fontes[] = { LT_SLOT_FEED, LT_SLOT_K0 + LT_K_MUSICA, LT_SLOT_FEED, LT_SLOT_K0 + LT_K_GAMES,
                                  LT_SLOT_FEED, LT_SLOT_K0 + LT_K_PODCASTS };
    int espera = 0, k[6] = { 0, 0, 1, 0, 2, 0 }, tem = 1, subs = legacytube_bib()->nSubs > 0;
    for (int f = subs ? 0 : 1; f < 6; f += f ? 2 : 1) {
      int e = canEstSlot(fontes[f], agora);
      espera |= e == LT_CARREGANDO || e == LT_PARADO;
    }
    // Uma lista que demora nao segura as outras para sempre.
    if (espera && idadeMs(agora, l->desde) < 7000u) return;
    while (tem && n < LT_MAX_ITENS) {
      tem = 0;
      for (int f = 0; f < 6 && n < LT_MAX_ITENS; f++) {
        int q;
        if (fontes[f] == LT_SLOT_FEED && !subs) continue;
        q = legacytube_itens_slot(fontes[f], tmp, LT_MAX_ITENS);
        if (k[f] < q) { voce[n++] = tmp[k[f]]; tem = 1; }
        k[f] += fontes[f] == LT_SLOT_FEED ? 3 : 1;
      }
    }
    memcpy(tmp, voce, sizeof(LtItem) * (size_t)n);
    if (!n && espera) return;
    est = LT_PRONTO;
  } else if (c->tipo == CN_CANAL) {
    // Um por vez: o slot do canal e um so. O canal escolhido passa na frente dos da programacao.
    int e = legacytube_estado_slot(LT_SLOT_CANAL);
    // Another one passes when its list came and nobody took it (its row left the screen), or after 45 s:
    // on a slow box a list takes more than 20 s, and each row took the place of the one before it.
    if (canPed && e != LT_CARREGANDO) { if (!canPedPronto) canPedPronto = agora ? agora : 1u; } else canPedPronto = 0;
    if (canPed && canPed != c->chave && ch != can.sel &&
        (canPedPronto ? idadeMs(agora, canPedPronto) < 1500u : idadeMs(agora, canPedEm) < 45000u)) return;
    if (canPed != c->chave) {
      canPedPronto = 0;
      canPed = c->chave; canPedEm = agora;
      legacytube_canal(legacytube_bib()->subs[c->sub].url);
      return;
    }
    if (e == LT_CARREGANDO || e == LT_PARADO) return;
    canPed = 0; est = e;
    n = e == LT_PRONTO ? legacytube_itens_slot(LT_SLOT_CANAL, tmp, LT_MAX_ITENS) : 0;
  } else {
    int slot = c->tipo == CN_SUBS ? LT_SLOT_FEED : c->slot;
    est = canEstSlot(slot, agora);
    n = legacytube_itens_slot(slot, tmp, LT_MAX_ITENS);
    if (est != LT_ERRO && est != LT_PRONTO) return;
  }
  n = limparLista(tmp, NULL, n, 1, 1);
  n = ltcanais_limpar_feed(tmp, n, CAN_ITENS, l->dur);
  if (n > 0) memcpy(l->v, tmp, sizeof(LtItem) * (size_t)n);
  l->n = n; l->est = n > 0 ? LT_PRONTO : LT_ERRO;
  l->dia = dia; l->desde = agora;
}
// A lista do canal `ch` (na memoria ou uma vaga dela, a menos usada). NULL = sem memoria.
static CanLista *canLista(int ch, Uint32 agora) {
  CanLista *l = NULL;
  int vaga = -1;
  if (ch < 0 || ch >= can.n) return NULL;
  for (int i = 0; i < CAN_CACHE && !l; i++) if (canCache[i] && canCache[i]->chave == canCh[ch].chave) l = canCache[i];
  if (!l) {
    for (int i = 0; i < CAN_CACHE; i++) {
      if (!canCache[i]) { canCache[i] = calloc(1, sizeof **canCache); if (canCache[i]) vaga = i; break; }
      if (canCache[i]->chave == can.chave) continue;   // o que toca fica
      if (vaga < 0 || (Sint32)(canCache[i]->uso - canCache[vaga]->uso) < 0) vaga = i;
    }
    if (vaga < 0) return NULL;
    l = canCache[vaga];
    memset(l, 0, sizeof *l);
    l->chave = canCh[ch].chave; l->est = LT_CARREGANDO; l->desde = agora;
  }
  l->uso = agora;
  canEncher(l, ch, agora);
  return l;
}
static void canEsquecer(void) {
  for (int i = 0; i < CAN_CACHE; i++) { free(canCache[i]); canCache[i] = NULL; }
  canPed = 0;
}

// --- o programa --------------------------------------------------------------------------
static int canOutroEmUso(void) {
  return (player_mini_ativo() && !legacytube_tocando()) || (lmus_tem() && lmus_estado() == LM_TOCANDO);
}
static void canMostrar(void) {
  Uint32 a = SDL_GetTicks();
  if (faixaSegura()) return;   // the V3 controls or the Down row are on the screen
  can.ovAte = (a + CAN_OV_MS) | 1u;
}
static int canVisivel(void) { return can.ovAte != 0; }
static LtItem *canItem(void) { return can.it.id[0] ? &can.it : NULL; }

// Passa ao canal `ch`. `forca` = um item da lista, do comeco (programacao); -1 = o de agora.
static void canSintonizar(int ch, int forca, Uint32 atraso) {
  Uint32 a = SDL_GetTicks();
  if (ch < 0 || ch >= can.n) return;
  can.sel = ch; can.chave = canCh[ch].chave;
  can.it.id[0] = 0; can.idx = -1; can.forca = forca; can.doInicio = 0;
  can.quer = 1; can.querEm = a + atraso; can.espera = can.falhas = 0; can.pediuEm = 0;
  can.trocaEm = a ? a : 1u;
  canMostrar();
}
static void canEscolher(const CanLista *l, int idx, long long ini, int doInicio) {
  can.it = l->v[idx]; can.idx = idx; can.ini = ini; can.doInicio = doInicio;
}
static void canZap(int d) {
  if (can.n < 2) { canMostrar(); return; }
  canSintonizar((can.sel + d + can.n) % can.n, -1, CAN_ZAP_MS);
}
static void canProximo(int sozinho) {
  Uint32 a = SDL_GetTicks();
  CanLista *l = canLista(can.sel, a);
  long long t = (long long)time(NULL);
  LtcnProg p;
  int i = can.idx;
  if (!l || l->est != LT_PRONTO) return;
  if (i < 0 || i >= l->n || strcmp(l->v[i].id, can.it.id)) {
    i = ltcanais_em(l->dur, l->n, l->dia, l->chave, t, &p) ? p.idx : 0;
    if (!strcmp(l->v[i].id, can.it.id)) i = (i + 1) % l->n;
  } else i = (i + 1) % l->n;
  canEscolher(l, i, t, 1);
  can.quer = 1; can.espera = 0; can.pediuEm = 0; can.querEm = a + (sozinho ? 0u : CAN_ZAP_MS);
  can.trocaEm = a ? a : 1u;
  if (!sozinho) can.falhas = 0;
  canMostrar();
}
static void canDoComeco(void) {
  canMostrar();
  if (!can.it.id[0]) return;
  can.ini = (long long)time(NULL);
  if (noAr(&can.it) && player_mini_pagina_ativo()) { video_buscar(0.0); return; }
  can.doInicio = 1; can.quer = 1; can.espera = 0; can.querEm = SDL_GetTicks();
}
// ESQUERDA: the video before this one in the channel. More than ten seconds in, the first press starts
// this one again and the next goes back, as in a music player.
static int canVoltaAoComeco(void) { return noAr(&can.it) && player_mini_pagina_ativo() && !can.quer && video_pronto() && video_pos() > 10.0; }
static void canAnterior(void) {
  Uint32 a = SDL_GetTicks();
  CanLista *l = canLista(can.sel, a);
  long long t = (long long)time(NULL);
  LtcnProg p;
  int i = can.idx;
  if (canVoltaAoComeco() || !l || l->est != LT_PRONTO || l->n < 2) { canDoComeco(); return; }
  if (i < 0 || i >= l->n || strcmp(l->v[i].id, can.it.id)) i = ltcanais_em(l->dur, l->n, l->dia, l->chave, t, &p) ? p.idx : 0;
  canEscolher(l, (i + l->n - 1) % l->n, t, 1);
  can.quer = 1; can.espera = 0; can.pediuEm = 0; can.querEm = a + CAN_ZAP_MS;
  can.trocaEm = a ? a : 1u; can.falhas = 0;
  canMostrar();
}
static void canPausar(void) {
  canMostrar();
  if (noAr(&can.it) && player_mini_pagina_ativo()) player_mini_alternar_pausa();
  else if (can.it.id[0] && !legacytube_abrindo()) { can.quer = 1; can.espera = can.falhas = 0; can.querEm = SDL_GetTicks(); }
}
// YouTube refused the video: the next one of the channel would be refused too, so it waits for the person.
static void canRecusou(void) { can.pediuEm = 0; can.quer = 0; can.espera = 1; canMostrar(); }
static int canDeNovo(const LtItem *it) {
  if (!canNaTela() || strcmp(it->id, can.it.id)) return 0;
  can.quer = 1; can.espera = can.falhas = 0; can.querEm = SDL_GetTicks();
  canMostrar();
  return 1;
}
static void canTocar(Uint32 agora) {
  long long pos = can.doInicio ? 0 : (long long)time(NULL) - can.ini;
  if (noAr(&can.it) && player_mini_ativo()) {   // ja e ele (o do canto, ou o mesmo de novo)
    if (can.doInicio) video_buscar(0.0);
    can.quer = 0; can.doInicio = 0;
    return;
  }
  if (legacytube_abrindo() && !legacytube_abertura_cancelar()) return;   // o enviado do celular fica
  // Faltando segundos para acabar: comeca pelo proximo.
  if (!can.doInicio && can.it.duracao - pos < 15) {
    CanLista *l = canLista(can.sel, agora);
    if (l && l->est == LT_PRONTO && can.idx >= 0 && l->n > 1) { canEscolher(l, (can.idx + 1) % l->n, (long long)time(NULL), 1); pos = 0; }
  }
  if (player_mini_ativo()) player_fechar_mini();
  snprintf(abrindoId, sizeof abrindoId, "%s", can.it.id);
  legacytube_tocar_ponto(&can.it, (double)pos);
  can.quer = 0; can.pediuEm = agora ? agora : 1u; can.doInicio = 0;
}

static void canEntrar(void) {
  int primeira = !can.n;
  canVista = 1; pag.aberta = 0; menuAberto = 0; focoInicial = 0;
  ctlSair(); faixaFechar();
  canPed = 0;
  canMontar();
  canMostrar();
  can.rol = (float)can.sel; can.ov = 1.0f;
  // Um video do LegacyTube no canto (ou ja abrindo) entra na tela como esta.
  if (legacytube_tocando() && player_mini_ativo()) {
    can.it = *legacytube_item_atual(); can.idx = -1; can.quer = can.espera = 0; can.doInicio = 0;
    can.ini = (long long)time(NULL) - (long long)video_pos();
    return;
  }
  if (!primeira && can.it.id[0] && can.espera) return;
  canSintonizar(can.sel, -1, 0u);
  if (canOutroEmUso() || legacytube_abrindo()) { can.quer = 0; can.espera = 1; }
}
static void canSair(void) { ctlSair(); faixaFechar(); canVista = 0; can.quer = 0; canPed = 0; }
// O LegacyTube abriu: um dia novo para as listas.
static void canZerar(void) {
  canEsquecer();
  memset(&can, 0, sizeof can);
  can.idx = can.forca = -1;
}

// --- a cada quadro -------------------------------------------------------------------------
typedef struct { float e, W, H, x0, xd, topo, hBt; int ret, mv; GfxRect box; float yInfo, yFaixa, hFaixa; GfxRect prev; float gx, gy, passo, lh, ppm, nomeW; } CanGeo;
static CanGeo canGeo(void) {
  CanGeo g;
  memset(&g, 0, sizeof g);
  g.ret = retrato(); g.mv = movel();
  g.e = pagEsc(); g.W = NV_TELA_W / g.e; g.H = NV_TELA_H / g.e;
  g.hBt = fminf(ALVO_MIN / g.e, 84.0f);
  g.x0 = g.ret ? 26.0f : g.mv ? (g.e > 1.5f ? 54.0f : 28.0f) : 64.0f;
  g.xd = g.W - g.x0;
  g.topo = g.ret ? (NV_CHROME_TOP + 8.0f) / g.e : g.mv ? 16.0f : 32.0f;
  g.box = (GfxRect){ 0.0f, 0.0f, g.W, g.H };
  if (g.ret) {
    float h = g.W * 9.0f / 16.0f, y = g.topo + g.hBt + 108.0f;
    if (can.inteira) g.box = (GfxRect){ 0.0f, y, g.W, h };
    else { float w = g.H * 16.0f / 9.0f; g.box = (GfxRect){ (g.W - w) * 0.5f, 0.0f, w, g.H }; }
    if (ctlEmPeOn()) g.box = (GfxRect){ 0.0f, g.topo, g.W, h };   // the page of the controls: the picture on top
    g.hFaixa = 92.0f; g.yFaixa = g.H - 64.0f - g.hFaixa;
  } else {
    int baixo = g.H < 700.0f;
    g.hFaixa = baixo ? 84.0f : 96.0f;
    g.yFaixa = g.H - g.hFaixa - (g.mv ? (baixo ? 18.0f : 26.0f) : 60.0f);
    g.yInfo = g.yFaixa - (g.mv ? (baixo ? 144.0f : 164.0f) : 200.0f);
  }
  // A programacao.
  if (g.ret) {
    g.prev = (GfxRect){ 0.0f, g.topo + g.hBt + 14.0f, g.W, g.W * 9.0f / 16.0f };
    g.gx = g.x0; g.nomeW = 0.0f; g.gy = g.prev.y + g.prev.h + 54.0f; g.lh = 92.0f; g.passo = 146.0f; g.ppm = 9.0f;
  } else if (g.mv) {
    float ph = g.H < 700.0f ? 150.0f : 232.0f;
    g.prev = (GfxRect){ g.xd - ph * 16.0f / 9.0f, 16.0f, ph * 16.0f / 9.0f, ph };
    g.nomeW = 190.0f; g.gx = g.x0 + g.nomeW + 14.0f; g.gy = g.prev.y + ph + 52.0f; g.lh = 88.0f; g.passo = 98.0f; g.ppm = 12.0f;
  } else {
    g.prev = (GfxRect){ 1240.0f, 40.0f, 616.0f, 300.0f };
    g.nomeW = 256.0f; g.gx = 334.0f; g.gy = 384.0f; g.lh = 118.0f; g.passo = 132.0f; g.ppm = 16.0f;
  }
  return g;
}
static void canArmar(int sim) {
  CanGeo g = canGeo();
  GfxRect b = canVista == 2 ? g.prev : g.box;
  player_pagina_caixa(sim, b.x * g.e, b.y * g.e, b.w * g.e, b.h * g.e);
}

static void canPasso(float dt, Uint32 agora) {
  char id[24];
  CanLista *l;
  int livre = !menuAberto && !teclado_aberto() && !contaModal && !coberta && !player_aberto();
  if (can.subs != impressaoSubs(legacytube_bib())) canMontar();
  canArmar(!coberta);
  l = canLista(can.sel, agora);
  if (l && l->est == LT_PRONTO) {
    ltda_aplicar(l->v, l->n, ajustes_lt_dearrow_titulos(), ajustes_lt_dearrow_capas());
    if (!can.it.id[0]) {
      LtcnProg p;
      if (can.forca >= 0 && can.forca < l->n) canEscolher(l, can.forca, (long long)time(NULL), 1);
      else if (ltcanais_em(l->dur, l->n, l->dia, l->chave, (long long)time(NULL), &p)) {
        int sem = l->v[p.idx].duracao <= 0;   // unknown length: never into the middle of it
        canEscolher(l, p.idx, sem ? (long long)time(NULL) : p.ini, sem);
      }
      can.forca = -1;
      canMostrar();
    }
  }
  // O FIM do video: o proximo do canal, do comeco. O id ja trocado (a pessoa mudou de canal) nao conta.
  if (legacytube_terminou(id, sizeof id) && !strcmp(id, can.it.id) && !can.quer && !legacytube_abrindo()) {
    can.pediuEm = 0;
    if (ajustes_lt_autoplay()) canProximo(1);
    else { can.espera = 1; can.doInicio = 1; canMostrar(); }
  }
  if (!coberta && !player_aberto()) {
    // O do canto volta para a tela; outro video que comecou aqui (o menu do player) passa a ser o da tela.
    if (player_mini_video_ativo() && !player_mini_pagina_ativo() && !player_so_audio_ativo() && noAr(&can.it)) player_para_pagina();
    if (player_mini_pagina_ativo() && legacytube_tocando() && legacytube_item_atual()->id[0] && !noAr(&can.it) && !can.quer && !can.pediuEm) {
      can.it = *legacytube_item_atual(); can.idx = -1; can.espera = 0; canMostrar();
    }
  }
  if (noAr(&can.it)) {
    can.espera = 0;
    if (video_pronto()) {
      can.pediuEm = 0; can.falhas = 0;
      if (!can.quer) can.ini = (long long)time(NULL) - (long long)video_pos();
    }
  } else if (can.pediuEm && !legacytube_abrindo() && idadeMs(agora, can.pediuEm) > 1500u && !player_aberto()) {
    // Nao abriu (o aviso ja saiu na ilha): o proximo, algumas vezes; depois espera a pessoa.
    can.pediuEm = 0;
    if (++can.falhas < CAN_FALHAS && ajustes_lt_autoplay()) canProximo(1);
    else { can.espera = 1; canMostrar(); }
  }
  // Parou por outro motivo (fechado no player, "Parar" ao sair da tela): espera a pessoa.
  { static Uint32 paradoEm;
    if (!can.it.id[0] || can.quer || can.espera || can.pediuEm || coberta || noAr(&can.it) || legacytube_abrindo() || player_aberto()) paradoEm = 0;
    else if (!paradoEm) paradoEm = agora ? agora : 1u;
    else if (agora - paradoEm > 1200u) { can.espera = 1; canMostrar(); } }
  if (can.quer && livre && can.it.id[0] && (Sint32)(agora - can.querEm) >= 0) canTocar(agora);
  // Os controles somem com o video andando; parado, abrindo ou com um menu eles ficam.
  if (can.ovAte && (!livre || !noAr(&can.it) || !player_tocando_agora() || canVista == 2)) can.ovAte = (agora + CAN_OV_MS) | 1u;
  if (can.ovAte && (Sint32)(agora - can.ovAte) >= 0) can.ovAte = 0;
  ctlPasso(dt, agora);
  if (!player_aberto()) faixaPasso(dt, agora);
  if (faixaSegura()) can.ovAte = 0;
  can.ov = aproxima(can.ov, can.ovAte ? 1.0f : 0.0f, dt * 0.7f);
  if (can.ov > 0.995f) can.ov = 1.0f;
  if (can.ov < 0.005f) can.ov = 0.0f;
#ifdef NV_TOUCH_UI
  if (!toquerol_livre(&toqCanL))
#endif
    can.rol = aproxima(can.rol, (float)can.sel, dt);
  if (canVista == 2) {
    CanGeo g = canGeo();
    float vis = (g.H - g.gy) / g.passo, alvo = can.gRol, mx = fmaxf(0.0f, (float)can.n - vis + 0.15f);
    long long base = (long long)time(NULL) / 1800 * 1800;
    float larg = (g.W - g.gx) / g.ppm, ax = can.gX, m = (float)(can.gt - base) / 60.0f;
    if (!can.gLivre) {
      if ((float)can.gl < alvo) alvo = (float)can.gl;
      else if ((float)can.gl + 1.0f > alvo + vis) alvo = (float)can.gl + 1.0f - vis;
      if (alvo > mx) alvo = mx;
      can.gRol = aproxima(can.gRol, alvo, dt);
      if (m > ax + larg * 0.72f) ax = m - larg * 0.40f;
      else if (m < ax + larg * 0.08f) ax = m - larg * 0.30f;
      if (ax < 0.0f) ax = 0.0f;
      can.gX = aproxima(can.gX, ax, dt);
    }
  }
}

// --- os programas de um canal, como a tela os mostra -----------------------------------------
// O canal escolhido segue o que toca DE VERDADE (a pessoa pode ter voltado ao comeco); os outros, a
// grade do dia.
static long canDurAtual(void) {
  double d = noAr(&can.it) && video_pronto() ? video_duracao() : 0.0;
  return d > 1.0 ? (long)d : can.it.duracao;
}
// "Channel · 12:34"; the length only when it is known (a feed may not say it, a live has none).
static void canCanalDur(long du, char *t, size_t n) {
  char d[24] = "";
  if (du > 0) tempoTxt((double)du, d, sizeof d);
  snprintf(t, n, "%s%s%s", can.it.canal, can.it.canal[0] && d[0] ? " \xc2\xb7 " : "", d);
}
static int canProgs(int ch, const CanLista *l, long long de, long long ate, LtcnProg *p, int max) {
  int k;
  if (!l || l->est != LT_PRONTO) return 0;
  if (ch == can.sel && can.idx >= 0 && can.idx < l->n && !strcmp(l->v[can.idx].id, can.it.id)) {
    long d = canDurAtual();
    k = 0;
    if (can.ini > de && max > 1) {   // o que passou antes dele nesta vista
      int a = (can.idx + l->n - 1) % l->n;
      p[k++] = (LtcnProg){ a, can.ini - l->dur[a], can.ini };
    }
    return k + ltcanais_segue(l->dur, l->n, can.idx, can.ini, d, ate, p + k, max - k);
  }
  return ltcanais_janela(l->dur, l->n, l->dia, l->chave, de, ate, p, max);
}
static int canProgEm(int ch, const CanLista *l, long long t, LtcnProg *o) {
  LtcnProg p[32];
  int n = canProgs(ch, l, (long long)time(NULL) / 1800 * 1800, t + 1, p, 32);
  for (int i = 0; i < n; i++) if (t >= p[i].ini && t < p[i].fim) { *o = p[i]; return 1; }
  if (!n) return 0;
  *o = p[n - 1];
  return 1;
}

// --- o menu do OK ---------------------------------------------------------------------------
static void canMenu(void) {
  static const int ordem[] = { AC_C_PAUSA, AC_C_GUIA, AC_C_PLAYER, AC_C_PAGINA, AC_C_VIDEO, AC_YOUTUBE, AC_SMARTTUBE, AC_C_INICIO, AC_C_BUSCA, AC_C_BIB, AC_C_AJUSTES, AC_C_CONTA };
  menuDaPagina = menuRecusado = 0; menuN = 0; menuFoco = 0; menuAberto = 1;
  memset(&menuItem, 0, sizeof menuItem);
  if (can.it.id[0]) menuItem = can.it;
  else snprintf(menuItem.titulo, sizeof menuItem.titulo, "%s", canNome(can.sel));
  for (size_t i = 0; i < sizeof ordem / sizeof ordem[0]; i++) {
    int a = ordem[i];
    if (!can.it.id[0] && (a == AC_C_PAUSA || a == AC_C_PAGINA || a == AC_C_VIDEO || a == AC_YOUTUBE || a == AC_SMARTTUBE)) continue;
    if (a == AC_SMARTTUBE && !legacytube_abrir_smarttube(NULL)) continue;
    if (a == AC_C_PLAYER && (faixaSegura() || !(noAr(&can.it) && player_mini_pagina_ativo()))) continue;
    menuAcoes[menuN++] = a;
  }
}
static const char *canAcaoRotulo(int ac) {
  switch (ac) {
    case AC_C_PAUSA: return !(noAr(&can.it) && player_mini_pagina_ativo()) ? i18n("Assistir") : player_tocando_agora() ? i18n("Pausar") : i18n("Continuar");
    case AC_C_GUIA: return i18n("Programação");
    case AC_C_PLAYER: return i18n("Controles do player");
    case AC_C_PAGINA: return i18n("Página do vídeo");
    case AC_C_VIDEO: return i18n("Mais opções");
    case AC_C_INICIO: return i18n("Início");
    case AC_C_BUSCA: return i18n("Buscar");
    case AC_C_BIB: return i18n("Biblioteca");
    case AC_C_AJUSTES: return i18n("Ajustes do LegacyTube");
    default: return i18n("Perfil e YouTube");
  }
}
static const char *canAcaoIcone(int ac) {
  switch (ac) {
    case AC_C_PAUSA: return noAr(&can.it) && player_mini_pagina_ativo() && player_tocando_agora() ? "aj_pause" : "aj_play";
    case AC_C_GUIA: return "aj_calendar-days";
    case AC_C_PLAYER: return "aj_sliders-horizontal";
    case AC_C_PAGINA: return "aj_info";
    case AC_C_VIDEO: return "aj_ellipsis";
    case AC_C_INICIO: return "aj_house";
    case AC_C_BUSCA: return "aj_search";
    case AC_C_BIB: return "aj_library";
    case AC_C_AJUSTES: return "aj_settings";
    default: return "aj_circle-user";
  }
}
static void canIrAba(int a) {
  canSair();
  aba = -1; irAba(a);
  irParaTopo();
  if (a == ABA_INICIO) focoInicial = 0;
}
static void canGuia(void) {
  canVista = 2; can.gl = can.sel; can.gt = (long long)time(NULL); can.gX = 0.0f; can.gLivre = 0;
  can.gRol = fmaxf(0.0f, (float)can.sel - 1.0f);
}
static void canAcao(int ac) {
  menuAberto = 0;
  if (ac != AC_C_PAUSA && ac != AC_C_VIDEO) { ctlSair(); faixaFechar(); }
  canMostrar();
  switch (ac) {
    case AC_C_PAUSA: canPausar(); break;
    case AC_C_GUIA: canGuia(); break;
    case AC_C_PLAYER: ctlEntrar(); break;   // its own controls, over the same picture (ltfaixa_ui.inc)
    case AC_C_PAGINA: { LtItem c = can.it; can.quer = 0; canVista = 1; focoRectEm = 0; abrirPagina(&c); break; }
    case AC_C_VIDEO: { LtItem c = can.it; abrirMenu(&c); break; }
    case AC_C_INICIO: canIrAba(ABA_INICIO); break;
    case AC_C_BUSCA: canIrAba(ABA_INICIO); abrirBusca(); break;
    case AC_C_BIB: canIrAba(ABA_BIBLIOTECA); break;
    case AC_C_AJUSTES: ajustes_pedir_abrir_modulo(3); break;
    default: abrirContaModal(); break;
  }
}
// "Nao mostrar este canal": as listas de novo, ja sem ele; se era o que tocava, o que esta no ar agora.
static void canBloqueou(const LtItem *it) {
  int toca = !strcmp(it->id, can.it.id);
  canEsquecer();
  if (toca) canSintonizar(can.sel, -1, 0u); else can.idx = -1;
}

// --- teclas -----------------------------------------------------------------------------------
static void canOk(void) {
  if (canVista == 2) {
    CanLista *l = canLista(can.gl, SDL_GetTicks());
    long long t = (long long)time(NULL);
    LtcnProg p;
    if (!canProgEm(can.gl, l, can.gt, &p)) return;
    canVista = 1;
    if (t >= p.ini && t < p.fim) {
      if (can.gl == can.sel && !can.espera) { canMostrar(); return; }
      canSintonizar(can.gl, -1, 0u);
    } else canSintonizar(can.gl, p.idx, 0u);
    return;
  }
  // A pilula do SponsorBlock e do OK, como na pagina do video.
  if (noAr(&can.it) && player_mini_pagina_ativo() && legacytube_player_ok()) { canMostrar(); return; }
  if (!canVisivel()) { canMostrar(); return; }
  if (can.espera) { canPausar(); return; }
  canMenu();
}
static void canGuiaAndar(int d) {
  long long agora = (long long)time(NULL), base = agora / 1800 * 1800;
  LtcnProg p;
  can.gLivre = 0;
  if (!canProgEm(can.gl, canLista(can.gl, SDL_GetTicks()), can.gt, &p)) return;
  if (d > 0) { if (p.fim < base + 12 * 3600) can.gt = p.fim + 1; }
  else if (p.ini > agora) can.gt = p.ini - 1 > agora ? p.ini - 1 : agora;
}
static void canEvento(SDL_Keycode k) {
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER, volta = k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE;
#ifdef NV_TOUCH_UI
  if (!ok) { toquerol_limpar(&toqCanL); toquerol_limpar(&toqCanV); toquerol_limpar(&toqCanH); }
#endif
  if (ok) { canOk(); return; }
  if (canVista == 2) {
    if (volta) { canVista = 1; canMostrar(); }
    else if (k == SDLK_UP || k == SDLK_DOWN) {
      int n = can.gl + (k == SDLK_UP ? -1 : 1);
      can.gLivre = 0;
      if (n >= 0 && n < can.n) can.gl = n;
    }
    else if (k == SDLK_LEFT) canGuiaAndar(-1);
    else if (k == SDLK_RIGHT) canGuiaAndar(1);
    return;
  }
  // VOLTAR: como nas abas, o menu do app (o video segue; ao trocar de tela, "Ao sair de um video").
  if (volta) { sair = 1; return; }
  switch (k) {
    case SDLK_UP: canZap(-1); break;
    case SDLK_DOWN: canZap(1); break;
    case SDLK_RIGHT: canProximo(0); break;
    case SDLK_LEFT: canAnterior(); break;
    default: break;
  }
}

// --- toque ------------------------------------------------------------------------------------
enum { CT_TELA, CT_VOLTAR, CT_BUSCA, CT_GUIA, CT_MENU, CT_PAUSA, CT_COMECO, CT_PROXIMO, CT_INTEIRA, CT_CANAL, CT_FAIXA, CT_PROG, CT_PULAR, CT_NADA };
static void toqueCan(int q, int i) {
  if (!canNaTela() || !toqueLivre() || contaModal) return;
  switch (q) {
    case CT_TELA: if (canVisivel()) { if (noAr(&can.it) && player_tocando_agora()) can.ovAte = 0; else if (can.espera) canPausar(); } else canMostrar(); break;
    case CT_VOLTAR: if (canVista == 2) { canVista = 1; canMostrar(); } else sair = 1; break;
    case CT_BUSCA: canAcao(AC_C_BUSCA); break;
    case CT_GUIA: canGuia(); break;
    case CT_MENU: canMenu(); break;
    case CT_PAUSA: canPausar(); break;
    case CT_COMECO: canDoComeco(); break;
    case CT_PROXIMO: canProximo(0); break;
    case CT_INTEIRA: can.inteira = !can.inteira; canMostrar(); break;
    case CT_CANAL:
      if (canVista == 2) { canVista = 1; if (i == can.sel) { canMostrar(); break; } }
      else if (i == can.sel) { canMostrar(); break; }
      canSintonizar(i, -1, 0u); break;
    case CT_FAIXA: { // um programa da faixa: ele, do comeco (o 0 e o que ja toca)
      CanLista *l = canLista(can.sel, SDL_GetTicks());
      if (i <= 0 || !l || l->est != LT_PRONTO || can.idx < 0) canMostrar();
      else canSintonizar(can.sel, (can.idx + i) % l->n, 0u);
      break; }
    case CT_PULAR: legacytube_player_ok(); canMostrar(); break;
    default: break;
  }
}
static void toqueCanProg(int ch, int minuto) {
  if (canVista != 2 || !canNaTela() || !toqueLivre() || contaModal) return;
  can.gl = ch; can.gt = (long long)time(NULL) / 1800 * 1800 + (long long)minuto * 60 + 30;
  { long long t = (long long)time(NULL); if (can.gt < t) can.gt = t; }
  can.gLivre = 1;
  canOk();
}
#ifdef NV_TOUCH_UI
// Arrastar: na lista, rola; na programacao, rola as linhas ou o tempo; no resto da tela, troca de canal.
static int toqueCanRolar(const PonteiroRolagem *e) {
  if (canVista == 2) {
    if (e->fase == PONT_ROL_INICIO) { int r = toquerol_evento(&toqCanV, e) || toquerol_evento(&toqCanH, e); if (r) can.gLivre = 1; return r; }
    return toqCanV.livre && toqCanV.eixoY == e->eixoY ? toquerol_evento(&toqCanV, e) : toquerol_evento(&toqCanH, e);
  }
  if (e->fase == PONT_ROL_INICIO) {
    canArrastando = 0; canArrasto = 0.0f;
    if (canVisivel() && toquerol_evento(&toqCanL, e)) { canMostrar(); return 1; }
    if (!e->eixoY) return 0;
    canArrastando = 1;
    return 1;
  }
  if (!canArrastando) { canMostrar(); return toquerol_evento(&toqCanL, e); }
  if (e->fase == PONT_ROL_MOVER) canArrasto += e->delta;
  else if (e->fase == PONT_ROL_SOLTAR || e->fase == PONT_ROL_FIM) {
    float mn = 0.06f * NV_TELA_H;
    if (canArrasto < -mn) canZap(1); else if (canArrasto > mn) canZap(-1);
    canArrasto = 0.0f;
  } else if (e->fase == PONT_ROL_INERCIA) return 0;
  else canArrasto = 0.0f;
  return 1;
}
#endif

// --- desenho ------------------------------------------------------------------------------------
#define CAN_BRANCO 243, 242, 239, 255
static float ctlLegenda(const CanGeo *g, float y);   // ltfaixa_ui.inc
static void ctlEmPe(const CanGeo *g);
static void ctlDesenhar(const CanGeo *g);
// Vidro por cima do video: o plano dele nao passa pela GPU, entao nao ha o que desfocar.
static void canVidro(GfxRect r, float raio, float a) {
  float k = raio / r.h;
  gfx_cor(r, k, 0.055f, 0.063f, 0.09f, 0.58f * a);
  gfx_anel(r, k, 1.5f, 1.0f, 1.0f, 1.0f, 0.16f * a);
}
static float canTxt(TxtEstilo e, const char *s, float x, float y, float w, float a) {
  TxtLinha l = txt_linha_corta_cru(e, s, CAN_BRANCO, w);
  txt_desenhar_alpha(l, x, y, a);
  return (float)l.w;
}
static void canDisco(float x, float y, float d, const char *ic, int cod) {
  GfxRect r = { x, y, d, d };
  float g = d * 0.40f;
  canVidro(r, d * 0.5f, 1.0f);
  gfx_icone((GfxRect){ r.x + (d - g) * 0.5f, r.y + (d - g) * 0.5f, g, g }, ic, 1, 1, 1, 1.0f);
  if (toqueLivre()) alvoToque(r, NULL, toqueCan, cod, 0);
}
static void canArte(const LtItem *it, GfxRect r, float a) {
  float asp = 0.0f;
  GLuint t = heroiTex(it, &asp);
  if (t) gfx_arte_cover(r, t, asp > 0.0f ? asp : 16.0f / 9.0f, 0.0f, 0, a);
}
// O filme do programa em faixa: arte escurecida, o titulo e a hora por cima.
static void canPrograma(GfxRect r, const LtItem *it, const char *sub, int mini, float prog, int foco) {
  float rp = 24.0f, k = rp / r.h, ar, ag, ab, tx = r.x + 16.0f, tw;
  TxtEstilo e1 = mini ? TXT_G23B : TXT_G22M, e2 = TXT_G18R;
  if (r.w < 6.0f) return;
  if (mini) {
    canVidro(r, rp, 1.0f);
    if (prog > 0.0f) {
      GfxRect f = r;
      ajustes_acento(&ar, &ag, &ab);
      f.w = fmaxf(r.w * fminf(prog, 1.0f), 2.0f * rp);
      gfx_cor(f, k, ar, ag, ab, 0.34f);
    }
    if (r.w > 190.0f) {
      GfxRect th = { r.x + 12.0f, r.y + 12.0f, (r.h - 24.0f) * 16.0f / 9.0f, r.h - 24.0f };
      arte(th, it->capa, CARD_W, 0.0f, 12.0f / th.h, 0, NULL);
      tx = th.x + th.w + 16.0f;
    }
  } else {
    arte(r, it->capa, CARD_W, 0.0f, k, 0, NULL);
    gfx_cor(r, k, 0.03f, 0.035f, 0.05f, foco ? 0.40f : 0.58f);
    gfx_anel(r, k, 1.5f, 1, 1, 1, 0.14f);
  }
  if (foco) gfx_anel_fora(r, k, 3.0f, 4.0f, 1, 1, 1, 0.95f);
  // O programa que comecou antes da vista escreve o nome onde a vista comeca.
  tw = r.x + r.w - 14.0f - tx;
  if (tw < 44.0f) return;
  { TxtLinha a = txt_linha_corta_cru(e1, it->titulo, CAN_BRANCO, tw), b = txt_linha_corta_cru(e2, sub, CAN_BRANCO, tw);
    float y = r.y + (r.h - a.h - b.h - 4.0f) * 0.5f;
    txt_desenhar(a, tx, y);
    txt_desenhar_alpha(b, tx, y + a.h + 4.0f, 0.74f); }
}
static void canFoto(GfxRect r, int ch, float a) {
  const CanCh *c = &canCh[ch];
  float k = 10.0f / r.h;
  if (c->tipo == CN_CANAL && c->sub < legacytube_bib()->nSubs) {
    const LtbCanal *s = &legacytube_bib()->subs[c->sub];
    GfxRect d = { r.x + (r.w - r.h) * 0.5f, r.y, r.h, r.h };
    discoFoto(d, s->avatar, s->nome, a);
    return;
  }
  { const LtItem *it = NULL;   // um assunto: a capa do que passa agora, se a lista ja esta na memoria
    if (ch == can.sel && can.it.id[0]) it = &can.it;
    else for (int i = 0; i < CAN_CACHE; i++) if (canCache[i] && canCache[i]->chave == c->chave && canCache[i]->est == LT_PRONTO) {
      LtcnProg p;
      if (ltcanais_em(canCache[i]->dur, canCache[i]->n, canCache[i]->dia, c->chave, (long long)time(NULL), &p)) it = &canCache[i]->v[p.idx];
    }
    if (it) { arte(r, it->capa, CARD_W, 0.0f, k, 0, NULL); return; } }
  gfx_cor(r, k, 1, 1, 1, 0.12f);
  { const char *ic = c->tipo == CN_VOCE ? "aj_sparkles" : c->tipo == CN_SUBS ? "aj_list-video"
                   : c->slot == LT_SLOT_K0 + LT_K_MUSICA ? "aj_music" : c->slot == LT_SLOT_K0 + LT_K_GAMES ? "aj_gamepad-2"
                   : c->slot == LT_SLOT_K0 + LT_K_PODCASTS ? "aj_mic" : c->slot == LT_SLOT_K0 + LT_K_FILMES ? "aj_film"
                   : c->slot == LT_SLOT_T0 + LT_T_NOTICIAS ? "aj_newspaper" : "aj_trophy";
    float g = r.h * 0.5f;
    gfx_icone((GfxRect){ r.x + (r.w - g) * 0.5f, r.y + (r.h - g) * 0.5f, g, g }, ic, 1, 1, 1, 0.85f * a); }
}
// "comecou ha 11 minutos". O tempo de verdade: da posicao do video.
static void canHaQuanto(char *d, size_t n, int curto) {
  int m = (int)(((long long)time(NULL) - can.ini) / 60);
  if (m < 1) snprintf(d, n, "%s", i18n("começou agora"));
  else if (curto) snprintf(d, n, i18n("no ar há %d min"), m);
  else snprintf(d, n, m == 1 ? i18n("começou há %d minuto") : i18n("começou há %d minutos"), m);
}

static void canDesenharLista(const CanGeo *g, float y0, float y1) {
  float lh = g->mv ? 74.0f : 84.0f, lf = g->mv ? 92.0f : 116.0f, w = g->mv ? fminf(470.0f, g->W * 0.46f) : 560.0f;
  int vis = (int)((y1 - y0 - lf) / lh) + 1, antes = vis > 4 ? 2 : vis > 2 ? 1 : 0;
  float r0;
  if (vis < 1) return;
  r0 = anim_clamp(can.rol - (float)antes, 0.0f, fmaxf(0.0f, (float)(can.n - vis)));
  gfx_recorte(0.0f, y0, g->W, y1 - y0);
  for (int i = (int)r0 - 1; i < can.n && i <= (int)r0 + vis + 1; i++) {
    float f, y, h;
    char num[8];
    GfxRect ln;
    if (i < 0) continue;
    f = i == can.sel ? 1.0f : 0.0f;
    h = f > 0.0f ? lf - 6.0f : lh - 6.0f;
    y = y0 + ((float)i - r0) * lh + (i > can.sel ? lf - lh : 0.0f);
    // Acima da vista o escolhido ja nao empurra os outros.
    if ((float)can.sel < r0) y -= (lf - lh) * fminf(1.0f, r0 - (float)can.sel);
    if (y + h > y1 + 6.0f || y + h < y0) continue;   // embaixo, nada pela metade
    ln = (GfxRect){ g->x0, y, w, h };
    snprintf(num, sizeof num, "%02d", i + 1);
    if (f > 0.0f) {
      GfxRect th = { ln.x + (g->mv ? 92.0f : 128.0f), y + (h - (g->mv ? 54.0f : 66.0f)) * 0.5f, g->mv ? 88.0f : 104.0f, g->mv ? 54.0f : 66.0f };
      TxtLinha a = txt_linha_cru(g->mv ? TXT_V3_NOME : TXT_AJ_NUM64, num, CAN_BRANCO), b;
      b = txt_linha_corta_cru(g->mv ? TXT_G28B : TXT_PAPEL_T34B, canNome(i), CAN_BRANCO, ln.x + w - (th.x + th.w + 42.0f));
      gfx_cor(ln, 26.0f / h, 1, 1, 1, 0.20f);
      gfx_anel(ln, 26.0f / h, 1.5f, 1, 1, 1, 0.34f);
      txt_desenhar(a, ln.x + 22.0f, y + (h - a.h) * 0.5f);
      canFoto(th, i, 1.0f);
      txt_desenhar(b, th.x + th.w + 22.0f, y + (h - b.h) * 0.5f);
    } else {
      GfxRect th = { ln.x + (g->mv ? 92.0f : 128.0f), y + (h - 44.0f) * 0.5f, 72.0f, 44.0f };
      TxtLinha a = txt_linha_cru(g->mv ? TXT_G28B : TXT_LOG_T34, num, CAN_BRANCO), b;
      b = txt_linha_corta_cru(TXT_G26B, canNome(i), CAN_BRANCO, ln.x + w - (th.x + th.w + 42.0f));
      txt_desenhar_alpha(a, ln.x + 22.0f, y + (h - a.h) * 0.5f, 0.78f);
      canFoto(th, i, 0.9f);
      txt_desenhar_alpha(b, th.x + th.w + 22.0f, y + (h - b.h) * 0.5f, 0.78f);
    }
    if (toqueLivre()) ponteiro_alvo_faixa(ln.x, y, w, h, y0, y1, NULL, toqueCan, CT_CANAL, i);
  }
  gfx_sem_recorte();
#ifdef NV_TOUCH_UI
  { static float px;   // a rolagem do dedo e em pontos; a lista, em linhas
    float mx = fmaxf(0.0f, (float)(can.n - vis)) * lh;
    if (toquerol_livre(&toqCanL)) can.rol = px / lh + (float)antes; else px = r0 * lh;
    toquerol_vincular(&toqCanL, (GfxRect){ 0.0f, y0, g->x0 + w, y1 - y0 }, gfx_escala(), 0.0f, mx, 1, &px); }
#endif
}

static void canDica(float xd, float y, const char *rot, const char *t1, const char *t2) {
  const char *v[2] = { t2, t1 };
  float d = 46.0f, x = xd;
  TxtLinha l;
  for (int i = 0; i < 2; i++) {
    GfxRect r;
    if (!v[i]) continue;
    x -= d;
    r = (GfxRect){ x, y, d, d };
    canVidro(r, d * 0.5f, 1.0f);
    if (!strncmp(v[i], "aj_", 3)) gfx_icone((GfxRect){ x + 12.0f, y + 12.0f, 22.0f, 22.0f }, v[i], 1, 1, 1, 0.95f);
    else { l = txt_linha_cru(TXT_G18M, v[i], CAN_BRANCO); txt_desenhar(l, x + (d - l.w) * 0.5f, y + (d - l.h) * 0.5f); }
    x -= 10.0f;
  }
  l = txt_linha_corta_cru(TXT_G22M, rot, CAN_BRANCO, 330.0f);
  txt_desenhar_alpha(l, x - 6.0f - l.w, y + (d - l.h) * 0.5f, 0.82f);
}

// O cabecalho do toque: voltar, a marca, buscar, a programacao e o menu.
static void canTopoToque(const CanGeo *g, int guia) {
  float d = g->hBt, x = guia ? (g->ret ? g->xd : g->prev.x - 14.0f) : ilha_limite_dir(g->topo, g->topo + d, 14.0f, g->xd), xm = g->x0 + d + 14.0f;
  canDisco(g->x0, g->topo, d, "aj_chevron-left", CT_VOLTAR);
  x -= d; canDisco(x, g->topo, d, "aj_ellipsis", CT_MENU);
  if (!guia) { x -= d + 10.0f; canDisco(x, g->topo, d, "aj_calendar-days", CT_GUIA); }
  x -= d + 10.0f; canDisco(x, g->topo, d, "aj_search", CT_BUSCA);
  if (!guia) {
    int nome = xm + larguraMarca(1) + 14.0f <= x;
    if (xm + larguraMarca(nome) + 8.0f <= x) desenharMarca(xm, g->topo + d * 0.5f, nome);
  }
}

// O programa em palavras: a pilula "No ar agora", o titulo e "canal · duracao". Devolve o y do fim.
static void canInfo(const CanGeo *g, float x, float y, float w) {
  int peq = g->mv && g->H < 700.0f;
  TxtEstilo et = !g->mv ? TXT_AJ_NUM64 : peq ? TXT_LOG_N44 : TXT_G52B;
  char t[200];
  float ar, ag, ab;
  TxtLinha l;
  if (!can.it.id[0]) {
    CanLista *c = canLista(can.sel, agoraQuadro);
    l = txt_linha_corta(TXT_PAPEL_T34B, c && c->est == LT_ERRO ? "Este canal não tem vídeos para passar agora" : "Montando a programação…", CAN_BRANCO, w);
    txt_desenhar(l, x, y + 60.0f);
    return;
  }
  ajustes_acento_marca(&ar, &ag, &ab);
  l = txt_linha_cru(TXT_G20B, can.espera ? i18n("Assistir") : i18n("No ar agora"), CAN_BRANCO);
  { float h = peq ? 36.0f : 42.0f;
    GfxRect p = { x, y, l.w + 56.0f, h };
    canVidro(p, h * 0.5f, 1.0f);
    if (can.espera) gfx_icone((GfxRect){ x + 16.0f, y + h * 0.5f - 8.0f, 16.0f, 16.0f }, "aj_play", ar, ag, ab, 1.0f);
    else gfx_cor((GfxRect){ x + 18.0f, y + h * 0.5f - 5.0f, 10.0f, 10.0f }, 0.5f, ar, ag, ab, 1.0f);
    txt_desenhar(l, x + 38.0f, y + (h - l.h) * 0.5f);
    if (can.espera && toqueLivre()) alvoToque(p, NULL, toqueCan, CT_PAUSA, 0);
    canHaQuanto(t, sizeof t, 0);
    if (!can.espera) { l = txt_linha_corta_cru(TXT_G22M, t, CAN_BRANCO, w - p.w - 16.0f); txt_desenhar_alpha(l, x + p.w + 16.0f, y + (h - l.h) * 0.5f, 0.78f); }
    y += h + (peq ? 4.0f : 8.0f); }
  l = txt_linha_corta_cru(et, can.it.titulo, CAN_BRANCO, w);
  txt_desenhar(l, x, y);
  y += l.h + (peq ? 0.0f : 4.0f);
  canCanalDur(canDurAtual(), t, sizeof t);
  canTxt(g->mv ? TXT_G22M : TXT_V2_26, t, x, y, w, 0.80f);
}

static void canFaixa(const CanGeo *g) {
  CanLista *l = canLista(can.sel, agoraQuadro);
  LtcnProg p[8];
  long long t = (long long)time(NULL);
  int n = canProgs(can.sel, l, can.ini, can.ini + 24 * 3600, p, 8);
  float x = g->x0, k = g->mv ? 9.0f : 12.0f;
  if (!can.it.id[0]) n = 0;
  if (!n && can.it.id[0]) { p[0] = (LtcnProg){ -1, can.ini, can.ini + canDurAtual() }; n = 1; }
  for (int i = 0; i < n && x < g->W; i++) {
    const LtItem *it = p[i].idx < 0 ? &can.it : &l->v[p[i].idx];
    char h[24], s[80];
    float w = anim_clamp((float)(p[i].fim - p[i].ini) / 60.0f * k, g->mv ? 270.0f : 320.0f, g->mv ? 460.0f : 620.0f);
    GfxRect r = { x, g->yFaixa, w, g->hFaixa };
    canHora(i ? p[i].ini : p[i].fim, h, sizeof h);
    if (!i) snprintf(s, sizeof s, i18n("agora, até %s"), h); else snprintf(s, sizeof s, "%s", h);
    canPrograma(r, it, s, 1, i ? 0.0f : (float)(t - p[i].ini) / (float)(p[i].fim - p[i].ini > 0 ? p[i].fim - p[i].ini : 1), 0);
    if (toqueLivre()) alvoToque(r, NULL, toqueCan, CT_FAIXA, i);
    x += w + 12.0f;
  }
}

static void canPilulaPular(float x, float y) {
  char rot[200], tx[260];
  const char *ic, *dica;
  TxtLinha l;
  GfxRect p;
  if (!noAr(&can.it) || !player_mini_pagina_ativo() || !legacytube_pilula(rot, sizeof rot, &ic, &dica)) return;
  snprintf(tx, sizeof tx, "%s%s%s", rot, dica ? "  \xc2\xb7  " : "", dica ? dica : "");
  l = txt_linha_corta_cru(TXT_CAPTION, tx, CAN_BRANCO, 520.0f);
  p = (GfxRect){ x, y, l.w + 78.0f, 54.0f };
  plrui_botao_repouso_video(p, 1.0f);
  gfx_icone((GfxRect){ p.x + 20.0f, p.y + 15.0f, 24.0f, 24.0f }, ic, 1, 1, 1, 1.0f);
  txt_desenhar(l, p.x + 54.0f, p.y + (p.h - l.h) * 0.5f);
  if (toqueLivre()) alvoToque(p, NULL, toqueCan, CT_PULAR, 0);
}
static void canLegenda(GfxRect c, float yBase) {
  char leg[600], li[400];
  TxtEstilo est = movel() ? TXT_CAPTION : TXT_PAPEL_T34;
  float lh = movel() ? 32.0f : 48.0f, lw = c.w * (movel() ? 0.86f : 0.7f), y;
  int n;
  if (!noAr(&can.it) || !player_texto_legenda_nativa(leg, sizeof leg) || !leg[0]) return;
  n = lttexto_linhas(est, leg, lw);
  if (n > LEG_LINHAS) n = LEG_LINHAS;
  y = yBase - (float)n * lh;
  for (int i = 0; i < n; i++, y += lh) {
    TxtLinha l;
    if (!lttexto_linha(est, leg, lw, i, li, sizeof li)) continue;
    l = txt_linha_cru(est, li, 255, 255, 255, 255);
    gfx_cor((GfxRect){ c.x + (c.w - l.w) * 0.5f - 12.0f, y, l.w + 24.0f, lh }, 0.18f, 0, 0, 0, 0.62f);
    txt_desenhar(l, c.x + (c.w - l.w) * 0.5f, y + (lh - l.h) * 0.5f);
  }
}

// O video (o furo para o plano dele) ou, enquanto ele nao vem, a capa. 1 = ha imagem.
static int canImagem(GfxRect r, float raio) {
  int toca = noAr(&can.it) && player_mini_pagina_ativo() && !can.quer && video_pronto() && !player_janela_animando(NULL, NULL, NULL, NULL);
  if (toca) { if (raio > 0.0f) gfx_furo_raio(r, raio / r.h); else gfx_furo(r); return 1; }
  if (can.it.id[0]) {
    if (raio > 0.0f) arte(r, can.it.capa, CARD_W * 2.0f, 0.0f, raio / r.h, 0, NULL);
    else canArte(&can.it, r, 1.0f);
  }
  if (can.it.id[0] ? !can.espera : 1) {
    CanLista *l = canLista(can.sel, agoraQuadro);
    if (can.it.id[0] || !l || l->est != LT_ERRO) plrui_anel(r.x + r.w * 0.5f, r.y + r.h * 0.5f, fminf(80.0f, r.h * 0.3f), 0, agoraQuadro, 1.0f);
  }
  return 0;
}

static void canEmPe(const CanGeo *g) {
  float x = g->x0, w = g->W - 2.0f * x, y, yr, h, tl = 42.0f;
  char num[8], t[200], hs[24];
  CanLista *l = canLista(can.sel, agoraQuadro);
  LtcnProg p[3];
  int n = can.it.id[0] ? canProgs(can.sel, l, can.ini, can.ini + 24 * 3600, p, 3) : 0, linhas;
  float bt = g->hBt;
  canTopoToque(g, 0);
  // Encher a tela ou a imagem inteira.
  { const char *rot = can.inteira ? i18n("Preencher a tela") : i18n("Imagem inteira");
    TxtLinha a = txt_linha_corta_cru(TXT_G22M, rot, CAN_BRANCO, 300.0f);
    GfxRect r = { x, g->topo + bt + 16.0f, a.w + 74.0f, 54.0f };
    canVidro(r, 27.0f, 1.0f);
    gfx_icone((GfxRect){ r.x + 20.0f, r.y + 15.0f, 24.0f, 24.0f }, can.inteira ? "aj_maximize" : "aj_scan", 1, 1, 1, 1.0f);
    txt_desenhar(a, r.x + 54.0f, r.y + (r.h - a.h) * 0.5f);
    if (toqueLivre()) alvoToque(r, NULL, toqueCan, CT_INTEIRA, 0); }
  // De baixo para cima: a dica, o proximo, a barra, a meta, o titulo e o canal.
  { TxtLinha a = txt_linha_corta(TXT_G20M, "Deslize para cima ou para baixo para mudar de canal", CAN_BRANCO, w);
    txt_desenhar_alpha(a, (g->W - a.w) * 0.5f, g->H - 46.0f, 0.62f); }
  y = g->yFaixa;
  { float cx = x + 2.0f * (bt + 10.0f), pausado = noAr(&can.it) && player_mini_pagina_ativo() && player_tocando_agora();
    GfxRect r = { cx, y, x + w - cx, g->hFaixa };
    float yb = y + (g->hFaixa - bt) * 0.5f;
    canDisco(x, yb, bt, pausado ? "aj_pause" : "aj_play", CT_PAUSA);
    canDisco(x + bt + 10.0f, yb, bt, "aj_rotate-ccw", CT_COMECO);
    canVidro(r, 24.0f, 1.0f);
    if (n > 1) {
      const LtItem *it = &l->v[p[1].idx];
      GfxRect th = { r.x + 12.0f, r.y + 14.0f, 114.0f, 64.0f };
      float tx = th.x + th.w + 14.0f, tw = r.x + r.w - 54.0f - tx;
      TxtLinha a;
      arte(th, it->capa, CARD_W, 0.0f, 12.0f / th.h, 0, NULL);
      canHora(p[1].ini, hs, sizeof hs);
      snprintf(t, sizeof t, i18n("A seguir, às %s"), hs);
      canTxt(TXT_G18R, t, tx, r.y + 18.0f, tw, 0.76f);
      a = txt_linha_corta_cru(TXT_G21B, it->titulo, CAN_BRANCO, tw);
      txt_desenhar(a, tx, r.y + 46.0f);
      gfx_icone((GfxRect){ r.x + r.w - 44.0f, r.y + r.h * 0.5f - 14.0f, 28.0f, 28.0f }, "aj_skip-forward", 1, 1, 1, 0.95f);
      if (toqueLivre()) alvoToque(r, NULL, toqueCan, CT_PROXIMO, 0);
    } }
  y -= 28.0f;
  { long du = canDurAtual();
    double f = du > 0 && can.it.id[0] ? (double)((long long)time(NULL) - can.ini) / (double)du : 0.0;
    plrui_barra(x, y, w, (float)anim_clamp((float)f, 0.0f, 1.0f), 0.0f, 0, NULL, 0, 1.0f);
    y -= 42.0f;
    if (can.it.id[0]) {
      canCanalDur(du, t, sizeof t);
      canTxt(TXT_G22M, t, x, y, w, 0.80f);
    } }
  if (can.it.id[0]) {
    linhas = lttexto_linhas(TXT_PAPEL_T34B, can.it.titulo, w);
    if (linhas > 2) linhas = 2;
    y -= (float)linhas * tl + 6.0f;
    txt_bloco_corta_cru(TXT_PAPEL_T34B, can.it.titulo, 243, 242, 239, x, y, w, tl, 1.0f, 2);
  } else {
    y -= 2.0f * tl;
    txt_bloco_corta(TXT_PAPEL_T34B, l && l->est == LT_ERRO ? "Este canal não tem vídeos para passar agora" : "Montando a programação…", 243, 242, 239, x, y, w, tl, 1.0f, 2);
  }
  snprintf(num, sizeof num, "%02d", can.sel + 1);
  { TxtLinha a = txt_linha_cru(TXT_AJ_NUM64, num, CAN_BRANCO);
    float nx = x + a.w + 18.0f;
    y -= a.h + 10.0f;
    txt_desenhar(a, x, y);
    canTxt(TXT_G30B, canNome(can.sel), nx, y + 10.0f, x + w - nx, 1.0f);
    if (can.it.id[0]) { canHaQuanto(t, sizeof t, 1); canTxt(TXT_G20M, can.espera ? i18n("Assistir") : t, nx, y + 48.0f, x + w - nx, 0.78f); } }
  canPilulaPular(x, y - 72.0f);
  // Os numeros, a direita: um toque e o canal.
  h = 73.0f; yr = g->topo + bt + 86.0f + (can.inteira ? g->W * 9.0f / 16.0f : 0.0f);
  { int vis = (int)((y - 24.0f - yr - 20.0f) / h), i0;
    if (vis > 6) vis = 6;
    if (vis > can.n) vis = can.n;
    if (vis > 1) {
      GfxRect r = { g->W - x - 70.0f, 0.0f, 70.0f, (float)vis * h + 20.0f };
      r.y = yr + (y - 24.0f - yr - r.h) * 0.5f;
      i0 = can.sel - vis / 2;
      if (i0 > can.n - vis) i0 = can.n - vis;
      if (i0 < 0) i0 = 0;
      canVidro(r, 35.0f, 1.0f);
      for (int i = 0; i < vis; i++) {
        GfxRect c = { r.x, r.y + 10.0f + (float)i * h, r.w, h };
        TxtLinha a;
        snprintf(num, sizeof num, "%02d", i0 + i + 1);
        a = txt_linha_cru(i0 + i == can.sel ? TXT_V3_NOME : TXT_G26B, num, CAN_BRANCO);
        txt_desenhar_alpha(a, c.x + (c.w - a.w) * 0.5f, c.y + (c.h - a.h) * 0.5f, i0 + i == can.sel ? 1.0f : 0.66f);
        if (toqueLivre()) ponteiro_alvo(c.x, c.y, c.w, c.h, NULL, toqueCan, CT_CANAL, i0 + i);
      }
    } }
}

static void canDesenharNoAr(const CanGeo *g) {
  float ov = can.ov, grupo = gfx_opacidade_grupo;
  GfxRect tela = { 0.0f, 0.0f, g->W, g->H }, im = g->ret && can.inteira ? g->box : tela;
  int video = canImagem(im, 0.0f);
  float yBase = ov > 0.5f && !(g->ret && can.inteira) ? (g->ret ? g->H * 0.5f : g->yInfo - 20.0f) : im.y + im.h - 40.0f;
  if (toqueLivre()) ponteiro_alvo(0.0f, 0.0f, g->W, g->H, NULL, toqueCan, CT_TELA, 0);
#ifdef NV_TOUCH_UI
  if (toqueLivre()) ponteiro_rolagem(toqueCanRolar);
#endif
  if (video) canLegenda(im, ctlLegenda(g, yBase));
  if (ov <= 0.01f && ctlNaTela()) return;   // drawn over it: ctlDesenhar
  if (ov <= 0.01f) { canPilulaPular(g->x0, g->H - (g->ret ? 160.0f : 130.0f)); return; }
  gfx_opacidade_grupo = grupo * ov;
  // Os veus: so as faixas com texto (e nenhum da esquerda na GPU fraca, onde a lista tem o vidro dela).
  if (g->ret) {
    gfx_veu_css((GfxRect){ 0.0f, 0.0f, g->W, 260.0f }, 1, 0.0f, 1.0f, 0.55f);
    gfx_veu_css((GfxRect){ 0.0f, g->H * 0.46f, g->W, g->H * 0.54f + 1.0f }, 0, 0.0f, 1.0f, 0.88f);
    canEmPe(g);
    gfx_opacidade_grupo = grupo;
    return;
  }
  // On the weak GPU a narrower one: a flat box cost less, but its edge was seen over the video.
  if (canFraca()) gfx_veu_css((GfxRect){ 0.0f, 0.0f, g->W * 0.42f, g->H }, 2, 0.0f, 1.0f, 0.62f);
  else gfx_veu_css((GfxRect){ 0.0f, 0.0f, g->W * 0.55f, g->H }, 2, 0.0f, 1.0f, 0.72f);
  gfx_veu_css((GfxRect){ 0.0f, g->yInfo - 120.0f, g->W, g->H - g->yInfo + 121.0f }, 0, 0.0f, 1.0f, 0.86f);
  if (g->mv) canTopoToque(g, 0); else desenharMarca(g->x0, NV_CHROME_TOP + NV_CHROME_H * 0.5f, 1);
  canDesenharLista(g, g->mv ? g->topo + g->hBt + 12.0f : 134.0f, g->yInfo - 14.0f);
  if (g->mv) {
    float d = g->hBt, x = g->xd - 3.0f * d - 20.0f, y = g->yFaixa - d - 16.0f;
    int toca = noAr(&can.it) && player_mini_pagina_ativo() && player_tocando_agora();
    canInfo(g, g->x0, g->yInfo, x - g->x0 - 24.0f);
    canDisco(x, y, d, toca ? "aj_pause" : "aj_play", CT_PAUSA);
    canDisco(x + d + 10.0f, y, d, "aj_rotate-ccw", CT_COMECO);
    canDisco(x + 2.0f * (d + 10.0f), y, d, "aj_skip-forward", CT_PROXIMO);
  } else {
    float y = g->yInfo - 12.0f;
    canInfo(g, g->x0, g->yInfo, g->W - 2.0f * g->x0 - 440.0f);
    canDica(g->xd, y, can.espera ? i18n("Assistir") : i18n("Opções"), "OK", NULL);
    canDica(g->xd, y + 52.0f, i18n("Canal"), "aj_chevron-up", "aj_chevron-down");
    canDica(g->xd, y + 104.0f, i18n(canVoltaAoComeco() ? "Do começo" : "Anterior"), "aj_chevron-left", NULL);
    canDica(g->xd, y + 156.0f, i18n("Próximo vídeo"), "aj_chevron-right", NULL);
  }
  canFaixa(g);
  gfx_opacidade_grupo = grupo;
  canPilulaPular(g->mv ? g->W * 0.5f : 700.0f, g->yInfo - 78.0f);
}

static void canDesenharGuia(const CanGeo *g) {
  long long t = (long long)time(NULL), base = t / 1800 * 1800, de;
  float x0 = g->gx, larg = g->W - x0, yT = g->gy - 34.0f, ar, ag, ab, xn, rp = g->ret ? 0.0f : 26.0f;
  char s[160], h[24];
  LtcnProg foco = { -1, 0, 0 };
  ajustes_acento(&ar, &ag, &ab);
  // A luz do acento no alto, sem camada de tela inteira.
  if (!canFraca()) gfx_luz_canto((GfxRect){ 0.0f, 0.0f, g->W, g->gy }, 0.0f, g->W * 0.3f, 0.0f, g->W * 0.55f, ar, ag, ab, 0.16f);
  canImagem(g->prev, rp);
  { GfxRect v = { g->prev.x, g->prev.y + g->prev.h * 0.45f, g->prev.w, g->prev.h * 0.55f };
    float px = g->prev.x + 24.0f, pw = g->prev.w - 48.0f;
    if (g->ret) gfx_veu_css(v, 0, 0.0f, 1.0f, 0.8f); else gfx_veu_base(g->prev, rp / g->prev.h, 0.5f, 0.75f);
    if (can.it.id[0]) {
      canTxt(TXT_G26B, can.it.titulo, px, g->prev.y + g->prev.h - 78.0f, pw, 1.0f);
      snprintf(s, sizeof s, "%02d %s \xc2\xb7 %s", can.sel + 1, canNome(can.sel), i18n("No ar agora"));
      canTxt(TXT_G20M, s, px, g->prev.y + g->prev.h - 42.0f, pw, 0.80f);
    }
    if (toqueLivre()) alvoToque(g->prev, NULL, toqueCan, CT_CANAL, can.sel); }
  if (g->mv) canTopoToque(g, 1);
  { float tx = g->mv ? g->x0 + g->hBt + 18.0f : g->x0, ty = g->mv ? g->topo : 52.0f;
    // No toque, os botoes do cabecalho ficam a direita: o titulo cabe antes deles (em pe) ou da previa.
    float fim = g->ret ? g->xd - 2.0f * (g->hBt + 10.0f) - 8.0f : g->prev.x - 30.0f;
    if (g->mv && !g->ret) { ty = g->topo + g->hBt + 14.0f; tx = g->x0; }
    { TxtEstilo e = !g->mv ? TXT_V2_TIT : g->ret ? TXT_G28B : TXT_V3_NOME;
      const char *tit = i18n("Hoje nos seus canais");
      TxtLinha l;
      if ((float)txt_largura_cru(e, tit) > fim - tx) tit = i18n("Programação");   // em pe, entre os botoes
      l = txt_linha_corta_cru(e, tit, CAN_BRANCO, fim - tx);
      txt_desenhar(l, tx, g->ret ? ty + (g->hBt - l.h) * 0.5f : ty);
      if (!g->ret && g->H >= 700.0f)
        txt_bloco_corta(g->mv ? TXT_G22M : TXT_V2_26, "Feito com as suas inscrições. Nada para escolher, é só assistir.", 243, 242, 239, tx, ty + l.h + 10.0f, fim - tx, 34.0f, 0.72f, 2); } }
  // As horas, de meia em meia.
  de = base + (long long)(can.gX * 60.0f);
#define CAN_X(T) (x0 + (float)((T) - de) / 60.0f * g->ppm)
  gfx_recorte(x0 - 6.0f, yT - 12.0f, larg + 6.0f, 50.0f);
  for (long long q = de / 1800 * 1800; CAN_X(q) < g->W; q += 1800) {
    TxtLinha l;
    canHora(q, h, sizeof h);
    l = txt_linha_cru(TXT_G22M, h, CAN_BRANCO);
    // A hora que a marca de agora cobriria nao aparece.
    if (fabsf(CAN_X(q) + (float)l.w * 0.5f - CAN_X(t)) > (float)l.w * 0.5f + 52.0f) txt_desenhar_alpha(l, CAN_X(q), yT - l.h * 0.5f, 0.78f);
  }
  gfx_sem_recorte();
  // Os canais.
  gfx_recorte(0.0f, g->gy - 10.0f, g->W, g->H - g->gy + 10.0f);
  for (int i = (int)can.gRol; i < can.n; i++) {
    float y = g->gy + ((float)i - can.gRol) * g->passo, yl = y + (g->ret ? 42.0f : 0.0f);
    CanLista *l;
    LtcnProg p[40];
    int n;
    if (y > g->H) break;
    snprintf(h, sizeof h, "%02d", i + 1);
    if (g->ret) {
      TxtLinha a = txt_linha_cru(TXT_G26B, h, CAN_BRANCO);
      txt_desenhar(a, g->x0, y + 2.0f);
      canTxt(TXT_G22M, canNome(i), g->x0 + a.w + 14.0f, y + 5.0f, g->W - 2.0f * g->x0 - a.w - 14.0f, 0.9f);
    } else {
      TxtLinha a = txt_linha_cru(g->mv ? TXT_G30B : TXT_V2_NUM, h, CAN_BRANCO);
      float nx = g->x0 + (g->mv ? 54.0f : 86.0f), nw = g->x0 + g->nomeW - nx;
      int li = lttexto_linhas(TXT_G22M, canNome(i), nw);
      txt_desenhar(a, g->x0, yl + (g->lh - a.h) * 0.5f);
      if (li > 2) li = 2;
      txt_bloco_corta_cru(TXT_G22M, canNome(i), 243, 242, 239, nx, yl + (g->lh - (float)li * 28.0f) * 0.5f, nw, 28.0f, 0.92f, 2);
    }
    if (toqueLivre()) alvoToque((GfxRect){ g->x0, g->ret ? y : yl, g->ret ? g->W * 0.6f : g->nomeW, g->ret ? 40.0f : g->lh }, NULL, toqueCan, CT_CANAL, i);
    l = canLista(i, agoraQuadro);
    if (!l || l->est != LT_PRONTO) {
      GfxRect r = { x0, yl, larg, g->lh };
      if (l && l->est == LT_ERRO) {
        TxtLinha a = txt_linha_corta(TXT_G22M, "Este canal não tem vídeos para passar agora", CAN_BRANCO, larg - 48.0f);
        gfx_cor((GfxRect){ r.x, r.y, r.w - g->x0, r.h }, 22.0f / r.h, 1, 1, 1, 0.06f);
        txt_desenhar_alpha(a, x0 + 24.0f, yl + (g->lh - a.h) * 0.5f, 0.6f);
      } else gfx_esqueleto(r, 22.0f / r.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 0.75f);
      if (i == can.gl && !g->mv) gfx_anel_fora((GfxRect){ r.x, r.y, r.w - g->x0, r.h }, 22.0f / r.h, 3.0f, 4.0f, 1, 1, 1, 0.95f);
      continue;
    }
    gfx_recorte(x0 - 8.0f, g->gy - 10.0f, larg + 8.0f, g->H - g->gy + 10.0f);
    n = canProgs(i, l, de, de + (long long)(larg / g->ppm * 60.0f) + 60, p, 40);
    if (i == can.gl && !g->mv && canProgEm(i, l, can.gt, &foco)) { }
    for (int k = 0; k < n; k++) {
      float a = fmaxf(CAN_X(p[k].ini), x0), b = CAN_X(p[k].fim) - 8.0f;
      GfxRect r = { a, yl, b - a, g->lh };
      if (b <= x0 + 4.0f) continue;
      canPrograma(r, &l->v[p[k].idx], l->v[p[k].idx].canal, 0, 0.0f, i == can.gl && !g->mv && foco.idx == p[k].idx && foco.fim == p[k].fim);
      if (toqueLivre()) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, g->gy, g->H, NULL, toqueCanProg, i, (int)((p[k].ini > base ? p[k].ini - base : 0) / 60));
    }
    gfx_recorte(0.0f, g->gy - 10.0f, g->W, g->H - g->gy + 10.0f);
  }
  gfx_sem_recorte();
  // Agora.
  xn = CAN_X(t);
  if (xn >= x0 - 2.0f && xn < g->W) {
    TxtLinha l;
    canHora(t, h, sizeof h);
    l = txt_linha_cru(TXT_G20B, h, 0x12, 0x13, 0x16, 255);
    // Em pe os nomes ficam entre as linhas: a marca so passa pelos programas.
    if (!g->ret) gfx_cor((GfxRect){ xn - 1.5f, yT, 3.0f, g->H - yT }, 0.0f, 1, 1, 1, 0.92f);
    else for (int i = (int)can.gRol; i < can.n; i++) {
      float y = g->gy + ((float)i - can.gRol) * g->passo + 42.0f, a = fmaxf(y, g->gy);
      if (y > g->H) break;
      gfx_cor((GfxRect){ xn - 1.5f, a, 3.0f, fmaxf(0.0f, y + g->lh - a) }, 0.0f, 1, 1, 1, 0.92f);
    }
    { GfxRect r = { xn - l.w * 0.5f - 16.0f, yT - 17.0f, l.w + 32.0f, 34.0f };
      gfx_cor(r, 0.5f, 1, 1, 1, 1.0f);
      txt_desenhar(l, r.x + 16.0f, yT - l.h * 0.5f); }
  }
#undef CAN_X
#ifdef NV_TOUCH_UI
  { static float py, px;
    float my = fmaxf(0.0f, (float)can.n * g->passo - (g->H - g->gy) + 20.0f);
    if (toquerol_livre(&toqCanV)) can.gRol = py / g->passo; else py = can.gRol * g->passo;
    if (toquerol_livre(&toqCanH)) can.gX = px / g->ppm; else px = can.gX * g->ppm;
    toquerol_vincular(&toqCanV, (GfxRect){ 0.0f, g->gy, g->W, g->H - g->gy }, gfx_escala(), 0.0f, my, 1, &py);
    toquerol_vincular(&toqCanH, (GfxRect){ x0, g->gy, larg, g->H - g->gy }, gfx_escala(), 0.0f, 10.0f * 60.0f * g->ppm, 0, &px);
    if (toqueLivre()) ponteiro_rolagem(toqueCanRolar); }
#endif
}

int legacytubeui_canais(void) { return canNaTela() && canVista == 1 && ctlNaTela() ? 2 : !canNaTela() ? teaCheio() : (canVista == 2 || can.ov <= 0.01f) && !menuAberto ? 2 : 1; }

static void canDesenhar(void) {
  CanGeo g = canGeo();
  float ant = gfx_escala(), x, y, w, h;
  gfx_escala_sair(g.e);
  if (canVista == 2) canDesenharGuia(&g);
  else if (ctlEmPeOn()) ctlEmPe(&g);
  else { canDesenharNoAr(&g); ctlDesenhar(&g); }
  gfx_escala_sair(ant);
  // A janela do video andando ate o lugar dela: o furo segue o degrau (px da tela).
  if (noAr(&can.it) && player_mini_pagina_ativo() && !can.quer && player_janela_animando(&x, &y, &w, &h)) gfx_furo((GfxRect){ x, y, w, h });
}
