// AS OUTRAS TELAS DAS FONTES (incluido por lmaddontela.c): adicionar uma fonte,
// quem tem esta musica, o servidor da pessoa, o pendrive, varios addons de uma vez
// e a velocidade do disco.
//
// SEGREDO: a senha do servidor e os links ficam so em `srvC` e `varL`, limpos ao
// sair; a tela mostra pontos no lugar da senha e nunca um link que chegou em lote.

// Cartoes lado a lado (TV, telefone deitado) ou um embaixo do outro.
static float yTopo;                                   // o fim do cabecalho neste quadro
static void rolaComeco(void) { if (cel()) { gfx_recorte(0, yTopo + 6.0f * U, LW, LH); cy0 = yTopo + 6.0f * U; } }
static void rolaFimDe(float y, float baixo) {         // y: o fim do que foi desenhado (ja rolado)
  if (!cel()) return;
  gfx_sem_recorte();
  rolMax = fmaxf(0.0f, y + rol + baixo - LH);
}

// --- adicionar uma fonte ------------------------------------------------------------------
static float avisosAddon(float x, float y, float w) {
  float y0 = y;
  y += cuidado("aj_puzzle", i18n("O Legacy+ não traz nenhum addon de música e não recomenda nenhum."), x, y, w) + 9.0f * U;
  y += cuidado("aj_eye", i18n("Cada addon vê as músicas que você busca e toca, e o seu endereço IP."), x, y, w) + 9.0f * U;
  y += cuidado("aj_user", i18n("Outras pessoas mantêm esses addons. Só adicione os de confiança: o que você adiciona é responsabilidade sua."), x, y, w);
  return y - y0;
}
static void quadradoAddon(float cx, float cy, float d) {
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d }, s = { r.x + d * 0.045f, r.y + d * 0.06f, d, d };
  if (medindo) return;
  gfx_cor(s, 0.27f, ac[0] * 0.42f, ac[1] * 0.42f, ac[2] * 0.42f, 1.0f);
  deg2(r, d * 0.27f, 0, H4(ac[0] * 0.92f + 0.08f, ac[1] * 0.92f + 0.08f, ac[2] * 0.92f + 0.08f, 1), H4(ac[0] * 0.66f, ac[1] * 0.66f, ac[2] * 0.66f, 1));
  gfx_vidro_aro(r, 0.27f, 2.0f, 1, 1, 1, 0.45f);
  IC("aj_puzzle", cx - d * 0.29f, cy - d * 0.29f, d * 0.58f, cTinta, 1.0f);
}
static void telaNova(void) {
  static const int ID[3] = { N_ADDON, N_SRV, N_USB };
  const char *t[3] = { i18n("Addon de música"), i18n("Meu servidor"), i18n("Pendrive ou pasta") };
  const char *s[3] = { i18n("Com um link de quem o mantém. Um, ou vários de uma vez."), i18n("A sua música em casa: Navidrome ou outro servidor Subsonic."), i18n("Músicas de um pendrive nesta caixa, ou deste aparelho.") };
  int lado = !cel() || largo();
  float x = x0(), w = larg(), g = (cel() ? 14.0f : 24.0f) * U, y = cel() ? yTopo + 16.0f * U - rol : 130.0f * U, cw = lado ? (w - 2.0f * g) / 3.0f : w, h = (!cel() ? 338.0f : lado ? 236.0f : 112.0f) * U;
  TxtEstilo e1 = E(cel() ? 18.0f : 22.0f, 1), e2 = E(cel() ? 14.0f : 15.5f, 0);
  rolaComeco();
  if (cel()) y += P(E(15, 0), i18n("Tudo o que você adiciona entra em uma lista só, e você escolhe a ordem."), x, y, w, C2, 1.0f, 3) + 16.0f * U;
  for (int i = 0; i < 3; i++) {
    GfxRect r = { x + (lado ? (float)i * (cw + g) : 0.0f), y + (lado ? 0.0f : (float)i * (h + 11.0f * U)), cw, h };
    float d = (!cel() ? 150.0f : lado ? 92.0f : 74.0f) * U, cx = lado ? r.x + r.w * 0.5f : r.x + 56.0f * U, cy = lado ? r.y + (cel() ? 66.0f : 112.0f) * U : r.y + h * 0.5f, tx = lado ? r.x + (cel() ? 18.0f : 26.0f) * U : r.x + 112.0f * U, tw = r.x + r.w - tx - (cel() ? 14.0f : 24.0f) * U, ty;
    vidro(r, cel() ? 24 : 30);
    if (i) figura(i, NULL, (GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 1.0f); else quadradoAddon(cx, cy, d * 0.80f);
    if (lado) ty = r.y + (cel() ? 124.0f : 212.0f) * U;
    else { int m0 = medindo; float ht; medindo = 1; ht = altE(e1) + 3.0f * U + P(e2, s[i], 0, 0, tw, C2, 0, 3); medindo = m0; ty = r.y + (h - ht) * 0.5f; }
    { TxtEstilo en = e1; for (float q = cel() ? 17.0f : 21.0f; q > 13.0f && largE(en, t[i]) > tw; q -= 1.0f) en = E(q, 1); T(en, t[i], tx, ty, tw, C1, 1.0f); }
    P(e2, s[i], tx, ty + altE(e1) + 4.0f * U, tw, C2, 1.0f, 4);
    if (emFoco(ID[i])) anel(r, 30);
    item(ID[i], r, 0, 0);
  }
  y += lado ? h : 3.0f * h + 22.0f * U;
  y += (cel() ? 20.0f : 26.0f) * U;
  y += avisosAddon(x + 4.0f * U, y, w - 8.0f * U);
  rolaFimDe(y, 30.0f * U);
  if (!cel()) { const char *k[] = { "OK", i18n("Escolher"), i18n("Voltar"), i18n("Fontes"), NULL }; dicas(k); }
}

// --- quem tem esta musica? -----------------------------------------------------------------
static char quemId[24];
static long quemDur;
static float quemRol;                                  // TV: a lista de quem respondeu
static void quemPedir(const LtItem *t) { snprintf(quemId, sizeof quemId, "%s", t->id); quemDur = t->duracao; lmaddon_fontes_pedir(t); }
typedef struct { char chave[16], nome[80], sub[120], dir[80]; int tipo, estado, toca, marcada; } Quem;   // estado: LMF_*
static int quemLista(const LtItem *t, Quem *q) {
  LmaFonte f[LMA_TODAS];
  int n = lmaddon_fontes(f, LMA_TODAS), k = 0, primeira = 1, yt;
  char es[16], codec[16] = "", det[96] = "", b[24];
  int bits = 0, hz = 0, kbps = 0;
  const char *agora = lmus_fonte();
  lmaddon_escolha(t->id, es, sizeof es);
  if (lmus_audio_detalhe(codec, sizeof codec, &bits, &hz, &kbps, NULL, 0)) lms_badge_qualidade(codec, bits, hz, kbps, 0, 1, det, sizeof det);
  yt = lmaddon_eh(t->id) ? lmaddon_yt(t, b, sizeof b) : 1;
  for (int i = 0; i <= n; i++) {
    Quem *o = &q[k++];
    memset(o, 0, sizeof *o);
    if (i < n) {
      snprintf(o->chave, sizeof o->chave, "%s", f[i].chave); snprintf(o->nome, sizeof o->nome, "%s", f[i].nome); snprintf(o->dir, sizeof o->dir, "%s", f[i].selo);
      o->estado = f[i].estado; o->tipo = !strcmp(f[i].chave, LMA_SRV) ? LMT_SERVIDOR : !strcmp(f[i].chave, LMA_USB) ? LMT_USB : LMT_ADDON;
    } else { snprintf(o->chave, sizeof o->chave, "%s", LMA_YT); snprintf(o->nome, sizeof o->nome, "YouTube Music"); o->tipo = F_YT_; o->estado = yt > 0 ? LMF_TEM : yt == 0 ? LMF_PERGUNTANDO : LMF_NAO; snprintf(o->dir, sizeof o->dir, "%s", qualYT()); }
    o->toca = lmus_estado() != LM_PARADO && !strcmp(agora, o->chave);   // the song ended: nobody plays it, and choosing starts it
     o->marcada = !strcmp(es, o->chave);
    if (o->toca) { o->estado = LMF_TEM; if (det[0]) snprintf(o->dir, sizeof o->dir, "%s", det); }
    if (o->estado != LMF_TEM) o->dir[0] = 0;
    snprintf(o->sub, sizeof o->sub, "%s", o->toca ? i18n("Tem. É esta que toca") : o->estado == LMF_TEM ? (primeira ? i18n("Tem esta música") : i18n("Tem também"))
             : o->estado == LMF_PERGUNTANDO ? i18n("Perguntando…") : o->estado == LMF_NAO ? i18n("Não tem esta música") : i18n("Sem resposta"));
    if (o->estado == LMF_TEM) primeira = 0;
  }
  return k;
}
static void quemEscolher(int i) {                     // -1 = a melhor, pela ordem da pessoa
  LtItem t;
  Quem q[LMA_TODAS + 1];
  char antes[16];
  int n;
  if (!lmus_atual(&t) || strcmp(t.id, quemId) || lmus_id_local(t.id)) return;
  n = quemLista(&t, q);
  if (i >= n || (i >= 0 && q[i].estado != LMF_TEM && q[i].estado != LMF_PERGUNTANDO)) return;
  lmaddon_escolha(t.id, antes, sizeof antes);
  if (i < 0) {
    int m = -1;
    for (int k = 0; k < n && m < 0; k++) if (q[k].estado == LMF_TEM) m = k;
    if (antes[0]) lmaddon_escolher(t.id, "");
    if (m >= 0 && q[m].toca) return;                  // ja e ela: a musica nao recomeca
  } else {
    if (strcmp(antes, q[i].chave)) lmaddon_escolher(t.id, q[i].chave);
    if (q[i].toca) return;
  }
  lmus_fonte_mudou();
  if (lmus_estado() == LM_PARADO) lmus_alternar_pausa();
}
static void capaGrandeDe(const LtItem *t, GfxRect r, float raioPx) {
  char u[700], c[640];
  unsigned x;
  if (medindo) return;
  snprintf(c, sizeof c, "%s", t->capa);
  if (lmus_id_local(t->id)) lmstudio_lib_capa_url(t->id, c, sizeof c); else if (lmaddon_eh(t->id) && !c[0]) lmaddon_capa(t->id, c, sizeof c);
  x = c[0] ? lmcapa_tex(c, fmaxf(r.w, r.h), u, sizeof u) : 0;
  if (x) { gfx_arte_cover(r, x, tex_aspecto(u), raioPx, 0, 1.0f); return; }
  gfx_cor(r, fminf(0.5f, raioPx / r.h), ac[0] * 0.30f, ac[1] * 0.30f, ac[2] * 0.30f, 1.0f);
  IC("aj_music", r.x + r.w * 0.35f, r.y + r.h * 0.35f, r.w * 0.30f, C1, 0.5f);
}
static void linhaQuem(int id, const Quem *q, GfxRect r) {
  int c = cel(), pode = q->estado == LMF_TEM || q->estado == LMF_PERGUNTANDO;
  float k = (c ? 42.0f : 44.0f) * U, x = r.x + 13.0f * U, tx = x + k + 14.0f * U, dir = r.x + r.w - 15.0f * U, yc = r.y + r.h * 0.5f, d = 32.0f * U, a = pode ? 1.0f : 0.72f, w, lim;
  TxtEstilo e1 = E(c ? 16.0f : 17.0f, 1), e2 = E(c ? 13.0f : 14.0f, 0), ed = E(c ? 13.0f : 15.0f, 1);
  const char *ic = q->estado == LMF_TEM ? "aj_check" : q->estado == LMF_NAO ? "aj_minus" : "aj_triangle-alert", *s = q->sub;
  Cor ci = q->estado == LMF_TEM ? CBOM : q->estado == LMF_NAO ? C3 : CAMB;
  char t[220];
  sub(r, 18, 1.0f);
  if (q->toca) { gfx_cor(r, ra(r, 18), 0.553f, 0.941f, 0.706f, 0.17f); gfx_anel(r, ra(r, 18), 1.6f, 0.553f, 0.941f, 0.706f, 0.65f); }
  if (emFoco(id)) anel(r, 18);
  figura(q->tipo, q->nome, (GfxRect){ x, yc - k * 0.5f, k, k }, a);
  if (q->estado == LMF_PERGUNTANDO) giro(dir - d * 0.85f, yc - d * 0.35f, d * 0.7f, cAc, 1.0f);
  else { gfx_cor((GfxRect){ dir - d, yc - d * 0.5f, d, d }, 0.5f, ci.r / 255.0f, ci.g / 255.0f, ci.b / 255.0f, 0.16f); IC(ic, dir - d * 0.74f, yc - d * 0.24f, d * 0.48f, ci, 1.0f); }
  dir -= d + 12.0f * U;
  w = largE(ed, q->dir); lim = dir - tx;
  if (w > 0.0f && !c && w < lim * 0.55f) { T(ed, q->dir, dir - w, yc - altE(ed) * 0.5f, w + 2.0f, C1, 1.0f); lim -= w + 14.0f * U; }
  else if (w > 0.0f) { snprintf(t, sizeof t, "%s · %s", q->sub, q->dir); if (largE(e2, t) > lim && q->estado == LMF_TEM) snprintf(t, sizeof t, "%s", q->dir); s = t; }
  T(e1, q->nome, tx, yc - (altE(e1) + altE(e2) + 2.0f * U) * 0.5f, lim, C1, a);
  T(e2, s, tx, yc - (altE(e1) + altE(e2) + 2.0f * U) * 0.5f + altE(e1) + 2.0f * U, lim, C2, a);
  if (q->marcada) {                                   // a escolhida: um disco com o alfinete no canto da figura
    float p = 23.0f * U, px = x + k - p * 0.66f, py = yc + k * 0.5f - p * 0.72f;
    gfx_cor((GfxRect){ px - 2.0f * U, py - 2.0f * U, p + 4.0f * U, p + 4.0f * U }, 0.5f, 0.07f, 0.08f, 0.11f, 1.0f);
    gfx_cor((GfxRect){ px, py, p, p }, 0.5f, ac[0], ac[1], ac[2], 1.0f);
    IC("aj_pin", px + p * 0.2f, py + p * 0.2f, p * 0.6f, cTinta, 1.0f);
  }
  item(id, r, 1, !pode);
}
static void telaQuem(void) {
  LtItem t;
  Quem q[LMA_TODAS + 1];
  int tem = lmus_atual(&t), local = tem && lmus_id_local(t.id), n = 0;
  float x = x0(), w = larg(), y;
  const char *av = !tem ? i18n("Toque uma música primeiro, depois volte aqui.") : i18n("Esta música já é sua: ela toca direto de casa."),
             *fim = i18n("Escolha uma e esta música toca sempre dela. Tocar a melhor volta à sua ordem."), *b1 = i18n("Tocar a melhor"), *b2 = i18n("Perguntar de novo");
  if (tem && !local) {
    if (strcmp(t.id, quemId) || (quemDur <= 0 && t.duracao > 0)) quemPedir(&t);
    n = quemLista(&t, q);
  }
  if (!cel()) {
    float cw = fminf(400.0f * U, w * 0.36f), xr = x + cw + 60.0f * U, wr = x + w - xr, h = 64.0f * U, g = 9.0f * U, y0 = 172.0f * U, base = LH - 100.0f * U, vis = base - y0, mx;
    TxtEstilo e1 = E(28, 1), e2 = E(18, 1), et = E(33, 1), es = E(15, 0);
    y = 56.0f * U;
    if (tem) {
      capaGrandeDe(&t, (GfxRect){ x, y, cw, cw }, 26.0f * U);
      y += cw + 20.0f * U;
      T(e1, t.titulo, x, y, cw, C1, 1.0f); y += altE(e1) + 3.0f * U;
      T(e2, t.canal, x, y, cw, cAcT, 1.0f); y += altE(e2) + 18.0f * U;
    }
    T(et, i18n("Quem tem esta música?"), xr, 56.0f * U, wr, C1, 1.0f);
    if (n) {
      float wb = botao(Q_MELHOR, 0, x, y, fminf(botaoW(b1, "aj_play", 50), cw * 0.62f), 50, b1, "aj_play", B_CHEIO), w2 = fminf(botaoW(b2, "aj_refresh-cw", 46), cw * 0.9f);
      if (wb + w2 + 12.0f * U <= cw + 40.0f * U) botao(Q_DENOVO, 0, x + wb + 12.0f * U, y + 2.0f * U, w2, 46, b2, "aj_refresh-cw", B_VIDRO);
      else botao(Q_DENOVO, 0, x, y + 58.0f * U, w2, 46, b2, "aj_refresh-cw", B_VIDRO);
    }
    T(es, n ? i18n("Todas as fontes foram perguntadas ao mesmo tempo.") : av, xr, 56.0f * U + altE(et) + 6.0f * U, wr, C2, 1.0f);
    mx = fmaxf(0.0f, (float)n * (h + g) - g - vis);
    if (foco >= Q_LINHA && foco < Q_LINHA + n) { float a = (float)(foco - Q_LINHA) * (h + g); if (a < quemRol) quemRol = a; if (a + h > quemRol + vis) quemRol = a + h - vis; }
    quemRol = anim_clamp(quemRol, 0.0f, mx);
    if (mx > 0.0f) { gfx_recorte(xr - 12.0f, y0 - 10.0f, wr + 24.0f, vis + 20.0f); }
    for (int i = 0; i < n; i++) linhaQuem(Q_LINHA + i, &q[i], (GfxRect){ xr, y0 + (float)i * (h + g) - quemRol, wr, h });
    if (mx > 0.0f) gfx_sem_recorte();
    if (n) { float yy = fminf(y0 + (float)n * (h + g), base) + 8.0f * U; IC("aj_info", xr, yy, 18.0f * U, cAc, 1.0f); P(es, fim, xr + 29.0f * U, yy - 1.0f * U, wr - 29.0f * U, C2, 1.0f, 2); }
    return;
  }
  rolaComeco();
  y = yTopo + 18.0f * U - rol;
  if (tem) {
    float k = 76.0f * U;
    capaGrandeDe(&t, (GfxRect){ x, y, k, k }, 16.0f * U);
    T(E(20, 1), t.titulo, x + k + 15.0f * U, y + 12.0f * U, w - k - 15.0f * U, C1, 1.0f);
    T(E(15, 1), t.canal, x + k + 15.0f * U, y + 14.0f * U + altE(E(20, 1)), w - k - 15.0f * U, cAcT, 1.0f);
    y += k + 16.0f * U;
  }
  y += P(E(15, 0), n ? i18n("Todas as fontes foram perguntadas ao mesmo tempo.") : av, x, y, w, C2, 1.0f, 3) + 14.0f * U;
  for (int i = 0; i < n; i++) { linhaQuem(Q_LINHA + i, &q[i], (GfxRect){ x, y, w, 68.0f * U }); y += 77.0f * U; }
  if (n) y += P(E(14, 0), fim, x + 2.0f * U, y + 6.0f * U, w - 4.0f * U, C3, 1.0f, 4);
  rolaFimDe(y, (n ? 112.0f : 30.0f) * U);
  if (n) {
    float yb = barraBaixo(0), wb = (w - 10.0f * U) * 0.5f;
    botao(Q_DENOVO, 0, x, yb, wb, 52, b2, "aj_refresh-cw", B_VIDRO);
    botao(Q_MELHOR, 0, x + wb + 10.0f * U, yb, wb, 52, b1, "aj_play", B_CHEIO);
  }
}

// --- o servidor da pessoa e o pendrive ---------------------------------------------------------
static LmsServidorCfg srvC;
static int srvAviso;                                  // faltou o endereco ou o usuario
static void irServidor(void) {
  lmstudio_lib_servidor_obter(&srvC);
  if (!srvC.nome[0] || !strcmp(srvC.nome, "Meu servidor")) snprintf(srvC.nome, sizeof srvC.nome, "%s", srvC.url[0] ? i18n("Meu servidor") : "");
  srvAviso = 0; tela = T_SERV; rol = 0.0f; modal = M_NADA; folha = 0; focar(srvC.url[0] ? S_LIGAR : S_URL, 0);
}
static float campoSrv(int id, const char *rot, const char *val, const char *vazio, float x, float y, float w) {
  float h = (cel() ? 60.0f : 62.0f) * U;
  TxtEstilo e1 = E(13, 1), e2 = E(cel() ? 16.0f : 17.0f, 0);
  GfxRect r = { x, y, w, h };
  float yy = y + (h - altE(e1) - altE(e2) - 2.0f * U) * 0.5f;
  if (medindo) return h;
  gfx_cor(r, ra(r, 17), 0.027f, 0.031f, 0.043f, 0.50f); gfx_anel(r, ra(r, 17), 1.5f, 1, 1, 1, 0.20f);
  if (emFoco(id)) anel(r, 17);
  T(e1, rot, x + 17.0f * U, yy, w - 52.0f * U, cAcT, 1.0f);
  T(e2, val[0] ? val : vazio, x + 17.0f * U, yy + altE(e1) + 2.0f * U, w - 60.0f * U, val[0] ? C1 : COFF, 1.0f);
  IC("aj_pencil", x + w - 35.0f * U, y + (h - 17.0f * U) * 0.5f, 17.0f * U, C2, 0.7f);
  item(id, r, 0, 0);
  return h;
}
static float corpoServ(float x, float y, float w) {
  float g = vao(11);
  char p[40] = "";
  const char *b = i18n("Conectar");
  for (size_t i = 0, n = strlen(srvC.senha); i < n && i < 10; i++) strcat(p, "•");
  y += campoSrv(S_URL, i18n("Endereço do servidor"), srvC.url, "http://192.168.1.20:4533", x, y, w) + g;
  y += campoSrv(S_USER, i18n("Usuário"), srvC.usuario, "—", x, y, w) + g;
  y += campoSrv(S_SENHA, i18n("Senha"), p, "—", x, y, w) + g;
  y += campoSrv(S_NOME, i18n("Nome"), srvC.nome, i18n("Meu servidor"), x, y, w) + vao(16);
  if (srvAviso) y += P(E(14, 0), i18n("Faltam o endereço ou o usuário."), x, y, w, CAV, 1.0f, 2) + vao(10);
  botao(S_LIGAR, 0, x, y, cel() ? w : 0, 52, b, "aj_check", B_CHEIO);
  if (!cel()) botao(S_NAO, 0, x + botaoW(b, "aj_check", 52) + 14.0f * U, y, 0, 52, i18n("Cancelar"), NULL, B_VIDRO);
  return y + 52.0f * U;
}
static float corpoServExp(float x, float y, float w) {
  int est = lmstudio_lib_estado_servidor(), q = 0;
  char s[200];
  LmsServidorCfg c;
  lmstudio_lib_servidor_obter(&c);
  lmstudio_lib_contagens(NULL, NULL, NULL, &q);
  if (!cel()) { float d = 170.0f * U; if (!medindo) { fios(x - 20.0f * U, y + d * 0.5f, w + 40.0f * U, d * 0.38f); figura(LMT_SERVIDOR, NULL, (GfxRect){ x + (w - d) * 0.5f, y, d, d }, 1.0f); } y += d + vao(12); }
  y += P(E(cel() ? 17.0f : 22.0f, 1), i18n("A sua música em casa"), x, y, w, C1, 1.0f, 2) + vao(6);
  if (c.url[0]) {
    if (est == LT_CARREGANDO) snprintf(s, sizeof s, "%s", i18n("Lendo as músicas…")); else if (est == LT_ERRO) snprintf(s, sizeof s, "%s", i18n("O servidor não respondeu. Confira se ele está ligado, o endereço e a senha."));
    else snprintf(s, sizeof s, i18n("%d músicas"), q);
    y += P(E(15, 1), s, x, y, w, est == LT_ERRO ? CAV : cAcT, 1.0f, 3) + vao(8);
  }
  y += P(E(cel() ? 14.0f : 16.0f, 0), i18n("Funciona com o Navidrome e com qualquer servidor Subsonic. As músicas dele entram na sua ordem como mais uma fonte."), x, y, w, C2, 1.0f, 5) + vao(14);
  y += cuidado("aj_lock", i18n("O endereço, o usuário e a senha ficam só neste aparelho e neste perfil."), x, y, w);
  return y;
}
static float corpoUsb(float x, float y, float w) {
  int usb = 0, disp = 0, le = lmstudio_lib_estado_local() == LT_CARREGANDO, c = cel();
  char s[160];
  float wb = c ? w : 0.0f;
  lmstudio_lib_contagens(NULL, &usb, &disp, NULL);
  y += P(E(c ? 19.0f : 25.0f, 1), i18n("Pendrive ou pasta"), x, y, w, C1, 1.0f, 2) + vao(6);
  if (le) snprintf(s, sizeof s, "%s", i18n("Lendo as músicas…")); else if (usb + disp) snprintf(s, sizeof s, i18n("%d músicas"), usb + disp); else snprintf(s, sizeof s, "%s", i18n("Nenhuma música encontrada ainda"));
  y += P(E(15, 1), s, x, y, w, cAcT, 1.0f, 2) + vao(8);
  y += P(E(c ? 14.0f : 16.0f, 0), i18n("Ligue o pendrive, escolha a pasta das músicas e ela entra na sua ordem. FLAC, ALAC, WAV, MP3 e outros."), x, y, w, C2, 1.0f, 4) + vao(20);
  if (!lmstudio_lib_permissao_audio()) { botao(U_PERM, 0, x, y, wb > 0 ? wb : fminf(w, botaoW(i18n("Ver as músicas deste aparelho"), "aj_smartphone", 52)), 52, i18n("Ver as músicas deste aparelho"), "aj_smartphone", B_VIDRO); y += 64.0f * U; }
  botao(U_PASTA, 0, x, y, wb > 0 ? wb : fminf(w, botaoW(i18n("Escolher um pendrive ou uma pasta"), "aj_folder-open", 52)), 52, i18n("Escolher um pendrive ou uma pasta"), "aj_folder-open", B_CHEIO); y += 64.0f * U;
  botao(U_LER, 0, x, y, wb > 0 ? wb : fminf(w, botaoW(i18n("Procurar de novo"), "aj_refresh-cw", 52)), 52, i18n("Procurar de novo"), "aj_refresh-cw", B_VIDRO); y += 52.0f * U;
  return y;
}
static float corpoUsbExp(float x, float y, float w) {
  float d = (cel() ? 110.0f : 190.0f) * U;
  if (!medindo) { fios(x - 20.0f * U, y + d * 0.5f, w + 40.0f * U, d * 0.38f); figura(LMT_USB, NULL, (GfxRect){ x + (w - d) * 0.5f, y, d, d }, 1.0f); }
  y += d + vao(16);
  y += cuidado("aj_lock", i18n("O pendrive fica fora da LegaSync: ele vale neste aparelho e neste perfil."), x, y, w);
  return y;
}
static void telaCasa(Corpo f, Corpo exp) {
  float x = x0(), w = larg(), y;
  if (!cel()) {
    float wl = w * 0.56f, h = LH - 126.0f * U - 70.0f * U;
    cartao(f, x, 126.0f * U, wl, h, 32, 28, 30);
    cartao(exp, x + wl + 24.0f * U, 126.0f * U, w - wl - 24.0f * U, h, 30, 26, 30);
    { const char *k[] = { "OK", i18n("Escolher"), i18n("Voltar"), i18n("Fontes"), NULL }; dicas(k); }
    return;
  }
  rolaComeco();
  y = yTopo + 18.0f * U - rol;
  if (largo()) {
    float wl = (w - 14.0f * U) * 0.55f;
    GfxRect a = cartao(f, x, y, wl, 0, 18, 18, 25), b = cartao(exp, x + wl + 14.0f * U, y, w - wl - 14.0f * U, 0, 18, 18, 25);
    y += fmaxf(a.h, b.h);
  } else {
    GfxRect r = cartao(f, x, y, w, 0, 18, 18, 25); y += r.h + 13.0f * U;
    r = cartao(exp, x, y, w, 0, 18, 18, 25); y += r.h;
  }
  rolaFimDe(y, 30.0f * U);
}

// --- varios addons de uma vez --------------------------------------------------------------------
#define VAR_MAX 24
static char varL[VAR_MAX][LMA_BASE_MAX];               // apagados um a um, assim que usados
static struct { int est; char nome[80], qual[64]; } varR[VAR_MAX];   // est: -1 espera, LMC_*
static int varN, varAt, varOk, varPrimeira;
static int varRoda(void) { return tela == T_VARIOS && varAt < varN; }
static void varLimpar(void) { memset(varL, 0, sizeof varL); varN = varAt = varOk = 0; varPrimeira = -1; }
// 1 = o texto tinha mais de um link: a tela de varios cuida deles.
static int varComecar(const char *t) {
  static char l[VAR_MAX][LMA_BASE_MAX];
  int n = lma_links_do_texto(t, l, VAR_MAX);
  if (n > 1) {
    lmaddon_checar_parar();
    varLimpar();
    memcpy(varL, l, sizeof varL); varN = n;
    for (int i = 0; i < n; i++) { varR[i].est = -1; varR[i].nome[0] = varR[i].qual[0] = 0; }
    limparLink();
    tela = T_VARIOS; modal = M_NADA; folha = 0; rol = 0.0f; focar(V_FIM, 0);
  }
  memset(l, 0, sizeof l);
  return n > 1;
}
static void varPasso(void) {                          // a cada quadro: um link por vez
  static int pedido = -1;
  LmaCheque c;
  if (!varRoda()) { pedido = -1; return; }
  if (pedido != varAt) { pedido = varAt; varR[varAt].est = LMC_RODANDO; lmaddon_checar(varL[varAt], NULL); return; }
  lmaddon_cheque(&c);
  if (c.estado == LMC_RODANDO) return;
  varR[varAt].est = c.estado;
  snprintf(varR[varAt].nome, sizeof varR[0].nome, "%s", c.nome[0] ? c.nome : c.host);
  if (c.estado == LMC_OK) {
    int k = lmaddon_adicionar();
    snprintf(varR[varAt].qual, sizeof varR[0].qual, "%s", c.nQual > 0 ? c.qualRotulo : "");
    if (k >= 0) { varOk++; atualizarLista(); if (varPrimeira < 0) varPrimeira = k; } else { lmaddon_cheque(&c); varR[varAt].est = c.estado == LMC_OK ? LMC_SEM : c.estado; }
  }
  lmaddon_checar_parar();
  memset(varL[varAt], 0, sizeof varL[0]);
  varAt++; pedido = -1;
}
static float corpoVarios(float x, float y, float w) {
  char s[200];
  TxtEstilo et = E(cel() ? 19.0f : 22.0f, 1), e1 = E(16, 1), e2 = E(cel() ? 13.0f : 14.0f, 0), ed = E(15, 0);
  float h = (cel() ? 60.0f : 54.0f) * U * (menor ? aperto : 1.0f), wd;
  snprintf(s, sizeof s, i18n("%d adicionados"), varOk); wd = largE(ed, s);
  T(ed, s, x + w - wd, y + (altE(et) - altE(ed)) * 0.5f, wd + 2.0f, C2, 1.0f);
  snprintf(s, sizeof s, i18n("%d links"), varN);
  T(et, s, x, y, w - wd - 14.0f * U, C1, 1.0f); y += altE(et) + 8.0f * U;
  for (int i = 0; i < varN; i++, y += h) {
    int e = varR[i].est, ok = e == LMC_OK, ja = e == LMC_JATEM || e == LMC_JATEM_IGUAL, meio = e == LMC_FILMES || e == LMC_CHEIO || e == LMC_PRESO || e == LMC_TOKEN;
    float d = 34.0f * U, tx = x + d + 14.0f * U, yc = y + h * 0.5f, yy = yc - (altE(e1) + altE(e2) + 1.0f * U) * 0.5f;
    Cor c = ok || ja ? CBOM : e < 0 || e == LMC_RODANDO ? C3 : meio ? CAMB : (Cor){ 255, 156, 148 };
    const char *m = e < 0 ? i18n("Esperando a vez") : e == LMC_RODANDO ? i18n("Verificando…") : ok ? i18n("Adicionado") : ja ? i18n("Você já tem este")
                  : e == LMC_FILMES ? i18n("Filmes e séries, não música. Não adicionado") : e == LMC_CHEIO ? i18n("A sua lista está cheia. Não adicionado") : e == LMC_PRESO ? i18n("Só funciona no app dele. Não adicionado") : e == LMC_TOKEN ? i18n("Precisa de um código de acesso. Não adicionado")
                  : e == LMC_INSEGURO ? i18n("O link não é seguro. Não adicionado") : e == LMC_SEM ? i18n("Sem resposta deste link. Não adicionado") : i18n("Isso não é um link de addon. Não adicionado");
    if (medindo) continue;
    if (e == LMC_RODANDO) giro(x + 5.0f * U, yc - 12.0f * U, 24.0f * U, cAc, 1.0f);
    else { gfx_cor((GfxRect){ x, yc - d * 0.5f, d, d }, 0.5f, c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, 0.17f); IC(ok || ja ? "aj_check" : e < 0 ? "aj_clock" : meio ? "aj_triangle-alert" : "aj_x", x + 9.0f * U, yc - 8.0f * U, 16.0f * U, c, 1.0f); }
    if (varR[i].nome[0]) snprintf(s, sizeof s, "%s", varR[i].nome); else snprintf(s, sizeof s, i18n("Link %d"), i + 1);
    T(e1, s, tx, yy, x + w - tx, C1, 1.0f);
    snprintf(s, sizeof s, "%s%s%s", m, ok && varR[i].qual[0] ? " · " : "", ok ? varR[i].qual : "");
    T(e2, s, tx, yy + altE(e1) + 1.0f * U, x + w - tx, C2, 1.0f);
    if (i < varN - 1) gfx_cor((GfxRect){ x, y + h - 1.0f, w, 1.5f }, 0, 1, 1, 1, 0.10f);
  }
  if (cel()) return y;
  y += 14.0f * U + folga;
  { const char *b = varRoda() ? i18n("Parar") : i18n("Pronto");
    float wb = botao(V_FIM, 0, x, y, 0, 50, b, varRoda() ? NULL : "aj_check", varRoda() ? B_VIDRO : B_CHEIO);
    if (!varRoda() && varOk) botao(V_ORDEM, 0, x + wb + 14.0f * U, y, 0, 50, i18n("Pôr em ordem"), "aj_arrow-up-down", B_VIDRO); }
  return y + 50.0f * U;
}
static void telaVarios(void) {
  float x = x0(), w = larg(), y;
  if (!cel()) {
    float wl = celb_disponivel() ? w * 0.40f : 0.0f, h = LH - 126.0f * U - 70.0f * U, xr = x + (wl > 0 ? wl + 24.0f * U : 0.0f);
    if (wl > 0.0f) cartao(corpoFone, x, 126.0f * U, wl, h, 28, 26, 30);
    cartao(corpoVarios, xr, 126.0f * U, x + w - xr, h, 30, 24, 30);
    return;
  }
  rolaComeco();
  y = yTopo + 18.0f * U - rol;
  y += P(E(15, 0), i18n("Cada link é verificado antes de entrar."), x, y, w, C2, 1.0f, 2) + 14.0f * U;
  { GfxRect r = cartao(corpoVarios, x, y, w, 0, 18, 18, 25); y += r.h + 18.0f * U; }
  y += avisosAddon(x + 2.0f * U, y, w - 4.0f * U);
  rolaFimDe(y, 112.0f * U);
  { float yb = barraBaixo(0), wb = !varRoda() && varOk ? (w - 10.0f * U) * 0.5f : w;
    if (wb < w) botao(V_ORDEM, 0, x, yb, wb, 52, i18n("Pôr em ordem"), "aj_arrow-up-down", B_VIDRO);
    botao(V_FIM, 0, x + w - wb, yb, wb, 52, varRoda() ? i18n("Parar") : i18n("Pronto"), varRoda() ? NULL : "aj_check", varRoda() ? B_VIDRO : B_CHEIO); }
}

// --- a velocidade do disco ------------------------------------------------------------------------
static float giroAng, giroVel = -1.0f;
static Uint32 giroEm;
static float velNormal(void) { return look() == L_V2 ? 1.15f : 1.7f; }
static const char *const VEL_N[LMV_VELS] = { "Calma", "Normal", "LP de verdade", "Single de verdade" };
const char *lmaddontela_giro_nome(void) { int v = lmvisual()->vel; return i18n(VEL_N[v < 0 || v >= LMV_VELS ? LMV_VEL_NORMAL : v]); }
float lmaddontela_giro_volta(void) { return 6.2831853f / lmvisual_vel_de(lmvisual()->vel, velNormal()); }
static void velTexto(int i, char *a, size_t na, char *b, size_t nb) {
  static const char *const RPM[LMV_VELS] = { "4½", "16", "33⅓", "45" };
  snprintf(a, na, i18n("%s voltas por minuto"), i == LMV_VEL_NORMAL && look() == L_V2 ? "11" : RPM[i]);
  if (i == LMV_VEL_CALMA) snprintf(b, nb, i18n("Uma volta leva %s segundos"), "13");
  else if (i == LMV_VEL_LP) { char q[8] = "1.8"; plrui_decimal(q); snprintf(b, nb, i18n("Uma volta leva %s segundos"), q); }
  else snprintf(b, nb, "%s", i == LMV_VEL_NORMAL ? i18n("Como sempre foi") : i18n("Como um disco pequeno de 7 polegadas"));
}
static void toca(float x, float y, float w) {         // o toca-discos de prova: 520 x 422 no desenho
  float s = w / 520.0f, cx = x + 209.0f * s, cy = y + 213.0f * s, R = 372.0f * s * 0.4034f, d = 372.0f * s;
  LtItem t;
  GfxRect f = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  int para = ajustes_animacoes_reduzidas();
  arte3d("prato", (GfxRect){ x, y, w, w * 892.0f / 1100.0f }, 1.0f);
  gfx_cor((GfxRect){ cx - R, cy - R, R * 2.0f, R * 2.0f }, 0.5f, 0.045f, 0.047f, 0.055f, 1.0f);
  if (!para) gfx_girar(giroAng, cx, cy);
  arte3d("disco_giro", f, 1.0f);
  { float q = R * 0.4045f;
    char u[700];
    unsigned tx = lmus_atual(&t) && t.capa[0] ? lmcapa_tex(t.capa, q * 2.0f, u, sizeof u) : 0;
    GfxRect r = { cx - q, cy - q, q * 2.0f, q * 2.0f };
    if (tx) { gfx_tex_aspect_atual = tex_aspecto(u); gfx_rect(r, tx, GFX_AVATAR, 0, 0, 0, 0.5f, 1, 1, 1, 1); gfx_tex_aspect_atual = 0.0f; }
    else { gfx_cor(r, 0.5f, ac[0] * 0.75f, ac[1] * 0.75f, ac[2] * 0.75f, 1.0f); gfx_cor((GfxRect){ cx - q * 0.08f, cy - q * 0.82f, q * 0.16f, q * 0.42f }, 0.5f, 1, 1, 1, 0.75f); } }
  if (!para) gfx_sem_girar();
  arte3d("disco", f, 0.72f);
  { float a = R + 13.0f * s;                           // o que ele anda em um segundo
    gfx_arco((GfxRect){ cx - a, cy - a, a * 2.0f, a * 2.0f }, 5.0f * s * 1.2f, 0.0f, giroVel / 6.2831853f, ac[0], ac[1], ac[2], 1.0f); }
}
static void telaGiro(void) {
  int c = cel(), lado = !c || largo(), sel = lmvisual()->vel, prova = sel;
  float x = x0(), w = larg(), y, wl = lado ? w * (c ? 0.44f : 0.49f) : w, xr = lado ? x + wl + (c ? 18.0f : 40.0f) * U : x, wr = x + w - xr, h = (c ? 74.0f : 88.0f) * U, g = (c ? 10.0f : 12.0f) * U;
  float dt = giroEm ? fminf(0.1f, (float)(agoraQ - giroEm) / 1000.0f) : 0.0f, alvoV;
  TxtEstilo e1 = E(c ? 17.0f : 19.0f, 1), e2 = E(c ? 13.0f : 14.5f, 0), en = E(14, 0);
  giroEm = agoraQ;
  if (!c && foco >= G_OPC && foco < G_OPC + LMV_VELS) prova = foco - G_OPC;   // o disco mostra a que esta em foco
  alvoV = lmvisual_vel_de(prova, velNormal());
  giroVel = giroVel < 0.0f ? alvoV : giroVel + (alvoV - giroVel) * fminf(1.0f, dt * 5.0f);
  giroAng = fmodf(giroAng + dt * giroVel, 6.2831853f);
  rolaComeco();
  y = c ? yTopo + 16.0f * U - rol : 126.0f * U;
  if (c) y += P(E(15, 0), i18n("O disco gira enquanto você escolhe."), x, y, w, C2, 1.0f, 2) + 14.0f * U;
  { float ph = c ? (lado ? wl * 0.86f : fminf(w, 360.0f * U) * 0.86f) : 524.0f * U, pw = lado ? wl : w, tw = c ? fminf(pw * 0.92f, (ph - 10.0f * U) / 0.811f) : pw - 44.0f * U;
    if (!c) vidro((GfxRect){ x, y, pw, ph }, 34);
    toca(x + (pw - tw) * 0.5f, y + (ph - tw * 0.811f) * 0.5f, tw);
    if (!lado) y += ph + 14.0f * U; }
  for (int i = 0; i < LMV_VELS; i++) {
    GfxRect r = { xr, y + (float)i * (h + g), wr, h };
    int f = emFoco(G_OPC + i);
    float d = (c ? 46.0f : 52.0f) * U, tx = r.x + 16.0f * U + d + 16.0f * U, dir = r.x + r.w - 20.0f * U, yy;
    Cor ct = f ? CPRETO : C1, cs = f ? (Cor){ 70, 76, 88 } : C2;
    char a[80], b[100], t[200];
    velTexto(i, a, sizeof a, b, sizeof b);
    if (f) { gfx_cor(r, ra(r, 22), 1, 1, 1, 1.0f); anel(r, 22); }
    else { sub(r, 22, 1.0f); if (i == sel) { gfx_cor(r, ra(r, 22), ac[0], ac[1], ac[2], 0.16f); gfx_anel(r, ra(r, 22), 1.5f, ac[0], ac[1], ac[2], 0.6f); } }
    { GfxRect q = { r.x + 16.0f * U, r.y + (h - d) * 0.5f, d, d };
      gfx_arco(q, 6.0f * U, 0, 1.0f, ct.r / 255.0f, ct.g / 255.0f, ct.b / 255.0f, 0.13f);
      gfx_arco(q, 6.0f * U, 0, lmvisual_vel_de(i, velNormal()) / 6.2831853f, f ? ac[0] * 0.75f : ac[0], f ? ac[1] * 0.75f : ac[1], f ? ac[2] * 0.75f : ac[2], 1.0f); }
    if (i == sel) { IC("aj_check", dir - 22.0f * U, r.y + (h - 22.0f * U) * 0.5f, 22.0f * U, ct, 1.0f); dir -= 32.0f * U; }
    snprintf(t, sizeof t, "%s · %s", a, b);
    if (largE(e2, t) > dir - tx) snprintf(t, sizeof t, "%s", a);
    yy = r.y + (h - altE(e1) - altE(e2) - 3.0f * U) * 0.5f;
    T(e1, i18n(VEL_N[i]), tx, yy, dir - tx, ct, 1.0f);
    T(e2, t, tx, yy + altE(e1) + 3.0f * U, dir - tx, cs, 1.0f);
    item(G_OPC + i, r, 0, 0);
  }
  y += (float)LMV_VELS * (h + g) + 8.0f * U;
  IC("aj_info", xr + 2.0f * U, y, 18.0f * U, cAc, 1.0f);
  y += P(en, i18n("O anel mostra quanto o disco gira em um segundo. A fita e os carretéis seguem a mesma escolha. A música nunca muda de velocidade."), xr + 31.0f * U, y, wr - 31.0f * U, C2, 1.0f, 5);
  rolaFimDe(y, 30.0f * U);
}
