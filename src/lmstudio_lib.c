// Ver lmstudio_lib.h.
#include "radio.h"
#include "lmstudio_lib.h"
#include "dados.h"
#include "idioma.h"
#include "js.h"
#include "lmaddon.h"
#include "lmusica.h"
#include "perfis.h"
#include "rede.h"
#include <SDL2/SDL.h>
#include <ctype.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
// Os enderecos longos ficam fora de LmsFaixa: so as locais tem.
typedef struct { char url[1024], capa[512]; } LmsOnde;
static LmsFaixa faixasLoc[LMS_LIB_MAX];
static LmsOnde ondeLoc[LMS_LIB_MAX];
static int nLoc, estLoc = LT_PARADO, nUsbCache, nDispCache;
static Uint32 locQuando;
static unsigned locGen = 1;
static int locPend = 0;
static int permAudioCache = -1;
static Uint32 permAudioQuando;
static Uint32 rescanCheckQuando;

// Playlists compactas + tabela separada de faixas de playlist (nao polui faixasLoc!)
#define LMS_PL_TRACK_MAX 256
typedef struct {
  char nome[120];
  int  ini;
  int  nItens;
} StPlaylist;
static StPlaylist plsLoc[LMS_PL_LIST_MAX];
static int nPlsLoc;
static LmsFaixa faixasPl[LMS_PL_TRACK_MAX];
static LmsOnde ondePl[LMS_PL_TRACK_MAX];
static int nFaixasPl;

static LmsFaixa *faixasSrv;          // nSrv faixas; trocada inteira com a trava
static int nSrv, estSrv = LT_PARADO;
static Uint32 srvQuando;
static LmsServidorCfg srvCfg;
static unsigned srvGen = 1;
static unsigned srvDataGen = 1;
static int srvPend = 0;
static unsigned libGer = 1;

// Cache em RAM de URLs de capa por (id + srvGen/locGen — nunca libGer!),
// com salt aleatorio por requisicao e sem credenciais em LtItem/disco/LegaSync.
typedef struct {
  char id[24];
  unsigned gen;
  char url[640];
} StCapaCache;
#define ST_CAPA_CACHE_N 128
static StCapaCache capaCache[ST_CAPA_CACHE_N];
static int capaCachePos;

// Historico local exclusivo do Studio (apenas loc:/sub:, nunca vai para V1 nem LegaSync).
static LtItem histStudio[LMS_HIST_MAX];
static int nHistStudio;
static int histPerfil = -1;

static LmsOffsets offsets;
static int offsetsPerfil = -1, cfgPerfil = -1;

static void sanitizarLinha(const char *src, char *dst, size_t n) {
  size_t j = 0;
  if (!dst || n < 1) return;
  for (const char *s = src ? src : ""; *s && j + 1 < n; s++) {
    if (*s == '\r' || *s == '\n' || *s == '\t') continue;
    dst[j++] = *s;
  }
  dst[j] = 0;
}

// O sal das capas do servidor: um so por sessao. O endereco e a chave da textura;
// com um sal novo a cada vez a mesma capa baixava de novo.
static char capaSal[17];
static void limparCapaCache(void) {
  memset(capaCache, 0, sizeof capaCache);
  capaCachePos = 0; capaSal[0] = 0;
}

static void arquivoPerfil(const char *base, char *dst, size_t n) {
  int p = perfis_ativo();
  if (p < 1) p = 1;
  snprintf(dst, n, "%s-p%d.txt", base, p);
}

static void carregarOffsets(void) {
  int p = perfis_ativo();
  char nome[64], *txt;
  if (p < 1) p = 1;
  if (offsetsPerfil == p) return;
  offsetsPerfil = p;
  arquivoPerfil("legacymusic-lyrics-offset", nome, sizeof nome);
  txt = dados_ler(nome);
  lms_offsets_ler(txt, &offsets);
  free(txt);
}

static void carregarHistStudio(void) {
  int p = perfis_ativo();
  char nome[64], *txt;
  if (p < 1) p = 1;
  if (histPerfil == p) return;
  histPerfil = p;
  nHistStudio = 0;
  arquivoPerfil("legacymusic-studio-hist", nome, sizeof nome);
  txt = dados_ler(nome);
  if (txt) {
    char *l = txt;
    while (*l && nHistStudio < LMS_HIST_MAX) {
      char *fim = strchr(l, '\n');
      if (fim) *fim = 0;
      char *t1 = strchr(l, '\t');
      char *t2 = t1 ? strchr(t1 + 1, '\t') : NULL;
      char *t3 = t2 ? strchr(t2 + 1, '\t') : NULL;
      if (t1 && t2) {
        LtItem *it = &histStudio[nHistStudio];
        memset(it, 0, sizeof *it);
        *t1 = 0; *t2 = 0;
        if (t3) *t3 = 0;
        snprintf(it->id, sizeof it->id, "%s", l);
        snprintf(it->titulo, sizeof it->titulo, "%s", t1 + 1);
        snprintf(it->canal, sizeof it->canal, "%s", t2 + 1);
        if (t3) it->duracao = atoi(t3 + 1);
        if (it->id[0] && it->titulo[0]) nHistStudio++;
      }
      l = fim ? fim + 1 : l + strlen(l);
    }
    free(txt);
  }
}

static void salvarHistStudio(void) {
  char nome[64], *buf = malloc(LMS_HIST_MAX * 320);
  size_t pos = 0;
  if (!buf) return;
  buf[0] = 0;
  for (int i = 0; i < nHistStudio && pos + 300 < LMS_HIST_MAX * 320; i++) {
    char t[140], c[100];
    sanitizarLinha(histStudio[i].titulo, t, sizeof t);
    sanitizarLinha(histStudio[i].canal, c, sizeof c);
    pos += (size_t)snprintf(buf + pos, LMS_HIST_MAX * 320 - pos, "%s\t%s\t%s\t%ld\n",
                            histStudio[i].id, t, c, histStudio[i].duracao);
  }
  arquivoPerfil("legacymusic-studio-hist", nome, sizeof nome);
  dados_gravar(nome, buf);
  free(buf);
}

static void carregarSrvCfg(void) {
  int p = perfis_ativo();
  char nome[64], *txt;
  if (p < 1) p = 1;
  if (cfgPerfil == p) return;
  cfgPerfil = p;
  memset(&srvCfg, 0, sizeof srvCfg);
  nSrv = 0; estSrv = LT_PARADO; srvQuando = 0; srvPend = 0;
  srvGen++; srvDataGen++; libGer++;
  limparCapaCache();
  arquivoPerfil("legacymusic-server", nome, sizeof nome);
  txt = dados_ler(nome);
  if (txt) {
    char *l = txt;
    while (*l) {
      char *fim = strchr(l, '\n');
      if (fim) *fim = 0;
      size_t len = strlen(l);
      if (len > 0 && l[len - 1] == '\r') l[--len] = 0;
      if (!strncmp(l, "url\t", 4)) snprintf(srvCfg.url, sizeof srvCfg.url, "%s", l + 4);
      else if (!strncmp(l, "user\t", 5)) snprintf(srvCfg.usuario, sizeof srvCfg.usuario, "%s", l + 5);
      else if (!strncmp(l, "pass\t", 5)) snprintf(srvCfg.senha, sizeof srvCfg.senha, "%s", l + 5);
      else if (!strncmp(l, "name\t", 5)) snprintf(srvCfg.nome, sizeof srvCfg.nome, "%s", l + 5);
      l = fim ? fim + 1 : l + len;
    }
    free(txt);
  }
}

// A MESMA MUSICA NO SERVIDOR OU NO PENDRIVE (lmaddon.h, LmaCasa): titulo, artista e
// duracao batendo. A biblioteca ja esta na memoria; a primeira pergunta a manda ler.
static int casaTem(int tipo, char *nome, size_t n, int *faixas, int *carregando, int *erro) {
  int tem, est, q, ler = 0;
  static int pediu;
  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  if (tipo == LMT_SERVIDOR) {
    tem = srvCfg.url[0] && srvCfg.usuario[0]; est = estSrv; q = nSrv;
    if (n) snprintf(nome, n, "%s", srvCfg.nome[0] && strcmp(srvCfg.nome, "Meu servidor") ? srvCfg.nome : i18n("Meu servidor"));
    ler = tem && est == LT_PARADO;
  } else {
    est = estLoc; q = nLoc; tem = nLoc > 0;
    if (n) snprintf(nome, n, "%s", nUsbCache > 0 && !nDispCache ? i18n("Pendrive USB") : nUsbCache > 0 ? i18n("USB e este aparelho") : i18n("Este aparelho"));
    ler = est == LT_PARADO && !pediu;
    if (ler) pediu = 1;
  }
  pthread_mutex_unlock(&trava);
  if (faixas) *faixas = q;
  if (carregando) *carregando = est == LT_CARREGANDO && !q;
  if (erro) *erro = est == LT_ERRO;
  if (ler && tipo == LMT_SERVIDOR) lmstudio_lib_atualizar_servidor(0);
  // Sem permissao nada e pedido aqui: quem pede e a pessoa, em Adicionar uma fonte.
  else if (ler && lmstudio_lib_permissao_audio()) lmstudio_lib_escanear_local(0);
  return tem;
}
static int casaAchar(int tipo, const char *tit, const char *art, long dur, LmaToca *r, char *selo, size_t nSelo) {
  const LmsFaixa *v;
  int n, m = -1, melhor = 0;
  char id[24] = "";
  if (!tit || !tit[0] || !art || !art[0] || dur <= 0) return 0;
  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  v = tipo == LMT_SERVIDOR ? faixasSrv : faixasLoc; n = tipo == LMT_SERVIDOR ? nSrv : nLoc;
  for (int i = 0; i < n; i++) {
    int k;
    if (v[i].ehCue || labs((long)v[i].duracao - dur) > 12) continue;   // o resto lma_casar decide
    k = lma_casar(tit, art, dur, v[i].titulo, v[i].artista, v[i].duracao);
    if (k > melhor || (k && k == melhor && m >= 0 && v[i].bits > v[m].bits)) { melhor = k; m = i; }
  }
  if (m >= 0) {
    snprintf(id, sizeof id, "%s", v[m].id);
    if (nSelo) lms_badge_qualidade(v[m].codec, v[m].bits, v[m].hz, v[m].kbps, 0, 0, selo, nSelo);
  }
  pthread_mutex_unlock(&trava);
  if (!id[0] || !r) return id[0] != 0;
  return lmstudio_lib_resolver(id, r->url, sizeof r->url, r->codec, sizeof r->codec, &r->bits, &r->hz, &r->kbps, NULL, 0, NULL, NULL);
}

void lmstudio_lib_iniciar(void) {
  static const LmaCasa CASA = { casaTem, casaAchar };
  static int posta;
  if (!posta) { posta = 1; lmaddon_definir_casa(&CASA); }
  lmus_definir_resolvedor_externo(lmstudio_lib_resolver);
  lmus_definir_hist_externo(lmstudio_lib_hist_registrar);
  pthread_mutex_lock(&trava);
  carregarOffsets();
  carregarSrvCfg();
  carregarHistStudio();
  pthread_mutex_unlock(&trava);
}

int lmstudio_lib_permissao_audio(void) {
#ifdef NV_ANDROID
  Uint32 agora = SDL_GetTicks();
  if (permAudioCache >= 0 && agora - permAudioQuando < 1000u) return permAudioCache;
  char *r = lmus_kotlin("permissaoAudio", "");
  int ok = (r && strstr(r, "\"ok\":true")) ? 1 : 0;
  free(r);
  permAudioCache = ok;
  permAudioQuando = agora;
  return ok;
#else
  return 1;
#endif
}

void lmstudio_lib_pedir_permissao_audio(void) {
#ifdef NV_ANDROID
  char *r = lmus_kotlin("pedirPermissaoAudio", "");
  free(r);
  permAudioCache = -1;
#endif
}

void lmstudio_lib_escolher_pasta_usb(void) {
#ifdef NV_ANDROID
  char *r = lmus_kotlin("escolherPastaAudio", "");
  free(r);
#endif
}

int lmstudio_lib_consumir_rescan(void) {
#ifdef NV_ANDROID
  Uint32 agora = SDL_GetTicks();
  if (agora - rescanCheckQuando < 500u) return 0;
  rescanCheckQuando = agora;
  char *r = lmus_kotlin("consumirRescanLocal", "");
  int sim = (r && strstr(r, "\"sim\":true")) ? 1 : 0;
  free(r);
  if (sim) permAudioCache = -1;
  return sim;
#else
  return 0;
#endif
}

static void baseLower(const char *path, char *dst, size_t n) {
  const char *s = path ? path : "";
  const char *b = s;
  size_t j = 0;
  for (const char *p = s; *p; p++) if (*p == '/' || *p == '\\') b = p + 1;
  for (; *b && j + 1 < n; b++) dst[j++] = (char)tolower((unsigned char)*b);
  dst[j] = 0;
}

static void stemLower(const char *base, char *dst, size_t n) {
  const char *dot = strrchr(base, '.');
  size_t len = dot ? (size_t)(dot - base) : strlen(base);
  if (len + 1 > n) len = n - 1;
  memcpy(dst, base, len);
  dst[len] = 0;
}

// Tabela hash O(1) para arquivosGlobais (evita re-varrer JSON por entrada de playlist)
#define GLOB_MAP_N 1024
typedef struct {
  const char *k; size_t kl;
  const char *v; size_t vl;
} GlobSlot;

static unsigned fnv1a(const char *s, size_t n) {
  unsigned h = 2166136261u;
  for (size_t i = 0; i < n; i++) { h ^= (unsigned char)s[i]; h *= 16777619u; }
  return h;
}

static void globMapConstruir(const char *obj, const char *fim, GlobSlot *tab) {
  memset(tab, 0, sizeof(GlobSlot) * GLOB_MAP_N);
  if (!obj || !fim || *obj != '{') return;
  const char *p = obj + 1;
  while (p < fim) {
    while (p < fim && (*p == ' ' || *p == '\t' || *p == '\n' || *p == '\r' || *p == ',')) p++;
    if (p >= fim || *p != '"') break;
    const char *kIni = ++p;
    while (p < fim && *p != '"') { if (*p == '\\' && p + 1 < fim) p++; p++; }
    size_t kl = (size_t)(p - kIni);
    if (p < fim) p++;
    while (p < fim && *p != ':') p++;
    if (p < fim) p++;
    while (p < fim && (*p == ' ' || *p == '\t')) p++;
    if (p >= fim || *p != '"') break;
    const char *vIni = ++p;
    while (p < fim && *p != '"') { if (*p == '\\' && p + 1 < fim) p++; p++; }
    size_t vl = (size_t)(p - vIni);
    if (p < fim) p++;
    if (kl > 0 && vl > 0) {
      unsigned h = fnv1a(kIni, kl) & (GLOB_MAP_N - 1);
      for (int probe = 0; probe < GLOB_MAP_N; probe++) {
        unsigned idx = (h + (unsigned)probe) & (GLOB_MAP_N - 1);
        if (!tab[idx].k) { tab[idx].k = kIni; tab[idx].kl = kl; tab[idx].v = vIni; tab[idx].vl = vl; break; }
      }
    }
  }
}

static int globMapBuscar(const GlobSlot *tab, const char *key, char *dst, size_t n) {
  if (!tab || !key || !key[0] || !dst || n < 1) return 0;
  size_t kl = strlen(key);
  unsigned h = fnv1a(key, kl) & (GLOB_MAP_N - 1);
  for (int probe = 0; probe < GLOB_MAP_N; probe++) {
    unsigned idx = (h + (unsigned)probe) & (GLOB_MAP_N - 1);
    if (!tab[idx].k) return 0;
    if (tab[idx].kl == kl && !memcmp(tab[idx].k, key, kl)) {
      size_t j = 0;
      for (size_t i = 0; i < tab[idx].vl && j + 1 < n; i++) {
        if (tab[idx].v[i] == '\\' && i + 1 < tab[idx].vl && tab[idx].v[i + 1] == '/') i++;
        dst[j++] = tab[idx].v[i];
      }
      dst[j] = 0;
      return 1;
    }
  }
  return 0;
}

static void *fioLocal(void *arg) {
  (void)arg;
  printf("[studio] varredura local: pedindo ao Android\n");
  fflush(stdout);
  char *json = lmus_kotlin("bibliotecaLocal", "");
  printf("[studio] varredura local: resposta %s (%d bytes)\n", json ? "ok" : "vazia", json ? (int)strlen(json) : 0);
  fflush(stdout);
  LmsFaixa *buf = calloc(LMS_LIB_MAX, sizeof *buf);
  StPlaylist *plBuf = calloc(LMS_PL_LIST_MAX, sizeof *plBuf);
  LmsFaixa *plFxBuf = calloc(LMS_PL_TRACK_MAX, sizeof *plFxBuf);
  LmsOnde *onde = calloc(LMS_LIB_MAX, sizeof *onde), *plOnde = calloc(LMS_PL_TRACK_MAX, sizeof *plOnde);
  GlobSlot *globTab = calloc(GLOB_MAP_N, sizeof *globTab);
  int n = 0, nPl = 0, nPlFx = 0, u = 0, d = 0, reExec = 0;

  if (json && buf && onde) {
    const char *globObj = js_valor_raiz_em(json, NULL, "arquivosGlobais");
    const char *globFim = (globObj && *globObj == '{') ? js_fim(globObj) : NULL;
    if (globTab) globMapConstruir(globObj, globFim, globTab);

    const char *p = js_array(json, NULL, "itens");
    while (p && n < LMS_LIB_MAX) {
      const char *f = js_fim(p);
      char orig[16] = "", rawId[96] = "";
      if (!f || *p != '{') break;
      LmsFaixa *x = &buf[n];
      js_texto(p, f, "id", rawId, sizeof rawId);
      if (strlen(rawId) < sizeof x->id) snprintf(x->id, sizeof x->id, "%s", rawId);
      else lms_id_curto("loc:", rawId, x->id, sizeof x->id);
      js_texto(p, f, "url", onde[n].url, sizeof onde[n].url);
      js_texto(p, f, "capa", onde[n].capa, sizeof onde[n].capa);
      js_texto(p, f, "titulo", x->titulo, sizeof x->titulo);
      js_texto(p, f, "artista", x->artista, sizeof x->artista);
      js_texto(p, f, "album", x->album, sizeof x->album);
      js_texto(p, f, "codec", x->codec, sizeof x->codec);
      js_texto(p, f, "pasta", x->pasta, sizeof x->pasta);
      js_texto(p, f, "origem", orig, sizeof orig);
      x->duracao = (int)js_num(p, f, "duracao", 0);
      x->bits = (int)js_num(p, f, "bits", 0);
      x->hz = (int)js_num(p, f, "hz", 0);
      x->kbps = (int)js_num(p, f, "kbps", 0);
      x->canais = 2;
      x->origem = !strcmp(orig, "usb") ? LMS_FONT_USB : LMS_FONT_DISP;
      if (x->id[0] && onde[n].url[0]) {
        if (x->origem == LMS_FONT_USB) u++; else d++;
        n++;
      }
      p = js_prox(f);
    }

    // Folhas .cue: casa pelo nome exato do FILE, ou pelo mesmo stem com outra extensao (ex.: .wav -> .flac).
    // Nunca monta file:// com docId SAF invalido!
    p = js_array(json, NULL, "cues");
    while (p && n < LMS_LIB_MAX) {
      const char *f = js_fim(p);
      char dir[256] = "", nome[120] = "", orig[16] = "", capa[512] = "";
      char *cueTxt = malloc(16384);
      if (!f || *p != '{' || !cueTxt) { free(cueTxt); break; }
      cueTxt[0] = 0;
      js_texto(p, f, "dir", dir, sizeof dir);
      js_texto(p, f, "nome", nome, sizeof nome);
      js_texto(p, f, "origem", orig, sizeof orig);
      js_texto(p, f, "capa", capa, sizeof capa);
      js_texto_linhas(p, f, "cue", cueTxt, 16384);
      const char *safV = js_valor_raiz_em(p, f, "saf");
      int ehSaf = (safV && *safV == 't');
      const char *arqObj = js_valor_raiz_em(p, f, "arquivos");
      const char *arqFim = (arqObj && *arqObj == '{') ? js_fim(arqObj) : NULL;
      if (cueTxt[0]) {
        LmsCueFaixa cf[LMS_CUE_MAX];
        char alb[140] = "", art[120] = "";
        int nc = lms_cue_parse(cueTxt, alb, sizeof alb, art, sizeof art, cf, LMS_CUE_MAX);
        int ehUsb = !strcmp(orig, "usb");
        for (int k = 0; k < nc && n < LMS_LIB_MAX; k++) {
          char chave[384], bLow[260], stKey[270], uriMatch[1024] = "";
          baseLower(cf[k].arquivo, bLow, sizeof bLow);
          if (arqObj && arqFim && bLow[0]) {
            js_texto(arqObj, arqFim, bLow, uriMatch, sizeof uriMatch);
            if (!uriMatch[0]) {
              char st[260]; stemLower(bLow, st, sizeof st);
              snprintf(stKey, sizeof stKey, "stem:%s", st);
              js_texto(arqObj, arqFim, stKey, uriMatch, sizeof uriMatch);
            }
          }
          if (!uriMatch[0]) {
            if (ehSaf) continue; // nunca monta file:// com docId SAF
            lms_file_uri(dir, cf[k].arquivo, uriMatch, sizeof uriMatch);
          }
          LmsFaixa *x = &buf[n];
          memset(x, 0, sizeof *x);
          snprintf(chave, sizeof chave, "%s/%s#%d", dir, cf[k].arquivo, cf[k].num);
          lms_id_curto("loc:", chave, x->id, sizeof x->id);
          snprintf(onde[n].url, sizeof onde[n].url, "%s", uriMatch);
          snprintf(onde[n].capa, sizeof onde[n].capa, "%s", capa);
          snprintf(x->titulo, sizeof x->titulo, "%s", cf[k].titulo[0] ? cf[k].titulo : nome);
          snprintf(x->artista, sizeof x->artista, "%s", cf[k].artista[0] ? cf[k].artista : art);
          snprintf(x->album, sizeof x->album, "%s", alb[0] ? alb : nome);
          snprintf(x->pasta, sizeof x->pasta, "%s", dir);
          snprintf(x->codec, sizeof x->codec, "CUE");
          x->duracao = (int)cf[k].duracaoSeg;
          x->duracaoSeg = cf[k].duracaoSeg;
          x->bits = 16; x->hz = 44100; x->canais = 2;
          x->origem = ehUsb ? LMS_FONT_USB : LMS_FONT_DISP;
          x->ehCue = 1;
          x->inicioSeg = cf[k].inicioSeg;
          if (ehUsb) u++; else d++;
          n++;
        }
      }
      free(cueTxt);
      p = js_prox(f);
    }

    // Playlists (.m3u/.m3u8/.pls): resolvidas para URIs reais em tabela separada faixasPl[]
    if (plBuf && plFxBuf && plOnde) {
      LmsPlItem *tmpIt = calloc(48, sizeof *tmpIt);
      p = js_array(json, NULL, "playlists");
      while (p && tmpIt && nPl < LMS_PL_LIST_MAX && nPlFx < LMS_PL_TRACK_MAX) {
        const char *f = js_fim(p);
        char *cont = malloc(32768);
        char nome[120] = "", dir[256] = "";
        if (!f || *p != '{' || !cont) { free(cont); break; }
        cont[0] = 0;
        js_texto(p, f, "nome", nome, sizeof nome);
        js_texto(p, f, "dir", dir, sizeof dir);
        js_texto_linhas(p, f, "conteudo", cont, 32768);
        const char *safV = js_valor_raiz_em(p, f, "saf");
        int ehSaf = (safV && *safV == 't');
        const char *arqObj = js_valor_raiz_em(p, f, "arquivos");
        const char *arqFim = (arqObj && *arqObj == '{') ? js_fim(arqObj) : NULL;
        if (cont[0]) {
          int m = lms_playlist_parse(cont, tmpIt, 48);
          int ini = nPlFx;
          for (int k = 0; k < m && nPlFx < LMS_PL_TRACK_MAX; k++) {
            char bLow[260], uriMatch[1024] = "";
            baseLower(tmpIt[k].caminho, bLow, sizeof bLow);
            if (!strncmp(tmpIt[k].caminho, "http://", 7) || !strncmp(tmpIt[k].caminho, "https://", 8) ||
                !strncmp(tmpIt[k].caminho, "content://", 10)) {
              snprintf(uriMatch, sizeof uriMatch, "%s", tmpIt[k].caminho);
            } else {
              if (arqObj && arqFim && bLow[0]) js_texto(arqObj, arqFim, bLow, uriMatch, sizeof uriMatch);
              if (!uriMatch[0] && globTab && bLow[0]) globMapBuscar(globTab, bLow, uriMatch, sizeof uriMatch);
              if (!uriMatch[0] && !ehSaf && tmpIt[k].caminho[0]) lms_file_uri(dir, tmpIt[k].caminho, uriMatch, sizeof uriMatch);
            }
            if (!uriMatch[0]) continue;
            LmsFaixa *x = &plFxBuf[nPlFx];
            memset(x, 0, sizeof *x);
            lms_id_curto("loc:", uriMatch, x->id, sizeof x->id);
            snprintf(plOnde[nPlFx].url, sizeof plOnde[nPlFx].url, "%s", uriMatch);
            snprintf(x->titulo, sizeof x->titulo, "%s", tmpIt[k].titulo[0] ? tmpIt[k].titulo : bLow);
            snprintf(x->album, sizeof x->album, "%s", nome);
            snprintf(x->codec, sizeof x->codec, "AUDIO");
            x->duracao = tmpIt[k].duracao;
            x->origem = LMS_FONT_DISP;
            nPlFx++;
          }
          if (nPlFx > ini) {
            snprintf(plBuf[nPl].nome, sizeof plBuf[0].nome, "%s", nome);
            plBuf[nPl].ini = ini;
            plBuf[nPl].nItens = nPlFx - ini;
            nPl++;
          }
        }
        free(cont);
        p = js_prox(f);
      }
      free(tmpIt);
    }
  }
  printf("[studio] biblioteca local: %d faixa(s) (%d aparelho, %d usb), %d playlist(s)%s\n",
         n, d, u, nPl, json ? "" : ", sem resposta");
  fflush(stdout);

  pthread_mutex_lock(&trava);
  if (buf && onde) { memcpy(faixasLoc, buf, sizeof(LmsFaixa) * (size_t)n); memcpy(ondeLoc, onde, sizeof(LmsOnde) * (size_t)n); nLoc = n; }
  if (plBuf && plFxBuf && plOnde) {
    memcpy(ondePl, plOnde, sizeof(LmsOnde) * (size_t)nPlFx);
    memcpy(plsLoc, plBuf, sizeof(StPlaylist) * (size_t)nPl); nPlsLoc = nPl;
    memcpy(faixasPl, plFxBuf, sizeof(LmsFaixa) * (size_t)nPlFx); nFaixasPl = nPlFx;
  }
  nUsbCache = u; nDispCache = d;
  estLoc = LT_PRONTO;
  locQuando = SDL_GetTicks();
  locGen++;
  libGer++;
  if (locPend) { reExec = 1; locPend = 0; estLoc = LT_CARREGANDO; }
  pthread_mutex_unlock(&trava);
  free(globTab); free(plFxBuf); free(plBuf); free(buf); free(onde); free(plOnde); free(json);
  if (reExec) {
    pthread_t t;
    if (pthread_create(&t, NULL, fioLocal, NULL) == 0) pthread_detach(t);
    else { pthread_mutex_lock(&trava); estLoc = LT_PRONTO; pthread_mutex_unlock(&trava); }
  }
  return NULL;
}

void lmstudio_lib_escanear_local(int forcar) {
  pthread_t t;
  Uint32 agora = SDL_GetTicks();
  pthread_mutex_lock(&trava);
  printf("[studio] escanear local: forcar=%d estado=%d\n", forcar, estLoc);
  fflush(stdout);
  if (estLoc == LT_CARREGANDO) {
    if (forcar) locPend = 1;
    pthread_mutex_unlock(&trava);
    return;
  }
  if (!forcar && estLoc == LT_PRONTO && agora - locQuando < 5u * 60u * 1000u) {
    pthread_mutex_unlock(&trava);
    return;
  }
  estLoc = LT_CARREGANDO;
  locPend = 0;
  pthread_mutex_unlock(&trava);
  if (pthread_create(&t, NULL, fioLocal, NULL) == 0) pthread_detach(t);
  else { pthread_mutex_lock(&trava); estLoc = LT_PRONTO; pthread_mutex_unlock(&trava); }
}

// --- a biblioteca inteira do servidor ---------------------------------------------
#define SRV_PAG 500
static unsigned hashId(const char *s) {
  unsigned h = 2166136261u;
  for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
  return h ? h : 1u;
}
static int srvValeAinda(unsigned gen) {
  int r;
  pthread_mutex_lock(&trava); r = gen == srvGen; pthread_mutex_unlock(&trava);
  return r;
}
// Um pedido, com uma segunda tentativa. O endereco leva a conta: nunca no log.
// `mudo` conta os seguidos sem resposta: depois do primeiro, uma tentativa so.
#define SRV_MUDO 3
static char *srvPedir(const LmsServidorCfg *c, const char *metodo, const char *extra, int *mudo) {
  char url[640], *r = NULL;
  for (int i = *mudo ? 1 : 0; i < 2 && !r; i++)
    if (lms_subsonic_url(c->url, c->usuario, c->senha, NULL, metodo, extra, url, sizeof url)) r = rede_baixar(url, 20);
  *mudo = r ? 0 : *mudo + 1;
  return r;
}
static void srvFaixa(LmsFaixa *x, const LmsSubFaixa *s, const LmsSubAlbum *al, int ordem) {
  memset(x, 0, sizeof *x);
  lms_id_curto("sub:", s->id, x->id, sizeof x->id);
  snprintf(x->remotoId, sizeof x->remotoId, "%s", s->id);
  snprintf(x->capaId, sizeof x->capaId, "%s", s->capaId[0] ? s->capaId : al ? al->capaId : "");
  snprintf(x->titulo, sizeof x->titulo, "%s", s->titulo);
  snprintf(x->artista, sizeof x->artista, "%s", s->artista[0] ? s->artista : al ? al->artista : "");
  snprintf(x->album, sizeof x->album, "%s", s->album[0] ? s->album : al ? al->nome : "");
  snprintf(x->codec, sizeof x->codec, "%s", s->sufixo[0] ? s->sufixo : "FLAC");
  x->duracao = s->duracao; x->bits = s->bits; x->hz = s->hz; x->kbps = s->kbps;
  x->canais = s->canais > 0 ? s->canais : 2;
  x->origem = LMS_FONT_SERV;
  if (al || s->albumId[0]) x->albumH = hashId(al ? al->id : s->albumId);
  x->posAlb = 0x7FFFFFFF;
  x->posFx = s->faixa > 0 ? (s->disco > 0 ? s->disco : 1) * 10000 + s->faixa : ordem;
}
static int cmpSrv(const void *a, const void *b) {
  const LmsFaixa *x = a, *y = b;
  if (x->posAlb != y->posAlb) return x->posAlb < y->posAlb ? -1 : 1;
  if (x->albumH != y->albumH) return x->albumH < y->albumH ? -1 : 1;
  if (x->posFx != y->posFx) return x->posFx < y->posFx ? -1 : 1;
  return strcmp(x->id, y->id);
}
// Poe uma COPIA do que ja chegou na tela (a leitura album a album demora).
static void srvParcial(const LmsFaixa *v, int n, unsigned gen) {
  LmsFaixa *c = n > 0 ? malloc(sizeof *c * (size_t)n) : NULL;
  if (!c) return;
  memcpy(c, v, sizeof *c * (size_t)n);
  pthread_mutex_lock(&trava);
  if (gen == srvGen && n > nSrv) { LmsFaixa *t = faixasSrv; faixasSrv = c; c = t; nSrv = n; srvDataGen++; libGer++; }
  pthread_mutex_unlock(&trava);
  free(c);
}
// Todas as faixas, ate LMS_SRV_MAX. O caminho curto e a busca vazia (search3),
// que devolve tudo em paginas (ate uma vazia: ha servidor que da menos de 500 por
// vez); o servidor que nao a aceita e lido album a album. Tambem o que tem mais
// do que cabe: a busca vazia nao da os mais novos primeiro, e eram eles que
// faltavam. O que veio ate uma falha vale; `corte` = a rede parou no meio.
// `v` tem LMS_SRV_MAX lugares.
static int srvTudo(const LmsServidorCfg *c, unsigned gen, LmsFaixa *v, int *corte) {
  static const char *const VAZIA[2] = { "", "%22%22" };
  LmsSubFaixa *sf = malloc(sizeof *sf * SRV_PAG);
  LmsSubAlbum *al = malloc(sizeof *al * SRV_PAG);
  char extra[160], ultimo[64], *r;
  int n = 0, nAlb = 0, mudo = 0;
  *corte = 0;
  if (!sf || !al) { free(sf); free(al); return 0; }
  for (int q = 0; q < 2 && !n; q++) {
    ultimo[0] = 0;
    for (int pos = 0, k; n < LMS_SRV_MAX && srvValeAinda(gen); pos += k) {
      snprintf(extra, sizeof extra, "query=%s&artistCount=0&albumCount=0&songCount=%d&songOffset=%d", VAZIA[q], SRV_PAG, pos);
      if (!(r = srvPedir(c, "search3", extra, &mudo))) { if (n) *corte = 1; break; }
      k = lms_subsonic_parse_faixas(r, sf, SRV_PAG);
      free(r);
      // Um servidor que ignora songOffset manda a mesma pagina de novo.
      if (!k || !strcmp(sf[0].id, ultimo)) break;
      snprintf(ultimo, sizeof ultimo, "%s", sf[0].id);
      for (int i = 0; i < k && n < LMS_SRV_MAX; i++, n++) srvFaixa(&v[n], &sf[i], NULL, n);
    }
  }
  // Os albuns, do mais novo para o mais antigo: a ordem da tela (e, sem a busca
  // vazia ou com ela cheia, de onde vem as faixas).
  { int porAlbum = !n || n >= LMS_SRV_MAX, parou = 0;
    ultimo[0] = 0;
    for (int pos = 0, k; srvValeAinda(gen) && !parou && (!porAlbum || !pos || n < LMS_SRV_MAX); pos += k) {
      snprintf(extra, sizeof extra, "type=newest&size=%d&offset=%d", SRV_PAG, pos);
      if (!(r = srvPedir(c, "getAlbumList2", extra, &mudo))) { *corte = 1; break; }
      k = lms_subsonic_parse_albuns(r, al, SRV_PAG);
      free(r);
      if (!k || !strcmp(al[0].id, ultimo)) break;
      snprintf(ultimo, sizeof ultimo, "%s", al[0].id);
      // A lista existe: ela vai tomar o lugar do que a busca deu. Ate acabar (sao
      // muitos pedidos), e se a rede cair no meio, vale o da busca.
      if (porAlbum && !pos) { qsort(v, (size_t)n, sizeof *v, cmpSrv); srvParcial(v, n, gen); n = 0; }
      for (int i = 0; i < k; i++, nAlb++) {
        unsigned h = hashId(al[i].id);
        if (!porAlbum) { for (int j = 0; j < n; j++) if (v[j].albumH == h && v[j].posAlb == 0x7FFFFFFF) v[j].posAlb = nAlb; continue; }
        if (n >= LMS_SRV_MAX || !srvValeAinda(gen)) break;
        { char idEnc[128];
          int m;
          lms_url_enc(al[i].id, idEnc, sizeof idEnc);
          snprintf(extra, sizeof extra, "id=%s", idEnc);
          // Um album que falha so falta; a rede que caiu para a leitura (cada um
          // dos que faltam esperaria o prazo inteiro).
          if (!(r = srvPedir(c, "getAlbum", extra, &mudo))) { if (mudo >= SRV_MUDO) { *corte = parou = 1; break; } continue; }
          m = lms_subsonic_parse_faixas(r, sf, SRV_PAG);
          free(r);
          for (int j = 0; j < m && n < LMS_SRV_MAX; j++, n++) { srvFaixa(&v[n], &sf[j], &al[i], j); v[n].posAlb = nAlb; } }
        if (nAlb % 16 == 15) srvParcial(v, n, gen);
      }
    } }
  if (!n && mudo) *corte = 1;
  qsort(v, (size_t)n, sizeof *v, cmpSrv);
  printf("[studio] servidor: %d faixa(s), %d album(ns)%s%s\n", n, nAlb, n >= LMS_SRV_MAX ? " (no limite)" : "", *corte ? " (a rede parou no meio)" : "");
  fflush(stdout);
  free(sf); free(al);
  return n;
}

static void *fioServidor(void *arg) {
  unsigned minhaGen = (unsigned)(uintptr_t)arg;
  LmsServidorCfg c;
  char url[640], *resp = NULL;
  LmsFaixa *buf = malloc(sizeof *buf * LMS_SRV_MAX);   // o sistema so entrega as paginas usadas
  int n = 0, ok = 0, reExec = 0, corte = 0;
  unsigned proxGen = 0;

  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  if (minhaGen != srvGen) {
    if (srvPend) { reExec = 1; srvPend = 0; proxGen = srvGen; estSrv = LT_CARREGANDO; }
    pthread_mutex_unlock(&trava);
    free(buf);
    if (reExec) {
      pthread_t t;
      if (pthread_create(&t, NULL, fioServidor, (void *)(uintptr_t)proxGen) == 0) pthread_detach(t);
      else { pthread_mutex_lock(&trava); estSrv = LT_ERRO; pthread_mutex_unlock(&trava); }
    }
    return NULL;
  }
  c = srvCfg;
  pthread_mutex_unlock(&trava);

  if (!c.url[0] || !c.usuario[0] || !buf) {
    free(buf);
    pthread_mutex_lock(&trava);
    if (minhaGen == srvGen) { estSrv = LT_PARADO; srvCfg.conectado = 0; nSrv = 0; libGer++; }
    if (srvPend) { reExec = 1; srvPend = 0; proxGen = srvGen; estSrv = LT_CARREGANDO; }
    pthread_mutex_unlock(&trava);
    if (reExec) {
      pthread_t t;
      if (pthread_create(&t, NULL, fioServidor, (void *)(uintptr_t)proxGen) == 0) pthread_detach(t);
      else { pthread_mutex_lock(&trava); estSrv = LT_ERRO; pthread_mutex_unlock(&trava); }
    }
    return NULL;
  }

  if (lms_subsonic_url(c.url, c.usuario, c.senha, NULL, "ping", NULL, url, sizeof url)) {
    resp = rede_baixar(url, 8);
    ok = lms_subsonic_ping_ok(resp);
    free(resp);
  }
  if (!ok) {
    free(buf);
    pthread_mutex_lock(&trava);
    if (minhaGen == srvGen) {
      estSrv = LT_ERRO; srvCfg.conectado = 0;
      snprintf(srvCfg.erro, sizeof srvCfg.erro, "Falha ao conectar ao servidor");
      libGer++;
    }
    if (srvPend) { reExec = 1; srvPend = 0; proxGen = srvGen; estSrv = LT_CARREGANDO; }
    pthread_mutex_unlock(&trava);
    if (reExec) {
      pthread_t t;
      if (pthread_create(&t, NULL, fioServidor, (void *)(uintptr_t)proxGen) == 0) pthread_detach(t);
      else { pthread_mutex_lock(&trava); estSrv = LT_ERRO; pthread_mutex_unlock(&trava); }
    }
    return NULL;
  }

  n = srvTudo(&c, minhaGen, buf, &corte);
  if (n > 0 && n < LMS_SRV_MAX) { LmsFaixa *menor = realloc(buf, sizeof *buf * (size_t)n); if (menor) buf = menor; }

  pthread_mutex_lock(&trava);
  if (minhaGen == srvGen) {
    // A rede parou no meio: fica a biblioteca que ja havia, se era maior, e a
    // proxima abertura (um minuto depois) le de novo.
    if (!corte || n > nSrv) {
      LmsFaixa *velha = faixasSrv;
      faixasSrv = buf; buf = velha;                  // a antiga e solta la embaixo
      nSrv = n;
      srvDataGen++;
    }
    srvCfg.conectado = nSrv || !corte;
    estSrv = srvCfg.conectado ? LT_PRONTO : LT_ERRO;
    snprintf(srvCfg.erro, sizeof srvCfg.erro, "%s", srvCfg.conectado ? "" : "Falha ao conectar ao servidor");
    srvQuando = SDL_GetTicks() - (corte ? 9u * 60u * 1000u : 0u);
    libGer++;
  }
  if (srvPend) { reExec = 1; srvPend = 0; proxGen = srvGen; estSrv = LT_CARREGANDO; }
  pthread_mutex_unlock(&trava);
  free(buf);
  if (reExec) {
    pthread_t t;
    if (pthread_create(&t, NULL, fioServidor, (void *)(uintptr_t)proxGen) == 0) pthread_detach(t);
    else { pthread_mutex_lock(&trava); estSrv = LT_ERRO; pthread_mutex_unlock(&trava); }
  }
  return NULL;
}

void lmstudio_lib_atualizar_servidor(int forcar) {
  pthread_t t;
  Uint32 agora = SDL_GetTicks();
  unsigned gen;
  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  if (!srvCfg.url[0] || !srvCfg.usuario[0]) {
    estSrv = LT_PARADO; srvCfg.conectado = 0; nSrv = 0; srvPend = 0; libGer++;
    pthread_mutex_unlock(&trava);
    return;
  }
  if (estSrv == LT_CARREGANDO) {
    if (forcar) srvPend = 1;
    pthread_mutex_unlock(&trava);
    return;
  }
  if (!forcar && estSrv == LT_PRONTO && agora - srvQuando < 10u * 60u * 1000u) {
    pthread_mutex_unlock(&trava);
    return;
  }
  estSrv = LT_CARREGANDO;
  srvPend = 0;
  gen = srvGen;
  pthread_mutex_unlock(&trava);
  if (pthread_create(&t, NULL, fioServidor, (void *)(uintptr_t)gen) == 0) pthread_detach(t);
  else { pthread_mutex_lock(&trava); estSrv = LT_ERRO; pthread_mutex_unlock(&trava); }
}

int lmstudio_lib_estado_local(void) { int r; pthread_mutex_lock(&trava); r = estLoc; pthread_mutex_unlock(&trava); return r; }
int lmstudio_lib_estado_servidor(void) {
  int r;
  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  r = estSrv;
  pthread_mutex_unlock(&trava);
  return r;
}
unsigned lmstudio_lib_geracao(void) {
  unsigned g;
  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  carregarHistStudio();
  g = libGer;
  pthread_mutex_unlock(&trava);
  return g;
}

int lmstudio_lib_contagens(int *nTotal, int *nUsb, int *nDisp, int *nServ) {
  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  if (nUsb) *nUsb = nUsbCache;
  if (nDisp) *nDisp = nDispCache;
  if (nServ) *nServ = nSrv;
  if (nTotal) *nTotal = nLoc + nSrv;
  int t = nLoc + nSrv;
  pthread_mutex_unlock(&trava);
  return t;
}

static int ehHiRes(const LmsFaixa *f) {
  return !strcasecmp(f->codec, "FLAC") || !strcasecmp(f->codec, "ALAC") || !strcasecmp(f->codec, "AIFF") ||
         !strcasecmp(f->codec, "WAV") || !strcasecmp(f->codec, "CUE") || f->bits >= 24;
}

int lmstudio_lib_faixas(int fonte, int soHiRes, LmsFaixa *out, int max) {
  int n = 0;
  if (!out || max < 1) return 0;
  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  if (fonte == LMS_FONT_TODAS || fonte == LMS_FONT_USB || fonte == LMS_FONT_DISP) {
    for (int i = 0; i < nLoc && n < max; i++) {
      if (fonte != LMS_FONT_TODAS && faixasLoc[i].origem != fonte) continue;
      if (soHiRes && !ehHiRes(&faixasLoc[i])) continue;
      out[n++] = faixasLoc[i];
    }
  }
  if (fonte == LMS_FONT_TODAS || fonte == LMS_FONT_SERV) {
    for (int i = 0; i < nSrv && n < max; i++) {
      if (soHiRes && !ehHiRes(&faixasSrv[i])) continue;
      out[n++] = faixasSrv[i];
    }
  }
  pthread_mutex_unlock(&trava);
  return n;
}

int lmstudio_lib_playlists(LmsPlaylistMeta *out, int max) {
  int n = 0;
  if (!out || max < 1) return 0;
  pthread_mutex_lock(&trava);
  n = nPlsLoc < max ? nPlsLoc : max;
  for (int i = 0; i < n; i++) {
    snprintf(out[i].nome, sizeof out[i].nome, "%s", plsLoc[i].nome);
    out[i].nItens = plsLoc[i].nItens;
  }
  pthread_mutex_unlock(&trava);
  return n;
}

int lmstudio_lib_playlist_tocar(int plIdx, LtItem *out, int max) {
  int n = 0;
  if (!out || max < 1) return 0;
  pthread_mutex_lock(&trava);
  if (plIdx >= 0 && plIdx < nPlsLoc) {
    int ini = plsLoc[plIdx].ini, cnt = plsLoc[plIdx].nItens;
    for (int i = 0; i < cnt && ini + i < nFaixasPl && n < max; i++) {
      lmstudio_lib_para_ltitem(&faixasPl[ini + i], &out[n++]);
    }
  }
  pthread_mutex_unlock(&trava);
  return n;
}

int lmstudio_lib_para_ltitem(const LmsFaixa *f, LtItem *dst) {
  if (!f || !dst) return 0;
  memset(dst, 0, sizeof *dst);
  snprintf(dst->id, sizeof dst->id, "%s", f->id);
  snprintf(dst->titulo, sizeof dst->titulo, "%s", f->titulo);
  snprintf(dst->canal, sizeof dst->canal, "%s", f->artista);
  dst->capa[0] = 0;
  dst->duracao = f->duracao;
  return 1;
}

int lmstudio_lib_capa_url(const char *id, char *dst, size_t n) {
  int ok = 0;
  if (!dst || n < 1) return 0;
  dst[0] = 0;
  if (radio_eh(id)) { RadEst e; if (radio_achar(id, &e)) snprintf(dst, n, "%s", e.capa); return dst[0] != 0; }
  if (!id || (strncmp(id, "sub:", 4) && strncmp(id, "loc:", 4))) return 0;

  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  // SHOULD #6 / Item B: chaveia em srvDataGen (sub:) / locGen (loc:),
  // e nunca grava cache negativo enquanto a fonte ainda nao terminou de carregar!
  int ehLoc = !strncmp(id, "loc:", 4);
  unsigned genChave = ehLoc ? (locGen | 0x80000000u) : (srvDataGen & 0x7FFFFFFFu);
  for (int i = 0; i < ST_CAPA_CACHE_N; i++) {
    if (capaCache[i].gen == genChave && !strcmp(capaCache[i].id, id)) {
      if (capaCache[i].url[0]) { snprintf(dst, n, "%s", capaCache[i].url); ok = 1; }
      pthread_mutex_unlock(&trava);
      return ok;
    }
  }
  char built[640] = "";
  if (ehLoc) {
    for (int i = 0; i < nLoc; i++) {
      if (!strcmp(faixasLoc[i].id, id)) { snprintf(built, sizeof built, "%s", ondeLoc[i].capa); break; }
    }
  } else if (srvCfg.url[0] && srvCfg.usuario[0]) {
    for (int i = 0; i < nSrv; i++) {
      if (!strcmp(faixasSrv[i].id, id) && faixasSrv[i].capaId[0]) {
        char idEnc[128], extra[160];
        lms_url_enc(faixasSrv[i].capaId, idEnc, sizeof idEnc);
        snprintf(extra, sizeof extra, "id=%s&size=400", idEnc);
        if (!capaSal[0]) lms_subsonic_salt(capaSal);
        lms_subsonic_url(srvCfg.url, srvCfg.usuario, srvCfg.senha, capaSal, "getCoverArt", extra, built, sizeof built);
        break;
      }
    }
  }
  if (built[0] || (ehLoc ? estLoc == LT_PRONTO : estSrv == LT_PRONTO)) {
    StCapaCache *slot = &capaCache[capaCachePos];
    capaCachePos = (capaCachePos + 1) % ST_CAPA_CACHE_N;
    snprintf(slot->id, sizeof slot->id, "%s", id);
    slot->gen = genChave;
    snprintf(slot->url, sizeof slot->url, "%s", built);
  }
  if (built[0]) { snprintf(dst, n, "%s", built); ok = 1; }
  pthread_mutex_unlock(&trava);
  return ok;
}

void lmstudio_lib_hist_registrar(const LtItem *it) {
  if (!it || !it->id[0]) return;
  pthread_mutex_lock(&trava);
  carregarHistStudio();
  int achou = -1;
  for (int i = 0; i < nHistStudio; i++) if (!strcmp(histStudio[i].id, it->id)) { achou = i; break; }
  if (achou > 0) memmove(&histStudio[1], &histStudio[0], sizeof(LtItem) * (size_t)achou);
  else if (achou < 0) {
    if (nHistStudio < LMS_HIST_MAX) nHistStudio++;
    if (nHistStudio > 1) memmove(&histStudio[1], &histStudio[0], sizeof(LtItem) * (size_t)(nHistStudio - 1));
  }
  histStudio[0] = *it;
  histStudio[0].capa[0] = 0;
  salvarHistStudio();
  libGer++;
  pthread_mutex_unlock(&trava);
}

int lmstudio_lib_hist(LtItem *out, int max) {
  int n = 0;
  if (!out || max < 1) return 0;
  pthread_mutex_lock(&trava);
  carregarHistStudio();
  n = nHistStudio < max ? nHistStudio : max;
  if (n > 0) memcpy(out, histStudio, sizeof(LtItem) * (size_t)n);
  pthread_mutex_unlock(&trava);
  return n;
}

void lmstudio_lib_servidor_obter(LmsServidorCfg *out) {
  if (!out) return;
  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  *out = srvCfg;
  pthread_mutex_unlock(&trava);
}

void lmstudio_lib_servidor_salvar(const char *url, const char *usuario, const char *senha, const char *nome) {
  char arq[64], buf[1024];
  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  sanitizarLinha(url, srvCfg.url, sizeof srvCfg.url);
  sanitizarLinha(usuario, srvCfg.usuario, sizeof srvCfg.usuario);
  sanitizarLinha(senha, srvCfg.senha, sizeof srvCfg.senha);
  sanitizarLinha((nome && nome[0]) ? nome : "Meu servidor", srvCfg.nome, sizeof srvCfg.nome);
  srvCfg.conectado = 0; srvCfg.erro[0] = 0;
  nSrv = 0;
  srvGen++; srvDataGen++; libGer++;
  limparCapaCache();
  arquivoPerfil("legacymusic-server", arq, sizeof arq);
  snprintf(buf, sizeof buf, "url\t%s\nuser\t%s\npass\t%s\nname\t%s\n",
           srvCfg.url, srvCfg.usuario, srvCfg.senha, srvCfg.nome);
  dados_gravar(arq, buf);
  pthread_mutex_unlock(&trava);
  lmstudio_lib_atualizar_servidor(1);
}

void lmstudio_lib_servidor_desconectar(void) {
  char arq[64];
  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  memset(&srvCfg, 0, sizeof srvCfg);
  nSrv = 0; estSrv = LT_PARADO; srvPend = 0;
  srvGen++; srvDataGen++; libGer++;
  limparCapaCache();
  arquivoPerfil("legacymusic-server", arq, sizeof arq);
  dados_gravar(arq, "");
  pthread_mutex_unlock(&trava);
}

void lmstudio_lib_servidor_esquecer(void) {
  pthread_mutex_lock(&trava);
  dados_apagar_prefixo("legacymusic-server-p");
  memset(&srvCfg, 0, sizeof srvCfg);
  cfgPerfil = -1;
  nSrv = 0; estSrv = LT_PARADO; srvQuando = 0; srvPend = 0;
  srvGen++; srvDataGen++; libGer++;
  limparCapaCache();
  pthread_mutex_unlock(&trava);
}

void lmstudio_lib_recarregar(void) {
  pthread_mutex_lock(&trava);
  histPerfil = offsetsPerfil = -1;
  libGer++;
  pthread_mutex_unlock(&trava);
}

int lmstudio_lib_offset_obter(const char *id) {
  int ms;
  pthread_mutex_lock(&trava);
  carregarOffsets();
  ms = lms_offsets_obter(&offsets, id);
  pthread_mutex_unlock(&trava);
  return ms;
}

void lmstudio_lib_offset_definir(const char *id, int ms) {
  char arq[64], *buf;
  pthread_mutex_lock(&trava);
  carregarOffsets();
  lms_offsets_definir(&offsets, id, ms);
  arquivoPerfil("legacymusic-lyrics-offset", arq, sizeof arq);
  buf = malloc(LMS_OFF_MAX * 80);
  if (buf) {
    lms_offsets_gravar(&offsets, buf, LMS_OFF_MAX * 80);
    dados_gravar(arq, buf);
    free(buf);
  }
  pthread_mutex_unlock(&trava);
}

int lmstudio_lib_resolver(const char *id, char *url, size_t nUrl, char *codec, size_t nCodec,
                          int *bits, int *hz, int *kbps, char *origem, size_t nOrigem,
                          double *iniSeg, double *fimSeg) {
  int ok = 0;
  if (!id || (strncmp(id, "loc:", 4) && strncmp(id, "sub:", 4))) return 0;
  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  const LmsFaixa *f = NULL;
  const char *onde = "";
  for (int i = 0; i < nLoc; i++) if (!strcmp(faixasLoc[i].id, id)) { f = &faixasLoc[i]; onde = ondeLoc[i].url; break; }
  if (!f) for (int i = 0; i < nFaixasPl; i++) if (!strcmp(faixasPl[i].id, id)) { f = &faixasPl[i]; onde = ondePl[i].url; break; }
  if (!f) for (int i = 0; i < nSrv; i++) if (!strcmp(faixasSrv[i].id, id)) { f = &faixasSrv[i]; break; }
  if (f) {
    if (f->origem == LMS_FONT_SERV) {
      if (f->remotoId[0] && srvCfg.url[0] && srvCfg.usuario[0]) {
        char idEnc[128], extra[144];
        lms_url_enc(f->remotoId, idEnc, sizeof idEnc);
        snprintf(extra, sizeof extra, "id=%s", idEnc);
        ok = lms_subsonic_url(srvCfg.url, srvCfg.usuario, srvCfg.senha, NULL, "stream", extra, url, nUrl);
      }
    } else if (onde[0]) {
      if (url && nUrl) snprintf(url, nUrl, "%s", onde);
      ok = 1;
    }
    if (ok) {
      if (codec && nCodec) snprintf(codec, nCodec, "%s", f->codec);
      if (bits) *bits = f->bits;
      if (hz) *hz = f->hz;
      if (kbps) *kbps = f->kbps;
      if (origem && nOrigem) {
        if (f->origem == LMS_FONT_SERV) snprintf(origem, nOrigem, "%s", srvCfg.nome[0] ? srvCfg.nome : "Meu servidor");
        else if (f->origem == LMS_FONT_USB) snprintf(origem, nOrigem, "USB");
        else snprintf(origem, nOrigem, "Este aparelho");
      }
      if (iniSeg) *iniSeg = f->inicioSeg;
      if (fimSeg) *fimSeg = (f->ehCue && f->duracaoSeg > 0.0) ? (f->inicioSeg + f->duracaoSeg) : 0.0;
    }
  }
  pthread_mutex_unlock(&trava);
  return ok;
}
