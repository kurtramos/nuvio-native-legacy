// SHARPER ANIME (drawing 13): before and after on a picture of ours, made by the GPU of this very
// device (AnimeNitido.kt), the three choices, and the test that says if it is too heavy here.
enum { AN_PAG = P27_ANIME * 10 };
enum { AL_TESTE = 23 };
enum { NI_LINHA = 10, NI_NIVEL, NI_TESTE = 14 };
#define AN_TETO 15.0                     // ms a frame: the GPU also draws the page and the subtitles
static double anMs[3]; static char anF[3][300]; static int anLido, anPeso[3], anFalhou, anAviso;
static float anX = 0.5f;
static int anTem(void) { return ponte_existe(); }
static void anLer(void) {
  char *t;
  if (anLido) return;
  anLido = 1;
  if ((t = dados_ler("anime-teste.txt"))) { sscanf(t, "%d %d", &anPeso[1], &anPeso[2]); free(t); }
}
static void anGravar(void) { char b[40]; snprintf(b, sizeof b, "%d %d\n", anPeso[1], anPeso[2]); dados_gravar_leve("anime-teste.txt", b); }
// What to ask of the player: the person's choice, never more than this device can take.
int p27_anime_nivel(void) { int n = ajustes_anime_nitido(); anLer(); while (n > 0 && n < 3 && anPeso[n]) n--; return n < 0 || n > 2 ? 0 : n; }
void p27_anime_pesou(int n) { anLer(); if (n > 0 && n < 3 && !anPeso[n]) { anPeso[n] = 1; anGravar(); } }
static void anPedir(void) { char a[300]; snprintf(a, sizeof a, "%s/p27/anime.jpg", arteDir); anFalhou = 0; ponte_pedir(AL_TESTE, "anime.teste", a); }
static void anAbrir(void) { anLer(); irPara(AN_PAG, NI_NIVEL + ajustes_anime_nitido()); anAviso = 0; if (!anF[1][0] && !ponte_espera(AL_TESTE)) anPedir(); }
static void anPasso(Uint32 agora) {
  char *r = ponte_pegar(AL_TESTE);
  (void)agora;
  if (!r) return;
  if (strstr(r, "\"ms1\"")) {
    int antes1 = anPeso[1], antes2 = anPeso[2], n = ajustes_anime_nitido();
    for (int i = 1; i < 3; i++) { char k[4] = { 'm', 's', (char)('0' + i), 0 }; anMs[i] = js_num(r, NULL, k, 0); k[0] = 'f'; k[1] = (char)('0' + i); k[2] = 0; js_texto(r, NULL, k, anF[i], sizeof anF[i]); tex_esquecer(anF[i]); anPeso[i] = anMs[i] > AN_TETO; }
    if (anPeso[1]) anPeso[2] = 1;
    if (anPeso[1] != antes1 || anPeso[2] != antes2) anGravar();
    if (fase == AN_PAG && anAviso) p27_avisar(i18n(anPeso[1] ? "Pesado demais para este aparelho. Fica desligado." : anPeso[2] ? "Este aparelho aguenta o Leve." : "Este aparelho aguenta o Completo."));
    if (anAviso && n > 0 && anPeso[n]) ajustes_anime_definir(anPeso[1] ? 0 : 1);
  } else { anFalhou = 1; if (fase == AN_PAG && anAviso) p27_avisar(i18n("Este aparelho não consegue usar a nitidez.")); }
  anAviso = 0;
  free(r);
}
static void anFaixa(GfxRect r, float a, float b, const char *u) {       // the strip a..b (0..1) of the picture, in its place
  GfxRect c = { r.x + r.w * a, r.y, r.w * (b - a), r.h };
  if (b <= a) return;
  gfx_recorte(c.x, c.y, c.w, c.h); capa(u, r, 24, 1.0f); gfx_sem_recorte();
}
static void anDesenhar(int p) {
  static const char *N[3] = { "Desligado", "Leve", "Completo" }, *D[3] = { NULL, "Para a maioria das TVs", "Para aparelhos fortes" }, *IC3[3] = { "aj_circle-slash", "aj_feather", "aj_sparkles" };
  int n = ajustes_anime_nitido(), c = cel(), ver = foco > NI_NIVEL && foco <= NI_NIVEL + 2 ? foco - NI_NIVEL : n ? n : 1;
  float x = c ? x0() : Q(160), y, w, h;
  char a[300];
  GfxRect r;
  (void)p;
  fundo(NULL, 0);
  if (c) y = topo(i18n("Ajustes"), i18n("Anime mais nítido")) - rol; else { migalhas("Ajustes", "Reprodução", "Anime mais nítido"); y = Q(146); }
  w = c ? lar() : Q(1130); h = c ? w * 0.75f : Q(846);
  if (c && h > LH * 0.5f) h = LH * 0.5f;
  r = (GfxRect){ x, y, w, h };
  snprintf(a, sizeof a, "%s/p27/anime.jpg", arteDir);
  anFaixa(r, 0, anF[ver][0] ? anX : 1.0f, a);
  if (anF[ver][0]) {
    float lx = r.x + r.w * anX, d = Q(c ? 96 : 72);
    GfxRect k = { lx - d * 0.5f, r.y + r.h * 0.5f - d * 0.5f, d, d };
    anFaixa(r, anX, 1.0f, anF[ver]);
    gfx_cor((GfxRect){ lx - Q(2), r.y, Q(4), r.h }, 0, 1, 1, 1, 1);
    gfx_cor(k, 0.5f, 1, 1, 1, 1); IC("aj_arrow-left-right", k.x + d * 0.3f, k.y + d * 0.3f, d * 0.4f, TINTA);
    if (emFoco(NI_LINHA)) anel(k, 100);
  } else { const char *s = i18n(anFalhou ? "Este aparelho não consegue usar a nitidez." : "Preparando a comparação…"); selo(r.x + Q(28), r.y + r.h - Q(70), s, NULL, 0); }
  selo(r.x + Q(28), r.y + Q(28), i18n("Antes"), NULL, 0);
  if (anF[ver][0]) { const char *s = i18n("Depois"); float lw = larg(E(c ? 13.0f : 13.5f, 1), s) + 22.0f * U; selo(r.x + r.w - lw - Q(28), r.y + Q(28), s, NULL, 0); }
  gfx_vidro_aro(r, ra(r, 24), 1.5f, 1, 1, 1, 0.20f);
  item(NI_LINHA, r);
  { float px = c ? x : Q(1340), py = c ? y + h + 16.0f * U : Q(146), pw = c ? w : LW - px - Q(116), hl = Q(c ? 92 : 78), yy, pad = Q(30);
    TxtEstilo t = cabe(c ? 24 : 34, 16, 1, i18n("Anime mais nítido"), pw - 2 * pad);
    float ht = altE(t) + altP(E(14.5f, 0), i18n("Linhas e bordas mais limpas, só em animes. Filmes e séries não mudam."), pw - 2 * pad, 3) + Q(24), hp = pad + ht + 4 * hl + Q(24) + Q(96);
    painel((GfxRect){ px, py, pw, hp }, 26); yy = py + pad;
    T(t, i18n("Anime mais nítido"), px + pad, yy, pw - 2 * pad, C1);
    P(E(14.5f, 0), i18n("Linhas e bordas mais limpas, só em animes. Filmes e séries não mudam."), px + pad, yy + altE(t) + Q(4), pw - 2 * pad, C3, 3); yy += ht;
    for (int i = 0; i < 3; i++, yy += hl) {
      const char *d = i && anPeso[i] ? "Pesado demais para este aparelho" : D[i];
      linha(NI_NIVEL + i, px + Q(14), yy, pw - Q(28), hl, IC3[i], i18n(N[i]), d ? i18n(d) : NULL, NULL, -1);
      if (n == i) IC("aj_check", px + pw - Q(66), yy + hl * 0.5f - Q(14), Q(28), cAcT);
    }
    gfx_cor((GfxRect){ px + Q(48), yy + Q(10), pw - Q(96), 1.5f }, 0, 1, 1, 1, 0.14f); yy += Q(20);
    { char q[80]; if (anMs[2] > 0) snprintf(q, sizeof q, i18n("Leve %.1f ms · Completo %.1f ms"), anMs[1], anMs[2]); else snprintf(q, sizeof q, "%s", i18n("Leva poucos segundos"));
      linha(NI_TESTE, px + Q(14), yy, pw - Q(28), hl, "aj_gauge", i18n(ponte_espera(AL_TESTE) ? "Testando…" : "Testar este aparelho"), q, NULL, -1); yy += hl; }
    P(E(13.5f, 0), i18n("Se for pesado demais para este aparelho, ele avisa e fica desligado."), px + pad, yy + Q(8), pw - 2 * pad, C3, 2);
    if (c) rolMax = fmaxf(0, py + hp + rol + 24.0f * U - LH); }
  if (!c) pe(i18n("Na imagem, Esquerda e Direita movem a linha · Voltar"));
}
static int anTecla(int p, SDL_Keycode k, int desce) {
  (void)p; (void)desce;
  if (foco != NI_LINHA || (k != SDLK_LEFT && k != SDLK_RIGHT)) return 0;
  if (k == SDLK_RIGHT && (anX >= 0.95f || !anF[1][0])) { foco = NI_NIVEL + ajustes_anime_nitido(); return 1; }
  anX = anim_clamp(anX + (k == SDLK_RIGHT ? 0.05f : -0.05f), 0.05f, 0.95f);
  return 1;
}
static void anAtivar(int p, int id) {
  (void)p;
  if (id >= NI_NIVEL && id <= NI_NIVEL + 2) {
    int n = id - NI_NIVEL;
    if (n && anPeso[n]) { p27_avisar(i18n("Pesado demais para este aparelho")); return; }
    ajustes_anime_definir(n);
  } else if (id == NI_TESTE && !ponte_espera(AL_TESTE)) { anPeso[1] = anPeso[2] = 0; anAviso = 1; anPedir(); }
}
static int anArrasta(const PonteiroRolagem *e) {
  static int meu;
  if (e->fase == PONT_ROL_INICIO) return meu = !e->eixoY && anF[1][0];
  if (!meu) return 0;
  if (e->fase == PONT_ROL_MOVER) { anX = anim_clamp(anX + e->delta / laEsc() / (cel() ? lar() : Q(1130)), 0.05f, 0.95f); return 1; }
  return meu = 0;
}
static void anVoltar(int p) { (void)p; p27_fechar(); }
