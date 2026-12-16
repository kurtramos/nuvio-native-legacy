// LEGACY ARENA (Nuvio Legacy+ step 5): parte PURA (sem SDL nem rede),
// testada em tests/arena.c.
//
// - Catalogo de ligas da ESPN (site.web.api.espn.com, nunca site.api.espn.com);
// - Leitura de JSON da ESPN: scoreboard, standings, teams e summary;
// - Deteccao de gol / mudanca de placar ao vivo (pisca no destaque);
// - Casamento de jogo com canal de IPTV da pessoa (por times, EPG e emissora);
// - Mascara de placar (modo sem spoiler);
// - Leitura e gravacao dos arquivos de perfil (times seguidos, ligas favoritas,
//   lembretes de jogos).
#ifndef NV_ARENA_TEXTO_H
#define NV_ARENA_TEXTO_H
#include <stddef.h>
#include <time.h>
#include "jogos.h"

#define AR_MAX_JOGOS      240
#define AR_MAX_CLASSIF    32
#define AR_MAX_TIMES_LIGA 64
#define AR_MAX_SEGUIDOS   40
#define AR_MAX_LEMBRETES  40
#define AR_MAX_ESTAT      8
#define AR_MAX_EVENTOS    12

enum { AR_ST_AGENDADO = 0, AR_ST_VIVO = 1, AR_ST_FIM = 2 };

typedef struct {
  const char *esporte;     // slug ESPN: "soccer", "basketball", "tennis", ...
  const char *liga;        // slug ESPN: "eng.1", "nba", ...
  const char *nome;        // nome exibido: "Premier League", "NBA", ...
  int         esp;         // JG_ESP_*
  int         padraoFav;   // 1 = ligada por padrao quando a pessoa ainda nao escolheu
} ArLigaInfo;

int ar_ligas_n(void);
const ArLigaInfo *ar_liga_info(int idx);
int ar_liga_por_slug(const char *esporte, const char *liga);

typedef struct {
  char   id[32];
  int    ligaIdx;
  int    esporte;          // JG_ESP_*
  char   liga[64];
  char   rodada[48];       // "Matchday 21", "Week 14", ""
  int    estado;           // AR_ST_*
  time_t inicio;           // Unix UTC; 0 = desconhecido
  char   relogio[28];      // "67'", "Q3 4:12", "Set 2", "FT"
  char   casa[80], casaSigla[12], casaId[24], casaPlacar[20], casaForma[24];
  char   fora[80], foraSigla[12], foraId[24], foraPlacar[20], foraForma[24];
  char   casaLogo[160], foraLogo[160];
  char   casaCor[10], foraCor[10];
  char   estadio[80];
  int    casaRank, foraRank;
  char   evento[128];      // ultimo gol/lance ou resumo curto
  char   emissoras[160];   // separadas por '|' ("Sky Sports Football|ESPN")
  unsigned placarMudouEm;  // SDL_GetTicks quando o placar mudou (pisca)
  int    mudouLado;        // 1 = casa, 2 = fora, 3 = ambos
} ArJogo;

typedef struct {
  int  pos;
  char id[24], nome[80], sigla[12], logo[160];
  int  jogos, v, e, d, saldo, pontos;
  char forma[24];
} ArClassif;

typedef struct {
  char id[24], nome[80], sigla[12], logo[160], cor[10];
  int  ligaIdx;
} ArTime;

typedef struct {
  char minuto[16];
  char texto[128];
  int  lado;               // 0 = neutro, 1 = casa, 2 = fora
} ArEvento;

typedef struct {
  char     eventoId[32];
  int      nEstat;
  char     estatNome[AR_MAX_ESTAT][40];
  char     estatCasa[AR_MAX_ESTAT][20];
  char     estatFora[AR_MAX_ESTAT][20];
  int      nEventos;
  ArEvento eventos[AR_MAX_EVENTOS];
} ArResumo;

typedef struct {
  char chave[48];          // "<liga>:<id>" ou nome normalizado
  char nome[80];
  char sigla[12];
  int  ligaIdx;
} ArSeguido;

typedef struct {
  char   chave[48];        // id ESPN ou chave do jogo
  char   titulo[160];
  char   liga[64];
  char   casa[80], fora[80];
  time_t inicio;
  int    autoSintonia;     // 1 = sintonizar canal/link ao comecar
  int    disparado;        // 1 = ja avisou (gravado: reiniciar o app nao avisa de novo)
} ArLembrete;

// Um lembrete vale ate 3 h depois do inicio; depois sai da lista.
#define AR_LEMBRETE_VALIDADE_S (3 * 3600)

// Leitura dos JSONs da ESPN (site.web.api.espn.com).
int ar_parse_scoreboard(const char *json, int ligaIdx, ArJogo *out, int max);
int ar_parse_standings(const char *json, ArClassif *out, int max);
int ar_parse_teams(const char *json, int ligaIdx, ArTime *out, int max);
int ar_parse_summary(const char *json, const char *eventoId, ArResumo *out);

// Compara a nova lista com a anterior: se um jogo ao vivo mudou de placar,
// marca placarMudouEm = agoraMs e mudouLado. Devolve quantos mudaram.
int ar_detectar_gol(const ArJogo *ant, int nAnt, ArJogo *novo, int nNovo, unsigned agoraMs);

// Casa um jogo com a lista de canais da IPTV (nome do canal + programa atual
// do EPG, se houver). Devolve o indice do melhor canal, ou -1 se nenhum casou.
// `porEpg` (opcional) recebe 1 quando casou pelo titulo do jogo no canal/EPG,
// 0 quando casou pela emissora. A emissora so casa com o nome INTEIRO do canal
// (sem prefixo de pais nem selo de qualidade): "FOX" casa "US: FOX HD", nunca
// "Fox News"; "NBC" nunca casa "CNBC"; "ESPN" nunca casa "ESPN 2".
int ar_casar_iptv(const ArJogo *j, const char *const *canaisNome,
                  const char *const *canaisEpg, int nCanais, int *porEpg);

// Mascara placar no modo sem spoiler (esconder != 0 -> "•").
void ar_mascarar_placar(int esconder, const char *placar, char *dst, size_t n);

// Formata a posicao de tabela sem idioma ("#8") ou "".
void ar_ord_pos(int pos, char *dst, size_t n);

// Serializacao dos arquivos de perfil (texto separado por TAB, uma linha por item).
char *ar_seguidos_texto(const ArSeguido *v, int n);
int   ar_seguidos_ler(const char *txt, ArSeguido *out, int max);
char *ar_ligas_fav_texto(const unsigned char *fav, int nLigas);
int   ar_ligas_fav_ler(const char *txt, unsigned char *fav, int nLigas);
char *ar_lembretes_texto(const ArLembrete *v, int n);
int   ar_lembretes_ler(const char *txt, ArLembrete *out, int max);
// Tira os lembretes com inicio ha mais de AR_LEMBRETE_VALIDADE_S. Devolve o novo n.
int   ar_lembretes_podar(ArLembrete *v, int n, time_t agora);

// Team Hub: 1 = id ESPN so de digitos (o que vai na URL /teams/<id>/schedule).
int  ar_id_numerico(const char *s);
// Chave do time unica entre ligas ("<ligaIdx>:<id>"): ids da ESPN repetem
// entre ligas (NBA/NFL/MLB 1-30).
void ar_chave_time(int ligaIdx, const char *teamId, char *dst, size_t n);
// A temporada inteira do /schedule vira uma janela: ordena por inicio e deixa
// os `maxPassados` jogos encerrados mais recentes e os `maxFuturos` proximos
// (agendado ha mais de 2 dias sem jogar = adiado, sai). Devolve o novo n.
int  ar_janela_time(ArJogo *v, int n, time_t agora, int maxPassados, int maxFuturos);
// 1 = ao vivo, ou agendado para comecar em ate `janelaSeg` (ou atrasado ate 3 h).
int  ar_jogo_iminente(const ArJogo *g, time_t agora, int janelaSeg);

#endif
