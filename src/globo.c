// See globo.h.
#include "globo.h"
#include "perfiltv.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "globo_terra.inc"
#define RAD 0.01745329f
#define N_TERRA (int)(sizeof TERRA / sizeof *TERRA)
static GLuint tex;
static int lado;
static unsigned char *px, *base;
static float uLon = 1e9f, uLat, uCor[3];
static unsigned uRev;

static void projeta(float lon, float lat, float l0, float s0, float c0, float *x, float *y, float *z) {
  float a = lat * RAD, d = (lon - l0) * RAD, ca = cosf(a), sa = sinf(a), cd = cosf(d);
  *x = ca * sinf(d); *y = c0 * sa - s0 * ca * cd; *z = s0 * sa + c0 * ca * cd;
}
int globo_onde(GfxRect r, float lon, float lat, GloboPonto p, float *x, float *y) {
  float a, b, z;
  projeta(p.lon, p.lat, lon, sinf(lat * RAD), cosf(lat * RAD), &a, &b, &z);
  *x = r.x + r.w * (0.5f + a * 0.49f); *y = r.y + r.h * (0.5f - b * 0.49f);
  return z > 0.05f;
}
float globo_gira(float de, float para, float passo) {
  float d = fmodf(para - de + 540.0f, 360.0f) - 180.0f;
  return fabsf(d) < 0.2f ? para : de + d * passo;
}
static void soma(int x, int y, const float c[3], float a) {
  unsigned char *q;
  if (x < 0 || y < 0 || x >= lado || y >= lado) return;
  q = px + ((size_t)y * (size_t)lado + (size_t)x) * 4;
  for (int i = 0; i < 3; i++) { float v = q[i] + c[i] * a * 255.0f; q[i] = v > 255.0f ? 255 : (unsigned char)v; }
}
static void ponto(float x, float y, float raio, const float c[3], float a) {
  int x0 = (int)floorf(x - raio), x1 = (int)ceilf(x + raio), y0 = (int)floorf(y - raio), y1 = (int)ceilf(y + raio);
  for (int j = y0; j <= y1; j++) for (int i = x0; i <= x1; i++) {
    float d = 1.0f - sqrtf(((float)i - x) * ((float)i - x) + ((float)j - y) * ((float)j - y)) / raio;
    if (d > 0.0f) soma(i, j, c, a * (d > 0.5f ? 1.0f : d * 2.0f));
  }
}
static void esfera(const float c[3]) {
  float R = (float)lado * 0.49f, m = ((float)lado - 1.0f) * 0.5f;
  for (int j = 0; j < lado; j++) for (int i = 0; i < lado; i++) {
    unsigned char *q = base + ((size_t)j * (size_t)lado + (size_t)i) * 4;
    float x = ((float)i - m) / R, y = ((float)j - m) / R, d = sqrtf(x * x + y * y), a = (1.0f - d) * R + 0.5f, luz, fio;
    a = a < 0.0f ? 0.0f : a > 1.0f ? 1.0f : a;
    luz = 1.0f - sqrtf((x + 0.35f) * (x + 0.35f) + (y + 0.45f) * (y + 0.45f)) / 1.25f;
    if (luz < 0.0f) luz = 0.0f;
    fio = d > 0.985f ? 0.55f : d > 0.90f ? (d - 0.90f) * 1.8f : 0.0f;      // the rim catches the light
    for (int k = 0; k < 3; k++) { float v = (0.022f + c[k] * (0.27f * luz * luz + fio)) * 255.0f; q[k] = (unsigned char)(v > 255.0f ? 255.0f : v); }
    q[3] = (unsigned char)(a * 255.0f);
  }
}
void globo_desenhar(GfxRect r, float lon, float lat, const float cor[3], const GloboPonto *luz, int n, unsigned rev) {
  int quer = ptv_gpu_fraca_atual() ? 320 : r.w * gfx_escala() > 700.0f ? 640 : 448, novo = 0;
  if (!tex || lado != quer) {
    globo_soltar();
    lado = quer; px = malloc((size_t)lado * (size_t)lado * 4); base = malloc((size_t)lado * (size_t)lado * 4);
    if (!px || !base) { globo_soltar(); return; }
    novo = 1;
  }
  if (novo || memcmp(uCor, cor, sizeof uCor)) { memcpy(uCor, cor, sizeof uCor); esfera(cor); uLon = 1e9f; }
  if (fabsf(uLon - lon) > 0.08f || fabsf(uLat - lat) > 0.08f || uRev != rev) {
    float s0 = sinf(lat * RAD), c0 = cosf(lat * RAD), R = (float)lado * 0.49f, m = ((float)lado - 1.0f) * 0.5f, e = (float)lado / 448.0f, x, y, z;
    float claro[3], t[3];
    for (int k = 0; k < 3; k++) { claro[k] = cor[k] * 0.45f + 0.55f; t[k] = cor[k] * 0.7f + 0.3f; }
    uLon = lon; uLat = lat; uRev = rev;
    memcpy(px, base, (size_t)lado * (size_t)lado * 4);
    for (int i = 0; i < N_TERRA; i++) {
      projeta(TERRA[i][0] * 0.1f, TERRA[i][1] * 0.1f, lon, s0, c0, &x, &y, &z);
      if (z > 0.02f) ponto(m + x * R, m - y * R, 1.15f * e, t, 0.12f + 0.38f * z);
    }
    for (int i = 0; i < n; i++) {
      projeta(luz[i].lon, luz[i].lat, lon, s0, c0, &x, &y, &z);
      if (z > 0.02f) { ponto(m + x * R, m - y * R, 4.2f * e, cor, 0.22f * z); ponto(m + x * R, m - y * R, 1.5f * e, claro, 0.35f + 0.6f * z); }
    }
    if (!tex) tex = gfx_tex_rgba_criar(lado, lado, px);
    else gfx_tex_rgba_mudar(tex, lado, lado, px);
  }
  { float g = r.w * 0.10f;
    GfxRect h = { r.x - g, r.y - g, r.w + 2 * g, r.h + 2 * g };
    static const float P[3] = { 0.0f, 0.80f, 1.0f };
    unsigned k = ((unsigned)(cor[0] * 255.0f) << 24) | ((unsigned)(cor[1] * 255.0f) << 16) | ((unsigned)(cor[2] * 255.0f) << 8);
    const unsigned c[3] = { k | 90, k | 70, k };
    if (!gfx_efeitos_minimos()) gfx_degrade_radial(h, 0.5f, 0.5f, 0.5f, 0.5f, 3, P, c); }
  if (tex) gfx_rect(r, tex, GFX_TEXTO, 0, 0, 0, 0, 1, 1, 1, 1);
}
void globo_soltar(void) { gfx_tex_rgba_destruir(tex); tex = 0; free(px); free(base); px = base = NULL; lado = 0; uLon = 1e9f; }
static const struct { char c[3]; short la, lo; } PAIS[] = {
  { "AE", 240, 540 }, { "AF", 340, 660 }, { "AL", 410, 200 }, { "AM", 400, 450 }, { "AR", -340, -640 }, { "AT", 475, 140 }, { "AU", -250, 1340 }, { "AZ", 403, 475 },
  { "BA", 440, 180 }, { "BD", 240, 900 }, { "BE", 508, 45 }, { "BG", 430, 250 }, { "BO", -170, -650 }, { "BR", -100, -520 }, { "BY", 530, 280 }, { "CA", 560, -1060 },
  { "CD", -30, 230 }, { "CH", 470, 80 }, { "CI", 80, -55 }, { "CL", -330, -710 }, { "CM", 60, 120 }, { "CN", 350, 1040 }, { "CO", 40, -730 }, { "CR", 100, -840 },
  { "CU", 220, -790 }, { "CY", 350, 330 }, { "CZ", 498, 155 }, { "DE", 510, 100 }, { "DK", 560, 100 }, { "DO", 190, -705 }, { "DZ", 280, 30 }, { "EC", -15, -780 },
  { "EE", 590, 260 }, { "EG", 270, 300 }, { "ES", 400, -40 }, { "ET", 90, 390 }, { "FI", 620, 260 }, { "FR", 465, 25 }, { "GB", 540, -20 }, { "GE", 420, 435 },
  { "GH", 80, -10 }, { "GR", 390, 220 }, { "GT", 155, -900 }, { "HK", 223, 1142 }, { "HN", 150, -865 }, { "HR", 452, 155 }, { "HT", 190, -725 }, { "HU", 470, 195 },
  { "ID", -50, 1170 }, { "IE", 530, -80 }, { "IL", 315, 350 }, { "IN", 220, 790 }, { "IQ", 330, 440 }, { "IR", 320, 530 }, { "IS", 650, -180 }, { "IT", 428, 128 },
  { "JM", 180, -773 }, { "JO", 310, 360 }, { "JP", 360, 1380 }, { "KE", 0, 380 }, { "KG", 415, 750 }, { "KH", 125, 1050 }, { "KR", 365, 1280 }, { "KW", 295, 477 },
  { "KZ", 480, 680 }, { "LA", 180, 1050 }, { "LB", 340, 360 }, { "LK", 70, 810 }, { "LT", 553, 240 }, { "LU", 498, 61 }, { "LV", 570, 250 }, { "LY", 270, 170 },
  { "MA", 320, -60 }, { "MD", 470, 290 }, { "ME", 427, 193 }, { "MG", -200, 470 }, { "MK", 416, 217 }, { "MM", 210, 960 }, { "MN", 460, 1050 }, { "MO", 222, 1135 },
  { "MT", 359, 144 }, { "MU", -202, 575 }, { "MX", 230, -1020 }, { "MY", 40, 1020 }, { "MZ", -180, 350 }, { "NG", 100, 80 }, { "NI", 130, -850 }, { "NL", 522, 55 },
  { "NO", 610, 90 }, { "NP", 280, 840 }, { "NZ", -410, 1740 }, { "OM", 210, 570 }, { "PA", 90, -800 }, { "PE", -100, -760 }, { "PG", -60, 1470 }, { "PH", 125, 1220 },
  { "PK", 300, 700 }, { "PL", 520, 190 }, { "PR", 182, -665 }, { "PS", 320, 352 }, { "PT", 395, -80 }, { "PY", -230, -580 }, { "QA", 253, 512 }, { "RO", 460, 250 },
  { "RS", 440, 210 }, { "RU", 580, 600 }, { "RW", -20, 300 }, { "SA", 240, 450 }, { "SE", 610, 150 }, { "SG", 14, 1038 }, { "SI", 460, 148 }, { "SK", 487, 195 },
  { "SN", 145, -145 }, { "SV", 138, -889 }, { "SY", 350, 380 }, { "TH", 150, 1010 }, { "TN", 340, 90 }, { "TR", 390, 350 }, { "TT", 105, -613 }, { "TW", 237, 1210 },
  { "TZ", -60, 350 }, { "UA", 490, 310 }, { "UG", 13, 323 }, { "US", 390, -980 }, { "UY", -330, -560 }, { "UZ", 410, 640 }, { "VE", 70, -660 }, { "VN", 160, 1075 },
  { "YE", 155, 475 }, { "ZA", -290, 240 }, { "ZM", -130, 280 }, { "ZW", -190, 300 },
};
int globo_pais(const char *cod, GloboPonto *p) {
  for (int i = 0; i < (int)(sizeof PAIS / sizeof *PAIS); i++) if (!strncmp(PAIS[i].c, cod, 2)) { p->lat = PAIS[i].la * 0.1f; p->lon = PAIS[i].lo * 0.1f; return 1; }
  return 0;
}
