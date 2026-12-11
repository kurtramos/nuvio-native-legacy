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

#include <stddef.h>
// BLOQUEANTE (fio de trabalho). Baixa a copia do perfil: 1 = o Drive respondeu
// (*remoto NULL = ainda nao ha copia); 0 = falhou. `id` volta o id do arquivo
// ("" se nao existe), para o envio substituir o mesmo arquivo.
int legadrive_baixar(int perfil, char **remoto, char *id, size_t nid);
// Envia a copia (substitui o arquivo `id`, ou cria na pasta). 1 = enviada.
int legadrive_enviar(int perfil, const char *id, const char *corpoJson);

#endif
