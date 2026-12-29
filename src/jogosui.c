// Ver jogosui.h.
//
// DUAS VISTAS, no material de Ajustes e da Home (dono, 12/12: "mais premium,
// e no tema do Native Legacy"; mockup aprovado "Games hub" + "Game links
// panel", 12/12):
//   PAINEL  filtros (Todos, Ao vivo, Hoje, Amanha e os esportes que existem),
//           o destaque (ate 3 jogos ao vivo que se revezam a cada ~5,5 s, com
//           os melhores links) e as fileiras Ao vivo agora / Mais tarde /
//           Outros em cartoes com escudos de iniciais.
//   JOGO    o painel de TODOS os links, agrupados por addon, que entra da
//           direita por cima do hub apagado (TV) ou sobe de baixo como folha
//           (telefone, tela estreita/retrato); filtros dos links (qualidade,
//           idioma) no alto dele.
// So o que os addons dizem aparece: sem placar nem velocidade inventados. O
// "Status:" do addon vira o selo (minuto, inicio); o ponto ambar de um link so
// sai quando ele falhou nesta TV (fontesmortas).
//
// MOVIMENTO, todo pelas molas/rampas do app (anim.h, revela.h) e desligado por
// "Animacoes reduzidas" (anim_politica_reduzida): fileiras e cartoes sobem em
// cascata ao abrir; o cartao em foco cresce 7% e sobe, com vidro mais claro,
// contorno branco e sombra; uma luz passa por ele uma vez por foco; o destaque
// troca com esmaecer + deslize e uma barra fina de progresso (parado com o foco
// dentro dele); os pontos AO VIVO pulsam; o painel desliza e as linhas entram
// em cascata; o anel do pulo automatico gira.
//
// GPU FRACA (Mali-450, gpunivel.h): com efeitos LEVES somem a luz que passa, o
// crescimento do cartao (vira so contorno) e o deslize do destaque (so
// esmaece); com MINIMOS tambem as sombras, o pulso e o hub desenhado atras do
// painel aberto (so o fundo). Nada aloca por quadro: tudo em vetores estaticos.
//
// TAMANHOS: a tela e a virtual da escala de texto (NV_TXT_TELA, como a Home).
// Larga (>= 1500) e a TV do mockup; estreita (retrato, telefone, tablet em pe,
// texto grande) empilha o destaque e manda os "melhores links" para baixo dele
// (ou os esconde quando a altura nao da). No modo celular (layout_modo_mobile)
// o painel de links vira folha de largura inteira, os alvos de toque tem no
// minimo 44 dp (132 px reais: o lado curto da tela tem 1080 = ~360 dp) e o
// dedo rola fileiras, pagina e lista.
#include "jogosui.h"
#include "ctxlista.h"
#include "multivisao.h"   // segurar OK num link: multiview
#include "perfiltv.h"
#include "player.h"
#include "streams.h"
#include "video.h"
#include "jogos.h"
#include "livetv_regras.h"
#include "addons.h"
#include "ajustes.h"
#include "anim.h"
#include "botoes.h"
#include "buscanorm.h"
#include "castui.h"
#include "catalogo.h"
#include "gfx.h"
#include "idioma.h"
#include "idiomacod.h"
#include "ilha.h"
#include "layout.h"
#include "lmilha.h"
#include "legacytube.h"
#include "ponteiro.h"
#include "qr.h"
#include "revela.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"
#define NV_TXT_TELA   // NV_TELA_W/H = tela virtual da escala de texto (escala.h)
#include "escala.h"
#include <math.h>
#include <stdio.h>
#include <ctype.h>
#include <string.h>
#include <time.h>

// Os filtros do painel de addons. Na aba Add-ons da Legacy Arena eles descem
// para baixo do cabecalho da Arena (duas linhas na tela estreita) e da linha de
// andamento dos addons (arena_ui.inc).
static float arTopoExtra(void);
#define TOPO        (120.0f + arTopoExtra())
#define CHIP_H       56.0f
#define DEST_H_TV   420.0f
#define CARD_W      408.0f   // 272 do mockup de 1280
#define CARD_VIVO_H 240.0f
#define CARD_H      200.0f
#define CARD_GAP     27.0f
#define SEC_TIT      60.0f   // titulo da fileira
#define SEC_GAP      44.0f
#define LINHA_H      84.0f
#define LINHA_GAP     6.0f
#define GRUPO_H      56.0f
#define MAX_CARTOES  60      // por fileira: o resto fica no filtro
#define MAX_FILTROS  (4 + JG_ESP_N)
#define MAX_LFILTROS 5
#define MAX_DESTAQUE 3
#define FOCO_ESCALA  0.07f   // o cartao em foco: 1,07 (mockup)
#define FOCO_SOBE     6.0f
#define DEST_MS    5500.0f   // cada jogo do destaque
#define TROCA_MS    700.0f   // esmaecer + deslize da troca
#define PAINEL_MS   450.0f   // o painel de links entrando/saindo
#define LUZ_MS      720.0f   // a luz que passa no cartao novo
// Quanto o jogo fica em foco antes de os links dele serem pedidos: andar
// pelos cartoes nao dispara um pedido por jogo que passou.
#define LINKS_ESPERA_MS 600u

enum { MODO_PAINEL = 0, MODO_JOGO = 1 };
enum { F_TODOS = 0, F_VIVO, F_HOJE, F_AMANHA, F_ESPORTE };
enum { SEC_VIVO = 0, SEC_DEPOIS, SEC_OUTROS, SEC_N };
enum { R_FILTROS = 0, R_DESTAQUE = 1, R_SEC = 2 };   // fileiras do painel; R_SEC + secao

static const char *const ESP_NOME[JG_ESP_N] = {
  NULL, "Futebol", "Futebol americano", "Basquete", "Lutas", "Automobilismo",
  "Hóquei", "Beisebol", "Tênis", "Críquete"
};
static const char *const SEC_NOME[SEC_N] = { "Ao vivo agora", "Mais tarde", "Outros" };

static JgJogo  lista[JG_MAX_JOGOS];
static int     nLista;
// As linhas (links e entradas) do jogo aberto na vista JOGO, ou do destaque.
static JgLinha linhas[JG_MAX_LINHAS];
static int     nLinhas;

typedef struct { int tipo, esporte, n; } Filtro;
static Filtro filtros[MAX_FILTROS];
static int nFiltros, filtroTipo = F_TODOS, filtroEsp;
static int sec[SEC_N][MAX_CARTOES], nSec[SEC_N], destaque = -1;   // indices em lista[]

static int modo, sair, pediuRelogio, pedido = -1, pedidoEntrada = -1, pedidoLink = -1;
// Painel: fileira em foco, filtro em foco, botao do destaque em foco, cartao
// em foco por secao (pelo id do jogo, para a lista que reordena nao trocar o
// foco de jogo).
static int fileira, focoFiltro, focoHero, focoCartao[SEC_N], idCartao[SEC_N] = { -1, -1, -1 };
static float rolarY, rolarX[SEC_N], rolarFiltros;
// Jogo: o jogo aberto, a coluna (0 filtros, 1 links), filtro e linha em foco.
static int jogoId = -1, coluna, focoLF, lfiltro, focoLinha;
static float rolarLista, rolarLF;
typedef struct { int tipo; int altura; char idioma[48]; int n; } LFiltro;   // tipo 0 todos, 1 HD, 2 idioma
static LFiltro lfs[MAX_LFILTROS];
static int nLfs;
static int vis[JG_MAX_LINHAS], nVis;   // linhas visiveis com o filtro dos links
static int ordemMelhor = 1, focoOrdem;   // 1 = Melhores primeiro, 0 = Por addon

static int idFocado = -1;
static Uint32 proximaCopia, focadoDesde, agoraQ;

// --- movimento -----------------------------------------------------------------
// Cascata da abertura: comeca quando a primeira lista chega.
static Uint32 entraEm;
static int    entrou;
// Foco dos cartoes: mola 0..1 do cartao em foco e a luz que passa (revela.h).
static float  focoT;
static int    focoChave = -1;
static RevelaVarre luz;
// Destaque: os jogos que se revezam (ids), o da vez, o anterior na troca.
static int    heroIds[MAX_DESTAQUE], nHero, heroPos, heroAntId = -1;
static float  heroMs, trocaT = 1.0f;
// Painel de links: 0 fechado .. 1 aberto; fechando = a caminho de 0.
static float  painelT;
static int    fechando;
static Uint32 painelEm;
// Toque: o dedo rolou, e o foco nao puxa a rolagem ate a proxima tecla.
static int    livreY, livreX[SEC_N], livreFiltros, livreLista, livreLF;
// "VER LINKS" DA ARENA SEM PAR NOS ADDONS AINDA (TCL, perfil com ~32 addons:
// os addons levam minutos para responder). O botao levava para a aba Add-ons;
// agora o painel de links abre na hora, procurando: a cada copia (400 ms) o
// jogo da ESPN e casado de novo com os jogos dos addons que ja chegaram
// (arena_vincular_addon) e, casou, o painel vira o do jogo. Os addons
// terminaram sem par: "Nenhum link agora" e um botao para a aba Add-ons.
// WATCH TOCA O MELHOR LINK DIRETO (dono, 22/12/2026): o painel abre como
// antes e, AUTO_MS depois do primeiro link valido (outros addons e a medicao
// de velocidade chegando), o primeiro da ordem "Melhores primeiro" toca
// sozinho. Qualquer tecla no painel cancela (a pessoa vai escolher).
#define AUTO_MS 2500u
static int     autoTocar;
static Uint32  autoDesde;
// CENTRAL DA PARTIDA (arena_central.inc): o jogo da ESPN do painel, o summary
// copiado, a aba e o foco. coluna -2 = abas, 2 = conteudo da aba, -3 = botoes
// do cartao "Pronto para assistir" na coluna da esquerda.
enum { MC_LINKS = 0, MC_LANCES, MC_BOX, MC_TIMES, MC_INFO, MC_VIDEOS, MC_QUADRA, MC_N };
static int       mcTem, mcCarreg, mcAba, mcFoco, mcFiltro, mcLadoBox, mcNoChip = 1, mcFocoChip, mcFocoVid, mcFocoPronto;
static unsigned  mcVer;
static float     mcRolar;
static ArJogo    mcJogo;
static ArPartida mc;
static char      mcPedidoUrl[300], mcPedidoTit[120];
static int       mcTocVis = -1;            // a linha de vis[] que toca agora (-1 = nenhuma)
static float     mcFps;                    // quadros por segundo medidos (0 = nao se sabe)
static long long mcQuadAnt = -1;
static Uint32    mcQuadEm;
static void  mcAcharTocando(void);
static void  mcEntrar(void);
static int   mcTemAbas(void);
static float mcAbasH(void);
static int   mcAbaValida(void);
static int   mcPosAba(int aba);
static int   mcAbasVisiveis(int *v);
static void  mcAbasDesenhar(float x, float y, float w, GfxRect clip);
static void  mcConteudo(GfxRect a, GfxRect clip);
static int   mcColuna(float x, float w, float a, float dy);
static int   mcTecla(SDL_Keycode k);
static int   qdTelaCheia(void);   // arena_quadra.inc
static int   qdCompacto(void);
static float qdCabecalho(float x, float y, float w, GfxRect clip);
static int   mcDireitaLivre(void);
static void  mcCopiar(void);
static void  mcDefinir(const ArJogo *j, int aba);
static int   mcProntoVisivel(void);
static void  mcTocarVideo(int i);
static int     esperaLinks;           // 1 = painel aberto, jogo ainda sem par (jogoId -1)
static ArJogo  esperaJogo;            // o jogo da ESPN
static JgJogo  esperaCab;             // o cabecalho do painel enquanto procura
// A ENTRADA ESCOLHIDA COM O CATALOGO VAZIO (troca de perfil: ver app.c,
// esperarCatalogo): abre sozinha quando o catalogo existir.
#define ESPERA_ENTRADA_MS 45000u
static int     esperaEntrada = -1;
static Uint32  esperaEntradaAte;
// A lista de addons de quando os jogos foram lidos: aberta a tela com a lista
// ainda chegando (troca de perfil), le de novo quando ela crescer.
static unsigned versaoJogos;

static char   arPartidaId[24];   // jogosui_abrir_partida
static int    arPartidaLiga;
static Uint32 arPartidaEm;
static void arResetar(void);
static void arIrAddons(void);   // arena_ui.inc: a aba Add-ons da Arena
void jogosui_abrir(void) {
  modo = MODO_PAINEL; sair = pediuRelogio = 0;
  pedido = pedidoEntrada = pedidoLink = -1;
  nLista = nLinhas = nFiltros = nLfs = nVis = 0;
  filtroTipo = F_TODOS; filtroEsp = 0;
  fileira = R_FILTROS; focoFiltro = focoHero = 0; destaque = -1;
  for (int s = 0; s < SEC_N; s++) { focoCartao[s] = 0; idCartao[s] = -1; rolarX[s] = 0.0f; nSec[s] = 0; livreX[s] = 0; }
  rolarY = rolarLista = rolarLF = 0.0f;
  jogoId = -1; coluna = focoLF = lfiltro = focoLinha = 0;
  rolarFiltros = 0.0f;
  idFocado = -1;
  proximaCopia = focadoDesde = agoraQ = 0;
  entraEm = 0; entrou = 0;
  focoT = 0.0f; focoChave = -1; memset(&luz, 0, sizeof luz); luz.alvo = -1;
  nHero = heroPos = 0; heroAntId = -1; heroMs = 0.0f; trocaT = 1.0f;
  painelT = 0.0f; fechando = 0; painelEm = 0;
  livreY = livreFiltros = livreLista = livreLF = 0;
  esperaLinks = 0; esperaEntrada = -1;
  versaoJogos = addons_versao();
  jogos_abrir();
  arResetar();
  arena_abrir();
}
void jogosui_abrir_partida(int ligaIdx, const char *eventoId) {
  arPartidaLiga = ligaIdx; arPartidaEm = SDL_GetTicks();
  snprintf(arPartidaId, sizeof arPartidaId, "%s", eventoId ? eventoId : "");
}
void arcena_soltar(void);   // arcena.h: as fotos do Estadio
void jogosui_fechar(void) { arena_fechar(); arcena_soltar(); }
// A volta dos Ajustes abertos pela engrenagem desta aba: a aba volta como estava
// (aba, foco, rolagem), sem o recomeco de _abrir (app.c, voltarDosAjustes).
void jogosui_retomar(void) { sair = pediuRelogio = 0; arena_abrir(); }
int jogosui_quer_sair(void) { return sair; }
int jogosui_ordem_links(int *entrada, int *link, int max) {
  int n = 0;
  if (modo != MODO_JOGO || jogoId < 0) return 0;
  for (int i = 0; i < nVis && n < max; i++) {
    const JgLinha *l = &linhas[vis[i]];
    if (l->tipo != JG_LINHA_LINK) continue;
    entrada[n] = l->entrada; link[n] = l->link; n++;
  }
  return n;
}
int jogosui_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }
int jogosui_pediu_abrir(void) { int v = pedido; pedido = -1; return v; }
int jogosui_pediu_link(int *entrada, int *link) {
  if (pedidoEntrada < 0) return 0;
  *entrada = pedidoEntrada; *link = pedidoLink;
  pedidoEntrada = pedidoLink = -1;
  return 1;
}

// --- tamanhos ------------------------------------------------------------------
static int celular(void) { return layout_modo_mobile(); }
static int estreita(void) { return NV_TELA_W < 1500.0f; }
// O painel de links vira folha de largura inteira (telefone, tela estreita).
static int folha(void) { return estreita() || celular(); }
// Menor alvo de toque: 44 dp = 132 px reais no lado curto de 1080 (~360 dp).
static float toqueMin(void) { return celular() ? ANC(132.0f) : 0.0f; }
// "Animacoes reduzidas" (que o automatico liga sozinho na GPU fraca) e os
// efeitos leves/minimos do gpunivel: so esmaecer, sem luz, crescimento nem deslize.
static int reduz(void) { return anim_politica_reduzida || ajustes_animacoes_reduzidas(); }
static int poucoEfeito(void) { return reduz() || gfx_efeitos_leves() || gfx_efeitos_minimos(); }
static float xConteudo(void) {
  // Era 48 + rail - 104: o conteudo comecava 56 px ANTES do das outras telas e
  // o primeiro cartao ficava sob a rail (TV, 12/12). Agora e o x das outras.
  if (celular() || estreita()) return ajustes_rail_largura_fixa() + 48.0f;
  return ajustes_conteudo_x();
}
static float xFim(void) { return NV_TELA_W - (celular() || estreita() ? 48.0f : NV_CONTENT_PAD); }
static float cartaoW(void) {
  // Na tela estreita o cartao deixa ver um pedaco do proximo (a fileira rola).
  float w = (xFim() - xConteudo()) * 0.78f;
  return w < CARD_W ? (w < 300.0f ? 300.0f : w) : CARD_W;
}
static float alturaCartao(int s) { return s == SEC_VIVO ? CARD_VIVO_H : CARD_H; }
static float camadaQ = 1.0f;   // inside a larger layer (the Shots tab on touch): how much larger
static float chipH(void) { float t = toqueMin() * 0.66f / camadaQ; return t > CHIP_H ? t : CHIP_H; }
static float botaoH(void) { float t = toqueMin() * 0.75f; return t > BOTAO_H_PRIMARIO ? t : BOTAO_H_PRIMARIO; }
// O destaque logo abaixo dos filtros (que crescem no celular).
static float destY(void) { return TOPO + chipH() + 28.0f; }
// Na central (abas) a linha do link e a do mockup: 66 em vez de 84.
static float linhaH(void) { float t = toqueMin(), b = mcTemAbas() ? 66.0f : LINHA_H; return t > b ? t : b; }
// A ilha no alto a direita no ultimo quadro, em px desta camada: o relogio, um
// aviso ou o que toca em segundo plano (que aparece mesmo com o relogio
// desligado e e bem mais larga). O modal/painel crescido (alto) nao conta: ele
// cobre a tela enquanto esta aberto.
static int ilhaNoAlto(GfxRect *r) {
  return ilha_pilula_camada(r);
}
// O canto esquerdo do relogio/ilha no alto a direita (cresce com o medidor de
// desempenho, avisos e o que toca), para o cabecalho nunca passar por baixo.
static float xRelogio(void) {
  float y0 = NV_CHROME_TOP, y1 = NV_CHROME_TOP + NV_CHROME_H + 24.0f;
  float lim = ilha_limite_dir(y0, y1, 28.0f, xFim());
  if (lim < xFim()) return lim;
  if (!ajustes_relogio_ligado()) return xFim();
  // Fallback antes do primeiro quadro da ilha: margem larga para nunca encostar no relogio.
  { float x = NV_TELA_W - (NV_ILHA_MARGEM_D * gfx_escala_ui_base() + ilha_relogio_largura()) - 42.0f;
    return x < xFim() ? x : xFim(); }
}

// --- dados ---------------------------------------------------------------------
static int diaLocal(time_t t, int depois) {
  time_t agora = time(NULL) + (time_t)depois * 86400;
  struct tm l, h;
  localtime_r(&t, &l);
  localtime_r(&agora, &h);
  return l.tm_yday == h.tm_yday && l.tm_year == h.tm_year;
}
static int passa(const JgJogo *j, int tipo, int esp) {
  switch (tipo) {
    case F_VIVO:    return j->estado == JG_AO_VIVO;
    case F_HOJE:    return j->estado == JG_AO_VIVO || (j->inicio && diaLocal(j->inicio, 0));
    case F_AMANHA:  return j->estado != JG_AO_VIVO && j->inicio && diaLocal(j->inicio, 1);
    case F_ESPORTE: return j->esporte == esp;
    default:        return 1;
  }
}
static int jogoIndice(int id) {
  for (int i = 0; i < nLista; i++) if (lista[i].id == id) return i;
  return -1;
}

// Filtros que tem jogo (Todos sempre), as fileiras e o destaque do filtro.
static void montarPainel(void) {
  int n, atual = nHero ? heroIds[heroPos < nHero ? heroPos : 0] : -1;
  nFiltros = 0;
  for (int t = F_TODOS; t <= F_AMANHA; t++) {
    n = 0;
    for (int i = 0; i < nLista; i++) n += passa(&lista[i], t, 0);
    if (n || t == F_TODOS) filtros[nFiltros++] = (Filtro){ t, 0, n };
  }
  for (int e = 1; e < JG_ESP_N; e++) {
    n = 0;
    for (int i = 0; i < nLista; i++) n += lista[i].esporte == e;
    if (n) filtros[nFiltros++] = (Filtro){ F_ESPORTE, e, n };
  }
  // O filtro escolhido sumiu (os jogos dele acabaram): volta a Todos.
  { int ainda = 0;
    for (int f = 0; f < nFiltros; f++)
      if (filtros[f].tipo == filtroTipo && (filtroTipo != F_ESPORTE || filtros[f].esporte == filtroEsp)) ainda = 1;
    if (!ainda) { filtroTipo = F_TODOS; filtroEsp = 0; } }
  if (focoFiltro >= nFiltros) focoFiltro = nFiltros - 1;
  for (int s = 0; s < SEC_N; s++) nSec[s] = 0;
  { int primeiro = -1;
    for (int i = 0; i < nLista; i++) {
      const JgJogo *j = &lista[i];
      int s = j->estado == JG_AO_VIVO ? SEC_VIVO : j->estado == JG_AGENDADO ? SEC_DEPOIS : SEC_OUTROS;
      if (!passa(j, filtroTipo, filtroEsp)) continue;
      if (primeiro < 0) primeiro = i;   // a lista ja vem com ao vivo, depois por hora
      if (nSec[s] < MAX_CARTOES) sec[s][nSec[s]++] = i;
    }
    // O destaque: os 3 primeiros ao vivo se revezam; sem dois ao vivo, o
    // primeiro do filtro fica parado, como antes.
    nHero = 0;
    if (nSec[SEC_VIVO] >= 2)
      for (int k = 0; k < nSec[SEC_VIVO] && nHero < MAX_DESTAQUE; k++) heroIds[nHero++] = lista[sec[SEC_VIVO][k]].id;
    else if (primeiro >= 0) heroIds[nHero++] = lista[primeiro].id;
    // O jogo da vez continua o da vez quando a lista reordena.
    heroPos = 0;
    for (int k = 0; k < nHero; k++) if (heroIds[k] == atual) heroPos = k;
    destaque = nHero ? jogoIndice(heroIds[heroPos]) : -1; }
  // O foco segue o MESMO jogo quando a lista reordena.
  for (int s = 0; s < SEC_N; s++) {
    if (idCartao[s] >= 0)
      for (int k = 0; k < nSec[s]; k++) if (lista[sec[s][k]].id == idCartao[s]) { focoCartao[s] = k; break; }
    if (focoCartao[s] >= nSec[s]) focoCartao[s] = nSec[s] ? nSec[s] - 1 : 0;
    idCartao[s] = nSec[s] ? lista[sec[s][focoCartao[s]]].id : -1;
  }
}
// As fileiras que existem agora, na ordem da tela.
static int fileiras(int *out) {
  int n = 0;
  out[n++] = R_FILTROS;
  if (destaque >= 0) out[n++] = R_DESTAQUE;
  for (int s = 0; s < SEC_N; s++) if (nSec[s]) out[n++] = R_SEC + s;
  return n;
}
static void fileiraValida(void) {
  int f[2 + SEC_N], n = fileiras(f), ok = 0;
  for (int i = 0; i < n; i++) ok |= f[i] == fileira;
  if (!ok) fileira = n > 1 ? f[1] : R_FILTROS;
}

// Filtros dos links: Todos, 1080p+ (quando ha dos dois), e os idiomas
// declarados quando ha mais de um.
static void montarFiltrosLinks(void) {
  int nl = 0, hd = 0;
  LFiltro antes = lfiltro < nLfs ? lfs[lfiltro] : (LFiltro){ 0, 0, "", 0 };
  nLfs = 0;
  for (int i = 0; i < nLinhas; i++)
    if (linhas[i].tipo == JG_LINHA_LINK) { nl++; hd += linhas[i].altura >= 1080; }
  lfs[nLfs++] = (LFiltro){ 0, 0, "", nl };
  if (hd && hd < nl) lfs[nLfs++] = (LFiltro){ 1, 1080, "", hd };
  { int idiomasDiferentes = 0;
    for (int i = 0; i < nLinhas && nLfs < MAX_LFILTROS; i++) {
      const JgLinha *l = &linhas[i];
      int k, ja = 0;
      if (l->tipo != JG_LINHA_LINK || !l->idioma[0]) continue;
      for (k = 0; k < nLfs; k++) if (lfs[k].tipo == 2 && !strcmp(lfs[k].idioma, l->idioma)) { lfs[k].n++; ja = 1; }
      if (ja) continue;
      lfs[nLfs] = (LFiltro){ 2, 0, "", 1 };
      snprintf(lfs[nLfs].idioma, sizeof lfs[nLfs].idioma, "%s", l->idioma);
      nLfs++; idiomasDiferentes++;
    }
    // Um idioma so, em todos os links: filtrar por ele nao muda nada.
    if (idiomasDiferentes == 1) for (int k = 0; k < nLfs; k++) if (lfs[k].tipo == 2 && lfs[k].n == nl) { lfs[k] = lfs[--nLfs]; break; } }
  lfiltro = 0;
  for (int k = 0; k < nLfs; k++)
    if (lfs[k].tipo == antes.tipo && !strcmp(lfs[k].idioma, antes.idioma)) lfiltro = k;
  if (focoLF >= nLfs) focoLF = nLfs - 1;
}
static int linhaPassa(const JgLinha *l) {
  const LFiltro *f = &lfs[lfiltro < nLfs ? lfiltro : 0];
  if (f->tipo == 0) return 1;
  if (l->tipo != JG_LINHA_LINK) return 0;
  if (f->tipo == 1) return l->altura >= f->altura;
  return !strcmp(l->idioma, f->idioma);
}

static int qualidadeLinkScore(const JgLinha *a, char *d, size_t n) {
  if (d && n) d[0] = 0;
  if (!a || a->tipo != JG_LINHA_LINK) return 0;
  if (a->altura >= 2160) { if (d && n) snprintf(d, n, "4K"); return 5; }
  if (a->altura >= 1080) { if (d && n) snprintf(d, n, "%dp", a->altura); return 4; }
  if (a->altura >= 720)  { if (d && n) snprintf(d, n, "%dp", a->altura); return 3; }
  if (a->altura > 0)     { if (d && n) snprintf(d, n, "SD"); return 1; }
  {
    char tx[380];
    snprintf(tx, sizeof tx, "%s %s", a->rotulo, a->detalhe);
    if (strstr(tx, "4K") || strstr(tx, "4k") || strstr(tx, "2160") || strstr(tx, "UHD")) { if (d && n) snprintf(d, n, "4K"); return 5; }
    if (strstr(tx, "1080") || strstr(tx, "FHD")) { if (d && n) snprintf(d, n, "1080p"); return 4; }
    if (strstr(tx, "720")) { if (d && n) snprintf(d, n, "720p"); return 3; }
    if (strstr(tx, "HD") || strstr(tx, "hd")) { if (d && n) snprintf(d, n, "HD"); return 2; }
    if (strstr(tx, "SD") || strstr(tx, "480") || strstr(tx, "360")) { if (d && n) snprintf(d, n, "SD"); return 1; }
  }
  return 0;
}
static int velLinkScore(const JgLinha *a) {
  if (!a || a->tipo != JG_LINHA_LINK) return 0;
  if (a->velMs > 0 && a->velMs < 400) return 3;   // Fast
  if (a->velMs >= 400 && a->velMs < 1000) return 2; // Good
  if (a->velMs == 0 || a->velMs == -2 || a->velMs == -3) return 1;  // Checking / nao medido (resolve, debrid)
  return 0;                                       // Slow
}
// RESOLUCAO PRINCIPAL DESTA TV NA ORDEM "Melhores primeiro" (21/12/2026). O
// Globe (saida 720p, CPU fraca) engasgava nos links 1080p da Arena e a
// escolha de resolucao so valia para o guia. Com um alvo, os links nele vem
// primeiro, depois os menores (o maior antes), os que nao dizem a altura, e
// por fim os maiores (o menor antes) — continuam na lista, e o pulo
// automatico chega neles. Automatica numa tela sem 4K vale como 1080p: o 4K
// vai para depois do 1080p. Automatica numa tela 4K: o maior primeiro, como
// sempre foi. `alvoOrdem` e lido uma vez por ordenacao (copiar).
static int alvoOrdem;
static int alvoResLinks(void) {
  int alvo = nv_res_opcao_altura(ajustes_livetv_resolucao());
  if (!alvo && !ajustes_tela_4k()) alvo = 1080;
  return alvo;
}
static int posResolucao(int q, int alvo) {
  int h = q >= 5 ? 2160 : q == 4 ? 1080 : q >= 2 ? 720 : q == 1 ? 480 : 0;
  if (!alvo) return q * 1000;
  if (!h) return 500;
  if (h <= alvo) return 1000 + h + q;   // + q: "720p" antes de "HD" (mesma altura)
  return 400 - h / 10;
}
static int cmpMelhorLink(const void *pa, const void *pb) {
  int ia = *(const int *)pa, ib = *(const int *)pb;
  const JgLinha *a = &linhas[ia], *b = &linhas[ib];
  int ta = (a->tipo == JG_LINHA_LINK) ? 1 : 0, tb = (b->tipo == JG_LINHA_LINK) ? 1 : 0;
  if (ta != tb) return tb - ta;
  if (a->falhou != b->falhou) return a->falhou - b->falhou;
  {
    int qa = posResolucao(qualidadeLinkScore(a, NULL, 0), alvoOrdem);
    int qb = posResolucao(qualidadeLinkScore(b, NULL, 0), alvoOrdem);
    if (qa != qb) return qb - qa;
  }
  {
    int va = velLinkScore(a), vb = velLinkScore(b);
    if (va != vb) return vb - va;
  }
  return ia - ib;
}
static void ptOrdem(int qual, int b) {
  (void)b;
  focoOrdem = qual ? 0 : 1;
  ordemMelhor = qual ? 1 : 0;
  focoLinha = 0; rolarLista = 0.0f; proximaCopia = 0;
}

static void escolher(int i);
static void copiar(Uint32 agora) {
  int focado, antes = idFocado, pede;
  // A lista de addons cresceu depois da leitura (perfil carregando): le de
  // novo. Nunca com o painel de um jogo aberto (os ids mudariam debaixo dele).
  if (addons_versao() != versaoJogos && !(modo == MODO_JOGO && jogoId >= 0)) {
    int lidos = 0, total = 0;
    if (jogos_andamento(&lidos, &total) && addons_n() > total) jogos_abrir();
    versaoJogos = addons_versao();
  }
  nLista = jogos_lista(lista, JG_MAX_JOGOS);
  // "Ver links" esperando o par: casou, o painel vira o do jogo.
  if (modo == MODO_JOGO && esperaLinks && jogoId < 0 && !fechando) {
    int ai = arena_vincular_addon(&esperaJogo, lista, nLista);
    if (ai >= 0) {
      esperaLinks = 0;
      jogoId = lista[ai].id;
      coluna = 1; focoLinha = 0; rolarLista = 0.0f;
      jogos_links_pedir(jogoId);
      jogos_links_sondar_zerar();
      printf("[arena] links: %s vs %s casado com o jogo %d dos addons\n", esperaJogo.casa, esperaJogo.fora, jogoId);
      fflush(stdout);
    }
  }
  montarPainel();
  if (nLista && !entrou) { entrou = 1; entraEm = reduz() ? 0u : (agora ? agora : 1u); }
  if (modo == MODO_PAINEL) fileiraValida();
  // O jogo cujos links importam agora: o aberto, o cartao em foco, ou o destaque.
  if (modo == MODO_JOGO) focado = jogoId;
  else if (fileira >= R_SEC && nSec[fileira - R_SEC]) focado = idCartao[fileira - R_SEC];
  else focado = destaque >= 0 ? lista[destaque].id : -1;
  idFocado = focado;
  if (idFocado != antes) focadoDesde = agora ? agora : 1;
  // O destaque que se reveza so pede links com o foco nele: senao cada troca
  // (5,5 s) soltaria os links do anterior e pediria todos de novo.
  pede = modo == MODO_JOGO || fileira >= R_SEC || fileira == R_DESTAQUE || nHero <= 1;
  if (idFocado >= 0 && pede && (modo == MODO_JOGO || agora - focadoDesde >= LINKS_ESPERA_MS)) jogos_links_pedir(idFocado);
  { int fe = -1, fl = -1, alvo = modo == MODO_JOGO ? jogoId : destaque >= 0 ? lista[destaque].id : -1;
    if (modo == MODO_JOGO && focoLinha < nVis) { fe = linhas[vis[focoLinha]].entrada; fl = linhas[vis[focoLinha]].link; }
    nLinhas = alvo >= 0 ? jogos_linhas(alvo, linhas, JG_MAX_LINHAS) : 0;
    if (modo != MODO_JOGO) return;
    mcCopiar();
    // A medicao de velocidade (HEAD nos links) so serve para "Melhores
    // primeiro": em "Por addon" nada e pedido aos servidores dos addons.
    if (ordemMelhor) jogos_links_sondar(jogoId);
    montarFiltrosLinks();
    nVis = 0;
    for (int i = 0; i < nLinhas; i++) if (linhaPassa(&linhas[i])) vis[nVis++] = i;
    if (ordemMelhor && nVis > 1) { alvoOrdem = alvoResLinks(); qsort(vis, (size_t)nVis, sizeof vis[0], cmpMelhorLink); }
    // "OUTROS CANAIS": link de outro esporte ou de evento encerrado vai para o
    // fim, na ordem que ja tinha (melhores primeiro ou por addon), num grupo so.
    { int t[JG_MAX_LINHAS], k = 0;
      for (int i = 0; i < nVis; i++) if (!linhas[vis[i]].outro) t[k++] = vis[i];
      for (int i = 0; i < nVis; i++) if (linhas[vis[i]].outro) t[k++] = vis[i];
      if (k == nVis) memcpy(vis, t, sizeof vis[0] * (size_t)nVis); }
    // O foco segue a MESMA linha quando chegam links de outro addon acima dela;
    // a entrada que estava "buscando" e virou links fica no primeiro deles.
    // So quando a pessoa ja desceu na lista: no topo (foco 0) o melhor link que
    // chega fica no topo e a lista nao rola sozinha (TCL, 22/12/2026: abria no 17).
    if (fe >= 0 && focoLinha > 0) {
      int achou = -1;
      for (int i = 0; i < nVis && achou < 0; i++) if (linhas[vis[i]].entrada == fe && linhas[vis[i]].link == fl) achou = i;
      for (int i = 0; i < nVis && achou < 0; i++) if (linhas[vis[i]].entrada == fe) achou = i;
      if (achou >= 0) focoLinha = achou;
    }
    if (focoLinha >= nVis) focoLinha = nVis ? nVis - 1 : 0;
    mcAcharTocando();
    if (autoTocar) {
      int best = -1, busca = 0;
      Uint32 t = SDL_GetTicks();
      for (int i = 0; i < nLinhas; i++) busca |= linhas[i].tipo == JG_LINHA_BUSCANDO;
      for (int i = 0; i < nVis && best < 0; i++)
        if (linhas[vis[i]].tipo == JG_LINHA_LINK && !linhas[vis[i]].outro) best = i;
      if (best >= 0) {
        if (!autoDesde) autoDesde = t ? t : 1u;
        if (t - autoDesde >= AUTO_MS || (!busca && !esperaLinks && jogos_andamento(NULL, NULL))) {
          autoTocar = 0; autoDesde = 0;
          focoLinha = best; coluna = 1;
          printf("[arena] Assistir: toca o melhor link (%d de %d)\n", best + 1, nVis);
          fflush(stdout);
          escolher(vis[best]);
        }
      } else if (!esperaLinks && !busca && jogos_andamento(NULL, NULL)) autoTocar = 0;   // nada para tocar: fica a lista
    }
    // Sem filtros desenhados (um so, "Todos"), o foco fica na lista. O foco nas
    // pilulas de ordem ("Melhores primeiro | Por addon", coluna -1) fica onde
    // esta: esta copia roda a cada 400 ms e nao pode puxa-lo de volta.
    if (coluna >= 0) {
      if (!nVis) coluna = 0;
      else if (nLfs <= 1) coluna = 1;
    } }
}

// OK numa linha: link toca; entrada (sem link ou ainda buscando) abre a pagina
// do evento, como antes.
static void escolher(int i) {
  if (i < 0 || i >= nLinhas) return;
  if (linhas[i].tipo == JG_LINHA_LINK) { pedidoEntrada = linhas[i].entrada; pedidoLink = linhas[i].link; }
  else {
    pedido = jogos_item_da_entrada(linhas[i].entrada);
    esperaEntrada = -1;
    // Catalogo vazio (perfil carregando): a pagina do evento abre quando ele existir.
    if (pedido < 0 && cat_n() < 1) {
      esperaEntrada = linhas[i].entrada;
      esperaEntradaAte = SDL_GetTicks() + ESPERA_ENTRADA_MS;
    }
  }
}
static void abrirJogo(int id) {
  if (id < 0) return;
  esperaLinks = 0;
  mcDefinir(NULL, MC_LINKS);
  modo = MODO_JOGO; jogoId = id; fechando = 0;
  coluna = 1; focoLF = lfiltro = focoLinha = 0; nLfs = nVis = 0;
  rolarLista = rolarLF = 0.0f; livreLista = livreLF = 0;
  if (painelT <= 0.01f) painelEm = reduz() ? 0u : (agoraQ ? agoraQ : 1u);
  jogos_links_pedir(id);
  jogos_links_sondar_zerar();
  proximaCopia = 0;
}
// O painel de links aberto PROCURANDO o jogo da ESPN `j` nos addons (ver
// esperaLinks). Mesma abertura de abrirJogo, sem jogo ainda.
static void abrirJogoEspera(const ArJogo *j) {
  if (!j) return;
  esperaJogo = *j;
  memset(&esperaCab, 0, sizeof esperaCab);
  esperaCab.id = -1; esperaCab.nLinks = -1;
  snprintf(esperaCab.titulo, sizeof esperaCab.titulo, "%s vs %s", j->casa, j->fora);
  snprintf(esperaCab.liga, sizeof esperaCab.liga, "%s", j->liga);
  esperaCab.esporte = j->esporte;
  esperaCab.inicio = j->inicio;
  esperaCab.estado = j->estado == AR_ST_VIVO ? JG_AO_VIVO : j->inicio ? JG_AGENDADO : JG_SEM_HORA;
  if (j->estado == AR_ST_VIVO && j->relogio[0]) {
    esperaCab.status = JG_ST_VIVO;
    snprintf(esperaCab.statusTxt, sizeof esperaCab.statusTxt, "%s", j->relogio);
  }
  esperaLinks = 1;
  mcDefinir(j, MC_LINKS);
  modo = MODO_JOGO; jogoId = -1; fechando = 0;
  coluna = 1; focoLF = lfiltro = focoLinha = 0; nLfs = nVis = nLinhas = 0;
  rolarLista = rolarLF = 0.0f; livreLista = livreLF = 0;
  if (painelT <= 0.01f) painelEm = reduz() ? 0u : (agoraQ ? agoraQ : 1u);
  proximaCopia = 0;
}
static void voltarAoPainel(void) {
  esperaLinks = 0; autoTocar = 0; autoDesde = 0;
  modo = MODO_PAINEL; jogoId = -1; coluna = 0; fechando = 0;
  painelT = 0.0f;
  proximaCopia = 0;
}
static void fecharPainel(void) {
  if (reduz()) { voltarAoPainel(); return; }
  fechando = 1;
}
// "Assistir o melhor link": o primeiro link da lista (os addons da pessoa
// primeiro); sem link lido ainda, abre a lista, que mostra a busca.
static void assistirMelhor(void) {
  // Os de "Outros canais" (outro esporte, encerrado) so sem nenhum outro.
  for (int passo = 0; passo < 2; passo++)
    for (int i = 0; i < nLinhas; i++)
      if (linhas[i].tipo == JG_LINHA_LINK && linhas[i].outro == passo) { escolher(i); return; }
  if (destaque >= 0) abrirJogo(lista[destaque].id);
}

// --- teclas ------------------------------------------------------------------
static void focarCartao(int s, int k) {
  if (s < 0 || s >= SEC_N || k < 0 || k >= nSec[s]) return;
  fileira = R_SEC + s; focoCartao[s] = k; idCartao[s] = lista[sec[s][k]].id; proximaCopia = 0;
}
static void teclaPainel(SDL_Keycode k) {
  int f[2 + SEC_N], n = fileiras(f), pos = 0;
  for (int i = 0; i < n; i++) if (f[i] == fileira) pos = i;
  switch (k) {
    case SDLK_UP:
      if (pos > 0) { fileira = f[pos - 1]; proximaCopia = 0; } else pediuRelogio = 1;
      break;
    case SDLK_DOWN:
      if (pos + 1 < n) { fileira = f[pos + 1]; proximaCopia = 0; }
      break;
    case SDLK_LEFT:
      if (fileira == R_FILTROS) { if (focoFiltro > 0) focoFiltro--; else sair = 1; }
      else if (fileira == R_DESTAQUE) { if (focoHero > 0) focoHero--; else sair = 1; }
      else if (fileira >= R_SEC) {
        int s = fileira - R_SEC;
        if (focoCartao[s] > 0) focarCartao(s, focoCartao[s] - 1);
        else sair = 1;
      } else sair = 1;
      break;
    case SDLK_RIGHT:
      if (fileira == R_FILTROS) { if (focoFiltro + 1 < nFiltros) focoFiltro++; }
      else if (fileira == R_DESTAQUE) { if (focoHero < 1) focoHero++; }
      else if (fileira >= R_SEC) {
        int s = fileira - R_SEC;
        if (focoCartao[s] + 1 < nSec[s]) focarCartao(s, focoCartao[s] + 1);
      }
      break;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (fileira == R_FILTROS && focoFiltro < nFiltros) {
        filtroTipo = filtros[focoFiltro].tipo; filtroEsp = filtros[focoFiltro].esporte;
        for (int s = 0; s < SEC_N; s++) { focoCartao[s] = 0; idCartao[s] = -1; rolarX[s] = 0.0f; }
        nHero = 0; heroMs = 0.0f; trocaT = 1.0f; heroAntId = -1;
        proximaCopia = 0;
      } else if (fileira == R_DESTAQUE && destaque >= 0) {
        if (focoHero == 0) assistirMelhor(); else abrirJogo(lista[destaque].id);
      } else if (fileira >= R_SEC && nSec[fileira - R_SEC]) abrirJogo(idCartao[fileira - R_SEC]);
      break;
    case SDLK_AC_BACK: case SDLK_ESCAPE: case SDLK_BACKSPACE:
      // Voltar fora dos filtros sobe para eles antes de sair, como a Home.
      if (fileira != R_FILTROS) { fileira = R_FILTROS; proximaCopia = 0; } else sair = 1;
      break;
    default: break;
  }
}
// O painel sem link nenhum e com os addons ja lidos: "Nenhum link agora" e o
// botao para a aba Add-ons (o unico foco da lista vazia).
static int semLinksBotao(void) {
  int busca = 0;
  if (modo != MODO_JOGO || nVis) return 0;
  for (int i = 0; i < nLinhas; i++) busca |= linhas[i].tipo == JG_LINHA_BUSCANDO;
  return !busca && jogos_andamento(NULL, NULL);
}
static void ptPronto(int a, int b);
static void mcTrocarAba(int aba) { mcAba = aba; mcRolar = 0.0f; mcFoco = 0; mcNoChip = 1; mcFocoChip = 0; mcFocoVid = 0; }
// CENTRAL DA PARTIDA: as colunas novas antes das dos links. -3 = botoes do
// cartao "Pronto para assistir" (esquerda), -2 = abas, 2 = conteudo da aba.
// ESQUERDA continua "voltar" na lista e no conteudo (dono); o cartao da
// esquerda se alcanca pela ESQUERDA na primeira aba.
static int teclaCentral(SDL_Keycode k) {
  int voltar = k == SDLK_AC_BACK || k == SDLK_ESCAPE || k == SDLK_BACKSPACE;
  if (coluna == -3) {
    if (voltar) fecharPainel();
    else if (k == SDLK_LEFT) { if (mcFocoPronto > 0) mcFocoPronto--; else fecharPainel(); }
    else if (k == SDLK_RIGHT) { if (mcFocoPronto < 1) mcFocoPronto++; else coluna = mcTemAbas() ? -2 : 1; }
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) ptPronto(mcFocoPronto, 0);
    return 1;
  }
  if (coluna == -2) {
    int v[MC_N], n = mcAbasVisiveis(v), p = mcPosAba(mcAbaValida());
    if (voltar) fecharPainel();
    else if (k == SDLK_LEFT) {
      if (p > 0) mcTrocarAba(v[p - 1]);
      else if (mcProntoVisivel()) { coluna = -3; mcFocoPronto = 0; }
      else fecharPainel();
    } else if (k == SDLK_RIGHT) { if (p + 1 < n) mcTrocarAba(v[p + 1]); }
    else if (k == SDLK_DOWN || k == SDLK_RETURN || k == SDLK_KP_ENTER) {
      if (mcAbaValida() == MC_LINKS) coluna = -1;   // "Melhores primeiro | Por addon", como antes
      else mcEntrar();
    }
    return 1;
  }
  if (coluna == 2) {
    if (mcAbaValida() == MC_LINKS) { coluna = 1; return 0; }   // a aba sumiu: volta a lista
    if (voltar) { fecharPainel(); return 1; }
    if (mcTecla(k)) return 1;
    if (k == SDLK_UP) coluna = -2;
    else if (k == SDLK_LEFT) fecharPainel();
    return 1;
  }
  return 0;
}
static void teclaJogo(SDL_Keycode k) {
  if (teclaCentral(k)) return;
  switch (k) {
    // CENTRAL (abas): a ordem e os filtros dividem UMA fileira (mockup):
    // Cima sai dela para as abas, Baixo para a lista, Esquerda/Direita anda nela.
    case SDLK_UP:
      if (coluna == 1) { if (focoLinha > 0) focoLinha--; else coluna = mcTemAbas() ? -1 : (nLfs > 1 ? 0 : -1); }
      else if (coluna == 0) coluna = mcTemAbas() ? -2 : -1;
      else if (coluna == -1 && mcTemAbas()) coluna = -2;
      break;
    case SDLK_DOWN:
      if ((coluna == -1 || coluna == 0) && mcTemAbas()) coluna = nVis ? 1 : (semLinksBotao() ? 0 : coluna);
      else if (coluna == -1) coluna = nLfs > 1 ? 0 : (nVis ? 1 : (semLinksBotao() ? 0 : -1));
      else if (coluna == 0) { if (nVis) coluna = 1; }
      else if (focoLinha + 1 < nVis) focoLinha++;
      break;
    // Pagina inteira (teclado; CH+/CH- do controle nao chegam aqui como pagina).
    case SDLK_PAGEUP: case SDLK_PAGEDOWN:
      if (coluna == 1 && nVis) {
        int f = focoLinha + (k == SDLK_PAGEDOWN ? 6 : -6);
        focoLinha = f < 0 ? 0 : f >= nVis ? nVis - 1 : f;
      }
      break;
    case SDLK_LEFT:
      if (coluna == -1 && focoOrdem > 0) focoOrdem--;
      else if (coluna == 0 && focoLF > 0) focoLF--;
      else if (coluna == 0 && mcTemAbas()) { coluna = -1; focoOrdem = 1; }
      else fecharPainel();
      break;
    case SDLK_RIGHT:
      if (coluna == -1 && focoOrdem < 1) focoOrdem++;
      else if (coluna == -1 && mcTemAbas() && nLfs > 1) { coluna = 0; focoLF = 0; }
      else if (coluna == 0 && focoLF + 1 < nLfs) focoLF++;
      break;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (coluna >= 0 && !nVis && semLinksBotao()) arIrAddons();
      else if (coluna == -1) {
        ordemMelhor = focoOrdem == 0 ? 1 : 0; focoLinha = 0; rolarLista = 0.0f; proximaCopia = 0;
      } else if (coluna == 0) {
        if (focoLF < nLfs) { lfiltro = focoLF; focoLinha = 0; rolarLista = 0.0f; proximaCopia = 0; }
      } else if (focoLinha < nVis) escolher(vis[focoLinha]);
      break;
    case SDLK_AC_BACK: case SDLK_ESCAPE: case SDLK_BACKSPACE:
      fecharPainel();
      break;
    default: break;
  }
}
// MULTIVIEW (nosso, pre-2.1; multivisao.h): SEGURAR OK num link o acrescenta
// ao multiview; o toque curto toca o link como antes (agora no KEYUP, o
// protocolo de ctxlista.h).
static CtxHold mvHold;
static int mvLinkFocado(void) {
  return modo == MODO_JOGO && !fechando && coluna == 1 && focoLinha >= 0 && focoLinha < nVis &&
         linhas[vis[focoLinha]].tipo == JG_LINHA_LINK;
}
static void mvPedirLinkFocado(void) {
  const JgLinha *l;
  const char *tit = "";
  if (!mvLinkFocado()) return;
  autoTocar = 0; autoDesde = 0;   // o "Assistir" automatico nao toca por tras do multiview
  l = &linhas[vis[focoLinha]];
  for (int i = 0; i < nLista; i++) if (lista[i].id == jogoId) { tit = lista[i].titulo; break; }
  mv_pedir_link(l->entrada, l->link, tit[0] ? tit : l->rotulo);
}
static void evento_(const SDL_Event *e) {
  pediuRelogio = 0;
  if (mv_disponivel() && modo == MODO_JOGO) {
    switch (ctxhold_evento(&mvHold, e, mvLinkFocado())) {
      case CTXH_CONSUMIDO: return;
      case CTXH_TOQUE:
        autoTocar = 0; autoDesde = 0;
        if (mvLinkFocado()) escolher(vis[focoLinha]);
        return;
      case CTXH_LONGO: mvPedirLinkFocado(); return;   // dedo segurado
      default: break;
    }
  }
  if (e->type != SDL_KEYDOWN) return;
  // Uma tecla devolve a rolagem ao foco (o dedo tinha rolado livre).
  livreY = livreFiltros = livreLista = livreLF = 0;
  for (int s = 0; s < SEC_N; s++) livreX[s] = 0;
  // Tecla com o painel saindo: ele sai de vez e a tecla vale para o hub.
  if (modo == MODO_JOGO && fechando) voltarAoPainel();
  if (modo == MODO_JOGO) { autoTocar = 0; autoDesde = 0; teclaJogo(e->key.keysym.sym); }
  else teclaPainel(e->key.keysym.sym);
}

// --- geometria -----------------------------------------------------------------
// O destaque, nas duas formas: lado a lado (TV) e empilhado (estreita).
typedef struct {
  GfxRect r, caixa;        // a ilha; a caixa dos melhores links (w 0 = nao cabe)
  int empilhado, botoesEmPe;
  float tx, tw;            // a coluna do texto
  float yChip, yTimes, crest, yMeta;
  GfxRect b0, b1;          // "Assistir o melhor link" e "Ver N links"
} HeroL;

static void rotulosHero(const JgJogo *j, char *b0, size_t n0, char *b1, size_t n1) {
  snprintf(b0, n0, "%s", i18n("Assistir o melhor link"));
  if (j && j->nLinks > 0) snprintf(b1, n1, i18n("Ver %d links"), j->nLinks);
  else snprintf(b1, n1, "%s", i18n("Ver links"));
}
static HeroL heroLayout(void) {
  HeroL L;
  const JgJogo *j = destaque >= 0 ? &lista[destaque] : NULL;
  char r0[96], r1[96];
  float x0 = xConteudo(), w = xFim() - x0, boxW = w * 0.40f, bh = botaoH(), w0, w1, y;
  memset(&L, 0, sizeof L);
  if (boxW > 600.0f) boxW = 600.0f;
  L.r = (GfxRect){ x0, destY(), w, DEST_H_TV };
  L.empilhado = estreita() || w - boxW - 120.0f < 600.0f;
  L.crest = L.empilhado ? 52.0f : 60.0f;
  L.tx = x0 + 44.0f;
  L.tw = L.empilhado ? w - 88.0f : w - boxW - 44.0f - 36.0f - 40.0f;
  L.yChip = destY() + 40.0f;
  L.yTimes = L.yChip + 36.0f + 22.0f;
  L.yMeta = L.yTimes + 2.0f * L.crest + 12.0f + 18.0f;
  rotulosHero(j, r0, sizeof r0, r1, sizeof r1);
  w0 = botao_largura(r0, "play", 1); w1 = botao_largura(r1, "fontes", 0);
  if (w0 > L.tw) w0 = L.tw;
  if (w1 > L.tw) w1 = L.tw;
  y = L.yMeta + 30.0f + 28.0f;   // a meta inteira acima dos botoes, sempre
  L.botoesEmPe = w0 + BOTAO_GAP + w1 > L.tw;
  L.b0 = (GfxRect){ L.tx, y, w0, bh };
  L.b1 = L.botoesEmPe ? (GfxRect){ L.tx, y + bh + 14.0f, w1, bh } : (GfxRect){ L.tx + w0 + BOTAO_GAP, y, w1, bh };
  y = L.b1.y + bh;
  if (!L.empilhado) {
    float h = y + 40.0f - destY();
    L.r.h = h > DEST_H_TV ? h : DEST_H_TV;
    L.caixa = (GfxRect){ L.r.x + L.r.w - 36.0f - boxW, L.r.y + 36.0f, boxW, L.r.h - 72.0f };
  } else {
    // Os melhores links embaixo, so quando a tela e alta (retrato); senao
    // ficam atras do "Ver N links".
    if (NV_TELA_H >= 1400.0f) {
      L.caixa = (GfxRect){ L.tx - 16.0f, y + 32.0f, w - 56.0f, 330.0f };
      y = L.caixa.y + L.caixa.h;
    }
    L.r.h = y + 36.0f - destY();
  }
  return L;
}
// A altura do destaque, uma conta por quadro (yFileira pergunta muitas vezes).
static float alturaHero(void) {
  static float h;
  static Uint32 quadro;
  static int qual = -2, links = -2;
  static float w, alt, esc;
  if (destaque < 0) return 0.0f;
  if (quadro != agoraQ || qual != destaque || links != lista[destaque].nLinks || w != NV_TELA_W || alt != NV_TELA_H ||
      esc != chipH()) {
    h = heroLayout().r.h;
    quadro = agoraQ; qual = destaque; links = lista[destaque].nLinks; w = NV_TELA_W; alt = NV_TELA_H; esc = chipH();
  }
  return h;
}
// O y (sem rolagem) de cada fileira do painel.
static float yFileira(int r) {
  float y = destY();
  if (r == R_FILTROS) return TOPO;
  if (destaque >= 0) { if (r == R_DESTAQUE) return y; y += alturaHero() + SEC_GAP; }
  for (int s = 0; s < SEC_N; s++) {
    if (!nSec[s]) continue;
    if (r == R_SEC + s) return y;
    y += SEC_TIT + alturaCartao(s) + SEC_GAP;
  }
  return y;
}
static float alturaPagina(void) { return yFileira(R_SEC + SEC_N) + 40.0f; }
static float aproxima(float atual, float alvo, float dt) {
  if (reduz() || fabsf(alvo - atual) < 0.5f) return alvo;
  return atual + (alvo - atual) * (1.0f - expf(-dt * 14.0f));
}
static float limita(float v, float lo, float hi) { return v < lo ? lo : v > hi ? hi : v; }

// O painel de links: lado (TV) ou folha (telefone/estreita).
typedef struct {
  GfxRect p;               // o painel ja na posicao da animacao
  int lado;                // 1 = da direita, com a coluna do jogo a esquerda
  float e;                 // a animacao (0..1, ja com a curva)
  float topoLista, fimLista, xLista, wLista;
  float yLF;               // y dos filtros dos links (se houver)
  float xLF, wLF;          // onde os filtros comecam e quanto cabem (central: depois da ordem)
} PainelL;
static float cabecalhoFolhaH(void) { return 136.0f + 96.0f + 28.0f; }   // ver cabecalhoFolha
// Onde a fileira [y, y + h) do cabecalho do painel termina a direita sem passar
// por baixo da ilha (relogio, aviso, atividade, o que toca). TCL: as pilulas
// "Melhores primeiro | Por addon" ficavam sob a pilula do relogio enquanto os
// addons carregavam: a ilha crescida (atividade com detalhes) nao passava no
// teto de altura de ilhaNoAlto e a conta caia na largura do relogio so. Aqui
// vale a ilha inteira que encosta na fileira; o modal no meio da tela (largo)
// cobre tudo e nao conta.
static float limCabecalho(float y, float h, float lim) {
  GfxRect p;
  // A pilula na escala da camada que desenha (ilha_pilula_camada): ilha_rect
  // vinha na escala da ilha e o titulo/pilulas do painel de links passavam por
  // baixo do relogio com o medidor de desempenho ligado.
  if (ilha_pilula_camada(&p)) return ilha_limite_dir(y - 8.0f, y + h + 8.0f, 24.0f, lim);
  if (y < NV_CHROME_TOP + NV_CHROME_H && xRelogio() < lim) lim = xRelogio();
  return lim;
}
// As pilulas de ordem e o espaco que ocupam lado a lado.
static float larguraOrdem(void) {
  return botao_largura(i18n("Melhores primeiro"), NULL, ordemMelhor) + 10.0f +
         botao_largura(i18n("Por addon"), NULL, !ordemMelhor);
}
// 1 = as pilulas de ordem nao cabem na linha do titulo (ilha, tela estreita):
// descem para uma linha propria embaixo dele, em vez de sumir ou ficar sob a ilha.
static int ordemEmBaixo(float x, float w, float y) {
  return limCabecalho(y, chipH() + 10.0f, x + w) - x - larguraOrdem() <= 210.0f;
}
#define ORDEM_LINHA2_DY 62.0f   // a linha propria das pilulas, abaixo do titulo
static PainelL painelLayout(void) {
  PainelL L;
  float W = NV_TELA_W, H = NV_TELA_H, e = reduz() ? (painelT > 0.5f ? 1.0f : 0.0f) : anim_saida(painelT);
  memset(&L, 0, sizeof L);
  L.e = e;
  L.lado = !folha();
  if (L.lado) {
    float pw = limita(W * 0.47f, 640.0f, 900.0f);
    if (qdTelaCheia()) pw = W - xConteudo() + 36.0f;   // a quadra pede a largura toda
    // Sem 360 px para a coluna do jogo, o cabecalho vai para dentro do painel.
    if (!qdTelaCheia() && W - pw - xConteudo() - 48.0f < 360.0f) L.lado = 0;
    else {
      L.p = (GfxRect){ W - pw * e, 0.0f, pw, H };
      if (poucoEfeito()) L.p.x = W - pw;   // GPU fraca: so esmaece
    }
  }
  if (!L.lado) {
    // Folha: de baixo, quase a tela toda em pe; tela inteira deitada.
    float topo = H > W ? H * 0.08f : 0.0f;
    L.p = (GfxRect){ 0.0f, topo + (H - topo) * (1.0f - e), W, H - topo };
    if (poucoEfeito()) L.p.y = topo;
  }
  { float pad = L.lado ? 36.0f : 40.0f, y = L.p.y + (L.lado ? 30.0f : 24.0f);
    if (!L.lado || W - L.p.w - xConteudo() < 360.0f) y += cabecalhoFolhaH();
    y += mcAbasH();   // as abas da central (so com o jogo da ESPN)
    L.xLF = L.p.x + pad; L.wLF = L.p.w - 2.0f * pad;
    if (mcTemAbas()) {
      // Central: sem o titulo "Todos os links"; ordem e filtros na mesma fileira.
      L.yLF = y;
      L.xLF += larguraOrdem() + 18.0f; L.wLF -= larguraOrdem() + 18.0f;
      y += chipH() + 20.0f;
    } else {
      if (ordemEmBaixo(L.p.x + pad, L.p.w - 2.0f * pad, y)) y += chipH() + 14.0f;
      y += 70.0f;   // "Todos os links  51"
      L.yLF = y;
      if (nLfs > 1) y += chipH() + 22.0f;
    }
    L.topoLista = y;
    L.fimLista = L.p.y + L.p.h - 16.0f;
    L.xLista = L.p.x + pad - 12.0f;
    L.wLista = L.p.w - 2.0f * (pad - 12.0f);
  }
  return L;
}
// O cabecalho que vem antes da linha `i` de vis[]: 0 nenhum, 1 o do addon (Por
// addon), 2 "Outros canais" (os links de outro esporte/encerrados, no fim).
// 3 = o titulo de faixa de qualidade em "Melhores primeiro" (mockup da central,
// 22/12/2026: "1080P · Melhor para esta TV", "720P · 14 links").
static int nivelQualidade(const JgLinha *l) { char q[16]; return qualidadeLinkScore(l, q, sizeof q); }
static int cabecalhoAntes(int i) {
  const JgLinha *l = &linhas[vis[i]], *p = i > 0 ? &linhas[vis[i - 1]] : NULL;
  if (l->outro) return !p || !p->outro ? 2 : 0;
  if (ordemMelhor) return (l->tipo == JG_LINHA_LINK && (!p || p->outro || nivelQualidade(p) != nivelQualidade(l))) ? 3 : 0;
  return !p || strcmp(p->addon, l->addon) ? 1 : 0;
}
// As linhas da lista com os cabecalhos de grupo: o y (sem rolagem) da linha `k`
// de vis[] e a altura total.
static float yLinha(int k, float *total) {
  float y = 0.0f, alvo = 0.0f, lh = linhaH();
  for (int i = 0; i < nVis; i++) {
    if (cabecalhoAntes(i)) y += GRUPO_H;
    if (i == k) alvo = y;
    y += lh + LINHA_GAP;
  }
  if (total) *total = y;
  return alvo;
}
// Largura do filtro `f` (a mesma conta do desenho).
static void rotuloFiltro(int f, char *rot, size_t n) {
  const Filtro *fl = &filtros[f];
  const char *nome = fl->tipo == F_TODOS ? "Todos" : fl->tipo == F_VIVO ? "Ao vivo" : fl->tipo == F_HOJE ? "Hoje"
                   : fl->tipo == F_AMANHA ? "Amanhã" : ESP_NOME[fl->esporte];
  snprintf(rot, n, "%s  ·  %d", i18n(nome), fl->n);
}
static int filtroEscolhido(int f) {
  return filtros[f].tipo == filtroTipo && (filtros[f].tipo != F_ESPORTE || filtros[f].esporte == filtroEsp);
}
static float larguraFiltros(void) {
  float pos = 0.0f;
  for (int f = 0; f < nFiltros; f++) {
    char rot[96];
    rotuloFiltro(f, rot, sizeof rot);
    pos += botao_largura(rot, NULL, filtroEscolhido(f)) + 12.0f;
  }
  return pos;
}
static void rotuloLF(int k, char *rot, size_t n) {
  const char *nome = lfs[k].tipo == 0 ? i18n("Todos") : lfs[k].tipo == 1 ? "1080p+" : lfs[k].idioma;
  snprintf(rot, n, "%s  ·  %d", nome, lfs[k].n);
}

static void atualizar_(float dt, Uint32 agora) {
  if (dt <= 0.0f || dt > 0.25f) dt = 0.016f;
  agoraQ = agora;
  if (!proximaCopia || agora >= proximaCopia) { copiar(agora); proximaCopia = agora + 400u; }
  // A pagina do evento que esperava o catalogo (ver escolher).
  if (esperaEntrada >= 0) {
    Uint32 t = SDL_GetTicks();
    if (cat_n() > 0) { pedido = jogos_item_da_entrada(esperaEntrada); esperaEntrada = -1; }
    else if ((int)(esperaEntradaAte - t) <= 0) {
      esperaEntrada = -1;
      ilha_avisar("abrir", ILHA_ERRO, NULL, i18n("Não deu para abrir o título nesta TV."), 4000u, 0);
    } else ilha_atividade(i18n("Abrindo…"), -1.0f);
  }
  // Painel de links: entra e sai na rampa do app (curva no desenho).
  if (modo == MODO_JOGO) {
    painelT = anim_rampa(painelT, fechando ? 0.0f : 1.0f, dt, PAINEL_MS);
    if (fechando && painelT <= 0.0f) voltarAoPainel();
  }
  // O destaque se reveza; parado com o foco nele, com o painel aberto, ou
  // com um jogo so.
  { int parado = fileira == R_DESTAQUE || modo == MODO_JOGO || nHero < 2;
    if (!parado) heroMs += dt * 1000.0f;
    if (heroMs >= DEST_MS && nHero >= 2) {
      heroAntId = heroIds[heroPos];
      heroPos = (heroPos + 1) % nHero;
      destaque = jogoIndice(heroIds[heroPos]);
      heroMs = 0.0f; trocaT = reduz() ? 1.0f : 0.0f;
      proximaCopia = 0;   // os melhores links do novo
    }
    trocaT = anim_rampa(trocaT, 1.0f, dt, TROCA_MS); }
  // Foco dos cartoes: a mola do app (95% em ~120 ms) e a luz uma vez por foco.
  { int chave = modo == MODO_PAINEL && fileira >= R_SEC && nSec[fileira - R_SEC]
              ? (fileira - R_SEC) * 100000 + idCartao[fileira - R_SEC] : -1;
    if (chave != focoChave) { focoChave = chave; focoT = reduz() ? 1.0f : 0.0f; }
    focoT = anim_mola(focoT, 1.0f, dt, NV_MOLA_FOCO);
    if (focoT > 0.999f) focoT = 1.0f; }
  if (modo == MODO_PAINEL || fechando) {
    // A fileira em foco sobe ate logo abaixo dos filtros; filtros e destaque
    // deixam a pagina no topo.
    float maxY = alturaPagina() - NV_TELA_H;
    if (maxY < 0.0f) maxY = 0.0f;
    if (!livreY) {
      float alvo = fileira >= R_SEC ? yFileira(fileira) - (destY() + 20.0f) : 0.0f;
      // O botao do destaque empilhado fora da tela (retrato baixo) sobe junto.
      if (fileira == R_DESTAQUE) {
        HeroL L = heroLayout();
        GfxRect b = focoHero ? L.b1 : L.b0;
        if (b.y + b.h + 40.0f - alvo > NV_TELA_H) alvo = b.y + b.h + 40.0f - NV_TELA_H;
      }
      rolarY = aproxima(rolarY, limita(alvo, 0.0f, maxY > alvo ? maxY : alvo), dt);
    } else rolarY = limita(rolarY, 0.0f, maxY);
    for (int s = 0; s < SEC_N; s++) {
      float cw = cartaoW(), larg = xFim() - xConteudo(), maxX = (float)nSec[s] * (cw + CARD_GAP) - CARD_GAP - larg;
      if (maxX < 0.0f) maxX = 0.0f;
      if (livreX[s]) { rolarX[s] = limita(rolarX[s], 0.0f, maxX); continue; }
      { float x = (float)focoCartao[s] * (cw + CARD_GAP), ax = rolarX[s];
        if (x - ax > larg - cw) ax = x - (larg - cw);
        if (x < ax) ax = x;
        rolarX[s] = aproxima(rolarX[s], limita(ax, 0.0f, maxX), dt); }
    }
  }
  if (modo == MODO_JOGO) {
    PainelL P = painelLayout();
    float total, h = P.fimLista - P.topoLista, lh = linhaH(), y = yLinha(focoLinha, &total), alvo = rolarLista;
    float maxL = total - h;
    if (maxL < 0.0f) maxL = 0.0f;
    if (!livreLista) {
      // O cabecalho do grupo da linha em foco aparece junto quando ela e a primeira.
      if (y - GRUPO_H < alvo) alvo = y - GRUPO_H;
      if (y + lh - alvo > h) alvo = y + lh - h;
      rolarLista = aproxima(rolarLista, limita(alvo, 0.0f, maxL > alvo ? maxL : alvo), dt);
    } else rolarLista = limita(rolarLista, 0.0f, maxL);
  }
}

// --- pecas de desenho ---------------------------------------------------------
#define TX 243, 242, 239, 255
static const float VIVO_R = 0.898f, VIVO_G = 0.325f, VIVO_B = 0.294f;
#define SOLIDO 0.141f, 0.149f, 0.173f   // o cinza das pilulas (#24262C)

// "Ao vivo", "Hoje 19:30", "12/12 21:00": hora LOCAL da TV.
static void quando(const JgJogo *j, char *d, size_t n) {
  if (j->estado == JG_AO_VIVO) { snprintf(d, n, "%s", i18n("Ao vivo")); return; }
  if (j->status == JG_ST_FIM) { snprintf(d, n, "%s", i18n("Encerrado")); return; }
  if (!j->inicio) {
    if (j->status == JG_ST_INICIO && j->statusTxt[0]) snprintf(d, n, i18n("Início %s"), j->statusTxt);
    else d[0] = 0;
    return;
  }
  { time_t t = j->inicio;
    struct tm l;
    localtime_r(&t, &l);
    if (diaLocal(t, 0)) snprintf(d, n, "%s %02d:%02d", i18n("Hoje"), l.tm_hour, l.tm_min);
    else if (diaLocal(t, 1)) snprintf(d, n, "%s %02d:%02d", i18n("Amanhã"), l.tm_hour, l.tm_min);
    else strftime(d, n, "%d/%m %H:%M", &l); }
}
// "Liga · Esporte" (o que houver).
static void metaJogo(const JgJogo *j, char *d, size_t n) {
  const char *esp = j->esporte > 0 && j->esporte < JG_ESP_N ? i18n(ESP_NOME[j->esporte]) : "";
  snprintf(d, n, "%s%s%s", j->liga, j->liga[0] && esp[0] ? "  ·  " : "", esp);
}
static void qualidade(int altura, char *d, size_t n) {
  if (altura >= 2160) snprintf(d, n, "4K");
  else if (altura > 0) snprintf(d, n, "%dp", altura);
  else d[0] = 0;
}
// "3 addons · 51 links · Até 4K" (o que se sabe).
static void metaLinks(const JgJogo *j, char *d, size_t n) {
  size_t k;
  snprintf(d, n, j->nAddons == 1 ? i18n("%d addon") : i18n("%d addons"), j->nAddons);
  if (j->nLinks > 0) {
    k = strlen(d);
    snprintf(d + k, n - k, "  ·  ");
    k = strlen(d);
    snprintf(d + k, n - k, j->nLinks == 1 ? i18n("%d link") : i18n("%d links"), j->nLinks);
  }
  if (j->alturaMax > 0) {
    char q[16];
    qualidade(j->alturaMax, q, sizeof q);
    k = strlen(d);
    snprintf(d + k, n - k, "  ·  ");
    k = strlen(d);
    snprintf(d + k, n - k, i18n("Até %s"), q);
  }
}
// Os dois lados do titulo como o addon escreveu ("Lakers", "Celtics"), sem o
// prefixo de emoji/LIVE. 0 = nao e confronto: o titulo inteiro vai em `a`.
static int ladosVisiveis(const char *t, char *a, char *b, size_t n) {
  static const char *const SEP[] = { " vs. ", " vs ", " VS ", " Vs ", " v ", " @ ", NULL };
  const char *p = t, *s = NULL;
  size_t ks = 0;
  while (*p && ((unsigned char)*p >= 0x80 || *p == ' ')) p++;
  if (!strncmp(p, "LIVE", 4) && (p[4] == ':' || p[4] == ' ')) { p += 5; while (*p == ' ' || *p == ':') p++; }
  for (int i = 0; SEP[i] && !s; i++) if ((s = strstr(p, SEP[i]))) ks = strlen(SEP[i]);
  if (!s || s == p || !s[ks]) { snprintf(a, n, "%s", p[0] ? p : t); b[0] = 0; return 0; }
  snprintf(a, n, "%.*s", (int)(s - p), p);
  snprintf(b, n, "%s", s + ks);
  return 1;
}
// Ponto AO VIVO: um halo que cresce e some (o pulse do mockup), parado com
// animacoes reduzidas ou efeitos minimos.
static void pontoVivo(float cx, float cy, float d, float r, float g, float b) {
  if (!reduz() && !gfx_efeitos_minimos()) {
    float p = (float)(agoraQ % 1600u) / 1600.0f, hd = d * (1.0f + 1.4f * p);
    gfx_cor((GfxRect){ cx - hd * 0.5f, cy - hd * 0.5f, hd, hd }, 0.5f, r, g, b, 0.55f * (1.0f - p));
  }
  gfx_cor((GfxRect){ cx - d * 0.5f, cy - d * 0.5f, d, d }, 0.5f, r, g, b, 1.0f);
}
// Selo (pilula pequena): qualidade no cinza da ilha (4K no branco).
static float selo(const char *s, float x, float yc, int claro) {
  TxtLinha t = claro ? txt_linha(TXT_V3_SELO, s, 7, 16, 26, 255) : txt_linha(TXT_V3_SELO, s, TX);
  float w = t.w + 22.0f, h = 32.0f;
  if (claro) gfx_cor((GfxRect){ x, yc - h * 0.5f, w, h }, 8.0f / h, 0.957f, 0.969f, 0.984f, 1.0f);
  else gfx_cor((GfxRect){ x, yc - h * 0.5f, w, h }, 8.0f / h, SOLIDO, 1.0f);
  txt_desenhar(t, x + 11.0f, yc - t.h * 0.5f);
  return w;
}
static float larguraSelo(const char *s) { return (float)txt_linha(TXT_V3_SELO, s, TX).w + 22.0f; }
// "AO VIVO · 67'" no vermelho com o ponto que pulsa; o resto (hora, inicio,
// encerrado) no cinza. Devolve a largura.
static float seloEstado(const JgJogo *j, float x, float yc, int desenha) {
  char up[96], q[64];
  TxtLinha t;
  float w, h = 36.0f;
  if (j->estado == JG_AO_VIVO) {
    char v[64];
    idioma_maiusc_em(ajustes_idioma(), v, sizeof v, i18n("Ao vivo"));
    if (j->statusTxt[0] && j->status == JG_ST_VIVO) snprintf(up, sizeof up, "%s  \xc2\xb7  %s", v, j->statusTxt);
    else snprintf(up, sizeof up, "%s", v);
    t = txt_linha(TXT_V3_SELO, up, 255, 255, 255, 255);
    w = 15.0f + 10.0f + 10.0f + t.w + 15.0f;
    if (desenha) {
      gfx_cor((GfxRect){ x, yc - h * 0.5f, w, h }, 10.0f / h, 1.0f, 0.302f, 0.310f, 1.0f);
      pontoVivo(x + 20.0f, yc, 10.0f, 1, 1, 1);
      txt_desenhar(t, x + 35.0f, yc - t.h * 0.5f);
    }
    return w;
  }
  quando(j, q, sizeof q);
  if (!q[0]) return 0.0f;
  t = txt_linha(TXT_V3_SELO, q, TX);
  w = t.w + 26.0f;
  if (desenha) {
    gfx_cor((GfxRect){ x, yc - h * 0.5f, w, h }, 10.0f / h, SOLIDO, 1.0f);
    txt_desenhar(t, x + 13.0f, yc - t.h * 0.5f);
  }
  return w;
}
// Escudo: disco na cor do time (matiz do hash do nome) e as iniciais.
static void corTime(const char *nome, float *r, float *g, float *b) {
  unsigned h = jogos_hash_nome(nome);
  float hue = (float)(h % 360u) / 60.0f, s = 0.55f + (float)((h >> 9) % 20u) / 100.0f, l = 0.36f;
  float c = (1.0f - fabsf(2.0f * l - 1.0f)) * s, x = c * (1.0f - fabsf(fmodf(hue, 2.0f) - 1.0f)), m = l - c * 0.5f;
  float rr = 0, gg = 0, bb = 0;
  switch ((int)hue) {
    case 0: rr = c; gg = x; break;
    case 1: rr = x; gg = c; break;
    case 2: gg = c; bb = x; break;
    case 3: gg = x; bb = c; break;
    case 4: rr = x; bb = c; break;
    default: rr = c; bb = x; break;
  }
  *r = rr + m; *g = gg + m; *b = bb + m;
}
static void escudo(const char *nome, float x, float y, float d) {
  char ini[8];
  float r, g, b;
  TxtLinha t;
  jogos_iniciais(nome, ini, sizeof ini);
  corTime(nome, &r, &g, &b);
  gfx_cor((GfxRect){ x, y, d, d }, 0.5f, r, g, b, 1.0f);
  // O alto mais claro: o degrade do mockup sem mais uma passada cheia.
  if (!poucoEfeito()) gfx_cor((GfxRect){ x + d * 0.12f, y + d * 0.06f, d * 0.76f, d * 0.5f }, 0.5f, 1, 1, 1, 0.08f);
  gfx_anel((GfxRect){ x, y, d, d }, 0.5f, 2.0f, 1, 1, 1, 0.18f);
  t = txt_linha_cru(d >= 50.0f ? TXT_ILHA_SECAO : d >= 40.0f ? TXT_G16B : TXT_G14B, ini, 255, 255, 255, 255);
  txt_desenhar(t, x + (d - t.w) * 0.5f, y + (d - t.h) * 0.5f);
}
// Linha de time: escudo e nome cortado na largura.
static void linhaTime(const char *nome, float x, float y, float d, float w, TxtEstilo e, float a) {
  TxtLinha t;
  escudo(nome, x, y, d);
  t = txt_linha_corta_cru(e, nome, TX, w - d - 16.0f);
  txt_desenhar_alpha(t, x + d + 16.0f, y + (d - t.h) * 0.5f, a);
}
// Alvo de toque/ponteiro: o pedaco visivel dentro de `clip`, crescido ate o
// minimo de toque (so no celular).
static void alvo(GfxRect r, GfxRect clip, PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  float x0 = r.x > clip.x ? r.x : clip.x, y0 = r.y > clip.y ? r.y : clip.y;
  float x1 = r.x + r.w < clip.x + clip.w ? r.x + r.w : clip.x + clip.w;
  float y1 = r.y + r.h < clip.y + clip.h ? r.y + r.h : clip.y + clip.h, m = toqueMin();
  if (x1 - x0 < 4.0f || y1 - y0 < 4.0f) return;
  if (y1 - y0 < m) { float c = (y0 + y1) * 0.5f; y0 = c - m * 0.5f; y1 = c + m * 0.5f; }
  if (x1 - x0 < m) { float c = (x0 + x1) * 0.5f; x0 = c - m * 0.5f; x1 = c + m * 0.5f; }
  ponteiro_alvo(x0, y0, x1 - x0, y1 - y0, focar, ativar, a, b);
}
static void ptFiltro(int a, int b) { (void)b; fileira = R_FILTROS; focoFiltro = a; }
static void ptHero(int a, int b) { (void)b; fileira = R_DESTAQUE; focoHero = a; proximaCopia = 0; }
static void ptCartao(int s, int k) { focarCartao(s, k); }
static void ptLF(int a, int b) { (void)b; coluna = 0; focoLF = a; }
static void ptLinha(int a, int b) { (void)b; coluna = 1; focoLinha = a; }
static void ptFechar(int a, int b) { (void)a; (void)b; fecharPainel(); }
static void ptIrAddons(int a, int b) { (void)a; (void)b; arIrAddons(); }

// Foco de cartao: sombra caida, vidro mais claro e contorno branco.
static void focoCartaoDesenhar(GfxRect r, float raioPx, float f) {
  if (f <= 0.01f) return;
  if (!gfx_efeitos_minimos())
    gfx_rect((GfxRect){ r.x - 18.0f, r.y + 14.0f, r.w + 36.0f, r.h + 30.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f,
             0, 0, 0, 0.42f * f);
  { float ar, ag, ab;
    ajustes_acento(&ar, &ag, &ab);
    if (!gfx_efeitos_minimos()) gfx_anel_fora(r, raioPx / r.h, 3.0f, 6.0f, ar, ag, ab, 0.22f * f); }
}

// --- painel --------------------------------------------------------------------
static void desenharFiltros(float y, int ativo) {
  float x0 = xConteudo(), larg = xFim() - x0, pos = 0.0f, ini = 0.0f, fim = 0.0f, x, h = chipH();
  float total = larguraFiltros();
  // Mais filtros que a largura: a fileira anda para o filtro em foco aparecer.
  for (int f = 0; f < nFiltros; f++) {
    char rot[96];
    float w;
    rotuloFiltro(f, rot, sizeof rot);
    w = botao_largura(rot, NULL, filtroEscolhido(f));
    if (f == focoFiltro) { ini = pos; fim = pos + w; }
    pos += w + 12.0f;
  }
  if (!livreFiltros) {
    if (fim - rolarFiltros > larg) rolarFiltros = fim - larg;
    if (ini < rolarFiltros) rolarFiltros = ini;
  }
  rolarFiltros = limita(rolarFiltros, 0.0f, total - larg > 0.0f ? total - larg : 0.0f);
  x = x0 - rolarFiltros;
  { GfxRect clip = { x0 - 24.0f, y - 24.0f, larg + 48.0f, h + 60.0f };
    gfx_recorte(clip.x, clip.y, clip.w, clip.h);
    for (int f = 0; f < nFiltros; f++) {
      char rot[96];
      int esc = filtroEscolhido(f);
      float w;
      rotuloFiltro(f, rot, sizeof rot);
      w = botao_largura(rot, NULL, esc);
      if (x + w >= clip.x && x <= clip.x + clip.w) {
        // O escolhido e a pilula cheia (primario); os outros, o contorno.
        botao_pilula((GfxRect){ x, y, w, h }, rot, NULL, ativo && fileira == R_FILTROS && f == focoFiltro ? 1.0f : 0.0f,
                     esc, 0, 1.0f);
        if (filtros[f].tipo == F_VIVO) pontoVivo(x + 14.0f, y + h * 0.5f, 8.0f, 1.0f, 0.302f, 0.310f);
        if (ativo) alvo((GfxRect){ x, y, w, h }, clip, ptFiltro, NULL, f, 0);
      }
      x += w + 12.0f;
    }
    gfx_sem_recorte(); }
}

// O conteudo do destaque (sem a ilha), com alfa e deslocamento da troca.
static void conteudoHero(const HeroL *L, const JgJogo *j, float a, float dx) {
  char m[160], ta[160], tb[160], meta[160];
  float x = L->tx + dx, sx;
  float og = gfx_opacidade_grupo;
  if (a <= 0.01f) return;
  gfx_opacidade_grupo = og * a;
  sx = x;
  { float w = seloEstado(j, sx, L->yChip + 18.0f, 1);
    if (w > 0.0f) sx += w + 16.0f; }
  metaJogo(j, m, sizeof m);
  if (m[0] && x + L->tw - sx > 80.0f) {
    TxtLinha t = txt_linha_corta_cru(TXT_G21B, m, 201, 212, 225, 255, x + L->tw - sx);
    txt_desenhar(t, sx, L->yChip + 18.0f - t.h * 0.5f);
  }
  // Os dois times um por linha, com escudo; o titulo inteiro quando nao e "A vs B".
  if (ladosVisiveis(j->titulo, ta, tb, sizeof ta)) {
    TxtEstilo e = L->empilhado ? TXT_G30B : TXT_V2_INSP;
    linhaTime(ta, x, L->yTimes, L->crest, L->tw, e, 1.0f);
    linhaTime(tb, x, L->yTimes + L->crest + 12.0f, L->crest, L->tw, e, 1.0f);
  } else {
    TxtLinha t = txt_linha_corta_cru(L->empilhado ? TXT_G30B : TXT_V2_INSP, ta, TX, L->tw);
    txt_desenhar(t, x, L->yTimes + L->crest - t.h * 0.5f);
  }
  metaLinks(j, meta, sizeof meta);
  txt_desenhar_alpha(txt_linha_corta(TXT_V2_24, meta, TX, L->tw), x, L->yMeta, 0.66f);
  gfx_opacidade_grupo = og;
}

static void caixaMelhores(GfxRect cx, const JgJogo *j) {
  float ly = cx.y + 64.0f, rowH = 64.0f;
  int mostrados = 0, nl = 0, nAd = 0;
  if (cx.w <= 0.0f) return;
  gfx_cor(cx, 27.0f / cx.h, 0.020f, 0.047f, 0.078f, 0.45f);
  gfx_anel(cx, 27.0f / cx.h, 1.5f, 1, 1, 1, 0.10f);
  ajustes_ui_kicker("Melhores links agora", cx.x + 28.0f, cx.y + 26.0f, 1);
  for (int i = 0; i < nLinhas; i++) {
    int novo = 1;
    nl += linhas[i].tipo == JG_LINHA_LINK;
    for (int k = 0; k < i; k++) if (!strcmp(linhas[k].addon, linhas[i].addon)) { novo = 0; break; }
    nAd += novo;
  }
  (void)j;
  for (int i = 0; i < nLinhas && ly + rowH <= cx.y + cx.h - 44.0f; i++) {
    const JgLinha *l = &linhas[i];
    char qa[16] = "", sub[260];
    float dir = cx.x + cx.w - 18.0f, tx = cx.x + 18.0f + 18.0f;
    GfxRect rr = { cx.x + 16.0f, ly, cx.w - 32.0f, rowH - 8.0f };
    if (nl && l->tipo != JG_LINHA_LINK) continue;
    gfx_cor(rr, 18.0f / rr.h, 1, 1, 1, 0.04f);
    if (l->tipo == JG_LINHA_LINK) {
      qualidade(l->altura, qa, sizeof qa);
      if (qa[0]) { dir -= larguraSelo(qa); selo(qa, dir, rr.y + rr.h * 0.5f, l->altura >= 2160); dir -= 12.0f; }
      if (l->falhou) { gfx_cor((GfxRect){ rr.x + 14.0f, rr.y + rr.h * 0.5f - 6.0f, 12.0f, 12.0f }, 0.5f, 0.949f, 0.761f, 0.188f, 1.0f); tx += 14.0f; }
      snprintf(sub, sizeof sub, "%s%s%s", l->addon, l->detalhe[0] ? "  \xc2\xb7  " : "", l->detalhe);
      { TxtLinha t1 = txt_linha_corta_cru(TXT_G21B, l->rotulo, TX, dir - tx - 8.0f);
        TxtLinha t2 = txt_linha_corta_cru(TXT_G18M, sub, TX, dir - tx - 8.0f);
        float y0 = rr.y + (rr.h - t1.h - t2.h - 2.0f) * 0.5f;
        txt_desenhar(t1, tx, y0);
        txt_desenhar_alpha(t2, tx, y0 + t1.h + 2.0f, 0.55f); }
    } else {
      TxtLinha t = txt_linha_corta_cru(TXT_G21B, l->addon, TX, dir - tx - 8.0f);
      txt_desenhar_alpha(t, tx, rr.y + (rr.h - t.h) * 0.5f, 0.66f);
    }
    ly += rowH; mostrados++;
  }
  { char rodape[96] = "";
    int busca = 0;
    for (int i = 0; i < nLinhas; i++) busca |= linhas[i].tipo == JG_LINHA_BUSCANDO;
    if (nl > mostrados) snprintf(rodape, sizeof rodape, i18n("+%d mais"), nl - mostrados);
    else if (busca) snprintf(rodape, sizeof rodape, "%s", i18n("Buscando links…"));
    if (rodape[0]) txt_desenhar_alpha(txt_linha_corta(TXT_G18M, rodape, TX, cx.w - 56.0f),
                                      cx.x + 28.0f, cx.y + cx.h - 36.0f, 0.5f); }
  (void)nAd;
}

// O alto da area rolada (abaixo dos filtros): o recorte da pagina.
static float clipPagina;
static void desenharDestaque(float dy, int ativo) {
  HeroL L = heroLayout();
  const JgJogo *j = &lista[destaque];
  float p = anim_saida(trocaT), deslize = poucoEfeito() ? 0.0f : 45.0f;
  char r0[96], r1[96];
  int ant = heroAntId >= 0 && trocaT < 1.0f ? jogoIndice(heroAntId) : -1;
  L.r.y += dy; L.caixa.y += dy; L.yChip += dy; L.yTimes += dy; L.yMeta += dy; L.b0.y += dy; L.b1.y += dy;
  ajustes_ui_ilha(L.r, 36, 0);
  // Um brilho de vidro no alto (o degrade de 120 graus do mockup).
  if (!poucoEfeito()) gfx_luz_canto(L.r, 36.0f / L.r.h, L.r.w * 0.15f, -L.r.h * 0.4f, L.r.h * 1.3f, 1, 1, 1, 0.05f);
  // A troca: o anterior sai para a esquerda, o novo entra da direita.
  { float y0 = L.r.y > clipPagina ? L.r.y : clipPagina;
    if (L.r.y + L.r.h > y0) gfx_recorte(L.r.x, y0, L.r.w, L.r.y + L.r.h - y0); }
  if (ant >= 0) conteudoHero(&L, &lista[ant], 1.0f - p, -deslize * p);
  conteudoHero(&L, j, ant >= 0 ? p : 1.0f, ant >= 0 ? deslize * (1.0f - p) : 0.0f);
  gfx_recorte(0, clipPagina, NV_TELA_W, NV_TELA_H - clipPagina);   // de volta ao da pagina
  // Botoes: OK assiste o primeiro link; o outro abre a lista toda.
  rotulosHero(j, r0, sizeof r0, r1, sizeof r1);
  botao_pilula(L.b0, r0, "play", ativo && fileira == R_DESTAQUE && focoHero == 0 ? 1.0f : 0.0f, 1, 0, 1.0f);
  botao_pilula(L.b1, r1, "fontes", ativo && fileira == R_DESTAQUE && focoHero == 1 ? 1.0f : 0.0f, 0, 0, 1.0f);
  if (ativo) {
    GfxRect tela = { 0, TOPO + chipH() + 12.0f, NV_TELA_W, NV_TELA_H };
    alvo(L.b0, tela, ptHero, NULL, 0, 0);
    alvo(L.b1, tela, ptHero, NULL, 1, 0);
  }
  caixaMelhores(L.caixa, j);
  // A barra fina do revezamento, na base da ilha.
  if (nHero >= 2) {
    float k = fileira == R_DESTAQUE ? 0.0f : heroMs / DEST_MS, bw = (L.r.w - 72.0f);
    gfx_cor((GfxRect){ L.r.x + 36.0f, L.r.y + L.r.h - 10.0f, bw, 4.0f }, 0.5f, 1, 1, 1, 0.08f);
    if (k > 0.0f) {
      float ar, ag, ab;
      ajustes_acento(&ar, &ag, &ab);
      gfx_cor((GfxRect){ L.r.x + 36.0f, L.r.y + L.r.h - 10.0f, bw * limita(k, 0.0f, 1.0f), 4.0f }, 0.5f, ar, ag, ab, 0.9f);
    }
    // Pontos: qual dos (ate 3) jogos esta na tela.
    for (int i = 0; i < nHero; i++)
      gfx_cor((GfxRect){ L.r.x + L.r.w - 36.0f - (float)(nHero - i) * 22.0f, L.r.y + L.r.h - 32.0f, 10.0f, 10.0f }, 0.5f,
              1, 1, 1, i == heroPos ? 0.85f : 0.25f);
  }
}

static void cartao(GfxRect r, const JgJogo *j, int s, float f) {
  char ta[160], tb[160], m[160], rod[160];
  float x = r.x + 24.0f, w = r.w - 48.0f, raio = 27.0f;
  int lados;
  ajustes_ui_neutro(r, raio, 0.07f + 0.07f * f);
  if (f > 0.01f) {
    gfx_cor(r, raio / r.h, 1, 1, 1, 0.06f * f);
    gfx_anel(r, raio / r.h, 2.5f, 1, 1, 1, 0.85f * f);
  }
  metaJogo(j, m, sizeof m);
  metaLinks(j, rod, sizeof rod);
  lados = ladosVisiveis(j->titulo, ta, tb, sizeof ta);
  if (s == SEC_VIVO) {
    // Liga e minuto em cima, um time por linha com escudo, links e qualidade embaixo.
    char st[48];
    TxtLinha tv;
    float yTop = r.y + 22.0f;
    if (j->statusTxt[0] && j->status == JG_ST_VIVO) snprintf(st, sizeof st, "%s", j->statusTxt);
    else snprintf(st, sizeof st, "%s", i18n("Ao vivo"));
    tv = txt_linha_corta(TXT_G16B, st, 255, 122, 123, 255, w * 0.45f);
    txt_desenhar(tv, r.x + r.w - 24.0f - tv.w, yTop);
    pontoVivo(r.x + r.w - 24.0f - tv.w - 12.0f, yTop + tv.h * 0.5f, 8.0f, 1.0f, 0.302f, 0.310f);
    if (m[0]) txt_desenhar_alpha(txt_linha_corta_cru(TXT_G18M, m, TX, w - tv.w - 34.0f), x, yTop, 0.66f);
    if (lados) {
      linhaTime(ta, x, r.y + 64.0f, 42.0f, w, TXT_ILHA_NOME, 1.0f);
      linhaTime(tb, x, r.y + 64.0f + 54.0f, 42.0f, w, TXT_ILHA_NOME, 1.0f);
    } else txt_desenhar(txt_linha_corta_cru(TXT_ILHA_NOME, ta, TX, w), x, r.y + 90.0f);
    { char q[16] = "";
      float dir = r.x + r.w - 24.0f;
      qualidade(j->alturaMax, q, sizeof q);
      if (q[0]) { dir -= larguraSelo(q); selo(q, dir, r.y + r.h - 40.0f, 0); dir -= 12.0f; }
      { TxtLinha t = txt_linha_corta(TXT_G18M, rod, TX, dir - x);
        txt_desenhar_alpha(t, x, r.y + r.h - 40.0f - t.h * 0.5f, 0.6f); } }
    // Futebol com o minuto: quanto do jogo ja foi, na base do cartao.
    if (j->status == JG_ST_VIVO && j->esporte == JG_ESP_FUTEBOL && j->statusTxt[0] >= '0' && j->statusTxt[0] <= '9') {
      int mi = 0;
      for (const char *p = j->statusTxt; *p >= '0' && *p <= '9'; p++) mi = mi * 10 + (*p - '0');
      if (mi > 0 && mi <= 130) {
        float k = limita((float)mi / 90.0f, 0.0f, 1.0f);
        // Sem recorte proprio: o da fileira continua valendo para os vizinhos.
        gfx_cor((GfxRect){ r.x + 16.0f, r.y + r.h - 7.0f, (r.w - 32.0f) * k, 4.0f }, 0.5f, 1.0f, 0.302f, 0.310f, 0.9f);
      }
    }
  } else {
    // Hora (ou nada) a esquerda; liga e times a direita.
    float tx = x, tw;
    if (j->inicio) {
      time_t t = j->inicio;
      struct tm l;
      char hh[8], dia[32];
      TxtLinha th, td;
      localtime_r(&t, &l);
      snprintf(hh, sizeof hh, "%02d:%02d", l.tm_hour, l.tm_min);
      if (diaLocal(t, 0)) snprintf(dia, sizeof dia, "%s", i18n("Hoje"));
      else if (diaLocal(t, 1)) snprintf(dia, sizeof dia, "%s", i18n("Amanhã"));
      else strftime(dia, sizeof dia, "%d/%m", &l);
      th = txt_linha(TXT_G26B, hh, TX);
      td = txt_linha_corta(TXT_G18M, dia, TX, 96.0f);
      txt_desenhar(th, x, r.y + r.h * 0.5f - (th.h + 2 + td.h) * 0.5f);
      txt_desenhar_alpha(td, x + (th.w - td.w) * 0.5f, r.y + r.h * 0.5f - (th.h + 2 + td.h) * 0.5f + th.h + 2, 0.55f);
      tx = x + (th.w > 92.0f ? th.w : 92.0f) + 22.0f;
      gfx_cor((GfxRect){ tx - 12.0f, r.y + 26.0f, 1.0f, r.h - 52.0f }, 0, 1, 1, 1, 0.10f);
    } else if (j->status == JG_ST_FIM || (j->status == JG_ST_INICIO && j->statusTxt[0])) {
      // Sem hora: o que o addon disse vai no alto.
      char q[64];
      quando(j, q, sizeof q);
      if (q[0]) { snprintf(m, sizeof m, "%s", q); }
    }
    tw = r.x + r.w - 24.0f - tx;
    if (m[0]) txt_desenhar_alpha(txt_linha_corta_cru(TXT_G18M, m, TX, tw), tx, r.y + 20.0f, 0.62f);
    if (lados) {
      linhaTime(ta, tx, r.y + 58.0f, 36.0f, tw, TXT_ILHA_ITEM, 1.0f);
      linhaTime(tb, tx, r.y + 58.0f + 46.0f, 36.0f, tw, TXT_ILHA_ITEM, 1.0f);
    } else txt_desenhar(txt_linha_corta_cru(TXT_ILHA_ITEM, ta, TX, tw), tx, r.y + 80.0f);
    txt_desenhar_alpha(txt_linha_corta(TXT_G18M, rod, TX, tw), tx, r.y + r.h - 42.0f, 0.55f);
  }
}

// Um cartao com foco: cresce e sobe (gfx_transformar), luz que passa.
static void cartaoComFoco(GfxRect r, const JgJogo *j, int s, int focado) {
  float f = focado ? focoT : 0.0f, raio = 27.0f;
  int escala = f > 0.0f && !poucoEfeito() && !gfx_transformado();
  if (focado) focoCartaoDesenhar((GfxRect){ r.x - r.w * FOCO_ESCALA * 0.5f * f, r.y - FOCO_SOBE * f, r.w * (1.0f + FOCO_ESCALA * f),
                                            r.h * (1.0f + FOCO_ESCALA * f) }, raio, f);
  if (escala) gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, 1.0f + FOCO_ESCALA * f, 0.0f, -FOCO_SOBE * f);
  cartao(r, j, s, f);
  // A luz que passa uma vez no cartao novo (revela_varre: nao com a tecla presa).
  if (focado && !poucoEfeito()) {
    float v = revela_varre(&luz, focoChave, agoraQ);
    if (v > 0.0f) {
      float p = 1.0f - v / NV_VARRE_INICIO;
      gfx_luz_canto(r, raio / r.h, -0.3f * r.w + 1.6f * r.w * p, r.h * 0.5f, r.h * 0.95f, 1, 1, 1, 0.16f * (1.0f - p));
    }
  }
  if (escala) gfx_sem_transformar();
}

// Cascata: a opacidade e o quanto falta subir da fileira `ordem`, coluna `col`.
static float entra(int ordem, int col, float *dy) {
  float a = revela_entra(entraEm, (float)ordem * NV_ENTRA_FIL_MS + (float)(col < NV_ENTRA_MAX_COL ? col : NV_ENTRA_MAX_COL) * NV_ENTRA_PASSO_MS,
                         agoraQ);
  if (dy) *dy = (1.0f - a) * NV_ENTRA_DY;
  return a;
}

static void desenharPainel(int ativo) {
  float x0 = xConteudo(), clipY = TOPO + chipH() + 12.0f, og = gfx_opacidade_grupo, dy;
  int lidos = 0, total = 0, pronto = jogos_andamento(&lidos, &total), ordem = 1;
  if (entraEm && revela_onda_fim(entraEm, agoraQ)) entraEm = 0;
  gfx_opacidade_grupo = og * entra(0, 0, &dy);
  desenharFiltros(TOPO + dy, ativo);
  gfx_opacidade_grupo = og;
  if (!nLista) {
    const char *m = !pronto ? NULL : !total ? "Nenhum addon instalado."
                  : "Nenhum addon listou jogos agora. Instale um addon de esportes ao vivo.";
    char ler[96];
    if (!pronto) { snprintf(ler, sizeof ler, i18n("Lendo os addons… %d de %d"), lidos, total); m = ler; }
    else m = i18n(m);
    txt_desenhar_alpha(txt_linha_corta(TXT_DET_META, m, TX, xFim() - x0), x0, destY() + 20.0f, 0.62f);
    return;
  }
  clipPagina = clipY;
  gfx_recorte(0, clipY, NV_TELA_W, NV_TELA_H - clipY);
  if (destaque >= 0) {
    float y = yFileira(R_DESTAQUE) - rolarY;
    gfx_opacidade_grupo = og * entra(ordem++, 0, &dy);
    if (y + alturaHero() > clipY && y < NV_TELA_H) desenharDestaque(y - destY() + dy, ativo);
    gfx_opacidade_grupo = og;
  }
  for (int s = 0; s < SEC_N; s++) {
    float y = yFileira(R_SEC + s) - rolarY, h = alturaCartao(s), cw = cartaoW();
    int foco = -1, ord;
    GfxRect clip;
    if (!nSec[s]) continue;
    ord = ordem++;
    if (y + SEC_TIT + h < clipY || y > NV_TELA_H) continue;
    gfx_opacidade_grupo = og * entra(ord, 0, &dy);
    { char t[96];
      TxtLinha tl;
      snprintf(t, sizeof t, "%s  ·  %d", i18n(SEC_NOME[s]), nSec[s]);
      tl = txt_linha_corta(TXT_ROW_TITULO, t, TX, xFim() - x0 - 24.0f);
      if (s == SEC_VIVO) {
        pontoVivo(x0 + 6.0f, y + dy + tl.h * 0.5f, 12.0f, 1.0f, 0.302f, 0.310f);
        txt_desenhar(tl, x0 + 24.0f, y + dy);
      } else txt_desenhar(tl, x0, y + dy); }
    gfx_opacidade_grupo = og;
    // O recorte deixa o cartao crescido, o contorno e a sombra inteiros (o
    // primeiro cartao era cortado na borda esquerda).
    clip = (GfxRect){ x0 - 8.0f, y + SEC_TIT - 30.0f, xFim() - x0 + 52.0f, h + 76.0f };
    if (clip.y < clipY) { clip.h -= clipY - clip.y; clip.y = clipY; }
    if (clip.h <= 0.0f) continue;
    gfx_recorte(clip.x, clip.y, clip.w, clip.h);
    for (int k = 0, col = 0; k < nSec[s]; k++) {
      GfxRect r = { x0 + (float)k * (cw + CARD_GAP) - rolarX[s], y + SEC_TIT, cw, h };
      if (r.x + r.w < clip.x) continue;
      if (r.x > clip.x + clip.w) break;
      if (ativo) alvo(r, clip, ptCartao, NULL, s, k);
      if (ativo && fileira == R_SEC + s && k == focoCartao[s]) { foco = k; col++; continue; }
      gfx_opacidade_grupo = og * entra(ord, col++, &dy);
      r.y += dy;
      cartaoComFoco(r, &lista[sec[s][k]], s, 0);
      gfx_opacidade_grupo = og;
    }
    // O cartao em foco por ultimo: a sombra e o contorno por cima dos vizinhos.
    if (foco >= 0) {
      GfxRect r = { x0 + (float)foco * (cw + CARD_GAP) - rolarX[s], y + SEC_TIT, cw, h };
      gfx_opacidade_grupo = og * entra(ord, 0, &dy);
      r.y += dy;
      cartaoComFoco(r, &lista[sec[s][foco]], s, 1);
      gfx_opacidade_grupo = og;
    }
    gfx_recorte(0, clipY, NV_TELA_W, NV_TELA_H - clipY);
  }
  gfx_sem_recorte();
}

// --- painel de links -------------------------------------------------------------
// O anel do pulo automatico: um arco que se esvazia em 8 s, parado com
// animacoes reduzidas.
static void anelPulo(float x, float y, float d) {
  float ar, ag, ab, k = 1.0f;
  ajustes_acento(&ar, &ag, &ab);
  gfx_anel((GfxRect){ x, y, d, d }, 0.5f, 4.0f, 1, 1, 1, 0.15f);
  if (!reduz()) k = 1.0f - (float)(agoraQ % 8000u) / 8000.0f;
  gfx_arco((GfxRect){ x, y, d, d }, 4.0f, 0.0f, k, ar, ag, ab, 1.0f);
}
// O bloco do pulo automatico (anel + duas linhas). Devolve a altura.
static float blocoPulo(float x, float y, float maxW, float a) {
  TxtLinha t1 = txt_linha_corta(TXT_G21B, i18n("Pulo automático ligado"), TX, maxW - 120.0f);
  TxtLinha t2 = txt_linha_corta(TXT_G18M, i18n("Se um link parar, o próximo da lista entra sozinho."), TX, maxW - 120.0f);
  float w = 30.0f + 60.0f + 20.0f + (t1.w > t2.w ? t1.w : t2.w) + 30.0f, h = 96.0f;
  GfxRect r = { x, y, w > maxW ? maxW : w, h };
  float og = gfx_opacidade_grupo;
  gfx_opacidade_grupo = og * a;
  ajustes_ui_neutro(r, 24.0f, 0.07f);
  anelPulo(x + 27.0f, y + 18.0f, 60.0f);
  txt_desenhar(t1, x + 110.0f, y + h * 0.5f - t1.h - 1.0f);
  txt_desenhar_alpha(t2, x + 110.0f, y + h * 0.5f + 3.0f, 0.66f);
  gfx_opacidade_grupo = og;
  return h;
}
// A coluna do jogo a esquerda do painel (TV).
static void colunaJogo(const JgJogo *j, float x, float w, float a, float dy) {
  char m[160], ta[160], tb[160], t[160];
  float y = 210.0f + dy, og = gfx_opacidade_grupo;
  int nl = 0, nAd = 0;
  if (mcColuna(x, w, a, dy)) return;   // a central da partida (jogo da ESPN)
  if (a <= 0.01f || !j) return;
  gfx_opacidade_grupo = og * a;
  seloEstado(j, x, y + 18.0f, 1);
  y += 36.0f + 22.0f;
  metaJogo(j, m, sizeof m);
  if (m[0]) { TxtLinha tm = txt_linha_corta_cru(TXT_V2_24, m, 201, 212, 225, 255, w); txt_desenhar(tm, x, y); y += tm.h + 20.0f; }
  if (ladosVisiveis(j->titulo, ta, tb, sizeof ta)) {
    TxtLinha la = txt_linha_corta_cru(TXT_V2_TIT, ta, TX, w), vs = txt_linha(TXT_G30B, "vs", TX);
    TxtLinha lb = txt_linha_corta_cru(TXT_V2_TIT, tb, TX, w - vs.w - 16.0f);
    txt_desenhar(la, x, y); y += la.h + 4.0f;
    txt_desenhar_alpha(vs, x, y + (lb.h - vs.h) * 0.5f, 0.5f);
    txt_desenhar(lb, x + vs.w + 16.0f, y); y += lb.h + 22.0f;
  } else { TxtLinha la = txt_linha_corta_cru(TXT_V2_TIT, ta, TX, w); txt_desenhar(la, x, y); y += la.h + 22.0f; }
  for (int i = 0; i < nLinhas; i++) {
    int novo = 1;
    nl += linhas[i].tipo == JG_LINHA_LINK;
    for (int k = 0; k < i; k++) if (!strcmp(linhas[k].addon, linhas[i].addon)) { novo = 0; break; }
    nAd += novo;
  }
  if (nl) {
    snprintf(t, sizeof t, i18n("%d links de %d addons"), nl, nAd);
    txt_desenhar_alpha(txt_linha_corta(TXT_V2_24, t, TX, w), x, y, 0.7f); y += 34.0f;
    txt_desenhar_alpha(txt_linha_corta(TXT_V2_24, i18n("Links iguais aparecem uma vez só."), TX, w), x, y, 0.55f);
    y += 34.0f;
  }
  gfx_opacidade_grupo = og;
  blocoPulo(x, y + 26.0f, w, a);
}
// O cabecalho do jogo DENTRO da folha (telefone, tela estreita).
static void cabecalhoFolha(const JgJogo *j, float x, float y, float w, int ativo, GfxRect clip) {
  char m[160], ta[160], tb[160], t[340];
  float sx = x + 72.0f;
  // Voltar: o chevron (o BACK do controle faz o mesmo).
  { GfxRect b = { x, y + 4.0f, 56.0f, 56.0f };
    ajustes_ui_neutro(b, 28.0f, 0.08f);
    gfx_icone((GfxRect){ b.x + 14.0f, b.y + 14.0f, 28.0f, 28.0f }, "aj_chevron-left", 0.953f, 0.949f, 0.937f, 0.9f);
    if (ativo) alvo(b, clip, NULL, ptFechar, 0, 0); }
  if (j) {
    float ws = seloEstado(j, sx, y + 32.0f, 1);
    if (ws > 0.0f) sx += ws + 14.0f;
    metaJogo(j, m, sizeof m);
    // No alto da tela (folha deitada) a linha acaba antes do relogio.
    { float fim = y < NV_CHROME_TOP + NV_CHROME_H && xRelogio() < x + w ? xRelogio() : x + w;
      if (m[0] && fim - sx > 80.0f) {
        TxtLinha tm = txt_linha_corta_cru(TXT_G21B, m, 201, 212, 225, 255, fim - sx);
        txt_desenhar(tm, sx, y + 32.0f - tm.h * 0.5f);
      } }
    if (ladosVisiveis(j->titulo, ta, tb, sizeof ta)) snprintf(t, sizeof t, "%s  vs  %s", ta, tb);
    else snprintf(t, sizeof t, "%s", ta);
    txt_desenhar(txt_linha_corta_cru(TXT_G30B, t, TX, w), x, y + 76.0f);
  }
  blocoPulo(x, y + 136.0f, w, 1.0f);
}

static void linhaLink(GfxRect ln, const JgLinha *a, int num, int focado) {
  float x = ln.x + 20.0f, yc = ln.y + ln.h * 0.5f, dir = ln.x + ln.w - 20.0f, raio = 20.0f;
  char baixo[300], qa[16], n[8];
  const char *cima = a->tipo == JG_LINHA_LINK ? a->rotulo : a->addon;
  TxtLinha tn, tt;
  int tocando = num - 1 == mcTocVis;
  float ar_, ag, ab;
  ajustes_acento(&ar_, &ag, &ab);
  if (focado) {
    if (!gfx_efeitos_minimos())
      gfx_rect((GfxRect){ ln.x - 12.0f, ln.y + 8.0f, ln.w + 24.0f, ln.h + 22.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.38f);
    ajustes_ui_neutro(ln, raio, 0.16f);
    gfx_anel(ln, raio / ln.h, 2.5f, 1, 1, 1, 0.85f);
  } else if (tocando) {
    // A linha que toca no mini player (mockup: contorno e fundo na cor de destaque).
    gfx_cor(ln, raio / ln.h, ar_, ag, ab, 0.10f);
    gfx_anel(ln, raio / ln.h, 2.0f, ar_, ag, ab, 1.0f);
  } else gfx_cor(ln, raio / ln.h, 1, 1, 1, 0.04f);
  // Numero na ordem da lista (a do pulo automatico).
  snprintf(n, sizeof n, "%d", num);
  { TxtLinha tq = txt_linha(TXT_G16B, n, TX); txt_desenhar_alpha(tq, x, yc - tq.h * 0.5f, 0.5f); }
  x += 42.0f;
  // A direita: velocidade (Rapido/Bom/Lento), selo da qualidade (4K/1080p/720p/HD/SD), idioma e falha recente.
  if (a->tipo == JG_LINHA_LINK) {
    // Velocidade: as 3 barras do mockup (3 Rapido, 2 Bom, 1 Lento, vazias sem medida) e o rotulo.
    { int medido = a->velMs > 0 || a->velMs == -1;
      int barras = !medido ? 0 : (a->velMs > 0 && a->velMs < 400) ? 3 : (a->velMs >= 400 && a->velMs < 1000) ? 2 : 1;
      int vr = barras == 3 ? 61 : barras == 2 ? 96 : 245;
      int vg = barras == 3 ? 220 : barras == 2 ? 165 : 158;
      int vb = barras == 3 ? 151 : barras == 2 ? 250 : 11;
      float bx0;
      if (medido) {
        const char *vs = barras == 3 ? i18n("Rápido") : barras == 2 ? i18n("Bom") : i18n("Lento");
        TxtLinha tv = txt_linha(TXT_G16B, vs, vr, vg, vb, 255);
        dir -= tv.w;
        txt_desenhar(tv, dir, yc - tv.h * 0.5f);
        dir -= 10.0f;
      }
      bx0 = dir - 21.0f;
      for (int k = 0; k < 3; k++) {
        float hb = 8.0f + 5.0f * (float)k;
        int cheia = k < barras;
        gfx_cor((GfxRect){ bx0 + 8.0f * (float)k, yc + 9.0f - hb, 5.0f, hb }, 0.3f,
                cheia ? vr / 255.0f : 1.0f, cheia ? vg / 255.0f : 1.0f, cheia ? vb / 255.0f : 1.0f, cheia ? 1.0f : 0.15f);
      }
      dir = bx0 - 16.0f; }
    {
      int qs = qualidadeLinkScore(a, qa, sizeof qa);
      if (qa[0]) { dir -= larguraSelo(qa); selo(qa, dir, yc, qs >= 5); dir -= 14.0f; }
    }
    if (tocando) {
      TxtLinha tp = txt_linha(TXT_G14B, i18n("TOCANDO"), 255, 255, 255, 255);
      GfxRect b = { dir - tp.w - 24.0f, yc - 15.0f, tp.w + 24.0f, 30.0f };
      gfx_cor(b, 0.5f, ar_, ag, ab, 1.0f);
      txt_desenhar(tp, b.x + 12.0f, yc - tp.h * 0.5f);
      dir = b.x - 14.0f;
    }
    if (a->idioma[0]) { TxtLinha ti = txt_linha_corta(TXT_G18M, a->idioma, TX, 150.0f);
                        dir -= ti.w; txt_desenhar_alpha(ti, dir, yc - ti.h * 0.5f, 0.6f); dir -= 16.0f; }
    if (a->falhou) {
      TxtLinha tf = txt_linha_corta(TXT_G18M, i18n("Falhou há pouco"), 242, 194, 48, 255, 200.0f);
      dir -= tf.w; txt_desenhar(tf, dir, yc - tf.h * 0.5f);
      gfx_cor((GfxRect){ dir - 20.0f, yc - 6.0f, 12.0f, 12.0f }, 0.5f, 0.949f, 0.761f, 0.188f, 1.0f);
      dir -= 36.0f;
    }
    // Detalhe que e so uma URL ("https://sports.highfly.to/eyJ...", TCL 22/12/2026) nao vai para a tela.
    { const char *det = strncmp(a->detalhe, "http", 4) ? a->detalhe : "";
      if ((ordemMelhor || a->outro) && a->addon[0])
        snprintf(baixo, sizeof baixo, "%s%s%s", a->addon, det[0] ? " \xc2\xb7 " : "", det);
      else
        snprintf(baixo, sizeof baixo, "%s", det); }
  } else snprintf(baixo, sizeof baixo, "%s", a->tipo == JG_LINHA_BUSCANDO ? i18n("Buscando links…") : a->rotulo);
  if (dir - x < 60.0f) dir = x + 60.0f;
  tn = txt_linha_corta_cru(mcTemAbas() ? TXT_G20B : TXT_ILHA_ITEM, cima, TX, dir - x);
  if (baixo[0]) {
    tt = txt_linha_corta_cru(mcTemAbas() ? TXT_G16B : TXT_G18M, baixo, TX, dir - x);
    txt_desenhar(tn, x, yc - (tn.h + 3 + tt.h) * 0.5f);
    txt_desenhar_alpha(tt, x, yc - (tn.h + 3 + tt.h) * 0.5f + tn.h + 3, 0.6f);
  } else txt_desenhar(tn, x, yc - tn.h * 0.5f);
}

static void desenharJogo(void) {
  PainelL P = painelLayout();
  int ij = jogoIndice(jogoId), nl = 0, busca = 0;
  const JgJogo *j = ij >= 0 ? &lista[ij] : esperaLinks ? &esperaCab : NULL;
  float og = gfx_opacidade_grupo, W = NV_TELA_W, H = NV_TELA_H, e = P.e;
  GfxRect tela = { 0, 0, W, H };
  // Atras: toque fora do painel (folha em pe) fecha; o painel absorve o resto.
  if (!fechando) {
    if (!P.lado && P.p.y > 8.0f) alvo((GfxRect){ 0, 0, W, P.p.y }, tela, NULL, ptFechar, 0, 0);
    if (P.lado) alvo((GfxRect){ 0, 0, P.p.x, H }, tela, NULL, ptFechar, 0, 0);
    ponteiro_alvo(P.p.x, P.p.y, P.p.w, P.p.h, NULL, NULL, 0, 0);
  }
  // Fundo fosco escuro em tela cheia: esconde o hub atras sem vazar texto.
  // Aberto de vez nao ha hub atras (desenhar_): o veu sai opaco, sem o vidro.
  if (e < 0.999f) {
    if (!gfx_efeitos_minimos() && ajustes_vidro())
      gfx_vidro_folha(tela, 0.0f, e);
    gfx_cor(tela, 0.0f, 0.035f, 0.047f, 0.070f, 0.88f * e);
  } else gfx_cor(tela, 0.0f, 0.035f, 0.047f, 0.070f, 1.0f);
  // O jogo a esquerda (TV larga): sobe e aparece com o painel.
  if (P.lado && !qdTelaCheia()) colunaJogo(j, xConteudo(), P.p.x - xConteudo() - 56.0f, e, (1.0f - e) * 20.0f);
  // O painel: superficie fosca escura com borda fina de vidro.
  { GfxRect r = P.p;
    if (P.lado) { r.y -= 40.0f; r.h += 80.0f; r.w += 40.0f; } else r.h += 40.0f;
    gfx_opacidade_grupo = og * (poucoEfeito() ? e : 1.0f);
    gfx_cor(r, P.lado ? 0.0f : 32.0f / r.h, 0.050f, 0.064f, 0.092f, 0.96f);
    if (P.lado) gfx_cor((GfxRect){ P.p.x, 0.0f, 1.5f, H }, 0.0f, 1.0f, 1.0f, 1.0f, 0.10f);
    else gfx_anel(r, 32.0f / r.h, 1.5f, 1.0f, 1.0f, 1.0f, 0.12f);
    if (!poucoEfeito()) gfx_luz_canto(r, 36.0f / r.h, 0.0f, 0.0f, r.h * 0.5f, 1, 1, 1, 0.04f); }
  { float pad = P.lado ? 36.0f : 40.0f, x = P.p.x + pad, w = P.p.w - 2.0f * pad, y = P.p.y + (P.lado ? 30.0f : 24.0f);
    char t[64];
    GfxRect clipP = P.p;
    float recuo = 0.0f;   // a quadra (arena_quadra.inc) troca o cabecalho grande por um de uma linha
    if (qdCompacto()) recuo = qdCabecalho(x, y, w, clipP);
    else if (!P.lado || W - P.p.w - xConteudo() < 360.0f) { cabecalhoFolha(j, x, y, w, !fechando, clipP); y += cabecalhoFolhaH(); }
    // CENTRAL DA PARTIDA: as abas; fora de Links, o conteudo da aba no lugar da lista.
    if (mcTemAbas()) {
      mcAbasDesenhar(x + recuo, y, limCabecalho(y, chipH(), x + w * (recuo > 0.0f || qdCompacto() ? 0.60f : 1.0f)) - x - recuo, clipP);
      y += mcAbasH();
      if (mcAbaValida() != MC_LINKS) {
        mcConteudo((GfxRect){ x, y, w, P.p.y + P.p.h - 24.0f - y }, clipP);
        gfx_opacidade_grupo = og;
        return;
      }
    }
    for (int i = 0; i < nLinhas; i++) { nl += linhas[i].tipo == JG_LINHA_LINK; busca |= linhas[i].tipo == JG_LINHA_BUSCANDO; }
    // CENTRAL: so as pilulas de ordem no comeco da fileira (os filtros seguem nela).
    if (mcTemAbas()) {
      float hOrd = chipH(), w1 = botao_largura(i18n("Melhores primeiro"), NULL, ordemMelhor), w2 = botao_largura(i18n("Por addon"), NULL, !ordemMelhor);
      GfxRect r1 = { x, P.yLF, w1, hOrd }, r2 = { x + w1 + 10.0f, P.yLF, w2, hOrd };
      botao_pilula(r1, i18n("Melhores primeiro"), NULL, coluna == -1 && focoOrdem == 0 ? 1.0f : 0.0f, ordemMelhor, 0, 1.0f);
      botao_pilula(r2, i18n("Por addon"), NULL, coluna == -1 && focoOrdem == 1 ? 1.0f : 0.0f, !ordemMelhor, 0, 1.0f);
      if (!fechando) { alvo(r1, clipP, NULL, ptOrdem, 1, 0); alvo(r2, clipP, NULL, ptOrdem, 0, 0); }
    } else
    // "Todos os links  51" + seletor [Melhores primeiro | Por addon]
    { float hOrd = chipH(), wOrd1 = botao_largura(i18n("Melhores primeiro"), NULL, ordemMelhor), wOrd2 = botao_largura(i18n("Por addon"), NULL, !ordemMelhor);
      float totOrd = wOrd1 + 10.0f + wOrd2;
      // A linha inteira para antes da ilha (titulo e pilulas): limCabecalho.
      float limDir = limCabecalho(y, hOrd + 10.0f, x + w);
      {
        int emBaixo = ordemEmBaixo(x, w, y);
        float tw = (!emBaixo ? limDir - x - totOrd - 70.0f : limDir - x - 70.0f);
        if (tw < 120.0f) tw = 120.0f;
        // Jogo da Arena sem par: "Buscando" so enquanto os addons ainda estao
        // sendo lidos. Lidos todos sem o jogo (Sports+ no Globe, 21/12/2026), o
        // titulo ficava "Buscando links…" para sempre e parecia travado.
        int lidosJ = 0, totalJ = 0, prontoJ = jogos_andamento(&lidosJ, &totalJ);
        TxtLinha tt = txt_linha_corta(TXT_V2_MENU_B, i18n(nl ? "Todos os links" : (busca || (esperaLinks && !prontoJ)) ? "Buscando links…" : "Onde assistir"), TX, tw);
        txt_desenhar(tt, x, y);
        if (nl) { snprintf(t, sizeof t, "%d", nl);
                  TxtLinha tn = txt_linha(TXT_G21B, t, TX);
                  txt_desenhar_alpha(tn, x + tt.w + 14.0f, y + tt.h - tn.h - 3.0f, 0.5f); }
        {
          // Ao lado do titulo, a direita (antes da ilha); sem lugar, numa linha
          // propria embaixo dele, a esquerda (a ilha fica a direita).
          float ox = emBaixo ? x : limDir - totOrd, oy = emBaixo ? y + ORDEM_LINHA2_DY : y + (tt.h - hOrd) * 0.5f;
          GfxRect r1 = { ox, oy, wOrd1, hOrd }, r2 = { ox + wOrd1 + 10.0f, oy, wOrd2, hOrd };
          botao_pilula(r1, i18n("Melhores primeiro"), NULL, coluna == -1 && focoOrdem == 0 ? 1.0f : 0.0f, ordemMelhor, 0, 1.0f);
          botao_pilula(r2, i18n("Por addon"), NULL, coluna == -1 && focoOrdem == 1 ? 1.0f : 0.0f, !ordemMelhor, 0, 1.0f);
          if (!fechando) {
            alvo(r1, clipP, NULL, ptOrdem, 1, 0);
            alvo(r2, clipP, NULL, ptOrdem, 0, 0);
          }
        }
      } }
    // Filtros dos links (so com o que existe), numa fileira que rola.
    if (nLfs > 1) {
      float pos = 0.0f, ini = 0.0f, fim = 0.0f, cx, h = chipH(), tot;
      GfxRect clip = { P.xLF - 12.0f, P.yLF - 14.0f, P.wLF + 24.0f, h + 32.0f };
      for (int k = 0; k < nLfs; k++) {
        char rot[96]; float bw;
        rotuloLF(k, rot, sizeof rot);
        bw = botao_largura(rot, NULL, k == lfiltro);
        if (k == focoLF) { ini = pos; fim = pos + bw; }
        pos += bw + 10.0f;
      }
      tot = pos - 10.0f;
      if (!livreLF) { if (fim - rolarLF > P.wLF) rolarLF = fim - P.wLF; if (ini < rolarLF) rolarLF = ini; }
      rolarLF = limita(rolarLF, 0.0f, tot - P.wLF > 0.0f ? tot - P.wLF : 0.0f);
      cx = P.xLF - rolarLF;
      gfx_recorte(clip.x, clip.y, clip.w, clip.h);
      for (int k = 0; k < nLfs; k++) {
        char rot[96]; float bw;
        rotuloLF(k, rot, sizeof rot);
        bw = botao_largura(rot, NULL, k == lfiltro);
        botao_pilula((GfxRect){ cx, P.yLF, bw, h }, rot, NULL, coluna == 0 && k == focoLF ? 1.0f : 0.0f, k == lfiltro, 0, 1.0f);
        if (!fechando) alvo((GfxRect){ cx, P.yLF, bw, h }, clip, ptLF, NULL, k, 0);
        cx += bw + 10.0f;
      }
      gfx_sem_recorte();
    }
    // Todos os links, por addon, entrando em cascata.
    { float top = P.topoLista, yy = 0.0f, lh = linhaH();
      GfxRect clip = { P.xLista - 24.0f, top, P.wLista + 48.0f, P.fimLista - top };
      int ordem = 0;
      gfx_recorte(clip.x, clip.y, clip.w, clip.h);
      for (int i = 0; i < nVis; i++) {
        const JgLinha *l = &linhas[vis[i]];
        float ys = top + yy - rolarLista, a = 1.0f, sobe = 0.0f;
        int visivel;
        int cab = cabecalhoAntes(i);
        if (cab == 3) {
          // Faixa de qualidade: "1080P" na cor de destaque (a primeira, a melhor
          // para esta TV) e a contagem da faixa.
          if (ys + GRUPO_H > top && ys < P.fimLista) {
            char q[16], up[24], g[64];
            int cont = 0, nv = nivelQualidade(l);
            float ar_, ag, ab;
            for (int k = i; k < nVis && !linhas[vis[k]].outro && nivelQualidade(&linhas[vis[k]]) == nv; k++) cont++;
            qualidadeLinkScore(l, q, sizeof q);
            if (q[0]) idioma_maiusc(up, sizeof up, q); else snprintf(up, sizeof up, "%s", i18n("Qualidade desconhecida"));
            if (i == 0) snprintf(g, sizeof g, "%s", i18n("Melhor para esta TV"));
            else snprintf(g, sizeof g, i18n("%d links"), cont);
            if (painelEm) { a = revela_entra(painelEm, (float)(ordem < 12 ? ordem : 12) * NV_ENTRA_PASSO_MS + 120.0f, agoraQ); sobe = (1.0f - a) * 20.0f; }
            ordem++;
            gfx_opacidade_grupo = og * a;
            ajustes_acento(&ar_, &ag, &ab);
            { TxtLinha ta = i == 0 ? txt_linha(TXT_G18M, up, (int)(ar_ * 255), (int)(ag * 255), (int)(ab * 255), 255)
                                   : txt_linha(TXT_G18M, up, 120, 170, 250, 255);
              TxtLinha tc = txt_linha_corta(TXT_G16B, g, 169, 182, 198, 255, P.wLista - ta.w - 60.0f);
              txt_desenhar(ta, P.xLista + 12.0f, ys + 18.0f + sobe + (30.0f - ta.h) * 0.5f);
              txt_desenhar(tc, P.xLista + 12.0f + ta.w + 14.0f, ys + 18.0f + sobe + (30.0f - tc.h) * 0.5f); }
            gfx_opacidade_grupo = og;
          }
          yy += GRUPO_H;
          ys = top + yy - rolarLista;
        } else if (cab == 2) {
          // "Outros canais  N": sem escudo, mais apagado que o de um addon.
          if (ys + GRUPO_H > top && ys < P.fimLista) {
            char g[16];
            if (painelEm) { a = revela_entra(painelEm, (float)(ordem < 12 ? ordem : 12) * NV_ENTRA_PASSO_MS + 120.0f, agoraQ); sobe = (1.0f - a) * 20.0f; }
            ordem++;
            gfx_opacidade_grupo = og * a;
            snprintf(g, sizeof g, "%d", nVis - i);
            gfx_cor((GfxRect){ P.xLista + 12.0f, ys + 10.0f + sobe, P.wLista - 24.0f, 1.0f }, 0.0f, 1.0f, 1.0f, 1.0f, 0.10f);
            { TxtLinha ta = txt_linha_corta(TXT_G21B, i18n("Outros canais"), 201, 212, 225, 255, P.wLista - 120.0f);
              TxtLinha tc = txt_linha(TXT_G18M, g, TX);
              txt_desenhar_alpha(ta, P.xLista + 12.0f, ys + 14.0f + sobe + (33.0f - ta.h) * 0.5f, 0.8f);
              txt_desenhar_alpha(tc, P.xLista + 12.0f + ta.w + 12.0f, ys + 14.0f + sobe + (33.0f - tc.h) * 0.5f, 0.5f); }
            gfx_opacidade_grupo = og;
          }
          yy += GRUPO_H;
          ys = top + yy - rolarLista;
        } else if (cab == 1) {
          char g[120], ini[8];
          int cont = 0;
          for (int k = i; k < nVis && !linhas[vis[k]].outro && !strcmp(linhas[vis[k]].addon, l->addon); k++) cont += linhas[vis[k]].tipo == JG_LINHA_LINK;
          if (ys + GRUPO_H > top && ys < P.fimLista) {
            float r, gg, b;
            if (painelEm) { a = revela_entra(painelEm, (float)(ordem < 12 ? ordem : 12) * NV_ENTRA_PASSO_MS + 120.0f, agoraQ); sobe = (1.0f - a) * 20.0f; }
            ordem++;
            gfx_opacidade_grupo = og * a;
            jogos_iniciais(l->addon, ini, sizeof ini);
            ini[1] = 0;
            corTime(l->addon, &r, &gg, &b);
            gfx_cor((GfxRect){ P.xLista + 12.0f, ys + 14.0f + sobe, 33.0f, 33.0f }, 10.0f / 33.0f, r, gg, b, 1.0f);
            { TxtLinha ti = txt_linha(TXT_G16B, ini, 255, 255, 255, 255);
              txt_desenhar(ti, P.xLista + 12.0f + (33.0f - ti.w) * 0.5f, ys + 14.0f + sobe + (33.0f - ti.h) * 0.5f); }
            if (cont) snprintf(g, sizeof g, "%d", cont); else g[0] = 0;
            { TxtLinha ta = txt_linha_corta_cru(TXT_G21B, l->addon, 201, 212, 225, 255, P.wLista - 160.0f);
              txt_desenhar(ta, P.xLista + 60.0f, ys + 14.0f + sobe + (33.0f - ta.h) * 0.5f);
              if (g[0]) { TxtLinha tc = txt_linha(TXT_G18M, g, TX);
                          txt_desenhar_alpha(tc, P.xLista + 60.0f + ta.w + 12.0f, ys + 14.0f + sobe + (33.0f - tc.h) * 0.5f, 0.5f); } }
            gfx_opacidade_grupo = og;
          }
          yy += GRUPO_H;
          ys = top + yy - rolarLista;
        }
        visivel = ys + lh >= top && ys <= P.fimLista;
        if (visivel) {
          GfxRect ln = { P.xLista, ys, P.wLista, lh };
          a = 1.0f; sobe = 0.0f;
          if (painelEm) { a = revela_entra(painelEm, (float)(ordem < 12 ? ordem : 12) * NV_ENTRA_PASSO_MS + 120.0f, agoraQ); sobe = (1.0f - a) * 20.0f; }
          ordem++;
          if (!fechando) alvo(ln, clip, ptLinha, NULL, i, 0);
          ln.y += sobe;
          gfx_opacidade_grupo = og * a;
          linhaLink(ln, l, i + 1, coluna == 1 && i == focoLinha);
          gfx_opacidade_grupo = og;
        }
        yy += lh + LINHA_GAP;
      }
      gfx_sem_recorte();
      if (painelEm && revela_onda_fim(painelEm, agoraQ - 600u)) painelEm = 0;
      if (!nVis) {
        // Lista vazia: procurando (links chegando, ou o jogo da Arena ainda sem
        // par com os addons lidos ate aqui), ou o fim da busca com o botao para
        // a aba Add-ons.
        int lidos = 0, total = 0, pronto = jogos_andamento(&lidos, &total);
        int procura = busca || (esperaLinks && !pronto);
        float ty = top + 8.0f;
        TxtLinha tv = txt_linha_corta(TXT_V2_24, i18n(procura ? "Buscando links…" : "Nenhum link agora"), TX, P.wLista - 40.0f);
        txt_desenhar_alpha(tv, P.xLista + 20.0f, ty, 0.6f);
        ty += (float)tv.h + 16.0f;
        if (!pronto && total > 0) {
          char st[96];
          snprintf(st, sizeof st, i18n("Lendo os addons… %d de %d"), lidos, total);
          txt_desenhar_alpha(txt_linha_corta(TXT_G18M, st, TX, P.wLista - 40.0f), P.xLista + 20.0f, ty, 0.5f);
        } else if (semLinksBotao()) {
          const char *rb = i18n("Add-ons");
          float bw = botao_largura(rb, NULL, 1), bh = botaoH();
          GfxRect rbt = { P.xLista + 20.0f, ty, bw, bh };
          if (bw > P.wLista - 40.0f) rbt.w = P.wLista - 40.0f;
          botao_pilula(rbt, rb, NULL, coluna >= 0 ? 1.0f : 0.0f, 1, 0, 1.0f);
          if (!fechando) alvo(rbt, clip, NULL, ptIrAddons, 0, 0);
        }
      } } }
  gfx_opacidade_grupo = og;
}

// --- Legacy Arena (step 5) -----------------------------------------------------
#include "arena_ui.inc"
#include "arena_central.inc"
#include "arena_quadra.inc"

int jogosui_pediu_canal(ArCanal *out) {
  if (!arTemPedidoCanal) return 0;
  arTemPedidoCanal = 0;
  if (out) *out = arPedidoCanal;
  return 1;
}
int jogosui_pediu_highlights(char *out, size_t n) {
  if (!arPedidoHighlights[0]) return 0;
  if (out && n) snprintf(out, n, "%s", arPedidoHighlights);
  arPedidoHighlights[0] = 0;
  return 1;
}

// --- toque: o dedo rola fileiras, pagina e lista ---------------------------------
static int alvoRolagem;   // 0 nada, 1 pagina, 2 filtros, 3 + secao, 10 lista, 11 filtros dos links
static int toqueRolar_(const PonteiroRolagem *e) {
  float k = gfx_escala_tela_txt(), d = e->delta / (k > 0.0f ? k : 1.0f), x = e->x / k, y = e->y / k;
  if (e->fase == PONT_ROL_INICIO) {
    alvoRolagem = 0;
    if (modo == MODO_JOGO) {
      PainelL P = painelLayout();
      if (fechando) return 0;
      if (!e->eixoY && nLfs > 1 && y >= P.yLF - 14.0f && y <= P.yLF + chipH() + 14.0f) alvoRolagem = 11;
      else if (e->eixoY && y >= P.topoLista) alvoRolagem = 10;
      return alvoRolagem != 0;
    }
    // Legacy Arena: 20 pagina, 21 folha, 22 abas, 23 ligas da Classificacao, 24 ligas da folha Seguir times,
    // 25 times seguidos da Minha Arena (Team Hub), 26 chips de liga, 27 Destaques agora (toque).
    if (arModal != AR_MOD_NADA) {
      if (e->eixoY) alvoRolagem = 21;
      else if (arModal == AR_MOD_TIMES && arNaFaixa(AR_FX_TIMES, x, y)) alvoRolagem = 24;
      return alvoRolagem != 0;
    }
    if (!e->eixoY && arNaFaixa(AR_FX_ABAS, x, y)) { alvoRolagem = 22; return 1; }
    if (arAba != AR_ABA_ADDONS) {
      if (e->eixoY) alvoRolagem = 20;
      else if (arAba == AR_ABA_CLASSIF && arNaFaixa(AR_FX_LIGAS, x, y)) alvoRolagem = 23;
      else if (arAba == AR_ABA_MINHA && arNaFaixa(AR_FX_SEGS, x, y)) alvoRolagem = 25;
      else if (arNaFaixa(AR_FX_CHIPS, x, y)) alvoRolagem = 26;
      else if (arAba == AR_ABA_MINHA && arNaFaixa(AR_FX_DEST, x, y)) alvoRolagem = 27;
      return alvoRolagem != 0;
    }
    if (e->eixoY) alvoRolagem = 1;
    else if (y >= TOPO - 14.0f && y <= TOPO + chipH() + 14.0f) alvoRolagem = 2;
    else for (int s = 0; s < SEC_N; s++) {
      float ys = yFileira(R_SEC + s) - rolarY;
      if (nSec[s] && y >= ys + SEC_TIT && y <= ys + SEC_TIT + alturaCartao(s)) alvoRolagem = 3 + s;
    }
    (void)x;
    return alvoRolagem != 0;
  }
  if (!alvoRolagem) return 0;
  if (e->fase == PONT_ROL_MOVER || e->fase == PONT_ROL_INERCIA) {
    if (alvoRolagem == 1) { livreY = 1; rolarY -= d; }
    else if (alvoRolagem == 2) { livreFiltros = 1; rolarFiltros -= d; }
    else if (alvoRolagem >= 3 && alvoRolagem < 3 + SEC_N) { livreX[alvoRolagem - 3] = 1; rolarX[alvoRolagem - 3] -= d; }
    else if (alvoRolagem == 10) { livreLista = 1; rolarLista -= d; }
    else if (alvoRolagem == 11) { livreLF = 1; rolarLF -= d; }
    // O limite de baixo/direita sai no desenho (arRolagem / arPilulas).
    else if (alvoRolagem == 20) { arLivreY = 1; arRolarY -= d; if (arRolarY < 0.0f) arRolarY = 0.0f; }
    else if (alvoRolagem == 21) { arLivreModal = 1; arRolarModal -= d; if (arRolarModal < 0.0f) arRolarModal = 0.0f; }
    else if (alvoRolagem >= 22 && alvoRolagem <= 22 + AR_FX_N - 1) {
      int q = alvoRolagem - 22;
      arLivreX[q] = 1; arRolarX[q] -= d;
      if (arRolarX[q] < 0.0f) arRolarX[q] = 0.0f;
    }
  }
  if (e->fase == PONT_ROL_FIM || e->fase == PONT_ROL_CANCELAR) alvoRolagem = 0;
  return 1;
}
static int toqueRolar(const PonteiroRolagem *e) { int r; TXT_INI(); r = toqueRolar_(e); TXT_FIM(); return r; }

static void desenhar_(Uint32 agora) {
  float og = gfx_opacidade_grupo;
  agoraQ = agora;
  arcena_passo();
  if (modo == MODO_JOGO || !esPagina() || og < 0.999f) ajustes_ui_fundo();   // o Estadio cobre a tela inteira
  ponteiro_rolagem(toqueRolar);
  if (modo == MODO_JOGO) {
    float e = reduz() ? (painelT > 0.5f ? 1.0f : 0.0f) : anim_saida(painelT);
    // PAINEL ABERTO DE VEZ (TCL, 22/12/2026: 13,9 fps parado na lista, swap
    // ~40 ms, fill 5,95x): o hub inteiro desenhado a 22% por baixo de um vidro
    // de tela cheia e de um veu de 88% — uns 2% visiveis, a GPU pagando tudo a
    // cada quadro. Aberto, o hub nao e desenhado; so na entrada e na saida.
    if (e < 0.999f) {
      int tr = !poucoEfeito() && !gfx_transformado();
      gfx_opacidade_grupo = og * (1.0f - (gfx_efeitos_minimos() ? 1.0f : 0.78f) * e);
      if (tr) gfx_transformar(NV_TELA_W * 0.5f, NV_TELA_H * 0.5f, 1.0f - 0.03f * e, 0.0f, 0.0f);
      if (arAba == AR_ABA_ADDONS) { arDesenharCabecalho(agora); desenharPainel(0); }
      else arDesenharTela(agora);
      if (tr) gfx_sem_transformar();
      gfx_opacidade_grupo = og;
    }
    desenharJogo();
  } else if (arAba == AR_ABA_ADDONS) {
    arDesenharCabecalho(agora);
    desenharPainel(1);
  } else {
    arDesenharTela(agora);
  }
  gfx_opacidade_grupo = og;
}

// Publicas: a camada da escala de texto, como a Home (escala.h).
void jogosui_evento(const SDL_Event *e) {
  TXT_INI();
  pediuRelogio = 0;
  if (teclado_aberto()) { teclado_evento(e); TXT_FIM(); return; }
  if (e->type == SDL_KEYDOWN && modo != MODO_JOGO && arTecla(e->key.keysym.sym)) { TXT_FIM(); return; }
  evento_(e);
  TXT_FIM();
}
// VIDEO NA TELA CHEIA POR CIMA DA ARENA (teste do dono, 21/12/2026): a copia
// das listas a cada 400 ms (jogos_lista, painel, links ordenados) e a dos
// placares a cada 500 ms continuavam com o video cobrindo tudo — `upd` de 30 a
// 60 ms por quadro e travadas de 2 s no Globe, contra 2 a 7 ms com um canal do
// guia. Ninguem ve a Arena atras do video: o app pula o passo dela
// (jogosui_em_espera) e, na volta, a primeira copia sai no mesmo quadro.
static int emEspera;
void jogosui_em_espera(void) { emEspera = 1; }
int jogosui_painel_links_aberto(void) { return modo == MODO_JOGO && !fechando; }
float jogosui_cabecalho_fim(void) {
  float h, m, fim;
  TXT_INI();
  h = chipH(); m = toqueMin();   // o alvo do dedo passa da pilula
  fim = (arCabFim() + (m > h ? (m - h) * 0.5f : 0.0f)) * gfx_escala();
  TXT_FIM();
  return fim;
}
int jogosui_direita_livre(void) {
  if (modo != MODO_JOGO || fechando || teclado_aberto()) return 0;
  if (coluna == -3) return 0;
  if (coluna == -2) { int v[MC_N], n = mcAbasVisiveis(v); return mcPosAba(mcAbaValida()) + 1 >= n; }
  if (coluna == 2) return mcAbaValida() == MC_LINKS || mcDireitaLivre();
  return coluna == 1 || (coluna == -1 && focoOrdem >= 1 && !(mcTemAbas() && nLfs > 1)) || (coluna == 0 && focoLF + 1 >= nLfs);
}
void jogosui_atualizar(float dt, Uint32 agora) {
  TXT_INI();
  if (!mvLinkFocado()) ctxhold_cancelar(&mvHold);
  else if (ctxhold_passo(&mvHold, agora, 0)) { mvPedirLinkFocado(); ctxhold_cancelar(&mvHold); }
  else if (mvHold.armado && agora - mvHold.desde >= 150u)
    ilha_atividade(i18n("Segure para o multiview"), ctxhold_progresso(&mvHold, agora));
  if (emEspera) { emEspera = 0; proximaCopia = 0; arProxCopia = 0; }
  if (teclado_aberto() && !castui_teclado()) teclado_atualizar(dt, agora);
  atualizar_(dt, agora);
  arAtualizarDados(agora);
  esDados(agora);
  TXT_FIM();
}
void jogosui_desenhar(Uint32 agora) {
  TXT_INI();
  desenhar_(agora);
  if (teclado_aberto() && !castui_teclado()) teclado_desenhar(agora);
  TXT_FIM();
}
