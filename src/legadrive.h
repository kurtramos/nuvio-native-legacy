// LEGASYNC PELO GOOGLE DRIVE: a mesma copia da Live TV do LegaSync (legasync.h)
// num arquivo da pasta oculta do app no Drive da pessoa (escopo drive.appdata:
// so este app ve, e o espaco e o dela). Serve a quem prefere nao guardar as
// listas na conta Nuvio, ou a quem troca de conta Nuvio entre TVs.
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

// BLOQUEANTE (fio de trabalho). Uma rodada com o Drive para o perfil: baixa a
// copia de la e, se ela for a mais nova, devolve-a (malloc) para o fio da tela
// aplicar; senao envia `local` (o objeto do legasync_exportar, pode ser NULL)
// quando ele for o mais novo. NULL = nada a aplicar.
char *legadrive_rodada(int perfil, const char *local);

#endif
