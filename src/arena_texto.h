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
#define AR_MAX_LIGAS      64
#define AR_MAX_SESSOES    16
#define AR_MAX_PH_LIGAS   6

enum { AR_ST_AGENDADO = 0, AR_ST_VIVO = 1, AR_ST_FIM = 2 };
enum { AR_FONTE_ESPN = 0, AR_FONTE_TSDB = 1, AR_FONTE_PH_BASKET = 2, AR_FONTE_PH_VOLLEY = 3, AR_FONTE_PH_EPG = 4 };
enum { AR_EV_PADRAO = 0, AR_EV_CORRIDA = 1, AR_EV_LUTA = 2, AR_EV_TENIS = 3 };

typedef struct {
  const char *esporte;     // slug ESPN ou identificador: "soccer", "basketball", ...
  const char *liga;        // slug ESPN ou PH: "eng.1", "nba", "motogp", "ph.pba", ...
  const char *nome;        // nome exibido: "Premier League", "NBA", "PBA", ...
  int         esp;         // JG_ESP_*
  int         padraoFav;   // 1 = ligada por padrao quando a pessoa ainda nao escolheu
  int         fonte;       // AR_FONTE_*
  int         ehPh;        // 1 = aparece na aba PH Sports
  const char *extId;       // id TheSportsDB ("4407", "5708") ou nome busca API-Sports
} ArLigaInfo;

int ar_ligas_n(void);
const ArLigaInfo *ar_liga_info(int idx);
int ar_liga_por_slug(const char *esporte, const char *liga);

typedef struct {
  char   id[32];
  int    ligaIdx;
  int    esporte;          // JG_ESP_*
  int    tipoEvento;       // AR_EV_* (corrida, luta, tenis, padrao)
  int    somenteAgenda;    // 1 = TheSportsDB (agenda e resultados, sem tempo ao vivo)
  int    fonteApiSports;   // 1 = placar via chave API-Sports do usuario
  char   liga[64];
  char   rodada[48];       // "Matchday 21", "Week 14", "UFC 312", ""
  int    estado;           // AR_ST_*
  time_t inicio;           // Unix UTC; 0 = desconhecido
  time_t fim;              // Unix UTC fim (EPG PH); 0 = desconhecido
  char   relogio[28];      // "67'", "Q3 4:12", "Lap 34/58", "FT"
  char   casa[80], casaSigla[12], casaId[24], casaPlacar[20], casaForma[24];
  char   fora[80], foraSigla[12], foraId[24], foraPlacar[20], foraForma[24];
  char   casaLogo[160], foraLogo[160];
  char   casaCor[10], foraCor[10];
  char   casaCor2[10], foraCor2[10];   // the second colour of the team ("alternateColor")
  char   estadio[80];
  int    casaRank, foraRank;
  char   evento[128];      // ultimo gol/lance ou top 3 pilotos / resumo curto
  char   emissoras[160];   // separadas por '|' ("Sky Sports Football|ESPN")
  unsigned placarMudouEm;  // SDL_GetTicks quando o placar mudou (pisca)
  int    mudouLado;        // 1 = casa, 2 = fora, 3 = ambos
  // Corridas (F1/IndyCar/NASCAR): top 3 para o cartao ao vivo
  char   piloto[3][40];
  char   pilotoGap[3][20];
  char   pilotoCor[3][10];
  int    nPilotos;
  int    nSessoes;         // numero de sessoes/lutas no evento
  // MINHA ARENA (22/12/2026): o que o scoreboard ja traz, sem baixar o summary:
  // parciais por periodo, o cestinha/artilheiro de cada lado, o ultimo lance e
  // a chance de vitoria da casa (situation.lastPlay.probability).
  int    nPer;
  char   casaPer[8][6], foraPer[8][6];
  char   casaLider[48], foraLider[48];   // "G. Antetokounmpo 24"
  char   casaRec[16], foraRec[16];       // campanha ("19-9"), records[0].summary
  char   ultimoLance[120];
  int    temChance, chanceCasa;          // chanceCasa 0..100 quando temChance
} ArJogo;

// Sessao de corrida (FP1/FP2/FP3/Quali/Sprint/Race) ou luta de card (UFC/PFL).
typedef struct {
  char   nome[48];         // "Practice 1", "Qualifying", "Race", "Main Event", "Middleweight"
  int    estado;           // AR_ST_*
  time_t inicio;
  char   relogio[28];      // "Lap 34/58", "Round 2"
  char   casa[64];         // lutador 1 ou lider / vencedor ("Verstappen")
  char   fora[64];         // lutador 2 ou resultado ("Pole: Verstappen", "Norris P1")
  char   peso[24];         // categoria peso ("MIDDLEWEIGHT", "STRAW", "")
  int    ehPrincipal;      // 1 = Main Event ou Race
  int    ehPrelim;         // 1 = Prelim bout
} ArSessao;

typedef struct {
  char     eventoId[32];
  char     titulo[96];     // "Abu Dhabi Grand Prix", "UFC 312"
  char     subtitulo[128]; // "Yas Marina · Round 24"
  int      tipoEvento;     // AR_EV_CORRIDA ou AR_EV_LUTA
  int      nSessoes;
  int      nPrelimsExtra;  // lutas preliminares alem de AR_MAX_SESSOES (se houver)
  ArSessao sessoes[AR_MAX_SESSOES];
} ArMultiEvento;

// Fontes editaveis por liga PH (canais YouTube + pagina Facebook).
typedef struct {
  char ligaSlug[24];       // "ph.pba", "ph.mpbl", "ph.pvl", "ph.uaap", "ph.pfl"
  char ytCanais[256];      // URLs de canais YouTube separados por '|'
  char fbUrl[160];         // URL da pagina Facebook ("https://www.facebook.com/...")
} ArPhFonte;

typedef struct {
  int  pos;
  char id[24], nome[80], sigla[12], logo[160];
  int  jogos, v, e, d, saldo, pontos;
  char forma[24];
  char grupo[40];          // conferencia/divisao ("Western Conference", "East", "")
  char pct[8], gb[8];      // aproveitamento e jogos atras (NBA, NFL, MLB...): ".621", "3.5"; "" no futebol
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

// --- CENTRAL DA PARTIDA (dono, 22/12/2026: "tudo da ESPN na Arena, sem abrir
// o app da ESPN") -----------------------------------------------------------
// O MESMO /summary do ArResumo, lido inteiro: lances (plays, ou commentary no
// futebol), box score por atleta, estatisticas dos times, lideres, chance de
// vitoria, parciais por periodo, ultimos 5, serie da temporada, lesoes,
// classificacao, local/publico/arbitros, TV e videos. Tudo o que o esporte nao
// manda fica vazio e a aba some. Tamanho fixo (~90 KB): mora no heap.
#define AR_P_JOGADAS   400   // os mais recentes
#define AR_P_ATLETAS   18
#define AR_P_COLS      16
#define AR_P_ESTAT     28
#define AR_P_LIDERES   4
#define AR_P_WP        160
#define AR_P_VIDEOS    8
#define AR_P_LESOES    8
#define AR_P_PERIODOS  10
#define AR_P_SERIE     4
#define AR_P_CLASSIF   12
#define AR_P_TIROS     260   // arremessos com o lugar (NBA ~180 por jogo)

typedef struct {
  char rel[12];            // "8:40", "90'+3'"
  char texto[140];
  int  periodo;            // 1.. (0 = nao se sabe)
  int  lado;               // 0 neutro, 1 casa, 2 fora
  int  pontos;             // scoreValue (0 = nao pontuou)
  int  marca;              // 1 = lance de pontos/gol
  int  placarCasa, placarFora;   // -1 = nao veio
} ArJogada;

// Um arremesso (basquete) ou chute (hoquei) com o lugar, ja na quadra da tela: pes a
// partir do centro x 10, x -470..470 no comprimento, z -250..250 na largura. A casa
// ataca sempre a ESQUERDA e o visitante a direita, seja qual for o periodo.
typedef struct {
  short x, z;
  unsigned char lado;      // 1 casa, 2 fora
  unsigned char feito;     // 1 = cesta/gol
  unsigned char pontos;    // tentados (2, 3; 1 no hoquei)
  unsigned char periodo;
  short ordem;             // 0..1000: onde o lance cai no jogo inteiro (a onda da chance)
  short placarCasa, placarFora;
  char  rel[8];
  char  texto[96];
} ArTiro;

typedef struct {
  char nome[32], pos[6], camisa[4];
  int  titular, naoJogou;
  char est[AR_P_COLS][10];
} ArAtleta;

typedef struct {
  char nome[32], status[16], tipo[24];
} ArLesao;

typedef struct {
  char id[16], sigla[8], nome[40], curto[24], cor[8], recorde[16], logo[160];
  char placar[8];
  int  nPer;
  char per[AR_P_PERIODOS][6];
  int  nAtl;
  ArAtleta atl[AR_P_ATLETAS];
  char tot[AR_P_COLS][10];
  int  nLes;
  ArLesao les[AR_P_LESOES];
  char forma[8];           // ultimos 5: "WWLWL" (lastFiveGames)
  int  nLid;
  char lidCat[AR_P_LIDERES][28], lidNome[AR_P_LIDERES][32], lidVal[AR_P_LIDERES][12];
} ArPartLado;

typedef struct {
  time_t quando;           // 0 = nao se sabe
  int    feito;            // 1 = encerrado (placar vale)
  char   titulo[48];       // "BKN 99-79 POR" ou "POR vs BKN"
} ArSerieJogo;

typedef struct {
  char time[56], vd[24], atras[8];
  int  destaque;           // 1 = um dos dois times do jogo
  int  cab;                // 1 = linha de titulo do grupo ("Northwest")
} ArClassLinha;

typedef struct {
  char titulo[120], dur[16], thumb[200], url[300];
} ArVideo;

typedef struct {
  char   eventoId[32];
  int    estado;           // AR_ST_*
  char   relogio[28];      // "8:40 - 4th"
  int    periodo;
  ArPartLado lado[2];      // 0 = casa, 1 = fora
  int    nCols;
  char   col[AR_P_COLS][8];        // MIN PTS FG 3PT ... (do box score)
  int    nEst;
  char   estNome[AR_P_ESTAT][32], estCasa[AR_P_ESTAT][16], estFora[AR_P_ESTAT][16];
  int    nJog, jogTotal;   // jogTotal = quantos vieram (guardados os ultimos nJog)
  ArJogada jog[AR_P_JOGADAS];      // do mais antigo ao mais novo
  int    nTiro, tiroGelo;          // tiroGelo = 1: rinque de hoquei
  ArTiro tiro[AR_P_TIROS];         // do mais antigo ao mais novo (os ultimos)
  int    nWp;
  unsigned char wp[AR_P_WP];       // chance da CASA, 0..100, amostrada
  unsigned char wpPer[AR_P_WP];    // periodo de cada amostra (0 = nao se sabe)
  char   local[64], cidade[64], juizes[120], tv[120];
  int    publico;
  char   serie[64];
  int    nSerie;
  ArSerieJogo serieJogos[AR_P_SERIE];
  char   classifTit[56];
  int    nClass;
  ArClassLinha classif[AR_P_CLASSIF];
  int    nVid;
  ArVideo vid[AR_P_VIDEOS];
} ArPartida;

// DESTAQUES AGORA (Minha Arena, 22/12/2026): os videos do /news da liga (os
// itens "Media", com os times nas categorias). O link do video vem depois, de
// /v1/video/clips/<id> (content.core.api.espn.com), so quando a pessoa escolhe.
typedef struct {
  char   id[24];
  char   titulo[120];
  char   thumb[200];
  char   times[2][48];       // nomes como a ESPN escreve ("Phoenix Suns")
  int    nTimes;
  time_t quando;             // publicado (UTC); 0 = nao se sabe
  int    ligaIdx;
} ArClipe;
int ar_parse_noticias_clipes(const char *json, int ligaIdx, ArClipe *out, int max);
// A URL do mp4 (HD, senao a padrao) e a duracao (s) de um clipe. 1 = achou.
int ar_parse_clipe_url(const char *json, char *url, size_t n, int *duracao);

// Le o /summary inteiro em `out` (zerado aqui). 1 quando veio o cabecalho
// (os dois times); 0 quando o JSON nao e de um jogo.
int ar_parse_partida(const char *json, const char *eventoId, ArPartida *out);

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
// O PROXIMO JOGO de um time na agenda (/schedule): o ao vivo, senao o
// agendado mais cedo que ainda nao passou de 12 h (adiados antigos ficam fora).
// Devolve o indice em `v` ou -1.
int  ar_proximo_do_time(const ArJogo *v, int n, time_t agora);
int  ar_janela_time(ArJogo *v, int n, time_t agora, int maxPassados, int maxFuturos);
// 1 = ao vivo, ou agendado para comecar em ate `janelaSeg` (ou atrasado ate 3 h).
int  ar_jogo_iminente(const ArJogo *g, time_t agora, int janelaSeg);

// --- Step 7 (Legacy Arena 2): multi-competicao, TheSportsDB, API-Sports, PH EPG ---

// Le todas as sessoes de corrida (FP1..3, Quali, Sprint, Race) ou lutas de card
// (Main Event, Main Card, Prelims) de um scoreboard/summary JSON da ESPN.
int  ar_parse_multi_comp(const char *json, const char *eventoId, int esp, ArMultiEvento *out);

// Le eventos de TheSportsDB (eventsnextleague.php / eventspastleague.php)
// para MotoGP (4407) e Philippines Football League (5708). Agenda e resultados.
int  ar_parse_thesportsdb(const char *json, int ligaIdx, ArJogo *out, int max);

// API-Sports (v1.basketball.api-sports.io / v1.volleyball.api-sports.io).
// 1 = resposta contem campo "errors" nao vazio (nunca guardar em cache).
int  ar_apisports_tem_erro(const char *json);
// Acha o id numerico da liga em /leagues?country=Philippines (ex.: "PBA", "MPBL", "PVL").
int  ar_parse_apisports_liga_id(const char *json, const char *siglaLiga);
// Le jogos de /games?league=<id>&date=<YYYY-MM-DD> (ehVolei: 0=basquete, 1=volei).
int  ar_parse_apisports_jogos(const char *json, int ligaIdx, int ehVolei, ArJogo *out, int max);
// Le x-ratelimit-requests-remaining e x-ratelimit-requests-limit dos cabecalhos HTTP.
// Devolve 1 se encontrou o cabecalho restante.
int  ar_parse_apisports_cota(const char *cabecalhos, int *restantes, int *limite);

// Filtra eventos para um dia local especifico (diaOffset: -1 ontem, 0 hoje, 1 amanha).
int  ar_filtrar_dia(ArJogo *v, int n, time_t agora, int diaOffset);

// 1 = URL HTTPS valida de facebook.com / fb.watch (aceita para abrir ou gerar QR).
int  ar_fb_url_valida(const char *url);

// Extrai jogos de PH Sports (PBA, MPBL, PVL, UAAP, PFL) dos titulos de EPG/canais
// de IPTV da pessoa (ex.: "PBA: San Miguel vs Ginebra" no One Sports).
typedef struct {
  const char *canalNome;
  const char *epgTitulo;
  time_t      inicio;
  time_t      fim;
} ArEpgEntrada;
int  ar_extrair_epg_ph(const ArEpgEntrada *entradas, int nEntradas, time_t agora, ArJogo *out, int max);
void ar_epg_ph_recalcular_estado(ArJogo *j, time_t agora);

// Fontes editaveis por liga PH (YouTube live + Facebook), gravadas localmente.
int   ar_ph_fontes_padrao(ArPhFonte *out, int max);
char *ar_ph_fontes_texto(const ArPhFonte *v, int n);
int   ar_ph_fontes_ler(const char *txt, ArPhFonte *out, int max);

#endif
