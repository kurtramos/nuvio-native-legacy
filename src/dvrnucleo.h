// DVR (nosso, pre-2.1) — a parte PURA, sem SDL, sem rede e sem disco: le a
// playlist HLS, escreve/le uma linha do indice das gravacoes e formata
// tamanho e duracao. Ver dvrlegacy.h para o desenho inteiro e a nota do merge.
#ifndef NV_DVRNUCLEO_H
#define NV_DVRNUCLEO_H
#include <stddef.h>
#include <time.h>
#include "dvrlegacy.h"

// --- playlist HLS ----------------------------------------------------------------
#define DVRN_SEG_MAX 96
#define DVRN_URI 1024
typedef struct {
  int mestre;            // 1 = playlist mestra: uri[0] e a variante escolhida
  int fim;               // #EXT-X-ENDLIST (catch-up, VOD)
  int alvo;              // #EXT-X-TARGETDURATION (1..15)
  long long seq0;        // #EXT-X-MEDIA-SEQUENCE
  int n;                 // segmentos (ou 1 variante)
  int protegido;         // SAMPLE-AES, DRM: nao da para gravar
  int audioSeparado;     // a variante escolhida tem o audio em outra playlist
  int fmp4;              // #EXT-X-MAP: segmentos fMP4
  char mapa[DVRN_URI];   // URI absoluta do init (a primeira EXT-X-MAP)
  int nChaves;
  char chave[4][DVRN_URI];          // URIs absolutas das chaves AES-128
  char uri[DVRN_SEG_MAX][DVRN_URI]; // absolutas
  signed char segChave[DVRN_SEG_MAX];   // -1 = sem cifra
  unsigned char segTemIv[DVRN_SEG_MAX];
  unsigned char segIv[DVRN_SEG_MAX][16];
} DvrnHls;
// `l` e grande (~100 KB): aloque no heap. 1 se leu algo util.
int  dvrn_hls_ler(const char *texto, const char *base, DvrnHls *l);
// URI relativa resolvida contra a URL da playlist.
void dvrn_juntar(const char *base, const char *rel, char *dst, size_t n);
// IV padrao do HLS: o numero de sequencia em big-endian nos 16 bytes.
void dvrn_iv_seq(long long seq, unsigned char iv[16]);

// --- indice -------------------------------------------------------------------------
// Uma linha (sem o \n) por gravacao, campos separados por TAB. Textos com
// TAB/quebra viram espaco. 1 se cabe.
int  dvrn_linha(const DvrItem *it, char *dst, size_t n);
// Le uma linha; 1 se valida.
int  dvrn_de_linha(const char *linha, DvrItem *it);

// --- formatos -----------------------------------------------------------------------
// "350 MB", "1.2 GB" (ponto: a tela passa por plrui_decimal).
void dvrn_tamanho(long long bytes, char *dst, size_t n);
// "1:05:09" ou "12:30".
void dvrn_duracao(long long seg, char *dst, size_t n);
// Margem dos Ajustes (indice da opcao) em minutos: 0, 1, 2, 5, 10.
int  dvrn_margem_min(int indice);
// Teto dos Ajustes (indice da opcao) em bytes: 2, 5, 10, 20 GB.
long long dvrn_limite_bytes(int indice);

#endif
