// NUCLEO PURO DOS ADDONS DE MUSICA (LegacyMusic): sem SDL, sem rede, sem disco.
// Testado em tests/lmaddon.c (rodado no CI):
//   - o link digitado vira a base do addon, e o que nao e seguro fica de fora;
//   - manifest.json, resposta da busca e resposta do stream;
//   - a mesma musica em dois lugares: titulo, artista e duracao;
//   - a ficha de um addon no disco (e na LegaSync) e a lista da ordem.
// O app NAO traz, sugere nem conhece addon nenhum: a pessoa digita o link.
#ifndef NV_LMADDON_CORE_H
#define NV_LMADDON_CORE_H
#include <stddef.h>

#define LMA_MAX      12      // addons por perfil
#define LMA_CASA     2       // o servidor da pessoa e o pendrive (lmaddon.h)
#define LMA_TODAS    (LMA_MAX + LMA_CASA)
#define LMA_BASE_MAX 1024
#define LMA_URL_MAX  4096
#define LMA_PAR_MAX  12
#define LMA_OPC_MAX  12

// --- o link ---------------------------------------------------------------------
enum { LMA_LINK_OK = 0, LMA_LINK_VAZIO, LMA_LINK_RUIM, LMA_LINK_INSEGURO };
// Base do addon: sem espacos, sem "manifest.json" (ou outro .json) no fim, sem
// "/" sobrando, com esquema. A query do link fica ("base?chave=x"). http:// so
// passa num endereco de casa (lma_url_de_casa).
int  lma_link_base(const char *txt, char *dst, size_t n);
// O link no meio de um texto colado (a mensagem inteira, com aspas, com pontuacao).
// 1 = achou um; 0 = nao ha link, e dst fica com a primeira palavra (ou vazio).
int  lma_link_do_texto(const char *txt, char *dst, size_t n);
// Todos os links de um texto com varios (um por linha ou separados por espaco),
// sem repetir. So os que tem "://" ou manifest.json: uma palavra com ponto nao conta.
int  lma_links_do_texto(const char *txt, char (*out)[LMA_BASE_MAX], int max);
// 1 se o host e da rede de casa: 10/8, 172.16/12, 192.168/16, 169.254/16,
// 127/8, localhost, *.local, *.lan, *.home.arpa, nome sem ponto e IPv6 local.
int  lma_url_de_casa(const char *url);
// Endereco que o app aceita abrir: https em qualquer lugar, http so em casa.
int  lma_url_segura(const char *url);
// So o host (sem porta, sem usuario:senha): o que a tela pode mostrar.
void lma_host(const char *url, char *dst, size_t n);

// --- manifest.json --------------------------------------------------------------
typedef struct { char valor[48], rotulo[64]; } LmaOpcao;
typedef struct { char chave[40], valor[96]; } LmaPar;
typedef struct {
  char id[96], nome[80], versao[24];
  int  toca;               // busca musica; 0 = addon de filmes e series
  int  preso;              // so responde ao app de quem o fez
  int  metadados;          // aceita title= e artist= na busca
  int  nPar;  LmaPar   par[LMA_PAR_MAX];   // ajustes com o padrao do addon (sem quality)
  int  nQual; LmaOpcao qual[LMA_OPC_MAX];  // qualidades oferecidas (0 = o addon escolhe)
  int  qualPadrao;
} LmaManifesto;
// 1 = e um manifest de addon (tem id). O resto fica nos campos.
int  lma_manifesto_ler(const char *json, LmaManifesto *m);
// A qualidade que vale: a escolhida se ainda existe, senao a do addon. "" = nenhuma.
const char *lma_qualidade(const LmaManifesto *m, const char *escolhida);
const char *lma_qualidade_rotulo(const LmaManifesto *m, const char *escolhida);

// --- enderecos ------------------------------------------------------------------
int  lma_url_manifesto(const char *base, char *dst, size_t n);
int  lma_url_busca(const char *base, const LmaManifesto *m, const char *q,
                   const char *titulo, const char *artista, const char *escolhida,
                   char *dst, size_t n);
int  lma_url_stream(const char *base, const LmaManifesto *m, const char *faixa,
                    const char *escolhida, char *dst, size_t n);

// --- busca ----------------------------------------------------------------------
typedef struct {
  char id[400], titulo[200], artista[100], album[120], capa[600];
  long duracao;            // segundos; 0 = desconhecida
  int  hires, semPerdas;   // o que o addon ANUNCIA na busca
  char codec[12];          // "flac", "mp3"... quando anunciado
} LmaFaixa;
// -1 = nao e uma resposta de busca; 0.. = faixas lidas.
int  lma_busca_ler(const char *json, LmaFaixa *out, int max);
// Selo curto da linha: "Hi-Res", "FLAC", "MP3" ou "".
const char *lma_faixa_selo(const LmaFaixa *f, char *dst, size_t n);

// --- stream ---------------------------------------------------------------------
typedef struct {
  char url[LMA_URL_MAX], codec[16];
  int  bits, hz, kbps, hls, dash;
} LmaStream;
enum { LMA_ST_OK = 0, LMA_ST_SEM, LMA_ST_CIFRADO, LMA_ST_INSEGURO };
int  lma_stream_ler(const char *json, LmaStream *s);
// A refusal (401/403) that asks for a token, and not for another app.
int  lma_pede_token(const char *corpo);

// --- a mesma musica -------------------------------------------------------------
// 0 = outra musica (ou falta artista ou duracao para saber); 1..100 = quao certo.
int  lma_casar(const char *titA, const char *artA, long durA,
               const char *titB, const char *artB, long durB);
// Indice da melhor faixa, ou -1.
int  lma_melhor(const char *titulo, const char *artista, long dur, const LmaFaixa *f, int n);
// "Titulo Artista" sem os enfeites de video do YouTube, para perguntar.
void lma_consulta(const char *titulo, const char *artista, char *dst, size_t n);
void lma_titulo_limpo(const char *titulo, const char *artista, char *dst, size_t n);
void lma_artista_limpo(const char *artista, char *dst, size_t n);

// --- ficha no disco -------------------------------------------------------------
typedef struct {
  char chave[16];          // nome curto e estavel (nao muda quando o link muda)
  char base[LMA_BASE_MAX];
  char id[96];             // o id do manifest: reconhece o mesmo addon com link novo
  char nome[80];           // o nome que o addon se da
  char meuNome[80];        // o nome que a pessoa deu ("" = o do addon)
  char qual[48];
  int  ligado;
} LmaFicha;
int  lma_ficha_ler(const char *txt, LmaFicha *f);      // chave fica como estava
int  lma_ficha_escrever(const LmaFicha *f, char *dst, size_t n);
int  lma_ordem_ler(const char *txt, char (*out)[16], int max);
int  lma_chave_valida(const char *s);                  // 12 hex
// Muda de lugar (0..n-1); os outros abrem espaco.
void lma_mover(void *v, size_t tam, int n, int de, int para);

#endif
