// DVR (nosso, pre-2.1) — a tela "Gravações". Ver dvrui.h e dvrlegacy.h.
#include "dvrui.h"
#include "dvrlegacy.h"
#include "dvrnucleo.h"
#include "idioma.h"
#include "gfx.h"
#include "text.h"
#include "anim.h"
#include "layout.h"
#include "plrui.h"
#include "premium_anim.h"
#include "ponteiro.h"
#include "horafmt.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { AC_ASSISTIR, AC_PARAR, AC_CANCELAR, AC_APAGAR, AC_N };
#define DU_ACOES 3

static int aberto, foco, acaoFoco, confirmar, n;
static float rol, rolV, entrada, rolAlvo;
static Uint32 ultimo, ultLista;
static DvrItem *lista;   // DVR_MAX itens, alocado ao abrir
#ifdef NV_TOUCH_UI
static int arrastando;
#endif

static int mobile(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile();
#else
  return 0;
#endif
}

static void recarregar(void) {
  int idAntes = foco >= 0 && foco < n && lista ? lista[foco].id : 0, i;
  if (!lista) return;
  n = dvrl_lista(lista, DVR_MAX);
  if (idAntes) for (i = 0; i < n; i++) if (lista[i].id == idAntes) { foco = i; break; }
  if (foco >= n) foco = n - 1;
  if (foco < 0) foco = 0;
}

void dvrui_abrir(void) {
  if (!dvrl_disponivel()) return;
  if (!lista) lista = calloc(DVR_MAX, sizeof *lista);
  if (!lista) return;
  dvrl_iniciar();
  aberto = 1; foco = 0; acaoFoco = 0; confirmar = 0;
  rol = rolV = rolAlvo = 0.0f;
  n = 0;
  recarregar();
  if (pa_nivel() == PA_PARADO) entrada = 1.0f;
  ultimo = 0;
}
void dvrui_fechar(void) { aberto = 0; confirmar = 0; }
int  dvrui_aberta(void) { return aberto; }

static int acoes(const DvrItem *it, int *v) {
  int k = 0;
  if (it->estado == DVR_GRAVANDO) {
    if (it->bytes > 0) v[k++] = AC_ASSISTIR;
    v[k++] = AC_PARAR;
  } else if (it->estado == DVR_AGENDADA) {
    v[k++] = AC_CANCELAR;
  } else {
    if (it->bytes > 0 && it->estado != DVR_FALHOU) v[k++] = AC_ASSISTIR;
    v[k++] = AC_APAGAR;
  }
  return k;
}
static const char *rotuloAcao(int a, int confirmando) {
  switch (a) {
    case AC_ASSISTIR: return "Assistir";
    case AC_PARAR: return "Parar";
    case AC_CANCELAR: return "Cancelar";
    case AC_APAGAR: return confirmando ? "Apagar mesmo?" : "Apagar";
    default: return "";
  }
}
static const char *iconeAcao(int a) {
  switch (a) {
    case AC_ASSISTIR: return "aj_play";
    case AC_PARAR: return "aj_square";
    case AC_CANCELAR: return "aj_circle-x";
    default: return "aj_trash";
  }
}

static void executar(int i, int a) {
  const DvrItem *it;
  int v[DU_ACOES], k;
  if (i < 0 || i >= n) return;
  it = &lista[i];
  k = acoes(it, v);
  if (a < 0 || a >= k) return;
  switch (v[a]) {
    case AC_ASSISTIR:
      dvrl_pedir_tocar(it->id);
      dvrui_fechar();
      break;
    case AC_PARAR: dvrl_parar(it->id); break;
    case AC_CANCELAR: dvrl_cancelar(it->id); break;
    case AC_APAGAR:
      if (confirmar != it->id) { confirmar = it->id; return; }
      dvrl_apagar(it->id);
      confirmar = 0;
      break;
  }
  confirmar = 0;
  recarregar();
  { int vv[DU_ACOES]; int kk = foco < n ? acoes(&lista[foco], vv) : 0; if (acaoFoco >= kk) acaoFoco = kk > 0 ? kk - 1 : 0; }
}

void dvrui_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int v[DU_ACOES], na;
  if (!aberto || e->type != SDL_KEYDOWN) return;
  k = e->key.keysym.sym;
  na = n > 0 && foco < n ? acoes(&lista[foco], v) : 0;
  if (k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE || k == SDLK_DELETE ||
      e->key.keysym.scancode == NV_SCANCODE_BACK) {
    if (confirmar) { confirmar = 0; return; }
    dvrui_fechar();
    return;
  }
  if (k == SDLK_UP) { if (foco > 0) { foco--; confirmar = 0; } return; }
  if (k == SDLK_DOWN) { if (foco + 1 < n) { foco++; confirmar = 0; } return; }
  if (k == SDLK_PAGEUP) { foco = foco > 5 ? foco - 5 : 0; confirmar = 0; return; }
  if (k == SDLK_PAGEDOWN) { foco = foco + 5 < n ? foco + 5 : (n > 0 ? n - 1 : 0); confirmar = 0; return; }
  if (k == SDLK_LEFT) { if (acaoFoco > 0) { acaoFoco--; confirmar = 0; } return; }
  if (k == SDLK_RIGHT) { if (acaoFoco + 1 < na) { acaoFoco++; confirmar = 0; } return; }
  if ((k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) && !e->key.repeat) {
    if (acaoFoco >= na) acaoFoco = na > 0 ? na - 1 : 0;
    executar(foco, acaoFoco);
  }
}

// --- toque e ponteiro -------------------------------------------------------------
static void ptFocar(int i, int a) { if (!aberto) return; if (foco != i || acaoFoco != a) confirmar = 0; foco = i; acaoFoco = a; }
static void ptAtivar(int i, int a) { if (!aberto) return; ptFocar(i, a); executar(i, a); }
static void ptFechar(int a, int b) { (void)a; (void)b; dvrui_fechar(); }
static float rolMax;
static int ptRolar(const PonteiroRolagem *e) {
  if (!aberto) return 0;
  if (e->fase == PONT_ROL_INICIO) {
    if (!e->eixoY) return 0;
#ifdef NV_TOUCH_UI
    arrastando = 1;
#endif
    return 1;
  }
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    float antes = rolAlvo;
    rolAlvo -= e->delta;
    if (rolAlvo < 0.0f) rolAlvo = 0.0f;
    if (rolAlvo > rolMax) rolAlvo = rolMax;
    rol = rolAlvo;
    return rolAlvo != antes;
  }
#ifdef NV_TOUCH_UI
  if (e->fase == PONT_ROL_FIM || e->fase == PONT_ROL_CANCELAR) arrastando = 0;
#endif
  return 1;
}

// --- desenho ----------------------------------------------------------------------
static void quando(time_t t, char *d, size_t nd) {
  struct tm lt;
  char h[16];
  if (!t || !localtime_r(&t, &lt)) { snprintf(d, nd, "--"); return; }
  hora_tela(h, sizeof h, &lt);
  snprintf(d, nd, "%02d/%02d %s", lt.tm_mday, lt.tm_mon + 1, h);
}

// A segunda linha de cada gravacao: canal, quando, duracao e tamanho.
static void meta(const DvrItem *it, time_t agora, char *d, size_t nd) {
  char q[40], dur[24], tam[24];
  dvrn_tamanho(it->bytes, tam, sizeof tam);
  plrui_decimal(tam);
  if (it->estado == DVR_GRAVANDO) {
    dvrn_duracao((long long)(agora - it->comecou), dur, sizeof dur);
    if (it->fim) {
      char h[16];
      hora_tela_t(h, sizeof h, it->fim);
      snprintf(d, nd, i18n("%s · gravando há %s · %s · até %s"), it->canal, dur, tam, h);
    } else snprintf(d, nd, i18n("%s · gravando há %s · %s"), it->canal, dur, tam);
  } else if (it->estado == DVR_AGENDADA) {
    char h[16];
    quando(it->ini, q, sizeof q);
    if (it->fim) { hora_tela_t(h, sizeof h, it->fim); snprintf(d, nd, "%s · %s – %s", it->canal, q, h); }
    else snprintf(d, nd, "%s · %s", it->canal, q);
  } else {
    quando(it->comecou ? it->comecou : it->ini, q, sizeof q);
    dvrn_duracao((long long)(it->terminou > it->comecou ? it->terminou - it->comecou : 0), dur, sizeof dur);
    if (it->estado == DVR_FALHOU) snprintf(d, nd, "%s · %s · %s", it->canal, q, i18n(dvrl_motivo_texto(it->motivo)));
    else if (it->estado == DVR_PARCIAL)
      snprintf(d, nd, "%s · %s · %s · %s · %s", it->canal, q, dur, tam, i18n(dvrl_motivo_texto(it->motivo)));
    else snprintf(d, nd, "%s · %s · %s · %s", it->canal, q, dur, tam);
  }
}

static const char *grupo(int estado) {
  if (estado == DVR_GRAVANDO) return "Gravando agora";
  if (estado == DVR_AGENDADA) return "Agendadas";
  return "Gravadas";
}
static int grupoDe(int estado) { return estado == DVR_GRAVANDO ? 0 : estado == DVR_AGENDADA ? 1 : 2; }

void dvrui_desenhar(Uint32 agora) {
  float dt, a, x, w, topo, y, linhaH, botH, pad, base;
  int mob = mobile(), i, tinta = plrui_tinta(), estreita;
  time_t agoraT = time(NULL);
  TxtLinha t;
  dt = ultimo ? (float)(agora - ultimo) / 1000.0f : 0.016f;
  if (dt > 0.1f) dt = 0.1f;
  ultimo = agora;
  if (pa_nivel() == PA_PARADO) entrada = aberto ? 1.0f : 0.0f;
  else entrada = anim_rampa(entrada, aberto ? 1.0f : 0.0f, dt, aberto ? 220.0f : 140.0f);
  if (entrada < 0.002f) { entrada = 0.0f; return; }
  if (aberto && agora - ultLista > 1000u) { ultLista = agora; recarregar(); }
  a = anim_suave(entrada);
  // Tamanhos: no Celular o canvas tem 1080 no lado curto (~360 dp), entao
  // 44 dp ~ 132 px; os botoes ficam com 136 e as linhas crescem junto.
  linhaH = mob ? 300.0f : 150.0f;
  botH = mob ? 136.0f : 64.0f;
  pad = mob ? 40.0f : 64.0f;
  w = NV_TELA_W - 2.0f * pad;
  if (w > 1500.0f) w = 1500.0f;
  x = (NV_TELA_W - w) * 0.5f;
  estreita = w < 1300.0f;
  if (!estreita) linhaH = mob ? 200.0f : 128.0f;

  ponteiro_camada();
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0.0f, 0.02f, 0.02f, 0.03f, 0.94f * a);
  if (aberto && entrada > 0.95f) ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, NULL, 0, 0);   // anteparo

  // CABECALHO: titulo, espaco e o X.
  topo = (mob ? 56.0f : 64.0f) + (1.0f - a) * 24.0f;
  t = txt_linha_corta(TXT_TITULO2, i18n("Gravações"), 246, 247, 252, 255, w - 200.0f);
  txt_desenhar_alpha(t, x, topo, a);
  { GfxRect fx = { x + w - botH, topo, botH, botH };
    plrui_botao_repouso(fx, a);
    gfx_icone((GfxRect){ fx.x + (fx.w - 36.0f) * 0.5f, fx.y + (fx.h - 36.0f) * 0.5f, 36.0f, 36.0f }, "aj_x", 1, 1, 1, a);
    if (aberto && entrada > 0.95f) ponteiro_alvo(fx.x, fx.y, fx.w, fx.h, NULL, ptFechar, 0, 0); }
  y = topo + (float)t.h + 18.0f;
  { long long usado = dvrl_usado(), lim = dvrl_limite(), livre = dvrl_livre();
    char u[24], l[24], f[24], linha[160];
    float frac = lim > 0 ? (float)((double)usado / (double)lim) : 0.0f;
    dvrn_tamanho(usado, u, sizeof u); plrui_decimal(u);
    dvrn_tamanho(lim, l, sizeof l); plrui_decimal(l);
    if (livre >= 0) {
      dvrn_tamanho(livre, f, sizeof f); plrui_decimal(f);
      snprintf(linha, sizeof linha, i18n("%s de %s usados · %s livres no aparelho"), u, l, f);
    } else snprintf(linha, sizeof linha, i18n("%s de %s usados"), u, l);
    t = txt_linha_corta(TXT_CAPTION, linha, 190, 193, 202, 255, w);
    txt_desenhar_alpha(t, x, y, a);
    y += (float)t.h + 12.0f;
    if (frac > 1.0f) frac = 1.0f;
    plrui_trilho((GfxRect){ x, y, w, 8.0f }, frac, frac > 0.9f ? 0.95f : 1.0f, frac > 0.9f ? 0.30f : 1.0f,
                 frac > 0.9f ? 0.28f : 1.0f, a);
    y += 8.0f + 16.0f; }
  t = txt_linha_corta(TXT_CAPTION2, i18n("As gravações agendadas só gravam com o app aberto (também em segundo plano)."),
                      150, 153, 162, 255, w);
  txt_desenhar_alpha(t, x, y, a);
  y += (float)t.h + 24.0f;
  base = y;

  if (!n) {
    float cy = base + 80.0f;
    gfx_icone((GfxRect){ x + (w - 96.0f) * 0.5f, cy, 96.0f, 96.0f }, "aj_circle-dot", 0.95f, 0.30f, 0.28f, a);
    t = txt_linha_corta(TXT_HEADLINE, i18n("Nenhuma gravação ainda"), 236, 237, 242, 255, w);
    txt_desenhar_alpha(t, x + (w - (float)t.w) * 0.5f, cy + 120.0f, a);
    t = txt_linha_corta(TXT_CAPTION, i18n("Grave pelo botão Gravar do player ou segurando OK num programa do guia."),
                        170, 173, 182, 255, w);
    txt_desenhar_alpha(t, x + (w - (float)t.w) * 0.5f, cy + 180.0f, a);
    return;
  }

  // ROLAGEM: a linha em foco fica a vista (D-pad); o dedo rola livre.
  { float vis = NV_TELA_H - base - 24.0f, total = 0.0f, yf = 0.0f;
    int g = -1;
    for (i = 0; i < n; i++) {
      if (grupoDe(lista[i].estado) != g) { g = grupoDe(lista[i].estado); total += 56.0f; }
      if (i == foco) yf = total;
      total += linhaH + 12.0f;
    }
    rolMax = total - vis > 0.0f ? total - vis : 0.0f;
#ifdef NV_TOUCH_UI
    if (!arrastando)
#endif
    {
      if (yf - rolAlvo < 0.0f) rolAlvo = yf - 56.0f;
      if (yf + linhaH - rolAlvo > vis) rolAlvo = yf + linhaH - vis;
      if (rolAlvo < 0.0f) rolAlvo = 0.0f;
      if (rolAlvo > rolMax) rolAlvo = rolMax;
      rol = anim_mola2(&rolV, rol, rolAlvo, dt, NV_MOLA_SCROLL);
    }
    if (aberto) ponteiro_rolagem(ptRolar); }

  { int g = -1;
    float yy = base - rol;
    for (i = 0; i < n; i++) {
      const DvrItem *it = &lista[i];
      int v[DU_ACOES], na = acoes(it, v), k, focado = i == foco;
      char m[400];
      float tx, bx, by, tw;
      GfxRect r;
      if (grupoDe(it->estado) != g) {
        g = grupoDe(it->estado);
        if (yy >= base - 4.0f && yy + 40.0f < NV_TELA_H) {
          t = txt_linha(TXT_CAPTION, i18n(grupo(it->estado)), 150, 153, 162, 255);
          txt_desenhar_alpha(t, x, yy + 12.0f, a);
        }
        yy += 56.0f;
      }
      r = (GfxRect){ x, yy, w, linhaH };
      yy += linhaH + 12.0f;
      if (r.y < base - 4.0f || r.y + r.h > NV_TELA_H + 1.0f) continue;   // fora da janela
      plrui_cartao(r, 22.0f, a);
      if (focado) gfx_cor(r, 22.0f / r.h, 1, 1, 1, 0.06f * a);
      // Icone do estado: ponto vermelho pulsando gravando; calendario agendada.
      { GfxRect ic = { r.x + 28.0f, r.y + 28.0f, 44.0f, 44.0f };
        if (it->estado == DVR_GRAVANDO) {
          float p = pa_nivel() == PA_PARADO ? 1.0f : 0.65f + 0.35f * (float)((agora / 500u) % 2u);
          gfx_cor((GfxRect){ ic.x + 8.0f, ic.y + 8.0f, 28.0f, 28.0f }, 0.5f, 0.95f, 0.22f, 0.20f, p * a);
        } else if (it->estado == DVR_AGENDADA) gfx_icone(ic, "aj_calendar", 0.85f, 0.87f, 0.92f, a);
        else if (it->estado == DVR_FALHOU) gfx_icone(ic, "aj_circle-alert", 0.95f, 0.45f, 0.40f, a);
        else gfx_icone(ic, "aj_circle-dot", it->estado == DVR_PARCIAL ? 0.95f : 0.85f,
                       it->estado == DVR_PARCIAL ? 0.70f : 0.87f, it->estado == DVR_PARCIAL ? 0.35f : 0.92f, a); }
      tx = r.x + 96.0f;
      // Botoes: a direita na tela larga, embaixo do texto na estreita.
      bx = r.x + r.w - 24.0f;
      tw = 0.0f;
      for (k = 0; k < na; k++) {
        const char *ro = i18n(rotuloAcao(v[k], confirmar == it->id));
        TxtLinha bt = txt_linha(TXT_CALLOUT, ro, 255, 255, 255, 255);
        tw += (float)bt.w + 44.0f + 48.0f + 16.0f;
      }
      if (estreita) { bx = tx; by = r.y + r.h - botH - 24.0f; }
      else { bx = r.x + r.w - 24.0f - tw; by = r.y + (r.h - botH) * 0.5f; }
      { float maxT = estreita ? r.x + r.w - 24.0f - tx : bx - 24.0f - tx;
        const char *tit = it->titulo[0] ? it->titulo : it->canal;
        t = txt_linha_corta_cru(TXT_CALLOUT, tit, 246, 247, 252, 255, maxT);
        txt_desenhar_alpha(t, tx, r.y + 26.0f, a);
        meta(it, agoraT, m, sizeof m);
        t = txt_linha_corta(TXT_CAPTION2, m, 176, 179, 188, 255, maxT);
        txt_desenhar_alpha(t, tx, r.y + 26.0f + 46.0f, a); }
      for (k = 0; k < na; k++) {
        int conf = confirmar == it->id && v[k] == AC_APAGAR;
        const char *ro = i18n(rotuloAcao(v[k], conf));
        TxtLinha bt = txt_linha(TXT_CALLOUT, ro, 255, 255, 255, 255);
        float bw = (float)bt.w + 44.0f + 48.0f;
        GfxRect b = { bx, by, bw, botH };
        int bf = focado && k == acaoFoco;
        int c = bf ? tinta : 240;
        float kc = bf ? (float)tinta / 255.0f : 1.0f;
        if (bf) plrui_pilula_foco(b, a);
        else plrui_botao_repouso(b, a);
        gfx_icone((GfxRect){ b.x + 22.0f, b.y + (b.h - 30.0f) * 0.5f, 30.0f, 30.0f }, iconeAcao(v[k]),
                  conf ? 1.0f : kc, conf ? 0.45f : kc, conf ? 0.40f : kc, a);
        bt = txt_linha(TXT_CALLOUT, ro, c, c, c, 255);
        txt_desenhar_alpha(bt, b.x + 22.0f + 30.0f + 14.0f, b.y + (b.h - (float)bt.h) * 0.5f, a);
        if (aberto && entrada > 0.95f) ponteiro_alvo(b.x, b.y, b.w, b.h, ptFocar, ptAtivar, i, k);
        bx += bw + 16.0f;
      }
    } }
}
