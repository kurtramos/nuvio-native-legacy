// DE QUEM E A LISTA DE FONTES (tests/canal_lista.sh). Um filme com a pagina aberta, um canal por
// cima, Voltar, e entao Play ou Fontes no filme. A busca, o carimbo e as regras sao os de src/;
// aqui ficam a rede, os add-ons, o player e a tela.
#include <assert.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "memtemp.h"

typedef uint32_t Uint32;
typedef int fio_t, trava_t;
#define pthread_t fio_t
#define pthread_mutex_t trava_t
#undef PTHREAD_MUTEX_INITIALIZER
#define PTHREAD_MUTEX_INITIALIZER 0
#define pthread_mutex_lock(m) ((void)(m))
#define pthread_mutex_unlock(m) ((void)(m))
#define NV_ADDON_URL_MAX 64
#define ADD_MAX 40
#define FONTEFALHA_CHAVE 24
#define NV_MEDIA_URL_MAX 256
#define NV_LINK_VALIDO_MS 60000
#define PROXYTS_PREFIXO "proxyts:"
typedef enum { ADD_PARADO, ADD_BUSCANDO, ADD_PRONTO, ADD_VAZIO } AddEstado;
typedef struct { char url[NV_MEDIA_URL_MAX], cabecalhos[900], rotulo[200], descricao[64], provedor[32], de[64]; char canalVariante[80]; int mp4, fileIdx, altura; unsigned long long badges; } Stream;
typedef struct { char imdb[64], tipo[16], titulo[64], origem[16], meta[64]; } CatItem;
typedef struct { char id[64], nome[64]; int altura; } GuiaVariante;
typedef struct { uint64_t sessao; int perfil; unsigned addons, geracao; char conta[8]; } FontecacheEscopo;
typedef struct { int valido; } Resumo;
static Resumo resumo;
static struct { char nome[16]; } addon[ADD_MAX];
static int nAddon = 2;
enum { FC_NADA, FC_ACERTO, FC_EM_CURSO };
enum { JF_FONTES_PENDENTE, JF_FONTES_PRONTO };
static Uint32 agora = 1000;
static Uint32 SDL_GetTicks(void) { return agora; }
#define printf(...) ((void)(sizeof(snprintf(NULL, 0, __VA_ARGS__))))

// --- a lista da tela: so o vetor e dublado, o dono dela e o de streams.c -------------------------
static char alvoPedido[64], alvoLista[64];
static Stream lista[64];
static int n;
static Uint32 recebidaEm;
#define i18n(x) (x)
#define audioext_alvo(x) ((void)0)
static int filtroRevelado, incompatRevelada, incompatLiberadas;
static _Atomic unsigned folhaRevisao;
static void scanInvalidar(void) {}
#include "lista.inc"
static void stream_definir_lista(const Stream *l, int q) { n = 0; for (int i = 0; i < q; i++) lista[n++] = l[i]; recebidaEm = agora; CARIMBO }
static void stream_definir_lista_idade(const Stream *l, int q, Uint32 ms) { (void)ms; stream_definir_lista(l, q); }
static void stream_lista_acrescentar(const Stream *l, int q, int ordem) { (void)ordem; for (int i = 0; i < q; i++) lista[n++] = l[i]; }
static void stream_invalidar(const char *p) { (void)p; stream_definir_lista(NULL, 0); alvoLista[0] = 0; }
static int stream_n(void) { return n; }
static Uint32 stream_idade_ms(void) { return agora - recebidaEm; }
static void stream_filtro_tipo(const char *t) { (void)t; }
static void stream_folha_canal(int c) { (void)c; }
static int folhas;
static void stream_folha_abrir(void) {   // a regra do dono na abertura da folha (streams.c)
  folhas++;
  if (alvoPedido[0] && n > 0 && !stream_lista_do_alvo(alvoPedido)) stream_invalidar("source sheet target changed");
}

// --- o que a busca chama e aqui nao conta --------------------------------------------------------
void addons_buscar(const char *imdb, const char *tipo);
void addons_buscar_renovar(const char *imdb, const char *tipo);
static uint64_t nv_perfil_sessao_ler(void) { return 1; }
static int nv_perfil_sessao_atual(uint64_t s) { return s == 1; }
static void addons_capturar_escopo(FontecacheEscopo *e) { memset(e, 0, sizeof *e); e->sessao = 1; }
static unsigned addons_versao(void) { return 0; }
static int addons_busca_incompleta(void) { return 0; }
static int addons_origem_extra_ativa(void) { return 0; }
static void resumoDaLista(Resumo *r) { (void)r; }
static unsigned long long badges_detectar(const char *t) { (void)t; return 0; }
static int servidores_fontes_colher(const char *id, Stream **l, int *q) { (void)id; (void)l; (void)q; return JF_FONTES_PENDENTE; }
static int servidores_fontes_pedir(const char *id) { (void)id; return 1; }
static int jfid_e(const char *id) { return !strncmp(id, "jf:", 3); }
static int id_youtube(const char *id) { return !strncmp(id, "yt:", 3); }
static int nv_tipo_canal(const char *t) { return t && (!strcmp(t, "channel") || !strcmp(t, "tv")); }
static int arm_id_conhecido(const char *id) { (void)id; return 1; }
static int idbase_e_imdb(const char *s) { return !strncmp(s, "tt", 2); }
static int idbase_tem_episodio(const char *s) { return strchr(s, ':') != NULL; }
static void idbase_episodio(const char *s, int *t, int *e) { (void)s; *t = *e = 0; }
static void ondever_pedir(const char *i, int s, int f) { (void)i; (void)s; (void)f; }
static void debrid_nova_busca(void) {}
static void debrid_definir_episodio(int t, int e) { (void)t; (void)e; }
static void fontecache_ceder(void) {}
#define nv_perfil_fonte_atual(s) ((void)(s), 1)
#define nv_perfil_fonte_mesma(a, b) ((a) == (b))
#define fontecache_canal_pegar(...) FC_NADA
static void fontecache_sair_guia(void) {}
static void invalidarResumo(void) {}
static void guia_marcar_origem_no_ar(const char *i, const char *b) { (void)i; (void)b; }
static void fontecache_avancar(void) {}
static int fontecache_pegar(const char *i, const char *t, Stream **l, int *q) { (void)i; (void)t; (void)l; (void)q; return FC_NADA; }
static int fontecache_vod_pegar(const char *i, const char *t, const char *b, FontecacheEscopo *e, Stream **l, int *q, Uint32 *m) {
  (void)i; (void)t; (void)b; (void)e; (void)l; (void)q; (void)m; return FC_NADA; }
static void fontecache_vod_apagar(const char *i, const char *t, const char *b, FontecacheEscopo *e) { (void)i; (void)t; (void)b; (void)e; }
static void fontecache_vod_guardar(const char *i, const char *t, const char *b, FontecacheEscopo *e, Stream *l, int q, Uint32 m) {
  (void)i; (void)t; (void)b; (void)e; (void)l; (void)q; (void)m; }

// --- o fio da busca: anda quando a cena manda ------------------------------------------------------
static void *pedidoNoFio;
static int buscas;
static void *buscar(void *u) { return u; }
static int criarFio(fio_t *t, void *a, void *(*f)(void *), void *u) { (void)a; (void)f; assert(!pedidoNoFio); *t = 1; pedidoNoFio = u; buscas++; return 0; }
#define pthread_create criarFio
#define pthread_join(t, r) ((void)(t))
// 2.1: os servidores pessoais, as sondas dos add-ons e a revelacao da folha ficam de fora.
static void addonmodo_nova_busca(void) {}
static void addons_sondar_manifestos(void) {}
static int servidores_tem(const char *a, const char *b) { (void)a; (void)b; return 0; }
static void servidores_rotular(Stream *l, int q) { (void)l; (void)q; }
#include "busca.inc"
// A faixa da lista de canais e a previa do Guia: nenhuma aberta aqui.
static int canallista_aberta(void) { return 0; }
static void canallista_faixa(void) {}
static int player_mini_no_guia_ativo(void) { return 0; }

// --- o player, o guia e a pagina ---------------------------------------------------------------------
enum { FILME, OUTRO, SERIE, CANAL_M3U, CANAL_XT, CANAL_PORTAL, CANAL_ADDON, N_ITENS };
static CatItem itens[N_ITENS] = {
  { "ttA", "movie", "Film A", "" }, { "ttB", "movie", "Film B", "" }, { "ttS", "series", "Show", "" },
  { "m3ug:1", "channel", "M3U channel", "" }, { "xt:1", "channel", "Xtream channel", "" },
  { "stk:1", "channel", "Portal channel", "" }, { "ch:1", "tv", "Add-on channel", "" } };
static int noPlayer = -1, ehDeCanal, naPagina, epPagina = 1, pediuFontes, pediuEp;
static int aguardandoFonte, canalFonteIdx, canalViaProxy, stalkerTentativas, stalkerRenovando, folhaTocarT, folhaTocarE;
static char ultCanalId[80], ultCanalNome[140], ultCanalBase[600], atualCanalBase[600];
static struct { int tipo; } esperaCat;
enum { EC_NADA, EC_CANAL };
static const CatItem *cat_item(int i) { return i >= 0 && i < N_ITENS ? &itens[i] : NULL; }
static int cat_n(void) { return N_ITENS; }
static int cat_indice_por_imdb(const char *s) { for (int i = 0; i < N_ITENS; i++) if (!strcmp(itens[i].imdb, s)) return i; return -1; }
static int cat_acrescentar(const CatItem *c) { (void)c; return -1; }
static void cat_id_stream(int i, int t, int e, char *d, unsigned m) { snprintf(d, m, "%s:%d:%d", itens[i].imdb, t, e); }
static int player_aberto(void) { return noPlayer >= 0; }
static int player_retido(void) { return 0; }
static void player_encerrar(void) { noPlayer = -1; ehDeCanal = 0; }
static void player_abrir(int i, const char *u) { (void)u; noPlayer = i; ehDeCanal = 0; }
static void player_marcar_canal(const CatItem *i) { (void)i; ehDeCanal = 1; }
static const char *player_id_canal(void) { return ehDeCanal ? itens[noPlayer].imdb : ""; }
static const char *player_titulo_canal(void) { return ""; }
static int player_indice(void) { return noPlayer; }
static void player_episodio_atual(int *t, int *e) { *t = noPlayer == SERIE ? 1 : -1; *e = noPlayer == SERIE ? epPagina : -1; }
static const char *guia_canal_origem(void) { return "addon"; }
static const char *guia_canal_tipo(void) { return "tv"; }
static void esperarCatalogo(int a, const CatItem *b, int c, int d) { (void)a; (void)b; (void)c; (void)d; }
static void limparFonteVOD(void) {}
static void diagnostico_cancelar_vazao(void) {}
static unsigned novaGeracaoFonte(void) { return 1; }
static void limparFontePendente(void) {}
static void stream_rodizio_parar(void) {}
static void marco(const char *s) { (void)s; }
static int stalker_e_id(const char *s) { return !strncmp(s, "stk:", 4); }
static int xtream_e_id(const char *s) { return !strncmp(s, "xt:", 3); }
static int m3u_e_id(const char *s) { (void)s; return 0; }
static int guia_e_m3u(const char *s) { return !strncmp(s, "m3ug:", 5); }
static void m3u_cabecalhos(const char *i, char *d, size_t m) { (void)i; if (m) d[0] = 0; }
static int guia_m3u_canal(const char *i, char *u, size_t a, char *b, size_t c, char *d, size_t e) {
  (void)i; (void)c; (void)e; snprintf(u, a, "http://iptv.invalid/channel.m3u8"); b[0] = d[0] = 0; return 1; }
static int xtream_formatos_canal(const char *i, const char *e[2]) { (void)i; e[0] = "m3u8"; e[1] = "ts"; return 2; }
static int nv_res_opcao_altura(int o) { (void)o; return 0; }
static int ajustes_livetv_resolucao(void) { return 0; }
static int gravado;   // 1 = o canal Xtream abre um programa gravado (catch-up)
static int guia_catchup_consumir(const char *i, char *u, size_t a, char *t, size_t b) {
  (void)i; (void)b; if (!gravado) return 0; gravado = 0; snprintf(u, a, "http://iptv.invalid/catchup.ts"); t[0] = 0; return 1; }
static const char *guia_catchup_cabecalhos(void) { return ""; }
static int guia_variantes(const char *i, GuiaVariante *v, int m) { (void)i; (void)v; (void)m; return 0; }
static int nv_res_preferida(int a, int b) { (void)a; (void)b; return 1; }
static int xtream_url_formato(const char *i, const char *e, char *u, size_t m) { snprintf(u, m, "http://iptv.invalid/%s.%s", i, e); return 1; }
static int xtream_conexoes_limitadas(void) { return 0; }
static int guia_proxy_do_canal(const char *i, int a) { (void)i; (void)a; return 0; }
static int ajustes_livetv_proxy(void) { return 0; }
static int proxyts_disponivel(void) { return 0; }
static void origemFontes(const CatItem *c) { (void)c; addons_definir_origem(""); }
static int buscaEsperaOrigem(const CatItem *c, const char *a, int r) { (void)c; (void)a; (void)r; return 0; }
static int detail_indice(void) { return naPagina; }
static int detail_pediu_fontes(void) { int p = pediuFontes; pediuFontes = 0; return p; }
static int detail_pediu_fontes_ep(int *t, int *e) { int p = pediuEp; *t = 1; *e = pediuEp; pediuEp = 0; return p > 0; }
static void gravarFolhaTocar(int t, int e, int tem) { folhaTocarT = tem ? t : 0; folhaTocarE = tem ? e : 0; }
static void idDoAlvo(const CatItem *c, char *d, size_t m) {
  if (!strcmp(c->tipo, "series")) snprintf(d, m, "%s:1:%d", c->imdb, epPagina); else snprintf(d, m, "%s", c->imdb); }
enum { AVISO_PREVIA, FJOB_VARIANTES };
static int canalTentativas, canalPlanoN, canalPlanoIdx, canalMemorizado, fonteEscolhida;
static unsigned fontePedidoGeracao;
static int ajustes_livetv_agrupar(void) { return 0; }
static int ajustes_timeshift_local(void) { return 0; }
static int appLiveTvPermitida(void) { return 1; }
static const char *appLiveTvMotivo(void) { return ""; }
static void glem_aviso_curto(const char *t) { (void)t; }
static int g5ui_check_channel(const CatItem *c) { (void)c; return 1; }
static int guia_tem_variantes(const char *id) { (void)id; return 0; }
static void ilha_retirar(int a) { (void)a; }
static void inicioSessaoSoltar(const char *a) { (void)a; }
static int nv_res_do_texto(const char *t) { (void)t; return 0; }
static int pedirFonteJob(int j, unsigned g, const char *id, int x) { (void)j; (void)g; (void)id; (void)x; return -1; }
static void player_modo_canal_tentativa(int m) { (void)m; }
static int rotahost_rota(const char *u) { (void)u; return -1; }
static void senseCancelarConserto(void) {}
static void servidores_dica(const char *a, const char *b, int c) { (void)a; (void)b; (void)c; }
static int srvidx_ano_de(const char *t) { (void)t; return 0; }
#include "app.inc"
#undef printf

// --- as cenas ------------------------------------------------------------------------------------------
// Um add-on respondeu `q` links do titulo que o fio esta buscando (sem busca, ninguem responde).
static void responde(int q) {
  PedidoBusca *p = pedidoNoFio;
  Stream *l;
  if (!p) return;
  l = calloc((size_t)q, sizeof *l);
  for (int i = 0; i < q; i++) { snprintf(l[i].de, sizeof l[i].de, "%s", p->id); snprintf(l[i].url, sizeof l[i].url, "https://addon.invalid/%s/%d.mkv", p->id, i); }
  progFila[progN].idx = 0; progFila[progN].a = l; progFila[progN].n = q; progN++;
  addons_estado();
}
static void acabaFio(void) {   // o fim de buscar() em addons.c
  PedidoBusca *p = pedidoNoFio;
  if (!p) return;
  atomic_store(&estado, cancelarBusca(p) ? ADD_PARADO : n || progPublicou ? ADD_PRONTO : ADD_VAZIO);
  free(p); pedidoNoFio = NULL; atomic_store(&fioTerminou, 1);
  addons_estado();
}
static void acabaTudo(void) { while (pedidoNoFio) acabaFio(); }
// A pagina do titulo pergunta as fontes uma vez por alvo (app.c, ultimoAlvo).
static void abrePagina(int i) {
  char alvo[64];
  naPagina = i; idDoAlvo(&itens[i], alvo, sizeof alvo);
  if (!strcmp(alvo, paginaAlvo)) return;
  snprintf(paginaAlvo, sizeof paginaAlvo, "%s", alvo);
  stream_definir_alvo(alvo); addons_buscar(alvo, itens[i].tipo);
}
// Volta ao comeco: nenhuma busca, nenhuma lista, nenhuma pagina.
static void zera(void) {
  if (player_aberto()) player_encerrar();
  acabaTudo(); agora += 600000; paginaAlvo[0] = 0; epPagina = 1; gravado = 0;
  stream_definir_alvo(""); stream_definir_lista(NULL, 0); alvoLista[0] = 0; buscas = folhas = 0;
}
static void canalToca(int i) {   // o canal abre e o link dele chega
  tocarCanal(&itens[i]);
  if (i == CANAL_M3U) assert(resolverCanalM3u() == 0);
  else if (i == CANAL_XT) assert(resolverCanalXtream() == 0);
  else if (i == CANAL_PORTAL) assert(montarCanalStalker(itens[i].imdb, "http://portal.invalid/live.ts") == 0);
  else { acabaTudo(); if (!pedidoNoFio) addons_estado(); }
}
static void botao(int ep) { pediuFontes = 1; pediuEp = ep; botaoFontes(); }
// Tudo o que esta na lista e deste titulo?
static int soDo(const char *id) { for (int i = 0; i < n; i++) if (strcmp(lista[i].de, id)) return 0; return n > 0; }
static int falhas, provas;
#define ESPERA(c, ...) do { provas++; if (!(c)) { fprintf(stderr, "FAILED (line %d): ", __LINE__); fprintf(stderr, __VA_ARGS__); fputc('\n', stderr); falhas++; } } while (0)

int main(void) {
  static const int CANAIS[] = { CANAL_M3U, CANAL_XT, CANAL_PORTAL, CANAL_ADDON };
  for (int c = 0; c < 5; c++) {
    int canal = c < 4 ? CANAIS[c] : CANAL_XT;
    const char *nome = c < 4 ? itens[canal].titulo : "Xtream catch-up";
    // 1. A lista do filme completa; canal; Voltar 20 s depois; Play no filme.
    zera(); abrePagina(FILME); responde(5); acabaFio();
    ESPERA(soDo("ttA") && buscas == 1, "%s: the film's page has its own links", nome);
    gravado = c == 4;
    canalToca(canal);
    if (canal != CANAL_ADDON) ESPERA(n > 0 && stream_lista_do_alvo(itens[canal].imdb), "%s: the list belongs to the channel", nome);
    ESPERA(!stream_lista_do_alvo("ttA"), "%s: the channel's links pass for the film's", nome);
    agora += 20000; player_encerrar(); abrePagina(FILME);
    { int antes = buscas; player_abrir(FILME, NULL); renovarListaDoPlayer();
      ESPERA(buscas == antes + 1 && addons_estado() == ADD_BUSCANDO, "%s: Play on the film asks the add-ons again", nome); }
    responde(6); acabaFio();
    ESPERA(soDo("ttA") && n == 6, "%s: and plays one of the film's links", nome);

    // 2. O mesmo, mas a pessoa abre as Fontes do filme: os links dele, uma busca so.
    zera(); abrePagina(FILME); responde(5); acabaFio(); gravado = c == 4; canalToca(canal);
    agora += 20000; player_encerrar(); abrePagina(FILME);
    { int antes = buscas; botao(0);
      ESPERA(folhas == 1 && !n && buscas == antes + 1 && addons_estado() == ADD_BUSCANDO, "%s: Sources on the film searches again, it does not list the channel (%d links)", nome, n);
      responde(3); botao(0); ESPERA(buscas == antes + 1 && n == 3, "%s: a second press while it searches keeps the search", nome);
      acabaTudo(); botao(0); ESPERA(buscas == antes + 1 && soDo("ttA"), "%s: and a press after it keeps the list", nome); }
  }

  // 3. A busca do filme no meio (5 links do primeiro add-on), um canal que nao pergunta aos add-ons, Voltar.
  for (int c = 0; c < 3; c++) {
    zera(); abrePagina(FILME); responde(5);
    ESPERA(n == 5 && addons_busca_parcial(), "%s: the film's page fills while it searches", itens[CANAIS[c]].titulo);
    tocarCanal(&itens[CANAIS[c]]);   // e o link do canal nem chega
    ESPERA(!stream_lista_do_alvo("ttA") && !n, "%s: half a list stays in the film's name", itens[CANAIS[c]].titulo);
    player_encerrar(); abrePagina(FILME);
    if (c == 0) {   // Play
      player_abrir(FILME, NULL); renovarListaDoPlayer();
      ESPERA(addons_estado() == ADD_BUSCANDO, "Play on the film after a search let go: it asks all the add-ons");
    } else {        // Fontes
      botao(0); ESPERA(addons_estado() == ADD_BUSCANDO, "Sources on the film after a search let go: it asks all the add-ons");
    }
    acabaFio(); responde(8); acabaTudo();
    ESPERA(soDo("ttA") && n == 8 && buscas == 2, "%s: and the whole list comes (%d links, %d searches)", itens[CANAIS[c]].titulo, n, buscas);
  }
  // 3b. Largada antes da primeira resposta: a folha vazia tambem pergunta de novo.
  zera(); abrePagina(FILME); tocarCanal(&itens[CANAL_PORTAL]); player_encerrar(); abrePagina(FILME); botao(0);
  ESPERA(addons_estado() == ADD_BUSCANDO, "a search let go before any answer: Sources asks again");
  acabaFio(); responde(4); acabaTudo(); ESPERA(soDo("ttA") && n == 4, "and lists the film's links");
  // 3c. Um item do servidor pessoal ainda a caminho.
  zera(); snprintf(itens[OUTRO].imdb, sizeof itens[OUTRO].imdb, "jf:1"); abrePagina(OUTRO); tocarCanal(&itens[CANAL_PORTAL]);
  player_encerrar(); abrePagina(OUTRO); ESPERA(addons_estado() != ADD_BUSCANDO, "the personal server's search is let go");
  botao(0); ESPERA(addons_estado() == ADD_BUSCANDO, "a personal server's title let go: Sources asks again");
  jfAlvo = 0; atomic_store(&estado, ADD_PARADO); snprintf(itens[OUTRO].imdb, sizeof itens[OUTRO].imdb, "ttB");

  // 4. O que NAO pode mudar: quem tem a propria resposta nao pergunta de novo.
  zera(); abrePagina(FILME); acabaFio();
  ESPERA(!n && addons_estado() == ADD_VAZIO, "a film nobody has");
  botao(0); ESPERA(buscas == 1, "a film without sources: Sources does not search again on every press");
  zera(); abrePagina(FILME); responde(5); acabaFio(); botao(0);
  ESPERA(buscas == 1 && n == 5, "the film's own list: Sources opens it at once");
  zera(); abrePagina(FILME); botao(0); responde(2); acabaFio();
  ESPERA(buscas == 1 && n == 2, "Sources while the page still searches: the same search");
  // Um canal que nao abre (o portal nao deu link) nao tira do filme a lista completa.
  zera(); abrePagina(FILME); responde(5); acabaFio(); tocarCanal(&itens[CANAL_PORTAL]); agora += 5000; player_encerrar(); abrePagina(FILME);
  player_abrir(FILME, NULL); renovarListaDoPlayer(); player_encerrar(); botao(0);
  ESPERA(buscas == 1 && soDo("ttA") && n == 5, "a channel that never opened leaves the film its list (%d links, %d searches)", n, buscas);
  // O foco andou de episodio ha pouco: a pagina mesma pergunta daqui a um instante, uma vez.
  zera(); abrePagina(SERIE); responde(5); acabaFio(); epPagina = 2; botao(0);
  ESPERA(buscas == 1, "an episode the page has not asked for yet: the page asks, not the button");
  // E o canal que trocou de link com outra pagina aberta: a lista e dele, e a pagina pergunta de novo.
  zera(); tocarCanal(&itens[CANAL_PORTAL]); assert(montarCanalStalker("stk:1", "http://portal.invalid/live.ts") == 0);
  abrePagina(FILME); responde(5); acabaFio(); assert(montarCanalStalker("stk:1", "http://portal.invalid/again.ts") == 0);
  ESPERA(!stream_lista_do_alvo("ttA") && stream_lista_do_alvo("stk:1"), "a corner channel's renewed link is not the film's");
  botao(0); ESPERA(buscas == 2, "and Sources on the film asks again"); responde(5); acabaTudo(); ESPERA(soDo("ttA"), "and lists the film's links");
  // 5. A pergunta feita duas vezes enquanto a busca velha ainda acaba: a segunda nao desfaz a primeira.
  zera(); abrePagina(FILME); responde(5); tocarCanal(&itens[CANAL_XT]); assert(resolverCanalXtream() == 0); player_encerrar(); abrePagina(FILME);
  botao(0); player_abrir(FILME, NULL); renovarListaDoPlayer();
  acabaFio(); ESPERA(addons_estado() == ADD_BUSCANDO, "Sources, then Play, while the old search winds down: the new search starts");
  responde(8); acabaTudo(); ESPERA(soDo("ttA") && n == 8, "and the whole list comes (%d links)", n);
  // 5b. Sem canal: a pagina A, a B, e A de novo.
  zera(); abrePagina(FILME); responde(5); abrePagina(OUTRO); abrePagina(FILME);
  acabaFio(); ESPERA(addons_estado() == ADD_BUSCANDO, "back on the first film before its search ended: it searches again");
  responde(8); acabaTudo(); ESPERA(soDo("ttA") && n == 8, "and the whole list comes (%d links)", n);
  if (falhas) { fprintf(stderr, "canal_lista: %d of %d failed\n", falhas, provas); return 1; }
  puts("canal_lista: ok");
  return 0;
}
