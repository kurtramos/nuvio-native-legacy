// Ver lmstudio_core.h.
#include "lmstudio_core.h"
#include "js.h"
#include <ctype.h>
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

const LmsVinil LMS_VINIL[LMS_VINIL_N] = {
  { 0.08f, 0.09f, 0.11f,  0.22f, 0.24f, 0.28f,  0.61f, 0.93f, 0.78f, 0 }, // 0 Preto classico
  { 0.12f, 0.40f, 0.31f,  0.26f, 0.64f, 0.50f,  0.61f, 0.93f, 0.78f, 0 }, // 1 Verde aurora
  { 0.34f, 0.14f, 0.42f,  0.56f, 0.28f, 0.68f,  0.82f, 0.58f, 0.96f, 0 }, // 2 Roxo meia-noite
  { 0.62f, 0.30f, 0.12f,  0.86f, 0.48f, 0.24f,  0.98f, 0.72f, 0.42f, 0 }, // 3 Ambar por do sol
  { 0.14f, 0.30f, 0.58f,  0.28f, 0.50f, 0.84f,  0.56f, 0.80f, 0.98f, 0 }, // 4 Azul oceano
  { 0.66f, 0.52f, 0.14f,  0.88f, 0.74f, 0.30f,  0.98f, 0.86f, 0.48f, 0 }, // 5 Ouro prensado
  { 0.76f, 0.74f, 0.68f,  0.90f, 0.88f, 0.82f,  0.94f, 0.92f, 0.86f, 0 }, // 6 Marfim creme
  { 0.54f, 0.12f, 0.16f,  0.80f, 0.24f, 0.30f,  0.96f, 0.46f, 0.52f, 0 }, // 7 Vermelho rubi
  { 0.28f, 0.56f, 0.68f,  0.68f, 0.42f, 0.82f,  0.68f, 0.92f, 0.98f, 1 }, // 8 Prismatico
  { 0.18f, 0.20f, 0.24f,  0.34f, 0.38f, 0.44f,  0.86f, 0.90f, 0.94f, 2 }, // 9 Disco ilustrado
  { 0.15f, 0.17f, 0.19f,  0.30f, 0.33f, 0.36f,  0.74f, 0.78f, 0.82f, 3 }, // 10 Carbono riscado
  { 0.52f, 0.55f, 0.59f,  0.76f, 0.79f, 0.84f,  0.86f, 0.90f, 0.94f, 0 }, // 11 Prata escovado
  { 0.24f, 0.46f, 0.40f,  0.42f, 0.68f, 0.60f,  0.68f, 0.94f, 0.84f, 0 }, // 12 Menta salvia
  { 0.18f, 0.38f, 0.18f,  0.34f, 0.60f, 0.32f,  0.64f, 0.90f, 0.58f, 0 }, // 13 Musgo floresta
  { 0.26f, 0.15f, 0.10f,  0.46f, 0.28f, 0.20f,  0.84f, 0.64f, 0.48f, 0 }, // 14 Expresso
  { 0.26f, 0.28f, 0.62f,  0.44f, 0.48f, 0.86f,  0.68f, 0.72f, 0.98f, 0 }, // 15 Indigo
};

static float clamp01(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }

void lms_cores_capa(const unsigned char *px16, LmsPaleta *out) {
  if (!out) return;
  // Padrao Studio: verde-menta aurora (#9CECC8) sobre escuro profundo (#060E0D)
  out->acento[0] = 0.612f; out->acento[1] = 0.925f; out->acento[2] = 0.784f;
  out->brilho[0] = 0.160f; out->brilho[1] = 0.480f; out->brilho[2] = 0.420f;
  out->fundo[0]  = 0.024f; out->fundo[1]  = 0.055f; out->fundo[2]  = 0.051f;
  if (!px16) return;

  double sr = 0, sg = 0, sb = 0, wSum = 0;
  for (int i = 0; i < 256; i++) {
    float r = px16[i * 4 + 0] / 255.0f;
    float g = px16[i * 4 + 1] / 255.0f;
    float b = px16[i * 4 + 2] / 255.0f;
    float mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
    float mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
    float sat = mx > 0.01f ? (mx - mn) / mx : 0.0f;
    float lum = 0.299f * r + 0.587f * g + 0.114f * b;
    if (lum < 0.08f || lum > 0.94f) continue;
    double w = 0.15 + sat * sat * 2.5;
    sr += r * w; sg += g * w; sb += b * w; wSum += w;
  }
  if (wSum < 1.0) return;
  float r = (float)(sr / wSum), g = (float)(sg / wSum), b = (float)(sb / wSum);
  float mx = r > g ? (r > b ? r : b) : (g > b ? g : b);
  float mn = r < g ? (r < b ? r : b) : (g < b ? g : b);
  if (mx - mn < 0.06f) return; // capa cinza: fica no verde-menta padrao

  // Acento: claro e vibrante para botoes e titulos
  float esc = mx > 0.01f ? 0.92f / mx : 1.0f;
  out->acento[0] = clamp01(r * esc * 0.65f + 0.32f);
  out->acento[1] = clamp01(g * esc * 0.65f + 0.32f);
  out->acento[2] = clamp01(b * esc * 0.65f + 0.32f);
  // Brilho: saturado medio para o halo
  out->brilho[0] = clamp01(r * esc * 0.58f);
  out->brilho[1] = clamp01(g * esc * 0.58f);
  out->brilho[2] = clamp01(b * esc * 0.58f);
  // Fundo: muito escuro com toque da cor
  out->fundo[0] = clamp01(r * 0.09f + 0.020f);
  out->fundo[1] = clamp01(g * 0.09f + 0.022f);
  out->fundo[2] = clamp01(b * 0.09f + 0.026f);
}

void lms_badge_qualidade(const char *codec, int bits, int hz, int kbps, int canais,
                         int longo, char *dst, size_t n) {
  char c[16] = "AUDIO";
  if (!dst || n < 2) return;
  dst[0] = 0;
  if (codec && codec[0]) {
    size_t i;
    for (i = 0; i < sizeof c - 1 && codec[i]; i++) c[i] = (char)toupper((unsigned char)codec[i]);
    c[i] = 0;
  }
  if (longo) {
    char khz[24] = "", ch[24] = "";
    if (hz > 0) {
      if (hz % 1000 == 0) snprintf(khz, sizeof khz, "%d kHz", hz / 1000);
      else snprintf(khz, sizeof khz, "%.1f kHz", hz / 1000.0);
    }
    if (canais == 1) snprintf(ch, sizeof ch, "Mono");
    else if (canais == 2) snprintf(ch, sizeof ch, "Stereo");
    else if (canais > 2) snprintf(ch, sizeof ch, "%d.%d", canais - 1, 1);

    if (bits > 0 && khz[0] && ch[0])
      snprintf(dst, n, "%s \xc2\xb7 %d-bit \xc2\xb7 %s \xc2\xb7 %s", c, bits, khz, ch);
    else if (bits > 0 && khz[0])
      snprintf(dst, n, "%s \xc2\xb7 %d-bit \xc2\xb7 %s", c, bits, khz);
    else if (kbps > 0 && ch[0])
      snprintf(dst, n, "%s \xc2\xb7 %d kbps \xc2\xb7 %s", c, kbps, ch);
    else if (kbps > 0)
      snprintf(dst, n, "%s \xc2\xb7 %d kbps", c, kbps);
    else
      snprintf(dst, n, "%s", c);
  } else {
    if (bits > 0 && hz > 0)
      snprintf(dst, n, "%s %d/%d", c, bits, (hz + 500) / 1000);
    else if (kbps > 0)
      snprintf(dst, n, "%s %d", c, kbps);
    else
      snprintf(dst, n, "%s", c);
  }
}

// --- Caminho do audio (Studio 2) ---------------------------------------------------
int lms_codec_sem_perdas(const char *codec) {
  static const char *const SP[] = { "flac", "alac", "wav", "wave", "pcm", "aif", "aiff", "ape", "wv",
                                    "wavpack", "dsd", "dsf", "dff", "tta", "lpcm" };
  char c[16];
  size_t i;
  if (!codec || !codec[0]) return 0;
  for (i = 0; i < sizeof c - 1 && codec[i]; i++) c[i] = (char)tolower((unsigned char)codec[i]);
  c[i] = 0;
  for (i = 0; i < sizeof SP / sizeof *SP; i++)
    if (!strcmp(c, SP[i])) return 1;
  return 0;
}

int lms_caminho_reamostra(const LmsCaminho *c) {
  return c && c->hz > 0 && c->saidaHz > 0 && c->hz != c->saidaHz;
}

int lms_fidelidade(const LmsCaminho *c, int *veredito) {
  int nota = 100, sp, hires;
  if (!c) { if (veredito) *veredito = LMS_FID_COMPRIMIDO; return 0; }
  sp = lms_codec_sem_perdas(c->codec);
  hires = sp && (c->bits >= 24 || c->hz > 48000);
  if (!sp) nota = c->kbps >= 256 ? 75 : c->kbps >= 160 ? 70 : c->kbps >= 128 ? 65 : 60;
  if (c->eq || c->reforco) nota -= 10;
  if (lms_caminho_reamostra(c)) nota -= 12;
  if (c->bits >= 24 && c->saidaBits == 16) nota -= 8;
  if (nota < 0) nota = 0;
  if (veredito) {
    if (sp && nota == 100) *veredito = LMS_FID_BITPERFEITO;
    else if (hires && nota >= 80) *veredito = LMS_FID_HIRES;
    else if (sp) *veredito = LMS_FID_SEMPERDAS;
    else if (nota >= 65) *veredito = LMS_FID_ALTA;
    else *veredito = LMS_FID_COMPRIMIDO;
  }
  return nota;
}

// --- .cue -------------------------------------------------------------------------
static void lerAspasOuResto(const char *p, char *dst, size_t n) {
  while (*p == ' ' || *p == '\t') p++;
  if (*p == '"') {
    p++;
    size_t i = 0;
    while (*p && *p != '"' && *p != '\r' && *p != '\n' && i + 1 < n) dst[i++] = *p++;
    dst[i] = 0;
  } else {
    size_t i = 0;
    while (*p && *p != '\r' && *p != '\n' && i + 1 < n) dst[i++] = *p++;
    while (i > 0 && (dst[i - 1] == ' ' || dst[i - 1] == '\t')) i--;
    dst[i] = 0;
  }
}

int lms_cue_parse(const char *texto, char *albumOut, size_t nAlbum,
                  char *artistaOut, size_t nArtista,
                  LmsCueFaixa *out, int max) {
  char album[140] = "", artista[120] = "", arquivo[260] = "";
  int n = 0, emFaixa = 0;
  const char *p = texto;
  if (albumOut && nAlbum) albumOut[0] = 0;
  if (artistaOut && nArtista) artistaOut[0] = 0;
  if (!texto || !out || max < 1) return 0;
  if ((unsigned char)p[0] == 0xEF && (unsigned char)p[1] == 0xBB && (unsigned char)p[2] == 0xBF) p += 3;

  // emFaixa: 0 = cabecalho do disco, 1 = dentro de uma faixa valida, 2 = faixa descartada (> max)
  while (*p) {
    const char *fim = p;
    char lin[512], sep;
    size_t k;
    while (*fim && *fim != '\n' && *fim != '\r') fim++;
    k = (size_t)(fim - p);
    if (k >= sizeof lin) k = sizeof lin - 1;
    memcpy(lin, p, k); lin[k] = 0;
    sep = *fim;
    p = sep ? fim + 1 : fim;
    if (sep == '\r' && *p == '\n') p++;

    const char *s = lin;
    while (*s == ' ' || *s == '\t') s++;
    if (!strncmp(s, "FILE ", 5)) {
      lerAspasOuResto(s + 5, arquivo, sizeof arquivo);
      for (char *q = arquivo; *q; q++) if (*q == '\\') *q = '/';
    } else if (!strncmp(s, "TITLE ", 6)) {
      if (emFaixa == 1 && n > 0) lerAspasOuResto(s + 6, out[n - 1].titulo, sizeof out[0].titulo);
      else if (emFaixa == 0) lerAspasOuResto(s + 6, album, sizeof album);
    } else if (!strncmp(s, "PERFORMER ", 10)) {
      if (emFaixa == 1 && n > 0) lerAspasOuResto(s + 10, out[n - 1].artista, sizeof out[0].artista);
      else if (emFaixa == 0) lerAspasOuResto(s + 10, artista, sizeof artista);
    } else if (!strncmp(s, "TRACK ", 6)) {
      if (n < max) {
        int num = atoi(s + 6);
        memset(&out[n], 0, sizeof out[0]);
        out[n].num = num > 0 ? num : n + 1;
        snprintf(out[n].artista, sizeof out[0].artista, "%s", artista);
        snprintf(out[n].arquivo, sizeof out[0].arquivo, "%s", arquivo);
        n++;
        emFaixa = 1;
      } else {
        emFaixa = 2;
      }
    } else if (!strncmp(s, "INDEX 01 ", 9) && emFaixa == 1 && n > 0) {
      int mm = 0, ss = 0, ff = 0;
      if (sscanf(s + 9, "%d:%d:%d", &mm, &ss, &ff) == 3 &&
          mm >= 0 && ss >= 0 && ss < 60 && ff >= 0 && ff < 75) {
        out[n - 1].inicioSeg = mm * 60.0 + ss + ff / 75.0;
      }
    }
  }
  for (int i = 0; i + 1 < n; i++) {
    if (!strcmp(out[i].arquivo, out[i + 1].arquivo) && out[i + 1].inicioSeg > out[i].inicioSeg)
      out[i].duracaoSeg = out[i + 1].inicioSeg - out[i].inicioSeg;
  }
  if (albumOut && nAlbum) snprintf(albumOut, nAlbum, "%s", album);
  if (artistaOut && nArtista) snprintf(artistaOut, nArtista, "%s", artista);
  return n;
}

// --- .m3u / .m3u8 / .pls ----------------------------------------------------------
int lms_playlist_parse(const char *texto, LmsPlItem *out, int max) {
  int n = 0;
  if (!texto || !out || max < 1) return 0;
  if ((unsigned char)texto[0] == 0xEF && (unsigned char)texto[1] == 0xBB && (unsigned char)texto[2] == 0xBF)
    texto += 3;
  // Detecta PLS
  if (strstr(texto, "[playlist]") || strstr(texto, "File1=")) {
    const char *p = texto;
    while (*p) {
      const char *fim = p;
      char lin[600];
      size_t k;
      while (*fim && *fim != '\n' && *fim != '\r') fim++;
      k = (size_t)(fim - p);
      if (k >= sizeof lin) k = sizeof lin - 1;
      memcpy(lin, p, k); lin[k] = 0;
      p = *fim ? fim + 1 : fim;
      int idx = 0;
      if (sscanf(lin, "File%d=", &idx) == 1 && idx >= 1 && idx <= max) {
        const char *eq = strchr(lin, '=');
        if (eq) {
          if (idx > n) {
            for (int j = n; j < idx; j++) memset(&out[j], 0, sizeof out[0]);
            n = idx;
          }
          snprintf(out[idx - 1].caminho, sizeof out[0].caminho, "%.*s", (int)(sizeof out[0].caminho - 1), eq + 1);
        }
      } else if (sscanf(lin, "Title%d=", &idx) == 1 && idx >= 1 && idx <= max) {
        const char *eq = strchr(lin, '=');
        if (eq) {
          if (idx > n) {
            for (int j = n; j < idx; j++) memset(&out[j], 0, sizeof out[0]);
            n = idx;
          }
          snprintf(out[idx - 1].titulo, sizeof out[0].titulo, "%.*s", (int)(sizeof out[0].titulo - 1), eq + 1);
        }
      } else if (sscanf(lin, "Length%d=", &idx) == 1 && idx >= 1 && idx <= max) {
        const char *eq = strchr(lin, '=');
        if (eq && idx <= n) out[idx - 1].duracao = atoi(eq + 1);
      }
    }
    // Compacta entradas vazias
    int w = 0;
    for (int i = 0; i < n; i++) if (out[i].caminho[0]) out[w++] = out[i];
    return w;
  }

  // M3U / M3U8
  char pendTit[160] = "";
  int pendDur = 0;
  const char *p = texto;
  while (*p && n < max) {
    const char *fim = p;
    char lin[600];
    size_t k;
    while (*fim && *fim != '\n' && *fim != '\r') fim++;
    k = (size_t)(fim - p);
    if (k >= sizeof lin) k = sizeof lin - 1;
    memcpy(lin, p, k); lin[k] = 0;
    p = *fim ? fim + 1 : fim;

    char *s = lin;
    while (*s == ' ' || *s == '\t') s++;
    if (!*s) continue;
    if (!strncmp(s, "#EXTINF:", 8)) {
      pendDur = atoi(s + 8);
      const char *virg = strchr(s + 8, ',');
      snprintf(pendTit, sizeof pendTit, "%.*s", (int)(sizeof pendTit - 1), virg ? virg + 1 : "");
    } else if (*s == '#') {
      continue;
    } else {
      memset(&out[n], 0, sizeof out[0]);
      snprintf(out[n].caminho, sizeof out[0].caminho, "%.*s", (int)(sizeof out[0].caminho - 1), s);
      snprintf(out[n].titulo, sizeof out[0].titulo, "%s", pendTit);
      out[n].duracao = pendDur > 0 ? pendDur : 0;
      pendTit[0] = 0; pendDur = 0;
      n++;
    }
  }
  return n;
}

// --- RFC 1321 MD5 (para autenticacao Subsonic 1.16.1) -----------------------------
static uint32_t rotl32(uint32_t x, unsigned n) { return (x << n) | (x >> (32u - n)); }

void lms_md5_hex(const char *texto, char out[33]) {
  static const uint32_t K[64] = {
    0xd76aa478,0xe8c7b756,0x242070db,0xc1bdceee,0xf57c0faf,0x4787c62a,0xa8304613,0xfd469501,
    0x698098d8,0x8b44f7af,0xffff5bb1,0x895cd7be,0x6b901122,0xfd987193,0xa679438e,0x49b40821,
    0xf61e2562,0xc040b340,0x265e5a51,0xe9b6c7aa,0xd62f105d,0x02441453,0xd8a1e681,0xe7d3fbc8,
    0x21e1cde6,0xc33707d6,0xf4d50d87,0x455a14ed,0xa9e3e905,0xfcefa3f8,0x676f02d9,0x8d2a4c8a,
    0xfffa3942,0x8771f681,0x6d9d6122,0xfde5380c,0xa4beea44,0x4bdecfa9,0xf6bb4b60,0xbebfbc70,
    0x289b7ec6,0xeaa127fa,0xd4ef3085,0x04881d05,0xd9d4d039,0xe6db99e5,0x1fa27cf8,0xc4ac5665,
    0xf4292244,0x432aff97,0xab9423a7,0xfc93a039,0x655b59c3,0x8f0ccc92,0xffeff47d,0x85845dd1,
    0x6fa87e4f,0xfe2ce6e0,0xa3014314,0x4e0811a1,0xf7537e82,0xbd3af235,0x2ad7d2bb,0xeb86d391
  };
  static const unsigned S[64] = {
    7,12,17,22,7,12,17,22,7,12,17,22,7,12,17,22,
    5,9,14,20,5,9,14,20,5,9,14,20,5,9,14,20,
    4,11,16,23,4,11,16,23,4,11,16,23,4,11,16,23,
    6,10,15,21,6,10,15,21,6,10,15,21,6,10,15,21
  };
  const uint8_t *msg = (const uint8_t *)(texto ? texto : "");
  size_t len = strlen((const char *)msg);
  size_t newLen = (((len + 8) / 64) + 1) * 64;
  uint8_t *buf = calloc(newLen, 1);
  uint32_t a0 = 0x67452301, b0 = 0xefcdab89, c0 = 0x98badcfe, d0 = 0x10325476;
  if (!buf) { out[0] = 0; return; }
  memcpy(buf, msg, len);
  buf[len] = 0x80;
  uint64_t bits = (uint64_t)len * 8u;
  for (int i = 0; i < 8; i++) buf[newLen - 8 + i] = (uint8_t)((bits >> (i * 8)) & 0xffu);
  for (size_t off = 0; off < newLen; off += 64) {
    uint32_t M[16], A = a0, B = b0, C = c0, D = d0;
    for (int i = 0; i < 16; i++)
      M[i] = (uint32_t)buf[off + i * 4] | ((uint32_t)buf[off + i * 4 + 1] << 8) |
             ((uint32_t)buf[off + i * 4 + 2] << 16) | ((uint32_t)buf[off + i * 4 + 3] << 24);
    for (unsigned i = 0; i < 64; i++) {
      uint32_t F, g;
      if (i < 16) { F = (B & C) | ((~B) & D); g = i; }
      else if (i < 32) { F = (D & B) | ((~D) & C); g = (5 * i + 1) % 16; }
      else if (i < 48) { F = B ^ C ^ D; g = (3 * i + 5) % 16; }
      else { F = C ^ (B | (~D)); g = (7 * i) % 16; }
      F = F + A + K[i] + M[g];
      A = D; D = C; C = B; B = B + rotl32(F, S[i]);
    }
    a0 += A; b0 += B; c0 += C; d0 += D;
  }
  free(buf);
  uint32_t h[4] = { a0, b0, c0, d0 };
  for (int i = 0; i < 4; i++)
    snprintf(out + i * 8, 9, "%02x%02x%02x%02x",
             h[i] & 0xffu, (h[i] >> 8) & 0xffu, (h[i] >> 16) & 0xffu, (h[i] >> 24) & 0xffu);
  out[32] = 0;
}

void lms_url_enc(const char *s, char *dst, size_t n) {
  static const char H[] = "0123456789ABCDEF";
  size_t j = 0;
  if (!dst || n < 1) return;
  for (; s && *s && j + 4 < n; s++) {
    unsigned char c = (unsigned char)*s;
    if (isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') dst[j++] = (char)c;
    else { dst[j++] = '%'; dst[j++] = H[c >> 4]; dst[j++] = H[c & 15]; }
  }
  dst[j] = 0;
}

void lms_file_uri(const char *dir, const char *arq, char *dst, size_t n) {
  static const char H[] = "0123456789ABCDEF";
  char raw[768];
  size_t j = 0;
  if (!dst || n < 8) { if (dst && n) dst[0] = 0; return; }
  if (dir && dir[0] && arq && arq[0]) {
    size_t dl = strlen(dir);
    if (dir[dl - 1] == '/' || dir[dl - 1] == '\\') snprintf(raw, sizeof raw, "%s%s", dir, arq);
    else snprintf(raw, sizeof raw, "%s/%s", dir, arq);
  } else {
    snprintf(raw, sizeof raw, "%s", (arq && arq[0]) ? arq : (dir ? dir : ""));
  }
  memcpy(dst, "file://", 7); j = 7;
  for (const char *s = raw; *s && j + 4 < n; s++) {
    unsigned char c = (unsigned char)(*s == '\\' ? '/' : *s);
    if (isalnum(c) || c == '/' || c == '-' || c == '_' || c == '.' || c == '~') dst[j++] = (char)c;
    else { dst[j++] = '%'; dst[j++] = H[c >> 4]; dst[j++] = H[c & 15]; }
  }
  dst[j] = 0;
}

void lms_id_curto(const char *prefixo, const char *chave, char *dst, size_t n) {
  uint64_t h = 14695981039346656037ULL;
  if (!dst || n < 1) return;
  for (const unsigned char *p = (const unsigned char *)(chave ? chave : ""); *p; p++) {
    h ^= (uint64_t)*p;
    h *= 1099511628211ULL;
  }
  snprintf(dst, n, "%s%012llx", prefixo ? prefixo : "", (unsigned long long)(h & 0xFFFFFFFFFFFFULL));
}

void lms_subsonic_salt(char out[17]) {
  static unsigned seq = 0;
  unsigned char b[6] = {0};
  int got = 0;
  FILE *f = fopen("/dev/urandom", "rb");
  if (f) {
    got = (fread(b, 1, sizeof b, f) == sizeof b);
    fclose(f);
  }
  if (!got) {
    uint64_t v = (uint64_t)time(NULL) ^ ((uint64_t)clock() << 21) ^ ((uintptr_t)out) ^ (++seq * 2654435761ULL);
    for (int i = 0; i < 6; i++) {
      v ^= v >> 12; v ^= v << 25; v ^= v >> 27;
      b[i] = (unsigned char)((v * 2685821657736338717ULL) >> 56);
    }
  }
  snprintf(out, 17, "%02x%02x%02x%02x%02x%02x", b[0], b[1], b[2], b[3], b[4], b[5]);
}

int lms_subsonic_url(const char *base, const char *usuario, const char *senha,
                     const char *salt, const char *metodo, const char *extra,
                     char *dst, size_t n) {
  char u[160], comb[320], tok[33], b[256], rndSalt[17];
  const char *sUse;
  size_t blen;
  if (!base || !base[0] || !usuario || !usuario[0] || !metodo || !metodo[0] || !dst || n < 32) return 0;
  snprintf(b, sizeof b, "%s", base);
  blen = strlen(b);
  while (blen > 0 && b[blen - 1] == '/') b[--blen] = 0;
  if (strncmp(b, "http://", 7) && strncmp(b, "https://", 8)) return 0;
  lms_url_enc(usuario, u, sizeof u);
  if (salt && salt[0]) sUse = salt;
  else { lms_subsonic_salt(rndSalt); sUse = rndSalt; }
  snprintf(comb, sizeof comb, "%s%s", senha ? senha : "", sUse);
  lms_md5_hex(comb, tok);
  if (extra && extra[0])
    snprintf(dst, n, "%s/rest/%s.view?u=%s&t=%s&s=%s&v=1.16.1&c=NuvioLegacy&f=json&%s",
             b, metodo, u, tok, sUse, extra);
  else
    snprintf(dst, n, "%s/rest/%s.view?u=%s&t=%s&s=%s&v=1.16.1&c=NuvioLegacy&f=json",
             b, metodo, u, tok, sUse);
  return 1;
}

int lms_subsonic_ping_ok(const char *json) {
  char st[16] = "";
  if (!json) return 0;
  const char *r = strstr(json, "\"subsonic-response\"");
  if (!r) return 0;
  const char *o = strchr(r, '{');
  if (!o) return 0;
  const char *f = js_fim(o);
  if (!f) return 0;
  return js_texto(o, f, "status", st, sizeof st) && !strcmp(st, "ok");
}

int lms_subsonic_parse_albuns(const char *json, LmsSubAlbum *out, int max) {
  int n = 0;
  if (!json || !out || max < 1) return 0;
  const char *p = js_array(json, NULL, "album");
  while (p && n < max) {
    const char *f = js_fim(p);
    if (!f || *p != '{') break;
    memset(&out[n], 0, sizeof out[0]);
    js_texto(p, f, "id", out[n].id, sizeof out[0].id);
    if (!js_texto(p, f, "name", out[n].nome, sizeof out[0].nome))
      js_texto(p, f, "title", out[n].nome, sizeof out[0].nome);
    js_texto(p, f, "artist", out[n].artista, sizeof out[0].artista);
    js_texto(p, f, "coverArt", out[n].capaId, sizeof out[0].capaId);
    out[n].faixas = (int)js_num(p, f, "songCount", 0);
    out[n].duracao = (int)js_num(p, f, "duration", 0);
    out[n].ano = (int)js_num(p, f, "year", 0);
    if (out[n].id[0] && out[n].nome[0]) n++;
    p = js_prox(f);
  }
  return n;
}

int lms_subsonic_parse_faixas(const char *json, LmsSubFaixa *out, int max) {
  int n = 0;
  if (!json || !out || max < 1) return 0;
  const char *p = js_array(json, NULL, "song");
  if (!p) p = js_array(json, NULL, "entry");
  while (p && n < max) {
    const char *f = js_fim(p);
    if (!f || *p != '{') break;
    memset(&out[n], 0, sizeof out[0]);
    js_texto(p, f, "id", out[n].id, sizeof out[0].id);
    js_texto(p, f, "title", out[n].titulo, sizeof out[0].titulo);
    js_texto(p, f, "artist", out[n].artista, sizeof out[0].artista);
    js_texto(p, f, "album", out[n].album, sizeof out[0].album);
    js_texto(p, f, "coverArt", out[n].capaId, sizeof out[0].capaId);
    js_texto(p, f, "suffix", out[n].sufixo, sizeof out[0].sufixo);
    js_texto(p, f, "albumId", out[n].albumId, sizeof out[0].albumId);
    out[n].disco = (int)js_num(p, f, "discNumber", 0);
    out[n].faixa = (int)js_num(p, f, "track", 0);
    out[n].duracao = (int)js_num(p, f, "duration", 0);
    out[n].kbps = (int)js_num(p, f, "bitRate", 0);
    out[n].bits = (int)js_num(p, f, "bitDepth", 0);
    out[n].hz = (int)js_num(p, f, "samplingRate", 0);
    out[n].canais = (int)js_num(p, f, "channelCount", 2);
    if (out[n].id[0] && out[n].titulo[0]) n++;
    p = js_prox(f);
  }
  return n;
}

// --- Romanizacao (Hangul, Kana, Cirilico) -----------------------------------------
static uint32_t utf8Ler(const unsigned char **p) {
  const unsigned char *s = *p;
  if (!*s) return 0;
  if (*s < 0x80) { *p = s + 1; return *s; }
  if ((*s & 0xE0) == 0xC0 && s[1]) {
    *p = s + 2; return ((uint32_t)(s[0] & 0x1F) << 6) | (s[1] & 0x3F);
  }
  if ((*s & 0xF0) == 0xE0 && s[1] && s[2]) {
    *p = s + 3;
    return ((uint32_t)(s[0] & 0x0F) << 12) | ((uint32_t)(s[1] & 0x3F) << 6) | (s[2] & 0x3F);
  }
  if ((*s & 0xF8) == 0xF0 && s[1] && s[2] && s[3]) {
    *p = s + 4;
    return ((uint32_t)(s[0] & 0x07) << 18) | ((uint32_t)(s[1] & 0x3F) << 12) |
           ((uint32_t)(s[2] & 0x3F) << 6) | (s[3] & 0x3F);
  }
  *p = s + 1;
  return *s;
}

static void addStr(char *dst, size_t n, size_t *pos, const char *s) {
  while (*s && *pos + 1 < n) dst[(*pos)++] = *s++;
}

static const char *kanaRomaji(uint32_t cp) {
  if (cp >= 0x30A1 && cp <= 0x30F6) cp -= 0x60; // Katakana -> Hiragana
  static const char *const K[96] = {
    "a","a","i","i","u","u","e","e","o","o",
    "ka","ga","ki","gi","ku","gu","ke","ge","ko","go",
    "sa","za","shi","ji","su","zu","se","ze","so","zo",
    "ta","da","chi","ji","tsu","tsu","zu","te","de","to","do",
    "na","ni","nu","ne","no",
    "ha","ba","pa","hi","bi","pi","fu","bu","pu","he","be","pe","ho","bo","po",
    "ma","mi","mu","me","mo",
    "ya","ya","yu","yu","yo","yo",
    "ra","ri","ru","re","ro",
    "wa","wa","wi","we","wo","n","vu","ka","ke"
  };
  if (cp >= 0x3041 && cp <= 0x3096) return K[cp - 0x3041];
  if (cp == 0x30FC) return "-";
  return NULL;
}

void lms_romanizar(const char *src, char *dst, size_t n) {
  static const char *const HI[19] = {
    "g","kk","n","d","tt","r","m","b","pp","s","ss","","j","jj","ch","k","t","p","h"
  };
  static const char *const HM[21] = {
    "a","ae","ya","yae","eo","e","yeo","ye","o","wa","wae","oe","yo","u","wo","we","wi","yu","eu","ui","i"
  };
  static const char *const HF[28] = {
    "","k","k","k","n","n","n","t","l","l","l","l","l","l","l","l","m","p","p","t","t","ng","t","t","k","t","p","t"
  };
  static const char *const CYR[32] = {
    "a","b","v","g","d","e","zh","z","i","y","k","l","m","n","o","p",
    "r","s","t","u","f","kh","ts","ch","sh","shch","","y","","e","yu","ya"
  };
  const unsigned char *p = (const unsigned char *)(src ? src : "");
  size_t pos = 0;
  if (!dst || n < 1) return;
  dst[0] = 0;
  while (*p && pos + 1 < n) {
    const unsigned char *antes = p;
    uint32_t cp = utf8Ler(&p);
    if (cp >= 0xAC00 && cp <= 0xD7A3) {
      uint32_t s = cp - 0xAC00;
      addStr(dst, n, &pos, HI[s / 588]);
      addStr(dst, n, &pos, HM[(s % 588) / 28]);
      addStr(dst, n, &pos, HF[s % 28]);
    } else if ((cp >= 0x3041 && cp <= 0x3096) || (cp >= 0x30A1 && cp <= 0x30F6) || cp == 0x30FC) {
      const char *rm = kanaRomaji(cp);
      if (rm) addStr(dst, n, &pos, rm);
    } else if (cp >= 0x0410 && cp <= 0x042F) {
      const char *rm = CYR[cp - 0x0410];
      if (rm[0]) {
        char cap[6];
        snprintf(cap, sizeof cap, "%s", rm);
        cap[0] = (char)toupper((unsigned char)cap[0]);
        addStr(dst, n, &pos, cap);
      }
    } else if (cp >= 0x0430 && cp <= 0x044F) {
      addStr(dst, n, &pos, CYR[cp - 0x0430]);
    } else if (cp == 0x0401) {
      addStr(dst, n, &pos, "Yo");
    } else if (cp == 0x0451) {
      addStr(dst, n, &pos, "yo");
    } else {
      size_t bytes = (size_t)(p - antes);
      if (pos + bytes < n) { memcpy(dst + pos, antes, bytes); pos += bytes; }
    }
  }
  dst[pos] = 0;
}

// --- Offsets por musica -----------------------------------------------------------
void lms_offsets_ler(const char *texto, LmsOffsets *o) {
  const char *p = texto;
  if (!o) return;
  memset(o, 0, sizeof *o);
  if (!texto) return;
  while (*p && o->n < LMS_OFF_MAX) {
    const char *fim = p, *tab;
    char sep;
    while (*fim && *fim != '\n' && *fim != '\r') fim++;
    tab = memchr(p, '\t', (size_t)(fim - p));
    if (tab && tab > p && tab + 1 < fim) {
      size_t idLen = (size_t)(tab - p);
      if (idLen >= sizeof o->v[0].id) idLen = sizeof o->v[0].id - 1;
      char *endp = NULL;
      long ms = strtol(tab + 1, &endp, 10);
      if (endp && endp > tab + 1 && endp <= fim) {
        if (ms < -5000) ms = -5000;
        if (ms > 5000) ms = 5000;
        memcpy(o->v[o->n].id, p, idLen);
        o->v[o->n].id[idLen] = 0;
        o->v[o->n].ms = (int)ms;
        o->n++;
      }
    }
    sep = *fim;
    p = sep ? fim + 1 : fim;
    if (sep == '\r' && *p == '\n') p++;
  }
}

void lms_offsets_gravar(const LmsOffsets *o, char *dst, size_t n) {
  size_t pos = 0;
  if (!dst || n < 1) return;
  dst[0] = 0;
  if (!o) return;
  for (int i = 0; i < o->n && pos + 80 < n; i++) {
    if (!o->v[i].id[0] || o->v[i].ms == 0) continue;
    pos += (size_t)snprintf(dst + pos, n - pos, "%s\t%d\n", o->v[i].id, o->v[i].ms);
  }
}

int lms_offsets_obter(const LmsOffsets *o, const char *id) {
  if (!o || !id || !id[0]) return 0;
  for (int i = 0; i < o->n; i++) if (!strcmp(o->v[i].id, id)) return o->v[i].ms;
  return 0;
}

void lms_offsets_definir(LmsOffsets *o, const char *id, int ms) {
  if (!o || !id || !id[0]) return;
  if (ms < -5000) ms = -5000;
  if (ms > 5000) ms = 5000;
  for (int i = 0; i < o->n; i++) {
    if (!strcmp(o->v[i].id, id)) { o->v[i].ms = ms; return; }
  }
  if (o->n < LMS_OFF_MAX) {
    snprintf(o->v[o->n].id, sizeof o->v[0].id, "%s", id);
    o->v[o->n].ms = ms;
    o->n++;
  } else {
    memmove(&o->v[0], &o->v[1], sizeof o->v[0] * (LMS_OFF_MAX - 1));
    snprintf(o->v[LMS_OFF_MAX - 1].id, sizeof o->v[0].id, "%s", id);
    o->v[LMS_OFF_MAX - 1].ms = ms;
  }
}

// --- Hardware: navegacao das teclas ------------------------------------------------
int lms_hw_nav(int foco, int dir, int emLinhas, int barra, int *novo) {
  if (foco < 0 || foco > 7) foco = 1;
  int lin = foco / 4, col = foco % 4;
  *novo = foco;
  switch (dir) {
    case LMS_HW_CIMA:
      if (emLinhas && lin == 1) { *novo = foco - 4; return LMS_HW_FICA; }
      return LMS_HW_TOPO;
    case LMS_HW_BAIXO:
      if (emLinhas && lin == 0) { *novo = foco + 4; return LMS_HW_FICA; }
      return barra ? LMS_HW_BARRA : LMS_HW_FICA;
    case LMS_HW_ESQ:
      if (emLinhas ? col > 0 : foco > 0) *novo = foco - 1;
      return LMS_HW_FICA;
    default:
      if (emLinhas ? col < 3 : foco < 7) *novo = foco + 1;
      return LMS_HW_FICA;
  }
}

// --- Sons mecanicos ------------------------------------------------------------------
// Ruido de um LCG (deterministico: o mesmo som em todo aparelho), filtros de um
// polo e tons que decaem. Nada de tabela: ~17 mil amostras no total.
static unsigned somSemente;
static float somRuido(void) {
  somSemente = somSemente * 1664525u + 1013904223u;
  return (float)((somSemente >> 9) & 0x7FFFu) / 16383.5f - 1.0f;
}
int lms_som_mec(int id, short *out, int max) {
  static const float DUR[LMS_SOM_N] = { 0.035f, 0.16f, 0.12f, 0.45f };
  const float PI2 = 6.2831853f, hz = (float)LMS_SOM_HZ;
  if (id < 0 || id >= LMS_SOM_N || !out || max <= 0) return 0;
  int n = (int)(DUR[id] * hz);
  if (n > max) n = max;
  somSemente = 0x9E3779B9u + (unsigned)id * 7919u;
  float hpIn = 0.0f, hpOut = 0.0f, lp = 0.0f, fase = 0.0f, estalo = 0.0f;
  for (int i = 0; i < n; i++) {
    float t = (float)i / hz, r = somRuido(), v;
    if (id == LMS_SOM_CLIQUE) {
      // Estalo da tecla: ruido passa-alta que some em 2,5 ms, a mola (1,9 kHz)
      // e o corpo da tecla (420 Hz).
      float hp = r - hpIn + 0.92f * hpOut;
      hpIn = r; hpOut = hp;
      v = 0.55f * hp * expf(-t / 0.0025f) + 0.30f * sinf(PI2 * 1900.0f * t) * expf(-t / 0.006f) +
          0.25f * sinf(PI2 * 420.0f * t) * expf(-t / 0.012f);
    } else if (id == LMS_SOM_PARTE || id == LMS_SOM_PARA) {
      // Tranco do mecanismo: baque grave caindo de tom e ruido abafado; ao
      // partir, um segundo estalo aos 55 ms (o cabrestante puxando a fita).
      int parte = id == LMS_SOM_PARTE;
      float f0 = parte ? 110.0f : 85.0f, f1 = parte ? 70.0f : 48.0f, tau = parte ? 0.045f : 0.035f;
      float f = f1 + (f0 - f1) * expf(-t / 0.03f);
      fase += PI2 * f / hz;
      lp += (r - lp) * 0.12f;
      v = 0.75f * sinf(fase) * expf(-t / tau) + 0.9f * lp * expf(-t / 0.008f);
      float t2 = t - 0.055f;
      if (parte && t2 >= 0.0f)
        v += 0.25f * r * expf(-t2 / 0.003f) + 0.12f * sinf(PI2 * 1300.0f * t2) * expf(-t2 / 0.005f);
    } else {
      // Agulha pousando: baque curto de 60 Hz, chiado abafado que cai e os
      // estalos esparsos do sulco.
      fase += PI2 * 60.0f / hz;
      lp += (r - lp) * 0.25f;
      float resto = 1.0f - t / DUR[id];
      v = 0.6f * sinf(fase) * expf(-t / 0.05f) + 0.35f * lp * expf(-t / 0.012f) + 0.06f * lp * resto;
      if (r > 0.985f && t > 0.03f) estalo = 0.45f * resto;
      v += estalo * (somRuido() > 0.0f ? 1.0f : -1.0f);
      estalo *= 0.55f;
    }
    float fim = (float)(n - i) / (0.003f * hz);   // 3 ms de saida: sem estalo no corte
    if (fim < 1.0f) v *= fim;
    if (v > 1.0f) v = 1.0f;
    if (v < -1.0f) v = -1.0f;
    out[i] = (short)(v * 26000.0f);
  }
  return n;
}
static void wavU32(unsigned char *p, unsigned v) {
  p[0] = (unsigned char)(v & 255u); p[1] = (unsigned char)((v >> 8) & 255u);
  p[2] = (unsigned char)((v >> 16) & 255u); p[3] = (unsigned char)((v >> 24) & 255u);
}
void lms_wav_cabecalho(unsigned char out[44], int n) {
  unsigned dados = (unsigned)(n > 0 ? n : 0) * 2u;
  memcpy(out, "RIFF", 4); wavU32(out + 4, 36u + dados);
  memcpy(out + 8, "WAVEfmt ", 8); wavU32(out + 16, 16u);
  out[20] = 1; out[21] = 0; out[22] = 1; out[23] = 0;   // PCM, mono
  wavU32(out + 24, (unsigned)LMS_SOM_HZ); wavU32(out + 28, (unsigned)LMS_SOM_HZ * 2u);
  out[32] = 2; out[33] = 0; out[34] = 16; out[35] = 0;  // 2 bytes por quadro, 16 bits
  memcpy(out + 36, "data", 4); wavU32(out + 40, dados);
}
