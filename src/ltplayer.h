// O PLAYER DO LEGACYTUBE, PARTE PURA (Nuvio Legacy+, step 3): o que o menu do
// player (ltmenu.h) le da resposta do "resolver" do LegacyTube.kt — a escada
// de qualidade, as faixas de audio, os capitulos, curtidas, descricao e o
// storyboard da barra —, os comentarios ("comentarios"), as curtidas do
// Return YouTube Dislike e as contas pequenas (numero curto, capitulo em
// tal ponto, quadro do storyboard, ajustes -> pedido). Sem SDL, sem GL, sem
// rede: testes em tests/ltplayer.c.
#ifndef NV_LTPLAYER_H
#define NV_LTPLAYER_H
#include <stddef.h>

#define LTP_QUAL_MAX  24
#define LTP_AUDIO_MAX 16
#define LTP_CAP_MAX   60
#define LTP_SB_MAX    100
#define LTP_SB_URL    320
#define LTP_VEL_N     8

typedef struct { int itag, altura, fps, hdr, kbps; char codec[8]; } LtpQual;
// tipo: "original", "dublado", "auto" (dublado automaticamente), "descritivo",
// "secundario" ou "".
typedef struct { char id[48], nome[64], tipo[12], codec[8]; int kbps; } LtpAudio;
typedef struct { double t; char nome[96]; } LtpCap;

typedef struct {
  LtpQual q[LTP_QUAL_MAX]; int nq;
  int atualItag, autoItag;            // a que toca e a que a Automatica escolheria
  LtpAudio a[LTP_AUDIO_MAX]; int na;  // so com duas ou mais faixas
  char audioAtual[48];
  LtpCap c[LTP_CAP_MAX]; int nc;
  long long likes, views, inscritos;  // < 0 = desconhecido
  int fraco, tela;                    // modo aparelho fraco em vigor; altura da tela
  char descricao[12000];              // o YouTube aceita ate 5000 caracteres
  // Storyboard (StreamInfo.previewFrames): quadros sbW x sbH, sbX x sbY por
  // folha, um a cada sbMs, sbN no total; as folhas em sb[].
  int sbW, sbH, sbN, sbMs, sbX, sbY, nSb;
  char sb[LTP_SB_MAX][LTP_SB_URL];
} LtpInfo;

typedef struct {
  char autor[64], texto[1600], quando[32];   // o Kotlin corta em 1500 bytes, com "…"
  long long likes;
  int respostas, fixado, coracao;
  char avatar[200];                   // a foto redonda ("" = a inicial do nome)
  char rid[64];                       // para pedir as respostas ("" = sem)
} LtpComent;

void ltp_zerar(LtpInfo *o);
// Le os extras do JSON do "resolver". 1 quando havia algo (escada ou faixas).
int  ltp_ler_info(const char *json, LtpInfo *o);
// Pagina de comentarios: devolve quantos leu (-1 com "erro"). total < 0 =
// desconhecido; mais = ha outra pagina; desligados = o video nao aceita.
int  ltp_ler_comentarios(const char *json, LtpComent *o, int max, long long *total, int *mais, int *desligados);
// Resposta de returnyoutubedislikeapi.com/votes: 1 quando leu os dois.
int  ltp_ler_votos(const char *json, long long *likes, long long *dislikes);

// "999", "1K", "1.2K", "24K", "3.4M", "1.1B" (ponto decimal: o mesmo em todo
// idioma, como o app do YouTube na TV). n < 0 = "".
void ltp_numero_curto(long long n, char *dst, size_t len);
// O capitulo tocando em `pos` (-1 antes do primeiro ou sem capitulos).
int  ltp_capitulo_em(const LtpCap *c, int n, double pos);
// O quadro do storyboard em `pos` segundos: a folha e a coluna/linha nela. 0
// sem storyboard.
int  ltp_storyboard_quadro(const LtpInfo *i, double pos, int *folha, int *col, int *lin);
// "1080p60", "2160p HDR", "720p".
void ltp_qual_rotulo(const LtpQual *q, char *dst, size_t n);
// O indice da escada que toca agora (-1 = nenhum).
int  ltp_qual_atual(const LtpInfo *i);

// AJUSTES -> PEDIDO. Qualidade padrao: 0 Automatica, depois 2160, 1440, 1080,
// 720, 480, 360 (0 = altura da tela). Velocidade: LTP_VEL[i] em centesimos.
int  ltp_altura_do_ajuste(int idx);
extern const int LTP_VEL[LTP_VEL_N];
int  ltp_vel_indice(int cent);
// Idioma do audio: 0 Original (NULL), 1 o da interface (`iface`), depois os
// da lista (en, es, pt, fr, de, it, fil, id).
const char *ltp_audio_lingua(int idx, const char *iface);
// Modo aparelho fraco para o Kotlin: 0 desligado, 1 ligado, 2 = Automatico
// sem GPU fraca (o Kotlin olha a memoria). ajuste: 0 Automatico, 1 Ligado,
// 2 Desligado.
int  ltp_fraco(int ajuste, int gpuFraca);
// O argumento do "resolver": "id|altura|legendas|formato|fraco|itag|audio|traduzir".
void ltp_arg_resolver(char *dst, size_t n, const char *id, int altura, int legendas, int formato,
                      int fraco, int itag, const char *audio, const char *traduzir);

#endif
