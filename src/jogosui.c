// Ver jogosui.h.
#include "jogosui.h"
#include "jogos.h"
#include "ajustes.h"
#include "anim.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "text.h"
#include <stdio.h>
#include <string.h>
#include <time.h>

#define LINHA_H   84.0f
#define LINHA_GAP  6.0f
#define TOPO     120.0f
#define BASE     (NV_TELA_H - 40.0f)
#define CAB_H     96.0f   // titulo da ilha + subtitulo

// Quanto o jogo fica em foco antes de os links dele serem pedidos: descer a
// lista de jogos nao dispara um pedido por jogo que passou.
#define LINKS_ESPERA_MS 600u

static JgJogo   lista[JG_MAX_JOGOS];
// A coluna da direita: os links de todos os addons do jogo e as entradas sem
// link (jogos.h). Era a lista de entradas, uma por addon.
static JgLinha  achados[JG_MAX_LINHAS];
static int nLista, nAchados, idFocado = -1;
static int coluna, focoJogo, focoAchado, sair, pediuRelogio, pedido = -1;
static int pedidoEntrada = -1, pedidoLink = -1;
static float rolarJogos, rolarAchados;
static Uint32 proximaCopia, focadoDesde;

void jogosui_abrir(void) {
  coluna = focoJogo = focoAchado = sair = pediuRelogio = 0;
  nLista = nAchados = 0;
  idFocado = -1; pedido = -1;
  pedidoEntrada = pedidoLink = -1;
  rolarJogos = rolarAchados = 0.0f;
  proximaCopia = focadoDesde = 0;
  jogos_abrir();
}
int jogosui_quer_sair(void) { return sair; }
int jogosui_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }
int jogosui_pediu_abrir(void) { int v = pedido; pedido = -1; return v; }
int jogosui_pediu_link(int *entrada, int *link) {
  if (pedidoEntrada < 0) return 0;
  *entrada = pedidoEntrada; *link = pedidoLink;
  pedidoEntrada = pedidoLink = -1;
  return 1;
}

static void copiar(Uint32 agora) {
  int id = focoJogo < nLista ? lista[focoJogo].id : -1, antes = idFocado;
  int fe = focoAchado < nAchados ? achados[focoAchado].entrada : -1;
  int fl = focoAchado < nAchados ? achados[focoAchado].link : -1;
  nLista = jogos_lista(lista, JG_MAX_JOGOS);
  // O jogo focado continua focado quando a lista reordena (chegou outro addon).
  if (id >= 0) for (int i = 0; i < nLista; i++) if (lista[i].id == id) { focoJogo = i; break; }
  if (focoJogo >= nLista) focoJogo = nLista ? nLista - 1 : 0;
  idFocado = nLista ? lista[focoJogo].id : -1;
  if (idFocado != antes) { focadoDesde = agora ? agora : 1; focoAchado = 0; fe = -1; rolarAchados = 0.0f; }
  if (idFocado >= 0 && (coluna == 1 || agora - focadoDesde >= LINKS_ESPERA_MS)) jogos_links_pedir(idFocado);
  nAchados = idFocado >= 0 ? jogos_linhas(idFocado, achados, JG_MAX_LINHAS) : 0;
  // O foco segue a MESMA linha quando chegam links de outro addon acima dela;
  // a entrada que estava "buscando" e virou links fica no primeiro deles.
  if (fe >= 0) {
    int achou = -1;
    for (int i = 0; i < nAchados && achou < 0; i++)
      if (achados[i].entrada == fe && achados[i].link == fl) achou = i;
    for (int i = 0; i < nAchados && achou < 0; i++)
      if (achados[i].entrada == fe) achou = i;
    if (achou >= 0) focoAchado = achou;
  }
  if (focoAchado >= nAchados) focoAchado = nAchados ? nAchados - 1 : 0;
  if (!nAchados) coluna = 0;
}

// OK numa linha da direita: link toca; entrada (sem link ou ainda buscando)
// abre a pagina do evento, como antes.
static void escolher(int i) {
  if (i < 0 || i >= nAchados) return;
  if (achados[i].tipo == JG_LINHA_LINK) { pedidoEntrada = achados[i].entrada; pedidoLink = achados[i].link; }
  else pedido = jogos_item_da_entrada(achados[i].entrada);
}

void jogosui_evento(const SDL_Event *e) {
  pediuRelogio = 0;
  if (e->type != SDL_KEYDOWN) return;
  switch (e->key.keysym.sym) {
    case SDLK_UP:
      if (coluna == 0) { if (focoJogo > 0) { focoJogo--; focoAchado = 0; proximaCopia = 0; } else pediuRelogio = 1; }
      else if (focoAchado > 0) focoAchado--;
      break;
    case SDLK_DOWN:
      if (coluna == 0) { if (focoJogo + 1 < nLista) { focoJogo++; focoAchado = 0; proximaCopia = 0; } }
      else if (focoAchado + 1 < nAchados) focoAchado++;
      break;
    // Pagina inteira (teclado; CH+/CH- do controle nao chegam aqui como pagina).
    case SDLK_PAGEUP: case SDLK_PAGEDOWN: {
      int d = e->key.keysym.sym == SDLK_PAGEDOWN ? 6 : -6;
      if (coluna == 0 && nLista) {
        int f = focoJogo + d;
        f = f < 0 ? 0 : f >= nLista ? nLista - 1 : f;
        if (f != focoJogo) { focoJogo = f; focoAchado = 0; proximaCopia = 0; }
      } else if (coluna == 1 && nAchados) {
        int f = focoAchado + d;
        focoAchado = f < 0 ? 0 : f >= nAchados ? nAchados - 1 : f;
      }
      break; }
    case SDLK_RIGHT:
      // Os links saem ja, sem esperar o foco assentar.
      if (coluna == 0 && nAchados) { coluna = 1; proximaCopia = 0; if (idFocado >= 0) jogos_links_pedir(idFocado); }
      break;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      // Uma linha so (e ja sabida): OK direto nela, como antes. Senao, a coluna.
      if (coluna == 0) { if (nAchados == 1 && achados[0].tipo != JG_LINHA_BUSCANDO) escolher(0);
                         else if (nAchados) { coluna = 1; proximaCopia = 0; if (idFocado >= 0) jogos_links_pedir(idFocado); } }
      else escolher(focoAchado);
      break;
    case SDLK_LEFT:
      if (coluna == 1) coluna = 0; else sair = 1;
      break;
    case SDLK_AC_BACK: case SDLK_ESCAPE: case SDLK_BACKSPACE:
      if (coluna == 1) coluna = 0; else sair = 1;
      break;
    default: break;
  }
}

static float rolarPara(float atual, int foco, float altura) {
  float alvo = (float)foco * (LINHA_H + LINHA_GAP), util = altura - LINHA_H;
  if (alvo - atual > util) return alvo - util;
  if (alvo < atual) return alvo;
  return atual;
}

void jogosui_atualizar(float dt, Uint32 agora) {
  (void)dt;
  if (!proximaCopia || agora >= proximaCopia) { copiar(agora); proximaCopia = agora + 400u; }
  rolarJogos = rolarPara(rolarJogos, focoJogo, BASE - TOPO - CAB_H);
  rolarAchados = rolarPara(rolarAchados, focoAchado, BASE - TOPO - CAB_H);
}

// "Ao vivo", "Hoje 19:30", "Sex 21:00": hora LOCAL da TV.
static void quando(const JgJogo *j, char *d, size_t n) {
  if (j->estado == JG_AO_VIVO) { snprintf(d, n, "%s", i18n("Ao vivo")); return; }
  if (!j->inicio) { d[0] = 0; return; }
  { time_t t = j->inicio, agora = time(NULL);
    struct tm l, h;
    localtime_r(&t, &l);
    localtime_r(&agora, &h);
    if (l.tm_yday == h.tm_yday && l.tm_year == h.tm_year)
      snprintf(d, n, "%s %02d:%02d", i18n("Hoje"), l.tm_hour, l.tm_min);
    else strftime(d, n, "%d/%m %H:%M", &l); }
}

static void cabecalho(GfxRect r, const char *t, const char *sub) {
  ajustes_ui_kicker(t, r.x + 32.0f, r.y + 28.0f, 1);
  if (sub && sub[0])
    txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_APOIO, sub, 243, 242, 239, 255, r.w - 64.0f),
                       r.x + 32.0f, r.y + 52.0f, 0.48f);
}

static void linhaJogo(GfxRect ln, const JgJogo *j, int focado, float ar, float ag, float ab) {
  char q[48], sub[160], dir[32];
  float x = ln.x + 20.0f, yc = ln.y + ln.h * 0.5f;
  TxtLinha tt, ts, td;
  if (focado) ajustes_ui_foco_linha(ln, 20);
  quando(j, q, sizeof q);
  snprintf(sub, sizeof sub, "%s%s%s", q, q[0] && j->liga[0] ? "  ·  " : "", j->liga);
  snprintf(dir, sizeof dir, j->nAddons == 1 ? i18n("%d addon") : i18n("%d addons"), j->nAddons);
  td = txt_linha(TXT_AJ_18, dir, 243, 242, 239, 255);
  tt = txt_linha_corta(TXT_ILHA_ITEM, j->titulo, 243, 242, 239, 255, ln.w - 60.0f - td.w);
  if (j->estado == JG_AO_VIVO) {
    gfx_cor((GfxRect){ x, yc - 4.0f, 8.0f, 8.0f }, 0.5f, 0.898f, 0.325f, 0.294f, 1.0f);
    x += 16.0f;
  }
  if (sub[0]) {
    ts = j->estado == JG_AO_VIVO ? txt_linha_corta(TXT_ILHA_HORA, sub, 229, 83, 75, 255, ln.w - 60.0f - td.w)
                                 : txt_linha_corta(TXT_ILHA_HORA, sub, 243, 242, 239, 255, ln.w - 60.0f - td.w);
    txt_desenhar(tt, x, yc - (tt.h + 3 + ts.h) * 0.5f);
    txt_desenhar_alpha(ts, x, yc - (tt.h + 3 + ts.h) * 0.5f + tt.h + 3, j->estado == JG_AO_VIVO ? 0.95f : 0.5f);
  } else txt_desenhar(tt, x, yc - tt.h * 0.5f);
  txt_desenhar_alpha(td, ln.x + ln.w - 20.0f - td.w, yc - td.h * 0.5f, j->nAddons > 1 ? 1.0f : 0.5f);
  if (j->nAddons > 1)
    gfx_cor((GfxRect){ ln.x + ln.w - 28.0f - td.w, yc - 3.0f, 5.0f, 5.0f }, 0.5f, ar, ag, ab, 1.0f);
}

// Link: o que o addon escreveu (name, title) em cima, o addon e o resto da
// descricao embaixo. Entrada: o addon em cima e o titulo dela (ou "Buscando
// links...") embaixo, como era a linha da entrada.
static void linhaAchado(GfxRect ln, const JgLinha *a, int focado) {
  float x = ln.x + 20.0f, yc = ln.y + ln.h * 0.5f, w = ln.w - 98.0f;
  char baixo[300];
  const char *cima = a->tipo == JG_LINHA_LINK ? a->rotulo : a->addon;
  TxtLinha tn, tt;
  if (a->tipo == JG_LINHA_LINK)
    snprintf(baixo, sizeof baixo, "%s%s%s", a->addon, a->detalhe[0] ? "  ·  " : "", a->detalhe);
  else snprintf(baixo, sizeof baixo, "%s", a->tipo == JG_LINHA_BUSCANDO ? i18n("Buscando links…") : a->rotulo);
  tn = txt_linha_corta(TXT_ILHA_ITEM, cima, 243, 242, 239, 255, w);
  tt = txt_linha_corta(TXT_ILHA_HORA, baixo, 243, 242, 239, 255, w);
  if (focado) ajustes_ui_foco_linha(ln, 20);
  ajustes_ui_neutro((GfxRect){ x, yc - 21.0f, 42.0f, 42.0f }, 12, 0.07f);
  gfx_icone((GfxRect){ x + 10.0f, yc - 11.0f, 22.0f, 22.0f }, "aj_tv-minimal-play", 0.953f, 0.949f, 0.937f,
            a->aoVivo ? 1.0f : 0.6f);
  x += 58.0f;
  txt_desenhar(tn, x, yc - (tn.h + 3 + tt.h) * 0.5f);
  txt_desenhar_alpha(tt, x, yc - (tn.h + 3 + tt.h) * 0.5f + tn.h + 3, 0.5f);
}

void jogosui_desenhar(Uint32 agora) {
  float ar, ag, ab;
  float x0 = 48.0f + ajustes_rail_largura_fixa(), vao = 24.0f;
  float wE = (NV_TELA_W - 40.0f - x0 - vao) * 0.58f, xD = x0 + wE + vao, wD = NV_TELA_W - 40.0f - xD;
  int lidos = 0, total = 0, pronto = jogos_andamento(&lidos, &total);
  char sub[160];
  (void)agora;
  ajustes_acento(&ar, &ag, &ab);
  ajustes_ui_fundo();
  { float x = ajustes_ilha_x() + 202.0f;
    TxtLinha tit = txt_linha(TXT_AJ_TIT28, i18n("Jogos"), 243, 242, 239, 255);
    TxtLinha s = txt_linha_corta(TXT_AJ_ESTADO, i18n("Os jogos dos seus addons de esporte, juntos por partida."),
                                 243, 242, 239, 255, NV_TELA_W - 60 - x - tit.w - 18);
    txt_desenhar(tit, x, 64 - tit.h * 0.5f);
    txt_desenhar_alpha(s, x + tit.w + 18, 64 - s.h * 0.5f, 0.62f); }

  // Esquerda: os jogos.
  { GfxRect r = { x0, TOPO, wE, BASE - TOPO };
    ajustes_ui_ilha(r, 32, 0);
    if (!pronto) snprintf(sub, sizeof sub, i18n("Lendo os addons… %d de %d"), lidos, total);
    else if (!total) snprintf(sub, sizeof sub, "%s", i18n("Nenhum addon instalado."));
    else snprintf(sub, sizeof sub, i18n("%d jogos em %d addons"), nLista, total);
    cabecalho(r, i18n("Jogos de hoje"), sub);
    if (!nLista && pronto && total)
      txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_HORA,
                         i18n("Nenhum addon listou jogos agora. Instale um addon de esportes ao vivo."),
                         243, 242, 239, 255, r.w - 64.0f), r.x + 32.0f, r.y + CAB_H + 10.0f, 0.6f);
    gfx_recorte(r.x, r.y + CAB_H, r.w, r.h - CAB_H - 12.0f);
    for (int i = 0; i < nLista; i++) {
      GfxRect ln = { r.x + 16.0f, r.y + CAB_H + (float)i * (LINHA_H + LINHA_GAP) - rolarJogos, r.w - 32.0f, LINHA_H };
      if (ln.y + ln.h < r.y + CAB_H) continue;
      if (ln.y > r.y + r.h) break;
      linhaJogo(ln, &lista[i], i == focoJogo && coluna == 0, ar, ag, ab);
    }
    gfx_sem_recorte(); }

  // Direita: as entradas do jogo focado.
  { GfxRect r = { xD, TOPO, wD, BASE - TOPO };
    ajustes_ui_ilha(r, 32, 0);
    if (nLista && focoJogo < nLista) {
      int nl = 0;
      for (int i = 0; i < nAchados; i++) nl += achados[i].tipo == JG_LINHA_LINK;
      if (nl) {
        char q[48];
        snprintf(q, sizeof q, nl == 1 ? i18n("%d link") : i18n("%d links"), nl);
        snprintf(sub, sizeof sub, "%s  ·  %s", lista[focoJogo].titulo, q);
      } else snprintf(sub, sizeof sub, "%s", lista[focoJogo].titulo);
      cabecalho(r, i18n("Onde assistir"), sub);
    } else cabecalho(r, i18n("Onde assistir"), "");
    gfx_recorte(r.x, r.y + CAB_H, r.w, r.h - CAB_H - 12.0f);
    for (int i = 0; i < nAchados; i++) {
      GfxRect ln = { r.x + 16.0f, r.y + CAB_H + (float)i * (LINHA_H + LINHA_GAP) - rolarAchados, r.w - 32.0f, LINHA_H };
      if (ln.y + ln.h < r.y + CAB_H) continue;
      if (ln.y > r.y + r.h) break;
      linhaAchado(ln, &achados[i], i == focoAchado && coluna == 1);
    }
    gfx_sem_recorte();
    if (nAchados && coluna == 0)
      txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_HORA, i18n("Direita ou OK para escolher"), 243, 242, 239, 255,
                                         r.w - 64.0f), r.x + 32.0f, r.y + r.h - 40.0f, 0.4f); }
}
