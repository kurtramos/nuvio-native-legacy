// As respostas de canallista_amostra.h. Incluido DEPOIS de canallista.c.
static int amFav[48], amFixo[48], amBloq = 6, amNLances = 12, amOculto, amLiberou;
static char amIds[48][16], amNomes[48][40];
static const char *const amN[12] = { "Canal Serra", "TV Central", "Rede Norte", "TV Planalto", "Canal Litoral", "Notícias 24h",
  "Esporte Total", "Cine Clássico", "Infantil Mix", "Música Viva", "Documentário", "TV Assembleia" };
static const char *const amP[12] = { "Jornal da Serra", "Sem Fronteiras", "Roda de Conversa", "Cinema em Casa", "Tarde na Praia", "Edição das Seis",
  "Futebol ao vivo: final do campeonato regional", "O Grande Roubo", "Desenhos da Manhã", "Clipes", "A Vida nos Oceanos", "Sessão Plenária" };
unsigned am_revisao(void) { return 1; }
int am_total(void) { return 48; }
int am_categorias(int *o, int max) { int i; for (i = 0; i < 5 && i < max; i++) o[i] = i; return i; }
const char *am_categoria_nome(int c) { static const char *const G[5] = { "Abertos", "Esportes", "Filmes", "Infantil", "Notícias do Brasil e do mundo" }; return G[c]; }
int am_canais(int c, int *o, int max) {
  int i, n = 0;
  for (i = 0; i < 48 && n < max; i++) if (c == GUIA_LISTA_TODOS || (c == GUIA_LISTA_FAVORITOS ? amFav[i] : i / 10 == c)) o[n++] = i;
  return n;
}
int am_canal(int i, GuiaListaCanal *o) {
  if (i < 0 || i >= 48) return 0;
  if (!amIds[i][0]) { snprintf(amIds[i], sizeof amIds[i], "m3u:f%d", i); snprintf(amNomes[i], sizeof amNomes[i], i < 12 ? "%s" : "%s %d", amN[i % 12], i / 12 + 1); }
  memset(o, 0, sizeof *o);
  o->id = amIds[i]; o->nome = amNomes[i]; o->base = ""; o->logo = ""; o->numero = 131 + i; o->favorito = amFav[i]; o->bloqueado = i == amBloq && !amLiberou;
  return 1;
}
int am_item(int i, CatItem *it) { memset(it, 0, sizeof *it); GuiaListaCanal c;
  if (!am_canal(i, &c)) return 0;
  snprintf(it->tipo, sizeof it->tipo, "channel"); snprintf(it->imdb, sizeof it->imdb, "%s", c.id); snprintf(it->titulo, sizeof it->titulo, "%s", c.nome);
  return 1;
}
static int amIdx(const char *id) { return atoi(id + 5); }
static time_t amMeiaHora(void) { return (time(NULL) / 1800) * 1800; }
int am_agora(const char *id, time_t t, EpgProg *p) {
  int i = amIdx(id); (void)t;
  if (i % 7 == 5) return 0;
  memset(p, 0, sizeof *p); p->titulo = amP[i % 12]; p->ini = amMeiaHora() - 1800; p->fim = p->ini + 5400;
  return 1;
}
int am_proximo(const char *id, time_t t, int n, EpgProg *p) { int r = am_agora(id, t, p); (void)n; if (r) { p->titulo = amP[(amIdx(id) + 3) % 12]; p->ini = p->fim; p->fim += 5400; } return r; }
int am_recentes(int *o, int max) { static const int R[5] = { 1, 9, 6, 14, 27 }; int i; for (i = 0; i < 5 && i < max; i++) o[i] = R[i]; return i; }
int am_rec_fixo(const char *id) { return amFixo[amIdx(id)]; }
int am_rec_fixar(const char *id, int l) { amFixo[amIdx(id)] = l; return 1; }
void am_rec_tirar(const char *id) { (void)id; }
time_t am_rec_quando(const char *id) { return time(NULL) - 60 * (amIdx(id) + 1); }
void am_favorito(const char *id) { amFav[amIdx(id)] ^= 1; }
const char *am_grupo_id(const char *id) { return id; }
const char *am_origem(void) { return ""; }
int am_item_do_canal(const char *id, const char *n, const char *b, CatItem *it) { (void)n; (void)b; return am_item(amIdx(id), it); }
void am_visto(const char *id) { (void)id; }
int am_da_volta(const char *id, int d) { (void)id; (void)d; return 0; }
int am_esporte(const char *a, const char *b) { (void)a; (void)b; return 0; }
int am_m3u(const char *id, char *u, size_t nu, char *a, size_t na, char *r, size_t nr) { (void)id; (void)u; (void)nu; (void)a; (void)na; (void)r; (void)nr; return 0; }
void am_liberar(const char *id, const char *b, int s) { (void)id; (void)b; (void)s; amLiberou++; }
const char *am_id(void) { return "m3u:f3"; }
const char *am_titulo(void) { return "TV Planalto"; }
int am_aberto(void) { return 1; }
int am_zero(void) { return 0; }
int am_zero2(void) { return 0; }
int am_zero3(void) { return 0; }
int am_zero4(void) { return 0; }
int am_zero5(void) { return 0; }
int am_limpo(void) { return 1; }
void am_abriu(void) {}
int am_janela(void) { return 0; }
int am_rever(int s) { (void)s; return 0; }
int am_pin(int p, const char *s) { (void)p; return !strcmp(s, "1234"); }
// --- o jogo
void am_esp_abrir(void) {}
void am_esp_passo(void) {}
unsigned am_esp_revisao(void) { return 1; }
int am_esp_zero(void) { return 0; }
int am_esp_zero2(void) { return 0; }
int am_esp_zero3(void) { return 0; }
int am_esp_zero4(void) { return 0; }
int am_esp_zero5(void) { return 0; }
int am_esp_zero6(void) { return 0; }
int am_esp_zero7(void) { return 0; }
int am_esp_zero8(void) { return 0; }
int am_esp_zeroi(int i) { (void)i; return 0; }
const EspEvento *am_esp_nada(int i) { (void)i; return NULL; }
const EspEvento *am_esp_nada2(int i, int j) { (void)i; (void)j; return NULL; }
const EspLiga *am_esp_liga(int i) { (void)i; return NULL; }
void am_esp_iniciar(int a, int b) { (void)a; (void)b; }
void am_esp_pedir(int a) { (void)a; }
void am_esp_pedir_ev(int m, const EspLiga *l, int a) { (void)m; (void)l; (void)a; }
void am_esp_pedir_cl(int m, const EspLiga *l) { (void)m; (void)l; }
void am_esp_pedir_es(int m, const EspLiga *l, const char *e) { (void)m; (void)l; (void)e; }
int am_esp_fav(const EspEvento *e, int p) { (void)e; (void)p; return 0; }
int am_esp_segue(const EspEvento *e) { (void)e; return 0; }
int am_spoiler(void) { return amOculto; }
static const char *const amT[10] = { "Aurora", "Porto Azul", "Serrano", "União do Vale", "Estrela", "Litoral FC", "Ferroviário", "Atlético Central", "Montanha", "Guarani do Sul" };
int am_cl_n(void) { return 10; }
const EspClassif *am_cl(int i) {
  static EspClassif c[10];
  EspClassif *q = &c[i];
  snprintf(q->id, sizeof q->id, "t%d", i); snprintf(q->nome, sizeof q->nome, "%s", amT[i]); snprintf(q->sigla, sizeof q->sigla, "%.3s", amT[i]);
  q->pos = i + 1; q->jogos = 24; q->vitorias = 16 - i; q->derrotas = i; q->pontos = 52 - 3 * i; q->saldo = 21 - 4 * i;
  return q;
}
int am_es_n(void) { return 9; }
const EspEstatistica *am_es(int i) {
  static const EspEstatistica E[9] = { { "", "58", "42", "possessionPct" }, { "", "14", "9", "totalShots" }, { "", "6", "3", "shotsOnTarget" }, { "", "7", "4", "wonCorners" },
    { "", "11", "15", "foulsCommitted" }, { "", "87", "81", "passPct" }, { "", "2", "3", "yellowCards" }, { "", "1", "4", "offsides" }, { "", "21", "18", "assists" } };
  return &E[i];
}
int am_la_n(void) { return amNLances; }
const EspLance *am_la(int i) {
  static EspLance l[ESP_MAX_LANCES];
  EspLance *q = &l[i];
  int gol = i % 4 == 1;
  snprintf(q->tempo, sizeof q->tempo, "%d'", 4 + i * 6); snprintf(q->titulo, sizeof q->titulo, "%s", gol ? "Gol" : i % 3 ? "Cartão amarelo" : "Substituição");
  snprintf(q->texto, sizeof q->texto, "%s", gol ? "Gol do Aurora, de cabeça, depois do escanteio pela direita." : "Falta no meio-campo.");
  snprintf(q->tipo, sizeof q->tipo, "%s", gol ? "goal" : i % 3 ? "yellow-card" : "substitution"); q->gol = gol; q->hora = time(NULL) - 3600 + i * 200;
  return q;
}
static void amEvento(EspEvento *e, int a, int b, const char *pa, const char *pb, const char *min) {
  memset(e, 0, sizeof *e);
  snprintf(e->id, sizeof e->id, "j%d-%d", a, b); snprintf(e->liga, sizeof e->liga, "Copa da Serra"); snprintf(e->ligaId, sizeof e->ligaId, "copa.1");
  snprintf(e->modalidade, sizeof e->modalidade, "soccer"); snprintf(e->detalhe, sizeof e->detalhe, "%s", min);
  e->estado = 1; e->nParticipantes = 2; e->inicio = time(NULL) - 3600;
  snprintf(e->participantes[0].id, 80, "t%d", a); snprintf(e->participantes[0].nome, 120, "%s", amT[a]); snprintf(e->participantes[0].sigla, 20, "%.3s", amT[a]); snprintf(e->participantes[0].pontos, 32, "%s", pa);
  snprintf(e->participantes[1].id, 80, "t%d", b); snprintf(e->participantes[1].nome, 120, "%s", amT[b]); snprintf(e->participantes[1].sigla, 20, "%.3s", amT[b]); snprintf(e->participantes[1].pontos, 32, "%s", pb);
}
// Abre a folha do jogo na aba `aba`, com 7 outros jogos (5 em canais da pessoa).
static void amJogo(int aba) {
  static const char *const M[7] = { "12'", "67'", "38'", "Intervalo", "81'", "5'", "90'+2" };
  int i;
  amEvento(&jgEv, 0, 1, "2", "1", "72'"); jgTem = 1; jgMod = 0;
  snprintf(jgCanal, sizeof jgCanal, "%s", am_id()); guardarOrigem();
  for (i = 0; i < 7; i++) { amEvento(&jgOutro[i], 2 + i, 3 + (i + 3) % 6, i % 2 ? "1" : "0", i % 3 ? "0" : "2", M[i]); jgOutroCanal[i] = i < 5 ? 14 + i : -1; }
  jgNOutros = 7; jgCursor = -1; jgAba = aba; jgFoco = -1; jgTopo = 0; jgSoGols = 0; jgLances();
  modoIr(M_JOGO); vis = 1.0f;
}
