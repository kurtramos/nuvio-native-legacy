// Ver premium_anim.h.
#include "premium_anim.h"
#include "ajustes.h"
#include "anim.h"
#include "perfiltv.h"

int pa_nivel(void) {
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas()) return PA_PARADO;
  if (ptv_gpu_fraca_atual() || gfx_efeitos_minimos() || gfx_efeitos_leves()) return PA_LEVE;
  return PA_RICO;
}

float pa_saida(float t) {
  float u;
  t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
  u = 1.0f - t;
  return 1.0f - u * u * u;
}

float pa_suave(float t) {
  t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
  return t * t * (3.0f - 2.0f * t);
}

float pa_entrada(Uint32 inicio, float atrasoMs, float durMs, Uint32 agora) {
  float t;
  if (!inicio || durMs <= 0.0f || pa_nivel() == PA_PARADO) return 1.0f;
  // Com sinal: `inicio` pode estar no futuro.
  t = ((float)(Sint32)(agora - inicio) - atrasoMs) / durMs;
  if (t <= 0.0f) return 0.0f;
  return pa_saida(t);
}

GfxRect pa_ken_burns(GfxRect area, Uint32 desde, Uint32 agora, float periodoMs,
                     float zoomIni, float zoomFim, float dx, float dy) {
  float e = 0.0f, s;
  if (pa_nivel() == PA_RICO && desde && periodoMs > 0.0f) {
    // Ida e volta: 0 -> 1 em `periodoMs`, 1 -> 0 no seguinte (alternate).
    Uint32 per = (Uint32)periodoMs, ms = (agora - desde) % (2u * per);
    float u = (float)ms / periodoMs;
    e = pa_suave(u <= 1.0f ? u : 2.0f - u);
  }
  s = 1.0f + zoomIni + (zoomFim - zoomIni) * e;
  return (GfxRect){ area.x + area.w * (1.0f - s) * 0.5f + dx * e,
                    area.y + area.h * (1.0f - s) * 0.5f + dy * e,
                    area.w * s, area.h * s };
}

GfxRect pa_rect_mistura(GfxRect a, GfxRect b, float t) {
  return (GfxRect){ a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t,
                    a.w + (b.w - a.w) * t, a.h + (b.h - a.h) * t };
}

GfxRect pa_rect_escala(GfxRect r, float s, float dy) {
  return (GfxRect){ r.x - r.w * (s - 1.0f) * 0.5f, r.y - r.h * (s - 1.0f) * 0.5f - dy,
                    r.w * s, r.h * s };
}

void pa_anel_contagem(float cx, float cy, float d, float frac, float a) {
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  float esp = d * 0.065f < 3.0f ? 3.0f : d * 0.065f, t = d * 0.30f;
  if (a <= 0.01f) return;
  frac = frac < 0.0f ? 0.0f : (frac > 1.0f ? 1.0f : frac);
  gfx_anel(r, 0.5f, esp, 1.0f, 1.0f, 1.0f, 0.25f * a);
  if (frac > 0.0f) gfx_arco(r, esp, 0.0f, frac, 1.0f, 1.0f, 1.0f, a);
  // O triangulo um pouco a direita do centro (o centro otico do play).
  gfx_rect((GfxRect){ cx - t * 0.40f, cy - t * 0.5f, t * 0.9f, t }, 0, GFX_PLAY, 0, 0, 0, 0.0f, 1, 1, 1, a);
}
