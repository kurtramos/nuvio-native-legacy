// Ver legasync.h.
#include "legasync.h"
#include "agenda.h"
#include "ajustes.h"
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
#include "ltv.h"
#include "m3u.h"
#include "perfis.h"
#include "salvosorg.h"
#include "sessao.h"
#include "stalker.h"
#include "sync.h"
#include "xtream.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define LS_MAX_ARQ   80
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
  }
}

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
  char *c = dados_ler(nome);
  sincronizavel(nome, c);
  return c;
}

// Impressao digital do que existe (nome + conteudo). 0 = nada configurado.
static unsigned long long impressao(int p, int *temConta) {
  Lista l;
  unsigned long long h = 0;
  int algum = 0;
  listar(p, &l);
  if (temConta) *temConta = iptv_contas(NULL, 0) > 0;
  for (int i = 0; i < l.n; i++) {
    char *c = lerSincronizavel(l.nome[i]), g[80];
    if (!c || !c[0]) { free(c); continue; }
    legasync_nome_generico(l.nome[i], p, g, sizeof g);
    h = legasync_hash(h, g);
    h = legasync_hash(h, c);
    algum = 1;
    free(c);
  }
  return algum ? h : 0;
}

// --- estado local (por perfil, nunca sobe) ------------------------------------
typedef struct { unsigned long long hash; long long t; } Estado;

static void nomeEstado(int p, char *d, unsigned n) { snprintf(d, n, "legasync-p%d.txt", p); }
static Estado lerEstado(int p) {
  Estado e = { 0, 0 };
  char nome[40], *s;
  nomeEstado(p, nome, sizeof nome);
  s = dados_ler(nome);
  if (s) { sscanf(s, "hash\t%llx\nt\t%lld", &e.hash, &e.t); free(s); }
  return e;
}
static void gravarEstado(int p, Estado e) {
  char nome[40], s[96];
  nomeEstado(p, nome, sizeof nome);
  snprintf(s, sizeof s, "hash\t%llx\nt\t%lld\n", e.hash, e.t);
  dados_gravar(nome, s);
}
static long long agoraMs(void) { return (long long)time(NULL) * 1000LL; }
// Mudanca local: nunca anterior a ultima marca (uma copia de uma TV com o
// relogio adiantado deixaria as mudancas daqui sempre "mais velhas").
static long long marcaNova(long long antes) { long long t = agoraMs(); return t > antes ? t : antes + 1; }

// --- envio ---------------------------------------------------------------------
// --- Google Drive (legadrive.h): a mesma copia, outro lugar ----------------------
static pthread_mutex_t driveMu = PTHREAD_MUTEX_INITIALIZER;
static char *drivePendente;      // copia do Drive para o fio da tela aplicar
static int drivePendenteP;       // perfil da rodada que a trouxe
static int driveOcupado, driveCutucar;
static Uint32 driveProxima;

static char *exportarDe(int p);
static void *fioDrive(void *a) {
  int p = (int)(long)a;
  char *local = exportarDe(p);
  char *aplicar = legadrive_rodada(p, local);
  free(local);
  pthread_mutex_lock(&driveMu);
  if (aplicar) { free(drivePendente); drivePendente = aplicar; drivePendenteP = p; }
  driveOcupado = 0;
  pthread_mutex_unlock(&driveMu);
  return NULL;
}

static void passoDrive(Uint32 agora) {
  static int carregado;
  char *pend = NULL;
  int p = perfis_ativo(), rodar = 0;
  if (!carregado) { legadrive_carregar(); carregado = 1; driveProxima = agora + 8000u; }
  pthread_mutex_lock(&driveMu);
  pend = drivePendente; drivePendente = NULL;
  // Trocou de perfil com a rodada no ar: a copia era do outro perfil.
  if (pend && drivePendenteP != p) { free(pend); pend = NULL; }
  if (legadrive_ligado() && !driveOcupado && (driveCutucar || agora >= driveProxima)) {
    // Desligado, so vale buscar quando esta TV nao tem Live TV (a regra de legasync_aplicar_objeto).
    rodar = ajustes_legasync_livetv() || !impressao(p, NULL);
    driveCutucar = 0;
    driveProxima = agora + 5u * 60u * 1000u;
    if (rodar) driveOcupado = 1;
  }
  pthread_mutex_unlock(&driveMu);
  if (pend) {
    // A copia do Drive com o mesmo envelope do blob da conta.
    if (legasync_aplicar_objeto(pend)) printf("[legasync] veio do google drive\n");
    free(pend);
  }
  if (rodar) {
    pthread_t f;
    if (pthread_create(&f, NULL, fioDrive, (void *)(long)p) == 0) pthread_detach(f);
    else { pthread_mutex_lock(&driveMu); driveOcupado = 0; pthread_mutex_unlock(&driveMu); }
  }
}
static void cutucarDrive(void) { pthread_mutex_lock(&driveMu); driveCutucar = 1; pthread_mutex_unlock(&driveMu); }

void legasync_passo(void) {
  static Uint32 proxima;
  Uint32 agora = SDL_GetTicks();
  int p;
  passoDrive(agora);
  if (agora < proxima) return;
  proxima = agora + 10000u;
  // Sem conta Nuvio o Drive ainda serve: a mudanca local vale para os dois.
  if (!ajustes_legasync_livetv() || (!sessao_logada() && !legadrive_ligado())) return;
  p = perfis_ativo();
  { Estado e = lerEstado(p);
    unsigned long long h = impressao(p, NULL);
    if (h && h != e.hash) {
      // Mudou nesta TV desde a ultima troca com a conta: vale agora, e sobe no
      // proximo ciclo do sync (o blob costurado leva a copia nova).
      e.hash = h; e.t = marcaNova(e.t);
      gravarEstado(p, e);
      sync_marcar_ajustes_sujos();
      cutucarDrive();
      printf("[legasync] Live TV mudou nesta TV; vai para a conta no proximo ciclo\n");
      fflush(stdout);
    } }
}

void legasync_ajuste_mudou(void) {
  int p = perfis_ativo();
  if (ajustes_legasync_livetv()) {
    Estado e = lerEstado(p);
    unsigned long long h = impressao(p, NULL);
    // Mudou com o LegaSync desligado (ou nunca ligou): a Live TV daqui e a mais nova.
    if (!e.t || h != e.hash) e.t = marcaNova(e.t);
    e.hash = h;
    gravarEstado(p, e);
    sync_marcar_ajustes_sujos();
    cutucarDrive();
  }
}

char *legasync_exportar(void) { return exportarDe(perfis_ativo()); }
static char *exportarDe(int p) {
  Lista l, fora;
  Jsw w;
  Estado e;
  size_t total = 0;
  char *r;
  if (!ajustes_legasync_livetv()) return NULL;
  e = lerEstado(p);
  if (!e.hash) return NULL;   // nada configurado: nunca sobe uma Live TV vazia por cima
  listar(p, &l);
  memset(&fora, 0, sizeof fora);
  jsw_iniciar(&w);
  jsw_obj_ini(&w);
  jsw_ci(&w, "v", 2);         // 2: traz extras e a lista "fora"
  jsw_ci(&w, "t", e.t);
  { char h[20]; snprintf(h, sizeof h, "%llx", e.hash); jsw_cs(&w, "h", h); }
  jsw_cs(&w, "de", dados_aparelho_id());
  jsw_chave(&w, "arquivos");
  jsw_obj_ini(&w);
  for (int i = 0; i < l.n; i++) {
    char *c = lerSincronizavel(l.nome[i]), g[80];
    size_t k;
    if (!c || !c[0]) { free(c); continue; }
    k = strlen(c);
    legasync_nome_generico(l.nome[i], p, g, sizeof g);
    // Extra que nao cabe fica de fora, e a outra TV fica sabendo (nao apaga o dela).
    if (i >= l.nLive && total + k > LS_MAX_BYTES) { por(&fora, g); free(c); continue; }
    total += k;
    jsw_cs(&w, g, c);
    free(c);
  }
  jsw_obj_fim(&w);
  if (fora.n) {
    jsw_chave(&w, "fora");
    jsw_arr_ini(&w);
    for (int i = 0; i < fora.n; i++) jsw_str(&w, fora.nome[i]);
    jsw_arr_fim(&w);
    printf("[legasync] %d extra(s) grande(s) demais ficaram fora da copia\n", fora.n);
  }
  jsw_obj_fim(&w);
  r = total <= LS_MAX_BYTES && jsw_texto_final(&w) ? strdup(jsw_texto_final(&w)) : NULL;
  if (total > LS_MAX_BYTES) { printf("[legasync] Live TV com %zu bytes: grande demais para o blob, nao enviada\n", total); fflush(stdout); }
  jsw_livre(&w);
  return r;
}

// --- recebimento -----------------------------------------------------------------
// Fim da string JSON que comeca na aspa `p` (aponta para a aspa de fechamento).
static const char *fimTexto(const char *p, const char *f) {
  for (p++; p < f && *p; p++) {
    if (*p == '\\' && p + 1 < f) { p++; continue; }
    if (*p == '"') return p;
  }
  return NULL;
}

int legasync_aplicar_blob(const char *blob) {
  const char *o;
  if (!blob || !(o = js_valor_raiz_em(blob, NULL, "legasync_v1")) || *o != '{') return 0;
  return legasync_aplicar_objeto(o);
}

int legasync_aplicar_objeto(const char *o) {
  const char *of, *arq, *af;
  char h[24] = "";
  long long t;
  unsigned long long hr;
  int p = perfis_ativo(), temConta = 0, ligado = ajustes_legasync_livetv(), escritos = 0;
  Estado e;
  Lista antes;
  if (!o || *o != '{') return 0;
  of = js_fim(o);
  if (!of) return 0;
  js_texto_raiz_em(o, of, "h", h, sizeof h);
  t = (long long)js_num(o, of, "t", 0);
  hr = strtoull(h, NULL, 16);
  if (!hr) return 0;
  e = lerEstado(p);
  { unsigned long long local = impressao(p, &temConta);
    if (local == hr) {                       // ja igual: so registra que esta em dia
      if (e.hash != hr || e.t < t) { e.hash = hr; if (t > e.t) e.t = t; gravarEstado(p, e); }
      return 0;
    }
    // Desligado, so uma TV SEM Live TV recebe (instalacao nova, outra TV da casa).
    if (!ligado && (local || temConta)) return 0;
    // Ligado: so a copia mais nova que a ultima mudanca local.
    if (ligado && local && t <= e.t) return 0; }
  arq = js_valor_raiz_em(o, of, "arquivos");
  if (!arq || *arq != '{' || !(af = js_fim(arq))) return 0;
  listar(p, &antes);
  { Lista vistos; int parcial = 0; memset(&vistos, 0, sizeof vistos);
    for (const char *k = arq + 1; k < af;) {
      const char *kf, *v, *vf;
      char g[80], local[80], *val;
      while (k < af && *k != '"') k++;
      if (k >= af) break;
      if (!(kf = fimTexto(k, af)) || (size_t)(kf - k - 1) >= sizeof g) { parcial = 1; break; }
      memcpy(g, k + 1, (size_t)(kf - k - 1)); g[kf - k - 1] = 0;
      v = kf + 1;
      while (v < af && (*v == ' ' || *v == ':')) v++;
      if (v >= af || *v != '"' || !(vf = fimTexto(v, af))) { parcial = 1; break; }
      val = malloc((size_t)(vf - v) + 1);
      if (!val) { parcial = 1; break; }
      if (!js_cadeia_exata(v, val, (size_t)(vf - v) + 1)) parcial = 1;
      // So nomes deste perfil (-p{P}); nunca o cache de lista (m3u-cache-*).
      else if (strstr(g, "-p{P}") && strncmp(g, "m3u-cache", 9)) {
        legasync_nome_local(g, p, local, sizeof local);
        // So os nomes que a Live TV usa: o blob e da conta, mas nao escreve qualquer arquivo.
        if (!strchr(local, '/') && !strchr(local, '\\') &&
            (!strncmp(local, "livetv-contas-", 14) || !strncmp(local, "m3u-", 4) || !strncmp(local, "xtream-", 7) ||
             !strncmp(local, "stalker-", 8) || !strncmp(local, "ltv-urls", 8) || !strncmp(local, "ltv-fontes", 10) ||
             !strncmp(local, "guia-categorias-", 16) || !strncmp(local, "guia-ltv-fav-", 13) ||
             !strncmp(local, "guia-addons-", 12) || !strncmp(local, "ltv-epgmapa", 11) ||
             !strncmp(local, "legacytube-", 11) || !strncmp(local, "fileirasui-", 11) ||
             !strncmp(local, "fontepref-p", 11) || !strncmp(local, "salvos-org-", 11) ||
             !strncmp(local, "arte-escolhida-", 15) || !strncmp(local, "lembretes-", 10) ||
             !strncmp(local, "guia-filtro-", 12) || !strncmp(local, "guia-lembretes-", 15))) {
          char *grava = val, *junto = NULL;
          // Fileiras: o limite desta TV fica (sincronizavel tirou o da outra).
          if (ehFileiras(local)) {
            char *meu = dados_ler(local), *lim = NULL;
            sincronizavel(local, val);
            for (char *q = meu; q && *q; ) {
              if (!strncmp(q, "limite ", 7)) { lim = q; break; }
              q = strchr(q, '\n'); if (q) q++;
            }
            if (lim) {
              size_t nl = strcspn(lim, "\n"), nv = strlen(val);
              if ((junto = malloc(nv + nl + 3))) {
                memcpy(junto, val, nv);
                if (nv && val[nv - 1] != '\n') junto[nv++] = '\n';
                memcpy(junto + nv, lim, nl);
                junto[nv + nl] = '\n'; junto[nv + nl + 1] = 0;
                grava = junto;
              }
            }
            free(meu);
          }
          if (dados_gravar(local, grava)) escritos++;
          free(junto);
          por(&vistos, local);
        }
      }
      free(val);
      k = vf + 1;
    }
    if (!escritos) return 0;
    if (parcial) printf("[legasync] copia incompleta: escrita sem apagar nada\n");
    // Conta tirada na outra TV: o arquivo dela sai daqui tambem. Extra so com
    // copia v2 (a v1 nem conhecia os extras) e se nao veio na lista "fora"
    // (grande demais para a copia, nao apagado la).
    { int v = (int)js_num(o, of, "v", 1);
      const char *fv = js_valor_raiz_em(o, of, "fora"), *ff = fv && *fv == '[' ? js_fim(fv) : NULL;
      for (int i = 0; i < antes.n; i++) {
        int ficou = 0;
        for (int j = 0; j < vistos.n && !ficou; j++) ficou = !strcmp(antes.nome[i], vistos.nome[j]);
        if (!ficou && i >= antes.nLive) {
          char g[80], busca[90];
          legasync_nome_generico(antes.nome[i], p, g, sizeof g);
          snprintf(busca, sizeof busca, "\"%s\"", g);
          if (v < 2) ficou = 1;
          else if (ff) {
            for (const char *q = fv; q && q < ff && !ficou; q++)
              if (!strncmp(q, busca, strlen(busca))) ficou = 1;
          }
        }
        if (!ficou && !parcial) dados_apagar(antes.nome[i]);
      } } }
  // Os modulos releem do disco.
  iptv_contas_recarregar();
  m3u_fontes_invalidar(); xtream_fontes_invalidar(); stalker_fontes_invalidar();
  ltv_urls_carregar(p);
  ltv_pref_carregar(p);
  guia_recarregar(1);
  guia_reler_escolhas();
  legacytube_bib_recarregar();
  fil_recarregar();
  fontepref_recarregar();
  sorg_recarregar();
  arteesc_recarregar();
  agenda_recarregar();
  lembrete_carregar(p);
  e.hash = impressao(p, NULL);
  e.t = t;
  gravarEstado(p, e);
  if (!ligado) ajustes_legasync_livetv_ligar();
  printf("[legasync] copia aplicada: %d arquivo(s), enviada por outra TV\n", escritos);
  fflush(stdout);
  ilha_avisar("legasync", ILHA_OK, "aj_rotate-cw", i18n("LegaSync: atualizado por outra TV"), 4000u, 0);
  return 1;
}
