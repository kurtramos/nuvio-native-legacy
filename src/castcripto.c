// Ver castcripto.h.
#include "castcripto.h"
#include <string.h>

// --- SHA-256 ------------------------------------------------------------------
static const uint32_t K[64] = {
  0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
  0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
  0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
  0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
  0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
  0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
  0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
  0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2 };
#define ROR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static void bloco(CcSha *s, const unsigned char *p) {
  uint32_t w[64], a, b, c, d, e, f, g, h;
  int i;
  for (i = 0; i < 16; i++)
    w[i] = (uint32_t)p[i * 4] << 24 | (uint32_t)p[i * 4 + 1] << 16 | (uint32_t)p[i * 4 + 2] << 8 | p[i * 4 + 3];
  for (i = 16; i < 64; i++) {
    uint32_t s0 = ROR(w[i - 15], 7) ^ ROR(w[i - 15], 18) ^ (w[i - 15] >> 3);
    uint32_t s1 = ROR(w[i - 2], 17) ^ ROR(w[i - 2], 19) ^ (w[i - 2] >> 10);
    w[i] = w[i - 16] + s0 + w[i - 7] + s1;
  }
  a = s->h[0]; b = s->h[1]; c = s->h[2]; d = s->h[3];
  e = s->h[4]; f = s->h[5]; g = s->h[6]; h = s->h[7];
  for (i = 0; i < 64; i++) {
    uint32_t t1 = h + (ROR(e, 6) ^ ROR(e, 11) ^ ROR(e, 25)) + ((e & f) ^ (~e & g)) + K[i] + w[i];
    uint32_t t2 = (ROR(a, 2) ^ ROR(a, 13) ^ ROR(a, 22)) + ((a & b) ^ (a & c) ^ (b & c));
    h = g; g = f; f = e; e = d + t1; d = c; c = b; b = a; a = t1 + t2;
  }
  s->h[0] += a; s->h[1] += b; s->h[2] += c; s->h[3] += d;
  s->h[4] += e; s->h[5] += f; s->h[6] += g; s->h[7] += h;
}

void cc_sha_ini(CcSha *s) {
  static const uint32_t H0[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
                                  0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 };
  memcpy(s->h, H0, sizeof H0);
  s->n = 0; s->k = 0;
}
void cc_sha_mais(CcSha *s, const void *pv, size_t n) {
  const unsigned char *p = pv;
  s->n += (uint64_t)n * 8u;
  while (n) {
    size_t t = 64 - s->k;
    if (t > n) t = n;
    memcpy(s->b + s->k, p, t);
    s->k += t; p += t; n -= t;
    if (s->k == 64) { bloco(s, s->b); s->k = 0; }
  }
}
void cc_sha_fim(CcSha *s, unsigned char out[CC_SHA_N]) {
  unsigned char tam[8], um = 0x80, z = 0;
  uint64_t bits = s->n;
  int i;
  for (i = 0; i < 8; i++) tam[7 - i] = (unsigned char)(bits >> (i * 8));
  cc_sha_mais(s, &um, 1);
  while (s->k != 56) cc_sha_mais(s, &z, 1);
  cc_sha_mais(s, tam, 8);
  for (i = 0; i < 8; i++) {
    out[i * 4] = (unsigned char)(s->h[i] >> 24); out[i * 4 + 1] = (unsigned char)(s->h[i] >> 16);
    out[i * 4 + 2] = (unsigned char)(s->h[i] >> 8); out[i * 4 + 3] = (unsigned char)s->h[i];
  }
  cc_zerar(s, sizeof *s);
}
void cc_sha256(const void *p, size_t n, unsigned char out[CC_SHA_N]) {
  CcSha s;
  cc_sha_ini(&s); cc_sha_mais(&s, p, n); cc_sha_fim(&s, out);
}

// --- HMAC-SHA256 -----------------------------------------------------------------
void cc_hmac_ini(CcHmac *h, const unsigned char *chave, size_t nChave) {
  unsigned char k[64], ip[64], op[64];
  int i;
  memset(k, 0, sizeof k);
  if (nChave > 64) cc_sha256(chave, nChave, k);
  else if (nChave) memcpy(k, chave, nChave);
  for (i = 0; i < 64; i++) { ip[i] = k[i] ^ 0x36; op[i] = k[i] ^ 0x5c; }
  cc_sha_ini(&h->in); cc_sha_mais(&h->in, ip, 64);
  cc_sha_ini(&h->out); cc_sha_mais(&h->out, op, 64);
  cc_zerar(k, sizeof k); cc_zerar(ip, sizeof ip); cc_zerar(op, sizeof op);
}
void cc_hmac_mais(CcHmac *h, const void *p, size_t n) { cc_sha_mais(&h->in, p, n); }
void cc_hmac_fim(CcHmac *h, unsigned char out[CC_SHA_N]) {
  unsigned char d[CC_SHA_N];
  cc_sha_fim(&h->in, d);
  cc_sha_mais(&h->out, d, sizeof d);
  cc_sha_fim(&h->out, out);
  cc_zerar(d, sizeof d);
}
void cc_hmac(const unsigned char *chave, size_t nChave, const void *p, size_t n, unsigned char out[CC_SHA_N]) {
  CcHmac h;
  cc_hmac_ini(&h, chave, nChave); cc_hmac_mais(&h, p, n); cc_hmac_fim(&h, out);
}

// --- X25519 (forma do TweetNaCl) --------------------------------------------------
typedef long long gf[16];
static const gf C121665 = { 0xDB41, 1 };

static void car(gf o) {
  int i;
  long long c;
  for (i = 0; i < 16; i++) {
    o[i] += (1LL << 16);
    c = o[i] >> 16;
    o[(i + 1) * (i < 15)] += c - 1 + 37 * (c - 1) * (i == 15);
    o[i] -= c * 65536;
  }
}
static void sel(gf p, gf q, int b) {
  long long t, c = ~((long long)b - 1);
  int i;
  for (i = 0; i < 16; i++) { t = c & (p[i] ^ q[i]); p[i] ^= t; q[i] ^= t; }
}
static void empacotar(unsigned char *o, const gf n) {
  int i, j, b;
  gf m, t;
  for (i = 0; i < 16; i++) t[i] = n[i];
  car(t); car(t); car(t);
  for (j = 0; j < 2; j++) {
    m[0] = t[0] - 0xffed;
    for (i = 1; i < 15; i++) {
      m[i] = t[i] - 0xffff - ((m[i - 1] >> 16) & 1);
      m[i - 1] &= 0xffff;
    }
    m[15] = t[15] - 0x7fff - ((m[14] >> 16) & 1);
    b = (int)((m[15] >> 16) & 1);
    m[14] &= 0xffff;
    sel(t, m, 1 - b);
  }
  for (i = 0; i < 16; i++) { o[2 * i] = (unsigned char)(t[i] & 0xff); o[2 * i + 1] = (unsigned char)(t[i] >> 8); }
}
static void desempacotar(gf o, const unsigned char *n) {
  int i;
  for (i = 0; i < 16; i++) o[i] = n[2 * i] + ((long long)n[2 * i + 1] << 8);
  o[15] &= 0x7fff;
}
static void A(gf o, const gf a, const gf b) { int i; for (i = 0; i < 16; i++) o[i] = a[i] + b[i]; }
static void Z(gf o, const gf a, const gf b) { int i; for (i = 0; i < 16; i++) o[i] = a[i] - b[i]; }
static void M(gf o, const gf a, const gf b) {
  long long t[31];
  int i, j;
  for (i = 0; i < 31; i++) t[i] = 0;
  for (i = 0; i < 16; i++) for (j = 0; j < 16; j++) t[i + j] += a[i] * b[j];
  for (i = 0; i < 15; i++) t[i] += 38 * t[i + 16];
  for (i = 0; i < 16; i++) o[i] = t[i];
  car(o); car(o);
}
static void S(gf o, const gf a) { M(o, a, a); }
static void inverso(gf o, const gf in) {
  gf c;
  int a;
  for (a = 0; a < 16; a++) c[a] = in[a];
  for (a = 253; a >= 0; a--) {
    S(c, c);
    if (a != 2 && a != 4) M(c, c, in);
  }
  for (a = 0; a < 16; a++) o[a] = c[a];
}

void cc_x25519(unsigned char q[32], const unsigned char n[32], const unsigned char p[32]) {
  unsigned char z[32];
  long long r;
  gf x, a, b, c, d, e, f, x16, x32;
  int i;
  for (i = 0; i < 31; i++) z[i] = n[i];
  z[31] = (unsigned char)((n[31] & 127) | 64);
  z[0] &= 248;
  desempacotar(x, p);
  for (i = 0; i < 16; i++) { b[i] = x[i]; d[i] = a[i] = c[i] = 0; }
  a[0] = d[0] = 1;
  for (i = 254; i >= 0; --i) {
    r = (z[i >> 3] >> (i & 7)) & 1;
    sel(a, b, (int)r);
    sel(c, d, (int)r);
    A(e, a, c);
    Z(a, a, c);
    A(c, b, d);
    Z(b, b, d);
    S(d, e);
    S(f, a);
    M(a, c, a);
    M(c, b, e);
    A(e, a, c);
    Z(a, a, c);
    S(b, a);
    Z(c, d, f);
    M(a, c, C121665);
    A(a, a, d);
    M(c, c, a);
    M(a, d, f);
    M(d, b, x);
    S(b, e);
    sel(a, b, (int)r);
    sel(c, d, (int)r);
  }
  for (i = 0; i < 16; i++) { x16[i] = a[i]; x32[i] = c[i]; }
  inverso(x32, x32);
  M(x16, x16, x32);
  empacotar(q, x16);
  cc_zerar(z, sizeof z);
}
void cc_x25519_base(unsigned char q[32], const unsigned char n[32]) {
  static const unsigned char nove[32] = { 9 };
  cc_x25519(q, n, nove);
}

// --- apoio -------------------------------------------------------------------------
int cc_igual(const void *a, const void *b, size_t n) {
  const volatile unsigned char *x = a, *y = b;
  unsigned char d = 0;
  size_t i;
  for (i = 0; i < n; i++) d |= (unsigned char)(x[i] ^ y[i]);
  return d == 0;
}
void cc_zerar(void *p, size_t n) {
  volatile unsigned char *v = p;
  while (n--) *v++ = 0;
}
void cc_hex(const unsigned char *p, size_t n, char *dst) {
  static const char H[] = "0123456789abcdef";
  size_t i;
  for (i = 0; i < n; i++) { dst[2 * i] = H[p[i] >> 4]; dst[2 * i + 1] = H[p[i] & 15]; }
  dst[2 * n] = 0;
}
static int nib(int c) {
  return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10
       : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}
int cc_de_hex(const char *s, unsigned char *dst, size_t n) {
  size_t i;
  if (!s || strlen(s) != n * 2) return 0;
  for (i = 0; i < n; i++) {
    int a = nib((unsigned char)s[2 * i]), b = nib((unsigned char)s[2 * i + 1]);
    if (a < 0 || b < 0) return 0;
    dst[i] = (unsigned char)(a * 16 + b);
  }
  return 1;
}
