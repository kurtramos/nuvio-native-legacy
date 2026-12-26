// Ver legasync.h.
#include "legasync.h"
#include "agenda.h"
#include "ajustes.h"
#include "arena.h"
#include "arteescolha.h"
#include "dados.h"
#include "fileiras.h"
#include "fontepref.h"
#include "guia.h"
#include "idioma.h"
#include "ilha.h"
#include "iptvfontes.h"
#include "js.h"
#include "jsw.h"
#include "legacytube.h"
#include "legadrive.h"
#include "lembrete.h"
#include "lmaddon.h"
#include "ltv.h"
#include "m3u.h"
#include "perfis.h"
#include "salvosorg.h"
#include "sessao.h"
#include "lmcol.h"
#include "rotasui.h"
#include "stalker.h"
#include "sync.h"
#include "xtream.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define LS_MAX_ARQ   120   // 32 contas de IPTV, 41 nomes de addons de musica e o resto
#define LS_MAX_BYTES (384 * 1024)   // a Live TV inteira cabe com folga; mais que isso nao vai ao blob

// --- arquivos da Live TV do perfil -------------------------------------------
// nLive: os primeiros nLive nomes sao da Live TV (vao sempre, e o que sumiu
// na outra TV sai daqui). O resto sao os EXTRAS (ver listar): vao enquanto
// cabem no blob.
typedef struct { char nome[LS_MAX_ARQ][64]; int n, nLive; } Lista;

static void por(Lista *l, const char *nome) {
  for (int i = 0; i < l->n; i++) if (!strcmp(l->nome[i], nome)) return;
  if (l->n < LS_MAX_ARQ) snprintf(l->nome[l->n++], sizeof l->nome[0], "%s", nome);
}

static void porAddon(void *l, const char *nome) { por(l, nome); }

// Os nomes vem do proprio codigo de cada modulo (iptvfontes.c, m3u.c,
// xtream.c, stalker.c, ltv.c, guia.c). Modo e previa do guia ficam: sao desta TV.
static void listar(int p, Lista *l) {
  char nome[64], *reg;
  int q = p > 0 ? p : 1;
  memset(l, 0, sizeof *l);
  snprintf(nome, sizeof nome, "livetv-contas-p%d.txt", p);
  por(l, nome);
  reg = dados_ler(nome);
  for (char *s = reg; s && *s;) {
    char *f = strchr(s, '\n');
    unsigned id; int tipo, ativa;
    if (f) *f = 0;
    if (sscanf(s, "account\t%u\t%d\t%d", &id, &tipo, &ativa) == 3) {
      const char *b = tipo == IPTV_XTREAM ? "xtream" : tipo == IPTV_M3U ? "m3u" : "stalker";
      snprintf(nome, sizeof nome, "%s-p%d-s%u.txt", b, p, id);
      por(l, nome);
    }
    if (!f) break;
    s = f + 1;
  }
  free(reg);
  snprintf(nome, sizeof nome, "m3u-p%d.txt", p); por(l, nome);
  snprintf(nome, sizeof nome, "xtream-p%d.txt", p); por(l, nome);
  snprintf(nome, sizeof nome, "stalker-p%d.txt", p); por(l, nome);
  if (p <= 0) { por(l, "ltv-urls.txt"); por(l, "ltv-fontes.txt"); }
  else {
    snprintf(nome, sizeof nome, "ltv-urls-p%d.txt", p); por(l, nome);
    snprintf(nome, sizeof nome, "ltv-fontes-p%d.txt", p); por(l, nome);
  }
  snprintf(nome, sizeof nome, "guia-categorias-p%d.txt", q); por(l, nome);
  snprintf(nome, sizeof nome, "guia-ltv-fav-p%d.txt", q); por(l, nome);
  snprintf(nome, sizeof nome, "guia-addons-p%d.txt", q); por(l, nome);   // add-ons escondidos do guia
  if (p <= 0) por(l, "ltv-epgmapa.txt");                                  // grade escolhida por canal
  else { snprintf(nome, sizeof nome, "ltv-epgmapa-p%d.txt", p); por(l, nome); }
  snprintf(nome, sizeof nome, "guia-filtro-p%d.txt", q); por(l, nome);    // canais escondidos e modo de qualidade
  l->nLive = l->n;
  // EXTRAS: escolhas da pessoa que o Nuvio guarda so nesta TV. A biblioteca
  // do LegacyTube/LegacyMusic; fileiras da home (sem o limite: ver
  // sincronizavel); a fonte escolhida a mao por titulo; as categorias dos
  // Salvos; a arte escolhida; os lembretes da agenda. Ficam de fora de
  // proposito: buscas recentes (privado), logins de servidor pessoal (senha) e
  // a regra do automatico (fonteregra.txt e da TV; a copia por perfil so e
  // escrita na troca de perfil).
  legacytube_bib_nome(p, nome, sizeof nome); por(l, nome);
  if (p > 0) {
    snprintf(nome, sizeof nome, "fileirasui-p%d.txt", p); por(l, nome);
    snprintf(nome, sizeof nome, "fontepref-p%d.txt", p); por(l, nome);
    snprintf(nome, sizeof nome, "salvos-org-p%d.txt", p); por(l, nome);
    snprintf(nome, sizeof nome, "arte-escolhida-p%d.txt", p); por(l, nome);
    snprintf(nome, sizeof nome, "lembretes-p%d.txt", p); por(l, nome);
    snprintf(nome, sizeof nome, "guia-lembretes-p%d.txt", p); por(l, nome);   // lembretes de programa do guia
    snprintf(nome, sizeof nome, "ajustes-tv-p%d.txt", p); por(l, nome);       // VIRTUAL: ver ehAjustesTv
    snprintf(nome, sizeof nome, "posteres-p%d.txt", p); por(l, nome);         // = posteres.txt (ver ehPosteres)
    snprintf(nome, sizeof nome, "arena-times-p%d.txt", p); por(l, nome);
    snprintf(nome, sizeof nome, "arena-ligas-p%d.txt", p); por(l, nome);
    snprintf(nome, sizeof nome, "arena-lembretes-p%d.txt", p); por(l, nome);
    snprintf(nome, sizeof nome, "rotas-p%d.txt", p); por(l, nome);            // road maps: choices, skips and the person's own
    snprintf(nome, sizeof nome, "legacymusic-colecao-p%d.txt", p); por(l, nome);   // albums kept and own playlists
    lmaddon_nomes(p, porAddon, l);   // addons de musica: um arquivo por addon e a ordem (o link pode ter chave: nunca no log)
  }
}

// Cartazes personalizados (modelo de URL, SpatialPosters, RPDB): o arquivo e
// um so na TV (posteres.txt), sem perfil no nome; viaja com o do perfil ativo.
static int ehPosteres(const char *nome) { return !strncmp(nome, "posteres-p", 10); }

// Os ajustes que ficam so nesta TV (ajustes.h): nao ha arquivo, o texto sai de
// valor[] e volta por ajustes_legasync_aplicar. Nunca e gravado nem apagado.
static int ehAjustesTv(const char *nome) { return !strncmp(nome, "ajustes-tv-", 11); }

// O que de um arquivo viaja. Fileiras: a linha "limite N" e o teto de
// memoria DESTA TV (somenteDesteAparelho, AJ_FIL_LIMITE) e nao sai daqui —
// nem entra na impressao, senao mexer no limite mandaria a copia de novo.
static int ehFileiras(const char *nome) { return !strncmp(nome, "fileirasui", 10); }
static void sincronizavel(const char *nome, char *c) {
  char *ler = c, *esc = c;
  if (!c || !ehFileiras(nome)) return;
  while (*ler) {
    char *fim = strchr(ler, '\n');
    size_t n = fim ? (size_t)(fim - ler) + 1 : strlen(ler);
    if (strncmp(ler, "limite ", 7)) { memmove(esc, ler, n); esc += n; }
    ler += n;
  }
  *esc = 0;
}
static char *lerSincronizavel(const char *nome) {
  char *c = ehAjustesTv(nome) ? ajustes_legasync_texto() : dados_ler(ehPosteres(nome) ? "posteres.txt" : nome);
  sincronizavel(nome, c);
  return c;
}

// --- estado local (por perfil, nunca sobe) ------------------------------------
// As marcas por arquivo e o "recebido" (ver legasync.h). legasync-p{P}.txt.
static void nomeEstado(int p, char *d, unsigned n) { snprintf(d, n, "legasync-p%d.txt", p); }
static unsigned long long contaAgora(void) {   // 0 = ninguem
  const char *u = sessao_logada() ? sessao_usuario() : "";
  return u[0] ? legasync_hash(0, u) : 0;
}
static void estadoLer(int p, LsCopia *m, int *recebido, long long *tLegado) {
  unsigned long long c = contaAgora();
  char nome[40], *s;
  nomeEstado(p, nome, sizeof nome);
  s = dados_ler(nome);
  ls_estado_ler(s, m, recebido, tLegado);
  free(s);
  // Marcas de outra pessoa nao valem. (As de uma versao antiga, que nao diziam de
  // quem eram: legasync_iniciar.)
  if (c && m->conta && m->conta != c) { ls_copia_limpar(m); *recebido = 0; *tLegado = 0; }
  if (c) m->conta = c;
}
static int estadoGravar(int p, const LsCopia *m, int recebido) {   // 0 = nao gravou (disco cheio)
  char nome[40], *s = ls_estado_texto(m, recebido);
  int ok;
  nomeEstado(p, nome, sizeof nome);
  ok = s && dados_gravar(nome, s);
  free(s);
  return ok;
}
static long long agoraMs(void) { return (long long)time(NULL) * 1000LL; }
static long long marcaMax(const LsCopia *m) {
  long long t = 0;
  for (int i = 0; i < m->n; i++) if (m->a[i].t > t) t = m->a[i].t;
  return t;
}
// Mudanca local: nunca anterior a maior marca (uma TV com o relogio adiantado
// deixaria as mudancas daqui sempre "mais velhas").
static long long marcaNova(const LsCopia *m) { long long t = agoraMs(), a = marcaMax(m); return t > a ? t : a + 1; }

// A ultima troca de perfil (legasync_perfil_saindo): quem saiu, e a impressao do
// posteres.txt que ele deixou na TV.
static int saiuP = -1;
static unsigned long long saiuPosteres;

// Confere os arquivos da Live TV contra as marcas e marca o que mudou. Fio da
// tela. 1 quando alguma marca mudou. Antes de ler a conta, a marca nova vale 0
// (a da conta vence); na primeira conferencia de quem migrou da copia v2, 1.
//
// NEM TODA DIFERENCA E DA PESSOA. Na primeira conferencia depois de uma troca de
// perfil (`abrindo`), o que e um so na TV esta como o OUTRO perfil o deixou. O
// posteres.txt dele nao e deste: marca -1, que perde de tudo e nao sobe. Nos ajustes,
// se os do perfil estao como na ultima vez, a marca fica com a hora que tinha; idem
// quando o app atualizou e trouxe chaves novas. Com a hora de agora, abrir o perfil
// na TV passava por cima do que o celular tinha mudado nele.
static int varrer(int p, LsCopia *m, int recebido, long long tLegado) {
  Lista l;
  unsigned char visto[LS_MAX_ENT];
  long long tNovo;
  int mudou = 0, abrindo = saiuP >= 0 && saiuP != p;
  if (!m->n && tLegado > 0) tNovo = 1;
  else tNovo = recebido ? marcaNova(m) : 0;
  memset(visto, 0, sizeof visto);
  listar(p, &l);
  for (int i = 0; i < l.n; i++) {
    char *c = lerSincronizavel(l.nome[i]), g[80];
    unsigned long long hc = c && c[0] ? legasync_hash(0, c) : 0;
    int ajustes = ehAjustesTv(l.nome[i]), semTexto = ajustes && !c;
    long long t = tNovo;
    LsArq *e;
    free(c);
    legasync_nome_generico(l.nome[i], p, g, sizeof g);
    e = ls_achar(m, g);
    if (semTexto) {                                    // sem o texto agora (edicao de outro perfil): nao sumiu nada
      if (e) visto[e - m->a] = 1;
      continue;
    }
    if (ajustes) {
      unsigned long long chaves = 0, doPerfil = 0;
      ajustes_legasync_impressoes(&chaves, &doPerfil);
      if (!e) { if (t > 1) t = 0; }                    // a primeira vez aqui: a da conta vence
      else if (chaves != m->ajChaves || (abrindo && doPerfil == m->ajPerfil)) t = e->t;
      if (chaves != m->ajChaves || doPerfil != m->ajPerfil) { m->ajChaves = chaves; m->ajPerfil = doPerfil; mudou = 1; }
    } else if (abrindo && ehPosteres(l.nome[i]) && hc == saiuPosteres) t = -1;
    if (!e) {
      if (!hc || !(e = ls_por_vivo(m, g))) continue;
      e->h = hc; e->t = t; mudou = 1;
    } else if (e->h != hc) { e->h = hc; e->t = t; mudou = 1; }
    visto[e - m->a] = 1;
  }
  // Saiu da lista (conta tirada, arquivo apagado): fica a marca de apagado.
  for (int i = 0; i < m->n; i++)
    if (!visto[i] && m->a[i].h) { m->a[i].h = 0; m->a[i].t = tNovo; mudou = 1; }
  saiuP = -1;
  return mudou;
}

// Ha Live TV nesta TV: conta de IPTV ou lista (M3U, Xtream, Stalker, por
// URL). So as FONTES: a home, a biblioteca do LegacyTube e os add-ons
// escondidos do guia existem numa TV recem-instalada, e contavam como "ja tem
// Live TV" — a TV com o LegaSync desligado nunca recebia (log SEI-120G).
static int temLiveTv(int p) {
  Lista l;
  if (iptv_contas(NULL, 0) > 0) return 1;
  listar(p, &l);
  for (int i = 0; i < l.nLive; i++) {
    const char *n = l.nome[i];
    char *c;
    int tem;
    if (strncmp(n, "m3u-", 4) && strncmp(n, "xtream-", 7) && strncmp(n, "stalker-", 8) &&
        strncmp(n, "ltv-urls", 8)) continue;
    c = dados_ler(n);
    tem = c && c[strspn(c, " \t\r\n")];
    free(c);
    if (tem) return 1;
  }
  return 0;
}

// Desligada, so recebe a TV que nunca a usou neste perfil e nao tem Live TV
// (instalacao nova, outra TV da casa). Quem a DESLIGOU e tirou as listas daqui nao quer
// que elas voltem; e as marcas de antes diriam "apagado agora", e elas sumiriam da conta
// e de todos os aparelhos.
static int recebeDesligado(int p) {
  int recebido = 1, sim;
  long long tLegado;
  LsCopia *m;
  if (temLiveTv(p) || !(m = calloc(1, sizeof *m))) return 0;
  estadoLer(p, m, &recebido, &tLegado);
  sim = !recebido && !m->desligado;
  free(m);
  return sim;
}

// --- envio ---------------------------------------------------------------------
// --- Google Drive (legadrive.h): a mesma copia, outro lugar ----------------------
static pthread_mutex_t driveMu = PTHREAD_MUTEX_INITIALIZER;
static char *drivePendente;      // copia do Drive para o fio da tela aplicar
static int drivePendenteP;       // perfil da rodada que a trouxe
static int drivePendenteLeu;     // a rodada conversou com o Drive (conta como "leu")
static int driveOcupado, driveCutucar;
static Uint32 driveProxima;
// TROCA DE CONTA DO DRIVE (legadrive.h, varias contas): a rodada leva a conta
// em que comecou (nada e pedido se a ativa mudar no meio) e o resultado de uma
// conta que ja nao e a ativa e jogado fora. Na PRIMEIRA rodada depois de uma
// troca (ou do primeiro login), a copia da conta nova vem primeiro: havendo
// copia la, nada sobe nessa rodada e ela vence aqui arquivo a arquivo
// (aplicarCopia com lsRemotoPrimeiro), para os dados de uma conta nunca
// sobrescreverem os da outra. Sem copia la, a daqui sobe como sempre.
static int drivePendenteConta;   // conta da rodada que trouxe a copia
static int drivePendenteForcar;  // a copia veio da primeira rodada depois da troca
static int driveContaVista = -1; // fio da tela: a conta ativa da ultima olhada (-1 ainda nao olhou)
static int driveRemotoPrimeiro;  // fio da tela: a proxima rodada toma a copia de la primeiro
static int lsRemotoPrimeiro;     // aplicarCopia: a copia de la vence onde difere
static int lsDoDrive;            // aplicarCopia: a copia veio de uma rodada do Drive, que ja enviou a daqui
static unsigned driveUltimoOk;   // fio da tela: SDL_GetTicks da ultima rodada que leu
unsigned legasync_drive_ultimo_ok(void) { return driveUltimoOk; }
typedef struct { int p, conta, primeiro; } RodadaDrive;

static char *exportarCom(int p, const char *baseObj);
static void *fioDrive(void *a) {
  RodadaDrive rd = *(RodadaDrive *)a;
  int p = rd.p, leu, forcar = 0;
  char id[160], *remoto = NULL, *local;
  free(a);
  leu = legadrive_baixar(p, &remoto, id, sizeof id, rd.conta);
  // Primeira rodada da conta nova com copia la: so recebe (ver acima).
  if (leu && rd.primeiro && remoto) forcar = 1;
  // A copia daqui ja mesclada com a do Drive: so sobe quando difere de la.
  local = leu && !forcar ? exportarCom(p, remoto) : NULL;
  if (local) {
    LsCopia *a1 = calloc(1, sizeof *a1), *a2 = calloc(1, sizeof *a2);
    int igual = 0;
    if (a1 && a2 && remoto && ls_copia_ler(local, a1) && ls_copia_ler(remoto, a2))
      igual = ls_impressao(a1) == ls_impressao(a2);
    if (a1) { ls_copia_limpar(a1); free(a1); }
    if (a2) { ls_copia_limpar(a2); free(a2); }
    if (!igual) legadrive_enviar(p, id, local, rd.conta);
    free(local);
  }
  pthread_mutex_lock(&driveMu);
  if (leu) {
    free(drivePendente); drivePendente = remoto; remoto = NULL;
    drivePendenteP = p; drivePendenteLeu = 1;
    drivePendenteConta = rd.conta; drivePendenteForcar = forcar;
  }
  driveOcupado = 0;
  pthread_mutex_unlock(&driveMu);
  free(remoto);
  return NULL;
}

static int aplicarCopia(const char *o, int marcarRecebido);
static void cutucarDrive(void);
static void passoDrive(Uint32 agora) {
  static int carregado;
  char *pend = NULL;
  int p = perfis_ativo(), rodar = 0, leu = 0, forcar = 0, conta, primeiro = 0;
  if (!carregado) { legadrive_carregar(); carregado = 1; driveProxima = agora + 8000u; }
  conta = lgd_conta_ativa(LGD_DRIVE);
  if (driveContaVista >= 0 && conta != driveContaVista && conta) {
    driveRemotoPrimeiro = 1;   // outra conta (ou o primeiro login): a copia de la primeiro
    cutucarDrive();
    printf("[legasync] google drive: conta %d no lugar da %d; a copia dela vem primeiro\n", conta, driveContaVista);
    fflush(stdout);
  }
  driveContaVista = conta;
  pthread_mutex_lock(&driveMu);
  pend = drivePendente; drivePendente = NULL;
  leu = drivePendenteLeu; drivePendenteLeu = 0;
  forcar = drivePendenteForcar; drivePendenteForcar = 0;
  // Trocou de perfil com a rodada no ar: a copia era do outro perfil. Trocou
  // de conta do Drive: era da outra conta.
  if (drivePendenteP != p || (leu && drivePendenteConta != conta)) { free(pend); pend = NULL; leu = 0; forcar = 0; }
  if (legadrive_ligado() && !driveOcupado && (driveCutucar || agora >= driveProxima)) {
    // Desligado, so vale buscar quando esta TV recebe assim mesmo (recebeDesligado).
    rodar = ajustes_legasync_livetv() || recebeDesligado(p);
    driveCutucar = 0;
    driveProxima = agora + 5u * 60u * 1000u;
    if (rodar) driveOcupado = 1;
  }
  pthread_mutex_unlock(&driveMu);
  if (leu) {
    // A copia do Drive com o mesmo envelope do blob da conta. Sem copia la,
    // a rodada conta como "leu" do mesmo jeito: o proximo envio pode subir.
    lsRemotoPrimeiro = forcar; lsDoDrive = 1;
    if (aplicarCopia(pend, 1)) printf("[legasync] veio do google drive%s\n", forcar ? " (conta nova, a copia dela primeiro)" : "");
    lsRemotoPrimeiro = lsDoDrive = 0;
    driveRemotoPrimeiro = 0;
    driveUltimoOk = agora ? agora : 1;   // a rodada da conta nova conversou com o Drive: dai em diante, a mescla de sempre
    free(pend);
  }
  if (rodar) {
    pthread_t f;
    RodadaDrive *rd = malloc(sizeof *rd);
    primeiro = driveRemotoPrimeiro;
    if (rd) { rd->p = p; rd->conta = conta; rd->primeiro = primeiro; }
    if (rd && pthread_create(&f, NULL, fioDrive, rd) == 0) pthread_detach(f);
    else { free(rd); pthread_mutex_lock(&driveMu); driveOcupado = 0; pthread_mutex_unlock(&driveMu); }
  }
}
static void cutucarDrive(void) { pthread_mutex_lock(&driveMu); driveCutucar = 1; pthread_mutex_unlock(&driveMu); }

// A ultima copia da conta que chegou (mesmo com o LegaSync desligado): ligar
// o ajuste aplica esta, sem esperar o proximo blob (que pode nem mudar).
static char *contaCopia;         // objeto legasync_v1 (malloc) ou NULL = a conta nao tem
static int contaCopiaP = -1;     // perfil dela; -1 = nenhum blob chegou ainda
static unsigned long long contaCopiaDe;   // de quem ela e (contaAgora): recusada a sessao, outra pessoa pode entrar

static Uint32 lsProxima;         // proxima conferencia dos arquivos (legasync_passo)

void legasync_sincronizar_agora(void) {
  lsProxima = 0;   // a conferencia dos arquivos sai no proximo quadro
  cutucarDrive();  // so vale com o Drive ligado (passoDrive)
}

// Poe em dia as marcas do perfil ativo. O que mudou nesta TV vale agora, e sobe no
// proximo ciclo do sync (o blob costurado leva a copia nova) e na proxima rodada do Drive.
static void conferir(int p) {
  int recebido;
  long long tLegado;
  LsCopia *m;
  // Sem conta Nuvio o Drive ainda serve: a mudanca local vale para os dois.
  if ((!sessao_logada() && !legadrive_ligado()) || !(m = calloc(1, sizeof *m))) return;
  estadoLer(p, m, &recebido, &tLegado);
  if (!ajustes_legasync_livetv()) {
    // Desligada numa versao que nao anotava isso, ou pela copia dos ajustes desta TV:
    // as marcas param aqui (legasync_ajuste_mudou).
    if (recebido) { m->desligado = 1; estadoGravar(p, m, 0); }
  } else {
    ajustes_legasync_espelhar();   // a legenda principal mora no player: valor[] em dia antes de ler
    // Sem gravar a marca nao ha o que anunciar: com o disco cheio isto se repetia a cada 10 s.
    if (varrer(p, m, recebido, tLegado) && estadoGravar(p, m, recebido) && recebido) {
      sync_marcar_ajustes_sujos();
      cutucarDrive();
      printf("[legasync] Live TV mudou nesta TV; vai para a conta no proximo ciclo\n");
      fflush(stdout);
    }
  }
  free(m);
}

void legasync_passo(void) {
  Uint32 agora = SDL_GetTicks();
  // Editando os ajustes de outro perfil: valor[] e o ajuste ligado/desligado sao os dele.
  if (ajustes_edicao_perfil()) return;
  passoDrive(agora);
  if (agora < lsProxima) return;
  lsProxima = agora + 10000u;
  conferir(perfis_ativo());
}

void legasync_perfil_saindo(void) {
  char *c;
  if (!ajustes_edicao_perfil()) conferir(perfis_ativo());
  c = dados_ler("posteres.txt");
  saiuPosteres = c && c[0] ? legasync_hash(0, c) : 0;
  free(c);
  saiuP = perfis_ativo();
}

int legasync_manda(const char *nomeLocal) {
  int recebido, sim;
  long long tLegado;
  char g[80];
  const LsArq *e;
  LsCopia *m;
  if (!ajustes_legasync_livetv() || !(m = calloc(1, sizeof *m))) return 0;
  estadoLer(perfis_ativo(), m, &recebido, &tLegado);
  legasync_nome_generico(nomeLocal, perfis_ativo(), g, sizeof g);
  e = ls_achar(m, g);
  sim = recebido && e && e->t > 0;
  free(m);
  return sim;
}

// O que sair da conta NAO apaga do aparelho (sync_esquecer_usuario). Na duvida, fora
// daqui: um nome a menos so perde o que mudou nos ultimos minutos.
static int ficaNoAparelho(const char *g) {
  static const char *const F[] = { "legacytube-", "guia-categorias-", "guia-ltv-fav-", "guia-addons-", "guia-filtro-", "ltv-epgmapa", "arena-" };
  for (unsigned i = 0; i < sizeof F / sizeof *F; i++) if (!strncmp(g, F[i], strlen(F[i]))) return 1;
  return 0;
}
// Ha marca de um arquivo que ja nao esta aqui. (Os dois nomes virtuais nao contam:
// o texto deles e do perfil ativo.)
static int faltaArquivo(int p, const LsCopia *m) {
  for (int i = 0; i < m->n; i++) {
    char local[80], *c;
    int falta;
    legasync_nome_local(m->a[i].g, p, local, sizeof local);
    if (!m->a[i].h || ehAjustesTv(local) || ehPosteres(local)) continue;
    c = dados_ler(local);
    falta = !c || !c[0];
    free(c);
    if (falta) return 1;
  }
  return 0;
}
void legasync_iniciar(void) {
  int fora = !sessao_logada(), dono = 0;
  unsigned long long c = contaAgora();
  LsCopia *m = calloc(1, sizeof *m);
  if (!m) return;
  for (int p = 0; p <= 32; p++) {                     // 32: ver ajustes_perfil_esquecer
    char nome[40], *s;
    int recebido;
    long long tLegado;
    nomeEstado(p, nome, sizeof nome);
    if (!(s = dados_ler(nome))) continue;
    ls_estado_ler(s, m, &recebido, &tLegado);
    free(s);
    if (m->conta) dono = 1;
    else if (fora || faltaArquivo(p, m)) dados_apagar(nome);
    else if (c && !tLegado) { m->conta = c; estadoGravar(p, m, recebido); }
  }
  free(m);
  // Ninguem na conta, e nenhuma marca que diga de quem e: o Google Drive ligado e
  // de quem saiu numa versao que ainda nao o desligava.
  if (fora && !dono) legadrive_esquecer();
}
void legasync_esquecer(void) {
  LsCopia *m = calloc(1, sizeof *m);
  // O Drive era de quem saiu: a proxima pessoa nao recebe dele nem escreve
  // nele. Uma rodada no ar para no pedido seguinte e o que ela trouxer e de uma
  // conta que ja nao e a ativa (passoDrive).
  legadrive_esquecer();
  for (int p = 0; p <= 32; p++) {                     // 32: ver ajustes_perfil_esquecer
    char nome[40];
    int recebido = 0;
    long long tLegado = 0;
    nomeEstado(p, nome, sizeof nome);
    if (m) estadoLer(p, m, &recebido, &tLegado);
    if (!m || !m->conta) { dados_apagar(nome); continue; }
    if (recebido && p == perfis_ativo() && ajustes_legasync_livetv()) varrer(p, m, recebido, tLegado);   // o que mudou nos ultimos segundos
    for (int i = 0; i < m->n; ) if (m->a[i].t > 1 && ficaNoAparelho(m->a[i].g)) i++; else m->a[i] = m->a[--m->n];
    m->desligado = 0; m->ajChaves = m->ajPerfil = 0;
    // Sem "recebido": a conta e lida de novo antes de esta TV enviar, e o que
    // aparecer ou sumir ate la perde para a copia dela (varrer). Com o disco cheio, o
    // estado antigo ficaria la com as marcas das listas: melhor nenhum.
    if (!m->n || !estadoGravar(p, m, 0)) dados_apagar(nome);
  }
  saiuP = -1;
  free(m);
  free(contaCopia);
  contaCopia = NULL; contaCopiaP = -1;
  pthread_mutex_lock(&driveMu);
  free(drivePendente);
  drivePendente = NULL; drivePendenteLeu = drivePendenteForcar = 0;
  pthread_mutex_unlock(&driveMu);
  driveUltimoOk = 0;   // o "ha N min" era da rodada dele
}

// Os modulos releem do disco o que a LegaSync leva.
static void relerModulos(int p) {
  iptv_contas_recarregar();
  m3u_fontes_invalidar(); xtream_fontes_invalidar(); stalker_fontes_invalidar();
  ltv_urls_carregar(p);
  ltv_pref_carregar(p);
  guia_reler_escolhas();
  legacytube_bib_recarregar();
  fil_recarregar();
  fontepref_recarregar();
  sorg_recarregar();
  arteesc_recarregar();
  agenda_recarregar();
  lembrete_carregar(p);
  arena_recarregar();   // times seguidos, ligas e lembretes da Legacy Arena
  lmaddon_recarregar();
  if (rotasui_recarregar) rotasui_recarregar();
  if (lmcol_recarregar) lmcol_recarregar();
}
void legasync_apagar_arquivos(void) {
  Lista *l = malloc(sizeof *l);
  for (int p = 0; l && p <= 32; p++) {                // 32: ver ajustes_perfil_esquecer
    char nome[40];
    listar(p, l);
    for (int i = 0; i < l->n; i++)
      if (!ehAjustesTv(l->nome[i])) dados_apagar(ehPosteres(l->nome[i]) ? "posteres.txt" : l->nome[i]);
    nomeEstado(p, nome, sizeof nome);
    dados_apagar(nome);
  }
  free(l);
  // O guia nao recarrega aqui (guia_recarregar poe um fio no ar): a sessao de quem entrou
  // abre a seguir e o monta de novo (perfilAbrirSessao).
  relerModulos(perfis_ativo());
  ajustes_posteres_recarregar();
}

void legasync_ajuste_mudou(void) {
  int outro = ajustes_edicao_perfil(), p = outro ? outro : perfis_ativo(), ligou = ajustes_legasync_livetv(), recebido;
  long long tLegado;
  LsCopia *m = calloc(1, sizeof *m);
  if (m) {
    estadoLer(p, m, &recebido, &tLegado);
    // Desligou: o que mudou nos ultimos segundos leva a hora certa, e as marcas param ai.
    if (!ligou && recebido && !outro) { ajustes_legasync_espelhar(); varrer(p, m, recebido, tLegado); }
    m->desligado = !ligou;
    // Nos dois casos a conta e lida de novo antes de esta TV enviar, e o que mudou ou
    // sumiu desde a ultima marca fica com marca 0 (varrer): numa TV desligada as listas
    // podem ter sido tiradas so daqui, e ligar nao pode tira-las dos outros aparelhos.
    estadoGravar(p, m, 0);
    free(m);
  }
  if (outro || !ligou) return;
  // Ligou: a copia da conta que ja chegou vale agora (le antes de enviar).
  if (contaCopiaP == p && contaCopiaDe == contaAgora()) aplicarCopia(contaCopia, 1);
  cutucarDrive();
}

char *legasync_exportar(const char *base) {
  const char *o = base ? js_valor_raiz_em(base, NULL, "legasync_v1") : NULL;
  return exportarCom(perfis_ativo(), o && *o == '{' ? o : NULL);
}

// A copia daqui (as marcas + o conteudo de agora), mesclada com `baseObj` (a
// da conta ou do Drive, pode ser NULL). Fio do sync ou do Drive: so LE.
static char *exportarCom(int p, const char *baseObj) {
  LsCopia *m, *b;
  int recebido;
  long long tLegado;
  char *r = NULL;
  if (!ajustes_legasync_livetv()) return NULL;
  if (!(m = calloc(1, sizeof *m))) return NULL;
  estadoLer(p, m, &recebido, &tLegado);
  if (!recebido || !m->n) { free(m); return NULL; }   // ainda nao leu a conta: nada sobe
  for (int i = 0; i < m->n; i++) {
    LsArq *e = &m->a[i];
    char local[80], *c;
    if (!e->h || e->t < 0) continue;                   // apagado: vai so a marca; -1: nao e deste perfil (varrer)
    legasync_nome_local(e->g, p, local, sizeof local);
    c = lerSincronizavel(local);
    // Sumiu depois da conferencia: marca sem conteudo que perde de qualquer
    // uma (t -2), para a mescla manter a de la; o passo marca o apagado.
    if (!c || !c[0]) { free(c); e->t = -2; continue; }
    e->h = legasync_hash(0, c);                        // mudou depois da conferencia: o passo remarca
    e->c = c;
  }
  // Marca de apagado que ainda nao venceu a de la: a mescla decide.
  if (baseObj && (b = calloc(1, sizeof *b))) {
    if (ls_copia_ler(baseObj, b)) {
      // A mesma marca e outro conteudo: fica o de la (legasync.h).
      for (int i = 0; i < b->n; i++) {
        const LsArq *be = &b->a[i];
        LsArq *e = ls_achar(m, be->g);
        if (e && e->t == be->t && e->h != be->h && (be->c || !be->h)) e->t--;
      }
      ls_mesclar(m, b);
    }
    ls_copia_limpar(b);
    free(b);
  }
  // Nao e deste perfil, ou sumiu depois da conferencia, e la tambem nao ha: nem a marca vai.
  for (int i = 0; i < m->n; ) if (m->a[i].t < 0 && !m->a[i].c) m->a[i] = m->a[--m->n]; else i++;
  r = ls_copia_texto(m, dados_aparelho_id(), LS_MAX_BYTES);
  if (!r) { printf("[legasync] Live TV grande demais para o blob, nao enviada\n"); fflush(stdout); }
  ls_copia_limpar(m);
  free(m);
  return r;
}

// --- recebimento -----------------------------------------------------------------
int legasync_aplicar_blob(const char *blob) {
  const char *o = blob ? js_valor_raiz_em(blob, NULL, "legasync_v1") : NULL;
  if (!blob) return 0;
  if (o && *o != '{') o = NULL;
  free(contaCopia);
  contaCopia = NULL;
  if (o) { const char *of = js_fim(o); if (of) contaCopia = strndup(o, (size_t)(of - o)); }
  contaCopiaP = perfis_ativo();
  contaCopiaDe = contaAgora();
  return aplicarCopia(contaCopia, ajustes_legasync_livetv());
}

int legasync_aplicar_objeto(const char *o) { return aplicarCopia(o, ajustes_legasync_livetv()); }

// Aplica, arquivo a arquivo, o que vence em `o` (NULL = la nao ha copia).
// `marcarRecebido`: esta leitura conta como "leu a conta".
static int aplicarCopia(const char *o, int marcarRecebido) {
  int p = perfis_ativo(), ligado = ajustes_legasync_livetv(), recebido, entrando, escritos = 0, apagados = 0;
  long long tLegado;
  LsCopia *m, *r;
  if (!ligado) {
    if (!o || !recebeDesligado(p)) return 0;
    marcarRecebido = 1;
  }
  if (!(m = calloc(1, sizeof *m))) return 0;
  if (!(r = calloc(1, sizeof *r))) { free(m); return 0; }
  ajustes_legasync_espelhar();
  estadoLer(p, m, &recebido, &tLegado);
  varrer(p, m, recebido, tLegado);   // as marcas daqui em dia antes de comparar
  // ENTRANDO: a primeira leitura da conta numa TV que nao migrou. O que esta
  // TV tinha antes (marca 0: padrao de instalacao nova) perde para a conta
  // mesmo com a marca de la tambem 0; apagar, nao (so troca conteudo).
  entrando = marcarRecebido && !recebido;
  if (o && ls_copia_ler(o, r)) {
    for (int i = 0; i < r->n; i++) {
      LsArq *re = &r->a[i], *lo = ls_achar(m, re->g);
      unsigned long long h = re->h;
      char local[80];
      if (lo && lo->h == re->h && re->t > lo->t) lo->t = re->t;   // o mesmo conteudo: vale a marca mais nova
      int vence = ls_vence(lo, re) ||
                  (entrando && lo && lo->t <= 0 && re->h && re->c && lo->h != re->h) ||
                  // Primeira rodada de outra conta do Drive: a copia dela vence onde difere.
                  (lsRemotoPrimeiro && re->h && re->c && (!lo || lo->h != re->h));
      if (!strstr(re->g, "-p{P}") || !vence) continue;   // so nomes deste perfil
      legasync_nome_local(re->g, p, local, sizeof local);
      if (!ls_nome_permitido(local)) continue;
      if (ehAjustesTv(local)) {                        // virtual: entra em valor[], nunca apaga
        char *meu;
        if (!re->h) continue;
        if (ajustes_legasync_aplicar(re->c) > 0) escritos++;
        // A marca e do texto DESTA TV. O de la pode ter uma chave que esta versao nao
        // conhece, ou faltar uma daqui: com a marca dele, a conferencia seguinte via
        // "mudou agora", e as duas TVs respondiam uma a outra para sempre.
        if ((meu = lerSincronizavel(local)) && meu[0]) h = legasync_hash(0, meu);
        free(meu);
        ajustes_legasync_impressoes(&m->ajChaves, &m->ajPerfil);
      } else if (ehPosteres(local)) {                  // o posteres.txt da TV
        if (re->h ? dados_gravar("posteres.txt", re->c) : (dados_apagar("posteres.txt"), 1)) {
          ajustes_posteres_recarregar();
          if (re->h) escritos++; else apagados++;
        }
      } else if (!re->h) {                             // apagado la: sai daqui
        char *ja = dados_ler(local);
        if (ja) { dados_apagar(local); apagados++; }
        free(ja);
      } else {
        char *grava = re->c, *junto = NULL;
        // Fileiras: o limite desta TV fica (sincronizavel tirou o da outra).
        if (ehFileiras(local)) {
          char *meu = dados_ler(local), *lim = NULL;
          for (char *q = meu; q && *q; ) {
            if (!strncmp(q, "limite ", 7)) { lim = q; break; }
            q = strchr(q, '\n'); if (q) q++;
          }
          if (lim) {
            size_t nl = strcspn(lim, "\n"), nv = strlen(re->c);
            if ((junto = malloc(nv + nl + 3))) {
              memcpy(junto, re->c, nv);
              if (nv && re->c[nv - 1] != '\n') junto[nv++] = '\n';
              memcpy(junto + nv, lim, nl);
              junto[nv + nl] = '\n'; junto[nv + nl + 1] = 0;
              grava = junto;
            }
          }
          free(meu);
        }
        if (!dados_gravar(local, grava)) { free(junto); continue; }
        free(junto);
        escritos++;
      }
      if (!lo && !(lo = ls_por(m, re->g))) continue;
      lo->h = h; lo->t = re->t;                        // a marca de la passa a ser a daqui
    }
  }
  ls_copia_limpar(r);
  free(r);
  // Desligada e sem nada a receber, continua uma TV que nunca a usou (recebeDesligado).
  if (entrando && (ligado || escritos || apagados)) {
    recebido = 1;
    printf("[legasync] leu a copia da conta (%s): esta TV ja pode enviar a dela\n", o ? "havia copia" : "sem copia");
    fflush(stdout);
  }
  estadoGravar(p, m, recebido);
  free(m);
  if (!escritos && !apagados) {
    // O que so existe aqui sobe agora. Para o Drive, so quando a rodada que trouxe a copia
    // nao enviou a daqui: pedir outra a cada rodada sem novidade era baixar sem parar.
    if (recebido) { sync_marcar_ajustes_sujos(); if (!lsDoDrive || lsRemotoPrimeiro || entrando) cutucarDrive(); }
    return 0;
  }
  relerModulos(p);
  guia_recarregar(1);
  lmaddon_checar_novos();   // addons de musica: os que chegaram agora sao verificados aqui
  if (!ligado) ajustes_legasync_livetv_ligar();
  sync_marcar_ajustes_sujos();   // a copia da conta pode nao ter o que so existia aqui
  cutucarDrive();
  printf("[legasync] copia aplicada: %d arquivo(s) escrito(s), %d apagado(s), enviada por outra TV\n", escritos, apagados);
  fflush(stdout);
  ilha_avisar("legasync", ILHA_OK, "aj_rotate-cw", i18n("LegaSync: atualizado por outra TV"), 4000u, 0);
  return 1;
}
