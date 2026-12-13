// O DESENHO DAS FOLHAS DA LEGACY ARENA (ajustes_ux_arena.inc).
static void arfPont(int i, int b) { (void)b; if (arfModo && i >= 0 && i < arfTotal()) arfFoco = i; }
static void arfPontOk(int i, int b) { (void)b; if (arfModo && i >= 0 && i < arfTotal()) { arfFoco = i; arfOk(); } }

static void desenhaFolhaArena(void) {
  GfxRect m = { 460, 90, 1000, 900 };
  int i, n, op;
  float topo, base, y, alvo, lh = 92.0f;
  const char *subTit;
  ArSeguido segs[AR_MAX_SEGUIDOS];
  ArLembrete lembs[AR_MAX_LEMBRETES];
  if (!arfModo) return;
  op = arfModo == 1 ? AJ_ARENA_LIGAS : (arfModo == 2 ? AJ_ARENA_TIMES : AJ_ARENA_LEMBRETES);
  subTit = arfModo == 1 ? "Escolha as ligas que aparecem na Legacy Arena. OK liga ou desliga."
         : arfModo == 2 ? "Times que você acompanha na Legacy Arena. OK tira da lista."
                        : "Jogos com lembrete ativo. OK tira da lista.";
  n = arfModo == 1 ? ar_ligas_n()
    : arfModo == 2 ? arena_seguidos(segs, AR_MAX_SEGUIDOS)
                   : arena_lembretes(lembs, AR_MAX_LEMBRETES);
  if (arfFoco >= n) arfFoco = n > 0 ? n - 1 : 0;

  ponteiro_camada();
  ajVeuModal();
  ajCentraModal(&m);
  ajIlha(m, 36, 1, 1);
  topo = ajCabecalhoFolha(m, i18n("Legacy Arena"), OPCOES[op].rotulo, subTit, 0, 1);
  base = m.y + m.h - 96.0f;
  alvo = arfFoco * lh - (base - topo - (lh - 4.0f)) * 0.5f;
  if (alvo > n * lh - (base - topo)) alvo = n * lh - (base - topo);
  if (alvo < 0) alvo = 0;
#ifdef NV_TOUCH_UI
  if (ajTelaCheia()) {
    ajToqueCamada();
    alvo = ajToqueRegistrar(AJT_FONTES, (GfxRect){ m.x, topo, m.w, base - topo }, &ajToqueOffset[AJT_FONTES],
                            n * lh - (base - topo), alvo, 9101);
  }
#endif
  gfx_recorte(m.x, topo, m.w, base - topo);
  y = topo - alvo;
  for (i = 0; i < n; i++, y += lh) {
    GfxRect r = { m.x + 18, y, m.w - 36, lh - 4.0f };
    int f = i == arfFoco;
    float xt = r.x + 24, xDir = r.x + r.w - 24, yc = y + (lh - 4.0f) * 0.5f;
    const char *rot = "", *dirTxt = "";
    if (y + lh < topo || y > base) continue;
    ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, topo, base, arfPont, arfPontOk, i, 0);
    if (f) ajFocoLinha(r, 22, 1, 1);
    if (arfModo == 1) {
      const ArLigaInfo *li = ar_liga_info(i);
      rot = li ? li->nome : "";
      dirTxt = i18n(arena_liga_favorita(i) ? "Ligado" : "Desligado");
    } else if (arfModo == 2) {
      rot = segs[i].nome;
      dirTxt = i18n("Tirar da lista");
    } else {
      rot = lembs[i].titulo;
      dirTxt = i18n(lembs[i].autoSintonia ? "Lembrete ligado · sintonizar" : "Lembrete ligado");
    }
    { TxtLinha t = txt_linha_corta(TXT_AJ_ROTULO, rot, AJ_TX, r.w - 240);
      txt_desenhar_alpha(t, xt, yc - t.h * 0.5f, f ? 1.0f : 0.9f); }
    { TxtLinha d = txt_linha(TXT_AJ_SUB, dirTxt, AJ_TX);
      txt_desenhar_alpha(d, xDir - d.w, yc - d.h * 0.5f, 0.72f); }
  }
  if (!n) {
    const char *vazio = arfModo == 2
      ? "Nenhum time seguido ainda. Abra a Legacy Arena para seguir seus times."
      : "Nenhum lembrete de jogo ainda. Na Legacy Arena, toque em Lembrar num jogo futuro.";
    ajBloco(TXT_AJ_SUB, vazio, m.x + 44, topo + 16.0f, m.w - 88, 26.6f, 0.6f, 4);
  }
  gfx_sem_recorte();
  { AjDica d[2] = { { "OK", arfModo == 1 ? "Alternar" : "Tirar da lista" }, { "Voltar", "Fechar" } };
    ajDicas(d, 2, m.x + 44, m.y + m.h - 36, m.w - 88, 1); }
}
