// LEGACYMUSIC V3: the lists. Songs of any origin become LmpFaixa; the person's own things
// (server, device, liked, playlists) become a LmpPagina like YouTube Music's ones.
//   "L:a:<hash>" an artist and "L:d:<hash>" an album of the server or of this device
//   "C:<key>" a playlist of the person; "Y:<id>" one of the YouTube account; "F:" liked

typedef struct { LmpFaixa *v; int n; } Lista;
static Lista lRec, lPV, lAlta, lFila, lAdn;
static char (*adnChave)[16];
static LtItem tmpIt[LT_MAX_ITENS + 10];

// The artist and album of the songs played from here: the queue only keeps the LtItem.
static struct { char id[24], art[32], alb[32], nome[120]; } mapa[160];
static int iMapa;
static void mapaPor(const LmpFaixa *f) {
  if (!f->it.id[0] || (!f->artId[0] && !f->albId[0])) return;
  for (int i = 0; i < 160; i++) if (!strcmp(mapa[i].id, f->it.id)) return;
  snprintf(mapa[iMapa].id, sizeof mapa[0].id, "%s", f->it.id); snprintf(mapa[iMapa].art, sizeof mapa[0].art, "%s", f->artId);
  snprintf(mapa[iMapa].alb, sizeof mapa[0].alb, "%s", f->albId); snprintf(mapa[iMapa].nome, sizeof mapa[0].nome, "%s", f->alb);
  iMapa = (iMapa + 1) % 160;
}
static const char *capaDe(const LtItem *it, char *b, size_t n) {
  b[0] = 0;
  if (lmus_id_local(it->id)) { if (!lmstudio_lib_capa_url(it->id, b, n)) b[0] = 0; return b; }
  if (it->capa[0]) return it->capa;
  if (lmaddon_eh(it->id)) { lmaddon_capa(it->id, b, n); return b; }
  if (it->id[0]) snprintf(b, n, "https://i.ytimg.com/vi/%s/hqdefault.jpg", it->id);
  return b;
}
static void faixaDe(const LtItem *it, LmpFaixa *f) {
  memset(f, 0, sizeof *f);
  f->it = *it;
  if (!f->it.capa[0]) { char b[640]; snprintf(f->it.capa, sizeof f->it.capa, "%.599s", capaDe(it, b, sizeof b)); }
  for (int i = 0; i < 160; i++) if (mapa[i].id[0] && !strcmp(mapa[i].id, it->id)) {
    snprintf(f->artId, sizeof f->artId, "%s", mapa[i].art); snprintf(f->albId, sizeof f->albId, "%s", mapa[i].alb); snprintf(f->alb, sizeof f->alb, "%s", mapa[i].nome);
    break;
  }
}
static void listaPor(Lista *l, const LtItem *v, int n) {
  if (n > LT_MAX_ITENS + 10) n = LT_MAX_ITENS + 10;
  if (!l->v && !(l->v = calloc(LT_MAX_ITENS + 10, sizeof *l->v))) return;
  for (int i = 0; i < n; i++) faixaDe(&v[i], &l->v[i]);
  l->n = n;
}
static void cartaoDaFaixa(const LmpFaixa *f, LmpCartao *c) {
  memset(c, 0, sizeof *c);
  c->tipo = 'm';
  snprintf(c->id, sizeof c->id, "%s", f->it.id); snprintf(c->tit, sizeof c->tit, "%.139s", f->it.titulo);
  snprintf(c->quem, sizeof c->quem, "%s", f->it.canal); snprintf(c->capa, sizeof c->capa, "%.399s", f->it.capa);
}
static int recentes(LtItem *o, int max) {
  int n = lmstudio_lib_hist(o, max);
  const LtBib *b = legacytube_bib();
  for (int i = 0; b && i < b->nHist && n < max; i++) {
    int ja = b->hist[i].modo != LT_MUSICA;
    for (int j = 0; j < n && !ja; j++) ja = !strcmp(o[j].id, b->hist[i].it.id);
    if (!ja) o[n++] = b->hist[i].it;
  }
  return n;
}

// --- the library of the server and of this device --------------------------------------
static LmsFaixa *lib; static int nLib, cabLib; static unsigned gerLib = ~0u;
static void libLer(void) {
  unsigned g = lmstudio_lib_geracao();
  int t;
  if (g == gerLib) return;
  gerLib = g;
  t = lmstudio_lib_contagens(NULL, NULL, NULL, NULL);
  if (t > cabLib) { LmsFaixa *v = realloc(lib, sizeof *v * (size_t)(t + 64)); if (v) { lib = v; cabLib = t + 64; } }
  nLib = lib ? lmstudio_lib_faixas(LMS_FONT_TODAS, 0, lib, cabLib) : 0;
}
static unsigned hash(const char *s, unsigned h) { for (; *s; s++) h = (h ^ (unsigned)tolower((unsigned char)*s)) * 16777619u; return h; }
static unsigned hArt(const LmsFaixa *f) { return hash(f->artista, 2166136261u ^ (f->origem == LMS_FONT_SERV)); }
static unsigned hAlb(const LmsFaixa *f) { return hash(f->album[0] ? f->album : f->titulo, 2166136261u ^ f->albumH ^ (f->origem == LMS_FONT_SERV ? 7u : 0u)); }
static void daLib(const LmsFaixa *l, LmpFaixa *f) {
  memset(f, 0, sizeof *f);
  lmstudio_lib_para_ltitem(l, &f->it);
  snprintf(f->alb, sizeof f->alb, "%s", l->album);
  if (l->artista[0]) snprintf(f->artId, sizeof f->artId, "L:a:%08x", hArt(l));
  if (l->album[0]) snprintf(f->albId, sizeof f->albId, "L:d:%08x", hAlb(l));
}
static void cartaoAlbLib(const LmsFaixa *l, LmpCartao *c) {
  memset(c, 0, sizeof *c);
  c->tipo = 'd';
  snprintf(c->id, sizeof c->id, "L:d:%08x", hAlb(l));
  snprintf(c->tit, sizeof c->tit, "%s", l->album[0] ? l->album : l->titulo);
  snprintf(c->quem, sizeof c->quem, "%.99s", l->artista);
  snprintf(c->capa, sizeof c->capa, "lib:%s", l->id);   // the address is signed: asked for when drawn
}
// The cards of the library: origem -1 = device and USB, else LMS_FONT_SERV. por 'd' or 'a'.
static int cartoesLib(int serv, char por, LmpCartao **v, int n, int *cab) {
  static int tab[8192];
  int ini0 = n;
  libLer();
  memset(tab, 0, sizeof tab);

  for (int i = 0; i < nLib; i++) {
    const LmsFaixa *l = &lib[i];
    unsigned h, k;
    char id[64];
    int ja = 0;
    if ((l->origem == LMS_FONT_SERV) != serv || (por == 'a' && !l->artista[0])) continue;
    h = por == 'a' ? hArt(l) : hAlb(l);
    snprintf(id, sizeof id, "L:%c:%08x", por, h);
    for (k = h % 8192u; tab[k]; k = (k + 1u) % 8192u) if (!strcmp((*v)[tab[k] - 1].id, id)) { ja = 1; break; }
    if (ja || n - ini0 >= 4000) continue;
    if (n == *cab) { LmpCartao *w = realloc(*v, sizeof *w * (size_t)(*cab + 200)); if (!w) return n; *v = w; *cab += 200; }
    cartaoAlbLib(l, &(*v)[n]);
    if (por == 'a') { LmpCartao *c = &(*v)[n]; c->tipo = 'a'; snprintf(c->id, sizeof c->id, "%s", id); snprintf(c->tit, sizeof c->tit, "%s", l->artista); c->quem[0] = 0; }
    tab[k] = ++n;
  }
  return n;
}

// --- pages made here ---------------------------------------------------------------------
static LmpPagina loc; static char locId[300]; static unsigned locSig; static int locEst;
static unsigned locMarca(const char *id) {
  if (id[0] == 'L' || id[0] == 'M') return lmstudio_lib_geracao();
  if (id[0] == 'C') { int i = lmcol_achar(id + 2); const LmcolLista *l = lmcol_lista(i); unsigned h = 5u; for (int k = 0; l && k < l->n; k++) h = hash(l->fx[k].it.id, h * 31u); return l ? hash(l->nome, h) : 1u; }
  if (id[0] == 'F') { const LtBib *b = legacytube_bib(); return (unsigned)(b ? b->nDepois : 0) * 1000u + (unsigned)ytconta_n_curtidos(1) + (b && b->nDepois ? hash(b->depois[0].it.id, 1u) : 0u); }
  if (id[0] == 'Y') { static LtItem q[1]; return (unsigned)ytconta_lista_estado(id + 2) * 10u + (unsigned)ytconta_lista_itens(id + 2, q, 1); }
  return 0;
}
static int ehLocal(const char *id) { return id[0] && id[1] == ':'; }
static void locFaixas(int n) { loc.fx = calloc((size_t)(n > 0 ? n : 1), sizeof *loc.fx); }
static const LmpPagina *locPagina(const char *id) {
  unsigned s = locMarca(id);
  if (!strcmp(id, locId) && s == locSig) return locEst == LT_PRONTO ? &loc : NULL;
  for (int i = 0; i <= FILEIRAS; i++)   // what the screen shows of the page that goes away
    if (fon[i].p == &loc || (fon[i].f && fon[i].f == loc.fx) || (fon[i].c && (fon[i].c == loc.ct[0] || fon[i].c == loc.ct[1] || fon[i].c == loc.ct[2]))) memset(&fon[i], 0, sizeof fon[i]);
  if (grade && grade == loc.ct[0]) { grade = NULL; naGrade = 0; }
  lmp_liberar(&loc);
  snprintf(locId, sizeof locId, "%s", id); locSig = s; locEst = LT_PRONTO;
  snprintf(loc.id, sizeof loc.id, "%s", id);
  if (id[0] == 'L') {
    char por = id[2];
    LmpCartao *ct = NULL; int nCt = 0, cab = 0;
    unsigned alvo = (unsigned)strtoul(id + 4, NULL, 16);
    libLer();
    loc.tipo = por;
    locFaixas(LMP_FX);
    for (int i = 0; i < nLib && loc.fx; i++) {
      const LmsFaixa *l = &lib[i];
      if ((por == 'a' ? hArt(l) : hAlb(l)) != alvo) continue;
      if (loc.nFx < LMP_FX) daLib(l, &loc.fx[loc.nFx++]);
      if (loc.nFx == 1) {
        snprintf(loc.nome, sizeof loc.nome, "%s", por == 'a' ? l->artista : l->album[0] ? l->album : l->titulo);
        if (por == 'd') { snprintf(loc.quem, sizeof loc.quem, "%.99s", l->artista); snprintf(loc.quemId, sizeof loc.quemId, "L:a:%08x", hArt(l)); }
        snprintf(loc.foto, sizeof loc.foto, "lib:%s", l->id);
      }
      if (por == 'a') {
        LmpCartao c;
        int ja = 0;
        cartaoAlbLib(l, &c);
        for (int k = 0; k < nCt && !ja; k++) ja = !strcmp(ct[k].id, c.id);
        if (!ja && nCt < 200) {
          if (nCt == cab) { LmpCartao *w = realloc(ct, sizeof *w * (size_t)(cab + 20)); if (!w) break; ct = w; cab += 20; }
          ct[nCt++] = c;
        }
      }
    }
    loc.ct[LMP_ALBUNS] = ct; loc.nCt[LMP_ALBUNS] = nCt;
    if (!loc.nFx) locEst = LT_ERRO;
  } else if (id[0] == 'C') {
    const LmcolLista *l = lmcol_lista(lmcol_achar(id + 2));
    loc.tipo = 'p';
    if (!l) { locEst = LT_ERRO; return NULL; }
    snprintf(loc.nome, sizeof loc.nome, "%s", l->nome);
    locFaixas(l->n);
    if (loc.fx && l->n) { memcpy(loc.fx, l->fx, sizeof *l->fx * (size_t)l->n); loc.nFx = l->n; }
    for (int i = 0; i < loc.nFx; i++) if (!loc.fx[i].it.capa[0]) { char b[640]; snprintf(loc.fx[i].it.capa, sizeof loc.fx[i].it.capa, "%.599s", capaDe(&loc.fx[i].it, b, sizeof b)); }
  } else if (id[0] == 'F') {
    const LtBib *b = legacytube_bib();
    static LtItem q[60];
    int m = ytconta_curtidos(q, 60, 1);
    loc.tipo = 'p';
    snprintf(loc.nome, sizeof loc.nome, "%s", i18n("Músicas curtidas"));
    locFaixas(LMP_FX);
    for (int i = 0; loc.fx && b && i < b->nDepois && loc.nFx < LMP_FX; i++) if (b->depois[i].modo == LT_MUSICA) faixaDe(&b->depois[i].it, &loc.fx[loc.nFx++]);
    for (int i = 0; loc.fx && i < m && loc.nFx < LMP_FX; i++) {
      int ja = 0;
      for (int j = 0; j < loc.nFx && !ja; j++) ja = !strcmp(loc.fx[j].it.id, q[i].id);
      if (!ja) faixaDe(&q[i], &loc.fx[loc.nFx++]);
    }
  } else if (id[0] == 'M') {   // a .m3u of the device or the stick
    static LtItem q[LMP_FX];
    static LmsPlaylistMeta m[LMS_PL_LIST_MAX];
    int k = atoi(id + 2), n = lmstudio_lib_playlist_tocar(k, q, LMP_FX);
    loc.tipo = 'p';
    if (k < lmstudio_lib_playlists(m, LMS_PL_LIST_MAX)) snprintf(loc.nome, sizeof loc.nome, "%s", m[k].nome);
    locFaixas(n);
    for (int i = 0; loc.fx && i < n; i++) faixaDe(&q[i], &loc.fx[loc.nFx++]);
  } else {
    static LtItem q[YTC_ITENS];
    static YtcLista ls[YTC_LISTAS];
    int e = ytconta_lista_estado(id + 2), n, k = ytconta_listas(ls, YTC_LISTAS);
    n = ytconta_lista_itens(id + 2, q, YTC_ITENS);
    loc.tipo = 'p';
    for (int i = 0; i < k; i++) if (!strcmp(ls[i].id, id + 2)) { snprintf(loc.nome, sizeof loc.nome, "%.139s", ls[i].titulo); snprintf(loc.foto, sizeof loc.foto, "%s", ls[i].capa); }
    if (!n) { locEst = e == YTC_PRONTO ? LT_PRONTO : e == YTC_CARREGANDO || e == YTC_NADA ? LT_CARREGANDO : LT_ERRO; if (locEst != LT_PRONTO) return NULL; }
    if (n > LMP_FX) n = LMP_FX;
    locFaixas(n);
    for (int i = 0; loc.fx && i < n; i++) faixaDe(&q[i], &loc.fx[loc.nFx++]);
  }
  // A cover of the server has a signed address: only its name goes on, for the card may be saved.
  if (!loc.foto[0] && loc.nFx) snprintf(loc.foto, sizeof loc.foto, "%s%.390s", lmus_id_local(loc.fx[0].it.id) ? "lib:" : "", lmus_id_local(loc.fx[0].it.id) ? loc.fx[0].it.id : loc.fx[0].it.capa);
  return locEst == LT_PRONTO ? &loc : NULL;
}
static const LmpPagina *paginaDe(const char *id) { return ehLocal(id) ? locPagina(id) : lmp_pagina(id); }
static int estadoDe(const char *id) { if (!ehLocal(id)) return lmp_estado(id); return locPagina(id) ? LT_PRONTO : locEst; }
static void pedirPagina(const char *id) {
  if (!ehLocal(id)) lmp_pedir(id);
  else if (id[0] == 'Y') ytconta_abrir_lista(id + 2);
}
static void cartaoDaPagina(const LmpPagina *p, LmpCartao *c) {
  memset(c, 0, sizeof *c);
  c->tipo = p->tipo; c->ano = p->ano;
  snprintf(c->id, sizeof c->id, "%.63s", p->id); snprintf(c->tit, sizeof c->tit, "%s", p->nome);
  snprintf(c->quem, sizeof c->quem, "%s", p->quem); snprintf(c->capa, sizeof c->capa, "%s", p->foto);
}

// --- the library page --------------------------------------------------------------------
static LmpCartao *bib; static int nBib, cabBib; static unsigned bibSig;
enum { BF_TUDO = 0, BF_LISTAS, BF_ALBUNS, BF_ARTISTAS, BF_APARELHO, BF_N };
static LmpCartao *bibMais(void) {
  if (nBib == cabBib) { LmpCartao *w = realloc(bib, sizeof *w * (size_t)(cabBib + 100)); if (!w) return NULL; bib = w; cabBib += 100; }
  memset(&bib[nBib], 0, sizeof *bib);
  return &bib[nBib++];
}
static int porNome(const void *a, const void *b) { return strcasecmp(((const LmpCartao *)a)->tit, ((const LmpCartao *)b)->tit); }
static void bibMontar(int serv, int filtro) {
  int n, ini = 0;
  const LmpCartao *s;
  unsigned sig = hash(serv ? "s" : "b", (unsigned)filtro * 77u + (unsigned)ordemAZ + lmstudio_lib_geracao() * 131u + (unsigned)lmpv_n_artistas() * 7u + locMarca("F:") * 3u);
  s = lmcol_salvos(&n);
  for (int i = 0; i < n; i++) sig = hash(s[i].id, sig);
  for (int i = 0; i < lmcol_listas(); i++) sig = hash(lmcol_lista(i)->nome, sig + (unsigned)lmcol_lista(i)->n);
  sig += (unsigned)ytconta_estado();
  if (sig == bibSig && bib) return;
  bibSig = sig; nBib = 0;
  if (serv || filtro == BF_APARELHO) {
    if (!serv) {
      static LmsPlaylistMeta m[LMS_PL_LIST_MAX];
      int k = lmstudio_lib_playlists(m, LMS_PL_LIST_MAX);
      for (int i = 0; i < k; i++) { LmpCartao *c = bibMais(); if (!c) break; c->tipo = 'p'; snprintf(c->id, sizeof c->id, "M:%d", i); snprintf(c->tit, sizeof c->tit, "%s", m[i].nome); snprintf(c->quem, sizeof c->quem, m[i].nItens == 1 ? i18n("%d música") : i18n("%d músicas"), m[i].nItens); }
    }
    nBib = cartoesLib(serv, serv && filtro == 1 ? 'a' : 'd', &bib, nBib, &cabBib);
  } else {
    if (filtro == BF_TUDO || filtro == BF_LISTAS) {
      LmpCartao *c = bibMais();
      const LmpPagina *p = locPagina("F:");
      if (c) { c->tipo = 'F'; snprintf(c->id, sizeof c->id, "F:"); snprintf(c->tit, sizeof c->tit, "%s", i18n("Músicas curtidas")); c->ano = p ? p->nFx : 0; ini = 1; }
      for (int i = 0; i < lmcol_listas(); i++) {
        const LmcolLista *l = lmcol_lista(i);
        if (!(c = bibMais())) break;
        c->tipo = 'p'; snprintf(c->id, sizeof c->id, "C:%s", l->chave); snprintf(c->tit, sizeof c->tit, "%s", l->nome);
        snprintf(c->quem, sizeof c->quem, l->n == 1 ? i18n("%d música") : i18n("%d músicas"), l->n);
        if (l->n) { char b[640]; snprintf(c->capa, sizeof c->capa, "%.399s", capaDe(&l->fx[0].it, b, sizeof b)); if (lmus_id_local(l->fx[0].it.id)) snprintf(c->capa, sizeof c->capa, "lib:%s", l->fx[0].it.id); }
      }
    }
    for (int i = 0; i < n; i++) {
      char t = s[i].tipo;
      if (filtro == BF_LISTAS ? t != 'p' : filtro == BF_ALBUNS ? t != 'd' && t != 's' && t != 'e' : filtro == BF_ARTISTAS ? t != 'a' : 0) continue;
      { LmpCartao *c = bibMais(); if (c) *c = s[i]; }
    }
    if (filtro == BF_TUDO || filtro == BF_ARTISTAS) for (int i = 0; i < lmpv_n_artistas(); i++) {
      LtItem a;
      const char *u;
      LmpCartao *c;
      if (!lmpv_artista(i, &a) || !(u = strstr(a.canalUrl, "/UC")) || !(c = bibMais())) continue;
      c->tipo = 'a'; snprintf(c->id, sizeof c->id, "%.63s", u + 1); snprintf(c->tit, sizeof c->tit, "%s", a.canal); snprintf(c->capa, sizeof c->capa, "%s", a.avatar);
    }
    if ((filtro == BF_TUDO || filtro == BF_LISTAS) && ytconta_ligada()) {
      static YtcLista ls[YTC_LISTAS];
      int k = ytconta_listas(ls, YTC_LISTAS);
      for (int i = 0; i < k; i++) {
        LmpCartao *c;
        if (ls[i].n <= 0 || !(c = bibMais())) continue;
        c->tipo = 'p'; snprintf(c->id, sizeof c->id, "Y:%.60s", ls[i].id); snprintf(c->tit, sizeof c->tit, "%.139s", ls[i].titulo); snprintf(c->capa, sizeof c->capa, "%s", ls[i].capa);
        snprintf(c->quem, sizeof c->quem, ls[i].n == 1 ? i18n("%d música") : i18n("%d músicas"), ls[i].n);
      }
    }
  }
  if (ordemAZ && nBib - ini > 1) qsort(bib + ini, (size_t)(nBib - ini), sizeof *bib, porNome);
}
// A picture by the name in a card: "lib:<song>" is a cover of the server or the device.
static const char *urlDe(const char *c, char *b, size_t n) {
  if (strncmp(c, "lib:", 4)) return c;
  b[0] = 0;
  return lmstudio_lib_capa_url(c + 4, b, n) ? b : "";
}
// Twice a second at most: the lists that change by themselves.
static void listasPasso(void) {
  static Uint32 em; static unsigned adnGer = ~0u;
  if (em && agoraT - em < 600u) return;
  em = agoraT ? agoraT : 1u;
  if (tl.t == T_INICIO || !lRec.v) listaPor(&lRec, tmpIt, recentes(tmpIt, 24));
  if (tl.t == T_INICIO) listaPor(&lPV, tmpIt, lmus_lista_itens(LM_L_PARAVOCE, tmpIt, LT_MAX_ITENS));
  if (tl.t == T_INICIO || tl.t == T_EXPLORA) listaPor(&lAlta, tmpIt, legacytube_itens_slot(LT_SLOT_KMUSICA, tmpIt, LT_MAX_ITENS));
  if (tl.t == T_BUSCA && adnGer != lmaddon_busca_geracao()) {
    LmaAchado *a = calloc(40, sizeof *a);
    int n = a ? lmaddon_achados(a, 40) : 0;
    adnGer = lmaddon_busca_geracao();
    if (!adnChave) adnChave = calloc(40, sizeof *adnChave);
    if (!adnChave) n = 0;
    for (int i = 0; i < n; i++) { tmpIt[i] = a[i].it; snprintf(adnChave[i], sizeof adnChave[i], "%s", a[i].chave); }
    listaPor(&lAdn, tmpIt, n);
    free(a);
  }
}
