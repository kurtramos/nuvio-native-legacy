// See lmcaminho.h. Sizes are the px of the approved drawings (TV 1280x720, phone 390 wide)
// times `U`; focus and touch come from paginakit.inc, as in boost.c.
#include "lmcaminho.h"
#include "lmnivel.h"
#include "premium_anim.h"
#include "ajustes.h"
#include "anim.h"
#include "escala.h"
#include "gfx.h"
#include "gpunivel.h"
#include "idioma.h"
#include "ilha.h"
#include "js.h"
#include "layout.h"
#include "legacytube.h"
#include "lmaddon.h"
#include "lmcapa.h"
#include "lmstudio_core.h"
#include "lmstudio_lib.h"
#include "lmusica.h"
#include "perfiltv.h"
#include "ponteiro.h"
#include "som.h"
#include "someq.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include "text.h"
#include <ctype.h>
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
#define TOQUE_MIN (132.0f * layout_toque_fator())     // 44 dp on a phone (1080 = the short edge)
#define PK_PARADO 0
static float U = 1.5f;
#define X(v) ((float)(v) * U)

enum { I_FECHA = 1 };
static int fase, foco, aberto;               // aberto = the look, 0 = closed
static float rol, rolMax;
static Uint32 agoraP;
// Labels go through i18n() by hand: what is drawn may be the title of a song.
#define txt_linha txt_linha_cru
#define txt_linha_corta txt_linha_corta_cru
#define txt_largura txt_largura_cru
#define txt_bloco_corta txt_bloco_corta_cru
#include "paginakit.inc"

// --- the reading ----------------------------------------------------------------------
// The song: lmusica (codec, bits, Hz, kbps, where from). Decoder, AudioTrack and output:
// NvPlayer.kt ("caminhoAudio"). Processing: som.c. The score: lms_fidelidade.
enum { OR_APARELHO = 0, OR_SERVIDOR, OR_YT, OR_ADDON, OR_USB };
typedef struct {
  int ok;                                    // a song plays
  LtItem it;
  char codec[16], addon[80], decoder[96], disp[8];
  int bits, hz, kbps, canais, origem;
  int saiHz, saiBits, saiFloat, offload;
  int eq, eqPreset, norm, reamostra, corta;  // corta: 24-bit source, 16-bit output
  int nota, veredito;                        // nota -1: the output has not said what it does
} Leitura;
static Leitura cam;
static Uint32 lidoEm;
static int leu;

static void codecDoMime(const char *m, char *d, size_t n) {
  static const char *const M[][2] = { { "flac", "flac" }, { "opus", "opus" }, { "vorbis", "vorbis" }, { "mp4a", "aac" }, { "aac", "aac" },
                                      { "mpeg", "mp3" }, { "alac", "alac" }, { "raw", "pcm" }, { "wav", "wav" } };
  for (size_t i = 0; i < sizeof M / sizeof *M; i++) if (strstr(m, M[i][0])) { snprintf(d, n, "%s", M[i][1]); return; }
}
static void ler(void) {
  char onde[100] = "", *js;
  memset(&cam, 0, sizeof cam);
  cam.nota = -1;
  leu = 1; lidoEm = SDL_GetTicks();
  if (!lmus_atual(&cam.it)) return;
  cam.ok = 1;
  lmus_audio_detalhe(cam.codec, sizeof cam.codec, &cam.bits, &cam.hz, &cam.kbps, onde, sizeof onde);
  cam.origem = !strncmp(cam.it.id, "loc:", 4) ? (!strcmp(onde, "USB") ? OR_USB : OR_APARELHO) : !strncmp(cam.it.id, "sub:", 4) ? OR_SERVIDOR : OR_YT;
  if (cam.origem == OR_YT && lmus_fonte()[0] && strcmp(lmus_fonte(), LMA_YT) && lmaddon_nome_de(lmus_fonte(), cam.addon, sizeof cam.addon)) cam.origem = OR_ADDON;
  js = lmus_kotlin("caminhoAudio", "");
  if (js) {
    char mime[60] = "";
    int hz = (int)js_num(js, NULL, "inHz", 0), k = (int)js_num(js, NULL, "inKbps", 0);
    js_texto(js, NULL, "decoder", cam.decoder, sizeof cam.decoder);
    js_texto(js, NULL, "saida", cam.disp, sizeof cam.disp);
    js_texto(js, NULL, "inMime", mime, sizeof mime);
    if (!cam.codec[0]) codecDoMime(mime, cam.codec, sizeof cam.codec);
    if (cam.hz <= 0 && hz > 0) cam.hz = hz;
    if (cam.kbps <= 0 && k > 0) cam.kbps = k;
    cam.canais = (int)js_num(js, NULL, "inCanais", 0);
    cam.offload = (int)js_num(js, NULL, "offload", 0);
    if (!cam.offload) {                      // offload: the device decodes, its rate and depth are its own
      cam.saiHz = (int)js_num(js, NULL, "outHz", 0);
      cam.saiBits = (int)js_num(js, NULL, "outBits", 0);
      cam.saiFloat = (int)js_num(js, NULL, "outFloat", 0);
    }
    free(js);
  }
  { const SomEq *eq = som_eq();
    cam.eq = eq && someq_vale(eq, SOM_CTX_MUSICA) && !someq_plano(eq);
    cam.eqPreset = eq ? eq->preset : 0; }
  cam.norm = ajustes_lm_normalizar();
  { LmsCaminho c = { cam.codec, cam.bits, cam.hz, cam.kbps, cam.eq, cam.norm, cam.saiHz, cam.saiFloat ? 0 : cam.saiBits };
    int n = lms_fidelidade(&c, &cam.veredito);
    cam.reamostra = lms_caminho_reamostra(&c);
    cam.corta = cam.bits >= 24 && !cam.saiFloat && cam.saiBits == 16;
    if (cam.codec[0] && cam.saiHz > 0) cam.nota = n; }
}
static int semPerdas(void) { return lms_codec_sem_perdas(cam.codec); }
static int hiRes(void) { return semPerdas() && (cam.bits >= 24 || cam.hz > 48000); }
static int muda(void) { return cam.eq || cam.norm || cam.reamostra || cam.corta; }
static const char *veredito(void) {
  if (!cam.ok) return i18n("Nada tocando");
  if (!cam.codec[0]) return "—";
  if (cam.nota < 0 && cam.veredito == LMS_FID_BITPERFEITO) return semPerdas() ? i18n("Sem perdas") : "—";   // not proved yet
  switch (cam.veredito) {
    case LMS_FID_BITPERFEITO: return i18n("Bit-perfect");
    case LMS_FID_HIRES: return "Hi-Res";
    case LMS_FID_SEMPERDAS: return i18n("Sem perdas");
    case LMS_FID_ALTA: return i18n("Alta qualidade");
    default: return i18n("Comprimido");
  }
}
static const char *motivo(void) {
  if (!cam.ok) return "";
  if (cam.nota < 0) return i18n("O aparelho ainda não disse como o som sai.");
  if (cam.veredito == LMS_FID_BITPERFEITO) return i18n("Amostras exatas até a saída de áudio, sem mudanças no caminho.");
  if (semPerdas()) return i18n("Fonte sem perdas; algo no caminho muda o som.");
  if (muda()) return i18n("Fonte com perdas, e algo no caminho muda o som.");
  if (cam.kbps <= 0) return i18n("Fonte com perdas; taxa de bits desconhecida.");
  return cam.kbps >= 160 ? i18n("Fonte com perdas em boa taxa de bits.") : i18n("Fonte com perdas em taxa de bits baixa.");
}
// What to do about each thing lms_fidelidade took points for; with nothing to raise, what it
// would take points for. Equalizer and Normalize cost 10 together, so both have to go off.
static const char *dica(char *d, size_t n) {
  size_t k = 0;
  d[0] = 0;
  if (!cam.ok || cam.nota < 0) return "";
  if (cam.nota >= 100) {
    snprintf(d, n, "%s", i18n("Um stream com perdas (Opus, AAC, MP3), o equalizador ou a normalização ligados, ou uma saída que reamostra."));
    return i18n("O que baixaria a nota");
  }
#define MAIS(...) do { if (k < n) k += (size_t)snprintf(d + k, n - k, "%s", k ? " " : ""); if (k < n) k += (size_t)snprintf(d + k, n - k, __VA_ARGS__); } while (0)
  if (cam.eq && cam.norm) MAIS("%s", i18n("Desligar o equalizador e Normalizar volume."));
  else if (cam.eq) MAIS("%s", i18n("Desligar o equalizador."));
  else if (cam.norm) MAIS("%s", i18n("Desligar Normalizar volume."));
  if (cam.reamostra || cam.corta) MAIS("%s", i18n("Uma saída com a mesma taxa e os mesmos bits da música."));
  if (!semPerdas()) MAIS("%s", i18n("Uma versão sem perdas (FLAC) desta música."));
#undef MAIS
  return i18n("O que aumentaria a nota");
}

// --- the four steps ---------------------------------------------------------------------
enum { E_NADA = 0, E_BOM, E_MUDA };
typedef struct { const char *rot; char val[90]; } Linha;
typedef struct { const char *tit, *arte, *icone; char fato[100]; Linha l[3]; int n, est; } Passo;
static Passo ps[4];
static char resumo[140];

static void khz(int hz, char *d, size_t n) {
  if (hz <= 0) snprintf(d, n, "—");
  else if (hz % 1000 == 0) snprintf(d, n, "%d kHz", hz / 1000);
  else snprintf(d, n, "%.1f kHz", hz / 1000.0);
}
static void codecTxt(char *d, size_t n) {
  size_t i;
  if (!strcmp(cam.codec, "opus")) { snprintf(d, n, "Opus"); return; }
  if (!strcmp(cam.codec, "vorbis")) { snprintf(d, n, "Vorbis"); return; }
  for (i = 0; i + 1 < n && cam.codec[i]; i++) d[i] = (char)toupper((unsigned char)cam.codec[i]);
  d[i] = 0;
}
// "c2.android.flac.decoder" -> "android.flac"
static void decoderTxt(char *d, size_t n) {
  const char *s = cam.decoder;
  char *f;
  if (!strncmp(s, "c2.", 3)) s += 3; else if (!strncmp(s, "OMX.", 4)) s += 4;
  snprintf(d, n, "%s", s[0] ? s : "—");
  f = strstr(d, ".decoder");
  if (f && !f[8] && f != d) *f = 0;
}
static Linha *mais(Passo *p, const char *rot) { Linha *l = &p->l[p->n++]; l->rot = rot; snprintf(l->val, sizeof l->val, "—"); return l; }
static void montar(void) {
  Passo *p = ps;
  Linha *l;
  char c[24], hz[24];
  memset(ps, 0, sizeof ps);
  codecTxt(c, sizeof c); khz(cam.hz, hz, sizeof hz);
  // Source
  p->tit = i18n("Fonte");
  p->est = !cam.codec[0] ? E_NADA : semPerdas() ? E_BOM : E_MUDA;
  p->arte = cam.origem == OR_USB ? "c_usb" : cam.origem == OR_SERVIDOR ? "c_server" : cam.origem == OR_APARELHO ? (cel() ? "c_fone" : "c_tv") : "c_nuvem";
  p->icone = cam.origem == OR_USB ? "aj_usb" : cam.origem == OR_SERVIDOR ? "aj_server" : cam.origem == OR_APARELHO ? (cel() ? "aj_smartphone" : "aj_tv") : "aj_cloud";
  if (!cam.ok) p->icone = "aj_music";
  if (!c[0]) snprintf(p->fato, sizeof p->fato, "—");
  else if (cam.bits > 0) snprintf(p->fato, sizeof p->fato, "%s · %d-bit", c, cam.bits);
  else if (cam.kbps > 0) snprintf(p->fato, sizeof p->fato, "%s · %d kbps", c, cam.kbps);
  else snprintf(p->fato, sizeof p->fato, "%s", c);
  l = mais(p, i18n("Taxa de amostragem")); snprintf(l->val, sizeof l->val, "%s", hz);
  l = mais(p, i18n("Canais de áudio"));
  if (cam.canais == 1) snprintf(l->val, sizeof l->val, "Mono");
  else if (cam.canais == 2) snprintf(l->val, sizeof l->val, "%s", i18n("Estéreo"));
  else if (cam.canais == 6 || cam.canais == 8) snprintf(l->val, sizeof l->val, "%d.1", cam.canais - 1);
  else if (cam.canais > 2) snprintf(l->val, sizeof l->val, "%d", cam.canais);
  l = mais(p, i18n("Vem de"));
  if (cam.ok) snprintf(l->val, sizeof l->val, "%s", cam.origem == OR_USB ? i18n("Pendrive USB") : cam.origem == OR_SERVIDOR ? i18n("Meu servidor") : cam.origem == OR_APARELHO ? i18n("Este aparelho") : cam.origem == OR_ADDON ? cam.addon : "YouTube Music");
  resumo[0] = 0;
  if (c[0]) {
    int k = snprintf(resumo, sizeof resumo, "%s", c);
    if (cam.bits > 0) k += snprintf(resumo + k, sizeof resumo - (size_t)k, " · %d-bit", cam.bits);
    if (cam.hz > 0) k += snprintf(resumo + k, sizeof resumo - (size_t)k, " · %s", hz);
    if (cam.kbps > 0) k += snprintf(resumo + k, sizeof resumo - (size_t)k, " · %d kbps", cam.kbps);
    if (cam.canais > 0) snprintf(resumo + k, sizeof resumo - (size_t)k, " · %s", p->l[1].val);
  }
  // Decoder
  p++; p->tit = i18n("Decodificador"); p->arte = "c_chip"; p->icone = "aj_cpu";
  if (cam.saiFloat) snprintf(p->fato, sizeof p->fato, "32-bit float PCM");
  else if (cam.saiBits > 0) snprintf(p->fato, sizeof p->fato, "%d-bit PCM", cam.saiBits);
  else snprintf(p->fato, sizeof p->fato, "—");
  l = mais(p, i18n("Decodificador")); if (cam.ok) decoderTxt(l->val, sizeof l->val);
  l = mais(p, i18n("Amostras"));
  if (cam.codec[0] && cam.saiBits > 0) {
    if (!semPerdas()) snprintf(l->val, sizeof l->val, "%s", i18n("Reconstruídas"));
    else if (cam.corta) snprintf(l->val, sizeof l->val, "24 → 16-bit");
    else if (cam.bits > 0) snprintf(l->val, sizeof l->val, "%s", i18n("Inalteradas"));
  }
  p->est = cam.saiBits <= 0 ? E_NADA : cam.corta ? E_MUDA : E_BOM;
  // Sound processing
  p++; p->tit = i18n("Processamento"); p->icone = "aj_sliders-vertical";
  { int mexe = cam.eq || cam.norm || cam.reamostra;
    p->arte = mexe ? "c_knob" : "c_knob0";
    p->est = !cam.ok ? E_NADA : mexe ? E_MUDA : E_BOM;
    snprintf(p->fato, sizeof p->fato, "%s", !cam.ok ? "—" : cam.eq ? i18n(someq_preset_nome(cam.eqPreset)) : cam.norm ? i18n("Normalizar volume") : cam.reamostra ? i18n("Reamostragem") : i18n("Nada adicionado")); }
  l = mais(p, i18n("Equalizador")); if (cam.ok) snprintf(l->val, sizeof l->val, "%s", cam.eq ? i18n(someq_preset_nome(cam.eqPreset)) : i18n("Desligado"));
  l = mais(p, i18n("Normalizar volume")); if (cam.ok) snprintf(l->val, sizeof l->val, "%s", cam.norm ? i18n("Ligado") : i18n("Desligado"));
  l = mais(p, i18n("Reamostragem"));
  if (cam.hz > 0 && cam.saiHz > 0) {
    if (cam.reamostra) { char s[24]; khz(cam.saiHz, s, sizeof s); snprintf(l->val, sizeof l->val, "%s → %s", hz, s); }
    else snprintf(l->val, sizeof l->val, "%s", i18n("Nenhuma"));
  }
  // Output
  p++; p->tit = i18n("Saída");
  { const char *q = cam.ok ? cam.disp : "";
    int fone = !strcmp(q, "bt") || !strcmp(q, "fone"), tv = !strcmp(q, "hdmi");
    p->arte = fone ? "c_cabeca" : tv ? "c_tv" : "c_alto";
    p->icone = fone ? "aj_headphones" : "aj_volume-2";
    snprintf(p->fato, sizeof p->fato, "%s", tv ? "TV / HDMI" : !strcmp(q, "bt") ? "Bluetooth" : !strcmp(q, "usb") ? "USB" : !strcmp(q, "fone") ? i18n("Fone com fio") : !strcmp(q, "alto") ? i18n("Alto-falante") : "—"); }
  l = mais(p, i18n("Taxa")); khz(cam.saiHz, l->val, sizeof l->val);
  l = mais(p, i18n("Profundidade de bits"));
  if (cam.saiFloat) snprintf(l->val, sizeof l->val, "32-bit float");
  else if (cam.saiBits > 0) snprintf(l->val, sizeof l->val, "%d-bit", cam.saiBits);
  p->est = cam.saiHz <= 0 ? E_NADA : cam.reamostra || cam.corta ? E_MUDA : E_BOM;
}

// --- colours ------------------------------------------------------------------------------
typedef struct { float alto[3], baixo[3], ac[3]; } Pal;
static const Pal AZUL = { { 0.075f, 0.157f, 0.247f }, { 0.027f, 0.063f, 0.102f }, { 0.561f, 0.737f, 1.0f } };
static Pal capa = { { 0.075f, 0.157f, 0.247f }, { 0.027f, 0.063f, 0.102f }, { 0.561f, 0.737f, 1.0f } }, pal;
static float lum(const float *c) { return c[0] * 0.30f + c[1] * 0.59f + c[2] * 0.11f; }
// White text goes over the page and dark text over the accent, whatever the cover is.
void lmcaminho_cores(const float alto[3], const float baixo[3], const float acento[3]) {
  float a = lum(alto), b = lum(baixo), c = lum(acento);
  for (int i = 0; i < 3; i++) {
    capa.alto[i] = alto[i] * (a > 0.27f ? 0.27f / a : 1.0f);
    capa.baixo[i] = baixo[i] * (b > 0.10f ? 0.10f / b : 1.0f);
    capa.ac[i] = c < 0.60f ? acento[i] + (1.0f - acento[i]) * (0.60f - c) / (1.0f - c) : acento[i];
  }
}
static Cor corF(const float *c) { return (Cor){ (int)(c[0] * 255.0f + 0.5f), (int)(c[1] * 255.0f + 0.5f), (int)(c[2] * 255.0f + 0.5f) }; }
static unsigned H4(float r, float g, float b, float a) {
  float v[4] = { r, g, b, a };
  unsigned o = 0;
  for (int i = 0; i < 4; i++) o = o << 8 | (unsigned)(anim_clamp(v[i], 0.0f, 1.0f) * 255.0f + 0.5f);
  return o;
}
static const float *corEst(int e) {
  static const float C[3][3] = { { 0.62f, 0.65f, 0.70f }, { 0.498f, 0.902f, 0.682f }, { 1.0f, 0.769f, 0.318f } };
  return C[e];
}
static const float *corNota(void) {
  static const float RUIM[3] = { 1.0f, 0.56f, 0.46f }, BR[3] = { 1, 1, 1 };
  if (aberto == 1) return BR;
  if (cam.nota < 0) return corEst(E_NADA);
  if (cam.nota >= 80) return aberto == 2 ? pal.ac : corEst(E_BOM);
  return cam.nota >= 55 ? corEst(E_MUDA) : RUIM;
}
static void degV(GfxRect r, float raio, unsigned a, unsigned b) { const float p[2] = { 0, 1 }; const unsigned c[2] = { a, b }; gfx_degrade(r, raio, 0, 2, p, c); }
static void fundo(void) {
  GfxRect t = { 0, 0, LW, LH };
  const float p[3] = { 0.0f, 0.45f, 1.0f }, *a = pal.alto, *b = pal.baixo;
  float g = fmaxf(LW, LH), m = aberto == 3 ? 0.55f : 0.16f;
  const unsigned c[3] = { H4(a[0], a[1], a[2], 1), H4(b[0] + (a[0] - b[0]) * m, b[1] + (a[1] - b[1]) * m, b[2] + (a[2] - b[2]) * m, 1), H4(b[0], b[1], b[2], 1) };
  gfx_cor(t, 0, b[0], b[1], b[2], 1.0f);
  gfx_degrade(t, 0, 0, 3, p, c);
  if (simples()) return;
  if (aberto == 3) gfx_luz_canto(t, 0, LW * 0.5f, LH * 0.38f, g * 0.42f, 1, 1, 1, 0.10f);
  else if (aberto == 2) gfx_luz_canto(t, 0, LW * 0.16f, 0, g * 0.55f, pal.ac[0] * 0.5f, pal.ac[1] * 0.5f, pal.ac[2] * 0.5f, 0.34f);
}

// --- pieces ---------------------------------------------------------------------------------
// The level of the song, left and right, 0..1, as it is heard (lmnivel.h). Unknown: the needles rest.
static int niveis(float *l, float *r) {
  static float v[2]; static Uint32 em;
  Uint32 t = SDL_GetTicks();
  float dt = em ? fminf(0.1f, (float)(t - em) / 1000.0f) : 0.0f;
  LmNivel n;
  int sei = lmus_estado() == LM_TOCANDO && lmnivel_ler(t, &n);
  em = t;
  for (int i = 0; i < 2; i++) { float m = sei ? (i ? n.dir : n.esq) : 0.0f; v[i] += (m - v[i]) * fminf(1.0f, dt * (m > v[i] ? 18.0f : 6.5f)); }
  *l = v[0]; *r = v[1];
  return sei;
}

static void TR(TxtEstilo e, const char *s, float xr, float y, float lim, Cor c) {
  TxtLinha l = txt_linha_corta(e, s, c.r, c.g, c.b, 255, lim);
  txt_desenhar_alpha(l, xr - (float)l.w, y, 1.0f);
}
// A picture of art/lm, with its own transparency. GFX_ARTE is one of the programs every box
// has (gfx_logo needs one built on demand and draws nothing without it) and it never crops.
void lmcaminho_arte(const char *nome, char *dst, unsigned n) {
  static int png = -1;
  char rel[64];
  if (png < 0) {
    FILE *f;
    gfx_arte_caminho("lm/base.webp", dst, n);
    f = fopen(dst, "rb");
    png = !f;
    if (f) fclose(f);
  }
  snprintf(rel, sizeof rel, "lm/%s.%s", nome, png ? "png" : "webp");
  gfx_arte_caminho(rel, dst, n);
}
static int objeto(const char *n, float x, float y, float w, float h) {
  char p[1100];
  GLuint t;
  lmcaminho_arte(n, p, sizeof p);
  t = tex_obter_larg(p, w);
  if (!t) return 0;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect((GfxRect){ x, y, w, h }, t, GFX_ARTE, 0, 0, 0, 0, 1, 1, 1, 1);
  return 1;
}
static void capaArte(float x, float y, float d, float raio) {
  char b[640] = "", u[700];
  const LtItem *it = &cam.it;
  const char *url = it->capa;
  GfxRect r = { x, y, d, d };
  GLuint t = 0;
  if (!cam.ok) url = "";
  else if (lmus_id_local(it->id)) url = lmstudio_lib_capa_url(it->id, b, sizeof b) ? b : "";
  else if (!url[0] && lmaddon_eh(it->id)) { lmaddon_capa(it->id, b, sizeof b); url = b; }
  else if (!url[0] && it->id[0]) { snprintf(b, sizeof b, "https://i.ytimg.com/vi/%s/mqdefault.jpg", it->id); url = b; }
  if (url[0]) t = lmcapa_tex(url, d, u, sizeof u);
  if (t) {
    gfx_tex_aspect_atual = tex_aspecto(u); gfx_card_forcar_cover_atual = 1.0f;
    gfx_rect(r, t, GFX_CARD, 0, 0, 0, ra(r, raio), 1, 1, 1, 1);
    gfx_card_forcar_cover_atual = 0.0f; gfx_tex_aspect_atual = 0.0f;
  } else { gfx_cor(r, ra(r, raio), 1, 1, 1, 0.10f); IC("aj_music", x + d * 0.32f, y + d * 0.32f, d * 0.36f, C3); }
}
static void musica(char *d, size_t n) {
  char a[160], *t;
  snprintf(a, sizeof a, "%s", cam.it.canal);
  t = strstr(a, " - Topic");
  if (t && !t[8]) *t = 0;
  if (!cam.ok) snprintf(d, n, "%s", i18n("Nada tocando"));
  else snprintf(d, n, "%s%s%s", cam.it.titulo, a[0] ? " · " : "", a);
}
// Three quarters of a turn, round at both ends, with the score in the middle.
static void pontaArco(GfxRect r, float esp, float volta, const float *c, float a) {
  float t = volta * 6.2831853f, q = (r.w - esp) * 0.5f;
  gfx_cor((GfxRect){ r.x + r.w * 0.5f + sinf(t) * q - esp * 0.5f, r.y + r.w * 0.5f - cosf(t) * q - esp * 0.5f, esp, esp }, 0.5f, c[0], c[1], c[2], a);
}
static void anelNota(float x, float y, float d) {
  GfxRect r = { x, y, d, d };
  const float *c = corNota();
  float esp = d * 0.092f, v = anim_clamp((float)cam.nota / 100.0f, 0.0f, 1.0f);
  TxtEstilo e = E(d / U * 0.37f, 1);
  char t[8] = "—";
  gfx_arco(r, esp, 0.625f, 0.75f, 1, 1, 1, 0.13f);
  if (cam.nota > 0) {
    gfx_arco(r, esp, 0.625f, 0.75f * v, c[0], c[1], c[2], 1.0f);
    pontaArco(r, esp, 0.625f, c, 1.0f); pontaArco(r, esp, 0.625f + 0.75f * v, c, 1.0f);
  }
  if (cam.nota >= 0) snprintf(t, sizeof t, "%d", cam.nota);
  TC(e, t, x + d * 0.5f, y + d * 0.5f - altE(e) * 0.5f, d, C1);
}
static void cartao(GfxRect r, float px) {
  const float *a = pal.alto, *b = pal.baixo;
  float k = ra(r, px);
  if (aberto == 1) { gfx_cor(r, k, 1, 1, 1, 0.055f); gfx_vidro_aro(r, k, 1.4f, 1, 1, 1, 0.11f); return; }
  if (aberto == 2) {
    degV(r, px * U, H4(b[0] + a[0] * 0.42f + 0.02f, b[1] + a[1] * 0.42f + 0.02f, b[2] + a[2] * 0.42f + 0.02f, 1), H4(b[0] * 1.3f + 0.015f, b[1] * 1.3f + 0.015f, b[2] * 1.3f + 0.015f, 1));
    gfx_vidro_aro(r, k, 1.4f, pal.ac[0], pal.ac[1], pal.ac[2], 0.20f);
    return;
  }
  degV(r, px * U, H4(b[0] * 0.5f + 0.20f, b[1] * 0.5f + 0.20f, b[2] * 0.5f + 0.21f, 0.68f), H4(b[0] * 0.5f + 0.09f, b[1] * 0.5f + 0.09f, b[2] * 0.5f + 0.10f, 0.66f));
  gfx_vidro_aro(r, k, 1.4f, 1, 1, 1, 0.16f);
}
// A label and its value on one line. Long words shrink together, then the longer one is cut.
static float linha(const Linha *l, float x, float y, float w, float px, int meio) {
  float g = X(10), lw, vw, h = altE(E(px, 1));
  if (meio) {                                // V1 on a TV: centred, "Label · value"
    char t[200];
    snprintf(t, sizeof t, "%s · %s", l->rot, l->val);
    TC(cabe(px, px * 0.8f, 0, t, w), t, x + w * 0.5f, y, w, C2);
    return h;
  }
  while (px > 11.0f && larg(E(px, 0), l->rot) + larg(E(px, 1), l->val) + g > w) px -= 0.5f;
  lw = larg(E(px, 0), l->rot); vw = larg(E(px, 1), l->val);
  if (lw + vw + g > w) { if (vw > w * 0.58f) vw = fmaxf(w * 0.58f, w - g - lw); lw = w - g - vw; }
  T(E(px, 0), l->rot, x, y + (h - altE(E(px, 0))) * 0.5f, lw + 1.0f, C3);
  TR(E(px, 1), l->val, x + w, y + (h - altE(E(px, 1))) * 0.5f, vw + 1.0f, C1);
  return h;
}
// V1: the bars of the song, from low to high. The eight measured bands, joined by a soft line; a bar
// differs a little from its neighbour so that the row reads as sound. Not known: short and still.
static void espectro(float x, float y, float w, float h, int nb) {
  static float v[LMNIVEL_FAIXAS]; static Uint32 em;
  Uint32 t = SDL_GetTicks();
  float dt = em ? fminf(0.1f, (float)(t - em) / 1000.0f) : 0.0f, passo = w / (float)nb, e = passo * 0.62f;
  LmNivel n;
  int sei = lmus_estado() == LM_TOCANDO && pa_nivel() != PA_PARADO && lmnivel_ler(t, &n);
  const float *a = pal.ac;
  em = t;
  for (int i = 0; i < LMNIVEL_FAIXAS; i++) { float m = sei ? n.faixa[i] : 0.0f; v[i] += (m - v[i]) * fminf(1.0f, dt * (m > v[i] ? 22.0f : 7.0f)); }
  for (int i = 0; i < nb; i++) {
    float p = ((float)i + 0.5f) / (float)nb * (float)(LMNIVEL_FAIXAS - 1), f = p - floorf(p), k, r;
    int j = (int)p, z = j + 1 < LMNIVEL_FAIXAS ? j + 1 : j;
    f = f * f * (3.0f - 2.0f * f);
    r = sinf((float)i * 12.9898f) * 43758.547f; r -= floorf(r);
    k = (v[j] + (v[z] - v[j]) * f) * (0.58f + 0.42f * r);
    k = fmaxf(e, h * (0.05f + 0.95f * k));
    degV((GfxRect){ x + passo * (float)i + (passo - e) * 0.5f, y + h - k, e, k }, 0.5f, H4(a[0], a[1], a[2], 1), H4(a[0], a[1], a[2], 0.34f));
  }
}
// V1: left and right in small blocks, with the real level (dB of the whole scale, as lmnivel.c measures it).
static void medidores(float x, float y, float w) {
  static float pico[2]; static Uint32 em;
  Uint32 t = SDL_GetTicks();
  float v[2], dt = em ? fminf(0.1f, (float)(t - em) / 1000.0f) : 0.0f, lb = X(24), rb = X(74), l = w - lb - rb, passo;
  int nb = (int)(l / X(10)), sei = niveis(&v[0], &v[1]);
  TxtEstilo e = E(13, 1);
  if (nb < 8) return;
  em = t; passo = l / (float)nb;
  for (int i = 0; i < 2; i++) {
    float cy = y + X(26) * (float)i; char d[16];
    int on = (int)(v[i] * (float)nb + 0.5f), pk;
    pico[i] = fmaxf(v[i], pico[i] - dt * 0.35f); pk = (int)(pico[i] * (float)nb + 0.5f) - 1;
    T(e, i ? "R" : "L", x, cy - altE(e) * 0.5f, lb, C2);
    for (int k = 0; k < nb; k++) {
      int c = k < on || (k == pk && pk > 0);
      gfx_cor((GfxRect){ x + lb + passo * (float)k, cy - X(4), passo - X(3), X(8) }, 0.25f, c ? pal.ac[0] : 1, c ? pal.ac[1] : 1, c ? pal.ac[2] : 1, c ? 1.0f : 0.13f);
    }
    if (sei && v[i] > 0.01f) snprintf(d, sizeof d, "%.0f dB", v[i] * 34.0f - 38.0f); else snprintf(d, sizeof d, "\xe2\x80\x94");
    TR(e, d, x + w, cy - altE(e) * 0.5f, rb - X(6), C2);
  }
}
static void bolinha(float x, float cy, int est) {
  const float *c = corEst(est);
  float d = X(8);
  if (!simples()) gfx_cor((GfxRect){ x - d * 0.45f, cy - d * 0.95f, d * 1.9f, d * 1.9f }, 0.5f, c[0], c[1], c[2], 0.20f);
  gfx_cor((GfxRect){ x, cy - d * 0.5f, d, d }, 0.5f, c[0], c[1], c[2], 1.0f);
}
static void circulo(const char *ic, float x, float y, float d) {   // the icon of a step, V1 and V2
  static const Cor PRETO = { 7, 16, 26 };
  GfxRect r = { x, y, d, d };
  if (aberto == 1) {
    float f = d * 0.13f, h = d + f * 2.0f;
    GfxRect q = { x - f, y - f, h, h };
    gfx_cor(q, 0.5f, pal.baixo[0], pal.baixo[1], pal.baixo[2], 1.0f);
    gfx_anel(q, 0.5f, X(1.5f), 1, 1, 1, 0.20f);
    gfx_cor(r, 0.5f, 0.957f, 0.969f, 0.984f, 1.0f);
  } else gfx_cor(r, 0.5f, pal.ac[0], pal.ac[1], pal.ac[2], 1.0f);
  IC(ic, x + d * 0.27f, y + d * 0.27f, d * 0.46f, PRETO);
}
// --- the line that joins the steps: still. While the song plays a small light walks along it.
static float ondaY(float t, float amp, int j) {
  float q = sinf(t * 12.566f), e = (0.40f + 0.60f * q * q) * fminf(1.0f, fminf(t, 1.0f - t) * 12.0f);
  return amp * e * (sinf(t * 17.0f + (float)j * 0.42f) * 0.6f + sinf(t * 29.0f - (float)j * 0.3f) * 0.4f) * (1.0f - (float)j * 0.24f);
}
static void corOnda(float t, float *o) {      // the accent at the ends, the colour of each step on the way
  const float *c[6] = { pal.ac, corEst(ps[0].est), corEst(ps[1].est), corEst(ps[2].est), corEst(ps[3].est), pal.ac };
  float p = anim_clamp(t, 0.0f, 0.9999f) * 5.0f;
  int i = (int)p;
  for (int k = 0; k < 3; k++) o[k] = c[i][k] + (c[i + 1][k] - c[i][k]) * (p - (float)i);
}
static int anda(void) { return lmus_estado() == LM_TOCANDO && !simples(); }
static float passeio(void) { return (float)(agoraP % 5200u) / 5200.0f; }
static void luz(float x, float y, const float *c) {
  static const float D[3] = { 26, 15, 7 }, A[3] = { 0.14f, 0.30f, 1.0f };
  for (int i = 0; i < 3; i++) {
    float d = X(D[i]), b = i == 2 ? 1.0f : 0.0f;
    gfx_cor((GfxRect){ x - d * 0.5f, y - d * 0.5f, d, d }, 0.5f, fmaxf(c[0], b), fmaxf(c[1], b), fmaxf(c[2], b), A[i]);
  }
}
#define ONDA_N 100
static void onda(float x0, float x1, float yc, float amp) {
  float w = x1 - x0, c[3];
  if (simples()) {                           // one quad
    float p[6]; unsigned k[6];
    for (int i = 0; i < 6; i++) { p[i] = (float)i / 5.0f; corOnda(p[i], c); k[i] = H4(c[0], c[1], c[2], 0.9f); }
    for (int i = 0; i < 2; i++) gfx_degrade((GfxRect){ x0 + w * 0.6f * (float)i, yc - X(1.5f), w * (i ? 0.4f : 0.6f), X(3) }, 0, 1, i ? 3 : 4,
                                            i ? (const float[]){ 0, 0.5f, 1 } : (const float[]){ 0, 0.3333f, 0.6667f, 1 }, i ? k + 3 : k);
    return;
  }
  // j = 3 is the soft glow, 2 and 1 the thin threads, 0 the line itself.
  for (int j = 3; j >= 0; j--) for (int i = 0, n = j ? 44 : ONDA_N; i < n; i++) {
    float ta = (float)i / (float)n, tb = (float)(i + 1) / (float)n, xa = x0 + w * ta, xb = x0 + w * tb, ya = yc + ondaY(ta, amp, j % 3), yb = yc + ondaY(tb, amp, j % 3);
    float L = hypotf(xb - xa, yb - ya), e = X(j == 3 ? 22 : j ? 1.1f : 2.6f), so = j ? 0.0f : e * 0.5f;   // round ends meet on the joint
    corOnda((ta + tb) * 0.5f, c);
    gfx_girar(atan2f(yb - ya, xb - xa), xa, ya);
    if (j == 3) {
      const float p[3] = { 0, 0.5f, 1 };
      const unsigned k[3] = { H4(c[0], c[1], c[2], 0.0f), H4(c[0], c[1], c[2], 0.15f), H4(c[0], c[1], c[2], 0.0f) };
      gfx_degrade((GfxRect){ xa, ya - e * 0.5f, L, e }, 0, 0, 3, p, k);
    } else gfx_cor((GfxRect){ xa - so, ya - e * 0.5f, L + so * 2.0f, e }, j ? 0.0f : 0.5f, c[0], c[1], c[2], j ? 0.44f - 0.12f * (float)j : 1.0f);
    gfx_sem_girar();
  }
  if (anda()) { float t = passeio(); corOnda(t, c); luz(x0 + w * t, yc + ondaY(t, amp, 0), c); }
}
static void trilho(float x, float y0, float y1) {      // the same line, upright, on a phone
  const float p[3] = { 0, 0.5f, 1 }, *a = aberto == 1 ? pal.ac : corEst(ps[0].est), *m = aberto == 1 ? corNota() : corEst(ps[2].est), *f = aberto == 1 ? pal.ac : corEst(ps[3].est);
  const unsigned k[3] = { H4(a[0], a[1], a[2], 1), H4(m[0], m[1], m[2], 1), H4(f[0], f[1], f[2], 1) };
  gfx_degrade((GfxRect){ x - X(1.5f), y0, X(3), y1 - y0 }, 0, 0, 3, p, k);
  if (anda()) luz(x, y0 + (y1 - y0) * passeio(), m);
}

// The VU board of V2. Its picture is 7.4 x 2.5 units, centre 0,0, y up; the needles are drawn here.
static float altVU(float w) { return w * 2.5f / 7.4f; }
static void vus(float x, float y, float w) {
  float u = w / 7.4f, v[2], cx = x + w * 0.5f, cy = y + altVU(w) * 0.5f;
  if (!objeto("vus", x, y, w, altVU(w))) return;
  niveis(&v[0], &v[1]);
  for (int i = 0; i < 2; i++) {
    float px = cx + (i ? 1.72f : -1.72f) * u, py = cy + (-0.02f + 0.62f * 1.55f) * u, L = 0.94f * 1.55f * u, r0 = 0.27f * u, e = fmaxf(1.5f, 0.022f * u);
    gfx_girar((-40.0f + 80.0f * anim_clamp(v[i], 0.0f, 1.0f)) * 0.0174533f, px, py);
    gfx_cor((GfxRect){ px - e * 0.5f, py - L, e, L - r0 }, 0.0f, 0.09f, 0.07f, 0.06f, 1.0f);
    gfx_sem_girar();
  }
}
void lmcaminho_vus(float x, float y, float w) { vus(x, y, w); }
// The round X of a phone; on a TV only V1 shows its button.
static void botaoX(float xr, float y) {
  float d = X(44);
  GfxRect r = { xr - d, y, d, d };
  gfx_cor(r, 0.5f, 1, 1, 1, 0.13f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.18f);
  IC("aj_x", r.x + d * 0.29f, y + d * 0.29f, d * 0.42f, C1);
  item(I_FECHA, r);
}
static float botaoFechar(float xr, float y) {
  static const Cor PRETO = { 11, 13, 18 };
  const char *s = i18n("Fechar");
  TxtEstilo e = cabe(16, 12, 1, s, X(160));
  float tw = fminf(larg(e, s), X(160)), is = X(19), w = tw + is + X(52), h = X(46);
  GfxRect r = { xr - w, y, w, h };
  gfx_cor(r, 0.5f, 1, 1, 1, 1.0f);
  gfx_anel_fora(r, 0.5f, X(2.5f), X(3), 1, 1, 1, 0.96f);
  IC("aj_x", r.x + X(20), y + (h - is) * 0.5f, is, PRETO);
  T(e, s, r.x + X(20) + is + X(10), y + (h - altE(e)) * 0.5f, tw + 2.0f, PRETO);
  item(I_FECHA, r);
  return w;
}
static float cartaoDica(float x, float y, float w, float h) {        // h 0 = as tall as its text; returns the height
  char d[420];
  const char *t = dica(d, sizeof d);
  float p = X(16), hp;
  TxtEstilo e1 = E(14.5f, 1), e2 = E(14, 0);
  if (!t[0]) return 0.0f;
  if (h > 0.0f) { float px = 14.0f; while (px > 11.5f && altE(e1) + X(5) + altP(E(px, 0), d, w - X(40), 4) > h - X(16)) px -= 0.5f; e2 = E(px, 0); }
  hp = altP(e2, d, w - X(40), h > 0.0f ? 3 : 6);
  if (h <= 0.0f) h = p * 2.0f + altE(e1) + X(5) + hp;
  cartao((GfxRect){ x, y, w, h }, 22);
  p = (h - altE(e1) - X(5) - hp) * 0.5f;
  T(cabe(14.5f, 11, 1, t, w - X(40)), t, x + X(20), y + p, w - X(40), C1);
  P(e2, d, x + X(20), y + p + altE(e1) + X(5), w - X(40), C2, 3 + (cel() ? 3 : 0));
  return h;
}
static float cartaoResumo(float x, float y, float w, float h) {      // V3: the song in one line
  const char *q = hiRes() ? "Hi-Res Lossless" : semPerdas() ? i18n("Sem perdas") : cam.kbps >= 160 ? i18n("Alta qualidade") : i18n("Comprimido");
  const char *s = resumo;
  char t[160];
  TxtEstilo e1, e2;
  float a;
  if (!s[0]) return 0.0f;
  snprintf(t, sizeof t, "%s · %s", i18n("Fonte"), q); q = t;      // the song itself, whatever happens to it later
  e1 = cabe(20, 14, 1, q, w - X(40)); e2 = cabe(14, 11, 0, s, w - X(40));
  a = altE(e1) + X(4) + altE(e2);
  if (h <= 0.0f) h = a + X(32);
  cartao((GfxRect){ x, y, w, h }, 22);
  T(e1, q, x + X(20), y + (h - a) * 0.5f, w - X(40), C1);
  T(e2, s, x + X(20), y + (h + a) * 0.5f - altE(e2), w - X(40), C2);
  return h;
}

// --- the page of a TV --------------------------------------------------------------------------
static void tvPasso(const Passo *p, float x, float y, float w, float h) {
  float pad = X(aberto == 1 ? 6 : 19), yy, iw = w - pad * 2.0f, cx = x + w * 0.5f;
  TxtEstilo el, ef;
  if (aberto == 1) {
    int som = lmnivel_ha();                  // with the bars above there is less room
    float d = X(som ? 66 : 84);
    circulo(p->icone, cx - d * 0.5f, y, d);
    yy = y + d + X(som ? 20 : 26);
    el = cabe(16, 12, 1, p->tit, iw); TC(el, p->tit, cx, yy, iw, corF(pal.ac)); yy += altE(el) + X(4);
    ef = cabe(28, 17, 1, p->fato, iw); TC(ef, p->fato, cx, yy, iw, C1); yy += altE(E(28, 1)) + X(som ? 8 : 12);
    for (int i = 0; i < p->n; i++) yy += linha(&p->l[i], x + pad, yy, iw, som ? 15 : 16, 1) + X(som ? 4 : 6);
    return;
  }
  cartao((GfxRect){ x, y, w, h }, 23);
  if (aberto == 2) {
    float d = X(38);
    circulo(p->icone, x + pad, y + X(17), d);
    el = cabe(14.5f, 11, 1, p->tit, iw - d - X(11));
    T(el, p->tit, x + pad + d + X(11), y + X(17) + (d - altE(el)) * 0.5f, iw - d - X(11), corF(pal.ac));
    yy = y + X(17) + d + X(11);
  } else {
    el = cabe(13.5f, 11, 1, p->tit, iw - X(16));
    bolinha(x + pad, y + X(17) + altE(el) * 0.5f, p->est);
    T(el, p->tit, x + pad + X(16), y + X(17), iw - X(16), C2);
    yy = y + X(17) + altE(el) + X(6);
  }
  ef = cabe(aberto == 2 ? 21 : 24, 15, 1, p->fato, iw);
  T(ef, p->fato, x + pad, yy, iw, C1);
  yy += altE(E(aberto == 2 ? 21 : 24, 1)) + X(9);
  for (int i = 0; i < p->n; i++) yy += linha(&p->l[i], x + pad, yy, iw, 13.5f, 0) + X(6);
}
static void telaTV(void) {
  float x0 = X(56) + ajustes_rail_largura_fixa(), x1 = LW - X(56), w = x1 - x0, g = X(20), pw, meio;
  float xt = ilha_limite_dir(X(26), X(112), X(22), x1);   // the right end of the header: clear of the clock
  char mu[400];
  const char *tit = i18n("Caminho do áudio"), *ver = veredito(), *mot = motivo();
  musica(mu, sizeof mu);
  if (aberto == 1) {
    int som = lmnivel_ha();
    float bw = botaoFechar(xt, X(53)), lx = x0 + X(90), lim = xt - bw - X(30) - lx, y, yp = X(som ? 312 : 196);
    TxtEstilo e = E(30, 1), n = E(46, 1);
    pw = w / 4.0f;
    capaArte(x0, X(40), X(72), 14);
    T(e, tit, lx, X(43), lim, C1);
    T(E(16, 0), mu, lx, X(43) + altE(e) + X(2), lim, C2);
    if (som) espectro(x0, X(146), w, X(126), 72);
    y = yp + X(som ? 33 : 42);
    { const float p[3] = { 0, 0.5f, 1 }; const float *a = pal.ac;
      const unsigned k[3] = { H4(a[0], a[1], a[2], 1), 0xFFFFFFFFu, H4(a[0], a[1], a[2], 1) };
      float xa = x0 + pw * 0.5f, xb = x1 - pw * 0.5f;
      if (!simples()) {
        const unsigned h[3] = { H4(a[0], a[1], a[2], 0), H4(a[0], a[1], a[2], 0.26f), H4(a[0], a[1], a[2], 0) };
        gfx_degrade((GfxRect){ xa, y - X(14), xb - xa, X(28) }, 0, 0, 3, p, h);
      }
      gfx_degrade((GfxRect){ xa, y - X(1.5f), xb - xa, X(3) }, 0, 1, 3, p, k);
      if (anda()) luz(xa + (xb - xa) * passeio(), y, a); }
    for (int i = 0; i < 4; i++) tvPasso(&ps[i], x0 + pw * (float)i, yp, pw, 0);
    { GfxRect r = { x0, X(566), w, X(110) };
      char d[420], nb[8] = "—";
      const char *t = dica(d, sizeof d);
      float mw = som ? X(330) : 0.0f, xf = x1 - (som ? mw + X(28) + X(26) : 0.0f);      // where the texts end: the meters come after
      float nw, m = x0 + (xf - x0) * (som ? 0.54f : 0.5f), cy = r.y + r.h * 0.5f, lx2, l2;
      TxtEstilo e1 = E(19, 1), e2;
      if (cam.nota >= 0) snprintf(nb, sizeof nb, "%d", cam.nota);
      nw = larg(n, nb);
      cartao(r, 22);
      if (som) medidores(x1 - X(28) - mw, cy - X(13), mw);
      T(n, nb, x0 + X(28), cy - altE(n) * 0.5f, nw + 2.0f, C1);
      lx2 = x0 + X(28) + nw + X(24); l2 = (t[0] ? m - X(24) : xf - X(28)) - lx2;
      e2 = E(14.5f, 0);
      { float h2 = altP(e2, mot, l2, 2), yy = cy - (altE(e1) + X(3) + h2) * 0.5f;
        T(cabe(19, 13, 1, ver, l2), ver, lx2, yy, l2, C1);
        P(e2, mot, lx2, yy + altE(e1) + X(3), l2, C2, 2); }
      if (t[0]) {
        float l3 = xf - (som ? 0.0f : X(28)) - m, px = 14.0f, h3, yy;
        while (px > 11.5f && altE(E(14.5f, 1)) + X(4) + altP(E(px, 0), d, l3, 5) > r.h - X(18)) px -= 0.5f;
        h3 = altP(E(px, 0), d, l3, 4); yy = cy - (altE(E(14.5f, 1)) + X(4) + h3) * 0.5f;
        gfx_cor((GfxRect){ m - X(12), r.y + X(22), X(1), r.h - X(44) }, 0, 1, 1, 1, 0.14f);
        T(E(14.5f, 1), t, m + X(12), yy, l3 - X(12), corF(pal.ac));
        P(E(px, 0), d, m + X(12), yy + altE(E(14.5f, 1)) + X(4), l3 - X(12), C2, 4);
      } }
    return;
  }
  pw = (w - g * 3.0f) / 4.0f;
  meio = x0 + w * 0.5f;
  if (aberto == 2) {
    TxtEstilo e = E(25, 1), eb = E(12.5f, 1);
    float tw = fminf(larg(e, tit), w * 0.4f), sw = larg(eb, "Studio") + X(24), y = X(34) + X(22), cw = w * 0.30f, mw;
    GfxRect c = { x0, X(108), cw, X(282) };
    IC("aj_disc-3", x0, y - X(15), X(30), corF(pal.ac));
    T(e, tit, x0 + X(44), y - altE(e) * 0.5f, w * 0.4f, C1);
    gfx_cor((GfxRect){ x0 + X(58) + tw, y - X(13), sw, X(26) }, 0.5f, pal.ac[0], pal.ac[1], pal.ac[2], 1.0f);
    T(eb, "Studio", x0 + X(58) + tw + X(12), y - altE(eb) * 0.5f, sw, (Cor){ 6, 30, 24 });
    capaArte(xt - X(44), X(34), X(44), 10);
    mw = xt - X(58) - (x0 + X(58) + tw + sw + X(30));
    TR(E(15, 0), mu, xt - X(58), y - altE(E(15, 0)) * 0.5f, mw, C2);
    cartao(c, 28);
    anelNota(x0 + X(24), c.y + X(24), X(120));
    { float lx = x0 + X(162), lim = x0 + cw - X(18) - lx, px;
      TxtEstilo ev = cabe(25, 14, 1, ver, lim);
      float hh = altE(E(14, 1)) + X(3) + altE(ev), yy = c.y + X(24) + (X(120) - hh) * 0.5f;
      T(cabe(14, 11, 1, i18n("Fidelidade"), lim), i18n("Fidelidade"), lx, yy, lim, C3);
      T(ev, ver, lx, yy + altE(E(14, 1)) + X(3), lim, C1);
      px = 15.0f;
      while (px > 12.0f && altP(E(px, 0), mot, cw - X(48), 6) > X(104)) px -= 0.5f;
      P(E(px, 0), mot, x0 + X(24), c.y + X(162), cw - X(48), C2, 5); }
    { float vw = fminf(x1 + X(8) - (x0 + cw + X(8)), X(840)), vh = altVU(vw); vus(x0 + cw + X(8) + (x1 + X(8) - x0 - cw - X(8) - vw) * 0.5f, X(108) + (X(282) - vh) * 0.5f, vw); }
    onda(x0 + X(30), x1 - X(30), X(432), X(30));
    for (int i = 0; i < 4; i++) tvPasso(&ps[i], x0 + (pw + g) * (float)i, X(442), pw, X(190));
    { char d[420], s[520];
      const char *t = dica(d, sizeof d);
      if (t[0]) { TxtEstilo q; snprintf(s, sizeof s, "%s: %s", t, d); q = cabe(14, 12, 0, s, w); if (larg(q, s) <= w) TC(q, s, meio, X(652), w, C3); else P(q, s, x0, X(646), w, C3, 2); } }
    return;
  }
  { float d = X(86), rx = xt - d - X(16), lx = x0 + X(80), vw = fmaxf(larg(E(25, 1), ver), larg(E(14, 0), mot)), lim;
    const float *cn = corNota();
    TxtEstilo e = E(28, 1), em;
    vw = fminf(vw, w * 0.46f); lim = rx - vw - X(30) - lx;
    capaArte(x0, X(30), X(64), 12);
    T(e, tit, lx, X(33), lim, C1);
    T(E(15, 0), mu, lx, X(33) + altE(e) + X(2), lim, C2);
    TR(cabe(25, 15, 1, ver, vw + 2.0f), ver, rx, X(35), vw + 2.0f, corF(cn));
    em = cabe(14, 11, 0, mot, vw + 2.0f);
    TR(em, mot, rx, X(35) + altE(E(25, 1)) + X(4), vw + 2.0f, C2);
    anelNota(xt - d, X(26), d); }
  onda(0, LW, X(262), X(66));
  for (int i = 0; i < 4; i++) {
    float x = x0 + (pw + g) * (float)i, d = fminf(X(262), pw * 0.95f);
    if (!objeto(ps[i].arte, x + (pw - d) * 0.5f, X(118) + (X(262) - d) * 0.5f, d, d)) IC(ps[i].icone, x + pw * 0.5f - X(36), X(226), X(72), C2);
    tvPasso(&ps[i], x, X(392), pw, X(180));
  }
  { char d[420];
    int tem = dica(d, sizeof d)[0] != 0;
    float m = (w - g) * 0.5f;
    if (tem) cartaoDica(x0, X(592), m, X(92));
    cartaoResumo(tem ? x0 + m + g : x0, X(592), m, X(92)); }
}

// --- the page of a phone or a tablet ---------------------------------------------------------------
static float altPasso(int linhas) {
  float l = altE(E(13, 1)), n = (float)linhas;
  if (aberto == 2) return X(26) + altE(E(18, 1)) + (l + X(3)) * n;
  if (aberto == 1) return l + altE(E(20, 1)) + X(1) + (l + X(2)) * n + X(16);
  return X(20) + l + X(3) + altE(E(20, 1)) + X(1) + (l + X(3)) * n;
}
static void celPasso(const Passo *p, float x, float y, float w, float h, int linhas) {
  float sobra = aberto == 1 ? 0.0f : fmaxf(0.0f, (h - altPasso(linhas)) * 0.5f);
  int b = p == &ps[2] && cam.reamostra && !cam.norm ? 2 : 1;    // two rows fit: the one that says something
  float lx, lw, yy, lh = altE(E(13, 1));
  TxtEstilo e;
  if (aberto == 1) { float d = X(50); circulo(p->icone, x + X(6), y + X(4), d); lx = x + X(6) + d + X(18); lw = x + w - X(4) - lx; yy = y; }
  else {
    cartao((GfxRect){ x, y, w, h }, 21);
    if (aberto == 2) { circulo(p->icone, x + X(14), y + X(14) + sobra, X(38)); lx = x + X(66); yy = y + X(13) + sobra; }
    else { float d = X(w < X(300) ? 76 : 92); if (!objeto(p->arte, x + X(6), y + (h - d) * 0.5f, d, d)) IC(p->icone, x + X(6) + d * 0.3f, y + (h - d * 0.4f) * 0.5f, d * 0.4f, C2); lx = x + X(14) + d; yy = y + X(10) + sobra; }
    lw = x + w - X(15) - lx;
  }
  if (aberto == 2) {                         // the fact on the left, the name of the step on the right
    float k = 1.0f, tw, fw;
    TxtEstilo et = E(13, 1);
    e = E(18, 1);
    while (k > 0.68f && larg(et, p->tit) + larg(e, p->fato) + X(10) > lw) { k -= 0.04f; et = E(fmaxf(10.0f, 13.0f * k), 1); e = E(18.0f * k, 1); }
    tw = fminf(larg(et, p->tit), lw * 0.42f); fw = lw - tw - X(10);
    T(e, p->fato, lx, yy + (altE(E(18, 1)) - altE(e)) * 0.5f, fw, C1);
    TR(et, p->tit, lx + lw, yy + (altE(E(18, 1)) - altE(et)) * 0.5f, tw + 2.0f, corF(pal.ac));
    yy += altE(E(18, 1)) + X(3);
  } else {
    float s = aberto == 3 ? X(15) : 0.0f;
    e = cabe(13, 10.5f, 1, p->tit, lw - s);
    if (s > 0.0f) bolinha(lx, yy + lh * 0.5f, p->est);
    T(e, p->tit, lx + s, yy, lw - s, aberto == 1 ? corF(pal.ac) : C2);
    yy += lh + X(aberto == 1 ? 0 : 3);
    e = cabe(20, 14, 1, p->fato, lw);
    T(e, p->fato, lx, yy + (altE(E(20, 1)) - altE(e)) * 0.5f, lw, C1);
    yy += altE(E(20, 1)) + X(1);
  }
  if (linhas > 2) { for (int i = 0; i < p->n; i++) { linha(&p->l[i], lx, yy, lw, 13, 0); yy += lh + X(aberto == 1 ? 2 : 3); } return; }
  linha(&p->l[0], lx, yy, lw, 13, 0); yy += lh + X(aberto == 1 ? 2 : 3);
  linha(&p->l[b], lx, yy, lw, 13, 0);
}
static float celNota(float x, float y, float w) {
  const char *ver = veredito(), *mot = motivo();
  float d = X(84), lx = x + d + X(16), lw = x + w - lx, hm, h;
  TxtEstilo ev = cabe(22, 15, 1, ver, lw), em = E(14, 0);
  hm = altP(em, mot, lw, 5); h = altE(ev) + X(3) + hm;
  anelNota(x, y + (fmaxf(h, d) - d) * 0.5f, d);
  { float yy = y + (fmaxf(h, d) - h) * 0.5f;
    T(ev, ver, lx, yy, lw, aberto == 1 ? C1 : corF(corNota()));
    P(em, mot, lx, yy + altE(ev) + X(3), lw, C2, 5); }
  return fmaxf(h, d);
}
static float celMusica(float x, float y, float w) {     // V1: the song that plays, where the drawing had bars
  float d = X(76), lx = x + X(12) + d + X(14), lw = x + w - X(14) - lx, h = d + X(24);
  char a[160], *t;
  TxtEstilo e1, e2 = E(14, 0);
  snprintf(a, sizeof a, "%s", cam.ok ? cam.it.canal : "");
  t = strstr(a, " - Topic"); if (t && !t[8]) *t = 0;
  cartao((GfxRect){ x, y, w, h }, 22);
  capaArte(x + X(12), y + X(12), d, 14);
  t = cam.ok ? cam.it.titulo : (char *)i18n("Nada tocando");
  e1 = cabe(19, 15, 1, t, lw);
  { float hh = altE(e1) + (a[0] ? X(3) + altE(e2) : 0.0f), yy = y + (h - hh) * 0.5f;
    T(e1, t, lx, yy, lw, C1);
    if (a[0]) T(e2, a, lx, yy + altE(e1) + X(3), lw, C2); }
  return h;
}
static void telaCel(void) {
  int deit = LW > LH * 1.1f && LW > X(620);
  float topo = X(deit ? 20 : 50), m = deit ? X(44) : fmaxf(X(16), (LW - X(620)) * 0.5f), x = m, w = LW - m * 2.0f, g = X(12), y0, y, ya, h, cw, cx;
  const char *tit = i18n("Caminho do áudio");
  TxtEstilo e = cabe(26, 17, 1, tit, w - X(64));
  y0 = topo + X(44) + X(12);
  gfx_recorte(0, y0, LW, LH - y0); cy0 = y0; cy1 = LH;
  y = ya = y0 + X(4) - rol;
  cw = deit ? fminf(X(360), w * 0.36f) : w;
  y += celNota(x + X(deit ? 0 : 4), y, cw - X(deit ? 0 : 8)) + X(16);
  if (aberto == 2) { float vw = cw + X(deit ? 8 : 20); vus(x + (cw - vw) * 0.5f, y - X(6), vw); y += altVU(vw) - X(2); }
  if (aberto == 1 && lmnivel_ha()) { espectro(x + X(4), y, cw - X(8), X(deit ? 70 : 84), cw < X(420) ? 36 : 56); y += X(deit ? 70 : 84) + X(22); }
  else if (aberto == 1) y += celMusica(x, y, cw) + X(18);
  h = altPasso(2);
  if (deit) {
    float ye = y;
    ye += cartaoDica(x, y, cw, 0);
    cx = x + cw + X(22);
    { int col = (x + w - cx - g) * 0.5f < X(260) ? 1 : 2, nl = 4 / col;      // narrow (a tablet): one under the other
      float pw = (x + w - cx - g * (float)(col - 1)) / (float)col, vao;
      int l = 2;
      y = ya;
      vao = LH - X(14) - (y + rol) - (aberto == 3 ? X(84) : 0.0f);      // all three rows when the height allows
      if ((altPasso(3) + g) * (float)nl <= vao) { l = 3; h = fminf(altPasso(3) * 1.2f, vao / (float)nl - g); }
      if (col == 1 && aberto != 2) trilho(cx + X(aberto == 1 ? 31 : 42), y + X(aberto == 1 ? 20 : 4), y + (h + g) * 3.0f + (aberto == 1 ? X(20) : h));
      for (int i = 0; i < 4; i++) celPasso(&ps[i], cx + (pw + g) * (float)(i % col), y + (h + g) * (float)(i / col), pw, h, l);
      y += (h + g) * (float)nl;
      if (aberto == 3) y += cartaoResumo(cx, y, x + w - cx, 0) + g; }
    y = fmaxf(y, ye);
  } else {
    if (aberto != 2) trilho(aberto == 1 ? x + X(31) : x + X(42), y + X(aberto == 1 ? 20 : 4), y + (h + g) * 3.0f + (aberto == 1 ? X(20) : h));
    for (int i = 0; i < 4; i++) { celPasso(&ps[i], x, y, w, h, 2); y += h + g; }
    { float q = cartaoDica(x, y, w, 0); if (q > 0.0f) y += q + g; }
    if (aberto == 3) y += cartaoResumo(x, y, w, 0) + g;
  }
  rolMax = fmaxf(0.0f, y + rol + X(14) - LH);
  if (rol > rolMax) rol = rolMax;
  gfx_sem_recorte(); cy0 = 0; cy1 = LH;
  T(e, tit, x + X(4), topo + (X(44) - altE(e)) * 0.5f, w - X(64), C1);
  botaoX(x + w, topo);
}

static int rolar(const PonteiroRolagem *e) {
  if (e->fase == PONT_ROL_INICIO) return e->eixoY && rolMax > 0.0f;
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    float a = rol;
    rol = anim_clamp(rol - e->delta / laEsc(), 0.0f, rolMax);
    return rol != a;
  }
  return 1;
}
void lmcaminho_desenhar(Uint32 agora) {
  float ant = gfx_escala();
  if (!aberto) return;
  agoraP = agora;
  if (!leu) ler();
  U = cel() ? 3.0f / 1.75f : 1.5f;
  gfx_escala_sair(laEsc());
  if (cel()) { float w = LW / U, h = LH / U; if (h < 460.0f && w > h) U *= fmaxf(0.74f, h / 520.0f); else if (w > 900.0f) U *= 1.06f; else if (h > w && h < w * 1.65f && w < 474.0f) U *= fmaxf(0.76f, w / 474.0f); }   // as in V3
  pal = aberto == 1 ? AZUL : capa;
  cores(); montar();
  nIt = 0; itFase = fase; cy0 = 0; cy1 = LH;
  ponteiro_camada();
  // On a TV with a pointer a click anywhere closes, like OK; on a phone only the X does.
  ponteiro_alvo(0, 0, LW, LH, NULL, cel() ? NULL : ptAtiva, I_FECHA, fase);
  if (cel()) ponteiro_rolagem(rolar);
  fundo();
  if (cel()) telaCel(); else telaTV();
  gfx_escala_sair(ant);
}

// --- opening, closing, keys ---------------------------------------------------------------------
void lmcaminho_abrir(int visual) {
  aberto = visual < 1 || visual > 3 ? 3 : visual;
  fase++; foco = I_FECHA; rol = rolMax = 0.0f;
  ler();
}
int lmcaminho_aberto(void) { return aberto != 0; }
void lmcaminho_fechar(void) { aberto = 0; fase++; }
static void ativar(int id) { if (id == I_FECHA) lmcaminho_fechar(); }
void lmcaminho_evento(const SDL_Event *e) {
  if (!aberto || !e || e->type != SDL_KEYDOWN) return;
  if (nv_tecla_voltar(e)) { lmcaminho_fechar(); return; }
  switch (e->key.keysym.sym) {
    case SDLK_RETURN: case SDLK_KP_ENTER: if (!e->key.repeat) ativar(foco); break;   // the OK that opened it may still be down
    case SDLK_UP: rol = fmaxf(0.0f, rol - X(90)); break;
    case SDLK_DOWN: rol = fminf(rolMax, rol + X(90)); break;
    case SDLK_AUDIOPLAY: case SDLK_PAUSE: lmus_alternar_pausa(); break;
    case SDLK_AUDIONEXT: lmus_proxima(); break;
    case SDLK_AUDIOPREV: lmus_anterior(); break;
    case SDLK_AUDIOSTOP: lmus_parar(); break;
    default: break;
  }
}
static void reler(void) {
  LtItem c;
  int tem = lmus_atual(&c);
  if (!leu || SDL_GetTicks() - lidoEm >= 2000u || tem != cam.ok || (tem && strcmp(c.id, cam.it.id))) ler();
}
void lmcaminho_atualizar(float dt, Uint32 agora) { (void)dt; (void)agora; if (aberto) reler(); }
void lmcaminho_formato(int *hz, int *kbps, int *canais) {
  if (!aberto) reler();
  *hz = cam.ok ? cam.hz : 0; *kbps = cam.ok ? cam.kbps : 0; *canais = cam.ok ? cam.canais : 0;
}
int lmcaminho_nota(void) { if (!aberto) reler(); return cam.nota; }
const char *lmcaminho_veredito(void) { if (!aberto) reler(); return cam.ok ? veredito() : ""; }
