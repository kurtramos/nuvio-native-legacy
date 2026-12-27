// A parte pura da letra da LegacyMusic (ver lmletra.h): limpar o titulo do
// YouTube, ler o LRC, escolher o resultado do LRCLIB. Sem rede, sem GL:
// testada em tests/lmletra.c.
#include "lmletra.h"
#include "js.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char minus(char c) { return c >= 'A' && c <= 'Z' ? (char)(c - 'A' + 'a') : c; }
static int ehAlnum(unsigned char c) { return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c >= 0x80; }

// `agulha` (minuscula) em s[0..n), sem diferenca de caixa ASCII.
static const char *achaSemCaixa(const char *s, size_t n, const char *agulha) {
  size_t k = strlen(agulha);
  if (!k || k > n) return NULL;
  for (size_t i = 0; i + k <= n; i++) {
    size_t j = 0;
    while (j < k && minus(s[i + j]) == agulha[j]) j++;
    if (j == k) return s + i;
  }
  return NULL;
}

// Espacos das pontas e repetidos saem; sobra de separador no fim tambem.
static void aparar(char *s) {
  char *r = s, *w = s;
  int espaco = 0;
  while (*r == ' ' || *r == '\t' || *r == '-' || *r == '|' || *r == ':' || *r == ',') r++;
  for (; *r; r++) {
    if (*r == ' ' || *r == '\t') { espaco = 1; continue; }
    if (espaco && w != s) *w++ = ' ';
    espaco = 0;
    *w++ = *r;
  }
  *w = 0;
  while (w > s && (w[-1] == ' ' || w[-1] == '-' || w[-1] == '|' || w[-1] == ':' || w[-1] == ',')) *--w = 0;
}

// O que vai entre parenteses/colchetes e e ruido do YouTube, nao do titulo.
static int ehRuido(const char *s, size_t n) {
  static const char *const TRECHOS[] = {
    "official", "oficial", "video", "v\xc3\xad" "deo", "audio", "\xc3\xa1udio", "lyric", "letra", "visuali",
    "remaster", "explicit", "feat", "color coded", "karaoke", "prod.", "sped up", "slowed", NULL };
  static const char *const PALAVRAS[] = { "mv", "m/v", "hd", "hq", "4k", "ft", "with", "live", "clip", "videoclip", NULL };
  for (int i = 0; TRECHOS[i]; i++) if (achaSemCaixa(s, n, TRECHOS[i])) return 1;
  for (size_t i = 0; i < n;) {
    char w[16];
    size_t k = 0;
    while (i < n && !ehAlnum((unsigned char)s[i]) && s[i] != '/') i++;
    while (i < n && (ehAlnum((unsigned char)s[i]) || s[i] == '/')) { if (k + 1 < sizeof w) w[k++] = minus(s[i]); i++; }
    w[k] = 0;
    if (!k) continue;
    for (int j = 0; PALAVRAS[j]; j++) if (!strcmp(w, PALAVRAS[j])) return 1;
  }
  return 0;
}

// Tira os ( ), [ ] e 【 】 de ruido, com o espaco da frente.
static void tirarColchetes(char *s) {
  char *p = s;
  while (*p) {
    const char *fecha = NULL;
    size_t nAbre = 1, nFecha = 1;
    if (*p == '(') fecha = ")";
    else if (*p == '[') fecha = "]";
    else if (!strncmp(p, "\xe3\x80\x90", 3)) { fecha = "\xe3\x80\x91"; nAbre = nFecha = 3; }
    if (fecha) {
      char *f = strstr(p + nAbre, fecha);
      if (f && ehRuido(p + nAbre, (size_t)(f - p - (ptrdiff_t)nAbre))) {
        char *ini = p;
        while (ini > s && ini[-1] == ' ') ini--;
        memmove(ini, f + nFecha, strlen(f + nFecha) + 1);
        p = ini;
        continue;
      }
    }
    p++;
  }
}

// Corta em " ft. ", " feat. ", " featuring " (e sem o ponto): o convidado nao
// faz parte do titulo nem do artista principal para a busca.
static void cortarConvidado(char *s) {
  static const char *const M[] = { " featuring ", " feat. ", " feat ", " ft. ", " ft ", NULL };
  size_t n = strlen(s);
  const char *corte = NULL;
  for (int i = 0; M[i]; i++) {
    const char *a = achaSemCaixa(s, n, M[i]);
    if (a && (!corte || a < corte)) corte = a;
  }
  if (corte) s[corte - s] = 0;
}

static char *achaTraco(char *s, size_t *tam) {
  static const char *const T[] = { " - ", " \xe2\x80\x93 ", " \xe2\x80\x94 ", NULL };
  char *melhor = NULL;
  for (int i = 0; T[i]; i++) {
    char *a = strstr(s, T[i]);
    if (a && (!melhor || a < melhor)) { melhor = a; *tam = strlen(T[i]); }
  }
  return melhor;
}

// "Musica - Remastered 2011", "- Live at...", "- Radio Edit": versao, nao artista.
static int ehVersao(const char *s) {
  static const char *const V[] = { "remaster", "live", "ao vivo", "en vivo", "mono", "stereo", "radio edit",
                                   "single version", "album version", "edit", "mix", NULL };
  size_t n = strlen(s);
  for (int i = 0; V[i]; i++) if (achaSemCaixa(s, n, V[i])) return 1;
  return 0;
}

// Ruido solto no fim ("... M/V", "... Official Video"), sem parenteses.
static void tirarRabo(char *s) {
  static const char *const R[] = { " official music video", " official video", " official audio", " lyric video",
                                   " lyrics", " m/v", " mv", NULL };
  for (int i = 0; R[i]; i++) {
    size_t n = strlen(s), k = strlen(R[i]);
    if (n > k && achaSemCaixa(s + n - k, k, R[i])) { s[n - k] = 0; i = -1; }
  }
}

static void tirarAspas(char *s) {
  size_t n = strlen(s);
  if (n >= 2 && ((s[0] == '"' && s[n - 1] == '"') || (s[0] == '\'' && s[n - 1] == '\''))) {
    memmove(s, s + 1, n - 2); s[n - 2] = 0; return;
  }
  if (n >= 6 && !strncmp(s, "\xe2\x80\x9c", 3) && !strcmp(s + n - 3, "\xe2\x80\x9d")) {
    memmove(s, s + 3, n - 6); s[n - 6] = 0;
  }
}

void lmletra_limpar(const char *titulo, const char *canal, char *tit, size_t nTit, char *art, size_t nArt) {
  char t[400], a[200], *x;
  size_t k = 0;
  int topico = 0;
  if (!tit || !nTit || !art || !nArt) return;
  snprintf(t, sizeof t, "%s", titulo ? titulo : "");
  snprintf(a, sizeof a, "%s", canal ? canal : "");
  // O artista pelo canal: "Artista - Topic" (o canal automatico do YouTube
  // Music), "ArtistaVEVO", "Artista Official".
  if ((x = strstr(a, " - Topic")) && !x[8]) { *x = 0; topico = 1; }
  k = strlen(a);
  if (k > 4 && !strcmp(a + k - 4, "VEVO")) a[k - 4] = 0;
  k = strlen(a);
  if (k > 9 && achaSemCaixa(a + k - 9, 9, " official")) a[k - 9] = 0;
  tirarColchetes(t);
  if ((x = strstr(t, " | "))) *x = 0;
  if ((x = strstr(t, " // "))) *x = 0;
  // "Artista - Musica": o comum nos canais que nao sao o Topic.
  if ((x = achaTraco(t, &k))) {
    if (ehVersao(x + k)) *x = 0;
    else if (!topico) {
      *x = 0;
      snprintf(a, sizeof a, "%s", t);
      memmove(t, x + k, strlen(x + k) + 1);
      if ((x = achaTraco(t, &k)) && ehVersao(x + k)) *x = 0;
    }
  }
  cortarConvidado(t);
  cortarConvidado(a);
  aparar(t); aparar(a);
  tirarRabo(t);
  aparar(t);
  tirarAspas(t);
  aparar(t);
  if (!t[0]) { snprintf(t, sizeof t, "%s", titulo ? titulo : ""); aparar(t); }
  snprintf(tit, nTit, "%s", t);
  snprintf(art, nArt, "%s", a);
}

// --- LRC ----------------------------------------------------------------------
// "[mm:ss]", "[mm:ss.x]", "[mm:ss.xx]", "[mm:ss.xxx]", "[mm:ss:xx]": o tempo em
// ms e o fim do ']' em *fim. -1 quando nao e tempo (etiqueta ou lixo).
static int lerTempo(const char *p, const char **fim) {
  int mm = 0, ss = 0, fr = 0, nd = 0, nf = 0;
  if (*p != '[' && *p != '<') return -1;
  p++;
  while (*p >= '0' && *p <= '9' && nd < 3) { mm = mm * 10 + (*p - '0'); p++; nd++; }
  if (!nd || *p != ':') return -1;
  p++;
  if (!(p[0] >= '0' && p[0] <= '9' && p[1] >= '0' && p[1] <= '9')) return -1;
  ss = (p[0] - '0') * 10 + (p[1] - '0');
  p += 2;
  if (ss > 59) return -1;
  if (*p == '.' || *p == ':') {
    p++;
    while (*p >= '0' && *p <= '9' && nf < 3) { fr = fr * 10 + (*p - '0'); p++; nf++; }
    if (!nf) return -1;
    while (*p >= '0' && *p <= '9') p++;   // mais casas: ignoradas
    if (nf == 1) fr *= 100;
    else if (nf == 2) fr *= 10;
  }
  if (*p != ']' && *p != '>') return -1;
  *fim = p + 1;
  return (mm * 60 + ss) * 1000 + fr;
}

static void ordenar(LmLinha *l, int n) {   // insercao, estavel (a ordem do arquivo no empate)
  for (int i = 1; i < n; i++) {
    LmLinha x = l[i];
    int j = i - 1;
    while (j >= 0 && l[j].ms > x.ms) { l[j + 1] = l[j]; j--; }
    l[j + 1] = x;
  }
}

int lmletra_lrc_palavras(const char *lrc, LmLinha *out, int max, char *txt, size_t nTxt,
                         LmPalavra *pals, int maxPals, int *nPals) {
  int n = 0, np = 0;
  size_t usado = 0;
  const char *p = lrc;
  if (nPals) *nPals = 0;
  if (!lrc || !out || max <= 0 || !txt || !nTxt) return 0;
  while (*p && n < max) {
    const char *fimL = strchr(p, '\n'), *q = p, *depois;
    int tempos[16], nt = 0;
    if (!fimL) fimL = p + strlen(p);
    if (fimL - q >= 3 && !strncmp(q, "\xef\xbb\xbf", 3)) q += 3;   // BOM
    while (q < fimL && (*q == ' ' || *q == '\t')) q++;
    while (q < fimL && *q == '[') {
      int ms = lerTempo(q, &depois);
      if (ms < 0 || depois > fimL) break;
      if (nt < 16) tempos[nt++] = ms;
      q = depois;
      while (q < fimL && (*q == ' ' || *q == '\t')) q++;
    }
    if (nt) {
      size_t ini = usado;
      int curPal = -1;
      while (q < fimL && (*q == ' ' || *q == '\t')) q++;
      for (; q < fimL && usado + 1 < nTxt; q++) {
        if (*q == '<') {
          int ms = lerTempo(q, &depois);
          if (ms >= 0 && depois <= fimL) {
            if (pals && np < maxPals) {
              if (curPal >= 0) pals[curPal].fim = (int)(usado - ini);
              curPal = np++;
              pals[curPal].ms = ms;
              pals[curPal].linhaOff = (int)ini;
              pals[curPal].ini = (int)(usado - ini);
              pals[curPal].fim = (int)(usado - ini);
            }
            q = depois - 1;
            continue;
          }
        }
        if (*q == '\r') continue;
        if (*q == ' ' && (usado == ini || txt[usado - 1] == ' ')) continue;
        txt[usado++] = *q;
      }
      while (usado > ini && (txt[usado - 1] == ' ' || txt[usado - 1] == '\t')) usado--;
      if (curPal >= 0) {
        pals[curPal].fim = (int)(usado - ini);
        if (pals[curPal].ini > pals[curPal].fim) pals[curPal].ini = pals[curPal].fim;
      }
      if (usado + 1 > nTxt) break;
      txt[usado++] = 0;
      for (int i = 0; i < nt && n < max; i++) { out[n].ms = tempos[i]; out[n].off = (int)ini; n++; }
      if (usado >= nTxt) break;
    }
    p = *fimL ? fimL + 1 : fimL;
  }
  ordenar(out, n);
  if (nPals) *nPals = np;
  return n;
}

int lmletra_lrc(const char *lrc, LmLinha *out, int max, char *txt, size_t nTxt) {
  return lmletra_lrc_palavras(lrc, out, max, txt, nTxt, NULL, 0, NULL);
}

int lmletra_simples(const char *s, LmLinha *out, int max, char *txt, size_t nTxt) {
  int n = 0, vazia = 1;   // `vazia`: a anterior era vazia (as do comeco nao entram)
  size_t usado = 0;
  const char *p = s;
  if (!s || !out || max <= 0 || !txt || !nTxt) return 0;
  while (*p && n < max) {
    const char *fimL = strchr(p, '\n'), *a, *b;
    if (!fimL) fimL = p + strlen(p);
    a = p; b = fimL;
    while (a < b && (*a == ' ' || *a == '\t' || *a == '\r')) a++;
    while (b > a && (b[-1] == ' ' || b[-1] == '\t' || b[-1] == '\r')) b--;
    if (a == b) {
      if (!vazia) {
        if (usado + 1 > nTxt) break;
        out[n].ms = -1; out[n].off = (int)usado; n++;
        txt[usado++] = 0;
        vazia = 1;
      }
    } else {
      size_t k = (size_t)(b - a);
      if (usado + k + 1 > nTxt) break;
      memcpy(txt + usado, a, k);
      out[n].ms = -1; out[n].off = (int)usado; n++;
      usado += k; txt[usado++] = 0;
      vazia = 0;
    }
    p = *fimL ? fimL + 1 : fimL;
  }
  while (n > 0 && !txt[out[n - 1].off]) n--;
  return n;
}

int lmletra_linha_em(const LmLinha *l, int n, int ms) {
  int lo = 0, hi = n - 1, r = -1;
  if (!l || n <= 0 || l[0].ms < 0) return -1;
  while (lo <= hi) {
    int m = (lo + hi) / 2;
    if (l[m].ms <= ms) { r = m; lo = m + 1; } else hi = m - 1;
  }
  return r;
}

size_t lmletra_url_cod(const char *s, char *dst, size_t n) {
  static const char HEX[] = "0123456789ABCDEF";
  size_t k = 0;
  if (!dst || !n) return 0;
  for (; s && *s; s++) {
    unsigned char c = (unsigned char)*s;
    int livre = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                c == '-' || c == '_' || c == '.' || c == '~';
    if (livre) { if (k + 1 >= n) break; dst[k++] = (char)c; }
    else { if (k + 3 >= n) break; dst[k++] = '%'; dst[k++] = HEX[c >> 4]; dst[k++] = HEX[c & 15]; }
  }
  dst[k] = 0;
  return k;
}

// --- LRCLIB -----------------------------------------------------------------------
static int temTexto(const char *ini, const char *fim, const char *chave) {
  const char *v = js_valor_raiz_em(ini, fim, chave);
  return v && *v == '"' && v[1] && v[1] != '"';
}

const char *lmletra_escolher(const char *json, double dur, const char **fim) { return lmletra_escolher_n(json, dur, 20.0, 0, fim, NULL); }
void lmletra_sem_tempo(LmLetra *l) {
  for (int i = 0; i < l->n; i++) l->linhas[i].ms = -1;
  free(l->palavras); l->palavras = NULL; l->nPalavras = 0; l->sincronizada = 0;
}
#define ESC_MAX 40
const char *lmletra_escolher_n(const char *json, double dur, double folga, int pula, const char **fim, int *quantos) {
  const char *p = js_raiz_array(json), *ini[ESC_MAX], *fi[ESC_MAX];
  double notas[ESC_MAX];
  int n = 0;
  while (p && *p == '{' && n < ESC_MAX) {
    const char *f = js_fim(p);
    int sinc = temTexto(p, f, "syncedLyrics"), simples = temTexto(p, f, "plainLyrics");
    if (sinc || simples) {
      double d = js_num(p, f, "duration", 0.0), df = d - dur, s;
      if (df < 0) df = -df;
      s = sinc ? 0.0 : 4.0;
      if (dur > 0 && d > 0) s += df; else s += 5.0;
      if (!(folga > 0 && dur > 0 && d > 0 && df > folga)) {   // the best first; equals keep their order
        int k = n++;
        while (k > 0 && notas[k - 1] > s) { notas[k] = notas[k - 1]; ini[k] = ini[k - 1]; fi[k] = fi[k - 1]; k--; }
        notas[k] = s; ini[k] = p; fi[k] = f;
      }
    }
    p = js_prox(f);
  }
  if (quantos) *quantos = n;
  if (pula >= n) { if (fim) *fim = NULL; return NULL; }
  if (fim) *fim = fi[pula];
  return ini[pula];
}

void lmletra_liberar(LmLetra *l) {
  if (!l) return;
  free(l->linhas); free(l->texto); free(l->palavras);
  memset(l, 0, sizeof *l);
}

// O texto JSON de `chave` decodificado (memoria nova), ou NULL.
static char *cadeia(const char *ini, const char *fim, const char *chave) {
  const char *v = js_valor_raiz_em(ini, fim, chave);
  size_t cap;
  char *s;
  if (!v || *v != '"' || v[1] == '"') return NULL;
  cap = (size_t)(fim - v) + 1;
  if (!(s = malloc(cap))) return NULL;
  if (!js_cadeia_exata(v, s, cap) || !s[0]) { free(s); return NULL; }
  return s;
}

int lmletra_ler(const char *ini, const char *fim, LmLetra *out) { return lmletra_ler_fontes(ini, fim, out, 1, 1); }

int lmletra_ler_fontes(const char *ini, const char *fim, LmLetra *out, int permSinc, int permSimples) {
  const char *v;
  char *s = NULL;
  int sinc = 1;
  if (!ini || !out) return 0;
  memset(out, 0, sizeof *out);
  if (!permSinc && !permSimples) return 0;
  if (!fim) fim = ini + strlen(ini);
  v = js_valor_raiz_em(ini, fim, "instrumental");
  if (v && *v == 't') return 0;
  if (permSinc) s = cadeia(ini, fim, "syncedLyrics");
  if (!s && permSimples) { s = cadeia(ini, fim, "plainLyrics"); sinc = 0; }
  if (!s) return 0;
  for (int tentativa = 0; tentativa < 2; tentativa++) {
    size_t cap = strlen(s) + 1;
    out->linhas = malloc(sizeof *out->linhas * LML_MAX_LINHAS);
    out->texto = malloc(cap);
    if (sinc) out->palavras = malloc(sizeof *out->palavras * LML_MAX_PALAVRAS);
    if (!out->linhas || !out->texto) { lmletra_liberar(out); free(s); return 0; }
    out->n = sinc ? lmletra_lrc_palavras(s, out->linhas, LML_MAX_LINHAS, out->texto, cap,
                                         out->palavras, out->palavras ? LML_MAX_PALAVRAS : 0, &out->nPalavras)
                  : lmletra_simples(s, out->linhas, LML_MAX_LINHAS, out->texto, cap);
    if (out->palavras && out->nPalavras == 0) { free(out->palavras); out->palavras = NULL; }
    else if (out->palavras && out->nPalavras > 0) {
      LmPalavra *pr = realloc(out->palavras, sizeof *pr * (size_t)out->nPalavras);
      if (pr) out->palavras = pr;
    }
    out->sincronizada = sinc;
    if (out->n > 0) break;
    // LRC sem nenhum tempo valido: tenta a simples do mesmo objeto.
    lmletra_liberar(out);
    free(s);
    if (!sinc || !permSimples || !(s = cadeia(ini, fim, "plainLyrics"))) return 0;
    sinc = 0;
  }
  free(s);
  if (out->n <= 0) { lmletra_liberar(out); return 0; }
  { LmLinha *l = realloc(out->linhas, sizeof *l * (size_t)out->n); if (l) out->linhas = l; }
  return 1;
}

// --- legendas do YouTube (WebVTT) ---------------------------------------------
// "HH:MM:SS.mmm" ou "MM:SS.mmm" -> ms; -1 invalido.
static int vttTempo(const char *p) {
  int a = 0, b = 0, c = 0, ms = 0, n = 0, partes = 0;
  const char *q = p;
  while (partes < 3) {
    if (*q < '0' || *q > '9') return -1;
    n = 0;
    while (*q >= '0' && *q <= '9') n = n * 10 + (*q++ - '0');
    if (partes == 0) a = n; else if (partes == 1) b = n; else c = n;
    partes++;
    if (*q == ':') { q++; continue; }
    break;
  }
  if (*q != '.' && *q != ',') return -1;
  q++;
  for (int i = 0, m = 100; i < 3 && *q >= '0' && *q <= '9'; i++, m /= 10) ms += (*q++ - '0') * m;
  if (partes == 2) return (a * 60 + b) * 1000 + ms;
  if (partes == 3) return ((a * 60 + b) * 60 + c) * 1000 + ms;
  return -1;
}

int lmletra_vtt(const char *vtt, LmLinha *out, int max, char *txt, size_t nTxt) {
  const char *p = vtt;
  size_t k = 0;
  int n = 0;
  if (!vtt || !out || max <= 0 || !txt || nTxt < 2) return 0;
  while (*p && n < max) {
    const char *fimL = strchr(p, '\n'), *seta;
    size_t len = fimL ? (size_t)(fimL - p) : strlen(p);
    seta = memchr(p, '-', len);
    while (seta && (size_t)(seta - p) + 3 <= len && strncmp(seta, "-->", 3)) seta = memchr(seta + 1, '-', len - (size_t)(seta + 1 - p));
    if (seta && (size_t)(seta - p) + 3 <= len && !strncmp(seta, "-->", 3)) {
      int ms = vttTempo(p);
      size_t ini = k;
      p = fimL ? fimL + 1 : p + len;
      // O texto da fala: as linhas ate a linha vazia, juntas com espaco, sem <tags>.
      while (*p && *p != '\n' && *p != '\r') {
        const char *f = strchr(p, '\n');
        size_t l = f ? (size_t)(f - p) : strlen(p);
        int dentro = 0;
        if (k > ini && k + 1 < nTxt) txt[k++] = ' ';
        for (size_t i = 0; i < l && k + 1 < nTxt; i++) {
          char c = p[i];
          if (c == '\r') continue;
          if (c == '<') { dentro = 1; continue; }
          if (c == '>' && dentro) { dentro = 0; continue; }
          if (dentro) continue;
          if (c == '&') {
            static const struct { const char *e; char c; } E[] = { { "&amp;", '&' }, { "&lt;", '<' }, { "&gt;", '>' },
                                                                 { "&quot;", '"' }, { "&#39;", '\'' }, { "&nbsp;", ' ' } };
            int achou = 0;
            for (size_t e = 0; e < sizeof E / sizeof *E; e++) {
              size_t el = strlen(E[e].e);
              if (i + el <= l && !strncmp(p + i, E[e].e, el)) { txt[k++] = E[e].c; i += el - 1; achou = 1; break; }
            }
            if (achou) continue;
          }
          txt[k++] = c;
        }
        p = f ? f + 1 : p + l;
      }
      while (k > ini && txt[k - 1] == ' ') k--;
      { size_t a = ini; while (a < k && txt[a] == ' ') a++;
        if (a > ini) { memmove(txt + ini, txt + a, k - a); k -= a - ini; } }
      txt[k] = 0;
      if (ms >= 0 && k > ini && !(n > 0 && !strcmp(txt + out[n - 1].off, txt + ini))) {
        out[n].ms = ms; out[n].off = (int)ini; n++;
        if (k + 1 < nTxt) k++;   // o NUL fica
        else break;
      } else k = ini;
      continue;
    }
    p = fimL ? fimL + 1 : p + len;
  }
  ordenar(out, n);
  return n;
}

int lmletra_de_vtt(const char *vtt, LmLetra *out) {
  size_t cap;
  if (!vtt || !out) return 0;
  memset(out, 0, sizeof *out);
  cap = strlen(vtt) + 1;
  out->linhas = malloc(sizeof *out->linhas * LML_MAX_LINHAS);
  out->texto = malloc(cap);
  if (!out->linhas || !out->texto) { lmletra_liberar(out); return 0; }
  out->n = lmletra_vtt(vtt, out->linhas, LML_MAX_LINHAS, out->texto, cap);
  out->sincronizada = 1;
  if (out->n <= 0) { lmletra_liberar(out); return 0; }
  { LmLinha *l = realloc(out->linhas, sizeof *l * (size_t)out->n); if (l) out->linhas = l; }
  return 1;
}

// --- Traducao (Studio 2): a resposta do translate_a/single com dt=t ---------------
// [[["traduzido","original",null,null,N],...],null,"en",...]: os trechos
// traduzidos (primeiro item de cada um) em ordem, e o idioma detectado no
// terceiro item da raiz.
static const char *pulaBranco(const char *p) {
  while (*p == ' ' || *p == '\n' || *p == '\r' || *p == '\t') p++;
  return p;
}
// Pula um valor JSON qualquer (array, objeto, texto ou literal) e devolve o fim.
static const char *pulaValor(const char *p) {
  p = pulaBranco(p);
  if (*p == '[' || *p == '{') return js_fim(p);
  if (*p == '"') {
    for (p++; *p && *p != '"'; p++) if (*p == '\\' && p[1]) p++;
    return *p ? p + 1 : p;
  }
  while (*p && *p != ',' && *p != ']' && *p != '}') p++;
  return p;
}

int lmletra_trad_json(const char *json, char *dst, size_t n, char *idioma, size_t nIdioma) {
  const char *p, *segs, *segFim;
  size_t usado = 0;
  if (!dst || n < 2) return 0;
  dst[0] = 0;
  if (idioma && nIdioma) idioma[0] = 0;
  if (!json) return 0;
  p = pulaBranco(json);
  if (*p != '[') return 0;
  segs = pulaBranco(p + 1);
  if (*segs != '[') return 0;
  segFim = js_fim(segs);
  if (!segFim || segFim <= segs) return 0;
  p = segs + 1;
  while (p < segFim) {
    p = pulaBranco(p);
    if (*p == ',') { p++; continue; }
    if (*p == ']' || !*p) break;
    if (*p == '[') {
      const char *el = p, *elFim = js_fim(el), *v = pulaBranco(el + 1);
      if (*v == '"') {
        if (!js_cadeia_exata(v, dst + usado, n - usado)) return 0;   // nao coube
        usado += strlen(dst + usado);
      }
      p = elFim;
    } else {
      p = pulaValor(p);
    }
  }
  // O idioma detectado: o terceiro item da raiz.
  p = pulaBranco(segFim);
  if (*p == ',') {
    p = pulaValor(p + 1);
    p = pulaBranco(p);
    if (*p == ',') {
      p = pulaBranco(p + 1);
      if (*p == '"' && idioma && nIdioma) js_cadeia(p, idioma, nIdioma);
    }
  }
  return usado > 0;
}
