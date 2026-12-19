// Ver lmstudio_ui.h.
// LEGACYMUSIC STUDIO (V2, step 6): TV (D-pad) e Mobile (toque, 320 px -> 4K),
// 3 skins de Tocando agora (Padrao, Vinil translucido com 16 acabamentos + rotulo
// giratorio + braco cromado + slide-in, Poster com letras palavra-por-palavra +
// visualizador em arco), Inicio, Explorar, Biblioteca Hi-Res (grade de albuns,
// Artistas/Pastas/Playlists .m3u/.pls, Ordenar, SAF/USB), Meu servidor
// (Subsonic/Navidrome/Jellyfin) e Fila Familiar/Descoberta com mover/segurar OK.
#include "lmstudio_ui.h"
#include "lmstudio_core.h"
#include "lmstudio_lib.h"
#include "ajustes.h"
#include "eqtela.h"
#include "escala.h"
#include "gfx.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "legacytube.h"
#include "lmletra.h"
#include "lmusica.h"
#include "ltbib.h"
#include "perfis.h"
#include "ponteiro.h"
#include "premium_anim.h"
#include "teclado.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include "text.h"
#include "ytconta.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

// --- Portavel (sem strcasestr, que quebra no webOS) ------------------------------
static int contemSemCaixa(const char *hay, const char *needle) {
  if (!needle || !needle[0]) return 1;
  if (!hay || !hay[0]) return 0;
  size_t n = strlen(needle);
  for (const char *p = hay; *p; p++) {
    if (!strncasecmp(p, needle, n)) return 1;
  }
  return 0;
}

// --- Escala responsiva (espelha V1 lmusicaui.c) ----------------------------------
static int modoCelular(void) { return layout_modo_mobile(); }
static float lmEsc(void) { return modoCelular() ? escala_min(1.25f) : 1.0f; }
#define ST_W (NV_LAYOUT_REAL_W / lmEsc())
#define ST_H (NV_LAYOUT_REAL_H / lmEsc())
#define TOQUE_MIN 132.0f // 44 dp no telefone (1080 = lado curto)
static int retrato(void) { return modoCelular() && ST_H > ST_W; }
static int animRed(void) { return ajustes_animacoes_reduzidas() || pa_nivel() == PA_PARADO; }
static float x0(void) { return retrato() ? 24.0f : 48.0f + ajustes_rail_largura_fixa() / lmEsc(); }
static float toqueMin(void) { return modoCelular() ? TOQUE_MIN / lmEsc() : 0.0f; }

static void alvo(GfxRect r, PonteiroFn foc, PonteiroFn atv, int a, int b) {
  float m = toqueMin();
  if (m > 0.0f) {
    if (r.w < m) { r.x -= (m - r.w) * 0.5f; r.w = m; }
    if (r.h < m) { r.y -= (m - r.h) * 0.5f; r.h = m; }
  }
  ponteiro_alvo(r.x, r.y, r.w, r.h, foc, atv, a, b);
}

// --- Helpers de texto ------------------------------------------------------------
static void dTxt(TxtEstilo es, const char *s, float x, float y, int r, int g, int b, int a) {
  if (!s || !s[0]) return;
  txt_desenhar(txt_linha(es, s, r, g, b, a), x, y);
}
static void dTxtLim(TxtEstilo es, const char *s, float x, float y, float maxW, int r, int g, int b, int a) {
  if (!s || !s[0] || maxW < 8.0f) return;
  txt_desenhar(txt_linha_corta(es, s, r, g, b, a, maxW), x, y);
}
static void dTxtC(TxtEstilo es, const char *s, float cx, float cy, float maxW, int r, int g, int b, int a) {
  if (!s || !s[0]) return;
  TxtLinha l = maxW > 8.0f ? txt_linha_corta(es, s, r, g, b, a, maxW) : txt_linha(es, s, r, g, b, a);
  txt_desenhar(l, cx - l.w * 0.5f, cy - l.h * 0.5f);
}
static float largTxt(TxtEstilo es, const char *s) {
  if (!s || !s[0]) return 0.0f;
  return txt_linha(es, s, 255, 255, 255, 255).w;
}

// --- Telas, abas e zonas ---------------------------------------------------------
enum { ST_INICIO = 0, ST_EXPLORAR = 1, ST_BIBLIOTECA = 2, ST_SERVIDOR = 3, ST_TOCANDO = 4, ST_FILA = 5 };
enum { ST_Z_TOPO = 0, ST_Z_CONTEUDO = 1, ST_Z_FILTROS = 2, ST_Z_FONTES = 3, ST_Z_CONTROLES = 4, ST_Z_BARRA = 5, ST_Z_BASE = 6 };

static int aba = ST_INICIO;
static int abaAnterior = ST_INICIO;
static int zona = ST_Z_CONTEUDO;
static int focoIdx = 0;
static int focoMudou = 0; // MUST A: so acompanha foco apos tecla D-pad (nunca desfaz toque/roda)
static int cursorTopo = 0;
static int fonteSel = LMS_FONT_TODAS;
static int libFiltro = 0;       // 0 Albuns, 1 Artistas, 2 Pastas, 3 Playlists (.m3u/.pls)
static int libSoHiRes = 0;
static int libSort = 0;         // 0 Recentes, 1 A-Z, 2 Qualidade
static float libScroll = 0.0f, homeScroll = 0.0f, filaScroll = 0.0f, letraScroll = 0.0f, mixScroll = 0.0f;
static float libMaxScroll = 0.0f, homeMaxScroll = 360.0f, filaMaxScroll = 0.0f, letraMaxScroll = 0.0f, mixMaxScroll = 0.0f;
static float mixBandY0 = 0.0f, mixBandY1 = 0.0f;
static float libGwCache = 1200.0f;
static int nFiltrosVisiveis = 6;
static int homeRecVisiveis = 0;
static int homeMixVisiveis = 0;
static int buscaLocIdx[8], buscaLocN = 0, buscaYtN = 0;
static int permOkAnt = -1;

static int filaReordenando = 0;
static int filaBaseFoco = 0;    // 0 Aleatorio, 1 Repetir, 2 AutoPlay
static Uint32 okSeguraDesde = 0;
static int okSeguraConsumido = 0;
static int lyricsSheet = 0;
static int lyricsFoco = 0;      // 0 fechar, 1 romanizar, 2 offset-, 3 offset+, 4 compartilhar
static Uint32 letraManualAte = 0;
static int shareModal = 0;
static int srvModal = 0;
static int srvCampoEdit = -1;
static int srvFoco = 0;
static int contaModal = 0;
static int contaFoco = 0;
static int buscando = 0;
static int buscaAtiva = 0;
static char buscaTxt[160];
static char srvUrlBuf[256], srvUserBuf[96], srvPassBuf[96], srvNomeBuf[96];
static int sair = 0, pediuRelogio = 0;

// --- Animacoes e paleta extraida da capa -----------------------------------------
static float vinilAng = 0.0f;
static float bracoT = 0.0f;
static float vinilSlide = 1.0f;
static float vizFase = 0.0f;
static LmsPaleta palAtual = { {0.49f, 0.90f, 0.72f}, {0.16f, 0.56f, 0.44f}, {0.03f, 0.08f, 0.07f} };
static char palId[64];
static char lastCapaUrl[512];

// --- Textura de fundo pre-desfocada em cache (reconstroi apos perda de contexto GL) ---
static GLuint blurTex = 0;
static char blurKey[512];

static void atualizarBlurTex(const char *url, const unsigned char *px16) {
  if (!url || !url[0] || !px16) return;
  if (blurTex && !glIsTexture(blurTex)) { blurTex = 0; blurKey[0] = 0; }
  if (!strcmp(blurKey, url) && blurTex) return;
  unsigned char tmp[16 * 16 * 4], out[16 * 16 * 4];
  memcpy(out, px16, sizeof out);
  for (int pass = 0; pass < 2; pass++) {
    for (int y = 0; y < 16; y++) {
      for (int x = 0; x < 16; x++) {
        int r = 0, g = 0, b = 0, c = 0;
        for (int dx = -1; dx <= 1; dx++) {
          int xx = x + dx; if (xx < 0) xx = 0; if (xx > 15) xx = 15;
          int idx = (y * 16 + xx) * 4;
          r += out[idx]; g += out[idx + 1]; b += out[idx + 2]; c++;
        }
        int dst = (y * 16 + x) * 4;
        tmp[dst] = (unsigned char)(r / c); tmp[dst + 1] = (unsigned char)(g / c);
        tmp[dst + 2] = (unsigned char)(b / c); tmp[dst + 3] = 255;
      }
    }
    for (int y = 0; y < 16; y++) {
      for (int x = 0; x < 16; x++) {
        int r = 0, g = 0, b = 0, c = 0;
        for (int dy = -1; dy <= 1; dy++) {
          int yy = y + dy; if (yy < 0) yy = 0; if (yy > 15) yy = 15;
          int idx = (yy * 16 + x) * 4;
          r += tmp[idx]; g += tmp[idx + 1]; b += tmp[idx + 2]; c++;
        }
        int dst = (y * 16 + x) * 4;
        out[dst] = (unsigned char)(r / c); out[dst + 1] = (unsigned char)(g / c);
        out[dst + 2] = (unsigned char)(b / c); out[dst + 3] = 255;
      }
    }
  }
  if (!blurTex) glGenTextures(1, &blurTex);
  glBindTexture(GL_TEXTURE_2D, blurTex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 16, 16, 0, GL_RGBA, GL_UNSIGNED_BYTE, out);
  snprintf(blurKey, sizeof blurKey, "%s", url);
}

// --- Cache da biblioteca + playlists (por geracao, 0 copia por quadro!) ----------
static LmsFaixa libCache[LMS_LIB_MAX];
static int libCacheN = 0;
static LmsPlaylistMeta plCache[LMS_PL_LIST_MAX];
static int plCacheN = 0;
static unsigned libCacheGer = 0;
static int libCacheFonte = -1, libCacheHiRes = -1, libCacheSort = -1;

#define ST_GRP_MAX 160
typedef struct {
  char chave[140];
  char sub[120];
  char badge[32];
  char primeiroId[24];
  int  nFaixas;
} StGrupo;
static StGrupo libGrupos[ST_GRP_MAX];
static int libGruposN = 0;
static int libGruposFiltro = -1;

static int fonteEfetiva(void) { return (aba == ST_SERVIDOR) ? LMS_FONT_SERV : fonteSel; }

static int libCols(float gw) {
  if (libFiltro == 3) return 1;
  if (modoCelular()) return 2;
  if (gw > 1050.0f) return 5;
  if (gw > 800.0f) return 4;
  return 3;
}

static int cmpAZ(const void *a, const void *b) {
  const LmsFaixa *x = (const LmsFaixa *)a, *y = (const LmsFaixa *)b;
  return strcasecmp(x->titulo, y->titulo);
}
static int cmpQual(const void *a, const void *b) {
  const LmsFaixa *x = (const LmsFaixa *)a, *y = (const LmsFaixa *)b;
  int sx = x->bits * 100000 + x->hz + x->kbps;
  int sy = y->bits * 100000 + y->hz + y->kbps;
  return sy - sx;
}

static void reconstruirGrupos(void) {
  libGruposN = 0;
  libGruposFiltro = libFiltro;
  if (libFiltro == 3) return;
  for (int i = 0; i < libCacheN; i++) {
    const LmsFaixa *f = &libCache[i];
    const char *chave = (libFiltro == 0) ? (f->album[0] ? f->album : f->titulo)
                      : (libFiltro == 1) ? (f->artista[0] ? f->artista : i18n("Artista desconhecido"))
                      : (f->pasta[0] ? f->pasta : i18n("Este aparelho"));
    int achou = -1;
    for (int g = 0; g < libGruposN; g++) {
      if (!strcasecmp(libGrupos[g].chave, chave)) { achou = g; break; }
    }
    if (achou >= 0) {
      libGrupos[achou].nFaixas++;
      if (f->ehCue) snprintf(libGrupos[achou].badge, sizeof libGrupos[0].badge, "CUE · %d", libGrupos[achou].nFaixas);
    } else if (libGruposN < ST_GRP_MAX) {
      StGrupo *g = &libGrupos[libGruposN++];
      memset(g, 0, sizeof *g);
      snprintf(g->chave, sizeof g->chave, "%s", chave);
      snprintf(g->sub, sizeof g->sub, "%s",
               libFiltro == 0 ? (f->artista[0] ? f->artista : f->codec)
             : libFiltro == 1 ? f->codec : f->artista);
      if (f->ehCue) snprintf(g->badge, sizeof g->badge, "CUE");
      else lms_badge_qualidade(f->codec, f->bits, f->hz, f->kbps, f->canais, 0, g->badge, sizeof g->badge);
      snprintf(g->primeiroId, sizeof g->primeiroId, "%s", f->id);
      g->nFaixas = 1;
    }
  }
}

static void atualizarLibCache(void) {
  unsigned g = lmstudio_lib_geracao();
  int fEf = fonteEfetiva();
  if (g == libCacheGer && libCacheFonte == fEf && libCacheHiRes == libSoHiRes && libCacheSort == libSort) {
    if (libGruposFiltro != libFiltro) reconstruirGrupos();
    return;
  }
  libCacheN = lmstudio_lib_faixas(fEf, libSoHiRes, libCache, LMS_LIB_MAX);
  plCacheN = lmstudio_lib_playlists(plCache, LMS_PL_LIST_MAX);
  if (libSort == 1 && libCacheN > 1) qsort(libCache, (size_t)libCacheN, sizeof libCache[0], cmpAZ);
  else if (libSort == 2 && libCacheN > 1) qsort(libCache, (size_t)libCacheN, sizeof libCache[0], cmpQual);
  libCacheGer = g;
  libCacheFonte = fEf;
  libCacheHiRes = libSoHiRes;
  libCacheSort = libSort;
  reconstruirGrupos();
}

// --- Capa (usa cache O(1) de lmstudio_lib_capa_url para loc:/sub:) ---------------
static const char *capaDeItem(const LtItem *it, char *buf, size_t n) {
  if (!it) return "";
  if (!strncmp(it->id, "sub:", 4) || !strncmp(it->id, "loc:", 4)) {
    if (lmstudio_lib_capa_url(it->id, buf, n)) return buf;
    return "";
  }
  if (it->capa[0]) return it->capa;
  if (it->id[0]) {
    snprintf(buf, n, "https://i.ytimg.com/vi/%s/hqdefault.jpg", it->id);
    return buf;
  }
  return "";
}

static void atualizarPaleta(const LtItem *cur) {
  if (!cur || !cur->id[0]) return;
  if (!ajustes_lm_cores_capa()) { lms_cores_capa(NULL, &palAtual); return; }
  if (blurTex && !glIsTexture(blurTex)) { blurTex = 0; blurKey[0] = 0; palId[0] = 0; }
  char cbuf[640];
  const char *curl = capaDeItem(cur, cbuf, sizeof cbuf);
  if (!strcmp(palId, cur->id) && !strcmp(lastCapaUrl, curl) && blurTex) return;
  if (curl[0]) {
    unsigned char px[16 * 16 * 4];
    if (tex_cores(curl, px)) {
      lms_cores_capa(px, &palAtual);
      atualizarBlurTex(curl, px);
      snprintf(palId, sizeof palId, "%s", cur->id);
      snprintf(lastCapaUrl, sizeof lastCapaUrl, "%s", curl);
    }
  }
}

static void fmtTempo(double seg, char *dst, size_t n) {
  int s = seg > 0 ? (int)(seg + 0.5) : 0;
  snprintf(dst, n, "%d:%02d", s / 60, s % 60);
}

static int obterRecentes(LtItem *out, int max) {
  int n = lmstudio_lib_hist(out, max);
  const LtBib *b = legacytube_bib();
  if (b) {
    for (int i = 0; i < b->nHist && n < max; i++) {
      if (b->hist[i].modo != LT_MUSICA) continue;
      int dup = 0;
      for (int j = 0; j < n; j++) if (!strcmp(out[j].id, b->hist[i].it.id)) { dup = 1; break; }
      if (!dup) out[n++] = b->hist[i].it;
    }
  }
  if (n < max && legacytube_disponivel()) {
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

// --- Desenho base ----------------------------------------------------------------
static int c255(float v) { int i = (int)(v * 255.0f + 0.5f); return i < 0 ? 0 : (i > 255 ? 255 : i); }
// Tom claro do acento (titulo menta do mockup): mistura com branco em `k`.
static void tomClaro(float k, float o[3]) {
  for (int i = 0; i < 3; i++) o[i] = palAtual.acento[i] + (1.0f - palAtual.acento[i]) * k;
}
// Altura real de uma linha do estilo (respeita o tamanho de texto da TV): todo
// empilhamento vertical mede em vez de chutar, senao o artista invade o titulo.
static float altTxt(TxtEstilo es) {
  TxtLinha l = txt_linha(es, "Ág", 255, 255, 255, 255);
  return l.h > 0 ? (float)l.h : 24.0f;
}

// Segmento com nucleo e halo (GFX_LINHA, ver gfx.h): braco do vinil e arco do Poster.
static void linhaSeg(float xa, float ya, float xb, float yb, float esp, float halo,
                     float r, float g, float b, float a) {
  if (a <= 0.004f) return;
  GfxRect q = { fminf(xa, xb) - halo, fminf(ya, yb) - halo, fabsf(xb - xa) + 2.0f * halo, fabsf(yb - ya) + 2.0f * halo };
  gfx_rect(q, 0, GFX_LINHA, esp / q.h, ((xb - xa) * (yb - ya) < 0.0f) ? 1.0f : 0.0f, 0, halo / q.h, r, g, b, a);
}

static void desenharFundoStudio(float W, float H, int comBlur) {
  const float *f = palAtual.fundo, *br = palAtual.brilho, *ac = palAtual.acento;
  GfxRect tela = { 0, 0, W, H };
  gfx_cor(tela, 0, f[0] * 0.55f + 0.010f, f[1] * 0.55f + 0.014f, f[2] * 0.55f + 0.014f, 1.0f);
  if (blurTex && !glIsTexture(blurTex)) { blurTex = 0; blurKey[0] = 0; palId[0] = 0; }
  if (comBlur && blurTex && ajustes_lm_cores_capa()) {
    // Arte desfocada (16x16 pre-borrada, sem custo por quadro) cobrindo a tela,
    // tingida pela cor de fundo da capa: o "ambiente" do mockup.
    gfx_rect(tela, blurTex, GFX_SNAP, 0, 0, 0, 0, 1, 1, 1, 0.70f);
    gfx_cor(tela, 0, f[0] * 0.55f, f[1] * 0.55f, f[2] * 0.55f, 0.62f);
  }
  if (!gfx_efeitos_minimos()) {
    gfx_rect((GfxRect){-W * 0.22f, -H * 0.45f, W * 0.85f, H * 1.05f}, 0, GFX_SOMBRA, 0.60f, 0, 0, 0.5f,
             br[0], br[1], br[2], comBlur ? 0.40f : 0.46f);
    gfx_rect((GfxRect){W * 0.40f, -H * 0.40f, W * 0.75f, H * 0.80f}, 0, GFX_SOMBRA, 0.45f, 0, 0, 0.5f,
             ac[0] * 0.55f, ac[1] * 0.55f, ac[2] * 0.55f, comBlur ? 0.26f : 0.20f);
  }
  gfx_rect((GfxRect){0, H * 0.50f, W, H * 0.50f}, 0, GFX_VEU_BAIXO, 0, 0, 0, 0, 0, 0, 0, comBlur ? 0.55f : 0.70f);
}

static void desenharCapa(GfxRect r, float raio, const char *url, int foco) {
  GLuint t = (url && url[0]) ? tex_obter_larg(url, r.w) : 0;
  if (t) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_card_forcar_cover_atual = 1.0f;
    gfx_rect(r, t, GFX_CARD, 0.0f, 0, 0, raio, 1, 1, 1, 1);
    gfx_card_forcar_cover_atual = 0.0f;
    gfx_tex_aspect_atual = 0.0f;
  } else {
    gfx_cor(r, raio, palAtual.brilho[0] * 0.45f + 0.07f, palAtual.brilho[1] * 0.45f + 0.09f,
            palAtual.brilho[2] * 0.45f + 0.11f, 1.0f);
    gfx_luz_canto(r, raio, r.w * 0.25f, -r.h * 0.10f, r.w * 1.1f, 1, 1, 1, 0.10f);
    gfx_anel(r, raio, 1.2f, 1, 1, 1, 0.12f);
    gfx_icone((GfxRect){r.x + r.w * 0.32f, r.y + r.h * 0.32f, r.w * 0.36f, r.h * 0.36f},
              "aj_music", palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.72f);
  }
  if (foco) gfx_anel_fora(r, raio, 4.0f, 4.0f, 1, 1, 1, 0.98f);
}

// Sombra/brilho de foco atras de um cartao (some com efeitos minimos).
static void brilhoAtras(GfxRect r, float raio, float exp, float cr, float cg, float cb, float a) {
  if (gfx_efeitos_minimos() || a <= 0.01f) return;
  gfx_rect((GfxRect){r.x - exp, r.y - exp * 0.6f, r.w + exp * 2.0f, r.h + exp * 2.0f}, 0, GFX_SOMBRA, 1.0f, 0, 0,
           raio, cr, cg, cb, a);
}

// Pilula de vidro: inativa = vidro fosco, ativa = acento, foco = branca (TV).
static void desenharPilulaIc(GfxRect r, const char *icone, const char *rotulo, int ativa, int foco,
                             PonteiroFn fn, int a, int b) {
  float claro[3]; tomClaro(0.35f, claro);
  int tr, tg, tb; float ir, ig, ib;
  if (ativa) {
    gfx_cor(r, 0.5f, palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.96f);
    if (foco) gfx_anel_fora(r, 0.5f, 3.0f, 3.0f, 1, 1, 1, 0.98f);
    tr = 10; tg = 22; tb = 18; ir = 0.04f; ig = 0.09f; ib = 0.08f;
  } else if (foco) {
    brilhoAtras(r, 0.5f, 10.0f, 0, 0, 0, 0.35f);
    gfx_cor(r, 0.5f, 0.97f, 0.98f, 0.98f, 0.97f);
    tr = 10; tg = 18; tb = 16; ir = 0.04f; ig = 0.07f; ib = 0.06f;
  } else {
    gfx_cor(r, 0.5f, 1, 1, 1, 0.075f);
    gfx_luz_canto(r, 0.5f, r.w * 0.25f, -r.h * 0.4f, r.w * 0.9f, 1, 1, 1, 0.05f);
    gfx_anel(r, 0.5f, 1.2f, 1, 1, 1, 0.14f);
    tr = c255(claro[0]); tg = c255(claro[1]); tb = c255(claro[2]);
    ir = claro[0]; ig = claro[1]; ib = claro[2];
    if (!icone) { tr = 236; tg = 242; tb = 240; }
  }
  float is = fminf(r.h * 0.46f, 30.0f);
  TxtLinha l = txt_linha_corta(TXT_BODY, rotulo ? rotulo : "", tr, tg, tb, 255, r.w - (icone ? is + 34.0f : 22.0f));
  float tw = l.w + (icone && rotulo && rotulo[0] ? is + 10.0f : (icone ? is : 0.0f));
  float x = r.x + (r.w - tw) * 0.5f;
  if (icone) {
    gfx_icone((GfxRect){x, r.y + (r.h - is) * 0.5f, is, is}, icone, ir, ig, ib, 1.0f);
    x += is + 10.0f;
  }
  if (rotulo && rotulo[0]) txt_desenhar(l, x, r.y + (r.h - l.h) * 0.5f);
  if (fn) alvo(r, NULL, fn, a, b);
}
static void desenharPilula(GfxRect r, const char *rotulo, int ativa, int foco, PonteiroFn fn, int a, int b) {
  desenharPilulaIc(r, NULL, rotulo, ativa, foco, fn, a, b);
}
static float largPilula(const char *icone, const char *rotulo, float h) {
  float is = fminf(h * 0.46f, 30.0f);
  return largTxt(TXT_BODY, rotulo) + (icone ? is + 10.0f : 0.0f) + 48.0f;
}

// Botao redondo de vidro com ICONE de verdade (gfx_icone; a fonte nao tem os
// simbolos de midia, por isso eles saiam como circulos vazios). `principal` =
// o play: preenchido no acento, anel branco e brilho, como no mockup.
static void desenharBotaoCirc(float cx, float cy, float d, const char *icone, int principal, int foco,
                              PonteiroFn fn, int a, int b) {
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  const float *ac = palAtual.acento;
  float claro[3]; tomClaro(0.45f, claro);
  float icr, icg, icb;
  if (principal) {
    brilhoAtras(r, 0.5f, d * 0.30f, ac[0], ac[1], ac[2], foco ? 0.80f : 0.55f);
    gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 1.0f);
    gfx_luz_canto(r, 0.5f, d * 0.30f, d * 0.10f, d * 0.85f, 1, 1, 1, 0.22f);
    gfx_anel_fora(r, 0.5f, fmaxf(3.0f, d * 0.05f), foco ? fmaxf(4.0f, d * 0.05f) : fmaxf(3.0f, d * 0.035f),
                  1, 1, 1, foco ? 1.0f : 0.88f);
    icr = palAtual.fundo[0] * 0.5f; icg = palAtual.fundo[1] * 0.5f; icb = palAtual.fundo[2] * 0.5f;
  } else if (foco) {
    brilhoAtras(r, 0.5f, d * 0.22f, 0, 0, 0, 0.40f);
    gfx_cor(r, 0.5f, 0.97f, 0.98f, 0.98f, 0.98f);
    icr = 0.04f; icg = 0.08f; icb = 0.07f;
  } else {
    gfx_cor(r, 0.5f, 1, 1, 1, 0.085f);
    gfx_luz_canto(r, 0.5f, d * 0.28f, -d * 0.10f, d * 0.95f, 1, 1, 1, 0.10f);
    gfx_anel(r, 0.5f, 1.3f, 1, 1, 1, 0.17f);
    icr = claro[0]; icg = claro[1]; icb = claro[2];
  }
  float is = d * (principal ? 0.34f : 0.36f);
  if (icone) gfx_icone((GfxRect){cx - is * 0.5f, cy - is * 0.5f, is, is}, icone, icr, icg, icb, 1.0f);
  if (fn) alvo(r, NULL, fn, a, b);
}

// Pequenas barras de equalizador (mini player / linha tocando). Paradas com
// animacoes reduzidas.
static void desenharBarrasEq(float x, float y, float w, float h, float fase, int anima) {
  float bw = w / 5.0f;
  for (int i = 0; i < 3; i++) {
    float e = anima ? 0.35f + 0.65f * fabsf(sinf(fase * 4.2f + i * 1.7f)) : (i == 1 ? 1.0f : 0.6f);
    float bh = h * e;
    gfx_cor((GfxRect){x + i * bw * 2.0f, y + h - bh, bw, bh}, 0.5f,
            palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 1.0f);
  }
}

// --- Acoes de clique/toque -------------------------------------------------------
static void irParaAba(int nova) {
  if (nova != aba && (aba == ST_INICIO || aba == ST_EXPLORAR || aba == ST_BIBLIOTECA || aba == ST_SERVIDOR))
    abaAnterior = aba;
  aba = nova;
  buscaAtiva = 0;
  focoIdx = 0;
  focoMudou = 0;
  filaReordenando = 0;
  lyricsSheet = 0;
  if (aba == ST_BIBLIOTECA) {
    zona = ST_Z_CONTEUDO;
    libScroll = 0.0f;
    if (lmstudio_lib_permissao_audio()) lmstudio_lib_escanear_local(0);
    lmstudio_lib_atualizar_servidor(0);
  } else if (aba == ST_SERVIDOR) {
    zona = ST_Z_CONTEUDO;
    libScroll = 0.0f;
    lmstudio_lib_atualizar_servidor(0);
  } else if (aba == ST_TOCANDO) {
    zona = ST_Z_CONTROLES;
    vinilSlide = animRed() ? 1.0f : 0.0f;
  } else {
    zona = ST_Z_CONTEUDO;
  }
}

static void ptAba(int a, int b) { (void)b; irParaAba(a); }
static void ptSkin(int a, int b) { (void)b; ajustes_lm_definir_skin(a); if (a == 1) vinilSlide = animRed() ? 1.0f : 0.0f; }
static void ptAutoplay(int a, int b) { (void)b; ajustes_lm_definir_autoplay_estilo(a); }
static void ptFonte(int a, int b) {
  (void)b;
  if (aba == ST_SERVIDOR && a != LMS_FONT_SERV) irParaAba(ST_BIBLIOTECA);
  fonteSel = a;
  focoIdx = 0; libScroll = 0.0f;
}
static void ptLibFiltro(int a, int b) {
  (void)b;
  if (a == 4) libSoHiRes = !libSoHiRes;
  else if (a == 5) libSort = (libSort + 1) % 3;
  else libFiltro = a;
  focoIdx = 0; libScroll = 0.0f;
}
static void ptAjustes(int a, int b) { (void)a; (void)b; ajustes_abrir_modulo(5); }
static void ptConta(int a, int b) { (void)a; (void)b; contaModal = 1; contaFoco = 0; }
static void ptBuscar(int a, int b) {
  (void)a; (void)b;
  buscando = 1;
  teclado_abrir(i18n("Buscar música ou artista"), buscaTxt, sizeof buscaTxt);
}
static void ptLimparBusca(int a, int b) { (void)a; (void)b; buscaAtiva = 0; buscaTxt[0] = 0; }
static void ptPermAudio(int a, int b) { (void)a; (void)b; lmstudio_lib_pedir_permissao_audio(); }
static void ptEscanearLocal(int a, int b) { (void)a; (void)b; lmstudio_lib_escanear_local(1); }
// MUST B: NAO escaneia antes do seletor retornar; onActivityResult dispara rescan automatico!
static void ptEscolherPasta(int a, int b) { (void)a; (void)b; lmstudio_lib_escolher_pasta_usb(); }
static void ptSrvModal(int a, int b) {
  (void)a; (void)b;
  LmsServidorCfg c; lmstudio_lib_servidor_obter(&c);
  snprintf(srvUrlBuf, sizeof srvUrlBuf, "%s", c.url);
  snprintf(srvUserBuf, sizeof srvUserBuf, "%s", c.usuario);
  snprintf(srvPassBuf, sizeof srvPassBuf, "%s", c.senha);
  snprintf(srvNomeBuf, sizeof srvNomeBuf, "%s", c.nome[0] ? c.nome : "Meu servidor");
  srvModal = 1; srvFoco = 0;
}
static void ptSrvDesconectar(int a, int b) { (void)a; (void)b; lmstudio_lib_servidor_desconectar(); }
static void ptMood(int idx, int b) {
  (void)b;
  static const char *const Q[] = {
    "chill lo-fi music", "focus study instrumental", "workout energy music",
    "party dance hits", "acoustic indie songs", "late night jazz",
    "synthwave retrowave", "classical piano"
  };
  if (idx >= 0 && idx < 8) {
    snprintf(buscaTxt, sizeof buscaTxt, "%s", Q[idx]);
    if (legacytube_disponivel()) lmus_lista_pedir(LM_L_HUMOR, "buscarMusica", buscaTxt);
    buscaAtiva = 1; aba = ST_INICIO; zona = ST_Z_CONTEUDO; focoIdx = 0;
  }
}

static void tocarGrupoLib(int gIdx) {
  atualizarLibCache();
  if (gIdx < 0 || gIdx >= libGruposN) return;
  const char *chave = libGrupos[gIdx].chave;
  LtItem fila[LM_FILA_MAX];
  int n = 0;
  for (int i = 0; i < libCacheN && n < LM_FILA_MAX; i++) {
    const LmsFaixa *f = &libCache[i];
    const char *k = (libFiltro == 0) ? (f->album[0] ? f->album : f->titulo)
                  : (libFiltro == 1) ? (f->artista[0] ? f->artista : i18n("Artista desconhecido"))
                  : (f->pasta[0] ? f->pasta : i18n("Este aparelho"));
    if (!strcasecmp(k, chave)) lmstudio_lib_para_ltitem(f, &fila[n++]);
  }
  if (n > 0) { lmus_tocar_lista(fila, n, 0); irParaAba(ST_TOCANDO); }
}

static void ptGrupoLib(int idx, int b) { (void)b; tocarGrupoLib(idx); }
static void ptPlaylistLib(int idx, int b) {
  (void)b;
  LtItem fila[LM_FILA_MAX];
  int n = lmstudio_lib_playlist_tocar(idx, fila, LM_FILA_MAX);
  if (n > 0) { lmus_tocar_lista(fila, n, 0); irParaAba(ST_TOCANDO); }
}
static void ptFaixaLib(int idx, int b) {
  (void)b;
  atualizarLibCache();
  if (idx < 0 || idx >= libCacheN) return;
  LtItem fila[LM_FILA_MAX];
  int ini = idx > 8 ? idx - 8 : 0, n = 0, alvoIdx = 0;
  for (int i = ini; i < libCacheN && n < LM_FILA_MAX; i++) {
    if (i == idx) alvoIdx = n;
    lmstudio_lib_para_ltitem(&libCache[i], &fila[n++]);
  }
  if (n > 0) { lmus_tocar_lista(fila, n, alvoIdx); irParaAba(ST_TOCANDO); }
}

static void ptTocarHome(int idx, int origem) {
  LtItem v[48];
  int n = 0;
  if (origem == 0 && legacytube_disponivel()) n = legacytube_itens_slot(LT_SLOT_INICIO, v, 48);
  else if (origem == 1) n = obterRecentes(v, 24);
  else if (origem == 2 && legacytube_disponivel()) n = lmus_lista_itens(LM_L_PARAVOCE, v, 48);
  else if (origem == 3 && legacytube_disponivel()) n = lmus_lista_itens(LM_L_HUMOR, v, 48);
  if (idx >= 0 && idx < n) { lmus_tocar_lista(v, n, idx); irParaAba(ST_TOCANDO); }
}

static void ptCtrl(int ac, int b) {
  (void)b;
  LtItem cur; int tem = lmus_atual(&cur);
  if (ac == 0) lmus_anterior();
  else if (ac == 1) lmus_alternar_pausa();
  else if (ac == 2) lmus_proxima();
  else if (ac == 3 && tem && strncmp(cur.id, "loc:", 4) && strncmp(cur.id, "sub:", 4)) {
    ltbib_depois_alternar(legacytube_bib(), LT_MUSICA, &cur, (long long)time(NULL));
    legacytube_bib_gravar();
  }
  else if (ac == 4) eqtela_abrir();
  else if (ac == 5) ajustes_lm_definir_vinil((ajustes_lm_vinil() + 1) % LMS_VINIL_N);
  else if (ac == 6) { lyricsSheet = !lyricsSheet; lyricsFoco = 0; letraManualAte = 0; }
  else if (ac == 7) irParaAba(ST_FILA);
  else if (ac == 8) ajustes_lm_definir_romanizar(!ajustes_lm_romanizar());
  else if (ac == 9 && tem) {
    int off = lmstudio_lib_offset_obter(cur.id) + 100;
    if (off > 5000) off = 5000;
    lmstudio_lib_offset_definir(cur.id, off);
  }
  else if (ac == 10) shareModal = 1;
  else if (ac == 11) lmus_aleatorio_alternar();
  else if (ac == 12) lmus_repetir_ciclar();
  else if (ac == 13 && tem) {
    int off = lmstudio_lib_offset_obter(cur.id) - 100;
    if (off < -5000) off = -5000;
    lmstudio_lib_offset_definir(cur.id, off);
  }
  else if (ac == 14) filaReordenando = !filaReordenando;
}

static void ptFilaIr(int idx, int b) { (void)b; lmus_ir(idx); }
static void ptFilaSegurar(int idx, int b) { (void)b; focoIdx = idx; filaReordenando = 1; }
static void ptFilaMover(int idx, int dir) {
  if (lmus_fila_mover(idx, dir)) {
    focoIdx = idx + dir;
    if (focoIdx < 0) focoIdx = 0;
    focoMudou = 1;
  }
}
static void ptBuscarBarra(int pct1000, int b) {
  (void)b;
  double dur = lmus_dur();
  if (dur > 1.0 && pct1000 >= 0 && pct1000 <= 1000) lmus_buscar(dur * (pct1000 / 1000.0));
}
// Minor I: seek de letra sincronizada compensa o offset configurado pelo usuario
static void ptLetraSeek(int ms, int b) {
  (void)b;
  LtItem cur;
  int offMs = lmus_atual(&cur) ? lmstudio_lib_offset_obter(cur.id) : 0;
  double alvoSeg = (ms - offMs) / 1000.0;
  if (alvoSeg < 0.0) alvoSeg = 0.0;
  lmus_buscar(alvoSeg);
}
static void ptFecharSheet(int a, int b) { (void)a; (void)b; lyricsSheet = 0; shareModal = 0; srvModal = 0; contaModal = 0; }
static void ptSyncYt(int a, int b) {
  (void)a; (void)b;
  if (ytconta_ligada()) {
    ytconta_garantir(1);
    ilha_avisar("ytconta_sync", ILHA_INFO, "aj_refresh-cw", i18n("Sincronizando conta do YouTube…"), 2600u, 0);
  } else {
    ajustes_abrir_modulo(5);
  }
  contaModal = 0;
}

// --- Rolagem por dedo (vertical + horizontal na fileira Mixes do celular) --------
static int stRolar(const PonteiroRolagem *e) {
  if (!e->eixoY) {
    // Rolagem horizontal na fileira Mixes do celular
    if (modoCelular() && aba == ST_INICIO && !buscaAtiva && mixMaxScroll > 1.0f) {
      float ey = e->y / lmEsc();
      if (ey >= mixBandY0 && ey <= mixBandY1) {
        if (e->fase == PONT_ROL_INICIO) return 1;
        if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
          float n = mixScroll - e->delta / lmEsc();
          int parou = (n <= 0.0f || n >= mixMaxScroll);
          if (n < 0.0f) n = 0.0f;
          if (n > mixMaxScroll) n = mixMaxScroll;
          mixScroll = n;
          return !parou;
        }
      }
    }
    return 0;
  }
  float *v = NULL, mx = 0.0f;
  if (lyricsSheet) { v = &letraScroll; mx = letraMaxScroll; }
  else if (aba == ST_BIBLIOTECA || aba == ST_SERVIDOR) { v = &libScroll; mx = libMaxScroll; }
  else if (aba == ST_FILA) { v = &filaScroll; mx = filaMaxScroll; }
  else if (modoCelular() && aba == ST_INICIO) { v = &homeScroll; mx = homeMaxScroll; }
  if (!v || mx <= 1.0f) return 0;
  if (e->fase == PONT_ROL_INICIO) return 1;
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    float n = *v - e->delta / lmEsc();
    int parou = (n <= 0.0f || n >= mx);
    if (n < 0.0f) n = 0.0f;
    if (n > mx) n = mx;
    *v = n;
    if (lyricsSheet) letraManualAte = SDL_GetTicks() + 5000u;
    return !parou;
  }
  return 0;
}

// --- Barra de progresso interativa (toque/clique + foco D-pad Left/Right seek) ---
static void desenharBarraProgresso(GfxRect bar, double pos, double dur, int comGlow, int foc) {
  float frac = dur > 0.5 ? (float)(pos / dur) : 0.0f;
  if (frac < 0.0f) frac = 0.0f;
  if (frac > 1.0f) frac = 1.0f;
  float fillW = bar.w * frac;
  const float *ac = palAtual.acento;
  gfx_cor(bar, 0.5f, 1, 1, 1, 0.14f);
  if (fillW > 2.0f) {
    GfxRect fr = { bar.x, bar.y, fillW, bar.h };
    if (comGlow && !gfx_efeitos_minimos())
      gfx_rect((GfxRect){bar.x - 6, bar.y - bar.h * 1.6f, fillW + 12, bar.h * 4.2f}, 0, GFX_SOMBRA, 0.75f, 0, 0, 0.5f,
               ac[0], ac[1], ac[2], 0.60f);
    // Degrade azul -> acento do mockup: base no acento + luz azulada vinda da esquerda.
    gfx_cor(fr, 0.5f, ac[0], ac[1], ac[2], 1.0f);
    gfx_luz_canto(fr, 0.5f, 0.0f, bar.h * 0.5f, fmaxf(bar.h, fillW * 0.95f), 0.36f, 0.72f, 0.98f, 0.85f);
    float kd = bar.h * 2.2f;
    if (foc || comGlow) {
      if (foc) brilhoAtras((GfxRect){bar.x + fillW - kd * 0.5f, bar.y + bar.h * 0.5f - kd * 0.5f, kd, kd}, 0.5f, kd * 0.5f,
                           ac[0], ac[1], ac[2], 0.7f);
      gfx_cor((GfxRect){bar.x + fillW - kd * 0.5f, bar.y + bar.h * 0.5f - kd * 0.5f, kd, kd}, 0.5f, 1, 1, 1, 0.98f);
    }
  }
  if (foc) gfx_anel_fora((GfxRect){bar.x - 6, bar.y - 8, bar.w + 12, bar.h + 16}, 0.5f, 2.0f, 2.5f, 1, 1, 1, 0.96f);
  if (dur > 1.0) {
    float segW = bar.w / 20.0f;
    float hitH = fmaxf(bar.h + 28.0f, toqueMin());
    for (int s = 0; s < 20; s++) {
      GfxRect hr = { bar.x + s * segW, bar.y + bar.h * 0.5f - hitH * 0.5f, segW, hitH };
      ponteiro_alvo(hr.x, hr.y, hr.w, hr.h, NULL, ptBuscarBarra, (s * 50) + 25, 0);
    }
  }
}

// --- Cabecalho TV e Celular ------------------------------------------------------
// Logo: anel + ponto no acento (o "disco" do mockup), sem depender de PNG.
static void desenharLogo(float x, float cy, float d) {
  const float *ac = palAtual.acento;
  GfxRect r = { x, cy - d * 0.5f, d, d };
  gfx_anel(r, 0.5f, fmaxf(3.0f, d * 0.10f), ac[0], ac[1], ac[2], 1.0f);
  float i = d * 0.36f;
  gfx_anel((GfxRect){x + (d - i) * 0.5f, cy - i * 0.5f, i, i}, 0.5f, fmaxf(2.5f, d * 0.08f), ac[0], ac[1], ac[2], 1.0f);
}
static float desenharMarca(float x, float cy, int celular) {
  float d = celular ? 34.0f : 46.0f;
  desenharLogo(x, cy, d);
  x += d + (celular ? 10.0f : 14.0f);
  TxtLinha t = txt_linha(celular ? TXT_G26B : TXT_G30B, "LegacyMusic", 245, 248, 250, 255);
  txt_desenhar(t, x, cy - t.h * 0.5f);
  x += t.w + 12.0f;
  TxtLinha s = txt_linha(TXT_G16B, "STUDIO", 8, 24, 20, 255);
  GfxRect badge = { x, cy - (s.h + 10.0f) * 0.5f, s.w + 26.0f, s.h + 10.0f };
  gfx_cor(badge, 0.5f, palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.96f);
  txt_desenhar(s, badge.x + 13.0f, badge.y + 5.0f);
  return badge.x + badge.w;
}

// Avatar redondo (degrade laranja-rosa do mockup) com o icone de perfil.
static void desenharAvatar(float cx, float cy, float d, int foco, PonteiroFn fn) {
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  if (foco) brilhoAtras(r, 0.5f, d * 0.25f, 1.0f, 0.55f, 0.45f, 0.55f);
  gfx_cor(r, 0.5f, 0.98f, 0.62f, 0.42f, 1.0f);
  gfx_luz_canto(r, 0.5f, d * 0.95f, d * 0.95f, d * 1.05f, 0.98f, 0.45f, 0.62f, 0.95f);
  gfx_icone((GfxRect){cx - d * 0.22f, cy - d * 0.22f, d * 0.44f, d * 0.44f}, "mt_perfil", 0.35f, 0.12f, 0.10f, 0.85f);
  if (foco) gfx_anel_fora(r, 0.5f, 3.0f, 3.0f, 1, 1, 1, 0.98f);
  if (fn) alvo(r, NULL, fn, 0, 0);
}

static int topoNowPill = 0; // 1 = a pilula "tocando" foi desenhada (alvo do D-pad)

static void desenharTopoTV(float W) {
  float lx = x0();
  const float cy = 76.0f;
  const char *abas[4] = { i18n("Início"), i18n("Explorar"), i18n("Biblioteca"), i18n("Meu servidor") };
  float tx = desenharMarca(lx, cy, 0) + 56.0f;
  float dirMax = ilha_limite_dir(10.0f, cy + 48.0f, 22.0f, W - 48.0f);

  // Direita para a esquerda: avatar, ajustes, busca, pilula "tocando".
  float d = 62.0f, rx = dirMax - d * 0.5f;
  desenharAvatar(rx, cy, d, zona == ST_Z_TOPO && cursorTopo == 7, ptConta);
  rx -= d + 18.0f;
  desenharBotaoCirc(rx, cy, d, "mt_ajustes", 0, zona == ST_Z_TOPO && cursorTopo == 6, ptAjustes, 0, 0);
  rx -= d + 18.0f;
  desenharBotaoCirc(rx, cy, d, "aj_search", 0, zona == ST_Z_TOPO && cursorTopo == 5, ptBuscar, 0, 0);
  float limAbas = rx - d * 0.5f - 18.0f;

  LtItem cur;
  topoNowPill = 0;
  if (lmus_atual(&cur)) {
    float pw = fminf(330.0f, limAbas - tx - 560.0f);
    if (pw >= 200.0f) {
      GfxRect np = { rx - d * 0.5f - 18.0f - pw, cy - 34.0f, pw, 68.0f };
      int foc = (zona == ST_Z_TOPO && cursorTopo == 4);
      if (foc) { brilhoAtras(np, 0.5f, 10.0f, 0, 0, 0, 0.35f); gfx_cor(np, 0.5f, 1, 1, 1, 0.22f); gfx_anel_fora(np, 0.5f, 3.0f, 3.0f, 1, 1, 1, 0.98f); }
      else { gfx_cor(np, 0.5f, 1, 1, 1, 0.075f); gfx_anel(np, 0.5f, 1.2f, 1, 1, 1, 0.12f); }
      char cbuf[640];
      desenharCapa((GfxRect){np.x + 8, np.y + 8, 52, 52}, 0.5f, capaDeItem(&cur, cbuf, sizeof cbuf), 0);
      desenharBarrasEq(np.x + 74, np.y + 22, 24, 24, vizFase, !animRed() && lmus_estado() == LM_TOCANDO);
      dTxtC(TXT_G21B, cur.titulo, np.x + 112 + (np.w - 128) * 0.5f, cy, np.w - 128, 240, 246, 244, 255);
      alvo(np, NULL, ptAba, ST_TOCANDO, 0);
      limAbas = np.x - 18.0f;
      topoNowPill = 1;
    }
  }

  for (int i = 0; i < 4; i++) {
    int ativa = (aba == i);
    int foc = (zona == ST_Z_TOPO && cursorTopo == i);
    float tw = largTxt(TXT_CALLOUT, abas[i]) + 52.0f;
    if (tx + tw > limAbas) break;
    GfxRect pr = { tx, cy - 27.0f, tw, 54 };
    if (ativa) gfx_cor(pr, 0.5f, 0.93f, 0.98f, 0.96f, 0.97f);
    else if (foc) gfx_cor(pr, 0.5f, 1, 1, 1, 0.18f);
    if (foc) gfx_anel_fora(pr, 0.5f, 3.0f, 3.0f, 1, 1, 1, 0.98f);
    dTxtC(TXT_CALLOUT, abas[i], pr.x + pr.w * 0.5f, cy, pr.w - 16,
          ativa ? 10 : 205, ativa ? 22 : 222, ativa ? 18 : 216, 255);
    alvo(pr, NULL, ptAba, i, 0);
    tx += tw + 14.0f;
  }
}

static void desenharTopoCelular(float W) {
  float lx = x0();
  desenharMarca(lx, 44.0f, 1);
  float d = fmaxf(48.0f, toqueMin() * 0.5f);
  desenharAvatar(W - 24.0f - d * 0.5f, 44.0f, d, 0, ptConta);
  desenharBotaoCirc(W - 24.0f - d * 1.5f - 12.0f, 44.0f, d, "mt_ajustes", 0, 0, ptAjustes, 0, 0);
}

static void desenharDockCelular(float W, float H) {
  LtItem cur; int tem = lmus_atual(&cur);
  float navH = fmaxf(62.0f, toqueMin());
  float navY = H - navH - 12.0f;

  if (tem && aba != ST_TOCANDO) {
    float mh = fmaxf(66.0f, toqueMin());
    float my = navY - mh - 10.0f;
    GfxRect mini = { 16, my, W - 32, mh };
    brilhoAtras(mini, 0.5f, 12.0f, 0, 0, 0, 0.45f);
    gfx_cor(mini, 0.5f, 0.10f, 0.15f, 0.14f, 0.96f);
    gfx_luz_canto(mini, 0.5f, mini.w * 0.2f, -mini.h * 0.3f, mini.w * 0.8f, 1, 1, 1, 0.06f);
    gfx_anel(mini, 0.5f, 1.2f, 1, 1, 1, 0.14f);
    char cbuf[640];
    float ad = mh - 16.0f;
    desenharCapa((GfxRect){mini.x + 8, mini.y + 8, ad, ad}, 0.5f, capaDeItem(&cur, cbuf, sizeof cbuf), 0);
    float tx = mini.x + ad + 22.0f, tw = mini.w - ad - 22.0f - mh - 8.0f;
    float h1 = altTxt(TXT_G21B), h2 = altTxt(TXT_CAPTION), ty = mini.y + (mh - h1 - h2) * 0.5f;
    dTxtLim(TXT_G21B, cur.titulo, tx, ty, tw, 245, 248, 250, 255);
    dTxtLim(TXT_CAPTION, cur.canal, tx, ty + h1, tw, 175, 192, 188, 235);
    alvo((GfxRect){mini.x, mini.y, mini.w - mh, mini.h}, NULL, ptAba, ST_TOCANDO, 0);
    float bd = mh - 14.0f;
    desenharBotaoCirc(mini.x + mini.w - 8.0f - bd * 0.5f, mini.y + mh * 0.5f, bd,
                      lmus_estado() == LM_TOCANDO ? "pl_pause-f" : "pl_play-f", 1, 0, ptCtrl, 1, 0);
  }

  GfxRect bar = { 12, navY, W - 24, navH };
  gfx_cor(bar, 0.5f, 0.07f, 0.11f, 0.10f, 0.96f);
  gfx_anel(bar, 0.5f, 1.0f, 1, 1, 1, 0.12f);
  const char *ic[5] = { "mt_inicio", "mt_explorar", "mt_biblioteca", "aj_server", "aj_search" };
  const char *lb[5] = { i18n("Início"), i18n("Explorar"), i18n("Biblioteca"), i18n("Servidor"), i18n("Buscar") };
  float bw = bar.w / 5.0f;
  float capH = altTxt(TXT_CAPTION2);
  int comRot = navH >= 58.0f + capH * 0.5f;
  for (int i = 0; i < 5; i++) {
    int ativa = (i < 4 && aba == i) || (i == 4 && buscaAtiva);
    GfxRect br = { bar.x + i * bw, bar.y, bw, bar.h };
    float cr = ativa ? palAtual.acento[0] : 0.78f, cg = ativa ? palAtual.acento[1] : 0.82f, cb = ativa ? palAtual.acento[2] : 0.81f;
    float is = 28.0f;
    float iy = comRot ? br.y + (br.h - is - capH - 2.0f) * 0.5f : br.y + (br.h - is) * 0.5f;
    if (ativa) gfx_cor((GfxRect){br.x + br.w * 0.5f - 30.0f, iy - 6.0f, 60.0f, is + 12.0f}, 0.5f,
                       palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.16f);
    gfx_icone((GfxRect){br.x + (br.w - is) * 0.5f, iy, is, is}, ic[i], cr, cg, cb, 1.0f);
    if (comRot) dTxtC(TXT_CAPTION2, lb[i], br.x + br.w * 0.5f, iy + is + 2.0f + capH * 0.5f, br.w - 6,
                      c255(cr), c255(cg), c255(cb), 235);
    if (i < 4) alvo(br, NULL, ptAba, i, 0);
    else alvo(br, NULL, ptBuscar, 0, 0);
  }
}

// --- Tela Inicio (TV + Celular + Resultados de Busca D-pad reais!) ---------------
static void desenharInicio(float W, float H) {
  if (buscaAtiva) {
    float lx = x0(), y = modoCelular() ? 76.0f : 106.0f;
    char tit[220];
    snprintf(tit, sizeof tit, "%s: %s", i18n("Resultados"), buscaTxt);
    dTxtLim(TXT_TITULO2, tit, lx, y, W - lx - 180, 245, 248, 250, 255);
    desenharPilula((GfxRect){W - 168, y, 132, 38}, i18n("Limpar"), 0, 0, ptLimparBusca, 0, 0);
    y += 54.0f;
    LtItem yt[24];
    int nYt = legacytube_disponivel() ? lmus_lista_itens(LM_L_HUMOR, yt, 24) : 0;
    int est = legacytube_disponivel() ? lmus_lista_estado(LM_L_HUMOR) : LT_PRONTO;
    if (est == LT_CARREGANDO && nYt == 0) {
      dTxt(TXT_BODY, i18n("Buscando músicas..."), lx, y + 12, 195, 210, 205, 230);
      buscaLocN = 0; buscaYtN = 0;
      return;
    }
    atualizarLibCache();
    buscaLocN = 0;
    float rowH = fmaxf(56.0f, toqueMin());
    for (int i = 0; i < libCacheN && buscaLocN < 5 && y < H - 240; i++) {
      if (contemSemCaixa(libCache[i].titulo, buscaTxt) || contemSemCaixa(libCache[i].artista, buscaTxt) ||
          contemSemCaixa(libCache[i].album, buscaTxt)) {
        buscaLocIdx[buscaLocN] = i;
        GfxRect r = { lx, y, W - lx - 48, rowH };
        int foc = (zona == ST_Z_CONTEUDO && focoIdx == buscaLocN);
        gfx_cor(r, 0.22f, 1, 1, 1, foc ? 0.16f : 0.06f);
        if (foc) gfx_anel_fora(r, 0.22f, 2.0f, 2.0f, 1, 1, 1, 0.94f);
        dTxtLim(TXT_BODY, libCache[i].titulo, r.x + 14, r.y + 8, r.w - 140, 245, 248, 250, 255);
        dTxtLim(TXT_CAPTION, libCache[i].artista, r.x + 14, r.y + 32, r.w - 140, 175, 190, 185, 225);
        alvo(r, NULL, ptFaixaLib, i, 0);
        y += rowH + 6.0f; buscaLocN++;
      }
    }
    int cols = modoCelular() ? 2 : 5;
    float gap = 16.0f, cw = (W - lx - 48.0f - gap * (cols - 1)) / cols;
    if (cw > 230.0f) cw = 230.0f;
    buscaYtN = 0;
    for (int i = 0; i < nYt; i++) {
      int col = i % cols, row = i / cols;
      float cx = lx + col * (cw + gap), cy = y + row * (cw + 62.0f);
      if (cy + cw > H - 90) break;
      desenharCapa((GfxRect){cx, cy, cw, cw}, 0.08f, yt[i].capa, zona == ST_Z_CONTEUDO && focoIdx == buscaLocN + i);
      dTxtLim(TXT_BODY, yt[i].titulo, cx, cy + cw + 6, cw, 242, 245, 248, 255);
      dTxtLim(TXT_CAPTION, yt[i].canal, cx, cy + cw + 30, cw, 170, 185, 180, 220);
      alvo((GfxRect){cx, cy, cw, cw + 46}, NULL, ptTocarHome, i, 3);
      buscaYtN++;
    }
    if (buscaLocN == 0 && buscaYtN == 0) dTxt(TXT_BODY, i18n("Nenhum resultado encontrado."), lx, y + 12, 185, 198, 195, 230);
    return;
  }

  float lx = x0();
  LtItem cur, inicio[24], rec[16], pv[16];
  int tem = lmus_atual(&cur);
  int nIni = legacytube_disponivel() ? legacytube_itens_slot(LT_SLOT_INICIO, inicio, 24) : 0;
  int nRec = obterRecentes(rec, 16);
  int nPv = legacytube_disponivel() ? lmus_lista_itens(LM_L_PARAVOCE, pv, 16) : 0;
  char cbuf[640];

  if (modoCelular()) {
    float y = 74.0f - homeScroll;
    float cw = W - lx * 2.0f;
    dTxt(TXT_TITULO3, i18n("Em destaque"), lx, y, 245, 248, 250, 255); y += 34.0f;
    GfxRect hero = { lx, y, cw, fminf(cw * 0.86f, 340.0f) };
    const LtItem *dest = tem ? &cur : (nRec > 0 ? &rec[0] : (nIni > 0 ? &inicio[0] : NULL));
    desenharCapa(hero, 0.08f, dest ? capaDeItem(dest, cbuf, sizeof cbuf) : "", 0);
    gfx_rect(hero, 0, GFX_VEU_CARD, 0, 0, 0, 0.08f, 0, 0, 0, 0.92f);
    dTxt(TXT_CAPTION, i18n("Continuar ouvindo"), hero.x + 20, hero.y + hero.h - 118,
         (int)(palAtual.acento[0]*255), (int)(palAtual.acento[1]*255), (int)(palAtual.acento[2]*255), 255);
    dTxtLim(TXT_TITULO2, dest ? dest->titulo : i18n("Escolha uma música"), hero.x + 20, hero.y + hero.h - 94, hero.w - 40, 250, 252, 252, 255);
    dTxtLim(TXT_BODY, dest ? dest->canal : "LegacyMusic Studio", hero.x + 20, hero.y + hero.h - 58, hero.w - 40, 200, 212, 210, 235);
    desenharPilula((GfxRect){hero.x + 20, hero.y + hero.h - 32, 146, 28},
                   tem ? i18n("Tocando agora") : i18n("Reproduzir"), 1, 0,
                   tem ? ptAba : ptTocarHome, tem ? ST_TOCANDO : 0, tem ? 0 : 1);
    y += hero.h + 26.0f;

    dTxt(TXT_TITULO3, i18n("Recentes"), lx, y, 245, 248, 250, 255); y += 34.0f;
    int mRec = nRec > 4 ? 4 : nRec;
    float rH = fmaxf(64.0f, toqueMin());
    for (int i = 0; i < mRec; i++) {
      GfxRect r = { lx, y, cw, rH };
      gfx_cor(r, 0.22f, 1, 1, 1, 0.06f);
      desenharCapa((GfxRect){r.x + 8, r.y + (rH - 48) * 0.5f, 48, 48}, 0.18f, capaDeItem(&rec[i], cbuf, sizeof cbuf), 0);
      dTxtLim(TXT_BODY, rec[i].titulo, r.x + 66, r.y + rH * 0.18f, r.w - 86, 245, 248, 250, 255);
      dTxtLim(TXT_CAPTION, rec[i].canal, r.x + 66, r.y + rH * 0.56f, r.w - 86, 175, 190, 185, 225);
      alvo(r, NULL, ptTocarHome, i, 1);
      y += rH + 8.0f;
    }

    // Fileira Mixes com rolagem horizontal (3o+ cartao acessivel sem corte!)
    y += 14.0f;
    dTxt(TXT_TITULO3, i18n("Feito para você"), lx, y, 245, 248, 250, 255); y += 34.0f;
    float mw = fmaxf(152.0f, (cw - 14.0f) * 0.48f);
    float mh = mw * 0.80f;
    int nMix = 4;
    float totalMixW = nMix * (mw + 12.0f) - 12.0f;
    mixMaxScroll = totalMixW > cw ? totalMixW - cw : 0.0f;
    if (mixScroll < 0.0f) mixScroll = 0.0f;
    if (mixScroll > mixMaxScroll) mixScroll = mixMaxScroll;
    mixBandY0 = y; mixBandY1 = y + mh;
    gfx_recorte(lx, y - 4, cw, mh + 8);
    for (int i = 0; i < nMix; i++) {
      float mx = lx + i * (mw + 12.0f) - mixScroll;
      if (mx + mw < lx || mx > lx + cw) continue;
      const LtItem *src = (i < nPv) ? &pv[i] : (i < nIni ? &inicio[i] : NULL);
      GfxRect mr = { mx, y, mw, mh };
      desenharCapa(mr, 0.10f, src ? capaDeItem(src, cbuf, sizeof cbuf) : "", 0);
      gfx_rect(mr, 0, GFX_VEU_CARD, 0, 0, 0, 0.10f, 0, 0, 0, 0.85f);
      dTxtLim(TXT_BODY, src ? src->titulo : i18n("Descoberta"), mr.x + 12, mr.y + mr.h - 34, mr.w - 24, 248, 250, 252, 255);
      if (src) {
        float hx0 = fmaxf(mr.x, lx), hx1 = fminf(mr.x + mr.w, lx + cw);
        if (hx1 > hx0 + 4.0f) ponteiro_alvo(hx0, mr.y, hx1 - hx0, mr.h, NULL, ptTocarHome, i, (i < nPv) ? 2 : 0);
      }
    }
    gfx_sem_recorte();
    homeMaxScroll = fmaxf(0.0f, (y + homeScroll + mh + 180.0f) - H);
    return;
  }

  // --- TV Home ---
  float y = 104.0f;
  float availW = W - lx - 48.0f;
  float heroW = availW * 0.44f;
  if (heroW < 420.0f) heroW = 420.0f;
  float heroH = fminf(H - 360.0f, 430.0f);
  if (heroH < 280.0f) heroH = 280.0f;
  GfxRect hero = { lx, y, heroW, heroH };
  const LtItem *dest = tem ? &cur : (nRec > 0 ? &rec[0] : (nIni > 0 ? &inicio[0] : NULL));
  int focHero = (zona == ST_Z_CONTEUDO && focoIdx == 0);
  desenharCapa(hero, 0.06f, dest ? capaDeItem(dest, cbuf, sizeof cbuf) : "", focHero);
  gfx_rect(hero, 0, GFX_VEU_CARD, 0, 0, 0, 0.06f, 0, 0, 0, 0.92f);
  dTxt(TXT_CAPTION, i18n("Continuar ouvindo"), hero.x + 28, hero.y + hero.h - 148,
       (int)(palAtual.acento[0]*255), (int)(palAtual.acento[1]*255), (int)(palAtual.acento[2]*255), 255);
  dTxtLim(TXT_TITULO1, dest ? dest->titulo : i18n("Escolha uma música"), hero.x + 28, hero.y + hero.h - 120, hero.w - 56, 250, 252, 252, 255);
  dTxtLim(TXT_BODY, dest ? dest->canal : "LegacyMusic Studio", hero.x + 28, hero.y + hero.h - 62, hero.w - 56, 200, 212, 210, 235);
  alvo(hero, NULL, tem ? ptAba : ptTocarHome, tem ? ST_TOCANDO : 0, tem ? 0 : 1);

  float rx = lx + heroW + 32.0f;
  float rw = W - rx - 48.0f;
  dTxt(TXT_TITULO3, i18n("Recentes"), rx, y - 4, 245, 248, 250, 255);
  homeRecVisiveis = 0;
  int mRec = nRec > 5 ? 5 : nRec;
  for (int i = 0; i < mRec; i++) {
    GfxRect rr = { rx, y + 36.0f + i * 76.0f, rw, 66 };
    if (rr.y + rr.h > y + heroH + 10) break;
    int foc = (zona == ST_Z_CONTEUDO && focoIdx == 1 + i);
    gfx_cor(rr, 0.22f, 1, 1, 1, foc ? 0.16f : 0.06f);
    if (foc) gfx_anel_fora(rr, 0.22f, 2.5f, 2.5f, 1, 1, 1, 0.96f);
    desenharCapa((GfxRect){rr.x + 8, rr.y + 8, 50, 50}, 0.16f, capaDeItem(&rec[i], cbuf, sizeof cbuf), 0);
    dTxtLim(TXT_BODY, rec[i].titulo, rr.x + 70, rr.y + 10, rr.w - 92, 245, 248, 250, 255);
    dTxtLim(TXT_CAPTION, rec[i].canal, rr.x + 70, rr.y + 36, rr.w - 92, 175, 190, 185, 225);
    alvo(rr, NULL, ptTocarHome, i, 1);
    homeRecVisiveis++;
  }

  float my = y + heroH + 30.0f;
  dTxt(TXT_TITULO3, i18n("Feito para você"), lx, my, 245, 248, 250, 255);
  my += 36.0f;
  int nMix = (nPv > 0) ? (nPv < 5 ? nPv : 5) : (nIni > 1 ? (nIni - 1 < 5 ? nIni - 1 : 5) : 0);
  homeMixVisiveis = nMix;
  float gap = 18.0f;
  float mw = (availW - gap * 4.0f) / 5.0f;
  float mh = fminf(H - my - 36.0f, mw * 0.72f);
  if (mh < 120.0f) mh = 120.0f;
  for (int i = 0; i < nMix; i++) {
    const LtItem *src = (nPv > 0) ? &pv[i] : &inicio[i + 1];
    GfxRect mr = { lx + i * (mw + gap), my, mw, mh };
    int foc = (zona == ST_Z_CONTEUDO && focoIdx == 6 + i);
    desenharCapa(mr, 0.08f, capaDeItem(src, cbuf, sizeof cbuf), foc);
    gfx_rect(mr, 0, GFX_VEU_CARD, 0, 0, 0, 0.08f, 0, 0, 0, 0.85f);
    dTxtLim(TXT_BODY, src->titulo, mr.x + 14, mr.y + mr.h - 48, mr.w - 28, 248, 250, 252, 255);
    dTxtLim(TXT_CAPTION, src->canal, mr.x + 14, mr.y + mr.h - 24, mr.w - 28, 180, 198, 192, 225);
    alvo(mr, NULL, ptTocarHome, nPv > 0 ? i : (i + 1), nPv > 0 ? 2 : 0);
  }
}

// --- Tela Explorar ---------------------------------------------------------------
static void desenharExplorar(float W, float H) {
  float lx = x0();
  float y = modoCelular() ? 76.0f : 108.0f;
  float availW = W - lx - (modoCelular() ? 24.0f : 48.0f);

  dTxt(TXT_TITULO3, i18n("Humores e gêneros"), lx, y, 245, 248, 250, 255);
  y += 38.0f;
  const char *moods[8] = {
    i18n("Calmo"), i18n("Foco"), i18n("Treino"), i18n("Festa"),
    i18n("Acústico"), "Jazz", "Lo-Fi", i18n("Clássicos")
  };
  static const float MC[8][3] = {
    {0.18f, 0.56f, 0.52f}, {0.22f, 0.44f, 0.72f}, {0.78f, 0.30f, 0.28f}, {0.68f, 0.28f, 0.66f},
    {0.72f, 0.48f, 0.24f}, {0.32f, 0.36f, 0.64f}, {0.42f, 0.30f, 0.62f}, {0.44f, 0.50f, 0.38f}
  };
  int cols = modoCelular() ? 2 : 4;
  float gap = 14.0f;
  float mw = (availW - gap * (cols - 1)) / cols;
  float mh = modoCelular() ? fmaxf(66.0f, toqueMin()) : 82.0f;
  for (int i = 0; i < 8; i++) {
    int c = i % cols, r = i / cols;
    GfxRect mr = { lx + c * (mw + gap), y + r * (mh + gap), mw, mh };
    int foc = (zona == ST_Z_CONTEUDO && focoIdx == i);
    gfx_cor(mr, 0.22f, MC[i][0] * 0.55f, MC[i][1] * 0.55f, MC[i][2] * 0.55f, 0.92f);
    gfx_cor((GfxRect){mr.x, mr.y, 7.0f, mr.h}, 0.5f, MC[i][0], MC[i][1], MC[i][2], 0.98f);
    if (foc) gfx_anel_fora(mr, 0.22f, 2.5f, 2.5f, 1, 1, 1, 0.96f);
    else gfx_anel(mr, 0.22f, 1.0f, 1, 1, 1, 0.14f);
    dTxtLim(TXT_TITULO3, moods[i], mr.x + 22, mr.y + (mr.h - 28) * 0.5f, mr.w - 34, 248, 250, 252, 255);
    alvo(mr, NULL, ptMood, i, 0);
  }
  y += (8 / cols) * (mh + gap) + 22.0f;

  dTxt(TXT_TITULO3, i18n("Em alta"), lx, y, 245, 248, 250, 255);
  y += 38.0f;
  if (!legacytube_disponivel()) {
    dTxt(TXT_BODY, i18n("Catálogo online disponível no Android; use Biblioteca ou Meu servidor."), lx, y + 6, 185, 198, 195, 230);
    return;
  }
  LtItem emAlta[12];
  int nA = legacytube_itens_slot(LT_SLOT_INICIO, emAlta, 12);
  int ac = modoCelular() ? 2 : 5;
  float aw = (availW - gap * (ac - 1)) / ac;
  if (aw > 235.0f) aw = 235.0f;
  for (int i = 0; i < nA && i < ac; i++) {
    GfxRect cr = { lx + i * (aw + gap), y, aw, aw };
    if (cr.y + cr.h + 44 > H - (modoCelular() ? 150.0f : 28.0f)) break;
    int foc = (zona == ST_Z_CONTEUDO && focoIdx == 8 + i);
    desenharCapa(cr, 0.08f, emAlta[i].capa, foc);
    dTxtLim(TXT_BODY, emAlta[i].titulo, cr.x, cr.y + cr.h + 6, cr.w, 242, 245, 248, 255);
    dTxtLim(TXT_CAPTION, emAlta[i].canal, cr.x, cr.y + cr.h + 30, cr.w, 175, 190, 185, 225);
    alvo((GfxRect){cr.x, cr.y, cr.w, cr.h + 48}, NULL, ptTocarHome, i, 0);
  }
}

// --- Biblioteca Hi-Res & Meu servidor --------------------------------------------
static void desenharBiblioteca(float W, float H) {
  atualizarLibCache();
  int fEf = fonteEfetiva();
  int nTot = 0, nUsb = 0, nDisp = 0, nServ = 0;
  lmstudio_lib_contagens(&nTot, &nUsb, &nDisp, &nServ);
  LmsServidorCfg sc; lmstudio_lib_servidor_obter(&sc);
  int permOk = lmstudio_lib_permissao_audio();

  float lx = x0();
  float gx = lx, gy = modoCelular() ? 76.0f : 108.0f;
  float gw = W - lx - (modoCelular() ? 24.0f : 48.0f);

  if (!modoCelular()) {
    float sw = 296.0f;
    dTxt(TXT_CAPTION, i18n("FONTES"), lx, gy, 160, 178, 172, 230);
    const char *fNomes[4] = { i18n("Todas as músicas"), i18n("Pendrive USB"), i18n("Este aparelho"),
                              sc.nome[0] ? sc.nome : i18n("Meu servidor") };
    int fCnt[4] = { nTot, nUsb, nDisp, nServ };
    for (int i = 0; i < 4; i++) {
      GfxRect sr = { lx, gy + 30.0f + i * 54.0f, sw, 46 };
      int ativa = (fEf == i);
      int foc = (zona == ST_Z_FONTES && focoIdx == i);
      gfx_cor(sr, 0.26f, ativa ? palAtual.acento[0] : 1, ativa ? palAtual.acento[1] : 1,
              ativa ? palAtual.acento[2] : 1, ativa ? 0.22f : (foc ? 0.14f : 0.04f));
      if (foc) gfx_anel_fora(sr, 0.26f, 2.5f, 2.5f, 1, 1, 1, 0.96f);
      dTxtLim(TXT_BODY, fNomes[i], sr.x + 16, sr.y + 10, sr.w - 78, 245, 248, 250, 255);
      char cnt[16]; snprintf(cnt, sizeof cnt, "%d", fCnt[i]);
      dTxt(TXT_CAPTION, cnt, sr.x + sr.w - 52, sr.y + 12, 175, 195, 188, 230);
      alvo(sr, NULL, ptFonte, i, 0);
    }
    GfxRect addR = { lx, gy + 30.0f + 4 * 54.0f + 8.0f, sw, 44 };
    desenharPilula(addR, i18n("+ Adicionar pasta USB"), 0, zona == ST_Z_FONTES && focoIdx == 4, ptEscolherPasta, 0, 0);

    GfxRect card = { lx, addR.y + 62.0f, sw, 176 };
    gfx_cor(card, 0.14f, 1, 1, 1, 0.06f);
    gfx_anel(card, 0.14f, 1.0f, 1, 1, 1, 0.14f);
    dTxtLim(TXT_BODY, i18n("Conectar ao meu servidor"), card.x + 16, card.y + 14, card.w - 32, 245, 248, 250, 255);
    dTxtLim(TXT_CAPTION, sc.conectado ? sc.url : "Navidrome · Jellyfin · Subsonic", card.x + 16, card.y + 44, card.w - 32, 175, 195, 188, 225);
    desenharPilula((GfxRect){card.x + 16, card.y + 80, card.w - 32, 38},
                   sc.url[0] ? i18n("Editar servidor") : i18n("Conectar"), 1,
                   zona == ST_Z_FONTES && focoIdx == 5, ptSrvModal, 0, 0);
    if (sc.url[0]) {
      desenharPilula((GfxRect){card.x + 16, card.y + 126, card.w - 32, 36},
                     i18n("Desconectar"), 0, zona == ST_Z_FONTES && focoIdx == 6, ptSrvDesconectar, 0, 0);
    }

    gx = lx + sw + 34.0f;
    gw = W - gx - 48.0f;
  } else {
    const char *fNomes[4] = { i18n("Todas"), "USB", i18n("Aparelho"), i18n("Servidor") };
    float px = lx;
    float ph = fmaxf(38.0f, toqueMin());
    for (int i = 0; i < 4; i++) {
      float pw = fmaxf(74.0f, largTxt(TXT_BODY, fNomes[i]) + 26.0f);
      if (px + pw > W - 16) break;
      desenharPilula((GfxRect){px, gy, pw, ph}, fNomes[i], fEf == i, 0, ptFonte, i, 0);
      px += pw + 8.0f;
    }
    gy += ph + 10.0f;
    GfxRect scCard = { lx, gy, gw, fmaxf(58.0f, toqueMin()) };
    gfx_cor(scCard, 0.20f, 1, 1, 1, 0.07f);
    gfx_anel(scCard, 0.20f, 1.0f, 1, 1, 1, 0.14f);
    dTxtLim(TXT_BODY, sc.nome[0] ? sc.nome : i18n("Conectar ao meu servidor"), scCard.x + 14, scCard.y + 8, scCard.w - 140, 245, 248, 250, 255);
    dTxtLim(TXT_CAPTION, sc.conectado ? sc.url : "Navidrome · Jellyfin · Subsonic", scCard.x + 14, scCard.y + 32, scCard.w - 140, 175, 195, 188, 225);
    desenharPilula((GfxRect){scCard.x + scCard.w - 118, scCard.y + (scCard.h - 38) * 0.5f, 106, 38}, i18n("Configurar"), 1, 0, ptSrvModal, 0, 0);
    gy += scCard.h + 10.0f;
  }
  libGwCache = gw;

  // Pilulas de filtro + Ordenar (registra quantas couberam para Minor H!)
  const char *sortNm[3] = { i18n("Recentes"), "A–Z", i18n("Qualidade") };
  char sortLbl[64];
  snprintf(sortLbl, sizeof sortLbl, "%s · %s", i18n("Ordenar"), sortNm[libSort]);
  const char *filtros[6] = { i18n("Álbuns"), i18n("Artistas"), i18n("Pastas"), i18n("Playlists"), i18n("Só Hi-Res"), sortLbl };
  float fx = gx, fh = fmaxf(38.0f, toqueMin());
  nFiltrosVisiveis = 0;
  for (int i = 0; i < 6; i++) {
    float fw = largTxt(TXT_BODY, filtros[i]) + 30.0f;
    if (fw < 88.0f) fw = 88.0f;
    if (fx + fw > gx + gw + 4.0f) break;
    int ativa = (i < 4 && libFiltro == i) || (i == 4 && libSoHiRes);
    int foc = (zona == ST_Z_FILTROS && focoIdx == i);
    desenharPilula((GfxRect){fx, gy, fw, fh}, filtros[i], ativa, foc, ptLibFiltro, i, 0);
    fx += fw + 10.0f;
    nFiltrosVisiveis++;
  }
  gy += fh + 14.0f;

  // Banner de permissao de audio (alcancavel por D-pad na zona ST_Z_CONTEUDO com focoIdx == -1 ou 0 quando vazio!)
  int mostraPerm = (!permOk && fEf != LMS_FONT_SERV);
  if (mostraPerm) {
    GfxRect pb = { gx, gy, gw, 78 };
    gfx_cor(pb, 0.18f, palAtual.acento[0] * 0.25f, palAtual.acento[1] * 0.25f, palAtual.acento[2] * 0.25f, 0.92f);
    gfx_anel(pb, 0.18f, 1.2f, palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.55f);
    dTxtLim(TXT_BODY, i18n("Permita acesso ao áudio local para ver suas músicas FLAC/MP3."), pb.x + 16, pb.y + 12, pb.w - 220, 245, 248, 250, 255);
    dTxtLim(TXT_CAPTION, i18n("Para pendrives USB e arquivos .cue, use também + Adicionar pasta USB."), pb.x + 16, pb.y + 42, pb.w - 220, 185, 205, 198, 235);
    int focPerm = (zona == ST_Z_CONTEUDO && focoIdx == -1);
    desenharPilula((GfxRect){pb.x + pb.w - 196, pb.y + 18, 180, 42}, i18n("Permitir áudio"), 1, focPerm, ptPermAudio, 0, 0);
    gy += 92.0f;
  }

  float areaH = H - gy - (modoCelular() ? 160.0f : 28.0f);
  if (areaH < 120.0f) areaH = 120.0f;

  int nItens = (libFiltro == 3) ? plCacheN : libGruposN;
  if (nItens == 0) {
    const char *msg = (lmstudio_lib_estado_local() == LT_CARREGANDO || lmstudio_lib_estado_servidor() == LT_CARREGANDO)
                      ? i18n("Escaneando biblioteca...") : i18n("Nenhuma faixa encontrada nesta fonte.");
    dTxt(TXT_BODY, msg, gx, gy + 20, 185, 200, 195, 235);
    int focRescan = (zona == ST_Z_CONTEUDO && focoIdx == 0);
    desenharPilula((GfxRect){gx, gy + 64, 210, 42}, i18n("Escanear novamente"), 0, focRescan, ptEscanearLocal, 0, 0);
    libMaxScroll = 0.0f;
    return;
  }

  if (zona == ST_Z_CONTEUDO) {
    if (focoIdx < (mostraPerm ? -1 : 0)) focoIdx = mostraPerm ? -1 : 0;
    if (focoIdx >= nItens) focoIdx = nItens - 1;
  }

  int cols = libCols(gw);
  float gap = 18.0f;
  float cw = (gw - gap * (cols - 1)) / cols;
  float ch = cw + 58.0f;
  float plRowH = fmaxf(64.0f, toqueMin() + 8.0f);
  int linhas = (nItens + cols - 1) / cols;
  float totalH = (libFiltro == 3) ? nItens * plRowH : linhas * (ch + gap);
  libMaxScroll = totalH > areaH ? totalH - areaH : 0.0f;

  // MUST A: acompanha o foco APENAS quando focoMudou foi disparado pelo D-pad!
  if (focoMudou && zona == ST_Z_CONTEUDO && focoIdx >= 0) {
    float alvoY = (libFiltro == 3) ? focoIdx * plRowH : (focoIdx / cols) * (ch + gap);
    float itemH = (libFiltro == 3) ? plRowH : ch;
    if (alvoY < libScroll) libScroll = alvoY;
    if (alvoY + itemH > libScroll + areaH) libScroll = alvoY + itemH - areaH;
    focoMudou = 0;
  }
  if (libScroll < 0.0f) libScroll = 0.0f;
  if (libScroll > libMaxScroll) libScroll = libMaxScroll;

  gfx_recorte(gx - 6, gy - 4, gw + 12, areaH + 8);
  char cbuf[640];
  if (libFiltro == 3) {
    // Playlists reais (.m3u / .m3u8 / .pls) analisadas com lms_playlist_parse!
    for (int i = 0; i < plCacheN; i++) {
      float ry = gy + i * plRowH - libScroll;
      if (ry + plRowH < gy || ry > gy + areaH) continue;
      GfxRect r = { gx, ry, gw, plRowH - 8.0f };
      int foc = (zona == ST_Z_CONTEUDO && focoIdx == i);
      gfx_cor(r, 0.22f, 1, 1, 1, foc ? 0.16f : 0.06f);
      if (foc) gfx_anel_fora(r, 0.22f, 2.0f, 2.0f, 1, 1, 1, 0.94f);
      char sub[48]; snprintf(sub, sizeof sub, "%d", plCache[i].nItens);
      dTxtLim(TXT_BODY, plCache[i].nome, r.x + 16, r.y + r.h * 0.22f, r.w - 110, 245, 248, 250, 255);
      dTxt(TXT_CAPTION, sub, r.x + r.w - 72, r.y + r.h * 0.34f,
           (int)(palAtual.acento[0]*255), (int)(palAtual.acento[1]*255), (int)(palAtual.acento[2]*255), 255);
      ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, gy, gy + areaH, NULL, ptPlaylistLib, i, 0);
    }
  } else {
    for (int i = 0; i < libGruposN; i++) {
      int col = i % cols, row = i / cols;
      float cx = gx + col * (cw + gap);
      float cy = gy + row * (ch + gap) - libScroll;
      if (cy + ch < gy || cy > gy + areaH) continue;
      int foc = (zona == ST_Z_CONTEUDO && focoIdx == i);
      GfxRect cr = { cx, cy, cw, cw };
      const char *curl = lmstudio_lib_capa_url(libGrupos[i].primeiroId, cbuf, sizeof cbuf) ? cbuf : "";
      desenharCapa(cr, 0.08f, curl, foc);
      if (libGrupos[i].badge[0]) {
        float bw = fminf(cw - 20.0f, largTxt(TXT_CAPTION, libGrupos[i].badge) + 18.0f);
        GfxRect br = { cr.x + 10, cr.y + cr.h - 32, bw, 22 };
        gfx_cor(br, 0.35f, palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.94f);
        dTxtC(TXT_CAPTION, libGrupos[i].badge, br.x + br.w * 0.5f, br.y + br.h * 0.5f, br.w - 8, 12, 24, 20, 255);
      }
      dTxtLim(TXT_BODY, libGrupos[i].chave, cx, cy + cw + 8, cw, 245, 248, 250, 255);
      dTxtLim(TXT_CAPTION, libGrupos[i].sub, cx, cy + cw + 32, cw, 175, 190, 185, 225);
      ponteiro_alvo_faixa(cx, cy, cw, ch, gy, gy + areaH, NULL, ptGrupoLib, i, 0);
    }
  }
  gfx_sem_recorte();
}

// --- Now Playing: 3 Skins + D-pad seek na barra de progresso ---------------------
static void desenharSkinSeletor(float W) {
  int skin = ajustes_lm_skin();
  float ilhaX = ajustes_ilha_x() / lmEsc();
  float dir = (!modoCelular() && ilhaX > W * 0.6f) ? ilhaX - 18.0f : W - 36.0f;
  float sw = modoCelular() ? 250.0f : 312.0f;
  GfxRect pill = { dir - sw, modoCelular() ? 22.0f : 32.0f, sw, 40.0f };
  gfx_cor(pill, 0.5f, 1, 1, 1, 0.09f);
  gfx_anel(pill, 0.5f, 1.0f, 1, 1, 1, 0.16f);
  const char *sN[3] = { i18n("Padrão"), i18n("Vinil"), i18n("Pôster") };
  float bw = pill.w / 3.0f;
  for (int i = 0; i < 3; i++) {
    GfxRect br = { pill.x + i * bw + 3, pill.y + 3, bw - 6, pill.h - 6 };
    int ativa = (skin == i);
    int foc = (zona == ST_Z_TOPO && cursorTopo == i);
    if (ativa) gfx_cor(br, 0.5f, palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.96f);
    if (foc) gfx_anel_fora(br, 0.5f, 2.0f, 2.0f, 1, 1, 1, 0.96f);
    dTxtC(TXT_CAPTION, sN[i], br.x + br.w * 0.5f, br.y + br.h * 0.5f, br.w - 8,
          ativa ? 12 : 220, ativa ? 24 : 230, ativa ? 20 : 235, 255);
    alvo(br, NULL, ptSkin, i, 0);
  }
}

static void desenharTocando(float W, float H) {
  LtItem cur;
  int tem = lmus_atual(&cur);
  int skin = ajustes_lm_skin();
  int red = animRed();
  double pos = lmus_pos(), dur = lmus_dur();
  char cbuf[640];
  const char *curl = tem ? capaDeItem(&cur, cbuf, sizeof cbuf) : "";
  char codec[16] = "", origem[96] = "", badge[64] = "", badgeLongo[96] = "";
  int bits = 0, hz = 0, kbps = 0;
  if (lmus_audio_detalhe(codec, sizeof codec, &bits, &hz, &kbps, origem, sizeof origem)) {
    lms_badge_qualidade(codec, bits, hz, kbps, 2, 0, badge, sizeof badge);
    lms_badge_qualidade(codec, bits, hz, kbps, 2, 1, badgeLongo, sizeof badgeLongo);
  }
  char tPos[16], tDur[16];
  fmtTempo(pos, tPos, sizeof tPos);
  fmtTempo(dur, tDur, sizeof tDur);
  int tocando = (lmus_estado() == LM_TOCANDO);

  desenharSkinSeletor(W);
  desenharPilula((GfxRect){x0(), modoCelular() ? 22.0f : 32.0f, 112.0f, 40.0f}, i18n("Voltar"), 0, 0, ptAba, abaAnterior, 0);

  if (skin == 1 && !retrato()) {
    const LmsVinil *v = &LMS_VINIL[ajustes_lm_vinil() % LMS_VINIL_N];
    float d = fminf(H * 0.72f, W * 0.40f);
    float slideOff = red ? 0.0f : (1.0f - vinilSlide) * -120.0f;
    float cx = x0() + d * 0.54f + slideOff;
    float cy = H * 0.53f;
    GfxRect disc = { cx - d * 0.5f, cy - d * 0.5f, d, d };

    gfx_rect((GfxRect){disc.x - 28, disc.y - 28, disc.w + 56, disc.h + 56}, 0, GFX_SOMBRA, 0.5f, 0, 0, 0.5f,
             v->ar, v->ag, v->ab, 0.42f);
    gfx_cor(disc, 0.5f, v->r, v->g, v->b, 0.62f);
    gfx_anel(disc, 0.5f, 2.2f, v->gr, v->gg, v->gb, 0.55f);
    for (int g = 1; g <= 10; g++) {
      float f = 0.40f + g * 0.056f, gd = d * f;
      gfx_anel((GfxRect){cx - gd * 0.5f, cy - gd * 0.5f, gd, gd}, 0.5f, 1.0f,
               v->gr, v->gg, v->gb, (g % 2 == 0) ? 0.24f : 0.11f);
    }
    gfx_arco(disc, d * 0.28f, 0.06f, 0.10f, 1, 1, 1, 0.14f);
    gfx_arco(disc, d * 0.28f, 0.56f, 0.10f, 1, 1, 1, 0.11f);

    float ld = d * 0.36f;
    GfxRect lbl = { cx - ld * 0.5f, cy - ld * 0.5f, ld, ld };
    GLuint tCapa = curl[0] ? tex_obter_larg(curl, ld) : 0;
    if (!red) gfx_girar(vinilAng, cx, cy);
    if (tCapa) gfx_rect(lbl, tCapa, GFX_AVATAR, 0, 0, 0, 0.5f, 1, 1, 1, 1.0f);
    else gfx_cor(lbl, 0.5f, v->ar * 0.5f, v->ag * 0.5f, v->ab * 0.5f, 0.95f);
    if (!red) gfx_sem_girar();
    gfx_anel(lbl, 0.5f, 2.0f, 0, 0, 0, 0.55f);
    gfx_cor((GfxRect){cx - 8, cy - 8, 16, 16}, 0.5f, 0.85f, 0.88f, 0.90f, 0.95f);

    float pivX = cx + d * 0.44f, pivY = cy - d * 0.40f;
    gfx_cor((GfxRect){pivX - 30, pivY - 30, 60, 60}, 0.5f, 0.10f, 0.12f, 0.13f, 0.92f);
    gfx_cor((GfxRect){pivX - 18, pivY - 18, 36, 36}, 0.5f, 0.82f, 0.86f, 0.88f, 0.96f);
    float ang = 0.28f + bracoT * 0.24f, armLen = d * 0.62f;
    float tipX = pivX - sinf(ang) * armLen, tipY = pivY + cosf(ang) * armLen;
    for (int s = 0; s < 16; s++) {
      float t = s / 15.0f;
      float px = pivX + (tipX - pivX) * t, py = pivY + (tipY - pivY) * t;
      gfx_cor((GfxRect){px - 4.5f, py - 4.5f, 9.0f, 9.0f}, 0.5f, 0.86f, 0.90f, 0.92f, 0.95f);
    }
    gfx_cor((GfxRect){tipX - 10, tipY - 6, 20, 32}, 0.28f, 0.14f, 0.16f, 0.18f, 0.98f);

    float rx = cx + d * 0.58f, rw = W - rx - 48.0f;
    if (rw < 360.0f) { rx = W * 0.48f; rw = W - rx - 36.0f; }
    float ry = H * 0.22f;
    dTxtLim(TXT_CAPTION, origem[0] ? origem : "LegacyMusic Studio", rx, ry, rw,
            (int)(palAtual.acento[0]*255), (int)(palAtual.acento[1]*255), (int)(palAtual.acento[2]*255), 255);
    dTxtLim(TXT_TITULO1, tem ? cur.titulo : i18n("Nada tocando"), rx, ry + 26, rw, 238, 252, 245, 255);
    dTxtLim(TXT_TITULO3, tem ? cur.canal : "", rx, ry + 86, rw, 195, 210, 206, 235);

    const LmLetra *let = tem ? lmletra_de(cur.id) : NULL;
    if (let && let->sincronizada && let->n > 0) {
      int offMs = lmstudio_lib_offset_obter(cur.id);
      int idxL = lmletra_linha_em(let->linhas, let->n, (int)(pos * 1000.0) + offMs);
      if (idxL >= 0) {
        char lbuf[260]; const char *raw = let->texto + let->linhas[idxL].off;
        if (ajustes_lm_romanizar()) { lms_romanizar(raw, lbuf, sizeof lbuf); raw = lbuf; }
        dTxtLim(TXT_TITULO3, raw, rx, ry + 132, rw, 245, 250, 248, 245);
        alvo((GfxRect){rx, ry + 126, rw, 36}, NULL, ptCtrl, 6, 0);
      }
    }

    float cyB = ry + 216.0f;
    const char *ic[6] = { "⏮", tocando ? "❚❚" : "▶", "⏭", "♥", "≡", "◎" };
    int acs[6] = { 0, 1, 2, 3, 4, 5 };
    for (int i = 0; i < 6; i++)
      desenharBotaoCirc(rx + 28 + i * 70.0f, cyB, i == 1 ? 64.0f : 52.0f, ic[i], i == 1,
                        zona == ST_Z_CONTROLES && focoIdx == i, ptCtrl, acs[i], 0);

    float py = cyB + 64.0f;
    if (badgeLongo[0]) {
      GfxRect hr = { rx, py, 72, 24 };
      gfx_cor(hr, 0.35f, palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.96f);
      dTxtC(TXT_CAPTION, "HI-RES", hr.x + hr.w * 0.5f, hr.y + hr.h * 0.5f, 0, 12, 24, 20, 255);
      dTxtLim(TXT_CAPTION, badgeLongo, rx + 84, py + 2, rw - 84, 225, 235, 232, 240);
    }
    desenharBarraProgresso((GfxRect){rx + 56, py + 44, rw - 112, 8}, pos, dur, 1, zona == ST_Z_BARRA);
    dTxt(TXT_CAPTION, tPos, rx, py + 37, 190, 204, 200, 230);
    dTxt(TXT_CAPTION, tDur, rx + rw - 46, py + 37, 190, 204, 200, 230);

    float by = H - 96.0f, bw = fminf(176.0f, (rw - 24.0f) / 3.0f);
    desenharPilula((GfxRect){rx, by, bw, 46}, i18n("Letras"), lyricsSheet, zona == ST_Z_CONTROLES && focoIdx == 6, ptCtrl, 6, 0);
    desenharPilula((GfxRect){rx + bw + 12, by, bw, 46}, i18n("Equalizador"), 0, zona == ST_Z_CONTROLES && focoIdx == 7, ptCtrl, 4, 0);
    desenharPilula((GfxRect){rx + (bw + 12) * 2, by, bw, 46}, i18n("Fila"), 0, zona == ST_Z_CONTROLES && focoIdx == 8, ptCtrl, 7, 0);
    return;
  }

  if (skin == 2) {
    float artW = modoCelular() ? W : W * 0.54f;
    float artH = modoCelular() ? H * 0.46f : H;
    desenharCapa((GfxRect){0, 0, artW, artH}, 0.0f, curl, 0);
    if (!modoCelular()) {
      for (int s = 0; s < 12; s++) {
        float t = (s + 1) / 12.0f, fw = artW * 0.34f / 12.0f;
        gfx_cor((GfxRect){artW * 0.66f + s * fw, 0, fw + 1.5f, artH}, 0,
                palAtual.fundo[0], palAtual.fundo[1], palAtual.fundo[2], t * t);
      }
    }
    gfx_rect((GfxRect){0, artH * 0.45f, artW, artH * 0.55f}, 0, GFX_VEU_BAIXO, 0, 0, 0, 0,
             palAtual.fundo[0], palAtual.fundo[1], palAtual.fundo[2], 1.0f);

    float arcW = modoCelular() ? W - 48.0f : artW * 0.84f;
    float arcX = modoCelular() ? 24.0f : x0();
    float arcY = modoCelular() ? artH - 36.0f : H - 150.0f;
    float frac = dur > 0.5 ? (float)(pos / dur) : 0.0f;
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    if (zona == ST_Z_BARRA)
      gfx_anel_fora((GfxRect){arcX - 8, arcY - 42, arcW + 16, 92}, 0.25f, 2.0f, 2.5f, 1, 1, 1, 0.94f);
    int bars = 18;
    for (int i = 0; i < bars; i++) {
      float u = i / (float)(bars - 1);
      float bx = arcX + u * arcW;
      float arch = sinf(u * (float)M_PI) * 34.0f, by = arcY - arch;
      float energia = (red || !tocando) ? 0.0f : (0.35f + 0.65f * fabsf(sinf(vizFase * 3.1f + i * 0.72f)));
      float bh = 10.0f + energia * 32.0f;
      int passou = (u <= frac);
      gfx_cor((GfxRect){bx - 3.0f, by + 12.0f, 6.0f, bh}, 0.5f,
              passou ? palAtual.acento[0] : 1.0f, passou ? palAtual.acento[1] : 1.0f,
              passou ? palAtual.acento[2] : 1.0f, passou ? 0.92f : 0.25f);
      gfx_cor((GfxRect){bx - arcW / (bars * 2.0f), by, arcW / bars + 2.0f, 5.0f}, 0.5f,
              passou ? palAtual.acento[0] : 1.0f, passou ? palAtual.acento[1] : 1.0f,
              passou ? palAtual.acento[2] : 1.0f, passou ? 0.96f : 0.22f);
      if (dur > 1.0) ponteiro_alvo(bx - 16, by - 20, 32, 64, NULL, ptBuscarBarra, (int)(u * 1000.0f), 0);
    }
    float phX = arcX + frac * arcW, phY = arcY - sinf(frac * (float)M_PI) * 34.0f;
    gfx_cor((GfxRect){phX - 9, phY - 7, 18, 18}, 0.5f, 1, 1, 1, 0.98f);
    dTxt(TXT_CAPTION, tPos, arcX, arcY + 46, 220, 232, 228, 235);
    dTxt(TXT_CAPTION, tDur, arcX + arcW - 44, arcY + 46, 220, 232, 228, 235);

    float lxP = modoCelular() ? 24.0f : artW + 24.0f;
    float lwP = W - lxP - 36.0f;
    float lyP = modoCelular() ? artH + 22.0f : 148.0f;

    const LmLetra *let = tem ? lmletra_de(cur.id) : NULL;
    int offMs = tem ? lmstudio_lib_offset_obter(cur.id) : 0;
    if (let && let->n > 0) {
      int posMs = (int)(pos * 1000.0) + offMs;
      int curL = let->sincronizada ? lmletra_linha_em(let->linhas, let->n, posMs) : 0;
      if (curL < 0) curL = 0;
      int rom = ajustes_lm_romanizar();
      if (curL > 0) {
        char prev[240]; const char *r = let->texto + let->linhas[curL - 1].off;
        if (rom) { lms_romanizar(r, prev, sizeof prev); r = prev; }
        dTxtLim(TXT_TITULO3, r, lxP, lyP, lwP, 180, 198, 194, 150);
      }
      char ativo[260];
      const char *rawAt = let->texto + let->linhas[curL].off;
      if (rom) { lms_romanizar(rawAt, ativo, sizeof ativo); rawAt = ativo; }
      float progPal = 1.0f;
      if (!red && let->sincronizada) {
        int achouPal = 0;
        if (!rom && let->palavras && let->nPalavras > 0) {
          int loff = let->linhas[curL].off, lenAt = (int)strlen(rawAt), ateByte = 0;
          for (int p = 0; p < let->nPalavras; p++) {
            if (let->palavras[p].linhaOff == loff) {
              achouPal = 1;
              if (posMs >= let->palavras[p].ms) ateByte = let->palavras[p].fim;
            }
          }
          if (achouPal && lenAt > 0) progPal = (float)ateByte / (float)lenAt;
        }
        if (!achouPal) {
          int iniMs = let->linhas[curL].ms;
          int proxMs = (curL + 1 < let->n) ? let->linhas[curL + 1].ms : iniMs + 3500;
          int span = proxMs > iniMs + 300 ? proxMs - iniMs : 3500;
          progPal = (float)(posMs - iniMs) / (float)span;
        }
        if (progPal < 0.0f) progPal = 0.0f;
        if (progPal > 1.0f) progPal = 1.0f;
      }
      float kY = lyP + 46.0f;
      TxtLinha lBase = txt_linha_corta(TXT_TITULO1, rawAt, 200, 220, 214, 120, lwP);
      txt_desenhar(lBase, lxP, kY);
      if (progPal > 0.01f && lBase.w > 1.0f) {
        gfx_recorte(lxP, kY - 4, lBase.w * progPal, lBase.h + 8);
        txt_desenhar(txt_linha_corta(TXT_TITULO1, rawAt, 252, 255, 254, 255, lwP), lxP, kY);
        gfx_sem_recorte();
      }
      if (curL + 1 < let->n) {
        char nxt[240]; const char *r = let->texto + let->linhas[curL + 1].off;
        if (rom) { lms_romanizar(r, nxt, sizeof nxt); r = nxt; }
        dTxtLim(TXT_TITULO3, r, lxP, kY + fmaxf(86.0f, lBase.h + 18.0f), lwP, 180, 198, 194, 155);
      }
    } else {
      dTxt(TXT_BODY, i18n("Sem letra sincronizada para esta música"), lxP, lyP + 40, 185, 200, 196, 210);
    }

    float pyL = lyP + 210.0f;
    float pH = fmaxf(38.0f, toqueMin());
    float opW = fmaxf(52.0f, toqueMin());
    float gapP = 10.0f;
    float cxP = lxP;
    char offStr[48]; snprintf(offStr, sizeof offStr, "%s %+.1fs", i18n("Atraso"), offMs / 1000.0f);
    desenharPilula((GfxRect){cxP, pyL, 126, pH}, i18n("Romanizar"), ajustes_lm_romanizar(),
                   zona == ST_Z_CONTROLES && focoIdx == 0, ptCtrl, 8, 0);
    cxP += 126 + gapP;
    desenharPilula((GfxRect){cxP, pyL, opW, pH}, "−", 0, zona == ST_Z_CONTROLES && focoIdx == 1, ptCtrl, 13, 0);
    cxP += opW + gapP;
    float lblW = fmaxf(84.0f, largTxt(TXT_CAPTION, offStr) + 12.0f);
    dTxtC(TXT_CAPTION, offStr, cxP + lblW * 0.5f, pyL + pH * 0.5f, lblW, 225, 236, 232, 240);
    cxP += lblW + gapP;
    desenharPilula((GfxRect){cxP, pyL, opW, pH}, "+", 0, zona == ST_Z_CONTROLES && focoIdx == 2, ptCtrl, 9, 0);
    cxP += opW + gapP;
    if (cxP + 134.0f <= lxP + lwP + 2.0f) {
      desenharPilula((GfxRect){cxP, pyL, 134, pH}, i18n("Compartilhar"), 0,
                     zona == ST_Z_CONTROLES && focoIdx == 3, ptCtrl, 10, 0);
    } else {
      desenharPilula((GfxRect){lxP, pyL + pH + 8.0f, 146, pH}, i18n("Compartilhar"), 0,
                     zona == ST_Z_CONTROLES && focoIdx == 3, ptCtrl, 10, 0);
    }

    float fy = H - (modoCelular() ? 148.0f : 124.0f);
    char sub1[240];
    if (badge[0]) snprintf(sub1, sizeof sub1, "%s · %s", tem ? cur.canal : "", badge);
    else snprintf(sub1, sizeof sub1, "%s", tem ? cur.canal : "");
    float infoW = fmaxf(200.0f, lwP - 310.0f);
    dTxtLim(TXT_TITULO2, tem ? cur.titulo : "", lxP, fy, infoW, 240, 252, 246, 255);
    dTxtLim(TXT_BODY, sub1, lxP, fy + 40, infoW, 195, 212, 208, 235);

    float bx = lxP + lwP - 252.0f;
    desenharBotaoCirc(bx, fy + 26, 48, "⏮", 0, zona == ST_Z_CONTROLES && focoIdx == 4, ptCtrl, 0, 0);
    desenharBotaoCirc(bx + 62, fy + 26, 58, tocando ? "❚❚" : "▶", 1, zona == ST_Z_CONTROLES && focoIdx == 5, ptCtrl, 1, 0);
    desenharBotaoCirc(bx + 124, fy + 26, 48, "⏭", 0, zona == ST_Z_CONTROLES && focoIdx == 6, ptCtrl, 2, 0);
    desenharBotaoCirc(bx + 182, fy + 26, 44, "♥", 0, zona == ST_Z_CONTROLES && focoIdx == 7, ptCtrl, 3, 0);
    desenharBotaoCirc(bx + 234, fy + 26, 44, "≡", 0, zona == ST_Z_CONTROLES && focoIdx == 8, ptCtrl, 4, 0);

    if (!modoCelular()) {
      float by2 = H - 56.0f;
      desenharPilula((GfxRect){lxP, by2, 128, 38}, i18n("Letras"), lyricsSheet, zona == ST_Z_CONTROLES && focoIdx == 9, ptCtrl, 6, 0);
      desenharPilula((GfxRect){lxP + 138, by2, 120, 38}, i18n("Fila"), 0, zona == ST_Z_CONTROLES && focoIdx == 10, ptCtrl, 7, 0);
    }
    return;
  }

  // --- PADRAO ---
  if (retrato()) {
    float sz = fminf(W - 64.0f, H * 0.40f);
    float ax = (W - sz) * 0.5f, ay = 82.0f;
    desenharCapa((GfxRect){ax, ay, sz, sz}, 0.08f, curl, 0);
    float ty = ay + sz + 22.0f;
    dTxtLim(TXT_TITULO2, tem ? cur.titulo : i18n("Nada tocando"), 28, ty, W - 56, 245, 250, 248, 255);
    dTxtLim(TXT_BODY, tem ? cur.canal : "", 28, ty + 38, W - 56, 190, 206, 202, 235);
    desenharBarraProgresso((GfxRect){28, ty + 82, W - 56, 8}, pos, dur, 1, zona == ST_Z_BARRA);
    dTxt(TXT_CAPTION, tPos, 28, ty + 96, 185, 200, 196, 225);
    dTxt(TXT_CAPTION, tDur, W - 72, ty + 96, 185, 200, 196, 225);
    float cyB = ty + 148.0f;
    desenharBotaoCirc(W * 0.5f - 82, cyB, 52, "⏮", 0, 0, ptCtrl, 0, 0);
    desenharBotaoCirc(W * 0.5f, cyB, 66, tocando ? "❚❚" : "▶", 1, 0, ptCtrl, 1, 0);
    desenharBotaoCirc(W * 0.5f + 82, cyB, 52, "⏭", 0, 0, ptCtrl, 2, 0);
    float by = cyB + 54.0f, bw = (W - 64.0f) / 3.0f;
    desenharPilula((GfxRect){24, by, bw, 42}, i18n("Letras"), lyricsSheet, 0, ptCtrl, 6, 0);
    desenharPilula((GfxRect){32 + bw, by, bw, 42}, i18n("Equalizador"), 0, 0, ptCtrl, 4, 0);
    desenharPilula((GfxRect){40 + 2 * bw, by, bw, 42}, i18n("Fila"), 0, 0, ptCtrl, 7, 0);
  } else {
    float sz = fminf(H * 0.62f, W * 0.34f);
    float ax = x0() + 20.0f, ay = (H - sz) * 0.52f;
    desenharCapa((GfxRect){ax, ay, sz, sz}, 0.08f, curl, 0);
    float rx = ax + sz + 52.0f, rw = W - rx - 48.0f, ry = ay + 24.0f;
    dTxtLim(TXT_TITULO1, tem ? cur.titulo : i18n("Nada tocando"), rx, ry, rw, 245, 252, 248, 255);
    dTxtLim(TXT_TITULO3, tem ? cur.canal : "", rx, ry + 60, rw, 195, 210, 206, 235);
    if (badgeLongo[0]) dTxtLim(TXT_CAPTION, badgeLongo, rx, ry + 104, rw,
                               (int)(palAtual.acento[0]*255), (int)(palAtual.acento[1]*255), (int)(palAtual.acento[2]*255), 255);
    desenharBarraProgresso((GfxRect){rx + 56, ry + 154, rw - 112, 8}, pos, dur, 1, zona == ST_Z_BARRA);
    dTxt(TXT_CAPTION, tPos, rx, ry + 147, 190, 204, 200, 230);
    dTxt(TXT_CAPTION, tDur, rx + rw - 46, ry + 147, 190, 204, 200, 230);
    float cyB = ry + 228.0f;
    const char *ic[5] = { "⏮", tocando ? "❚❚" : "▶", "⏭", "♥", "≡" };
    for (int i = 0; i < 5; i++)
      desenharBotaoCirc(rx + 28 + i * 74.0f, cyB, i == 1 ? 66.0f : 52.0f, ic[i], i == 1,
                        zona == ST_Z_CONTROLES && focoIdx == i, ptCtrl, i, 0);
    float by = cyB + 74.0f;
    desenharPilula((GfxRect){rx, by, 152, 44}, i18n("Letras"), lyricsSheet, zona == ST_Z_CONTROLES && focoIdx == 5, ptCtrl, 6, 0);
    desenharPilula((GfxRect){rx + 164, by, 152, 44}, i18n("Fila"), 0, zona == ST_Z_CONTROLES && focoIdx == 6, ptCtrl, 7, 0);
  }
}

// --- Painel de Letras Sincronizadas (pausa auto-follow ao rolar manualmente) -----
static void desenharLyricsSheet(float W, float H) {
  ponteiro_camada();
  ponteiro_rolagem(stRolar);
  ponteiro_alvo(0, 0, W, H, NULL, ptFecharSheet, 0, 0);
  gfx_cor((GfxRect){0, 0, W, H}, 0, 0, 0, 0, 0.56f);

  float pw = modoCelular() ? W - 24.0f : fminf(720.0f, W * 0.50f);
  GfxRect p = { W - pw - 12.0f, 16.0f, pw, H - 32.0f };
  ponteiro_alvo(p.x, p.y, p.w, p.h, NULL, NULL, 0, 0);
  gfx_cor(p, 0.04f, 0.05f, 0.09f, 0.08f, 0.96f);
  gfx_anel(p, 0.04f, 1.2f, 1, 1, 1, 0.16f);

  LtItem cur; int tem = lmus_atual(&cur);
  int offMs = tem ? lmstudio_lib_offset_obter(cur.id) : 0;
  dTxt(TXT_TITULO2, i18n("Letras"), p.x + 24, p.y + 20, 245, 248, 250, 255);
  desenharPilula((GfxRect){p.x + p.w - 116, p.y + 18, 96, 36}, i18n("Fechar"), 0, lyricsFoco == 0, ptFecharSheet, 0, 0);

  float cy = p.y + 70.0f;
  char offStr[48]; snprintf(offStr, sizeof offStr, "%+.1fs", offMs / 1000.0f);
  desenharPilula((GfxRect){p.x + 24, cy, 126, 36}, i18n("Romanizar"), ajustes_lm_romanizar(), lyricsFoco == 1, ptCtrl, 8, 0);
  desenharPilula((GfxRect){p.x + 158, cy, 48, 36}, "−", 0, lyricsFoco == 2, ptCtrl, 13, 0);
  dTxtC(TXT_CAPTION, offStr, p.x + 236, cy + 18, 0, 225, 236, 232, 245);
  desenharPilula((GfxRect){p.x + 266, cy, 48, 36}, "+", 0, lyricsFoco == 3, ptCtrl, 9, 0);
  desenharPilula((GfxRect){p.x + 324, cy, 134, 36}, i18n("Compartilhar"), 0, lyricsFoco == 4, ptCtrl, 10, 0);

  float ly = cy + 54.0f, lh = p.y + p.h - ly - 20.0f;
  const LmLetra *let = tem ? lmletra_de(cur.id) : NULL;
  if (!let || let->n == 0) {
    dTxt(TXT_BODY, i18n("Sem letra disponível para esta música."), p.x + 24, ly + 24, 185, 200, 196, 230);
    letraMaxScroll = 0.0f;
    return;
  }
  int posMs = (int)(lmus_pos() * 1000.0) + offMs;
  int ativa = let->sincronizada ? lmletra_linha_em(let->linhas, let->n, posMs) : -1;
  float step = fmaxf(52.0f, toqueMin() + 6.0f);
  letraMaxScroll = let->n * step > lh ? let->n * step - lh : 0.0f;
  // Minor I: so auto-segue quando o usuario nao rolou manualmente nos ultimos 5 s
  if (ativa >= 0 && (Sint32)(SDL_GetTicks() - letraManualAte) >= 0) {
    float alv = ativa * step - lh * 0.38f;
    if (alv < 0.0f) alv = 0.0f;
    if (alv > letraMaxScroll) alv = letraMaxScroll;
    letraScroll += (alv - letraScroll) * (animRed() ? 1.0f : 0.14f);
  }
  if (letraScroll < 0.0f) letraScroll = 0.0f;
  if (letraScroll > letraMaxScroll) letraScroll = letraMaxScroll;
  gfx_recorte(p.x + 12, ly, p.w - 24, lh);
  int rom = ajustes_lm_romanizar();
  for (int i = 0; i < let->n; i++) {
    float y = ly + i * step - letraScroll;
    if (y + step < ly || y > ly + lh) continue;
    char lbuf[260]; const char *raw = let->texto + let->linhas[i].off;
    if (rom) { lms_romanizar(raw, lbuf, sizeof lbuf); raw = lbuf; }
    int ehAtiva = (i == ativa);
    if (ehAtiva) gfx_cor((GfxRect){p.x + 18, y - 2, p.w - 36, step - 4}, 0.25f,
                         palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.18f);
    dTxtLim(ehAtiva ? TXT_TITULO3 : TXT_BODY, raw, p.x + 28, y + (step - 28) * 0.5f, p.w - 56,
            ehAtiva ? 250 : 185, ehAtiva ? 255 : 200, ehAtiva ? 252 : 196, ehAtiva ? 255 : 185);
    if (let->sincronizada && let->linhas[i].ms >= 0)
      ponteiro_alvo_faixa(p.x + 18, y - 2, p.w - 36, step - 4, ly, ly + lh, NULL, ptLetraSeek, let->linhas[i].ms, 0);
  }
  gfx_sem_recorte();
}

// --- Fila Familiar / Descoberta (Select/Hold-to-move + D-pad footer + >=44dp) ----
static void desenharFila(float W, float H) {
  LtItem cur, seg[LM_FILA_MAX];
  int tem = lmus_atual(&cur);
  int nSeg = lmus_a_seguir(seg, LM_FILA_MAX);
  char cbuf[640];

  float lx = x0();
  float panelX = modoCelular() ? lx : W * 0.44f;
  float panelW = W - panelX - (modoCelular() ? 24.0f : 48.0f);
  float panelY = modoCelular() ? 76.0f : 72.0f;
  float panelH = H - panelY - (modoCelular() ? 160.0f : 44.0f);

  if (!modoCelular()) {
    float sz = fminf(panelX - lx - 48.0f, 380.0f);
    float ay = panelY + 24.0f;
    desenharCapa((GfxRect){lx, ay, sz, sz}, 0.08f, tem ? capaDeItem(&cur, cbuf, sizeof cbuf) : "", 0);
    dTxtLim(TXT_TITULO2, tem ? cur.titulo : "", lx, ay + sz + 22, sz, 238, 252, 245, 255);
    dTxtLim(TXT_BODY, tem ? cur.canal : "", lx, ay + sz + 64, sz, 190, 206, 202, 235);
    desenharBarraProgresso((GfxRect){lx, ay + sz + 106, sz, 7}, lmus_pos(), lmus_dur(), 1, 0);
    desenharPilula((GfxRect){lx, H - 94.0f, 136, 42}, i18n("Voltar"), 0, 0, ptAba, ST_TOCANDO, 0);
  }

  GfxRect card = { panelX, panelY, panelW, panelH };
  gfx_cor(card, 0.04f, 0.04f, 0.08f, 0.07f, 0.90f);
  gfx_anel(card, 0.04f, 1.2f, 1, 1, 1, 0.14f);

  dTxt(TXT_TITULO2, i18n("Fila"), card.x + 24, card.y + 20, 245, 248, 250, 255);
  int estAuto = ajustes_lm_autoplay_estilo();
  desenharPilula((GfxRect){card.x + 124, card.y + 18, 120, 38}, i18n("Familiar"), estAuto == 0,
                 zona == ST_Z_TOPO && cursorTopo == 0, ptAutoplay, 0, 0);
  desenharPilula((GfxRect){card.x + 252, card.y + 18, 136, 38}, i18n("Descoberta"), estAuto == 1,
                 zona == ST_Z_TOPO && cursorTopo == 1, ptAutoplay, 1, 0);
  desenharPilula((GfxRect){card.x + card.w - 138, card.y + 18, 118, 38},
                 filaReordenando ? i18n("Concluir") : i18n("Mover"), filaReordenando,
                 zona == ST_Z_TOPO && cursorTopo == 2, ptCtrl, 14, 0);

  if (zona == ST_Z_CONTEUDO && nSeg > 0) {
    if (focoIdx < 0) focoIdx = 0;
    if (focoIdx >= nSeg) focoIdx = nSeg - 1;
  }

  float listY = card.y + 78.0f, listH = card.h - 166.0f;
  float rowH = fmaxf(68.0f, toqueMin() + 10.0f);
  filaMaxScroll = nSeg * rowH > listH ? nSeg * rowH - listH : 0.0f;
  // MUST A: so acompanha o foco apos tecla D-pad!
  if (focoMudou && zona == ST_Z_CONTEUDO && nSeg > 0) {
    float ay = focoIdx * rowH;
    if (ay < filaScroll) filaScroll = ay;
    if (ay + rowH > filaScroll + listH) filaScroll = ay + rowH - listH;
    focoMudou = 0;
  }
  if (filaScroll < 0.0f) filaScroll = 0.0f;
  if (filaScroll > filaMaxScroll) filaScroll = filaMaxScroll;

  gfx_recorte(card.x + 12, listY, card.w - 24, listH);
  float mvW = fmaxf(44.0f, toqueMin());
  for (int i = 0; i < nSeg; i++) {
    float ry = listY + i * rowH - filaScroll;
    if (ry + rowH < listY || ry > listY + listH) continue;
    GfxRect rr = { card.x + 18, ry, card.w - 36, rowH - 8.0f };
    int foc = (zona == ST_Z_CONTEUDO && focoIdx == i);
    gfx_cor(rr, 0.20f, 1, 1, 1, foc ? (filaReordenando ? 0.24f : 0.14f) : 0.04f);
    if (foc) gfx_anel_fora(rr, 0.20f, 2.0f, 2.0f,
                           filaReordenando ? palAtual.acento[0] : 1,
                           filaReordenando ? palAtual.acento[1] : 1,
                           filaReordenando ? palAtual.acento[2] : 1, 0.96f);
    desenharCapa((GfxRect){rr.x + 8, rr.y + (rr.h - 44) * 0.5f, 44, 44}, 0.18f, capaDeItem(&seg[i], cbuf, sizeof cbuf), 0);
    float txtW = rr.w - (filaReordenando ? (mvW * 2 + 88) : 148);
    dTxtLim(TXT_BODY, seg[i].titulo, rr.x + 64, rr.y + rr.h * 0.18f, txtW, 245, 248, 250, 255);
    dTxtLim(TXT_CAPTION, seg[i].canal, rr.x + 64, rr.y + rr.h * 0.54f, txtW, 175, 190, 185, 225);
    if (filaReordenando) {
      GfxRect upR = { rr.x + rr.w - mvW * 2 - 12, rr.y + (rr.h - mvW) * 0.5f, mvW, mvW };
      GfxRect dnR = { rr.x + rr.w - mvW - 4,      rr.y + (rr.h - mvW) * 0.5f, mvW, mvW };
      gfx_cor(upR, 0.5f, 1, 1, 1, 0.14f); dTxtC(TXT_BODY, "↑", upR.x + upR.w * 0.5f, upR.y + upR.h * 0.5f, 0, 245, 248, 250, 255);
      gfx_cor(dnR, 0.5f, 1, 1, 1, 0.14f); dTxtC(TXT_BODY, "↓", dnR.x + dnR.w * 0.5f, dnR.y + dnR.h * 0.5f, 0, 245, 248, 250, 255);
      ponteiro_alvo_faixa(upR.x, upR.y, upR.w, upR.h, listY, listY + listH, NULL, ptFilaMover, i, -1);
      ponteiro_alvo_faixa(dnR.x, dnR.y, dnR.w, dnR.h, listY, listY + listH, NULL, ptFilaMover, i, 1);
    } else {
      if (foc) dTxt(TXT_CAPTION, "OK · =", rr.x + rr.w - 78, rr.y + rr.h * 0.34f, 185, 200, 195, 210);
      ponteiro_alvo_faixa(rr.x, rr.y, rr.w, rr.h, listY, listY + listH, NULL, ptFilaIr, i, 0);
      ponteiro_alvo_segurar(ptFilaSegurar);
    }
  }
  gfx_sem_recorte();

  // Rodape da fila alcancavel por D-pad (zona ST_Z_BASE: 0=Aleatorio, 1=Repetir, 2=AutoPlay)
  float by = card.y + card.h - 68.0f;
  desenharPilula((GfxRect){card.x + 22, by, 54, 42}, "⇄", lmus_aleatorio(), zona == ST_Z_BASE && filaBaseFoco == 0, ptCtrl, 11, 0);
  desenharPilula((GfxRect){card.x + 82, by, 54, 42}, lmus_repeticao() == LM_REP_UMA ? "↻1" : "↻",
                 lmus_repeticao() != LM_REP_NAO, zona == ST_Z_BASE && filaBaseFoco == 1, ptCtrl, 12, 0);
  desenharPilula((GfxRect){card.x + 142, by, 54, 42}, "∞", 1, zona == ST_Z_BASE && filaBaseFoco == 2, ptAutoplay, estAuto == 0 ? 1 : 0, 0);
  dTxtLim(TXT_CAPTION, estAuto == 1 ? i18n("Descoberta: 70% novos artistas") : i18n("Familiar: músicas que você já ama"),
          card.x + 210, by + 10, card.w - 228, 180, 198, 192, 230);
}

// --- Modais ----------------------------------------------------------------------
static void ptSrvCampo(int c, int b) {
  (void)b;
  srvCampoEdit = c;
  if (c == 0) teclado_abrir(i18n("Endereço do servidor (http://...)"), srvUrlBuf, sizeof srvUrlBuf);
  else if (c == 1) teclado_abrir(i18n("Usuário"), srvUserBuf, sizeof srvUserBuf);
  else if (c == 2) teclado_abrir(i18n("Senha"), srvPassBuf, sizeof srvPassBuf);
  else if (c == 3) { lmstudio_lib_servidor_salvar(srvUrlBuf, srvUserBuf, srvPassBuf, srvNomeBuf); srvModal = 0; }
}

static void desenharSrvModal(float W, float H) {
  ponteiro_camada();
  ponteiro_alvo(0, 0, W, H, NULL, ptFecharSheet, 0, 0);
  gfx_cor((GfxRect){0, 0, W, H}, 0, 0, 0, 0, 0.72f);
  float mw = fminf(W - 48.0f, 620.0f), mh = 430.0f;
  GfxRect m = { (W - mw) * 0.5f, (H - mh) * 0.5f, mw, mh };
  ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  gfx_cor(m, 0.06f, 0.06f, 0.10f, 0.09f, 0.98f);
  gfx_anel(m, 0.06f, 1.5f, palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.45f);
  dTxt(TXT_TITULO2, i18n("Conectar ao meu servidor"), m.x + 28, m.y + 24, 245, 248, 250, 255);
  dTxtLim(TXT_CAPTION, "Navidrome · Jellyfin · Subsonic API 1.16.1", m.x + 28, m.y + 66, m.w - 56, 175, 195, 188, 225);

  const char *lbs[3] = { i18n("Endereço"), i18n("Usuário"), i18n("Senha") };
  const char *vls[3] = { srvUrlBuf[0] ? srvUrlBuf : "http://192.168.1.20:4533",
                         srvUserBuf[0] ? srvUserBuf : i18n("Digite o usuário"),
                         srvPassBuf[0] ? "••••••••" : i18n("Digite a senha") };
  for (int i = 0; i < 3; i++) {
    GfxRect fr = { m.x + 28, m.y + 104 + i * 74.0f, m.w - 56, 58 };
    int foc = (srvFoco == i);
    gfx_cor(fr, 0.22f, 1, 1, 1, foc ? 0.16f : 0.07f);
    if (foc) gfx_anel_fora(fr, 0.22f, 2.0f, 2.0f, 1, 1, 1, 0.96f);
    dTxt(TXT_CAPTION, lbs[i], fr.x + 14, fr.y + 6, 175, 195, 188, 230);
    dTxtLim(TXT_BODY, vls[i], fr.x + 14, fr.y + 28, fr.w - 28, 245, 248, 250, 255);
    alvo(fr, NULL, ptSrvCampo, i, 0);
  }
  desenharPilula((GfxRect){m.x + 28, m.y + m.h - 68, 196, 44}, i18n("Salvar e conectar"), 1, srvFoco == 3, ptSrvCampo, 3, 0);
  desenharPilula((GfxRect){m.x + m.w - 158, m.y + m.h - 68, 130, 44}, i18n("Cancelar"), 0, srvFoco == 4, ptFecharSheet, 0, 0);
}

static void desenharShareModal(float W, float H) {
  ponteiro_camada();
  ponteiro_alvo(0, 0, W, H, NULL, ptFecharSheet, 0, 0);
  gfx_cor((GfxRect){0, 0, W, H}, 0, 0, 0, 0, 0.74f);
  float mw = fminf(W - 48.0f, 560.0f), mh = 340.0f;
  GfxRect m = { (W - mw) * 0.5f, (H - mh) * 0.5f, mw, mh };
  ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  gfx_cor(m, 0.08f, palAtual.brilho[0] * 0.45f + 0.04f, palAtual.brilho[1] * 0.45f + 0.06f,
          palAtual.brilho[2] * 0.45f + 0.06f, 0.98f);
  gfx_anel(m, 0.08f, 1.5f, palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.55f);
  LtItem cur; int tem = lmus_atual(&cur);
  const LmLetra *let = tem ? lmletra_de(cur.id) : NULL;
  const char *frase = tem ? cur.titulo : "";
  if (let && let->n > 0) {
    int idx = let->sincronizada ? lmletra_linha_em(let->linhas, let->n, (int)(lmus_pos() * 1000.0) + lmstudio_lib_offset_obter(cur.id)) : 0;
    if (idx >= 0) frase = let->texto + let->linhas[idx].off;
  }
  dTxt(TXT_CAPTION, i18n("Cartão de letra"), m.x + 28, m.y + 22,
       (int)(palAtual.acento[0]*255), (int)(palAtual.acento[1]*255), (int)(palAtual.acento[2]*255), 255);
  dTxtLim(TXT_TITULO2, frase, m.x + 28, m.y + 84, m.w - 56, 252, 255, 254, 255);
  dTxtLim(TXT_BODY, tem ? cur.titulo : "", m.x + 28, m.y + 196, m.w - 56, 235, 245, 242, 245);
  dTxtLim(TXT_CAPTION, tem ? cur.canal : "", m.x + 28, m.y + 224, m.w - 56, 195, 212, 208, 225);
  desenharPilula((GfxRect){m.x + m.w - 148, m.y + m.h - 62, 120, 40}, i18n("Fechar"), 1, 1, ptFecharSheet, 0, 0);
}

static void desenharContaModal(float W, float H) {
  ponteiro_camada();
  ponteiro_alvo(0, 0, W, H, NULL, ptFecharSheet, 0, 0);
  gfx_cor((GfxRect){0, 0, W, H}, 0, 0, 0, 0, 0.72f);
  float mw = fminf(W - 48.0f, 520.0f), mh = 280.0f;
  GfxRect m = { (W - mw) * 0.5f, (H - mh) * 0.5f, mw, mh };
  ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  gfx_cor(m, 0.06f, 0.06f, 0.10f, 0.09f, 0.98f);
  gfx_anel(m, 0.06f, 1.5f, 1, 1, 1, 0.18f);
  dTxt(TXT_TITULO2, i18n("Perfil e YouTube"), m.x + 24, m.y + 22, 245, 248, 250, 255);
  int lig = ytconta_ligada();
  dTxtLim(TXT_BODY, lig ? i18n("Conta do YouTube conectada neste perfil.")
                        : i18n("Usando dados locais deste perfil (nenhuma conta YouTube conectada)."),
          m.x + 24, m.y + 84, m.w - 48, 195, 210, 206, 235);
  desenharPilula((GfxRect){m.x + 24, m.y + m.h - 66, 210, 42},
                 lig ? i18n("Sincronizar agora") : i18n("Conectar em Ajustes"), 1, contaFoco == 0, ptSyncYt, 0, 0);
  desenharPilula((GfxRect){m.x + m.w - 148, m.y + m.h - 66, 124, 42}, i18n("Fechar"), 0, contaFoco == 1, ptFecharSheet, 0, 0);
}

// --- API publica -----------------------------------------------------------------
void lmstudio_ui_abrir(void) {
  sair = 0; pediuRelogio = 0;
  lmstudio_lib_iniciar();
  if (legacytube_disponivel()) {
    legacytube_buscar(LT_MUSICA, "");
    lmus_lista_pedir(LM_L_PARAVOCE, "paraVoce", "");
    ytconta_garantir(0);
  }
  permOkAnt = lmstudio_lib_permissao_audio();
  if (permOkAnt) lmstudio_lib_escanear_local(0);
  lmstudio_lib_atualizar_servidor(0);
  aba = ST_INICIO; abaAnterior = ST_INICIO;
  zona = ST_Z_CONTEUDO; focoIdx = 0; focoMudou = 0;
  lyricsSheet = 0; shareModal = 0; srvModal = 0; contaModal = 0; buscaAtiva = 0;
}

int lmstudio_ui_quer_sair(void) { int r = sair; sair = 0; return r; }
int lmstudio_ui_pediu_relogio(void) { int r = pediuRelogio; pediuRelogio = 0; return r; }

void lmstudio_ui_atualizar(float dt, Uint32 agora) {
  LtItem cur;
  int tem = lmus_atual(&cur);
  if (eqtela_aberta()) return;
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
        if (legacytube_disponivel()) lmus_lista_pedir(LM_L_HUMOR, "buscarMusica", buscaTxt);
        buscaAtiva = 1; aba = ST_INICIO; zona = ST_Z_CONTEUDO; focoIdx = 0;
      }
      srvCampoEdit = -1; buscando = 0;
    } else if (tr == TECLADO_CANCELOU) {
      srvCampoEdit = -1; buscando = 0;
    }
    return;
  }

  // MUST B: auto-rescan quando permissao e concedida ou seletor de pasta SAF retorna
  if (aba == ST_BIBLIOTECA || aba == ST_SERVIDOR) {
    int pAgora = lmstudio_lib_permissao_audio();
    int rescan = lmstudio_lib_consumir_rescan();
    if (rescan || (permOkAnt == 0 && pAgora == 1)) lmstudio_lib_escanear_local(1);
    permOkAnt = pAgora;
  }

  // Segurar OK na Fila (450 ms) entra no modo Mover (hold-to-move na TV!)
  if (aba == ST_FILA && zona == ST_Z_CONTEUDO && okSeguraDesde && !okSeguraConsumido &&
      (Sint32)(agora - okSeguraDesde) >= 450) {
    filaReordenando = !filaReordenando;
    okSeguraConsumido = 1;
  }

  if (tem) {
    atualizarPaleta(&cur);
    lmletra_pedir(cur.id, cur.titulo, cur.canal, (double)cur.duracao);
  }
  if (animRed()) {
    vinilSlide = 1.0f;
    bracoT = (lmus_estado() == LM_TOCANDO) ? 1.0f : 0.0f;
  } else {
    if (vinilSlide < 1.0f) { vinilSlide += dt * 3.8f; if (vinilSlide > 1.0f) vinilSlide = 1.0f; }
    if (lmus_estado() == LM_TOCANDO) {
      vinilAng += dt * 1.15f;
      if (vinilAng > 628.0f) vinilAng -= 628.0f;
      bracoT += (1.0f - bracoT) * fminf(1.0f, dt * 6.0f);
      vizFase += dt;
    } else {
      bracoT += (0.0f - bracoT) * fminf(1.0f, dt * 6.0f);
    }
  }
}

void lmstudio_ui_evento(const SDL_Event *e) {
  if (eqtela_aberta()) { eqtela_evento(e); return; }
  if (teclado_aberto()) { teclado_evento(e); return; }
  if (!e) return;

  if (e->type == SDL_MOUSEWHEEL) {
    float d = -e->wheel.y * 90.0f / lmEsc();
    if (lyricsSheet) { letraScroll += d; if (letraScroll < 0.0f) letraScroll = 0.0f; letraManualAte = SDL_GetTicks() + 5000u; }
    else if (aba == ST_BIBLIOTECA || aba == ST_SERVIDOR) { libScroll += d; if (libScroll < 0.0f) libScroll = 0.0f; }
    else if (aba == ST_FILA) { filaScroll += d; if (filaScroll < 0.0f) filaScroll = 0.0f; }
    else if (modoCelular() && aba == ST_INICIO) { homeScroll += d; if (homeScroll < 0.0f) homeScroll = 0.0f; }
    return;
  }

  // Soltar OK na Fila: se nao segurou 450 ms, toca a faixa!
  if (e->type == SDL_KEYUP && (e->key.keysym.sym == SDLK_RETURN || e->key.keysym.sym == SDLK_KP_ENTER)) {
    if (aba == ST_FILA && zona == ST_Z_CONTEUDO && okSeguraDesde) {
      int eraLongo = okSeguraConsumido;
      okSeguraDesde = 0; okSeguraConsumido = 0;
      if (!eraLongo) {
        if (filaReordenando) filaReordenando = 0;
        else ptFilaIr(focoIdx, 0);
      }
    }
    return;
  }

  if (e->type != SDL_KEYDOWN) return;
  SDL_Keycode k = e->key.keysym.sym;

  if (nv_tecla_voltar(e)) {
    if (shareModal) { shareModal = 0; return; }
    if (srvModal) { srvModal = 0; return; }
    if (contaModal) { contaModal = 0; return; }
    if (lyricsSheet) { lyricsSheet = 0; return; }
    if (buscaAtiva) { buscaAtiva = 0; return; }
    if (aba == ST_FILA) { if (filaReordenando) filaReordenando = 0; else irParaAba(ST_TOCANDO); return; }
    if (aba == ST_TOCANDO) { irParaAba(abaAnterior); return; }
    if (aba != ST_INICIO) { irParaAba(ST_INICIO); return; }
    sair = 1;
    return;
  }

  if (shareModal) { if (k == SDLK_RETURN || k == SDLK_KP_ENTER) shareModal = 0; return; }
  if (srvModal) {
    if (k == SDLK_UP && srvFoco > 0) srvFoco--;
    else if (k == SDLK_DOWN && srvFoco < 4) srvFoco++;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (srvFoco <= 3) ptSrvCampo(srvFoco, 0); else srvModal = 0;
    }
    return;
  }
  if (contaModal) {
    if (k == SDLK_LEFT && contaFoco > 0) contaFoco--;
    else if (k == SDLK_RIGHT && contaFoco < 1) contaFoco++;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (contaFoco == 0) ptSyncYt(0, 0); else contaModal = 0;
    }
    return;
  }
  if (lyricsSheet) {
    if (k == SDLK_LEFT && lyricsFoco > 0) lyricsFoco--;
    else if (k == SDLK_RIGHT && lyricsFoco < 4) lyricsFoco++;
    else if (k == SDLK_UP) { letraScroll -= 72.0f; if (letraScroll < 0.0f) letraScroll = 0.0f; letraManualAte = SDL_GetTicks() + 5000u; }
    else if (k == SDLK_DOWN) { letraScroll += 72.0f; letraManualAte = SDL_GetTicks() + 5000u; }
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (lyricsFoco == 0) lyricsSheet = 0;
      else if (lyricsFoco == 1) ptCtrl(8, 0);
      else if (lyricsFoco == 2) ptCtrl(13, 0);
      else if (lyricsFoco == 3) ptCtrl(9, 0);
      else if (lyricsFoco == 4) ptCtrl(10, 0);
    }
    return;
  }

  if (zona == ST_Z_TOPO) {
    if (aba == ST_TOCANDO) {
      if (k == SDLK_LEFT && cursorTopo > 0) cursorTopo--;
      else if (k == SDLK_RIGHT && cursorTopo < 2) cursorTopo++;
      else if (k == SDLK_DOWN) { zona = ST_Z_CONTROLES; focoIdx = 0; }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) ptSkin(cursorTopo, 0);
      return;
    }
    if (aba == ST_FILA) {
      if (k == SDLK_LEFT && cursorTopo > 0) cursorTopo--;
      else if (k == SDLK_RIGHT && cursorTopo < 2) cursorTopo++;
      else if (k == SDLK_DOWN) { zona = ST_Z_CONTEUDO; focoIdx = 0; focoMudou = 1; }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        if (cursorTopo < 2) ptAutoplay(cursorTopo, 0); else ptCtrl(14, 0);
      }
      return;
    }
    if (k == SDLK_LEFT && cursorTopo > 0) cursorTopo--;
    else if (k == SDLK_RIGHT && cursorTopo < 6) cursorTopo++;
    else if (k == SDLK_DOWN) {
      zona = (aba == ST_BIBLIOTECA || aba == ST_SERVIDOR) ? ST_Z_FILTROS : ST_Z_CONTEUDO;
      focoIdx = 0; focoMudou = 1;
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (cursorTopo < 4) irParaAba(cursorTopo);
      else if (cursorTopo == 4) ptBuscar(0, 0);
      else if (cursorTopo == 5) ptConta(0, 0);
      else if (cursorTopo == 6) ptAjustes(0, 0);
    }
    return;
  }

  // Tocando agora (incluindo D-pad seek na barra de progresso ST_Z_BARRA!)
  if (aba == ST_TOCANDO) {
    int skin = ajustes_lm_skin();
    if (zona == ST_Z_BARRA) {
      if (k == SDLK_LEFT) { double p = lmus_pos() - 10.0; lmus_buscar(p > 0.0 ? p : 0.0); }
      else if (k == SDLK_RIGHT) { double d = lmus_dur(), p = lmus_pos() + 10.0; if (d > 1.0 && p > d - 1.0) p = d - 1.0; lmus_buscar(p); }
      else if (k == SDLK_UP) { zona = ST_Z_CONTROLES; }
      else if (k == SDLK_DOWN) { zona = ST_Z_CONTROLES; }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) ptCtrl(1, 0);
      return;
    }
    int maxBtn = (skin == 2) ? 10 : (skin == 1 ? 8 : 6);
    if (k == SDLK_UP) { zona = ST_Z_TOPO; cursorTopo = skin; }
    else if (k == SDLK_DOWN) { zona = ST_Z_BARRA; }
    else if (k == SDLK_LEFT && focoIdx > 0) focoIdx--;
    else if (k == SDLK_RIGHT && focoIdx < maxBtn) focoIdx++;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (skin == 2) {
        static const int M[11] = { 8, 13, 9, 10, 0, 1, 2, 3, 4, 6, 7 };
        ptCtrl(M[focoIdx <= 10 ? focoIdx : 5], 0);
      } else if (skin == 1) {
        static const int M[9] = { 0, 1, 2, 3, 4, 5, 6, 4, 7 };
        ptCtrl(M[focoIdx <= 8 ? focoIdx : 1], 0);
      } else {
        static const int M[7] = { 0, 1, 2, 3, 4, 6, 7 };
        ptCtrl(M[focoIdx <= 6 ? focoIdx : 1], 0);
      }
    }
    return;
  }

  // Fila (hold-to-move + rodape D-pad ST_Z_BASE!)
  if (aba == ST_FILA) {
    LtItem seg[LM_FILA_MAX];
    int nSeg = lmus_a_seguir(seg, LM_FILA_MAX);
    if (zona == ST_Z_BASE) {
      if (k == SDLK_UP) { zona = (nSeg > 0) ? ST_Z_CONTEUDO : ST_Z_TOPO; focoIdx = nSeg > 0 ? nSeg - 1 : 0; focoMudou = 1; }
      else if (k == SDLK_LEFT && filaBaseFoco > 0) filaBaseFoco--;
      else if (k == SDLK_RIGHT && filaBaseFoco < 2) filaBaseFoco++;
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        if (filaBaseFoco == 0) ptCtrl(11, 0);
        else if (filaBaseFoco == 1) ptCtrl(12, 0);
        else ptAutoplay(1 - ajustes_lm_autoplay_estilo(), 0);
      }
      return;
    }
    if (k == SDLK_UP) {
      if (filaReordenando && focoIdx > 0) ptFilaMover(focoIdx, -1);
      else if (focoIdx > 0) { focoIdx--; focoMudou = 1; }
      else { zona = ST_Z_TOPO; cursorTopo = 0; }
    } else if (k == SDLK_DOWN) {
      if (filaReordenando && focoIdx + 1 < nSeg) ptFilaMover(focoIdx, 1);
      else if (focoIdx + 1 < nSeg) { focoIdx++; focoMudou = 1; }
      else { zona = ST_Z_BASE; filaBaseFoco = 0; }
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      // MUST #1: ptFilaSegurar ja ligou filaReordenando no toque longo; ignora o RETURN sintetico!
      if (ponteiro_ok_longo()) return;
      if (!e->key.repeat) {
        okSeguraDesde = SDL_GetTicks();
        okSeguraConsumido = 0;
      }
    }
    return;
  }

  // Biblioteca & Meu servidor (Fontes + Filtros + Grade/Playlists + Perm/Rescan D-pad!)
  if (aba == ST_BIBLIOTECA || aba == ST_SERVIDOR) {
    atualizarLibCache();
    LmsServidorCfg sc; lmstudio_lib_servidor_obter(&sc);
    int nItens = (libFiltro == 3) ? plCacheN : libGruposN;
    int mostraPerm = (!lmstudio_lib_permissao_audio() && fonteEfetiva() != LMS_FONT_SERV);
    if (zona == ST_Z_FONTES) {
      int maxF = sc.url[0] ? 6 : 5; // Minor H: nao foca Desconectar quando invisivel
      if (k == SDLK_UP) { if (focoIdx > 0) focoIdx--; else { zona = ST_Z_TOPO; cursorTopo = aba; } }
      else if (k == SDLK_DOWN && focoIdx < maxF) focoIdx++;
      else if (k == SDLK_RIGHT) { zona = ST_Z_CONTEUDO; focoIdx = mostraPerm ? -1 : 0; focoMudou = 1; }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        if (focoIdx < 4) ptFonte(focoIdx, 0);
        else if (focoIdx == 4) ptEscolherPasta(0, 0);
        else if (focoIdx == 5) ptSrvModal(0, 0);
        else if (focoIdx == 6 && sc.url[0]) ptSrvDesconectar(0, 0);
      }
      return;
    }
    if (zona == ST_Z_FILTROS) {
      if (k == SDLK_UP) { zona = ST_Z_TOPO; cursorTopo = aba; }
      else if (k == SDLK_DOWN) { zona = ST_Z_CONTEUDO; focoIdx = mostraPerm ? -1 : 0; focoMudou = 1; }
      else if (k == SDLK_LEFT) { if (focoIdx > 0) focoIdx--; else { zona = ST_Z_FONTES; focoIdx = fonteEfetiva(); } }
      else if (k == SDLK_RIGHT && focoIdx + 1 < nFiltrosVisiveis) focoIdx++;
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) ptLibFiltro(focoIdx, 0);
      return;
    }
    // MUST B: botao "Permitir audio" (focoIdx == -1) ou "Escanear novamente" (nItens == 0)
    if (focoIdx == -1 && mostraPerm) {
      if (k == SDLK_UP) { zona = ST_Z_FILTROS; focoIdx = libFiltro; }
      else if (k == SDLK_DOWN) { focoIdx = 0; focoMudou = 1; }
      else if (k == SDLK_LEFT) { zona = ST_Z_FONTES; focoIdx = fonteEfetiva(); }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) ptPermAudio(0, 0);
      return;
    }
    if (nItens == 0) {
      if (k == SDLK_UP) { if (mostraPerm) focoIdx = -1; else { zona = ST_Z_FILTROS; focoIdx = libFiltro; } }
      else if (k == SDLK_LEFT) { zona = ST_Z_FONTES; focoIdx = fonteEfetiva(); }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) ptEscanearLocal(0, 0);
      return;
    }
    // SHOULD E: usa a MESMA funcao libCols(libGwCache) que o desenho!
    int cols = libCols(libGwCache);
    if (k == SDLK_UP) {
      if (focoIdx >= cols) { focoIdx -= cols; focoMudou = 1; }
      else if (mostraPerm) focoIdx = -1;
      else { zona = ST_Z_FILTROS; focoIdx = libFiltro < nFiltrosVisiveis ? libFiltro : 0; }
    } else if (k == SDLK_DOWN) {
      if (focoIdx + cols < nItens) { focoIdx += cols; focoMudou = 1; }
      else { focoIdx = nItens - 1; focoMudou = 1; }
    } else if (k == SDLK_LEFT) {
      if (focoIdx % cols == 0) { zona = ST_Z_FONTES; focoIdx = fonteEfetiva(); }
      else if (focoIdx > 0) { focoIdx--; focoMudou = 1; }
    } else if (k == SDLK_RIGHT) {
      if (focoIdx + 1 < nItens) { focoIdx++; focoMudou = 1; }
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (libFiltro == 3) ptPlaylistLib(focoIdx, 0);
      else ptGrupoLib(focoIdx, 0);
    }
    return;
  }

  // Explorar
  if (aba == ST_EXPLORAR) {
    if (k == SDLK_UP) {
      if (focoIdx >= 4) focoIdx -= 4;
      else { zona = ST_Z_TOPO; cursorTopo = ST_EXPLORAR; }
    } else if (k == SDLK_DOWN) {
      if (focoIdx < 8) focoIdx += 4;
    } else if (k == SDLK_LEFT && focoIdx > 0) focoIdx--;
    else if (k == SDLK_RIGHT && focoIdx < 12) focoIdx++;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (focoIdx < 8) ptMood(focoIdx, 0);
      else ptTocarHome(focoIdx - 8, 0);
    }
    return;
  }

  // Item 14: navegacao e OK nos Resultados de Busca (nunca cai na Home!)
  if (buscaAtiva) {
    int totalB = buscaLocN + buscaYtN;
    if (k == SDLK_UP) {
      if (focoIdx > 0) focoIdx--;
      else { zona = ST_Z_TOPO; cursorTopo = 4; }
    } else if (k == SDLK_DOWN) {
      if (focoIdx + 1 < totalB) focoIdx++;
    } else if (k == SDLK_LEFT) {
      if (focoIdx > 0) focoIdx--;
    } else if (k == SDLK_RIGHT) {
      if (focoIdx + 1 < totalB) focoIdx++;
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (focoIdx >= 0 && focoIdx < buscaLocN) ptFaixaLib(buscaLocIdx[focoIdx], 0);
      else if (focoIdx >= buscaLocN && focoIdx < totalB) ptTocarHome(focoIdx - buscaLocN, 3);
    }
    return;
  }

  // Inicio (Minor H: clampa a homeRecVisiveis e homeMixVisiveis!)
  if (k == SDLK_UP) {
    if (focoIdx >= 6) focoIdx = 0;
    else if (focoIdx > 1) focoIdx--;
    else { zona = ST_Z_TOPO; cursorTopo = ST_INICIO; }
  } else if (k == SDLK_DOWN) {
    if (focoIdx == 0 && homeMixVisiveis > 0) focoIdx = 6;
    else if (focoIdx >= 1 && focoIdx < homeRecVisiveis) focoIdx++;
    else if (focoIdx >= 1 && focoIdx <= 5 && homeMixVisiveis > 0) focoIdx = 6;
  } else if (k == SDLK_LEFT) {
    if (focoIdx >= 1 && focoIdx <= 5) focoIdx = 0;
    else if (focoIdx > 6) focoIdx--;
  } else if (k == SDLK_RIGHT) {
    if (focoIdx == 0 && homeRecVisiveis > 0) focoIdx = 1;
    else if (focoIdx >= 6 && focoIdx < 6 + homeMixVisiveis - 1) focoIdx++;
  } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    LtItem cur;
    if (focoIdx == 0) {
      if (lmus_atual(&cur)) irParaAba(ST_TOCANDO); else ptTocarHome(0, 1);
    } else if (focoIdx >= 1 && focoIdx <= homeRecVisiveis) ptTocarHome(focoIdx - 1, 1);
    else if (focoIdx >= 6 && focoIdx < 6 + homeMixVisiveis) {
      int i = focoIdx - 6;
      LtItem pvTmp[2];
      int temPv = legacytube_disponivel() && lmus_lista_itens(LM_L_PARAVOCE, pvTmp, 2) > 0;
      ptTocarHome(temPv ? i : (i + 1), temPv ? 2 : 0);
    }
  }
}

void lmstudio_ui_desenhar(Uint32 agora) {
  (void)agora;
  float esc = lmEsc(), escAnt = gfx_escala();
  gfx_escala_sair(esc);
  float W = ST_W, H = ST_H;

  ponteiro_rolagem(stRolar);

  int usaBlur = (aba == ST_TOCANDO || aba == ST_FILA);
  desenharFundoStudio(W, H, usaBlur);

  if (aba != ST_TOCANDO && aba != ST_FILA) {
    if (modoCelular()) desenharTopoCelular(W);
    else desenharTopoTV(W);
  }

  if (aba == ST_INICIO) desenharInicio(W, H);
  else if (aba == ST_EXPLORAR) desenharExplorar(W, H);
  else if (aba == ST_BIBLIOTECA || aba == ST_SERVIDOR) desenharBiblioteca(W, H);
  else if (aba == ST_TOCANDO) desenharTocando(W, H);
  else if (aba == ST_FILA) desenharFila(W, H);

  if (modoCelular() && aba != ST_TOCANDO) desenharDockCelular(W, H);

  if (lyricsSheet) desenharLyricsSheet(W, H);
  if (srvModal) desenharSrvModal(W, H);
  if (shareModal) desenharShareModal(W, H);
  if (contaModal) desenharContaModal(W, H);

  if (eqtela_aberta()) eqtela_desenhar(agora);
  if (teclado_aberto()) teclado_desenhar(agora);
  gfx_escala_sair(escAnt);
}
