// A CONTA DO YOUTUBE na LegacyTube e na LegacyMusic: inscricoes, playlists e
// videos curtidos da pessoa, pela YouTube Data API v3. So LEITURA e a
// inscricao; tocar continua com o NewPipe (LegacyTube.kt), sem conta.
//
// LOGIN: a linha "Conta do YouTube" dos Ajustes, um login proprio so com o
// escopo youtube (legadrive.h, LGD_YOUTUBE; o Google recusa pedir junto com o
// Drive). O token fica nesta TV (ytconta-token.txt) e nunca vai pela conta
// Nuvio nem pelo LegaSync. Um login antigo com os dois escopos passa sozinho.
//
// COTA (10.000 unidades/dia por projeto): listas custam 1 unidade por pagina,
// inscrever/cancelar 50. A leitura completa (canal, inscricoes ate 500,
// playlists ate 100, curtidos ate 200) fica em ~17 unidades e acontece no
// maximo a cada 30 min (ou quando a pessoa pede de novo, nunca mais que uma vez
// por minuto). Os itens de uma playlist so quando ela e aberta (ate 200).
//
// CACHE: na memoria e em ytconta.txt (desta TV; o LegaSync nao leva), com a
// hora da leitura: a Biblioteca aparece na hora, a rede atualiza por tras.
//
// INSCRICOES nos dois sentidos: as da conta entram na biblioteca do
// LegacyTube (ltbib.h) com a marca `conta`; as locais ficam. Inscrever ou
// cancelar no LegacyTube chama a API tambem (precisa do id da inscricao: o
// mapa canal -> inscricao vem da leitura). Erro: aviso curto e a biblioteca
// volta a bater com a conta.
//
// PRIVACIDADE: os ids do YouTube daqui seguem o caminho do LegacyTube (yt:),
// que nunca chega ao progresso da conta Nuvio, ao Trakt nem ao Discord.
//
// Fio da tela: tudo, menos a rede (fio proprio). A parte pura (ytconta_texto.c)
// e testada em tests/ytconta.c.
#ifndef NV_YTCONTA_H
#define NV_YTCONTA_H
#include <stddef.h>
#include "legacytube.h"

#define YTC_SUBS      500
#define YTC_LISTAS    100
#define YTC_CURTIDOS  200
#define YTC_ITENS     200
#define YTC_MUSICA    10     // snippet.categoryId "10" = Music

typedef struct { char canalId[32], subId[64], nome[100], avatar[200]; } YtcCanal;
typedef struct { char id[48], titulo[150], capa[200]; int n; } YtcLista;
typedef struct {
  char id[16], titulo[200], canal[100], canalId[32];
  long dur;            // segundos; 0 desconhecida
  long long quando;    // publicacao, segundos Unix; 0 desconhecida
  int cat;             // categoryId; 0 desconhecida
} YtcVideo;

// O que a leitura completa traz (e o que vai para ytconta.txt).
typedef struct {
  long long quando;                 // hora da ultima leitura completa (s Unix); 0 nunca
  char meuId[32], meuNome[150];     // o canal da conta (channels.list mine=true)
  YtcCanal subs[YTC_SUBS];   int nSubs, subsCompleta;   // completa: todas as paginas vieram
  YtcLista listas[YTC_LISTAS]; int nListas;
  YtcVideo curtidos[YTC_CURTIDOS]; int nCurtidos;
  int cotaDia;                      // dia (desde 1970) do ultimo aviso de cota
  int apiAvisada;                   // o aviso "ative a YouTube Data API v3" ja saiu
} YtcCache;

enum { YTC_NADA = 0, YTC_CARREGANDO = 1, YTC_PRONTO = 2, YTC_ERRO = 3 };
// Erros da API (ytc_erro).
enum { YTC_E_NADA = 0, YTC_E_TOKEN, YTC_E_COTA, YTC_E_API, YTC_E_ESCOPO, YTC_E_OUTRO };

// --- fio da tela --------------------------------------------------------------
int  ytconta_ligada(void);            // a Conta do YouTube desta TV esta ligada
// Todo quadro (app.c): aplica o que a rede trouxe (inscricoes na biblioteca,
// avisos) e esquece tudo quando a conta sai. Barato quando nada mudou.
void ytconta_passo(void);
// Outra pessoa entrou nesta TV (depois de lgd_esquecer_youtube): nada do que a conta de quem
// saiu trouxe fica, na memoria nem no disco. O passo so ve a conta sair num app aberto, e nao
// roda na tela de login: o ytconta.txt entrava na biblioteca de quem ligasse a sua conta
// depois, e um "cancelar" que falhou devolvia o canal na dela.
void ytconta_esquecer(void);
// Pede a leitura se a ultima tem mais de 30 min (`forcar`: mais de 1 min).
void ytconta_garantir(int forcar);
int  ytconta_estado(void);            // YTC_* da leitura completa
int  ytconta_tem_dados(void);         // ja ha uma leitura (do disco ou da rede)
// O nome do canal da conta ("" ainda nao veio).
void ytconta_nome(char *dst, size_t n);
int  ytconta_listas(YtcLista *out, int max);
// Curtidos como itens do LegacyTube; `soMusica` = so categoryId 10.
int  ytconta_curtidos(LtItem *out, int max, int soMusica);
int  ytconta_n_curtidos(int soMusica);
// Os itens de uma playlist (pedidos quando ela abre; os da ultima aberta ficam).
void ytconta_abrir_lista(const char *id);
int  ytconta_lista_estado(const char *id);           // YTC_*
int  ytconta_lista_itens(const char *id, LtItem *out, int max);
// Depois de inscrever/cancelar no LegacyTube (a biblioteca ja mudou): leva a
// mudanca para a conta, em fundo. Canal sem id UC... (so @nome) fica local.
void ytconta_inscricao(const char *canalUrl, const char *nome, const char *avatar, int inscrito);

// --- puro, exposto para teste ------------------------------------------------
// LIKE of a video on the account (videos.rate, 50 units). gostei: 1 = liked, as far as this device knows
// (the last ones the account gave, and what was pressed here since). gostar: tells the account, in the background.
int  ytconta_gostei(const char *id);
void ytconta_gostar(const LtItem *it, int sim);
// O "scope" do token tem o YouTube (youtube ou youtube.force-ssl)?
int  ytc_escopo_youtube(const char *escopos);
// O arquivo de um token do Google (legadrive.txt, ytconta-token.txt): 1a linha
// o token de renovacao; depois "scope <escopos>" e, so no do Drive, a marca
// "yt copiado" (o YouTube de um login antigo ja passou para o arquivo proprio).
// Devolve 1 quando ha token. Sem a linha do scope, `esc` volta "".
int  ytc_token_ler(const char *txt, char *ref, size_t nRef, char *esc, size_t nEsc, int *copiado);
void ytc_token_texto(const char *ref, const char *esc, int copiado, char *dst, size_t n);
// Login antigo (Drive e YouTube num pedido so, ate a 2.0.9.35): o token do
// Drive vale para o YouTube, a TV ainda nao tem o token proprio do YouTube e
// a copia nao foi feita antes (quem desconectou o YouTube nao o ganha de volta).
int  ytc_migrar_youtube(int temYt, const char *refDrive, const char *escDrive, int copiado);
// "https://www.youtube.com/channel/UCxxx" -> "UCxxx". 1 quando achou.
int  ytc_canal_id(const char *url, char *id, size_t n);
void ytc_canal_url(const char *id, char *dst, size_t n);
// ISO 8601 do contentDetails.duration ("PT1H2M3S", "P1DT2H") em segundos.
long ytc_duracao_iso(const char *s);
// O tipo do erro (YTC_E_*) pelo status e o corpo de erro do Google.
int  ytc_erro(int status, const char *json);
// O nextPageToken (1 quando ha proxima pagina).
int  ytc_proxima(const char *json, char *tok, size_t n);
// channels.list: id e titulo do primeiro canal. 1 quando achou.
int  ytc_ler_canal(const char *json, char *id, size_t nId, char *nome, size_t nNome);
// Uma pagina de cada lista: acrescenta em out[*n] (ate max). Devolve quantos leu.
int  ytc_ler_subs(const char *json, YtcCanal *out, int *n, int max);
int  ytc_ler_listas(const char *json, YtcLista *out, int *n, int max);
int  ytc_ler_itens(const char *json, YtcVideo *out, int *n, int max);     // playlistItems
int  ytc_ler_videos(const char *json, YtcVideo *out, int *n, int max);    // videos.list
void ytc_item(const YtcVideo *v, LtItem *it);
// O cache em texto (linhas com TAB, como a ltbib) e de volta. ytc_cache_ler
// zera antes; devolve 1 quando o texto era um cache.
char *ytc_cache_texto(const YtcCache *c);   // quem chama libera
int  ytc_cache_ler(YtcCache *c, const char *txt);
// O corpo do subscriptions.insert.
void ytc_corpo_inscrever(const char *canalId, char *dst, size_t n);
// Junta as inscricoes da conta na biblioteca: as que faltam entram com a marca
// `conta`; as locais que tambem estao na conta ganham a marca; com `completa`
// (todas as paginas vieram), as marcadas que sumiram da conta saem. Devolve
// quantas mudaram.
struct LtBib;
int  ytc_mesclar_subs(struct LtBib *b, const YtcCanal *v, int n, int completa);
// Troca de conta do YouTube (varias contas, legadrive.h): as inscricoes que
// vieram da conta anterior (marca `conta`) saem da biblioteca; as locais
// ficam. Devolve quantas sairam.
int  ytc_limpar_conta(struct LtBib *b);

#endif
