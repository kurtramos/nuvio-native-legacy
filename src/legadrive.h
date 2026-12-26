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
// VARIAS CONTAS POR SERVICO (12/2026, lgdcontas.h): cada servico tem a sua
// lista de contas Google e uma ATIVA, so desta TV e nunca sincronizadas. O
// indice e contas-google.txt; cada token em legadrive-<id>.txt ou
// ytconta-token-<id>.txt (os arquivos de uma conta so de antes migram na
// primeira leitura). Um login novo e uma conta nova, que vira a ativa.
// Trocar a ativa (lgd_usar) muda a geracao: a ytconta esquece o cache e as
// inscricoes da conta anterior; o LegaSync procura a pasta de novo e, na
// primeira rodada depois da troca, toma a copia da conta nova primeiro.
//
// SAIR DA CONTA DO NUVIO (12/2026) desliga todas as contas do Drive desta TV
// (legadrive_esquecer): sem isso, a proxima pessoa receberia as listas de quem
// saiu e guardaria as dela no Drive dele. As do YouTube ficam a espera de quem
// saiu, e saem se quem entra e outra pessoa (lgd_esquecer_youtube).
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
// A pessoa saiu da conta do Nuvio (chamada por legasync_esquecer): nenhuma conta
// do Drive fica nesta TV, e um login ainda a espera do codigo nao entra depois.
// Como o "Desconectar": a pasta e as copias continuam no Drive e nada vai ao
// Google. As contas do YouTube nao mudam.
void legadrive_esquecer(void);
// O mesmo para as contas do YouTube, quando OUTRA pessoa entra (outraLimpar, ajustes.c):
// as inscricoes, as playlists e os curtidos de quem saiu apareciam para ela, e o que ela
// seguisse aqui valia na conta dele. A ytconta esquece o resto (ytconta_esquecer).
void lgd_esquecer_youtube(void);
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
void lgd_desconectar(int c);          // a conta ativa (a seguinte da lista toma o lugar)
// O "Desconectar" dos Ajustes chama lgd_desconectar: esquece o token SO nesta
// TV. Nada vai ao Google (sem /revoke): a revogacao tira a autorizacao do
// cliente em TODOS os aparelhos da mesma conta Google (a TV da sala, a caixa
// e o celular dividem a conta do LegaSync), e eles parariam juntos.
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

// --- as contas de cada servico (lgdcontas.h) ---------------------------------
typedef struct {
  int id, ativa, ordem;           // ordem: 1.. na lista (o "Conta N" sem nome)
  long long criada;               // quando foi vinculada (s Unix); 0 desconhecida
  char nome[100], email[120];     // vazios ate a identidade chegar
} LgdConta;
int  lgd_contas(int c, LgdConta *out, int max);   // a lista, na ordem do indice
int  lgd_conta_ativa(int c);                      // id da ativa; 0 nenhuma
int  lgd_contas_cheias(int c);                    // nao cabe outra (LGC_MAX)
// Troca a ativa (geracao nova). 1 quando trocou.
int  lgd_usar(int c, int id);
// Esquece a conta `id` nesta TV (0 = a ativa). So aqui: nada vai ao Google.
void lgd_desconectar_conta(int c, int id);
// Nome/e-mail/chave para a tela (a ytconta manda o canal; o Drive pergunta o
// about). A mesma chave em outra conta do servico = login repetido: a outra sai.
void lgd_definir_identidade(int c, int id, const char *chave, const char *nome, const char *email);
// O Drive ativo sem nome: pergunta o about em fundo (uma vez por conta).
void lgd_identidade_garantir(int c);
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
// `conta`: a conta do Drive da rodada (lgd_conta_ativa no comeco dela); se a
// ativa mudou, nada e pedido (0).
int legadrive_baixar(int perfil, char **remoto, char *id, size_t nid, int conta);
// Envia a copia (substitui o arquivo `id`, ou cria na pasta). 1 = enviada.
int legadrive_enviar(int perfil, const char *id, const char *corpoJson, int conta);

#endif
