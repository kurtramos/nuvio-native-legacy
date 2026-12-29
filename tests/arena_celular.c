// Legacy Arena on phones, car screens and tablets: the page is drawn for real in a hidden window and
// saved as pictures (argv[1]). Invented teams, no network. Every check prints PASS/FAIL; exit 1 on FAIL.
#include "../src/jogosui.c"
#include "nvtmp.h"
#include "dados.h"
#include "ajustes_ux.h"
#include "visualtela.h"
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <unistd.h>

static int falhas;
static const char *dirPng;
static SDL_Window *win;
static int telaW = 1920, telaH = 1080;
static Uint32 relogio = 1000;
static Uint32 agora(void) { return relogio; }
static void confere(int ok, const char *msg) { printf("%s: %s\n", ok ? "PASS" : "FAIL", msg); falhas += !ok; }
static void quadros(int n) {   // drawing only: the update would fetch the real games
  for (int i = 0; i < n; i++) {
    anim_dt_quadro = 1.0f / 60;
    SDL_PumpEvents(); txt_novo_quadro(); gfx_novo_quadro(); tex_novo_quadro(); tex_bombear(6);
    glClearColor(.025f, .025f, .03f, 1); glClear(GL_COLOR_BUFFER_BIT);
    ponteiro_quadro(relogio); jogosui_desenhar(relogio); ponteiro_desenhar(); relogio += 16;
  }
}
static void png(const char *nome) {
  unsigned char *px; SDL_Surface *sf; char path[1024];
  if (!dirPng) return;
  px = malloc((size_t)telaW * telaH * 4); sf = SDL_CreateRGBSurfaceWithFormat(0, telaW, telaH, 32, SDL_PIXELFORMAT_RGBA32);
  assert(px && sf);
  glReadPixels(0, 0, telaW, telaH, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (int y = 0; y < telaH; y++) memcpy((char *)sf->pixels + y * sf->pitch, px + (size_t)(telaH - 1 - y) * telaW * 4, (size_t)telaW * 4);
  snprintf(path, sizeof path, "%s/%s.png", dirPng, nome);
  assert(IMG_SavePNG(sf, path) == 0); SDL_FreeSurface(sf); free(px);
}
// One square hidden window (1920 x 1920): the layout only moves the viewport,
// so portrait draws on a 1080 x 1920 target without resizing the window
// (SDL applies a resize of a hidden window late and the scissor lagged).
static void tela(int w, int h) {
  telaW = w; telaH = h;
  layout_tela_definir(w, h);   // first: gfx_tamanho_alvo reads NV_TELA_W/H for its projection
  glViewport(0, 0, w, h); gfx_tamanho_alvo(w, h); ponteiro_teste_janela(w, h);
}
static void clique(float x, float y) {   // layout units -> pixels of the screen
  x *= telaW / nv_layout_w; y *= telaH / nv_layout_tela_h;
  SDL_Event e; SDL_zero(e);
  e.type = SDL_MOUSEBUTTONDOWN; e.button.button = SDL_BUTTON_LEFT; e.button.x = (int)x; e.button.y = (int)y;
  ponteiro_evento(&e, jogosui_evento);
  e.type = SDL_MOUSEBUTTONUP; relogio += 60;
  ponteiro_evento(&e, jogosui_evento);
  quadros(8);
}
static const PonteiroAlvo *achar(PonteiroFn f, int a) {
  const PonteiroAlvo *v; int n = ponteiro_teste_lista(&v);
  for (int i = 0; i < n; i++) if (v[i].ativar == f && v[i].a == a) return &v[i];
  return NULL;
}
static int tocar(PonteiroFn f, int a) {
  const PonteiroAlvo *v = achar(f, a);
  if (!v) return 0;
  clique(v->x + v->w * 0.5f, v->y + v->h * 0.5f);
  return 1;
}
static void jogo(int i, int st, const char *rel, const char *c, const char *cs, const char *cc, const char *cp,
                 const char *f, const char *fs, const char *fc, const char *fp) {
  ArJogo *g = &arJogos[i];
  memset(g, 0, sizeof *g);
  snprintf(g->id, sizeof g->id, "%d", 100 + i); g->ligaIdx = ar_liga_por_slug("basketball", "nba"); g->esporte = JG_ESP_BASQUETE;
  strcpy(g->liga, "Island League"); g->estado = st; strcpy(g->relogio, rel); arPrioJ[i] = 2;
  strcpy(g->casa, c); strcpy(g->casaSigla, cs); strcpy(g->casaCor, cc); strcpy(g->casaPlacar, cp);
  strcpy(g->fora, f); strcpy(g->foraSigla, fs); strcpy(g->foraCor, fc); strcpy(g->foraPlacar, fp);
}
static void dados(int proximo) {
  static const char *const TIT[4] = { "Marlow hits a deep three", "Summit close the half on a 12-2 run", "Bench pours in 40 points", "Pines lock in on defence" };
  ArJogo *j = &arJogos[0];
  jogo(0, AR_ST_VIVO, "5:23 - 3rd", "Harbor", "HBR", "12a1b5", "112", "Cedar", "CDR", "ff9d47", "108");
  jogo(1, AR_ST_VIVO, "5:03 - 3rd", "Summit", "SUM", "8f7bff", "67", "Bayside", "BAY", "ff6a76", "58");
  jogo(2, AR_ST_VIVO, "7:29 - 3rd", "Lakeview", "LAK", "59b7ff", "81", "Ridge", "RID", "ffd34f", "63");
  jogo(3, AR_ST_VIVO, "Halftime", "Pines", "PIN", "56d68b", "59", "Mesa", "MES", "ff8fcb", "47");
  jogo(4, AR_ST_VIVO, "End of 1st", "Bayside", "BAY", "ff6a76", "26", "Lakeview", "LAK", "59b7ff", "34");
  arNJogos = 5; arHeroIdx = 0;
  strcpy(j->casaLider, "T. Marlow 18"); strcpy(j->foraLider, "Aster 21"); strcpy(j->casaRec, "14-12"); strcpy(j->foraRec, "15-11");
  strcpy(j->casaForma, "WWLWW"); strcpy(j->foraForma, "LWWLW"); strcpy(j->estadio, "Harbor Arena");
  j->nPer = 3; j->temChance = 1; j->chanceCasa = 68;
  for (int k = 0; k < 3; k++) { snprintf(j->casaPer[k], 6, "%d", 38 - k); snprintf(j->foraPer[k], 6, "%d", 34 + k); }
  strcpy(j->ultimoLance, "T. Marlow makes a 27-foot three point jump shot (O. Quill assists)");
  if (proximo) { j->estado = AR_ST_AGENDADO; j->inicio = time(NULL) + 6128; }
  arNDest = 4;
  for (int i = 0; i < 4; i++) { memset(&arDest[i], 0, sizeof arDest[i]); snprintf(arDest[i].id, sizeof arDest[i].id, "%d", i); strcpy(arDest[i].titulo, TIT[i]); arDest[i].ligaIdx = j->ligaIdx; }
  arHeroNBot = 4; arZona = AR_ZONA_HERO; arFocoHero = 0; arRolarY = 0.0f; arLivreY = 0;
}
// The four buttons whole on the screen, none cut by the edge.
static int botoesInteiros(void) {
  const PonteiroAlvo *v;
  int n = ponteiro_teste_lista(&v), ok = 0;
  for (int i = 0; i < n; i++)
    if (v[i].ativar == arPtHeroBtn && v[i].x >= 0 && v[i].x + v[i].w <= nv_layout_w + 1.0f && v[i].h >= 100.0f * layout_toque_fator()) ok++;
  return ok >= 4;
}
// The background reaches the right edge: no strip left with the clear colour.
static int fundoInteiro(void) {
  unsigned char a[4], b[4];
  int pior = 0;
  for (int x = telaW / 2; x < telaW - 8; x += 4) {   // a jump between neighbours = an edge
    int salto = 1;
    for (int k = 0; k < 3 && salto; k++) {
      int yy = 2 + k;   // the top lines, above the header
      glReadPixels(x, telaH - 1 - yy, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, a);
      glReadPixels(x + 4, telaH - 1 - yy, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, b);
      if (abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2]) < 24) salto = 0;
    }
    pior += salto;
    }
  return pior == 0;
}
// The look Stadium: the pictures are painted by another thread, so the frames wait for it.
static void espera(void) { for (int i = 0; i < 90; i++) { arcena_passo(); quadros(1); SDL_Delay(12); } }
static void tiros(void) {   // an invented game with 60 shots
  memset(&mc, 0, sizeof mc);
  strcpy(mc.eventoId, arJogos[0].id); strcpy(mc.lado[0].sigla, "HBR"); strcpy(mc.lado[1].sigla, "CDR");
  mc.nTiro = 60; mc.nWp = 120;
  for (int i = 0; i < mc.nWp; i++) { mc.wp[i] = (unsigned char)(50 + 34 * sinf((float)i * 0.09f)); mc.wpPer[i] = (unsigned char)(1 + i / 40); }
  for (int i = 0; i < 60; i++) {
    ArTiro *T = &mc.tiro[i];
    float gx = i & 1 ? 41.8f : -41.8f, ang = (float)(i * 37 % 160 - 80) * 0.0174f, d = 3.0f + (float)(i * 13 % 23);
    T->lado = i & 1 ? 2 : 1; T->x = (short)(10.0f * (gx + (i & 1 ? -1 : 1) * d * cosf(ang))); T->z = (short)(10.0f * d * sinf(ang));
    T->feito = i % 3 != 0; T->periodo = 1 + i / 20; T->ordem = (short)(i * 1000 / 60);
    strcpy(T->rel, "4:12"); strcpy(T->texto, "T. Marlow makes a 27-foot three point jump shot (O. Quill assists)");
  }
  mcTem = 1; mcVer++; mcJogo = arJogos[0]; modo = MODO_JOGO; painelT = 1; mcAba = MC_QUADRA; coluna = 2; qdPos = -1; qdToca = 0;
}
static int cobre(void) {   // the court has light in the middle of the screen: the picture arrived
  unsigned char a[4]; int n = 0;
  for (int p = 50; p <= 62; p += 3) {   // the court sits a little lower on a squarer screen
    n = 0;
    for (int i = 0; i < 40; i++) { glReadPixels(telaW / 5 + i * telaW * 3 / 200, telaH - 1 - telaH * p / 100, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, a); n += a[0] + a[1] + a[2] > 90; }
    if (n >= 20) return 1;
  }
  return 0;
}
static void estadio(void) {
  static const struct { const char *n; int w, h, toque; } T[] = {
    { "tv", 1920, 1080, 0 }, { "telefone", 886, 1917, 1 }, { "telefone-320", 1080, 1620, 1 },
    { "deitado", 1917, 886, 1 }, { "carro", 1843, 1080, 1 }, { "tablet", 1080, 1440, 1 } };
  char nome[96], msg[160];
  ajustes_arena_design_definir(1);
  confere(ajustes_arena_design() == 1, "Stadium: the setting is on");
  for (int t = 0; t < (int)(sizeof T / sizeof *T); t++) {
    int modoAntes = modo, abaAntes = mcAba, colAntes = coluna;
    float pAntes = painelT;
    layout_modo_definir(T[t].toque); tela(T[t].w, T[t].h); arResetar(); dados(0); espera();
    snprintf(nome, sizeof nome, "estadio-%s-0", T[t].n); png(nome);
    snprintf(msg, sizeof msg, "Stadium %s: the picture is painted and the first button answers", T[t].n);
    confere(esPagina() && achar(arPtHeroBtn, 0), msg);
    dados(1); espera(); snprintf(nome, sizeof nome, "estadio-%s-1", T[t].n); png(nome);
    dados(0); arTrocarAba(AR_ABA_VIVO); espera(); snprintf(nome, sizeof nome, "estadio-%s-2", T[t].n); png(nome);
    { const PonteiroAlvo *v; int n = ponteiro_teste_lista(&v), k = 0;
      for (int i = 0; i < n; i++) if (v[i].ativar == arAtJogo && v[i].a < 3 && v[i].w > 100) k++;
      snprintf(msg, sizeof msg, "Stadium %s: Live opens with the big cards", T[t].n); confere(k > 0, msg); }
    arTrocarAba(AR_ABA_MINHA);
    tiros(); espera(); snprintf(nome, sizeof nome, "estadio-%s-3", T[t].n); png(nome);
    snprintf(msg, sizeof msg, "Stadium %s: the court with the shots fills the panel", T[t].n);
    confere(mcTemQuadra() && qdTelaCheia() && cobre(), msg);
    modo = modoAntes; mcAba = abaAntes; coluna = colAntes; painelT = pAntes; mcTem = 0; memset(&mc, 0, sizeof mc);
  }
  ajustes_arena_design_definir(0); arcena_soltar();
}
// The look Front page: two sheets in the colours of the teams, huge numbers.
static const struct { const char *n; int w, h, toque; } TELAS[] = {
  { "tv", 1920, 1080, 0 }, { "telefone", 886, 1917, 1 }, { "telefone-320", 1080, 1620, 1 },
  { "deitado", 1917, 886, 1 }, { "carro", 1843, 1080, 1 }, { "tablet", 1080, 1440, 1 } };
#define NTELAS (int)(sizeof TELAS / sizeof *TELAS)
static int duasFolhas(void) {   // teal at the top left, orange at the right (wide) or lower down (upright)
  unsigned char a[4], b[4];
  int pe = telaH > telaW, xb = pe ? telaW * 9 / 10 : telaW * 97 / 100;
  glReadPixels(telaW / 100 + 2, telaH - 1 - telaH * 30 / 100, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, a);
  for (int p = pe ? 44 : 40; p <= (pe ? 66 : 40); p += 2) {   // upright, the second sheet starts lower on a squarer screen
    glReadPixels(xb, telaH - 1 - telaH * p / 100, 1, 1, GL_RGBA, GL_UNSIGNED_BYTE, b);
    if (b[0] > b[2] + 30) break;
  }
  printf("      left %d,%d,%d  right %d,%d,%d\n", a[0], a[1], a[2], b[0], b[1], b[2]);
  return a[2] > a[0] + 30 && b[0] > b[2] + 30;
}
static void capa(void) {
  char nome[96], msg[160];
  ajustes_arena_design_definir(2);
  confere(ajustes_arena_design() == 2 && esCapa(), "Front page: the setting is on");
  for (int t = 0; t < NTELAS; t++) {
    int esc;
    layout_modo_definir(TELAS[t].toque); tela(TELAS[t].w, TELAS[t].h); arResetar(); dados(0); espera();
    snprintf(nome, sizeof nome, "capa-%s-0", TELAS[t].n); png(nome);
    snprintf(msg, sizeof msg, "Front page %s: two sheets in the colours of the teams, and the first button answers", TELAS[t].n);
    confere(esPagina() && duasFolhas() && achar(arPtHeroBtn, 0), msg);
    dados(1); espera(); snprintf(nome, sizeof nome, "capa-%s-1", TELAS[t].n); png(nome);
    dados(0); esc = ajustes_arena_esconder_placar(); if (!esc) ajustes_arena_esconder_placar_alternar();
    quadros(6); snprintf(nome, sizeof nome, "capa-%s-2", TELAS[t].n); png(nome);
    snprintf(msg, sizeof msg, "Front page %s: hidden scores can be shown again", TELAS[t].n); confere(achar(arAtEsconder, 0) != NULL, msg);
    if (!esc) ajustes_arena_esconder_placar_alternar();
    dados(0); arLivreY = 1; arRolarY = 99999.0f; quadros(6); snprintf(nome, sizeof nome, "capa-%s-3", TELAS[t].n); png(nome);
    if (!t) {   // TV: the remote goes from the buttons to the games beside them and back
      SDL_Event e; SDL_zero(e); e.type = SDL_KEYDOWN;
      arRolarY = 0; arLivreY = 0; arZona = AR_ZONA_HERO; quadros(2); arFocoHero = arHeroNBot - 1;
      e.key.keysym.sym = SDLK_RIGHT; jogosui_evento(&e); confere(arZona == AR_ZONA_VIVO, "Front page tv: Right from the last button reaches the games");
      e.key.keysym.sym = SDLK_LEFT; jogosui_evento(&e); confere(arZona == AR_ZONA_HERO, "Front page tv: Left goes back to the buttons");
    }
  }
  ajustes_arena_design_definir(0); arcena_soltar();
}
// "Choose your look" (visualtela.c).
static void tecla(SDL_Keycode k) { SDL_Event e; SDL_zero(e); e.type = SDL_KEYDOWN; e.key.keysym.sym = k; visualtela_evento(&e); }
static void vquadros(int n) {
  for (int i = 0; i < n; i++) {
    anim_dt_quadro = 1.0f / 60;
    SDL_PumpEvents(); txt_novo_quadro(); gfx_novo_quadro(); tex_novo_quadro(); tex_bombear(6);
    glClearColor(1, 0, 1, 1); glClear(GL_COLOR_BUFFER_BIT);
    ponteiro_quadro(relogio); visualtela_desenhar(relogio); ponteiro_desenhar(); relogio += 16; SDL_Delay(4);
  }
}
static void escolha(void) {
  char nome[96], msg[160];
  for (int t = 0; t < NTELAS; t++)
    for (int q = 0; q < 2; q++) {
      const PonteiroAlvo *v; int n, ok = 0, fora = 0;
      layout_modo_definir(TELAS[t].toque); tela(TELAS[t].w, TELAS[t].h);
      visualtela_abrir(q); tecla(SDLK_RIGHT); if (q) tecla(SDLK_RIGHT);
      vquadros(60); snprintf(nome, sizeof nome, "escolha-%s-%d", TELAS[t].n, q); png(nome);
      n = ponteiro_teste_lista(&v);
      for (int i = 0; i < n; i++) if (v[i].ativar) { ok++; fora += v[i].x < -1 || v[i].y < -1 || v[i].x + v[i].w > nv_layout_w + 1 || v[i].y + v[i].h > nv_layout_tela_h + 1; }
      snprintf(msg, sizeof msg, "Choose %s %d: three cards and two buttons, all on the screen", TELAS[t].n, q);
      confere(ok >= 5 && !fora, msg);
      visualtela_fechar();
    }
  layout_modo_definir(0); tela(1920, 1080);
  visualtela_abrir(VT_ARENA); tecla(SDLK_RIGHT); tecla(SDLK_RIGHT); tecla(SDLK_RETURN); tecla(SDLK_RIGHT); tecla(SDLK_RETURN);
  confere(ajustes_arena_design() == 2 && ajustes_lt_design() == 0 && visualtela_pediu_prova() == 1 && !visualtela_aberta(), "Choose: Try it first lends the look");
  visualtela_voltou();
  confere(ajustes_arena_design() == 0 && visualtela_aberta(), "Choose: back from the try, the old look is there and the page is open");
  tecla(SDLK_RETURN); confere(ajustes_arena_design() == 2 && !visualtela_aberta(), "Choose: Use this look keeps it");
  ajustes_arena_design_definir(0);
}
static void paginas(void) {
  static const struct { const char *n; int w, h, largo; } T[] = {
    { "telefone", 886, 1917, 0 }, { "telefone-curto", 1080, 1917, 0 }, { "telefone-320", 1080, 1620, 0 },
    { "deitado", 1917, 886, 1 }, { "carro", 1843, 1080, 1 }, { "tablet", 1080, 1440, 0 } };
  char nome[96], msg[160];
  layout_modo_definir(1);
  for (int t = 0; t < (int)(sizeof T / sizeof *T); t++) {
    tela(T[t].w, T[t].h); arResetar(); dados(0); quadros(20);
    snprintf(nome, sizeof nome, "arena-%s-0", T[t].n); png(nome);
    snprintf(msg, sizeof msg, "%s: side by side only when wide, and four buttons", T[t].n);
    confere(acLargo == T[t].largo && acNBot >= 4, msg);
    snprintf(msg, sizeof msg, "%s: the background covers the whole width", T[t].n); confere(fundoInteiro(), msg);
    // On a short screen the buttons are further down: scroll to them, as a finger would.
    for (int k = 0; k < 40 && !botoesInteiros(); k++) { arLivreY = 1; arRolarY += 30.0f; quadros(1); }
    snprintf(msg, sizeof msg, "%s: the buttons are on the screen and big enough for a finger", T[t].n); confere(botoesInteiros(), msg);
    arRolarY = 0.0f; quadros(2);
    { int antes = ajustes_arena_esconder_placar();
      snprintf(msg, sizeof msg, "%s: the eye hides the scores, Show score brings them back", T[t].n);
      confere(tocar(acAtIcone, AR_ABA_N) && ajustes_arena_esconder_placar() != antes, msg);
      snprintf(nome, sizeof nome, "arena-%s-1", T[t].n); png(nome);
      confere(tocar(arAtEsconder, 0) && ajustes_arena_esconder_placar() == antes, msg); }
    dados(1); quadros(4); snprintf(nome, sizeof nome, "arena-%s-2", T[t].n); png(nome);
    dados(0); arLivreY = 1; arRolarY = 99999.0f; quadros(4); snprintf(nome, sizeof nome, "arena-%s-3", T[t].n); png(nome);
    arRolarY = 0.0f; quadros(2);
    snprintf(msg, sizeof msg, "%s: a tab opens with a touch, under the same header", T[t].n);
    confere(tocar(acAtIcone, AR_ABA_VIVO) && arAba == AR_ABA_VIVO, msg);
    quadros(4); snprintf(nome, sizeof nome, "arena-%s-4", T[t].n); png(nome);
    arTrocarAba(AR_ABA_MINHA);
  }
  layout_modo_definir(0); tela(1920, 1080); arResetar(); dados(0); quadros(6); png("arena-tv");
  confere(!achar(acAtIcone, AR_ABA_N) && achar(arAtEsconder, AR_ABA_N), "TV: the page of always");
}
int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IONBF, 0);
  char dir[1024];
  if (argc > 1) dirPng = argv[1];
  snprintf(dir, sizeof dir, "%s/nuvio-arena-celular-XXXXXX", nvt_dir());
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif
  win = SDL_CreateWindow("Arena on touch", 0, 0, 1920, 1920, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win)); glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(64); IMG_Init(IMG_INIT_PNG);
  gfx_icones_dir("deploy/app/art"); ajustes_recursos("deploy/app/art");
  dados_iniciar(dir); 
  ajustes_iniciar();
  layout_modo_definir(0); layout_tela_definir(1920, 1080);
  ponteiro_iniciar(); ponteiro_teste_toque(1); ponteiro_teste_relogio(agora); ponteiro_teste_janela(1920, 1080);
  quadros(5);
  paginas();
  estadio(); capa(); escolha();
  if (!falhas) puts("PASS: the Arena on touch screens");
  return falhas ? 1 : 0;
}
