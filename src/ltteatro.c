// See ltteatro.h.
#include "ltteatro.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

static float entre(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

void ltteatro_sala(float w, float h, int emPe, LttSala *s) {
  // The corners of the screen in each picture, in fractions of it (deploy/app/art/teatro).
  static const float R[2][7] = { { 0.20858f, 0.06417f, 0.58284f, 0.57985f, 0.04952f, 0.02556f, 0.01072f },
                                 { 0.17171f, 0.24957f, 0.65658f, 0.30453f, 0.02737f, 0.01895f, 0.01645f } };
  const float *r = R[emPe != 0];
  float pw = w, ph;
  if (emPe) ph = pw * 1040.0f / 864.0f;
  else {   // never taller than the page: a phone on its side keeps the whole screen in view
    ph = pw * 9.0f / 16.0f;
    if (ph > h) { ph = h; pw = ph * 16.0f / 9.0f; }
  }
  s->sala = (LttRet){ (w - pw) * 0.5f, 0.0f, pw, ph };
  s->tela = (LttRet){ s->sala.x + pw * r[0], ph * r[1], pw * r[2], ph * r[3] };
  s->topo = s->tela.h * r[4]; s->base = s->tela.h * r[5]; s->lado = s->tela.w * r[6];
}

void ltteatro_luz(const unsigned char c[16 * 16 * 4], float esq[3], float dir[3]) {
  float *o[2] = { esq, dir };
  for (int k = 0; k < 2; k++) {
    float s[3] = { 0, 0, 0 }, t = 0.0f, mx, md, q;
    for (int y = 2; y < 14; y++)   // rows 0, 1, 14 and 15 are the bars of a 4:3 thumbnail
      for (int x = 0; x < 16; x++) {
        const unsigned char *p = c + (y * 16 + x) * 4;
        float v[3] = { p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f };
        float a = fmaxf(v[0], fmaxf(v[1], v[2])), b = fminf(v[0], fminf(v[1], v[2]));
        float d = k ? (float)x / 15.0f : 1.0f - (float)x / 15.0f;
        float w = d * d * (0.05f + a * a + 1.5f * (a - b)) * (float)p[3] / 255.0f;
        for (int i = 0; i < 3; i++) s[i] += v[i] * v[i] * w;
        t += w;
      }
    if (t < 0.0001f) t = 1.0f;
    for (int i = 0; i < 3; i++) s[i] = sqrtf(s[i] / t);
    md = (s[0] + s[1] + s[2]) / 3.0f;
    for (int i = 0; i < 3; i++) s[i] = fmaxf(0.0f, md + (s[i] - md) * 1.5f);   // light on a wall reads paler
    mx = fmaxf(s[0], fmaxf(s[1], s[2]));
    q = mx > 0.001f ? entre(entre(mx * 1.6f, 0.0f, 0.86f) / mx, 0.0f, 1.6f) : 0.0f;
    for (int i = 0; i < 3; i++) o[k][i] = entre(s[i] * q, 0.0f, 1.0f);
  }
}

float ltteatro_tira(int n, int atual, float larg, float vao, float mn, float *x, float *w) {
  const float cheio = 2.4f;
  float un, px = 0.0f, peso = (float)n + (atual >= 0 && atual < n ? cheio - 1.0f : 0.0f);
  if (n <= 0) return 0.0f;
  un = fmaxf((larg - vao * (float)(n - 1)) / peso, mn);
  for (int i = 0; i < n; i++) { x[i] = px; w[i] = i == atual ? un * cheio : un; px += w[i] + vao; }
  return px - vao;
}
float ltteatro_capitulo_frac(const double *ini, int n, int i, double dur, double pos) {
  double a, b;
  if (i < 0 || i >= n) return 0.0f;
  a = ini[i]; b = i + 1 < n ? ini[i + 1] : dur;
  return b <= a ? 0.0f : entre((float)((pos - a) / (b - a)), 0.0f, 1.0f);
}
float ltteatro_rolar(float rol, float x, float w, float vis, float total, float folga) {
  if (x + w + folga > rol + vis) rol = x + w + folga - vis;
  if (x - folga < rol) rol = x - folga;
  if (rol > total - vis) rol = total - vis;
  return rol < 0.0f ? 0.0f : rol;
}
int ltteatro_seguir(int n, int atual, int *out, int max) {
  int k = 0;
  if (atual < 0 || atual >= n) atual = -1;
  for (int i = 1; i <= n && k < max; i++) {
    int j = atual < 0 ? i - 1 : (atual + i) % n;
    if (j != atual) out[k++] = j;
  }
  return k;
}
void ltteatro_compor(const unsigned char *n, const unsigned char *c, int px,
                     const unsigned char esq[3], const unsigned char dir[3], unsigned char *rgba) {
  while (px-- > 0) {
    for (int k = 0; k < 3; k++) {
      int v = n[k] + (c[0] * esq[k] + c[1] * dir[k]) / 255;
      *rgba++ = (unsigned char)(v > 255 ? 255 : v);
    }
    *rgba++ = 255; n += 3; c += 3;
  }
}

#ifndef LTTEATRO_SO_CONTAS
#include "gfx.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>
#include <stdio.h>

#define ENTRA 650.0f
typedef struct { unsigned tex, ger; int emPe; unsigned char cor[6]; } Quadro;
static Quadro atual, velho;
static unsigned desde;
static SDL_mutex *trava;
// The two layers stay in memory while the screen is open (the thread is their only user while it
// runs): a new colour then costs a few milliseconds and no file.
static struct { int emPe, f, w, h; unsigned char *n, *c; } camada;
static struct { int estado, emPe, f, w, h, largar; unsigned char cor[6], *px; } ped;   // 0 idle, 1 painting, 2 painted
static unsigned falhouEm, usoEm;
static struct { unsigned t[4], ger; int emPe, ok; } masc = { .ger = ~0u };

// The layer `f` times smaller, RGB without row padding.
static unsigned char *ler(const char *rel, int f, int *w, int *h) {
  char p[1024];
  SDL_Surface *s, *r;
  unsigned char *d;
  gfx_arte_caminho(rel, p, sizeof p);
  if (!(s = IMG_Load(p))) return NULL;
  r = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_RGB24, 0);
  SDL_FreeSurface(s);
  if (!r) return NULL;
  *w = r->w / f; *h = r->h / f;
  if ((d = malloc((size_t)*w * *h * 3)))
    for (int y = 0; y < *h; y++) for (int x = 0; x < *w; x++) for (int k = 0; k < 3; k++) {
      int t = 0;
      for (int j = 0; j < f; j++) for (int i = 0; i < f; i++)
        t += ((const unsigned char *)r->pixels)[(size_t)(y * f + j) * r->pitch + (size_t)(x * f + i) * 3 + k];
      d[((size_t)y * *w + x) * 3 + k] = (unsigned char)(t / (f * f));
    }
  SDL_FreeSurface(r);
  return d;
}
static void largarCamada(void) { free(camada.n); free(camada.c); memset(&camada, 0, sizeof camada); }
static int SDLCALL fio(void *arg) {
  unsigned char *px = NULL;
  (void)arg;
  if (!camada.n || camada.emPe != ped.emPe || camada.f != ped.f) {
    int w = 0, h = 0, w2 = 0, h2 = 0;
    largarCamada();
    camada.n = ler(ped.emPe ? "teatro/sala-pe.jpg" : "teatro/sala.jpg", ped.f, &w, &h);
    camada.c = ler(ped.emPe ? "teatro/sala-pe-cor.jpg" : "teatro/sala-cor.jpg", ped.f, &w2, &h2);
    if (!camada.n || !camada.c || w != w2 || h != h2) largarCamada();
    else { camada.emPe = ped.emPe; camada.f = ped.f; camada.w = w; camada.h = h; }
  }
  if (camada.n && (px = malloc((size_t)camada.w * camada.h * 4)))
    ltteatro_compor(camada.n, camada.c, camada.w * camada.h, ped.cor, ped.cor + 3, px);
  SDL_LockMutex(trava);
  ped.px = px; ped.w = camada.w; ped.h = camada.h; ped.estado = 2;
  SDL_UnlockMutex(trava);
  return 0;
}
static void apagar(Quadro *q) {
  if (q->tex && q->ger == gfx_ctx_geracao()) gfx_tex_rgba_destruir(q->tex);
  memset(q, 0, sizeof *q);
}

unsigned ltteatro_textura(int emPe, const float esq[3], const float dir[3], unsigned agora, int semEntrada,
                          unsigned *antes, float *mix) {
  unsigned char cor[6];
  int f = gfx_efeitos_minimos() ? 2 : 1;   // weak devices: a quarter of the memory
  *antes = 0; *mix = 1.0f; usoEm = agora | 1u;
  emPe = emPe != 0;
  if (!trava && !(trava = SDL_CreateMutex())) return 0;
  for (int i = 0; i < 6; i++) {   // in steps: almost the same colour is the same picture
    float v = i < 3 ? esq[i] : dir[i - 3];
    cor[i] = (unsigned char)((int)(entre(v, 0.0f, 1.0f) * 31.0f + 0.5f) * 255 / 31);
  }
  if (atual.tex && atual.ger != gfx_ctx_geracao()) { memset(&atual, 0, sizeof atual); memset(&velho, 0, sizeof velho); }
  if (velho.tex && (semEntrada || (float)(agora - desde) > ENTRA)) apagar(&velho);
  SDL_LockMutex(trava);
  if (ped.estado == 2) {
    if (ped.px && !ped.largar) {
      unsigned t = gfx_tex_rgba_criar(ped.w, ped.h, ped.px);
      if (t) {
        apagar(&velho);
        if (atual.emPe == ped.emPe && !semEntrada) velho = atual; else apagar(&atual);
        atual.tex = t; atual.ger = gfx_ctx_geracao(); atual.emPe = ped.emPe;
        memcpy(atual.cor, ped.cor, sizeof atual.cor);
        desde = agora;
      } else falhouEm = agora | 1u;
    } else if (!ped.px) falhouEm = agora | 1u;
    free(ped.px); ped.px = NULL;
    ped.estado = ped.largar = 0;
  }
  if (ped.estado == 0 && (!falhouEm || agora - falhouEm > 5000u) && !velho.tex &&
      (!atual.tex || atual.emPe != emPe || memcmp(atual.cor, cor, sizeof cor))) {
    SDL_Thread *t;
    ped.emPe = emPe; ped.f = f; memcpy(ped.cor, cor, sizeof cor);
    ped.estado = 1; falhouEm = 0;
    if ((t = SDL_CreateThread(fio, "ltteatro", NULL))) SDL_DetachThread(t);
    else { ped.estado = 0; falhouEm = agora | 1u; }
  }
  SDL_UnlockMutex(trava);
  if (!atual.tex || atual.emPe != emPe) return 0;
  *antes = velho.tex;
  *mix = semEntrada ? 1.0f : entre((float)(agora - desde) / ENTRA, 0.0f, 1.0f);
  return atual.tex;
}
int ltteatro_mascaras(int emPe, unsigned t[4]) {
  static const char *const nome[4] = { "topo", "base", "esq", "dir" };
  emPe = emPe != 0;
  if (masc.ger != gfx_ctx_geracao() || masc.emPe != emPe) {
    if (masc.ger == gfx_ctx_geracao()) for (int i = 0; i < 4; i++) if (masc.t[i]) gfx_tex_rgba_destruir(masc.t[i]);
    memset(&masc, 0, sizeof masc);
    masc.ger = gfx_ctx_geracao(); masc.emPe = emPe; masc.ok = 1;
    for (int i = 0; i < 4; i++) {
      char rel[64], p[1024];
      SDL_Surface *s, *r = NULL;
      snprintf(rel, sizeof rel, "teatro/sala%s-%s.png", emPe ? "-pe" : "", nome[i]);
      gfx_arte_caminho(rel, p, sizeof p);
      if ((s = IMG_Load(p))) { r = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_RGBA32, 0); SDL_FreeSurface(s); }
      if (r && r->pitch == r->w * 4) masc.t[i] = gfx_tex_rgba_criar(r->w, r->h, r->pixels);
      if (r) SDL_FreeSurface(r);
      if (!masc.t[i]) masc.ok = 0;
    }
  }
  memcpy(t, masc.t, sizeof masc.t);
  return masc.ok;
}
static void soltar(void) {
  if (masc.ok || masc.t[0]) {
    if (masc.ger == gfx_ctx_geracao()) for (int i = 0; i < 4; i++) if (masc.t[i]) gfx_tex_rgba_destruir(masc.t[i]);
    memset(&masc, 0, sizeof masc);
    masc.ger = ~0u;
  }
  if (!trava || (!atual.tex && !velho.tex && !camada.n && !ped.estado)) { usoEm = 0; return; }
  apagar(&atual); apagar(&velho);
  SDL_LockMutex(trava);
  if (ped.estado == 1) ped.largar = 1;   // the next call finds it finished
  else {
    free(ped.px); ped.px = NULL; ped.estado = ped.largar = 0;
    largarCamada();
    usoEm = 0;
  }
  SDL_UnlockMutex(trava);
}
void ltteatro_passo(unsigned agora) { if (usoEm && (int)(agora - usoEm) > 3000) soltar(); }
#endif
