// Addons de musica de ponta a ponta (src/lmaddon.c), com a rede, o disco e o
// relogio dublados: verificar, adicionar, a ordem, a pausa de 5 minutos, "Tocar
// de", o grupo da busca, a busca em varios e o que fica no disco.
#include "../src/lmaddon.h"
#include "../src/lmusica.h"
#include "../src/perfis.h"
#include "../src/rede.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <unistd.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

static int falhas;
#define CHECA(x) do { if (!(x)) { printf("FALHOU linha %d: %s\n", __LINE__, #x); falhas++; } } while (0)

// --- dubles ---------------------------------------------------------------------
static pthread_mutex_t tr = PTHREAD_MUTEX_INITIALIZER;
static Uint32 relogio = 1000;
Uint32 SDL_GetTicks(void) { Uint32 r; pthread_mutex_lock(&tr); r = relogio; pthread_mutex_unlock(&tr); return r; }
void SDL_Delay(Uint32 ms) { pthread_mutex_lock(&tr); relogio += ms; pthread_mutex_unlock(&tr); }
static int perfil = 1;
int perfis_ativo(void) { return perfil; }
const char *i18n(const char *s) { return s; }
static int sujo;
void sync_marcar_ajustes_sujos(void) { sujo++; }
static char pasta[300];
const char *dados_dir(void) { return pasta; }
static void cam(const char *n, char *d, size_t t) { snprintf(d, t, "%s/%s", pasta, n); }
int dados_gravar(const char *n, const char *c) { char p[500]; FILE *f; cam(n, p, sizeof p); if (!(f = fopen(p, "wb"))) return 0; fwrite(c, 1, strlen(c), f); fclose(f); return 1; }
char *dados_ler(const char *n) {
  char p[500], *b; FILE *f; size_t k;
  cam(n, p, sizeof p);
  if (!(f = fopen(p, "rb"))) return NULL;
  b = calloc(1, 1 << 20); k = fread(b, 1, (1 << 20) - 1, f); b[k] = 0; fclose(f);
  return b;
}
int dados_apagar(const char *n) { char p[500]; cam(n, p, sizeof p); return remove(p) == 0; }
void legacytube_acao_pais(const char *a, int m, char *d, size_t n) { (void)m; snprintf(d, n, "%s", a); }
static int ytTem = 1, ytPedidos;
char *lmus_kotlin(const char *a, const char *b) { (void)a; (void)b; ytPedidos++; return strdup("{}"); }
int legacytube_ler_itens(const char *j, LtItem *o, int max, char *e, size_t ne) {
  (void)j; (void)max; (void)e; (void)ne;
  if (!ytTem) return 0;
  memset(o, 0, sizeof *o);
  strcpy(o->id, "YTpar"); strcpy(o->titulo, "Night Drive"); strcpy(o->canal, "Neon Coast"); o->duracao = 201;
  return 1;
}
// Os addons de mentira: a.test e b.test tem a musica, c.test nao; `cai` = sem resposta.
static char pedidos[8192]; static const char *cai = "", *preso = "";
static int streamRuim;
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  char b[900] = "", h[64];
  int st = 200;
  memset(r, 0, sizeof *r);
  sscanf(p->url, "https://%63[^/?]", h);
  pthread_mutex_lock(&tr); if (strlen(pedidos) + strlen(p->url) + 2 < sizeof pedidos) { strcat(pedidos, p->url); strcat(pedidos, "\n"); } pthread_mutex_unlock(&tr);
  if (cai[0] && strstr(cai, h)) return 0;
  if (preso[0] && strstr(preso, h)) { r->status = 403; r->corpo = strdup("{}"); return 1; }
  if (!strcmp(h, "filmes.test")) snprintf(b, sizeof b, "{\"id\":\"f\",\"name\":\"F\",\"version\":\"1\",\"resources\":[\"stream\",\"catalog\"],\"types\":[\"movie\"]}");
  else if (strstr(p->url, "/manifest.json")) snprintf(b, sizeof b, "{\"id\":\"id.%.1s\",\"name\":\"Addon %.1s\",\"version\":\"1.0\",\"resources\":[\"search\",\"stream\"]}", h, h);
  else if (strstr(p->url, "/search")) {
    if (h[0] == 'c') snprintf(b, sizeof b, "{\"tracks\":[]}");
    else snprintf(b, sizeof b, "{\"tracks\":[{\"id\":\"%.1s1\",\"title\":\"Night Drive\",\"artist\":\"Neon Coast\",\"duration\":200,\"format\":\"flac\"},"
                               "{\"id\":\"%.1s2\",\"title\":\"Only %.1s\",\"artist\":\"Neon Coast\",\"duration\":100}]}", h, h, h);
  } else if (strstr(p->url, "/stream/")) {
    if (streamRuim) { r->status = 404; r->corpo = strdup("{}"); return 1; }
    snprintf(b, sizeof b, "{\"url\":\"https://media.%s/x.flac\",\"codec\":\"flac\",\"bitDepth\":24,\"sampleRate\":96000}", h);
  } else st = 404;
  r->status = st; r->corpo = strdup(b); r->n_corpo = strlen(b);
  return 1;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); memset(r, 0, sizeof *r); }

// --- ajuda ----------------------------------------------------------------------
static char nomes[LMA_MAX + 1][64]; static int nNomes;
static void umNome(void *u, const char *n) { (void)u; if (nNomes <= LMA_MAX) snprintf(nomes[nNomes++], sizeof nomes[0], "%s", n); }
static void listarNomes(void) { nNomes = 0; lmaddon_nomes(perfil, umNome, NULL); }
static LmaCheque checar(const char *l) {
  LmaCheque c;
  lmaddon_checar(l, -1);
  for (int i = 0; i < 400; i++) { lmaddon_cheque(&c); if (c.estado != LMC_RODANDO) break; usleep(5000); }
  return c;
}
static LmaVista ver(int i) { LmaVista v[LMA_MAX]; memset(v, 0, sizeof v); lmaddon_lista(v, LMA_MAX); return v[i]; }
static LmaQuero quero(const char *id) { LmaQuero q; memset(&q, 0, sizeof q); snprintf(q.id, sizeof q.id, "%s", id); strcpy(q.titulo, "Night Drive"); strcpy(q.artista, "Neon Coast"); q.dur = 200; return q; }
static void esperaBusca(void) { for (int i = 0; i < 400 && lmaddon_buscando(); i++) usleep(5000); }
static const char *toca(const LmaQuero *q) { static LmaToca t; memset(&t, 0, sizeof t); return lmaddon_resolver(q, 1, &t, NULL, NULL) ? t.nome : ""; }

int main(int c, char **v) {
  LmaCheque ch;
  LmaQuero q;
  LmaAchado a[60];
  char s[80], chA[16], chB[16], idA[24];
  int n;
  snprintf(pasta, sizeof pasta, "%s", c > 1 ? v[1] : ".");

  // Lista vazia: nada na rede.
  q = quero("yt00000001");
  CHECA(!toca(&q)[0] && !pedidos[0]);

  // O link: seguro, de filmes, sem resposta, preso.
  CHECA(checar("http://a.test").estado == LMC_INSEGURO);
  CHECA(checar("https://filmes.test").estado == LMC_FILMES);
  cai = "z.test"; CHECA(checar("https://z.test").estado == LMC_SEM); cai = "";
  preso = "z.test"; CHECA(checar("https://z.test").estado == LMC_PRESO); preso = "";
  CHECA(lmaddon_adicionar() == -1 && lmaddon_n() == 0);

  ch = checar("a.test/SEGREDO/manifest.json");
  CHECA(ch.estado == LMC_OK && !strcmp(ch.nome, "Addon a") && !strcmp(ch.host, "a.test"));
  CHECA(lmaddon_adicionar() == 0 && lmaddon_adicionar() == -1);
  CHECA(ver(0).estado == LMAE_OK && !ver(0).pulando && sujo > 0);
  CHECA(checar("https://a.test/SEGREDO").estado == LMC_JATEM_IGUAL);
  ch = checar("https://a.test/OUTRO"); CHECA(ch.estado == LMC_JATEM && ch.ja == 0);
  snprintf(chA, sizeof chA, "%s", ver(0).chave);
  CHECA(lmaddon_usar_link_novo() == 0 && lmaddon_n() == 1 && !strcmp(ver(0).chave, chA));
  checar("https://b.test"); CHECA(lmaddon_adicionar() == 1);
  checar("https://c.test"); CHECA(lmaddon_adicionar() == 2);
  snprintf(chB, sizeof chB, "%s", ver(1).chave);

  // A ordem manda; quem nao tem passa a vez.
  CHECA(!strcmp(toca(&q), "Addon a"));
  CHECA(strstr(pedidos, "https://a.test/OUTRO/stream/a1"));
  lmaddon_mover(2, 0);
  CHECA(!strcmp(ver(0).nome, "Addon c") && !strcmp(toca(&q), "Addon a"));
  lmaddon_mover(2, 0);
  CHECA(!strcmp(toca(&q), "Addon b"));
  lmaddon_ligar(0, 0); CHECA(!strcmp(toca(&q), "Addon a")); lmaddon_ligar(0, 1);

  // Quem ja falhou nesta musica fica de fora.
  strcpy(q.tent[0], chB); q.nTent = 1; CHECA(!strcmp(toca(&q), "Addon a")); q.nTent = 0;
  CHECA(!lmaddon_perguntando(s, sizeof s));

  // Sem resposta: pulado 5 minutos, depois mais uma vez.
  cai = "b.test"; CHECA(!strcmp(toca(&q), "Addon a"));
  CHECA(ver(0).pulando && ver(0).estado == LMAE_SEM);
  cai = ""; pedidos[0] = 0; CHECA(!strcmp(toca(&q), "Addon a") && !strstr(pedidos, "b.test"));
  lmaddon_recarregar(); CHECA(ver(0).pulando);
  SDL_Delay(5 * 60 * 1000 + 10); CHECA(!ver(0).pulando && !strcmp(toca(&q), "Addon b") && ver(0).estado == LMAE_OK);
  // 404 de UMA musica nao e falha do addon.
  streamRuim = 1; CHECA(!toca(&q)[0] && !ver(0).pulando && ver(0).estado == LMAE_OK); streamRuim = 0;

  // "Tocar de" fica com a musica; o grupo da busca vale so desta vez.
  lmaddon_escolher(q.id, chA); CHECA(!strcmp(toca(&q), "Addon a"));
  strcpy(q.agora, chB); CHECA(!strcmp(toca(&q), "Addon b")); q.agora[0] = 0;
  lmaddon_escolher(q.id, LMA_YT); CHECA(lmaddon_quer_yt(&q) && !toca(&q)[0]);
  strcpy(q.tent[0], LMA_YT); q.nTent = 1; CHECA(!lmaddon_quer_yt(&q) && !strcmp(toca(&q), "Addon b")); q.nTent = 0;
  lmaddon_escolher(q.id, ""); lmaddon_escolha(q.id, s, sizeof s); CHECA(!s[0]);
  // Sem duracao nao da para ter certeza: YouTube Music.
  q.dur = 0; CHECA(!toca(&q)[0]); q.dur = 200;

  // A busca: a mesma musica conta uma vez e soma "+1".
  lmaddon_buscar("night drive"); esperaBusca();
  n = lmaddon_achados(a, 60);
  CHECA(n == 3);
  for (int i = 0, mais = 0; i < n; i++) { mais += a[i].mais; if (i == n - 1) CHECA(mais == 1); CHECA(lmaddon_eh(a[i].it.id)); }
  // Do mapa: a faixa toca direto, e o par do YouTube Music fica guardado.
  for (int i = 0; i < n; i++) if (!strncmp(a[i].it.titulo, "Only", 4)) {
    q = quero(a[i].it.id); strcpy(q.titulo, a[i].it.titulo); q.dur = 100; strcpy(q.agora, a[i].chave);
    snprintf(idA, sizeof idA, "%s", a[i].it.id); snprintf(s, sizeof s, "%s", a[i].fonte);
  }
  CHECA(!strcmp(toca(&q), s));
  lmaddon_tocou(idA);
  { char yt[24]; ytPedidos = 0;
    CHECA(lmaddon_yt_agora("adn:perdida00000", "Night Drive", "Neon Coast", 200, yt, sizeof yt) && !strcmp(yt, "YTpar"));
    CHECA(lmaddon_yt_agora("adn:perdida00000", "Night Drive", "Neon Coast", 200, yt, sizeof yt) && ytPedidos == 1); }

  // Outro perfil: outra lista. De volta: tudo do disco.
  perfil = 2; CHECA(lmaddon_n() == 0);
  perfil = 1; CHECA(lmaddon_n() == 3 && !strcmp(ver(0).nome, "Addon b"));
  CHECA(!strcmp(toca(&q), s));
  // Remover tira os arquivos.
  lmaddon_remover(0); CHECA(lmaddon_n() == 2 && strcmp(ver(0).nome, "Addon b"));
  perfil = 2; lmaddon_n(); perfil = 1; CHECA(lmaddon_n() == 2);
  // LegaSync: outro aparelho recebe so o que lmaddon_nomes da; remover la tira daqui.
  { char tv[300], fone[300], *c[LMA_MAX + 1], man[80], sai[64], fica[80];
    LmaVista v0 = ver(0), v1 = ver(1);
    snprintf(tv, sizeof tv, "%s", pasta); snprintf(fone, sizeof fone, "%.290s/fone", pasta);
#ifdef _WIN32
    mkdir(fone);
#else
    mkdir(fone, 0700);
#endif
    listarNomes(); CHECA(nNomes == 3);
    for (int i = 0; i < nNomes; i++) { CHECA(!strncmp(nomes[i], "lm-addon-", 9)); c[i] = dados_ler(nomes[i]); CHECA(c[i] != NULL); }
    strcpy(pasta, fone);
    lmaddon_recarregar(); CHECA(lmaddon_n() == 0);
    for (int i = 0; i < nNomes; i++) { if (c[i]) dados_gravar(nomes[i], c[i]); free(c[i]); }
    lmaddon_recarregar();
    CHECA(lmaddon_n() == 2 && !strcmp(ver(0).chave, v0.chave) && !strcmp(ver(1).chave, v1.chave) && ver(0).estado == LMAE_NOVO);
    lmaddon_checar_novos();
    for (int i = 0; i < 400 && (ver(0).checando || ver(1).checando); i++) usleep(5000);
    CHECA(ver(0).estado == LMAE_OK);
    snprintf(man, sizeof man, "legacymusic-addon-man-p1-%s.json", v0.chave);
    { char *m = dados_ler(man); CHECA(m != NULL); free(m); }
    // O outro aparelho removeu o primeiro: a ficha some, a ordem chega nova.
    snprintf(sai, sizeof sai, "lm-addon-p1-%s.txt", v0.chave); snprintf(fica, sizeof fica, "%s\n", v1.chave);
    dados_apagar(sai); dados_gravar("lm-addon-ordem-p1.txt", fica);
    lmaddon_recarregar();
    CHECA(lmaddon_n() == 1 && !strcmp(ver(0).chave, v1.chave));
    { char *m = dados_ler(man); CHECA(m == NULL); free(m); }
    listarNomes(); CHECA(nNomes == 2);
    strcpy(pasta, tv); lmaddon_recarregar(); CHECA(lmaddon_n() == 2); }
  if (falhas) { printf("lmaddon_rede: %d falha(s)\n", falhas); return 1; }
  printf("lmaddon_rede: ok\n");
  return 0;
}
