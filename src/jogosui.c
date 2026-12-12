// Ver jogosui.h.
//
// DUAS VISTAS, o mesmo material de Ajustes e da Home (dono, 12/12: "mais
// premium, e no tema do Native Legacy"):
//   PAINEL  filtros (Todos, Ao vivo, Hoje, Amanha e os esportes que existem),
//           o destaque (o primeiro jogo do filtro, com os melhores links), e
//           as fileiras Ao vivo agora / Mais tarde / Outros em cartoes.
//   JOGO    a esquerda o jogo e os filtros dos links (qualidade, idioma); a
//           direita TODOS os links, agrupados por addon.
// So o que os addons dizem aparece: sem placar, relogio de jogo nem escudo
// inventados. Material: ajustes_ui_ilha (no maximo duas por tela, por causa da
// Mali-450), ajustes_ui_neutro e ajustes_ui_foco_linha nos cartoes e linhas,
// botao_pilula nos filtros e no botao, ajustes_ui_kicker nos rotulos.
#include "jogosui.h"
#include "jogos.h"
#include "ajustes.h"
#include "botoes.h"
#include "gfx.h"
#include "idioma.h"
#include "idiomacod.h"
#include "layout.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <time.h>

#define TOPO        120.0f
#define BASE        (NV_TELA_H - 40.0f)
#define CHIP_H       56.0f
#define DEST_Y      204.0f
#define DEST_H      344.0f
#define CARD_W      420.0f
#define CARD_VIVO_H 168.0f
#define CARD_H      124.0f
#define CARD_GAP     24.0f
#define SEC_TIT      56.0f   // titulo da fileira
#define SEC_GAP      40.0f
#define LINHA_H      84.0f
#define LINHA_GAP     6.0f
#define GRUPO_H      52.0f
#define MAX_CARTOES  60      // por fileira: o resto fica no filtro
#define MAX_FILTROS  (4 + JG_ESP_N)
#define MAX_LFILTROS 5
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
// Painel: fileira em foco, filtro em foco, cartao em foco por secao (pelo id
// do jogo, para a lista que reordena nao trocar o foco de jogo).
static int fileira, focoFiltro, focoCartao[SEC_N], idCartao[SEC_N] = { -1, -1, -1 };
static float rolarY, rolarX[SEC_N], rolarFiltros;
// Jogo: o jogo aberto, a coluna (0 filtros, 1 links), filtro e linha em foco.
static int jogoId = -1, coluna, focoLF, lfiltro, focoLinha;
static float rolarLista;
typedef struct { int tipo; int altura; char idioma[48]; int n; } LFiltro;   // tipo 0 todos, 1 HD, 2 idioma
static LFiltro lfs[MAX_LFILTROS];
static int nLfs;
static int vis[JG_MAX_LINHAS], nVis;   // linhas visiveis com o filtro dos links

static int idFocado = -1;
static Uint32 proximaCopia, focadoDesde, ultimoQuadro;

void jogosui_abrir(void) {
  modo = MODO_PAINEL; sair = pediuRelogio = 0;
  pedido = pedidoEntrada = pedidoLink = -1;
  nLista = nLinhas = nFiltros = nLfs = nVis = 0;
  filtroTipo = F_TODOS; filtroEsp = 0;
  fileira = R_FILTROS; focoFiltro = 0; destaque = -1;
  for (int s = 0; s < SEC_N; s++) { focoCartao[s] = 0; idCartao[s] = -1; rolarX[s] = 0.0f; nSec[s] = 0; }
  rolarY = rolarLista = 0.0f;
  jogoId = -1; coluna = focoLF = lfiltro = focoLinha = 0;
  rolarFiltros = 0.0f;
  idFocado = -1;
  proximaCopia = focadoDesde = ultimoQuadro = 0;
  jogos_abrir();
}
int jogosui_quer_sair(void) { return sair; }
int jogosui_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }
int jogosui_pediu_abrir(void) { int v = pedido; pedido = -1; return v; }
int jogosui_pediu_link(int *entrada, int *link) {
  if (pedidoEntrada < 0) return 0;
  *entrada = pedidoEntrada; *link = pedidoLink;
  pedidoEntrada = pedidoLink = -1;
  return 1;
}

// --- dados -------------------------------------------------------------------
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
  int n;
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
  destaque = -1;
  for (int s = 0; s < SEC_N; s++) nSec[s] = 0;
  for (int i = 0; i < nLista; i++) {
    const JgJogo *j = &lista[i];
    int s = j->estado == JG_AO_VIVO ? SEC_VIVO : j->estado == JG_AGENDADO ? SEC_DEPOIS : SEC_OUTROS;
    if (!passa(j, filtroTipo, filtroEsp)) continue;
    if (destaque < 0) destaque = i;   // a lista ja vem com ao vivo, depois por hora
    if (nSec[s] < MAX_CARTOES) sec[s][nSec[s]++] = i;
  }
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

static void copiar(Uint32 agora) {
  int focado, antes = idFocado;
  nLista = jogos_lista(lista, JG_MAX_JOGOS);
  montarPainel();
  if (modo == MODO_PAINEL) fileiraValida();
  // O jogo cujos links importam agora: o aberto, o cartao em foco, ou o destaque.
  if (modo == MODO_JOGO) focado = jogoId;
  else if (fileira >= R_SEC && nSec[fileira - R_SEC]) focado = idCartao[fileira - R_SEC];
  else focado = destaque >= 0 ? lista[destaque].id : -1;
  idFocado = focado;
  if (idFocado != antes) focadoDesde = agora ? agora : 1;
  if (idFocado >= 0 && (modo == MODO_JOGO || agora - focadoDesde >= LINKS_ESPERA_MS)) jogos_links_pedir(idFocado);
  { int fe = -1, fl = -1, alvo = modo == MODO_JOGO ? jogoId : destaque >= 0 ? lista[destaque].id : -1;
    if (modo == MODO_JOGO && focoLinha < nVis) { fe = linhas[vis[focoLinha]].entrada; fl = linhas[vis[focoLinha]].link; }
    nLinhas = alvo >= 0 ? jogos_linhas(alvo, linhas, JG_MAX_LINHAS) : 0;
    if (modo != MODO_JOGO) return;
    montarFiltrosLinks();
    nVis = 0;
    for (int i = 0; i < nLinhas; i++) if (linhaPassa(&linhas[i])) vis[nVis++] = i;
    // O foco segue a MESMA linha quando chegam links de outro addon acima dela;
    // a entrada que estava "buscando" e virou links fica no primeiro deles.
    if (fe >= 0) {
      int achou = -1;
      for (int i = 0; i < nVis && achou < 0; i++) if (linhas[vis[i]].entrada == fe && linhas[vis[i]].link == fl) achou = i;
      for (int i = 0; i < nVis && achou < 0; i++) if (linhas[vis[i]].entrada == fe) achou = i;
      if (achou >= 0) focoLinha = achou;
    }
    if (focoLinha >= nVis) focoLinha = nVis ? nVis - 1 : 0;
    // Sem filtros desenhados (um so, "Todos"), o foco fica na lista.
    if (!nVis) coluna = 0;
    else if (nLfs <= 1) coluna = 1; }
}

// OK numa linha: link toca; entrada (sem link ou ainda buscando) abre a pagina
// do evento, como antes.
static void escolher(int i) {
  if (i < 0 || i >= nLinhas) return;
  if (linhas[i].tipo == JG_LINHA_LINK) { pedidoEntrada = linhas[i].entrada; pedidoLink = linhas[i].link; }
  else pedido = jogos_item_da_entrada(linhas[i].entrada);
}
static void abrirJogo(int id) {
  if (id < 0) return;
  modo = MODO_JOGO; jogoId = id;
  coluna = 1; focoLF = lfiltro = focoLinha = 0; nLfs = nVis = 0;
  rolarLista = 0.0f;
  jogos_links_pedir(id);
  proximaCopia = 0;
}
static void voltarAoPainel(void) {
  modo = MODO_PAINEL; jogoId = -1; coluna = 0;
  proximaCopia = 0;
}

// --- teclas ------------------------------------------------------------------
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
      else if (fileira >= R_SEC) {
        int s = fileira - R_SEC;
        if (focoCartao[s] > 0) { focoCartao[s]--; idCartao[s] = lista[sec[s][focoCartao[s]]].id; proximaCopia = 0; }
        else sair = 1;
      } else sair = 1;
      break;
    case SDLK_RIGHT:
      if (fileira == R_FILTROS) { if (focoFiltro + 1 < nFiltros) focoFiltro++; }
      else if (fileira >= R_SEC) {
        int s = fileira - R_SEC;
        if (focoCartao[s] + 1 < nSec[s]) { focoCartao[s]++; idCartao[s] = lista[sec[s][focoCartao[s]]].id; proximaCopia = 0; }
      }
      break;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (fileira == R_FILTROS && focoFiltro < nFiltros) {
        filtroTipo = filtros[focoFiltro].tipo; filtroEsp = filtros[focoFiltro].esporte;
        for (int s = 0; s < SEC_N; s++) { focoCartao[s] = 0; idCartao[s] = -1; rolarX[s] = 0.0f; }
        proximaCopia = 0;
      } else if (fileira == R_DESTAQUE && destaque >= 0) abrirJogo(lista[destaque].id);
      else if (fileira >= R_SEC && nSec[fileira - R_SEC]) abrirJogo(idCartao[fileira - R_SEC]);
      break;
    case SDLK_AC_BACK: case SDLK_ESCAPE: case SDLK_BACKSPACE:
      // Voltar fora dos filtros sobe para eles antes de sair, como a Home.
      if (fileira != R_FILTROS) { fileira = R_FILTROS; proximaCopia = 0; } else sair = 1;
      break;
    default: break;
  }
}
static void teclaJogo(SDL_Keycode k) {
  switch (k) {
    case SDLK_UP:
      if (coluna == 0) { if (focoLF > 0) focoLF--; }
      else if (focoLinha > 0) focoLinha--;
      break;
    case SDLK_DOWN:
      if (coluna == 0) { if (focoLF + 1 < nLfs) focoLF++; }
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
      if (coluna == 1 && nLfs > 1) coluna = 0; else voltarAoPainel();
      break;
    case SDLK_RIGHT:
      if (coluna == 0 && nVis) coluna = 1;
      break;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (coluna == 0) {
        if (focoLF < nLfs) { lfiltro = focoLF; focoLinha = 0; rolarLista = 0.0f; proximaCopia = 0; }
      } else if (focoLinha < nVis) escolher(vis[focoLinha]);
      break;
    case SDLK_AC_BACK: case SDLK_ESCAPE: case SDLK_BACKSPACE:
      voltarAoPainel();
      break;
    default: break;
  }
}
void jogosui_evento(const SDL_Event *e) {
  pediuRelogio = 0;
  if (e->type != SDL_KEYDOWN) return;
  if (modo == MODO_JOGO) teclaJogo(e->key.keysym.sym);
  else teclaPainel(e->key.keysym.sym);
}

// --- geometria e rolagem ------------------------------------------------------
static float xConteudo(void) { return 48.0f + ajustes_rail_largura_fixa(); }
static float xFim(void) { return NV_TELA_W - 48.0f; }
static float alturaCartao(int s) { return s == SEC_VIVO ? CARD_VIVO_H : CARD_H; }
// O y (sem rolagem) de cada fileira do painel.
static float yFileira(int r) {
  float y = DEST_Y;
  if (r == R_FILTROS) return TOPO;
  if (destaque >= 0) { if (r == R_DESTAQUE) return y; y += DEST_H + SEC_GAP; }
  for (int s = 0; s < SEC_N; s++) {
    if (!nSec[s]) continue;
    if (r == R_SEC + s) return y;
    y += SEC_TIT + alturaCartao(s) + SEC_GAP;
  }
  return y;
}
static float aproxima(float atual, float alvo, float dt) {
  if (ajustes_animacoes_reduzidas() || fabsf(alvo - atual) < 0.5f) return alvo;
  return atual + (alvo - atual) * (1.0f - expf(-dt * 14.0f));
}
// As linhas da lista com os cabecalhos de addon: o y (sem rolagem) da linha `k`
// de vis[] e a altura total.
static float yLinha(int k, float *total) {
  float y = 0.0f, alvo = 0.0f;
  const char *ultimo = NULL;
  for (int i = 0; i < nVis; i++) {
    const JgLinha *l = &linhas[vis[i]];
    if (!ultimo || strcmp(ultimo, l->addon)) { y += GRUPO_H; ultimo = l->addon; }
    if (i == k) alvo = y;
    y += LINHA_H + LINHA_GAP;
  }
  if (total) *total = y;
  return alvo;
}

void jogosui_atualizar(float dt, Uint32 agora) {
  if (dt <= 0.0f || dt > 0.25f) dt = 0.016f;
  ultimoQuadro = agora;
  if (!proximaCopia || agora >= proximaCopia) { copiar(agora); proximaCopia = agora + 400u; }
  if (modo == MODO_PAINEL) {
    // A fileira em foco sobe ate logo abaixo dos filtros; filtros e destaque
    // deixam a pagina no topo.
    float alvo = fileira >= R_SEC ? yFileira(fileira) - (DEST_Y + 20.0f) : 0.0f;
    if (alvo < 0.0f) alvo = 0.0f;
    rolarY = aproxima(rolarY, alvo, dt);
    for (int s = 0; s < SEC_N; s++) {
      float larg = xFim() - xConteudo(), x = (float)focoCartao[s] * (CARD_W + CARD_GAP), ax = rolarX[s];
      if (x - ax > larg - CARD_W) ax = x - (larg - CARD_W);
      if (x < ax) ax = x;
      rolarX[s] = aproxima(rolarX[s], ax, dt);
    }
  } else {
    float total, h = BASE - TOPO - 96.0f, y = yLinha(focoLinha, &total), alvo = rolarLista;
    // O cabecalho do grupo da linha em foco aparece junto quando ela e a primeira.
    if (y - GRUPO_H < alvo) alvo = y - GRUPO_H;
    if (y + LINHA_H - alvo > h) alvo = y + LINHA_H - h;
    if (alvo < 0.0f) alvo = 0.0f;
    rolarLista = aproxima(rolarLista, alvo, dt);
  }
}

// --- pecas de desenho ---------------------------------------------------------
#define TX 243, 242, 239, 255
static const float VIVO_R = 0.898f, VIVO_G = 0.325f, VIVO_B = 0.294f;

// "Ao vivo", "Hoje 19:30", "12/12 21:00": hora LOCAL da TV.
static void quando(const JgJogo *j, char *d, size_t n) {
  if (j->estado == JG_AO_VIVO) { snprintf(d, n, "%s", i18n("Ao vivo")); return; }
  if (!j->inicio) { d[0] = 0; return; }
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
// Selo (pilula pequena): "AO VIVO" no vermelho, qualidade no cinza da ilha.
static float selo(const char *s, float x, float yc, float r, float g, float b, float ca) {
  TxtLinha t = txt_linha(TXT_V3_SELO, s, TX);
  float w = t.w + 22.0f, h = 30.0f;
  gfx_cor((GfxRect){ x, yc - h * 0.5f, w, h }, 0.5f, r, g, b, ca);
  txt_desenhar(t, x + 11.0f, yc - t.h * 0.5f);
  return w;
}
static float seloVivo(float x, float yc) {
  char up[64];
  idioma_maiusc_em(ajustes_idioma(), up, sizeof up, i18n("Ao vivo"));
  return selo(up, x, yc, VIVO_R, VIVO_G, VIVO_B, 1.0f);
}
static void qualidade(int altura, char *d, size_t n) {
  if (altura >= 2160) snprintf(d, n, "4K");
  else if (altura > 0) snprintf(d, n, "%dp", altura);
  else d[0] = 0;
}

// --- painel --------------------------------------------------------------------
static void desenharFiltros(float y) {
  float x0 = xConteudo(), larg = xFim() - x0, pos = 0.0f, ini = 0.0f, fim = 0.0f, x;
  // Mais filtros que a largura: a fileira anda para o filtro em foco aparecer.
  for (int f = 0; f < nFiltros; f++) {
    char rot[96];
    const Filtro *fl = &filtros[f];
    const char *nome = fl->tipo == F_TODOS ? "Todos" : fl->tipo == F_VIVO ? "Ao vivo" : fl->tipo == F_HOJE ? "Hoje"
                     : fl->tipo == F_AMANHA ? "Amanhã" : ESP_NOME[fl->esporte];
    int escolhido = fl->tipo == filtroTipo && (fl->tipo != F_ESPORTE || fl->esporte == filtroEsp);
    float w;
    snprintf(rot, sizeof rot, "%s  ·  %d", i18n(nome), fl->n);
    w = botao_largura(rot, NULL, escolhido);
    if (f == focoFiltro) { ini = pos; fim = pos + w; }
    pos += w + 12.0f;
  }
  if (fim - rolarFiltros > larg) rolarFiltros = fim - larg;
  if (ini < rolarFiltros) rolarFiltros = ini;
  x = x0 - rolarFiltros;
  gfx_recorte(x0 - 24.0f, y - 24.0f, larg + 48.0f, CHIP_H + 60.0f);
  for (int f = 0; f < nFiltros; f++) {
    char rot[96];
    const Filtro *fl = &filtros[f];
    const char *nome = fl->tipo == F_TODOS ? "Todos" : fl->tipo == F_VIVO ? "Ao vivo" : fl->tipo == F_HOJE ? "Hoje"
                     : fl->tipo == F_AMANHA ? "Amanhã" : ESP_NOME[fl->esporte];
    int escolhido = fl->tipo == filtroTipo && (fl->tipo != F_ESPORTE || fl->esporte == filtroEsp);
    float w;
    snprintf(rot, sizeof rot, "%s  ·  %d", i18n(nome), fl->n);
    w = botao_largura(rot, NULL, escolhido);
    // O escolhido e a pilula cheia (primario); os outros, o contorno.
    botao_pilula((GfxRect){ x, y, w, CHIP_H }, rot, NULL, fileira == R_FILTROS && f == focoFiltro ? 1.0f : 0.0f,
                 escolhido, 0, 1.0f);
    x += w + 12.0f;
  }
  gfx_sem_recorte();
}

static void desenharDestaque(float y) {
  const JgJogo *j = &lista[destaque];
  GfxRect r = { xConteudo(), y, xFim() - xConteudo(), DEST_H };
  float bw = r.w * 0.36f, bx = r.x + r.w - 40.0f - bw, x = r.x + 48.0f, wTxt = bx - x - 40.0f;
  char q[48], m[160], a[160], b[160], sub[96], rot[64];
  ajustes_ui_ilha(r, 32, 0);
  // Linha 1: selo e meta.
  { float yc = y + 56.0f, sx = x;
    quando(j, q, sizeof q);
    if (j->estado == JG_AO_VIVO) sx += seloVivo(x, yc) + 16.0f;
    else if (q[0]) { sx += selo(q, x, yc, 0.141f, 0.149f, 0.173f, 1.0f) + 16.0f; }
    metaJogo(j, m, sizeof m);
    if (m[0]) { TxtLinha t = txt_linha_corta(TXT_DET_META, m, TX, x + wTxt - sx);
                txt_desenhar_alpha(t, sx, yc - t.h * 0.5f, 0.62f); } }
  // O confronto: um lado por linha quando o titulo e "A vs B".
  if (ladosVisiveis(j->titulo, a, b, sizeof a)) {
    TxtLinha ta = txt_linha_corta(TXT_V2_INSP, a, TX, wTxt), tb = txt_linha_corta(TXT_V2_INSP, b, TX, wTxt - 60.0f);
    TxtLinha tv = txt_linha(TXT_DET_META, "vs", TX);
    txt_desenhar(ta, x, y + 92.0f);
    txt_desenhar_alpha(tv, x, y + 100.0f + ta.h + (tb.h - tv.h) * 0.5f, 0.5f);
    txt_desenhar(tb, x + tv.w + 14.0f, y + 100.0f + ta.h);
  } else txt_desenhar(txt_linha_corta(TXT_V2_TIT, a, TX, wTxt), x, y + 100.0f);
  snprintf(sub, sizeof sub, j->nAddons == 1 ? i18n("%d addon") : i18n("%d addons"), j->nAddons);
  txt_desenhar_alpha(txt_linha_corta(TXT_DET_META, sub, TX, wTxt), x, y + 210.0f, 0.62f);
  // O botao: abre a vista do jogo com todos os links.
  if (j->nLinks > 0) snprintf(rot, sizeof rot, i18n("Ver %d links"), j->nLinks);
  else snprintf(rot, sizeof rot, "%s", i18n("Ver links"));
  { float w = botao_largura(rot, "play", 1);
    botao_pilula((GfxRect){ x, y + DEST_H - 40.0f - BOTAO_H_PRIMARIO, w, BOTAO_H_PRIMARIO }, rot, "play",
                 fileira == R_DESTAQUE ? 1.0f : 0.0f, 1, 0, 1.0f); }
  // A caixa dos melhores links: os primeiros da ordem (os addons da pessoa
  // primeiro). Sem links lidos ainda, os addons que tem o jogo.
  { GfxRect cx = { bx, y + 40.0f, bw, DEST_H - 80.0f };
    float ly = cx.y + 72.0f;
    int mostrados = 0, nl = 0;
    ajustes_ui_neutro(cx, 24, 0.06f);
    ajustes_ui_kicker("Melhores links agora", cx.x + 28.0f, cx.y + 30.0f, 1);
    for (int i = 0; i < nLinhas; i++) nl += linhas[i].tipo == JG_LINHA_LINK;
    for (int i = 0; i < nLinhas && ly + 44.0f <= cx.y + cx.h - 44.0f; i++) {
      const JgLinha *l = &linhas[i];
      char txt[300], qa[16] = "";
      float dir = 0.0f;
      if (nl && l->tipo != JG_LINHA_LINK) continue;
      if (l->tipo == JG_LINHA_LINK) {
        qualidade(l->altura, qa, sizeof qa);
        snprintf(txt, sizeof txt, "%s  ·  %s", l->addon, l->rotulo);
      } else snprintf(txt, sizeof txt, "%s", l->addon);
      if (qa[0]) { TxtLinha tq = txt_linha(TXT_V3_SELO, qa, TX); dir = tq.w + 22.0f;
                   selo(qa, cx.x + cx.w - 28.0f - dir, ly + 18.0f, 0.141f, 0.149f, 0.173f, 1.0f); }
      { TxtLinha t = txt_linha_corta(TXT_ILHA_SUB, txt, TX, cx.w - 56.0f - (dir ? dir + 12.0f : 0.0f));
        txt_desenhar_alpha(t, cx.x + 28.0f, ly + 18.0f - t.h * 0.5f, l->tipo == JG_LINHA_LINK ? 0.92f : 0.6f); }
      ly += 46.0f; mostrados++;
    }
    { char rodape[96] = "";
      int busca = 0;
      for (int i = 0; i < nLinhas; i++) busca |= linhas[i].tipo == JG_LINHA_BUSCANDO;
      if (nl > mostrados) snprintf(rodape, sizeof rodape, i18n("+%d mais"), nl - mostrados);
      else if (busca) snprintf(rodape, sizeof rodape, "%s", i18n("Buscando links…"));
      if (rodape[0]) txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_HORA, rodape, TX, cx.w - 56.0f),
                                        cx.x + 28.0f, cx.y + cx.h - 40.0f, 0.5f); } }
}

static void cartao(GfxRect r, const JgJogo *j, int s, int focado) {
  char a[160], b[160], q[48], m[160], rod[96];
  float x = r.x + 22.0f, w = r.w - 44.0f;
  ajustes_ui_neutro(r, 24, 0.07f);
  if (focado) ajustes_ui_foco_linha(r, 24);
  metaJogo(j, m, sizeof m);
  if (j->nLinks > 0) {
    char l[32];
    snprintf(l, sizeof l, j->nLinks == 1 ? i18n("%d link") : i18n("%d links"), j->nLinks);
    snprintf(rod, sizeof rod, "%s  ·  ", l);
  } else rod[0] = 0;
  { size_t k = strlen(rod);
    snprintf(rod + k, sizeof rod - k, j->nAddons == 1 ? i18n("%d addon") : i18n("%d addons"), j->nAddons); }
  if (s == SEC_VIVO) {
    // Liga e "AO VIVO" em cima, um time por linha, links e addons embaixo.
    TxtLinha tv = txt_linha(TXT_ILHA_HORA, i18n("Ao vivo"), 229, 83, 75, 255);
    float yTop = r.y + 18.0f;
    gfx_cor((GfxRect){ r.x + r.w - 22.0f - tv.w - 14.0f, yTop + tv.h * 0.5f - 4.0f, 8.0f, 8.0f }, 0.5f,
            VIVO_R, VIVO_G, VIVO_B, 1.0f);
    txt_desenhar(tv, r.x + r.w - 22.0f - tv.w, yTop);
    if (m[0]) txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_HORA, m, TX, w - tv.w - 30.0f), x, yTop, 0.6f);
    if (ladosVisiveis(j->titulo, a, b, sizeof a)) {
      txt_desenhar(txt_linha_corta(TXT_ILHA_ITEM, a, TX, w), x, r.y + 52.0f);
      txt_desenhar(txt_linha_corta(TXT_ILHA_ITEM, b, TX, w), x, r.y + 86.0f);
    } else txt_desenhar(txt_linha_corta(TXT_ILHA_ITEM, a, TX, w), x, r.y + 60.0f);
    txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_HORA, rod, TX, w), x, r.y + r.h - 38.0f, 0.55f);
  } else {
    // Hora (ou nada) a esquerda; titulo e liga a direita.
    float tx = x;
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
      td = txt_linha_corta(TXT_ILHA_HORA, dia, TX, 90.0f);
      txt_desenhar(th, x, r.y + r.h * 0.5f - (th.h + 2 + td.h) * 0.5f);
      txt_desenhar_alpha(td, x + (th.w - td.w) * 0.5f, r.y + r.h * 0.5f - (th.h + 2 + td.h) * 0.5f + th.h + 2, 0.55f);
      tx = x + (th.w > 92.0f ? th.w : 92.0f) + 18.0f;
      gfx_cor((GfxRect){ tx - 10.0f, r.y + 24.0f, 1.0f, r.h - 48.0f }, 0, 1, 1, 1, 0.10f);
    }
    (void)q;
    { float tw = r.x + r.w - 22.0f - tx;
      TxtLinha tt = txt_linha_corta(TXT_ILHA_ITEM, j->titulo, TX, tw);
      TxtLinha tm = txt_linha_corta(TXT_ILHA_HORA, m[0] ? m : rod, TX, tw);
      float y0 = r.y + r.h * 0.5f - (tt.h + 6 + tm.h) * 0.5f;
      txt_desenhar(tt, tx, y0);
      txt_desenhar_alpha(tm, tx, y0 + tt.h + 6, 0.55f); }
  }
}

static void desenharPainel(void) {
  float x0 = xConteudo(), clipY = TOPO + CHIP_H + 12.0f;
  int lidos = 0, total = 0, pronto = jogos_andamento(&lidos, &total);
  desenharFiltros(TOPO);
  if (!nLista) {
    const char *m = !pronto ? NULL : !total ? "Nenhum addon instalado."
                  : "Nenhum addon listou jogos agora. Instale um addon de esportes ao vivo.";
    char ler[96];
    if (!pronto) { snprintf(ler, sizeof ler, i18n("Lendo os addons… %d de %d"), lidos, total); m = ler; }
    else m = i18n(m);
    txt_desenhar_alpha(txt_linha_corta(TXT_DET_META, m, TX, xFim() - x0), x0, DEST_Y + 20.0f, 0.62f);
    return;
  }
  gfx_recorte(0, clipY, NV_TELA_W, NV_TELA_H - clipY);
  if (destaque >= 0) {
    float y = yFileira(R_DESTAQUE) - rolarY;
    if (y + DEST_H > clipY) desenharDestaque(y);
  }
  for (int s = 0; s < SEC_N; s++) {
    float y = yFileira(R_SEC + s) - rolarY, h = alturaCartao(s);
    if (!nSec[s] || y + SEC_TIT + h < clipY || y > NV_TELA_H) continue;
    { char t[96];
      snprintf(t, sizeof t, "%s  ·  %d", i18n(SEC_NOME[s]), nSec[s]);
      txt_desenhar(txt_linha(TXT_ROW_TITULO, t, TX), x0, y); }
    gfx_recorte(x0 - 16.0f, y + SEC_TIT - 16.0f > clipY ? y + SEC_TIT - 16.0f : clipY, xFim() - x0 + 32.0f, h + 32.0f);
    for (int k = 0; k < nSec[s]; k++) {
      GfxRect r = { x0 + (float)k * (CARD_W + CARD_GAP) - rolarX[s], y + SEC_TIT, CARD_W, h };
      if (r.x + r.w < x0 - 16.0f) continue;
      if (r.x > xFim() + 16.0f) break;
      cartao(r, &lista[sec[s][k]], s, fileira == R_SEC + s && k == focoCartao[s]);
    }
    gfx_recorte(0, clipY, NV_TELA_W, NV_TELA_H - clipY);
  }
  gfx_sem_recorte();
}

// --- vista do jogo ---------------------------------------------------------------
static void linhaLink(GfxRect ln, const JgLinha *a, int focado) {
  float x = ln.x + 20.0f, yc = ln.y + ln.h * 0.5f, dir = ln.x + ln.w - 20.0f;
  char baixo[300], qa[16];
  const char *cima = a->tipo == JG_LINHA_LINK ? a->rotulo : a->addon;
  TxtLinha tn, tt;
  ajustes_ui_neutro(ln, 20, 0.035f);
  if (focado) ajustes_ui_foco_linha(ln, 20);
  ajustes_ui_neutro((GfxRect){ x, yc - 21.0f, 42.0f, 42.0f }, 12, 0.07f);
  gfx_icone((GfxRect){ x + 10.0f, yc - 11.0f, 22.0f, 22.0f }, a->tipo == JG_LINHA_LINK ? "play" : "aj_tv-minimal-play",
            0.953f, 0.949f, 0.937f, a->tipo == JG_LINHA_LINK ? 1.0f : 0.6f);
  x += 58.0f;
  // A direita: idioma declarado e o selo da qualidade.
  if (a->tipo == JG_LINHA_LINK) {
    qualidade(a->altura, qa, sizeof qa);
    if (qa[0]) { TxtLinha tq = txt_linha(TXT_V3_SELO, qa, TX); dir -= tq.w + 22.0f;
                 selo(qa, dir, yc, 0.141f, 0.149f, 0.173f, 1.0f); dir -= 14.0f; }
    if (a->idioma[0]) { TxtLinha ti = txt_linha_corta(TXT_ILHA_HORA, a->idioma, TX, 150.0f);
                        dir -= ti.w; txt_desenhar_alpha(ti, dir, yc - ti.h * 0.5f, 0.6f); dir -= 16.0f; }
    snprintf(baixo, sizeof baixo, "%s", a->detalhe);
  } else snprintf(baixo, sizeof baixo, "%s", a->tipo == JG_LINHA_BUSCANDO ? i18n("Buscando links…") : a->rotulo);
  tn = txt_linha_corta(TXT_ILHA_ITEM, cima, TX, dir - x);
  if (baixo[0]) {
    tt = txt_linha_corta(TXT_ILHA_HORA, baixo, TX, dir - x);
    txt_desenhar(tn, x, yc - (tn.h + 3 + tt.h) * 0.5f);
    txt_desenhar_alpha(tt, x, yc - (tn.h + 3 + tt.h) * 0.5f + tn.h + 3, 0.5f);
  } else txt_desenhar(tn, x, yc - tn.h * 0.5f);
}

static void desenharJogo(void) {
  int ij = jogoIndice(jogoId), nl = 0, nAd = 0, busca = 0;
  float x0 = xConteudo(), wE = 600.0f;
  GfxRect E = { x0, TOPO, wE, BASE - TOPO }, D = { x0 + wE + 24.0f, TOPO, xFim() - x0 - wE - 24.0f, BASE - TOPO };
  const JgJogo *j = ij >= 0 ? &lista[ij] : NULL;
  // Esquerda: o jogo e os filtros dos links.
  ajustes_ui_ilha(E, 32, 0);
  { float x = E.x + 40.0f, w = E.w - 80.0f, y = E.y + 36.0f;
    TxtLinha tb = txt_linha(TXT_AJ_18, i18n("Jogos"), TX);
    gfx_icone((GfxRect){ x - 4.0f, y + tb.h * 0.5f - 11.0f, 22.0f, 22.0f }, "aj_chevron-left", 0.953f, 0.949f, 0.937f, 0.55f);
    txt_desenhar_alpha(tb, x + 22.0f, y, 0.55f);
    if (j) {
      char q[48], m[160], a[160], b[160], sub[64];
      float yc = E.y + 112.0f, sx = x;
      quando(j, q, sizeof q);
      if (j->estado == JG_AO_VIVO) sx += seloVivo(x, yc) + 14.0f;
      else if (q[0]) sx += selo(q, x, yc, 0.141f, 0.149f, 0.173f, 1.0f) + 14.0f;
      metaJogo(j, m, sizeof m);
      if (m[0]) { TxtLinha t = txt_linha_corta(TXT_ILHA_HORA, m, TX, x + w - sx); txt_desenhar_alpha(t, sx, yc - t.h * 0.5f, 0.62f); }
      if (ladosVisiveis(j->titulo, a, b, sizeof a)) {
        TxtLinha ta = txt_linha_corta(TXT_V2_INSP, a, TX, w), tb2 = txt_linha_corta(TXT_V2_INSP, b, TX, w);
        txt_desenhar(ta, x, E.y + 150.0f);
        txt_desenhar(tb2, x, E.y + 150.0f + ta.h + 8.0f);
      } else txt_desenhar(txt_linha_corta(TXT_V2_INSP, a, TX, w), x, E.y + 150.0f);
      snprintf(sub, sizeof sub, j->nAddons == 1 ? i18n("%d addon") : i18n("%d addons"), j->nAddons);
      txt_desenhar_alpha(txt_linha_corta(TXT_DET_META, sub, TX, w), x, E.y + 270.0f, 0.62f);
    }
    // Filtros dos links (so com o que existe).
    if (nLfs > 1) {
      float fy = E.y + 340.0f;
      ajustes_ui_kicker("Mostrar", x, fy, 1);
      fy += 36.0f;
      for (int k = 0; k < nLfs && fy + CHIP_H < E.y + E.h - 80.0f; k++) {
        char rot[96];
        const char *nome = lfs[k].tipo == 0 ? i18n("Todos") : lfs[k].tipo == 1 ? "1080p+" : lfs[k].idioma;
        snprintf(rot, sizeof rot, "%s  ·  %d", nome, lfs[k].n);
        botao_pilula((GfxRect){ x, fy, w, CHIP_H }, rot, NULL, coluna == 0 && k == focoLF ? 1.0f : 0.0f,
                     k == lfiltro, 1, 1.0f);
        fy += CHIP_H + 12.0f;
      }
    }
    txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_HORA, i18n("Se um link parar, o próximo da lista entra sozinho."), TX, w),
                       x, E.y + E.h - 52.0f, 0.5f);
  }
  // Direita: todos os links, por addon.
  ajustes_ui_ilha(D, 32, 0);
  for (int i = 0; i < nLinhas; i++) {
    int novo = 1;
    if (linhas[i].tipo == JG_LINHA_LINK) nl++;
    busca |= linhas[i].tipo == JG_LINHA_BUSCANDO;
    for (int k = 0; k < i; k++) if (!strcmp(linhas[k].addon, linhas[i].addon)) { novo = 0; break; }
    nAd += novo;
  }
  { char t[128];
    if (nl) snprintf(t, sizeof t, i18n("%d links de %d addons"), nl, nAd);
    else snprintf(t, sizeof t, "%s", i18n(busca ? "Buscando links…" : "Onde assistir"));
    txt_desenhar(txt_linha_corta(TXT_V2_INSP, t, TX, D.w - 80.0f), D.x + 40.0f, D.y + 28.0f); }
  { float top = D.y + 96.0f, y = 0.0f;
    const char *ultimo = NULL;
    gfx_recorte(D.x, top, D.w, D.y + D.h - 16.0f - top);
    for (int i = 0; i < nVis; i++) {
      const JgLinha *l = &linhas[vis[i]];
      if (!ultimo || strcmp(ultimo, l->addon)) {
        char g[120];
        int cont = 0;
        for (int k = i; k < nVis && !strcmp(linhas[vis[k]].addon, l->addon); k++) cont += linhas[vis[k]].tipo == JG_LINHA_LINK;
        if (cont) snprintf(g, sizeof g, "%s  ·  %d", l->addon, cont); else snprintf(g, sizeof g, "%s", l->addon);
        if (top + y - rolarLista + GRUPO_H > top - GRUPO_H && top + y - rolarLista < D.y + D.h)
          ajustes_ui_kicker(g, D.x + 44.0f, top + y - rolarLista + 16.0f, 1);
        y += GRUPO_H; ultimo = l->addon;
      }
      { GfxRect ln = { D.x + 24.0f, top + y - rolarLista, D.w - 48.0f, LINHA_H };
        if (ln.y + ln.h >= top && ln.y <= D.y + D.h) linhaLink(ln, l, coluna == 1 && i == focoLinha); }
      y += LINHA_H + LINHA_GAP;
    }
    gfx_sem_recorte();
    if (!nVis)
      txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_HORA, i18n(busca ? "Buscando links…" : "Nenhum link agora"), TX,
                                         D.w - 80.0f), D.x + 40.0f, top + 8.0f, 0.6f); }
}

void jogosui_desenhar(Uint32 agora) {
  int lidos = 0, total = 0, pronto = jogos_andamento(&lidos, &total);
  (void)agora;
  ajustes_ui_fundo();
  // Cabecalho: titulo, frase e, a direita, o andamento da leitura.
  { float x = ajustes_ilha_x() + 202.0f;
    char st[96];
    TxtLinha tit = txt_linha(TXT_AJ_TIT28, i18n("Jogos"), TX), ts;
    if (!pronto) snprintf(st, sizeof st, i18n("Lendo os addons… %d de %d"), lidos, total);
    else if (total) snprintf(st, sizeof st, i18n("%d jogos em %d addons"), nLista, total);
    else st[0] = 0;
    ts = txt_linha(TXT_AJ_ESTADO, st, TX);
    { TxtLinha s = txt_linha_corta(TXT_AJ_ESTADO, i18n("Os jogos dos seus addons de esporte, juntos por partida."),
                                   TX, NV_TELA_W - 60 - x - tit.w - 18 - (st[0] ? ts.w + 32 : 0));
      txt_desenhar(tit, x, 64 - tit.h * 0.5f);
      txt_desenhar_alpha(s, x + tit.w + 18, 64 - s.h * 0.5f, 0.62f); }
    if (st[0]) txt_desenhar_alpha(ts, xFim() - ts.w, 64 - ts.h * 0.5f, 0.5f); }
  if (modo == MODO_JOGO) desenharJogo();
  else desenharPainel();
}
