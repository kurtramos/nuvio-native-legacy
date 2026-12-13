// ENVIAR PARA A TV: A FOLHA "APARELHOS PAREADOS" (Nuvio Legacy+ step 4,
// cast.h). Incluido em ajustes.c depois de ajustes_ux_ltfeed.inc; o desenho
// mora em ajustes_ux_cast_desenho.inc. Uma linha por par (as TVs para onde
// este aparelho envia e os celulares que esta TV aceita sem perguntar); OK
// tira da lista (o segredo some deste aparelho; na proxima vez o codigo volta).
static int cpfAberta, cpfFoco, cpfN;
static CpPar cpfLista[CP_PARES_MAX];

static void cpfRecarregar(void) {
  cpfN = cast_pares(cpfLista, CP_PARES_MAX);
  if (cpfFoco >= cpfN) cpfFoco = cpfN > 0 ? cpfN - 1 : 0;
}
static void cpfAbrir(void) {
  uxCancelar();
  cpfAberta = 1; cpfFoco = 0;
  cpfRecarregar();
}
static void cpfFechar(void) { cpfAberta = 0; }
static void cpfOk(void) {
  if (cpfFoco < 0 || cpfFoco >= cpfN) return;
  if (cast_par_remover(cpfLista[cpfFoco].id, cpfLista[cpfFoco].papel)) uxNotificar("Tirado da lista.");
  cpfRecarregar();
}
static void cpfEvento(SDL_Keycode k) {
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE || k == SDLK_LEFT) { cpfFechar(); return; }
  if (k == SDLK_UP && cpfFoco > 0) cpfFoco--;
  if (k == SDLK_DOWN && cpfFoco + 1 < cpfN) cpfFoco++;
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) cpfOk();
}
