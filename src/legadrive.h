// LEGASYNC PELO GOOGLE DRIVE: a mesma copia da Live TV do LegaSync (legasync.h)
// num arquivo da pasta "Nuvio LegaSync" no Meu Drive da pessoa (escopo
// drive.file: o app so ve o que ele mesmo criou, e o espaco e o dela; o
// drive.appdata, pasta oculta, o Google recusa no login de TV). Serve a quem
// prefere nao guardar as listas na conta Nuvio, ou a quem troca de conta Nuvio
// entre TVs.
//
// Login: o fluxo de dispositivo do Google para TVs (codigo curto digitado em
// google.com/device), o mesmo de minidrive.c (miniaturas no Drive, Namer03).
// O token de renovacao fica nesta TV (legadrive.txt); o Drive guarda so a copia.
//
// CONTA GOOGLE (Drive e YouTube): o mesmo login pede tambem o escopo do
// YouTube, para a LegacyTube/LegacyMusic lerem as inscricoes, playlists e
// curtidas da pessoa (ytconta.h). UMA conta Google por TV, nunca levada pela
// conta Nuvio nem pelo LegaSync (legadrive.txt nao esta na lista dele). O
// "scope" que o Google devolve fica junto do token; token antigo sem ele vale
// so o Drive, e os Ajustes oferecem "Permitir YouTube": um login novo por cima,
// que substitui o token quando a pessoa aprova (sem desconectar antes).
//
// Chaves do build: NV_GDRIVE_CLIENT_ID / NV_GDRIVE_CLIENT_SECRET (cliente OAuth
// do tipo "TVs e dispositivos de entrada limitada"), de local.properties
// (GOOGLE_DRIVE_CLIENT_ID / GOOGLE_DRIVE_CLIENT_SECRET) pelo tools/env.sh.
// Vazio = a linha dos Ajustes diz que nao esta disponivel nesta versao.
#ifndef NV_LEGADRIVE_H
#define NV_LEGADRIVE_H

typedef enum { LGD_PARADO = 0, LGD_PEDINDO, LGD_AGUARDANDO, LGD_LIGADO, LGD_ERRO } LgdEstado;

int  legadrive_disponivel(void);     // o build tem client id
void legadrive_carregar(void);       // le legadrive.txt (uma vez, no inicio)
int  legadrive_ligado(void);
void legadrive_comecar(void);
void legadrive_cancelar(void);
void legadrive_desconectar(void);    // esquece o token (o arquivo no Drive fica)
LgdEstado   legadrive_estado(void);
const char *legadrive_codigo(void);
const char *legadrive_url(void);
const char *legadrive_erro(void);

// O Ajustes/ytconta podem perguntar antes do LegaSync carregar: le uma vez.
void legadrive_carregar_se_preciso(void);
int  legadrive_tem_youtube(void);    // ligado e o token vale para o YouTube
int  legadrive_so_drive(void);       // ligado so com o Drive (login antigo)
// Muda a cada login, saida, queda do token ou troca de escopos.
unsigned legadrive_geracao(void);
// Uma vez: o Google recusou a renovacao (revogado/vencido) e o login caiu.
int  legadrive_caiu(void);

#include <stddef.h>
#include "rede.h"
// BLOQUEANTE (fio de trabalho). Pedido autenticado com o token desta TV: o
// token de acesso renova sozinho e um 401 renova e tenta mais uma vez.
// Devolve o status HTTP (-1 sem login ou sem resposta). `r` zerado antes;
// quem chama faz rede_resposta_limpar.
int legadrive_pedir(const char *metodo, const char *url, const char *tipo, const char *corpo, RedeResposta *r);
// BLOQUEANTE (fio de trabalho). Baixa a copia do perfil: 1 = o Drive respondeu
// (*remoto NULL = ainda nao ha copia); 0 = falhou. `id` volta o id do arquivo
// ("" se nao existe), para o envio substituir o mesmo arquivo.
int legadrive_baixar(int perfil, char **remoto, char *id, size_t nid);
// Envia a copia (substitui o arquivo `id`, ou cria na pasta). 1 = enviada.
int legadrive_enviar(int perfil, const char *id, const char *corpoJson);

#endif
