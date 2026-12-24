// "ENVIAR PARA A TV" (Nuvio Legacy+ step 4): de um Nuvio Legacy+ (o celular,
// quase sempre) para outro (a TV) na mesma rede Wi-Fi; depois o celular vira
// o controle. Nao e Chromecast nem DLNA: os dois lados sao este app. So no
// Android; nos outros alvos tudo aqui e vazio (cast_disponivel() = 0).
//
// LADO QUE RECEBE (a TV): um servidor HTTP pequeno num fio (poll, sem espera
// ativa, buffers fixos: a caixa de 1 GB aguenta), na primeira porta livre de
// CAST_PORTA_TCP .. +9, enquanto o app esta aberto e "Receber transmissões"
// esta ligado. So aceita quem vem de endereco privado ou link-local. Anuncia
// pelo mDNS do Android (NsdManager, CAST_MDNS) e responde a um broadcast UDP
// na CAST_PORTA_UDP (a 2.1 do iqui27 usa a 47470; esta e outra).
//
// LADO QUE ENVIA (o celular): procura (mDNS + broadcast), pareia na primeira
// vez (codigo de 6 digitos nas duas telas, castproto.h), envia o pedido e
// depois consulta o estado a cada segundo e manda os comandos.
//
// SEGURANCA: nenhum token de conta (Nuvio, Google, debrid) vai pela rede. A
// unica excecao e o "Enviar esta fonte exata", que manda o link que toca (ele
// pode ter o token do debrid dentro) e so para TV pareada. Segredos dos pares
// so neste aparelho (transmissao-pares.txt; o LegaSync nao leva). O log nunca
// mostra segredo, link nem codigo.
#ifndef NV_CAST_H
#define NV_CAST_H
#include <stddef.h>
#include "castproto.h"

#define CAST_PORTA_TCP 47480
#define CAST_PORTA_UDP 47490
#define CAST_MDNS      "_nvlegacy._tcp"
#define CAST_TV_MAX    12
#define CAST_LISTA_MAX 32

enum { CAST_VOD = 1, CAST_LIVE = 2, CAST_YT = 3 };

// O que vai do celular para a TV (e o que a TV executa).
typedef struct {
  int tipo;                    // CAST_*
  char imdb[64], tipoCat[16];  // titulo do catalogo ("tt..."), "movie"/"series"
  int temporada, episodio;
  char titulo[160], sub[160];  // para mostrar ("The Northern Line", "T1 E4")
  double pos, dur;             // de onde continuar (0 = do comeco)
  int exato;                   // 1 = "Enviar esta fonte exata" (url + cabs)
  char url[2048], cabs[1024];
  char canalId[128], canalNome[140], canalBase[600];
  char yt[24], ytCanal[100];
  char deNome[CP_NOME_N];      // quem pediu (preenchido pela TV)
} CastPedido;

// Uma TV na lista do celular.
typedef struct {
  char id[CP_ID_N], nome[CP_NOME_N], modelo[CP_NOME_N], host[48];
  int porta;
  int pareada;      // ha segredo guardado
  int acessivel;    // respondeu agora (o app esta aberto la)
  unsigned visto;   // SDL_GetTicks de quando apareceu (a lista entra um por um)
  unsigned sondaEm; // a ultima vez que /v1/info foi perguntado
} CastTv;

// O estado do player da TV (o que o controle mostra).
enum { CE_NADA = 0, CE_PERGUNTANDO, CE_RECUSOU, CE_CARREGANDO, CE_TOCANDO, CE_PAUSADO, CE_ACABOU, CE_PAROU };
typedef struct {
  int fase;                     // CE_*
  double pos, dur;
  int vel;                      // centesimos (100 = 1x)
  char titulo[160], sub[160], info[96];
  unsigned gerFaixas;           // muda quando as listas mudam
} CastEstado;

// As listas do player da TV.
typedef struct {
  int nAud, aud, nLeg, leg, nFon, fon, vel;
  char audN[CAST_LISTA_MAX][72], legN[CAST_LISTA_MAX][72], fonN[CAST_LISTA_MAX][72];
} CastFaixas;

// Comando do controle (a TV executa no fio da tela).
enum { CC_NADA = 0, CC_ALTERNAR, CC_TOCAR, CC_PAUSAR, CC_IR, CC_PULAR, CC_AUDIO, CC_LEG, CC_VEL, CC_FONTE,
       CC_PARAR, CC_TRAZER };
typedef struct { int cmd; int i; double s; } CastCmd;

int  cast_disponivel(void);

// --- vida (fio da tela) -------------------------------------------------------------
void cast_iniciar(void);
// Todo quadro: liga/desliga o servidor pelos Ajustes e pelo primeiro plano,
// grava o que os fios mudaram (pares) e limpa sessoes vencidas.
void cast_passo(void);
void cast_fundo(int emFundo);
void cast_encerrar(void);

// --- este aparelho -----------------------------------------------------------------
const char *cast_meu_nome(void);          // o do ajuste, senao o do Android
void cast_nome_definir(const char *nome); // "" volta ao do Android
const char *cast_meu_nome_sistema(void);
int  cast_recebendo(void);                // o servidor esta no ar
int  cast_porta(void);
const char *cast_meu_ip(void);            // IPv4 local da rede Wi-Fi (para conexao manual)

// --- pares (os dois papeis) ------------------------------------------------------
int  cast_pares(CpPar *out, int max);     // sem os segredos (zerados na copia)
int  cast_par_remover(const char *id, char papel);

// --- TV: o que o fio da tela consulta ------------------------------------------------
enum { CAST_SEMPRE = 1, CAST_SO_AGORA = 2, CAST_RECUSAR = 3 };
typedef struct {
  int ativo, comCodigo, tipo;
  char codigo[8], deNome[CP_NOME_N], titulo[160], sub[160];
  double pos;
  unsigned desde;
} CastPergunta;
int  cast_tv_pergunta(CastPergunta *out);
void cast_tv_responder(int decisao);
int  cast_tv_pedido(CastPedido *out);           // 1 UMA vez por pedido aceito
void cast_tv_publicar(const CastEstado *e);     // o fio da tela, ~4x por segundo
void cast_tv_publicar_faixas(const CastFaixas *f);
int  cast_tv_comando(CastCmd *out);
int  cast_tv_sessao(char *deNome, size_t n);    // 1 enquanto ha um celular no controle
void cast_tv_sessao_fim(void);
void cast_tv_esquecer(void);                    // outra pessoa entrou: o pedido feito a quem estava antes
// DIGITAR NA TV (Type from phone, 22/12/2026): o fio da tela publica qual
// campo de texto esta aberto (CELB_*, 0 = nenhum ou "Digitar pelos celulares
// pareados" desligado), e pega o texto que um celular PAREADO mandou (1 UMA
// vez por texto). O texto nunca vai para o log.
void cast_tv_campo(int campo);
int  cast_tv_texto(char *dst, size_t n);

// --- celular: digitar na TV pareada ----------------------------------------------------
// Abre a ponte com a TV `tvId` (tem de estar pareada). 1 = abriu.
int  cast_digitar_abrir(const char *tvId);
// O texto inteiro do campo do celular; vai para a TV (o ultimo vence).
void cast_digitar_texto(const char *t);
// O campo aberto na TV: -1 nao se sabe (sem resposta), 0 nenhum, CELB_*.
int  cast_digitar_campo(void);
// Manda o que faltar e fecha.
void cast_digitar_fechar(void);

// --- celular: procurar --------------------------------------------------------------
void cast_descobrir(int ligar);
int  cast_procurando(void);
int  cast_sondar_ip(const char *hostPorta); // sonda manual por IP ("192.168.1.50" ou "ip:porta")
int  cast_tvs(CastTv *out, int max);

// --- celular: enviar ------------------------------------------------------------------
enum { CEV_NADA = 0, CEV_CONECTANDO, CEV_CODIGO, CEV_ESPERANDO, CEV_ENVIADO, CEV_RECUSADO, CEV_ERRO };
typedef struct {
  int fase;                // CEV_*
  char codigo[8];          // CEV_CODIGO: o mesmo da TV
  char tv[CP_NOME_N], tvId[CP_ID_N];
  char erro[160];          // chave i18n em portugues
} CastEnvio;
void cast_enviar(const char *tvId, const CastPedido *p);
int  cast_envio(CastEnvio *out);
void cast_envio_cancelar(void);

// --- celular: controle ------------------------------------------------------------------
int  cast_remoto_ativo(void);
int  cast_remoto_estado(CastEstado *out, char *tv, size_t n);
void cast_remoto_cmd(int cmd, int i, double s);
// Pede as listas (a resposta chega em cast_remoto_faixas).
void cast_remoto_pedir_faixas(void);
int  cast_remoto_faixas(CastFaixas *out);
// "Trazer de volta para o celular": 1 uma vez, com o ponto em *pos e o pedido
// original em *p, quando a TV parou.
int  cast_remoto_trouxe(double *pos, CastPedido *p);
void cast_remoto_encerrar(void);   // "Parar transmissão" (a TV para tambem)
#endif
