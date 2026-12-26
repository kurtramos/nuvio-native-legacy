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
// A primeira linha de `s`, sem espaco nas pontas.
static const char *linha1(const char *s, size_t *k) {
  const char *f;
  s = s ? s : "";
  while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
  f = s;
  while (*f && *f != '\n') f++;
  while (f > s && (f[-1] == ' ' || f[-1] == '\t' || f[-1] == '\r')) f--;
  *k = (size_t)(f - s);
  return s;
}
static int mesmoTexto(const char *a, const char *b) {
  size_t ka, kb;
  const char *x = linha1(a, &ka), *y = linha1(b, &kb);
  return ka == kb && !strncmp(x, y, ka);
}
// O mesmo link visto pela pessoa: mesmo addon, nome, primeira linha e qualidade.
static int mesmoLink(const JgRef *a, const JgRef *b) {
  if (!strcmp(a->url, b->url)) return 1;
  if (!a->rotulo || !b->rotulo || a->ordemAddon != b->ordemAddon || a->altura != b->altura) return 0;
  if (strcmp(a->rotulo, b->rotulo) || !mesmoTexto(a->descricao, b->descricao)) return 0;
  // Sem texto nenhum nao se sabe se e o mesmo: so a URL decide.
  return a->rotulo[0] || (a->descricao && a->descricao[0]);
}
int jogos_links_ordem(JgRef *r, int n, int maxTotal, int maxAddon) {
  int k = 0;
  if (!r || n <= 0 || maxTotal <= 0) return 0;
  qsort(r, (size_t)n, sizeof *r, cmpRef);
  for (int i = 0; i < n && k < maxTotal; i++) {
    int dup = 0, doAddon = 0;
    if (!r[i].url || !r[i].url[0]) continue;
    for (int j = 0; j < k; j++) {
      if (!dup && mesmoLink(&r[j], &r[i])) dup = 1;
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

// --- link de outro esporte ou de evento encerrado ---------------------------
// Addons de esporte devolvem para QUALQUER jogo os feeds genericos deles
// ("Kaizu | Soccer PPV 36 · NL · Next", "... · Ended · Feed 1") — no painel de
// um jogo da NBA isso era metade da lista. So nomes de esporte e de liga grande,
// sem as siglas curtas da tabela de cima que tambem sao nome de time ("racing",
// "copa", "t20"...): aqui um falso positivo empurra um link bom para o fim.
static const char *const O_FUTEBOL[] = { "soccer", "futbol", "futebol", "football", "calcio", "premier league",
                                         "la liga", "laliga", "bundesliga", "serie a", "ligue 1",
                                         "champions league", "mls", "epl", NULL };
static const char *const O_AMERICANO[] = { "nfl", "ncaaf", "american football", "college football", NULL };
static const char *const O_BASQUETE[] = { "nba", "wnba", "ncaab", "basketball", "baloncesto", "basquete",
                                          "basketbol", "euroleague", NULL };
static const char *const O_HOQUEI[] = { "nhl", "hockey", NULL };
static const char *const O_BEISEBOL[] = { "mlb", "baseball", NULL };
static const char *const O_TENIS[] = { "tennis", "atp", "wta", NULL };
static const char *const O_CRIQUETE[] = { "cricket", "ipl", NULL };
static const char *const O_LUTA[] = { "ufc", "mma", "boxing", "wwe", "wrestling", NULL };
static const char *const O_MOTOR[] = { "f1", "formula 1", "motogp", "nascar", "indycar", NULL };
static const struct { int esporte; const char *const *palavras; } OUTRO_ESP[] = {
  { JG_ESP_FUTEBOL, O_FUTEBOL }, { JG_ESP_AMERICANO, O_AMERICANO }, { JG_ESP_BASQUETE, O_BASQUETE },
  { JG_ESP_HOQUEI, O_HOQUEI }, { JG_ESP_BEISEBOL, O_BEISEBOL }, { JG_ESP_TENIS, O_TENIS },
  { JG_ESP_CRIQUETE, O_CRIQUETE }, { JG_ESP_LUTA, O_LUTA }, { JG_ESP_MOTOR, O_MOTOR },
};
// " palavra " dentro de `m` (ja normalizado e com espaco nas pontas).
static int temPalavra(const char *m, const char *w) {
  char p[48];
  snprintf(p, sizeof p, " %s ", w);
  return strstr(m, p) != NULL;
}
// --- link de OUTRO JOGO ------------------------------------------------------
// O "Leaf (Strong)" do Sports Streams devolveu, no jogo Hornets x 76ers, os
// feeds "Next | Knicks vs. Cavaliers" (TCL, 22/12/2026): o canal mostra o jogo
// seguinte. Um "A vs B" no texto em que NENHUM dos dois lados aparece no nome
// do jogo e de outro jogo. Conservador: cada lado julgado pela palavra colada
// no "vs" (e a anterior/seguinte); palavra curta (sigla "PHI", "Utd") ou de
// enfeite nao julga — na duvida o link fica onde estava.
static const char *const LADO_ENFEITE[] = { "next", "live", "feed", "the", "and", "game", "match", "full",
                                            "replay", "today", "tonight", "now", "nba", "nfl", "nhl", "mlb", NULL };
// Copia para `w` a palavra que termina em `fim` (exclusivo) dentro de `m`; devolve o comeco dela.
static const char *palavraAntes(const char *m, const char *fim, char *w, size_t n) {
  const char *ini = fim;
  size_t k;
  while (ini > m && ini[-1] != ' ') ini--;
  k = (size_t)(fim - ini);
  if (k >= n) k = n - 1;
  memcpy(w, ini, k); w[k] = 0;
  return ini;
}
static const char *palavraDepois(const char *ini, char *w, size_t n) {
  const char *fim = ini;
  size_t k;
  while (*fim && *fim != ' ') fim++;
  k = (size_t)(fim - ini);
  if (k >= n) k = n - 1;
  memcpy(w, ini, k); w[k] = 0;
  return fim;
}
static int ladoJulga(const char *w) {
  if (strlen(w) < 4) return 0;
  for (int i = 0; LADO_ENFEITE[i]; i++) if (!strcmp(w, LADO_ENFEITE[i])) return 0;
  return 1;
}
static int ladoNoJogo(const char *mj, const char *w) { return strlen(w) >= 4 && temPalavra(mj, w); }
static int outroJogo(const char *m, const char *mj) {
  const char *p = m;
  int errado = 0, certo = 0;
  while ((p = strstr(p, " vs ")) != NULL) {
    char l1[48] = "", l2[48] = "", r1[48] = "", r2[48] = "";
    const char *a = p, *d = p + 4;
    if (a > m + 1) { a = palavraAntes(m, a, l1, sizeof l1); if (a > m + 1) palavraAntes(m, a - 1, l2, sizeof l2); }
    if (*d) { d = palavraDepois(d, r1, sizeof r1); if (*d == ' ' && d[1]) palavraDepois(d + 1, r2, sizeof r2); }
    if (ladoNoJogo(mj, l1) || ladoNoJogo(mj, l2) || ladoNoJogo(mj, r1) || ladoNoJogo(mj, r2)) certo = 1;
    else if (ladoJulga(l1) && ladoJulga(r1)) errado = 1;
    p += 3;
  }
  return errado && !certo;
}
int jogos_link_outro(const char *texto, int esporte, const char *jogo) {
  char n[600], m[604], nj[200], mj[204];
  int proprio = 0, outro = 0;
  jogos_normalizar(texto ? texto : "", n, sizeof n);
  snprintf(m, sizeof m, " %s ", n);
  if (temPalavra(m, "ended")) return 1;
  jogos_normalizar(jogo ? jogo : "", nj, sizeof nj);
  snprintf(mj, sizeof mj, " %s ", nj);
  // Jogo sem "vs" no nome (um canal, um evento so) nao tem com o que comparar.
  if (strstr(mj, " vs ") && outroJogo(m, mj)) return 1;
  if (esporte <= JG_ESP_OUTRO || esporte >= JG_ESP_N) return 0;
  for (size_t i = 0; i < sizeof OUTRO_ESP / sizeof *OUTRO_ESP; i++)
    for (const char *const *w = OUTRO_ESP[i].palavras; *w; w++) {
      // O nome do proprio jogo nao conta ("Inter Miami MLS" num jogo da MLS).
      if (temPalavra(mj, *w) || !temPalavra(m, *w)) continue;
      // "Football" num jogo da NFL e o proprio esporte, nao futebol.
      if (esporte == JG_ESP_AMERICANO && !strcmp(*w, "football")) { proprio = 1; continue; }
      if (OUTRO_ESP[i].esporte == esporte) proprio = 1;
      else outro = 1;
    }
  return outro && !proprio;
}

// Linha de AVISO do addon, nao um link: "Tip: Use an external player",
// "Note: ...", "Info: ...". Vale o comeco do nome ou do texto (emoji e
// pontuacao da frente nao contam).
static int comecaAviso(const char *s) {
  static const char *const AVISO[] = { "tip", "tips", "note", "info", NULL };
  if (!s) return 0;
  while (*s && !((*s >= 'a' && *s <= 'z') || (*s >= 'A' && *s <= 'Z') || (*s >= '0' && *s <= '9'))) s++;
  for (int i = 0; AVISO[i]; i++) {
    size_t k = strlen(AVISO[i]), j = 0;
    const char *q;
    while (j < k && (s[j] >= 'A' && s[j] <= 'Z' ? s[j] + 32 : s[j]) == AVISO[i][j]) j++;
    if (j < k) continue;
    q = s + k;
    while (*q == ' ') q++;
    if (*q == ':') return 1;
  }
  return 0;
}
int jogos_link_aviso(const char *rotulo, const char *descricao) {
  return comecaAviso(rotulo) || comecaAviso(descricao);
}

// --- descricao do addon: liga e estado ------------------------------------
// "League: English Championship Category: FOOTBALL Status: LIVE" (Nuvio Live
// Sports) numa linha so, ou um rotulo por linha. A liga ficava com o resto
// colado ("English Championship Category: FOOTBALL Status: L", cortada nos 64
// bytes) e aparecia assim no destaque e nos cartoes.
static const char *const ROTULOS[] = { "league", "category", "status", "sport", NULL };
static int minusc(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
// Rotulo em `p` ("Status:", "status :"), so no comeco de palavra. Devolve o
// indice em ROTULOS e poe em *valor o comeco do valor; -1 se nao e rotulo.
static int rotuloEm(const char *ini, const char *p, const char **valor) {
  if (p > ini && p[-1] != ' ' && p[-1] != '\t' && p[-1] != '\n' && p[-1] != '|' && p[-1] != ',' &&
      p[-1] != ';' && p[-1] != '(' && (unsigned char)p[-1] != 0xB7) return -1;
  for (int i = 0; ROTULOS[i]; i++) {
    size_t k = strlen(ROTULOS[i]), j = 0;
    const char *q;
    while (j < k && minusc((unsigned char)p[j]) == ROTULOS[i][j]) j++;
    if (j < k) continue;
    q = p + k;
    while (*q == ' ') q++;
    if (*q != ':') continue;
    q++;
    while (*q == ' ' || *q == '\t') q++;
    *valor = q;
    return i;
  }
  return -1;
}
// Copia [p, p+k) sem espaco nem separador nas pontas (" · ", "-", "|", ",").
static void copiarLimpo(char *d, size_t n, const char *p, size_t k) {
  if (!n) return;
  for (;;) {
    if (k && (*p == ' ' || *p == '\t' || *p == '\r' || *p == '|' || *p == ',' || *p == '-')) { p++; k--; continue; }
    if (k >= 2 && (unsigned char)p[0] == 0xC2 && (unsigned char)p[1] == 0xB7) { p += 2; k -= 2; continue; }
    break;
  }
  for (;;) {
    if (k && (p[k - 1] == ' ' || p[k - 1] == '\t' || p[k - 1] == '\r' || p[k - 1] == '|' || p[k - 1] == ',' ||
              p[k - 1] == '-' || p[k - 1] == ';')) { k--; continue; }
    if (k >= 2 && (unsigned char)p[k - 2] == 0xC2 && (unsigned char)p[k - 1] == 0xB7) { k -= 2; continue; }
    break;
  }
  if (k >= n) {
    k = n - 1;
    while (k && ((unsigned char)p[k] & 0xC0) == 0x80) k--;
  }
  memcpy(d, p, k); d[k] = 0;
}
// O comeco de um rotulo cortado no fim ("English Championship Cat"): sai.
static void semRotuloCortado(char *s) {
  char *e = strrchr(s, ' ');
  size_t k;
  if (!e) return;
  k = strlen(e + 1);
  if (k < 3) return;
  for (int i = 1; ROTULOS[i]; i++) {   // "league" nao: "Premier League" e nome
    size_t j = 0;
    if (k > strlen(ROTULOS[i])) continue;
    while (j < k && minusc((unsigned char)e[1 + j]) == ROTULOS[i][j]) j++;
    if (j == k) { while (e > s && e[-1] == ' ') e--; *e = 0; return; }
  }
}
int jogos_liga_limpar(const char *texto, char *liga, size_t nl, char *status, size_t ns) {
  const char *s = texto ? texto : "", *p, *prefIni = NULL, *prefFim = NULL;
  int rotulos = 0, temLiga = 0;
  if (nl) liga[0] = 0;
  if (ns) status[0] = 0;
  for (p = s; *p; p++) {
    const char *v, *f;
    int r = rotuloEm(s, p, &v);
    if (r < 0) continue;
    // O valor vai ate o proximo rotulo ou o fim da linha.
    for (f = v; *f && *f != '\n'; f++) { const char *w; if (rotuloEm(s, f, &w) >= 0) break; }
    if (!rotulos) {
      // O texto sem rotulo antes do primeiro, na mesma linha: a liga sem "League:".
      const char *l = p;
      while (l > s && l[-1] != '\n') l--;
      prefIni = l; prefFim = p;
    }
    rotulos++;
    if (r == 0 && !temLiga && nl) { copiarLimpo(liga, nl, v, (size_t)(f - v)); temLiga = liga[0] != 0; }
    else if (r == 2 && ns && !status[0]) copiarLimpo(status, ns, v, (size_t)(f - v));
    p = f - 1;
  }
  if (!temLiga && nl) {
    if (rotulos && prefIni) copiarLimpo(liga, nl, prefIni, (size_t)(prefFim - prefIni));
    else if (!rotulos && !strchr(s, '\n')) copiarLimpo(liga, nl, s, strlen(s));
  }
  if (nl) semRotuloCortado(liga);
  return rotulos;
}

// Comeca com `w` (sem caixa), como palavra inteira ou prefixo de numero.
static const char *comeca(const char *s, const char *w) {
  size_t k = strlen(w), i = 0;
  while (i < k && minusc((unsigned char)s[i]) == w[i]) i++;
  if (i < k) return NULL;
  if ((s[k] >= 'a' && s[k] <= 'z') || (s[k] >= 'A' && s[k] <= 'Z')) return NULL;
  return s + k;
}
static int statusCru(const char *st, char *chip, size_t n) {
  static const char *const VIVO[] = { "live", "in progress", "in play", "inplay", "playing", "started",
                                      "1st half", "2nd half", "first half", "second half", "half time",
                                      "halftime", "ht", "overtime", "ot", "q1", "q2", "q3", "q4", "p1", "p2",
                                      "p3", "et", "extra time", "penalties", NULL };
  static const char *const INICIO[] = { "kickoff", "kick off", "kick-off", "starts", "starting", "upcoming",
                                        "scheduled", "not started", "pre-match", "prematch", "soon", NULL };
  static const char *const FIM[] = { "ft", "full time", "fulltime", "finished", "ended", "final", "aet",
                                     "after extra time", "completed", "result", NULL };
  const char *s = st ? st : "", *r;
  size_t k;
  if (n) chip[0] = 0;
  while (*s == ' ') s++;
  k = strlen(s);
  if (!k) return JG_ST_NADA;
  // "L", "LI", "LIV": o "LIVE" cortado no fim do texto.
  if (k < 4) {
    size_t i = 0;
    while (i < k && minusc((unsigned char)s[i]) == "live"[i]) i++;
    if (i == k && (k > 1 || minusc((unsigned char)s[0]) == 'l')) return JG_ST_VIVO;
  }
  if ((r = comeca(s, "live"))) {
    while (*r == ' ' || *r == ':' || *r == '-' || *r == '|' || *r == '(') r++;
    if ((unsigned char)r[0] == 0xC2 && (unsigned char)r[1] == 0xB7) { r += 2; while (*r == ' ') r++; }
    if (n) copiarLimpo(chip, n, r, strlen(r));
    { size_t c = n ? strlen(chip) : 0;
      if (c && chip[c - 1] == ')') chip[c - 1] = 0; }
    if (n && !strcmp(chip, "now")) chip[0] = 0;
    if (n && (!strncmp(chip, "NOW", 3) || !strncmp(chip, "Now", 3))) chip[0] = 0;
    return JG_ST_VIVO;
  }
  // "67'", "90+2'": o minuto do jogo.
  if (s[0] >= '0' && s[0] <= '9') {
    const char *q = s;
    while ((*q >= '0' && *q <= '9') || *q == '+') q++;
    if (*q == '\'' || (*q == 'm' && (q[1] == 0 || q[1] == ' ')) || ((unsigned char)q[0] == 0xE2 && (unsigned char)q[1] == 0x80 && (unsigned char)q[2] == 0xB2)) {
      if (n) copiarLimpo(chip, n, s, k);
      return JG_ST_VIVO;
    }
  }
  for (int i = 0; VIVO[i]; i++)
    if (comeca(s, VIVO[i])) { if (n) copiarLimpo(chip, n, s, k); return JG_ST_VIVO; }
  for (int i = 0; FIM[i]; i++)
    if (comeca(s, FIM[i])) return JG_ST_FIM;
  for (int i = 0; INICIO[i]; i++)
    if ((r = comeca(s, INICIO[i]))) {
      while (*r == ' ' || *r == ':' || *r == '-') r++;
      if (!strncmp(r, "at ", 3) || !strncmp(r, "At ", 3)) r += 3;
      if (n) copiarLimpo(chip, n, r, strlen(r));
      return JG_ST_INICIO;
    }
  return JG_ST_NADA;
}

int jogos_status(const char *st, char *chip, size_t n) {
  int t = statusCru(st, chip, n), letra = 0;
  // "Kickoff..." (o addon cortou): sem letra nem numero, o chip fica vazio.
  for (size_t i = 0; n && chip[i]; i++)
    if ((chip[i] >= '0' && chip[i] <= '9') || (chip[i] >= 'a' && chip[i] <= 'z') ||
        (chip[i] >= 'A' && chip[i] <= 'Z') || ((unsigned char)chip[i] >= 0xC3 && (unsigned char)chip[i] != 0xE2)) letra = 1;
  if (n && !letra) chip[0] = 0;
  return t;
}

// --- escudo de iniciais ----------------------------------------------------
static const char *const SEM_INICIAL[] = { "fc", "cf", "sc", "afc", "bc", "sk", "kk", "ac", "cd", "ud",
                                           "the", "de", "of", "w", "women", "womens", NULL };
void jogos_iniciais(const char *time, char *out, size_t n) {
  char norm[200];
  const char *w[8];
  size_t kw[8];
  int nw = 0;
  size_t k = 0;
  if (!n) return;
  jogos_normalizar(time, norm, sizeof norm);
  for (const char *p = norm; *p && nw < 8;) {
    const char *f = strchr(p, ' ');
    size_t m = f ? (size_t)(f - p) : strlen(p);
    int pula = 0;
    for (int i = 0; SEM_INICIAL[i] && !pula; i++) pula = strlen(SEM_INICIAL[i]) == m && !strncmp(SEM_INICIAL[i], p, m);
    if (!pula) { w[nw] = p; kw[nw] = m; nw++; }
    p += m; while (*p == ' ') p++;
  }
  if (!nw && norm[0]) { w[0] = norm; kw[0] = strcspn(norm, " "); nw = 1; }
  if (nw >= 3) {
    for (int i = 0; i < 3 && k + 1 < n; i++) out[k++] = w[i][0];
  } else if (nw >= 1) {
    for (size_t i = 0; i < kw[0] && i < 3 && k + 1 < n; i++) out[k++] = w[0][i];
    if (kw[0] < 3 && nw == 2 && k + 1 < n) out[k++] = w[1][0];
  }
  if (!k && n > 1) out[k++] = '?';
  out[k] = 0;
  for (size_t i = 0; i < k; i++) if (out[i] >= 'a' && out[i] <= 'z') out[i] = (char)(out[i] - 32);
}
unsigned jogos_hash_nome(const char *nome) {
  char norm[200];
  unsigned h = 2166136261u;
  jogos_normalizar(nome, norm, sizeof norm);
  for (const char *p = norm; *p; p++) { h ^= (unsigned char)*p; h *= 16777619u; }
  return h;
}
