// Ver legacytubeui.h.
#include "legacytubeui.h"
#include "legacytube.h"
#include "ajustes.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"
#include <stdio.h>
#include <string.h>

#define TOPO     120.0f
#define BASE     (NV_TELA_H - 40.0f)
#define CAB_H     96.0f
#define BUSCA_H   72.0f
#define LINHA_H  112.0f
#define LINHA_GAP  8.0f

static int modo, foco, sair, pediuRelogio, digitando, nItens;
static float rolar;
static char consulta[200];
static LtItem itens[LT_MAX_ITENS];
static Uint32 proximaCopia;

void legacytubeui_abrir(int m) {
  modo = m == LT_MUSICA ? LT_MUSICA : LT_VIDEOS;
  foco = 0; sair = pediuRelogio = digitando = 0; nItens = 0; rolar = 0.0f;
  consulta[0] = 0; proximaCopia = 0;
  legacytube_buscar(modo, "");   // o inicio: em alta
}
int legacytubeui_quer_sair(void) { return sair; }
int legacytubeui_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }

static void abrirBusca(void) {
  teclado_abrir_com(modo == LT_MUSICA ? i18n("Buscar no LegacyMusic") : i18n("Buscar no LegacyTube"),
                    modo == LT_MUSICA ? i18n("Música, artista ou álbum") : i18n("Vídeo, canal ou assunto"),
                    120, NULL, consulta);
  digitando = 1;
}

void legacytubeui_evento(const SDL_Event *e) {
  pediuRelogio = 0;
  if (teclado_aberto()) { teclado_evento(e); return; }
  if (e->type != SDL_KEYDOWN) return;
  switch (e->key.keysym.sym) {
    case SDLK_UP:   if (foco > 0) foco--; else pediuRelogio = 1; break;
    case SDLK_DOWN: if (foco < nItens) foco++; break;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (foco == 0) abrirBusca();
      else if (foco - 1 < nItens && !legacytube_resolvendo()) legacytube_tocar(modo, &itens[foco - 1]);
      break;
    case SDLK_LEFT: case SDLK_AC_BACK: case SDLK_ESCAPE: case SDLK_BACKSPACE:
      sair = 1; break;
    default: break;
  }
}

void legacytubeui_atualizar(float dt, Uint32 agora) {
  if (teclado_aberto()) teclado_atualizar(dt, agora);
  if (digitando && !teclado_aberto()) {
    int r = teclado_resultado();
    digitando = 0;
    if (r == TECLADO_PRONTO) {
      snprintf(consulta, sizeof consulta, "%s", teclado_texto());
      foco = 0; rolar = 0.0f;
      legacytube_buscar(modo, consulta);
    }
  }
  if (!proximaCopia || agora >= proximaCopia) {
    nItens = legacytube_itens(itens, LT_MAX_ITENS);
    if (foco > nItens) foco = nItens;
    proximaCopia = agora + 300u;
  }
  { float alvo = foco > 0 ? (float)(foco - 1) * (LINHA_H + LINHA_GAP) : 0.0f;
    float util = BASE - TOPO - CAB_H - BUSCA_H - 24.0f - LINHA_H;
    if (alvo - rolar > util) rolar = alvo - util;
    if (alvo < rolar) rolar = alvo; }
}

static void duracaoTxt(long s, char *d, size_t n) {
  if (s <= 0) { snprintf(d, n, "%s", i18n("Ao vivo")); return; }
  if (s >= 3600) snprintf(d, n, "%ld:%02ld:%02ld", s / 3600, (s / 60) % 60, s % 60);
  else snprintf(d, n, "%ld:%02ld", s / 60, s % 60);
}

static void linha(GfxRect ln, const LtItem *it, int focado) {
  float capaW = modo == LT_MUSICA ? ln.h - 16.0f : (ln.h - 16.0f) * 16.0f / 9.0f;
  GfxRect capa = { ln.x + 12.0f, ln.y + 8.0f, capaW, ln.h - 16.0f };
  float x = capa.x + capa.w + 20.0f, yc = ln.y + ln.h * 0.5f, w = ln.x + ln.w - 20.0f - x;
  char sub[200], dur[24];
  TxtLinha tt, ts;
  GLuint tex = it->capa[0] ? tex_obter_larg(it->capa, capa.w) : 0;
  if (focado) ajustes_ui_foco_linha(ln, 20);
  ajustes_ui_neutro(capa, 12, 0.07f);
  if (tex) gfx_textura(capa, tex);
  else gfx_icone((GfxRect){ capa.x + capa.w * 0.5f - 14.0f, yc - 14.0f, 28.0f, 28.0f },
                 modo == LT_MUSICA ? "aj_music" : "aj_video", 0.953f, 0.949f, 0.937f, 0.5f);
  duracaoTxt(it->duracao, dur, sizeof dur);
  snprintf(sub, sizeof sub, "%s  ·  %s", it->canal, dur);
  tt = txt_linha_corta(TXT_ILHA_ITEM, it->titulo, 243, 242, 239, 255, w);
  ts = txt_linha_corta(TXT_ILHA_HORA, sub, 243, 242, 239, 255, w);
  txt_desenhar(tt, x, yc - (tt.h + 4 + ts.h) * 0.5f);
  txt_desenhar_alpha(ts, x, yc - (tt.h + 4 + ts.h) * 0.5f + tt.h + 4, 0.5f);
}

void legacytubeui_desenhar(Uint32 agora) {
  float x0 = 48.0f + ajustes_rail_largura_fixa();
  GfxRect r = { x0, TOPO, NV_TELA_W - 40.0f - x0, BASE - TOPO };
  int est = legacytube_estado();
  char sub[300];
  const char *nome = modo == LT_MUSICA ? "LegacyMusic" : "LegacyTube";
  ajustes_ui_fundo();
  { float x = ajustes_ilha_x() + 202.0f;
    TxtLinha tit = txt_linha(TXT_AJ_TIT28, nome, 243, 242, 239, 255);
    TxtLinha s = txt_linha_corta(TXT_AJ_ESTADO, modo == LT_MUSICA
                                   ? i18n("Músicas do YouTube Music, com os trechos sem música pulados.")
                                   : i18n("Vídeos do YouTube, com o patrocínio pulado pelo SponsorBlock."),
                                 243, 242, 239, 255, NV_TELA_W - 60 - x - tit.w - 18);
    txt_desenhar(tit, x, 64 - tit.h * 0.5f);
    txt_desenhar_alpha(s, x + tit.w + 18, 64 - s.h * 0.5f, 0.62f); }

  ajustes_ui_ilha(r, 32, 0);
  if (!legacytube_disponivel()) snprintf(sub, sizeof sub, "%s", i18n("Disponível no Android por enquanto."));
  else if (legacytube_resolvendo()) snprintf(sub, sizeof sub, "%s", i18n("Abrindo…"));
  else if (est == LT_CARREGANDO) snprintf(sub, sizeof sub, "%s", i18n("Carregando…"));
  else if (est == LT_ERRO) snprintf(sub, sizeof sub, i18n("Não deu para carregar: %s"), legacytube_erro());
  else if (consulta[0]) snprintf(sub, sizeof sub, i18n("Resultados para “%s”"), consulta);
  else snprintf(sub, sizeof sub, "%s", i18n("Em alta"));
  ajustes_ui_kicker(nome, r.x + 32.0f, r.y + 28.0f, 1);
  txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_APOIO, sub, 243, 242, 239, 255, r.w - 64.0f),
                     r.x + 32.0f, r.y + 52.0f, 0.48f);

  // A linha de busca.
  { GfxRect b = { r.x + 16.0f, r.y + CAB_H, r.w - 32.0f, BUSCA_H };
    float yc = b.y + b.h * 0.5f;
    TxtLinha t = txt_linha_corta(TXT_ILHA_ITEM, consulta[0] ? consulta
                                 : (modo == LT_MUSICA ? i18n("Buscar músicas") : i18n("Buscar vídeos")),
                                 243, 242, 239, 255, b.w - 90.0f);
    if (foco == 0) ajustes_ui_foco_linha(b, 20);
    else ajustes_ui_neutro(b, 20, 0.05f);
    gfx_icone((GfxRect){ b.x + 22.0f, yc - 12.0f, 24.0f, 24.0f }, "aj_search", 0.953f, 0.949f, 0.937f, 0.8f);
    txt_desenhar_alpha(t, b.x + 62.0f, yc - t.h * 0.5f, consulta[0] ? 1.0f : 0.55f); }

  { float y0 = r.y + CAB_H + BUSCA_H + 24.0f;
    gfx_recorte(r.x, y0, r.w, r.y + r.h - 12.0f - y0);
    for (int i = 0; i < nItens; i++) {
      GfxRect ln = { r.x + 16.0f, y0 + (float)i * (LINHA_H + LINHA_GAP) - rolar, r.w - 32.0f, LINHA_H };
      if (ln.y + ln.h < y0) continue;
      if (ln.y > r.y + r.h) break;
      linha(ln, &itens[i], foco == i + 1);
    }
    gfx_sem_recorte(); }
  if (teclado_aberto()) teclado_desenhar(agora);
}
