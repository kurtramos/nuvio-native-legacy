// MY FILES (drawing 7): the person's own videos, from a USB stick, this device, a folder or a
// home server (ArquivosApp.kt), as a library: posters, seasons and where they stopped.
#include "arquivos.h"
#include "catalogo.h"
#include "descoberta.h"
#include "nasrede.h"
#include "player.h"
enum { AR_CASA = P27_ARQUIVOS * 10, AR_SERIE, AR_POR, AR_FONTE };
enum { AL_FONTES = 12, AL_VARRER, AL_OBRA, AL_ACAO, AL_IMDB };               // lines of ponte.h
enum { AI_MAIS = 10, AI_PERMITIR, AI_PASTA, AI_NAS, AI_MAO, AI_PRIVADA, AI_TIRA, AI_RELER, AI_FONTE = 20, AI_ACHADO = 34, AI_OBRA = 100 };
#define AR_FMAX 12
static struct { char id[40], tipo[12], nome[80], onde[400]; double total, livre; int privada; } arF[AR_FMAX];
static int arNF, arSel, arPermitido = 1, arObra, arPede = -1, arTira, arVarreu, arNasN, arNasVivo;
static ArqLista arL;
static char arErro[24], arDe[40], arCab[500], arToca[24], arNovoSrv[3][200];
static Uint32 arGuardaEm;
static NasRede arNas[6];
static struct { unsigned id; float pos, dur; } arPos[300]; static int arNPos = -1;
static struct { int v, t, e; char cab[500]; Uint32 desde; } arEspera = { -1, 0, 0, "", 0 };

static int arTem(void) { return ponte_existe() && !perfil_infantil_ativo(); }
static const char *arTipoTxt(const char *t) { return !strcmp(t, "usb") ? "USB" : !strcmp(t, "servidor") ? i18n("Servidor da casa") : !strcmp(t, "pasta") ? i18n("Pasta") : i18n("Este aparelho"); }
static const char *arNomeF(int i) { return arF[i].nome[0] ? arF[i].nome : !strcmp(arF[i].tipo, "usb") ? i18n("Pendrive USB") : i18n("Este aparelho"); }
static const char *arErroTxt(const char *e) {
  return i18n(!strcmp(e, "seletor") ? "Este aparelho não tem como escolher pastas." : !strcmp(e, "recusou") ? "O servidor recusou. Confira o usuário, a senha e a pasta." : !strcmp(e, "sumiu") ? "Este lugar não está mais aqui. Conecte de novo." : !strcmp(e, "permissao") ? "Falta a permissão para ver os vídeos." : "O servidor não respondeu. Confira o endereço.");
}
// Where each video stopped, by a number made from its address: no names are kept.
static void arPosLer(void) {
  char *t;
  arNPos = 0;
  if (!(t = dados_ler("arquivos-pos.txt"))) return;
  for (char *l = t; *l && arNPos < 300; ) { if (sscanf(l, "%x %f %f", &arPos[arNPos].id, &arPos[arNPos].pos, &arPos[arNPos].dur) == 3) arNPos++; if (!(l = strchr(l, '\n'))) break; l++; }
  free(t);
}
static float arPct(unsigned id, float *pos) { if (arNPos < 0) arPosLer(); for (int i = 0; i < arNPos; i++) if (arPos[i].id == id) { if (pos) *pos = arPos[i].pos; return arPos[i].dur > 1 ? arPos[i].pos / arPos[i].dur : 0; } if (pos) *pos = 0; return 0; }
static void arPosPor(unsigned id, float pos, float dur) {
  char *t; size_t k = 0;
  int i = 0;
  if (arNPos < 0) arPosLer();
  while (i < arNPos && arPos[i].id != id) i++;
  if (i == arNPos) { if (arNPos == 300) i = 299; else arNPos++; }
  memmove(&arPos[1], &arPos[0], sizeof *arPos * (size_t)i);          // the last one first
  arPos[0].id = id; arPos[0].pos = pos; arPos[0].dur = dur;
  if (!(t = malloc(300 * 40))) return;
  t[0] = 0;
  for (int j = 0; j < arNPos; j++) k += (size_t)snprintf(t + k, 300 * 40 - k, "%x %.0f %.0f\n", arPos[j].id, arPos[j].pos, arPos[j].dur);
  dados_gravar_leve("arquivos-pos.txt", t); free(t);
}
// The posters already found, for the next time: key, number at TMDB, title, year, poster, backdrop, IMDb.
static void arObrasLer(void) {
  char *t = dados_ler("arquivos-obras.txt");
  if (!t) return;
  for (char *l = t; l && *l; ) {
    char *f = strchr(l, '\n'), *c[7] = { 0 }; int k = 0;
    if (f) *f = 0;
    for (char *p = l; p && k < 7; ) { c[k++] = p; if ((p = strchr(p, '\t'))) *p++ = 0; }
    if (k == 7) for (int i = 0; i < arL.no; i++) if (arL.o[i].estado == ARQ_NOVA && !strcmp(arL.o[i].chave, c[0])) {
      ArqObra *o = &arL.o[i];
      o->tmdb = atoi(c[1]); o->estado = o->tmdb ? ARQ_ACHADA : ARQ_NADA;
      if (o->tmdb) { snprintf(o->titulo, sizeof o->titulo, "%s", c[2]); o->ano = atoi(c[3]); snprintf(o->poster, sizeof o->poster, "%s", c[4]); snprintf(o->fundo, sizeof o->fundo, "%s", c[5]); snprintf(o->imdb, sizeof o->imdb, "%s", c[6]); }
    }
    l = f ? f + 1 : NULL;
  }
  free(t);
}
static void arObraGuardar(const ArqObra *o) {
  char *t = dados_ler("arquivos-obras.txt"), *n, l[600];
  int a = snprintf(l, sizeof l, "%s\t%d\t%s\t%d\t%s\t%s\t%s\n", o->chave, o->tmdb, o->titulo, o->ano, o->poster, o->fundo, o->imdb);
  size_t k = strlen(o->chave), z = t ? strlen(t) : 0;
  if (a <= 0 || (size_t)a >= sizeof l || !(n = malloc(z + (size_t)a + 1))) { free(t); return; }
  memcpy(n, l, (size_t)a + 1);
  { size_t w = (size_t)a; int c = 0;
    for (char *p = t; p && *p && c < 900; c++) { char *f = strchr(p, '\n'); size_t m = f ? (size_t)(f - p) + 1 : strlen(p); if (strncmp(p, o->chave, k) || p[k] != '\t') { memcpy(n + w, p, m); w += m; } p = f ? f + 1 : NULL; }
    n[w] = 0; }
  dados_gravar_leve("arquivos-obras.txt", n);
  free(t); free(n);
}
static void arFontesPedir(void) { ponte_pedir(AL_FONTES, "arq.fontes", ""); }
static void arVarrer(int i) {
  if (i < 0 || i >= arNF) return;
  arSel = i; arErro[0] = 0; arPede = -1; arObra = 0; arVarreu = 0;
  ponte_pedir(AL_OBRA, "", "");
  arq_soltar(&arL); snprintf(arDe, sizeof arDe, "%s", arF[i].id); arCab[0] = 0;
  ponte_pedir(AL_VARRER, "arq.varrer", arF[i].id);
}
static void arAchou(const char *r) {       // the answer of TMDB about arL.o[arPede]
  ArqObra *o = &arL.o[arPede];
  const char *b = js_array(r, NULL, "results");
  arPede = -1;
  if (!r[0]) { o->estado = ARQ_NADA; return; }                            // no network: asked again another day
  o->estado = ARQ_NADA;
  if (b) {
    const char *f = js_fim(b);
    char d[16] = "";
    o->tmdb = js_int(b, f, "id", 0);
    js_texto(b, f, o->tipo == 's' ? "name" : "title", o->titulo, sizeof o->titulo);
    js_texto(b, f, "poster_path", o->poster, sizeof o->poster); js_texto(b, f, "backdrop_path", o->fundo, sizeof o->fundo);
    js_texto(b, f, o->tipo == 's' ? "first_air_date" : "release_date", d, sizeof d); if (d[0]) o->ano = atoi(d);
    if (o->tmdb) o->estado = ARQ_ACHADA;
  }
  arObraGuardar(o);
}
static void arPedirObra(void) {            // one at a time, those on the screen first
  static const char *const B = "https://api.themoviedb.org/3/search/";
  const char *ch = desc_chave_tmdb();
  int m = -1, de = foco >= AI_OBRA && fase == AR_CASA ? foco - AI_OBRA : 0;
  if (arPede >= 0 || !arL.no || !ch || !ch[0] || arSel >= arNF || arF[arSel].privada) return;
  for (int k = 0; k < arL.no && m < 0; k++) { int i = (de + k) % arL.no; if (arL.o[i].estado == ARQ_NOVA) m = i; }
  if (m < 0) return;
  { ArqObra *o = &arL.o[m];
    char q[440], u[800], a[24] = ""; size_t k = 0;
    for (const char *s = o->titulo; *s && k + 4 < sizeof q; s++) { unsigned char c = (unsigned char)*s; if (isalnum(c)) q[k++] = (char)c; else k += (size_t)snprintf(q + k, sizeof q - k, "%%%02X", c); }
    q[k] = 0;
    if (o->ano) snprintf(a, sizeof a, "&%s=%d", o->tipo == 's' ? "first_air_date_year" : "year", o->ano);
    snprintf(u, sizeof u, "%s%s?api_key=%s&language=%s%s&query=%s", B, o->tipo == 's' ? "tv" : "movie", ch, desc_tmdb_idioma(), a, q);
    o->estado = ARQ_INDO; arPede = m; ponte_pedir(AL_OBRA, "GET", u); }
}
static void arTocar(int i) {
  const ArqVideo *v;
  const ArqObra *o;
  if (i < 0 || i >= arL.nv) return;
  v = &arL.v[i]; o = &arL.o[v->obra];
  if (o->tmdb && !o->imdb[0] && arEspera.v != i) {          // its IMDb number first: the progress of the account hangs on it
    char u[300];
    const char *ch = desc_chave_tmdb();
    if (ch && ch[0]) { snprintf(u, sizeof u, "https://api.themoviedb.org/3/%s/%d/external_ids?api_key=%s", o->tipo == 's' ? "tv" : "movie", o->tmdb, ch); arEspera.v = i; arEspera.desde = SDL_GetTicks(); ponte_pedir(AL_IMDB, "GET", u); p27_avisar(i18n("Abrindo…")); return; }
  }
  arEspera.v = -1;
  memset(&ped, 0, sizeof ped);
  ped.que = P27P_VIDEO;
  if (o->imdb[0]) snprintf(ped.id, sizeof ped.id, "%s", o->imdb); else snprintf(ped.id, sizeof ped.id, "dv:9%09u", v->id % 1000000000u);   // private: an id that never leaves the TV
  snprintf(ped.tipo, sizeof ped.tipo, "%s", o->tipo == 's' && o->imdb[0] ? "series" : "movie");
  ped.t = v->n.e > 0 ? v->n.t : 0; ped.e = v->n.e;
  if (v->n.e > 0 && !o->imdb[0]) snprintf(ped.titulo, sizeof ped.titulo, "%s %dx%02d", o->titulo, v->n.t, v->n.e); else snprintf(ped.titulo, sizeof ped.titulo, "%s", o->titulo);
  snprintf(ped.sub, sizeof ped.sub, "%s", arSel < arNF ? arNomeF(arSel) : "");
  if (o->fundo[0]) snprintf(ped.capa, sizeof ped.capa, "https://image.tmdb.org/t/p/w1280%s", o->fundo);
  snprintf(ped.url, sizeof ped.url, "%s", v->url);
  snprintf(ped.cab, sizeof ped.cab, "%s", arCab);
  { float p; arPct(v->id, &p); ped.ini = p; }
  snprintf(arToca, sizeof arToca, "%s|%x", ped.id[0] == 'd' ? "d" : "t", v->id); arGuardaEm = SDL_GetTicks();
}
static int SDLCALL arNasFio(void *u) { static NasRede n[6]; int k = nasrede_procurar(n, 6); (void)u; memcpy(arNas, n, sizeof arNas); SDL_MemoryBarrierRelease(); arNasN = k; arNasVivo = 0; return 0; }
static void arPasso(Uint32 agora) {
  char *r;
  if (arToca[0] && agora - arGuardaEm > 5000u) {              // where the file that plays is now
    arGuardaEm = agora;
    if (player_aberto()) { float p = player_posicao_seg(), d = player_duracao_seg(); if (d > 60.0f && p > 20.0f) arPosPor((unsigned)strtoul(arToca + 2, NULL, 16), p > d * 0.95f ? 0.0f : p, d); }
    else if (agora > 1) { static int fora; if (++fora > 4) { arToca[0] = 0; fora = 0; } }
  }
  if (fase / 10 != P27_ARQUIVOS) return;
  if ((r = ponte_pegar(AL_FONTES))) {
    char antes[40]; int novo = -1;
    snprintf(antes, sizeof antes, "%s", arDe); arNF = 0; arPermitido = strstr(r, "\"permitido\":false") == NULL;
    for (const char *b = js_array(r, NULL, "itens"); b && arNF < AR_FMAX; b = js_prox(js_fim(b))) {
      const char *f = js_fim(b), *z;
      memset(&arF[arNF], 0, sizeof arF[0]);
      js_texto(b, f, "id", arF[arNF].id, sizeof arF[0].id); js_texto(b, f, "tipo", arF[arNF].tipo, sizeof arF[0].tipo); js_texto(b, f, "nome", arF[arNF].nome, sizeof arF[0].nome); js_texto(b, f, "onde", arF[arNF].onde, sizeof arF[0].onde);
      arF[arNF].total = js_num(b, f, "total", 0); arF[arNF].livre = js_num(b, f, "livre", 0);
      z = strstr(b, "\"privada\":true"); arF[arNF].privada = z && z < f;
      if (!strcmp(arF[arNF].id, antes)) novo = arNF;
      arNF++;
    }
    free(r);
    if (novo >= 0) arSel = novo;
    else if (arNF) { int u = 0; for (int i = arNF - 1; i >= 0; i--) if (!strcmp(arF[i].tipo, "usb")) u = i; arVarrer(u); if (fase == AR_CASA) foco = AI_FONTE + u; }   // the stick first
  }
  if ((r = ponte_pegar(AL_VARRER))) {
    js_texto_raiz(r, "erro", arErro, sizeof arErro); arVarreu = 1;
    if (!arErro[0]) { arq_ler(r, &arL); if (arSel < arNF && !arF[arSel].privada) arObrasLer(); }
    free(r);
    if (arSel < arNF && !strcmp(arF[arSel].tipo, "servidor")) { char *c = ponte("arq.cabecalho", arF[arSel].id); if (c && c[0] && strcmp(c, "{}")) snprintf(arCab, sizeof arCab, "Authorization: %s", c); free(c); }
  }
  if ((r = ponte_pegar(AL_OBRA))) { if (arPede >= 0 && arPede < arL.no) arAchou(r); arPede = -1; free(r); }
  arPedirObra();
  if ((r = ponte_pegar(AL_IMDB))) {
    int i = arEspera.v;
    if (i >= 0 && i < arL.nv) { ArqObra *o = &arL.o[arL.v[i].obra]; js_texto_raiz(r, "imdb_id", o->imdb, sizeof o->imdb); if (o->imdb[0]) arObraGuardar(o); arTocar(i); }
    free(r);
  } else if (arEspera.v >= 0 && agora - arEspera.desde > 6000u) { int i = arEspera.v; ponte_pedir(AL_IMDB, "", ""); arTocar(i); }
  if ((r = ponte_pegar(AL_ACAO))) {
    char e[24] = "", id[40] = "";
    js_texto_raiz(r, "erro", e, sizeof e); js_texto_raiz(r, "id", id, sizeof id);
    if (e[0]) p27_avisar(arErroTxt(e));
    if (id[0]) { arDe[0] = 0; snprintf(arDe, sizeof arDe, "%s", id); irPara(AR_CASA, AI_FONTE); p27_avisar(i18n("Pasta adicionada")); arFontesPedir(); arErro[0] = 0; arVarreu = 0; arq_soltar(&arL); ponte_pedir(AL_VARRER, "arq.varrer", id); }
    free(r);
  }
  { static Uint32 olhou;                   // the picker and the sticks put in or taken out
    if (agora - olhou > 1500u) { static int vez; olhou = agora; if (!ponte_espera(AL_ACAO)) ponte_pedir(AL_ACAO, "arq.veio", ""); if (++vez % 3 == 0 && fase == AR_CASA && !ponte_espera(AL_FONTES)) arFontesPedir(); } }
}
static void arAbrir(void) { arTira = 0; irPara(AR_CASA, AI_FONTE + arSel); ponte_pedir(AL_ACAO, "arq.pedir", ""); arFontesPedir(); if (arSel < arNF) arVarrer(arSel); }

// --- drawing ---------------------------------------------------------------------------------
static void arCartaoFonte(int i, GfxRect r) {
  char s[120], a[300];
  const char *arte = !strcmp(arF[i].tipo, "usb") ? "c_usb" : !strcmp(arF[i].tipo, "servidor") ? "c_server" : "c_tv";
  float tx = r.x + r.w * 0.44f, lim = r.x + r.w - tx - Q(20);
  GLuint t;
  painel(r, 26);
  if (i == arSel) gfx_cor(r, ra(r, 26), ac[0], ac[1], ac[2], 0.16f);
  lmcaminho_arte(arte, a, sizeof a);
  if ((t = tex_obter_larg(a, r.h))) { float w = fminf(r.w * 0.42f, r.h * 0.95f), asp = tex_aspecto(a); if (asp < 0.2f) asp = 1; gfx_logo((GfxRect){ r.x + r.w * 0.22f - w * 0.5f, r.y + (r.h - w / asp) * 0.5f, w, w / asp }, t, 1.0f); }
  { TxtEstilo e = cabe(22, 14, 1, arNomeF(i), lim); float y = r.y + r.h * 0.5f - altE(e) - Q(4);
    T(e, arNomeF(i), tx, y, lim, C1);
    if (i == arSel && arVarreu && !arErro[0]) { char n[60]; snprintf(n, sizeof n, i18n(arL.nv == 1 ? "%d vídeo" : "%d vídeos"), arL.nv); snprintf(s, sizeof s, "%s · %s", n, arTipoTxt(arF[i].tipo)); } else snprintf(s, sizeof s, "%s", arTipoTxt(arF[i].tipo));
    T(E(14, 0), s, tx, y + altE(e) + Q(2), lim, C3);
    if (arF[i].total > 0) barra(tx, y + altE(e) + Q(36), lim, Q(6), (float)(1.0 - arF[i].livre / arF[i].total)); }
  if (arF[i].privada) IC("aj_lock", r.x + r.w - Q(44), r.y + Q(18), Q(22), C2);
  if (emFoco(AI_FONTE + i)) anel(r, 26);
  item(AI_FONTE + i, r);
}
static void arPoster(int i, float x, float y, float w) {
  const ArqObra *o = &arL.o[i];
  GfxRect r = { x, y, w, w * 1.5f };
  char u[160], s[60];
  TxtEstilo a = E(cel() ? 14.0f : 15.5f, 1);
  float pct = 0;
  if (o->poster[0]) snprintf(u, sizeof u, "https://image.tmdb.org/t/p/w342%s", o->poster); else u[0] = 0;
  capa(u, r, 18, 1.0f);
  if (!u[0]) { IC(o->tipo == 's' ? "aj_tv" : "aj_film", x + w * 0.38f, y + w * 0.42f, w * 0.24f, C3); PC(E(14, 1), o->titulo, x + w * 0.5f, y + w * 0.82f, w - Q(24), C1); }
  gfx_vidro_aro(r, ra(r, 18), 1.3f, 1, 1, 1, 0.14f);
  if (o->alt >= 720) { const char *q = o->alt >= 2160 ? "4K" : "HD"; TxtEstilo e = E(12.5f, 1); float lw = larg(e, q) + Q(18); GfxRect c = { x + w - lw - Q(10), y + r.h - Q(42), lw, Q(30) }; gfx_cor(c, 0.25f, 0.05f, 0.055f, 0.07f, 0.88f); T(e, q, c.x + Q(9), c.y + (c.h - altE(e)) * 0.5f, lw, C1); }
  for (int k = o->prim; k < o->prim + o->n && pct <= 0.0f; k++) pct = arPct(arL.v[k].id, NULL);
  if (pct > 0.01f) barra(x + Q(12), y + r.h - Q(10), w - Q(24), Q(5), pct);
  if (emFoco(AI_OBRA + i)) anel(r, 18);
  item(AI_OBRA + i, r);
  T(a, o->titulo, x, y + r.h + Q(12), w, C1);
  if (o->tipo == 's') snprintf(s, sizeof s, i18n(o->n == 1 ? "%d episódio" : "%d episódios"), o->n); else if (o->ano) snprintf(s, sizeof s, "%d", o->ano); else s[0] = 0;
  T(E(13, 0), s, x, y + r.h + Q(12) + altE(a), w, C3);
}
static void arVazio(float x, float y, float w) {
  const char *s = arErro[0] ? arErroTxt(arErro) : !arVarreu ? i18n("Procurando vídeos…") : i18n("Nenhum vídeo neste lugar.");
  P(E(18, 0), s, x, y, w, C2, 3);
  if (!arPermitido) botao(AI_PERMITIR, x, y + 60.0f * U, 0, 48, i18n("Permitir ver os vídeos"), "aj_lock", 1);
}
static void arCasa(void) {
  char f[160] = "", t[140];
  int o = foco >= AI_OBRA && foco - AI_OBRA < arL.no ? foco - AI_OBRA : -1;
  if (o >= 0 && arL.o[o].fundo[0]) snprintf(f, sizeof f, "https://image.tmdb.org/t/p/w780%s", arL.o[o].fundo);
  aoSegurar = arSegurou;
  fundo(f, 0.85f);
  { float x = cel() ? x0() : Q(160), w = cel() ? lar() : LW - Q(300), y0, y, h = cel() ? 96.0f * U : Q(200), g = cel() ? 12.0f * U : Q(28), cw;
    int c = cel() ? (int)fmaxf(2.0f, w / (150.0f * U)) : 7, n = arNF + 1, cf = cel() ? (w > 520.0f * U ? 2 : 1) : n > 3 ? 4 : 3;
    if (cel()) y0 = topo(i18n("Ajustes"), i18n("Meus arquivos")); else { cabeca(x, Q(70), w, i18n("Biblioteca"), i18n("Meus arquivos"), 46); relogio(); y0 = Q(190); }
    gfx_recorte(0, y0, LW, LH - y0); cy0 = y0; cy1 = LH;
    y = y0 + Q(14) - rol;
    cw = (w - g * (float)(cf - 1)) / (float)cf;
    for (int i = 0; i < n; i++) {
      GfxRect r = { x + (cw + g) * (float)(i % cf), y + (h + g) * (float)(i / cf), cw, h };
      if (i < arNF) { arCartaoFonte(i, r); continue; }
      gfx_cor(r, ra(r, 26), 1, 1, 1, 0.035f); gfx_vidro_aro(r, ra(r, 26), 1.5f, 1, 1, 1, 0.22f);
      IC("aj_folder-input", r.x + Q(44), r.y + r.h * 0.5f - Q(22), Q(44), C1);
      T(cabe(21, 13, 1, i18n("Adicionar uma pasta"), r.w - Q(130)), i18n("Adicionar uma pasta"), r.x + Q(112), r.y + r.h * 0.5f - Q(30), r.w - Q(130), C1);
      T(E(14, 0), i18n("Pendrive, computador ou servidor"), r.x + Q(112), r.y + r.h * 0.5f + Q(6), r.w - Q(130), C3);
      if (emFoco(AI_MAIS)) anel(r, 26);
      item(AI_MAIS, r);
    }
    y += (h + g) * (float)((n + cf - 1) / cf) + Q(24);
    if (arSel < arNF) { snprintf(t, sizeof t, i18n("Em %s"), arNomeF(arSel)); T(E(21, 1), t, x, y, w, C1); } y += Q(58);
    if (!arL.no) { arVazio(x, y, w); y += 130.0f * U; }
    else {
      float pg = cel() ? 12.0f * U : Q(24), pw = (w - pg * (float)(c - 1)) / (float)c, ph = pw * 1.5f + Q(104);
      for (int i = 0; i < arL.no; i++) { float py = y + ph * (float)(i / c); if (py > LH + ph) break; if (py + ph < y0 - ph) { i += c - 1; continue; } arPoster(i, x + (pw + pg) * (float)(i % c), py, pw); }
      y += ph * (float)((arL.no + c - 1) / c);
    }
    rolMax = fmaxf(0.0f, y + rol - LH + Q(70)); gfx_sem_recorte();
    if (foco >= AI_FONTE || foco == AI_MAIS) seguir(y0 + (foco >= AI_OBRA ? Q(60) : Q(20)), LH - Q(120));
    cy0 = 0; cy1 = LH;
    if (!cel()) { degrade((GfxRect){ 0, LH - Q(90), LW, Q(90) }, 0.0f, 0.95f); T(E(14, 0), i18n("Segure OK num lugar para torná-lo privado: nenhum nome sai da TV."), x, LH - Q(50), w, C3); } }
}
static void arSerie(void) {
  const ArqObra *o = &arL.o[arObra];
  char f[160] = "";
  float x, w, y, y0, h = 62.0f * U;
  if (o->fundo[0]) snprintf(f, sizeof f, "https://image.tmdb.org/t/p/w1280%s", o->fundo);
  fundo(f, 0.9f);
  y0 = topo(i18n("Meus arquivos"), o->titulo); x = x0(); w = cel() ? lar() : Q(1200);
  gfx_recorte(0, y0, LW, LH - y0 - (cel() ? 0.0f : 50.0f * U)); cy0 = y0; cy1 = LH - (cel() ? 0.0f : 50.0f * U);
  y = y0 - rol;
  for (int i = 0; i < o->n; i++) {
    const ArqVideo *v = &arL.v[o->prim + i];
    char a[80], b[120]; float p;
    if (y + h > y0 - h && y < LH) {
      snprintf(a, sizeof a, i18n("T%d:E%d"), v->n.t, v->n.e);
      p = arPct(v->id, NULL); b[0] = 0; if (p > 0.01f) snprintf(b, sizeof b, i18n("%d%% visto"), (int)(p * 100));
      linha(AI_OBRA + i, x, y, w, h, "aj_play", a, v->arquivo, b, -1);
    }
    y += h;
  }
  rolMax = fmaxf(0.0f, y + rol - cy1); gfx_sem_recorte(); seguir(cy0, cy1); cy0 = 0; cy1 = LH;
  pe(i18n("OK assiste · Voltar"));
}
static void arPor(void) {
  float x = x0(), w = cel() ? lar() : Q(1100), y, h = 64.0f * U;
  int n = 2 + arNasN;
  fundo(NULL, 0);
  y = topo(i18n("Meus arquivos"), i18n("Adicionar uma pasta"));
  painel((GfxRect){ x, y, w, h * (float)n + 20.0f * U }, 24); y += 10.0f * U; x += 10.0f * U; w -= 20.0f * U;
  linha(AI_PASTA, x, y, w, h, "aj_folder-open", i18n("Escolher uma pasta"), i18n("Com o seletor do aparelho"), "", -1); y += h;
  for (int i = 0; i < arNasN; i++, y += h) linha(AI_ACHADO + i, x, y, w, h, "aj_server", arNas[i].nome, arNas[i].url[0] ? arNas[i].url : i18n("Só com SMB. Ligue o WebDAV nele para usar aqui."), arNas[i].ip, -1);
  linha(AI_MAO, x, y, w, h, "aj_link", i18n("Digitar o endereço do servidor"), "http://192.168.1.10:5005/video", "", -1); y += h + 24.0f * U;
  P(E(15, 0), i18n(arNasVivo ? "Procurando servidores na sua rede…" : "O servidor precisa ter o WebDAV ligado. Synology, QNAP, TrueNAS e Nextcloud têm. O nome e a senha ficam trancados neste aparelho."), x, y, w, C3, 4);
  pe(i18n("Voltar"));
}
static void arFonte(void) {
  float x = x0(), w = cel() ? lar() : Q(1000), y, h = 64.0f * U;
  int dele = !strcmp(arF[arSel].tipo, "pasta") || !strcmp(arF[arSel].tipo, "servidor");
  fundo(NULL, 0);
  y = topo(arTipoTxt(arF[arSel].tipo), arNomeF(arSel));
  painel((GfxRect){ x, y, w, h * (float)(2 + dele) + 20.0f * U }, 24); y += 10.0f * U; x += 10.0f * U; w -= 20.0f * U;
  linha(AI_PRIVADA, x, y, w, h, "aj_lock", i18n("Privada"), i18n("Nenhum nome sai da TV: sem pôsteres, sem conta."), "", arF[arSel].privada); y += h;
  linha(AI_RELER, x, y, w, h, "aj_rotate-cw", i18n("Procurar de novo"), NULL, "", -1); y += h;
  if (dele) linha(AI_TIRA, x, y, w, h, "aj_trash-2", i18n(arTira ? "OK de novo para tirar" : "Tirar da lista"), i18n("Os arquivos continuam onde estão."), "", -1);
  pe(i18n("Voltar"));
}
static void arDesenhar(int p) {
  if (p == AR_SERIE % 10 && arObra < arL.no) arSerie(); else if (p == AR_POR % 10) arPor(); else if (p == AR_FONTE % 10 && arSel < arNF) arFonte(); else arCasa();
}

// --- keys ------------------------------------------------------------------------------------
static void arServidorPor(void) { char a[700]; snprintf(a, sizeof a, "%s\n%s\n%s\n", arNovoSrv[0], arNovoSrv[1], arNovoSrv[2]); ponte_pedir(AL_ACAO, "arq.servidor", a); memset(arNovoSrv[2], 0, sizeof arNovoSrv[2]); memset(a, 0, sizeof a); p27_avisar(i18n("Falando com o servidor…")); }
static void arSenhaVeio(const char *s) { snprintf(arNovoSrv[2], sizeof arNovoSrv[2], "%s", s); arServidorPor(); }
static void arUsuarioVeio(const char *s) { snprintf(arNovoSrv[1], sizeof arNovoSrv[1], "%s", s); arNovoSrv[2][0] = 0; if (!s[0]) { arServidorPor(); return; } digitar(i18n("Senha"), i18n("Senha do servidor"), 120, NULL, 1, arSenhaVeio); }
static void arEnderecoVeio(const char *s) { if (!s[0]) return; snprintf(arNovoSrv[0], sizeof arNovoSrv[0], "%s", s); digitar(i18n("Nome"), i18n("Usuário do servidor, ou vazio se não pede"), 120, NULL, 0, arUsuarioVeio); }
static void arSegurou(int id) { if (id >= AI_FONTE && id < AI_FONTE + arNF) { if (arSel != id - AI_FONTE) arVarrer(id - AI_FONTE); arTira = 0; irPara(AR_FONTE, AI_PRIVADA); } }
static void arVoltar(int p) {
  arTira = 0;
  if (p == AR_SERIE % 10) { irPara(AR_CASA, AI_OBRA + arObra); return; }
  if (p) { irPara(AR_CASA, p == AR_POR % 10 ? AI_MAIS : AI_FONTE + arSel); return; }
  if (!cel() && foco >= AI_OBRA) { foco = AI_FONTE + arSel; rol = 0; return; }
  p27_fechar();
}
static void arAtivar(int p, int id) {
  if (id != AI_TIRA) arTira = 0;
  if (id >= AI_OBRA) {
    int i = id - AI_OBRA;
    if (p == AR_SERIE % 10) { arTocar(arL.o[arObra].prim + i); return; }
    if (i >= arL.no) return;
    arObra = i;
    if (arL.o[i].tipo == 's' || arL.o[i].n > 1) { int k = 0; for (int j = 0; j < arL.o[i].n; j++) if (arPct(arL.v[arL.o[i].prim + j].id, NULL) > 0.01f) k = j; irPara(AR_SERIE, AI_OBRA + k); } else arTocar(arL.o[i].prim);
    return;
  }
  if (id >= AI_ACHADO && id < AI_ACHADO + arNasN) { digitar(i18n("Endereço do servidor"), i18n("Com a pasta dos vídeos no fim"), 180, arNas[id - AI_ACHADO].url[0] ? arNas[id - AI_ACHADO].url : arNas[id - AI_ACHADO].ip, 0, arEnderecoVeio); return; }
  if (id >= AI_FONTE && id < AI_FONTE + arNF) { int i = id - AI_FONTE; if (cel() && i == arSel) { arSegurou(id); return; } arVarrer(i); return; }
  switch (id) {
    case AI_MAIS: irPara(AR_POR, AI_PASTA); if (!arNasVivo) { SDL_Thread *t; arNasN = 0; arNasVivo = 1; if ((t = SDL_CreateThread(arNasFio, "nv-nas27", NULL))) SDL_DetachThread(t); else arNasVivo = 0; } break;
    case AI_PERMITIR: ponte_pedir(AL_ACAO, "arq.pedir", ""); break;
    case AI_PASTA: ponte_pedir(AL_ACAO, "arq.pasta", ""); break;
    case AI_MAO: digitar(i18n("Endereço do servidor"), i18n("Com a pasta dos vídeos no fim"), 180, "http://", 0, arEnderecoVeio); break;
    case AI_RELER: irPara(AR_CASA, AI_FONTE + arSel); arVarrer(arSel); break;
    case AI_PRIVADA: { char a[60]; arF[arSel].privada = !arF[arSel].privada; snprintf(a, sizeof a, "%s=%d", arF[arSel].id, arF[arSel].privada); free(ponte("arq.privada", a)); arVarrer(arSel); } break;
    case AI_TIRA: if (!arTira) { arTira = 1; break; } free(ponte("arq.tirar", arF[arSel].id)); arSel = 0; arDe[0] = 0; arNF = 0; arq_soltar(&arL); irPara(AR_CASA, AI_MAIS); arFontesPedir(); break;
    default: break;
  }
}
