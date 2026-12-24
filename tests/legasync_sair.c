// tests/legasync_sair.sh: sair da conta com a LegaSync ligada, e outra pessoa entrar
// sem ninguem ter saido, com o src/legasync.c, o src/legadrive.c, o src/contadona.c e o
// src/contacache.c DE VERDADE e o disco, a conta e o Google dublados.
//
// O defeito: sair apaga as listas de IPTV do aparelho, e as marcas da LegaSync
// ficavam. Ao entrar de novo, "o arquivo que eu conhecia sumiu" virava
// "apagado agora nesta TV", vencia a copia da conta e as listas sumiam de
// todos os aparelhos. `velho` repete esse caminho (sem legasync_esquecer) para
// o teste provar que ve o defeito.
//
// O Google Drive sai junto com a pessoa: ligado, ele trazia as listas dela de
// volta depois de sair, e a proxima pessoa lia e escrevia no Drive dela.
//
// E quando a sessao e recusada, ninguem sai: fica tudo aqui, para quando ela entrar de
// novo. Se quem entra e outra pessoa, o que era da primeira sai nessa hora.
#include "legasync.h"
#include "contacache.h"
#include "contadona.h"
#include "iptvfontes.h"
#include "ilha.h"
#include "legadrive.h"
#include "js.h"
#include "rede.h"
#include <SDL2/SDL.h>
#include <dirent.h>
#include <setjmp.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int falhas;
#define CHECA(x) do { if (!(x)) { printf("FALHOU linha %d: %s\n", __LINE__, #x); falhas++; } } while (0)

// --- disco -----------------------------------------------------------------------
static char pasta[400];
static void cam(const char *n, char *d, size_t t) { snprintf(d, t, "%s/%s", pasta, n); }
const char *dados_dir(void) { return pasta; }
static int cheio;                                              // disco cheio: nada e gravado
int dados_gravar(const char *n, const char *c) { char p[500]; FILE *f; cam(n, p, sizeof p); if (cheio || !(f = fopen(p, "wb"))) return 0; fwrite(c, 1, strlen(c), f); fclose(f); return 1; }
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
static time_t hora = 1800000000;                               // a hora da LegaSync (legasync_sair.sh)
Uint32 SDL_GetTicks(void) { hora += 20; return relogio += 20000u; }   // cada passo ja confere os arquivos
time_t horaDoTeste(time_t *t) { if (t) *t = hora; return hora; }
static int perfil = 1;
int perfis_ativo(void) { return perfil; }
static const char *quem = "ana";                                // quem esta na conta; "" = ninguem
int sessao_logada(void) { return quem[0] != 0; }
// Um quadro do app: na tela de login app_atualizar volta antes de legasync_passo. E
// abrir o app: legasync_iniciar vem depois da sessao guardada e antes de tudo (app_iniciar).
static void passo(void) { if (quem[0]) legasync_passo(); }
static void abrir(void) { legasync_iniciar(); }
const char *sessao_usuario(void) { return quem; }
// O ajuste da LegaSync, e os que viajam: "cor" e do perfil, "relogio" e um por TV, e
// "novo" so a versao nova do app tem. Sem comAjustes, nenhum. `editando`: os de outro perfil.
static int ligada = 1, editando, comAjustes, versaoNova, cor[3], um, novo;
int ajustes_legasync_livetv(void) { return ligada; }
void ajustes_legasync_livetv_ligar(void) { ligada = 1; }
int ajustes_edicao_perfil(void) { return editando; }
void ajustes_legasync_espelhar(void) {}
char *ajustes_legasync_texto(void) {
  char b[80];
  if (!comAjustes || editando) return NULL;
  snprintf(b, sizeof b, versaoNova ? "cor %d\nrelogio %d\nnovo %d\n" : "cor %d\nrelogio %d\n", cor[perfil], um, novo);
  return strdup(b);
}
int ajustes_legasync_aplicar(const char *s) {
  const char *t; int antes = cor[perfil] * 100 + um * 10 + novo;
  if ((t = strstr(s, "cor "))) cor[perfil] = atoi(t + 4);
  if ((t = strstr(s, "relogio "))) um = atoi(t + 8);
  if (versaoNova && (t = strstr(s, "novo "))) novo = atoi(t + 5);
  return antes != cor[perfil] * 100 + um * 10 + novo;
}
void ajustes_legasync_impressoes(unsigned long long *chaves, unsigned long long *doPerfil) { *chaves = versaoNova ? 3 : 2; *doPerfil = 1 + (unsigned)cor[perfil] * 10 + (versaoNova ? (unsigned)novo : 0); }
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
static long long marcaNa(const char *copia, const char *g) { static LsCopia c; LsArq *e; long long t; if (!copia || !ls_copia_ler(copia, &c)) return -9; e = ls_achar(&c, g); t = e ? e->t : -9; ls_copia_limpar(&c); return t; }
// Outro aparelho, que ficou fechado com a copia `dele`, abre: o que ele passa a ter.
static char *outroAparelho(const char *dele, const char *conta, const char *g) {
  static LsCopia a, b; LsArq *e; char *r = NULL;
  if (ls_copia_ler(dele, &a) && ls_copia_ler(conta, &b)) { ls_mesclar(&a, &b); e = ls_achar(&a, g); if (e && e->c) r = strdup(e->c); }
  ls_copia_limpar(&a); ls_copia_limpar(&b);
  return r;
}
// A pessoa, com as listas dela nesta TV; devolve a copia que a conta guarda.
static char *umaPessoa(void) {
  char *c;
  dados_apagar_prefixo("l"); dados_apagar_prefixo("m3u");   // livetv-, lm-addon-, legasync-, m3u-
  chega(NULL);
  dados_gravar("livetv-contas-p1.txt", CONTAS); dados_gravar("m3u-p1-s1.txt", M3U); dados_gravar("lm-addon-p1-aaaaaaaaaaaa.txt", ADN);
  passo();
  c = legasync_exportar(NULL);
  CHECA(iptvDa(c) && strstr(c, "chave-da-ana"));
  return c;
}
// O que sync_esquecer_usuario apaga (iptv_contas_esquecer_todas, lmaddon_esquecer_todos).
static void apagarDela(void) { dados_apagar_prefixo("livetv-contas-p"); dados_apagar_prefixo("m3u-p"); dados_apagar_prefixo("lm-addon-"); }
// Ajustes > Sair da conta (AJ_SAIR e sync_esquecer_usuario).
static void sair(void) { quem = ""; legasync_esquecer(); apagarDela(); legasync_esquecer(); }
// Alguns minutos com o app aberto: as rodadas do Drive (a cada 5 min) acabam e entram.
static void minutos(void) { for (int i = 0; i < 40; i++) { passo(); assentar(); } }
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
    quem = "ana"; passo(); chega(casa); guardarNoDrive(ANA, casa); ligar(LGD_DRIVE, ANA); minutos();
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
    quem = "ana"; passo(); if (!antes) { chega(casa); minutos(); }
    guardarNoDrive(ANA, casa); ligar(LGD_DRIVE, ANA); minutos(); if (antes) chega(casa);
    minutos(); c = sobe(casa);
    CHECA(tem("m3u-p1-s1.txt", "a.test") && tem("lm-addon-p1-aaaaaaaaaaaa.txt", "chave-da-ana") && iptvDa(c) && naCopia(c, "chave-da-ana") && iptvDa(noDrive[ANA]) && naCopia(noDrive[ANA], "chave-da-ana"));
    free(c); sair();
  }
  // Uma copia velha no Drive nao desfaz o que mudou na conta enquanto ele estava fora.
  quem = "ana"; passo(); chega(casa); passo(); dados_gravar("m3u-p1-s1.txt", "url\thttp://novo.test/1.m3u\n"); passo(); nova = sobe(casa);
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
// O estado como a 2.0.9.104 gravava: as marcas, sem dizer de quem sao.
static void semDono(int p) {
  char n[40], *e, *k, *z;
  snprintf(n, sizeof n, "legasync-p%d.txt", p);
  e = dados_ler(n); k = e ? strstr(e, "conta\t") : NULL; z = k ? strchr(k, '\n') : NULL;
  CHECA(z); if (z) { memmove(k, z + 1, strlen(z + 1) + 1); dados_gravar(n, e); }
  free(e);
}
// 15. A TV vem dessa versao, que ao sair tirava as listas e deixava as marcas. Dois
// perfis, com listas e biblioteca. `como`: 0 nunca saiu; 1 saiu, e a versao nova abre na
// tela de login; 2 saiu e entrou de novo ainda na antiga; 3 idem, e quem entra e outra
// pessoa. O perfil 2 so e aberto depois de fechar e abrir o app outra vez.
static void atualizou(int como) {
  static const char *const B = "legacytube-p{P}.txt";
  char *casa[3] = { NULL, NULL, NULL }, *c, n[40]; int bia = como == 3;
  quem = "ana"; dados_apagar_prefixo("l"); dados_apagar_prefixo("m3u"); dados_apagar_prefixo("guia");
  for (perfil = 1; perfil <= 2; perfil++) {
    chega(NULL);
    snprintf(n, sizeof n, "livetv-contas-p%d.txt", perfil); dados_gravar(n, CONTAS);
    snprintf(n, sizeof n, "m3u-p%d-s1.txt", perfil); dados_gravar(n, M3U);
    snprintf(n, sizeof n, "legacytube-p%d.txt", perfil); dados_gravar(n, "bib da ana\n");
    passo(); casa[perfil] = sobe(NULL); CHECA(iptvDa(casa[perfil]) && marcaNa(casa[perfil], B) > 1);
    semDono(perfil);
  }
  if (como) apagarDela();
  if (como == 1) quem = "";
  abrir();
  CHECA(quantos("legasync-p") == (como ? 0 : 2));
  // Nunca saiu: as marcas passam a dizer de quem sao nos dois perfis. Ela sai com o 2 na
  // tela, volta e abre o 1: nem as listas nem a marca da biblioteca se perdem.
  if (!como) { CHECA(tem("legasync-p1.txt", "conta\t") && tem("legasync-p2.txt", "conta\t")); perfil = 2; passo(); sair(); }
  quem = bia ? "bia" : "ana";
  for (perfil = 1; perfil <= 2; perfil++) {
    abrir(); passo(); chega(casa[perfil]); passo(); c = sobe(casa[perfil]);
    snprintf(n, sizeof n, "m3u-p%d-s1.txt", perfil);
    CHECA(tem(n, "a.test") && iptvDa(c) && naCopia(c, "bib da ana") && marcaNa(c, B) >= marcaNa(casa[perfil], B) && marcaNa(c, "m3u-p{P}-s1.txt") >= marcaNa(casa[perfil], "m3u-p{P}-s1.txt"));
    free(c); free(casa[perfil]);
  }
  perfil = 1; sair();
}
// 16. Outra pessoa usou a TV no meio: a biblioteca da ana continua na conta com a marca
// dela, e a copia velha do celular, que estava fechado, nao vence a nova.
static void outraNoMeio(void) {
  static const char *const B = "legacytube-p{P}.txt", *const ARQ = "legacytube-p1.txt";
  char *velha, *nova, *c, *no;
  quem = "ana"; free(umaPessoa()); dados_gravar(ARQ, "bib um\n"); passo(); velha = sobe(NULL);
  dados_gravar(ARQ, "bib dois\n"); passo(); nova = sobe(velha); CHECA(marcaNa(nova, B) > marcaNa(velha, B) && marcaNa(velha, B) > 1);
  sair(); quem = "bia"; passo(); chega(NULL); passo(); sair();   // a conta dela nao tem biblioteca
  quem = "ana"; passo(); chega(nova); passo(); c = sobe(nova);
  no = outroAparelho(velha, c, B);
  CHECA(naCopia(c, "bib dois") && marcaNa(c, B) == marcaNa(nova, B) && no && strstr(no, "bib dois"));
  legasync_aplicar_objeto(velha); CHECA(tem(ARQ, "bib dois"));  // nem a copia velha que chega aqui
  free(no); free(c); free(velha); free(nova); sair();
}
// 17. O Drive de quem saiu na 2.0.9.104 continuava ligado: a versao nova o desliga ao
// abrir na tela de login. Recusada a sessao nesta versao, as marcas dizem de quem sao, e
// o Drive espera por ela; com alguem na conta, tambem fica.
static void driveDeAntes(void) {
  char *casa;
  quem = "ana"; casa = umaPessoa(); guardarNoDrive(ANA, NULL); ligar(LGD_DRIVE, ANA); minutos();
  CHECA(legadrive_ligado() && iptvDa(noDrive[ANA]));
  abrir(); CHECA(legadrive_ligado());
  quem = ""; abrir(); CHECA(legadrive_ligado());
  semDono(1); quem = "ana"; abrir(); CHECA(legadrive_ligado() && tem("legasync-p1.txt", "conta\t"));
  semDono(1); quem = ""; apagarDela(); abrir(); CHECA(semDrive() && iptvDa(noDrive[ANA]));
  quem = "bia"; minutos(); CHECA(!tem("m3u-p1-s1.txt", "a.test"));
  sair(); guardarNoDrive(ANA, NULL); free(casa);
}

// --- so e mudanca o que a pessoa mudou -------------------------------------------
#define AJT "ajustes-tv-p{P}.txt"
#define LISTA "m3u-p{P}-s1.txt"
#define BIBL "legacytube-p{P}.txt"
// Outro aparelho mudou `g` agora (NULL = apagou): a copia da conta, com ele.
static char *mudaFora(const char *conta, const char *g, const char *c) {
  static LsCopia x; LsArq *e; char *r;
  hora += 30;
  if (!conta || !ls_copia_ler(conta, &x)) ls_copia_limpar(&x);
  e = ls_por(&x, g); free(e->c); e->c = c ? strdup(c) : NULL; e->h = c ? legasync_hash(0, c) : 0; e->t = (long long)hora * 1000;
  r = ls_copia_texto(&x, "fone", 300000); ls_copia_limpar(&x);
  return r;
}
static char *dentro(const char *copia, const char *g) { static LsCopia x; LsArq *e; char *r = NULL; if (copia && ls_copia_ler(copia, &x)) { e = ls_achar(&x, g); if (e && e->c) r = strdup(e->c); } ls_copia_limpar(&x); return r; }
static int temEm(const char *copia, const char *g, const char *c) { char *d = dentro(copia, g); int r = c ? d && strstr(d, c) : !d; free(d); return r; }
// O que sobe agora sobre `conta` traz `c` em `g` (NULL = nao traz o arquivo)?
static int subiria(const char *conta, const char *g, const char *c) { char *s = sobe(conta); int r = temEm(s ? s : conta, g, c); free(s); return r; }
static void troca(char **a, char *b) { free(*a); *a = b; }
static void trocarPerfil(int p) { legasync_perfil_saindo(); perfil = p; }
static void limparTv(void) { static const char *const P[] = { "l", "m3u", "guia", "posteres" }; for (unsigned i = 0; i < 4; i++) dados_apagar_prefixo(P[i]); perfil = 1; ligada = 1; quem = "ana"; }

// 18. Desligada nesta TV, e as listas tiradas so daqui: elas nao voltam sozinhas, a
// LegaSync nao se liga e nada some da conta. Ligada de novo, vale o que a conta tem.
// `velha`: desligada numa versao que nao anotava isso.
static void desligada(int velha) {
  char *conta;
  limparTv(); conta = umaPessoa(); chega(conta); passo();
  ligada = 0; if (!velha) legasync_ajuste_mudou();
  apagarDela(); for (int i = 0; i < 3; i++) { passo(); chega(conta); }
  CHECA(!ligada && !tem("m3u-p1-s1.txt", "a.test") && !sobe(conta));
  // Enquanto isso, o celular mudou a biblioteca; e aqui alguem mexeu nela e pos outra lista.
  dados_gravar("legacytube-p1.txt", "bib velha\n"); troca(&conta, mudaFora(conta, BIBL, "bib do celular\n"));
  dados_gravar("livetv-contas-p1.txt", "next\t2\naccount\t1\t2\t1\tVisita\n"); passo(); chega(conta); hora += 60;
  ligada = 1; legasync_ajuste_mudou(); passo(); passo();
  CHECA(tem("m3u-p1-s1.txt", "a.test") && tem("livetv-contas-p1.txt", "Casa") && tem("legacytube-p1.txt", "bib do celular"));
  CHECA(subiria(conta, LISTA, "a.test") && subiria(conta, "livetv-contas-p{P}.txt", "Casa") && subiria(conta, BIBL, "bib do celular"));
  // O que muda daqui em diante vale, como sempre.
  dados_gravar("legacytube-p1.txt", "bib nova\n"); passo(); CHECA(subiria(conta, BIBL, "bib nova"));
  sair(); free(conta);
}
// Mas a TV que nunca a usou, desligada e sem listas, recebe e liga (instalacao nova); mesmo
// quando a primeira copia que chegou nao trazia nada.
static void nuncaUsou(void) {
  char *conta;
  limparTv(); conta = umaPessoa(); limparTv(); ligada = 0;
  passo(); chega(NULL); passo(); chega("{\"v\":3,\"t\":5,\"arquivos\":{},\"marcas\":{}}"); passo();
  CHECA(!ligada); chega(conta); CHECA(ligada && tem("m3u-p1-s1.txt", "a.test"));
  sair(); free(conta);
}
// 19. Com o Drive ligado e nada mudando, uma rodada a cada 5 minutos, e nao uma por quadro.
static void semParar(void) {
  int n; char *conta;
  limparTv(); conta = umaPessoa(); guardarNoDrive(ANA, NULL); ligar(LGD_DRIVE, ANA); minutos();
  CHECA(iptvDa(noDrive[ANA])); n = pedidos[ANA];
  for (int i = 0; i < 150; i++) { passo(); assentar(); if (i % 15 == 0) chega(conta); }   // 50 minutos
  CHECA(pedidos[ANA] - n < 90);
  dados_gravar("legacytube-p1.txt", "bib nova\n"); passo(); assentar(); passo(); assentar();
  CHECA(naCopia(noDrive[ANA], "bib nova"));                    // e o que muda aqui vai na hora
  sair(); guardarNoDrive(ANA, NULL); free(conta);
}
// 20. Sair com o disco cheio: o estado antigo, com as marcas das listas, nao pode ficar.
static void discoCheio(void) {
  char *conta;
  limparTv(); conta = umaPessoa(); dados_gravar("legacytube-p1.txt", "bib da ana\n"); passo(); troca(&conta, sobe(conta)); chega(conta);
  cheio = 1; sair(); cheio = 0; CHECA(!quantos("legasync-p"));
  quem = "ana"; passo(); chega(conta); passo();
  CHECA(tem("m3u-p1-s1.txt", "a.test") && subiria(conta, LISTA, "a.test") && subiria(conta, "lm-addon-p{P}-aaaaaaaaaaaa.txt", "chave-da-ana"));
  sair(); free(conta);
}
// 21. Dois perfis. O que e um so na TV (posteres.txt, "relogio") chega ao outro perfil como
// este o deixou: abrir um perfil nao muda a copia dele na conta, nem passa por cima do que
// mudou fora.
static void doisPerfis(void) {
  char *c[3] = { NULL, NULL, NULL }; const char *P = "posteres-p{P}.txt";
  limparTv(); comAjustes = 1; cor[1] = cor[2] = um = 0;
  c[1] = mudaFora(NULL, P, "modelo um\n"); troca(&c[1], mudaFora(c[1], AJT, "cor 1\nrelogio 1\n"));
  c[2] = mudaFora(NULL, P, "modelo dois\n"); troca(&c[2], mudaFora(c[2], AJT, "cor 2\nrelogio 2\n"));
  passo(); chega(c[1]); passo(); CHECA(tem("posteres.txt", "um") && um == 1 && cor[1] == 1);
  trocarPerfil(2); passo(); chega(c[2]); passo(); CHECA(tem("posteres.txt", "dois") && um == 2 && cor[2] == 2 && subiria(c[2], P, "dois"));
  for (int i = 0; i < 4; i++) {                                 // ir e voltar, antes e depois de a conta chegar
    int p = i & 1 ? 2 : 1; const char *q = p == 1 ? "um" : "dois", *t = p == 1 ? "cor 1\nrelogio 1\n" : "cor 2\nrelogio 2\n";
    trocarPerfil(p); passo(); CHECA(subiria(c[p], P, q) && subiria(c[p], AJT, t));
    chega(c[p]); passo(); passo(); CHECA(tem("posteres.txt", q) && cor[p] == p && subiria(c[p], P, q) && subiria(c[p], AJT, t));
  }
  // Com a TV no 2, o celular muda no 1 um ajuste do perfil: abrir o 1 aqui nao o desfaz.
  troca(&c[1], mudaFora(c[1], AJT, "cor 5\nrelogio 1\n")); hora += 60;
  um = 3; passo(); trocarPerfil(1); passo(); chega(c[1]); passo(); CHECA(cor[1] == 5 && subiria(c[1], AJT, "cor 5"));
  // O que muda no perfil aberto vale e sobe, e nao vai para o outro.
  dados_gravar("posteres.txt", "modelo tres\n"); cor[1] = 6; passo(); CHECA(subiria(c[1], P, "tres") && subiria(c[1], AJT, "cor 6"));
  troca(&c[1], sobe(c[1])); trocarPerfil(2); passo(); CHECA(subiria(c[2], P, "dois") && subiria(c[2], AJT, "cor 2"));
  chega(c[2]); passo(); CHECA(tem("posteres.txt", "dois"));
  // Este nao tem modelo na conta: o do outro nao vai para la.
  troca(&c[1], mudaFora(c[1], P, NULL)); trocarPerfil(1); passo(); chega(c[1]); passo(); CHECA(!tem("posteres.txt", "modelo") && subiria(c[1], P, NULL));
  trocarPerfil(2); passo(); CHECA(subiria(c[2], P, "dois")); chega(c[2]); passo(); CHECA(tem("posteres.txt", "dois"));
  // O dono mudou os ajustes do 2 com o 1 aberto: no 2 isso e mudanca, e sobe.
  trocarPerfil(1); passo(); cor[2] = 7; trocarPerfil(2); passo(); CHECA(subiria(c[2], AJT, "cor 7"));
  // Mudou e trocou de perfil no segundo seguinte: vale a hora em que mudou, nao a de quando voltou.
  dados_gravar("legacytube-p2.txt", "bib da tv\n"); trocarPerfil(1); passo();
  troca(&c[2], mudaFora(c[2], BIBL, "bib do celular\n")); hora += 60;
  trocarPerfil(2); passo(); chega(c[2]); passo(); CHECA(tem("legacytube-p2.txt", "bib do celular") && subiria(c[2], BIBL, "bib do celular"));
  comAjustes = 0; sair(); free(c[1]); free(c[2]);
}
// 22. Duas versoes do app na mesma casa: o texto dos ajustes nunca e igual nas duas. Depois
// de aplicar o da outra, esta nao tem nada a dizer; atualizar o app tambem nao e mudanca.
static void duasVersoes(void) {
  char *conta, *c; long long t;
  limparTv(); comAjustes = 1; versaoNova = 0; cor[1] = um = novo = 0; chega(NULL); passo();
  conta = mudaFora(NULL, AJT, "cor 3\nrelogio 1\nnovo 9\n"); t = marcaNa(conta, AJT);
  chega(conta); CHECA(cor[1] == 3); for (int i = 0; i < 5; i++) { passo(); c = sobe(conta); CHECA(marcaNa(c, AJT) == t && temEm(c, AJT, "novo 9")); chega(c); free(c); }
  versaoNova = 1; passo(); passo(); c = sobe(conta); CHECA(marcaNa(c, AJT) == t && temEm(c, AJT, "novo 9")); free(c);
  troca(&conta, mudaFora(conta, AJT, "cor 4\nrelogio 1\nnovo 8\n")); hora += 60; passo(); chega(conta); CHECA(cor[1] == 4 && novo == 8);
  cor[1] = 5; passo(); c = sobe(conta); CHECA(marcaNa(c, AJT) > marcaNa(conta, AJT) && temEm(c, AJT, "cor 5\nrelogio 1\nnovo 8")); free(c);
  // 23. Editando os ajustes de outro perfil: nada e conferido, nem o liga/desliga dele vale aqui.
  troca(&conta, sobe(conta)); chega(conta); t = marcaNa(conta, AJT);
  for (int l = 0; l < 2; l++) {
    editando = 2; ligada = l; for (int i = 0; i < 3; i++) passo(); legasync_perfil_saindo(); editando = 0; ligada = 1; passo();
    c = sobe(conta); CHECA(marcaNa(c, AJT) == t && temEm(c, AJT, "cor 5")); free(c);
  }
  comAjustes = versaoNova = 0; sair(); free(conta);
}
// 24. Quem manda no arquivo: a copia da conta, quando ha marca dele, ou a copia de
// seguranca deste aparelho (ajustes_device.inc).
static void quemManda(void) {
  char *conta;
  limparTv(); conta = umaPessoa(); CHECA(legasync_manda("m3u-p1-s1.txt") && !legasync_manda("ltv-urls-p1.txt"));
  sair(); quem = "ana"; CHECA(!legasync_manda("m3u-p1-s1.txt"));
  chega(conta); CHECA(legasync_manda("m3u-p1-s1.txt"));
  troca(&conta, mudaFora(conta, LISTA, NULL)); chega(conta); CHECA(legasync_manda("m3u-p1-s1.txt") && !tem("m3u-p1-s1.txt", "a.test"));   // apagada la: nao volta
  ligada = 0; CHECA(!legasync_manda("m3u-p1-s1.txt")); ligada = 1;
  sair(); free(conta);
}
// 25. A sessao da ana e recusada (ela nao saiu) e a bia entra. Ligar a LegaSync antes de
// chegar a copia da conta dela: a ultima que chegou aqui e a da ana, e nao serve.
static void copiaDeOutra(void) {
  char *ana, *bia, *c;
  limparTv(); dados_gravar("legacytube-p1.txt", "bib da ana\n"); ana = umaPessoa(); hora += 60; chega(ana); passo();
  bia = mudaFora(NULL, BIBL, "bib da bia\n"); troca(&bia, mudaFora(bia, LISTA, "url\thttp://b.test/9.m3u\n"));
  dados_gravar("legacytube-p1.txt", "bib nova da ana\n"); passo(); troca(&ana, sobe(ana)); chega(ana);
  ligada = 0; legasync_ajuste_mudou(); quem = ""; passo(); quem = "bia"; passo();
  ligada = 1; legasync_ajuste_mudou(); passo(); c = sobe(bia); CHECA(!c); free(c);
  chega(bia); passo(); CHECA(tem("legacytube-p1.txt", "da bia") && subiria(bia, BIBL, "bib da bia") && subiria(bia, LISTA, "b.test"));
  // A ana volta, e a copia que chegou e a dela: ligar aplica na hora.
  quem = "ana"; ligada = 0; legasync_ajuste_mudou(); chega(ana); ligada = 1; legasync_ajuste_mudou(); CHECA(tem("legacytube-p1.txt", "nova da ana"));
  sair(); free(ana); free(bia);
}
// --- outra pessoa entra ----------------------------------------------------------
// O que o app faz (ajustes_conta_entrou): o que "Sair da conta" apaga, e o que ela
// deixava aqui para a mesma pessoa. `morre`: o app cai nesse ponto da limpeza.
static int morre, limpou;
static jmp_buf caiu;
static void limparDela(void) {
  limpou++;
  if (morre == 1) longjmp(caiu, 1);
  legasync_esquecer(); apagarDela();
  if (morre == 2) longjmp(caiu, 1);
  legasync_esquecer(); contadona_apagar_arquivos(); legasync_apagar_arquivos(); contacache_esquecer();
}
// Entrar (app.c, login_concluido) e abrir o app (app_iniciar).
static int entra(const char *u) { quem = u; limpou = 0; return contadona_entrou(quem, limparDela); }
static int abreComo(const char *u) { quem = u; limpou = 0; contadona_iniciar(quem); if (quem[0]) contadona_entrou(quem, limparDela); abrir(); return limpou; }
// O app morre no meio da limpeza (1: nada saiu ainda; 2: so uma parte).
static void entraEMorre(const char *u, int ate) {
  morre = ate;
  if (!setjmp(caiu)) { entra(u); CHECA(!"devia ter morrido"); }
  morre = 0;
}
static const char *const DELA[] = { "livetv-contas-p", "m3u-p", "lm-addon-", "legacytube-p", "guia-ltv-fav-p", "guia-categorias-p", "arena-times-p", "ltv-epgmapa", "posteres", "legasync-p", "legadrive" };
static int sobrou(void) { int n = 0; for (unsigned i = 0; i < sizeof DELA / sizeof *DELA; i++) n += quantos(DELA[i]); return n; }
// A ana com listas, addon, biblioteca, favoritos do guia, times e Drive, em dois perfis.
// Devolve em c[1] e c[2] o que a conta dela guarda.
static void tudoDela(char *c[3]) {
  limparTv(); dados_apagar("conta-dona.txt"); contacache_esquecer(); quem = "ana"; CHECA(!abreComo("ana"));
  for (int p = 2; p >= 1; p--) {
    char n[48];
    perfil = p; chega(NULL);
    snprintf(n, sizeof n, "livetv-contas-p%d.txt", p); dados_gravar(n, CONTAS);
    snprintf(n, sizeof n, "m3u-p%d-s1.txt", p); dados_gravar(n, M3U);
    snprintf(n, sizeof n, "legacytube-p%d.txt", p); dados_gravar(n, "bib da ana\n");
    snprintf(n, sizeof n, "guia-ltv-fav-p%d.txt", p); dados_gravar(n, "fav da ana\n");
    snprintf(n, sizeof n, "arena-times-p%d.txt", p); dados_gravar(n, "time da ana\n");
    snprintf(n, sizeof n, "ltv-epgmapa-p%d.txt", p); dados_gravar(n, "grade da ana\n");
    if (p == 1) { dados_gravar("lm-addon-p1-aaaaaaaaaaaa.txt", ADN); dados_gravar("posteres.txt", "modelo da ana\n"); }
    passo(); c[p] = sobe(NULL); CHECA(iptvDa(c[p]) && naCopia(c[p], "bib da ana") && naCopia(c[p], "fav da ana")); chega(c[p]);
  }
  guardarNoDrive(ANA, NULL); ligar(LGD_DRIVE, ANA); minutos();
  CHECA(iptvDa(noDrive[ANA]) && naCopia(noDrive[ANA], "chave-da-ana") && sobrou() > 12);
}
static const char *CONTA_BIA = "{\"v\":3,\"t\":5,\"h\":\"0\",\"de\":\"x\",\"arquivos\":{\"livetv-contas-p{P}.txt\":\"next\\t2\\naccount\\t1\\t2\\t1\\tOutra\\n\",\"m3u-p{P}-s1.txt\":\"url\\thttp://b.test/9.m3u\\n\"},\"marcas\":{\"livetv-contas-p{P}.txt\":\"1:5\",\"m3u-p{P}-s1.txt\":\"1:5\"}}";
// Nada da ana nesta TV, no que sobe para a conta da bia nem no Drive de ninguem alem dela.
static void soDaBia(void) {
  static const char *const DA_ANA[] = { "a.test", "da ana", "chave-da-ana", "Casa" };
  int n = pedidos[ANA];
  CHECA(!sobrou() && !legadrive_ligado() && !contasDe(LGD_DRIVE));
  for (int p = 1; p <= 2; p++) {
    char *c;
    trocarPerfil(p); passo(); chega(p == 1 ? CONTA_BIA : NULL); passo(); c = sobe(p == 1 ? CONTA_BIA : NULL);
    for (unsigned i = 0; i < sizeof DA_ANA / sizeof *DA_ANA; i++) CHECA(!naCopia(c, DA_ANA[i]));
    if (p == 1) CHECA(tem("m3u-p1-s1.txt", "b.test") && naCopia(c, "b.test"));
    free(c);
  }
  trocarPerfil(1); minutos();
  CHECA(pedidos[ANA] == n && iptvDa(noDrive[ANA]) && !naCopia(noDrive[ANA], "b.test"));
}
// E a ana, quando volta, tem tudo de novo da conta dela.
static void voltaAna(char *c[3]) {
  CHECA(entra("ana") == 1 && !tem("m3u-p1-s1.txt", "b.test"));
  for (int p = 1; p <= 2; p++) {
    char n[48], *s;
    trocarPerfil(p); passo(); chega(c[p]); passo(); s = sobe(c[p]);
    snprintf(n, sizeof n, "legacytube-p%d.txt", p); CHECA(tem(n, "bib da ana"));
    snprintf(n, sizeof n, "guia-ltv-fav-p%d.txt", p); CHECA(tem(n, "fav da ana"));
    snprintf(n, sizeof n, "m3u-p%d-s1.txt", p); CHECA(tem(n, "a.test"));
    CHECA(iptvDa(s) && naCopia(s, "bib da ana") && naCopia(s, "time da ana") && !naCopia(s, "b.test")); free(s); free(c[p]);
  }
  trocarPerfil(1); sair(); guardarNoDrive(ANA, NULL); dados_apagar("conta-dona.txt");
}
// 26. A sessao da ana e recusada. Ela mesma volta: nada sai, nem o Drive. Entra a bia: sai
// tudo da ana, nos dois perfis, e nada vai para a conta da bia.
static void outraEntra(void) {
  char *c[3]; int antes;
  tudoDela(c); antes = sobrou();
  quem = ""; passo(); CHECA(!entra("ana") && !limpou && sobrou() == antes && legadrive_ligado());
  quem = ""; CHECA(!abreComo("") && !abreComo("ana") && sobrou() == antes && legadrive_ligado());
  quem = ""; passo(); CHECA(entra("bia") == 1 && limpou == 1 && semDrive()); soDaBia();
  // A partir dai o que esta aqui e da bia: abrir o app ou entrar de novo nao tira nada.
  antes = sobrou(); CHECA(antes && !abreComo("bia") && !entra("bia") && sobrou() == antes);
  voltaAna(c);
}
// 27. O app morre com a bia ja na conta e a limpeza por fazer, ou pela metade: a abertura
// seguinte termina, antes de a LegaSync ler o que quer que seja.
static void morreNoMeio(void) {
  for (int ate = 1; ate <= 2; ate++) {
    char *c[3];
    tudoDela(c); quem = ""; entraEMorre("bia", ate); CHECA(sobrou());
    CHECA(abreComo("bia") == 1); soDaBia(); CHECA(!abreComo("bia")); voltaAna(c);
  }
}
// 28. A ana saiu pelo caminho certo. O que "Sair da conta" deixa aqui para ela (a
// biblioteca, os favoritos do guia, os times) fica se e ela que volta, e sai se e a bia.
static void saiuEOutraEntra(void) {
  char *c[3];
  tudoDela(c); sair(); CHECA(tem("legacytube-p2.txt", "da ana") && tem("guia-ltv-fav-p1.txt", "da ana"));
  CHECA(!abreComo("") && !entra("ana") && tem("legacytube-p1.txt", "da ana"));
  sair(); CHECA(entra("bia") == 1); soDaBia(); voltaAna(c);
}
// 29. A TV vem de uma versao que nao anotava de quem eram as coisas. Sessao recusada ainda
// la: diz-no a copia da conta que ficou no disco. Sem copia, nao se sabe, e nada sai.
static void semMarca(void) {
  char *c[3], u[80]; int antes;
  tudoDela(c); CHECA(!contacache_dono(u, sizeof u) && !u[0]);
  contacache_gravar(CC_ADDONS, 2, "ana", "[]"); CHECA(contacache_dono(u, sizeof u) && !strcmp(u, "ana"));
  dados_apagar("conta-dona.txt"); quem = ""; CHECA(!abreComo("") && tem("conta-dona.txt", "conta\t") && !tem("conta-dona.txt", "ana"));
  CHECA(entra("bia") == 1); soDaBia(); voltaAna(c);
  tudoDela(c); dados_apagar("conta-dona.txt"); antes = sobrou(); quem = "";
  CHECA(!abreComo("") && !tem("conta-dona.txt", "conta") && !entra("bia") && !limpou && sobrou() == antes);
  quem = "bia"; limparDela(); voltaAna(c);
}
// 30. Disco cheio quando a bia entra: a marca da ana nao pode ficar, ou cada abertura
// apagaria o que e da bia. E uma marca que ficou para tras: a ultima copia da conta diz
// que quem esta aqui ja usa esta TV, e nada sai.
static void marcaErrada(void) {
  char *c[3], u[80]; int antes;
  tudoDela(c); quem = ""; cheio = 1; CHECA(entra("bia") == 1); cheio = 0; CHECA(!tem("conta-dona.txt", "conta"));
  soDaBia(); antes = sobrou(); CHECA(!abreComo("bia") && sobrou() == antes && tem("conta-dona.txt", "conta\t"));
  { char *m = dados_ler("conta-dona.txt");
    contacache_gravar(CC_BIBLIOTECA, 1, "bia", "{}"); CHECA(contacache_dono(u, sizeof u) && !strcmp(u, "bia"));
    dados_apagar("conta-dona.txt"); quem = "ana"; contadona_iniciar("ana"); CHECA(!tem("conta-dona.txt", m));   // a da ana
    CHECA(!abreComo("bia") && sobrou() == antes && tem("conta-dona.txt", m)); free(m); }
  voltaAna(c);
}
// 31. O que a LegaSync nao leva (contadona_apagar_arquivos). Sai o que era da ana, tambem o
// que so voltaria a ser lido sem o arquivo novo ao lado. Fica o que e desta TV, o que leva o
// id da pessoa, as contas do YouTube e as gravacoes.
static void arquivosDela(void) {
  static const char *const SAI[] = {
    "catalogo-0123456789abcdef-p1.bin", "catalogo-rede.bin", "home-estado-01234567-p2.txt", "home-estado-v1.txt",
    "plugins-01234567-p1.txt", "discord-p1.txt", "discord-p3.txt", "fileirasui.txt", "fileirasui-p1.txt", "fileirasui-p4.txt",
    "guia-fav.txt", "guia-fav-p1.txt", "guia-ltv-fav-p5.txt", "notas.txt", "notas-p1.txt", "reacoes.txt", "reacoes-p2.txt",
    "musicas.txt", "musicas-p1.txt", "selos-p1.txt", "selos-p1-0.json", "selos-acct-p2.json", "tbburn-memoria-p1.txt",
    "audioext-addons-p1.txt", "legacymusic-studio-hist-p1.txt", "legacymusic-lyrics-offset-p2.txt", "legacymusic-sinais-p1.txt",
    "atividade-fila.txt", "atividade-fila-p3.txt", "enquete.txt", "enquete-optout.txt", "ltv-a0123abcd-p1.bin", "epg-x-geral-p1.bin",
    "epg-x-x0123abcd-p2.bin", "ltv-urls.txt", "ltv-fontes-p1.txt", "ltv-epgmapa.txt", "posteres.txt", "legasync-p0.txt" };
  static const char *const FICA[] = {
    "sessao.txt", "cliente.txt", "ajustes.txt", "player.txt", "player-externo.txt", "debrid.txt", "fanart.txt", "seekr.txt",
    "animeskip.txt", "p2p.txt", "curadoria.txt", "arena-apisports-key.txt", "arena-ph-fontes.txt", "arena-cache-nba.json",
    "ytconta.txt", "ytconta-token-7.txt", "transmissao-id.txt", "transmissao-pares.txt", "dvr.txt", "legacymusic-eq-p1.txt",
    "guia-modo-p1.txt", "guia-preview-p1.txt", "guia-dica.txt", "salvos-abas-p1.txt", "central-p1.txt", "bibliotecaui-p1.txt",
    "colecao-exibicao-p1.txt", "estatvivo-tiles-p1-0.txt", "conta-pend-ana.txt", "vistonao-ana.txt", "partes.txt",
    "audioextserie.txt", "epg-br1.xml.gz", "novidades-guia.txt" };
  const unsigned nSai = sizeof SAI / sizeof *SAI, nFica = sizeof FICA / sizeof *FICA;
  limparTv(); dados_apagar("conta-dona.txt"); contacache_esquecer(); CHECA(!abreComo("ana"));
  for (unsigned i = 0; i < nSai; i++) dados_gravar(SAI[i], "da ana\n");
  for (unsigned i = 0; i < nFica; i++) dados_gravar(FICA[i], "da ana\n");
  quem = ""; CHECA(!entra("ana"));
  for (unsigned i = 0; i < nSai; i++) CHECA(tem(SAI[i], "da ana"));
  quem = ""; CHECA(entra("bia") == 1);
  for (unsigned i = 0; i < nSai; i++) if (tem(SAI[i], "da ana")) { printf("FALHOU: %s ficou para a bia\n", SAI[i]); falhas++; }
  for (unsigned i = 0; i < nFica; i++) if (!tem(FICA[i], "da ana")) { printf("FALHOU: %s saiu\n", FICA[i]); falhas++; }
  for (unsigned i = 0; i < nFica; i++) dados_apagar(FICA[i]);
  sair(); dados_apagar("conta-dona.txt");
}
// O indice das contas Google ficou de uma saida com o disco cheio: a conta do Drive, com o
// e-mail e sem o login, sai dele ao abrir. A do YouTube, com o login, fica.
// Dois processos: o indice e lido uma vez por abertura.
static int indiceVelho(void) {
  if (!tem("contas-google.txt", "b@g.test")) {                  // a primeira abertura: liga as contas, e o login do Drive some
    quem = ""; ligar(LGD_YOUTUBE, ANA); ligar(LGD_DRIVE, BIA); CHECA(tem("contas-google.txt", "b@g.test") && quantos("legadrive-") == 1);
    dados_apagar_prefixo("legadrive-");
    return falhas != 0;
  }
  legadrive_carregar();
  CHECA(semDrive() && !tem("contas-google.txt", "b@g.test") && contasDe(LGD_YOUTUBE) == 1 && legadrive_tem_youtube());
  if (falhas) printf("legasync_sair (indice): %d falha(s)\n", falhas); else printf("legasync_sair (indice): ok\n");
  return falhas != 0;
}

int main(int argc, char **argv) {
  char *casa, *b, *volta, *outra;
  int k;
  if (argc < 2) return 2;
  snprintf(pasta, sizeof pasta, "%s", argv[1]);
  if (argc > 2 && !strcmp(argv[2], "junto")) return loginJunto();
  if (argc > 2 && !strcmp(argv[2], "indice")) return indiceVelho();
  // 1. O defeito, como era: as marcas ficam, e a conta perde as listas.
  casa = umaPessoa(); apagarDela(); chega(casa); passo();
  b = blob(casa); volta = legasync_exportar(b);
  CHECA(!tem("m3u-p1-s1.txt", "a.test") && !iptvDa(volta));
  free(b); free(volta); free(casa);
  // 2. Saindo pelo caminho certo, a mesma pessoa entra de novo e tem tudo.
  casa = umaPessoa(); legasync_esquecer(); apagarDela();
  legasync_ajuste_mudou();                                  // nada guardado da conta de antes
  CHECA(!tem("m3u-p1-s1.txt", "a.test") && !tem("legasync-p1.txt", "m3u"));
  passo(); chega(casa); passo();
  CHECA(tem("m3u-p1-s1.txt", "a.test") && tem("livetv-contas-p1.txt", "Casa") && tem("lm-addon-p1-aaaaaaaaaaaa.txt", "chave-da-ana"));
  b = blob(casa); volta = legasync_exportar(b); CHECA(iptvDa(volta)); free(b); free(volta);
  // 3. Outra pessoa entra: a copia dela vale, e nada da anterior vai para ela.
  outra = strdup("{\"v\":3,\"t\":5,\"h\":\"0\",\"de\":\"x\",\"arquivos\":{\"livetv-contas-p{P}.txt\":\"next\\t2\\naccount\\t1\\t2\\t1\\tOutra\\n\",\"m3u-p{P}-s1.txt\":\"url\\thttp://b.test/9.m3u\\n\"},\"marcas\":{\"livetv-contas-p{P}.txt\":\"1:5\",\"m3u-p{P}-s1.txt\":\"1:5\"}}");
  legasync_esquecer(); apagarDela(); chega(outra); passo();
  CHECA(tem("m3u-p1-s1.txt", "b.test"));
  b = blob(outra); volta = legasync_exportar(b);
  CHECA(volta && strstr(volta, "b.test") && !strstr(volta, "a.test") && !strstr(volta, "chave-da-ana"));
  free(b); free(volta); free(outra);
  // 4. Uma copia do Drive que ja tinha chegado quando a pessoa saiu nao entra, e as
  // rodadas seguintes nao a trazem de volta.
  quem = "ana"; legasync_esquecer(); apagarDela(); guardarNoDrive(ANA, casa); ligar(LGD_DRIVE, ANA);
  passo(); assentar(); CHECA(pedidos[ANA] > 1);
  sair(); minutos();
  CHECA(!tem("m3u-p1-s1.txt", "a.test"));
  quem = "ana";
  free(casa);
  // 6. O que ela mudou e ainda nao tinha subido vale quando ELA volta: a biblioteca
  // e o guia ficam no aparelho. As listas voltam da conta.
  { char *c; const char *BIB = "legacytube-p1.txt", *FAV = "guia-ltv-fav-p1.txt";
    dados_apagar(BIB); dados_apagar(FAV); casa = umaPessoa(); free(casa);
    dados_gravar(BIB, "bib antiga\n"); dados_gravar(FAV, "fav antigo\n"); passo(); casa = sobe(NULL); CHECA(naCopia(casa, "bib antiga") && naCopia(casa, "fav antigo"));
    dados_gravar(BIB, "bib nova\n"); passo();                       // marcada, e nao subiu
    dados_gravar(FAV, "fav novo\n");                                         // nem marcada: nos ultimos segundos
    sair(); CHECA(tem("legasync-p1.txt", "legacytube-") && !tem("legasync-p1.txt", "m3u-") && !tem("legasync-p1.txt", "lm-addon-") && !tem("legasync-p1.txt", "ana"));
    quem = "ana"; passo(); CHECA(!(c = sobe(casa))); free(c);      // antes de ler a conta, nada sobe
    chega(casa); passo(); c = sobe(casa);
    CHECA(tem(BIB, "bib nova") && tem(FAV, "fav novo") && tem("m3u-p1-s1.txt", "a.test"));
    CHECA(naCopia(c, "bib nova") && naCopia(c, "fav novo") && iptvDa(c) && naCopia(c, "chave-da-ana")); free(c);
    // Ela esvaziou a biblioteca antes de sair: continua vazia.
    dados_apagar(BIB); passo(); sair(); quem = "ana"; passo(); chega(casa); passo(); c = sobe(casa);
    CHECA(!tem(BIB, "bib") && !naCopia(c, "bib antiga") && tem(FAV, "fav novo")); free(c);
    // Fora da conta, uma lista nova pega o mesmo nome e a biblioteca muda: a conta vence.
    dados_gravar(BIB, "bib antiga\n"); passo(); free(casa); casa = sobe(NULL);
    sair(); dados_gravar("livetv-contas-p1.txt", "next\t2\naccount\t1\t2\t1\tVisita\n"); dados_gravar("m3u-p1-s1.txt", "url\thttp://visita.test/2.m3u\n"); dados_gravar(BIB, "bib da visita\n");
    passo(); quem = "ana"; passo(); chega(casa); passo(); c = sobe(casa);
    CHECA(tem("m3u-p1-s1.txt", "a.test") && tem("livetv-contas-p1.txt", "Casa") && tem(BIB, "bib antiga"));
    CHECA(iptvDa(c) && !naCopia(c, "visita")); free(c);
    // 7. OUTRA pessoa entra: as marcas da ana, mais novas, nao valem contra a conta dela.
    dados_gravar(BIB, "bib da ana\n"); passo(); sair(); quem = "bia";
    outra = strdup("{\"v\":3,\"t\":5,\"h\":\"0\",\"de\":\"x\",\"arquivos\":{\"legacytube-p{P}.txt\":\"bib da bia\\n\",\"livetv-contas-p{P}.txt\":\"next\\t2\\naccount\\t1\\t2\\t1\\tOutra\\n\",\"m3u-p{P}-s1.txt\":\"url\\thttp://b.test/9.m3u\\n\"},\"marcas\":{\"legacytube-p{P}.txt\":\"1:5\",\"livetv-contas-p{P}.txt\":\"1:5\",\"m3u-p{P}-s1.txt\":\"1:5\"}}");
    passo(); chega(outra); passo(); c = sobe(outra);
    CHECA(tem(BIB, "bib da bia") && tem("m3u-p1-s1.txt", "b.test") && naCopia(c, "bib da bia") && naCopia(c, "b.test") && !naCopia(c, "bib da ana") && !naCopia(c, "a.test")); free(c);
    // 8. A sessao foi recusada e outra pessoa entrou SEM "Sair": idem, nos dois sentidos.
    quem = ""; passo(); quem = "ana"; passo(); CHECA(!(c = sobe(casa))); free(c); chega(casa); passo(); c = sobe(casa);
    CHECA(tem(BIB, "bib antiga") && tem("m3u-p1-s1.txt", "a.test") && !naCopia(c, "bib da bia") && !naCopia(c, "b.test")); free(c);
    // E a MESMA pessoa: nada se perde.
    dados_gravar(BIB, "bib mais nova\n"); passo(); quem = ""; passo(); quem = "ana"; chega(casa); passo(); c = sobe(casa);
    CHECA(tem(BIB, "bib mais nova") && naCopia(c, "bib mais nova")); free(c);
    quem = ""; sair(); oDrive(outra);
    free(casa); free(outra); }
  // 9. Dois perfis: ela sai pelo perfil 1, e o que mudou no 2 tambem vale quando volta.
  { char *c, *dois;
    quem = "ana"; dados_apagar_prefixo("l"); dados_apagar_prefixo("m3u"); dados_apagar_prefixo("guia");
    perfil = 2; chega(NULL); dados_gravar("livetv-contas-p2.txt", CONTAS); dados_gravar("m3u-p2-s1.txt", M3U); dados_gravar("legacytube-p2.txt", "bib dois\n");
    passo(); dois = sobe(NULL); CHECA(iptvDa(dois) && naCopia(dois, "bib dois"));
    dados_gravar("legacytube-p2.txt", "bib dois nova\n"); passo();
    perfil = 1; chega(NULL); passo(); sair();
    CHECA(tem("legasync-p2.txt", "legacytube-") && !tem("legasync-p2.txt", "m3u-") && !tem("m3u-p2-s1.txt", "a.test"));
    quem = "ana"; perfil = 2; passo(); CHECA(!(c = sobe(dois))); free(c); chega(dois); passo(); c = sobe(dois);
    CHECA(tem("m3u-p2-s1.txt", "a.test") && tem("legacytube-p2.txt", "bib dois nova") && naCopia(c, "bib dois nova") && iptvDa(c));
    free(c); free(dois); perfil = 1; }
  // 10. Tabela cheia de marcas de apagado: o arquivo novo toma a mais velha.
  { static LsCopia c; LsArq *e; char g[64];
    for (k = 0; k < LS_MAX_ENT; k++) { snprintf(g, sizeof g, "m3u-p{P}-s%d.txt", k); e = ls_por(&c, g); e->h = k == 3 ? 7 : 0; e->t = 1000 + (k == 5 ? -900 : k); }
    CHECA(!ls_por(&c, "novo") && (e = ls_por_vivo(&c, "novo")) && e == &c.a[5] && !e->t && !ls_achar(&c, "m3u-p{P}-s5.txt") && ls_achar(&c, "m3u-p{P}-s3.txt") && c.n == LS_MAX_ENT);
    for (k = 0; k < LS_MAX_ENT; k++) c.a[k].h = 7;
    CHECA(!ls_por_vivo(&c, "outro") && ls_por_vivo(&c, "novo")); }
  for (k = 0; k < 4; k++) atualizou(k);
  outraNoMeio();
  driveDeAntes();
  desligada(0); desligada(1); nuncaUsou();
  semParar(); discoCheio(); doisPerfis(); duasVersoes(); quemManda(); copiaDeOutra();
  outraEntra(); morreNoMeio(); saiuEOutraEntra(); semMarca(); marcaErrada(); arquivosDela();
  if (falhas) { printf("legasync_sair: %d falha(s)\n", falhas); return 1; }
  printf("legasync_sair: ok\n");
  return 0;
}
