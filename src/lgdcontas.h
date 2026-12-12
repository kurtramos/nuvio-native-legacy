// AS CONTAS GOOGLE DESTA TV, VARIAS POR SERVICO (Nuvio Legacy+, 12/2026): o
// indice puro por tras de legadrive.c. Cada servico (o Drive do LegaSync e o
// YouTube) tem a sua lista e a sua conta ATIVA; so a ativa e usada. Tudo fica
// nesta TV e nunca viaja (fora da lista de ls_nome_permitido, legasync_texto.c).
//
// ARQUIVOS:
//   contas-google.txt        o indice (abaixo)
//   legadrive-<id>.txt       o token de cada conta do Drive (formato de
//   ytconta-token-<id>.txt   ytc_token_texto: refresh, "scope ...", "yt copiado")
// O <id> e unico entre os dois servicos e nunca e reusado (prox so cresce).
//
// INDICE, uma linha por registro, campos separados por TAB:
//   contas-google<TAB>1
//   prox<TAB><proximo id>
//   ativa<TAB>drive|youtube<TAB><id>
//   conta<TAB>drive|youtube<TAB><id><TAB><criada, s Unix><TAB><chave><TAB><nome><TAB><email>
// `chave` identifica a conta Google (o e-mail do Drive, o id do canal do
// YouTube) para um login repetido da mesma conta nao virar duas linhas;
// `nome` e `email` sao so para a tela. Os tres podem estar vazios (a tela
// mostra "Conta N" com a data do vinculo).
//
// MIGRACAO: sem indice, o legadrive.txt e o ytconta-token.txt de antes (uma
// conta por servico) viram a conta ativa de cada um (lgc_migrar).
//
// Puro: sem SDL, rede, disco nem globais (tests/lgdcontas.c).
#ifndef NV_LGDCONTAS_H
#define NV_LGDCONTAS_H
#include <stddef.h>

#define LGC_SERV 2          // 0 = Drive (LGD_DRIVE), 1 = YouTube (LGD_YOUTUBE)
#define LGC_MAX  6          // contas por servico
#define LGC_ARQ_INDICE "contas-google.txt"
#define LGC_ARQ_DRIVE_ANTIGO "legadrive.txt"
#define LGC_ARQ_YT_ANTIGO "ytconta-token.txt"

typedef struct {
  int id;
  long long criada;          // quando foi vinculada (s Unix); 0 desconhecida
  char chave[120], nome[100], email[120];
} LgcConta;

typedef struct {
  LgcConta c[LGC_SERV][LGC_MAX];
  int n[LGC_SERV];
  int ativa[LGC_SERV];       // id da ativa; 0 = nenhuma
  int prox;                  // proximo id (>= 1)
} LgcIndice;

void lgc_zerar(LgcIndice *x);
// 1 quando `txt` era um indice (o resto e ignorado); x zerado antes. Ativa que
// nao esta na lista vira a primeira conta (ou 0); prox fica acima de todo id.
int  lgc_ler(LgcIndice *x, const char *txt);
// O texto do indice. Devolve o tamanho escrito (truncado em n - 1).
size_t lgc_texto(const LgcIndice *x, char *dst, size_t n);
// O arquivo do token da conta `id` do servico `s`.
void lgc_arquivo(int s, int id, char *dst, size_t n);
// Posicao da conta `id` em x->c[s] (-1 nao esta).
int  lgc_pos(const LgcIndice *x, int s, int id);
const LgcConta *lgc_conta(const LgcIndice *x, int s, int id);
// Uma conta nova no fim da lista (NAO vira a ativa). Devolve o id; 0 cheia.
int  lgc_novo(LgcIndice *x, int s, long long agora);
// A ativa passa a ser `id` (0 = nenhuma). 1 quando mudou.
int  lgc_ativar(LgcIndice *x, int s, int id);
// Tira a conta `id`. Se era a ativa, a proxima da lista (ou a anterior, ou
// nenhuma) vira a ativa. Devolve o id da ativa depois (0 nenhuma).
int  lgc_remover(LgcIndice *x, int s, int id);
// Nome, e-mail e chave da conta `id` (NULL = nao mexe; TAB e quebra de linha
// viram espaco). Outra conta do mesmo servico com a mesma chave (nao vazia) e
// o mesmo login feito de novo: sai da lista. Devolve o id que saiu (0 nenhum);
// quem chama apaga o arquivo do token dele.
int  lgc_identidade(LgcIndice *x, int s, int id, const char *chave, const char *nome, const char *email);
// Sem indice: os arquivos antigos de uma conta por servico viram a conta
// ativa de cada servico (`temDrive` / `temYt`: o arquivo antigo tem token).
// Grava em *idDrive / *idYt o id criado (0 = nenhum). Devolve quantas criou.
int  lgc_migrar(LgcIndice *x, int temDrive, int temYt, long long agora, int *idDrive, int *idYt);

#endif
