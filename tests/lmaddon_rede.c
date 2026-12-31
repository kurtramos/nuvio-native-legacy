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
#include <dirent.h>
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
int dados_apagar_prefixo(const char *pre) {
  int n = 0, achou = 1;
  while (achou) {
    DIR *d = opendir(pasta);
    struct dirent *e;
    for (achou = 0; d && !achou && (e = readdir(d)); ) if (!strncmp(e->d_name, pre, strlen(pre))) achou = dados_apagar(e->d_name);
    if (d) closedir(d);
    n += achou;
  }
  return n;
}
void legacytube_acao_pais(const char *a, int m, char *d, size_t n) { (void)m; snprintf(d, n, "%s", a); }
static int ytTem = 1, ytFora, ytPedidos;
char *lmus_kotlin(const char *a, const char *b) { (void)a; (void)b; ytPedidos++; return strdup("{}"); }
int legacytube_ler_itens(const char *j, LtItem *o, int max, char *e, size_t ne) {
  (void)j; (void)max; (void)e; (void)ne;
  if (ytFora) return -1;
  if (!ytTem) return 0;
  memset(o, 0, sizeof *o);
  strcpy(o->id, "YTpar"); strcpy(o->titulo, "Night Drive"); strcpy(o->canal, "Neon Coast"); o->duracao = 201;
  return 1;
}
// Os addons de mentira: a.test e b.test tem a musica, c.test nao; `cai` = sem resposta.
static char pedidos[8192]; static const char *cai = "", *preso = "", *quebra = "";
static int streamRuim, streamPreso, demora, pedeToken;
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  char b[4096] = "", h[64];
  int st = 200;
  memset(r, 0, sizeof *r);
  sscanf(p->url, "https://%63[^/?]", h);
  pthread_mutex_lock(&tr); if (strlen(pedidos) + strlen(p->url) + 2 < sizeof pedidos) { strcat(pedidos, p->url); strcat(pedidos, "\n"); } pthread_mutex_unlock(&tr);
  if (cai[0] && strstr(cai, h)) return 0;
  if (preso[0] && strstr(preso, h)) { r->status = 403; r->corpo = strdup("{}"); return 1; }
  if (pedeToken && h[0] == 'w' && !strstr(p->url, "/manifest.json")) { r->status = 401; r->corpo = strdup("{\"error\":\"unauthorized\",\"message\":\"Valid 24-hour token required\"}"); return 1; }
  if (quebra[0] && strstr(quebra, h)) { r->status = 404; r->corpo = strdup("{}"); return 1; }
  if (!strcmp(h, "filmes.test")) snprintf(b, sizeof b, "{\"id\":\"f\",\"name\":\"F\",\"version\":\"1\",\"resources\":[\"stream\",\"catalog\"],\"types\":[\"movie\"]}");
  else if (h[0] == 'x' && strstr(p->url, "/manifest.json")) snprintf(b, sizeof b, "{\"id\":\"x\",\"name\":\"X\",\"version\":\"1\",\"resources\":[\"search\",\"stream\"],\"bitchordAuth\":true}");
  else if (strstr(p->url, "/manifest.json")) snprintf(b, sizeof b, "{\"id\":\"id.%.1s\",\"name\":\"Addon %.1s\",\"version\":\"1.0\",\"resources\":[\"search\",\"stream\"]}", h, h);
  else if (strstr(p->url, "/search")) {
    if (h[0] == 'k') fio_preso(&demora);            // a resposta que chega tarde
    if (h[0] == 'v') snprintf(b, sizeof b, "{\"tracks\":[{\"id\":\"v1\",\"title\":\"Night Drive\",\"artist\":\"Neon Coast\",\"duration\":200},{\"id\":\"v2\",\"title\":\"Night Drive (Live)\",\"artist\":\"Neon Coast\",\"duration\":200},"
                                             "{\"id\":\"v3\",\"title\":\"Night Drive (Single Version)\",\"artist\":\"Neon Coast\",\"duration\":201}]}");   // the first has no sound
    else if (h[0] == 'c') snprintf(b, sizeof b, "{\"tracks\":[]}");
    else if (h[0] == 'k') snprintf(b, sizeof b, "{\"tracks\":[{\"id\":\"k1\",\"title\":\"Cover %.2s one\",\"artist\":\"Neon Coast\",\"duration\":100,\"artworkURL\":\"https://%s/u/OUTRO/art/1.jpg\"},"
      "{\"id\":\"k2\",\"title\":\"Cover %.2s two\",\"artist\":\"Neon Coast\",\"duration\":100,\"artworkURL\":\"https://img.example/2.jpg\"}]}", h, h, h);   // as capas: uma do servidor dele, uma de fora
    else if (strchr("qrst", h[0])) {                // 20 musicas so dele
      size_t j = (size_t)snprintf(b, sizeof b, "{\"tracks\":[");
      for (int i = 0; i < 20; i++) j += (size_t)snprintf(b + j, sizeof b - j, "%s{\"id\":\"%d\",\"title\":\"Tune %.1s %d\",\"artist\":\"Neon Coast\",\"duration\":100}", i ? "," : "", i, h, i);
      snprintf(b + j, sizeof b - j, "]}");
    }
    else snprintf(b, sizeof b, "{\"tracks\":[{\"id\":\"%.1s1\",\"title\":\"Night Drive\",\"artist\":\"Neon Coast\",\"duration\":200,\"format\":\"flac\"},"
                               "{\"id\":\"%.1s2\",\"title\":\"Only %.1s\",\"artist\":\"Neon Coast\",\"duration\":100}]}", h, h, h);
  } else if (strstr(p->url, "/stream/")) {
    if (streamRuim || streamPreso) { r->status = streamRuim ? 404 : 403; r->corpo = strdup("{}"); return 1; }
    if (strstr(p->url, "/stream/v1")) { r->status = 404; r->corpo = strdup("{}"); return 1; }
    snprintf(b, sizeof b, "{\"url\":\"https://media.%s/x.flac\",\"codec\":\"flac\",\"bitDepth\":24,\"sampleRate\":96000}", h);
  } else st = 404;
  r->status = st; r->corpo = strdup(b); r->n_corpo = strlen(b);
  return 1;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); memset(r, 0, sizeof *r); }

// --- ajuda ----------------------------------------------------------------------
static char nomes[48][64]; static int nNomes;
static void umNome(void *u, const char *n) { (void)u; if (nNomes < 48) snprintf(nomes[nNomes++], sizeof nomes[0], "%s", n); }
static void listarNomes(void) { nNomes = 0; lmaddon_nomes(perfil, umNome, NULL); }
static LmaCheque checar(const char *l) {
  LmaCheque c;
  lmaddon_checar(l, NULL);
  assentar(); lmaddon_cheque(&c);
  return c;
}
static LmaCheque checarTroca(const char *l, const char *chave) {
  LmaCheque c;
  lmaddon_checar(l, chave);
  assentar(); lmaddon_cheque(&c);
  return c;
}
static LmaVista ver(int i) { LmaVista v[LMA_MAX]; memset(v, 0, sizeof v); lmaddon_lista(v, LMA_MAX); return v[i]; }
static void esperaCheque(void) { assentar(); }
// O que a LegaSync faz: grava a ficha (ou a tira) e manda reler.
static void fichaDeFora(int p, const char *chave, const char *link) {
  char n[64], t[300];
  snprintf(n, sizeof n, "lm-addon-p%d-%s.txt", p, chave);
  if (!link) { dados_apagar(n); return; }
  snprintf(t, sizeof t, "addon1\nurl\t%s\nid\tid.x\nname\tDe fora\non\t1\n", link);
  dados_gravar(n, t);
}
static int haArquivo(const char *pedaco) {
  DIR *d = opendir(pasta); struct dirent *e; int n = 0;
  while (d && (e = readdir(d))) n += strstr(e->d_name, pedaco) != NULL;
  if (d) closedir(d);
  return n;
}
static LmaQuero quero(const char *id) { LmaQuero q; memset(&q, 0, sizeof q); snprintf(q.id, sizeof q.id, "%s", id); strcpy(q.titulo, "Night Drive"); strcpy(q.artista, "Neon Coast"); q.dur = 200; return q; }
static void esperaBusca(void) { assentar(); }
// Toca as duas musicas "Cover ..." do addon `ch` e guarda os ids.
static void tocarCapas(const char *ch, char id[2][24]) {
  LmaAchado a[60];
  int n;
  id[0][0] = id[1][0] = 0;
  lmaddon_buscar("cover"); esperaBusca(); n = lmaddon_achados(a, 60);
  for (int i = 0; i < n; i++) if (!strcmp(a[i].chave, ch)) snprintf(id[strstr(a[i].it.titulo, "two") != NULL], 24, "%s", a[i].it.id);
  CHECA(id[0][0] && id[1][0]);
  lmaddon_tocou(id[0]); lmaddon_tocou(id[1]);
}
static int achou(const char *ch) { LmaAchado a[60]; int n = lmaddon_achados(a, 60), r = 0; for (int i = 0; i < n; i++) r += !strcmp(a[i].chave, ch); return r; }
static int comCapa(const char *id) { char c[640]; lmaddon_capa(id, c, sizeof c); return c[0] != 0; }
static int noDisco(const char *arq, const char *pedaco) { char *t = dados_ler(arq); int r = t && strstr(t, pedaco); free(t); return r; }
static const char *toca(const LmaQuero *q) { static LmaToca t; memset(&t, 0, sizeof t); return lmaddon_resolver(q, 1, &t, NULL, NULL) ? t.nome : ""; }

// O servidor e o pendrive de mentira: "Cover k1 one" esta no servidor.
static int temSrv, temUsb, achaSrv;
static int cTem(int tipo, char *nome, size_t n, int *fx, int *car, int *err) {
  int t = tipo == LMT_SERVIDOR ? temSrv : temUsb;
  if (n) snprintf(nome, n, "%s", tipo == LMT_SERVIDOR ? "Casa" : "Pendrive");
  if (fx) *fx = 7;
  if (car) *car = 0;
  if (err) *err = 0;
  return t;
}
static int cAchar(int tipo, const char *t, const char *a, long d, LmaToca *r, char *selo, size_t n) {
  (void)t; (void)a; (void)d;
  if (selo && n) snprintf(selo, n, "FLAC");
  if (tipo != LMT_SERVIDOR || !achaSrv) return 0;
  if (r) { memset(r, 0, sizeof *r); snprintf(r->url, sizeof r->url, "http://casa.test/x"); }
  return 1;
}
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
  // Made for another app: good only when it really gives a song.
  CHECA(checar("https://x.test").estado == LMC_OK);
  streamRuim = 1; CHECA(checar("https://x.test").estado == LMC_PRESO); streamRuim = 0;
  streamPreso = 1; CHECA(checar("https://x.test").estado == LMC_PRESO); streamPreso = 0;
  preso = "x.test"; CHECA(checar("https://x.test").estado == LMC_PRESO); preso = "";
  CHECA(lmaddon_n() == 0);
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
  lmaddon_mover(ver(2).chave, 0);
  CHECA(!strcmp(ver(0).nome, "Addon c") && !strcmp(toca(&q), "Addon a"));
  lmaddon_mover(ver(2).chave, 0); lmaddon_mover("ffffffffffff", 1); lmaddon_mover(chB, 7);
  CHECA(!strcmp(toca(&q), "Addon b"));
  lmaddon_ligar(chB, 0); CHECA(!strcmp(toca(&q), "Addon a")); lmaddon_ligar(chB, 1);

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
  // Nem um 403 de uma musica; tres seguidos ja sao dele, e uma que toca zera a conta.
  streamPreso = 1; CHECA(!toca(&q)[0] && !toca(&q)[0] && !ver(0).pulando && ver(0).estado == LMAE_OK);
  streamPreso = 0; CHECA(!strcmp(toca(&q), "Addon b"));
  streamPreso = 1; toca(&q); toca(&q); CHECA(ver(0).estado == LMAE_OK);
  toca(&q); CHECA(ver(0).estado == LMAE_PRESO && ver(0).pulando); streamPreso = 0;
  SDL_Delay(5 * 60 * 1000 + 10); CHECA(!strcmp(toca(&q), "Addon b") && ver(0).estado == LMAE_OK);

  // "Tocar de" fica com a musica; o grupo da busca vale so desta vez.
  lmaddon_escolher(q.id, chA); CHECA(!strcmp(toca(&q), "Addon a"));
  strcpy(q.agora, chB); CHECA(!strcmp(toca(&q), "Addon b"));
  // O grupo da busca nao tocou: vale o "Tocar de", e so depois a ordem.
  strcpy(q.tent[0], chB); q.nTent = 1; CHECA(!strcmp(toca(&q), "Addon a")); q.nTent = 0;
  strcpy(q.agora, ver(1).chave); CHECA(!strcmp(ver(1).nome, "Addon c") && !strcmp(toca(&q), "Addon a"));
  strcpy(q.agora, LMA_YT); CHECA(lmaddon_quer_yt(&q));
  strcpy(q.tent[0], LMA_YT); q.nTent = 1; CHECA(!lmaddon_quer_yt(&q) && !strcmp(toca(&q), "Addon a")); q.nTent = 0;
  lmaddon_escolher(q.id, LMA_YT); strcpy(q.agora, ver(1).chave); CHECA(lmaddon_quer_yt(&q) && !toca(&q)[0]);   // o c nao tem: YouTube Music
  strcpy(q.tent[0], LMA_YT); q.nTent = 1; CHECA(!lmaddon_quer_yt(&q) && !strcmp(toca(&q), "Addon b")); q.nTent = 0;   // e, sem ele, a ordem
  q.agora[0] = 0;
  CHECA(lmaddon_quer_yt(&q) && !toca(&q)[0]);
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
  { char yt[24]; LtItem it; ytPedidos = 0;
    CHECA(lmaddon_yt_agora("adn:perdida00000", "Night Drive", "Neon Coast", 200, yt, sizeof yt) && !strcmp(yt, "YTpar"));
    CHECA(lmaddon_yt_agora("adn:perdida00000", "Night Drive", "Neon Coast", 200, yt, sizeof yt) && ytPedidos == 1);
    // Sem a duracao: so titulo e artista iguais, e um "nao" nao vale para sempre.
    CHECA(lmaddon_yt_agora("adn:semduracao1", "Night Drive (Official Video)", "Neon Coast", 0, yt, sizeof yt) && !strcmp(yt, "YTpar"));
    CHECA(!lmaddon_yt_agora("adn:semduracao2", "Night Drive Two", "Neon Coast", 0, yt, sizeof yt));
    CHECA(!lmaddon_yt_agora("adn:semduracao3", "Night Drive", "Outro", 0, yt, sizeof yt));
    // Uma falha de rede: a resposta e "nao", mas pouco depois ele tenta de novo.
    memset(&it, 0, sizeof it); strcpy(it.id, "adn:semrede00000"); strcpy(it.titulo, "Night Drive"); strcpy(it.canal, "Neon Coast"); it.duracao = 200;
    ytFora = 1; lmaddon_yt(&it, yt, sizeof yt); assentar();
    ytPedidos = 0; CHECA(lmaddon_yt(&it, yt, sizeof yt) == -1 && lmaddon_yt(&it, yt, sizeof yt) == -1 && !ytPedidos);
    ytFora = 0; SDL_Delay(16000);
    lmaddon_yt(&it, yt, sizeof yt); assentar();
    CHECA(lmaddon_yt(&it, yt, sizeof yt) == 1 && !strcmp(yt, "YTpar") && ytPedidos == 1); }

  // Outro perfil: outra lista. De volta: tudo do disco.
  perfil = 2; CHECA(lmaddon_n() == 0);
  perfil = 1; CHECA(lmaddon_n() == 3 && !strcmp(ver(0).nome, "Addon b"));
  CHECA(!strcmp(toca(&q), s));
  // Remover tira os arquivos.
  lmaddon_remover(chB); lmaddon_remover(chB); CHECA(lmaddon_n() == 2 && strcmp(ver(0).nome, "Addon b"));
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
    esperaCheque(); CHECA(ver(0).estado == LMAE_OK);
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

  // Um link que parou de funcionar e chega novo pela LegaSync: e verificado de novo
  // e volta a tocar, tambem quando chegou com outro perfil na tela.
  { char k[16]; LmaVista v;
    snprintf(k, sizeof k, "%s", ver(1).chave); CHECA(!strcmp(k, chA));
    lmaddon_mover(k, 0); lmaddon_escolher(q.id, ""); q = quero("yt00000001");
    quebra = "a.test"; lmaddon_rechecar(k); esperaCheque(); v = ver(0); CHECA(v.estado == LMAE_QUEBRADO && !toca(&q)[0]);
    lmaddon_recarregar(); CHECA(ver(0).estado == LMAE_QUEBRADO);                    // o mesmo link: nada muda
    fichaDeFora(1, k, "https://d.test/SEGREDO"); lmaddon_recarregar(); v = ver(0);
    CHECA(v.estado == LMAE_NOVO && !v.versao[0] && v.haSeg == -1 && !strcmp(v.host, "d.test"));
    lmaddon_checar_novos(); esperaCheque(); CHECA(ver(0).estado == LMAE_OK && !strcmp(toca(&q), "Addon d"));
    quebra = "d.test"; lmaddon_rechecar(k); esperaCheque(); CHECA(ver(0).estado == LMAE_QUEBRADO);
    perfil = 2; CHECA(lmaddon_n() == 0); fichaDeFora(1, k, "https://e.test"); perfil = 1;
    CHECA(ver(0).estado == LMAE_NOVO && !strcmp(ver(0).host, "e.test") && !strcmp(toca(&q), "De fora") && ver(0).estado == LMAE_OK); quebra = ""; }

  // Mudar o link: vale para o addon escolhido, mesmo que a lista ande no meio.
  { char x[16], y[16];
    checar("https://f.test"); CHECA(lmaddon_adicionar() == 2);
    snprintf(x, sizeof x, "%s", ver(0).chave); snprintf(y, sizeof y, "%s", ver(2).chave);
    CHECA(checarTroca("https://g.test", x).estado == LMC_OK);
    lmaddon_mover(x, 2);
    CHECA(lmaddon_adicionar() == 2 && !strcmp(ver(2).chave, x) && !strcmp(ver(2).host, "g.test") && !strcmp(ver(1).host, "f.test"));
    ch = checar("https://f.test/SEGREDO2"); CHECA(ch.estado == LMC_JATEM && ch.ja == 1);
    lmaddon_mover(y, 0); lmaddon_cheque(&ch); CHECA(ch.ja == 0);
    CHECA(lmaddon_usar_link_novo() == 0 && !strcmp(ver(0).chave, y) && !strcmp(ver(2).host, "g.test"));
    // O que ja estava na lista foi removido em outro aparelho: o link e de um addon novo.
    ch = checar("https://f.test/SEGREDO3"); CHECA(ch.estado == LMC_JATEM);
    fichaDeFora(1, y, NULL); lmaddon_recarregar(); lmaddon_cheque(&ch);
    CHECA(ch.estado == LMC_OK && ch.ja == -1 && !strcmp(ch.nome, "Addon f") && lmaddon_usar_link_novo() == -1 && lmaddon_adicionar() == 2);
    // O que ia mudar de link foi removido: nada muda.
    snprintf(y, sizeof y, "%s", ver(2).chave); CHECA(checarTroca("https://h.test", y).estado == LMC_OK);
    fichaDeFora(1, y, NULL); lmaddon_recarregar(); CHECA(lmaddon_adicionar() == -1 && lmaddon_n() == 2); }

  // As capas das musicas de um addon vao embora com ele: o endereco pode levar a
  // chave da pessoa, e sem o addon na lista o log nem saberia escondela.
  { char id[2][24], k[16]; const char *arq = "legacymusic-adn-p1.txt";
    checar("https://k1.test"); n = lmaddon_adicionar(); CHECA(n >= 0); snprintf(k, sizeof k, "%s", ver(n).chave);
    tocarCapas(k, id); CHECA(comCapa(id[0]) && comCapa(id[1]) && noDisco(arq, "k1.test") && noDisco(arq, "img.example"));
    // Mudou o link: so as do servidor antigo.
    CHECA(checarTroca("https://k2.test", k).estado == LMC_OK && lmaddon_adicionar() == n);
    CHECA(!comCapa(id[0]) && comCapa(id[1]) && !noDisco(arq, "k1.test") && noDisco(arq, "img.example"));
    // Achada de novo, so pela busca: a capa volta e fica, mesmo sem tocar mais nada.
    lmaddon_buscar("cover"); esperaBusca(); CHECA(comCapa(id[0]) && noDisco(arq, "k2.test"));
    perfil = 2; lmaddon_n(); perfil = 1; lmaddon_n(); CHECA(comCapa(id[0]) && comCapa(id[1]));
    tocarCapas(k, id); CHECA(noDisco(arq, "k2.test"));
    // O link mudou em outro aparelho.
    fichaDeFora(1, k, "https://k3.test"); lmaddon_recarregar(); CHECA(!comCapa(id[0]) && !noDisco(arq, "k2.test") && noDisco(arq, "img.example"));
    fichaDeFora(1, k, "https://k9.test"); lmaddon_recarregar(); CHECA(comCapa(id[1]) && noDisco(arq, "img.example"));
    fichaDeFora(1, k, "https://k3.test"); lmaddon_recarregar();
    lmaddon_checar_novos(); esperaCheque(); tocarCapas(k, id); CHECA(noDisco(arq, "k3.test"));
    // Reler sem nada ter mudado, ou voltar de outro perfil: ficam.
    lmaddon_recarregar(); perfil = 2; lmaddon_n(); perfil = 1; lmaddon_n(); CHECA(comCapa(id[0]) && comCapa(id[1]) && noDisco(arq, "k3.test"));
    // Mudou, ou saiu, com outro perfil na tela.
    perfil = 2; lmaddon_n(); fichaDeFora(1, k, "https://k4.test"); perfil = 1; lmaddon_n(); CHECA(!comCapa(id[0]) && !noDisco(arq, "k3.test"));
    lmaddon_checar_novos(); esperaCheque(); tocarCapas(k, id); CHECA(noDisco(arq, "k4.test"));
    perfil = 2; lmaddon_n(); fichaDeFora(1, k, NULL); perfil = 1; lmaddon_n();
    CHECA(!comCapa(id[0]) && !comCapa(id[1]) && !noDisco(arq, "k4.test") && !noDisco(arq, "img.example") && noDisco(arq, id[0]));
    // Removido em outro aparelho, com a lista na tela.
    checar("https://k5.test"); n = lmaddon_adicionar(); snprintf(k, sizeof k, "%s", ver(n).chave); tocarCapas(k, id); CHECA(noDisco(arq, "k5.test"));
    fichaDeFora(1, k, NULL); lmaddon_recarregar(); CHECA(!comCapa(id[0]) && !comCapa(id[1]) && !noDisco(arq, "k5.test"));
    // Dos favoritos, e o mapa ja a esqueceu: achada de novo, volta a tocar do addon dela.
    checar("https://k5.test"); n = lmaddon_adicionar(); snprintf(k, sizeof k, "%s", ver(n).chave); tocarCapas(k, id);
    { LmaQuero d = quero(id[0]); char y[24];
      strcpy(d.titulo, "Cover k5 one"); d.dur = 100; snprintf(d.agora, sizeof d.agora, "%s", k);
      perfil = 2; lmaddon_n(); dados_apagar(arq); perfil = 1; lmaddon_n(); CHECA(!comCapa(id[0]));
      lmaddon_yt_agora(id[0], d.titulo, d.artista, d.dur, y, sizeof y); CHECA(!y[0]);
      lmaddon_buscar("cover"); esperaBusca(); CHECA(comCapa(id[0]));
      pedidos[0] = 0; CHECA(!strcmp(toca(&d), "Addon k") && strstr(pedidos, "k5.test/stream/k1") && !strstr(pedidos, "/search")); }
    // A resposta chega depois de o addon sair da lista, ou mudar de link: nao entra.
    fio_mudar(&demora, 1); lmaddon_buscar("cover"); esperaBusca(); fichaDeFora(1, k, "https://k7.test"); lmaddon_recarregar(); fio_mudar(&demora, 0); esperaBusca();
    CHECA(!lmaddon_buscando() && !achou(k)); lmaddon_buscar("cover"); esperaBusca(); CHECA(achou(k) == 2);
    fio_mudar(&demora, 1); lmaddon_buscar("cover"); esperaBusca(); lmaddon_remover(k); fio_mudar(&demora, 0); esperaBusca();
    CHECA(!lmaddon_buscando() && !achou(k));
    // Removido aqui.
    checar("https://k6.test"); n = lmaddon_adicionar(); snprintf(k, sizeof k, "%s", ver(n).chave); tocarCapas(k, id); CHECA(noDisco(arq, "k6.test"));
    lmaddon_remover(k); CHECA(!comCapa(id[0]) && !comCapa(id[1]) && !noDisco(arq, "k6.test") && !noDisco(arq, "img.example")); }

  // Dois aparelhos juntos com mais do que cabe: a LegaSync ve todos, e o que
  // nao coube entra quando vaga um lugar.
  { char k[16], l[40], ult[16];
    while (lmaddon_n()) lmaddon_remover(ver(0).chave);
    CHECA(!haArquivo("lm-addon-p1-") && !haArquivo("addon-man-p1-"));
    for (int i = 14; i >= 0; i--) { snprintf(k, sizeof k, "%012x", 0xabc000 + i); snprintf(l, sizeof l, "https://m%02d.test", i); fichaDeFora(1, k, l); }
    lmaddon_recarregar(); CHECA(lmaddon_n() == LMA_MAX);
    listarNomes(); CHECA(nNomes == 16);
    { char lg[200]; rede_url_log("https://m13.test/u/abc/1.jpg", lg, sizeof lg); CHECA(strstr(lg, "m13.test") && !strstr(lg, "abc")); }   // nem o que nao coube aparece no log
    lmaddon_checar_novos(); esperaCheque();
    for (int i = 0; i < LMA_MAX; i++) { snprintf(k, sizeof k, "%012x", 0xabc000 + i); CHECA(!strcmp(ver(i).chave, k)); }
    CHECA(checar("https://n.test").estado == LMC_CHEIO);
    snprintf(ult, sizeof ult, "%012x", 0xabc000 + 12);
    lmaddon_remover(ver(3).chave); CHECA(lmaddon_n() == LMA_MAX && !strcmp(ver(LMA_MAX - 1).chave, ult));
    esperaCheque(); CHECA(ver(LMA_MAX - 1).estado == LMAE_OK);      // e verificado ao entrar
    listarNomes(); CHECA(nNomes == 15);
    lmaddon_remover(ver(0).chave); lmaddon_remover(ver(0).chave); lmaddon_remover(ver(0).chave);
    CHECA(lmaddon_n() == 11); listarNomes(); CHECA(nNomes == 12); }

  // A busca em muitos: cada um tem a sua parte da tela.
  { int por[4] = {0};
    while (lmaddon_n()) lmaddon_remover(ver(0).chave);
    for (int i = 0; i < 4; i++) { snprintf(s, sizeof s, "https://%c.test", "qrst"[i]); checar(s); CHECA(lmaddon_adicionar() == i); }
    lmaddon_buscar("tune"); esperaBusca(); n = lmaddon_achados(a, 60); CHECA(n == 60);
    for (int i = 0; i < n; i++) for (int j = 0; j < 4; j++) por[j] += !strcmp(a[i].chave, ver(j).chave);
    CHECA(por[0] == 15 && por[1] == 15 && por[2] == 15 && por[3] == 15);
    lmaddon_remover(ver(3).chave); lmaddon_buscar("tune"); esperaBusca(); CHECA(lmaddon_achados_n() == 60);
    lmaddon_remover(ver(0).chave); lmaddon_buscar("tune"); esperaBusca(); CHECA(lmaddon_achados_n() == 40); }

  // A song it lists and does not have: another copy of the same song is asked for, never the live one,
  // and the one that played is remembered.
  { LmaQuero d = quero("yt00000077");
    while (lmaddon_n()) lmaddon_remover(ver(0).chave);
    checar("https://v.test"); CHECA(lmaddon_adicionar() == 0);
    pedidos[0] = 0; CHECA(!strcmp(toca(&d), "Addon v") && strstr(pedidos, "/stream/v1") && strstr(pedidos, "/stream/v3") && !strstr(pedidos, "/stream/v2") && ver(0).estado == LMAE_OK);
    pedidos[0] = 0; CHECA(!strcmp(toca(&d), "Addon v") && strstr(pedidos, "/stream/v3") && !strstr(pedidos, "/stream/v1") && !strstr(pedidos, "/search"));
    streamRuim = 1; pedidos[0] = 0; CHECA(!toca(&d)[0] && strstr(pedidos, "/stream/v1") && !strstr(pedidos, "/stream/v2")); streamRuim = 0;
    lmaddon_remover(ver(0).chave); }
  // It wants a token: said as it is, when it is added and when the token expires.
  { LmaQuero d = quero("yt00000078");
    pedeToken = 1; CHECA(checar("https://w.test").estado == LMC_TOKEN); pedeToken = 0;
    checar("https://w.test"); CHECA(lmaddon_adicionar() == 0 && !strcmp(toca(&d), "Addon w"));
    pedeToken = 1; lmaddon_rechecar(ver(0).chave); assentar(); CHECA(ver(0).estado == LMAE_TOKEN && ver(0).pulando);
    lmaddon_recarregar(); CHECA(ver(0).estado == LMAE_TOKEN); pedeToken = 0;
    lmaddon_remover(ver(0).chave); checar("https://s.test"); lmaddon_adicionar(); checar("https://t.test"); CHECA(lmaddon_adicionar() == 1); }

  // Saiu da conta: nada de addon nenhum, de perfil nenhum, fica no aparelho.
  lmaddon_buscar("tune"); esperaBusca(); lmaddon_achados(a, 1); lmaddon_tocou(a[0].it.id); lmaddon_escolher("yt1", ver(0).chave);
  perfil = 3; checar("https://b.test"); CHECA(lmaddon_adicionar() == 0); dados_gravar("legacymusic-outra-p1.txt", "fica\n");
  CHECA(haArquivo("lm-addon-p1-") == 2 && haArquivo("lm-addon-p3-") == 1 && haArquivo("legacymusic-adn-p1") && haArquivo("legacymusic-fonte-p1") && haArquivo("addon-man-p3-"));
  lmaddon_esquecer_todos();
  CHECA(!haArquivo("lm-addon-") && !haArquivo("legacymusic-addon") && !haArquivo("legacymusic-adn") && !haArquivo("legacymusic-fonte") && haArquivo("legacymusic-outra-p1"));
  CHECA(lmaddon_n() == 0 && !lmaddon_achados_n() && !lmaddon_fontes(NULL, 0)); perfil = 1; CHECA(lmaddon_n() == 0);

  // O servidor e o pendrive na mesma ordem: entram na frente, mudam de lugar, desligam e ficam assim.
  { static const LmaCasa CASA = { cTem, cAchar };
    LmaQuero q = quero("casa1");
    LmaToca r;
    lmaddon_definir_casa(&CASA); temSrv = temUsb = achaSrv = 1;
    CHECA(lmaddon_n() == 2 && lmaddon_so_addons() == 0);
    checar("https://b.test"); CHECA(lmaddon_adicionar() == 2);
    CHECA(ver(0).tipo == LMT_SERVIDOR && ver(1).tipo == LMT_USB && ver(2).tipo == LMT_ADDON && ver(0).faixas == 7 && ver(0).ligado);
    CHECA(lmaddon_so_addons() == 1);
    CHECA(lmaddon_resolver(&q, 0, &r, NULL, NULL) == 1 && !strcmp(r.chave, LMA_SRV) && strstr(r.url, "casa.test"));
    lmaddon_mover(LMA_SRV, 2); CHECA(ver(0).tipo == LMT_USB && ver(1).tipo == LMT_ADDON && ver(2).tipo == LMT_SERVIDOR);
    lmaddon_ligar(LMA_SRV, 0); CHECA(!ver(2).ligado);
    CHECA(!lmaddon_resolver(&q, 0, &r, NULL, NULL) || strcmp(r.chave, LMA_SRV));
    CHECA(haArquivo("legacymusic-casa-p1") == 1 && !haArquivo("lm-addon-p1-srv"));   // so deste aparelho
    perfil = 2; CHECA(ver(0).tipo == LMT_SERVIDOR && ver(0).ligado); perfil = 1;
    CHECA(ver(2).tipo == LMT_SERVIDOR && !ver(2).ligado);
    temSrv = 0; CHECA(lmaddon_n() == 2 && ver(0).tipo == LMT_USB); temSrv = 1; CHECA(ver(2).tipo == LMT_SERVIDOR);
    lmaddon_esquecer_todos(); CHECA(!haArquivo("legacymusic-casa")); }
  if (falhas) { printf("lmaddon_rede: %d falha(s)\n", falhas); return 1; }
  printf("lmaddon_rede: ok\n");
  return 0;
}
