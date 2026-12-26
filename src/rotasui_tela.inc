// The drawing and the keys of the road maps (rotasui.c).
#define HEX(r, g, b, a) (((unsigned)(r) << 24) | ((unsigned)(g) << 16) | ((unsigned)(b) << 8) | (unsigned)((a) * 255.0f + 0.5f))
static const Cor CEU = { 141, 189, 255 }, TINTA = { 11, 12, 16 };
static float ir(float de, float para) { float d = para - de; return anim_politica_reduzida || fabsf(d) < 1.0f ? para : de + d * 0.24f; }
static Cor cAc(void) { Cor c = cAcT; (void)CEU; return c; }
static void barra(float x, float y, float w, float h, float f) {
  GfxRect r = { x, y, w, h };
  gfx_cor(r, 0.5f, 1, 1, 1, 0.20f);
  r.w = w * anim_clamp(f, 0.0f, 1.0f);
  if (r.w > h) gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 1.0f);
}
static void capa(const char *url, GfxRect r, float px, float a) {
  GLuint t = url[0] ? tex_obter_larg(url, r.w) : 0;
  float k = ra(r, px);
  if (!t) { gfx_cor(r, k, 0.16f, 0.17f, 0.20f, 0.92f * a); return; }
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(r, t, GFX_CARD, 0, 0, 0, k, 0, 0, 0, a);
  gfx_card_forcar_cover_atual = 0.0f; gfx_tex_aspect_atual = 0.0f;
}
static void degrade(GfxRect r, float a0, float a1) {
  static const float PT[2] = { 0.0f, 1.0f };
  const unsigned c[2] = { HEX(5, 7, 11, a0), HEX(5, 7, 11, a1) };
  gfx_degrade(r, 0, 0, 2, PT, c);
}
static float selo(float x, float y, const char *s, const char *ic, int cheio) {
  TxtEstilo e = E(cel() ? 13.0f : 13.5f, 1);
  float h = 26.0f * U, vi = ic ? 19.0f * U : 0.0f, w = larg(e, s) + vi + 22.0f * U;
  GfxRect r = { x, y, w, h };
  Cor c = cheio ? cTinta : C1;
  if (cheio) gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 1.0f); else gfx_cor(r, 0.5f, 0.17f, 0.18f, 0.21f, 0.88f);
  if (ic) IC(ic, x + 10.0f * U, y + 6.5f * U, 13.0f * U, c);
  T(e, s, x + 11.0f * U + vi, y + (h - altE(e)) * 0.5f, w, c);
  return w;
}
static int comecada(const Rota *r) { const RotaParada *p = rota_vis(r, r->atual); return p && (p->pct > 0 || p->vistos > 0); }
static void seloEstado(const Rota *r, float x, float y) {
  if (r->atual < 0) selo(x, y, i18n("Completo"), "aj_check", 1);
  else if (comecada(r)) selo(x, y, i18n("Continuar"), "aj_play", 1);
  else if (r->feitas) selo(x, y, i18n("A seguir"), "aj_arrow-right", 1);
  else selo(x, y, i18n("Começa com"), "aj_flag", 0);
}
// What a map's card says over its picture. `r` in the units in use.
static void cartao(const Rota *r, GfxRect q) {
  const RotaParada *p = cara(r);
  char a[200], n[160], m[60];
  float pad = 16.0f * U, y, x = q.x + pad, w = q.w - 2.0f * pad, tw;
  TxtEstilo e1, e2 = E(13.5f, 1), e3 = E(12.5f, 0);
  degrade((GfxRect){ q.x, q.y + q.h * 0.25f, q.w, q.h * 0.75f }, 0.0f, 0.92f);
  seloEstado(r, q.x + 14.0f * U, q.y + 13.0f * U);
  snprintf(m, sizeof m, i18n("%d de %d"), r->feitas, totalDe(r));
  y = q.y + q.h - 14.0f * U - altE(e3);
  tw = larg(e3, m);
  T(e3, m, q.x + q.w - pad - tw, y, tw + 2.0f, C3);
  barra(x, y + altE(e3) * 0.5f - 2.5f * U, w - tw - 12.0f * U, 5.0f * U, (float)r->feitas / (float)totalDe(r));
  y -= 8.0f * U + altE(e2);
  if (p) {
    char s[120];
    RotaParada z = *p;
    if (z.estado == RP_AGORA && !z.pct && !z.vistos) z.estado = RP_NADA;   // the badge already says "Up next"
    subParada(&z, s, sizeof s);
    nomeParada(p, n, sizeof n);
    tw = T(e2, n, x, y, w, C1);
    snprintf(a, sizeof a, " · %s", s);
    if (s[0] && tw < w - 40.0f * U) T(e3, a, x + tw, y + (altE(e2) - altE(e3)) * 0.5f, w - tw, C2);
  }
  nomeRota(r, n, sizeof n);
  e1 = cabe(21, 14, 1, n, w);
  T(e1, n, x, y - altE(e1) - 2.0f * U, w, C1);
}
void rotasui_cartao(const ColFolder *f, GfxRect r, float alfa) {
  int i = daPasta(f);
  float u = U;
  if (i < 0 || alfa < 0.05f) return;
  cores();
  U = anim_clamp(r.w / 370.0f, 0.75f, 2.4f);
  cartao(rota(i), r);
  U = u;
}
int rotasui_banner(const ColFolder *f, char *meta, size_t nm, char *linha, size_t nl) {
  int i = daPasta(f);
  const Rota *r = rota(i);
  const RotaParada *p, *q = NULL;
  char a[160], b[160], s[120];
  if (!r) return 0;
  p = rota_vis(r, r->atual);
  for (int k = r->atual + 1; p && k < r->nVis && !q; k++) if (rota_vis(r, k)->estado == RP_NADA) q = rota_vis(r, k);
  if (p) { int z = snprintf(meta, nm, i18n("%d filmes e séries"), totalDe(r)); if (z > 0 && (size_t)z < nm) { char c[80]; snprintf(c, sizeof c, i18n("Você está no número %d"), numero(r, p)); snprintf(meta + z, nm - (size_t)z, " · %s", c); } }
  else snprintf(meta, nm, i18n("%d filmes e séries"), totalDe(r));
  if (!p) snprintf(linha, nl, "%s", i18n("Você viu tudo neste roteiro."));
  else {
    int z;
    nomeParada(p, a, sizeof a); subParada(p, s, sizeof s);
    z = snprintf(linha, nl, "%s%s%s", a, s[0] ? " · " : "", s);
    if (q && z > 0 && (size_t)z < nl) { char c[220]; snprintf(c, sizeof c, i18n("Depois vem %s."), nomeParada(q, b, sizeof b)); snprintf(linha + z, nl - (size_t)z, ". %s", c); }
  }
  return 1;
}

static float x0(void) { return cel() ? fmaxf(16.0f * U, (LW - 560.0f * U) * 0.5f) : 56.0f * U; }
static float lar(void) { return LW - 2.0f * x0(); }
static void fundo(const char *arte, float forca) {
  GfxRect t = { 0, 0, LW, LH };
  float g = fmaxf(LW, LH);
  gfx_cor(t, 0, 0.027f, 0.031f, 0.043f, 1.0f);
  if (arte && arte[0]) {
    float h = cel() ? fminf(LH * 0.42f, LW * 0.75f) : LH;
    capa(arte, (GfxRect){ 0, 0, LW, h }, 0, forca);
    degrade((GfxRect){ 0, 0, LW, h * 0.6f }, 0.60f, 0.90f);
    degrade((GfxRect){ 0, h * 0.6f, LW, h * 0.4f + 1.0f }, 0.90f, 1.0f);
    return;
  }
  gfx_luz_canto(t, 0, LW * 0.04f, 0.0f, g * 0.50f, ac[0], ac[1], ac[2], 0.24f);
  gfx_luz_canto(t, 0, LW, LH, g * 0.45f, ac[0] * 0.8f, ac[1] * 0.8f, ac[2] * 0.8f, 0.18f);
}
static void relogio(void) {
  TxtEstilo h = E(19, 1);
  char hm[16];
  time_t a = time(NULL);
  struct tm *l = localtime(&a);
  const ContaPerfil *pf = perfis_item_ativo();
  float av = pf ? 26.0f * U : 0.0f, w;
  GfxRect r;
  if (!l || cel() || !ajustes_relogio_ligado()) return;
  if (ajustes_relogio_12h()) snprintf(hm, sizeof hm, "%d:%02d %s", l->tm_hour % 12 ? l->tm_hour % 12 : 12, l->tm_min, l->tm_hour < 12 ? "AM" : "PM");
  else snprintf(hm, sizeof hm, "%02d:%02d", l->tm_hour, l->tm_min);
  w = larg(h, hm) + 36.0f * U + (pf ? av + 6.0f * U : 0.0f); r = (GfxRect){ LW - 32.0f * U - w, 20.0f * U, w, 42.0f * U };
  gfx_cor(r, 0.5f, 0.04f, 0.043f, 0.06f, 0.7f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.14f);
  T(h, hm, r.x + 18.0f * U, r.y + (r.h - altE(h)) * 0.5f, w, C1);
  if (pf) pessoas_avatar((GfxRect){ r.x + r.w - av - 10.0f * U, r.y + (r.h - av) * 0.5f, av, av }, pf->avatarUrl, pf->nome, 0x4A5568u, E(12, 1), 1.0f);
}
static float setaVoltar(float x, float y) {
  float b = 44.0f * U;
  GfxRect r = { x, y, b, b };
  if (!cel()) return 0.0f;
  gfx_cor(r, 0.5f, 1, 1, 1, 0.09f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.18f);
  IC("aj_chevron-left", x + 11.0f * U, y + 11.0f * U, 22.0f * U, C1);
  item(I_VOLTAR, r);
  return b + 14.0f * U;
}
static float topo(const char *cima, const char *titulo) {
  float x = x0(), y = (cel() ? 20.0f : 24.0f) * U, dx = setaVoltar(x, y), w = lar() - dx - (cel() ? 0.0f : 160.0f * U);
  TxtEstilo c = E(cel() ? 13.5f : 14.0f, 1), t = cabe(cel() ? 23.0f : 28.0f, 15, 1, titulo, w);
  T(c, cima, x + dx, y, w, C3);
  T(t, titulo, x + dx, y + altE(c) + 2.0f * U, w, C1);
  relogio();
  return cel() ? y + fmaxf(44.0f * U, altE(c) + altE(t)) + 14.0f * U : 104.0f * U;
}
static void pe(const char *s) { if (!cel()) { TxtEstilo e = cabe(15, 11, 0, s, lar()); T(e, s, x0(), LH - 40.0f * U, lar(), C3); } }
static void avisoDesenhar(void) {
  TxtEstilo e = E(16, 1);
  float w;
  GfxRect r;
  if (!avisoEm || SDL_GetTicks() - avisoEm > 3500u) { avisoEm = 0; return; }
  w = fminf(larg(e, aviso) + 44.0f * U, LW - 32.0f * U);
  r = (GfxRect){ (LW - w) * 0.5f, LH - 112.0f * U, w, 46.0f * U };
  gfx_cor(r, 0.5f, 0.09f, 0.10f, 0.13f, 0.97f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.22f);
  T(e, aviso, r.x + 22.0f * U, r.y + (r.h - altE(e)) * 0.5f, w - 40.0f * U, C1);
}
static void linhaFundo(int id, GfxRect r) { if (emFoco(id)) gfx_cor(r, ra(r, 13), ac[0], ac[1], ac[2], 0.34f); item(id, r); }
// icon, title, a line under it; `sw` 0/1 = a switch, -1 = none; `v` = a value at the right
static void linha(int id, float x, float y, float w, float h, const char *ic, const char *a, const char *b, const char *v, int sw) {
  GfxRect r = { x, y, w, h };
  float pad = 16.0f * U, tx = x + pad, fim = x + w - pad, lim;
  TxtEstilo e1, e2 = E(cel() ? 13.5f : 13.0f, 0), ev = E(14, 1);
  linhaFundo(id, r);
  if (ic) { IC(ic, tx, y + h * 0.5f - 10.0f * U, 20.0f * U, C1); tx += 34.0f * U; }
  if (sw >= 0) { chave(fim, y + h * 0.5f, sw); fim -= 70.0f * U; }
  if (v && v[0]) { float vw = fminf(larg(ev, v), w * 0.45f); T(ev, v, fim - vw, y + (h - altE(ev)) * 0.5f, vw + 2.0f, C3); fim -= vw + 12.0f * U; }
  lim = fim - tx;
  e1 = cabe(cel() ? 16.5f : 16.0f, 12, 1, a, lim);
  { float h2 = b && b[0] ? altP(e2, b, lim, 2) : 0.0f, y1 = y + (h - altE(e1) - h2) * 0.5f;
    T(e1, a, tx, y1, lim, C1);
    if (h2 > 0.0f) P(e2, b, tx, y1 + altE(e1), lim, C3, 2); }
}
static float rotulo(float x, float y, float w, const char *s) {
  char m[160];
  TxtEstilo e;
  idioma_maiusc(m, sizeof m, s);
  e = cabe(13, 10, 1, m, w);
  T(e, m, x, y, w, C3);
  return altE(e);
}
static void seguir(float y0, float y1) {
  if (cel() && !focarFoco) return;
  for (int i = 0; i < nIt; i++) if (it[i].id == foco && !cel()) {
    GfxRect r = it[i].r;
    if (r.y < y0) rol -= y0 - r.y; else if (r.y + r.h > y1) rol += r.y + r.h - y1;
  }
  if (rol < 0.0f) rol = 0.0f;
}

// --- one map ----------------------------------------------------------------------------
static void bolinha(const RotaParada *p, int num, float cx, float cy) {
  float d = (p->estado == RP_AGORA ? 38.0f : 30.0f) * U;
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  char q[8];
  TxtEstilo e = E(p->estado == RP_AGORA ? 15.0f : 12.5f, 1);
  snprintf(q, sizeof q, "%d", num);
  if (p->estado == RP_VISTO) { gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 1.0f); IC("aj_check", cx - 8.0f * U, cy - 8.0f * U, 16.0f * U, cTinta); return; }
  if (p->estado == RP_AGORA) { GfxRect h = { r.x - 5.0f * U, r.y - 5.0f * U, d + 10.0f * U, d + 10.0f * U }; gfx_cor(h, 0.5f, ac[0], ac[1], ac[2], 0.42f); gfx_cor(r, 0.5f, 0.957f, 0.961f, 0.969f, 1.0f); TC(e, q, cx, cy - altE(e) * 0.5f, d, TINTA); return; }
  gfx_cor(r, 0.5f, 0.11f, 0.13f, 0.17f, 1.0f); gfx_anel(r, 0.5f, 1.8f * U, 1, 1, 1, 0.22f);
  if (p->estado == RP_PULADO) IC("aj_skip-forward", cx - 7.0f * U, cy - 7.0f * U, 14.0f * U, C3);
  else TC(e, q, cx, cy - altE(e) * 0.5f, d, C1);
}
static void capConta(const Rota *r, int cap, char *d, size_t n) {
  int f = 0, t = 0;
  for (int k = 0; k < r->n; k++) { const RotaParada *p = &r->p[k]; if (p->cap != cap || (p->extra && !rotas_extras() && !r->propria) || p->estado == RP_PULADO || p->estado == RP_FUTURO) continue; t++; f += p->estado == RP_VISTO; }
  snprintf(d, n, i18n("%d de %d"), f, t);
}
static int porCapitulo(const Rota *r) { return r->nCap > 0 && (rotas_ordem() == ROTA_HISTORIA || r->propria); }
static void contTxt(const Rota *r, char *d, size_t n) {
  const RotaParada *p = rota_vis(r, r->atual);
  char a[160], q[24] = "";
  if (!p) { snprintf(d, n, "%s", i18n("Roteiro completo")); return; }
  if (p->t > 0 && p->tipo == 's') { char z[20]; snprintf(z, sizeof z, i18n("T%d:E%d"), p->t, p->e); snprintf(q, sizeof q, " · %s", z); }
  if (comecada(r)) snprintf(d, n, "%s %s%s", i18n("Continuar"), nomeParada(p, a, sizeof a), q);
  else snprintf(d, n, "%s %s", i18n("Assistir"), nomeParada(p, a, sizeof a));
}
static float segmento(float x, float y, float h) {
  const char *s[2] = { i18n("Ordem da história"), i18n("Ordem de lançamento") };
  TxtEstilo e = E(cel() ? 14.5f : 13.5f, 1);
  float w[2], tot;
  for (int i = 0; i < 2; i++) w[i] = larg(e, s[i]) + 32.0f * U;
  if (cel()) { float lim = lar() - 60.0f * U, m = w[0] + w[1] + 8.0f * U; if (m > lim) { float k = (lim - 8.0f * U) / (w[0] + w[1]); w[0] *= k; w[1] *= k; } }
  tot = w[0] + w[1] + 8.0f * U;
  gfx_cor((GfxRect){ x, y, tot, h }, 0.5f, 1, 1, 1, 0.09f);
  for (int i = 0; i < 2; i++) {
    GfxRect r = { x + 4.0f * U + (i ? w[0] : 0.0f), y + 4.0f * U, w[i], h - 8.0f * U };
    int on = rotas_ordem() == i, id = i ? I_LANC : I_HIST;
    TxtEstilo ee = cabe(cel() ? 14.5f : 13.5f, 9, 1, s[i], w[i] - 14.0f * U);
    if (on) gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 1.0f);
    TC(ee, s[i], r.x + r.w * 0.5f, r.y + (r.h - altE(ee)) * 0.5f, w[i], on ? cTinta : C1);
    if (emFoco(id)) anel(r, 100.0f);
    item(id, r);
  }
  return tot;
}
static float redondo(int id, float x, float y, float h, const char *ic, int on) {
  GfxRect r = { x, y, h, h };
  if (on) gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 1.0f); else { gfx_cor(r, 0.5f, 1, 1, 1, 0.09f); gfx_vidro_aro(r, 0.5f, 1.4f, 1, 1, 1, 0.18f); }
  IC(ic, x + (h - 19.0f * U) * 0.5f, y + (h - 19.0f * U) * 0.5f, 19.0f * U, on ? cTinta : C1);
  if (emFoco(id)) anel(r, 100.0f);
  item(id, r);
  return h;
}
static void telaMapaTv(const Rota *r, const char *nome) {
  float x = x0(), y = 30.0f * U, passo = 152.0f * U, w = 132.0f * U, cy = 326.0f * U, yc = 360.0f * U, alvo;
  int cap = -1, na = foco >= I_STOP && foco < I_STOP + r->nVis ? foco - I_STOP : r->atual >= 0 ? r->atual : 0;
  char a[220], b[120];
  TxtEstilo e, m = E(14, 1), g = E(14, 0);
  T(E(13, 1), i18n("Roteiros"), x, y, 400.0f * U, C3); y += 20.0f * U;
  e = cabe(42, 22, 1, nome, LW - 2.0f * x - 160.0f * U);
  T(e, nome, x, y, LW - 2.0f * x - 160.0f * U, C1);
  y = 128.0f * U;
  barra(x, y, 300.0f * U, 7.0f * U, (float)r->feitas / (float)totalDe(r));
  snprintf(a, sizeof a, i18n("%d de %d vistos"), r->feitas, totalDe(r));
  { float tw = T(m, a, x + 316.0f * U, y + 3.5f * U - altE(m) * 0.5f, 300.0f * U, C1);
    if (r->faltaMin > 90) { snprintf(b, sizeof b, i18n("faltam cerca de %d h"), (r->faltaMin + 30) / 60); T(g, b, x + 332.0f * U + tw, y + 3.5f * U - altE(g) * 0.5f, 320.0f * U, C3); } }
  y = 172.0f * U;
  { float xx = x, h = 46.0f * U;
    contTxt(r, a, sizeof a);
    if (r->atual >= 0) xx += botao(I_CONT, xx, y, 0, 46, a, "aj_play", 1) + 12.0f * U;
    if (!r->propria) xx += segmento(xx, y, h) + 12.0f * U;
    { const char *s = i18n(rotas_so_faltam() ? "Mostrar o que já vi" : "Esconder o que já vi");
      if (xx + larg(E(19, 1), s) + 130.0f * U < LW - x - 60.0f * U) xx += botao(I_FALTAM, xx, y, 0, 46, s, rotas_so_faltam() ? "aj_eye" : "aj_eye-off", 0) + 12.0f * U;
      else xx += redondo(I_FALTAM, xx, y, h, rotas_so_faltam() ? "aj_eye" : "aj_eye-off", rotas_so_faltam()) + 12.0f * U; }
    redondo(I_MAIS, xx, y, h, r->propria ? "aj_pencil" : "aj_settings", 0); }
  alvo = anim_clamp((float)(na - 3) * passo, 0.0f, fmaxf(0.0f, (float)r->nVis * passo - (LW - 2.0f * x)));
  rolH = rolH < 0.0f ? alvo : ir(rolH, alvo);
  for (int k = 0; k < r->nVis; k++) {
    const RotaParada *p = rota_vis(r, k), *pr = rota_vis(r, k + 1);
    float xx = x + (float)k * passo - rolH, cx = xx + w * 0.5f, ap = p->estado == RP_VISTO || p->estado == RP_PULADO ? 0.45f : 1.0f;
    GfxRect q = { xx, yc, w, w * 1.5f };
    char url[160];
    int novo = porCapitulo(r) && p->cap >= 0 && p->cap != cap;
    if (novo) cap = p->cap;
    if (novo && xx < LW) {   // the title of a chapter waits at the left edge while its stops go by
      int fim = k; float lx, lim; char c[60];
      while (fim + 1 < r->nVis && rota_vis(r, fim + 1)->cap == p->cap) fim++;
      lx = fmaxf(xx, x); lim = x + (float)(fim + 1) * passo - rolH - 16.0f * U - lx;
      if (lim > 60.0f * U && lx < LW) { TxtEstilo t = E(17, 1); float tw = T(t, capTxt(r->cap[p->cap], b, sizeof b), lx, 262.0f * U, lim, C1);
        capConta(r, p->cap, c, sizeof c); if (tw + larg(E(13, 0), c) + 10.0f * U < lim) T(E(13, 0), c, lx + tw + 10.0f * U, 262.0f * U + (altE(t) - altE(E(13, 0))) * 0.5f, 200.0f * U, C3); } }
    if (xx + passo < -passo || xx > LW + passo) continue;
    if (pr || k) {
      GfxRect l = { k ? xx - 10.0f * U : cx, cy - 2.0f * U, (k ? w * 0.5f + 10.0f * U : 0.0f) + (pr ? w * 0.5f + 10.0f * U : 0.0f), 4.0f * U };
      int cheia = p->estado == RP_VISTO || p->estado == RP_PULADO;
      if (cheia) gfx_cor(l, 0, ac[0], ac[1], ac[2], 1.0f);
      else { gfx_cor(l, 0, 1, 1, 1, 0.18f); if (p->estado == RP_AGORA && k) { l.w = w * 0.5f + 10.0f * U; gfx_cor(l, 0, ac[0], ac[1], ac[2], 1.0f); } }
    }
    bolinha(p, numero(r, p), cx, cy);
    poster(p->id, url, sizeof url);
    capa(url, q, 12, ap);
    if (!url[0]) PC(E(14, 1), p->nome, cx, yc + 60.0f * U, w - 16.0f * U, C2);
    if (p->estado == RP_AGORA && (p->pct || p->vistos)) { degrade((GfxRect){ xx, yc + q.h - 34.0f * U, w, 34.0f * U }, 0.0f, 0.8f); barra(xx + 9.0f * U, yc + q.h - 14.0f * U, w - 18.0f * U, 5.0f * U, p->pct && p->tipo == 'm' ? p->pct / 100.0f : ((float)p->vistos + p->pct / 100.0f) / (float)p->total); }
    { TxtEstilo t = E(13.5f, 1), s = E(12.5f, 0);
      T(t, nomeParada(p, a, sizeof a), xx, yc + q.h + 11.0f * U, w, C1);
      T(s, subParada(p, b, sizeof b), xx, yc + q.h + 13.0f * U + altE(t), w, p->estado == RP_AGORA ? cAc() : C3); }
    if (emFoco(I_STOP + k)) anel(q, 12);
    if (xx + w > 0 && xx < LW) item(I_STOP + k, q);
  }
  if (!r->nVis) T(E(17, 0), i18n(r->n ? "Você já viu tudo aqui." : "Este roteiro ainda está vazio."), x, 300.0f * U, lar(), C2);
  pe(i18n("OK abre · Segure OK para opções · Esquerda e direita seguem o caminho · Canal + e - pulam um capítulo"));
}
static void telaMapaCel(const Rota *r, const char *nome) {
  float x = x0(), w = lar(), y = 20.0f * U - rol, h = 84.0f * U, lx = x + 18.0f * U;
  char a[220], b[120];
  int cap = -1;
  gfx_recorte(0, 0, LW, LH);
  setaVoltar(x, y);
  redondo(I_MAIS, x + w - 44.0f * U, y, 44.0f * U, r->propria ? "aj_pencil" : "aj_settings", 0);
  y += 62.0f * U;
  { TxtEstilo e = cabe(30, 19, 1, nome, w); T(e, nome, x, y, w, C1); y += altE(e) + 12.0f * U; }
  { TxtEstilo e = E(13.5f, 1); float tw; snprintf(a, sizeof a, i18n("%d de %d"), r->feitas, totalDe(r)); tw = larg(e, a); barra(x, y + altE(e) * 0.5f - 3.0f * U, w - tw - 14.0f * U, 6.0f * U, (float)r->feitas / (float)totalDe(r)); T(e, a, x + w - tw, y, tw + 2.0f, C1); y += altE(e) + 16.0f * U; }
  if (r->atual >= 0) { contTxt(r, a, sizeof a); botao(I_CONT, x, y, w, 50, a, "aj_play", 1); y += 64.0f * U; }
  if (!r->propria) segmento(x, y, 44.0f * U);
  redondo(I_FALTAM, x + w - 44.0f * U, y, 44.0f * U, rotas_so_faltam() ? "aj_eye" : "aj_eye-off", rotas_so_faltam());
  y += 62.0f * U;
  for (int k = 0; k < r->nVis; k++) {
    const RotaParada *p = rota_vis(r, k);
    float ap = p->estado == RP_VISTO || p->estado == RP_PULADO ? 0.45f : 1.0f, ih = h - 14.0f * U, tx, lim, y1;
    GfxRect q;
    char url[160];
    if (porCapitulo(r) && p->cap >= 0 && p->cap != cap) {
      TxtEstilo t = E(17, 1), g = E(13.5f, 0);
      cap = p->cap;
      if (k) y += 8.0f * U;
      if (y > -60.0f * U && y < LH) { capConta(r, cap, a, sizeof a); { float tw = larg(g, a); T(g, a, x + w - tw, y + (altE(t) - altE(g)) * 0.5f, tw + 2.0f, C3); T(t, capTxt(r->cap[cap], b, sizeof b), x, y, w - tw - 12.0f * U, C1); } }
      y += altE(t) + 12.0f * U;
    }
    if (y > LH || y + h < 0) { y += h; continue; }
    { GfxRect l = { lx - 2.0f * U, y, 4.0f * U, h }; if (ap < 1.0f) gfx_cor(l, 0, ac[0], ac[1], ac[2], 1.0f); else gfx_cor(l, 0, 1, 1, 1, 0.18f); }
    if (p->estado == RP_AGORA) { GfxRect g = { x + 48.0f * U, y + 2.0f * U, w - 48.0f * U, h - 4.0f * U }; sub(g, 16); IC("aj_play", g.x + g.w - 32.0f * U, y + h * 0.5f - 10.0f * U, 20.0f * U, C1); }
    bolinha(p, numero(r, p), lx, y + h * 0.5f);
    q = (GfxRect){ x + 58.0f * U, y + 7.0f * U, ih / 1.5f, ih };
    poster(p->id, url, sizeof url); capa(url, q, 8, ap);
    tx = q.x + q.w + 14.0f * U; lim = x + w - tx - (p->estado == RP_AGORA ? 44.0f : 6.0f) * U;
    { TxtEstilo t = cabe(16, 13, 1, nomeParada(p, a, sizeof a), lim), s = E(13.5f, 0);
      int bar = p->estado == RP_AGORA && (p->pct || p->vistos);
      y1 = y + (h - altE(t) - altE(s) - (bar ? 12.0f * U : 0.0f)) * 0.5f;
      T(t, a, tx, y1, lim, C1); T(s, subParada(p, b, sizeof b), tx, y1 + altE(t), lim, p->estado == RP_AGORA ? cAc() : C3);
      if (bar) barra(tx, y1 + altE(t) + altE(s) + 7.0f * U, lim, 4.0f * U, p->pct && p->tipo == 'm' ? p->pct / 100.0f : ((float)p->vistos + p->pct / 100.0f) / (float)p->total); }
    item(I_STOP + k, (GfxRect){ x, y, w, h });
    y += h;
  }
  if (!r->nVis) { T(E(16, 0), i18n(r->n ? "Você já viu tudo aqui." : "Este roteiro ainda está vazio."), x, y, w, C2); y += 40.0f * U; }
  rolMax = fmaxf(0.0f, y + rol + 40.0f * U - LH);
  gfx_sem_recorte();
}
static void telaMapa(void) {
  const Rota *r = rota(sel);
  const RotaParada *p;
  char art[160] = "", n[160];
  if (!r) { rotasui_fechar(); return; }
  p = cara(r); if (p) fundoDe(p->id, art, sizeof art);
  fundo(art, 1.0f);
  nomeRota(r, n, sizeof n);
  if (cel()) telaMapaCel(r, n); else { telaMapaTv(r, n); relogio(); }
}

// --- the card of a stop -------------------------------------------------------------------
static void escurecer(float a) { gfx_cor((GfxRect){ 0, 0, LW, LH }, 0, 0.02f, 0.027f, 0.043f, a); nIt = 0; ponteiro_camada(); ponteiro_alvo(0, 0, LW, LH, NULL, ptAtiva, I_VOLTAR, fase); }
static GfxRect folha(float w, float h) {
  GfxRect r = cel() ? (GfxRect){ x0() - 16.0f * U, fmaxf(0.0f, LH - h), LW - 2.0f * x0() + 32.0f * U, h } : (GfxRect){ (LW - w) * 0.5f, fmaxf(12.0f * U, (LH - h) * 0.5f), w, h };
  ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  gfx_cor(r, ra(r, 26), 0.082f, 0.094f, 0.122f, 1.0f); gfx_vidro_aro(r, ra(r, 26), 1.5f, 1, 1, 1, 0.16f);
  return r;
}
static void telaParada(void) {
  const Rota *r = rota(sel);
  const RotaParada *p = r && parada >= 0 && parada < r->n ? &r->p[parada] : NULL;
  int c = cel();
  float pad = (c ? 20.0f : 26.0f) * U, w = c ? lar() + 32.0f * U : 780.0f * U, pw = (c ? 100.0f : 176.0f) * U, tw = w - 2.0f * pad - pw - (c ? 16.0f : 26.0f) * U, h1, hr = (c ? 56.0f : 50.0f) * U, y, tx, h;
  char nome[140], meta[200], q[80], m[60], pq[700], chaveS[52], url[160];
  const char *sin = "";
  TxtEstilo e1, e2 = E(14, 1), e3 = E(c ? 14.0f : 15.0f, 0), e4 = E(13.5f, 0);
  int k = p ? cat_indice_por_imdb(p->id) : -1, visto = p && p->estado == RP_VISTO, pul = p && rota_pulada(sel, p);
  if (!p) { fase = F_MAPA; return; }
  telaMapa();
  escurecer(0.62f);
  nomeParada(p, nome, sizeof nome);
  snprintf(chaveS, sizeof chaveS, "%c|%s", p->tipo, p->id);
  if (!strcmp(sinId, chaveS)) sin = sinTxt;
  else if (k >= 0 && cat_item(k)->sinopse[0]) sin = cat_item(k)->sinopse;
  porque(sel, p, pq, sizeof pq);
  meta[0] = 0;
  if (p->rel) snprintf(meta, sizeof meta, "%d", p->rel / 10000);
  { size_t z = strlen(meta);
    if (p->tipo == 's' && p->total > 1) { snprintf(q, sizeof q, i18n("%d episódios"), p->total); snprintf(meta + z, sizeof meta - z, "%s%s", z ? " · " : "", q); }
    else if (p->min) snprintf(meta + z, sizeof meta - z, "%s%s", z ? " · " : "", minTxt(p->min, m, sizeof m));
    z = strlen(meta);
    if (p->cap >= 0 && p->cap < r->nCap) snprintf(meta + z, sizeof meta - z, " · %s", capTxt(r->cap[p->cap], q, sizeof q)); }
  e1 = cabe(c ? 23.0f : 32.0f, 16, 1, nome, tw);
  { float hs = sin[0] ? altP(e3, sin, tw, c ? 3 : 4) + 14.0f * U : 0.0f, hp = altP(e4, pq, tw - 30.0f * U, 5) + 44.0f * U;
    h1 = fmaxf(pw * 1.5f, 40.0f * U + altE(e1) + altE(e2) + 22.0f * U + hs + (c ? 0.0f : hp));
    if (c) h1 += hp + 14.0f * U;
    h = pad * 2.0f + h1 + 14.0f * U + hr * 3.0f + 60.0f * U + (c ? 14.0f * U : 0.0f);
    if (!c && h > LH - 24.0f * U) { hr = fmaxf(38.0f * U, hr - (h - LH + 24.0f * U) / 4.0f); h = LH - 24.0f * U; }
    { GfxRect f = folha(w, h);
      float x = f.x + pad;
      gfx_recorte(f.x, f.y, f.w, f.h);
      y = f.y + pad; tx = x + pw + (c ? 16.0f : 26.0f) * U;
      poster(p->id, url, sizeof url); capa(url, (GfxRect){ x, y, pw, pw * 1.5f }, 14, 1.0f);
      { float sx = tx;
        if (p->estado == RP_AGORA) sx += selo(sx, y, i18n(p->pct || p->vistos ? "Continuar" : "A seguir"), p->pct || p->vistos ? "aj_play" : "aj_arrow-right", 1) + 8.0f * U;
        else if (visto) sx += selo(sx, y, i18n("Assistido"), "aj_check", 1) + 8.0f * U;
        else if (pul) sx += selo(sx, y, i18n("Pulado"), "aj_skip-forward", 0) + 8.0f * U;
        snprintf(q, sizeof q, i18n("Número %d de %d"), numero(r, p), r->n > totalDe(r) ? (int)fmaxf((float)totalDe(r), (float)numero(r, p)) : r->n);
        if (sx + larg(E(13.5f, 1), q) + 24.0f * U < f.x + f.w - 8.0f * U) selo(sx, y, q, NULL, 0); }
      { float yy = y + 40.0f * U;
        T(e1, nome, tx, yy, tw, C1); yy += altE(e1) + 6.0f * U;
        T(e2, meta, tx, yy, tw, C3); yy += altE(e2) + 12.0f * U;
        if (sin[0]) yy += P(e3, sin, tx, yy, tw, C2, c ? 3 : 4) + 14.0f * U;
        { GfxRect b = { c ? x : tx, c ? fmaxf(yy, y + pw * 1.5f + 14.0f * U) : yy, c ? w - 2.0f * pad : tw, hp };
          b.h = altP(e4, pq, b.w - 30.0f * U, 5) + 44.0f * U;
          gfx_cor(b, ra(b, 14), 1, 1, 1, 0.06f);
          IC("aj_map", b.x + 15.0f * U, b.y + 12.0f * U, 16.0f * U, C1);
          T(E(13.5f, 1), i18n("Por que está aqui"), b.x + 39.0f * U, b.y + 11.0f * U, b.w - 50.0f * U, C1);
          P(e4, pq, b.x + 15.0f * U, b.y + 33.0f * U, b.w - 30.0f * U, C3, 5); } }
      y = f.y + f.h - pad + (c ? 0.0f : 6.0f * U) - hr * 3.0f - 58.0f * U;
      x -= 8.0f * U; w = f.w - 2.0f * pad + 16.0f * U;
      if (p->tipo == 's' && p->t > 0 && (p->vistos || p->pct)) { snprintf(q, sizeof q, i18n("T%d:E%d"), p->t, p->e); linha(I_TOCA, x, y, w, hr, "aj_play", i18n("Continuar"), NULL, q, -1); }
      else linha(I_TOCA, x, y, w, hr, "aj_play", i18n("Reproduzir"), NULL, NULL, -1);
      y += hr;
      linha(I_PAGINA, x, y, w, hr, "aj_info", i18n("Abrir a página do título"), NULL, NULL, -1); y += hr;
      linha(I_VISTO, x, y, w, hr, visto ? "aj_eye-off" : "aj_check", i18n(visto ? "Desmarcar como visto" : "Marcar como visto"), NULL, NULL, -1); y += hr;
      linha(I_PULA, x, y, w, 58.0f * U, pul ? "aj_undo-2" : "aj_skip-forward", i18n(pul ? "Trazer de volta" : "Pular neste roteiro"), i18n(pul ? "Volta a contar neste roteiro." : "O caminho segue sem ele. Dá para trazer de volta aqui."), NULL, -1);
      gfx_sem_recorte(); } }
}

// --- choosing the maps -------------------------------------------------------------------
static const struct { const char *k, *n; } CAT[] = { { "own", "Seus roteiros" }, { "marvel", "Marvel" }, { "scifi", "Espaço e ficção científica" }, { "fantasy", "Fantasia" }, { "action", "Ação e aventura" }, { "horror", "Terror" } };
static float listaRotas(float x, float y, float w, float h) {
  float y0 = y;
  char n[160], q[40];
  for (size_t c = 0; c < sizeof CAT / sizeof *CAT; c++) {
    int tem = 0;
    for (int i = 0; i < rotas_n(); i++) {
      const Rota *r = rota(i);
      if (strcmp(r->cat, CAT[c].k)) continue;
      if (!tem++) { y += 14.0f * U; y += rotulo(x + 16.0f * U, y, w - 32.0f * U, i18n(CAT[c].n)) + 7.0f * U; }
      snprintf(q, sizeof q, i18n(r->n == 1 ? "%d título" : "%d títulos"), r->contam > 0 ? r->contam : r->n);
      if (y < LH && y + h > 0) linha(I_ROTA + i, x, y, w, h, NULL, nomeRota(r, n, sizeof n), NULL, q, r->na);
      else item(I_ROTA + i, (GfxRect){ x, y, w, h });
      y += h;
    }
  }
  return y - y0;
}
static void telaEscolha(void) {
  int c = cel();
  float x = x0() - (c ? 0.0f : 8.0f * U), y0, fim = c ? LH : LH - 50.0f * U, w = c ? lar() : 640.0f * U, h = (c ? 56.0f : 50.0f) * U, y, xx, ww, hl = 62.0f * U;
  const char *ord = i18n(rotas_ordem() ? "Ordem de lançamento" : "Ordem da história");
  fundo(NULL, 0);
  y0 = topo(i18n("Ajustes › Tela inicial"), i18n("Roteiros"));
  if (!c && foco >= I_ROTA && foco < I_ROTA + rotas_n()) sel = foco - I_ROTA;
  if (sel >= rotas_n()) sel = 0;
  xx = c ? x : x + 664.0f * U; ww = c ? w : LW - xx - 40.0f * U;
#define LINHAS(YY) do { \
    linha(I_CASA, xx + 10.0f * U, (YY), ww - 20.0f * U, hl, NULL, i18n("Roteiros na tela inicial"), i18n("Só neste perfil"), NULL, rotas_home()); \
    linha(I_ORDEM, xx + 10.0f * U, (YY) + hl, ww - 20.0f * U, hl, NULL, i18n("Ordem"), i18n("Ordem da história ou de lançamento"), ord, -1); \
    linha(I_EXTRA, xx + 10.0f * U, (YY) + 2 * hl, ww - 20.0f * U, hl, NULL, i18n("Curtas e especiais"), i18n("Especiais de fim de ano e filmes curtos"), NULL, rotas_extras()); \
    linha(I_FUTURO, xx + 10.0f * U, (YY) + 3 * hl, ww - 20.0f * U, hl, NULL, i18n("Esconder o que ainda não estreou"), i18n("Desligado, mostra a data de estreia"), NULL, rotas_esconde_futuro()); \
    linha(I_NOVA, xx + 10.0f * U, (YY) + 4 * hl, ww - 20.0f * U, hl - 8.0f * U, "aj_plus", i18n("Faça o seu"), NULL, NULL, -1); } while (0)
  gfx_recorte(0, y0 - 6.0f, c ? LW : x + w + 10.0f * U, fim - y0 + 6.0f); cy0 = y0 - 6.0f; cy1 = fim;
  y = y0 - rol;
  if (c) { painel((GfxRect){ x, y, w, 5 * hl + 8.0f * U }, 24); LINHAS(y + 8.0f * U); y += 5 * hl + 24.0f * U; }
  { float n = 0.0f, hp;
    int cs = 0;
    for (size_t k = 0; k < sizeof CAT / sizeof *CAT; k++) for (int i = 0; i < rotas_n(); i++) if (!strcmp(rota(i)->cat, CAT[k].k)) { cs++; break; }
    n = (float)rotas_n() * h + (float)cs * (21.0f * U + altE(E(13, 1))) + 24.0f * U;
    hp = c ? n : fminf(n, fim - y0);
    painel((GfxRect){ x, c ? y : y0, w, hp }, 24);
    listaRotas(x + 10.0f * U, y + 4.0f * U, w - 20.0f * U, h);
    rolMax = fmaxf(0.0f, y + rol + n + 10.0f * U - fim); }
  gfx_sem_recorte(); cy0 = 0; cy1 = LH;
  if (foco >= I_ROTA) seguir(y0 + 34.0f * U, fim - 14.0f * U);
  if (!c) {
    const Rota *r = rota(sel);
    float yp = y0 + 5 * hl + 28.0f * U;
    painel((GfxRect){ xx, y0, ww, 5 * hl + 8.0f * U }, 24); LINHAS(y0 + 8.0f * U);
    if (r && fim - yp > 100.0f * U) {
      GfxRect q = { xx, yp, ww, fim - yp };
      const RotaParada *p = cara(r);
      char url[160] = "";
      painel(q, 24);
      q = (GfxRect){ xx + 14.0f * U, yp + 14.0f * U, ww - 28.0f * U, fim - yp - 28.0f * U };
      if (p) fundoDe(p->id, url, sizeof url);
      capa(url, q, 18, 1.0f); cartao(r, q);
    }
  }
#undef LINHAS
  pe(i18n("OK liga e desliga · Segure OK para abrir o roteiro · Voltar sai"));
}

// --- making one's own -----------------------------------------------------------------------
static void telaEdita(void) {
  const Rota *r = rota(sel);
  int c = cel();
  float x = x0() - (c ? 0.0f : 8.0f * U), y0, fim = c ? LH : LH - 50.0f * U, w = c ? lar() : 640.0f * U, h = 78.0f * U, y, xx, ww, hl = (c ? 64.0f : 60.0f) * U;
  char q[160], url[160];
  if (!r || !r->propria) { irPara(F_ESCOLHA, I_CASA); return; }
  fundo(NULL, 0);
  y0 = topo(i18n("Roteiros › Seus roteiros"), r->nome);
  y = y0 - rol;
  gfx_recorte(0, y0 - 6.0f, c ? LW : x + w + 10.0f * U, fim - y0 + 6.0f); cy0 = y0 - 6.0f; cy1 = fim;
  { float n = (float)r->n * h + 72.0f * U, hp = c ? n : fminf(n, fim - y0);
    painel((GfxRect){ x, c ? y : y0, w, hp }, 24);
    for (int k = 0; k < r->n; k++) {
      const RotaParada *p = &r->p[k];
      GfxRect l = { x + 10.0f * U, y + 8.0f * U + (float)k * h, w - 20.0f * U, h };
      float tx = l.x + 102.0f * U, lim = l.w - 102.0f * U - 50.0f * U;
      TxtEstilo e1, e2 = E(13, 0);
      if (l.y > LH || l.y + h < 0) { item(I_STOP + k, l); continue; }
      linhaFundo(I_STOP + k, l);
      if (pega == k) gfx_vidro_aro(l, ra(l, 13), 2.0f, ac[0], ac[1], ac[2], 1.0f);
      snprintf(q, sizeof q, "%d", k + 1);
      TC(E(15, 1), q, l.x + 22.0f * U, l.y + (h - altE(E(15, 1))) * 0.5f, 40.0f * U, C1);
      poster(p->id, url, sizeof url); capa(url, (GfxRect){ l.x + 46.0f * U, l.y + 8.0f * U, 42.0f * U, 62.0f * U }, 7, 1.0f);
      nomeParada(p, q, sizeof q); e1 = cabe(16, 12, 1, q, lim);
      T(e1, q, tx, l.y + (h - altE(e1) - altE(e2)) * 0.5f, lim, C1);
      if (p->rel) { char a[12]; snprintf(a, sizeof a, "%d", p->rel / 10000); T(e2, a, tx, l.y + (h - altE(e1) - altE(e2)) * 0.5f + altE(e1), lim, C3); }
      IC(pega == k ? "aj_move-vertical" : "aj_menu", l.x + l.w - 34.0f * U, l.y + h * 0.5f - 9.0f * U, 18.0f * U, pega == k ? C1 : C3);
    }
    linha(I_POR, x + 10.0f * U, y + 8.0f * U + (float)r->n * h, w - 20.0f * U, 56.0f * U, "aj_plus", i18n("Adicionar um filme ou série"), NULL, NULL, -1);
    y += n + 16.0f * U; }
  if (c) { xx = x; ww = w; } else { rolMax = fmaxf(0.0f, y + rol - fim); gfx_sem_recorte(); cy0 = 0; cy1 = LH; if (foco >= I_STOP || foco == I_POR) seguir(y0 + 8.0f * U, fim - 12.0f * U); xx = x + 664.0f * U; ww = LW - xx - 40.0f * U; y = y0; }
  { float hp = 7 * hl + 44.0f * U;
    painel((GfxRect){ xx, y, ww, hp }, 24);
    rotulo(xx + 28.0f * U, y + 16.0f * U, ww - 40.0f * U, i18n("Começar de"));
    y += 38.0f * U; xx += 10.0f * U; ww -= 20.0f * U;
    linha(I_SAGA, xx, y, ww, hl, "aj_layers", i18n("Uma coleção de filmes"), i18n("Todos os filmes de uma saga, por data"), NULL, -1); y += hl;
    linha(I_TRAKT, xx, y, ww, hl, "aj_list-video", i18n("Uma lista do Trakt"), i18n("A ordem da lista fica"), NULL, -1); y += hl;
    linha(I_MDB, xx, y, ww, hl, "aj_list-video", i18n("Uma lista do MDBList"), i18n("A ordem da lista fica"), NULL, -1); y += hl;
    linha(I_NUVIO, xx, y, ww, hl, "aj_bookmark", i18n("Uma coleção da sua conta"), i18n("As pastas que já aparecem na tela inicial"), NULL, -1); y += hl;
    linha(I_COPIA, xx, y, ww, hl, "aj_map", i18n("Uma cópia de um pronto"), i18n("Depois mova, junte ou tire títulos"), NULL, -1); y += hl;
    linha(I_NOME, xx, y, ww, hl, "aj_pencil", i18n("Mudar o nome"), NULL, NULL, -1); y += hl;
    linha(I_APAGA, xx, y, ww, hl, "aj_trash-2", i18n(apagar ? "Aperte de novo para apagar" : "Apagar este roteiro"), NULL, NULL, -1); y += hl + 26.0f * U; }
  if (c) { rolMax = fmaxf(0.0f, y + rol - fim); gfx_sem_recorte(); cy0 = 0; cy1 = LH; }
  pe(i18n(pega >= 0 ? "Para cima ou para baixo move · OK solta" : "OK: opções · Segure OK para mover · Seus roteiros seguem o seu perfil nos outros aparelhos"));
}
static void telaLinha(void) {   // one title of the person's own map
  const Rota *r = rota(sel);
  const RotaParada *p = r && parada >= 0 && parada < r->n ? &r->p[parada] : NULL;
  float hr = 56.0f * U, pad = 22.0f * U, h = pad * 2.0f + 40.0f * U + 4.0f * hr;
  char n[140];
  if (!p) { fase = F_EDITA; return; }
  telaEdita();
  escurecer(0.62f);
  { GfxRect f = folha(560.0f * U, h);
    float y = f.y + pad, x = f.x + pad - 8.0f * U, w = f.w - 2.0f * pad + 16.0f * U;
    nomeParada(p, n, sizeof n);
    T(cabe(22, 14, 1, n, w - 16.0f * U), n, x + 8.0f * U, y, w - 16.0f * U, C1); y += 40.0f * U;
    linha(I_SOBE, x, y, w, hr, "aj_arrow-up", i18n("Mover para cima"), NULL, NULL, -1); y += hr;
    linha(I_DESCE, x, y, w, hr, "aj_arrow-down", i18n("Mover para baixo"), NULL, NULL, -1); y += hr;
    linha(I_PAGINA, x, y, w, hr, "aj_info", i18n("Abrir a página do título"), NULL, NULL, -1); y += hr;
    linha(I_TIRA, x, y, w, hr, "aj_trash-2", i18n("Tirar deste roteiro"), NULL, NULL, -1); }
}
static int prontas(int k) { for (int i = 0; i < rotas_n(); i++) if (!rota(i)->propria && !k--) return i; return -1; }
static int nOpc(void) { int n = 0; if (lista == L_FONTE) return lst_carregando() ? 0 : lst_n(); if (lista == L_PRONTAS) { while (prontas(n) >= 0) n++; return n; } return nAch; }
static void telaLista(void) {
  static const char *const TIT[] = { "", "Adicionar um filme ou série", "Uma coleção de filmes", "Escolha a lista", "Uma cópia de um pronto" };
  float x = x0() - (cel() ? 0.0f : 8.0f * U), y0, fim = cel() ? LH : LH - 50.0f * U, w = cel() ? lar() : 760.0f * U, h = 66.0f * U, y;
  int n = nOpc(), indo = espera == J_TITULOS || espera == J_SAGAS || espera == J_PARTES || lendoItens || (lista == L_FONTE && lst_carregando());
  char q[200], url[160];
  fundo(NULL, 0);
  y0 = topo(rota(sel) ? rota(sel)->nome : "", i18n(TIT[lista]));
  if (n > 90) n = 90;
  if (indo || !n) {
    const char *s = i18n(indo ? "Procurando…" : "Nada encontrado.");
    painel((GfxRect){ x, y0, w, 90.0f * U }, 24);
    if (!indo && lista == L_FONTE && lst_aviso()[0]) s = i18n(lst_aviso());
    if (!indo && lista == L_SAGAS && !(desc_chave_tmdb() && desc_chave_tmdb()[0])) s = i18n("Precisa do TMDB ligado em Ajustes.");
    P(E(17, 0), s, x + 26.0f * U, y0 + 30.0f * U, w - 52.0f * U, C2, 2);
    pe(i18n("Voltar"));
    return;
  }
  y = y0 - rol;
  gfx_recorte(0, y0 - 6.0f, LW, fim - y0 + 6.0f); cy0 = y0 - 6.0f; cy1 = fim;
  painel((GfxRect){ x, cel() ? y : y0, w, cel() ? (float)n * h + 16.0f * U : fminf((float)n * h + 16.0f * U, fim - y0) }, 24);
  for (int k = 0; k < n; k++) {
    GfxRect l = { x + 10.0f * U, y + 8.0f * U + (float)k * h, w - 20.0f * U, h };
    if (l.y > LH || l.y + h < 0) { item(I_OPC + k, l); continue; }
    if (lista == L_TITULOS) {
      const Achado *a = &achados[k];
      linhaFundo(I_OPC + k, l);
      poster(a->id, url, sizeof url); capa(url, (GfxRect){ l.x + 14.0f * U, l.y + 6.0f * U, 36.0f * U, 54.0f * U }, 6, 1.0f);
      T(cabe(16, 12, 1, a->nome, l.w - 84.0f * U), a->nome, l.x + 66.0f * U, l.y + 12.0f * U, l.w - 84.0f * U, C1);
      if (a->rel) snprintf(q, sizeof q, "%s · %d", i18n(a->tipo == 's' ? "Série" : "Filme"), a->rel / 10000); else snprintf(q, sizeof q, "%s", i18n(a->tipo == 's' ? "Série" : "Filme"));
      T(E(13, 0), q, l.x + 66.0f * U, l.y + 14.0f * U + altE(E(16, 1)), l.w - 84.0f * U, C3);
    } else if (lista == L_SAGAS) linha(I_OPC + k, l.x, l.y, l.w, h, "aj_layers", achados[k].nome, NULL, NULL, -1);
    else if (lista == L_PRONTAS) linha(I_OPC + k, l.x, l.y, l.w, h, "aj_map", nomeRota(rota(prontas(k)), q, sizeof q), NULL, NULL, -1);
    else { const LstLista *a = lst_lista(k); if (a) linha(I_OPC + k, l.x, l.y, l.w, h, "aj_list-video", a->titulo, a->autor, NULL, -1); }
  }
  rolMax = fmaxf(0.0f, y + rol + (float)n * h + 30.0f * U - fim);
  gfx_sem_recorte(); cy0 = 0; cy1 = LH;
  seguir(y0 + 8.0f * U, fim - 10.0f * U);
  pe(i18n("OK escolhe · Voltar"));
}

// --- the end of a film -------------------------------------------------------------------------
static struct { int mapa, agora, depois, seg; Uint32 desde; char id[60]; } fim_;
static char fimFeito[60];
int rotasui_fim_aberto(void) { return fase == F_FIM; }
void rotasui_fim_fechar(void) { if (fase == F_FIM) fase = F_FECHADO; }
int rotasui_fim_oferecer(const char *id, const char *tipo, int t, int e, int segundos) {
  char k[60];
  int m, a, d;
  const RotaParada *p;
  if (fase != F_FECHADO || perfil_infantil_ativo()) return 0;
  snprintf(k, sizeof k, "%.40s:%d:%d", id, t, e);
  if (!strcmp(k, fimFeito)) return 0;
  snprintf(fimFeito, sizeof fimFeito, "%s", k);
  for (int i = 0; i < rotas_n(); i++) if (rota(i)->na) recalcular(i);
  if (!rotas_seguinte(id, !strcmp(tipo, "series") ? 's' : 'm', t, &m, &a, &d)) return 0;
  p = rota_vis(rota(m), a);
  if (p->tipo == 's') {      // only after the last episode of the stop
    int ut = 0;
    for (int q = 1; q <= ROTA_TEMPS; q++) if (p->ep[q] && (!p->temp || p->temp == q)) ut = q;
    if (!ut || t != ut || e < p->ep[ut]) return 0;
  }
  fim_.mapa = m; fim_.agora = a; fim_.depois = d; fim_.seg = segundos; fim_.desde = SDL_GetTicks();
  fase = F_FIM; foco = I_FTOCA; okEm = 0;
  return 1;
}
static void telaFim(void) {
  const Rota *r = rota(fim_.mapa);
  const RotaParada *a = rota_vis(r, fim_.agora), *p = rota_vis(r, fim_.depois);
  int c = cel(), falta = fim_.seg - (int)((SDL_GetTicks() - fim_.desde) / 1000u);
  float w = c ? lar() + 32.0f * U : 500.0f * U, pad = (c ? 20.0f : 26.0f) * U, h, y, x;
  char q[220], n[160], s[80], b[120], url[160];
  TxtEstilo e = E(14, 1), t, g = E(13.5f, 0);
  GfxRect f;
  if (!a || !p) { fase = F_FECHADO; return; }
  if (fim_.seg > 0 && falta <= 0) { tocar(p, 0); fase = F_FECHADO; return; }
  h = pad * 2.0f + altE(e) + 18.0f * U + 192.0f * U + 62.0f * U + 48.0f * U;
  f = c ? (GfxRect){ x0() - 16.0f * U, LH - h - 10.0f * U, w, h } : (GfxRect){ LW - 48.0f * U - w, (LH - h) * 0.5f, w, h };
  degrade((GfxRect){ 0, 0, LW, LH }, 0.15f, 0.55f);
  gfx_cor(f, ra(f, 26), 0.082f, 0.094f, 0.122f, 0.96f); gfx_vidro_aro(f, ra(f, 26), 1.5f, 1, 1, 1, 0.16f);
  x = f.x + pad; y = f.y + pad; w = f.w - 2.0f * pad;
  IC("aj_map", x, y + (altE(e) - 17.0f * U) * 0.5f, 17.0f * U, cAc());
  { char d[60]; snprintf(d, sizeof d, i18n("%d de %d"), numero(r, a), (int)fmaxf((float)totalDe(r), (float)numero(r, a))); snprintf(q, sizeof q, "%s · %s", nomeRota(r, n, sizeof n), d); T(e, q, x + 26.0f * U, y, w - 26.0f * U, cAc()); }
  y += altE(e) + 18.0f * U;
  poster(p->id, url, sizeof url); capa(url, (GfxRect){ x, y, 128.0f * U, 192.0f * U }, 14, 1.0f);
  { float tx = x + 148.0f * U, tw = w - 148.0f * U, yy = y;
    T(E(14.5f, 0), i18n("A seguir no roteiro"), tx, yy, tw, C3); yy += altE(E(14.5f, 0)) + 6.0f * U;
    nomeParada(p, n, sizeof n); t = E(25, 1);
    yy += P(larg(t, n) > tw * 2.6f ? E(19, 1) : t, n, tx, yy, tw, C1, 3) + 7.0f * U;
    if (p->tipo == 's') subParada(p, q, sizeof q), snprintf(b, sizeof b, "%s", p->t ? "" : q); else { snprintf(b, sizeof b, "%d%s%s", p->rel / 10000, p->min ? " · " : "", p->min ? minTxt(p->min, s, sizeof s) : ""); }
    if (b[0]) { T(E(14, 1), b, tx, yy, tw, C3); yy += altE(E(14, 1)) + 12.0f * U; }
    if (porCapitulo(r) && p->cap >= 0 && p->cap != a->cap) { snprintf(q, sizeof q, i18n("Novo capítulo: %s"), capTxt(r->cap[p->cap], b, sizeof b)); P(g, q, tx, yy, tw, C3, 2); } }
  y += 212.0f * U;
  barra(x, y, w, 7.0f * U, (float)numero(r, a) / fmaxf((float)totalDe(r), (float)numero(r, a)));
  y += 28.0f * U;
  { char ta[80]; float w1, w2, w3, v = 10.0f * U;
    const char *s2 = i18n("Roteiros"), *s3 = i18n("Agora não");
    if (fim_.seg > 0) snprintf(ta, sizeof ta, i18n("Reproduzir em %d"), falta); else snprintf(ta, sizeof ta, "%s", i18n("Reproduzir"));
    w3 = larg(E(16, 1), s3) + 34.0f * U; w2 = larg(E(16, 1), s2) + 58.0f * U; w1 = w - w2 - w3 - 2.0f * v;
    if (w1 < 130.0f * U) { w1 = w * 0.42f; w2 = w * 0.29f; w3 = w - w1 - w2 - 2.0f * v; }
    botao(I_FTOCA, x, y, w1, 46, ta, "aj_play", 1); botao(I_FMAPA, x + w1 + v, y, w2, 46, s2, "aj_map", 0); botao(I_FNAO, x + w1 + w2 + 2.0f * v, y, w3, 46, s3, NULL, 0); }
}

static int rolar(const PonteiroRolagem *e) {
  if (e->fase == PONT_ROL_INICIO) return e->eixoY && rolMax > 0.0f;
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    float antes = rol;
    rol = anim_clamp(rol - e->delta / laEsc(), 0.0f, rolMax);
    return !(e->fase == PONT_ROL_INERCIA && fabsf(rol - antes) < 0.01f);
  }
  return 0;
}
static void desenhar(int fim) {
  float ant = gfx_escala();
  U = cel() ? 3.0f / 1.75f : 1.5f;
  cores();
  gfx_escala_sair(laEsc());
  nIt = 0; itFase = fase; cy0 = 0; cy1 = LH;
  if (!(fase == F_PARADA || fase == F_LINHA)) rolMax = 0;
  ponteiro_camada();
  if (!fim) { ponteiro_alvo(0, 0, LW, LH, NULL, NULL, 0, 0); ponteiro_rolagem(rolar); }
  switch (fase) {
    case F_MAPA: telaMapa(); break;
    case F_PARADA: telaParada(); break;
    case F_ESCOLHA: telaEscolha(); break;
    case F_EDITA: telaEdita(); break;
    case F_LINHA: telaLinha(); break;
    case F_LISTA: telaLista(); break;
    case F_FIM: telaFim(); break;
    default: break;
  }
  if (!fim) avisoDesenhar();
  if (rol > rolMax) rol = rolMax;
  focarFoco = 0;
  gfx_escala_sair(ant);
}
static void segurar(void);
void rotasui_desenhar(Uint32 agora) { (void)agora; if (!rotasui_aberto()) return; if (okEm && SDL_GetTicks() - okEm >= 550u) segurar(); if (rotasui_aberto()) desenhar(0); if (teclado_aberto()) teclado_desenhar(agora); }
void rotasui_fim_desenhar(Uint32 agora) { (void)agora; if (fase == F_FIM) desenhar(1); }

// --- actions and keys ------------------------------------------------------------------------
static void abrirParada(int k) {   // k = index in p
  const Rota *r = rota(sel);
  char a[52];
  if (!r || k < 0 || k >= r->n) return;
  parada = k; parVolta = foco;
  irPara(F_PARADA, I_TOCA);
  snprintf(a, sizeof a, "%c|%s", r->p[k].tipo, r->p[k].id);
  if (strcmp(a, sinId)) pedir(J_SINOPSE, a);
}
static void segurar(void) {
  const Rota *r = rota(sel);
  okEm = 0; segurou = 1;
  if (fase == F_MAPA && r && foco >= I_STOP && foco < I_STOP + r->nVis) { float g = rol; abrirParada(r->vis[foco - I_STOP]); rol = g; }
  else if (fase == F_ESCOLHA && foco >= I_ROTA && foco < I_ROTA + rotas_n()) rotasui_abrir(rota(foco - I_ROTA)->id);
  else if (fase == F_EDITA && r && foco >= I_STOP && foco < I_STOP + r->n) pega = foco - I_STOP;
}
static void voltar(void) {
  const Rota *r = rota(sel);
  apagar = 0;
  switch (fase) {
    case F_MAPA: if (veioEscolha) { veioEscolha = 0; irPara(F_ESCOLHA, I_ROTA + sel); } else rotasui_fechar(); break;
    case F_PARADA: { float g = rol; irPara(F_MAPA, parVolta); rol = g; (void)r; } break;
    case F_LINHA: { float g = rol; irPara(F_EDITA, I_STOP + (r && parada < r->n ? parada : r && r->n ? r->n - 1 : 0)); rol = g; if (r && !r->n) foco = I_POR; } break;
    case F_EDITA: if (pega >= 0) { pega = -1; break; } recalcular(sel); irPara(F_ESCOLHA, I_ROTA + sel); break;
    case F_LISTA: lendoItens = 0; seq++; espera = 0; irPara(F_EDITA, I_POR); break;
    default: rotasui_fechar(); break;
  }
}
static void fonte(int f) { fonteL = f; lista = L_FONTE; lst_pedir(f); irPara(F_LISTA, I_OPC); }
static void ativar(int id) {
  Rota *r = rota(sel);
  RotaParada *p = r && parada >= 0 && parada < r->n ? &r->p[parada] : NULL;
  if (id != I_APAGA) apagar = 0;
  if (id == I_VOLTAR) { voltar(); return; }
  if (fase == F_FIM) {
    const RotaParada *d = rota_vis(rota(fim_.mapa), fim_.depois);
    if (id == I_FTOCA) { tocar(d, 0); fase = F_FECHADO; }
    else if (id == I_FMAPA) { ped.id[0] = 0; ped.detalhes = 2; pediu = 1; fase = F_FECHADO; }   // app.c closes the player, then opens the map
    else fase = F_FECHADO;
    return;
  }
  if (fase == F_LISTA && id >= I_OPC) {
    int k = id - I_OPC;
    if (k >= nOpc() || espera || lendoItens) return;
    if (lista == L_TITULOS) { int n = rota_por(sel, achados[k].id, achados[k].tipo, achados[k].nome, achados[k].rel, 0); juntarN(n); irPara(F_EDITA, I_POR); }
    else if (lista == L_SAGAS) { char a[24]; snprintf(a, sizeof a, "%ld", achados[k].num); pedir(J_PARTES, a); foco = I_VOLTAR; }
    else if (lista == L_PRONTAS) {   // copied into the map being made
      const Rota *o = rota(prontas(k));
      int n = 0;
      for (int j = 0; o && j < o->n; j++) if (!o->p[j].extra || rotas_extras()) n += rota_por(sel, o->p[j].id, o->p[j].tipo, o->p[j].nome, o->p[j].rel, o->p[j].min);
      juntarN(n); irPara(F_EDITA, I_POR);
    } else if (lista == L_FONTE && lst_lista(k)) { LstLista l = *lst_lista(k); lst_abrir(&l, l.midia[0] ? l.midia : NULL); lendoItens = 1; }
    return;
  }
  if (id >= I_STOP && id < I_OPC) {
    int k = id - I_STOP;
    if (!r) return;
    if (fase == F_EDITA) { if (pega >= 0) { pega = -1; return; } if (k < r->n) { float g = rol; parada = k; irPara(F_LINHA, I_SOBE); rol = g; } return; }
    if (cel()) { if (k == r->atual) tocar(rota_vis(r, k), 0); else if (k < r->nVis) { float g = rol; abrirParada(r->vis[k]); rol = g; } }
    else tocar(rota_vis(r, k), 1);
    return;
  }
  if (id >= I_ROTA && id < I_STOP) {
    sel = id - I_ROTA; r = rota(sel);
    if (!r) return;
    if (r->propria && !r->n) { irPara(F_EDITA, I_POR); return; }
    if (cel()) { rotasui_abrir(r->id); return; }
    rota_escolher(sel, !r->na); return;
  }
  switch (id) {
    case I_CONT: tocar(rota_vis(r, r ? r->atual : -1), 0); break;
    case I_HIST: case I_LANC: rotas_definir_ordem(id == I_LANC); for (int i = 0; i < rotas_n(); i++) recalcular(i); rolH = -1.0f; break;
    case I_FALTAM: rotas_definir_so_faltam(!rotas_so_faltam()); for (int i = 0; i < rotas_n(); i++) recalcular(i); rolH = -1.0f; break;
    case I_MAIS: if (r && r->propria) irPara(F_EDITA, r->n ? I_STOP : I_POR); else irPara(F_ESCOLHA, I_ROTA + sel); veioEscolha = 0; break;
    case I_TOCA: if (p) { tocar(p, 0); voltar(); } break;
    case I_PAGINA: if (p) { tocar(p, 1); voltar(); } break;
    case I_VISTO: if (p) { marcar(sel, p, p->estado != RP_VISTO); voltar(); } break;
    case I_PULA: if (p) { rota_pular(sel, p, !rota_pulada(sel, p)); recalcular(sel); voltar(); } break;
    case I_SOBE: case I_DESCE: { int q = parada + (id == I_SOBE ? -1 : 1); if (r && q >= 0 && q < r->n) { rota_mover(sel, parada, q); parada = q; } } break;
    case I_TIRA: rota_tirar(sel, parada); recalcular(sel); voltar(); break;
    case I_CASA: rotas_definir_home(!rotas_home()); break;
    case I_ORDEM: rotas_definir_ordem(!rotas_ordem()); for (int i = 0; i < rotas_n(); i++) recalcular(i); break;
    case I_EXTRA: rotas_definir_extras(!rotas_extras()); for (int i = 0; i < rotas_n(); i++) recalcular(i); break;
    case I_FUTURO: rotas_definir_esconde_futuro(!rotas_esconde_futuro()); for (int i = 0; i < rotas_n(); i++) recalcular(i); break;
    case I_NOVA: digitar(T_NOVA, i18n("Faça o seu"), i18n("Que nome ele vai ter?"), NULL); break;
    case I_POR: digitar(T_TITULO, i18n("Adicionar um filme ou série"), i18n("Nome do filme ou da série"), NULL); break;
    case I_SAGA: digitar(T_SAGA, i18n("Uma coleção de filmes"), i18n("Nome da saga"), NULL); break;
    case I_TRAKT: fonte(LST_TRAKT); break;
    case I_MDB: fonte(LST_MDB); break;
    case I_NUVIO: fonte(LST_NUVIO); break;
    case I_COPIA: lista = L_PRONTAS; irPara(F_LISTA, I_OPC); break;
    case I_NOME: if (r) digitar(T_NOME, i18n("Mudar o nome"), i18n("Que nome ele vai ter?"), r->nome); break;
    case I_APAGA: if (!apagar) apagar = 1; else { apagar = 0; rota_apagar(sel); sel = 0; irPara(F_ESCOLHA, I_CASA); } break;
    default: break;
  }
}
static void capitulo(int d) {
  const Rota *r = rota(sel);
  int k = foco >= I_STOP ? foco - I_STOP : r && r->atual > 0 ? r->atual : 0;
  if (!r || !r->nVis) return;
  { int c = rota_vis(r, k) ? rota_vis(r, k)->cap : -1;
    while (k + d >= 0 && k + d < r->nVis && rota_vis(r, k + d)->cap == c) k += d;
    if (k + d >= 0 && k + d < r->nVis) { k += d; if (d < 0) { c = rota_vis(r, k)->cap; while (k > 0 && rota_vis(r, k - 1)->cap == c) k--; } } }
  foco = I_STOP + k;
}
static int seguraVale(void) { return foco >= I_STOP ? fase == F_MAPA || (fase == F_EDITA && pega < 0) : fase == F_ESCOLHA && foco >= I_ROTA; }
void rotasui_evento(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  int ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  const Rota *r = rota(sel);
  if (teclado_aberto()) { teclado_evento(e); return; }
  if (ok && e->type == SDL_KEYUP) { int era = okEm != 0; okEm = 0; if (era && itFase == fase) ativar(foco); segurou = 0; return; }
  if (!rotasui_aberto() || e->type != SDL_KEYDOWN) return;
  if (nv_tecla_voltar(e)) { if (!e->key.repeat) voltar(); return; }
  if (ok) {
    if (e->key.repeat) return;
    if (itFase == fase) { if (seguraVale()) { okEm = SDL_GetTicks(); if (!okEm) okEm = 1; } else ativar(foco); }
    return;
  }
  okEm = 0;
  if (fase == F_EDITA && pega >= 0) {
    int q = pega + (k == SDLK_DOWN) - (k == SDLK_UP);
    if (r && q != pega && q >= 0 && q < r->n) { rota_mover(sel, pega, q); pega = q; foco = I_STOP + q; }
    return;
  }
  if (fase == F_MAPA && !cel() && r) {
    if (k == SDLK_PAGEUP) { capitulo(1); return; }
    if (k == SDLK_PAGEDOWN) { capitulo(-1); return; }
    if (foco >= I_STOP) {
      int q = foco - I_STOP;
      if (k == SDLK_LEFT && q > 0) foco--;
      else if (k == SDLK_RIGHT && q + 1 < r->nVis) foco++;
      else if (k == SDLK_UP) foco = r->atual >= 0 ? I_CONT : I_FALTAM;
      return;
    }
    if (k == SDLK_DOWN) { if (r->nVis) foco = I_STOP + (r->atual >= 0 ? r->atual : 0); return; }
  }
  if (k == SDLK_UP) navegar(0, -1);
  else if (k == SDLK_DOWN) navegar(0, 1);
  else if (k == SDLK_LEFT) navegar(-1, 0);
  else if (k == SDLK_RIGHT) navegar(1, 0);
  apagar = 0;
}
void rotasui_fim_evento(const SDL_Event *e) {
  SDL_Keycode k = e->key.keysym.sym;
  if (fase != F_FIM || e->type != SDL_KEYDOWN || e->key.repeat) return;
  if (nv_tecla_voltar(e)) { fase = F_FECHADO; return; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { ativar(foco); return; }
  if (k == SDLK_LEFT) foco = foco == I_FNAO ? I_FMAPA : I_FTOCA;
  else if (k == SDLK_RIGHT) foco = foco == I_FTOCA ? I_FMAPA : I_FNAO;
}
int rotasui_fim_mapa(char *d, size_t n) { const Rota *r = rota(fim_.mapa); if (!r) return 0; snprintf(d, n, "%s", r->id); return 1; }
