// Ver lmaddontela.h.
#include "lmaddontela.h"
#include "text.h"
#include <ctype.h>
#include <string.h>

void lmaddon_ladrilho(GfxRect r, const char *nome, float a) {
  static const float COR[8][3] = {
    { 0.17f, 0.37f, 0.67f }, { 0.46f, 0.23f, 0.64f }, { 0.60f, 0.30f, 0.13f }, { 0.10f, 0.45f, 0.42f },
    { 0.62f, 0.20f, 0.36f }, { 0.25f, 0.45f, 0.20f }, { 0.33f, 0.36f, 0.42f }, { 0.28f, 0.27f, 0.66f } };
  float raio = 0.30f, c[3] = { 0.19f, 0.21f, 0.25f };
  if (nome) {
    unsigned h = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)nome; *p; p++) h = (h ^ (unsigned)tolower(*p)) * 16777619u;
    memcpy(c, COR[(h >> 8) & 7u], sizeof c);
  }
  gfx_cor(r, raio, c[0], c[1], c[2], a);
  gfx_luz_canto(r, raio, r.w * 0.15f, -r.h * 0.05f, r.w * 1.1f, 1, 1, 1, 0.24f * a);
  if (r.w >= 40.0f) gfx_anel(r, raio, 1.2f, 1, 1, 1, 0.16f * a);
  if (!nome) {
    float is = r.w * 0.48f;
    gfx_icone((GfxRect){ r.x + (r.w - is) * 0.5f, r.y + (r.h - is) * 0.5f, is, is }, "aj_music", 1, 1, 1, a);
  } else {
    char l[8] = "?";
    const unsigned char *p = (const unsigned char *)nome;
    int n;
    while (*p && *p <= 32) p++;
    n = !*p ? 0 : *p < 0x80 ? 1 : *p < 0xE0 ? 2 : *p < 0xF0 ? 3 : 4;
    if (n) { memcpy(l, p, strnlen((const char *)p, (size_t)n)); l[n] = 0; if (n == 1) l[0] = (char)toupper((unsigned char)l[0]); }
    { TxtLinha t = txt_linha(r.w < 38.0f ? TXT_G20B : r.w < 60.0f ? TXT_G26B : r.w < 84.0f ? TXT_G30B : TXT_ILHA_TITULO, l, 255, 255, 255, 255);
      txt_desenhar_alpha(t, r.x + (r.w - (float)t.w) * 0.5f, r.y + (r.h - (float)t.h) * 0.5f, a); }
  }
}
