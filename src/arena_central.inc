// CENTRAL DA PARTIDA (dono, 22/12/2026, mockups aprovados: "tudo da ESPN na
// Legacy Arena, sem abrir o app da ESPN"). Incluido no fim de jogosui.c, depois
// de arena_ui.inc (usa arDesenharEscudo, arPlacarPecas, arHoraCurta, arJogos).
//
// O painel de links de um jogo vira a central: abas no alto do painel (Links,
// Lances, Box score, Estatisticas, Informacoes, Destaques) e, na TV larga, a
// coluna da esquerda com escudos, placar, parciais, ultimo lance e, embaixo, o
// cartao "Agora tocando" ao lado do mini player (canto de baixo a ESQUERDA) ou
// "Pronto para assistir" com os botoes quando nada toca.
//
// Os dados vem do /summary da ESPN (ar_parse_partida em arena_texto.c), pedido
// pela copia da tela a cada 15 s ao vivo (arena_pedir_partida). Jogo sem par
// na ESPN (so dos addons): so a aba Links e a coluna antiga.
//
// DESEMPENHO (o painel ja foi 14 fps na TCL): nada de vidro; as luzes dos times
// sao duas gfx_luz_canto do tamanho da coluna, e somem com poucoEfeito(); cada
// aba desenha so as linhas visiveis.

#define MC_LINHA_H    64.0f
#define MC_BOX_H      50.0f
#define MC_EST_H      52.0f
#define MC_PIP_W     480.0f   // PLR_PIP_W do player.c: a largura do mini no canto

static const char *const MC_ROT[MC_N] = { "Links", "Lances", "Box score", "Estatísticas", "Informações", "Destaques", "Arremessos" };
// arena_quadra.inc: a aba dos arremessos (visual Estadio).
static int  mcTemQuadra(void);
static int  qdChips(char rot[][24]);
static int  qdChipLigado(int i);
static void qdAtivarChip(int i);
static int  qdTecla(SDL_Keycode k);
static void mcQuadra(GfxRect a, GfxRect clip);

static int mcEsc(void) { return ajustes_arena_esconder_placar(); }
static int mcTemLances(void) { return mc.nJog > 0; }
static int mcTemBox(void) { return mc.lado[0].nAtl > 0 || mc.lado[1].nAtl > 0; }
static int mcTemTimes(void) { return mc.nEst > 0 || mc.lado[0].nLid > 0; }
static int mcTemInfo(void) { return 1; }   // acoes (lembrete, seguir) sempre
static int mcTemVideos(void) { return 1; } // "Mais destaques no LegacyTube" sempre

// As abas que existem para este jogo, na ordem. Sem jogo da ESPN: so Links.
static int mcAbasVisiveis(int *v) {
  int n = 0;
  v[n++] = MC_LINKS;
  // Com o jogo da ESPN as abas aparecem ja na abertura (Informacoes e Destaques
  // sempre; as outras quando os dados chegam): a lista nao pula depois.
  if (!mcTem) return n;
  if (mcTemQuadra()) v[n++] = MC_QUADRA;
  if (mcTemLances()) v[n++] = MC_LANCES;
  if (mcTemBox()) v[n++] = MC_BOX;
  if (mcTemTimes()) v[n++] = MC_TIMES;
  if (mcTemInfo()) v[n++] = MC_INFO;
  if (mcTemVideos()) v[n++] = MC_VIDEOS;
  return n;
}
static int mcTemAbas(void) { int v[MC_N]; return mcAbasVisiveis(v) > 1; }
// A faixa de cima do painel (mockup): "CENTRAL DO JOGO · Ao vivo da ESPN" e
// as abas num trilho so.
static float mcAbasH(void) { return mcTemAbas() ? 44.0f + 16.0f + chipH() + 10.0f + 20.0f : 0.0f; }
// A aba pedida ainda nao existe (dados chegando): fica em Links ate ela surgir.
static int mcAbaValida(void) {
  int v[MC_N], n = mcAbasVisiveis(v);
  for (int i = 0; i < n; i++) if (v[i] == mcAba) return mcAba;
  return MC_LINKS;
}
static int mcPosAba(int aba) {
  int v[MC_N], n = mcAbasVisiveis(v);
  for (int i = 0; i < n; i++) if (v[i] == aba) return i;
  return 0;
}

// Abre a central para o jogo da ESPN `j` (NULL = so links), na aba `aba`.
static void mcDefinir(const ArJogo *j, int aba) {
  const ArLigaInfo *li = j ? ar_liga_info(j->ligaIdx) : NULL;
  // So a ESPN tem o /summary: TheSportsDB, API-Sports e o EPG PH ficam com Links.
  if (j && li && li->fonte == AR_FONTE_ESPN) {
    if (!mcTem || strcmp(mcJogo.id, j->id)) { mcVer = 0; memset(&mc, 0, sizeof mc); }
    mcJogo = *j; mcTem = 1;
  } else { mcTem = 0; mcVer = 0; }
  mcAba = aba; mcRolar = 0.0f; mcFoco = 0; mcFiltro = 0; mcLadoBox = 0; mcNoChip = 1; mcFocoVid = 0;
}

// Copia da tela (a cada 400 ms com o painel aberto): pede e copia o summary.
static void mcCopiar(void) {
  const ArLigaInfo *li;
  unsigned v;
  if (!mcTem || modo != MODO_JOGO) return;
  li = ar_liga_info(mcJogo.ligaIdx);
  if (!li || li->fonte != AR_FONTE_ESPN) return;
  { int k = arJogoPorId(mcJogo.id); if (k >= 0) mcJogo = arJogos[k]; }   // placar e relogio frescos
  arena_pedir_partida(mcJogo.ligaIdx, mcJogo.id);
  v = arena_partida_versao(mcJogo.id, &mcCarreg);
  if (v && v != mcVer && arena_partida_copiar(mcJogo.id, &mc)) {
    mcVer = v;
  }
}

// --- abas -------------------------------------------------------------------
static void mcRotuloAba(int aba, char *d, size_t n) {
  if (aba == MC_LINKS) {
    int nl = 0;
    for (int i = 0; i < nLinhas; i++) nl += linhas[i].tipo == JG_LINHA_LINK;
    if (nl) snprintf(d, n, "%s \xc2\xb7 %d", i18n(MC_ROT[aba]), nl);
    else snprintf(d, n, "%s", i18n(MC_ROT[aba]));
  } else if (aba == MC_VIDEOS && mc.nVid) snprintf(d, n, "%s \xc2\xb7 %d", i18n(MC_ROT[aba]), mc.nVid);
  else snprintf(d, n, "%s", i18n(MC_ROT[aba]));
}
static void ptAba(int a, int b) {
  (void)b;
  mcAba = a; coluna = -2; mcRolar = 0.0f; mcFoco = 0; mcNoChip = 1;
}
// As abas: um trilho arredondado com as pilulas dentro, a escolhida cheia na
// cor de destaque (mockup). Sem lugar: fonte menor, depois sem as contagens.
static void mcAbasDesenhar(float x, float y, float w, GfxRect clip) {
  int v[MC_N], n = mcAbasVisiveis(v), atual = mcAbaValida(), semConta = 0;
  float h = chipH(), pad = 16.0f, gap = 4.0f, tot = 0.0f, ar_, ag, ab, xx;
  TxtEstilo est = TXT_G18M;
  char rot[64], k[64];
  if (n <= 1) return;
  ajustes_acento(&ar_, &ag, &ab);
  idioma_maiusc(k, sizeof k, i18n("Central do jogo"));
  { TxtLinha tk = txt_linha(TXT_G16B, k, (int)(ar_ * 255), (int)(ag * 255), (int)(ab * 255), 255);
    txt_desenhar(tk, x, y + (44.0f - tk.h) * 0.5f);
    if (mcVer) { TxtLinha ts = txt_linha_corta(TXT_G16B, i18n("Ao vivo da ESPN · a cada 15 s"), 169, 182, 198, 255, w - tk.w - 18.0f);
                 txt_desenhar(ts, x + tk.w + 16.0f, y + (44.0f - ts.h) * 0.5f); } }
  y += 60.0f;
  for (int tent = celular() || estreita() ? -2 : 0; tent < 3; tent++) {   // touch: larger words when they fit
    est = tent == 2 ? TXT_G16B : tent == -2 ? TXT_G26B : tent == -1 ? TXT_CB_22B : TXT_G18M;
    pad = tent < 0 ? 18.0f : tent == 0 ? 16.0f : 12.0f;
    semConta = tent == 2;
    tot = 10.0f;
    for (int i = 0; i < n; i++) {
      if (semConta) snprintf(rot, sizeof rot, "%s", i18n(MC_ROT[v[i]])); else mcRotuloAba(v[i], rot, sizeof rot);
      tot += (float)txt_linha(est, rot, TX).w + pad * 2.0f + gap;
    }
    if (tot - gap <= w) break;
  }
  gfx_cor((GfxRect){ x, y, tot - gap < w ? tot - gap : w, h + 10.0f }, 0.5f, 1, 1, 1, 0.06f);
  xx = x + 5.0f;
  for (int i = 0; i < n; i++) {
    int sel = v[i] == atual, foco = coluna == -2 && sel;
    TxtLinha t;
    GfxRect r;
    if (semConta) snprintf(rot, sizeof rot, "%s", i18n(MC_ROT[v[i]])); else mcRotuloAba(v[i], rot, sizeof rot);
    t = sel ? txt_linha(est, rot, 255, 255, 255, 255) : txt_linha(est, rot, 221, 229, 238, 255);
    r = (GfxRect){ xx, y + 5.0f, (float)t.w + pad * 2.0f, h };
    if (r.x + r.w > x + w) break;
    if (sel) gfx_cor(r, 0.5f, ar_, ag, ab, foco ? 1.0f : 0.80f);
    if (foco) gfx_anel(r, 0.5f, 2.5f, 1, 1, 1, 0.9f);
    txt_desenhar(t, r.x + pad, r.y + (h - t.h) * 0.5f);
    if (!fechando) alvo(r, clip, NULL, ptAba, v[i], 0);
    xx += r.w + gap;
  }
}

// --- coluna da esquerda (TV larga) -------------------------------------------
// A cor do time, clareada quando escura demais para o fundo (Minnesota marinho
// sumia nas barras dos lances, TCL 22/12/2026).
static void mcCor(const char *hex, const char *nome, float *r, float *g, float *b) {
  float lum;
  arCorTime(hex, nome, r, g, b);
  lum = 0.2126f * *r + 0.7152f * *g + 0.0722f * *b;
  if (lum < 0.35f) {
    float k = (0.35f - lum) / 0.35f * 0.55f + 0.20f;
    *r += (1.0f - *r) * k; *g += (1.0f - *g) * k; *b += (1.0f - *b) * k;
  }
}
// O lado que lidera e por quanto: "Hornets na frente por 6".
static void mcLidera(char *d, size_t n, const char *plC, const char *plF, int estado) {
  int pc = atoi(plC), pf = atoi(plF);
  d[0] = 0;
  if (estado == AR_ST_AGENDADO || !plC[0] || !plF[0]) return;
  if (pc == pf) snprintf(d, n, "%s", i18n("Empatado"));
  else snprintf(d, n, i18n(estado == AR_ST_FIM ? "%s venceu por %d" : "%s na frente por %d"),
                pc > pf ? (mc.lado[0].curto[0] ? mc.lado[0].curto : mcJogo.casa) : (mc.lado[1].curto[0] ? mc.lado[1].curto : mcJogo.fora),
                pc > pf ? pc - pf : pf - pc);
}

// "Agora tocando" (mockup): equalizador, "Link N · nome", o addon, as pilulas
// (resolucao real, quadros/s medidos, quadros perdidos) e o pulo automatico.
static void mcCartaoTocando(GfxRect r) {
  const Stream *s = stream_item(stream_atual());
  const JgLinha *l = (mcTocVis >= 0 && mcTocVis < nVis) ? &linhas[vis[mcTocVis]] : NULL;
  VideoStats st;
  char a[48], b[48], c[48], tit[sizeof ((Stream *)0)->rotulo + 32], sub[96];
  float x = r.x + 26.0f, y = r.y + 24.0f, w = r.w - 52.0f, ar_, ag, ab;
  ajustes_acento(&ar_, &ag, &ab);
  gfx_cor(r, 30.0f / r.h, ar_, ag, ab, 0.07f);
  gfx_anel(r, 30.0f / r.h, 1.5f, ar_, ag, ab, 0.30f);
  { static const float hb[4] = { 12.0f, 22.0f, 16.0f, 8.0f };
    TxtLinha k = txt_linha(TXT_G16B, i18n("AGORA TOCANDO"), (int)(ar_ * 255), (int)(ag * 255), (int)(ab * 255), 255);
    for (int i = 0; i < 4; i++) {
      float hh = hb[i];
      if (!reduz()) hh *= 0.55f + 0.45f * (0.5f + 0.5f * sinf((float)agoraQ * 0.008f + (float)i * 1.7f));
      gfx_cor((GfxRect){ x + (float)i * 7.0f, y + 22.0f - hh, 4.0f, hh }, 0.5f, ar_, ag, ab, 1.0f);
    }
    txt_desenhar(k, x + 40.0f, y + 11.0f - k.h * 0.5f); }
  y += 40.0f;
  if (l) {
    char nl[24];
    snprintf(nl, sizeof nl, i18n("Link %d"), mcTocVis + 1);
    snprintf(tit, sizeof tit, "%s \xc2\xb7 %s", nl, l->rotulo);
    snprintf(sub, sizeof sub, "%s", l->addon);
  } else {
    snprintf(tit, sizeof tit, "%s", s && s->rotulo[0] ? s->rotulo : i18n("Link do jogo"));
    sub[0] = 0;
  }
  { char *q = strchr(tit, '\n'); if (q) *q = 0; }
  y += txt_bloco_corta_cru(TXT_G26B, tit, 244, 247, 251, x, y, w, 32.0f, 1.0f, 2) + 8.0f;
  if (sub[0]) { TxtLinha ts = txt_linha_corta_cru(TXT_G18M, sub, 169, 182, 198, 255, w); txt_desenhar(ts, x, y); y += ts.h + 12.0f; }
  video_stats_vazio(&st);
  video_estatisticas(&st);
  a[0] = b[0] = c[0] = 0;
  if (video_largura() > 0) snprintf(a, sizeof a, "%dx%d", video_largura(), video_altura());
  if (mcFps > 1.0f) snprintf(b, sizeof b, "%.2f fps", mcFps);
  if (st.quadros >= 0 && st.quadrosPerdidos >= 0) snprintf(c, sizeof c, i18n("%lld perdidos"), st.quadrosPerdidos);
  { const char *ch[3] = { a, b, c };
    float cx = x;
    for (int i = 0; i < 3; i++) {
      TxtLinha t;
      if (!ch[i][0]) continue;
      t = txt_linha_cru(TXT_G16B, ch[i], TX);
      if (cx + t.w + 24.0f > x + w) break;
      gfx_cor((GfxRect){ cx, y, t.w + 24.0f, 34.0f }, 0.5f, 1, 1, 1, 0.08f);
      txt_desenhar(t, cx + 12.0f, y + (34.0f - t.h) * 0.5f);
      cx += t.w + 32.0f;
    } }
  txt_bloco_corta(TXT_G16B, i18n("Se um link parar, o próximo da lista entra sozinho."), 169, 182, 198,
                  x, r.y + r.h - 70.0f, w, 22.0f, 1.0f, 2);
}

// "Pronto para assistir": nada toca ainda. Botoes: melhor link / escolher.
static void ptPronto(int a, int b) {
  (void)b;
  if (a == 0) {
    // O canal da IPTV casado com o jogo continua primeiro, como no modal antigo.
    if (arCentralCanal.valido && !strcmp(arCentralJogo.id, mcJogo.id)) arPedirCanal(&arCentralCanal);
    else { autoTocar = 1; autoDesde = 0; proximaCopia = 0; }
  } else { mcAba = MC_LINKS; coluna = nVis ? 1 : -1; }
}
// "Pronto para assistir" (mockup 8): o resumo dos links, os botoes e, a
// direita, onde passa na TV e a chance de vitoria.
static void mcCartaoPronto(GfxRect r, GfxRect clip) {
  float bh = botaoH(), cw = r.w >= 760.0f ? 300.0f : 0.0f;
  float x = r.x + 36.0f, y = r.y + 32.0f, w = r.w - 72.0f - (cw > 0.0f ? cw + 32.0f : 0.0f);
  float ar_, ag, ab;
  char t[96];
  int nl = 0, nAd = 0, best = -1;
  ajustes_acento(&ar_, &ag, &ab);
  gfx_cor(r, 30.0f / r.h, 1, 1, 1, 0.045f);
  gfx_anel(r, 30.0f / r.h, 1.5f, 1, 1, 1, 0.10f);
  for (int i = 0; i < nLinhas; i++) {
    int novo = 1;
    nl += linhas[i].tipo == JG_LINHA_LINK;
    for (int k = 0; k < i; k++) if (!strcmp(linhas[k].addon, linhas[i].addon)) { novo = 0; break; }
    nAd += novo;
  }
  for (int i = 0; i < nVis && best < 0; i++) if (linhas[vis[i]].tipo == JG_LINHA_LINK && !linhas[vis[i]].outro) best = vis[i];
  { TxtLinha k = txt_linha(TXT_G16B, i18n("PRONTO PARA ASSISTIR"), (int)(ar_ * 255), (int)(ag * 255), (int)(ab * 255), 255);
    txt_desenhar(k, x, y); y += k.h + 14.0f; }
  // Um link vem sempre de um addon so; varios links podem vir de um so addon.
  if (nl == 1) snprintf(t, sizeof t, "%s", i18n("1 link de 1 addon"));
  else if (nl && nAd == 1) snprintf(t, sizeof t, i18n("%d links de 1 addon"), nl);
  else if (nl) snprintf(t, sizeof t, i18n("%d links de %d addons"), nl, nAd);
  else snprintf(t, sizeof t, "%s", i18n("Buscando links…"));
  { TxtLinha tt = txt_linha_corta(TXT_G30B, t, TX, w); txt_desenhar(tt, x, y); y += tt.h + 12.0f; }
  if (best >= 0) {
    char m[300];
    snprintf(m, sizeof m, "%s: %s", i18n("Melhor para esta TV"), linhas[best].rotulo);
    txt_bloco_corta_cru(TXT_G18M, m, 169, 182, 198, x, y, w, 26.0f, 1.0f, 2);
  }
  { const char *r0 = i18n("Assistir · melhor link"), *r1 = i18n("Escolher link");
    float w0 = botao_largura(r0, NULL, 1), w1 = botao_largura(r1, NULL, 0), by = r.y + r.h - 32.0f - bh;
    if (x + w0 + 12.0f + w1 > x + w + 4.0f) w1 = 0.0f;   // estreito: so o principal
    botao_pilula((GfxRect){ x, by, w0, bh }, r0, "play", coluna == -3 && mcFocoPronto == 0 ? 1.0f : 0.0f, 1, 0, 1.0f);
    if (!fechando && nl) alvo((GfxRect){ x, by, w0, bh }, clip, NULL, ptPronto, 0, 0);
    if (w1 > 0.0f) {
      botao_pilula((GfxRect){ x + w0 + 12.0f, by, w1, bh }, r1, NULL, coluna == -3 && mcFocoPronto == 1 ? 1.0f : 0.0f, 0, 0, 1.0f);
      if (!fechando) alvo((GfxRect){ x + w0 + 12.0f, by, w1, bh }, clip, NULL, ptPronto, 1, 0);
    } }
  // A caixa da direita: NA TV e a chance de vitoria.
  if (cw > 0.0f) {
    GfxRect c = { r.x + r.w - 36.0f - cw, r.y + 28.0f, cw, r.h - 56.0f };
    float yy = c.y + 20.0f, cx = c.x + 22.0f, ww = cw - 44.0f;
    char tv[sizeof mc.tv];
    gfx_cor(c, 22.0f / c.h, 0.02f, 0.03f, 0.05f, 0.5f);
    { TxtLinha tk = txt_linha(TXT_G14B, i18n("NA TV"), 169, 182, 198, 255); txt_desenhar(tk, cx, yy); yy += tk.h + 12.0f; }
    snprintf(tv, sizeof tv, "%s", mc.tv[0] ? mc.tv : mcJogo.emissoras);
    for (char *q = tv, *ini = tv; ini && *ini && yy < c.y + c.h - 120.0f; ) {
      char *f = strstr(q, " \xc2\xb7 "), *bar = strchr(q, '|');
      if (bar && (!f || bar < f)) { *bar = 0; q = bar + 1; }
      else if (f) { *f = 0; q = f + 4; }
      else q = NULL;
      { TxtLinha tl = txt_linha_corta_cru(TXT_G18M, ini, TX, ww); txt_desenhar(tl, cx, yy); yy += tl.h + 8.0f; }
      ini = q;
    }
    if ((mc.nWp > 0 || mcJogo.temChance) && !mcEsc()) {
      int pc = mc.nWp > 0 ? mc.wp[mc.nWp - 1] : mcJogo.chanceCasa;
      float r1, g1, b1, r2, g2, b2, by = c.y + c.h - 86.0f;
      char pa[32], pb[32];
      mcCor(mcJogo.casaCor, mcJogo.casa, &r1, &g1, &b1);
      mcCor(mcJogo.foraCor, mcJogo.fora, &r2, &g2, &b2);
      { TxtLinha tk = txt_linha(TXT_G14B, i18n("CHANCE DE VITÓRIA"), 169, 182, 198, 255); txt_desenhar(tk, cx, by); by += tk.h + 12.0f; }
      gfx_cor((GfxRect){ cx, by, ww * (float)pc / 100.0f, 8.0f }, 0.5f, r1, g1, b1, 1.0f);
      gfx_cor((GfxRect){ cx + ww * (float)pc / 100.0f, by, ww * (float)(100 - pc) / 100.0f, 8.0f }, 0.5f, r2, g2, b2, 1.0f);
      snprintf(pa, sizeof pa, "%s %d%%", mcJogo.casaSigla, pc);
      snprintf(pb, sizeof pb, "%s %d%%", mcJogo.foraSigla, 100 - pc);
      { TxtLinha ta = txt_linha_cru(TXT_G16B, pa, 201, 212, 225, 255), tb = txt_linha_cru(TXT_G16B, pb, 201, 212, 225, 255);
        txt_desenhar(ta, cx, by + 16.0f); txt_desenhar(tb, cx + ww - tb.w, by + 16.0f); }
    }
  }
}
static int mcProntoVisivel(void) {
  return mcTem && !(player_mini_ativo() && player_link_jogo()) && !player_aberto();
}

// A coluna inteira, nas posicoes do mockup (coluna de 1040 na tela de 1080):
// cabecalho 44, ao vivo 128, escudos 196, parciais 478, ultimo lance 610 e,
// embaixo, o cartao ao lado do mini (que o player desenha em pixels reais).
// 1 = desenhou (a coluna antiga nao entra).
static int mcColuna(float x, float w, float a, float dy) {
  float og = gfx_opacidade_grupo, H = NV_TELA_H, cx = x + w * 0.5f, s = gfx_escala();
  // O summary (15 s) e mais novo que o scoreboard (50 s): placar, estado e
  // relogio vem dele quando ja chegou (TCL: 113-118 contra 119 nos lances).
  int estado = mcVer ? mc.estado : mcJogo.estado;
  const char *plC = (mcVer && mc.lado[0].placar[0]) ? mc.lado[0].placar : mcJogo.casaPlacar;
  const char *plF = (mcVer && mc.lado[1].placar[0]) ? mc.lado[1].placar : mcJogo.foraPlacar;
  int esc = mcEsc(), agendado = estado == AR_ST_AGENDADO;
  char pc[20], pf[20], t[200];
  float ar_, ag, ab;
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  if (!mcTem || a <= 0.01f) return mcTem;
  if (s <= 0.01f) s = 1.0f;
  ajustes_acento(&ar_, &ag, &ab);
  gfx_opacidade_grupo = og * a;
  // As luzes dos times e o nome curto da liga bem grande e apagado atras.
  if (!poucoEfeito()) {
    float r, g, b;
    GfxRect col = { 0.0f, 0.0f, x + w + 64.0f, H };   // ate a borda do painel (sem a faixa escura no meio)
    mcCor(mcJogo.casaCor, mcJogo.casa, &r, &g, &b);
    gfx_luz_canto(col, 0.0f, col.w * 0.18f, H * 0.24f, col.w * 0.55f, r, g, b, 0.36f);
    mcCor(mcJogo.foraCor, mcJogo.fora, &r, &g, &b);
    gfx_luz_canto(col, 0.0f, col.w * 0.82f, H * 0.26f, col.w * 0.55f, r, g, b, 0.32f);
    { const ArLigaInfo *li = ar_liga_info(mcJogo.ligaIdx);
      if (li && li->nome && li->nome[0] && strlen(li->nome) <= 5 && !gfx_transformado()) {
        TxtLinha tl = txt_linha_cru(TXT_AJ_NUM110, li->nome, 255, 255, 255, 255);
        float k = 4.6f;   // ~500 px de altura, como no mockup
        gfx_transformar(x - 56.0f, H * 0.30f, k, 0.0f, 0.0f);
        txt_desenhar_alpha(tl, x - 56.0f, H * 0.30f, 0.035f);
        gfx_sem_transformar();
      } }
  }
  // Cabecalho: voltar, LEGACY ARENA, liga e local.
  { GfxRect bv = { x, 44.0f + dy, 44.0f, 44.0f };
    float xx = x + 60.0f;
    gfx_cor(bv, 0.5f, 1, 1, 1, 0.08f);
    gfx_icone((GfxRect){ bv.x + 11.0f, bv.y + 11.0f, 22.0f, 22.0f }, "aj_chevron-left", 0.953f, 0.949f, 0.937f, 0.95f);
    if (!fechando) alvo(bv, tela, NULL, ptFechar, 0, 0);
    { TxtLinha tl = txt_linha(TXT_G18M, "LEGACY ARENA", (int)(ar_ * 255), (int)(ag * 255), (int)(ab * 255), 255);
      txt_desenhar(tl, xx, bv.y + (44.0f - tl.h) * 0.5f); xx += tl.w + 18.0f; }
    snprintf(t, sizeof t, "%s%s%s", mcJogo.liga, (mc.local[0] || mcJogo.estadio[0]) ? " \xc2\xb7 " : "", mc.local[0] ? mc.local : mcJogo.estadio);
    { TxtLinha tl = txt_linha_corta_cru(TXT_G18M, t, 169, 182, 198, 255, x + w - xx); txt_desenhar(tl, xx, bv.y + (44.0f - tl.h) * 0.5f); } }
  // AO VIVO + relogio (o texto da ESPN, sem traducao: "Final" nao e chave).
  { float xx = x, yy = 128.0f + dy;
    if (estado == AR_ST_VIVO) {
      TxtLinha tv = txt_linha(TXT_G18M, i18n("AO VIVO"), 255, 255, 255, 255);
      gfx_cor((GfxRect){ xx, yy, tv.w + 50.0f, 40.0f }, 0.5f, VIVO_R, VIVO_G, VIVO_B, 1.0f);
      gfx_cor((GfxRect){ xx + 16.0f, yy + 15.0f, 10.0f, 10.0f }, 0.5f, 1, 1, 1, 1.0f);
      txt_desenhar(tv, xx + 34.0f, yy + (40.0f - tv.h) * 0.5f);
      xx += tv.w + 64.0f;
    }
    if (agendado) arHoraCurta(mcJogo.inicio, t, sizeof t);
    else snprintf(t, sizeof t, "%s", mc.relogio[0] ? mc.relogio : mcJogo.relogio);
    { TxtLinha tr = agendado ? txt_linha(TXT_G23B, t, TX) : txt_linha_cru(TXT_G23B, t, TX);
      txt_desenhar(tr, xx, yy + (40.0f - tr.h) * 0.5f); } }
  // Escudos (150, com o brilho da cor do time), nomes, recordes e o placar.
  { float d = 150.0f, c1 = x + w / 6.0f, c3 = x + w * 5.0f / 6.0f, yc = 196.0f + dy + d * 0.5f;
    for (int sd = 0; sd < 2; sd++) {
      float r, g, b, cc = sd ? c3 : c1;
      const char *nm = sd ? (mc.lado[1].curto[0] ? mc.lado[1].curto : mcJogo.fora) : (mc.lado[0].curto[0] ? mc.lado[0].curto : mcJogo.casa);
      if (sd) mcCor(mcJogo.foraCor, mcJogo.fora, &r, &g, &b); else mcCor(mcJogo.casaCor, mcJogo.casa, &r, &g, &b);
      if (!gfx_efeitos_minimos())
        gfx_rect((GfxRect){ cc - d * 0.5f - 10.0f, yc - d * 0.5f + 14.0f, d + 20.0f, d + 20.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, r, g, b, 0.45f);
      if (sd) arDesenharEscudo(c3, yc, d, mcJogo.fora, mcJogo.foraSigla, mcJogo.foraLogo, mcJogo.foraCor);
      else arDesenharEscudo(c1, yc, d, mcJogo.casa, mcJogo.casaSigla, mcJogo.casaLogo, mcJogo.casaCor);
      { TxtLinha tn = txt_linha_corta_cru(TXT_G28B, nm, TX, w / 3.0f - 16.0f);
        txt_desenhar(tn, cc - tn.w * 0.5f, yc + d * 0.5f + 16.0f);
        if (mc.lado[sd].recorde[0]) {
          TxtLinha tr = txt_linha_cru(TXT_G18M, mc.lado[sd].recorde, 169, 182, 198, 255);
          txt_desenhar(tr, cc - tr.w * 0.5f, yc + d * 0.5f + 16.0f + tn.h + 6.0f);
        } }
    }
    if (agendado) {
      TxtLinha tv = txt_linha(TXT_AJ_TIT28, "vs", TX);
      txt_desenhar_alpha(tv, cx - tv.w * 0.5f, yc - tv.h * 0.5f, 0.6f);
    } else {
      ar_mascarar_placar(esc, plC, pc, sizeof pc);
      ar_mascarar_placar(esc, plF, pf, sizeof pf);
      arPlacarPecas(TXT_LOG_COD, pc, pf, cx, yc - 10.0f, 1.0f, 1, NULL);
      if (!esc) {
        mcLidera(t, sizeof t, plC, plF, estado);
        if (t[0]) { TxtLinha tl = txt_linha_corta(TXT_G18M, t, 169, 182, 198, 255, w / 3.0f); txt_desenhar(tl, cx - tl.w * 0.5f, yc + 50.0f); }
      }
    } }
  // Parciais por periodo: o quadro de 620 do mockup, o periodo atual na cor de destaque.
  if (!esc && (mc.lado[0].nPer || mc.lado[1].nPer)) {
    int np = mc.lado[0].nPer > mc.lado[1].nPer ? mc.lado[0].nPer : mc.lado[1].nPer;
    float tw = 620.0f, nw = 110.0f, tcw = 70.0f, cw, bx, yy = 478.0f + dy;
    if (np > 8) np = 8;
    if (tw > w) tw = w;
    cw = (tw - 48.0f - nw - tcw) / (float)(np > 0 ? np : 1);
    bx = cx - tw * 0.5f;
    gfx_cor((GfxRect){ bx, yy, tw, 120.0f }, 22.0f / 120.0f, 1, 1, 1, 0.05f);
    gfx_anel((GfxRect){ bx, yy, tw, 120.0f }, 22.0f / 120.0f, 1.0f, 1, 1, 1, 0.08f);
    for (int k = 0; k <= np; k++) {
      char h[8];
      int atual = k < np && estado == AR_ST_VIVO && k + 1 == mc.periodo;
      float colx = k < np ? bx + 24.0f + nw + cw * (float)k : bx + tw - 24.0f - tcw, colw = k < np ? cw : tcw;
      TxtLinha th;
      // Q1..Q4 no basquete e no futebol americano, P1..P3 no hoquei (mockup).
      if (k == np) snprintf(h, sizeof h, "T");
      else if (mcJogo.esporte == JG_ESP_BASQUETE || mcJogo.esporte == JG_ESP_AMERICANO) snprintf(h, sizeof h, "Q%d", k + 1);
      else if (mcJogo.esporte == JG_ESP_HOQUEI) snprintf(h, sizeof h, "P%d", k + 1);
      else snprintf(h, sizeof h, "%d", k + 1);
      th = atual ? txt_linha_cru(TXT_G18M, h, (int)(ar_ * 255), (int)(ag * 255), (int)(ab * 255), 255) : txt_linha_cru(TXT_G18M, h, 169, 182, 198, 255);
      txt_desenhar(th, colx + (colw - th.w) * 0.5f, yy + 14.0f);
      for (int sd = 0; sd < 2; sd++) {
        const char *v = k < np ? (k < mc.lado[sd].nPer ? mc.lado[sd].per[k] : "-") : mc.lado[sd].placar;
        TxtLinha tv = txt_linha_cru(k == np ? TXT_G20B : TXT_G18M, v[0] ? v : "-", TX);
        txt_desenhar(tv, colx + (colw - tv.w) * 0.5f, yy + 46.0f + 32.0f * (float)sd);
      }
    }
    for (int sd = 0; sd < 2; sd++) {
      const char *nm = mc.lado[sd].curto[0] ? mc.lado[sd].curto : (sd ? mcJogo.fora : mcJogo.casa);
      TxtLinha tn = txt_linha_corta_cru(TXT_G18M, nm, TX, nw);
      txt_desenhar(tn, bx + 24.0f, yy + 46.0f + 32.0f * (float)sd);
    }
  }
  // Ultimo lance, com a sigla do time na cor dele.
  if (!esc && mc.nJog) {
    const ArJogada *J = &mc.jog[mc.nJog - 1];
    float yy = 610.0f + dy, xx = x;
    if (J->lado) {
      float r, g, b;
      const char *sg = J->lado == 1 ? mc.lado[0].sigla : mc.lado[1].sigla;
      TxtLinha ts = txt_linha_cru(TXT_G16B, sg, 244, 247, 251, 255);
      if (J->lado == 1) mcCor(mcJogo.casaCor, mcJogo.casa, &r, &g, &b); else mcCor(mcJogo.foraCor, mcJogo.fora, &r, &g, &b);
      gfx_cor((GfxRect){ xx, yy, ts.w + 20.0f, 30.0f }, 0.3f, r, g, b, 0.40f);
      txt_desenhar(ts, xx + 10.0f, yy + (30.0f - ts.h) * 0.5f);
      xx += ts.w + 34.0f;
    }
    snprintf(t, sizeof t, "%s \xc2\xb7 %s \xc2\xb7 %s", i18n("Último lance"), J->rel, J->texto);
    { TxtLinha tl = txt_linha_corta(TXT_G18M, t, 201, 212, 225, 255, x + w - xx); txt_desenhar(tl, xx, yy + (30.0f - tl.h) * 0.5f); }
  }
  // Embaixo: o cartao ao lado do mini (retangulo real do player convertido
  // para esta camada), ou "Pronto para assistir" na largura da coluna.
  { float mx, my, mw, mh;
    if (player_mini_ativo() && player_link_jogo() && player_mini_retangulo(&mx, &my, &mw, &mh)) {
      float cx0 = (mx + mw) / s + 32.0f, cy0 = my / s, ch = mh / s;
      if (x + w - cx0 >= 280.0f) mcCartaoTocando((GfxRect){ cx0, cy0, x + w - cx0, ch });
    } else if (mcProntoVisivel()) mcCartaoPronto((GfxRect){ x, H - 404.0f, w, 364.0f }, tela);
  }
  gfx_opacidade_grupo = og;
  return 1;
}

// A mesma URL sem a consulta: os addons renovam o token (?t=...) a cada leitura
// dos links e a linha que toca deixava de casar (TCL, 22/12/2026).
static int mcMesmaUrl(const char *a, const char *b) {
  size_t na = strcspn(a, "?#"), nb = strcspn(b, "?#");
  return na == nb && na > 8 && !strncmp(a, b, na);
}
// A linha de vis[] que toca agora (pela URL da fonte atual do player) e os
// quadros por segundo medidos. Chamada pela copia (400 ms) com o painel aberto.
static void mcAcharTocando(void) {
  const Stream *s;
  char url[NV_MEDIA_URL_MAX];
  mcTocVis = -1;
  if (!player_link_jogo() || !(player_aberto() || player_mini_ativo())) { mcFps = 0.0f; mcQuadAnt = -1; return; }
  s = stream_item(stream_atual());
  // Primeiro pela origem gravada quando o player recebeu as fontes; a URL so de reserva.
  { int e = -1;
    unsigned long long a = 0;
    if (s && s->url[0] && jogos_fonte_origem(s->url, &e, &a) && a)
      for (int i = 0; i < nVis; i++)
        if (linhas[vis[i]].tipo == JG_LINHA_LINK && linhas[vis[i]].entrada == e &&
            jogos_link_assinatura(linhas[vis[i]].entrada, linhas[vis[i]].link) == a) { mcTocVis = i; break; } }
  if (mcTocVis < 0 && s && s->url[0])
    for (int i = 0; i < nVis; i++)
      if (linhas[vis[i]].tipo == JG_LINHA_LINK && jogos_link_url(linhas[vis[i]].entrada, linhas[vis[i]].link, url, sizeof url) &&
          mcMesmaUrl(url, s->url)) { mcTocVis = i; break; }
  { VideoStats st;
    Uint32 t = SDL_GetTicks();
    video_stats_vazio(&st);
    video_estatisticas(&st);
    // O contador do decodificador anda de 1 em 1 s (nativeStats): janela de
    // 2 s, senao a conta alterna 0 e 60 (TCL: "36 fps" num video de 59,94).
    if (st.quadros >= 0 && mcQuadAnt >= 0 && st.quadros >= mcQuadAnt && t - mcQuadEm >= 2000u) {
      float f = (float)(st.quadros - mcQuadAnt) * 1000.0f / (float)(t - mcQuadEm);
      mcFps = mcFps > 1.0f ? mcFps * 0.5f + f * 0.5f : f;
    }
    if (t - mcQuadEm >= 2000u || mcQuadAnt < 0 || st.quadros < mcQuadAnt) { mcQuadAnt = st.quadros; mcQuadEm = t; } }
}

// --- conteudo das abas --------------------------------------------------------
// Chips no alto do conteudo (Lances: periodos e "So pontos"; Box: os times).
static int mcChips(char rot[][24], int max) {
  int n = 0;
  if (mcAba == MC_LANCES) {
    int np = 0;
    for (int i = 0; i < mc.nJog; i++) if (mc.jog[i].periodo > np) np = mc.jog[i].periodo;
    if (np > 8) np = 8;
    snprintf(rot[n++], 24, "%s", i18n("Tudo"));
    for (int p = 1; p <= np && n < max - 1; p++) snprintf(rot[n++], 24, "%d", p);
    snprintf(rot[n++], 24, "%s", i18n("Só pontos"));
  } else if (mcAba == MC_BOX) {
    snprintf(rot[n++], 24, "%.23s", mc.lado[0].curto[0] ? mc.lado[0].curto : mcJogo.casa);
    snprintf(rot[n++], 24, "%.23s", mc.lado[1].curto[0] ? mc.lado[1].curto : mcJogo.fora);
  } else if (mcAba == MC_QUADRA) {
    n = mcEsc() ? 0 : qdChips(rot);
  } else if (mcAba == MC_INFO) {
    snprintf(rot[n++], 24, "%s", i18n(arena_lembrete_ativo(mcJogo.id, NULL) ? "Lembrete ligado" : "Lembrar"));
    snprintf(rot[n++], 24, "%s %.12s", i18n(arena_segue_time(mcJogo.casa) ? "Seguindo" : "Seguir"), mcJogo.casaSigla[0] ? mcJogo.casaSigla : mcJogo.casa);
    snprintf(rot[n++], 24, "%s %.12s", i18n(arena_segue_time(mcJogo.fora) ? "Seguindo" : "Seguir"), mcJogo.foraSigla[0] ? mcJogo.foraSigla : mcJogo.fora);
  }
  return n;
}
static int mcChipEscolhido(int i) {
  if (mcAba == MC_LANCES) {
    int nc; char r[12][24]; nc = mcChips(r, 12);
    if (i == nc - 1) return mcFiltro == -1;
    return mcFiltro == i;
  }
  if (mcAba == MC_BOX) return mcLadoBox == i;
  if (mcAba == MC_QUADRA) return qdChipLigado(i);
  return 0;
}
static void mcAtivarChip(int i) {
  char r[12][24];
  int nc = mcChips(r, 12);
  if (i < 0 || i >= nc) return;
  if (mcAba == MC_LANCES) { mcFiltro = (i == nc - 1) ? (mcFiltro == -1 ? 0 : -1) : i; mcFoco = 0; mcRolar = 0.0f; }
  else if (mcAba == MC_BOX) { mcLadoBox = i; mcFoco = 0; mcRolar = 0.0f; }
  else if (mcAba == MC_QUADRA) qdAtivarChip(i);
  else if (mcAba == MC_INFO) {
    if (i == 0) arAvisarLembrete(arena_lembrete_alternar(&mcJogo));
    else {
      int s = i - 1;
      char ch[48];
      snprintf(ch, sizeof ch, "%d:%s", mcJogo.ligaIdx, s ? (mcJogo.foraId[0] ? mcJogo.foraId : mcJogo.fora) : (mcJogo.casaId[0] ? mcJogo.casaId : mcJogo.casa));
      arena_seguir_alternar(ch, s ? mcJogo.fora : mcJogo.casa, s ? mcJogo.foraSigla : mcJogo.casaSigla, mcJogo.ligaIdx);
    }
  }
}
// "Mais no LegacyTube": a busca de melhores momentos (o botao do modal antigo).
static void mcMaisLegacyTube(void) {
  snprintf(arPedidoHighlights, sizeof arPedidoHighlights, "%.70s vs %.70s highlights", mcJogo.casa, mcJogo.fora);
}
static void ptMaisLt(int a, int b) { (void)a; (void)b; coluna = 2; mcNoChip = 0; mcFocoVid = mc.nVid; mcMaisLegacyTube(); }
// Entrar no conteudo da aba (de cima): nas pilulas, se a aba tem; senao na lista.
static void mcEntrar(void) {
  char r[12][24];
  coluna = 2; mcFocoChip = 0;
  mcNoChip = mcChips(r, 12) > 0;
}
static void ptChip(int a, int b) { (void)b; coluna = 2; mcNoChip = 1; mcFocoChip = a; mcAtivarChip(a); }
static float mcChipsDesenhar(float x, float y, float w, GfxRect clip) {
  char r[12][24];
  int nc = mcChips(r, 12);
  float xx = x, h = chipH();
  if (!nc) return 0.0f;
  // Lances: "So pontos" e uma chave a direita (mockup), as outras pilulas a esquerda.
  if (mcAba == MC_LANCES) {
    int on = mcFiltro == -1, foco = coluna == 2 && mcNoChip && mcFocoChip == nc - 1;
    float ar_, ag, ab;
    TxtLinha tl = txt_linha(TXT_G18M, r[nc - 1], TX);
    float sw = 52.0f, sh = 30.0f, tot = sw + 12.0f + tl.w, sx = x + w - tot;
    GfxRect z = { sx - 10.0f, y + (h - 44.0f) * 0.5f, tot + 20.0f, 44.0f };
    ajustes_acento(&ar_, &ag, &ab);
    if (foco) { gfx_cor(z, 0.5f, 1, 1, 1, 0.10f); gfx_anel(z, 0.5f, 2.5f, 1, 1, 1, 0.85f); }
    gfx_cor((GfxRect){ sx, y + (h - sh) * 0.5f, sw, sh }, 0.5f, on ? ar_ : 1.0f, on ? ag : 1.0f, on ? ab : 1.0f, on ? 1.0f : 0.16f);
    gfx_cor((GfxRect){ on ? sx + sw - sh + 4.0f : sx + 4.0f, y + (h - sh) * 0.5f + 4.0f, sh - 8.0f, sh - 8.0f }, 0.5f, 1, 1, 1, 1.0f);
    txt_desenhar(tl, sx + sw + 12.0f, y + (h - tl.h) * 0.5f);
    if (!fechando) alvo(z, clip, NULL, ptChip, nc - 1, 0);
    w = sx - 20.0f - x;
    nc--;
  }
  for (int i = 0; i < nc; i++) {
    int sel = mcChipEscolhido(i);
    float bw;
    i18n_pausar(1);   // sigla de time e periodo, ja prontos
    bw = botao_largura(r[i], NULL, sel);
    if (xx + bw > x + w) { i18n_pausar(0); break; }
    botao_pilula((GfxRect){ xx, y, bw, h }, r[i], NULL, coluna == 2 && mcNoChip && mcFocoChip == i ? 1.0f : 0.0f, sel, 0, 1.0f);
    i18n_pausar(0);
    if (!fechando) alvo((GfxRect){ xx, y, bw, h }, clip, NULL, ptChip, i, 0);
    xx += bw + 10.0f;
  }
  return h + 18.0f;
}

// Lances visiveis com o filtro, do mais novo ao mais antigo.
static int mcLancesFiltrados(int *idx, int max) {
  int n = 0;
  for (int i = mc.nJog - 1; i >= 0 && n < max; i--) {
    const ArJogada *J = &mc.jog[i];
    if (mcFiltro == -1 && !J->marca) continue;
    if (mcFiltro > 0 && J->periodo != mcFiltro) continue;
    idx[n++] = i;
  }
  return n;
}
static void mcAvisoEscondido(float x, float y, float w) {
  TxtLinha t = txt_linha_corta(TXT_G21B, i18n("Placar escondido: desligue \"Esconder placar\" para ver."), 169, 182, 198, 255, w);
  txt_desenhar(t, x, y + 10.0f);
}
static void mcLances(GfxRect a) {
  static int idx[AR_P_JOGADAS];
  int n = mcLancesFiltrados(idx, AR_P_JOGADAS);
  float y, top = a.y, lh = MC_LINHA_H, passo = lh + 8.0f;
  if (mcEsc()) { mcAvisoEscondido(a.x, a.y, a.w); return; }
  if (mcFoco >= n) mcFoco = n ? n - 1 : 0;
  // A rolagem segue o foco.
  { float alvoY = (float)mcFoco * passo;
    if (alvoY - mcRolar > a.h - passo) mcRolar = alvoY - (a.h - passo);
    if (alvoY < mcRolar) mcRolar = alvoY;
    if (mcRolar < 0.0f) mcRolar = 0.0f; }
  gfx_recorte(a.x - 16.0f, a.y, a.w + 32.0f, a.h);
  for (int k = (int)(mcRolar / passo); k < n; k++) {
    const ArJogada *J = &mc.jog[idx[k]];
    GfxRect r;
    float r_, g_, b_;
    const char *sg = J->lado == 1 ? mc.lado[0].sigla : J->lado == 2 ? mc.lado[1].sigla : "";
    y = top + (float)k * passo - mcRolar;
    if (y > a.y + a.h) break;
    r = (GfxRect){ a.x, y, a.w, lh };
    if (coluna == 2 && !mcNoChip && k == mcFoco) {
      ajustes_ui_neutro(r, 16.0f, 0.16f);
      gfx_anel(r, 16.0f / lh, 2.5f, 1, 1, 1, 0.85f);
    } else gfx_cor(r, 16.0f / lh, 1, 1, 1, J->marca ? 0.06f : 0.025f);
    { TxtLinha tc = txt_linha_corta(TXT_G16B, J->rel, 169, 182, 198, 255, 66.0f); txt_desenhar(tc, r.x + 16.0f, y + (lh - tc.h) * 0.5f); }
    if (J->lado == 1) mcCor(mcJogo.casaCor, mcJogo.casa, &r_, &g_, &b_);
    else if (J->lado == 2) mcCor(mcJogo.foraCor, mcJogo.fora, &r_, &g_, &b_);
    else { r_ = g_ = b_ = 0.5f; }
    gfx_cor((GfxRect){ r.x + 88.0f, y + 14.0f, 6.0f, lh - 28.0f }, 0.5f, r_, g_, b_, 1.0f);
    { TxtLinha ts = txt_linha_corta_cru(TXT_G14B, sg, 201, 212, 225, 255, 52.0f); txt_desenhar(ts, r.x + 104.0f, y + (lh - ts.h) * 0.5f); }
    { float dir = r.x + r.w - 16.0f;
      char pl[24];
      if (J->placarCasa >= 0 && J->placarFora >= 0) {
        TxtLinha tp;
        snprintf(pl, sizeof pl, "%d-%d", J->placarCasa, J->placarFora);
        tp = txt_linha(TXT_G18M, pl, J->marca ? 244 : 140, J->marca ? 247 : 150, J->marca ? 251 : 165, 255);
        dir -= tp.w; txt_desenhar(tp, dir, y + (lh - tp.h) * 0.5f); dir -= 14.0f;
      }
      if (J->marca && J->pontos > 0) {
        char pt[8]; TxtLinha tb;
        snprintf(pt, sizeof pt, "+%d", J->pontos);
        tb = txt_linha(TXT_G16B, pt, 255, 255, 255, 255);
        gfx_cor((GfxRect){ dir - tb.w - 20.0f, y + (lh - 30.0f) * 0.5f, tb.w + 20.0f, 30.0f }, 0.3f, r_, g_, b_, 1.0f);
        txt_desenhar(tb, dir - tb.w - 10.0f, y + (lh - tb.h) * 0.5f);
        dir -= tb.w + 34.0f;
      }
      { TxtLinha tt = txt_linha_corta_cru(J->marca ? TXT_G20B : TXT_G20M, J->texto, TX, dir - (r.x + 164.0f));
        txt_desenhar(tt, r.x + 164.0f, y + (lh - tt.h) * 0.5f); } }
  }
  gfx_sem_recorte();
  if (!n) { TxtLinha t = txt_linha(TXT_G18M, i18n("Nada aqui ainda."), 169, 182, 198, 255); txt_desenhar(t, a.x, a.y + 10.0f); }
}

// Box score: as colunas que cabem, na ordem da ESPN, prioridade das principais.
static int mcColunasBox(float w, int *cols) {
  static const char *const PRIO[] = { "MIN", "PTS", "REB", "AST", "STL", "BLK", "FG", "3PT", "+/-", "FT", "TO", "PF", "G", "A", "SH", "ST", "SV", "YC", NULL };
  float largNome = 230.0f, cw = 62.0f;
  int cabem = (int)((w - largNome) / cw), n = 0;
  if (cabem > AR_P_COLS) cabem = AR_P_COLS;
  if (cabem >= mc.nCols) { for (int i = 0; i < mc.nCols; i++) cols[n++] = i; return n; }
  for (int p = 0; PRIO[p] && n < cabem; p++)
    for (int i = 0; i < mc.nCols; i++) if (!strcmp(mc.col[i], PRIO[p])) { cols[n++] = i; break; }
  // A ordem da ESPN (MIN PTS FG...), nao a da prioridade.
  for (int i = 1; i < n; i++) for (int k = i; k > 0 && cols[k] < cols[k - 1]; k--) { int t = cols[k]; cols[k] = cols[k - 1]; cols[k - 1] = t; }
  return n;
}
static void mcBox(GfxRect a) {
  const ArPartLado *L = &mc.lado[mcLadoBox ? 1 : 0];
  int cols[AR_P_COLS], nc = mcColunasBox(a.w, cols), linhasBox[AR_P_ATLETAS + 3], nb = 0, titular = 1;
  float cw = nc ? (a.w - 230.0f) / (float)nc : 0.0f, y, passo = MC_BOX_H + 6.0f;
  if (mcEsc()) { mcAvisoEscondido(a.x, a.y, a.w); return; }
  // Cabecalho das colunas.
  { TxtLinha th = txt_linha(TXT_G14B, i18n("TITULARES"), 169, 182, 198, 255); txt_desenhar(th, a.x + 14.0f, a.y); }
  for (int c = 0; c < nc; c++) {
    TxtLinha th = txt_linha(TXT_G14B, mc.col[cols[c]], 169, 182, 198, 255);
    txt_desenhar(th, a.x + 230.0f + cw * (float)(c + 1) - th.w - 8.0f, a.y);
  }
  // As linhas: titulares, "Reservas", reservas, total (-1 = titulo, -2 = total).
  for (int i = 0; i < L->nAtl; i++) if (L->atl[i].titular) linhasBox[nb++] = i;
  linhasBox[nb++] = -1;
  for (int i = 0; i < L->nAtl; i++) if (!L->atl[i].titular) linhasBox[nb++] = i;
  linhasBox[nb++] = -2;
  if (mcFoco >= nb) mcFoco = nb - 1;
  { float alvoY = (float)mcFoco * passo, vista = a.h - 34.0f;
    if (alvoY - mcRolar > vista - passo) mcRolar = alvoY - (vista - passo);
    if (alvoY < mcRolar) mcRolar = alvoY;
    if (mcRolar < 0.0f) mcRolar = 0.0f; }
  gfx_recorte(a.x - 16.0f, a.y + 30.0f, a.w + 32.0f, a.h - 30.0f);
  for (int k = 0; k < nb; k++) {
    GfxRect r;
    int i = linhasBox[k];
    y = a.y + 34.0f + (float)k * passo - mcRolar;
    if (y + passo < a.y + 30.0f) continue;
    if (y > a.y + a.h) break;
    r = (GfxRect){ a.x, y, a.w, MC_BOX_H };
    if (i == -1) {
      TxtLinha th = txt_linha(TXT_G14B, i18n("RESERVAS"), 169, 182, 198, 255);
      txt_desenhar(th, a.x + 14.0f, y + MC_BOX_H - th.h - 4.0f);
      titular = 0;
      continue;
    }
    if (coluna == 2 && !mcNoChip && k == mcFoco) { ajustes_ui_neutro(r, 14.0f, 0.16f); gfx_anel(r, 14.0f / MC_BOX_H, 2.5f, 1, 1, 1, 0.85f); }
    else gfx_cor(r, 14.0f / MC_BOX_H, 1, 1, 1, i == -2 ? 0.07f : 0.035f);
    if (i == -2) {
      TxtLinha tn = txt_linha_cru(TXT_G18M, L->sigla, TX);   // "Total" traduzia como "Full"
      txt_desenhar(tn, r.x + 14.0f, y + (MC_BOX_H - tn.h) * 0.5f);
      for (int c = 0; c < nc; c++) {
        TxtLinha tv = txt_linha(TXT_G18M, L->tot[cols[c]][0] ? L->tot[cols[c]] : "", TX);
        txt_desenhar(tv, r.x + 230.0f + cw * (float)(c + 1) - tv.w - 8.0f, y + (MC_BOX_H - tv.h) * 0.5f);
      }
      continue;
    }
    { const ArAtleta *A = &L->atl[i];
      TxtLinha tn = txt_linha_corta_cru(TXT_G18M, A->nome, TX, 230.0f - 14.0f - 44.0f);   // a coluna inteira menos a posicao
      TxtLinha tp = txt_linha_cru(TXT_G14B, A->pos, 169, 182, 198, 255);
      float al = A->naoJogou ? 0.45f : 1.0f;
      txt_desenhar_alpha(tn, r.x + 14.0f, y + (MC_BOX_H - tn.h) * 0.5f, al);
      txt_desenhar_alpha(tp, r.x + 22.0f + tn.w, y + (MC_BOX_H - tp.h) * 0.5f + 2.0f, al);
      for (int c = 0; c < nc; c++) {
        const char *v = A->naoJogou ? (c == 0 ? "DNP" : "") : A->est[cols[c]];
        int pts = !strcmp(mc.col[cols[c]], "PTS");
        TxtLinha tv = txt_linha(pts ? TXT_G20B : TXT_G18M, v, TX);
        txt_desenhar_alpha(tv, r.x + 230.0f + cw * (float)(c + 1) - tv.w - 8.0f, y + (MC_BOX_H - tv.h) * 0.5f, al);
      } }
  }
  (void)titular;
  gfx_sem_recorte();
}

// Estatisticas: lideres (3 cartoes) e barras lado a lado.
static int mcNumero(const char *s, double *v) {
  char *f;
  double x;
  if (!s || !s[0]) return 0;
  x = strtod(s, &f);
  if (f == s) return 0;
  *v = x;
  return 1;
}
static float mcTimesConteudoH(void) {
  int nl = mc.lado[0].nLid < mc.lado[1].nLid ? mc.lado[0].nLid : mc.lado[1].nLid;
  if (nl > 3) nl = 3;
  return (nl ? 190.0f : 0.0f) + 44.0f + (float)mc.nEst * (MC_EST_H + 6.0f);
}
// O nome curto do time ("Hornets", como no mockup); a sigla se nao veio.
static const char *mcNomeCurto(int s) { return mc.lado[s].curto[0] ? mc.lado[s].curto : mc.lado[s].sigla; }

static void mcTimes(GfxRect a) {
  float y = a.y - mcRolar, r_, g_, b_, r2, g2, b2;
  int nl = mc.lado[0].nLid < mc.lado[1].nLid ? mc.lado[0].nLid : mc.lado[1].nLid;
  if (nl > 3) nl = 3;
  mcCor(mcJogo.casaCor, mcJogo.casa, &r_, &g_, &b_);
  mcCor(mcJogo.foraCor, mcJogo.fora, &r2, &g2, &b2);
  gfx_recorte(a.x - 16.0f, a.y, a.w + 32.0f, a.h);
  if (nl && !mcEsc()) {
    float cw = (a.w - 24.0f) / 3.0f;
    TxtLinha tk = txt_linha(TXT_G16B, i18n("LÍDERES DO JOGO"), 169, 182, 198, 255);
    txt_desenhar(tk, a.x, y); y += tk.h + 12.0f;
    for (int k = 0; k < nl; k++) {
      GfxRect c = { a.x + (cw + 12.0f) * (float)k, y, cw, 140.0f };
      gfx_cor(c, 20.0f / c.h, 1, 1, 1, 0.045f);
      { TxtLinha t = txt_linha_corta_cru(TXT_G14B, mc.lado[0].lidCat[k], 169, 182, 198, 255, cw - 32.0f); txt_desenhar(t, c.x + 16.0f, c.y + 14.0f); }
      for (int s = 0; s < 2; s++) {
        float ly = c.y + 46.0f + 44.0f * (float)s;
        int lk = k;
        // A mesma categoria no outro time (a ordem pode diferir).
        if (s == 1) for (int q = 0; q < mc.lado[1].nLid; q++) if (!strcmp(mc.lado[1].lidCat[q], mc.lado[0].lidCat[k])) { lk = q; break; }
        gfx_cor((GfxRect){ c.x + 16.0f, ly + 2.0f, 7.0f, 28.0f }, 0.5f, s ? r2 : r_, s ? g2 : g_, s ? b2 : b_, 1.0f);
        { TxtLinha tv = txt_linha(TXT_G26B, mc.lado[s].lidVal[lk], TX);
          TxtLinha tn = txt_linha_corta_cru(TXT_G18M, mc.lado[s].lidNome[lk], TX, cw - 60.0f - tv.w);
          txt_desenhar(tn, c.x + 34.0f, ly + (32.0f - tn.h) * 0.5f);
          txt_desenhar(tv, c.x + c.w - 16.0f - tv.w, ly + (32.0f - tv.h) * 0.5f); }
      }
    }
    y += 140.0f + 38.0f;
  }
  if (mcEsc()) { mcAvisoEscondido(a.x, y, a.w); gfx_sem_recorte(); return; }
  { TxtLinha ta = txt_linha_corta_cru(TXT_G16B, mcNomeCurto(0), (int)(r_ * 255), (int)(g_ * 255), (int)(b_ * 255), 255, 150.0f);
    TxtLinha tb = txt_linha_corta_cru(TXT_G16B, mcNomeCurto(1), (int)(r2 * 255), (int)(g2 * 255), (int)(b2 * 255), 255, 150.0f);
    TxtLinha tm = txt_linha(TXT_G16B, i18n("ESTATÍSTICAS DOS TIMES"), 169, 182, 198, 255);
    txt_desenhar(ta, a.x, y); txt_desenhar(tb, a.x + a.w - tb.w, y); txt_desenhar(tm, a.x + (a.w - tm.w) * 0.5f, y);
    y += tm.h + 14.0f; }
  for (int i = 0; i < mc.nEst; i++, y += MC_EST_H + 6.0f) {
    double va = 0, vb = 0, mx;
    int na = mcNumero(mc.estCasa[i], &va), nb = mcNumero(mc.estFora[i], &vb);
    if (y + MC_EST_H < a.y || y > a.y + a.h) continue;
    { TxtLinha tv = txt_linha(TXT_G20B, mc.estCasa[i], TX), tw = txt_linha(TXT_G20B, mc.estFora[i], TX);
      TxtLinha tn = txt_linha_corta_cru(TXT_G16B, mc.estNome[i], 201, 212, 225, 255, a.w - 240.0f);
      txt_desenhar_alpha(tv, a.x, y + 6.0f, !na || va >= vb ? 1.0f : 0.6f);
      txt_desenhar_alpha(tw, a.x + a.w - tw.w, y + 6.0f, !nb || vb >= va ? 1.0f : 0.6f);
      txt_desenhar(tn, a.x + (a.w - tn.w) * 0.5f, y + 2.0f); }
    if (na && nb) {
      float bw = (a.w - 240.0f) * 0.5f - 4.0f, bx = a.x + 120.0f, by = y + 32.0f;
      mx = va > vb ? va : vb;
      if (mx <= 0.0) mx = 1.0;
      gfx_cor((GfxRect){ bx, by, bw, 8.0f }, 0.5f, 1, 1, 1, 0.06f);
      gfx_cor((GfxRect){ bx + bw * (float)(1.0 - va / mx), by, bw * (float)(va / mx), 8.0f }, 0.5f, r_, g_, b_, 1.0f);
      gfx_cor((GfxRect){ bx + bw + 8.0f, by, bw, 8.0f }, 0.5f, 1, 1, 1, 0.06f);
      gfx_cor((GfxRect){ bx + bw + 8.0f, by, bw * (float)(vb / mx), 8.0f }, 0.5f, r2, g2, b2, 1.0f);
    }
  }
  gfx_sem_recorte();
}

// Informacoes: chance de vitoria, ultimos 5, serie, lesoes, classificacao, local.
static float mcCartao(float x, float y, float w, float h, const char *kick) {
  gfx_cor((GfxRect){ x, y, w, h }, 20.0f / h, 1, 1, 1, 0.045f);
  { TxtLinha t = txt_linha_corta_cru(TXT_G14B, kick, 169, 182, 198, 255, w - 32.0f); txt_desenhar(t, x + 18.0f, y + 14.0f); return y + 14.0f + t.h + 10.0f; }
}
static float mcInfoConteudoH(float w) {
  float h = 0.0f, linhas2;
  (void)w;
  if (mc.nWp > 2 && !mcEsc()) h += 230.0f + 16.0f;
  linhas2 = 0.0f;
  if (!mcEsc() && (mc.lado[0].forma[0] || mc.nSerie)) linhas2 += 1.0f;
  if (mc.lado[0].nLes || mc.lado[1].nLes || (mc.nClass && !mcEsc())) linhas2 += 1.0f;
  h += linhas2 * (230.0f + 16.0f);
  h += 136.0f;
  return h;
}
static void mcInfo(GfxRect a) {
  float y = a.y - mcRolar, cw = (a.w - 16.0f) * 0.5f, r_, g_, b_, r2, g2, b2;
  char t[320];
  mcCor(mcJogo.casaCor, mcJogo.casa, &r_, &g_, &b_);
  mcCor(mcJogo.foraCor, mcJogo.fora, &r2, &g2, &b2);
  gfx_recorte(a.x - 16.0f, a.y, a.w + 32.0f, a.h);
  // Chance de vitoria: barras finas do meio (50%) para cima (casa) ou baixo (fora).
  if (mc.nWp > 2 && !mcEsc()) {
    float yy = mcCartao(a.x, y, a.w, 230.0f, i18n("CHANCE DE VITÓRIA")), gh = 140.0f, gx = a.x + 18.0f, gw = a.w - 36.0f;
    float mid = yy + gh * 0.5f, bw = gw / (float)mc.nWp;
    int ult = mc.wp[mc.nWp - 1];
    snprintf(t, sizeof t, "%s %d%%", mcNomeCurto(ult >= 50 ? 0 : 1), ult >= 50 ? ult : 100 - ult);
    { float cr = ult >= 50 ? r_ : r2, cg = ult >= 50 ? g_ : g2, cb = ult >= 50 ? b_ : b2;
      TxtLinha tp = txt_linha(TXT_G23B, t, (int)(cr * 255), (int)(cg * 255), (int)(cb * 255), 255);
      txt_desenhar(tp, a.x + a.w - 18.0f - tp.w, y + 10.0f); }
    // 50% tracejado; divisoes dos periodos; a linha da casa ligando os pontos
    // (segmentos verticais entre amostras vizinhas, 4 px), o ultimo ponto em destaque.
    for (float tx = gx; tx < gx + gw; tx += 10.0f) gfx_cor((GfxRect){ tx, mid, 4.0f, 1.0f }, 0.0f, 1, 1, 1, 0.16f);
    for (int i = 0; i < mc.nWp; i++) {
      float y0 = yy + gh - (float)mc.wp[i] / 100.0f * gh;
      float y1 = i + 1 < mc.nWp ? yy + gh - (float)mc.wp[i + 1] / 100.0f * gh : y0;
      float lo = y0 < y1 ? y0 : y1, hi = y0 < y1 ? y1 : y0;
      if (mc.wpPer[i] && (i == 0 || mc.wpPer[i] != mc.wpPer[i - 1])) {
        char q[8];
        int quartos = mcJogo.esporte == JG_ESP_BASQUETE || mcJogo.esporte == JG_ESP_AMERICANO;
        if (i > 0) gfx_cor((GfxRect){ gx + bw * (float)i, yy, 1.0f, gh }, 0.0f, 1, 1, 1, 0.08f);
        if (quartos && mc.wpPer[i] <= 4) snprintf(q, sizeof q, "Q%d", mc.wpPer[i]);
        else if (quartos) snprintf(q, sizeof q, "OT%d", mc.wpPer[i] - 4);
        else snprintf(q, sizeof q, "%d", mc.wpPer[i]);
        // O 1o periodo fica depois da sigla de baixo (as duas na mesma linha).
        { TxtLinha tq = txt_linha_cru(TXT_G14B, q, 140, 150, 165, 255); txt_desenhar(tq, gx + bw * (float)i + (i ? 6.0f : 70.0f), yy + gh - tq.h); }
      }
      gfx_cor((GfxRect){ gx + bw * (float)i, lo - 2.0f, bw + 1.0f, hi - lo + 4.0f }, 0.0f, r_, g_, b_, 1.0f);
      if (i + 1 == mc.nWp) gfx_cor((GfxRect){ gx + bw * (float)i - 7.0f, y0 - 7.0f, 14.0f, 14.0f }, 0.5f, r_, g_, b_, 1.0f);
    }
    { TxtLinha ta = txt_linha_cru(TXT_G14B, mc.lado[0].sigla, 169, 182, 198, 255), tb = txt_linha_cru(TXT_G14B, mc.lado[1].sigla, 169, 182, 198, 255);
      txt_desenhar(ta, gx, yy); txt_desenhar(tb, gx, yy + gh - tb.h); }
    y += 230.0f + 16.0f;
  }
  // Ultimos 5 + serie da temporada (resultados: somem com "Esconder placar").
  if (!mcEsc() && (mc.lado[0].forma[0] || mc.nSerie)) {
    float yy;
    if (mc.lado[0].forma[0] || mc.lado[1].forma[0]) {
      yy = mcCartao(a.x, y, cw, 230.0f, i18n("ÚLTIMOS 5 JOGOS"));
      for (int s = 0; s < 2; s++, yy += 56.0f) {
        TxtLinha tn = txt_linha_corta_cru(TXT_G18M, mcNomeCurto(s), TX, 112.0f);
        txt_desenhar(tn, a.x + 18.0f, yy + 8.0f);
        for (int k = 0; mc.lado[s].forma[k] && k < 5; k++) {
          char c[2] = { mc.lado[s].forma[k], 0 };
          int v = c[0] == 'W', l = c[0] == 'L';
          GfxRect q = { a.x + 140.0f + 46.0f * (float)k, yy, 38.0f, 38.0f };
          TxtLinha tc = txt_linha(TXT_G16B, c, v ? 61 : l ? 255 : 200, v ? 220 : l ? 138 : 200, v ? 151 : l ? 142 : 200, 255);
          gfx_cor(q, 0.28f, v ? 0.24f : l ? 1.0f : 0.6f, v ? 0.86f : l ? 0.54f : 0.6f, v ? 0.59f : l ? 0.56f : 0.6f, 0.18f);
          txt_desenhar(tc, q.x + (q.w - tc.w) * 0.5f, q.y + (q.h - tc.h) * 0.5f);
        }
      }
    }
    if (mc.nSerie) {
      float sx = (mc.lado[0].forma[0] || mc.lado[1].forma[0]) ? a.x + cw + 16.0f : a.x;
      float sw = (mc.lado[0].forma[0] || mc.lado[1].forma[0]) ? cw : a.w;
      yy = mcCartao(sx, y, sw, 230.0f, i18n("SÉRIE DA TEMPORADA"));
      if (mc.serie[0]) { TxtLinha ts = txt_linha_corta_cru(TXT_G23B, mc.serie, TX, sw - 36.0f); txt_desenhar(ts, sx + 18.0f, yy); yy += ts.h + 10.0f; }
      for (int k = 0; k < mc.nSerie && yy < y + 210.0f; k++, yy += 32.0f) {
        char q[24] = "";
        if (mc.serieJogos[k].quando) arHoraCurta(mc.serieJogos[k].quando, q, sizeof q);
        snprintf(t, sizeof t, "%s%s%s", q, q[0] ? " \xc2\xb7 " : "", mc.serieJogos[k].titulo);
        { TxtLinha tl = txt_linha_corta_cru(TXT_G18M, t, 201, 212, 225, 255, sw - 36.0f); txt_desenhar(tl, sx + 18.0f, yy); }
      }
    }
    y += 230.0f + 16.0f;
  }
  // Lesoes + classificacao (a classificacao some com "Esconder placar").
  if (mc.lado[0].nLes || mc.lado[1].nLes || (mc.nClass && !mcEsc())) {
    float yy;
    int temLes = mc.lado[0].nLes || mc.lado[1].nLes, nClass = mcEsc() ? 0 : mc.nClass;
    if (temLes) {
      yy = mcCartao(a.x, y, nClass ? cw : a.w, 230.0f, i18n("LESÕES"));
      for (int s = 0; s < 2; s++)
        for (int k = 0; k < mc.lado[s].nLes && yy < y + 200.0f; k++, yy += 30.0f) {
          const ArLesao *I = &mc.lado[s].les[k];
          snprintf(t, sizeof t, "%s%s%s", I->nome, I->tipo[0] ? " \xc2\xb7 " : "", I->tipo);
          { TxtLinha ts = txt_linha(TXT_G16B, I->status, !strcmp(I->status, "Out") ? 255 : 245, !strcmp(I->status, "Out") ? 138 : 163, !strcmp(I->status, "Out") ? 142 : 11, 255);
            TxtLinha tg = txt_linha_corta_cru(TXT_G18M, mc.lado[s].sigla, (int)((s ? r2 : r_) * 255), (int)((s ? g2 : g_) * 255), (int)((s ? b2 : b_) * 255), 255, 60.0f);
            float lw = (nClass ? cw : a.w) - 36.0f - 68.0f - ts.w - 12.0f;
            TxtLinha tl = txt_linha_corta_cru(TXT_G18M, t, TX, lw);
            txt_desenhar(tg, a.x + 18.0f, yy);
            txt_desenhar(tl, a.x + 18.0f + 68.0f, yy);
            txt_desenhar(ts, a.x + (nClass ? cw : a.w) - 18.0f - ts.w, yy + 2.0f); }
        }
    }
    if (nClass) {
      float sx = temLes ? a.x + cw + 16.0f : a.x, sw = temLes ? cw : a.w;
      yy = mcCartao(sx, y, sw, 230.0f, mc.classifTit[0] ? mc.classifTit : i18n("CLASSIFICAÇÃO"));
      for (int k = 0, pos = 0; k < mc.nClass && yy < y + 200.0f; k++, yy += 30.0f) {
        const ArClassLinha *C = &mc.classif[k];
        char ps[8];
        if (C->cab) { pos = 0; TxtLinha tc = txt_linha_corta_cru(TXT_G14B, C->time, 169, 182, 198, 255, sw - 36.0f); txt_desenhar(tc, sx + 18.0f, yy + 6.0f); continue; }
        snprintf(ps, sizeof ps, "%d", ++pos);
        { TxtLinha tn = txt_linha_corta_cru(C->destaque ? TXT_G20B : TXT_G18M, C->time, TX, sw - 196.0f), tv = txt_linha(C->destaque ? TXT_G20B : TXT_G18M, C->vd, TX);
          TxtLinha tp = txt_linha_cru(C->destaque ? TXT_G20B : TXT_G18M, ps, TX);
          float al = C->destaque ? 1.0f : 0.62f;
          if (C->destaque) gfx_cor((GfxRect){ sx + 10.0f, yy - 3.0f, sw - 20.0f, 28.0f }, 0.3f, 1, 1, 1, 0.07f);
          txt_desenhar_alpha(tp, sx + 18.0f, yy, al);
          txt_desenhar_alpha(tn, sx + 18.0f + 46.0f, yy, al);
          txt_desenhar_alpha(tv, sx + sw - 18.0f - tv.w, yy, al); }
      }
    }
    y += 230.0f + 16.0f;
  }
  // Local | Na TV | Arbitragem: tres colunas, cada uma com a linha forte e a de apoio (mockup).
  { float c3 = (a.w - 36.0f) / 3.0f, ky;
    char forte[3][140], apoio[3][160];
    const char *kick[3];
    int nJ = 0;
    kick[0] = i18n("LOCAL"); kick[1] = i18n("NA TV"); kick[2] = i18n("ARBITRAGEM");
    snprintf(forte[0], sizeof forte[0], "%s", mc.local[0] ? mc.local : "-");
    if (mc.publico > 0) snprintf(apoio[0], sizeof apoio[0], "%s%s%d", mc.cidade, mc.cidade[0] ? " \xc2\xb7 " : "", mc.publico);
    else snprintf(apoio[0], sizeof apoio[0], "%s", mc.cidade);
    // A TV vem "A · B · C": a primeira em destaque, o resto embaixo.
    { const char *sep = strstr(mc.tv, " \xc2\xb7 ");
      size_t n1 = sep ? (size_t)(sep - mc.tv) : strlen(mc.tv);
      if (n1 >= sizeof forte[1]) n1 = sizeof forte[1] - 1;
      memcpy(forte[1], mc.tv, n1); forte[1][n1] = 0;
      if (!forte[1][0]) snprintf(forte[1], sizeof forte[1], "-");
      snprintf(apoio[1], sizeof apoio[1], "%s", sep ? sep + 4 : ""); }
    if (mc.juizes[0]) { nJ = 1; for (const char *p = mc.juizes; (p = strstr(p, ", ")) != NULL; p += 2) nJ++; }
    if (nJ) snprintf(forte[2], sizeof forte[2], i18n("%d árbitros"), nJ); else snprintf(forte[2], sizeof forte[2], "-");
    snprintf(apoio[2], sizeof apoio[2], "%s", mc.juizes);
    gfx_cor((GfxRect){ a.x, y, a.w, 120.0f }, 20.0f / 120.0f, 1, 1, 1, 0.045f);
    for (int k = 0; k < 3; k++) {
      float cx = a.x + 18.0f + c3 * (float)k, cwid = c3 - 16.0f;
      TxtLinha tk = txt_linha_corta(TXT_G14B, kick[k], 169, 182, 198, 255, cwid);
      TxtLinha tf = txt_linha_corta_cru(TXT_G20B, forte[k], TX, cwid);
      txt_desenhar(tk, cx, y + 16.0f); ky = y + 16.0f + tk.h + 10.0f;
      txt_desenhar(tf, cx, ky); ky += tf.h + 4.0f;
      if (apoio[k][0]) { TxtLinha ta = txt_linha_corta_cru(TXT_G18R, apoio[k], 169, 182, 198, 255, cwid); txt_desenhar(ta, cx, ky); }
    } }
  gfx_sem_recorte();
}

// Destaques: os clipes da ESPN (OK toca; o link do jogo volta no fim).
static void ptVideo(int a, int b) { (void)b; coluna = 2; mcNoChip = 0; mcFocoVid = a; mcTocarVideo(a); }
static void mcVideos(GfxRect a, GfxRect clip) {
  float cw = (a.w - 18.0f) * 0.5f, th = cw * 9.0f / 16.0f, ch = th + 86.0f, y;
  if (mcFocoVid > mc.nVid) mcFocoVid = mc.nVid;
  { float alvoY = (float)((mcFocoVid == mc.nVid ? mc.nVid + 1 : mcFocoVid) / 2) * (ch + 18.0f);
    if (alvoY - mcRolar > a.h - ch) mcRolar = alvoY - (a.h - ch);
    if (alvoY < mcRolar) mcRolar = alvoY;
    if (mcRolar < 0.0f) mcRolar = 0.0f; }
  gfx_recorte(a.x - 16.0f, a.y, a.w + 32.0f, a.h);
  if (!mc.nVid) { TxtLinha t = txt_linha(TXT_G18M, i18n("A ESPN ainda não tem clipes deste jogo."), 169, 182, 198, 255); txt_desenhar(t, a.x, a.y + 10.0f); }
  // "Mais no LegacyTube", embaixo da grade (mockup).
  { const char *rb = i18n("Mais destaques no LegacyTube");
    float bw2 = botao_largura(rb, "aj_video", 0), bh2 = botaoH();
    float by2 = (mc.nVid ? a.y + (float)((mc.nVid + 1) / 2) * (ch + 18.0f) - mcRolar + 4.0f : a.y + 56.0f);
    if (by2 + bh2 > a.y && by2 < a.y + a.h) {
      botao_pilula((GfxRect){ a.x, by2, bw2, bh2 }, rb, "aj_video", coluna == 2 && !mcNoChip && mcFocoVid == mc.nVid ? 1.0f : 0.0f, 0, 0, 1.0f);
      // A nota do mockup ao lado do botao: o que acontece com o link do jogo.
      { float nw = a.w - bw2 - 24.0f;
        if (nw > 160.0f) { TxtLinha tn = txt_linha_corta(TXT_G16B, i18n("Um clipe pausa o link do jogo; ele volta quando o clipe termina."), 140, 150, 165, 255, nw);
          txt_desenhar(tn, a.x + bw2 + 24.0f, by2 + (bh2 - tn.h) * 0.5f); } }
      if (!fechando) alvo((GfxRect){ a.x, by2, bw2, bh2 }, clip, NULL, ptMaisLt, 0, 0);
    } }
  for (int i = 0; i < mc.nVid; i++) {
    const ArVideo *V = &mc.vid[i];
    GfxRect c;
    GLuint tex;
    y = a.y + (float)(i / 2) * (ch + 18.0f) - mcRolar;
    if (y + ch < a.y || y > a.y + a.h) continue;
    c = (GfxRect){ a.x + (float)(i % 2) * (cw + 18.0f), y, cw, ch };
    gfx_cor(c, 20.0f / ch, 1, 1, 1, 0.04f);
    tex = V->thumb[0] ? tex_obter_larg(V->thumb, cw) : 0;
    if (tex) gfx_rect((GfxRect){ c.x, c.y, cw, th }, tex, GFX_CARD, 0, 0, 0, 20.0f / th, 1, 1, 1, 1.0f);
    else gfx_cor((GfxRect){ c.x, c.y, cw, th }, 20.0f / th, 0.11f, 0.16f, 0.24f, 1.0f);
    gfx_cor((GfxRect){ c.x + cw * 0.5f - 30.0f, c.y + th * 0.5f - 30.0f, 60.0f, 60.0f }, 0.5f, 0.02f, 0.03f, 0.05f, 0.65f);
    gfx_icone((GfxRect){ c.x + cw * 0.5f - 13.0f, c.y + th * 0.5f - 13.0f, 26.0f, 26.0f }, "aj_play", 1, 1, 1, 1);
    if (V->dur[0]) {
      TxtLinha td = txt_linha(TXT_G14B, V->dur, TX);
      gfx_cor((GfxRect){ c.x + cw - td.w - 30.0f, c.y + th - 40.0f, td.w + 18.0f, 28.0f }, 0.3f, 0.02f, 0.03f, 0.05f, 0.75f);
      txt_desenhar(td, c.x + cw - td.w - 21.0f, c.y + th - 26.0f - td.h * 0.5f);
    }
    txt_bloco_corta_cru(TXT_G18M, V->titulo, 244, 247, 251, c.x + 16.0f, c.y + th + 12.0f, cw - 32.0f, 24.0f, 1.0f, 2);
    if (coluna == 2 && !mcNoChip && i == mcFocoVid) gfx_anel(c, 20.0f / ch, 2.5f, 1, 1, 1, 0.85f);
    if (!fechando) alvo(c, clip, NULL, ptVideo, i, 0);
  }
  gfx_sem_recorte();
}

// O conteudo da aba (tudo menos Links), na area `a` do painel.
static void mcConteudo_(GfxRect a, GfxRect clip);
// The Shots tab was drawn for a TV: on touch screens it goes in the larger layer of the Arena pages.
static void mcConteudo(GfxRect a, GfxRect clip) {
  float fora = gfx_escala(), q = (celular() || estreita()) && mcVer && mcAbaValida() == MC_QUADRA ? acE() / fora : 1.0f;
  if (q <= 1.01f) { mcConteudo_(a, clip); return; }
  gfx_escala_sair(acE()); camadaQ = q;
  mcConteudo_((GfxRect){ a.x / q, a.y / q, a.w / q, a.h / q }, (GfxRect){ clip.x / q, clip.y / q, clip.w / q, clip.h / q });
  gfx_escala_sair(fora); camadaQ = 1.0f;
}
static void mcConteudo_(GfxRect a, GfxRect clip) {
  float ch;
  if (!mcVer) {
    TxtLinha t = txt_linha(TXT_G18M, i18n(mcCarreg ? "Carregando dados da ESPN…" : "Sem dados da ESPN para este jogo."), 169, 182, 198, 255);
    txt_desenhar(t, a.x, a.y + 10.0f);
    return;
  }
  ch = mcChipsDesenhar(a.x, a.y, a.w, clip);
  a.y += ch; a.h -= ch;
  switch (mcAbaValida()) {
    case MC_LANCES: mcLances(a); break;
    case MC_BOX:    mcBox(a); break;
    case MC_TIMES:  { float mx = mcTimesConteudoH() - a.h; if (mcRolar > mx) mcRolar = mx > 0 ? mx : 0; mcTimes(a); } break;
    case MC_INFO:   { float mx = mcInfoConteudoH(a.w) - a.h; if (mcRolar > mx) mcRolar = mx > 0 ? mx : 0; mcInfo(a); } break;
    case MC_VIDEOS: mcVideos(a, clip); break;
    case MC_QUADRA: mcQuadra(a, clip); break;
    default: break;
  }
}

// --- teclas do conteudo (coluna 2) ----------------------------------------------
// Quantos itens focaveis a lista da aba tem (lances, linhas do box, videos).
static int mcItens(void) {
  if (mcAba == MC_LANCES) { static int idx[AR_P_JOGADAS]; return mcLancesFiltrados(idx, AR_P_JOGADAS); }
  if (mcAba == MC_BOX) { const ArPartLado *L = &mc.lado[mcLadoBox ? 1 : 0]; return L->nAtl + 2; }
  if (mcAba == MC_QUADRA) return mcEsc() ? 0 : 1;   // a onda: Esquerda/Direita andam no jogo
  if (mcAba == MC_VIDEOS) return mc.nVid + 1;   // + "Mais no LegacyTube"
  return 0;
}
// 1 = a tecla ficou no conteudo; 0 = sai (para as abas, ou fecha o painel).
static int mcTecla(SDL_Keycode k) {
  char r[12][24];
  int nc = mcChips(r, 12), ni = mcItens(), rolaLivre = mcAba == MC_TIMES || mcAba == MC_INFO;
  if (mcAba == MC_QUADRA && !mcNoChip && qdTecla(k)) return 1;
  switch (k) {
    case SDLK_UP:
      if (rolaLivre && !mcNoChip) { if (mcRolar > 0.0f) { mcRolar -= 120.0f; if (mcRolar < 0.0f) mcRolar = 0.0f; return 1; } if (nc) { mcNoChip = 1; return 1; } return 0; }
      if (!mcNoChip) {
        int passo = mcAba == MC_VIDEOS ? 2 : 1;
        if (mcFoco - passo >= 0 && mcAba != MC_VIDEOS) { mcFoco -= passo; return 1; }
        if (mcAba == MC_VIDEOS && mcFocoVid == mc.nVid && mc.nVid) { mcFocoVid = mc.nVid - 1; return 1; }
        if (mcAba == MC_VIDEOS && mcFocoVid - 2 >= 0) { mcFocoVid -= 2; return 1; }
        if (nc) { mcNoChip = 1; return 1; }
      }
      return 0;
    case SDLK_DOWN:
      if (mcNoChip) { if (ni || rolaLivre) { mcNoChip = 0; return 1; } return 1; }
      if (rolaLivre) { mcRolar += 120.0f; return 1; }
      if (mcAba == MC_VIDEOS) { if (mcFocoVid + 2 < mc.nVid) mcFocoVid += 2; else mcFocoVid = mc.nVid; return 1; }
      if (mcFoco + 1 < ni) mcFoco++;
      return 1;
    case SDLK_LEFT:
      if (mcNoChip && mcFocoChip > 0) { mcFocoChip--; return 1; }
      if (!mcNoChip && mcAba == MC_VIDEOS && (mcFocoVid % 2) == 1) { mcFocoVid--; return 1; }
      return 0;
    case SDLK_RIGHT:
      if (mcNoChip && mcFocoChip + 1 < nc) { mcFocoChip++; return 1; }
      if (!mcNoChip && mcAba == MC_VIDEOS && (mcFocoVid % 2) == 0 && mcFocoVid + 1 < mc.nVid) { mcFocoVid++; return 1; }
      return 0;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (mcNoChip) { mcAtivarChip(mcFocoChip); return 1; }
      if (mcAba == MC_VIDEOS) { if (mcFocoVid >= mc.nVid) mcMaisLegacyTube(); else mcTocarVideo(mcFocoVid); return 1; }
      return 1;
    default: return 0;
  }
}
// DIREITA sem para onde andar no conteudo (o mini player volta a tela cheia).
static int mcDireitaLivre(void) {
  char r[12][24];
  int nc = mcChips(r, 12);
  if (mcNoChip) return mcFocoChip + 1 >= nc;
  if (mcAba == MC_QUADRA) return 0;
  if (mcAba == MC_VIDEOS) return mcFocoVid >= mc.nVid || (mcFocoVid % 2) == 1 || mcFocoVid + 1 >= mc.nVid;
  return 1;
}

// O clipe escolhido: a app toca (jogosui_pediu_video) e, no fim, volta o link do jogo.
static void mcTocarVideo(int i) {
  if (i < 0 || i >= mc.nVid) return;
  snprintf(mcPedidoUrl, sizeof mcPedidoUrl, "%s", mc.vid[i].url);
  snprintf(mcPedidoTit, sizeof mcPedidoTit, "%s", mc.vid[i].titulo);
}
int jogosui_pediu_video(char *url, size_t nu, char *titulo, size_t nt) {
  if (!mcPedidoUrl[0]) return 0;
  snprintf(url, nu, "%s", mcPedidoUrl);
  snprintf(titulo, nt, "%s", mcPedidoTit);
  mcPedidoUrl[0] = 0;
  return 1;
}
