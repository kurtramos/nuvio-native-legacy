// AS TRAVAS DA CONTA E O DONO DOS PEDIDOS, com sessao.c, perfis.c, visto.c e
// contapend.c de verdade; so a rede, o disco e os servicos sao dublados.
//
// 1. O CONGELAMENTO. visto.c segura a trava do perfil enquanto fala com o Trakt e
//    depois pergunta sessao_logada() (contapend.c). sessao.c tomava as mesmas duas
//    travas ao contrario: quem saia da conta (ou entrava, ou levava uma renovacao
//    recusada) nesse meio tempo parava o app para sempre.
//      sair, entrar, recusada, recusado : cada um durante um pedido ao Trakt.
//      renova : a renovacao comum nao espera o Trakt acabar.
// 2. O DONO. A fila da conta (contapend.c) copia o que a pessoa marcou e fala com o
//    servidor varias vezes. Se outra pessoa entra no meio, o resto subia com o token
//    dela: a lista de uma ia parar na conta da outra.
//      lista, vistos, repetir : outra pessoa entra no meio de cada um.
#include "sessao.h"
#include "perfis.h"
#include "contapend.h"
#include "contacache.h"
#include "visto.h"
#include "trakt.h"
#include "simkl.h"
#include "nuvem.h"
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#undef main   // trakt.h traz SDL.h, que o troca no Windows

static int falhas;
static const char *caso = "";
#define CHECA(c) do { if (!(c)) { falhas++; printf("FALHOU (%s) linha %d: %s\n", caso, __LINE__, #c); } } while (0)

// ------------------------------------------------------------ disco em memoria
static pthread_mutex_t disco = PTHREAD_MUTEX_INITIALIZER;
static struct { char nome[128]; char *txt; } arqs[32];
static int arqDe(const char *nome, int criar) {
  int i, livre = -1;
  for (i = 0; i < 32; i++) {
    if (arqs[i].txt && !strcmp(arqs[i].nome, nome)) return i;
    if (!arqs[i].txt && livre < 0) livre = i;
  }
  return criar ? livre : -1;
}
char *dados_ler(const char *nome) {
  char *r = NULL; int i;
  pthread_mutex_lock(&disco);
  i = arqDe(nome, 0); if (i >= 0) r = strdup(arqs[i].txt);
  pthread_mutex_unlock(&disco);
  return r;
}
int dados_gravar(const char *nome, const char *txt) {
  int i;
  pthread_mutex_lock(&disco);
  i = arqDe(nome, 1);
  if (i >= 0) { free(arqs[i].txt); snprintf(arqs[i].nome, sizeof arqs[i].nome, "%s", nome); arqs[i].txt = strdup(txt ? txt : ""); }
  pthread_mutex_unlock(&disco);
  return i >= 0;
}
int dados_apagar(const char *nome) {
  int i;
  pthread_mutex_lock(&disco);
  i = arqDe(nome, 0); if (i >= 0) { free(arqs[i].txt); arqs[i].txt = NULL; }
  pthread_mutex_unlock(&disco);
  return i >= 0;
}
void dados_sincronizar_logo(void) {}
void dados_uuid(char *dst, unsigned tam) { snprintf(dst, tam, "00000000-0000-4000-8000-000000000000"); }
const char *dados_cliente_id(void) { return "tv-de-teste"; }
const char *i18n(const char *s) { return s; }
// O que a 2.1 acrescentou em volta da conta e aqui nao conta.
int  admin_pin_conferir(const char *p) { (void)p; return 1; }
void admin_pin_esquecer(void) {}
int  admin_perfil_pin_definido(int p) { (void)p; return 0; }
int  admin_perfil_pin_conferir(int p, const char *s) { (void)p; (void)s; return 1; }
void cat_historico_definir_tempo(const char *i, const char *t, int v, long long ms) { (void)i; (void)t; (void)v; (void)ms; }
void ov_definir_perfil(int p) { (void)p; }
void cf_definir_perfil(int p) { (void)p; }
int  perfil_regra_tempo(float s) { (void)s; return 1; }
void trava_invalidar_autorizacoes(void) {}

// ------------------------------------------------------------ portoes: um pedido que fica no ar
static pthread_mutex_t porta = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  portaMudou = PTHREAD_COND_INITIALIZER;
static char preso[48];           // o pedido que para (uma vez)
static int chegou, solto;
static void prender(const char *qual) {
  pthread_mutex_lock(&porta);
  snprintf(preso, sizeof preso, "%s", qual); chegou = solto = 0;
  pthread_mutex_unlock(&porta);
}
static void passar(const char *qual) {   // de dentro do servico dublado
  pthread_mutex_lock(&porta);
  if (preso[0] && !strcmp(preso, qual)) {
    chegou = 1; pthread_cond_broadcast(&portaMudou);
    while (!solto) pthread_cond_wait(&portaMudou, &porta);
    preso[0] = 0;
  }
  pthread_mutex_unlock(&porta);
}
static void esperarChegar(void) {
  pthread_mutex_lock(&porta);
  while (!chegou) pthread_cond_wait(&portaMudou, &porta);
  pthread_mutex_unlock(&porta);
}
static void soltar(void) {
  pthread_mutex_lock(&porta);
  solto = 1; pthread_cond_broadcast(&portaMudou);
  pthread_mutex_unlock(&porta);
}

// ------------------------------------------------------------ servidor da conta
#define LONGE 2000000000L        // 2033: cabe em 32 bits
static void b64(const char *s, char *d) {
  static const char T[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_";
  unsigned acc = 0; int bits = 0;
  for (; *s; s++) { acc = (acc << 8) | (unsigned char)*s; bits += 8; while (bits >= 6) { bits -= 6; *d++ = T[(acc >> bits) & 63]; } }
  if (bits) *d++ = T[(acc << (6 - bits)) & 63];
  *d = 0;
}
static void token(char *d, size_t n, const char *quem, long exp, int serie) {
  char p[160], b[240];
  snprintf(p, sizeof p, "{\"sub\":\"%s\",\"exp\":%ld}", quem, exp);
  b64(p, b);
  snprintf(d, n, "%s%d.%s.fim", quem, serie, b);
}
static pthread_mutex_t srv = PTHREAD_MUTEX_INITIALIZER;
static int serie = 1;            // o token que vale e o ultimo de cada pessoa
static int recusaRenovar;        // 400 no refresh
static int nega401;              // proximos pedidos com token de "ana": 401
static struct { char fn[48], quem[16], corpo[400]; int st; } reg[64];
static int nReg;
static void quemDe(const char *bearer, char d[16]) {
  size_t i = 0;
  while (bearer && bearer[i] >= 'a' && bearer[i] <= 'z' && i < 15) { d[i] = bearer[i]; i++; }
  d[i] = 0;
}
static int vezes(const char *fn, const char *quem, int st) {
  int i, k = 0;
  pthread_mutex_lock(&srv);
  for (i = 0; i < nReg; i++) if (!strcmp(reg[i].fn, fn) && !strcmp(reg[i].quem, quem) && (!st || reg[i].st == st)) k++;
  pthread_mutex_unlock(&srv);
  return k;
}
static int levou(const char *quem, const char *o_que) {   // algum pedido desta pessoa levou isto?
  int i, k = 0;
  pthread_mutex_lock(&srv);
  for (i = 0; i < nReg; i++) if (!strcmp(reg[i].quem, quem) && strstr(reg[i].corpo, o_que)) k++;
  pthread_mutex_unlock(&srv);
  return k;
}
int nuvem_pronta(void) { return 1; }
const char *nuvem_url(void) { return "https://conta.invalido"; }
const char *nuvem_base_login(void) { return "https://login.invalido/tv"; }
const char *nuvem_base_link(void) { return "https://login.invalido/link"; }
int nuvem_erro_ausente(const char *c) { (void)c; return 0; }
void nuvem_falhou(void) {}
void nuvem_ok(void) {}
const char *nuvem_ultimo_erro(void) { return ""; }
static char *resp(int st, const char *corpo, int *status) { *status = st; return strdup(corpo); }

char *nuvem_post(const char *caminho, const char *corpo, const char *bearer, int *status) {
  char tok[400], buf[900], quem[16];
  const char *fn;
  int st;
  if (strstr(caminho, "grant_type=password") || strstr(caminho, "grant_type=refresh_token")) {
    int senha = strstr(caminho, "password") != NULL, s;
    const char *q = strstr(corpo, "ana") ? "ana" : "bia";
    if (!senha) passar("refresh");
    pthread_mutex_lock(&srv); s = ++serie; st = !senha && recusaRenovar ? 400 : 200; pthread_mutex_unlock(&srv);
    if (st != 200) return resp(st, "{\"error\":\"invalid_grant\"}", status);
    token(tok, sizeof tok, q, LONGE, s);
    snprintf(buf, sizeof buf, "{\"access_token\":\"%s\",\"refresh_token\":\"r-%s-%d\"}", tok, q, s);
    return resp(200, buf, status);
  }
  fn = strrchr(caminho, '/') + 1;
  quemDe(bearer, quem);
  pthread_mutex_lock(&srv);
  st = nega401 && !strcmp(quem, "ana") ? 401 : 200;
  if (nReg < 64) {
    snprintf(reg[nReg].fn, sizeof reg[nReg].fn, "%s", fn); snprintf(reg[nReg].quem, sizeof reg[nReg].quem, "%s", quem);
    snprintf(reg[nReg].corpo, sizeof reg[nReg].corpo, "%s", corpo ? corpo : ""); reg[nReg++].st = st;
  }
  pthread_mutex_unlock(&srv);
  passar(fn);
  if (st != 200) return resp(st, "{\"message\":\"JWT expired\"}", status);
  if (!strcmp(fn, "sync_pull_library")) {
    snprintf(buf, sizeof buf, "[{\"content_id\":\"tt-de-%s\",\"content_type\":\"movie\",\"name\":\"X\",\"added_at\":1}]", quem);
    return resp(200, buf, status);
  }
  return resp(200, "[]", status);
}
char *nuvem_rpc_com(const char *funcao, const char *corpo, const char *bearer, int *status) {
  char c[200]; snprintf(c, sizeof c, "/rest/v1/rpc/%s", funcao);
  return nuvem_post(c, corpo, bearer, status);
}
char *nuvem_tabela(const char *t, const char *q, const char *b, int *status) {
  (void)t; (void)q; return nuvem_post("/rest/v1/tabela", "", b, status);
}

// ------------------------------------------------------------ Trakt e Simkl
static int nTrakt;
int trakt_ativo(void) { return 1; }
int simkl_ativo(void) { return 0; }
int trakt_destino_capturar(TraktDestino *d) { memset(d, 0, sizeof *d); return 1; }
static int mandarTrakt(void) { passar("trakt"); __atomic_add_fetch(&nTrakt, 1, __ATOMIC_SEQ_CST); return 1; }
int trakt_episodios_marcar_destino(const TraktDestino *d, const char *id, const VistoPar *p, int n, int v) {
  (void)d; (void)id; (void)p; (void)n; (void)v; return mandarTrakt();
}
int trakt_episodios_marcar(const char *id, const VistoPar *p, int n, int v) { (void)id; (void)p; (void)n; (void)v; return mandarTrakt(); }
int trakt_titulo_marcar_destino(const TraktDestino *d, const char *id, const char *t, int v) { (void)d; (void)id; (void)t; (void)v; return mandarTrakt(); }
int simkl_episodios_marcar(const char *id, const VistoPar *p, int n, int v) { (void)id; (void)p; (void)n; (void)v; return 0; }
int simkl_titulo_marcar(const char *id, const char *t, const int *p, int n, int v) { (void)id; (void)t; (void)p; (void)n; (void)v; return 0; }

// ------------------------------------------------------------ o resto do app
void fil_definir_perfil(int p) { (void)p; }
void fontepref_definir_perfil(int p) { (void)p; }
void legmem_definir_perfil(int p) { (void)p; }
void audiomem_definir_perfil(int p) { (void)p; }
void arteesc_definir_perfil(int p) { (void)p; }
void servidores_perfil_trocou(void) {}
void plugins_perfil_mudou(void) {}
int  ajustes_addons_do_principal(void) { return 1; }
int  ajustes_hist_conta(void) { return 1; }
void cat_historico_definir_id(const char *a, const char *b, int c) { (void)a; (void)b; (void)c; }
char *contacache_ler(const char *s, int perfil, const char *u, long *q) { (void)s; (void)perfil; (void)u; if (q) *q = 0; return NULL; }

// ------------------------------------------------------------ roteiro
static void *vigia(void *u) {   // o app parado de vez: diz onde e sai
  (void)u; sleep(12);
  printf("FALHOU (%s): o app congelou\n", caso); fflush(stdout); _exit(1);
}
static int feito;
static void ms(int n) { usleep((useconds_t)n * 1000); }
static void gravarSessao(const char *quem, long exp) {
  char t[400], b[600];
  token(t, sizeof t, quem, exp, 1);
  snprintf(b, sizeof b, "%s\nr-%s-1\n0\n", t, quem);
  dados_gravar("sessao.txt", b);
}
static void entrarCom(const char *quem) {   // o login por e-mail, como a tela faz
  int k;
  sessao_login_email(quem, "senha");
  for (k = 0; k < 500 && sessao_estado() != SES_LOGADO; k++) { ms(10); sessao_passo((unsigned)k * 10u); }
  sessao_passo(6000u);
}
static void *fioSair(void *u) { (void)u; sessao_sair(); __atomic_store_n(&feito, 1, __ATOMIC_SEQ_CST); return NULL; }
static void *fioRpc(void *u) { int st; (void)u; free(sessao_rpc("qualquer", "{}", &st)); __atomic_store_n(&feito, 1, __ATOMIC_SEQ_CST); return NULL; }
static void *fioRecusado(void *u) { sessao_token_recusado((const char *)u); __atomic_store_n(&feito, 1, __ATOMIC_SEQ_CST); return NULL; }
static void *fioEnviar(void *u) { (void)u; contapend_enviar(); __atomic_store_n(&feito, 1, __ATOMIC_SEQ_CST); return NULL; }
static int acabou(int limiteMs) {
  int k;
  for (k = 0; k < limiteMs / 10 && !__atomic_load_n(&feito, __ATOMIC_SEQ_CST); k++) ms(10);
  return __atomic_load_n(&feito, __ATOMIC_SEQ_CST);
}
static void marcarNoTrakt(void) {   // a marca que segura a trava do perfil enquanto o Trakt nao responde
  VistoPar p = { 1, 2 };
  prender("trakt");
  CHECA(visto_episodios("tt0000001", "series", &p, 1, 1, VISTO_TRAKT));
  esperarChegar();
}
static void traktAcabou(void) { int k; for (k = 0; k < 500 && !__atomic_load_n(&nTrakt, __ATOMIC_SEQ_CST); k++) ms(10); CHECA(nTrakt == 1); }

int main(int argc, char **argv) {
  pthread_t v, t;
  char tok[400];
  caso = argc > 1 ? argv[1] : "";
  setvbuf(stdout, NULL, _IONBF, 0);
  pthread_create(&v, NULL, vigia, NULL); pthread_detach(v);
  gravarSessao("ana", LONGE);
  if (!strcmp(caso, "recusada") || !strcmp(caso, "renova")) gravarSessao("ana", 1);
  sessao_iniciar(); perfis_definir_ativo(1);
  CHECA(sessao_logada() && !strcmp(sessao_usuario(), "ana"));

  if (!strcmp(caso, "sair")) {
    marcarNoTrakt();
    pthread_create(&t, NULL, fioSair, NULL); ms(150);
    soltar(); CHECA(acabou(8000)); traktAcabou();
    CHECA(!sessao_logada() && !sessao_usuario()[0] && !dados_ler("sessao.txt"));
  } else if (!strcmp(caso, "entrar")) {
    uint64_t antes = perfis_sessao_geracao();
    marcarNoTrakt();
    sessao_login_email("bia", "senha"); sessao_passo(0); ms(150);
    soltar(); entrarCom("bia"); traktAcabou();
    CHECA(sessao_logada() && !strcmp(sessao_usuario(), "bia") && perfis_sessao_geracao() != antes);
  } else if (!strcmp(caso, "recusada")) {
    recusaRenovar = 1; marcarNoTrakt();
    pthread_create(&t, NULL, fioRpc, NULL); ms(150);
    soltar(); CHECA(acabou(8000)); traktAcabou();
    CHECA(!sessao_logada() && !sessao_usuario()[0] && sessao_estado() == SES_DESLOGADO && !dados_ler("sessao.txt"));
  } else if (!strcmp(caso, "recusado")) {
    uint64_t antes = perfis_sessao_geracao();
    CHECA(sessao_token_copiar(tok, sizeof tok)); marcarNoTrakt();
    pthread_create(&t, NULL, fioRecusado, tok); ms(150);
    soltar(); CHECA(acabou(8000)); traktAcabou();
    CHECA(sessao_logada() && !strcmp(sessao_usuario(), "ana") && perfis_sessao_geracao() != antes);
  } else if (!strcmp(caso, "renova")) {
    uint64_t antes = perfis_sessao_geracao();
    marcarNoTrakt();
    pthread_create(&t, NULL, fioRpc, NULL);
    CHECA(acabou(5000));          // com o Trakt ainda no ar
    CHECA(vezes("qualquer", "ana", 200) == 1 && perfis_sessao_geracao() == antes);
    soltar(); traktAcabou();
  } else if (!strcmp(caso, "lista")) {
    CHECA(contapend_lista("tt0000009", "movie", "Filme da Ana", "", 1) == 1);
    prender("sync_pull_library"); pthread_create(&t, NULL, fioEnviar, NULL); esperarChegar();
    sessao_sair(); entrarCom("bia"); CHECA(!strcmp(sessao_usuario(), "bia"));
    soltar(); CHECA(acabou(8000));
    CHECA(!vezes("sync_push_library", "bia", 0) && !levou("bia", "tt-de-ana") && !levou("bia", "tt0000009"));
    sessao_sair(); entrarCom("ana"); feito = 0; fioEnviar(NULL);     // o que ficou por mandar vai quando ela volta
    CHECA(vezes("sync_push_library", "ana", 200) == 1 && levou("ana", "tt0000009") && levou("ana", "tt-de-ana"));
  } else if (!strcmp(caso, "vistos")) {
    VistoPar p = { 1, 2 }, q = { 1, 3 };
    CHECA(contapend_episodios("tt0000007", "series", &p, 1, 1) && contapend_episodios("tt0000008", "series", &q, 1, 0));
    prender("sync_push_watched_items"); pthread_create(&t, NULL, fioEnviar, NULL); esperarChegar();
    sessao_sair(); entrarCom("bia"); CHECA(!strcmp(sessao_usuario(), "bia"));
    soltar(); CHECA(acabou(8000));
    CHECA(!vezes("sync_delete_watched_items", "bia", 0) && !levou("bia", "tt0000008"));
  } else if (!strcmp(caso, "repetir")) {
    VistoPar p = { 1, 2 };
    CHECA(contapend_episodios("tt0000007", "series", &p, 1, 1));
    nega401 = 1; prender("sync_push_watched_items"); pthread_create(&t, NULL, fioEnviar, NULL); esperarChegar();
    sessao_sair(); entrarCom("bia"); CHECA(!strcmp(sessao_usuario(), "bia"));
    soltar(); CHECA(acabou(8000));
    CHECA(vezes("sync_push_watched_items", "ana", 401) == 1 && !vezes("sync_push_watched_items", "bia", 0));
    // E com a mesma pessoa o 401 continua valendo uma repeticao.
    { int st = 0; char *r;
      sessao_sair(); entrarCom("ana"); nega401 = 1; prender("refresh");
      feito = 0; pthread_create(&t, NULL, fioRpc, NULL); esperarChegar();
      nega401 = 0; soltar(); CHECA(acabou(8000));
      CHECA(vezes("qualquer", "ana", 401) == 1 && vezes("qualquer", "ana", 200) == 1);
      r = sessao_rpc_de("bia", "qualquer", "{}", &st); CHECA(!r && st == 0 && !vezes("qualquer", "bia", 0));
      r = sessao_rpc_de("ana", "qualquer", "{}", &st); CHECA(r && st == 200); free(r);
      r = sessao_rpc_de("", "qualquer", "{}", &st); CHECA(!r && st == 0); }
  } else { printf("caso desconhecido\n"); return 2; }
  if (falhas) { printf("sessao_trava %s: %d falha(s)\n", caso, falhas); return 1; }
  printf("  %-10s ok\n", caso);
  return 0;
}
