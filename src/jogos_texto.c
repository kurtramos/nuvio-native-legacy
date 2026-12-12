// Ver jogos.h: a parte pura (texto, confronto, hora), sem rede nem catalogo.
#include "jogos.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- texto ---------------------------------------------------------------
// U+00C0..U+00FF (segundo byte apos 0xC3) e U+0100..U+017F (apos 0xC4/0xC5):
// a letra sem acento, ou espaco. Gerada do Unicode (NFKD) com Æ, Ø, ß, Ł...
// acertados a mao.
static const char LAT1[] = "aaaaaaaceeeeiiiidnooooo ouuuuytsaaaaaaaceeeeiiiidnooooo ouuuuyty";
static const char LATA[] = "aaaaaaccccccccddddeeeeeeeeeegggggggghhhhiiiiiiiiiiiijjkkklllllll"
                           "lllnnnnnnnnnoooooooorrrrrrssssssssttttttuuuuuuuuuuuuwwyyyzzzzzzs";

void jogos_normalizar(const char *s, char *dst, size_t n) {
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  size_t k = 0;
  int espaco = 1;
  if (!n) return;
  while (*p && k + 1 < n) {
    char c = ' ';
    if (*p < 0x80) {
      unsigned char x = *p++;
      if (x >= 'A' && x <= 'Z') c = (char)(x - 'A' + 'a');
      else if ((x >= 'a' && x <= 'z') || (x >= '0' && x <= '9')) c = (char)x;
    } else if ((*p == 0xC3 || *p == 0xC4 || *p == 0xC5) && p[1] >= 0x80 && p[1] <= 0xBF) {
      int i = p[1] - 0x80;
      c = *p == 0xC3 ? LAT1[i] : LATA[(*p == 0xC5 ? 64 : 0) + i];
      p += 2;
    } else {
      p++;
      while ((*p & 0xC0) == 0x80) p++;   // emoji e o resto: separador
    }
    if (c == ' ') { if (!espaco) { dst[k++] = ' '; espaco = 1; } }
    else { dst[k++] = c; espaco = 0; }
  }
  while (k && dst[k - 1] == ' ') k--;
  dst[k] = 0;
}

int jogos_eh_canal(const char *t) {
  const unsigned char *p = (const unsigned char *)(t ? t : "");
  int k = 0;
  while (*p == ' ') p++;
  if (p[0] == 0xF0 && p[1] == 0x9F && p[2] == 0x93 && p[3] == 0xBA) return 1;   // 📺
  if (*p == '(') {                                     // "(4K) : SKY SPORTS"
    const unsigned char *f = (const unsigned char *)strchr((const char *)p, ')');
    if (!f || f - p > 8) return 0;
    p = f + 1;
  } else {                                             // "CA : TSN 1"
    while (p[k] >= 'A' && p[k] <= 'Z') k++;
    if (k < 2 || k > 3) return 0;
    p += k;
  }
  while (*p == ' ') p++;
  return *p == ':';
}

// Palavras que nao identificam um time sozinhas: genericas do esporte e
// pedacos de nome de cidade que varios times dividem ("New York", "Los
// Angeles"). Sem isto, Lakers x Knicks e Kings x Rangers virariam um jogo so.
static const char *const PARADAS[] = {
  "the", "and", "live", "cricket", "football", "basketball", "basket", "basketbol",
  "baloncesto", "hockey", "club", "team", "new", "york", "los", "angeles", "san",
  "state", "city", "united", "real", "saint", "north", "south", "west", "east",
  "university", "college", "athletic", "sporting", "afc", "bc", "fc", "sc", "cf", "sk", "kk",
  NULL
};
static int parada(const char *w, size_t k) {
  for (int i = 0; PARADAS[i]; i++) if (strlen(PARADAS[i]) == k && !strncmp(PARADAS[i], w, k)) return 1;
  return 0;
}
static int feminina(const char *w, size_t k) {
  return (k == 1 && *w == 'w') || (k == 5 && !strncmp(w, "women", 5)) ||
         (k == 6 && !strncmp(w, "womens", 6)) || (k == 6 && !strncmp(w, "ladies", 6));
}
// Palavras significativas de um lado; sem nenhuma, valem todas (NYCFC).
static int temSignificativa(const char *lado, int todas) {
  for (const char *p = lado; *p;) {
    const char *f = strchr(p, ' ');
    size_t k = f ? (size_t)(f - p) : strlen(p);
    if (!feminina(p, k) && (todas ? k >= 2 : (k >= 3 && !parada(p, k)))) return 1;
    p += k; while (*p == ' ') p++;
  }
  return 0;
}
static int divide(const char *x, const char *y) {
  int tx = !temSignificativa(x, 0), ty = !temSignificativa(y, 0);
  for (const char *p = x; *p;) {
    const char *f = strchr(p, ' ');
    size_t k = f ? (size_t)(f - p) : strlen(p);
    if (!feminina(p, k) && (tx ? k >= 2 : (k >= 3 && !parada(p, k)))) {
      for (const char *q = y; *q;) {
        const char *g = strchr(q, ' ');
        size_t m = g ? (size_t)(g - q) : strlen(q);
        if (m == k && !strncmp(p, q, k) && (ty || !parada(q, m))) return 1;
        q += m; while (*q == ' ') q++;
      }
    }
    p += k; while (*p == ' ') p++;
  }
  return 0;
}
static int ehFeminino(const char *lado) {
  for (const char *p = lado; *p;) {
    const char *f = strchr(p, ' ');
    size_t k = f ? (size_t)(f - p) : strlen(p);
    if (feminina(p, k)) return 1;
    p += k; while (*p == ' ') p++;
  }
  return 0;
}
static int ladoIgual(const char *x, const char *y) {
  return ehFeminino(x) == ehFeminino(y) && divide(x, y);
}
int jogos_mesmo(const char *a1, const char *b1, const char *a2, const char *b2) {
  return (ladoIgual(a1, a2) && ladoIgual(b1, b2)) || (ladoIgual(a1, b2) && ladoIgual(b1, a2));
}

// Acha " vs " / " v " como palavra no texto normalizado.
static const char *separador(const char *n, size_t *tam) {
  const char *p;
  if ((p = strstr(n, " vs "))) { *tam = 4; return p; }
  if ((p = strstr(n, " v "))) { *tam = 3; return p; }
  return NULL;
}

int jogos_lados(const char *titulo, char *a, char *b, size_t n) {
  char cru[512], norm[512];
  size_t k = 0, tam = 0;
  int prof = 0;
  const char *s = titulo ? titulo : "", *vs;
  a[0] = b[0] = 0;
  // Sem parenteses ("(1st T20I)", "(4K)") e com '@' virando " vs ".
  for (; *s && k + 5 < sizeof cru; s++) {
    if (*s == '(') { prof++; continue; }
    if (*s == ')') { if (prof) prof--; continue; }
    if (prof) continue;
    if (*s == '@') { memcpy(cru + k, " vs ", 4); k += 4; continue; }
    cru[k++] = *s;
  }
  cru[k] = 0;
  // " - Day 2" e afins: corta no primeiro " - " (ou " – ") DEPOIS do "vs".
  { char *v = NULL;
    for (char *p = cru; *p; p++)
      if ((p[0] == 'v' || p[0] == 'V') && (p[1] == 's' || p[1] == 'S') &&
          (p == cru || p[-1] == ' ') && (p[2] == ' ' || p[2] == '.')) { v = p; break; }
    if (v) {
      char *d = strstr(v, " - "), *e = strstr(v, " \xe2\x80\x93 ");
      if (e && (!d || e < d)) d = e;
      if (d) *d = 0;
    } }
  { char tmp[500];
    const char *p = tmp;
    jogos_normalizar(cru, tmp, sizeof tmp);
    while (!strncmp(p, "live ", 5)) p += 5;
    snprintf(norm, sizeof norm, " %s ", p); }   // espaco nas pontas: " vs " casa no fim
  vs = separador(norm, &tam);
  if (!vs || vs == norm) return 0;
  { size_t ka = (size_t)(vs - norm) - 1, kb;
    const char *ib = vs + tam;
    if (ka >= n) ka = n - 1;
    memcpy(a, norm + 1, ka); a[ka] = 0;
    kb = strlen(ib);
    while (kb && ib[kb - 1] == ' ') kb--;
    if (kb >= n) kb = n - 1;
    memcpy(b, ib, kb); b[kb] = 0; }
  if (!temSignificativa(a, 1) || !temSignificativa(b, 1)) { a[0] = b[0] = 0; return 0; }
  return 1;
}

// Dias desde 1970-01-01 (algoritmo de Howard Hinnant): sem timegm, que falta
// em parte dos alvos.
static long diasCivis(int y, int m, int d) {
  y -= m <= 2;
  long era = (y >= 0 ? y : y - 399) / 400;
  unsigned yoe = (unsigned)(y - era * 400);
  unsigned doy = (unsigned)((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1);
  unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + (long)doe - 719468;
}
time_t jogos_hora_utc(const char *s) {
  static const char *const MES[] = { "jan", "feb", "mar", "apr", "may", "jun",
                                     "jul", "aug", "sep", "oct", "nov", "dec" };
  int d = 0, y = 0, h = -1, mi = -1, m = -1;
  char mes[8] = "";
  const char *c;
  if (!s || sscanf(s, "%d %3s %d", &d, mes, &y) != 3) return 0;
  for (int i = 0; i < 12; i++) {
    char l[4] = { (char)(mes[0] | 32), (char)(mes[1] | 32), (char)(mes[2] | 32), 0 };
    if (!strcmp(l, MES[i])) { m = i + 1; break; }
  }
  c = strchr(s, ':');
  if (c && c - s >= 2 && c[-2] >= '0' && c[-2] <= '9' && c[-1] >= '0' && c[-1] <= '9') {
    h = (c[-2] - '0') * 10 + (c[-1] - '0');
    if (c[1] >= '0' && c[1] <= '9' && c[2] >= '0' && c[2] <= '9') mi = (c[1] - '0') * 10 + (c[2] - '0');
  }
  if (m < 0 || d < 1 || d > 31 || y < 2000 || h < 0 || h > 23 || mi < 0 || mi > 59) return 0;
  return (time_t)(diasCivis(y, m, d) * 86400L + h * 3600L + mi * 60L);
}


// --- links ---------------------------------------------------------------
static int cmpRef(const void *x, const void *y) {
  const JgRef *a = x, *b = y;
  if (a->ordemAddon != b->ordemAddon) return a->ordemAddon < b->ordemAddon ? -1 : 1;
  if (a->entrada != b->entrada) return a->entrada < b->entrada ? -1 : 1;
  return a->pos < b->pos ? -1 : a->pos > b->pos;
}
int jogos_links_ordem(JgRef *r, int n, int maxTotal, int maxAddon) {
  int k = 0;
  if (!r || n <= 0 || maxTotal <= 0) return 0;
  qsort(r, (size_t)n, sizeof *r, cmpRef);
  for (int i = 0; i < n && k < maxTotal; i++) {
    int dup = 0, doAddon = 0;
    if (!r[i].url || !r[i].url[0]) continue;
    for (int j = 0; j < k; j++) {
      if (!strcmp(r[j].url, r[i].url)) dup = 1;
      if (r[j].ordemAddon == r[i].ordemAddon) doAddon++;
    }
    if (dup || (maxAddon > 0 && doAddon >= maxAddon)) continue;
    r[k++] = r[i];
  }
  return k;
}

// strstr sem caixa, so ASCII (as palavras procuradas sao ASCII).
static int contemSemCaixa(const char *t, const char *w) {
  size_t k = strlen(w);
  for (; *t; t++) {
    size_t i = 0;
    while (i < k && t[i] && (t[i] >= 'A' && t[i] <= 'Z' ? t[i] + 32 : t[i]) == w[i]) i++;
    if (i == k) return 1;
  }
  return 0;
}
int jogos_nao_e_link(const char *texto) {
  static const char *const DOACAO[] = { "support us", "donat", "ko-fi", "kofi", "patreon",
                                        "buy me a coffee", NULL };
  if (!texto) return 0;
  for (int i = 0; DOACAO[i]; i++) if (contemSemCaixa(texto, DOACAO[i])) return 1;
  return 0;
}

// Acrescenta `p` (k bytes) a `d` com " · " antes, sem cortar letra UTF-8 ao
// meio quando nao cabe inteiro.
static void juntar(char *d, size_t n, const char *p, size_t k) {
  size_t l = strlen(d);
  if (!k || !n) return;
  if (l) {
    if (l + 4 >= n) return;
    memcpy(d + l, " \xc2\xb7 ", 4); l += 4; d[l] = 0;
  }
  if (l + k >= n) {
    k = n - 1 - l;
    while (k && ((unsigned char)p[k] & 0xC0) == 0x80) k--;
  }
  memcpy(d + l, p, k); d[l + k] = 0;
}

typedef struct { const char *p; size_t k; } Pedaco;
// As linhas de `s`, sem espaco nas pontas, sem vazias, sem o nome do addon e
// sem as que ja vieram. Devolve quantas acrescentou a `v`.
static int pedacos(const char *s, const char *addon, Pedaco *v, int n, int max) {
  int novos = 0;
  size_t ka = addon ? strlen(addon) : 0;
  while (s && *s && n < max) {
    const char *f = s;
    size_t k;
    int repetido = 0;
    while (*f && *f != '\n') f++;
    k = (size_t)(f - s);
    while (k && (*s == ' ' || *s == '\t' || *s == '\r')) { s++; k--; }
    while (k && (s[k - 1] == ' ' || s[k - 1] == '\t' || s[k - 1] == '\r')) k--;
    if (k && !(k == ka && !strncmp(s, addon, k))) {
      for (int i = 0; i < n && !repetido; i++) repetido = v[i].k == k && !strncmp(v[i].p, s, k);
      if (!repetido) { v[n].p = s; v[n].k = k; n++; novos++; }
    }
    s = *f ? f + 1 : f;
  }
  return novos;
}
void jogos_link_texto(const char *rotulo, const char *descricao, const char *addon,
                      char *l1, size_t n1, char *l2, size_t n2) {
  Pedaco v[24];
  int nr, nd, i = 0;
  if (n1) l1[0] = 0;
  if (n2) l2[0] = 0;
  nr = pedacos(rotulo, addon, v, 0, 12);
  nd = pedacos(descricao, addon, v, nr, 24);
  // Linha 1: o name inteiro e a primeira linha do title/description.
  for (; i < nr; i++) juntar(l1, n1, v[i].p, v[i].k);
  if (nd) { juntar(l1, n1, v[i].p, v[i].k); i++; }
  for (; i < nr + nd; i++) juntar(l2, n2, v[i].p, v[i].k);
  if (n1 && !l1[0] && addon) juntar(l1, n1, addon, strlen(addon));
}

// --- esporte -------------------------------------------------------------
// Palavras inteiras no texto normalizado. A ordem importa: luta antes de tudo
// ("UFC Fight Night") e futebol americano antes de "football".
static const char *const W_LUTA[] = { "ufc", "mma", "boxing", "boxe", "boxeo", "fight", "fights", "fighting",
                                      "wwe", "aew", "wrestling", "bellator", "pfl", "one championship", NULL };
static const char *const W_MOTOR[] = { "f1", "formula 1", "formula one", "motogp", "nascar", "indycar",
                                       "motorsport", "motorsports", "racing", "grand prix", "rally", NULL };
static const char *const W_AMERICANO[] = { "american football", "nfl", "ncaaf", "college football", "cfl", NULL };
static const char *const W_BASQUETE[] = { "basketball", "basket", "basketbol", "baloncesto", "basquete", "nba",
                                          "wnba", "ncaab", "euroleague", "pba", "nbl", NULL };
static const char *const W_HOQUEI[] = { "hockey", "nhl", "khl", "ahl", NULL };
static const char *const W_BEISEBOL[] = { "baseball", "mlb", "npb", "kbo", NULL };
static const char *const W_TENIS[] = { "tennis", "atp", "wta", "wimbledon", "roland garros", NULL };
static const char *const W_CRIQUETE[] = { "cricket", "ipl", "t20", "t20i", "odi", "bbl", NULL };
static const char *const W_FUTEBOL[] = { "football", "soccer", "futbol", "futebol", "premier league", "la liga",
                                         "laliga", "serie a", "bundesliga", "ligue 1", "champions league",
                                         "europa league", "conference league", "uefa", "fifa", "mls", "epl",
                                         "eredivisie", "liga mx", "efl", "fa cup", "copa", NULL };
static const struct { int esporte; const char *const *palavras; } ESPORTES[] = {
  { JG_ESP_LUTA, W_LUTA }, { JG_ESP_MOTOR, W_MOTOR }, { JG_ESP_AMERICANO, W_AMERICANO },
  { JG_ESP_BASQUETE, W_BASQUETE }, { JG_ESP_HOQUEI, W_HOQUEI }, { JG_ESP_BEISEBOL, W_BEISEBOL },
  { JG_ESP_TENIS, W_TENIS }, { JG_ESP_CRIQUETE, W_CRIQUETE }, { JG_ESP_FUTEBOL, W_FUTEBOL },
};
int jogos_esporte(const char *texto) {
  char n[600], m[604];
  jogos_normalizar(texto, n, sizeof n);
  snprintf(m, sizeof m, " %s ", n);
  for (size_t i = 0; i < sizeof ESPORTES / sizeof *ESPORTES; i++)
    for (const char *const *w = ESPORTES[i].palavras; *w; w++) {
      char p[40];
      snprintf(p, sizeof p, " %s ", *w);
      if (strstr(m, p)) return ESPORTES[i].esporte;
    }
  return JG_ESP_OUTRO;
}
