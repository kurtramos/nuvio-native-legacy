// O PROTOCOLO DA TRANSMISSAO ("Enviar para a TV", cast.h), a parte pura:
// pareamento, codigo de conferencia, assinatura dos pedidos, janela contra
// repeticao, JSON minimo e o arquivo dos pares. Sem rede e sem relogio
// proprio: quem chama passa o tempo. Testado por tests/castproto.c.
//
// PAREAMENTO (resumo; o desenho inteiro esta em docs/KURT-FORK.md, "Send to TV"):
//   1. celular -> TV: chave publica X25519 efemera pkP, id e nome.
//   2. TV -> celular: chave efemera pkT e o COMPROMISSO c = H(nT | pkT | pkP),
//      ANTES de ver o nonce do celular.
//   3. celular -> TV: o nonce nP (16 bytes).
//   4. TV -> celular: nT. O celular confere o compromisso.
//   Os dois mostram o codigo de 6 digitos de H(pkP | pkT | nP | nT). Quem
//   estiver no meio teria de acertar o codigo da outra ponta sem poder
//   escolher depois de ver o nonce: uma chance em um milhao.
//   O segredo e HMAC(X25519(skX, pkY), pkP | pkT | nP | nT | ids): ninguem que
//   so ouviu a rede o calcula. A TV prova que o tem (cp_confirmacao) quando
//   aceita.
//
// PEDIDOS DEPOIS DO PAREAMENTO: cabecalho X-NV-Auth "<id> <contador> <hora>
// <hmac>", com o HMAC do segredo sobre metodo, caminho, id, contador, hora e o
// corpo. A TV recusa hora fora de CP_JANELA_S e contador que nao cresce. A
// resposta leva X-NV-Sig (HMAC do contador e do corpo).
#ifndef NV_CASTPROTO_H
#define NV_CASTPROTO_H
#include <stddef.h>
#include <stdint.h>
#include "castcripto.h"

#define CP_ID_N      33      // 32 hex + NUL
#define CP_NOME_N    64
#define CP_NONCE_N   16
#define CP_JANELA_S  90      // hora do pedido: no maximo isto longe da TV
#define CP_PARES_MAX 16

// --- pareamento -------------------------------------------------------------------
// O codigo de conferencia, 0..999999 (mostrado "482 913", cp_codigo_texto).
int  cp_codigo(const unsigned char pkP[32], const unsigned char pkT[32],
               const unsigned char nP[CP_NONCE_N], const unsigned char nT[CP_NONCE_N]);
void cp_codigo_texto(int codigo, char dst[8]);
void cp_compromisso(const unsigned char nT[CP_NONCE_N], const unsigned char pkT[32],
                    const unsigned char pkP[32], unsigned char out[CC_SHA_N]);
// O segredo do par a partir do segredo X25519 (`dh`) e de tudo o que foi trocado.
void cp_segredo(const unsigned char dh[32], const unsigned char pkP[32], const unsigned char pkT[32],
                const unsigned char nP[CP_NONCE_N], const unsigned char nT[CP_NONCE_N],
                const char *idP, const char *idT, unsigned char out[CC_SHA_N]);
// A prova de que a TV tem o mesmo segredo, presa a sessao de pareamento.
void cp_confirmacao(const unsigned char segredo[32], const char *sessao, char hex[65]);

// --- pedidos assinados --------------------------------------------------------------
void cp_assinar(const unsigned char segredo[32], const char *metodo, const char *caminho,
                const char *id, long long contador, long long hora,
                const char *corpo, size_t n, char hex[65]);
// "<id> <contador> <hora> <hmac>"; 1 = montou.
int  cp_auth_montar(char *dst, size_t n, const unsigned char segredo[32], const char *metodo,
                    const char *caminho, const char *id, long long contador, long long hora,
                    const char *corpo, size_t nCorpo);
// Le o cabecalho. 1 = os quatro campos vieram bem formados.
int  cp_auth_ler(const char *h, char id[CP_ID_N], long long *contador, long long *hora, char hex[65]);

enum { CP_OK = 0, CP_ASSINATURA = 1, CP_FORA_DA_HORA = 2, CP_REPETIDO = 3, CP_MALFORMADO = 4 };
// Confere um pedido ja lido (cp_auth_ler) contra o segredo do id e o ultimo
// contador aceito dele (`*ultimo`, atualizado so quando CP_OK). `agora` = a
// hora da TV.
int  cp_conferir(const unsigned char segredo[32], const char *metodo, const char *caminho,
                 const char *id, long long contador, long long hora, const char *hex,
                 const char *corpo, size_t n, long long agora, long long *ultimo);
void cp_assinar_resposta(const unsigned char segredo[32], long long contador,
                         const char *corpo, size_t n, char hex[65]);

// --- JSON minimo (objeto plano; listas de textos) ---------------------------------
// Texto da chave no nivel de cima, decodificado (\" \\ \n \uXXXX). 1 = achou.
int  cp_json_txt(const char *json, const char *chave, char *dst, size_t n);
// Numero da chave (inteiro ou com ponto). 1 = achou.
int  cp_json_num(const char *json, const char *chave, double *v);
// O i-esimo texto da lista `chave` ("aud":["a","b"]). 1 = existe.
int  cp_json_lista(const char *json, const char *chave, int i, char *dst, size_t n);
// Acrescenta `s` escapado (sem as aspas) em dst a partir de *k. Corta sem
// quebrar UTF-8 quando falta espaco.
void cp_json_esc(char *dst, size_t n, size_t *k, const char *s);

// --- endereco de quem chama ---------------------------------------------------------
// IPv4 em ordem do host: 10/8, 172.16/12, 192.168/16, 169.254/16 e 127/8.
int  cp_ip_local(uint32_t ip);

// --- limite de tentativas (janela deslizante simples) --------------------------------
typedef struct { long long t[8]; int n; } CpLimite;
// 1 = cabe mais uma em `janela` segundos (no maximo `max` <= 8); registra.
int  cp_limite(CpLimite *l, long long agora, int max, int janela);

// --- os pares guardados (transmissao-pares.txt, so neste aparelho) --------------------
// papel 't' = uma TV para onde este aparelho envia; 'c' = um celular que esta
// TV aceita sem perguntar.
typedef struct {
  char papel;
  char id[CP_ID_N];
  char nome[CP_NOME_N];
  char modelo[CP_NOME_N];
  unsigned char segredo[32];
  char host[48];
  int  porta;
  long long quando;
} CpPar;
// Uma linha por par, campos separados por TAB. Devolve quantos leu.
int  cp_pares_ler(const char *txt, CpPar *out, int max);
// Texto do arquivo (malloc nao: dst/n). 1 = coube.
int  cp_pares_texto(const CpPar *p, int n, char *dst, size_t cap);
// Nome visivel limpo: sem TAB/quebra/controle, sem espaco nas pontas, cortado
// em CP_NOME_N-1 bytes sem partir UTF-8. Vazio vira "".
void cp_nome_limpo(const char *s, char *dst, size_t n);
#endif
