// REPLAY IN THE QUICK GUIDE: over the picture, going back in time, OK plays the
// recording of every channel that keeps one (an M3U list with catch-up here; Xtream
// goes through xtream_url_catchup), with the headers of the list. The cell drawn in
// focus is the one OK acts on, and its hint says what OK does.
//
//   bash tests/guia_replay.sh              the checks
//   bash tests/guia_replay.sh /tmp/x/shot  + x/shot-now.bmp, -later.bmp, -earlier.bmp
#include "../src/guia.c"
#include "catalogo.h"
#include <assert.h>

#define TW 1920
#define TH 1080
#define ORIGIN "Referer: https://example.invalid/\nOrigin: https://example.invalid\n"
static int failures;
#define CHECK(ok, name) do { \
  if (!(ok)) { fprintf(stderr, "FAIL: %s (line %d)\n", name, __LINE__); failures++; } \
  else puts("PASS: " name); \
} while (0)

static void hora(time_t t, char *d, size_t n) { struct tm g; gmtime_r(&t, &g); strftime(d, n, "%Y%m%d%H%M%S +0000", &g); }
static void prog(char *x, size_t n, const char *canal, time_t i, time_t f, const char *tit) {
  char a[32], b[32]; size_t u = strlen(x);
  hora(i, a, sizeof a); hora(f, b, sizeof b);
  snprintf(x + u, n - u, "<programme start=\"%s\" stop=\"%s\" channel=\"%s\"><title>%s</title></programme>", a, b, canal, tit);
}
// f0: a list with catch-up and a header block. f1: the same list, no catch-up. f2: only a Referer.
static void semear(time_t m) {
  static const char *const N[] = { "Canal Serra", "TV Central", "Rede Norte" };
  static char xml[6000], arq[80];
  int f;
  stagingZerar(); sTeto = 30000;
  f = sFonte(LTV_M3U, "fixture", "Lista", "");
  assert(carq_codificar("shift", "", 3, "http://iptv.invalid/live/1.m3u8", arq, sizeof arq));
  for (int i = 0; i < 3; i++) {
    char id[16], epg[16], url[64]; GCru c = {0};
    snprintf(id, sizeof id, "m3u:f%d", i); snprintf(epg, sizeof epg, "x%d", i); snprintf(url, sizeof url, "http://iptv.invalid/live/%d.m3u8", i);
    c.id = id; c.nome = N[i]; c.numero = 131 + i; c.grupo = "Abertos"; c.epgId = epg; c.url = url;
    c.logo = c.desc = c.tvgNome = ""; c.ua = "Fixture agent";
    c.ref = i == 2 ? "https://example.invalid/" : ORIGIN;
    c.arq = i == 1 ? "" : arq;
    sGrupoInfo(f, c.grupo, 1); assert(sCanalAdd(f, &c)); sLtvF[f].total++;
  }
  favLido = 1; adotarStaging(); estado = G_PRONTO;
  snprintf(xml, sizeof xml, "<tv>");
  for (int i = 0; i < 3; i++) {
    char epg[16]; size_t u = strlen(xml);
    snprintf(epg, sizeof epg, "x%d", i);
    snprintf(xml + u, sizeof xml - u, "<channel id=\"%s\"><display-name>%s</display-name></channel>", epg, N[i]);
    prog(xml, sizeof xml, epg, m - 7200, m - 1800, "Earlier show");
    prog(xml, sizeof xml, epg, m - 1800, m + 3600, "Show on now");
    prog(xml, sizeof xml, epg, m + 3600, m + 10800, "Later show");
  }
  strcat(xml, "</tv>");
  assert(epg_xml_processar(xml) == 9);
  for (int i = 0; i < 3; i++) {
    char id[16], epg[16];
    snprintf(id, sizeof id, "m3u:f%d", i); snprintf(epg, sizeof epg, "x%d", i);
    guia_epg_manual_definir(id, "", epg);
  }
}

static unsigned char *px;
static void desenhar(SDL_Window *w, const char *pre, const char *nome) {
  for (int q = 0; q < 12; q++) {
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(6); gfx_novo_quadro();
    glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
    bandaUlt = SDL_GetTicks();
    guia_desenhar(SDL_GetTicks());
    if (q == 11) glReadPixels(0, 0, TW, TH, GL_RGBA, GL_UNSIGNED_BYTE, px);
    SDL_GL_SwapWindow(w);
  }
  if (pre) {
    char arq[700]; SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, TW, TH, 32, SDL_PIXELFORMAT_RGBA32);
    assert(s);
    for (int y = 0; y < TH; y++) memcpy((char *)s->pixels + y * s->pitch, px + (TH - 1 - y) * TW * 4, TW * 4);
    snprintf(arq, sizeof arq, "%s-%s.bmp", pre, nome); assert(SDL_SaveBMP(s, arq) == 0);
    SDL_FreeSurface(s); printf("captura: %s\n", arq);
  }
}
// The light card of the focus covers this point (between two lines of its text).
static int claro(float x, float y) {
  const unsigned char *p = px + ((TH - 1 - (int)y) * TW + (int)x) * 4;
  return p[0] > 200 && p[1] > 200 && p[2] > 200;
}
static void foco(const char *id, int minutos) {
  pediuCanal = 0; memset(&pedido, 0, sizeof pedido); catchupLimpar();
  if (!guia_overlay_aberta()) guia_overlay_abrir();
  entrada = 1; guia_focar_id(id); janelaDesl = minutos;
}
static const char *dica(void) {
  GCanal *c = linhaItem(focoLin, focoCol); EpgProg p; time_t t = time(NULL);
  if (!programaFocado(c, &p)) return "?";
  return grOk(c, &p, t, p.ini > t ? guia_lembrete_achar(c->id, p.ini, p.titulo) : -1);
}

int main(int argc, char **argv) {
  char url[NV_MEDIA_URL_MAX], tit[160], esperado[64];
  const char *pre = argc > 1 ? argv[1] : NULL;
  time_t m = (time(NULL) / 1800) * 1800;
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0);
  epg_so_provedores(1); dados_iniciar(getenv("NUVIO_DADOS"));
  SDL_Window *w = SDL_CreateWindow("replay", 0, 0, TW, TH, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN);
  assert(w && SDL_GL_CreateContext(w));
  glViewport(0, 0, TW, TH); gfx_tamanho_alvo(TW, TH);
  assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(64); gfx_icones_dir("deploy/app/art");
  px = malloc(TW * TH * 4); assert(px);
  ajustes_dir(getenv("NUVIO_DADOS")); ajustes_iniciar(); lembrete_carregar(1);
  semear(m);
  const float yCartao = GR_Y + 50.0f + 40.0f;   // inside the card in focus, first row

  // Now: OK watches the channel.
  foco("m3u:f0", 0);
  CHECK(!strcmp(dica(), "Assistir"), "the show on now says Watch");
  desenhar(w, pre, "now");
  // Earlier, a channel that keeps its programmes: the card moves with the time and OK plays the recording.
  foco("m3u:f0", -90);
  CHECK(!strcmp(dica(), "Assistir"), "a past show the channel keeps says Watch");
  desenhar(w, pre, "earlier");
  CHECK(claro(GR_FX + 8.0f, yCartao), "going back, the card in focus is the first one of the window");
  acaoOk();
  CHECK(pediuCanal && !strcmp(pedido.imdb, "m3u:f0"), "OK opens the channel");
  CHECK(!guia_catchup_consumir("m3u:f1", url, sizeof url, tit, sizeof tit), "the recording is not for another channel");
  CHECK(guia_catchup_consumir("m3u:f0", url, sizeof url, tit, sizeof tit) && !strcmp(tit, "Earlier show"), "with its recording");
  snprintf(esperado, sizeof esperado, "/live/0.m3u8?utc=%lld&lutc=", (long long)(m - 7200));
  CHECK(strstr(url, esperado) != NULL, "at the start of the programme");
  CHECK(!strcmp(guia_catchup_cabecalhos(), "User-Agent: Fixture agent\n" ORIGIN), "with the header block of the list, once");
  CHECK(!guia_catchup_consumir("m3u:f0", url, sizeof url, tit, sizeof tit), "and only one time");
  // A list with only a Referer.
  foco("m3u:f2", -90); acaoOk();
  CHECK(guia_catchup_consumir("m3u:f2", url, sizeof url, tit, sizeof tit) &&
        !strcmp(guia_catchup_cabecalhos(), "User-Agent: Fixture agent\nReferer: https://example.invalid/"), "a list with only a Referer");
  // A channel that keeps nothing: no hint, and OK does not leave the picture.
  foco("m3u:f1", -90);
  CHECK(dica() == NULL, "a past show nobody kept offers nothing");
  acaoOk();
  CHECK(!pediuCanal && !guia_catchup_consumir("m3u:f1", url, sizeof url, tit, sizeof tit), "and OK stays on the picture");
  // Later: the reminder.
  foco("m3u:f0", 90);
  CHECK(!strcmp(dica(), "Lembrar"), "a show that has not started says Remind me");
  acaoOk();
  CHECK(!pediuCanal && !strcmp(dica(), "Cancelar lembrete"), "OK sets the reminder and then offers to cancel it");
  desenhar(w, pre, "later");
  CHECK(claro(GR_FX + 8.0f, yCartao), "going ahead, the card in focus is the first one of the window");
  acaoOk();
  CHECK(!strcmp(dica(), "Lembrar"), "OK again takes it away");
  printf("guia_replay: %d failures\n", failures);
  return failures ? 1 : 0;
}
