// Ver reconexao.sh: passo.inc = o trecho de reconexao do video_bombear (src/video_android.c).
// Uma queda de rede no minuto 10 e depois tres pausas curtas (2 s), num video comum e num ao vivo.
#define NV_PLAYER_MS(ms) (ms)   // sem a versao menor (qualadapt.h, desligado)
#include <stdio.h>
#include <string.h>
#include "video_reconexao.h"

typedef unsigned Uint32;
static Uint32 agora;
static Uint32 SDL_GetTicks(void) { return agora; }
static NvReconexao recon;
static int prontoLoad, reconIniciou, reconBuscarMs, tocando, reconPausado, falhou, pausaPedida, pausaVista, bufferando, reconErroCod, reconErroPend,
           reconPermitida = 1, reconAudio, reconLeg, audioAtual, legAtual, reconFaixasPend, recarregarPausa = -1, recarregarPosMs, mBuscar, mPausar;
static Uint32 bufferDesde;
static char erroTxt[200], urlAtual[] = "https://x.invalid/v.m3u8";
static int audioProprio, listaDoador;
enum { FP_ANDROID };
static void farolprod_erro(int p, const char *t, int c, int x) { (void)p; (void)t; (void)c; (void)x; }
static void farolprod_recon(int p, const char *t, int c, int n, unsigned ms) { (void)p; (void)t; (void)c; (void)n; (void)ms; }
static void outraBombear(double p) { (void)p; }
static int erroPublicarAtual(int cod, int v, const char *t) { (void)v; (void)t; reconErroCod = cod; reconErroPend = 1; return 1; }
static int erroTomar(int *cod, char *t, size_t n) {
  int p = reconErroPend; reconErroPend = 0; *cod = reconErroCod; snprintf(t, n, "%s", erroTxt); return p; }
static void kInt(int m, int v) { (void)m; (void)v; }
static int video_retomada_inicial_estado(void) { return 1; }
static int tbq_ativo(void) { return 0; }
static int tbq_erro_player(int c) { (void)c; return 0; }
static int xtream_url_limitada(const char *u) { (void)u; return 0; }
static int erroDeRede(int c) { (void)c; return 1; }
static void video_pausar(int p) { (void)p; }
static int aberturas;
static int abrirSessao(int inicioMs, int x) { (void)inicioMs; (void)x; aberturas++; prontoLoad = tocando = 0; bufferando = 1; bufferDesde = agora; return 1; }

static double pos;
static void passo(void) {
  int eraRecarga = 0;
#include "passo.inc"
}

#define JANELA 15.0      // o lugar da imagem dentro da janela do ao vivo

// Meia hora a 60 quadros por segundo. `morta`: a rede nao volta mais depois da queda.
static int correr(int vivo, int morta) {
  Uint32 caiuEm = 600000, reabriuEm = 0; int usadas = 0;
  memset(&recon, 0, sizeof recon);
  falhou = aberturas = bufferando = reconErroPend = reconPausado = pausaPedida = 0; reconBuscarMs = -1; reconIniciou = 1;
  prontoLoad = tocando = 1; pos = vivo ? JANELA : 0.0;
  for (agora = 1000; agora < 1800000 && !falhou; agora += 16) {
    int antes = aberturas, curta = (agora >= 900000 && agora < 902000) || (agora >= 1200000 && agora < 1202000) || (agora >= 1500000 && agora < 1502000);
    if (caiuEm && agora >= caiuEm) { reconErroCod = 2001; reconErroPend = 1; prontoLoad = tocando = 0; caiuEm = 0; }
    if (!prontoLoad && reabriuEm && !recon.pendente && agora - reabriuEm > 1500) {   // reabriu: 1,5 s ate tocar
      if (morta) { reconErroCod = 2001; reconErroPend = 1; } else { prontoLoad = tocando = 1; bufferando = 0; }
      reabriuEm = 0;
    }
    if (prontoLoad) {
      if (curta && !bufferando) bufferDesde = agora;
      bufferando = curta;
      if (!vivo && !curta) pos += 0.016;
    }
    passo();
    if (aberturas != antes) reabriuEm = agora;
    if (recon.tentativa > usadas) usadas = recon.tentativa;
  }
  return usadas;
}

int main(void) {
  int n, falhas = 0;
  n = correr(0, 0); printf("video comum: %d abertura(s), %d tentativa(s)%s\n", aberturas, n, falhou ? ", DESISTIU" : "");
  if (falhou || aberturas != 1 || n != 1) falhas++;
  n = correr(1, 0); printf("ao vivo: %d abertura(s), %d tentativa(s)%s\n", aberturas, n, falhou ? ", DESISTIU" : "");
  if (falhou || aberturas != 1 || n != 1) falhas++;
  n = correr(1, 1); printf("ao vivo com a rede morta: %d abertura(s), %d tentativa(s)%s\n", aberturas, n, falhou ? ", desistiu" : ", NAO DESISTIU");
  if (!falhou || aberturas != NV_RECON_MAX) falhas++;
  if (falhas) { printf("reconexao, ao vivo: %d falha(s)\n", falhas); return 1; }
  printf("reconexao, ao vivo: ok\n");
  return 0;
}
