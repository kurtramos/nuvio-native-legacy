// tests/legasync_sair.sh: sair da conta com a LegaSync ligada, com o
// src/legasync.c e o src/legadrive.c DE VERDADE e o disco, a conta e o Google
// dublados.
//
// O defeito: sair apaga as listas de IPTV do aparelho, e as marcas da LegaSync
// ficavam. Ao entrar de novo, "o arquivo que eu conhecia sumiu" virava
// "apagado agora nesta TV", vencia a copia da conta e as listas sumiam de
// todos os aparelhos. `velho` repete esse caminho (sem legasync_esquecer) para
// o teste provar que ve o defeito.
//
// O Google Drive sai junto com a pessoa: ligado, ele trazia as listas dela de
// volta depois de sair, e a proxima pessoa lia e escrevia no Drive dela.
#include "legasync.h"
#include "iptvfontes.h"
#include "ilha.h"
#include "legadrive.h"
#include "js.h"
#include "rede.h"
#include <SDL2/SDL.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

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
static int quantos(const char *pre) { DIR *d = opendir(pasta); struct dirent *e; int n = 0; while (d && (e = readdir(d))) n += !strncmp(e->d_name, pre, strlen(pre)); if (d) closedir(d); return n; }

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

// --- o Google dublado --------------------------------------------------------------
// O legadrive.c de verdade fala com este servidor. Duas contas Google, a da ana e a
// da bia: o token diz de quem e o pedido, e cada uma guarda a sua copia. `prende`
// segura a resposta do proximo pedido com esse trecho no endereco (soltar), para a
// pessoa sair da conta com ele no ar.
enum { ANA, BIA };
static const char *const TOK[2] = { "tok-ana", "tok-bia" };
static char *noDrive[2];                                        // a copia no Drive de cada uma; NULL = nenhuma
static int pedidos[2], aprova, preso;
static const char *prende;
static void segurar(const char *onde) { if (prende && strstr(onde, prende)) { prende = NULL; fio_preso(&preso); } }
static void soltar(void) { fio_mudar(&preso, 0); assentar(); }
char *rede_postar_st(const char *url, int seg, const char *const *cab, const char *corpo, int *st) {
  char b[200]; int c = strstr(corpo, TOK[BIA]) ? BIA : ANA;
  (void)seg; (void)cab;
  *st = 200;
  if (strstr(url, "device/code")) return strdup("{\"user_code\":\"AAAA\",\"verification_url\":\"g.test\",\"device_code\":\"dev\",\"interval\":0,\"expires_in\":600}");
  if (strstr(corpo, "device_code=dev")) { segurar("login"); c = aprova; }   // o celular aprovou
  snprintf(b, sizeof b, "{\"refresh_token\":\"%s\",\"access_token\":\"%s\",\"expires_in\":3600}", TOK[c], TOK[c]);
  return strdup(b);
}
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  int c = strstr(p->cabecalhos[0], TOK[BIA]) ? BIA : ANA;
  const char *t = "{\"id\":\"copia\"}";
  pedidos[c]++;
  segurar(p->url);
  if (strstr(p->url, "/about")) t = c == BIA ? "{\"user\":{\"emailAddress\":\"b@g.test\"}}" : "{\"user\":{\"emailAddress\":\"a@g.test\"}}";
  else if (strstr(p->url, "alt=media")) t = noDrive[c];
  else if (strstr(p->url, "/files?q=")) t = !strstr(p->url, "legasync-livetv") ? "{\"files\":[{\"id\":\"pasta\"}]}" : noDrive[c] ? "{\"files\":[{\"id\":\"copia\"}]}" : "{\"files\":[]}";
  else if (strstr(p->url, "/upload/")) {                        // em partes, a copia e a segunda
    const char *s = p->corpo, *f = strstr(s, "\r\n--nvlegasync--");
    if (f) s = strstr(strstr(s, "\r\n\r\n") + 4, "\r\n\r\n") + 4;
    free(noDrive[c]); noDrive[c] = strndup(s, f ? (size_t)(f - s) : strlen(s));
  }
  r->status = 200; r->corpo = strdup(t); r->n_corpo = strlen(t);
  return 1;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); r->corpo = NULL; r->n_corpo = 0; }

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
// Alguns minutos com o app aberto: as rodadas do Drive (a cada 5 min) acabam e entram.
static void minutos(void) { for (int i = 0; i < 40; i++) { legasync_passo(); assentar(); } }
static void ligar(int servico, int conta) { aprova = conta; lgd_comecar(servico); assentar(); }
static void guardarNoDrive(int c, const char *copia) { free(noDrive[c]); noDrive[c] = copia ? strdup(copia) : NULL; }
static int contasDe(int servico) { LgdConta l[8]; return lgd_contas(servico, l, 8); }
static int semDrive(void) { return !legadrive_ligado() && legadrive_estado() == LGD_PARADO && !contasDe(LGD_DRIVE) && !quantos("legadrive") && !tem("contas-google.txt", "\tdrive\t"); }

// O Google Drive sai com a pessoa. `outra` e a copia que a conta da bia guarda.
static void oDrive(const char *outra) {
  static const char *const NO_AR[] = { "files?q=", "alt=media", "/upload/" };
  char *casa, *nova, *c; int n;
  quem = "ana"; casa = umaPessoa();
  // 11. Duas contas do Drive e uma do YouTube: saem as do Drive, so desta TV.
  guardarNoDrive(ANA, NULL); guardarNoDrive(BIA, NULL);
  ligar(LGD_YOUTUBE, ANA); ligar(LGD_DRIVE, BIA); ligar(LGD_DRIVE, ANA); minutos();
  CHECA(contasDe(LGD_DRIVE) == 2 && quantos("legadrive-") == 2 && iptvDa(noDrive[ANA]) && naCopia(noDrive[ANA], "chave-da-ana"));
  dados_gravar("legadrive-77.txt", "tok-solto\n");              // um login que o app nao acabou de guardar
  sair(); CHECA(semDrive());
  CHECA(legadrive_tem_youtube() && contasDe(LGD_YOUTUBE) == 1 && quantos("ytconta-token-") == 1 && tem("contas-google.txt", "\tyoutube\t"));
  n = pedidos[ANA] + pedidos[BIA]; minutos();                   // na tela de login
  CHECA(pedidos[ANA] + pedidos[BIA] == n && !tem("m3u-p1-s1.txt", "a.test") && iptvDa(noDrive[ANA]));
  // A bia entra: nada vem do Drive da ana, e nada dela vai para la.
  quem = "bia"; minutos(); chega(outra); minutos();
  CHECA(pedidos[ANA] + pedidos[BIA] == n && tem("m3u-p1-s1.txt", "b.test") && iptvDa(noDrive[ANA]) && !naCopia(noDrive[ANA], "b.test"));
  // E liga o dela, que ja tinha uma copia: a de sempre, primeiro a de la.
  guardarNoDrive(BIA, outra); ligar(LGD_DRIVE, BIA); minutos();
  CHECA(legadrive_ligado() && contasDe(LGD_DRIVE) == 1 && tem("m3u-p1-s1.txt", "b.test") && naCopia(noDrive[BIA], "b.test") && !naCopia(noDrive[BIA], "a.test"));
  sair(); CHECA(semDrive());
  // 12. Sair com uma rodada no ar, presa em cada um dos pedidos dela.
  for (unsigned i = 0; i < sizeof NO_AR / sizeof *NO_AR; i++) {
    quem = "ana"; legasync_passo(); chega(casa); guardarNoDrive(ANA, casa); ligar(LGD_DRIVE, ANA); minutos();
    CHECA(tem("m3u-p1-s1.txt", "a.test"));
    preso = 1; prende = NO_AR[i]; dados_gravar("legacytube-p1.txt", i & 1 ? "bib um\n" : "bib dois\n"); minutos();
    CHECA(!prende);                                             // o pedido saiu, e esta preso
    n = pedidos[ANA]; sair(); quem = "bia"; minutos(); chega(outra); minutos(); soltar(); minutos();
    CHECA(semDrive() && pedidos[ANA] == n && tem("m3u-p1-s1.txt", "b.test"));
    CHECA(iptvDa(noDrive[ANA]) && !naCopia(noDrive[ANA], "b.test")); sair();
  }
  // 13. Sair com um login a espera do codigo, e o celular aprovar depois: nao entra.
  for (int ja = 0; ja < 2; ja++) {
    quem = "ana"; if (ja) ligar(LGD_DRIVE, BIA);
    preso = 1; prende = "login"; aprova = ANA; legadrive_comecar(); assentar(); CHECA(!prende);
    if (ja) legadrive_cancelar();                               // Voltar na tela do codigo, e so entao sair
    sair(); soltar(); CHECA(semDrive());
    ligar(LGD_DRIVE, ANA); CHECA(legadrive_ligado()); sair();   // depois disso, um login novo entra
  }
  // 14. A ana volta e liga o Drive de novo: nada dela se perde, na conta nem no Drive.
  for (int antes = 0; antes < 2; antes++) {                     // antes: o Drive primeiro, a conta depois
    quem = "ana"; legasync_passo(); if (!antes) { chega(casa); minutos(); }
    guardarNoDrive(ANA, casa); ligar(LGD_DRIVE, ANA); minutos(); if (antes) chega(casa);
    minutos(); c = sobe(casa);
    CHECA(tem("m3u-p1-s1.txt", "a.test") && tem("lm-addon-p1-aaaaaaaaaaaa.txt", "chave-da-ana") && iptvDa(c) && naCopia(c, "chave-da-ana") && iptvDa(noDrive[ANA]) && naCopia(noDrive[ANA], "chave-da-ana"));
    free(c); sair();
  }
  // Uma copia velha no Drive nao desfaz o que mudou na conta enquanto ele estava fora.
  quem = "ana"; legasync_passo(); chega(casa); legasync_passo(); dados_gravar("m3u-p1-s1.txt", "url\thttp://novo.test/1.m3u\n"); legasync_passo(); nova = sobe(casa);
  guardarNoDrive(ANA, casa); ligar(LGD_DRIVE, ANA); minutos(); c = sobe(nova); CHECA(naCopia(c, "novo.test")); free(c);
  chega(nova); minutos(); CHECA(tem("m3u-p1-s1.txt", "novo.test") && naCopia(noDrive[ANA], "novo.test"));
  sair(); CHECA(semDrive() && legadrive_tem_youtube());
  free(nova); free(casa); guardarNoDrive(ANA, NULL); guardarNoDrive(BIA, NULL);
}
// O login antigo, do Drive e do YouTube juntos, que esta TV ainda nao separou: o
// Drive sai, e a conta do YouTube passa a ter o dela.
static int loginJunto(void) {
  dados_gravar("legadrive.txt", "tok-ana\nscope https://www.googleapis.com/auth/drive.file https://www.googleapis.com/auth/youtube\n");
  sair();
  CHECA(semDrive() && legadrive_tem_youtube() && contasDe(LGD_YOUTUBE) == 1 && quantos("ytconta-token-") == 1);
  if (falhas) printf("legasync_sair (login antigo): %d falha(s)\n", falhas); else printf("legasync_sair (login antigo): ok\n");
  return falhas != 0;
}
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
  if (argc > 2 && !strcmp(argv[2], "junto")) return loginJunto();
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
  // 4. Uma copia do Drive que ja tinha chegado quando a pessoa saiu nao entra, e as
  // rodadas seguintes nao a trazem de volta.
  quem = "ana"; legasync_esquecer(); apagarDela(); guardarNoDrive(ANA, casa); ligar(LGD_DRIVE, ANA);
  legasync_passo(); assentar(); CHECA(pedidos[ANA] > 1);
  sair(); minutos();
  CHECA(!tem("m3u-p1-s1.txt", "a.test"));
  quem = "ana";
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
    quem = ""; sair(); oDrive(outra);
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
