// LEGACYMUSIC V3: the charts. What is a hit in a country or in the world: a tab of the TV, a page
// from Explore on a phone, the first row of Home, and the label in the player. The lists come from
// lmcharts.h; the songs play from the person's own sources.

enum { CF_PAIS = 0, CF_MUNDO, CF_OUTRO, CF_SOBE, CF_ALBUNS, CF_ESCOLHE, CF_N };   // tl.filtro
static int chFonte; static char chPais[3];   // what the person chose; no country: the one of this device
static int chLido;
#define CH_ARQ "legacymusic-charts.txt"
static void chCfg(void) {
  char *t;
  if (chLido) return;
  chLido = 1;
  if (!(t = dados_ler(CH_ARQ))) return;
  if (t[0] >= '0' && t[0] < '0' + LMC_FONTES) chFonte = t[0] - '0';
  if (t[0] && t[1] == '\t' && isupper((unsigned char)t[2]) && isupper((unsigned char)t[3])) snprintf(chPais, sizeof chPais, "%.2s", t + 2);
  free(t);
}
static void chGravar(void) { char t[16]; snprintf(t, sizeof t, "%d\t%s\n", chFonte, chPais); dados_gravar(CH_ARQ, t); }
static const char *chCasa(void) {   // the country of LegacyMusic, or of this device
  static char c[3];
  static Uint32 em;
  if (!c[0] || agoraT - em > 3000u) {
    char p[24];
    const char *a;
    em = agoraT;
    legacytube_acao_pais("x", LT_MUSICA, p, sizeof p);
    a = strchr(p, '@');
    if (a) a += a[1] == '~' ? 2 : 1;
    snprintf(c, sizeof c, "%.2s", a && strlen(a) >= 2 ? a : "US");
  }
  return c;
}
static const char *chMeu(void) { chCfg(); return chPais[0] ? chPais : chCasa(); }
static const char *chAqui(void) { return tl.t == T_CHARTS && tl.id[0] ? tl.id : chMeu(); }   // a card of Explore may have opened another country
static const char *chOutro(const char *p) { return strcmp(p, "US") ? "US" : strcmp(chCasa(), "US") ? chCasa() : "JP"; }
static const char *chNome(const char *p) { return strcmp(p, LMC_MUNDO) ? i18n(lmc_pais_nome(p)) : i18n("Mundo"); }
static const char *chFonteNome(int f) { return f == LMC_APPLE ? "Apple Music" : f == LMC_SPOTIFY ? "Spotify" : f == LMC_DEEZER ? "Deezer" : "YouTube Music"; }

// Who went up the most, from the list that says it by itself; else from the comparison with yesterday.
static LmcLista chSobe;
static int chPorSalto(const void *a, const void *b) {
  const int *x = a, *y = b;
  return y[1] != x[1] ? y[1] - x[1] : x[0] - y[0];
}
static const LmcLista *chSubindo(const char *p, int *est) {
  static char de[3]; static unsigned ger; static const LmcLista *era;
  const LmcLista *l = lmc_ver(LMC_SPOTIFY, LMC_MUSICAS, p);
  int o[LMC_MAX][2], n = 0;
  *est = LT_PRONTO;
  if (!l && lmc_estado(LMC_SPOTIFY, LMC_MUSICAS, p) != LT_ERRO) { *est = LT_CARREGANDO; return NULL; }
  if (!l && !(l = lmc_melhor(LMC_APPLE, p, est))) return NULL;
  if (chSobe.fx && ger == lmc_geracao() && era == l && !strcmp(de, p)) return &chSobe;
  if (!chSobe.fx) { chSobe.fx = calloc(LMC_MAX, sizeof *chSobe.fx); chSobe.lg = calloc(LMC_MAX, sizeof *chSobe.lg); if (!chSobe.fx || !chSobe.lg) { free(chSobe.fx); free(chSobe.lg); memset(&chSobe, 0, sizeof chSobe); return NULL; } }
  ger = lmc_geracao(); era = l; snprintf(de, sizeof de, "%s", p);
  for (int i = 0; i < l->n; i++) if (l->lg[i].novo || (l->lg[i].mud != LMC_SEM && l->lg[i].mud > 0)) { o[n][0] = i; o[n++][1] = l->lg[i].novo ? LMC_MAX - i : l->lg[i].mud; }
  qsort(o, (size_t)n, sizeof *o, chPorSalto);
  for (int i = 0; i < n; i++) { chSobe.fx[i] = l->fx[o[i][0]]; chSobe.lg[i] = l->lg[o[i][0]]; }
  chSobe.n = n; chSobe.fonte = l->fonte; chSobe.tipo = l->tipo; chSobe.em = l->em; chSobe.dia = l->dia; snprintf(chSobe.pais, sizeof chSobe.pais, "%s", p);
  return &chSobe;
}
static const LmcLista *chLista(int f, const char *p, int *est) {
  int e;
  if (!est) est = &e;
  chCfg();
  if (f == CF_SOBE) return chSubindo(p, est);
  if (f == CF_ALBUNS) { const LmcLista *l = lmc_ver(LMC_APPLE, LMC_ALBUNS, p); *est = l ? LT_PRONTO : lmc_estado(LMC_APPLE, LMC_ALBUNS, p); return l; }
  return lmc_melhor(chFonte, f == CF_MUNDO ? LMC_MUNDO : f == CF_OUTRO ? chOutro(p) : p, est);
}
static void chTitulo(int f, const char *p, char *d, size_t n) {
  if (f == CF_MUNDO) snprintf(d, n, "%s", i18n("Top 50 do mundo"));
  else snprintf(d, n, f == CF_SOBE ? i18n("Subindo: %s") : f == CF_ALBUNS ? i18n("Álbuns em alta: %s") : i18n("Sucessos: %s"), chNome(f == CF_OUTRO ? chOutro(p) : p));
}
static void chQuando(const LmcLista *l, char *d, size_t n) {
  long long ag = (long long)time(NULL), k = (ag - l->em) / 86400;
  if (l->dia == lmc_dia(ag)) snprintf(d, n, "%s", i18n("atualizada hoje"));
  else if (l->dia == lmc_dia(ag - 86400)) snprintf(d, n, "%s", i18n("atualizada ontem"));
  else snprintf(d, n, i18n("atualizada há %d dias"), (int)(k < 2 ? 2 : k > 999 ? 999 : k));
}
static void chLugarTxt(const LmcOnde *o, char *d, size_t n) {   // "Number 1 in the Philippines"
  if (!strcmp(o->pais, "PH")) snprintf(d, n, i18n("Número %d nas Filipinas"), o->pos);
  else if (!strcmp(o->pais, LMC_MUNDO)) snprintf(d, n, i18n("Número %d no mundo"), o->pos);
  else snprintf(d, n, i18n("Número %d: %s"), o->pos, chNome(o->pais));
}

static void menuAbrir(int qual);
static void filaSuja(void) { filaLida = 0; }

// --- playing and keeping them ---------------------------------------------------------------------
// The songs are looked for one after the other while the first ones already play.
static struct { LmpFaixa *v; int n, i, falta, comecou, avisou; char nome[140], chave[16]; Uint32 em; } chJob[2];   // 0 plays, 1 fills a playlist
static struct { int que; LmpFaixa f; int k, fase; Uint32 em; char q[300]; } chEsp;   // 1 the menu of a song, 2 the page of an album
static void chParar(void) { free(chJob[0].v); memset(&chJob[0], 0, sizeof chJob[0]); }
static void chCancelar(void) { chParar(); chEsp.que = 0; }   // another music was chosen
static int chNaLib(const LmpFaixa *f, LmpFaixa *o) {   // the person has the song itself
  libLer();
  for (int i = 0; i < nLib; i++) if (tolower((unsigned char)lib[i].titulo[0]) == tolower((unsigned char)f->it.titulo[0]) && lmc_mesma(f->it.titulo, f->it.canal, lib[i].titulo, lib[i].artista)) { daLib(&lib[i], o); return 1; }
  return 0;
}
static int chAchar(const LmpFaixa *f, LmpFaixa *o, int listas) {   // as lmc_par. listas: only what a playlist may keep
  if (!listas && chNaLib(f, o)) return 1;
  if (!legacytube_disponivel()) return -1;
  return lmc_par(f, o);
}
static void chTrabalho(int qual, const LmcLista *l, int k, int alea, const char *nome) {
  int n = l->n - k;
  LmpFaixa *v = n > 0 ? malloc(sizeof *v * (size_t)n) : NULL;
  if (!v) return;
  memcpy(v, l->fx + k, sizeof *v * (size_t)n);
  if (alea) { srand((unsigned)SDL_GetTicks()); for (int i = n - 1; i > 0; i--) { int j = rand() % (i + 1); LmpFaixa t = v[i]; v[i] = v[j]; v[j] = t; } }
  free(chJob[qual].v); memset(&chJob[qual], 0, sizeof chJob[qual]);
  chJob[qual].v = v; chJob[qual].n = n; chJob[qual].em = SDL_GetTicks();
  snprintf(chJob[qual].nome, sizeof chJob[qual].nome, "%s", nome);
}
static void chTocar(const LmcLista *l, int k, int alea, const char *nome) {
  if (!l || k < 0 || k >= l->n) return;
  pend.id[0] = 0; chEsp.que = 0;
  chTrabalho(0, l, k, alea, nome);
}
static void chSalvar(const LmcLista *l, const char *nome) {
  char t[100];
  int i;
  if (!l || !l->n) return;
  if (!legacytube_disponivel()) { ilha_avisar("lmch", ILHA_INFO, "aj_music", i18n("Catálogo online disponível no Android; use Biblioteca ou Meu servidor."), 4000u, 0); return; }
  if (chJob[1].v) return;   // one at a time
  snprintf(t, sizeof t, "%.90s", nome);
  if ((i = lmcol_criar(t)) < 0) { ilha_avisar("lmlista", ILHA_ERRO, "aj_list-music", i18n("Você já tem 20 playlists. Apague uma para criar outra."), 4000u, 0); return; }
  chTrabalho(1, l, 0, 0, t);
  snprintf(chJob[1].chave, sizeof chJob[1].chave, "%s", lmcol_lista(i)->chave);
  ilha_avisar("lmch", ILHA_INFO, "aj_list-plus", i18n("Procurando nas suas fontes…"), 3000u, 0);
}
// The same chart saved twice: the new playlist goes when another one has the same name and the same songs.
static int chRepetida(void) {
  int i = lmcol_achar(chJob[1].chave), n = lmcol_listas();
  const LmcolLista *a = lmcol_lista(i), *b;
  if (i < 0 || !a || !a->n) return 0;
  for (int j = 0; j < n; j++) {
    int k = 0;
    if (j == i || !(b = lmcol_lista(j)) || b->n != a->n || strcmp(b->nome, a->nome)) continue;
    while (k < a->n && !strcmp(a->fx[k].it.id, b->fx[k].it.id)) k++;
    if (k == a->n) { lmcol_apagar(i); return 1; }
  }
  return 0;
}
static void chFim(int q) {
  char t[200];
  if (q == 1 && chJob[1].comecou && chRepetida()) ilha_avisar("lmlista", ILHA_INFO, "aj_list-music", i18n("Já está nesta playlist."), 3000u, 0);
  else if (q == 1 && chJob[1].comecou) { snprintf(t, sizeof t, i18n("Adicionada a %s"), chJob[1].nome); ilha_avisar("lmlista", ILHA_OK, "aj_check", t, 3000u, 0); }
  else if (!chJob[q].comecou) ilha_avisar("lmch", ILHA_ERRO, "aj_music", chJob[q].n == 1 ? i18n("Não achei esta música nas suas fontes.") : i18n("Não deu para carregar. Tente de novo."), 4000u, 0);
  else if (chJob[q].falta) { snprintf(t, sizeof t, i18n("Puladas, sem fonte: %d"), chJob[q].falta); ilha_avisar("lmch", ILHA_INFO, "aj_music", t, 3600u, 0); }
  free(chJob[q].v); memset(&chJob[q], 0, sizeof chJob[q]);
}
static int chMinha(void) {   // what plays now still came from here
  LtItem c;
  if (!lmus_atual(&c)) return 0;
  for (int i = 0; i < chJob[0].i; i++) if (!strcmp(chJob[0].v[i].it.id, c.id)) return 1;
  return 0;
}
static void chJobPasso(int q) {
  static LtItem junto[LM_FILA_MAX];
  int m = 0;
  if (!chJob[q].v) return;
  if (!q && chJob[0].comecou && !chMinha()) { chParar(); return; }   // the person went on to something else
  for (int volta = 0; volta < (chJob[q].comecou ? 4 : LMC_MAX) && chJob[q].i < chJob[q].n; volta++) {
    LmpFaixa o, *f = &chJob[q].v[chJob[q].i];
    int r = chAchar(f, &o, q);
    if (!r) {
      for (int k = 1; k < 3 && chJob[q].i + k < chJob[q].n; k++) if (legacytube_disponivel()) (void)lmc_par(&f[k], NULL);   // the next ones meanwhile
      break;
    }
    chJob[q].i++;
    if (r < 0) {
      chJob[q].falta++; f->it.id[0] = 0;
      if (!q && chJob[0].i == 1 && chJob[0].n > 1 && legacytube_disponivel()) ilha_avisar("lmch", ILHA_INFO, "aj_music", i18n("Não achei esta música nas suas fontes."), 3200u, 0);
      continue;
    }
    *f = o;
    if (q) { int i = lmcol_achar(chJob[1].chave); if (i < 0) { free(chJob[1].v); memset(&chJob[1], 0, sizeof chJob[1]); return; } if (lmcol_por(i, &o, 1) > 0) chJob[1].comecou = 1; }
    else if (!chJob[0].comecou) { if (m < LM_FILA_MAX) { mapaPor(&o); junto[m++] = o.it; } }
    else { mapaPor(&o); if (!lmus_fila_adicionar(&o.it)) { chJob[0].i = chJob[0].n; chJob[0].falta = 0; } filaSuja(); }
  }
  if (m) {   // everything that is known already goes in at once
    chJob[0].comecou = 1;
    snprintf(deOnde, sizeof deOnde, "%s", chJob[0].nome);
    if (lmus_aleatorio()) lmus_aleatorio_alternar();   // the order is the one of the list, or already mixed here
    lmus_tocar_lista(junto, m, 0);
    filaSuja();
  } else if (!q && !chJob[0].comecou && !chJob[0].avisou && SDL_GetTicks() - chJob[0].em > 700u) { chJob[0].avisou = 1; ilha_avisar("lmch", ILHA_INFO, "aj_search", i18n("Procurando nas suas fontes…"), 2600u, 0); }
  if (chJob[q].i >= chJob[q].n) chFim(q);
}
static void chMenu(const LmpFaixa *f, int k) { chEsp.que = 1; chEsp.f = *f; chEsp.k = k; chEsp.fase = fase; chEsp.em = agoraT; ilha_avisar("lmch", ILHA_INFO, "aj_search", i18n("Procurando nas suas fontes…"), 1800u, 0); }
static void chAlbum(const LmpFaixa *f) {
  if (!legacytube_disponivel()) return;
  chEsp.que = 2; chEsp.f = *f; chEsp.fase = fase; chEsp.em = agoraT;
  snprintf(chEsp.q, sizeof chEsp.q, "?d:%.160s %.90s", f->it.titulo, f->it.canal);
  lmp_repetir(chEsp.q);
}
static void chEspPasso(void) {
  if (!chEsp.que) return;
  if (chEsp.fase != fase || ov || agoraT - chEsp.em > 15000u) { chEsp.que = 0; return; }
  if (chEsp.que == 1) {
    LmpFaixa o;
    int r = chAchar(&chEsp.f, &o, 0);
    if (!r) return;
    chEsp.que = 0;
    if (r < 0) { ilha_avisar("lmch", ILHA_ERRO, "aj_music", i18n("Não achei esta música nas suas fontes."), 3200u, 0); return; }
    mf = o; mCtx = CTX_LISTA; mK = chEsp.k; menuAbrir(OV_MENU);
  } else {
    const LmpPagina *p = lmp_pagina(chEsp.q);
    int m = -1;
    if (!p && lmp_estado(chEsp.q) != LT_ERRO) return;
    chEsp.que = 0;
    for (int i = 0; p && i < p->nCt[0] && m < 0; i++) if (lmc_mesma(p->ct[0][i].tit, p->ct[0][i].quem, chEsp.f.it.titulo, chEsp.f.it.canal)) m = i;
    if (m < 0) { ilha_avisar("lmch", ILHA_INFO, "aj_disc-3", i18n("Nenhum resultado encontrado."), 3200u, 0); return; }
    { char id[64], t[140]; snprintf(id, sizeof id, "%s", p->ct[0][m].id); snprintf(t, sizeof t, "%s", p->ct[0][m].tit); ir(T_PAG, id, t); }
  }
}
// Every picture, with LegacyMusic open or not: the queue goes on filling while the person is elsewhere.
void lmnovo_ui_fundo(void) { lmc_passo(); chJobPasso(0); chJobPasso(1); }

// --- pieces --------------------------------------------------------------------------------------------
static void chFoto(const LmcLista *l, int i, GfxRect r, float raio) {
  if (r.y < LH && r.y + r.h > 0.0f && r.x < LW && r.x + r.w > 0.0f && !l->fx[i].it.capa[0] && l->tipo == LMC_MUSICAS && legacytube_disponivel()) (void)lmc_par(&l->fx[i], NULL);   // that list has no pictures: the song's own
  foto(l->fx[i].it.capa, r, raio, 0);
}
static float chPilula(int id, float x, float y, float lim, const char *s, float px, int centro) {   // the gold label; returns its height
  float h = X(px * 2.1f), ic = X(px * 1.15f), w;
  TxtEstilo e = E(px, 1);
  int f = id && emFoco(id);
  GfxRect r;
  while (px > 10.0f && larg(e, s) + ic + X(px * 2.1f) > lim) { px -= 1.0f; e = E(px, 1); }
  w = fminf(lim, larg(e, s) + ic + X(px * 2.1f));
  r = (GfxRect){ centro ? x - w * 0.5f : x, y, w, h };
  if (f) { gfx_cor(r, 0.5f, 1, 1, 1, 1); gfx_anel_fora(r, 0.5f, X(2), X(2.2f), 1, 1, 1, 1); }
  else { gfx_cor(r, 0.5f, 0.42f, 0.25f, 0.07f, 0.80f); gfx_vidro_aro(r, 0.5f, 1.4f, 1.0f, 0.78f, 0.46f, 0.45f); }
  ico("aj_flame", r.x + X(px * 0.8f) + ic * 0.5f, y + h * 0.5f, ic, f ? CP : COURO, 1.0f);
  TT(e, s, r.x + X(px * 1.25f) + ic, y + (h - altE(e)) * 0.5f, w - ic - X(px * 2.0f), f ? CP : COURO, 1.0f, 0);
  if (id) item(id, r);
  return h;
}
static const float NL[10] = { 0.853f, 0.545f, 0.797f, 0.816f, 0.855f, 0.787f, 0.821f, 0.735f, 0.823f, 0.821f };   // the digits of lms_n*.png in their square
static void numero(int n, float esq, float base, float h, float lim) {   // the large outlined place, from `esq`; no wider than `lim`
  char t[8], ic[8] = "lms_n0";
  float w = 0.0f, q = h / 0.92f, g = 0.05f, x;
  snprintf(t, sizeof t, "%d", n);
  for (char *c = t; *c; c++) w += NL[*c - '0'] + (c[1] ? g : 0.0f);
  if (w * q > lim) q = lim / w;
  x = esq;
  for (char *c = t; *c; c++) {
    float d = NL[*c - '0'] * q;
    ic[5] = *c;
    gfx_icone((GfxRect){ x + d * 0.5f - q * 0.5f, base - q * 0.96f, q, q }, ic, 1, 1, 1, 0.66f);
    x += d + g * q;
  }
}
static void numCartao(int id, const LmcLista *l, int i, float x, float y, float w, float nw) {   // the place, and the cover over it
  const LtItem *t = &l->fx[i].it;
  GfxRect r = { x + nw, y, w, w };
  int f = emFoco(id);
  TxtEstilo e = E(w > X(150) ? 15 : 14, 1);
  item(id, (GfxRect){ x, y, nw + w, altCartao(w) });
  if (cel() && l->tipo == LMC_MUSICAS) ponteiro_alvo_segurar(ptMenuFaixa);
  if (x > LW || x + nw + w < 0.0f || y > LH || y + altCartao(w) < 0.0f) return;
  numero(i + 1, x, y + w - X(1), w * 0.80f, nw + w * (i < 9 ? 0.40f : 0.34f));
  if (f) sombra(r, 0.06f, X(26));
  chFoto(l, i, r, X(10) / w);
  if (f) gfx_anel_fora(r, X(10) / w, X(2.4f), X(2.8f), 1, 1, 1, 1.0f);
  if (tocaAgora(t->id) && t->id[0]) { gfx_cor((GfxRect){ r.x + w - X(40), y + w - X(40), X(32), X(32) }, 0.5f, 0, 0, 0, 0.62f); barras(r.x + w - X(31), y + w - X(24), X(15), CA(), lmus_estado() == LM_TOCANDO); }
  y += w + X(f ? 14 : 12);
  TT(e, t->titulo, r.x, y, w, CW, 1.0f, 0); TT(E(13.5f, 0), t->canal, r.x, y + altE(e) + X(3), w, CW, 0.62f, 0);
}
static void chFon(int r, const LmcLista *l, const char *nome) { fon[r].c = NULL; fon[r].f = l->fx; fon[r].n = l->n; fon[r].nome = nome; fon[r].p = NULL; fon[r].propria = -1; }
// The row of Home. Row CH_FIL of the page.
#define CH_FIL 4
static float chFileira(float y) {
  const LmcLista *l = chLista(CF_PAIS, chMeu(), NULL);
  static char nome[160];
  float w = cartW(), nw = w * 0.46f, g = w * 0.09f, x0 = mE(), y0 = y, max;
  if (!l || !l->n) return 0.0f;
  if (!strcmp(l->pais, "PH")) snprintf(nome, sizeof nome, "%s", i18n("Sucessos nas Filipinas")); else snprintf(nome, sizeof nome, i18n("Sucessos: %s"), chNome(l->pais));
  chFon(CH_FIL, l, nome);
  y += titulo(CH_FIL, nome, x0, y, LW - x0 - mD(), 0);
  max = fmaxf(0.0f, (float)l->n * (w + nw + g) - g - (LW - x0 - mD()));
  tl.h[CH_FIL] = anim_clamp(tl.h[CH_FIL], 0.0f, max);
  for (int i = 0; i < l->n; i++) {
    float x = x0 + (w + nw + g) * (float)i - tl.h[CH_FIL];
    if (x < -LW * 0.6f || x > LW * 1.5f) continue;
    numCartao(ID(CH_FIL, i), l, i, x, y, w, nw);
  }
  return y - y0 + altCartao(w);
}
static void chMudou(const LmcLugar *g, float cx, float cy, int f) {   // went up, went down, the same, new
  char t[16];
  TxtEstilo e = E(13, 1);
  if (g->novo) {
    const char *s = i18n("NOVO");
    TxtEstilo b = cabe(10.5f, 8, 1, s, X(44));
    float w = fminf(larg(b, s), X(44)) + X(10);
    gfx_cor((GfxRect){ cx - w * 0.5f, cy - X(9), w, X(18) }, 0.36f, 1.0f, 0.80f, 0.54f, 1.0f);
    TT(b, s, cx, cy - altE(b) * 0.5f, w, CP, 1.0f, 1);
    return;
  }
  if (g->mud == LMC_SEM) return;
  if (!g->mud) { gfx_cor((GfxRect){ cx - X(6), cy - X(1.2f), X(12), X(2.4f) }, 0.5f, f ? 0.1f : 1, f ? 0.1f : 1, f ? 0.1f : 1, 0.42f); return; }
  snprintf(t, sizeof t, "%s%d", g->mud > 0 ? "\xE2\x96\xB2" : "\xE2\x96\xBC", abs(g->mud));
  TT(e, t, cx, cy - altE(e) * 0.5f, X(54), g->mud > 0 ? f ? (Cor){ 18, 132, 66 } : (Cor){ 104, 226, 150 } : f ? (Cor){ 190, 40, 36 } : (Cor){ 255, 126, 116 }, 1.0f, 1);
}
static int chSabeMud(const LmcLista *l) {   // some line says how it moved
  for (int i = 0; i < l->n; i++) if (l->lg[i].novo || l->lg[i].mud != LMC_SEM) return 1;
  return 0;
}
static int chMudCol;   // chSabeMud of the list being drawn: without it the column closes
static void chLinha(int id, const LmcLista *l, int i, float x, float y, float w, float h, int comDias) {
  const LmpFaixa *f = &l->fx[i];
  GfxRect r = { x, y, w, X(h) };
  int fo = emFoco(id), toca = f->it.id[0] && tocaAgora(f->it.id);
  Cor c = fo ? CP : CW;
  float cy = y + X(h) * 0.5f, q = X(h - 14), px, dir = x + w - X(14), ap = w < X(330) ? 0.84f : 1.0f;
  char t[60];
  item(id, r);
  if (cel()) ponteiro_alvo_segurar(ptMenuFaixa);
  if (y > LH || y + X(h) < 0.0f) return;
  if (fo) gfx_cor(r, ra(r, 14), 1, 1, 1, 1.0f);
  if (toca) barras(x + X(28) * ap - X(8), cy, X(17), fo ? CP : CA(), lmus_estado() == LM_TOCANDO);
  else { snprintf(t, sizeof t, "%d", i + 1); TT(E(20, 1), t, x + X(28) * ap, cy - altE(E(20, 1)) * 0.5f, X(48), c, 1.0f, 1); }
  if (chMudCol) chMudou(&l->lg[i], x + X(79) * ap, cy, fo);
  px = x + X(chMudCol ? 112 : 62) * ap;
  chFoto(l, i, (GfxRect){ px, cy - q * 0.5f, q, q }, X(8) / q);
  px += q + X(14);
  if (comDias && l->lg[i].dias > 0 && w > X(420)) { snprintf(t, sizeof t, l->lg[i].dias == 1 ? i18n("%d dia") : i18n("%d dias"), l->lg[i].dias); dir -= TT(E(13.5f, 0), t, dir, cy - altE(E(13.5f, 0)) * 0.5f, X(110), c, 0.66f, 2) + X(12); }
  { TxtEstilo e = E(15.5f, 1), s = E(13.5f, 0);
    float a = altE(e), ty = cy - (a + X(2) + altE(s)) * 0.5f;
    TT(e, f->it.titulo, px, ty, dir - px, toca && !fo ? CA() : c, 1.0f, 0); TT(s, f->it.canal, px, ty + a + X(2), dir - px, c, fo ? 0.72f : 0.64f, 0); }
}
static float chPodio(const LmcLista *l, float x, float y, float w) {   // the first three; returns the height
  static const float LX[3] = { 0.307f, 0.0f, 0.727f };   // number 1 in the middle and larger
  static const Cor M1[3] = { { 255, 219, 122 }, { 232, 236, 243 }, { 240, 172, 120 } }, M2[3] = { { 228, 168, 48 }, { 152, 161, 178 }, { 178, 100, 54 } };
  static const float P[2] = { 0, 1 };
  float g = w * 0.386f, m = w * 0.273f, fim = y;
  int n = l->n < 3 ? l->n : 3;
  static const int ORD[3] = { 1, 2, 0 };
  for (int k = 0; k < 3; k++) {
    int i = ORD[k], f;
    float s = i ? m : g, sy = i ? y + g - m + X(6) : y, d, mx, my, tw;
    GfxRect r = { x + w * LX[i], sy, s, s };
    TxtEstilo e = E(i ? 15 : 18, 1), a = E(13.5f, 0);
    char t[4];
    if (i >= n) continue;
    f = emFoco(ID(0, i));
    item(ID(0, i), (GfxRect){ r.x, r.y, s, s + X(70) });
    if (cel()) ponteiro_alvo_segurar(ptMenuFaixa);
    sombra(r, 0.06f, X(24));
    chFoto(l, i, r, X(i ? 12 : 16) / s);
    if (f) gfx_anel_fora(r, X(i ? 12 : 16) / s, X(2.6f), X(3), 1, 1, 1, 1);
    d = X(i ? 40 : 54) * fminf(1.0f, w / X(520) + 0.16f); mx = r.x + s * 0.5f; my = r.y + s;
    if (l->fx[i].it.id[0] && tocaAgora(l->fx[i].it.id)) { gfx_cor((GfxRect){ r.x + X(8), r.y + X(8), X(32), X(32) }, 0.5f, 0, 0, 0, 0.62f); barras(r.x + X(17), r.y + X(24), X(15), CA(), lmus_estado() == LM_TOCANDO); }
    { float c1[3] = { (float)M1[i].r / 255.0f, (float)M1[i].g / 255.0f, (float)M1[i].b / 255.0f }, c2[3] = { (float)M2[i].r / 255.0f, (float)M2[i].g / 255.0f, (float)M2[i].b / 255.0f };
      const unsigned V[2] = { H4(c1, 1), H4(c2, 1) };
      GfxRect q = { mx - d * 0.5f, my - d * 0.5f, d, d };
      gfx_degrade(q, d * 0.5f, 0, 2, P, V); }
    snprintf(t, sizeof t, "%d", i + 1);
    { TxtEstilo z = E(d / U * 0.44f, 1); TT(z, t, mx, my - altE(z) * 0.5f, d, CP, 1.0f, 1); }
    tw = i ? s + w * 0.02f : s + w * 0.02f;
    { float ty = my + d * 0.5f + X(8);
      { TxtEstilo z = cabe(i ? 15 : 18, i ? 12.5f : 14, 1, l->fx[i].it.titulo, tw); TT(z, l->fx[i].it.titulo, mx, ty + (altE(e) - altE(z)) * 0.5f, tw, CW, 1.0f, 1); } ty += altE(e) + X(2);
      TT(a, l->fx[i].it.canal, mx, ty, tw, CW, 0.66f, 1); ty += altE(a);
      if (ty > fim) fim = ty; }
  }
  return fim - y;
}

// --- the page --------------------------------------------------------------------------------------------
static float chY2;      // where the whole list begins, on a TV: it goes page by page
#define CH_LIN 9
static float chBotoes(const LmcLista *l, float x, float y, float w) {   // Play all, Shuffle, Save as playlist
  const char *a = i18n("Tocar tudo"), *b = i18n("Aleatório"), *c = i18n("Salvar como playlist");
  float g = X(retr() ? 10 : 11), h = retr() ? 46 : 46, bx = x;
  int salvar = l->tipo == LMC_MUSICAS;
  if (retr()) {
    float bw = (w - (salvar ? X(h) + g : 0.0f) - g) * 0.5f;
    bt(I_TOCAR, bx, y, h, a, "aj_play", 1, bw); bt(I_ALEA, bx + bw + g, y, h, b, "aj_shuffle", 0, bw);
    if (salvar) bt(C_SALVA, x + w - X(h), y, h, NULL, "aj_list-plus", 0, 0);
    return X(h);
  }
  { float tot = btL(h, a, 15.5f) + btL(h, b, 15.5f) + btL(h, c, 15.5f) + g * 2.0f;
    int curto = tot > w;
    bx += bt(I_TOCAR, bx, y, h, a, "aj_play", 1, 0) + g; bx += bt(I_ALEA, bx, y, h, b, "aj_shuffle", 0, 0) + g;
    if (salvar) bt(C_SALVA, bx, y, h, curto ? NULL : c, "aj_list-plus", 0, 0); }
  return X(h);
}
static void chTopo2(const LmcLista *l, const char *p, float y) {   // the head that stays while the TV goes down the list
  char t[200], n[160];
  float x = mE(), d = X(44), dir = LW - mD(), wa = btL(42, i18n("Tocar tudo"), 14.5f), wb = btL(42, i18n("Aleatório"), 14.5f);
  int de = nIt;
  (void)p;
  dir = fminf(dir, ilha_limite_dir(y, y + X(44), X(20), dir));
  if (l->fonte == LMC_SPOTIFY && tl.filtro != CF_SOBE) snprintf(n, sizeof n, i18n("%s, lista do dia"), chNome(l->pais));
  else if (tl.filtro == CF_SOBE) snprintf(n, sizeof n, i18n("Subindo: %s"), chNome(l->pais));
  else snprintf(n, sizeof n, "%s", chNome(l->pais));
  snprintf(t, sizeof t, "%s \xC2\xB7 %s", n, chFonteNome(l->fonte));
  { static const float P[3] = { 0, 0.78f, 1 }; const unsigned V[3] = { H4(pal.alto, 1), H4(pal.alto, 1), H4(pal.alto, 0) };
    if (y <= X(28)) gfx_degrade((GfxRect){ 0, 0, LW, X(96) }, 0, 0, 3, P, V); }
  chFoto(l, 0, (GfxRect){ x, y, d, d }, X(10) / d);
  bt(C_TOCAR2, dir - wa - wb - X(12), y + X(1), 42, i18n("Tocar tudo"), "aj_play", 0, wa);
  bt(C_ALEA2, dir - wb, y + X(1), 42, i18n("Aleatório"), "aj_shuffle", 0, wb);
  { float lim = dir - wa - wb - X(30) - x - d - X(14); TxtEstilo e = cabe(22, 15, 1, t, lim); TT(e, t, x + d + X(14), y + (d - altE(e)) * 0.5f, lim, CW, 1.0f, 0); }
  fixar(de);
}
static float telaCharts(void) {
  static const char *const IC[CF_N] = { NULL, NULL, NULL, "aj_trending-up", "aj_disc-3", "aj_globe" };
  static char nome[200];
  const char *p = chAqui(), *n[CF_N];
  const LmcLista *l;
  float x = mE(), w = LW - x - mD(), y, a;
  int est = LT_ERRO, tv = !cel(), alb;
  if (tl.filtro < 0 || tl.filtro >= CF_ESCOLHE) tl.filtro = CF_PAIS;
  alb = tl.filtro == CF_ALBUNS;
  l = chLista(tl.filtro, p, &est);
  corPedir(l && l->n && l->fx[0].it.capa[0] ? l->fx[0].it.capa : curTem ? curIt.capa : NULL);
  fundo(LH * 0.3f);
  n[CF_PAIS] = chNome(p); n[CF_MUNDO] = i18n("Mundo"); n[CF_OUTRO] = chNome(chOutro(p)); n[CF_SOBE] = i18n("Subindo"); n[CF_ALBUNS] = i18n("Álbuns"); n[CF_ESCOLHE] = i18n("País");
  chTitulo(tl.filtro, p, nome, sizeof nome);
  if (retr()) {
    y = X(46) - tl.rol;
    TT(cabe(26, 15, 1, i18n("Paradas"), w - X(60)), i18n("Paradas"), x, y, w - X(60), CW, 1.0f, 0);
    circulo(I_FILTRO + CF_ESCOLHE, LW - mD() - X(20), y + X(16), 40, "aj_globe", 0);
    y += X(54);
  } else y = topoTV() - tl.rol;
  pilIc = retr() ? NULL : IC;
  y += pilulas(n, retr() ? CF_ESCOLHE : CF_N, tl.filtro, x, y, w, I_FILTRO) + X(retr() ? 18 : 24);
  pilIc = NULL;
  chY2 = 0.0f;
  if (!l || !l->n) {
    if (!l && est != LT_ERRO) esperando(y + X(90));
    else if (l) vazio("aj_trending-up", i18n("Ninguém subiu hoje."), y + X(50));
    else { vazio("aj_music", i18n("Não deu para carregar. Tente de novo."), y + X(40)); bt(C_DENOVO, (LW - btL(48, i18n("Tentar de novo"), 15.5f)) * 0.5f, y + X(170), 48, i18n("Tentar de novo"), "aj_refresh-cw", 0, 0); }
    return y + X(230) + tl.rol;
  }
  chFon(0, l, nome); chMudCol = chSabeMud(l);
  { char s[200], q[80], c[60];
    TxtEstilo e = E(14, 0);
    float wt = retr() || alb ? w : w * 0.5f - X(16);
    snprintf(c, sizeof c, l->n == 1 ? i18n("%d música") : i18n("%d músicas"), l->n);
    chQuando(l, q, sizeof q);
    if (alb) snprintf(s, sizeof s, "%s \xC2\xB7 %s", chFonteNome(l->fonte), q); else snprintf(s, sizeof s, "%s \xC2\xB7 %s \xC2\xB7 %s", chFonteNome(l->fonte), c, q);
    if (alb) {   // the albums: places and covers, in lines
      int col = retr() ? 2 : (int)fmaxf(3.0f, fminf(5.0f, w / X(210)));
      float g = X(retr() ? 14 : 20), cw = (w - g * (float)(col - 1)) / (float)col, nw = cw * 0.29f, ch;
      TxtEstilo t = cabe(retr() ? 20 : 28, 15, 1, nome, w);
      TT(t, nome, x, y, w, CW, 1.0f, 0); y += altE(t) + X(2);
      TT(e, s, x, y, w, CW, 0.66f, 0); y += altE(e) + X(18);
      ch = altCartao(cw - nw) + X(24);
      for (int i = 0; i < l->n; i++) numCartao(ID(0, i), l, i, x + (cw + g) * (float)(i % col), y + ch * (float)(i / col), cw - nw, nw);
      return y + ch * (float)((l->n + col - 1) / col) + tl.rol;
    }
    if (retr()) {
      float px = X(16), pw = LW - px * 2.0f;
      TT(e, s, x, y - X(8), w, CW, 0.62f, 0); y += altE(e);
      y += chPodio(l, px, y, pw) + X(20);
      y += chBotoes(l, px, y, pw) + X(12);
      for (int i = 3; i < l->n; i++) { chLinha(ID(0, i), l, i, X(10), y, LW - X(20), 61, 0); y += X(61); }
      return y + tl.rol;
    }
    // A TV, or a wide phone: the first three on the left, the next ones on the right.
    { float me = w * 0.482f, xr = x + w * 0.538f, wr = x + w - xr, yt = y, yr, lh = 61;
      TxtEstilo t = cabe(29, 17, 1, nome, wt);
      TT(t, nome, x, y, wt, CW, 1.0f, 0); yt += altE(t) + X(4);
      TT(e, s, x, yt, wt, CW, 0.66f, 0); yt += altE(e) + X(16);
      { float pw = fminf(me, (LH - (yt + tl.rol) - X(150)) / 0.386f); if (pw < X(330)) pw = fminf(me, X(330)); a = chPodio(l, x + (me - pw) * 0.5f, yt, pw); }
      yr = y + chBotoes(l, xr, y - X(2), wr) + X(14);
      for (int i = 3; i < l->n && i < 10; i++) { chLinha(ID(0, i), l, i, xr, yr, wr, lh, 0); yr += X(lh); }
      y = fmaxf(yt + a, yr); } }
  if (l->n > 10) {
    float g = X(24), cw = (w - g) * 0.5f, lh = 66, y0;
    int ini = tv ? 0 : 10, tot = l->n - ini, bl = CH_LIN * 2;   // with fingers the page simply goes on; a TV turns to the whole list
    chFon(1, l, nome);
    if (tv) { chY2 = fmaxf(y + tl.rol + X(20), LH - X(20)); y0 = chY2 - tl.rol + X(92); }
    else { y0 = y + X(20); bl = tot + (tot & 1); }
    for (int k = 0; k < tot; k++) {
      int b = k / bl, r = k % bl, nl = bl / 2;
      chLinha(ID(1, ini + k), l, ini + k, x + (cw + g) * (float)(r / nl), y0 + X(lh) * (float)(b * nl + r % nl), cw, lh, 1);
    }
    y = y0 + X(lh) * (float)(tv ? ((tot + bl - 1) / bl) * CH_LIN : (tot + 1) / 2);
    if (tv) y = fmaxf(y, chY2 - tl.rol + X(66 * CH_LIN) * (float)((tot - 1) / bl) + LH);   // the last page of it may stand at the top too
    if (tv) chTopo2(l, p, fmaxf(X(24), chY2 - tl.rol + X(24)));
  }
  return y + tl.rol;
}
// Where the page stands for what has the focus, on a TV; -1: as the other pages do.
static float chRolar(int id) {
  if (tl.t != T_CHARTS || cel() || chY2 <= 0.0f) return -1.0f;
  if (id >= ID(1, 0) && id < ID(2, 0)) return chY2 + X(66 * CH_LIN) * (float)((id - ID(1, 0)) / (CH_LIN * 2));
  if (id == C_TOCAR2 || id == C_ALEA2) return fmaxf(chY2, rolAlvo);
  return 0.0f;
}
static int chTecla(int dy) {   // from the first page to the whole list and back
  if (tl.t != T_CHARTS || cel() || !dy) return 0;
  // The buttons sit far to the right of the chart choices: UP from them is the chosen one, not the song beside the clock.
  if (dy < 0 && (foco == I_TOCAR || foco == I_ALEA || foco == C_SALVA)) { foco = I_FILTRO + tl.filtro; focarFoco = 1; return 1; }
  if (chY2 <= 0.0f) return 0;
  if (foco >= ID(1, 0) && foco < ID(2, 0)) {   // inside it: along the column, then the same column of the next page
    int i = foco - ID(1, 0), n = fon[1].n, bl = CH_LIN * 2, b = i / bl, col = i % bl / CH_LIN, l = i % CH_LIN, j;
    if (dy > 0) { j = l < CH_LIN - 1 ? i + 1 : (b + 1) * bl + col * CH_LIN; if (j >= n && l == CH_LIN - 1) j = (b + 1) * bl; if (j >= n) return 1; }
    else if (l) j = i - 1;
    else if (b) j = i - bl + CH_LIN - 1;
    else { foco = col ? C_ALEA2 : C_TOCAR2; focarFoco = 1; return 1; }
    foco = ID(1, j); focarFoco = 1;
    return 1;
  }
  if (dy > 0) {
    if (foco == C_TOCAR2 || foco == C_ALEA2) foco = ID(1, foco == C_ALEA2 && fon[1].n > CH_LIN ? CH_LIN : 0);
    else if (foco == ID(0, 9)) foco = ID(1, 10);
    else if (foco == ID(0, 0) || foco == ID(0, 1) || foco == ID(0, 2)) foco = ID(1, foco - ID(0, 0));
    else return 0;
  } else {
    if (foco == C_TOCAR2 || foco == C_ALEA2) foco = foco == C_TOCAR2 ? ID(0, 0) : ID(0, 9);
    else return 0;
  }
  focarFoco = 1;
  return 1;
}

// --- the cards of Explore -----------------------------------------------------------------------------------
static const char *chCartaoPais(int i) {   // 5 and 6: two other countries
  const char *m = chMeu();
  return i == 5 ? strcmp(m, "JP") && strcmp(chOutro(m), "JP") ? "JP" : "GB" : strcmp(m, "KR") ? "KR" : "BR";
}
static float chCartoes(float y) {
  static const unsigned V0[8][2] = { { 0x9A5230FFu, 0x5F4738FFu }, { 0x2F7A60FFu, 0x35534AFFu }, { 0x3E4F9CFFu, 0x3F4666FFu }, { 0x7C3F84FFu, 0x553F5CFFu },
    { 0x8C3F50FFu, 0x5C3E46FFu }, { 0x96303FFFu, 0x5E363CFFu }, { 0x2C6394FFu, 0x36506AFFu }, { 0x4C5264FFu, 0x40444FFFu } };
  static const char *const IC[8] = { "aj_flame", "aj_globe", "aj_trending-up", "aj_disc-3", "aj_trending-up", "aj_globe", "aj_globe", "aj_globe" };
  static const float P[2] = { 0, 1 };
  int pe = retr(), n = pe ? 6 : 8, col = pe ? 2 : 4;
  const char *m = chMeu();
  float x0 = mE(), w = LW - x0 - mD(), g = X(pe ? 12 : 20), h = X(pe ? 131 : 166), cw = (w - g * (float)(col - 1)) / (float)col;
  for (int i = 0; i < n; i++) {
    int filtro = i == 0 || i == 5 || i == 6 ? CF_PAIS : i == 1 ? CF_MUNDO : i == 2 ? CF_OUTRO : i == 3 ? CF_ALBUNS : i == 4 ? CF_SOBE : CF_PAIS, ini = i == 7 ? 3 : 0, f = emFoco(C_CARTAO + i);
    const char *pais = i == 5 || i == 6 ? chCartaoPais(i) : i == 7 ? chCartaoPais(6) : m;
    GfxRect r = { x0 + (cw + g) * (float)(i % col), y + (h + g) * (float)(i / col), cw, h };
    const LmcLista *l = r.y < LH * 1.4f ? chLista(filtro, pais, NULL) : NULL;
    char t[160], s[160], q[80];
    item(C_CARTAO + i, r);
    if (r.y > LH || r.y + h < 0.0f) continue;
    gfx_degrade(r, X(18), 0, 2, P, V0[i]);
    gfx_vidro_aro(r, ra(r, 18), 1.4f, 1, 1, 1, 0.15f);
    if (f) gfx_anel_fora(r, ra(r, 18), X(2.4f), X(2.8f), 1, 1, 1, 1);
    ico(IC[i], r.x + X(pe ? 28 : 34), r.y + X(pe ? 28 : 32), X(23), CW, 1.0f);
    { float d = X(pe ? 56 : 84), dx = d * 0.24f, cx = r.x + cw - d - X(pe ? 12 : 15), cy = r.y + X(pe ? 12 : 15);
      for (int k = 2; k >= 0; k--) { float dd = d * (1.0f - 0.10f * (float)k); if (l && ini + k < l->n) chFoto(l, ini + k, (GfxRect){ cx - dx * (float)k, cy + (d - dd) * 0.5f, dd, dd }, 0.12f); } }
    if (i == 7) { snprintf(t, sizeof t, "%s", i18n("Escolher um país")); snprintf(s, sizeof s, "%s", i18n("O país que você quiser")); }
    else {
      if (i == 3) snprintf(t, sizeof t, "%s", i18n("Álbuns em alta"));
      else if (i == 4) snprintf(t, sizeof t, i18n("Subindo em %s"), pais);
      else if (i == 1) snprintf(t, sizeof t, "%s", i18n("Top 50 do mundo"));
      else if (pe || i > 4) snprintf(t, sizeof t, "%s", chNome(i == 2 ? chOutro(m) : pais));
      else snprintf(t, sizeof t, i18n("Sucessos: %s"), chNome(i == 2 ? chOutro(m) : pais));
      if (i == 4) snprintf(s, sizeof s, "%s", i18n("As maiores subidas de hoje"));
      else if (!l) snprintf(s, sizeof s, "%s", i == 3 ? "Apple Music" : i == 1 && !lmc_existe(chFonte, LMC_MUSICAS, LMC_MUNDO) ? "Spotify" : chFonteNome(chFonte));
      else if (pe) snprintf(s, sizeof s, "%s", chFonteNome(l->fonte));
      else if (i == 3) snprintf(s, sizeof s, "%s \xC2\xB7 %s", chFonteNome(l->fonte), chNome(pais));
      else { chQuando(l, q, sizeof q); snprintf(s, sizeof s, "%s \xC2\xB7 %s", chFonteNome(l->fonte), q); }
    }
    { float tx = r.x + X(pe ? 16 : 18), lim = cw - X(pe ? 30 : 34);
      TxtEstilo e = cabe(pe ? 16.5f : 18.5f, 11, 1, t, lim), z = cabe(13.5f, 10, 0, s, lim);
      TT(e, t, tx, r.y + h - X(pe ? 52 : 57), lim, CW, 1.0f, 0); TT(z, s, tx, r.y + h - X(pe ? 28 : 31), lim, CW, 0.74f, 0); }
  }
  return (h + g) * (float)(n / col) - g;
}

// --- the label in the player ------------------------------------------------------------------------------------
static LmcOnde hit[6]; static int nHit;
static void hitPasso(void) {   // the song that plays, in the lists
  static char de[64]; static unsigned ger = ~0u;
  char q[200];
  if (!curTem) { nHit = 0; de[0] = 0; return; }
  if (tl.t == T_TOCA) { lmc_ver(LMC_APPLE, LMC_MUSICAS, chMeu()); lmc_ver(LMC_SPOTIFY, LMC_MUSICAS, chMeu()); lmc_ver(LMC_SPOTIFY, LMC_MUSICAS, LMC_MUNDO); }
  if (ger == lmc_geracao() && !strcmp(de, curIt.id)) return;
  ger = lmc_geracao(); snprintf(de, sizeof de, "%s", curIt.id);
  quemAgora(q, sizeof q);
  nHit = lmc_onde(curIt.titulo, q[0] ? q : curIt.canal, hit, 6);
}
static int hitTem(void) { return nHit > 0 && !pv_.on; }
static void hitTexto(char *d, size_t n) { chLugarTxt(&hit[0], d, n); }

// --- the panels: country and whose list; where this song is a hit --------------------------------------------------
static void folhaFundo(GfxRect r, float px, float escuro) {
  float k = ra(r, px);
  gfx_cor((GfxRect){ 0, 0, LW, LH }, 0, 0, 0, 0, escuro);
  ponteiro_alvo(0, 0, LW, LH, NULL, ptAtiva, I_VOLTAR, fase);
  if (!simples()) gfx_rect((GfxRect){ r.x - X(30), r.y - X(10), r.w + X(60), r.h + X(50) }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.1f, 0, 0, 0, 0.5f);
  gfx_cor(r, k, pal.baixo[0] * 0.6f + 0.066f, pal.baixo[1] * 0.6f + 0.070f, pal.baixo[2] * 0.6f + 0.086f, 1.0f); gfx_vidro_aro(r, k, 1.4f, 1, 1, 1, 0.14f);
  ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
}
static const char *chPaisN(int i) {   // the country of this device first
  const char *c = chCasa();
  if (!i) return c;
  for (int k = 0, n = 0; k < lmc_paises(); k++) if (strcmp(lmc_pais_cod(k), c) && ++n == i) return lmc_pais_cod(k);
  return "";
}
static const char *chFonteDiz(int f) { return f == LMC_APPLE ? i18n("Músicas e álbuns, todos os países") : f == LMC_SPOTIFY ? i18n("Lista do dia, com quem subiu e quem desceu") : f == LMC_YOUTUBE ? i18n("Músicas e clipes em alta") : i18n("As 50 primeiras músicas"); }
static float chFontes(float x, float y, float w) {
  const char *d = i18n("A lista só dá os nomes. As músicas tocam das suas próprias fontes.");
  float y0 = y;
  for (int i = 0; i < LMC_FONTES; i++) {
    GfxRect r = { x, y, w, X(54) };
    int f = emFoco(C_FONTE + i);
    Cor c = f ? CP : CW;
    if (f) { gfx_cor(r, ra(r, 14), 1, 1, 1, 1); gfx_anel_fora(r, ra(r, 14), X(2), X(2.2f), 1, 1, 1, 1); }
    TT(E(15.5f, 1), chFonteNome(i), x + X(16), y + X(8), w - X(60), c, 1.0f, 0);
    TT(cabe(13, 9.5f, 0, chFonteDiz(i), w - X(60)), chFonteDiz(i), x + X(16), y + X(30), w - X(60), c, 0.68f, 0);
    if (chFonte == i) ico("aj_check", x + w - X(24), y + X(27), X(19), f ? CP : COURO, 1.0f);
    item(C_FONTE + i, r);
    y += X(58);
  }
  y += X(10);
  y += P(E(13.5f, 0), d, x + X(16), y, w - X(32), (Cor){ 196, 201, 211 }, 4);
  return y - y0;
}
static int chTudo;   // the panel of a phone shows every country
static void folhaPais(void) {
  int pe = retr(), n = 1, sel = foco - C_PAIS;
  char meu[3];
  float w, h, x, y, vis;
  snprintf(meu, sizeof meu, "%s", chAqui());
  while (n < 60 && chPaisN(n)[0]) n++;
  if (pe) {   // everything in one column that walks
    float cx, m = X(20), y1;
    GfxRect ver;
    w = LW; h = LH - X(236) < X(420) ? LH - X(70) : LH - X(236); if (h > X(720)) h = X(720);
    x = 0; y = LH - h;
    folhaFundo((GfxRect){ x, y, w, h + X(26) }, 28, 0.58f);
    gfx_cor((GfxRect){ LW * 0.5f - X(20), y + X(9), X(40), X(4) }, 0.5f, 1, 1, 1, 0.3f);
    vis = h - X(24);
    mRol = mAlvo = anim_clamp(mAlvo, 0.0f, mMax);
    cy0 = y + X(24); cy1 = LH;
    { GfxRecorteAnt rr = gfx_recorte_dentro(0, cy0, LW, vis);
      y1 = y + X(34) - mRol;
      TT(E(20, 1), i18n("País"), m, y1, w - m * 2.0f, CW, 1.0f, 0); y1 += X(38); cx = X(16);
      if (!chTudo) { const char *s = i18n("Ver tudo"); float a = larg(E(14.5f, 1), s); ver = (GfxRect){ w - m - a - X(8), y1 - X(42), a + X(16), X(34) }; TT(E(14.5f, 1), s, w - m - a, y1 - X(35), a + X(4), CW, 0.72f, 0); item(C_TODOS, ver); }
      for (int i = 0; i < n; i++) {
        const char *s = chNome(chPaisN(i));
        if (!chTudo && i >= 8 && strcmp(chPaisN(i), meu)) continue;
        float bw = fminf(btL(40, s, 14.5f) - X(20), w - X(32));
        if (cx > X(16) && cx + bw > w - X(16)) { cx = X(16); y1 += X(48); }
        bt(C_PAIS + i, cx, y1, 40, s, NULL, !strcmp(chPaisN(i), meu), bw); cx += bw + X(9);
      }
      y1 += X(58);
      TT(cabe(20, 14, 1, i18n("De quem é a lista"), w - m * 2.0f), i18n("De quem é a lista"), m, y1, w - m * 2.0f, CW, 1.0f, 0); y1 += X(34);
      y1 += chFontes(X(16), y1, w - X(32)) + X(24);
      mMax = fmaxf(0.0f, y1 + mRol - LH);
      gfx_recorte_voltar(rr); }
    cy0 = 0; cy1 = LH;
    return;
  }
  w = fminf(X(940), LW - X(40)); h = fminf(X(536), LH - X(24)); x = (LW - w) * 0.5f; y = (LH - h) * 0.5f;
  folhaFundo((GfxRect){ x, y, w, h }, 28, 0.62f);
  { float m = X(30), lw = w * 0.532f, g = X(11), cw = (lw - g) * 0.5f, lh = X(62), yl = y + X(80), xr = x + m + lw + X(34), wr = x + w - m - xr;
    int linhas = (n + 1) / 2;
    vis = h - X(80) - X(58);
    mMax = fmaxf(0.0f, lh * (float)linhas - vis);
    if (!cel() && sel >= 0 && sel < n) { float a = lh * (float)(sel / 2); if (a < mAlvo) mAlvo = a; if (a + lh > mAlvo + vis) mAlvo = a + lh - vis; }
    mAlvo = anim_clamp(mAlvo, 0.0f, mMax);
    mRol = cel() || animRed() ? mAlvo : mRol + (mAlvo - mRol) * 0.35f;
    TT(E(23, 1), i18n("País"), x + m, y + X(28), lw, CW, 1.0f, 0);
    { TxtEstilo e = cabe(23, 14, 1, i18n("De quem é a lista"), wr); TT(e, i18n("De quem é a lista"), xr, y + X(28), wr, CW, 1.0f, 0); }
    cy0 = yl - X(6); cy1 = yl + vis;
    { GfxRecorteAnt rr = gfx_recorte_dentro(x, yl - X(6), m + lw + X(14), vis + X(6));
      for (int i = 0; i < n; i++) {
        GfxRect r = { x + m + (cw + g) * (float)(i % 2), yl + lh * (float)(i / 2) - mRol, cw, X(52) };
        int f = emFoco(C_PAIS + i), on = !strcmp(chPaisN(i), meu);
        const char *s = chNome(chPaisN(i));
        item(C_PAIS + i, r);
        if (r.y > cy1 || r.y + r.h < cy0) continue;
        if (f || on) gfx_cor(r, ra(r, 14), 1, 1, 1, f ? 1.0f : 0.20f); else { gfx_cor(r, ra(r, 14), 1, 1, 1, 0.095f); gfx_vidro_aro(r, ra(r, 14), 1.4f, 1, 1, 1, 0.13f); }
        if (f) gfx_anel_fora(r, ra(r, 14), X(2.2f), X(2.6f), 1, 1, 1, 1);
        { TxtEstilo e = cabe(15.5f, 11, 1, s, cw - X(on ? 56 : 30)); TT(e, s, r.x + X(16), r.y + (r.h - altE(e)) * 0.5f, cw - X(on ? 56 : 30), f ? CP : CW, 1.0f, 0); }
        if (on) ico("aj_check", r.x + cw - X(26), r.y + r.h * 0.5f, X(18), f ? CP : COURO, 1.0f);
      }
      gfx_recorte_voltar(rr); }
    cy0 = 0; cy1 = LH;
    TT(cabe(13.5f, 10, 0, i18n("O primeiro é o país deste aparelho."), lw), i18n("O primeiro é o país deste aparelho."), x + m, y + h - X(42), lw, CW, 0.66f, 0);
    chFontes(xr - X(2), yl, wr + X(12)); }
}
static void folhaHit(void) {
  int pe = retr(), n = nHit < 4 ? nHit : 4;
  float w = pe ? LW : fminf(X(470), LW - X(40)), lh = X(65), h = X(108) + lh * (float)n + X(76) + (pe ? X(20) : 0.0f), x = pe ? 0.0f : fminf(LW - w - X(24), LW * 0.583f), y = pe ? LH - h : fmaxf(X(12), (LH - h) * 0.40f), m = X(26);
  char b[640], q[200];
  if (!n) { folhaFechar(); return; }
  folhaFundo((GfxRect){ x, y, w, h + (pe ? X(26) : 0.0f) }, 26, 0.55f);
  quemAgora(q, sizeof q);
  foto(capaDe(&curIt, b, sizeof b), (GfxRect){ x + m, y + X(24), X(64), X(64) }, 0.16f, 0);
  TT(cabe(20, 14, 1, curIt.titulo, w - m * 2.0f - X(80)), curIt.titulo, x + m + X(80), y + X(31), w - m * 2.0f - X(80), CW, 1.0f, 0);
  TT(E(15, 0), q, x + m + X(80), y + X(60), w - m * 2.0f - X(80), CW, 0.72f, 0);
  y += X(104);
  for (int i = 0; i < n; i++) {
    char t[12], s[160], d[80];
    LmcLugar g = { hit[i].mud, hit[i].dias, 0 };
    float cy = y + lh * 0.5f, tx = x + m + X(68);
    snprintf(t, sizeof t, "%d", hit[i].pos);
    TT(E(25, 1), t, x + m + X(26), cy - altE(E(25, 1)) * 0.5f, X(58), CW, 1.0f, 1);
    if (hit[i].dias > 0) snprintf(d, sizeof d, hit[i].dias == 1 ? i18n("%d dia na lista") : i18n("%d dias na lista"), hit[i].dias); else snprintf(d, sizeof d, "%s", i18n("hoje"));
    snprintf(s, sizeof s, "%s \xC2\xB7 %s", chFonteNome(hit[i].fonte), d);
    TT(E(15.5f, 1), chNome(hit[i].pais), tx, cy - altE(E(15.5f, 1)) - X(1), x + w - m - X(50) - tx, CW, 1.0f, 0);
    TT(cabe(13.5f, 10, 0, s, x + w - m - X(50) - tx), s, tx, cy + X(2), x + w - m - X(50) - tx, CW, 0.68f, 0);
    chMudou(&g, x + w - m - X(16), cy, 0);
    y += lh;
  }
  y += X(6);
  { const char *a = i18n("Abrir a parada"), *f = i18n("Fechar");
    float wa = btL(46, a, 15.5f), wf = btL(46, f, 15.5f), tot = w - m * 2.0f - X(10);
    if (wa + wf > tot) { wf = fminf(wf, tot * 0.4f); wa = tot - wf; }
    bt(C_HABRE, x + m, y, 46, a, "aj_trending-up", 1, wa); bt(S_CANC, x + m + wa + X(10), y, 46, f, "aj_x", 0, wf); }
}
static void chPainel(int qual) {
  if (ov == OV_NADA) focoFora = foco;
  ov = qual; fase++; okEm = 0; mRol = mAlvo = 0.0f; foco = qual == OV_PAIS ? C_PAIS : C_HABRE;
  chTudo = 0;
  if (qual == OV_PAIS) for (int i = 0; i < 60 && chPaisN(i)[0]; i++) if (!strcmp(chPaisN(i), chAqui())) foco = C_PAIS + i;
}
static int chPainelAtivar(int id) {   // 1 when the button was of these panels
  if (id >= C_FONTE && id < C_FONTE + LMC_FONTES) { chFonte = id - C_FONTE; chGravar(); return 1; }
  if (id >= C_PAIS && id < C_PAIS + 60) {
    const char *c = chPaisN(id - C_PAIS);
    if (!c[0]) return 1;
    snprintf(chPais, sizeof chPais, "%s", id == C_PAIS ? "" : c); chGravar();
    folhaFechar();
    if (tl.t != T_CHARTS) ir(T_CHARTS, "", ""); else { tl.id[0] = 0; foco = I_FILTRO; }
    if (tl.filtro == CF_MUNDO || tl.filtro == CF_OUTRO) tl.filtro = CF_PAIS;
    tl.rol = rolAlvo = 0.0f; pilVer = 1;
    return 1;
  }
  if (id == C_TODOS) { chTudo = 1; return 1; }
  if (id == C_HABRE) {
    LmcOnde o = hit[0];
    int f = !strcmp(o.pais, LMC_MUNDO) ? CF_MUNDO : CF_PAIS;
    folhaFechar();
    ir(T_CHARTS, f == CF_MUNDO || !strcmp(o.pais, chMeu()) ? "" : o.pais, "");
    tl.filtro = f;
    return 1;
  }
  return 0;
}
static int chAtivar(int id) {   // the same, for the pages
  char nome[200];
  if (id >= C_CARTAO && id < C_CARTAO + 8) {
    int i = id - C_CARTAO;
    if (i == 7) { chPainel(OV_PAIS); return 1; }
    ir(T_CHARTS, i == 5 || i == 6 ? chCartaoPais(i) : "", "");
    tl.filtro = i == 1 ? CF_MUNDO : i == 2 ? CF_OUTRO : i == 3 ? CF_ALBUNS : i == 4 ? CF_SOBE : CF_PAIS;
    return 1;
  }
  if (id == C_ABRE) { ir(T_CHARTS, "", ""); return 1; }
  if (id == N_HIT) { if (hitTem()) chPainel(OV_HIT); return 1; }
  if (id == C_DENOVO) { lmc_repetir(); return 1; }
  if (tl.t == T_INICIO && id == I_TOCAR && herFaixa == 4) { const LmcLista *l = chLista(CF_PAIS, chMeu(), NULL); chTitulo(CF_PAIS, chMeu(), nome, sizeof nome); chTocar(l, 0, 0, nome); return 1; }
  if (tl.t != T_CHARTS) return 0;
  if (id == I_FILTRO + CF_ESCOLHE) { chPainel(OV_PAIS); return 1; }
  if (id == I_TOCAR || id == I_ALEA || id == C_TOCAR2 || id == C_ALEA2 || id == C_SALVA) {
    const LmcLista *l = chLista(tl.filtro, chAqui(), NULL);
    chTitulo(tl.filtro, chAqui(), nome, sizeof nome);
    if (id == C_SALVA) chSalvar(l, nome); else chTocar(l, 0, id == I_ALEA || id == C_ALEA2, nome);
    return 1;
  }
  return 0;
}
static int chLinhaOk(int r, int i) {   // OK on a line: 1 when it was one of a chart
  char nome[200];
  int home = tl.t == T_INICIO && r == CH_FIL;
  const LmcLista *l;
  if (tl.t != T_CHARTS && !home) return 0;
  l = chLista(home ? CF_PAIS : tl.filtro, home ? chMeu() : chAqui(), NULL);
  if (!l || i >= l->n) return 1;
  if (l->tipo == LMC_ALBUNS) { chAlbum(&l->fx[i]); return 1; }
  if (l->fx[i].it.id[0] && tocaAgora(l->fx[i].it.id)) { ir(T_TOCA, NULL, NULL); return 1; }
  chTitulo(home ? CF_PAIS : tl.filtro, home ? chMeu() : chAqui(), nome, sizeof nome);
  chTocar(l, i, 0, nome);
  return 1;
}
