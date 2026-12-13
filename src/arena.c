// Ver arena.h. Todos os pedidos a ESPN vao ESTRITAMENTE para
// https://site.web.api.espn.com (site.api.espn.com devolve 403 na rede do
// usuario; sem truques de cabecalho).
#include "arena.h"
#include "ajustes.h"
#include "dados.h"
#include "guia.h"
#include "idioma.h"
#include "ilha.h"
#include "perfis.h"
#include "rede.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define AR_ESPN_BASE   "https://site.web.api.espn.com"
#define AR_POLL_MS     50000u   // ~50 s ao vivo (leve na caixa de 1 GB)
#define AR_CACHE_VIVO  45       // s
#define AR_CACHE_CLAS  900      // 15 min
#define AR_CACHE_TIMES 86400    // 24 h
#define AR_CACHE_RES   60       // 1 min
#define AR_FILA_MAX    16

enum { JOB_SCOREBOARD = 1, JOB_CLASSIF = 2, JOB_TIMES = 3, JOB_RESUMO = 4 };
typedef struct {
  int  tipo;
  int  ligaIdx;
  int  diaOffset;
  char eventoId[32];
} ArJob;

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  cond  = PTHREAD_COND_INITIALIZER;
static pthread_t       fio;
static int             fioVivo, encerrando, aberta;

static ArJob fila[AR_FILA_MAX];
static int   nFila, trabalhando;

static ArJogo    jogos[AR_MAX_JOGOS];
static int       nJogos, diaAtual;
static Uint32    ultimoPollMs;

static ArClassif classif[AR_MAX_CLASSIF];
static int       nClassif, classifLiga = -1, classifCarreg;

static ArTime    timesLiga[AR_MAX_TIMES_LIGA];
static int       nTimesLiga, timesLigaIdx = -1, timesCarreg;

static ArResumo  resumo;
static char      resumoAlvo[32];
static int       resumoTem, resumoCarreg;

// Preferencias do perfil ativo (fio da tela).
static int           perfilCarreg = -1;
static ArSeguido     seguidos[AR_MAX_SEGUIDOS];
static int           nSeguidos;
static unsigned char ligasFav[32];
static ArLembrete    lembretes[AR_MAX_LEMBRETES];
static int           nLembretes;
static Uint32        ultimoCheckLembMs;
static ArCanal       autoCanalPend;
static int           temAutoCanalPend;

static void carregarPrefs(int p) {
  char arq[64], *txt;
  int i, n = ar_ligas_n();
  perfilCarreg = p;
  nSeguidos = 0; nLembretes = 0;
  memset(ligasFav, 0, sizeof ligasFav);
  for (i = 0; i < n && i < (int)sizeof ligasFav; i++)
    ligasFav[i] = ar_liga_info(i)->padraoFav ? 1 : 0;

  snprintf(arq, sizeof arq, "arena-times-p%d.txt", p);
  if ((txt = dados_ler(arq)) != NULL) {
    nSeguidos = ar_seguidos_ler(txt, seguidos, AR_MAX_SEGUIDOS);
    free(txt);
  }
  snprintf(arq, sizeof arq, "arena-ligas-p%d.txt", p);
  if ((txt = dados_ler(arq)) != NULL) {
    unsigned char tmp[32];
    if (ar_ligas_fav_ler(txt, tmp, n) > 0) memcpy(ligasFav, tmp, sizeof ligasFav);
    free(txt);
  }
  snprintf(arq, sizeof arq, "arena-lembretes-p%d.txt", p);
  if ((txt = dados_ler(arq)) != NULL) {
    nLembretes = ar_lembretes_ler(txt, lembretes, AR_MAX_LEMBRETES);
    free(txt);
  }
}

static void garantirPrefs(void) {
  int p = perfis_ativo();
  if (p < 0) p = 0;
  if (perfilCarreg != p) carregarPrefs(p);
}

static void salvarSeguidos(void) {
  char arq[64], *txt;
  garantirPrefs();
  snprintf(arq, sizeof arq, "arena-times-p%d.txt", perfilCarreg);
  txt = ar_seguidos_texto(seguidos, nSeguidos);
  if (txt) { dados_gravar(arq, txt); free(txt); }
}

static void salvarLigasFav(void) {
  char arq[64], *txt;
  garantirPrefs();
  snprintf(arq, sizeof arq, "arena-ligas-p%d.txt", perfilCarreg);
  txt = ar_ligas_fav_texto(ligasFav, ar_ligas_n());
  if (txt) { dados_gravar(arq, txt); free(txt); }
}

static void salvarLembretes(void) {
  char arq[64], *txt;
  garantirPrefs();
  snprintf(arq, sizeof arq, "arena-lembretes-p%d.txt", perfilCarreg);
  txt = ar_lembretes_texto(lembretes, nLembretes);
  if (txt) { dados_gravar(arq, txt); free(txt); }
}

// Cache em disco simples: primeira linha = timestamp Unix, resto = JSON.
static char *lerCache(const char *arq, int ttlSeg) {
  char *raw = dados_ler(arq), *nl, *copia;
  long long t;
  if (!raw) return NULL;
  nl = strchr(raw, '\n');
  if (!nl) { free(raw); return NULL; }
  t = strtoll(raw, NULL, 10);
  if (t <= 0 || (long long)time(NULL) - t > (long long)ttlSeg) { free(raw); return NULL; }
  copia = strdup(nl + 1);
  free(raw);
  return copia;
}

static void gravarCache(const char *arq, const char *json) {
  size_t nj = json ? strlen(json) : 0;
  char *buf;
  if (!nj || nj > 512 * 1024) return;
  buf = malloc(nj + 32);
  if (!buf) return;
  snprintf(buf, nj + 32, "%lld\n%s", (long long)time(NULL), json);
  dados_gravar_leve(arq, buf);
  free(buf);
}

static char *baixarOuCache(const char *url, const char *cacheArq, int ttlSeg) {
  char *txt = lerCache(cacheArq, ttlSeg);
  if (txt) return txt;
  txt = rede_baixar(url, 12);
  if (txt && txt[0]) gravarCache(cacheArq, txt);
  return txt;
}

static void dataYyyymmdd(int diaOffset, char dst[12]) {
  time_t t = time(NULL) + (time_t)diaOffset * 86400;
  struct tm tmBuf;
#ifdef _WIN32
  localtime_s(&tmBuf, &t);
#else
  localtime_r(&t, &tmBuf);
#endif
  snprintf(dst, 12, "%04d%02d%02d", tmBuf.tm_year + 1900, tmBuf.tm_mon + 1, tmBuf.tm_mday);
}

static int cmpJogos(const void *a, const void *b) {
  const ArJogo *x = (const ArJogo *)a, *y = (const ArJogo *)b;
  int px = x->estado == AR_ST_VIVO ? 0 : (x->estado == AR_ST_AGENDADO ? 1 : 2);
  int py = y->estado == AR_ST_VIVO ? 0 : (y->estado == AR_ST_AGENDADO ? 1 : 2);
  if (px != py) return px - py;
  if (x->inicio != y->inicio) return x->inicio < y->inicio ? -1 : 1;
  return strcmp(x->id, y->id);
}

static void executarJob(const ArJob *j) {
  const ArLigaInfo *li = ar_liga_info(j->ligaIdx);
  char url[256], arq[96], *json;
  if (!li) return;

  if (j->tipo == JOB_SCOREBOARD) {
    char dia[12] = "";
    ArJogo novos[64];
    int nn;
    if (j->diaOffset > 0) {
      dataYyyymmdd(j->diaOffset, dia);
      snprintf(url, sizeof url, "%s/apis/site/v2/sports/%s/%s/scoreboard?dates=%s&limit=40",
               AR_ESPN_BASE, li->esporte, li->liga, dia);
      snprintf(arq, sizeof arq, "arena-cache-sb-%s-%s-%s.json", li->esporte, li->liga, dia);
    } else {
      snprintf(url, sizeof url, "%s/apis/site/v2/sports/%s/%s/scoreboard?limit=40",
               AR_ESPN_BASE, li->esporte, li->liga);
      snprintf(arq, sizeof arq, "arena-cache-sb-%s-%s.json", li->esporte, li->liga);
    }
    json = baixarOuCache(url, arq, j->diaOffset > 0 ? 300 : AR_CACHE_VIVO);
    if (!json) return;
    nn = ar_parse_scoreboard(json, j->ligaIdx, novos, 64);
    free(json);

    pthread_mutex_lock(&trava);
    if (j->diaOffset == diaAtual) {
      ArJogo ant[AR_MAX_JOGOS];
      int nAnt = nJogos, i, k = 0;
      memcpy(ant, jogos, (size_t)nAnt * sizeof *ant);
      // Mantem jogos de outras ligas; substitui os desta liga.
      for (i = 0; i < nAnt && k < AR_MAX_JOGOS; i++)
        if (ant[i].ligaIdx != j->ligaIdx) jogos[k++] = ant[i];
      ar_detectar_gol(ant, nAnt, novos, nn, SDL_GetTicks());
      for (i = 0; i < nn && k < AR_MAX_JOGOS; i++) jogos[k++] = novos[i];
      nJogos = k;
      if (nJogos > 1) qsort(jogos, (size_t)nJogos, sizeof *jogos, cmpJogos);
    }
    pthread_mutex_unlock(&trava);
  } else if (j->tipo == JOB_CLASSIF) {
    ArClassif tmp[AR_MAX_CLASSIF];
    int nc;
    snprintf(url, sizeof url, "%s/apis/v2/sports/%s/%s/standings",
             AR_ESPN_BASE, li->esporte, li->liga);
    snprintf(arq, sizeof arq, "arena-cache-st-%s-%s.json", li->esporte, li->liga);
    json = baixarOuCache(url, arq, AR_CACHE_CLAS);
    nc = json ? ar_parse_standings(json, tmp, AR_MAX_CLASSIF) : 0;
    free(json);
    pthread_mutex_lock(&trava);
    if (classifLiga == j->ligaIdx) {
      memcpy(classif, tmp, (size_t)nc * sizeof *tmp);
      nClassif = nc;
      classifCarreg = 0;
    }
    pthread_mutex_unlock(&trava);
  } else if (j->tipo == JOB_TIMES) {
    ArTime tmp[AR_MAX_TIMES_LIGA];
    int nt;
    snprintf(url, sizeof url, "%s/apis/site/v2/sports/%s/%s/teams?limit=64",
             AR_ESPN_BASE, li->esporte, li->liga);
    snprintf(arq, sizeof arq, "arena-cache-tm-%s-%s.json", li->esporte, li->liga);
    json = baixarOuCache(url, arq, AR_CACHE_TIMES);
    nt = json ? ar_parse_teams(json, j->ligaIdx, tmp, AR_MAX_TIMES_LIGA) : 0;
    free(json);
    pthread_mutex_lock(&trava);
    if (timesLigaIdx == j->ligaIdx) {
      memcpy(timesLiga, tmp, (size_t)nt * sizeof *tmp);
      nTimesLiga = nt;
      timesCarreg = 0;
    }
    pthread_mutex_unlock(&trava);
  } else if (j->tipo == JOB_RESUMO) {
    ArResumo tmp;
    int ok = 0;
    snprintf(url, sizeof url, "%s/apis/site/v2/sports/%s/%s/summary?event=%s",
             AR_ESPN_BASE, li->esporte, li->liga, j->eventoId);
    snprintf(arq, sizeof arq, "arena-cache-sm-%s.json", j->eventoId);
    json = baixarOuCache(url, arq, AR_CACHE_RES);
    if (json) { ok = ar_parse_summary(json, j->eventoId, &tmp); free(json); }
    pthread_mutex_lock(&trava);
    if (!strcmp(resumoAlvo, j->eventoId)) {
      if (ok) { resumo = tmp; resumoTem = 1; }
      resumoCarreg = 0;
    }
    pthread_mutex_unlock(&trava);
  }
}

static void *trabalhador(void *arg) {
  (void)arg;
  for (;;) {
    ArJob j;
    pthread_mutex_lock(&trava);
    while (!nFila && !encerrando) pthread_cond_wait(&cond, &trava);
    if (encerrando) { pthread_mutex_unlock(&trava); break; }
    j = fila[0];
    memmove(fila, fila + 1, (size_t)(--nFila) * sizeof *fila);
    trabalhando = 1;
    pthread_mutex_unlock(&trava);

    executarJob(&j);

    pthread_mutex_lock(&trava);
    trabalhando = 0;
    pthread_mutex_unlock(&trava);
  }
  rede_fio_fechar();
  return NULL;
}

static void garantirFio(void) {
  if (fioVivo) return;
  encerrando = 0;
  if (pthread_create(&fio, NULL, trabalhador, NULL) == 0) fioVivo = 1;
}

static void enfileirar(const ArJob *j) {
  int i;
  garantirFio();
  pthread_mutex_lock(&trava);
  for (i = 0; i < nFila; i++) {
    if (fila[i].tipo == j->tipo && fila[i].ligaIdx == j->ligaIdx &&
        fila[i].diaOffset == j->diaOffset && !strcmp(fila[i].eventoId, j->eventoId)) {
      pthread_mutex_unlock(&trava);
      return;
    }
  }
  if (nFila < AR_FILA_MAX) {
    fila[nFila++] = *j;
    pthread_cond_signal(&cond);
  }
  pthread_mutex_unlock(&trava);
}

static void pedirFavoritas(int diaOffset) {
  int i, n = ar_ligas_n(), pedidas = 0;
  garantirPrefs();
  for (i = 0; i < n && pedidas < 8; i++) {
    if (!ligasFav[i]) continue;
    ArJob j = { JOB_SCOREBOARD, i, diaOffset, "" };
    enfileirar(&j);
    pedidas++;
  }
  ultimoPollMs = SDL_GetTicks();
}

void arena_abrir(void) {
  garantirPrefs();
  aberta = 1;
  diaAtual = 0;
  pedirFavoritas(0);
}

void arena_fechar(void) { aberta = 0; }

void arena_pedir_dia(int diaOffset) {
  if (diaOffset < 0) diaOffset = 0;
  if (diaOffset > 3) diaOffset = 3;
  pthread_mutex_lock(&trava);
  if (diaAtual != diaOffset) { diaAtual = diaOffset; nJogos = 0; }
  pthread_mutex_unlock(&trava);
  pedirFavoritas(diaOffset);
}

void arena_pedir_liga(int ligaIdx) {
  ArJob j = { JOB_SCOREBOARD, ligaIdx, diaAtual, "" };
  if (ligaIdx < 0 || ligaIdx >= ar_ligas_n()) return;
  enfileirar(&j);
}

int arena_jogos(ArJogo *out, int max) {
  int n;
  if (!out || max <= 0) return 0;
  pthread_mutex_lock(&trava);
  n = nJogos < max ? nJogos : max;
  if (n > 0) memcpy(out, jogos, (size_t)n * sizeof *out);
  pthread_mutex_unlock(&trava);
  return n;
}

int arena_carregando(void) {
  int r;
  pthread_mutex_lock(&trava);
  r = trabalhando || nFila > 0;
  pthread_mutex_unlock(&trava);
  return r;
}

int arena_contar_ao_vivo(void) {
  int i, n = 0;
  pthread_mutex_lock(&trava);
  for (i = 0; i < nJogos; i++) if (jogos[i].estado == AR_ST_VIVO) n++;
  pthread_mutex_unlock(&trava);
  return n;
}

void arena_pedir_classif(int ligaIdx) {
  ArJob j = { JOB_CLASSIF, ligaIdx, 0, "" };
  if (ligaIdx < 0 || ligaIdx >= ar_ligas_n()) return;
  pthread_mutex_lock(&trava);
  if (classifLiga == ligaIdx && (nClassif > 0 || classifCarreg)) {
    pthread_mutex_unlock(&trava);
    return;
  }
  classifLiga = ligaIdx; nClassif = 0; classifCarreg = 1;
  pthread_mutex_unlock(&trava);
  enfileirar(&j);
}

int arena_classif(int ligaIdx, ArClassif *out, int max, int *carregando) {
  int n = 0;
  pthread_mutex_lock(&trava);
  if (carregando) *carregando = (classifLiga == ligaIdx) ? classifCarreg : 0;
  if (classifLiga == ligaIdx && out && max > 0) {
    n = nClassif < max ? nClassif : max;
    if (n > 0) memcpy(out, classif, (size_t)n * sizeof *out);
  }
  pthread_mutex_unlock(&trava);
  return n;
}

void arena_pedir_times(int ligaIdx) {
  ArJob j = { JOB_TIMES, ligaIdx, 0, "" };
  if (ligaIdx < 0 || ligaIdx >= ar_ligas_n()) return;
  pthread_mutex_lock(&trava);
  if (timesLigaIdx == ligaIdx && (nTimesLiga > 0 || timesCarreg)) {
    pthread_mutex_unlock(&trava);
    return;
  }
  timesLigaIdx = ligaIdx; nTimesLiga = 0; timesCarreg = 1;
  pthread_mutex_unlock(&trava);
  enfileirar(&j);
}

int arena_times(int ligaIdx, ArTime *out, int max, int *carregando) {
  int n = 0;
  pthread_mutex_lock(&trava);
  if (carregando) *carregando = (timesLigaIdx == ligaIdx) ? timesCarreg : 0;
  if (timesLigaIdx == ligaIdx && out && max > 0) {
    n = nTimesLiga < max ? nTimesLiga : max;
    if (n > 0) memcpy(out, timesLiga, (size_t)n * sizeof *out);
  }
  pthread_mutex_unlock(&trava);
  return n;
}

void arena_pedir_resumo(int ligaIdx, const char *eventoId) {
  ArJob j;
  if (ligaIdx < 0 || ligaIdx >= ar_ligas_n() || !eventoId || !eventoId[0]) return;
  memset(&j, 0, sizeof j);
  j.tipo = JOB_RESUMO; j.ligaIdx = ligaIdx;
  snprintf(j.eventoId, sizeof j.eventoId, "%s", eventoId);
  pthread_mutex_lock(&trava);
  if (!strcmp(resumoAlvo, eventoId) && (resumoTem || resumoCarreg)) {
    pthread_mutex_unlock(&trava);
    return;
  }
  snprintf(resumoAlvo, sizeof resumoAlvo, "%s", eventoId);
  resumoTem = 0; resumoCarreg = 1;
  pthread_mutex_unlock(&trava);
  enfileirar(&j);
}

int arena_resumo(const char *eventoId, ArResumo *out, int *carregando) {
  int ok = 0;
  pthread_mutex_lock(&trava);
  if (carregando) *carregando = (eventoId && !strcmp(resumoAlvo, eventoId)) ? resumoCarreg : 0;
  if (eventoId && !strcmp(resumoAlvo, eventoId) && resumoTem && out) {
    *out = resumo;
    ok = 1;
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int arena_casar_canal(const ArJogo *j, ArCanal *out) {
  int carreg = 0, n, i, idx, porEpg = 0;
  const char **nomes, **epgs;
  char (*epgBuf)[120];
  time_t agora;
  if (out) memset(out, 0, sizeof *out);
  if (!j) return 0;
  n = guia_lista_canais(&carreg);
  if (n <= 0) return 0;
  if (n > 600) n = 600;   // teto leve para a caixa de 1 GB
  nomes = calloc((size_t)n, sizeof *nomes);
  epgs  = calloc((size_t)n, sizeof *epgs);
  epgBuf = calloc((size_t)n, sizeof *epgBuf);
  if (!nomes || !epgs || !epgBuf) { free(nomes); free(epgs); free(epgBuf); return 0; }
  agora = time(NULL);
  for (i = 0; i < n; i++) {
    const char *id = NULL, *nm = NULL;
    EpgProg p;
    if (guia_canal_campos(i, &id, &nm, NULL, NULL, NULL) && nm) {
      nomes[i] = nm;
      if (id && id[0] && guia_programa_agora(id, agora, &p) && p.titulo[0]) {
        snprintf(epgBuf[i], sizeof epgBuf[i], "%s", p.titulo);
        epgs[i] = epgBuf[i];
      }
    }
  }
  idx = ar_casar_iptv(j, nomes, epgs, n, &porEpg);
  free(nomes); free(epgs); free(epgBuf);
  if (idx < 0) return 0;
  if (out) {
    const char *id = NULL, *nm = NULL, *base = NULL;
    if (guia_canal_campos(idx, &id, &nm, NULL, NULL, &base)) {
      out->valido = 1;
      out->porEpg = porEpg;
      snprintf(out->id, sizeof out->id, "%s", id ? id : "");
      snprintf(out->nome, sizeof out->nome, "%s", nm ? nm : "");
      snprintf(out->base, sizeof out->base, "%s", base ? base : "");
    }
  }
  return out ? out->valido : 1;
}

int arena_vincular_addon(const ArJogo *j, const JgJogo *addons, int nAddons) {
  char a1[96], b1[96], a2[96], b2[96];
  int i;
  if (!j || !addons || nAddons <= 0) return -1;
  jogos_normalizar(j->casa, a1, sizeof a1);
  jogos_normalizar(j->fora, b1, sizeof b1);
  if (!a1[0] || !b1[0]) return -1;
  for (i = 0; i < nAddons; i++) {
    if (jogos_lados(addons[i].titulo, a2, b2, sizeof a2) && jogos_mesmo(a1, b1, a2, b2))
      return i;
  }
  return -1;
}

// --- preferencias por perfil ---------------------------------------------------
int arena_seguidos(ArSeguido *out, int max) {
  int n;
  garantirPrefs();
  if (!out || max <= 0) return nSeguidos;
  n = nSeguidos < max ? nSeguidos : max;
  if (n > 0) memcpy(out, seguidos, (size_t)n * sizeof *out);
  return n;
}

int arena_segue_time(const char *chaveOuNome) {
  char norm[96], tmp[96];
  int i;
  garantirPrefs();
  if (!chaveOuNome || !chaveOuNome[0]) return 0;
  jogos_normalizar(chaveOuNome, norm, sizeof norm);
  for (i = 0; i < nSeguidos; i++) {
    if (!strcmp(seguidos[i].chave, chaveOuNome)) return 1;
    jogos_normalizar(seguidos[i].nome, tmp, sizeof tmp);
    if (norm[0] && tmp[0] && !strcmp(norm, tmp)) return 1;
  }
  return 0;
}

int arena_seguir_alternar(const char *chave, const char *nome, const char *sigla, int ligaIdx) {
  int i;
  garantirPrefs();
  if (!chave || !chave[0] || !nome || !nome[0]) return 0;
  for (i = 0; i < nSeguidos; i++) {
    if (!strcmp(seguidos[i].chave, chave)) {
      memmove(&seguidos[i], &seguidos[i + 1], (size_t)(--nSeguidos - i) * sizeof *seguidos);
      salvarSeguidos();
      return 0;
    }
  }
  if (nSeguidos >= AR_MAX_SEGUIDOS) return 0;
  memset(&seguidos[nSeguidos], 0, sizeof seguidos[nSeguidos]);
  snprintf(seguidos[nSeguidos].chave, sizeof seguidos[nSeguidos].chave, "%s", chave);
  snprintf(seguidos[nSeguidos].nome, sizeof seguidos[nSeguidos].nome, "%s", nome);
  if (sigla && sigla[0]) snprintf(seguidos[nSeguidos].sigla, sizeof seguidos[nSeguidos].sigla, "%s", sigla);
  else jogos_iniciais(nome, seguidos[nSeguidos].sigla, sizeof seguidos[nSeguidos].sigla);
  seguidos[nSeguidos].ligaIdx = ligaIdx;
  nSeguidos++;
  salvarSeguidos();
  return 1;
}

int arena_jogo_de_seguido(const ArJogo *j) {
  if (!j) return 0;
  return arena_segue_time(j->casa) || arena_segue_time(j->fora);
}

int arena_liga_favorita(int ligaIdx) {
  garantirPrefs();
  if (ligaIdx < 0 || ligaIdx >= ar_ligas_n() || ligaIdx >= (int)sizeof ligasFav) return 0;
  return ligasFav[ligaIdx] != 0;
}

int arena_liga_favorita_alternar(int ligaIdx) {
  garantirPrefs();
  if (ligaIdx < 0 || ligaIdx >= ar_ligas_n() || ligaIdx >= (int)sizeof ligasFav) return 0;
  ligasFav[ligaIdx] = ligasFav[ligaIdx] ? 0 : 1;
  salvarLigasFav();
  return ligasFav[ligaIdx];
}

int arena_n_ligas_favoritas(void) {
  int i, n = 0;
  garantirPrefs();
  for (i = 0; i < ar_ligas_n() && i < (int)sizeof ligasFav; i++) if (ligasFav[i]) n++;
  return n;
}

int arena_lembretes(ArLembrete *out, int max) {
  int n;
  garantirPrefs();
  if (!out || max <= 0) return nLembretes;
  n = nLembretes < max ? nLembretes : max;
  if (n > 0) memcpy(out, lembretes, (size_t)n * sizeof *out);
  return n;
}

int arena_lembrete_ativo(const char *chave, int *autoSintonia) {
  int i;
  garantirPrefs();
  if (autoSintonia) *autoSintonia = 0;
  if (!chave || !chave[0]) return 0;
  for (i = 0; i < nLembretes; i++) {
    if (!strcmp(lembretes[i].chave, chave)) {
      if (autoSintonia) *autoSintonia = lembretes[i].autoSintonia;
      return 1;
    }
  }
  return 0;
}

int arena_lembrete_alternar(const ArJogo *j) {
  int i;
  garantirPrefs();
  if (!j || !j->id[0]) return 0;
  for (i = 0; i < nLembretes; i++) {
    if (!strcmp(lembretes[i].chave, j->id)) {
      memmove(&lembretes[i], &lembretes[i + 1], (size_t)(--nLembretes - i) * sizeof *lembretes);
      salvarLembretes();
      return 0;
    }
  }
  if (nLembretes >= AR_MAX_LEMBRETES) return 0;
  memset(&lembretes[nLembretes], 0, sizeof lembretes[nLembretes]);
  snprintf(lembretes[nLembretes].chave, sizeof lembretes[nLembretes].chave, "%s", j->id);
  snprintf(lembretes[nLembretes].titulo, sizeof lembretes[nLembretes].titulo, "%s vs %s", j->casa, j->fora);
  snprintf(lembretes[nLembretes].liga, sizeof lembretes[nLembretes].liga, "%s", j->liga);
  snprintf(lembretes[nLembretes].casa, sizeof lembretes[nLembretes].casa, "%s", j->casa);
  snprintf(lembretes[nLembretes].fora, sizeof lembretes[nLembretes].fora, "%s", j->fora);
  lembretes[nLembretes].inicio = j->inicio;
  lembretes[nLembretes].autoSintonia = ajustes_arena_lembrete_sintonia();
  nLembretes++;
  salvarLembretes();
  return 1;
}

int arena_lembrete_remover(const char *chave) {
  int i;
  garantirPrefs();
  if (!chave || !chave[0]) return 0;
  for (i = 0; i < nLembretes; i++) {
    if (!strcmp(lembretes[i].chave, chave)) {
      memmove(&lembretes[i], &lembretes[i + 1], (size_t)(--nLembretes - i) * sizeof *lembretes);
      salvarLembretes();
      return 1;
    }
  }
  return 0;
}

int arena_pediu_auto_canal(ArCanal *out) {
  if (!temAutoCanalPend) return 0;
  temAutoCanalPend = 0;
  if (out) *out = autoCanalPend;
  return 1;
}

void arena_passo(void) {
  Uint32 agora = SDL_GetTicks();
  garantirPrefs();
  if (aberta && diaAtual == 0 && ultimoPollMs && agora - ultimoPollMs >= AR_POLL_MS) {
    pedirFavoritas(0);
  }
  if (nLembretes > 0 && (!ultimoCheckLembMs || agora - ultimoCheckLembMs >= 15000u)) {
    time_t t = time(NULL);
    int i;
    ultimoCheckLembMs = agora;
    for (i = 0; i < nLembretes; i++) {
      if (lembretes[i].disparado || !lembretes[i].inicio) continue;
      if (t >= lembretes[i].inicio - 60 && t <= lembretes[i].inicio + 900) {
        char msg[200];
        lembretes[i].disparado = 1;
        snprintf(msg, sizeof msg, i18n("Começando agora: %s"), lembretes[i].titulo);
        ilha_avisar("arena", ILHA_INFO, "aj_trophy", msg, 6000u, 0);
        if (lembretes[i].autoSintonia) {
          ArJogo fake;
          ArCanal c;
          memset(&fake, 0, sizeof fake);
          snprintf(fake.casa, sizeof fake.casa, "%s", lembretes[i].casa);
          snprintf(fake.fora, sizeof fake.fora, "%s", lembretes[i].fora);
          snprintf(fake.liga, sizeof fake.liga, "%s", lembretes[i].liga);
          if (arena_casar_canal(&fake, &c)) {
            autoCanalPend = c;
            temAutoCanalPend = 1;
          }
        }
      }
    }
  }
}

void arena_encerrar(void) {
  if (!fioVivo) return;
  pthread_mutex_lock(&trava);
  encerrando = 1;
  pthread_cond_signal(&cond);
  pthread_mutex_unlock(&trava);
  pthread_join(fio, NULL);
  fioVivo = 0;
}
