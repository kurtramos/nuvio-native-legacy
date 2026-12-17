// Ver lmstudio_lib.h.
#include "lmstudio_lib.h"
#include "dados.h"
#include "js.h"
#include "lmusica.h"
#include "perfis.h"
#include "rede.h"
#include <SDL2/SDL.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static LmsFaixa faixasLoc[LMS_LIB_MAX];
static int nLoc, estLoc = LT_PARADO, nUsbCache, nDispCache;
static Uint32 locQuando;

static LmsFaixa faixasSrv[LMS_LIB_MAX];
static int nSrv, estSrv = LT_PARADO;
static Uint32 srvQuando;
static LmsServidorCfg srvCfg;

static LmsOffsets offsets;
static int offsetsPerfil = -1, cfgPerfil = -1;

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

static void carregarSrvCfg(void) {
  int p = perfis_ativo();
  char nome[64], *txt;
  if (p < 1) p = 1;
  if (cfgPerfil == p) return;
  cfgPerfil = p;
  memset(&srvCfg, 0, sizeof srvCfg);
  arquivoPerfil("legacymusic-server", nome, sizeof nome);
  txt = dados_ler(nome);
  if (txt) {
    char *l = txt;
    while (*l) {
      char *fim = strchr(l, '\n');
      if (fim) *fim = 0;
      if (!strncmp(l, "url\t", 4)) snprintf(srvCfg.url, sizeof srvCfg.url, "%s", l + 4);
      else if (!strncmp(l, "user\t", 5)) snprintf(srvCfg.usuario, sizeof srvCfg.usuario, "%s", l + 5);
      else if (!strncmp(l, "pass\t", 5)) snprintf(srvCfg.senha, sizeof srvCfg.senha, "%s", l + 5);
      else if (!strncmp(l, "name\t", 5)) snprintf(srvCfg.nome, sizeof srvCfg.nome, "%s", l + 5);
      l = fim ? fim + 1 : l + strlen(l);
    }
    free(txt);
  }
}

void lmstudio_lib_iniciar(void) {
  lmus_definir_resolvedor_externo(lmstudio_lib_resolver);
  pthread_mutex_lock(&trava);
  carregarOffsets();
  carregarSrvCfg();
  pthread_mutex_unlock(&trava);
}

static void *fioLocal(void *arg) {
  (void)arg;
  char *json = lmus_kotlin("bibliotecaLocal", "");
  LmsFaixa *buf = calloc(LMS_LIB_MAX, sizeof *buf);
  int n = 0, u = 0, d = 0;
  if (json && buf) {
    const char *p = js_array(json, NULL, "itens");
    while (p && n < LMS_LIB_MAX) {
      const char *f = js_fim(p);
      char orig[16] = "";
      if (!f || *p != '{') break;
      LmsFaixa *x = &buf[n];
      js_texto(p, f, "id", x->id, sizeof x->id);
      js_texto(p, f, "url", x->url, sizeof x->url);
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
    // Folhas .cue encontradas na pasta Music
    p = js_array(json, NULL, "cues");
    int cueIdx = 0;
    while (p && n < LMS_LIB_MAX) {
      const char *f = js_fim(p);
      char dir[256] = "", nome[120] = "", *cueTxt = malloc(16384);
      if (!f || *p != '{' || !cueTxt) { free(cueTxt); break; }
      cueTxt[0] = 0;
      js_texto(p, f, "dir", dir, sizeof dir);
      js_texto(p, f, "nome", nome, sizeof nome);
      js_texto_linhas(p, f, "cue", cueTxt, 16384);
      if (cueTxt[0]) {
        LmsCueFaixa cf[LMS_CUE_MAX];
        char alb[140] = "", art[120] = "";
        int nc = lms_cue_parse(cueTxt, alb, sizeof alb, art, sizeof art, cf, LMS_CUE_MAX);
        for (int k = 0; k < nc && n < LMS_LIB_MAX; k++) {
          LmsFaixa *x = &buf[n];
          memset(x, 0, sizeof *x);
          snprintf(x->id, sizeof x->id, "loc:cue%d_%d", cueIdx, cf[k].num);
          snprintf(x->url, sizeof x->url, "file://%s/%s", dir, cf[k].arquivo);
          snprintf(x->titulo, sizeof x->titulo, "%s", cf[k].titulo[0] ? cf[k].titulo : nome);
          snprintf(x->artista, sizeof x->artista, "%s", cf[k].artista[0] ? cf[k].artista : art);
          snprintf(x->album, sizeof x->album, "%s", alb[0] ? alb : nome);
          snprintf(x->codec, sizeof x->codec, "CUE");
          x->duracao = (int)cf[k].duracaoSeg;
          x->bits = 16; x->hz = 44100; x->canais = 2;
          x->origem = LMS_FONT_DISP;
          x->ehCue = 1;
          x->inicioSeg = cf[k].inicioSeg;
          d++; n++;
        }
        cueIdx++;
      }
      free(cueTxt);
      p = js_prox(f);
    }
  }
  pthread_mutex_lock(&trava);
  if (buf) { memcpy(faixasLoc, buf, sizeof(LmsFaixa) * (size_t)n); nLoc = n; }
  nUsbCache = u; nDispCache = d;
  estLoc = LT_PRONTO;
  locQuando = SDL_GetTicks();
  pthread_mutex_unlock(&trava);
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
  (void)arg;
  LmsServidorCfg c;
  char url[640], *resp = NULL;
  LmsFaixa *buf = calloc(LMS_LIB_MAX, sizeof *buf);
  int n = 0, ok = 0;

  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  c = srvCfg;
  pthread_mutex_unlock(&trava);

  if (!c.url[0] || !c.usuario[0] || !buf) {
    free(buf);
    pthread_mutex_lock(&trava);
    estSrv = LT_PARADO; srvCfg.conectado = 0; nSrv = 0;
    pthread_mutex_unlock(&trava);
    return NULL;
  }

  // 1) Ping
  if (lms_subsonic_url(c.url, c.usuario, c.senha, "nvstudio", "ping", NULL, url, sizeof url)) {
    resp = rede_baixar(url, 8);
    ok = lms_subsonic_ping_ok(resp);
    free(resp);
  }
  if (!ok) {
    free(buf);
    pthread_mutex_lock(&trava);
    estSrv = LT_ERRO; srvCfg.conectado = 0;
    snprintf(srvCfg.erro, sizeof srvCfg.erro, "Falha ao conectar ao servidor");
    pthread_mutex_unlock(&trava);
    return NULL;
  }

  // 2) Albuns recentes (ate 24) -> busca faixas de cada album (ate 12 albuns para ser leve na caixa)
  if (lms_subsonic_url(c.url, c.usuario, c.senha, "nvstudio", "getAlbumList2", "type=newest&size=16", url, sizeof url)) {
    resp = rede_baixar(url, 10);
    if (resp) {
      LmsSubAlbum albs[16];
      int na = lms_subsonic_parse_albuns(resp, albs, 16);
      free(resp);
      for (int i = 0; i < na && n < LMS_LIB_MAX; i++) {
        char extra[96], aurl[640], *aresp;
        snprintf(extra, sizeof extra, "id=%s", albs[i].id);
        if (!lms_subsonic_url(c.url, c.usuario, c.senha, "nvstudio", "getAlbum", extra, aurl, sizeof aurl)) continue;
        aresp = rede_baixar(aurl, 8);
        if (!aresp) continue;
        LmsSubFaixa sf[40];
        int ns = lms_subsonic_parse_faixas(aresp, sf, 40);
        free(aresp);
        for (int k = 0; k < ns && n < LMS_LIB_MAX; k++) {
          LmsFaixa *x = &buf[n];
          char sx[96];
          memset(x, 0, sizeof *x);
          snprintf(x->id, sizeof x->id, "sub:%s", sf[k].id);
          snprintf(sx, sizeof sx, "id=%s", sf[k].id);
          lms_subsonic_url(c.url, c.usuario, c.senha, "nvstudio", "stream", sx, x->url, sizeof x->url);
          if (sf[k].capaId[0]) {
            snprintf(sx, sizeof sx, "id=%s&size=400", sf[k].capaId);
            lms_subsonic_url(c.url, c.usuario, c.senha, "nvstudio", "getCoverArt", sx, x->capa, sizeof x->capa);
          }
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
  memcpy(faixasSrv, buf, sizeof(LmsFaixa) * (size_t)n);
  nSrv = n;
  estSrv = LT_PRONTO;
  srvCfg.conectado = 1;
  srvCfg.erro[0] = 0;
  srvQuando = SDL_GetTicks();
  pthread_mutex_unlock(&trava);
  free(buf);
  return NULL;
}

void lmstudio_lib_atualizar_servidor(int forcar) {
  pthread_t t;
  Uint32 agora = SDL_GetTicks();
  pthread_mutex_lock(&trava);
  carregarSrvCfg();
  if (!srvCfg.url[0] || !srvCfg.usuario[0]) {
    estSrv = LT_PARADO; srvCfg.conectado = 0; nSrv = 0;
    pthread_mutex_unlock(&trava);
    return;
  }
  if (estSrv == LT_CARREGANDO || (!forcar && estSrv == LT_PRONTO && agora - srvQuando < 10u * 60u * 1000u)) {
    pthread_mutex_unlock(&trava);
    return;
  }
  estSrv = LT_CARREGANDO;
  pthread_mutex_unlock(&trava);
  if (pthread_create(&t, NULL, fioServidor, NULL) == 0) pthread_detach(t);
  else { pthread_mutex_lock(&trava); estSrv = LT_ERRO; pthread_mutex_unlock(&trava); }
}

int lmstudio_lib_estado_local(void) { int r; pthread_mutex_lock(&trava); r = estLoc; pthread_mutex_unlock(&trava); return r; }
int lmstudio_lib_estado_servidor(void) { int r; pthread_mutex_lock(&trava); r = estSrv; pthread_mutex_unlock(&trava); return r; }

int lmstudio_lib_contagens(int *nTotal, int *nUsb, int *nDisp, int *nServ) {
  pthread_mutex_lock(&trava);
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

int lmstudio_lib_para_ltitem(const LmsFaixa *f, LtItem *dst) {
  if (!f || !dst) return 0;
  memset(dst, 0, sizeof *dst);
  snprintf(dst->id, sizeof dst->id, "%s", f->id);
  snprintf(dst->titulo, sizeof dst->titulo, "%s", f->titulo);
  snprintf(dst->canal, sizeof dst->canal, "%s", f->artista);
  snprintf(dst->capa, sizeof dst->capa, "%s", f->capa);
  dst->duracao = f->duracao;
  return 1;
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
  snprintf(srvCfg.url, sizeof srvCfg.url, "%s", url ? url : "");
  snprintf(srvCfg.usuario, sizeof srvCfg.usuario, "%s", usuario ? usuario : "");
  snprintf(srvCfg.senha, sizeof srvCfg.senha, "%s", senha ? senha : "");
  snprintf(srvCfg.nome, sizeof srvCfg.nome, "%s", (nome && nome[0]) ? nome : "Meu servidor");
  srvCfg.conectado = 0; srvCfg.erro[0] = 0;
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
  memset(&srvCfg, 0, sizeof srvCfg);
  nSrv = 0; estSrv = LT_PARADO;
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
                          int *bits, int *hz, int *kbps, char *origem, size_t nOrigem, double *iniSeg) {
  if (!id || (strncmp(id, "loc:", 4) && strncmp(id, "sub:", 4))) return 0;
  pthread_mutex_lock(&trava);
  const LmsFaixa *f = NULL;
  for (int i = 0; i < nLoc; i++) if (!strcmp(faixasLoc[i].id, id)) { f = &faixasLoc[i]; break; }
  if (!f) for (int i = 0; i < nSrv; i++) if (!strcmp(faixasSrv[i].id, id)) { f = &faixasSrv[i]; break; }
  if (f) {
    if (url && nUrl) snprintf(url, nUrl, "%s", f->url);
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
  }
  pthread_mutex_unlock(&trava);
  return f != NULL;
}
