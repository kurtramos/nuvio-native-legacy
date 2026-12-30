// ADDONS DE MUSICA DA LEGACYMUSIC: outros lugares onde procurar uma musica
// antes do YouTube Music. A pessoa digita o link; o app nao traz nem sugere
// nenhum (a lista nasce vazia).
//
// ORDEM: os ligados sao perguntados de cima para baixo e o primeiro que tem a
// musica toca (titulo, artista e duracao batendo, lmaddon_core.h). O YouTube
// Music e sempre o ultimo e toca o resto.
//
// EM CASA: o servidor da pessoa ("srv") e o pendrive ou a pasta deste aparelho
// ("usb") entram na mesma ordem, quando existem. Nao sao addons: nao tem link,
// nao vao na LegaSync (o servidor e o pendrive sao deste aparelho) e quem procura
// neles e lmstudio_lib.c, pelo gancho lmaddon_definir_casa.
//
// FALHA: sem resposta = o addon fica 5 minutos sem ser perguntado, para a
// proxima musica nao esperar por ele.
//
// DISCO (por perfil P):
//   lm-addon-pP-<chave>.txt e lm-addon-ordem-pP.txt  vao na LegaSync;
//   legacymusic-addons-pP.txt (ultima verificacao), legacymusic-addon-man-*,
//   legacymusic-casa-pP.txt (lugar do servidor e do pendrive),
//   legacymusic-fonte-pP.txt (Tocar de) e legacymusic-adn-pP.txt ficam aqui.
//
// SEGREDO: o link pode levar uma chave da pessoa. Ele NUNCA vai para o log nem
// para a tela; so o host aparece.
#ifndef NV_LMADDON_H
#define NV_LMADDON_H
#include "legacytube.h"
#include "lmaddon_core.h"

enum { LMAE_NOVO = 0,     // ainda nao verificado neste aparelho
       LMAE_OK, LMAE_SEM, // sem resposta
       LMAE_QUEBRADO,     // o link nao leva mais a um addon
       LMAE_PRESO,        // so responde ao app dele
       LMAE_TOKEN };      // wants a token the link does not have, or that has expired
enum { LMT_ADDON = 0, LMT_SERVIDOR, LMT_USB };
#define LMA_SRV "srv"
#define LMA_USB "usb"
typedef struct {
  char chave[16], nome[80], nomeAddon[80], versao[24], host[128];
  char qualRotulo[64];
  int  nQual, qual;               // qual = indice em lmaddon_qualidades
  int  ligado, estado, checando, pulando, casa;
  int  tipo;                      // LMT_*
  int  faixas;                    // servidor e pendrive: quantas musicas
  unsigned ms;                    // tempo da ultima resposta
  long haSeg;                     // ha quantos segundos foi a verificacao; -1 nunca
} LmaVista;

int  lmaddon_n(void);                            // com o servidor e o pendrive
int  lmaddon_so_addons(void);                    // so os addons (cabem LMA_MAX)
int  lmaddon_lista(LmaVista *out, int max);      // na ordem de perguntar
int  lmaddon_resumo(int *ligados);               // quantos ha
unsigned lmaddon_geracao(void);                  // muda quando a lista muda
// Pela chave (LmaVista.chave), nunca pelo lugar: a LegaSync muda a lista por baixo.
int  lmaddon_qualidades(const char *chave, LmaOpcao *out, int max);
void lmaddon_ligar(const char *chave, int ligado);
void lmaddon_renomear(const char *chave, const char *nome);
void lmaddon_qualidade(const char *chave, int q);
void lmaddon_mover(const char *chave, int para);         // para = lugar novo (0..n-1)
void lmaddon_remover(const char *chave);
void lmaddon_rechecar(const char *chave);
// Verifica os que chegaram de outro aparelho e nunca foram verificados aqui.
void lmaddon_checar_novos(void);
void lmaddon_recarregar(void);                   // a LegaSync escreveu os arquivos
void lmaddon_nomes(int perfil, void (*cb)(void *u, const char *nome), void *u);
void lmaddon_esquecer_todos(void);               // saiu da conta: todos os perfis

// --- verificar um link (nada entra na lista ate lmaddon_adicionar) --------------
enum { LMC_NADA = 0, LMC_RODANDO, LMC_OK, LMC_FILMES, LMC_PRESO, LMC_SEM, LMC_INSEGURO, LMC_NAOE, LMC_JATEM, LMC_JATEM_IGUAL, LMC_CHEIO, LMC_TOKEN };
typedef struct {
  int  estado;
  char host[128], nome[80], versao[24], qualRotulo[64];
  int  casa, nQual;
  unsigned ms;
  int  ja;                 // LMC_JATEM*: o lugar dele na lista agora; -1 nos outros
} LmaCheque;
void lmaddon_checar(const char *link, const char *troca);   // troca: a chave do addon que muda de link, ou NULL
void lmaddon_checar_parar(void);
void lmaddon_cheque(LmaCheque *out);
int  lmaddon_cheque_qualidades(LmaOpcao *out, int max, int *sel);   // LMC_OK: as que o addon oferece
void lmaddon_cheque_qualidade(int q);
int  lmaddon_adicionar(void);                       // indice na lista, ou -1
int  lmaddon_usar_link_novo(void);                  // LMC_JATEM: troca o link do que ja existe

// --- busca ----------------------------------------------------------------------
typedef struct { LtItem it; char chave[16], fonte[80], selo[16]; int mais; } LmaAchado;
void lmaddon_buscar(const char *q);
int  lmaddon_buscando(void);                        // quantos ainda nao responderam
int  lmaddon_busca_muda(void);                      // acabou e nenhum respondeu (fora do ar ou em pausa)
int  lmaddon_achados(LmaAchado *out, int max);
int  lmaddon_achados_n(void);
unsigned lmaddon_busca_geracao(void);

// --- tocar (fio do lmusica.c) ---------------------------------------------------
#define LMA_YT "yt"
int  lmaddon_eh(const char *id);                    // musica vinda de um addon ("adn:")
typedef struct {
  char id[24], titulo[200], artista[100];
  long dur;
  char tent[LMA_TODAS + 1][16]; int nTent;            // fontes que ja falharam nesta musica
  char agora[16];                                   // de onde tocar so desta vez ("" = Tocar de, depois a ordem)
} LmaQuero;
typedef struct { char url[LMA_URL_MAX], codec[16], chave[16], nome[80]; int bits, hz, kbps; } LmaToca;
// Quem conhece o servidor e o pendrive (lmstudio_lib.c). `tem`: 0 = nao ha essa
// fonte neste perfil. `achar`: a musica nela; r == NULL = so perguntar. Rapidas,
// sem rede: a biblioteca ja esta na memoria.
typedef struct {
  int (*tem)(int tipo, char *nome, size_t n, int *faixas, int *carregando, int *erro);
  int (*achar)(int tipo, const char *titulo, const char *artista, long dur, LmaToca *r, char *selo, size_t nSelo);
} LmaCasa;
void lmaddon_definir_casa(const LmaCasa *c);
// 1 = `r` toca. 0 = nenhum addon tem: YouTube Music. BLOQUEIA. `parar` cancela.
int  lmaddon_resolver(const LmaQuero *q, int avisar, LmaToca *r, int (*parar)(void *), void *u);
int  lmaddon_quer_yt(const LmaQuero *q);             // o YouTube Music vem antes da ordem (grupo ou Tocar de), ainda nao tentado
int  lmaddon_perguntando(char *nome, size_t n);     // "Perguntando a X": 1 enquanto espera
// O video do YouTube Music da musica de um addon. 1 = achado, 0 = procurando
// (em fundo), -1 = nao tem. `_agora` BLOQUEIA.
int  lmaddon_yt(const LtItem *it, char *yt, size_t n);
int  lmaddon_yt_sabido(const char *id, char *yt, size_t n);        // so o que o mapa ja sabe
void lmaddon_capa(const char *id, char *dst, size_t n);           // a capa que o addon deu ("" sem)
int  lmaddon_yt_agora(const char *id, const char *titulo, const char *artista, long dur, char *yt, size_t n);
void lmaddon_tocou(const char *id);                 // guarda no disco: o historico toca de novo

// --- Tocar de -------------------------------------------------------------------
enum { LMF_PERGUNTANDO = 0, LMF_TEM, LMF_NAO, LMF_SEM };
typedef struct { char chave[16], nome[80], selo[24]; int estado; } LmaFonte;
void lmaddon_fontes_pedir(const LtItem *it);
int  lmaddon_fontes(LmaFonte *out, int max);
void lmaddon_escolha(const char *id, char *dst, size_t n);        // "", "yt" ou a chave
void lmaddon_escolher(const char *id, const char *chave);
int  lmaddon_nome_de(const char *chave, char *dst, size_t n);
#endif
