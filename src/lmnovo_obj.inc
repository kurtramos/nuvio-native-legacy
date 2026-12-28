// LEGACYMUSIC V3: the things the player shows (record, poster, tape, speaker, machines) and the
// light of the room behind them.
//
// Every thing is a photograph of a 3D model with the parts that change cut out: colour, cover and
// words are drawn first, the photograph (its light, its shade) goes over them. What turns is a
// small picture of its own. The pictures are in deploy/app/art/lm; positions are in the units of
// the model, `s` px each, (0,0) in the middle of the picture. The machines are seen from 17 units
// above: pv() brings a point at height z to where the photograph has it.

static struct { int on, est, disco, maq; } pv_ = { 0, 0, 0, 0 };   // the look being tried in the live preview
static int estAgora(void) { return pv_.on ? pv_.est : lmvisual_estilo(); }
static int discoAgora(void) { return pv_.on ? pv_.disco : lmvisual_disco(); }
static int maqAgora(void) { int m = pv_.on ? pv_.maq : ajustes_lm_maquina(); return m < 0 || m > 3 ? 0 : m; }
static float vinAng, bracoT;      // how far things have turned; the arm: 1 = on the record
static float vuV[2];              // the needles of the machines
static char estArte[640];         // cover of the song (address)

static GLuint arte(const char *n, float w) {
  char p[640];
  lmcaminho_arte(n, p, sizeof p);
  return tex_obter_larg(p, w);
}
static void ARa(const char *n, GfxRect r, float a) { GLuint t = arte(n, r.w); if (t) gfx_logo(r, t, a); }
static void AR(const char *n, GfxRect r) { ARa(n, r, 1.0f); }
static void capaEm(GfxRect r, float raioPx) {   // the cover of the song, filling r
  char u[700];
  GLuint t = capaTem(estArte) ? lmcapa_tex(estArte, fmaxf(r.w, r.h), u, sizeof u) : 0;
  float asp = t ? tex_aspecto(u) : 1.0f;
  if (t && fmaxf(r.w, r.h) >= X(150)) t = lmmove_capa(LMM_TOCA, t, &asp, fmaxf(r.w, r.h));   // the small ones stay still
  if (t) gfx_arte_cover(r, t, asp, raioPx, 0, 1.0f);
  else { gfx_cor(r, r.h > 1.0f ? fminf(0.5f, raioPx / r.h) : 0.0f, pal.ac[0] * 0.34f, pal.ac[1] * 0.34f, pal.ac[2] * 0.34f, 1);
    ico("aj_music", r.x + r.w * 0.5f, r.y + r.h * 0.5f, fminf(r.w, r.h) * 0.3f, CW, 0.4f); }
}
static void capaRedonda(float cx, float cy, float R) {
  char u[700];
  GfxRect r = { cx - R, cy - R, R * 2.0f, R * 2.0f };
  GLuint t = capaTem(estArte) ? lmcapa_tex(estArte, R * 2.0f, u, sizeof u) : 0;
  if (t) { gfx_tex_aspect_atual = tex_aspecto(u); gfx_rect(r, t, GFX_AVATAR, 0, 0, 0, 0.5f, 1, 1, 1, 1); gfx_tex_aspect_atual = 0.0f; }
  else gfx_cor(r, 0.5f, pal.ac[0] * 0.45f, pal.ac[1] * 0.45f, pal.ac[2] * 0.45f, 1);
}
static void bola(float cx, float cy, float R, const float *c, float a) { gfx_cor((GfxRect){ cx - R, cy - R, R * 2.0f, R * 2.0f }, 0.5f, c[0], c[1], c[2], a); }
// The colour of the cover for a body: strong, never pale nor black.
static void corViva(float *c, float claro) {
  float m = 0.0f, n = 1.0f;
  for (int i = 0; i < 3; i++) { m = fmaxf(m, palAlvo.ac[i]); n = fminf(n, palAlvo.ac[i]); }
  for (int i = 0; i < 3; i++) { float k = m - n > 0.02f ? (palAlvo.ac[i] - n) / (m - n) : 0.5f; c[i] = claro * (0.16f + 0.84f * k); if (m - n <= 0.08f) c[i] = claro * 0.42f; }
}

// --- the light of the room -------------------------------------------------------------------------
// The cover, blurred until only its light is left, made once per song in 64x36 and stretched.
#define AMB_W 64
#define AMB_H 36
static GLuint ambT[2]; static int ambK; static float ambF = 1.0f; static unsigned ambSig;
static float ambP[AMB_H][AMB_W][3];
static void ambFazer(const unsigned char *px) {   // px: the 16x16 colours of the cover, or NULL for the usual ones
  float c[16][16][3], l = 0.0f, k, g[AMB_W > AMB_H ? AMB_W : AMB_H][16];
  static float meio[16][AMB_W][3];
  unsigned char o[AMB_W * AMB_H * 4];
  unsigned s = px ? 17u : 3u;
  if (px) for (int i = 0; i < 1024; i++) s = (s ^ px[i]) * 16777619u;
  if (s == ambSig && ambT[ambK] && glIsTexture(ambT[ambK])) return;
  ambSig = s;
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) for (int j = 0; j < 3; j++) c[y][x][j] = px ? (float)px[(y * 16 + x) * 4 + j] / 255.0f : palAlvo.alto[j];
  for (int y = 0; y < 16; y++) for (int x = 0; x < 16; x++) {   // more colour, before the blur takes it
    float *q = c[y][x], m = q[0] * 0.30f + q[1] * 0.59f + q[2] * 0.11f;
    for (int j = 0; j < 3; j++) q[j] = anim_clamp(m + (q[j] - m) * 1.5f, 0.0f, 1.0f);
    l += m / 256.0f;
  }
  k = l > 0.01f ? anim_clamp(l, 0.12f, 0.21f) / l : 1.0f;
  for (int eixo = 0; eixo < 2; eixo++) {
    int n = eixo ? AMB_H : AMB_W;
    for (int i = 0; i < n; i++) { float t = ((float)i + 0.5f) / (float)n * 16.0f - 0.5f, soma = 0.0f;
      for (int a = 0; a < 16; a++) { float d = ((float)a - t) / 3.0f; g[i][a] = expf(-d * d * 0.5f); soma += g[i][a]; }
      for (int a = 0; a < 16; a++) g[i][a] /= soma; }
    if (!eixo) for (int y = 0; y < 16; y++) for (int x = 0; x < AMB_W; x++) for (int j = 0; j < 3; j++) { float v = 0.0f; for (int a = 0; a < 16; a++) v += c[y][a][j] * g[x][a]; meio[y][x][j] = v; }
    else for (int y = 0; y < AMB_H; y++) for (int x = 0; x < AMB_W; x++) for (int j = 0; j < 3; j++) { float v = 0.0f; for (int a = 0; a < 16; a++) v += meio[a][x][j] * g[y][a]; ambP[y][x][j] = v; }
  }
  for (int y = 0; y < AMB_H; y++) for (int x = 0; x < AMB_W; x++) {
    float *q = ambP[y][x], u = ((float)x + 0.5f) / AMB_W, v = ((float)y + 0.5f) / AMB_H, m, dx = (u - 0.31f) / 0.60f, dy = (v - 0.40f) / 0.62f;
    float luz = fmaxf(0.0f, 1.0f - sqrtf(dx * dx + dy * dy) / 0.70f) * 0.10f, sb = 1.0f - 0.42f * anim_clamp((v - 0.55f) / 0.45f, 0.0f, 1.0f);
    m = (q[0] * 0.30f + q[1] * 0.59f + q[2] * 0.11f) * k;
    for (int j = 0; j < 3; j++) { q[j] = (q[j] * k * (m > 0.30f ? 0.30f / m : 1.0f) + luz + 0.008f) * sb;
      o[(y * AMB_W + x) * 4 + j] = (unsigned char)(anim_clamp(q[j], 0.0f, 1.0f) * 255.0f + 0.5f + (float)((x * 7 + y * 13) % 5 - 2) * 0.12f); }
    o[(y * AMB_W + x) * 4 + 3] = 255;
  }
  ambK ^= 1; ambF = ambT[ambK ^ 1] ? 0.0f : 1.0f;
  if (!ambT[ambK] || !glIsTexture(ambT[ambK])) glGenTextures(1, &ambT[ambK]);
  glBindTexture(GL_TEXTURE_2D, ambT[ambK]);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, AMB_W, AMB_H, 0, GL_RGBA, GL_UNSIGNED_BYTE, o);
  gfx_tex_esquecer(ambT[ambK]);
}
static void ambCor(float u, float v, float *c) {
  float x = anim_clamp(u * AMB_W - 0.5f, 0.0f, AMB_W - 1.001f), y = anim_clamp(v * AMB_H - 0.5f, 0.0f, AMB_H - 1.001f), fx = x - floorf(x), fy = y - floorf(y);
  int i = (int)x, j = (int)y;
  for (int a = 0; a < 3; a++) c[a] = (ambP[j][i][a] * (1 - fx) + ambP[j][i + 1][a] * fx) * (1 - fy) + (ambP[j + 1][i][a] * (1 - fx) + ambP[j + 1][i + 1][a] * fx) * fy;
}
static void ambiente(void) {
  float amp, o = lmmove_onda(&amp), g = 0.05f * amp;   // the light behind follows the cover, softly
  GfxRect t = { -LW * (g + o * 0.05f) * 0.5f, -LH * g * 0.5f, LW * (1.0f + g), LH * (1.0f + g) };
  if (!ambT[ambK]) { fundo(LH * 0.34f); return; }
  if (ambF < 1.0f && ambT[ambK ^ 1]) gfx_logo(t, ambT[ambK ^ 1], 1.0f); else gfx_cor(t, 0, palAlvo.baixo[0], palAlvo.baixo[1], palAlvo.baixo[2], 1.0f);
  gfx_logo(t, ambT[ambK], ambF);
}

// What is above y1 melts into the room, from y0 down: the room again, in thin strips more and more there.
static void ambDerrete(float y0, float y1) {
  enum { N = 28 };
  if (!ambT[ambK]) { static const float P[2] = { 0, 1 }; unsigned V[2] = { H4(pal.alto, 0), H4(pal.alto, 1) }; gfx_degrade((GfxRect){ 0, y0, LW, y1 - y0 + 2.0f }, 0, 0, 2, P, V); return; }
  for (int i = 0; i < N; i++) {
    float a = y0 + (y1 - y0) * (float)i / N, b = y0 + (y1 - y0) * (float)(i + 1) / N, k = (float)(i + 1) / N;
    GfxRecorteAnt r = gfx_recorte_dentro(0, a, LW, b - a + (i == N - 1 ? 2.0f : 0.0f));
    gfx_logo((GfxRect){ 0, 0, LW, LH }, ambT[ambK], k * k * (3.0f - 2.0f * k));
    gfx_recorte_voltar(r);
  }
}

// --- the round time line ------------------------------------------------------------------------------
// Angles in degrees, 0 = right, growing downwards. `lado` -1: mirrored, on the left of the thing.
static void ponto(float cx, float cy, float r, float g, float d, const float *c, float a) { float t = g * 0.0174533f; gfx_cor((GfxRect){ cx + cosf(t) * r - d * 0.5f, cy + sinf(t) * r - d * 0.5f, d, d }, 0.5f, c[0], c[1], c[2], a); }
static float arcG0, arcG1, arcX, arcY; static int arcOn;
static void arco(float cx, float cy, float r, float a0, float a1, float esp, float cama) {
  GfxRect q = { cx - r - esp * 0.5f, cy - r - esp * 0.5f, r * 2.0f + esp, r * 2.0f + esp };
  static const float B[3] = { 1, 1, 1 };
  float k = progresso(), am = a0 + (a1 - a0) * k, ini = fmodf(fminf(a0, a1) + 90.0f + 360.0f, 360.0f) / 360.0f;
  int f = emFoco(N_BARRA);
  if (cama < 0.0f) gfx_arco(q, esp, ini, fabsf(a1 - a0) / 360.0f, 0, 0, 0, -cama); else gfx_arco(q, esp, ini, fabsf(a1 - a0) / 360.0f, 1, 1, 1, cama);
  if (k > 0.0f) {
    gfx_arco(q, esp, fmodf(fminf(a0, am) + 90.0f + 360.0f, 360.0f) / 360.0f, fabsf(am - a0) / 360.0f, pal.ac[0], pal.ac[1], pal.ac[2], 1);
    ponto(cx, cy, r, a0, esp, pal.ac, 1);
  }
  ponto(cx, cy, r, am, esp * (f ? 4.2f : 2.9f), B, 1);
  if (f) ponto(cx, cy, r, am, esp * 2.0f, pal.ac, 1);
  arcG0 = a0; arcG1 = a1; arcX = cx; arcY = cy; arcOn = 1;
}
static void horas(char *a, size_t na, char *b, size_t nb) {   // played and left
  double d = lmus_dur(), p = lmus_pos();
  char t[24];
  tempo((long)p, a, na); tempo(d > p ? (long)(d - p + 0.5) : 0, t, sizeof t);
  if (d > 0.5) snprintf(b, nb, "-%s", t); else b[0] = 0;
}
static void arcoHoras(float cx, float cy, float r, float g0, float g1, float px) {
  char a[24], b[28];
  TxtEstilo e = E(px, 1);
  horas(a, sizeof a, b, sizeof b);
  TT(e, a, cx + cosf(g0 * 0.0174533f) * r, cy + sinf(g0 * 0.0174533f) * r - altE(e) * 0.5f, X(90), CW, 0.86f, 1);
  TT(e, b, cx + cosf(g1 * 0.0174533f) * r, cy + sinf(g1 * 0.0174533f) * r - altE(e) * 0.5f, X(90), CW, 0.86f, 1);
}

// --- the record -------------------------------------------------------------------------------------------
// R: its radius on the screen. The photograph is 5.6 units wide and the record .4034 of that.
// The whole of it turns: its streaks and grooves (disco_giro), the marbled or shiny body, the label.
// Only the light of the room ("disco") stays where it is, as on a real one.
static void discoCorpo(float cx, float cy, float R, int figura) {
  int d = discoAgora(), v = d - 1;
  float w = R / 0.4034f, c[3];
  GfxRect f = { cx - w * 0.5f, cy - w * 0.5f, w, w };
  const char *cheio = figura || d == 0 ? NULL : v == 8 ? "disco_prisma" : v == 10 ? "disco_carbono" : v == 11 ? "disco_prata" : NULL;
  if (v == 9 && d) figura = 1;
  if (figura) {
    if (!discoPara()) gfx_girar(vinAng, cx, cy);
    capaRedonda(cx, cy, R * 0.998f);
    if (!discoPara()) gfx_sem_girar();
  } else {
    if (d == 0) corViva(c, 0.52f);
    else { const LmsVinil *q = &LMS_VINIL[v]; c[0] = q->r * 0.86f + q->gr * 0.10f; c[1] = q->g * 0.86f + q->gg * 0.10f; c[2] = q->b * 0.86f + q->gb * 0.10f; }
    if (cheio) gfx_rect((GfxRect){ cx - R * 1.02f, cy - R * 0.98f, R * 2.10f, R * 2.12f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.42f);
    bola(cx, cy, R * 0.998f, c, 1);
    if (!discoPara()) gfx_girar(vinAng, cx, cy);
    AR(cheio ? cheio : "disco_giro", f);
    capaRedonda(cx, cy, R * 0.4045f);
    if (!discoPara()) gfx_sem_girar();
  }
  ARa(cheio ? "disco_rotulo" : "disco", f, cheio || figura || discoPara() ? 1.0f : 0.72f);   // softer, so what turns under it is seen turning
}
// The arm, in the 7.4 x 6.4 frame whose corner is (l,t) and whose width is W. It turns on its
// pivot: off the record when the song is paused, and inwards as the song goes by.
static void braco(float l, float t, float W) {
  float px = l + 0.8644f * W, py = t + 0.1637f * W, a = (-13.0f + bracoT * (10.0f + progresso() * 9.0f)) * 0.0174533f;
  AR("base", (GfxRect){ l + 0.77f * W, t + 0.044f * W, 0.2033f * W, 0.2227f * W });
  gfx_girar(a, px, py);
  AR("braco", (GfxRect){ l + 0.528f * W, t, 0.4687f * W, 0.7407f * W });
  gfx_sem_girar();
}
static void vinilCheio(float l, float t, float W, int figura, float *cx, float *cy, float *R) {   // record and arm, as in the drawing
  float s = W / 7.4f;
  *cx = l + 3.112f * s; *cy = t + 3.247f * s; *R = 2.635f * s;
  discoCorpo(*cx, *cy, *R, figura);
  braco(l, t, W);
}

// --- the speaker --------------------------------------------------------------------------------------------
static void ondas(float cx, float cy, float r, int n, float g) {
  for (int i = 0; i < n; i++) {
    float q = r + X(18) + (float)i * g + (float)(i * i) * X(3);
    q += som_.grave * X(7 + 5 * i);   // the bass pushes them out; without bass they are still
    gfx_anel((GfxRect){ cx - q, cy - q, q * 2.0f, q * 2.0f }, 0.5f, X(7 - i), pal.ac[0], pal.ac[1], pal.ac[2], (0.26f - 0.048f * (float)i) * (1.0f + 1.1f * som_.grave));
  }
}
// measured on the picture of the speaker
#define SPK_CONE 0.336f
#define SPK_CAPA 0.158f
static void caixaSom(float cx, float cy, float W) {   // the cone comes towards us with the bass of the song; the frame stays
  float c[3], b = som_.grave, s = 1.0f + 0.075f * b, w = W * 0.7f * s;
  corViva(c, 0.74f + 0.10f * b);
  bola(cx, cy, W * SPK_CONE, c, 1);
  capaRedonda(cx, cy, W * SPK_CAPA * s);
  AR("caixa_cone", (GfxRect){ cx - w * 0.5f, cy - w * 0.5f, w, w });
  AR("caixa_aro", (GfxRect){ cx - W * 0.5f, cy - W * 0.5f, W, W });
}

// --- the machines and the tape: points of the model -----------------------------------------------------------
typedef struct { float l, t, w, fw, fh; } Quadro;   // the picture on the screen; fw x fh: the units it covers
static float qs(const Quadro *q) { return q->w / q->fw; }
static GfxRect qr(const Quadro *q, float x, float y, float w, float h, float z) {   // a rectangle by its centre, y upwards
  float k = 16.0f / (17.0f - z), s = qs(q) * k;
  return (GfxRect){ q->l + q->w * 0.5f + (x - w * 0.5f) * s, q->t + q->fh * qs(q) * 0.5f - (y + h * 0.5f) * s, w * s, h * s };
}
static GfxRect qtodo(const Quadro *q) { return (GfxRect){ q->l, q->t, q->w, q->w * q->fh / q->fw }; }
static void escritoEm(const Quadro *q, const char *s, float x, float y, float h, float z, float w, int al, Cor c, float a) {   // text of the height h of the model
  GfxRect r = qr(q, x, y, 0, 0, z);
  float px = h * qs(q) / U * 0.98f, lim = w * qs(q);
  TxtEstilo e;
  if (h * qs(q) < 11.0f) return;   // too small to be read: nothing
  e = cabe(px, px * 0.6f, 1, s, lim);
  TT(e, s, r.x, r.y - altE(e) * 0.5f, lim, c, a, al);
}
static const Cor CTINTA = { 34, 29, 24 };

static void fita(float l, float t, float w, int comTexto) {   // the cassette, 7.4 x 5
  Quadro q = { l, t, w, 7.4f, 5.0f };
  static const float PR[3] = { 0.035f, 0.036f, 0.04f };
  float c[3], k = progresso(), hx = 1.42f, hy = 0.28f, r0, r1;
  GfxRect j = qr(&q, 0, hy, 1.70f, 0.86f, 0.32f), corpo = qr(&q, 0, 0, 6.84f, 4.29f, 0.62f), e = qr(&q, -hx, hy, 0.86f, 0.86f, 0.5f), d = qr(&q, hx, hy, 0.86f, 0.86f, 0.5f);
  corViva(c, 0.40f);
  gfx_cor(corpo, 0.045f, c[0], c[1], c[2], 1);
  { GfxRect b = qr(&q, 0, 0.10f, 5.9f, 1.75f, 0.632f); capaEm(b, 0.0f);
    corViva(c, 0.80f); { GfxRect f = qr(&q, 0, -0.86f, 5.9f, 0.07f, 0.632f); gfx_cor(f, 0, c[0], c[1], c[2], 1); } }
  corViva(c, 0.40f);   // the collars of the window and of the reels are of the body
  gfx_cor(qr(&q, 0, hy, 1.76f, 0.93f, 0.62f), 0.16f, c[0], c[1], c[2], 1);
  for (int i = -1; i < 2; i += 2) gfx_cor(qr(&q, hx * (float)i, hy, 0.91f, 0.91f, 0.62f), 0.5f, c[0], c[1], c[2], 1);
  gfx_cor(j, 0.10f, PR[0], PR[1], PR[2], 1);
  gfx_cor(e, 0.5f, PR[0], PR[1], PR[2], 1); gfx_cor(d, 0.5f, PR[0], PR[1], PR[2], 1);
  // The tape goes from the left reel to the right one: what matters is its area.
  r0 = sqrtf(0.24f + (1.0f - k) * 1.10f); r1 = sqrtf(0.24f + k * 1.10f);
  { GfxRecorteAnt a = gfx_recorte_dentro(j.x, j.y, j.w, j.h);
    for (int i = 0; i < 2; i++) { float R = i ? r1 : r0; GfxRect o = qr(&q, i ? hx : -hx, hy, R * 2.04f, R * 2.04f, 0.32f); AR("fita_rolo", o); }
    gfx_recorte_voltar(a); }
  AR("fita", qtodo(&q));
  for (int i = 0; i < 2; i++) {
    GfxRect o = qr(&q, i ? hx : -hx, hy, 0.78f, 0.78f, 0.36f);
    if (!discoPara()) gfx_girar(-vinAng * (i ? 1.3f : 1.0f) - (float)i * 0.4f, o.x + o.w * 0.5f, o.y + o.h * 0.5f);
    AR("cubo", o);
    if (!discoPara()) gfx_sem_girar();
  }
  if (comTexto) {
    escritoEm(&q, curIt.titulo, -2.32f, 1.42f, 0.30f, 0.64f, 3.3f, 0, CTINTA, 1.0f);
    escritoEm(&q, curIt.canal, 2.82f, 1.42f, 0.19f, 0.64f, 1.6f, 2, CTINTA, 0.9f);
  }
}
static void agulha(const Quadro *q, float x, float y, float w, float h, int canal) {   // the needle of a VU, over its dial
  GfxRect j = qr(q, x, y, w, h, 1.0f), p = qr(q, x, y - h * 0.62f, 0, 0, 1.0f);
  float R = h * 0.94f * 1.02f * qs(q), g = 130.0f - 80.0f * vuV[canal], e = fmaxf(1.5f, 0.024f * qs(q));
  GfxRecorteAnt a = gfx_recorte_dentro(j.x, j.y, j.w, j.h - 0.13f * h * qs(q));
  gfx_girar((90.0f - g) * 0.0174533f, p.x, p.y);
  gfx_cor((GfxRect){ p.x - e * 0.5f, p.y - R, e, R }, 0, 0.09f, 0.06f, 0.03f, 1);
  gfx_sem_girar();
  gfx_recorte_voltar(a);
}
static void contador(char *d, size_t n) { long s = (long)lmus_pos(); if (s < 0) s = 0; snprintf(d, n, "%02ld%02ld", s / 60 % 100, s % 60); }
static void teclaLuz(const Quadro *q, float x, float y, float h, int cinza) {   // cinza: the picture has no sign of its own there; the play key glows while the song plays
  GfxRect r = qr(q, x, y, h, h, 1.17f);
  if (lmus_estado() == LM_TOCANDO) gfx_rect((GfxRect){ r.x - r.w * 0.4f, r.y - r.h * 0.4f, r.w * 1.8f, r.h * 1.8f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 1.0f, 0.55f, 0.15f, 0.45f);
  if (lmus_estado() == LM_TOCANDO) ico("aj_play", r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w * 0.92f, (Cor){ 255, 168, 74 }, 1.0f);
  else if (cinza) ico("aj_play", r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w * 0.92f, (Cor){ 206, 210, 216 }, 1.0f);
}
static void ativar(int id);
static void ptTeclaMaq(int id, int f) { if (f != fase) return; ativar(id); }
static void teclasToque(const Quadro *q, float x, float dx, float y, float w, float h) {   // on a touch screen the keys of the machine work
  static const int K[4] = { N_ANT, N_PLAY, N_PROX, N_PLAY };
  if (cel()) for (int i = 0; i < 4; i++) { GfxRect r = qr(q, x + dx * (float)i, y, w, h, 1.1f); ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, ptTeclaMaq, K[i], fase); }
}
static void maquina(int m, float l, float t, float w) {
  static const float FH[4] = { 5.9f, 7.4f, 6.0f, 6.0f };
  static const char *const N[4] = { "deque", "rolo", "prato", "radio" };
  Quadro q = { l, t, w, 7.4f, FH[m] };
  char c[16];
  contador(c, sizeof c);
  if (m == 0) {
    GfxRect j = qr(&q, -1.32f, 0.62f, 7.4f * 0.52f, 5.0f * 0.52f, 0.62f);
    static const float ESC[3] = { 0.03f, 0.032f, 0.036f };
    gfx_cor(qr(&q, -1.32f, 0.62f, 3.8f, 2.6f, 0.4f), 0.04f, ESC[0], ESC[1], ESC[2], 1);
    fita(j.x, j.y, j.w, 1);
    AR(N[0], qtodo(&q));
    agulha(&q, 1.52f, 1.38f, 1.42f, 0.9f, 0); agulha(&q, 1.52f, 0.18f, 1.42f, 0.9f, 1);
    { int n = (int)(vuV[0] * 12.0f + 0.5f);
      for (int i = 0; i < n && i < 12; i++) { GfxRect r = qr(&q, 2.78f, -0.28f + (float)i * 0.19f, 0.34f, 0.1f, 1.0f); if (i < 8) gfx_cor(r, 0.18f, 0.36f, 0.86f, 0.56f, 1); else if (i < 10) gfx_cor(r, 0.18f, 1.0f, 0.72f, 0.30f, 1); else gfx_cor(r, 0.18f, 1.0f, 0.34f, 0.27f, 1); } }
    escritoEm(&q, c, 1.98f, -1.05f, 0.30f, 1.0f, 1.2f, 1, (Cor){ 150, 236, 255 }, 1.0f);
    teclaLuz(&q, -2.28f, -1.72f, 0.24f, 0);
    teclasToque(&q, -2.92f, 0.64f, -1.72f, 0.60f, 0.62f);
  } else if (m == 1) {
    float k = progresso(), ea = sqrtf(0.30f + (1.0f - k) * 1.35f), eb = sqrtf(0.30f + k * 1.35f);
    AR(N[1], qtodo(&q));
    for (int i = 0; i < 2; i++) {
      float x = i ? 1.58f : -1.58f, R = i ? eb : ea;
      GfxRect p = qr(&q, x, 1.72f, R * 2.04f, R * 2.04f, 1.28f), r = qr(&q, x, 1.72f, 3.1f, 3.1f, 1.4f);
      AR("fita_rolo", p);
      if (!discoPara()) gfx_girar(-vinAng * (i ? 0.8f : 1.0f) - (float)i * 0.6f, r.x + r.w * 0.5f, r.y + r.h * 0.5f);
      AR("carretel", r);
      if (!discoPara()) gfx_sem_girar();
    }
    agulha(&q, -2.2f, -2.1f, 1.35f, 0.8f, 0); agulha(&q, -0.62f, -2.1f, 1.35f, 0.8f, 1);
    escritoEm(&q, c, 2.5f, -2.97f, 0.20f, 1.05f, 0.72f, 1, (Cor){ 255, 200, 110 }, 1.0f);
    teclaLuz(&q, -1.83f, -2.97f, 0.15f, 0);
    teclasToque(&q, -2.55f, 0.72f, -2.97f, 0.7f, 0.5f);
  } else if (m == 2) {
    GfxRect r = qr(&q, -0.86f, 0.0f, 2.32f * 2.0f, 2.32f * 2.0f, 1.05f);
    float e = 0.82f, W = 7.4f * e * qs(&q) * 1.0f;
    GfxRect p = qr(&q, 2.45f, 1.72f, 0, 0, 1.1f);
    AR(N[2], qtodo(&q));
    discoCorpo(r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w * 0.5f, estAgora() == LMV_FIGURA);
    braco(p.x - 0.8644f * W, p.y - 0.1637f * W, W);
  } else {
    GfxRect j = qr(&q, 0, -0.78f, 7.4f * 0.245f, 5.0f * 0.245f, 0.62f);
    gfx_cor(qr(&q, 0, -0.78f, 1.86f, 1.3f, 0.5f), 0.04f, 0.03f, 0.032f, 0.036f, 1);
    fita(j.x, j.y, j.w, 0);
    AR(N[3], qtodo(&q));
    if (som_.grave > 0.01f) for (int i = 0; i < 2; i++) {   // its two speakers, over the still ones of the picture (1100 px wide)
      float e = q.w / 1100.0f, b = som_.grave, w = 300.0f * e * (1.0f + 0.068f * b), k = 140.0f * e * (1.0f + 0.24f * b), cx = q.l + (i ? 874.0f : 226.0f) * e, cy = q.t + 537.0f * e, R = 158.0f * e;
      AR(i ? "radio_cone_d" : "radio_cone_e", (GfxRect){ cx - w * 0.5f, cy - w * 0.5f, w, w });
      gfx_cor((GfxRect){ cx - 122.0f * e, cy - 122.0f * e, 244.0f * e, 244.0f * e }, 0.5f, 1, 1, 1, 0.055f * b);
      AR(i ? "radio_domo_d" : "radio_domo_e", (GfxRect){ q.l + (i ? 864.0f : 236.0f) * e - k * 0.5f, q.t + 532.0f * e - k * 0.5f, k, k });
      gfx_anel((GfxRect){ cx - R, cy - R, R * 2.0f, R * 2.0f }, 0.5f, fmaxf(1.5f, 4.0f * e), pal.ac[0], pal.ac[1], pal.ac[2], 0.75f * b);
    }
    if (lmus_estado() == LM_TOCANDO && lmnivel_ha() && !discoPara()) for (int i = 0; i < 28; i++) {   // the song on the dial, low notes on the left
      float e = q.w / 1100.0f, p = (float)i / 27.0f * (LMNIVEL_FAIXAS - 1.001f), f = p - floorf(p), v = som_.faixa[(int)p] * (1.0f - f) + som_.faixa[(int)p + 1] * f, h = (4.0f + 84.0f * v * (0.72f + 0.28f * fabsf(sinf((float)i * 2.4f)))) * e;
      gfx_cor((GfxRect){ q.l + (246.0f + 22.2f * (float)i) * e, q.t + 354.0f * e - h, 13.0f * e, h }, fminf(0.5f, 3.0f * e / h), 0.86f, 0.24f, 0.08f, 0.50f);
    }
    { GfxRect n = qr(&q, -1.55f + 3.4f * progresso(), 0.93f, 0.03f, 0.56f, 1.02f); if (n.w < 2.0f) n.w = 2.0f; gfx_cor(n, 0, 0.93f, 0.16f, 0.08f, 1); }
    teclaLuz(&q, -0.38f, 0.28f, 0.12f, 1);
    teclasToque(&q, -0.76f, 0.38f, 0.28f, 0.36f, 0.5f);
  }
}
static void segue(float *v, float m, float dt, float sobe, float cai) { *v += (m - *v) * fminf(1.0f, dt * (m > *v ? sobe : cai)); if (*v < 0.004f) *v = 0.0f; }
// The real sound (lmnivel.h). Where the device cannot tell it, the needles and the little bars
// keep the old movement by the clock, and nothing pretends to have a bass.
static void vuPasso(float dt) {
  static float t;
  LmNivel n;
  int toca = lmus_estado() == LM_TOCANDO, red = discoPara(), ha = lmnivel_ha();
  if (!toca || !lmnivel_ler(SDL_GetTicks(), &n)) memset(&n, 0, sizeof n);
  if (red) som_.grave = 0.0f; else segue(&som_.grave, n.grave, dt, 42.0f, 15.0f);
  for (int i = 0; i < LMNIVEL_FAIXAS; i++) segue(&som_.faixa[i], n.faixa[i], dt, 34.0f, 9.0f);
  for (int c = 0; c < 2; c++) {
    float k = (float)c, m = ha ? (c ? n.dir : n.esq) : toca ? anim_clamp(0.50f + 0.20f * sinf(t * 2.3f + k * 1.1f) + 0.14f * sinf(t * 5.9f + k * 2.3f) + 0.09f * sinf(t * 13.7f + k * 0.7f), 0.0f, 1.0f) : 0.0f;
    if (red) vuV[c] = toca ? 0.55f : 0.0f; else segue(&vuV[c], m, dt, ha ? 18.0f : 14.0f, ha ? 6.5f : 3.2f);
  }
  if (toca && !red) { t += dt; if (t > 1000.0f) t -= 1000.0f; }
}

// --- the poster -------------------------------------------------------------------------------------------------
static void poster(float l, float t, float w) {   // 5.6 x 7.2; the paper is 4.5 x 6.05
  Quadro q = { l, t, w, 5.6f, 7.2f };
  GfxRect p = qr(&q, 0, 0, 4.5f, 6.05f, 0.2f);
  float m = p.w * 0.05f, x = p.x + m, lw = p.w - m * 2.0f, y = p.y + m * 0.9f, c[3], px;
  char s[160], d[24];
  LmpFaixa f;
  TxtEstilo e;
  gfx_cor(p, 0, 0.905f, 0.885f, 0.845f, 1);
  capaEm((GfxRect){ x, y, lw, lw }, 0.0f); y += lw + p.h * 0.022f;
  px = p.w * 0.088f / U; e = cabe(px, px * 0.55f, 1, curIt.titulo, lw);
  if (altE(e) > 11.0f) TT(e, curIt.titulo, x, y, lw, CTINTA, 1.0f, 0);
  y += p.w * 0.088f * 1.30f;
  tempo((long)(lmus_dur() > 0.5 ? lmus_dur() : (double)curIt.duracao), d, sizeof d);
  px = p.w * 0.036f / U;
  if (px * U > 10.0f) { e = E(px, 1); TT(e, d, x + lw, y, lw * 0.3f, CTINTA, 0.8f, 2); TT(e, curIt.canal, x, y, lw * 0.66f, CTINTA, 0.9f, 0); }
  y += p.w * 0.036f * 1.9f;
  { float q0 = p.w * 0.062f, g = q0 * 0.22f;   // the colours of the cover, dark to light
    for (int i = 0; i < 5; i++) { float k = 0.24f + 0.19f * (float)i; for (int j = 0; j < 3; j++) c[j] = palAlvo.ac[j] * k + (i > 2 ? 0.06f * (float)(i - 2) : 0.0f) + palAlvo.alto[j] * (1.0f - k) * 0.6f; gfx_cor((GfxRect){ x + (q0 + g) * (float)i, y, q0, q0 }, 0.08f, c[0], c[1], c[2], 1); }
    faixaDe(&curIt, &f); snprintf(s, sizeof s, "%s", f.alb[0] ? f.alb : deOnde);
    px = p.w * 0.028f / U;
    if (s[0] && px * U > 10.0f) { e = E(px, 0); TT(e, s, x + lw, y + (q0 - altE(e)) * 0.5f, lw * 0.5f, CTINTA, 0.75f, 2); } }
  AR("poster", qtodo(&q));
}

// --- the full photograph: a cover that ends in a curve, with the time line along it --------------------------------
typedef struct { float p[8]; } Curva;   // four points of a curve, in px of the drawing
static void curvaEm(const Curva *c, float t, float *x, float *y, float *dx, float *dy) {
  float u = 1.0f - t, a = u * u * u, b = 3 * u * u * t, d = 3 * u * t * t, e = t * t * t, n;
  *x = a * c->p[0] + b * c->p[2] + d * c->p[4] + e * c->p[6]; *y = a * c->p[1] + b * c->p[3] + d * c->p[5] + e * c->p[7];
  *dx = 3 * u * u * (c->p[2] - c->p[0]) + 6 * u * t * (c->p[4] - c->p[2]) + 3 * t * t * (c->p[6] - c->p[4]);
  *dy = 3 * u * u * (c->p[3] - c->p[1]) + 6 * u * t * (c->p[5] - c->p[3]) + 3 * t * t * (c->p[7] - c->p[5]);
  n = sqrtf(*dx * *dx + *dy * *dy); if (n < 1e-4f) n = 1.0f; *dx /= n; *dy /= n;
}
// The page's light with the photograph's edge cut out of it, made on the processor when the song or
// the screen changes: `r` px of the drawing, one texel every `g`.
static GLuint corteT; static unsigned corteSig;
static void traco(unsigned char *o, int W, int H, float x0, float y0, float x1, float y1, float e, float a) {   // a rounded white stroke, lighter only
  int i0 = (int)fmaxf(0.0f, fminf(x0, x1) - e - 1.0f), i1 = (int)fminf((float)W - 1.0f, fmaxf(x0, x1) + e + 1.0f), j0 = (int)fmaxf(0.0f, fminf(y0, y1) - e - 1.0f), j1 = (int)fminf((float)H - 1.0f, fmaxf(y0, y1) + e + 1.0f);
  float vx = x1 - x0, vy = y1 - y0, q = vx * vx + vy * vy;
  for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
    float px = (float)i + 0.5f - x0, py = (float)j + 0.5f - y0, t = q > 1e-4f ? anim_clamp((px * vx + py * vy) / q, 0.0f, 1.0f) : 0.0f, dx = px - vx * t, dy = py - vy * t, k = anim_clamp(e - sqrtf(dx * dx + dy * dy) + 0.5f, 0.0f, 1.0f) * a;
    unsigned char *p = o + ((size_t)j * (size_t)W + (size_t)i) * 4u;
    if (k <= 0.0f) continue;
    { float n = k * 255.0f; if (n > (float)p[3]) p[3] = (unsigned char)n; }   // a mask of its own
  }
}
static float marca(int i, int n) { float h = 0.28f + 0.72f * fabsf(sinf((float)i * 0.83f) * cosf((float)i * 0.31f + 0.4f)), k = (float)(n - i) / 5.0f + 0.2f; return h * fminf(1.0f, k); }
static void corteFazer(const Curva *c, GfxRect r, int deitada, float off, float lado, float t0, float t1, float esp, int marcas, float amp) {
  float g = simples() ? 2.4f : 1.4f, H1 = LH / U, W1 = LW / U;
  int W = (int)(r.w / g), H = (int)(r.h / g);
  static float lim[1400];
  unsigned char *o, *m;
  unsigned s = ambSig ^ (unsigned)(W * 31 + H * 7 + marcas * 1009 + (int)c->p[0] * 13 + (int)(U * 977.0f));
  if (s == corteSig && corteT && glIsTexture(corteT)) return;
  if (W < 8 || H < 8 || W > 1390 || H > 1390) return;
  o = malloc((size_t)W * (size_t)H * 4u); m = calloc((size_t)W * (size_t)H, 4u);
  if (!o || !m) { free(o); free(m); return; }
  corteSig = s;
  for (int i = 0; i < 1400; i++) lim[i] = -1.0f;
  for (int i = 0; i <= 2600; i++) {   // where the edge is on every line (or column)
    float x, y, dx, dy, a, b;
    int k;
    curvaEm(c, (float)i / 2600.0f, &x, &y, &dx, &dy);
    a = deitada ? (x - r.x) / g : (y - r.y) / g; b = deitada ? (y - r.y) / g : (x - r.x) / g;
    k = (int)a; if (k >= 0 && k < 1400) lim[k] = b;
  }
  for (int i = 1; i < 1400; i++) if (lim[i] < 0.0f) lim[i] = lim[i - 1];
  if (lim[0] < 0.0f) lim[0] = lim[1];
  { float xa = 0, ya = 0;
    for (int i = 0; i <= 60; i++) { float x, y, dx, dy; curvaEm(c, t0 + (t1 - t0) * (float)i / 60.0f, &x, &y, &dx, &dy); x = (x - dy * off * lado - r.x) / g; y = (y + dx * off * lado - r.y) / g; if (i) traco(m, W, H, xa, ya, x, y, esp * 0.5f / g, 0.28f); xa = x; ya = y; }
    for (int i = 0; i < marcas; i++) { float x, y, dx, dy, a = off + esp + 5.0f, b = a + amp * marca(i, marcas); curvaEm(c, t0 + (t1 - t0) * ((float)i + 0.5f) / (float)marcas, &x, &y, &dx, &dy);
      traco(m, W, H, (x - dy * a * lado - r.x) / g, (y + dx * a * lado - r.y) / g, (x - dy * b * lado - r.x) / g, (y + dx * b * lado - r.y) / g, esp * 0.31f / g, 0.34f); } }
  for (int j = 0; j < H; j++) for (int i = 0; i < W; i++) {
    unsigned char *p = o + ((size_t)j * (size_t)W + (size_t)i) * 4u;
    float b[3], d = deitada ? (float)j + 0.5f - lim[i] : ((float)i + 0.5f - lim[j]) * (lado > 0.0f ? -1.0f : 1.0f), k = (float)m[((size_t)j * (size_t)W + (size_t)i) * 4u + 3u] / 255.0f, br = anim_clamp(1.0f - fabsf(d) / 1.1f, 0.0f, 1.0f) * 0.30f;
    ambCor((r.x + ((float)i + 0.5f) * g) / W1, (r.y + ((float)j + 0.5f) * g) / H1, b);
    k = fmaxf(k, br);
    for (int a = 0; a < 3; a++) p[a] = (unsigned char)(anim_clamp(b[a] + (1.0f - b[a]) * k, 0.0f, 1.0f) * 255.0f + 0.5f);
    p[3] = (unsigned char)(anim_clamp(d + 0.5f, 0.0f, 1.0f) * 255.0f + 0.5f);
  }
  if (!corteT || !glIsTexture(corteT)) glGenTextures(1, &corteT);
  glBindTexture(GL_TEXTURE_2D, corteT);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, o);
  gfx_tex_esquecer(corteT);
  free(o); free(m);
}
static void risco(float x0, float y0, float x1, float y1, float e, float a) {   // an opaque stroke in the accent
  float dx = x1 - x0, dy = y1 - y0, n = sqrtf(dx * dx + dy * dy), mx = (x0 + x1) * 0.5f, my = (y0 + y1) * 0.5f, L = n + e;
  gfx_girar(atan2f(dy, dx), mx, my);
  gfx_cor((GfxRect){ mx - L * 0.5f, my - e * 0.5f, L, e }, 0.5f, pal.ac[0], pal.ac[1], pal.ac[2], a);
  gfx_sem_girar();
}
static Curva curA; static float curT0, curT1; static int curOn;
static void fotoCheia(const Curva *c, GfxRect capa, GfxRect faixaR, int deitada, float off, float lado, float t0, float t1, float esp, int marcas, float amp, float px) {
  float k = progresso(), xa = 0, ya = 0, tk = t0 + (t1 - t0) * k;
  char a[24], b[28];
  TxtEstilo e = E(px, 1);
  int n = 40, f = emFoco(N_BARRA);
  corteFazer(c, faixaR, deitada, off, lado, t0, t1, esp, marcas, amp);
  capaEm((GfxRect){ X(capa.x), X(capa.y), X(capa.w), X(capa.h) }, 0.0f);
  if (corteT) gfx_logo((GfxRect){ X(faixaR.x), X(faixaR.y), X(faixaR.w), X(faixaR.h) }, corteT, 1.0f);
  for (int i = 0; i <= n; i++) {
    float t = t0 + (tk - t0) * (float)i / (float)n, x, y, dx, dy;
    curvaEm(c, t, &x, &y, &dx, &dy); x = X(x - dy * off * lado); y = X(y + dx * off * lado);
    if (i && k > 0.001f) risco(xa, ya, x, y, X(esp), 1.0f);
    xa = x; ya = y;
  }
  for (int i = 0; i < marcas; i++) { float t = t0 + (t1 - t0) * ((float)i + 0.5f) / (float)marcas, x, y, dx, dy, p = off + esp + 5.0f, q = p + amp * marca(i, marcas); if (t > tk) break; curvaEm(c, t, &x, &y, &dx, &dy); risco(X(x - dy * p * lado), X(y + dx * p * lado), X(x - dy * q * lado), X(y + dx * q * lado), X(esp * 0.62f), 0.95f); }
  if (f) gfx_cor((GfxRect){ xa - X(11), ya - X(11), X(22), X(22) }, 0.5f, 1, 1, 1, 1);
  horas(a, sizeof a, b, sizeof b);
  for (int i = 0; i < 2; i++) { float x, y, dx, dy, w = i ? larg(e, b) : larg(e, a); curvaEm(c, i ? fminf(1.0f, t1 + 0.055f) : fmaxf(0.0f, t0 - 0.055f), &x, &y, &dx, &dy); x = X(x - dy * (off + 1.0f) * lado); y = X(y + dx * (off + 1.0f) * lado); x = anim_clamp(x, w * 0.5f + X(6), LW - w * 0.5f - X(6)); TT(e, i ? b : a, x, y - altE(e) * 0.5f, X(90), CA(), 1.0f, 1); }
  curA = *c; curT0 = t0; curT1 = t1; curOn = 1;
}
