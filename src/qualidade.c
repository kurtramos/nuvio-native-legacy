// See qualidade.h.
#include "qualidade.h"
#include "qualsel.h"
#include "addons.h"
#include "ajustes.h"
#include "anim.h"
#include "badges.h"
#include "dados.h"
#include "debrid.h"
#define NV_ESCALA_TELA_ATIVA
#include "escala.h"
#include "idioma.h"
#include "layout.h"
#include "nv_tokens.h"
#include "okgesto.h"
#include "perfis.h"
#include "ponteiro.h"
#include "streams.h"
#include "text.h"
#include "vaitocar.h"
#include "detail_troca.inc"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// ------------------------------------------------------------------- facts

static unsigned seloDaFonte(const Stream *s) {
  static const struct { const char *b; int q; } T[] = {
    { "v-dv", QS_DV }, { "a-atmos-dv", QS_DV }, { "a-truehd-dv", QS_DV }, { "a-dd-dv", QS_DV },
    { "v-hdr10plus", QS_HDR10P }, { "v-hdr10", QS_HDR10 }, { "v-hlg", QS_HLG }, { "v-hdr", QS_HDR },
    { "a-atmos", QS_ATMOS }, { "a-atmos-dv", QS_ATMOS }, { "a-truehd", QS_TRUEHD }, { "a-truehd-dv", QS_TRUEHD },
    { "a-dtsx", QS_DTSX }, { "a-dtshdma", QS_DTSHD }, { "a-dtshd", QS_DTSHD }, { "a-dts", QS_DTS },
    { "a-ddp", QS_DDP }, { "a-dd", QS_DD }, { "c-71", QS_71 }, { "c-51", QS_51 },
  };
  const uint64_t b = s->badges;
  unsigned m = 0;
  for (size_t i = 0; i < sizeof T / sizeof T[0]; i++) if (b & badges_bit(T[i].b)) m |= QS_BIT(T[i].q);
  if (s->dolbyVision > 0) m |= QS_BIT(QS_DV);
  if (s->dolbyAtmos > 0) m |= QS_BIT(QS_ATMOS);
  if (b & badges_bit("a-dd-dv")) m |= QS_BIT(QS_DD);   // "DD" or "DD+": the picture says Dolby Digital
  if (s->altura >= 4000 || stream_texto_tem(s, "4320p")) m |= QS_BIT(QS_8K);
  else if (s->altura >= 2000 || (b & badges_bit("r-4k"))) m |= QS_BIT(QS_4K);
  else if (s->altura >= 1000 || (b & badges_bit("r-1080"))) m |= QS_BIT(QS_1080);
  else if (s->altura >= 700 || (b & badges_bit("r-720"))) m |= QS_BIT(QS_720);
  else if (s->altura > 0) m |= QS_BIT(QS_SD);
  return m;
}
static void tvLer(QsTv *t) {
  static int alt = -1;
  memset(t, -1, sizeof *t);
  stream_capacidades(&t->hdr, &t->dv, NULL, NULL);
  stream_audio_capacidades(&t->truehd, &t->dts, &t->dtshd, &t->eac3, &t->ac3);
  if (alt < 0) {
    // The size VIDEO reaches: a 4K TV may give apps a 1080p screen only (TCL, NuvioActivity.kt).
    const char *e = getenv("NUVIO_VIDEO_SIZE");
    if (!e || !e[0]) e = getenv("NUVIO_PANEL_SIZE");
    int w = 0, h = 0;
    alt = e && sscanf(e, "%dx%d", &w, &h) == 2 && w > 0 && h > 0 ? (w < h ? w : h) : 0;
  }
  t->altura = alt;
}

typedef struct {
  int estado, idx, total;
  unsigned fonte, acesos, apagados;
  char detalhe[96];        // "Remux · 24.6 GB · Opens fast"
  char resumo[160];        // the panel's second line
  int respondidos, addons;
} Qual;
static Qual Q;
static QsTv tv;
static char alvoDe[96], imdbDe[24];
static int ehSerieQ, tinhaBusca;   // tinhaBusca: 1 = being searched, 2 = answered
static Uint32 desdeQ, olhouEm, trocouEm;
// The slow reading of the whole list, a few rows a frame.
static struct { int i, n, idx, pronta; unsigned fora, todas, tocam; int dec, sem; unsigned rev, lista; } V;

static int casaAlvo(const char *id) { return stream_alvo_atendido(id, 0); }

static void juntar(char *d, size_t n, const char *s) {
  size_t k = strlen(d);
  if (s && s[0] && k < n) snprintf(d + k, n - k, "%s%s", k ? " \xc2\xb7 " : "", s);
}
static void contar(const Stream *s, char *d, size_t n, int abre, int prov) {
  VaiTocar vt;
  memset(&vt, 0, sizeof vt);
  vt_descrever(s, &vt);
  d[0] = 0;
  juntar(d, n, vt.tipo); juntar(d, n, vt.tamanho);
  if (abre && vt.cache) juntar(d, n, i18n("Abre rápido"));
  if (prov) juntar(d, n, vt.provedor);
}

// --- what the Home screen remembers
static QmLista mem;
static int memPerfil = -1;
static int hoje(void) { return (int)(time(NULL) / 86400); }
static void memNome(char *d, size_t n) { snprintf(d, n, "qualidade-p%d.txt", memPerfil > 0 ? memPerfil : 1); }
static void memCerta(void) {
  char nome[40], *t;
  int p = perfis_ativo();
  if (p == memPerfil) return;
  memPerfil = p; memNome(nome, sizeof nome);
  t = dados_ler(nome);
  qm_ler(&mem, t, hoje());
  free(t);
}
static void lembrar(void) {
  char nome[40], *t;
  memCerta();
  if (!qm_guardar(&mem, imdbDe, Q.acesos, Q.apagados, hoje())) return;
  if (!(t = malloc(QM_MAX * 56))) return;
  qm_escrever(&mem, t, QM_MAX * 56);
  memNome(nome, sizeof nome);
  dados_gravar_leve(nome, t);
  free(t);
}

static void painelMontar(void);
static int pAberto;

static void separar(void) {
  unsigned a = Q.acesos, f = Q.apagados;
  qs_separar(Q.fonte, V.pronta ? V.fora : 0, V.pronta ? V.todas : 0, &tv, &Q.acesos, &Q.apagados);
  if (a != Q.acesos || f != Q.apagados) trocouEm = SDL_GetTicks();
}
static void varrer(void) {
  int fim;
  if (Q.estado != QE_ACHOU && Q.estado != QE_ULTIMA && Q.estado != QE_SEM_INFO) return;
  if (V.n != stream_n() || V.idx != Q.idx || V.rev != addons_parcial_rev() || V.lista != stream_lista_revisao()) {
    memset(&V, 0, sizeof V);
    V.n = stream_n(); V.idx = Q.idx; V.rev = addons_parcial_rev(); V.lista = stream_lista_revisao();
  }
  if (V.pronta) return;
  fim = V.i + 12 < V.n ? V.i + 12 : V.n;
  for (; V.i < fim; V.i++) {
    int fora = stream_fonte_fora(V.i);
    unsigned m;
    if (fora & STREAM_FORA_AVISO) continue;
    m = seloDaFonte(stream_item(V.i));
    V.todas |= m;
    if (fora & STREAM_FORA_DECODER) { V.fora |= m; V.dec++; } else V.tocam |= m;
    if (fora & STREAM_FORA_CACHE) V.sem++;
  }
  if (V.i < V.n) return;
  V.pronta = 1;
  separar();
  if (Q.estado != QE_SEM_INFO) lembrar();
  if (pAberto) painelMontar();
}

void qualidade_atualizar(const char *alvo, const char *imdb, int serie) {
  Uint32 ag = SDL_GetTicks();
  QeFatos f;
  int velho = Q.estado, ix = Q.idx;
  if (!alvo) alvo = "";
  if (strcmp(alvo, alvoDe)) {
    int outro = strcmp(imdb ? imdb : "", imdbDe) != 0;
    snprintf(alvoDe, sizeof alvoDe, "%s", alvo);
    snprintf(imdbDe, sizeof imdbDe, "%s", imdb ? imdb : "");
    memset(&Q, 0, sizeof Q); memset(&V, 0, sizeof V);
    Q.idx = -1; tinhaBusca = 0; desdeQ = ag; olhouEm = 0; trocouEm = ag;
    if (outro) qualidade_painel_fechar();
    velho = Q.estado; ix = -1;
  }
  ehSerieQ = serie;
  if (olhouEm && (Uint32)(ag - olhouEm) < 250u) { varrer(); return; }
  olhouEm = ag ? ag : 1;
  if (!alvo[0]) { Q.estado = QE_NADA; return; }
  if (!ajustes_qualidade_selos() && !ajustes_qualidade_fonte()) { Q.estado = QE_NADA; return; }
  memset(&f, 0, sizeof f);
  f.atendido = casaAlvo(alvo);
  f.buscando = addons_busca_parcial() && stream_alvo_atendido(alvo, 1);
  // The waits count from this search: a list lost to another title or episode,
  // or a search that only now began, starts them again.
  { int ha = f.buscando ? 1 : f.atendido ? 2 : 0;
    if (ha != tinhaBusca && ha != 2) desdeQ = ag;
    tinhaBusca = ha; }
  f.ms = (unsigned)(ag - desdeQ);
  f.faltam = f.buscando ? addons_faltam_decisivos() : 0;
  if (f.buscando) {
    int falta = addons_faltam(NULL, 0);
    Q.addons = addons_fontes_vivas_n();
    Q.respondidos = Q.addons > falta ? Q.addons - falta : 0;
  }
  f.total = f.atendido ? stream_n() : 0;
  // The pick orders the whole list: asked only when its answer can be shown.
  if (f.total > 0 && (!f.buscando || !f.faltam || f.ms >= QE_ESPERA_MS)) {
    int i = stream_play_candidata();
    const Stream *s = i >= 0 ? stream_item(i) : NULL;
    if (s) {
      unsigned m = seloDaFonte(s);
      tvLer(&tv);
      f.candidata = 1; f.lembrada = stream_candidata_lembrada();
      Q.idx = i;
      contar(s, Q.detalhe, sizeof Q.detalhe, 1, 0);
      contar(s, Q.resumo, sizeof Q.resumo, 0, 1);
      f.temDado = m != 0;
      if (m != Q.fonte || i != ix) { Q.fonte = m; separar(); }
      Q.total = stream_folha_total();
    }
  }
  Q.estado = qe_estado(&f);
  if (Q.estado == QE_ESCOLHA) Q.total = f.total;
  if (Q.estado != QE_ACHOU && Q.estado != QE_ULTIMA && Q.estado != QE_SEM_INFO) {
    Q.fonte = Q.acesos = Q.apagados = 0; Q.idx = -1;
    if (pAberto) qualidade_painel_fechar();
  }
  if (Q.estado != velho) trocouEm = ag;
  if (pAberto && ix != Q.idx) painelMontar();
  varrer();
}
void qualidade_sair(void) {
  alvoDe[0] = imdbDe[0] = 0;
  memset(&Q, 0, sizeof Q); memset(&V, 0, sizeof V);
  Q.idx = -1;
  qualidade_painel_fechar();
}

// ------------------------------------------------------------------- text and scale

// A margin of the real screen, in this layer's units.
#ifndef ANC
#define ANC(v) ((v) / gfx_escala())
#endif

#define FONE_LARG 466.0f
static float pt(float v) { return v * NV_LAYOUT_REAL_W / (FONE_LARG * gfx_escala()); }
// One line, `yc` its middle. On the phone the size is 0.62 of the TV one, in points of the drawing.
// Returns the width in layout units; a <= 0 only measures.
static float linha(int fone, TxtEstilo est, const char *s, unsigned cor, float x, float yc, float larg, float a) {
  float eh = gfx_escala(), k = 1.0f, w;
  TxtLinha l;
  if (!s || !s[0] || larg <= 1.0f) return 0.0f;
  if (fone) { float f = NV_LAYOUT_REAL_W / FONE_LARG * 0.62f; gfx_escala_sair(f); k = eh / f; }
  l = linhaTinta(est, s, cor, larg * k);
  w = (float)l.w / k;
  if (a > 0.002f) linhaPintar(l, cor, x * k, yc * k - (float)l.h * 0.5f, a);
  if (fone) gfx_escala_sair(eh);
  return w;
}
static void cor4(GfxRect r, float raio, unsigned c, float a) { if (r.h > 0) gfx_cor(r, raio / r.h, GFX_TOK_RGB(c), GFX_TOK_A(c) * a); }
static void icone(const char *n, float x, float yc, float l, unsigned c, float a) {
  gfx_icone((GfxRect){ x, yc - l * 0.5f, l, l }, n, GFX_TOK_RGB(c), GFX_TOK_A(c) * a);
}

// ------------------------------------------------------------------- badges

static const struct { const char *art, *nome; } SELO[QS_N] = {
  [QS_8K] = { "", "8K" }, [QS_4K] = { "r-4k", "4K" }, [QS_1080] = { "r-1080", "1080p" }, [QS_720] = { "r-720", "720p" }, [QS_SD] = { "r-sd", "SD" },
  [QS_DV] = { "v-dv", "Dolby Vision" }, [QS_HDR10P] = { "v-hdr10plus", "HDR10+" }, [QS_HDR10] = { "v-hdr10", "HDR10" }, [QS_HLG] = { "v-hlg", "HLG" }, [QS_HDR] = { "v-hdr", "HDR" },
  [QS_ATMOS] = { "a-atmos", "Dolby Atmos" }, [QS_TRUEHD] = { "a-truehd", "Dolby TrueHD" }, [QS_DTSX] = { "a-dtsx", "DTS:X" }, [QS_DTSHD] = { "a-dtshdma", "DTS-HD" }, [QS_DTS] = { "a-dts", "DTS" },
  [QS_DDP] = { "a-ddp", "Dolby Digital+" }, [QS_DD] = { "a-dd", "Dolby Digital" }, [QS_71] = { "c-71", "7.1" }, [QS_51] = { "c-51", "5.1" },
};
// One badge in a box of height `h` (the artwork carries its own air above and
// below: a "4K" is 6/10 of it). Returns the width.
static float umSelo(int q, int estilo, int fone, float x, float y, float h, float a) {
  if (estilo == QUAL_ESTILO_TEXTO || !SELO[q].art[0]) {
    // The words, in an outlined chip. 8K has no picture of its own.
    float ch = h * 0.72f, pad = h * 0.24f, w;
    if (estilo != QUAL_ESTILO_TEXTO) return linha(fone, h < 40.0f && !fone ? TXT_CB_24X : TXT_CB_32B, SELO[q].nome, NV_C_GLASS_FG, x, y + h * 0.5f, h * 8.0f, a);
    w = linha(fone, TXT_CB_22B, SELO[q].nome, NV_C_GLASS_FG, x + pad, y + h * 0.5f, h * 8.0f, a) + 2.0f * pad;
    if (a > 0.002f) gfx_anel((GfxRect){ x, y + (h - ch) * 0.5f, w, ch }, 0.22f, fone ? pt(1.0f) : 1.5f, 1, 1, 1, 0.55f * a);
    return w;
  }
  if (estilo == QUAL_ESTILO_COR) return badges_desenhar_selos(badges_bit(SELO[q].art), x, y + h * 0.17f, h * 8.0f, h * 0.66f, a);
  // marca_formato caps the width by height; these pictures are never wider than 4.2.
  { static const int F[QS_N] = { [QS_8K] = -1, [QS_4K] = FMT_4K, [QS_1080] = FMT_1080, [QS_720] = FMT_720, [QS_SD] = FMT_SD,
      [QS_DV] = FMT_DV, [QS_HDR10P] = FMT_HDR10P, [QS_HDR10] = FMT_HDR10, [QS_HLG] = FMT_HLG, [QS_HDR] = FMT_HDR,
      [QS_ATMOS] = FMT_ATMOS, [QS_TRUEHD] = FMT_TRUEHD, [QS_DTSX] = FMT_DTSX, [QS_DTSHD] = FMT_DTSHD, [QS_DTS] = FMT_DTS,
      [QS_DDP] = FMT_DDP, [QS_DD] = FMT_DD, [QS_71] = -1, [QS_51] = -1 };
    if (F[q] >= 0) return a > 0.002f ? marca_formato((FormatoMarca)F[q], x, y, h, 1, 1, 1, a) : marca_formato_largura((FormatoMarca)F[q], h);
    return badges_desenhar_tom(badges_bit(SELO[q].art), x, y, h * 8.0f, h, 1, 1, 1, a); }
}
// The row, wrapping in `larg`. Returns the height; *w the widest line.
static float fileira(unsigned ac, unsigned ap, int estilo, int fone, float x, float y, float larg, float h, int centro, int maxLin, float a, float *w) {
  int v[QS_N * 2], apag[QS_N * 2], n = qs_lista(ac, v, QS_N), na, i = 0, lin = 0;
  float vao = h * (estilo == QUAL_ESTILO_BRANCO ? 0.40f : 0.24f), sep = h * 0.9f, lw[QS_N * 2], maior = 0.0f;
  for (int k = 0; k < n; k++) apag[k] = 0;
  na = qs_lista(ap, v + n, QS_N);
  for (int k = n; k < n + na; k++) apag[k] = 1;
  n += na;
  for (int k = 0; k < n; k++) lw[k] = umSelo(v[k], estilo, fone, 0, 0, h, 0.0f);
  while (i < n && lin < maxLin) {
    int j = i;
    float tot = 0.0f, px;
    while (j < n) {
      float mais = lw[j] + (j > i ? apag[j] && !apag[j - 1] ? sep : vao : 0.0f);
      if (j > i && tot + mais > larg) break;
      tot += mais; j++;
    }
    if (tot > larg && j == i + 1 && i > 0) break;
    px = centro ? x + (larg - tot) * 0.5f : x;
    if (tot > maior) maior = tot;
    if (a > 0.002f) for (int k = i; k < j; k++) {
      if (k > i) {
        if (apag[k] && !apag[k - 1]) { gfx_cor((GfxRect){ px + sep * 0.5f - 1.0f, y + h * 0.2f, 2.0f, h * 0.6f }, 0, 1, 1, 1, 0.22f * a); px += sep; }
        else px += vao;
      }
      umSelo(v[k], estilo, fone, px, y, h, a * (apag[k] ? 0.36f : 1.0f));
      px += lw[k];
    }
    i = j; lin++; y += h * 1.02f;
  }
  if (w) *w = maior;
  return (float)lin * h * 1.02f;
}

// ------------------------------------------------------------------- the page

#define TV_SELO_H 46.0f
#define TV_SELO_VAO 10.0f
#define TV_NOTA_H 30.0f
#define TV_LINHA_H 60.0f
#define TV_LINHA_VAO 16.0f

static int temSelos(void) {
  if (!ajustes_qualidade_selos() || (ehSerieQ && !ajustes_qualidade_series())) return 0;
  return Q.estado == QE_BUSCANDO || Q.acesos || (Q.apagados && ajustes_qualidade_apagados());
}
static unsigned apagadosVer(void) { return ajustes_qualidade_apagados() ? Q.apagados : 0; }
int qualidade_linha_tem(void) { return ajustes_qualidade_fonte() && Q.estado != QE_NADA; }

// Eased height: a page that was away for a while starts in place.
typedef struct { float v; Uint32 em; } Alt;
static float altura(Alt *h, float alvo) {
  Uint32 ag = SDL_GetTicks();
  float dt = h->em ? (float)(Uint32)(ag - h->em) : 9999.0f;
  if (h->em == ag) return h->v;
  h->em = ag;
  if (dt > 250.0f || ajustes_animacoes_reduzidas()) h->v = alvo;
  else { h->v += (alvo - h->v) * (1.0f - expf(-(float)NV_MOTION_GLIDE_W * dt * 0.001f)); if (fabsf(alvo - h->v) < 0.5f) h->v = alvo; }
  return h->v;
}
static float surge(void) {
  float k = (float)(Uint32)(SDL_GetTicks() - trocouEm) / 220.0f;
  return ajustes_animacoes_reduzidas() ? 1.0f : anim_clamp(k, 0.0f, 1.0f);
}
float qualidade_selos_altura(float larg, int fone) {
  static Alt h;
  float alvo = 0.0f, hs = fone ? pt(30.0f) : TV_SELO_H;
  if (temSelos()) {
    alvo = Q.estado == QE_BUSCANDO ? hs : fileira(Q.acesos, apagadosVer(), ajustes_qualidade_estilo(), fone, 0, 0, larg, hs, 0, 3, 0.0f, NULL);
    if (apagadosVer()) alvo += fone ? pt(20.0f) : TV_NOTA_H;
    alvo += fone ? pt(10.0f) : TV_SELO_VAO;
  }
  return altura(&h, alvo);
}
void qualidade_selos_desenhar(float x, float y, float larg, int centro, int fone, float a) {
  float hs = fone ? pt(30.0f) : TV_SELO_H, h;
  if (!temSelos() || a <= 0.002f) return;
  if (Q.estado == QE_BUSCANDO) {
    static const float W[4] = { 1.45f, 2.3f, 2.3f, 1.2f };
    float w = 0.0f, eh = hs * 0.62f;
    for (int i = 0; i < 4; i++) w += W[i] * hs * 0.8f + (i ? hs * 0.35f : 0.0f);
    if (centro) x += (larg - w) * 0.5f;
    for (int i = 0; i < 4; i++) {
      gfx_esqueleto((GfxRect){ x, y + (hs - eh) * 0.5f, W[i] * hs * 0.8f, eh }, 0.25f, 1, 1, 1, 0.14f * a);
      x += W[i] * hs * 0.8f + hs * 0.35f;
    }
    return;
  }
  a *= surge();
  h = fileira(Q.acesos, apagadosVer(), ajustes_qualidade_estilo(), fone, x, y, larg, hs, centro, 3, a, NULL);
  if (apagadosVer()) {
    const char *s = i18n(layout_tv_ativo() ? "Os apagados existem, mas esta TV não os mostra." : "Os apagados existem, mas este aparelho não os mostra.");
    float yc = y + h + (fone ? pt(8.0f) : 13.0f), w = centro ? linha(fone, TXT_CB_22M, s, NV_C_GLASS_FG_62, 0, 0, larg, 0.0f) : 0.0f;
    linha(fone, TXT_CB_22M, s, NV_C_GLASS_FG_62, centro ? x + (larg - w) * 0.5f : x, yc, larg, a);
  }
}

float qualidade_ao_lado(float x, float y, float larg, float h, float a) {
  float w = 0.0f;
  if (!temSelos() || Q.estado == QE_BUSCANDO || larg < 60.0f) return 0.0f;
  fileira(Q.acesos, apagadosVer(), ajustes_qualidade_estilo(), 0, x, y, larg, h, 0, 1, a * surge(), &w);
  return w;
}
static void linhaTexto(char *t, size_t nt, char *d, size_t nd, const char **ic, unsigned *cor) {
  int s = 0, e = 0;
  const char *p = strchr(alvoDe, ':');
  d[0] = 0; *ic = NULL; *cor = NV_C_STATUS_GREEN;
  switch (Q.estado) {
    case QE_BUSCANDO:
      *ic = "aj_loader-circle"; *cor = NV_C_GLASS_FG_88;
      snprintf(t, nt, "%s", i18n("Procurando a melhor fonte"));
      if (Q.addons > 0) snprintf(d, nd, i18n("%d de %d add-ons responderam"), Q.respondidos, Q.addons);
      return;
    case QE_ULTIMA:
      *ic = "aj_user"; *cor = NV_C_GLASS_FG_88;
      snprintf(t, nt, "%s", i18n("Sua última escolha")); break;
    case QE_SEM_INFO:
      *ic = "aj_info"; *cor = NV_C_GLASS_FG_88;
      snprintf(t, nt, "%s", i18n("Qualidade não informada"));
      snprintf(d, nd, "%s", Q.detalhe[0] ? Q.detalhe : i18n("O add-on não disse")); return;
    case QE_ESCOLHA:
      *ic = "aj_layers"; *cor = NV_C_GLASS_FG_88;
      snprintf(t, nt, "%s", i18n("Escolha uma fonte"));
      snprintf(d, nd, i18n("%d encontradas"), Q.total); return;
    case QE_VAZIO:
      *ic = "aj_circle-alert"; *cor = NV_C_STATUS_YELLOW;
      snprintf(t, nt, "%s", i18n("Nenhuma fonte encontrada"));
      snprintf(d, nd, "%s", i18n("Veja seus add-ons")); return;
    default:
      if (p && sscanf(p, ":%d:%d", &s, &e) == 2 && e > 0) snprintf(t, nt, i18n("Melhor para T%d:E%d"), s, e);
      else snprintf(t, nt, "%s", i18n(layout_tv_ativo() ? "Melhor para esta TV" : "Melhor para este aparelho"));
  }
  snprintf(d, nd, "%s", Q.detalhe);
}
static void roda(const char *ic, float x, float yc, float l, unsigned cor, float a) {
  int gira = !strcmp(ic, "aj_loader-circle") && !ajustes_animacoes_reduzidas();
  if (gira) {
    // The pivot is in screen units: the group transform moves the icon but not
    // the pivot (as in movfoco_icone), and the circle left its pill while the
    // title page was still a card.
    GfxTransforma t = gfx_transforma_ler();
    float cx = x + l * 0.5f, cy = yc;
    if (t.on) { cx = t.ox + (cx - t.ox) * t.s + t.dx; cy = t.oy + (cy - t.oy) * t.s + t.dy; }
    gfx_girar((float)(SDL_GetTicks() % 1100u) / 1100.0f * 6.2831853f, cx, cy);
  }
  icone(ic, x, yc, l, cor, a);
  if (gira) gfx_sem_girar();
}
float qualidade_linha_altura(int fone) {
  static Alt h;
  float alvo = !qualidade_linha_tem() ? 0.0f : fone ? pt(54.0f + 12.0f) : TV_LINHA_H + TV_LINHA_VAO;
  return altura(&h, alvo);
}
GfxRect qualidade_linha_desenhar(float x, float y, float larg, int fone, float foco, float a) {
  char t[96], d[128];
  const char *ic;
  unsigned cor, cT, cD;
  GfxRect r = { x, y, larg, fone ? pt(54.0f) : TV_LINHA_H };
  float yc = r.y + r.h * 0.5f, pad = fone ? pt(14.0f) : 24.0f, lIc = fone ? pt(16.0f) : 24.0f, px, wt, wd, fim, k = surge();
  if (!qualidade_linha_tem() || a <= 0.002f) return (GfxRect){ 0, 0, 0, 0 };
  linhaTexto(t, sizeof t, d, sizeof d, &ic, &cor);
  if (!fone) {
    // As wide as its words; the ">" closes it.
    wt = linha(0, TXT_CB_22B, t, NV_C_GLASS_FG, 0, 0, larg - 180.0f, 0.0f);
    wd = linha(0, TXT_CB_22M, d, NV_C_GLASS_FG, 0, 0, larg - 160.0f - wt, 0.0f);
    r.w = pad + (ic ? lIc : 12.0f) + 14.0f + wt + (wd > 0 ? 14.0f + wd : 0.0f) + 14.0f + 22.0f + 18.0f;
  }
  brilhofoco(r, r.h * 0.5f, 12.0f, 40.0f, foco * a);
  cor4(r, fone ? pt(16.0f) : r.h * 0.5f, NV_C_GLASS_CHIP, (1.0f - foco) * a);
  gfx_vidro_aro(r, fone ? pt(16.0f) / r.h : 0.5f, 1.0f, 1, 1, 1, 0.14f * (1.0f - foco) * a);
  if (foco > 0.01f) { float c[3]; ajustes_acento(&c[0], &c[1], &c[2]); gfx_cor(r, fone ? pt(16.0f) / r.h : 0.5f, c[0], c[1], c[2], foco * a); }
  cT = tintaviva(NV_C_GLASS_FG, NV_C_ACCENT_INK, foco); cD = tintaviva(NV_C_GLASS_FG_88, NV_C_ACCENT_INK, foco);
  px = r.x + pad;
  if (ic) { roda(ic, px, yc, lIc, foco > 0.5f ? cT : cor, a); px += lIc; }
  else { float dd = fone ? pt(8.0f) : 12.0f; gfx_cor((GfxRect){ px, yc - dd * 0.5f, dd, dd }, 0.5f, GFX_TOK_RGB(cor), a); px += fone ? lIc : dd; }
  px += fone ? pt(8.0f) : 14.0f;
  fim = r.x + r.w - (fone ? pt(38.0f) : 40.0f);
  if (fone) {
    int dois = d[0] != 0;
    linha(1, TXT_CB_24B, t, cT, px, dois ? yc - pt(9.5f) : yc, fim - px, a * k);
    if (dois) linha(1, TXT_CB_22M, d, cD, px, yc + pt(9.5f), fim - px, a * k);
  } else {
    px += linha(0, TXT_CB_22B, t, cT, px, yc, larg - 180.0f, a * k) + 14.0f;
    if (d[0]) linha(0, TXT_CB_22M, d, cD, px, yc, fim - px + 2.0f, a * k);
  }
  if (Q.estado != QE_BUSCANDO) icone("aj_chevron-right", r.x + r.w - (fone ? pt(30.0f) : 40.0f), yc, fone ? pt(18.0f) : 22.0f, cD, a);
  return r;
}

// ------------------------------------------------------------------- why this source

#define P_LIN 10
static struct { char t[176]; int fora; } pl[P_LIN];
static int nPl, pFoco, pPediu, pOk;
static struct { unsigned sel; char d[96]; } prox[2];
static int nProx;
static float pK;
static Uint32 pEm;

static void mais(int fora, const char *s) {
  if (nPl < P_LIN && s[0]) { snprintf(pl[nPl].t, sizeof pl[0].t, "%s", s); pl[nPl++].fora = fora; }
}
static void painelMontar(void) {
  const Stream *s = Q.idx >= 0 ? stream_item(Q.idx) : NULL;
  const int naTv = layout_tv_ativo();
  char t[176];
  int id[2], v[QS_N], max;
  VaiTocar vt;
  nPl = nProx = 0;
  if (!s) return;
  memset(&vt, 0, sizeof vt);
  vt_descrever(s, &vt);
  if (Q.estado == QE_ULTIMA) mais(0, i18n("Você escolheu esta da última vez"));
  if (qs_lista(Q.acesos & QS_RES, v, 1)) {
    // "The sharpest" only when no other source this TV plays is sharper.
    unsigned r = Q.acesos & QS_RES, melhores = V.tocam & QS_RES & (r - 1u) & ~QS_BIT(QS_8K);
    if (V.pronta && !melhores) snprintf(t, sizeof t, i18n(naTv ? "A imagem mais nítida que esta TV mostra: %s" : "A imagem mais nítida que este aparelho mostra: %s"), SELO[v[0]].nome);
    else snprintf(t, sizeof t, i18n("%s, dentro do que esta TV toca"), SELO[v[0]].nome);
    mais(0, t);
  }
  if (qs_lista(Q.acesos & QS_COR, v, 1) && (v[0] == QS_DV ? tv.dv : tv.hdr) == 1) {
    snprintf(t, sizeof t, i18n(naTv ? "%s funciona nesta TV" : "%s funciona neste aparelho"), SELO[v[0]].nome); mais(0, t);
  }
  if (qs_lista(Q.acesos & QS_SOM, v, 1)) {
    int sabe = v[0] == QS_ATMOS ? (tv.eac3 == 1 && tv.truehd != 0) || (Q.fonte & QS_BIT(QS_TRUEHD) && tv.truehd == 1)
             : v[0] == QS_TRUEHD ? tv.truehd == 1 : v[0] == QS_DTSX || v[0] == QS_DTSHD ? tv.dtshd == 1
             : v[0] == QS_DTS ? tv.dts == 1 : v[0] == QS_DDP ? tv.eac3 == 1 : tv.ac3 == 1;
    if (sabe) { snprintf(t, sizeof t, i18n("Seu som toca %s"), SELO[v[0]].nome); mais(0, t); }
  }
  if (vt.cache) mais(0, i18n("Em cache no debrid: abre rápido"));
  if (vt.idiomas[0]) { snprintf(t, sizeof t, i18n("Áudio e legenda: %s"), vt.idiomas); mais(0, t); }
  max = ajustes_tamanho_max_gb();
  { double gb = s->tamanhoBytes ? (double)s->tamanhoBytes / 1073741824.0 : s->tamanhoMB > 0 ? s->tamanhoMB / 1024.0 : 0.0;
    if (max > 0 && gb > 0.0 && gb <= (double)max) { snprintf(t, sizeof t, i18n("%s, abaixo do limite de %d GB"), vt.tamanho, max); mais(0, t); } }
  if (qs_lista(qs_barrados(Q.fonte, &tv) & QS_COR, v, 1)) {
    snprintf(t, sizeof t, i18n(naTv ? "Esta TV não mostra %s" : "Este aparelho não mostra %s"), SELO[v[0]].nome); mais(1, t);
  }
  if (V.pronta && V.dec) { snprintf(t, sizeof t, i18n("Fora do automático, a TV não toca: %d"), V.dec); mais(1, t); }
  if (V.pronta && V.sem) { snprintf(t, sizeof t, i18n("Fora do automático, sem cache: %d"), V.sem); mais(1, t); }
  { int n = stream_proximas(id, 2);
    for (int i = 0; i < n; i++) {
      const Stream *p = stream_item(id[i]);
      unsigned a, f;
      if (!p) continue;
      qs_separar(seloDaFonte(p), 0, 0, &tv, &a, &f);
      contar(p, prox[nProx].d, sizeof prox[0].d, 0, 0);
      prox[nProx].sel = a;
      if (a || prox[nProx].d[0]) nProx++;
    } }
}
int qualidade_painel_abrir(void) {
  if (Q.estado != QE_ACHOU && Q.estado != QE_ULTIMA && Q.estado != QE_SEM_INFO) return 0;
  pAberto = 1; pFoco = 0; pOk = 0; pPediu = 0;
  painelMontar();
  return 1;
}
int qualidade_painel_aberto(void) { return pAberto; }
int qualidade_painel_na_tela(void) { return pAberto || pK > 0.003f; }
void qualidade_painel_fechar(void) { pAberto = 0; pOk = 0; }
void qualidade_painel_soltar_ok(void) { pOk = 0; }
int qualidade_painel_pediu(void) { int p = pPediu; pPediu = 0; return p; }
void qualidade_painel_evento(const SDL_Event *e) {
  SDL_Keycode k = e->type == SDL_KEYDOWN || e->type == SDL_KEYUP ? e->key.keysym.sym : 0;
  if (!pAberto || !k) return;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    // Only an OK pressed here counts: the one that opened the panel is still going up.
    if (e->type == SDL_KEYDOWN) { if (!pOk && !e->key.repeat) pOk = okgesto_id(e); return; }
    if (!pOk || okgesto_id(e) != pOk) return;
    pOk = 0;
    if (pFoco >= 0) pPediu = pFoco ? QUAL_FONTES : QUAL_TOCAR;
    qualidade_painel_fechar();
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE || e->key.keysym.scancode == NV_SCANCODE_BACK) qualidade_painel_fechar();
  else if (pOk) return;
  else if (k == SDLK_LEFT) pFoco = 0;
  else if (k == SDLK_RIGHT) pFoco = 1;
  else if ((k == SDLK_UP || k == SDLK_DOWN) && pFoco < 0) pFoco = 0;
}
static void pPtr(int i, int b) { (void)b; if (pAberto) pFoco = i; }

static float botaoP(int i, GfxRect r, int fone, const char *ic, const char *s, float a) {
  static float f[2];
  static Uint32 em[2];
  Uint32 ag = SDL_GetTicks();
  float dt = em[i] ? fminf((float)(Uint32)(ag - em[i]) * 0.001f, 0.08f) : 1.0f, li = fone ? pt(18.0f) : 26.0f, vao = fone ? pt(8.0f) : 12.0f, w, x;
  unsigned c;
  em[i] = ag;
  f[i] = ajustes_animacoes_reduzidas() ? (float)(pFoco == i) : anim_mola(f[i], pFoco == i ? 1.0f : 0.0f, dt, NV_MOLA_FOCO);
  w = linha(fone, TXT_CB_22B, s, NV_C_GLASS_FG, 0, 0, 2000.0f, 0.0f);
  if (r.w <= 0.0f) return w + li + vao + (fone ? pt(36.0f) : 64.0f);
  c = tintaviva(NV_C_GLASS_FG_88, NV_C_ACCENT_INK, f[i]);
  brilhofoco(r, r.h * 0.5f, 12.0f, 40.0f, f[i] * a);
  cor4(r, r.h * 0.5f, NV_C_GLASS_CHIP, (1.0f - f[i]) * a);
  if (f[i] > 0.01f) { float z[3]; ajustes_acento(&z[0], &z[1], &z[2]); gfx_cor(r, 0.5f, z[0], z[1], z[2], f[i] * a); }
  if (w > r.w - li - vao - 16.0f) w = r.w - li - vao - 16.0f;
  x = r.x + (r.w - li - vao - w) * 0.5f;
  icone(ic, x, r.y + r.h * 0.5f, li, c, a);
  linha(fone, TXT_CB_22B, s, c, x + li + vao, r.y + r.h * 0.5f, w + 1.0f, a);
  ponteiro_alvo(r.x, r.y, r.w, r.h, pPtr, NULL, i, 0);
  return r.w;
}
void qualidade_painel_desenhar(int fone) {
  Uint32 ag = SDL_GetTicks();
  float dt = pEm ? fminf((float)(Uint32)(ag - pEm), 60.0f) * 0.001f : 0.016f, a, m, u = fone ? pt(1.0f) : 1.0f;
  float hTit, hSub, hSel, hLin, hDiv, hPx, hPt, hBot, pad, tot, x, y, w, yb;
  int linhas = nPl, prs = nProx;
  char s[96];
  GfxRect p;
  pEm = ag;
  pK = ajustes_animacoes_reduzidas() ? (float)pAberto : anim_rampa(pK, pAberto ? 1.0f : 0.0f, dt, 200.0f);
  if (pK <= 0.003f) return;
  a = pK; m = 1.0f - anim_saida(pK);
  pad = fone ? 24.0f * u : 42.0f; w = fone ? NV_TELA_W : fminf(840.0f, NV_TELA_W * 0.62f);
  hTit = fone ? 34.0f * u : 54.0f; hSub = fone ? 24.0f * u : 38.0f; hLin = fone ? 40.0f * u : 58.0f; hDiv = fone ? 14.0f * u : 22.0f;
  hPt = fone ? 34.0f * u : 52.0f; hPx = fone ? 40.0f * u : 62.0f; hBot = fone ? 56.0f * u : 66.0f;
  hSel = Q.acesos | apagadosVer() ? fileira(Q.acesos, apagadosVer(), ajustes_qualidade_estilo(), fone, 0, 0, w - 2 * pad, fone ? 30.0f * u : 48.0f, 0, 2, 0.0f, NULL) + (fone ? 10.0f * u : 16.0f) : 0.0f;
  // A shorter screen (large text, a small phone): first tighter, then less.
  { float cabe = NV_TELA_H - (fone ? 60.0f * u : 72.0f), base = 2 * pad + hTit + hSub + hSel + hDiv + hBot + (fone ? 14.0f * u + ANC(nv_inset_b) : 18.0f);
    #define ALTO() (base + (float)linhas * hLin + (prs ? hPt + (float)prs * hPx : 0.0f))
    if (ALTO() > cabe) { hLin *= 0.86f; hPx *= 0.9f; }
    while (ALTO() > cabe && prs) prs--;
    while (ALTO() > cabe && linhas > 1) linhas--;
    tot = ALTO();
    #undef ALTO
  }
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0, 0, 0, 0.55f * a);
  ponteiro_camada();
  if (pAberto) ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, pPtr, NULL, -1, 0);   // a tap outside closes
  p = fone ? (GfxRect){ 0, NV_TELA_H - tot + m * tot, NV_TELA_W, tot + 40.0f * u } : (GfxRect){ NV_TELA_W - w - 60.0f + m * 60.0f, (NV_TELA_H - tot) * 0.5f, w, tot };
  { float raio = fone ? 26.0f * u : 36.0f;
    gfx_sombra_caixa(p, raio, 0.0f, 18.0f, 40.0f, (NV_C_FLOW00_SHADOW & ~255u) | (unsigned)((float)(NV_C_FLOW00_SHADOW & 255u) * a + 0.5f));
    gfx_cor(p, raio / p.h, GFX_TOK_RGB(NV_C_GLASS_TINTA), 0.94f * a);
    gfx_anel(p, raio / p.h, 1.0f, 1, 1, 1, 0.13f * a);
    if (fone) gfx_cor((GfxRect){ (NV_TELA_W - 44.0f * u) * 0.5f, p.y + 10.0f * u, 44.0f * u, 5.0f * u }, 0.5f, 1, 1, 1, 0.35f * a); }
  if (pAberto) ponteiro_alvo(p.x, p.y, p.w, p.h, NULL, NULL, 0, 0);            // and the panel's own ground does nothing
  x = p.x + pad; y = p.y + pad; w -= 2.0f * pad;
  linha(fone, TXT_CB_32B, i18n("Por que esta fonte"), NV_C_GLASS_FG, x, y + hTit * 0.42f, w, a); y += hTit;
  linha(fone, TXT_CB_22M, Q.resumo, NV_C_GLASS_FG_62, x, y + hSub * 0.35f, w, a); y += hSub;
  if (hSel > 0) { fileira(Q.acesos, apagadosVer(), ajustes_qualidade_estilo(), fone, x, y, w, fone ? 30.0f * u : 48.0f, 0, 2, a, NULL); y += hSel; }
  { int riscou = 0;
    for (int i = 0; i < linhas; i++) {
      float d = fone ? 24.0f * u : 36.0f, yc;
      if (pl[i].fora && !riscou) { riscou = 1; gfx_cor((GfxRect){ x, y + hDiv * 0.5f, w, 1.0f }, 0, 1, 1, 1, 0.12f * a); y += hDiv; }
      yc = y + hLin * 0.5f;
      if (pl[i].fora) gfx_cor((GfxRect){ x, yc - d * 0.5f, d, d }, 0.5f, 1, 1, 1, 0.08f * a);
      else gfx_cor((GfxRect){ x, yc - d * 0.5f, d, d }, 0.5f, GFX_TOK_RGB(NV_C_STATUS_GREEN), 0.20f * a);
      icone(pl[i].fora ? "aj_x" : "aj_check", x + d * 0.22f, yc, d * 0.56f, pl[i].fora ? NV_C_GLASS_FG_62 : NV_C_STATUS_GREEN, a);
      linha(fone, TXT_CB_22M, pl[i].t, pl[i].fora ? NV_C_GLASS_FG_62 : NV_C_GLASS_FG, x + d + (fone ? 12.0f * u : 20.0f), yc, w - d - (fone ? 12.0f * u : 20.0f), a);
      y += hLin;
    } }
  if (prs) {
    linha(fone, TXT_CB_22B, i18n("Próximas da fila"), NV_C_GLASS_FG, x, y + hPt * 0.60f, w, a); y += hPt;
    for (int i = 0; i < prs; i++) {
      float wd = linha(fone, TXT_CB_22M, prox[i].d, NV_C_GLASS_FG_62, 0, 0, w * 0.5f, 0.0f), hs = fone ? 22.0f * u : 36.0f;
      linha(fone, TXT_CB_22M, prox[i].d, NV_C_GLASS_FG_62, x + w - wd, y + hPx * 0.5f, w * 0.5f, a);
      fileira(prox[i].sel, 0, ajustes_qualidade_estilo(), fone, x, y + (hPx - hs) * 0.5f, w - wd - 16.0f * u, hs, 0, 1, a, NULL);
      y += hPx;
    }
  }
  yb = p.y + tot - pad - hBot - (fone ? ANC(nv_inset_b) : 0.0f);
  snprintf(s, sizeof s, i18n("Ver todas as %d fontes"), Q.total);
  if (Q.total < 2) snprintf(s, sizeof s, "%s", i18n("Fontes"));
  { float vao = fone ? 12.0f * u : 16.0f, w1 = botaoP(0, (GfxRect){ 0, 0, 0, 0 }, fone, "aj_play", i18n("Assistir"), 0), w2 = botaoP(1, (GfxRect){ 0, 0, 0, 0 }, fone, "aj_layers", s, 0);
    if (fone) { w1 = (w - vao) * 0.40f; w2 = w - vao - w1; }
    else if (w1 + vao + w2 > w) w2 = w - vao - w1;
    botaoP(0, (GfxRect){ x, yb, w1, hBot }, fone, "aj_play", i18n("Assistir"), a);
    botaoP(1, (GfxRect){ x + w1 + vao, yb, w2, hBot }, fone, "aj_layers", s, a); }
}

// ------------------------------------------------------------------- home and settings

float qualidade_home(const char *imdb, int serie, int fone, float x, float y, float larg, float h, float a) {
  const QmItem *q;
  float w = 0.0f;
  if (!imdb || !imdb[0] || !ajustes_qualidade_selos() || !ajustes_qualidade_home() || (serie && !ajustes_qualidade_series())) return 0.0f;
  memCerta();
  if (!(q = qm_achar(&mem, imdb)) || !q->acesos) return 0.0f;
  fileira(q->acesos, 0, ajustes_qualidade_estilo(), fone, x, y, larg, h, 0, 1, a, &w);
  return w;
}
float qualidade_amostra(int estilo, int apagados, float x, float y, float larg, float h, float a) {
  float w = 0.0f;
  if (apagados) fileira(QS_BIT(QS_1080) | QS_BIT(QS_DDP) | QS_BIT(QS_51), apagados > 1 ? QS_BIT(QS_4K) | QS_BIT(QS_DV) : 0, estilo, 0, x, y, larg, h, 0, 1, a, &w);
  else fileira(QS_BIT(QS_4K) | QS_BIT(QS_DV) | QS_BIT(QS_ATMOS) | QS_BIT(QS_71), 0, estilo, 0, x, y, larg, h, 0, 1, a, &w);
  return w;
}
