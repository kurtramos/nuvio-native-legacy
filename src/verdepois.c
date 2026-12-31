// See verdepois.h. Sizes are the px of the approved drawing times `U` (paginakit.inc).
#include "verdepois.h"
#include "ajustes.h"
#include "anim.h"
#include "arteurl.h"
#include "catalogo.h"
#include "escala.h"
#include "gfx.h"
#include "gpunivel.h"
#include "idioma.h"
#include "layout.h"
#include "perfiltv.h"
#include "player.h"
#include "ponteiro.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int cel(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile();
#else
  return 0;
#endif
}
static float laEsc(void) { return cel() ? escala_min(1.75f) * layout_toque_fator() : 1.0f; }
#define LW (NV_LAYOUT_REAL_W / laEsc())
#define LH (NV_LAYOUT_REAL_H / laEsc())
#define TOQUE_MIN (120.0f * layout_toque_fator())
#define PK_PARADO 1
#define PK_ITENS 64
static float U = 1.5f;
static int fase, foco;
#define txt_linha txt_linha_cru
#define txt_linha_corta txt_linha_corta_cru
#define txt_largura txt_largura_cru
#define txt_bloco_corta txt_bloco_corta_cru
#include "paginakit.inc"

#define FILAS 3
#define POR_FILA 20
#define SEGURAR_MS 600u
// A light copy: the catalogue can be replaced while the panel is open.
typedef struct { char id[64], tipo[16], titulo[160], sub[96], img[NV_ARTE_URL_MAX]; int t, e, prog; } Card;
typedef struct { char nome[240]; int n, deitado; float rol, rolMax, y; Card *c; } Fila;
static Fila fila[FILAS];
static int nFila, fl, col[FILAS], pediu;
static char tocando[160], tocandoId[64];
static float rolY, rolYMax;
static Uint32 okEm;
static VdPedido ped;
static struct { char id[64], tipo[16]; int t, e; } ant;

int verdepois_aberto(void) { return fase; }
int verdepois_pediu(VdPedido *p) { if (!pediu) return 0; pediu = 0; *p = ped; return 1; }
void verdepois_anterior(const char *id, const char *tipo, int t, int e) {
  snprintf(ant.id, sizeof ant.id, "%s", id ? id : ""); snprintf(ant.tipo, sizeof ant.tipo, "%s", tipo ? tipo : "");
  ant.t = t; ant.e = e;
}
void verdepois_fechar(void) {
  for (int i = 0; i < FILAS; i++) free(fila[i].c);
  memset(fila, 0, sizeof fila);
  nFila = 0; fase = 0; okEm = 0;
}
static void por(Fila *f, const CatItem *c, int continua) {
  Card *d;
  if (!c || !c->imdb[0] || !c->titulo[0] || f->n >= POR_FILA || (strcmp(c->tipo, "movie") && strcmp(c->tipo, "series"))) return;
  if (!strcmp(c->imdb, tocandoId)) return;
  for (int i = 0; i < f->n; i++) if (!strcmp(f->c[i].id, c->imdb)) return;
  d = &f->c[f->n];
  memset(d, 0, sizeof *d);
  snprintf(d->id, sizeof d->id, "%s", c->imdb); snprintf(d->tipo, sizeof d->tipo, "%s", c->tipo); snprintf(d->titulo, sizeof d->titulo, "%s", c->titulo);
  snprintf(d->img, sizeof d->img, "%s", f->deitado ? (c->backdrop[0] ? c->backdrop : c->poster) : (c->poster[0] ? c->poster : c->backdrop));
  if (continua) {
    char q[48] = "", r[48] = "";
    if (c->temporada > 0 && c->episodio > 0) { d->t = c->temporada; d->e = c->episodio; snprintf(q, sizeof q, i18n("T%d:E%d"), d->t, d->e); }
    if (c->restanteMin > 0) snprintf(r, sizeof r, i18n("%d min restantes"), c->restanteMin);
    snprintf(d->sub, sizeof d->sub, "%s%s%s", q, q[0] && r[0] ? " · " : "", r);
    d->prog = c->progresso;
  }
  f->n++;
}
static Fila *nova(const char *nome, int deitado) {
  Fila *f = &fila[nFila];
  memset(f, 0, sizeof *f);
  f->c = malloc(sizeof(Card) * POR_FILA);
  if (!f->c) return NULL;
  snprintf(f->nome, sizeof f->nome, "%s", nome);
  f->deitado = deitado;
  return f;
}
static void fechaFila(Fila *f) { if (f && f->n) nFila++; else if (f) { free(f->c); memset(f, 0, sizeof *f); } }
int verdepois_abrir(int indice) {
  const CatItem *at = indice >= 0 && indice < cat_n() ? cat_item(indice) : NULL;
  Fila *f;
  char nome[240];
  verdepois_fechar();
  snprintf(tocando, sizeof tocando, "%s", at ? at->titulo : ""); snprintf(tocandoId, sizeof tocandoId, "%s", at ? at->imdb : "");
  if ((f = nova(i18n("Continuar assistindo"), 1))) {
    // The title the person came from is always first, even before the row is rebuilt.
    int k = ant.id[0] ? cat_indice_por_imdb_tipo(ant.id, ant.tipo) : -1;
    if (k >= 0) {
      por(f, cat_item(k), 1);
      if (f->n) { f->c[0].t = ant.t; f->c[0].e = ant.e; snprintf(f->c[0].sub, sizeof f->c[0].sub, "%s", i18n("Você estava vendo")); }
    }
    for (int r = 0; r < cat_n_fileiras(); r++) {
      const CatFileira *q = cat_fileira(r);
      if (!q || strcmp(q->chave, "continue_watching")) continue;
      for (int i = 0; i < q->n && q->ini + i < cat_n(); i++) por(f, cat_item(q->ini + i), 1);
      break;
    }
    fechaFila(f);
  }
  if (at && at->imdb[0]) {
    int idx[40], n = cat_similares(indice, idx, 40);
    snprintf(nome, sizeof nome, i18n("Porque você está vendo %s"), at->titulo);
    if ((f = nova(nome, 0))) { for (int i = 0; i < n; i++) por(f, cat_item(idx[i]), 0); fechaFila(f); }
  }
  { CatItem *v = malloc(sizeof *v * POR_FILA);
    if (v) {
      int n = cat_copiar_vitrine(v, POR_FILA, 4);
      if ((f = nova(i18n("Populares"), 0))) { for (int i = 0; i < n; i++) por(f, &v[i], 0); fechaFila(f); }
      free(v);
    } }
  if (!nFila) { verdepois_fechar(); return 0; }
  fase = 1; fl = 0; memset(col, 0, sizeof col); rolY = 0.0f; okEm = 0;
  return 1;
}

static void escolher(int f, int c, int detalhes) {
  if (f < 0 || f >= nFila || c < 0 || c >= fila[f].n) return;
  { const Card *q = &fila[f].c[c];
    snprintf(ped.id, sizeof ped.id, "%s", q->id); snprintf(ped.tipo, sizeof ped.tipo, "%s", q->tipo); snprintf(ped.titulo, sizeof ped.titulo, "%s", q->titulo);
    ped.temporada = q->t; ped.episodio = q->e; ped.detalhes = detalhes; }
  pediu = 1;
  verdepois_fechar();
}
#define ID(f, c) (100 + (f) * 50 + (c))
static void ativar(int id) {
  if (id == 1) { verdepois_fechar(); return; }
  if (id >= 100) escolher((id - 100) / 50, (id - 100) % 50, 0);
}
void verdepois_evento(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  if (!fase) return;
  if (e->type == SDL_KEYUP) { if (ok && okEm) { okEm = 0; escolher(fl, col[fl], 0); } return; }
  if (e->type != SDL_KEYDOWN) return;
  if (nv_tecla_voltar(e)) { if (!e->key.repeat) verdepois_fechar(); return; }
  if (ok) { if (!e->key.repeat) { okEm = SDL_GetTicks(); if (!okEm) okEm = 1; } return; }
  okEm = 0;
  if (k == SDLK_UP) { if (fl > 0) fl--; else if (!e->key.repeat) verdepois_fechar(); }
  else if (k == SDLK_DOWN) { if (fl + 1 < nFila) fl++; }
  else if (k == SDLK_LEFT) { if (col[fl] > 0) col[fl]--; }
  else if (k == SDLK_RIGHT) { if (col[fl] + 1 < fila[fl].n) col[fl]++; }
}

// --- drawing ------------------------------------------------------------------------
#define HEX(r, g, b, a) (((unsigned)(r) << 24) | ((unsigned)(g) << 16) | ((unsigned)(b) << 8) | (unsigned)((a) * 255.0f + 0.5f))
static float ir(float de, float para) { float d = para - de; return anim_politica_reduzida || fabsf(d) < 1.0f ? para : de + d * 0.24f; }
static void capa(const char *url, GfxRect r, float raio) {
  GLuint t = url[0] ? tex_obter_larg(url, r.w) : 0;
  if (!t) { gfx_cor(r, raio, 0.16f, 0.17f, 0.20f, 0.92f); return; }
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(r, t, GFX_CARD, 0, 0, 0, raio, 0, 0, 0, 1.0f);
  gfx_card_forcar_cover_atual = 0.0f; gfx_tex_aspect_atual = 0.0f;
}
static int rolar(const PonteiroRolagem *e) {
  static int qual;
  float d = e->delta / laEsc(), *v, m, a;
  if (e->fase == PONT_ROL_INICIO) {
    float y = e->y / laEsc();
    qual = -1;
    if (!e->eixoY) for (int i = 0; i < nFila; i++) if (y >= fila[i].y) qual = i;
    return e->eixoY || (qual >= 0 && fila[qual].rolMax > 0.0f);
  }
  if (e->fase != PONT_ROL_MOVER && e->fase != PONT_ROL_INERCIA) return 0;
  if (!e->eixoY && (qual < 0 || qual >= nFila)) return 0;
  v = e->eixoY ? &rolY : &fila[qual].rol; m = e->eixoY ? rolYMax : fila[qual].rolMax;
  a = *v; *v = anim_clamp(a - d, 0.0f, m);
  return !(e->fase == PONT_ROL_INERCIA && fabsf(*v - a) < 0.01f);
}
void verdepois_desenhar(Uint32 agora) {
  float escAnt, mx, topo, fim, y, passo = 0.0f;
  int toque = cel();
  if (!fase) return;
  if (okEm && agora > okEm && agora - okEm >= SEGURAR_MS) { okEm = 0; escolher(fl, col[fl], 1); return; }
  U = toque ? 3.0f / 1.75f : 1.5f;
  cores();
  escAnt = gfx_escala();
  gfx_escala_sair(laEsc());
  nIt = 0; itFase = fase;
  mx = (toque ? 16.0f : 56.0f) * U;
  // On the TV the focused row starts at 252 of 720; on a phone it is a sheet.
  topo = toque ? fmaxf(LH * 0.30f, 96.0f * U) : 252.0f * U;
  if (toque && LH < 480.0f * U) topo = 64.0f * U;
  fim = toque ? LH : LH - 46.0f * U;
  cy0 = toque ? topo : 0.0f; cy1 = fim;
  { static const float PT[4] = { 0.0f, 0.28f, 0.52f, 1.0f };
    const unsigned c[4] = { HEX(7, 8, 11, 0.42f), HEX(7, 8, 11, 0.62f), HEX(7, 8, 11, 0.90f), HEX(7, 8, 11, 0.97f) };
    gfx_degrade((GfxRect){ 0, 0, LW, LH }, 0, 0, 4, PT, c); }
  ponteiro_camada();
  ponteiro_alvo(0, 0, LW, LH, NULL, NULL, 0, 0);
  ponteiro_rolagem(rolar);
  if (tocando[0]) {   // the title that goes on playing; on a phone it is also the way back to it
    TxtEstilo b = E(16, 1), n = E(16, 0);
    const char *s = i18n(player_pausado() ? "Pausado" : "continua tocando");
    float ws = larg(n, s), h = 40.0f * U, wt = fminf(larg(b, tocando), LW - 2.0f * mx - ws - 74.0f * U), w;
    GfxRect r;
    if (wt < 60.0f * U) wt = 60.0f * U;
    w = 44.0f * U + wt + 12.0f * U + ws + 18.0f * U;
    r = (GfxRect){ mx, (toque ? 18.0f : 32.0f) * U, w, h };
    gfx_cor(r, 0.5f, 0.05f, 0.055f, 0.075f, 0.82f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.18f);
    IC(player_pausado() ? "aj_pause" : "aj_play", r.x + 17.0f * U, r.y + 12.0f * U, 16.0f * U, C1);
    T(b, tocando, r.x + 44.0f * U, r.y + (h - altE(b)) * 0.5f, wt, C1);
    T(n, s, r.x + 56.0f * U + wt, r.y + (h - altE(n)) * 0.5f, ws + 2.0f, C3);
    if (toque) ponteiro_alvo(r.x, r.y, r.w, r.h, ptFoco, ptAtiva, 1, fase);
  }
  for (int i = 0; i < fl && !toque; i++) passo += (fila[i].deitado ? 226.0f : 246.0f) * U;
  if (!toque) rolY = ir(rolY, passo);
  if (toque) gfx_recorte(0, topo, LW, fim - topo);
  y = topo - rolY;
  for (int i = 0; i < nFila; i++) {
    Fila *f = &fila[i];
    TxtEstilo t = cabe(toque ? 18.0f : 20.0f, 14, 1, f->nome, LW - 2.0f * mx - 60.0f * U), e1 = E(toque ? 15.0f : 16.0f, 1), e2 = E(toque ? 13.5f : 14.5f, 0);
    float w = (f->deitado ? (toque ? 190.0f : 212.0f) : (toque ? 108.0f : 118.0f)) * U, h = f->deitado ? w * 9.0f / 16.0f : w * 1.5f, vao = 16.0f * U;
    float altF = (f->deitado ? 226.0f : 246.0f) * U, yc = y + 38.0f * U, x;
    f->y = y;
    f->rolMax = fmaxf(0.0f, (float)f->n * (w + vao) - vao - (LW - 2.0f * mx));
    if (!toque) f->rol = ir(f->rol, anim_clamp((float)(col[i] - 1) * (w + vao), 0.0f, f->rolMax));
    // Rows above the focused one leave the screen: the video shows there.
    if (y + altF < cy0 || y > LH || (!toque && i < fl)) { y += altF; continue; }
    { float tw = T(t, f->nome, mx, y + 4.0f * U, LW - 2.0f * mx - 60.0f * U, C1);
      if (f->deitado) { char q[12]; TxtEstilo g = E(13, 1); snprintf(q, sizeof q, "%d", f->n);
        { GfxRect p = { mx + tw + 12.0f * U, y + 4.0f * U + (altE(t) - 22.0f * U) * 0.5f, larg(g, q) + 16.0f * U, 22.0f * U }; gfx_cor(p, 0.36f, 1, 1, 1, 0.14f); T(g, q, p.x + 8.0f * U, p.y + (p.h - altE(g)) * 0.5f, 60.0f, C2); } } }
    x = mx - f->rol;
    for (int c = 0; c < f->n; c++, x += w + vao) {
      const Card *d = &f->c[c];
      GfxRect r = { x, yc, w, h };
      if (x + w < 0.0f || x > LW) continue;
      capa(d->img, r, ra(r, 12));
      if (f->deitado) {
        if (d->prog > 0) { GfxRect p = { x + 10.0f * U, yc + h - 10.0f * U, w - 20.0f * U, 4.0f * U }; gfx_cor(p, 0.5f, 1, 1, 1, 0.30f); p.w *= fminf(1.0f, (float)d->prog / 100.0f); gfx_cor(p, 0.5f, ac[0], ac[1], ac[2], 1.0f); }
        T(e1, d->titulo, x, yc + h + 10.0f * U, w, C1);
        if (d->sub[0]) T(e2, d->sub, x, yc + h + 10.0f * U + altE(e1), w, C3);
      }
      if (!toque && i == fl && c == col[i]) { foco = ID(i, c); anel(r, 12.0f); }
      item(ID(i, c), r);
    }
    y += altF;
  }
  rolYMax = toque ? fmaxf(0.0f, y + rolY + 12.0f * U - fim) : 0.0f;
  if (toque) { gfx_sem_recorte(); if (rolY > rolYMax) rolY = rolYMax; }
  else {
    static const float PT[2] = { 0.0f, 0.6f };
    const unsigned c[2] = { HEX(7, 8, 11, 0.0f), HEX(7, 8, 11, 0.98f) };
    const char *s = i18n("OK toca · Segure OK para detalhes · Para baixo: mais · Voltar ao vídeo");
    TxtEstilo e = cabe(16, 12, 0, s, LW - 2.0f * mx);
    gfx_degrade((GfxRect){ 0, LH - 76.0f * U, LW, 76.0f * U }, 0, 0, 2, PT, c);
    T(e, s, mx, LH - 32.0f * U, LW - 2.0f * mx, C2);
  }
  gfx_escala_sair(escAnt);
}
