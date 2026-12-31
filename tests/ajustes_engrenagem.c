// A engrenagem de uma aba (Guia, Arena, LegacyTube, LegacyMusic, conta do YouTube): Voltar no
// grupo aberto sai dos Ajustes, e o app devolve a aba (app.c, ajustesOrigem). Mais fundo, ou
// depois de Esquerda, Voltar sobe um nivel como sempre.
#define NV_TOUCH_UI 1
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
static void tecla(SDL_Keycode k) { SDL_Event e; memset(&e, 0, sizeof e); e.type = SDL_KEYDOWN; e.key.keysym.sym = k; ajustes_evento(&e); }
static void abrir(int m) { ajustes_abrir_modulo(m); ajustes_iniciar(); assert(!ajustes_quer_sair() && triIlha == TRI_LISTA && focoOp >= 0); }
int main(void) {
  char dir[1024]; snprintf(dir, sizeof dir, "%s/nuvio-engrenagem-XXXXXX", nvt_dir()); assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1); dados_iniciar(dir); ajustes_dir(dir); valor[AJ_ANIM] = 1;
  // LegacyTube, LegacyMusic e a conta do YouTube so existem no Android (ajOpcaoDisponivel).
  static const int OPS[] = { AJ_GUIA_CATEGORIAS, AJ_ARENA_ESCONDER_PLACAR, AJ_LT_QUALIDADE, AJ_LM_QUALIDADE, AJ_YT_CONTA };
  int vistos = 0;
  for (int m = 1; m <= 5; m++) {
    int sub, pai, i;
    if (!ajOpcaoDisponivel(OPS[m - 1])) continue;
    vistos++;
    abrir(m); sub = triSubmenu; pai = triPai;
    tecla(SDLK_ESCAPE); if (!ajustes_quer_sair()) { printf("modulo %d: Voltar nao saiu dos Ajustes\n", m); return 1; }
    // Outra linha do mesmo grupo: ainda sai.
    abrir(m); tecla(SDLK_DOWN); assert(triSubmenu == sub && triPai == pai); tecla(SDLK_ESCAPE); assert(ajustes_quer_sair());
    // Um editor aberto fecha primeiro.
    abrir(m); if (focoOp >= 0 && OPCOES[focoOp].tipo == OP_ESCOLHA && !inativa(focoOp)) {
      uxAbrirEditor(focoOp);
      if (uxEditor) { tecla(SDLK_ESCAPE); assert(!uxEditor && !ajustes_quer_sair()); tecla(SDLK_ESCAPE); assert(ajustes_quer_sair()); }
    }
    // Esquerda sobe um nivel; dali em diante Voltar e o de sempre, ate a raiz.
    abrir(m); tecla(SDLK_LEFT); assert(!ajustes_quer_sair() && (triSubmenu != sub || triPai != pai || triIlha != TRI_LISTA));
    for (i = 0; i < 6 && !ajustes_quer_sair() && triIlha == TRI_LISTA; i++) tecla(SDLK_ESCAPE);
    assert(!ajustes_quer_sair() && triIlha == TRI_SECOES);
  }
  // Sem a engrenagem nada muda: Voltar sobe um nivel.
  assert(vistos >= 1);
  ajustes_iniciar(); focarOpcao(AJ_ARENA_ESCONDER_PLACAR); tecla(SDLK_ESCAPE); assert(!ajustes_quer_sair());
  puts("ajustes_engrenagem: ok"); return 0;
}
