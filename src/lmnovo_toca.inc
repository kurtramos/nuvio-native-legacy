// LEGACYMUSIC V3: Now playing (Cover and Vinyl), the lyrics and the queue. Poster, Tape and
// Hardware are Studio's, opened over this look (lmstudio_ui.h).

static float vinAng, bracoT;
static int ancora = -1; static float ancDesl; static Uint32 manualAte; static char letDe[24];
static float letArrasto;

// --- the lyric line that is sung ---------------------------------------------------------------
static const char *tlIdioma(void) {
  int i = ajustes_idioma();
  return i == IDIOMA_ZHCN ? "zh-CN" : i == IDIOMA_ZHTW ? "zh-TW" : idioma_iso(i);
}
static int posLetra(void) { return (int)(lmus_pos() * 1000.0) + lmstudio_lib_offset_obter(curIt.id); }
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

// --- pieces of the player ------------------------------------------------------------------------
static float barX, barW;
static void ptBarra(int a, int b) {
  double d = lmus_dur();
  (void)a;
  if (b != fase || d < 1.0 || barW < 2.0f) return;
  lmus_buscar(d * (double)anim_clamp((ponteiro_x() / laEsc() - barX) / barW, 0.0f, 1.0f));
}
static float barra(float x, float y, float w) {   // the bar and the times; returns the height
  int f = emFoco(N_BARRA);
  float h = X(f ? 9 : 6), k = progresso(), bh = X(6);
  char a[24], b[24], c[28];
  TxtEstilo e = E(13.5f, 1);
  double d = lmus_dur(), p = lmus_pos();
  if (nIt < PK_ITENS) it[nIt++] = (Item){ N_BARRA, 1, { x, y, w, bh } };
  y += (bh - h) * 0.5f;
  gfx_cor((GfxRect){ x, y, w, h }, 0.5f, 1, 1, 1, 0.20f);
  if (k > 0.0f) gfx_cor((GfxRect){ x, y, fmaxf(h, w * k), h }, 0.5f, pal.ac[0], pal.ac[1], pal.ac[2], 1.0f);
  if (f) { float t = X(20); gfx_cor((GfxRect){ x + w * k - t * 0.5f, y + (h - t) * 0.5f, t, t }, 0.5f, 1, 1, 1, 1); }
  barX = x; barW = w;
  { float m = X(cel() ? 40 : 28); ponteiro_alvo(x, y + h * 0.5f - m * 0.5f, w, m, ptFoco, ptBarra, N_BARRA, fase); ponteiro_alvo_arrastavel(); }
  y += h + X(9);
  tempo((long)p, a, sizeof a); tempo(d > p ? (long)(d - p + 0.5) : 0, b, sizeof b); snprintf(c, sizeof c, "-%s", b);
  TT(e, a, x, y, w * 0.4f, CW, 0.74f, 0);
  if (d > 0.5) TT(e, c, x + w, y, w * 0.4f, CW, 0.74f, 2);
  return bh + X(9) + altE(e);
}
static void soIcone(int id, float cx, float cy, float t, const char *ic, int on, float alvoL) {
  int f = emFoco(id);
  GfxRect r = { cx - X(alvoL) * 0.5f, cy - X(alvoL) * 0.5f, X(alvoL), X(alvoL) };
  if (f) { gfx_cor(r, 0.5f, 1, 1, 1, 1); gfx_anel_fora(r, 0.5f, X(2), X(2.2f), 1, 1, 1, 1); }
  ico(ic, cx, cy, X(t), f ? CP : on ? CA() : CW, 1.0f);
  if (on && !f) gfx_cor((GfxRect){ cx - X(2.5f), cy + X(t) * 0.5f + X(6), X(5), X(5) }, 0.5f, pal.ac[0], pal.ac[1], pal.ac[2], 1);
  item(id, r);
}
static float transporte(float x, float y, float w, int completo) {
  float d = 72, cy = y + X(d) * 0.5f, cx = x + w * 0.5f, p1 = fminf(X(98), w * 0.27f), p2 = fminf(X(172), w * 0.5f - X(18));
  int f = emFoco(N_PLAY), abre = lmus_estado() == LM_RESOLVENDO;
  GfxRect r = { cx - X(d) * 0.5f, y, X(d), X(d) };
  if (completo) soIcone(N_ALEA, cx - p2, cy, 22, "aj_shuffle", lmus_aleatorio(), 44);
  soIcone(N_ANT, cx - p1, cy, 32, "lms_rewind", 0, 56);
  gfx_cor(r, 0.5f, 1, 1, 1, 1);
  if (f) gfx_anel_fora(r, 0.5f, X(3.5f), X(3), 1, 1, 1, 1);
  if (abre) for (int i = 0; i < 8; i++) {
    float a = (float)i * 0.7854f, k = animRed() ? 0.6f : 0.2f + 0.8f * fmodf(1.0f - (float)i / 8.0f + (float)(agoraT % 900u) / 900.0f, 1.0f);
    gfx_cor((GfxRect){ cx + cosf(a) * X(15) - X(2.5f), cy + sinf(a) * X(15) - X(2.5f), X(5), X(5) }, 0.5f, 0.05f, 0.06f, 0.08f, k);
  } else ico(lmus_estado() == LM_TOCANDO ? "aj_pause" : "aj_play", cx, cy, X(32), CP, 1.0f);
  item(N_PLAY, r);
  soIcone(N_PROX, cx + p1, cy, 32, "lms_forward", 0, 56);
  if (completo) soIcone(N_REP, cx + p2, cy, 22, lmus_repeticao() == LM_REP_UMA ? "aj_repeat-1" : "aj_repeat", lmus_repeticao() != LM_REP_NAO, 44);
  return X(d);
}
static void formato(char *s, size_t n) {
  char c[16] = "", o[96];
  int bits = 0, hz = 0, kbps = 0;
  s[0] = 0;
  if (lmus_audio_detalhe(c, sizeof c, &bits, &hz, &kbps, o, sizeof o)) lms_badge_qualidade(c, bits, hz, kbps, 2, 1, s, n);
}
static void quemAgora(char *d, size_t n) {   // the artist, or who is being asked for the song
  char q[80];
  if (lmus_estado() == LM_RESOLVENDO && lmaddon_perguntando(q, sizeof q)) snprintf(d, n, i18n("Perguntando a %s…"), q);
  else snprintf(d, n, "%s", curIt.canal);
}
static int linhaAgora(char *d, size_t n, int *ate) {   // the line of the lyrics, 0 without one
  const LmLetra *l = lmletra_de(curIt.id);
  int i, ms = posLetra();
  if (!l || !l->sincronizada || (i = lmletra_linha_em(l->linhas, l->n, ms)) < 0 || !linhaTxt(l, i)[0]) return 0;
  *ate = cantado(l, i, ms);
  if (ajustes_lm_romanizar()) {
    size_t a = strlen(linhaTxt(l, i)), b;
    lms_romanizar(linhaTxt(l, i), d, n); b = strlen(d);
    *ate = a ? (int)((double)b * (double)*ate / (double)a + 0.5) : 0;
    while (*ate < (int)b && ((unsigned char)d[*ate] & 0xC0) == 0x80) (*ate)++;
  } else snprintf(d, n, "%s", linhaTxt(l, i));
  return 1;
}

// --- the record ------------------------------------------------------------------------------------
// The geometry (grooves, light, rim) is worked out once; a new cover only colours it.
static GLuint disco; static int discoLado; static unsigned discoCor;
static GLuint discoTex(void) {
  static unsigned char *geo; static int geoLado;
  int L = simples() ? 384 : 640;
  unsigned cor = H4(palAlvo.alto, 1) ^ (H4(palAlvo.ac, 1) * 3u);
  unsigned char *px;
  float c = (float)L * 0.5f, b[3], m = 0.0f, sat[3];
  if (disco && !glIsTexture(disco)) disco = 0;
  if (disco && discoLado == L && discoCor == cor) return disco;
  if (!geo || geoLado != L) {
    free(geo); geo = malloc((size_t)L * (size_t)L * 2u); geoLado = L;
    if (!geo) return 0;
    for (int y = 0; y < L; y++) for (int x = 0; x < L; x++) {
      float dx = ((float)x + 0.5f - c) / c, dy = ((float)y + 0.5f - c) / c, r = sqrtf(dx * dx + dy * dy), k = 0.74f, w = 0.0f;
      if (r > 0.46f && r < 0.975f) {
        k = 0.84f + 0.10f * sinf(r * (float)L * 0.82f);
        if (fabsf(r - 0.60f) < 0.004f || fabsf(r - 0.74f) < 0.004f || fabsf(r - 0.87f) < 0.004f) k = 0.62f;
      }
      if (r > 0.30f && r <= 1.0f) {
        float a = atan2f(dy, dx), d1 = fabsf(remainderf(a + 0.62f, 6.2831853f)), d2 = fabsf(remainderf(a - 2.52f, 6.2831853f));
        w = (expf(-(d1 * d1) / 0.055f) * 0.34f + expf(-(d2 * d2) / 0.055f) * 0.26f) * fminf(1.0f, (r - 0.30f) * 5.0f);
      }
      if (r > 0.978f) { k = 1.1f; w = fmaxf(w, 0.22f); }
      geo[(y * L + x) * 2] = (unsigned char)(anim_clamp(k, 0.0f, 1.2f) * 210.0f); geo[(y * L + x) * 2 + 1] = (unsigned char)(w * 255.0f);
    }
  }
  if (!(px = malloc((size_t)L * (size_t)L * 4u))) return 0;
  for (int i = 0; i < 3; i++) m = fmaxf(m, palAlvo.alto[i]);
  for (int i = 0; i < 3; i++) { sat[i] = m > 0.01f ? palAlvo.alto[i] / m : 0.4f; b[i] = 255.0f * (0.10f + 0.56f * sat[i] * sat[i]); }
  for (int i = 0; i < L * L; i++) {
    int k = geo[i * 2], w = geo[i * 2 + 1];
    for (int j = 0; j < 3; j++) { int v = (int)(b[j] * (float)k / 210.0f); px[i * 4 + j] = (unsigned char)(v + (255 - v) * w / 255); }
    px[i * 4 + 3] = 255;
  }
  if (!disco) glGenTextures(1, &disco);
  glBindTexture(GL_TEXTURE_2D, disco);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, L, L, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
  free(px);
  discoLado = L; discoCor = cor;
  return disco;
}
static void pe(GfxRect r, float c, float a) { gfx_cor(r, (r.w * 0.5f) / fmaxf(r.h, 1.0f), c, c * 1.01f, c * 1.03f, a); }   // a thin upright rod
static void vinil(float cx, float cy, float d, float px, float py, float L) {   // px,py: where the arm turns; L: its length
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d }, l = { cx - d * 0.22f, cy - d * 0.22f, d * 0.44f, d * 0.44f };
  GLuint t = discoTex(), c;
  char b[640], u[700];
  float w = fmaxf(X(6), d * 0.014f), a = 0.06f + bracoT * 0.30f, k;
  sombra(r, 0.5f, X(34));
  gfx_tex_aspect_atual = 1.0f;
  if (t) gfx_rect(r, t, GFX_AVATAR, 0, 0, 0, 0.5f, 1, 1, 1, 1);
  else gfx_cor(r, 0.5f, pal.alto[0], pal.alto[1], pal.alto[2], 1);
  c = lmcapa_tex(capaDe(&curIt, b, sizeof b), l.w, u, sizeof u);
  if (!discoPara()) gfx_girar(vinAng, cx, cy);
  if (c) { gfx_tex_aspect_atual = tex_aspecto(u); gfx_rect(l, c, GFX_AVATAR, 0, 0, 0, 0.5f, 1, 1, 1, 1); }
  else gfx_cor(l, 0.5f, pal.ac[0] * 0.6f, pal.ac[1] * 0.6f, pal.ac[2] * 0.6f, 1);
  if (!discoPara()) gfx_sem_girar();
  gfx_tex_aspect_atual = 0.0f;
  gfx_anel(l, 0.5f, 3.0f, 0, 0, 0, 0.5f);
  k = d * 0.028f; gfx_cor((GfxRect){ cx - k * 0.5f, cy - k * 0.5f, k, k }, 0.5f, 0.86f, 0.87f, 0.89f, 1);
  // The arm: base, weight, rod, head; it lies on the record while the song plays.
  k = d * 0.18f;
  gfx_cor((GfxRect){ px - k * 0.5f, py - k * 0.5f, k, k }, 0.5f, 0.05f, 0.055f, 0.065f, 1);
  gfx_anel((GfxRect){ px - k * 0.5f, py - k * 0.5f, k, k }, 0.5f, 2.0f, 1, 1, 1, 0.14f);
  if (!simples()) { gfx_girar(a, px + d * 0.014f, py + d * 0.02f); gfx_cor((GfxRect){ px + d * 0.014f - w * 0.7f, py + d * 0.02f, w * 1.4f, L }, w * 0.7f / L, 0, 0, 0, 0.28f); gfx_sem_girar(); }
  gfx_girar(a, px, py);
  { GfxRect p = { px - d * 0.030f, py - d * 0.135f, d * 0.060f, d * 0.10f }, h = { px - w * 1.5f, py + L - w * 1.2f, w * 3.0f, d * 0.092f };
    gfx_cor(p, 0.16f, 0.70f, 0.72f, 0.75f, 1); gfx_cor((GfxRect){ p.x + p.w * 0.14f, p.y + 2, p.w * 0.26f, p.h - 4 }, 0.12f, 1, 1, 1, 0.6f);
    pe((GfxRect){ px - w * 0.5f, py - d * 0.05f, w, L + d * 0.05f }, 0.74f, 1);
    pe((GfxRect){ px - w * 0.32f, py, w * 0.3f, L }, 1.0f, 0.85f);
    gfx_cor(h, 0.14f, 0.12f, 0.125f, 0.14f, 1); gfx_cor((GfxRect){ h.x + h.w * 0.14f, h.y + 3, h.w * 0.2f, h.h - 6 }, 0.12f, 1, 1, 1, 0.16f); }
  gfx_sem_girar();
  k = d * 0.095f; gfx_cor((GfxRect){ px - k * 0.5f, py - k * 0.5f, k, k }, 0.5f, 0.80f, 0.82f, 0.85f, 1);
  k = d * 0.045f; gfx_cor((GfxRect){ px - k * 0.5f, py - k * 0.5f, k, k }, 0.5f, 0.10f, 0.105f, 0.12f, 1);
}

// --- Now playing -------------------------------------------------------------------------------------
static float telaToca(void) {
  int vin = ajustes_lm_skin() == 1, ate = 0, temL, salva;
  float x, w, y, h, W1 = LW / U, H1 = LH / U;
  char quem[200], fmt[96], letra[300], de[200], b[640];
  const char *capa = capaDe(&curIt, b, sizeof b);
  TxtEstilo eK = E(14, 1), eA, eL = E(retr() ? 15.5f : 19, 1), eF = E(13, 0), eT;
  if (!curTem) { fundo(LH * 0.4f); vazio("aj_music", i18n("Nada tocando"), LH * 0.38f); voltarCel(0.0f); return LH; }
  corPedir(capa);
  salva = lmus_salva(curIt.id);
  temL = linhaAgora(letra, sizeof letra, &ate);
  formato(fmt, sizeof fmt); quemAgora(quem, sizeof quem);
  if (deOnde[0]) snprintf(de, sizeof de, i18n("Tocando de %s"), deOnde); else snprintf(de, sizeof de, "%s", i18n("Tocando agora"));
  fundo(LH * 0.34f);
  if (retr()) {
    int baixa = H1 < 620.0f;
    float bh, topo, m = X(20);
    eT = E(baixa ? 19 : 22, 1); eA = E(baixa ? 14.5f : 16, 0);
    bh = altE(eT) + X(4) + altE(eA) + X(16) + (baixa ? 0.0f : altE(eL) + X(16)) + X(6 + 9) + altE(E(13.5f, 1)) + X(baixa ? 10 : 20) + X(72) + X(baixa ? 14 : 26) + X(48) + (fmt[0] && !baixa ? X(16) + altE(eF) : 0.0f) + X(26);
    topo = LH - bh; x = m; w = LW - m * 2.0f; y = topo;
    if (vin) { float d = fminf(LW * 0.98f, (topo - X(40)) * 1.02f), cy = X(30) + d * 0.5f; vinil(LW * 0.5f - d * 0.10f, cy, d, LW * 0.5f + d * 0.40f, cy - d * 0.40f, d * 0.56f); }
    else sangra(capa, LW, topo + X(6));
    { GfxRect g = { LW * 0.5f - X(22), X(14), X(44), X(5) }; gfx_cor(g, 0.5f, 1, 1, 1, 0.5f); item(I_VOLTAR, (GfxRect){ LW * 0.5f - X(60), 0, X(120), X(40) }); }
    corrida(eT, curIt.titulo, x, y, w - X(108), CW, 0);
    { float cy = y + (altE(eT) + altE(eA)) * 0.5f; circulo(N_CORACAO, x + w - X(72), cy, 42, salva ? "lms_heart" : "aj_heart", salva ? 2 : 0); circulo(N_MAIS, x + w - X(21), cy, 42, "aj_ellipsis", 0); }
    y += altE(eT) + X(4);
    TT(eA, quem, x, y, w - X(110), CA(), 1.0f, 0); item(N_ARTISTA, (GfxRect){ x, y - X(3), w - X(120), altE(eA) + X(6) });
    y += altE(eA) + X(16);
    if (!baixa) { if (temL) { versos(eL, letra, x, y, w, ate, 1.0f, 0.42f, CW, 1); item(N_LINHA, (GfxRect){ x, y, w, altE(eL) }); } y += altE(eL) + X(16); }
    y += barra(x, y, w) + X(baixa ? 10 : 20);
    y += transporte(x, y, w, 1) + X(baixa ? 14 : 26);
    { float g = X(8), bw = (w - X(48) - g * 2.0f) * 0.5f;
      bt(N_LETRA, x, y, 48, i18n("Letras"), "aj_quote", 0, bw); bt(N_FILA, x + bw + g, y, 48, i18n("Fila"), "aj_list-music", 0, bw);
      circulo(N_EQ, x + w - X(24), y + X(24), 48, "aj_sliders-vertical", 0); }
    y += X(48) + X(16);
    if (!baixa) TT(eF, fmt, LW * 0.5f, y, w, CW, 0.66f, 1);
    return LH;
  }
  { float cv = fminf(fminf(552, H1 - 150.0f), W1 * 0.44f), cx = mE() + X(16), m = X(72);
    if (cv < 150) cv = fminf(150, H1 - 30.0f);
    if (vin) { cv = fminf(fminf(576, H1 - 110.0f), W1 * 0.45f); vinil(mE() + X(cv) * 0.5f, LH * 0.5f, X(cv), mE() + X(cv) * 1.075f, LH * 0.5f - X(cv) * 0.40f, X(cv) * 0.68f); x = mE() + X(cv) * 1.32f; }
    else { GfxRect r = { cx, (LH - X(cv)) * 0.5f, X(cv), X(cv) }; sombra(r, 0.05f, X(40)); foto(capa, r, X(22) / r.w, 0); x = cx + X(cv) + X(W1 < 900 ? 34 : 66); }
    w = LW - x - m; if (cel()) w = LW - x - X(28); }
  eT = E(vin ? 38 : 42, 1); while (altE(eT) > LH * 0.13f && eT != E(20, 1)) eT = E(20, 1);
  eA = E(vin ? 19 : 20, 0);
  { int curta = H1 < 520.0f, comL = !curta && !vin, comF = !curta && fmt[0];
    float g = curta ? 0.5f : 1.0f, btW = 0.0f, fx;
    const char *sL = i18n("Letras"), *sF = i18n("Fila");
    h = (curta ? 0.0f : altE(eK) + X(8)) + altE(eT) + X(5) + altE(eA) + X(28) * g + (comL ? altE(eL) + X(22) : 0.0f) + X(15) + altE(E(13.5f, 1)) + X(22) * g + X(72) + X(28) * g + X(46) + (comF ? X(22) + altE(eF) : 0.0f);
    y = (LH - h) * 0.5f;
    if (!curta) { TT(eK, de, x, y, w, CA(), 1.0f, 0); y += altE(eK) + X(8); }
    corrida(eT, curIt.titulo, x, y, w, CW, 0); y += altE(eT) + X(5);
    { int f = emFoco(N_ARTISTA); float qw = fminf(larg(eA, quem), w - X(20)); GfxRect r = { x - X(12), y - X(3), qw + X(24), altE(eA) + X(6) };
      if (f) gfx_cor(r, 0.5f, 1, 1, 1, 1);
      TT(eA, quem, x, y, w - X(18), f ? CP : CA(), 1.0f, 0); item(N_ARTISTA, r); }
    y += altE(eA) + X(28) * g;
    if (comL) { if (temL) versos(eL, letra, x, y, w, ate, 1.0f, 0.42f, CW, 1); y += altE(eL) + X(22); }
    y += barra(x, y, w) + X(22) * g;
    y += transporte(x, y, w, 1) + X(28) * g;
    btW = btL(46, sL, 15.5f) + btL(46, sF, 15.5f) + X(46 * 2 + 12 * 3);
    { int soIc = btW > w; float a = soIc ? X(46) : btL(46, sL, 15.5f), c = soIc ? X(46) : btL(46, sF, 15.5f);
      fx = x + (w - a - c - X(46 * 2 + 12 * 3)) * 0.5f;
      bt(N_LETRA, fx, y, 46, soIc ? NULL : sL, "aj_quote", 0, a); fx += a + X(12);
      bt(N_FILA, fx, y, 46, soIc ? NULL : sF, "aj_list-music", 0, c); fx += c + X(12);
      bt(N_CORACAO, fx, y, 46, NULL, salva ? "lms_heart" : "aj_heart", salva ? 2 : 0, 0); fx += X(58);
      bt(N_MAIS, fx, y, 46, NULL, "aj_ellipsis", 0, 0); }
    y += X(46) + X(22);
    if (comF) TT(eF, fmt, x + w * 0.5f, y, w, CW, 0.66f, 1); }
  if (cel()) voltarCel(0.0f);
  return LH;
}

// --- Lyrics: the words, how they sound and what they mean, one under the other ------------------------
static void ptLinha(int i, int f) {
  const LmLetra *l = lmletra_de(curIt.id);
  if (f != fase || !l || !l->sincronizada || i < 0 || i >= l->n) return;
  manualAte = 0;
  { double s = (double)(l->linhas[i].ms - lmstudio_lib_offset_obter(curIt.id)) / 1000.0; lmus_buscar(s < 0.0 ? 0.0 : s); }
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
  if (ajustes_lm_traduzir()) t = lmletra_traducao(curIt.id, tlIdioma(), i);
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
  corPedir(capa);
  fundo(LH * 0.4f);
  l = lmletra_de(curIt.id); est = lmletra_estado(curIt.id); off = lmstudio_lib_offset_obter(curIt.id);
  quemAgora(quem, sizeof quem);
  if (strcmp(letDe, curIt.id)) { snprintf(letDe, sizeof letDe, "%s", curIt.id); ancora = -1; ancDesl = 0.0f; manualAte = 0; }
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
    barra(x, LH - X(142), w);
    transporte(x, LH - X(98), w, 0);
  } else {
    float cv = fminf(X(330), fminf(LW * 0.27f, LH - X(260))), cx = mE() + X(16), cy, bx = LW - X(72), by = X(cel() ? 20 : 56);
    if (cv > X(90)) {
      cy = (LH - cv) * 0.5f - X(30);
      foto(capa, (GfxRect){ cx, cy, cv, cv }, X(16) / cv, 0); cy += cv + X(18);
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
