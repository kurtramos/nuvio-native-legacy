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
// CONTA DO YOUTUBE: um segundo login, separado, no mesmo cliente OAuth, so com
// o escopo "youtube" (LegacyTube/LegacyMusic: inscricoes, playlists e curtidas,
// ytconta.h). O Google recusa drive.file e youtube no mesmo pedido ("scopes
// that cannot be requested together", 2.0.9.35). Token proprio em
// ytconta-token.txt, desta TV: nunca vai pela conta Nuvio nem pelo LegaSync
// (fora da lista de ls_nome_permitido) e nunca vai para o registro. Um login
// antigo que pediu os dois juntos (scope com youtube em legadrive.txt) ganha
// uma copia do token no arquivo do YouTube, uma vez (ytc_migrar_youtube).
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

// AS DUAS CONTAS pelo indice (os Ajustes desenham a mesma tela de codigo):
// LGD_DRIVE e a de cima (legadrive_*), LGD_YOUTUBE a da ytconta.
enum { LGD_DRIVE = 0, LGD_YOUTUBE = 1, LGD_N };
int  lgd_ligado(int c);
void lgd_comecar(int c);
void lgd_cancelar(int c);
void lgd_desconectar(int c);
// O "Desconectar" dos Ajustes: esquece o token nesta TV (lgd_desconectar) e,
// em fundo e sem esperar, pede ao Google para revogar o acesso (POST
// oauth2.googleapis.com/revoke). Nao revoga quando a outra conta Google desta
// TV ainda esta ligada: o Google revoga a autorizacao do cliente inteira.
void lgd_desconectar_revogar(int c);
LgdEstado   lgd_estado(int c);
const char *lgd_codigo(int c);
const char *lgd_url(int c);
const char *lgd_erro(int c);
// O Ajustes/ytconta podem perguntar antes do LegaSync carregar: le uma vez.
void lgd_carregar_se_preciso(int c);
// Muda a cada login, saida, queda do token ou troca de escopos.
unsigned lgd_geracao(int c);
// Uma vez: o Google recusou a renovacao (revogado/vencido) e o login caiu.
int  lgd_caiu(int c);
int  legadrive_tem_youtube(void);    // a conta do YouTube esta ligada e vale

#include <stddef.h>
#include "rede.h"
// BLOQUEANTE (fio de trabalho). Pedido autenticado com o token desta TV: o
// token de acesso (da conta `c`) renova sozinho e um 401 renova e tenta mais uma vez.
// Devolve o status HTTP (-1 sem login ou sem resposta). `r` zerado antes;
// quem chama faz rede_resposta_limpar.
int lgd_pedir(int c, const char *metodo, const char *url, const char *tipo, const char *corpo, RedeResposta *r);
// BLOQUEANTE (fio de trabalho). Baixa a copia do perfil: 1 = o Drive respondeu
// (*remoto NULL = ainda nao ha copia); 0 = falhou. `id` volta o id do arquivo
// ("" se nao existe), para o envio substituir o mesmo arquivo.
int legadrive_baixar(int perfil, char **remoto, char *id, size_t nid);
// Envia a copia (substitui o arquivo `id`, ou cria na pasta). 1 = enviada.
int legadrive_enviar(int perfil, const char *id, const char *corpoJson);

#endif
