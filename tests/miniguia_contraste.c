// O mini guia sobre o video: a UI e composta pelo alfa por cima do plano de
// video, entao o contraste depende do quadro que esta tocando. Aqui a faixa e
// desenhada sobre o furo real, composta sobre video branco e preto, e cada
// texto tem de passar de 4,5:1 nos dois. Com um argumento, grava as capturas
// 1920x1080 sobre um quadro claro e um escuro.
#include "epg.h"
// Metade das capturas mostra a grade que falhou, metade a que carrega.
static int gradeFalhou;
static int testeEstadoFonte(const char *k) { return gradeFalhou ? EPG_FALHOU : epg_fonte_estado(k); }
#define epg_fonte_estado(k) testeEstadoFonte(k)
#include "../src/guia.c"
#include "catalogo.h"
#include "tex_cache.h"
#include "video.h"
#include <SDL2/SDL_image.h>
#include <assert.h>

#define TW 1920
#define TH 1080
static unsigned char *ui, *quadro;
static int falhas;

static void hora(time_t t, char *d, size_t n) {
  struct tm g; gmtime_r(&t, &g); strftime(d, n, "%Y%m%d%H%M%S +0000", &g);
}
static void prog(char *x, size_t n, const char *canal, time_t i, time_t f, const char *tit) {
  char a[32], b[32]; size_t u = strlen(x);
  hora(i, a, sizeof a); hora(f, b, sizeof b);
  snprintf(x + u, n - u, "<programme start=\"%s\" stop=\"%s\" channel=\"%s\"><title>%s</title></programme>", a, b, canal, tit);
}
static void semear(void) {
  static const char *const N[] = { "TV Litoral", "Canal Serra", "TV Central", "Rede Norte", "TV Planalto" };
  time_t m = (time(NULL) / 1800) * 1800;
  static char xml[6000];
  stagingZerar(); sTeto = 30000;
  int f = sFonte(LTV_M3U, "ficticia", "Lista", "");
  for (int i = 0; i < 5; i++) {
    char id[16], epg[16]; GCru c = {0};
    snprintf(id, sizeof id, "f%d", i); snprintf(epg, sizeof epg, "x%d", i);
    c.id = id; c.nome = N[i]; c.numero = 131 + i; c.grupo = "Abertos";
    c.epgId = i == 0 || i == 4 ? "" : epg; c.logo = c.desc = c.tvgNome = c.url = c.ua = c.ref = "";
    sGrupoInfo(f, c.grupo, 1); sCanalAdd(f, &c); sLtvF[f].total++;
  }
  favLido = 1; adotarStaging(); estado = G_PRONTO;
  snprintf(xml, sizeof xml, "<tv><channel id=\"x1\"><display-name>a</display-name></channel><channel id=\"x2\">"
           "<display-name>b</display-name></channel><channel id=\"x3\"><display-name>c</display-name></channel>");
  prog(xml, sizeof xml, "x1", m - 1800, m + 2700, "Tarde na Serra");
  prog(xml, sizeof xml, "x1", m + 2700, m + 5400, "Jornal da Serra");
  prog(xml, sizeof xml, "x1", m + 5400, m + 9000, "Cinema em Casa");
  prog(xml, sizeof xml, "x2", m - 1800, m + 3600, "Sem Fronteiras");
  prog(xml, sizeof xml, "x2", m + 3600, m + 9000, "Especial de Natal");
  prog(xml, sizeof xml, "x3", m - 900, m + 1800, "Roda de Conversa");
  prog(xml, sizeof xml, "x3", m + 1800, m + 9000, "Festival de Inverno");
  strcat(xml, "</tv>");
  Uint32 w0 = SDL_GetTicks();
  while (epg_estado() == EPG_BAIXANDO && SDL_GetTicks() - w0 < 5000) { epg_passo(); SDL_Delay(1); }
  assert(epg_xml_processar(xml) == 7);
  guia_epg_manual_definir("f1", "", "x1"); guia_epg_manual_definir("f2", "", "x2"); guia_epg_manual_definir("f3", "", "x3");
}

static void desenhar(SDL_Window *w) {
  GfxRect tela = { 0, 0, NV_TELA_W, NV_TELA_H };
  for (int q = 0; q < 60; q++) {
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(6); gfx_novo_quadro();
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    gfx_furo(tela);
    bandaUlt = SDL_GetTicks();
    guia_desenhar(SDL_GetTicks());
    if (q == 59) glReadPixels(0, 0, TW, TH, GL_RGBA, GL_UNSIGNED_BYTE, ui);
    SDL_GL_SwapWindow(w);
  }
}
// Um quadro de video sintetico: claro (estudio branco com formas) ou escuro.
static void quadroPixel(int claro, int x, int y, float *c) {
  float k = (float)(x + y) / (TW + TH), r1 = hypotf(x - 1300.0f, y - 620.0f), r2 = hypotf(x - 520.0f, y - 860.0f);
  if (claro) {
    c[0] = 245 - 18 * k; c[1] = 243 - 22 * k; c[2] = 236 - 30 * k;
    if (r1 < 300) { c[0] = 236; c[1] = 164; c[2] = 186; }
    if (r2 < 190) { c[0] = 250; c[1] = 226; c[2] = 70; }
    if (x > 1500 && y > 520) { c[0] = c[1] = c[2] = 255; }
  } else {
    c[0] = 14 + 18 * k; c[1] = 20 + 22 * k; c[2] = 34 + 30 * k;
    if (r1 < 300) { c[0] = 52; c[1] = 26; c[2] = 38; }
    if (r2 < 190) { c[0] = 18; c[1] = 48; c[2] = 52; }
  }
}
// O SurfaceFlinger soma a UI ja multiplicada pelo alfa: cor + (1 - alfa) x video.
static void compor(int modo) {   // 0 preto, 1 branco, 2 escuro, 3 claro
  for (int y = 0; y < TH; y++) for (int x = 0; x < TW; x++) {
    const unsigned char *p = ui + ((TH - 1 - y) * TW + x) * 4;
    unsigned char *d = quadro + (y * TW + x) * 4;
    float v[3] = { 0, 0, 0 }, t = 1.0f - p[3] / 255.0f;
    if (modo == 1) v[0] = v[1] = v[2] = 255;
    else if (modo) quadroPixel(modo == 3, x, y, v);
    for (int i = 0; i < 3; i++) d[i] = (unsigned char)fminf(255.0f, p[i] + t * v[i] + 0.5f);
    d[3] = 255;
  }
}
static void salvar(const char *pre, const char *nome) {
  char arq[700]; SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(quadro, TW, TH, 32, TW * 4, SDL_PIXELFORMAT_RGBA32);
  snprintf(arq, sizeof arq, "%s-%s.png", pre, nome); assert(s && IMG_SavePNG(s, arq) == 0);
  SDL_FreeSurface(s); printf("captura: %s\n", arq);
}
static double linear(double c) { c /= 255.0; return c <= 0.04045 ? c / 12.92 : pow((c + 0.055) / 1.055, 2.4); }
static int cmp(const void *a, const void *b) { double x = *(const double *)a, y = *(const double *)b; return x < y ? -1 : x > y; }
// Contraste do texto da caixa: a mediana e o fundo, os 1,5% mais afastados dele a
// tinta (os mais claros, ou os mais escuros no cartao em foco).
static void medirLado(const char *onde, const char *que, float x, float y, float w, float h, int escuro) {
  static double l[400 * 80]; int n = 0;
  for (int j = (int)y; j < (int)(y + h); j++) for (int i = (int)x; i < (int)(x + w) && n < (int)(sizeof l / sizeof *l); i++) {
    const unsigned char *p = quadro + (j * TW + i) * 4;
    l[n++] = 0.2126 * linear(p[0]) + 0.7152 * linear(p[1]) + 0.0722 * linear(p[2]);
  }
  qsort(l, (size_t)n, sizeof *l, cmp);
  double c = escuro ? (l[n / 2] + 0.05) / (l[(int)(n * 0.015)] + 0.05) : (l[(int)(n * 0.985)] + 0.05) / (l[n / 2] + 0.05);
  int ok = c >= 4.5; falhas += !ok;
  printf("%s %-28s %-18s %5.1f:1\n", ok ? "ok  " : "FORA", onde, que, c);
}
#define medir(onde, que, x, y, w, h) medirLado(onde, que, x, y, w, h, 0)
// Os lugares de src/guia_rapido.inc: o canal em foco e o primeiro dos tres.
static void medirTudo(const char *onde) {
  float y0 = GR_Y + 50.0f, y1 = y0 + GR_PASSO + GR_CRESCE, y2 = y1 + GR_PASSO, yc = y0 + GR_CRESCE * 0.5f;
  medir(onde, "canais n de n", 76.0f, GR_Y + 18.0f, 150.0f, 24.0f);
  medir(onde, "canal em foco", 150.0f, yc + 15.0f, 110.0f, 28.0f);
  medir(onde, "numero, em foco", 150.0f, yc + 44.0f, 110.0f, 20.0f);
  medirLado(onde, "no ar em foco", GR_FX + 20.0f, y0 + 12.0f, 130.0f, 30.0f, 1);
  medirLado(onde, "hora em foco", GR_FX + 20.0f, y0 + 45.0f, 130.0f, 22.0f, 1);
  medirLado(onde, "faltam, em foco", GR_FX + 20.0f, y0 + 71.0f, 110.0f, 22.0f, 1);
  medir(onde, "canal", 150.0f, y1 + 15.0f, 110.0f, 28.0f);
  medir(onde, "numero do canal", 150.0f, y1 + 44.0f, 110.0f, 20.0f);
  medir(onde, "no ar", GR_FX + 20.0f, y1 + 12.0f, 130.0f, 28.0f);
  medir(onde, "hora do programa", GR_FX + 20.0f, y1 + 44.0f, 110.0f, 20.0f);
  medir(onde, "sem grade", GR_FX + 20.0f, y2 + 12.0f, 130.0f, 28.0f);
}

int main(int argc, char **argv) {
  char arq[1024], nome[80];
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  snprintf(arq, sizeof arq, "%s/ajustes.txt", getenv("NUVIO_DADOS"));
  epg_so_provedores(1); dados_iniciar(getenv("NUVIO_DADOS"));
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  SDL_Window *w = SDL_CreateWindow("miniguia", 0, 0, TW, TH, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(w && SDL_GL_CreateContext(w)); IMG_Init(IMG_INIT_PNG);
  glViewport(0, 0, TW, TH); gfx_tamanho_alvo(TW, TH);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(64); gfx_icones_dir("deploy/app/art");
  ui = malloc(TW * TH * 4); quadro = malloc(TW * TH * 4); assert(ui && quadro);
  ajustes_dir(getenv("NUVIO_DADOS")); ajustes_iniciar();
  semear();
  CatItem tv = { .tipo = "channel", .imdb = "f2", .titulo = "TV Central" };
  static const VideoSimulacao sim = { .aceita = 1, .pronto = 1, .tocando = 1 };
  cat_definir(&tv, 1); player_abrir(0, NULL); player_marcar_canal(&tv);
  video_simular(&sim); player_definir_fonte("https://example.invalid/c.m3u8");
  guia_overlay_abrir(); entrada = 1; guia_focar_id("f2");
  for (int vidro = 1; vidro >= 0; vidro--) for (int transp = 1; transp >= 0; transp--) {
    static const char *const V[] = { "preto", "branco", "escuro", "claro" };
    ajustes_shot_valor("vidroLocal", vidro ? 0 : 1);
    ajustes_definir_guia_transparente(transp);
    assert(ajustes_vidro() == vidro && ajustes_guia_transparente() == transp);
    entrada = 1; gradeFalhou = transp; desenhar(w);
    for (int m = 0; m < 4; m++) {
      compor(m);
      snprintf(nome, sizeof nome, "%s, %s, %s", vidro ? "vidro" : "solido", transp ? "translucido" : "opaco", V[m]);
      medirTudo(nome);
      snprintf(nome, sizeof nome, "%s-%s-%s", vidro ? "vidro" : "solido", transp ? "translucido" : "opaco", V[m]);
      if (argc > 1 && (transp || m == 3)) salvar(argv[1], nome);
    }
  }
  printf("miniguia_contraste: %d fora de 4,5:1\n", falhas);
  return falhas ? 1 : 0;
}
