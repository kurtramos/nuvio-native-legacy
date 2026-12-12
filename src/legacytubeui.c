// Ver legacytubeui.h.
//
// O VISUAL E O DO APP, NAO O DE UM SITE (dono, 12/12: "premium, facil de
// entender, moderno e, acima de tudo, no tema do Native Legacy"). O mockup
// aprovado (TubeHome / TubeWatch) da o ARRANJO e o CONTEUDO; cada peca e a do
// app: a barra de abas e a A27 do menu de cima (trilha gfx_chrome, capsula de
// selecao #F3F2EF a 18%, capsula de foco opaca com tinta #121316), os cartoes
// sao GFX_CARD com o foco comum de focoprof.h (crescimento OU anel, os
// mesmos Ajustes da Home), os botoes sao os de botoes.h (o Play da pagina de
// titulo), a barra e a plrui_barra do player, os titulos de fileira sao os da
// Home (TXT_ROW_TITULO) e o acento e o do tema (ajustes_acento).
//
// ABAS. LegacyTube: Inicio, Inscricoes, Ao vivo e Biblioteca, e a busca na
// ponta direita da barra. LegacyMusic: Inicio, Historico e Salvas. "Abrir
// canal" mostra a pagina do canal no lugar da aba (VOLTAR sai).
//
// INICIO (LegacyTube): o DESTAQUE (o video mais novo das inscricoes; sem
// inscricoes, o primeiro das fileiras em alta), Continuar assistindo, Das suas
// inscricoes, Assistir depois e os kiosks do YouTube (Musica em alta, Jogos,
// Podcasts, Filmes e series). "Ao vivo" (o kiosk padrao do NewPipe 0.27.1)
// mora na aba Ao vivo. BIBLIOTECA: Historico, Assistir depois e os Canais
// inscritos e, com a Conta Google dos Ajustes ligada ao YouTube (ytconta.h),
// "Suas playlists" (OK abre a GRADE da playlist; a primeira e a dos curtidos)
// e "Videos que voce curtiu"; sem ela, uma linha discreta diz onde entrar.
// As outras abas, o canal, a playlist e a busca sao uma GRADE.
//
// PAGINA DO VIDEO (so LegacyTube): OK num cartao abre a pagina E comeca a
// tocar; o player abre por cima e, quando fecha, a pessoa esta na pagina: a
// capa com a barra do que ja viu e os trechos do SponsorBlock, titulo, canal,
// Assistir / Inscrever-se / Assistir depois / Abrir canal, os chips de
// qualidade, legendas, velocidade e reproducao automatica, e "A seguir" (os
// relacionados). Video que acabou no fim: contagem de 8 s para o primeiro de
// "A seguir" (VOLTAR cancela).
//
// OK toca (retomando do ponto salvo). SEGURAR OK (ctxlista.h) ou MENU abre o
// menu do item: continuar, do comeco, Assistir depois / Salvar, inscrever-se,
// abrir canal, tirar do historico. Os que alternam deixam o menu aberto.
//
// DESEMPENHO (TV de 1 GB com Mali-450): nada de fundo Frost nem ilha de vidro
// de tela inteira (eram o que deixava a tela a ~15 fps). O fundo e o glClear
// do app; o unico desenho grande e a luz do destaque (a copia desfocada da
// capa, assada uma vez por gfx_desfocado), que some nos EFEITOS MINIMOS e
// quando a pagina rola. Vidro so na trilha de abas, na busca e no painel "A
// seguir" (gfx_chrome / gfx_vidro_ou_solido respeitam os Ajustes e o
// governador). Fileiras dos kiosks pedidas so quando chegam perto da vista;
// 20 cartoes por fileira, capas decodificadas na largura do cartao.
#include "legacytubeui.h"
#include "legacytube.h"
#include "ltbib.h"
#include "ajustes.h"
#include "anim.h"
#include "botoes.h"
#include "ctxlista.h"
#include "focoprof.h"
#include "gfx.h"
#include "idioma.h"
#include "idiomacod.h"
#include "layout.h"
#include "plrui.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"
#include "velocidade.h"
#include "legadrive.h"
#include "ytconta.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// --- medidas (tela de 1920x1080) --------------------------------------------
#define CONT_Y0     134.0f   // topo do conteudo, logo abaixo da barra (32 + 60 + 42)
#define BASE_Y      (NV_TELA_H - 36.0f)
#define CARD_W      336.0f   // cartao 16:9 da fileira (224 do mockup de 1280)
#define GAP         24.0f    // NV_CARD_GAP
#define CABECA_H    NV_LEGACY_ROW_HEAD_H
#define TXT_H       78.0f    // titulo + canal abaixo da capa
#define SEC_GAP     36.0f
#define HEROI_W     640.0f
#define HEROI_H     360.0f
#define HEROI_SEC_H (HEROI_H + 52.0f)
#define CANAL_D     150.0f   // disco do canal na Biblioteca
#define MAX_SEC     9
#define SEC_MAX     20       // cartoes por fileira (memoria da TV de 1 GB)
#define LISTA_W     520.0f   // coluna "A seguir"
#define LISTA_LH    112.0f
#define CONTA_MS    8000u    // contagem da reproducao automatica
#define TINTA_FOCO  0x12, 0x13, 0x16   // #121316 da capsula de foco A27
#define GRADE_MAX   YTC_ITENS  // a grade de uma playlist da conta (as outras ate LT_MAX_ITENS)
#define CURTIDOS_REF "*curtidos"   // a "playlist" dos curtidos (ytconta.h)

enum { ABA_INICIO, ABA_INSCRICOES, ABA_AO_VIVO, ABA_BIBLIOTECA, ABA_HISTORICO, ABA_DEPOIS, ABA_CANAL, ABA_LISTA };
enum { AC_TOCAR, AC_INICIO, AC_DEPOIS, AC_INSCREVER, AC_CANAL, AC_TIRAR_HIST, AC_N };
enum { Z_TOPO, Z_CONTEUDO };
enum { SEC_CARTOES, SEC_HEROI, SEC_CANAIS, SEC_LISTAS };   // SEC_LISTAS: playlists da conta (OK abre)
// Pagina do video: as fileiras de foco e as acoes.
enum { PZ_ACOES, PZ_CHIPS, PZ_LISTA };
enum { AP_TOCAR, AP_INSCREVER, AP_DEPOIS, AP_CANAL, AP_N };
enum { CH_QUALIDADE, CH_LEGENDAS, CH_VELOCIDADE, CH_AUTO, CH_N };

static int modo, sair, pediuRelogio, digitando;
static int aba, abaAntesCanal, abaAntesLista, cursorTopo, zona;
static char consulta[200], canalNome[100], canalUrl[160], canalAvatar[300], abrindoId[24];
static char listaRef[48], listaNome[150];   // a playlist da conta aberta (ABA_LISTA)
static Uint32 proximaCopia;
static unsigned feedSubs;               // impressao das inscricoes do ultimo feed pedido
static Uint32 feedQuando, kioskPedido[LT_KIOSKS];
static CtxHold hold;
static int focoInicial;                 // na abertura: vai ao conteudo quando ele aparecer

// PRATELEIRAS (Inicio sem busca e Biblioteca).
typedef struct {
  char titulo[64], kicker[64];
  int tipo, kiosk;                      // SEC_*; kiosk = LT_K_* ou -1
  LtItem itens[SEC_MAX];
  float prog[SEC_MAX];
  char ref[SEC_MAX][48];                // SEC_LISTAS: o id da playlist de cada cartao
  int n, col, carregando;
  float rolX;
} Secao;
static Secao secs[MAX_SEC];
static int nSecs, fSec;
static float rolY, alvoY;

// GRADE (as outras abas, o canal e a busca).
static LtItem grade[GRADE_MAX];
static float gradeProg[GRADE_MAX];
static int nGrade, fIdx;

// Menu do item.
static int menuAberto, menuFoco, menuN, menuAcoes[AC_N];
static LtItem menuItem;

// Pagina do video.
static struct {
  int aberta, zona, acao, chip, lista;
  LtItem it;
  LtItem rel[SEC_MAX];
  int nRel, estRel;
  float rolLista;
  Uint32 contaFim;                     // 0 = sem contagem
} pag;

// Foco: a mola do cartao/botao em foco (95% em 120 ms, NV_MOLA_FOCO) e a
// capsula de foco da barra, que desliza entre as abas.
static float focoT = 1.0f, capX, capW, capXv, capWv;
static unsigned focoChave;
static Uint32 agoraQuadro;

// --- abas -------------------------------------------------------------------------
static int abasDoModo(int *v) {
  int n = 0;
  v[n++] = ABA_INICIO;
  if (modo == LT_VIDEOS) { v[n++] = ABA_INSCRICOES; v[n++] = ABA_AO_VIVO; v[n++] = ABA_BIBLIOTECA; }
  else { v[n++] = ABA_HISTORICO; v[n++] = ABA_DEPOIS; }
  return n;
}

static const char *nomeAba(int a) {
  switch (a) {
    case ABA_INICIO: return i18n("Início");
    case ABA_INSCRICOES: return i18n("Inscrições");
    case ABA_AO_VIVO: return i18n("Ao vivo");
    case ABA_BIBLIOTECA: return i18n("Biblioteca");
    case ABA_HISTORICO: return i18n("Histórico");
    case ABA_DEPOIS: return modo == LT_MUSICA ? i18n("Salvas") : i18n("Assistir depois");
    case ABA_LISTA: return listaNome;
    default: return canalNome;
  }
}

static int emPrateleiras(void) { return (aba == ABA_INICIO && !consulta[0]) || aba == ABA_BIBLIOTECA; }

static unsigned impressaoSubs(const LtBib *b) {
  unsigned h = 2166136261u;
  for (int i = 0; i < b->nSubs; i++)
    for (const char *p = b->subs[i].url; *p; p++) { h ^= (unsigned char)*p; h *= 16777619u; }
  return h ^ (unsigned)b->nSubs;
}

// O feed so e pedido de novo quando as inscricoes mudaram ou faz 15 min.
static void garantirFeed(Uint32 agora, int forcar) {
  LtBib *b = legacytube_bib();
  unsigned h = impressaoSubs(b);
  if (!forcar && feedQuando && h == feedSubs && agora - feedQuando < 15u * 60u * 1000u &&
      legacytube_estado_slot(LT_SLOT_FEED) != LT_ERRO) return;
  { char *urls = ltbib_subs_urls(b); legacytube_feed(urls); free(urls); }
  feedSubs = h; feedQuando = agora ? agora : 1;
}

// Um kiosk: pedido quando ainda nao veio, venceu (20 min) ou falhou ha mais
// de 1 min. `forcar` = OK na aba (atualiza).
static void garantirKiosk(int k, Uint32 agora, int forcar) {
  int est = legacytube_estado_slot(LT_SLOT_K0 + k);
  Uint32 idade = kioskPedido[k] ? agora - kioskPedido[k] : 0xffffffffu;
  if (est == LT_CARREGANDO) return;
  if (forcar || est == LT_PARADO || !kioskPedido[k] ||
      (est == LT_PRONTO && idade >= 20u * 60u * 1000u) || (est == LT_ERRO && idade >= 60u * 1000u)) {
    legacytube_kiosk(k);
    kioskPedido[k] = agora ? agora : 1;
  }
}

static void irAba(int a) {
  if (a == aba) return;
  aba = a;
  fIdx = 0; rolY = alvoY = 0.0f; proximaCopia = 0; fSec = 0;
  if (a == ABA_INSCRICOES) garantirFeed(SDL_GetTicks(), 0);
  if (a == ABA_AO_VIVO) garantirKiosk(LT_K_AO_VIVO, SDL_GetTicks(), 0);
  if (a == ABA_BIBLIOTECA) ytconta_garantir(0);
}

void legacytubeui_abrir(int m) {
  Uint32 agora = SDL_GetTicks();
  modo = m == LT_MUSICA ? LT_MUSICA : LT_VIDEOS;
  sair = pediuRelogio = digitando = 0;
  aba = abaAntesCanal = abaAntesLista = ABA_INICIO; cursorTopo = 0;
  listaRef[0] = listaNome[0] = 0;
  zona = Z_TOPO; fSec = 0; fIdx = 0; rolY = alvoY = 0.0f;
  for (int i = 0; i < MAX_SEC; i++) { secs[i].col = 0; secs[i].rolX = 0.0f; secs[i].titulo[0] = 0; }
  consulta[0] = canalNome[0] = canalUrl[0] = canalAvatar[0] = abrindoId[0] = 0; proximaCopia = 0;
  menuAberto = 0; feedQuando = 0;
  memset(&pag, 0, sizeof pag);
  ctxhold_cancelar(&hold);
  focoInicial = 1; focoT = 1.0f; capW = 0.0f;
  // So o que o alto da tela mostra: o destaque (inscricoes ou Musica em alta).
  // As outras fileiras pedem quando chegam perto da vista (montarPrateleiras).
  garantirKiosk(LT_K_MUSICA, agora, 0);
  if (modo == LT_VIDEOS && legacytube_bib()->nSubs) garantirFeed(agora, 0);
  ytconta_garantir(0);   // a conta do YouTube (se ligada): no maximo a cada 30 min
}
int legacytubeui_quer_sair(void) { int s = sair; sair = 0; return s; }   // como a Agenda: lido, consumido
int legacytubeui_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }

// A busca leva ESPACO (o alfabeto padrao da modal e a-z0-9: o ditado
// "ninong ry" chegava "ninongry") e acento/emoji inteiros.
#define LT_ALFA_BUSCA "abcdefghijklmnopqrstuvwxyz0123456789 '&-.,!?"
static void abrirBusca(void) {
  teclado_abrir_com(modo == LT_MUSICA ? i18n("Buscar no LegacyMusic") : i18n("Buscar no LegacyTube"),
                    modo == LT_MUSICA ? i18n("Música, artista ou álbum") : i18n("Vídeo, canal ou assunto"),
                    120, LT_ALFA_BUSCA, consulta);
  teclado_aceitar_utf8(1);
  digitando = 1;
}

static void voltarDoCanal(void) {
  aba = abaAntesCanal; zona = Z_CONTEUDO; fIdx = 0; rolY = alvoY = 0.0f; proximaCopia = 0;
}
// A playlist e o canal empilham sobre a aba (o canal pode abrir de dentro da
// playlist): VOLTAR desce um de cada vez.
static int abaEmpilhada(void) { return aba == ABA_CANAL || aba == ABA_LISTA; }
static void voltarDaPilha(void) {
  if (aba == ABA_CANAL) voltarDoCanal();
  else { aba = abaAntesLista; zona = Z_CONTEUDO; fIdx = 0; rolY = alvoY = 0.0f; proximaCopia = 0; }
}
// A aba da barra que fica acesa por baixo do canal/playlist.
static int abaDeBaixo(void) {
  if (aba == ABA_CANAL) return abaAntesCanal == ABA_LISTA ? abaAntesLista : abaAntesCanal;
  if (aba == ABA_LISTA) return abaAntesLista;
  return aba;
}

static void abrirCanalDe(const char *url, const char *nome, const char *avatar) {
  if (!url || !url[0]) return;
  if (aba != ABA_CANAL) abaAntesCanal = aba;
  snprintf(canalNome, sizeof canalNome, "%s", nome ? nome : "");
  snprintf(canalUrl, sizeof canalUrl, "%s", url);
  snprintf(canalAvatar, sizeof canalAvatar, "%s", avatar ? avatar : "");
  pag.aberta = 0; pag.contaFim = 0;
  aba = ABA_CANAL; zona = Z_CONTEUDO; fIdx = 0; rolY = alvoY = 0.0f; proximaCopia = 0;
  legacytube_canal(canalUrl);
}
static void abrirCanal(const LtItem *it) { if (it) abrirCanalDe(it->canalUrl, it->canal, it->avatar); }

static void abrirLista(const char *ref, const char *nome) {
  if (!ref || !ref[0]) return;
  if (!abaEmpilhada()) abaAntesLista = aba;
  snprintf(listaRef, sizeof listaRef, "%s", ref);
  snprintf(listaNome, sizeof listaNome, "%s", nome ? nome : "");
  pag.aberta = 0; pag.contaFim = 0;
  aba = ABA_LISTA; zona = Z_CONTEUDO; fIdx = 0; rolY = alvoY = 0.0f; proximaCopia = 0;
  ytconta_abrir_lista(ref);
}

// --- o item em foco -------------------------------------------------------------
static LtItem *itemFocado(void) {
  if (pag.aberta) {
    if (pag.zona == PZ_LISTA) return pag.lista >= 0 && pag.lista < pag.nRel ? &pag.rel[pag.lista] : NULL;
    return &pag.it;
  }
  if (zona != Z_CONTEUDO) return NULL;
  if (emPrateleiras()) {
    Secao *s;
    if (fSec < 0 || fSec >= nSecs) return NULL;
    s = &secs[fSec];
    // O destaque tem botoes e o canal abre a pagina dele: sem menu de item.
    if (s->tipo != SEC_CARTOES || s->col < 0 || s->col >= s->n) return NULL;
    return &s->itens[s->col];
  }
  return fIdx >= 0 && fIdx < nGrade ? &grade[fIdx] : NULL;
}

static void abrirPagina(const LtItem *it) {
  int mesmo = pag.aberta && !strcmp(pag.it.id, it->id);
  pag.aberta = 1; pag.it = *it; pag.contaFim = 0;
  pag.zona = PZ_ACOES; pag.acao = 0; pag.chip = 0;
  if (!mesmo) { pag.lista = 0; pag.rolLista = 0.0f; pag.nRel = 0; legacytube_relacionados(it->id); }
}

static void tocarItem(const LtItem *it, int doInicio) {
  if (!it || !it->id[0] || legacytube_resolvendo()) return;
  // LegacyTube: a pagina do video fica por baixo do player (e e para onde a
  // pessoa volta). Item ao vivo tambem tem pagina: os chips valem para ele.
  if (modo == LT_VIDEOS) abrirPagina(it);
  snprintf(abrindoId, sizeof abrindoId, "%s", it->id);
  legacytube_tocar_de(modo, it, doInicio);
}

// --- menu do item ---------------------------------------------------------------
static double retomadaDe(const LtItem *it) {
  const LtbEntrada *h = ltbib_hist_achar(legacytube_bib(), it->id);
  return h && modo != LT_MUSICA ? ltbib_retomada(h->pos, h->dur) : 0.0;
}

static int abrirMenu(const LtItem *it) {
  if (!it) return 0;
  menuItem = *it;
  menuN = 0;
  menuAcoes[menuN++] = AC_TOCAR;
  if (retomadaDe(it) > 0) menuAcoes[menuN++] = AC_INICIO;
  menuAcoes[menuN++] = AC_DEPOIS;
  if (modo == LT_VIDEOS && it->canalUrl[0]) {
    menuAcoes[menuN++] = AC_INSCREVER;
    if (aba != ABA_CANAL || pag.aberta) menuAcoes[menuN++] = AC_CANAL;
  }
  if (ltbib_hist_achar(legacytube_bib(), it->id)) menuAcoes[menuN++] = AC_TIRAR_HIST;
  menuFoco = 0;
  menuAberto = 1;
  pag.contaFim = 0;
  return 1;
}

static void tempoTxt(double s, char *d, size_t n) {
  long t = (long)s;
  if (t >= 3600) snprintf(d, n, "%ld:%02ld:%02ld", t / 3600, (t / 60) % 60, t % 60);
  else snprintf(d, n, "%ld:%02ld", t / 60, t % 60);
}

static void rotuloAcao(int ac, char *d, size_t n) {
  LtBib *b = legacytube_bib();
  switch (ac) {
    case AC_TOCAR: {
      double r = retomadaDe(&menuItem);
      if (r > 0) { char t[24]; tempoTxt(r, t, sizeof t); snprintf(d, n, i18n("Continuar de %s"), t); }
      else snprintf(d, n, "%s", i18n("Assistir"));
      break; }
    case AC_INICIO: snprintf(d, n, "%s", i18n("Assistir do começo")); break;
    case AC_DEPOIS:
      if (modo == LT_MUSICA) snprintf(d, n, "%s", ltbib_depois_tem(b, menuItem.id) ? i18n("Tirar das salvas") : i18n("Salvar"));
      else snprintf(d, n, "%s", ltbib_depois_tem(b, menuItem.id) ? i18n("Tirar de Assistir depois") : i18n("Assistir depois"));
      break;
    case AC_INSCREVER:
      snprintf(d, n, "%s", ltbib_sub_tem(b, menuItem.canalUrl) ? i18n("Cancelar inscrição") : i18n("Inscrever-se"));
      break;
    case AC_CANAL: snprintf(d, n, "%s", i18n("Abrir canal")); break;
    case AC_TIRAR_HIST: snprintf(d, n, "%s", i18n("Tirar do histórico")); break;
    default: d[0] = 0;
  }
}

static const char *iconeAcao(int ac) {
  switch (ac) {
    case AC_TOCAR: return "aj_play";
    case AC_INICIO: return "aj_rotate-ccw-clock";
    case AC_DEPOIS: return modo == LT_MUSICA ? "aj_heart" : "aj_clock";
    case AC_INSCREVER: return "aj_bell";
    case AC_CANAL: return "aj_user";
    default: return "aj_trash";
  }
}

static void alternarInscricao(const LtItem *it) {
  int antes = ltbib_sub_tem(legacytube_bib(), it->canalUrl);
  int inscrito = ltbib_sub_alternar(legacytube_bib(), it->canalUrl, it->canal, it->avatar);
  legacytube_bib_gravar(); proximaCopia = 0;
  // Com a conta do YouTube ligada, a inscricao vai para la tambem (em fundo;
  // erro volta como aviso e a biblioteca acerta com a conta). Lista cheia nao
  // mudou nada: nada vai para a conta.
  if (inscrito != antes) ytconta_inscricao(it->canalUrl, it->canal, it->avatar, inscrito);
  if (modo == LT_VIDEOS) garantirFeed(SDL_GetTicks(), 0);
}

static void executarAcao(int ac) {
  LtBib *b = legacytube_bib();
  switch (ac) {
    case AC_TOCAR: menuAberto = 0; tocarItem(&menuItem, 0); break;
    case AC_INICIO: menuAberto = 0; tocarItem(&menuItem, 1); break;
    case AC_DEPOIS:
      ltbib_depois_alternar(b, modo, &menuItem, (long long)time(NULL));
      legacytube_bib_gravar(); proximaCopia = 0;
      break;
    case AC_INSCREVER: alternarInscricao(&menuItem); break;
    case AC_CANAL: menuAberto = 0; abrirCanal(&menuItem); break;
    case AC_TIRAR_HIST:
      menuAberto = 0;
      ltbib_hist_remover(b, menuItem.id);
      legacytube_bib_gravar(); proximaCopia = 0;
      break;
    default: break;
  }
}

static void eventoMenu(const SDL_KeyboardEvent *k) {
  // O OK que abriu o menu ainda esta afundado: a repeticao nao e uma escolha.
  if (k->repeat) return;
  switch (k->keysym.sym) {
    case SDLK_UP: if (menuFoco > 0) menuFoco--; break;
    case SDLK_DOWN: if (menuFoco < menuN - 1) menuFoco++; break;
    case SDLK_RETURN: case SDLK_KP_ENTER: executarAcao(menuAcoes[menuFoco]); break;
    case SDLK_LEFT: case SDLK_AC_BACK: case SDLK_ESCAPE: case SDLK_BACKSPACE: menuAberto = 0; break;
    default: break;
  }
}

// --- medidas ----------------------------------------------------------------------
static float x0Conteudo(void) { return ajustes_conteudo_x(); }
static float xDirConteudo(void) { return NV_TELA_W - NV_CONTENT_PAD; }
static float larguraConteudo(void) { return xDirConteudo() - x0Conteudo(); }
static float capaH(float cw) { return modo == LT_MUSICA ? cw : cw * 9.0f / 16.0f; }
// Cartao da fileira: 336 (o 224 do mockup de 1280); quadrado menor na musica.
static float cartaoFileiraW(void) { return modo == LT_MUSICA ? 240.0f : CARD_W; }
static int colunasGrade(void) {
  float w = larguraConteudo(), alvo = cartaoFileiraW();
  int c = (int)((w + GAP) / (alvo + GAP));
  return c < 3 ? 3 : c > 7 ? 7 : c;
}
static float cartaoGradeW(void) {
  int c = colunasGrade();
  return (larguraConteudo() - GAP * (float)(c - 1)) / (float)c;
}
static float alturaSecao(const Secao *s) {
  if (s->tipo == SEC_HEROI) return HEROI_SEC_H;
  if (s->tipo == SEC_CANAIS) return CABECA_H + CANAL_D + 56.0f + SEC_GAP;
  return CABECA_H + capaH(cartaoFileiraW()) + TXT_H + SEC_GAP;
}
static float alturaFileiraGrade(void) { return capaH(cartaoGradeW()) + TXT_H + GAP; }
// A grade tem um cabecalho (nome da aba, do canal ou da busca).
static float topoGrade(void) { return CONT_Y0 + CABECA_H + 8.0f; }

// --- navegacao --------------------------------------------------------------------
static int posicoesTopo(void) { int v[6]; return abasDoModo(v) + 1; }   // + a busca

static void irParaTopo(void) {
  int v[6], n = abasDoModo(v);
  zona = Z_TOPO; cursorTopo = 0;
  for (int i = 0; i < n; i++) if (v[i] == aba) cursorTopo = i;
}

static int temConteudo(void) { return emPrateleiras() ? nSecs > 0 : nGrade > 0; }

static void okConteudo(void) {
  if (emPrateleiras()) {
    Secao *s = fSec >= 0 && fSec < nSecs ? &secs[fSec] : NULL;
    if (!s || !s->n) return;
    if (s->tipo == SEC_HEROI) {
      LtBib *b = legacytube_bib();
      if (s->col == 0) tocarItem(&s->itens[0], 0);
      else { ltbib_depois_alternar(b, modo, &s->itens[0], (long long)time(NULL)); legacytube_bib_gravar(); proximaCopia = 0; }
    } else if (s->tipo == SEC_CANAIS) {
      if (s->col >= 0 && s->col < s->n) abrirCanalDe(s->itens[s->col].canalUrl, s->itens[s->col].canal, s->itens[s->col].avatar);
    } else if (s->tipo == SEC_LISTAS) {
      if (s->col >= 0 && s->col < s->n) abrirLista(s->ref[s->col], s->itens[s->col].titulo);
    } else tocarItem(itemFocado(), 0);
    return;
  }
  tocarItem(itemFocado(), 0);
}

static void eventoConteudo(SDL_Keycode k) {
  if (emPrateleiras()) {
    Secao *s = fSec >= 0 && fSec < nSecs ? &secs[fSec] : NULL;
    switch (k) {
      case SDLK_UP:
        if (fSec > 0) fSec--;
        else irParaTopo();
        break;
      case SDLK_DOWN: if (fSec < nSecs - 1) fSec++; break;
      case SDLK_LEFT:
        if (s && s->col > 0) s->col--;
        else sair = 1;
        break;
      case SDLK_RIGHT: if (s && s->col < (s->tipo == SEC_HEROI ? 1 : s->n - 1)) s->col++; break;
      default: break;
    }
    return;
  }
  { int c = colunasGrade();
    switch (k) {
      case SDLK_UP:
        if (fIdx >= c) fIdx -= c;
        else irParaTopo();
        break;
      case SDLK_DOWN:
        if (fIdx + c < nGrade) fIdx += c;
        else if (fIdx / c < (nGrade - 1) / c) fIdx = nGrade - 1;   // ultima fileira, mais curta
        break;
      case SDLK_LEFT:
        if (fIdx % c > 0) fIdx--;
        else if (abaEmpilhada()) voltarDaPilha();
        else sair = 1;
        break;
      case SDLK_RIGHT: if (fIdx % c < c - 1 && fIdx + 1 < nGrade) fIdx++; break;
      default: break;
    }
  }
}

// --- pagina do video: acoes -------------------------------------------------------
static int acoesPagina(int *v) {
  int n = 0;
  v[n++] = AP_TOCAR;
  if (pag.it.canalUrl[0]) v[n++] = AP_INSCREVER;
  v[n++] = AP_DEPOIS;
  if (pag.it.canalUrl[0]) v[n++] = AP_CANAL;
  return n;
}

static void chipAlternar(int c) {
  LtBib *b = legacytube_bib();
  switch (c) {
    case CH_QUALIDADE: b->qualidade = ltbib_qualidade_proxima(b->qualidade); break;
    case CH_LEGENDAS: b->legendas = !b->legendas; break;
    case CH_VELOCIDADE: {
      int i = vel_indice(b->velocidade ? b->velocidade : VEL_NORMAL);
      b->velocidade = VEL_LISTA[(i + 1) % VEL_N];
      break; }
    case CH_AUTO: b->autoplay = !b->autoplay; if (!b->autoplay) pag.contaFim = 0; break;
    default: return;
  }
  legacytube_bib_gravar();
}

static void tocarProximo(void) {
  if (pag.nRel <= 0) return;
  { LtItem it = pag.rel[0];
    pag.contaFim = 0;
    tocarItem(&it, 0); }
}

static void eventoPagina(const SDL_KeyboardEvent *k) {
  int v[AP_N], n = acoesPagina(v);
  SDL_Keycode t = k->keysym.sym;
  // A contagem: OK toca ja; qualquer outra tecla so a cancela.
  if (pag.contaFim) {
    if (t == SDLK_RETURN || t == SDLK_KP_ENTER) tocarProximo();
    else pag.contaFim = 0;
    return;
  }
  switch (t) {
    case SDLK_AC_BACK: case SDLK_ESCAPE: case SDLK_BACKSPACE: pag.aberta = 0; return;
    default: break;
  }
  if (pag.zona == PZ_LISTA) {
    switch (t) {
      case SDLK_UP: if (pag.lista > 0) pag.lista--; break;
      case SDLK_DOWN: if (pag.lista < pag.nRel - 1) pag.lista++; break;
      case SDLK_LEFT: pag.zona = PZ_ACOES; pag.acao = n - 1; break;
      case SDLK_RETURN: case SDLK_KP_ENTER:
        if (pag.lista >= 0 && pag.lista < pag.nRel) { LtItem it = pag.rel[pag.lista]; tocarItem(&it, 0); }
        break;
      default: break;
    }
    return;
  }
  { int *f = pag.zona == PZ_ACOES ? &pag.acao : &pag.chip, max = pag.zona == PZ_ACOES ? n : CH_N;
    switch (t) {
      case SDLK_UP: if (pag.zona == PZ_CHIPS) { pag.zona = PZ_ACOES; if (pag.acao >= n) pag.acao = n - 1; } break;
      case SDLK_DOWN: if (pag.zona == PZ_ACOES) pag.zona = PZ_CHIPS; break;
      case SDLK_LEFT:
        if (*f > 0) (*f)--;
        else pag.aberta = 0;   // a borda esquerda volta, como nas fileiras
        break;
      case SDLK_RIGHT:
        if (*f < max - 1) (*f)++;
        else if (pag.nRel > 0) { pag.zona = PZ_LISTA; if (pag.lista >= pag.nRel) pag.lista = 0; }
        break;
      case SDLK_RETURN: case SDLK_KP_ENTER:
        if (pag.zona == PZ_CHIPS) { chipAlternar(pag.chip); break; }
        switch (v[pag.acao]) {
          case AP_TOCAR: tocarItem(&pag.it, 0); break;
          case AP_INSCREVER: alternarInscricao(&pag.it); break;
          case AP_DEPOIS:
            ltbib_depois_alternar(legacytube_bib(), modo, &pag.it, (long long)time(NULL));
            legacytube_bib_gravar(); proximaCopia = 0;
            break;
          case AP_CANAL: abrirCanal(&pag.it); break;
          default: break;
        }
        break;
      default: break;
    }
  }
}

void legacytubeui_evento(const SDL_Event *e) {
  int v[6], nAbas = abasDoModo(v);
  pediuRelogio = 0;
  if (teclado_aberto()) { teclado_evento(e); return; }
  // Segurar OK num cartao: o menu. O toque curto toca (no KEYUP). Na pagina
  // do video so "A seguir" tem menu (os botoes respondem no KEYDOWN).
  { int aceita = !menuAberto && !pag.contaFim && itemFocado() != NULL && (!pag.aberta || pag.zona == PZ_LISTA);
    switch (ctxhold_evento(&hold, e, aceita)) {
      case CTXH_CONSUMIDO: return;
      case CTXH_TOQUE:
        if (pag.aberta) { LtItem *it = itemFocado(); if (it) { LtItem c = *it; tocarItem(&c, 0); } }
        else okConteudo();
        return;
      case CTXH_LONGO: abrirMenu(itemFocado()); return;
      default: break;
    } }
  if (e->type != SDL_KEYDOWN) return;
  // OK segurado (repeticao) nao repete a acao: chip, inscricao, destaque.
  if (e->key.repeat && (e->key.keysym.sym == SDLK_RETURN || e->key.keysym.sym == SDLK_KP_ENTER)) return;
  focoInicial = 0;
  if (menuAberto) { eventoMenu(&e->key); return; }
  if (e->key.keysym.sym == SDLK_MENU || e->key.keysym.sym == SDLK_APPLICATION) {
    abrirMenu(itemFocado());
    return;
  }
  if (pag.aberta) { eventoPagina(&e->key); return; }
  switch (e->key.keysym.sym) {
    case SDLK_AC_BACK: case SDLK_ESCAPE: case SDLK_BACKSPACE:
      if (abaEmpilhada()) voltarDaPilha();
      else if (aba == ABA_INICIO && consulta[0]) {   // sai da busca: as prateleiras de novo
        consulta[0] = 0; irParaTopo(); cursorTopo = nAbas; proximaCopia = 0;
      } else sair = 1;
      return;
    default: break;
  }
  if (zona == Z_CONTEUDO) {
    if (e->key.keysym.sym == SDLK_RETURN || e->key.keysym.sym == SDLK_KP_ENTER) { okConteudo(); return; }
    eventoConteudo(e->key.keysym.sym);
    return;
  }
  // A barra: as abas e, na ponta, a busca.
  switch (e->key.keysym.sym) {
    case SDLK_UP: pediuRelogio = 1; break;
    case SDLK_DOWN:
      if (temConteudo()) { zona = Z_CONTEUDO; if (!emPrateleiras()) fIdx = 0; }
      break;
    case SDLK_RIGHT:
      if (cursorTopo < posicoesTopo() - 1) cursorTopo++;
      if (cursorTopo < nAbas) irAba(v[cursorTopo]);
      break;
    case SDLK_LEFT:
      if (abaEmpilhada()) voltarDaPilha();
      else if (cursorTopo > 0) { cursorTopo--; irAba(v[cursorTopo]); }
      else sair = 1;
      break;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (cursorTopo >= nAbas) { if (aba != ABA_INICIO) irAba(ABA_INICIO); abrirBusca(); }
      else if (v[cursorTopo] == ABA_INSCRICOES) garantirFeed(SDL_GetTicks(), 1);   // OK na aba: atualiza
      else if (v[cursorTopo] == ABA_AO_VIVO) garantirKiosk(LT_K_AO_VIVO, SDL_GetTicks(), 1);
      else if (v[cursorTopo] == ABA_BIBLIOTECA && aba == ABA_BIBLIOTECA) ytconta_garantir(1);   // OK na aba: atualiza a conta
      else if (v[cursorTopo] == ABA_INICIO && aba == ABA_INICIO) {
        Uint32 agora = SDL_GetTicks();
        if (consulta[0]) { consulta[0] = 0; proximaCopia = 0; }
        else for (int k = LT_K_MUSICA; k < LT_KIOSKS; k++) if (kioskPedido[k]) garantirKiosk(k, agora, 1);
      } else irAba(v[cursorTopo]);
      break;
    default: break;
  }
}

// --- listas ---------------------------------------------------------------------------
// Uma prateleira da biblioteca (historico/salvos): `soEmCurso` = so o que esta
// entre 5% e 94% visto (Continuar assistindo).
static void secaoDaBib(Secao *s, const LtbEntrada *v, int n, int comProg, int soEmCurso) {
  s->n = 0; s->carregando = 0;
  for (int i = 0; i < n && s->n < SEC_MAX; i++) {
    float p;
    if (v[i].modo != modo) continue;
    p = comProg && v[i].dur > 0 ? (float)(v[i].pos / v[i].dur) : 0.0f;
    if (soEmCurso && (p < 0.05f || p > 0.94f)) continue;
    s->itens[s->n] = v[i].it;
    s->prog[s->n] = p;
    s->n++;
  }
}

static void secaoDoSlot(Secao *s, int slot) {
  int est = legacytube_estado_slot(slot);
  s->n = legacytube_itens_slot(slot, s->itens, SEC_MAX);
  // Ainda nao pedida (o kiosk que espera a vista chegar) tambem e "chegando".
  s->carregando = (est == LT_CARREGANDO || est == LT_PARADO) && !s->n;
  memset(s->prog, 0, sizeof s->prog);
  // O ponto ja visto aparece tambem nas fileiras da rede.
  for (int i = 0; i < s->n; i++) {
    const LtbEntrada *h = ltbib_hist_achar(legacytube_bib(), s->itens[i].id);
    if (h && h->dur > 0 && modo != LT_MUSICA) s->prog[i] = (float)(h->pos / h->dur);
  }
}

// Acrescenta a prateleira se ela tem cartoes (ou ainda esta chegando). Guarda a
// coluna e a rolagem de quem ja estava no mesmo lugar.
static void secaoAcrescentar(const Secao *nova) {
  Secao *s;
  if (nSecs >= MAX_SEC || (!nova->n && !nova->carregando)) return;
  s = &secs[nSecs];
  if (strcmp(s->titulo, nova->titulo) || s->tipo != nova->tipo) { s->col = 0; s->rolX = 0.0f; }
  snprintf(s->titulo, sizeof s->titulo, "%s", nova->titulo);
  snprintf(s->kicker, sizeof s->kicker, "%s", nova->kicker);
  s->tipo = nova->tipo; s->kiosk = nova->kiosk;
  memcpy(s->itens, nova->itens, sizeof(LtItem) * (size_t)nova->n);
  memcpy(s->prog, nova->prog, sizeof(float) * (size_t)nova->n);
  if (nova->tipo == SEC_LISTAS) memcpy(s->ref, nova->ref, sizeof s->ref[0] * (size_t)nova->n);
  s->n = nova->n; s->carregando = nova->carregando;
  if (s->tipo == SEC_HEROI) { if (s->col > 1) s->col = 1; }
  else if (s->col >= s->n) s->col = s->n ? s->n - 1 : 0;
  nSecs++;
}

static void secaoNova(Secao *t, int tipo, const char *titulo) {
  t->tipo = tipo; t->kiosk = -1; t->n = 0; t->carregando = 0; t->kicker[0] = 0;
  snprintf(t->titulo, sizeof t->titulo, "%s", titulo);
}

// O DESTAQUE: o mais novo das inscricoes; sem ele, o primeiro em alta.
static void montarDestaque(Secao *t) {
  static const int ordem[] = { LT_K_MUSICA, LT_K_GAMES, LT_K_FILMES, LT_K_PODCASTS };
  int carregando = 0;
  secaoNova(t, SEC_HEROI, "destaque");
  memset(t->prog, 0, sizeof t->prog);
  if (legacytube_bib()->nSubs) {
    int est = legacytube_estado_slot(LT_SLOT_FEED);
    if (legacytube_itens_slot(LT_SLOT_FEED, t->itens, 1) == 1) {
      t->n = 1;
      snprintf(t->kicker, sizeof t->kicker, "%s", i18n("Novo das suas inscrições"));
    } else carregando = est == LT_CARREGANDO;
  }
  for (int i = 0; !t->n && i < (int)(sizeof ordem / sizeof ordem[0]); i++) {
    int est = legacytube_estado_slot(LT_SLOT_K0 + ordem[i]);
    if (legacytube_itens_slot(LT_SLOT_K0 + ordem[i], t->itens, 1) == 1) {
      t->n = 1;
      snprintf(t->kicker, sizeof t->kicker, "%s", i18n("Em alta"));
    } else if (est == LT_CARREGANDO) carregando = 1;
  }
  if (t->n) {
    const LtbEntrada *h = ltbib_hist_achar(legacytube_bib(), t->itens[0].id);
    if (h && h->dur > 0) t->prog[0] = (float)(h->pos / h->dur);
  }
  t->carregando = !t->n && carregando;
}

// A CONTA DO YOUTUBE na Biblioteca (ytconta.h): "Suas playlists" (a primeira
// e a dos curtidos, que abre a lista inteira) e "Videos que voce curtiu".
static void montarDaConta(Secao *t) {
  static YtcLista listas[SEC_MAX];
  int est, nl, nc;
  if (!ytconta_ligada()) return;
  est = ytconta_estado();
  nc = ytconta_n_curtidos(0);
  secaoNova(t, SEC_LISTAS, i18n("Suas playlists"));
  memset(t->prog, 0, sizeof t->prog);
  if (nc > 0) {
    LtItem *it = &t->itens[t->n];
    LtItem primeiro;
    memset(it, 0, sizeof *it);
    snprintf(it->titulo, sizeof it->titulo, "%s", i18n("Vídeos que você curtiu"));
    snprintf(it->canal, sizeof it->canal, nc == 1 ? i18n("%d vídeo") : i18n("%d vídeos"), nc);
    if (ytconta_curtidos(&primeiro, 1, 0) == 1) snprintf(it->capa, sizeof it->capa, "%s", primeiro.capa);
    snprintf(t->ref[t->n], sizeof t->ref[0], "%s", CURTIDOS_REF);
    t->n++;
  }
  nl = ytconta_listas(listas, SEC_MAX - t->n);
  for (int i = 0; i < nl && t->n < SEC_MAX; i++) {
    LtItem *it = &t->itens[t->n];
    memset(it, 0, sizeof *it);
    snprintf(it->titulo, sizeof it->titulo, "%s", listas[i].titulo);
    snprintf(it->canal, sizeof it->canal, listas[i].n == 1 ? i18n("%d vídeo") : i18n("%d vídeos"), listas[i].n);
    snprintf(it->capa, sizeof it->capa, "%s", listas[i].capa);
    snprintf(t->ref[t->n], sizeof t->ref[0], "%s", listas[i].id);
    t->n++;
  }
  t->carregando = !t->n && est == YTC_CARREGANDO;
  secaoAcrescentar(t);
  secaoNova(t, SEC_CARTOES, i18n("Vídeos que você curtiu"));
  t->n = ytconta_curtidos(t->itens, SEC_MAX, 0);
  memset(t->prog, 0, sizeof t->prog);
  for (int i = 0; i < t->n; i++) {
    const LtbEntrada *h = ltbib_hist_achar(legacytube_bib(), t->itens[i].id);
    if (h && h->dur > 0) t->prog[i] = (float)(h->pos / h->dur);
  }
  t->carregando = !t->n && est == YTC_CARREGANDO;
  secaoAcrescentar(t);
}

// A linha discreta da Biblioteca sem a conta do YouTube ("" = nenhuma).
static const char *dicaConta(void) {
  if (aba != ABA_BIBLIOTECA || modo != LT_VIDEOS || ytconta_ligada()) return "";
  if (legadrive_so_drive()) return i18n("Permita o YouTube na Conta Google, em Ajustes, para ver suas playlists");
  return i18n("Entre com sua conta Google em Ajustes para ver suas playlists");
}

static void montarPrateleiras(Uint32 agora) {
  static Secao tmp;
  LtBib *b = legacytube_bib();
  int antes = nSecs;
  nSecs = 0;
  if (aba == ABA_BIBLIOTECA) {
    secaoNova(&tmp, SEC_CARTOES, i18n("Histórico"));
    secaoDaBib(&tmp, b->hist, b->nHist, 1, 0); secaoAcrescentar(&tmp);
    secaoNova(&tmp, SEC_CARTOES, i18n("Assistir depois"));
    secaoDaBib(&tmp, b->depois, b->nDepois, 0, 0); secaoAcrescentar(&tmp);
    secaoNova(&tmp, SEC_CANAIS, i18n("Canais"));
    for (int i = 0; i < b->nSubs && tmp.n < SEC_MAX; i++) {
      LtItem *it = &tmp.itens[tmp.n++];
      memset(it, 0, sizeof *it);
      snprintf(it->canal, sizeof it->canal, "%s", b->subs[i].nome);
      snprintf(it->canalUrl, sizeof it->canalUrl, "%s", b->subs[i].url);
      snprintf(it->avatar, sizeof it->avatar, "%s", b->subs[i].avatar);
    }
    secaoAcrescentar(&tmp);
    if (modo == LT_VIDEOS) montarDaConta(&tmp);
  } else if (modo == LT_VIDEOS) {
    static const int ordem[] = { LT_K_MUSICA, LT_K_GAMES, LT_K_PODCASTS, LT_K_FILMES };
    const char *nomes[LT_KIOSKS];
    nomes[LT_K_AO_VIVO] = i18n("Ao vivo"); nomes[LT_K_MUSICA] = i18n("Música em alta");
    nomes[LT_K_GAMES] = i18n("Jogos"); nomes[LT_K_PODCASTS] = i18n("Podcasts");
    nomes[LT_K_FILMES] = i18n("Filmes e séries");
    montarDestaque(&tmp); secaoAcrescentar(&tmp);
    secaoNova(&tmp, SEC_CARTOES, i18n("Continuar assistindo"));
    secaoDaBib(&tmp, b->hist, b->nHist, 1, 1); secaoAcrescentar(&tmp);
    if (b->nSubs) {
      secaoNova(&tmp, SEC_CARTOES, i18n("Das suas inscrições"));
      secaoDoSlot(&tmp, LT_SLOT_FEED); secaoAcrescentar(&tmp);
    }
    secaoNova(&tmp, SEC_CARTOES, i18n("Assistir depois"));
    secaoDaBib(&tmp, b->depois, b->nDepois, 0, 0); secaoAcrescentar(&tmp);
    for (int i = 0; i < (int)(sizeof ordem / sizeof ordem[0]); i++) {
      // CARGA PREGUICOSA: a fileira so e pedida quando esta a ate duas da que
      // tem o foco (ou entre as primeiras, antes de a pessoa descer).
      int perto = nSecs <= (zona == Z_CONTEUDO ? fSec : 0) + 3;
      if (perto) garantirKiosk(ordem[i], agora, 0);
      secaoNova(&tmp, SEC_CARTOES, nomes[ordem[i]]);
      tmp.kiosk = ordem[i];
      secaoDoSlot(&tmp, LT_SLOT_K0 + ordem[i]); secaoAcrescentar(&tmp);
    }
  } else {
    secaoNova(&tmp, SEC_CARTOES, i18n("Tocadas recentemente"));
    secaoDaBib(&tmp, b->hist, b->nHist, 0, 0); secaoAcrescentar(&tmp);
    secaoNova(&tmp, SEC_CARTOES, i18n("Salvas"));
    secaoDaBib(&tmp, b->depois, b->nDepois, 0, 0); secaoAcrescentar(&tmp);
    secaoNova(&tmp, SEC_CARTOES, i18n("Música em alta"));
    secaoDoSlot(&tmp, LT_SLOT_K0 + LT_K_MUSICA); secaoAcrescentar(&tmp);
  }
  for (int i = nSecs; i < antes && i < MAX_SEC; i++) secs[i].titulo[0] = 0;
  if (fSec >= nSecs) fSec = nSecs ? nSecs - 1 : 0;
}

static int slotDaGrade(void) {
  switch (aba) {
    case ABA_INSCRICOES: return LT_SLOT_FEED;
    case ABA_AO_VIVO: return LT_SLOT_K0 + LT_K_AO_VIVO;
    case ABA_CANAL: return LT_SLOT_CANAL;
    case ABA_INICIO: return LT_SLOT_INICIO;
    default: return -1;
  }
}

static void montarGrade(void) {
  LtBib *b = legacytube_bib();
  int slot = slotDaGrade();
  nGrade = 0;
  memset(gradeProg, 0, sizeof gradeProg);
  if (slot >= 0) nGrade = legacytube_itens_slot(slot, grade, LT_MAX_ITENS);
  else if (aba == ABA_LISTA) nGrade = ytconta_lista_itens(listaRef, grade, GRADE_MAX);   // a playlist da conta
  else {
    const LtbEntrada *v = aba == ABA_HISTORICO ? b->hist : b->depois;
    int n = aba == ABA_HISTORICO ? b->nHist : b->nDepois;
    for (int i = 0; i < n && nGrade < LT_MAX_ITENS; i++) {
      if (v[i].modo != modo) continue;   // historico de musica nao aparece no LegacyTube
      grade[nGrade++] = v[i].it;
    }
  }
  for (int i = 0; i < nGrade; i++) {
    const LtbEntrada *h = ltbib_hist_achar(b, grade[i].id);
    if (h && h->dur > 0 && modo != LT_MUSICA) gradeProg[i] = (float)(h->pos / h->dur);
  }
  if (fIdx >= nGrade) fIdx = nGrade ? nGrade - 1 : 0;
}

static void montarPagina(void) {
  if (!pag.aberta) return;
  pag.estRel = legacytube_estado_slot(LT_SLOT_RELAC);
  pag.nRel = legacytube_itens_slot(LT_SLOT_RELAC, pag.rel, SEC_MAX);
  if (pag.lista >= pag.nRel) pag.lista = pag.nRel ? pag.nRel - 1 : 0;
  if (pag.zona == PZ_LISTA && !pag.nRel) pag.zona = PZ_ACOES;
}

static float aproxima(float de, float para, float dt) {
  float k = dt * 14.0f;
  if (ajustes_animacoes_reduzidas() || k > 1.0f || k <= 0.0f) k = 1.0f;
  return de + (para - de) * k;
}

// A chave do que tem o foco agora: mudou, a mola do foco recomeca.
static unsigned chaveFoco(void) {
  unsigned h = (unsigned)(zona * 7 + aba * 131 + (menuAberto ? 977 : 0));
  if (pag.aberta) h = 50000u + (unsigned)(pag.zona * 1000 + pag.acao * 31 + pag.chip * 7 + pag.lista * 101);
  else if (zona == Z_TOPO) h += (unsigned)cursorTopo * 13u;
  else if (emPrateleiras()) h += (unsigned)(fSec * 257 + (fSec < nSecs ? secs[fSec].col : 0) * 3);
  else h += (unsigned)fIdx * 5u;
  return h;
}

void legacytubeui_atualizar(float dt, Uint32 agora) {
  agoraQuadro = agora;
  if (teclado_aberto()) teclado_atualizar(dt, agora);
  if (digitando && !teclado_aberto()) {
    int r = teclado_resultado();
    digitando = 0;
    if (r == TECLADO_PRONTO) {
      snprintf(consulta, sizeof consulta, "%s", teclado_texto());
      fIdx = 0; rolY = alvoY = 0.0f; proximaCopia = 0;
      if (consulta[0]) { legacytube_buscar(modo, consulta); zona = Z_CONTEUDO; }
    }
  }
  if (ctxhold_passo(&hold, agora, 1)) { if (abrirMenu(itemFocado())) ctxhold_cancelar(&hold); }
  if (!legacytube_resolvendo()) abrindoId[0] = 0;
  // REPRODUCAO AUTOMATICA: o video da pagina acabou no fim.
  { char id[24];
    if (legacytube_terminou(id, sizeof id) && pag.aberta && !strcmp(id, pag.it.id) &&
        legacytube_bib()->autoplay && pag.nRel > 0 && !menuAberto)
      pag.contaFim = agora + CONTA_MS; }
  if (pag.contaFim && agora >= pag.contaFim) tocarProximo();
  if (!proximaCopia || agora >= proximaCopia) {
    if (emPrateleiras()) montarPrateleiras(agora); else montarGrade();
    montarPagina();
    if (zona == Z_CONTEUDO && !temConteudo()) irParaTopo();
    // Na abertura, o foco desce ao conteudo (o Play do destaque) assim que ele
    // chega; a pessoa que ja andou na barra fica onde esta.
    if (focoInicial && emPrateleiras() && nSecs && (secs[0].n || nSecs > 1)) {
      if (zona == Z_TOPO && cursorTopo == 0) { zona = Z_CONTEUDO; fSec = secs[0].n ? 0 : 1; }
      focoInicial = 0;
    }
    proximaCopia = agora + 300u;
  }
  // A mola do foco: o anel/crescimento entra em ~120 ms no item novo.
  { unsigned c = chaveFoco();
    if (c != focoChave) { focoChave = c; focoT = ajustes_animacoes_reduzidas() ? 1.0f : 0.0f; }
    focoT = anim_mola(focoT, 1.0f, dt, NV_MOLA_FOCO);
    if (focoT > 0.999f) focoT = 1.0f; }
  // Rolagem vertical: o minimo para a fileira em foco caber inteira.
  { float util = BASE_Y - CONT_Y0, topo = 0.0f, h = 0.0f;
    if (zona == Z_CONTEUDO) {
      if (emPrateleiras()) {
        for (int i = 0; i < fSec && i < nSecs; i++) topo += alturaSecao(&secs[i]);
        if (fSec < nSecs) h = alturaSecao(&secs[fSec]) - SEC_GAP;
      } else {
        float lh = alturaFileiraGrade(), y0 = topoGrade() - CONT_Y0;
        topo = y0 + (float)(fIdx / colunasGrade()) * lh;
        h = lh - GAP;
        if (fIdx < colunasGrade()) topo = 0.0f;   // a primeira fileira mostra o cabecalho
      }
      if (topo < alvoY) alvoY = topo;
      else if (topo + h > alvoY + util) alvoY = topo + h - util;
    } else alvoY = 0.0f;
    rolY = aproxima(rolY, alvoY, dt); }
  // Rolagem horizontal das fileiras: o cartao em foco a meia coluna da borda.
  { float cw = cartaoFileiraW(), visivel = larguraConteudo();
    for (int i = 0; i < nSecs; i++) {
      float passo = secs[i].tipo == SEC_CANAIS ? CANAL_D + 40.0f + GAP : cw + GAP;
      float alvoX = (float)secs[i].col * passo - passo * 0.5f;
      float maxX = (float)secs[i].n * passo - GAP - visivel;
      if (secs[i].tipo == SEC_HEROI) alvoX = 0.0f;
      if (alvoX > maxX) alvoX = maxX;
      if (alvoX < 0.0f) alvoX = 0.0f;
      secs[i].rolX = aproxima(secs[i].rolX, alvoX, dt);
    } }
  // "A seguir": o item em foco dentro da coluna.
  if (pag.aberta) {
    float util = BASE_Y - CONT_Y0 - 96.0f, y = (float)pag.lista * LISTA_LH, alvo = pag.rolLista;
    if (y < alvo) alvo = y;
    else if (y + LISTA_LH > alvo + util) alvo = y + LISTA_LH - util;
    pag.rolLista = aproxima(pag.rolLista, alvo, dt);
  }
}

// --- textos ---------------------------------------------------------------------------
static void quandoTxt(long long t, char *d, size_t n) {
  long long dias;
  d[0] = 0;
  if (t <= 0) return;
  dias = ((long long)time(NULL) - t) / 86400;
  if (dias < 0) return;
  if (dias == 0) snprintf(d, n, "%s", i18n("Hoje"));
  else if (dias == 1) snprintf(d, n, "%s", i18n("Ontem"));
  else snprintf(d, n, i18n("Há %d dias"), (int)dias);
}

// 1234 -> "1.2K", 3400000 -> "3.4M" (abreviacao que o YouTube usa em toda lingua).
static void numeroCurto(long long v, char *d, size_t n) {
  if (v >= 1000000000LL) snprintf(d, n, "%.1fB", (double)v / 1e9);
  else if (v >= 1000000LL) snprintf(d, n, "%.1fM", (double)v / 1e6);
  else if (v >= 1000LL) snprintf(d, n, "%.1fK", (double)v / 1e3);
  else snprintf(d, n, "%lld", v);
  { char *p = strstr(d, ".0"); if (p && (p[2] == 'K' || p[2] == 'M' || p[2] == 'B')) memmove(p, p + 2, strlen(p + 2) + 1); }
}

// "canal · 1.2M visualizacoes · Ha 2 dias" (o que existir).
static void metaTxt(const LtItem *it, int comCanal, char *d, size_t n) {
  char qd[48], vw[48];
  size_t k = 0;
  d[0] = 0;
  quandoTxt(it->quando, qd, sizeof qd);
  vw[0] = 0;
  if (it->views > 0) { char num[24]; numeroCurto(it->views, num, sizeof num); snprintf(vw, sizeof vw, i18n("%s visualizações"), num); }
  if (comCanal && it->canal[0]) k += (size_t)snprintf(d + k, n - k, "%s", it->canal);
  if (vw[0] && k < n) k += (size_t)snprintf(d + k, n - k, "%s%s", k ? "  \xc2\xb7  " : "", vw);
  if (qd[0] && k < n) snprintf(d + k, n - k, "%s%s", k ? "  \xc2\xb7  " : "", qd);
}

// Kicker em caixa alta com tracking na cor de marca do acento.
static float kicker(const char *s, float x, float y, float a) {
  char up[160];
  float r, g, b;
  ajustes_acento_marca(&r, &g, &b);
  idioma_maiusc_em(ajustes_idioma(), up, sizeof up, s);
  return txt_tracking(TXT_HERO_SEC, up, (int)(r * 255.0f), (int)(g * 255.0f), (int)(b * 255.0f), x, y, a, 2.4f);
}

// --- pecas ------------------------------------------------------------------------------
static void selo(float xDir, float yBase, const char *txt, float cr, float cg, float cb, float ca) {
  TxtLinha t = txt_linha(TXT_CW_BADGE, txt, 255, 255, 255, 255);
  GfxRect r = { xDir - t.w - 16.0f, yBase - t.h - 8.0f, t.w + 16.0f, t.h + 8.0f };
  gfx_cor(r, 6.0f / r.h, cr, cg, cb, ca);
  txt_desenhar(t, r.x + 8.0f, r.y + 4.0f);
}

// A barra do quanto ja foi visto, no pe da capa, no acento do tema.
static void barraVisto(GfxRect capa, float prog, float raioPx) {
  float ar, ag, ab;
  GfxRect fundo = { capa.x + raioPx * 0.6f, capa.y + capa.h - 9.0f, capa.w - raioPx * 1.2f, 4.0f };
  if (prog <= 0.01f) return;
  ajustes_acento(&ar, &ag, &ab);
  gfx_cor(fundo, 0.5f, 1.0f, 1.0f, 1.0f, 0.28f);
  fundo.w *= prog > 1.0f ? 1.0f : prog;
  gfx_cor(fundo, 0.5f, ar, ag, ab, 1.0f);
}

// A arte 16:9 (ou quadrada) como a Home desenha: GFX_CARD em "cover" (a capa
// hqdefault do YouTube e 4:3 com faixas pretas; o cover corta exatamente as
// faixas) e, sem textura, a superficie de esqueleto #2C2C2C.
static void arte(GfxRect r, const char *url, float f, float raio, int icone) {
  GLuint tex = url && url[0] ? tex_obter_larg(url, r.w) : 0;
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_card_forcar_cover_atual = 1.0f;
    gfx_rect(r, tex, GFX_CARD, f, 0.0f, 0.0f, raio, 0, 0, 0, 1.0f);
    gfx_card_forcar_cover_atual = 0.0f;
    gfx_tex_aspect_atual = 0.0f;
  } else {
    gfx_cor(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
    if (icone) {
      float d = fminf(36.0f, r.h * 0.3f);
      gfx_icone((GfxRect){ r.x + (r.w - d) * 0.5f, r.y + (r.h - d) * 0.5f, d, d },
                modo == LT_MUSICA ? "aj_music" : "aj_video", 0.953f, 0.949f, 0.937f, 0.35f);
    }
  }
}

// A sombra que cai sob o item em foco (NV_FOCO_SOMBRA / NV_SOMBRA_DY).
static void sombraFoco(GfxRect r, float f) {
  if (f <= 0.01f || gfx_efeitos_minimos()) return;
  gfx_rect((GfxRect){ r.x - NV_FOCO_SOMBRA * 0.5f, r.y + NV_SOMBRA_DY - NV_FOCO_SOMBRA * 0.3f,
                      r.w + NV_FOCO_SOMBRA, r.h + NV_FOCO_SOMBRA },
           0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, NV_SOMBRA_ALFA * f);
}

static void cartao(float x, float y, float cw, const LtItem *it, float prog, int focado) {
  float ch = capaH(cw), f = focado ? focoT : 0.0f, raio = 14.0f / ch;
  GfxRect capa = foco_zoom((GfxRect){ x, y, cw, ch }, f);
  char dur[24], meta[200];
  TxtLinha tt, tm;
  sombraFoco(capa, f);
  arte(capa, it->capa, f, raio, 1);
  foco_anel(capa, raio, f, 1.0f);
  // Duracao (ou AO VIVO) no canto de baixo.
  if (it->vivo) selo(capa.x + capa.w - 10.0f, capa.y + capa.h - 10.0f, i18n("AO VIVO"), 0.80f, 0.10f, 0.12f, 0.95f);
  else if (it->duracao > 0) {
    tempoTxt((double)it->duracao, dur, sizeof dur);
    selo(capa.x + capa.w - 10.0f, capa.y + capa.h - (prog > 0.01f ? 18.0f : 10.0f), dur, 0.0f, 0.0f, 0.0f, 0.78f);
  }
  if (!it->vivo) barraVisto(capa, prog, 14.0f);
  // Abrindo este: veu e o anel do app em cima da capa.
  if (abrindoId[0] && !strcmp(abrindoId, it->id) && legacytube_resolvendo()) {
    gfx_cor(capa, raio, 0.0f, 0.0f, 0.0f, 0.55f);
    plrui_anel(capa.x + capa.w * 0.5f, capa.y + capa.h * 0.5f, fminf(64.0f, capa.h * 0.4f), 0, agoraQuadro, 1.0f);
  }
  // Texto: titulo e "canal · visualizacoes · quando", abaixo da capa crescida.
  metaTxt(it, 1, meta, sizeof meta);
  { float ty = capa.y + capa.h + 12.0f;
    tt = txt_linha_corta(TXT_BODY, it->titulo, 243, 242, 239, 255, cw);
    txt_desenhar_alpha(tt, x, ty, focado ? 1.0f : 0.86f);
    if (meta[0]) {
      tm = txt_linha_corta(TXT_CAPTION2, meta, 243, 242, 239, 255, cw);
      txt_desenhar_alpha(tm, x, ty + tt.h + 4.0f, 0.55f);
    } }
}

// Cartao vazio enquanto a fileira chega: a mesma superficie de esqueleto da Home.
static void cartaoEsqueleto(float x, float y, float cw) {
  float ch = capaH(cw);
  gfx_cor((GfxRect){ x, y, cw, ch }, 14.0f / ch, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 0.55f);
  gfx_cor((GfxRect){ x, y + ch + 16.0f, cw * 0.8f, 18.0f }, 0.5f, 1, 1, 1, 0.06f);
  gfx_cor((GfxRect){ x, y + ch + 44.0f, cw * 0.5f, 14.0f }, 0.5f, 1, 1, 1, 0.05f);
}

// Canal da Biblioteca: o disco do avatar (com a inicial sem foto) e o nome.
static void cartaoCanal(float x, float y, const LtItem *it, int focado) {
  float f = focado ? focoT : 0.0f;
  GfxRect r = { x + 20.0f, y, CANAL_D, CANAL_D };
  TxtLinha t;
  if (f > 0.0f && !ajustes_borda_foco()) {
    float s = NV_FOCO_ESCALA_P * f;
    r = (GfxRect){ r.x - r.w * s * 0.5f, r.y - r.h * s * 0.5f, r.w * (1.0f + s), r.h * (1.0f + s) };
  }
  sombraFoco(r, f);
  if (it->avatar[0] && tex_obter_larg(it->avatar, r.w)) arte(r, it->avatar, f, 0.5f, 0);
  else {
    char ini[8] = "?";
    TxtLinha l;
    gfx_cor(r, 0.5f, 0.173f, 0.176f, 0.204f, 1.0f);
    if (it->canal[0]) {
      size_t k = 1;
      while (it->canal[k] && ((unsigned char)it->canal[k] & 0xC0) == 0x80 && k < 4) k++;
      memcpy(ini, it->canal, k); ini[k] = 0;
    }
    l = txt_linha(TXT_TITULO3, ini, 243, 242, 239, 255);
    txt_desenhar_alpha(l, r.x + (r.w - l.w) * 0.5f, r.y + (r.h - l.h) * 0.5f, 0.8f);
  }
  foco_anel(r, 0.5f, f, 1.0f);
  t = txt_linha_corta(TXT_CAPTION, it->canal, 243, 242, 239, 255, CANAL_D + 40.0f);
  txt_desenhar_alpha(t, x + (CANAL_D + 40.0f - t.w) * 0.5f, y + CANAL_D + 18.0f, focado ? 1.0f : 0.78f);
}

// --- a barra de cima (A27) ----------------------------------------------------------------
static void desenharMarca(float x, float yc) {
  float ar, ag, ab, t;
  TxtLinha l = txt_linha(TXT_AJ_TIT28, modo == LT_MUSICA ? "LegacyMusic" : "LegacyTube", 243, 242, 239, 255);
  GfxRect m = { x, yc - 17.0f, 48.0f, 34.0f };
  ajustes_acento(&ar, &ag, &ab);
  t = ajustes_acento_tinta(&ar, &ag, &ab);
  gfx_cor(m, 0.30f, ar, ag, ab, 1.0f);
  gfx_icone((GfxRect){ m.x + 15.0f, m.y + 8.0f, 18.0f, 18.0f }, modo == LT_MUSICA ? "aj_music" : "aj_play", t, t, t, 1.0f);
  txt_desenhar(l, m.x + m.w + 14.0f, yc - l.h * 0.5f);
}
static float larguraMarca(void) {
  return 48.0f + 14.0f + (float)txt_linha(TXT_AJ_TIT28, modo == LT_MUSICA ? "LegacyMusic" : "LegacyTube", 243, 242, 239, 255).w;
}

static void desenharTopo(float dt) {
  int v[6], n = abasDoModo(v), sel = -1;
  float yc = NV_CHROME_TOP + NV_CHROME_H * 0.5f, x = ajustes_ilha_x() + 202.0f;
  float pilH = NV_CHROME_H - 2.0f * NV_CHROME_INSET, pad = 22.0f, xs[6], ws[6], trilhaX, trilhaW;
  float xBusca, wBusca, xDir = xDirConteudo();
  int focoTopo = zona == Z_TOPO && !pag.aberta && !menuAberto && !teclado_aberto();
  if (x < x0Conteudo()) x = x0Conteudo();
  desenharMarca(x, yc);
  // A trilha das abas, logo depois da marca.
  trilhaX = x + larguraMarca() + 36.0f;
  { float px = trilhaX + NV_CHROME_INSET;
    for (int i = 0; i < n; i++) {
      xs[i] = px; ws[i] = (float)txt_largura(TXT_BODY, nomeAba(v[i])) + 2.0f * pad;
      px += ws[i] + 2.0f;
      if (v[i] == abaDeBaixo()) sel = i;
    }
    trilhaW = px - 2.0f + NV_CHROME_INSET - trilhaX; }
  gfx_chrome((GfxRect){ trilhaX, NV_CHROME_TOP, trilhaW, NV_CHROME_H }, 0.5f, 1.0f);
  if (sel >= 0)
    gfx_cor((GfxRect){ xs[sel], NV_CHROME_TOP + NV_CHROME_INSET, ws[sel], pilH }, 0.5f, 0xf3 / 255.0f, 0xf2 / 255.0f, 0xef / 255.0f, 0.18f);
  // A capsula de foco desliza entre as abas (a mola do menu de cima).
  if (focoTopo && cursorTopo < n) {
    if (capW <= 0.0f || ajustes_animacoes_reduzidas()) { capX = xs[cursorTopo]; capW = ws[cursorTopo]; capXv = capWv = 0.0f; }
    capX = anim_mola2(&capXv, capX, xs[cursorTopo], dt, 15.5f);
    capW = anim_mola2(&capWv, capW, ws[cursorTopo], dt, 15.5f);
    gfx_cor((GfxRect){ capX, NV_CHROME_TOP + NV_CHROME_INSET, capW, pilH }, 0.5f, 0xf3 / 255.0f, 0xf2 / 255.0f, 0xef / 255.0f, 1.0f);
  } else capW = 0.0f;
  for (int i = 0; i < n; i++) {
    int focada = focoTopo && cursorTopo == i;
    TxtLinha l = focada ? txt_linha(TXT_BODY, nomeAba(v[i]), TINTA_FOCO, 255) : txt_linha(TXT_BODY, nomeAba(v[i]), 243, 242, 239, 255);
    txt_desenhar_alpha(l, xs[i] + (ws[i] - l.w) * 0.5f, yc - l.h * 0.5f, focada || i == sel ? 1.0f : 0.74f);
  }
  // A BUSCA na ponta direita: campo de texto, entao o foco e o anel do acento.
  xBusca = trilhaX + trilhaW + 32.0f;
  wBusca = xDir - xBusca;
  if (wBusca > 560.0f) { xBusca += wBusca - 560.0f; wBusca = 560.0f; }
  if (wBusca < NV_CHROME_H) { wBusca = NV_CHROME_H; xBusca = xDir - wBusca; }
  { GfxRect b = { xBusca, NV_CHROME_TOP, wBusca, NV_CHROME_H };
    int focada = focoTopo && cursorTopo == n;
    gfx_chrome(b, 0.5f, 1.0f);
    if (focada) {
      float ar, ag, ab;
      ajustes_acento(&ar, &ag, &ab);
      gfx_anel_fora(b, 0.5f, 2.0f, NV_ANEL_FOCO, ar, ag, ab, 1.0f);
    }
    gfx_icone((GfxRect){ b.x + 20.0f, yc - 12.0f, 24.0f, 24.0f }, "aj_search", 0.953f, 0.949f, 0.937f, focada ? 1.0f : 0.7f);
    if (b.w > 180.0f) {
      const char *ph = consulta[0] ? consulta : (modo == LT_MUSICA ? i18n("Buscar músicas") : i18n("Buscar vídeos"));
      TxtLinha t = txt_linha_corta(TXT_BODY, ph, 243, 242, 239, 255, b.w - 120.0f);
      txt_desenhar_alpha(t, b.x + 58.0f, yc - t.h * 0.5f, consulta[0] ? 1.0f : 0.55f);
      // O teclado da busca tem "Falar": o microfone diz que da para ditar.
      gfx_icone((GfxRect){ b.x + b.w - 44.0f, yc - 11.0f, 22.0f, 22.0f }, "aj_mic", 0.953f, 0.949f, 0.937f, 0.5f);
    } }
}

// --- prateleiras ----------------------------------------------------------------------------
static void desenharHeroi(const Secao *s, float y, int foco) {
  float x = x0Conteudo(), tx = x + HEROI_W + 48.0f, tw = xDirConteudo() - tx;
  GfxRect capa = { x, y, HEROI_W, HEROI_H };
  if (!s->n) {
    gfx_cor(capa, 18.0f / HEROI_H, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 0.55f);
    gfx_cor((GfxRect){ tx, y + 90.0f, tw * 0.7f, 40.0f }, 0.5f, 1, 1, 1, 0.06f);
    gfx_cor((GfxRect){ tx, y + 150.0f, tw * 0.45f, 24.0f }, 0.5f, 1, 1, 1, 0.05f);
    return;
  }
  { const LtItem *it = &s->itens[0];
    char meta[200], dur[24], rot[96];
    float yy = y + 26.0f, bx = tx, f0 = foco && s->col == 0 ? focoT : 0.0f, f1 = foco && s->col == 1 ? focoT : 0.0f;
    double r = retomadaDe(it);
    int depois = ltbib_depois_tem(legacytube_bib(), it->id);
    sombraFoco(capa, 0.6f);
    arte(capa, it->capa, 0.0f, 18.0f / HEROI_H, 1);
    if (it->vivo) selo(capa.x + capa.w - 12.0f, capa.y + capa.h - 12.0f, i18n("AO VIVO"), 0.80f, 0.10f, 0.12f, 0.95f);
    else if (it->duracao > 0) { tempoTxt((double)it->duracao, dur, sizeof dur); selo(capa.x + capa.w - 12.0f, capa.y + capa.h - (s->prog[0] > 0.01f ? 20.0f : 12.0f), dur, 0, 0, 0, 0.78f); }
    if (!it->vivo) barraVisto(capa, s->prog[0], 18.0f);
    if (abrindoId[0] && !strcmp(abrindoId, it->id) && legacytube_resolvendo()) {
      gfx_cor(capa, 18.0f / HEROI_H, 0, 0, 0, 0.55f);
      plrui_anel(capa.x + capa.w * 0.5f, capa.y + capa.h * 0.5f, 72.0f, 0, agoraQuadro, 1.0f);
    }
    if (s->kicker[0]) { kicker(s->kicker, tx, yy, 1.0f); yy += 40.0f; }
    yy += txt_bloco_corta(TXT_TITULO3, it->titulo, 243, 242, 239, tx, yy, tw, (float)NV_LD_TITULO3, 1.0f, 2) + 12.0f;
    metaTxt(it, 1, meta, sizeof meta);
    if (meta[0]) { TxtLinha m = txt_linha_corta(TXT_DET_META, meta, 243, 242, 239, 255, tw); txt_desenhar_alpha(m, tx, yy, 0.66f); yy += m.h + 28.0f; }
    if (yy < y + HEROI_H - BOTAO_H_PRIMARIO) yy = y + HEROI_H - BOTAO_H_PRIMARIO;
    if (r > 0) { char t[24]; tempoTxt(r, t, sizeof t); snprintf(rot, sizeof rot, i18n("Continuar de %s"), t); }
    else snprintf(rot, sizeof rot, "%s", i18n("Assistir"));
    { float w = botao_largura(rot, "aj_play", 1);
      botao_pilula((GfxRect){ bx, yy, w, BOTAO_H_PRIMARIO }, rot, "aj_play", f0, 1, 0, 1.0f);
      bx += w + BOTAO_GAP; }
    { const char *l2 = depois ? i18n("Tirar de Assistir depois") : i18n("Assistir depois");
      const char *ic = depois ? "aj_check" : "aj_clock";
      float w = botao_largura(l2, ic, 0);
      botao_pilula((GfxRect){ bx, yy, w, BOTAO_H_PRIMARIO }, l2, ic, f1, 0, 0, 1.0f); } }
}

// A LUZ DO DESTAQUE: a copia desfocada da capa (assada uma vez) atras do topo,
// apagando para o fundo. Fora nos efeitos minimos e quando o destaque rolou.
static void desenharLuzHeroi(const Secao *s, float y) {
  GLuint t, d;
  float a = 1.0f - rolY / HEROI_SEC_H;
  GfxRect r;
  if (gfx_efeitos_minimos() || !s->n || a <= 0.02f || !s->itens[0].capa[0]) return;
  if (!(t = tex_obter_larg(s->itens[0].capa, HEROI_W)) || !(d = gfx_desfocado(t, s->itens[0].capa))) return;
  r = (GfxRect){ 0.0f, 0.0f, NV_TELA_W, y + HEROI_SEC_H + 80.0f };
  gfx_tex_aspect_atual = tex_aspecto(s->itens[0].capa);
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(r, d, GFX_CARD, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0, 0.42f * a);
  gfx_card_forcar_cover_atual = 0.0f;
  gfx_tex_aspect_atual = 0.0f;
  gfx_veu_css(r, 0, 0.0f, 0.75f, 0.95f * a);   // some no fundo, embaixo
}

static void desenharPrateleiras(void) {
  float y = CONT_Y0 - rolY, cw = cartaoFileiraW(), ch = capaH(cw), x0 = x0Conteudo(), w = larguraConteudo();
  float topoVisivel = NV_CHROME_TOP + NV_CHROME_H + 8.0f;
  if (nSecs && secs[0].tipo == SEC_HEROI) desenharLuzHeroi(&secs[0], y);
  for (int i = 0; i < nSecs; i++) {
    Secao *s = &secs[i];
    float h = alturaSecao(s), yc = y + CABECA_H;
    int foco = zona == Z_CONTEUDO && fSec == i && !menuAberto && !pag.aberta;
    if (y + h < topoVisivel || y > NV_TELA_H) { y += h; continue; }
    if (s->tipo == SEC_HEROI) {
      gfx_recorte(0, topoVisivel, NV_TELA_W, NV_TELA_H - topoVisivel);
      desenharHeroi(s, y, foco);
      gfx_sem_recorte();
      y += h;
      continue;
    }
    // O titulo da fileira (o da Home): nunca passa por cima da barra.
    if (y + 8.0f >= topoVisivel) {
      TxtLinha t = txt_linha_corta(TXT_ROW_TITULO, s->titulo, 243, 242, 239, 255, w);
      txt_desenhar_alpha(t, x0, y + (CABECA_H - t.h) * 0.5f - 6.0f, foco ? 1.0f : 0.82f);
    }
    { float ry = yc - 24.0f > topoVisivel ? yc - 24.0f : topoVisivel;
      gfx_recorte(x0 - 40.0f, ry, w + 80.0f, NV_TELA_H - ry); }
    if (s->carregando) {
      for (int k = 0; k * (cw + GAP) < w + cw; k++) cartaoEsqueleto(x0 + (float)k * (cw + GAP), yc, cw);
    } else if (s->tipo == SEC_CANAIS) {
      float passo = CANAL_D + 40.0f + GAP;
      for (int k = 0; k < s->n; k++) {
        float x = x0 + (float)k * passo - s->rolX;
        if (x + passo < x0 - 40.0f || x > x0 + w + 40.0f) continue;
        cartaoCanal(x, yc, &s->itens[k], foco && s->col == k);
      }
    } else {
      // O cartao em foco por ultimo: o anel e a sombra dele por cima dos vizinhos.
      for (int pass = 0; pass < 2; pass++)
        for (int k = 0; k < s->n; k++) {
          float x = x0 + (float)k * (cw + GAP) - s->rolX;
          int f = foco && s->col == k;
          if (f != pass) continue;
          if (x + cw < x0 - 40.0f || x > x0 + w + 40.0f) continue;
          cartao(x, yc, cw, &s->itens[k], s->prog[k], f);
        }
    }
    (void)ch;
    gfx_sem_recorte();
    y += h;
  }
  { const char *d = dicaConta();
    if (d[0] && y + 8.0f >= topoVisivel && y < NV_TELA_H - 40.0f) {
      TxtLinha t = txt_linha_corta(TXT_CAPTION, d, 243, 242, 239, 255, w);
      gfx_icone((GfxRect){ x0, y + 4.0f, 22.0f, 22.0f }, "aj_user", 0.953f, 0.949f, 0.937f, 0.45f);
      txt_desenhar_alpha(t, x0 + 34.0f, y + 4.0f + (22.0f - t.h) * 0.5f, 0.55f);
    } }
}

// O cabecalho da grade (nome da aba, do canal ou "Resultados para") e o estado.
static void cabecalhoGrade(float y, const char *titulo, const char *sub) {
  float x = x0Conteudo(), w = larguraConteudo();
  TxtLinha t = txt_linha_corta(TXT_ROW_TITULO, titulo, 243, 242, 239, 255, w * 0.6f);
  if (aba == ABA_CANAL) {
    GfxRect av = { x, y + (CABECA_H - 48.0f) * 0.5f - 6.0f, 48.0f, 48.0f };
    if (canalAvatar[0] && tex_obter_larg(canalAvatar, 48.0f)) arte(av, canalAvatar, 0.0f, 0.5f, 0);
    else gfx_cor(av, 0.5f, 0.173f, 0.176f, 0.204f, 1.0f);
    x += 64.0f;
  }
  txt_desenhar(t, x, y + (CABECA_H - t.h) * 0.5f - 6.0f);
  if (sub && sub[0]) {
    TxtLinha s = txt_linha_corta(TXT_CAPTION, sub, 243, 242, 239, 255, xDirConteudo() - x - t.w - 24.0f);
    txt_desenhar_alpha(s, x + t.w + 24.0f, y + (CABECA_H - s.h) * 0.5f - 4.0f, 0.55f);
  }
}

static void desenharGrade(void) {
  float cw = cartaoGradeW(), hLin = alturaFileiraGrade(), x0 = x0Conteudo();
  float topoVisivel = NV_CHROME_TOP + NV_CHROME_H + 8.0f, y0 = topoGrade() - rolY;
  int c = colunasGrade(), slot = slotDaGrade(), est = slot >= 0 ? legacytube_estado_slot(slot) : LT_PRONTO, focoI = -1;
  char tit[260], sub[300];
  LtBib *b = legacytube_bib();
  sub[0] = 0;
  if (aba == ABA_INICIO) snprintf(tit, sizeof tit, i18n("Resultados para “%s”"), consulta);
  else snprintf(tit, sizeof tit, "%s", aba == ABA_CANAL ? canalNome : nomeAba(aba));
  if (!legacytube_disponivel()) snprintf(sub, sizeof sub, "%s", i18n("Disponível no Android por enquanto."));
  else if (est == LT_ERRO) snprintf(sub, sizeof sub, i18n("Não deu para carregar: %s"), legacytube_erro_slot(slot));
  else if (est == LT_CARREGANDO || (est == LT_PARADO && slot >= 0)) snprintf(sub, sizeof sub, "%s", i18n("Carregando…"));
  else if (aba == ABA_INSCRICOES && b->nSubs) snprintf(sub, sizeof sub, "%s", i18n("Vídeos novos dos canais que você segue"));
  else if (aba == ABA_INSCRICOES) snprintf(sub, sizeof sub, "%s", i18n("Nenhuma inscrição ainda. Segure OK num vídeo e escolha Inscrever-se."));
  else if (aba == ABA_LISTA) {
    int el = ytconta_lista_estado(listaRef);
    if (!nGrade && (el == YTC_CARREGANDO || el == YTC_NADA)) snprintf(sub, sizeof sub, "%s", i18n("Carregando…"));
    else if (!nGrade && el == YTC_ERRO) snprintf(sub, sizeof sub, "%s", i18n("Não deu para carregar a playlist."));
    else if (!nGrade) snprintf(sub, sizeof sub, "%s", i18n("Nada por aqui ainda"));
  }
  else if (aba == ABA_HISTORICO && !nGrade) snprintf(sub, sizeof sub, "%s", i18n("Nada assistido ainda."));
  else if (aba == ABA_DEPOIS && !nGrade)
    snprintf(sub, sizeof sub, "%s", modo == LT_MUSICA ? i18n("Nenhuma música salva. Segure OK numa música para salvar.")
                                                      : i18n("Nada em Assistir depois. Segure OK num vídeo para guardar."));
  if (CONT_Y0 - rolY + 8.0f >= topoVisivel) cabecalhoGrade(CONT_Y0 - rolY, tit, sub);
  gfx_recorte(x0 - 40.0f, topoVisivel, larguraConteudo() + 80.0f, NV_TELA_H - topoVisivel);
  if (!nGrade && (est == LT_CARREGANDO || (aba == ABA_LISTA && ytconta_lista_estado(listaRef) == YTC_CARREGANDO)))
    for (int i = 0; i < c * 2; i++) cartaoEsqueleto(x0 + (float)(i % c) * (cw + GAP), y0 + (float)(i / c) * hLin, cw);
  for (int i = 0; i < nGrade; i++) {
    float x = x0 + (float)(i % c) * (cw + GAP), y = y0 + (float)(i / c) * hLin;
    int f = zona == Z_CONTEUDO && fIdx == i && !menuAberto && !pag.aberta;
    if (y + hLin < topoVisivel) continue;
    if (y > NV_TELA_H) break;
    if (f) { focoI = i; continue; }
    cartao(x, y, cw, &grade[i], gradeProg[i], 0);
  }
  if (focoI >= 0)
    cartao(x0 + (float)(focoI % c) * (cw + GAP), y0 + (float)(focoI / c) * hLin, cw, &grade[focoI], gradeProg[focoI], 1);
  gfx_sem_recorte();
}

// --- pagina do video -----------------------------------------------------------------------
static const char *rotuloAcaoPagina(int ap) {
  LtBib *b = legacytube_bib();
  switch (ap) {
    case AP_INSCREVER: return ltbib_sub_tem(b, pag.it.canalUrl) ? i18n("Cancelar inscrição") : i18n("Inscrever-se");
    case AP_DEPOIS: return ltbib_depois_tem(b, pag.it.id) ? i18n("Tirar de Assistir depois") : i18n("Assistir depois");
    case AP_CANAL: return i18n("Abrir canal");
    default: return i18n("Assistir");
  }
}
static const char *iconeAcaoPagina(int ap) {
  LtBib *b = legacytube_bib();
  switch (ap) {
    case AP_INSCREVER: return ltbib_sub_tem(b, pag.it.canalUrl) ? "aj_check" : "aj_bell";
    case AP_DEPOIS: return ltbib_depois_tem(b, pag.it.id) ? "aj_check" : "aj_clock";
    case AP_CANAL: return "aj_user";
    default: return "aj_play";
  }
}
static void rotuloChip(int c, char *d, size_t n, const char **icone) {
  LtBib *b = legacytube_bib();
  switch (c) {
    case CH_QUALIDADE: snprintf(d, n, "%dp", b->qualidade); *icone = "aj_monitor-play"; break;
    case CH_LEGENDAS: snprintf(d, n, "%s", i18n("Legendas")); *icone = b->legendas ? "aj_square-check" : "aj_square"; break;
    case CH_VELOCIDADE: vel_rotulo(d, n, b->velocidade ? b->velocidade : VEL_NORMAL); *icone = "aj_gauge"; break;
    default: snprintf(d, n, "%s", i18n("Reprodução automática")); *icone = b->autoplay ? "aj_square-check" : "aj_square"; break;
  }
}

static void desenharListaSeguir(GfxRect r) {
  float y0 = r.y + 92.0f, x = r.x + 16.0f, w = r.w - 32.0f;
  LtBib *b = legacytube_bib();
  TxtLinha t = txt_linha(TXT_ROW_TITULO, i18n("A seguir"), 243, 242, 239, 255);
  gfx_vidro_ou_solido(r, NV_FOLHA_RAIO / r.h, GFX_VIDRO_DENS, 1.0f, 0.082f, 0.086f, 0.102f, 1.0f);
  txt_desenhar(t, r.x + 28.0f, r.y + 28.0f);
  // O estado da reproducao automatica, como o mockup ("Autoplay on" em verde).
  { char st[160];
    TxtLinha s;
    snprintf(st, sizeof st, "%s \xc2\xb7 %s", i18n("Reprodução automática"), b->autoplay ? i18n("Ligada") : i18n("Desligada"));
    s = b->autoplay ? txt_linha_corta(TXT_CAPTION2, st, 76, 195, 138, 255, r.w - 56.0f)
                    : txt_linha_corta(TXT_CAPTION2, st, 243, 242, 239, 255, r.w - 56.0f);
    txt_desenhar_alpha(s, r.x + 28.0f, r.y + 32.0f + t.h, b->autoplay ? 1.0f : 0.5f); }
  gfx_recorte(r.x, y0, r.w, r.y + r.h - 16.0f - y0);
  if (!pag.nRel) {
    if (pag.estRel == LT_CARREGANDO || pag.estRel == LT_PARADO)
      for (int i = 0; i < 4; i++) {
        float y = y0 + 8.0f + (float)i * LISTA_LH;
        gfx_cor((GfxRect){ x + 12.0f, y, 160.0f, 90.0f }, 10.0f / 90.0f, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 0.5f);
        gfx_cor((GfxRect){ x + 188.0f, y + 12.0f, w - 220.0f, 18.0f }, 0.5f, 1, 1, 1, 0.06f);
      }
    else {
      TxtLinha m = txt_linha_corta(TXT_CAPTION, pag.estRel == LT_ERRO ? legacytube_erro_slot(LT_SLOT_RELAC) : i18n("Nada por aqui ainda"),
                                   243, 242, 239, 255, w - 24.0f);
      txt_desenhar_alpha(m, x + 12.0f, y0 + 12.0f, 0.5f);
    }
  }
  for (int i = 0; i < pag.nRel; i++) {
    float y = y0 + (float)i * LISTA_LH - pag.rolLista;
    const LtItem *it = &pag.rel[i];
    int f = pag.zona == PZ_LISTA && pag.lista == i && !menuAberto && !pag.contaFim;
    GfxRect ln = { x, y, w, LISTA_LH - 8.0f }, th = { x + 12.0f, y + 9.0f, 160.0f, 90.0f };
    char dur[24];
    if (y + LISTA_LH < y0 || y > r.y + r.h) continue;
    if (f) ajustes_ui_foco_linha(ln, 18.0f);
    arte(th, it->capa, 0.0f, 10.0f / 90.0f, 1);
    if (it->vivo) selo(th.x + th.w - 6.0f, th.y + th.h - 6.0f, i18n("AO VIVO"), 0.80f, 0.10f, 0.12f, 0.95f);
    else if (it->duracao > 0) { tempoTxt((double)it->duracao, dur, sizeof dur); selo(th.x + th.w - 6.0f, th.y + th.h - 6.0f, dur, 0, 0, 0, 0.78f); }
    { float tx = th.x + th.w + 16.0f, tw = ln.x + ln.w - tx - 12.0f;
      float hT = txt_bloco_corta(TXT_CAPTION, it->titulo, 243, 242, 239, tx, y + 10.0f, tw, 27.0f, f ? 1.0f : 0.88f, 2);
      TxtLinha c = txt_linha_corta(TXT_CAPTION2, it->canal, 243, 242, 239, 255, tw);
      txt_desenhar_alpha(c, tx, y + 14.0f + hT, 0.55f); }
    // A contagem da reproducao automatica sobre o primeiro.
    if (i == 0 && pag.contaFim) {
      float p = 1.0f - (float)(pag.contaFim - agoraQuadro) / (float)CONTA_MS;
      gfx_cor(th, 10.0f / 90.0f, 0, 0, 0, 0.5f);
      plrui_trilho((GfxRect){ th.x + 10.0f, th.y + th.h - 14.0f, th.w - 20.0f, 4.0f }, p, -1.0f, 0, 0, 1.0f);
    }
  }
  gfx_sem_recorte();
}

static void desenharPagina(void) {
  float x0 = x0Conteudo(), xDir = xDirConteudo(), listaX = xDir - LISTA_W, colW = listaX - 40.0f - x0;
  float pw = colW, ph = pw * 9.0f / 16.0f, maxH = BASE_Y - CONT_Y0 - 320.0f, y;
  const LtItem *it = &pag.it;
  const LtbEntrada *h = ltbib_hist_achar(legacytube_bib(), it->id);
  double dur = h && h->dur > 0 ? h->dur : (double)it->duracao, pos = h ? h->pos : 0.0;
  int resolvendo = legacytube_resolvendo() && !strcmp(abrindoId, it->id);
  int v[AP_N], n = acoesPagina(v);
  char meta[200];
  if (ph > maxH) { ph = maxH; pw = ph * 16.0f / 9.0f; }
  // A CAPA no lugar do video (o player abre por cima e volta para ca).
  { GfxRect capa = { x0, CONT_Y0, pw, ph };
    sombraFoco(capa, 0.5f);
    arte(capa, it->capa, 0.0f, 18.0f / ph, 1);
    if (resolvendo) {
      TxtLinha a = txt_linha(TXT_BODY, i18n("Abrindo…"), 243, 242, 239, 255);
      gfx_cor(capa, 18.0f / ph, 0, 0, 0, 0.55f);
      plrui_anel(capa.x + capa.w * 0.5f, capa.y + capa.h * 0.5f - 20.0f, 80.0f, 0, agoraQuadro, 1.0f);
      txt_desenhar(a, capa.x + (capa.w - a.w) * 0.5f, capa.y + capa.h * 0.5f + 40.0f);
    } else if (pag.contaFim && pag.nRel > 0) {
      int s = (int)((pag.contaFim - agoraQuadro + 999u) / 1000u);
      char m[64];
      TxtLinha a, b2;
      snprintf(m, sizeof m, i18n("Próximo em %d s"), s);
      a = txt_linha(TXT_HEADLINE, m, 243, 242, 239, 255);
      b2 = txt_linha_corta(TXT_BODY, pag.rel[0].titulo, 243, 242, 239, 255, capa.w - 80.0f);
      gfx_cor(capa, 18.0f / ph, 0, 0, 0, 0.62f);
      txt_desenhar(a, capa.x + (capa.w - a.w) * 0.5f, capa.y + capa.h * 0.5f - a.h - 4.0f);
      txt_desenhar_alpha(b2, capa.x + (capa.w - b2.w) * 0.5f, capa.y + capa.h * 0.5f + 8.0f, 0.8f);
    } else {
      float d = 96.0f;
      gfx_cor((GfxRect){ capa.x + (capa.w - d) * 0.5f, capa.y + (capa.h - d) * 0.5f, d, d }, 0.5f, 0, 0, 0, 0.45f);
      gfx_icone((GfxRect){ capa.x + capa.w * 0.5f - 18.0f, capa.y + capa.h * 0.5f - 22.0f, 44.0f, 44.0f }, "aj_play", 1, 1, 1, 0.95f);
    }
    y = capa.y + capa.h + 26.0f; }
  // A BARRA do player (plrui_barra) com o que ja foi visto e o patrocinio que
  // o SponsorBlock pula, e os tempos dos dois lados.
  if (dur > 0 && !it->vivo) {
    LtTrecho tr[LT_MAX_TRECHOS];
    float ti[LT_MAX_TRECHOS], tf[LT_MAX_TRECHOS];
    int nt = legacytube_trechos_fracoes(tr, legacytube_trechos_de(it->id, tr, LT_MAX_TRECHOS), dur, ti, tf, LT_MAX_TRECHOS);
    char a[24], b[24];
    TxtLinha la, lb;
    plrui_tempo(a, sizeof a, pos);
    plrui_tempo(b, sizeof b, dur);
    la = txt_linha(TXT_CAPTION2, a, 243, 242, 239, 255);
    lb = txt_linha(TXT_CAPTION2, b, 243, 242, 239, 255);
    { float bx = x0 + la.w + 18.0f, bw = pw - la.w - lb.w - 36.0f;
      plrui_barra(bx, y + la.h * 0.5f - 3.0f, bw, (float)(pos / dur), 0.0f, 0, NULL, 0, 1.0f);
      if (nt > 0) plrui_barra_trechos(bx, y + la.h * 0.5f - 3.0f, bw, 0, ti, tf, nt, 1.0f); }
    txt_desenhar_alpha(la, x0, y, 0.7f);
    txt_desenhar_alpha(lb, x0 + pw - lb.w, y, 0.7f);
    y += la.h + 22.0f;
  }
  y += txt_bloco_corta(TXT_HEADLINE, it->titulo, 243, 242, 239, x0, y, colW, 46.0f, 1.0f, 2) + 6.0f;
  metaTxt(it, 1, meta, sizeof meta);
  if (meta[0]) { TxtLinha m = txt_linha_corta(TXT_DET_META, meta, 243, 242, 239, 255, colW); txt_desenhar_alpha(m, x0, y, 0.62f); y += m.h + 24.0f; }
  // AS ACOES (botoes.h): Assistir e o primario; os outros secundarios. Sem
  // lugar para os rotulos, Assistir depois e Abrir canal viram discos.
  { float tot = 0.0f, bx = x0;
    int discos;
    for (int i = 0; i < n; i++) tot += botao_largura(rotuloAcaoPagina(v[i]), iconeAcaoPagina(v[i]), i == 0) + BOTAO_GAP;
    discos = tot > colW;
    for (int i = 0; i < n; i++) {
      float f = pag.zona == PZ_ACOES && pag.acao == i && !menuAberto && !pag.contaFim ? focoT : 0.0f;
      const char *rot = rotuloAcaoPagina(v[i]), *ic = iconeAcaoPagina(v[i]);
      if (i == 0) {
        double r = retomadaDe(it);
        char rr[96];
        if (r > 0) { char t[24]; tempoTxt(r, t, sizeof t); snprintf(rr, sizeof rr, i18n("Continuar de %s"), t); }
        else snprintf(rr, sizeof rr, "%s", rot);
        { float w = botao_largura(rr, ic, 1);
          botao_pilula((GfxRect){ bx, y, w, BOTAO_H_PRIMARIO }, rr, ic, f, 1, 0, 1.0f);
          bx += w + BOTAO_GAP; }
      } else if (discos && (v[i] == AP_DEPOIS || v[i] == AP_CANAL)) {
        botao_disco((GfxRect){ bx, y, BOTAO_H_PRIMARIO, BOTAO_H_PRIMARIO }, ic, f, 1.0f);
        // O disco em foco diz o que e, embaixo dele.
        if (f > 0.5f) { TxtLinha l = txt_linha(TXT_CAPTION2, rot, 243, 242, 239, 255); txt_desenhar_alpha(l, bx, y + BOTAO_H_PRIMARIO + 6.0f, 0.7f); }
        bx += BOTAO_H_PRIMARIO + BOTAO_GAP;
      } else {
        float w = botao_largura(rot, ic, 0);
        botao_pilula((GfxRect){ bx, y + (BOTAO_H_PRIMARIO - BOTAO_H_SECUNDARIO) * 0.5f, w, BOTAO_H_SECUNDARIO }, rot, ic, f, 0, 0, 1.0f);
        bx += w + BOTAO_GAP;
      }
    }
    y += BOTAO_H_PRIMARIO + 26.0f; }
  // OS CHIPS: qualidade, legendas, velocidade e reproducao automatica.
  { float bx = x0;
    for (int c = 0; c < CH_N; c++) {
      char rot[96];
      const char *ic = NULL;
      float f = pag.zona == PZ_CHIPS && pag.chip == c && !menuAberto && !pag.contaFim ? focoT : 0.0f, w;
      rotuloChip(c, rot, sizeof rot, &ic);
      w = botao_largura(rot, ic, 0);
      if (bx + w > x0 + colW) break;
      botao_pilula((GfxRect){ bx, y, w, BOTAO_H_SECUNDARIO }, rot, ic, f, 0, 0, 1.0f);
      bx += w + BOTAO_GAP * 0.75f;
    } }
  desenharListaSeguir((GfxRect){ listaX, CONT_Y0, LISTA_W, BASE_Y - CONT_Y0 });
}

// --- menu ------------------------------------------------------------------------------------
static void desenharMenu(void) {
  float w = 560.0f, lh = 64.0f, h = 108.0f + lh * (float)menuN;
  GfxRect r = { xDirConteudo() - w, (NV_TELA_H - h) * 0.5f, w, h };
  TxtLinha tt, tc;
  ajustes_ui_ilha(r, 28, 1);
  tt = txt_linha_corta(TXT_ILHA_ITEM, menuItem.titulo, 243, 242, 239, 255, w - 56.0f);
  tc = txt_linha_corta(TXT_ILHA_HORA, menuItem.canal, 243, 242, 239, 255, w - 56.0f);
  txt_desenhar(tt, r.x + 28.0f, r.y + 24.0f);
  txt_desenhar_alpha(tc, r.x + 28.0f, r.y + 24.0f + tt.h + 4.0f, 0.55f);
  for (int i = 0; i < menuN; i++) {
    GfxRect ln = { r.x + 12.0f, r.y + 92.0f + lh * (float)i, w - 24.0f, lh - 6.0f };
    char rot[160];
    TxtLinha t;
    float yc = ln.y + ln.h * 0.5f;
    rotuloAcao(menuAcoes[i], rot, sizeof rot);
    if (i == menuFoco) ajustes_ui_foco_linha(ln, 18);
    gfx_icone((GfxRect){ ln.x + 18.0f, yc - 12.0f, 24.0f, 24.0f }, iconeAcao(menuAcoes[i]), 0.953f, 0.949f, 0.937f, 0.85f);
    t = txt_linha_corta(TXT_ILHA_ITEM, rot, 243, 242, 239, 255, ln.w - 80.0f);
    txt_desenhar(t, ln.x + 60.0f, yc - t.h * 0.5f);
  }
}

void legacytubeui_desenhar(Uint32 agora) {
  static Uint32 antes;
  float dt = antes ? (float)(agora - antes) / 1000.0f : 0.0f;
  if (dt > 0.1f) dt = 0.1f;
  antes = agora;
  agoraQuadro = agora;
  // Sem fundo proprio: o glClear do app (#0D0D0D ou o sopro do tema) e o fundo.
  if (pag.aberta) desenharPagina();
  else if (!legacytube_disponivel()) {
    TxtLinha t = txt_linha(TXT_HEADLINE, i18n("Disponível no Android por enquanto."), 243, 242, 239, 255);
    txt_desenhar_alpha(t, x0Conteudo(), CONT_Y0 + 40.0f, 0.7f);
  } else if (emPrateleiras()) {
    desenharPrateleiras();
    if (!nSecs && aba == ABA_BIBLIOTECA) {
      // Biblioteca vazia: nada a carregar (a dica da conta, se houver, ja saiu).
      if (!dicaConta()[0]) {
        TxtLinha t = txt_linha(TXT_BODY, i18n("Nada por aqui ainda"), 243, 242, 239, 255);
        txt_desenhar_alpha(t, x0Conteudo(), CONT_Y0 + 20.0f, 0.55f);
      }
    } else if (!nSecs) {
      TxtLinha t = txt_linha(TXT_BODY, i18n("Carregando…"), 243, 242, 239, 255);
      txt_desenhar_alpha(t, x0Conteudo(), CONT_Y0 + 20.0f, 0.55f);
    }
  } else desenharGrade();
  desenharTopo(dt);
  // A dica do gesto, discreta no rodape (o menu do item nao e obvio).
  if (!menuAberto && !teclado_aberto() && !pag.aberta && zona == Z_CONTEUDO && itemFocado()) {
    TxtLinha d = txt_linha(TXT_CAPTION2, i18n("Segure para opções"), 243, 242, 239, 255);
    txt_desenhar_alpha(d, xDirConteudo() - d.w, NV_TELA_H - 30.0f - d.h, 0.38f);
  }
  if (menuAberto) { ajustes_ui_veu(); desenharMenu(); }
  if (teclado_aberto()) teclado_desenhar(agora);
}
