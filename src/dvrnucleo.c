// DVR (nosso, pre-2.1) — parte pura. Ver dvrnucleo.h e dvrlegacy.h.
#include "dvrnucleo.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

void dvrn_juntar(const char *base, const char *rel, char *dst, size_t n) {
  size_t semQuery, barra = 0, i;
  if (!dst || !n) return;
  dst[0] = 0;
  if (!rel) return;
  if (!strncmp(rel, "http://", 7) || !strncmp(rel, "https://", 8) || !base) { snprintf(dst, n, "%s", rel); return; }
  if (rel[0] == '/' && rel[1] == '/') {   // mesma esquema, outro host
    const char *h = strstr(base, "://");
    snprintf(dst, n, "%.*s:%s", h ? (int)(h - base) : 4, h ? base : "http", rel);
    return;
  }
  if (rel[0] == '/') {
    const char *h = strstr(base, "://"), *b = h ? strchr(h + 3, '/') : NULL;
    snprintf(dst, n, "%.*s%s", b ? (int)(b - base) : (int)strlen(base), base, rel);
    return;
  }
  semQuery = strcspn(base, "?");
  for (i = 0; i < semQuery; i++) if (base[i] == '/') barra = i;
  snprintf(dst, n, "%.*s/%s", (int)barra, base, rel);
}

// Valor de NOME=valor ou NOME="valor" numa linha de tag. 1 se achou.
static int atributo(const char *linha, const char *nome, char *d, size_t n) {
  size_t k = strlen(nome);
  const char *p = linha;
  while ((p = strstr(p, nome)) != NULL) {
    if ((p == linha || p[-1] == ':' || p[-1] == ',') && p[k] == '=') {
      const char *v = p + k + 1, *f;
      if (*v == '"') { v++; f = strchr(v, '"'); if (!f) f = v + strlen(v); }
      else f = v + strcspn(v, ",");
      snprintf(d, n, "%.*s", (int)(f - v), v);
      return 1;
    }
    p += k;
  }
  return 0;
}

static int hex16(const char *s, unsigned char d[16]) {
  size_t k, i;
  if (!strncasecmp(s, "0x", 2)) s += 2;
  k = strlen(s);
  if (!k || k > 32) return 0;
  memset(d, 0, 16);
  for (i = 0; i < k; i++) {
    int c = s[k - 1 - i];
    int v = c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 :
            c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
    if (v < 0) return 0;
    d[15 - i / 2] |= (unsigned char)(i % 2 ? v << 4 : v);
  }
  return 1;
}

void dvrn_iv_seq(long long seq, unsigned char iv[16]) {
  int i;
  memset(iv, 0, 16);
  for (i = 0; i < 8; i++) iv[15 - i] = (unsigned char)((unsigned long long)seq >> (8 * i));
}

// Variante: a de MAIOR banda ate 1080p (gravar 4K encheria o teto em minutos);
// sem nenhuma ate 1080p, a de menor altura. Variante sem AUDIO= separado ganha
// de uma com: juntar segmentos de video sem o audio daria gravacao muda.
int dvrn_hls_ler(const char *texto, const char *base, DvrnHls *l) {
  const char *p = texto;
  int proximaVariante = 0, altura = 0, audioSep = 0;
  long long banda = 0;
  long long melhorBanda = -1; int melhorAltura = 0, melhorSep = 1, temMelhor = 0;
  long long baixaBanda = -1; int baixaAltura = 1 << 30, baixaSep = 1, temBaixa = 0;
  char baixaUri[DVRN_URI] = "";
  int chaveAtual = -1, temIv = 0;
  unsigned char iv[16] = {0};
  if (!l) return 0;
  memset(l, 0, sizeof *l);
  l->alvo = 6;
  if (!texto || strncmp(texto, "#EXTM3U", 7)) return 0;
  while (p && *p) {
    size_t k = strcspn(p, "\r\n");
    char linha[DVRN_URI];
    snprintf(linha, sizeof linha, "%.*s", (int)(k < sizeof linha ? k : sizeof linha - 1), p);
    if (!strncmp(linha, "#EXT-X-TARGETDURATION:", 22)) l->alvo = atoi(linha + 22);
    else if (!strncmp(linha, "#EXT-X-MEDIA-SEQUENCE:", 22)) l->seq0 = atoll(linha + 22);
    else if (!strncmp(linha, "#EXT-X-ENDLIST", 14)) l->fim = 1;
    else if (!strncmp(linha, "#EXT-X-KEY:", 11) || !strncmp(linha, "#EXT-X-SESSION-KEY:", 19)) {
      const char *at = strchr(linha, ':') + 1;
      char metodo[24] = "", uri[DVRN_URI] = "", ivTxt[48] = "";
      atributo(at, "METHOD", metodo, sizeof metodo);
      chaveAtual = -1; temIv = 0;
      if (!strcmp(metodo, "NONE") || !metodo[0]) {}
      else if (!strcmp(metodo, "AES-128") && atributo(at, "URI", uri, sizeof uri) && uri[0] &&
               strncmp(uri, "skd:", 4) && strncmp(uri, "data:", 5)) {
        char abs[DVRN_URI];
        int c;
        dvrn_juntar(base, uri, abs, sizeof abs);
        for (c = 0; c < l->nChaves && strcmp(l->chave[c], abs); c++) {}
        if (c == l->nChaves && c < 4) snprintf(l->chave[l->nChaves++], DVRN_URI, "%s", abs);
        if (c < 4) chaveAtual = c; else l->protegido = 1;
        if (atributo(at, "IV", ivTxt, sizeof ivTxt)) temIv = hex16(ivTxt, iv);
      } else l->protegido = 1;   // SAMPLE-AES, Widevine, FairPlay
    }
    else if (!strncmp(linha, "#EXT-X-MAP:", 11)) {
      char uri[DVRN_URI] = "";
      l->fmp4 = 1;
      if (!l->mapa[0] && atributo(linha + 11, "URI", uri, sizeof uri) && uri[0])
        dvrn_juntar(base, uri, l->mapa, sizeof l->mapa);
    }
    else if (!strncmp(linha, "#EXT-X-STREAM-INF", 17)) {
      const char *r = strstr(linha, "RESOLUTION="), *b = strstr(linha, "BANDWIDTH=");
      char grupo[64] = "";
      int largura = 0;
      altura = 0; banda = b ? atoll(b + 10) : 0;
      if (r) sscanf(r + 11, "%dx%d", &largura, &altura);
      audioSep = atributo(linha + 18, "AUDIO", grupo, sizeof grupo) && grupo[0];
      proximaVariante = 1;
    }
    else if (linha[0] && linha[0] != '#') {
      if (proximaVariante) {
        char abs[DVRN_URI];
        dvrn_juntar(base, linha, abs, sizeof abs);
        l->mestre = 1;
        if (altura <= 1080) {
          // Sem audio separado primeiro; depois a maior banda.
          if (!temMelhor || (melhorSep && !audioSep) ||
              (melhorSep == audioSep && banda > melhorBanda)) {
            temMelhor = 1; melhorBanda = banda; melhorAltura = altura; melhorSep = audioSep;
            snprintf(l->uri[0], DVRN_URI, "%s", abs);
          }
        }
        if (!temBaixa || (baixaSep && !audioSep) ||
            (baixaSep == audioSep && (altura < baixaAltura || (altura == baixaAltura && banda < baixaBanda)))) {
          temBaixa = 1; baixaBanda = banda; baixaAltura = altura; baixaSep = audioSep;
          snprintf(baixaUri, sizeof baixaUri, "%s", abs);
        }
        proximaVariante = 0;
      } else if (!l->mestre && l->n < DVRN_SEG_MAX) {
        dvrn_juntar(base, linha, l->uri[l->n], DVRN_URI);
        l->segChave[l->n] = (signed char)chaveAtual;
        l->segTemIv[l->n] = (unsigned char)temIv;
        memcpy(l->segIv[l->n], iv, 16);
        l->n++;
      } else if (!l->mestre) {
        // Janela maior que o vetor: guarda os MAIS NOVOS (a ponta ao vivo).
        memmove(l->uri[0], l->uri[1], (size_t)(DVRN_SEG_MAX - 1) * DVRN_URI);
        memmove(l->segChave, l->segChave + 1, DVRN_SEG_MAX - 1);
        memmove(l->segTemIv, l->segTemIv + 1, DVRN_SEG_MAX - 1);
        memmove(l->segIv[0], l->segIv[1], (size_t)(DVRN_SEG_MAX - 1) * 16);
        dvrn_juntar(base, linha, l->uri[DVRN_SEG_MAX - 1], DVRN_URI);
        l->segChave[DVRN_SEG_MAX - 1] = (signed char)chaveAtual;
        l->segTemIv[DVRN_SEG_MAX - 1] = (unsigned char)temIv;
        memcpy(l->segIv[DVRN_SEG_MAX - 1], iv, 16);
        l->seq0++;
      }
    }
    p += k;
    while (*p == '\r' || *p == '\n') p++;
  }
  if (l->mestre) {
    l->n = 1;
    if (!temMelhor) { snprintf(l->uri[0], DVRN_URI, "%s", baixaUri); l->audioSeparado = baixaSep; }
    else l->audioSeparado = melhorSep;
    (void)melhorAltura;
  }
  if (l->alvo < 1) l->alvo = 1;
  if (l->alvo > 15) l->alvo = 15;
  return l->n > 0;
}

// --- indice -------------------------------------------------------------------------
static void limpo(const char *s, char *d, size_t n) {
  size_t i = 0;
  if (!n) return;
  for (; s && *s && i + 1 < n; s++) d[i++] = (*s == '\t' || *s == '\n' || *s == '\r') ? ' ' : *s;
  d[i] = 0;
}

int dvrn_linha(const DvrItem *it, char *dst, size_t n) {
  char cid[sizeof it->canalId], can[sizeof it->canal], tit[sizeof it->titulo], arq[sizeof it->arquivo];
  int k;
  if (!it || !dst || !n) return 0;
  limpo(it->canalId, cid, sizeof cid);
  limpo(it->canal, can, sizeof can);
  limpo(it->titulo, tit, sizeof tit);
  limpo(it->arquivo, arq, sizeof arq);
  k = snprintf(dst, n, "%d\t%d\t%d\t%lld\t%lld\t%lld\t%lld\t%lld\t%s\t%s\t%s\t%s",
               it->id, it->estado, it->motivo, (long long)it->ini, (long long)it->fim,
               (long long)it->comecou, (long long)it->terminou, it->bytes, arq, cid, can, tit);
  return k > 0 && (size_t)k < n;
}

int dvrn_de_linha(const char *linha, DvrItem *it) {
  const char *p = linha;
  char campo[12][256];
  int i;
  long long v;
  if (!linha || !it) return 0;
  memset(it, 0, sizeof *it);
  for (i = 0; i < 12; i++) {
    size_t k = strcspn(p, "\t\r\n");
    snprintf(campo[i], sizeof campo[i], "%.*s", (int)(k < sizeof campo[i] ? k : sizeof campo[i] - 1), p);
    p += k;
    if (*p == '\t') p++;
    else if (i < 11) return 0;
  }
  it->id = atoi(campo[0]);
  it->estado = atoi(campo[1]);
  it->motivo = atoi(campo[2]);
  v = atoll(campo[3]); it->ini = (time_t)v;
  v = atoll(campo[4]); it->fim = (time_t)v;
  v = atoll(campo[5]); it->comecou = (time_t)v;
  v = atoll(campo[6]); it->terminou = (time_t)v;
  it->bytes = atoll(campo[7]);
  snprintf(it->arquivo, sizeof it->arquivo, "%s", campo[8]);
  snprintf(it->canalId, sizeof it->canalId, "%s", campo[9]);
  snprintf(it->canal, sizeof it->canal, "%s", campo[10]);
  snprintf(it->titulo, sizeof it->titulo, "%s", campo[11]);
  // O nome do arquivo vem do disco: so "g<numero>.ts|.mp4", nunca um caminho.
  if (it->arquivo[0]) {
    const char *a = it->arquivo;
    if (a[0] != 'g' || strchr(a, '/') || strstr(a, "..")) return 0;
  }
  return it->id > 0 && it->estado >= DVR_AGENDADA && it->estado <= DVR_FALHOU;
}

// --- formatos -----------------------------------------------------------------------
void dvrn_tamanho(long long b, char *dst, size_t n) {
  double gb = (double)b / (1024.0 * 1024.0 * 1024.0);
  if (b < 0) b = 0;
  if (gb >= 1.0) snprintf(dst, n, "%.1f GB", gb);
  else snprintf(dst, n, "%lld MB", b / (1024 * 1024));
}

void dvrn_duracao(long long s, char *dst, size_t n) {
  if (s < 0) s = 0;
  if (s >= 3600) snprintf(dst, n, "%lld:%02lld:%02lld", s / 3600, (s / 60) % 60, s % 60);
  else snprintf(dst, n, "%lld:%02lld", s / 60, s % 60);
}

int dvrn_margem_min(int i) {
  static const int M[5] = { 0, 1, 2, 5, 10 };
  return i >= 0 && i < 5 ? M[i] : 2;
}

long long dvrn_limite_bytes(int i) {
  static const int G[4] = { 2, 5, 10, 20 };
  return (long long)(i >= 0 && i < 4 ? G[i] : 5) * 1024LL * 1024LL * 1024LL;
}
