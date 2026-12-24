// INSTALAR, ATUALIZAR E ABRIR AS OUTRAS VERSOES DO NUVIO (Ajustes, AJ_OV_*).
//
// Cada uma (outraverrel.h) tem a sua lista no GitHub, o seu download e o seu
// app neste aparelho; as duas andam sem depender uma da outra. A lista e pedida
// quando a pagina dos Ajustes que mostra as linhas esta aberta, ou o cartao. O
// APK e baixado, conferido e entregue ao instalador do Android, que pede a
// confirmacao. Quando a versao instalada tem outra assinatura, o Android nao a
// troca por cima: a antiga sai primeiro, tambem com a confirmacao dele.
//
// So no Android. Tudo aqui e do fio da tela; rede e disco vao num fio proprio.
#ifndef NV_OUTRAVER_H
#define NV_OUTRAVER_H

#ifdef NV_ANDROID
#include <SDL2/SDL.h>
#include "outraverrel.h"

// A lista do GitHub.
enum { OVC_NUNCA = 0, OVC_PROCURANDO, OVC_OK, OVC_SEM_RESPOSTA };
// O download e a instalacao.
enum {
  OVE_PARADO = 0,
  OVE_BAIXANDO, OVE_CONFERINDO,
  OVE_PRONTO,           // baixado e conferido: falta confirmar no instalador
  OVE_PERMISSAO,        // falta permitir que este app instale outros; a tela do Android abriu
  OVE_REMOVER,          // baixado e conferido, mas o Android nao o poe por cima da instalada: ela sai primeiro
  OVE_SEM_ESPACO,       // daqui para baixo, o motivo de nao ter dado
  OVE_NAO_CONFERE,      // o arquivo que veio nao e o da lista, ou nao e deste app: apagado
  OVE_FALHOU
};
// Os botoes do cartao, na ordem em que aparecem.
enum { OVB_INSTALAR = 1, OVB_ATUALIZAR, OVB_ABRIR, OVB_CANCELAR, OVB_REMOVER, OVB_REPETIR };
#define OV_BOTOES 3

typedef struct {
  int  estado, pct;     // OVE_*; 0..100 em OVE_BAIXANDO
  int  lista;           // OVC_*
  int  acao;            // OVA_*
  int  outraBuild;      // a mesma versao, com outro arquivo na pagina
  int  tiraAntes;       // o que o botao oferece vai pedir para remover a instalada
  int  faltaMb;         // quanto precisa haver livre, em OVE_SEM_ESPACO
  char instalada[32];   // "" = nao esta neste aparelho
  char nova[32];        // a mais alta com arquivo para Android; "" = nao se sabe ou nao ha
  long long novaMs;     // quando o arquivo subiu
  int  mb;              // o tamanho dele
  unsigned logGer;      // muda quando o texto de outraver_log muda
} OvInfo;

void  outraver_info(int i, OvInfo *o);
char *outraver_log(int i);                 // copia (free); NULL = nada ainda
int   outraver_botoes(const OvInfo *o, int b[OV_BOTOES]);
void  outraver_apertar(int i, int botao);
// O cartao desta versao abriu: uma lista velha ou sem resposta e pedida de novo.
void  outraver_cartao(int i);
// A cada quadro dos Ajustes. naTela: as linhas estao na tela; cartao: o OV_* do
// cartao aberto, ou -1. So com o cartao aberto o instalador abre sozinho no fim
// do download: quem saiu dali nao quer uma tela do Android por cima.
void  outraver_passo(Uint32 agora, int naTela, int cartao);
#endif

#endif
