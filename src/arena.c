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
#include "perfiltv.h"
#include "rede.h"
#include <SDL2/SDL.h>
#ifdef NV_ANDROID
#include <jni.h>
#endif
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define AR_ESPN_BASE      "https://site.web.api.espn.com"
#define AR_TSDB_BASE      "https://www.thesportsdb.com/api/v1/json/123"
#define AR_APISPORTS_BSK  "https://v1.basketball.api-sports.io"
#define AR_APISPORTS_VOL  "https://v1.volleyball.api-sports.io"
#define AR_POLL_MS        50000u   // ~50 s ao vivo (leve na caixa de 1 GB)
#define AR_POLL_BG_MS     90000u   // ~90 s em segundo plano quando Alertas de placar esta ligado
#define AR_POLL_BG_LENTO_MS 600000u   // 10 min: nenhum jogo que importa ao vivo nem perto de comecar
#define AR_ALERTA_JANELA_S  1800      // "perto de comecar" = ate 30 min
#define AR_CACHE_VIVO     45       // s
#define AR_CACHE_TSDB     21600    // 6 h (TheSportsDB: agenda e resultados, poucos pedidos)
#define AR_CACHE_AS_LIGA  604800   // 7 dias (/leagues?country=Philippines)
#define AR_CACHE_AS_JOGOS 180      // 3 min (API-Sports: 100 chamadas/dia)
#define AR_CACHE_CLAS     900      // 15 min
#define AR_CACHE_TIMES    86400    // 24 h
#define AR_CACHE_RES      60       // 1 min
#define AR_CACHE_PART     12       // s: a central pede a cada 15 s ao vivo
#define AR_PART_VIVO_MS   15000u
#define AR_PART_PARADO_MS 120000u
#define AR_CACHE_NOT      300      // s: o /news da liga (Destaques agora)
#define AR_NOT_MS         300000u  // a Minha Arena pede de novo a cada 5 min
#define AR_CACHE_CLIPE    3600
#define AR_CLIPE_BASE     "https://content.core.api.espn.com/v1/video/clips/"
#define AR_DEST_MAX       16
#define AR_CACHE_TJ       300      // 5 min (agenda do time)
#define AR_FILA_MAX       48
#define AR_TJ_LER_MAX     220      // jogos lidos do /schedule antes da janela (temporada da MLB ~ 180)
#define AR_ALERTAS_MAX    16

enum { JOB_SCOREBOARD = 1, JOB_CLASSIF = 2, JOB_TIMES = 3, JOB_RESUMO = 4,
       JOB_TIME_JOGOS = 5, JOB_LIGA_DIA = 6, JOB_MULTI = 7, JOB_EPG_PH = 8, JOB_PARTIDA = 9,
       JOB_NOTICIAS = 10, JOB_CLIPE = 11, JOB_PROX_SEG = 12 };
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
static Uint32    proximaChecagemBg;   // alertas em segundo plano: proxima conferida (0 = ja)

static ArClassif classif[AR_MAX_CLASSIF];
static int       nClassif, classifLiga = -1, classifCarreg;

static ArTime    timesLiga[AR_MAX_TIMES_LIGA];
static int       nTimesLiga, timesLigaIdx = -1, timesCarreg;

static ArResumo  resumo;
static char      resumoAlvo[32];
static int       resumoTem, resumoCarreg;

// Central da partida (~90 KB no heap, alocada na primeira leitura).
static ArPartida *partida;
static char      partidaAlvo[32];
static int       partidaTem, partidaCarreg;
static unsigned  partidaVer;
static Uint32    partidaEm;

// Destaques agora (Minha Arena): clipes do /news das ligas de hoje, os mais
// novos primeiro; e o link do clipe escolhido (resolvido quando pedido).
static ArClipe   dest[AR_DEST_MAX];
static int       nDest;
static unsigned  destVer = 1u;
static Uint32    destPedidoEm[AR_MAX_LIGAS];
static char      clipeAlvo[24], clipeUrl[300];
static int       clipeEstado;   // 0 nada, 1 buscando, 2 pronto, -1 falhou

// PROXIMOS DOS SEUS TIMES (dono, TCL: a secao mostrava NFL e futebol de
// quem segue so times da NBA): o proximo jogo de cada time seguido, da agenda
// dele (/schedule), um por time, guardado pela chave "<ligaIdx>:<id>".
#define AR_PS_MAX 8
static ArJogo    psJogo[AR_PS_MAX];
static char      psChave[AR_PS_MAX][48];
static int       nPs;
static Uint32    psPedidoEm;
static int       psPedidoN = -1;

static ArJogo    timeJogos[AR_MAX_TIME_JOGOS];
static int       nTimeJogos, timeJogosCarreg;
static char      timeJogosAlvo[48];       // "<ligaIdx>:<id>" (ids repetem entre ligas)

// Pagina da liga (jogos de uma liga num dia: Ontem=-1, Hoje=0, Amanha=1).
static ArJogo    ligaJogos[64];
static int       nLigaJogos, ligaJogosIdx = -1, ligaJogosDia, ligaJogosCarreg;
static Uint32    ligaJogosEm;

// Detalhe multi-competicao (Race weekend / Fight card).
static ArMultiEvento multiEv;
static char      multiAlvo[32];
static int       multiTem, multiCarreg;
static Uint32    multiEm;

// Versao dos dados em memoria (evita copias por quadro na UI) e pausa por host (429/5xx).
static unsigned  dadosVersao = 1u;
static time_t    hostPausaAte[4];   // 0=ESPN, 1=TSDB, 2=AS-bsk, 3=AS-vol

// API-Sports (por aparelho, nunca sincronizado, nunca logado).
static char      apiSportsChave[96];
static int       apiSportsCarregado;
static int       apiSportsRest = -1, apiSportsLim = 100;
static int       asChamadasHoje[AR_MAX_LIGAS];
static int       asDiaUtc = -1;
static ArPhFonte phFontes[AR_MAX_PH_LIGAS];
static int       nPhFontes, phFontesCarregado;

// Jogos PH extraidos do EPG da IPTV (mantidos entre atualizacoes do worker).
typedef struct {
  char   canal[80];
  char   titulo[120];
  time_t inicio;
  time_t fim;
} ArEpgSnap;
#define AR_EPG_SNAP_MAX 2256
static ArJogo     phEpgJogos[48];
static int        nPhEpgJogos;
static Uint32     ultimoEpgPhMs;
static ArEpgSnap *epgSnapBuf;
static int        epgSnapCap, epgSnapN, epgSnapCur, epgSnapTotal, epgSnapAtivo;
static ArEpgSnap *epgJobBuf;
static int        epgJobN;
static void       avancarSnapEpgPh(void);

// Alertas de placar/gol CANDIDATOS: o fio trabalhador so enfileira (sob a
// trava); o fio da tela filtra pelos times seguidos (alertaPermitido le as
// preferencias, que so o fio da tela mexe) e avisa na ilha.
typedef struct {
  ArJogo jogo;
  char   texto[220];
} ArAlertaPend;
static ArAlertaPend alertasPend[AR_ALERTAS_MAX];
static int       nAlertasPend;
static int       alertaPermitido(const ArJogo *g);

// Preferencias do perfil ativo (fio da tela).
static int           perfilCarreg = -1;
static ArSeguido     seguidos[AR_MAX_SEGUIDOS];
static int           nSeguidos;
static unsigned char ligasFav[AR_MAX_LIGAS];
static ArLembrete    lembretes[AR_MAX_LEMBRETES];
static int           nLembretes;
static Uint32        ultimoCheckLembMs;
static ArCanal       autoCanalPend;
static int           temAutoCanalPend;
static Uint32        autoCanalEm;
#define AR_AUTO_VALIDADE_MS 90000u   // pedido de auto-sintonia vale 90 s; depois e velho

static void salvarLembretes(void);

static void garantirApiSportsChave(void) {
  char *txt;
  if (apiSportsCarregado) return;
  apiSportsCarregado = 1;
  apiSportsChave[0] = 0;
  txt = dados_ler("arena-apisports-key.txt");
  if (txt) {
    char *nl = strpbrk(txt, "\r\n");
    if (nl) *nl = 0;
    snprintf(apiSportsChave, sizeof apiSportsChave, "%s", txt);
    free(txt);
  }
}

static void garantirPhFontes(void) {
  char *txt;
  if (phFontesCarregado) return;
  phFontesCarregado = 1;
  nPhFontes = ar_ph_fontes_padrao(phFontes, AR_MAX_PH_LIGAS);
  txt = dados_ler("arena-ph-fontes.txt");
  if (txt) {
    ArPhFonte lido[AR_MAX_PH_LIGAS];
    int nl = ar_ph_fontes_ler(txt, lido, AR_MAX_PH_LIGAS);
    if (nl > 0) {
      memcpy(phFontes, lido, (size_t)nl * sizeof *lido);
      nPhFontes = nl;
    }
    free(txt);
  }
}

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
    // O arquivo existe = a pessoa ja escolheu, mesmo que tenha desligado todas.
    unsigned char tmp[AR_MAX_LIGAS];
    memset(tmp, 0, sizeof tmp);
    ar_ligas_fav_ler(txt, tmp, n);
    memcpy(ligasFav, tmp, sizeof ligasFav);
    free(txt);
  }
  snprintf(arq, sizeof arq, "arena-lembretes-p%d.txt", p);
  if ((txt = dados_ler(arq)) != NULL) {
    int antes;
    nLembretes = ar_lembretes_ler(txt, lembretes, AR_MAX_LEMBRETES);
    free(txt);
    antes = nLembretes;
    nLembretes = ar_lembretes_podar(lembretes, nLembretes, time(NULL));
    if (nLembretes != antes) salvarLembretes();
  }
}

void arena_recarregar(void) { perfilCarreg = -1; }

static void garantirPrefs(void) {
  int p = perfis_ativo();
  if (p < 0) p = 0;
  if (perfilCarreg != p) carregarPrefs(p);
}

static void salvarSeguidos(void) {
  char arq[64], *txt;
  if (perfilCarreg < 0) garantirPrefs();
  snprintf(arq, sizeof arq, "arena-times-p%d.txt", perfilCarreg);
  txt = ar_seguidos_texto(seguidos, nSeguidos);
  if (txt) { dados_gravar(arq, txt); free(txt); }
}

static void salvarLigasFav(void) {
  char arq[64], *txt;
  if (perfilCarreg < 0) garantirPrefs();
  snprintf(arq, sizeof arq, "arena-ligas-p%d.txt", perfilCarreg);
  txt = ar_ligas_fav_texto(ligasFav, ar_ligas_n());
  if (txt) { dados_gravar(arq, txt); free(txt); }
}

static void salvarLembretes(void) {
  char arq[64], *txt;
  if (perfilCarreg < 0) return;   // chamado de dentro de carregarPrefs: o perfil ja esta marcado
  snprintf(arq, sizeof arq, "arena-lembretes-p%d.txt", perfilCarreg);
  txt = ar_lembretes_texto(lembretes, nLembretes);
  if (txt) { dados_gravar(arq, txt); free(txt); }
}

// Cache em disco: primeira linha = "<timestamp Unix> <etiqueta>", resto = JSON.
// Os NOMES sao fixos (um por liga e dia relativo, um so para o resumo): a
// etiqueta (a data ou o id do jogo) diz de que e o conteudo, e nada se acumula
// no disco com os meses.
static char *lerCache(const char *arq, int ttlSeg, const char *etiq) {
  char *raw = dados_ler(arq), *nl, *copia, *e;
  long long t, agora = (long long)time(NULL);
  size_t ne;
  if (!raw) return NULL;
  nl = strchr(raw, '\n');
  if (!nl) { free(raw); return NULL; }
  t = strtoll(raw, &e, 10);
  // Relogio ainda nao acertado no boot (t no futuro) = velho, nao "fresco".
  if (t <= 0 || t > agora + 60 || agora - t > (long long)ttlSeg) { free(raw); return NULL; }
  while (e < nl && *e == ' ') e++;
  ne = (size_t)(nl - e);
  if (ne != strlen(etiq ? etiq : "") || (ne && memcmp(e, etiq, ne))) { free(raw); return NULL; }
  copia = strdup(nl + 1);
  free(raw);
  return copia;
}

static void gravarCache(const char *arq, const char *json, const char *etiq) {
  size_t nj = json ? strlen(json) : 0, cap;
  char *buf;
  if (!nj || nj > 512 * 1024) return;
  cap = nj + 96;
  buf = malloc(cap);
  if (!buf) return;
  snprintf(buf, cap, "%lld %.40s\n%s", (long long)time(NULL), etiq ? etiq : "", json);
  dados_gravar_leve(arq, buf);
  free(buf);
}

static char *baixarOuCacheHost(int hostSlot, const char *url, const char *cacheArq, int ttlSeg, const char *etiq) {
  char *txt = lerCache(cacheArq, ttlSeg, etiq);
  time_t agora = time(NULL);
  RedePedido ped;
  RedeResposta resp;
  if (txt) return txt;
  pthread_mutex_lock(&trava);
  if (hostSlot >= 0 && hostSlot < 4 && hostPausaAte[hostSlot] > agora) {
    pthread_mutex_unlock(&trava);
    return NULL;
  }
  pthread_mutex_unlock(&trava);
  memset(&ped, 0, sizeof ped);
  memset(&resp, 0, sizeof resp);
  ped.url = url;
  ped.prazo_ms = 12000u;
  ped.seguir = 1;
  if (rede_pedir(&ped, &resp)) {
    if (resp.status >= 200 && resp.status < 300 && resp.corpo && resp.corpo[0]) {
      gravarCache(cacheArq, resp.corpo, etiq);
      txt = strdup(resp.corpo);
    } else if ((resp.status == 429 || resp.status >= 500) && hostSlot >= 0 && hostSlot < 4) {
      int esp = resp.retry_after_s > 0 ? resp.retry_after_s : (resp.status == 429 ? 120 : 60);
      if (esp < 30) esp = 30;
      if (esp > 600) esp = 600;
      pthread_mutex_lock(&trava);
      hostPausaAte[hostSlot] = agora + esp;
      pthread_mutex_unlock(&trava);
    }
  }
  rede_resposta_limpar(&resp);
  return txt;
}

static char *baixarOuCache(const char *url, const char *cacheArq, int ttlSeg, const char *etiq) {
  return baixarOuCacheHost(0, url, cacheArq, ttlSeg, etiq);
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

static void dataIsoDia(int diaOffset, char dst[16]) {
  time_t t = time(NULL) + (time_t)diaOffset * 86400;
  struct tm tmBuf;
#ifdef _WIN32
  localtime_s(&tmBuf, &t);
#else
  localtime_r(&t, &tmBuf);
#endif
  snprintf(dst, 16, "%04d-%02d-%02d", tmBuf.tm_year + 1900, tmBuf.tm_mon + 1, tmBuf.tm_mday);
}

// Janela de jogos nas Filipinas (11:00..23:59 PHT = 03:00..15:59 UTC) para
// economizar a cota gratuita de 100 chamadas/dia da API-Sports.
static int janelaJogosPh(void) {
  time_t ag = time(NULL);
  struct tm g;
#ifdef _WIN32
  gmtime_s(&g, &ag);
#else
  gmtime_r(&ag, &g);
#endif
  return g.tm_hour >= 3 && g.tm_hour < 16;
}

static int ligaTemJogoVivo(int ligaIdx) {
  int i, r = 0;
  pthread_mutex_lock(&trava);
  for (i = 0; i < nJogos; i++) {
    if (jogos[i].ligaIdx == ligaIdx && jogos[i].estado == AR_ST_VIVO) { r = 1; break; }
  }
  pthread_mutex_unlock(&trava);
  return r;
}

// GET autenticado na API-Sports (header x-apisports-key, le x-ratelimit-*).
// A chave NUNCA vai no log nem na URL; respostas de erro nunca vao ao cache;
// fora da janela PH, com cota <= 5 ou acima do teto diario por liga (25), nao
// faz chamada de rede.
static char *baixarApiSports(int hostSlot, int ligaIdx, const char *url, const char *cacheArq,
                             int ttlSeg, const char *etiq, const char *chave, int permitirRede) {
  char *txt = lerCache(cacheArq, permitirRede ? ttlSeg : 86400, etiq);
  char cabChave[140];
  const char *cabs[2];
  RedePedido ped;
  RedeResposta resp;
  time_t agora = time(NULL);
  struct tm g;
  int diaHoje;
  if (txt) return txt;
  if (!permitirRede || !chave || !chave[0]) return NULL;
#ifdef _WIN32
  gmtime_s(&g, &agora);
#else
  gmtime_r(&agora, &g);
#endif
  diaHoje = g.tm_year * 400 + g.tm_yday;
  pthread_mutex_lock(&trava);
  if (asDiaUtc != diaHoje) {
    asDiaUtc = diaHoje;
    memset(asChamadasHoje, 0, sizeof asChamadasHoje);
    apiSportsRest = -1;
  }
  if ((apiSportsRest >= 0 && apiSportsRest <= 5) ||
      (ligaIdx >= 0 && ligaIdx < AR_MAX_LIGAS && asChamadasHoje[ligaIdx] >= 25) ||
      (hostSlot >= 0 && hostSlot < 4 && hostPausaAte[hostSlot] > agora)) {
    pthread_mutex_unlock(&trava);
    return NULL;
  }
  pthread_mutex_unlock(&trava);

  snprintf(cabChave, sizeof cabChave, "x-apisports-key: %s", chave);
  cabs[0] = cabChave;
  cabs[1] = NULL;
  memset(&ped, 0, sizeof ped);
  memset(&resp, 0, sizeof resp);
  ped.url = url;
  ped.cabecalhos = cabs;
  ped.prazo_ms = 12000u;
  ped.seguir = 1;
  if (rede_pedir(&ped, &resp)) {
    if (resp.status >= 200 && resp.status < 300 && resp.corpo && resp.corpo[0]) {
      int rest = -1, lim = 100;
      pthread_mutex_lock(&trava);
      if (ligaIdx >= 0 && ligaIdx < AR_MAX_LIGAS) asChamadasHoje[ligaIdx]++;
      if (resp.cabecalhos && ar_parse_apisports_cota(resp.cabecalhos, &rest, &lim)) {
        apiSportsRest = rest;
        apiSportsLim = lim;
      }
      pthread_mutex_unlock(&trava);
      if (!ar_apisports_tem_erro(resp.corpo)) {
        gravarCache(cacheArq, resp.corpo, etiq);
        txt = strdup(resp.corpo);
      }
    } else if ((resp.status == 429 || resp.status >= 500) && hostSlot >= 0 && hostSlot < 4) {
      int esp = resp.retry_after_s > 0 ? resp.retry_after_s : (resp.status == 429 ? 180 : 60);
      if (esp < 30) esp = 30;
      if (esp > 600) esp = 600;
      pthread_mutex_lock(&trava);
      hostPausaAte[hostSlot] = agora + esp;
      pthread_mutex_unlock(&trava);
    }
  }
  rede_resposta_limpar(&resp);
  return txt;
}

// Baixa jogos de qualquer liga (ESPN, TheSportsDB ou API-Sports) para `out`.
static int baixarJogosLiga(int ligaIdx, int diaOffset, int filtrarTsdbDia, ArJogo *out, int max) {
  const ArLigaInfo *li = ar_liga_info(ligaIdx);
  char url[288], arq[96], *json;
  int ttlVivo = ptv_gpu_fraca_atual() ? 90 : AR_CACHE_VIVO;
  if (!li || !out || max <= 0) return 0;

  if (li->fonte == AR_FONTE_TSDB) {
    int n = 0;
    snprintf(url, sizeof url, "%s/eventsnextleague.php?id=%s", AR_TSDB_BASE, li->extId);
    snprintf(arq, sizeof arq, "arena-cache-tsdb-nx-%s.json", li->extId);
    json = baixarOuCacheHost(1, url, arq, AR_CACHE_TSDB, li->extId);
    if (json) {
      n = ar_parse_thesportsdb(json, ligaIdx, out, max);
      free(json);
    }
    if (n < max) {
      snprintf(url, sizeof url, "%s/eventspastleague.php?id=%s", AR_TSDB_BASE, li->extId);
      snprintf(arq, sizeof arq, "arena-cache-tsdb-ps-%s.json", li->extId);
      json = baixarOuCacheHost(1, url, arq, AR_CACHE_TSDB, li->extId);
      if (json) {
        n += ar_parse_thesportsdb(json, ligaIdx, out + n, max - n);
        free(json);
      }
    }
    if (filtrarTsdbDia || diaOffset != 0)
      n = ar_filtrar_dia(out, n, time(NULL), diaOffset);
    return n;
  }

  if (li->fonte == AR_FONTE_PH_BASKET || li->fonte == AR_FONTE_PH_VOLLEY) {
    char chave[96], diaIso[16];
    const char *base = (li->fonte == AR_FONTE_PH_VOLLEY) ? AR_APISPORTS_VOL : AR_APISPORTS_BSK;
    int ehVolei = (li->fonte == AR_FONTE_PH_VOLLEY);
    int hostSlot = ehVolei ? 3 : 2;
    int asLigaId = -1, n = 0, naJanela = janelaJogosPh();
    pthread_mutex_lock(&trava);
    snprintf(chave, sizeof chave, "%s", apiSportsChave);
    pthread_mutex_unlock(&trava);
    if (!chave[0]) return 0;
    {
      // Dentro da janela PH: 3 min se ha jogo ao vivo desta liga, senao 10 min.
      // Fora da janela PH: so le cache (nunca gasta cota de madrugada).
      int ttl = (diaOffset == 0 && ligaTemJogoVivo(ligaIdx)) ? AR_CACHE_AS_JOGOS : 600;
      snprintf(url, sizeof url, "%s/leagues?country=Philippines", base);
      snprintf(arq, sizeof arq, "arena-cache-as-lg-%s.json", ehVolei ? "vol" : "bsk");
      json = baixarApiSports(hostSlot, ligaIdx, url, arq, AR_CACHE_AS_LIGA, "PH", chave, naJanela);
      if (json) {
        asLigaId = ar_parse_apisports_liga_id(json, li->extId);
        free(json);
      }
      if (asLigaId <= 0) return 0;
      dataIsoDia(diaOffset, diaIso);
      snprintf(url, sizeof url, "%s/games?league=%d&date=%s&timezone=Asia/Manila", base, asLigaId, diaIso);
      snprintf(arq, sizeof arq, "arena-cache-as-%s-d%d.json", li->liga, diaOffset);
      json = baixarApiSports(hostSlot, ligaIdx, url, arq, ttl, diaIso, chave, naJanela);
      if (json) {
        n = ar_parse_apisports_jogos(json, ligaIdx, ehVolei, out, max);
        free(json);
      }
    }
    return n;
  }

  if (li->fonte == AR_FONTE_PH_EPG) return 0;   // preenchido por arena_atualizar_epg_ph()

  // ESPN (site.web.api.espn.com)
  {
    char dia[12] = "";
    int nn = 0;
    if (diaOffset != 0) {
      dataYyyymmdd(diaOffset, dia);
      snprintf(url, sizeof url, "%s/apis/site/v2/sports/%s/%s/scoreboard?dates=%s&limit=40",
               AR_ESPN_BASE, li->esporte, li->liga, dia);
      snprintf(arq, sizeof arq, "arena-cache-sb-%s-%s-d%d.json", li->esporte, li->liga, diaOffset);
    } else {
      snprintf(url, sizeof url, "%s/apis/site/v2/sports/%s/%s/scoreboard?limit=40",
               AR_ESPN_BASE, li->esporte, li->liga);
      snprintf(arq, sizeof arq, "arena-cache-sb-%s-%s.json", li->esporte, li->liga);
    }
    json = baixarOuCacheHost(0, url, arq, diaOffset != 0 ? 300 : ttlVivo, dia);
    if (!json) return 0;
    nn = ar_parse_scoreboard(json, ligaIdx, out, max);
    free(json);
    return nn;
  }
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
    // static: so o fio de trabalho entra aqui, e ~250 KB na pilha estouram a
    // pilha de 256 KB das fibras do build WASM de um fio so.
    static ArJogo novos[64];
    int nn = baixarJogosLiga(j->ligaIdx, j->diaOffset, 1, novos, 64);
    if (nn <= 0 && li->fonte != AR_FONTE_ESPN) return;

    pthread_mutex_lock(&trava);
    if (j->diaOffset == diaAtual) {
      static ArJogo ant[AR_MAX_JOGOS];
      int nAnt = nJogos, i, k = 0;
      time_t agora = time(NULL);
      memcpy(ant, jogos, (size_t)nAnt * sizeof *ant);
      // Mantem jogos de outras ligas (epg* sao re-inseridos abaixo com estado atualizado).
      for (i = 0; i < nAnt && k < AR_MAX_JOGOS; i++) {
        if (ant[i].ligaIdx != j->ligaIdx && strncmp(ant[i].id, "epg", 3) != 0) jogos[k++] = ant[i];
      }
      int mudou = ar_detectar_gol(ant, nAnt, novos, nn, SDL_GetTicks());
      // Alerta discreto de placar/gol ou inicio/fim quando "Alertas de placar
      // ao vivo" estiver ligado. Aqui so os CANDIDATOS (um por jogo): quem e
      // de time seguido decide o fio da tela (arena_passo), que tem as prefs.
      if (nAnt > 0 && ajustes_arena_alertas() > 0) {
        int esc = ajustes_arena_esconder_placar();
        for (i = 0; i < nn && nAlertasPend < AR_ALERTAS_MAX; i++) {
          const ArJogo *g = &novos[i];
          const ArJogo *prev = NULL;
          ArAlertaPend *a = &alertasPend[nAlertasPend];
          int p, tem = 0;
          for (p = 0; p < nAnt; p++) if (!strcmp(ant[p].id, g->id)) { prev = &ant[p]; break; }
          if (!prev) continue;
          if (prev->estado == AR_ST_AGENDADO && g->estado == AR_ST_VIVO) {
            snprintf(a->texto, sizeof a->texto, "%s: %s vs %s", i18n("Começando agora"), g->casa, g->fora);
            tem = 1;
          } else if (!esc && g->estado == AR_ST_VIVO && g->mudouLado && mudou > 0) {
            snprintf(a->texto, sizeof a->texto, "%s %s\xe2\x80\x93%s %s%s%s",
                     g->casa, g->casaPlacar, g->foraPlacar, g->fora,
                     g->relogio[0] ? " \xc2\xb7 " : "", g->relogio);
            tem = 1;
          } else if (!esc && prev->estado == AR_ST_VIVO && g->estado == AR_ST_FIM) {
            snprintf(a->texto, sizeof a->texto, "%s \xc2\xb7 %s %s\xe2\x80\x93%s %s",
                     i18n("Fim de jogo"), g->casa, g->casaPlacar, g->foraPlacar, g->fora);
            tem = 1;
          }
          if (tem) { a->jogo = *g; nAlertasPend++; }
        }
      }
      for (i = 0; i < nn && k < AR_MAX_JOGOS; i++) jogos[k++] = novos[i];
      // Preserva jogos PH extraidos do EPG da IPTV no dia 0, recalculando estado.
      if (diaAtual == 0 && nPhEpgJogos > 0) {
        int e, d;
        for (e = 0; e < nPhEpgJogos && k < AR_MAX_JOGOS; e++) {
          int ja = 0;
          ar_epg_ph_recalcular_estado(&phEpgJogos[e], agora);
          for (d = 0; d < k; d++) {
            if (jogos[d].ligaIdx == phEpgJogos[e].ligaIdx &&
                (!strcmp(jogos[d].id, phEpgJogos[e].id) ||
                 (!strcmp(jogos[d].casa, phEpgJogos[e].casa) && !strcmp(jogos[d].fora, phEpgJogos[e].fora)))) {
              ja = 1; break;
            }
          }
          if (!ja) jogos[k++] = phEpgJogos[e];
        }
      }
      nJogos = k;
      if (nJogos > 1) qsort(jogos, (size_t)nJogos, sizeof *jogos, cmpJogos);
      dadosVersao++;
    }
    pthread_mutex_unlock(&trava);
  } else if (j->tipo == JOB_CLASSIF) {
    ArClassif tmp[AR_MAX_CLASSIF];
    int nc;
    snprintf(url, sizeof url, "%s/apis/v2/sports/%s/%s/standings",
             AR_ESPN_BASE, li->esporte, li->liga);
    snprintf(arq, sizeof arq, "arena-cache-st-%s-%s.json", li->esporte, li->liga);
    json = baixarOuCache(url, arq, AR_CACHE_CLAS, "");
    nc = json ? ar_parse_standings(json, tmp, AR_MAX_CLASSIF) : 0;
    free(json);
    pthread_mutex_lock(&trava);
    if (classifLiga == j->ligaIdx) {
      memcpy(classif, tmp, (size_t)nc * sizeof *tmp);
      nClassif = nc;
      classifCarreg = 0;
      dadosVersao++;
    }
    pthread_mutex_unlock(&trava);
  } else if (j->tipo == JOB_TIMES) {
    ArTime tmp[AR_MAX_TIMES_LIGA];
    int nt;
    snprintf(url, sizeof url, "%s/apis/site/v2/sports/%s/%s/teams?limit=64",
             AR_ESPN_BASE, li->esporte, li->liga);
    snprintf(arq, sizeof arq, "arena-cache-tm-%s-%s.json", li->esporte, li->liga);
    json = baixarOuCache(url, arq, AR_CACHE_TIMES, "");
    nt = json ? ar_parse_teams(json, j->ligaIdx, tmp, AR_MAX_TIMES_LIGA) : 0;
    free(json);
    pthread_mutex_lock(&trava);
    if (timesLigaIdx == j->ligaIdx) {
      memcpy(timesLiga, tmp, (size_t)nt * sizeof *tmp);
      nTimesLiga = nt;
      timesCarreg = 0;
      dadosVersao++;
    }
    pthread_mutex_unlock(&trava);
  } else if (j->tipo == JOB_RESUMO) {
    ArResumo tmp;
    int ok = 0;
    snprintf(url, sizeof url, "%s/apis/site/v2/sports/%s/%s/summary?event=%s",
             AR_ESPN_BASE, li->esporte, li->liga, j->eventoId);
    snprintf(arq, sizeof arq, "arena-cache-sm.json");   // um arquivo so: a etiqueta e o id do jogo
    json = baixarOuCache(url, arq, AR_CACHE_RES, j->eventoId);
    if (json) { ok = ar_parse_summary(json, j->eventoId, &tmp); free(json); }
    pthread_mutex_lock(&trava);
    if (!strcmp(resumoAlvo, j->eventoId)) {
      if (ok) { resumo = tmp; resumoTem = 1; }
      resumoCarreg = 0;
      dadosVersao++;
    }
    pthread_mutex_unlock(&trava);
  } else if (j->tipo == JOB_NOTICIAS) {
    ArClipe tmp[12];
    int nt = 0;
    snprintf(url, sizeof url, "%s/apis/site/v2/sports/%s/%s/news?limit=30", AR_ESPN_BASE, li->esporte, li->liga);
    snprintf(arq, sizeof arq, "arena-cache-nw-%s-%s.json", li->esporte, li->liga);
    json = baixarOuCache(url, arq, AR_CACHE_NOT, "");
    if (json) { nt = ar_parse_noticias_clipes(json, j->ligaIdx, tmp, 12); free(json); }
    pthread_mutex_lock(&trava);
    if (nt > 0) {
      int k = 0;
      ArClipe tudo[AR_DEST_MAX + 12];
      for (int i = 0; i < nDest; i++) if (dest[i].ligaIdx != j->ligaIdx) tudo[k++] = dest[i];
      for (int i = 0; i < nt; i++) tudo[k++] = tmp[i];
      // Os mais novos primeiro (insercao: sao poucos).
      for (int i = 1; i < k; i++) for (int m = i; m > 0 && tudo[m].quando > tudo[m - 1].quando; m--) { ArClipe t = tudo[m]; tudo[m] = tudo[m - 1]; tudo[m - 1] = t; }
      nDest = k < AR_DEST_MAX ? k : AR_DEST_MAX;
      memcpy(dest, tudo, (size_t)nDest * sizeof *dest);
      destVer++;
    }
    pthread_mutex_unlock(&trava);
  } else if (j->tipo == JOB_CLIPE) {
    char u[300] = "";
    int dur = 0, ok = 0;
    if (!ar_id_numerico(j->eventoId)) return;
    snprintf(url, sizeof url, "%s%s", AR_CLIPE_BASE, j->eventoId);
    snprintf(arq, sizeof arq, "arena-cache-cl.json");
    json = baixarOuCache(url, arq, AR_CACHE_CLIPE, j->eventoId);
    if (json) { ok = ar_parse_clipe_url(json, u, sizeof u, &dur); free(json); }
    pthread_mutex_lock(&trava);
    if (!strcmp(clipeAlvo, j->eventoId)) {
      if (ok) { snprintf(clipeUrl, sizeof clipeUrl, "%s", u); clipeEstado = 2; }
      else clipeEstado = -1;
    }
    pthread_mutex_unlock(&trava);
  } else if (j->tipo == JOB_PARTIDA) {
    // O MESMO /summary do resumo, lido inteiro (ar_parse_partida). Arquivo e
    // validade proprios: ao vivo a central pede a cada 15 s.
    ArPartida *tmp = malloc(sizeof *tmp);
    int ok = 0;
    snprintf(url, sizeof url, "%s/apis/site/v2/sports/%s/%s/summary?event=%s",
             AR_ESPN_BASE, li->esporte, li->liga, j->eventoId);
    snprintf(arq, sizeof arq, "arena-cache-pt.json");
    json = tmp ? baixarOuCache(url, arq, AR_CACHE_PART, j->eventoId) : NULL;
    if (json) { ok = ar_parse_partida(json, j->eventoId, tmp); free(json); }
    pthread_mutex_lock(&trava);
    if (!strcmp(partidaAlvo, j->eventoId)) {
      if (ok) {
        if (!partida) partida = malloc(sizeof *partida);
        if (partida) { memcpy(partida, tmp, sizeof *partida); partidaTem = 1; partidaVer++; if (!partidaVer) partidaVer = 1; }
      }
      partidaCarreg = 0;
      partidaEm = SDL_GetTicks();
    }
    pthread_mutex_unlock(&trava);
    free(tmp);
  } else if (j->tipo == JOB_TIME_JOGOS) {
    // A temporada inteira vem do /schedule: le ate AR_TJ_LER_MAX (memoria
    // so durante o job) e guarda a janela de encerrados recentes + proximos.
    ArJogo *tmp;
    char chave[48], etiq[40];
    int nt = 0;
    if (!ar_id_numerico(j->eventoId)) return;   // nome de time nunca vai na URL
    ar_chave_time(j->ligaIdx, j->eventoId, chave, sizeof chave);
    snprintf(etiq, sizeof etiq, "%.20s:%.16s", li->liga, j->eventoId);
    snprintf(url, sizeof url, "%s/apis/site/v2/sports/%s/%s/teams/%s/schedule",
             AR_ESPN_BASE, li->esporte, li->liga, j->eventoId);
    snprintf(arq, sizeof arq, "arena-cache-tj.json");
    json = baixarOuCache(url, arq, AR_CACHE_TJ, etiq);
    tmp = json ? malloc((size_t)AR_TJ_LER_MAX * sizeof *tmp) : NULL;
    if (tmp) {
      nt = ar_parse_scoreboard(json, j->ligaIdx, tmp, AR_TJ_LER_MAX);
      nt = ar_janela_time(tmp, nt, time(NULL), AR_TJ_PASSADOS, AR_TJ_FUTUROS);
      if (nt > AR_MAX_TIME_JOGOS) nt = AR_MAX_TIME_JOGOS;
    }
    free(json);
    pthread_mutex_lock(&trava);
    if (!strcmp(timeJogosAlvo, chave)) {
      if (nt > 0) memcpy(timeJogos, tmp, (size_t)nt * sizeof *tmp);
      nTimeJogos = nt;
      timeJogosCarreg = 0;
      dadosVersao++;
    }
    pthread_mutex_unlock(&trava);
    free(tmp);
  } else if (j->tipo == JOB_PROX_SEG) {
    ArJogo *tmp;
    char chave[48], etiq[40];
    int nt = 0, k = -1;
    if (!ar_id_numerico(j->eventoId)) return;
    ar_chave_time(j->ligaIdx, j->eventoId, chave, sizeof chave);
    snprintf(etiq, sizeof etiq, "%.20s:%.16s", li->liga, j->eventoId);
    snprintf(url, sizeof url, "%s/apis/site/v2/sports/%s/%s/teams/%s/schedule",
             AR_ESPN_BASE, li->esporte, li->liga, j->eventoId);
    // Um arquivo por time: o do Team Hub (arena-cache-tj.json) fica intacto.
    snprintf(arq, sizeof arq, "arena-cache-ps-%d-%.16s.json", j->ligaIdx, j->eventoId);
    json = baixarOuCache(url, arq, 1800, etiq);
    tmp = json ? malloc((size_t)AR_TJ_LER_MAX * sizeof *tmp) : NULL;
    if (tmp) { nt = ar_parse_scoreboard(json, j->ligaIdx, tmp, AR_TJ_LER_MAX); k = ar_proximo_do_time(tmp, nt, time(NULL)); }
    free(json);
    pthread_mutex_lock(&trava);
    { int s = -1;
      for (int i = 0; i < nPs; i++) if (!strcmp(psChave[i], chave)) { s = i; break; }
      if (k >= 0) {
        if (s < 0 && nPs < AR_PS_MAX) s = nPs++;
        if (s >= 0) { psJogo[s] = tmp[k]; snprintf(psChave[s], sizeof psChave[s], "%s", chave); }
      } else if (s >= 0) {   // sem proximo jogo (fim de temporada): sai
        memmove(&psJogo[s], &psJogo[s + 1], (size_t)(nPs - s - 1) * sizeof *psJogo);
        memmove(psChave[s], psChave[s + 1], (size_t)(nPs - s - 1) * sizeof psChave[0]);
        nPs--;
      }
      dadosVersao++; }
    pthread_mutex_unlock(&trava);
    free(tmp);
  } else if (j->tipo == JOB_LIGA_DIA) {
    static ArJogo tmp[64];
    int nt = baixarJogosLiga(j->ligaIdx, j->diaOffset, 1, tmp, 64);
    if (nt > 1) qsort(tmp, (size_t)nt, sizeof *tmp, cmpJogos);
    pthread_mutex_lock(&trava);
    if (ligaJogosIdx == j->ligaIdx && ligaJogosDia == j->diaOffset) {
      if (nt > 0) {
        memcpy(ligaJogos, tmp, (size_t)nt * sizeof *tmp);
        nLigaJogos = nt;
      }
      ligaJogosCarreg = 0;
      ligaJogosEm = SDL_GetTicks();
      dadosVersao++;
    }
    pthread_mutex_unlock(&trava);
  } else if (j->tipo == JOB_MULTI) {
    ArMultiEvento tmp;
    int ok = 0;
    memset(&tmp, 0, sizeof tmp);
    if (li->fonte == AR_FONTE_ESPN) {
      snprintf(url, sizeof url, "%s/apis/site/v2/sports/%s/%s/scoreboard?limit=40",
               AR_ESPN_BASE, li->esporte, li->liga);
      snprintf(arq, sizeof arq, "arena-cache-sb-%s-%s.json", li->esporte, li->liga);
      json = baixarOuCache(url, arq, AR_CACHE_VIVO, "");
      if (json) {
        ok = ar_parse_multi_comp(json, j->eventoId, li->esp, &tmp);
        free(json);
      }
    } else if (li->fonte == AR_FONTE_TSDB) {
      // MotoGP (TheSportsDB): monta resumo de fim de semana com a corrida agendada/resultado.
      int i;
      pthread_mutex_lock(&trava);
      for (i = 0; i < nJogos; i++) {
        if (!strcmp(jogos[i].id, j->eventoId)) {
          snprintf(tmp.eventoId, sizeof tmp.eventoId, "%s", jogos[i].id);
          snprintf(tmp.titulo, sizeof tmp.titulo, "%s", jogos[i].casa);
          snprintf(tmp.subtitulo, sizeof tmp.subtitulo, "%s%s%s", jogos[i].estadio,
                   jogos[i].estadio[0] && jogos[i].rodada[0] ? " \xc2\xb7 " : "", jogos[i].rodada);
          tmp.tipoEvento = AR_EV_CORRIDA;
          tmp.nSessoes = 1;
          snprintf(tmp.sessoes[0].nome, sizeof tmp.sessoes[0].nome, "Grand Prix Race");
          tmp.sessoes[0].estado = jogos[i].estado;
          tmp.sessoes[0].inicio = jogos[i].inicio;
          tmp.sessoes[0].ehPrincipal = 1;
          snprintf(tmp.sessoes[0].relogio, sizeof tmp.sessoes[0].relogio, "%s", jogos[i].relogio);
          ok = 1;
          break;
        }
      }
      pthread_mutex_unlock(&trava);
    }
    pthread_mutex_lock(&trava);
    if (!strcmp(multiAlvo, j->eventoId)) {
      if (ok) { multiEv = tmp; multiTem = 1; }
      multiCarreg = 0;
      multiEm = SDL_GetTicks();
      dadosVersao++;
    }
    pthread_mutex_unlock(&trava);
  } else if (j->tipo == JOB_EPG_PH) {
    static ArJogo phJogos[48];
    ArEpgSnap *buf = NULL;
    int nEnt = 0, nPh = 0, i;
    time_t agora = time(NULL);
    pthread_mutex_lock(&trava);
    buf = epgJobBuf; nEnt = epgJobN;
    epgJobBuf = NULL; epgJobN = 0;
    pthread_mutex_unlock(&trava);
    if (buf && nEnt > 0) {
      ArEpgEntrada *ent = calloc((size_t)nEnt, sizeof *ent);
      if (ent) {
        for (i = 0; i < nEnt; i++) {
          ent[i].canalNome = buf[i].canal;
          ent[i].epgTitulo = buf[i].titulo;
          ent[i].inicio = buf[i].inicio;
          ent[i].fim = buf[i].fim;
        }
        nPh = ar_extrair_epg_ph(ent, nEnt, agora, phJogos, 48);
        free(ent);
      }
    }
    free(buf);
    pthread_mutex_lock(&trava);
    if (nPh > 0) memcpy(phEpgJogos, phJogos, (size_t)nPh * sizeof *phJogos);
    nPhEpgJogos = nPh;
    if (diaAtual == 0) {
      int k = 0, e, d;
      for (i = 0; i < nJogos; i++) {
        if (strncmp(jogos[i].id, "epg", 3) != 0) jogos[k++] = jogos[i];
      }
      for (e = 0; e < nPhEpgJogos && k < AR_MAX_JOGOS; e++) {
        int ja = 0;
        ar_epg_ph_recalcular_estado(&phEpgJogos[e], agora);
        for (d = 0; d < k; d++) {
          if (jogos[d].ligaIdx == phEpgJogos[e].ligaIdx &&
              (!strcmp(jogos[d].id, phEpgJogos[e].id) ||
               (!strcmp(jogos[d].casa, phEpgJogos[e].casa) && !strcmp(jogos[d].fora, phEpgJogos[e].fora)))) {
            ja = 1; break;
          }
        }
        if (!ja) jogos[k++] = phEpgJogos[e];
      }
      nJogos = k;
      if (nJogos > 1) qsort(jogos, (size_t)nJogos, sizeof *jogos, cmpJogos);
    }
    dadosVersao++;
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

static void pedirFavoritas(int diaOffset, int ehBg) {
  int i, n = ar_ligas_n(), pedidas = 0;
  int fraca = ptv_gpu_fraca_atual();
  int todas = (!ehBg && ajustes_arena_todas_ligas());
  int teto = ehBg ? (fraca ? 6 : 10) : (todas ? (fraca ? 18 : 32) : 10);
  garantirPrefs();
  garantirApiSportsChave();
  // Favoritas primeiro (em segundo plano, SO ESPN — nunca API-Sports nem TheSportsDB).
  for (i = 0; i < n && pedidas < teto; i++) {
    const ArLigaInfo *li = ar_liga_info(i);
    if (!ligasFav[i] || !li) continue;
    if (ehBg && li->fonte != AR_FONTE_ESPN) continue;
    if (!ehBg && (li->fonte == AR_FONTE_PH_BASKET || li->fonte == AR_FONTE_PH_VOLLEY) && !apiSportsChave[0]) continue;
    {
      ArJob j = { JOB_SCOREBOARD, i, diaOffset, "" };
      enfileirar(&j);
      pedidas++;
    }
  }
  // Com "Todas as ligas" ligado (so com a tela aberta), enfileira as demais progressivamente.
  if (todas) {
    for (i = 0; i < n && pedidas < teto; i++) {
      const ArLigaInfo *li = ar_liga_info(i);
      if (ligasFav[i] || !li || li->fonte == AR_FONTE_PH_EPG) continue;
      if ((li->fonte == AR_FONTE_PH_BASKET || li->fonte == AR_FONTE_PH_VOLLEY) && !apiSportsChave[0]) continue;
      {
        ArJob j = { JOB_SCOREBOARD, i, diaOffset, "" };
        enfileirar(&j);
        pedidas++;
      }
    }
  }
  ultimoPollMs = SDL_GetTicks();
}

// Com a trava: troca o dia da lista (esvazia os jogos do outro dia) e tira da
// fila os placares pedidos para outro dia, que so ocupariam lugar.
static void trocarDia(int diaOffset) {
  int i, k = 0;
  if (diaAtual != diaOffset) { diaAtual = diaOffset; nJogos = 0; }
  for (i = 0; i < nFila; i++)
    if (!(fila[i].tipo == JOB_SCOREBOARD && fila[i].diaOffset != diaOffset)) fila[k++] = fila[i];
  nFila = k;
}

void arena_abrir(void) {
  garantirPrefs();
  garantirApiSportsChave();
  garantirPhFontes();
  aberta = 1;
  pthread_mutex_lock(&trava);
  trocarDia(0);
  pthread_mutex_unlock(&trava);
  pedirFavoritas(0, 0);
  arena_atualizar_epg_ph();
}

// Fora da tela a lista volta a ser a de hoje: os alertas de placar em segundo
// plano so comparam a lista do dia 0 (a Agenda deixada em outro dia os calava).
void arena_fechar(void) {
  aberta = 0;
  pthread_mutex_lock(&trava);
  trocarDia(0);
  pthread_mutex_unlock(&trava);
}

void arena_pedir_dia(int diaOffset) {
  if (diaOffset < 0) diaOffset = 0;
  if (diaOffset > 3) diaOffset = 3;
  pthread_mutex_lock(&trava);
  trocarDia(diaOffset);
  pthread_mutex_unlock(&trava);
  pedirFavoritas(diaOffset, 0);
}

int arena_dia(void) {
  int d;
  pthread_mutex_lock(&trava);
  d = diaAtual;
  pthread_mutex_unlock(&trava);
  return d;
}

void arena_pedir_liga(int ligaIdx) {
  ArJob j = { JOB_SCOREBOARD, ligaIdx, 0, "" };
  if (ligaIdx < 0 || ligaIdx >= ar_ligas_n()) return;
  j.diaOffset = arena_dia();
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

void arena_pedir_partida(int ligaIdx, const char *eventoId) {
  ArJob j;
  Uint32 agora = SDL_GetTicks();
  int pede = 0;
  if (ligaIdx < 0 || ligaIdx >= ar_ligas_n() || !eventoId || !eventoId[0]) return;
  pthread_mutex_lock(&trava);
  if (strcmp(partidaAlvo, eventoId)) {
    snprintf(partidaAlvo, sizeof partidaAlvo, "%s", eventoId);
    partidaTem = 0; partidaCarreg = 1; pede = 1;
  } else if (!partidaCarreg) {
    Uint32 prazo = (partidaTem && partida && partida->estado != AR_ST_VIVO) ? AR_PART_PARADO_MS : AR_PART_VIVO_MS;
    if (agora - partidaEm >= prazo) { partidaCarreg = 1; pede = 1; }
  }
  pthread_mutex_unlock(&trava);
  if (!pede) return;
  memset(&j, 0, sizeof j);
  j.tipo = JOB_PARTIDA; j.ligaIdx = ligaIdx;
  snprintf(j.eventoId, sizeof j.eventoId, "%s", eventoId);
  enfileirar(&j);
}
void arena_pedir_destaques(const int *ligas, int n) {
  Uint32 agora = SDL_GetTicks();
  for (int i = 0; i < n; i++) {
    ArJob j;
    int l = ligas[i];
    const ArLigaInfo *li = ar_liga_info(l);
    if (l < 0 || l >= AR_MAX_LIGAS || !li || li->fonte != AR_FONTE_ESPN) continue;
    if (destPedidoEm[l] && agora - destPedidoEm[l] < AR_NOT_MS) continue;
    destPedidoEm[l] = agora ? agora : 1u;
    memset(&j, 0, sizeof j);
    j.tipo = JOB_NOTICIAS; j.ligaIdx = l;
    enfileirar(&j);
  }
}
unsigned arena_destaques_versao(void) {
  unsigned v;
  pthread_mutex_lock(&trava);
  v = destVer;
  pthread_mutex_unlock(&trava);
  return v;
}
int arena_destaques(ArClipe *out, int max) {
  int n;
  pthread_mutex_lock(&trava);
  n = nDest < max ? nDest : max;
  if (n > 0 && out) memcpy(out, dest, (size_t)n * sizeof *out);
  pthread_mutex_unlock(&trava);
  return n;
}
void arena_pedir_clipe(const char *id) {
  ArJob j;
  if (!id || !ar_id_numerico(id)) return;
  pthread_mutex_lock(&trava);
  snprintf(clipeAlvo, sizeof clipeAlvo, "%s", id);
  clipeUrl[0] = 0; clipeEstado = 1;
  pthread_mutex_unlock(&trava);
  memset(&j, 0, sizeof j);
  j.tipo = JOB_CLIPE; j.ligaIdx = 0;
  snprintf(j.eventoId, sizeof j.eventoId, "%s", id);
  enfileirar(&j);
}
int arena_clipe_url(const char *id, char *url, size_t n) {
  int e = 0;
  pthread_mutex_lock(&trava);
  if (id && !strcmp(clipeAlvo, id)) {
    e = clipeEstado;
    if (e == 2 && url && n) snprintf(url, n, "%s", clipeUrl);
  }
  pthread_mutex_unlock(&trava);
  return e;
}

unsigned arena_partida_versao(const char *eventoId, int *carregando) {
  unsigned v = 0;
  pthread_mutex_lock(&trava);
  if (eventoId && !strcmp(partidaAlvo, eventoId)) {
    if (carregando) *carregando = partidaCarreg;
    if (partidaTem) v = partidaVer;
  } else if (carregando) *carregando = 0;
  pthread_mutex_unlock(&trava);
  return v;
}
int arena_partida_copiar(const char *eventoId, ArPartida *out) {
  int ok = 0;
  pthread_mutex_lock(&trava);
  if (out && partida && partidaTem && eventoId && !strcmp(partidaAlvo, eventoId)) {
    memcpy(out, partida, sizeof *out);
    ok = 1;
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

void arena_renovar_resumo(int ligaIdx, const char *eventoId) {
  ArJob j;
  if (ligaIdx < 0 || ligaIdx >= ar_ligas_n() || !eventoId || !eventoId[0]) return;
  memset(&j, 0, sizeof j);
  j.tipo = JOB_RESUMO; j.ligaIdx = ligaIdx;
  snprintf(j.eventoId, sizeof j.eventoId, "%s", eventoId);
  pthread_mutex_lock(&trava);
  if (strcmp(resumoAlvo, eventoId) || resumoCarreg) { pthread_mutex_unlock(&trava); return; }
  resumoCarreg = 1;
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

void arena_pedir_time_jogos(int ligaIdx, const char *teamId) {
  ArJob j;
  char chave[48];
  if (ligaIdx < 0 || ligaIdx >= ar_ligas_n() || !ar_id_numerico(teamId)) return;
  ar_chave_time(ligaIdx, teamId, chave, sizeof chave);
  pthread_mutex_lock(&trava);
  if (strcmp(timeJogosAlvo, chave)) {
    snprintf(timeJogosAlvo, sizeof timeJogosAlvo, "%s", chave);
    nTimeJogos = 0;
  }
  timeJogosCarreg = 1;
  pthread_mutex_unlock(&trava);
  memset(&j, 0, sizeof j);
  j.tipo = JOB_TIME_JOGOS;
  j.ligaIdx = ligaIdx;
  snprintf(j.eventoId, sizeof j.eventoId, "%s", teamId);
  enfileirar(&j);
}

void arena_pedir_prox_seguidos(void) {
  ArJob jb[AR_PS_MAX];
  int nj = 0;
  Uint32 agora = SDL_GetTicks();
  garantirPrefs();
  pthread_mutex_lock(&trava);
  // De 30 em 30 min, ou logo quando a lista de times seguidos muda.
  if (psPedidoN == nSeguidos && psPedidoEm && agora - psPedidoEm < 1800000u) { pthread_mutex_unlock(&trava); return; }
  psPedidoN = nSeguidos; psPedidoEm = agora ? agora : 1u;
  for (int i = 0; i < nSeguidos && nj < AR_PS_MAX; i++) {
    const char *dp = strchr(seguidos[i].chave, ':');
    const ArLigaInfo *li = ar_liga_info(seguidos[i].ligaIdx);
    if (!dp || !ar_id_numerico(dp + 1) || !li || li->fonte != AR_FONTE_ESPN) continue;
    memset(&jb[nj], 0, sizeof jb[nj]);
    jb[nj].tipo = JOB_PROX_SEG; jb[nj].ligaIdx = seguidos[i].ligaIdx;
    snprintf(jb[nj].eventoId, sizeof jb[nj].eventoId, "%s", dp + 1);
    nj++;
  }
  // Times que deixaram de ser seguidos saem da lista.
  for (int s = 0; s < nPs; ) {
    int ainda = 0;
    for (int i = 0; i < nSeguidos && !ainda; i++) {
      char c[48];
      const char *dp = strchr(seguidos[i].chave, ':');
      if (!dp) continue;
      ar_chave_time(seguidos[i].ligaIdx, dp + 1, c, sizeof c);
      ainda = !strcmp(c, psChave[s]);
    }
    if (ainda) { s++; continue; }
    memmove(&psJogo[s], &psJogo[s + 1], (size_t)(nPs - s - 1) * sizeof *psJogo);
    memmove(psChave[s], psChave[s + 1], (size_t)(nPs - s - 1) * sizeof psChave[0]);
    nPs--;
  }
  pthread_mutex_unlock(&trava);
  for (int i = 0; i < nj; i++) enfileirar(&jb[i]);
}
static int cmpInicioPs(const void *a, const void *b) {
  const ArJogo *x = a, *y = b;
  if ((x->estado == AR_ST_VIVO) != (y->estado == AR_ST_VIVO)) return x->estado == AR_ST_VIVO ? -1 : 1;
  return x->inicio < y->inicio ? -1 : x->inicio > y->inicio;
}
int arena_prox_seguidos(ArJogo *out, int max) {
  int n = 0;
  time_t agora = time(NULL);
  if (!out || max <= 0) return 0;
  pthread_mutex_lock(&trava);
  for (int s = 0; s < nPs; s++) {
    ArJogo g = psJogo[s];
    int dup = 0;
    // O placar de hoje e mais novo que a agenda (comecou, acabou).
    for (int i = 0; i < nJogos; i++) if (jogos[i].ligaIdx == g.ligaIdx && !strcmp(jogos[i].id, g.id)) { g = jogos[i]; break; }
    if (g.estado == AR_ST_FIM || (g.estado == AR_ST_AGENDADO && g.inicio > 0 && g.inicio < agora - 12 * 3600)) continue;
    for (int k = 0; k < n && !dup; k++) dup = out[k].ligaIdx == g.ligaIdx && !strcmp(out[k].id, g.id);   // dois times seguidos no mesmo jogo
    if (dup) continue;
    if (n < max) out[n++] = g;
  }
  pthread_mutex_unlock(&trava);
  if (n > 1) qsort(out, (size_t)n, sizeof *out, cmpInicioPs);
  return n;
}

int arena_time_jogos(int ligaIdx, const char *teamId, ArJogo *out, int max, int *carregando) {
  int n = 0;
  char chave[48];
  if (!teamId || !teamId[0]) {
    if (carregando) *carregando = 0;
    return 0;
  }
  ar_chave_time(ligaIdx, teamId, chave, sizeof chave);
  pthread_mutex_lock(&trava);
  if (!strcmp(timeJogosAlvo, chave)) {
    if (carregando) *carregando = timeJogosCarreg;
    if (out && max > 0) {
      n = nTimeJogos < max ? nTimeJogos : max;
      if (n > 0) memcpy(out, timeJogos, (size_t)n * sizeof *out);
    }
  } else if (carregando) *carregando = 0;
  pthread_mutex_unlock(&trava);
  return n;
}

static int alertaPermitido(const ArJogo *g) {
  int modo = ajustes_arena_alertas();
  if (modo <= 0 || !g) return 0;
  if (modo == 2) return 1;
  return arena_jogo_de_seguido(g);
}

// Fio da tela. Alertas em segundo plano: ha jogo que importa (de time seguido;
// qualquer um em "Todos ao vivo") ao vivo ou para comecar em ate 30 min na
// lista de hoje? Sem nada assim, a leitura espera 10 min em vez de 90 s.
static int alertaRelevanteAgora(int modo) {
  int i, r = 0;
  time_t t = time(NULL);
  pthread_mutex_lock(&trava);
  for (i = 0; i < nJogos && !r; i++) {
    if (!ar_jogo_iminente(&jogos[i], t, AR_ALERTA_JANELA_S)) continue;
    if (modo == 2 || arena_jogo_de_seguido(&jogos[i])) r = 1;
  }
  pthread_mutex_unlock(&trava);
  return r;
}

// Chamado pela tela so quando o jogo em destaque muda (e a cada 2 min), ao
// abrir a Central e quando um lembrete dispara: nunca a cada quadro. O EPG e
// lido pelo INDICE do canal (guia_programa_agora_i), sem a busca por id que
// percorria a lista inteira para cada canal.
int arena_casar_canal(const ArJogo *j, ArCanal *out) {
  int carreg = 0, n, i, idx, porEpg = 0;
  const char **nomes, **epgs;
  char (*epgBuf)[120];
  time_t agora;
  if (out) memset(out, 0, sizeof *out);
  if (!j) return 0;
  n = guia_lista_canais(&carreg);
  if (n <= 0) return 0;
  if (n > 4000) n = 4000;   // teto de memoria (~0,5 MB) para a caixa de 1 GB
  nomes = calloc((size_t)n, sizeof *nomes);
  epgs  = calloc((size_t)n, sizeof *epgs);
  epgBuf = calloc((size_t)n, sizeof *epgBuf);
  if (!nomes || !epgs || !epgBuf) { free(nomes); free(epgs); free(epgBuf); return 0; }
  agora = time(NULL);
  for (i = 0; i < n; i++) {
    const char *nm = NULL;
    EpgProg p;
    if (guia_canal_campos(i, NULL, &nm, NULL, NULL, NULL) && nm) {
      nomes[i] = nm;
      if (guia_programa_agora_i(i, agora, &p) && p.titulo[0]) {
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
  nLembretes = ar_lembretes_podar(lembretes, nLembretes, time(NULL));
  if (nLembretes >= AR_MAX_LEMBRETES) return -1;   // cheia (a tela avisa)
  memset(&lembretes[nLembretes], 0, sizeof lembretes[nLembretes]);
  snprintf(lembretes[nLembretes].chave, sizeof lembretes[nLembretes].chave, "%s", j->id);
  snprintf(lembretes[nLembretes].titulo, sizeof lembretes[nLembretes].titulo, "%s \xe2\x80\x93 %s", j->casa, j->fora);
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

// Consumido uma vez. Um pedido com mais de 90 s (o app estava ocupado tocando
// outra coisa) e descartado: nada sintoniza horas depois do inicio do jogo.
int arena_pediu_auto_canal(ArCanal *out) {
  if (!temAutoCanalPend) return 0;
  temAutoCanalPend = 0;
  if (SDL_GetTicks() - autoCanalEm > AR_AUTO_VALIDADE_MS) return 0;
  if (out) *out = autoCanalPend;
  return 1;
}

void arena_passo(void) {
  Uint32 agora = SDL_GetTicks();
  int dia;
  garantirPrefs();
  dia = arena_dia();
  if (aberta && dia == 0 && ultimoPollMs && agora - ultimoPollMs >= AR_POLL_MS) {
    pedirFavoritas(0, 0);
  }
  if (aberta && dia == 0) {
    if (epgSnapAtivo) avancarSnapEpgPh();
    else if (!ultimoEpgPhMs || agora - ultimoEpgPhMs >= 180000u) arena_atualizar_epg_ph();
  }
  if (!aberta && ajustes_arena_alertas() > 0 && (!ultimoPollMs || agora - ultimoPollMs >= AR_POLL_BG_MS) &&
             (!proximaChecagemBg || agora - proximaChecagemBg < 0x80000000u)) {
    // Poll leve em segundo plano (~90 s) para avisar gols/placares enquanto
    // assiste; 10 min quando nada que importa esta ao vivo ou perto de comecar.
    // Sem time seguido (ou, em "Todos ao vivo", sem liga favorita): nada.
    int modo = ajustes_arena_alertas();
    int temQuem = modo == 2 ? arena_n_ligas_favoritas() > 0 : nSeguidos > 0;
    proximaChecagemBg = 0;
    if (temQuem) {
      if (!ultimoPollMs || agora - ultimoPollMs >= AR_POLL_BG_LENTO_MS || alertaRelevanteAgora(modo)) {
        if (dia != 0) {
          pthread_mutex_lock(&trava);
          trocarDia(0);
          pthread_mutex_unlock(&trava);
        }
        pedirFavoritas(0, 1);
      } else {
        proximaChecagemBg = (agora + 30000u) ? agora + 30000u : 1u;   // nada a ler: confere de novo em 30 s
      }
    }
  }
  {
    // Os candidatos do fio trabalhador: o primeiro que a pessoa quer ver avisa.
    static ArAlertaPend al[AR_ALERTAS_MAX];
    int n, i;
    pthread_mutex_lock(&trava);
    n = nAlertasPend;
    if (n > 0) memcpy(al, alertasPend, (size_t)n * sizeof *al);
    nAlertasPend = 0;
    pthread_mutex_unlock(&trava);
    for (i = 0; i < n; i++) {
      if (!alertaPermitido(&al[i].jogo)) continue;
      ilha_avisar("arena-placar", ILHA_ACENTO, "aj_trophy", al[i].texto, 5500u, 0);
      break;
    }
  }
  if (nLembretes > 0 && (!ultimoCheckLembMs || agora - ultimoCheckLembMs >= 15000u)) {
    time_t t = time(NULL);
    int i, mudou = 0, antes = nLembretes;
    ultimoCheckLembMs = agora;
    nLembretes = ar_lembretes_podar(lembretes, nLembretes, t);
    if (nLembretes != antes) mudou = 1;
    for (i = 0; i < nLembretes; i++) {
      if (lembretes[i].disparado || !lembretes[i].inicio) continue;
      if (t >= lembretes[i].inicio - 60 && t <= lembretes[i].inicio + 900) {
        char msg[200];
        lembretes[i].disparado = 1;   // gravado abaixo: reiniciar o app nao avisa de novo
        mudou = 1;
        snprintf(msg, sizeof msg, i18n("Começando agora: %s"), lembretes[i].titulo);
        ilha_avisar("arena", ILHA_INFO, "aj_trophy", msg, 6000u, 0);
        // O ajuste vale na hora de disparar (desligar depois de criar o lembrete desliga).
        if (lembretes[i].autoSintonia && ajustes_arena_lembrete_sintonia()) {
          ArJogo fake;
          ArCanal c;
          memset(&fake, 0, sizeof fake);
          snprintf(fake.casa, sizeof fake.casa, "%s", lembretes[i].casa);
          snprintf(fake.fora, sizeof fake.fora, "%s", lembretes[i].fora);
          snprintf(fake.liga, sizeof fake.liga, "%s", lembretes[i].liga);
          // So sintoniza sozinho quando o JOGO esta no canal (EPG/nome com os
          // dois times), nunca so pela emissora.
          if (arena_casar_canal(&fake, &c) && c.porEpg) {
            autoCanalPend = c;
            temAutoCanalPend = 1;
            autoCanalEm = agora;
          }
        }
      }
    }
    if (mudou) salvarLembretes();
  }
}

void arena_encerrar(void) {
  int ocupado;
  if (!fioVivo) return;
  pthread_mutex_lock(&trava);
  encerrando = 1;
  nFila = 0;
  ocupado = trabalhando;
  pthread_cond_signal(&cond);
  pthread_mutex_unlock(&trava);
  // Um download em curso (ate 12 s) nao segura a saida do app: o fio termina
  // sozinho depois dele.
  if (ocupado) pthread_detach(fio);
  else pthread_join(fio, NULL);
  fioVivo = 0;
  free(epgSnapBuf); epgSnapBuf = NULL; epgSnapCap = epgSnapN = epgSnapCur = epgSnapTotal = epgSnapAtivo = 0;
  free(epgJobBuf); epgJobBuf = NULL; epgJobN = 0;
}

// --- Step 7 (Legacy Arena 2) -------------------------------------------------

unsigned arena_versao(void) {
  unsigned v;
  pthread_mutex_lock(&trava);
  v = dadosVersao;
  pthread_mutex_unlock(&trava);
  return v;
}

void arena_pedir_liga_dia(int ligaIdx, int diaOffset) {
  ArJob j;
  Uint32 agora = SDL_GetTicks();
  int temVivo = 0, i;
  if (ligaIdx < 0 || ligaIdx >= ar_ligas_n()) return;
  if (diaOffset < -1) diaOffset = -1;
  if (diaOffset > 2) diaOffset = 2;
  pthread_mutex_lock(&trava);
  if (ligaJogosIdx == ligaIdx && ligaJogosDia == diaOffset) {
    for (i = 0; i < nLigaJogos; i++) if (ligaJogos[i].estado == AR_ST_VIVO) { temVivo = 1; break; }
    if (ligaJogosCarreg || (nLigaJogos > 0 && ligaJogosEm && agora - ligaJogosEm < (temVivo ? 60000u : 300000u))) {
      pthread_mutex_unlock(&trava);
      return;
    }
  } else {
    nLigaJogos = 0;
  }
  ligaJogosIdx = ligaIdx; ligaJogosDia = diaOffset; ligaJogosCarreg = 1;
  pthread_mutex_unlock(&trava);
  memset(&j, 0, sizeof j);
  j.tipo = JOB_LIGA_DIA; j.ligaIdx = ligaIdx; j.diaOffset = diaOffset;
  enfileirar(&j);
}

int arena_liga_jogos(int ligaIdx, int diaOffset, ArJogo *out, int max, int *carregando) {
  int n = 0;
  pthread_mutex_lock(&trava);
  if (carregando) *carregando = (ligaJogosIdx == ligaIdx && ligaJogosDia == diaOffset) ? ligaJogosCarreg : 0;
  if (ligaJogosIdx == ligaIdx && ligaJogosDia == diaOffset && out && max > 0) {
    n = nLigaJogos < max ? nLigaJogos : max;
    if (n > 0) memcpy(out, ligaJogos, (size_t)n * sizeof *out);
  }
  pthread_mutex_unlock(&trava);
  return n;
}

void arena_pedir_multi(int ligaIdx, const char *eventoId) {
  ArJob j;
  Uint32 agora = SDL_GetTicks();
  if (ligaIdx < 0 || ligaIdx >= ar_ligas_n() || !eventoId || !eventoId[0]) return;
  pthread_mutex_lock(&trava);
  if (!strcmp(multiAlvo, eventoId)) {
    if (multiCarreg || (multiTem && multiEm && agora - multiEm < 60000u)) {
      pthread_mutex_unlock(&trava);
      return;
    }
  } else {
    multiTem = 0;
  }
  snprintf(multiAlvo, sizeof multiAlvo, "%s", eventoId);
  multiCarreg = 1;
  pthread_mutex_unlock(&trava);
  memset(&j, 0, sizeof j);
  j.tipo = JOB_MULTI; j.ligaIdx = ligaIdx;
  snprintf(j.eventoId, sizeof j.eventoId, "%s", eventoId);
  enfileirar(&j);
}

int arena_multi(const char *eventoId, ArMultiEvento *out, int *carregando) {
  int ok = 0;
  pthread_mutex_lock(&trava);
  if (carregando) *carregando = (eventoId && !strcmp(multiAlvo, eventoId)) ? multiCarreg : 0;
  if (eventoId && !strcmp(multiAlvo, eventoId) && multiTem && out) {
    *out = multiEv;
    ok = 1;
  }
  pthread_mutex_unlock(&trava);
  return ok;
}

int arena_apisports_tem_chave(void) {
  garantirApiSportsChave();
  return apiSportsChave[0] != 0;
}

void arena_apisports_chave_mascarada(char *dst, size_t n) {
  size_t len;
  if (!dst || !n) return;
  dst[0] = 0;
  garantirApiSportsChave();
  len = strlen(apiSportsChave);
  if (!len) return;
  if (len <= 6) snprintf(dst, n, "••••••");
  else snprintf(dst, n, "••••%s", apiSportsChave + len - 4);
}

void arena_apisports_chave_editar(char *dst, size_t n) {
  size_t len, i, vis;
  if (!dst || !n) return;
  dst[0] = 0;
  garantirApiSportsChave();
  len = strlen(apiSportsChave);
  if (!len) return;
  if (len >= n) len = n - 1;
  vis = len > 4 ? 4 : 0;
  for (i = 0; i < len - vis; i++) dst[i] = '*';
  for (; i < len; i++) dst[i] = apiSportsChave[i];
  dst[len] = 0;
}

void arena_apisports_definir_chave(const char *chave) {
  char limpa[96] = "", arq[96];
  size_t i, k = 0;
  int l, d;
  garantirApiSportsChave();
  if (chave) {
    for (i = 0; chave[i] && k + 1 < sizeof limpa; i++) {
      if (chave[i] > ' ' && chave[i] < 127) limpa[k++] = chave[i];
    }
    limpa[k] = 0;
  }
  pthread_mutex_lock(&trava);
  snprintf(apiSportsChave, sizeof apiSportsChave, "%s", limpa);
  apiSportsRest = -1;
  memset(asChamadasHoje, 0, sizeof asChamadasHoje);
  hostPausaAte[2] = 0; hostPausaAte[3] = 0;
  pthread_mutex_unlock(&trava);
  // Per device, nunca no LegaSync, nunca no log.
  dados_gravar("arena-apisports-key.txt", limpa);
  // Apaga caches antigos da API-Sports (incluindo lookup de ligas e dias) para
  // a nova chave valer na hora.
  dados_apagar("arena-cache-as-lg-bsk.json");
  dados_apagar("arena-cache-as-lg-vol.json");
  for (l = 0; l < ar_ligas_n(); l++) {
    const ArLigaInfo *li = ar_liga_info(l);
    if (!li || (li->fonte != AR_FONTE_PH_BASKET && li->fonte != AR_FONTE_PH_VOLLEY)) continue;
    for (d = -1; d <= 2; d++) {
      snprintf(arq, sizeof arq, "arena-cache-as-%s-d%d.json", li->liga, d);
      dados_apagar(arq);
    }
  }
}

int arena_apisports_cota(int *restantes, int *limite) {
  int r, l;
  pthread_mutex_lock(&trava);
  r = apiSportsRest;
  l = apiSportsLim > 0 ? apiSportsLim : 100;
  pthread_mutex_unlock(&trava);
  if (restantes) *restantes = r;
  if (limite) *limite = l;
  return r >= 0;
}

int arena_ph_fontes_obter(ArPhFonte *out, int max) {
  int n;
  garantirPhFontes();
  if (!out || max <= 0) return nPhFontes;
  n = nPhFontes < max ? nPhFontes : max;
  if (n > 0) memcpy(out, phFontes, (size_t)n * sizeof *out);
  return n;
}

void arena_ph_fontes_salvar(const ArPhFonte *v, int n) {
  char *txt;
  if (!v || n <= 0) return;
  if (n > AR_MAX_PH_LIGAS) n = AR_MAX_PH_LIGAS;
  memcpy(phFontes, v, (size_t)n * sizeof *v);
  nPhFontes = n;
  phFontesCarregado = 1;
  txt = ar_ph_fontes_texto(phFontes, nPhFontes);
  if (txt) { dados_gravar("arena-ph-fontes.txt", txt); free(txt); }
}

int arena_ph_fonte_liga(const char *ligaSlug, ArPhFonte *out) {
  int i;
  garantirPhFontes();
  if (!ligaSlug || !ligaSlug[0]) return 0;
  for (i = 0; i < nPhFontes; i++) {
    if (!strcmp(phFontes[i].ligaSlug, ligaSlug)) {
      if (out) *out = phFontes[i];
      return 1;
    }
  }
  return 0;
}

static int canalNomePh(const char *nm) {
  static const char *const PAL[] = {
    "one sports", "tv5", "pba", "rptv", "uaap", "solar", "pilipinas", "pvl", "mpbl", "cignal", NULL
  };
  int i;
  char low[140];
  size_t k = 0;
  if (!nm || !nm[0]) return 0;
  for (; nm[k] && k + 1 < sizeof low; k++)
    low[k] = (nm[k] >= 'A' && nm[k] <= 'Z') ? (char)(nm[k] + 32) : nm[k];
  low[k] = 0;
  for (i = 0; PAL[i]; i++) if (strstr(low, PAL[i])) return 1;
  return 0;
}

static void avancarSnapEpgPh(void) {
  int carreg = 0, nCan, fim, i;
  time_t agora = time(NULL);
  if (!epgSnapAtivo || !epgSnapBuf) return;
  nCan = guia_lista_canais(&carreg);
  if (nCan <= 0 || nCan < epgSnapCur) {
    epgSnapAtivo = 0;
    return;
  }
  if (epgSnapTotal > nCan) epgSnapTotal = nCan;
  fim = epgSnapCur + 128;
  if (fim > epgSnapTotal) fim = epgSnapTotal;
  for (i = epgSnapCur; i < fim && epgSnapN < epgSnapCap; i++) {
    const char *id = NULL, *nm = NULL;
    EpgProg p;
    if (!guia_canal_campos(i, &id, &nm, NULL, NULL, NULL) || !nm) continue;
    if (guia_programa_agora_i(i, agora, &p) && p.titulo && p.titulo[0]) {
      snprintf(epgSnapBuf[epgSnapN].canal, sizeof epgSnapBuf[0].canal, "%s", nm);
      snprintf(epgSnapBuf[epgSnapN].titulo, sizeof epgSnapBuf[0].titulo, "%s", p.titulo);
      epgSnapBuf[epgSnapN].inicio = p.ini;
      epgSnapBuf[epgSnapN].fim = p.fim;
      epgSnapN++;
    }
    // Canais esportivos PH: tambem varre a grade futura (proximas 36 h) para agenda.
    if (id && id[0] && canalNomePh(nm) && epgSnapN < epgSnapCap - 8) {
      EpgProg fut[8];
      int nf = guia_programa_faixa(id, agora + 60, agora + 36 * 3600, fut, 8), k;
      for (k = 0; k < nf && epgSnapN < epgSnapCap; k++) {
        if (!fut[k].titulo || !fut[k].titulo[0]) continue;
        snprintf(epgSnapBuf[epgSnapN].canal, sizeof epgSnapBuf[0].canal, "%s", nm);
        snprintf(epgSnapBuf[epgSnapN].titulo, sizeof epgSnapBuf[0].titulo, "%s", fut[k].titulo);
        epgSnapBuf[epgSnapN].inicio = fut[k].ini;
        epgSnapBuf[epgSnapN].fim = fut[k].fim;
        epgSnapN++;
      }
    }
  }
  epgSnapCur = fim;
  if (epgSnapCur >= epgSnapTotal) {
    ArJob j = { JOB_EPG_PH, 0, 0, "" };
    Uint32 agoraMs = SDL_GetTicks();
    epgSnapAtivo = 0;
    ultimoEpgPhMs = agoraMs ? agoraMs : 1u;
    pthread_mutex_lock(&trava);
    free(epgJobBuf);
    epgJobBuf = epgSnapBuf;
    epgJobN = epgSnapN;
    epgSnapBuf = NULL;
    epgSnapCap = epgSnapN = epgSnapCur = epgSnapTotal = 0;
    pthread_mutex_unlock(&trava);
    enfileirar(&j);
  }
}

void arena_atualizar_epg_ph(void) {
  int carreg = 0, nCan, cap;
  Uint32 agoraMs = SDL_GetTicks();
  if (epgSnapAtivo) return;
  // Sem jogos achados, tenta de novo em 30 s (nao a cada quadro); com jogos, 180 s.
  if (ultimoEpgPhMs && agoraMs - ultimoEpgPhMs < (nPhEpgJogos > 0 ? 180000u : 30000u)) return;
  nCan = guia_lista_canais(&carreg);
  if (nCan <= 0) { ultimoEpgPhMs = agoraMs ? agoraMs : 1u; return; }
  if (nCan > 2000) nCan = 2000;
  cap = nCan + 256;
  if (cap > AR_EPG_SNAP_MAX) cap = AR_EPG_SNAP_MAX;
  if (!epgSnapBuf || epgSnapCap < cap) {
    free(epgSnapBuf);
    epgSnapBuf = calloc((size_t)cap, sizeof *epgSnapBuf);
    epgSnapCap = epgSnapBuf ? cap : 0;
  }
  if (!epgSnapBuf) return;
  epgSnapN = 0;
  epgSnapCur = 0;
  epgSnapTotal = nCan;
  epgSnapAtivo = 1;
  avancarSnapEpgPh();
}

int arena_app_instalado(const char *pacote) {
#ifdef NV_ANDROID
  JNIEnv *env;
  jobject act;
  jclass cls;
  jmethodID mid;
  jstring jp;
  jboolean res = JNI_FALSE;
  if (!pacote || !pacote[0]) return 0;
  env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  act = (jobject)SDL_AndroidGetActivity();
  if (!env || !act) return 0;
  cls = (*env)->GetObjectClass(env, act);
  mid = cls ? (*env)->GetMethodID(env, cls, "appInstalado", "(Ljava/lang/String;)Z") : NULL;
  if (mid) {
    jp = (*env)->NewStringUTF(env, pacote);
    if (jp) {
      res = (*env)->CallBooleanMethod(env, act, mid, jp);
      (*env)->DeleteLocalRef(env, jp);
    }
  }
  if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return res == JNI_TRUE ? 1 : 0;
#else
  (void)pacote;
  return 0;
#endif
}

int arena_abrir_app(const char *pacote) {
#ifdef NV_ANDROID
  JNIEnv *env;
  jobject act;
  jclass cls;
  jmethodID mid;
  jstring jp;
  jboolean res = JNI_FALSE;
  if (!pacote || !pacote[0]) return 0;
  env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  act = (jobject)SDL_AndroidGetActivity();
  if (!env || !act) return 0;
  cls = (*env)->GetObjectClass(env, act);
  mid = cls ? (*env)->GetMethodID(env, cls, "abrirApp", "(Ljava/lang/String;)Z") : NULL;
  if (mid) {
    jp = (*env)->NewStringUTF(env, pacote);
    if (jp) {
      res = (*env)->CallBooleanMethod(env, act, mid, jp);
      (*env)->DeleteLocalRef(env, jp);
    }
  }
  if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
  if (cls) (*env)->DeleteLocalRef(env, cls);
  (*env)->DeleteLocalRef(env, act);
  return res == JNI_TRUE ? 1 : 0;
#else
  (void)pacote;
  return 0;
#endif
}

int arena_abrir_url_externa(const char *url) {
  if (!url || !url[0]) return 0;
  return SDL_OpenURL(url) == 0 ? 1 : 0;
}
