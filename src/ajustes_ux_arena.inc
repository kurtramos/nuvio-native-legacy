// LEGACY ARENA: FOLHAS DE AJUSTES (Nuvio Legacy+ step 5, arena.h).
// Incluido em ajustes.c depois de ajustes_ux_cast.inc; desenho em
// ajustes_ux_arena_desenho.inc. Uma folha unificada com tres modos:
//   1 = Ligas favoritas (OK liga/desliga)
//   2 = Times seguidos (OK remove; adicionar pela tela Legacy Arena)
//   3 = Lembretes de jogos (OK remove)
static int arfModo, arfFoco;

static int arfTotal(void) {
  if (arfModo == 1) return ar_ligas_n();
  if (arfModo == 2) return arena_seguidos(NULL, 0);
  if (arfModo == 3) return arena_lembretes(NULL, 0);
  return 0;
}
static void arfAbrir(int modo) {
  uxCancelar();
  arfModo = modo;
  arfFoco = 0;
}
static void arfFechar(void) { arfModo = 0; }
static void arfOk(void) {
  int n = arfTotal();
  if (arfFoco < 0 || arfFoco >= n) return;
  if (arfModo == 1) {
    arena_liga_favorita_alternar(arfFoco);
  } else if (arfModo == 2) {
    ArSeguido s[AR_MAX_SEGUIDOS];
    if (arfFoco < arena_seguidos(s, AR_MAX_SEGUIDOS)) {
      arena_seguir_alternar(s[arfFoco].chave, s[arfFoco].nome, s[arfFoco].sigla, s[arfFoco].ligaIdx);
      uxNotificar("Tirado da lista.");
    }
  } else if (arfModo == 3) {
    ArLembrete l[AR_MAX_LEMBRETES];
    if (arfFoco < arena_lembretes(l, AR_MAX_LEMBRETES)) {
      if (arena_lembrete_remover(l[arfFoco].chave)) uxNotificar("Tirado da lista.");
    }
  }
  n = arfTotal();
  if (arfFoco >= n) arfFoco = n > 0 ? n - 1 : 0;
}
static void arfEvento(SDL_Keycode k) {
  int n = arfTotal();
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE || k == SDLK_LEFT) { arfFechar(); return; }
  if (k == SDLK_UP && arfFoco > 0) arfFoco--;
  if (k == SDLK_DOWN && arfFoco + 1 < n) arfFoco++;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) arfOk();
}
