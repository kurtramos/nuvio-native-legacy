// Ver lmstudio_ui.h.
// LegacyMusic Studio (step 6): TV (D-pad) e Mobile (toque, 320 px -> 4K).
// Sem blur por quadro (usa GFX_CANAL_MUSICA congelado em GPU fraca / animacoes
// reduzidas); 3 visuais do Tocando agora (Padrao, Vinil 16 acabamentos + braco,
// Poster com letra palavra por palavra + arco/visualizador), Fila Familiar/Descoberta,
// Biblioteca Hi-Res (USB/dispositivo/.cue) e Meu servidor (Subsonic/Navidrome/Jellyfin).
#include "lmstudio_ui.h"
#include "lmstudio_core.h"
#include "lmstudio_lib.h"
#include "ajustes.h"
#include "castui.h"
#include "eqtela.h"
#include "gfx.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "legacytube.h"
#include "lmanim.h"
#include "lmletra.h"
#include "lmusica.h"
#include "ltbib.h"
#include "perfis.h"
#include "ponteiro.h"
#include "premium_anim.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"
#include "ytconta.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// --- Abas e zonas ------------------------------------------------------------------
enum { ST_INICIO = 0, ST_EXPLORAR = 1, ST_BIBLIOTECA = 2, ST_SERVIDOR = 3, ST_N_ABAS = 4 };
enum { ST_Z_TOPO = 0, ST_Z_CONTEUDO = 1, ST_Z_FONTES = 2 };
enum { ST_V_NAVEGAR = 0, ST_V_TOCANDO = 1, ST_V_FILA = 2 };
enum { ST_FILT_ALBUNS = 0, ST_FILT_ARTISTAS = 1, ST_FILT_PASTAS = 2, ST_FILT_PLAYLISTS = 3, ST_FILT_HIRES = 4, ST_FILT_N = 5 };

static int aba = ST_INICIO, zona = ST_Z_CONTEUDO, vista = ST_V_NAVEGAR;
static int cursorTopo, focoIdx, fonteSel = LMS_FONT_TODAS, filtSel = ST_FILT_ALBUNS;
static int sair, pediuRelogio;
static Uint32 agoraDes;

// Tocando agora: 0 = seletor de pele, 1 = controles principais, 2 = barra inferior / opcoes
static int npLinha = 1, npCol = 1;
static int filaZona = 1, filaFoco = 0, filaAcao = 0; // 0 = Familiar/Descoberta, 1 = lista, 2 = bottom pills
static int lyricsSheet, shareCardModal, contaModal, contaFoco;
static int srvModal, srvFoco, srvCampoEdit = -1;
static char srvUrlBuf[256], srvUserBuf[96], srvPassBuf[96], srvNomeBuf[96];
static char buscaTxt[96];
static int buscando;

// Animacao do vinil e cores da capa
static float vinilAng, bracoAng;
static LmsPaleta palAtual, palAlvo;
static char palId[64];
static float rolY;

// --- Helpers de layout responsivo --------------------------------------------------
static int modoMovel(void) { return layout_modo_mobile(); }
static int retrato(void) { return NV_TELA_H > NV_TELA_W; }
static int animReduzida(void) { return ajustes_animacoes_reduzidas() || pa_nivel() == PA_PARADO; }
static float x0(void) { return retrato() ? 24.0f : 64.0f; }
static float xDir(void) { return NV_TELA_W - x0(); }

static void alvoToque(GfxRect r, PonteiroFn foc, PonteiroFn atv, int a, int b) {
  if (modoMovel()) {
    float m = 52.0f;
    if (r.w < m) { r.x -= (m - r.w) * 0.5f; r.w = m; }
    if (r.h < m) { r.y -= (m - r.h) * 0.5f; r.h = m; }
  }
  ponteiro_alvo(r.x, r.y, r.w, r.h, foc, atv, a, b);
}

static void fmtTempo(double seg, char *dst, size_t n) {
  int s = seg > 0 ? (int)(seg + 0.5) : 0;
  int m = s / 60;
  snprintf(dst, n, "%d:%02d", m, s % 60);
}

static const char *capaDe(const LtItem *it, char *buf, size_t n) {
  if (!it) return "";
  if (it->capa[0]) return it->capa;
  if (it->id[0] && strncmp(it->id, "loc:", 4) && strncmp(it->id, "sub:", 4)) {
    snprintf(buf, n, "https://i.ytimg.com/vi/%s/hqdefault.jpg", it->id);
    return buf;
  }
  return "";
}

static void atualizarPaleta(const LtItem *cur, float dt) {
  if (!ajustes_lm_cores_capa() || !cur || !cur->id[0]) {
    lms_cores_capa(NULL, &palAlvo);
    palId[0] = 0;
  } else if (strcmp(palId, cur->id)) {
    char cbuf[256];
    const char *url = capaDe(cur, cbuf, sizeof cbuf);
    unsigned char px[16 * 16 * 4];
    if (url[0] && tex_cores(url, px)) {
      lms_cores_capa(px, &palAlvo);
      snprintf(palId, sizeof palId, "%s", cur->id);
    } else if (!palId[0]) {
      lms_cores_capa(NULL, &palAlvo);
    }
  }
  float k = animReduzida() ? 1.0f : fminf(1.0f, dt * 4.0f);
  for (int i = 0; i < 3; i++) {
    palAtual.acento[i] += (palAlvo.acento[i] - palAtual.acento[i]) * k;
    palAtual.brilho[i] += (palAlvo.brilho[i] - palAtual.brilho[i]) * k;
    palAtual.fundo[i]  += (palAlvo.fundo[i]  - palAtual.fundo[i])  * k;
  }
}

static void desenharCapa(GfxRect r, const LtItem *it, float raioPx) {
  char buf[256];
  const char *url = capaDe(it, buf, sizeof buf);
  GLuint t = url[0] ? tex_obter_larg(url, r.w) : 0;
  if (!t) {
    gfx_cor(r, raioPx / r.h, 0.11f, 0.16f, 0.17f, 1.0f);
    gfx_luz_canto(r, raioPx / r.h, r.w * 0.25f, r.h * 0.25f, r.w * 0.8f,
                  palAtual.brilho[0], palAtual.brilho[1], palAtual.brilho[2], 0.55f);
    gfx_icone((GfxRect){ r.x + r.w * 0.32f, r.y + r.h * 0.32f, r.w * 0.36f, r.h * 0.36f },
              "aj_music", palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.72f);
    return;
  }
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(r, t, GFX_CARD, 0.0f, 0, 0, raioPx / r.h, 1, 1, 1, 1);
  gfx_card_forcar_cover_atual = 0.0f;
  gfx_tex_aspect_atual = 0.0f;
}

// --- Coleta de listas para Home / Explorar / Biblioteca / Servidor -----------------
static int obterRecentes(LtItem *out, int max) {
  const LtBib *b = legacytube_bib();
  int n = 0;
  if (b) {
    for (int i = 0; i < b->nHist && n < max; i++)
      if (b->hist[i].modo == LT_MUSICA) out[n++] = b->hist[i].it;
  }
  if (n < max) {
    LtItem tmp[20];
    int m = legacytube_itens_slot(LT_SLOT_INICIO, tmp, 20);
    for (int i = 0; i < m && n < max; i++) {
      int dup = 0;
      for (int j = 0; j < n; j++) if (!strcmp(out[j].id, tmp[i].id)) { dup = 1; break; }
      if (!dup) out[n++] = tmp[i];
    }
  }
  return n;
}

static void tocarMix(int idx) {
  static LtItem lista[32];
  int n = 0;
  if (idx == 2) {
    // Hi-Res Picks: faixas locais Hi-Res ou do servidor
    LmsFaixa fx[32];
    int nf = lmstudio_lib_faixas(LMS_FONT_TODAS, 1, fx, 32);
    for (int i = 0; i < nf; i++) lmstudio_lib_para_ltitem(&fx[i], &lista[n++]);
  }
  if (n == 0 && idx == 0) n = obterRecentes(lista, 24);
  if (n == 0) n = lmus_lista_itens(LM_L_PARAVOCE, lista, 24);
  if (n == 0) n = legacytube_itens_slot(LT_SLOT_INICIO, lista, 24);
  if (n > 0) {
    ajustes_lm_definir_autoplay_estilo(idx == 1 ? 1 : 0);
    lmus_tocar_lista(lista, n, 0);
    vista = ST_V_TOCANDO;
  } else {
    ilha_avisar("studio_mix", ILHA_INFO, "aj_music", i18n("Carregando músicas…"), 2200u, 0);
  }
}

// --- Abertura e ciclo de vida ------------------------------------------------------
void lmstudio_ui_abrir(void) {
  sair = 0; pediuRelogio = 0;
  vista = ST_V_NAVEGAR;
  lyricsSheet = shareCardModal = contaModal = srvModal = 0;
  rolY = 0.0f;
  lms_cores_capa(NULL, &palAtual);
  palAlvo = palAtual;
  palId[0] = 0;
  lmstudio_lib_iniciar();
  lmstudio_lib_escanear_local(0);
  lmstudio_lib_atualizar_servidor(0);
  ytconta_garantir(0);
  legacytube_buscar(LT_MUSICA, "");
}

int lmstudio_ui_quer_sair(void) { int r = sair; sair = 0; return r; }
int lmstudio_ui_pediu_relogio(void) { int r = pediuRelogio; pediuRelogio = 0; return r; }

// --- Fundo pintado no canal leve GFX_CANAL_MUSICA ----------------------------------
typedef struct { LmsPaleta p; float w, h, t; int np; } StFundo;
static StFundo stFundo;
static void pintarFundoStudio(void *u) {
  const StFundo *f = u;
  GfxRect tela = { 0, 0, f->w, f->h };
  float kx = f->w / 1920.0f, ky = f->h / 1080.0f, kr = kx < ky ? kx : ky;
  float dr = animReduzida() ? 0.0f : sinf(f->t * 0.45f);
  gfx_cor(tela, 0, f->p.fundo[0], f->p.fundo[1], f->p.fundo[2], 1.0f);
  gfx_luz_canto(tela, 0, (420.0f + 90.0f * dr) * kx, (260.0f + 40.0f * dr) * ky, 740.0f * kr,
                f->p.brilho[0], f->p.brilho[1], f->p.brilho[2], f->np ? 0.62f : 0.48f);
  gfx_luz_canto(tela, 0, (1480.0f - 80.0f * dr) * kx, (760.0f - 30.0f * dr) * ky, 620.0f * kr,
                f->p.acento[0] * 0.45f, f->p.acento[1] * 0.45f, f->p.acento[2] * 0.45f, 0.30f);
  gfx_cor(tela, 0, 0.02f, 0.03f, 0.04f, 0.42f);
}

static void desenharFundo(void) {
  double s = agoraDes * 0.001;
  float hz = animReduzida() || gfx_efeitos_minimos() ? 0.0f : 15.0f;
  float q = hz > 0.0f ? floorf((float)(s * hz)) : 0.0f;
  float k[11];
  GLuint t;
  stFundo.p = palAtual; stFundo.w = NV_TELA_W; stFundo.h = NV_TELA_H;
  stFundo.t = hz > 0.0f ? q / hz : 0.0f; stFundo.np = vista != ST_V_NAVEGAR;
  k[0] = (float)stFundo.np; k[1] = fmodf(q, 100000.0f); k[2] = stFundo.w; k[3] = stFundo.h;
  k[4] = palAtual.brilho[0]; k[5] = palAtual.brilho[1]; k[6] = palAtual.brilho[2];
  k[7] = palAtual.fundo[0]; k[8] = palAtual.fundo[1]; k[9] = palAtual.fundo[2];
  k[10] = palAtual.acento[1];
  t = gfx_luz_canal(GFX_CANAL_MUSICA, k, 11, pintarFundoStudio, &stFundo);
  if (t) gfx_luz_canal_desenhar(t, 1.0f, NULL, 1);
  else gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, palAtual.fundo[0], palAtual.fundo[1], palAtual.fundo[2], 1.0f);
}

// --- Callbacks de ponteiro / toque -------------------------------------------------
static void ptAba(int a, int b) {
  (void)b;
  vista = ST_V_NAVEGAR; aba = a; zona = ST_Z_CONTEUDO; focoIdx = 0; rolY = 0.0f;
  if (a == ST_SERVIDOR) lmstudio_lib_atualizar_servidor(0);
  if (a == ST_BIBLIOTECA) lmstudio_lib_escanear_local(0);
}
static void ptAbrirTocando(int a, int b) { (void)a; (void)b; if (lmus_tem()) vista = ST_V_TOCANDO; }
static void ptAbrirBusca(int a, int b) { (void)a; (void)b; buscando = 1; teclado_abrir_com(i18n("Buscar música"), "", 64, NULL, buscaTxt); }
static void ptAbrirAjustes(int a, int b) { (void)a; (void)b; ajustes_pedir_abrir_modulo(4); }
static void ptAbrirConta(int a, int b) { (void)a; (void)b; contaModal = 1; contaFoco = 0; }
static void ptSkin(int s, int b) { (void)b; ajustes_lm_definir_skin(s); }
static void ptMix(int i, int b) { (void)b; tocarMix(i); }
static void ptRecente(int i, int b) {
  (void)b;
  LtItem r[12];
  int n = obterRecentes(r, 12);
  if (i >= 0 && i < n) { lmus_tocar_lista(r, n, i); vista = ST_V_TOCANDO; }
}
static void ptFonte(int f, int b) { (void)b; fonteSel = f; focoIdx = 0; rolY = 0.0f; }
static void ptFiltro(int f, int b) { (void)b; filtSel = f; focoIdx = 0; rolY = 0.0f; }
static void ptFaixaLib(int idx, int b) {
  (void)b;
  static LmsFaixa fx[LMS_LIB_MAX];
  static LtItem its[LM_FILA_MAX];
  int nf = lmstudio_lib_faixas(aba == ST_SERVIDOR ? LMS_FONT_SERV : fonteSel, filtSel == ST_FILT_HIRES, fx, LMS_LIB_MAX);
  if (idx < 0 || idx >= nf) return;
  int lim = nf < LM_FILA_MAX ? nf : LM_FILA_MAX;
  int ini = idx >= lim ? idx - lim + 1 : 0;
  for (int i = 0; i < lim && ini + i < nf; i++) lmstudio_lib_para_ltitem(&fx[ini + i], &its[i]);
  lmus_tocar_lista(its, lim, idx - ini);
  vista = ST_V_TOCANDO;
}
static void ptSrvAbrir(int a, int b) {
  (void)a; (void)b;
  LmsServidorCfg c;
  lmstudio_lib_servidor_obter(&c);
  snprintf(srvUrlBuf, sizeof srvUrlBuf, "%s", c.url);
  snprintf(srvUserBuf, sizeof srvUserBuf, "%s", c.usuario);
  snprintf(srvPassBuf, sizeof srvPassBuf, "%s", c.senha);
  snprintf(srvNomeBuf, sizeof srvNomeBuf, "%s", c.nome[0] ? c.nome : "Home NAS");
  srvModal = 1; srvFoco = 0; srvCampoEdit = -1;
}
static void ptNpAcao(int ac, int b) {
  (void)b;
  LtItem cur;
  switch (ac) {
    case 0: lmus_anterior(); break;
    case 1: lmus_alternar_pausa(); break;
    case 2: lmus_proxima(); break;
    case 3: if (lmus_atual(&cur)) { ltbib_depois_alternar(legacytube_bib(), LT_MUSICA, &cur, (long long)time(NULL)); legacytube_bib_gravar(); } break;
    case 4: eqtela_abrir(); break;
    case 5: ajustes_lm_definir_vinil((ajustes_lm_vinil() + 1) % LMS_VINIL_N); break;
    case 10: lyricsSheet = !lyricsSheet; break;
    case 11: castui_abrir_envio(); break;
    case 12: vista = (vista == ST_V_FILA ? ST_V_TOCANDO : ST_V_FILA); filaFoco = 0; break;
    case 13: ajustes_lm_definir_romanizar(!ajustes_lm_romanizar()); break;
    case 14: if (lmus_atual(&cur)) { int ms = lmstudio_lib_offset_obter(cur.id) + 200; if (ms > 2000) ms = -2000; lmstudio_lib_offset_definir(cur.id, ms); } break;
    case 15: shareCardModal = !shareCardModal; break;
    default: break;
  }
}
static void ptFilaEstilo(int est, int b) { (void)b; ajustes_lm_definir_autoplay_estilo(est); }
static void ptFilaItem(int k, int b) { (void)b; lmus_ir(k); vista = ST_V_TOCANDO; }
static void ptFilaBottom(int a, int b) {
  (void)b;
  if (a == 0) lmus_aleatorio_alternar();
  else if (a == 1) lmus_repetir_ciclar();
  else ajustes_lm_definir_autoplay_estilo(1 - ajustes_lm_autoplay_estilo());
}
static void ptFecharModal(int a, int b) { (void)a; (void)b; contaModal = srvModal = shareCardModal = lyricsSheet = 0; }
static void ptContaAcao(int i, int b) {
  (void)b;
  int lig = ytconta_ligada();
  contaModal = 0;
  if (i == 0) {
    if (lig) { ytconta_garantir(1); ilha_avisar("ytconta_sync", ILHA_INFO, "aj_refresh-cw", i18n("Sincronizando conta do YouTube…"), 2600u, 0); }
    else ajustes_pedir_abrir_modulo(5);
  } else if (i == 1) {
    ajustes_pedir_abrir_modulo(lig ? 5 : 4);
  }
}
static void ptSrvItem(int i, int b) {
  (void)b;
  if (i == 0) { srvCampoEdit = 0; teclado_abrir_com(i18n("Endereço do servidor"), "http://192.168.1.20:4533", 200, NULL, srvUrlBuf); }
  else if (i == 1) { srvCampoEdit = 1; teclado_abrir_com(i18n("Usuário"), "", 64, NULL, srvUserBuf); }
  else if (i == 2) { srvCampoEdit = 2; teclado_abrir_com(i18n("Senha"), "", 64, NULL, srvPassBuf); teclado_tipo(TECLADO_TIPO_SENHA); }
  else if (i == 3) {
    lmstudio_lib_servidor_salvar(srvUrlBuf, srvUserBuf, srvPassBuf, srvNomeBuf);
    srvModal = 0;
    ilha_avisar("studio_srv", ILHA_INFO, "aj_server", i18n("Conectando ao servidor…"), 2600u, 0);
  } else if (i == 4) {
    lmstudio_lib_servidor_desconectar();
    srvModal = 0;
  } else {
    srvModal = 0;
  }
}

// --- Barra superior (TV) e barra inferior flutuante (Phone) ------------------------
static void desenharTopoTV(void) {
  const char *tabs[ST_N_ABAS] = { i18n("Início"), i18n("Explorar"), i18n("Biblioteca"), i18n("Meu servidor") };
  float lx = x0(), y = 38.0f, h = 54.0f, yc = y + h * 0.5f;
  float ar = palAtual.acento[0], ag = palAtual.acento[1], ab = palAtual.acento[2];
  // Emblema disco + LegacyMusic + pilula STUDIO
  gfx_anel((GfxRect){ lx, yc - 16.0f, 32.0f, 32.0f }, 0.5f, 3.0f, ar, ag, ab, 0.95f);
  gfx_cor((GfxRect){ lx + 11.0f, yc - 5.0f, 10.0f, 10.0f }, 0.5f, ar, ag, ab, 0.95f);
  lx += 44.0f;
  { TxtLinha t = txt_linha(TXT_AJ_TIT28, "LegacyMusic", 243, 245, 248, 255);
    txt_desenhar(t, lx, yc - t.h * 0.5f);
    lx += t.w + 14.0f; }
  { TxtLinha st = txt_linha(TXT_G16B, "STUDIO", 10, 24, 20, 255);
    GfxRect pr = { lx, yc - 15.0f, (float)st.w + 22.0f, 30.0f };
    gfx_cor(pr, 0.5f, ar, ag, ab, 0.96f);
    txt_desenhar(st, pr.x + 11.0f, yc - st.h * 0.5f);
    lx = pr.x + pr.w + 34.0f; }
  // 4 Abas
  for (int i = 0; i < ST_N_ABAS; i++) {
    int sel = aba == i, foc = zona == ST_Z_TOPO && cursorTopo == i;
    TxtLinha l = txt_linha(TXT_G21B, tabs[i], (sel || foc) ? 14 : 225, (sel || foc) ? 20 : 230, (sel || foc) ? 24 : 236, 255);
    GfxRect r = { lx, y + 3.0f, (float)l.w + 38.0f, h - 6.0f };
    if (sel) gfx_cor(r, 0.5f, 0.95f, 0.96f, 0.98f, 1.0f);
    else if (foc) gfx_cor(r, 0.5f, ar, ag, ab, 0.94f);
    else gfx_cor(r, 0.5f, 1, 1, 1, 0.05f);
    if (foc) gfx_anel_fora(r, 0.5f, 2.0f, 3.0f, 1, 1, 1, 0.95f);
    txt_desenhar(l, r.x + 19.0f, yc - l.h * 0.5f);
    alvoToque(r, NULL, ptAba, i, 0);
    lx = r.x + r.w + 12.0f;
  }
  // Direita: Avatar, Engrenagem, Busca, Mini Tocando agora
  float rx = xDir();
  // Avatar (cursorTopo == 7)
  { GfxRect av = { rx - h, y, h, h };
    int foc = zona == ST_Z_TOPO && cursorTopo == 7;
    gfx_cor(av, 0.5f, 0.98f, 0.64f, 0.52f, 0.92f);
    gfx_icone((GfxRect){ av.x + 15.0f, av.y + 15.0f, 24.0f, 24.0f }, "aj_user", 0.08f, 0.10f, 0.12f, 0.92f);
    if (ytconta_ligada()) gfx_cor((GfxRect){ av.x + av.w - 13.0f, av.y + av.h - 13.0f, 11.0f, 11.0f }, 0.5f, 0.22f, 0.88f, 0.48f, 1.0f);
    if (foc) gfx_anel_fora(av, 0.5f, 2.0f, 3.0f, 1, 1, 1, 0.95f);
    alvoToque(av, NULL, ptAbrirConta, 0, 0);
    rx -= h + 14.0f; }
  // Engrenagem (cursorTopo == 6)
  { GfxRect sr = { rx - h, y, h, h };
    int foc = zona == ST_Z_TOPO && cursorTopo == 6;
    gfx_cor(sr, 0.5f, 1, 1, 1, foc ? 0.95f : 0.10f);
    if (foc) gfx_anel_fora(sr, 0.5f, 2.0f, 3.0f, 1, 1, 1, 0.95f);
    { float kc = foc ? 0.06f : 0.95f;
      gfx_icone((GfxRect){ sr.x + 15.0f, sr.y + 15.0f, 24.0f, 24.0f }, "aj_settings", kc, kc, kc, 0.95f); }
    alvoToque(sr, NULL, ptAbrirAjustes, 0, 0);
    rx -= h + 14.0f; }
  // Busca (cursorTopo == 5)
  { GfxRect br = { rx - h, y, h, h };
    int foc = zona == ST_Z_TOPO && cursorTopo == 5;
    gfx_cor(br, 0.5f, 1, 1, 1, foc ? 0.95f : 0.10f);
    if (foc) gfx_anel_fora(br, 0.5f, 2.0f, 3.0f, 1, 1, 1, 0.95f);
    { float kc = foc ? 0.06f : 0.95f;
      gfx_icone((GfxRect){ br.x + 15.0f, br.y + 15.0f, 24.0f, 24.0f }, "aj_search", kc, kc, kc, 0.95f); }
    alvoToque(br, NULL, ptAbrirBusca, 0, 0);
    rx -= h + 14.0f; }
  // Mini Now Playing pill (cursorTopo == 4)
  { LtItem cur;
    if (lmus_atual(&cur) && rx - lx > 220.0f) {
      float mw = fminf(280.0f, rx - lx - 16.0f);
      GfxRect mp = { rx - mw, y, mw, h };
      int foc = zona == ST_Z_TOPO && cursorTopo == 4;
      gfx_cor(mp, 0.5f, 1, 1, 1, foc ? 0.22f : 0.10f);
      gfx_anel(mp, 0.5f, 1.5f, foc ? 1.0f : ar, foc ? 1.0f : ag, foc ? 1.0f : ab, foc ? 0.95f : 0.35f);
      desenharCapa((GfxRect){ mp.x + 7.0f, mp.y + 7.0f, h - 14.0f, h - 14.0f }, &cur, (h - 14.0f) * 0.5f);
      // 3 barras EQ
      for (int b = 0; b < 3; b++) {
        float eh = 8.0f + 12.0f * lmanim_eq(agoraDes * 0.001, b, lmus_estado() == LM_TOCANDO && !animReduzida() ? 1.0f : 0.2f);
        gfx_cor((GfxRect){ mp.x + h + 4.0f + b * 6.0f, yc - eh * 0.5f, 3.5f, eh }, 0.5f, ar, ag, ab, 0.95f);
      }
      { TxtLinha nt = txt_linha_corta(TXT_BODY, cur.titulo, 245, 247, 250, 255, mw - h - 38.0f);
        txt_desenhar(nt, mp.x + h + 26.0f, yc - nt.h * 0.5f); }
      alvoToque(mp, NULL, ptAbrirTocando, 0, 0);
    } }
}

static void desenharBarraPhone(void) {
  float lx = x0(), W = NV_TELA_W, y = NV_TELA_H - 96.0f, h = 68.0f, yc = y + h * 0.5f;
  // Home button
  GfxRect bh = { lx, y, h, h };
  gfx_cor(bh, 0.5f, 1, 1, 1, aba == ST_INICIO ? 0.20f : 0.10f);
  gfx_icone((GfxRect){ bh.x + 19.0f, bh.y + 19.0f, 30.0f, 30.0f }, "aj_house", 1, 1, 1, 0.95f);
  alvoToque(bh, NULL, ptAba, ST_INICIO, 0);
  // Search button
  GfxRect bs = { W - lx - h, y, h, h };
  gfx_cor(bs, 0.5f, 1, 1, 1, 0.10f);
  gfx_icone((GfxRect){ bs.x + 19.0f, bs.y + 19.0f, 30.0f, 30.0f }, "aj_search", 1, 1, 1, 0.95f);
  alvoToque(bs, NULL, ptAbrirBusca, 0, 0);
  // Center Mini Now Playing / Library pill
  GfxRect mc = { bh.x + bh.w + 14.0f, y, bs.x - (bh.x + bh.w) - 28.0f, h };
  gfx_cor(mc, 0.5f, 0.08f, 0.12f, 0.13f, 0.94f);
  gfx_anel(mc, 0.5f, 1.0f, 1, 1, 1, 0.14f);
  { LtItem cur;
    if (lmus_atual(&cur)) {
      desenharCapa((GfxRect){ mc.x + 10.0f, mc.y + 10.0f, h - 20.0f, h - 20.0f }, &cur, 10.0f);
      { TxtLinha tt = txt_linha_corta(TXT_G21B, cur.titulo, 245, 248, 250, 255, mc.w - h - 62.0f);
        TxtLinha ta = txt_linha_corta(TXT_CAPTION2, cur.canal, 175, 192, 190, 255, mc.w - h - 62.0f);
        txt_desenhar(tt, mc.x + h, mc.y + 11.0f);
        txt_desenhar(ta, mc.x + h, mc.y + 37.0f); }
      alvoToque((GfxRect){ mc.x, mc.y, mc.w - 58.0f, mc.h }, NULL, ptAbrirTocando, 0, 0);
      GfxRect bp = { mc.x + mc.w - 56.0f, mc.y + 8.0f, 48.0f, h - 16.0f };
      gfx_icone((GfxRect){ bp.x + 11.0f, yc - 13.0f, 26.0f, 26.0f },
                lmus_estado() == LM_TOCANDO ? "aj_pause" : "aj_play", 1, 1, 1, 0.95f);
      alvoToque(bp, NULL, ptNpAcao, 1, 0);
    } else {
      TxtLinha t = txt_linha(TXT_BODY, i18n("Biblioteca"), 225, 232, 236, 255);
      txt_desenhar(t, mc.x + (mc.w - t.w) * 0.5f, yc - t.h * 0.5f);
      alvoToque(mc, NULL, ptAba, ST_BIBLIOTECA, 0);
    } }
}

// --- Tela INICIO (Studio Home, TV + Phone) -----------------------------------------
static void desenharInicio(void) {
  static const char *const MIX_N[6] = { "Late Night Mix", "Discovery Mix", "Hi-Res Picks", "Focus Flow", "Quiet Piano", "Live Sessions" };
  static const char *const MIX_S[6] = { "Familiar", "Descoberta", "Hi-Res", "Foco", "Calma", "Ao vivo" };
  LtItem rec[8], hero;
  int nRec = obterRecentes(rec, 8);
  int temCur = lmus_atual(&hero);
  if (!temCur && nRec > 0) hero = rec[0];
  else if (!temCur) { memset(&hero, 0, sizeof hero); snprintf(hero.titulo, sizeof hero.titulo, "%s", i18n("Pronto para ouvir")); snprintf(hero.canal, sizeof hero.canal, "LegacyMusic Studio"); }

  float lx = x0(), W = xDir() - lx;
  float ar = palAtual.acento[0], ag = palAtual.acento[1], ab = palAtual.acento[2];

  if (retrato()) {
    // Phone Home (Phone-Home.png)
    float y = 26.0f;
    { TxtLinha t = txt_linha(TXT_AJ_TIT28, "LegacyMusic", 245, 248, 250, 255);
      TxtLinha st = txt_linha(TXT_G16B, "STUDIO", 10, 24, 20, 255);
      txt_desenhar(t, lx, y + 10.0f);
      GfxRect pr = { lx + t.w + 10.0f, y + 12.0f, (float)st.w + 18.0f, 28.0f };
      gfx_cor(pr, 0.5f, ar, ag, ab, 0.96f);
      txt_desenhar(st, pr.x + 9.0f, pr.y + (pr.h - st.h) * 0.5f);
      GfxRect av = { xDir() - 48.0f, y, 48.0f, 48.0f };
      gfx_cor(av, 0.5f, 0.98f, 0.64f, 0.52f, 0.95f);
      alvoToque(av, NULL, ptAbrirConta, 0, 0);
      GfxRect sr = { av.x - 58.0f, y, 48.0f, 48.0f };
      gfx_cor(sr, 0.5f, 1, 1, 1, 0.10f);
      gfx_icone((GfxRect){ sr.x + 12.0f, sr.y + 12.0f, 24.0f, 24.0f }, "aj_settings", 1, 1, 1, 0.92f);
      alvoToque(sr, NULL, ptAbrirAjustes, 0, 0); }
    y += 72.0f;
    // Featured Hero
    txt_desenhar(txt_linha(TXT_HEADLINE, i18n("Em destaque"), 245, 248, 250, 255), lx, y);
    y += 46.0f;
    { GfxRect hr = { lx, y, W, fminf(460.0f, NV_TELA_H * 0.42f) };
      desenharCapa(hr, &hero, 24.0f);
      gfx_veu_css((GfxRect){ hr.x, hr.y + hr.h * 0.40f, hr.w, hr.h * 0.60f }, 24.0f / (hr.h * 0.60f), 1.0f, 1.0f, 0.85f);
      txt_desenhar(txt_linha_corta(TXT_CAPTION2, i18n("Continuar ouvindo"), 215, 228, 226, 255, hr.w - 40.0f), hr.x + 22.0f, hr.y + hr.h - 134.0f);
      txt_desenhar(txt_linha_corta(TXT_AJ_TIT28, hero.titulo, 250, 252, 254, 255, hr.w - 40.0f), hr.x + 22.0f, hr.y + hr.h - 106.0f);
      txt_desenhar(txt_linha_corta(TXT_BODY, hero.canal, 195, 212, 210, 255, hr.w - 40.0f), hr.x + 22.0f, hr.y + hr.h - 70.0f);
      alvoToque(hr, NULL, temCur ? ptAbrirTocando : ptRecente, 0, 0);
      y += hr.h + 26.0f; }
    // Recents
    txt_desenhar(txt_linha(TXT_HEADLINE, i18n("Recentes"), 245, 248, 250, 255), lx, y);
    y += 44.0f;
    for (int i = 0; i < nRec && i < 4 && y + 72.0f < NV_TELA_H - 110.0f; i++) {
      GfxRect rr = { lx, y, W, 68.0f };
      gfx_cor(rr, 14.0f / rr.h, 1, 1, 1, 0.05f);
      desenharCapa((GfxRect){ rr.x + 8.0f, rr.y + 8.0f, 52.0f, 52.0f }, &rec[i], 10.0f);
      txt_desenhar(txt_linha_corta(TXT_G21B, rec[i].titulo, 245, 248, 250, 255, rr.w - 90.0f), rr.x + 72.0f, rr.y + 10.0f);
      txt_desenhar(txt_linha_corta(TXT_CAPTION2, rec[i].canal, 175, 190, 190, 255, rr.w - 90.0f), rr.x + 72.0f, rr.y + 38.0f);
      alvoToque(rr, NULL, ptRecente, i, 0);
      y += 76.0f;
    }
    return;
  }

  // TV Studio Home (TV-Studio-Home.png)
  float yHero = 128.0f, hHero = 448.0f, wHero = W * 0.51f;
  // Esquerda: Hero "Continue listening"
  { GfxRect hr = { lx, yHero, wHero, hHero };
    int foc = zona == ST_Z_CONTEUDO && focoIdx == 0;
    char badge[64] = "", codec[16] = "", orig[96] = "";
    int bits = 0, hz = 0, kbps = 0;
    desenharCapa(hr, &hero, 24.0f);
    gfx_veu_css((GfxRect){ hr.x, hr.y + hr.h * 0.38f, hr.w, hr.h * 0.62f }, 24.0f / (hr.h * 0.62f), 1.0f, 1.0f, 0.88f);
    if (foc) gfx_anel_fora(hr, 24.0f / hr.h, 3.0f, 4.0f, 1, 1, 1, 0.96f);
    txt_desenhar(txt_linha(TXT_BODY, i18n("Continuar ouvindo"), 215, 228, 226, 255), hr.x + 34.0f, hr.y + hHero - 188.0f);
    txt_desenhar(txt_linha_corta(TXT_TITLE1, hero.titulo, 252, 254, 255, 255, hr.w - 68.0f), hr.x + 34.0f, hr.y + hHero - 152.0f);
    txt_desenhar(txt_linha_corta(TXT_BODY, hero.canal, 200, 215, 212, 255, hr.w - 68.0f), hr.x + 34.0f, hr.y + hHero - 96.0f);
    // Pilula "Tocando agora" / "Ouvir" + selo de qualidade
    { TxtLinha np = txt_linha(TXT_G21B, temCur ? i18n("Tocando agora") : i18n("Ouvir"), 12, 22, 18, 255);
      GfxRect pb = { hr.x + 34.0f, hr.y + hHero - 58.0f, (float)np.w + 36.0f, 38.0f };
      gfx_cor(pb, 0.5f, 0.96f, 0.97f, 0.98f, 1.0f);
      txt_desenhar(np, pb.x + 18.0f, pb.y + (pb.h - np.h) * 0.5f);
      if (lmus_audio_detalhe(codec, sizeof codec, &bits, &hz, &kbps, orig, sizeof orig))
        lms_badge_qualidade(codec, bits, hz, kbps, 2, 1, badge, sizeof badge);
      else snprintf(badge, sizeof badge, "Hi-Res · Studio");
      { TxtLinha qb = txt_linha_corta(TXT_CAPTION2, badge, 232, 242, 238, 255, hr.w - pb.w - 96.0f);
        GfxRect qr = { pb.x + pb.w + 14.0f, pb.y, (float)qb.w + 26.0f, 38.0f };
        gfx_cor(qr, 0.5f, 0.04f, 0.08f, 0.08f, 0.72f);
        gfx_anel(qr, 0.5f, 1.0f, 1, 1, 1, 0.24f);
        txt_desenhar(qb, qr.x + 13.0f, qr.y + (qr.h - qb.h) * 0.5f); } }
    alvoToque(hr, NULL, temCur ? ptAbrirTocando : ptRecente, 0, 0); }

  // Direita: Recentes (4 linhas)
  float rx = lx + wHero + 38.0f, rw = W - wHero - 38.0f;
  txt_desenhar(txt_linha(TXT_HEADLINE, i18n("Recentes"), 245, 248, 250, 255), rx, yHero + 4.0f);
  for (int i = 0; i < nRec && i < 4; i++) {
    GfxRect rr = { rx, yHero + 54.0f + i * 96.0f, rw, 84.0f };
    int foc = zona == ST_Z_CONTEUDO && focoIdx == 1 + i;
    int toc = temCur && !strcmp(hero.id, rec[i].id);
    gfx_cor(rr, 16.0f / rr.h, 1, 1, 1, foc ? 0.16f : toc ? 0.09f : 0.03f);
    if (foc) gfx_anel_fora(rr, 16.0f / rr.h, 2.0f, 3.0f, 1, 1, 1, 0.94f);
    desenharCapa((GfxRect){ rr.x + 12.0f, rr.y + 12.0f, 60.0f, 60.0f }, &rec[i], 10.0f);
    txt_desenhar(txt_linha_corta(TXT_G21B, rec[i].titulo, 245, 248, 250, 255, rr.w - 190.0f), rr.x + 88.0f, rr.y + 16.0f);
    txt_desenhar(txt_linha_corta(TXT_CAPTION2, rec[i].canal, 175, 192, 190, 255, rr.w - 190.0f), rr.x + 88.0f, rr.y + 46.0f);
    if (toc) {
      TxtLinha pl = txt_linha(TXT_G16B, i18n("TOCANDO"), (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), 255);
      txt_desenhar(pl, rr.x + rr.w - pl.w - 20.0f, rr.y + (rr.h - pl.h) * 0.5f);
    } else if (rec[i].duracao > 0) {
      char dt[16]; fmtTempo((double)rec[i].duracao, dt, sizeof dt);
      TxtLinha pl = txt_linha(TXT_CAPTION2, dt, 165, 175, 180, 255);
      txt_desenhar(pl, rr.x + rr.w - pl.w - 20.0f, rr.y + (rr.h - pl.h) * 0.5f);
    }
    alvoToque(rr, NULL, ptRecente, i, 0);
  }

  // Embaixo: "Mixes para voce" (6 cartoes quadrados)
  float ym = yHero + hHero + 34.0f;
  txt_desenhar(txt_linha(TXT_HEADLINE, i18n("Mixes para você"), 245, 248, 250, 255), lx, ym);
  float gap = 24.0f, cw = (W - gap * 5.0f) / 6.0f, cy = ym + 46.0f;
  for (int i = 0; i < 6; i++) {
    GfxRect cr = { lx + i * (cw + gap), cy, cw, cw };
    int foc = zona == ST_Z_CONTEUDO && focoIdx == 5 + i;
    if (i < nRec) desenharCapa(cr, &rec[i], 18.0f);
    else {
      float crR[6] = {0.42f,0.28f,0.72f,0.16f,0.52f,0.18f};
      float crG[6] = {0.16f,0.52f,0.36f,0.30f,0.58f,0.48f};
      float crB[6] = {0.56f,0.22f,0.24f,0.58f,0.56f,0.52f};
      gfx_cor(cr, 18.0f / cr.h, crR[i], crG[i], crB[i], 0.88f);
      gfx_icone((GfxRect){ cr.x + cw * 0.34f, cr.y + cw * 0.34f, cw * 0.32f, cw * 0.32f }, "aj_music", 1, 1, 1, 0.72f);
    }
    if (foc) gfx_anel_fora(cr, 18.0f / cr.h, 3.0f, 4.0f, 1, 1, 1, 0.96f);
    txt_desenhar(txt_linha_corta(TXT_G21B, MIX_N[i], 245, 248, 250, 255, cw), cr.x, cr.y + cw + 12.0f);
    txt_desenhar(txt_linha_corta(TXT_CAPTION2, i18n(MIX_S[i]), 168, 182, 182, 255, cw), cr.x, cr.y + cw + 40.0f);
    alvoToque((GfxRect){ cr.x, cr.y, cw, cw + 66.0f }, NULL, ptMix, i, 0);
  }
}

// --- Tela BIBLIOTECA & MEU SERVIDOR (TV-Hi-Res-Library-My-server.png + Phone) ------
static void desenharBiblioteca(void) {
  static LmsFaixa fx[LMS_LIB_MAX];
  int nTot = 0, nUsb = 0, nDisp = 0, nServ = 0;
  lmstudio_lib_contagens(&nTot, &nUsb, &nDisp, &nServ);
  LmsServidorCfg srv;
  lmstudio_lib_servidor_obter(&srv);
  int fonte = aba == ST_SERVIDOR ? LMS_FONT_SERV : fonteSel;
  int nf = lmstudio_lib_faixas(fonte, filtSel == ST_FILT_HIRES, fx, LMS_LIB_MAX);

  float lx = x0(), W = xDir() - lx;
  float ar = palAtual.acento[0], ag = palAtual.acento[1], ab = palAtual.acento[2];
  const char *filtRot[ST_FILT_N] = { i18n("Álbuns"), i18n("Artistas"), i18n("Pastas"), i18n("Playlists"), i18n("Só Hi-Res") };

  if (retrato()) {
    // Phone Library (Phone-Library-My-server.png)
    float y = 26.0f;
    txt_desenhar(txt_linha(TXT_TITLE1, aba == ST_SERVIDOR ? i18n("Meu servidor") : i18n("Biblioteca"), 248, 250, 252, 255), lx, y);
    y += 58.0f;
    // Fonte chips
    { const char *fn[4] = { i18n("Todas"), i18n("Pendrive USB"), i18n("Este aparelho"), i18n("Meu servidor") };
      float cx = lx;
      for (int i = 0; i < 4; i++) {
        int sel = fonte == i;
        TxtLinha l = txt_linha(TXT_BODY, fn[i], sel ? 12 : 220, sel ? 22 : 228, sel ? 20 : 232, 255);
        GfxRect r = { cx, y, (float)l.w + 28.0f, 44.0f };
        if (r.x + r.w > xDir()) break;
        gfx_cor(r, 0.5f, sel ? ar : 1.0f, sel ? ag : 1.0f, sel ? ab : 1.0f, sel ? 0.96f : 0.09f);
        txt_desenhar(l, r.x + 14.0f, r.y + (r.h - l.h) * 0.5f);
        alvoToque(r, NULL, ptFonte, i, 0);
        cx = r.x + r.w + 10.0f;
      } }
    y += 58.0f;
    // Banner servidor
    { GfxRect sb = { lx, y, W, 76.0f };
      char sub[120];
      gfx_cor(sb, 18.0f / sb.h, 1, 1, 1, 0.08f);
      gfx_icone((GfxRect){ sb.x + 18.0f, sb.y + 24.0f, 28.0f, 28.0f }, "aj_server", ar, ag, ab, 0.95f);
      txt_desenhar(txt_linha_corta(TXT_G21B, srv.nome[0] ? srv.nome : i18n("Conectar ao meu servidor"), 245, 248, 250, 255, sb.w - 96.0f), sb.x + 60.0f, sb.y + 12.0f);
      if (srv.conectado) snprintf(sub, sizeof sub, i18n("Conectado · %d músicas"), nServ);
      else snprintf(sub, sizeof sub, "%s", i18n("Navidrome, Jellyfin ou Subsonic"));
      txt_desenhar(txt_linha_corta(TXT_CAPTION2, sub, 175, 195, 192, 255, sb.w - 96.0f), sb.x + 60.0f, sb.y + 42.0f);
      gfx_cor((GfxRect){ sb.x + sb.w - 28.0f, sb.y + 32.0f, 12.0f, 12.0f }, 0.5f,
              srv.conectado ? ar : 0.6f, srv.conectado ? ag : 0.6f, srv.conectado ? ab : 0.6f, 0.95f);
      alvoToque(sb, NULL, ptSrvAbrir, 0, 0); }
    y += 92.0f;
    // Grade 2 colunas
    float gap = 16.0f, cw = (W - gap) * 0.5f;
    for (int i = 0; i < nf && i < 12; i++) {
      int col = i % 2, lin = i / 2;
      float cy = y + lin * (cw + 74.0f);
      if (cy > NV_TELA_H - 110.0f) break;
      GfxRect cr = { lx + col * (cw + gap), cy, cw, cw };
      LtItem it; lmstudio_lib_para_ltitem(&fx[i], &it);
      char bdg[32]; lms_badge_qualidade(fx[i].codec, fx[i].bits, fx[i].hz, fx[i].kbps, fx[i].canais, 0, bdg, sizeof bdg);
      desenharCapa(cr, &it, 18.0f);
      { TxtLinha bl = txt_linha(TXT_G16B, bdg, 10, 24, 20, 255);
        GfxRect br = { cr.x + 10.0f, cr.y + cr.h - 34.0f, (float)bl.w + 18.0f, 24.0f };
        gfx_cor(br, 8.0f / br.h, ar, ag, ab, 0.95f);
        txt_desenhar(bl, br.x + 9.0f, br.y + (br.h - bl.h) * 0.5f); }
      txt_desenhar(txt_linha_corta(TXT_BODY, fx[i].titulo, 245, 248, 250, 255, cw), cr.x, cr.y + cw + 8.0f);
      txt_desenhar(txt_linha_corta(TXT_CAPTION2, fx[i].artista, 175, 190, 190, 255, cw), cr.x, cr.y + cw + 36.0f);
      alvoToque((GfxRect){ cr.x, cr.y, cw, cw + 60.0f }, NULL, ptFaixaLib, i, 0);
    }
    if (nf == 0)
      txt_desenhar(txt_linha_corta(TXT_BODY, i18n("Nenhuma faixa encontrada nesta fonte ainda."), 175, 192, 190, 255, W), lx, y + 20.0f);
    return;
  }

  // TV Library & My Server (TV-Hi-Res-Library-My-server.png)
  float y0 = 128.0f, sideW = 360.0f;
  // Esquerda: SOURCES sidebar
  txt_desenhar(txt_linha(TXT_G16B, i18n("FONTES"), 155, 172, 170, 255), lx, y0);
  { const char *sn[4] = { i18n("Todas as músicas"), i18n("Pendrive USB"), i18n("Este aparelho"), srv.nome[0] ? srv.nome : i18n("Meu servidor") };
    const char *ic[4] = { "aj_music", "aj_hard-drive", "aj_smartphone", "aj_server" };
    int cnt[4] = { nTot, nUsb, nDisp, nServ };
    for (int i = 0; i < 4; i++) {
      GfxRect r = { lx, y0 + 34.0f + i * 64.0f, sideW, 56.0f };
      int sel = fonte == i, foc = zona == ST_Z_FONTES && focoIdx == i;
      gfx_cor(r, 14.0f / r.h, 1, 1, 1, sel ? 0.12f : 0.02f);
      if (foc) gfx_anel_fora(r, 14.0f / r.h, 2.0f, 3.0f, 1, 1, 1, 0.95f);
      gfx_icone((GfxRect){ r.x + 16.0f, r.y + 16.0f, 24.0f, 24.0f }, ic[i], 1, 1, 1, sel ? 1.0f : 0.72f);
      txt_desenhar(txt_linha_corta(TXT_G21B, sn[i], 245, 248, 250, 255, sideW - 110.0f), r.x + 54.0f, r.y + 14.0f);
      if (i == 3 && srv.conectado) {
        gfx_cor((GfxRect){ r.x + sideW - 26.0f, r.y + 22.0f, 12.0f, 12.0f }, 0.5f, ar, ag, ab, 0.95f);
      } else {
        char nb[16]; snprintf(nb, sizeof nb, "%d", cnt[i]);
        TxtLinha nl = txt_linha(TXT_CAPTION2, nb, 175, 190, 188, 255);
        txt_desenhar(nl, r.x + sideW - nl.w - 18.0f, r.y + (r.h - nl.h) * 0.5f);
      }
      alvoToque(r, NULL, ptFonte, i, 0);
    }
    // Cartao "Conectar ao meu servidor"
    GfxRect sc = { lx, y0 + 318.0f, sideW, 190.0f };
    int focS = zona == ST_Z_FONTES && focoIdx == 4;
    gfx_cor(sc, 20.0f / sc.h, 1, 1, 1, 0.06f);
    if (focS) gfx_anel_fora(sc, 20.0f / sc.h, 2.0f, 3.0f, 1, 1, 1, 0.95f);
    txt_desenhar(txt_linha(TXT_G21B, i18n("Conectar ao meu servidor"), 245, 248, 250, 255), sc.x + 22.0f, sc.y + 22.0f);
    txt_desenhar(txt_linha_corta(TXT_CAPTION2, i18n("Navidrome, Jellyfin ou Subsonic na sua rede."), 175, 192, 190, 255, sideW - 44.0f), sc.x + 22.0f, sc.y + 62.0f);
    txt_desenhar(txt_linha_corta(TXT_CAPTION2, srv.url[0] ? srv.url : i18n("OK para configurar"), (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), 255, sideW - 44.0f), sc.x + 22.0f, sc.y + 136.0f);
    alvoToque(sc, NULL, ptSrvAbrir, 0, 0); }

  // Direita: Filtros + Grade 5 colunas com selos Hi-Res
  float gx = lx + sideW + 38.0f, gw = W - sideW - 38.0f;
  { float px = gx;
    for (int i = 0; i < ST_FILT_N; i++) {
      int sel = filtSel == i;
      TxtLinha l = txt_linha(TXT_G21B, filtRot[i], sel ? 12 : 225, sel ? 22 : 230, sel ? 20 : 235, 255);
      GfxRect r = { px, y0, (float)l.w + 34.0f, 44.0f };
      gfx_cor(r, 0.5f, sel ? ar : 1.0f, sel ? ag : 1.0f, sel ? ab : 1.0f, sel ? 0.96f : 0.08f);
      txt_desenhar(l, r.x + 17.0f, r.y + (r.h - l.h) * 0.5f);
      alvoToque(r, NULL, ptFiltro, i, 0);
      px = r.x + r.w + 12.0f;
    } }
  if (nf == 0) {
    const char *msg = (fonte == LMS_FONT_SERV && !srv.url[0])
      ? i18n("Configure seu servidor Navidrome, Jellyfin ou Subsonic à esquerda.")
      : i18n("Nenhuma faixa encontrada nesta fonte ainda.");
    txt_desenhar(txt_linha_corta(TXT_BODY, msg, 180, 195, 195, 255, gw), gx, y0 + 96.0f);
    return;
  }
  float gap = 22.0f, cw = (gw - gap * 4.0f) / 5.0f;
  for (int i = 0; i < nf && i < 15; i++) {
    int col = i % 5, lin = i / 5;
    float cy = y0 + 70.0f + lin * (cw + 84.0f) - rolY;
    if (cy + cw < y0 + 60.0f || cy > NV_TELA_H) continue;
    GfxRect cr = { gx + col * (cw + gap), cy, cw, cw };
    int foc = zona == ST_Z_CONTEUDO && focoIdx == i;
    LtItem it; lmstudio_lib_para_ltitem(&fx[i], &it);
    char bdg[32]; lms_badge_qualidade(fx[i].codec, fx[i].bits, fx[i].hz, fx[i].kbps, fx[i].canais, 0, bdg, sizeof bdg);
    desenharCapa(cr, &it, 18.0f);
    if (foc) gfx_anel_fora(cr, 18.0f / cr.h, 3.0f, 4.0f, 1, 1, 1, 0.96f);
    { TxtLinha bl = txt_linha(TXT_G16B, bdg, 10, 24, 20, 255);
      GfxRect br = { cr.x + 12.0f, cr.y + cr.h - 36.0f, (float)bl.w + 20.0f, 26.0f };
      gfx_cor(br, 8.0f / br.h, ar, ag, ab, 0.95f);
      txt_desenhar(bl, br.x + 10.0f, br.y + (br.h - bl.h) * 0.5f); }
    txt_desenhar(txt_linha_corta(TXT_G21B, fx[i].titulo, 245, 248, 250, 255, cw), cr.x, cr.y + cw + 10.0f);
    txt_desenhar(txt_linha_corta(TXT_CAPTION2, fx[i].artista, 175, 190, 190, 255, cw), cr.x, cr.y + cw + 40.0f);
    alvoToque((GfxRect){ cr.x, cr.y, cw, cw + 68.0f }, NULL, ptFaixaLib, i, 0);
  }
}

// --- Tela TOCANDO AGORA: 3 Visuais (Padrao, Vinil, Poster) -------------------------
static void desenharSeletorPele(float rx, float y) {
  const char *ns[3] = { i18n("Padrão"), i18n("Vinil"), i18n("Pôster") };
  int skin = ajustes_lm_skin();
  float ar = palAtual.acento[0], ag = palAtual.acento[1], ab = palAtual.acento[2];
  float tw = 306.0f, h = 48.0f;
  GfxRect tr = { rx - tw, y, tw, h };
  gfx_cor(tr, 0.5f, 0.06f, 0.10f, 0.11f, 0.82f);
  gfx_anel(tr, 0.5f, 1.0f, 1, 1, 1, 0.18f);
  for (int i = 0; i < 3; i++) {
    GfxRect pr = { tr.x + 5.0f + i * 99.0f, tr.y + 5.0f, 97.0f, h - 10.0f };
    int sel = skin == i, foc = npLinha == 0 && npCol == i;
    if (sel) gfx_cor(pr, 0.5f, ar, ag, ab, 0.96f);
    else if (foc) gfx_cor(pr, 0.5f, 1, 1, 1, 0.18f);
    if (foc) gfx_anel_fora(pr, 0.5f, 2.0f, 2.5f, 1, 1, 1, 0.95f);
    { TxtLinha l = txt_linha(TXT_G16B, ns[i], sel ? 10 : 230, sel ? 24 : 235, sel ? 20 : 238, 255);
      txt_desenhar(l, pr.x + (pr.w - l.w) * 0.5f, pr.y + (pr.h - l.h) * 0.5f); }
    alvoToque(pr, NULL, ptSkin, i, 0);
  }
}

static void desenharDiscoVinil(float cx, float cy, float R, const LtItem *cur) {
  int vi = ajustes_lm_vinil();
  const LmsVinil *v = &LMS_VINIL[vi];
  // Sombra
  gfx_cor((GfxRect){ cx - R - 10.0f, cy - R + 12.0f, (R + 10.0f) * 2.0f, (R + 10.0f) * 2.0f }, 0.5f, 0, 0, 0, 0.45f);
  // Corpo do vinil translucido com cor do acabamento
  gfx_cor((GfxRect){ cx - R, cy - R, R * 2.0f, R * 2.0f }, 0.5f, v->r, v->g, v->b, 0.96f);
  // Sulcos concentricos
  for (int g = 1; g <= 10; g++) {
    float rg = R * (0.42f + 0.054f * g);
    gfx_anel((GfxRect){ cx - rg, cy - rg, rg * 2.0f, rg * 2.0f }, 0.5f, 1.2f, v->gr, v->gg, v->gb, g % 2 ? 0.24f : 0.12f);
  }
  // Reflexo estatico diagonal sobre a camada giratoria
  gfx_luz_canto((GfxRect){ cx - R, cy - R, R * 2.0f, R * 2.0f }, 0.5f, R * 0.55f, R * 0.45f, R * 1.1f, 1, 1, 1, 0.18f);
  // Marcador giratorio discreto no disco (mostra a rotacao sem shader pesado)
  { float mr = R * 0.72f;
    float mx = cx + cosf(vinilAng) * mr, my = cy + sinf(vinilAng) * mr;
    gfx_cor((GfxRect){ mx - 4.0f, my - 4.0f, 8.0f, 8.0f }, 0.5f, 1, 1, 1, 0.22f); }
  // Rotulo central com a capa do album + furo
  float lr = R * 0.36f;
  desenharCapa((GfxRect){ cx - lr, cy - lr, lr * 2.0f, lr * 2.0f }, cur, lr);
  gfx_anel((GfxRect){ cx - lr, cy - lr, lr * 2.0f, lr * 2.0f }, 0.5f, 2.0f, 0, 0, 0, 0.55f);
  gfx_cor((GfxRect){ cx - 9.0f, cy - 9.0f, 18.0f, 18.0f }, 0.5f, 0.78f, 0.82f, 0.84f, 0.95f);
  // Braco cromado (base + haste segmentada + capsula)
  float px = cx + R * 0.82f, py = cy - R * 0.82f;
  gfx_cor((GfxRect){ px - 38.0f, py - 38.0f, 76.0f, 76.0f }, 0.5f, 0.08f, 0.10f, 0.11f, 0.90f);
  gfx_cor((GfxRect){ px - 20.0f, py - 20.0f, 40.0f, 40.0f }, 0.5f, 0.78f, 0.82f, 0.85f, 0.95f);
  float ang = 1.72f + bracoAng * 0.26f;
  float len = R * 1.32f;
  for (int s = 0; s < 18; s++) {
    float f = (float)s / 17.0f;
    float sx = px + cosf(ang) * len * f;
    float sy = py + sinf(ang) * len * f;
    gfx_cor((GfxRect){ sx - 5.0f, sy - 5.0f, 10.0f, 10.0f }, 0.5f, 0.84f, 0.87f, 0.90f, 0.95f);
  }
  { float hx = px + cosf(ang) * len, hy = py + sinf(ang) * len;
    gfx_cor((GfxRect){ hx - 12.0f, hy - 22.0f, 24.0f, 44.0f }, 0.25f, 0.14f, 0.16f, 0.18f, 0.98f); }
}

static void letraAtualTextos(const LtItem *cur, char *ant, size_t na, char *atual, size_t nc, char *prox, size_t np, float *progLinha) {
  const LmLetra *l = lmletra_de(cur->id);
  int offMs = lmstudio_lib_offset_obter(cur->id);
  int posMs = (int)(lmus_pos() * 1000.0) + offMs;
  ant[0] = atual[0] = prox[0] = 0;
  *progLinha = 0.0f;
  if (!l || l->n < 1 || !l->linhas || !l->texto) {
    snprintf(atual, nc, "%s", cur->titulo);
    return;
  }
  int k = 0;
  for (int i = 0; i < l->n; i++) {
    if (l->linhas[i].ms >= 0 && l->linhas[i].ms <= posMs) k = i;
    else if (l->linhas[i].ms > posMs) break;
  }
  if (k > 0) snprintf(ant, na, "%s", l->texto + l->linhas[k - 1].off);
  snprintf(atual, nc, "%s", l->texto + l->linhas[k].off);
  if (k + 1 < l->n && l->linhas[k].ms >= 0 && l->linhas[k + 1].ms > l->linhas[k].ms) {
    snprintf(prox, np, "%s", l->texto + l->linhas[k + 1].off);
    int span = l->linhas[k + 1].ms - l->linhas[k].ms;
    if (span > 200) *progLinha = animReduzida() ? 1.0f : fminf(1.0f, fmaxf(0.0f, (float)(posMs - l->linhas[k].ms) / (float)span));
  } else {
    if (k + 1 < l->n) snprintf(prox, np, "%s", l->texto + l->linhas[k + 1].off);
    *progLinha = 1.0f;
  }
  if (ajustes_lm_romanizar()) {
    char tmp[256];
    if (ant[0]) { lms_romanizar(ant, tmp, sizeof tmp); snprintf(ant, na, "%s", tmp); }
    if (atual[0]) { lms_romanizar(atual, tmp, sizeof tmp); snprintf(atual, nc, "%s", tmp); }
    if (prox[0]) { lms_romanizar(prox, tmp, sizeof tmp); snprintf(prox, np, "%s", tmp); }
  }
}

static void desenharTocando(void) {
  LtItem cur;
  if (!lmus_atual(&cur)) { vista = ST_V_NAVEGAR; return; }
  int skin = ajustes_lm_skin();
  float ar = palAtual.acento[0], ag = palAtual.acento[1], ab = palAtual.acento[2];
  char codec[16] = "", orig[96] = "", qualLong[96] = "", qualShort[32] = "";
  char tPos[16], tDur[16], lAnt[200], lAtu[200], lPrx[200];
  int bits = 0, hz = 0, kbps = 0;
  float progL = 0.0f;
  double pos = lmus_pos(), dur = lmus_dur();
  float prog = dur > 0 ? fminf(1.0f, fmaxf(0.0f, (float)(pos / dur))) : 0.0f;
  fmtTempo(pos, tPos, sizeof tPos);
  fmtTempo(dur > 0 ? dur : (double)cur.duracao, tDur, sizeof tDur);
  if (lmus_audio_detalhe(codec, sizeof codec, &bits, &hz, &kbps, orig, sizeof orig)) {
    lms_badge_qualidade(codec, bits, hz, kbps, 2, 1, qualLong, sizeof qualLong);
    lms_badge_qualidade(codec, bits, hz, kbps, 2, 0, qualShort, sizeof qualShort);
  } else {
    snprintf(qualLong, sizeof qualLong, "Studio Audio · Stereo");
    snprintf(qualShort, sizeof qualShort, "AUDIO");
  }
  letraAtualTextos(&cur, lAnt, sizeof lAnt, lAtu, sizeof lAtu, lPrx, sizeof lPrx, &progL);
  int salva = ltbib_depois_tem(legacytube_bib(), cur.id);

  // --- POSTER SKIN (TV-Now-Playing-Poster.png + Phone-Now-Playing-Poster.png) ---
  if (skin == 2) {
    if (retrato()) {
      // Phone Poster: arte no topo com fade suave inferior + arco + barras + karaoke
      float ah = NV_TELA_H * 0.44f;
      desenharCapa((GfxRect){ 0, 0, NV_TELA_W, ah }, &cur, 0.0f);
      gfx_veu_css((GfxRect){ 0, ah * 0.48f, NV_TELA_W, ah * 0.54f }, 0, 1.0f, 1.0f, 0.96f);
      desenharSeletorPele((NV_TELA_W + 306.0f) * 0.5f, 30.0f);
      // Arco curvo de progresso
      for (int s = 0; s < 36; s++) {
        float f = (float)s / 35.0f;
        float px = 20.0f + f * (NV_TELA_W - 40.0f);
        float py = ah - 18.0f - sinf(f * 3.14159f) * 46.0f;
        int ativo = f <= prog;
        gfx_cor((GfxRect){ px - 4.0f, py - 3.0f, 10.0f, 6.0f }, 0.5f, ativo ? ar : 1.0f, ativo ? ag : 1.0f, ativo ? ab : 1.0f, ativo ? 0.96f : 0.22f);
      }
      { float hx = 20.0f + prog * (NV_TELA_W - 40.0f), hy = ah - 18.0f - sinf(prog * 3.14159f) * 46.0f;
        gfx_cor((GfxRect){ hx - 10.0f, hy - 10.0f, 20.0f, 20.0f }, 0.5f, 1, 1, 1, 1.0f); }
      // Visualizer rim bars
      for (int b = 0; b < 12; b++) {
        float bh = 8.0f + 26.0f * lmanim_eq(agoraDes * 0.001, b, lmus_estado() == LM_TOCANDO && !animReduzida() ? 1.0f : 0.15f);
        gfx_cor((GfxRect){ 72.0f + b * 22.0f, ah + 42.0f - bh, 5.0f, bh }, 0.5f, ar, ag, ab, 0.90f);
      }
      // Letra grande + botoes verticais a direita
      txt_desenhar(txt_linha_corta(TXT_TITLE1, lAtu, 250, 252, 255, 255, NV_TELA_W - 140.0f), 28.0f, ah + 84.0f);
      if (lPrx[0]) txt_desenhar(txt_linha_corta(TXT_HEADLINE, lPrx, 150, 170, 168, 255, NV_TELA_W - 140.0f), 28.0f, ah + 144.0f);
      // Subtitulo de UMA linha (corrigindo o wrap do mockup!)
      txt_desenhar(txt_linha_corta(TXT_AJ_TIT28, cur.titulo, (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), 255, NV_TELA_W - 140.0f), 28.0f, NV_TELA_H - 224.0f);
      { char sub1[180]; snprintf(sub1, sizeof sub1, "%s \xc2\xb7 %s", cur.canal, qualShort);
        txt_desenhar(txt_linha_corta(TXT_BODY, sub1, 195, 210, 208, 255, NV_TELA_W - 140.0f), 28.0f, NV_TELA_H - 180.0f); }
      // Coluna direita de botoes
      { const char *ics[4] = { "aj_heart", "aj_skip-back", lmus_estado() == LM_TOCANDO ? "aj_pause" : "aj_play", "aj_skip-forward" };
        int acs[4] = { 3, 0, 1, 2 };
        for (int i = 0; i < 4; i++) {
          GfxRect br = { NV_TELA_W - 92.0f, ah + 76.0f + i * 74.0f, 64.0f, 64.0f };
          int pri = i == 2;
          gfx_cor(br, 0.5f, pri ? ar : 1.0f, pri ? ag : 1.0f, pri ? ab : 1.0f, pri ? 0.96f : 0.14f);
          gfx_icone((GfxRect){ br.x + 18.0f, br.y + 18.0f, 28.0f, 28.0f }, ics[i], pri ? 0.04f : 1.0f, pri ? 0.08f : 1.0f, pri ? 0.07f : 1.0f, 1.0f);
          alvoToque(br, NULL, ptNpAcao, acs[i], 0);
        } }
      // Barra inferior: Lyrics, Share, Queue
      { const char *bi[3] = { "aj_quote", "aj_share", "aj_list-music" };
        int ba[3] = { 10, 15, 12 };
        for (int i = 0; i < 3; i++) {
          GfxRect br = { NV_TELA_W * (0.18f + i * 0.32f) - 28.0f, NV_TELA_H - 86.0f, 56.0f, 56.0f };
          gfx_icone((GfxRect){ br.x + 14.0f, br.y + 14.0f, 28.0f, 28.0f }, bi[i], 0.85f, 0.92f, 0.90f, 0.90f);
          alvoToque(br, NULL, ptNpAcao, ba[i], 0);
        } }
      return;
    }

    // TV Poster (TV-Now-Playing-Poster.png): arte esquerda 54% com fade suave nas bordas direita E inferior!
    float aw = NV_TELA_W * 0.54f;
    desenharCapa((GfxRect){ 0, 0, aw, NV_TELA_H }, &cur, 0.0f);
    // Fade suave nas duas bordas (corrige o defeito do canto no mockup!)
    gfx_veu_css((GfxRect){ aw * 0.55f, 0, aw * 0.47f, NV_TELA_H }, 0, 1.0f, 1.0f, 0.96f);
    gfx_veu_css((GfxRect){ 0, NV_TELA_H * 0.58f, aw + 40.0f, NV_TELA_H * 0.42f }, 0, 1.0f, 1.0f, 0.94f);
    // Arco curvo + visualizador na base da arte
    for (int s = 0; s < 48; s++) {
      float f = (float)s / 47.0f;
      float px = 42.0f + f * (aw - 84.0f);
      float py = NV_TELA_H - 134.0f - sinf(f * 3.14159f) * 96.0f;
      int ativo = f <= prog;
      gfx_cor((GfxRect){ px - 4.0f, py - 3.5f, 10.0f, 7.0f }, 0.5f, ativo ? ar : 1.0f, ativo ? ag : 1.0f, ativo ? ab : 1.0f, ativo ? 0.98f : 0.24f);
    }
    { float hx = 42.0f + prog * (aw - 84.0f), hy = NV_TELA_H - 134.0f - sinf(prog * 3.14159f) * 96.0f;
      gfx_cor((GfxRect){ hx - 12.0f, hy - 12.0f, 24.0f, 24.0f }, 0.5f, 1, 1, 1, 1.0f); }
    for (int b = 0; b < 14; b++) {
      float f = (float)(b + 1) / 15.0f;
      float px = 42.0f + f * (aw - 84.0f);
      float py = NV_TELA_H - 104.0f - sinf(f * 3.14159f) * 62.0f;
      float bh = 10.0f + 40.0f * lmanim_eq(agoraDes * 0.001, b, lmus_estado() == LM_TOCANDO && !animReduzida() ? 1.0f : 0.15f);
      int ativo = f <= prog;
      gfx_cor((GfxRect){ px - 3.0f, py, 6.0f, bh }, 0.5f, ativo ? ar : 1.0f, ativo ? ag : 1.0f, ativo ? ab : 1.0f, ativo ? 0.92f : 0.30f);
    }
    txt_desenhar(txt_linha(TXT_BODY, tPos, 220, 232, 230, 255), 42.0f, NV_TELA_H - 84.0f);
    { TxtLinha td = txt_linha(TXT_BODY, tDur, 200, 212, 210, 255);
      txt_desenhar(td, aw - 42.0f - td.w, NV_TELA_H - 84.0f); }

    // Direita: seletor de pele + Karaoke palavra por palavra + Romanized + Offset + controles
    float rx = aw + 46.0f, rw = xDir() - rx;
    desenharSeletorPele(xDir(), 48.0f);
    if (lAnt[0]) txt_desenhar(txt_linha_corta(TXT_HEADLINE, lAnt, 130, 152, 150, 255, rw), rx, 194.0f);
    // Karaoke palavra por palavra (destaca palavras ate progL)
    { char copia[200];
      snprintf(copia, sizeof copia, "%s", lAtu);
      int totalW = 0;
      for (char *p = copia; *p; p++) if (*p == ' ') totalW++;
      totalW++;
      int ativoW = (int)(progL * (float)totalW);
      float wx = rx, wy = 266.0f;
      char *tok = copia;
      int wi = 0;
      while (tok && *tok && wy < 460.0f) {
        char *sp = strchr(tok, ' ');
        if (sp) *sp = 0;
        int destaque = wi <= ativoW;
        TxtLinha wl = txt_linha(TXT_TITLE1, tok, destaque ? 255 : 165, destaque ? 255 : 182, destaque ? 255 : 180, 255);
        if (wx + wl.w > rx + rw && wx > rx) { wx = rx; wy += 64.0f; }
        txt_desenhar(wl, wx, wy);
        wx += wl.w + 14.0f;
        wi++;
        tok = sp ? sp + 1 : NULL;
      } }
    if (lPrx[0]) txt_desenhar(txt_linha_corta(TXT_HEADLINE, lPrx, 130, 152, 150, 255, rw), rx, 488.0f);
    // Pilulas Romanizar + Offset
    { int rom = ajustes_lm_romanizar();
      int offMs = lmstudio_lib_offset_obter(cur.id);
      char offTxt[48]; snprintf(offTxt, sizeof offTxt, "%s %+.1fs", i18n("Ajuste"), offMs / 1000.0);
      TxtLinha lr = txt_linha(TXT_G16B, rom ? i18n("Romanizado") : i18n("Romanizar"), rom ? 10 : 210, rom ? 24 : 225, rom ? 20 : 222, 255);
      GfxRect rr = { rx, 562.0f, (float)lr.w + 28.0f, 38.0f };
      gfx_cor(rr, 0.5f, rom ? ar : 1.0f, rom ? ag : 1.0f, rom ? ab : 1.0f, rom ? 0.94f : 0.10f);
      if (npLinha == 2 && npCol == 0) gfx_anel_fora(rr, 0.5f, 2.0f, 2.5f, 1, 1, 1, 0.95f);
      txt_desenhar(lr, rr.x + 14.0f, rr.y + (rr.h - lr.h) * 0.5f);
      alvoToque(rr, NULL, ptNpAcao, 13, 0);

      TxtLinha lo = txt_linha(TXT_G16B, offTxt, 215, 228, 225, 255);
      GfxRect orr = { rr.x + rr.w + 14.0f, 562.0f, (float)lo.w + 28.0f, 38.0f };
      gfx_cor(orr, 0.5f, 1, 1, 1, 0.10f);
      if (npLinha == 2 && npCol == 1) gfx_anel_fora(orr, 0.5f, 2.0f, 2.5f, 1, 1, 1, 0.95f);
      txt_desenhar(lo, orr.x + 14.0f, orr.y + (orr.h - lo.h) * 0.5f);
      alvoToque(orr, NULL, ptNpAcao, 14, 0); }

    // Rodape direito: Titulo + Subtitulo em UMA linha (corrigindo wrap!) + Controles + Compartilhar
    float by = NV_TELA_H - 134.0f;
    txt_desenhar(txt_linha_corta(TXT_AJ_TIT28, cur.titulo, (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), 255, rw - 360.0f), rx, by);
    { char sub1[180]; snprintf(sub1, sizeof sub1, "%s \xc2\xb7 %s", cur.canal, qualShort);
      txt_desenhar(txt_linha_corta(TXT_BODY, sub1, 195, 212, 208, 255, rw - 360.0f), rx, by + 44.0f); }
    { const char *ics[4] = { "aj_skip-back", lmus_estado() == LM_TOCANDO ? "aj_pause" : "aj_play", "aj_skip-forward", "aj_share" };
      int acs[4] = { 0, 1, 2, 15 };
      float bx = xDir() - 4 * 82.0f + 12.0f;
      for (int i = 0; i < 4; i++) {
        float d = i == 1 ? 74.0f : 64.0f;
        GfxRect br = { bx + i * 82.0f, by + (74.0f - d) * 0.5f, d, d };
        int foc = npLinha == 1 && npCol == i;
        gfx_cor(br, 0.5f, i == 1 ? ar : 1.0f, i == 1 ? ag : 1.0f, i == 1 ? ab : 1.0f, i == 1 ? 0.96f : 0.12f);
        if (foc) gfx_anel_fora(br, 0.5f, 3.0f, 3.5f, 1, 1, 1, 0.96f);
        gfx_icone((GfxRect){ br.x + (d - 28.0f) * 0.5f, br.y + (d - 28.0f) * 0.5f, 28.0f, 28.0f },
                  ics[i], i == 1 ? 0.04f : 1.0f, i == 1 ? 0.08f : 1.0f, i == 1 ? 0.07f : 1.0f, 1.0f);
        alvoToque(br, NULL, ptNpAcao, acs[i], 0);
      } }
    return;
  }

  // --- DEFAULT & VINYL SKINS (TV-Now-Playing-Vinyl.png + Phone-Now-Playing-Default.png) ---
  if (retrato()) {
    float ah = NV_TELA_H * 0.48f;
    if (skin == 1) desenharDiscoVinil(NV_TELA_W * 0.5f, ah * 0.54f, fminf(NV_TELA_W * 0.36f, ah * 0.38f), &cur);
    else {
      desenharCapa((GfxRect){ 0, 0, NV_TELA_W, ah }, &cur, 0.0f);
      gfx_veu_css((GfxRect){ 0, ah * 0.55f, NV_TELA_W, ah * 0.45f }, 0, 1.0f, 1.0f, 0.94f);
    }
    desenharSeletorPele((NV_TELA_W + 306.0f) * 0.5f, 26.0f);
    float y = ah + 12.0f;
    { TxtLinha ql = txt_linha_corta(TXT_CAPTION2, qualLong, 200, 215, 212, 255, NV_TELA_W - 48.0f);
      txt_desenhar(ql, (NV_TELA_W - ql.w) * 0.5f, y); }
    y += 38.0f;
    txt_desenhar(txt_linha_corta(TXT_TITLE1, cur.titulo, (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), 255, NV_TELA_W - 180.0f), 28.0f, y);
    txt_desenhar(txt_linha_corta(TXT_HEADLINE, cur.canal, 195, 212, 208, 255, NV_TELA_W - 180.0f), 28.0f, y + 50.0f);
    { GfxRect hb = { NV_TELA_W - 154.0f, y + 8.0f, 56.0f, 56.0f };
      gfx_cor(hb, 0.5f, ar, ag, ab, salva ? 0.96f : 0.20f);
      gfx_icone((GfxRect){ hb.x + 15.0f, hb.y + 15.0f, 26.0f, 26.0f }, "aj_heart", salva ? 0.05f : 1.0f, salva ? 0.10f : 1.0f, salva ? 0.08f : 1.0f, 1.0f);
      alvoToque(hb, NULL, ptNpAcao, 3, 0);
      GfxRect mb = { NV_TELA_W - 86.0f, y + 8.0f, 56.0f, 56.0f };
      gfx_cor(mb, 0.5f, 1, 1, 1, 0.12f);
      gfx_icone((GfxRect){ mb.x + 15.0f, mb.y + 15.0f, 26.0f, 26.0f }, "aj_audio-lines", 1, 1, 1, 0.92f);
      alvoToque(mb, NULL, ptNpAcao, 4, 0); }
    y += 108.0f;
    txt_desenhar(txt_linha_corta(TXT_G21B, lAtu, 240, 246, 244, 255, NV_TELA_W - 56.0f), 28.0f, y);
    y += 46.0f;
    // Barra de progresso brilhante
    { GfxRect pb = { 28.0f, y, NV_TELA_W - 56.0f, 8.0f };
      gfx_cor(pb, 0.5f, 1, 1, 1, 0.18f);
      if (prog > 0.01f) gfx_cor((GfxRect){ pb.x, pb.y, pb.w * prog, pb.h }, 0.5f, ar, ag, ab, 0.98f);
      txt_desenhar(txt_linha(TXT_CAPTION2, tPos, 185, 200, 198, 255), pb.x, y + 18.0f);
      TxtLinha td = txt_linha(TXT_CAPTION2, tDur, 185, 200, 198, 255);
      txt_desenhar(td, pb.x + pb.w - td.w, y + 18.0f); }
    y += 72.0f;
    // Transporte
    { const char *ics[3] = { "aj_skip-back", lmus_estado() == LM_TOCANDO ? "aj_pause" : "aj_play", "aj_skip-forward" };
      for (int i = 0; i < 3; i++) {
        GfxRect br = { NV_TELA_W * (0.22f + i * 0.28f) - 34.0f, y, 68.0f, 68.0f };
        gfx_icone((GfxRect){ br.x + 16.0f, br.y + 16.0f, 36.0f, 36.0f }, ics[i], ar, ag, ab, 0.98f);
        alvoToque(br, NULL, ptNpAcao, i, 0);
      } }
    // Rodape: Lyrics, Send to TV, Queue
    { const char *bi[3] = { "aj_quote", "aj_cast", "aj_list-music" };
      int ba[3] = { 10, 11, 12 };
      for (int i = 0; i < 3; i++) {
        GfxRect br = { NV_TELA_W * (0.18f + i * 0.32f) - 28.0f, NV_TELA_H - 84.0f, 56.0f, 56.0f };
        gfx_icone((GfxRect){ br.x + 14.0f, br.y + 14.0f, 28.0f, 28.0f }, bi[i], 0.85f, 0.92f, 0.90f, 0.90f);
        alvoToque(br, NULL, ptNpAcao, ba[i], 0);
      } }
    return;
  }

  // TV Default / Vinyl (TV-Now-Playing-Vinyl.png)
  desenharSeletorPele(xDir(), 48.0f);
  if (skin == 1) {
    desenharDiscoVinil(520.0f, NV_TELA_H * 0.52f, 405.0f, &cur);
  } else {
    GfxRect cr = { 140.0f, (NV_TELA_H - 640.0f) * 0.5f, 640.0f, 640.0f };
    gfx_cor((GfxRect){ cr.x - 16.0f, cr.y + 16.0f, cr.w + 32.0f, cr.h + 32.0f }, 32.0f / (cr.h + 32.0f), 0, 0, 0, 0.42f);
    desenharCapa(cr, &cur, 28.0f);
  }

  float rx = 1040.0f, rw = xDir() - rx, y = 216.0f;
  txt_desenhar(txt_linha_corta(TXT_BODY, orig[0] ? orig : i18n("Tocando agora"), (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), 255, rw), rx, y);
  txt_desenhar(txt_linha_corta(TXT_TITLE1, cur.titulo, (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), 255, rw), rx, y + 34.0f);
  txt_desenhar(txt_linha_corta(TXT_HEADLINE, cur.canal, 195, 212, 208, 255, rw), rx, y + 114.0f);
  txt_desenhar(txt_linha_corta(TXT_AJ_TIT28, lAtu, 245, 248, 250, 255, rw), rx, y + 186.0f);

  // 6 botoes de transporte (Prev, Play/Pause, Next, Heart, Equalizer, Acabamento do vinil)
  { const char *ics[6] = { "aj_skip-back", lmus_estado() == LM_TOCANDO ? "aj_pause" : "aj_play", "aj_skip-forward", "aj_heart", "aj_audio-lines", "aj_disc" };
    int acs[6] = { 0, 1, 2, 3, 4, 5 };
    float bx = rx, by = y + 278.0f;
    for (int i = 0; i < 6; i++) {
      float d = i == 1 ? 94.0f : 76.0f;
      GfxRect br = { bx, by + (94.0f - d) * 0.5f, d, d };
      int foc = npLinha == 1 && npCol == i;
      int pri = i == 1;
      gfx_cor(br, 0.5f, pri ? ar : 1.0f, pri ? ag : 1.0f, pri ? ab : 1.0f, pri ? 0.96f : (i == 3 && salva ? 0.28f : 0.12f));
      if (foc) gfx_anel_fora(br, 0.5f, 3.0f, 4.0f, 1, 1, 1, 0.96f);
      gfx_icone((GfxRect){ br.x + (d - 30.0f) * 0.5f, br.y + (d - 30.0f) * 0.5f, 30.0f, 30.0f },
                ics[i], pri ? 0.04f : 1.0f, pri ? 0.08f : 1.0f, pri ? 0.07f : 1.0f, 1.0f);
      alvoToque(br, NULL, ptNpAcao, acs[i], 0);
      bx += d + 18.0f;
    } }

  // Selo HI-RES + barra de progresso
  float py = y + 414.0f;
  { TxtLinha hr = txt_linha(TXT_G16B, "HI-RES", 10, 24, 20, 255);
    GfxRect hrr = { rx, py, (float)hr.w + 20.0f, 28.0f };
    gfx_cor(hrr, 8.0f / hrr.h, ar, ag, ab, 0.96f);
    txt_desenhar(hr, hrr.x + 10.0f, hrr.y + (hrr.h - hr.h) * 0.5f);
    txt_desenhar(txt_linha_corta(TXT_BODY, qualLong, 232, 240, 238, 255, rw - hrr.w - 18.0f), hrr.x + hrr.w + 14.0f, py + 2.0f); }
  { float by = py + 48.0f;
    TxtLinha tp = txt_linha(TXT_CAPTION2, tPos, 185, 200, 198, 255);
    TxtLinha td = txt_linha(TXT_CAPTION2, tDur, 185, 200, 198, 255);
    float bx = rx + tp.w + 16.0f, bw = rw - tp.w - td.w - 32.0f;
    txt_desenhar(tp, rx, by - 8.0f);
    txt_desenhar(td, rx + rw - td.w, by - 8.0f);
    gfx_cor((GfxRect){ bx, by, bw, 8.0f }, 0.5f, 1, 1, 1, 0.16f);
    if (prog > 0.01f) gfx_cor((GfxRect){ bx, by, bw * prog, 8.0f }, 0.5f, ar, ag, ab, 0.98f); }

  // 3 Pilulas de rodape: Letras, Enviar para a TV, Fila
  { const char *rn[3] = { i18n("Letras"), i18n("Enviar para a TV"), i18n("Fila") };
    const char *ri[3] = { "aj_quote", "aj_cast", "aj_list-music" };
    int ra[3] = { 10, 11, 12 };
    float bx = rx, by = NV_TELA_H - 122.0f, gap = 22.0f, bw = (rw - gap * 2.0f) / 3.0f;
    for (int i = 0; i < 3; i++) {
      GfxRect br = { bx + i * (bw + gap), by, bw, 62.0f };
      int foc = npLinha == 2 && npCol == i;
      gfx_cor(br, 0.5f, 1, 1, 1, foc ? 0.20f : 0.09f);
      gfx_anel(br, 0.5f, 1.5f, 1, 1, 1, foc ? 0.96f : 0.18f);
      { TxtLinha l = txt_linha_corta(TXT_G21B, rn[i], 242, 246, 245, 255, bw - 68.0f);
        float tot = 24.0f + 10.0f + l.w, sx = br.x + (br.w - tot) * 0.5f;
        gfx_icone((GfxRect){ sx, br.y + 19.0f, 24.0f, 24.0f }, ri[i], 1, 1, 1, 0.92f);
        txt_desenhar(l, sx + 34.0f, br.y + (br.h - l.h) * 0.5f); }
      alvoToque(br, NULL, ptNpAcao, ra[i], 0);
    } }
}

// --- Tela FILA (Familiar | Descoberta, TV-Queue-Familiar-Discovery.png) ------------
static void desenharFila(void) {
  LtItem cur, prox[20];
  int temCur = lmus_atual(&cur);
  int nProx = lmus_a_seguir(prox, 20);
  int estilo = ajustes_lm_autoplay_estilo();
  float ar = palAtual.acento[0], ag = palAtual.acento[1], ab = palAtual.acento[2];

  float qx = retrato() ? 24.0f : NV_TELA_W * 0.44f;
  float qw = retrato() ? NV_TELA_W - 48.0f : xDir() - qx;
  float qy = retrato() ? 48.0f : 70.0f, qh = NV_TELA_H - qy - (retrato() ? 110.0f : 62.0f);

  // TV esquerda: capa + faixa atual + progresso
  if (!retrato() && temCur) {
    float cx = 96.0f, cw = qx - 196.0f;
    if (cw > 520.0f) cw = 520.0f;
    desenharCapa((GfxRect){ cx, 120.0f, cw, cw }, &cur, 28.0f);
    txt_desenhar(txt_linha_corta(TXT_TITLE1, cur.titulo, (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), 255, cw), cx, 120.0f + cw + 34.0f);
    txt_desenhar(txt_linha_corta(TXT_HEADLINE, cur.canal, 200, 214, 212, 255, cw), cx, 120.0f + cw + 92.0f);
    { double d = lmus_dur(), p = lmus_pos();
      float f = d > 0 ? fminf(1.0f, fmaxf(0.0f, (float)(p / d))) : 0.0f;
      gfx_cor((GfxRect){ cx, 120.0f + cw + 156.0f, cw, 8.0f }, 0.5f, 1, 1, 1, 0.16f);
      if (f > 0.01f) gfx_cor((GfxRect){ cx, 120.0f + cw + 156.0f, cw * f, 8.0f }, 0.5f, ar, ag, ab, 0.96f); }
  }

  // Cartao de vidro da Fila
  GfxRect card = { qx, qy, qw, qh };
  gfx_cor(card, 28.0f / qh, 0.04f, 0.09f, 0.09f, 0.86f);
  gfx_anel(card, 28.0f / qh, 1.5f, 1, 1, 1, 0.14f);

  // Cabecalho: "Fila" + toggle Familiar | Descoberta
  txt_desenhar(txt_linha(TXT_AJ_TIT28, i18n("Fila"), 248, 250, 252, 255), qx + 34.0f, qy + 30.0f);
  { float tx = qx + 148.0f, ty = qy + 28.0f;
    GfxRect tr = { tx, ty, 276.0f, 46.0f };
    gfx_cor(tr, 0.5f, 1, 1, 1, 0.08f);
    const char *en[2] = { i18n("Familiar"), i18n("Descoberta") };
    for (int i = 0; i < 2; i++) {
      GfxRect pr = { tx + 4.0f + i * 134.0f, ty + 4.0f, 134.0f, 38.0f };
      int sel = estilo == i, foc = filaZona == 0 && filaAcao == i;
      if (sel) gfx_cor(pr, 0.5f, ar, ag, ab, 0.96f);
      if (foc) gfx_anel_fora(pr, 0.5f, 2.0f, 2.5f, 1, 1, 1, 0.95f);
      TxtLinha l = txt_linha(TXT_G16B, en[i], sel ? 10 : 220, sel ? 24 : 230, sel ? 20 : 230, 255);
      txt_desenhar(l, pr.x + (pr.w - l.w) * 0.5f, pr.y + (pr.h - l.h) * 0.5f);
      alvoToque(pr, NULL, ptFilaEstilo, i, 0);
    } }

  // Subtitulo AutoPlay
  txt_desenhar(txt_linha_corta(TXT_CAPTION2,
               estilo ? i18n("Descoberta: músicas novas parecidas com o seu gosto")
                      : i18n("Familiar: músicas que você já curte e sua biblioteca"),
               175, 195, 192, 255, qw - 68.0f), qx + 34.0f, qy + 92.0f);

  // Lista de proximas faixas
  float ly = qy + 138.0f, maxY = qy + qh - 104.0f;
  for (int i = 0; i < nProx && ly + 78.0f < maxY; i++) {
    GfxRect rr = { qx + 26.0f, ly, qw - 52.0f, 74.0f };
    int foc = filaZona == 1 && filaFoco == i;
    gfx_cor(rr, 16.0f / rr.h, 1, 1, 1, foc ? 0.14f : 0.03f);
    if (foc) gfx_anel_fora(rr, 16.0f / rr.h, 2.0f, 3.0f, 1, 1, 1, 0.96f);
    desenharCapa((GfxRect){ rr.x + 12.0f, rr.y + 10.0f, 54.0f, 54.0f }, &prox[i], 10.0f);
    txt_desenhar(txt_linha_corta(TXT_G21B, prox[i].titulo, 245, 248, 250, 255, rr.w - 150.0f), rr.x + 80.0f, rr.y + 12.0f);
    txt_desenhar(txt_linha_corta(TXT_CAPTION2, prox[i].canal, 175, 192, 190, 255, rr.w - 150.0f), rr.x + 80.0f, rr.y + 42.0f);
    alvoToque(rr, NULL, ptFilaItem, i, 0);
    ly += 82.0f;
  }
  if (nProx == 0)
    txt_desenhar(txt_linha(TXT_BODY, i18n("O AutoPlay continuará escolhendo ao final."), 175, 192, 190, 255), qx + 34.0f, ly + 20.0f);

  // Rodape: Shuffle | Repeat | AutoPlay
  { float by = qy + qh - 80.0f;
    GfxRect grp = { qx + 34.0f, by, 252.0f, 56.0f };
    gfx_cor(grp, 0.5f, 1, 1, 1, 0.08f);
    const char *ic[3] = { "aj_shuffle", lmus_repeticao() == LM_REP_UMA ? "aj_repeat-1" : "aj_repeat", "aj_radio" };
    int on[3] = { lmus_aleatorio(), lmus_repeticao() != LM_REP_NAO, 1 };
    for (int i = 0; i < 3; i++) {
      GfxRect br = { grp.x + i * 84.0f, by, 84.0f, 56.0f };
      int foc = filaZona == 2 && filaAcao == i;
      if (on[i]) gfx_cor(br, 0.5f, ar, ag, ab, 0.92f);
      if (foc) gfx_anel_fora(br, 0.5f, 2.0f, 2.5f, 1, 1, 1, 0.96f);
      gfx_icone((GfxRect){ br.x + 29.0f, br.y + 15.0f, 26.0f, 26.0f }, ic[i],
                on[i] ? 0.04f : 0.90f, on[i] ? 0.08f : 0.94f, on[i] ? 0.07f : 0.94f, 1.0f);
      alvoToque(br, NULL, ptFilaBottom, i, 0);
    } }
}

// --- Modais (Conta YouTube, Conectar Servidor, Cartao de Compartilhar Letra) -------
static void desenharModais(void) {
  float ar = palAtual.acento[0], ag = palAtual.acento[1], ab = palAtual.acento[2];
  if (contaModal) {
    int lig = ytconta_ligada();
    char ytNome[150] = "", sub[220];
    const ContaPerfil *pf = perfis_item_ativo();
    const char *pNome = (pf && pf->nome[0]) ? pf->nome : i18n("Perfil local");
    const char *ops[3];
    float mw = fminf(NV_TELA_W - 64.0f, 600.0f), mh = 360.0f;
    float mx = (NV_TELA_W - mw) * 0.5f, my = (NV_TELA_H - mh) * 0.5f;
    if (lig) {
      ytconta_nome(ytNome, sizeof ytNome);
      snprintf(sub, sizeof sub, i18n("Sincronizado: %s · playlists, curtidas e gostos do YouTube"), ytNome[0] ? ytNome : "YouTube");
      ops[0] = i18n("Sincronizar agora"); ops[1] = i18n("Gerenciar conta do YouTube");
    } else {
      snprintf(sub, sizeof sub, i18n("Sem conta do YouTube · usando dados locais de %s"), pNome);
      ops[0] = i18n("Conectar conta do YouTube"); ops[1] = i18n("Ajustes da LegacyMusic");
    }
    ops[2] = i18n("Fechar");
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0, 0, 0, 0.72f);
    alvoToque((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, NULL, ptFecharModal, 0, 0);
    gfx_vidro_ou_solido((GfxRect){ mx, my, mw, mh }, 26.0f / mh, GFX_VIDRO_DENS, 1.0f, 0.06f, 0.10f, 0.10f, 0.97f);
    txt_desenhar(txt_linha(TXT_AJ_TIT28, i18n("Perfil e YouTube"), 248, 250, 252, 255), mx + 28.0f, my + 24.0f);
    txt_desenhar(txt_linha_corta(TXT_CAPTION2, sub, 185, 200, 198, 255, mw - 56.0f), mx + 28.0f, my + 70.0f);
    for (int i = 0; i < 3; i++) {
      GfxRect r = { mx + 24.0f, my + 122.0f + i * 72.0f, mw - 48.0f, 60.0f };
      int f = contaFoco == i;
      gfx_cor(r, 14.0f / r.h, f ? ar : 1.0f, f ? ag : 1.0f, f ? ab : 1.0f, f ? 0.96f : 0.08f);
      txt_desenhar(txt_linha_corta(TXT_G21B, ops[i], f ? 10 : 242, f ? 24 : 245, f ? 20 : 246, 255, r.w - 32.0f), r.x + 18.0f, r.y + 16.0f);
      alvoToque(r, NULL, ptContaAcao, i, 0);
    }
  } else if (srvModal) {
    float mw = fminf(NV_TELA_W - 64.0f, 640.0f), mh = 510.0f;
    float mx = (NV_TELA_W - mw) * 0.5f, my = (NV_TELA_H - mh) * 0.5f;
    char l0[300], l1[140], l2[140];
    snprintf(l0, sizeof l0, "%s: %s", i18n("Servidor"), srvUrlBuf[0] ? srvUrlBuf : "http://192.168.1.20:4533");
    snprintf(l1, sizeof l1, "%s: %s", i18n("Usuário"), srvUserBuf[0] ? srvUserBuf : "—");
    snprintf(l2, sizeof l2, "%s: %s", i18n("Senha"), srvPassBuf[0] ? "••••••••" : "—");
    const char *ops[6] = { l0, l1, l2, i18n("Salvar e conectar"), i18n("Desconectar"), i18n("Fechar") };
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0, 0, 0, 0.74f);
    alvoToque((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, NULL, ptFecharModal, 0, 0);
    gfx_vidro_ou_solido((GfxRect){ mx, my, mw, mh }, 26.0f / mh, GFX_VIDRO_DENS, 1.0f, 0.06f, 0.10f, 0.10f, 0.97f);
    txt_desenhar(txt_linha(TXT_AJ_TIT28, i18n("Conectar ao meu servidor"), 248, 250, 252, 255), mx + 28.0f, my + 24.0f);
    for (int i = 0; i < 6; i++) {
      GfxRect r = { mx + 24.0f, my + 86.0f + i * 66.0f, mw - 48.0f, 56.0f };
      int f = srvFoco == i;
      gfx_cor(r, 14.0f / r.h, f ? ar : 1.0f, f ? ag : 1.0f, f ? ab : 1.0f, f ? 0.96f : 0.08f);
      txt_desenhar(txt_linha_corta(TXT_BODY, ops[i], f ? 10 : 242, f ? 24 : 245, f ? 20 : 246, 255, r.w - 32.0f), r.x + 18.0f, r.y + 14.0f);
      alvoToque(r, NULL, ptSrvItem, i, 0);
    }
  } else if (shareCardModal) {
    LtItem cur;
    char lAnt[128], lAtu[200], lPrx[128]; float pL = 0;
    if (lmus_atual(&cur)) {
      letraAtualTextos(&cur, lAnt, sizeof lAnt, lAtu, sizeof lAtu, lPrx, sizeof lPrx, &pL);
      float mw = fminf(NV_TELA_W - 64.0f, 560.0f), mh = 420.0f;
      float mx = (NV_TELA_W - mw) * 0.5f, my = (NV_TELA_H - mh) * 0.5f;
      gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0, 0, 0, 0.78f);
      alvoToque((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, NULL, ptFecharModal, 0, 0);
      gfx_cor((GfxRect){ mx, my, mw, mh }, 26.0f / mh, palAtual.fundo[0] + 0.05f, palAtual.fundo[1] + 0.08f, palAtual.fundo[2] + 0.08f, 0.98f);
      gfx_anel((GfxRect){ mx, my, mw, mh }, 26.0f / mh, 2.0f, ar, ag, ab, 0.75f);
      desenharCapa((GfxRect){ mx + 28.0f, my + 28.0f, 76.0f, 76.0f }, &cur, 14.0f);
      txt_desenhar(txt_linha_corta(TXT_G21B, cur.titulo, 248, 250, 252, 255, mw - 144.0f), mx + 120.0f, my + 34.0f);
      txt_desenhar(txt_linha_corta(TXT_CAPTION2, cur.canal, 185, 202, 200, 255, mw - 144.0f), mx + 120.0f, my + 66.0f);
      txt_desenhar(txt_linha_corta(TXT_HEADLINE, lAtu, 255, 255, 255, 255, mw - 56.0f), mx + 28.0f, my + 168.0f);
      txt_desenhar(txt_linha(TXT_G16B, "LegacyMusic STUDIO", (int)(ar * 255), (int)(ag * 255), (int)(ab * 255), 255), mx + 28.0f, my + mh - 52.0f);
    }
  }
}

// --- Eventos (TV D-pad + Teclado + Back) -------------------------------------------
void lmstudio_ui_evento(const SDL_Event *e) {
  pediuRelogio = 0;
  if (eqtela_aberta()) { eqtela_evento(e); return; }
  if (teclado_aberto()) { teclado_evento(e); return; }
  if (e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;
  int voltar = k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE;

  if (shareCardModal || lyricsSheet) {
    if (voltar || k == SDLK_RETURN || k == SDLK_KP_ENTER) { shareCardModal = lyricsSheet = 0; }
    return;
  }
  if (contaModal) {
    if (voltar) { contaModal = 0; return; }
    if (k == SDLK_UP && contaFoco > 0) contaFoco--;
    else if (k == SDLK_DOWN && contaFoco < 2) contaFoco++;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) ptContaAcao(contaFoco, 0);
    return;
  }
  if (srvModal) {
    if (voltar) { srvModal = 0; return; }
    if (k == SDLK_UP && srvFoco > 0) srvFoco--;
    else if (k == SDLK_DOWN && srvFoco < 5) srvFoco++;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) ptSrvItem(srvFoco, 0);
    return;
  }

  // Teclas de midia
  if (k == SDLK_AUDIOPLAY || k == SDLK_PAUSE) { lmus_alternar_pausa(); return; }
  if (k == SDLK_AUDIONEXT) { lmus_proxima(); return; }
  if (k == SDLK_AUDIOPREV) { lmus_anterior(); return; }

  if (vista == ST_V_FILA) {
    if (voltar) { vista = ST_V_TOCANDO; return; }
    if (k == SDLK_UP) { if (filaZona == 1 && filaFoco > 0) filaFoco--; else if (filaZona > 0) { filaZona--; filaAcao = 0; } }
    else if (k == SDLK_DOWN) { if (filaZona == 0) { filaZona = 1; filaFoco = 0; } else if (filaZona == 1) { filaFoco++; if (filaFoco > 10) { filaZona = 2; filaAcao = 0; } } }
    else if (k == SDLK_LEFT) { if (filaAcao > 0) filaAcao--; }
    else if (k == SDLK_RIGHT) { int mx = filaZona == 0 ? 1 : 2; if (filaAcao < mx) filaAcao++; }
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (filaZona == 0) ptFilaEstilo(filaAcao, 0);
      else if (filaZona == 1) ptFilaItem(filaFoco, 0);
      else ptFilaBottom(filaAcao, 0);
    }
    return;
  }

  if (vista == ST_V_TOCANDO) {
    if (voltar) { vista = ST_V_NAVEGAR; return; }
    int maxCol = npLinha == 0 ? 2 : (npLinha == 1 ? (ajustes_lm_skin() == 2 ? 3 : 5) : (ajustes_lm_skin() == 2 ? 1 : 2));
    if (k == SDLK_UP) { if (npLinha > 0) { npLinha--; if (npCol > 2) npCol = 0; } }
    else if (k == SDLK_DOWN) { if (npLinha < 2) { npLinha++; if (npCol > 2) npCol = 0; } }
    else if (k == SDLK_LEFT) { if (npCol > 0) npCol--; }
    else if (k == SDLK_RIGHT) { if (npCol < maxCol) npCol++; }
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (npLinha == 0) ptSkin(npCol, 0);
      else if (npLinha == 1) {
        if (ajustes_lm_skin() == 2) ptNpAcao(npCol == 3 ? 15 : npCol, 0);
        else ptNpAcao(npCol, 0);
      } else {
        if (ajustes_lm_skin() == 2) ptNpAcao(npCol == 0 ? 13 : 14, 0);
        else ptNpAcao(10 + npCol, 0);
      }
    }
    return;
  }

  // Navegacao principal
  if (voltar) {
    if (zona != ST_Z_TOPO) { zona = ST_Z_TOPO; cursorTopo = aba; }
    else sair = 1;
    return;
  }
  if (zona == ST_Z_TOPO) {
    if (k == SDLK_UP) pediuRelogio = 1;
    else if (k == SDLK_DOWN) { zona = (aba == ST_BIBLIOTECA || aba == ST_SERVIDOR) ? ST_Z_FONTES : ST_Z_CONTEUDO; focoIdx = 0; }
    else if (k == SDLK_LEFT) { if (cursorTopo > 0) { cursorTopo--; if (cursorTopo < ST_N_ABAS) ptAba(cursorTopo, 0); } else sair = 1; }
    else if (k == SDLK_RIGHT) { if (cursorTopo < 7) { cursorTopo++; if (cursorTopo < ST_N_ABAS) ptAba(cursorTopo, 0); } }
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (cursorTopo < ST_N_ABAS) ptAba(cursorTopo, 0);
      else if (cursorTopo == 4) ptAbrirTocando(0, 0);
      else if (cursorTopo == 5) ptAbrirBusca(0, 0);
      else if (cursorTopo == 6) ptAbrirAjustes(0, 0);
      else ptAbrirConta(0, 0);
    }
    return;
  }
  if (zona == ST_Z_FONTES) {
    if (k == SDLK_UP) { if (focoIdx > 0) focoIdx--; else { zona = ST_Z_TOPO; cursorTopo = aba; } }
    else if (k == SDLK_DOWN) { if (focoIdx < 4) focoIdx++; }
    else if (k == SDLK_RIGHT) { zona = ST_Z_CONTEUDO; focoIdx = 0; }
    else if (k == SDLK_LEFT) sair = 1;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (focoIdx < 4) ptFonte(focoIdx, 0);
      else ptSrvAbrir(0, 0);
    }
    return;
  }
  // Conteudo
  if (aba == ST_INICIO || aba == ST_EXPLORAR) {
    if (k == SDLK_UP) {
      if (focoIdx >= 5) focoIdx = 0;
      else if (focoIdx > 1) focoIdx--;
      else { zona = ST_Z_TOPO; cursorTopo = aba; }
    } else if (k == SDLK_DOWN) {
      if (focoIdx == 0) focoIdx = 5;
      else if (focoIdx >= 1 && focoIdx < 4) focoIdx++;
      else if (focoIdx == 4) focoIdx = 5;
    } else if (k == SDLK_RIGHT) {
      if (focoIdx == 0) focoIdx = 1;
      else if (focoIdx >= 5 && focoIdx < 10) focoIdx++;
    } else if (k == SDLK_LEFT) {
      if (focoIdx >= 1 && focoIdx <= 4) focoIdx = 0;
      else if (focoIdx > 5) focoIdx--;
      else sair = 1;
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (focoIdx == 0) { if (lmus_tem()) vista = ST_V_TOCANDO; else ptRecente(0, 0); }
      else if (focoIdx >= 1 && focoIdx <= 4) ptRecente(focoIdx - 1, 0);
      else ptMix(focoIdx - 5, 0);
    }
  } else {
    if (k == SDLK_UP) { if (focoIdx >= 5) focoIdx -= 5; else { zona = ST_Z_TOPO; cursorTopo = aba; } }
    else if (k == SDLK_DOWN) { focoIdx += 5; }
    else if (k == SDLK_LEFT) { if (focoIdx % 5 == 0) { zona = ST_Z_FONTES; focoIdx = fonteSel; } else focoIdx--; }
    else if (k == SDLK_RIGHT) { focoIdx++; }
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { ptFaixaLib(focoIdx, 0); }
  }
}

void lmstudio_ui_atualizar(float dt, Uint32 agora) {
  LtItem cur;
  int tem = lmus_atual(&cur);
  agoraDes = agora;
  if (eqtela_aberta()) { eqtela_atualizar(dt, agora); return; }
  if (teclado_aberto()) {
    teclado_atualizar(dt, agora);
    int tr = teclado_resultado();
    if (tr == TECLADO_PRONTO) {
      const char *t = teclado_texto();
      if (srvCampoEdit == 0) snprintf(srvUrlBuf, sizeof srvUrlBuf, "%s", t);
      else if (srvCampoEdit == 1) snprintf(srvUserBuf, sizeof srvUserBuf, "%s", t);
      else if (srvCampoEdit == 2) snprintf(srvPassBuf, sizeof srvPassBuf, "%s", t);
      else if (buscando && t[0]) {
        snprintf(buscaTxt, sizeof buscaTxt, "%s", t);
        lmus_lista_pedir(LM_L_HUMOR, "buscarMusica", buscaTxt);
        aba = ST_INICIO;
      }
      srvCampoEdit = -1; buscando = 0;
    } else if (tr == TECLADO_CANCELOU) {
      srvCampoEdit = -1; buscando = 0;
    }
    return;
  }
  atualizarPaleta(tem ? &cur : NULL, dt);
  if (tem) lmletra_pedir(cur.id, cur.titulo, cur.canal, (double)cur.duracao);
  if (!animReduzida()) {
    int toc = lmus_estado() == LM_TOCANDO;
    if (toc) vinilAng = fmodf(vinilAng + dt * 1.15f, 6.283185f);
    float alvoBraco = toc ? 1.0f : 0.0f;
    bracoAng += (alvoBraco - bracoAng) * fminf(1.0f, dt * 6.0f);
  } else {
    bracoAng = lmus_estado() == LM_TOCANDO ? 1.0f : 0.0f;
  }
}

void lmstudio_ui_desenhar(Uint32 agora) {
  agoraDes = agora;
  desenharFundo();
  if (vista == ST_V_TOCANDO) {
    desenharTocando();
  } else if (vista == ST_V_FILA) {
    desenharFila();
  } else {
    if (!retrato()) desenharTopoTV();
    if (aba == ST_INICIO || aba == ST_EXPLORAR) desenharInicio();
    else desenharBiblioteca();
    if (retrato()) desenharBarraPhone();
  }
  desenharModais();
  if (teclado_aberto()) teclado_desenhar(agora);
  if (eqtela_aberta()) eqtela_desenhar(agora);
}
