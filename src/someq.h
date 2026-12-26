// O EQUALIZADOR DO LEGACY+ (step 3), a parte pura: predefinicoes, o estado
// salvo por perfil, a curva que a tela desenha e o vetor que vai para o
// Kotlin. Nada de GL, rede ou JNI aqui (tests/someq.c).
//
// O SOM EM SI e do Kotlin (EqMath.kt / GanhoAudioProcessor.kt): 10 bandas
// (31 Hz .. 16 kHz, +-12 dB; picos com Q ~1 oitava e prateleiras nas pontas),
// Graves (prateleira a 100 Hz) e Agudos (10 kHz), pre-amplificacao, o
// reforco de volume do LegacyTube, a normalizacao da LegacyMusic e um
// limitador suave. So PCM: audio em bitstream (passthrough AC3/E-AC3/DTS)
// nunca passa pelo processador. A curva daqui usa a mesma conta (o "Audio EQ
// Cookbook"), entao o que a tela mostra e o que se ouve.
//
// "USAR EM": o equalizador vale para a LegacyMusic, o LegacyTube e/ou os
// filmes e series (bits SEQ_USO_*). O contexto da reproducao (SOM_CTX_*) e
// decidido em som.c quando o video abre.
#ifndef NV_SOMEQ_H
#define NV_SOMEQ_H
#include <stddef.h>

#define SEQ_BANDAS 10
#define SEQ_MAX_DB 12

enum { SEQ_PLANO = 0, SEQ_GRAVES_P, SEQ_VOZ, SEQ_ROCK, SEQ_POP, SEQ_CLASSICA, SEQ_NOITE, SEQ_PERSONALIZADO,
       SEQ_N_PRESETS };
enum { SEQ_USO_MUSICA = 1, SEQ_USO_TUBE = 2, SEQ_USO_FILMES = 4, SEQ_USO_TODOS = 7 };
enum { SOM_CTX_FILMES = 0, SOM_CTX_TUBE = 1, SOM_CTX_MUSICA = 2 };

typedef struct {
  int ligado;                 // 1 = ligado
  int preset;                 // SEQ_*
  int banda[SEQ_BANDAS];      // dB, -12..12
  int preamp;                 // dB, -12..12
  int graves, agudos;         // dB, -12..12
  int limitador;              // 1 = ligado
  int uso;                    // SEQ_USO_* (bits)
} SomEq;

// O vetor para NvPlayer.som (SomAjuste no Kotlin): dez avos de dB nos ganhos.
enum { SOMV_EQ = 0, SOMV_PREAMP = 1, SOMV_BANDA0 = 2, SOMV_GRAVES = 12, SOMV_AGUDOS = 13,
       SOMV_LIMITADOR = 14, SOMV_REFORCO = 15, SOMV_NORMALIZAR = 16, SOMV_PULAR_SILENCIO = 17,
       SOMV_MUSICA = 18,   // qual musica toca (0 = nenhuma): o volume e um so por musica
       SOMV_N = 19 };

extern const int SEQ_FREQ[SEQ_BANDAS];

void someq_padrao(SomEq *e);               // ligado, Plano, limitador ligado, usar em tudo
// Aplica a predefinicao `p` (bandas, graves, agudos). Personalizado nao muda nada.
void someq_preset(SomEq *e, int p);
const char *someq_preset_nome(int p);      // em portugues (a tela passa por i18n)
// A predefinicao cujos valores sao exatamente os de `e` (bandas, graves e
// agudos), ou SEQ_PERSONALIZADO.
int  someq_preset_igual(const SomEq *e);
// Mexer numa banda (ou graves/agudos) vira Personalizado, se sair da predefinicao.
void someq_definir_banda(SomEq *e, int banda, int db);
void someq_definir_graves(SomEq *e, int db);
void someq_definir_agudos(SomEq *e, int db);
int  someq_plano(const SomEq *e);          // nenhum ganho em lugar nenhum
int  someq_vale(const SomEq *e, int ctx);  // ligado e "Usar em" inclui o contexto

// A curva em dB na frequencia `f` (Hz) a taxa `fs`, com os valores em float
// (a tela anima os controles). `b` = 10 bandas, depois graves e agudos. Sem pre-amp.
double someq_curva_db(const float b[SEQ_BANDAS + 2], double f, double fs);

// O vetor efetivo do contexto: o equalizador so se vale nele; o reforco em dB
// (LegacyTube), a normalizacao e o pular silencio (LegacyMusic) ja escolhidos
// pelo chamador para o contexto.
void someq_vetor(const SomEq *e, int ctx, int reforcoDb, int normalizar, int pularSilencio, int v[SOMV_N]);

// Arquivo por perfil ("chave valor" por linha). Ler comeca do padrao e
// ignora o que nao conhece; o texto cabe em 400 bytes.
void someq_ler(SomEq *e, const char *txt);
size_t someq_texto(const SomEq *e, char *dst, size_t n);

#endif
