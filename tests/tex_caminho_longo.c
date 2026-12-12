// Arte de tela cheia com CAMINHO LONGO (> 512 bytes) sobe em faixas.
//
// TCL, 12/12/2026: uplPath era char[512] e Item.caminho vai a 2048. Com uma
// URL longa (template do Pictorium, addon com configuracao na URL), a copia
// truncada nunca batia com o caminho do item, o passo 1 do tex_bombear
// abortava o envio e o passo 2 reservava a mesma textura de novo, ate o teto
// de 8 ms, em todo quadro. Nada de prioridade menor subia mais, os itens em
// voo chegavam ao teto e nenhum pedido novo ganhava slot (icones em branco).
// Aqui o mesmo arquivo local de 1600x900 (envio em faixas: passa de 1 MB) e
// pedido por um caminho com 560+ bytes ("././...") e precisa ficar pronto; um
// icone de interface pedido depois tambem.
#include <SDL.h>
#include <SDL_image.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "tex_cache.h"
#include "gfx.h"

int main(void) {
  setvbuf(stdout, NULL, _IONBF, 0);
  assert(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) == 0); IMG_Init(IMG_INIT_PNG | IMG_INIT_JPG);
#ifdef NV_LINUX_DESKTOP
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
  SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2); SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
  SDL_Window *win = SDL_CreateWindow("texlongo", 0, 0, 64, 64, SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);
  assert(win);
  SDL_GLContext gl = SDL_GL_CreateContext(win); assert(gl);
  gfx_tamanho_alvo(1920, 1080); assert(gfx_iniciar());
  assert(tex_iniciar(48));
  char longo[1200];
  size_t n = (size_t)snprintf(longo, sizeof longo, "deploy/app/art/");
  while (n < 560) n += (size_t)snprintf(longo + n, sizeof longo - n, "./");
  snprintf(longo + n, sizeof longo - n, "12.jpg");
  assert(strlen(longo) > 512);
  int quadros = -1;
  for (int f = 0; f < 400 && quadros < 0; f++) {
    if (tex_obter_hero(longo)) quadros = f;
    tex_bombear(3); tex_novo_quadro(); SDL_Delay(5);
  }
  printf("hero with a %zu-byte path ready after %d frames\n", strlen(longo), quadros);
  assert(quadros >= 0);
  { int q = -1;
    for (int f = 0; f < 100 && q < 0; f++) {
      if (tex_obter_icone_ui("deploy/app/art/icones/check.png", 30)) q = f;
      (void)tex_obter_hero(longo);
      tex_bombear(3); tex_novo_quadro(); SDL_Delay(5);
    }
    printf("UI icon ready after %d frames\n", q);
    assert(q >= 0 && q <= 20); }
  printf("PASS: strip upload of a long path completes; the upload pump does not spin\n");
  tex_encerrar();
  SDL_GL_DeleteContext(gl); SDL_DestroyWindow(win); SDL_Quit();
  return 0;
}
