// LARGAR A BUSCA DE FONTES DO FILME (tests/buscalarga.sh). A maquina da busca e a de src/addons.c;
// aqui ficam o fio, os add-ons, a lista da tela, o cache e a sessao.
#include <assert.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
typedef enum { ADD_PARADO, ADD_BUSCANDO, ADD_PRONTO, ADD_VAZIO } AddEstado;
typedef struct { char rotulo[64], descricao[64], provedor[32], de[64]; unsigned long long badges; } Stream;
typedef struct { uint64_t sessao; int perfil; unsigned addons, geracao; char conta[8]; } FontecacheEscopo;
typedef struct { int valido; } Resumo;
static Resumo resumo;
static struct { char nome[16]; } addon[ADD_MAX];
static int nAddon = 2;
enum { FC_NADA, FC_ACERTO, FC_EM_CURSO };
enum { JF_FONTES_PENDENTE, JF_FONTES_PRONTO };

// --- a lista da tela ---------------------------------------------------------------------------
static Stream lista[64];
static int nLista, invalidada;
static char alvoLista[64];
static void stream_definir_lista(const Stream *l, int n) { nLista = 0; for (int i = 0; i < n; i++) lista[nLista++] = l[i]; }
static void stream_definir_lista_idade(const Stream *l, int n, Uint32 ms) { (void)ms; stream_definir_lista(l, n); }
static void stream_lista_acrescentar(const Stream *l, int n, int ordem) { (void)ordem; for (int i = 0; i < n; i++) lista[nLista++] = l[i]; }
static void stream_invalidar(const char *p) { (void)p; invalidada++; nLista = 0; }
static void stream_definir_alvo(const char *s) { snprintf(alvoLista, sizeof alvoLista, "%s", s); }
static int stream_lista_do_alvo(const char *s) { return !strcmp(s, alvoLista); }
static int stream_n(void) { return nLista; }
static void stream_filtro_tipo(const char *t) { (void)t; }
static void stream_folha_canal(int c) { (void)c; }
static int doTitulo(const char *id) { int k = 0; for (int i = 0; i < nLista; i++) k += !strcmp(lista[i].de, id); return k; }

// --- o que a busca chama e aqui nao conta --------------------------------------------------------
void addons_buscar(const char *imdb, const char *tipo);
void addons_buscar_renovar(const char *imdb, const char *tipo);
static Uint32 agora = 1000;
static Uint32 SDL_GetTicks(void) { return agora; }
static uint64_t nv_perfil_sessao_ler(void) { return 1; }
static int nv_perfil_sessao_atual(uint64_t s) { return s == 1; }
static void addons_capturar_escopo(FontecacheEscopo *e) { memset(e, 0, sizeof *e); e->sessao = 1; }
static unsigned addons_versao(void) { return 0; }
static int addons_busca_incompleta(void) { return 0; }
static int addons_origem_extra_ativa(void) { return 0; }
static void resumoDaLista(Resumo *r) { (void)r; }
static unsigned long long badges_detectar(const char *t) { (void)t; return 0; }
static int servidores_fontes_colher(const char *id, Stream **l, int *n) { (void)id; (void)l; (void)n; return JF_FONTES_PENDENTE; }
static void servidores_rotular(Stream *l, int n) { (void)l; (void)n; }
static int servidores_tem(const char *id, const char *t) { (void)id; (void)t; return 0; }
static void addons_sondar_manifestos(void) {}
static void addonmodo_nova_busca(void) {}
static int servidores_fontes_pedir(const char *id) { (void)id; return 1; }
static int jfid_e(const char *id) { return !strncmp(id, "jf:", 3); }
static int id_youtube(const char *id) { return !strncmp(id, "yt:", 3); }
static int nv_tipo_canal(const char *t) { return t && !strcmp(t, "channel"); }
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
static void fontecache_avancar(void) {}
static int fontecache_pegar(const char *i, const char *t, Stream **l, int *n) { (void)i; (void)t; (void)l; (void)n; return FC_NADA; }
static int fontecache_vod_pegar(const char *i, const char *t, const char *b, FontecacheEscopo *e, Stream **l, int *n, Uint32 *q) {
  (void)i; (void)t; (void)b; (void)e; (void)l; (void)n; (void)q; return FC_NADA; }
static void fontecache_vod_apagar(const char *i, const char *t, const char *b, FontecacheEscopo *e) { (void)i; (void)t; (void)b; (void)e; }
static void fontecache_vod_guardar(const char *i, const char *t, const char *b, FontecacheEscopo *e, Stream *l, int n, Uint32 q) {
  (void)i; (void)t; (void)b; (void)e; (void)l; (void)n; (void)q; }

// --- o fio da busca: anda quando a cena manda ------------------------------------------------------
static void *pedidoNoFio;
static int buscas;
static void *buscar(void *u) { return u; }
static int criarFio(fio_t *t, void *a, void *(*f)(void *), void *u) { (void)a; (void)f; assert(!pedidoNoFio); *t = 1; pedidoNoFio = u; buscas++; return 0; }
#define pthread_create criarFio
#define pthread_join(t, r) ((void)(t))
#define printf(...) ((void)(sizeof(snprintf(NULL, 0, __VA_ARGS__))))
#include "busca.inc"
#undef printf

// Um add-on respondeu `n` fontes do titulo que o fio esta buscando.
static void responde(int n) {
  PedidoBusca *p = pedidoNoFio;
  Stream *l = calloc((size_t)n, sizeof *l);
  for (int i = 0; i < n; i++) { snprintf(l[i].de, sizeof l[i].de, "%s", p->id); snprintf(l[i].provedor, sizeof l[i].provedor, "a"); }
  progFila[progN].idx = 0; progFila[progN].a = l; progFila[progN].n = n; progN++;
}
// O fio acabou: o mesmo fim de buscar() em addons.c.
static void acabaFio(void) {
  PedidoBusca *p = pedidoNoFio;
  assert(p);
  atomic_store(&estado, cancelarBusca(p) ? ADD_PARADO : ADD_PRONTO);
  free(p); pedidoNoFio = NULL; atomic_store(&fioTerminou, 1);
}
static void tresLinks(const char *de) {
  Stream l[3]; memset(l, 0, sizeof l);
  for (int i = 0; i < 3; i++) snprintf(l[i].de, sizeof l[i].de, "%s", de);
  stream_definir_alvo(de); stream_definir_lista(l, 3);
}
static int falhas;
#define ESPERA(c, porque) do { if (!(c)) { fprintf(stderr, "FAILED (line %d): %s\n", __LINE__, porque); falhas++; } } while (0)

int main(void) {
  // Sem busca no ar nada muda.
  addons_busca_largar();
  ESPERA(addons_estado() == ADD_PARADO && !buscas, "nothing running: nothing to let go");
  tresLinks("ttZ"); addons_busca_largar();
  ESPERA(!invalidada && nLista == 3, "and a finished list stays");

  // Um filme buscando, um add-on mudo, e um canal com link proprio (Xtream, M3U, portal).
  stream_definir_alvo("ttA"); addons_buscar("ttA", "movie"); responde(5);
  ESPERA(addons_estado() == ADD_BUSCANDO && doTitulo("ttA") == 5 && addons_busca_parcial(), "the film's page fills while it searches");
  addons_busca_largar();
  ESPERA(addons_estado() != ADD_BUSCANDO && !addons_busca_parcial(), "the channel does not wait for the film's search");
  ESPERA(cancelarBusca(pedidoNoFio), "and the film's search is told to stop");
  ESPERA(invalidada == 1 && !nLista, "half a list does not stay behind as the film's whole list");

  // Um link de jogo: a lista e a dele, e o que o filme ainda trouxer nao entra.
  tresLinks("jogo"); invalidada = 0; responde(4);
  ESPERA(addons_estado() == ADD_PARADO && nLista == 3 && doTitulo("jogo") == 3, "a late answer of the film stays out of the match's links");
  responde(2); acabaFio();
  ESPERA(addons_estado() == ADD_PARADO && nLista == 3 && !invalidada, "nor does the end of that search touch the list");
  ESPERA(addons_estado() == ADD_PARADO && buscas == 1, "it is over: no new search by itself");

  // De volta ao mesmo filme, com e sem o fio velho ainda morrendo.
  stream_definir_alvo("ttA"); addons_buscar("ttA", "movie"); responde(5);
  ESPERA(addons_estado() == ADD_BUSCANDO && doTitulo("ttA") == 5 && nLista == 5 && buscas == 2, "the same film searches again");
  addons_busca_largar(); tresLinks("jogo");
  stream_definir_alvo("ttA"); addons_buscar("ttA", "movie");
  ESPERA(addons_estado() == ADD_BUSCANDO, "asked for again while the old thread is ending: it waits for a new search, not for nothing");
  responde(4); ESPERA(addons_estado() == ADD_BUSCANDO && !doTitulo("ttA"), "the abandoned answers do not come back");
  acabaFio(); ESPERA(addons_estado() == ADD_BUSCANDO && buscas == 3, "the new search starts when the old thread ends");
  responde(6); ESPERA(addons_estado() == ADD_BUSCANDO && nLista == 6 && doTitulo("ttA") == 6, "and fills the list");
  acabaFio(); ESPERA(addons_estado() == ADD_PRONTO && nLista == 6, "to the end");

  // Largar com outro titulo na fila: ele tambem nao volta.
  stream_definir_alvo("ttB"); addons_buscar("ttB", "movie"); stream_definir_alvo("ttC"); addons_buscar("ttC", "movie");
  addons_busca_largar(); tresLinks("jogo"); acabaFio();
  ESPERA(addons_estado() == ADD_PARADO && nLista == 3 && buscas == 4, "a film waiting in the queue is let go too");

  // Um item do servidor pessoal, que nao tem fio.
  addons_buscar("jf:1", "movie"); ESPERA(addons_estado() == ADD_BUSCANDO, "a personal server's item is on its way");
  addons_busca_largar(); ESPERA(addons_estado() == ADD_PARADO, "and is let go like the others");
  if (falhas) { fprintf(stderr, "buscalarga: %d failed\n", falhas); return 1; }
  puts("buscalarga: ok");
  return 0;
}
