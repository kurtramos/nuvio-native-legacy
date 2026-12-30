// Settings on phones, car screens and tablets: the page is drawn for real in a hidden window and saved
// as pictures (argv[1]). Isolated storage, no network. Every check prints PASS/FAIL; exit 1 on FAIL.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <SDL2/SDL_image.h>
#include <assert.h>
#include <unistd.h>

static int falhas;
static const char *dirPng;   // argv[1]: saves a PNG per scene (review evidence)
static SDL_Window *win;
static int telaW = 1920, telaH = 1080;
static Uint32 relogio = 1000;
static Uint32 agora(void) { return relogio; }
static void confere(int ok, const char *msg) { printf("%s: %s\n", ok ? "PASS" : "FAIL", msg); falhas += !ok; }
static void key(SDL_Keycode k) { SDL_Event e = {0}; e.type = SDL_KEYDOWN; e.key.keysym.sym = k; ajustes_evento(&e); }
static void quadros(int n) {
  for (int i = 0; i < n; i++) {
    anim_dt_quadro = 1.0f / 60; anim_quadro_id++;   // what main.c does: without the count no highlight moves and no list scrolls
    SDL_PumpEvents(); txt_novo_quadro(); gfx_novo_quadro(); tex_novo_quadro(); tex_bombear(6);
    glClearColor(.025f, .025f, .03f, 1); glClear(GL_COLOR_BUFFER_BIT);
    ponteiro_quadro(relogio);
    ajustes_atualizar(1.0f / 60, relogio); ajustes_desenhar(relogio);
    ponteiro_desenhar(); relogio += 16;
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
// The biggest difference of light inside a part of the picture (fractions, from the top): text shows as a big one.
static int contraste(float x0, float y0, float x1, float y1) {
  int x = (int)(x0 * telaW), w = (int)((x1 - x0) * telaW), h = (int)((y1 - y0) * telaH), y = telaH - (int)(y1 * telaH), lo = 255, hi = 0;
  unsigned char *px = malloc((size_t)w * h * 4);
  assert(px);
  glReadPixels(x, y, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px);
  for (int i = 0; i < w * h; i++) { int l = (px[i * 4] + 2 * px[i * 4 + 1] + px[i * 4 + 2]) / 4; if (l < lo) lo = l; if (l > hi) hi = l; }
  free(px);
  return hi - lo;
}
static void clique(float x, float y) {   // layout units -> pixels of the screen
  x *= telaW / nv_layout_w; y *= telaH / nv_layout_tela_h;
  SDL_Event e; SDL_zero(e);
  e.type = SDL_MOUSEBUTTONDOWN; e.button.button = SDL_BUTTON_LEFT; e.button.x = (int)x; e.button.y = (int)y;
  ponteiro_evento(&e, ajustes_evento);
  e.type = SDL_MOUSEBUTTONUP; relogio += 60;
  ponteiro_evento(&e, ajustes_evento);
  quadros(8);
}
static void clicar(const PonteiroAlvo *a) { clique(a->x + a->w * 0.5f, a->y + a->h * 0.5f); }
// The preview card of the touch screens (ajustes_tri_celular.inc): phones upright and sideways, a car
// screen and a tablet. It never covers the list, and the list keeps room for its rows.
static void cartaoCelular(void) {
  static const struct { const char *n; int w, h, cartao; } T[] = {
    { "telefone", 886, 1917, 1 }, { "telefone-curto", 1080, 1917, 1 }, { "telefone-320", 1080, 1620, 1 },
    { "deitado", 1917, 886, 1 }, { "carro", 1843, 1080, 1 }, { "tablet", 1080, 1440, 1 } };
  static const int OP[] = { AJ_CEL_MODO, AJ_CEL_PAREADOS, AJ_CEL_PORTA, AJ_TEMA, AJ_LEG1_TAMANHO, AJ_HOME_LAYOUT };
  char nome[96], msg[160];
  layout_modo_definir(1);
  for (int t = 0; t < (int)(sizeof T / sizeof *T); t++) {
    tela(T[t].w, T[t].h); triIniciar(); quadros(4);
    for (int i = 0; i < (int)(sizeof OP / sizeof *OP); i++) {
      GfxRect c, l;
      focarOpcao(OP[i]); triFocar(OP[i]); quadros(i ? 60 : 120);
      c = tcCartaoR(); l = triIlha2R();
      snprintf(msg, sizeof msg, "%s, %d: a card with a drawing", T[t].n, OP[i]);
      confere((c.w > 0.0f) == T[t].cartao && focoOp == OP[i] && tcTem && tcK >= 1.0f && !pvCena[tcC].faltas, msg);
      snprintf(msg, sizeof msg, "%s: card %.0f,%.0f %.0fx%.0f, list %.0f,%.0f %.0fx%.0f", T[t].n, c.x, c.y, c.w, c.h, l.x, l.y, l.w, l.h);
      confere((c.y + c.h <= l.y || c.x >= l.x + l.w) && l.h >= 360.0f && l.w >= 480.0f && c.x + c.w <= NV_VTELA_W && c.y + c.h <= NV_VTELA_H, msg);
      snprintf(nome, sizeof nome, "celular-%s-%d", T[t].n, i); png(nome);
    }
    // One touch on a switch turns it, and the card shows the new value.
    { int op = AJ_CEL_PAREADOS, antes; unsigned ch;
      const PonteiroAlvo *v, *a = NULL; int n;
      focarOpcao(op); triFocar(op); quadros(60);
      antes = valor[op]; ch = tcPedida;
      n = ponteiro_teste_lista(&v);
      for (int i = 0; i < n; i++) if (v[i].focar == ajPonteiroItem && v[i].a == focoItem) a = &v[i];
      confere(a != NULL, "the row can be touched");
      if (a) { clicar(a); quadros(60); if (uxEditor) { uxAplicar(); quadros(60); } }
      confere(valor[op] != antes && tcPedida != ch, "touching the switch changes it and its drawing");
      valor[op] = antes; }
  }
  layout_modo_definir(0); tela(1920, 1080); triIniciar(); quadros(4);
  confere(tcCartaoR().w <= 0.0f, "TV: no card, the page of always");
  // The sizes of the interface (resolucao.h): the row, then its page with the scene and a line for each size.
  { int antes = valor[AJ_RESOLUCAO];
    valor[AJ_RESOLUCAO] = RES_AUTO;
    focarOpcao(AJ_RESOLUCAO); triFocar(AJ_RESOLUCAO); quadros(120); png("tv-resolucao");
    confere(focoOp == AJ_RESOLUCAO, "TV: the row of the interface resolution");
    key(SDLK_RETURN); quadros(60);
    confere(uxEditor == 1 && uxOp == AJ_RESOLUCAO, "TV: OK opens its page");
    { const PonteiroAlvo *v; int n = ponteiro_teste_lista(&v), todos = 0;
      for (int i = 0; i < n; i++) todos += v[i].focar == ajPontEdValor;
      snprintf(msg, sizeof msg, "TV: %d of %d sizes on the page at once", todos, RES_N);
      confere(todos == RES_N, msg); }
    for (int i = 0; i < RES_N && uxEditor == 1; i++) {
      snprintf(msg, sizeof msg, "TV: choice %d of the list is %d", i, RES_LISTA[i]);
      confere(uxPendente == RES_LISTA[i], msg);
      snprintf(nome, sizeof nome, "tv-resolucao-%d", i); png(nome);
      if (i < RES_N - 1) { key(SDLK_DOWN); quadros(60); }
    }
    key(SDLK_ESCAPE); quadros(60);
    confere(uxEditor != 1 && valor[AJ_RESOLUCAO] == RES_AUTO, "TV: Back leaves the choice as it was");
    // The other pages that show it: "List" on a TV, and the one of phones and car screens, sideways and upright.
    { static const struct { const char *n; int w, h, lista, celular; } P[] = { { "lista", 1920, 1080, 1, 0 }, { "deitado", 1917, 886, 0, 1 },
        { "carro", 1843, 1080, 0, 1 }, { "telefone", 886, 1917, 0, 1 }, { "telefone-320", 1080, 1620, 0, 1 } };
      int layoutAntes = valor[AJ_LAYOUT_AJUSTES];
      for (int p = 0; p < (int)(sizeof P / sizeof *P); p++) {
        valor[AJ_LAYOUT_AJUSTES] = P[p].lista;
        layout_modo_definir(P[p].celular);
        tela(P[p].w, P[p].h); triIniciar(); quadros(4);
        focarOpcao(AJ_RESOLUCAO); triFocar(AJ_RESOLUCAO); quadros(60);
        key(SDLK_RETURN); quadros(60);
        snprintf(msg, sizeof msg, "%s: OK opens its page", P[p].n);
        confere(uxEditor == 1 && uxOp == AJ_RESOLUCAO, msg);
        { const PonteiroAlvo *v; int n = ponteiro_teste_lista(&v), todos = 0;
          for (int i = 0; i < n; i++) todos += v[i].focar == ajPontEdValor && v[i].h >= 40.0f;
          snprintf(msg, sizeof msg, "%s: %d of %d sizes on the page at once", P[p].n, todos, RES_N);
          confere(todos == RES_N, msg); }
        for (int i = 0; i < 4 && uxEditor == 1; i++) key(SDLK_DOWN);
        quadros(60);
        snprintf(msg, sizeof msg, "%s: four steps down is 1440p", P[p].n);
        confere(uxPendente == RES_1440, msg);
        snprintf(nome, sizeof nome, "tv-resolucao-%s", P[p].n); png(nome);
        if (!strcmp(P[p].n, "telefone")) {   // below the hint the editor is empty: the page behind must not be read there
          int c = contraste(0.06f, 0.65f, 0.94f, 0.88f);
          snprintf(msg, sizeof msg, "%s: nothing shows through the editor (%d)", P[p].n, c);
          confere(c < 40, msg);
        }
        key(SDLK_ESCAPE); quadros(30);
      }
      valor[AJ_LAYOUT_AJUSTES] = layoutAntes; layout_modo_definir(0); tela(1920, 1080); triIniciar(); quadros(4); }
    valor[AJ_RESOLUCAO] = antes; }
}
int main(int argc, char **argv) {
  setvbuf(stdout, NULL, _IONBF, 0);
  char dir[1024];
  if (argc > 1) dirPng = argv[1];
  snprintf(dir, sizeof dir, "%s/nuvio-ajustes-celular-XXXXXX", nvt_dir());
  assert(mkdtemp(dir)); assert(setenv("NUVIO_DADOS", dir, 1) == 0);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
#ifdef __APPLE__
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#endif
  win = SDL_CreateWindow("Settings on touch", 0, 0, 1920, 1920, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win && SDL_GL_CreateContext(win)); glViewport(0, 0, 1920, 1080); gfx_tamanho_alvo(1920, 1080);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(64); IMG_Init(IMG_INIT_PNG);
  gfx_icones_dir("deploy/app/art"); ajustes_recursos("deploy/app/art");
  dados_iniciar(dir); snprintf(dirAjustes, sizeof dirAjustes, "%s", dir); player_dir(dir); fontefalha_dir(dir);
  ajustes_iniciar(); assert(gravar());
  layout_modo_definir(0); layout_tela_definir(1920, 1080);
  ponteiro_iniciar(); ponteiro_teste_toque(1); ponteiro_teste_relogio(agora); ponteiro_teste_janela(1920, 1080);
  quadros(5);
  cartaoCelular();
  if (!falhas) puts("PASS: the preview card on touch screens");
  return falhas ? 1 : 0;
}
