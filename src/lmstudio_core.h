// NUCLEO PURO DO LEGACYMUSIC STUDIO (step 6): sem SDL, sem GL, sem rede.
// Testado em tests/lmstudio.c (rodado no CI):
//   - 16 acabamentos de vinil (paleta de cor + brilho);
//   - parser de folhas .cue (PERFORMER, TITLE, FILE, TRACK, INDEX 01 MM:SS:FF);
//   - parser de playlists locais .m3u / .m3u8 / .pls;
//   - cliente Subsonic 1.16.1 puro (MD5 token, montagem de URLs, parse JSON);
//   - romanizacao de letras (Hangul, Hiragana/Katakana, Cirilico);
//   - deslocamento de tempo da letra por musica (offset em ms);
//   - extracao de cores da capa (acento, brilho, fundo) e selos Hi-Res.
#ifndef NV_LMSTUDIO_CORE_H
#define NV_LMSTUDIO_CORE_H
#include <stddef.h>

#define LMS_VINIL_N     16
#define LMS_CUE_MAX     99
#define LMS_PL_MAX      200
#define LMS_OFF_MAX     256
#define LMS_ALBUM_MAX   120
#define LMS_FAIXA_MAX   200

typedef struct {
  float r, g, b;       // cor principal do vinil
  float gr, gg, gb;    // destaque dos sulcos
  float ar, ag, ab;    // cor de realce/rotulo
  int   padrao;        // 0 solido, 1 prismatico, 2 disco ilustrado, 3 carbono riscado
} LmsVinil;

extern const LmsVinil LMS_VINIL[LMS_VINIL_N];

typedef struct {
  float acento[3];     // destaque claro legivel sobre fundo escuro
  float brilho[3];     // halo suave atras do card / vinil
  float fundo[3];      // tom escuro do fundo
} LmsPaleta;

// Extrai (acento, brilho, fundo) a partir dos 16x16 RGBA de tex_cores.
// Se px16 == NULL ou monocromatico, devolve o verde-menta padrao do Studio.
void lms_cores_capa(const unsigned char *px16, LmsPaleta *out);

// Formata selo curto ("FLAC 24/96", "OPUS 256") ou longo ("FLAC · 24-bit · 96 kHz · Stereo").
void lms_badge_qualidade(const char *codec, int bits, int hz, int kbps, int canais,
                         int longo, char *dst, size_t n);

// --- Caminho do audio (Studio 2): nota de fidelidade 0..100 -----------------------
// O que o painel "Caminho do audio" sabe da musica atual. 0 / -1 = desconhecido.
typedef struct {
  const char *codec;   // "flac", "opus", "mp3"... (lms_codec_sem_perdas decide)
  int bits, hz, kbps;  // da fonte
  int eq;              // equalizador valendo na musica
  int reforco;         // reforco / normalizacao de volume ligados
  int saidaHz;         // taxa do AudioTrack (0 = ainda nao abriu)
  int saidaBits;       // bits do PCM que sai (0 = desconhecido)
} LmsCaminho;
enum { LMS_FID_BITPERFEITO = 0, LMS_FID_HIRES, LMS_FID_SEMPERDAS, LMS_FID_ALTA, LMS_FID_COMPRIMIDO };
// 1 se o codec e sem perdas (FLAC, ALAC, WAV/PCM, AIFF, APE, WavPack, DSD, TTA).
int lms_codec_sem_perdas(const char *codec);
// 1 quando a saida roda noutra taxa que a fonte (as duas conhecidas).
int lms_caminho_reamostra(const LmsCaminho *c);
// A nota (0..100) e o veredito (LMS_FID_*). Regra (simples, de proposito):
//   comeca em 100;
//   fonte com perdas: teto de 75 (>= 256 kbps), 70 (>= 160), 65 (>= 128) ou 60;
//   equalizador ou reforco/normalizacao ligados: -10;
//   reamostragem (taxa de saida != da fonte): -12;
//   fonte de 24 bits saindo em 16 bits: -8.
// Veredito: 100 sem perdas = Bit-perfect; sem perdas Hi-Res (>= 24 bits ou
// > 48 kHz) com >= 80 = Hi-Res; sem perdas = Sem perdas; com perdas com >= 65 =
// Alta qualidade; o resto = Comprimido.
int lms_fidelidade(const LmsCaminho *c, int *veredito);

// --- .cue -------------------------------------------------------------------------
typedef struct {
  int   num;
  char  titulo[140];
  char  artista[120];
  char  arquivo[260];
  double inicioSeg;
  double duracaoSeg;   // 0 para a ultima faixa (ate o fim do arquivo)
} LmsCueFaixa;

int lms_cue_parse(const char *texto, char *albumOut, size_t nAlbum,
                  char *artistaOut, size_t nArtista,
                  LmsCueFaixa *out, int max);

// --- .m3u / .m3u8 / .pls ----------------------------------------------------------
typedef struct {
  char caminho[512];
  char titulo[160];
  int  duracao;
} LmsPlItem;

int lms_playlist_parse(const char *texto, LmsPlItem *out, int max);

// --- Subsonic API 1.16.1 (Navidrome / Jellyfin / Subsonic) ------------------------
void lms_md5_hex(const char *texto, char out[33]);
// Gera um salt aleatorio (>= 12 hex) por requisicao (/dev/urandom com fallback).
void lms_subsonic_salt(char out[17]);
// Codifica componente de query/parametro (RFC 3986).
void lms_url_enc(const char *s, char *dst, size_t n);
// Monta file:// percent-encoded a partir de diretorio e arquivo (normaliza '\' -> '/').
void lms_file_uri(const char *dir, const char *arq, char *dst, size_t n);
// Gera chave curta estavel (ex.: "sub:<12-hex>" / "loc:<12-hex>", <= 16 chars, cabe em LtItem.id[24]).
void lms_id_curto(const char *prefixo, const char *chave, char *dst, size_t n);

// Monta URL Subsonic com autenticacao por token (u, t=md5(senha+salt), s=salt).
// Se salt for NULL ou vazio, gera salt aleatorio. `extra` opcional. Devolve 1 se ok.
int lms_subsonic_url(const char *base, const char *usuario, const char *senha,
                     const char *salt, const char *metodo, const char *extra,
                     char *dst, size_t n);

typedef struct {
  char id[64];
  char nome[140];
  char artista[120];
  char capaId[64];
  int  faixas;
  int  duracao;
  int  ano;
} LmsSubAlbum;

typedef struct {
  char id[64];
  char titulo[140];
  char artista[120];
  char album[120];
  char capaId[64];
  char sufixo[16];     // "flac", "mp3", "opus", "alac", "wav"
  int  duracao;
  int  kbps;
  int  bits;
  int  hz;
  int  canais;
} LmsSubFaixa;

// 1 se status == "ok", 0 caso contrario.
int lms_subsonic_ping_ok(const char *json);
int lms_subsonic_parse_albuns(const char *json, LmsSubAlbum *out, int max);
int lms_subsonic_parse_faixas(const char *json, LmsSubFaixa *out, int max);

// --- Romanizacao de letras (Hangul, Hiragana/Katakana, Cirilico) ------------------
void lms_romanizar(const char *src, char *dst, size_t n);

// --- Deslocamento de tempo da letra por musica (ms) -------------------------------
typedef struct { char id[64]; int ms; } LmsOffset;
typedef struct { LmsOffset v[LMS_OFF_MAX]; int n; } LmsOffsets;

void lms_offsets_ler(const char *texto, LmsOffsets *o);
void lms_offsets_gravar(const LmsOffsets *o, char *dst, size_t n);
int  lms_offsets_obter(const LmsOffsets *o, const char *id);
void lms_offsets_definir(LmsOffsets *o, const char *id, int ms);

#endif
