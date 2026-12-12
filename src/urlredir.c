// URL de redirecionamento no lugar da lista (urlredir.h). Puro: sem rede,
// sem estado, sem log (a URL pode trazer usuario e senha).
#include "urlredir.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int igualCi(const char *s, const char *p, size_t k) {
  size_t i;
  for (i = 0; i < k; i++)
    if (!s[i] || tolower((unsigned char)s[i]) != (unsigned char)p[i]) return 0;
  return 1;
}
static int ehHttp(const char *s) { return igualCi(s, "http://", 7) || igualCi(s, "https://", 8); }
static int ehLetra(int c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
static int hexv(int c) {
  return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

// O host do Google, sem porta: [www.]google.<tld>, com tld = com, duas letras
// (google.de), ou com./co. + duas letras (google.com.ph, google.co.uk).
// "google.exemplo.com" nao passa.
static int hostGoogle(const char *h, size_t n) {
  char b[64];
  const char *p;
  size_t i, k;
  if (!n || n >= sizeof b) return 0;
  for (i = 0; i < n; i++) b[i] = (char)tolower((unsigned char)h[i]);
  b[n] = 0;
  if (b[n - 1] == '.') b[--n] = 0;          // "google.com." (FQDN)
  p = b;
  if (!strncmp(p, "www.", 4)) p += 4;
  if (strncmp(p, "google.", 7)) return 0;
  p += 7;
  if (!strcmp(p, "com")) return 1;
  k = strlen(p);
  if (k == 2) return ehLetra(p[0]) && ehLetra(p[1]);
  if (!strncmp(p, "com.", 4)) p += 4;
  else if (!strncmp(p, "co.", 3)) p += 3;
  else return 0;
  return strlen(p) == 2 && ehLetra(p[0]) && ehLetra(p[1]);
}

// %XX de [s, s+n) para `dst`; o % sem dois hexadecimais fica como esta.
static void decodificar(const char *s, size_t n, char *dst) {
  size_t i, k = 0;
  for (i = 0; i < n; i++) {
    int c = (unsigned char)s[i];
    if (c == '%' && i + 2 < n && hexv(s[i + 1]) >= 0 && hexv(s[i + 2]) >= 0) {
      c = hexv(s[i + 1]) * 16 + hexv(s[i + 2]);
      i += 2;
    }
    dst[k++] = (char)c;
  }
  dst[k] = 0;
}

// O destino aceito: http(s)://host, sem espaco nem caractere de controle
// (um %00 ou %0A no meio e lixo, nao lista).
static int destinoValido(const char *s) {
  const char *h;
  if (!ehHttp(s)) return 0;
  h = strstr(s, "://") + 3;
  if (!*h || *h == '/' || *h == '?' || *h == '#') return 0;
  for (; *s; s++) if ((unsigned char)*s <= ' ' || (unsigned char)*s == 0x7f) return 0;
  return 1;
}

// Uma camada: `url` e google.<tld>/url?...q=|url=... ? `dst` tem pelo menos
// strlen(url)+1 bytes (o decodificado nunca e maior).
static int umaVolta(const char *url, char *dst) {
  const char *p = url, *h, *fimAut, *q;
  if (igualCi(p, "https://", 8)) p += 8;
  else if (igualCi(p, "http://", 7)) p += 7;
  else {
    const char *sep = p + strcspn(p, ":/?#");
    if (sep[0] == ':' && sep[1] == '/' && sep[2] == '/') return 0;   // outro esquema
  }
  h = p;
  fimAut = h + strcspn(h, "/?#");
  if (memchr(h, '@', (size_t)(fimAut - h))) return 0;   // usuario@: nao e o link do Google
  p = h + strcspn(h, ":/?#");
  if (p > fimAut) p = fimAut;
  if (!hostGoogle(h, (size_t)(p - h))) return 0;
  if (*p == ':') { p++; while (isdigit((unsigned char)*p)) p++; }
  if (p != fimAut || strncmp(p, "/url?", 5)) return 0;
  for (q = p + 5; *q && *q != '#';) {
    const char *fim = q + strcspn(q, "&#");
    const char *igual = memchr(q, '=', (size_t)(fim - q));
    if (igual) {
      size_t kn = (size_t)(igual - q);
      if ((kn == 1 && q[0] == 'q') || (kn == 3 && !strncmp(q, "url", 3))) {
        decodificar(igual + 1, (size_t)(fim - igual - 1), dst);
        if (destinoValido(dst)) return 1;
      }
    }
    q = *fim == '&' ? fim + 1 : fim;
  }
  dst[0] = 0;
  return 0;
}

int urlredir_google(const char *url, char *dst, size_t n) {
  char *a, *b;
  size_t k;
  int volta, achou = 0;
  if (!dst || !n) return 0;
  if (!url) { dst[0] = 0; return 0; }
  while (*url == ' ' || *url == '\t') url++;
  k = strlen(url);
  while (k && (url[k - 1] == ' ' || url[k - 1] == '\t' || url[k - 1] == '\r' || url[k - 1] == '\n')) k--;
  a = malloc(k + 1);
  b = malloc(k + 1);
  if (!a || !b) {
    free(a); free(b);
    if (dst != url) snprintf(dst, n, "%s", url);
    return 0;
  }
  memcpy(a, url, k); a[k] = 0;
  // Ate tres camadas (um link do Google copiado de dentro de outro).
  for (volta = 0; volta < 3 && umaVolta(a, b); volta++) {
    char *t = a; a = b; b = t;
    achou = 1;
  }
  if (achou && strlen(a) >= n) achou = 0;   // nao cabe: fica a original
  if (achou) memcpy(dst, a, strlen(a) + 1);
  else if (dst != url) snprintf(dst, n, "%s", url);
  free(a); free(b);
  return achou;
}

// --- meta refresh -------------------------------------------------------------
static const char *achaCi(const char *s, const char *fim, const char *agulha) {
  size_t k = strlen(agulha);
  for (; s + k <= fim; s++)
    if (igualCi(s, agulha, k)) return s;
  return NULL;
}
static const char *pularEspaco(const char *s, const char *fim) {
  while (s < fim && isspace((unsigned char)*s)) s++;
  return s;
}
// O valor do atributo `nome` dentro de [m, t): [*ini, *fim).
static int atributo(const char *m, const char *t, const char *nome, const char **ini, const char **fim) {
  const char *a = m;
  size_t k = strlen(nome);
  while ((a = achaCi(a, t, nome)) != NULL) {
    const char *v = a + k;
    int limpo = a > m && (isspace((unsigned char)a[-1]) || a[-1] == '"' || a[-1] == '\'');
    a = v;
    if (!limpo) continue;
    v = pularEspaco(v, t);
    if (v >= t || *v != '=') continue;
    v = pularEspaco(v + 1, t);
    if (v < t && (*v == '"' || *v == '\'')) {
      const char *e = memchr(v + 1, *v, (size_t)(t - v - 1));
      if (!e) return 0;
      *ini = v + 1; *fim = e;
    } else {
      const char *e = v;
      while (e < t && !isspace((unsigned char)*e)) e++;
      *ini = v; *fim = e;
    }
    return 1;
  }
  return 0;
}

int urlredir_meta_refresh(const char *corpo, size_t n, char *dst, size_t nd) {
  const char *fim, *m;
  if (!dst || !nd) return 0;
  dst[0] = 0;
  if (!corpo) return 0;
  fim = corpo + n;
  for (m = corpo; (m = achaCi(m, fim, "<meta")) != NULL;) {
    const char *t = memchr(m, '>', (size_t)(fim - m)), *ei, *ef, *v, *vf;
    if (!t) return 0;
    m += 5;
    if (!atributo(m, t, "http-equiv", &ei, &ef) || ef - ei != 7 || !igualCi(ei, "refresh", 7) ||
        !atributo(m, t, "content", &v, &vf)) { m = t; continue; }
    // content="0; url=https://..." (ou "0;URL='...'", ou so "0")
    while (v < vf && (isdigit((unsigned char)*v) || *v == '.' || isspace((unsigned char)*v))) v++;
    if (v < vf && (*v == ';' || *v == ',')) v++;
    v = pularEspaco(v, vf);
    if (vf - v >= 3 && igualCi(v, "url", 3)) {
      const char *w = pularEspaco(v + 3, vf);
      if (w < vf && *w == '=') v = pularEspaco(w + 1, vf);
    }
    if (v < vf && (*v == '\'' || *v == '"')) {
      const char *e = memchr(v + 1, *v, (size_t)(vf - v - 1));
      v++;
      if (e) vf = e;
    }
    { size_t k = 0;
      while (v < vf && k + 1 < nd) {
        if (*v == '&' && vf - v >= 5 && igualCi(v, "&amp;", 5)) { dst[k++] = '&'; v += 5; }
        else if (*v == '&' && vf - v >= 5 && !strncmp(v, "&#38;", 5)) { dst[k++] = '&'; v += 5; }
        else if (*v == '&' && vf - v >= 6 && igualCi(v, "&#x26;", 6)) { dst[k++] = '&'; v += 6; }
        else dst[k++] = *v++;
      }
      if (v < vf) { dst[0] = 0; return 0; }   // nao coube
      while (k && isspace((unsigned char)dst[k - 1])) k--;
      dst[k] = 0; }
    if (destinoValido(dst)) return 1;
    dst[0] = 0;
    m = t;
  }
  return 0;
}
