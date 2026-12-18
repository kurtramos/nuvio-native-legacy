// Ver lmstudio_lib.h.
#include "lmstudio_lib.h"
#include "dados.h"
#include "js.h"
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
static LmsFaixa faixasLoc[LMS_LIB_MAX];
static int nLoc, estLoc = LT_PARADO, nUsbCache, nDispCache;
static Uint32 locQuando;
static int permAudioCache = -1;
static Uint32 permAudioQuando;
static Uint32 rescanCheckQuando;

static LmsPlaylist plsLoc[LMS_PL_LIST_MAX];
static int nPlsLoc;

static LmsFaixa faixasSrv[LMS_LIB_MAX];
static int nSrv, estSrv = LT_PARADO;
static Uint32 srvQuando;
static LmsServidorCfg srvCfg;
static unsigned srvGen = 1;
static int srvPend = 0;
static unsigned libGer = 1;

// Cache em RAM de URLs de capa por (id + geracao), com salt aleatorio POR REQUISICAO
// (nunca reutiliza um unico salt global e nunca grava credenciais em LtItem/disco/LegaSync).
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

static void limparCapaCache(void) {
  memset(capaCache, 0, sizeof capaCache);
  capaCachePos = 0;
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
  srvGen++; libGer++;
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

void lmstudio_lib_iniciar(void) {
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

// Extrai o nome-base em minusculas de um caminho (ex.: "dir/Track 01.FLAC" -> "track 01.flac")
static void baseLower(const char *path, char *dst, size_t n) {
  const char *s = path ? path : "";
  const char *b = s;
  size_t j = 0;
  for (const char *p = s; *p; p++) if (*p == '/' || *p == '\\') b = p + 1;
  for (; *b && j + 1 < n; b++) dst[j++] = (char)tolower((unsigned char)*b);
  dst[j] = 0;
}

static void *fioLocal(void *arg) {
  (void)arg;
  char *json = lmus_kotlin("bibliotecaLocal", "");
  LmsFaixa *buf = calloc(LMS_LIB_MAX, sizeof *buf);
  LmsPlaylist *plBuf = calloc(LMS_PL_LIST_MAX, sizeof *plBuf);
  int n = 0, nPl = 0, u = 0, d = 0;
  if (json && buf) {
    const char *p = js_array(json, NULL, "itens");
    while (p && n < LMS_LIB_MAX) {
      const char *f = js_fim(p);
      char orig[16] = "", rawId[96] = "";
      if (!f || *p != '{') break;
      LmsFaixa *x = &buf[n];
      js_texto(p, f, "id", rawId, sizeof rawId);
      if (strlen(rawId) < sizeof x->id) snprintf(x->id, sizeof x->id, "%s", rawId);
      else lms_id_curto("loc:", rawId, x->id, sizeof x->id);
      js_texto(p, f, "url", x->url, sizeof x->url);
      js_texto(p, f, "capa", x->capaLocal, sizeof x->capaLocal);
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
      if (x->id[0] && x->url[0]) {
        if (x->origem == LMS_FONT_USB) u++; else d++;
        n++;
      }
      p = js_prox(f);
    }

    // Folhas .cue: casa cada faixa pelo nome exato do FILE (suporta multi-arquivo!)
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
      const char *arqObj = js_valor_raiz_em(p, f, "arquivos");
      const char *arqFim = (arqObj && *arqObj == '{') ? js_fim(arqObj) : NULL;
      if (cueTxt[0]) {
        LmsCueFaixa cf[LMS_CUE_MAX];
        char alb[140] = "", art[120] = "";
        int nc = lms_cue_parse(cueTxt, alb, sizeof alb, art, sizeof art, cf, LMS_CUE_MAX);
        int ehUsb = !strcmp(orig, "usb");
        for (int k = 0; k < nc && n < LMS_LIB_MAX; k++) {
          LmsFaixa *x = &buf[n];
          char chave[384], bLow[260], uriMatch[1024] = "";
          memset(x, 0, sizeof *x);
          snprintf(chave, sizeof chave, "%s/%s#%d", dir, cf[k].arquivo, cf[k].num);
          lms_id_curto("loc:", chave, x->id, sizeof x->id);
          baseLower(cf[k].arquivo, bLow, sizeof bLow);
          if (arqObj && arqFim && bLow[0]) js_texto(arqObj, arqFim, bLow, uriMatch, sizeof uriMatch);
          if (uriMatch[0]) snprintf(x->url, sizeof x->url, "%s", uriMatch);
          else lms_file_uri(dir, cf[k].arquivo, x->url, sizeof x->url);
          snprintf(x->capaLocal, sizeof x->capaLocal, "%s", capa);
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

    // Playlists locais reais (.m3u / .m3u8 / .pls) analisadas com lms_playlist_parse!
    if (plBuf) {
      p = js_array(json, NULL, "playlists");
      while (p && nPl < LMS_PL_LIST_MAX) {
        const char *f = js_fim(p);
        char *cont = malloc(32768);
        if (!f || *p != '{' || !cont) { free(cont); break; }
        cont[0] = 0;
        LmsPlaylist *pl = &plBuf[nPl];
        memset(pl, 0, sizeof *pl);
        js_texto(p, f, "nome", pl->nome, sizeof pl->nome);
        js_texto(p, f, "dir", pl->dir, sizeof pl->dir);
        js_texto_linhas(p, f, "conteudo", cont, 32768);
        if (cont[0]) {
          pl->nItens = lms_playlist_parse(cont, pl->itens, 48);
          if (pl->nItens > 0) nPl++;
        }
        free(cont);
        p = js_prox(f);
      }
    }
  }
  pthread_mutex_lock(&trava);
  if (buf) { memcpy(faixasLoc, buf, sizeof(LmsFaixa) * (size_t)n); nLoc = n; }
  if (plBuf) { memcpy(plsLoc, plBuf, sizeof(LmsPlaylist) * (size_t)nPl); nPlsLoc = nPl; }
  nUsbCache = u; nDispCache = d;
  estLoc = LT_PRONTO;
  locQuando = SDL_GetTicks();
  limparCapaCache();
  libGer++;
  pthread_mutex_unlock(&trava);
  free(plBuf);
  free(buf);
  free(json);
  return NULL;
}

void lmstudio_lib_escanear_local(int forcar) {
  pthread_t t;
  Uint32 agora = SDL_GetTicks();
  pthread_mutex_lock(&trava);
  if (estLoc == LT_CARREGANDO || (!forcar && estLoc == LT_PRONTO && agora - locQuando < 5u * 60u * 1000u)) {
    pthread_mutex_unlock(&trava);
    return;
  }
  estLoc = LT_CARREGANDO;
  pthread_mutex_unlock(&trava);
  if (pthread_create(&t, NULL, fioLocal, NULL) == 0) pthread_detach(t);
  else { pthread_mutex_lock(&trava); estLoc = LT_PRONTO; pthread_mutex_unlock(&trava); }
}

static void *fioServidor(void *arg) {
  unsigned minhaGen = (unsigned)(uintptr_t)arg;
  LmsServidorCfg c;
  char url[640], *resp = NULL;
  LmsFaixa *buf = calloc(LMS_LIB_MAX, sizeof *buf);
  int n = 0, ok = 0, reExec = 0;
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

  // 1) Ping com salt aleatorio por requisicao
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

  // 2) Albuns recentes (ate 16) -> busca faixas de cada album
  if (lms_subsonic_url(c.url, c.usuario, c.senha, NULL, "getAlbumList2", "type=newest&size=16", url, sizeof url)) {
    resp = rede_baixar(url, 10);
    if (resp) {
      LmsSubAlbum albs[16];
      int na = lms_subsonic_parse_albuns(resp, albs, 16);
      free(resp);
      for (int i = 0; i < na && n < LMS_LIB_MAX; i++) {
        char idEnc[128], extra[144], aurl[640], *aresp;
        pthread_mutex_lock(&trava);
        int abortar = (minhaGen != srvGen);
        pthread_mutex_unlock(&trava);
        if (abortar) break;
        lms_url_enc(albs[i].id, idEnc, sizeof idEnc);
        snprintf(extra, sizeof extra, "id=%s", idEnc);
        if (!lms_subsonic_url(c.url, c.usuario, c.senha, NULL, "getAlbum", extra, aurl, sizeof aurl)) continue;
        aresp = rede_baixar(aurl, 8);
        if (!aresp) continue;
        LmsSubFaixa sf[40];
        int ns = lms_subsonic_parse_faixas(aresp, sf, 40);
        free(aresp);
        for (int k = 0; k < ns && n < LMS_LIB_MAX; k++) {
          LmsFaixa *x = &buf[n];
          memset(x, 0, sizeof *x);
          lms_id_curto("sub:", sf[k].id, x->id, sizeof x->id);
          snprintf(x->remotoId, sizeof x->remotoId, "%s", sf[k].id);
          snprintf(x->capaId, sizeof x->capaId, "%s", sf[k].capaId[0] ? sf[k].capaId : albs[i].capaId);
          snprintf(x->titulo, sizeof x->titulo, "%s", sf[k].titulo);
          snprintf(x->artista, sizeof x->artista, "%s", sf[k].artista[0] ? sf[k].artista : albs[i].artista);
          snprintf(x->album, sizeof x->album, "%s", sf[k].album[0] ? sf[k].album : albs[i].nome);
          snprintf(x->codec, sizeof x->codec, "%s", sf[k].sufixo[0] ? sf[k].sufixo : "FLAC");
          x->duracao = sf[k].duracao;
          x->bits = sf[k].bits;
          x->hz = sf[k].hz;
          x->kbps = sf[k].kbps;
          x->canais = sf[k].canais > 0 ? sf[k].canais : 2;
          x->origem = LMS_FONT_SERV;
          n++;
        }
      }
    }
  }

  pthread_mutex_lock(&trava);
  if (minhaGen == srvGen) {
    memcpy(faixasSrv, buf, sizeof(LmsFaixa) * (size_t)n);
    nSrv = n;
    estSrv = LT_PRONTO;
    srvCfg.conectado = 1;
    srvCfg.erro[0] = 0;
    srvQuando = SDL_GetTicks();
    limparCapaCache();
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
  return !strcasecmp(f->codec, "FLAC") || !strcasecmp(f->codec, "ALAC") ||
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

int lmstudio_lib_playlists(LmsPlaylist *out, int max) {
  int n = 0;
  if (!out || max < 1) return 0;
  pthread_mutex_lock(&trava);
  n = nPlsLoc < max ? nPlsLoc : max;
  if (n > 0) memcpy(out, plsLoc, sizeof(LmsPlaylist) * (size_t)n);
  pthread_mutex_unlock(&trava);
  return n;
}

int lmstudio_lib_playlist_tocar(int plIdx, LtItem *out, int max) {
  int n = 0;
  if (!out || max < 1) return 0;
  pthread_mutex_lock(&trava);
  if (plIdx >= 0 && plIdx < nPlsLoc) {
    const LmsPlaylist *pl = &plsLoc[plIdx];
    for (int i = 0; i < pl->nItens && n < max; i++) {
      char bPl[260], bLoc[260];
      baseLower(pl->itens[i].caminho, bPl, sizeof bPl);
      // Tenta casar com faixa ja escaneada (para manter id, codec e capa)
      int achou = -1;
      for (int j = 0; j < nLoc; j++) {
        baseLower(faixasLoc[j].url, bLoc, sizeof bLoc);
        if (bPl[0] && (!strcasecmp(bPl, bLoc) || strstr(faixasLoc[j].url, bPl))) { achou = j; break; }
      }
      if (achou >= 0) {
        lmstudio_lib_para_ltitem(&faixasLoc[achou], &out[n++]);
      } else if (nLoc < LMS_LIB_MAX && pl->itens[i].caminho[0]) {
        // Adiciona faixa sintetica da playlist na biblioteca local em RAM para tocar direto
        LmsFaixa *x = &faixasLoc[nLoc];
        memset(x, 0, sizeof *x);
        lms_id_curto("loc:", pl->itens[i].caminho, x->id, sizeof x->id);
        if (!strncmp(pl->itens[i].caminho, "http://", 7) || !strncmp(pl->itens[i].caminho, "https://", 8) ||
            !strncmp(pl->itens[i].caminho, "content://", 10) || !strncmp(pl->itens[i].caminho, "file://", 7))
          snprintf(x->url, sizeof x->url, "%s", pl->itens[i].caminho);
        else
          lms_file_uri(pl->dir, pl->itens[i].caminho, x->url, sizeof x->url);
        snprintf(x->titulo, sizeof x->titulo, "%s", pl->itens[i].titulo[0] ? pl->itens[i].titulo : bPl);
        snprintf(x->album, sizeof x->album, "%s", pl->nome);
        snprintf(x->codec, sizeof x->codec, "AUDIO");
        x->duracao = pl->itens[i].duracao;
        x->origem = LMS_FONT_DISP;
        nLoc++;
        lmstudio_lib_para_ltitem(x, &out[n++]);
      }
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
  dst->capa[0] = 0; // nunca grava URL de servidor ou local em LtItem
  dst->duracao = f->duracao;
  return 1;
}

int lmstudio_lib_capa_url(const char *id, char *dst, size_t n) {
  int ok = 0;
  if (!dst || n < 1) return 0;
  dst[0] = 0;
  if (!id || (strncmp(id, "sub:", 4) && strncmp(id, "loc:", 4))) return 0;

  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  // 1) Cache O(1) em RAM por (id + libGer): evita MD5 e varredura por quadro!
  for (int i = 0; i < ST_CAPA_CACHE_N; i++) {
    if (capaCache[i].gen == libGer && !strcmp(capaCache[i].id, id)) {
      if (capaCache[i].url[0]) { snprintf(dst, n, "%s", capaCache[i].url); ok = 1; }
      pthread_mutex_unlock(&trava);
      return ok;
    }
  }
  // 2) Cache miss: busca capa local ou gera URL getCoverArt com salt aleatorio novo
  char built[640] = "";
  if (!strncmp(id, "loc:", 4)) {
    for (int i = 0; i < nLoc; i++) {
      if (!strcmp(faixasLoc[i].id, id)) {
        snprintf(built, sizeof built, "%s", faixasLoc[i].capaLocal);
        break;
      }
    }
  } else if (srvCfg.url[0] && srvCfg.usuario[0]) {
    for (int i = 0; i < nSrv; i++) {
      if (!strcmp(faixasSrv[i].id, id) && faixasSrv[i].capaId[0]) {
        char idEnc[128], extra[160];
        lms_url_enc(faixasSrv[i].capaId, idEnc, sizeof idEnc);
        snprintf(extra, sizeof extra, "id=%s&size=400", idEnc);
        // salt == NULL -> gera salt aleatorio novo por requisicao/capa!
        lms_subsonic_url(srvCfg.url, srvCfg.usuario, srvCfg.senha, NULL, "getCoverArt", extra, built, sizeof built);
        break;
      }
    }
  }
  // Guarda inclusive cache negativo (built == "") para evitar re-varrer faixas sem capa
  StCapaCache *slot = &capaCache[capaCachePos];
  capaCachePos = (capaCachePos + 1) % ST_CAPA_CACHE_N;
  snprintf(slot->id, sizeof slot->id, "%s", id);
  slot->gen = libGer;
  snprintf(slot->url, sizeof slot->url, "%s", built);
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
  srvGen++; libGer++;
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
  srvGen++; libGer++;
  limparCapaCache();
  arquivoPerfil("legacymusic-server", arq, sizeof arq);
  dados_gravar(arq, "");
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
  for (int i = 0; i < nLoc; i++) if (!strcmp(faixasLoc[i].id, id)) { f = &faixasLoc[i]; break; }
  if (!f) for (int i = 0; i < nSrv; i++) if (!strcmp(faixasSrv[i].id, id)) { f = &faixasSrv[i]; break; }
  if (f) {
    if (f->origem == LMS_FONT_SERV) {
      if (f->remotoId[0] && srvCfg.url[0] && srvCfg.usuario[0]) {
        char idEnc[128], extra[144];
        lms_url_enc(f->remotoId, idEnc, sizeof idEnc);
        snprintf(extra, sizeof extra, "id=%s", idEnc);
        ok = lms_subsonic_url(srvCfg.url, srvCfg.usuario, srvCfg.senha, NULL, "stream", extra, url, nUrl);
      }
    } else if (f->url[0]) {
      if (url && nUrl) snprintf(url, nUrl, "%s", f->url);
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
