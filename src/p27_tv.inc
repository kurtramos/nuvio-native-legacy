// NUVIO LEGACY+ AS THE HOME SCREEN OF THE TV (drawing 12): the clock, our own places, the apps of
// this device and Continue watching. CasaApp.kt lists the apps and owns the switch; the alias that
// makes Android offer it is off until the person turns it on. What the page keeps: casa-tv.txt.
#include "catalogo.h"
enum { TV_PAG = P27_CASA * 10, TV_APPS, TV_LIGA };
enum { TL_APPS = 20, TL_ESTADO, TL_ACAO, TL_CLIMA };                   // lines of ponte.h
enum { TI_LIGA = 10, TI_VER, TI_ESCOLHE, TI_CIDADE, TI_GRAU, TI_CLIMA = 20, TI_REDE, TI_CONFIG, TI_PERFIL, TI_BLOCO = 30, TI_CW = 70, TI_APP = 200 };
#define TV_MAXAPP 200
#define TV_PRESOS 24
#define TV_CW 12
typedef struct { char p[96], n[64], f[300]; int larga, jogo; } TvApp;
static TvApp *tvA; static int tvNA;
static char tvPreso[TV_PRESOS][96]; static int tvNP;
static char tvDia[80], tvCidade[64], tvGraus[12], tvLat[16], tvLon[16];
static int tvLigada, tvPadrao, tvRede = 1, tvFotos, tvF, tvCeu, tvNoite, tvLido, tvSoJogos, tvDeCasa, tvGeo;
static Uint32 tvEstEm, tvClimaEm, tvAppsEm;
static CatItem *tvC; static int tvNC; static unsigned tvCRev; static Uint32 tvCEm;
static float tvRolT, tvRolC;

static int tvTem(void) { return ponte_existe() && !cel(); }
static void tvGravar(void) {
  char b[4000];
  size_t u = (size_t)snprintf(b, sizeof b, "C|%s|%s|%s\nF|%d\n", tvCidade, tvLat, tvLon, tvF);
  for (int i = 0; i < tvNP && u + 110 < sizeof b; i++) u += (size_t)snprintf(b + u, sizeof b - u, "A|%s\n", tvPreso[i]);
  dados_gravar_leve("casa-tv.txt", b);
}
static void tvLer(void) {
  char *t, *l, *s;
  if (tvLido) return;
  tvLido = 1;
  if (!(t = dados_ler("casa-tv.txt"))) return;
  for (l = t; l && *l; l = s) {
    if ((s = strchr(l, '\n'))) *s++ = 0;
    if (l[0] == 'C' && l[1] == '|') { char *a = strchr(l + 2, '|'), *b = a ? strchr(a + 1, '|') : NULL; if (b) { *a++ = 0; *b++ = 0; snprintf(tvCidade, sizeof tvCidade, "%s", l + 2); snprintf(tvLat, sizeof tvLat, "%s", a); snprintf(tvLon, sizeof tvLon, "%s", b); } }
    else if (l[0] == 'F' && l[1] == '|') tvF = atoi(l + 2) != 0;
    else if (l[0] == 'A' && l[1] == '|' && l[2] && tvNP < TV_PRESOS) snprintf(tvPreso[tvNP++], sizeof *tvPreso, "%s", l + 2);
  }
  free(t);
}
static const TvApp *tvApp(const char *p) { for (int i = 0; i < tvNA; i++) if (!strcmp(tvA[i].p, p)) return &tvA[i]; return NULL; }
static int tvPresoDe(const char *p) { for (int i = 0; i < tvNP; i++) if (!strcmp(tvPreso[i], p)) return i; return -1; }
static void tvPedir(void) { tvLer(); tvEstEm = 0; if (!ponte_espera(TL_APPS)) { ponte_pedir(TL_APPS, "casa.apps", ""); tvAppsEm = SDL_GetTicks(); } }
static void tvAbrir(void) { tvDeCasa = 0; tvPedir(); irPara(TV_LIGA, TI_LIGA); }        // from Settings: what it is, and the switch
void p27_casa_tv(void) { if (!tvTem()) return; tvDeCasa = 1; avisoEm = 0; tvPedir(); irPara(TV_PAG, TI_BLOCO); }   // the Home button of the remote
static const char *tvEstado(void) { tvLer(); return i18n(tvLigada ? "Ligado" : "Desligado"); }

// --- the weather: only with a city written by the person; only its place goes out -----------
static void tvEscapar(char *d, size_t n, const char *s) { static const char H[] = "0123456789ABCDEF"; size_t k = 0; for (; *s && k + 4 < n; s++) { unsigned char c = (unsigned char)*s; if (isalnum(c)) d[k++] = (char)c; else { d[k++] = '%'; d[k++] = H[c >> 4]; d[k++] = H[c & 15]; } } d[k] = 0; }
static void tvClimaPedir(void) {
  char u[400], q[200];
  if (!tvCidade[0]) return;
  if (!tvLat[0]) { tvEscapar(q, sizeof q, tvCidade); snprintf(u, sizeof u, "https://geocoding-api.open-meteo.com/v1/search?count=1&name=%s", q); tvGeo = 1; }
  else { snprintf(u, sizeof u, "https://api.open-meteo.com/v1/forecast?latitude=%s&longitude=%s&current=temperature_2m,weather_code,is_day", tvLat, tvLon); tvGeo = 0; }
  ponte_pedir(TL_CLIMA, "GET", u);
  tvClimaEm = SDL_GetTicks();
}
static void tvClimaVeio(const char *r) {
  if (tvGeo) {
    const char *b = js_array(r, NULL, "results"), *f = b ? js_fim(b) : NULL;
    if (!b) { if (r[0]) { tvCidade[0] = 0; tvGravar(); p27_avisar(i18n("Cidade não encontrada.")); } return; }
    snprintf(tvLat, sizeof tvLat, "%.2f", js_num(b, f, "latitude", 0)); snprintf(tvLon, sizeof tvLon, "%.2f", js_num(b, f, "longitude", 0));
    for (char *c = tvLat; *c; c++) if (*c == ',') *c = '.';
    for (char *c = tvLon; *c; c++) if (*c == ',') *c = '.';
    js_texto(b, f, "name", tvCidade, sizeof tvCidade);
    for (char *c = tvCidade; *c; c++) if (*c == '|') *c = ' ';
    tvGravar(); tvClimaPedir();
    return;
  }
  { const char *b = strstr(r, "\"current\":{");
    double g = b ? js_num(b, NULL, "temperature_2m", -999) : -999;
    if (g < -200) return;
    tvCeu = js_int(b, NULL, "weather_code", 0); tvNoite = !js_int(b, NULL, "is_day", 1);
    snprintf(tvGraus, sizeof tvGraus, "%d°", (int)lround(tvF ? g * 1.8 + 32.0 : g)); }
}
static const char *tvCeuIcone(void) { return tvCeu == 0 ? (tvNoite ? "aj_moon" : "aj_sun") : tvCeu <= 2 ? (tvNoite ? "aj_moon" : "aj_cloud-sun") : tvCeu == 3 ? "aj_cloud" : tvCeu <= 48 ? "aj_cloud-fog" : "aj_cloud-rain"; }
static void tvCidadeVeio(const char *s) { snprintf(tvCidade, sizeof tvCidade, "%s", s); for (char *c = tvCidade; *c; c++) if (*c == '|') *c = ' '; tvLat[0] = tvLon[0] = tvGraus[0] = 0; tvGravar(); tvClimaPedir(); }

static void tvAcao(const char *a, const char *arg) { ponte_pedir(TL_ACAO, a, arg); }
static void tvPasso(Uint32 agora) {
  char *r;
  int aqui = fase / 10 == P27_CASA;
  if ((r = ponte_pegar(TL_APPS))) {
    TvApp *v = calloc(TV_MAXAPP, sizeof *v);
    int n = 0;
    for (const char *b = v ? js_raiz_array(r) : NULL; b && n < TV_MAXAPP; b = js_prox(js_fim(b))) {
      const char *f = js_fim(b);
      TvApp *a = &v[n];
      js_texto(b, f, "p", a->p, sizeof a->p); js_texto(b, f, "n", a->n, sizeof a->n); js_texto(b, f, "f", a->f, sizeof a->f);
      a->larga = js_int(b, f, "l", 0); a->jogo = js_int(b, f, "j", 0);
      if (a->p[0]) n++;
    }
    if (n) { free(tvA); tvA = v; tvNA = n; } else free(v);
    free(r);
  }
  if ((r = ponte_pegar(TL_ESTADO))) {
    if (r[0] == '{') { tvLigada = js_int(r, NULL, "liga", 0); tvPadrao = js_int(r, NULL, "padrao", 0); tvRede = js_int(r, NULL, "rede", 1); tvFotos = js_int(r, NULL, "fotos", 0); js_texto(r, NULL, "dia", tvDia, sizeof tvDia); }
    free(r);
  }
  if ((r = ponte_pegar(TL_ACAO))) { if (strstr(r, "erro")) p27_avisar(i18n("Não foi possível abrir este app.")); tvEstEm = 0; free(r); }
  if ((r = ponte_pegar(TL_CLIMA))) { tvClimaVeio(r); free(r); }
  if (!aqui) return;
  if (!ponte_espera(TL_ESTADO) && (!tvEstEm || agora - tvEstEm > 15000u)) { tvEstEm = agora ? agora : 1; ponte_pedir(TL_ESTADO, "casa.estado", idioma_bcp47(ajustes_idioma())); }
  if (tvCidade[0] && !ponte_espera(TL_CLIMA) && (!tvClimaEm || agora - tvClimaEm > (tvGraus[0] ? 1800000u : 60000u))) tvClimaPedir();
  if (agora - tvAppsEm > 600000u && !ponte_espera(TL_APPS)) { tvAppsEm = agora; ponte_pedir(TL_APPS, "casa.apps", ""); }   // one may have been installed
  if (fase == TV_PAG && (!tvCEm || tvCRev != cat_revisao_conteudo()) && (!tvCEm || agora - tvCEm > 2000u)) {
    tvCEm = agora ? agora : 1; tvCRev = cat_revisao_conteudo();
    if (!tvC) tvC = calloc(TV_CW, sizeof *tvC);
    tvNC = tvC ? cat_copiar_fileira("continue_watching", tvC, TV_CW, NULL) : 0;
    if (tvNC < 0) tvNC = 0;
    for (int i = 0; i < tvNC; ) if (strncmp(tvC[i].imdb, "tt", 2)) { memmove(&tvC[i], &tvC[i + 1], sizeof *tvC * (size_t)(tvNC - i - 1)); tvNC--; } else i++;
  }
}

// --- the page ------------------------------------------------------------------------------
enum { TB_NUVIO = 0, TB_MUSICA, TB_TUBE, TB_ARENA, TB_FOTOS, TB_JOGOS, TB_TODOS, TB_APP };
static struct { int que; const TvApp *a; } tvB[TV_PRESOS + 8]; static int tvNB;
static void tvBlocos(void) {
  int kids = perfil_infantil_ativo(), jogos = 0;
#define MAIS(q, x) do { tvB[tvNB].que = (q); tvB[tvNB++].a = (x); } while (0)
  tvNB = 0;
  for (int i = 0; i < tvNA; i++) jogos += tvA[i].jogo;
  MAIS(TB_NUVIO, NULL);
  if (kids) return;                                     // a child's profile: only what the app itself guards
  MAIS(TB_MUSICA, NULL); MAIS(TB_TUBE, NULL); MAIS(TB_ARENA, NULL);
  for (int i = 0; i < tvNP; i++) { const TvApp *a = tvApp(tvPreso[i]); if (a) MAIS(TB_APP, a); }
  if (tvFotos) MAIS(TB_FOTOS, NULL);
  if (jogos) MAIS(TB_JOGOS, NULL);
  MAIS(TB_TODOS, NULL);
#undef MAIS
}
static void tvCaixa(GfxRect r, float px, unsigned a, unsigned b) { static const float PT[2] = { 0, 1 }; const unsigned c[2] = { a, b }; gfx_degrade(r, px * U, 1, 2, PT, c); gfx_vidro_aro(r, ra(r, px), 1.3f, 1, 1, 1, 0.20f); }
static void tvFoto(const TvApp *a, GfxRect r, float px) {
  GLuint t = a->f[0] ? tex_obter_larg(a->f, r.w) : 0;
  if (a->larga && t) { capa(a->f, r, px, 1.0f); gfx_vidro_aro(r, ra(r, px), 1.2f, 1, 1, 1, 0.16f); return; }
  gfx_cor(r, ra(r, px), 0.13f, 0.14f, 0.18f, 0.94f); gfx_vidro_aro(r, ra(r, px), 1.2f, 1, 1, 1, 0.16f);
  if (t) { float m = r.h * 0.62f; gfx_logo((GfxRect){ r.x + (r.w - m) * 0.5f, r.y + (r.h - m) * 0.5f, m, m }, t, 1.0f); }
  else IC("aj_layout-grid", r.x + r.w * 0.5f - 14.0f * U, r.y + r.h * 0.5f - 14.0f * U, 28.0f * U, C2);
}
static void tvBloco(int k, GfxRect r) {
  static const struct { const char *n, *ic; unsigned a, b; } B[] = {
    { "Nuvio Legacy+", "", 0x1B2150FFu, 0x0C0E1CFFu }, { "LegacyMusic", "aj_music", 0xFF6B8FFFu, 0x7A33FFFFu }, { "LegacyTube", "aj_circle-play", 0xFF5148FFu, 0x9C0F22FFu },
    { "Arena", "aj_trophy", 0xFFAF43FFu, 0xD94A1BFFu }, { "Fotos", "aj_image", 0x35C2A0FFu, 0x146B92FFu }, { "Jogos", "aj_gamepad-2", 0x5979FFFFu, 0x2A2A92FFu }, { "Todos os apps", "aj_layout-grid", 0x4A5364D0u, 0x394150D0u } };
  int q = tvB[k].que, f = emFoco(TI_BLOCO + k);
  const char *n = q == TB_APP ? tvB[k].a->n : q == TB_JOGOS ? i18n("Jogos instalados") : i18n(B[q].n);
  TxtEstilo e;
  if (f) { float g = Q(8); r.x -= g; r.y -= g * 0.6f; r.w += 2 * g; r.h += g * 1.2f; }
  if (q == TB_APP) tvFoto(tvB[k].a, r, 24);
  else {
    tvCaixa(r, 24, B[q].a, B[q].b);
    if (q == TB_NUVIO) { char p[300]; GLuint t; float m = r.h * 0.66f; snprintf(p, sizeof p, "%s/icones-app/original.png", arteDir); if ((t = tex_obter_larg(p, m))) gfx_logo((GfxRect){ r.x + (r.w - m) * 0.5f, r.y + (r.h - m) * 0.5f, m, m }, t, 1.0f); }
    else IC(B[q].ic, r.x + (r.w - Q(60)) * 0.5f, r.y + (r.h - Q(60)) * 0.5f, Q(60), C1);
  }
  if (f) anel(r, 26);
  e = cabe(15, 11, 1, n, r.w);
  TC(e, n, r.x + r.w * 0.5f, r.y + r.h + Q(f ? 14 : 18), r.w, f ? C1 : C2);
  item(TI_BLOCO + k, r);
}
static void tvDesenharCasa(void) {
  char hm[16], p[300];
  time_t a = time(NULL);
  struct tm *l = localtime(&a);
  const ContaPerfil *pf = perfis_item_ativo();
  float x = Q(116), y, w, h;
  GfxRect t = { 0, 0, LW, LH };
  snprintf(p, sizeof p, "%s/p27/noite.jpg", arteDir);
  gfx_cor(t, 0, 0.03f, 0.05f, 0.10f, 1.0f);
  capa(p, t, 0, 1.0f);
  degrade((GfxRect){ 0, LH * 0.42f, LW, LH * 0.58f }, 0.0f, 0.90f);
  tvBlocos();
  // the name, and the capsule at the right
  { TxtEstilo e1 = E(15, 1), e2 = E(15, 0); char q[300]; GLuint m; float d = Q(48), yy = Q(94), w1;
    snprintf(q, sizeof q, "%s/icones-app/original.png", arteDir);
    if ((m = tex_obter_larg(q, d))) gfx_logo((GfxRect){ x, yy - d * 0.5f, d, d }, m, 1.0f);
    w1 = T(e1, "NUVIO", x + d + Q(12), yy - altE(e1) * 0.5f, Q(200), C1); T(e2, "LEGACY+", x + d + Q(20) + w1, yy - altE(e2) * 0.5f, Q(260), C2); }
  { float d = Q(56), xx = LW - Q(128), yy = Q(104), n = tvGraus[0] ? larg(E(15, 1), tvGraus) + Q(64) : tvCidade[0] ? 0.0f : d;
    w = n + 3.0f * d + Q(44); h = Q(78);
    { GfxRect r = { xx + Q(12) - w, yy - h * 0.5f, w, h }; gfx_cor(r, 0.5f, 0.10f, 0.17f, 0.22f, 0.55f); gfx_vidro_aro(r, 0.5f, 1.5f, 1, 1, 1, 0.22f); xx = r.x + Q(18); }
    if (tvGraus[0]) { GfxRect r = { xx, yy - d * 0.5f, n, d }; if (emFoco(TI_CLIMA)) { gfx_cor(r, 0.5f, 1, 1, 1, 0.18f); anel(r, 100); } IC(tvCeuIcone(), xx + Q(10), yy - Q(14), Q(28), C1); T(E(15, 1), tvGraus, xx + Q(48), yy - altE(E(15, 1)) * 0.5f, n, C1); item(TI_CLIMA, r); xx += n; }
    else if (n > 0) { GfxRect r = { xx, yy - d * 0.5f, d, d }; if (emFoco(TI_CLIMA)) { gfx_cor(r, 0.5f, 1, 1, 1, 0.18f); anel(r, 100); } IC("aj_cloud-sun", xx + d * 0.25f, yy - d * 0.25f, d * 0.5f, C1); item(TI_CLIMA, r); xx += d; }
    { const int id[3] = { TI_REDE, TI_CONFIG, TI_PERFIL }; const char *ic[3] = { tvRede == 2 ? "aj_cable" : tvRede ? "aj_wifi" : "aj_wifi-off", "aj_settings", "" };
      for (int i = 0; i < 3; i++, xx += d + Q(4)) { GfxRect r = { xx, yy - d * 0.5f, d, d };
        if (emFoco(id[i])) { gfx_cor(r, 0.5f, 1, 1, 1, 0.18f); anel(r, 100); }
        if (i < 2) IC(ic[i], xx + d * 0.25f, yy - d * 0.25f, d * 0.5f, C1);
        else if (pf) pessoas_avatar((GfxRect){ xx + d * 0.1f, yy - d * 0.4f, d * 0.8f, d * 0.8f }, pf->avatarUrl, pf->nome, 0x4A5568u, E(13, 1), 1.0f);
        item(id[i], r); } } }
  if (l) {
    TxtEstilo e = E(124, 1);
    if (ajustes_relogio_12h()) snprintf(hm, sizeof hm, "%d:%02d", l->tm_hour % 12 ? l->tm_hour % 12 : 12, l->tm_min); else snprintf(hm, sizeof hm, "%02d:%02d", l->tm_hour, l->tm_min);
    y = Q(tvNC ? 196 : 300);
    w = T(e, hm, x - Q(4), y, LW * 0.7f, C1);
    if (ajustes_relogio_12h()) T(E(28, 1), l->tm_hour < 12 ? "AM" : "PM", x + w + Q(14), y + altE(e) * 0.66f, Q(120), C2);
    T(E(24, 0), tvDia, x, y + altE(e) - Q(6), LW * 0.5f, C1);
  }
  // our places and the apps
  { float pw = Q(216), ps = Q(244), y0 = Q(tvNC ? 560 : 740), alvo = tvRolT, k = foco - TI_BLOCO;
    if (foco >= TI_BLOCO && foco < TI_BLOCO + tvNB) { if (k * ps - alvo > LW - 2 * x - pw) alvo = k * ps - (LW - 2 * x - pw); if (k * ps - alvo < 0) alvo = k * ps; }
    alvo = anim_clamp(alvo, 0, fmaxf(0, (float)tvNB * ps - (ps - pw) - (LW - 2 * x)));
    tvRolT = ir(tvRolT, alvo);
    for (int i = 0; i < tvNB; i++) { GfxRect r = { x + (float)i * ps - tvRolT, y0, pw, Q(132) }; if (r.x > LW + ps || r.x + pw < -ps) item(TI_BLOCO + i, r); else tvBloco(i, r); } }
  if (tvNC) {
    float pw = Q(404), ps = Q(432), y0 = Q(842), alvo = tvRolC, k = foco - TI_CW;
    T(E(20, 1), i18n("Continuar assistindo"), x, Q(786), LW * 0.5f, C1);
    if (foco >= TI_CW && foco < TI_CW + tvNC) { if (k * ps - alvo > LW - 2 * x - pw) alvo = k * ps - (LW - 2 * x - pw); if (k * ps - alvo < 0) alvo = k * ps; }
    alvo = anim_clamp(alvo, 0, fmaxf(0, (float)tvNC * ps - (ps - pw) - (LW - 2 * x))); tvRolC = ir(tvRolC, alvo);
    for (int i = 0; i < tvNC; i++) {
      const CatItem *c = &tvC[i];
      GfxRect r = { x + (float)i * ps - tvRolC, y0, pw, Q(196) };
      GLuint lg;
      if (r.x < LW && r.x + r.w > 0) {
        capa(c->backdrop[0] ? c->backdrop : c->poster, r, 18, 1.0f);
        { static const float PT[2] = { 0.35f, 1 }; const unsigned cr[2] = { HEX(5, 7, 11, 0), HEX(5, 7, 11, 0.86f) }; gfx_degrade(r, 18 * U, 0, 2, PT, cr); }
        gfx_vidro_aro(r, ra(r, 18), 1.2f, 1, 1, 1, 0.16f);
        if (c->logo[0] && (lg = tex_obter_larg(c->logo, r.w * 0.45f))) { float as = tex_aspecto(c->logo), lw, lh = r.h * 0.34f; if (as < 0.2f) as = 2; lw = lh * as; if (lw > r.w * 0.5f) { lw = r.w * 0.5f; lh = lw / as; } gfx_logo((GfxRect){ r.x + Q(20), r.y + r.h - Q(32) - lh, lw, lh }, lg, 1.0f); }
        else { TxtEstilo e = cabe(17, 12, 1, c->titulo, r.w - Q(40)); T(e, c->titulo, r.x + Q(20), r.y + r.h - Q(34) - altE(e), r.w - Q(40), C1); }
        barra(r.x + Q(18), r.y + r.h - Q(17), r.w - Q(36), Q(5), (float)c->progresso / 100.0f);
        if (emFoco(TI_CW + i)) anel(r, 20);
      }
      item(TI_CW + i, r);
    }
  }
}
static void tvSegurou(int id) {          // an app held: into the row of the home screen, or out of it
  const TvApp *a = NULL;
  int k;
  if (fase == TV_APPS && id >= TI_APP && id < TI_APP + tvNA) a = &tvA[id - TI_APP];
  else if (fase == TV_PAG && id >= TI_BLOCO && id < TI_BLOCO + tvNB && tvB[id - TI_BLOCO].que == TB_APP) a = tvB[id - TI_BLOCO].a;
  if (!a) return;
  if ((k = tvPresoDe(a->p)) >= 0) { memmove(tvPreso[k], tvPreso[k + 1], sizeof *tvPreso * (size_t)(tvNP - k - 1)); tvNP--; p27_avisar(i18n("Saiu da tela inicial da TV")); }
  else if (tvNP < TV_PRESOS) { snprintf(tvPreso[tvNP++], sizeof *tvPreso, "%s", a->p); p27_avisar(i18n("Agora está na tela inicial da TV")); }
  tvGravar();
}
static void tvDesenharApps(void) {
  float x = x0(), y0, g = Q(28), w = (lar() - 5 * g) / 6.0f, h = w * 9.0f / 16.0f, hl = h + Q(62);
  int n = 0;
  fundo(NULL, 0);
  y0 = topo(i18n("Tela inicial da TV"), i18n(tvSoJogos ? "Jogos instalados" : "Todos os apps"));
  cy0 = y0 - Q(10); cy1 = LH - 54.0f * U;
  gfx_recorte(0, cy0, LW, cy1 - cy0);
  for (int i = 0; i < tvNA; i++) {
    const TvApp *a = &tvA[i];
    GfxRect r;
    if (tvSoJogos && !a->jogo) continue;
    r = (GfxRect){ x + (float)(n % 6) * (w + g), y0 + Q(6) + (float)(n / 6) * hl - rol, w, h }; n++;
    if (r.y < LH && r.y + hl > 0) {
      tvFoto(a, r, 14);
      if (tvPresoDe(a->p) >= 0) { GfxRect s = { r.x + r.w - Q(40), r.y + Q(8), Q(32), Q(32) }; gfx_cor(s, 0.5f, ac[0], ac[1], ac[2], 1); IC("aj_pin", s.x + Q(7), s.y + Q(7), Q(18), cTinta); }
      if (emFoco(TI_APP + i)) anel(r, 16);
      TC(E(14, emFoco(TI_APP + i)), a->n, r.x + w * 0.5f, r.y + h + Q(14), w, emFoco(TI_APP + i) ? C1 : C2);
    }
    item(TI_APP + i, r);
  }
  rolMax = fmaxf(0, (float)((n + 5) / 6) * hl + Q(20) - (cy1 - y0));
  gfx_sem_recorte();
  if (foco >= TI_APP) seguir(cy0 + Q(10), cy1 - Q(50));
  cy0 = 0; cy1 = LH;
  if (!n) T(E(18, 0), i18n(tvNA ? "Nenhum jogo neste aparelho." : "Procurando…"), x, y0 + Q(20), lar(), C2);
  pe(i18n("OK abre · Segure OK para pôr na tela inicial da TV, ou tirar · Voltar"));
}
static void tvDesenharLiga(void) {
  float x = x0(), y0, w = Q(1000), xx, ww, y, h = 66.0f * U;
  char p[300], hm[16];
  time_t a = time(NULL);
  struct tm *l = localtime(&a);
  GfxRect r;
  fundo(NULL, 0);
  y0 = topo(i18n("Ajustes"), i18n("Tela inicial da TV"));
  r = (GfxRect){ x, y0, w, w * 9.0f / 16.0f };
  snprintf(p, sizeof p, "%s/p27/noite.jpg", arteDir); capa(p, r, 26, 1); gfx_vidro_aro(r, ra(r, 26), 1.5f, 1, 1, 1, 0.20f);
  snprintf(hm, sizeof hm, "%02d:%02d", l ? l->tm_hour : 0, l ? l->tm_min : 0);
  T(E(60, 1), hm, r.x + Q(44), r.y + Q(70), w, C1); T(E(16, 0), tvDia, r.x + Q(48), r.y + Q(70) + altE(E(60, 1)), w * 0.6f, C1);
  { static const unsigned K[6][2] = { { 0x1B2150FFu, 0x0C0E1CFFu }, { 0xFF6B8FFFu, 0x7A33FFFFu }, { 0xFF5148FFu, 0x9C0F22FFu }, { 0xFFAF43FFu, 0xD94A1BFFu }, { 0x35C2A0FFu, 0x146B92FFu }, { 0x5979FFFFu, 0x2A2A92FFu } };
    float b = (w - Q(88) - 5 * Q(16)) / 6.0f;
    for (int i = 0; i < 6; i++) tvCaixa((GfxRect){ r.x + Q(44) + (float)i * (b + Q(16)), r.y + r.h - Q(150), b, b * 0.6f }, 14, K[i][0], K[i][1]); }
  P(E(15, 0), i18n("O botão Início do controle abre esta tela, com os seus apps e o que você estava vendo. Em algumas TVs a marca não deixa trocar o botão Início; aí tudo fica como antes."), x, y0 + r.h + Q(24), w, C3, 3);
  xx = x + w + Q(44); ww = LW - x0() - xx; y = y0;
  painel((GfxRect){ xx, y, ww, 5 * h + 20.0f * U }, 24); xx += 10.0f * U; ww -= 20.0f * U; y += 10.0f * U;
  linha(TI_LIGA, xx, y, ww, h, "aj_house", i18n("Usar como tela inicial"), i18n(tvPadrao ? "O botão Início já abre aqui" : tvLigada ? "Falta escolher no Android" : "Desligue aqui quando quiser"), NULL, tvLigada); y += h;
  linha(TI_ESCOLHE, xx, y, ww, h, "aj_settings", i18n("Escolher no Android"), i18n("Abre a pergunta do sistema"), NULL, -1); y += h;
  linha(TI_VER, xx, y, ww, h, "aj_eye", i18n("Ver como fica"), NULL, NULL, -1); y += h;
  linha(TI_CIDADE, xx, y, ww, h, "aj_cloud-sun", i18n("Cidade do tempo"), i18n("Só o lugar vai para o Open-Meteo"), tvCidade[0] ? tvCidade : i18n("Nenhuma"), -1); y += h;
  linha(TI_GRAU, xx, y, ww, h, "aj_gauge", i18n("Graus Fahrenheit"), NULL, NULL, tvF);
  pe(i18n("OK escolhe · Voltar"));
}
static void tvDesenhar(int p) { if (p == 0) { aoSegurar = tvSegurou; tvDesenharCasa(); } else if (p == 1) { aoSegurar = tvSegurou; tvDesenharApps(); } else tvDesenharLiga(); }
static void tvVoltar(int p) {
  if (p == 1) { irPara(TV_PAG, TI_BLOCO + tvNB - 1); return; }
  if (p == 0) { if (!tvDeCasa) irPara(TV_LIGA, TI_VER); else foco = TI_BLOCO; return; }    // the home screen has nothing behind it
  if (tvDeCasa) irPara(TV_PAG, TI_CLIMA); else p27_fechar();
}
static void tvTela(const char *q) { ped.que = P27P_TELA; snprintf(ped.id, sizeof ped.id, "%s", q); }
static void tvCidadeDigitar(void) { digitar(i18n("Cidade do tempo"), i18n("Só o lugar vai para o Open-Meteo"), 60, tvCidade, 0, tvCidadeVeio); }
static void tvAtivar(int p, int id) {
  if (p == 2) {
    if (id == TI_LIGA) { tvAcao(tvLigada ? "casa.desligar" : "casa.ligar", ""); tvLigada = !tvLigada; }
    else if (id == TI_ESCOLHE) tvAcao(tvLigada ? "casa.escolher" : "casa.ligar", "");
    else if (id == TI_VER) irPara(TV_PAG, TI_BLOCO);
    else if (id == TI_CIDADE) tvCidadeDigitar();
    else if (id == TI_GRAU) { tvF = !tvF; tvGraus[0] = 0; tvClimaEm = 0; tvGravar(); }
    return;
  }
  if (id >= TI_APP) { if (id - TI_APP < tvNA) tvAcao("casa.abrir", tvA[id - TI_APP].p); return; }
  if (id >= TI_CW) {
    const CatItem *c = id - TI_CW < tvNC ? &tvC[id - TI_CW] : NULL;
    int s;
    if (!c) return;
    s = !strcmp(c->tipo, "series");
    ped.que = P27P_LINK;
    if (s && c->temporada > 0 && c->episodio > 0) snprintf(ped.url, sizeof ped.url, "nuvio-legacy://play/series/%.20s/%d/%d", c->imdb, c->temporada, c->episodio);
    else snprintf(ped.url, sizeof ped.url, "nuvio-legacy://%s/%s/%.20s", s ? "meta" : "play", s ? "series" : "movie", c->imdb);
    return;
  }
  if (id >= TI_BLOCO) {
    int k = id - TI_BLOCO;
    if (k >= tvNB) return;
    switch (tvB[k].que) {
      case TB_NUVIO: tvTela("inicio"); break;
      case TB_MUSICA: tvTela("musica"); break;
      case TB_TUBE: tvTela("tube"); break;
      case TB_ARENA: tvTela("arena"); break;
      case TB_FOTOS: tvAcao("casa.fotos", ""); break;
      case TB_JOGOS: case TB_TODOS: tvSoJogos = tvB[k].que == TB_JOGOS; irPara(TV_APPS, TI_APP); for (int i = 0; i < tvNA; i++) if (!tvSoJogos || tvA[i].jogo) { foco = TI_APP + i; break; } break;
      case TB_APP: tvAcao("casa.abrir", tvB[k].a->p); break;
      default: break;
    }
    return;
  }
  if (id == TI_CLIMA) { if (perfil_infantil_ativo()) return; irPara(TV_LIGA, TI_CIDADE); }
  else if (id == TI_REDE && !perfil_infantil_ativo()) tvAcao("casa.wifi", "");
  else if (id == TI_CONFIG && !perfil_infantil_ativo()) tvAcao("casa.config", "");
  else if (id == TI_PERFIL) tvTela("perfil");
}
