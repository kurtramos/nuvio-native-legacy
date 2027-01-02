// MY CHANNELS (drawing 8): the person's own 24/7 channels (canalmeu.h) on the wooden television, with
// the line of what comes. Titles are found at TMDB, or taken from what the person watches and keeps.
#include "canalmeu.h"
enum { MC_CASA = P27_CANAIS * 10, MC_POR, MC_ITEMP, MC_CANAL };
enum { ML_BUSCA = 17, ML_DETALHE };                                         // lines of ponte.h
enum { MI_VER = 10, MI_ENCHER, MI_MISTURAR, MI_POR, MI_MAIS, MI_AJUSTAR, MI_BUSCAR, MI_ESQ, MI_DIR, MI_TIRAR, MI_NOME, MI_CRED, MI_APAGAR, MI_ABA = 30, MI_PROG = 40, MI_ACHO = 80 };
typedef struct { char tipo; long tmdb; char imdb[24], tit[120], ano[8], capa[120]; } McAcho;
static McAcho mcA[40]; static int mcNA, mcDaLista, mcBuscando;
static int mcSel, mcItem, mcApaga, mcFeitos;
static McAcho mcFila[MC_ITENS]; static int mcNF, mcFIdx, mcUnico; static char mcFTipo; static Uint32 mcFEm; static int mcAchou;   // titles on their way in
static float mcRol;

static int mcTem(void) { return !perfil_infantil_ativo(); }
static McCanal *mcC(void) { if (mcSel >= canalmeu_n()) mcSel = 0; return canalmeu(mcSel); }
static void mcImg(char *d, size_t n, const char *tam, const char *p) { if (!p[0]) d[0] = 0; else if (p[0] == '/') snprintf(d, n, "https://image.tmdb.org/t/p/%s%s", tam, p); else snprintf(d, n, "%s", p); }
static int mcDoCartao(const CatItem *c, McAcho *a) {
  int s = !strcmp(c->tipo, "series");
  if (strncmp(c->imdb, "tt", 2) || strlen(c->imdb) >= sizeof a->imdb || (!s && strcmp(c->tipo, "movie")) || !c->titulo[0]) return 0;
  memset(a, 0, sizeof *a);
  a->tipo = s ? 's' : 'm'; a->tmdb = c->tmdb > 0 ? c->tmdb : 0;
  snprintf(a->imdb, sizeof a->imdb, "%s", c->imdb); snprintf(a->tit, sizeof a->tit, "%.119s", c->titulo);
  if (strlen(c->poster) < sizeof a->capa) snprintf(a->capa, sizeof a->capa, "%s", c->poster);
  return 1;
}
static int mcJaTem(const McAcho *v, int n, const McAcho *a) { for (int i = 0; i < n; i++) if (v[i].imdb[0] && !strcmp(v[i].imdb, a->imdb)) return 1; return 0; }
// What the person watches and keeps, then what Home shows.
static int mcSeus(McAcho *v, int max, int comHome) {
  CatItem *t = malloc(sizeof *t * 30);
  McAcho a;
  int n = 0, k;
  if (!t) return 0;
  k = cat_copiar_fileira("continue_watching", t, 30, NULL);
  for (int i = 0; i < k && n < max; i++) if (mcDoCartao(&t[i], &a) && !mcJaTem(v, n, &a)) v[n++] = a;
  for (int i = 0; i < cat_n() && n < max; i++) { const CatItem *c = cat_item(i); if (c && (c->naLista || c->naColecao) && mcDoCartao(c, &a) && !mcJaTem(v, n, &a)) v[n++] = a; }
  if (comHome && n < max) { k = cat_copiar_vitrine(t, 30, 4); for (int i = 0; i < k && n < max; i++) if (mcDoCartao(&t[i], &a) && !mcJaTem(v, n, &a)) v[n++] = a; }
  free(t);
  return n;
}
static void mcPedirDetalhe(void) {
  static const char *const B = "https://api.themoviedb.org/3";
  const char *ch = desc_chave_tmdb();
  char u[400], lg[3];
  const McAcho *a;
  if (mcFIdx >= mcNF) return;
  a = &mcFila[mcFIdx]; mcFTipo = a->tipo; mcFEm = SDL_GetTicks();
  snprintf(lg, sizeof lg, "%.2s", desc_tmdb_idioma());
  if (!ch || !ch[0]) { mcNF = 0; p27_avisar(i18n("Falta a chave do TMDB em Ajustes.")); return; }
  if (a->tmdb) snprintf(u, sizeof u, "%s/%s/%ld?api_key=%s&language=%s&append_to_response=external_ids,images&include_image_language=%s,en,null", B, a->tipo == 's' ? "tv" : "movie", a->tmdb, ch, desc_tmdb_idioma(), lg);
  else snprintf(u, sizeof u, "%s/find/%s?external_source=imdb_id&api_key=%s", B, a->imdb, ch);
  ponte_pedir(ML_DETALHE, "GET", u);
}
static void mcPorNaFila(const McAcho *v, int n, int unico) { memcpy(mcFila, v, sizeof *v * (size_t)n); mcNF = n; mcFIdx = 0; mcUnico = unico; mcAchou = 0; mcPedirDetalhe(); }
static void mcDetalheVeio(const char *r) {
  McAcho *a = &mcFila[mcFIdx];
  McCanal *c = mcC();
  McItem it;
  if (r && !a->tmdb) {                                  // the answer of "find": its number, and ask again
    const char *b = js_array(r, NULL, a->tipo == 's' ? "tv_results" : "movie_results");
    long id = b ? (long)js_num(b, js_fim(b), "id", 0) : 0;
    if (id > 0) { a->tmdb = id; mcPedirDetalhe(); return; }
  } else if (r && c && mc_detalhe(r, a->tipo, &it)) {
    mcFeitos++;
    if (mc_por(c, -1, &it, (long long)time(NULL))) { mcAchou++; canalmeu_gravar(); } else mcFIdx = mcNF;
  }
  if (++mcFIdx < mcNF) { mcPedirDetalhe(); return; }
  if (!mcAchou) p27_avisar(i18n(mcUnico ? "Este título ainda não tem nada para passar." : "Não achei títulos agora. Tente de novo."));
  else if (mcUnico) { char s[180]; snprintf(s, sizeof s, i18n("%s entrou no canal"), a->tit); p27_avisar(s); }
  else { char s[80]; snprintf(s, sizeof s, i18n("%d títulos no seu canal"), mcAchou); p27_avisar(s); }
  mcNF = mcFIdx = 0;
}
static void mcPasso(Uint32 agora) {
  char *r;
  if ((r = ponte_pegar(ML_DETALHE))) { if (mcFIdx < mcNF) mcDetalheVeio(r[0] ? r : NULL); free(r); }
  else if (mcFIdx < mcNF && agora - mcFEm > 15000u) { ponte_pedir(ML_DETALHE, "", ""); mcDetalheVeio(NULL); }
  if (fase / 10 != P27_CANAIS) return;
  if ((r = ponte_pegar(ML_BUSCA))) {
    mcBuscando = 0; mcNA = 0;
    for (const char *b = js_array(r, NULL, "results"); b && mcNA < 30; b = js_prox(js_fim(b))) {
      const char *f = js_fim(b);
      McAcho *a = &mcA[mcNA];
      char t[12] = "", d[16] = "";
      memset(a, 0, sizeof *a);
      js_texto(b, f, "media_type", t, sizeof t);
      if (strcmp(t, "movie") && strcmp(t, "tv")) continue;
      a->tipo = t[0] == 't' ? 's' : 'm'; a->tmdb = (long)js_num(b, f, "id", 0);
      js_texto(b, f, a->tipo == 's' ? "name" : "title", a->tit, sizeof a->tit); js_texto(b, f, "poster_path", a->capa, sizeof a->capa); js_texto(b, f, a->tipo == 's' ? "first_air_date" : "release_date", d, sizeof d);
      snprintf(a->ano, sizeof a->ano, "%.4s", d);
      if (a->tmdb && a->tit[0]) mcNA++;
    }
    if (!mcNA) p27_avisar(i18n(r[0] ? "Nada com esse nome." : "Sem resposta. Confira a internet."));
    else if (fase == MC_POR) { foco = MI_ACHO; rol = 0; focarFoco = 1; }
    free(r);
  }
}
static void mcAbrir(void) { mcApaga = 0; mcRol = 0; if (mcSel >= canalmeu_n()) mcSel = 0; irPara(MC_CASA, canalmeu_n() ? MI_VER : MI_MAIS); }
static const char *mcEstado(void) { static char s[40]; int n = canalmeu_n(); if (!n) return ""; snprintf(s, sizeof s, i18n(n == 1 ? "%d canal" : "%d canais"), n); return s; }

// --- drawing -----------------------------------------------------------------------------------
static void mcHora(long long t, char *d, size_t n) {
  time_t z = (time_t)t;
  struct tm *l = localtime(&z);
  d[0] = 0; if (!l) return;
  if (ajustes_relogio_12h()) snprintf(d, n, "%d:%02d %s", l->tm_hour % 12 ? l->tm_hour % 12 : 12, l->tm_min, l->tm_hour < 12 ? "AM" : "PM"); else snprintf(d, n, "%02d:%02d", l->tm_hour, l->tm_min);
}
static void mcQuanto(int seg, char *d, size_t n) { int m = (seg + 59) / 60; if (m >= 60) snprintf(d, n, i18n("%d h %d min"), m / 60, m % 60); else snprintf(d, n, i18n("%d min"), m); }
static void mcTele(float l, float t, float w, const McItem *m) {           // the body w wide; its picture tele.webp is 840 x 660, body at (70,150), 700 wide
  float s = w / 700.0f;
  GfxRect sc = { l + 35.0f * s, t + 42.0f * s, 531.0f * s, 352.0f * s };
  char u[200] = "", a[300];
  GLuint x;
  if (!simples()) gfx_rect((GfxRect){ l + 20 * s, t - 40 * s, w * 0.86f, w * 0.72f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.2f, ac[0], ac[1], ac[2], 0.36f);
  if (m) mcImg(u, sizeof u, "w780", m->fundo);
  if (u[0]) capa(u, sc, 42.0f * s / (U / 1.0f), 1.0f);
  else { gfx_cor(sc, 42.0f * s / sc.h, 0.07f, 0.075f, 0.10f, 1); gfx_luz_canto(sc, 42.0f * s / sc.h, sc.x + sc.w, sc.y, sc.w * 0.8f, ac[0], ac[1], ac[2], 0.35f); IC("aj_tv", sc.x + sc.w * 0.5f - sc.h * 0.13f, sc.y + sc.h * 0.37f, sc.h * 0.26f, C3); }
  lmcaminho_arte("tele", a, sizeof a);
  if ((x = tex_obter_larg(a, 840.0f * s))) gfx_logo((GfxRect){ l - 70.0f * s, t - 150.0f * s, 840.0f * s, 660.0f * s }, x, 1.0f);
}
static float mcNomeArte(const McItem *m, float x, float y, float w, float h, float px) {   // the title's own design, or its name; the bottom
  char u[200];
  GLuint t;
  mcImg(u, sizeof u, "w500", m->logo);
  if (u[0] && (t = tex_obter_larg(u, w))) { float a = tex_aspecto(u), lw, lh = h; if (a < 0.2f) a = 1; lw = h * a; if (lw > w) { lw = w; lh = w / a; } gfx_logo((GfxRect){ x, y + h - lh, lw, lh }, t, 1.0f); return y + h; }
  { TxtEstilo e = cabe(px, px * 0.5f, 1, m->titulo, w); T(e, m->titulo, x, y + h - altE(e), w, C1); }
  return y + h;
}
static float mcBotoes(float x, float y, float w, int vazio) {
  static const struct { int id; const char *s, *ic; } B[] = { { MI_VER, "Assistir meu canal", "aj_play" }, { MI_ENCHER, "Encher sozinho", "aj_wand-sparkles" }, { MI_MISTURAR, "Embaralhar", "aj_shuffle" }, { MI_POR, "Adicionar título", "aj_plus" }, { MI_AJUSTAR, "Ajustar", "aj_pencil" } };
  float bx = x, h = cel() ? 50.0f : 46.0f;
  for (int i = 0; i < 5; i++) {
    const char *s = i18n(B[i].s);
    int cheio = vazio ? B[i].id == MI_ENCHER : B[i].id == MI_VER;
    float px = cel() ? 17.0f : cheio ? 20.0f : 19.0f, bw = larg(E(px, 1), s) + (cheio ? 64.0f : 48.0f) * U + 30.0f * U;
    if (vazio && (B[i].id == MI_VER || B[i].id == MI_MISTURAR)) continue;
    if (B[i].id == MI_ENCHER && mcFIdx < mcNF && !mcUnico) s = i18n("Enchendo…");
    if (cel()) bw = B[i].id == MI_VER || (vazio && cheio) ? w : (w - 10.0f * U) * 0.5f;
    if (bw > w) bw = w;
    if (bx > x && bx + bw > x + w + 1.0f) { bx = x; y += (h + 12.0f) * U; }
    botao(B[i].id, bx, y, bw, h, s, B[i].ic, cheio);
    bx += bw + 10.0f * U;
  }
  return y + h * U;
}
static void mcLinhaTempo(const McCanal *c, float y, float h) {
  McProg p[24];
  long long agora = (long long)time(NULL), t0 = agora - agora % 1800;
  float hora = cel() ? 300.0f * U : Q(470), x = x0(), fx = -1, fw = 0, m = Q(12);
  int n = mc_janela(c, agora, agora + 20 * 3600, p, 24);
  if (!cel()) x = Q(116);
  for (int i = 0; i < n; i++) if (emFoco(MI_PROG + i)) { fx = (float)(p[i].ini - t0) / 3600.0f * hora; fw = (float)(p[i].fim - p[i].ini) / 3600.0f * hora; }
  { float alvo = mcRol, vis = LW - 2.0f * x;
    if (fx >= 0) { if (fx + fminf(fw, vis) > alvo + vis) alvo = fx + fminf(fw, vis) - vis; if (fx < alvo) alvo = fmaxf(0.0f, fx); } else if (foco < MI_PROG) alvo = 0;
    mcRol += (alvo - mcRol) * 0.22f; if (fabsf(alvo - mcRol) < 0.5f) mcRol = alvo; }
  x -= mcRol;
  for (int i = 0; i < 48; i++) { char s[16]; float tx = x + hora * (float)i * 0.5f; if (tx > LW) break; if (tx < -Q(120) || (i % 2 && hora < Q(600))) continue; mcHora(t0 + i * 1800, s, sizeof s); T(E(15, 1), s, tx, y, Q(160), C3); }
  y += cel() ? 28.0f * U : Q(40);
  for (int i = 0; i < n; i++) {
    const McItem *v = &c->v[p[i].idx];
    float a = x + (float)((p[i].ini < t0 ? t0 : p[i].ini) - t0) / 3600.0f * hora, b = x + (float)(p[i].fim - t0) / 3600.0f * hora - m;
    GfxRect r = { a, y, fmaxf(b - a, Q(24)), h };
    char u[200], s[80], z[40];
    if (a > LW + Q(1200)) break;
    if (b > -Q(40) && a < LW) {
      mcImg(u, sizeof u, "w780", v->fundo); capa(u, r, 18, 1.0f);
      gfx_cor(r, ra(r, 18), 0.02f, 0.025f, 0.04f, 0.30f); degrade((GfxRect){ r.x + Q(1), r.y + h * 0.45f, r.w - Q(2), h * 0.55f - Q(14) }, 0.0f, 0.62f);
      if (r.w > Q(110)) {
        float ix = fmaxf(r.x, 0.0f) + Q(20), iw = r.x + r.w - Q(16) - ix;
        if (iw > Q(70)) {
          if (p[i].e) snprintf(z, sizeof z, i18n("T%d:E%d"), p[i].t, p[i].e); else mcQuanto((int)(p[i].fim - p[i].ini), z, sizeof z);
          if (!i) snprintf(s, sizeof s, "%s · %s", z, i18n("no ar")); else snprintf(s, sizeof s, "%s", z);
          mcNomeArte(v, ix, r.y + h * 0.30f, fminf(iw, Q(200)), h * 0.36f, 18);
          T(E(14, 1), s, ix, r.y + h * 0.72f, iw, C1);
        } } }
    if (emFoco(MI_PROG + i)) anel(r, 18);
    item(MI_PROG + i, r);
  }
  { float nx = x + (float)(agora - t0) / 3600.0f * hora; if (nx > 0) gfx_cor((GfxRect){ nx, y + Q(4), Q(3), h + Q(24) }, 0.5f, 1, 1, 1, 0.92f); }
}
static void mcCasa(void) {
  McCanal *c = mcC();
  McProg p;
  long long agora = (long long)time(NULL);
  int ha = c && mc_prog(c, agora, &p), n = canalmeu_n();
  const McItem *m = ha ? &c->v[p.idx] : NULL;
  char f[200] = "", s[200], z[60], q[60];
  float x, y, w, tw;
  aoSegurar = mcSegurou;
  if (m) mcImg(f, sizeof f, "w780", m->fundo);
  fundo(cel() ? NULL : f, 0.35f);
  if (cel()) {
    float y0 = topo(i18n("Ajustes"), i18n("Meus canais"));
    x = x0(); w = lar(); gfx_recorte(0, y0, LW, LH - y0); cy0 = y0; y = y0 - rol;
    tw = fminf(w * 0.92f, 420.0f * U);
  } else { cabeca(Q(116), Q(64), Q(1400), c ? i18n("Guia de TV › Meus canais") : i18n("Guia de TV"), c ? c->nome : i18n("Meus canais"), 47); relogio(); x = Q(860); w = LW - x - Q(90); y = Q(150); tw = Q(566); }
  if (n > 0) {                                                       // one capsule for each channel, and a new one
    float ax = x;
    for (int i = 0; i < n; i++) { const char *nm = canalmeu(i)->nome; float pw = larg(E(cel() ? 15.5f : 17.0f, 1), nm) + 42.0f * U; if (ax > x && ax + pw > x + w) { ax = x; y += 46.0f * U; } aba(&ax, y, MI_ABA + i, nm, i == mcSel); }
    if (n < MC_CANAIS) { if (ax + 40.0f * U > x + w) { ax = x; y += 46.0f * U; } redondo(MI_MAIS, ax, y, (cel() ? 40.0f : 38.0f) * U, "aj_plus", 0); }
    y += 52.0f * U;
  }
  if (cel()) { mcTele(x + (w - tw) * 0.5f, y + tw * 0.20f, tw, m); y += tw * 0.94f; } else mcTele(Q(153), Q(318), tw, m);
  if (!c) {
    P(E(cel() ? 17.0f : 20.0f, 0), i18n("Faça um canal só seu, que passa dia e noite os filmes e séries que você escolher, e fica no Guia de TV como qualquer outro."), x, y + 6.0f * U, w, C2, 5); y += 120.0f * U;
    botao(MI_MAIS, x, y, cel() ? w : 0, 50, i18n("Criar meu canal"), "aj_plus", 1); y += 60.0f * U;
  } else if (!ha) {
    P(E(cel() ? 17.0f : 20.0f, 0), i18n("O canal ainda está vazio. Ele se enche sozinho com o que você assiste e guarda, ou escolha você cada título."), x, y + 6.0f * U, w, C2, 5); y += 120.0f * U;
    y = mcBotoes(x, y, w, 1);
  } else {
    { TxtEstilo b = E(13, 1); float lw, h = 24.0f * U; idioma_maiusc(s, sizeof s, i18n("Ao vivo")); lw = larg(b, s) + 34.0f * U; GfxRect r = { x, y, lw, h };
      gfx_cor(r, ra(r, 7), 0.90f, 0.15f, 0.18f, 1); gfx_cor((GfxRect){ x + 10.0f * U, y + h * 0.5f - 3.0f * U, 6.0f * U, 6.0f * U }, 0.5f, 1, 1, 1, 0.85f); T(b, s, x + 23.0f * U, y + (h - altE(b)) * 0.5f, lw, C1); y += h + 14.0f * U; }
    y = mcNomeArte(m, x, y, fminf(w, Q(520)), cel() ? 62.0f * U : Q(84), 36) + 14.0f * U;
    snprintf(z, sizeof z, i18n("Canal %d"), MC_NUMERO + mcSel);
    { int mins = (int)((p.fim - agora + 59) / 60); char r1[40]; snprintf(r1, sizeof r1, i18n("faltam %d min"), mins); if (p.e) { char ep[24]; snprintf(ep, sizeof ep, i18n("T%d:E%d"), p.t, p.e); snprintf(q, sizeof q, "%s  ·  %s", ep, r1); } else snprintf(q, sizeof q, "%s", r1); }
    snprintf(s, sizeof s, "%s  ·  %s", z, q); T(cabe(17, 12, 1, s, w), s, x, y, w, C1); y += 34.0f * U;
    if (!cel()) { P(E(18, 0), i18n("Passa dia e noite com os seus filmes e séries, e fica no Guia de TV como qualquer outro canal."), x, y, fminf(w, Q(800)), C2, 2); y += 66.0f * U; }
    y = mcBotoes(x, y, w, 0);
  }
  if (cel()) { y += 26.0f * U; if (ha) { mcLinhaTempo(c, y, 104.0f * U); y += 170.0f * U; } rolMax = fmaxf(0.0f, y + rol - LH + 30.0f * U); gfx_sem_recorte(); if (foco < MI_PROG) seguir(cy0 + 10.0f * U, LH - 40.0f * U); cy0 = 0; }
  else { if (ha) mcLinhaTempo(c, Q(740), Q(150));
    snprintf(s, sizeof s, "%s  ·  %s", i18n("OK muda · Segure OK para mover ou tirar"), i18n(c && c->creditos ? "Pula os créditos: sim" : "Pula os créditos: não")); if (ha) T(E(15, 0), s, Q(116), LH - Q(66), LW * 0.8f, C3); }
}
static void mcPor(void) {
  float x = x0(), w = cel() ? lar() : LW - 2.0f * x, y0, y, g = 14.0f * U, pw, ph;
  int c = cel() ? (int)fmaxf(3.0f, w / (118.0f * U)) : 8;
  y0 = 0; fundo(NULL, 0);
  y0 = topo(mcC() ? mcC()->nome : "", i18n("Adicionar título"));
  botao(MI_BUSCAR, x, y0, cel() ? w : Q(620), 48, i18n(mcBuscando ? "Procurando…" : "Procurar um filme ou série"), "aj_search", 0);
  y0 += 64.0f * U;
  T(E(15, 1), i18n(mcDaLista ? "O que você assiste e guarda" : "Encontrados"), x, y0, w, C3); y0 += 30.0f * U;
  gfx_recorte(0, y0 - 6.0f * U, LW, LH - y0 + 6.0f * U); cy0 = y0; cy1 = LH; y = y0 + 4.0f * U - rol;
  pw = (w - g * (float)(c - 1)) / (float)c; ph = pw * 1.5f + 46.0f * U;
  for (int i = 0; i < mcNA; i++) {
    McAcho *a = &mcA[i];
    GfxRect r = { x + (pw + g) * (float)(i % c), y + ph * (float)(i / c), pw, pw * 1.5f };
    char u[200];
    int ja = 0; McCanal *k = mcC();
    if (r.y > LH + ph || r.y + ph < y0 - ph) continue;
    mcImg(u, sizeof u, "w342", a->capa); capa(u, r, 14, 1.0f);
    if (!u[0]) PC(E(13, 1), a->tit, r.x + pw * 0.5f, r.y + pw * 0.6f, pw - 12.0f * U, C1);
    for (int j = 0; k && j < k->n; j++) ja |= a->imdb[0] ? !strcmp(k->v[j].imdb, a->imdb) : k->v[j].tmdb == a->tmdb && k->v[j].tipo == a->tipo;
    if (ja) { GfxRect b = { r.x + pw - 34.0f * U, r.y + 8.0f * U, 26.0f * U, 26.0f * U }; gfx_cor(b, 0.5f, ac[0], ac[1], ac[2], 1); IC("aj_check", b.x + 6.0f * U, b.y + 6.0f * U, 14.0f * U, cTinta); }
    if (emFoco(MI_ACHO + i)) anel(r, 14);
    item(MI_ACHO + i, r);
    T(E(13.5f, 1), a->tit, r.x, r.y + r.h + 7.0f * U, pw, C1); if (a->ano[0]) T(E(12, 0), a->ano, r.x, r.y + r.h + 25.0f * U, pw, C3);
  }
  if (!mcNA) P(E(17, 0), i18n("Procure pelo nome o primeiro título do canal."), x, y + 8.0f * U, w, C2, 3);
  rolMax = fmaxf(0.0f, y + rol + ph * (float)((mcNA + c - 1) / c) - LH + 20.0f * U); gfx_sem_recorte(); seguir(y0 + 6.0f * U, LH - 50.0f * U); cy0 = 0;
}
static void mcUmItem(void) {
  McCanal *c = mcC();
  const McItem *m = &c->v[mcItem];
  char f[200], s[80];
  float x = x0(), w = cel() ? lar() : Q(1000), y, h = 64.0f * U;
  mcImg(f, sizeof f, "w1280", m->fundo); fundo(f, 0.8f);
  y = topo(c->nome, m->titulo);
  snprintf(s, sizeof s, i18n("Lugar %d de %d"), mcItem + 1, c->n); T(E(15, 0), s, x, y, w, C2); y += 34.0f * U;
  painel((GfxRect){ x, y, w, h * 3.0f + 20.0f * U }, 24); y += 10.0f * U; x += 10.0f * U; w -= 20.0f * U;
  linha(MI_ESQ, x, y, w, h, "aj_arrow-left", i18n("Passar mais cedo"), NULL, "", -1); y += h;
  linha(MI_DIR, x, y, w, h, "aj_arrow-right", i18n("Passar mais tarde"), NULL, "", -1); y += h;
  linha(MI_TIRAR, x, y, w, h, "aj_trash-2", i18n("Tirar do canal"), NULL, "", -1);
  pe(i18n("Voltar"));
}
static void mcAjustar(void) {
  McCanal *c = mcC();
  float x = x0(), w = cel() ? lar() : Q(1000), y, h = 64.0f * U;
  fundo(NULL, 0);
  y = topo(i18n("Meus canais"), c->nome);
  painel((GfxRect){ x, y, w, h * 3.0f + 20.0f * U }, 24); y += 10.0f * U; x += 10.0f * U; w -= 20.0f * U;
  linha(MI_NOME, x, y, w, h, "aj_pencil", i18n("Nome do canal"), NULL, c->nome, -1); y += h;
  linha(MI_CRED, x, y, w, h, "aj_skip-forward", i18n("Pular os créditos"), i18n("O próximo programa começa quando os créditos começam."), "", c->creditos); y += h;
  linha(MI_APAGAR, x, y, w, h, "aj_trash-2", i18n(mcApaga ? "OK de novo para apagar" : "Apagar o canal"), NULL, "", -1);
  pe(i18n("Voltar"));
}
static void mcDesenhar(int p) {
  McCanal *c = mcC();
  if (p == MC_POR % 10) mcPor(); else if (p == MC_ITEMP % 10 && c && mcItem < c->n) mcUmItem(); else if (p == MC_CANAL % 10 && c) mcAjustar(); else mcCasa();
}

// --- keys --------------------------------------------------------------------------------------
static void mcNomeVeio(const char *s) { McCanal *c = mcC(); if (s[0] && c) { snprintf(c->nome, sizeof c->nome, "%.59s", s); canalmeu_gravar(); } }
static void mcNovoVeio(const char *s) { int i = s[0] ? canalmeu_criar(s) : -1; if (i >= 0) { mcSel = i; mcRol = 0; irPara(MC_CASA, MI_ENCHER); } }
static void mcBuscou(const char *s) {
  const char *ch = desc_chave_tmdb();
  char q[300], u[500]; size_t k = 0;
  if (!s[0] || !ch || !ch[0]) return;
  for (; *s && k + 4 < sizeof q; s++) { unsigned char c = (unsigned char)*s; if (isalnum(c)) q[k++] = (char)c; else k += (size_t)snprintf(q + k, sizeof q - k, "%%%02X", c); }
  q[k] = 0;
  snprintf(u, sizeof u, "https://api.themoviedb.org/3/search/multi?api_key=%s&language=%s&query=%s", ch, desc_tmdb_idioma(), q);
  mcBuscando = 1; mcDaLista = 0; ponte_pedir(ML_BUSCA, "GET", u);
}
static int mcProgDe(int id) {                                           // the place in the list of a block of the line
  McCanal *c = mcC();
  McProg p[24];
  long long t = (long long)time(NULL);
  int n = c ? mc_janela(c, t, t + 20 * 3600, p, 24) : 0, i = id - MI_PROG;
  return i >= 0 && i < n ? p[i].idx : -1;
}
static void mcSegurou(int id) { int i = mcProgDe(id); if (i >= 0) { mcItem = i; irPara(MC_ITEMP, MI_ESQ); } else if (id >= MI_ABA && id < MI_ABA + canalmeu_n()) { mcSel = id - MI_ABA; mcApaga = 0; irPara(MC_CANAL, MI_NOME); } }
static void mcVoltar(int p) {
  mcApaga = 0;
  if (p) { irPara(MC_CASA, p == MC_POR % 10 ? MI_POR : p == MC_CANAL % 10 ? MI_AJUSTAR : MI_VER); return; }
  if (!cel() && foco >= MI_PROG) { foco = MI_VER; return; }
  p27_fechar();
}
static void mcAtivar(int p, int id) {
  McCanal *c = mcC();
  long long t = (long long)time(NULL);
  (void)p;
  if (id != MI_APAGAR) mcApaga = 0;
  if (id >= MI_ACHO) { int i = id - MI_ACHO; if (i < mcNA && mcFIdx >= mcNF) { p27_avisar(i18n("Adicionando…")); mcPorNaFila(&mcA[i], 1, 1); } return; }
  if (id >= MI_PROG) { int i = mcProgDe(id); if (i >= 0) { mcItem = i; irPara(MC_ITEMP, MI_ESQ); } return; }
  if (id >= MI_ABA) { if (id - MI_ABA < canalmeu_n()) { if (mcSel == id - MI_ABA) { irPara(MC_CANAL, MI_NOME); return; } mcSel = id - MI_ABA; mcRol = 0; } return; }
  if (id == MI_MAIS) { digitar(i18n("Nome do canal"), i18n("Como ele aparece no guia"), 40, canalmeu_n() ? "" : i18n("Meu canal"), 0, mcNovoVeio); return; }
  if (!c) return;
  switch (id) {
    case MI_VER: memset(&ped, 0, sizeof ped); if (canalmeu_ligar(mcSel, ped.url, sizeof ped.url)) ped.que = P27P_LINK; break;
    case MI_ENCHER: {
      McAcho v[MC_ITENS], b[MC_ITENS];
      int n = mcFIdx < mcNF ? 0 : mcSeus(v, 16, 1), k = 0;
      if (mcFIdx < mcNF) break;
      for (int i = 0; i < n; i++) { int ja = 0; for (int j = 0; j < c->n; j++) ja |= !strcmp(c->v[j].imdb, v[i].imdb); if (!ja) b[k++] = v[i]; }
      if (!k) { p27_avisar(i18n("Tudo o que você guarda já está no canal.")); break; }
      for (int i = k - 1; i > 0; i--) { int j = (int)((SDL_GetTicks() / 7u + (unsigned)i * 2654435761u) % (unsigned)(i + 1)); McAcho z = b[i]; b[i] = b[j]; b[j] = z; }
      p27_avisar(i18n("Enchendo…")); mcPorNaFila(b, k, 0);
    } break;
    case MI_MISTURAR: mc_misturar(c, SDL_GetTicks(), t); canalmeu_gravar(); p27_avisar(i18n("Nova ordem. O que está no ar continua.")); break;
    case MI_POR: mcNA = mcSeus(mcA, 32, 0); mcDaLista = 1; irPara(MC_POR, MI_BUSCAR); break;
    case MI_AJUSTAR: irPara(MC_CANAL, MI_NOME); break;
    case MI_BUSCAR: digitar(i18n("Procurar um filme ou série"), i18n("O nome do título"), 80, "", 0, mcBuscou); break;
    case MI_ESQ: case MI_DIR: { int j = mcItem + (id == MI_DIR ? 1 : -1); if (j < 0 || j >= c->n) break; mc_mover(c, mcItem, j - mcItem, t); mcItem = j; canalmeu_gravar(); } break;
    case MI_TIRAR: mc_tirar(c, mcItem, t); canalmeu_gravar(); irPara(MC_CASA, c->n ? MI_VER : MI_ENCHER); break;
    case MI_NOME: digitar(i18n("Nome do canal"), i18n("Como ele aparece no guia"), 40, c->nome, 0, mcNomeVeio); break;
    case MI_CRED: c->creditos = !c->creditos; canalmeu_gravar(); break;
    case MI_APAGAR: if (!mcApaga) { mcApaga = 1; break; } canalmeu_apagar(mcSel); mcSel = 0; mcApaga = 0; irPara(MC_CASA, canalmeu_n() ? MI_VER : MI_MAIS); break;
    default: break;
  }
}
