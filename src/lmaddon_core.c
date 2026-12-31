// Ver lmaddon_core.h.
#include "lmaddon_core.h"
#include "js.h"
#include "lmstudio_core.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int comeca(const char *s, const char *p) {
  for (; *p; s++, p++) if (tolower((unsigned char)*s) != (unsigned char)*p) return 0;
  return 1;
}
static int contem(const char *s, const char *p) {
  for (; *s; s++) if (comeca(s, p)) return 1;
  return 0;
}
static int igual(const char *a, const char *b) {
  for (; *a && *b; a++, b++) if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
  return *a == *b;
}

// --- o link ---------------------------------------------------------------------
void lma_host(const char *url, char *dst, size_t n) {
  const char *p, *f, *q, *arroba = NULL;
  size_t t;
  if (!dst || !n) return;
  dst[0] = 0;
  if (!url) return;
  p = strstr(url, "://"); p = p ? p + 3 : url;
  f = p + strcspn(p, "/?#");
  for (q = p; q < f; q++) if (*q == '@') arroba = q;
  if (arroba) p = arroba + 1;
  if (*p == '[') {
    // Depois do colchete so pode vir a porta: "[fd]a.example" nao e um endereco.
    q = memchr(p, ']', (size_t)(f - p));
    if (!q || (q + 1 < f && q[1] != ':')) return;
    f = q + 1;
  }
  else { q = memchr(p, ':', (size_t)(f - p)); if (q) f = q; }
  t = (size_t)(f - p);
  if (t >= n) t = n - 1;
  memcpy(dst, p, t); dst[t] = 0;
}
// "a.b.c.d" escrito do jeito comum. Um zero na frente ("010") e octal para uns
// programas e decimal para outros: nao vale como endereco de casa.
static int octetos(const char *h, int *o) {
  for (int i = 0; i < 4; i++) {
    int k = (int)strspn(h, "0123456789");
    if (k < 1 || k > 3 || (k > 1 && h[0] == '0') || h[k] != (i < 3 ? '.' : 0)) return 0;
    if ((o[i] = atoi(h)) > 255) return 0;
    if (i < 3) h += k + 1;
  }
  return 1;
}
int lma_url_de_casa(const char *url) {
  char h[256];
  int o[4];
  size_t t;
  lma_host(url, h, sizeof h);
  for (char *p = h; *p; p++) *p = (char)tolower((unsigned char)*p);
  t = strlen(h);
  if (!t) return 0;
  if (h[0] == '[') {
    size_t k = 1 + strspn(h + 1, "0123456789abcdef:.");
    if (h[k] != ']' && h[k] != '%') return 0;
    if (!strcmp(h, "[::1]")) return 1;
    // fe80::/10 e fc00::/7: so com o primeiro grupo inteiro ("fd::1" e 00fd::1).
    return strcspn(h + 1, ":]%") == 4 && h[5] == ':' &&
           (comeca(h, "[fe8") || comeca(h, "[fe9") || comeca(h, "[fea") || comeca(h, "[feb") ||
            comeca(h, "[fc") || comeca(h, "[fd"));
  }
  if (octetos(h, o))
    return o[0] == 10 || o[0] == 127 || (o[0] == 172 && o[1] >= 16 && o[1] <= 31) || (o[0] == 192 && o[1] == 168) ||
           (o[0] == 169 && o[1] == 254);
  if (!strcmp(h, "localhost")) return 1;
  if (!strchr(h, '.')) {
    // "nas" e um nome da casa; "134744072" e "0x8080808" sao IPs disfarcados.
    return isalpha((unsigned char)h[0]) != 0;
  }
  return (t > 6 && !strcmp(h + t - 6, ".local")) || (t > 4 && !strcmp(h + t - 4, ".lan")) ||
         (t > 10 && !strcmp(h + t - 10, ".home.arpa"));
}
int lma_url_segura(const char *url) {
  char h[256];
  if (!url) return 0;
  for (const char *p = url; *p; p++) if ((unsigned char)*p <= 32 || *p == 127) return 0;
  lma_host(url, h, sizeof h);
  if (!h[0]) return 0;
  if (comeca(url, "https://")) return 1;
  return comeca(url, "http://") && lma_url_de_casa(url);
}
int lma_link_base(const char *txt, char *dst, size_t n) {
  char b[LMA_BASE_MAX], query[LMA_BASE_MAX] = "", *p, *q;
  size_t t;
  int http = 0, solta;
  if (!dst || !n) return LMA_LINK_RUIM;
  dst[0] = 0;
  if (!txt) return LMA_LINK_VAZIO;
  while (*txt && (unsigned char)*txt <= 32) txt++;
  t = strlen(txt);
  while (t && (unsigned char)txt[t - 1] <= 32) t--;
  if (!t) return LMA_LINK_VAZIO;
  if (t + 9 >= sizeof b) return LMA_LINK_RUIM;
  solta = !memchr(txt, '/', t) && !memchr(txt, ':', t);
  // So o "://" do comeco e o do link ("a.example/cfg?u=https://b.example" nao tem esquema).
  p = (char *)txt + strspn(txt, "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+.-");
  if (p < txt + t && comeca(p, "://")) {
    // "stremio://" e so um https com outro nome.
    size_t e = (size_t)(p - txt);
    if (comeca(txt, "http://")) http = 1;
    else if (!comeca(txt, "https://") && !comeca(txt, "stremio://")) return LMA_LINK_RUIM;
    txt += e + 3; t -= e + 3;
  } else {
    char tmp[LMA_BASE_MAX];
    snprintf(tmp, sizeof tmp, "%.*s", (int)t, txt);
    http = strpbrk(tmp, ".:/") != NULL;
    tmp[strcspn(tmp, "/?#")] = 0;                       // o "://" de um link la dentro nao e o deste
    http = http && lma_url_de_casa(tmp);
  }
  snprintf(b, sizeof b, "%s%.*s", http ? "http://" : "https://", (int)t, txt);
  for (p = b; *p; p++) if ((unsigned char)*p <= 32 || *p == 127 || *p == '"' || *p == '<' || *p == '>') return LMA_LINK_RUIM;
  if ((p = strchr(b, '#'))) *p = 0;
  if ((p = strchr(b, '?'))) { snprintf(query, sizeof query, "%s", p); *p = 0; }
  p = strstr(b, "://") + 3;
  for (t = strlen(b); t && b[t - 1] == '/' && b + t > p; ) b[--t] = 0;
  if ((q = strrchr(p, '/')) && strlen(q) > 5 && igual(q + strlen(q) - 5, ".json")) *q = 0;
  for (t = strlen(b); t && b[t - 1] == '/' && b + t > p; ) b[--t] = 0;
  { char h[256];
    lma_host(b, h, sizeof h);
    if (!h[0] || (!strchr(h, '.') && h[0] != '[' && !lma_url_de_casa(b))) return LMA_LINK_RUIM;
    // Uma palavra solta ("musica") nao e um endereco.
    if (solta && !strchr(h, '.') && strcmp(h, "localhost")) return LMA_LINK_RUIM;
    if (h[0] == '.' || strstr(h, "..")) return LMA_LINK_RUIM;
    // A porta, quando vem, e so de numeros ("javascript:alert(1)" nao e host).
    // usuario:senha@ o pedido nao leva: melhor dizer aqui do que "sem resposta".
    { const char *f = p + strcspn(p, "/"), *a = p, *c;
      if (memchr(p, '@', (size_t)(f - p))) return LMA_LINK_RUIM;
      for (c = p; c < f; c++) if (*c == ']') a = c + 1;
      if ((c = memchr(a, ':', (size_t)(f - a))) && (c + 1 == f || c + 1 + strspn(c + 1, "0123456789") != f)) return LMA_LINK_RUIM; } }
  if (!lma_url_segura(b)) return LMA_LINK_INSEGURO;
  if (query[0] == '?' && !query[1]) query[0] = 0;
  if (strlen(b) + strlen(query) >= n) return LMA_LINK_RUIM;
  snprintf(dst, n, "%s%s", b, query);
  return LMA_LINK_OK;
}

// O que nunca faz parte de um link, em p: espaco (tambem o que nao se ve), aspas,
// a pontuacao de outras escritas, setas e emojis. Devolve o tamanho, ou 0.
static int separa(const char *p) {
  const unsigned char *u = (const unsigned char *)p;
  if (u[0] <= 32 || u[0] == 127 || u[0] == '"' || u[0] == '<' || u[0] == '>') return 1;
  if (u[0] == 0xC2 && (u[1] == 0xA0 || u[1] == 0xAB || u[1] == 0xBB)) return 2;
  if (u[0] == 0xD8 && (u[1] == 0x8C || u[1] == 0x9B || u[1] == 0x9F)) return 2;       // virgula, ponto e virgula e ? arabes
  if (u[0] == 0xE0 && u[1] == 0xA5 && (u[2] == 0xA4 || u[2] == 0xA5)) return 3;       // o ponto do hindi
  if (u[0] == 0xE2 && (u[1] == 0x80 || u[1] == 0x81) && u[2]) return 3;               // U+2000..207F
  if (u[0] == 0xE2 && u[1] >= 0x86 && u[1] <= 0xAF && u[2]) return 3;                 // U+2180..2BFF: setas e sinais
  if (u[0] == 0xEF && u[1] == 0xB8 && (u[2] == 0x8E || u[2] == 0x8F)) return 3;       // o que vem colado num emoji
  if (u[0] == 0xF0 && u[1] == 0x9F && u[2] && u[3]) return 4;                         // emojis
  if (u[0] == 0xE3 && u[1] == 0x80 && u[2]) return 3;                                 // U+3000..303F
  if (u[0] == 0xEF && (u[1] == 0xBC || u[1] == 0xBD) && u[2]) return 3;               // U+FF00..FF7F
  return u[0] == 0xEF && u[1] == 0xBB && u[2] == 0xBF ? 3 : 0;                        // BOM
}
// O link comeca aqui com "https://" (ou outro dos tres)? O tamanho, ou 0.
static size_t esquema(const char *s) { return comeca(s, "https://") ? 8 : comeca(s, "http://") ? 7 : comeca(s, "stremio://") ? 10 : 0; }
// Onde comeca o link da palavra [a, f): "veja:https://x" comeca no https, mas um
// "https://" dentro de outro link ("a.example/cfg?u=https://b.example") nao conta.
static const char *linkInicio(const char *a, const char *f) {
  const char *s, *r;
  size_t t;
  for (s = a; s < f && !esquema(s); ) s++;
  if (s < f && (s == a || !strchr("=/&?#%", s[-1]) || !(memchr(a, '.', (size_t)(s - a)) || memchr(a, ':', (size_t)(s - a))))) {
    while (s + (t = esquema(s)) < f && esquema(s + t)) s += t;                        // "https://https://x"
    return s;
  }
  while (a < f && strchr("({'`*_-:=,.|>", *a) && !comeca(a, "://")) a++;
  // "Link:a.example/x" e "IP=192.168.1.20:7000": sem o rotulo colado. "nas:7000" fica.
  for (r = a; r < f && (isalnum((unsigned char)*r) || *r == '_'); ) r++;
  if (r > a && r + 1 < f && (*r == ':' || *r == '=')) {
    const char *h = r + 1, *e = h;
    while (e < f && !strchr("/?#:", *e)) e++;
    if (!memchr(h, '@', (size_t)(e - h)) && (memchr(h, '.', (size_t)(e - h)) || (e < f && *e == ':' && isalpha((unsigned char)*h)))) return h;
  }
  return a;
}
// E onde termina: sem a pontuacao da frase, sem o que fecha um parentese de fora. `cela`:
// veio de "<https://x|nome>" ou de uma tabela, "|https://x|nome|" ou "nome|https://x|nota".
static const char *linkFim(const char *s, const char *f, int cela) {
  int man = 0;
  for (const char *m = s; m < f; m++) if (comeca(m, "/manifest.json")) {
    man = 1;
    if (m + 14 < f && !isalnum((unsigned char)m[14]) && !strchr("?#/&", m[14])) f = m + 14;
    break;
  }
  // Dois links colados: "[https://x](https://x)", "https://x,https://y", "192.168.1.2:80,192.168.1.3:80".
  { const char *h = s + esquema(s), *e = h;
    while (e < f && !strchr("/?#", *e)) e++;
    for (const char *m = h; m < f; m++)
      // "[url]https://x[/url]", "<https://x|nome>", "https://x&gt;", "https://x\\n" e
      // "https://x" com coreano colado. Fora de uma cela, e depois do nome do servidor, o
      // "|" e da configuracao ("sort=quality|limit=5/configure"): cortar ali perdia os
      // ajustes sem ninguem ver.
      if (*m == '\\' || (*m == ']' && !memchr(s, '[', (size_t)(m - s))) || (m[0] == '[' && m + 1 < f && m[1] == '/') ||
          (*m == '|' && ((cela && !man) || m < e || m + 1 == f || esquema(m + 1))) || (!man && m > e && (unsigned char)*m >= 0xE0) ||
          comeca(m, "&gt;") || comeca(m, "&lt;") || comeca(m, "&nbsp;") || comeca(m, "&quot;") || (m[0] == ']' && m + 1 < f && m[1] == '(') || ((*m == ',' || *m == ';') && (m < e || esquema(m + 1)))) { f = m; break; } }
  for (; f > s; f--) {
    char c = f[-1], abre = c == ')' ? '(' : c == ']' ? '[' : c == '}' ? '{' : 0;
    if (!strchr(".,;:!?'`*", c) && !(abre && !memchr(s, abre, (size_t)(f - s)))) break;
  }
  return f;
}
// "44.1/16" e "24.12.2026/14:05": o fim do nome so tem numeros, e nao e um IP.
static int soNumeros(const char *host) {
  const char *u = strrchr(host, '.');
  int pontos = 0;
  if (!u || !u[1] || strspn(u + 1, "0123456789") != strlen(u + 1)) return 0;
  for (const char *p = host; *p; p++) pontos += *p == '.';
  return pontos != 3 || strspn(host, "0123456789.") != strlen(host);
}
int lma_link_do_texto(const char *txt, char *dst, size_t n) {
  int melhor = -1;
  const char *fim = txt, *todo = txt;
  if (!dst || !n) return 0;
  dst[0] = 0;
  if (!txt) return 0;
  while (*fim && fim - txt < 65536) fim++;              // um texto maior do que isso nao e um link colado
  while (txt < fim) {
    char b[LMA_BASE_MAX], x[LMA_BASE_MAX];
    const char *s, *f = txt, *ini = txt;
    int k = separa(txt), r;
    if (k) { txt += k; continue; }
    while (*f && !separa(f)) f++;
    s = linkInicio(txt, f); txt = f;
    f = linkFim(s, f - s < LMA_BASE_MAX ? f : s + LMA_BASE_MAX, *ini == '|' || (s > ini && s[-1] == '|') || (ini > todo && ini[-1] == '<'));
    if (f > s + 1 && s > ini && (f[-1] == '_' || f[-1] == '~') && s[-1] == f[-1]) f--;      // _https://x_
    if (f <= s) continue;
    snprintf(b, sizeof b, "%.*s", (int)((size_t)(f - s) < sizeof b ? (size_t)(f - s) : sizeof b - 1), s);
    // O que termina em manifest.json vale mais do que o convite do grupo que vem
    // junto; com "https://", mais do que sem; com porta ou caminho, mais do que uma
    // palavra com ponto ("v1.2"); e o seguro, mais do que o igual sem o "s".
    k = lma_link_base(b, x, sizeof x);
    if (k != LMA_LINK_OK && k != LMA_LINK_INSEGURO) r = strstr(b, "://") ? 1 : 0;
    else {
      lma_host(b, x, sizeof x);
      r = contem(b, "/manifest.json") ? 6 : strpbrk(b, ":/") ? 4 : 2;
      if (r < 6 && !strpbrk(x, ".[") && !strchr(b, ':')) r = 0;
      else if (!esquema(b) && soNumeros(x)) r = 0;
      else r = 2 * (r + (esquema(b) != 0)) + (k == LMA_LINK_OK);
    }
    if (r > melhor) { melhor = r; snprintf(dst, n, "%s", b); }
  }
  return melhor >= 4;
}

// --- JSON: um escalar qualquer da raiz do objeto --------------------------------
// Fim do objeto; NULL quando a resposta veio cortada (js_fim devolve o fim do texto).
static const char *objeto(const char *p) {
  const char *f = js_fim(p);
  return f && f > p + 1 && f[-1] == (*p == '[' ? ']' : '}') ? f : NULL;
}
static int escalar(const char *ini, const char *fim, const char *chave, char *dst, size_t n) {
  const char *v = js_valor_raiz_em(ini, fim, chave);
  size_t t;
  if (!v || !n) return 0;
  if (*v == '"') return js_texto_raiz_em(ini, fim, chave, dst, n);
  if (*v == '{' || *v == '[') return 0;
  t = strcspn(v, ",}] \t\r\n");
  if (fim && v + t > fim) t = (size_t)(fim - v);
  if (!t || t >= n || (t == 4 && !memcmp(v, "null", 4))) return 0;
  memcpy(dst, v, t); dst[t] = 0;
  return 1;
}
static double numero(const char *ini, const char *fim, const char *chave) {
  char s[48];
  double v;
  if (!escalar(ini, fim, chave, s, sizeof s)) return 0;
  v = strtod(s, NULL);
  return isfinite(v) && v > 0 && v < 1e12 ? v : 0;
}
static int verdade(const char *ini, const char *fim, const char *chave) {
  char s[16];
  return escalar(ini, fim, chave, s, sizeof s) && (igual(s, "true") || !strcmp(s, "1"));
}
// "bitrate": 320 e tambem "320 kbps".
static double numeroDoTexto(const char *s, const char *unidade) {
  for (const char *p = s; *p; p++) {
    if (isdigit((unsigned char)*p) && (p == s || (!isdigit((unsigned char)p[-1]) && p[-1] != '.'))) {
      char *f;
      double v = strtod(p, &f);
      while (*f == ' ' || *f == '-') f++;
      if (comeca(f, unidade)) return v;
    }
  }
  return 0;
}

// --- manifest.json --------------------------------------------------------------
static int valorDesligado(const char *s) {
  return igual(s, "0") || igual(s, "false") || igual(s, "off") || igual(s, "none") || igual(s, "never") || igual(s, "stereo");
}
static int lerOpcoes(const char *p, const char *f, LmaOpcao *o, int max) {
  int n = 0;
  for (const char *e = js_array(p, f, "options"); e && n < max; ) {
    LmaOpcao x = {{0}, {0}};
    const char *fe;
    int i;
    if (*e == '{') {
      fe = js_fim(e);
      if (!fe || fe > f) break;
      escalar(e, fe, "value", x.valor, sizeof x.valor);
      js_texto_raiz_em(e, fe, "label", x.rotulo, sizeof x.rotulo);
    } else if (*e == '"') {
      js_cadeia(e, x.valor, sizeof x.valor);
      for (fe = e + 1; fe < f && *fe != '"'; fe++) if (*fe == '\\') fe++;
      fe++;
    } else break;
    if (x.valor[0]) {
      if (!x.rotulo[0]) snprintf(x.rotulo, sizeof x.rotulo, "%s", x.valor);
      for (i = 0; i < n && strcmp(o[i].valor, x.valor); i++) {}
      if (i == n) o[n++] = x;
    }
    e = js_prox(fe);
  }
  return n;
}
int lma_manifesto_ler(const char *json, LmaManifesto *m) {
  const char *p, *f, *a;
  memset(m, 0, sizeof *m);
  if (!json) return 0;
  while (*json && (unsigned char)*json <= 32) json++;
  if (!strncmp(json, "\xef\xbb\xbf", 3)) json += 3;
  if (*json != '{' || !(f = objeto(json))) return 0;
  p = json;
  if (!escalar(p, f, "id", m->id, sizeof m->id) || !m->id[0]) return 0;
  if (!js_texto_raiz_em(p, f, "name", m->nome, sizeof m->nome) || !m->nome[0]) snprintf(m->nome, sizeof m->nome, "%s", m->id);
  escalar(p, f, "version", m->versao, sizeof m->versao);
  // `resources` em texto: vazio ou com "search" = musica. Addon de filme traz
  // "stream"/"meta"/"catalog", muitas vezes como objetos {"name":"stream"}.
  a = js_valor_raiz_em(p, f, "resources");
  if (!a || *a != '[') m->toca = 1;
  else {
    const char *fa = js_fim(a), *q = a + 1;
    while (q < f && (unsigned char)*q <= 32) q++;
    if (!fa || *q == ']') m->toca = 1;
    else for (; q < fa; q++) if (*q == '"' && comeca(q, "\"search\"")) m->toca = 1;
  }
  a = js_valor_raiz_em(p, f, "bitchordAuth");
  m->preso = a && !comeca(a, "false") && !comeca(a, "null") && *a != '0' && !comeca(a, "\"\"");
  m->metadados = verdade(p, f, "searchMetadata");
  a = js_valor_raiz_em(p, f, "settings");
  if (a && *a == '[') {
    const char *e = a + 1;
    while (e < f && (unsigned char)*e <= 32) e++;
    while (e && *e == '{') {
      const char *fe = js_fim(e);
      LmaOpcao o[LMA_OPC_MAX];
      LmaPar par = {{0}, {0}};
      int n;
      if (!fe || fe > f) break;
      n = lerOpcoes(e, fe, o, LMA_OPC_MAX);
      js_texto_raiz_em(e, fe, "key", par.chave, sizeof par.chave);
      escalar(e, fe, "default", par.valor, sizeof par.valor);
      if (igual(par.chave, "quality")) {
        m->nQual = n; memcpy(m->qual, o, sizeof *o * (size_t)n);
        for (int i = 0; i < n; i++) if (!strcmp(o[i].valor, par.valor)) m->qualPadrao = i;
        if (n < 1 && par.valor[0]) {
          snprintf(m->qual[0].valor, sizeof m->qual[0].valor, "%.47s", par.valor);
          snprintf(m->qual[0].rotulo, sizeof m->qual[0].rotulo, "%.63s", par.valor);
          m->nQual = 1;
        }
      } else if (par.chave[0] && m->nPar < LMA_PAR_MAX) {
        int guarda = par.valor[0] != 0;
        // Som espacial: o app toca estereo; pede o "desligado" que o addon oferece.
        if (igual(par.chave, "atmos")) {
          guarda = 0;
          for (int i = 0; i < n && !guarda; i++)
            if (valorDesligado(o[i].valor)) { snprintf(par.valor, sizeof par.valor, "%s", o[i].valor); guarda = 1; }
          if (!guarda && !n) { snprintf(par.valor, sizeof par.valor, "false"); guarda = 1; }
        }
        if (guarda) m->par[m->nPar++] = par;
      }
      e = js_prox(fe);
    }
  }
  return 1;
}
static int qualIdx(const LmaManifesto *m, const char *esc) {
  if (!m || m->nQual < 1) return -1;
  for (int i = 0; esc && esc[0] && i < m->nQual; i++) if (!strcmp(m->qual[i].valor, esc)) return i;
  return m->qualPadrao;
}
const char *lma_qualidade(const LmaManifesto *m, const char *esc) {
  int i = qualIdx(m, esc);
  return i < 0 ? "" : m->qual[i].valor;
}
const char *lma_qualidade_rotulo(const LmaManifesto *m, const char *esc) {
  int i = qualIdx(m, esc);
  return i < 0 ? "" : m->qual[i].rotulo;
}

// --- enderecos ------------------------------------------------------------------
typedef struct { char *d; size_t n, j; int cheio, tem; } Mont;
static void poe(Mont *m, const char *s) {
  size_t t = strlen(s);
  if (m->cheio || m->j + t >= m->n) { m->cheio = 1; return; }
  memcpy(m->d + m->j, s, t + 1); m->j += t;
}
static void poeEnc(Mont *m, const char *s) {
  size_t t = strlen(s) * 3 + 8;
  char *b = malloc(t);
  if (!b) { m->cheio = 1; return; }
  lms_url_enc(s, b, t); poe(m, b); free(b);
}
static void param(Mont *m, const char *k, const char *v) {
  poe(m, m->tem ? "&" : "?"); m->tem = 1;
  poeEnc(m, k); poe(m, "="); poeEnc(m, v);
}
// base[?query] -> base + caminho; a query volta antes dos outros parametros.
static void monta(Mont *m, const char *base, const char *cam, const char *seg) {
  const char *q = strchr(base, '?');
  char b[LMA_BASE_MAX];
  snprintf(b, sizeof b, "%.*s", (int)(q ? (size_t)(q - base) : strlen(base)), base);
  m->d[0] = 0;
  poe(m, b); poe(m, cam);
  if (seg) poeEnc(m, seg);
  if (q && q[1]) { poe(m, q); m->tem = 1; }
}
static int fecha(Mont *m) { if (m->cheio && m->n) m->d[0] = 0; return !m->cheio; }
static void ajustesNaUrl(Mont *m, const LmaManifesto *mf, const char *esc) {
  const char *q;
  if (!mf) return;
  for (int i = 0; i < mf->nPar; i++) param(m, mf->par[i].chave, mf->par[i].valor);
  q = lma_qualidade(mf, esc);
  if (q[0]) param(m, "quality", q);
}
int lma_url_manifesto(const char *base, char *dst, size_t n) {
  Mont m = { dst, n, 0, 0, 0 };
  monta(&m, base, "/manifest.json", NULL);
  return fecha(&m);
}
static void corta(const char *s, char *dst, size_t n) {   // corta em fronteira UTF-8
  size_t t = strlen(s);
  if (t >= n) { t = n - 1; while (t && ((unsigned char)s[t] & 0xC0) == 0x80) t--; }
  memcpy(dst, s, t); dst[t] = 0;
}
int lma_url_busca(const char *base, const LmaManifesto *mf, const char *q, const char *titulo,
                  const char *artista, const char *esc, char *dst, size_t n) {
  Mont m = { dst, n, 0, 0, 0 };
  char s[201];
  monta(&m, base, "/search", NULL);
  param(&m, "q", q);
  if (mf && mf->metadados) {
    if (titulo && titulo[0]) { corta(titulo, s, sizeof s); param(&m, "title", s); }
    if (artista && artista[0]) { corta(artista, s, sizeof s); param(&m, "artist", s); }
  }
  ajustesNaUrl(&m, mf, esc);
  return fecha(&m);
}
int lma_url_stream(const char *base, const LmaManifesto *mf, const char *faixa, const char *esc, char *dst, size_t n) {
  Mont m = { dst, n, 0, 0, 0 };
  if (!faixa || !faixa[0] || !strcmp(faixa, ".") || !strcmp(faixa, "..")) { if (n) dst[0] = 0; return 0; }
  monta(&m, base, "/stream/", faixa);
  ajustesNaUrl(&m, mf, esc);
  return fecha(&m);
}

// --- qualidade anunciada --------------------------------------------------------
static const char *CODECS[] = { "flac", "alac", "wav", "aiff", "opus", "vorbis", "aac", "mp3", "ogg", "m4a", NULL };
static void acharCodec(const char *s, char *dst, size_t n) {
  if (dst[0]) return;
  for (int i = 0; CODECS[i]; i++) if (contem(s, CODECS[i])) { snprintf(dst, n, "%s", CODECS[i]); return; }
}
static int ehHiRes(const char *s) {
  return contem(s, "hi-res") || contem(s, "hires") || contem(s, "hi_res") || numeroDoTexto(s, "bit") >= 24;
}
int lma_pede_token(const char *c) { return c && contem(c, "token") && !contem(c, "bitchord_auth"); }
int lma_busca_ler(const char *json, LmaFaixa *out, int max) {
  const char *f, *a, *e;
  int n = 0;
  if (!json) return -1;
  while (*json && *json != '{') json++;
  if (!*json || !(f = objeto(json))) return -1;
  a = js_valor_raiz_em(json, f, "tracks");
  if (!a || *a != '[') return -1;
  for (e = a + 1; e < f && (unsigned char)*e <= 32; e++) {}
  while (e && *e == '{' && n < max) {
    const char *fe = js_fim(e);
    LmaFaixa *x = &out[n];
    char q[96] = "", fm[96] = "";
    double d;
    if (!fe || fe > f) break;
    memset(x, 0, sizeof *x);
    escalar(e, fe, "id", x->id, sizeof x->id);
    js_texto_raiz_em(e, fe, "title", x->titulo, sizeof x->titulo);
    if (!js_texto_raiz_em(e, fe, "artist", x->artista, sizeof x->artista)) {
      const char *ar = js_valor_raiz_em(e, fe, "artists");
      if (ar && *ar == '[') {
        for (ar++; ar < fe && (unsigned char)*ar <= 32; ar++) {}
        if (*ar == '"') js_cadeia(ar, x->artista, sizeof x->artista);
        else if (*ar == '{') js_texto_raiz_em(ar, js_fim(ar), "name", x->artista, sizeof x->artista);
      }
    }
    js_texto_raiz_em(e, fe, "album", x->album, sizeof x->album);
    if (!js_texto_raiz_em(e, fe, "artworkURL", x->capa, sizeof x->capa) || !x->capa[0])
      js_texto_raiz_em(e, fe, "albumArtworkURL", x->capa, sizeof x->capa);
    if (!lma_url_segura(x->capa)) x->capa[0] = 0;
    d = numero(e, fe, "duration");
    if (d > 36000) d /= 1000;             // veio em milissegundos
    x->duracao = d <= 36000 ? (long)(d + 0.5) : 0;
    escalar(e, fe, "audioQuality", q, sizeof q);
    escalar(e, fe, "format", fm, sizeof fm);
    acharCodec(fm, x->codec, sizeof x->codec);
    acharCodec(q, x->codec, sizeof x->codec);
    x->hires = ehHiRes(q) || ehHiRes(fm);
    x->semPerdas = x->hires || contem(q, "lossless") || contem(fm, "lossless") || lms_codec_sem_perdas(x->codec);
    if (x->id[0] && x->titulo[0]) n++;
    e = js_prox(fe);
  }
  return n;
}
const char *lma_faixa_selo(const LmaFaixa *f, char *dst, size_t n) {
  dst[0] = 0;
  if (f->hires) snprintf(dst, n, "Hi-Res");
  else if (f->codec[0]) lms_badge_qualidade(f->codec, 0, 0, 0, 0, 0, dst, n);
  else if (f->semPerdas) snprintf(dst, n, "FLAC");
  return dst;
}

// --- stream ---------------------------------------------------------------------
int lma_stream_ler(const char *json, LmaStream *s) {
  static const char *const TXT[] = { "codec", "fileCodec", "format", "streamQuality", "quality", "audioQuality",
                                     "container", "containerFormat", NULL };
  static const char *const TIPO[] = { "manifest", "mediaType", "mimeType", "format", "container", "containerFormat", NULL };
  const char *f, *v;
  char t[128];
  double d;
  memset(s, 0, sizeof *s);
  if (!json) return LMA_ST_SEM;
  while (*json && *json != '{') json++;
  if (!*json || !(f = objeto(json))) return LMA_ST_SEM;
  v = js_valor_raiz_em(json, f, "encrypted");
  if (v && !comeca(v, "null")) {
    if (*v == '{' || *v == '[') return LMA_ST_CIFRADO;
    if (escalar(json, f, "encrypted", t, sizeof t) && t[0] && !igual(t, "false") && !igual(t, "none") && strcmp(t, "0")) return LMA_ST_CIFRADO;
  }
  js_texto_raiz_em(json, f, "url", s->url, sizeof s->url);
  if (!s->url[0]) return LMA_ST_SEM;
  if (!lma_url_segura(s->url)) { s->url[0] = 0; return LMA_ST_INSEGURO; }
  for (int i = 0; TXT[i]; i++) {
    t[0] = 0;
    if (!escalar(json, f, TXT[i], t, sizeof t)) continue;
    acharCodec(t, s->codec, sizeof s->codec);
    if (!s->bits) s->bits = (int)numeroDoTexto(t, "bit");
    if (!s->hz) s->hz = (int)(numeroDoTexto(t, "khz") * 1000 + 0.5);
    if (!s->kbps) s->kbps = (int)numeroDoTexto(t, "kbps");
  }
  if ((d = numero(json, f, "sampleRate")) > 0) s->hz = (int)(d < 1000 ? d * 1000 + 0.5 : d);
  if ((d = numero(json, f, "bitDepth")) > 0) s->bits = (int)d;
  if ((d = numero(json, f, "bitrate")) > 0) s->kbps = (int)(d > 3000 && !lms_codec_sem_perdas(s->codec) ? d / 1000 : d > 20000 ? d / 1000 : d);
  if (s->bits < 8 || s->bits > 64) s->bits = 0;
  if (s->hz < 8000 || s->hz > 800000) s->hz = 0;
  if (s->kbps < 8 || s->kbps > 30000) s->kbps = 0;
  for (int i = 0; TIPO[i]; i++) {
    t[0] = 0;
    if (!escalar(json, f, TIPO[i], t, sizeof t)) continue;
    if (contem(t, "hls") || contem(t, "mpegurl") || contem(t, "m3u8")) s->hls = 1;
    if (contem(t, "dash") || igual(t, "mpd")) s->dash = 1;
  }
  { char semQ[LMA_URL_MAX];
    snprintf(semQ, sizeof semQ, "%.*s", (int)strcspn(s->url, "?#"), s->url);
    if (contem(semQ, ".m3u8")) s->hls = 1;
    else if (contem(semQ, ".mpd")) s->dash = 1;
    if (!s->codec[0] && !s->hls && !s->dash) {
      const char *e = strrchr(semQ, '.');
      if (e && strlen(e) <= 6) acharCodec(e, s->codec, sizeof s->codec);
    } }
  if (s->hls) s->dash = 0;
  return LMA_ST_OK;
}

// --- a mesma musica -------------------------------------------------------------
// Uma letra de fora do ASCII: minuscula e sem acento (0 = nao e letra, some). Em
// grego tudo em maiusculas se escreve sem acento; em russo, U+0451 quase sempre
// e escrita como U+0435.
static unsigned letra(unsigned u) {
  static const unsigned short T[][2] = { { 0x386, 0x3B1 }, { 0x388, 0x3B5 }, { 0x389, 0x3B7 }, { 0x38A, 0x3B9 },
    { 0x38C, 0x3BF }, { 0x38E, 0x3C5 }, { 0x38F, 0x3C9 }, { 0x390, 0x3B9 }, { 0x3AA, 0x3B9 }, { 0x3AB, 0x3C5 },
    { 0x3AC, 0x3B1 }, { 0x3AD, 0x3B5 }, { 0x3AE, 0x3B7 }, { 0x3AF, 0x3B9 }, { 0x3B0, 0x3C5 }, { 0x3C2, 0x3C3 },
    { 0x3CA, 0x3B9 }, { 0x3CB, 0x3C5 }, { 0x3CC, 0x3BF }, { 0x3CD, 0x3C5 }, { 0x3CE, 0x3C9 }, { 0x401, 0x435 },
    { 0x451, 0x435 }, { 0x1A0, 'o' }, { 0x1A1, 'o' }, { 0x1AF, 'u' }, { 0x1B0, 'u' }, { 0x218, 's' },
    { 0x219, 's' }, { 0x21A, 't' }, { 0x21B, 't' } };
  for (size_t i = 0; i < sizeof T / sizeof *T; i++) if (T[i][0] == u) return T[i][1];
  if (u >= 0x300 && u <= 0x36F) return 0;                                   // acento solto (letra + acento)
  if ((u >= 0x391 && u <= 0x3A9) || (u >= 0x410 && u <= 0x42F)) return u + 0x20;
  if (u >= 0x400 && u <= 0x40F) return u + 0x50;
  if ((u >= 0x460 && u <= 0x481) || (u >= 0x48A && u <= 0x4BF) || (u >= 0x4D0 && u <= 0x52F)) return u | 1u;
  if (u >= 0x1EA0 && u <= 0x1EF9) return u < 0x1EB8 ? 'a' : u < 0x1EC8 ? 'e' : u < 0x1ECC ? 'i' : u < 0x1EE4 ? 'o' : u < 0x1EF2 ? 'u' : 'y';
  return u;
}
// Um sinal no lugar de uma letra: "Ke$ha", "$uicideboy$", "P!nk", "FE!N". "Hey!Say"
// sao duas palavras, e um "$$$" sozinho nao e nada.
static char sinalLetra(const char *ini, const char *s) {
  const char *a = s, *b = s;
  if (*s == '!') return s > ini && isalpha((unsigned char)s[-1]) && isalpha((unsigned char)s[1]) &&
                        (islower((unsigned char)s[1]) || isupper((unsigned char)s[-1])) ? 'i' : 0;
  while (a > ini && *a == '$') a--;
  while (*b == '$') b++;
  return isalpha((unsigned char)*a) || isalpha((unsigned char)*b) ? 's' : 0;
}
// Minusculas, sem acento, e tudo que nao e letra vira um espaco. As escritas sem
// maiusculas ficam como estao.
static void normal(const char *s, char *dst, size_t n) {
  const char *ini = s;
  static const char L1[] = "aaaaaaaceeeeiiiidnooooo ouuuuypsaaaaaaaceeeeiiiidnooooo ouuuuypy";
  static const char LA[] = "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiiijjkkkllllllllllnnnnnnnnnoooooooorrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";
  size_t j = 0;
  int esp = 1;
  while (*s && j + 5 < n) {
    unsigned char c = (unsigned char)*s;
    char k = 0;
    if (c < 0x80) {
      s++;
      if (isalnum(c)) k = (char)tolower(c);
      else if (c == '\'') continue;
      else if (c == ',' && s - ini > 1 && isdigit((unsigned char)s[-2]) && strspn(s, "0123456789") == 3) continue;      // "10,000 Nights"
      else if (c == '$' || c == '!') k = sinalLetra(ini, s - 1);
      else if (c == '#' && j && dst[j - 1] >= 'a' && dst[j - 1] <= 'g' && (j == 1 || dst[j - 2] == ' ') && j + 12 < n) {
        memcpy(dst + j, " sharp ", 7); j += 7; esp = 1; continue;       // "C# Minor" e "C-Sharp Minor"
      }
    }
    else if (c == 0xC3 && s[1]) { k = L1[((unsigned char)s[1] - 0x80) & 63]; s += 2; }
    else if ((c == 0xC4 || c == 0xC5) && s[1]) { k = LA[((c - 0xC4) << 6) | (((unsigned char)s[1] - 0x80) & 63)]; s += 2; }
    else if (c == 0xE2 && (unsigned char)s[1] == 0x80 && s[2]) {     // aspas e tracos tipograficos
      int apos = (unsigned char)s[2] == 0x99 || (unsigned char)s[2] == 0x98;
      s += 3; if (apos) continue;
    } else if (c == 0xC2 && s[1]) s += 2;                               // sinais e o espaco que nao quebra
    else if ((c > 0xC2 && c < 0xE0 && s[1]) || (c == 0xE1 && s[1] && s[2])) {
      int tam = c == 0xE1 ? 3 : 2;
      unsigned u = c == 0xE1 ? 0x1000u | ((unsigned)((unsigned char)s[1] & 63) << 6) | ((unsigned char)s[2] & 63)
                             : ((unsigned)(c & 31) << 6) | ((unsigned char)s[1] & 63);
      unsigned m = letra(u);
      if (m == u) for (int i = 0; i < tam; i++) dst[j++] = s[i];
      else if (m >= 0x80) { dst[j++] = (char)(0xC0 | (m >> 6)); dst[j++] = (char)(0x80 | (m & 63)); }
      else if (m) dst[j++] = (char)m;
      s += tam;
      if (m) esp = 0;
      continue;
    } else {
      dst[j++] = *s++;
      while (((unsigned char)*s & 0xC0) == 0x80 && j + 5 < n) dst[j++] = *s++;
      esp = 0; continue;
    }
    if (k == ' ') k = 0;
    if (k) { dst[j++] = k; esp = 0; }
    else if (!esp) { dst[j++] = ' '; esp = 1; }
  }
  while (j && dst[j - 1] == ' ') j--;
  dst[j] = 0;
}
static int palavra(const char *s, const char *p) {      // palavra (ou expressao) inteira
  size_t t = strlen(p);
  for (const char *q = s; (q = strstr(q, p)); q++)
    if ((q == s || q[-1] == ' ') && (q[t] == 0 || q[t] == ' ')) return 1;
  return 0;
}
// Versoes diferentes da mesma musica: tocar uma no lugar da outra e um erro. Os
// nomes com o mesmo numero sao a mesma versao.
#define ORQ (1u << 13)      // com orquestra: pode estar dito so no artista (comparar)
static const struct { const char *nome; int v; } VERSOES[] = {
  { "live", 0 }, { "ao vivo", 0 }, { "dal vivo", 0 }, { "en vivo", 0 }, { "en directo", 0 }, { "remix", 1 }, { "rmx", 1 }, { "instrumental", 2 },
  { "karaoke", 3 }, { "acoustic", 4 }, { "acustico", 4 }, { "acustica", 4 }, { "sped up", 5 }, { "slowed", 6 }, { "nightcore", 7 },
  { "cover", 8 }, { "demo", 9 }, { "reverb", 10 }, { "8d", 11 }, { "a cappella", 12 }, { "acapella", 12 }, { "vocals only", 12 }, { "orchestral", 13 },
  { "orchestra", 13 }, { "orquestra", 13 }, { "orquesta", 13 }, { "philharmonic", 13 }, { "symphonic", 13 },
  { "unplugged", 14 }, { "extended", 15 }, { "piano version", 16 }, { "re recorded", 17 }, { "rerecorded", 17 }, { "concert", 0 },
  { "concierto", 0 }, { "session", 18 }, { "sessions", 18 }, { "stripped", 19 }, { "rehearsal", 20 }, { "reprise", 21 }, { "outtake", 22 },
  { "alternate", 23 }, { "club mix", 24 }, { "dub mix", 25 }, { "vip mix", 26 }, { "vip", 26 }, { "rough mix", 27 },
  { "speed up", 5 }, { "inst", 2 }, { "backing track", 2 }, { "re recording", 17 }, { "rerecording", 17 }, { "re record", 17 },
  { "new recording", 17 }, { "newly recorded", 17 } };
static unsigned versao(const char *norm) {
  unsigned v = 0;
  for (size_t i = 0; i < sizeof VERSOES / sizeof *VERSOES; i++) if (palavra(norm, VERSOES[i].nome)) v |= 1u << VERSOES[i].v;
  return v;
}
// A proxima palavra de um texto normalizado; 0 = acabou.
static int proxima(const char **p, char *w, size_t n) {
  size_t k = strcspn(*p, " ");
  if (!**p) return 0;
  snprintf(w, n, "%.*s", (int)k, *p);
  *p += k + ((*p)[k] == ' ');
  return 1;
}
static int naLista(const char *w, const char *const *l) { for (; *l; l++) if (!strcmp(w, *l)) return 1; return 0; }
static int ano(const char *w) { return strlen(w) == 4 && strspn(w, "0123456789") == 4 && (!strncmp(w, "19", 2) || !strncmp(w, "20", 2)); }
// Palavras que so enfeitam o titulo, nas linguas em que as gravadoras as escrevem; as que
// so enfeitam junto de outra ("Music Video", "Radio Edit"); e as que abrem os nomes: dali em
// diante sao so nomes. Uma palavra que tambem pode dizer que a gravacao e outra ("vevo", "tv",
// "dance", "home", "fan", "new", "recording") nao entra: so numa frase inteira (FRASES).
static const char *const DECO[] = { "official", "offical", "unofficial", "lyric", "lyrics", "lyrical", "video", "videoclip", "musicvideo", "lyricvideo",
  "visualizer", "visualiser", "audio", "remaster", "remastered", "remastering", "hd", "hq", "uhd", "4k", "8k", "1080p", "cdq", "flac", "lossless", "mv", "pv", "webclipe",
  "explicit", "subtitled", "subtitles", "premiere",
  "oficial", "letra", "letras", "videoclipe", "clipe", "visualizador", "remasterizado", "remasterizada", "legendado", "legendada", "subtitulado",
  "subtitulada", "traducao", "traduccion", "estreno", "estreia", "lancamento",
  "officiel", "officielle", "officielles", "paroles", "remasterise", "remasterisee", "ufficiale", "testo", "remasterizzato", "rimasterizzato",
  "offizielles", "offizielle", "offizieller", "musikvideo", "songtext", "officiele", "officieel", "muziekvideo", "songtekst",
  "officiell", "officiella", "offisiell", "musikkvideo", "virallinen", "musiikkivideo",
  "oficjalny", "oficjalne", "oficjalna", "teledysk", "wideo", "wideoklip", "tekst", "premiera", "oficialni", "oficialny", "oficialne", "videoklip", "klip",
  "hivatalos", "dalszoveg", "dalszoveggel", "versuri", "sluzbeni", "zvanicni", "uradni", "videospot", "resmi", "sozleri", "lirik",
  "официальный", "официальное", "официальная", "клип", "видео", "видеоклип", "аудио", "текст", "премьера", "ремастер", "офіційне", "офіційний", "кліп",
  "відео", "премєра", "официално", "επισημο", "στιχοι",
  "公式", "公式mv", "公式ミュージックビデオ", "ミュージックビデオ", "リリックビデオ", "歌詞", "歌詞付き", "공식", "뮤직비디오", "가사",
  "官方", "官方mv", "官方版mv", "官方完整版mv", "官方歌詞版mv", NULL };
static const char *const JUNTO[] = { "music", "clip", "clean", "dirty", "uncensored", "amended", "deluxe", "digital", "digitally", "newly", "bonus", "track", "album",
  "single", "radio", "original", "mono", "stereo", "edit", "edited", "mix", "version", "performance", "anniversary", "edition", "studio", "full",
  "length", "lp", "main", "7", "inch", "the", "us", "uk", "m", "v", NULL };
static const char *const NOMES[] = { "feat", "ft", "featuring", "prod", "from", "with", NULL };
// O que mais aparece junto dos enfeites sem dizer que a gravacao e outra (conhecido).
static const char *const MAIS[] = { "in", "en", "em", "com", "con", "and", "e", "y", "of", "on", "for", "by", "to", "bit", "khz", "kbps", "hi", "res", "high",
  "definition", "quality", "resolution", "sound", "hdr", "dolby", "atmos", "vision", "upgrade", "upgraded", "upscale", "upscaled", "restored",
  "restoration", "song", "super", "expanded", "special", "limited", "collectors", "legacy", "exclusive", "theme", "love", "title", "soundtrack",
  "motion", "picture", "opening", "ending", "end", "credits", "taken", "heard", "as", "featured", "best", "complete", "cd", "sacd", "itunes", "reissue",
  "dsd", "spatial", "platinum", "gold", "release", "screen", "artwork", "spot", "avec", "mit", "met", "cu", "musical", "musicale", "musica", "musique", "musik", "muzik", "cancion", "tema",
  "sencillo", "son", "ses", "sarki", "videon", "videosu", "lyrikvideo", "lyriikkavideo", "szoveges", "клипа", "песни", "трека", "сингла", "кліпу",
  "пісні", "βιντεο", "κλιπ", "βιντεοκλιπ", "完整版", NULL };
// Como a imagem e, e nao como a musica foi gravada.
static const char *const FORMA[] = { "animated", "vertical", "static", "pseudo", "mood", "visual", "visuals", "promo", "stream", "ultra", NULL };
// "(with Ray)" e um convidado; "(With You)" e do titulo; "(with strings)" e outra gravacao.
static const char *const TIT[] = { "me", "you", "u", "us", "him", "her", "them", "it", "my", "your", "our", "a", "an", "or", "out", "no", "all", "love",
  "backing", "strings", "piano", "guitar", "choir", NULL };
// Frases que so enfeitam, feitas de palavras que sozinhas nao dizem isso. Valem por uma
// palavra: "video", ou "prod" quando o que vem depois sao nomes.
static const struct { const char *f, *vale; } FRASES[] = {
  { "with lyrics", "video" }, { "w lyrics", "video" }, { "audio only", "video" }, { "only audio", "video" }, { "lyrics only", "video" },
  { "with subtitles", "video" }, { "with english subtitles", "video" }, { "english subtitles", "video" }, { "english subs", "video" },
  { "eng sub", "video" }, { "eng subs", "video" }, { "sub espanol", "video" }, { "subtitulado espanol", "video" }, { "subtitulado en espanol", "video" },
  { "subtitulado al espanol", "video" }, { "subtitulada al espanol", "video" }, { "legendado em portugues", "video" }, { "legendado pt br", "video" },
  { "letra e traducao", "video" }, { "color coded", "video" }, { "colour coded", "video" }, { "fan made", "video" }, { "fanmade", "video" },
  { "high quality", "video" }, { "best quality", "video" }, { "cd quality", "video" }, { "hi res", "video" }, { "dolby atmos", "video" }, { "320kbps", "video" },
  { "320 kbps", "video" }, { "out now", "video" }, { "world premiere", "video" }, { "full song", "video" },
  { "mit text", "video" }, { "met tekst", "video" }, { "z tekstem", "video" }, { "s textem", "video" },
  { "title track", "video" }, { "album track", "video" }, { "hidden track", "video" }, { "japan bonus track", "video" }, { "japanese bonus track", "video" },
  { "non album track", "video" }, { "non album single", "video" }, { "b side", "video" },
  { "international bonus track", "video" }, { "european bonus track", "video" }, { "ncs release", "video" }, { "monstercat release", "video" },
  { "dance video", "video" }, { "dance practice", "video" }, { "choreography video", "video" }, { "vevo video", "video" }, { "360 video", "video" }, { "short film", "video" },
  { "web clipe", "video" }, { "ai remastered", "remaster" }, { "ai upscaled", "video" }, { "ai upscale", "video" },
  { "original recording", "video" }, { "original master recording", "remaster" }, { "24 bit mastering", "remaster" }, { "20 bit mastering", "remaster" },
  { "rudy van gelder", "remaster" }, { "rvg", "remaster" }, { "duet with", "feat" }, { "a duet with", "feat" },
  { "directed by", "prod" }, { "dir by", "prod" }, { "shot by", "prod" }, { "filmed by", "prod" }, { "produced by", "prod" } };
static void frases(const char *s, char *d, size_t n) {
  size_t j = 0;
  while (*s && j + 10 < n) {
    size_t k = 0;
    const char *v = NULL;
    for (size_t i = 0; i < sizeof FRASES / sizeof *FRASES; i++) {
      size_t t;
      if (FRASES[i].f[0] != *s || (t = strlen(FRASES[i].f)) <= k || strncmp(s, FRASES[i].f, t) || (s[t] && s[t] != ' ')) continue;
      k = t; v = FRASES[i].vale;
    }
    if (v) { memcpy(d + j, v, strlen(v)); j += strlen(v); s += k; }
    else while (*s && *s != ' ' && j + 2 < n) d[j++] = *s++;
    if (*s == ' ') { d[j++] = ' '; s++; }
  }
  d[j] = 0;
}
// So palavras conhecidas, ate onde comecam os nomes: "(Club Mix feat. Ana)", "(Official
// Piano Video)" e "(New Recording / Remastered)" dizem que a gravacao e outra. `norm` ja
// passou por frases().
static int conhecido(const char *norm) {
  static const char *const ONDE[] = { "basement", "desk", "studio", "studios", "session", "sessions", "take", NULL };
  static const char *const LINGUA[] = { "eng", "rom", "han", "kan", "kor", "jpn", NULL };
  static const char *const MEDIDA[] = { "p", "k", "fps", "bit", "khz", "kbps", NULL };
  int bit = palavra(norm, "bit") || palavra(norm, "khz"), comLetra = palavra(norm, "lyrics") || palavra(norm, "lyric"), prim = 1, orig = 0;
  size_t t = strlen(norm);
  char w[40], antes[40] = "";
  // "(The Official 2010 FIFA World Cup Song)": o nome do evento nao esta na lista.
  if ((!strncmp(norm, "official ", 9) || !strncmp(norm, "the official ", 13)) &&
      ((t > 5 && !strcmp(norm + t - 5, " song")) || (t > 7 && !strcmp(norm + t - 7, " anthem")) || !strncmp(norm, "official song ", 14))) return 1;
  // Tocada num estudio diante das cameras; e a musica de videogame.
  if (palavra(norm, "in the studio") || palavra(norm, "in studio") || palavra(norm, "studio performance") || palavra(norm, "8 bit")) return 0;
  for (; proxima(&norm, w, sizeof w); prim = 0, snprintf(antes, sizeof antes, "%s", w)) {
    size_t k = strlen(w), dig = strspn(w, "0123456789");
    if (!strcmp(w, "from")) {                            // de um filme ("Studio 54"), sim; "From the Basement", nao
      int onde = 0;
      while (proxima(&norm, w, sizeof w)) onde = naLista(w, ONDE) || (onde && (naLista(w, DECO) || naLista(w, JUNTO)));
      return !onde;
    }
    if (!strcmp(w, "with")) return prim;
    if (naLista(w, NOMES) || (!strcmp(w, "by") && naLista(antes, DECO))) return 1;        // "Remastered by Ana"
    // "Soundtrack Mix" e "Promo Edit" sao outra mistura; "Radio Edit" e "Original Mix" quem diz e a duracao.
    if ((!strcmp(w, "mix") || !strcmp(w, "edit")) && (naLista(antes, MAIS) || naLista(antes, FORMA))) return 0;
    if (!strcmp(w, "original")) orig = 1;
    if (!strcmp(w, "recording") && orig) continue;       // "Original 1965 Recording Remastered"
    if (!strcmp(w, "new") && strstr(norm, "remaster") && !palavra(norm, "mix")) continue;      // "New Digital Remaster"
    if (!k || naLista(w, DECO) || naLista(w, JUNTO) || naLista(w, MAIS) || naLista(w, FORMA) || ano(w) || (comLetra && naLista(w, LINGUA))) continue;
    // "24-Bit", "96 kHz", "1080p", "60fps", "50th".
    if (dig && ((dig == k && bit) || naLista(w + dig, MEDIDA) || (dig + 2 == k && strstr("st nd rd th", w + dig)))) continue;
    return 0;
  }
  return 1;
}
// Enfeites que nao mudam a musica: entre parenteses, colchetes ou no fim.
static int enfeite(const char *norm) {
  static const char *const E[] = { "clean", "dirty", "uncensored", "amended", "edited", "deluxe", "feat", "ft", "featuring", "prod", "from", NULL };
  static const char *const F[] = { "m v", "bonus track", "album version", "single version", "radio edit", NULL };
  const char *p = norm;
  char w[40];
  while (proxima(&p, w, sizeof w)) if (naLista(w, DECO) || naLista(w, E)) return 1;
  for (int i = 0; F[i]; i++) if (palavra(norm, F[i])) return 1;
  if ((p = strrchr(norm, ' ')) && !strcmp(p, " edition")) return 1;       // "50th Anniversary Edition"
  if (!strncmp(norm, "with ", 5)) { p = norm + 5; return proxima(&p, w, sizeof w) && !naLista(w, TIT); }
  return 0;
}
// "Original Mix", "2019 Mix", "Mono Version", "LP Version", "7\" Mix": a mesma gravacao, se as
// duracoes tambem batem de perto. "2023 Version" nao: costuma ser gravada de novo.
static int mistura(const char *norm) {
  static const char *const E[] = { "original", "mono", "stereo", "single", "album", "radio", "edit", "lp", "main", NULL };
  char w[40];
  int forte = 0, mix = 0, an = 0, sete = 0, ver = 0;
  while (proxima(&norm, w, sizeof w)) {
    if (naLista(w, E)) forte = 1;
    else if (!strcmp(w, "mix")) mix = 1;
    else if (ano(w)) an = 1;
    else if (!strcmp(w, "7")) sete = 1;
    else if (!strcmp(w, "version") || (sete && !strcmp(w, "inch"))) ver = 1;
    else return 0;
  }
  return forte || (mix && an) || (sete && (mix || ver));
}
// O nome de um canal, sem o que diz que ele e o canal: "X - Topic", "XVEVO", "X Official",
// "XOfficialVEVO".
void lma_artista_limpo(const char *artista, char *dst, size_t n) {
  static const char *const FIM[] = { " - topic", "vevo", " (official)", " official channel", "official", "oficial", "officiel", NULL };
  size_t t, k;
  corta(artista ? artista : "", dst, n);
  for (int i = 0; FIM[i]; i++) {
    t = strlen(dst); k = strlen(FIM[i]);
    if (t <= k || !igual(dst + t - k, FIM[i])) continue;
    // "QueenOfficial" e "Queen Official"; "Unofficial" fica.
    if (FIM[i][0] == 'o' && dst[t - k - 1] != ' ' && !(dst[t - k] == 'O' && islower((unsigned char)dst[t - k - 1]))) continue;
    for (t -= k; t && dst[t - 1] == ' '; ) t--;
    if (t) dst[t] = 0;
  }
}
// De um nome feito so de sinais nao sobra nada normalizado: vale como esta escrito.
static void soSinais(const char *s, char *dst, size_t n) {
  size_t t;
  s += strspn(s, " ");
  corta(s, dst, n);
  for (t = strlen(dst); t && dst[t - 1] == ' '; ) dst[--t] = 0;
}
// Quem mudou de nome, e as orquestras que cada servico escreve na sua lingua: um nome so.
static void umNomeSo(char *np, size_t n) {
  static const char *const OUTRO[][2] = { { "ye", "kanye west" }, { "puff daddy", "diddy" }, { "p diddy", "diddy" }, { "snoop doggy dogg", "snoop dogg" },
    { "tupac", "2pac" }, { "tupac shakur", "2pac" }, { "the chicks", "dixie chicks" }, { "lady a", "lady antebellum" }, { "yusuf", "cat stevens" },
    { "yusuf islam", "cat stevens" }, { "mgk", "machine gun kelly" } };
  static const char *const ORQUESTRA[][3] = { { "berlin", "philharmoni", "berlin philharmonic" }, { "wien", "philharmoni", "vienna philharmonic" },
    { "vienna", "philharmoni", "vienna philharmonic" }, { "wien", "symphoni", "vienna symphony" }, { "vienna", "symphon", "vienna symphony" },
    { "munchner", "philharmoni", "munich philharmonic" }, { "munich", "philharmoni", "munich philharmonic" }, { "concertgebouw", "", "concertgebouw orchestra" },
    { "gewandhaus", "", "gewandhaus orchestra" }, { "dresd", "staatskapelle", "staatskapelle dresden" }, { "bayerischen rundfunk", "symphonie", "bavarian radio symphony orchestra" } };
  for (size_t i = 0; i < sizeof OUTRO / sizeof *OUTRO; i++) if (!strcmp(np, OUTRO[i][0])) { snprintf(np, n, "%s", OUTRO[i][1]); return; }
  for (size_t i = 0; i < sizeof ORQUESTRA / sizeof *ORQUESTRA; i++)
    if (strstr(np, ORQUESTRA[i][0]) && strstr(np, ORQUESTRA[i][1])) { snprintf(np, n, "%s", ORQUESTRA[i][2]); return; }
}
// Um por um, os artistas de "A, B & C feat. D", ja normalizados. 0 = acabou. So com
// `todos` o nome tambem se divide em " y ", " vs " e " with ", que muita banda tem no
// nome: um pedaco ("Sleeping" de "Sleeping With Sirens") nao vale no meio de outro.
static int proximoArtista(const char **ps, char *np, size_t n, int todos) {
  char p[200];
  size_t j = 0;
  const char *s = *ps;
  while (s) {
    int frase = comeca(s, " feat ") || comeca(s, " feat.") || comeca(s, " featuring ") || comeca(s, " ft.") || comeca(s, " ft ") ||
                comeca(s, " x ") || comeca(s, " and ") || comeca(s, " e ") ||
                (todos && (comeca(s, " y ") || comeca(s, " vs ") || comeca(s, " vs. ") || comeca(s, " with ")));
    if (*s && !frase && *s != ',' && *s != '&' && *s != ';' && *s != '/') { if (j + 1 < sizeof p) p[j++] = *s; s++; continue; }
    p[j] = 0; j = 0;
    if (!*s) s = NULL;
    else { s++; if (frase) s += strcspn(s, " "); }
    normal(p, np, n);
    if (!np[0]) soSinais(p, np, n);
    else umNomeSo(np, n);
    if (np[0]) { *ps = s; return 1; }
  }
  *ps = NULL;
  return 0;
}
// O mesmo texto a menos dos espacos. Entre dois numeros o espaco conta: "Stage 1-1" nao e
// "Stage 11", nem "No. 4: 1." e "No. 41".
static int semEspacos(const char *a, const char *b) {
  char u = 0;
  if (!*a || !*b) return 0;
  for (;; u = *a, a++, b++) {
    const char *x = a, *y = b;
    while (*a == ' ') a++;
    while (*b == ' ') b++;
    if (*a != *b || (isdigit((unsigned char)u) && isdigit((unsigned char)*a) && (a > x) != (b > y))) return 0;
    if (!*a) return 1;
  }
}
// O nome sem o que se poe e se tira dele: "DJ Tiesto", "Maitre Gims", "Queen Official". Do
// que sobra tem de ficar um nome ("The The", "MC", "The Band").
static void miolo(const char *s, char *d, size_t n) {
  static const char *const ANTES[] = { "the", "dj", "mc", "maitre", "young", "lil", "ms", "mr", "dr", "sir", "la", "el", "los", "las", "le", "les",
    "die", "os", "grupo", "banda", NULL };
  static const char *const DEPOIS[] = { "official", "oficial", "officiel", "music", "tv", "channel", "band", "orchestra", "orquesta", "orquestra", NULL };
  size_t i, t = strlen(s), k;
  char w[40];
  for (i = 0; s[i]; i += k + 1) {
    k = strcspn(s + i, " ");
    snprintf(w, sizeof w, "%.*s", (int)k, s + i);
    if (!s[i + k] || !naLista(w, ANTES)) break;
  }
  for (;;) {
    for (k = t; k > i && s[k - 1] != ' '; ) k--;
    snprintf(w, sizeof w, "%.*s", (int)(t - k), s + k);
    if (k <= i + 1 || !naLista(w, DEPOIS)) break;
    t = k - 1;
  }
  if (t - i < 3) { i = 0; t = strlen(s); }
  snprintf(d, n, "%.*s", (int)(t - i), s + i);
}
// Normalizados: "Mara Lin" e "MaraLin", "The X", "X" e "TheX", "DJ X", "X Official", e o nome
// com o sobrenome na frente ("Utada Hikaru" e "Hikaru Utada").
static int mesmoNome(const char *a, const char *b) {
  char x[220], y[220];
  const char *ea, *eb;
  if (semEspacos(a, b) || semEspacos(!strncmp(a, "the ", 4) ? a + 4 : a, !strncmp(b, "the ", 4) ? b + 4 : b)) return 1;
  if ((ea = strchr(a, ' ')) && (eb = strchr(b, ' ')) && !strchr(ea + 1, ' ') && strlen(a) == strlen(b) &&
      !strncmp(a, eb + 1, (size_t)(ea - a)) && !strncmp(b, ea + 1, (size_t)(eb - b)) && strlen(eb + 1) == (size_t)(ea - a)) return 1;
  miolo(a, x, sizeof x); miolo(b, y, sizeof y);
  return semEspacos(x, y);
}
// 1 se `b` tem um dos artistas de `a`: no meio do nome ou, com `inteiro`, como um
// dos artistas dele.
static int umArtista(const char *a, const char *b, int inteiro) {
  char np[220], nb[220];
  normal(b, nb, sizeof nb);
  while (proximoArtista(&a, np, sizeof np, inteiro)) {
    if (!inteiro) { if (palavra(nb, np)) return 1; }
    else for (const char *r = b; proximoArtista(&r, nb, sizeof nb, 1); ) if (mesmoNome(np, nb)) return 1;
  }
  return 0;
}
// O nome inteiro, com "&" e "and" iguais ("Earth, Wind & Fire" e "EarthWindandFire").
static void nomeInteiro(const char *s, char *dst, size_t n) {
  char t[260];
  size_t j = 0;
  for (; *s && j + 5 < sizeof t; s++) { if (*s == '&') { memcpy(t + j, " and ", 5); j += 5; } else t[j++] = *s; }
  t[j] = 0;
  normal(t, dst, n);
  if (!dst[0]) soSinais(t, dst, n);
}
static int nomesIguais(const char *a, const char *b) {
  char na[260], nb[260];
  nomeInteiro(a, na, sizeof na); nomeInteiro(b, nb, sizeof nb);
  return mesmoNome(na, nb);
}
// Um nome de `a` dentro de um maior de `b`: "Jimi Hendrix" em "The Jimi Hendrix Experience".
// De "Simon & Garfunkel", "Simon" sozinho nao faz de "Paul Simon" a dupla: uma palavra so
// vale quando todos os nomes estao la ("Hall & Oates" em "Daryl Hall & John Oates"), nem que
// seja no titulo dele (`tit`): "Song ft. Ana" de "Carlos Lin" e "Lin, Ana".
static int dentroDe(const char *a, const char *b, const char *tit) {
  char np[220], na[220], nb[220];
  int n = 0, sim = 0, conv = 0;
  normal(a, na, sizeof na); normal(b, nb, sizeof nb);
  if (palavra(nb, "show") && !palavra(na, "show")) return 0;          // "The Australian Pink Floyd Show"
  for (; proximoArtista(&a, np, sizeof np, 0); n++) {
    if (palavra(nb, np)) { if (strchr(np, ' ')) return 1; sim++; }
    else conv += palavra(tit, np);
  }
  return sim && sim + conv == n;
}
// Quem toca as musicas dos outros, e diz isso no nome.
static int tributo(const char *art) {
  static const char *const T[] = { "tribute", "tributo", "karaoke", "cover", "covers", "style of", "made famous", NULL };
  char na[220];
  normal(art, na, sizeof na);
  for (int i = 0; T[i]; i++) if (palavra(na, T[i])) return 1;
  return 0;
}
static int mesmoArtista(const char *a, const char *titA, const char *b, const char *titB) {
  char x[200], y[200], t[420];
  lma_artista_limpo(a, x, sizeof x); lma_artista_limpo(b, y, sizeof y);
  if (tributo(x) != tributo(y)) return 0;
  if (umArtista(x, y, 1) || nomesIguais(x, y)) return 1;
  normal(titB, t, sizeof t); if (dentroDe(x, y, t)) return 1;
  normal(titA, t, sizeof t); return dentroDe(y, x, t);
}
// O que sobra de um titulo nao muda a musica: "official video", "remastered
// 2011", "feat. ...". `tem` = 1 quando ja se sabe que ha um enfeite. Um numero
// que nao e um ano faz parte do nome ("Interlude 2").
static int soEnfeite(const char *p, int tem) {
  static const char *const NEUTRA[] = { "music", "version", "digital", "clip", NULL };
  char w[40];
  while (proxima(&p, w, sizeof w)) {
    if (!w[0]) continue;                                // o espaco que sobrou do nome do artista
    if (naLista(w, NOMES) && strcmp(w, "from") && strcmp(w, "with")) return 1;   // daqui em diante sao nomes
    if (naLista(w, DECO)) tem = 1;
    else if (!naLista(w, NEUTRA) && !ano(w)) return 0;
  }
  return tem;
}
// Um " - " em p (tambem o traco comprido): o tamanho, ou 0.
static int ehTraco(const char *p) { return !strncmp(p, " - ", 3) ? 3 : !strncmp(p, " \xe2\x80\x93 ", 5) ? 5 : 0; }
// O primeiro (ou o ultimo) " - " do titulo, com o que vem depois em `dir`. O que
// esta entre parenteses, "(2012 - Remaster)", nao conta.
static char *traco(char *t, int ultimo, char **dir) {
  char *r = NULL;
  int dentro = 0;
  for (char *p = t; *p && (!r || ultimo); p++) {
    int k = ehTraco(p);
    if ((*p == '(' && strchr(p, ')')) || (*p == '[' && strchr(p, ']'))) dentro++;
    else if ((*p == ')' || *p == ']') && dentro) dentro--;
    if (k && p > t && !dentro) { r = p; *dir = p + k; }
  }
  return r;
}
// " feat. X", " ft X": daqui em diante e o convidado.
static int convidado(const char *p) {
  return comeca(p, " feat. ") || comeca(p, " feat ") || comeca(p, " featuring ") || comeca(p, " ft. ") || comeca(p, " ft ");
}
// "(part. Anitta)", "Participacao Especial de Rosa": o convidado do jeito do Brasil vira
// "feat.". "Part. 2", "Part. II" e "Part. One" continuam a ser a parte.
static int numeroParte(const char *p) {
  static const char *const N[] = { "one", "two", "three", "four", "five", "um", "dois", "tres", "uno", "dos", "final", NULL };
  char w[16];
  size_t k = 0;
  for (; k < 15 && isalnum((unsigned char)p[k]); k++) w[k] = (char)tolower((unsigned char)p[k]);
  w[k] = 0;
  return k ? k == 1 || isdigit((unsigned char)w[0]) || strspn(w, "ivx") == k || naLista(w, N) : (unsigned char)*p < 0x80;
}
static void preparar(const char *s, char *dst, size_t n) {
  static const char *const FIM[] = { "\xc3\xa7\xc3\xa3o", "\xc3\x87\xc3\x83o", "cao", "ci\xc3\xb3n", "cion", NULL };
  const char *ini = s;
  size_t j = 0;
  while (*s && j + 7 < n) {
    if (s > ini && (s[-1] == ' ' || s[-1] == '(' || s[-1] == '[') && comeca(s, "part")) {
      const char *q = s[4] == '.' ? s + 5 : NULL;
      if (comeca(s, "participa")) for (int i = 0; FIM[i]; i++) if (comeca(s + 9, FIM[i])) q = s + 9 + strlen(FIM[i]);
      if (q) {
        while (*q == ' ') q++;
        q += comeca(q, "especial") ? 8 : comeca(q, "esp.") ? 4 : 0;
        while (*q == ' ' || *q == ':') q++;
        if (comeca(q, "de ") || comeca(q, "do ") || comeca(q, "da ")) q += 3;
        if (!numeroParte(q)) { memcpy(dst + j, "feat. ", 6); j += 6; s = q; continue; }
      }
    }
    dst[j++] = *s++;
  }
  if (*s) { while (j && ((unsigned char)dst[j - 1] & 0xC0) == 0x80) j--; if (j && (unsigned char)dst[j - 1] >= 0xC0) j--; }
  dst[j] = 0;
}
// O texto sem o que esta entre parenteses ou colchetes, normalizado.
static void semParenteses(const char *s, char *dst, size_t n) {
  char t[400];
  size_t j = 0;
  while (*s && j + 1 < sizeof t) {
    const char *q = *s == '(' ? strchr(s, ')') : *s == '[' ? strchr(s, ']') : NULL;
    if (q) { s = q + 1; continue; }
    t[j++] = *s++;
  }
  t[j] = 0;
  normal(t, dst, n);
}
// "Part 2", "Pt. II" e "Part Two" sao a mesma parte; "Parts" e "Pts." tambem.
static void partePt(char *s) {
  static const char *const N[] = { "i", "ii", "iii", "iv", "v", "vi", "vii", "viii", "ix", "one", "two", "three", "four", "five", NULL };
  for (char *p = s; (p = strstr(p, "part")); p++) {
    size_t k = strcspn(p, " ");
    if ((p == s || p[-1] == ' ') && (k == 4 || (k == 5 && p[4] == 's'))) memmove(p + 1, p + 3, strlen(p + 3) + 1);
  }
  for (char *p = s; (p = strstr(p, "pt ")); p += 3) {
    size_t k = strcspn(p + 3, " ");
    if (p > s && p[-1] != ' ') continue;
    for (int i = 0; N[i]; i++) if (strlen(N[i]) == k && !strncmp(p + 3, N[i], k)) {
      p[3] = (char)('1' + (i < 9 ? i : i - 9)); memmove(p + 4, p + 3 + k, strlen(p + 3 + k) + 1); break;
    }
  }
}
// "Part 2", "Take 3", "Spanish Version", "Club Mix": so diz qual e a gravacao, e
// o titulo e o que vem antes ("Killer Queen - Take 2" nao e "Take 2" do Queen).
static int soMarca(const char *nd) {
  static const char *const FIM[] = { "version", "ver", "mix", "edit", "take", NULL };
  size_t k = !strncmp(nd, "take ", 5) ? 5 : !strncmp(nd, "pt ", 3) ? 3 : 0;      // partePt ja passou
  const char *u = strrchr(nd, ' ');
  return (k && isdigit((unsigned char)nd[k])) || (u && naLista(u + 1, FIM));
}
// "Artista - Musica" (o jeito dos videos): fica a musica. O artista tem de ser a
// frente inteira: "Killer Queen - Remastered 2011" do Queen nao e isso, e "Bad
// Company - 2015 Remaster" e a musica que tem o nome da banda. O convidado nao faz
// da frente o artista ("Fire ft. Mila - Radio Edit", da Mila), e com a versao nela a
// frente fica ("Adele Live - Hello" nao e a de estudio). Com `solto`, basta
// a frente CONTER o artista ("The Jimi Hendrix Experience" de Jimi Hendrix; "Adele at the
// Royal Albert Hall" nao e o nome de ninguem) e o resto ser um nome. 1 = saiu assim.
static int palavraDeBanda(const char *w) {
  static const char *const BANDA[] = { "the", "and", "his", "her", "their", "experience", "band", "group", "trio", "quartet", "quintet", "sextet",
    "orchestra", "ensemble", "project", "famous", "chorus", "singers", "y", "e", "et", "und", "su", "sus", "sua", "seu", "son", "sein", "de", "le", "la", "los",
    "orquesta", "orquestra", "orchester", "orchestre", "grand", "gran", "dj", "mc", "maitre", "young", "lil", "sir", "ms", "grupo", "banda",
    "johann", "strauss", NULL };
  return naLista(w, BANDA) || naLista(w, DECO);
}
// So o nome, tudo junto: "Glenn Lin & His Orchestra", "Orquesta Glenn Lin" e o canal
// "GlennLinVEVO" dao "glennlin".
static void semBanda(const char *s, char *d, size_t n) {
  char w[60];
  size_t j = 0, k;
  while (proxima(&s, w, sizeof w)) if (!palavraDeBanda(w) && j + (k = strlen(w)) < n) { memcpy(d + j, w, k); j += k; }
  d[j] = 0;
}
// 2 = o mesmo nome; 1 = a frente so tem palavras do artista e palavras de banda.
static int soBanda(const char *frente, const char *art) {
  char w[60], a[420], b[220];
  semBanda(frente, a, sizeof a); semBanda(art, b, sizeof b);
  if (a[0] && !strcmp(a, b)) return 2;
  while (proxima(&frente, w, sizeof w)) if (w[0] && !palavra(art, w) && !palavraDeBanda(w)) return 0;
  return 1;
}
static int semArtista(char *t, const char *artista, int solto) {
  char esq[400], art[200], nd[420], ne[420], na[220], *r, *d = NULL, *p = artista && artista[0] ? traco(t, 0, &d) : NULL;
  unsigned v;
  int s;
  if (!p || !*d) return 0;
  semParenteses(d, nd, sizeof nd);
  for (char *q = nd; *q; q++) if (convidado(q)) { *q = 0; break; }        // "1999 ft. X": o titulo e "1999"
  partePt(nd);
  if ((strstr(nd, "remaster") || strchr(nd, ' ')) && soEnfeite(nd, 0)) return 0;
  snprintf(esq, sizeof esq, "%.*s", (int)(p - t), t);
  lma_artista_limpo(artista, art, sizeof art);
  normal(esq, ne, sizeof ne); normal(art, na, sizeof na);
  v = versao(ne) & ~ORQ;                                // "Glenn Lin & His Orchestra": quem confere a orquestra e versaoDe
  if (v && ((v & ~versao(na)) || (!umArtista(esq, art, 1) && !nomesIguais(esq, art)))) return 0;
  for (char *q = esq; *q; q++) if (convidado(q) || comeca(q, " with ") || !strncmp(q, " (", 2) || !strncmp(q, " [", 2)) { *q = 0; break; }
  s = !umArtista(esq, art, 1) && !umArtista(esq, art, 0) && !nomesIguais(esq, art);
  normal(esq, ne, sizeof ne);
  if (s && !(solto && (s = soBanda(ne, na)) && nd[0] && !enfeite(nd) && !mistura(nd) && !versao(nd) && (traco(d, 0, &r) || !soMarca(nd)) &&
             (s == 2 || umArtista(art, esq, 0)))) return 0;
  memmove(t, d, strlen(d) + 1);
  return s != 0;
}
enum { SOLTO = 1, MISTURA = 2 };      // semArtista com `solto`; "(Original Mix)" tambem e enfeite
// A gravacao e outra: a parte ("Part 2"), a lingua, ou uma "version" que nao e das
// conhecidas ("Spanish Version", "2023 Version"). O que vem depois de "feat" e
// "from" sao nomes, e nao conta.
static int outraGravacao(const char *norm) {
  static const char *const OUTRA[] = { "part", "parts", "pt", "pts", "take", "spanish", "espanol", "english", "ingles", "portuguese",
    "portugues", "french", "german", "italian", "italiano", "japanese", "korean", "chinese", NULL };
  const char *p = norm;
  char w[40], antes[40] = "album";
  while (proxima(&p, w, sizeof w) && !naLista(w, NOMES)) {
    if (!w[0]) continue;
    if (naLista(w, OUTRA)) return 1;
    if ((!strcmp(w, "version") || !strcmp(w, "ver")) && !naLista(antes, DECO) && !naLista(antes, JUNTO) && !(ano(antes) && strstr(norm, "remaster"))) return 1;
    snprintf(antes, sizeof antes, "%s", w);
  }
  return 0;
}
// So enfeite, e nada que diga que a gravacao e outra. "(with the ... Orchestra)" cai como
// qualquer convidado: a orquestra quem confere e comparar.
static int sobra(const char *norm, int modo) {
  char w[40], f[460];
  const char *p = norm;
  unsigned v = versao(norm);
  if ((v & ORQ) && proxima(&p, w, sizeof w) && naLista(w, NOMES)) v &= ~ORQ;
  if (v) return 0;
  frases(norm, f, sizeof f);
  return ((enfeite(f) && conhecido(f)) || ((modo & MISTURA) && mistura(f))) && !outraGravacao(f);
}
// Depois de um " - ", o enfeite tem de vir primeiro: "Remastered 2011" e "24-Bit
// Digital Remaster" caem; "Winter Official Audio" e a parte "Winter".
static int comecaEnfeite(const char *texto) {
  int bit = palavra(texto, "bit");
  char w[40], f[460];
  const char *norm = f;
  frases(texto, f, sizeof f);
  while (proxima(&norm, w, sizeof w)) {
    size_t k = strlen(w), dig = strspn(w, "0123456789");
    if (naLista(w, DECO) || naLista(w, NOMES) || ano(w)) return 1;
    if (!naLista(w, JUNTO) && !naLista(w, FORMA) && !(bit && (dig == k || !strcmp(w, "bit"))) && !(dig && dig + 2 == k && strstr("st nd rd th", w + dig))) return 0;
  }
  return 1;
}
// Quem canta e quem toca, de um lado: os `art` primeiros nomes sao do artista; os outros,
// convidados que o titulo diz.
typedef struct { char n[24][80]; int q, art; } Nomes;
static void porNomes(Nomes *m, const char *s) {
  char np[220];
  while (m->q < 24 && proximoArtista(&s, np, sizeof np, 1)) snprintf(m->n[m->q++], sizeof m->n[0], "%.79s", np);
}
static void nomesDe(const char *titulo, const char *artista, Nomes *m) {
  static const char *const M[] = { "feat. ", "feat.", "feat ", "featuring ", "ft. ", "ft.", "ft ", "duet with ", NULL };
  char g[200], w[40];
  m->q = 0;
  lma_artista_limpo(artista, g, sizeof g); porNomes(m, g);
  m->art = m->q;
  for (const char *p = titulo; *p; p++) {
    int abre = p > titulo && (p[-1] == '(' || p[-1] == '[');
    size_t k = 0, j = 0;
    if (!abre && (p == titulo || p[-1] != ' ')) continue;
    for (int i = 0; M[i] && !k; i++) if (comeca(p, M[i])) k = strlen(M[i]);
    if (!k && abre && comeca(p, "with ")) { const char *r = g; normal(p + 5, g, sizeof g); if (proxima(&r, w, sizeof w) && !naLista(w, TIT) && !naLista(w, DECO) && strcmp(w, "english")) k = 5; }
    if (!k) continue;
    for (p += k; *p && !strchr("()[]", *p) && !ehTraco(p); p++) if (j + 1 < sizeof g) g[j++] = *p;
    g[j] = 0; porNomes(m, g);
    if (!*p) break;
  }
}
static int daOrquestra(const char *np) {
  static const char *const O[] = { "orchestra", "orchester", "orchestre", "orquesta", "orquestra", "philharmonic", "philharmoniker", "philharmonia",
    "symphony", "symphoniker", "staatskapelle", "concertgebouworkest", "choir", "chorus", NULL };
  for (int i = 0; O[i]; i++) if (palavra(np, O[i])) return 1;
  return 0;
}
// O nome x esta do outro lado: igual, um dentro do outro, ou com o mesmo sobrenome ("Tom
// Jobim" e "Antonio Carlos Jobim"). Escrito em outro alfabeto, nao da para saber.
static int doOutroLado(const char *x, const Nomes *o, int *igual1) {
  static const char *const GERAL[] = { "band", "quartet", "trio", "ensemble", "singers", "brothers", "sisters", "family", "music", "records",
    "official", "project", "experience", "boys", "girls", "kids", "cast", NULL };
  const char *u = strrchr(x, ' '), *v, *p;
  int achou = 0;
  for (int i = 0; i < o->q; i++) {
    if (mesmoNome(x, o->n[i])) { *igual1 = 1; return 1; }
    v = strrchr(o->n[i], ' ');
    if (palavra(x, o->n[i]) || palavra(o->n[i], x) || (u && v && strlen(u) > 4 && !strcmp(u, v) && !naLista(u + 1, GERAL) && !daOrquestra(u + 1))) achou = 1;
  }
  for (p = x; *p && !isalnum((unsigned char)*p); p++) {}
  return achou || !*p;
}
// 0 = cada lado tem um nome que falta no outro: outro regente, outro convidado, outra
// gravacao. 1 = um titulo diz um convidado que nao esta em lugar nenhum do outro lado.
// 2 = nada a dizer. 3 = os mesmos nomes. (A mesma orquestra tem um nome em cada lingua:
// com dois nomes iguais, ela sozinha nao separa.)
static int nomesBatem(const char *titA, const char *artA, const char *titB, const char *artB) {
  Nomes n[2];
  char x[200], y[200], tt[2][420];
  int falta[2] = {0}, orq[2] = {0}, cheio[2], iguais = 0, conv = 0, todo;
  lma_artista_limpo(artA, x, sizeof x); lma_artista_limpo(artB, y, sizeof y);
  todo = nomesIguais(x, y);                              // "acdcVEVO" e "AC/DC"
  cheio[0] = strlen(x) > 94; cheio[1] = strlen(y) > 94;  // um elenco inteiro nao cabe (LmaFaixa.artista): o fim da lista foi cortado
  nomesDe(titA, artA, &n[0]); nomesDe(titB, artB, &n[1]);
  normal(titA, tt[0], sizeof tt[0]); normal(titB, tt[1], sizeof tt[1]);
  for (int l = 0; l < 2; l++) for (int i = todo ? n[l].art : 0; i < n[l].q; i++) {
    int ig = 0;
    if (cheio[l] && i == n[l].art - 1) continue;         // o nome que ficou pela metade
    // "Ana vs. Ray - Musica" no canal da Ana: o Ray esta no titulo.
    if (!doOutroLado(n[l].n[i], &n[!l], &ig) && !palavra(tt[!l], n[l].n[i])) { if (daOrquestra(n[l].n[i])) orq[l]++; else falta[l]++; if (i >= n[l].art) conv = 1; }
    if (!l) iguais += ig;
  }
  if (iguais < 2) { falta[0] += orq[0]; falta[1] += orq[1]; }
  if (iguais > 1) for (int l = 0; l < 2; l++) if (cheio[!l]) falta[l] = 0;      // pode estar no pedaco cortado
  return falta[0] && falta[1] ? 0 : conv ? 1 : falta[0] + falta[1] + orq[0] + orq[1] ? 2 : 3;
}
static void limpar(const char *titulo, const char *artista, int modo, char *dst, size_t n) {
  char t[400], *p, *d = NULL;
  size_t j = 0;
  int conv = 0, caiu = 0;
  corta(titulo ? titulo : "", t, sizeof t);
  semArtista(t, artista, modo & SOLTO);
  // "Musica - Remastered 2011" e "Musica - 1998 - Remaster": cai so o enfeite, do fim
  // para o comeco. O nome da parte ("Winter", em "Winter (Official Audio)") fica.
  while ((p = traco(t, 1, &d))) {
    char dir[420], sem[420];
    normal(d, dir, sizeof dir); semParenteses(d, sem, sizeof sem);
    if (!(caiu && ano(dir)) && (!sobra(dir, modo) || (sem[0] && (!sobra(sem, modo) || !comecaEnfeite(sem))))) break;
    *p = 0; caiu = 1;
  }
  // `conv`: dentro do nome do convidado. Ele cai; a versao que vem depois, entre
  // parenteses ou de um " - " ("feat. Bob (Spanish Version)"), fica.
  for (p = t; *p && j + 2 < n; ) {
    if (*p == '(' || *p == '[') {
      char f = *p == '(' ? ')' : ']', *q = strchr(p, f);
      if (q) {
        char e[300], ne[320];
        snprintf(e, sizeof e, "%.*s", (int)(q - p - 1), p + 1);
        normal(e, ne, sizeof ne);
        if (sobra(ne, modo)) { p = q + 1; while (j && dst[j - 1] == ' ') j--; continue; }
        if (conv) { dst[j++] = ' '; while (p <= q && j + 1 < n) dst[j++] = *p++; continue; }
      }
    }
    if (conv && ehTraco(p)) conv = 0;
    else if (j && convidado(p)) conv = 1;
    if (conv) p++; else dst[j++] = *p++;
  }
  while (j && (dst[j - 1] == ' ' || dst[j - 1] == '|' || dst[j - 1] == '-')) j--;
  dst[j] = 0;
  if (!j) corta(titulo ? titulo : "", dst, n);
}
void lma_titulo_limpo(const char *titulo, const char *artista, char *dst, size_t n) {
  char t[400];
  preparar(titulo ? titulo : "", t, sizeof t);
  limpar(t, artista, SOLTO | MISTURA, dst, n);
}
void lma_consulta(const char *titulo, const char *artista, char *dst, size_t n) {
  char t[260], a[160];
  lma_titulo_limpo(titulo, artista, t, sizeof t);
  lma_artista_limpo(artista, a, sizeof a);
  snprintf(dst, n, "%s%s%s", t, a[0] ? " " : "", a);
}
// Que versao e: do titulo sem o artista na frente ("Live - Lightning" e da banda
// Live) e ainda com o que vem depois do "feat.".
static unsigned versaoDe(const char *titulo, const char *artista, int modo) {
  char t[400], f[400], nt[420], na[220], art[200], *p, *d;
  unsigned v;
  corta(titulo, t, sizeof t); snprintf(f, sizeof f, "%s", t);
  semArtista(t, artista, modo & SOLTO);
  normal(t, nt, sizeof nt);
  v = versao(nt);
  // A orquestra dele ("Glenn Lin & His Orchestra") e o artista; a dos outros ("Mara Lin with
  // The City Philharmonic Orchestra"), uma regravacao.
  if (!(v & ORQ) && strlen(t) < strlen(f) && (p = traco(f, 0, &d))) {
    *p = 0; normal(f, nt, sizeof nt);
    if (versao(nt) & ORQ) {
      lma_artista_limpo(artista, art, sizeof art); normal(art, na, sizeof na);
      if (!soBanda(nt, na) && !nomesIguais(f, art)) v |= ORQ;
    }
  }
  return v;
}
// `menor` cabe inteiro em `maior` e o que sobra e so enfeite ou o nome do artista.
// "I Want You" e "I Want You Back" sao duas musicas; "Interlude" e "Interlude 2" tambem.
static int soSobraEnfeite(const char *maior, const char *menor, const char *artA, const char *artB) {
  size_t t = strlen(menor);
  char r[640];
  const char *q = maior;
  size_t art = 0;
  while ((q = strstr(q, menor)) && !((q == maior || q[-1] == ' ') && (!q[t] || q[t] == ' '))) q++;
  if (!q) return 0;
  snprintf(r, sizeof r, "%.*s%s", (int)(q - maior), maior, q + t + (q[t] == ' '));
  for (int i = 0; i < 2; i++) {                         // o mais comprido dos dois: "Glenn Lin" e "Glenn Lin Orchestra"
    char x[200], nx[220];
    size_t k;
    lma_artista_limpo(i ? artB : artA, x, sizeof x); normal(x, nx, sizeof nx);
    k = strlen(nx);
    if (k > art && !strncmp(r, nx, k) && (!r[k] || r[k] == ' ')) art = k;
  }
  return soEnfeite(r + art, art > 0) && !outraGravacao(r + art);
}
// "Main Title (From "Filme A")" e "Main Title (From "Filme B")" sao duas musicas:
// 1 se os dois dizem de onde vem e nenhuma palavra que conte aparece nos dois.
static int outroFilme(const char *na, const char *nb) {
  static const char *const COMUM[] = { "the", "and", "from", "original", "motion", "picture", "soundtrack", "film", "movie", "series", "show",
    "game", "album", "musical", "version", "music", "official", "video", "audio", "remastered", "feat", NULL };
  const char *a = strstr(na, " from "), *b = strstr(nb, " from ");
  char w[40];
  int ta = 0, tb = 0;
  if (!a || !b) return 0;
  for (const char *p = b + 6; proxima(&p, w, sizeof w); ) if (strlen(w) > 2 && !naLista(w, COMUM)) tb = 1;
  for (const char *p = a + 6; proxima(&p, w, sizeof w); ) if (strlen(w) > 2 && !naLista(w, COMUM)) { ta = 1; if (palavra(b + 6, w)) return 0; }
  return ta && tb;
}
// O titulo para comparar: o "&" vale o "and", o "e", o "y"... do outro, e "Rock n Roll" e
// "Rock and Roll".
static void tituloNormal(const char *t, const char *outro, char *dst, size_t n) {
  static const char *const E[] = { " and ", " e ", " y ", " et ", " und ", NULL };
  char no[300], x[400];
  const char *c = " and ";
  size_t j = 0;
  if (strchr(t, '&')) {
    normal(outro, no, sizeof no);
    for (int i = 0; E[i]; i++) if (strstr(no, E[i])) { c = E[i]; break; }
    for (; *t && j + 6 < sizeof x; t++) if (*t == '&') { memcpy(x + j, c, strlen(c)); j += strlen(c); } else x[j++] = *t;
    x[j] = 0; t = x;
  }
  normal(t, x == t ? no : dst, x == t ? sizeof no : n);
  if (x == t) snprintf(dst, n, "%s", no);
  // "Rock n Roll", e nao "F N F" nem "T N T".
  for (char *p = dst; (p = strstr(p, " n ")) && strlen(dst) + 3 < n; p++)
    if (p > dst + 1 && p[-2] != ' ' && p[3] && p[4] && p[4] != ' ') { memmove(p + 5, p + 3, strlen(p + 3) + 1); memcpy(p, " and ", 5); }
  partePt(dst);
}
// "\xeb\xb4\x84\xeb\x82\xa0 (Spring Day)" e "Spring Day": o nome em outro alfabeto na frente do mesmo titulo.
static int outroAlfabeto(const char *maior, const char *menor) {
  size_t a = strlen(maior), b = strlen(menor), i;
  if (a < b + 2 || strcmp(maior + a - b, menor) || maior[a - b - 1] != ' ' || !strpbrk(menor, "abcdefghijklmnopqrstuvwxyz")) return 0;
  for (i = 0; i < a - b; i++) if (isalnum((unsigned char)maior[i])) return 0;
  return 1;
}
static int temOrquestra(const char *art) { char na[220]; normal(art, na, sizeof na); return daOrquestra(na); }
// Os dois titulos, cada um limpo do seu jeito: 100 iguais, 96 a menos dos espacos ("U.S.A."
// e "USA"), 70 a menos de um enfeite, 0 outra musica.
static int comparar(const char *titA, const char *artA, int mA, const char *titB, const char *artB, int mB, long d) {
  char a[260], b[260], na[300], nb[300];
  unsigned va = versaoDe(titA, artA, mA), vb = versaoDe(titB, artB, mB);
  int ab;
  // "(with the ... Orchestra)" e uma regravacao, menos quando o outro diz a orquestra no artista.
  if (va != vb && ((va ^ vb) != ORQ || !temOrquestra(va & ORQ ? artB : artA))) return 0;
  normal(titA, na, sizeof na); normal(titB, nb, sizeof nb);
  if (outroFilme(na, nb)) return 0;
  limpar(titA, artA, mA, a, sizeof a); limpar(titB, artB, mB, b, sizeof b);
  tituloNormal(a, b, na, sizeof na); tituloNormal(b, a, nb, sizeof nb);
  if (!na[0] || !nb[0]) return !na[0] && !nb[0] && igual(a, b) ? 100 : 0;      // um titulo so de sinais
  if (!strcmp(na, nb)) return 100;
  if (semEspacos(na, nb)) return 96;
  ab = strlen(na) < strlen(nb);
  return d <= 3 && (soSobraEnfeite(ab ? nb : na, ab ? na : nb, artA, artB) || outroAlfabeto(ab ? nb : na, ab ? na : nb)) ? 70 : 0;
}
static int temSolto(const char *titulo, const char *artista) { char t[400]; corta(titulo, t, sizeof t); return semArtista(t, artista, 1); }
// Um album inteiro de sucessos com a voz antiga e outra orquestra por cima, com quase a
// mesma duracao: so com ela dos dois lados.
static int regravadas(const char *titulo, const char *artista) {
  char n[420];
  normal(titulo, n, sizeof n); if (palavra(n, "royal philharmonic")) return 1;
  normal(artista, n, sizeof n); return palavra(n, "royal philharmonic");
}
static int casar(const char *titA, const char *artA, long durA, const char *titB, const char *artB, long durB, int *nomes) {
  char a[400], b[400];
  long d;
  int nota, v, m;
  if (!titA || !titB || !artA || !artB || !artA[0] || !artB[0] || durA <= 0 || durB <= 0) return 0;
  d = labs(durA - durB);
  if (d > 8) return 0;
  if (!mesmoArtista(artA, titA, artB, titB)) return 0;
  preparar(titA, a, sizeof a); preparar(titB, b, sizeof b); titA = a; titB = b;
  if (!(*nomes = nomesBatem(titA, artA, titB, artB)) || regravadas(titA, artA) != regravadas(titB, artB)) return 0;
  nota = comparar(titA, artA, 0, titB, artB, 0, d);
  // Depois, com menos certeza: as misturas de duracao igual (abaixo de 80, que
  // na busca juntaria as duas numa linha so), e a frente que so contem o artista,
  // de um lado por vez ("Killer Queen - X" e "White Queen - X" nao viram "X" as duas).
  m = d <= 3 ? MISTURA : 0;
  if (!nota && m && (v = comparar(titA, artA, m, titB, artB, m, d) - 25) > nota) nota = v;
  if (nota < 95 && temSolto(titA, artA) && (v = comparar(titA, artA, m | SOLTO, titB, artB, m, d) - 5) > nota) nota = v;
  if (nota < 95 && temSolto(titB, artB) && (v = comparar(titA, artA, m, titB, artB, m | SOLTO, d) - 5) > nota) nota = v;
  // Um convidado que so um dos titulos diz: pode ser a mesma ("Despacito"), e pode ser a
  // outra ("Levitating (feat. ...)"). Toca, mas a busca mostra as duas (abaixo de 80).
  if (*nomes == 1) nota -= 25;
  return nota > 0 ? nota - (int)d * 3 : 0;
}
int lma_casar(const char *titA, const char *artA, long durA, const char *titB, const char *artB, long durB) {
  int nomes;
  return casar(titA, artA, durA, titB, artB, durB, &nomes);
}
static int preferencia(const char *titA, const char *artA, long durA, const char *titB, const char *artB, long durB) {
  char a[300], b[300];
  int nomes, v = casar(titA, artA, durA, titB, artB, durB, &nomes);
  if (v <= 0) return 0;
  normal(titA, a, sizeof a); normal(titB, b, sizeof b);
  return v + (nomes == 3 ? 8 : 0) + (!strcmp(a, b) ? 4 : 0) + (nomesIguais(artA, artB) ? 2 : 0);
}
int lma_melhor(const char *titulo, const char *artista, long dur, const LmaFaixa *f, int n) {
  int m = -1, mn = 0;
  for (int i = 0; i < n; i++) {
    int v = preferencia(titulo, artista, dur, f[i].titulo, f[i].artista, f[i].duracao);
    if (v > mn) { mn = v; m = i; }
  }
  return m;
}

// --- ficha no disco -------------------------------------------------------------
int lma_chave_valida(const char *s) {
  int i;
  for (i = 0; s[i]; i++) if (!isdigit((unsigned char)s[i]) && !(s[i] >= 'a' && s[i] <= 'f')) return 0;
  return i == 12;
}
static void campo(const char *txt, const char *nome, char *dst, size_t n) {
  size_t k = strlen(nome);
  for (const char *p = txt; *p; ) {
    size_t t = strcspn(p, "\r\n");
    if (t > k && !memcmp(p, nome, k) && p[k] == '\t') {
      char lin[LMA_BASE_MAX + 64];
      snprintf(lin, sizeof lin, "%.*s", (int)(t - k - 1), p + k + 1);
      corta(lin, dst, n);
      return;
    }
    p += t;
    while (*p == '\r' || *p == '\n') p++;
  }
}
int lma_ficha_ler(const char *txt, LmaFicha *f) {
  char lig[8] = "1", bruta[LMA_BASE_MAX] = "", chave[16];
  snprintf(chave, sizeof chave, "%s", f->chave);
  memset(f, 0, sizeof *f);
  snprintf(f->chave, sizeof f->chave, "%s", chave);
  if (!txt || strncmp(txt, "addon1", 6)) return 0;
  campo(txt, "url", bruta, sizeof bruta);
  // O arquivo pode vir de outro aparelho: passa pela mesma porta do teclado.
  if (lma_link_base(bruta, f->base, sizeof f->base) != LMA_LINK_OK) return 0;
  campo(txt, "id", f->id, sizeof f->id);
  campo(txt, "name", f->nome, sizeof f->nome);
  campo(txt, "myname", f->meuNome, sizeof f->meuNome);
  campo(txt, "quality", f->qual, sizeof f->qual);
  campo(txt, "on", lig, sizeof lig);
  f->ligado = lig[0] != '0';
  return 1;
}
static void limpo(const char *s, char *dst, size_t n) {
  corta(s, dst, n);
  for (; *dst; dst++) if ((unsigned char)*dst < 32) *dst = ' ';
}
int lma_ficha_escrever(const LmaFicha *f, char *dst, size_t n) {
  char id[96], nome[80], meu[80], q[48];
  int r;
  limpo(f->id, id, sizeof id); limpo(f->nome, nome, sizeof nome);
  limpo(f->meuNome, meu, sizeof meu); limpo(f->qual, q, sizeof q);
  r = snprintf(dst, n, "addon1\nurl\t%s\nid\t%s\nname\t%s\nmyname\t%s\nquality\t%s\non\t%d\n",
               f->base, id, nome, meu, q, f->ligado ? 1 : 0);
  return r > 0 && (size_t)r < n;
}
int lma_ordem_ler(const char *txt, char (*out)[16], int max) {
  int n = 0;
  if (!txt) return 0;
  while (*txt && n < max) {
    size_t t = strcspn(txt, "\r\n");
    if (t == 12) {
      int i;
      memcpy(out[n], txt, 12); out[n][12] = 0;
      for (i = 0; i < n && strcmp(out[i], out[n]); i++) {}
      if (i == n && lma_chave_valida(out[n])) n++;
    }
    txt += t;
    while (*txt == '\r' || *txt == '\n') txt++;
  }
  return n;
}
int lma_links_do_texto(const char *txt, char (*out)[LMA_BASE_MAX], int max) {
  int n = 0;
  while (txt && *txt && n < max) {
    size_t k = strcspn(txt, " \t\r\n,;"), i;
    char p[LMA_BASE_MAX * 2];
    if (!k) { txt++; continue; }
    if (k < sizeof p) {
      memcpy(p, txt, k); p[k] = 0;
      if ((strstr(p, "://") || strstr(p, "manifest.json")) && lma_link_do_texto(p, out[n], LMA_BASE_MAX)) {
        for (i = 0; i < (size_t)n && strcmp(out[i], out[n]); i++) { }
        if (i == (size_t)n) n++;
      }
      memset(p, 0, sizeof p);
    }
    txt += k;
  }
  return n;
}
void lma_mover(void *v, size_t tam, int n, int de, int para) {
  char *p = v, *t;
  if (de < 0 || de >= n || para < 0 || para >= n || de == para || !(t = malloc(tam))) return;
  memcpy(t, p + (size_t)de * tam, tam);
  if (de < para) memmove(p + (size_t)de * tam, p + (size_t)(de + 1) * tam, (size_t)(para - de) * tam);
  else memmove(p + (size_t)(para + 1) * tam, p + (size_t)para * tam, (size_t)(de - para) * tam);
  memcpy(p + (size_t)para * tam, t, tam);
  free(t);
}
