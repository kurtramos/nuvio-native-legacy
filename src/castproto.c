// Ver castproto.h.
#include "castproto.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- pareamento -----------------------------------------------------------------------
int cp_codigo(const unsigned char pkP[32], const unsigned char pkT[32],
              const unsigned char nP[CP_NONCE_N], const unsigned char nT[CP_NONCE_N]) {
  static const char rotulo[] = "nvlegacy-codigo-v1";
  unsigned char h[CC_SHA_N];
  CcSha s;
  uint32_t v;
  cc_sha_ini(&s);
  cc_sha_mais(&s, rotulo, sizeof rotulo - 1);
  cc_sha_mais(&s, pkP, 32); cc_sha_mais(&s, pkT, 32);
  cc_sha_mais(&s, nP, CP_NONCE_N); cc_sha_mais(&s, nT, CP_NONCE_N);
  cc_sha_fim(&s, h);
  v = (uint32_t)h[0] << 24 | (uint32_t)h[1] << 16 | (uint32_t)h[2] << 8 | h[3];
  return (int)(v % 1000000u);
}
void cp_codigo_texto(int c, char dst[8]) {
  if (c < 0) c = -c;
  c %= 1000000;
  snprintf(dst, 8, "%03d %03d", c / 1000, c % 1000);
}
void cp_compromisso(const unsigned char nT[CP_NONCE_N], const unsigned char pkT[32],
                    const unsigned char pkP[32], unsigned char out[CC_SHA_N]) {
  static const char rotulo[] = "nvlegacy-compromisso-v1";
  CcSha s;
  cc_sha_ini(&s);
  cc_sha_mais(&s, rotulo, sizeof rotulo - 1);
  cc_sha_mais(&s, nT, CP_NONCE_N); cc_sha_mais(&s, pkT, 32); cc_sha_mais(&s, pkP, 32);
  cc_sha_fim(&s, out);
}
void cp_segredo(const unsigned char dh[32], const unsigned char pkP[32], const unsigned char pkT[32],
                const unsigned char nP[CP_NONCE_N], const unsigned char nT[CP_NONCE_N],
                const char *idP, const char *idT, unsigned char out[CC_SHA_N]) {
  static const char rotulo[] = "nvlegacy-par-v1";
  CcHmac h;
  unsigned char zero = 0;
  cc_hmac_ini(&h, dh, 32);
  cc_hmac_mais(&h, rotulo, sizeof rotulo - 1);
  cc_hmac_mais(&h, pkP, 32); cc_hmac_mais(&h, pkT, 32);
  cc_hmac_mais(&h, nP, CP_NONCE_N); cc_hmac_mais(&h, nT, CP_NONCE_N);
  cc_hmac_mais(&h, idP ? idP : "", idP ? strlen(idP) : 0); cc_hmac_mais(&h, &zero, 1);
  cc_hmac_mais(&h, idT ? idT : "", idT ? strlen(idT) : 0);
  cc_hmac_fim(&h, out);
}
void cp_confirmacao(const unsigned char segredo[32], const char *sessao, char hex[65]) {
  static const char rotulo[] = "nvlegacy-aceito-v1|";
  unsigned char m[CC_SHA_N];
  CcHmac h;
  cc_hmac_ini(&h, segredo, 32);
  cc_hmac_mais(&h, rotulo, sizeof rotulo - 1);
  cc_hmac_mais(&h, sessao ? sessao : "", sessao ? strlen(sessao) : 0);
  cc_hmac_fim(&h, m);
  cc_hex(m, sizeof m, hex);
}

// --- pedidos assinados ------------------------------------------------------------------
void cp_assinar(const unsigned char segredo[32], const char *metodo, const char *caminho,
                const char *id, long long contador, long long hora,
                const char *corpo, size_t n, char hex[65]) {
  char cab[256];
  unsigned char m[CC_SHA_N];
  CcHmac h;
  int k = snprintf(cab, sizeof cab, "nvlegacy-pedido-v1\n%s\n%s\n%s\n%lld\n%lld\n",
                   metodo ? metodo : "", caminho ? caminho : "", id ? id : "", contador, hora);
  if (k < 0) k = 0;
  if ((size_t)k >= sizeof cab) k = (int)sizeof cab - 1;
  cc_hmac_ini(&h, segredo, 32);
  cc_hmac_mais(&h, cab, (size_t)k);
  if (corpo && n) cc_hmac_mais(&h, corpo, n);
  cc_hmac_fim(&h, m);
  cc_hex(m, sizeof m, hex);
}
int cp_auth_montar(char *dst, size_t n, const unsigned char segredo[32], const char *metodo,
                   const char *caminho, const char *id, long long contador, long long hora,
                   const char *corpo, size_t nCorpo) {
  char hex[65];
  int k;
  cp_assinar(segredo, metodo, caminho, id, contador, hora, corpo, nCorpo, hex);
  k = snprintf(dst, n, "%s %lld %lld %s", id, contador, hora, hex);
  return k > 0 && (size_t)k < n;
}
static int soHex(const char *s, size_t n) {
  size_t i;
  if (strlen(s) != n) return 0;
  for (i = 0; i < n; i++) if (!isxdigit((unsigned char)s[i])) return 0;
  return 1;
}
int cp_auth_ler(const char *h, char id[CP_ID_N], long long *contador, long long *hora, char hex[65]) {
  char a[CP_ID_N + 8], b[24], c[24], d[72];
  char *f;
  if (!h || sscanf(h, "%40s %23s %23s %71s", a, b, c, d) != 4) return 0;
  if (!soHex(a, 32) || !soHex(d, 64)) return 0;
  *contador = strtoll(b, &f, 10); if (*f || *contador <= 0) return 0;
  *hora = strtoll(c, &f, 10); if (*f || *hora <= 0) return 0;
  snprintf(id, CP_ID_N, "%s", a);
  snprintf(hex, 65, "%s", d);
  return 1;
}
int cp_conferir(const unsigned char segredo[32], const char *metodo, const char *caminho,
                const char *id, long long contador, long long hora, const char *hex,
                const char *corpo, size_t n, long long agora, long long *ultimo) {
  char esperado[65];
  if (!id || !hex || strlen(hex) != 64 || contador <= 0) return CP_MALFORMADO;
  cp_assinar(segredo, metodo, caminho, id, contador, hora, corpo, n, esperado);
  // A assinatura primeiro: hora e contador de um pedido falso nao dizem nada.
  if (!cc_igual(esperado, hex, 64)) return CP_ASSINATURA;
  if (hora > agora + CP_JANELA_S || hora < agora - CP_JANELA_S) return CP_FORA_DA_HORA;
  if (ultimo && contador <= *ultimo) return CP_REPETIDO;
  if (ultimo) *ultimo = contador;
  return CP_OK;
}
void cp_assinar_resposta(const unsigned char segredo[32], long long contador,
                         const char *corpo, size_t n, char hex[65]) {
  char cab[64];
  unsigned char m[CC_SHA_N];
  CcHmac h;
  int k = snprintf(cab, sizeof cab, "nvlegacy-resposta-v1\n%lld\n", contador);
  cc_hmac_ini(&h, segredo, 32);
  cc_hmac_mais(&h, cab, (size_t)(k > 0 ? k : 0));
  if (corpo && n) cc_hmac_mais(&h, corpo, n);
  cc_hmac_fim(&h, m);
  cc_hex(m, sizeof m, hex);
}

// --- JSON minimo --------------------------------------------------------------------------
static const char *pularEsp(const char *p) { while (*p == ' ' || *p == '\t' || *p == '\r' || *p == '\n') p++; return p; }
// Fim de um texto que comeca em p (p aponta para a aspa de abertura).
static const char *fimTexto(const char *p) {
  p++;
  while (*p && *p != '"') { if (*p == '\\' && p[1]) p++; p++; }
  return *p == '"' ? p + 1 : NULL;
}
// Pula um valor qualquer (texto, numero, objeto, lista, literal).
static const char *pularValor(const char *p) {
  int prof = 0;
  p = pularEsp(p);
  if (*p == '"') return fimTexto(p);
  if (*p != '{' && *p != '[') {
    while (*p && *p != ',' && *p != '}' && *p != ']') p++;
    return p;
  }
  for (; *p; p++) {
    if (*p == '"') { p = fimTexto(p); if (!p) return NULL; p--; continue; }
    if (*p == '{' || *p == '[') prof++;
    else if (*p == '}' || *p == ']') { if (--prof == 0) return p + 1; }
  }
  return NULL;
}
// Onde comeca o valor da chave no nivel de cima.
static const char *valorDe(const char *json, const char *chave) {
  const char *p;
  size_t nk;
  if (!json || !chave) return NULL;
  p = pularEsp(json);
  if (*p != '{') return NULL;
  nk = strlen(chave);
  p++;
  for (;;) {
    const char *k0, *k1;
    p = pularEsp(p);
    if (*p == '}' || !*p) return NULL;
    if (*p != '"') return NULL;
    k0 = p + 1;
    k1 = fimTexto(p);
    if (!k1) return NULL;
    p = pularEsp(k1);
    if (*p != ':') return NULL;
    p = pularEsp(p + 1);
    if ((size_t)(k1 - 1 - k0) == nk && !memcmp(k0, chave, nk)) return p;
    p = pularValor(p);
    if (!p) return NULL;
    p = pularEsp(p);
    if (*p == ',') p++;
  }
}
static int hex4(const char *p) {
  int v = 0, i;
  for (i = 0; i < 4; i++) {
    int c = (unsigned char)p[i], d = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10
          : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
    if (d < 0) return -1;
    v = v * 16 + d;
  }
  return v;
}
// Decodifica o texto que comeca na aspa `p`.
static int lerTexto(const char *p, char *dst, size_t n) {
  size_t k = 0;
  if (!p || *p != '"' || !n) return 0;
  p++;
  while (*p && *p != '"') {
    unsigned cp = 0;
    char u[4];
    int nu = 0;
    if (*p == '\\') {
      p++;
      switch (*p) {
        case 'n': u[0] = '\n'; nu = 1; break;
        case 't': u[0] = '\t'; nu = 1; break;
        case 'r': u[0] = '\r'; nu = 1; break;
        case 'b': case 'f': u[0] = ' '; nu = 1; break;
        case 'u': {
          int v = hex4(p + 1);
          if (v < 0) return 0;
          cp = (unsigned)v; p += 4;
          if (cp >= 0xD800 && cp < 0xDC00 && p[1] == '\\' && p[2] == 'u') {
            int w = hex4(p + 3);
            if (w >= 0xDC00 && w < 0xE000) { cp = 0x10000 + ((cp - 0xD800) << 10) + ((unsigned)w - 0xDC00); p += 6; }
          }
          if (cp < 0x80) { u[0] = (char)cp; nu = 1; }
          else if (cp < 0x800) { u[0] = (char)(0xC0 | (cp >> 6)); u[1] = (char)(0x80 | (cp & 63)); nu = 2; }
          else if (cp < 0x10000) { u[0] = (char)(0xE0 | (cp >> 12)); u[1] = (char)(0x80 | ((cp >> 6) & 63)); u[2] = (char)(0x80 | (cp & 63)); nu = 3; }
          else { u[0] = (char)(0xF0 | (cp >> 18)); u[1] = (char)(0x80 | ((cp >> 12) & 63)); u[2] = (char)(0x80 | ((cp >> 6) & 63)); u[3] = (char)(0x80 | (cp & 63)); nu = 4; }
          break; }
        case 0: return 0;
        default: u[0] = *p; nu = 1; break;
      }
      p++;
    } else { u[0] = *p++; nu = 1; }
    if (k + (size_t)nu >= n) break;   // corta sem partir o caractere
    memcpy(dst + k, u, (size_t)nu); k += (size_t)nu;
  }
  dst[k] = 0;
  return 1;
}
int cp_json_txt(const char *json, const char *chave, char *dst, size_t n) {
  const char *v = valorDe(json, chave);
  if (!dst || !n) return 0;
  dst[0] = 0;
  if (!v || *v != '"') return 0;
  return lerTexto(v, dst, n);
}
int cp_json_num(const char *json, const char *chave, double *out) {
  const char *v = valorDe(json, chave);
  char *f;
  double d;
  if (!v) return 0;
  if (*v == '"') {   // "pos":"12.5" tambem vale
    char t[48];
    if (!lerTexto(v, t, sizeof t)) return 0;
    d = strtod(t, &f);
    if (f == t) return 0;
  } else {
    d = strtod(v, &f);
    if (f == v) return 0;
  }
  if (d != d) return 0;   // NaN
  if (out) *out = d;
  return 1;
}
int cp_json_lista(const char *json, const char *chave, int i, char *dst, size_t n) {
  const char *p = valorDe(json, chave);
  int k = 0;
  if (!dst || !n) return 0;
  dst[0] = 0;
  if (!p || *p != '[' || i < 0) return 0;
  p = pularEsp(p + 1);
  while (*p && *p != ']') {
    if (*p == '"') {
      if (k == i) return lerTexto(p, dst, n);
      p = fimTexto(p);
    } else p = pularValor(p);
    if (!p) return 0;
    k++;
    p = pularEsp(p);
    if (*p == ',') p = pularEsp(p + 1);
  }
  return 0;
}
void cp_json_esc(char *dst, size_t n, size_t *kk, const char *s) {
  size_t k = *kk;
  if (!dst || !n || k >= n) return;
  for (; s && *s; s++) {
    unsigned char c = (unsigned char)*s;
    char e[8];
    size_t ne;
    if (c == '"' || c == '\\') { e[0] = '\\'; e[1] = (char)c; ne = 2; }
    else if (c == '\n') { e[0] = '\\'; e[1] = 'n'; ne = 2; }
    else if (c == '\t') { e[0] = '\\'; e[1] = 't'; ne = 2; }
    else if (c < 0x20) { snprintf(e, sizeof e, "\\u%04x", c); ne = 6; }
    else if (c >= 0x80) {
      // Um caractere UTF-8 inteiro ou nada.
      size_t m = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 1, j;
      for (j = 1; j < m; j++) if (((unsigned char)s[j] & 0xC0) != 0x80) { m = 1; break; }
      if (k + m >= n) break;
      memcpy(dst + k, s, m); k += m; s += m - 1;
      continue;
    } else { e[0] = (char)c; ne = 1; }
    if (k + ne >= n) break;
    memcpy(dst + k, e, ne); k += ne;
  }
  dst[k] = 0;
  *kk = k;
}

// --- endereco ---------------------------------------------------------------------------
int cp_ip_local(uint32_t h) {
  return (h >> 24) == 10 || (h >> 20) == 0xAC1 || (h >> 16) == 0xC0A8 ||
         (h >> 16) == 0xA9FE || (h >> 24) == 127;
}

// --- limite -------------------------------------------------------------------------------
int cp_limite(CpLimite *l, long long agora, int max, int janela) {
  int i, k = 0;
  if (max > 8) max = 8;
  for (i = 0; i < l->n; i++) if (l->t[i] > agora - janela && l->t[i] <= agora) l->t[k++] = l->t[i];
  l->n = k;
  if (l->n >= max) return 0;
  l->t[l->n++] = agora;
  return 1;
}

// --- pares ---------------------------------------------------------------------------------
void cp_nome_limpo(const char *s, char *dst, size_t n) {
  size_t k = 0;
  if (!dst || !n) return;
  dst[0] = 0;
  if (!s) return;
  while (*s == ' ') s++;
  while (*s) {
    unsigned char c = (unsigned char)*s;
    size_t m = 1, j;
    if (c < 0x20 || c == 0x7f) { s++; if (k && dst[k - 1] != ' ' && k + 1 < n) dst[k++] = ' '; continue; }
    if (c >= 0x80) {
      m = c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 0;
      for (j = 1; j < m; j++) if (((unsigned char)s[j] & 0xC0) != 0x80) { m = 0; break; }
      if (!m) { s++; continue; }   // byte solto: fora
    }
    if (k + m >= n) break;
    memcpy(dst + k, s, m); k += m; s += m;
  }
  while (k && dst[k - 1] == ' ') k--;
  dst[k] = 0;
}

int cp_pares_ler(const char *txt, CpPar *out, int max) {
  int n = 0;
  const char *l = txt;
  while (l && *l && n < max) {
    const char *f = strchr(l, '\n');
    size_t len = f ? (size_t)(f - l) : strlen(l);
    char linha[512], *campo[8];
    int nc = 0;
    if (len < sizeof linha) {
      char *p;
      memcpy(linha, l, len); linha[len] = 0;
      if (len && linha[len - 1] == '\r') linha[len - 1] = 0;
      p = linha;
      campo[nc++] = p;
      while ((p = strchr(p, '\t')) != NULL && nc < 8) { *p++ = 0; campo[nc++] = p; }
      if (nc == 8 && (campo[0][0] == 't' || campo[0][0] == 'c') && !campo[0][1] &&
          soHex(campo[1], 32) && cc_de_hex(campo[4], out[n].segredo, 32)) {
        CpPar *q = &out[n];
        q->papel = campo[0][0];
        snprintf(q->id, sizeof q->id, "%s", campo[1]);
        cp_nome_limpo(campo[2], q->nome, sizeof q->nome);
        cp_nome_limpo(campo[3], q->modelo, sizeof q->modelo);
        snprintf(q->host, sizeof q->host, "%s", campo[5]);
        q->porta = atoi(campo[6]);
        if (q->porta < 0 || q->porta > 65535) q->porta = 0;
        q->quando = strtoll(campo[7], NULL, 10);
        n++;
      }
    }
    l = f ? f + 1 : NULL;
  }
  return n;
}

int cp_pares_texto(const CpPar *p, int n, char *dst, size_t cap) {
  size_t k = 0;
  int i;
  if (!dst || !cap) return 0;
  dst[0] = 0;
  for (i = 0; i < n; i++) {
    char hex[65], nome[CP_NOME_N], modelo[CP_NOME_N];
    int w;
    cc_hex(p[i].segredo, 32, hex);
    cp_nome_limpo(p[i].nome, nome, sizeof nome);
    cp_nome_limpo(p[i].modelo, modelo, sizeof modelo);
    w = snprintf(dst + k, cap - k, "%c\t%s\t%s\t%s\t%s\t%s\t%d\t%lld\n", p[i].papel, p[i].id, nome, modelo,
                 hex, p[i].host, p[i].porta, p[i].quando);
    cc_zerar(hex, sizeof hex);
    if (w < 0 || (size_t)w >= cap - k) { dst[k] = 0; return 0; }
    k += (size_t)w;
  }
  return 1;
}
