// AS FONTES DA LEGACYMUSIC, a lista e as opcoes (incluido por lmaddontela.c).
//
// Uma pagina so, com a cara de cada design: V3 vidro e objetos 3D, V2 o rack do
// Studio (unidades de metal, visor ambar, VUs), V1 uma linha com as paradas em
// ordem. Quem manda na ordem e lmaddon.c; aqui so se desenha e se le o foco.
// Zonas do foco: 0 a lista, 1 as opcoes, 2 os botoes do alto.
static int look(void) { int d = ajustes_lm_design(); return d < 0 || d > 2 ? L_V3 : d; }
static unsigned H4(float r, float g, float b, float a) {
  float v[4] = { r, g, b, a };
  unsigned k = 0;
  for (int i = 0; i < 4; i++) k = k << 8 | (unsigned)(anim_clamp(v[i], 0.0f, 1.0f) * 255.0f + 0.5f);
  return k;
}
static void deg2(GfxRect r, float raioPx, int hor, unsigned a, unsigned b) { const float p[2] = { 0, 1 }; const unsigned c[2] = { a, b }; if (!medindo) gfx_degrade(r, raioPx, hor, 2, p, c); }

static void fundo(void) {
  GfxRect t = { 0, 0, LW, LH };
  float g = fmaxf(LW, LH);
  int l = look();
  if (l == L_V2) {
    gfx_cor(t, 0, 0.022f, 0.060f, 0.050f, 1.0f);
    gfx_luz_canto(t, 0, LW * 0.06f, 0, g * 0.58f, 0.059f, 0.353f, 0.263f, 0.90f);
    gfx_luz_canto(t, 0, LW * 0.94f, 0, g * 0.52f, 0.047f, 0.290f, 0.361f, 0.80f);
  } else if (l == L_V1) {
    gfx_cor(t, 0, 0.020f, 0.039f, 0.078f, 1.0f);
    gfx_luz_canto(t, 0, LW * 0.55f, 0, g * 0.62f, 0.082f, 0.165f, 0.302f, 1.0f);
  } else {
    gfx_cor(t, 0, 0.040f, 0.036f, 0.055f, 1.0f);
    gfx_luz_canto(t, 0, LW * 0.90f, LH * 0.16f, g * 0.66f, ac[0] * 0.62f, ac[1] * 0.62f, ac[2] * 0.62f, 0.60f);
    gfx_luz_canto(t, 0, LW * 0.08f, LH, g * 0.58f, ac[0] * 0.30f + 0.20f, ac[1] * 0.22f + 0.08f, ac[2] * 0.25f + 0.24f, 0.55f);
  }
}
static int largo(void) { return cel() && LW / U >= 560.0f; }                    // telefone deitado, tablet, carro
static float x0(void) {
  float r = cel() ? 0.0f : ajustes_rail_largura_fixa();
  if (!cel()) return r > 1.0f ? 32.0f * U + r : 44.0f * U;
  return fmaxf(16.0f * U, (LW - (largo() && tela != T_LINK ? 1040.0f : 600.0f) * U) * 0.5f);
}
static float larg(void) { return cel() ? LW - 2.0f * x0() : LW - x0() - 44.0f * U; }

// Um botao redondo do alto (telefone).
static void bolaTopo(int id, const char *ic, float x, float yc, int cheio) {
  float d = 44.0f * U, t = 21.0f * U;
  GfxRect r = { x, yc - d * 0.5f, d, d };
  static const Cor PR = { 11, 13, 18 };
  gfx_cor(r, 0.5f, 1, 1, 1, cheio ? 1.0f : 0.10f);
  if (!cheio) gfx_anel(r, 0.5f, 1.4f, 1, 1, 1, 0.20f);
  IC(ic, x + (d - t) * 0.5f, yc - t * 0.5f, t, cheio ? PR : C1, 1.0f);
  item(id, r, 2, 0);
}
// O alto de todas as telas. `bot`: com "Quem tem esta musica?" e "Adicionar uma
// fonte". Devolve o fim dele. Na TV o subtitulo entra aqui; no telefone, quem
// desenha a pagina o poe no que rola.
static float topo(const char *tit, const char *sb, int bot) {
  float x = x0(), w = larg();
  if (cel()) {
    float y = 20.0f * U, b = 44.0f * U, lim = ilha_limite_dir(y, y + b, 10.0f, x + w), tx = x + b + 13.0f * U;
    TxtEstilo e = E(29, 1);
    GfxRect r = { x, y, b, b };
    if (bot) { bolaTopo(I_ADD, "aj_plus", lim - b, y + b * 0.5f, 1); bolaTopo(I_QUEM, "aj_search", lim - b * 2.0f - 9.0f * U, y + b * 0.5f, 0); lim -= b * 2.0f + 19.0f * U; }
    for (float q = 26.0f; q > 14.0f && largE(e, tit) > lim - tx; q -= 1.5f) e = E(q, 1);
    gfx_cor(r, 0.5f, 1, 1, 1, 0.09f); gfx_anel(r, 0.5f, 1.4f, 1, 1, 1, 0.18f);
    IC("aj_chevron-left", x + 11.0f * U, y + 11.0f * U, 22.0f * U, C1, 1.0f);
    T(e, tit, tx, y + (b - altE(e)) * 0.5f, lim - tx, C1, 1.0f);
    item(I_VOLTAR, r, 0, 0);
    return y + b;
  }
  { int v2 = look() == L_V2;
    float y = (v2 ? 36.0f : 32.0f) * U, dir = ilha_limite_dir(y, y + 64.0f * U, 20.0f, x + w), tx = x;
    TxtEstilo e = E(v2 ? 27.0f : look() == L_V1 ? 32.0f : 33.0f, 1), es = E(15, 0);
    float h = altE(e);
    if (bot) {
      const char *a = i18n("Adicionar uma fonte"), *q = i18n("Quem tem esta música?");
      float wa = fminf(botaoW(a, "aj_plus", 46), w * 0.27f), wq = fminf(botaoW(q, "aj_search", 46), w * 0.27f), yb = y + 4.0f * U;
      botao(I_QUEM, 2, dir - wa - wq - 14.0f * U, yb, wq, 46, q, "aj_search", B_VIDRO);
      botao(I_ADD, 2, dir - wa, yb, wa, 46, a, "aj_plus", B_VIDRO);
      dir -= wa + wq + 34.0f * U;
    }
    if (v2) { IC("aj_disc-3", tx, y + (h - 28.0f * U) * 0.5f, 28.0f * U, cAc, 1.0f); tx += 41.0f * U; }
    for (float q = 26.0f; q > 18.0f && largE(e, tit) > dir - tx; q -= 1.5f) e = E(q, 1);
    { float tw = T(e, tit, tx, y + (h - altE(e)) * 0.5f, dir - tx, C1, 1.0f);
      if (v2 && tx + tw + 100.0f * U < dir) {
        TxtEstilo p = E(13, 1);
        GfxRect r = { tx + tw + 14.0f * U, y + (h - 27.0f * U) * 0.5f, largE(p, "Studio") + 28.0f * U, 27.0f * U };
        gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 1.0f);
        T(p, "Studio", r.x + 14.0f * U, r.y + (r.h - altE(p)) * 0.5f, r.w, cTinta, 1.0f);
      } }
    y += h + 6.0f * U;
    if (sb) { if (largE(es, sb) > dir - x) es = E(13, 0); T(es, sb, x, y, (bot ? dir : x0() + w) - x, C2, 0.92f); y += altE(es); }
    return y; }
}
// Teclas no canto de baixo, a direita, para nao brigar com a lista.
static void dicasDir(const char *const *p) {
  float w = 0.0f, h = 25.0f * U, x, y = LH - 20.0f * U - h;
  TxtEstilo e1 = E(14, 1), e2 = E(15, 0);
  if (cel()) return;
  for (const char *const *q = p; q[0]; q += 2) w += largE(e1, q[0]) + 27.0f * U + largE(e2, q[1]) + (q[2] ? 22.0f * U : 0.0f);
  x = x0() + larg() - w;
  for (; p[0]; p += 2) {
    float w1 = largE(e1, p[0]);
    GfxRect r = { x, y, w1 + 18.0f * U, h };
    gfx_cor(r, 0.30f, 1, 1, 1, 0.12f); gfx_anel(r, 0.30f, 1.2f, 1, 1, 1, 0.16f);
    T(e1, p[0], x + 9.0f * U, y + (h - altE(e1)) * 0.5f, w1 + 2.0f, C1, 1.0f);
    x += r.w + 9.0f * U;
    x += T(e2, p[1], x, y + (h - altE(e2)) * 0.5f, 420.0f * U, C3, 1.0f) + 22.0f * U;
  }
}

// --- figuras ------------------------------------------------------------------------
static int arte3d(const char *n, GfxRect r, float a) {
  char p[1100];
  unsigned t;
  if (medindo) return 1;
  lmcaminho_arte(n, p, sizeof p);
  if (!(t = tex_obter_larg(p, r.w))) return 0;
  gfx_tex_aspect_atual = 0.0f;
  gfx_rect(r, t, GFX_ARTE, 0, 0, 0, 0, 1, 1, 1, a);
  return 1;
}
// O que representa uma fonte: servidor, pendrive e YouTube Music em 3D; um addon,
// a letra dele.
static void figura(int tipo, const char *nome, GfxRect r, float a) {
  static const char *const N[4] = { NULL, "c_server", "c_usb", "c_nuvem" };
  float g = r.w * 0.12f;
  if (medindo) return;
  if (tipo && arte3d(N[tipo & 3], (GfxRect){ r.x - g, r.y - g, r.w + 2.0f * g, r.h + 2.0f * g }, a)) return;
  lmaddon_ladrilho(r, tipo == F_YT_ ? NULL : nome, a);
}
static const char *iconeDe(int tipo) { return tipo == LMT_SERVIDOR ? "aj_server" : tipo == LMT_USB ? "aj_usb" : tipo == F_YT_ ? "aj_music" : "aj_puzzle"; }
// Os fios de som atras do objeto grande. Parados: a pagina nao gasta GPU a toa.
static void fios(float x, float yc, float w, float amp) {
  int n = fraco() ? 1 : 5, seg = fraco() ? 24 : 40;
  if (medindo) return;
  for (int j = 0; j < n; j++) for (int i = 0; i < seg; i++) {
    float t[2] = { (float)i / (float)seg, (float)(i + 1) / (float)seg }, y[2], xa = x + w * t[0], xb = x + w * t[1], e = 1.6f, k = (float)j * 0.34f;
    for (int q = 0; q < 2; q++) y[q] = yc + amp * (sinf(t[q] * 7.0f + k) * 0.62f * sinf(t[q] * 3.1f + 0.2f) + cosf(t[q] * 13.0f + k * 0.6f) * 0.18f);
    gfx_girar(atan2f(y[1] - y[0], xb - xa), xa, y[0]);
    gfx_cor((GfxRect){ xa, y[0] - e * 0.5f, hypotf(xb - xa, y[1] - y[0]), e }, 0, ac[0], ac[1], ac[2], 0.62f * (1.0f - (float)j / (float)n * 0.8f) * fminf(1.0f, fminf(t[0], 1.0f - t[0]) * 14.0f + 0.1f));
    gfx_sem_girar();
  }
}
static void ponto(float x, float yc, float d, Cor c, float a) {
  float r = c.r / 255.0f, g = c.g / 255.0f, b = c.b / 255.0f;
  if (medindo) return;
  if (!fraco()) gfx_cor((GfxRect){ x - d * 0.5f, yc - d, d * 2.0f, d * 2.0f }, 0.5f, r, g, b, 0.20f * a);
  gfx_cor((GfxRect){ x, yc - d * 0.5f, d, d }, 0.5f, r, g, b, a);
}

// --- uma linha ------------------------------------------------------------------------
static const Cor CBOM = { 141, 240, 180 }, CPRETO = { 12, 15, 20 }, CAMB = { 255, 196, 107 };
typedef struct { int tipo, id, num, on, giro; const char *nome; char sub[220], dir[80]; Cor cs; } Lin;
static const char *tipoDe(const LmaVista *v) {
  const char *s = i18n("Meu servidor");
  return v->tipo == LMT_ADDON ? i18n("Addon") : v->tipo == LMT_SERVIDOR && strcmp(v->nome, s) ? s : "";
}
static void linDe(int i, int num, Lin *l) {           // i == nV: o YouTube Music
  char d[160];
  const char *t;
  memset(l, 0, sizeof *l);
  l->id = I_LINHA + i; l->num = num;
  if (i >= nV) {
    l->tipo = F_YT_; l->id = I_YT; l->on = 1; l->nome = "YouTube Music"; l->cs = C3;
    snprintf(l->sub, sizeof l->sub, "%s", i18n("Sempre por último")); snprintf(l->dir, sizeof l->dir, "%s", qualYT());
    return;
  }
  { const LmaVista *v = &V[i];
    Cor c;
    l->tipo = v->tipo; l->on = v->ligado; l->nome = v->nome; l->giro = v->ligado && v->checando;
    estado(v, d, sizeof d, &c);
    if (v->ligado && !v->checando && v->estado == LMAE_OK) snprintf(d, sizeof d, "%s", i18n("Funcionando"));   // a qualidade tem o lugar dela
    if (v->ligado && !v->checando && v->estado == LMAE_SEM && v->pulando) snprintf(d, sizeof d, "%s", i18n("Sem resposta, pulado"));
    l->cs = !v->ligado ? COFF : v->checando ? cAc : v->estado == LMAE_OK ? CBOM : v->estado == LMAE_NOVO ? C3 : CAMB;
    t = tipoDe(v);
    snprintf(l->sub, sizeof l->sub, "%s%s%s", t, t[0] ? " · " : "", d);
    if (!v->ligado) snprintf(l->dir, sizeof l->dir, "%s", i18n("Desligado"));
    else if (v->tipo != LMT_ADDON) { if (v->faixas > 0) snprintf(l->dir, sizeof l->dir, i18n("%d músicas"), v->faixas); }
    else if (v->estado == LMAE_OK || v->estado == LMAE_NOVO) snprintf(l->dir, sizeof l->dir, "%s", qualDe(v)); }
}
static void parafuso(float x, float y) {
  float d = 10.0f * U;
  gfx_cor((GfxRect){ x, y, d, d }, 0.5f, 0.42f, 0.47f, 0.45f, 1.0f);
  gfx_cor((GfxRect){ x + d * 0.14f, y + d * 0.10f, d * 0.5f, d * 0.5f }, 0.5f, 0.86f, 0.89f, 0.88f, 0.75f);
  gfx_girar(0.6f, x + d * 0.5f, y + d * 0.5f);
  gfx_cor((GfxRect){ x + d * 0.1f, y + d * 0.43f, d * 0.8f, d * 0.14f }, 0, 0.08f, 0.10f, 0.09f, 1.0f);
  gfx_sem_girar();
}
static void visor(GfxRect r, const char *s, int on) {
  static const Cor AM = { 255, 196, 107 }, AP = { 120, 100, 70 };
  float q = cel() ? 12.0f : 13.0f;
  gfx_cor(r, ra(r, 7), 0.125f, 0.080f, 0.027f, 1.0f);
  gfx_anel(r, ra(r, 7), 1.4f, 0, 0, 0, 0.55f);
  while (q > 9.0f && largE(E(q, 1), s) > r.w - 14.0f * U) q -= 0.7f;
  TC(E(q, 1), s, r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w - 10.0f * U, on ? AM : AP, 1.0f);
}
// A linha do V3 (vidro) e do V2 (unidade do rack). `sobe`: esta sendo movida.
#define COM_ALCA 400.0f                                // mais estreita (o carro), a linha fica so com a chave
static void linha(const Lin *l, GfxRect r, int sobe, float a) {
  int c = cel(), v2 = look() == L_V2, f = emFoco(l->id), sel = !c && selItem == l->id && !movendo && zona != 2, claro = f && !v2 && !sobe, larg2 = c && largo() && !v2, alca = r.w >= COM_ALCA * U;
  float raio = v2 ? 9.0f : 20.0f, pad = (v2 ? (c ? 24.0f : 32.0f) : c ? 11.0f : 14.0f) * U, x = r.x + pad, dir = r.x + r.w - (v2 ? (c ? 24.0f : 30.0f) : c ? 14.0f : 20.0f) * U, yc = r.y + r.h * 0.5f;
  float k = (c ? (larg2 && alca ? 52.0f : 46.0f) : 48.0f) * U, al = l->on ? a : a * 0.62f, h1, h2, ty, lim;
  TxtEstilo e1 = E(c ? 17.0f : 19.0f, 1), e2 = E(c ? 13.0f : 14.0f, 0), en = E(v2 ? (c ? 19.0f : 25.0f) : c ? 17.0f : 20.0f, 1), ed = E(c ? 13.0f : 14.5f, 1);
  Cor ct = claro ? CPRETO : C1, cs = claro ? (Cor){ 70, 76, 88 } : C2;
  char n[8];
  if (v2) {
    unsigned a1 = l->on ? H4(0.165f, 0.214f, 0.196f, 1) : H4(0.108f, 0.135f, 0.125f, 1), a2 = l->on ? H4(0.079f, 0.114f, 0.102f, 1) : H4(0.063f, 0.086f, 0.078f, 1);
    if (fraco()) gfx_cor(r, ra(r, raio), 0.120f, 0.160f, 0.147f, 1.0f); else deg2(r, raio * U, 0, a1, a2);
    gfx_cor((GfxRect){ r.x + raio * U, r.y + 1.0f, r.w - 2.0f * raio * U, 1.5f }, 0, 1, 1, 1, 0.20f);
    if (sobe) { gfx_cor(r, ra(r, raio), ac[0], ac[1], ac[2], 0.14f); gfx_anel(r, ra(r, raio), 2.0f, ac[0], ac[1], ac[2], 0.9f); }
    { float m = 6.0f * U, d = 10.0f * U; parafuso(r.x + m, r.y + m); parafuso(r.x + m, r.y + r.h - m - d); parafuso(r.x + r.w - m - d, r.y + m); parafuso(r.x + r.w - m - d, r.y + r.h - m - d); }
    if (f || (sobe && !c)) anel(r, raio); else if (sel) gfx_anel(r, ra(r, raio), 2.0f, ac[0], ac[1], ac[2], 0.6f);
  } else if (sobe) {
    gfx_cor(r, ra(r, raio), 0.105f, 0.115f, 0.150f, 1.0f); gfx_cor(r, ra(r, raio), ac[0], ac[1], ac[2], 0.22f); gfx_anel(r, ra(r, raio), 1.5f, ac[0], ac[1], ac[2], 0.60f);
    if (!c) anel(r, raio);
  } else if (claro) { gfx_cor(r, ra(r, raio), 1, 1, 1, 1.0f); anel(r, raio); }
  else {
    sub(r, raio, a);
    if (sel) { gfx_cor(r, ra(r, raio), ac[0], ac[1], ac[2], 0.16f); gfx_anel(r, ra(r, raio), 1.5f, ac[0], ac[1], ac[2], 0.55f); }
  }
  // Numero (o desligado nao tem) e figura.
  { float wn = (c ? 22.0f : 28.0f) * U;
    if (l->on) { snprintf(n, sizeof n, "%d", l->num); TC(en, n, x + wn * 0.5f, yc, wn + 8.0f, v2 ? cAc : ct, a); }
    x += wn + (c ? 9.0f : 13.0f) * U; }
  if (v2) { if (l->giro) giro(x - 3.0f * U, yc - 8.0f * U, 16.0f * U, cAc, a); else ponto(x, yc, 10.0f * U, l->tipo == F_YT_ ? CBOM : l->on ? l->cs : (Cor){ 59, 71, 68 }, a); x += (c ? 20.0f : 27.0f) * U; }
  else { figura(l->tipo, l->nome, (GfxRect){ x, yc - k * 0.5f, k, k }, al); x += k + (c ? 12.0f : 16.0f) * U; }
  // O fim da linha.
  if (v2) {
    float w = (c ? 78.0f : 146.0f) * U, h = (c ? 30.0f : 36.0f) * U;
    if (!c) { float d = 46.0f * U; gfx_girar(l->on ? 0.7f : -2.2f, dir - d * 0.5f, yc); arte3d("c_botao", (GfxRect){ dir - d, yc - d * 0.5f, d, d }, l->on ? 1.0f : 0.6f); gfx_sem_girar(); dir -= d + 16.0f * U; }
    if (c && r.w < 420.0f * U) w = 64.0f * U;
    char vis[80];
    snprintf(vis, sizeof vis, "%s", l->dir);
    if (c && l->on) {                                 // o visor pequeno: "Hi-Res", "3204"
      if (!strncmp(vis, "Hi-Res ", 7)) vis[6] = 0;
      else if (vis[0] >= '0' && vis[0] <= '9' && largE(E(10.5f, 1), vis) > w - 14.0f * U) vis[strcspn(vis, " ")] = 0;
    }
    visor((GfxRect){ dir - w, yc - h * 0.5f, w, h }, vis[0] ? vis : l->on ? "- - -" : i18n("Desligado"), l->on && l->dir[0]);
    dir -= w + 12.0f * U;
  } else if (larg2 && l->tipo != F_YT_) {
    float gx = dir - 9.0f * U;
    if (alca) for (int q = 0; q < 6; q++) gfx_cor((GfxRect){ gx + (float)(q & 1) * 7.0f * U - 2.0f * U, yc + (float)(q / 2 - 1) * 7.0f * U - 2.0f * U, 4.0f * U, 4.0f * U }, 0.5f, 1, 1, 1, 0.55f * a);
    if (alca) dir -= 30.0f * U;
    chave(dir, yc, l->on, a); dir -= 62.0f * U;
  } else {
    const char *ic = sobe ? "aj_arrow-up-down" : l->tipo == F_YT_ ? "aj_lock" : "aj_menu";
    float t = 19.0f * U, w = largE(ed, l->dir);
    IC(ic, dir - t, yc - t * 0.5f, t, ct, sobe ? 1.0f : 0.5f * a); dir -= t + (c ? 11.0f : 18.0f) * U;
    // No telefone estreito a qualidade cede o lugar ao nome.
    if (w > 0.0f && !(c && largE(e1, l->nome) > dir - w - 10.0f * U - x) && w < (dir - x) * 0.6f) { T(ed, l->dir, dir - w, yc - altE(ed) * 0.5f, w + 2.0f, ct, 0.9f * al); dir -= w + 14.0f * U; }
  }
  lim = dir - x;
  if (c) for (float q = 16.0f; q > 13.5f && largE(e1, l->nome) > lim; q -= 1.0f) e1 = E(q, 1);
  h1 = altE(e1);
  { char s[220];
    float xs = v2 ? x : x + 15.0f * U;
    if (sobe) { int m, lg = lugar(movDe, &m); snprintf(s, sizeof s, i18n("Era o número %d"), lg ? lg : movDe + 1); } else snprintf(s, sizeof s, "%s", l->sub);
    if (v2 && c && !sobe) { const char *p = strstr(s, " · "); if (p) memmove(s, p + 4, strlen(p + 4) + 1); }
    if (c && largE(e2, s) > dir - xs) { const char *p = strstr(s, " · "); if (p) memmove(s, p + 4, strlen(p + 4) + 1); }   // " · " tem 4 bytes
    h2 = medir2(e2, s, dir - xs, c ? r.h - h1 - 8.0f * U : 0.0f);
    ty = yc - (h1 + h2 + 2.0f * U) * 0.5f;
    T(e1, l->nome, x, ty, lim, ct, al);
    if (!v2) { if (l->giro) giro(x - 2.0f * U, ty + h1 + 2.0f * U + (altE(e2) - 12.0f * U) * 0.5f, 12.0f * U, claro ? CPRETO : cAc, a); else ponto(x, ty + h1 + 2.0f * U + altE(e2) * 0.5f, 7.0f * U, l->cs, a); }
    T2(e2, s, xs, ty + h1 + 2.0f * U, dir - xs, c ? r.h - h1 - 8.0f * U : 0.0f, cs, a * 0.95f); }
}
// O rack do V2: dois montantes de madeira e o fundo escuro.
static void rack(GfxRect r) {
  float m = 15.0f * U;
  gfx_cor(r, ra(r, 12), 0.040f, 0.060f, 0.052f, 1.0f);
  deg2((GfxRect){ r.x, r.y, m, r.h }, 10.0f * U, 1, H4(0.235f, 0.145f, 0.085f, 1), H4(0.445f, 0.290f, 0.160f, 1));
  deg2((GfxRect){ r.x + r.w - m, r.y, m, r.h }, 10.0f * U, 1, H4(0.445f, 0.290f, 0.160f, 1), H4(0.235f, 0.145f, 0.085f, 1));
}
// Uma parada da linha do V1.
static void parada(const Lin *l, float cx, float cy, float d, int sobe, float a) {
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  int ruim = l->on && l->tipo != F_YT_ && l->cs.r == CAMB.r && l->cs.b == CAMB.b, cheio = l->on && !ruim, f = emFoco(l->id) || (sobe && !cel());
  float t = d * 0.42f;
  gfx_cor((GfxRect){ r.x - 5.0f * U, r.y - 5.0f * U, d + 10.0f * U, d + 10.0f * U }, 0.5f, 0.020f, 0.039f, 0.078f, 1.0f);
  if (cheio) gfx_cor(r, 0.5f, 1, 1, 1, a); else gfx_cor(r, 0.5f, 0.055f, 0.090f, 0.157f, 1.0f);
  if (f) gfx_anel_fora(r, 0.5f, 4.0f * U, 3.0f * U, 1, 1, 1, 1.0f);
  else gfx_anel_fora(r, 0.5f, 2.5f * U, 1.6f * U, ruim ? 1.0f : l->on ? ac[0] : 0.4f, ruim ? 0.77f : l->on ? ac[1] : 0.4f, ruim ? 0.42f : l->on ? ac[2] : 0.45f, a);
  if (l->giro) giro(cx - t * 0.5f, cy - t * 0.5f, t, (Cor){ 40, 70, 130 }, 1.0f);
  else IC(iconeDe(l->tipo), cx - t * 0.5f, cy - t * 0.5f, t, cheio ? CPRETO : ruim ? CAMB : C1, l->on ? 1.0f : 0.5f);
}

// --- as opcoes da fonte -----------------------------------------------------------------
static float linhaBase(int id, float x, float y, float w, float h, const char *t, const char *s, const char *val, const char *ic, Cor ct, int ultima) {
  TxtEstilo ev = E(cel() ? 15.0f : 15.0f, 0);
  float d = ic ? 27.0f * U : 0.0f, wv = 0.0f, y1 = y;
  if (val && val[0]) { wv = fminf(largE(ev, val), (w - d) * 0.52f); if (largE(E(16, 1), t) + wv + d + 14.0f * U > w) { s = val; wv = 0.0f; val = NULL; } }
  y = linhaOp(id, x, y, w, h, t, s, C3, ct, 0, ultima, d + (wv > 0.0f ? wv + 12.0f * U : 0.0f));
  if (wv > 0.0f) T(ev, val, x + w - d - wv, y1 + (h - altE(ev)) * 0.5f, wv + 2.0f, C2, 1.0f);
  if (ic) IC(ic, x + w - 18.0f * U, y1 + (h - 18.0f * U) * 0.5f, 18.0f * U, C2, 0.8f);
  return y;
}
static void quando(const LmaVista *v, char *s, size_t n) {   // "Respondeu em 0,1 s, ha 2 min"
  char ha[64], q[64];
  if (v->tipo != LMT_ADDON) {
    if (!v->ligado) snprintf(s, n, "%s", i18n("Não é perguntado"));
    else if (v->checando) snprintf(s, n, "%s", i18n("Lendo as músicas…"));
    else if (v->estado != LMAE_OK) snprintf(s, n, "%s", i18n("Sem resposta"));
    else snprintf(s, n, i18n("%d músicas"), v->faixas);
    return;
  }
  if (v->haSeg >= 0) haQuanto(v->haSeg, ha, sizeof ha); else ha[0] = 0;
  if (!v->ligado) snprintf(s, n, "%s", i18n("Não é perguntado"));
  else if (v->checando) snprintf(s, n, "%s", i18n("Verificando…"));
  else if (v->haSeg < 0) snprintf(s, n, "%s", i18n("Ainda não verificado"));
  else if (v->estado == LMAE_OK && v->ms) { snprintf(q, sizeof q, i18n("Respondeu em %.1f s"), fmaxf(0.1f, (float)v->ms / 1000.0f)); plrui_decimal(q); snprintf(s, n, "%s, %s", q, ha); }
  else snprintf(s, n, "%s, %s", v->estado == LMAE_OK ? i18n("Funcionando") : v->estado == LMAE_QUEBRADO ? i18n("O link parou de funcionar") : v->estado == LMAE_PRESO ? i18n("Só responde ao app dele") : v->estado == LMAE_TOKEN ? i18n("Precisa de um código de acesso") : i18n("Sem resposta"), ha);
}
static const char *problema(const LmaVista *v) {
  if (!v->ligado || v->checando || v->estado == LMAE_OK || v->estado == LMAE_NOVO) return NULL;
  if (v->tipo == LMT_SERVIDOR) return i18n("O servidor não respondeu. Confira se ele está ligado, o endereço e a senha.");
  if (v->tipo == LMT_USB) return NULL;
  return v->estado == LMAE_QUEBRADO ? i18n("O link dele não leva mais a um addon. Peça um link novo a quem o mantém.")
       : v->estado == LMAE_PRESO ? i18n("Ele só responde ao app para que foi feito, então o Legacy+ não toca nada dele.")
       : v->estado == LMAE_TOKEN ? i18n("Conecte a sua conta no site dele e cole aqui o link que ele der. Se já funcionou antes, o código venceu.")
       : i18n("Ele parou de responder. As músicas o pulam por 5 minutos, depois ele ganha outra chance.");
}
// O objeto grande no alto do cartao.
static float heroi(float x, float y, float w, int tipo, const char *nome, float h) {
  int l = look();
  if (l == L_V1) return 0.0f;
  if (medindo) return h + 10.0f * U;
  if (l == L_V2) {
    float wv = fminf(w, h / 0.338f), hv = wv * 0.338f;
    lmcaminho_vus(x + (w - wv) * 0.5f, y + (h - hv) * 0.5f, wv);
  } else {
    float d = h * 0.98f;
    fios(x - 20.0f * U, y + h * 0.52f, w + 40.0f * U, h * 0.42f);
    if (tipo) figura(tipo, nome, (GfxRect){ x + (w - d * 0.86f) * 0.5f, y + (h - d * 0.86f) * 0.5f, d * 0.86f, d * 0.86f }, 1.0f);
    else { float q = h * 0.62f; lmaddon_ladrilho((GfxRect){ x + (w - q) * 0.5f, y + (h - q) * 0.5f, q, q }, nome, 1.0f); }
  }
  return h + 10.0f * U;
}
typedef struct { int id; const char *t, *s, *val, *ic; int ruim; } Op;
static int opcoesDe(const LmaVista *v, int checar, Op *o) {
  int n = 0;
  if (v->tipo == LMT_ADDON) o[n++] = (Op){ v->nQual > 0 ? O_QUAL : 0, i18n("Qualidade"), NULL, v->nQual > 0 ? qualDe(v) : i18n("Escolhida pelo addon"), v->nQual > 0 ? "aj_chevron-right" : NULL, 0 };
  o[n++] = (Op){ O_SOBE, i18n("Lugar na ordem"), NULL, NULL, NULL, 0 };
  if (checar) o[n++] = (Op){ O_CHECAR, i18n("Verificar agora"), NULL, NULL, "aj_refresh-cw", 0 };
  if (v->tipo == LMT_ADDON) {
    o[n++] = (Op){ O_NOME, i18n("Renomear"), NULL, NULL, "aj_chevron-right", 0 };
    o[n++] = (Op){ O_LINK, i18n("Mudar o link"), i18n("Escondido aqui: pode ter uma chave pessoal"), NULL, "aj_chevron-right", 0 };
  } else if (v->tipo == LMT_SERVIDOR) o[n++] = (Op){ O_LINK, i18n("Nome, endereço e conta"), i18n("A senha fica escondida"), NULL, "aj_chevron-right", 0 };
  else o[n++] = (Op){ O_LINK, i18n("Escolher um pendrive ou uma pasta"), NULL, NULL, "aj_chevron-right", 0 };
  if (v->tipo != LMT_USB) o[n++] = (Op){ O_REMOVE, i18n("Remover"), NULL, NULL, "aj_chevron-right", 1 };
  return n;
}
static float corpoOpcoes(float x, float y, float w) {
  int i = selIdx(), m, l, c = cel(), n, col = look() == L_V1 && !c && w > 700.0f * U ? 2 : 1, noTopo;
  float kh = menor ? aperto : 1.0f, h = (c ? 56.0f : 49.0f) * U * kh, cw = (w - (float)(col - 1) * 48.0f * U) / (float)col, wb, y0;
  const char *b = i18n("Verificar agora"), *av;
  char s[260];
  Op o[8];
  LmaVista *v;
  if (i < 0) return y;
  v = &V[i];
  av = problema(v);
  y += heroi(x, y, w, v->tipo, v->nome, (look() == L_V2 ? (c ? 118.0f : 132.0f) : c ? 150.0f : 166.0f) * U * (menor || av ? 0.62f : 1.0f));
  // Nome, estado, verificar e a chave.
  { TxtEstilo e1 = E(c ? 23.0f : 24.0f, 1), e2 = E(14, 0);
    float ht = altE(e1) + altE(e2) + 4.0f * U, dir = x + w - (c ? 50.0f : 56.0f) * U, y1 = y;
    GfxRect rk = { dir - 8.0f * U, y + ht * 0.5f - 24.0f * U, x + w - dir + 16.0f * U, 48.0f * U };
    wb = botaoW(b, "aj_refresh-cw", 36);
    noTopo = !c && dir - 14.0f * U - wb - x > 170.0f * U;
    if (!medindo) {
      if (emFoco(O_LIGA)) { gfx_cor(rk, ra(rk, 16), 1, 1, 1, 0.12f); gfx_anel(rk, ra(rk, 16), 3.5f, 1, 1, 1, 0.96f); }
      chave(x + w, y + ht * 0.5f, v->ligado, 1.0f);
    }
    if (noTopo) {
      dir -= 18.0f * U + wb;
      if (v->checando) { if (!medindo) giro(dir + wb - 32.0f * U, y + ht * 0.5f - 13.0f * U, 26.0f * U, cAc, 1.0f); }
      else botao(O_CHECAR, 1, dir, y + ht * 0.5f - 18.0f * U, wb, 36, b, "aj_refresh-cw", B_VIDRO);
    }
    item(O_LIGA, rk, 1, 0);
    { Lin li; linDe(i, 0, &li);
      T(e1, v->nome, x, y1, dir - x - 12.0f * U, C1, 1.0f);
      quando(v, s, sizeof s);
      ponto(x + 1.0f, y1 + altE(e1) + 4.0f * U + altE(e2) * 0.5f, 7.0f * U, li.cs, 1.0f);
      T(e2, s, x + 16.0f * U, y1 + altE(e1) + 4.0f * U, dir - x - 28.0f * U, C2, 1.0f); }
    y += ht + 8.0f * U; }
  if (av) {
    TxtEstilo e = E(14, 0);
    int m0 = medindo;
    float ht;
    medindo = 1; ht = P(e, av, 0, 0, w - 60.0f * U, C1, 0, 4); medindo = m0;
    if (!medindo) {
      GfxRect r = { x, y + 4.0f * U, w, ht + 18.0f * U };
      gfx_cor(r, ra(r, 16), 1.0f, 0.76f, 0.48f, 0.14f); gfx_anel(r, ra(r, 16), 1.5f, 1.0f, 0.76f, 0.48f, 0.36f);
      IC("aj_triangle-alert", x + 14.0f * U, r.y + 10.0f * U, 19.0f * U, CAV, 1.0f);
      P(e, av, x + 45.0f * U, r.y + 9.0f * U, w - 60.0f * U, C1, 1.0f, 4);
    }
    y += ht + 26.0f * U;
  }
  n = opcoesDe(v, !noTopo && !v->checando, o);
  l = lugar(i, &m);
  y0 = y;
  { int porCol = (n + col - 1) / col;
    float ymax = y;
    for (int k = 0; k < n; k++) {
      float ox = x + (float)(k / porCol) * (cw + 48.0f * U), oy, hh = o[k].s ? h + 7.0f * U * kh : h;
      int ult = k % porCol == porCol - 1 || k == n - 1;
      if (k % porCol == 0) y = y0;
      oy = y;
      if (o[k].id == O_SOBE) {
        float d = (c ? 44.0f : 36.0f) * U, wt;
        TxtEstilo e = E(15, 0);
        if (l) snprintf(s, sizeof s, i18n("%d de %d"), l, m); else snprintf(s, sizeof s, "%s", i18n("Desligado"));
        wt = largE(e, s);
        y = linhaOp(0, ox, y, cw, hh, o[k].t, NULL, C3, C1, 0, ult, d * 2.0f + wt + 32.0f * U);
        T(e, s, ox + cw - d * 2.0f - 22.0f * U - wt, oy + (hh - altE(e)) * 0.5f, wt + 2.0f, C2, 1.0f);
        { int deitada = look() == L_V1 && !c;
          redondo(O_SOBE, deitada ? "aj_arrow-left" : "aj_arrow-up", ox + cw - d * 2.0f - 10.0f * U, oy + hh * 0.5f, destino(i, -1) < 0);
          redondo(O_DESCE, deitada ? "aj_arrow-right" : "aj_arrow-down", ox + cw - d, oy + hh * 0.5f, destino(i, 1) < 0); }
      } else y = linhaBase(o[k].id, ox, y, cw, hh, o[k].t, o[k].s, o[k].val, o[k].ic, o[k].ruim ? CRUIM : C1, ult);
      if (y > ymax) ymax = y;
    }
    y = ymax; }
  return y;
}
static float corpoYT(float x, float y, float w) {
  TxtEstilo e1 = E(cel() ? 23.0f : 24.0f, 1), e2 = E(14, 0);
  y += heroi(x, y, w, F_YT_, NULL, (look() == L_V2 ? 132.0f : 166.0f) * U * (menor ? 0.62f : 1.0f));
  T(e1, "YouTube Music", x, y, w, C1, 1.0f); y += altE(e1) + 4.0f * U;
  T(e2, i18n("Sempre por último"), x, y, w, C2, 1.0f); y += altE(e2) + 8.0f * U;
  y = linhaBase(O_QUAL, x, y, w, 52.0f * U, i18n("Qualidade do áudio"), NULL, qualYT(), "aj_chevron-right", C1, 0) + 16.0f * U;
  return y + P(E(cel() ? 14.0f : 15.0f, 0), i18n("O YouTube Music toca o que os outros não têm. Ele não sai da lista nem muda de lugar."), x, y, w, C2, 1.0f, 5);
}

// --- a lista na TV ------------------------------------------------------------------------
static void cartaoPainel(float x, float y, float w, float lim) {
  Corpo f = movendo ? corpoMovendo : selItem == I_YT ? (nV ? corpoYT : corpoVazio) : corpoOpcoes;
  float q;
  if (f == corpoOpcoes && selIdx() < 0) return;
  q = medir(f, w - 52.0f * U);
  cartao(f, x, y, w, q + 40.0f * U > lim ? lim : 0.0f, 26, 20, look() == L_V2 ? 22 : 30);
}
static void rolarAte(float a, float h, float vis, float mx) {
  int i = movendo ? movPara : selItem == I_YT ? nV : selItem - I_LINHA;
  if (i >= 0 && (focoMudou || movendo)) { if (a < rolLAlvo) rolLAlvo = a; if (a + h > rolLAlvo + vis) rolLAlvo = a + h - vis; }
  rolLAlvo = anim_clamp(rolLAlvo, 0.0f, mx);
  rolL = fraco() || fabsf(rolLAlvo - rolL) < 0.6f ? rolLAlvo : rolL + (rolLAlvo - rolL) * 0.28f;
}
static void ptSolta(int a, int b) { (void)a; (void)b; if (movendo) moverSoltar(1); }
static int ligadosN(void) { int n = 0; for (int i = 0; i < nV; i++) n += V[i].ligado; return n; }
static void listaTv(void) {
  int v2 = look() == L_V2, num = 0, cabem;
  float x = x0(), w = larg(), wl = w * 0.545f, h = (v2 ? 80.0f : 76.0f) * U, g = (v2 ? 9.0f : 10.0f) * U, y = (v2 ? 150.0f : 126.0f) * U, xr = x, wr = wl, base = LH - (v2 ? 34.0f : 72.0f) * U, fim, vis;
  Lin l;
  if (v2) { xr += 20.0f * U; wr -= 40.0f * U; }
  cabem = (int)((base - y + g) / (h + g)) - 1;
  if (cabem < 1) cabem = 1;
  if (cabem > nV) cabem = nV;
  vis = (float)cabem * (h + g);
  { int i = movendo ? movPara : selItem - I_LINHA;
    if (i < 0 || i >= nV) i = cabem ? nV - 1 : 0;
    rolarAte((float)i * (h + g), h + g, vis, (float)(nV - cabem) * (h + g)); }
  fim = y + vis;
  if (v2) rack((GfxRect){ x - 4.0f * U, y - 14.0f * U, wl + 8.0f * U, vis + h + 28.0f * U });
  if (nV > cabem) { gfx_recorte(x - 12.0f, y - 10.0f, wl + 28.0f, vis + 6.0f); cy0 = y - 8.0f; cy1 = fim; }
  for (int passo = 0; passo < 2; passo++) {           // o que esta sendo movido por cima
    num = 0;
    for (int p = 0; p < nV; p++) {
      int i = naTela(p), sobe = movendo && i == movDe;
      GfxRect r = { xr, y + (float)p * (h + g) - rolL, wr, h };
      if (V[i].ligado) num++;
      if (sobe != passo || r.y + r.h < y - 30.0f || r.y > fim + 30.0f) continue;
      linDe(i, num, &l);
      if (sobe) r.x += 8.0f * U;
      linha(&l, r, sobe, movendo && !sobe ? 0.75f : 1.0f);
    }
  }
  if (!movendo) for (int p = 0; p < nV; p++) item(I_LINHA + p, (GfxRect){ xr, y + (float)p * (h + g) - rolL, wr, h }, 0, 0);
  if (nV > cabem) {
    gfx_sem_recorte();
    { float th = vis - g, k = th * (float)cabem / (float)nV, mx = (float)(nV - cabem) * (h + g);
      gfx_cor((GfxRect){ x + wl + 10.0f, y, 5.0f, th }, 0.5f, 1, 1, 1, 0.10f);
      gfx_cor((GfxRect){ x + wl + 10.0f, y + (th - k) * (mx > 0 ? rolL / mx : 0), 5.0f, k }, 0.5f, 1, 1, 1, 0.45f); }
  }
  cy0 = 0.0f; cy1 = LH;
  linDe(nV, ligadosN() + 1, &l);
  { GfxRect r = { xr, fim, wr, h }; linha(&l, r, 0, movendo ? 0.75f : 1.0f); item(I_YT, r, 0, 0); }
  if (!v2) {
    const char *s = i18n("Uma gravação melhor de uma fonte de cima entra no lugar da do YouTube Music.");
    IC("aj_audio-lines", x, fim + h + 14.0f * U, 17.0f * U, cAc, 1.0f);
    P(E(14, 0), s, x + 27.0f * U, fim + h + 13.0f * U, wl - 27.0f * U, C2, 0.95f, 2);
  }
  { float px = x + wl + 36.0f * U, py = (v2 ? 136.0f : 126.0f) * U; cartaoPainel(px, py, x + w - px, LH - py - 56.0f * U); }
  if (movendo) ponteiro_alvo(0, 0, LW, LH, NULL, ptSolta, 0, 0);   // mouse: o clique solta
}
// V1: as fontes numa linha, da esquerda para a direita.
static void linhaTv1(void) {
  int n = nV + 1, num = 0;
  float x = x0(), w = larg(), passo_ = fminf(fmaxf(w / (float)n, 158.0f * U), 250.0f * U), tot = passo_ * (float)n, d = 64.0f * U, cy = 178.0f * U, ox, mx = fmaxf(0.0f, tot - w);
  TxtEstilo ea = E(13, 1), e1 = E(17, 1), e2 = E(14, 0);
  Lin l;
  { int i = movendo ? movPara : selItem == I_YT ? nV : selItem - I_LINHA; if (i < 0) i = 0; rolarAte((float)i * passo_, passo_, w, mx); }
  ox = x + (mx > 0.0f ? -rolL : (w - tot) * 0.5f);
  if (mx > 0.0f) gfx_recorte(x - 10.0f, 0, w + 20.0f, LH);
  gfx_cor((GfxRect){ ox + passo_ * 0.5f, cy - 1.5f * U, tot - passo_, 3.0f * U }, 0, ac[0], ac[1], ac[2], 0.75f);
  if (!fraco()) gfx_cor((GfxRect){ ox + passo_ * 0.5f, cy - 5.0f * U, tot - passo_, 10.0f * U }, 0.5f, ac[0], ac[1], ac[2], 0.10f);
  for (int p = 0; p < n; p++) {
    int i = p < nV ? naTela(p) : nV, sobe = movendo && i == movDe && p < nV, on = i >= nV || V[i].ligado;
    float cx = ox + ((float)p + 0.5f) * passo_, y = cy + d * 0.5f + 18.0f * U, a = on ? 1.0f : 0.62f, lim = passo_ - 14.0f * U, yc = cy - (sobe ? 9.0f * U : 0.0f);
    char s[80], *q;
    if (on) num++;
    linDe(i, num, &l);
    parada(&l, cx, yc, d, sobe, 1.0f);
    if (i >= nV) snprintf(s, sizeof s, "%s", i18n("Sempre por último")); else if (!on) snprintf(s, sizeof s, "%s", i18n("Desligado"));
    else if (num == 1) snprintf(s, sizeof s, "%s", i18n("Perguntada primeiro")); else snprintf(s, sizeof s, i18n("Número %d"), num);
    TC(ea, s, cx, y + altE(ea) * 0.5f, lim, on ? cAc : COFF, 1.0f); y += altE(ea) + 5.0f * U;
    TC(e1, l.nome, cx, y + altE(e1) * 0.5f, lim, C1, a); y += altE(e1) + 4.0f * U;
    q = strstr(l.sub, " · ");
    if (q) *q = 0;
    if (i >= nV) l.sub[0] = 0;
    if (l.sub[0]) { TC(e2, l.sub, cx, y + altE(e2) * 0.5f, lim, C2, a); y += altE(e2) + 2.0f * U; }
    if (q) TC(e2, l.cs.b == CAMB.b || !l.dir[0] ? q + 4 : l.dir, cx, y + altE(e2) * 0.5f, lim, l.cs.b == CAMB.b ? CAMB : C2, a);
    else if (l.dir[0]) TC(e2, l.dir, cx, y + altE(e2) * 0.5f, lim, C2, a);
    if (!movendo) item(p < nV ? I_LINHA + p : I_YT, (GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0, 0);
  }
  if (mx > 0.0f) gfx_sem_recorte();
  cartaoPainel(x, 372.0f * U, w, LH - 372.0f * U - 54.0f * U);
  if (movendo) ponteiro_alvo(0, 0, LW, LH, NULL, ptSolta, 0, 0);
}

// --- a lista no telefone ---------------------------------------------------------------------
static void listaCel(float y) {
  int lk = look(), col = lk == L_V3 && largo() ? 2 : 1, num = 0, alca, linhas = (nV + col) / col;   // nV + o YouTube Music
  float x = x0(), w = larg(), g = (lk == L_V2 ? 8.0f : 10.0f) * U, h = (lk == L_V2 ? 72.0f : 76.0f) * U, alt, pad = lk == L_V2 ? 14.0f * U : 0.0f, xr = x, wr = w, gx = 14.0f * U, cw;
  TxtEstilo e = E(15, 0), ep = E(14, 0);
  char s[260];
  const char *pe = i18n("Toque em uma para ver as opções. Para mudar a ordem, arraste pelo lado direito."), *pe2 = sincroniza() ? i18n("Esta lista é deste perfil. Os addons sincronizam com a LegaSync; o servidor e o pendrive ficam neste aparelho.") : i18n("Esta lista é deste perfil e fica só neste aparelho.");
  Lin l;
  if (movendo) {
    int viu = 0, prox = -1;
    for (int i = 0; i < nV; i++) { int k = naTela(i); if (k == movDe) viu = 1; else if (viu && prox < 0 && V[k].ligado) prox = k; }
    if (prox >= 0) snprintf(s, sizeof s, i18n("Solte para deixar aqui. Ele vai ser perguntado antes de %s."), V[prox].nome);
    else snprintf(s, sizeof s, "%s", i18n("Solte para deixar aqui. Ele vai ser perguntado logo antes do YouTube Music."));
  } else snprintf(s, sizeof s, "%s", i18n("Perguntadas de cima para baixo. A primeira que tiver a música toca."));
  if (lk != L_V3 && w > 600.0f * U) { x = xr = (LW - 600.0f * U) * 0.5f; w = wr = 600.0f * U; }
  if (lk == L_V2) { xr = x + 11.0f * U; wr = w - 22.0f * U; }
  cw = (wr - (float)(col - 1) * gx) / (float)col;
  alca = col == 1 || cw >= COM_ALCA * U;
  if (!alca) pe = i18n("Toque em uma para ver as opções dela. O lugar na ordem fica lá.");
  alt = 16.0f * U + altE(e) * 1.17f * (col > 1 ? 1.0f : 2.0f) + 16.0f * U + pad;   // o texto ocupa o mesmo sempre
  { float fimL = y + alt + (float)linhas * (h + g) - g + pad, xt = 0.0f;
    medindo = 1;
    if (!nV) xt = altCartao(corpoVazio, w, 18, 18) + 16.0f * U;
    if (lk == L_V2) xt += fminf(w, 330.0f * U) * 0.338f + 20.0f * U;
    rolMax = fmaxf(0.0f, fimL + 14.0f * U + xt + P(ep, i18n("Uma gravação melhor de uma fonte de cima entra no lugar da do YouTube Music."), 0, 0, w - 30.0f * U, C2, 0, 3) + (nV ? 10.0f * U + P(ep, pe, 0, 0, w, C3, 0, 4) : 0.0f) + 6.0f * U + P(ep, pe2, 0, 0, w, C3, 0, 5) + 30.0f * U - LH);
    medindo = 0; }
  if (rolaPara >= 0) {                                // o que acabou de entrar
    float a = y + alt + (float)(rolaPara / col) * (h + g);
    rol = a + h + 24.0f * U > LH ? a + h * 0.5f - (y + LH) * 0.5f : 0.0f;
    rolaPara = -1;
  }
  rol = anim_clamp(rol, 0.0f, rolMax);
  P(e, s, x, y + 16.0f * U - rol, w, C2, 1.0f, 2);
  y += alt - rol;
  listaY0 = y + rol; listaPasso = h + g; listaCols = col; listaX0 = xr; listaLarg = cw + gx;
  if (lk == L_V2) rack((GfxRect){ x, y - pad, w, (float)linhas * (h + g) - g + 2.0f * pad });
  if (lk == L_V1) {
    gfx_cor((GfxRect){ xr + 30.0f * U - 1.5f * U, y + h * 0.5f, 3.0f * U, (float)nV * (h + g) }, 0, ac[0], ac[1], ac[2], 0.70f);
  }
  for (int passo = 0; passo < 2; passo++) {
    num = 0;
    for (int p = 0; p <= nV; p++) {
      int i = p < nV ? naTela(p) : nV, sobe = movendo && p < nV && i == movDe, on = i >= nV || V[i].ligado;
      GfxRect r = { xr + (float)(p % col) * (cw + gx), y + (float)(p / col) * (h + g), cw, h };
      if (on) num++;
      if (!passo && sobe && lk != L_V1) { gfx_cor(r, ra(r, 21), 1, 1, 1, 0.03f); gfx_anel(r, ra(r, 21), 2.0f, 1, 1, 1, 0.30f); }
      if (sobe != passo) continue;
      if ((r.y + r.h < 0 || r.y > LH) && !sobe) continue;
      linDe(i, num, &l);
      if (sobe && movToque) { r.y = movY - r.h * 0.5f; if (col > 1) r.x = anim_clamp(movX - r.w * 0.5f, xr, xr + wr - cw); r.x += 8.0f * U; }
      if (lk == L_V1) {
        float cx = r.x + 30.0f * U, tx = cx + 45.0f * U, yc = r.y + h * 0.5f, dir = r.x + r.w - 32.0f * U, a = on ? 1.0f : 0.62f;
        TxtEstilo e1 = E(17, 1), e2 = E(14, 0);
        float h1 = altE(e1), h2;
        char t[320];
        snprintf(t, sizeof t, "%s%s%s", l.sub, l.dir[0] && on && l.tipo != LMT_ADDON ? " · " : "", l.dir[0] && on && l.tipo != LMT_ADDON ? l.dir : "");
        if (sobe) { GfxRect q = { r.x, r.y, r.w, r.h }; gfx_cor(q, ra(q, 20), 0.07f, 0.12f, 0.21f, 1.0f); gfx_anel(q, ra(q, 20), 1.5f, ac[0], ac[1], ac[2], 0.6f); }
        parada(&l, cx, yc, 48.0f * U, sobe, 1.0f);
        h2 = medir2(e2, t, dir - tx, h - h1 - 6.0f * U);
        T(e1, l.nome, tx, yc - (h1 + h2 + 2.0f * U) * 0.5f, dir - tx, C1, a);
        T2(e2, t, tx, yc - (h1 + h2 + 2.0f * U) * 0.5f + h1 + 2.0f * U, dir - tx, h - h1 - 6.0f * U, l.cs.b == CAMB.b ? CAMB : C2, a);
        IC(i >= nV ? "aj_lock" : "aj_menu", r.x + r.w - 22.0f * U, yc - 9.0f * U, 18.0f * U, C2, 0.7f);
      } else linha(&l, r, sobe, 1.0f);
      if (movendo && !sobe) continue;
      if (!movendo) {
        item(i < nV ? I_LINHA + i : I_YT, (GfxRect){ r.x, r.y, r.w - (i < nV ? (alca ? 48.0f : 78.0f) * U : 0.0f), r.h }, 0, 0);
        if (col > 1 && i < nV) alvo((GfxRect){ r.x + r.w - (alca ? 110.0f : 76.0f) * U, r.y + 8.0f * U, (alca ? 60.0f : 74.0f) * U, r.h - 16.0f * U }, NULL, ptAtiva, 400 + i, 0);
      }
      if (alca && i < nV && alvo((GfxRect){ r.x + r.w - 48.0f * U, r.y + 4.0f, 48.0f * U, r.h - 8.0f }, NULL, ptAlca, i, 0)) ponteiro_alvo_arrastavel();
    }
  }
  y += (float)linhas * (h + g) - g + pad + 14.0f * U;
  if (lk == L_V2) { float wv = fminf(w, 330.0f * U); lmcaminho_vus(x + (w - wv) * 0.5f, y, wv); y += wv * 0.338f + 20.0f * U; }
  if (!nV) { GfxRect r = cartao(corpoVazio, x, y, w, 0, 18, 18, 25); y += r.h + 16.0f * U; }
  IC("aj_audio-lines", x + 2.0f * U, y + 1.0f * U, 17.0f * U, cAc, 1.0f);
  y += P(ep, i18n("Uma gravação melhor de uma fonte de cima entra no lugar da do YouTube Music."), x + 30.0f * U, y, w - 30.0f * U, C2, 1.0f, 3);
  if (nV) { y += 10.0f * U; y += P(ep, pe, x + 2.0f * U, y, w - 4.0f * U, C3, 1.0f, 4); }
  P(ep, pe2, x + 2.0f * U, y + 6.0f * U, w - 4.0f * U, C3, 1.0f, 5);
}
