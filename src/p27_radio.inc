// WORLD RADIO (drawings 3, 4 and 17): a globe with the stations of each country, and the portable
// radio of LegacyMusic while one plays. The stations come from radio.h, the sound from lmusica.h.
#include "radio_luzes.inc"
enum { RD_CASA = P27_RADIO * 10, RD_TOCA };
enum { RL_LISTA = 6, RL_PAIS, RL_NOMES, RL_AGORA, RL_CLIQUE };                 // lines of ponte.h
enum { RI_GLOBO = 10, RI_BUSCA, RI_MEUS, RI_GEN, RI_ANT = 30, RI_PLAY, RI_PROX, RI_CORACAO, RI_CASA, RI_LUA, RI_MUNDO, RI_EST = 100 };
static const struct { const char *n, *tag; } RD_GEN[] = { { "Todas", "" }, { "Notícias", "news" }, { "OPM", "opm" }, { "Pop", "pop" }, { "Rock", "rock" }, { "Jazz", "jazz" }, { "Fé", "christian" } };
#define RD_NGEN ((int)(sizeof RD_GEN / sizeof *RD_GEN))
static struct { char cc[3], nome[48]; int n; GloboPonto p; } rdP[250];
static RadEst rdL[RAD_MAX];
static int rdNP, rdN, rdGen, rdMeus, rdFalhou, rdVelho, rdLonge;
static char rdCC[3], rdBusca[80], rdAgora[160], rdAgoraId[24];
static Uint32 rdPedir, rdAgoraEm, rdDesde;
static float rdLon = 121, rdLat = 14, rdAg = 560.0f, rdOlhaLon, rdOlhaLat;
static unsigned rdRev;
static LmNivel rdNv;

static int rdTem(void) { return ponte_existe() && !perfil_infantil_ativo(); }
static int rdPaisDe(const char *cc) { for (int i = 0; i < rdNP; i++) if (!strcmp(rdP[i].cc, cc)) return i; return -1; }
static const char *rdNome(void) { int i = rdPaisDe(rdCC); return i >= 0 && rdP[i].nome[0] ? rdP[i].nome : rdCC; }
static int rdTocando(RadEst *e) { LtItem t; return lmus_atual(&t) && radio_eh(t.id) && radio_achar(t.id, e); }
static const char *rdEstado(void) { static RadEst e; return rdTocando(&e) && lmus_estado() == LM_TOCANDO ? e.nome : ""; }
static void rdPedirLista(void) {
  char u[400];
  rdPedir = 0; rdFalhou = 0;
  if (rdMeus) { ponte_pedir(RL_LISTA, "", ""); rdN = radio_meus(rdL, RAD_MAX); rdRev++; rdVelho = 0; return; }
  if (!rdCC[0] && !rdBusca[0]) return;
  radio_endereco(u, sizeof u, rdBusca[0] ? "" : rdCC, rdBusca[0] ? "" : RD_GEN[rdGen].tag, rdBusca, RAD_MAX);
  rdVelho = 1;
  ponte_pedir(RL_LISTA, "GET", u);
}
static void rdIrPais(int i) {
  if (i < 0 || i >= rdNP) return;
  memcpy(rdCC, rdP[i].cc, 3); rdBusca[0] = 0; rdMeus = 0; rdLonge = 0; rdVelho = 1;
  if (!strcmp(RD_GEN[rdGen].tag, "opm") && strcmp(rdCC, "PH")) rdGen = 0;
  rdOlhaLon = rdP[i].p.lon; rdOlhaLat = rdP[i].p.lat;
  rdPedir = SDL_GetTicks() + 450u; rol = 0;
  dados_gravar_leve("radio-pais.txt", rdCC);
}
static int rdPorLon(const void *a, const void *b) { float d = ((const GloboPonto *)((const char *)a + offsetof(__typeof__(rdP[0]), p)))->lon - ((const GloboPonto *)((const char *)b + offsetof(__typeof__(rdP[0]), p)))->lon; return d < 0 ? -1 : d > 0; }
static void rdPaisesVieram(const char *r) {
  size_t k;
  char *ped_;
  rdNP = 0;
  for (const char *b = js_raiz_array(r); b && rdNP < 250; b = js_prox(js_fim(b))) {
    const char *f = js_fim(b);
    char c[8] = "";
    GloboPonto p;
    js_texto(b, f, "name", c, sizeof c);
    if (strlen(c) != 2 || !globo_pais(c, &p)) continue;
    memset(&rdP[rdNP], 0, sizeof rdP[0]); memcpy(rdP[rdNP].cc, c, 3); rdP[rdNP].n = js_int(b, f, "stationcount", 0); rdP[rdNP].p = p;
    if (rdP[rdNP].n > 0) rdNP++;
  }
  if (!rdNP) { rdFalhou = 1; return; }
  qsort(rdP, (size_t)rdNP, sizeof rdP[0], rdPorLon);
  if (!(ped_ = malloc((size_t)rdNP * 3 + 40))) return;
  k = (size_t)snprintf(ped_, 40, "%.30s\n", ajustes_tmdb_idioma());
  for (int i = 0; i < rdNP; i++) k += (size_t)snprintf(ped_ + k, 4, "%s,", rdP[i].cc);
  ponte_pedir(RL_NOMES, "radio.paises", ped_);
  free(ped_);
}
static void rdNomesVieram(char *r) {
  char aqui[3] = "", *g;
  for (char *l = r; l && *l;) {
    char *f = strchr(l, '\n'), *q;
    if (f) *f = 0;
    if (l[0] == '=') snprintf(aqui, sizeof aqui, "%.2s", l + 1);
    else if ((q = strchr(l, '='))) { int i; *q = 0; if ((i = rdPaisDe(l)) >= 0) snprintf(rdP[i].nome, sizeof rdP[i].nome, "%s", q + 1); }
    l = f ? f + 1 : NULL;
  }
  if (rdCC[0]) return;
  if ((g = dados_ler("radio-pais.txt"))) { g[strcspn(g, "\r\n")] = 0; if (rdPaisDe(g) >= 0) snprintf(aqui, sizeof aqui, "%.2s", g); free(g); }
  { int i = rdPaisDe(aqui); rdIrPais(i >= 0 ? i : rdPaisDe("PH") >= 0 ? rdPaisDe("PH") : 0); rdPedirLista(); }
}
static void rdTocarEst(int k) {
  LtItem *v;
  char u[120];
  if (k < 0 || k >= rdN || !(v = calloc((size_t)rdN, sizeof *v))) return;
  for (int i = 0; i < rdN; i++) radio_item(&rdL[i], &v[i]);
  lmus_tocar_lista(v, rdN, k);
  free(v);
  snprintf(u, sizeof u, "https://all.api.radio-browser.info/json/url/%s", rdL[k].uuid);   // the directory counts how often each is heard
  ponte_pedir(RL_CLIQUE, "GET", u);
  irPara(RD_TOCA, RI_PLAY);
}
static void rdPasso(Uint32 agora) {
  char *r;
  RadEst e;
  LtItem t;
  if (!fase && !radio_eh(lmus_atual(&t) ? t.id : "")) return;
  if ((r = ponte_pegar(RL_PAIS))) { rdPaisesVieram(r); free(r); }
  if ((r = ponte_pegar(RL_NOMES))) { rdNomesVieram(r); free(r); }
  free(ponte_pegar(RL_CLIQUE));
  if ((r = ponte_pegar(RL_LISTA))) {
    if (!rdMeus) { rdVelho = 0; rdFalhou = !r[0]; rdN = radio_ler(r, rdL, RAD_MAX); rdRev++; if (fase == RD_CASA && foco >= RI_EST) foco = rdN ? RI_EST : RI_GLOBO; }
    free(r);
  }
  if (fase == RD_CASA && rdPedir && (Sint32)(agora - rdPedir) >= 0) rdPedirLista();
  if ((r = ponte_pegar(RL_AGORA))) { snprintf(rdAgora, sizeof rdAgora, "%s", r); free(r); }
  if (rdTocando(&e)) {
    lmus_atual(&t);
    if (strcmp(t.id, rdAgoraId)) { snprintf(rdAgoraId, sizeof rdAgoraId, "%s", t.id); rdAgora[0] = 0; rdAgoraEm = 0; rdDesde = agora; }
    if (fase == RD_TOCA && lmus_estado() == LM_TOCANDO && !ponte_espera(RL_AGORA) && (!rdAgoraEm || agora - rdAgoraEm > 25000u) && agora - rdDesde > 2500u) { rdAgoraEm = agora ? agora : 1; ponte_pedir(RL_AGORA, "radio.agora", e.url); }
  } else if (fase == RD_TOCA) irPara(RD_CASA, rdN ? RI_EST : RI_GLOBO);
}
static void rdAbrir(void) {
  RadEst e;
  if (!rdNP && !ponte_espera(RL_PAIS)) ponte_pedir(RL_PAIS, "GET", "https://all.api.radio-browser.info/json/countrycodes?hidebroken=true");
  irPara(RD_CASA, RI_EST);
  if (rdCC[0] && !rdN) rdPedirLista();
  if (rdTocando(&e)) irPara(RD_TOCA, RI_PLAY);
}

// --- drawing ---------------------------------------------------------------------------------
static void rdLogo(const RadEst *e, GfxRect r, float px) {   // the logo whole, over itself large and dim
  GLuint t = e->capa[0] ? tex_obter_larg(e->capa, r.w) : 0;
  float a, w, h;
  gfx_cor(r, ra(r, px), 0.13f, 0.135f, 0.16f, 1);
  if (!t) { IC("aj_radio-tower", r.x + r.w * 0.33f, r.y + r.h * 0.33f, fminf(r.w, r.h) * 0.34f, C3); return; }
  capa(e->capa, r, px, 0.38f);
  a = tex_aspecto(e->capa); if (a < 0.2f) a = 1.0f;
  w = r.w * 0.74f; h = w / a; if (h > r.h * 0.74f) { h = r.h * 0.74f; w = h * a; }
  gfx_logo((GfxRect){ r.x + (r.w - w) * 0.5f, r.y + (r.h - h) * 0.5f, w, h }, t, 1.0f);
}
static void rdCartao(int i, float x, float y, float d) {
  GfxRect r = { x, y, d, d };
  TxtEstilo a = E(cel() ? 14.0f : 15.5f, 1), b = E(cel() ? 12.5f : 13.0f, 0);
  rdLogo(&rdL[i], r, 20);
  gfx_vidro_aro(r, ra(r, 20), 1.3f, 1, 1, 1, 0.16f);
  if (emFoco(RI_EST + i)) anel(r, 20);
  item(RI_EST + i, r);
  T(a, rdL[i].nome, x, y + d + Q(cel() ? 12 : 16), d, C1);
  T(b, rdMeus || rdBusca[0] ? (rdPaisDe(rdL[i].cc) >= 0 && rdP[rdPaisDe(rdL[i].cc)].nome[0] ? rdP[rdPaisDe(rdL[i].cc)].nome : rdL[i].cc) : rdL[i].genero[0] ? rdL[i].genero : rdL[i].lugar, x, y + d + Q(cel() ? 12 : 16) + altE(a), d, C3);
}
// Rows of stations; the first has the large ones. Returns the height of all of them.
static float rdGrade(float x, float y, float w, float y0, float y1) {
  int c1 = cel() ? (int)fmaxf(2.0f, w / (150.0f * U)) : 4, c2 = cel() ? c1 : 5, i = 0;
  float g = Q(26), ini = y;
  for (int l = 0; i < rdN; l++) {
    int c = l ? c2 : c1;
    float d = (w - g * (float)(c - 1)) / (float)c, h = d + Q(l ? 108 : 124);
    if (y + h > y0 - h && y < y1 + h) for (int k = 0; k < c && i + k < rdN; k++) rdCartao(i + k, x + (d + g) * (float)k, y, d);
    i += c; y += h;
  }
  return y - ini;
}
static void rdGlobo(GfxRect g) {
  static GloboPonto luz[sizeof RD_LUZ / sizeof *RD_LUZ + RAD_MAX];
  static int n; static unsigned feito = 9999;
  int foca = foco >= RI_EST && foco - RI_EST < rdN ? foco - RI_EST : -1;
  GloboPonto alvo = { rdOlhaLon, rdOlhaLat };
  if (feito != rdRev) { feito = rdRev; n = (int)(sizeof RD_LUZ / sizeof *RD_LUZ); memcpy(luz, RD_LUZ, sizeof RD_LUZ); for (int i = 0; i < rdN; i++) if (rdL[i].lat < 90.0f) luz[n++] = (GloboPonto){ rdL[i].lon, rdL[i].lat }; }
  if (foca >= 0 && rdL[foca].lat < 90.0f) alvo = (GloboPonto){ rdL[foca].lon, rdL[foca].lat };
  else if (foca >= 0 && (rdMeus || rdBusca[0])) { GloboPonto p; if (globo_pais(rdL[foca].cc, &p)) alvo = p; }
  if (!rdLonge) { float v = anim_politica_reduzida ? 1.0f : 0.09f; rdLon = globo_gira(rdLon, alvo.lon, v); rdLat += (alvo.lat * 0.8f - rdLat) * v; }
  globo_desenhar(g, rdLon, rdLat, ac, luz, n, rdRev);
  if (emFoco(RI_GLOBO)) gfx_anel((GfxRect){ g.x - Q(6), g.y - Q(6), g.w + Q(12), g.h + Q(12) }, 0.5f, 4.0f, 1, 1, 1, 0.9f);
  item(RI_GLOBO, g);
  { float x, y, k = simples() ? 0.5f : (float)(SDL_GetTicks() % 2000u) / 2000.0f;
    if (!rdLonge && globo_onde(g, rdLon, rdLat, alvo, &x, &y)) {
      const char *a = foca >= 0 && rdL[foca].lugar[0] ? rdL[foca].lugar : rdNome(), *b = foca >= 0 ? rdL[foca].nome : NULL;
      TxtEstilo ea = E(16, 1), eb = E(13.5f, 0);
      float d = Q(10), w = fminf(Q(330), fmaxf(larg(ea, a), b ? larg(eb, b) : 0.0f)), h = altE(ea) + (b ? altE(eb) : 0.0f) + Q(18);
      GfxRect c = { anim_clamp(x - w * 0.5f - Q(20), 8.0f, LW - w - Q(48)), y - h - Q(34), w + Q(40), h };
      for (int i = 0; i < 2; i++) { float q = Q(16) + Q(26) * (fmodf(k + (float)i * 0.5f, 1.0f)); gfx_anel((GfxRect){ x - q, y - q, q * 2, q * 2 }, 0.5f, 2.0f, ac[0], ac[1], ac[2], 0.7f * (1.0f - (q - Q(16)) / Q(26))); }
      gfx_cor((GfxRect){ x - d, y - d, d * 2, d * 2 }, 0.5f, 1, 1, 1, 1);
      gfx_cor(c, ra(c, 13), 0.965f, 0.968f, 0.975f, 1);
      T(ea, a, c.x + Q(20), c.y + Q(9), w + 2, TINTA);
      if (b) T(eb, b, c.x + Q(20), c.y + Q(9) + altE(ea), w + 2, (Cor){ 76, 82, 94 });
    } }
}
static int rdGenTem(int i) { return strcmp(RD_GEN[i].tag, "opm") || !strcmp(rdCC, "PH"); }
static float rdAbasL(void) { TxtEstilo e = E(cel() ? 15.5f : 17.0f, 1); float w = 0; for (int i = 0; i < RD_NGEN; i++) if (rdGenTem(i)) w += larg(e, i18n(RD_GEN[i].n)) + 42.0f * U; return w; }
static float rdAbas(float x, float y, float lim) {     // search, the person's own, and the kinds
  float ini = x, d = (cel() ? 40.0f : 38.0f) * U, h = d;
  redondo(RI_BUSCA, x, y, d, "aj_search", rdBusca[0] != 0); x += d + 8.0f * U;
  redondo(RI_MEUS, x, y, d, "aj_heart", rdMeus); x += d + 8.0f * U;
  for (int i = 0; i < RD_NGEN; i++) if (rdGenTem(i)) {
    const char *s = i18n(RD_GEN[i].n);
    if (x > ini && x + larg(E(cel() ? 15.5f : 17.0f, 1), s) + 34.0f * U > ini + lim) { x = ini; y += d + 8.0f * U; h += d + 8.0f * U; }
    aba(&x, y, RI_GEN + i, s, !rdMeus && !rdBusca[0] && rdGen == i);
  }
  return h;
}
static void rdVazio(float x, float y, float w) {
  const char *s = rdVelho || !rdNP ? (rdFalhou && !rdNP ? "Não foi possível agora. Tente novamente." : "Procurando rádios…") : rdFalhou ? "Não foi possível agora. Tente novamente." : rdMeus ? "Toque uma rádio e use o coração para guardá-la aqui." : "Nenhuma rádio por aqui. Gire o globo.";
  P(E(17, 0), i18n(s), x, y, w, C2, 4);
}
static void rdTitulos(char *t, size_t n, char *s, size_t ns) {
  int i = rdPaisDe(rdCC);
  if (rdBusca[0]) { snprintf(t, n, "%s", rdBusca); snprintf(s, ns, i18n("%d rádios encontradas"), rdN); }
  else if (rdMeus) { snprintf(t, n, "%s", i18n("Minhas rádios")); snprintf(s, ns, "%s", i18n("As que você guardou, de qualquer país.")); }
  else { snprintf(t, n, "%s", rdNome()); if (i >= 0) snprintf(s, ns, i18n("%d rádios aqui. Quase 100 mil no mundo."), rdP[i].n); else s[0] = 0; }
}
static void rdCasa(void) {
  char t[120], s[200];
  fundo(NULL, 0);
  rdTitulos(t, sizeof t, s, sizeof s);
  if (cel()) {
    float x = x0(), w = lar(), y0 = topo(i18n("Rádios do mundo"), t), y = y0 - rol, g = fminf(w, LH * 0.40f);
    gfx_recorte(0, y0, LW, LH - y0); cy0 = y0; cy1 = LH;
    rdGlobo((GfxRect){ (LW - g) * 0.5f, y, g, g }); y += g + 12.0f * U;
    T(E(14.5f, 0), s, x, y, w, C2); y += 30.0f * U;
    y += rdAbas(x, y, w) + 18.0f * U;
    if (rdN && !rdVelho) y += rdGrade(x, y, w, y0, LH); else { rdVazio(x, y, w); y += 80.0f * U; }
    rolMax = fmaxf(0.0f, y + rol - LH + 20.0f * U); gfx_sem_recorte(); cy0 = 0; cy1 = LH;
    return;
  }
  { float x = Q(160), y, y0 = Q(408), w = Q(814), ab;
    rdGlobo((GfxRect){ Q(1034), Q(104), Q(832), Q(832) });
    y = cabeca(x, Q(86), Q(840), i18n("Rádios do mundo"), t, 64);
    T(E(17, 0), s, x, y + Q(12), Q(840), C2); T(E(17, 0), i18n("Gire o globo com ◀ e ▶ e pare para ouvir."), x, y + Q(44), Q(840), C2);
    if (rdN && !rdVelho) {
      GfxRect c = { x - Q(16), y0 - Q(12), w + Q(32), LH - y0 + Q(12) };
      gfx_recorte(c.x, c.y, c.w, c.h); cy0 = y0 - Q(12); cy1 = LH;
      { float h = rdGrade(x, y0 - rol, w, y0, LH); rolMax = fmaxf(0.0f, h - (LH - y0 - Q(20))); }
      gfx_sem_recorte(); cy0 = 0; cy1 = LH;
      if (foco >= RI_EST) seguir(y0, LH - Q(110));
      degrade((GfxRect){ 0, LH - Q(70), x + w + Q(20), Q(70) }, 0.0f, 0.95f);
    } else rdVazio(x, y0 + Q(20), w);
    ab = rdAbasL() + 92.0f * U;
    { GfxRect p = { LW - Q(48) - ab - Q(20), Q(976), ab + Q(20), 38.0f * U + Q(20) }; sub(p, 100); rdAbas(p.x + Q(10), p.y + Q(10), ab + 20.0f * U); }
    relogio(); }
}
// The photograph is 1100 x 892; the places below are px of it.
static void rdAparelho(GfxRect q, const RadEst *e) {
  float k = q.w / 1100.0f, al, b = rdNv.grave;
  char a[400];
  GLuint t;
  int toca = lmus_estado() == LM_TOCANDO;
#define RP(x_, y_, w_, h_) (GfxRect){ q.x + (x_) * k, q.y + (y_) * k, (w_) * k, (h_) * k }
  gfx_cor(RP(412, 466, 276, 192), 0.04f, 0.03f, 0.032f, 0.036f, 1);
  rdLogo(e, RP(420, 472, 261, 182), 4);
  lmcaminho_arte("radio", a, sizeof a); if ((t = tex_obter_larg(a, q.w))) gfx_logo(q, t, 1.0f);
  if (b > 0.01f && !simples()) for (int i = 0; i < 2; i++) {
    float w = 300.0f * (1.0f + 0.068f * b), d = 140.0f * (1.0f + 0.24f * b), cx = i ? 874.0f : 226.0f;
    lmcaminho_arte(i ? "radio_cone_d" : "radio_cone_e", a, sizeof a); if ((t = tex_obter_larg(a, w * k))) gfx_logo(RP(cx - w * 0.5f, 537 - w * 0.5f, w, w), t, 1.0f);
    lmcaminho_arte(i ? "radio_domo_d" : "radio_domo_e", a, sizeof a); if ((t = tex_obter_larg(a, d * k))) gfx_logo(RP(cx + (i ? -10.0f : 10.0f) - d * 0.5f, 532 - d * 0.5f, d, d), t, 1.0f);
  }
  if (e->mhz >= 30.0f) al = 319.0f + 25.3f * (anim_clamp(e->mhz, 87.0f, 108.5f) - 88.0f);
  else if (e->mhz > 0.0f) { static const float M[6] = { 54, 70, 90, 120, 140, 160 }; float m = anim_clamp(e->mhz * 100.0f, 54, 160); int i = 0; while (i < 4 && m > M[i + 1]) i++; al = 319.0f + 101.2f * ((float)i + (m - M[i]) / (M[i + 1] - M[i])); }
  else { unsigned h = 7; for (const char *s = e->uuid; *s; s++) h = h * 31u + (unsigned char)*s; al = 330.0f + (float)(h % 480u); }   // no frequency in the name: a place of its own
  if (lmus_estado() == LM_RESOLVENDO && !anim_politica_reduzida) al += 9.0f * sinf((float)SDL_GetTicks() * 0.012f);
  rdAg += (al - rdAg) * (anim_politica_reduzida ? 1.0f : 0.08f);
  gfx_cor(RP(rdAg - 2.0f, 264, 4.5f, 87), 0, 0.95f, 0.17f, 0.10f, 1);
  IC("aj_play", q.x + 482.0f * k, q.y + 393.0f * k, 22.0f * k, toca ? (Cor){ 255, 168, 74 } : (Cor){ 206, 210, 216 });
#undef RP
}
static void rdToca(void) {
  RadEst e;
  char a[200], b[200], m[120];
  int es = lmus_estado(), min = (int)((SDL_GetTicks() - rdDesde) / 60000u);
  if (!rdTocando(&e)) return;
  if (es != LM_TOCANDO || !lmnivel_ler(SDL_GetTicks(), &rdNv)) memset(&rdNv, 0, sizeof rdNv);
  fundo(NULL, 0);
  gfx_luz_canto((GfxRect){ 0, 0, LW, LH }, 0, LW * 0.3f, LH * 0.35f, LW * 0.55f, ac[0], ac[1], ac[2], 0.20f);
  { int i = rdPaisDe(e.cc); const char *pn = i >= 0 && rdP[i].nome[0] ? rdP[i].nome : e.cc;
    if (e.lugar[0] && strcmp(e.lugar, pn)) snprintf(a, sizeof a, "%s, %s", e.lugar, pn); else snprintf(a, sizeof a, "%s", pn); }
  { int c = cel(), lado = c && LW > LH;
    float x = c ? lado ? LW * 0.52f : x0() : Q(1180), w = c ? lado ? LW * 0.45f : lar() : Q(600), y, cx, d;
    GfxRect q = c ? lado ? (GfxRect){ LW * 0.02f, (LH - LW * 0.46f * 0.811f) * 0.5f, LW * 0.46f, LW * 0.46f * 0.811f } : (GfxRect){ (LW - fminf(w, LH * 0.48f)) * 0.5f, 70.0f * U, fminf(w, LH * 0.48f), fminf(w, LH * 0.48f) * 0.811f } : (GfxRect){ Q(69), Q(92), Q(1041), Q(1041) * 0.811f };
    rdAparelho(q, &e);
    setaVoltar(x0(), 20.0f * U);
    y = c ? lado ? 18.0f * U : q.y + q.h + 4.0f * U : Q(233);
    { TxtEstilo s = E(13, 1); idioma_maiusc(m, sizeof m, i18n("Rádio ao vivo")); { float lw = larg(s, m) + 36.0f * U; GfxRect r = { x, y, lw, 24.0f * U }; gfx_cor(r, ra(r, 7), 0.90f, 0.15f, 0.18f, 1); gfx_cor((GfxRect){ x + 11.0f * U, y + 9.0f * U, 6.0f * U, 6.0f * U }, 0.5f, 1, 1, 1, 0.8f); T(s, m, x + 24.0f * U, y + (r.h - altE(s)) * 0.5f, lw, C1); } y += 32.0f * U; }
    { TxtEstilo s = cabe(c ? 34.0f : 56.0f, 20, 1, e.nome, w); T(s, e.nome, x, y, w, C1); y += altE(s) + 2.0f * U; }
    T(E(c ? 17.0f : 20.0f, 1), a, x, y, w, cAcT); y += (c ? 30.0f : 42.0f) * U;
    { GfxRect r = { x, y, w, (c ? 74.0f : 86.0f) * U };
      const char *t1 = es == LM_RESOLVENDO ? i18n("Sintonizando…") : rdAgora[0] ? rdAgora : e.genero[0] ? e.genero : e.nome;
      float tx = x + 84.0f * U;
      painel(r, 20);
      for (int i = 0; i < 5; i++) { float h = (8.0f + 32.0f * (es != LM_TOCANDO ? 0.0f : lmnivel_ha() ? rdNv.faixa[i + 1] : simples() ? 0.5f : 0.5f + 0.4f * sinf((float)SDL_GetTicks() * 0.006f + (float)i * 1.7f))) * U; gfx_cor((GfxRect){ x + (19.0f + 11.0f * (float)i) * U, r.y + r.h * 0.5f + 20.0f * U - h, 6.0f * U, h }, 0.5f, cAcT.r / 255.0f, cAcT.g / 255.0f, cAcT.b / 255.0f, 1); }
      idioma_maiusc(m, sizeof m, i18n("No ar agora"));
      T(E(12.5f, 1), m, tx, r.y + r.h * 0.5f - 27.0f * U, w, cAcT);
      P(cabe(c ? 17.0f : 19.0f, 13, 1, t1, x + w - tx - 16.0f * U), t1, tx, r.y + r.h * 0.5f - 7.0f * U, x + w - tx - 16.0f * U, C1, 1);
      y += r.h + 18.0f * U; }
    barra(x, y, w, 4.0f * U, 1.0f); y += 14.0f * U;
    if (min < 1) snprintf(b, sizeof b, "%s", i18n("Começou agora")); else snprintf(b, sizeof b, i18n("Ouvindo há %d min"), min);
    T(E(13.5f, 0), b, x, y, w * 0.7f, C2);
    { const char *v = i18n("Ao vivo"); T(E(13.5f, 0), v, x + w - larg(E(13.5f, 0), v), y, w * 0.3f, C2); } y += (c ? 30.0f : 42.0f) * U;
    cx = x + w * 0.5f; d = (c ? 72.0f : 84.0f) * U;
    redondo(RI_ANT, cx - d * 0.5f - 74.0f * U, y + d * 0.5f - 24.0f * U, 48.0f * U, "aj_skip-back", 0);
    redondo(RI_PLAY, cx - d * 0.5f, y, d, es == LM_PAUSADO || es == LM_PARADO ? "aj_play" : "aj_pause", 1);
    redondo(RI_PROX, cx + d * 0.5f + 26.0f * U, y + d * 0.5f - 24.0f * U, 48.0f * U, "aj_skip-forward", 0);
    y += d + (c ? 20.0f : 24.0f) * U;
    { const int ID[4] = { RI_CORACAO, RI_CASA, RI_LUA, RI_MUNDO }; const char *const I[4] = { "aj_heart", "aj_house", "aj_moon", "aj_globe" };
      float s = 48.0f * U, g = 12.0f * U, px = cx - (s * 4.0f + g * 3.0f) * 0.5f;
      for (int i = 0; i < 4; i++, px += s + g) redondo(ID[i], px, y, s, I[i], i == 0 ? radio_meu(e.uuid) : i == 1 ? casaRadio(&e, 0) : i == 2 ? ajustes_lm_timer() > 0 : 0);
      y += s + 14.0f * U; }
    if (e.kbps > 0) snprintf(b, sizeof b, "%s · %d kbps", e.codec, e.kbps); else snprintf(b, sizeof b, "%s", e.codec);
    if (ajustes_lm_timer() > 0) { size_t n = strlen(b); snprintf(b + n, sizeof b - n, " · "); n = strlen(b); snprintf(b + n, sizeof b - n, i18n("Para em %d min"), lmus_timer_restante_min()); }
    TC(E(13.5f, 0), b, cx, y, w, C3);
    if (!c) T(E(14, 0), i18n("◀ e ▶ mudam de estação. O ponteiro vai junto."), Q(160), LH - Q(66), LW * 0.5f, C3); }
}
static void rdDesenhar(int p) { if (p) rdToca(); else rdCasa(); }

// --- keys --------------------------------------------------------------------------------------
static void rdPertoDe(void) {        // the finger let go: the nearest country
  int m = -1; float mc = 1e9f;
  for (int i = 0; i < rdNP; i++) { float a = fmodf(rdP[i].p.lon - rdLon + 540.0f, 360.0f) - 180.0f, b = rdP[i].p.lat * 0.8f - rdLat, d = a * a + b * b * 0.6f; if (d < mc) { mc = d; m = i; } }
  rdLonge = 0; rdIrPais(m);
}
static int rdArrasta(const PonteiroRolagem *e) {
  static int meu;
  if (e->fase == PONT_ROL_INICIO) return meu = fase == RD_CASA && !e->eixoY;
  if (!meu) return 0;
  if (e->fase == PONT_ROL_MOVER) { rdLonge = 1; rdLon = fmodf(rdLon - e->delta / laEsc() * 0.18f + 540.0f, 360.0f) - 180.0f; return 1; }
  meu = 0; rdPertoDe();
  return 0;
}
static void rdBuscou(const char *s) {
  char a[80];
  if (!s[0]) { if (rdBusca[0]) { rdBusca[0] = 0; rdPedirLista(); } return; }
  for (int i = 0; i < rdNP; i++) if (!strcasecmp(rdP[i].nome, s) || !strcasecmp(rdP[i].cc, s)) { rdIrPais(i); return; }   // a country: the globe goes there
  snprintf(a, sizeof a, "%.79s", s); snprintf(rdBusca, sizeof rdBusca, "%s", a);
  rdMeus = 0; rol = 0; rdPedirLista(); foco = RI_EST; focarFoco = 1;
}
static void rdVoltar(int p) {
  if (p) { int k = 0; RadEst e; if (rdTocando(&e)) for (int i = 0; i < rdN; i++) if (!strcmp(rdL[i].uuid, e.uuid)) k = i; irPara(RD_CASA, rdN ? RI_EST + k : RI_GLOBO); return; }
  if (!cel() && foco == RI_GLOBO && rdN) { foco = RI_EST; return; }
  if (rdBusca[0] || rdMeus) { rdBusca[0] = 0; rdMeus = 0; rol = 0; rdPedirLista(); return; }
  p27_fechar();
}
static int rdTecla(int p, SDL_Keycode k, int desce) {
  int d = k == SDLK_LEFT ? -1 : k == SDLK_RIGHT ? 1 : 0;
  (void)desce;
  if (!d) return 0;
  if (!p && foco == RI_GLOBO && rdNP) {
    int i = rdPaisDe(rdCC);
    for (int n = 0; n < rdNP; n++) { i = (i + d + rdNP) % rdNP; if (rdP[i].n >= 3) break; }
    rdIrPais(i);
    return 1;
  }
  if (p && foco == RI_PLAY) { if (d < 0) lmus_anterior(); else lmus_proxima(); return 1; }
  return 0;
}
static void rdAtivar(int p, int id) {
  RadEst e;
  (void)p;
  if (id >= RI_EST) { rdTocarEst(id - RI_EST); return; }
  if (id >= RI_GEN && id < RI_GEN + RD_NGEN) { rdGen = id - RI_GEN; rdBusca[0] = 0; rdMeus = 0; rol = 0; rdPedirLista(); return; }
  switch (id) {
    case RI_GLOBO: if (!cel() && rdN) { foco = RI_EST; focarFoco = 1; } break;
    case RI_BUSCA: digitar(i18n("Buscar rádio"), i18n("Nome da rádio ou do país"), 60, NULL, 0, rdBuscou); break;
    case RI_MEUS: rdMeus = !rdMeus; rdBusca[0] = 0; rol = 0; rdPedirLista(); break;
    case RI_ANT: lmus_anterior(); break;
    case RI_PROX: lmus_proxima(); break;
    case RI_PLAY: lmus_alternar_pausa(); break;
    case RI_LUA: ajustes_lm_timer_ciclar(); p27_avisar(ajustes_lm_timer() ? i18n("Timer para dormir ligado") : i18n("Timer para dormir desligado")); break;
    case RI_MUNDO: rdVoltar(1); break;
    case RI_CORACAO: if (rdTocando(&e)) { int r = radio_meu_alternar(&e); p27_avisar(i18n(r > 0 ? "Guardada em Minhas rádios" : r ? "A lista já tem 40 rádios." : "Saiu de Minhas rádios")); if (rdMeus) rdPedirLista(); } break;
    case RI_CASA: if (rdTocando(&e)) p27_avisar(i18n(casaRadio(&e, 1) ? "Agora aparece no Início" : "Saiu do Início")); break;
    default: break;
  }
}
void p27_radio_aparelho(void) { if (fase / 10 == P27_RADIO) irPara(RD_TOCA, RI_PLAY); }
