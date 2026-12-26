/* Esportes: os jogos e os links dos ADDONS da pessoa (jogos.h, os mesmos da
 * Legacy Arena, que nao muda). Tres usos: o selo «N links» no destaque e nas
 * linhas, a fileira «Dos seus addons» com o que a agenda nao tem, e as linhas
 * depois dos canais em «Onde assistir». */
#include "jogos.h"
#include "addons.h"

#define GS_AD_ID      2300   /* cartoes da fileira */
#define GS_AD_MAX     24
#define GS_AD_COLS    4
#define GS_AD_Y       1052.0f
#define GS_AD_PASSO   322.0f
#define GS_LK_ID      2330   /* links em «Onde assistir» */
#define GS_LK_MAX     60
#define GS_LK_TODOS   2399   /* «Todos os N links» */
#define GS_LK_CURTA   3

typedef struct { char a[96], b[96]; uint64_t ma, mb; } GSLados;
static JgJogo *gs_jg;
static GSLados *gs_jg_l;
static int gs_jg_n, gs_jg_aberto;
static unsigned gs_jg_rev = 1, gs_jg_hash, gs_jg_versao;
static Uint32 gs_jg_lido, gs_jg_pedido;
static int gs_ad_ids[GS_AD_MAX], gs_ad_n;   /* indices em gs_jg */
static float gs_hub_dy, gs_hub_alvo;

/* As linhas do jogo em «Onde assistir». */
static JgLinha gs_lk[GS_LK_MAX];
static int gs_lk_n, gs_lk_buscando, gs_lk_jogo = -1, gs_lk_todos;
/* gs_lk_mexeu: a pessoa ja andou pela lista. gs_lk_espera: OK numa linha cujo link
 * esta sendo pedido de novo; abre quando ele voltar. */
static int gs_lk_mexeu, gs_lk_foco, gs_lk_espera;
static Uint32 gs_lk_lido;
static int gs_lk_pediu, gs_lk_entrada = -1, gs_lk_link = -1;
int g5ui_pediu_link(int *entrada, int *link) {
  if (!gs_lk_pediu) return 0;
  gs_lk_pediu = 0;
  *entrada = gs_lk_entrada; *link = gs_lk_link;
  return 1;
}

/* Um bit por palavra: dois lados sem bit em comum nao dividem palavra, e a
 * comparacao inteira (jogos_mesmo) so roda nos poucos que sobram. */
static uint64_t gs_ad_bits(const char *s) {
  uint64_t m = 0;
  while (*s) {
    unsigned h = 2166136261u; int k = 0;
    while (*s && *s != ' ') { h = (h ^ (unsigned char)*s++) * 16777619u; k++; }
    if (k >= 2) m |= (uint64_t)1 << ((h ^ (h >> 11)) & 63u);
    while (*s == ' ') s++;
  }
  return m;
}
static int gs_ad_mesmo(const GSLados *x, const GSLados *y) {
  if (!((x->ma & y->ma && x->mb & y->mb) || (x->ma & y->mb && x->mb & y->ma))) return 0;
  return jogos_mesmo(x->a, x->b, y->a, y->b);
}
static int gs_ad_lados_ev(const EspEvento *e, GSLados *l) {
  l->a[0] = l->b[0] = 0;
  if (e->nParticipantes == 2) {
    jogos_normalizar(e->participantes[0].nome, l->a, sizeof l->a);
    jogos_normalizar(e->participantes[1].nome, l->b, sizeof l->b);
  } else jogos_lados(e->nome, l->a, l->b, sizeof l->a);
  l->ma = gs_ad_bits(l->a); l->mb = gs_ad_bits(l->b);
  return l->a[0] && l->b[0];
}
static int gs_ad_esporte(const char *mod) {
  static const struct { const char *id; int e; } M[] = {
    {"soccer", JG_ESP_FUTEBOL}, {"football", JG_ESP_AMERICANO}, {"basketball", JG_ESP_BASQUETE},
    {"mma", JG_ESP_LUTA}, {"boxing", JG_ESP_LUTA}, {"racing", JG_ESP_MOTOR}, {"hockey", JG_ESP_HOQUEI},
    {"baseball", JG_ESP_BEISEBOL}, {"tennis", JG_ESP_TENIS}, {"cricket", JG_ESP_CRIQUETE}};
  for (size_t i = 0; i < sizeof M / sizeof *M; i++) if (!strcmp(M[i].id, mod)) return M[i].e;
  return JG_ESP_OUTRO;
}
/* O mesmo confronto noutro dia (ou noutro esporte da mesma escola) nao e o jogo. */
static int gs_ad_cabe(const JgJogo *j, const EspEvento *e) {
  int m = gs_ad_esporte(e->modalidade);
  if (m && j->esporte && m != j->esporte) return 0;
  if (j->inicio && e->inicio && llabs((long long)(j->inicio - e->inicio)) > 12 * 3600) return 0;
  return 1;
}

static void gs_ad_fechar(void) {
  free(gs_jg); free(gs_jg_l);
  gs_jg = NULL; gs_jg_l = NULL;
  gs_jg_n = gs_jg_aberto = gs_ad_n = gs_lk_n = gs_lk_pediu = 0;
  gs_lk_jogo = -1; gs_hub_dy = gs_hub_alvo = 0.0f; gs_jg_rev++;
}
/* Os jogos que a agenda nao tem. Com liga escolhida ou «Meus times» a pagina e
 * so daquilo, e a fileira sai; esporte e busca filtram a fileira tambem. */
static void gs_ad_extras(void) {
  static GSLados *ev; static const EspEvento **pe;
  int n = 0, max = 0, foco = focus >= GS_AD_ID && focus < GS_AD_ID + gs_ad_n ? gs_jg[gs_ad_ids[focus - GS_AD_ID]].id : -1;
  gs_ad_n = 0;
  if (gs_hub_league[0] || gs_so_meus_times) return;
  for (int k = 0; k < esportes_catalogo_n(); k++) max += esportes_catalogo_eventos_n(k);
  max += gs_n + esportes_favoritos_n();
  ev = malloc((size_t)(max + 1) * sizeof *ev); pe = malloc((size_t)(max + 1) * sizeof *pe);
  if (!ev || !pe) { free(ev); free(pe); return; }
  for (int k = 0; k < esportes_catalogo_n(); k++)
    for (int i = 0; i < esportes_catalogo_eventos_n(k) && n < max; i++) {
      const EspEvento *e = esportes_catalogo_evento(k, i);
      if (e && gs_ad_lados_ev(e, &ev[n])) pe[n++] = e;
    }
  for (int i = 0; i < gs_n && n < max; i++) if (gs_ad_lados_ev(&gs_games[i], &ev[n])) pe[n++] = &gs_games[i];
  for (int i = 0; i < esportes_favoritos_n() && n < max; i++) {
    const EspEvento *e = esportes_favoritos_evento(i);
    if (e && gs_ad_lados_ev(e, &ev[n])) pe[n++] = e;
  }
  int quer = gs_sport >= 0 ? gs_ad_esporte(esportes_modalidade(gs_sport)->id) : 0;
  time_t agora = time(NULL);
  for (int j = 0; j < gs_jg_n && gs_ad_n < GS_AD_MAX; j++) {
    const JgJogo *g = &gs_jg[j];
    int tem = 0;
    if (!gs_jg_l[j].a[0] || !gs_jg_l[j].b[0] || g->estado == JG_SEM_HORA || g->status == JG_ST_FIM) continue;
    if (g->estado == JG_AGENDADO && g->inicio && (g->inicio > agora + 24 * 3600 || g->inicio < agora - 6 * 3600)) continue;
    if (gs_sport >= 0 && (!quer || g->esporte != quer)) continue;
    if (query[0] && !gs_contains(g->titulo) && !gs_contains(g->liga)) continue;
    for (int i = 0; i < n && !tem; i++) tem = gs_ad_cabe(g, pe[i]) && gs_ad_mesmo(&gs_jg_l[j], &ev[i]);
    if (!tem) gs_ad_ids[gs_ad_n++] = j;
  }
  free(ev); free(pe); ev = NULL; pe = NULL;
  /* A lista muda de ordem enquanto os addons respondem: o foco segue o jogo. */
  if (foco >= 0) {
    int at = -1;
    for (int i = 0; i < gs_ad_n; i++) if (gs_jg[gs_ad_ids[i]].id == foco) at = i;
    if (at >= 0) focus = GS_AD_ID + at;
    else if (!gs_ad_n) focus = 2070;
    else if (focus >= GS_AD_ID + gs_ad_n) focus = GS_AD_ID + gs_ad_n - 1;
  }
}
static void gs_ad_passo(void) {
  Uint32 agora = SDL_GetTicks();
  static unsigned revEsp, chFiltro;
  int lidos = 0, total = 0, pronto;
  /* Perfil infantil: so a agenda e os canais liberados, sem link de addon. */
  if (rules.kids) { if (gs_jg_aberto) gs_ad_fechar(); return; }
  if (!gs_jg_aberto) {
    if (!addons_n()) return;
    if (!gs_jg) gs_jg = calloc(JG_MAX_JOGOS, sizeof *gs_jg);
    if (!gs_jg_l) gs_jg_l = calloc(JG_MAX_JOGOS, sizeof *gs_jg_l);
    if (!gs_jg || !gs_jg_l) return;
    gs_jg_aberto = 1; gs_jg_versao = addons_versao(); gs_jg_pedido = agora; gs_jg_lido = 0;
    jogos_abrir();
  }
  pronto = jogos_andamento(&lidos, &total);
  /* A folha aberta guarda o id do jogo: a releitura espera ela fechar. */
  if (pronto && strcmp(screen, "esportes-onde-assistir") &&
      (addons_versao() != gs_jg_versao || agora - gs_jg_pedido > 15u * 60000u)) {
    gs_jg_versao = addons_versao(); gs_jg_pedido = agora;
    jogos_abrir();
    return;   /* a lista antiga fica na tela ate a primeira resposta */
  }
  if (gs_jg_lido && agora - gs_jg_lido < (pronto ? 5000u : 1500u)) return;
  if (!pronto && !lidos) return;
  gs_jg_lido = agora ? agora : 1;
  int n = jogos_lista(gs_jg, JG_MAX_JOGOS);
  unsigned h = (unsigned)n * 31u + 7u;
  for (int i = 0; i < n; i++) h = (h ^ (unsigned)(gs_jg[i].id * 4 + gs_jg[i].estado)) * 16777619u + (unsigned)gs_jg[i].nEntradas;
  int mudou = h != gs_jg_hash || n != gs_jg_n;
  gs_jg_n = n;
  if (mudou) {
    gs_jg_hash = h; gs_jg_rev++;
    for (int i = 0; i < n; i++) {
      GSLados *l = &gs_jg_l[i];
      if (!jogos_lados(gs_jg[i].titulo, l->a, l->b, sizeof l->a)) l->a[0] = l->b[0] = 0;
      l->ma = gs_ad_bits(l->a); l->mb = gs_ad_bits(l->b);
    }
  }
  unsigned f = esportes_revisao() * 31u + (unsigned)gs_sport * 7u + (unsigned)gs_so_meus_times + (unsigned)gs_n * 131u;
  for (const char *s = query; *s; s++) f = (f ^ (unsigned char)*s) * 16777619u;
  for (const char *s = gs_hub_league; *s; s++) f = (f ^ (unsigned char)*s) * 16777619u;
  if ((mudou || revEsp != gs_jg_rev || f != chFiltro) && !strcmp(screen, "esportes-ligas")) {
    revEsp = gs_jg_rev; chFiltro = f;
    gs_ad_extras();
  }
}
/* O jogo dos addons para o evento da agenda; NULL = nenhum addon o tem. */
static const JgJogo *gs_ad_jogo(const EspEvento *e) {
  static struct { char ch[120]; unsigned rev; int id; } mem[48];
  static int prox;
  char ch[120];
  int k = -1;
  if (!gs_jg_n || !e || (e->estado != 0 && e->estado != 1)) return NULL;
  if (!strncmp(e->id, "addon:", 6)) {
    int id = atoi(e->id + 6);
    for (int i = 0; i < gs_jg_n; i++) if (gs_jg[i].id == id) return &gs_jg[i];
    return NULL;
  }
  snprintf(ch, sizeof ch, "%.19s|%.99s", e->modalidade, e->id);
  for (int i = 0; i < 48; i++) if (mem[i].rev == gs_jg_rev && !strcmp(mem[i].ch, ch)) { k = i; break; }
  if (k < 0) {
    GSLados l;
    k = prox; prox = (prox + 1) % 48;
    snprintf(mem[k].ch, sizeof mem[k].ch, "%s", ch);
    mem[k].rev = gs_jg_rev; mem[k].id = -1;
    if (gs_ad_lados_ev(e, &l))
      for (int i = 0; i < gs_jg_n; i++)
        if (gs_jg_l[i].a[0] && gs_ad_mesmo(&l, &gs_jg_l[i]) && gs_ad_cabe(&gs_jg[i], e)) { mem[k].id = gs_jg[i].id; break; }
  }
  if (mem[k].id >= 0) for (int i = 0; i < gs_jg_n; i++) if (gs_jg[i].id == mem[k].id) return &gs_jg[i];
  return NULL;
}
/* «4 links»; antes de os links serem pedidos, quantos addons tem o jogo. */
static const char *gs_ad_conta(const JgJogo *j, int completo, char *d, size_t n) {
  char ad[48];
  snprintf(ad, sizeof ad, i18n(j->nAddons == 1 ? "%d addon" : "%d addons"), j->nAddons);
  if (j->nLinks > 0) {
    char lk[48];
    snprintf(lk, sizeof lk, i18n(j->nLinks == 1 ? "%d link" : "%d links"), j->nLinks);
    snprintf(d, n, "%s%s%s", lk, completo ? " · " : "", completo ? ad : "");
  } else snprintf(d, n, "%s", ad);
  return d;
}
static int gs_ad_tem(const EspEvento *e, char *conta, size_t n) {
  const JgJogo *j = gs_ad_jogo(e);
  if (!j) return 0;
  gs_ad_conta(j, 0, conta, n);
  return 1;
}
/* Selo com a peca de quebra-cabeca; devolve a largura. */
static float gs_ad_selo(const EspEvento *e, float x, float y, int direita, unsigned tinta, unsigned fundo) {
  const JgJogo *j = gs_ad_jogo(e);
  char t[96];
  if (!j) return 0.0f;
  gs_ad_conta(j, 0, t, sizeof t);
  float w = gd_larg(GD_MIN, t) + 50.0f;
  if (direita) x -= w;
  gs_cor((GfxRect){x, y, w, 31.0f}, 15.5f, fundo, 1.0f);
  gd_icone("aj_puzzle", x + 12.0f, y + 6.5f, 18.0f, tinta);
  gd_tx(GD_MIN, t, tinta, x + 38.0f, y + 7.0f, w);
  return w;
}
/* The catalogue keeps ESPN's version for dark pages (the Premier League's is a
 * white line drawing). Here the logo sits on a small white tile: the coloured one. */
static const char *gs_liga_cor(const char *url) {
  static char u[600];
  const char *p = strstr(url, "/leaguelogos/") ? strstr(url, "/500-dark/") : NULL;
  if (!p) return url;
  snprintf(u, sizeof u, "%.*s/500/%s", (int)(p - url), url, p + 10);
  return u;
}
static const char *gs_liga_logo(const EspEvento *e) {
  for (int k = 0; k < esportes_catalogo_n(); k++) {
    const EspLiga *l = esportes_catalogo_liga(k);
    if (l && l->logo[0] && !strcmp(l->id, e->ligaId) && esportes_catalogo_modalidade(k) == gs_sport_id(e->modalidade)) return gs_liga_cor(l->logo);
  }
  return "";
}

/* --- A fileira «Dos seus addons» ----------------------------------------- */
static void gs_ad_nome(const char *t, char *a, char *b, size_t n) {
  /* Os lados como o addon escreveu (maiusculas e acentos), sem o que vem em
   * parenteses. O corte e o mesmo de jogos_lados. */
  static const char *const S[] = {" vs. ", " vs ", " VS ", " Vs ", " Vs. ", " v ", " @ "};
  a[0] = b[0] = 0;
  for (size_t i = 0; i < sizeof S / sizeof *S; i++) {
    const char *p = strstr(t, S[i]);
    if (!p) continue;
    snprintf(a, n, "%.*s", (int)(p - t), t);
    snprintf(b, n, "%s", p + strlen(S[i]));
    char *par = strstr(b, " (");
    if (par && par != b) *par = 0;
    return;
  }
  snprintf(a, n, "%s", t);
}
static unsigned gs_ad_cor(const char *time) {
  static const unsigned C[] = {0xA8182AFF, 0x1E3F96FF, 0x0F6B4AFF, 0xA04A12FF, 0x6B2A8CFF,
                               0x0E6C84FF, 0x9C2C66FF, 0x4B5563FF, 0x7A6410FF, 0x3B2F8CFF};
  return C[jogos_hash_nome(time) % (sizeof C / sizeof *C)];
}
static void gs_ad_cartao(int id, const JgJogo *j, GfxRect r) {
  char a[120], b[120], s[24], t[96];
  float f = gs_ff(id);
  gs_ad_nome(j->titulo, a, b, sizeof a);
  unsigned ca = gs_ad_cor(a), cb = gs_ad_cor(b);
  static const float pos[4] = {0.0f, 0.36f, 0.64f, 1.0f};
  const unsigned meio = GD_COM_ALFA(NV_C_HOME21_C_080B12, 255);
  const unsigned cor[4] = {ca, meio, meio, cb};
  gfx_degrade(r, 18.0f, 1, 4, pos, cor);
  gs_foco_foto(r, 18.0f, f);
  if (j->liga[0]) {
    float w = fminf(gd_larg(GD_MIN, j->liga), r.w - 48.0f);
    gd_tx(GD_MIN, j->liga, NV_C_TEXT_SECONDARY, r.x + (r.w - w) * 0.5f, r.y + 18.0f, r.w - 48.0f);
  }
  for (int l = 0; l < 2; l++) {
    float d = 92.0f, x = l ? r.x + r.w - 32.0f - d : r.x + 32.0f, y = r.y + (r.h - d) * 0.5f;
    gs_cor((GfxRect){x, y, d, d}, d * 0.5f, l ? cb : ca, 1.0f);
    gs_anel((GfxRect){x, y, d, d}, d * 0.5f, 2.0f, NV_C_GLASS_FG_45, 1.0f);
    jogos_iniciais(l ? b : a, s, sizeof s);
    gd_tx(GD_TITLE, s, NV_C_TEXT_PRIMARY, x + (d - gd_larg(GD_TITLE, s)) * 0.5f, y + (d - gd_caixa(GD_TITLE)) * 0.5f, d);
  }
  const char *q = j->estado == JG_AO_VIVO ? (j->statusTxt[0] ? j->statusTxt : i18n("Ao vivo")) : j->inicio ? gs_hora(j->inicio) : "–";
  float qw = fminf(gd_larg(GD_TITLE, q), r.w - 264.0f);
  gd_tx(GD_TITLE, q, NV_C_TEXT_PRIMARY, r.x + (r.w - qw) * 0.5f, r.y + (r.h - gd_caixa(GD_TITLE)) * 0.5f, r.w - 264.0f);
  gd_tx(GD_BODYL, j->titulo, NV_C_GLASS_FG, r.x, r.y + r.h + 14.0f, r.w);
  gd_tx(GD_CAP, gs_ad_conta(j, 1, t, sizeof t), NV_C_GLASS_MUT, r.x, r.y + r.h + 46.0f, r.w);
  ponteiro_alvo(r.x, r.y + gs_hub_dy, r.w, r.h + 72.0f, point_focus, point_activate, id, 0);
  gv_registra(id, r.x, r.y, r.w, r.h);
}
static void gs_ad_fileira(void) {
  if (!gs_ad_n) return;
  float cw = (GV_MW - 72.0f) / (float)GS_AD_COLS;
  const char *t = i18n("Dos seus addons");
  gd_tx(GD_TITLE, t, NV_C_GLASS_FG, GV_MX, GS_AD_Y, 700.0f);
  gd_tx(GD_BODYL, i18n("Jogos que a agenda acima não tem"), NV_C_GLASS_MUT, GV_MX + gd_larg(GD_TITLE, t) + 20.0f, GS_AD_Y + 5.0f, 900.0f);
  for (int i = 0; i < gs_ad_n; i++) {
    GfxRect r = {GV_MX + (float)(i % GS_AD_COLS) * (cw + 24.0f), GS_AD_Y + 50.0f + (float)(i / GS_AD_COLS) * GS_AD_PASSO, cw, 238.0f};
    float y = r.y + gs_hub_dy;
    /* Fora da tela so o retangulo do foco: as setas chegam la e a pagina rola. */
    if (y > NV_TELA_H || y + r.h + 72.0f < 90.0f) { gv_registra(GS_AD_ID + i, r.x, r.y, r.w, r.h); continue; }
    gs_ad_cartao(GS_AD_ID + i, &gs_jg[gs_ad_ids[i]], r);
  }
}
/* A pagina rola so quando o foco esta na fileira. */
static float gs_hub_rolar(void) {
  if (gv_reg && !gv_overlay()) {
    if (focus >= GS_AD_ID && focus < GS_AD_ID + gs_ad_n) gs_hub_alvo = -590.0f - fmaxf(0.0f, (float)((focus - GS_AD_ID) / GS_AD_COLS - 1)) * GS_AD_PASSO;
    else gs_hub_alvo = 0.0f;
  }
  if (gv_reduzir_movimento()) gs_hub_dy = gs_hub_alvo;
  else gs_hub_dy += (gs_hub_alvo - gs_hub_dy) * (1.0f - expf(-14.0f * gv_dt));
  if (fabsf(gs_hub_dy - gs_hub_alvo) < 0.5f) gs_hub_dy = gs_hub_alvo;
  return gs_hub_dy;
}
static void gs_watch_abrir(const EspEvento *ev, GfxRect previewRect);
static void gs_ad_abrir(int i) {
  static EspEvento e;
  const JgJogo *j;
  if (i < 0 || i >= gs_ad_n) return;
  j = &gs_jg[gs_ad_ids[i]];
  memset(&e, 0, sizeof e);
  snprintf(e.id, sizeof e.id, "addon:%d", j->id);
  snprintf(e.nome, sizeof e.nome, "%s", j->titulo);
  snprintf(e.liga, sizeof e.liga, "%s", j->liga);
  e.estado = j->estado == JG_AO_VIVO ? 1 : 0;
  e.inicio = j->inicio ? j->inicio : time(NULL);
  for (int m = 0; m < esportes_modalidades_n(); m++)
    if (j->esporte && gs_ad_esporte(esportes_modalidade(m)->id) == j->esporte) {
      snprintf(e.modalidade, sizeof e.modalidade, "%s", esportes_modalidade(m)->id);
      break;
    }
  gs_ad_nome(j->titulo, e.participantes[0].nome, e.participantes[1].nome, sizeof e.participantes[0].nome);
  if (e.participantes[1].nome[0]) {
    e.nParticipantes = 2;
    for (int p = 0; p < 2; p++) jogos_iniciais(e.participantes[p].nome, e.participantes[p].sigla, sizeof e.participantes[p].sigla);
  }
  gs_watch_abrir(&e, (GfxRect){852.0f, 208.0f, 1020.0f, 496.0f});
}

/* --- Os links em «Onde assistir» ------------------------------------------ */
static int gs_lk_mostra(void) { return gs_lk_todos || gs_lk_n <= GS_LK_CURTA + 1 ? gs_lk_n : GS_LK_CURTA; }
static void gs_lk_zerar(void) {
  gs_lk_jogo = -1; gs_lk_lido = 0;
  gs_lk_n = gs_lk_todos = gs_lk_buscando = gs_lk_mexeu = gs_lk_foco = gs_lk_espera = 0;
}
static int gs_lk_achar(const JgLinha *v, int n, const JgLinha *k) {
  for (int i = 0; i < n; i++) if (v[i].entrada == k->entrada && v[i].link == k->link) return i;
  return -1;
}
/* AS LINHAS NAO TROCAM DE LUGAR SOB O FOCO. Cada addon que responde entra na ordem
 * dos addons, acima do que ja estava na tela, e passada a validade todos os links
 * sao pedidos de novo: a linha em foco virava outra fonte e a lista sumia e voltava.
 * Agora a linha em foco fica onde esta; depois que a pessoa anda pela lista, todas
 * ficam e as novas entram embaixo; e a lista antiga fica ate a nova chegar. */
static void gs_lk_passo(void) {
  static JgLinha nov[JG_MAX_LINHAS], out[GS_LK_MAX];
  static int ord[GS_LK_MAX];
  char usado[GS_LK_MAX] = {0};
  Uint32 agora = SDL_GetTicks();
  const JgJogo *j;
  if (gs_lk_lido && agora - gs_lk_lido < 500u) return;
  gs_lk_lido = agora ? agora : 1;
  if (gs_lk_jogo < 0) { j = gs_ad_jogo(&gs_selected); if (!j) return; gs_lk_jogo = j->id; }
  jogos_links_pedir(gs_lk_jogo);
  if (gs_lk_todos || (gs_lk_foco && focus != gs_lk_foco && focus >= GS_LK_ID && focus <= GS_LK_TODOS)) gs_lk_mexeu = 1;
  int n = jogos_linhas(gs_lk_jogo, nov, JG_MAX_LINHAS), nf = 0, no = 0, busca = 0;
  int noFoco = focus >= GS_LK_ID && focus < GS_LK_ID + gs_lk_mostra(), slot = focus - GS_LK_ID;
  for (int passe = 0; passe < 2; passe++)   /* «outro jogo» vai para o fim */
    for (int i = 0; i < n; i++) {
      if (nov[i].tipo == JG_LINHA_BUSCANDO) { if (!passe) busca++; continue; }
      if (nov[i].tipo == JG_LINHA_LINK && !!nov[i].outro == passe && nf < GS_LK_MAX) ord[nf++] = i;
    }
  gs_lk_buscando = busca;
  if (gs_lk_espera && (!busca || jogos_link_assinatura(gs_lk_entrada, gs_lk_link))) { gs_lk_espera = 0; gs_lk_pediu = 1; }
  if (busca && nf < gs_lk_n) { gs_lk_foco = focus; return; }   /* pedidos de novo: a lista de antes fica */
  if (gs_lk_mexeu) {
    for (int i = 0; i < gs_lk_n; i++)
      for (int k = 0; k < nf; k++)
        if (!usado[k] && nov[ord[k]].entrada == gs_lk[i].entrada && nov[ord[k]].link == gs_lk[i].link) {
          usado[k] = 1; out[no++] = nov[ord[k]]; break;
        }
    for (int k = 0; k < nf; k++) if (!usado[k]) out[no++] = nov[ord[k]];
  } else {
    int fixo = -1;
    if (noFoco) for (int k = 0; k < nf; k++)
      if (nov[ord[k]].entrada == gs_lk[slot].entrada && nov[ord[k]].link == gs_lk[slot].link) fixo = k;
    for (int k = 0; k < nf; k++) {
      if (fixo >= 0 && no == slot) out[no++] = nov[ord[fixo]];
      if (k != fixo) out[no++] = nov[ord[k]];
    }
    if (fixo >= 0 && no < nf) out[no++] = nov[ord[fixo]];
  }
  int mostraAntes = noFoco ? gs_lk_achar(out, no, &gs_lk[slot]) : -1;
  memcpy(gs_lk, out, (size_t)no * sizeof *out);
  gs_lk_n = no;
  if (noFoco) {
    int mostra = gs_lk_mostra();
    if (mostraAntes >= 0 && mostraAntes < mostra) focus = GS_LK_ID + mostraAntes;
    else if (mostra && focus >= GS_LK_ID + mostra) focus = GS_LK_ID + mostra - 1;
    else if (!mostra) focus = gs_watch_n ? 2040 : 2049;
  } else if (focus == 2049 && !gs_watch_n && gs_lk_n) focus = GS_LK_ID;
  else if (focus == GS_LK_TODOS && gs_lk_mostra() == gs_lk_n) focus = gs_lk_n ? GS_LK_ID + gs_lk_n - 1 : 2040;
  gs_lk_foco = focus;
}
static int gs_lk_ativar(void) {
  if (focus == GS_LK_TODOS) { gs_lk_todos = 1; focus = GS_LK_ID + GS_LK_CURTA; return 1; }
  if (focus < GS_LK_ID || focus >= GS_LK_ID + gs_lk_mostra()) return 0;
  const JgLinha *l = &gs_lk[focus - GS_LK_ID];
  gs_lk_entrada = l->entrada; gs_lk_link = l->link;
  gs_lk_espera = gs_lk_buscando && !jogos_link_assinatura(l->entrada, l->link);
  gs_lk_pediu = !gs_lk_espera;
  return 1;
}
