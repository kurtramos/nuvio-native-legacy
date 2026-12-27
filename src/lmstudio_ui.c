// Ver lmstudio_ui.h.
// LEGACYMUSIC STUDIO (V2, step 6): TV (D-pad) e Mobile (toque, 320 px -> 4K),
// 5 skins de Tocando agora (Padrao, Vinil translucido com 16 acabamentos + rotulo
// giratorio + braco cromado + slide-in, Poster com letras palavra-por-palavra +
// visualizador em arco, Fita com dois carreteis de rolo, Hardware com 4 maquinas
// em lmstudio_hw.inc, que tem tambem o painel Caminho do audio), Inicio, Explorar, Biblioteca Hi-Res (grade de albuns,
// Artistas/Pastas/Playlists .m3u/.pls, Ordenar, SAF/USB), Meu servidor
// (Subsonic/Navidrome) e Fila Familiar/Descoberta com mover/segurar OK.
#include "lmstudio_ui.h"
#include "lmcapa.h"
#include "lmstudio_core.h"
#include "lmstudio_lib.h"
#include "ajustes.h"
#include "dados.h"
#include "eqtela.h"
#include "escala.h"
#include "gfx.h"
#include "idioma.h"
#include "idiomacod.h"
#include "ilha.h"
#include "js.h"
#include "layout.h"
#include "legacytube.h"
#include "lmaddon.h"
#include "lmaddontela.h"
#include "lmcaminho.h"
#include "lmilha.h"
#include "lmletra.h"
#include "lmnivel.h"
#include "lmusica.h"
#include "ltbib.h"
#include "perfis.h"
#include "perfiltv.h"
#include "sessao.h"
#include "som.h"
#include "someq.h"
#include "ponteiro.h"
#include "premium_anim.h"
#include "teclado.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include "text.h"
#include "video.h"
#include "ytconta.h"
#include <ctype.h>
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
// O piso nao encolhe com o Tamanho do texto (85% de fabrica): dedo e dedo.
static float lmEsc(void) { return modoCelular() ? fmaxf(escala_min(1.25f), 1.25f) : 1.0f; }
#define ST_W (NV_LAYOUT_REAL_W / lmEsc())
#define ST_H (NV_LAYOUT_REAL_H / lmEsc())
#define TOQUE_MIN 132.0f // 44 dp no telefone (1080 = lado curto)
static int retrato(void) { return modoCelular() && ST_H > ST_W; }
static int animRed(void) { return ajustes_animacoes_reduzidas() || pa_nivel() == PA_PARADO; }
// Caixa fraca (Mali-4xx/Midgard ou efeitos leves/minimos): sem brilhos de tela
// cheia, sem reflexos sobrepostos; cada camada de tela cheia custa caro la.
static int fraco(void) { return ptv_gpu_fraca_atual() || gfx_efeitos_minimos() || gfx_efeitos_leves(); }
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
// Recebem o texto PRONTO (i18n no chamador): quase tudo aqui e titulo, artista
// ou nome de lista, e "Azul" saia "Blue".
// A origem do som: o nome que a pessoa deu ao servidor vai cru; os dois nomes
// de fabrica (lmstudio_lib.c) sao texto do app.
static const char *nomeOrigem(const char *s) {
  return !strcmp(s, "Meu servidor") || !strcmp(s, "Este aparelho") ? i18n(s) : s;
}
static void dTxt(TxtEstilo es, const char *s, float x, float y, int r, int g, int b, int a) {
  if (!s || !s[0]) return;
  txt_desenhar(txt_linha_cru(es, s, r, g, b, a), x, y);
}
static void dTxtLim(TxtEstilo es, const char *s, float x, float y, float maxW, int r, int g, int b, int a) {
  if (!s || !s[0] || maxW < 8.0f) return;
  txt_desenhar(txt_linha_corta_cru(es, s, r, g, b, a, maxW), x, y);
}
static void dTxtC(TxtEstilo es, const char *s, float cx, float cy, float maxW, int r, int g, int b, int a) {
  if (!s || !s[0]) return;
  TxtLinha l = maxW > 8.0f ? txt_linha_corta_cru(es, s, r, g, b, a, maxW) : txt_linha_cru(es, s, r, g, b, a);
  txt_desenhar(l, cx - l.w * 0.5f, cy - l.h * 0.5f);
}
static float largTxt(TxtEstilo es, const char *s) {
  if (!s || !s[0]) return 0.0f;
  return txt_linha_cru(es, s, 255, 255, 255, 255).w;
}
// A LETRA DA MUSICA NAO PASSA PELO i18n: um verso ("Home") e, mais ainda, uma
// palavra solta ("amor", "qui") pode ser igual a uma chave e saia traduzida.
static void dVerso(TxtEstilo es, const char *s, float x, float y, float maxW, int r, int g, int b, int a) {
  if (!s || !s[0] || maxW < 8.0f) return;
  txt_desenhar(txt_linha_corta_cru(es, s, r, g, b, a, maxW), x, y);
}
static float largVerso(TxtEstilo es, const char *s) { return (float)txt_largura_familia(es, s, txt_fonte_interface()); }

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
static int buscaAddons = 0;      // esta busca pergunta aos addons de musica (lmstudio_busca.inc)
static void buscaComecar(int digitada);
static void buscaFechar(void);
static void deAbrir(void);
static int permOkAnt = -1;

static int filaReordenando = 0;
static int filaBaseFoco = 0;    // 0 Aleatorio, 1 Repetir, 2 AutoPlay
static Uint32 okSeguraDesde = 0;
static int okSeguraConsumido = 0;
static int lyricsSheet = 0;
static int lyricsFoco = 0;      // 0 fechar, 1 romanizar, 2 offset-, 3 offset+, 4 compartilhar
static Uint32 letraManualAte = 0;
static int shareModal = 0;
static int maisModal = 0;       // Studio 2: o menu "..." do Tocando agora
static int maisFoco = 0;        // 0 Equalizador, 1 Repetir, 2 Reproducao automatica, 3 Estilo do player,
                                // 4 Caminho do audio, 5 Aleatorio, 6 Fila, 7 Compartilhar
static int deModal = 0;         // "Tocar de" (lmstudio_tocarde.inc)
static float deScroll = 0.0f, deMaxScroll = 0.0f, buscaScroll = 0.0f, buscaMaxScroll = 0.0f;
// Hardware: a gaveta de metal (0 fechada, 1 Fila, 2 Letras), quanto ja saiu
// (0..1, animado em hwPasso) e a rolagem da fila dentro dela.
static int hwGaveta = 0;
static float hwGavetaT = 0.0f;
static float hwGavScroll = 0.0f, hwGavMaxScroll = 0.0f;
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
// The audio path page (lmcaminho.h) in the colours of the cover.
static void caminhoCores(void) { lmcaminho_cores(palAtual.brilho, palAtual.fundo, palAtual.acento); }
static void caminhoAbrir(void) { caminhoCores(); lmcaminho_abrir(2); }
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
static LmsFaixa *libCache;                           // cresce com o servidor
static int libCacheCab;
static unsigned libCacheVer = 1;                     // muda a cada releitura
static int libCacheN = 0;
static LmsPlaylistMeta plCache[LMS_PL_LIST_MAX];
static int plCacheN = 0;
static unsigned libCacheGer = 0;
static int libCacheFonte = -1, libCacheHiRes = -1;

#define ST_GRP_MAX 2000
typedef struct {
  char chave[140];
  char sub[120];
  char badge[32];
  char primeiroId[24];
  int  nFaixas;
  unsigned albumH;                                   // dois albuns com o mesmo nome no servidor
  int  qual, ordem;
} StGrupo;
static StGrupo *libGrupos;                           // ST_GRP_MAX, na primeira leitura
static int libGruposN = 0;
static int libGruposFiltro = -1, libGruposSort = -1;

static int fonteEfetiva(void) { return (aba == ST_SERVIDOR) ? LMS_FONT_SERV : fonteSel; }

static int libCols(float gw) {
  if (libFiltro == 3) return 1;
  if (modoCelular()) return 2;
  if (gw > 1050.0f) return 5;
  if (gw > 800.0f) return 4;
  return 3;
}

// Ordenar vale para os cartoes (album, artista, pasta); as faixas de cada um
// ficam na ordem do album.
static int cmpAZ(const void *a, const void *b) {
  const StGrupo *x = a, *y = b;
  int c = strcasecmp(x->chave, y->chave);
  return c ? c : x->ordem - y->ordem;
}
static int cmpQual(const void *a, const void *b) {
  const StGrupo *x = a, *y = b;
  return x->qual != y->qual ? (x->qual < y->qual ? 1 : -1) : x->ordem - y->ordem;
}
static const char *grupoChave(const LmsFaixa *f) {
  return (libFiltro == 0) ? (f->album[0] ? f->album : f->titulo)
       : (libFiltro == 1) ? (f->artista[0] ? f->artista : i18n("Artista desconhecido"))
       : (f->pasta[0] ? f->pasta : f->origem == LMS_FONT_SERV ? i18n("Meu servidor") : i18n("Este aparelho"));
}

static void reconstruirGrupos(void) {
  static short tab[ST_GRP_MAX * 2 + 1];              // chave -> grupo (0 = livre): milhares de faixas
  const unsigned nTab = sizeof tab / sizeof *tab;
  libGruposN = 0;
  libGruposFiltro = libFiltro; libGruposSort = libSort;
  if (libFiltro == 3) return;
  if (!libGrupos && !(libGrupos = malloc(sizeof *libGrupos * ST_GRP_MAX))) return;
  memset(tab, 0, sizeof tab);
  for (int i = 0; i < libCacheN; i++) {
    const LmsFaixa *f = &libCache[i];
    const char *chave = grupoChave(f);
    unsigned alb = libFiltro == 0 ? f->albumH : 0, h = 2166136261u ^ alb;
    int achou = -1, q = f->bits * 100000 + f->hz + f->kbps;
    for (const char *p = chave; *p; p++) h = (h ^ (unsigned)tolower((unsigned char)*p)) * 16777619u;
    for (h %= nTab; tab[h]; h = (h + 1) % nTab) {
      const StGrupo *g = &libGrupos[tab[h] - 1];
      if (g->albumH == alb && !strcasecmp(g->chave, chave)) { achou = tab[h] - 1; break; }
    }
    if (achou >= 0) {
      libGrupos[achou].nFaixas++;
      if (q > libGrupos[achou].qual) libGrupos[achou].qual = q;
      if (f->ehCue) snprintf(libGrupos[achou].badge, sizeof libGrupos[0].badge, "CUE · %d", libGrupos[achou].nFaixas);
    } else if (libGruposN < ST_GRP_MAX) {
      StGrupo *g = &libGrupos[libGruposN++];
      tab[h] = (short)libGruposN;
      memset(g, 0, sizeof *g);
      g->albumH = alb; g->qual = q; g->ordem = libGruposN;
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
  if (libSort && libGruposN > 1) qsort(libGrupos, (size_t)libGruposN, sizeof *libGrupos, libSort == 1 ? cmpAZ : cmpQual);
}

static void atualizarLibCache(void) {
  unsigned g = lmstudio_lib_geracao();
  int fEf = fonteEfetiva(), total;
  if (g == libCacheGer && libCacheFonte == fEf && libCacheHiRes == libSoHiRes) {
    if (libGruposFiltro != libFiltro || libGruposSort != libSort) reconstruirGrupos();
    return;
  }
  total = lmstudio_lib_contagens(NULL, NULL, NULL, NULL);
  if (total > libCacheCab || total < libCacheCab / 4) {   // folga pequena: acompanha o tamanho da biblioteca
    int cab = total + 64;
    LmsFaixa *v = realloc(libCache, sizeof *v * (size_t)cab);
    if (v) { libCache = v; libCacheCab = cab; }
  }
  libCacheN = libCache ? lmstudio_lib_faixas(fEf, libSoHiRes, libCache, libCacheCab) : 0;
  libCacheVer++;
  plCacheN = lmstudio_lib_playlists(plCache, LMS_PL_LIST_MAX);
  libCacheGer = g;
  libCacheFonte = fEf;
  libCacheHiRes = libSoHiRes;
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
  // O historico guarda a musica de um addon sem a capa: ela esta no mapa dele.
  if (lmaddon_eh(it->id)) { lmaddon_capa(it->id, buf, n); return buf; }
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
  int fr = fraco();
  if (blurTex && !glIsTexture(blurTex)) { blurTex = 0; blurKey[0] = 0; palId[0] = 0; }
  float tr = f[0] * 0.55f + 0.010f, tg = f[1] * 0.55f + 0.014f, tb = f[2] * 0.55f + 0.014f;
  if (comBlur == 1 && blurTex && ajustes_lm_cores_capa()) {
    // Arte desfocada (16x16 pre-borrada, sem custo por quadro) cobrindo a tela e
    // tingida pela cor de fundo da capa NA MESMA PASSADA (uFoco do GFX_SNAP):
    // uma camada opaca de tela cheia em vez de tres.
    gfx_rect(tela, blurTex, GFX_SNAP, 0.70f, 0, 0, 0, tr, tg, tb, 1.0f);
  } else {
    gfx_cor(tela, 0, tr, tg, tb, 1.0f);
  }
  // Poster: fundo liso na cor exata para onde a arte esvanece (sem emenda).
  if (comBlur == 2) return;
  if (!gfx_efeitos_minimos()) {
    // Brilho principal (alto-esquerda) na cor da capa: fica ate na caixa fraca
    // (uma mancha so); o segundo brilho e o veu de base so fora dela.
    gfx_rect((GfxRect){-W * 0.25f, -H * 0.50f, W * 0.95f, H * 1.15f}, 0, GFX_SOMBRA, 0.75f, 0, 0, 0.5f,
             br[0], br[1], br[2], comBlur ? 0.42f : 0.62f);
    if (!fr)
      gfx_rect((GfxRect){W * 0.38f, -H * 0.45f, W * 0.80f, H * 0.85f}, 0, GFX_SOMBRA, 0.55f, 0, 0, 0.5f,
               ac[0] * 0.60f, ac[1] * 0.60f, ac[2] * 0.60f, comBlur ? 0.26f : 0.30f);
  }
  if (!fr) gfx_rect((GfxRect){0, H * 0.55f, W, H * 0.45f}, 0, GFX_VEU_BAIXO, 0, 0, 0, 0, 0, 0, 0, comBlur ? 0.50f : 0.62f);
}

// Capa maior para o hero/poster: as miniaturas do YouTube Music vem em 60-120 px
// (=w120-h120...) e ficam pixeladas em tela cheia; pede 544 px.
static const char *capaGrande(const char *u, char *buf, size_t n) {
  if (!u || !u[0]) return u ? u : "";
  const char *g = strstr(u, "googleusercontent.com");
  if (!g) g = strstr(u, "ggpht.com");
  if (g) {
    const char *eq = strrchr(u, '=');
    if (eq && eq > g && (eq[1] == 'w' || eq[1] == 's')) {
      snprintf(buf, n, "%.*s=w544-h544-l90-rj", (int)(eq - u), u);
      return buf;
    }
  }
  const char *v = strstr(u, "i.ytimg.com/vi/");
  if (v) {
    const char *b = strrchr(u, '/');
    if (b && (!strncmp(b, "/default.jpg", 12) || !strncmp(b, "/mqdefault.jpg", 14))) {
      snprintf(buf, n, "%.*s/hqdefault.jpg", (int)(b - u), u);
      return buf;
    }
  }
  return u;
}

static void desenharCapa(GfxRect r, float raio, const char *url, int foco) {
  char usada[700];
  GLuint t = lmcapa_tex(url, r.w, usada, sizeof usada);   // sharp for this size
  if (t) {
    gfx_tex_aspect_atual = tex_aspecto(usada);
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
  if (fraco() || a <= 0.01f) return;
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
  TxtLinha l = txt_linha_corta_cru(TXT_BODY, rotulo ? rotulo : "", tr, tg, tb, 255, r.w - (icone ? is + 34.0f : 22.0f));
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
  LmNivel n;
  int ha = anima && lmnivel_ha();
  if (ha) lmnivel_ler(SDL_GetTicks(), &n);
  for (int i = 0; i < 3; i++) {
    float e = ha ? 0.16f + 0.84f * fmaxf(n.faixa[i * 5 / 2], n.faixa[i * 5 / 2 + 1] * 0.8f) : anima ? 0.35f + 0.65f * fabsf(sinf(fase * 4.2f + i * 1.7f)) : (i == 1 ? 1.0f : 0.6f);
    float bh = h * e;
    gfx_cor((GfxRect){x + i * bw * 2.0f, y + h - bh, bw, bh}, bw * 0.5f / fmaxf(bh, 1.0f),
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
  maisModal = 0;
  lmcaminho_fechar();
  deModal = 0;
  hwGaveta = 0; hwGavetaT = 0.0f;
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
    focoIdx = (ajustes_lm_skin() == 2) ? 7 : 1; // foco nasce no play, como no mockup
    vinilSlide = animRed() ? 1.0f : 0.0f;
  } else {
    zona = ST_Z_CONTEUDO;
  }
}

static void ptAba(int a, int b) { (void)b; irParaAba(a); }
// Hardware ja escolhido: escolher de novo troca a maquina (a ordem do mockup).
static void ptSkin(int a, int b) {
  (void)b;
  if (a == 4 && ajustes_lm_skin() == 4) { ajustes_lm_definir_maquina((ajustes_lm_maquina() + 1) % 4); return; }
  ajustes_lm_definir_skin(a);
  if (a == 1) vinilSlide = animRed() ? 1.0f : 0.0f;
}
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
static void ptAjustes(int a, int b) { (void)a; (void)b; ajustes_pedir_abrir_modulo(4); }
static void ptConta(int a, int b) { (void)a; (void)b; contaModal = 1; contaFoco = 0; }
static void ptBuscar(int a, int b) {
  (void)a; (void)b;
  buscando = 1;
  teclado_abrir_com(i18n("Buscar música ou artista"), i18n("Música, artista ou álbum"), 120, TECLADO_ALFA_BUSCA, buscaTxt);
  teclado_aceitar_utf8(1);
}
static void ptLimparBusca(int a, int b) { (void)a; (void)b; buscaFechar(); buscaTxt[0] = 0; }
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
    buscaComecar(0);
  }
}

static void tocarGrupoLib(int gIdx) {
  atualizarLibCache();
  if (gIdx < 0 || gIdx >= libGruposN) return;
  const char *chave = libGrupos[gIdx].chave;
  unsigned alb = libGrupos[gIdx].albumH;
  LtItem fila[LM_FILA_MAX];
  int n = 0;
  for (int i = 0; i < libCacheN && n < LM_FILA_MAX; i++) {
    const LmsFaixa *f = &libCache[i];
    if ((libFiltro || f->albumH == alb) && !strcasecmp(grupoChave(f), chave)) lmstudio_lib_para_ltitem(f, &fila[n++]);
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
  if (idx >= 0 && idx < n) { lmus_tocar_lista(v, n, idx); irParaAba(ST_TOCANDO); }
}

// SALVAR A MUSICA DE UM ADDON. As Salvas vao para os outros aparelhos e para a
// conta do YouTube, e o id e a capa de um addon sao so dele (o link pode levar
// uma chave da pessoa). Entao fica salva a mesma musica no YouTube Music; ela
// continua tocando do addon, pela ordem. Sem par la, nao da para salvar.
// (lmus_salvar_alternar cuida disso e da espera.)

static void ptCtrl(int ac, int b) {
  (void)b;
  LtItem cur; int tem = lmus_atual(&cur);
  if (ac == 0) lmus_anterior();
  else if (ac == 1) lmus_alternar_pausa();
  else if (ac == 2) lmus_proxima();
  else if (ac == 3 && tem && !lmus_id_local(cur.id)) lmus_salvar_alternar(&cur);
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
  else if (ac == 15) { maisModal = 1; maisFoco = 0; }
  else if (ac == 16) ajustes_lm_definir_radio_fim(!ajustes_lm_radio_fim());
  else if (ac == 17) lmus_parar();   // a tecla Parar do Hardware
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
static void ptFecharSheet(int a, int b) { (void)a; (void)b; lyricsSheet = 0; shareModal = 0; srvModal = 0; contaModal = 0; maisModal = 0; lmcaminho_fechar(); deModal = 0; }
static void ptSyncYt(int a, int b) {
  (void)a; (void)b;
  if (ytconta_ligada()) {
    ytconta_garantir(1);
    ilha_avisar("ytconta_sync", ILHA_INFO, "aj_refresh-cw", i18n("Sincronizando conta do YouTube…"), 2600u, 0);
  } else {
    ajustes_pedir_abrir_modulo(5);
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
  int letra = !deModal && (lyricsSheet || (aba == ST_TOCANDO && hwGaveta == 2));
  if (deModal) { v = &deScroll; mx = deMaxScroll; }
  else if (letra) { v = &letraScroll; mx = letraMaxScroll; }
  else if (aba == ST_TOCANDO && hwGaveta == 1) { v = &hwGavScroll; mx = hwGavMaxScroll; }
  else if (aba == ST_BIBLIOTECA || aba == ST_SERVIDOR) { v = &libScroll; mx = libMaxScroll; }
  else if (aba == ST_FILA) { v = &filaScroll; mx = filaMaxScroll; }
  else if (aba == ST_INICIO && buscaAtiva) { v = &buscaScroll; mx = buscaMaxScroll; }
  else if (modoCelular() && aba == ST_INICIO) { v = &homeScroll; mx = homeMaxScroll; }
  if (!v || mx <= 1.0f) return 0;
  if (e->fase == PONT_ROL_INICIO) return 1;
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    float n = *v - e->delta / lmEsc();
    int parou = (n <= 0.0f || n >= mx);
    if (n < 0.0f) n = 0.0f;
    if (n > mx) n = mx;
    *v = n;
    if (letra) letraManualAte = SDL_GetTicks() + 5000u;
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
    if (comGlow && !fraco())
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
  float abasW = 0.0f;
  for (int i = 0; i < 4; i++) abasW += largTxt(TXT_CALLOUT, abas[i]) + 52.0f + 14.0f;
  if (lmus_atual(&cur)) {
    // A pilula "tocando" so entra se as quatro abas continuarem inteiras.
    float pw = fminf(330.0f, limAbas - tx - abasW - 24.0f);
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

// Telefone: onde comecam a barra de baixo e, com musica, o mini player sobre ela.
static float dockCelNav(float H) { return H - fmaxf(62.0f, toqueMin()) - 12.0f; }
static float dockCelTopo(float H, int comMusica) { return dockCelNav(H) - (comMusica ? fmaxf(66.0f, toqueMin()) + 10.0f : 0.0f); }
static void desenharDockCelular(float W, float H) {
  LtItem cur; int tem = lmus_atual(&cur);
  float navH = fmaxf(62.0f, toqueMin());
  float navY = dockCelNav(H);

  if (tem && aba != ST_TOCANDO) {
    float mh = fmaxf(66.0f, toqueMin());
    float my = dockCelTopo(H, 1);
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
// Cabecalho de secao (mockup: 30 px bold) e retorna o y logo abaixo.
static float cabecalho(const char *t, float x, float y) {
  TxtLinha l = txt_linha(modoCelular() ? TXT_G26B : TXT_G30B, t, 245, 248, 250, 255);
  txt_desenhar(l, x, y);
  return y + l.h + (modoCelular() ? 12.0f : 16.0f);
}

// Cartao quadrado com arte, titulo e subtitulo embaixo (Mixes, Em alta, Busca).
static void cartaoArte(GfxRect cr, const char *url, const char *tit, const char *sub, const char *selo, int foc) {
  if (foc) brilhoAtras(cr, 0.08f, 18.0f, palAtual.brilho[0], palAtual.brilho[1], palAtual.brilho[2], 0.55f);
  desenharCapa(cr, 0.08f, url, foc);
  if (selo && selo[0]) {
    TxtLinha sl = txt_linha_corta(TXT_G16B, selo, 8, 24, 20, 255, cr.w - 44.0f);
    GfxRect br = { cr.x + 12, cr.y + cr.h - sl.h - 22.0f, sl.w + 22.0f, sl.h + 10.0f };
    gfx_cor(br, 0.30f, palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.96f);
    txt_desenhar(sl, br.x + 11.0f, br.y + 5.0f);
  }
  float h1 = altTxt(TXT_G21B);
  dTxtLim(TXT_G21B, tit, cr.x, cr.y + cr.h + 12.0f, cr.w, foc ? 255 : 242, foc ? 255 : 246, foc ? 255 : 245, 255);
  dTxtLim(TXT_CAPTION, sub, cr.x, cr.y + cr.h + 14.0f + h1, cr.w, 160, 182, 176, 230);
}
static float alturaRotulosCartao(void) { return 18.0f + altTxt(TXT_G21B) + altTxt(TXT_CAPTION); }

#include "lmstudio_busca.inc"

static void desenharInicio(float W, float H) {
  float topo = modoCelular() ? 88.0f : 140.0f;
  if (buscaAtiva) { desenharBusca(W, H, topo); return; }

  float lx = x0();
  LtItem cur, inicio[24], rec[16], pv[16];
  int tem = lmus_atual(&cur);
  int nIni = legacytube_disponivel() ? legacytube_itens_slot(LT_SLOT_INICIO, inicio, 24) : 0;
  int nRec = obterRecentes(rec, 16);
  int nPv = legacytube_disponivel() ? lmus_lista_itens(LM_L_PARAVOCE, pv, 16) : 0;
  char cbuf[640];
  const float *ac = palAtual.acento;
  float claro[3]; tomClaro(0.30f, claro);
  char badge[64] = "";
  if (tem) {
    char codec[16] = ""; int bits = 0, hz = 0, kbps = 0;
    if (lmus_audio_detalhe(codec, sizeof codec, &bits, &hz, &kbps, NULL, 0))
      lms_badge_qualidade(codec, bits, hz, kbps, 2, 1, badge, sizeof badge);
  }
  const LtItem *dest = tem ? &cur : (nRec > 0 ? &rec[0] : (nIni > 0 ? &inicio[0] : NULL));

  // Texto do hero ancorado na base: legenda, titulo, artista e pilulas.
  #define HERO_TEXTO(hero, pad, estTit, pilH) do { \
    float hC = altTxt(TXT_CAPTION), hT = altTxt(estTit), hA = altTxt(TXT_CALLOUT); \
    float by = (hero).y + (hero).h - (pad) - (pilH); \
    float ty = by - 18.0f - hA - hT - hC - 4.0f; \
    dTxt(TXT_CAPTION, i18n("Continuar ouvindo"), (hero).x + (pad), ty, c255(claro[0]), c255(claro[1]), c255(claro[2]), 255); \
    dTxtLim(estTit, dest ? dest->titulo : i18n("Escolha uma música"), (hero).x + (pad), ty + hC + 4.0f, (hero).w - (pad) * 2, 250, 252, 252, 255); \
    dTxtLim(TXT_CALLOUT, dest ? dest->canal : "LegacyMusic Studio", (hero).x + (pad), ty + hC + 4.0f + hT, (hero).w - (pad) * 2, 205, 218, 214, 240); \
    const char *rp = tem ? i18n("Tocando agora") : i18n("Reproduzir"); \
    float pw = largTxt(TXT_G21B, rp) + 50.0f; \
    GfxRect pb = { (hero).x + (pad), by, pw, (pilH) }; \
    gfx_cor(pb, 0.5f, 0.97f, 0.99f, 0.98f, 0.98f); \
    dTxtC(TXT_G21B, rp, pb.x + pb.w * 0.5f, pb.y + pb.h * 0.5f, 0, 10, 20, 18, 255); \
    alvo(pb, NULL, tem ? ptAba : ptTocarHome, tem ? ST_TOCANDO : 0, tem ? 0 : 1); \
    if (badge[0] && pb.x + pw + 20.0f + largTxt(TXT_G21B, badge) + 44.0f < (hero).x + (hero).w - (pad)) { \
      float bw = largTxt(TXT_G21B, badge) + 44.0f; \
      GfxRect qb = { pb.x + pw + 14.0f, by, bw, (pilH) }; \
      gfx_cor(qb, 0.5f, 0, 0, 0, 0.25f); \
      gfx_anel(qb, 0.5f, 1.6f, 1, 1, 1, 0.55f); \
      dTxtC(TXT_G21B, badge, qb.x + qb.w * 0.5f, qb.y + qb.h * 0.5f, 0, 240, 246, 244, 255); \
    } \
  } while (0)

  if (modoCelular()) {
    float y = topo - homeScroll;
    float cw = W - lx * 2.0f;
    y = cabecalho(i18n("Em destaque"), lx, y);
    GfxRect hero = { lx, y, cw, fminf(cw * 1.05f, H * 0.52f) };
    brilhoAtras(hero, 0.06f, 22.0f, palAtual.brilho[0], palAtual.brilho[1], palAtual.brilho[2], 0.50f);
    { char big[640]; desenharCapa(hero, 0.06f, dest ? capaGrande(capaDeItem(dest, cbuf, sizeof cbuf), big, sizeof big) : "", 0); }
    gfx_rect(hero, 0, GFX_VEU_CARD, 0, 0, 0, 0.06f, 0, 0, 0, 0.92f);
    HERO_TEXTO(hero, 22.0f, TXT_G30B, fmaxf(48.0f, toqueMin() * 0.5f));
    alvo((GfxRect){hero.x, hero.y, hero.w, hero.h * 0.6f}, NULL, tem ? ptAba : ptTocarHome, tem ? ST_TOCANDO : 0, tem ? 0 : 1);
    y += hero.h + 28.0f;

    y = cabecalho(i18n("Recentes"), lx, y);
    int mRec = nRec > 4 ? 4 : nRec;
    float h1 = altTxt(TXT_G21B), h2 = altTxt(TXT_CAPTION);
    float rH = fmaxf(fmaxf(76.0f, h1 + h2 + 20.0f), toqueMin());
    for (int i = 0; i < mRec; i++) {
      GfxRect r = { lx, y, cw, rH };
      int toc = tem && !strcmp(rec[i].id, cur.id);
      if (toc) gfx_cor(r, 0.18f, 1, 1, 1, 0.06f);
      float ad = rH - 12.0f;
      desenharCapa((GfxRect){r.x + 6, r.y + 6, ad, ad}, 0.16f, capaDeItem(&rec[i], cbuf, sizeof cbuf), 0);
      float ty = r.y + (rH - h1 - h2) * 0.5f;
      dTxtLim(TXT_G21B, rec[i].titulo, r.x + ad + 22, ty, r.w - ad - 40, 245, 248, 250, 255);
      dTxtLim(TXT_CAPTION, rec[i].canal, r.x + ad + 22, ty + h1, r.w - ad - 40, 170, 188, 182, 230);
      alvo(r, NULL, ptTocarHome, i, 1);
      y += rH + 8.0f;
    }

    // Fileira Mixes com rolagem horizontal (3o+ cartao acessivel sem corte!)
    y += 16.0f;
    y = cabecalho(i18n("Feito para você"), lx, y);
    float mw = fmaxf(152.0f, (cw - 14.0f) * 0.46f);
    float rot = alturaRotulosCartao();
    float mh = mw + rot;
    int nMix = 4;
    float totalMixW = nMix * (mw + 14.0f) - 14.0f;
    mixMaxScroll = totalMixW > cw ? totalMixW - cw : 0.0f;
    if (mixScroll < 0.0f) mixScroll = 0.0f;
    if (mixScroll > mixMaxScroll) mixScroll = mixMaxScroll;
    mixBandY0 = y; mixBandY1 = y + mh;
    gfx_recorte(lx, y - 4, cw, mh + 8);
    for (int i = 0; i < nMix; i++) {
      float mx = lx + i * (mw + 14.0f) - mixScroll;
      if (mx + mw < lx || mx > lx + cw) continue;
      const LtItem *src = (i < nPv) ? &pv[i] : (i < nIni ? &inicio[i] : NULL);
      cartaoArte((GfxRect){mx, y, mw, mw}, src ? capaDeItem(src, cbuf, sizeof cbuf) : "",
                 src ? src->titulo : i18n("Descoberta"), src ? src->canal : "", NULL, 0);
      if (src) {
        float hx0 = fmaxf(mx, lx), hx1 = fminf(mx + mw, lx + cw);
        if (hx1 > hx0 + 4.0f) ponteiro_alvo(hx0, y, hx1 - hx0, mh, NULL, ptTocarHome, i, (i < nPv) ? 2 : 0);
      }
    }
    gfx_sem_recorte();
    homeMaxScroll = fmaxf(0.0f, (y + homeScroll + mh + 200.0f) - H);
    return;
  }

  // --- TV Home (mockup TV-Studio-Home) ---
  float y = topo + 12.0f;
  float availW = W - lx - 48.0f;
  float rot = alturaRotulosCartao();
  float hHead = altTxt(TXT_G30B) + 16.0f;
  int nMix = (nPv > 0) ? (nPv < 6 ? nPv : 6) : (nIni > 1 ? (nIni - 1 < 6 ? nIni - 1 : 6) : 0);
  float gap = 30.0f;
  float mw = (availW - gap * 5.0f) / 6.0f;
  float heroH = H - y - 34.0f - hHead - mw - rot - 24.0f;
  if (heroH > 520.0f) heroH = 520.0f;
  if (heroH < 300.0f) { heroH = 300.0f; mw = fmaxf(150.0f, H - y - heroH - 34.0f - hHead - rot - 24.0f); }
  float heroW = fminf(availW * 0.49f, heroH * 1.75f);
  GfxRect hero = { lx, y, heroW, heroH };
  int focHero = (zona == ST_Z_CONTEUDO && focoIdx == 0);
  brilhoAtras(hero, 0.05f, focHero ? 34.0f : 26.0f, palAtual.brilho[0], palAtual.brilho[1], palAtual.brilho[2], focHero ? 0.75f : 0.50f);
  { char big[640]; desenharCapa(hero, 0.05f, dest ? capaGrande(capaDeItem(dest, cbuf, sizeof cbuf), big, sizeof big) : "", focHero); }
  gfx_rect(hero, 0, GFX_VEU_CARD, 0, 0, 0, 0.05f, 0, 0, 0, 0.90f);
  HERO_TEXTO(hero, 40.0f, TXT_TITULO3, 50.0f);
  alvo((GfxRect){hero.x, hero.y, hero.w, hero.h - 110.0f}, NULL, tem ? ptAba : ptTocarHome, tem ? ST_TOCANDO : 0, tem ? 0 : 1);

  // Recentes
  float rx = lx + heroW + 44.0f;
  float rw = W - rx - 48.0f;
  float ry = cabecalho(i18n("Recentes"), rx + 4.0f, y + 2.0f);
  homeRecVisiveis = 0;
  float h1 = altTxt(TXT_G26B), h2 = altTxt(TXT_CAPTION);
  float rowH = fmaxf(96.0f, h1 + h2 + 26.0f), rowGap = 10.0f;
  int mRec = nRec > 5 ? 5 : nRec;
  for (int i = 0; i < mRec; i++) {
    GfxRect rr = { rx, ry + i * (rowH + rowGap), rw, rowH };
    if (rr.y + rr.h > y + heroH + 4.0f) break;
    int foc = (zona == ST_Z_CONTEUDO && focoIdx == 1 + i);
    int toc = tem && !strcmp(rec[i].id, cur.id);
    if (foc) { gfx_cor(rr, 0.16f, 1, 1, 1, 0.13f); gfx_anel_fora(rr, 0.16f, 3.0f, 3.0f, 1, 1, 1, 0.98f); }
    else if (toc) gfx_cor(rr, 0.16f, 1, 1, 1, 0.07f);
    float ad = rowH - 20.0f;
    desenharCapa((GfxRect){rr.x + 10, rr.y + 10, ad, ad}, 0.14f, capaDeItem(&rec[i], cbuf, sizeof cbuf), 0);
    char dur[16] = "";
    const char *dir = NULL;
    if (toc) dir = i18n("TOCANDO");
    else if (rec[i].duracao > 0) { fmtTempo((double)rec[i].duracao, dur, sizeof dur); dir = dur; }
    float dw = dir ? largTxt(toc ? TXT_G16B : TXT_CAPTION, dir) + 30.0f : 0.0f;
    float ty = rr.y + (rowH - h1 - h2) * 0.5f;
    dTxtLim(TXT_G26B, rec[i].titulo, rr.x + ad + 34, ty, rr.w - ad - 50 - dw, 245, 248, 250, 255);
    dTxtLim(TXT_CAPTION, rec[i].canal, rr.x + ad + 34, ty + h1, rr.w - ad - 50 - dw, 170, 188, 182, 235);
    if (dir) {
      TxtLinha dl = toc ? txt_linha_cru(TXT_G16B, dir, c255(ac[0]), c255(ac[1]), c255(ac[2]), 255)
                        : txt_linha_cru(TXT_CAPTION, dir, 185, 200, 196, 235);
      txt_desenhar(dl, rr.x + rr.w - 20.0f - dl.w, rr.y + (rowH - dl.h) * 0.5f);
    }
    alvo(rr, NULL, ptTocarHome, i, 1);
    homeRecVisiveis++;
  }

  // Feito para voce
  float my = cabecalho(i18n("Feito para você"), lx, y + heroH + 34.0f);
  homeMixVisiveis = nMix;
  for (int i = 0; i < nMix; i++) {
    const LtItem *src = (nPv > 0) ? &pv[i] : &inicio[i + 1];
    GfxRect mr = { lx + i * (mw + gap), my, mw, mw };
    int foc = (zona == ST_Z_CONTEUDO && focoIdx == 6 + i);
    cartaoArte(mr, capaDeItem(src, cbuf, sizeof cbuf), src->titulo, src->canal, NULL, foc);
    alvo((GfxRect){mr.x, mr.y, mr.w, mr.h + rot}, NULL, ptTocarHome, nPv > 0 ? i : (i + 1), nPv > 0 ? 2 : 0);
  }
  #undef HERO_TEXTO
}

// --- Tela Explorar ---------------------------------------------------------------
static void desenharExplorar(float W, float H) {
  float lx = x0();
  float y = modoCelular() ? 88.0f : 140.0f;
  float availW = W - lx - (modoCelular() ? 24.0f : 48.0f);

  y = cabecalho(i18n("Humores e gêneros"), lx, y);
  const char *moods[8] = {
    i18n("Calmo"), i18n("Foco"), i18n("Treino"), i18n("Festa"),
    i18n("Acústico"), "Jazz", "Lo-Fi", i18n("Clássicos")
  };
  static const char *const MI[8] = { "aj_leaf", "aj_target", "aj_flame", "aj_party-popper",
                                     "aj_music-2", "aj_audio-lines", "aj_moon", "aj_music" };
  static const float MC[8][3] = {
    {0.18f, 0.56f, 0.52f}, {0.22f, 0.44f, 0.72f}, {0.78f, 0.30f, 0.28f}, {0.68f, 0.28f, 0.66f},
    {0.72f, 0.48f, 0.24f}, {0.32f, 0.36f, 0.64f}, {0.42f, 0.30f, 0.62f}, {0.44f, 0.50f, 0.38f}
  };
  int cols = modoCelular() ? 2 : 4;
  float gap = modoCelular() ? 14.0f : 22.0f;
  float mw = (availW - gap * (cols - 1)) / cols;
  float mh = modoCelular() ? fmaxf(84.0f, toqueMin()) : fmaxf(110.0f, altTxt(TXT_G30B) + 54.0f);
  for (int i = 0; i < 8; i++) {
    int c = i % cols, r = i / cols;
    GfxRect mr = { lx + c * (mw + gap), y + r * (mh + gap), mw, mh };
    int foc = (zona == ST_Z_CONTEUDO && focoIdx == i);
    if (foc) brilhoAtras(mr, 0.16f, 18.0f, MC[i][0], MC[i][1], MC[i][2], 0.60f);
    gfx_cor(mr, 0.16f, MC[i][0] * 0.42f, MC[i][1] * 0.42f, MC[i][2] * 0.42f, 1.0f);
    gfx_luz_canto(mr, 0.16f, mr.w * 0.95f, mr.h * 0.1f, mr.w * 0.85f, MC[i][0], MC[i][1], MC[i][2], 0.85f);
    float is = mh * 0.62f;
    gfx_icone((GfxRect){mr.x + mr.w - is - 18.0f, mr.y + (mh - is) * 0.5f, is, is}, MI[i], 1, 1, 1, 0.22f);
    if (foc) gfx_anel_fora(mr, 0.16f, 4.0f, 4.0f, 1, 1, 1, 0.98f);
    else gfx_anel(mr, 0.16f, 1.0f, 1, 1, 1, 0.12f);
    TxtLinha t = txt_linha_corta(modoCelular() ? TXT_G26B : TXT_G30B, moods[i], 250, 252, 252, 255, mr.w - is - 40.0f);
    txt_desenhar(t, mr.x + 26.0f, mr.y + (mh - t.h) * 0.5f);
    alvo(mr, NULL, ptMood, i, 0);
  }
  y += (8 / cols) * (mh + gap) + 20.0f;

  y = cabecalho(i18n("Em alta"), lx, y);
  if (!legacytube_disponivel()) {
    dTxt(TXT_BODY, i18n("Catálogo online disponível no Android; use Biblioteca ou Meu servidor."), lx, y + 6, 185, 198, 195, 230);
    return;
  }
  LtItem emAlta[12];
  int nA = legacytube_itens_slot(LT_SLOT_INICIO, emAlta, 12);
  int ac = modoCelular() ? 2 : 6;
  float g2 = modoCelular() ? 14.0f : 30.0f;
  float rot = alturaRotulosCartao();
  float aw = (availW - g2 * (ac - 1)) / ac;
  float maxH = H - y - rot - (modoCelular() ? 160.0f : 24.0f);
  if (aw > maxH) aw = maxH;
  if (aw < 120.0f) return;
  for (int i = 0; i < nA && i < ac; i++) {
    GfxRect cr = { lx + i * (aw + g2), y, aw, aw };
    int foc = (zona == ST_Z_CONTEUDO && focoIdx == 8 + i);
    cartaoArte(cr, emAlta[i].capa, emAlta[i].titulo, emAlta[i].canal, NULL, foc);
    alvo((GfxRect){cr.x, cr.y, cr.w, cr.h + rot}, NULL, ptTocarHome, i, 0);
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
  const float *ac = palAtual.acento;
  float claro[3]; tomClaro(0.30f, claro);

  float lx = x0();
  float gx = lx, gy = modoCelular() ? 88.0f : 150.0f;
  float gw = W - lx - (modoCelular() ? 24.0f : 48.0f);

  if (!modoCelular()) {
    float sw = fminf(420.0f, fmaxf(320.0f, W * 0.20f));
    TxtLinha cab = txt_linha(TXT_G16B, i18n("FONTES"), 150, 172, 166, 235);
    txt_desenhar(cab, lx + 22.0f, gy + 4.0f);
    float sy = gy + cab.h + 18.0f;
    const char *fNomes[4] = { i18n("Todas as músicas"), i18n("Pendrive USB"), i18n("Este aparelho"),
                              sc.nome[0] ? nomeOrigem(sc.nome) : i18n("Meu servidor") };
    static const char *const fIc[4] = { "aj_library", "aj_memory-stick", "aj_smartphone", "aj_server" };
    int fCnt[4] = { nTot, nUsb, nDisp, nServ };
    float rh = fmaxf(68.0f, altTxt(TXT_CALLOUT) + 30.0f);
    for (int i = 0; i < 4; i++) {
      GfxRect sr = { lx, sy + i * (rh + 6.0f), sw, rh };
      int ativa = (fEf == i);
      int foc = (zona == ST_Z_FONTES && focoIdx == i);
      if (ativa || foc) gfx_cor(sr, 0.22f, 1, 1, 1, foc ? 0.14f : 0.08f);
      if (foc) gfx_anel_fora(sr, 0.22f, 3.0f, 3.0f, 1, 1, 1, 0.98f);
      float is = 30.0f;
      gfx_icone((GfxRect){sr.x + 22, sr.y + (rh - is) * 0.5f, is, is}, fIc[i],
                ativa ? ac[0] : claro[0], ativa ? ac[1] : claro[1], ativa ? ac[2] : claro[2], 1.0f);
      char cnt[16]; snprintf(cnt, sizeof cnt, "%d", fCnt[i]);
      TxtLinha cl = txt_linha(TXT_CAPTION, cnt, 170, 190, 184, 235);
      TxtLinha nl = txt_linha_corta_cru(TXT_CALLOUT, fNomes[i], 245, 248, 250, 255, sr.w - 90 - cl.w - 30);
      txt_desenhar(nl, sr.x + 70, sr.y + (rh - nl.h) * 0.5f);
      if (i == 3 && sc.conectado) gfx_cor((GfxRect){sr.x + sr.w - 26 - cl.w - 22, sr.y + rh * 0.5f - 6, 12, 12}, 0.5f, ac[0], ac[1], ac[2], 1.0f);
      txt_desenhar(cl, sr.x + sr.w - 22 - cl.w, sr.y + (rh - cl.h) * 0.5f);
      alvo(sr, NULL, ptFonte, i, 0);
    }
    float ay = sy + 4 * (rh + 6.0f);
    GfxRect addR = { lx, ay, sw, rh };
    int focAdd = (zona == ST_Z_FONTES && focoIdx == 4);
    if (focAdd) { gfx_cor(addR, 0.22f, 1, 1, 1, 0.14f); gfx_anel_fora(addR, 0.22f, 3.0f, 3.0f, 1, 1, 1, 0.98f); }
    gfx_icone((GfxRect){addR.x + 22, addR.y + (rh - 30) * 0.5f, 30, 30}, "aj_plus", ac[0], ac[1], ac[2], 1.0f);
    const char *addTxt = i18n("+ Adicionar pasta USB");
    if (addTxt[0] == '+' && addTxt[1] == ' ') addTxt += 2;
    dTxtLim(TXT_CALLOUT, addTxt, addR.x + 70, addR.y + (rh - altTxt(TXT_CALLOUT)) * 0.5f, sw - 90, c255(ac[0]), c255(ac[1]), c255(ac[2]), 255);
    alvo(addR, NULL, ptEscolherPasta, 0, 0);

    float h1 = altTxt(TXT_G26B), h2 = altTxt(TXT_CAPTION);
    float bh = 54.0f;
    float cardH = 28 + h1 + 10 + h2 + 22 + bh + (sc.url[0] ? 12 + bh : 0) + 26;
    GfxRect card = { lx, ay + rh + 26.0f, sw, cardH };
    if (card.y + card.h > H - 16.0f) card.y = fmaxf(ay + rh + 8.0f, H - 16.0f - card.h);
    gfx_cor(card, 0.08f, 1, 1, 1, 0.055f);
    gfx_luz_canto(card, 0.08f, card.w * 0.2f, -card.h * 0.2f, card.w, 1, 1, 1, 0.05f);
    gfx_anel(card, 0.08f, 1.0f, 1, 1, 1, 0.10f);
    float cy = card.y + 26.0f;
    dTxtLim(TXT_G26B, i18n("Conectar ao meu servidor"), card.x + 26, cy, card.w - 52, 245, 248, 250, 255);
    cy += h1 + 8.0f;
    dTxtLim(TXT_CAPTION, sc.conectado ? sc.url : "Navidrome · Subsonic", card.x + 26, cy, card.w - 52, 170, 190, 184, 230);
    cy += h2 + 20.0f;
    desenharPilulaIc((GfxRect){card.x + 26, cy, card.w - 52, bh}, "aj_server",
                     sc.url[0] ? i18n("Editar servidor") : i18n("Conectar"), 1,
                     zona == ST_Z_FONTES && focoIdx == 5, ptSrvModal, 0, 0);
    if (sc.url[0]) {
      desenharPilulaIc((GfxRect){card.x + 26, cy + bh + 12, card.w - 52, bh}, "aj_unlink",
                       i18n("Desconectar"), 0, zona == ST_Z_FONTES && focoIdx == 6, ptSrvDesconectar, 0, 0);
    }

    gx = lx + sw + 44.0f;
    gw = W - gx - 48.0f;
  } else {
    const char *fNomes[4] = { i18n("Todas"), "USB", i18n("Aparelho"), i18n("Servidor") };
    float px = lx;
    float ph = fmaxf(52.0f, toqueMin() * 0.5f);
    for (int i = 0; i < 4; i++) {
      float pw = fmaxf(84.0f, largTxt(TXT_BODY, fNomes[i]) + 40.0f);
      if (px + pw > W - 16) break;
      desenharPilula((GfxRect){px, gy, pw, ph}, fNomes[i], fEf == i, 0, ptFonte, i, 0);
      px += pw + 10.0f;
    }
    gy += ph + 14.0f;
    float h1 = altTxt(TXT_G21B), h2 = altTxt(TXT_CAPTION);
    GfxRect scCard = { lx, gy, gw, fmaxf(h1 + h2 + 34.0f, toqueMin()) };
    gfx_cor(scCard, 0.22f, 1, 1, 1, 0.06f);
    gfx_anel(scCard, 0.22f, 1.0f, 1, 1, 1, 0.12f);
    gfx_icone((GfxRect){scCard.x + 18, scCard.y + (scCard.h - 34) * 0.5f, 34, 34}, "aj_server", ac[0], ac[1], ac[2], 1.0f);
    float ty = scCard.y + (scCard.h - h1 - h2) * 0.5f;
    dTxtLim(TXT_G21B, sc.nome[0] ? nomeOrigem(sc.nome) : i18n("Conectar ao meu servidor"), scCard.x + 66, ty, scCard.w - 200, 245, 248, 250, 255);
    dTxtLim(TXT_CAPTION, sc.conectado ? sc.url : "Navidrome · Subsonic", scCard.x + 66, ty + h1, scCard.w - 200, 170, 190, 184, 230);
    float cw2 = largPilula(NULL, i18n("Configurar"), 44.0f);
    desenharPilula((GfxRect){scCard.x + scCard.w - cw2 - 12, scCard.y + (scCard.h - 44) * 0.5f, cw2, 44}, i18n("Configurar"), 1, 0, ptSrvModal, 0, 0);
    gy += scCard.h + 14.0f;
  }
  libGwCache = gw;

  // Pilulas de filtro + Ordenar (registra quantas couberam para Minor H!)
  const char *sortNm[3] = { i18n("Recentes"), "A–Z", i18n("Qualidade") };
  char sortLbl[64];
  snprintf(sortLbl, sizeof sortLbl, "%s · %s", i18n("Ordenar"), sortNm[libSort]);
  const char *filtros[6] = { i18n("Álbuns"), i18n("Artistas"), i18n("Pastas"), i18n("Playlists"), i18n("Só Hi-Res"), sortLbl };
  float fh = fmaxf(54.0f, toqueMin() * 0.5f);
  if (modoCelular()) fh = fmaxf(48.0f, toqueMin() * 0.5f);
  float sortW = largPilula(NULL, sortLbl, fh) + 20.0f;
  float fx = gx;
  nFiltrosVisiveis = 0;
  for (int i = 0; i < 6; i++) {
    float fw = largPilula(NULL, filtros[i], fh) + (i == 5 ? 20.0f : 0.0f);
    float px = fx;
    if (i == 5 && !modoCelular()) px = fmaxf(fx, gx + gw - sortW);
    if (px + fw > gx + gw + 4.0f) break;
    int ativa = (i < 4 && libFiltro == i) || (i == 4 && libSoHiRes);
    int foc = (zona == ST_Z_FILTROS && focoIdx == i);
    desenharPilula((GfxRect){px, gy, fw, fh}, filtros[i], ativa, foc, ptLibFiltro, i, 0);
    fx = px + fw + 12.0f;
    nFiltrosVisiveis++;
  }
  gy += fh + 24.0f;

  // Banner de permissao de audio (alcancavel por D-pad na zona ST_Z_CONTEUDO com focoIdx == -1 ou 0 quando vazio!)
  int mostraPerm = (!permOk && fEf != LMS_FONT_SERV);
  if (mostraPerm) {
    float h1 = altTxt(TXT_G21B), h2 = altTxt(TXT_CAPTION);
    float pbH = fmaxf(h1 + h2 + 36.0f, 92.0f);
    GfxRect pb = { gx, gy, gw, pbH };
    gfx_cor(pb, 0.14f, ac[0] * 0.20f, ac[1] * 0.20f, ac[2] * 0.20f, 0.92f);
    gfx_luz_canto(pb, 0.14f, 0, 0, pb.w * 0.5f, ac[0], ac[1], ac[2], 0.14f);
    gfx_anel(pb, 0.14f, 1.2f, ac[0], ac[1], ac[2], 0.40f);
    gfx_icone((GfxRect){pb.x + 22, pb.y + (pbH - 40) * 0.5f, 40, 40}, "aj_folder-open", ac[0], ac[1], ac[2], 1.0f);
    const char *bt = i18n("Permitir áudio");
    float bw = largPilula("aj_check", bt, 52.0f);
    float ty = pb.y + (pbH - h1 - h2) * 0.5f;
    dTxtLim(TXT_G21B, i18n("Permita acesso ao áudio local para ver suas músicas FLAC/MP3."), pb.x + 80, ty, pb.w - bw - 120, 245, 248, 250, 255);
    dTxtLim(TXT_CAPTION, i18n("Para pendrives USB e arquivos .cue, use também + Adicionar pasta USB."), pb.x + 80, ty + h1, pb.w - bw - 120, 185, 205, 198, 235);
    int focPerm = (zona == ST_Z_CONTEUDO && focoIdx == -1);
    desenharPilulaIc((GfxRect){pb.x + pb.w - bw - 20, pb.y + (pbH - 52) * 0.5f, bw, 52}, "aj_check", bt, 1, focPerm, ptPermAudio, 0, 0);
    gy += pbH + 20.0f;
  }

  float areaH = H - gy - (modoCelular() ? 160.0f : 20.0f);
  if (areaH < 120.0f) areaH = 120.0f;

  int nItens = (libFiltro == 3) ? plCacheN : libGruposN;
  if (nItens == 0) {
    int carregando = (lmstudio_lib_estado_local() == LT_CARREGANDO || lmstudio_lib_estado_servidor() == LT_CARREGANDO);
    const char *msg = carregando ? i18n("Escaneando biblioteca...") : i18n("Nenhuma faixa encontrada nesta fonte.");
    float ey = gy + fminf(60.0f, areaH * 0.15f);
    float dd = 120.0f;
    GfxRect disco = { gx + (gw - dd) * 0.5f, ey, dd, dd };
    gfx_cor(disco, 0.5f, 1, 1, 1, 0.05f);
    gfx_anel(disco, 0.5f, 1.2f, 1, 1, 1, 0.12f);
    gfx_icone((GfxRect){disco.x + 30, disco.y + 30, 60, 60}, "aj_disc-3", claro[0], claro[1], claro[2], 0.9f);
    ey += dd + 26.0f;
    TxtLinha ml = txt_linha_corta(TXT_G26B, msg, 235, 242, 240, 255, gw - 40);
    txt_desenhar(ml, gx + (gw - ml.w) * 0.5f, ey);
    ey += ml.h + 24.0f;
    int focRescan = (zona == ST_Z_CONTEUDO && focoIdx == 0);
    float bw = largPilula("aj_refresh-cw", i18n("Escanear novamente"), 54.0f);
    desenharPilulaIc((GfxRect){gx + (gw - bw) * 0.5f, ey, bw, 54}, "aj_refresh-cw", i18n("Escanear novamente"), 0, focRescan, ptEscanearLocal, 0, 0);
    libMaxScroll = 0.0f;
    return;
  }

  if (zona == ST_Z_CONTEUDO) {
    if (focoIdx < (mostraPerm ? -1 : 0)) focoIdx = mostraPerm ? -1 : 0;
    if (focoIdx >= nItens) focoIdx = nItens - 1;
  }

  int cols = libCols(gw);
  float gap = modoCelular() ? 16.0f : 30.0f;
  float cw = (gw - gap * (cols - 1)) / cols;
  float ch = cw + alturaRotulosCartao();
  float plRowH = fmaxf(fmaxf(78.0f, altTxt(TXT_G21B) + 40.0f), toqueMin() + 8.0f);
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

  gfx_recorte(gx - 16, gy - 10, gw + 32, areaH + 14);
  char cbuf[640];
  if (libFiltro == 3) {
    // Playlists reais (.m3u / .m3u8 / .pls) analisadas com lms_playlist_parse!
    float h1 = altTxt(TXT_G21B);
    for (int i = 0; i < plCacheN; i++) {
      float ry = gy + i * plRowH - libScroll;
      if (ry + plRowH < gy || ry > gy + areaH) continue;
      GfxRect r = { gx, ry, gw, plRowH - 10.0f };
      int foc = (zona == ST_Z_CONTEUDO && focoIdx == i);
      gfx_cor(r, 0.20f, 1, 1, 1, foc ? 0.14f : 0.05f);
      if (foc) gfx_anel_fora(r, 0.20f, 3.0f, 3.0f, 1, 1, 1, 0.98f);
      gfx_icone((GfxRect){r.x + 20, r.y + (r.h - 32) * 0.5f, 32, 32}, "aj_list-music", ac[0], ac[1], ac[2], 1.0f);
      char sub[48]; snprintf(sub, sizeof sub, "%d", plCache[i].nItens);
      dTxtLim(TXT_G21B, plCache[i].nome, r.x + 70, r.y + (r.h - h1) * 0.5f, r.w - 170, 245, 248, 250, 255);
      TxtLinha sl = txt_linha(TXT_CAPTION, sub, c255(ac[0]), c255(ac[1]), c255(ac[2]), 255);
      txt_desenhar(sl, r.x + r.w - 24 - sl.w, r.y + (r.h - sl.h) * 0.5f);
      ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, gy, gy + areaH, NULL, ptPlaylistLib, i, 0);
    }
  } else {
    for (int i = 0; i < libGruposN; i++) {
      int col = i % cols, row = i / cols;
      float cx = gx + col * (cw + gap);
      float cy = gy + row * (ch + gap) - libScroll;
      if (cy + ch < gy || cy > gy + areaH) continue;
      int foc = (zona == ST_Z_CONTEUDO && focoIdx == i);
      const char *curl = lmstudio_lib_capa_url(libGrupos[i].primeiroId, cbuf, sizeof cbuf) ? cbuf : "";
      cartaoArte((GfxRect){cx, cy, cw, cw}, curl, libGrupos[i].chave, libGrupos[i].sub, libGrupos[i].badge, foc);
      ponteiro_alvo_faixa(cx, cy, cw, ch, gy, gy + areaH, NULL, ptGrupoLib, i, 0);
    }
  }
  gfx_sem_recorte();
}

// --- Now Playing: 4 Skins + D-pad seek na barra de progresso ---------------------
static void desenharSkinSeletor(float W) {
  int skin = ajustes_lm_skin();
  const char *sN[5] = { i18n("Padrão"), i18n("Vinil"), i18n("Pôster"), i18n("Fita"), i18n("Hardware") };
  float bw[5], tot = 12.0f, folga = 48.0f, maxTot = retrato() ? W - 150.0f : W * 0.62f;
  { float soma = 0.0f;
    for (int i = 0; i < 5; i++) soma += largTxt(TXT_G21B, sN[i]);
    if (soma + 12.0f + folga * 5.0f > maxTot) folga = fmaxf(16.0f, (maxTot - soma - 12.0f) / 5.0f); }
  for (int i = 0; i < 5; i++) { bw[i] = largTxt(TXT_G21B, sN[i]) + folga; tot += bw[i]; }
  float h = modoCelular() ? fmaxf(52.0f, toqueMin() * 0.5f) : 60.0f;
  float cy = modoCelular() ? 44.0f : 76.0f;
  float x;
  if (retrato()) x = (W - tot) * 0.5f;
  else x = ilha_limite_dir(10.0f, cy + h * 0.5f + 10.0f, 22.0f, W - 48.0f) - tot;
  GfxRect pill = { x, cy - h * 0.5f, tot, h };
  gfx_cor(pill, 0.5f, 0.02f, 0.05f, 0.05f, 0.45f);
  gfx_cor(pill, 0.5f, 1, 1, 1, 0.07f);
  gfx_anel(pill, 0.5f, 1.2f, 1, 1, 1, 0.14f);
  float bx = pill.x + 6.0f;
  for (int i = 0; i < 5; i++) {
    GfxRect br = { bx, pill.y + 6, bw[i], pill.h - 12 };
    int ativa = (skin == i);
    int foc = (zona == ST_Z_TOPO && cursorTopo == i);
    if (ativa) gfx_cor(br, 0.5f, palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.97f);
    else if (foc) gfx_cor(br, 0.5f, 1, 1, 1, 0.20f);
    if (foc) gfx_anel_fora(br, 0.5f, 3.0f, 3.0f, 1, 1, 1, 0.98f);
    dTxtC(TXT_G21B, sN[i], br.x + br.w * 0.5f, br.y + br.h * 0.5f, br.w - 8,
          ativa ? 8 : 228, ativa ? 22 : 236, ativa ? 18 : 234, 255);
    alvo(br, NULL, ptSkin, i, 0);
    bx += bw[i];
  }
}

// Botao Voltar redondo (toque/ponteiro; no controle remoto e a tecla Voltar).
static void botaoVoltar(float x, float cy, int destino) {
  float d = modoCelular() ? fmaxf(52.0f, toqueMin() * 0.5f) : 58.0f;
  desenharBotaoCirc(x + d * 0.5f, cy, d, "aj_chevron-left", 0, 0, ptAba, destino, 0);
}

// --- Quebra de linha da letra (cache: so recalcula quando o texto muda) ----------
typedef struct { int ini, fim; } StTrecho;
static int quebrarTexto(TxtEstilo es, const char *s, float maxW, StTrecho *out, int maxL) {
  static char cTxt[300]; static float cW = -1.0f; static int cEs = -1, cN = 0; static StTrecho cT[4];
  if (maxL > 4) maxL = 4;
  if (cEs == (int)es && cW == maxW && !strncmp(cTxt, s, sizeof cTxt - 1)) {
    int n = cN < maxL ? cN : maxL;
    memcpy(out, cT, sizeof(StTrecho) * (size_t)n);
    return n;
  }
  char tmp[300];
  int len = (int)strlen(s), ini = 0, n = 0;
  if (len > (int)sizeof tmp - 1) len = (int)sizeof tmp - 1;
  while (ini < len && n < maxL) {
    while (ini < len && s[ini] == ' ') ini++;
    if (ini >= len) break;
    int melhor = -1;
    for (int p = ini; p <= len; p++) {
      if (p == len || s[p] == ' ') {
        int L = p - ini;
        memcpy(tmp, s + ini, (size_t)L); tmp[L] = 0;
        if (melhor < 0 || largVerso(es, tmp) <= maxW) melhor = p; else break;
      }
    }
    if (n == maxL - 1) melhor = len;
    out[n].ini = ini; out[n].fim = melhor; n++;
    ini = melhor;
  }
  snprintf(cTxt, sizeof cTxt, "%s", s); cW = maxW; cEs = (int)es; cN = n;
  memcpy(cT, out, sizeof(StTrecho) * (size_t)n);
  return n;
}

// Linha ativa da letra em varias linhas com preenchimento karaoke ate `ateByte`.
// Retorna a altura usada.
static float desenharKaraoke(TxtEstilo es, const char *s, float x, float y, float maxW, int ateByte, int maxL) {
  StTrecho t[4];
  int n = quebrarTexto(es, s, maxW, t, maxL);
  float lh = altTxt(es) * 0.94f;
  char tmp[300];
  for (int i = 0; i < n; i++) {
    int L = t[i].fim - t[i].ini;
    if (L <= 0) continue;
    if (L > (int)sizeof tmp - 1) L = (int)sizeof tmp - 1;
    memcpy(tmp, s + t[i].ini, (size_t)L); tmp[L] = 0;
    float ly = y + i * lh;
    if (ateByte >= t[i].fim) { dVerso(es, tmp, x, ly, maxW, 252, 255, 254, 255); continue; }
    TxtLinha base = txt_linha_corta_cru(es, tmp, 200, 222, 216, 110, maxW);
    txt_desenhar(base, x, ly);
    if (ateByte > t[i].ini) {
      int pl = ateByte - t[i].ini;
      char pre[300]; memcpy(pre, tmp, (size_t)pl); pre[pl] = 0;
      float pw = largVerso(es, pre);
      gfx_recorte(x - 4, ly - 6, pw + 4, base.h + 12);
      dVerso(es, tmp, x, ly, maxW, 252, 255, 254, 255);
      gfx_sem_recorte();
    }
  }
  return n * lh;
}

// --- Estilos da letra (Studio 2, Ajustes > Estilo da letra) ----------------------
// 0 Classico (como sempre), 1 Subir e brilhar (a linha atual mais clara, com um
// halo que respira atras e uma subida curta quando vira a atual), 2 Palavra que
// salta (cada palavra cantada sobe com uma mola e fica no alto; as que faltam
// ficam apagadas). Sem tempo por palavra, o 2 cai no 1. Animacoes reduzidas:
// sem movimento, so o estado final.
enum { LS_CLASSICO = 0, LS_BRILHO = 1, LS_PALAVRA = 2 };
static char lsId[24];
static int lsIdx = -1;
static Uint32 lsDesde;

// 0..1 desde que a linha `idx` de `id` virou a atual (1 = parada).
static float lsProgresso(const char *id, int idx) {
  Uint32 agora = SDL_GetTicks();
  if (!id) return 1.0f;
  if (idx != lsIdx || strncmp(lsId, id, sizeof lsId - 1)) {
    snprintf(lsId, sizeof lsId, "%s", id);
    lsIdx = idx; lsDesde = agora;
  }
  if (animRed()) return 1.0f;
  float t = (float)(agora - lsDesde) / 420.0f;
  return t > 1.0f ? 1.0f : (t < 0.0f ? 0.0f : t);
}
// Subida da linha (px a somar em y): comeca abaixo e assenta com ease-out.
static float lsSubida(float prog, float h) {
  float k = 1.0f - prog;
  return k * k * k * fminf(16.0f, h * 0.35f);
}
// Halo que respira atras da linha (no acento), parado com animacoes reduzidas.
static void lsHalo(float x, float y, float w, float h) {
  const float *ac = palAtual.acento;
  float a = animRed() ? 0.30f : 0.24f + 0.10f * sinf((float)SDL_GetTicks() * 0.0017f);
  if (w < 4.0f || h < 4.0f) return;
  brilhoAtras((GfxRect){x - h * 0.30f, y + h * 0.10f, w + h * 0.60f, h * 0.80f}, 0.5f, h * 0.45f, ac[0], ac[1], ac[2], a);
}
// Mola com passagem do ponto (subamortecida): 0 -> 1 em ~0,35 s.
static float lsMola(float seg) {
  if (seg <= 0.0f) return 0.0f;
  if (seg > 1.2f) return 1.0f;
  const float z = 0.38f, w = 19.0f, wd = w * 0.925f;   // sqrt(1 - z*z)
  return 1.0f - expf(-z * w * seg) * (cosf(wd * seg) + (z * w / wd) * sinf(wd * seg));
}
// As palavras com tempo da linha `idxL`: [*p0, *p1). 0 sem nenhuma.
static int lsPalavras(const LmLetra *let, int idxL, int *p0, int *p1) {
  static const LmLetra *cLet; static int cIdx = -1, c0, c1;
  if (!let || !let->palavras || let->nPalavras <= 0 || idxL < 0 || idxL >= let->n) return 0;
  if (cLet != let || cIdx != idxL) {
    int loff = let->linhas[idxL].off;
    c0 = c1 = -1;
    for (int p = 0; p < let->nPalavras; p++) {
      if (let->palavras[p].linhaOff != loff) { if (c0 >= 0) break; continue; }
      if (c0 < 0) c0 = p;
      c1 = p + 1;
    }
    cLet = let; cIdx = idxL;
  }
  if (c0 < 0) return 0;
  *p0 = c0; *p1 = c1;
  return 1;
}
// Palavra que salta: as palavras da linha `s` (texto cru da letra, sem
// romanizar) em ate `maxL` linhas de `maxW`. Devolve a altura usada.
static float lsDesenharPalavras(TxtEstilo es, const char *s, const LmLetra *let, int p0, int p1, int posMs,
                                float x, float y, float maxW, int maxL) {
  StTrecho t[4];
  int n = quebrarTexto(es, s, maxW, t, maxL);
  float lh = altTxt(es) * 0.94f, A = fmaxf(8.0f, fminf(14.0f, altTxt(es) * 0.20f));
  int len = (int)strlen(s), red = animRed();
  char tmp[300];
  for (int i = 0; i < n; i++) {
    float ly = y + i * lh;
    for (int p = p0; p < p1; p++) {
      const LmPalavra *pw = &let->palavras[p];
      int a = pw->ini, b = pw->fim;
      if (a < t[i].ini || a >= t[i].fim || a >= len) continue;
      if (b > t[i].fim) b = t[i].fim;
      while (a < b && s[a] == ' ') a++;
      while (b > a && s[b - 1] == ' ') b--;
      if (b <= a || b - a >= (int)sizeof tmp) continue;
      int pl = a - t[i].ini;
      if (pl >= (int)sizeof tmp) continue;
      memcpy(tmp, s + t[i].ini, (size_t)pl); tmp[pl] = 0;
      float wx = x + (pl > 0 ? largVerso(es, tmp) : 0.0f);
      memcpy(tmp, s + a, (size_t)(b - a)); tmp[b - a] = 0;
      TxtLinha l = txt_linha_cru(es, tmp, 252, 255, 254, 255);
      if (wx + l.w > x + maxW + 2.0f) break;
      int cantada = posMs >= pw->ms;
      float lift = cantada ? A * (red ? 1.0f : lsMola((float)(posMs - pw->ms) / 1000.0f)) : 0.0f;
      txt_desenhar_alpha(l, wx, ly - lift, cantada ? 1.0f : 0.42f);
    }
  }
  return n * lh;
}
// Uma linha so (cortada em `maxW`) no estilo escolhido: o Padrao, o Vinil e a
// Fita (colunaInfo). `idxL`/`let` para o tempo por palavra; `cru` = o texto
// pode usar o tempo por palavra (nao romanizado, nao trocado). Devolve a largura.
static float lsLinhaUnica(TxtEstilo es, const char *s, const char *id, const LmLetra *let, int idxL, int cru,
                          int posMs, float x, float y, float maxW) {
  int estilo = ajustes_lm_estilo_letra(), p0, p1;
  if (estilo == LS_CLASSICO || !s) {
    TxtLinha ll = txt_linha_corta_cru(es, s, 248, 252, 250, 255, maxW);
    txt_desenhar(ll, x, y);
    return (float)ll.w;
  }
  float h = altTxt(es), prog = lsProgresso(id, idxL);
  float yy = y + lsSubida(prog, h);
  float w = fminf(largVerso(es, s), maxW);
  lsHalo(x, yy, w, h);
  if (estilo == LS_PALAVRA && cru && lsPalavras(let, idxL, &p0, &p1)) {
    lsDesenharPalavras(es, s, let, p0, p1, posMs, x, yy, maxW, 1);
    return w;
  }
  TxtLinha ll = txt_linha_corta_cru(es, s, 255, 255, 255, 255, maxW);
  txt_desenhar(ll, x, yy);
  return (float)ll.w;
}

// --- Traducao da letra (Studio 2, Ajustes > Traduzir letras) -----------------------
// O idioma do app no codigo do servico (o chines vai com a variante).
static const char *lsIdiomaApp(void) {
  int i = ajustes_idioma();
  if (i == IDIOMA_ZHCN) return "zh-CN";
  if (i == IDIOMA_ZHTW) return "zh-TW";
  return idioma_iso(i);
}
static const char *lsTraducao(const char *id, int idx) {
  if (!ajustes_lm_traduzir() || !id || idx < 0) return NULL;
  return lmletra_traducao(id, lsIdiomaApp(), idx);
}

// --- Now Playing: dados do quadro -------------------------------------------------
typedef struct {
  LtItem cur; int tem, tocando, salvo;
  double pos, dur;
  char curl[640];
  char codec[16], origem[96], badge[64], badgeLongo[96];
  int bits, hz, hiRes;
  char tPos[16], tDur[16];
} StNP;

static void lerNP(StNP *n) {
  memset(n, 0, sizeof *n);
  n->tem = lmus_atual(&n->cur);
  n->pos = lmus_pos(); n->dur = lmus_dur();
  if (n->tem) {
    char cb[640], big[640];
    const char *u = capaDeItem(&n->cur, cb, sizeof cb);
    snprintf(n->curl, sizeof n->curl, "%s", capaGrande(u, big, sizeof big));
    char quem[80];
    n->salvo = lmus_salva(n->cur.id);
    // Enquanto um addon nao responde, a linha do artista diz quem esta sendo perguntado.
    if (lmus_estado() == LM_RESOLVENDO && lmaddon_perguntando(quem, sizeof quem))
      snprintf(n->cur.canal, sizeof n->cur.canal, i18n("Perguntando a %s…"), quem);
  }
  int kbps = 0;
  if (lmus_audio_detalhe(n->codec, sizeof n->codec, &n->bits, &n->hz, &kbps, n->origem, sizeof n->origem)) {
    lms_badge_qualidade(n->codec, n->bits, n->hz, kbps, 2, 0, n->badge, sizeof n->badge);
    lms_badge_qualidade(n->codec, n->bits, n->hz, kbps, 2, 1, n->badgeLongo, sizeof n->badgeLongo);
    n->hiRes = (n->bits >= 24 || n->hz > 48000);
  }
  fmtTempo(n->pos, n->tPos, sizeof n->tPos);
  fmtTempo(n->dur, n->tDur, sizeof n->tDur);
  n->tocando = (lmus_estado() == LM_TOCANDO);
}

// Coracao: aceso no acento quando a musica esta em Salvas.
static void botaoCoracao(float cx, float cy, float d, int salvo, int foco, PonteiroFn fn, int a) {
  desenharBotaoCirc(cx, cy, d, salvo ? NULL : "aj_heart", 0, foco, fn, a, 0);
  if (salvo) {
    float is = d * 0.38f;
    gfx_icone((GfxRect){cx - is * 0.5f, cy - is * 0.5f, is, is}, "lms_heart",
              foco ? 0.85f : palAtual.acento[0], foco ? 0.2f : palAtual.acento[1], foco ? 0.35f : palAtual.acento[2], 1.0f);
  }
}

// Linha da letra atual (texto unico) para Vinil/Padrao/Fita. `idx` (opcional)
// recebe o numero da linha.
static const char *letraAtual(const StNP *n, char *buf, size_t nb, int *idx) {
  const LmLetra *let = n->tem ? lmletra_de(n->cur.id) : NULL;
  if (idx) *idx = -1;
  if (!let || !let->sincronizada || let->n <= 0) return NULL;
  int offMs = lmstudio_lib_offset_obter(n->cur.id);
  int idxL = lmletra_linha_em(let->linhas, let->n, (int)(n->pos * 1000.0) + offMs);
  if (idxL < 0) return NULL;
  if (idx) *idx = idxL;
  const char *raw = let->texto + let->linhas[idxL].off;
  if (ajustes_lm_romanizar()) { lms_romanizar(raw, buf, nb); return buf; }
  return raw;
}

// Linha de selo: HI-RES (so se for de fato 24-bit ou >48 kHz) + formato longo.
static void linhaSelo(const StNP *n, float x, float y, float w) {
  if (!n->badgeLongo[0]) return;
  float xx = x;
  if (!n->hiRes) {   // com perdas: so o formato, sem selo repetido ("Opus OPUS")
    dTxtLim(TXT_G21B, n->badgeLongo, x, y + 4.0f, w, 225, 236, 232, 240);
    return;
  }
  {
    const char *rot = "HI-RES";
    TxtLinha sl = txt_linha(TXT_G16B, rot, n->hiRes ? 8 : 230, n->hiRes ? 24 : 240, n->hiRes ? 20 : 236, 255);
    GfxRect br = { xx, y, sl.w + 24.0f, sl.h + 12.0f };
    if (n->hiRes) gfx_cor(br, 0.25f, palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.96f);
    else gfx_anel(br, 0.25f, 1.5f, 1, 1, 1, 0.45f);
    txt_desenhar(sl, br.x + 12.0f, br.y + 6.0f);
    xx += br.w + 16.0f;
    TxtLinha bl = txt_linha_corta(TXT_G21B, n->badgeLongo, 232, 242, 238, 255, x + w - xx);
    txt_desenhar(bl, xx, br.y + (br.h - bl.h) * 0.5f);
  }
}

// Coluna de informacoes do Vinil e do Padrao (TV): origem, titulo, artista, letra,
// controles, selo, progresso e pilulas Letras/Equalizador/Fila.
// Foco: 0..nB-1 botoes, nB Letras, nB+1 Equalizador, nB+2 Fila.
static void colunaInfo(const StNP *n, float rx, float rw, float H, int comVinil) {
  float claro[3]; tomClaro(0.55f, claro);
  const float *ac = palAtual.acento;
  int nB = comVinil ? 6 : 5;
  float bd = fminf(modoCelular() ? 104.0f : 84.0f, (rw - 40.0f) / (nB + 1.6f));
  float pd = bd * 1.20f, bgap = bd * 0.30f;

  char lbuf[260];
  int idxL = -1;
  const char *letra = letraAtual(n, lbuf, sizeof lbuf, &idxL);
  // Traducao: pequena embaixo; com "Trocar", a traduzida e a grande.
  const char *trad = letra ? lsTraducao(n->cur.id, idxL) : NULL;
  int troca = trad && ajustes_lm_trocar_trad();
  const char *lGrande = troca ? trad : letra, *lPequena = troca ? letra : trad;
  const char *tit = n->tem ? n->cur.titulo : i18n("Nada tocando");
  TxtEstilo esT = TXT_TITULO1;
  if (largTxt(esT, tit) > rw) esT = TXT_TITULO2;
  float hO = altTxt(TXT_G21B), hT = altTxt(esT), hA = altTxt(TXT_PLR_CORPO), hL = altTxt(TXT_HEADLINE);
  float hC = altTxt(TXT_CAPTION);
  float hP = lPequena ? hC + 4.0f : 0.0f;
  float tot = hO + 10 + hT + 2 + hA + 30 + (letra ? hL + hP + 30 : 0) + pd + 40 + 40 + 22 + hC + 10;
  float pilH = 66.0f, pilY = H - 56.0f - pilH;
  float y = fmaxf(140.0f, (130.0f + pilY - 30.0f - tot) * 0.5f);

  dTxtLim(TXT_G21B, n->origem[0] ? nomeOrigem(n->origem) : "LegacyMusic Studio", rx, y, rw, c255(ac[0]), c255(ac[1]), c255(ac[2]), 255);
  y += hO + 10;
  dTxtLim(esT, tit, rx, y, rw, c255(claro[0]), c255(claro[1]), c255(claro[2]), 255);
  y += hT + 2;
  dTxtLim(TXT_PLR_CORPO, n->tem ? n->cur.canal : "", rx, y, rw, 214, 226, 222, 240);
  y += hA + 30;
  if (letra) {
    const LmLetra *let = lmletra_de(n->cur.id);
    int posMs = (int)(n->pos * 1000.0) + lmstudio_lib_offset_obter(n->cur.id);
    float lw = lsLinhaUnica(TXT_HEADLINE, lGrande, n->cur.id, let, idxL, !troca && !ajustes_lm_romanizar(),
                            posMs, rx, y, rw - 50);
    gfx_icone((GfxRect){rx + lw + 10, y + (hL - 30) * 0.5f, 30, 30}, "aj_chevron-right", ac[0], ac[1], ac[2], 0.9f);
    alvo((GfxRect){rx, y, lw + 44, hL + hP}, NULL, ptCtrl, 6, 0);
    if (lPequena) dVerso(TXT_CAPTION, lPequena, rx, y + hL + 4.0f, rw - 50, 196, 212, 208, 215);
    y += hL + hP + 30;
  }
  float cyB = y + pd * 0.5f, bx = rx;
  const char *ics[6] = { "lms_rewind", n->tocando ? "pl_pause-f" : "pl_play-f", "lms_forward", NULL, "aj_ellipsis", "aj_disc-3" };
  for (int i = 0; i < nB; i++) {
    float d = (i == 1) ? pd : bd;
    int foc = (zona == ST_Z_CONTROLES && focoIdx == i);
    if (i == 3) botaoCoracao(bx + d * 0.5f, cyB, d, n->salvo, foc, ptCtrl, 3);
    else desenharBotaoCirc(bx + d * 0.5f, cyB, d, ics[i], i == 1, foc, ptCtrl, i == 4 ? 15 : i, 0);
    bx += d + bgap;
  }
  y += pd + 40;
  linhaSelo(n, rx, y - 6, rw);
  y += 40 + 22;
  float tw = fmaxf(largTxt(TXT_CAPTION, n->tPos), largTxt(TXT_CAPTION, n->tDur)) + 22.0f;
  desenharBarraProgresso((GfxRect){rx + tw, y + hC * 0.5f - 4, rw - tw * 2, 9}, n->pos, n->dur, 1, zona == ST_Z_BARRA);
  dTxt(TXT_CAPTION, n->tPos, rx, y, 200, 214, 210, 235);
  TxtLinha dl = txt_linha(TXT_CAPTION, n->tDur, 200, 214, 210, 235);
  txt_desenhar(dl, rx + rw - dl.w, y);

  const char *pr[3] = { i18n("Letras"), i18n("Equalizador"), i18n("Fila") };
  const char *pi[3] = { "aj_message-square", "aj_sliders-horizontal", "aj_list-music" };
  int pac[3] = { 6, 4, 7 };
  float pw[3], somaW = 0;
  for (int i = 0; i < 3; i++) { pw[i] = largPilula(pi[i], pr[i], pilH); somaW += pw[i]; }
  float gapP = (rw - somaW) / 2.0f;
  if (gapP < 14.0f) gapP = 14.0f;
  if (gapP > 120.0f) gapP = 120.0f;
  float px = rx;
  for (int i = 0; i < 3; i++) {
    desenharPilulaIc((GfxRect){px, pilY, pw[i], pilH}, pi[i], pr[i], i == 0 && lyricsSheet,
                     zona == ST_Z_CONTROLES && focoIdx == nB + i, ptCtrl, pac[i], 0);
    px += pw[i] + gapP;
  }
}

// --- Disco de vinil assado numa textura (sulcos + reflexos fixos + aro) ---------
// Desenhar 30 aneis por quadro custava 30 quads do tamanho do disco: na caixa
// Mali-450 o Vinil caia a 11 fps. Agora o disco e UMA textura gerada na CPU uma
// vez por acabamento/tamanho (sem alocacao por quadro); so o rotulo gira.
static GLuint discoTex = 0;
static int discoChave = -1, discoLado = 0;

static GLuint obterDiscoTex(const LmsVinil *v, int idxVinil, float d) {
  int lado = (d > 620.0f && !fraco()) ? 768 : 512;
  if (discoTex && !glIsTexture(discoTex)) { discoTex = 0; discoChave = -1; }
  if (discoTex && discoChave == idxVinil && discoLado == lado) return discoTex;
  unsigned char *px = (unsigned char *)malloc((size_t)lado * (size_t)lado * 4u);
  if (!px) return 0;
  float c = lado * 0.5f;
  float br = v->r * 0.80f, bg = v->g * 0.80f, bb = v->b * 0.80f;
  const float A1 = -2.36f, A2 = 0.79f;   // reflexos: alto-esquerda e baixo-direita
  for (int y = 0; y < lado; y++) {
    for (int x = 0; x < lado; x++) {
      float dx = (x + 0.5f - c) / c, dy = (y + 0.5f - c) / c;
      float r = sqrtf(dx * dx + dy * dy);
      float R = br, G = bg, B = bb;
      if (r <= 1.0f) {
        // sulcos finos + faixas lisas entre musicas
        if (r > 0.42f && r < 0.975f) {
          float sul = 0.5f + 0.5f * sinf(r * 520.0f);
          float k = 0.88f + 0.12f * sul;
          float faixa = fabsf(r - 0.62f) < 0.006f || fabsf(r - 0.80f) < 0.006f;
          if (faixa) k = 1.10f;
          R *= k; G *= k; B *= k;
          float gr = (fmodf(r * 60.0f, 1.0f) < 0.18f) ? 0.10f : 0.0f;
          R += (v->gr - R) * gr; G += (v->gg - G) * gr; B += (v->gb - B) * gr;
        } else if (r <= 0.42f) {
          R *= 0.70f; G *= 0.70f; B *= 0.70f;
        }
        // brilho central suave na cor dos sulcos
        float cg = (1.0f - r) * 0.18f;
        R += (v->gr - R) * cg; G += (v->gg - G) * cg; B += (v->gb - B) * cg;
        // reflexos fixos em leque
        if (r > 0.30f) {
          float ang = atan2f(dy, dx);
          float d1 = fabsf(remainderf(ang - A1, 6.2831853f)), d2 = fabsf(remainderf(ang - A2, 6.2831853f));
          float w = expf(-(d1 * d1) / 0.045f) * 0.30f + expf(-(d2 * d2) / 0.045f) * 0.20f;
          w *= fminf(1.0f, (r - 0.30f) * 4.0f);
          R += (1.0f - R) * w; G += (1.0f - G) * w; B += (1.0f - B) * w;
        }
        // aro
        if (r > 0.975f) { float k = 0.55f; R += (v->gr - R) * k; G += (v->gg - G) * k; B += (v->gb - B) * k; }
      }
      unsigned char *o = px + ((size_t)y * lado + x) * 4;
      o[0] = (unsigned char)c255(R); o[1] = (unsigned char)c255(G); o[2] = (unsigned char)c255(B); o[3] = 255;
    }
  }
  if (!discoTex) glGenTextures(1, &discoTex);
  glBindTexture(GL_TEXTURE_2D, discoTex);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, lado, lado, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
  free(px);
  discoChave = idxVinil; discoLado = lado;
  return discoTex;
}

// Retangulo de cor "em pe" (largura w, altura h) com cantos de pilula:
// o raio do gfx_cor e normalizado pela ALTURA, entao numa peca fina e alta o
// raio 0.5 virava uma lente (o tubo do braco sumia).
static void haste(GfxRect r, float cr, float cg, float cb, float ca) {
  gfx_cor(r, (r.w * 0.5f) / fmaxf(r.h, 1.0f), cr, cg, cb, ca);
}

// Disco de vinil translucido + braco cromado.
static void desenharVinil(const StNP *n, float cx, float cy, float d, int red) {
  int iv = ajustes_lm_vinil() % LMS_VINIL_N;
  const LmsVinil *v = &LMS_VINIL[iv];
  int fr = fraco();
  GfxRect disc = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  brilhoAtras(disc, 0.5f, d * 0.07f, v->ar, v->ag, v->ab, 0.40f);
  if (!fr)
    gfx_rect((GfxRect){disc.x + d * 0.02f, disc.y + d * 0.05f, d, d}, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.55f);
  GLuint dt = obterDiscoTex(v, iv, d);
  if (dt) {
    gfx_tex_aspect_atual = 1.0f;
    gfx_rect(disc, dt, GFX_AVATAR, 0, 0, 0, 0.5f, 1, 1, 1, 0.90f);
    gfx_tex_aspect_atual = 0.0f;
  } else {
    gfx_cor(disc, 0.5f, v->r * 0.85f, v->g * 0.85f, v->b * 0.85f, 0.86f);
  }

  // Camada que gira: so o rotulo com a arte.
  float ld = d * 0.40f;
  GfxRect lbl = { cx - ld * 0.5f, cy - ld * 0.5f, ld, ld };
  char usada[700];
  GLuint tCapa = lmcapa_tex(n->curl, ld, usada, sizeof usada);
  if (!red) gfx_girar(vinilAng, cx, cy);
  if (tCapa) gfx_rect(lbl, tCapa, GFX_AVATAR, 0, 0, 0, 0.5f, 1, 1, 1, 1.0f);
  else gfx_cor(lbl, 0.5f, v->ar * 0.6f, v->ag * 0.6f, v->ab * 0.6f, 0.95f);
  if (!red) gfx_sem_girar();
  gfx_anel(lbl, 0.5f, 3.0f, 0, 0, 0, 0.55f);
  float sp = d * 0.032f;
  gfx_cor((GfxRect){cx - sp * 0.5f, cy - sp * 0.5f, sp, sp}, 0.5f, 0.84f, 0.86f, 0.88f, 1.0f);

  // Braco: base com degrade metalico, contrapeso, tubo reto e cabecote angulado.
  float pivX = cx + d * 0.45f, pivY = cy - d * 0.45f;
  float bD = d * 0.22f;
  GfxRect base = { pivX - bD * 0.5f, pivY - bD * 0.5f, bD, bD };
  brilhoAtras(base, 0.5f, bD * 0.25f, 0, 0, 0, 0.6f);
  gfx_cor(base, 0.5f, 0.07f, 0.08f, 0.09f, 0.97f);
  if (!fr) gfx_luz_canto(base, 0.5f, bD * 0.30f, bD * 0.20f, bD * 0.9f, 1, 1, 1, 0.10f);
  gfx_anel(base, 0.5f, 2.0f, 1, 1, 1, 0.12f);

  float ang = -0.14f + bracoT * 0.54f;
  float L = d * 0.58f, w = fmaxf(8.0f, d * 0.016f);
  if (!fr) {   // sombra do braco sobre o disco
    gfx_girar(ang, pivX + d * 0.012f, pivY + d * 0.02f);
    haste((GfxRect){pivX + d * 0.012f - w * 0.7f, pivY + d * 0.02f, w * 1.4f, L}, 0, 0, 0, 0.30f);
    gfx_sem_girar();
  }
  gfx_girar(ang, pivX, pivY);
  // contrapeso (cilindro cromado acima do pivo)
  GfxRect cw = { pivX - d * 0.036f, pivY - d * 0.20f, d * 0.072f, d * 0.13f };
  gfx_cor(cw, 0.18f, 0.56f, 0.59f, 0.62f, 1.0f);
  gfx_cor((GfxRect){cw.x + cw.w * 0.16f, cw.y + 2, cw.w * 0.22f, cw.h - 4}, 0.10f, 1, 1, 1, 0.55f);
  gfx_cor((GfxRect){cw.x + cw.w * 0.70f, cw.y + 2, cw.w * 0.20f, cw.h - 4}, 0.10f, 0, 0, 0, 0.28f);
  // tubo: corpo, linha de luz e borda escura (cromo)
  GfxRect tubo = { pivX - w * 0.5f, pivY - d * 0.02f, w, L + d * 0.02f };
  haste(tubo, 0.64f, 0.67f, 0.70f, 1.0f);
  haste((GfxRect){tubo.x + w * 0.14f, tubo.y, w * 0.34f, tubo.h}, 1, 1, 1, 0.80f);
  haste((GfxRect){tubo.x + w * 0.64f, tubo.y, w * 0.28f, tubo.h}, 0.12f, 0.13f, 0.15f, 0.45f);
  gfx_sem_girar();
  float ex = pivX - sinf(ang) * L, ey = pivY + cosf(ang) * L;
  gfx_girar(ang * 0.15f, ex, ey);
  float hw = d * 0.060f, hh = d * 0.095f, nk = d * 0.06f;
  GfxRect pescoco = { ex - w * 0.5f, ey - w * 0.5f, w, nk + w };
  haste(pescoco, 0.64f, 0.67f, 0.70f, 1.0f);
  haste((GfxRect){pescoco.x + w * 0.14f, pescoco.y, w * 0.34f, pescoco.h}, 1, 1, 1, 0.75f);
  GfxRect cab = { ex - hw * 0.5f, ey + nk, hw, hh };
  gfx_cor(cab, 0.20f, 0.13f, 0.14f, 0.15f, 1.0f);
  gfx_cor((GfxRect){cab.x + hw * 0.15f, cab.y + 3, hw * 0.25f, hh - 6}, 0.20f, 1, 1, 1, 0.12f);
  gfx_anel(cab, 0.20f, 1.5f, 1, 1, 1, 0.18f);
  gfx_sem_girar();
  // botao do pivo cromado por cima
  float kD = d * 0.105f;
  GfxRect kn = { pivX - kD * 0.5f, pivY - kD * 0.5f, kD, kD };
  gfx_cor(kn, 0.5f, 0.60f, 0.63f, 0.66f, 1.0f);
  gfx_luz_canto(kn, 0.5f, kD * 0.32f, kD * 0.28f, kD * 0.75f, 1, 1, 1, 0.70f);
  gfx_anel(kn, 0.5f, 1.5f, 0, 0, 0, 0.35f);
}

// A letra grande do Poster e da Fita: (a anterior), a atual em ate 3 linhas no
// estilo escolhido, a traducao pequena e a proxima apagada. Devolve o y final.
static float blocoLetraGrande(const StNP *n, const LmLetra *let, float lxP, float y, float lwP,
                              TxtEstilo esK, TxtEstilo esV, int comAnterior) {
  int red = animRed();
  int offMs = lmstudio_lib_offset_obter(n->cur.id);
  int posMs = (int)(n->pos * 1000.0) + offMs;
  int curL = let->sincronizada ? lmletra_linha_em(let->linhas, let->n, posMs) : 0;
  if (curL < 0) curL = 0;
  int rom = ajustes_lm_romanizar();
  // Traducao (Studio 2): pequena embaixo da linha atual; com "Trocar", a
  // traduzida e a grande e as vizinhas tambem saem traduzidas.
  const char *trAt = lsTraducao(n->cur.id, curL);
  int troca = trAt && ajustes_lm_trocar_trad();
  if (comAnterior && curL > 0) {
    char prev[240]; const char *r = let->texto + let->linhas[curL - 1].off;
    const char *tp = troca ? lsTraducao(n->cur.id, curL - 1) : NULL;
    if (tp) r = tp;
    else if (rom) { lms_romanizar(r, prev, sizeof prev); r = prev; }
    dVerso(esV, r, lxP, y, lwP, 175, 205, 198, 120);
  }
  if (comAnterior) y += altTxt(esV) + 16.0f;
  char ativo[260];
  const char *rawAt = let->texto + let->linhas[curL].off;
  if (rom) { lms_romanizar(rawAt, ativo, sizeof ativo); rawAt = ativo; }
  int lenAt = (int)strlen(rawAt), ateByte = lenAt;
  if (!red && let->sincronizada) {
    int achouPal = 0;
    if (!rom && let->palavras && let->nPalavras > 0) {
      int loff = let->linhas[curL].off, ab = 0;
      for (int p = 0; p < let->nPalavras; p++) {
        if (let->palavras[p].linhaOff == loff) {
          achouPal = 1;
          if (posMs >= let->palavras[p].ms) ab = let->palavras[p].fim;
        }
      }
      if (achouPal) ateByte = ab;
    }
    if (!achouPal) {
      int iniMs = let->linhas[curL].ms;
      int proxMs = (curL + 1 < let->n) ? let->linhas[curL + 1].ms : iniMs + 3500;
      int span = proxMs > iniMs + 300 ? proxMs - iniMs : 3500;
      float pp = (float)(posMs - iniMs) / (float)span;
      if (pp < 0.0f) pp = 0.0f;
      if (pp > 1.0f) pp = 1.0f;
      ateByte = (int)(pp * lenAt);
    }
  }
  int estilo = let->sincronizada ? ajustes_lm_estilo_letra() : LS_CLASSICO, p0, p1;
  const char *grande = troca ? trAt : rawAt;
  float hK = altTxt(esK), yy = y;
  if (estilo != LS_CLASSICO) {
    StTrecho tq[4];
    int nq = quebrarTexto(esK, grande, lwP, tq, 3);
    yy = y + lsSubida(lsProgresso(n->cur.id, curL), hK);
    lsHalo(lxP, yy, fminf(largVerso(esK, grande), lwP), nq * hK * 0.94f);
  }
  if (troca) y = yy + desenharKaraoke(esK, trAt, lxP, yy, lwP, (int)strlen(trAt), 3) + 6.0f;
  else if (estilo == LS_PALAVRA && !rom && lsPalavras(let, curL, &p0, &p1))
    y = yy + lsDesenharPalavras(esK, rawAt, let, p0, p1, posMs, lxP, yy, lwP, 3) + 6.0f;
  else y = yy + desenharKaraoke(esK, rawAt, lxP, yy, lwP, ateByte, 3) + 6.0f;
  if (troca || trAt) {
    dVerso(esV, troca ? rawAt : trAt, lxP, y, lwP, 205, 222, 216, 210);
    y += altTxt(esV) + 6.0f;
  }
  y += 10.0f;
  if (curL + 1 < let->n) {
    char nxt[240]; const char *r = let->texto + let->linhas[curL + 1].off;
    const char *tn = troca ? lsTraducao(n->cur.id, curL + 1) : NULL;
    if (tn) r = tn;
    else if (rom) { lms_romanizar(r, nxt, sizeof nxt); r = nxt; }
    dVerso(esV, r, lxP, y, lwP, 175, 205, 198, 130);
  }
  return y + altTxt(esV);
}

// --- Fita (Studio 2): gravador de rolo ---------------------------------------------
// As pecas sao funcoes soltas de proposito: o carretel e o caminho da fita
// (guias, cabeca, LED) servem tambem as maquinas do modo Hardware.
static float fitaAng = 0.0f;       // giro acumulado (rad), so tocando
static float fitaImpulso = 0.0f;   // giro extra pendente do "arrastar a fita" (seek)

// Segmento reto de fita (retangulo fino girado de (xa,ya) a (xb,yb)).
static void fitaSeg(float xa, float ya, float xb, float yb, float esp, float r, float g, float b, float a) {
  float dx = xb - xa, dy = yb - ya, L = sqrtf(dx * dx + dy * dy);
  if (L < 1.0f || a <= 0.004f) return;
  gfx_girar(atan2f(dy, dx), xa, ya);
  gfx_cor((GfxRect){xa, ya - esp * 0.5f, L, esp}, 0.0f, r, g, b, a);
  gfx_sem_girar();
}

// Ponto onde a fita sai do circulo (cx,cy,r) rumo a (px,py): das duas
// tangentes, `lado` > 0 escolhe a de maior y, < 0 a de menor y.
static void fitaTangente(float cx, float cy, float r, float px, float py, int lado, float *ox, float *oy) {
  float dx = px - cx, dy = py - cy, dist = sqrtf(dx * dx + dy * dy);
  if (dist <= r + 0.5f) { *ox = cx + (dist > 0.0f ? dx / dist * r : r); *oy = cy + (dist > 0.0f ? dy / dist * r : 0.0f); return; }
  float base = atan2f(dy, dx), meio = acosf(r / dist);
  float x1 = cx + r * cosf(base + meio), y1 = cy + r * sinf(base + meio);
  float x2 = cx + r * cosf(base - meio), y2 = cy + r * sinf(base - meio);
  int primeiro = lado > 0 ? (y1 >= y2) : (y1 < y2);
  *ox = primeiro ? x1 : x2; *oy = primeiro ? y1 : y2;
}

// Raio do rolo de fita enrolada num carretel de diametro `d` com `carga` (0..1).
static float fitaRaioRolo(float d, float carga) {
  float rCubo = d * 0.20f, rMax = d * 0.455f;
  if (carga < 0.03f) carga = 0.03f;
  if (carga > 1.0f) carga = 1.0f;
  return rCubo + (rMax - rCubo) * carga;
}

// Carretel de rolo: disco escuro, rolo de fita marrom (espiras a cada ~3 px que
// encolhem/crescem com a `carga`) visto pelas 3 janelas da flange de metal
// escovado (aro + 3 raios largos em leque + cubo grande). `comArte`: o cubo
// mostra a capa `curl` redonda. Gira `ang` (rad); `alpha` vale para tudo.
static void desenharCarretel(float cx, float cy, float d, float carga, float ang, int comArte, const char *curl,
                             float alpha) {
  int fr = fraco();
  float R = d * 0.5f, rCubo = d * 0.20f, rRolo = fitaRaioRolo(d, carga);
  GfxRect disc = { cx - R, cy - R, d, d };
  if (!fr) gfx_rect((GfxRect){disc.x + d * 0.02f, disc.y + d * 0.05f, d, d}, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.50f * alpha);
  gfx_cor(disc, 0.5f, 0.035f, 0.038f, 0.045f, 0.98f * alpha);
  // Rolo de fita: base + espiras (alternando dois marrons), no maximo ~36.
  GfxRect rolo = { cx - rRolo, cy - rRolo, rRolo * 2.0f, rRolo * 2.0f };
  gfx_cor(rolo, 0.5f, 0.36f, 0.23f, 0.14f, alpha);
  { float largura = rRolo - rCubo, passo = fmaxf(3.0f, largura / (fr ? 14.0f : 36.0f));
    int k = 0;
    for (float r = rCubo + passo; r < rRolo - 0.5f; r += passo, k++) {
      int claro = k & 1;
      gfx_anel((GfxRect){cx - r, cy - r, r * 2.0f, r * 2.0f}, 0.5f, 1.1f,
               claro ? 0.52f : 0.25f, claro ? 0.34f : 0.15f, claro ? 0.21f : 0.08f, 0.55f * alpha);
    }
  }
  gfx_anel(rolo, 0.5f, 1.6f, 0.58f, 0.39f, 0.24f, 0.85f * alpha);
  if (!fr) gfx_luz_canto(rolo, 0.5f, rRolo * 0.55f, rRolo * 0.35f, rRolo * 1.2f, 1, 0.92f, 0.82f, 0.10f * alpha);
  // O que gira: um risco no rolo (mostra o giro) e os 3 raios em leque da
  // flange (cada um: tres laminas abertas em ~30 graus, aco escovado).
  gfx_girar(ang, cx, cy);
  gfx_cor((GfxRect){cx + rCubo, cy - 1.0f, rRolo - rCubo - 2.0f, 2.0f}, 0.0f, 0.10f, 0.06f, 0.03f, 0.35f * alpha);
  gfx_sem_girar();
  { float wR = d * 0.17f, L = R * 0.93f;
    static const float ABRE[3] = { -0.27f, 0.0f, 0.27f };
    for (int i = 0; i < 3; i++) {
      for (int j = 0; j < 3; j++) {
        gfx_girar(ang + (float)i * 2.0943951f + ABRE[j], cx, cy);
        GfxRect lam = { cx - wR * 0.5f, cy - L, wR, L };
        float tom = j == 0 ? 0.80f : j == 1 ? 0.70f : 0.58f;   // leque: claro -> escuro (luz de cima)
        gfx_cor(lam, (wR * 0.10f) / fmaxf(L, 1.0f), tom, tom + 0.02f, tom + 0.05f, alpha);
        if (j == 0 && !fr) gfx_luz_canto(lam, (wR * 0.10f) / fmaxf(L, 1.0f), wR * 0.2f, L * 0.10f, L * 0.8f, 1, 1, 1, 0.35f * alpha);
        gfx_sem_girar();
      }
    }
  }
  // Aro de metal escovado.
  { GfxRect aro = { cx - R * 0.98f, cy - R * 0.98f, d * 0.98f, d * 0.98f };
    gfx_anel(aro, 0.5f, fmaxf(4.0f, d * 0.035f), 0.66f, 0.68f, 0.72f, 0.98f * alpha);
    gfx_anel(aro, 0.5f, 1.4f, 1, 1, 1, 0.60f * alpha);
    gfx_anel((GfxRect){aro.x + d * 0.035f, aro.y + d * 0.035f, aro.w - d * 0.07f, aro.h - d * 0.07f}, 0.5f, 1.2f,
             0, 0, 0, 0.45f * alpha); }
  // Cubo de metal em cone (com a capa no carretel `comArte`).
  { GfxRect cubo = { cx - rCubo, cy - rCubo, rCubo * 2.0f, rCubo * 2.0f };
    gfx_cor(cubo, 0.5f, 0.62f, 0.64f, 0.68f, alpha);
    gfx_luz_canto(cubo, 0.5f, rCubo * 0.7f, rCubo * 0.55f, rCubo * 1.5f, 1, 1, 1, 0.60f * alpha);
    gfx_anel(cubo, 0.5f, 1.5f, 0, 0, 0, 0.40f * alpha);
    float ra = rCubo * 0.82f;
    char usada[700];
    GLuint tCapa = comArte ? lmcapa_tex(curl, ra * 2.0f, usada, sizeof usada) : 0;
    if (tCapa) {
      gfx_girar(ang, cx, cy);
      gfx_rect((GfxRect){cx - ra, cy - ra, ra * 2.0f, ra * 2.0f}, tCapa, GFX_AVATAR, 0, 0, 0, 0.5f, 1, 1, 1, alpha);
      gfx_sem_girar();
      gfx_anel((GfxRect){cx - ra, cy - ra, ra * 2.0f, ra * 2.0f}, 0.5f, 1.5f, 0, 0, 0, 0.45f * alpha);
    } else {
      float ri = rCubo * 0.55f;
      gfx_cor((GfxRect){cx - ri, cy - ri, ri * 2.0f, ri * 2.0f}, 0.5f, 0.56f, 0.58f, 0.62f, alpha);
      gfx_luz_canto((GfxRect){cx - ri, cy - ri, ri * 2.0f, ri * 2.0f}, 0.5f, ri * 0.6f, ri * 0.5f, ri * 1.4f, 1, 1, 1, 0.45f * alpha);
    }
    float ex = fmaxf(6.0f, d * 0.03f);
    gfx_cor((GfxRect){cx - ex * 0.5f, cy - ex * 0.5f, ex, ex}, 0.5f, 0.12f, 0.13f, 0.15f, alpha); }
}

// Rolete-guia de metal (raio `rr`).
static void desenharGuiaFita(float x, float y, float rr, float alpha) {
  GfxRect g = { x - rr, y - rr, rr * 2.0f, rr * 2.0f };
  gfx_cor(g, 0.5f, 0.66f, 0.68f, 0.72f, alpha);
  gfx_luz_canto(g, 0.5f, rr * 0.6f, rr * 0.5f, rr * 1.5f, 1, 1, 1, 0.50f * alpha);
  gfx_anel(g, 0.5f, 1.2f, 0, 0, 0, 0.40f * alpha);
  gfx_cor((GfxRect){x - rr * 0.3f, y - rr * 0.3f, rr * 0.6f, rr * 0.6f}, 0.5f, 0.18f, 0.19f, 0.21f, alpha);
}
// Cabeca de leitura: bloco de metal centrado em (x,y), girado `ang` (a fita
// passa pela face de cima).
static void desenharCabecaFita(float x, float y, float esc, float ang, float alpha) {
  float hw = fmaxf(18.0f, esc * 0.13f), hh = fmaxf(14.0f, esc * 0.10f);
  GfxRect cab = { x - hw * 0.5f, y - hh * 0.5f, hw, hh };
  gfx_girar(ang, x, y);
  gfx_cor(cab, 0.18f, 0.44f, 0.46f, 0.50f, alpha);
  gfx_cor((GfxRect){cab.x + hw * 0.08f, cab.y + hh * 0.55f, hw * 0.84f, hh * 0.30f}, 0.3f, 0.55f, 0.42f, 0.20f, alpha);
  gfx_luz_canto(cab, 0.18f, hw * 0.3f, 0.0f, hw * 1.1f, 1, 1, 1, 0.30f * alpha);
  gfx_anel(cab, 0.18f, 1.2f, 0, 0, 0, 0.45f * alpha);
  gfx_cor((GfxRect){x - hw * 0.18f, cab.y, hw * 0.36f, hh * 0.30f}, 0.3f, 0.86f, 0.88f, 0.92f, alpha);
  gfx_sem_girar();
}
// LED verde: aceso tocando (pulsa sem animacoes reduzidas), apagado parado.
static void desenharLedFita(float x, float y, float esc, int tocando, float alpha) {
  float ld = fmaxf(8.0f, esc * 0.03f);
  float pul = (!tocando) ? 0.25f : animRed() ? 1.0f : 0.70f + 0.30f * sinf((float)SDL_GetTicks() * 0.0042f);
  GfxRect led = { x - ld * 0.5f, y - ld * 0.5f, ld, ld };
  gfx_cor((GfxRect){led.x - ld * 0.35f, led.y - ld * 0.35f, ld * 1.7f, ld * 1.7f}, 0.25f, 0.10f, 0.11f, 0.12f, alpha);
  if (tocando) brilhoAtras(led, 0.5f, ld * 1.2f, 0.25f, 0.95f, 0.40f, 0.55f * pul * alpha);
  gfx_cor(led, 0.5f, 0.20f * pul + 0.05f, 0.85f * pul + 0.12f, 0.35f * pul + 0.08f, alpha);
  gfx_luz_canto(led, 0.5f, ld * 0.35f, ld * 0.3f, ld * 0.8f, 1, 1, 1, 0.45f * pul * alpha);
}

// Caminho da fita: do rolo E (cxE,cyE,rE) pelas guias (gx,gy)[0..nG) ate o rolo
// D. `ladoE`/`ladoD` escolhem a tangente em cada rolo (ver fitaTangente). A
// cabeca e o LED ficam por conta de quem chama (posicao muda por layout).
static void desenharCaminhoFita(float cxE, float cyE, float rE, int ladoE, float cxD, float cyD, float rD, int ladoD,
                                const float *gx, const float *gy, int nG, float esc, float alpha) {
  float rr = fmaxf(6.0f, esc * 0.045f), esp = fmaxf(2.0f, esc * 0.008f);
  const float fr_ = 0.36f, fg_ = 0.23f, fb_ = 0.13f;
  float tx, ty;
  if (nG < 1) return;
  fitaTangente(cxE, cyE, rE, gx[0], gy[0], ladoE, &tx, &ty);
  fitaSeg(tx, ty, gx[0], gy[0], esp, fr_, fg_, fb_, alpha);
  for (int i = 0; i + 1 < nG; i++) fitaSeg(gx[i], gy[i], gx[i + 1], gy[i + 1], esp, fr_, fg_, fb_, alpha);
  fitaTangente(cxD, cyD, rD, gx[nG - 1], gy[nG - 1], ladoD, &tx, &ty);
  fitaSeg(gx[nG - 1], gy[nG - 1], tx, ty, esp, fr_, fg_, fb_, alpha);
  for (int i = 0; i < nG; i++) desenharGuiaFita(gx[i], gy[i], rr, alpha);
}

static void ptFita(int dir, int b) {
  (void)b;
  double d = lmus_dur(), p = lmus_pos() + dir * 10.0;
  if (p < 0.0) p = 0.0;
  if (d > 1.0 && p > d - 1.0) p = d - 1.0;
  lmus_buscar(p);
  if (!animRed()) fitaImpulso += dir * 2.4f;
}

static float fitaFrac(const StNP *n) {
  float frac = n->dur > 0.5 ? (float)(n->pos / n->dur) : 0.0f;
  return frac < 0.0f ? 0.0f : frac > 1.0f ? 1.0f : frac;
}
static void fitaFocoEToque(float cx1, float cy1, float d1, float cx2, float cy2, float d2, const StNP *n) {
  if (zona == ST_Z_BARRA) {
    gfx_anel_fora((GfxRect){cx1 - d1 * 0.5f, cy1 - d1 * 0.5f, d1, d1}, 0.5f, 6.0f, 3.0f, 1, 1, 1, 0.85f);
    gfx_anel_fora((GfxRect){cx2 - d2 * 0.5f, cy2 - d2 * 0.5f, d2, d2}, 0.5f, 6.0f, 3.0f, 1, 1, 1, 0.85f);
  }
  if (n->dur > 1.0) {
    alvo((GfxRect){cx1 - d1 * 0.5f, cy1 - d1 * 0.5f, d1, d1}, NULL, ptFita, -1, 0);
    alvo((GfxRect){cx2 - d2 * 0.5f, cy2 - d2 * 0.5f, d2, d2}, NULL, ptFita, 1, 0);
  }
}

// O deck da TV: carretel com a capa em (cx1,cy1), o outro 1,04 d a direita e
// `dy` abaixo; a fita desce pela esquerda do de cima ate a guia A, corre
// reta pelo LED e pela cabeca ate a guia B e entra no de baixo pela esquerda.
// Toque num carretel arrasta a fita 10 s.
static void desenharDeckFita(const StNP *n, float cx1, float cy1, float d, float dy) {
  float frac = fitaFrac(n), cE = 1.0f - frac, cD = frac;
  float cx2 = cx1 + d * 1.04f, cy2 = cy1 + dy;
  int red = animRed();
  float angE = red ? 0.0f : fitaAng * 1.18f, angD = red ? 0.0f : fitaAng * 0.92f;
  float yG = cy1 + d * 0.68f;
  float gx[2] = { cx1 - d * 0.26f, cx1 + d * 0.42f }, gy[2] = { yG, yG };
  desenharCaminhoFita(cx1, cy1, fitaRaioRolo(d, cE), -1, cx2, cy2, fitaRaioRolo(d, cD), 1, gx, gy, 2, d, 1.0f);
  desenharLedFita(cx1 - d * 0.07f, yG - d * 0.04f, d, n->tocando, 1.0f);
  desenharCabecaFita(cx1 + d * 0.16f, yG + d * 0.025f, d, 0.0f, 1.0f);
  desenharCarretel(cx1, cy1, d, cE, angE, 1, n->curl, 1.0f);
  desenharCarretel(cx2, cy2, d, cD, angD, 0, NULL, 1.0f);
  fitaFocoEToque(cx1, cy1, d, cx2, cy2, d, n);
}

// O deck do telefone em pe: os dois carreteis enormes, cortados pelas bordas
// (o da capa no alto a direita, o outro no meio a esquerda), e a fita subindo
// em diagonal pelo canto de cima a esquerda (guias, cabeca e LED).
static float fitaRetratoBase(float W, float H) { return fminf(W, H * 0.47f); }
static void desenharDeckFitaRetrato(const StNP *n, float W, float H) {
  float frac = fitaFrac(n), cE = 1.0f - frac, cD = frac;
  float b = fitaRetratoBase(W, H), d1 = b * 0.66f, d2 = b * 0.76f;
  float cx1 = W - b * 0.29f, cy1 = H * 0.19f;
  float cx2 = b * 0.20f, cy2 = cy1 + b * 0.64f;
  int red = animRed();
  float angE = red ? 0.0f : fitaAng * 1.18f, angD = red ? 0.0f : fitaAng * 0.92f;
  // A fita sai do rolo de baixo, sobe pelas guias e entra no de cima.
  float gx[3] = { cx2 - b * 0.135f, cx2 + b * 0.05f, cx1 - b * 0.34f };
  float gy[3] = { cy2 - b * 0.395f, cy2 - b * 0.53f, cy1 - b * 0.24f };
  desenharCaminhoFita(cx2, cy2, fitaRaioRolo(d2, cD), -1, cx1, cy1, fitaRaioRolo(d1, cE), -1, gx, gy, 3, d1, 1.0f);
  { float ang = atan2f(gy[2] - gy[1], gx[2] - gx[1]), off = d1 * 0.05f;
    float hx = (gx[1] + gx[2]) * 0.5f, hy = (gy[1] + gy[2]) * 0.5f;
    desenharCabecaFita(hx - sinf(ang) * off, hy + cosf(ang) * off, d1, ang, 1.0f);
    desenharLedFita(hx - b * 0.02f, gy[2] + b * 0.03f, d1, n->tocando, 1.0f); }
  desenharCarretel(cx1, cy1, d1, cE, angE, 1, n->curl, 1.0f);
  desenharCarretel(cx2, cy2, d2, cD, angD, 0, NULL, 1.0f);
  fitaFocoEToque(cx1, cy1, d1, cx2, cy2, d2, n);
}

// Fundo da Fita: ardosia escura tingida pela cor da capa (palAtual).
static void desenharFundoFita(float W, float H) {
  const float *f = palAtual.fundo, *br = palAtual.brilho;
  gfx_cor((GfxRect){0, 0, W, H}, 0, 0.085f + f[0] * 0.55f, 0.095f + f[1] * 0.55f, 0.115f + f[2] * 0.55f, 0.82f);
  if (!fraco())
    gfx_rect((GfxRect){-W * 0.20f, -H * 0.40f, W * 0.90f, H * 1.10f}, 0, GFX_SOMBRA, 0.75f, 0, 0, 0.5f,
             br[0], br[1], br[2], 0.22f);
}

// Coluna da Fita na TV: a letra grande no alto (cantada clara, a cantar
// apagada), embaixo titulo compacto, controles, selo, progresso e as pilulas
// Letras/Equalizador/Fila. Mesmo foco do Padrao (0..4 botoes, 5..7 pilulas).
// Sem letra sincronizada: o titulo grande no lugar dela.
static void colunaFita(const StNP *n, float rx, float rw, float H) {
  float claro[3]; tomClaro(0.55f, claro);
  const int nB = 5;
  float bd = fminf(modoCelular() ? 96.0f : 76.0f, (rw - 40.0f) / (nB + 1.6f)), pd = bd * 1.20f, bgap = bd * 0.30f;
  float pilH = 66.0f, pilY = H - 56.0f - pilH;
  float hC = altTxt(TXT_CAPTION), hT = altTxt(TXT_G30B), hA = altTxt(TXT_BODY);
  float progY = pilY - 30.0f - hC;
  float cyB = progY - 26.0f - pd * 0.5f;
  float tY = cyB - pd * 0.5f - 22.0f - hT - hA;
  const LmLetra *let = n->tem ? lmletra_de(n->cur.id) : NULL;
  int comLetra = let && let->n > 0 && let->sincronizada;
  if (comLetra) {
    TxtEstilo esK = rw > 600.0f ? TXT_TITULO1 : TXT_TITULO2;
    blocoLetraGrande(n, let, rx, 150.0f, rw, esK, TXT_HEADLINE, 0);   // (o karaoke usa o recorte: sem recorte aqui)
    alvo((GfxRect){rx, 150.0f, rw, fmaxf(60.0f, tY - 190.0f)}, NULL, ptCtrl, 6, 0);
    dTxtLim(TXT_G30B, n->tem ? n->cur.titulo : i18n("Nada tocando"), rx, tY, rw, c255(claro[0]), c255(claro[1]), c255(claro[2]), 255);
    dTxtLim(TXT_BODY, n->tem ? n->cur.canal : "", rx, tY + hT, rw, 210, 224, 220, 240);
  } else {
    const char *tit = n->tem ? n->cur.titulo : i18n("Nada tocando");
    TxtEstilo esT = largTxt(TXT_TITULO1, tit) > rw ? TXT_TITULO2 : TXT_TITULO1;
    float y = fmaxf(150.0f, tY - 260.0f);
    dTxtLim(esT, tit, rx, y, rw, c255(claro[0]), c255(claro[1]), c255(claro[2]), 255);
    y += altTxt(esT) + 4.0f;
    dTxtLim(TXT_PLR_CORPO, n->tem ? n->cur.canal : "", rx, y, rw, 214, 226, 222, 240);
    y += altTxt(TXT_PLR_CORPO) + 24.0f;
    linhaSelo(n, rx, y, rw);
  }
  float bx = rx;
  const char *ics[5] = { "lms_rewind", n->tocando ? "pl_pause-f" : "pl_play-f", "lms_forward", NULL, "aj_ellipsis" };
  for (int i = 0; i < nB; i++) {
    float d = (i == 1) ? pd : bd;
    int foc = (zona == ST_Z_CONTROLES && focoIdx == i);
    if (i == 3) botaoCoracao(bx + d * 0.5f, cyB, d, n->salvo, foc, ptCtrl, 3);
    else desenharBotaoCirc(bx + d * 0.5f, cyB, d, ics[i], i == 1, foc, ptCtrl, i == 4 ? 15 : i, 0);
    bx += d + bgap;
  }
  if (comLetra && n->badge[0] && bx + 20.0f < rx + rw)
    dTxtLim(TXT_CAPTION, n->badge, bx + 12.0f, cyB - hC * 0.5f, rx + rw - bx - 12.0f, 200, 214, 210, 235);
  float tw = fmaxf(largTxt(TXT_CAPTION, n->tPos), largTxt(TXT_CAPTION, n->tDur)) + 22.0f;
  desenharBarraProgresso((GfxRect){rx + tw, progY + hC * 0.5f - 4, rw - tw * 2, 9}, n->pos, n->dur, 1, zona == ST_Z_BARRA);
  dTxt(TXT_CAPTION, n->tPos, rx, progY, 200, 214, 210, 235);
  { TxtLinha dl = txt_linha(TXT_CAPTION, n->tDur, 200, 214, 210, 235); txt_desenhar(dl, rx + rw - dl.w, progY); }
  const char *pr[3] = { i18n("Letras"), i18n("Equalizador"), i18n("Fila") };
  const char *pi[3] = { "aj_message-square", "aj_sliders-horizontal", "aj_list-music" };
  int pac[3] = { 6, 4, 7 };
  float pw[3], somaW = 0;
  for (int i = 0; i < 3; i++) { pw[i] = largPilula(pi[i], pr[i], pilH); somaW += pw[i]; }
  float gapP = (rw - somaW) / 2.0f;
  if (gapP < 14.0f) gapP = 14.0f;
  if (gapP > 120.0f) gapP = 120.0f;
  float px = rx;
  for (int i = 0; i < 3; i++) {
    desenharPilulaIc((GfxRect){px, pilY, pw[i], pilH}, pi[i], pr[i], i == 0 && lyricsSheet,
                     zona == ST_Z_CONTROLES && focoIdx == nB + i, ptCtrl, pac[i], 0);
    px += pw[i] + gapP;
  }
}

// O telefone em pe na Fita: os carreteis por cima, a coluna de botoes redondos
// na borda direita (trocar visual, mais, coracao, voltar, tocar, avancar) e,
// embaixo a esquerda, titulo, artista, origem, a linha da letra, o formato, o
// progresso e Letras/Equalizador/Fila. Toques de >= 44 dp (alvo()).
static void ptSkinProx(int a, int b) { (void)a; (void)b; ptSkin((ajustes_lm_skin() + 1) % 5, 0); }
static void desenharFitaRetrato(const StNP *n, float W, float H) {
  float claro[3]; tomClaro(0.50f, claro);
  const float *ac = palAtual.acento;
  desenharFundoFita(W, H);
  desenharDeckFitaRetrato(n, W, H);
  // Veu embaixo para o texto ler sobre o carretel cortado.
  gfx_rect((GfxRect){0, H * 0.55f, W, H * 0.45f + 1.0f}, 0, GFX_VEU_BAIXO, 0, 0, 0, 0, 0.03f, 0.035f, 0.04f, 0.85f);
  desenharSkinSeletor(W);
  botaoVoltar(16.0f, 44.0f, abaAnterior);
  float bd = fmaxf(64.0f, toqueMin() * 0.5f), gap = 14.0f;
  float lx = 24.0f, lwFull = W - 48.0f;
  float hC = altTxt(TXT_CAPTION), hT = altTxt(TXT_G30B), hA = altTxt(TXT_BODY), hL = altTxt(TXT_G21B);
  float iconsY = H - 30.0f - bd * 0.5f;
  float barY = iconsY - bd * 0.5f - 34.0f - hC;
  float fmtY = barY - 22.0f - hC;
  // Coluna de botoes na borda direita, terminando acima do formato.
  { float colX = W - 20.0f - bd * 0.5f, yBot = fmtY - 16.0f - bd * 0.5f;
    for (int i = 5; i >= 0; i--) {
      float cy = yBot - (5 - i) * (bd + gap);
      if (i == 0) desenharBotaoCirc(colX, cy, bd, "aj_rotate-cw", 0, 0, ptSkinProx, 0, 0);
      else if (i == 1) desenharBotaoCirc(colX, cy, bd, "aj_ellipsis", 0, 0, ptCtrl, 15, 0);
      else if (i == 2) botaoCoracao(colX, cy, bd, n->salvo, 0, ptCtrl, 3);
      else if (i == 3) desenharBotaoCirc(colX, cy, bd, "lms_rewind", 0, 0, ptCtrl, 0, 0);
      else if (i == 4) desenharBotaoCirc(colX, cy, bd, n->tocando ? "pl_pause-f" : "pl_play-f", 1, 0, ptCtrl, 1, 0);
      else desenharBotaoCirc(colX, cy, bd, "lms_forward", 0, 0, ptCtrl, 2, 0);
    } }
  float lw = W - lx - bd - 44.0f;
  // Texto, de baixo para cima a partir do formato.
  char lbuf[260];
  int idxL = -1;
  const char *letra = letraAtual(n, lbuf, sizeof lbuf, &idxL);
  const char *trad = letra ? lsTraducao(n->cur.id, idxL) : NULL;
  int troca = trad && ajustes_lm_trocar_trad();
  float hP = (letra && (troca ? letra : trad)) ? hC + 2.0f : 0.0f;
  float yL = fmtY - 14.0f - (letra ? hL + hP : 0.0f);
  float yO = yL - (n->origem[0] ? hC + 12.0f : 6.0f);
  float yT = yO - hA - hT;
  dTxtLim(TXT_G30B, n->tem ? n->cur.titulo : i18n("Nada tocando"), lx, yT, lw, c255(claro[0]), c255(claro[1]), c255(claro[2]), 255);
  dTxtLim(TXT_BODY, n->tem ? n->cur.canal : "", lx, yT + hT, lw, 210, 224, 220, 240);
  if (n->origem[0]) dTxtLim(TXT_CAPTION, nomeOrigem(n->origem), lx, yO, lw, 220, 230, 228, 235);
  if (letra) {
    int posMs = (int)(n->pos * 1000.0) + lmstudio_lib_offset_obter(n->cur.id);
    float lwU = lsLinhaUnica(TXT_G21B, troca ? trad : letra, n->cur.id, lmletra_de(n->cur.id), idxL,
                             !troca && !ajustes_lm_romanizar(), posMs, lx, yL, lw - 30.0f);
    gfx_icone((GfxRect){lx + lwU + 8.0f, yL + (hL - 24.0f) * 0.5f, 24, 24}, "aj_chevron-right", ac[0], ac[1], ac[2], 0.85f);
    if (hP > 0.0f) dVerso(TXT_CAPTION, troca ? letra : trad, lx, yL + hL + 2.0f, lw - 30.0f, 196, 212, 208, 215);
    alvo((GfxRect){lx, yL, lwU + 40.0f, hL + hP}, NULL, ptCtrl, 6, 0);
  }
  if (n->badgeLongo[0]) dTxtC(TXT_CAPTION, n->badgeLongo, W * 0.5f, fmtY + hC * 0.5f, lwFull, 200, 214, 210, 235);
  desenharBarraProgresso((GfxRect){lx, barY + 6, lwFull, 8}, n->pos, n->dur, 1, 0);
  dTxt(TXT_CAPTION, n->tPos, lx, barY + 22.0f, 200, 214, 210, 235);
  if (n->badge[0]) dTxtC(TXT_CAPTION, n->badge, W * 0.5f, barY + 22.0f + hC * 0.5f, lwFull * 0.5f, 200, 214, 210, 235);
  { TxtLinha dl = txt_linha(TXT_CAPTION, n->tDur, 200, 214, 210, 235); txt_desenhar(dl, lx + lwFull - dl.w, barY + 22.0f); }
  desenharBotaoCirc(lx + bd * 0.5f, iconsY, bd, "aj_message-square", 0, 0, ptCtrl, 6, 0);
  desenharBotaoCirc(W * 0.5f, iconsY, bd, "aj_sliders-horizontal", 0, 0, ptCtrl, 4, 0);
  desenharBotaoCirc(lx + lwFull - bd * 0.5f, iconsY, bd, "aj_list-music", 0, 0, ptCtrl, 7, 0);
}

// A lista da letra (linha cantada em destaque, traducao embaixo, toque busca)
// na coluna px..px+pw, de ly ate ly+lh. Usada pela folha Letras e pela gaveta
// de metal do Hardware (lmstudio_hw.inc). Rola por letraScroll.
static void letraLista(float px, float pw, float ly, float lh) {
  LtItem cur; int tem = lmus_atual(&cur);
  int offMs = tem ? lmstudio_lib_offset_obter(cur.id) : 0;
  const LmLetra *let = tem ? lmletra_de(cur.id) : NULL;
  if (!let || let->n == 0) {
    dTxt(TXT_BODY, i18n("Sem letra disponível para esta música."), px + 24, ly + 24, 185, 200, 196, 230);
    letraMaxScroll = 0.0f;
    return;
  }
  int posMs = (int)(lmus_pos() * 1000.0) + offMs;
  int ativa = let->sincronizada ? lmletra_linha_em(let->linhas, let->n, posMs) : -1;
  // Com a traducao chegando, cada linha ganha a segunda (pequena) embaixo.
  int comTrad = lsTraducao(cur.id, ativa >= 0 ? ativa : 0) != NULL;
  if (!comTrad && ajustes_lm_traduzir())
    for (int i = 0; i < let->n && i < 12 && !comTrad; i++) comTrad = lsTraducao(cur.id, i) != NULL;
  float hTr = comTrad ? altTxt(TXT_CAPTION) + 4.0f : 0.0f;
  float step = fmaxf(altTxt(TXT_G30B) + 24.0f + hTr, toqueMin() + 6.0f);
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
  gfx_recorte(px + 12, ly, pw - 24, lh);
  int rom = ajustes_lm_romanizar(), trocar = ajustes_lm_trocar_trad();
  for (int i = 0; i < let->n; i++) {
    float y = ly + i * step - letraScroll;
    if (y + step < ly || y > ly + lh) continue;
    char lbuf[260]; const char *raw = let->texto + let->linhas[i].off;
    if (rom) { lms_romanizar(raw, lbuf, sizeof lbuf); raw = lbuf; }
    const char *tr = comTrad ? lsTraducao(cur.id, i) : NULL;
    int troca = tr && trocar;
    const char *grande = troca ? tr : raw, *pequena = troca ? raw : tr;
    int ehAtiva = (i == ativa);
    if (ehAtiva) gfx_cor((GfxRect){px + 18, y - 2, pw - 36, step - 4}, 0.25f,
                         palAtual.acento[0], palAtual.acento[1], palAtual.acento[2], 0.18f);
    { TxtEstilo es = ehAtiva ? TXT_G30B : TXT_CALLOUT;
      float ty = y - 2 + (step - 4 - altTxt(es) - hTr) * 0.5f;
      if (ehAtiva) {
        lsLinhaUnica(es, grande, cur.id, let, i, !troca && !rom, posMs, px + 30, ty, pw - 60);
      } else {
        dVerso(es, grande, px + 30, ty, pw - 60, 185, 200, 196, 185);
      }
      if (pequena) dVerso(TXT_CAPTION, pequena, px + 30, ty + altTxt(es) + 4.0f, pw - 60,
                          ehAtiva ? 214 : 170, ehAtiva ? 228 : 186, ehAtiva ? 224 : 182, ehAtiva ? 225 : 165); }
    if (let->sincronizada && let->linhas[i].ms >= 0)
      ponteiro_alvo_faixa(px + 18, y - 2, pw - 36, step - 4, ly, ly + lh, NULL, ptLetraSeek, let->linhas[i].ms, 0);
  }
  gfx_sem_recorte();
}

#include "lmstudio_hw.inc"

static void desenharTocando(float W, float H) {
  StNP n;
  lerNP(&n);
  int skin = ajustes_lm_skin();
  if (skin == 4) { desenharHardware(&n, W, H); return; }
  int red = animRed();
  const float *ac = palAtual.acento;
  float claro[3]; tomClaro(0.50f, claro);

  // --- VINIL, PADRAO e FITA na TV / paisagem ---
  if ((skin == 1 || skin == 0 || skin == 3) && !retrato()) {
    float rx;
    if (skin == 3) {
      // Dois carreteis escalonados (o esquerdo mais alto), sem se tocar; a
      // coluna de informacoes fica com pelo menos ~560 px.
      float d = fminf(H * 0.42f, W * 0.24f);
      float dMax = (W - x0() - 30.0f - 80.0f - 64.0f - 560.0f) / 2.04f;
      if (d > dMax) d = fmaxf(dMax, H * 0.26f);
      float cx1 = x0() + 30.0f + d * 0.5f, cy1 = H * 0.52f - d * 0.33f;
      desenharFundoFita(W, H);
      desenharDeckFita(&n, cx1, cy1, d, d * 0.66f);
      rx = cx1 + d * 1.04f + d * 0.5f + 80.0f;
    } else if (skin == 1) {
      float d = fminf(H * 0.80f, W * 0.44f);
      float slideOff = red ? 0.0f : (1.0f - vinilSlide) * -d * 0.35f;
      float cx = x0() + d * 0.5f + 20.0f + slideOff;
      desenharVinil(&n, cx, H * 0.535f, d, red);
      rx = x0() + d + 20.0f + d * 0.16f;
    } else {
      float sz = fminf(H * 0.64f, W * 0.36f);
      float ax = x0() + 40.0f, ay = (H - sz) * 0.5f + 16.0f;
      GfxRect art = { ax, ay, sz, sz };
      brilhoAtras(art, 0.05f, sz * 0.10f, palAtual.brilho[0], palAtual.brilho[1], palAtual.brilho[2], 0.75f);
      if (!gfx_efeitos_minimos())
        gfx_rect((GfxRect){ax, ay + sz * 0.04f, sz, sz}, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.05f, 0, 0, 0, 0.55f);
      desenharCapa(art, 0.05f, n.curl, 0);
      rx = ax + sz + 90.0f;
    }
    float rw = W - rx - 64.0f;
    desenharSkinSeletor(W);
    botaoVoltar(x0(), 76.0f, abaAnterior);
    if (skin == 3) colunaFita(&n, rx, rw, H);
    else colunaInfo(&n, rx, rw, H, skin == 1);
    return;
  }

  // --- POSTER ---
  if (skin == 2) {
    int pt = retrato();
    float artW = pt ? W : W * 0.56f;
    float artH = pt ? H * 0.44f : H;
    desenharCapa((GfxRect){0, 0, artW, artH}, 0.0f, n.curl, 0);
    const float *f = palAtual.fundo;
    float fr = f[0] * 0.55f + 0.010f, fg = f[1] * 0.55f + 0.014f, fb = f[2] * 0.55f + 0.014f;
    if (!pt) {
      // Borda direita esvanecida: uma GFX_SOMBRA enorme cuja borda ESQUERDA cai
      // no inicio do degrade; com uPar.x = largura da rampa em px ela fica cheia
      // dali para a direita (box-shadow). Um quad so, sem faixas nem emendas.
      // Raio > 0 de proposito: com raio 0 o gfx usa uAlt = 8192 e a rampa vira degrau.
      float fw = artW * 0.42f, x0f = artW - fw;
      if (!gfx_efeitos_minimos())
        gfx_rect((GfxRect){x0f, -H * 2.0f, W * 2.0f, H * 5.0f}, 0, GFX_SOMBRA, 1.0f, fw * gfx_px_por_unidade(), 0, 0.01f, fr, fg, fb, 1.0f);
      else
        for (int i = 0; i < 12; i++)
          gfx_cor((GfxRect){x0f + fw * i / 12.0f, 0, fw / 12.0f, H}, 0, fr, fg, fb, (i + 1) / 12.0f);
    }
    {
      float vh = artH * 0.40f, y0v = artH - vh;
      if (!gfx_efeitos_minimos())
        gfx_rect((GfxRect){-W, y0v, W * 3.0f, H * 4.0f}, 0, GFX_SOMBRA, 1.0f, vh * gfx_px_por_unidade(), 0, 0.01f, fr, fg, fb, 1.0f);
      else
        gfx_rect((GfxRect){0, y0v, artW, vh + 1.0f}, 0, GFX_VEU_BAIXO, 0, 0, 0, 0, fr, fg, fb, 1.0f);
    }

    // Arco de progresso (Bezier) + visualizador + cabeca de leitura.
    float arcX = pt ? 22.0f : 44.0f, arcW = pt ? W - 44.0f : artW * 0.74f;
    float arcY = pt ? artH - 30.0f : H - 170.0f, rise = pt ? 70.0f : 120.0f;
    float frac = n.dur > 0.5 ? (float)(n.pos / n.dur) : 0.0f;
    if (frac < 0.0f) frac = 0.0f;
    if (frac > 1.0f) frac = 1.0f;
    #define BZX(t) (arcX * (1 - (t)) * (1 - (t)) + (arcX + arcW * 0.55f) * 2 * (1 - (t)) * (t) + (arcX + arcW) * (t) * (t))
    #define BZY(t) (arcY * (1 - (t)) * (1 - (t)) + (arcY - rise * 2.0f) * 2 * (1 - (t)) * (t) + (arcY + rise * 0.05f) * (t) * (t))
    const int NS = 30;
    for (int i = 0; i < NS; i++) {
      float t0 = i / (float)NS, t1 = (i + 1) / (float)NS;
      int passou = t1 <= frac + 0.0001f;
      if (!passou && t0 < frac) {
        linhaSeg(BZX(t0), BZY(t0), BZX(frac), BZY(frac), 3.0f, 9.0f, ac[0], ac[1], ac[2], 0.95f);
        linhaSeg(BZX(frac), BZY(frac), BZX(t1), BZY(t1), 2.0f, 3.0f, 1, 1, 1, 0.32f);
      } else if (passou) linhaSeg(BZX(t0), BZY(t0), BZX(t1), BZY(t1), 3.0f, 9.0f, ac[0], ac[1], ac[2], 0.95f);
      else linhaSeg(BZX(t0), BZY(t0), BZX(t1), BZY(t1), 2.0f, 3.0f, 1, 1, 1, 0.32f);
    }
    int bars = pt ? 14 : 20, haN = lmnivel_ha() && !red && n.tocando;
    LmNivel nv;
    if (haN) lmnivel_ler(SDL_GetTicks(), &nv);
    for (int i = 0; i < bars; i++) {
      float u = (i + 0.5f) / bars;
      float bx = BZX(u), by = BZY(u) + (pt ? 22.0f : 34.0f);
      float pf = u * (LMNIVEL_FAIXAS - 1.001f), ff = pf - floorf(pf);
      float energia = haN ? 0.08f + 0.92f * (nv.faixa[(int)pf] * (1.0f - ff) + nv.faixa[(int)pf + 1] * ff) : (red || !n.tocando) ? 0.18f + 0.10f * (float)((i * 7) % 3) : (0.25f + 0.75f * fabsf(sinf(vizFase * 3.1f + i * 0.72f)));
      float bh = (pt ? 8.0f : 10.0f) + energia * (pt ? 34.0f : 54.0f);
      int passou = (u <= frac);
      gfx_cor((GfxRect){bx - 3.5f, by, 7.0f, bh}, 3.5f / bh,
              passou ? ac[0] : 1.0f, passou ? ac[1] : 1.0f, passou ? ac[2] : 1.0f, passou ? 0.92f : 0.28f);
      if (n.dur > 1.0) ponteiro_alvo(bx - arcW / bars * 0.5f, BZY(u) - 30, arcW / bars, 90, NULL, ptBuscarBarra, (int)(u * 1000.0f), 0);
    }
    float phX = BZX(frac), phY = BZY(frac), phD = pt ? 26.0f : 34.0f;
    GfxRect ph = { phX - phD * 0.5f, phY - phD * 0.5f, phD, phD };
    brilhoAtras(ph, 0.5f, phD * 0.6f, ac[0], ac[1], ac[2], 0.8f);
    gfx_cor(ph, 0.5f, 1, 1, 1, 1.0f);
    if (zona == ST_Z_BARRA) gfx_anel_fora(ph, 0.5f, 4.0f, 3.0f, 1, 1, 1, 0.98f);
    if (pt) {
      dTxt(TXT_CAPTION, n.tPos, arcX, arcY + 12, 225, 236, 232, 240);
      TxtLinha dl = txt_linha(TXT_CAPTION, n.tDur, 225, 236, 232, 240);
      txt_desenhar(dl, arcX + arcW - dl.w, BZY(1.0f) - rise * 0.5f - dl.h);
    } else {
      dTxt(TXT_CALLOUT, n.tPos, arcX, arcY + 50, 225, 236, 232, 240);
      TxtLinha dl = txt_linha(TXT_CALLOUT, n.tDur, 225, 236, 232, 240);
      txt_desenhar(dl, arcX + arcW - dl.w, arcY + 50);
    }
    #undef BZX
    #undef BZY

    desenharSkinSeletor(W);
    botaoVoltar(pt ? 20.0f : x0(), pt ? 44.0f : 76.0f, abaAnterior);

    float lxP = pt ? 24.0f : artW + 30.0f;
    float lwP = W - lxP - (pt ? 24.0f : 64.0f);
    float lyP = pt ? artH + 64.0f : 170.0f;
    const LmLetra *let = n.tem ? lmletra_de(n.cur.id) : NULL;
    int offMs = n.tem ? lmstudio_lib_offset_obter(n.cur.id) : 0;
    TxtEstilo esK = pt ? TXT_TITULO3 : (lwP > 640.0f ? TXT_TITULO1 : TXT_TITULO2);
    TxtEstilo esV = pt ? TXT_CALLOUT : TXT_HEADLINE;
    float y = lyP;
    if (let && let->n > 0) {
      y = blocoLetraGrande(&n, let, lxP, y, lwP, esK, esV, 1) + 30.0f;
    } else {
      dTxtLim(TXT_HEADLINE, i18n("Sem letra sincronizada para esta música"), lxP, y + 40, lwP, 190, 206, 202, 220);
      y += 40 + altTxt(TXT_HEADLINE) + 40.0f;
    }

    // Chips: Romanizar, atraso -/+, Compartilhar, Letras, Fila (foco 0..5)
    float pH = fmaxf(50.0f, toqueMin() * (pt ? 0.5f : 0.0f));
    char offStr[48]; snprintf(offStr, sizeof offStr, "%s %+.1f s", i18n("Atraso"), offMs / 1000.0f);
    float cxP = lxP, cyP = y;
    #define CHIP(ic, rot, ativa, idx, acao) do { \
      float cw_ = (rot) ? largPilula(ic, rot, pH) : pH + 8.0f; \
      if (cxP + cw_ > lxP + lwP + 2.0f) { cxP = lxP; cyP += pH + 12.0f; } \
      desenharPilulaIc((GfxRect){cxP, cyP, cw_, pH}, ic, rot, ativa, zona == ST_Z_CONTROLES && focoIdx == (idx), ptCtrl, acao, 0); \
      cxP += cw_ + 12.0f; } while (0)
    CHIP("aj_languages", i18n("Romanizar"), ajustes_lm_romanizar(), 0, 8);
    CHIP("aj_minus", NULL, 0, 1, 13);
    { float lw = largTxt(TXT_G21B, offStr) + 8.0f;
      if (cxP + lw + pH + 20.0f > lxP + lwP + 2.0f) { cxP = lxP; cyP += pH + 12.0f; }
      dTxtC(TXT_G21B, offStr, cxP + lw * 0.5f, cyP + pH * 0.5f, 0, 228, 238, 234, 245); cxP += lw + 12.0f; }
    CHIP("aj_plus", NULL, 0, 2, 9);
    CHIP("lms_share", i18n("Compartilhar"), 0, 3, 10);
    CHIP("aj_message-square", i18n("Letras"), lyricsSheet, 4, 6);
    CHIP("aj_list-music", i18n("Fila"), 0, 5, 7);
    #undef CHIP

    // Titulo + controles (6 voltar, 7 play, 8 avancar, 9 coracao, 10 mais)
    float bd = pt ? 70.0f : 76.0f, pd = bd * 1.22f, gap = bd * 0.22f;
    float rowW = bd * 4 + pd + gap * 4;
    float hT = altTxt(TXT_TITULO3), hS = altTxt(TXT_BODY);
    float cyB = H - (pt ? 36.0f : 70.0f) - pd * 0.5f;
    float fy = cyB - pd * 0.5f - 24.0f - hT - hS;
    if (fy < cyP + pH + 20.0f) fy = cyP + pH + 20.0f;
    char sub1[240];
    if (n.badge[0]) snprintf(sub1, sizeof sub1, "%s · %s", n.tem ? n.cur.canal : "", n.badge);
    else snprintf(sub1, sizeof sub1, "%s", n.tem ? n.cur.canal : "");
    dTxtLim(TXT_TITULO3, n.tem ? n.cur.titulo : "", lxP, fy, lwP, c255(claro[0]), c255(claro[1]), c255(claro[2]), 255);
    dTxtLim(TXT_BODY, sub1, lxP, fy + hT, lwP, 210, 224, 220, 240);
    float bx = pt ? (W - rowW) * 0.5f : lxP + lwP - rowW;
    if (bx < lxP && !pt) bx = lxP;
    const char *ics[5] = { "lms_rewind", n.tocando ? "pl_pause-f" : "pl_play-f", "lms_forward", NULL, "aj_ellipsis" };
    int acs[5] = { 0, 1, 2, 3, 15 };
    for (int i = 0; i < 5; i++) {
      float d = (i == 1) ? pd : bd;
      int foc = (zona == ST_Z_CONTROLES && focoIdx == 6 + i);
      if (i == 3) botaoCoracao(bx + d * 0.5f, cyB, d, n.salvo, foc, ptCtrl, 3);
      else desenharBotaoCirc(bx + d * 0.5f, cyB, d, ics[i], i == 1, foc, ptCtrl, acs[i], 0);
      bx += d + gap;
    }
    return;
  }

  // --- PADRAO / VINIL / FITA no celular em retrato (mockup Phone-Now-Playing-Default) ---
  {
    float artH = fminf(W * 1.05f, H * 0.50f);
    if (skin == 3) { desenharFitaRetrato(&n, W, H); return; }
    desenharCapa((GfxRect){0, 0, W, artH}, 0.0f, n.curl, 0);
    const float *f = palAtual.fundo;
    gfx_rect((GfxRect){0, artH * 0.45f, W, artH * 0.55f + 1.0f}, 0, GFX_VEU_BAIXO, 0, 0, 0, 0,
             f[0] * 0.55f + 0.010f, f[1] * 0.55f + 0.014f, f[2] * 0.55f + 0.014f, 1.0f);
    gfx_rect((GfxRect){0, 0, W, 140.0f}, 0, GFX_VEU_TOPO, 0, 0, 0, 0, 0, 0, 0, 0.5f);
    desenharSkinSeletor(W);
    botaoVoltar(16.0f, 44.0f, abaAnterior);
    float lx = 28.0f, lw = W - 56.0f;
    float y = artH - 20.0f;
    if (n.badgeLongo[0]) { dTxtC(TXT_CAPTION, n.badgeLongo, W * 0.5f, y, lw, 225, 236, 232, 240); }
    y += 22.0f;
    float bd = fmaxf(64.0f, toqueMin() * 0.5f);
    float hT = altTxt(TXT_G30B), hA = altTxt(TXT_BODY);
    float tw = lw - bd * 2 - 24.0f;
    dTxtLim(TXT_G30B, n.tem ? n.cur.titulo : i18n("Nada tocando"), lx, y, tw, c255(claro[0]), c255(claro[1]), c255(claro[2]), 255);
    dTxtLim(TXT_BODY, n.tem ? n.cur.canal : "", lx, y + hT, tw, 210, 224, 220, 240);
    float bcy = y + (hT + hA) * 0.5f;
    desenharBotaoCirc(lx + lw - bd * 0.5f, bcy, bd, "aj_ellipsis", 0, 0, ptCtrl, 15, 0);
    botaoCoracao(lx + lw - bd * 1.5f - 12.0f, bcy, bd, n.salvo, 0, ptCtrl, 3);
    y += fmaxf(hT + hA, bd) + 18.0f;
    char lbuf[260];
    int idxL = -1;
    const char *letra = letraAtual(&n, lbuf, sizeof lbuf, &idxL);
    if (letra) {
      const char *trad = lsTraducao(n.cur.id, idxL);
      int troca = trad && ajustes_lm_trocar_trad();
      const char *lPequena = troca ? letra : trad;
      float hL = altTxt(TXT_G21B), hP = lPequena ? altTxt(TXT_CAPTION) + 2.0f : 0.0f;
      int posMs = (int)(n.pos * 1000.0) + lmstudio_lib_offset_obter(n.cur.id);
      float lwU = lsLinhaUnica(TXT_G21B, troca ? trad : letra, n.cur.id, lmletra_de(n.cur.id), idxL,
                               !troca && !ajustes_lm_romanizar(), posMs, lx, y, lw - 30);
      if (lPequena) dVerso(TXT_CAPTION, lPequena, lx, y + hL + 2.0f, lw - 30, 196, 212, 208, 215);
      alvo((GfxRect){lx, y, lwU + 30, hL + hP}, NULL, ptCtrl, 6, 0);
      y += hL + hP + 18.0f;
    }
    desenharBarraProgresso((GfxRect){lx, y + 6, lw, 8}, n.pos, n.dur, 1, 0);
    y += 26.0f;
    dTxt(TXT_CAPTION, n.tPos, lx, y, 200, 214, 210, 235);
    if (n.badge[0]) dTxtC(TXT_CAPTION, n.badge, W * 0.5f, y + altTxt(TXT_CAPTION) * 0.5f, lw * 0.5f, 200, 214, 210, 235);
    TxtLinha dl = txt_linha(TXT_CAPTION, n.tDur, 200, 214, 210, 235);
    txt_desenhar(dl, lx + lw - dl.w, y);
    float bottomY = H - 36.0f - bd * 0.5f;
    float cyC = (y + altTxt(TXT_CAPTION) + bottomY - bd * 0.5f) * 0.5f;
    float pd = bd * 1.35f;
    desenharBotaoCirc(W * 0.5f - pd * 0.5f - bd * 0.5f - 34.0f, cyC, bd, "lms_rewind", 0, 0, ptCtrl, 0, 0);
    desenharBotaoCirc(W * 0.5f, cyC, pd, n.tocando ? "pl_pause-f" : "pl_play-f", 1, 0, ptCtrl, 1, 0);
    desenharBotaoCirc(W * 0.5f + pd * 0.5f + bd * 0.5f + 34.0f, cyC, bd, "lms_forward", 0, 0, ptCtrl, 2, 0);
    desenharBotaoCirc(lx + bd * 0.5f, bottomY, bd, "aj_message-square", 0, 0, ptCtrl, 6, 0);
    desenharBotaoCirc(W * 0.5f, bottomY, bd, "aj_sliders-horizontal", 0, 0, ptCtrl, 4, 0);
    desenharBotaoCirc(lx + lw - bd * 0.5f, bottomY, bd, "aj_list-music", 0, 0, ptCtrl, 7, 0);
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
  TxtLinha tl = txt_linha(TXT_G30B, i18n("Letras"), 245, 248, 250, 255);
  txt_desenhar(tl, p.x + 28, p.y + 28);
  float fw = largPilula("aj_x", i18n("Fechar"), 50.0f);
  desenharPilulaIc((GfxRect){p.x + p.w - fw - 24, p.y + 22, fw, 50}, "aj_x", i18n("Fechar"), 0, lyricsFoco == 0, ptFecharSheet, 0, 0);

  float cy = p.y + 28 + fmaxf(tl.h, 50.0f) + 18.0f;
  char offStr[48]; snprintf(offStr, sizeof offStr, "%+.1f s", offMs / 1000.0f);
  float cx = p.x + 28, ch = 50.0f;
  float rw = largPilula("aj_languages", i18n("Romanizar"), ch);
  desenharPilulaIc((GfxRect){cx, cy, rw, ch}, "aj_languages", i18n("Romanizar"), ajustes_lm_romanizar(), lyricsFoco == 1, ptCtrl, 8, 0);
  cx += rw + 12;
  desenharPilulaIc((GfxRect){cx, cy, ch + 8, ch}, "aj_minus", NULL, 0, lyricsFoco == 2, ptCtrl, 13, 0);
  cx += ch + 20;
  float ow = largTxt(TXT_G21B, offStr) + 8.0f;
  dTxtC(TXT_G21B, offStr, cx + ow * 0.5f, cy + ch * 0.5f, 0, 228, 238, 234, 245);
  cx += ow + 12;
  desenharPilulaIc((GfxRect){cx, cy, ch + 8, ch}, "aj_plus", NULL, 0, lyricsFoco == 3, ptCtrl, 9, 0);
  cx += ch + 20;
  float sw = largPilula("lms_share", i18n("Compartilhar"), ch);
  if (cx + sw > p.x + p.w - 20) { cx = p.x + 28; cy += ch + 12; }
  desenharPilulaIc((GfxRect){cx, cy, sw, ch}, "lms_share", i18n("Compartilhar"), 0, lyricsFoco == 4, ptCtrl, 10, 0);

  float ly = cy + ch + 22.0f, lh = p.y + p.h - ly - 20.0f;
  letraLista(p.x, p.w, ly, lh);
}

// --- Fila Familiar / Descoberta (Select/Hold-to-move + D-pad footer + >=44dp) ----
static void desenharFila(float W, float H) {
  LtItem cur, seg[LM_FILA_MAX];
  int tem = lmus_atual(&cur);
  int nSeg = lmus_a_seguir(seg, LM_FILA_MAX);
  char cbuf[640];
  const float *ac = palAtual.acento;
  float claro[3]; tomClaro(0.45f, claro);

  float lx = x0();
  float panelX = modoCelular() ? lx : W * 0.44f;
  float panelW = W - panelX - (modoCelular() ? 24.0f : 56.0f);
  float panelY = modoCelular() ? 88.0f : 72.0f;
  { GfxRect ip; if (!modoCelular() && ilha_pilula_camada(&ip) && ip.x + ip.w > panelX && ip.y + ip.h + 16.0f > panelY) panelY = ip.y + ip.h + 16.0f; }
  float panelH = H - panelY - (modoCelular() ? 170.0f : 60.0f);

  if (!modoCelular()) {
    botaoVoltar(lx, 76.0f, ST_TOCANDO);
    float hT = altTxt(TXT_TITULO2), hA = altTxt(TXT_PLR_CORPO), hC = altTxt(TXT_CAPTION);
    float sz = fminf(panelX - lx - 90.0f, H - 120.0f - hT - hA - hC - 110.0f);
    if (sz > 560.0f) sz = 560.0f;
    float ay = 120.0f;
    GfxRect art = { lx + 30.0f, ay, sz, sz };
    brilhoAtras(art, 0.06f, sz * 0.12f, palAtual.brilho[0], palAtual.brilho[1], palAtual.brilho[2], 0.70f);
    { char big[640]; desenharCapa(art, 0.06f, tem ? capaGrande(capaDeItem(&cur, cbuf, sizeof cbuf), big, sizeof big) : "", 0); }
    float ty = ay + sz + 34.0f, tx = art.x, tw = panelX - tx - 50.0f;
    dTxtLim(TXT_TITULO2, tem ? cur.titulo : "", tx, ty, tw, c255(claro[0]), c255(claro[1]), c255(claro[2]), 255);
    ty += hT + 4.0f;
    dTxtLim(TXT_PLR_CORPO, tem ? cur.canal : "", tx, ty, tw, 210, 224, 220, 240);
    ty += hA + 14.0f;
    char codec[16] = "", badge[96] = ""; int bits = 0, hz = 0, kbps = 0;
    if (lmus_audio_detalhe(codec, sizeof codec, &bits, &hz, &kbps, NULL, 0)) {
      lms_badge_qualidade(codec, bits, hz, kbps, 2, 1, badge, sizeof badge);
      dTxtLim(TXT_CAPTION, badge, tx, ty, tw, 190, 206, 202, 235);
    }
    ty += hC + 24.0f;
    desenharBarraProgresso((GfxRect){tx, ty, fminf(sz, tw), 8}, lmus_pos(), lmus_dur(), 0, 0);
  }

  GfxRect card = { panelX, panelY, panelW, panelH };
  brilhoAtras(card, 0.04f, 24.0f, 0, 0, 0, 0.40f);
  gfx_cor(card, 0.04f, 0.03f, 0.07f, 0.06f, 0.62f);
  gfx_cor(card, 0.04f, 1, 1, 1, 0.035f);
  gfx_luz_canto(card, 0.04f, card.w * 0.25f, -card.h * 0.1f, card.w * 0.9f, 1, 1, 1, 0.05f);
  gfx_anel(card, 0.04f, 1.2f, 1, 1, 1, 0.12f);

  float pad = modoCelular() ? 20.0f : 40.0f;
  float hy = card.y + pad;
  TxtLinha qt = txt_linha(modoCelular() ? TXT_G30B : TXT_TITULO3, i18n("Fila"), 245, 248, 250, 255);
  float segH = 60.0f;
  float topoH = fmaxf(qt.h, segH);
  txt_desenhar(qt, card.x + pad, hy + (topoH - qt.h) * 0.5f);
  int estAuto = ajustes_lm_autoplay_estilo();
  float s0 = largTxt(TXT_G21B, i18n("Familiar")) + 52.0f, s1 = largTxt(TXT_G21B, i18n("Descoberta")) + 52.0f;
  GfxRect segR = { card.x + pad + qt.w + 28.0f, hy + (topoH - segH) * 0.5f, s0 + s1 + 12.0f, segH };
  const char *mvTxt = filaReordenando ? i18n("Concluir") : i18n("Mover");
  float mvW = largPilula("aj_arrow-up-down", mvTxt, 52.0f);
  if (segR.x + segR.w > card.x + card.w - pad - mvW - 12.0f) { segR.x = card.x + pad; segR.y = hy + qt.h + 12.0f; hy += qt.h + 12.0f; }
  gfx_cor(segR, 0.5f, 0, 0, 0, 0.30f);
  gfx_anel(segR, 0.5f, 1.0f, 1, 1, 1, 0.10f);
  const char *sN[2] = { i18n("Familiar"), i18n("Descoberta") };
  float sx = segR.x + 6.0f;
  for (int i = 0; i < 2; i++) {
    float w = i ? s1 : s0;
    GfxRect br = { sx, segR.y + 6, w, segH - 12 };
    int at = (estAuto == i), foc = (zona == ST_Z_TOPO && cursorTopo == i);
    if (at) gfx_cor(br, 0.5f, ac[0], ac[1], ac[2], 0.97f);
    else if (foc) gfx_cor(br, 0.5f, 1, 1, 1, 0.20f);
    if (foc) gfx_anel_fora(br, 0.5f, 3.0f, 3.0f, 1, 1, 1, 0.98f);
    dTxtC(TXT_G21B, sN[i], br.x + br.w * 0.5f, br.y + br.h * 0.5f, 0, at ? 8 : 220, at ? 22 : 232, at ? 18 : 228, 255);
    alvo(br, NULL, ptAutoplay, i, 0);
    sx += w;
  }
  desenharPilulaIc((GfxRect){card.x + card.w - pad - mvW, segR.y + (segH - 52) * 0.5f, mvW, 52}, "aj_arrow-up-down", mvTxt,
                   filaReordenando, zona == ST_Z_TOPO && cursorTopo == 2, ptCtrl, 14, 0);
  hy += topoH + 22.0f;

  // AutoPlay
  float h1 = altTxt(TXT_G26B), h2 = altTxt(TXT_CAPTION);
  gfx_icone((GfxRect){card.x + pad + 4, hy + (h1 + h2 - 40) * 0.5f, 48, 40}, "lms_infinity", ac[0], ac[1], ac[2], 1.0f);
  dTxtLim(TXT_G26B, i18n("Reprodução automática"), card.x + pad + 76, hy, card.w - pad * 2 - 80, 245, 248, 250, 255);
  char autoDesl[160];
  snprintf(autoDesl, sizeof autoDesl, "%s · %s", i18n("Reprodução automática"), i18n("Desligado"));
  dTxtLim(TXT_CAPTION, !ajustes_lm_radio_fim() ? autoDesl
          : estAuto == 1 ? i18n("Descoberta: 70% novos artistas") : i18n("Familiar: músicas que você já ama"),
          card.x + pad + 76, hy + h1, card.w - pad * 2 - 80, 185, 202, 198, 235);
  hy += h1 + h2 + 18.0f;

  if (zona == ST_Z_CONTEUDO && nSeg > 0) {
    if (focoIdx < 0) focoIdx = 0;
    if (focoIdx >= nSeg) focoIdx = nSeg - 1;
  }

  float baseH = fmaxf(70.0f, toqueMin() * 0.6f);
  float listY = hy, listH = card.y + card.h - pad - baseH - 18.0f - listY;
  float rowH = fmaxf(fmaxf(92.0f, altTxt(TXT_G21B) + h2 + 30.0f), toqueMin() + 10.0f);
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

  gfx_recorte(card.x + 8, listY - 6, card.w - 16, listH + 12);
  float mvB = fmaxf(48.0f, toqueMin() * 0.5f);
  float hT = altTxt(TXT_G21B);
  for (int i = 0; i < nSeg; i++) {
    float ry = listY + i * rowH - filaScroll;
    if (ry + rowH < listY || ry > listY + listH) continue;
    GfxRect rr = { card.x + pad * 0.6f, ry, card.w - pad * 1.2f, rowH - 10.0f };
    int foc = (zona == ST_Z_CONTEUDO && focoIdx == i);
    if (foc) {
      gfx_cor(rr, 0.16f, 1, 1, 1, filaReordenando ? 0.18f : 0.11f);
      gfx_anel_fora(rr, 0.16f, 3.0f, 3.0f, filaReordenando ? ac[0] : 1, filaReordenando ? ac[1] : 1, filaReordenando ? ac[2] : 1, 0.98f);
    }
    float ad = rr.h - 18.0f;
    desenharCapa((GfxRect){rr.x + 12, rr.y + 9, ad, ad}, 0.14f, capaDeItem(&seg[i], cbuf, sizeof cbuf), 0);
    float tx = rr.x + ad + 34, txtW = rr.w - ad - 34 - (filaReordenando ? mvB * 2 + 40 : (foc ? 320 : 80));
    float ty = rr.y + (rr.h - hT - h2) * 0.5f;
    dTxtLim(TXT_G21B, seg[i].titulo, tx, ty, txtW, 245, 248, 250, 255);
    dTxtLim(TXT_CAPTION, seg[i].canal, tx, ty + hT, txtW, 170, 188, 182, 230);
    if (filaReordenando) {
      GfxRect upR = { rr.x + rr.w - mvB * 2 - 22, rr.y + (rr.h - mvB) * 0.5f, mvB, mvB };
      GfxRect dnR = { rr.x + rr.w - mvB - 12,     rr.y + (rr.h - mvB) * 0.5f, mvB, mvB };
      desenharBotaoCirc(upR.x + mvB * 0.5f, upR.y + mvB * 0.5f, mvB, "aj_arrow-up", 0, 0, NULL, 0, 0);
      desenharBotaoCirc(dnR.x + mvB * 0.5f, dnR.y + mvB * 0.5f, mvB, "aj_arrow-down", 0, 0, NULL, 0, 0);
      ponteiro_alvo_faixa(upR.x, upR.y, upR.w, upR.h, listY, listY + listH, NULL, ptFilaMover, i, -1);
      ponteiro_alvo_faixa(dnR.x, dnR.y, dnR.w, dnR.h, listY, listY + listH, NULL, ptFilaMover, i, 1);
    } else {
      float hx = rr.x + rr.w - 50.0f;
      gfx_icone((GfxRect){hx, rr.y + (rr.h - 32) * 0.5f, 32, 32}, "aj_menu", 1, 1, 1, foc ? 0.75f : 0.40f);
      if (foc && !modoCelular()) {
        char dica[96]; snprintf(dica, sizeof dica, "OK · %s", i18n("Mover"));
        TxtLinha dl = txt_linha(TXT_CAPTION, dica, 200, 214, 210, 230);
        txt_desenhar(dl, hx - 24 - dl.w, rr.y + (rr.h - dl.h) * 0.5f);
      }
      ponteiro_alvo_faixa(rr.x, rr.y, rr.w, rr.h, listY, listY + listH, NULL, ptFilaIr, i, 0);
      ponteiro_alvo_segurar(ptFilaSegurar);
    }
  }
  gfx_sem_recorte();

  // Rodape (zona ST_Z_BASE: 0=Aleatorio, 1=Repetir, 2=AutoPlay) num grupo segmentado.
  float by = card.y + card.h - pad - baseH;
  float segW = baseH * 1.30f;
  GfxRect grp = { card.x + pad, by, segW * 3, baseH };
  gfx_cor(grp, 0.5f, 0, 0, 0, 0.30f);
  gfx_anel(grp, 0.5f, 1.0f, 1, 1, 1, 0.10f);
  const char *bi[3] = { "aj_shuffle", lmus_repeticao() == LM_REP_UMA ? "aj_repeat-1" : "aj_repeat", "lms_infinity" };
  // Repetir e Reproducao automatica sao independentes (Studio 2): o infinito
  // liga/desliga a reproducao automatica; o estilo fica no seletor de cima.
  int bat[3] = { lmus_aleatorio(), lmus_repeticao() != LM_REP_NAO, ajustes_lm_radio_fim() };
  for (int i = 0; i < 3; i++) {
    GfxRect br = { grp.x + i * segW, grp.y, segW, baseH };
    int foc = (zona == ST_Z_BASE && filaBaseFoco == i);
    if (bat[i]) gfx_cor(br, 0.5f, ac[0], ac[1], ac[2], 0.96f);
    else if (foc) gfx_cor(br, 0.5f, 1, 1, 1, 0.20f);
    if (foc) gfx_anel_fora(br, 0.5f, 3.0f, 3.0f, 1, 1, 1, 0.98f);
    float is = baseH * 0.44f;
    gfx_icone((GfxRect){br.x + (segW - is) * 0.5f, br.y + (baseH - is) * 0.5f, is, is}, bi[i],
              bat[i] ? 0.04f : claro[0], bat[i] ? 0.09f : claro[1], bat[i] ? 0.08f : claro[2], 1.0f);
    if (i == 0) alvo(br, NULL, ptCtrl, 11, 0);
    else if (i == 1) alvo(br, NULL, ptCtrl, 12, 0);
    else alvo(br, NULL, ptCtrl, 16, 0);
  }
  dTxtLim(TXT_CAPTION, !ajustes_lm_radio_fim() ? autoDesl
          : estAuto == 1 ? i18n("Descoberta: 70% novos artistas") : i18n("Familiar: músicas que você já ama"),
          grp.x + grp.w + 24, by + (baseH - altTxt(TXT_CAPTION)) * 0.5f, card.x + card.w - pad - grp.x - grp.w - 24, 190, 206, 202, 235);
}

// --- Modais ----------------------------------------------------------------------
static void ptSrvCampo(int c, int b) {
  (void)b;
  srvCampoEdit = c;
  if (c == 0) teclado_abrir_com(i18n("Endereço do servidor (http://...)"), "", (int)sizeof srvUrlBuf - 1, TECLADO_ALFA_URL, srvUrlBuf);
  else if (c == 1) { teclado_abrir_com(i18n("Usuário"), "", (int)sizeof srvUserBuf - 1, TECLADO_ALFA_SENHA, srvUserBuf); teclado_aceitar_utf8(1); }
  else if (c == 2) {
    teclado_abrir_com(i18n("Senha"), "", (int)sizeof srvPassBuf - 1, TECLADO_ALFA_SENHA, srvPassBuf);
    teclado_tipo(TECLADO_TIPO_SENHA); teclado_mascarar(1); teclado_aceitar_utf8(1);
  }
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
  dTxtLim(TXT_CAPTION, "Navidrome · Subsonic API 1.16.1", m.x + 28, m.y + 66, m.w - 56, 175, 195, 188, 225);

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
  dVerso(TXT_TITULO2, frase, m.x + 28, m.y + 84, m.w - 56, 252, 255, 254, 255);
  dTxtLim(TXT_BODY, tem ? cur.titulo : "", m.x + 28, m.y + 196, m.w - 56, 235, 245, 242, 245);
  dTxtLim(TXT_CAPTION, tem ? cur.canal : "", m.x + 28, m.y + 224, m.w - 56, 195, 212, 208, 225);
  desenharPilula((GfxRect){m.x + m.w - 148, m.y + m.h - 62, 120, 40}, i18n("Fechar"), 1, 1, ptFecharSheet, 0, 0);
}

// --- Menu "..." do Tocando agora (Studio 2) -------------------------------------------
// O Equalizador vem primeiro, com a predefinicao atual na linha; Repetir e
// Reproducao automatica sao duas linhas separadas (uma nao mexe na outra).
// Estilo do player anda pelos 4 visuais e depois pelas 4 maquinas do Hardware.
// "Tocar de" so aparece com addons de musica e numa musica que eles podem ter.
#define MAIS_N 9
#include "lmstudio_tocarde.inc"
static int maisLinhas(int *id) {
  static const int L[MAIS_N] = { 0, 1, 2, 3, 8, 4, 5, 6, 7 };
  LtItem cur;
  int com = lmus_atual(&cur) && dePode(&cur), n = 0, v[MAIS_N];
  for (int i = 0; i < MAIS_N; i++) if (L[i] != 8 || com) v[n++] = L[i];
  if (id) memcpy(id, v, sizeof *v * (size_t)n);
  return n;
}
// Tela baixa (telefone deitado): o menu vira duas colunas de 4 linhas.
static int mais2Colunas(void) { return 22.0f * 2.0f + fmaxf(70.0f, toqueMin() + 8.0f) * maisLinhas(NULL) > ST_H - 40.0f; }
static void estiloProx(void) {
  int s = ajustes_lm_skin();
  if (s < 4) { ptSkin(s + 1, 0); if (s + 1 == 4) ajustes_lm_definir_maquina(0); }
  else if (ajustes_lm_maquina() < 3) ajustes_lm_definir_maquina(ajustes_lm_maquina() + 1);
  else ptSkin(0, 0);
}
static void ptMais(int i, int b) {
  int id[MAIS_N], n = maisLinhas(id);
  (void)b;
  if (i < 0 || i >= n) return;
  maisFoco = i;
  switch (id[i]) {
    case 0: maisModal = 0; eqtela_abrir(); break;
    case 1: lmus_repetir_ciclar(); break;
    case 2: ajustes_lm_definir_radio_fim(!ajustes_lm_radio_fim()); break;
    case 3: estiloProx(); break;
    case 4: maisModal = 0; caminhoAbrir(); break;
    case 5: lmus_aleatorio_alternar(); break;
    case 6: maisModal = 0; irParaAba(ST_FILA); break;
    case 8: maisModal = 0; deAbrir(); break;
    default: maisModal = 0; shareModal = 1; break;
  }
}

static void desenharMaisModal(float W, float H) {
  ponteiro_camada();
  ponteiro_alvo(0, 0, W, H, NULL, ptFecharSheet, 0, 0);
  gfx_cor((GfxRect){0, 0, W, H}, 0, 0, 0, 0, 0.56f);
  const float *ac = palAtual.acento;
  const SomEq *eq = som_eq();
  int rep = lmus_repeticao();
  static const char *const SKN[4] = { "Padrão", "Vinil", "Pôster", "Fita" };
  int skin = ajustes_lm_skin();
  const char *estilo = skin == 4 ? hwNomeMaquina(ajustes_lm_maquina()) : i18n(SKN[skin >= 0 && skin < 4 ? skin : 0]);
  const char *ics[MAIS_N] = { "aj_sliders-horizontal", rep == LM_REP_UMA ? "aj_repeat-1" : "aj_repeat", "lms_infinity",
                              "aj_disc-3", "aj_audio-lines", "aj_shuffle", "aj_list-music", "lms_share", "aj_puzzle" };
  const char *rot[MAIS_N] = { i18n("Equalizador"),
                              rep == LM_REP_TUDO ? i18n("Repetir tudo") : rep == LM_REP_UMA ? i18n("Repetir uma") : i18n("Repetir desligado"),
                              i18n("Reprodução automática"), i18n("Estilo do player"), i18n("Caminho do áudio"),
                              i18n("Aleatório"), i18n("Fila"), i18n("Compartilhar"), i18n("Tocar de") };
  char de[80] = "";
  if (!strcmp(lmus_fonte(), LMA_YT)) snprintf(de, sizeof de, "YouTube Music");
  else if (lmus_fonte()[0]) lmaddon_nome_de(lmus_fonte(), de, sizeof de);
  const char *val[MAIS_N] = { eq && eq->ligado ? i18n(someq_preset_nome(eq->preset)) : i18n("Desligado"), NULL,
                              ajustes_lm_radio_fim() ? i18n("Ligado") : i18n("Desligado"), estilo,
                              lmcaminho_veredito()[0] ? lmcaminho_veredito() : NULL,
                              lmus_aleatorio() ? i18n("Ligado") : i18n("Desligado"), NULL, NULL, de[0] ? de : NULL };
  int ativo[MAIS_N] = { 0, rep != LM_REP_NAO, ajustes_lm_radio_fim(), 0, 0, lmus_aleatorio(), 0, 0, 0 };
  int lin[MAIS_N], nLin = maisLinhas(lin);
  float rowH = fmaxf(70.0f, toqueMin() + 8.0f), pad = 22.0f;
  // Tela baixa (telefone deitado): duas colunas.
  int cols = mais2Colunas() ? 2 : 1, porCol = (nLin + cols - 1) / cols;
  float mw = modoCelular() ? W - 32.0f : fminf(640.0f, W * 0.42f);
  float mh = pad * 2.0f + rowH * porCol;
  GfxRect m = { (W - mw) * 0.5f, (H - mh) * 0.5f, mw, mh };
  if (!modoCelular()) { m.x = W - mw - 56.0f; m.y = fmaxf(90.0f, H - mh - 140.0f); }
  float colW = (m.w - 20.0f) / cols;
  ponteiro_alvo(m.x, m.y, m.w, m.h, NULL, NULL, 0, 0);
  brilhoAtras(m, 0.06f, 24.0f, 0, 0, 0, 0.45f);
  gfx_cor(m, 0.06f, 0.05f, 0.09f, 0.08f, 0.97f);
  gfx_anel(m, 0.06f, 1.2f, 1, 1, 1, 0.16f);
  if (maisFoco < 0) maisFoco = 0;
  if (maisFoco >= nLin) maisFoco = nLin - 1;
  for (int i = 0; i < nLin; i++) {
    int q = lin[i];
    GfxRect r = { m.x + 10.0f + (i / porCol) * colW, m.y + pad + (i % porCol) * rowH, colW, rowH - 6.0f };
    int foc = (maisFoco == i);
    if (foc) { gfx_cor(r, 0.22f, 1, 1, 1, 0.12f); gfx_anel_fora(r, 0.22f, 2.0f, 2.5f, 1, 1, 1, 0.96f); }
    float is = fminf(34.0f, r.h * 0.5f);
    gfx_icone((GfxRect){r.x + 18.0f, r.y + (r.h - is) * 0.5f, is, is}, ics[q],
              ativo[q] ? ac[0] : 0.90f, ativo[q] ? ac[1] : 0.93f, ativo[q] ? ac[2] : 0.92f, 1.0f);
    float tx = r.x + 18.0f + is + 18.0f, vw = 0.0f;
    if (val[q]) {
      TxtLinha vl = txt_linha_corta_cru(TXT_BODY, val[q], c255(ac[0]), c255(ac[1]), c255(ac[2]), 255, r.w * 0.40f);
      vw = (float)vl.w;
      txt_desenhar(vl, r.x + r.w - 20.0f - vl.w, r.y + (r.h - vl.h) * 0.5f);
    }
    TxtLinha tl = txt_linha_corta(TXT_G21B, rot[q], 245, 248, 250, 255, r.x + r.w - 40.0f - vw - tx);
    txt_desenhar(tl, tx, r.y + (r.h - tl.h) * 0.5f);
    alvo(r, NULL, ptMais, i, 0);
  }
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
// A volta dos Ajustes abertos pela engrenagem desta aba: a aba volta como estava
// (aba, foco, rolagem), sem o recomeco de _abrir (app.c, voltarDosAjustes).
void lmstudio_ui_retomar(void) { sair = 0; pediuRelogio = 0; }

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
  lyricsSheet = 0; shareModal = 0; srvModal = 0; contaModal = 0; maisModal = 0; lmcaminho_fechar(); deModal = 0; buscaAtiva = 0;
  if (lmilha_pediu_tocando()) irParaAba(ST_TOCANDO);   // it came from the song beside the clock
}

int lmstudio_ui_quer_sair(void) { int r = sair; sair = 0; return r; }
int lmstudio_ui_pediu_relogio(void) { int r = pediuRelogio; pediuRelogio = 0; return r; }

void lmstudio_ui_atualizar(float dt, Uint32 agora) {
  LtItem cur;
  int tem = lmus_atual(&cur);
  if (eqtela_aberta()) return;
  // O teclado fecha DENTRO de teclado_evento quando a pessoa aperta Concluir (ou
  // Voltar): o resultado se le com ele ja fechado, como nas outras telas.
  if (teclado_aberto()) teclado_atualizar(dt, agora);
  if ((buscando || srvCampoEdit >= 0) && !teclado_aberto()) {
    if (teclado_resultado() == TECLADO_PRONTO) {
      const char *t = teclado_texto();
      if (srvCampoEdit == 0) teclado_texto_aparado(srvUrlBuf, sizeof srvUrlBuf);
      else if (srvCampoEdit == 1) teclado_texto_aparado(srvUserBuf, sizeof srvUserBuf);
      else if (srvCampoEdit == 2) snprintf(srvPassBuf, sizeof srvPassBuf, "%s", t);
      else if (buscando && t[0]) {
        snprintf(buscaTxt, sizeof buscaTxt, "%s", t);
        buscaComecar(1);
      }
      teclado_esquecer();
    }
    srvCampoEdit = -1; buscando = 0;
  }
  if (teclado_aberto()) return;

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

  hwPasso(dt, lmus_estado() == LM_TOCANDO);
  if (aba == ST_TOCANDO && ajustes_lm_skin() == 4) hwSomTalvezPreparar();
  if (lmcaminho_aberto()) { caminhoCores(); lmcaminho_atualizar(dt, agora); }
  lmus_salvar_passo();
  if (tem) {
    atualizarPaleta(&cur);
    lmletra_pedir(cur.id, cur.titulo, cur.canal, (double)cur.duracao);
    if (ajustes_lm_traduzir()) lmletra_traduzir_pedir(cur.id, lsIdiomaApp());
  }
  if (animRed()) {
    vinilSlide = 1.0f;
    bracoT = (lmus_estado() == LM_TOCANDO) ? 1.0f : 0.0f;
    fitaImpulso = 0.0f;
  } else {
    // Fita: os carreteis giram tocando e acompanham o "arrastar" (seek).
    { float g = fitaImpulso * fminf(1.0f, dt * 7.0f);
      fitaAng += g; fitaImpulso -= g;
      if (fabsf(fitaImpulso) < 0.002f) fitaImpulso = 0.0f; }
    // 50 voltas: 1,18 x e 0,92 x tambem fecham voltas inteiras (sem salto).
    if (lmus_estado() == LM_TOCANDO) { fitaAng += dt * 1.5f; if (fitaAng > 314.15927f) fitaAng -= 314.15927f; }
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
  if (lmcaminho_aberto()) { lmcaminho_evento(e); return; }

  if (e->type == SDL_MOUSEWHEEL) {
    float d = -e->wheel.y * 90.0f / lmEsc();
    if (lyricsSheet || (aba == ST_TOCANDO && hwGaveta == 2)) { letraScroll += d; if (letraScroll < 0.0f) letraScroll = 0.0f; letraManualAte = SDL_GetTicks() + 5000u; }
    else if (aba == ST_TOCANDO && hwGaveta == 1) { hwGavScroll += d; if (hwGavScroll < 0.0f) hwGavScroll = 0.0f; }
    else if (aba == ST_BIBLIOTECA || aba == ST_SERVIDOR) { libScroll += d; if (libScroll < 0.0f) libScroll = 0.0f; }
    else if (aba == ST_FILA) { filaScroll += d; if (filaScroll < 0.0f) filaScroll = 0.0f; }
    else if (aba == ST_INICIO && buscaAtiva) { buscaScroll += d; if (buscaScroll < 0.0f) buscaScroll = 0.0f; }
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

  if (k == SDLK_PAUSE || k == SDLK_AUDIOPLAY) { lmus_alternar_pausa(); return; }
  if (k == SDLK_AUDIOSTOP) { lmus_parar(); return; }

  if (nv_tecla_voltar(e)) {
    if (shareModal) { shareModal = 0; return; }
    if (deModal) { deModal = 0; return; }
    if (maisModal) { maisModal = 0; return; }
    if (srvModal) { srvModal = 0; return; }
    if (contaModal) { contaModal = 0; return; }
    if (aba == ST_TOCANDO && hwGaveta) { hwGaveta = 0; return; }
    if (lyricsSheet) { lyricsSheet = 0; return; }
    if (buscaAtiva) { buscaVoltar(); return; }
    if (aba == ST_FILA) { if (filaReordenando) filaReordenando = 0; else irParaAba(ST_TOCANDO); return; }
    if (aba == ST_TOCANDO) { irParaAba(abaAnterior); return; }
    if (aba != ST_INICIO) { irParaAba(ST_INICIO); return; }
    sair = 1;
    return;
  }

  if (shareModal) { if (k == SDLK_RETURN || k == SDLK_KP_ENTER) shareModal = 0; return; }
  if (deModal) { deTecla(k); return; }
  if (maisModal) {
    if (k == SDLK_UP && maisFoco > 0) maisFoco--;
    else if (k == SDLK_DOWN && maisFoco < maisLinhas(NULL) - 1) maisFoco++;
    else if (k == SDLK_RIGHT && maisFoco + (maisLinhas(NULL) + 1) / 2 < maisLinhas(NULL) && mais2Colunas()) maisFoco += (maisLinhas(NULL) + 1) / 2;
    else if (k == SDLK_LEFT && maisFoco >= (maisLinhas(NULL) + 1) / 2 && mais2Colunas()) maisFoco -= (maisLinhas(NULL) + 1) / 2;
    else if (k == SDLK_LEFT) maisModal = 0;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) ptMais(maisFoco, 0);
    return;
  }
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
  if (aba == ST_TOCANDO && hwGaveta) { hwNavGaveta(k); return; }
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
      else if (k == SDLK_RIGHT && cursorTopo < 4) cursorTopo++;
      else if (k == SDLK_DOWN) { zona = ST_Z_CONTROLES; focoIdx = (ajustes_lm_skin() == 2) ? 7 : 1; }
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
    // 0-3 abas, 4 pilula "tocando" (quando desenhada), 5 busca, 6 ajustes, 7 perfil
    if (k == SDLK_LEFT && cursorTopo > 0) { cursorTopo--; if (cursorTopo == 4 && !topoNowPill) cursorTopo = 3; }
    else if (k == SDLK_RIGHT && cursorTopo < 7) { cursorTopo++; if (cursorTopo == 4 && !topoNowPill) cursorTopo = 5; }
    else if (k == SDLK_DOWN) {
      zona = (aba == ST_BIBLIOTECA || aba == ST_SERVIDOR) ? ST_Z_FILTROS : ST_Z_CONTEUDO;
      focoIdx = 0; focoMudou = 1;
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (cursorTopo < 4) irParaAba(cursorTopo);
      else if (cursorTopo == 4) irParaAba(ST_TOCANDO);
      else if (cursorTopo == 5) ptBuscar(0, 0);
      else if (cursorTopo == 6) ptAjustes(0, 0);
      else if (cursorTopo == 7) ptConta(0, 0);
    }
    return;
  }

  // Tocando agora (incluindo D-pad seek na barra de progresso ST_Z_BARRA!)
  if (aba == ST_TOCANDO) {
    int skin = ajustes_lm_skin();
    if (skin == 4) { hwNavTeclas(k); return; }   // Hardware: a grade das 8 teclas (lmstudio_hw.inc)
    if (zona == ST_Z_BARRA) {
      // Na Fita, e como girar o carretel com a mao: os rolos acompanham.
      if (k == SDLK_LEFT) ptFita(-1, 0);
      else if (k == SDLK_RIGHT) ptFita(1, 0);
      else if (k == SDLK_UP) { zona = ST_Z_CONTROLES; }
      else if (k == SDLK_DOWN) { zona = ST_Z_CONTROLES; }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) ptCtrl(1, 0);
      return;
    }
    int maxBtn = (skin == 2) ? 10 : (skin == 1 ? 8 : 7);
    if (k == SDLK_UP) { zona = ST_Z_TOPO; cursorTopo = skin; }
    else if (k == SDLK_DOWN) { zona = ST_Z_BARRA; }
    else if (k == SDLK_LEFT && focoIdx > 0) focoIdx--;
    else if (k == SDLK_RIGHT && focoIdx < maxBtn) focoIdx++;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (skin == 2) {
        static const int M[11] = { 8, 13, 9, 10, 6, 7, 0, 1, 2, 3, 15 };
        ptCtrl(M[focoIdx <= 10 ? focoIdx : 5], 0);
      } else if (skin == 1) {
        static const int M[9] = { 0, 1, 2, 3, 15, 5, 6, 4, 7 };
        ptCtrl(M[focoIdx <= 8 ? focoIdx : 1], 0);
      } else {
        static const int M[8] = { 0, 1, 2, 3, 15, 6, 4, 7 };
        ptCtrl(M[focoIdx <= 7 ? focoIdx : 1], 0);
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
        else ptCtrl(16, 0);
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
    else if (k == SDLK_RIGHT && focoIdx < 13) focoIdx++;
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (focoIdx < 8) ptMood(focoIdx, 0);
      else ptTocarHome(focoIdx - 8, 0);
    }
    return;
  }

  // Item 14: navegacao e OK nos Resultados de Busca (nunca cai na Home!)
  if (buscaAtiva) { buscaTecla(k); return; }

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

static void desenharJanelas(float W, float H) {
  if (lyricsSheet) desenharLyricsSheet(W, H);
  if (srvModal) desenharSrvModal(W, H);
  if (maisModal) desenharMaisModal(W, H);
  if (deModal) desenharTocarDe(W, H);
  if (shareModal) desenharShareModal(W, H);
  if (contaModal) desenharContaModal(W, H);
}

void lmstudio_ui_desenhar(Uint32 agora) {
  if (lmcaminho_aberto()) { lmcaminho_desenhar(agora); return; }   // it covers the screen
  float esc = lmEsc(), escAnt = gfx_escala();
  gfx_escala_sair(esc);
  float W = ST_W, H = ST_H;

  ponteiro_rolagem(stRolar);

  int usaBlur = (aba == ST_TOCANDO || aba == ST_FILA) ? 1 : 0;
  if (aba == ST_TOCANDO && ajustes_lm_skin() == 2 && !retrato()) usaBlur = 2;
  if (aba == ST_TOCANDO && ajustes_lm_skin() >= 3) usaBlur = 0;   // Fita / Hardware: fundo liso tingido pela capa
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

  desenharJanelas(W, H);

  if (eqtela_aberta()) eqtela_desenhar(agora);
  if (teclado_aberto()) teclado_desenhar(agora);
  gfx_escala_sair(escAnt);
}

// --- Por cima de outro desenho (lmstudio_ui.h) -----------------------------------------
static int sobreQual, sobreFila;
void lmstudio_ui_sobre_abrir(int q) {
  sobreQual = q; sobreFila = 0;
  lyricsSheet = 0; shareModal = 0; srvModal = 0; contaModal = 0; maisModal = 0; lmcaminho_fechar(); deModal = 0; buscaAtiva = 0;
  abaAnterior = ST_INICIO;
  if (q == LMS_S_TOCANDO) { aba = ST_INICIO; irParaAba(ST_TOCANDO); return; }
  aba = ST_INICIO; zona = ST_Z_CONTEUDO;
  if (q == LMS_S_CAMINHO) caminhoAbrir();
  else if (q == LMS_S_TOCAR_DE) deAbrir();
  else if (q == LMS_S_CARTAO) shareModal = 1;
  else if (q == LMS_S_SERVIDOR) ptSrvModal(0, 0);
  else if (q == LMS_S_CONTA) ptConta(0, 0);
}
int lmstudio_ui_sobre(void) {
  if (!sobreQual || teclado_aberto() || srvCampoEdit >= 0) return sobreQual;
  if (sobreQual == LMS_S_TOCANDO) {
    if (aba == ST_TOCANDO && ajustes_lm_skin() >= 2) return sobreQual;
    sobreFila = aba == ST_FILA;
  } else if (srvModal || deModal || lmcaminho_aberto() || shareModal || contaModal) return sobreQual;
  sobreQual = LMS_S_NADA; aba = ST_INICIO;
  return sobreQual;
}
int lmstudio_ui_sobre_quis_fila(void) { int r = sobreFila; sobreFila = 0; return r; }
int lmstudio_ui_da_para_tocar_de(void) { LtItem cur; return lmus_atual(&cur) && dePode(&cur); }
void lmstudio_ui_sobre_desenhar(Uint32 agora) {
  float ant;
  if (sobreQual == LMS_S_TOCANDO || lmcaminho_aberto()) { lmstudio_ui_desenhar(agora); return; }
  ant = gfx_escala();
  gfx_escala_sair(lmEsc());
  ponteiro_rolagem(stRolar);
  desenharJanelas(ST_W, ST_H);
  if (teclado_aberto()) teclado_desenhar(agora);
  gfx_escala_sair(ant);
}
void lmstudio_ui_som_tecla(int i) { if (ajustes_lm_skin() == 4 || ajustes_lm_design() == 2) hwSomTecla(i, 1); }
