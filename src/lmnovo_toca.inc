// LEGACYMUSIC V3: Now playing in every style, the lyrics and the queue.

static int ancora = -1; static float ancDesl; static Uint32 manualAte; static char letDe[64];
static float letArrasto;

// --- the lyric line that is sung ---------------------------------------------------------------
static const char *tlIdioma(void) {
  int i = ajustes_idioma();
  return i == IDIOMA_ZHCN ? "zh-CN" : i == IDIOMA_ZHTW ? "zh-TW" : idioma_iso(i);
}
static int posLetra(void) { return lmus_letra_ms(); }
static const LmLetra *letraAgora(void) { return lmletra_de(lmus_letra_id()); }   // the words of what plays: the song or its video
static const char *linhaTxt(const LmLetra *l, int i) { return l->texto + l->linhas[i].off; }
// How many bytes of line `i` were sung at `ms`: by its words when the lyrics have them,
// else by the time until the next line.
static int cantado(const LmLetra *l, int i, int ms) {
  const char *s = linhaTxt(l, i);
  int n = (int)strlen(s), k = 0, tem = 0, ini = l->linhas[i].ms, fim;
  for (int p = 0; p < l->nPalavras; p++) if (l->palavras[p].linhaOff == l->linhas[i].off) { tem = 1; if (ms >= l->palavras[p].ms) k = l->palavras[p].fim; }
  if (tem) return k > n ? n : k;
  fim = i + 1 < l->n ? l->linhas[i + 1].ms : ini + 4000;
  if (fim > ini + 7000) fim = ini + 7000;
  if (fim <= ini + 200) return n;
  k = (int)((float)n * anim_clamp((float)(ms - ini) / ((float)(fim - ini) * 0.90f), 0.0f, 1.0f));
  while (k < n && ((unsigned char)s[k] & 0xC0) == 0x80) k++;
  return k;
}
typedef struct { unsigned h; int n, ini[4], fim[4]; } Quebra;
static const Quebra *quebra(TxtEstilo e, const char *s, float w, int max) {   // up to four lines, broken at the spaces (or anywhere, in scripts without them)
  static Quebra c[64];
  unsigned h = hash(s, 2166136261u ^ (unsigned)e * 7919u ^ (unsigned)(w * 4.0f) * 31u ^ (unsigned)max) | 1u;
  Quebra *q = &c[h % 64u];
  int len = (int)strlen(s), i = 0;
  char t[400];
  if (q->h == h) return q;
  memset(q, 0, sizeof *q); q->h = h;
  if (max > 4) max = 4;
  if (len > 390) len = 390;
  while (i < len && q->n < max) {
    int bom = -1, bomEsp = -1, p = i;
    while (i < len && s[i] == ' ') i++;
    p = i;
    while (p < len) {
      do p++; while (p < len && ((unsigned char)s[p] & 0xC0) == 0x80);
      if (p < len && s[p] != ' ' && (unsigned char)s[p] < 0xE0) continue;
      memcpy(t, s + i, (size_t)(p - i)); t[p - i] = 0;
      if (bom >= 0 && larg(e, t) > w) break;
      bom = p; if (p >= len || s[p] == ' ') bomEsp = p;
    }
    if (i >= len || bom < 0) break;
    if (p < len && bomEsp > i) bom = bomEsp;
    if (q->n == max - 1) bom = len;
    q->ini[q->n] = i; q->fim[q->n++] = bom;
    i = bom;
  }
  return q;
}
// `ate` bytes are bright and the rest is dim; ate < 0: everything at `a`. Returns the height.
static float versos(TxtEstilo e, const char *s, float x, float y, float w, int ate, float a, float dim, Cor c, int max) {
  const Quebra *q = quebra(e, s, w, max);
  float h = altE(e) * 1.06f;
  char t[400];
  for (int i = 0; i < q->n; i++) {
    int n = q->fim[i] - q->ini[i];
    float yy = y + h * (float)i;
    if (yy > LH || yy + h < 0.0f) continue;
    memcpy(t, s + q->ini[i], (size_t)n); t[n] = 0;
    if (ate < 0 || ate >= q->fim[i]) { TT(e, t, x, yy, w, c, a, 0); continue; }
    TT(e, t, x, yy, w, c, dim, 0);
    if (ate > q->ini[i]) {
      char p[400];
      int k = ate - q->ini[i];
      GfxRecorteAnt r;
      memcpy(p, t, (size_t)k); p[k] = 0;
      r = gfx_recorte_dentro(x - X(4), yy - X(2), larg(e, p) + X(4), h + X(6));
      TT(e, t, x, yy, w, c, a, 0);
      gfx_recorte_voltar(r);
    }
  }
  return h * (float)(q->n > 0 ? q->n : 1);
}

// Which word is being sung and how much of it: the bytes [*a, *b) of the line and 0..1. Before the
// first word, *a = *b = 0; when the line is over, *a = *b = its end.
static float palavraEm(const LmLetra *l, int i, int ms, int *a, int *b) {
  const char *s = linhaTxt(l, i);
  int n = (int)strlen(s), m = -1, prox = -1, ini = l->linhas[i].ms, fim, fl = i + 1 < l->n ? l->linhas[i + 1].ms : ini + 4000;
  for (int p = 0; p < l->nPalavras; p++) if (l->palavras[p].linhaOff == l->linhas[i].off) { if (ms >= l->palavras[p].ms) m = p; else { prox = p; break; } }
  if (m >= 0 || prox >= 0) {
    if (m < 0) { *a = *b = 0; return 0.0f; }
    *a = l->palavras[m].ini; *b = l->palavras[m].fim;
    if (*b > n) *b = n;
    while (*a < *b && s[*a] == ' ') (*a)++;
    while (*b > *a && s[*b - 1] == ' ') (*b)--;
    fim = prox >= 0 ? l->palavras[prox].ms : fl;
    if (fim > l->palavras[m].ms + 1400) fim = l->palavras[m].ms + 1400;
    if (ms >= fim && prox < 0) { *a = *b = n; return 1.0f; }
    return fim > l->palavras[m].ms ? anim_clamp((float)(ms - l->palavras[m].ms) / (float)(fim - l->palavras[m].ms), 0.0f, 1.0f) : 1.0f;
  }
  if (fl > ini + 7000) fl = ini + 7000;
  { float k = fl <= ini + 200 ? 1.0f : (float)(ms - ini) / ((float)(fl - ini) * 0.90f), pos = (float)n * anim_clamp(k, 0.0f, 1.0f);
    int c = (int)pos;
    if (k >= 1.0f || c >= n) { *a = *b = n; return 1.0f; }
    while (c > 0 && ((unsigned char)s[c] & 0xC0) == 0x80) c--;
    *a = c; *b = c + 1; while (*b < n && ((unsigned char)s[*b] & 0xC0) == 0x80) (*b)++;
    if ((unsigned char)s[c] >= 0xE0) return anim_clamp((pos - (float)*a) / (float)(*b - *a), 0.0f, 1.0f);   // a script without spaces: one sign at a time
    if (s[c] == ' ') { *a = *b = c + 1; return 0.0f; }
    while (*a > 0 && s[*a - 1] != ' ' && (unsigned char)s[*a - 1] < 0xE0) (*a)--;
    while (((unsigned char)s[*a] & 0xC0) == 0x80) (*a)++;
    while (*b < n && s[*b] != ' ' && (unsigned char)s[*b] < 0xE0) (*b)++;
    return anim_clamp((pos - (float)*a) / fmaxf(1.0f, (float)(*b - *a)), 0.0f, 1.0f); }
}
static float largN(TxtEstilo e, const char *s, int n) { char t[400]; if (n <= 0) return 0.0f; if (n > 399) n = 399; memcpy(t, s, (size_t)n); t[n] = 0; return larg(e, t); }
// The line that is sung, word by word: what was sung is white, the word of now grows and fills
// up, the rest waits. al 1 = centred on x. Returns the height.
static Cor cantoC = { 255, 255, 255 };   // the colour of what was sung
static float canto(TxtEstilo e, const LmLetra *l, int i, float x, float y, float w, float dim, int max, int al) {
  const char *s = linhaTxt(l, i);
  const Quebra *q = quebra(e, s, w, max);
  float h = altE(e) * 1.06f, k;
  char t[400], pl[120];
  int a, b;
  k = palavraEm(l, i, posLetra(), &a, &b);
  for (int j = 0; j < q->n; j++) {
    int i0 = q->ini[j], n = q->fim[j] - i0, wa = a - i0, wb = b - i0;
    float yy = y + h * (float)j, xx = x, x0, x1, tot;
    GfxRecorteAnt r;
    if (yy > LH || yy + h < 0.0f) continue;
    memcpy(t, s + i0, (size_t)n); t[n] = 0;
    tot = larg(e, t);
    if (al) xx = x - fminf(tot, w) * 0.5f;
    if (wa >= n || tot > w + 1.0f) { TT(e, t, xx, yy, w, cantoC, tot > w + 1.0f && wa < n ? (wb > 0 ? 1.0f : dim) : 1.0f, 0); continue; }
    if (wb <= 0) { TT(e, t, xx, yy, w, CW, dim, 0); continue; }
    if (wa < 0) wa = 0;
    if (wb > n) wb = n;
    x0 = largN(e, t, wa); x1 = largN(e, t, wb);
    if (wa > 0) { r = gfx_recorte_dentro(xx - X(4), yy - X(3), x0 + X(4), h + X(6)); TT(e, t, xx, yy, w + 2.0f, cantoC, 1.0f, 0); gfx_recorte_voltar(r); }
    if (wb < n) { r = gfx_recorte_dentro(xx + x1, yy - X(3), tot - x1 + X(6), h + X(6)); TT(e, t, xx, yy, w + 2.0f, CW, dim, 0); gfx_recorte_voltar(r); }
    if (wb - wa > 0 && wb - wa < 119) {
      float pw = x1 - x0, cresce = animRed() || gfx_transformado() ? 0.0f : 0.08f * fminf(1.0f, k * 5.0f) * fminf(1.0f, fmaxf(0.0f, 1.0f - k) * 7.0f), c = pw * k, bd = altE(e) * 0.16f;
      memcpy(pl, t + wa, (size_t)(wb - wa)); pl[wb - wa] = 0;
      if (!simples()) gfx_rect((GfxRect){ xx + x0 + c - h * 0.8f, yy - h * 0.12f, h * 1.6f, h * 1.2f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 1, 1, 1, 0.20f);
      if (cresce > 0.002f) gfx_transformar(xx + x0 + pw * 0.5f, yy + h * 0.62f, 1.0f + cresce, 0, 0);
      TT(e, pl, xx + x0, yy, pw + X(6), CW, dim, 0);
      for (int z = 0; z < 4; z++) {   // the edge of the light is soft
        float de = z ? c + bd * (float)(z - 1) : -X(4), ate = c + bd * (float)z, f = z ? 0.80f - 0.22f * (float)z : 1.0f;
        if (ate > pw + X(4)) ate = pw + X(4);
        if (ate <= de || k <= 0.0f) continue;
        r = gfx_recorte_dentro(xx + x0 + de, yy - X(4), ate - de, h + X(8));
        TT(e, pl, xx + x0, yy, pw + X(6), cantoC, f, 0);
        gfx_recorte_voltar(r);
      }
      if (cresce > 0.002f) gfx_sem_transformar();
    }
  }
  return h * (float)(q->n > 0 ? q->n : 1);
}

#include "lmnovo_obj.inc"

// --- pieces of the player ------------------------------------------------------------------------
static float barX, barW;
static void ptBarra(int a, int b) {
  double d = lmus_dur();
  (void)a;
  if (b != fase || d < 1.0 || barW < 2.0f) return;
  lmus_buscar(d * (double)anim_clamp((ponteiro_x() / laEsc() - barX) / barW, 0.0f, 1.0f));
}
static void ptArco(int a, int b) {   // a finger on the round time line
  double d = lmus_dur();
  float x = ponteiro_x() / laEsc(), y = ponteiro_y() / laEsc(), k = 0.0f;
  (void)a;
  if (b != fase || d < 1.0) return;
  if (arcOn) k = (remainderf(atan2f(y - arcY, x - arcX) * 57.29578f - (arcG0 + arcG1) * 0.5f, 360.0f)) / (arcG1 - arcG0) + 0.5f;
  else if (curOn) { float m = 1e9f; for (int i = 0; i <= 60; i++) { float cx, cy, dx, dy, q; curvaEm(&curA, curT0 + (curT1 - curT0) * (float)i / 60.0f, &cx, &cy, &dx, &dy); q = (X(cx) - x) * (X(cx) - x) + (X(cy) - y) * (X(cy) - y); if (q < m) { m = q; k = (float)i / 60.0f; } } }
  else return;
  lmus_buscar(d * (double)anim_clamp(k, 0.0f, 1.0f));
}
static void linhaTempo(float x, float y, float w, float px) {   // the bar alone
  int f = emFoco(N_BARRA);
  float h = X(f ? px + 3.0f : px), k = progresso();
  y += (X(px) - h) * 0.5f;
  gfx_cor((GfxRect){ x, y, w, h }, 0.5f, 1, 1, 1, 0.22f);
  if (k > 0.0f) gfx_cor((GfxRect){ x, y, fmaxf(h, w * k), h }, 0.5f, pal.ac[0], pal.ac[1], pal.ac[2], 1.0f);
  if (f) { float t = X(20); gfx_cor((GfxRect){ x + w * k - t * 0.5f, y + (h - t) * 0.5f, t, t }, 0.5f, 1, 1, 1, 1); }
  if (pv_.on) return;   // a preview; a turned TV has the remote, without fingers
  barX = x; barW = w;
  if (nIt < PK_ITENS) it[nIt++] = (Item){ N_BARRA, 1, { x, y, w, X(px) } };
  if (!semAlvo) { float m = X(cel() ? 40 : 28); ponteiro_alvo(x, y + h * 0.5f - m * 0.5f, w, m, ptFoco, ptBarra, N_BARRA, fase); ponteiro_alvo_arrastavel(); }
}
static int qualidade(char *s, size_t n) {   // 3 Hi-Res Lossless, 2 Lossless, 1 High quality, 0 no label
  char c[16] = "", o[96];
  int bits = 0, hz = 0, kbps = 0, q;
  s[0] = 0;
  if (!lmus_audio_detalhe(c, sizeof c, &bits, &hz, &kbps, o, sizeof o) || !c[0]) return 0;
  if (lms_codec_sem_perdas(c)) q = bits >= 24 || hz > 48000 ? 3 : 2;
  else if (kbps >= 128) q = 1; else return 0;
  snprintf(s, n, "%s", q == 3 ? "Hi-Res Lossless" : q == 2 ? i18n("Sem perdas") : i18n("Alta qualidade"));
  return q;
}
static float etiqueta(float cx, float y, float px, int fundo_) {   // centred on cx; returns the width
  static const Cor K[4] = { { 255, 255, 255 }, { 226, 229, 236 }, { 159, 231, 196 }, { 255, 217, 138 } };
  char s[60];
  int q = qualidade(s, sizeof s);
  float h = X(px * 1.95f), ic = X(px * 1.1f), w, tw;
  TxtEstilo e = E(px, 1);
  if (!q || !lmvisual()->etiqueta) return 0.0f;
  tw = larg(e, s); w = tw + ic + X(px * 0.45f) + X(px * 1.7f);
  if (fundo_) { GfxRect r = { cx - w * 0.5f, y, w, h }; float a = (float)K[q].r / 255.0f, b = (float)K[q].g / 255.0f, c = (float)K[q].b / 255.0f; gfx_cor(r, 0.5f, a, b, c, 0.13f); gfx_vidro_aro(r, 0.5f, 1.4f, a, b, c, 0.28f); }
  ico(q == 1 ? "aj_headphones" : "aj_audio-lines", cx - w * 0.5f + X(px * 0.85f) + ic * 0.5f, y + h * 0.5f, ic, K[q], 1.0f);
  TT(e, s, cx - w * 0.5f + X(px * 0.85f) + ic + X(px * 0.45f), y + (h - altE(e)) * 0.5f, tw + 2.0f, K[q], 1.0f, 0);
  return w;
}
static float barra(float x, float y, float w) {   // the bar, the times and the quality between them; returns the height
  char a[24], b[28];
  TxtEstilo e = E(14, 1);
  float t = y + X(6 + 9), m;
  linhaTempo(x, y, w, 6);
  horas(a, sizeof a, b, sizeof b);
  m = etiqueta(x + w * 0.5f, t - X(1), 13.5f, 1);
  if (m > 0.0f && !semAlvo && lmus_pode_melhorar()) {   // an up-arrow next to the badge: tap it to look for a lossless source
    float bh = X(13.5f * 1.95f), by = t - X(1), aw = X(17), cx = x + w * 0.5f + m * 0.5f + aw * 0.5f;
    GfxRect br = { x + w * 0.5f - m * 0.5f, by, m + aw, bh };
    int fo = emFoco(N_ETQ);
    if (fo) gfx_anel_fora(br, bh * 0.5f, X(2), X(2.2f), 1, 1, 1, 1);
    ico("aj_circle-arrow-up", cx, by + bh * 0.5f, X(13), fo ? CP : CA(), 1.0f);
    item(N_ETQ, br);
  }
  TT(e, a, x, t + (X(26) - altE(e)) * 0.5f, (w - m) * 0.5f, CW, 0.72f, 0);
  TT(e, b, x + w, t + (X(26) - altE(e)) * 0.5f, (w - m) * 0.5f, CW, 0.72f, 2);
  return X(6 + 9 + 26);
}
static void soIcone(int id, float cx, float cy, float t, const char *ic, int on, float alvoL, Cor c) {
  int f = emFoco(id);
  GfxRect r = { cx - X(alvoL) * 0.5f, cy - X(alvoL) * 0.5f, X(alvoL), X(alvoL) };
  if (f) { gfx_cor(r, 0.5f, 1, 1, 1, 1); gfx_anel_fora(r, 0.5f, X(2), X(2.2f), 1, 1, 1, 1); }
  ico(ic, cx, cy, X(t), f ? CP : on ? CA() : c, 1.0f);
  if (on && !f) gfx_cor((GfxRect){ cx - X(2.5f), cy + X(t) * 0.5f + X(6), X(5), X(5) }, 0.5f, pal.ac[0], pal.ac[1], pal.ac[2], 1);
  item(id, r);
}
static void tocando(float cx, float cy, float t, Cor c) {   // play, pause, or the ring of what is on its way
  if (lmus_estado() != LM_RESOLVENDO) { ico(lmus_estado() == LM_TOCANDO ? "aj_pause" : "aj_play", cx, cy, t, c, 1.0f); return; }
  for (int i = 0; i < 8; i++) {
    float a = (float)i * 0.7854f, k = animRed() ? 0.6f : 0.2f + 0.8f * fmodf(1.0f - (float)i / 8.0f + (float)(agoraT % 900u) / 900.0f, 1.0f), p = t * 0.15f;
    gfx_cor((GfxRect){ cx + cosf(a) * t * 0.46f - p * 0.5f, cy + sinf(a) * t * 0.46f - p * 0.5f, p, p }, 0.5f, (float)c.r / 255.0f, (float)c.g / 255.0f, (float)c.b / 255.0f, k);
  }
}
static float transporte(float x, float y, float w, int completo) {
  float d = 72, cy = y + X(d) * 0.5f, cx = x + w * 0.5f, p1 = fminf(X(78), w * 0.27f), p2 = fminf(X(132), w * 0.5f - X(18));
  int f = emFoco(N_PLAY);
  GfxRect r = { cx - X(d) * 0.5f, y, X(d), X(d) };
  Cor c = cel() || retr() ? CW : CA();
  if (retr()) { p1 = fminf(X(98), w * 0.27f); p2 = fminf(X(162), w * 0.5f - X(18)); }
  if (completo) soIcone(N_ALEA, cx - p2, cy, 20, "aj_shuffle", lmus_aleatorio(), 44, c);
  soIcone(N_ANT, cx - p1, cy, 30, "lms_rewind", 0, 54, c);
  gfx_cor(r, 0.5f, 1, 1, 1, 1);
  if (f) gfx_anel_fora(r, 0.5f, X(3.5f), X(3), 1, 1, 1, 1);
  tocando(cx, cy, X(32), CP);
  item(N_PLAY, r);
  soIcone(N_PROX, cx + p1, cy, 30, "lms_forward", 0, 54, c);
  if (completo) soIcone(N_REP, cx + p2, cy, 20, lmus_repeticao() == LM_REP_UMA ? "aj_repeat-1" : "aj_repeat", lmus_repeticao() != LM_REP_NAO, 44, c);
  return X(d);
}
static void formato(char *s, size_t n) {   // "FLAC · 24-bit · 44.1 kHz · 1742 kbps · Stereo": what is known, nothing invented
  char c[16] = "", o[96];
  int bits = 0, hz = 0, kbps = 0, hz2 = 0, kbps2 = 0, canais = 0;
  size_t k = 0;
  s[0] = 0;
  if (!lmvisual()->numeros || !lmus_audio_detalhe(c, sizeof c, &bits, &hz, &kbps, o, sizeof o) || !c[0]) return;
  for (size_t i = 0; c[i] && k + 1 < n; i++) { s[k++] = strcasecmp(c, "opus") || !i ? (char)toupper((unsigned char)c[i]) : (char)tolower((unsigned char)c[i]); s[k] = 0; }
  lmcaminho_formato(&hz2, &kbps2, &canais);   // YouTube says only the codec: the player knows the rest
  if (hz <= 0) hz = hz2;
  if (kbps <= 0) kbps = kbps2;
#define MAIS(...) do { if (k < n) k += (size_t)snprintf(s + k, n - k, " \xc2\xb7 " __VA_ARGS__); } while (0)
  if (bits > 0 && lms_codec_sem_perdas(c)) MAIS("%d-bit", bits);
  if (hz > 0) { if (hz % 1000) MAIS("%.1f kHz", (double)hz / 1000.0); else MAIS("%d kHz", hz / 1000); }
  if (kbps > 0) MAIS("%d kbps", kbps);
  if (canais == 2) MAIS("%s", i18n("Estéreo"));
#undef MAIS
}
static void quemAgora(char *d, size_t n) {   // the artist, or who is being asked for the song
  char q[80];
  if (lmus_estado() == LM_RESOLVENDO && lmaddon_perguntando(q, sizeof q)) snprintf(d, n, i18n("Perguntando a %s…"), q);
  else snprintf(d, n, "%s", curIt.canal);
}
static int hitTem(void); static void hitTexto(char *d, size_t n);   // the song is in a chart (lmnovo_charts.inc)
static int hitMostra(void) { return !semAlvo && hitTem(); }
static void deTexto(char *d, size_t n) { if (deOnde[0]) snprintf(d, n, i18n("Tocando de %s"), deOnde); else snprintf(d, n, "%s", i18n("Tocando agora")); }

// The words inside the player. n: 1 or 3 lines, fs: size. What it needs is kept free even between
// two verses, so nothing jumps. alt = 1 only measures.
static const char *linha2a(const LmLetra *l, int i, char *b, size_t n) {   // what the line means, or how it is read
  const char *s = linhaTxt(l, i), *t;
  int g = lmvisual_segunda();
  if (g == LMV_2A_SENTIDO) { t = lmletra_traducao(lmus_letra_id(), tlIdioma(), i); return t && t[0] && strcmp(t, s) ? t : NULL; }
  if (g == LMV_2A_LEITURA) { lms_romanizar(s, b, n); return b[0] && strcmp(b, s) ? b : NULL; }
  return NULL;
}
// The size at which a line of the song fits whole: a line is never cut while it is being sung.
static TxtEstilo cabeVerso(float fs, float w, int max, const char *s) {
  TxtEstilo e = E(fs, 1);
  while (fs > 13.0f) {
    const Quebra *q = quebra(e, s, w, max);
    if (q->n < 1 || larg(e, s + q->ini[q->n - 1]) <= w + 1.0f) break;
    fs -= 1.5f; e = E(fs, 1);
  }
  return e;
}
static float letras(float x, float y, float w, float fs, int n, int al, int medir) {
  const LmLetra *l = n ? letraAgora() : NULL;
  TxtEstilo e = E(fs, 1), p = E(fs * 0.74f, 1), d = E(fmaxf(13.0f, fs * 0.52f), 0);
  float h = altE(e) * 1.06f, y0 = y;
  char b[600];
  const char *t;
  int i;
  if (!l || !l->sincronizada || l->n < 1) return 0.0f;
  if (medir) return n == 1 ? h : h * 2.0f + X(9) + altE(p) + (lmvisual_segunda() ? altE(d) + X(7) : 0.0f);
  i = lmletra_linha_em(l->linhas, l->n, posLetra());
  if (i >= 0 && linhaTxt(l, i)[0]) { int m = n == 1 ? 1 : 2; e = cabeVerso(fs, w, m, linhaTxt(l, i)); y += canto(e, l, i, x, y, w, 0.32f, m, al); }
  else if (n == 1 || i + 1 >= l->n) return 0.0f;
  if (n == 1) return y - y0;
  if (i >= 0 && linhaTxt(l, i)[0] && (t = linha2a(l, i, b, sizeof b))) { y += X(7); TT(d, t, x, y, w, CW, 0.74f, al); y += altE(d); }
  for (i++; i < l->n && !linhaTxt(l, i)[0]; i++) { }
  if (i < l->n) { y += X(y > y0 ? 9 : 0); TT(p, linhaTxt(l, i), x, y, w, CW, 0.30f, al); y += altE(p); }
  if (y - y0 > 1.0f) item(N_LINHA, (GfxRect){ al ? x - w * 0.5f : x, y0, w, y - y0 });
  return y - y0;
}
// --- what each button is called ------------------------------------------------------------------
static const char *botaoNome(int id) {
  switch (id) {
    case N_LETRA: return i18n("Letras"); case N_FILA: return i18n("Fila"); case N_ESTILO: return i18n("Estilo do player");
    case N_CORACAO: return lmus_salva(curIt.id) ? i18n("Tirar das curtidas") : i18n("Curtir");
    case N_ETQ: return i18n("Melhorar a qualidade");
    case N_CAMINHO: return i18n("Caminho do áudio"); case N_GIRA: return i18n("Girar o player"); case N_MAIS: return i18n("Mais opções");
    case N_ALEA: return i18n("Aleatório"); case N_ANT: return i18n("Anterior"); case N_PROX: return i18n("Próxima");
    case N_PLAY: return lmus_estado() == LM_TOCANDO ? i18n("Pausar") : i18n("Tocar");
    case N_REP: return lmus_repeticao() == LM_REP_UMA ? i18n("Repetir uma") : lmus_repeticao() == LM_REP_TUDO ? i18n("Repetir tudo") : i18n("Repetir desligado");
    default: return NULL;
  }
}
static void nomePilula(const char *s, float cx, float y, float x0, float x1, float a) {
  TxtEstilo e = cabe(13, 9, 1, s, x1 - x0 - X(18));
  float w = fminf(larg(e, s) + X(22), x1 - x0), x = fmaxf(x0, fminf(cx - w * 0.5f, x1 - w));
  GfxRect r = { x, y, w, X(24) };
  gfx_cor(r, 0.5f, pal.baixo[0] * 0.8f + 0.03f, pal.baixo[1] * 0.8f + 0.03f, pal.baixo[2] * 0.8f + 0.04f, 0.92f * a);
  gfx_vidro_aro(r, 0.5f, 1.2f, 1, 1, 1, 0.20f * a);
  TT(e, s, x + w * 0.5f, y + (r.h - altE(e)) * 0.5f, w - X(16), CW, a, 1);
}
// With the remote: the name of the button that has the focus, right under it.
static void nomeFoco(int id, float cx, float y, float x0, float x1) {
  const char *s = botaoNome(id);
  if (s && emFoco(id) && !cel()) nomePilula(s, cx, y, x0, x1, 1.0f);
}
static Uint32 guiaEm;   // a phone has no focus: the names show for a moment when the player opens
static float guiaT(float dura) {
  float t = (float)(agoraT - guiaEm) / 1000.0f;
  if (!cel() || pv_.on || !guiaEm || t > dura) return 0.0f;
  return t < 0.35f ? t / 0.35f : t > dura - 0.6f ? (dura - t) / 0.6f : 1.0f;
}
static float guiaA(void) { return guiaT(5.0f); }
static void redondo(int id, float cx, float cy, float d, const char *ic, int on) {   // a round glass button in the colour of the cover
  GfxRect r = { cx - X(d) * 0.5f, cy - X(d) * 0.5f, X(d), X(d) };
  int f = emFoco(id);
  if (f) { gfx_cor(r, 0.5f, 1, 1, 1, 1); gfx_anel_fora(r, 0.5f, X(2.2f), X(2.4f), 1, 1, 1, 1); }
  else { gfx_cor(r, 0.5f, pal.ac[0] * 0.5f + 0.5f, pal.ac[1] * 0.5f + 0.5f, pal.ac[2] * 0.5f + 0.5f, 0.13f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.18f); }
  ico(ic, cx, cy, X(d * 0.42f), f ? CP : on ? (Cor){ 255, 255, 255 } : CA(), 1.0f);
  item(id, r);
}

static void linhaHoras(float x, float y, float w);
static float telaToca(void);
#include "lmnovo_clipe.inc"

// --- the column of words and buttons of a wide screen ----------------------------------------------
enum { CO_DE = 1, CO_NUM = 2, CO_PROX = 4, CO_LETRA = 8, CO_PES = 16, CO_ARTISTA = 32, CO_SW = 64 };
static float coluna(float x, float w, float fs, int arcoT, int que, int medir) {   // que: CO_*; returns the height
  static float topo;
  float y = medir ? 0.0f : topo, g = que & CO_PES ? 1.0f : 0.6f, q;
  char quem[200], de[200], fmt[120];
  int salva = lmus_salva(curIt.id), nL = que & CO_LETRA ? que & CO_PROX ? lmvisual()->letra : 1 : 0;
  TxtEstilo eK = E(14, 1), eT = cabe(42, LH < X(560) ? 26 : 30, 1, curIt.titulo, w), eA = E(19, 0), eF = E(13, 0);
  if (LH < X(560)) eT = cabe(30, 24, 1, curIt.titulo, w);
  if (que & CO_SW) { float h = LH < X(560) ? 38 : 46; if (!medir) interruptor(x, y, h, h > 40 ? 15 : 13.5f, 0); y += X(h) + X(22) * g; }
  if (que & CO_DE && hitMostra()) { if (!medir) { hitTexto(de, sizeof de); chPilula(N_HIT, x, y, w, de, 14, 0); } y += X(14 * 2.1f) + X(10); }
  else if (que & CO_DE) { if (!medir) { deTexto(de, sizeof de); TT(eK, de, x, y, w, CA(), 0.9f, 0); } y += altE(eK) + X(7); }
  if (!medir) corrida(eT, curIt.titulo, x, y, w, CW, 0);
  y += altE(eT) + X(4);
  if (!medir) {
    int f = emFoco(N_ARTISTA);
    float qw;
    quemAgora(quem, sizeof quem);
    qw = fminf(larg(eA, quem), w - X(20));
    if (f) gfx_cor((GfxRect){ x - X(12), y - X(3), qw + X(24), altE(eA) + X(6) }, 0.5f, 1, 1, 1, 1);
    TT(eA, quem, x, y, w - X(18), f ? CP : CA(), 1.0f, 0); item(N_ARTISTA, (GfxRect){ x - X(12), y - X(3), qw + X(24), altE(eA) + X(6) });
  }
  y += altE(eA) + X(24) * g;
  if (nL && (q = letras(x, y, w, fs, nL, 0, 1)) > 0.0f) { if (!medir) letras(x, y, w, fs, nL, 0, 0); y += q + X(24) * g; }
  if (!arcoT) { if (!medir) barra(x, y, w); y += X(41) + X(20) * g; }
  else if (lmvisual()->etiqueta) { if (!medir) etiqueta(x + w * 0.5f, y, 14, 1); y += X(27) + X(20) * g; }
  if (!medir) transporte(x, y, w, 1);
  y += X(72) + X(cel() ? 24 : 38) * g;
  if (que & CO_PES || !cel()) {
    const char *ic[7]; int id[7], on[7], n = 0;
    float d = 48, cx;
#define PE(i, c, o) (id[n] = i, ic[n] = c, on[n] = o, n++)
    PE(N_LETRA, "aj_quote", 0); PE(N_FILA, "aj_list-music", 0); PE(N_CORACAO, salva ? "lms_heart" : "aj_heart", salva); if (!cel() || w >= X(306)) PE(N_ESTILO, "aj_layout-template", 0);   // else in the menu
    PE(N_CAMINHO, "aj_audio-lines", 0);
    if (lmvisual()->botaoGirar) PE(N_GIRA, "aj_rotate-cw", 0);
    PE(N_MAIS, "aj_ellipsis", 0);
#undef PE
    while (d > 36 && X((d + 10) * (float)n - 10) > w) d -= 2;
    cx = x + (w - X((d + 10) * (float)n - 10)) * 0.5f + X(d) * 0.5f;
    for (int i = 0; i < n; i++) if (!medir) redondo(id[i], cx + X(d + 10) * (float)i, y + X(d) * 0.5f, d, ic[i], on[i]);
    if (!medir) for (int i = 0; i < n; i++) nomeFoco(id[i], cx + X(d + 10) * (float)i, y + X(d + 9), x - X(20), x + w + X(20));
    if (!medir) { float cm = x + w * 0.5f, p1 = fminf(X(78), w * 0.27f), p2 = fminf(X(132), w * 0.5f - X(18)), yt = y - X(38) * g; const int I[5] = { N_ALEA, N_ANT, N_PLAY, N_PROX, N_REP }; const float C[5] = { cm - p2, cm - p1, cm, cm + p1, cm + p2 };
      for (int i = 0; i < 5; i++) nomeFoco(I[i], C[i], yt + X(i == 2 ? 8 : 2), x - X(20), x + w + X(20)); }
    { float a = medir ? 0.0f : guiaT((float)n);   // a phone on its side: one name after the other, a second each
      int i = (int)((float)(agoraT - guiaEm) / 1000.0f);
      if (a > 0.0f && i < n) nomePilula(botaoNome(id[i]), cx + X(d + 10) * (float)i, y + X(d + 28) > LH ? y - X(26) : y + X(d + 4), x - X(20), x + w + X(20), a); }
    y += X(d) + (cel() ? 0.0f : X(18));
  }
  if (que & CO_NUM && (formato(fmt, sizeof fmt), fmt[0])) { y += X(16); if (!medir) TT(eF, fmt, x + w * 0.5f, y, w, CW, 0.72f * (1.0f - guiaT(7.0f)), 1); y += altE(eF); }
  if (medir) topo = (LH - y) * 0.5f;
  return y;
}

// --- Now playing: a TV, or a phone on its side -------------------------------------------------------
static void colunaDescanso(float x, float w, float fs, int arcoT);
static void deitado(void) {
  float cv = semAlvo || pv_.on || estAgora() == LMV_TELE ? 0.0f : cvT;   // 0 the thing of the style, 1 the video in its place
  int vid = cv >= 0.5f, e = estAgora(), m = maqAgora(), arcoT = !vid && (e == LMV_VINIL || e == LMV_FIGURA || e == LMV_FOTO || e == LMV_CAIXA), sw = temDuas(), tira[4] = { sw ? CO_DE : CO_NUM, sw ? CO_NUM : CO_DE, CO_PROX, CO_LETRA }, que = CO_DE | CO_NUM | CO_PROX | CO_LETRA | CO_PES | (sw ? CO_SW : 0), dir = !cel() && (pv_.on ? pv_.on == 2 : lmvisual()->tv == LMV_LADO_DIR);
  float W1 = LW / U, H1 = LH / U, k = fminf(H1 / 720.0f, W1 / 1280.0f), fr = tela_.on || cel() ? 0.0f : ajustes_rail_largura_fixa() / U, x, w, l, fs = 27, dx, dy = (H1 - 720.0f * k) * 0.5f, cx, cy, R;
  // l: where the words begin; mg: what stays free beyond them, in the measures of the drawing
  float mg = e == LMV_CAPA ? 80 : e == LMV_FOTO ? 44 : 54;
  l = e == LMV_CAPA ? 760 : e == LMV_FOTO ? 866 : arcoT || (e == LMV_MAQUINA && m == 1) ? 806 : 822;
  if (e == LMV_CAPA) fs = 30;
  if (e == LMV_POSTER) l = 822;
  if (e == LMV_TELE) l = 796;
  if (cv > 0.0f) { float t = cvSuave(); l += (762 - l) * t; mg += (64 - mg) * t; if (vid) fs = 27; }
  if (H1 < 600.0f) fs = 21;
  if (e == LMV_FOTO && !vid && cel() && W1 / 1280.0f > k) l *= fminf(W1 / 1280.0f, k * 1.25f) / k;   // the photograph is wider there
  dx = fr;
  if (W1 - fr < 1280.0f * k) k = (W1 - fr) / 1280.0f;
  if (cel()) k = fminf(k, (W1 - 280.0f) / (l + mg));   // a squarish tablet: the words keep their room
  dy = (H1 - 720.0f * k) * 0.5f;
  x = dir ? mg : l * k + dx; w = (dir ? W1 - l * k : W1) - x - (dir ? 0.0f : mg * k);
  if (w < 250.0f) { w = 250.0f; if (!dir) x = W1 - w - 16.0f; }
  if (w > 560.0f && !dir) w = 560.0f;
#define DX(v) X(dir ? W1 - (v) * k : dx + (v) * k)   /* a point of the drawing, or its mirror */
#define DY(v) X(dy + (v) * k)
#define DL(v, larg_) X(dir ? W1 - ((v) + (larg_)) * k : dx + (v) * k)
  arcOn = curOn = 0;
  if (vid || (cv > 0.0f && e == LMV_CAPA)) {
    GfxRect a = { DL(100, 568), DY(76), X(568 * k), X(568 * k) }, b = { DL(56, 664), DY(150), X(664 * k), X(374 * k) };
    if (cv >= 1.0f) painelVideo(b, X(24 * k), cel() ? 38 : 44); else vira(a, b, X(30 * k), X(24 * k));
    if (vid) selosDoVideo(b.x + X(4), b.y + b.h + X(24 * k), b.w - X(8), fmaxf(11.0f, 13.5f * k), 0);
  } else if (e == LMV_VINIL || e == LMV_FIGURA) {
    // On the right the record keeps its arm, so it moves in instead of being mirrored.
    if (dir) { float s = 800.0f * k; vinilCheio(X(W1 - s * 0.985f), X((H1 - s * 0.865f) * 0.5f), X(s), e == LMV_FIGURA, &cx, &cy, &R); }
    else vinilCheio(DX(-128), DY(-84), X(1010 * k), e == LMV_FIGURA, &cx, &cy, &R);
    arco(cx, cy, R * 1.05f, 9, 54, X(6), 0.22f); arcoHoras(cx, cy, R * 1.05f, dir ? 3 : 4, dir ? 61 : 60, 14);
  } else if (e == LMV_CAIXA) {
    cx = DX(262); cy = X(H1 * 0.5f); R = 2.873f / 6.5f * X(930 * k);
    ondas(cx, cy, X(452 * k), simples() ? 3 : 5, X(26 * k));
    caixaSom(cx, cy, X(930 * k));
    arco(cx, cy, R, dir ? 226 : -46, dir ? 134 : 46, X(7), -0.45f); arcoHoras(cx, cy, R, dir ? 230.5f : -50.5f, dir ? 129.5f : 50.5f, 13.5f);
  } else if (e == LMV_FOTO) {
    Curva c = { { 784, 0, 778, 260, 716, 520, 540, 720 } };
    float mk = lmvisual()->marcas ? 34 : 0, xs = W1 / 1280.0f;
    if (cel()) xs = l * k / 866.0f;   // the curve ends where the words begin
    for (int i = 0; i < 8; i++) c.p[i] = i & 1 ? c.p[i] * H1 / 720.0f : dir ? W1 - c.p[i] * xs : fr + c.p[i] * xs;
    { float lado = 840.0f * fmaxf(xs, H1 / 720.0f), bx = 520.0f * xs, bw = 330.0f * xs;
      GfxRect capa = { dir ? W1 - (800.0f * xs - lado) - lado : fr + 800.0f * xs - lado, (H1 - lado) * 0.35f, lado, lado }, fx = { dir ? W1 - bx - bw : fr + bx, 0, bw, H1 };
      if (dir) capa.x = W1 - 800.0f * xs;
      fotoCheia(&c, capa, fx, 0, 18 * fmaxf(k, 0.7f), dir ? 1.0f : -1.0f, 0.10f, 0.86f, 6 * fmaxf(k, 0.8f), (int)mk, 24 * k, 14); }
  } else if (e == LMV_POSTER) { float h = 560.0f * 7.2f / 5.6f; (void)h; poster(DL(130, 560), DY(-4), X(560 * k)); }
  else if (e == LMV_TELE) tele(DL(48, 700), DY(154), X(700 * k));
  else if (e == LMV_FITA) fita(DL(22, 760), DY(104), X(760 * k), 1);
  else if (e == LMV_MAQUINA) { static const float P[4][3] = { { 34, 62, 752 }, { 62, 14, 692 }, { 34, 56, 752 }, { 30, 48, 760 } }; maquina(m, DL(P[m][0], P[m][2]), DY(P[m][1]), X(P[m][2] * k)); }
  else {
    GfxRect r = { DL(100, 568), DY(76), X(568 * k), X(568 * k) };
    sombra(r, 0.053f, X(60 * k)); capaEm(r, X(30 * k)); gfx_vidro_aro(r, 30.0f / 568.0f, 1.4f, 1, 1, 1, 0.15f);
  }
  if (cv > 0.0f && !vid && e != LMV_CAPA) someNoQuarto((GfxRect){ dir ? X(W1 - l * k) : 0, 0, dir ? LW : X(l * k + dx) - X(8), LH });
  if (desc_) { colunaDescanso(X(x), X(w), fs, arcoT); return; }
  if (arcoT && !semAlvo && cv <= 0.0f) {   // the round line is reached with the remote like the bar
    GfxRect r;
    if (curOn) r = (GfxRect){ DX(dir ? 846 : 700), X(H1 * 0.36f), X(60 * k), X(120 * k) };
    else { float a0 = arcG0 * 0.0174533f, a1 = arcG1 * 0.0174533f, q = R * (e == LMV_CAIXA ? 1.0f : 1.05f), ya = cy + sinf(fminf(a0, a1)) * q, xr = cx + cosf((a0 + a1) * 0.5f) * q; if (dir && e == LMV_CAIXA) ya = cy - q * 0.7f; r = (GfxRect){ xr - X(30), ya, X(60), X(120 * k) }; }
    if (nIt < PK_ITENS) it[nIt++] = (Item){ N_BARRA, 1, r };
    if (cel()) { if (curOn) ponteiro_alvo(DX(600), 0, X(240 * k), LH, ptFoco, ptArco, N_BARRA, fase); else ponteiro_alvo(cx + R * 0.86f, cy + (e == LMV_CAIXA ? -R * 0.8f : 0.0f), R * 0.34f, R * (e == LMV_CAIXA ? 1.6f : 0.95f), ptFoco, ptArco, N_BARRA, fase); ponteiro_alvo_arrastavel(); }
  }
  if (!lmvisual()->letra) que &= ~(CO_LETRA | CO_PROX);
  for (int i = 0; coluna(X(x), X(w), fs, arcoT, que, 1) > LH - X(cel() ? 20 : 56) && i < 4; i++) que &= ~tira[i];
  if (coluna(X(x), X(w), fs, arcoT, que, 1) > LH - X(16)) { que &= ~CO_PES; coluna(X(x), X(w), fs, arcoT, que, 1); }
  coluna(X(x), X(w), fs, arcoT, que, 0);
#undef DX
#undef DY
#undef DL
}

// --- Now playing: a phone held upright (or a TV hung on its side) --------------------------------------
static float volAgora = -1.0f; static Uint32 volLido, volMexi;
static float volX, volW;
static void volumeLer(void) {
  char *r, *p;
  if (volLido && agoraT - volLido < 700u) return;
  volLido = agoraT ? agoraT : 1u;
  if (!cel() || agoraT - volMexi < 900u) return;
  r = lmus_kotlin("volumeMusica", "");
  p = r ? strstr(r, "\"v\":") : NULL;
  volAgora = p ? anim_clamp((float)atof(p + 4), -1.0f, 1.0f) : -1.0f;
  free(r);
}
static void ptVolume(int a, int b) {
  char t[24];
  float v;
  (void)a;
  if (b != fase || volW < 2.0f) return;
  v = anim_clamp((ponteiro_x() / laEsc() - volX) / volW, 0.0f, 1.0f);
  if (fabsf(v - volAgora) < 0.004f) return;
  volAgora = v; volMexi = agoraT;
  snprintf(t, sizeof t, "%.3f", (double)v);
  free(lmus_kotlin("volumeMusica", t));
}
enum { BX_NUM = 1, BX_VOL = 2, BX_ETQ = 4, BX_NOME = 8 };
static float embaixo(float y, int que, int medir) {   // the foot: stats, volume, quality, and the three buttons
  float x = X(20), w = LW - X(40), y0 = y;
  char fmt[120], q[60];
  TxtEstilo eF = cabe(12.5f, 10, 1, "FLAC", w);
  formato(fmt, sizeof fmt);
  if (que & BX_NUM && fmt[0]) { if (!medir) TT(eF, fmt, LW * 0.5f, y, w, CW, 0.85f, 1); y += altE(eF) + X(12); }
  if (que & BX_VOL && lmvisual()->volume && volAgora >= 0.0f) {
    if (!medir) {
      float bx = x + X(29), bw = w - X(59), cy = y + X(9);
      ico("aj_volume-1", x + X(8), cy, X(17), CA(), 1.0f); ico("aj_volume-2", x + w - X(9), cy, X(18), CA(), 1.0f);
      gfx_cor((GfxRect){ bx, cy - X(3.5f), bw, X(7) }, 0.5f, 1, 1, 1, 0.22f);
      if (volAgora > 0.0f) gfx_cor((GfxRect){ bx, cy - X(3.5f), fmaxf(X(7), bw * volAgora), X(7) }, 0.5f, pal.ac[0], pal.ac[1], pal.ac[2], 1);
      if (!semAlvo) { volX = bx; volW = bw; ponteiro_alvo(bx, cy - X(18), bw, X(36), NULL, ptVolume, N_VOL, fase); ponteiro_alvo_arrastavel(); }
    }
    y += X(18) + X(12);
  }
  if (que & BX_ETQ && lmvisual()->etiqueta && qualidade(q, sizeof q)) { if (!medir && (que & BX_NOME || guiaA() <= 0.0f)) etiqueta(LW * 0.5f, y, 13, 0); y += X(25) + X(10); }
  if (!medir) {
    static const int ID3[3] = { N_LETRA, N_CAMINHO, N_FILA };
    static const char *const IC3[3] = { "aj_quote", "aj_audio-lines", "aj_list-music" };
    for (int i = 0; i < 3; i++) { float cx = x + w * ((float)i + 0.5f) / 3.0f; GfxRect r = { cx - X(28), y - X(9), X(56), X(42) }; int f = emFoco(ID3[i]);
      if (f) { gfx_cor(r, 0.5f, 1, 1, 1, 1); gfx_anel_fora(r, 0.5f, X(2), X(2.2f), 1, 1, 1, 1); }
      ico(IC3[i], cx, y + X(12), X(24), f ? CP : CA(), 1.0f); item(ID3[i], r);
      if (!(que & BX_NOME) && guiaA() > 0.0f) nomePilula(botaoNome(ID3[i]), cx, y - X(27), cx - w / 6.2f, cx + w / 6.2f, guiaA());   // a short phone: only while the player opens
      if (que & BX_NOME) TT(cabe(12.5f, 10, 1, botaoNome(ID3[i]), w / 3.0f - X(6)), botaoNome(ID3[i]), cx, y + X(24 + 8), w / 3.0f - X(4), CA(), 0.78f, 1); }
  }
  y += X(24);
  if (que & BX_NOME) y += X(8) + altE(E(12.5f, 1));
  return y - y0;
}
static float trilho(float y, float ate, int curto) {   // the six buttons down the right side; returns their left edge
  const char *ic[7]; int id[7], n = 0;
  float h = 43, g = 6, w, x;
  int salva = lmus_salva(curIt.id);
  if (lmvisual()->botaoGirar && !curto) { id[n] = N_GIRA; ic[n++] = "aj_rotate-cw"; }
  if (!curto) { id[n] = N_ESTILO; ic[n++] = "aj_layout-template"; }   // on a short phone these two are in the menu
  id[n] = N_MAIS; ic[n++] = "aj_ellipsis";
  id[n] = N_CORACAO; ic[n++] = salva ? "lms_heart" : "aj_heart";
  id[n] = N_ANT; ic[n++] = "lms_rewind";
  id[n] = N_PLAY; ic[n++] = NULL;
  id[n] = N_PROX; ic[n++] = "lms_forward";
  while (h > 34 && y + X((h + g) * (float)n - g) > ate) { h -= 1; if (g > 4) g -= 0.5f; }
  if (y + X((h + g) * (float)n - g) > ate) y = ate - X((h + g) * (float)n - g);
  w = X(h * 1.12f); x = LW - X(14) - w;
  for (int i = 0; i < n; i++) {
    GfxRect r = { x, y + X(h + g) * (float)i, w, X(h) };
    int f = emFoco(id[i]);
    if (f) { gfx_cor(r, 0.5f, 1, 1, 1, 1); gfx_anel_fora(r, 0.5f, X(2), X(2.2f), 1, 1, 1, 1); }
    else { gfx_cor(r, 0.5f, pal.baixo[0], pal.baixo[1], pal.baixo[2], 0.34f); gfx_cor(r, 0.5f, pal.ac[0], pal.ac[1], pal.ac[2], 0.15f); gfx_vidro_aro(r, 0.5f, 1.2f, 1, 1, 1, 0.13f); }
    if (ic[i]) ico(ic[i], r.x + w * 0.5f, r.y + X(h) * 0.5f, X(h * 0.47f), f ? CP : CA(), 1.0f); else tocando(r.x + w * 0.5f, r.y + X(h) * 0.5f, X(h * 0.46f), f ? CP : CA());
    item(id[i], r);
    { float a = guiaA();
      if (a > 0.0f) { const char *s = botaoNome(id[i]); TxtEstilo e = E(13, 1); float tw = fminf(larg(e, s), LW * 0.5f), px = x - X(10) - tw - X(20); GfxRect p = { px, r.y + X(h * 0.5f - 13), tw + X(20), X(26) };
        gfx_cor(p, 0.5f, pal.baixo[0] * 0.8f, pal.baixo[1] * 0.8f, pal.baixo[2] * 0.8f, 0.90f * a); TT(e, s, px + X(10), p.y + (p.h - altE(e)) * 0.5f, tw + 2.0f, CW, a, 0); } }
  }
  return x;
}
static float nomes(float x, float y, float w, float fs, int comDe, int medir) {
  TxtEstilo t = cabe(fs, fs * 0.72f, 1, curIt.titulo, w), a = E(16.5f, 0), d = E(13, 1);
  float y0 = y;
  char q[200];
  if (!medir) corrida(t, curIt.titulo, x, y, w, CA(), 0);
  y += altE(t) + X(2);
  if (!medir) { int f = emFoco(N_ARTISTA); quemAgora(q, sizeof q); if (f) gfx_cor((GfxRect){ x - X(8), y - X(2), fminf(w, larg(a, q)) + X(16), altE(a) + X(4) }, 0.5f, 1, 1, 1, 1); TT(a, q, x, y, w, f ? CP : CA(), 0.85f, 0); item(N_ARTISTA, (GfxRect){ x, y - X(3), w * 0.8f, altE(a) + X(6) }); }
  y += altE(a);
  if (comDe) { y += X(4); if (!medir) { if (hitMostra()) { hitTexto(q, sizeof q); ico("aj_flame", x + X(7), y + altE(d) * 0.5f, X(14), COURO, 1.0f); TT(d, q, x + X(19), y, w - X(19), COURO, 1.0f, 0); item(N_HIT, (GfxRect){ x, y - X(3), fminf(w, larg(d, q) + X(22)), altE(d) + X(6) }); } else { deTexto(q, sizeof q); TT(d, q, x, y, w, CW, 1.0f, 0); } } y += altE(d); }
  return y - y0;
}
static void linhaHoras(float x, float y, float w) {   // time, bar, time left, in one line
  char a[24], b[28];
  TxtEstilo e = E(12.5f, 1);
  float la, lb;
  horas(a, sizeof a, b, sizeof b);
  la = larg(e, a); lb = larg(e, b);
  TT(e, a, x, y - altE(e) * 0.5f, la + 2.0f, CW, 1.0f, 0); TT(e, b, x + w, y - altE(e) * 0.5f, lb + 2.0f, CW, 1.0f, 2);
  linhaTempo(x + la + X(11), y - X(3), w - la - lb - X(22), 6);
}
static void alca(void) { GfxRect g = { LW * 0.5f - X(22), X(12), X(44), X(5) }; gfx_cor(g, 0.5f, 1, 1, 1, 0.5f); if (cel()) item(I_VOLTAR, (GfxRect){ LW * 0.5f - X(60), 0, X(120), X(36) }); }
static void emPe(void) {
  float cv = semAlvo || pv_.on || estAgora() == LMV_TELE ? 0.0f : cvT;
  int vid = cv >= 0.5f;
  static const int TIRA[4] = { BX_NOME, BX_NUM, BX_ETQ, BX_VOL };
  int e = estAgora(), m = maqAgora(), que = BX_NUM | BX_VOL | BX_ETQ | BX_NOME, nL = lmvisual()->letra;
  float W1 = LW / U, H1 = LH / U, k, hb, yb, xl = X(20), xr, lw, cx = 0, cy = 0, R = 0, ox, topo;
  volumeLer();
  // A short phone gives up the small things first, so the picture and the words keep their size.
  for (int i = 0; i < 4 && embaixo(0, que, 1) > LH * 0.212f; i++) que &= ~TIRA[i];
  hb = embaixo(0, que, 1); yb = LH - hb - X(H1 < 700.0f ? 12 : 18);
  arcOn = curOn = 0;
  if (vid) e = LMV_CAPA;
  if (e == LMV_CAPA) {
    float ht, hl, y, fs = 21, w = LW - X(44), foto_, bot = X(42 * 3 + 20);
    char de[200];
    TxtEstilo t = E(25, 1), a = E(16.5f, 0), d = E(13, 1);
    int comEst = lmvisual()->botaoGirar, longo;
    xl = X(22);
    longo = larg(t, curIt.titulo) > w - bot - X(56);   // a long title: rotate and style stay in the menu, the words get the room
    if (longo) comEst = 0;
    ht = altE(t) + X(2) + altE(a) + X(5) + altE(d) + X(12);
    hl = letras(0, 0, w, fs, nL, 0, 1);
    if (hl > 0.0f) hl += X(18);
    topo = yb - X(16) - X(72) - X(18) - X(41) - hl - ht;
    if (topo < (vid ? LW * 0.5625f + X(150) : LW * 0.72f) && nL == 3) { nL = 1; topo += hl; hl = letras(0, 0, w, fs, 1, 0, 1); if (hl > 0.0f) hl += X(16); topo -= hl; }
    if (topo < (vid ? LW * 0.5625f + X(132) : LW * 0.60f) && hl > 0.0f) { topo += hl; hl = 0.0f; nL = 0; }
    foto_ = fminf(topo + X(34), LW * 1.12f);
    if (cv > 0.0f) {   // the video, the whole width, between the switch and the words
      float h = LW * 0.5625f, y0 = X(94), sobra = topo - y0 - h - X(48), bw = LW;
      int etqs = sobra >= -1.0f;
      if (!etqs && topo - y0 - X(12) < h) { h = fmaxf(X(90), topo - y0 - X(12)); bw = h / 0.5625f; }   // a short phone: a smaller picture, never under the words
      GfxRect b = { (LW - bw) * 0.5f, y0 + fmaxf(0.0f, fminf(sobra * 0.5f, X(60))), bw, h }, a = { 0, 0, LW, foto_ };
      if (cv >= 1.0f) painelVideo(b, bw < LW ? X(18) : 0.0f, 40); else vira(a, b, 0.0f, bw < LW ? X(18) : 0.0f);
      if (vid && etqs) { selosDoVideo(xl, b.y + h + X(12), w, 12.5f, 0); if (sobra > X(40)) topo = b.y + h + X(48) + fmaxf(0.0f, topo - (b.y + h + X(48))) * 0.4f; }
    } else { GfxRect r = { 0, 0, LW, foto_ };
      capaEm(r, 0.0f); ambDerrete(foto_ * 0.52f, foto_);
      if (foto_ < topo - X(20)) topo = foto_ + (topo - foto_) * 0.4f; }
    alca();
    if (temDuas()) interruptor(LW * 0.5f, X(38), 40, 14, 1);
    y = topo;
    if (hitMostra() && cv <= 0.0f) { hitTexto(de, sizeof de); chPilula(N_HIT, xl, topo - X(40), w, de, 13.5f, 0); }
    if (!comEst) bot = longo ? X(42 + 10 - 14) : X(42 * 2 + 10);
    corrida(t, curIt.titulo, xl, y, w - bot - X(56), CW, 0);
    { float by = y + (altE(t) + altE(a)) * 0.5f, bx = xl + w - X(21);
      int salva = lmus_salva(curIt.id);
      redondo(N_MAIS, bx, by, 42, "aj_ellipsis", 0); bx -= X(52); redondo(N_CORACAO, bx, by, 42, salva ? "lms_heart" : "aj_heart", salva); if (!longo) bx -= X(52), redondo(N_ESTILO, bx, by, 42, "aj_layout-template", 0);
      if (comEst) { bx -= X(52); redondo(N_GIRA, bx, by, 42, "aj_rotate-cw", 0); }
      if (guiaA() > 0.0f) {   // four in a row leave no room for four names: one after the other, from the left
        static const int G[4] = { N_GIRA, N_ESTILO, N_CORACAO, N_MAIS };
        int n = comEst ? 4 : longo ? 2 : 3, k = (int)((float)(agoraT - guiaEm) / 5000.0f * (float)n);
        if (k < n) nomePilula(botaoNome(G[4 - n + k]), bx + X(52) * (float)k, by + X(25), xl, xl + w, guiaA()); } }
    y += altE(t) + X(2);
    { char q[200]; int f = emFoco(N_ARTISTA); quemAgora(q, sizeof q); if (f) gfx_cor((GfxRect){ xl - X(8), y - X(2), fminf(w - bot - X(56), larg(a, q)) + X(16), altE(a) + X(4) }, 0.5f, 1, 1, 1, 1); TT(a, q, xl, y, w - bot - X(56), f ? CP : CA(), 1.0f, 0); item(N_ARTISTA, (GfxRect){ xl, y - X(3), w * 0.5f, altE(a) + X(6) }); }
    y += altE(a) + X(5);
    deTexto(de, sizeof de); TT(d, de, xl, y, w, CW, 1.0f, 0);
    y = topo + ht;
    if (hl > 0.0f) { letras(xl, y, w, fs, nL, 0, 0); y += hl; }
    barra(xl, y, w); y += X(41) + X(18);
    transporte(xl, y, w, 1);
    embaixo(yb, que, 0);
    return;
  }
  // The other styles: a thing on top, words on the left, six buttons on the right.
  { int red = e == LMV_VINIL || e == LMV_FIGURA || e == LMV_CAIXA;
    float base = red ? 484 : e == LMV_FOTO ? 440 : e == LMV_POSTER ? 432 : e == LMV_TELE ? 412 : 356, lin = e == LMV_TELE ? 398 : e == LMV_FITA ? 330 : 342, texto = 190;   int curto = 0;   // where the thing ends in the drawing; what the words need
    k = fminf(W1 / 390.0f, (yb / U - texto) / base);
    if (!red && e != LMV_POSTER) {   // here the buttons go below the thing and its time line
      curto = yb / U - 8.0f - (e == LMV_FOTO ? 382 : e == LMV_TELE ? 422 : 366) * k < (lmvisual()->botaoGirar ? 7 : 6) * 39.0f;
      if (curto) k = fminf(k, (yb / U - 222.0f) / base);
    }
    if (k < 0.45f) k = 0.45f;
    ox = X((W1 - 390.0f * k) * 0.5f);
#define PX(v) (ox + X((v) * k))
#define PY(v) X((v) * k)
    if (e == LMV_VINIL || e == LMV_FIGURA) {
      vinilCheio(PX(-200), PY(-24), X(624 * k), e == LMV_FIGURA, &cx, &cy, &R);
      arco(cx, cy, R * 1.06f, 20, 68, X(5), 0.22f); arcoHoras(cx, cy, R * 1.06f, 14.0f, 76.0f, 12.5f);
    } else if (e == LMV_CAIXA) {
      cx = PX(64); cy = PY(228); R = 2.873f / 6.5f * X(574 * k);
      ondas(cx, cy, X(288 * k), simples() ? 2 : 4, X(20 * k)); caixaSom(cx, cy, X(574 * k));
      arco(cx, cy, R, -40, 60, X(6), -0.45f); arcoHoras(cx, cy, R, -46.5f, 67, 11.5f);
    } else if (e == LMV_FOTO) {
      Curva c = { { 0, 408, 150, 404, 290, 356, 390, 296 } };
      float h = 408.0f * k * (W1 > 390.0f * k ? 1.0f : 1.0f);
      for (int i = 0; i < 8; i++) c.p[i] = i & 1 ? c.p[i] * k : c.p[i] * W1 / 390.0f;
      { float lado = fmaxf(W1, h) + 6.0f;
        GfxRect capa = { (W1 - lado) * 0.5f, (h - lado) * 0.3f, lado, lado + 2.0f };
        if (capa.y + capa.h < h) capa.y = h - capa.h + 1.0f;
        fotoCheia(&c, capa, (GfxRect){ 0, 286.0f * k, W1, h + 60.0f - 286.0f * k }, 1, 14, 1.0f, 0.13f, 0.86f, 5, lmvisual()->marcas ? 26 : 0, 17, 12.5f);
        // under the band nothing of the photograph may be left
        if (capa.y + capa.h > h + 59.0f) { GfxRect r = { 0, X(h + 59.0f), LW, X(capa.y + capa.h - h - 58.0f) }; float b[3];
          if (ambT[ambK]) { GfxRecorteAnt q = gfx_recorte_dentro(r.x, r.y, r.w, r.h); gfx_logo((GfxRect){ 0, 0, LW, LH }, ambT[ambK], 1.0f); gfx_recorte_voltar(q); }
          else { ambCor(0.5f, (h + 60.0f) / H1, b); gfx_cor(r, 0, b[0], b[1], b[2], 1); } } }
    } else if (e == LMV_POSTER) poster(PX(-6), PY(-4), X(310 * k));
    else if (e == LMV_TELE) tele(PX(20), X(fmaxf(150.0f * k, 86.0f + 54.0f * k)), X(350 * k));
    else if (e == LMV_FITA) fita(PX(-3), PY(46), X(396 * k), 1);
    else { static const float P[4][3] = { { -3, 16, 396 }, { 28, 4, 334 }, { -3, 12, 396 }, { -3, 14, 396 } }; maquina(m, PX(P[m][0]), PY(P[m][1]), X(P[m][2] * k)); }
    if (cv > 0.0f) someNoQuarto((GfxRect){ 0, 0, LW, PY(base) });
    alca();
    if (temDuas()) interruptor(LW * 0.5f, X(38), 40, 14, 1);
    if (arcOn || curOn) {
      if (!pv_.on && nIt < PK_ITENS) it[nIt++] = (Item){ N_BARRA, 1, curOn ? (GfxRect){ X(20), PY(372), LW * 0.5f, X(30) } : (GfxRect){ cx + R * 0.80f, cy + R * 0.25f, R * 0.25f, R * 0.35f } };
      if (cel() && !semAlvo) { if (curOn) ponteiro_alvo(0, PY(300), LW, PY(150), NULL, ptArco, N_BARRA, fase); else ponteiro_alvo(cx + R * 0.30f, cy + (e == LMV_CAIXA ? -R * 0.6f : R * 0.25f), R * 0.95f, R * (e == LMV_CAIXA ? 1.4f : 0.95f), NULL, ptArco, N_BARRA, fase); ponteiro_alvo_arrastavel(); }
    }
    topo = PY(base) + X(4);
    { float yt = e == LMV_POSTER ? PY(350) : e == LMV_FOTO ? fmaxf(PY(378), PY(330) + X(44)) : e == LMV_VINIL || e == LMV_FIGURA || e == LMV_CAIXA ? PY(372) : fmaxf(topo + X(8), PY(lin) + X(30)), yB = yb - X(8);
      xr = trilho(yt, yB, curto); }
    lw = xr - xl - X(14);
    if (red) {
      float y = topo, h = nomes(xl, y, lw, 26, 1, 1), fs = 18, l;
      l = letras(xl, 0, lw, fs, nL, 0, 1);
      if (nL == 3 && y + h + X(8) + l > yb) { nL = 1; l = letras(xl, 0, lw, fs, 1, 0, 1); }
      nomes(xl, y, lw, 26, y + h + X(6) + l <= yb, 0);
      if (y + h + X(6) + l > yb) h = nomes(xl, y, lw, 26, 0, 1);
      if (y + h + l <= yb + X(4) && l > 0.0f) letras(xl, y + h + X(8), lw, fs, nL, 0, 0);
    } else if (e == LMV_POSTER) {
      float y = PY(420), h, l;
      linhaHoras(xl, y, lw); y += X(18);
      h = nomes(xl, y, lw, 24, 1, 1); l = letras(xl, 0, lw, 21, nL, 0, 1);
      if (nL == 3 && y + h + X(14) + l > yb) { nL = 1; l = letras(xl, 0, lw, 21, 1, 0, 1); }
      nomes(xl, y, lw, 24, 1, 0);
      if (l > 0.0f && y + h + X(8) + l <= yb + X(4)) letras(xl, y + h + X(14), lw, 21, nL, 0, 0);
    } else {
      float h = nomes(xl, 0, lw, 27, 1, 1), y = topo, l, fs = e == LMV_FOTO ? 25 : 27, lim;
      if (e != LMV_FOTO) { linhaHoras(xl, PY(lin) + X(4), LW - X(40)); y = PY(lin) + X(36); }
      else y += X(10);
      lim = yb - X(10) - h;
      nomes(xl, lim, lw, 27, 1, 0);
      l = letras(xl, 0, lw, fs, nL, 0, 1);
      while (l > lim - y - X(6) && fs > 17) { fs -= 1; l = letras(xl, 0, lw, fs, nL, 0, 1); }
      if (l > lim - y && nL == 3) { nL = 1; l = letras(xl, 0, lw, fs, 1, 0, 1); }
      if (l > 0.0f && l <= lim - y + X(4)) letras(xl, y, lw, fs, nL, 0, 0);
    }
    embaixo(yb, que, 0);
#undef PX
#undef PY
  }
}
static float telaToca(void) {
  char b[640];
  if (!curTem) { fundo(LH * 0.4f); vazio("aj_music", i18n("Nada tocando"), LH * 0.38f); voltarCel(0.0f); return LH; }
  snprintf(estArte, sizeof estArte, "%s", capaDe(&curIt, b, sizeof b));
  if (!pv_.on) { corDaTela(estArte); if (!semAlvo && lmus_versao() == LMK_CLIPE) lmus_clipe_ver(); if (estAgora() == LMV_MAQUINA) lmstudio_ui_som_preparar(); }
  ambiente();
  if (retr()) emPe(); else { deitado(); if (!semAlvo) voltarCel(0.0f); }
  return LH;
}

// --- Lyrics: the words, how they sound and what they mean, one under the other ------------------------
static void ptLinha(int i, int f) {
  const LmLetra *l = letraAgora();
  if (f != fase || !l || !l->sincronizada || i < 0 || i >= l->n) return;
  manualAte = 0;
  lmus_letra_ir(l->linhas[i].ms);
}
static TxtEstilo eVerso(int atual) { return retr() ? E(atual ? 26 : 23, 1) : E(atual ? 48 : 40, 1); }
static float estrofe(const LmLetra *l, int i, int at, float x, float y, float w, int desenha) {   // one line with its two companions; its height
  const char *s = linhaTxt(l, i), *t = NULL;
  TxtEstilo e = eVerso(i == at || !l->sincronizada), m = E(retr() ? 14.5f : 21, 0);
  float h, a = !l->sincronizada ? 0.94f : i == at ? 1.0f : i < at ? 0.34f : 0.46f;
  static char r[600];
  if (!s[0]) return X(retr() ? 16 : 26);
  h = desenha ? versos(e, s, x, y, w, i == at && l->sincronizada ? cantado(l, i, posLetra()) : -1, a, 0.42f, CW, 4) : altE(e) * 1.06f * (float)quebra(e, s, w, 4)->n;
  if (ajustes_lm_romanizar()) {
    lms_romanizar(s, r, sizeof r);
    if (r[0] && strcmp(r, s)) { h += X(4); if (desenha) versos(m, r, x, y + h, w, -1, fminf(1.0f, a * 1.5f), 0, CA(), 2); h += altE(m) * 1.06f * (float)quebra(m, r, w, 2)->n; }
  }
  if (ajustes_lm_traduzir()) t = lmletra_traducao(lmus_letra_id(), tlIdioma(), i);
  if (t && t[0] && strcmp(t, s)) { h += X(4); if (desenha) versos(m, t, x, y + h, w, -1, fminf(0.86f, a * 1.4f), 0, CW, 2); h += altE(m) * 1.06f * (float)quebra(m, t, w, 2)->n; }
  return h;
}
static float telaLetra(void) {
  const LmLetra *l;
  float x, w, y0, y1, g = X(retr() ? 16 : 24), base;
  char b[640], quem[200];
  const char *capa = capaDe(&curIt, b, sizeof b);
  int at = -1, est, rom = ajustes_lm_romanizar(), trd = ajustes_lm_traduzir(), off, de;
  if (!curTem) return telaToca();
  snprintf(estArte, sizeof estArte, "%s", capa);
  corDaTela(capa);
  fundo(LH * 0.4f);
  l = letraAgora(); est = lmletra_estado(lmus_letra_id()); off = lmus_letra_ajuste();
  quemAgora(quem, sizeof quem);
  if (strcmp(letDe, lmus_letra_id())) { snprintf(letDe, sizeof letDe, "%s", lmus_letra_id()); ancora = -1; ancDesl = 0.0f; manualAte = 0; }
  if (retr()) { x = X(20); w = LW - X(40); y0 = X(158); y1 = LH - X(154); }
  else { x = mE() + fminf(X(414), LW * 0.34f); w = LW - x - X(72); y0 = X(cel() ? 74 : 112); y1 = LH; }
  base = y0 + (y1 - y0) * (retr() ? 0.22f : 0.24f);
  // the lines, around the one that is sung
  if (l && l->n > 0) {
    if (l->sincronizada) at = lmletra_linha_em(l->linhas, l->n, posLetra());
    { int alvo = manualAte && agoraT < manualAte ? ancora : l->sincronizada ? at : ancora;
      if (alvo < 0) alvo = 0;
      if (alvo >= l->n) alvo = l->n - 1;
      if (ancora < 0 || ancora >= l->n) { ancora = alvo; ancDesl = 0.0f; }
      while (ancora < alvo) { float h = estrofe(l, ancora, at, x, 0, w, 0) + g; ancDesl = ancora + 6 < alvo ? 0.0f : ancDesl + h; ancora++; }
      while (ancora > alvo) { ancora--; { float h = estrofe(l, ancora, at, x, 0, w, 0) + g; ancDesl = ancora > alvo + 6 ? 0.0f : ancDesl - h; } } }
    if (animRed()) ancDesl = 0.0f;
    { GfxRecorteAnt r = gfx_recorte_dentro(0, y0, LW, y1 - y0);
      float y = base + ancDesl + letArrasto, ini = y;
      for (int i = ancora; i < l->n && y < y1; i++) { float h = estrofe(l, i, at, x, y, w, 1);
        if (l->sincronizada && y + h > y0) { float a = fmaxf(y0, y), c = fminf(y1, y + h); if (c > a) ponteiro_alvo(x, a, w, c - a, NULL, ptLinha, i, fase); }
        if (manualAte && agoraT < manualAte && i == ancora && !cel()) gfx_cor((GfxRect){ x - X(20), y + X(6), X(5), h - X(12) }, 0.5f, 1, 1, 1, 0.9f);
        y += h + g; }
      y = ini;
      for (int i = ancora - 1; i >= 0 && y > y0; i--) { float h = estrofe(l, i, at, x, 0, w, 0); y -= h + g; estrofe(l, i, at, x, y, w, 1);
        if (l->sincronizada && y + h > y0) { float a = fmaxf(y0, y); ponteiro_alvo(x, a, w, y + h - a, NULL, ptLinha, i, fase); } }
      gfx_recorte_voltar(r);
      { static const float P[2] = { 0, 1 }; const unsigned V[2] = { H4(pal.alto, 1), H4(pal.alto, 0) };   // the lines melt under the buttons
        gfx_degrade((GfxRect){ x - X(24), y0 - 1.0f, w + X(48), X(26) }, 0, 0, 2, P, V); } }
  } else if (est == LML_BUSCANDO || est == LML_NADA) { esperando((y0 + y1) * 0.5f - X(30)); PC(E(16, 0), i18n("Buscando letra…"), x + w * 0.5f, (y0 + y1) * 0.5f + X(12), w, (Cor){ 220, 224, 232 }); }
  else PC(E(retr() ? 17 : 22, 0), i18n("Sem letra disponível para esta música."), x + w * 0.5f, (y0 + y1) * 0.5f - X(20), w, (Cor){ 220, 224, 232 });
  de = nIt;
  if (retr()) {   // head: cover, name, buttons; foot: bar and transport
    foto(capa, (GfxRect){ x, X(50), X(52), X(52) }, 0.18f, 0);
    TT(E(15.5f, 1), curIt.titulo, x + X(64), X(54), w - X(118), CW, 1.0f, 0);
    TT(E(13.5f, 0), quem, x + X(64), X(76), w - X(118), CA(), 1.0f, 0);
    circulo(L_FECHA, x + w - X(21), X(76), 42, "aj_x", 0);
    { float bw = (w - X(20)) * 0.5f; bt(L_ROM, x, X(110), 36, i18n("Romanizar"), "aj_type", rom ? 1 : 0, bw - X(34)); bt(L_TRAD, x + bw - X(26), X(110), 36, i18n("Traduzir"), "aj_languages", trd ? 1 : 0, bw - X(34));
      if (l && l->sincronizada) { circulo(L_MENOS, x + w - X(58), X(128), 34, "aj_minus", 0); circulo(L_MAIS, x + w - X(17), X(128), 34, "aj_plus", 0); } }
    { int n0 = nIt; barra(x, LH - X(142), w); if (tela_.on) nIt = n0; }   // turned TV: up and down walk the lines, so nothing down here can be chosen
    if (!tela_.on) transporte(x, LH - X(98), w, 0);
  } else {
    float cv = fminf(X(330), fminf(LW * 0.27f, LH - X(260))), cx = mE() + X(16), cy, bx = LW - X(72), by = X(cel() ? 20 : 56);
    if (cv > X(90)) {
      cy = (LH - cv) * 0.5f - X(30);
      if (cvVideo()) { float h = cv * 0.5625f; cy += (cv - h) * 0.5f; painelVideo((GfxRect){ cx, cy, cv, h }, X(16), 38); cy += h + X(18); }
      else { foto(capa, (GfxRect){ cx, cy, cv, cv }, X(16) / cv, 0); cy += cv + X(18); }
      TT(E(21, 1), curIt.titulo, cx, cy, cv, CW, 1.0f, 0); cy += altE(E(21, 1)) + X(3);
      TT(E(15, 0), quem, cx, cy, cv, CA(), 1.0f, 0); cy += altE(E(15, 0)) + X(18);
      gfx_cor((GfxRect){ cx, cy, cv, X(5) }, 0.5f, 1, 1, 1, 0.2f); gfx_cor((GfxRect){ cx, cy, fmaxf(X(5), cv * progresso()), X(5) }, 0.5f, pal.ac[0], pal.ac[1], pal.ac[2], 1);
    }
    if (!cel()) bx = fminf(bx, ilha_limite_dir(by, by + X(46), X(16), LW - X(72)));
    bx -= X(46); bt(L_FECHA, bx, by, 46, NULL, "aj_x", 0, 0);
    { float a = btL(46, i18n("Traduzir"), 15.5f), c = btL(46, i18n("Romanizar"), 15.5f);
      bx -= a + X(12); bt(L_TRAD, bx, by, 46, i18n("Traduzir"), "aj_languages", trd ? 1 : 0, a);
      bx -= c + X(12); bt(L_ROM, bx, by, 46, i18n("Romanizar"), "aj_type", rom ? 1 : 0, c); }
    if (l && l->sincronizada) { bx -= X(58); bt(L_MAIS, bx, by, 46, NULL, "aj_plus", 0, 0); bx -= X(58); bt(L_MENOS, bx, by, 46, NULL, "aj_minus", 0, 0);
      if (off) { char t[32]; snprintf(t, sizeof t, "%+.1f s", (double)off / 1000.0); TT(E(14, 1), t, bx - X(12), by + X(15), X(90), CA(), 1.0f, 2); } }
  }
  if (retr() && off && l && l->sincronizada) { char t[32]; snprintf(t, sizeof t, "%+.1f s", (double)off / 1000.0); TT(E(12.5f, 1), t, x + w - X(37), X(146), X(80), CA(), 1.0f, 1); }
  fixar(de);
  return LH;
}

// --- Queue ----------------------------------------------------------------------------------------------
static Uint32 filaLida;
static void filaLer(void) {
  if (filaLida && agoraT - filaLida < 250u && lFila.v) return;
  filaLida = agoraT ? agoraT : 1u;
  listaPor(&lFila, tmpIt, lmus_a_seguir(tmpIt, LM_FILA_MAX > LT_MAX_ITENS + 10 ? LT_MAX_ITENS + 10 : LM_FILA_MAX));
}
static float telaFila(void) {
  float x, w, y, h = retr() ? 58 : 68;
  char b[640];
  int de;
  if (!curTem) return telaToca();
  filaLer();
  corPedir(capaDe(&curIt, b, sizeof b));
  fundo(LH * 0.34f);
  if (retr()) {
    x = X(12); w = LW - X(24); y = X(52) - tl.rol;
    TT(E(26, 1), i18n("Fila"), X(20), y, w - X(120), CW, 1.0f, 0);
    circulo(Q_ALEA, LW - X(80), y + X(15), 40, "aj_shuffle", lmus_aleatorio() ? 1 : 0); circulo(I_VOLTAR, LW - X(34), y + X(15), 40, "aj_x", 0);
    y += X(54);
    { GfxRect r = { x, y, w, X(82) };
      painel(r, 18);
      foto(capaDe(&curIt, b, sizeof b), (GfxRect){ x + X(12), y + X(11), X(60), X(60) }, 0.16f, 0);
      TT(E(16, 1), curIt.titulo, x + X(86), y + X(20), w - X(150), CA(), 1.0f, 0); TT(E(13.5f, 0), curIt.canal, x + X(86), y + X(43), w - X(150), CW, 0.7f, 0);
      item(Q_ATUAL, r);
      ico(lmus_estado() == LM_TOCANDO ? "aj_pause" : "aj_play", x + w - X(32), y + X(41), X(24), CW, 1.0f); item(N_PLAY, (GfxRect){ x + w - X(62), y + X(8), X(58), X(66) }); }
    y += X(82) + X(22);
    TT(E(19, 1), i18n("A seguir"), X(20), y, w - X(180), CW, 1.0f, 0);
    if (lFila.n) { float bw = fminf(btL(36, i18n("Salvar como playlist"), 14.5f), w * 0.62f); bt(Q_SALVA, x + w - bw - X(6), y - X(5), 36, i18n("Salvar como playlist"), "aj_plus", 0, bw); }
    y += X(38);
  } else {
    float cv = fminf(X(400), fminf(LW * 0.32f, LH - X(230))), cx = mE() + X(16), cy;
    de = nIt;
    cy = (LH - cv) * 0.5f - X(30);
    if (!cel() || cy > X(92)) TT(E(14.5f, 1), i18n("Tocando agora"), cx, cy - X(28), cv, CA(), 1.0f, 0);
    foto(capaDe(&curIt, b, sizeof b), (GfxRect){ cx, cy, cv, cv }, X(18) / cv, 0);
    cy += cv + X(18);
    TT(E(25, 1), curIt.titulo, cx, cy, cv, CW, 1.0f, 0); TT(E(16, 0), curIt.canal, cx, cy + altE(E(25, 1)) + X(4), cv, CA(), 1.0f, 0);
    x = cx + cv + X(68); w = LW - x - X(64);
    { float dir = x + w, a = btL(42, i18n("Salvar como playlist"), 14.5f), c = btL(42, i18n("Aleatório"), 14.5f), ty = X(44), lt;
      if (!cel()) dir = fminf(dir, ilha_limite_dir(ty, ty + X(42), X(16), dir));
      lt = larg(E(26, 1), i18n("A seguir")) + X(20);
      if (x + lt + a + c + X(12) > dir) { a = c = X(42); }
      TT(E(26, 1), i18n("A seguir"), x, ty + X(5), dir - x - a - c - X(24), CW, 1.0f, 0);
      if (lFila.n) bt(Q_SALVA, dir - a, ty, 42, a > X(43) ? i18n("Salvar como playlist") : NULL, "aj_plus", 0, a);
      bt(Q_ALEA, dir - a - c - X(12), ty, 42, c > X(43) ? i18n("Aleatório") : NULL, "aj_shuffle", lmus_aleatorio() ? 2 : 0, c); }
    fixar(de);
    y = X(108) - tl.rol;
    if (cel()) voltarCel(0.0f);
  }
  fon[0].c = NULL; fon[0].f = lFila.v; fon[0].n = lFila.n; fon[0].nome = NULL; fon[0].p = NULL; fon[0].propria = -1;
  { float topo = retr() ? 0.0f : X(100);
    GfxRecorteAnt r = gfx_recorte_dentro(x - X(12), topo, w + X(24), LH - topo);
    cy0 = topo;
    for (int i = 0; i < lFila.n; i++) { linha(ID(0, i), &lFila.v[i], x, y, w, h, -1, FL_CAPA | FL_MOVE, NULL); y += X(h); }
    if (!lFila.n) { TT(E(15, 0), i18n("A fila acaba nesta música."), x + X(retr() ? 8 : 0), y + X(6), w, CW, 0.7f, 0); y += X(44); }
    y += X(14);
    { int lig = ajustes_lm_radio_fim(), fam = ajustes_lm_autoplay_estilo() == 0;
      TxtEstilo t = E(15.5f, 1), s = E(13, 0);
      const char *a0 = i18n("Depois, músicas parecidas"), *a = i18n("Familiar"), *c = i18n("Descoberta"), *sb = i18n("A música continua quando a fila acaba");
      float wa = btL(40, a, 14.5f) - X(20), wc = btL(40, c, 14.5f) - X(20), wk = X(56), tx = x + X(48), larga = wa + wc + wk + X(40);
      int junto = !retr() && w > larga + X(230) && larg(s, sb) <= w - larga - X(58) && larg(t, a0) <= w - larga - X(58);
      GfxRect p = { x, y, w, junto ? X(76) : lig ? X(144) : X(82) };
      int f = emFoco(Q_AUTO);
      painel(p, 18);
      ico("aj_sparkles", x + X(26), y + X(junto ? 38 : 34), X(22), CA(), 1.0f);
      TT(junto ? t : cabe(15.5f, 11, 1, a0, w - X(130)), a0, tx, y + X(junto ? 17 : 14), junto ? w - larga - X(58) : w - X(130), CW, 1.0f, 0);
      if (junto) TT(s, sb, tx, y + X(17) + altE(t) + X(1), w - larga - X(58), CW, 0.66f, 0);
      else versos(s, sb, tx, y + X(14) + altE(t) + X(1), w - X(130), -1, 0.66f, 0, CW, 2);
      { float cyk = y + X(junto ? 38 : 34), kx = junto ? x + w - larga + X(20) + X(46) : x + w - X(16);
        GfxRect k = { kx - X(50), cyk - X(16), X(50), X(32) };
        if (f) gfx_anel_fora(k, 0.5f, X(2.5f), X(2.4f), 1, 1, 1, 1);
        gfx_cor(k, 0.5f, lig ? pal.ac[0] : 1, lig ? pal.ac[1] : 1, lig ? pal.ac[2] : 1, lig ? 1.0f : 0.2f);
        gfx_cor((GfxRect){ lig ? k.x + k.w - X(28) : k.x + X(4), k.y + X(4), X(24), X(24) }, 0.5f, lig ? 0.06f : 0.95f, lig ? 0.07f : 0.95f, lig ? 0.09f : 0.95f, 1);
        item(Q_AUTO, k);
        if (lig) { float bx = junto ? x + w - wa - wc - X(26) : tx, by = junto ? y + X(18) : y + X(90); bt(Q_FAM, bx, by, 40, a, NULL, fam ? 1 : 0, wa); bt(Q_DESC, bx + wa + X(10), by, 40, c, NULL, fam ? 0 : 1, wc); } }
      y += p.h + X(20); }
    gfx_recorte_voltar(r); }
  return y + tl.rol;
}
