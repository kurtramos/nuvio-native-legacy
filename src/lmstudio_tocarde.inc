// --- "TOCAR DE" (Tocando agora > "...") ----------------------------------------------
// De onde esta musica toca: Automatico (a ordem da pessoa), um addon ou o
// YouTube Music. A escolha fica com a musica (lmaddon_escolher). TV: painel a
// direita; telefone: folha de baixo.
static int deFoco = 0, deFocoMudou = 0;
static char deId[24];
static long deDur = 0;
static void dePedir(const LtItem *it) { snprintf(deId, sizeof deId, "%s", it->id); deDur = it->duracao; lmaddon_fontes_pedir(it); }
typedef struct { char chave[16], nome[80], sub[96]; int pode, toca, marcada; } DeLinha;
static DeLinha deLin[LMA_TODAS + 2];
static int deN = 0;

static int dePode(const LtItem *it) { return it->id[0] && !lmus_id_local(it->id) && lmaddon_n() > 0; }
static void deAbrir(void) {
  LtItem cur;
  if (!lmus_atual(&cur) || !dePode(&cur)) return;
  dePedir(&cur);
  deModal = 1; deFoco = 0; deScroll = 0.0f; deFocoMudou = 0;
}
static void deMontar(const LtItem *cur) {
  static const char *const Q[3] = { "Alta qualidade", "Qualidade normal", "Economia de dados" };
  LmaFonte f[LMA_TODAS];
  char esc[16], codec[16] = "", det[96] = "", yt[24];
  int bits = 0, hz = 0, kbps = 0, n = lmaddon_fontes(f, LMA_TODAS), q = ajustes_lm_qualidade();
  int e = lmaddon_eh(cur->id) ? lmaddon_yt(cur, yt, sizeof yt) : 1;
  const char *agora = lmus_fonte();
  if (lmus_audio_detalhe(codec, sizeof codec, &bits, &hz, &kbps, NULL, 0)) {
    lms_badge_qualidade(codec, bits, hz, kbps, 0, 1, det, sizeof det);
  }
  lmaddon_escolha(cur->id, esc, sizeof esc);
  memset(deLin, 0, sizeof deLin);
  deN = 0;
  { DeLinha *l = &deLin[deN++];
    snprintf(l->nome, sizeof l->nome, "%s", i18n("Automático"));
    snprintf(l->sub, sizeof l->sub, "%s", modoCelular() ? i18n("O primeiro addon que tiver") : i18n("A sua ordem: o primeiro addon que tiver"));
    l->pode = 1; l->marcada = !esc[0]; }
  for (int i = 0; i < n; i++) {
    DeLinha *l = &deLin[deN++];
    snprintf(l->chave, sizeof l->chave, "%s", f[i].chave); snprintf(l->nome, sizeof l->nome, "%s", f[i].nome);
    l->toca = !strcmp(agora, f[i].chave); l->marcada = !strcmp(esc, f[i].chave);
    l->pode = l->toca || f[i].estado == LMF_TEM || f[i].estado == LMF_PERGUNTANDO;
    if (l->toca && det[0]) snprintf(l->sub, sizeof l->sub, "%s", det);
    else if (f[i].estado == LMF_TEM || l->toca) snprintf(l->sub, sizeof l->sub, "%s%s%s", i18n("Tem esta música"), f[i].selo[0] ? " · " : "", f[i].selo);
    else snprintf(l->sub, sizeof l->sub, "%s", f[i].estado == LMF_PERGUNTANDO ? i18n("Perguntando…") : f[i].estado == LMF_NAO ? i18n("Não tem esta música") : i18n("Sem resposta"));
  }
  { DeLinha *l = &deLin[deN++];
    snprintf(l->chave, sizeof l->chave, LMA_YT); snprintf(l->nome, sizeof l->nome, "YouTube Music");
    l->toca = !strcmp(agora, LMA_YT); l->marcada = !strcmp(esc, LMA_YT); l->pode = e >= 0 || l->toca;
    snprintf(l->sub, sizeof l->sub, "%s", l->toca && det[0] ? det : e > 0 ? i18n(Q[q >= 0 && q < 3 ? q : 0]) : e == 0 ? i18n("Perguntando…") : i18n("Não tem esta música")); }
}
static void ptDe(int i, int b) {
  LtItem cur;
  char antes[16];
  int mesma;
  (void)b;
  if (i < 0 || i >= deN || !deLin[i].pode || !lmus_atual(&cur) || strcmp(cur.id, deId)) return;
  deFoco = i;
  lmaddon_escolha(cur.id, antes, sizeof antes);
  deModal = 0;
  // Ja toca dali: so guarda a escolha, a musica nao recomeca. A escolha que ja
  // era a marcada so vale de novo se a musica veio de outro lugar (o addon nao
  // tocou, ou ela saiu de um grupo da busca).
  mesma = !strcmp(antes, deLin[i].chave);
  if (!mesma) lmaddon_escolher(cur.id, deLin[i].chave);
  if (deLin[i].toca || (mesma && !lmus_so_desta_vez() && (!i || lmus_estado() == LM_RESOLVENDO))) return;
  lmus_fonte_mudou();
}
static void ptDeFechar(int a, int b) { (void)a; (void)b; deModal = 0; }
static void deTecla(SDL_Keycode k) {
  int d = k == SDLK_UP ? -1 : k == SDLK_DOWN ? 1 : 0;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { ptDe(deFoco, 0); return; }
  if (k == SDLK_LEFT) { deModal = 0; return; }
  for (int i = deFoco + d; d && i >= 0 && i < deN; i += d) if (deLin[i].pode) { deFoco = i; deFocoMudou = 1; return; }
}

static void desenharTocarDe(float W, float H) {
  LtItem cur;
  char cbuf[640], sub[340], t[16];
  const float *ac = palAtual.acento;
  int cel = modoCelular(), folha = retrato();
  float pad = cel ? 26.0f : 42.0f, rowH, gap, topoL, fimL, y, hT, dicaH = cel ? 0.0f : 60.0f;
  GfxRect m;
  if (!lmus_atual(&cur) || !dePode(&cur)) { deModal = 0; return; }
  if (strcmp(cur.id, deId)) { dePedir(&cur); deFoco = 0; }   // a musica andou
  else if (deDur <= 0 && cur.duracao > 0) dePedir(&cur);     // o addon nao disse a duracao; o tocador disse
  deMontar(&cur);
  rowH = fmaxf(cel ? 92.0f : 96.0f, cel ? toqueMin() + 6.0f : 0.0f); gap = cel ? 12.0f : 14.0f;
  ponteiro_camada();
  ponteiro_alvo(0, 0, W, H, NULL, ptDeFechar, 0, 0);
  gfx_cor((GfxRect){ 0, 0, W, H }, 0, 0.01f, 0.04f, 0.035f, folha ? 0.50f : 0.60f);
  { const char *txt = i18n("Combina pelo título, artista e duração. Escolha um e esta música toca sempre dele. Se não der, vale a sua ordem. Automático volta para a sua ordem.");
    float mw = folha ? W : fminf(804.0f, W - 80.0f), cap = cel ? 76.0f : 99.0f, lh = altTxt(TXT_BODY) + 6.0f;
    int comTxt = 1;
    float querer;
    hT = txt_bloco_corta(TXT_BODY, txt, 202, 216, 211, 0, 0, mw - pad * 2.0f, lh, 0.0f, 6);
    querer = pad + (folha ? 18.0f : 0.0f) + cap + 24.0f + (float)deN * (rowH + gap) + 14.0f + hT + 20.0f + dicaH + pad * 0.6f;
    if (querer > H - (folha ? 90.0f : 80.0f)) querer = H - (folha ? 90.0f : 80.0f);
    // Tela baixa (telefone deitado): sem o texto, para as linhas terem lugar.
    if (querer - pad * 2.0f - cap - hT - dicaH < rowH * 2.0f) { comTxt = 0; hT = 0.0f; }
    m = folha ? (GfxRect){ 0, H - querer, mw, querer + 40.0f } : (GfxRect){ W - mw - (cel ? 24.0f : 66.0f), (H - querer) * 0.5f, mw, querer };
    ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
    { float ra = 48.0f / fminf(m.w, m.h);
      brilhoAtras(m, ra, 30.0f, 0, 0, 0, 0.55f);
      gfx_vidro_ou_solido(m, ra, GFX_VIDRO_DENS, 1.0f, 0.075f, 0.11f, 0.10f, 0.97f);
      gfx_luz_canto(m, ra, m.w * 0.12f, -m.h * 0.04f, m.w * 0.8f, ac[0], ac[1], ac[2], 0.12f);
      gfx_vidro_aro(m, ra, 1.5f, 1, 1, 1, 0.20f); }
    y = m.y + pad;
    if (folha) { gfx_cor((GfxRect){ W * 0.5f - 44.0f, m.y + 14.0f, 88.0f, 9.0f }, 0.5f, 1, 1, 1, 0.38f); y += 14.0f; }
    desenharCapa((GfxRect){ m.x + pad, y, cap, cap }, 0.22f, capaDeItem(&cur, cbuf, sizeof cbuf), 0);
    { float tx = m.x + pad + cap + 22.0f, dir = m.x + m.w - pad, h1 = altTxt(TXT_TITULO3), h2 = altTxt(TXT_BODY);
      if (cel) {
        float d = fmaxf(66.0f, toqueMin());
        desenharBotaoCirc(dir - d * 0.5f, y + cap * 0.5f, d, "aj_x", 0, 0, ptDeFechar, 0, 0);
        dir -= d + 14.0f;
      }
      dTxtLim(TXT_TITULO3, i18n("Tocar de"), tx, y + (cap - h1 - h2 - 2.0f) * 0.5f, dir - tx, 246, 250, 249, 255);
      if (cel || cur.duracao <= 0) snprintf(sub, sizeof sub, "%s · %s", cur.titulo, cur.canal);
      else { fmtTempo((double)cur.duracao, t, sizeof t); snprintf(sub, sizeof sub, "%s · %s · %s", cur.titulo, cur.canal, t); }
      dTxtLim(TXT_BODY, sub, tx, y + (cap + h1 - h2 + 2.0f) * 0.5f, dir - tx, 202, 216, 211, 240); }
    topoL = y + cap + 24.0f;
    fimL = m.y + querer - pad * 0.6f - dicaH - (comTxt ? hT + 20.0f : 0.0f);
    if (comTxt) txt_bloco_corta(TXT_BODY, txt, 202, 216, 211, m.x + pad, fimL + 14.0f, m.w - pad * 2.0f, lh, 0.92f, 6);
  }
  if (!cel) {
    const char *tc[2] = { "OK", i18n("Voltar") }, *ds[2] = { i18n("Escolher"), i18n("Tocando agora") };
    float x = m.x + pad, yy = m.y + m.h - pad * 0.6f - 44.0f;
    for (int i = 0; i < 2; i++) {
      TxtLinha a = txt_linha(TXT_G18M, tc[i], 246, 250, 249, 255), b = txt_linha(TXT_BODY, ds[i], 197, 212, 206, 235);
      GfxRect q = { x, yy, (float)a.w + 26.0f, 38.0f };
      gfx_cor(q, 0.28f, 1, 1, 1, 0.12f); gfx_anel(q, 0.28f, 1.2f, 1, 1, 1, 0.16f);
      txt_desenhar(a, q.x + 13.0f, yy + (38.0f - (float)a.h) * 0.5f);
      txt_desenhar(b, q.x + q.w + 13.0f, yy + (38.0f - (float)b.h) * 0.5f);
      x = q.x + q.w + 13.0f + (float)b.w + 32.0f;
    }
  }
  deMaxScroll = fmaxf(0.0f, (float)deN * (rowH + gap) - gap - (fimL - topoL));
  if (deFocoMudou) {
    float a = (float)deFoco * (rowH + gap);
    deFocoMudou = 0;
    if (a < deScroll) deScroll = a;
    if (a + rowH > deScroll + fimL - topoL) deScroll = a + rowH - (fimL - topoL);
  }
  if (deScroll > deMaxScroll) deScroll = deMaxScroll;
  if (deScroll < 0.0f) deScroll = 0.0f;
  if (deMaxScroll > 0.0f) gfx_recorte(m.x, topoL - 9.0f, m.w, fimL - topoL + 18.0f);
  for (int i = 0; i < deN; i++) {
    const DeLinha *l = &deLin[i];
    GfxRect r = { m.x + pad, topoL + (float)i * (rowH + gap) - deScroll, m.w - pad * 2.0f, rowH };
    float a = l->pode ? 1.0f : 0.55f, ld = rowH - (cel ? 30.0f : 27.0f), dir = r.x + r.w - 26.0f, tx = r.x + 22.0f + ld + 22.0f;
    float h1 = altTxt(TXT_G26B), h2 = altTxt(TXT_BODY), ty = r.y + (rowH - h1 - h2 - 2.0f) * 0.5f;
    GfxRect q = { r.x + 20.0f, r.y + (rowH - ld) * 0.5f, ld, ld };
    if (r.y + r.h < topoL - 9.0f || r.y > fimL + 9.0f) continue;
    gfx_cor(r, 0.31f, l->marcada ? ac[0] : 1, l->marcada ? ac[1] : 1, l->marcada ? ac[2] : 1, l->marcada ? 0.20f : 0.07f * a);
    gfx_anel(r, 0.31f, 1.5f, l->marcada ? ac[0] : 1, l->marcada ? ac[1] : 1, l->marcada ? ac[2] : 1, l->marcada ? 0.60f : 0.12f);
    if (!cel && deFoco == i) gfx_anel_fora(r, 0.31f, 4.5f, 4.0f, 1, 1, 1, 0.95f);
    if (!i) {
      gfx_cor(q, 0.30f, ac[0], ac[1], ac[2], 0.18f); gfx_anel(q, 0.30f, 1.4f, ac[0], ac[1], ac[2], 0.40f);
      gfx_icone((GfxRect){ q.x + ld * 0.25f, q.y + ld * 0.25f, ld * 0.5f, ld * 0.5f }, "aj_list-ordered", ac[0], ac[1], ac[2], 1.0f);
    } else lmaddon_ladrilho(q, strcmp(l->chave, LMA_YT) ? l->nome : NULL, a);
    if (l->marcada) {
      GfxRect c = { dir - 44.0f, r.y + (rowH - 44.0f) * 0.5f, 44.0f, 44.0f };
      gfx_cor(c, 0.5f, ac[0], ac[1], ac[2], 1.0f);
      gfx_icone((GfxRect){ c.x + 9.0f, c.y + 9.0f, 26.0f, 26.0f }, "aj_check", 0.03f, 0.08f, 0.07f, 1.0f);
      dir = c.x - 18.0f;
    }
    if (l->toca) {
      TxtLinha p = txt_linha(TXT_G21B, i18n("Tocando"), c255(ac[0]), c255(ac[1]), c255(ac[2]), 255);
      txt_desenhar(p, dir - (float)p.w, r.y + (rowH - (float)p.h) * 0.5f);
      desenharBarrasEq(dir - (float)p.w - 40.0f, r.y + rowH * 0.5f - 13.0f, 26.0f, 26.0f, vizFase, !animRed() && lmus_estado() == LM_TOCANDO);
      dir -= (float)p.w + 56.0f;
    }
    { TxtLinha a1 = txt_linha_corta_cru(TXT_G26B, l->nome, 246, 250, 249, 255, dir - tx), a2 = txt_linha_corta(TXT_BODY, l->sub, 202, 216, 211, 255, dir - tx);
      txt_desenhar_alpha(a1, tx, ty, a); txt_desenhar_alpha(a2, tx, ty + h1 + 2.0f, a * 0.95f); }
    if (l->pode) {
      GfxRect v = r;
      if (v.y < topoL - 9.0f) { v.h -= topoL - 9.0f - v.y; v.y = topoL - 9.0f; }
      if (v.y + v.h > fimL + 9.0f) v.h = fimL + 9.0f - v.y;
      if (v.h > 8.0f) ponteiro_alvo(v.x, v.y, v.w, v.h, NULL, ptDe, i, 0);
    }
  }
  if (deMaxScroll > 0.0f) gfx_sem_recorte();
}
