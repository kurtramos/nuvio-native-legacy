// Ver legacytubeui.h.
//
// ABAS. LegacyTube: Inicio (em alta / busca), Inscricoes (videos novos dos
// canais seguidos), Historico e Assistir depois, mais o botao de qualidade no
// fim da fileira. LegacyMusic: Inicio, Historico e Salvas. "Abrir canal" mostra
// a pagina do canal no lugar da lista (VOLTAR sai dela).
//
// FOCO: -1 a fileira de abas, 0 a linha de busca (so no Inicio), 1..n a lista.
// OK toca (retomando do ponto salvo); → abre o menu do item: continuar, do
// comeco, Assistir depois / Salvar, inscrever-se, abrir canal, tirar do
// historico. Os botoes que alternam (salvar, inscrever) deixam o menu aberto
// para a pessoa ver o rotulo trocar.
#include "legacytubeui.h"
#include "legacytube.h"
#include "ltbib.h"
#include "ajustes.h"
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
#define BUSCA_H   72.0f
#define LINHA_H  112.0f
#define LINHA_GAP  8.0f

enum { ABA_INICIO, ABA_INSCRICOES, ABA_HISTORICO, ABA_DEPOIS, ABA_CANAL };
enum { AC_TOCAR, AC_INICIO, AC_DEPOIS, AC_INSCREVER, AC_CANAL, AC_TIRAR_HIST, AC_N };

static int modo, foco, sair, pediuRelogio, digitando, nItens;
static int aba, abaAntesCanal, cursorAba;
static float rolar;
static char consulta[200], canalNome[100], canalUrl[160];
static LtItem itens[LT_MAX_ITENS];
static float progresso[LT_MAX_ITENS];   // so no historico: 0..1
static Uint32 proximaCopia;
static unsigned feedSubs;               // impressao das inscricoes do ultimo feed pedido
static Uint32 feedQuando;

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

static void irAba(int a) {
  if (a == aba) return;
  aba = a;
  foco = -1; rolar = 0.0f; proximaCopia = 0;
  if (a == ABA_INSCRICOES) garantirFeed(SDL_GetTicks(), 0);
}

void legacytubeui_abrir(int m) {
  modo = m == LT_MUSICA ? LT_MUSICA : LT_VIDEOS;
  foco = 0; sair = pediuRelogio = digitando = 0; nItens = 0; rolar = 0.0f;
  aba = abaAntesCanal = ABA_INICIO; cursorAba = 0;
  consulta[0] = canalNome[0] = canalUrl[0] = 0; proximaCopia = 0;
  menuAberto = 0; feedQuando = 0;
  legacytube_buscar(modo, "");   // o inicio: em alta
}
int legacytubeui_quer_sair(void) { return sair; }
int legacytubeui_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }

static void abrirBusca(void) {
  teclado_abrir_com(modo == LT_MUSICA ? i18n("Buscar no LegacyMusic") : i18n("Buscar no LegacyTube"),
                    modo == LT_MUSICA ? i18n("Música, artista ou álbum") : i18n("Vídeo, canal ou assunto"),
                    120, NULL, consulta);
  digitando = 1;
}

static void abrirCanal(const LtItem *it) {
  if (!it->canalUrl[0]) return;
  if (aba != ABA_CANAL) abaAntesCanal = aba;
  snprintf(canalNome, sizeof canalNome, "%s", it->canal);
  snprintf(canalUrl, sizeof canalUrl, "%s", it->canalUrl);
  aba = ABA_CANAL; foco = 1; rolar = 0.0f; proximaCopia = 0;
  legacytube_canal(canalUrl);
}

// --- menu do item ---------------------------------------------------------------
static double retomadaDe(const LtItem *it) {
  const LtbEntrada *h = ltbib_hist_achar(legacytube_bib(), it->id);
  return h && modo != LT_MUSICA ? ltbib_retomada(h->pos, h->dur) : 0.0;
}

static void abrirMenu(const LtItem *it) {
  menuItem = *it;
  menuN = 0;
  menuAcoes[menuN++] = AC_TOCAR;
  if (retomadaDe(it) > 0) menuAcoes[menuN++] = AC_INICIO;
  menuAcoes[menuN++] = AC_DEPOIS;
  if (modo == LT_VIDEOS && it->canalUrl[0]) {
    menuAcoes[menuN++] = AC_INSCREVER;
    if (aba != ABA_CANAL) menuAcoes[menuN++] = AC_CANAL;
  }
  if (aba == ABA_HISTORICO) menuAcoes[menuN++] = AC_TIRAR_HIST;
  menuFoco = 0;
  menuAberto = 1;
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
    case AC_TOCAR: menuAberto = 0; if (!legacytube_resolvendo()) legacytube_tocar_de(modo, &menuItem, 0); break;
    case AC_INICIO: menuAberto = 0; if (!legacytube_resolvendo()) legacytube_tocar_de(modo, &menuItem, 1); break;
    case AC_DEPOIS:
      ltbib_depois_alternar(b, modo, &menuItem, (long long)time(NULL));
      legacytube_bib_gravar(); proximaCopia = 0;
      break;
    case AC_INSCREVER:
      ltbib_sub_alternar(b, menuItem.canalUrl, menuItem.canal, menuItem.avatar);
      legacytube_bib_gravar(); proximaCopia = 0;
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

static void eventoMenu(SDL_Keycode k) {
  switch (k) {
    case SDLK_UP: if (menuFoco > 0) menuFoco--; break;
    case SDLK_DOWN: if (menuFoco < menuN - 1) menuFoco++; break;
    case SDLK_RETURN: case SDLK_KP_ENTER: executarAcao(menuAcoes[menuFoco]); break;
    case SDLK_LEFT: case SDLK_AC_BACK: case SDLK_ESCAPE: case SDLK_BACKSPACE: menuAberto = 0; break;
    default: break;
  }
}

// --- eventos ----------------------------------------------------------------------
static int temBusca(void) { return aba == ABA_INICIO; }

void legacytubeui_evento(const SDL_Event *e) {
  int v[4], nAbas = abasDoModo(v);
  pediuRelogio = 0;
  if (teclado_aberto()) { teclado_evento(e); return; }
  if (e->type != SDL_KEYDOWN) return;
  if (menuAberto) { eventoMenu(e->key.keysym.sym); return; }
  switch (e->key.keysym.sym) {
    case SDLK_UP:
      if (foco > 1 || (foco == 1 && temBusca())) foco--;
      else if (foco >= 0) { foco = -1; cursorAba = 0; for (int i = 0; i < nAbas; i++) if (v[i] == aba) cursorAba = i; }
      else pediuRelogio = 1;
      break;
    case SDLK_DOWN:
      if (foco < 0) foco = temBusca() ? 0 : (nItens ? 1 : -1);
      else if (foco < nItens) foco++;
      break;
    case SDLK_RIGHT:
      if (foco < 0) {
        if (cursorAba < posicoesFileira() - 1) cursorAba++;
        if (cursorAba < nAbas) irAba(v[cursorAba]);
      } else if (foco >= 1 && foco - 1 < nItens) abrirMenu(&itens[foco - 1]);
      break;
    case SDLK_MENU: case SDLK_APPLICATION:
      if (foco >= 1 && foco - 1 < nItens) abrirMenu(&itens[foco - 1]);
      break;
    case SDLK_LEFT:
      if (foco < 0 && aba == ABA_CANAL) { aba = abaAntesCanal; foco = 1; rolar = 0.0f; proximaCopia = 0; }
      else if (foco < 0 && cursorAba > 0) { cursorAba--; irAba(v[cursorAba]); }
      else sair = 1;
      break;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (foco < 0) {
        if (cursorAba >= nAbas) {   // o botao de qualidade
          LtBib *b = legacytube_bib();
          b->qualidade = ltbib_qualidade_proxima(b->qualidade);
          legacytube_bib_gravar();
        } else if (v[cursorAba] == ABA_INSCRICOES) garantirFeed(SDL_GetTicks(), 1);   // OK na aba: atualiza
        else irAba(v[cursorAba]);
      } else if (foco == 0) abrirBusca();
      else if (foco - 1 < nItens && !legacytube_resolvendo()) legacytube_tocar(modo, &itens[foco - 1]);
      break;
    case SDLK_AC_BACK: case SDLK_ESCAPE: case SDLK_BACKSPACE:
      if (aba == ABA_CANAL) { aba = abaAntesCanal; foco = 1; rolar = 0.0f; proximaCopia = 0; }
      else sair = 1;
      break;
    default: break;
  }
}

// --- lista da aba -------------------------------------------------------------------
static void copiarLista(void) {
  LtBib *b;
  nItens = 0;
  switch (aba) {
    case ABA_INICIO: nItens = legacytube_itens_slot(LT_SLOT_INICIO, itens, LT_MAX_ITENS); break;
    case ABA_INSCRICOES: nItens = legacytube_itens_slot(LT_SLOT_FEED, itens, LT_MAX_ITENS); break;
    case ABA_CANAL: nItens = legacytube_itens_slot(LT_SLOT_CANAL, itens, LT_MAX_ITENS); break;
    case ABA_HISTORICO: case ABA_DEPOIS: {
      const LtbEntrada *v;
      int n;
      b = legacytube_bib();
      v = aba == ABA_HISTORICO ? b->hist : b->depois;
      n = aba == ABA_HISTORICO ? b->nHist : b->nDepois;
      for (int i = 0; i < n && nItens < LT_MAX_ITENS; i++) {
        if (v[i].modo != modo) continue;   // historico de musica nao aparece no LegacyTube
        itens[nItens] = v[i].it;
        progresso[nItens] = aba == ABA_HISTORICO && v[i].dur > 0 ? (float)(v[i].pos / v[i].dur) : 0.0f;
        nItens++;
      }
      break; }
    default: break;
  }
  if (aba != ABA_HISTORICO) memset(progresso, 0, sizeof progresso);
}

void legacytubeui_atualizar(float dt, Uint32 agora) {
  if (teclado_aberto()) teclado_atualizar(dt, agora);
  if (digitando && !teclado_aberto()) {
    int r = teclado_resultado();
    digitando = 0;
    if (r == TECLADO_PRONTO) {
      snprintf(consulta, sizeof consulta, "%s", teclado_texto());
      foco = 0; rolar = 0.0f;
      legacytube_buscar(modo, consulta);
    }
  }
  if (!proximaCopia || agora >= proximaCopia) {
    copiarLista();
    if (foco > nItens) foco = nItens;
    if (!temBusca() && foco == 0) foco = nItens ? 1 : -1;
    proximaCopia = agora + 300u;
  }
  { float topoLista = CAB_H + ABA_H + (temBusca() ? BUSCA_H : 0.0f) + 24.0f;
    float alvo = foco > 0 ? (float)(foco - 1) * (LINHA_H + LINHA_GAP) : 0.0f;
    float util = BASE - TOPO - topoLista - LINHA_H;
    if (alvo - rolar > util) rolar = alvo - util;
    if (alvo < rolar) rolar = alvo; }
}

// --- desenho ------------------------------------------------------------------------
static void duracaoTxt(const LtItem *it, char *d, size_t n) {
  if (it->vivo) { snprintf(d, n, "%s", i18n("Ao vivo")); return; }
  if (it->duracao <= 0) { d[0] = 0; return; }
  tempoTxt((double)it->duracao, d, n);
}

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

static void linha(GfxRect ln, const LtItem *it, float prog, int focado) {
  float capaW = modo == LT_MUSICA ? ln.h - 16.0f : (ln.h - 16.0f) * 16.0f / 9.0f;
  GfxRect capa = { ln.x + 12.0f, ln.y + 8.0f, capaW, ln.h - 16.0f };
  float x = capa.x + capa.w + 20.0f, yc = ln.y + ln.h * 0.5f, w = ln.x + ln.w - 20.0f - x;
  char sub[260], dur[24], qd[48];
  TxtLinha tt, ts;
  GLuint tex = it->capa[0] ? tex_obter_larg(it->capa, capa.w) : 0;
  if (focado) ajustes_ui_foco_linha(ln, 20);
  ajustes_ui_neutro(capa, 12, 0.07f);
  if (tex) gfx_textura(capa, tex);
  else gfx_icone((GfxRect){ capa.x + capa.w * 0.5f - 14.0f, yc - 14.0f, 28.0f, 28.0f },
                 modo == LT_MUSICA ? "aj_music" : "aj_video", 0.953f, 0.949f, 0.937f, 0.5f);
  // Quanto ja foi visto (historico): a barra no pe da capa.
  if (prog > 0.01f) {
    GfxRect fundo = { capa.x + 8.0f, capa.y + capa.h - 10.0f, capa.w - 16.0f, 4.0f };
    gfx_cor(fundo, 0.5f, 0.0f, 0.0f, 0.0f, 0.55f);
    fundo.w *= prog > 1.0f ? 1.0f : prog;
    gfx_cor(fundo, 0.5f, 0.953f, 0.949f, 0.937f, 0.95f);
  }
  duracaoTxt(it, dur, sizeof dur);
  quandoTxt(it->quando, qd, sizeof qd);
  snprintf(sub, sizeof sub, "%s%s%s%s%s", it->canal, dur[0] ? "  ·  " : "", dur, qd[0] ? "  ·  " : "", qd);
  tt = txt_linha_corta(TXT_ILHA_ITEM, it->titulo, 243, 242, 239, 255, w);
  ts = txt_linha_corta(TXT_ILHA_HORA, sub, 243, 242, 239, 255, w);
  txt_desenhar(tt, x, yc - (tt.h + 4 + ts.h) * 0.5f);
  txt_desenhar_alpha(ts, x, yc - (tt.h + 4 + ts.h) * 0.5f + tt.h + 4, 0.5f);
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

void legacytubeui_desenhar(Uint32 agora) {
  float x0 = 48.0f + ajustes_rail_largura_fixa();
  GfxRect r = { x0, TOPO, NV_TELA_W - 40.0f - x0, BASE - TOPO };
  int slot = aba == ABA_INSCRICOES ? LT_SLOT_FEED : aba == ABA_CANAL ? LT_SLOT_CANAL : LT_SLOT_INICIO;
  int remota = aba == ABA_INICIO || aba == ABA_INSCRICOES || aba == ABA_CANAL;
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
  else if (legacytube_resolvendo()) snprintf(sub, sizeof sub, "%s", i18n("Abrindo…"));
  else if (remota && est == LT_CARREGANDO) snprintf(sub, sizeof sub, "%s", i18n("Carregando…"));
  else if (remota && est == LT_ERRO) snprintf(sub, sizeof sub, i18n("Não deu para carregar: %s"), legacytube_erro_slot(slot));
  else if (aba == ABA_INICIO && consulta[0]) snprintf(sub, sizeof sub, i18n("Resultados para “%s”"), consulta);
  else if (aba == ABA_INICIO) snprintf(sub, sizeof sub, "%s", i18n("Em alta"));
  else if (aba == ABA_INSCRICOES && legacytube_bib()->nSubs) snprintf(sub, sizeof sub, "%s", i18n("Vídeos novos dos canais que você segue"));
  else if (aba == ABA_INSCRICOES) snprintf(sub, sizeof sub, "%s", i18n("Nenhuma inscrição ainda. Num vídeo, aperte → e escolha Inscrever-se."));
  else if (aba == ABA_HISTORICO && !nItens) snprintf(sub, sizeof sub, "%s", i18n("Nada assistido ainda."));
  else if (aba == ABA_DEPOIS && !nItens)
    snprintf(sub, sizeof sub, "%s", modo == LT_MUSICA ? i18n("Nenhuma música salva. Numa música, aperte → para salvar.")
                                                      : i18n("Nada em Assistir depois. Num vídeo, aperte → para guardar."));
  else snprintf(sub, sizeof sub, "%s", i18n("Aperte → num vídeo para mais opções"));
  ajustes_ui_kicker(aba == ABA_CANAL ? canalNome : nomeAba(aba), r.x + 32.0f, r.y + 28.0f, 1);
  txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_APOIO, sub, 243, 242, 239, 255, r.w - 64.0f),
                     r.x + 32.0f, r.y + 52.0f, 0.48f);

  // A fileira de abas (e a qualidade, no LegacyTube).
  { float x = r.x + 20.0f, yc = r.y + CAB_H + ABA_H * 0.5f - 6.0f;
    for (int i = 0; i < nAbas; i++)
      x += pilula(nomeAba(v[i]), x, yc, v[i] == aba, foco < 0 && cursorAba == i) + 10.0f;
    if (modo == LT_VIDEOS) {
      char q[64];
      snprintf(q, sizeof q, "%s · %dp", i18n("Qualidade"), legacytube_bib()->qualidade);
      x += 14.0f;
      pilula(q, x, yc, 0, foco < 0 && cursorAba == nAbas);
    } }
  yLista = r.y + CAB_H + ABA_H;

  // A linha de busca (so no Inicio).
  if (temBusca()) {
    GfxRect b = { r.x + 16.0f, yLista, r.w - 32.0f, BUSCA_H };
    float yc = b.y + b.h * 0.5f;
    TxtLinha t = txt_linha_corta(TXT_ILHA_ITEM, consulta[0] ? consulta
                                 : (modo == LT_MUSICA ? i18n("Buscar músicas") : i18n("Buscar vídeos")),
                                 243, 242, 239, 255, b.w - 90.0f);
    if (foco == 0) ajustes_ui_foco_linha(b, 20);
    else ajustes_ui_neutro(b, 20, 0.05f);
    gfx_icone((GfxRect){ b.x + 22.0f, yc - 12.0f, 24.0f, 24.0f }, "aj_search", 0.953f, 0.949f, 0.937f, 0.8f);
    txt_desenhar_alpha(t, b.x + 62.0f, yc - t.h * 0.5f, consulta[0] ? 1.0f : 0.55f);
    yLista += BUSCA_H;
  }

  { float y0 = yLista + 24.0f;
    gfx_recorte(r.x, y0, r.w, r.y + r.h - 12.0f - y0);
    for (int i = 0; i < nItens; i++) {
      GfxRect ln = { r.x + 16.0f, y0 + (float)i * (LINHA_H + LINHA_GAP) - rolar, r.w - 32.0f, LINHA_H };
      if (ln.y + ln.h < y0) continue;
      if (ln.y > r.y + r.h) break;
      linha(ln, &itens[i], progresso[i], foco == i + 1 && !menuAberto);
    }
    gfx_sem_recorte(); }
  if (menuAberto) { ajustes_ui_veu(); desenharMenu(r); }
  if (teclado_aberto()) teclado_desenhar(agora);
}
