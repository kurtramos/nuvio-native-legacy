// LEGACYTUBE: AS FOLHAS DE PULAR E LIMPAR, FEED E ABAS (Nuvio Legacy+, passo 3;
// mockup "Legacy+ Settings › LegacyTube"). Incluido em ajustes.c depois de
// ajustes_ux_perfil.inc; o desenho mora em ajustes_ux_ltfeed_desenho.inc.
//
//  - "Pulos do SponsorBlock": uma chave por categoria (com a cor dela), OK
//    liga/desliga e grava na hora (a mascara vai em valor[AJ_LT_SB_CATS]).
//  - "Palavras escondidas" / "Canais bloqueados": a primeira linha acrescenta
//    (o teclado da TV), OK numa da lista tira. As listas moram na biblioteca
//    do perfil (ltbib.h), que o LegaSync leva.
//  - "Abas": uma linha por aba com a chave de mostrar. TV: OK mostra/esconde;
//    SEGURAR OK pega a aba e as setas Cima/Baixo a levam; OK ou Voltar solta.
//    Modo Mobile (e quem anda com Esquerda/Direita): as setas de subir/descer
//    de cada linha. O Inicio nao esconde.
enum { LTF_NADA = 0, LTF_SB, LTF_PALAVRAS, LTF_CANAIS, LTF_ABAS };
static int ltfFolha, ltfFoco, ltfCol, ltfPegou, ltfTeclado;
static int ltfOkArmado, ltfOkComer;
static Uint32 ltfOkDesde;
static char ltfAbas[LTF_ABAS_N + 1];

static int ltfLinhas(void) {
  const LtBib *b = legacytube_bib();
  switch (ltfFolha) {
    case LTF_SB: return LTF_SB_N;
    case LTF_PALAVRAS: return 1 + b->nPalavras;
    case LTF_CANAIS: return 1 + b->nBloq;
    case LTF_ABAS: return (int)strlen(ltfAbas);
    default: return 0;
  }
}

// Resumo na linha: "Patrocínio, Autopromoção +3" / "Nenhum".
static const char *ltfSbResumo(void) {
  static char b[200];
  int m = ltf_sb_mascara(valor[AJ_LT_SB_CATS]), n = 0, mostrados = 0;
  size_t k = 0;
  b[0] = 0;
  for (int i = 0; i < LTF_SB_N; i++) if (m & (1 << i)) n++;
  if (!n) return i18n("Nenhum");
  for (int i = 0; i < LTF_SB_N && mostrados < 2; i++) {
    if (!(m & (1 << i))) continue;
    k += (size_t)snprintf(b + k, sizeof b - k, "%s%s", mostrados ? ", " : "", i18n(ltf_sb_nome(i)));
    if (k >= sizeof b) k = sizeof b - 1;
    mostrados++;
  }
  if (n > mostrados) snprintf(b + k, sizeof b - k, " +%d", n - mostrados);
  return b;
}

static void ltfAbrir(int op) {
  uxCancelar();
  ltfFoco = ltfCol = ltfPegou = ltfTeclado = ltfOkArmado = ltfOkComer = 0;
  ltfFolha = op == AJ_LT_SB_CATS ? LTF_SB : op == AJ_LT_PALAVRAS ? LTF_PALAVRAS :
             op == AJ_LT_CANAIS ? LTF_CANAIS : op == AJ_LT_ABAS ? LTF_ABAS : LTF_NADA;
  if (ltfFolha == LTF_ABAS) ltf_abas_normalizar(legacytube_bib()->abas, ltfAbas, sizeof ltfAbas);
}

static void ltfFechar(void) { ltfFolha = LTF_NADA; ltfPegou = ltfOkArmado = ltfOkComer = 0; }

// A ordem das abas vai para a biblioteca do perfil (a padrao = linha nenhuma).
static void ltfAbasGravar(void) {
  LtBib *b = legacytube_bib();
  char padrao[LTF_ABAS_N + 1];
  ltf_abas_normalizar(NULL, padrao, sizeof padrao);
  snprintf(b->abas, sizeof b->abas, "%s", strcmp(ltfAbas, padrao) ? ltfAbas : "");
  legacytube_bib_gravar();
}

static void ltfAbaAlternar(int i) {
  if (!ltf_abas_alternar(ltfAbas, i)) { uxNotificar("O Início fica sempre."); return; }
  ltfAbasGravar();
  uxNotificar("Ajuste salvo neste perfil.");
}
static void ltfAbaMover(int de, int para) {
  int n = (int)strlen(ltfAbas);
  if (de < 0 || de >= n || para < 0 || para >= n || de == para) return;
  ltf_abas_mover(ltfAbas, de, para);
  ltfFoco = para;
  ltfAbasGravar();
}

static void ltfTecladoAbrir(void) {
  static const char alfa[] = "abcdefghijklmnopqrstuvwxyz0123456789 '&-.,!?#@";
  if (ltfFolha == LTF_PALAVRAS) {
    if (legacytube_bib()->nPalavras >= LTB_PALAVRAS) { uxNotificar("A lista está cheia."); return; }
    teclado_abrir_com("Palavra escondida", "Vídeos com ela no título somem do LegacyTube.", LTB_PALAVRA_MAX - 1, alfa, NULL);
  } else {
    if (legacytube_bib()->nBloq >= LTB_BLOQ) { uxNotificar("A lista está cheia."); return; }
    teclado_abrir_com("Canal bloqueado", "O nome do canal, como aparece no LegacyTube.", 99, alfa, NULL);
  }
  teclado_aceitar_utf8(1);
  ltfTeclado = 1;
}

// O teclado da folha fechou (ajustes_atualizar, antes do de mais ninguem).
static void ltfTecladoLer(void) {
  int r;
  if (!ltfTeclado || teclado_aberto()) return;
  r = teclado_resultado();
  if (r == TECLADO_NADA) return;
  ltfTeclado = 0;
  if (r != TECLADO_PRONTO || !teclado_texto()[0]) return;
  { LtBib *b = legacytube_bib();
    int ok = ltfFolha == LTF_PALAVRAS ? ltbib_palavra_add(b, teclado_texto()) : ltbib_bloq_add(b, "", teclado_texto());
    if (ok) { legacytube_bib_gravar(); ltfFoco = ltfLinhas() - 1; uxNotificar("Ajuste salvo neste perfil."); }
    else uxNotificar("Já está na lista."); }
}

static void ltfOk(void) {
  LtBib *b = legacytube_bib();
  switch (ltfFolha) {
    case LTF_SB: {
      int m = ltf_sb_mascara(valor[AJ_LT_SB_CATS]) ^ (1 << ltfFoco);
      if (!definirValorDireto(AJ_LT_SB_CATS, ltf_sb_gravado(m))) { uxNotificar("Não foi possível salvar. O valor anterior foi mantido."); return; }
      uxNotificar("Ajuste salvo neste perfil.");
      break; }
    case LTF_PALAVRAS:
      if (ltfFoco == 0) { ltfTecladoAbrir(); break; }
      if (ltbib_palavra_tirar(b, ltfFoco - 1)) { legacytube_bib_gravar(); uxNotificar("Tirado da lista."); }
      if (ltfFoco >= ltfLinhas()) ltfFoco = ltfLinhas() - 1;
      break;
    case LTF_CANAIS:
      if (ltfFoco == 0) { ltfTecladoAbrir(); break; }
      if (ltbib_bloq_tirar(b, ltfFoco - 1)) { legacytube_bib_gravar(); uxNotificar("Tirado da lista."); }
      if (ltfFoco >= ltfLinhas()) ltfFoco = ltfLinhas() - 1;
      break;
    case LTF_ABAS:
      if (ltfCol == 1) ltfAbaMover(ltfFoco, ltfFoco - 1);
      else if (ltfCol == 2) ltfAbaMover(ltfFoco, ltfFoco + 1);
      else ltfAbaAlternar(ltfFoco);
      break;
    default: break;
  }
}

// Teclas cruas da folha das abas: o OK e decidido no KEYUP (curto = mostrar /
// esconder) ou pelo tempo (segurado = pegar), como o "Audio de outra versao".
// 1 = consumiu.
static int ltfEventoBruto(const SDL_Event *e) {
  SDL_Keycode k;
  if (ltfFolha != LTF_ABAS || teclado_aberto() || (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP)) return 0;
  k = e->key.keysym.sym;
  if (k != SDLK_RETURN && k != SDLK_KP_ENTER) {
    if (e->type == SDL_KEYDOWN) ltfOkArmado = 0;
    return 0;
  }
  if (e->type == SDL_KEYUP) {
    if (ltfOkArmado) { ltfOkArmado = 0; ltfOk(); }
    ltfOkComer = 0;
    return 1;
  }
  if (e->key.repeat || ltfOkComer) return 1;            // as repeticoes do OK segurado
  if (ltfPegou) { ltfPegou = 0; ltfOkComer = 1; uxNotificar("Ajuste salvo neste perfil."); return 1; }   // solta
  if (ltfCol != 0) { ltfOk(); ltfOkComer = 1; return 1; }   // as setas da linha: na hora
  ltfOkArmado = 1; ltfOkDesde = SDL_GetTicks();
  return 1;
}
static void ltfPasso(Uint32 agora) {
  if (!ltfOkArmado || ltfFolha != LTF_ABAS || (Uint32)(agora - ltfOkDesde) < NV_HOLD_MS) return;
  ltfOkArmado = 0; ltfOkComer = 1; ltfPegou = 1; ltfCol = 0;
}

static void ltfEvento(SDL_Keycode k) {
  int n = ltfLinhas();
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) {
    if (ltfPegou) { ltfPegou = 0; uxNotificar("Ajuste salvo neste perfil."); return; }
    ltfFechar(); return;
  }
  if (ltfPegou) {   // a aba pegada anda com as setas
    if (k == SDLK_UP) ltfAbaMover(ltfFoco, ltfFoco - 1);
    if (k == SDLK_DOWN) ltfAbaMover(ltfFoco, ltfFoco + 1);
    return;
  }
  if (k == SDLK_UP && ltfFoco > 0) ltfFoco--;
  if (k == SDLK_DOWN && ltfFoco + 1 < n) ltfFoco++;
  if (ltfFolha == LTF_ABAS) {
    if (k == SDLK_RIGHT && ltfCol < 2) ltfCol++;
    if (k == SDLK_LEFT) { if (ltfCol > 0) ltfCol--; else ltfFechar(); }
    return;   // o OK das abas vem por ltfEventoBruto
  }
  if (k == SDLK_LEFT) { ltfFechar(); return; }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) ltfOk();
}
