// tests/legasync_sair.sh: sair da conta com a LegaSync ligada, com o
// src/legasync.c DE VERDADE e o disco, a conta e o Drive dublados.
//
// O defeito: sair apaga as listas de IPTV do aparelho, e as marcas da LegaSync
// ficavam. Ao entrar de novo, "o arquivo que eu conhecia sumiu" virava
// "apagado agora nesta TV", vencia a copia da conta e as listas sumiam de
// todos os aparelhos. `velho` repete esse caminho (sem legasync_esquecer) para
// o teste provar que ve o defeito.
#include "legasync.h"
#include "iptvfontes.h"
#include "ilha.h"
#include "legadrive.h"
#include "js.h"
#include <SDL2/SDL.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int falhas;
#define CHECA(x) do { if (!(x)) { printf("FALHOU linha %d: %s\n", __LINE__, #x); falhas++; } } while (0)

// --- disco -----------------------------------------------------------------------
static char pasta[400];
static void cam(const char *n, char *d, size_t t) { snprintf(d, t, "%s/%s", pasta, n); }
const char *dados_dir(void) { return pasta; }
int dados_gravar(const char *n, const char *c) { char p[500]; FILE *f; cam(n, p, sizeof p); if (!(f = fopen(p, "wb"))) return 0; fwrite(c, 1, strlen(c), f); fclose(f); return 1; }
char *dados_ler(const char *n) {
  char p[500], *b; long t; FILE *f;
  cam(n, p, sizeof p);
  if (!(f = fopen(p, "rb"))) return NULL;
  fseek(f, 0, SEEK_END); t = ftell(f); rewind(f);
  b = malloc((size_t)t + 1); b[fread(b, 1, (size_t)t, f)] = 0; fclose(f);
  return b;
}
int dados_apagar(const char *n) { char p[500]; cam(n, p, sizeof p); return remove(p) == 0; }
int dados_apagar_prefixo(const char *pre) {
  int n = 0, achou = 1;
  while (achou) {
    DIR *d = opendir(pasta); struct dirent *e;
    for (achou = 0; d && !achou && (e = readdir(d)); ) if (!strncmp(e->d_name, pre, strlen(pre))) achou = dados_apagar(e->d_name);
    if (d) closedir(d);
    n += achou;
  }
  return n;
}
const char *dados_aparelho_id(void) { return "tv"; }
static int tem(const char *n, const char *trecho) { char *s = dados_ler(n); int r = s && strstr(s, trecho); free(s); return r; }

// --- o resto do app --------------------------------------------------------------
static Uint32 relogio = 1000;
Uint32 SDL_GetTicks(void) { return relogio += 20000u; }        // cada passo ja confere os arquivos
static int perfil = 1;
int perfis_ativo(void) { return perfil; }
static const char *quem = "ana";                                // quem esta na conta; "" = ninguem
int sessao_logada(void) { return quem[0] != 0; }
const char *sessao_usuario(void) { return quem; }
int ajustes_legasync_livetv(void) { return 1; }
void ajustes_legasync_livetv_ligar(void) {}
void ajustes_legasync_espelhar(void) {}
char *ajustes_legasync_texto(void) { return NULL; }
int ajustes_legasync_aplicar(const char *s) { (void)s; return 0; }
void ajustes_posteres_recarregar(void) {}
void agenda_recarregar(void) {} void arena_recarregar(void) {} void arteesc_recarregar(void) {} void fil_recarregar(void) {}
void fontepref_recarregar(void) {} void guia_recarregar(int f) { (void)f; } void guia_reler_escolhas(void) {}
const char *i18n(const char *s) { return s; }
void iptv_contas_recarregar(void) {} void legacytube_bib_recarregar(void) {} void lembrete_carregar(int p) { (void)p; }
int iptv_contas(IptvConta *o, int m) { (void)o; (void)m; return 0; }
void legacytube_bib_nome(int p, char *d, size_t n) { snprintf(d, n, "legacytube-p%d.txt", p); }
void lmaddon_recarregar(void) {} void lmaddon_checar_novos(void) {}
void lmaddon_nomes(int p, void (*cb)(void *, const char *), void *u) {
  DIR *d = opendir(pasta); struct dirent *e;
  (void)p;
  while (d && (e = readdir(d))) if (!strncmp(e->d_name, "lm-addon-", 9)) cb(u, e->d_name);
  if (d) closedir(d);
}
void ltv_urls_carregar(int p) { (void)p; } void ltv_pref_carregar(int p) { (void)p; }
void m3u_fontes_invalidar(void) {} void xtream_fontes_invalidar(void) {} void stalker_fontes_invalidar(void) {} void sorg_recarregar(void) {}
void sync_marcar_ajustes_sujos(void) {}
void ilha_avisar(const char *c, int e, const char *i, const char *t, unsigned ms, int a) { (void)c; (void)e; (void)i; (void)t; (void)ms; (void)a; }
// O Google Drive: uma rodada traz `noDrive` e guarda a hora em que acabou.
static int drive, rodadas; static const char *noDrive;
int legadrive_ligado(void) { return drive; }
void legadrive_carregar(void) {}
int lgd_conta_ativa(int s) { (void)s; return drive; }
int legadrive_baixar(int p, char **r, char *id, size_t n, int conta) { (void)p; (void)conta; snprintf(id, n, "x"); *r = noDrive ? strdup(noDrive) : NULL; __atomic_add_fetch(&rodadas, 1, __ATOMIC_SEQ_CST); return 1; }
int legadrive_enviar(int p, const char *id, const char *t, int conta) { (void)p; (void)id; (void)t; (void)conta; return 1; }

// --- roteiro ---------------------------------------------------------------------
static const char *CONTAS = "next\t2\naccount\t1\t2\t1\tCasa\n", *M3U = "url\thttp://a.test/1.m3u\n", *ADN = "addon1\nurl\thttps://a.test/chave-da-ana\n";
static char *blob(const char *copia) { size_t n = strlen(copia ? copia : "") + 40; char *s = malloc(n); if (copia) snprintf(s, n, "{\"legasync_v1\":%s}", copia); else snprintf(s, n, "{}"); return s; }
static void chega(const char *copia) { char *b = blob(copia); legasync_aplicar_blob(b); free(b); }
// A copia que sobe agora, sobre a da conta. Quem chama libera.
static char *sobe(const char *conta) { char *b = blob(conta), *c = legasync_exportar(b); free(b); return c; }
static int naCopia(const char *c, const char *trecho) { return c && strstr(c, trecho) != NULL; }
static int iptvDa(const char *copia) { return copia && strstr(copia, "1.m3u") != NULL; }
// A pessoa, com as listas dela nesta TV; devolve a copia que a conta guarda.
static char *umaPessoa(void) {
  char *c;
  dados_apagar_prefixo("l"); dados_apagar_prefixo("m3u");   // livetv-, lm-addon-, legasync-, m3u-
  chega(NULL);
  dados_gravar("livetv-contas-p1.txt", CONTAS); dados_gravar("m3u-p1-s1.txt", M3U); dados_gravar("lm-addon-p1-aaaaaaaaaaaa.txt", ADN);
  legasync_passo();
  c = legasync_exportar(NULL);
  CHECA(iptvDa(c) && strstr(c, "chave-da-ana"));
  return c;
}
// O que sync_esquecer_usuario apaga (iptv_contas_esquecer_todas, lmaddon_esquecer_todos).
static void apagarDela(void) { dados_apagar_prefixo("livetv-contas-p"); dados_apagar_prefixo("m3u-p"); dados_apagar_prefixo("lm-addon-"); }
// Ajustes > Sair da conta (AJ_SAIR e sync_esquecer_usuario).
static void sair(void) { quem = ""; legasync_esquecer(); apagarDela(); legasync_esquecer(); }
// Uma TV que ficou fora da conta com a versao antiga, e esta agora acabou de abrir.
static int abriuFora(void) {
  char *casa = umaPessoa(), *c;
  apagarDela();                                             // a versao antiga: so as listas saiam, as marcas ficavam
  { char *e = dados_ler("legasync-p1.txt"), *k = e ? strstr(e, "conta\t") : NULL, *f = k ? strchr(k, '\n') : NULL;
    CHECA(e && f); if (f) memmove(k, f + 1, strlen(f + 1) + 1); if (e) dados_gravar("legasync-p1.txt", e); free(e); }
  legasync_passo(); chega(casa); legasync_passo();
  c = sobe(casa); CHECA(tem("m3u-p1-s1.txt", "a.test") && iptvDa(c) && naCopia(c, "chave-da-ana"));
  free(c); free(casa);
  if (falhas) printf("legasync_sair (abriu fora da conta): %d falha(s)\n", falhas); else printf("legasync_sair (abriu fora da conta): ok\n");
  return falhas != 0;
}

int main(int argc, char **argv) {
  char *casa, *b, *volta, *outra;
  int k;
  if (argc < 2) return 2;
  snprintf(pasta, sizeof pasta, "%s", argv[1]);
  if (argc > 2) { quem = ""; legasync_passo(); quem = "ana"; return abriuFora(); }
  // 1. O defeito, como era: as marcas ficam, e a conta perde as listas.
  casa = umaPessoa(); apagarDela(); chega(casa); legasync_passo();
  b = blob(casa); volta = legasync_exportar(b);
  CHECA(!tem("m3u-p1-s1.txt", "a.test") && !iptvDa(volta));
  free(b); free(volta); free(casa);
  // 2. Saindo pelo caminho certo, a mesma pessoa entra de novo e tem tudo.
  casa = umaPessoa(); legasync_esquecer(); apagarDela();
  legasync_ajuste_mudou();                                  // nada guardado da conta de antes
  CHECA(!tem("m3u-p1-s1.txt", "a.test") && !tem("legasync-p1.txt", "m3u"));
  legasync_passo(); chega(casa); legasync_passo();
  CHECA(tem("m3u-p1-s1.txt", "a.test") && tem("livetv-contas-p1.txt", "Casa") && tem("lm-addon-p1-aaaaaaaaaaaa.txt", "chave-da-ana"));
  b = blob(casa); volta = legasync_exportar(b); CHECA(iptvDa(volta)); free(b); free(volta);
  // 3. Outra pessoa entra: a copia dela vale, e nada da anterior vai para ela.
  outra = strdup("{\"v\":3,\"t\":5,\"h\":\"0\",\"de\":\"x\",\"arquivos\":{\"livetv-contas-p{P}.txt\":\"next\\t2\\naccount\\t1\\t2\\t1\\tOutra\\n\",\"m3u-p{P}-s1.txt\":\"url\\thttp://b.test/9.m3u\\n\"},\"marcas\":{\"livetv-contas-p{P}.txt\":\"1:5\",\"m3u-p{P}-s1.txt\":\"1:5\"}}");
  legasync_esquecer(); apagarDela(); chega(outra); legasync_passo();
  CHECA(tem("m3u-p1-s1.txt", "b.test"));
  b = blob(outra); volta = legasync_exportar(b);
  CHECA(volta && strstr(volta, "b.test") && !strstr(volta, "a.test") && !strstr(volta, "chave-da-ana"));
  free(b); free(volta); free(outra);
  // 4. Uma copia do Drive que ja tinha chegado quando a pessoa saiu nao entra.
  quem = "ana"; legasync_esquecer(); apagarDela(); drive = 1; noDrive = casa; relogio = 100000;
  legasync_passo();
  for (k = 0; k < 400 && !__atomic_load_n(&rodadas, __ATOMIC_SEQ_CST); k++) usleep(5000);
  usleep(50000);
  legasync_esquecer(); drive = 0; legasync_passo();
  CHECA(rodadas == 1 && !tem("m3u-p1-s1.txt", "a.test"));
  free(casa);
  // 6. O que ela mudou e ainda nao tinha subido vale quando ELA volta: a biblioteca
  // e o guia ficam no aparelho. As listas voltam da conta.
  { char *c; const char *BIB = "legacytube-p1.txt", *FAV = "guia-ltv-fav-p1.txt";
    dados_apagar(BIB); dados_apagar(FAV); casa = umaPessoa(); free(casa);
    dados_gravar(BIB, "bib antiga\n"); dados_gravar(FAV, "fav antigo\n"); legasync_passo(); casa = sobe(NULL); CHECA(naCopia(casa, "bib antiga") && naCopia(casa, "fav antigo"));
    dados_gravar(BIB, "bib nova\n"); legasync_passo();                       // marcada, e nao subiu
    dados_gravar(FAV, "fav novo\n");                                         // nem marcada: nos ultimos segundos
    sair(); CHECA(tem("legasync-p1.txt", "legacytube-") && !tem("legasync-p1.txt", "m3u-") && !tem("legasync-p1.txt", "lm-addon-") && !tem("legasync-p1.txt", "ana"));
    quem = "ana"; legasync_passo(); CHECA(!(c = sobe(casa))); free(c);      // antes de ler a conta, nada sobe
    chega(casa); legasync_passo(); c = sobe(casa);
    CHECA(tem(BIB, "bib nova") && tem(FAV, "fav novo") && tem("m3u-p1-s1.txt", "a.test"));
    CHECA(naCopia(c, "bib nova") && naCopia(c, "fav novo") && iptvDa(c) && naCopia(c, "chave-da-ana")); free(c);
    // Ela esvaziou a biblioteca antes de sair: continua vazia.
    dados_apagar(BIB); legasync_passo(); sair(); quem = "ana"; legasync_passo(); chega(casa); legasync_passo(); c = sobe(casa);
    CHECA(!tem(BIB, "bib") && !naCopia(c, "bib antiga") && tem(FAV, "fav novo")); free(c);
    // Fora da conta, uma lista nova pega o mesmo nome e a biblioteca muda: a conta vence.
    dados_gravar(BIB, "bib antiga\n"); legasync_passo(); free(casa); casa = sobe(NULL);
    sair(); dados_gravar("livetv-contas-p1.txt", "next\t2\naccount\t1\t2\t1\tVisita\n"); dados_gravar("m3u-p1-s1.txt", "url\thttp://visita.test/2.m3u\n"); dados_gravar(BIB, "bib da visita\n");
    legasync_passo(); quem = "ana"; legasync_passo(); chega(casa); legasync_passo(); c = sobe(casa);
    CHECA(tem("m3u-p1-s1.txt", "a.test") && tem("livetv-contas-p1.txt", "Casa") && tem(BIB, "bib antiga"));
    CHECA(iptvDa(c) && !naCopia(c, "visita")); free(c);
    // 7. OUTRA pessoa entra: as marcas da ana, mais novas, nao valem contra a conta dela.
    dados_gravar(BIB, "bib da ana\n"); legasync_passo(); sair(); quem = "bia";
    outra = strdup("{\"v\":3,\"t\":5,\"h\":\"0\",\"de\":\"x\",\"arquivos\":{\"legacytube-p{P}.txt\":\"bib da bia\\n\",\"livetv-contas-p{P}.txt\":\"next\\t2\\naccount\\t1\\t2\\t1\\tOutra\\n\",\"m3u-p{P}-s1.txt\":\"url\\thttp://b.test/9.m3u\\n\"},\"marcas\":{\"legacytube-p{P}.txt\":\"1:5\",\"livetv-contas-p{P}.txt\":\"1:5\",\"m3u-p{P}-s1.txt\":\"1:5\"}}");
    legasync_passo(); chega(outra); legasync_passo(); c = sobe(outra);
    CHECA(tem(BIB, "bib da bia") && tem("m3u-p1-s1.txt", "b.test") && naCopia(c, "bib da bia") && naCopia(c, "b.test") && !naCopia(c, "bib da ana") && !naCopia(c, "a.test")); free(c);
    // 8. A sessao foi recusada e outra pessoa entrou SEM "Sair": idem, nos dois sentidos.
    quem = ""; legasync_passo(); quem = "ana"; legasync_passo(); CHECA(!(c = sobe(casa))); free(c); chega(casa); legasync_passo(); c = sobe(casa);
    CHECA(tem(BIB, "bib antiga") && tem("m3u-p1-s1.txt", "a.test") && !naCopia(c, "bib da bia") && !naCopia(c, "b.test")); free(c);
    // E a MESMA pessoa: nada se perde.
    dados_gravar(BIB, "bib mais nova\n"); legasync_passo(); quem = ""; legasync_passo(); quem = "ana"; chega(casa); legasync_passo(); c = sobe(casa);
    CHECA(tem(BIB, "bib mais nova") && naCopia(c, "bib mais nova")); free(c);
    free(casa); free(outra); }
  // 9. Dois perfis: ela sai pelo perfil 1, e o que mudou no 2 tambem vale quando volta.
  { char *c, *dois;
    quem = "ana"; dados_apagar_prefixo("l"); dados_apagar_prefixo("m3u"); dados_apagar_prefixo("guia");
    perfil = 2; chega(NULL); dados_gravar("livetv-contas-p2.txt", CONTAS); dados_gravar("m3u-p2-s1.txt", M3U); dados_gravar("legacytube-p2.txt", "bib dois\n");
    legasync_passo(); dois = sobe(NULL); CHECA(iptvDa(dois) && naCopia(dois, "bib dois"));
    dados_gravar("legacytube-p2.txt", "bib dois nova\n"); legasync_passo();
    perfil = 1; chega(NULL); legasync_passo(); sair();
    CHECA(tem("legasync-p2.txt", "legacytube-") && !tem("legasync-p2.txt", "m3u-") && !tem("m3u-p2-s1.txt", "a.test"));
    quem = "ana"; perfil = 2; legasync_passo(); CHECA(!(c = sobe(dois))); free(c); chega(dois); legasync_passo(); c = sobe(dois);
    CHECA(tem("m3u-p2-s1.txt", "a.test") && tem("legacytube-p2.txt", "bib dois nova") && naCopia(c, "bib dois nova") && iptvDa(c));
    free(c); free(dois); perfil = 1; }
  // 10. Tabela cheia de marcas de apagado: o arquivo novo toma a mais velha.
  { static LsCopia c; LsArq *e; char g[64];
    for (k = 0; k < LS_MAX_ENT; k++) { snprintf(g, sizeof g, "m3u-p{P}-s%d.txt", k); e = ls_por(&c, g); e->h = k == 3 ? 7 : 0; e->t = 1000 + (k == 5 ? -900 : k); }
    CHECA(!ls_por(&c, "novo") && (e = ls_por_vivo(&c, "novo")) && e == &c.a[5] && !e->t && !ls_achar(&c, "m3u-p{P}-s5.txt") && ls_achar(&c, "m3u-p{P}-s3.txt") && c.n == LS_MAX_ENT);
    for (k = 0; k < LS_MAX_ENT; k++) c.a[k].h = 7;
    CHECA(!ls_por_vivo(&c, "outro") && ls_por_vivo(&c, "novo")); }
  if (falhas) { printf("legasync_sair: %d falha(s)\n", falhas); return 1; }
  printf("legasync_sair: ok\n");
  return 0;
}
