// BIBLIOTECA HI-RES LOCAL + MEU SERVIDOR (Subsonic/Navidrome)
// do LegacyMusic Studio (step 6). Um fio de fundo unico, cache em memoria,
// credenciais locais por perfil (legacymusic-server-pN.txt, nunca sincronizadas
// nem gravadas em log) e historico local exclusivo do Studio para faixas loc:/sub:.
#ifndef NV_LMSTUDIO_LIB_H
#define NV_LMSTUDIO_LIB_H
#include "legacytube.h"
#include "lmstudio_core.h"

#define LMS_LIB_MAX    400      // faixas do aparelho e do pendrive
#define LMS_SRV_MAX    6000     // faixas do servidor (~750 bytes cada, so o que ele tem)
#define LMS_HIST_MAX   40
#define LMS_PL_LIST_MAX 24
#define LMS_FONT_TODAS  0
#define LMS_FONT_USB    1
#define LMS_FONT_DISP   2
#define LMS_FONT_SERV   3

typedef struct {
  char id[24];         // chave curta ("loc:..." / "sub:<12-hex>"), cabe em LtItem.id[24]
  char remotoId[64];   // id real no servidor Subsonic/Navidrome
  char capaId[64];     // coverArt id no servidor (URL assinada montada sob demanda)
  char titulo[140];
  char artista[120];
  char album[120];
  char codec[16];
  char pasta[160];
  int  duracao;
  int  bits, hz, kbps, canais;
  int  origem;         // LMS_FONT_USB / LMS_FONT_DISP / LMS_FONT_SERV
  int  ehCue;
  unsigned albumH;     // servidor: o album (hash do id); 0 nas locais
  int  posAlb, posFx;  // servidor: ordem do album (mais novo primeiro) e da faixa nele
  double inicioSeg;
  double duracaoSeg;   // > 0 em faixas .cue com fim conhecido
} LmsFaixa;

typedef struct {
  char nome[120];
  int  nItens;
} LmsPlaylistMeta;

typedef struct {
  char url[256];
  char usuario[96];
  char senha[96];
  char nome[96];
  int  conectado;
  char erro[120];
} LmsServidorCfg;

void lmstudio_lib_iniciar(void);
void lmstudio_lib_escanear_local(int forcar);
void lmstudio_lib_atualizar_servidor(int forcar);

// Permissao de audio local (Android 13+ READ_MEDIA_AUDIO / <=12 READ_EXTERNAL_STORAGE)
// e seletor SAF (OPEN_DOCUMENT_TREE) para pendrives USB e arquivos .cue.
int  lmstudio_lib_permissao_audio(void);     // 1 concedida, 0 precisa pedir
void lmstudio_lib_pedir_permissao_audio(void);
void lmstudio_lib_escolher_pasta_usb(void);
int  lmstudio_lib_consumir_rescan(void);     // 1 se permissao ou pasta SAF acabou de voltar

int  lmstudio_lib_estado_local(void);        // LT_PARADO / LT_CARREGANDO / LT_PRONTO
int  lmstudio_lib_estado_servidor(void);     // LT_PARADO / LT_CARREGANDO / LT_PRONTO / LT_ERRO
unsigned lmstudio_lib_geracao(void);         // muda quando biblioteca/servidor/perfil muda
int  lmstudio_lib_contagens(int *nTotal, int *nUsb, int *nDisp, int *nServ);

// Copia faixas filtradas por fonte (LMS_FONT_*) e opcionalmente so Hi-Res.
int  lmstudio_lib_faixas(int fonte, int soHiRes, LmsFaixa *out, int max);
int  lmstudio_lib_playlists(LmsPlaylistMeta *out, int max);
int  lmstudio_lib_playlist_tocar(int plIdx, LtItem *out, int max);
int  lmstudio_lib_para_ltitem(const LmsFaixa *f, LtItem *dst);

// Devolve URL de capa (local ou Subsonic getCoverArt com salt aleatorio por faixa,
// em cache de RAM por id+geracao; nunca gravada em LtItem/LegaSync/disco).
int  lmstudio_lib_capa_url(const char *id, char *dst, size_t n);

// Historico local exclusivo do Studio para faixas loc:/sub: (nunca vai para V1 nem LegaSync).
void lmstudio_lib_hist_registrar(const LtItem *it);
int  lmstudio_lib_hist(LtItem *out, int max);

// Configuracao do servidor Subsonic/Navidrome (local, nunca sincronizado).
void lmstudio_lib_servidor_obter(LmsServidorCfg *out);
void lmstudio_lib_servidor_salvar(const char *url, const char *usuario, const char *senha, const char *nome);
void lmstudio_lib_servidor_desconectar(void);
void lmstudio_lib_servidor_esquecer(void);       // saiu da conta: o de todos os perfis

// Offsets de letra por musica (ms), persistidos em legacymusic-lyrics-offset-pN.txt.
int  lmstudio_lib_offset_obter(const char *id);
void lmstudio_lib_recarregar(void);              // o historico e os offsets mudaram por fora: rele
void lmstudio_lib_offset_definir(const char *id, int ms);

// Resolvedor externo para lmusica.c (faixas "loc:*" e "sub:*").
int  lmstudio_lib_resolver(const char *id, char *url, size_t nUrl, char *codec, size_t nCodec,
                           int *bits, int *hz, int *kbps, char *origem, size_t nOrigem,
                           double *iniSeg, double *fimSeg);

#endif
