// BIBLIOTECA HI-RES LOCAL + MEU SERVIDOR (Subsonic/Navidrome/Jellyfin)
// do LegacyMusic Studio (step 6). Um fio de fundo unico, cache em memoria,
// credenciais locais por perfil (legacymusic-server-pN.txt, nunca sincronizadas
// nem gravadas em log).
#ifndef NV_LMSTUDIO_LIB_H
#define NV_LMSTUDIO_LIB_H
#include "legacytube.h"
#include "lmstudio_core.h"

#define LMS_LIB_MAX   400
#define LMS_FONT_TODAS  0
#define LMS_FONT_USB    1
#define LMS_FONT_DISP   2
#define LMS_FONT_SERV   3

typedef struct {
  char id[64];
  char url[1024];
  char titulo[140];
  char artista[120];
  char album[120];
  char capa[512];
  char codec[16];
  char pasta[160];
  int  duracao;
  int  bits, hz, kbps, canais;
  int  origem;       // LMS_FONT_USB / LMS_FONT_DISP / LMS_FONT_SERV
  int  ehCue;
  double inicioSeg;
} LmsFaixa;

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

int  lmstudio_lib_estado_local(void);     // LT_PARADO / LT_CARREGANDO / LT_PRONTO
int  lmstudio_lib_estado_servidor(void);  // LT_PARADO / LT_CARREGANDO / LT_PRONTO / LT_ERRO
int  lmstudio_lib_contagens(int *nTotal, int *nUsb, int *nDisp, int *nServ);

// Copia faixas filtradas por fonte (LMS_FONT_*) e opcionalmente so Hi-Res (FLAC/ALAC/WAV/bits>=24).
int  lmstudio_lib_faixas(int fonte, int soHiRes, LmsFaixa *out, int max);
int  lmstudio_lib_para_ltitem(const LmsFaixa *f, LtItem *dst);

// Configuracao do servidor Subsonic/Navidrome/Jellyfin (local, nunca sincronizado).
void lmstudio_lib_servidor_obter(LmsServidorCfg *out);
void lmstudio_lib_servidor_salvar(const char *url, const char *usuario, const char *senha, const char *nome);
void lmstudio_lib_servidor_desconectar(void);

// Offsets de letra por musica (ms), persistidos em legacymusic-lyrics-offset-pN.txt.
int  lmstudio_lib_offset_obter(const char *id);
void lmstudio_lib_offset_definir(const char *id, int ms);

// Resolvedor externo para lmusica.c (faixas "loc:*" e "sub:*").
int  lmstudio_lib_resolver(const char *id, char *url, size_t nUrl, char *codec, size_t nCodec,
                           int *bits, int *hz, int *kbps, char *origem, size_t nOrigem, double *iniSeg);

#endif
