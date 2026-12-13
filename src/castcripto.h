// CRIPTOGRAFIA DA TRANSMISSAO ("Enviar para a TV", cast.h). Codigo puro, sem
// rede, sem arquivo, sem alocacao: SHA-256 (FIPS 180-4), HMAC-SHA256 (RFC
// 2104), X25519 (RFC 7748, a curva da troca de chaves do pareamento) e a
// comparacao em tempo constante. Testado por tests/castproto.c com os vetores
// das RFCs.
//
// POR QUE PROPRIO: o mesmo motivo do atualizacao.c — a libcrypto do aparelho
// nao e garantida em todos os alvos, e o que a transmissao precisa cabe em
// poucas centenas de linhas. O X25519 segue a forma do TweetNaCl (dominio
// publico): constante no tempo, sem tabelas.
#ifndef NV_CASTCRIPTO_H
#define NV_CASTCRIPTO_H
#include <stddef.h>
#include <stdint.h>

#define CC_SHA_N 32

typedef struct { uint32_t h[8]; uint64_t n; unsigned char b[64]; size_t k; } CcSha;
void cc_sha_ini(CcSha *s);
void cc_sha_mais(CcSha *s, const void *p, size_t n);
void cc_sha_fim(CcSha *s, unsigned char out[CC_SHA_N]);
void cc_sha256(const void *p, size_t n, unsigned char out[CC_SHA_N]);

typedef struct { CcSha in, out; } CcHmac;
void cc_hmac_ini(CcHmac *h, const unsigned char *chave, size_t nChave);
void cc_hmac_mais(CcHmac *h, const void *p, size_t n);
void cc_hmac_fim(CcHmac *h, unsigned char out[CC_SHA_N]);
void cc_hmac(const unsigned char *chave, size_t nChave, const void *p, size_t n, unsigned char out[CC_SHA_N]);

// X25519: q = n * p (32 bytes cada). cc_x25519_base: a chave publica de n.
void cc_x25519(unsigned char q[32], const unsigned char n[32], const unsigned char p[32]);
void cc_x25519_base(unsigned char q[32], const unsigned char n[32]);

// 1 se iguais, sem atalho pelo primeiro byte diferente.
int cc_igual(const void *a, const void *b, size_t n);
// Zera de um jeito que o compilador nao apaga.
void cc_zerar(void *p, size_t n);

// Hex minusculo (dst com 2n+1 bytes) e o contrario: 1 = exatamente n bytes.
void cc_hex(const unsigned char *p, size_t n, char *dst);
int  cc_de_hex(const char *s, unsigned char *dst, size_t n);
#endif
