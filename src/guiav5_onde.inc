/* --- C-08 e E-22 · Onde assistir: a Ilha sobre o jogo escurecido --------------- */
static GfxRect gd_capsula(void);
static void gd_relogio(float dir, float a);
/* Link de um addon da pessoa, na mesma linha de 84 dos canais (gj_canal). */
static void gj_link(int id, const JgLinha *l, float x, float y, float w, int visivel) {
  GfxRect r = {x, y, w, 84.0f};
  char alt[16] = "", nome[200], sub[320];
  gv_registra(id, x, y, w, 84.0f);   /* fora da vista tambem: a seta chega la e a lista rola */
  if (!visivel) return;
  float f = gv_ff_de(gv_ff_dono(id), id, gv_btn_foc(id));
  ponteiro_alvo(x, y, w, 84.0f, point_focus, point_activate, id, 0);
  r = gv_ff_ceder(r, f);
  gs_cor(r, 18.0f, ajustes_vidro() ? NV_C_CARD_SOFT : NV_C_SOLID_KEY, 1.0f - f);
  gd_papel_foco(r, 18.0f, f);
  unsigned t1 = gd_mistura(NV_C_GLASS_FG, NV_C_HOME21_C_0B0D10, gv_ff_tinta(f)), t2 = gd_mistura(NV_C_GLASS_FG_66, NV_C_HOME21_C_393D47, gv_ff_tinta(f));
  if (l->altura) { snprintf(alt, sizeof alt, l->altura >= 2160 ? "4K" : "%dp", l->altura); if (strstr(l->rotulo, alt)) alt[0] = 0; }
  snprintf(nome, sizeof nome, "%s%s%s", alt, alt[0] ? " · " : "", l->rotulo);
  if (gs_lk_espera && l->entrada == gs_lk_entrada && l->link == gs_lk_link) snprintf(sub, sizeof sub, "%s", i18n("Abrindo…"));
  else snprintf(sub, sizeof sub, "%s%s%s", l->addon, l->detalhe[0] ? " · " : "", l->detalhe);
  gd_icone("aj_puzzle", r.x + 46.0f, r.y + 26.0f, 32.0f, t1);
  gd_tx(GD_PAPEL(24, 600), nome, t1, r.x + 130.0f, r.y + 15.0f, r.w - 194.0f);
  gd_tx(GD_PAPEL(18, 500), sub, t2, r.x + 130.0f, r.y + 48.0f, r.w - 194.0f);
  gd_icone("aj_chevron-right", r.x + r.w - 48.0f, r.y + 30.0f, 24.0f, t2);
}
static void gs_watch_sheet_draw(void) {
  gs_watch_sync_active();
  if (strcmp(screen, "esportes-onde-assistir")) return;
  gfx_sem_transformar();
  static float abre;
  static unsigned visto;
  const EspEvento *e = &gs_selected;
  float ogIn = gfx_opacidade_grupo;
  int sport = gs_sport_id(e->modalidade), reg = gv_reg, sp = gd_sem_ponteiro;
  if (sport < 0) sport = 0;
  if (g5_quadro_seq - visto > 2) abre = 0.0f;
  visto = g5_quadro_seq;
  abre = gv_reduzir_movimento() ? 1.0f : gv_ramp_ms(abre, gv_dt, 1, (float)F05_DUR_ILHA_ABRIR_MS);
  float k = anim_saida(abre);
  gfx_opacidade_grupo = 1.0f;
  gv_reg = 0; gd_sem_ponteiro = 1;
  gj_cena(e, sport, (GfxRect){0.0f, 0.0f, NV_TELA_W, NV_TELA_H}, 0.0f, 1.0f);
  gj_cabecalho(1.0f);
  gj_copia(e, sport, gs_sem_spoiler(), 0.0f, 0.0f, 0, 1);
  gs_cor((GfxRect){0.0f, 0.0f, NV_TELA_W, NV_TELA_H}, 0.0f, NV_C_FLOW00_HERO_SCRIM_65, k);
  gv_reg = reg; gd_sem_ponteiro = sp;
  if (gv_reg) ponteiro_camada();

  const float fw = 640.0f, fx = NV_TELA_W - ANC(48.0f) - fw, x = fx + 28.0f, w = fw - 56.0f;
  int n = gs_watch_sheet_mode ? (gs_watch_n > 6 ? 6 : gs_watch_n) : e->nParticipantes + 1;
  /* Depois dos canais, os links dos addons: titulo, 3 linhas e «Todos os N links».
   * Se nao couber na tela, a lista rola dentro da folha, com o foco. */
  int lk = gs_watch_sheet_mode && (gs_lk_n || gs_lk_buscando), lkVis = lk ? gs_lk_mostra() : 0;
  int lkTodos = lk && lkVis < gs_lk_n;
  float lkY = 92.0f * (float)n + (n ? 8.0f : 0.0f), lkL = lkY + 44.0f;
  float lista = lk ? lkL + 92.0f * (float)lkVis - (lkVis ? 8.0f : 0.0f) + (lkTodos ? 68.0f : 0.0f) : 92.0f * (float)n - 8.0f;
  float h = gs_watch_sheet_mode ? (n || lk ? 128.0f + lista + 28.0f : 333.0f) : 116.0f + 72.0f * (float)n - 8.0f + 28.0f;
  h = fminf(h, NV_TELA_H - 31.0f - GS_DY - 48.0f);
  static float rola;
  float visH = h - 156.0f, alvo = 0.0f;
  if (lk && lista > visH) {
    float a = 0.0f, b = 84.0f;
    if (focus >= 2040 && focus < 2040 + n) { a = 92.0f * (float)(focus - 2040); b = a + 84.0f; }
    else if (focus >= GS_LK_ID && focus < GS_LK_ID + lkVis) { a = lkL + 92.0f * (float)(focus - GS_LK_ID); b = a + 84.0f; if (focus == GS_LK_ID) a -= 44.0f; }
    else if (focus == GS_LK_TODOS) { a = lista - 60.0f; b = lista; }
    alvo = rola;
    if (b - alvo > visH) alvo = b - visH;
    if (a < alvo) alvo = a;
    alvo = fmaxf(0.0f, fminf(alvo, lista - visH));
  }
  rola = gv_reduzir_movimento() || abre <= 0.0f ? alvo : rola + (alvo - rola) * (1.0f - expf(-16.0f * gv_dt));
  if (fabsf(rola - alvo) < 0.5f) rola = alvo;
  GfxRect c = gd_capsula(), r = {anim_mistura(c.x, fx, k), 31.0f + GS_DY, anim_mistura(c.w, fw, k), anim_mistura(c.h, h, k)};
  gd_sombra(r, 36.0f, 1.0f);
  gd_painel(r, 36.0f, 1, 1.0f);
  gd_relogio(r.x + r.w, 1.0f);
  gfx_opacidade_grupo = anim_clamp((abre - 0.12f) / 0.6f, 0.0f, 1.0f);
  GfxRecorteAnt clip = gfx_recorte_dentro(r.x, r.y, r.w, r.h);
  gd_tx(GD_TITLE, i18n(gs_watch_sheet_mode ? "Onde assistir" : "Seguir"), NV_C_GLASS_FG, x, 46.0f + GS_DY, 400.0f);
  gs_cor((GfxRect){fx, 95.0f + GS_DY, fw, 1.0f}, 0.0f, NV_C_GLASS_DIVIDER, 1.0f);
  gd_tx(GD_PAPEL(16, 600), e->nome, NV_C_GLASS_FG_66, x, 120.0f + GS_DY, w);
  if (gs_watch_sheet_mode) {
    float topo = 159.0f + GS_DY - rola;
    GfxRecorteAnt dentro = gfx_recorte_dentro(r.x, 148.0f + GS_DY, r.w, fmaxf(1.0f, r.y + r.h - 148.0f - GS_DY));
    for (int j = 0; j < n; j++) gj_canal(2040 + j, j, x, topo + 92.0f * (float)j, w, 1);
    if (lk) {
      char q[64] = "";
      const char *t = i18n("Dos seus addons");
      gd_tx(GD_PAPEL(22, 700), t, NV_C_GLASS_FG, x, topo + lkY + 4.0f, w);
      if (gs_lk_n) snprintf(q, sizeof q, i18n(gs_lk_n == 1 ? "%d link" : "%d links"), gs_lk_n);
      gd_tx(GD_PAPEL(18, 500), gs_lk_n ? q : i18n("Buscando links…"), NV_C_GLASS_FG_66, x + gd_larg(GD_PAPEL(22, 700), t) + 14.0f, topo + lkY + 8.0f, 260.0f);
      for (int j = 0; j < lkVis; j++) {
        float y = topo + lkL + 92.0f * (float)j;
        gj_link(GS_LK_ID + j, &gs_lk[j], x, y, w, y < r.y + r.h && y + 84.0f > 148.0f + GS_DY);
      }
      if (lkTodos) {
        snprintf(q, sizeof q, i18n("Todos os %d links"), gs_lk_n);
        gj_btn(GS_LK_TODOS, q, "aj_list", x, topo + lista - 56.0f);
      }
    }
    gfx_recorte_voltar(dentro);
    if (!n && !lk) {
      char d[400];
      gd_tx(GD_PAPEL(26, 700), i18n("Nenhum canal seu transmite este jogo"), NV_C_TEXT_PRIMARY, x, 159.0f + GS_DY, w);
      if (e->nEmissoras) snprintf(d, sizeof d, i18n("A transmissão oficial é de %s."), e->emissoras[0]);
      else snprintf(d, sizeof d, "%s", i18n("A emissora ainda não foi anunciada."));
      gd_tx(GD_PAPEL(21, 500), d, NV_C_GLASS_FG_88, x, 202.0f + GS_DY, w);
      gj_btn(2049, i18n("Voltar"), "aj_arrow-left", x, 280.0f + GS_DY);
    }
  } else {
    for (int p = 0; p <= e->nParticipantes; p++) {
      int time = p < e->nParticipantes, on = time ? esportes_favorito(e, p) : esportes_segue_jogo(e);
      gd_linha(2040 + p, time ? "aj_star" : "aj_bell", time ? e->participantes[p].nome : i18n("Só este jogo"),
               i18n(time ? "Avisa em todos os jogos do time" : "Avisa quando começar"), on ? gd_liga : gd_desliga, x, 147.0f + GS_DY + 72.0f * (float)p, w);
    }
  }
  gfx_recorte_voltar(clip);
  gfx_opacidade_grupo = ogIn;
}
