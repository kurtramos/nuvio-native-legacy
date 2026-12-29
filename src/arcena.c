// See arcena.h.
#include "arcena.h"
#include "jogos.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void arcena_compor(const unsigned char *n, const unsigned char *c, int w, int linhas, int f,
                   const unsigned char casa[3], const unsigned char fora[3], unsigned char *rgba) {
  int sw = w / f, sh = linhas / f, q = f * f;
  for (int y = 0; y < sh; y++)
    for (int x = 0; x < sw; x++) {
      int s[3] = { 0, 0, 0 }, la = 0, lb = 0;
      for (int j = 0; j < f; j++) {
        const unsigned char *pn = n + ((size_t)(y * f + j) * w + x * f) * 3, *pc = c + ((size_t)(y * f + j) * w + x * f) * 3;
        for (int i = 0; i < f; i++, pn += 3, pc += 3) { s[0] += pn[0]; s[1] += pn[1]; s[2] += pn[2]; la += pc[0]; lb += pc[1]; }
      }
      for (int k = 0; k < 3; k++) {
        int v = (s[k] + (la * casa[k] + lb * fora[k]) / 255) / q;
        *rgba++ = (unsigned char)(v > 255 ? 255 : v);
      }
      *rgba++ = 255;
    }
}

int arcena_lugar(int esporte) {
  switch (esporte) {
    case JG_ESP_BASQUETE:  return ARCENA_QUADRA;
    case JG_ESP_HOQUEI:    return ARCENA_GELO;
    case JG_ESP_FUTEBOL:   return ARCENA_CAMPO;
    case JG_ESP_AMERICANO: return ARCENA_AMERICANO;
    case JG_ESP_BEISEBOL: case JG_ESP_CRIQUETE: return ARCENA_GRAMA;
    default: return ARCENA_LISO;
  }
}
float arcena_aspecto(int lugar, int emPe) {
  if (lugar == ARCENA_ANTES) return 1280.0f / 648.0f;
  if (lugar == ARCENA_CAPA_PE) return 640.0f / 1344.0f;
  return emPe && lugar < ARCENA_ANTES ? 864.0f / 1040.0f : 1280.0f / 720.0f;
}
ArcQuadro arcena_quadro(int lugar, int emPe) {
  int estadio = lugar >= ARCENA_CAMPO && lugar <= ARCENA_GRAMA;
  if (emPe) return estadio ? (ArcQuadro){ 0.2936f, 0.0539f, 0.4074f, 0.1747f } : (ArcQuadro){ 0.2317f, 0.0308f, 0.5280f, 0.2603f };
  return estadio ? (ArcQuadro){ 0.3799f, 0.0718f, 0.2381f, 0.1344f } : (ArcQuadro){ 0.2927f, 0.0919f, 0.4102f, 0.2737f };
}
void arcena_projetar(float x, float alt, float z, float *fx, float *fy) {
  // The camera of the pictures "cestas" and "cestas-gelo" (projection * view, column order).
  static const float M[16] = { 2.4364552f, 0, 0, 0, 0, 2.8344171f, -0.7570093f, -0.7561687f,
                               0, -3.2753264f, -0.6551042f, -0.6543767f, 0, 19.6519584f, 140.6184216f, 141.4617104f };
  float w = M[7] * alt + M[11] * z + M[15];
  if (w < 1.0f) w = 1.0f;
  *fx = (M[0] * x / w + 1.0f) * 0.5f;
  *fy = (1.0f - (M[5] * alt + M[9] * z + M[13]) / w) * 0.5f;
}

#ifndef ARCENA_SO_CONTAS
#include "gfx.h"
#include <SDL2/SDL.h>
#include <SDL2/SDL_image.h>

#define ARC_N 12
typedef struct {
  int uso, lugar, emPe, f, linhas;      // linhas = rows of the picture that are kept
  unsigned char casa[3], fora[3];
  int estado;                           // 0 waiting, 1 painting, 2 painted, 3 on the GPU, 4 failed
  unsigned tex, ger, usadoEm, desde;
  int troca;                            // another picture of the same place was shown meanwhile: no entrance
  unsigned mini, miniGer; int semMini;  // the small picture (<place>-mini.jpg) shown while the large one is painted
  unsigned char *px; int w, h;
} ArcItem;
static ArcItem it[ARC_N];
static SDL_mutex *trava;
static int pintando;                    // one picture at a time
static unsigned epoca;                  // arcena_soltar throws away what is still being painted
static const char *const NOME[ARCENA_N] = { "quadra", "gelo", "liso", "campo", "americano", "grama", "antes", "cestas", "cestas-gelo", "capa", "capa-pe" };

static SDL_Surface *abrir(const char *rel) {
  char p[1024];
  SDL_Surface *s, *r;
  gfx_arte_caminho(rel, p, sizeof p);
  if (!(s = IMG_Load(p))) return NULL;
  r = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_RGB24, 0);
  SDL_FreeSurface(s);
  return r;
}
static unsigned char *juntar(const SDL_Surface *s, int linhas) {   // without the row padding
  unsigned char *d = malloc((size_t)s->w * linhas * 3);
  if (d) for (int y = 0; y < linhas; y++) memcpy(d + (size_t)y * s->w * 3, (const char *)s->pixels + (size_t)y * s->pitch, (size_t)s->w * 3);
  return d;
}
typedef struct { int i; unsigned epoca; ArcItem q; } ArcPedido;
static int SDLCALL fio(void *arg) {
  ArcPedido *p = arg;
  char a[96], b[96];
  const char *pe = p->q.emPe ? "-pe" : "";
  SDL_Surface *n, *c;
  unsigned char *pn = NULL, *pc = NULL, *px = NULL;
  int w = 0, h = 0;
  snprintf(a, sizeof a, "arena/%s%s.jpg", NOME[p->q.lugar], pe);
  snprintf(b, sizeof b, "arena/%s%s-cor.jpg", NOME[p->q.lugar], pe);
  n = abrir(a); c = abrir(b);
  if (n && c && n->w == c->w && n->h == c->h) {
    int lin = p->q.linhas < n->h ? p->q.linhas : n->h;
    pn = juntar(n, lin); pc = juntar(c, lin);
    w = n->w / p->q.f; h = lin / p->q.f;
    px = pn && pc && w > 0 && h > 0 ? malloc((size_t)w * h * 4) : NULL;
    if (px) arcena_compor(pn, pc, n->w, lin, p->q.f, p->q.casa, p->q.fora, px);
  }
  free(pn); free(pc); SDL_FreeSurface(n); SDL_FreeSurface(c);
  SDL_LockMutex(trava);
  pintando = 0;
  if (p->epoca == epoca) { it[p->i].px = px; it[p->i].w = w; it[p->i].h = h; it[p->i].estado = px ? 2 : 4; }
  else free(px);
  SDL_UnlockMutex(trava);
  free(p);
  return 0;
}
static void esvaziar(ArcItem *q) {
  if (q->tex && q->ger == gfx_ctx_geracao()) gfx_tex_rgba_destruir(q->tex);
  if (q->mini && q->miniGer == gfx_ctx_geracao()) gfx_tex_rgba_destruir(q->mini);
  free(q->px);
  memset(q, 0, sizeof *q);
}

// The large picture takes seconds on a weak box. The small one (a quarter of each side, 5-20 KB) is read and
// mixed right here in the first frame, so the page never opens black. GL thread.
static unsigned miniatura(ArcItem *q) {
  char a[96], b[96];
  const char *pe = q->emPe ? "-pe" : "";
  SDL_Surface *n, *c;
  if (q->mini && q->miniGer == gfx_ctx_geracao()) return q->mini;
  if (q->semMini) return 0;
  q->mini = 0; q->semMini = 1;
  snprintf(a, sizeof a, "arena/%s%s-mini.jpg", NOME[q->lugar], pe);
  snprintf(b, sizeof b, "arena/%s%s-cor-mini.jpg", NOME[q->lugar], pe);
  n = abrir(a); c = abrir(b);
  if (n && c && n->w == c->w && n->h == c->h) {
    int lin = q->linhas / 4 < n->h ? q->linhas / 4 : n->h;
    unsigned char *pn = juntar(n, lin), *pc = juntar(c, lin), *px = malloc((size_t)n->w * lin * 4);
    if (pn && pc && px) {
      arcena_compor(pn, pc, n->w, lin, 1, q->casa, q->fora, px);
      q->mini = gfx_tex_rgba_criar(n->w, lin, px);
      q->miniGer = gfx_ctx_geracao();
      if (q->mini) q->semMini = 0;
    }
    free(pn); free(pc); free(px);
  }
  SDL_FreeSurface(n); SDL_FreeSurface(c);
  return q->mini;
}

unsigned arcena_obter(int lugar, int emPe, float asp, float largPx, const float *casa, const float *fora,
                      unsigned agora, int semEntrada, float *alfa) {
  ArcItem q, *a = NULL;
  int larg = lugar == ARCENA_CAPA_PE ? 640 : emPe && lugar < ARCENA_ANTES ? 864 : 1280, alt = (int)((float)larg / arcena_aspecto(lugar, emPe) + 0.5f);
  unsigned tex = 0;
  if (alfa) *alfa = 0.0f;
  if (lugar < 0 || lugar >= ARCENA_N || asp <= 0.0f) return 0;
  if (!trava && !(trava = SDL_CreateMutex())) return 0;
  memset(&q, 0, sizeof q);
  q.lugar = lugar; q.emPe = emPe && lugar < ARCENA_ANTES;
  q.f = largPx > 1.0f ? (int)((float)larg * 1.15f / largPx) : 1;
  if (q.f < 1) q.f = 1;
  if (q.f > 4) q.f = 4;
  if (gfx_efeitos_minimos() && q.f < 2) q.f = 2;   // weak devices: a quarter of the memory
  q.linhas = ((int)((float)larg / asp) + 4) / 12 * 12;
  if (q.linhas > alt || q.linhas < 12) q.linhas = alt / 12 * 12;
  for (int k = 0; k < 3; k++) {
    q.casa[k] = (unsigned char)(fmaxf(0.0f, fminf(1.0f, casa[k])) * 255.0f + 0.5f);
    q.fora[k] = (unsigned char)(fmaxf(0.0f, fminf(1.0f, fora[k])) * 255.0f + 0.5f);
  }
  SDL_LockMutex(trava);
  for (int i = 0; i < ARC_N && !a; i++)
    if (it[i].uso && it[i].lugar == q.lugar && it[i].emPe == q.emPe && it[i].f == q.f && it[i].linhas == q.linhas &&
        !memcmp(it[i].casa, q.casa, 3) && !memcmp(it[i].fora, q.fora, 3)) a = &it[i];
  if (a && a->estado == 3 && a->ger != gfx_ctx_geracao()) { memset(a, 0, sizeof *a); a = NULL; }   // the context died with it
  if (!a) {   // a free place, else the one not used for the longest time (never the one being painted)
    int big = 0, v = -1;
    for (int i = 0; i < ARC_N; i++) big += it[i].uso && it[i].f == 1;
    for (int i = 0; i < ARC_N; i++) {
      if (it[i].estado == 1) continue;
      if (q.f == 1 && big >= 3 && (!it[i].uso || it[i].f != 1)) continue;   // three large pictures at most (11 MB)
      if (!it[i].uso) { v = i; break; }
      if (it[i].usadoEm == agora) continue;                                // on the screen now
      if (v < 0 || (int)(it[i].usadoEm - it[v].usadoEm) < 0) v = i;
    }
    if (v >= 0) { esvaziar(&it[v]); a = &it[v]; *a = q; a->uso = 1; }
  }
  if (a) {
    a->usadoEm = agora;
    if (a->estado == 0 && !pintando) {
      ArcPedido *p = malloc(sizeof *p);
      SDL_Thread *t = NULL;
      if (p) { p->i = (int)(a - it); p->epoca = epoca; p->q = *a; a->estado = 1; pintando = 1; t = SDL_CreateThread(fio, "arcena", p); }
      if (t) SDL_DetachThread(t);
      else { free(p); pintando = 0; a->estado = 0; }
    }
    if (a->estado == 3) {
      if (!a->desde) a->desde = agora ? agora : 1;
      tex = a->tex;
      if (alfa) *alfa = semEntrada || a->troca ? 1.0f : fminf(1.0f, (float)(agora - a->desde) / 420.0f);
    }
  }
  if (!tex) {   // being painted: the same place in the colours of the game before, better than an empty page
    ArcItem *o = NULL;
    for (int i = 0; i < ARC_N; i++)
      if (it[i].uso && it[i].estado == 3 && it[i].ger == gfx_ctx_geracao() && it[i].lugar == q.lugar && it[i].emPe == q.emPe &&
          it[i].linhas == q.linhas && (!o || (int)(it[i].usadoEm - o->usadoEm) > 0)) o = &it[i];
    if (o) { o->usadoEm = agora; tex = o->tex; if (alfa) *alfa = 1.0f; if (a) a->troca = 1; }
    else if (a && (tex = miniatura(a))) { if (alfa) *alfa = 1.0f; a->troca = 1; }
  }
  SDL_UnlockMutex(trava);
  return tex;
}
void arcena_passo(void) {
  if (!trava) return;
  SDL_LockMutex(trava);
  for (int i = 0; i < ARC_N; i++)
    if (it[i].estado == 2) {
      it[i].tex = gfx_tex_rgba_criar(it[i].w, it[i].h, it[i].px);
      it[i].ger = gfx_ctx_geracao();
      free(it[i].px); it[i].px = NULL;
      it[i].estado = it[i].tex ? 3 : 4;
      break;
    }
  SDL_UnlockMutex(trava);
}
void arcena_soltar(void) {
  if (!trava) return;
  SDL_LockMutex(trava);
  epoca++;
  for (int i = 0; i < ARC_N; i++) esvaziar(&it[i]);
  SDL_UnlockMutex(trava);
}
#endif
