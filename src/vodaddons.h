// FILMES E SERIES DOS ADDONS na pagina «Filmes e séries» do Guia de TV.
//
// A pagina da 2.1 so mostrava o que a conta Xtream/M3U tem. Aqui cada catalogo
// de filme ou serie dos addons da pessoa vira uma fileira, tambem os que o
// CNCVerse publica com o tipo "other". Este modulo nao desenha nada: a rede e
// de fios proprios e o resultado so entra nas tabelas em vad_passo, no fio da
// tela. Assim a tela le tudo sem trava.
//
// Chave: "\x02" + 8 hex (base + tipo + id do catalogo). E ela que vai em
// VodRow.name / catalog_group, longe de qualquer nome de categoria do provedor.
#ifndef NV_VODADDONS_H
#define NV_VODADDONS_H
#include <stddef.h>
#include "catalogo.h"
#include "guiav5.h"

struct Stream;

#define VAD_FONTES_MAX 64
#define VAD_REF        0x10000000   /* vod_order: daqui para cima e titulo de addon */
#define VAD_GRANDE     60           /* addon com mais listas que isto mostra VAD_GRANDE_N */
#define VAD_GRANDE_N   6

enum { VAD_TUDO = 0, VAD_SO_IPTV = 1, VAD_SO_ADDONS = 2 };          // vad_modo
enum { VAD_F_LENDO = 0, VAD_F_OK, VAD_F_MUDO, VAD_F_SEM_VOD, VAD_F_DESLIGADO };
enum { VAD_L_PENDENTE = 0, VAD_L_LENDO, VAD_L_PRONTA, VAD_L_FALHOU };

typedef struct {
  char nome[64];
  int estado;     // VAD_F_*
  int ligada;     // a escolha desta pagina
  int listas;     // catalogos de filme/serie que o addon tem
  int mostradas;  // 0 = todas; senao quantas a pagina mostra
} VadFonte;

typedef struct {
  char chave[12], nome[64], addon[64];
  int fonte;       // indice em vad_fonte
  int filmes, series;
  int soCategoria; // addon grande: so em Categorias
  int estado, n;   // da lista normal ou da busca (o que foi pedido)
} VadLista;

// Uma vez por quadro com a pagina na tela (perfil infantil: nao chamar).
// Devolve a revisao: muda quando ha fonte, lista ou titulo novo.
unsigned vad_passo(int perfil);
unsigned vad_revisao(void);
void vad_abrir(void);     // a pagina abriu: tenta de novo o que falhou, relê o velho

int  vad_modo(void);
void vad_modo_definir(int modo);
int  vad_fontes_n(void);
int  vad_fonte(int i, VadFonte *f);
void vad_fonte_alternar(int i);
int  vad_lendo_fontes(void);   // ainda ha manifesto a caminho

int  vad_listas_n(void);
int  vad_ordem(int k);   // a k-esima lista na ordem dos addons da pessoa (indices nao mudam)
// `busca` = 1: estado e n do resultado da busca atual.
int  vad_lista(int i, int busca, VadLista *l);
const char *vad_nome_da_chave(const char *chave);   // "" se nao e deste modulo
const char *vad_addon_da_chave(const char *chave);
const char *vad_addon_da_fonte(const char *source);  // G5Item.source "vad:…"
void vad_pedir(int lista, int busca);                // sem efeito se ja pedida
void vad_buscar(const char *termo);                  // "" = sem busca
int  vad_busca_tem(int lista);                       // a lista entra na busca

int  vad_ref(int lista, int busca, int item);
int  vad_e_ref(int ref);
int  vad_item(int ref, G5Item *it);
// 1 = o titulo so existe no addon (id proprio): abre na pagina de links.
int  vad_so_do_addon(int ref);
// O item para a pagina normal do titulo, com a origem do addon. 1 = montou.
int  vad_cat_item(int ref, CatItem *it);

// --- a pagina do titulo que so o addon tem ---------------------------------
typedef struct { char nome[120]; int temporada, episodio; } VadEp;
typedef struct { char nome[160], detalhe[200], addon[64]; int altura; } VadLink;

int  vad_titulo_abrir(int ref);
void vad_titulo_fechar(void);
const G5Item *vad_titulo(void);        // NULL = fechado
int  vad_titulo_detalhe(void);         // 0 = lendo, 1 = chegou, 2 = nao veio
int  vad_eps_n(void);
int  vad_ep(int i, VadEp *e);
int  vad_ep_atual(void);               // -1 = filme ou nenhum escolhido
void vad_ep_escolher(int i);           // pede os links do episodio (-1 = volta a lista)
int  vad_links_estado(void);           // VAD_L_*
int  vad_links_n(void);
int  vad_link(int i, VadLink *l);
void vad_links_repetir(void);
// Para o player: o item da sessao e uma copia dos links (o chamador libera).
int  vad_links_tocar(CatItem *it, struct Stream **out);

#endif
