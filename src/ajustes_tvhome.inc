// PERFIS NA TELA INICIAL DO ANDROID TV (Esta TV): quais aparecem.
//
// "So o perfil em uso" (o de sempre) ou "Perfis que eu escolher". A lista mora
// em tv-home-perfis.txt, desta TV e desta conta: outra conta comeca vazia. Um
// perfil com PIN so conta quando o PIN foi dado ao marcar; se ganhar um PIN
// depois, some ate alguem marcar de novo. Perfil infantil nunca.
// Sem lista gravada vale "So o perfil em uso".
#define TVP_ARQ "tv-home-perfis.txt"
static struct { int lido, tem; unsigned long long conta; unsigned char est[CONTA_PERFIL_MAX + 1]; } tvp;   // est: 0 nao, 1 marcado, 2 com o PIN dado
static unsigned long long tvpConta(void) {
  unsigned long long h = 1469598103934665603ull;
  const char *u = sessao_usuario();
  for (; u && *u; u++) { h ^= (unsigned char)*u; h *= 1099511628211ull; }
  return h;
}
static void tvpLer(void) {
  unsigned long long conta = tvpConta(), dono = 0;
  char *t, *l;
  if (tvp.lido && tvp.conta == conta) return;
  memset(&tvp, 0, sizeof tvp);
  tvp.lido = 1; tvp.conta = conta;
  t = dados_ler(TVP_ARQ);
  if (!t) return;
  if (sscanf(t, "conta %llx", &dono) == 1 && dono == conta) {
    tvp.tem = 1;
    for (l = strchr(t, '\n'); l; l = strchr(l + 1, '\n')) {
      int i, e;
      if (sscanf(l + 1, "%d %d", &i, &e) == 2 && i >= 1 && i <= CONTA_PERFIL_MAX && (e == 1 || e == 2)) tvp.est[i] = (unsigned char)e;
    }
  }
  free(t);
}
static int tvpGravar(const unsigned char est[CONTA_PERFIL_MAX + 1]) {
  char b[256];
  int n;
  tvpLer();
  n = snprintf(b, sizeof b, "conta %llx\n", tvp.conta);
  for (int i = 1; i <= CONTA_PERFIL_MAX; i++) if (est[i]) n += snprintf(b + n, sizeof b - (size_t)n, "%d %d\n", i, est[i]);
  if (!dados_gravar(TVP_ARQ, b)) return 0;
  memcpy(tvp.est, est, sizeof tvp.est);
  tvp.tem = 1;
  return 1;
}
static int tvpComPin(const ContaPerfil *p) { return p->temPin || admin_perfil_pin_definido(p->indice); }
int ajustes_tv_home_escolhidos(void) { tvpLer(); return valor[AJ_TV_HOME_QUEM] == 1 && tvp.tem; }
int ajustes_tv_home_nome(void) { return valor[AJ_TV_HOME_NOME] == 0; }
int ajustes_tv_home_perfil(int indice) {
  tvpLer();
  for (int i = 0; i < perfis_n(); i++) {
    const ContaPerfil *p = perfis_item(i);
    if (!p || p->indice != indice || indice < 1 || indice > CONTA_PERFIL_MAX) continue;
    return !perfil_infantil(indice) && tvp.est[indice] >= (tvpComPin(p) ? 2 : 1);
  }
  return 0;
}
// O seletor: a lista de marcar das categorias do guia (uxCategorias), uma linha por perfil.
static int uxTvpIdx[CONTA_PERFIL_MAX];
static unsigned char uxTvpPin[CONTA_PERFIL_MAX];   // o PIN ja foi dado nesta lista
static int tvpAbrir(void) {
  int n = 0;
  tvpLer();
  uxCategorias = calloc(CONTA_PERFIL_MAX, sizeof *uxCategorias);
  uxCategoriasAbertura = calloc(CONTA_PERFIL_MAX, 1);
  if (!uxCategorias || !uxCategoriasAbertura) return 0;
  for (int i = 0; i < perfis_n() && n < CONTA_PERFIL_MAX; i++) {
    const ContaPerfil *p = perfis_item(i);
    if (!p || p->indice < 1 || p->indice > CONTA_PERFIL_MAX || perfil_infantil(p->indice)) continue;
    int pin = perfis_acesso_protegido(p) || tvpComPin(p);
    snprintf(uxCategorias[n].nome, sizeof uxCategorias[n].nome, "%s", p->nome);
    snprintf(uxCategorias[n].conta, sizeof uxCategorias[n].conta, "%s",
             i18n(pin ? "O PIN dele é pedido antes de ligar" : p->indice == perfis_ativo() ? "Em uso" : "Perfil"));
    uxTvpIdx[n] = p->indice;
    // Entrar num perfil com PIN ja pediu o PIN dele.
    uxTvpPin[n] = tvp.est[p->indice] == 2 || p->indice == perfis_ativo();
    uxCategoriasAbertura[n] = (unsigned char)ajustes_tv_home_perfil(p->indice);
    uxCategorias[n].oculta = uxCategoriasAbertura[n];
    n++;
  }
  uxNCategorias = n;
  return n > 0;
}
// 1 = pode marcar ja; 0 = o PIN foi pedido (tvpPedirPin) e a marca vem depois.
static int tvpPodeMarcar(int i) {
  for (int k = 0; k < perfis_n(); k++) {
    const ContaPerfil *p = perfis_item(k);
    if (p && p->indice == uxTvpIdx[i]) return uxTvpPin[i] || !(perfis_acesso_protegido(p) || tvpComPin(p));
  }
  return 0;
}
static int tvpAplicar(void) {
  unsigned char est[CONTA_PERFIL_MAX + 1] = {0};
  for (int i = 0; i < uxNCategorias; i++) if (uxCategorias[i].oculta) est[uxTvpIdx[i]] = uxTvpPin[i] ? 2 : 1;
  return tvpGravar(est);
}
