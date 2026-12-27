// Ver lmletra.h. A rede e o cache da letra; a parte pura esta em lmletra_texto.c.
#include "lmletra.h"
#include "ajustes.h"
#include "js.h"
#include "lmusica.h"
#include "rede.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// O app se identifica, sem nada da pessoa (o LRCLIB pede um User-Agent proprio).
#define LML_UA "User-Agent: NuvioLegacy (https://github.com/kurtramos/nuvio-native-legacy)"

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
  char id[24];
  int estado, ger, fontes;   // fontes: ajustes_lm_letras() do pedido
  Uint32 quando;      // do pedido (a falha de rede tenta de novo depois de 1 min)
  unsigned uso;       // a mais antiga sai primeiro
  LmLetra letra;      // so o fio da tela mexe
  LmLetra chegou;     // o fio da rede deixa aqui (com `chegouEstado`)
  int chegouEstado;
  int desta, pula, chegouPula;   // desta: only words of this very length move; pula: "Find other lyrics"
} Entrada;

static Entrada cache[LML_CACHE];
static unsigned relogio;
static int geracao;

typedef struct { char id[24], titulo[200], canal[100]; double dur; int ger, fontes, desta, pula; } Pedido;
enum { F_SINC = 1, F_SIMPLES = 2, F_YT = 4 };

// O objeto do LRCLIB tem letra simples e ela ficou para depois do YouTube?
static int temSimples(const char *ini, const char *fim, int fontes) {
  LmLetra t;
  int ok;
  if (!(fontes & F_SIMPLES) || !(fontes & F_YT)) return 0;
  ok = lmletra_ler_fontes(ini, fim, &t, 0, 1);
  lmletra_liberar(&t);
  return ok;
}

// As legendas feitas por gente do proprio video (LegacyTube.kt "letraYoutube").
static int letraYoutube(const char *id, LmLetra *le, int *respondeu) {
  char *json = lmus_kotlin("letraYoutube", id), *vtt;
  const char *v;
  int ok = 0;
  if (!json) return 0;
  *respondeu = 1;
  v = js_valor_raiz_em(json, json + strlen(json), "vtt");
  if (v && *v == '"' && (vtt = malloc(strlen(v) + 1))) {
    if (js_cadeia_exata(v, vtt, strlen(v) + 1)) ok = lmletra_de_vtt(vtt, le);
    free(vtt);
  }
  free(json);
  return ok;
}

// Words found for another length: they may be read, but they would move at the wrong moment.
#define FOLGA_DESTA 2.5
static int servem(const Pedido *p, const char *o, const char *f) {
  double d = js_num(o, f ? f : o + strlen(o), "duration", 0.0) - p->dur;
  return !p->desta || (p->dur > 0 && d < FOLGA_DESTA && d > -FOLGA_DESTA);
}
static char *baixar(const char *url) {
  const char *cab[] = { LML_UA, "Accept: application/json", NULL };
  return rede_baixar_com(url, 10, cab);
}

static void *fioLetra(void *a) {
  Pedido *p = a;
  char tit[200], art[100], ct[400], ca[220], url[1100];
  char *r;
  LmLetra le, parada;   // parada: the words of another length, without times
  int achou = 0, pula = p->pula, respondeu = 0, lrclib = (p->fontes & (F_SINC | F_SIMPLES)) != 0;
  // Uma letra simples do LRCLIB guardada para depois da legenda do YouTube.
  char *simplesObj = NULL;
  memset(&le, 0, sizeof le); memset(&parada, 0, sizeof parada);
  lmletra_limpar(p->titulo, p->canal, tit, sizeof tit, art, sizeof art);
  lmletra_url_cod(tit, ct, sizeof ct);
  lmletra_url_cod(art, ca, sizeof ca);
  // 0) "Find other lyrics": the next best of the search. After the last one, the first again.
  if (pula > 0 && lrclib) {
    const char *o, *f;
    snprintf(url, sizeof url, "https://lrclib.net/api/search?track_name=%s&artist_name=%s", ct, ca);
    if ((r = baixar(url))) {
      respondeu = 1;
      if ((o = lmletra_escolher_n(r, p->dur, p->desta ? 0.0 : 20.0, pula, &f, NULL)) && (achou = lmletra_ler(o, f, &le)) && !servem(p, o, f)) lmletra_sem_tempo(&le);
      free(r);
    }
    if (!achou && respondeu) pula = 0;
  }
  // 1) A resposta exata: titulo, artista e duracao (o LRCLIB aceita 2 s de folga).
  if (!achou && lrclib && art[0] && p->dur > 0) {
    snprintf(url, sizeof url, "https://lrclib.net/api/get?track_name=%s&artist_name=%s&duration=%ld", ct, ca,
             (long)(p->dur + 0.5));
    if ((r = baixar(url))) {
      respondeu = 1;
      achou = lmletra_ler_fontes(r, NULL, &le, p->fontes & F_SINC, (p->fontes & F_SIMPLES) && !(p->fontes & F_YT));
      // So a simples aqui e o YouTube tambem vale: a legenda (com tempo) vem antes.
      if (!achou && temSimples(r, NULL, p->fontes)) simplesObj = r; else free(r);
    }
  }
  // 2) A busca por titulo e artista; 3) por texto livre. A duracao escolhe.
  for (int i = 0; i < 2 && !achou && lrclib && !simplesObj; i++) {
    const char *o, *f;
    if (i == 0) {
      if (!art[0]) continue;
      snprintf(url, sizeof url, "https://lrclib.net/api/search?track_name=%s&artist_name=%s", ct, ca);
    } else {
      char q[600], cq[1000];
      snprintf(q, sizeof q, "%s %s", tit, art);
      lmletra_url_cod(q, cq, sizeof cq);
      snprintf(url, sizeof url, "https://lrclib.net/api/search?q=%s", cq);
    }
    if (!(r = baixar(url))) continue;
    respondeu = 1;
    if ((o = lmletra_escolher(r, p->dur, &f))) {
      if (!servem(p, o, f)) { if (!parada.n && lmletra_ler_fontes(o, f, &parada, p->fontes & F_SINC, p->fontes & F_SIMPLES)) lmletra_sem_tempo(&parada); free(r); continue; }
      achou = lmletra_ler_fontes(o, f, &le, p->fontes & F_SINC, (p->fontes & F_SIMPLES) && !(p->fontes & F_YT));
      if (!achou && !simplesObj && temSimples(o, f, p->fontes)) {
        size_t t = (size_t)(f - o);
        if ((simplesObj = malloc(t + 1))) { memcpy(simplesObj, o, t); simplesObj[t] = 0; }
      }
    }
    free(r);
  }
  // A legenda do YouTube (com tempo) e, por ultimo, a letra simples do LRCLIB.
  if (!achou && (p->fontes & F_YT) && strncmp(p->id, "loc:", 4) && strncmp(p->id, "sub:", 4) && strncmp(p->id, "adn:", 4))
    achou = letraYoutube(p->id, &le, &respondeu);
  if (!achou && simplesObj) achou = lmletra_ler_fontes(simplesObj, NULL, &le, 0, 1);
  if (!achou && parada.n) { le = parada; memset(&parada, 0, sizeof parada); achou = 1; }
  lmletra_liberar(&parada);
  free(simplesObj);
  printf("[legacymusic] letra %s: %s\n", p->id,
         achou ? (le.sincronizada ? "sincronizada" : "simples") : respondeu ? "nao encontrada" : "sem resposta");
  fflush(stdout);
  pthread_mutex_lock(&trava);
  { int guardou = 0;
    for (int i = 0; i < LML_CACHE; i++) {
      Entrada *e = &cache[i];
      if (e->ger == p->ger && !strcmp(e->id, p->id) && e->estado == LML_BUSCANDO) {
        lmletra_liberar(&e->chegou);
        e->chegou = le;
        e->chegouPula = pula;
        e->chegouEstado = achou ? LML_PRONTA : respondeu ? LML_SEM : LML_ERRO;
        guardou = 1;
        break;
      }
    }
    if (!guardou) lmletra_liberar(&le); }
  pthread_mutex_unlock(&trava);
  free(p);
  return NULL;
}

static void tradEsquecer(const char *id);
// A entrada de `id` (com o que o fio deixou ja aplicado), ou NULL. Com a trava.
static Entrada *achar(const char *id) {
  for (int i = 0; i < LML_CACHE; i++) {
    Entrada *e = &cache[i];
    if (!e->id[0] || strcmp(e->id, id)) continue;
    if (e->chegouEstado) {
      lmletra_liberar(&e->letra);
      e->letra = e->chegou;
      tradEsquecer(e->id);   // other words: the old meanings go by line number and would sit under the wrong ones
      memset(&e->chegou, 0, sizeof e->chegou);
      e->estado = e->chegouEstado; e->pula = e->chegouPula;
      e->chegouEstado = 0;
    }
    return e;
  }
  return NULL;
}

void lmletra_outra(const char *id) {
  Entrada *e;
  pthread_mutex_lock(&trava);
  if ((e = achar(id)) && e->estado != LML_BUSCANDO) { e->pula++; e->fontes = -1; }   // asked for again by the page
  pthread_mutex_unlock(&trava);
}
static void pedir(const char *id, const char *titulo, const char *canal, double dur, int desta);
void lmletra_pedir(const char *id, const char *titulo, const char *canal, double dur) { pedir(id, titulo, canal, dur, 0); }
void lmletra_pedir_desta(const char *id, const char *titulo, const char *canal, double dur) { pedir(id, titulo, canal, dur, 1); }
static void pedir(const char *id, const char *titulo, const char *canal, double dur, int desta) {
  Entrada *e;
  Pedido *p;
  pthread_t t;
  Uint32 agora = SDL_GetTicks();
  int fontes = ajustes_lm_letras();
  if (!id || !id[0] || !titulo || !titulo[0]) return;
  pthread_mutex_lock(&trava);
  e = achar(id);
  if (e && e->desta != desta && e->estado != LML_BUSCANDO) { e->fontes = -1; e->pula = 0; }   // the same id, now with (or without) its song
  if (e && e->estado == LML_BUSCANDO && e->fontes == fontes) { e->uso = ++relogio; pthread_mutex_unlock(&trava); return; }
  if (e && e->fontes == fontes && e->estado != LML_BUSCANDO && !fontes) { e->uso = ++relogio; pthread_mutex_unlock(&trava); return; }
  if (e && e->fontes == fontes && (e->estado != LML_ERRO || agora - e->quando < 60u * 1000u)) {
    e->uso = ++relogio;
    pthread_mutex_unlock(&trava);
    return;
  }
  if (!e) {   // a mais antiga que nao esta buscando da o lugar
    for (int i = 0; i < LML_CACHE; i++) {
      Entrada *c = &cache[i];
      if (c->estado == LML_BUSCANDO) continue;
      if (!e || !c->id[0] || (e->id[0] && c->uso < e->uso)) e = c;
      if (!c->id[0]) break;
    }
    if (!e) { pthread_mutex_unlock(&trava); return; }   // todas buscando: na proxima
    lmletra_liberar(&e->letra);
    lmletra_liberar(&e->chegou);
    e->chegouEstado = 0; e->pula = 0;
    snprintf(e->id, sizeof e->id, "%s", id);
  }
  e->estado = LML_BUSCANDO;
  e->ger = ++geracao;
  e->quando = agora;
  e->uso = ++relogio;
  e->fontes = fontes; e->desta = desta;
  if (!fontes) {   // todas as fontes desligadas: "sem letra", sem rede
    lmletra_liberar(&e->letra);
    e->estado = LML_SEM;
    pthread_mutex_unlock(&trava);
    return;
  }
  p = calloc(1, sizeof *p);
  if (!p) { e->estado = LML_ERRO; pthread_mutex_unlock(&trava); return; }
  snprintf(p->id, sizeof p->id, "%s", id);
  snprintf(p->titulo, sizeof p->titulo, "%s", titulo);
  snprintf(p->canal, sizeof p->canal, "%s", canal ? canal : "");
  p->dur = dur;
  p->ger = e->ger; p->desta = desta; p->pula = e->pula;
  p->fontes = fontes;
  pthread_mutex_unlock(&trava);
  if (pthread_create(&t, NULL, fioLetra, p) != 0) {
    free(p);
    pthread_mutex_lock(&trava);
    if ((e = achar(id)) && e->estado == LML_BUSCANDO) e->estado = LML_ERRO;
    pthread_mutex_unlock(&trava);
    return;
  }
  pthread_detach(t);
}

int lmletra_estado(const char *id) {
  Entrada *e;
  int s;
  if (!id || !id[0]) return LML_NADA;
  pthread_mutex_lock(&trava);
  e = achar(id);
  s = e ? e->estado : LML_NADA;
  pthread_mutex_unlock(&trava);
  return s;
}

const LmLetra *lmletra_de(const char *id) {
  Entrada *e;
  const LmLetra *l = NULL;
  if (!id || !id[0]) return NULL;
  pthread_mutex_lock(&trava);
  e = achar(id);
  if (e && e->estado == LML_PRONTA && e->letra.n > 0) l = &e->letra;
  pthread_mutex_unlock(&trava);
  return l;
}

// --- Traducao da letra (Studio 2) -----------------------------------------------
// Uma entrada por musica e idioma; mesma trava da letra. O fio da rede deixa o
// resultado em `chegou*` e o fio da tela aplica (como a letra acima).
enum { TR_NADA = 0, TR_BUSCANDO, TR_PRONTA, TR_MESMO, TR_ERRO };

typedef struct {
  char id[24], tl[12];
  int estado, ger;
  Uint32 quando;
  unsigned uso;
  int n;              // linhas da letra
  int *off;           // por linha: comeco em `texto`, -1 sem traducao
  char *texto;
  int chegouEstado, chegouN;
  int *chegouOff;
  char *chegouTexto;
} TradEntrada;

static TradEntrada tradCache[LML_CACHE];
static int tradGeracao;

typedef struct {
  char id[24], tl[12];
  int ger, nLinhas, nCheias;
  int *idx;           // nCheias: a linha da letra de cada uma enviada
  char *junto;        // as linhas cheias, separadas por '\n'
} TradPedido;

static void tradLiberar(TradEntrada *e) {
  free(e->off); free(e->texto); free(e->chegouOff); free(e->chegouTexto);
  e->off = e->chegouOff = NULL; e->texto = e->chegouTexto = NULL;
  e->n = e->chegouN = 0; e->chegouEstado = 0;
}
static void tradEsquecer(const char *id) {   // with the lock
  for (int i = 0; i < LML_CACHE; i++) {
    TradEntrada *e = &tradCache[i];
    if (!e->id[0] || strncmp(e->id, id, sizeof e->id - 1)) continue;
    tradLiberar(e); e->id[0] = 0; e->estado = TR_NADA; e->ger = ++tradGeracao;
  }
}

static TradEntrada *tradAchar(const char *id, const char *tl) {
  for (int i = 0; i < LML_CACHE; i++) {
    TradEntrada *e = &tradCache[i];
    if (!e->id[0] || strcmp(e->id, id) || strcmp(e->tl, tl)) continue;
    if (e->chegouEstado) {
      free(e->off); free(e->texto);
      e->off = e->chegouOff; e->texto = e->chegouTexto; e->n = e->chegouN;
      e->chegouOff = NULL; e->chegouTexto = NULL; e->chegouN = 0;
      e->estado = e->chegouEstado;
      e->chegouEstado = 0;
    }
    return e;
  }
  return NULL;
}

// Mesmo idioma? Compara o codigo base ("pt" de "pt-BR", "zh" de "zh-CN").
static int mesmoIdioma(const char *a, const char *b) {
  size_t i = 0;
  if (!a[0] || !b[0]) return 0;
  for (; a[i] && b[i] && a[i] != '-' && b[i] != '-'; i++) {
    char x = a[i] >= 'A' && a[i] <= 'Z' ? (char)(a[i] + 32) : a[i];
    char y = b[i] >= 'A' && b[i] <= 'Z' ? (char)(b[i] + 32) : b[i];
    if (x != y) return 0;
  }
  return (!a[i] || a[i] == '-') && (!b[i] || b[i] == '-');
}

static void *fioTraduz(void *a) {
  TradPedido *p = a;
  const char *cab[] = { LML_UA, "Accept: application/json", NULL };
  size_t lenJunto = strlen(p->junto);
  // A saida: todas as linhas traduzidas, cada uma terminada em NUL.
  size_t capSai = lenJunto * 4 + 64, usadoSai = 0;
  char *sai = malloc(capSai), *res = malloc(capSai), *url = NULL, *enc = NULL;
  int *offCheia = calloc((size_t)(p->nCheias > 0 ? p->nCheias : 1), sizeof(int));
  int feitas = 0, estado = TR_ERRO, blocos = 0;
  char idioma[16] = "";
  const char *ini = p->junto;
  if (!sai || !res || !offCheia) goto fim;
  while (feitas < p->nCheias && *ini) {
    // O bloco: linhas inteiras ate LML_TRAD_BLOCO bytes (uma linha maior vai sozinha).
    const char *q = ini, *fimB = ini;
    int nB = 0;
    char *r, *dst;
    size_t tamB;
    for (;;) {
      const char *nl = strchr(q, '\n');
      const char *fimLinha = nl ? nl : q + strlen(q);
      if (nB > 0 && (size_t)(fimLinha - ini) > LML_TRAD_BLOCO) break;
      fimB = fimLinha; nB++;
      if (!nl) break;
      q = nl + 1;
    }
    tamB = (size_t)(fimB - ini);
    free(enc); free(url);
    enc = malloc(tamB * 3 + 16);
    url = malloc(tamB * 3 + 176);
    if (!enc || !url) goto fim;
    { char *bloco = malloc(tamB + 1);
      if (!bloco) goto fim;
      memcpy(bloco, ini, tamB); bloco[tamB] = 0;
      lmletra_url_cod(bloco, enc, tamB * 3 + 16);
      free(bloco); }
    snprintf(url, tamB * 3 + 176, "https://translate.googleapis.com/translate_a/single?client=gtx&sl=auto&tl=%s&dt=t&q=%s",
             p->tl, enc);
    r = rede_baixar_com(url, 10, cab);
    blocos++;
    if (!r) goto fim;
    if (!lmletra_trad_json(r, res, capSai, blocos == 1 ? idioma : NULL, blocos == 1 ? sizeof idioma : 0)) { free(r); goto fim; }
    free(r);
    if (blocos == 1 && mesmoIdioma(idioma, p->tl)) { estado = TR_MESMO; goto fim; }
    // Separa por '\n': uma traduzida por linha enviada.
    dst = res;
    for (int k = 0; k < nB; k++) {
      char *nl = strchr(dst, '\n');
      size_t L;
      if (!nl && k + 1 < nB) goto fim;   // o servico juntou linhas: fica sem traducao
      L = nl ? (size_t)(nl - dst) : strlen(dst);
      while (L > 0 && (dst[L - 1] == '\r' || dst[L - 1] == ' ')) L--;
      if (usadoSai + L + 1 > capSai) goto fim;
      offCheia[feitas + k] = (int)usadoSai;
      memcpy(sai + usadoSai, dst, L); sai[usadoSai + L] = 0; usadoSai += L + 1;
      dst = nl ? nl + 1 : dst + strlen(dst);
    }
    feitas += nB;
    ini = *fimB == '\n' ? fimB + 1 : fimB;
  }
  if (feitas == p->nCheias) estado = TR_PRONTA;
fim:
  printf("[legacymusic] traducao %s: %s (%d de %d linha(s), %d bloco(s))\n", p->id,
         estado == TR_PRONTA ? "pronta" : estado == TR_MESMO ? "mesmo idioma" : "falhou", feitas, p->nCheias, blocos);
  fflush(stdout);
  pthread_mutex_lock(&trava);
  { int guardou = 0;
    for (int i = 0; i < LML_CACHE; i++) {
      TradEntrada *e = &tradCache[i];
      if (e->ger != p->ger || strcmp(e->id, p->id) || e->estado != TR_BUSCANDO) continue;
      free(e->chegouOff); free(e->chegouTexto);
      e->chegouOff = NULL; e->chegouTexto = NULL; e->chegouN = 0;
      if (estado == TR_PRONTA) {
        int *off = malloc(sizeof(int) * (size_t)(p->nLinhas > 0 ? p->nLinhas : 1));
        if (off) {
          for (int j = 0; j < p->nLinhas; j++) off[j] = -1;
          for (int j = 0; j < p->nCheias; j++)
            if (p->idx[j] >= 0 && p->idx[j] < p->nLinhas && sai[offCheia[j]]) off[p->idx[j]] = offCheia[j];
          e->chegouOff = off; e->chegouTexto = sai; e->chegouN = p->nLinhas; sai = NULL;
        } else estado = TR_ERRO;
      }
      e->chegouEstado = estado;
      guardou = 1;
      break;
    }
    (void)guardou; }
  pthread_mutex_unlock(&trava);
  free(sai); free(res); free(url); free(enc); free(offCheia);
  free(p->idx); free(p->junto); free(p);
  return NULL;
}

void lmletra_traduzir_pedir(const char *id, const char *tl) {
  Entrada *le;
  TradEntrada *e;
  TradPedido *p;
  pthread_t t;
  Uint32 agora = SDL_GetTicks();
  size_t tam = 0;
  int nCheias = 0;
  if (!id || !id[0] || !tl || !tl[0]) return;
  pthread_mutex_lock(&trava);
  le = achar(id);
  if (!le || le->estado != LML_PRONTA || le->letra.n <= 0) { pthread_mutex_unlock(&trava); return; }
  e = tradAchar(id, tl);
  if (e && (e->estado != TR_ERRO || agora - e->quando < 60u * 1000u)) {
    e->uso = ++relogio;
    pthread_mutex_unlock(&trava);
    return;
  }
  for (int i = 0; i < le->letra.n; i++) {
    const char *s = le->letra.texto + le->letra.linhas[i].off;
    if (s[0]) { tam += strlen(s) + 1; nCheias++; }
  }
  if (!nCheias) { pthread_mutex_unlock(&trava); return; }
  if (!e) {   // a mais antiga que nao esta buscando da o lugar
    for (int i = 0; i < LML_CACHE; i++) {
      TradEntrada *c = &tradCache[i];
      if (c->estado == TR_BUSCANDO) continue;
      if (!e || !c->id[0] || (e->id[0] && c->uso < e->uso)) e = c;
      if (!c->id[0]) break;
    }
    if (!e) { pthread_mutex_unlock(&trava); return; }
    tradLiberar(e);
    snprintf(e->id, sizeof e->id, "%s", id);
    snprintf(e->tl, sizeof e->tl, "%s", tl);
  }
  p = calloc(1, sizeof *p);
  if (p) { p->junto = malloc(tam + 1); p->idx = malloc(sizeof(int) * (size_t)nCheias); }
  if (!p || !p->junto || !p->idx) {
    if (p) { free(p->junto); free(p->idx); free(p); }
    e->estado = TR_ERRO; e->quando = agora;
    pthread_mutex_unlock(&trava);
    return;
  }
  { size_t u = 0; int k = 0;
    for (int i = 0; i < le->letra.n; i++) {
      const char *s = le->letra.texto + le->letra.linhas[i].off;
      size_t L = strlen(s);
      if (!L) continue;
      // Uma linha da letra nunca tem '\n'; por garantia vira espaco.
      for (size_t j = 0; j < L; j++) p->junto[u + j] = (s[j] == '\n' || s[j] == '\r') ? ' ' : s[j];
      u += L;
      p->junto[u++] = '\n';
      p->idx[k++] = i;
    }
    if (u > 0) u--;   // sem o '\n' do fim
    p->junto[u] = 0; }
  e->estado = TR_BUSCANDO;
  e->ger = ++tradGeracao;
  e->quando = agora;
  e->uso = ++relogio;
  snprintf(p->id, sizeof p->id, "%s", id);
  snprintf(p->tl, sizeof p->tl, "%s", tl);
  p->ger = e->ger;
  p->nLinhas = le->letra.n;
  p->nCheias = nCheias;
  pthread_mutex_unlock(&trava);
  if (pthread_create(&t, NULL, fioTraduz, p) != 0) {
    free(p->junto); free(p->idx); free(p);
    pthread_mutex_lock(&trava);
    if ((e = tradAchar(id, tl)) && e->estado == TR_BUSCANDO) e->estado = TR_ERRO;
    pthread_mutex_unlock(&trava);
    return;
  }
  pthread_detach(t);
}

const char *lmletra_traducao(const char *id, const char *tl, int i) {
  TradEntrada *e;
  const char *s = NULL;
  if (!id || !id[0] || !tl || i < 0) return NULL;
  pthread_mutex_lock(&trava);
  e = tradAchar(id, tl);
  if (e && e->estado == TR_PRONTA && e->off && e->texto && i < e->n && e->off[i] >= 0) s = e->texto + e->off[i];
  pthread_mutex_unlock(&trava);
  return s;
}
