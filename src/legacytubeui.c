// Ver legacytubeui.h.
//
// ABAS. LegacyTube: Inicio, Inscricoes, Historico e Assistir depois, mais o
// botao de qualidade no fim da fileira. LegacyMusic: Inicio, Historico e
// Salvas. "Abrir canal" mostra a pagina do canal no lugar da aba (VOLTAR sai).
//
// INICIO EM PRATELEIRAS (como o OneTube do Nuvio One): Continuar assistindo,
// Das suas inscricoes e Assistir depois (da biblioteca, na hora) e as fileiras
// dos kiosks do YouTube (Ao vivo, Musica em alta, Jogos, Podcasts, Filmes e
// series). Na LegacyMusic: Tocadas recentemente, Salvas e Musica em alta.
// CIMA/BAIXO troca de fileira, ESQUERDA/DIREITA anda nela. As outras abas, a
// pagina do canal e o resultado da busca sao uma GRADE de cartoes.
//
// CARTAO: capa 16:9 (quadrada na musica) com a duracao no canto (AO VIVO em
// vermelho), a barra vermelha do quanto foi visto, o titulo, o canal e
// "visualizacoes · quando".
//
// OK toca (retomando do ponto salvo). SEGURAR OK (ctxlista.h) ou MENU abre o
// menu do item: continuar, do comeco, Assistir depois / Salvar, inscrever-se,
// abrir canal, tirar do historico. Os que alternam deixam o menu aberto.
#include "legacytubeui.h"
#include "legacytube.h"
#include "ltbib.h"
#include "ajustes.h"
#include "ctxlista.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TOPO     120.0f
#define BASE     (NV_TELA_H - 40.0f)
#define CAB_H     96.0f
#define ABA_H     56.0f
#define BUSCA_H   64.0f
#define PAD       32.0f
#define GAP       22.0f
#define TIT_SEC   44.0f    // titulo da prateleira
#define TXT_H     98.0f    // titulo + canal + meta abaixo da capa
#define SEC_GAP   26.0f
#define MAX_SEC    8
#define SEC_MAX   24       // cartoes por prateleira

enum { ABA_INICIO, ABA_INSCRICOES, ABA_HISTORICO, ABA_DEPOIS, ABA_CANAL };
enum { AC_TOCAR, AC_INICIO, AC_DEPOIS, AC_INSCREVER, AC_CANAL, AC_TIRAR_HIST, AC_N };
enum { Z_ABAS, Z_BUSCA, Z_CONTEUDO };

static int modo, sair, pediuRelogio, digitando;
static int aba, abaAntesCanal, cursorAba, zona;
static char consulta[200], canalNome[100], canalUrl[160], abrindoId[24];
static Uint32 proximaCopia;
static unsigned feedSubs;               // impressao das inscricoes do ultimo feed pedido
static Uint32 feedQuando, kioskQuando;
static CtxHold hold;
static int focoInicial;                 // na abertura: vai a primeira prateleira quando ela aparecer

// PRATELEIRAS (Inicio sem busca).
typedef struct {
  char titulo[64];
  LtItem itens[SEC_MAX];
  float prog[SEC_MAX];
  int n, col, carregando;
  float rolX;
} Secao;
static Secao secs[MAX_SEC];
static int nSecs, fSec;
static float rolY;

// GRADE (as outras abas, o canal e a busca).
static LtItem grade[LT_MAX_ITENS];
static float gradeProg[LT_MAX_ITENS];
static int nGrade, fIdx;

// Menu do item.
static int menuAberto, menuFoco, menuN, menuAcoes[AC_N];
static LtItem menuItem;

static int abasDoModo(int *v) {
  int n = 0;
  v[n++] = ABA_INICIO;
  if (modo == LT_VIDEOS) v[n++] = ABA_INSCRICOES;
  v[n++] = ABA_HISTORICO;
  v[n++] = ABA_DEPOIS;
  return n;
}
// Posicoes da fileira: as abas e, no LegacyTube, o botao de qualidade.
static int posicoesFileira(void) { int v[4]; return abasDoModo(v) + (modo == LT_VIDEOS ? 1 : 0); }

static const char *nomeAba(int a) {
  switch (a) {
    case ABA_INICIO: return i18n("Início");
    case ABA_INSCRICOES: return i18n("Inscrições");
    case ABA_HISTORICO: return i18n("Histórico");
    case ABA_DEPOIS: return modo == LT_MUSICA ? i18n("Salvas") : i18n("Assistir depois");
    default: return canalNome;
  }
}

static int emPrateleiras(void) { return aba == ABA_INICIO && !consulta[0]; }
static int temBusca(void) { return aba == ABA_INICIO; }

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

// As fileiras dos kiosks: na abertura, de novo depois de 20 min ou se falharam.
static void garantirKiosks(Uint32 agora, int forcar) {
  int vencido = !kioskQuando || agora - kioskQuando >= 20u * 60u * 1000u;
  for (int k = 0; k < LT_KIOSKS; k++) {
    int est;
    if (modo == LT_MUSICA && k != LT_K_MUSICA) continue;
    est = legacytube_estado_slot(LT_SLOT_K0 + k);
    if (est == LT_CARREGANDO) continue;
    if (forcar || vencido || est != LT_PRONTO) legacytube_kiosk(k);
  }
  if (forcar || vencido) kioskQuando = agora ? agora : 1;
}

static void irAba(int a) {
  if (a == aba) return;
  aba = a;
  zona = Z_ABAS; fIdx = 0; rolY = 0.0f; proximaCopia = 0;
  if (a == ABA_INSCRICOES) garantirFeed(SDL_GetTicks(), 0);
}

void legacytubeui_abrir(int m) {
  Uint32 agora = SDL_GetTicks();
  modo = m == LT_MUSICA ? LT_MUSICA : LT_VIDEOS;
  sair = pediuRelogio = digitando = 0;
  aba = abaAntesCanal = ABA_INICIO; cursorAba = 0;
  zona = Z_BUSCA; fSec = 0; fIdx = 0; rolY = 0.0f;
  for (int i = 0; i < MAX_SEC; i++) { secs[i].col = 0; secs[i].rolX = 0.0f; }
  consulta[0] = canalNome[0] = canalUrl[0] = abrindoId[0] = 0; proximaCopia = 0;
  menuAberto = 0; feedQuando = 0;
  ctxhold_cancelar(&hold);
  focoInicial = 1;
  garantirKiosks(agora, 0);
  if (modo == LT_VIDEOS && legacytube_bib()->nSubs) garantirFeed(agora, 0);
}
int legacytubeui_quer_sair(void) { return sair; }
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
  aba = abaAntesCanal; zona = Z_CONTEUDO; fIdx = 0; rolY = 0.0f; proximaCopia = 0;
}

static void abrirCanal(const LtItem *it) {
  if (!it->canalUrl[0]) return;
  if (aba != ABA_CANAL) abaAntesCanal = aba;
  snprintf(canalNome, sizeof canalNome, "%s", it->canal);
  snprintf(canalUrl, sizeof canalUrl, "%s", it->canalUrl);
  aba = ABA_CANAL; zona = Z_CONTEUDO; fIdx = 0; rolY = 0.0f; proximaCopia = 0;
  legacytube_canal(canalUrl);
}

// --- o item em foco -------------------------------------------------------------
static LtItem *itemFocado(void) {
  if (zona != Z_CONTEUDO) return NULL;
  if (emPrateleiras()) {
    if (fSec < 0 || fSec >= nSecs || secs[fSec].col < 0 || secs[fSec].col >= secs[fSec].n) return NULL;
    return &secs[fSec].itens[secs[fSec].col];
  }
  return fIdx >= 0 && fIdx < nGrade ? &grade[fIdx] : NULL;
}

static void tocarItem(const LtItem *it, int doInicio) {
  if (!it || legacytube_resolvendo()) return;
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
    if (aba != ABA_CANAL) menuAcoes[menuN++] = AC_CANAL;
  }
  if (ltbib_hist_achar(legacytube_bib(), it->id)) menuAcoes[menuN++] = AC_TIRAR_HIST;
  menuFoco = 0;
  menuAberto = 1;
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

static void executarAcao(int ac) {
  LtBib *b = legacytube_bib();
  switch (ac) {
    case AC_TOCAR: menuAberto = 0; tocarItem(&menuItem, 0); break;
    case AC_INICIO: menuAberto = 0; tocarItem(&menuItem, 1); break;
    case AC_DEPOIS:
      ltbib_depois_alternar(b, modo, &menuItem, (long long)time(NULL));
      legacytube_bib_gravar(); proximaCopia = 0;
      break;
    case AC_INSCREVER:
      ltbib_sub_alternar(b, menuItem.canalUrl, menuItem.canal, menuItem.avatar);
      legacytube_bib_gravar(); proximaCopia = 0;
      if (modo == LT_VIDEOS) garantirFeed(SDL_GetTicks(), 0);
      break;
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

// --- navegacao --------------------------------------------------------------------
static int colunasGrade(void) { return modo == LT_MUSICA ? 6 : 4; }

static void irParaAbas(void) {
  int v[4], nAbas = abasDoModo(v);
  zona = Z_ABAS; cursorAba = 0;
  for (int i = 0; i < nAbas; i++) if (v[i] == aba) cursorAba = i;
}

static void eventoConteudo(SDL_Keycode k) {
  if (emPrateleiras()) {
    Secao *s = fSec >= 0 && fSec < nSecs ? &secs[fSec] : NULL;
    switch (k) {
      case SDLK_UP:
        if (fSec > 0) fSec--;
        else zona = Z_BUSCA;
        break;
      case SDLK_DOWN: if (fSec < nSecs - 1) fSec++; break;
      case SDLK_LEFT:
        if (s && s->col > 0) s->col--;
        else sair = 1;
        break;
      case SDLK_RIGHT: if (s && s->col < s->n - 1) s->col++; break;
      default: break;
    }
    return;
  }
  { int c = colunasGrade();
    switch (k) {
      case SDLK_UP:
        if (fIdx >= c) fIdx -= c;
        else if (temBusca()) zona = Z_BUSCA;
        else irParaAbas();
        break;
      case SDLK_DOWN:
        if (fIdx + c < nGrade) fIdx += c;
        else if (fIdx / c < (nGrade - 1) / c) fIdx = nGrade - 1;   // ultima fileira, mais curta
        break;
      case SDLK_LEFT:
        if (fIdx % c > 0) fIdx--;
        else sair = 1;
        break;
      case SDLK_RIGHT: if (fIdx % c < c - 1 && fIdx + 1 < nGrade) fIdx++; break;
      default: break;
    }
  }
}

static int temConteudo(void) { return emPrateleiras() ? nSecs > 0 : nGrade > 0; }

void legacytubeui_evento(const SDL_Event *e) {
  int v[4], nAbas = abasDoModo(v);
  pediuRelogio = 0;
  if (teclado_aberto()) { teclado_evento(e); return; }
  // Segurar OK num cartao: o menu. O toque curto toca (no KEYUP).
  switch (ctxhold_evento(&hold, e, !menuAberto && itemFocado() != NULL)) {
    case CTXH_CONSUMIDO: return;
    case CTXH_TOQUE: tocarItem(itemFocado(), 0); return;
    case CTXH_LONGO: abrirMenu(itemFocado()); return;
    default: break;
  }
  if (e->type != SDL_KEYDOWN) return;
  focoInicial = 0;
  if (menuAberto) { eventoMenu(&e->key); return; }
  switch (e->key.keysym.sym) {
    case SDLK_MENU: case SDLK_APPLICATION:
      abrirMenu(itemFocado());
      return;
    case SDLK_AC_BACK: case SDLK_ESCAPE: case SDLK_BACKSPACE:
      if (aba == ABA_CANAL) voltarDoCanal();
      else if (aba == ABA_INICIO && consulta[0]) {   // sai da busca: as prateleiras de novo
        consulta[0] = 0; zona = Z_BUSCA; proximaCopia = 0;
      } else sair = 1;
      return;
    default: break;
  }
  if (zona == Z_CONTEUDO) {
    if (e->key.keysym.sym == SDLK_RETURN || e->key.keysym.sym == SDLK_KP_ENTER) {
      tocarItem(itemFocado(), 0);   // celula sem item: so por garantia
      return;
    }
    eventoConteudo(e->key.keysym.sym);
    return;
  }
  if (zona == Z_BUSCA) {
    switch (e->key.keysym.sym) {
      case SDLK_UP: irParaAbas(); break;
      case SDLK_DOWN: if (temConteudo()) { zona = Z_CONTEUDO; if (emPrateleiras()) fSec = 0; else fIdx = 0; } break;
      case SDLK_LEFT: sair = 1; break;
      case SDLK_RETURN: case SDLK_KP_ENTER: abrirBusca(); break;
      default: break;
    }
    return;
  }
  // Fileira de abas.
  switch (e->key.keysym.sym) {
    case SDLK_UP: pediuRelogio = 1; break;
    case SDLK_DOWN:
      if (temBusca()) zona = Z_BUSCA;
      else if (temConteudo()) { zona = Z_CONTEUDO; fIdx = 0; }
      break;
    case SDLK_RIGHT:
      if (cursorAba < posicoesFileira() - 1) cursorAba++;
      if (cursorAba < nAbas) irAba(v[cursorAba]);
      break;
    case SDLK_LEFT:
      if (aba == ABA_CANAL) voltarDoCanal();
      else if (cursorAba > 0) { cursorAba--; irAba(v[cursorAba]); }
      else sair = 1;
      break;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (cursorAba >= nAbas) {   // o botao de qualidade
        LtBib *b = legacytube_bib();
        b->qualidade = ltbib_qualidade_proxima(b->qualidade);
        legacytube_bib_gravar();
      } else if (v[cursorAba] == ABA_INSCRICOES) garantirFeed(SDL_GetTicks(), 1);   // OK na aba: atualiza
      else if (v[cursorAba] == ABA_INICIO && aba == ABA_INICIO) garantirKiosks(SDL_GetTicks(), 1);
      else irAba(v[cursorAba]);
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
  s->carregando = est == LT_CARREGANDO && !s->n;
  memset(s->prog, 0, sizeof s->prog);
  // O ponto ja visto aparece tambem nas fileiras da rede.
  for (int i = 0; i < s->n; i++) {
    const LtbEntrada *h = ltbib_hist_achar(legacytube_bib(), s->itens[i].id);
    if (h && h->dur > 0) s->prog[i] = (float)(h->pos / h->dur);
  }
}

// Acrescenta a prateleira se ela tem cartoes (ou ainda esta chegando). Guarda a
// coluna e a rolagem de quem ja estava no mesmo lugar.
static void secaoAcrescentar(const Secao *nova) {
  Secao *s;
  if (nSecs >= MAX_SEC || (!nova->n && !nova->carregando)) return;
  s = &secs[nSecs];
  if (strcmp(s->titulo, nova->titulo)) { s->col = 0; s->rolX = 0.0f; }
  snprintf(s->titulo, sizeof s->titulo, "%s", nova->titulo);
  memcpy(s->itens, nova->itens, sizeof(LtItem) * (size_t)nova->n);
  memcpy(s->prog, nova->prog, sizeof(float) * (size_t)nova->n);
  s->n = nova->n; s->carregando = nova->carregando;
  if (s->col >= s->n) s->col = s->n ? s->n - 1 : 0;
  nSecs++;
}

static void montarPrateleiras(void) {
  static Secao tmp;
  LtBib *b = legacytube_bib();
  int antes = nSecs;
  nSecs = 0;
  if (modo == LT_VIDEOS) {
    static const int ordem[] = { LT_K_AO_VIVO, LT_K_MUSICA, LT_K_GAMES, LT_K_PODCASTS, LT_K_FILMES };
    const char *nomes[LT_KIOSKS];
    nomes[LT_K_AO_VIVO] = i18n("Ao vivo"); nomes[LT_K_MUSICA] = i18n("Música em alta");
    nomes[LT_K_GAMES] = i18n("Jogos"); nomes[LT_K_PODCASTS] = i18n("Podcasts");
    nomes[LT_K_FILMES] = i18n("Filmes e séries");
    snprintf(tmp.titulo, sizeof tmp.titulo, "%s", i18n("Continuar assistindo"));
    secaoDaBib(&tmp, b->hist, b->nHist, 1, 1); secaoAcrescentar(&tmp);
    if (b->nSubs) {
      snprintf(tmp.titulo, sizeof tmp.titulo, "%s", i18n("Das suas inscrições"));
      secaoDoSlot(&tmp, LT_SLOT_FEED); secaoAcrescentar(&tmp);
    }
    snprintf(tmp.titulo, sizeof tmp.titulo, "%s", i18n("Assistir depois"));
    secaoDaBib(&tmp, b->depois, b->nDepois, 0, 0); secaoAcrescentar(&tmp);
    for (int i = 0; i < (int)(sizeof ordem / sizeof ordem[0]); i++) {
      snprintf(tmp.titulo, sizeof tmp.titulo, "%s", nomes[ordem[i]]);
      secaoDoSlot(&tmp, LT_SLOT_K0 + ordem[i]); secaoAcrescentar(&tmp);
    }
  } else {
    snprintf(tmp.titulo, sizeof tmp.titulo, "%s", i18n("Tocadas recentemente"));
    secaoDaBib(&tmp, b->hist, b->nHist, 0, 0); secaoAcrescentar(&tmp);
    snprintf(tmp.titulo, sizeof tmp.titulo, "%s", i18n("Salvas"));
    secaoDaBib(&tmp, b->depois, b->nDepois, 0, 0); secaoAcrescentar(&tmp);
    snprintf(tmp.titulo, sizeof tmp.titulo, "%s", i18n("Música em alta"));
    secaoDoSlot(&tmp, LT_SLOT_K0 + LT_K_MUSICA); secaoAcrescentar(&tmp);
  }
  for (int i = nSecs; i < antes && i < MAX_SEC; i++) secs[i].titulo[0] = 0;
  if (fSec >= nSecs) fSec = nSecs ? nSecs - 1 : 0;
}

static void montarGrade(void) {
  LtBib *b;
  nGrade = 0;
  memset(gradeProg, 0, sizeof gradeProg);
  switch (aba) {
    case ABA_INICIO: nGrade = legacytube_itens_slot(LT_SLOT_INICIO, grade, LT_MAX_ITENS); break;
    case ABA_INSCRICOES: nGrade = legacytube_itens_slot(LT_SLOT_FEED, grade, LT_MAX_ITENS); break;
    case ABA_CANAL: nGrade = legacytube_itens_slot(LT_SLOT_CANAL, grade, LT_MAX_ITENS); break;
    case ABA_HISTORICO: case ABA_DEPOIS: {
      const LtbEntrada *v;
      int n;
      b = legacytube_bib();
      v = aba == ABA_HISTORICO ? b->hist : b->depois;
      n = aba == ABA_HISTORICO ? b->nHist : b->nDepois;
      for (int i = 0; i < n && nGrade < LT_MAX_ITENS; i++) {
        if (v[i].modo != modo) continue;   // historico de musica nao aparece no LegacyTube
        grade[nGrade++] = v[i].it;
      }
      break; }
    default: break;
  }
  b = legacytube_bib();
  for (int i = 0; i < nGrade; i++) {
    const LtbEntrada *h = ltbib_hist_achar(b, grade[i].id);
    if (h && h->dur > 0 && modo != LT_MUSICA) gradeProg[i] = (float)(h->pos / h->dur);
  }
  if (fIdx >= nGrade) fIdx = nGrade ? nGrade - 1 : 0;
}

// --- medidas ----------------------------------------------------------------------------
static GfxRect painel(void) {
  float x0 = 48.0f + ajustes_rail_largura_fixa();
  GfxRect r = { x0, TOPO, NV_TELA_W - 40.0f - x0, BASE - TOPO };
  return r;
}
// Largura do cartao: na grade, `colunasGrade` por fileira; na prateleira, um
// pouco menor para o proximo cartao aparecer cortado (da para ver que ha mais).
static float cartaoW(int prateleira) {
  GfxRect r = painel();
  float w = r.w - 2.0f * PAD;
  float c = (float)colunasGrade() + (prateleira ? 0.35f : 0.0f);
  return (w - GAP * ((float)colunasGrade() - (prateleira ? 0.0f : 1.0f))) / c;
}
static float capaH(float cw) { return modo == LT_MUSICA ? cw : cw * 9.0f / 16.0f; }
static float alturaSecao(void) { float cw = cartaoW(1); return TIT_SEC + capaH(cw) + TXT_H + SEC_GAP; }
static float alturaFileiraGrade(void) { float cw = cartaoW(0); return capaH(cw) + TXT_H + GAP; }
static float topoConteudo(void) { GfxRect r = painel(); return r.y + CAB_H + ABA_H + (temBusca() ? BUSCA_H + 16.0f : 0.0f) + 8.0f; }

static float aproxima(float de, float para, float dt) {
  float k = dt * 14.0f;
  if (k > 1.0f || k <= 0.0f) k = 1.0f;
  return de + (para - de) * k;
}

void legacytubeui_atualizar(float dt, Uint32 agora) {
  if (teclado_aberto()) teclado_atualizar(dt, agora);
  if (digitando && !teclado_aberto()) {
    int r = teclado_resultado();
    digitando = 0;
    if (r == TECLADO_PRONTO) {
      snprintf(consulta, sizeof consulta, "%s", teclado_texto());
      zona = Z_BUSCA; fIdx = 0; rolY = 0.0f; proximaCopia = 0;
      if (consulta[0]) legacytube_buscar(modo, consulta);
    }
  }
  if (ctxhold_passo(&hold, agora, 1)) { if (abrirMenu(itemFocado())) ctxhold_cancelar(&hold); }
  if (!legacytube_resolvendo()) abrindoId[0] = 0;
  if (!proximaCopia || agora >= proximaCopia) {
    if (emPrateleiras()) montarPrateleiras(); else montarGrade();
    if (zona == Z_CONTEUDO && !temConteudo()) zona = temBusca() ? Z_BUSCA : Z_ABAS;
    if (focoInicial && emPrateleiras() && nSecs && (secs[0].n || nSecs > 1)) {
      if (zona == Z_BUSCA) { zona = Z_CONTEUDO; fSec = secs[0].n ? 0 : 1; }
      focoInicial = 0;
    }
    proximaCopia = agora + 300u;
  }
  // Rolagem: a fileira em foco inteira na area; na prateleira, o cartao em foco.
  { GfxRect r = painel();
    float util = r.y + r.h - 16.0f - topoConteudo();
    float alvoY = 0.0f, linhaH;
    if (emPrateleiras()) {
      linhaH = alturaSecao();
      if (zona == Z_CONTEUDO) alvoY = (float)fSec * linhaH;
      for (int i = 0; i < nSecs; i++) {
        float cw = cartaoW(1), visivel = r.w - 2.0f * PAD;
        float alvoX = (float)secs[i].col * (cw + GAP);
        float maxX = (float)secs[i].n * (cw + GAP) - GAP - visivel;
        // O cartao em foco fica a uma coluna da borda (o anterior aparece).
        alvoX = alvoX - (cw + GAP) * 0.5f;
        if (alvoX > maxX) alvoX = maxX;
        if (alvoX < 0.0f) alvoX = 0.0f;
        secs[i].rolX = aproxima(secs[i].rolX, alvoX, dt);
      }
    } else {
      linhaH = alturaFileiraGrade();
      if (zona == Z_CONTEUDO) alvoY = (float)(fIdx / colunasGrade()) * linhaH;
    }
    if (alvoY + linhaH > util) alvoY = alvoY + linhaH - util; else alvoY = 0.0f;
    if (zona != Z_CONTEUDO) alvoY = 0.0f;
    rolY = aproxima(rolY, alvoY, dt); }
}

// --- desenho ------------------------------------------------------------------------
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

static void selo(float xDir, float yBase, const char *txt, float cr, float cg, float cb, float ca) {
  TxtLinha t = txt_linha(TXT_ILHA_HORA, txt, 255, 255, 255, 255);
  GfxRect r = { xDir - t.w - 16.0f, yBase - t.h - 8.0f, t.w + 16.0f, t.h + 8.0f };
  gfx_cor(r, 6.0f, cr, cg, cb, ca);
  txt_desenhar(t, r.x + 8.0f, r.y + 4.0f);
}

static void cartao(float x, float y, float cw, const LtItem *it, float prog, int focado) {
  float ch = capaH(cw);
  GfxRect capa = { x, y, cw, ch };
  GLuint tex = it->capa[0] ? tex_obter_larg(it->capa, cw) : 0;
  char dur[24], qd[48], meta[160], vw[32];
  TxtLinha tt, tc, tm;
  if (focado) gfx_cor((GfxRect){ x - 5.0f, y - 5.0f, cw + 10.0f, ch + 10.0f }, 17.0f, 0.953f, 0.949f, 0.937f, 1.0f);
  ajustes_ui_neutro(capa, 12, 0.10f);
  if (tex) gfx_textura(capa, tex);
  else gfx_icone((GfxRect){ x + cw * 0.5f - 16.0f, y + ch * 0.5f - 16.0f, 32.0f, 32.0f },
                 modo == LT_MUSICA ? "aj_music" : "aj_video", 0.953f, 0.949f, 0.937f, 0.45f);
  // Duracao (ou AO VIVO) no canto de baixo.
  if (it->vivo) selo(x + cw - 10.0f, y + ch - 10.0f, i18n("AO VIVO"), 0.80f, 0.10f, 0.12f, 0.95f);
  else if (it->duracao > 0) {
    tempoTxt((double)it->duracao, dur, sizeof dur);
    selo(x + cw - 10.0f, y + ch - (prog > 0.01f ? 16.0f : 10.0f), dur, 0.0f, 0.0f, 0.0f, 0.78f);
  }
  // Quanto ja foi visto: a barra vermelha no pe da capa.
  if (prog > 0.01f && !it->vivo) {
    GfxRect fundo = { x, y + ch - 5.0f, cw, 5.0f };
    gfx_cor(fundo, 0.0f, 1.0f, 1.0f, 1.0f, 0.30f);
    fundo.w *= prog > 1.0f ? 1.0f : prog;
    gfx_cor(fundo, 0.0f, 0.90f, 0.12f, 0.12f, 1.0f);
  }
  // Abrindo este: veu e o aviso em cima da capa.
  if (abrindoId[0] && !strcmp(abrindoId, it->id) && legacytube_resolvendo()) {
    TxtLinha ta = txt_linha(TXT_ILHA_ITEM, i18n("Abrindo…"), 255, 255, 255, 255);
    gfx_cor(capa, 12.0f, 0.0f, 0.0f, 0.0f, 0.55f);
    txt_desenhar(ta, x + (cw - ta.w) * 0.5f, y + (ch - ta.h) * 0.5f);
  } else if (focado) {
    float d = ch * 0.30f;
    gfx_cor((GfxRect){ x + (cw - d) * 0.5f, y + (ch - d) * 0.5f, d, d }, d * 0.5f, 0.0f, 0.0f, 0.0f, 0.50f);
    gfx_icone((GfxRect){ x + cw * 0.5f - d * 0.22f, y + ch * 0.5f - d * 0.25f, d * 0.5f, d * 0.5f },
              "aj_play", 1.0f, 1.0f, 1.0f, 0.95f);
  }
  // Texto: titulo, canal, visualizacoes · quando.
  quandoTxt(it->quando, qd, sizeof qd);
  vw[0] = 0;
  if (it->views > 0) {
    char num[24];
    numeroCurto(it->views, num, sizeof num);
    snprintf(vw, sizeof vw, i18n("%s visualizações"), num);
  }
  snprintf(meta, sizeof meta, "%s%s%s", vw, vw[0] && qd[0] ? "  ·  " : "", qd);
  tt = txt_linha_corta(TXT_ILHA_ITEM, it->titulo, 243, 242, 239, 255, cw);
  tc = txt_linha_corta(TXT_ILHA_HORA, it->canal, 243, 242, 239, 255, cw);
  txt_desenhar_alpha(tt, x, y + ch + 12.0f, focado ? 1.0f : 0.88f);
  txt_desenhar_alpha(tc, x, y + ch + 16.0f + tt.h, 0.62f);
  if (meta[0]) {
    tm = txt_linha_corta(TXT_ILHA_HORA, meta, 243, 242, 239, 255, cw);
    txt_desenhar_alpha(tm, x, y + ch + 20.0f + tt.h + tc.h, 0.45f);
  }
}

// Cartao vazio enquanto a fileira chega.
static void cartaoEsqueleto(float x, float y, float cw, float a) {
  float ch = capaH(cw);
  ajustes_ui_neutro((GfxRect){ x, y, cw, ch }, 12, 0.06f * a);
  ajustes_ui_neutro((GfxRect){ x, y + ch + 14.0f, cw * 0.8f, 18.0f }, 6, 0.06f * a);
  ajustes_ui_neutro((GfxRect){ x, y + ch + 42.0f, cw * 0.5f, 14.0f }, 6, 0.05f * a);
}

// Uma pilula da fileira de abas. Devolve a largura.
static float pilula(const char *rot, float x, float yc, int selecionada, int focada) {
  TxtLinha t = txt_linha(TXT_ILHA_SEG, rot, 243, 242, 239, 255);
  GfxRect r = { x, yc - 20.0f, t.w + 36.0f, 40.0f };
  if (focada) ajustes_ui_foco_linha(r, 20);
  else if (selecionada) ajustes_ui_neutro(r, 20, 0.14f);
  txt_desenhar_alpha(t, x + 18.0f, yc - t.h * 0.5f, selecionada || focada ? 1.0f : 0.6f);
  return r.w;
}

static void desenharMenu(GfxRect tela) {
  float w = 560.0f, lh = 64.0f, h = 108.0f + lh * (float)menuN;
  GfxRect r = { tela.x + tela.w - w - 32.0f, tela.y + (tela.h - h) * 0.5f, w, h };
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

static void desenharPrateleiras(GfxRect r, float y0) {
  float cw = cartaoW(1), ch = capaH(cw), hSec = alturaSecao();
  float fundo = r.y + r.h - 12.0f;
  for (int i = 0; i < nSecs; i++) {
    Secao *s = &secs[i];
    float ys = y0 + (float)i * hSec - rolY, yc = ys + TIT_SEC;
    int foco = zona == Z_CONTEUDO && fSec == i && !menuAberto;
    TxtLinha t;
    if (ys + hSec < y0 || ys > fundo) continue;
    t = txt_linha_corta(TXT_ILHA_NOME, s->titulo, 243, 242, 239, 255, r.w - 2.0f * PAD);
    // O titulo que rolou para cima da area nao passa por cima da busca.
    if (ys + 4.0f >= y0) txt_desenhar_alpha(t, r.x + PAD, ys + (TIT_SEC - t.h) * 0.5f - 4.0f, foco ? 1.0f : 0.78f);
    gfx_recorte(r.x + PAD - 8.0f, (yc - 8.0f > y0 ? yc - 8.0f : y0), r.w - 2.0f * PAD + 16.0f,
                (yc + ch + TXT_H < fundo ? yc + ch + TXT_H : fundo) - (yc - 8.0f > y0 ? yc - 8.0f : y0));
    if (s->carregando) {
      for (int k = 0; k < colunasGrade() + 1; k++) cartaoEsqueleto(r.x + PAD + (float)k * (cw + GAP), yc, cw, 1.0f);
    } else {
      for (int k = 0; k < s->n; k++) {
        float x = r.x + PAD + (float)k * (cw + GAP) - s->rolX;
        if (x + cw < r.x || x > r.x + r.w) continue;
        cartao(x, yc, cw, &s->itens[k], modo == LT_MUSICA ? 0.0f : s->prog[k], foco && s->col == k);
      }
    }
    gfx_sem_recorte();
  }
}

static void desenharGrade(GfxRect r, float y0) {
  float cw = cartaoW(0), hLin = alturaFileiraGrade();
  int c = colunasGrade();
  gfx_recorte(r.x, y0 - 8.0f, r.w, r.y + r.h - 12.0f - (y0 - 8.0f));
  for (int i = 0; i < nGrade; i++) {
    float x = r.x + PAD + (float)(i % c) * (cw + GAP);
    float y = y0 + (float)(i / c) * hLin - rolY;
    if (y + hLin < y0) continue;
    if (y > r.y + r.h) break;
    cartao(x, y, cw, &grade[i], gradeProg[i], zona == Z_CONTEUDO && fIdx == i && !menuAberto);
  }
  gfx_sem_recorte();
}

void legacytubeui_desenhar(Uint32 agora) {
  GfxRect r = painel();
  int remota = !emPrateleiras() && (aba == ABA_INICIO || aba == ABA_INSCRICOES || aba == ABA_CANAL);
  int slot = aba == ABA_INSCRICOES ? LT_SLOT_FEED : aba == ABA_CANAL ? LT_SLOT_CANAL : LT_SLOT_INICIO;
  int est = remota ? legacytube_estado_slot(slot) : LT_PRONTO;
  int v[4], nAbas = abasDoModo(v);
  char sub[300];
  const char *nome = modo == LT_MUSICA ? "LegacyMusic" : "LegacyTube";
  float yLista;
  ajustes_ui_fundo();
  { float x = ajustes_ilha_x() + 202.0f;
    TxtLinha tit = txt_linha(TXT_AJ_TIT28, nome, 243, 242, 239, 255);
    TxtLinha s = txt_linha_corta(TXT_AJ_ESTADO, modo == LT_MUSICA
                                   ? i18n("Músicas do YouTube Music, com os trechos sem música pulados.")
                                   : i18n("Vídeos do YouTube, com o patrocínio pulado pelo SponsorBlock."),
                                 243, 242, 239, 255, NV_TELA_W - 60 - x - tit.w - 18);
    txt_desenhar(tit, x, 64 - tit.h * 0.5f);
    txt_desenhar_alpha(s, x + tit.w + 18, 64 - s.h * 0.5f, 0.62f); }

  ajustes_ui_ilha(r, 32, 0);
  // A linha de estado da aba.
  if (!legacytube_disponivel()) snprintf(sub, sizeof sub, "%s", i18n("Disponível no Android por enquanto."));
  else if (remota && est == LT_CARREGANDO) snprintf(sub, sizeof sub, "%s", i18n("Carregando…"));
  else if (remota && est == LT_ERRO) snprintf(sub, sizeof sub, i18n("Não deu para carregar: %s"), legacytube_erro_slot(slot));
  else if (aba == ABA_INICIO && consulta[0]) snprintf(sub, sizeof sub, i18n("Resultados para “%s”"), consulta);
  else if (emPrateleiras() && !nSecs) snprintf(sub, sizeof sub, "%s", i18n("Carregando…"));
  else if (aba == ABA_INSCRICOES && legacytube_bib()->nSubs) snprintf(sub, sizeof sub, "%s", i18n("Vídeos novos dos canais que você segue"));
  else if (aba == ABA_INSCRICOES) snprintf(sub, sizeof sub, "%s", i18n("Nenhuma inscrição ainda. Segure OK num vídeo e escolha Inscrever-se."));
  else if (aba == ABA_HISTORICO && !nGrade) snprintf(sub, sizeof sub, "%s", i18n("Nada assistido ainda."));
  else if (aba == ABA_DEPOIS && !nGrade)
    snprintf(sub, sizeof sub, "%s", modo == LT_MUSICA ? i18n("Nenhuma música salva. Segure OK numa música para salvar.")
                                                      : i18n("Nada em Assistir depois. Segure OK num vídeo para guardar."));
  else snprintf(sub, sizeof sub, "%s", i18n("Segure para opções"));
  ajustes_ui_kicker(aba == ABA_CANAL ? canalNome : nomeAba(aba), r.x + 32.0f, r.y + 28.0f, 1);
  txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_APOIO, sub, 243, 242, 239, 255, r.w - 64.0f),
                     r.x + 32.0f, r.y + 52.0f, 0.48f);

  // A fileira de abas (e a qualidade, no LegacyTube).
  { float x = r.x + 20.0f, yc = r.y + CAB_H + ABA_H * 0.5f - 6.0f;
    for (int i = 0; i < nAbas; i++)
      x += pilula(nomeAba(v[i]), x, yc, v[i] == aba, zona == Z_ABAS && cursorAba == i) + 10.0f;
    if (modo == LT_VIDEOS) {
      char q[64];
      snprintf(q, sizeof q, "%s · %dp", i18n("Qualidade"), legacytube_bib()->qualidade);
      x += 14.0f;
      pilula(q, x, yc, 0, zona == Z_ABAS && cursorAba == nAbas);
    } }
  yLista = r.y + CAB_H + ABA_H;

  // A linha de busca (so no Inicio).
  if (temBusca()) {
    GfxRect b = { r.x + 16.0f, yLista, r.w - 32.0f, BUSCA_H };
    float yc = b.y + b.h * 0.5f;
    TxtLinha t = txt_linha_corta(TXT_ILHA_ITEM, consulta[0] ? consulta
                                 : (modo == LT_MUSICA ? i18n("Buscar músicas") : i18n("Buscar vídeos")),
                                 243, 242, 239, 255, b.w - 90.0f);
    if (zona == Z_BUSCA && !menuAberto) ajustes_ui_foco_linha(b, 20);
    else ajustes_ui_neutro(b, 20, 0.05f);
    gfx_icone((GfxRect){ b.x + 22.0f, yc - 12.0f, 24.0f, 24.0f }, "aj_search", 0.953f, 0.949f, 0.937f, 0.8f);
    txt_desenhar_alpha(t, b.x + 62.0f, yc - t.h * 0.5f, consulta[0] ? 1.0f : 0.55f);
  }

  if (emPrateleiras()) desenharPrateleiras(r, topoConteudo());
  else desenharGrade(r, topoConteudo());
  if (menuAberto) { ajustes_ui_veu(); desenharMenu(r); }
  if (teclado_aberto()) teclado_desenhar(agora);
}
