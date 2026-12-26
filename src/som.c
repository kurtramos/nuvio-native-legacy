// Ver som.h.
#include "som.h"
#include "ajustes.h"
#include "dados.h"
#include "perfis.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef NV_ANDROID
// video_android.c: NvPlayer.som(int[]) (opcional; casca sem ele = sem efeito).
void video_android_som(const int *v, int n);
#endif

static SomEq eq;
static int eqPerfil = -1000, gravarPend;
static Uint32 gravarEm;
static int ctx = SOM_CTX_FILMES;
static int enviado[SOMV_N], temEnviado;
static unsigned musicaHash, musicaId;

static unsigned hashUrl(const char *s) {
  unsigned h = 2166136261u;
  if (!s) return 0;
  for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
  return h ? h : 1;
}

static void nomeArquivo(int p, char *dst, size_t n) { snprintf(dst, n, "legacymusic-eq-p%d.txt", p); }

static void gravarAgora(void) {
  char nome[40], txt[400];
  if (eqPerfil == -1000) return;
  nomeArquivo(eqPerfil, nome, sizeof nome);
  someq_texto(&eq, txt, sizeof txt);
  dados_gravar_leve(nome, txt);
  gravarPend = 0;
}

SomEq *som_eq(void) {
  int p = perfis_ativo();
  if (p != eqPerfil) {
    char nome[40], *txt;
    if (gravarPend) gravarAgora();   // o do perfil anterior nao se perde
    nomeArquivo(p, nome, sizeof nome);
    txt = dados_ler(nome);
    someq_ler(&eq, txt);
    free(txt);
    eqPerfil = p;
  }
  return &eq;
}

void som_eq_mudou(void) {
  som_eq();
  gravarPend = 1;
  gravarEm = SDL_GetTicks() + 1000u;
  som_passo();
}

void som_musica_url(const char *url) { musicaHash = hashUrl(url); }

void som_musica_id(const char *id) { musicaId = id && id[0] ? hashUrl(id) : 0; }

static int contextoDe(const char *url) {
  if (!url || !*url) return SOM_CTX_FILMES;
  if (musicaHash && hashUrl(url) == musicaHash) return SOM_CTX_MUSICA;
  if (strstr(url, "/legacytube/lt-") || strstr(url, "googlevideo.com")) return SOM_CTX_TUBE;
  return SOM_CTX_FILMES;
}

static void vetor(int v[SOMV_N]) {
  int reforco = ctx == SOM_CTX_TUBE ? ajustes_lt_reforco_db() : 0;
  int norm = ctx == SOM_CTX_MUSICA && ajustes_lm_normalizar();
  int pular = ctx == SOM_CTX_MUSICA && ajustes_lm_pular_silencio();
  someq_vetor(som_eq(), ctx, reforco, norm, pular, v);
  v[SOMV_MUSICA] = norm ? (int)musicaId : 0;
}

static void enviar(int forcar) {
  int v[SOMV_N];
  vetor(v);
  if (!forcar && temEnviado && !memcmp(v, enviado, sizeof v)) return;
  memcpy(enviado, v, sizeof v); temEnviado = 1;
#ifdef NV_ANDROID
  video_android_som(v, SOMV_N);
#endif
}

void som_abrindo(const char *url) {
  int novo = contextoDe(url);
  if (novo != ctx) {
    printf("[som] contexto %s\n", novo == SOM_CTX_MUSICA ? "LegacyMusic" : novo == SOM_CTX_TUBE ? "LegacyTube" : "filmes e series");
    fflush(stdout);
  }
  ctx = novo;
  enviar(0);
}

int som_contexto(void) { return ctx; }

void som_passo(void) {
  if (gravarPend && (Sint32)(SDL_GetTicks() - gravarEm) >= 0) gravarAgora();
  if (temEnviado) enviar(0);
}
