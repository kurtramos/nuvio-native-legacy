// LEGACYMUSIC V3: the menus, what each thing does, the keys, the finger and the frame.

// --- moving between pages ------------------------------------------------------------------------
static int inicioDe(int t) { return t == T_INICIO ? I_TOCAR : t == T_EXPLORA ? C_CARTAO : t == T_CHARTS ? I_TOCAR : t == T_BUSCA ? I_CAMPO : t == T_TOCA || t == T_CLIPE ? N_PLAY : t == T_LETRA ? L_FECHA : t == T_FILA ? ID(0, 0) : t == T_GRADE ? I_GRADE : t == T_PAG ? I_TOCAR : t == T_BIBLIO && !cel() ? B_FONTE + bFonte : I_FILTRO; }
static void entrar(void) { fase++; okEm = 0; ov = OV_NADA; pega = -1; focarFoco = 1; }
static void ir(int t, const char *id, const char *tit) {   // a new page over the present one
  if (tl.t == t && (!id || !strcmp(tl.id, id))) return;
  procura.que = 0;   // a late "go to artist" does not pull the person away
  tl.foco = foco;
  if (nPilha == (int)(sizeof pilha / sizeof *pilha)) { memmove(pilha, pilha + 1, sizeof pilha - sizeof *pilha); nPilha--; }
  pilha[nPilha++] = tl;
  memset(&tl, 0, sizeof tl);
  tl.t = t; snprintf(tl.id, sizeof tl.id, "%s", id ? id : ""); snprintf(tl.tit, sizeof tl.tit, "%s", tit ? tit : "");
  foco = inicioDe(t); rolAlvo = 0.0f;
  entrar();
}
static void raiz(int t) {   // a tab: the way back starts again
  int d = !cel() && t != T_BUSCA ? ABA_ID[abaDe(t)] : inicioDe(t);
  procura.que = 0;
  if (tl.t == t) { tl.rol = rolAlvo = 0.0f; foco = d; return; }
  nPilha = 0;
  memset(&tl, 0, sizeof tl);
  tl.t = t; foco = d; rolAlvo = 0.0f;
  entrar();
}
static void pastaSubir(void) {   // one folder up
  char *u = strrchr(bPasta, '/');
  if (u) *u = 0; else bPasta[0] = 0;
  tl.rol = rolAlvo = 0.0f; foco = bPasta[0] ? B_SUBIR : I_FILTRO + BF_PASTAS; fase++;
}
static void voltar(void) {
  if (pega >= 0) { pega = -1; return; }
  if (tl.t == T_BIBLIO && tl.filtro == BF_PASTAS && bPasta[0]) { pastaSubir(); return; }
  procura.que = 0;
  if (tl.t == T_BUSCA && busca[0] && !nPilha) { busca[0] = 0; lmaddon_buscar(""); foco = I_CAMPO; tl.rol = rolAlvo = 0.0f; tl.filtro = 0; return; }
  if (nPilha) { tl = pilha[--nPilha]; foco = tl.foco; rolAlvo = tl.rol; entrar(); focarFoco = 0; return; }
  if (tl.t != T_INICIO) { raiz(T_INICIO); return; }
  sair_ = 1;
}
static void abrirBusca(const char *q) {
  snprintf(busca, sizeof busca, "%s", q);
  if (tl.t != T_BUSCA) raiz(T_BUSCA);
  tl.rol = rolAlvo = 0.0f; tl.filtro = 0; foco = busca[0] ? I_FILTRO : I_CAMPO; focarFoco = 1; melhorTem = 0; melhorDe[0] = 0;
  lmaddon_buscar(busca);   // typed by the person: their add-ons are asked too
}
static void digitar(int que, const char *titulo, const char *dica, const char *ini) {
  teclaPara = que;
  teclado_abrir_com(titulo, dica, 60, TECLADO_ALFA_NOME ",", ini);
  teclado_aceitar_utf8(1);
}
static void avisoLista(const char *nome) { char t[200]; snprintf(t, sizeof t, i18n("Adicionada a %s"), nome); ilha_avisar("lmlista", ILHA_OK, "aj_check", t, 2600u, 0); }

// --- playing ---------------------------------------------------------------------------------------
static void esquecerPend(void) { chCancelar(); if (pend.alea != 2) pend.id[0] = 0; }   // something else was chosen; songs on their way to the queue still go
static void tocarFaixas(const LmpFaixa *f, int n, int k, const char *nome, int alea, const char *fonte) {
  static LtItem v[LM_FILA_MAX];
  int ini = 0, m = 0;
  if (n < 1 || !f) return;
  esquecerPend();
  if (alea) { srand((unsigned)SDL_GetTicks()); k = rand() % n; }
  if (k < 0 || k >= n) k = 0;
  if (n > LM_FILA_MAX) { ini = k > 5 ? k - 5 : 0; if (ini + LM_FILA_MAX > n) ini = n - LM_FILA_MAX; }
  for (int i = ini; i < n && m < LM_FILA_MAX; i++) { mapaPor(&f[i]); v[m++] = f[i].it; }
  snprintf(deOnde, sizeof deOnde, "%.139s", nome ? nome : "");
  if (alea != lmus_aleatorio() && (alea || nome)) { if (alea) lmus_aleatorio_alternar(); }
  if (fonte) lmus_tocar_lista_de(v, m, k - ini, fonte); else lmus_tocar_lista(v, m, k - ini);
  filaLida = 0;
}
static void abrirTocando(void) { if (curTem || lmus_tem()) ir(T_TOCA, NULL, NULL); }
static void radio(const LtItem *it) {
  if (lmus_id_local(it->id)) return;
  esquecerPend();
  snprintf(deOnde, sizeof deOnde, "%.139s", it->titulo);
  lmus_radio(it);
}
static void abrirCartao(const LmpCartao *c, const char *nomeFileira) {
  (void)nomeFileira;
  if (!c->id[0] || c->tipo == 'm') return;
  ir(T_PAG, c->id, c->tit);
}
static void tocarPagina(const char *id, int alea) {   // at once, or as soon as it is here
  const LmpPagina *p;
  if (!ehLocal(id)) lmp_repetir(id); else pedirPagina(id);
  p = paginaDe(id);
  if (p && p->nFx) { tocarFaixas(p->fx, p->nFx, 0, p->nome, alea, NULL); pend.id[0] = 0; return; }
  snprintf(pend.id, sizeof pend.id, "%s", id); pend.alea = alea;
}
static void tocarLinha(int r, int i) {
  const LmpFaixa *f = fon[r].f;
  if (!f || i < 0 || i >= fon[r].n) return;
  if (tl.t == T_FILA) { if (pend.alea != 2) pend.id[0] = 0; lmus_ir(i); filaLida = 0; foco = ID(0, 0); return; }
  if (chLinhaOk(r, i)) return;
  if (tocaAgora(f[i].it.id)) { abrirTocando(); return; }
  if (tl.t == T_BUSCA && r == 2 && adnChave) tocarFaixas(f, fon[r].n, i, fon[r].nome, 0, adnChave[i]);
  else tocarFaixas(f, fon[r].n, i, fon[r].p ? fon[r].p->nome : fon[r].nome, 0, tl.t == T_BUSCA && lAdn.n && r == 0 ? LMA_YT : NULL);
}
static void irArtistaDe(const LmpFaixa *f, int que) {   // 1 the artist, 2 the album of a song
  const char *id = que == 1 ? f->artId : f->albId;
  if (id[0]) { ir(T_PAG, id, que == 1 ? f->it.canal : f->alb); return; }
  if (lmus_id_local(f->it.id)) {   // from the queue: look it up in the library
    libLer();
    for (int i = 0; i < nLib; i++) if (!strcmp(lib[i].id, f->it.id)) { char k[32]; snprintf(k, sizeof k, que == 1 ? "L:a:%08x" : "L:d:%08x", que == 1 ? hArt(&lib[i]) : hAlb(&lib[i])); ir(T_PAG, k, ""); return; }
    return;
  }
  if (!legacytube_disponivel()) return;
  procura.que = que; procura.f = *f; procura.em = agoraT ? agoraT : 1u;
  snprintf(procura.q, sizeof procura.q, "?s:%.120s %.80s", f->it.titulo, f->it.canal);
  lmp_repetir(procura.q);
}
static void procurarPasso(void) {
  const LmpPagina *p;
  int m = -1, q = procura.que, mesma = 0;
  if (!q) return;
  p = lmp_pagina(procura.q);
  if (!p && lmp_estado(procura.q) != LT_ERRO && agoraT - procura.em < 15000u) return;
  procura.que = 0;
  for (int i = 0; p && i < p->nFx; i++) {
    const LmpFaixa *f = &p->fx[i];
    if (!(q == 1 ? f->artId : f->albId)[0]) continue;
    if (!strcmp(f->it.id, procura.f.it.id)) { m = i; break; }
    // Same artist (their name may be in the video's title) and, for the album, the same song.
    { const char *t = procura.f.it.titulo, *c = procura.f.it.canal;
      int ar = f->it.canal[0] && ((c[0] && contem(f->it.canal, c)) || contem(c, f->it.canal) || contem(t, f->it.canal)), ti = f->it.titulo[0] && t[0] && (contem(f->it.titulo, t) || contem(t, f->it.titulo));
      if (ar && ti && (m < 0 || !mesma)) { m = i; mesma = 1; }
      else if (ar && q == 1 && m < 0) m = i; }
  }
  if (m < 0) { ilha_avisar("lmnovo", ILHA_INFO, "aj_music", q == 1 ? i18n("Não achei a página deste artista.") : i18n("Não achei o álbum desta música."), 3200u, 0); return; }
  { LmpFaixa g = p->fx[m]; if (!mesma && strcmp(g.it.id, procura.f.it.id)) g.albId[0] = g.alb[0] = 0; snprintf(g.it.id, sizeof g.it.id, "%s", procura.f.it.id); mapaPor(&g); irArtistaDe(&p->fx[m], q); }
}

// --- the menus ---------------------------------------------------------------------------------------
enum { M_SEGUINTE = 1, M_FILA, M_ARTISTA, M_ALBUM, M_RADIO, M_LISTA, M_SALVAR, M_PARAR, M_MOVER, M_TIRAF, M_TIRAL, M_SOBE, M_DESCE, M_SEGUEA, M_HIST,
       M_EQ, M_REP, M_ALEA, M_ESTILO, M_MOSTRA, M_GIRA, M_CAMINHO, M_TOCARDE, M_CONT, M_CARTAO, M_PARATUDO,
       M_CTOCA, M_CALEA, M_CABRE, M_CGUARDA, M_CFILA, M_CNOME, M_CAPAGA, M_PRIMEIRO, M_ENC, M_MELHOR, M_LNOVA, M_LPOR, M_BIB = 1000 };
typedef struct { int c; const char *ic; char s[120], v[90]; int on; } MItem;
static MItem mi[40]; static int nMi, confirma, listaDe;   // listaDe: the menu came from the playlists' choice
static void M(int c, const char *ic, const char *s, const char *v, int on) {
  if (nMi == (int)(sizeof mi / sizeof *mi)) return;
  mi[nMi].c = c; mi[nMi].ic = ic; mi[nMi].on = on;
  snprintf(mi[nMi].s, sizeof mi[0].s, "%s", s); snprintf(mi[nMi].v, sizeof mi[0].v, "%s", v ? v : ""); nMi++;
}
static void ativar(int id);
static void montarMenu(void) {
  nMi = 0;
  if (ov == OV_BIB) {   // what can be done with the Library, on a phone
    static LmsServidorCfg c;
    int id[8], n; const char *s[8], *ic[8];
    lmstudio_lib_servidor_obter(&c);
    n = bibAcoes(id, s, ic, c.url);
    for (int i = 0; i < n; i++) M(M_BIB + id[i], ic[i], s[i], NULL, 0);
    return;
  }
  if (ov == OV_LISTAS) {
    M(M_LNOVA, "aj_plus", i18n("Nova playlist"), NULL, 0);
    for (int i = 0; i < lmcol_listas(); i++) { char v[40]; int n = lmcol_lista(i)->n; snprintf(v, sizeof v, n == 1 ? i18n("%d música") : i18n("%d músicas"), n); M(M_LPOR + i, "aj_list-music", lmcol_lista(i)->nome, v, 0); }
    return;
  }
  if (ov == OV_CARTAO) {
    int prop = propriaDe(mc.id), guard = !ehLocal(mc.id), salvo = lmcol_salvo(mc.id);
    M(M_CABRE, mc.tipo == 'a' ? "aj_user" : "aj_disc-3", i18n("Abrir"), NULL, 0);
    M(M_CTOCA, "aj_play", i18n("Tocar"), NULL, 0);
    M(M_CALEA, "aj_shuffle", i18n("Aleatório"), NULL, 0);
    M(M_CFILA, "aj_list-plus", i18n("Adicionar à fila"), NULL, 0);
    if (guard) M(M_CGUARDA, salvo ? "lms_heart" : "aj_heart", salvo ? i18n("Tirar da biblioteca") : i18n("Salvar na biblioteca"), NULL, salvo);
    if (prop >= 0) { M(M_CNOME, "aj_pencil", i18n("Renomear"), NULL, 0); M(M_CAPAGA, "aj_trash-2", confirma ? i18n("Apagar de vez?") : i18n("Apagar"), NULL, 0); }
    return;
  }
  { const LtItem *it_ = &mf.it;
    int toca = tocaAgora(it_->id), local = lmus_id_local(it_->id), adn = lmaddon_eh(it_->id), salva = lmus_salva(it_->id), para = it_->id[0] && !strcmp(lmus_para_depois(), it_->id);
    if (mCtx == CTX_FILA) { M(M_MOVER, "aj_arrow-up-down", i18n("Mover"), NULL, 0); M(M_TIRAF, "aj_list-x", i18n("Tirar da fila"), NULL, 0); }
    if (mCtx == CTX_PROPRIA) { if (mK > 0) M(M_SOBE, "aj_arrow-up", i18n("Mover para cima"), NULL, 0); if (mK + 1 < fon[0].n) M(M_DESCE, "aj_arrow-down", i18n("Mover para baixo"), NULL, 0); }
    if (!toca) { M(M_SEGUINTE, "aj_list-ordered", i18n("Tocar a seguir"), NULL, 0); if (mCtx != CTX_FILA) M(M_FILA, "aj_list-plus", i18n("Adicionar à fila"), NULL, 0); }
    if (it_->canal[0] || mf.artId[0]) M(M_ARTISTA, "aj_user", i18n("Ir para o artista"), it_->canal, 0);
    M(M_ALBUM, "aj_disc-3", i18n("Ir para o álbum"), mf.alb, 0);
    if (!local) M(M_RADIO, "aj_radio", i18n("Iniciar rádio"), NULL, 0);
    M(M_LISTA, "aj_plus", i18n("Adicionar à playlist"), NULL, 0);
    if (!local) M(M_SALVAR, salva ? "lms_heart" : "aj_heart", salva ? i18n("Tirar das curtidas") : i18n("Curtir"), NULL, salva);
    if (toca || mCtx == CTX_FILA) M(M_PARAR, "aj_square", i18n("Parar depois desta música"), para ? i18n("Ligado") : NULL, para);
    if (!local && !adn && lmpv_pode_seguir(it_)) { int s = lmpv_segue(it_); M(M_SEGUEA, s ? "aj_check" : "aj_user-plus", s ? i18n("Deixar de seguir o artista") : i18n("Seguir o artista"), NULL, s); }
    if (mCtx == CTX_PROPRIA) M(M_TIRAL, "aj_trash-2", i18n("Tirar da playlist"), NULL, 0);
    if (tl.t == T_INICIO && !local && ltbib_hist_achar(legacytube_bib(), it_->id) && mCtx == CTX_LISTA) M(M_HIST, "aj_clock", i18n("Tirar do histórico"), NULL, 0);
    if (mCtx == CTX_TOCANDO) {
      const SomEq *eq = som_eq();
      if (lmus_pode_melhorar()) M(M_MELHOR, "aj_gem", i18n("Melhorar a qualidade"), i18n("Procurar uma fonte sem perdas"), 0);
      int rep = lmus_repeticao();
      char de[80] = "";
      if (!strcmp(lmus_fonte(), LMA_YT)) snprintf(de, sizeof de, "YouTube Music"); else if (lmus_fonte()[0]) lmaddon_nome_de(lmus_fonte(), de, sizeof de);
      M(M_EQ, "aj_sliders-vertical", i18n("Equalizador"), eq && eq->ligado ? i18n(someq_preset_nome(eq->preset)) : i18n("Desligado"), 0);
      M(M_REP, rep == LM_REP_UMA ? "aj_repeat-1" : "aj_repeat", rep == LM_REP_TUDO ? i18n("Repetir tudo") : rep == LM_REP_UMA ? i18n("Repetir uma") : i18n("Repetir desligado"), NULL, rep != LM_REP_NAO);
      M(M_ALEA, "aj_shuffle", i18n("Aleatório"), lmus_aleatorio() ? i18n("Ligado") : i18n("Desligado"), lmus_aleatorio());
      M(M_CONT, "lms_infinity", i18n("Reprodução automática"), ajustes_lm_radio_fim() ? i18n("Ligado") : i18n("Desligado"), ajustes_lm_radio_fim());
      if (legacytube_disponivel()) M(M_PRIMEIRO, "aj_clapperboard", i18n("O que toca primeiro"), vsNome(ajustes_lm_versao()), 0);
      { LmusEncaixe x; if (lmus_encaixe(&x)) M(M_ENC, "aj_quote", i18n("Letra que encaixa"), lmus_letra_ajuste() ? i18n("Ajustada") : NULL, 0); }
      M(M_ESTILO, "aj_layout-template", i18n("Estilo do player"), estNome(lmvisual_estilo()), 0);
      M(M_MOSTRA, "aj_list-checks", i18n("O que mostrar"), NULL, 0);
      M(M_GIRA, "aj_rotate-cw", i18n("Girar o player"), cel() ? lmvisual()->cel == LMV_CEL_PE ? i18n("Em pé") : lmvisual()->cel == LMV_CEL_DEITADO ? i18n("Deitado") : i18n("Automático") : NULL, 0);
      M(M_CAMINHO, "aj_audio-lines", i18n("Caminho do áudio"), NULL, 0);
      if (lmstudio_ui_da_para_tocar_de()) M(M_TOCARDE, "aj_puzzle", i18n("Tocar de"), de, 0);
      M(M_CARTAO, "lms_share", i18n("Compartilhar"), NULL, 0);
      M(M_PARATUDO, "aj_x", i18n("Parar a música"), NULL, 0);
    } }
}
static void menuAbrir(int qual) {
  if (ov == OV_NADA) focoFora = foco;
  ov = qual; fase++; foco = I_MENU; mRol = mAlvo = 0.0f; confirma = 0; okEm = 0;
  montarMenu();
  if (!nMi) { ov = OV_NADA; foco = focoFora; }
}
static void menuFechar(void) { if (ov) { ov = OV_NADA; foco = focoFora; fase++; okEm = 0; free(guarda); guarda = NULL; nGuarda = 0; } }
static void menuTocando(void) { faixaDe(&curIt, &mf); mCtx = CTX_TOCANDO; mK = -1; if (curTem) menuAbrir(OV_MENU); }
// The menu of whatever has the focus: 1 when there was one.
static int menuDe(int id) {
  if (ov || id < 0) return 0;
  if (id >= I_GRADE) { int i = id - I_GRADE; if (!grade || i >= naGrade) return 0; mc = grade[i]; menuAbrir(OV_CARTAO); return 1; }
  if (id >= I_LINHA) {
    int r = id / I_LINHA - 1, i = id % I_LINHA;
    if (r < 0 || r >= FILEIRAS || i >= fon[r].n) return 0;
    if (fon[r].f && !fon[r].f[i].it.id[0]) { if (tl.t != T_CHARTS || tl.filtro != CF_ALBUNS) chMenu(&fon[r].f[i], i); return 0; }   // a line of a chart: its song first
    if (fon[r].f) { mf = fon[r].f[i]; mCtx = tl.t == T_FILA ? CTX_FILA : fon[r].propria >= 0 ? CTX_PROPRIA : CTX_LISTA; mK = i; menuAbrir(OV_MENU); return 1; }
    if (fon[r].c) { mc = fon[r].c[i]; menuAbrir(OV_CARTAO); return 1; }
    return 0;
  }
  if (tl.t == T_PAG) { const LmpPagina *p = paginaDe(tl.id); if (!p) return 0; cartaoDaPagina(p, &mc); menuAbrir(OV_CARTAO); return 1; }
  if (tl.t == T_INICIO && id <= I_CORACAO && id >= I_TOCAR && her.id[0]) { if (her.tipo == 'm') return 0; mc = her; menuAbrir(OV_CARTAO); return 1; }
  if (id == I_MINI && curTem && radio_eh(curIt.id)) { pedeRadio = 2; return 1; }
  if (curTem && (tl.t == T_TOCA || tl.t == T_LETRA || tl.t == T_CLIPE || id == I_MINI)) { menuTocando(); return 1; }
  return 0;
}
static void ptMenuFaixa(int id, int f) { if (f != fase) return; foco = id; if (ponteiro_ok_longo()) return; menuDe(id); }

static void porNaLista(int i) {
  char nome[100];
  if (i < 0 || !lmcol_lista(i) || !nGuarda) return;
  snprintf(nome, sizeof nome, "%s", lmcol_lista(i)->nome);
  if (nGuarda == 1 && lmaddon_eh(guarda[0].it.id)) {   // an add-on's song: the same one on YouTube Music is what can be kept
    LtItem o;
    int r = lmus_salvavel(&guarda[0].it, &o);
    if (!r) { if (nEsp == N_ESP) return; esp[nEsp].f = guarda[0]; snprintf(esp[nEsp++].lista, sizeof esp[0].lista, "%s", lmcol_lista(i)->chave); ilha_avisar("lmlista", ILHA_INFO, "aj_music", i18n("Procurando esta música no YouTube Music…"), 2600u, 0); return; }
    if (r < 0) { ilha_avisar("lmlista", ILHA_ERRO, "aj_music", i18n("Esta música só existe no seu addon e não entra em playlists."), 4000u, 0); return; }
    guarda[0].it = o;
  }
  if (lmcol_por(i, guarda, nGuarda) > 0) avisoLista(nome);
  else ilha_avisar("lmlista", ILHA_INFO, "aj_list-music", lmcol_lista(i)->n >= LMCOL_FX ? i18n("Esta playlist está cheia.") : i18n("Já está nesta playlist."), 2800u, 0);
}
static void guardar(const LmpFaixa *f, int n) { free(guarda); guarda = NULL; nGuarda = 0; if (n > 0 && (guarda = malloc(sizeof *f * (size_t)n))) { memcpy(guarda, f, sizeof *f * (size_t)n); nGuarda = n; } }
static int filaPor(const LmpFaixa *f, int n) { int k = 0; for (int i = 0; i < n; i++) { mapaPor(&f[i]); k += lmus_fila_adicionar(&f[i].it) != 0; } filaLida = 0; return k; }
// Where a song of the queue is now: the queue walks by itself while a menu is open.
static int posNaFila(const char *id, int perto) {
  int m = -1;
  filaLida = 0; filaLer();
  for (int i = 0; i < lFila.n; i++) if (!strcmp(lFila.v[i].it.id, id) && (m < 0 || abs(i - perto) < abs(m - perto))) m = i;
  return m;
}
static void menuAcao(int k) {
  int c, prop;
  if (k < 0 || k >= nMi) return;
  c = mi[k].c;
  if (ov == OV_BIB) { menuFechar(); ativar(c - M_BIB); return; }
  if (ov == OV_LISTAS) {
    if (c == M_LNOVA) { digitar(TK_NOVA, i18n("Nova playlist"), i18n("Nome da playlist"), ""); return; }
    porNaLista(c - M_LPOR); menuFechar(); return;
  }
  if (c == M_LISTA) { guardar(&mf, 1); ov = OV_LISTAS; fase++; foco = I_MENU; mRol = mAlvo = 0.0f; montarMenu(); return; }
  if (c == M_CAPAGA && !confirma) { confirma = 1; montarMenu(); return; }
  if (c == M_REP) { lmus_repetir_ciclar(); montarMenu(); return; }
  if (c == M_ALEA) { lmus_aleatorio_alternar(); filaLida = 0; montarMenu(); return; }
  if (c == M_CONT) { ajustes_lm_definir_radio_fim(!ajustes_lm_radio_fim()); montarMenu(); return; }
  prop = propriaDe(ov == OV_CARTAO ? mc.id : tl.id);
  menuFechar();
  switch (c) {
    case M_SEGUINTE: mapaPor(&mf); lmus_tocar_a_seguir(&mf.it); filaLida = 0; ilha_avisar("lmfila", ILHA_OK, "aj_list-ordered", i18n("Toca a seguir"), 2200u, 0); break;
    case M_FILA: { int ok = filaPor(&mf, 1); ilha_avisar("lmfila", ok ? ILHA_OK : ILHA_INFO, "aj_list-plus", ok ? i18n("Adicionada à fila") : i18n("A fila está cheia."), 2200u, 0); break; }
    case M_ARTISTA: irArtistaDe(&mf, 1); break;
    case M_ALBUM: irArtistaDe(&mf, 2); break;
    case M_RADIO: radio(&mf.it); break;
    case M_SALVAR: lmus_salvar_alternar(&mf.it); break;
    case M_PARAR: lmus_parar_depois(mf.it.id); break;
    case M_MOVER: pega = posNaFila(mf.it.id, mK); if (pega >= 0) { foco = ID(0, pega); snprintf(pegaId, sizeof pegaId, "%s", mf.it.id); } break;
    case M_TIRAF: { int i = posNaFila(mf.it.id, mK); if (i < 0) break; lmus_fila_tirar(i); filaLida = 0; if (i) foco = ID(0, i - 1); break; }
    case M_TIRAL: lmcol_tirar(prop, mK); if (mK) foco = ID(0, mK - 1); break;
    case M_SOBE: lmcol_mover(prop, mK, -1); foco = ID(0, mK - 1); focarFoco = 1; break;
    case M_DESCE: lmcol_mover(prop, mK, 1); foco = ID(0, mK + 1); focarFoco = 1; break;
    case M_SEGUEA: { int s = lmpv_seguir_alternar(&mf.it); char t[160]; snprintf(t, sizeof t, s ? i18n("Seguindo %s") : i18n("Deixou de seguir %s"), mf.it.canal); ilha_avisar("lmseg", ILHA_OK, s ? "aj_check" : "aj_user", t, 2400u, 0); break; }
    case M_HIST: if (ltbib_hist_remover(legacytube_bib(), mf.it.id)) legacytube_bib_gravar(); lRec.n = 0; listaPor(&lRec, tmpIt, recentes(tmpIt, 24)); break;
    case M_MELHOR: lmus_melhorar(); break;
    case M_EQ: eqtela_abrir(); break;
    case M_ESTILO: folhaAbrir(OV_ESTILO); break;
    case M_MOSTRA: folhaAbrir(OV_MOSTRAR); break;
    case M_GIRA: folhaAbrir(OV_GIRAR); break;
    case M_PRIMEIRO: folhaAbrir(OV_PRIMEIRO); break;
    case M_ENC: folhaAbrir(OV_ENCAIXE); break;
    case M_CAMINHO: lmcaminho_abrir(3); break;
    case M_TOCARDE: lmstudio_ui_sobre_abrir(LMS_S_TOCAR_DE); break;
    case M_CARTAO: lmstudio_ui_sobre_abrir(LMS_S_CARTAO); break;
    case M_PARATUDO: esquecerPend(); lmus_parar(); if (tl.t == T_TOCA) voltar(); break;
    case M_CABRE: abrirCartao(&mc, NULL); break;
    case M_CTOCA: tocarPagina(mc.id, 0); break;
    case M_CALEA: tocarPagina(mc.id, 1); break;
    case M_CFILA: { const LmpPagina *p; if (!ehLocal(mc.id)) lmp_repetir(mc.id); else pedirPagina(mc.id); p = paginaDe(mc.id);
      if (p && p->nFx) { char t[80]; int n = filaPor(p->fx, p->nFx); snprintf(t, sizeof t, n == 1 ? i18n("%d música na fila") : i18n("%d músicas na fila"), n); ilha_avisar("lmfila", ILHA_OK, "aj_list-plus", t, 2400u, 0); }
      else { snprintf(pend.id, sizeof pend.id, "%s", mc.id); pend.alea = 2; } break; }
    case M_CGUARDA: lmcol_salvar_alternar(&mc); break;
    case M_CNOME: if (prop >= 0) snprintf(listaNome, sizeof listaNome, "%s", lmcol_lista(prop)->chave); if (prop >= 0) digitar(TK_NOME, i18n("Renomear"), i18n("Nome da playlist"), lmcol_lista(prop)->nome); break;
    case M_CAPAGA: lmcol_apagar(prop); if (tl.t == T_PAG && !strcmp(tl.id, mc.id)) voltar(); break;
    default: break;
  }
}
static int rolar(const PonteiroRolagem *e);
static void desenharMenu(void) {
  int fl = retr();
  float w = fl ? LW : fminf(X(430), LW - X(40)), lh = X(fl ? 52 : 52), cab = X(92), h, x, y, m = X(14), vis;
  char b[640], s[220];
  montarMenu();
  nIt = 0; cy0 = 0; cy1 = LH;
  gfx_cor((GfxRect){ 0, 0, LW, LH }, 0, 0.012f, 0.016f, 0.026f, 0.58f);
  ponteiro_camada();
  ponteiro_rolagem(rolar);   // the new layer dropped the page's: without it the finger does not scroll the menu
  ponteiro_alvo(0, 0, LW, LH, NULL, ptAtiva, I_VOLTAR, fase);
  h = cab + lh * (float)nMi + m + (fl ? X(14) : 0.0f);
  { float lim = fl ? LH - X(60) : LH - X(48); if (h > lim) h = lim; }
  x = fl ? 0.0f : LW - w - X(56); y = fl ? LH - h : (LH - h) * 0.5f;
  if (!fl && x < X(20)) x = X(20);
  { GfxRect r = { x, y, w, h + (fl ? X(24) : 0.0f) };
    float k = ra(r, 24);
    if (!simples()) gfx_rect((GfxRect){ x - X(30), y - X(10), w + X(60), h + X(50) }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.1f, 0, 0, 0, 0.5f);
    gfx_cor(r, k, pal.baixo[0] * 0.6f + 0.070f, pal.baixo[1] * 0.6f + 0.075f, pal.baixo[2] * 0.6f + 0.092f, 1.0f);
    gfx_vidro_aro(r, k, 1.4f, 1, 1, 1, 0.14f); }
  ponteiro_alvo(x, y, w, h, NULL, NULL, 0, 0);
  if (fl) gfx_cor((GfxRect){ LW * 0.5f - X(20), y + X(8), X(40), X(4) }, 0.5f, 1, 1, 1, 0.3f);
  { const char *capa, *t1, *t2;
    int red = 0;
    if (ov == OV_CARTAO) { capa = mc.capa; t1 = mc.tit; subCartao(&mc, 1, s, sizeof s); t2 = s; red = mc.tipo == 'a'; }
    else if (ov == OV_BIB) { capa = ""; t1 = i18n("Biblioteca"); t2 = fonteNome(bFonte); }
    else if (ov == OV_LISTAS) { capa = nGuarda ? guarda[0].it.capa : ""; t1 = i18n("Adicionar à playlist"); t2 = nGuarda == 1 ? guarda[0].it.titulo : deOnde; }
    else { capa = mf.it.capa[0] ? mf.it.capa : capaDe(&mf.it, b, sizeof b); t1 = mf.it.titulo; t2 = mf.it.canal; }
    foto(capa, (GfxRect){ x + X(18), y + X(20), X(56), X(56) }, 0.16f, red);
    TT(E(18, 1), t1, x + X(90), y + X(27), w - X(110), CW, 1.0f, 0);
    TT(E(14, 0), t2, x + X(90), y + X(52), w - X(110), CW, 0.66f, 0); }
  vis = h - cab - m - (fl ? X(14) : 0.0f);
  mMax = fmaxf(0.0f, lh * (float)nMi - vis);
  if (foco >= I_MENU && foco < I_MENU + nMi && !cel()) { float a = lh * (float)(foco - I_MENU); if (a < mAlvo) mAlvo = a; if (a + lh > mAlvo + vis) mAlvo = a + lh - vis; }
  mAlvo = anim_clamp(mAlvo, 0.0f, mMax);
  mRol = cel() || animRed() ? mAlvo : mRol + (mAlvo - mRol) * 0.35f;
  cy0 = y + cab; cy1 = y + cab + vis;
  { GfxRecorteAnt rr = gfx_recorte_dentro(x, cy0 - X(2), w, vis + X(4));
    for (int i = 0; i < nMi; i++) {
      GfxRect r = { x + X(12), y + cab + lh * (float)i - mRol, w - X(24), lh - X(2) };
      int f = emFoco(I_MENU + i);
      Cor c = f ? CP : mi[i].on ? CA() : CW;
      float vw = 0.0f, cy = r.y + r.h * 0.5f, px = 15.5f, tw;
      TxtEstilo ev = cabe(13.5f, 10.5f, 0, mi[i].v, X(120)), e;
      item(I_MENU + i, r);
      if (cy < cy0 - lh || cy > cy1 + lh) continue;
      if (f) gfx_cor(r, ra(r, 13), 1, 1, 1, 1);
      ico(mi[i].ic, r.x + X(24), cy, X(20), c, 1.0f);
      tw = larg(E(px, 1), mi[i].s);
      if (mi[i].v[0]) vw = fminf(larg(ev, mi[i].v) + 2.0f, fmaxf(X(84), r.w - X(76) - tw));
      if (vw > 0.0f) TT(ev, mi[i].v, r.x + r.w - X(14), cy - altE(ev) * 0.5f, vw, c, 0.66f, 2);
      { float lim = r.w - X(66) - vw; while (px > 10.0f && larg(E(px, 1), mi[i].s) > lim) px -= 1.0f; e = E(px, 1); TT(e, mi[i].s, r.x + X(52), cy - altE(e) * 0.5f, lim, c, 1.0f, 0); }
    }
    gfx_recorte_voltar(rr); }
}

// --- what each thing does -------------------------------------------------------------------------------
static void salvarFila(void) {
  char nome[100];
  int i;
  static LmpFaixa v[LMCOL_FX];
  int n = 0;
  if (!curTem) return;
  if (!lmaddon_eh(curIt.id)) faixaDe(&curIt, &v[n++]);
  filaLida = 0; filaLer();
  for (int k = 0; k < lFila.n && n < LMCOL_FX; k++) if (!lmaddon_eh(lFila.v[k].it.id)) v[n++] = lFila.v[k];
  if (!n) { ilha_avisar("lmlista", ILHA_ERRO, "aj_music", i18n("Esta música só existe no seu addon e não entra em playlists."), 4000u, 0); return; }
  snprintf(nome, sizeof nome, "%.90s", deOnde[0] ? deOnde : i18n("Minha playlist"));
  if ((i = lmcol_criar(nome)) < 0) { ilha_avisar("lmlista", ILHA_ERRO, "aj_list-music", i18n("Você já tem 20 playlists. Apague uma para criar outra."), 4000u, 0); return; }
  lmcol_por(i, v, n); avisoLista(nome);
}
static void verTudo(int fil) {
  if (tl.t == T_PAG) {
    const LmpPagina *p = paginaDe(tl.id);
    if (!p) return;
    if (fil == 0 && p->maisFx[0]) { ir(T_PAG, p->maisFx, p->nome); return; }
    if (fil >= 1 && fil <= 3 && p->mais[fil - 1][0]) { char id[200], t[140]; snprintf(id, sizeof id, "%s", p->mais[fil - 1]); snprintf(t, sizeof t, "%.139s", p->nome); ir(T_GRADE, id, t); }
  } else if (tl.t == T_EXPLORA && fil == 9) ir(T_CHARTS, "", "");
  else if (tl.t == T_EXPLORA) ir(T_GRADE, "novos", i18n("Novos álbuns"));
  else if (tl.t == T_BUSCA) { tl.filtro = fil == 0 ? 1 : fil - 1; tl.rol = rolAlvo = 0.0f; foco = I_FILTRO + tl.filtro; }
}
static void ativar(int id) {
  if (ehFolha()) { folhaAtivar(id); return; }
  if (ov) { if (id == I_VOLTAR) menuFechar(); else if (id >= I_MENU && id < I_MENU + nMi) menuAcao(id - I_MENU); return; }
  if (chAtivar(id)) return;
  if (id >= I_GRADE) { int i = id - I_GRADE; if (grade && i < naGrade) abrirCartao(&grade[i], NULL); return; }
  if (tl.t == T_BIBLIO && id >= ID(FILEIRAS - 2, 0) && id < ID(FILEIRAS - 1, 0)) {   // a folder opens
    int i = id - ID(FILEIRAS - 2, 0); size_t k = strlen(bPasta);
    if (i < nBPst && k + strlen(bPst[i].nome) + 2 < sizeof bPasta) { char nm[200]; snprintf(nm, sizeof nm, "%s", bPst[i].nome); snprintf(bPasta + k, sizeof bPasta - k, "%s%s", k ? "/" : "", nm); tl.rol = rolAlvo = 0.0f; foco = B_SUBIR; fase++; }
    return;
  }
  if (id >= B_FONTE && id <= B_FONTE + FT_N) {
    int k = id - B_FONTE;
    if (k == FT_N) { lmaddontela_abrir(); return; }
    bFonte = k; bPasta[0] = 0; tl.rol = rolAlvo = 0.0f; tl.h[FILEIRAS - 1] = 0.0f;
    if ((k == FT_SERV || k == FT_YT) && tl.filtro == BF_PASTAS) tl.filtro = BF_ALBUNS;
    if (k == FT_YT) bHi = 0;
    return;
  }
  if (id >= I_LINHA) {
    int r = id / I_LINHA - 1, i = id % I_LINHA;
    if (r < 0 || r >= FILEIRAS || i >= fon[r].n) return;
    if (pega >= 0) { pega = -1; return; }
    if (fon[r].f) tocarLinha(r, i); else if (fon[r].c) { if (fon[r].c[i].tipo == 'm') return; abrirCartao(&fon[r].c[i], fon[r].nome); }
    return;
  }
  if (id >= I_HUMOR && id < I_HUMOR + 8) { char q[60]; snprintf(q, sizeof q, "?p:%s", HUMQ[id - I_HUMOR]); if (legacytube_disponivel()) ir(T_GRADE, q, humorNome(id - I_HUMOR)); return; }
  if (id >= I_FILTRO && id < I_FILTRO + 9) {
    int k = id - I_FILTRO;
    if (tl.t == T_BIBLIO) { bPasta[0] = 0; if (k == BF_PASTAS && (bFonte == FT_SERV || bFonte == FT_YT)) k = BF_LISTAS; }
    pilVer = 1;
    tl.filtro = k; tl.rol = rolAlvo = 0.0f; return;
  }
  if (id == I_ABA_CH) { raiz(T_CHARTS); return; }
  if (id == I_ABA_RD || (id == I_MINI && curTem && radio_eh(curIt.id))) { pedeRadio = id == I_MINI ? 2 : 1; return; }   // a station plays on its own page
  if (id >= I_ABA && id < I_ABA + 4) { raiz(id - I_ABA == 0 ? T_INICIO : id - I_ABA == 1 ? T_EXPLORA : id - I_ABA == 2 ? T_BIBLIO : T_SERV); return; }
  if (id == I_TUDO + 18) { lmp_repetir(tl.id); return; }
  if (id == I_TUDO + 19) { if (melhor.tipo == 'm') { const LmpPagina *p = buscaPag(0); if (p) tocarFaixas(p->fx, p->nFx, 0, i18n("Buscar"), 0, NULL); } else abrirCartao(&melhor, NULL); return; }
  if (id >= I_TUDO && id < I_TUDO + 18) { verTudo(id - I_TUDO); return; }
  if (tl.t == T_TOCA && lmvisual_estilo() == LMV_MAQUINA && (id == N_PLAY || id == N_ANT || id == N_PROX)) lmstudio_ui_som_tecla(id == N_PLAY ? 1 : 0);   // the machine clicks
  switch (id) {
    case I_VOLTAR: voltar(); break;
    case I_BUSCA: raiz(T_BUSCA); if (!busca[0]) digitar(TK_BUSCA, i18n("Buscar no LegacyMusic"), i18n("Música, artista ou álbum"), ""); break;
    case I_CAMPO: digitar(TK_BUSCA, i18n("Buscar no LegacyMusic"), i18n("Música, artista ou álbum"), busca); break;
    case I_LIMPA: abrirBusca(""); break;
    case I_MINI: case Q_ATUAL: abrirTocando(); break;
    case I_AJ: ajustes_pedir_abrir_modulo(4); break;
    case I_TOCAR: case I_ALEA:
      if (tl.t == T_BUSCA) { if (melhor.tipo == 'm') { ativar(I_TUDO + 19); } else if (melhorTem) tocarPagina(melhor.id, 0); }
      else if (tl.t == T_INICIO) {
        if (!herFaixa) tocarPagina(her.id, id == I_ALEA);
        else { const Lista *l = herFaixa == 1 ? &lRec : herFaixa == 2 ? &lPV : &lAlta; tocarFaixas(l->v, l->n, 0, herFaixa == 1 ? i18n("Tocadas recentemente") : herFaixa == 2 ? i18n("Feito para você") : i18n("Músicas em alta"), 0, NULL); }
      } else tocarPagina(tl.id, id == I_ALEA);
      break;
    case I_CORACAO: if (tl.t == T_INICIO) lmcol_salvar_alternar(&her); else { const LmpPagina *p = paginaDe(tl.id); LmpCartao c; if (p) { cartaoDaPagina(p, &c); lmcol_salvar_alternar(&c); } } break;
    case I_RADIO: if (tl.t == T_INICIO) { const Lista *l = herFaixa == 1 ? &lRec : herFaixa == 2 ? &lPV : &lAlta; if (l->n) radio(&l->v[0].it); }
      else { const LmpPagina *p = paginaDe(tl.id); if (p && p->nFx) { radio(&p->fx[0].it); snprintf(deOnde, sizeof deOnde, "%s", p->nome); } } break;
    case I_SEGUIR: { const LmpPagina *p = paginaDe(tl.id); LtItem o; if (p) { seguirItem(p, &o); lmpv_seguir_alternar(&o); } break; }
    case I_ARTISTA: { const LmpPagina *p = paginaDe(tl.id); if (p && p->quemId[0]) { char q[40]; snprintf(q, sizeof q, "%s", p->quemId); ir(T_PAG, q, ""); } break; }
    case I_RENOMEAR: { int i = propriaDe(tl.id); if (i < 0) break; snprintf(listaNome, sizeof listaNome, "%s", lmcol_lista(i)->chave); digitar(TK_NOME, i18n("Renomear"), i18n("Nome da playlist"), lmcol_lista(i)->nome); break; }
    case I_APAGAR: { const LmpPagina *p = paginaDe(tl.id); if (p) { cartaoDaPagina(p, &mc); menuAbrir(OV_CARTAO); confirma = 1; montarMenu(); foco = I_MENU + nMi - 1; } break; }
    case N_ALEA: case Q_ALEA: lmus_aleatorio_alternar(); filaLida = 0; break;
    case N_ANT: lmus_anterior(); break;
    case N_PLAY: case N_BARRA: lmus_alternar_pausa(); break;
    case N_PROX: lmus_proxima(); filaLida = 0; break;
    case N_REP: lmus_repetir_ciclar(); break;
    case N_LETRA: case N_LINHA: ir(T_LETRA, NULL, NULL); break;
    case N_FILA: ir(T_FILA, NULL, NULL); break;
    case N_CORACAO: if (curTem && !lmus_id_local(curIt.id)) lmus_salvar_alternar(&curIt); break;
    case N_MAIS: if (tl.t == T_TOCA) menuTocando(); else menuDe(id); break;
    case N_EQ: eqtela_abrir(); break;
    case N_ESTILO: folhaAbrir(OV_ESTILO); break;
    case N_GIRA: folhaAbrir(OV_GIRAR); break;
    case N_CAMINHO: lmcaminho_abrir(3); break;
    case N_SW_M: lmus_versao_trocar(LMK_MUSICA); break;
    case N_SW_V: lmus_versao_trocar(LMK_CLIPE); break;
    case N_CHEIA: clMexeu = agoraT; clCanta = 0; ir(T_CLIPE, NULL, NULL); break;
    case N_ENC: { LmusEncaixe x; if (lmus_encaixe(&x)) folhaAbrir(OV_ENCAIXE); break; }
    case N_CANTA: clCanta = !clCanta; if (clCanta) clMexeu = agoraT - CL_FICA; break;   // the buttons leave at once and the large words come
    case N_FECHA: voltar(); break;
    case N_ARTISTA: { LmpFaixa f; faixaDe(&curIt, &f); irArtistaDe(&f, 1); break; }
    case N_ETQ: lmus_melhorar(); break;
    case L_TRAD: ajustes_lm_definir_traduzir(!ajustes_lm_traduzir()); break;
    case L_ROM: ajustes_lm_definir_romanizar(!ajustes_lm_romanizar()); break;
    case L_MENOS: case L_MAIS: lmus_letra_ajustar(lmus_letra_ajuste() + (id == L_MAIS ? 100 : -100)); break;
    case L_FECHA: voltar(); break;
    case Q_SALVA: salvarFila(); break;
    case Q_FAM: ajustes_lm_definir_autoplay_estilo(0); break;
    case Q_DESC: ajustes_lm_definir_autoplay_estilo(1); break;
    case Q_AUTO: ajustes_lm_definir_radio_fim(!ajustes_lm_radio_fim()); break;
    case B_MENU: menuAbrir(OV_BIB); break;
    case B_HI: bHi = !bHi; tl.rol = rolAlvo = 0.0f; break;
    case B_SUBIR: pastaSubir(); break;
    case B_ORDEM: ordemAZ = !ordemAZ; break;
    case B_NOVA: free(guarda); guarda = NULL; nGuarda = 0; digitar(TK_NOVA, i18n("Nova playlist"), i18n("Nome da playlist"), ""); break;
    case B_PERM: lmstudio_lib_pedir_permissao_audio(); break;
    case B_USB: lmstudio_lib_escolher_pasta_usb(); break;
    case B_VARRE: if (tl.t == T_SERV || (tl.t == T_BIBLIO && bFonte == FT_SERV)) lmstudio_lib_atualizar_servidor(1); else lmstudio_lib_escanear_local(1); break;
    case B_SERV: lmstudio_ui_sobre_abrir(LMS_S_SERVIDOR); break;
    case B_SAIR: lmstudio_lib_servidor_desconectar(); break;
    case B_CONTA: lmstudio_ui_sobre_abrir(LMS_S_CONTA); break;
    default: break;
  }
}
static void teclou(void) {
  int q = teclaPara;
  char s[100];
  if (!q || teclado_aberto()) return;
  teclaPara = TK_NADA;
  if (teclado_resultado() != TECLADO_PRONTO) return;
  teclado_texto_aparado(s, sizeof s);
  teclado_esquecer();
  if (!s[0]) return;
  if (q == TK_BUSCA) abrirBusca(s);
  else if (q == TK_NOME) lmcol_renomear(lmcol_achar(listaNome), s);
  else {
    int i = lmcol_criar(s);
    if (i < 0) ilha_avisar("lmlista", ILHA_ERRO, "aj_list-music", i18n("Você já tem 20 playlists. Apague uma para criar outra."), 4000u, 0);
    else if (nGuarda) { porNaLista(i); menuFechar(); }
    else { char id[32]; snprintf(id, sizeof id, "C:%.20s", lmcol_lista(i)->chave); ir(T_PAG, id, s); }
  }
}

// --- the finger ---------------------------------------------------------------------------------------------
static float faixaX0, faixaX1; static int arrastaFil;
static int rolar(const PonteiroRolagem *e) {
  float d = e->delta / laEsc();
  if (e->fase == PONT_ROL_INICIO) {
    arrastaFil = -1; faixaX0 = 0.0f;
    if (ov == OV_ESTILO) return !e->eixoY;
    if (ov == OV_PAIS) return e->eixoY && mMax > 0.0f;
    if (ehFolha()) return 0;
    if (ov) return e->eixoY && mMax > 0.0f;
    if (!e->eixoY) {   // which row is under the finger
      float y = e->y / laEsc();
      int id = -1;
      for (int i = 0; i < nIt && id < 0; i++) if (y >= it[i].r.y - X(8) && y <= it[i].r.y + it[i].r.h + X(8)) {
        if (tl.t != T_CHARTS && it[i].id >= I_LINHA && it[i].id < I_GRADE && (fon[it[i].id / I_LINHA - 1].c || (fon[it[i].id / I_LINHA - 1].f && it[i].r.h > X(90)))) id = it[i].id / I_LINHA - 1;
        else if (it[i].id >= I_FILTRO && it[i].id < I_FILTRO + 9 && retr()) id = FILEIRAS - 1;
      }
      arrastaFil = id;
      return id >= 0;
    }
    return tl.t == T_LETRA || (tl.t == T_TOCA ? retr() : rolMax > LH);
  }
  if (ov == OV_ESTILO) {   // the previews follow the finger, and the nearest one stays
    if (e->fase == PONT_ROL_MOVER) { esArr += d; return 1; }
    if (e->fase == PONT_ROL_SOLTAR) { int k = fabsf(esArr) > X(44) ? esArr < 0.0f ? 1 : -1 : 0; esX -= esArr / fmaxf(1.0f, esPw); esArr = 0.0f; if (k) folhaMudou(esE + k); }
    return 0;
  }
  if (e->fase != PONT_ROL_MOVER && e->fase != PONT_ROL_INERCIA) {
    if (tl.t == T_TOCA && e->fase == PONT_ROL_SOLTAR && !ov) { if (faixaX1 > X(90)) voltar(); faixaX1 = 0.0f; }
    return 0;
  }
  if (ov) { mAlvo = anim_clamp(mAlvo - d, 0.0f, mMax); return mAlvo > 0.0f && mAlvo < mMax; }
  if (arrastaFil >= 0) { tl.h[arrastaFil] = fmaxf(0.0f, tl.h[arrastaFil] - d); return tl.h[arrastaFil] > 0.0f; }   // the row itself keeps the far end
  if (tl.t == T_TOCA) { faixaX1 += e->fase == PONT_ROL_MOVER ? d : 0.0f; return 1; }
  if (tl.t == T_LETRA) {
    const LmLetra *l = letraAgora();
    if (!l || !l->n) return 0;
    if (!manualAte || agoraT >= manualAte) { if (ancora < 0) ancora = 0; }
    manualAte = agoraT + 5000u;
    ancDesl += d;
    { int at = l->sincronizada ? lmletra_linha_em(l->linhas, l->n, posLetra()) : -1;
      float w = retr() ? LW - X(40) : LW - (mE() + fminf(X(414), LW * 0.34f)) - X(72), g = X(retr() ? 16 : 24), h;
      while (ancora + 1 < l->n && ancDesl < -(h = estrofe(l, ancora, at, 0, 0, w, 0) + g) * 0.5f) { ancDesl += h; ancora++; }
      while (ancora > 0 && ancDesl > (h = estrofe(l, ancora - 1, at, 0, 0, w, 0) + g) * 0.5f) { ancDesl -= h; ancora--; } }
    return 1;
  }
  { float m = fmaxf(0.0f, rolMax - LH); tl.rol = rolAlvo = anim_clamp(tl.rol - d, 0.0f, m); return tl.rol > 0.0f && tl.rol < m; }
}

// --- keys -------------------------------------------------------------------------------------------------------
static int focoVivo(void) { for (int i = 0; i < nIt; i++) if (it[i].id == foco) return 1; return 0; }
static void naLinha(int dx) {   // LEFT/RIGHT inside a row that walks sideways: the next card, always
  int r = foco / I_LINHA - 1, i = foco % I_LINHA + dx;
  if (i >= 0 && i < fon[r].n) { foco = ID(r, i); focarFoco = 1; }
}
static int emFileira(void) {   // the focus is on a card of a sideways row
  if (foco < I_LINHA || foco >= I_GRADE || tl.t == T_CHARTS) return 0;
  for (int i = 0; i < nIt; i++) if (it[i].id == foco) return it[i].r.h > X(90);
  return 0;
}
void lmnovo_ui_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok;
  if (eqtela_aberta()) { eqtela_evento(e); return; }
  if (lmcaminho_aberto()) { lmcaminho_evento(e); return; }
  if (lmaddontela_aberta()) { if (teclado_aberto()) teclado_evento(e); else lmaddontela_evento(e); return; }
  if (lmstudio_ui_sobre()) { lmstudio_ui_evento(e); return; }
  if (teclado_aberto()) { teclado_evento(e); return; }
  if (!e) return;
  if (e->type == SDL_MOUSEWHEEL) {
    float d = -(float)e->wheel.y * X(90);
    if (ov) mAlvo = anim_clamp(mAlvo + d, 0.0f, mMax);
    else rolAlvo = anim_clamp(rolAlvo + d, 0.0f, fmaxf(0.0f, rolMax - LH));
    return;
  }
  k = e->key.keysym.sym; ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  if (ok && e->type == SDL_KEYUP) { int era = okEm != 0; okEm = 0; if (era && !okLongo && itFase == fase) ativar(foco); okLongo = 0; return; }
  if (e->type != SDL_KEYDOWN) return;
  if (k == SDLK_PAUSE || k == SDLK_AUDIOPLAY) { lmus_alternar_pausa(); return; }
  if (k == SDLK_AUDIOSTOP) { esquecerPend(); lmus_parar(); return; }
  if (tl.t == T_CLIPE && !ov && !nv_tecla_voltar(e)) {   // the buttons went away: the first key only brings them back
    int via = clControles();
    clMexeu = SDL_GetTicks();
    if (!via) { okEm = 0; return; }
  }
  if (nv_tecla_voltar(e)) {
    if (e->key.repeat) return;
    okEm = 0;
    if (ov == OV_LER) lerResposta(0);
    else if (ehFolha()) folhaFechar();
    else if (ov) menuFechar();
    else if (tl.t == T_LETRA && manualAte && agoraT < manualAte && !cel()) manualAte = 0;
    else voltar();
    return;
  }
  if (ok) {
    if (e->key.repeat || itFase != fase) return;
    { const LmLetra *l = tl.t == T_LETRA ? letraAgora() : NULL;
      if (l && l->sincronizada && manualAte && agoraT < manualAte && !cel() && !ov) { ptLinha(ancora, fase); return; } }
    if (ponteiro_ok_longo()) { okLongo = 1; menuDe(foco); return; }
    okEm = SDL_GetTicks(); if (!okEm) okEm = 1;
    okLongo = 0;
    return;
  }
  okEm = 0;
  if (k == SDLK_MENU || k == SDLK_APPLICATION || k == SDLK_F10) { if (e->key.repeat) return; if (!ov && !menuDe(foco) && curTem) menuTocando(); return; }
  if (itFase != fase) return;
  if (ehFolha()) { if (k == SDLK_UP || k == SDLK_DOWN || k == SDLK_LEFT || k == SDLK_RIGHT) folhaTecla(k); return; }
  if (pega >= 0) pega = posNaFila(pegaId, pega);
  if (pega >= 0) {
    int d = (k == SDLK_DOWN) - (k == SDLK_UP);
    if (d && lmus_fila_mover(pega, d)) { pega += d; foco = ID(0, pega); filaLida = 0; focarFoco = 1; }
    return;
  }
  if (!ov && !focoVivo()) { if (nIt) { foco = it[0].id; focarFoco = 1; } return; }
  if (!ov && tl.t == T_LETRA && (k == SDLK_UP || k == SDLK_DOWN)) {
    const LmLetra *l = letraAgora();
    int a = ancora + (k == SDLK_DOWN) - (k == SDLK_UP);
    if (l && a >= 0 && a < l->n) {
      manualAte = agoraT + 5000u;
      { int at = l->sincronizada ? lmletra_linha_em(l->linhas, l->n, posLetra()) : -1; float w = LW - (mE() + fminf(X(414), LW * 0.34f)) - X(72), h = estrofe(l, a > ancora ? ancora : a, at, 0, 0, retr() ? LW - X(40) : w, 0) + X(retr() ? 16 : 24); ancDesl += a > ancora ? h : -h; }
      ancora = a;
    }
    return;
  }
  if (!ov && tl.t == T_LETRA && (k == SDLK_LEFT || k == SDLK_RIGHT)) manualAte = 0;   // to the buttons: OK is theirs again
  if (!ov && foco == N_BARRA && (k == SDLK_LEFT || k == SDLK_RIGHT)) { double p = lmus_pos() + (k == SDLK_RIGHT ? 10.0 : -10.0); lmus_buscar(p < 0.0 ? 0.0 : p); return; }
  if (!ov && (k == SDLK_LEFT || k == SDLK_RIGHT) && emFileira()) {
    if (k == SDLK_RIGHT) { naLinha(1); return; }
    if (foco % I_LINHA) { naLinha(-1); return; }
  }
  { int f0 = foco;
    if (chTecla((k == SDLK_DOWN) - (k == SDLK_UP))) return;
    if (k == SDLK_UP) navegar(0, -1);
    else if (k == SDLK_DOWN) navegar(0, 1);
    else if (k == SDLK_LEFT) navegar(-1, 0);
    else if (k == SDLK_RIGHT) navegar(1, 0);
    else return;
    if (foco != f0) { focarFoco = 1; if (confirma) { confirma = 0; } }
    else if (!ov && k == SDLK_LEFT && tl.t != T_CLIPE) sair_ = 1; }   // the edge: the app's own menu
}

// --- the frame ---------------------------------------------------------------------------------------------------
void lmnovo_ui_retomar(void) { if (ov == OV_LER) lerResposta(0); else if (ehFolha()) folhaFechar(); sair_ = 0; okEm = 0; pend.id[0] = 0; procura.que = 0; }
void lmnovo_ui_abrir(void) {
  if (ov == OV_LER) lerResposta(0);
  sair_ = 0;
  lmstudio_lib_iniciar();
  if (legacytube_disponivel()) { legacytube_kiosk_musica(); lmpv_pedir(); ytconta_garantir(0); }
  if (lmstudio_lib_permissao_audio()) lmstudio_lib_escanear_local(0);
  lmstudio_lib_atualizar_servidor(0);
  nEsp = 0; bFonte = bHi = bEscolhi = 0; bPasta[0] = 0; busca[0] = 0; deOnde[0] = 0; melhorTem = 0; melhorDe[0] = 0; lmaddon_buscar("");
  nPilha = 0; memset(&tl, 0, sizeof tl); pend.id[0] = 0; procura.que = 0; chEsp.que = 0; teclaPara = TK_NADA;
  free(guarda); guarda = NULL; nGuarda = 0; sobreV = 0;
  foco = I_TOCAR; rolAlvo = 0.0f; lRec.n = lPV.n = 0; bibSig = 0; gerLib = ~0u;
  miniLivre(); giroAte = 0;
  entrar();
}
void lmnovo_ui_ir(const char *id, const char *nome) { if (id && id[0]) ir(T_PAG, id, nome ? nome : ""); }
int lmnovo_ui_quer_sair(void) { int r = sair_; sair_ = 0; return r; }
int lmnovo_ui_pediu_relogio(void) { return 0; }
int lmnovo_ui_pediu_radio(void) { int v = pedeRadio; pedeRadio = 0; return v; }
int lmnovo_ui_tela_cheia(void) { return tl.t != T_CLIPE ? 0 : clControles() ? 1 : 2; }

// What moves by itself in the player. Once per picture: the page and the screensaver both ask for it.
static void passoCena(float dt, Uint32 agora) {
  static Uint32 em; static int tem;
  float a = lmus_estado() == LM_TOCANDO ? 1.0f : 0.0f;
  if (tem && em == agora) return;
  em = agora; tem = 1;
  corPasso(dt); vuPasso(dt); cvPasso(dt);
  ambF = animRed() ? 1.0f : fminf(1.0f, ambF + dt * 2.5f);   // the light of the next cover comes in
  if (discoPara()) { bracoT = a; return; }
  bracoT += (a - bracoT) * fminf(1.0f, dt * 5.0f);
  if (a > 0.5f) { vinAng += dt * lmvisual_vel(1.7f); if (vinAng > 62.831853f) vinAng -= 62.831853f; }
}
void lmnovo_ui_atualizar(float dt, Uint32 agora) {
  static int perm = -1, addonsAntes;
  static char visto[300];
  agoraT = agora;
  if (eqtela_aberta()) return;
  if (lmaddontela_aberta()) {
    if (teclado_aberto()) teclado_atualizar(dt, agora);
    lmaddontela_atualizar(); addonsAntes = 1;
    return;
  }
  if (addonsAntes) { addonsAntes = 0; fase++; }
  if (teclado_aberto() && teclaPara) { teclado_atualizar(dt, agora); }
  teclou();
  lmp_passo(); lmcol_passo(); lmus_salvar_passo();
  curTem = lmus_atual(&curIt);
  if (lmilha_pediu_tocando() && (curTem || lmus_tem())) { if (ehFolha()) folhaFechar(); if (curTem && radio_eh(curIt.id)) pedeRadio = 2; else ir(T_TOCA, NULL, NULL); }   // it came from the song beside the clock
  if (ov == OV_LER && giroAte && (Sint32)(agora - giroAte) >= 0) lerResposta(0);   // nobody could read it
  if (ehFolha() && ov != OV_LER && ov != OV_PAIS && !curTem) folhaFechar();
  listasPasso();
  procurarPasso(); chEspPasso(); hitPasso();
  if (pend.id[0] == 'Y') {   // one list of the account at a time: another one was opened, or it is still coming
    int e = ytconta_lista_estado(pend.id + 2);
    if (e == YTC_NADA) pend.id[0] = 0;
  }
  if (pend.id[0] && (pend.id[0] != 'Y' || ytconta_lista_estado(pend.id + 2) != YTC_CARREGANDO)) {   // it was asked to play before its songs were here
    const LmpPagina *p = paginaDe(pend.id);
    if (p) { char id[300]; snprintf(id, sizeof id, "%s", pend.id); pend.id[0] = 0; if (p->nFx) { if (pend.alea == 2) filaPor(p->fx, p->nFx); else tocarFaixas(p->fx, p->nFx, 0, p->nome, pend.alea, NULL); } }
    else if (estadoDe(pend.id) == LT_ERRO) { pend.id[0] = 0; ilha_avisar("lmnovo", ILHA_ERRO, "aj_music", i18n("Não deu para carregar. Tente de novo."), 3200u, 0); }
  }
  for (int i = 0; i < nEsp; ) {
    LtItem o;
    int r = lmus_salvavel(&esp[i].f.it, &o), l;
    if (!r) { i++; continue; }
    l = lmcol_achar(esp[i].lista);
    if (r > 0 && l >= 0) { esp[i].f.it = o; if (lmcol_por(l, &esp[i].f, 1) > 0) avisoLista(lmcol_lista(l)->nome); else ilha_avisar("lmlista", ILHA_INFO, "aj_list-music", lmcol_lista(l)->n >= LMCOL_FX ? i18n("Esta playlist está cheia.") : i18n("Já está nesta playlist."), 2800u, 0); }
    else if (r < 0) ilha_avisar("lmlista", ILHA_ERRO, "aj_music", i18n("Esta música só existe no seu addon e não entra em playlists."), 4000u, 0);
    memmove(&esp[i], &esp[i + 1], sizeof *esp * (size_t)(--nEsp - i));
  }
  if (pega >= 0 && tl.t == T_FILA) { int i = posNaFila(pegaId, pega); if (i != pega) { pega = i; if (i >= 0) { foco = ID(0, i); focarFoco = 1; } } }
  if (tl.t == T_PAG && strcmp(visto, tl.id) && tl.id[0] != 'M' && tl.id[0] != 'F') { const LmpPagina *p = paginaDe(tl.id); if (p) { LmpCartao c; snprintf(visto, sizeof visto, "%s", tl.id); cartaoDaPagina(p, &c); lmcol_abriu(&c); } }
  if (tl.t != T_PAG) visto[0] = 0;
  if (tl.t == T_BIBLIO && bFonte != FT_SERV && bFonte != FT_YT) {
    int p = lmstudio_lib_permissao_audio(), r = lmstudio_lib_consumir_rescan();
    if (r || (perm == 0 && p == 1)) lmstudio_lib_escanear_local(1);
    perm = p;
  }
  if (tl.t == T_CLIPE && (!curTem || (lmus_versao() != LMK_CLIPE && (lmus_estado() != LM_RESOLVENDO || lmus_pos() > 0.5)))) { if (ehFolha()) folhaFechar(); else if (ov) menuFechar(); voltar(); }   // the song again: its own page
  if (curTem && (tl.t == T_TOCA || tl.t == T_LETRA || tl.t == T_CLIPE)) {
    lmus_letra_pedir();
    if (ajustes_lm_traduzir() || lmvisual_segunda() == LMV_2A_SENTIDO) lmletra_traduzir_pedir(lmus_letra_id(), tlIdioma());
  }
  if (lmcaminho_aberto()) { corPasso(dt); lmcaminho_cores(pal.alto, pal.baixo, pal.ac); lmcaminho_atualizar(dt, agora); sobreV = 1; return; }
  if (sobreV && !lmstudio_ui_sobre()) { sobreV = 0; fase++; (void)lmstudio_ui_sobre_quis_fila(); }
  if (lmstudio_ui_sobre()) { sobreV = 1; lmstudio_ui_atualizar(dt, agora); return; }
  if (okEm && agora - okEm >= 550u) { okEm = 0; okLongo = 1; if (itFase == fase) { if (tl.t == T_FILA && foco >= I_LINHA) menuDe(foco); else menuDe(foco); } }
  if (tl.t != T_TOCA) guiaEm = 0; else if (!guiaEm) guiaEm = agora ? agora : 1u;
  passoCena(dt, agora);
  { ancDesl += (0.0f - ancDesl) * (animRed() ? 1.0f : manualAte && agora < manualAte && cel() ? 0.0f : fminf(1.0f, dt * 8.0f)); }
  if (!cel() || rolAlvo != tl.rol) tl.rol += (rolAlvo - tl.rol) * (animRed() ? 1.0f : fminf(1.0f, dt * 13.0f));
  if (fabsf(rolAlvo - tl.rol) < 0.6f) tl.rol = rolAlvo;
}
// The page follows the focus, down the page and along the row.
static void seguirFoco(void) {
  static float hAlvo[FILEIRAS]; static int hf;
  int r = foco >= I_LINHA && foco < I_GRADE ? foco / I_LINHA - 1 : -1;
  if (hf != fase) { hf = fase; memcpy(hAlvo, tl.h, sizeof hAlvo); }
  if (cel()) return;
  if (focarFoco) {
    int achou = 0;
    for (int i = 0; i < nIt; i++) if (it[i].id == foco) {
      GfxRect q = it[i].r;
      float topo = tl.t == T_FILA ? X(112) : tl.t == T_PAG && paginaDe(tl.id) && paginaDe(tl.id)->tipo != 'a' ? X(64) : X(118), pe_ = X(44), y = q.y + tl.rol;
      achou = 1;
      if (!it[i].off) {
        if (foco < I_LINHA && y + q.h < LH - pe_) { if (y < LH * 0.55f) rolAlvo = 0.0f; else if (q.y < topo) rolAlvo = y - topo; }
        else if (y - rolAlvo < topo) rolAlvo = y - topo;
        else if (y + q.h - rolAlvo > LH - pe_) rolAlvo = y + q.h - LH + pe_;
      }
      if (r >= 0 && q.h > X(90)) {   // the card of a row
        float ex = mE(), dx = LW - mD(), px = q.x + tl.h[r];
        if (px - hAlvo[r] < ex) hAlvo[r] = px - ex;
        else if (px + q.w - hAlvo[r] > dx) hAlvo[r] = px + q.w - dx;
      }
      { float a = chRolar(foco); if (a >= 0.0f) rolAlvo = a; }
      break;
    }
    if (achou || !nIt) focarFoco = 0;
    rolAlvo = anim_clamp(rolAlvo, 0.0f, fmaxf(0.0f, rolMax - LH));
  }
  for (int i = 0; i < FILEIRAS - 1; i++) if (fabsf(hAlvo[i] - tl.h[i]) > 0.5f) tl.h[i] = animRed() ? hAlvo[i] : tl.h[i] + (hAlvo[i] - tl.h[i]) * 0.24f; else tl.h[i] = hAlvo[i];
}
static void paginaDesenhar(void);
static void medir(void) {   // the size of everything, for this screen
  U = cel() ? 3.0f / 1.75f : 1.5f;
  gfx_escala_sair(laEsc());
  if (cel()) { float w = LW / U, h = LH / U; if (h < 460.0f && w > h) U *= fmaxf(0.74f, h / 520.0f); else if (w > 900.0f) U *= 1.06f; else if (h > w && h < w * 1.65f && w < 474.0f) U *= fmaxf(0.76f, w / 474.0f); }   // the last: a tablet held upright
}
// A TV that hangs on its side: the player, the lyrics and the queue are drawn upright, and turned.
static GfxMini miGiro;
static int girado(void) { return !cel() && lmvisual()->tv >= LMV_GIRO_DIR && (tl.t == T_TOCA || tl.t == T_LETRA || tl.t == T_FILA); }
// The GL context was lost: every name we keep belongs to nobody, or to somebody else.
static void ctxVer(void) {
  static unsigned g; static int tem;
  unsigned a = gfx_ctx_geracao();
  if (tem && a != g) {
    ambT[0] = ambT[1] = 0; ambF = 1.0f; ambSig = 0; palDe[0] = 0;
    memset(&miGiro, 0, sizeof miGiro); memset(&miA, 0, sizeof miA); memset(miL, 0, sizeof miL); memset(miG, 0, sizeof miG);
    memset(miEm, 0, sizeof miEm); miAEm = 0; miGFeito = 0; miPodre = 1;
  }
  g = a; tem = 1;
}
void lmnovo_ui_soltar(void) { ctxVer(); gfx_mini_liberar(&miGiro); if (!ehFolha()) miniLivre(); }   // the person left LegacyMusic
void lmnovo_ui_desenhar(Uint32 agora) {
  float ant = gfx_escala();
  agoraT = agora;
  ctxVer();
  if (lmaddontela_aberta()) { lmaddontela_desenhar(agora); if (teclado_aberto()) teclado_desenhar(agora); return; }
  if (lmcaminho_aberto()) {
    char b[640];
    if (curTem) corPedir(capaDe(&curIt, b, sizeof b));
    lmcaminho_desenhar(agora);
    return;
  }
  if (esmaecer_descanso() && esmaecer_estilo_atual() == ESM_ESTILO_MUSICA) return;   // the music screensaver covers it all
  medir();
  if (girado() && gfx_mini_alvo(&miGiro, (int)(NV_LAYOUT_REAL_H * gfx_px_por_unidade()), (int)(NV_LAYOUT_REAL_W * gfx_px_por_unidade()))) {
    float w = NV_LAYOUT_REAL_H, h = NV_LAYOUT_REAL_W;
    tela_.on = tela_.pe = 1; tela_.w = w; tela_.h = h; U = w / 430.0f; semAlvo = 1;
    cores();
    if (ehFolha()) folhaPrevias(LW * 0.70f, LW * 0.48f);
    gfx_mini_comecar(&miGiro, 0, 0, (float)miGiro.w / w);
    paginaDesenhar();
    gfx_mini_terminar();
    tela_.on = 0; semAlvo = 0;
    gfx_girar((lmvisual()->tv == LMV_GIRO_DIR ? 1.0f : -1.0f) * 1.5707963f, h * 0.5f, w * 0.5f);
    gfx_mini_desenhar(&miGiro, (GfxRect){ (h - w) * 0.5f, (w - h) * 0.5f, w, h }, 0.0f, 1.0f);
    gfx_sem_girar();
  } else {
    if (miGiro.tex && !girado()) gfx_mini_liberar(&miGiro);
    cores();
    if (ehFolha()) folhaPrevias(retr() ? LW * 0.70f : LW * 0.56f, retr() ? LW * 0.48f : LW * 0.40f);
    paginaDesenhar();
  }
  if (teclado_aberto() && teclaPara) { gfx_escala_sair(ant); teclado_desenhar(agora); return; }
  gfx_escala_sair(ant);
  if (lmstudio_ui_sobre()) lmstudio_ui_sobre_desenhar(agora);
  if (eqtela_aberta()) eqtela_desenhar(agora);
}
static void paginaDesenhar(void) {
  float fim = LH;
  nIt = 0; itFase = fase; cy0 = 0; cy1 = LH; naGrade = 0; grade = NULL;
  for (int i = 0; i <= FILEIRAS; i++) { fon[i].c = NULL; fon[i].f = NULL; fon[i].n = 0; fon[i].propria = -1; }
  ponteiro_camada();
  ponteiro_alvo(0, 0, LW, LH, NULL, NULL, 0, 0);
  ponteiro_rolagem(rolar);
  if (retr() && tl.t != T_TOCA && tl.t != T_LETRA && tl.t != T_FILA && tl.t != T_CLIPE) cy1 = LH - peH() + X(10);
  if (ov == OV_ESTILO || (ov == OV_PRIMEIRO && !retr())) { char b[640]; if (lmus_versao() == LMK_CLIPE && tl.t != T_FILA) lmus_clipe_ver(); if (curTem) corDaTela(capaDe(&curIt, b, sizeof b)); }   // the chooser covers the page: nothing under it is drawn
  else switch (tl.t) {
    case T_EXPLORA: fim = telaExplora(); break;
    case T_BIBLIO: fim = telaBiblio(); break;
    case T_SERV: fim = telaServ(); break;
    case T_BUSCA: fim = telaBusca(); break;
    case T_TOCA: fim = telaToca(); break;
    case T_LETRA: fim = telaLetra(); break;
    case T_FILA: fim = telaFila(); break;
    case T_CLIPE: fim = telaClipe(); break;
    case T_PAG: fim = telaPag(); break;
    case T_GRADE: fim = telaGrade(); break;
    case T_CHARTS: fim = telaCharts(); break;
    default: fim = telaInicio(); break;
  }
  if (tl.t == T_TOCA || tl.t == T_LETRA || tl.t == T_CLIPE) rolMax = LH;
  else rolMax = fim + (tl.t == T_FILA ? X(20) : peH());
  if (rolMax < LH) rolMax = LH;
  if (rolAlvo > rolMax - LH) rolAlvo = rolMax - LH;
  if (tl.rol > rolMax - LH && cel()) tl.rol = rolAlvo;
  if (retr() && tl.t != T_TOCA && tl.t != T_LETRA && tl.t != T_FILA && tl.t != T_CLIPE) doca();
  if (!ov) {
    if (!cel() && nIt && !focoVivo()) {   // what had the focus went away
      int m = -1;
      if (foco >= I_LINHA && foco < I_GRADE) for (int i = 0; i < nIt; i++) if (it[i].id / I_LINHA == foco / I_LINHA && it[i].id < foco) m = it[i].id;
      if (m < 0 && foco == I_TOCAR && (tl.t == T_CHARTS || (tl.t == T_PAG && !paginaDe(tl.id)))) m = foco;   // the page is on its way
      if (m < 0 && foco == ID(0, 0)) m = tl.t == T_FILA && it[0].id != foco ? Q_ALEA : foco;
      if (m < 0 && foco >= I_GRADE && naGrade) m = I_GRADE + naGrade - 1;   // the last card was taken away
      if (m >= 0) foco = m;
      else if (!pend.id[0] && tl.t != T_INICIO) foco = it[0].id;
      else if (tl.t == T_INICIO && her.id[0]) foco = I_TOCAR;
    }
    seguirFoco();
  }
  if (ehFolha()) folhaDesenhar(); else if (ov) desenharMenu();
}
