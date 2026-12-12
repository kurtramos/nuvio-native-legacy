// BANCO DE TESTES DA CARGA DO GUIA (batch 4, 12/12/2026). Inclui o guia.c de
// verdade e serve catalogos de addon e listas M3U sinteticos no lugar da rede,
// no formato e tamanho do log da TCL (9 addons, 84 mil metas; 4 listas M3U de
// 278/230/50/248 canais). Mede o fio de carga e a publicacao, conta pedidos e
// grava em dump o que foi publicado (para comparar antes/depois).
//
// So Windows/MSVC por enquanto (QueryPerformanceCounter, CreateThread). Build,
// num "x64 Native Tools Command Prompt", da raiz do repo, com um diretorio de
// shims para SDL/GLES/pthread (ver docs/KURT-FORK.md, secao 7):
//   cl /O2 /std:c17 /experimental:c11atomics /w /utf-8 /DNV_ANDROID /I<shims> /Isrc
//      tests/guia_carga_bench.c tests/guia_carga_bench_stubs.c src/js.c src/ltv.c
//      src/guiafiltro.c src/guiaaddons.c src/idcanal.c src/livecat.c /Fe:bench.exe
// Uso: bench.exe [sugerir 0|1] [escala %] [mascara de addons escondidos]
//                [dump.txt] [atraso por pagina ms] [listas M3U]
//   bench.exe 1 100                -> carga inteira sem atraso de rede
//   bench.exe 1 100 0 d.txt 20 4   -> com rede lenta: mostra a parcial de IPTV
//   bench.exe 1 100 8              -> addon 3 escondido no guia: nao e baixado
#include <windows.h>
#include "../src/guia.c"

static double agoraS(void) {
  LARGE_INTEGER f, c; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c);
  return (double)c.QuadPart / (double)f.QuadPart;
}

// --- add-ons sinteticos (como o log da TCL) ---
#define NADD 9
static const int metasDe[NADD] = { 777, 7971, 168, 51904, 525, 1090, 13708, 326, 7717 };
static char baseDe[NADD][64], nomeDe[NADD][32];
static int nM3uListas;
static int sugerir = 1, escala = 100, pedidos, hiddenMask;
static long long bytesServidos;
int addons_n(void) { return NADD; }
const char *addons_base(int i) { return i >= 0 && i < NADD ? baseDe[i] : NULL; }
const char *addons_nome(int i) { return i >= 0 && i < NADD ? nomeDe[i] : ""; }
int addons_ativo(int i) { (void)i; return 1; }
int addons_catalogos_canal(int i, AddCatCanal *s, int max) {
  (void)max;
  snprintf(s[0].tipo, sizeof s[0].tipo, "tv"); snprintf(s[0].id, sizeof s[0].id, "cat%d", i);
  snprintf(s[0].nome, sizeof s[0].nome, "Catalogo %d", i);
  return 1;
}
int ajustes_livetv_sugerir(void) { return sugerir; }
int ajustes_livetv_fontes(void) { return 0; }
int ajustes_guia_ordem(void) { return 1; }
const char *i18n(const char *s) { return s; }
int perfis_ativo(void) { return 1; }
int perfis_sessao_atual(uint64_t g) { (void)g; return 1; }
uint64_t perfis_sessao_geracao(void) { return 1; }
int clock_gettime(int c, struct timespec *t) { (void)c; return timespec_get(t, TIME_UTC) ? 0 : -1; }
static int fioReal, atrasoMs, nM3u;
static void *(*fioF)(void *);
static DWORD WINAPI fioWin(LPVOID a) { fioF(a); return 0; }
int pthread_create(pthread_t *t, const void *a, void *(*f)(void *), void *arg) {
  (void)t; (void)a;
  if (!fioReal) { f(arg); return 0; }
  fioF = f; CloseHandle(CreateThread(NULL, 0, fioWin, arg, 0, NULL)); return 0;
}
Uint32 SDL_GetTicks(void) { return (Uint32)GetTickCount64(); }
// Listas M3U: 278, 230, 50 e 248 canais, como as do dono.
int rede_baixar_fluxo(const char *url, int seg, const char *const *cab,
                      int (*cb)(const char *, size_t, void *), void *u,
                      long long maxB, int *st, long long *bytes) {
  static const int tam[4] = { 278, 230, 50, 248 };
  (void)url; (void)seg; (void)cab; (void)maxB;
  int l = nM3u++ % 4;
  char *b = malloc(400 * 300), *w = b;
  w += sprintf(w, "#EXTM3U\n");
  for (int i = 0; i < tam[l]; i++)
    w += sprintf(w, "#EXTINF:-1 tvg-id=\"c%d.%d\" tvg-logo=\"http://l/%d.png\" group-title=\"Grupo %d\",Canal %d-%d\nhttp://srv%d.example/live/%d.m3u8\n",
                 l, i, i, i % 7, l, i, l, i);
  if (atrasoMs) Sleep(atrasoMs * 5);
  cb(b, (size_t)(w - b), u);
  if (st) *st = 200; if (bytes) *bytes = w - b;
  free(b);
  return 1;
}
int pthread_detach(pthread_t t) { (void)t; return 0; }

// livecat.txt com 3000 nomes de hoje (o teto do cache), como uma TV que ja usa a sugestao.
char *dados_ler(const char *nome) {
  if (!strncmp(nome, "ltv-urls", 8) && nM3uListas) {
    char *b = malloc(4096); size_t u = 0;
    for (int i = 0; i < nM3uListas; i++) u += (size_t)sprintf(b + u, "m3u\tLista %d\thttp://m3u%d.example/lista.m3u\n", i, i);
    return b;
  }
  if (!strcmp(nome, "livecat.txt")) {
    char *b = malloc(3000 * 64); size_t u = 0; int dia = (int)(time(NULL) / 86400);
    for (int i = 0; i < 3000; i++) u += (size_t)sprintf(b + u, "cache canal %d\t%d\t%d\n", i, i % 9, dia);
    return b;
  }
  return NULL;
}
int dados_gravar(const char *nome, const char *t) { (void)nome; (void)t; return 1; }
char *dados_caminho(char *d, size_t n, const char *nome) { snprintf(d, n, "dados_%s", nome); return d; }

static const char *gens[] = { "Esportes", "Notícias", "Filmes", "Séries", "Infantil", "Música",
                              "Documentários", "Variedades", "Abertos", "Reality", "Religioso", "Locais" };
static const char *pal[] = { "Globo", "Rede", "Canal", "TV", "Sport", "News", "Cine", "Max", "Kids", "Life",
                             "Mundo", "Brasil", "Live", "Plus", "One", "Prime", "Star", "Fox", "Gold", "Vision" };
static unsigned rnd(unsigned *s) { *s = *s * 1103515245u + 12345u; return (*s >> 8); }

// GET /catalog/tv/catN[/skip=K].json: G_PAGINA metas por pagina.
char *rede_baixar_medido_controle(const char *url, int seg, const char *const *cab,
                                  const RedeControle *ctl, RedeMedida *m) {
  (void)seg; (void)cab; (void)ctl; (void)m;
  int a = -1, skip = 0, i, n;
  const char *p = strstr(url, "/catalog/tv/cat");
  if (!p) return NULL;
  a = atoi(p + 15);
  if (a < 0 || a >= NADD) return NULL;
  if ((p = strstr(url, "skip="))) skip = atoi(p + 5);
  n = metasDe[a] * escala / 100 - skip;
  if (n > G_PAGINA) n = G_PAGINA;
  if (n < 0) n = 0;
  pedidos++;
  if (atrasoMs) Sleep(atrasoMs);
  size_t cap = 64 + (size_t)n * 700, u = 0;
  char *b = malloc(cap);
  u += (size_t)sprintf(b + u, "{\"metas\":[");
  for (i = 0; i < n; i++) {
    unsigned s = (unsigned)(a * 1000003 + skip + i) * 2654435761u;
    int k = skip + i;
    const char *w1 = pal[rnd(&s) % 20], *w2 = pal[rnd(&s) % 20];
    int semGen = rnd(&s) % 3 == 0;
    u += (size_t)sprintf(b + u,
      "%s{\"id\":\"a%d:br:%s-%s-%d\",\"type\":\"tv\",\"name\":\"%s %s %d HD\","
      "\"poster\":\"https://img.example.com/logos/%d/%d.png\","
      "\"description\":\"Canal %s %s ao vivo com programacao 24 horas, noticias, esportes e entretenimento para toda a familia.\"",
      i ? "," : "", a, w1, w2, k, w1, w2, k, a, k, w1, w2);
    if (!semGen) u += (size_t)sprintf(b + u, ",\"genres\":[\"%s\"]", gens[rnd(&s) % 12]);
    u += (size_t)sprintf(b + u, "}");
  }
  u += (size_t)sprintf(b + u, "]}");
  bytesServidos += (long long)u;
  return b;
}

int main(int argc, char **argv) {
  if (argc > 1) sugerir = atoi(argv[1]);
  if (argc > 2) escala = atoi(argv[2]);
  if (argc > 3) hiddenMask = atoi(argv[3]);
  for (int i = 0; i < NADD; i++) {
    snprintf(baseDe[i], sizeof baseDe[i], "https://addon%d.example.com/xyz", i);
    snprintf(nomeDe[i], sizeof nomeDe[i], "Addon %d", i);
  }
  for (int i = 0; i < NADD; i++) if (hiddenMask & (1 << i)) { ocultosGarantir(); guiaaddons_alternar(&ocultos, baseDe[i]); }
  if (argc > 5) atrasoMs = atoi(argv[5]);
  if (argc > 6) { nM3uListas = atoi(argv[6]); ltv_urls_carregar(1); }
  fioReal = atrasoMs > 0;
  tetoCarga = 30000;
  double t0 = agoraS(), t1, t2, tParcial = -1;
  iniciarCarga();          // sem atraso: sincrono; com atraso: fio de verdade
  if (fioReal) {
    while (!atomic_load(&pendPronto)) {
      if (atomic_load(&pendParcial)) { drenarCarga(); if (tParcial < 0) { tParcial = agoraS() - t0; printf("BENCH parcial na tela em %.2f s: %d canais, %d fontes\n", tParcial, nCanais, nLtvF);
        WIN32_FIND_DATAA fd; HANDLE h = FindFirstFileA("dados_ltv-m*.bin", &fd); int nf = 0;
        if (h != INVALID_HANDLE_VALUE) { do nf++; while (FindNextFileA(h, &fd)); FindClose(h); }
        printf("BENCH caches de IPTV ja gravados na parcial: %d\n", nf); } }
      Sleep(16);
    }
  }
  t1 = agoraS();
  drenarCarga();           // publicar() no "fio de desenho"
  t2 = agoraS();
  { FILE *d = fopen(argc > 4 ? argv[4] : "dump.txt", "w");
    for (int i = 0; i < nCanais; i++)
      fprintf(d, "%s\t%s\t%s\t%s\t%d\n", ltvF[canais[i].fonte].chave, canais[i].id,
              canais[i].cat >= 0 ? cats[canais[i].cat].nome : "-", canais[i].nome, canais[i].numero);
    for (int i = 0; i < nLtvF; i++)
      fprintf(d, "FONTE %s n=%d grupos=%d cortada=%d ngi=%d\n", ltvF[i].chave, ltvF[i].nCanais, ltvF[i].nGrupos, ltvF[i].cortada, ltvF[i].ngi);
    fclose(d); }
  printf("BENCH sugerir=%d escala=%d%%: carga %.2f s, publicar %.2f s, %d pedidos, %lld KB servidos, %d canais publicados\n",
         sugerir, escala, t1 - t0, t2 - t1, pedidos, bytesServidos / 1024, nCanais);
  return 0;
}
