// Fotos da lista de canais e das folhas dela, na TV e no celular (em pe, deitado, pequeno) e no tablet.
//   canallista_celular_shot <prefixo> [filtro]
#include "canallista_amostra.h"
#include "../src/canallista.c"
#include "canallista_amostra.inc"
#include <assert.h>
static int TW = 1920, TH = 1080;
static unsigned char *px;
static void foto(SDL_Window *w, const char *pre, const char *tela, const char *cena) {
  char nome[600];
  for (int q = 0; q < 14; q++) {
    Uint32 t = SDL_GetTicks();
    SDL_PumpEvents(); txt_novo_quadro(); tex_novo_quadro(); tex_bombear(6); gfx_novo_quadro();
    // Um video qualquer por baixo: um degrade, para ver o que a folha deixa passar.
    { static const float p[2] = { 0, 1 }; static const unsigned c[2] = { 0x35596eff, 0x8a5a3cff };
      glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT);
      float vh = NV_LAYOUT_REAL_W * 9.0f / 16.0f; if (vh > NV_LAYOUT_REAL_H) vh = NV_LAYOUT_REAL_H;
      gfx_degrade((GfxRect){ 0, (NV_LAYOUT_REAL_H - vh) * 0.5f, NV_LAYOUT_REAL_W, vh }, 0, 0, 2, p, c); }
    if (modo == M_LISTA) canallista_passo(0.06f, t);
    if (modo) vis = 1.0f;
    canallista_desenhar(t);
    if (q == 13) {
      SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, TW, TH, 32, SDL_PIXELFORMAT_RGBA32);
      glReadPixels(0, 0, TW, TH, GL_RGBA, GL_UNSIGNED_BYTE, px);
      for (int y = 0; y < TH; y++) memcpy((char *)s->pixels + y * s->pitch, px + (TH - 1 - y) * TW * 4, (size_t)TW * 4);
      snprintf(nome, sizeof nome, "%s-%s-%s.bmp", pre, tela, cena); SDL_SaveBMP(s, nome); SDL_FreeSurface(s); printf("captura %s\n", nome);
    }
    SDL_GL_SwapWindow(w);
  }
}
int main(int argc, char **argv) {
  static const struct { const char *n; int w, h, m; } L[] = { { "tv", 1920, 1080, 0 }, { "fone", 1080, 2340, 1 }, { "deitado", 2340, 1080, 1 },
                                                             { "pequeno", 720, 1280, 1 }, { "pequenodeitado", 1280, 720, 1 }, { "tablet", 1600, 2560, 1 },
                                                             { "dobravel", 1812, 2176, 1 } };
  const char *pre = argc > 1 ? argv[1] : "canallista", *so = argc > 2 ? argv[2] : "";
  SDL_Window *w;
  SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER); dados_iniciar(getenv("NUVIO_DADOS"));
  SDL_GL_SetAttribute(SDL_GL_ALPHA_SIZE, 8);
  w = SDL_CreateWindow("canallista", 0, 0, 1920, 1080, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN); SDL_GL_CreateContext(w);
  px = malloc(2600 * 2600 * 4);
  glViewport(0, 0, TW, TH); gfx_tamanho_alvo(TW, TH); assert(gfx_iniciar() && txt_iniciar("deploy/app", 1)); tex_iniciar(64); gfx_icones_dir("deploy/app/art");
  ajustes_dir(getenv("NUVIO_DADOS")); ajustes_iniciar();
  for (int k = 0; k < (int)(sizeof L / sizeof *L); k++) {
    if (*so && strcmp(so, L[k].n)) continue;
    TW = L[k].w; TH = L[k].h; SDL_SetWindowSize(w, TW, TH); SDL_PumpEvents(); layout_tela_definir(TW, TH); layout_modo_definir(L[k].m); glViewport(0, 0, TW, TH); gfx_tamanho_alvo(TW, TH);
    cat = 0;
    assert(canallista_abrir()); foto(w, pre, L[k].n, "lista");
    listaTecla(SDLK_LEFT); catT = 1; foto(w, pre, L[k].n, "categorias");
    amFav[1] = amFav[6] = amFav[9] = amFixo[1] = 1; catTrocar(1); catEntrar(); catT = 0; foto(w, pre, L[k].n, "favoritos");
    amFav[1] = amFav[6] = amFav[9] = 0; montar(); categorias = 1; catT = 1; foto(w, pre, L[k].n, "favoritos-vazio");
    cat = 0; canallista_abrir(); foco = amBloq; pinAbrir(); pinA = 1; snprintf(pin, sizeof pin, "12"); pinFoco = 2; foto(w, pre, L[k].n, "pin"); pinLimpar();
    canallista_recentes(); foto(w, pre, L[k].n, "recentes");
    focoOpc = 0; modo = M_OPCOES; foto(w, pre, L[k].n, "opcoes");
    amJogo(JA_NUMEROS); foto(w, pre, L[k].n, "jogo-numeros");
    amJogo(JA_LANCES); jgFoco = 1; foto(w, pre, L[k].n, "jogo-lances");
    amJogo(JA_TABELA); foto(w, pre, L[k].n, "jogo-tabela");
    amJogo(JA_OUTROS); jgFoco = 1; foto(w, pre, L[k].n, "jogo-outros");
    amOculto = 1; amJogo(JA_NUMEROS); jgFoco = 0; foto(w, pre, L[k].n, "jogo-oculto"); amOculto = 0;
    amJogo(JA_OUTROS); jtSoAviso = 1; jtFoco = 1; modo = M_JUNTOS; foto(w, pre, L[k].n, "juntos");
    canallista_fechar(); saiModo = 0; vis = 0;
    memset(&jgGol, 0, sizeof jgGol); jgGol.ev = jgOutro[1]; jgGol.quem = 0; jgGol.canal = 15; jgGol.desde = SDL_GetTicks() | 1u; jgGol.a = 1; foto(w, pre, L[k].n, "gol"); memset(&jgGol, 0, sizeof jgGol);
    faixaOn = 1; faixaA = 1; faixaDesde = SDL_GetTicks(); foto(w, pre, L[k].n, "faixa"); faixaOn = 0; faixaA = 0;
  }
  SDL_Quit();
  return 0;
}
