// Ver lmusicaui.h.
//
// DESENHO (mockups MusicHome / MusicPlayer do lote 4, aprovados): a
// LegacyMusic com cara de app de musica, sem perder o idioma do Nuvio — fundo
// azul-marinho, vidro, pilulas, o anel BRANCO do foco, as fontes e os icones
// do app — e com a cor propria dela, o rosa LM_ROSA (lmanim.h), no logo, no
// progresso, no equalizador e nas marcas de "ligado".
//   - HOME: o logo a esquerda e as abas numa pilula de vidro centrada (Ouvir
//     agora, Explorar, Radio, Biblioteca e a lupa); "Escolhas para voce" em
//     cartoes grandes (a arte enche o cartao e aproxima devagar no foco, veu
//     embaixo, kicker/titulo/sub); capas quadradas em fileira; o item em foco
//     cresce com contorno branco, sombra e um brilho que passa uma vez; as
//     fileiras sobem em escada ao abrir; uma luz colorida deriva devagar no
//     fundo; a MINI BARRA de vidro sobe quando algo toca (capa, titulo,
//     artista, equalizador animado, tocar/pausar, linha de progresso, "o radio
//     continua depois da sua fila"). OK nela abre o Tocando agora; escolher
//     uma musica NAO abre (pedido do dono).
//   - TOCANDO AGORA: o fundo sao bolhas desfocadas nas cores da capa (tres
//     cores tiradas uma vez por faixa, lmanim_cores) que andam devagar; a capa
//     grande "respira" tocando e assenta na pausa; entrada com zoom; titulo e
//     artista com o equalizador; progresso com os tempos; controles redondos
//     (anterior, tocar/pausar grande, proxima) e as pilulas Letra e Fila; na
//     linha de baixo aleatorio, repetir, salvar e radio.
//   - LETRA (lmletra.h, LRCLIB): sincronizada, a linha atual fica a ~40% da
//     altura, clara e um pouco maior, as vizinhas mais apagadas, as longe
//     ainda mais (e um borrao barato no nivel cheio), sumindo perto das
//     bordas; simples, rola devagar com a musica.
//
// DESEMPENHO (caixa de 1 GB com Mali-450; TCL de 2 GB). O nivel vem dos
// ajustes do app (nivel(): animacoes reduzidas, efeitos da GPU, GPU fraca de
// perfiltv):
//   CHEIO  luz/bolhas assadas no quadro pequeno (gfx_luz_canal, 320x180) a
//          30 Hz e pintadas numa passada OPACA; capa respirando; borrao da letra.
//   LEVE   o mesmo a 15 Hz, sem o borrao da letra.
//   BAIXO  (GPU fraca, efeitos minimos ou animacoes reduzidas) o assado sai
//          PARADO — um degrade fixo das cores da capa, assado uma vez por
//          faixa —, sem respirar, so esvanecimentos simples; a letra so com alfa.
// Nenhum desfoque por quadro: a "nevoa" e a queda da luz no quadro pequeno
// esticado. No maximo UMA ilha de vidro por tela (a mini barra ou o painel A
// seguir; o menu so quando aberto). Nenhuma alocacao por quadro.
//
// TAMANHOS: de telefone pequeno (retrato e paisagem) a TV 4K. A tela toda
// desenha numa tela virtual (lmEsc, a escala com piso das outras telas,
// escala.h): TV em 1920x1080 como sempre; no modo celular um piso de 125%
// para o toque. O arranjo reflui pela tela virtual: abas so com icones,
// cartoes que cabem 1,25 / capas 2,5 por largura no retrato, Tocando agora
// empilhado no retrato (capa em cima) e com a letra/fila no lugar da capa
// quando nao cabe uma coluna propria. Alvos de toque de pelo menos 44 dp.
//
// CONTA DO YOUTUBE (ytconta.h): a Biblioteca ganha "Musicas curtidas" e "Suas
// playlists"; as playlists tambem entram nas Escolhas para voce.
//
// TECLAS: como o resto do app. CIMA/BAIXO entre o topo, as secoes e a mini
// barra; ESQUERDA na borda abre a barra lateral; OK toca; SEGURAR OK ou MENU
// abre as opcoes da musica; VOLTAR fecha o painel, o Tocando agora (a musica
// continua), a busca, ou sai da tela. Play/Pause, Proxima e Anterior do
// controle valem em qualquer lugar daqui. TOQUE/PONTEIRO: tocar foca e ativa,
// arrastar rola a pagina, as fileiras e a letra.
#include "lmusicaui.h"
#include "lmnivel.h"
#include "lmcaminho.h"
#include "lmcapa.h"
#include "lmmove.h"
#include "lmilha.h"
#include "lmstudio_lib.h"
#include "lmusica.h"
#include "lmletra.h"
#include "lmanim.h"
#include "lmparavoce.h"
#include "eqtela.h"
#include "legacytube.h"
#include "ilha.h"
#include "ytconta.h"
#include "perfis.h"
#include "sessao.h"
#include "ilha.h"
#include "ltbib.h"
#include "ajustes.h"
#include "som.h"
#include "someq.h"
#include "anim.h"
#include "ctxlista.h"
#include "escala.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "lttexto.h"
#include "perfiltv.h"
#include "ponteiro.h"
#include "revela.h"
#include "tex_cache.h"
#include "teclado.h"
#include "teclavoltar.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// A TELA VIRTUAL desta tela (ver o topo): layout, desenho e alvos medem por ela.
static float lmEsc(void);
#undef NV_TELA_W
#undef NV_TELA_H
#define NV_TELA_W (NV_LAYOUT_REAL_W / lmEsc())
#define NV_TELA_H (NV_LAYOUT_REAL_H / lmEsc())

#define TX 243, 242, 239, 255
#define Y_TOPO      34.0f
#define MARGEM_D    48.0f
#define MINI_H     102.0f
#define MINI_BASE   36.0f
#define H_TIT       58.0f     // titulo da secao + respiro ate o conteudo
#define SEC_GAP     34.0f
#define LIN_H       84.0f     // linha de musica (capa 64)
#define LIN_GAP     10.0f
#define COL_GAP     24.0f
#define RANK_H      92.0f
#define CARD_GAP    28.0f
#define CARD_TXT    72.0f
#define TILE_H     112.0f
#define TILE_GAP    20.0f
#define DEST_GAP    36.0f
#define MAX_SEC      5
#define N_HUMORES    8
#define TOQUE_MIN  (132.0f * layout_toque_fator())     // 44 dp de alvo no telefone (1080 = lado curto)

enum { ABA_INICIO, ABA_ALTA, ABA_HUMORES, ABA_BIB, N_ABAS };
enum { S_LINHAS, S_RANK, S_CARTOES, S_HUMORES, S_DESTAQUES };
enum { Z_TOPO, Z_CONT, Z_MINI };
enum { NP_PROG, NP_TRANSP, NP_ACOES, NP_FILA, NP_LETRA };
#ifdef NV_ANDROID
#define NP_AC_N 5   // shuffle, repeat, save, radio, audio path (the last one reads the Android player)
#else
#define NP_AC_N 4
#endif
enum { AC_TOCAR, AC_A_SEGUIR, AC_RADIO, AC_SALVAR, AC_SEGUIR, AC_EQ, AC_CAMINHO, AC_TIRAR_HIST, AC_N };
// Os cartoes de "Escolhas para voce": o que o OK faz.
enum { D_SELECAO, D_MIX, D_LISTA, D_MUSICA };
enum { NIV_CHEIO, NIV_LEVE, NIV_BAIXO };

typedef struct {
  int tipo, n, carregando, f;
  int lista;                         // cartoes de playlist da conta (listaRefs); OK toca a playlist
  char titulo[96], sub[200], vazio[200];
  char etiqueta[48];                 // "Em alta · US": a parada veio de outro pais
  LtItem itens[LT_MAX_ITENS];
  float rolX;
} Secao;

static Secao secs[MAX_SEC];
static int nSecs, fSec;
static int pvTemSinais;   // "Para voce": a pessoa ja deu algum sinal (lmparavoce.h)
static int aba, zona, cursorTopo, sair, pediuRelogio, digitando, focoInicial;
static int miniFoco, tocandoAberto, npZona, npIdx, humor = -1;
static char consulta[200];
static Uint32 proximaCopia, kioskQuando, focoDesde;
static float rolY, fAnim;
static CtxHold hold;
static int menuAberto, menuFoco, menuN, menuAcoes[AC_N];
static LtItem menuItem;
static LtItem aSeguir[LM_FILA_MAX];
static int nSeguir;
// As playlists da conta na Biblioteca (a secao com `lista`) e a que espera a
// rede para tocar.
static char listaRefs[LT_MAX_ITENS][48], listaTocar[48];
static float npRolFila;
// ESCOLHAS PARA VOCE: o tipo de cada cartao e os textos dele (os itens sao a
// musica de verdade, para o radio e para a arte). `destMusIni` = onde comecam
// os D_MUSICA (contiguos, no fim); `selSec` = a secao da Selecao rapida.
static int destTipo[LT_MAX_ITENS], destMusIni, selSec = -1;
static const char *destKick[LT_MAX_ITENS];
static char destTit[LT_MAX_ITENS][200], destSub[LT_MAX_ITENS][200], destRef[LT_MAX_ITENS][48];
static float destZoom[LT_MAX_ITENS];
// MOVIMENTO: o foco atual e o anterior (um entra enquanto o outro sai), a
// escada de entrada das fileiras, a mini barra subindo, a entrada do Tocando
// agora, o respirar da capa, a energia do equalizador, as cores das bolhas.
static int focoAtual = -1, focoAnt = -1;
static Uint32 entraDesde, npDesde, agoraDes;
static float miniSobe, respAmp, eqEnergia;
static RevelaVarre varre = { -1, 0, 0 };
static LmCor corAtual[3], corAlvo[3];
static char coresDe[24];
static int coresIniciadas;
// TOQUE: rolagem livre (o dedo mandou; as setas devolvem ao foco).
static int rolAlvo, rolSecX = -1, rolLivre, rolLivreX[MAX_SEC], filaLivre;
static Uint32 letraLivreAte;
// LETRA (lmletra.h): o painel que toma o lugar do "A seguir" (ou da capa).
// Sincronizada: a linha atual acesa, a rolagem segue a musica; CIMA/BAIXO
// escolhem outra linha (OK pula para ela) e, parado 5 s, volta a seguir.
// Simples: rola sozinha com a musica; CIMA/BAIXO mexem. Alturas medidas uma
// vez por letra (e de novo se o estilo ou a largura mudarem).
#define LETRA_LEAD_K 1.28f
#define LETRA_GAP 22.0f
static int letraAberta, filaAberta, letraCursor = -1, letraTopo, letraN;
static float letraRol, letraPos = -1.0f, letraY[LML_MAX_LINHAS + 1], letraWMedida;
static TxtEstilo letraEstMedido;
static Uint32 letraMexeu;
static char letraDe[64];
static const LmLetra *letraMedida;

static const struct { const char *nome, *icone, *busca; float c[2][3]; } HUMORES[N_HUMORES] = {
  { "Relaxar", "aj_leaf", "chill music", { { 0.106f, 0.416f, 0.420f }, { 0.239f, 0.863f, 0.592f } } },
  { "Treino", "aj_flame", "workout music", { { 0.620f, 0.180f, 0.090f }, { 1.000f, 0.553f, 0.180f } } },
  { "Foco", "aj_target", "focus music", { { 0.118f, 0.227f, 0.478f }, { 0.431f, 0.608f, 1.000f } } },
  { "Festa", "aj_party-popper", "party hits", { { 0.659f, 0.090f, 0.333f }, { 1.000f, 0.310f, 0.482f } } },
  { "Romance", "aj_heart", "love songs", { { 0.533f, 0.075f, 0.212f }, { 1.000f, 0.420f, 0.541f } } },
  { "Dormir", "aj_moon", "sleep music", { { 0.137f, 0.110f, 0.357f }, { 0.427f, 0.373f, 0.851f } } },
  { "Anos 2000", "aj_disc-3", "2000s hits", { { 0.357f, 0.165f, 0.525f }, { 1.000f, 0.694f, 0.306f } } },
  { "Feliz", "aj_sun-dim", "feel good songs", { { 0.651f, 0.420f, 0.059f }, { 1.000f, 0.827f, 0.420f } } },
};

static const char *nomeAba(int a) {
  switch (a) {
    case ABA_INICIO: return i18n("Ouvir agora");
    case ABA_ALTA: return i18n("Explorar");
    case ABA_HUMORES: return i18n("Rádio");
    default: return i18n("Biblioteca");
  }
}
static const char *iconeAba(int a) {
  switch (a) {
    case ABA_INICIO: return "aj_headphones";
    case ABA_ALTA: return "aj_compass";
    case ABA_HUMORES: return "aj_radio";
    case ABA_BIB: return "aj_library";
    default: return "aj_search";
  }
}

// --- escala e medidas -------------------------------------------------------------
// TV: 1920x1080 como sempre. Celular/tablet: o piso de 125% (com o Tamanho da
// interface por cima, escala_min), para texto legivel e alvos de dedo.
// O MODO DA INTERFACE do app (Ajustes: TV, Celular ou Automatico, resolvido
// por layout_modo_mobile): TV = controle e foco; Celular = toque.
static int modoCelular(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile();
#else
  return 0;
#endif
}
// O piso NAO encolhe com o Tamanho do texto (85% de fabrica): com 1,06 a tela
// deitada (carro, celular de lado) passava de 940 de altura virtual e "Tocando"
// caia no arranjo da TV, com botoes de TV. "Tocando" deitado sobe a 150%: e a
// tela que se usa sem olhar.
static int tocandoAberto;
static float lmEsc(void) {
  if (!modoCelular()) return 1.0f;
  { int deitado = tocandoAberto && NV_LAYOUT_REAL_W > NV_LAYOUT_REAL_H;
    // 1.17: below it the sideways player passes 940 tall and takes the TV's arrangement.
    return fmaxf(fmaxf(escala_min(1.25f), deitado ? 1.5f : 1.25f) * layout_toque_fator(), deitado ? 1.17f : 1.0f); }
}
static int retrato(void) { return NV_TELA_W < NV_TELA_H; }
static int estreito(void) { return NV_TELA_W < 1100.0f; }
static int toque(void) { return modoCelular(); }
static float topoH(void) { return toque() ? 76.0f : 60.0f; }
static float yCont(void) { return Y_TOPO + topoH() + 34.0f; }
static float x0(void) { return retrato() ? 32.0f : 48.0f + ajustes_rail_largura_fixa() / lmEsc(); }
static float margemD(void) { return retrato() ? 32.0f : MARGEM_D; }
static float larg(void) { return NV_TELA_W - margemD() - x0(); }
static float baseConteudo(void) { return NV_TELA_H - 32.0f - (MINI_H + MINI_BASE - 32.0f + 16.0f) * miniSobe; }
static float cardW(void) {
  // Retrato: ~2,5 capas por largura. Paisagem: o 232 do mockup (156 em 720p).
  if (estreito()) return anim_clamp((larg() - 2.0f * CARD_GAP) / 2.5f, 150.0f, 300.0f);
  return 232.0f;
}
static float destW(void) { return estreito() ? larg() * 0.80f : fminf(560.0f, larg() * 0.62f); }
static float destH(void) { return destW() * 0.5714f; }
static int colunas(int tipo) {
  float w = larg();
  if (tipo == S_LINHAS) return w >= 1400.0f ? 3 : w >= 820.0f ? 2 : 1;
  if (tipo == S_RANK) return w >= 1000.0f ? 2 : 1;
  if (tipo == S_HUMORES) return w >= 1300.0f ? 4 : w >= 560.0f ? 2 : 1;
  return 1;
}
static int horizontal(const Secao *s) { return s->tipo == S_CARTOES || s->tipo == S_DESTAQUES; }
static float passoX(const Secao *s) { return s->tipo == S_DESTAQUES ? destW() + DEST_GAP : cardW() + CARD_GAP; }
static float colW(int tipo) { int c = colunas(tipo); return (larg() - COL_GAP * (float)(c - 1)) / (float)c; }
static float linhaH(int tipo) { return tipo == S_RANK ? RANK_H : LIN_H; }
static int oculta(const Secao *s) { return !s->n && !s->carregando && !s->vazio[0]; }

static float corpoH(const Secao *s) {
  int n = s->n, c, lin;
  if (s->tipo == S_DESTAQUES) return destH() + 16.0f;
  if (s->tipo == S_CARTOES) return cardW() + CARD_TXT;
  if (!n) return s->carregando ? (LIN_H * 2 + LIN_GAP) : (s->vazio[0] ? 40.0f : 0.0f);
  c = colunas(s->tipo); lin = (n + c - 1) / c;
  if (s->tipo == S_HUMORES) return (float)lin * TILE_H + (float)(lin - 1) * TILE_GAP;
  return (float)lin * linhaH(s->tipo) + (float)(lin - 1) * LIN_GAP;
}
static float secaoH(const Secao *s) { return oculta(s) ? 0.0f : H_TIT + corpoH(s) + SEC_GAP; }
static float secaoY(int i) { float y = 0; for (int k = 0; k < i; k++) y += secaoH(&secs[k]); return y; }
static float rolYMax(void) {
  float m = secaoY(nSecs) - (baseConteudo() - yCont()) + 24.0f;
  return m > 0.0f ? m : 0.0f;
}
static float rolXMax(const Secao *s) {
  float m = (float)s->n * passoX(s) - (passoX(s) - (s->tipo == S_DESTAQUES ? destW() : cardW())) - larg();
  return m > 0.0f ? m : 0.0f;
}

// O nivel de efeito desta tela (ver o topo).
static int nivel(void) {
  if (anim_politica_reduzida || ajustes_animacoes_reduzidas() || ptv_gpu_fraca_atual() || gfx_efeitos_minimos())
    return NIV_BAIXO;
  return gfx_efeitos_leves() ? NIV_LEVE : NIV_CHEIO;
}
// Progresso 0..1 de uma entrada que comecou em `inicio`, com atraso e duracao.
static float entra(Uint32 inicio, float atrasoMs, float durMs) {
  if (!inicio || anim_politica_reduzida) return 1.0f;
  return revela_saida(((float)(Sint32)(agoraDes - inicio) - atrasoMs) / durMs);
}

// --- dados ----------------------------------------------------------------------
// "Artista - Topic" e o canal automatico do YouTube Music: so o artista.
static void artista(const char *canal, char *d, size_t n) {
  const char *t;
  snprintf(d, n, "%s", canal ? canal : "");
  t = strstr(d, " - Topic");
  if (t && !t[8]) d[t - d] = 0;
}

// A capa quadrada: a miniatura do YouTube vem 4:3 com tarja preta; a 16:9
// (mqdefault) recortada ao centro nao tem tarja. Capa de album (googleusercontent) fica.
static const char *capaDe(const LtItem *it, char *buf, size_t n) {
  if (strstr(it->capa, "i.ytimg.com") && it->id[0]) {
    snprintf(buf, n, "https://i.ytimg.com/vi/%s/mqdefault.jpg", it->id);
    return buf;
  }
  return it->capa;
}

static void tempoTxt(double s, char *d, size_t n) {
  long t = (long)(s < 0 ? 0 : s);
  if (t >= 3600) snprintf(d, n, "%ld:%02ld:%02ld", t / 3600, (t / 60) % 60, t % 60);
  else snprintf(d, n, "%ld:%02ld", t / 60, t % 60);
}

static void garantirKiosk(Uint32 agora, int forcar) {
  int est = legacytube_estado_slot(LT_SLOT_KMUSICA);
  if (est == LT_CARREGANDO) return;
  if (forcar || est != LT_PRONTO || !kioskQuando || agora - kioskQuando >= 20u * 60u * 1000u) {
    legacytube_kiosk_musica();
    kioskQuando = agora ? agora : 1;
  }
}

// A ultima musica tocada (semente da Selecao rapida), ou NULL.
static const LtbEntrada *ultimaTocada(void) {
  LtBib *b = legacytube_bib();
  for (int i = 0; i < b->nHist; i++) if (b->hist[i].modo == LT_MUSICA) return &b->hist[i];
  return NULL;
}

static void secaoInicio(Secao *s, int tipo, const char *titulo) {
  memset(s->sub, 0, sizeof s->sub); s->vazio[0] = 0; s->etiqueta[0] = 0;
  s->tipo = tipo; s->n = 0; s->carregando = 0; s->lista = 0;
  if (strcmp(s->titulo, titulo)) { s->f = 0; s->rolX = 0.0f; snprintf(s->titulo, sizeof s->titulo, "%s", titulo); }
}
static void secaoFim(Secao *s) { if (s->f >= s->n) s->f = s->n ? s->n - 1 : 0; }

static void doSlot(Secao *s, int slot, int de, int max) {
  static LtItem tmp[LT_MAX_ITENS];
  int n = legacytube_itens_slot(slot, tmp, LT_MAX_ITENS), est = legacytube_estado_slot(slot);
  char cc[4];
  for (int i = de; i < n && s->n < max; i++) s->itens[s->n++] = tmp[i];
  // O YouTube Charts nao tem parada do pais (PH, SG, MY...): a fileira veio de
  // outro, e o titulo diz de onde.
  if (s->n && legacytube_pais_reserva_slot(slot, cc, sizeof cc))
    snprintf(s->etiqueta, sizeof s->etiqueta, i18n("Em alta · %s"), cc);
  s->carregando = !s->n && est == LT_CARREGANDO;
  if (!s->n && est == LT_ERRO) snprintf(s->vazio, sizeof s->vazio, i18n("Não deu para carregar: %s"), legacytube_erro_slot(slot));
}
static void daBib(Secao *s, const LtbEntrada *v, int n, int max) {
  for (int i = 0; i < n && s->n < max; i++) if (v[i].modo == LT_MUSICA) s->itens[s->n++] = v[i].it;
}

// A CONTA DO YOUTUBE na Biblioteca. Devolve o proximo indice de secao.
static int montarDaConta(int k) {
  static YtcLista listas[LT_MAX_ITENS];
  Secao *s;
  int est;
  if (k + 2 > MAX_SEC) return k;
  if (!ytconta_ligada()) {
    // Discreto: o titulo da secao e uma linha (sem foco) dizendo onde entrar.
    s = &secs[k];
    secaoInicio(s, S_LINHAS, i18n("Suas playlists"));
    snprintf(s->vazio, sizeof s->vazio, "%s", i18n("Conecte a Conta do YouTube em Ajustes para ver suas playlists"));
    secaoFim(s);
    return k + 1;
  }
  est = ytconta_estado();
  s = &secs[k];
  secaoInicio(s, S_LINHAS, i18n("Músicas curtidas"));
  s->n = ytconta_curtidos(s->itens, LT_MAX_ITENS, 1);
  s->carregando = !s->n && est == YTC_CARREGANDO;
  if (!s->n && !s->carregando) snprintf(s->vazio, sizeof s->vazio, "%s", i18n("Nenhuma música curtida no YouTube ainda."));
  secaoFim(s); k++;
  s = &secs[k];
  secaoInicio(s, S_CARTOES, i18n("Suas playlists"));
  s->lista = 1;
  { int nl = ytconta_listas(listas, LT_MAX_ITENS);
    for (int i = 0; i < nl && s->n < LT_MAX_ITENS; i++) {
      LtItem *it = &s->itens[s->n];
      if (listas[i].n <= 0) continue;   // vazia nao toca
      memset(it, 0, sizeof *it);
      snprintf(it->titulo, sizeof it->titulo, "%s", listas[i].titulo);
      snprintf(it->canal, sizeof it->canal, listas[i].n == 1 ? i18n("%d música") : i18n("%d músicas"), listas[i].n);
      snprintf(it->capa, sizeof it->capa, "%s", listas[i].capa);
      snprintf(listaRefs[s->n], sizeof listaRefs[0], "%s", listas[i].id);
      s->n++;
    } }
  s->carregando = !s->n && est == YTC_CARREGANDO;
  if (!s->n && !s->carregando) snprintf(s->vazio, sizeof s->vazio, "%s", i18n("Nenhuma playlist na sua conta do YouTube."));
  secaoFim(s);
  return k + 1;
}

// ESCOLHAS PARA VOCE: a Selecao rapida (se veio do radio da ultima), uma
// estacao por artista do historico, as playlists da conta e, faltando, a
// parada. Monta depois da Selecao (usa ela).
static void montarDestaques(Secao *d, const Secao *sel, int doRadio) {
  static YtcLista listas[LT_MAX_ITENS];
  LtBib *b = legacytube_bib();
  char art[100];
  secaoInicio(d, S_DESTAQUES, i18n("Escolhas para você"));
  if (doRadio && sel->n) {
    d->itens[d->n] = sel->itens[0];
    destTipo[d->n] = D_SELECAO; destKick[d->n] = i18n("Feito para você");
    snprintf(destTit[d->n], sizeof destTit[0], "%s", i18n("Seleção rápida"));
    snprintf(destSub[d->n], sizeof destSub[0], "%s", sel->sub);
    d->n++;
  }
  for (int i = 0, mixes = 0; i < b->nHist && mixes < 6 && d->n < LT_MAX_ITENS; i++) {
    int rep = 0;
    if (b->hist[i].modo != LT_MUSICA) continue;
    for (int j = 0; j < d->n; j++) rep |= destTipo[j] == D_MIX && !strcmp(d->itens[j].canal, b->hist[i].it.canal);
    if (rep) continue;
    d->itens[d->n] = b->hist[i].it;
    artista(b->hist[i].it.canal, art, sizeof art);
    destTipo[d->n] = D_MIX; destKick[d->n] = i18n("Estação");
    snprintf(destTit[d->n], sizeof destTit[0], i18n("Mix de %s"), art[0] ? art : b->hist[i].it.titulo);
    snprintf(destSub[d->n], sizeof destSub[0], "%s", b->hist[i].it.titulo);
    d->n++; mixes++;
  }
  if (ytconta_ligada()) {
    int nl = ytconta_listas(listas, LT_MAX_ITENS);
    for (int i = 0, m = 0; i < nl && m < 4 && d->n < LT_MAX_ITENS; i++) {
      LtItem *it = &d->itens[d->n];
      if (listas[i].n <= 0) continue;
      memset(it, 0, sizeof *it);
      snprintf(it->titulo, sizeof it->titulo, "%s", listas[i].titulo);
      snprintf(it->capa, sizeof it->capa, "%s", listas[i].capa);
      destTipo[d->n] = D_LISTA; destKick[d->n] = i18n("Sua playlist");
      snprintf(destTit[d->n], sizeof destTit[0], "%s", listas[i].titulo);
      snprintf(destSub[d->n], sizeof destSub[0], listas[i].n == 1 ? i18n("%d música") : i18n("%d músicas"), listas[i].n);
      snprintf(destRef[d->n], sizeof destRef[0], "%s", listas[i].id);
      d->n++; m++;
    }
  }
  destMusIni = d->n;
  if (d->n < 3) {
    static LtItem tmp[LT_MAX_ITENS];
    int n = legacytube_itens_slot(LT_SLOT_KMUSICA, tmp, LT_MAX_ITENS);
    for (int i = 0; i < n && d->n < destMusIni + 6; i++) {
      d->itens[d->n] = tmp[i];
      artista(tmp[i].canal, art, sizeof art);
      destTipo[d->n] = D_MUSICA; destKick[d->n] = i18n("Em alta");
      snprintf(destTit[d->n], sizeof destTit[0], "%s", tmp[i].titulo);
      snprintf(destSub[d->n], sizeof destSub[0], "%s", art);
      d->n++;
    }
    d->carregando = !d->n && legacytube_estado_slot(LT_SLOT_KMUSICA) == LT_CARREGANDO;
  }
  secaoFim(d);
}

static void montar(void) {
  LtBib *b = legacytube_bib();
  int k = 0;
  selSec = -1;
  if (aba == ABA_INICIO && consulta[0]) {
    char t[260];
    snprintf(t, sizeof t, i18n("Resultados para “%s”"), consulta);
    secaoInicio(&secs[k], S_LINHAS, t);
    doSlot(&secs[k], LT_SLOT_INICIO, 0, LT_MAX_ITENS); secaoFim(&secs[k]); k++;
  } else if (aba == ABA_INICIO) {
    const LtbEntrada *u = ultimaTocada();
    int doRadio = 0, kd = k++;
    Secao *s = &secs[k];
    selSec = k;
    secaoInicio(s, S_LINHAS, i18n("Seleção rápida"));
    if (u && lmus_lista_estado(LM_L_PICKS) != LT_ERRO && !strcmp(lmus_lista_arg(LM_L_PICKS), u->it.id)) {
      static LtItem tmp[LT_MAX_ITENS];
      int n = lmus_lista_itens(LM_L_PICKS, tmp, LT_MAX_ITENS);
      for (int i = 0; i < n && s->n < 12; i++) if (strcmp(tmp[i].id, u->it.id)) s->itens[s->n++] = tmp[i];
      s->carregando = !s->n && lmus_lista_estado(LM_L_PICKS) == LT_CARREGANDO;
      if (s->n || s->carregando) {
        doRadio = 1;
        snprintf(s->sub, sizeof s->sub, i18n("Com base em “%s”"), u->it.titulo);
      }
    }
    if (!doRadio) {
      doSlot(s, LT_SLOT_KMUSICA, 0, 12);
      snprintf(s->sub, sizeof s->sub, "%s", i18n("Música em alta"));
    }
    secaoFim(s); k++;
    montarDestaques(&secs[kd], s, doRadio);
    // PARA VOCE (lmparavoce.h): so com os sinais da propria pessoa.
    { Secao *pv = &secs[k];
      int est = lmus_lista_estado(LM_L_PARAVOCE);
      secaoInicio(pv, S_CARTOES, i18n("Para você"));
      snprintf(pv->sub, sizeof pv->sub, "%s", i18n("Das suas curtidas, dos seus rádios e dos artistas que você segue"));
      if (pvTemSinais) {
        pv->n = lmus_lista_itens(LM_L_PARAVOCE, pv->itens, LT_MAX_ITENS);
        pv->carregando = !pv->n && est == LT_CARREGANDO;
      }
      if (!pv->n && !pv->carregando)
        snprintf(pv->vazio, sizeof pv->vazio, "%s", i18n("Salve músicas, siga artistas ou comece um rádio para montar esta fileira."));
      secaoFim(pv); k++; }
    // Tocadas recentemente: as capas quadradas (some sem historico).
    secaoInicio(&secs[k], S_CARTOES, i18n("Tocadas recentemente"));
    daBib(&secs[k], b->hist, b->nHist, 20);
    secaoFim(&secs[k]); k++;
    // Em alta: o resto da parada (ou ela inteira, se a Selecao veio do radio).
    secaoInicio(&secs[k], S_CARTOES, i18n("Música em alta"));
    doSlot(&secs[k], LT_SLOT_KMUSICA, doRadio ? 0 : 12, 24);
    secaoFim(&secs[k]); k++;
  } else if (aba == ABA_ALTA) {
    secaoInicio(&secs[k], S_RANK, i18n("Músicas em alta"));
    doSlot(&secs[k], LT_SLOT_KMUSICA, 0, LT_MAX_ITENS); secaoFim(&secs[k]); k++;
  } else if (aba == ABA_HUMORES) {
    secaoInicio(&secs[k], S_HUMORES, i18n("Humores"));
    secs[k].n = N_HUMORES;   // os itens sao a tabela HUMORES
    secaoFim(&secs[k]); k++;
    if (humor >= 0) {
      Secao *s = &secs[k];
      int est = lmus_lista_estado(LM_L_HUMOR);
      secaoInicio(s, S_LINHAS, i18n(HUMORES[humor].nome));
      s->n = lmus_lista_itens(LM_L_HUMOR, s->itens, LT_MAX_ITENS);
      s->carregando = !s->n && est == LT_CARREGANDO;
      if (!s->n && est == LT_ERRO) snprintf(s->vazio, sizeof s->vazio, i18n("Não deu para carregar: %s"), "YouTube");
      secaoFim(s); k++;
    }
  } else {
    secaoInicio(&secs[k], S_LINHAS, i18n("Salvas"));
    daBib(&secs[k], b->depois, b->nDepois, LT_MAX_ITENS);
    if (!secs[k].n) snprintf(secs[k].vazio, sizeof secs[k].vazio, "%s", i18n("Nenhuma música salva. Segure OK numa música para salvar."));
    secaoFim(&secs[k]); k++;
    secaoInicio(&secs[k], S_LINHAS, i18n("Tocadas recentemente"));
    daBib(&secs[k], b->hist, b->nHist, LT_MAX_ITENS);
    if (!secs[k].n) snprintf(secs[k].vazio, sizeof secs[k].vazio, "%s", i18n("Nada tocado ainda."));
    secaoFim(&secs[k]); k++;
    k = montarDaConta(k);
  }
  for (int i = k; i < MAX_SEC; i++) secs[i].titulo[0] = 0;
  nSecs = k;
  if (fSec >= nSecs) fSec = nSecs ? nSecs - 1 : 0;
}

static void pedirPicks(void) {
  const LtbEntrada *u = ultimaTocada();
  if (u) lmus_lista_pedir(LM_L_PICKS, "radioMusica", u->it.id);
  pvTemSinais = lmpv_pedir();   // "Para voce" (o mesmo pedido de novo nao sai)
}

static void soltarRolagem(void) {
  rolLivre = 0; filaLivre = 0; letraLivreAte = 0;
  memset(rolLivreX, 0, sizeof rolLivreX);
}

static void irAba(int a) {
  if (a == aba) return;
  aba = a; fSec = 0; rolY = 0.0f; proximaCopia = 0;
  entraDesde = SDL_GetTicks(); if (!entraDesde) entraDesde = 1;
  soltarRolagem();
  if (a == ABA_BIB) ytconta_garantir(0);
  if (a == ABA_ALTA || a == ABA_INICIO) garantirKiosk(SDL_GetTicks(), 0);
  if (a == ABA_INICIO) pedirPicks();
}

// A volta dos Ajustes abertos pela engrenagem desta aba: a aba volta como estava
// (aba, foco, rolagem), sem o recomeco de _abrir (app.c, voltarDosAjustes).
void lmusicaui_retomar(void) { sair = pediuRelogio = digitando = 0; }

static void abrirTocando(void);
void lmusicaui_abrir(void) {
  sair = pediuRelogio = digitando = 0;
  lmstudio_lib_iniciar();      // o servidor e o pendrive da pessoa tambem sao fontes no V1
  eqtela_fechar();
  lmcaminho_fechar();
  aba = ABA_INICIO; zona = Z_TOPO; cursorTopo = 0; fSec = 0; rolY = 0.0f;
  consulta[0] = 0; proximaCopia = 0; menuAberto = 0; tocandoAberto = 0; humor = -1;
  for (int i = 0; i < MAX_SEC; i++) { secs[i].f = 0; secs[i].rolX = 0.0f; secs[i].titulo[0] = 0; }
  for (int i = 0; i < LT_MAX_ITENS; i++) destZoom[i] = 0.0f;
  ctxhold_cancelar(&hold);
  focoInicial = 1;
  listaTocar[0] = 0;
  focoAtual = focoAnt = -1; fAnim = 1.0f;
  entraDesde = SDL_GetTicks(); if (!entraDesde) entraDesde = 1;
  miniSobe = 0.0f;   // a mini barra sobe de novo ao abrir, se algo toca
  soltarRolagem();
  if (!coresIniciadas) { lmanim_cores(NULL, corAlvo); memcpy(corAtual, corAlvo, sizeof corAtual); coresIniciadas = 1; }
  garantirKiosk(SDL_GetTicks(), 0);
  pedirPicks();
  ytconta_garantir(0);   // a conta do YouTube (se ligada): no maximo a cada 30 min
  if (lmilha_pediu_tocando()) abrirTocando();   // it came from the song beside the clock
}
int lmusicaui_quer_sair(void) { int s = sair; sair = 0; return s; }   // como a Agenda: lido, consumido
int lmusicaui_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }

// --- o arranjo do Tocando agora -----------------------------------------------------
// Tres arranjos da MESMA tela, pela tela virtual:
//   TV (larga e alta): capa e controles a esquerda, a letra/fila numa coluna
//     propria a direita, como o mockup;
//   paisagem baixa (telefone deitado, tablet): capa a esquerda, controles a
//     direita; a letra/fila aparece NO LUGAR da capa (pilulas Letra/Fila);
//   retrato: capa em cima (~78% da largura), titulo, progresso e controles
//     embaixo; a letra/fila no lugar da capa.
typedef struct {
  GfxRect capa, painel, prog;
  float ix, iw, yTit, c1, c2;   // coluna de informacao; c1/c2 = centro das duas fileiras de botoes
  int sobreCapa;
} NpLay;
#define NP_INFO_H 372.0f

static void npLayout(NpLay *L) {
  float W = NV_TELA_W, H = NV_TELA_H, y;
  if (retrato()) {
    float m = 32.0f, C = fminf(W - 2.0f * m, W * 0.78f), top;
    C = fminf(C, H - 120.0f - NP_INFO_H - 60.0f);
    if (C < 160.0f) C = 160.0f;
    top = fmaxf(110.0f, (H - C - 32.0f - NP_INFO_H) * 0.5f);
    L->capa = (GfxRect){ (W - C) * 0.5f, top, C, C };
    L->ix = m; L->iw = W - 2.0f * m; L->yTit = top + C + 32.0f;
    L->sobreCapa = 1;
    L->painel = (GfxRect){ m, top, W - 2.0f * m, C };
  } else if (H >= 940.0f && W >= 1500.0f) {
    float X = x0() + 24.0f, C = fminf(560.0f, H - 104.0f - NP_INFO_H - 40.0f), px, pw;
    if (C < 240.0f) C = 240.0f;
    L->capa = (GfxRect){ X, 104.0f, C, C };
    L->ix = X; L->iw = fmaxf(C, 560.0f); L->yTit = 104.0f + C + 28.0f;
    px = X + L->iw + 110.0f; pw = W - 90.0f - px;
    L->sobreCapa = pw < 460.0f;
    L->painel = L->sobreCapa ? (GfxRect){ X, 104.0f, L->iw, C } : (GfxRect){ px, 96.0f, pw, H - 96.0f - 48.0f };
  } else {
    float m = 32.0f, X = x0() + 8.0f, C = fminf(H - 2.0f * m, W * 0.40f);
    L->capa = (GfxRect){ X, (H - C) * 0.5f, C, C };
    L->ix = X + C + 56.0f; L->iw = fminf(W - margemD() - L->ix, 680.0f);
    L->yTit = fmaxf(m, (H - NP_INFO_H) * 0.5f);
    L->sobreCapa = 1;
    L->painel = (GfxRect){ X, m, C, H - 2.0f * m };
  }
  y = L->yTit + 84.0f + 26.0f;
  L->prog = (GfxRect){ L->ix, y, L->iw, 7.0f };
  L->c1 = y + 7.0f + 44.0f + 58.0f;
  L->c2 = L->c1 + 48.0f + 28.0f + 32.0f;
}
// O painel (letra ou fila) esta a vista? No arranjo com coluna propria ele
// sempre esta (a fila quando a letra esta fechada).
static int painelVisivel(const NpLay *L) { return !L->sobreCapa || letraAberta || filaAberta; }

// --- acoes ------------------------------------------------------------------------
#define LM_ALFA_BUSCA "abcdefghijklmnopqrstuvwxyz0123456789 '&-.,!?"
static void abrirBusca(void) {
  teclado_abrir_com(i18n("Buscar no LegacyMusic"), i18n("Música, artista ou álbum"), 120, LM_ALFA_BUSCA, consulta);
  teclado_aceitar_utf8(1);
  digitando = 1;
}

static int temMusica(const Secao *s) { return s && s->tipo != S_HUMORES && !s->lista && s->n > 0; }
static Secao *secFocada(void) { return zona == Z_CONT && fSec >= 0 && fSec < nSecs ? &secs[fSec] : NULL; }
static const LtItem *itemFocado(void) {
  Secao *s = secFocada();
  if (tocandoAberto) return npZona == NP_FILA && npIdx < nSeguir ? &aSeguir[npIdx] : NULL;
  if (s && s->tipo == S_DESTAQUES) return s->f < s->n && destTipo[s->f] != D_LISTA ? &s->itens[s->f] : NULL;
  return temMusica(s) && s->f < s->n ? &s->itens[s->f] : NULL;
}

static void focoMudou(void) { focoDesde = SDL_GetTicks(); }

static void escolher(void) {
  Secao *s = secFocada();
  if (!s || !s->n) return;
  if (s->tipo == S_HUMORES) {
    humor = s->f;
    lmus_lista_pedir(LM_L_HUMOR, "buscarMusica", HUMORES[humor].busca);
    proximaCopia = 0;
    return;
  }
  if (!legacytube_disponivel()) return;
  if (s->tipo == S_DESTAQUES) {
    switch (destTipo[s->f]) {
      case D_SELECAO:
        if (selSec >= 0 && secs[selSec].n) lmus_tocar_lista(secs[selSec].itens, secs[selSec].n, 0);
        break;
      case D_MIX: lmus_radio(&s->itens[s->f]); break;
      case D_LISTA:
        if (destRef[s->f][0]) { snprintf(listaTocar, sizeof listaTocar, "%s", destRef[s->f]); ytconta_abrir_lista(listaTocar); }
        break;
      default: lmus_tocar_lista(&s->itens[destMusIni], s->n - destMusIni, s->f - destMusIni); break;
    }
    return;
  }
  if (s->lista) {
    // A playlist da conta: pede os itens; quando chegam, viram a fila (atualizar).
    if (s->f < s->n && listaRefs[s->f][0]) {
      snprintf(listaTocar, sizeof listaTocar, "%s", listaRefs[s->f]);
      ytconta_abrir_lista(listaTocar);
    }
    return;
  }
  lmus_tocar_lista(s->itens, s->n, s->f);
}

static void abrirTocando(void) {
  if (!lmus_tem()) return;
  tocandoAberto = 1; npZona = NP_TRANSP; npIdx = 2; npRolFila = 0.0f; filaAberta = 0;
  npDesde = SDL_GetTicks(); if (!npDesde) npDesde = 1;
  menuAberto = 0;
  focoMudou();
}
static void fecharTocando(void) { tocandoAberto = 0; zona = Z_MINI; miniFoco = 0; focoMudou(); }

// --- menu da musica ------------------------------------------------------------------
static int abrirMenu(const LtItem *it) {
  if (!it) return 0;
  menuItem = *it; menuN = 0;
  { LtItem cur;   // Studio 2: no Tocando agora, a musica atual abre com o Equalizador primeiro
    int ehAtual = tocandoAberto && lmus_atual(&cur) && !strcmp(cur.id, it->id);
#ifdef NV_ANDROID
    if (ehAtual) { menuAcoes[menuN++] = AC_EQ; menuAcoes[menuN++] = AC_CAMINHO; }
#else
    (void)ehAtual;
#endif
  }
  menuAcoes[menuN++] = AC_TOCAR;
  if (lmus_tem()) menuAcoes[menuN++] = AC_A_SEGUIR;
  menuAcoes[menuN++] = AC_RADIO;
  menuAcoes[menuN++] = AC_SALVAR;
  if (lmpv_pode_seguir(it)) menuAcoes[menuN++] = AC_SEGUIR;   // "Para voce": os artistas seguidos
#ifdef NV_ANDROID
  if (menuAcoes[0] != AC_EQ) menuAcoes[menuN++] = AC_EQ;
#endif
  if (ltbib_hist_achar(legacytube_bib(), it->id)) menuAcoes[menuN++] = AC_TIRAR_HIST;
  menuFoco = 0; menuAberto = 1;
  return 1;
}
static const char *rotuloAcao(int ac) {
  switch (ac) {
    case AC_TOCAR: return i18n("Tocar");
    case AC_A_SEGUIR: return i18n("Tocar a seguir");
    case AC_RADIO: return i18n("Iniciar rádio");
    case AC_SALVAR: return lmus_salva(menuItem.id) ? i18n("Tirar das salvas") : i18n("Salvar");
    case AC_SEGUIR: return lmpv_segue(&menuItem) ? i18n("Deixar de seguir o artista") : i18n("Seguir o artista");
    case AC_EQ: {   // com a predefinicao atual na linha: "Equalizador · Rock"
      static char eqRot[96];
      const SomEq *e = som_eq();
      snprintf(eqRot, sizeof eqRot, "%s · %s", i18n("Equalizador"),
               e && e->ligado ? i18n(someq_preset_nome(e->preset)) : i18n("Desligado"));
      return eqRot; }
    case AC_CAMINHO: return i18n("Caminho do áudio");
    default: return i18n("Tirar do histórico");
  }
}
static const char *iconeAcao(int ac) {
  switch (ac) {
    case AC_TOCAR: return "aj_play";
    case AC_A_SEGUIR: return "aj_list-music";
    case AC_RADIO: return "aj_radio";
    case AC_SALVAR: return "aj_heart";
    case AC_SEGUIR: return lmpv_segue(&menuItem) ? "aj_user" : "aj_user-plus";
    case AC_EQ: return "aj_audio-lines";
    case AC_CAMINHO: return "aj_activity";
    default: return "aj_trash";
  }
}
static void alternarSalva(const LtItem *it) { if (lmus_salvar_alternar(it)) proximaCopia = 0; }
static void executar(int ac) {
  switch (ac) {
    case AC_TOCAR:
      menuAberto = 0;
      if (tocandoAberto) { lmus_ir(npIdx); break; }
      escolher(); break;
    case AC_A_SEGUIR: menuAberto = 0; lmus_tocar_a_seguir(&menuItem); break;
    case AC_RADIO: menuAberto = 0; lmus_radio(&menuItem); break;
    case AC_SALVAR: alternarSalva(&menuItem); break;
    case AC_SEGUIR: {
      char art[100], m[200];
      int segue = lmpv_seguir_alternar(&menuItem);
      artista(menuItem.canal, art, sizeof art);
      snprintf(m, sizeof m, segue ? i18n("Seguindo %s") : i18n("Deixou de seguir %s"), art);
      ilha_avisar("legacymusic", ILHA_INFO, segue ? "aj_user-plus" : "aj_user", m, 2500u, 0);
      proximaCopia = 0;
      if (segue) lmpv_pedir();
      break; }
    case AC_EQ: menuAberto = 0; eqtela_abrir(); break;
    case AC_CAMINHO: menuAberto = 0; lmcaminho_abrir(1); break;
    default:
      menuAberto = 0;
      ltbib_hist_remover(legacytube_bib(), menuItem.id);
      legacytube_bib_gravar(); proximaCopia = 0;
      break;
  }
}

// --- navegacao: navegar ------------------------------------------------------------------
static int proximaSecao(int de, int dir) {
  for (int i = de + dir; i >= 0 && i < nSecs; i += dir) if (secs[i].n) return i;
  return -1;
}
static void entrarSecao(int i, int col, int deCima) {
  Secao *s = &secs[i];
  int c = colunas(s->tipo);
  fSec = i; zona = Z_CONT;
  if (!horizontal(s)) {
    int lin = deCima ? 0 : (s->n - 1) / c;
    int k = lin * c + (col < c ? col : c - 1);
    s->f = k < s->n ? k : s->n - 1;
  }
  focoMudou();
}
static void irTopo(void) { zona = Z_TOPO; cursorTopo = aba; focoMudou(); }

static void eventoConteudo(SDL_Keycode k) {
  Secao *s = secFocada();
  int c, col, hz;
  if (!s) return;
  c = colunas(s->tipo);
  hz = horizontal(s);
  col = hz ? 0 : s->f % c;
  switch (k) {
    case SDLK_UP:
      if (!hz && s->f >= c) { s->f -= c; focoMudou(); break; }
      { int p = proximaSecao(fSec, -1);
        if (p >= 0) entrarSecao(p, col, 0); else irTopo(); }
      break;
    case SDLK_DOWN:
      if (!hz && s->f + c < s->n) { s->f += c; focoMudou(); break; }
      if (!hz && s->f / c < (s->n - 1) / c) { s->f = s->n - 1; focoMudou(); break; }
      { int p = proximaSecao(fSec, 1);
        if (p >= 0) entrarSecao(p, col, 1);
        else if (lmus_tem()) { zona = Z_MINI; miniFoco = 0; focoMudou(); } }
      break;
    case SDLK_LEFT:
      if (hz ? s->f > 0 : col > 0) { s->f--; focoMudou(); }
      else sair = 1;
      break;
    case SDLK_RIGHT:
      if (s->f + 1 < s->n && (hz || col < c - 1)) { s->f++; focoMudou(); }
      break;
    default: break;
  }
}

static int contaModal, contaFoco;
static void lmAbrirConta(void) { contaModal = 1; contaFoco = 0; }
static void lmFecharConta(void) { contaModal = 0; }
static void lmAcaoConta(int idx) {
  int lig = ytconta_ligada();
  lmFecharConta();
  if (idx == 0) {
    if (lig) { ytconta_garantir(1); ilha_avisar("ytconta_sync", ILHA_INFO, "aj_refresh-cw", i18n("Sincronizando conta do YouTube…"), 2600u, 0); }
    else ajustes_pedir_abrir_modulo(5);
  } else if (idx == 1) {
    ajustes_pedir_abrir_modulo(lig ? 5 : 4);
  }
}
static void ptLmConta(int a, int b) { (void)a; (void)b; lmAbrirConta(); }
static void ptLmContaItem(int a, int b) { (void)b; lmAcaoConta(a); }
static void ptLmContaFechar(int a, int b) { (void)a; (void)b; lmFecharConta(); }

static void eventoNavegar(SDL_Keycode k) {
  if (zona == Z_CONT) {
    if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { escolher(); return; }
    eventoConteudo(k);
    return;
  }
  if (zona == Z_MINI) {
    switch (k) {
      case SDLK_UP: { int p = proximaSecao(nSecs, -1); if (p >= 0) entrarSecao(p, 0, 0); else irTopo(); break; }
      case SDLK_LEFT: if (miniFoco > 0) { miniFoco--; focoMudou(); } else sair = 1; break;
      case SDLK_RIGHT: if (miniFoco < 3) { miniFoco++; focoMudou(); } break;
      case SDLK_RETURN: case SDLK_KP_ENTER:
        if (miniFoco == 0) abrirTocando();
        else if (miniFoco == 1) lmus_anterior();
        else if (miniFoco == 2) lmus_alternar_pausa();
        else lmus_proxima();
        break;
      default: break;
    }
    return;
  }
  // Topo: as quatro abas e a busca.
  switch (k) {
    case SDLK_UP: pediuRelogio = 1; break;
    case SDLK_DOWN: {
      int p = proximaSecao(-1, 1);
      if (p >= 0) entrarSecao(p, 0, 1);
      else if (lmus_tem()) { zona = Z_MINI; miniFoco = 0; focoMudou(); }
      break; }
    case SDLK_LEFT:
      if (cursorTopo > 0) { cursorTopo--; if (cursorTopo < N_ABAS) irAba(cursorTopo); focoMudou(); }
      else sair = 1;
      break;
    case SDLK_RIGHT:
      if (cursorTopo < N_ABAS + 2) { cursorTopo++; if (cursorTopo < N_ABAS) irAba(cursorTopo); focoMudou(); }
      break;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (cursorTopo == N_ABAS) abrirBusca();
      else if (cursorTopo == N_ABAS + 1) ajustes_pedir_abrir_modulo(4);
      else if (cursorTopo == N_ABAS + 2) lmAbrirConta();
      else if (cursorTopo == ABA_INICIO || cursorTopo == ABA_ALTA) { garantirKiosk(SDL_GetTicks(), 1); irAba(cursorTopo); }
      else irAba(cursorTopo);
      break;
    default: break;
  }
}

// --- navegacao: Tocando agora --------------------------------------------------------------
// A letra da atual, ou NULL (ainda buscando, sem letra).
static const LmLetra *letraAtual(void) {
  LtItem cur;
  return letraAberta && lmus_atual(&cur) ? lmletra_de(lmus_letra_id()) : NULL;
}
// A linha que a musica esta cantando (sincronizada), -1 nenhuma.
static int letraLinhaAtual(const LmLetra *l) {
  if (!l || !l->sincronizada) return -1;
  return lmletra_linha_em(l->linhas, l->n, lmus_letra_ms() + 250);
}
static void alternarLetra(void) {
  letraAberta = !letraAberta; filaAberta = 0;
  letraCursor = -1; letraTopo = 0; letraRol = 0.0f; letraPos = -1.0f; letraDe[0] = 0; letraLivreAte = 0;
}
// A pilula Fila: fecha a letra e leva o foco a fila (no arranjo sem coluna
// propria, abre/fecha a fila no lugar da capa).
static void abrirFila(void) {
  NpLay L;
  npLayout(&L);
  letraAberta = 0;
  if (L.sobreCapa) filaAberta = !filaAberta;
  if ((!L.sobreCapa || filaAberta) && nSeguir) { npZona = NP_FILA; npIdx = 0; npRolFila = 0.0f; filaLivre = 0; }
  focoMudou();
}
// A direita da fileira: a letra, se aberta; senao o "A seguir", se houver.
static void irParaPainel(void) {
  NpLay L;
  npLayout(&L);
  if (!painelVisivel(&L)) return;
  if (letraAberta) { npZona = NP_LETRA; npIdx = 0; }
  else if (nSeguir) { npZona = NP_FILA; npIdx = 0; }
}
static void eventoLetra(SDL_Keycode k) {
  const LmLetra *l = letraAtual();
  if (k == SDLK_LEFT) { npZona = NP_TRANSP; npIdx = 0; focoMudou(); return; }
  if (!l) return;
  if (l->sincronizada) {
    int c = letraCursor >= 0 ? letraCursor : letraLinhaAtual(l);
    if (k == SDLK_UP) { letraCursor = c > 0 ? c - 1 : 0; letraMexeu = SDL_GetTicks(); focoMudou(); }
    else if (k == SDLK_DOWN) { letraCursor = c + 1 < l->n ? c + 1 : l->n - 1; letraMexeu = SDL_GetTicks(); focoMudou(); }
    else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && letraCursor >= 0) {
      lmus_letra_ir(l->linhas[letraCursor].ms);
      letraCursor = -1;
    }
    return;
  }
  if (k == SDLK_UP && letraTopo > 0) { letraTopo--; letraMexeu = SDL_GetTicks(); focoMudou(); }
  else if (k == SDLK_DOWN && letraTopo + 1 < l->n) { letraTopo++; letraMexeu = SDL_GetTicks(); focoMudou(); }
}
static void eventoTocando(SDL_Keycode k) {
  switch (npZona) {
    case NP_PROG:
      if (k == SDLK_LEFT) lmus_buscar(lmus_pos() - 10.0);
      else if (k == SDLK_RIGHT) lmus_buscar(lmus_pos() + 10.0);
      else if (k == SDLK_DOWN) { npZona = NP_TRANSP; npIdx = 2; focoMudou(); }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) lmus_alternar_pausa();
      break;
    // Letra, anterior, tocar/pausar, proxima, Fila.
    case NP_TRANSP:
      if (k == SDLK_LEFT && npIdx > 0) { npIdx--; focoMudou(); }
      else if (k == SDLK_RIGHT) {
        if (npIdx < 4) npIdx++;
        else irParaPainel();
        focoMudou();
      }
      else if (k == SDLK_UP) { npZona = NP_PROG; focoMudou(); }
      else if (k == SDLK_DOWN) { npZona = NP_ACOES; npIdx = npIdx > 3 ? 3 : npIdx; focoMudou(); }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        switch (npIdx) {
          case 0: alternarLetra(); break;
          case 1: lmus_anterior(); break;
          case 2: lmus_alternar_pausa(); break;
          case 3: lmus_proxima(); break;
          default: abrirFila(); break;
        }
      }
      break;
    // Aleatorio, repetir, salvar, radio.
    case NP_ACOES:
      if (k == SDLK_LEFT && npIdx > 0) { npIdx--; focoMudou(); }
      else if (k == SDLK_RIGHT) {
        if (npIdx < NP_AC_N - 1) npIdx++;
        else irParaPainel();
        focoMudou();
      }
      else if (k == SDLK_UP) { npZona = NP_TRANSP; focoMudou(); }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        LtItem cur;
        if (npIdx == 0) lmus_aleatorio_alternar();
        else if (npIdx == 1) lmus_repetir_ciclar();
        else if (!lmus_atual(&cur)) break;
        else if (npIdx == 2) alternarSalva(&cur);
        else if (npIdx == 4) lmcaminho_abrir(1);
        else lmus_radio(&cur);
      }
      break;
    case NP_LETRA:
      eventoLetra(k);
      break;
    default:   // NP_FILA
      if (k == SDLK_UP && npIdx > 0) { npIdx--; focoMudou(); }
      else if (k == SDLK_DOWN && npIdx < nSeguir - 1) { npIdx++; focoMudou(); }
      else if (k == SDLK_LEFT) { npZona = NP_TRANSP; npIdx = 4; focoMudou(); }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { lmus_ir(npIdx); npIdx = 0; }
      break;
  }
}

static void eventoMenu(const SDL_KeyboardEvent *k) {
  if (k->repeat) return;
  switch (k->keysym.sym) {
    case SDLK_UP: if (menuFoco > 0) menuFoco--; break;
    case SDLK_DOWN: if (menuFoco < menuN - 1) menuFoco++; break;
    case SDLK_RETURN: case SDLK_KP_ENTER: executar(menuAcoes[menuFoco]); break;
    case SDLK_LEFT: menuAberto = 0; break;
    default: if (k->keysym.sym == SDLK_ESCAPE || k->keysym.sym == SDLK_AC_BACK || k->keysym.sym == SDLK_BACKSPACE) menuAberto = 0; break;
  }
}

void lmusicaui_evento(const SDL_Event *e) {
  SDL_Keycode k;
  pediuRelogio = 0;
  if (eqtela_aberta()) { eqtela_evento(e); return; }   // o Equalizador por cima (menu da musica)
  if (lmcaminho_aberto()) { lmcaminho_evento(e); return; }
  if (teclado_aberto()) { teclado_evento(e); return; }
  // Seta do controle: a rolagem volta a seguir o foco.
  if (e->type == SDL_KEYDOWN && !ponteiro_toque() && e->key.keysym.sym != SDLK_RETURN && e->key.keysym.sym != SDLK_KP_ENTER)
    soltarRolagem();
  // A janela da conta fica por cima de tudo: o OK (e o segurar) e dela, nunca
  // do cartao por baixo.
  if (contaModal) {
    ctxhold_cancelar(&hold);
    if (e->type != SDL_KEYDOWN) return;
    focoInicial = 0;
    if (nv_tecla_voltar(e)) { lmFecharConta(); return; }
    switch (e->key.keysym.sym) {
      case SDLK_UP: if (contaFoco > 0) contaFoco--; break;
      case SDLK_DOWN: if (contaFoco < 2) contaFoco++; break;
      case SDLK_RETURN: case SDLK_KP_ENTER: if (!e->key.repeat) lmAcaoConta(contaFoco); break;
      default: break;
    }
    return;
  }
  switch (ctxhold_evento(&hold, e, !menuAberto && itemFocado() != NULL)) {
    case CTXH_CONSUMIDO: return;
    case CTXH_TOQUE:
      if (tocandoAberto) { lmus_ir(npIdx); npIdx = 0; }
      else escolher();
      return;
    case CTXH_LONGO: abrirMenu(itemFocado()); return;
    default: break;
  }
  if (e->type != SDL_KEYDOWN) return;
  focoInicial = 0;
  if (menuAberto) { eventoMenu(&e->key); return; }
  k = e->key.keysym.sym;
  // As teclas de midia do controle, em qualquer lugar da LegacyMusic.
  switch (k) {
    case SDLK_AUDIOPLAY: case SDLK_PAUSE: lmus_alternar_pausa(); return;
    case SDLK_AUDIONEXT: lmus_proxima(); return;
    case SDLK_AUDIOPREV: lmus_anterior(); return;
    case SDLK_AUDIOSTOP: lmus_parar(); return;
    case SDLK_MENU: case SDLK_APPLICATION: {
      // No Tocando agora, sem item da fila em foco: o menu da musica atual
      // (seguir o artista, equalizador...).
      const LtItem *it = itemFocado();
      LtItem cur;
      if (!it && tocandoAberto && lmus_atual(&cur)) it = &cur;
      abrirMenu(it);
      return; }
    default: break;
  }
  if (nv_tecla_voltar(e)) {
    NpLay L;
    if (tocandoAberto) npLayout(&L);
    if (tocandoAberto && npZona == NP_LETRA) { npZona = NP_TRANSP; npIdx = 0; focoMudou(); }
    else if (tocandoAberto && npZona == NP_FILA) { npZona = NP_TRANSP; npIdx = 4; focoMudou(); }
    else if (tocandoAberto && L.sobreCapa && (letraAberta || filaAberta)) { letraAberta = filaAberta = 0; }
    else if (tocandoAberto) fecharTocando();
    else if (aba == ABA_INICIO && consulta[0]) { consulta[0] = 0; fSec = 0; rolY = 0.0f; proximaCopia = 0; irTopo(); cursorTopo = N_ABAS; }
    else if (aba == ABA_HUMORES && humor >= 0) { humor = -1; proximaCopia = 0; if (zona == Z_CONT) { fSec = 0; focoMudou(); } }
    else sair = 1;
    return;
  }
  if (tocandoAberto) eventoTocando(k);
  else eventoNavegar(k);
}

// --- ponteiro e toque ------------------------------------------------------------------
// Os alvos sao registrados no desenho (ponteiro.h): focar poe o foco pela
// mesma variavel das setas; sem `ativar` o clique vira OK, que cai no
// evento de sempre. No toque, o alvo cresce ate 44 dp.
static void alvo(GfxRect r, PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  if (toque()) {
    float m = TOQUE_MIN / lmEsc();
    if (r.w < m) { r.x -= (m - r.w) * 0.5f; r.w = m; }
    if (r.h < m) { r.y -= (m - r.h) * 0.5f; r.h = m; }
  }
  ponteiro_alvo(r.x, r.y, r.w, r.h, focar, ativar, a, b);
}
static void pfTopo(int a, int b) {
  (void)b;
  if (tocandoAberto || menuAberto) return;
  zona = Z_TOPO; cursorTopo = a;
  if (a < N_ABAS) irAba(a);
  focoMudou();
}
static void pfCont(int a, int b) {
  if (tocandoAberto || menuAberto || a < 0 || a >= nSecs || b < 0 || b >= secs[a].n) return;
  zona = Z_CONT; fSec = a; secs[a].f = b; focoInicial = 0;
  rolLivre = 1;   // o ponteiro escolheu o que ja esta a vista: a pagina nao pula
  focoMudou();
}
static void pfMini(int a, int b) { (void)b; if (tocandoAberto || menuAberto) return; zona = Z_MINI; miniFoco = a; focoMudou(); }
static void pfNp(int a, int b) {
  if (!tocandoAberto || menuAberto) return;
  npZona = a; npIdx = a == NP_LETRA ? 0 : b;
  if (a == NP_LETRA) { letraCursor = b; letraMexeu = SDL_GetTicks(); }
  if (a == NP_FILA) filaLivre = 1;
  focoMudou();
}
static GfxRect progRect;
static void paProg(int a, int b) {
  float x = ponteiro_x() / lmEsc(), f;
  (void)a; (void)b;
  npZona = NP_PROG;
  if (progRect.w <= 0.0f || lmus_dur() <= 0.0) return;
  f = anim_clamp((x - progRect.x) / progRect.w, 0.0f, 1.0f);
  lmus_buscar(f * lmus_dur());
}
static void paFecharNp(int a, int b) { (void)a; (void)b; if (tocandoAberto) fecharTocando(); }
static void pfMenu(int a, int b) { (void)b; menuFoco = a; }
static void paFecharMenu(int a, int b) { (void)a; (void)b; menuAberto = 0; }

static float letraUtil(const NpLay *L) { return L->painel.h - 96.0f; }
static int secaoEm(float y) {
  for (int i = 0; i < nSecs; i++) {
    float ys = yCont() + secaoY(i) - rolY;
    if (!oculta(&secs[i]) && y >= ys && y < ys + secaoH(&secs[i])) return i;
  }
  return -1;
}
static int rolar(const PonteiroRolagem *e) {
  float d = e->delta / lmEsc(), *v = NULL, mn = 0.0f, mx = 0.0f, n;
  switch (e->fase) {
    case PONT_ROL_INICIO: {
      float x = e->x / lmEsc(), y = e->y / lmEsc();
      rolAlvo = 0;
      if (menuAberto) return 0;
      if (tocandoAberto) {
        NpLay L;
        npLayout(&L);
        if (e->eixoY && painelVisivel(&L) && x >= L.painel.x && x < L.painel.x + L.painel.w &&
            y >= L.painel.y && y < L.painel.y + L.painel.h) { rolAlvo = letraAberta ? 3 : 4; return 1; }
        return 0;
      }
      if (!e->eixoY) {
        int i = secaoEm(y);
        if (i >= 0 && horizontal(&secs[i])) { rolAlvo = 2; rolSecX = i; return 1; }
      }
      if (y >= yCont() - 8.0f && y < baseConteudo()) { rolAlvo = 1; return 1; }
      return 0; }
    case PONT_ROL_MOVER: case PONT_ROL_INERCIA:
      if (rolAlvo == 1) { v = &rolY; mx = rolYMax(); rolLivre = 1; }
      else if (rolAlvo == 2 && rolSecX >= 0 && rolSecX < nSecs) { v = &secs[rolSecX].rolX; mx = rolXMax(&secs[rolSecX]); rolLivreX[rolSecX] = 1; }
      else if (rolAlvo == 3) {
        NpLay L;
        npLayout(&L);
        v = &letraRol; mn = -letraUtil(&L) * 0.4f; mx = letraY[letraN] - letraUtil(&L) * 0.6f;
        if (mx < mn) mx = mn;
        letraLivreAte = SDL_GetTicks() + 5000u;
      } else if (rolAlvo == 4) { v = &npRolFila; mx = (float)nSeguir * 84.0f; filaLivre = 1; }
      if (!v) return 0;
      n = anim_clamp(*v - d, mn, mx);
      { int limite = n != *v - d;
        *v = n;
        return !(e->fase == PONT_ROL_INERCIA && limite); }
    default:
      if (e->fase == PONT_ROL_FIM || e->fase == PONT_ROL_CANCELAR) rolAlvo = 0;
      return 0;
  }
}

// --- atualizar -------------------------------------------------------------------------
static TxtEstilo letraEstilo(void) { return retrato() || NV_TELA_H < 940.0f ? TXT_LOG_T34 : TXT_ILHA_TITULO; }
static float letraLead(void) { return (letraEstilo() == TXT_LOG_T34 ? 34.0f : 40.0f) * LETRA_LEAD_K; }

// A letra da faixa atual: pede (so com o painel aberto e a faixa ja aberta,
// quando a duracao e a certa), mede as linhas uma vez e rola.
static void letraAtualizar(float dt, Uint32 agora) {
  LtItem cur;
  const LmLetra *l;
  NpLay L;
  float util, alvo = 0.0f, w;
  int foco;
  TxtEstilo est = letraEstilo();
  if (!letraAberta || !lmus_atual(&cur)) return;
  npLayout(&L);
  w = L.painel.w - 40.0f;
  lmus_letra_pedir();   // of what plays, the song or its video; none of the song before while the next one opens
  if (strcmp(letraDe, lmus_letra_id())) {
    snprintf(letraDe, sizeof letraDe, "%s", lmus_letra_id());
    letraCursor = -1; letraTopo = 0; letraRol = 0.0f; letraPos = -1.0f; letraMedida = NULL; letraLivreAte = 0;
  }
  if (!(l = lmletra_de(lmus_letra_id()))) { letraMedida = NULL; return; }
  if (letraMedida != l || letraEstMedido != est || fabsf(letraWMedida - w) > 0.5f) {
    float y = 0.0f, lead = letraLead();
    letraN = l->n < LML_MAX_LINHAS ? l->n : LML_MAX_LINHAS;
    for (int i = 0; i < letraN; i++) {
      const char *t = l->texto + l->linhas[i].off;
      letraY[i] = y;
      y += (t[0] ? lttexto(est, t, 243, 242, 239, 0, 0, w, lead, 0.0f, 3) : lead * 0.5f) + LETRA_GAP;   // sem i18n: o verso pode ser uma chave
    }
    letraY[letraN] = y;
    letraMedida = l; letraEstMedido = est; letraWMedida = w;
  }
  if (letraCursor >= 0 && agora - letraMexeu > 5000u) letraCursor = -1;
  util = letraUtil(&L);
  if (l->sincronizada) {
    foco = letraCursor >= 0 ? letraCursor : letraLinhaAtual(l);
    if (foco >= letraN) foco = letraN - 1;
    // A linha atual com o MEIO a 40% da altura; antes da primeira, ela espera la.
    alvo = foco >= 0 ? (letraY[foco] + letraY[foco + 1] - LETRA_GAP) * 0.5f - util * 0.40f : -util * 0.40f;
    if (alvo > letraY[letraN] - util * 0.6f) alvo = letraY[letraN] - util * 0.6f;
    if (alvo < -util * 0.40f) alvo = -util * 0.40f;
    letraPos = anim_mola(letraPos, (float)foco, dt, 7.0f);
    if (letraLivreAte && agora < letraLivreAte) return;
    letraLivreAte = 0;
    letraRol = anim_mola(letraRol, alvo, dt, 5.0f);
    return;
  }
  // Simples: a pagina anda com a musica (devagar); CIMA/BAIXO mandam por 5 s.
  if (letraTopo >= letraN) letraTopo = letraN ? letraN - 1 : 0;
  if (letraMexeu && agora - letraMexeu < 5000u) alvo = letraY[letraTopo] - LETRA_GAP;
  else {
    double d = lmus_dur(), f = d > 0 ? lmus_pos() / d : 0.0;
    alvo = (float)(f < 0 ? 0 : f > 1 ? 1 : f) * (letraY[letraN] - util * 0.75f);
  }
  if (alvo > letraY[letraN] - util) alvo = letraY[letraN] - util;
  if (alvo < 0.0f) alvo = 0.0f;
  if (letraLivreAte && agora < letraLivreAte) return;
  letraLivreAte = 0;
  letraRol = anim_mola(letraRol, alvo, dt, 1.5f);
}

// As tres cores da capa (uma vez por faixa; ate o decode chegar, ficam as da
// anterior). A troca e animada no atualizar.
static void coresDaCapa(void) {
  LtItem cur;
  char buf[200];
  unsigned char px[16 * 16 * 4];
  const char *url;
  if (!lmus_atual(&cur) || !strcmp(coresDe, cur.id)) return;
  url = capaDe(&cur, buf, sizeof buf);
  if (!url[0]) { lmanim_cores(NULL, corAlvo); snprintf(coresDe, sizeof coresDe, "%s", cur.id); return; }
  if (!tex_cores(url, px)) { tex_obter_larg(url, 520.0f); return; }
  lmanim_cores(px, corAlvo);
  snprintf(coresDe, sizeof coresDe, "%s", cur.id);
}

static int chaveFoco(void) {
  if (menuAberto) return -1;
  if (tocandoAberto) return 1000 + npZona * 100 + (npZona == NP_LETRA || npZona == NP_PROG ? 0 : npIdx);
  if (zona == Z_TOPO) return 2000 + cursorTopo;
  if (zona == Z_MINI) return 3000 + miniFoco;
  return 10000 + fSec * 100 + (fSec < nSecs ? secs[fSec].f : 0);
}
// Quanto do foco a peca `chave` tem agora: a que entra cresce, a que saiu encolhe.
static float pesoFoco(int chave) {
  if (chave == focoAtual) return fAnim;
  if (chave == focoAnt) return 1.0f - fAnim;
  return 0.0f;
}

void lmusicaui_atualizar(float dt, Uint32 agora) {
  int niv = nivel();
  if (lmus_salvar_passo()) proximaCopia = 0;
  lmcaminho_atualizar(dt, agora);
  if (teclado_aberto()) teclado_atualizar(dt, agora);
  if (digitando && !teclado_aberto()) {
    digitando = 0;
    if (teclado_resultado() == TECLADO_PRONTO) {
      snprintf(consulta, sizeof consulta, "%s", teclado_texto());
      aba = ABA_INICIO; fSec = 0; rolY = 0.0f; proximaCopia = 0;
      entraDesde = agora ? agora : 1;
      if (consulta[0]) { legacytube_buscar(LT_MUSICA, consulta); zona = Z_TOPO; cursorTopo = N_ABAS; }
    }
  }
  if (ctxhold_passo(&hold, agora, 1)) { if (abrirMenu(itemFocado())) ctxhold_cancelar(&hold); }
  // A playlist escolhida chegou: vira a fila, do comeco.
  if (listaTocar[0]) {
    int e = ytconta_lista_estado(listaTocar);
    if (e == YTC_PRONTO) {
      static LtItem v[LM_FILA_MAX];
      int n = ytconta_lista_itens(listaTocar, v, LM_FILA_MAX);
      listaTocar[0] = 0;
      if (n > 0) lmus_tocar_lista(v, n, 0);
      else ilha_avisar("ytconta-lista", ILHA_INFO, "aj_list-music", i18n("Nada por aqui ainda"), 3000u, 0);
    } else if (e != YTC_CARREGANDO) {
      listaTocar[0] = 0;
      ilha_avisar("ytconta-lista", ILHA_ERRO, "aj_list-music", i18n("Não deu para carregar a playlist."), 3500u, 0);
    }
  }
  if (!proximaCopia || agora >= proximaCopia) {
    montar();
    if (zona == Z_CONT && (!nSecs || !secs[fSec].n)) { int p = proximaSecao(-1, 1); if (p >= 0) entrarSecao(p, 0, 1); else irTopo(); }
    if (zona == Z_MINI && !lmus_tem()) irTopo();
    // Na abertura o foco desce para o primeiro item assim que ele chega.
    if (focoInicial && zona == Z_TOPO && nSecs) { int p = proximaSecao(-1, 1); if (p >= 0) { entrarSecao(p, 0, 1); focoInicial = 0; } }
    nSeguir = lmus_a_seguir(aSeguir, LM_FILA_MAX);
    proximaCopia = agora + 300u;
  }
  // O foco mudou (seta, ponteiro, dado novo): a peca nova entra, a velha sai.
  { int c = chaveFoco();
    if (c != focoAtual) { focoAnt = focoAtual; focoAtual = c; fAnim = 0.0f; } }
  fAnim = anim_mola(fAnim, 1.0f, dt, 14.0f);
  // A mini barra sobe quando algo comeca a tocar (e desce quando para).
  miniSobe = anim_mola(miniSobe, lmus_tem() ? 1.0f : 0.0f, dt, 6.0f);
  if (miniSobe < 0.002f && !lmus_tem()) miniSobe = 0.0f;
  eqEnergia = anim_mola(eqEnergia, lmus_estado() == LM_TOCANDO ? 1.0f : 0.0f, dt, 5.0f);
  respAmp = anim_mola(respAmp, lmus_estado() == LM_TOCANDO && niv != NIV_BAIXO ? 1.0f : 0.0f, dt, 2.5f);
  if (entraDesde && (Sint32)(agora - entraDesde) > 2500) entraDesde = 0;
  if (tocandoAberto) {
    NpLay L;
    if (!lmus_tem()) tocandoAberto = 0;
    npLayout(&L);
    if (npZona == NP_FILA && (npIdx >= nSeguir || letraAberta || (L.sobreCapa && !filaAberta))) {
      if (nSeguir && npIdx >= nSeguir && !letraAberta && (!L.sobreCapa || filaAberta)) npIdx = nSeguir - 1;
      else { npZona = NP_TRANSP; npIdx = 4; }
    }
    if (npZona == NP_LETRA && !letraAberta) { npZona = NP_TRANSP; npIdx = 0; }
    letraAtualizar(dt, agora);
    coresDaCapa();
  }
  // As cores das bolhas andam ate as da capa nova (e param, para o assado parar).
  for (int i = 0; i < 3; i++) {
    LmCor *a = &corAtual[i], *b = &corAlvo[i];
    a->r = anim_mola(a->r, b->r, dt, 2.5f); a->g = anim_mola(a->g, b->g, dt, 2.5f); a->b = anim_mola(a->b, b->b, dt, 2.5f);
    if (fabsf(a->r - b->r) + fabsf(a->g - b->g) + fabsf(a->b - b->b) < 0.006f) *a = *b;
  }
  // A arte do cartao grande em foco aproxima devagar (1,2 s); os outros voltam.
  { Secao *s = secFocada();
    for (int i = 0; i < LT_MAX_ITENS; i++) {
      float alvoZ = s && s->tipo == S_DESTAQUES && s->f == i && !tocandoAberto && !menuAberto && niv != NIV_BAIXO ? 1.0f : 0.0f;
      destZoom[i] = anim_mola(destZoom[i], alvoZ, dt, 2.6f);
    } }
  // Rolagem: a linha em foco inteira na area; no cartao, ele perto da borda.
  if (!rolLivre) {
    float util = baseConteudo() - yCont(), alvo = 0.0f;
    if (zona == Z_CONT && fSec < nSecs) {
      Secao *s = &secs[fSec];
      float ys = secaoY(fSec), yl = ys + H_TIT, h = linhaH(s->tipo);
      if (s->tipo == S_DESTAQUES) h = destH();
      else if (s->tipo == S_CARTOES) h = cardW() + CARD_TXT;
      else if (s->tipo == S_HUMORES) { yl += (float)(s->f / colunas(S_HUMORES)) * (TILE_H + TILE_GAP); h = TILE_H; }
      else yl += (float)(s->f / colunas(s->tipo)) * (h + LIN_GAP);
      if (yl + h + 24.0f - util > 0.0f) alvo = yl + h + 24.0f - util;
      // O titulo da secao fica a vista quando ele e a linha cabem juntos.
      if (alvo > ys && yl + h + 24.0f - ys <= util) alvo = ys;
      if (proximaSecao(-1, 1) == fSec && (horizontal(s) || s->f < colunas(s->tipo))) alvo = 0.0f;
    }
    rolY = anim_mola(rolY, alvo, dt, NV_MOLA_SCROLL);
  } else rolY = anim_clamp(rolY, 0.0f, rolYMax());
  for (int i = 0; i < nSecs; i++) if (horizontal(&secs[i])) {
    Secao *s = &secs[i];
    float p = passoX(s), alvoX = (float)s->f * p - p * 0.5f, maxX = rolXMax(s);
    if (rolLivreX[i]) { s->rolX = anim_clamp(s->rolX, 0.0f, maxX); continue; }
    if (alvoX > maxX) alvoX = maxX;
    if (alvoX < 0.0f) alvoX = 0.0f;
    s->rolX = anim_mola(s->rolX, alvoX, dt, NV_MOLA_SCROLL);
  }
}

// --- fundo ---------------------------------------------------------------------------
// Assado no quadro pequeno (GFX_CANAL_MUSICA), em coordenadas de layout REAIS
// (o assado desenha sem a escala da tela). Home: a luz vinho no alto a
// direita e a azul embaixo a esquerda, derivando (16 s e 20 s, o mockup).
// Tocando agora: as tres bolhas das cores da capa (18, 22 e 16 s) e o veu
// escuro por cima. No nivel BAIXO o tempo fica parado: e um degrade fixo.
typedef struct { int np; double t; LmCor c[3]; float w, h; } LmPintura;
static LmPintura pintura;
static void pintarFundo(void *ctx) {
  const LmPintura *p = ctx;
  float W = p->w, H = p->h, kx = W / 1920.0f, ky = H / 1080.0f, kr = fmaxf(kx, ky);
  GfxRect tela = { 0, 0, W, H };
  if (!p->np) {
    float a = lmanim_onda(p->t, 16.0f), b = 1.0f - lmanim_onda(p->t, 20.0f);
    gfx_cor(tela, 0, 0.027f, 0.063f, 0.102f, 1.0f);   // #07101A
    gfx_luz_canto(tela, 0, (1590.0f + 60.0f * a) * kx, (60.0f - 30.0f * a) * ky, 760.0f * (1.0f + 0.1f * a) * kr,
                  0.357f, 0.137f, 0.275f, 0.72f);    // #5B2346
    gfx_luz_canto(tela, 0, (135.0f - 60.0f * b) * kx, (1080.0f + 30.0f * b) * ky, 700.0f * (1.0f + 0.1f * b) * kr,
                  0.086f, 0.196f, 0.310f, 0.95f);    // #16324F
    gfx_luz_canto(tela, 0, (1180.0f + 120.0f * b) * kx, (1000.0f - 30.0f * a) * ky, 560.0f * kr,
                  LM_ROSA_R * 0.42f, LM_ROSA_G * 0.42f, LM_ROSA_B * 0.42f, 0.22f);
    return;
  }
  { float a = lmanim_onda(p->t, 18.0f), b = lmanim_onda(p->t, 22.0f), c = 1.0f - lmanim_onda(p->t, 16.0f);
    gfx_cor(tela, 0, p->c[1].r * 0.20f + 0.02f, p->c[1].g * 0.20f + 0.01f, p->c[1].b * 0.20f + 0.03f, 1.0f);
    gfx_luz_canto(tela, 0, (300.0f + 180.0f * a) * kx, (240.0f + 90.0f * a) * ky, 640.0f * (1.0f + 0.25f * a) * kr,
                  p->c[0].r, p->c[0].g, p->c[0].b, 0.85f);
    gfx_luz_canto(tela, 0, (1680.0f - 210.0f * b) * kx, (930.0f - 60.0f * b) * ky, 620.0f * (1.1f - 0.2f * b) * kr,
                  p->c[1].r, p->c[1].g, p->c[1].b, 0.85f);
    gfx_luz_canto(tela, 0, (945.0f - 210.0f * c) * kx, (705.0f - 60.0f * c) * ky, 440.0f * (0.9f + 0.2f * c) * kr,
                  p->c[2].r, p->c[2].g, p->c[2].b, 0.55f);
    gfx_cor(tela, 0, 0.039f, 0.024f, 0.071f, 0.42f); }   // rgba(10,6,18,.42)
}
// Devolve 0 sem quadro pequeno (o chamador pinta o fundo de sempre).
static int fundoMusica(int np) {
  int niv = nivel();
  double s = agoraDes * 0.001, hz = niv == NIV_CHEIO ? 30.0 : niv == NIV_LEVE ? 15.0 : 0.0, q = hz > 0 ? floor(s * hz) : 0.0;
  float k[13];
  GLuint t;
  pintura.np = np; pintura.t = hz > 0 ? q / hz : 0.0;
  pintura.w = NV_LAYOUT_REAL_W; pintura.h = NV_LAYOUT_REAL_H;
  memcpy(pintura.c, corAtual, sizeof pintura.c);
  k[0] = (float)np; k[1] = (float)fmod(q, 1.0e6); k[2] = pintura.w; k[3] = pintura.h;
  for (int i = 0; i < 3; i++) {
    k[4 + i * 3] = np ? corAtual[i].r : 0.0f; k[5 + i * 3] = np ? corAtual[i].g : 0.0f; k[6 + i * 3] = np ? corAtual[i].b : 0.0f;
  }
  t = gfx_luz_canal(GFX_CANAL_MUSICA, k, 13, pintarFundo, &pintura);
  if (!t) return 0;
  gfx_luz_canal_desenhar(t, 1.0f, NULL, 1);
  return 1;
}

// --- pecas de desenho --------------------------------------------------------------------
// A capa: o GFX_CARD do cartaz (clareia e brilha com `f`) recortado em quadrado.
// `brilho` = a faixa do foco entrando (revela_varre), 0 assentada.
static int capaAnda;   // the large cover of the player: it may move (lmmove.h)
static void capa(GfxRect r, const LtItem *it, float f, float raioPx, float brilho) {
  char buf[200];
  const char *url = capaDe(it, buf, sizeof buf);
  char usada[700];
  GLuint t = lmcapa_tex(url, r.w, usada, sizeof usada);   // sharp for this size
  if (!t) {
    gfx_cor(r, raioPx / r.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
    gfx_icone((GfxRect){ r.x + r.w * 0.32f, r.y + r.h * 0.32f, r.w * 0.36f, r.h * 0.36f }, "aj_music", 0.953f, 0.949f, 0.937f, 0.35f);
    return;
  }
  { float asp = tex_aspecto(usada);
    if (capaAnda) t = lmmove_capa(LMM_TOCA, t, &asp, r.w);
    gfx_tex_aspect_atual = asp; }
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_varre_atual = brilho;
  gfx_rect(r, t, GFX_CARD, f > 0.004f ? f : 0.0f, 0, 0, raioPx / r.h, 1, 1, 1, 1);
  gfx_varre_atual = 0.0f;
  gfx_card_forcar_cover_atual = 0.0f;
  gfx_tex_aspect_atual = 0.0f;
}
static GfxRect escalado(GfxRect r, float esc, float dy) {
  float w = r.w * esc, h = r.h * esc;
  return (GfxRect){ r.x + (r.w - w) * 0.5f, r.y + (r.h - h) * 0.5f + dy, w, h };
}
// Sombra caida do item em foco (some sozinha nos efeitos minimos).
static void sombraFoco(GfxRect r, float f, float alfa) {
  if (f <= 0.01f) return;
  gfx_rect((GfxRect){ r.x - 14, r.y + 14, r.w + 28, r.h + 30 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, alfa * f);
}
static void anelBranco(GfxRect r, float raioPx, float f) {
  if (f > 0.01f) gfx_anel_fora(r, raioPx / r.h, 0.0f, 4.0f, 1, 1, 1, 0.92f * f);
}
static float brilhoDe(int chave, float f) {
  if (f < 0.5f || chave != focoAtual) return 0.0f;
  return revela_varre(&varre, chave, agoraDes);
}

// O equalizador: `n` barras de baixo para cima a partir de yBase.
static void eqBarras(float x, float yBase, float h, float bw, float gap, int n, float cr, float cg, float cb, float a) {
  static const float FIXO[4] = { 0.6f, 1.0f, 0.45f, 0.8f };
  double t = agoraDes * 0.001;
  LmNivel nv;
  int ha = !anim_politica_reduzida && lmnivel_ha();
  if (ha && !lmnivel_ler(SDL_GetTicks(), &nv)) memset(&nv, 0, sizeof nv);
  for (int i = 0; i < n; i++) {
    float f = ha ? 0.14f + 0.86f * nv.faixa[n > 1 ? i * (LMNIVEL_FAIXAS - 1) / (n - 1) : 0] : anim_politica_reduzida ? FIXO[i & 3] : lmanim_eq(t, i, eqEnergia), hh = h * f;
    gfx_cor((GfxRect){ x + (float)i * (bw + gap), yBase - hh, bw, hh }, 0.5f, cr, cg, cb, a);
  }
}

// O indicador "tocando" (ou abrindo) no lugar da duracao.
static int marcaTocando(const LtItem *it, float xDir, float yc) {
  LtItem cur;
  if (!lmus_atual(&cur) || strcmp(cur.id, it->id)) return 0;
  if (lmus_estado() == LM_RESOLVENDO)
    gfx_icone((GfxRect){ xDir - 26.0f, yc - 13.0f, 26.0f, 26.0f }, "aj_loader", LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, 1.0f);
  else eqBarras(xDir - 26.0f, yc + 11.0f, 22.0f, 4.5f, 3.0f, 4, LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, 1.0f);
  return 1;
}

static void linhaMusica(GfxRect r, const LtItem *it, int rank, int foco, float f) {
  float ca = r.h - 20.0f, x = r.x + 10.0f, yc = r.y + r.h * 0.5f;
  char art[100], dur[24];
  TxtLinha tt, ta, td;
  float tw;
  if (foco) ajustes_ui_foco_linha(r, 18.0f);
  if (rank > 0) {
    char n[8];
    TxtLinha tn;
    snprintf(n, sizeof n, "%d", rank);
    tn = txt_linha(TXT_V3_CHIP, n, TX);
    if (rank <= 3) txt_desenhar_tom(tn, x + (44.0f - (float)tn.w) * 0.5f, yc - tn.h * 0.5f, LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, 1.0f);
    else txt_desenhar_alpha(tn, x + (44.0f - (float)tn.w) * 0.5f, yc - tn.h * 0.5f, 0.55f);
    x += 56.0f;
  }
  capa((GfxRect){ x, r.y + 10.0f, ca, ca }, it, f, 10.0f, 0.0f);
  x += ca + 18.0f;
  dur[0] = 0;
  if (it->duracao > 0) tempoTxt((double)it->duracao, dur, sizeof dur);
  td = txt_linha(TXT_ILHA_HORA_L, dur, TX);
  tw = r.x + r.w - 20.0f - x - (dur[0] ? (float)td.w + 16.0f : 40.0f);
  if (tw < 40.0f) tw = 40.0f;
  artista(it->canal, art, sizeof art);
  tt = txt_linha_corta_cru(TXT_ILHA_NOME, it->titulo, TX, tw);
  ta = txt_linha_corta_cru(TXT_ILHA_SUB_L, art, TX, tw);
  txt_desenhar_alpha(tt, x, yc - (float)(tt.h + ta.h + 2) * 0.5f, foco ? 1.0f : 0.92f);
  txt_desenhar_alpha(ta, x, yc - (float)(tt.h + ta.h + 2) * 0.5f + (float)tt.h + 2.0f, 0.58f);
  if (!marcaTocando(it, r.x + r.w - 18.0f, yc) && dur[0])
    txt_desenhar_alpha(td, r.x + r.w - 20.0f - (float)td.w, yc - td.h * 0.5f, 0.5f);
}

// A capa quadrada da fileira: cresce 10% e sobe com o foco, contorno branco,
// sombra e o brilho que passa uma vez.
static void cartaoMusica(float x, float y, float w, const LtItem *it, float f, int carregando, int chave) {
  float esc = 1.0f + 0.10f * f;
  GfxRect r = escalado((GfxRect){ x, y, w, w }, esc, -9.0f * f);
  char art[100];
  TxtLinha tt, ta;
  sombraFoco(r, f, 0.60f);
  anelBranco(r, 14.0f * esc, f);
  capa(r, it, f, 14.0f * esc, brilhoDe(chave, f));
  if (carregando || (it->id[0] && lmus_abrindo_id(it->id))) {
    TxtLinha tb = txt_linha(TXT_ILHA_ITEM, i18n("Abrindo…"), 255, 255, 255, 255);
    gfx_cor(r, 14.0f * esc / r.h, 0, 0, 0, 0.55f);
    txt_desenhar(tb, r.x + (r.w - tb.w) * 0.5f, r.y + (r.h - tb.h) * 0.5f);
  }
  artista(it->canal, art, sizeof art);
  tt = txt_linha_corta_cru(TXT_ILHA_NOME, it->titulo, TX, w);
  ta = txt_linha_corta_cru(TXT_ILHA_SUB_L, art, TX, w);
  txt_desenhar_alpha(tt, x, y + w + 14.0f, 0.9f + 0.1f * f);
  txt_desenhar_alpha(ta, x, y + w + 18.0f + tt.h, 0.58f);
}

// O CARTAO GRANDE de "Escolhas para voce": a arte enche o cartao (GFX_JANELA:
// a janela da arte encolhe e a arte aproxima, sem sair dos cantos), veu
// embaixo, kicker, titulo e sub; no foco cresce 5%, contorno, sombra e uma luz
// que atravessa uma vez.
static void cartaoDestaque(float x, float y, int k, const Secao *s, float f) {
  float w = destW(), h = destH(), esc = 1.0f + 0.05f * f, raio = 22.0f * esc;
  GfxRect r = escalado((GfxRect){ x, y, w, h }, esc, -6.0f * f);
  const LtItem *it = &s->itens[k];
  char buf[200];
  const char *url = capaDe(it, buf, sizeof buf);
  char usada[700];
  GLuint t = lmcapa_tex(url, r.w * 9.0f / 16.0f, usada, sizeof usada);   // the card is 16:9
  float tx = r.x + 30.0f * esc, tw = r.w - 60.0f * esc, yb = r.y + r.h - 26.0f * esc;
  TxtLinha lt, ls;
  sombraFoco(r, f, 0.55f);
  anelBranco(r, raio, f);
  if (t) {
    float z = 1.0f + 0.12f * destZoom[k], ja = (r.w / r.h) * (9.0f / 16.0f) / z, jh = 1.0f / z;
    if (ja > 1.0f) { jh /= ja; ja = 1.0f; }
    gfx_janela_atual[0] = (1.0f - ja) * 0.5f; gfx_janela_atual[1] = (1.0f - jh) * 0.5f;
    gfx_janela_atual[2] = ja; gfx_janela_atual[3] = jh;
    gfx_tex_aspect_atual = tex_aspecto(usada);
    gfx_rect(r, t, GFX_JANELA, 0.0f, 0.0f, 0.0f, raio / r.h, 1, 1, 1, 1);
    gfx_tex_aspect_atual = 0.0f;
    gfx_janela_atual[0] = gfx_janela_atual[1] = 0.0f; gfx_janela_atual[2] = gfx_janela_atual[3] = 1.0f;
  } else {
    gfx_cor(r, raio / r.h, 0.20f, 0.07f, 0.16f, 1.0f);
    gfx_icone((GfxRect){ r.x + r.w * 0.5f - 36.0f, r.y + r.h * 0.38f - 36.0f, 72.0f, 72.0f }, "aj_music", 1, 1, 1, 0.30f);
  }
  gfx_veu_base(r, raio / r.h, 0.62f, 0.68f);
  // A luz que atravessa uma vez quando o foco chega (some sozinha no nivel leve).
  if (f > 0.5f && focoDesde && nivel() != NIV_BAIXO) {
    float p = (float)(agoraDes - focoDesde) / 1000.0f;
    if (p < 1.0f) gfx_luz_canto(r, raio / r.h, r.w * (-0.25f + 1.5f * revela_saida(p)), r.h * 0.45f, r.h * 0.85f,
                                1, 1, 1, 0.20f * (1.0f - p));
  }
  if ((destTipo[k] == D_LISTA && listaTocar[0] && !strcmp(listaTocar, destRef[k])) ||
      (destTipo[k] != D_LISTA && it->id[0] && lmus_abrindo_id(it->id))) {
    TxtLinha tb = txt_linha(TXT_ILHA_ITEM, i18n("Abrindo…"), 255, 255, 255, 255);
    gfx_cor(r, raio / r.h, 0, 0, 0, 0.45f);
    txt_desenhar(tb, r.x + (r.w - tb.w) * 0.5f, r.y + (r.h - tb.h) * 0.4f);
  }
  ls = txt_linha_corta_cru(TXT_ILHA_SUB, destSub[k], 255, 255, 255, 255, tw);
  lt = txt_linha_corta_cru(TXT_V3_NOME, destTit[k], 255, 255, 255, 255, tw);
  yb -= (float)ls.h;
  txt_desenhar_alpha(ls, tx, yb, 0.82f);
  yb -= (float)lt.h + 4.0f;
  txt_desenhar(lt, tx, yb);
  ajustes_ui_kicker(destKick[k], tx, yb - 26.0f, 1.65f);
}

// O ladrilho do humor (aba Radio): degrade nas duas cores dele, icone e nome.
static void tileHumor(GfxRect r0, int i, float f, int ativo) {
  float esc = 1.0f + 0.05f * f, raio = 22.0f * esc;
  GfxRect r = escalado(r0, esc, -4.0f * f);
  const float *c0 = HUMORES[i].c[0], *c1 = HUMORES[i].c[1];
  TxtLinha l;
  sombraFoco(r, f, 0.45f);
  anelBranco(r, raio, f);
  gfx_cor(r, raio / r.h, c0[0], c0[1], c0[2], 1.0f);
  gfx_luz_canto(r, raio / r.h, r.w * 0.85f, r.h * 0.10f, r.w * 0.75f, c1[0], c1[1], c1[2], 0.85f);
  gfx_icone((GfxRect){ r.x + 26.0f, r.y + (r.h - 40.0f) * 0.5f, 40.0f, 40.0f }, HUMORES[i].icone, 1, 1, 1, 0.95f);
  l = txt_linha_corta(TXT_V3_LN_B, i18n(HUMORES[i].nome), 255, 255, 255, 255, r.w - 140.0f);
  txt_desenhar(l, r.x + 84.0f, r.y + (r.h - l.h) * 0.5f);
  if (ativo) eqBarras(r.x + r.w - 48.0f, r.y + r.h * 0.5f + 12.0f, 24.0f, 4.5f, 3.0f, 4, 1, 1, 1, 0.95f);
}

static void esqueletoLinhas(float x, float y, float w) {
  for (int i = 0; i < 2; i++) {
    float yy = y + (float)i * (LIN_H + LIN_GAP);
    gfx_esqueleto((GfxRect){ x + 10.0f, yy + 10.0f, LIN_H - 20.0f, LIN_H - 20.0f }, 10.0f / (LIN_H - 20.0f),
                  NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
    gfx_esqueleto((GfxRect){ x + LIN_H + 8.0f, yy + 24.0f, w * 0.35f, 16.0f }, 0.5f,
                  NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 0.8f);
  }
}

// As secoes, com a ESCADA de entrada (cada secao 90 ms depois da anterior,
// cada item 60 ms depois do vizinho: sobe 27 px e aparece em 0,6 s).
static void desenharSecoes(void) {
  float X = x0(), W = larg(), topo = yCont() - 8.0f, base = baseConteudo();
  int registra = !menuAberto && !tocandoAberto;
  gfx_recorte(X - 30.0f, topo - 16.0f, W + 60.0f, base - topo + 16.0f);
  for (int i = 0; i < nSecs; i++) {
    Secao *s = &secs[i];
    float ys = yCont() + secaoY(i) - rolY, yb = ys + H_TIT, p;
    int focoSec = zona == Z_CONT && fSec == i && !menuAberto && !tocandoAberto;
    TxtLinha t;
    if (oculta(s) || ys + secaoH(s) < topo || ys > base) continue;
    p = entra(entraDesde, 90.0f * (float)i, 600.0f);
    gfx_opacidade_grupo = p;
    t = txt_linha_corta(TXT_ROW_TITULO, s->titulo, TX, estreito() ? W : W * 0.6f);
    txt_desenhar_alpha(t, X, ys + (H_TIT - 14.0f - t.h) * 0.5f + 27.0f * (1.0f - p), focoSec ? 1.0f : 0.86f);
    { float xs = X + t.w + 20.0f;
      // "Em alta · US" (parada de outro pais): tambem no celular, se couber.
      if (s->etiqueta[0] && W - (xs - X) > 90.0f) {
        TxtLinha te = txt_linha_corta(TXT_CAPTION2, s->etiqueta, TX, W - (xs - X));
        txt_desenhar_alpha(te, xs, ys + (H_TIT - 14.0f - te.h) * 0.5f + 3.0f + 27.0f * (1.0f - p), 0.62f);
        xs += te.w + 18.0f;
      }
      if (s->sub[0] && !estreito() && X + W - xs > 60.0f) {
        TxtLinha ts = txt_linha_corta(TXT_ILHA_SUB_L, s->sub, TX, X + W - xs - 4.0f);
        txt_desenhar_alpha(ts, xs, ys + (H_TIT - 14.0f - ts.h) * 0.5f + 3.0f + 27.0f * (1.0f - p), 0.5f);
      } }
    gfx_opacidade_grupo = 1.0f;
    if (!s->n) {
      if (s->carregando) esqueletoLinhas(X, yb, colW(S_LINHAS));
      else if (s->vazio[0])
        txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_SUB_L, s->vazio, TX, W), X, yb + 6.0f, 0.55f);
      continue;
    }
    if (horizontal(s)) {
      float pw = passoX(s), iw = s->tipo == S_DESTAQUES ? destW() : cardW(), ih = s->tipo == S_DESTAQUES ? destH() : iw + CARD_TXT;
      int vis = 0;
      for (int k = 0; k < s->n; k++) {
        float x = X + (float)k * pw - s->rolX, pk, f;
        int chave = 10000 + i * 100 + k;
        if (x + iw < X - 40.0f || x > X + W + 40.0f) continue;
        pk = entra(entraDesde, 90.0f * (float)i + 60.0f * (float)vis + 60.0f, 650.0f);
        vis++;
        f = focoSec || chave == focoAnt ? pesoFoco(chave) : 0.0f;
        gfx_opacidade_grupo = pk;
        if (s->tipo == S_DESTAQUES) cartaoDestaque(x, yb + 27.0f * (1.0f - pk), k, s, f);
        else cartaoMusica(x, yb + 27.0f * (1.0f - pk), iw, &s->itens[k], f,
                          s->lista && listaTocar[0] && !strcmp(listaTocar, listaRefs[k]), chave);
        gfx_opacidade_grupo = 1.0f;
        if (registra) {
          float ax = fmaxf(x, X - 24.0f), aw = fminf(x + iw, X + W + 24.0f) - ax;
          if (aw > 0.0f) ponteiro_alvo_faixa(ax, yb, aw, ih, topo, base, pfCont, NULL, i, k);
        }
      }
      continue;
    }
    { int c = colunas(s->tipo);
      float cw = colW(s->tipo), h = s->tipo == S_HUMORES ? TILE_H : linhaH(s->tipo), g = s->tipo == S_HUMORES ? TILE_GAP : LIN_GAP;
      for (int k = 0; k < s->n; k++) {
        GfxRect r = { X + (float)(k % c) * (cw + COL_GAP), yb + (float)(k / c) * (h + g), cw, h };
        int chave = 10000 + i * 100 + k, foco = focoSec && s->f == k;
        float pk, f;
        if (r.y + r.h < topo || r.y > base) continue;
        pk = entra(entraDesde, 90.0f * (float)i + 60.0f * (float)(k / c) + 30.0f * (float)(k % c) + 60.0f, 650.0f);
        f = focoSec || chave == focoAnt ? pesoFoco(chave) : 0.0f;
        gfx_opacidade_grupo = pk;
        { GfxRect rr = r; rr.y += 27.0f * (1.0f - pk);
          if (s->tipo == S_HUMORES) tileHumor(rr, k, f, humor == k);
          else linhaMusica(rr, &s->itens[k], s->tipo == S_RANK ? k + 1 : 0, foco, f); }
        gfx_opacidade_grupo = 1.0f;
        if (registra) ponteiro_alvo_faixa(r.x, r.y, r.w, r.h, topo, base, pfCont, NULL, i, k);
      } }
  }
  gfx_sem_recorte();
}

// O topo: a marca a esquerda e as abas numa pilula de vidro centrada. Larga
// (TV): o nome de cada aba; estreita: so os icones (a aba aberta com o nome,
// se couber). A lupa no fim mostra a busca atual.
static void ptLmAjustes(int a, int b) { (void)a; (void)b; ajustes_pedir_abrir_modulo(4); }
static float somaTrilho(const float *ws) {
  float t = 12.0f;
  for (int i = 0; i <= N_ABAS; i++) t += ws[i] + (i ? 4.0f : 0.0f);
  return t;
}
static void desenharTopo(void) {
  float th = topoH(), yc = Y_TOPO + th * 0.5f, W = NV_TELA_W;
  // A engrenagem e o perfil ficam SEMPRE na tela (o foco das setas chega
  // neles): o lugar deles e guardado antes do trilho.
  float botoes = 2.0f * th + 10.0f + 14.0f;
  // A borda direita do topo: a margem, ou o canto esquerdo da pilula da ilha
  // (relogio + medidor de desempenho, avisos) quando ela cresce ate aqui.
  // Trilho, engrenagem e perfil ficam sempre a esquerda dela.
  float xMax = ilha_limite_dir(Y_TOPO - 8.0f, Y_TOPO + th + 24.0f, 24.0f, W - margemD());
  float lx = retrato() || toque() ? x0() : fmaxf(x0(), ajustes_ilha_x() / lmEsc() + 202.0f), fim;
  float ws[N_ABAS + 1], tot = 0.0f, px;
  int icones = W < 1500.0f, comNome = !estreito();
  TxtLinha ls[N_ABAS + 1];
  // A marca: o ladrilho rosa com a nota, e o nome quando sobra lugar.
  { GfxRect tile = { lx, yc - 24.0f, 48.0f, 48.0f };
    gfx_cor(tile, 0.30f, LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, 1.0f);
    gfx_luz_canto(tile, 0.30f, 6.0f, 6.0f, 52.0f, 1.0f, 0.72f, 0.78f, 0.55f);
    gfx_icone((GfxRect){ lx + 12.0f, yc - 12.0f, 24.0f, 24.0f }, "aj_music", 1, 1, 1, 1.0f);
    fim = lx + 48.0f; }
  for (int i = 0; i <= N_ABAS; i++) {
    ls[i] = i < N_ABAS ? txt_linha_corta(TXT_ILHA_NOME, nomeAba(i), 255, 255, 255, 255, 400.0f)
                       : txt_linha_corta_cru(TXT_ILHA_NOME, consulta, 255, 255, 255, 255, icones ? 160.0f : 280.0f);
    if (i == N_ABAS) ws[i] = 64.0f + (consulta[0] ? (float)ls[i].w + 18.0f : 0.0f);
    else if (!icones) ws[i] = (float)ls[i].w + 48.0f;
    else ws[i] = i == aba && W >= 900.0f ? 64.0f + (float)ls[i].w + 20.0f : 72.0f;
    tot += ws[i] + (i ? 4.0f : 0.0f);
  }
  tot += 12.0f;
  if (comNome) {
    TxtLinha nome = txt_linha(TXT_AJ_TIT28, "LegacyMusic", TX);
    if (fim + 14.0f + nome.w + 32.0f + tot + botoes <= xMax) {
      txt_desenhar(nome, fim + 14.0f, yc - nome.h * 0.5f);
      fim += 14.0f + nome.w;
    }
  }
  // Sem lugar (celular em pe, janela estreita): as abas viram icones, a busca
  // perde o texto, a aba aberta perde o nome e, no fim, todas encolhem juntas
  // (nunca abaixo de 52, o alvo de toque).
  { float cabe = xMax - botoes - (fim + 16.0f);
    if (tot > cabe && !icones) {
      icones = 1;
      for (int i = 0; i < N_ABAS; i++) ws[i] = i == aba && W >= 900.0f ? 64.0f + (float)ls[i].w + 20.0f : 72.0f;
      tot = somaTrilho(ws);
    }
    if (tot > cabe && ws[N_ABAS] > 64.0f) { ws[N_ABAS] = 64.0f; tot = somaTrilho(ws); }
    if (tot > cabe && aba < N_ABAS && ws[aba] > 72.0f) { ws[aba] = 72.0f; tot = somaTrilho(ws); }
    if (tot > cabe) {
      float k = (cabe - 12.0f - 4.0f * (float)N_ABAS) / (tot - 12.0f - 4.0f * (float)N_ABAS);
      for (int i = 0; i <= N_ABAS; i++) ws[i] = fmaxf(52.0f, ws[i] * k);
      tot = somaTrilho(ws);
    } }
  px = fmaxf(fim + 28.0f, (W - tot) * 0.5f);
  if (px + tot > xMax - botoes) px = fmaxf(fim + 16.0f, xMax - botoes - tot);
  // O trilho chapado (sem passada de desfoque: a mini barra ja e o vidro da
  // tela); sem vidro, o #1A1C21 do topo A27 opaco.
  { GfxRect trilho = { px, Y_TOPO, tot, th };
    if (ajustes_vidro()) gfx_vidro_chip(trilho, 0.5f, 0.55f, 1.0f);
    else gfx_cor(trilho, 0.5f, 0.102f, 0.110f, 0.129f, 1.0f);
    // Atalho rapido de Ajustes (engrenagem) + Perfil/YouTube logo a direita do trilho.
    { float bx = fminf(trilho.x + trilho.w + 14.0f, xMax - 2.0f * th - 10.0f);
      {
        GfxRect sr = { bx, Y_TOPO, th, th };
        int fAj = !tocandoAberto && !menuAberto && zona == Z_TOPO && cursorTopo == N_ABAS + 1;
        gfx_cor(sr, 0.5f, 1.0f, 1.0f, 1.0f, fAj ? 0.96f : 0.08f);
        gfx_anel(sr, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f, fAj ? 0.95f : 0.16f);
        { float kc = fAj ? 0.06f : 0.95f;
          gfx_icone((GfxRect){ sr.x + (sr.w - 22.0f) * 0.5f, sr.y + (sr.h - 22.0f) * 0.5f, 22.0f, 22.0f }, "aj_settings-2", kc, kc, kc, fAj ? 1.0f : 0.86f); }
        alvo(sr, NULL, ptLmAjustes, 0, 0);
        bx += th + 10.0f;
      }
      {
        GfxRect pr = { bx, Y_TOPO, th, th };
        int fPr = !tocandoAberto && !menuAberto && zona == Z_TOPO && cursorTopo == N_ABAS + 2;
        gfx_cor(pr, 0.5f, 1.0f, 1.0f, 1.0f, fPr ? 0.96f : 0.08f);
        gfx_anel(pr, 0.5f, 1.0f, 1.0f, 1.0f, 1.0f, fPr ? 0.95f : 0.16f);
        { float kc = fPr ? 0.06f : 0.95f;
          gfx_icone((GfxRect){ pr.x + (pr.w - 22.0f) * 0.5f, pr.y + (pr.h - 22.0f) * 0.5f, 22.0f, 22.0f }, "aj_user", kc, kc, kc, fPr ? 1.0f : 0.88f); }
        if (ytconta_ligada())
          gfx_cor((GfxRect){ pr.x + pr.w - 13.0f, pr.y + pr.h - 13.0f, 11.0f, 11.0f }, 0.5f, 0.22f, 0.85f, 0.48f, 1.0f);
        alvo(pr, NULL, ptLmConta, 0, 0);
      } } }
  px += 6.0f;
  for (int i = 0; i <= N_ABAS; i++) {
    GfxRect r0 = { px, Y_TOPO + 6.0f, ws[i], th - 12.0f }, r;
    int sel = i < N_ABAS ? aba == i : (consulta[0] && aba == ABA_INICIO);
    float f = !tocandoAberto && !menuAberto ? pesoFoco(2000 + i) : 0.0f, ink, ix;
    r = escalado(r0, 1.0f + 0.06f * f, 0.0f);
    if (sel) gfx_cor(r, 0.5f, 0.957f, 0.969f, 0.984f, 1.0f);
    else if (f > 0.01f) gfx_cor(r, 0.5f, 1, 1, 1, 0.16f * f);
    if (f > 0.01f) gfx_anel_fora(r, 0.5f, 3.0f, 3.0f, 1, 1, 1, 0.95f * f);
    ink = sel ? 0.0f : 1.0f;
    ix = r.x + 22.0f;
    if (i == N_ABAS || icones) {
      gfx_icone((GfxRect){ ix, yc - 12.0f, 24.0f, 24.0f }, iconeAba(i),
                sel ? 0.027f : 0.867f, sel ? 0.063f : 0.898f, sel ? 0.102f : 0.933f, 1.0f);
      ix += 38.0f;
    }
    if ((i < N_ABAS && (!icones || r0.w > 80.0f)) || (i == N_ABAS && consulta[0] && r0.w > 80.0f))
      txt_desenhar_tom(ls[i], ix, yc - ls[i].h * 0.5f, sel ? 0.027f : 0.867f + 0.13f * ink * f,
                       sel ? 0.063f : 0.898f, sel ? 0.102f : 0.933f, sel ? 1.0f : 0.86f + 0.14f * f);
    if (!tocandoAberto && !menuAberto) alvo(r0, pfTopo, NULL, i, 0);
    px += ws[i] + 4.0f;
  }
}

// Botao do Tocando agora e da mini barra: disco/pilula translucido em
// repouso; no foco fica BRANCO com a tinta escura, cresce 12% e ganha sombra
// (o mockup). `ligado` pinta o icone no rosa.
static void botaoLm(GfxRect r0, const char *icone, const char *rot, float f, float fundoA, int ligado) {
  GfxRect r = escalado(r0, 1.0f + 0.12f * f, 0.0f);
  float ir = 1.0f + (0.165f - 1.0f) * f, ig = 1.0f + (0.059f - 1.0f) * f, ib = 1.0f + (0.208f - 1.0f) * f;
  float ic = rot ? 24.0f : r.h * 0.40f, x;
  if (f > 0.01f) gfx_rect((GfxRect){ r.x - 10, r.y + 8, r.w + 20, r.h + 20 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.40f * f);
  gfx_cor(r, 0.5f, 1, 1, 1, fundoA + (0.97f - fundoA) * f);
  if (ligado && f < 0.5f) { ir = LM_ROSA_R; ig = LM_ROSA_G; ib = LM_ROSA_B; }
  if (!rot) {
    gfx_icone((GfxRect){ r.x + (r.w - ic) * 0.5f, r.y + (r.h - ic) * 0.5f, ic, ic }, icone, ir, ig, ib, 1.0f);
    return;
  }
  { TxtLinha l = txt_linha_corta(TXT_G21B, rot, 255, 255, 255, 255, r.w - 72.0f);
    x = r.x + (r.w - (ic + 10.0f + (float)l.w)) * 0.5f;
    gfx_icone((GfxRect){ x, r.y + (r.h - ic) * 0.5f, ic, ic }, icone, ir, ig, ib, 1.0f);
    txt_desenhar_tom(l, x + ic + 10.0f, r.y + (r.h - l.h) * 0.5f, ir, ig, ib, 1.0f); }
}

static void barraProgresso(GfxRect r, double pos, double dur, float foco, float cr, float cg, float cb) {
  float f = dur > 0 ? (float)(pos / dur) : 0.0f;
  f = anim_clamp(f, 0.0f, 1.0f);
  gfx_cor(r, 0.5f, 1, 1, 1, 0.22f);
  if (f > 0.0f) gfx_cor((GfxRect){ r.x, r.y, r.w * f > r.h ? r.w * f : r.h, r.h }, 0.5f, cr, cg, cb, 1.0f);
  if (foco > 0.01f) {
    float d = (r.h + 14.0f) * foco;
    gfx_cor((GfxRect){ r.x + r.w * f - d * 0.5f, r.y + r.h * 0.5f - d * 0.5f, d, d }, 0.5f, 1, 1, 1, 1.0f);
  }
}

static const char *iconePlay(void) { return lmus_estado() == LM_TOCANDO ? "aj_pause" : "aj_play"; }

// A MINI BARRA de vidro: capa, titulo e artista com o equalizador, a dica do
// radio, anterior/tocar/proxima e a linha de progresso no rosa. Sobe de baixo
// quando a musica comeca (miniSobe). Estreita: so tocar e proxima.
static void desenharMini(void) {
  LtItem cur;
  GfxRect r;
  float x, yc, dir, p = miniSobe;
  char art[100], abre[120];
  TxtLinha tt, ta;
  double pos = lmus_pos(), dur = lmus_dur();
  int foco = zona == Z_MINI && !tocandoAberto && !menuAberto, registra = !tocandoAberto && !menuAberto && p > 0.9f;
  if (p < 0.01f || !lmus_atual(&cur)) return;
  r = (GfxRect){ retrato() ? 16.0f : x0(), NV_TELA_H - MINI_BASE - MINI_H, retrato() ? NV_TELA_W - 32.0f : larg(), MINI_H };
  r.y += (1.0f - revela_saida(p)) * (MINI_H + 60.0f);
  yc = r.y + r.h * 0.5f;
  gfx_opacidade_grupo = p;
  if (!gfx_efeitos_minimos())
    gfx_rect((GfxRect){ r.x - 20, r.y + 6, r.w + 40, r.h + 40 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.45f);
  ajustes_ui_ilha(r, 30.0f, 0);
  // Da direita: proxima, tocar (branco), anterior.
  dir = r.x + r.w - 20.0f;
  { float fn = foco ? pesoFoco(3003) : 0.0f, fp = foco ? pesoFoco(3002) : 0.0f, fa = foco ? pesoFoco(3001) : 0.0f;
    GfxRect bn = { dir - 56.0f, yc - 28.0f, 56.0f, 56.0f }, bp, ba;
    botaoLm(bn, "aj_skip-forward", NULL, fn, 0.10f, 0);
    if (registra) alvo(bn, pfMini, NULL, 3, 0);
    dir = bn.x - 14.0f;
    bp = (GfxRect){ dir - 64.0f, yc - 32.0f, 64.0f, 64.0f };
    // Tocar/pausar em repouso ja e o disco claro do mockup.
    { GfxRect rr = escalado(bp, 1.0f + 0.12f * fp, 0.0f);
      if (fp > 0.01f) gfx_anel_fora(rr, 0.5f, 3.0f, 3.0f, 1, 1, 1, 0.95f * fp);
      gfx_cor(rr, 0.5f, 0.957f, 0.969f, 0.984f, 1.0f);
      gfx_icone((GfxRect){ rr.x + rr.w * 0.31f, rr.y + rr.h * 0.31f, rr.w * 0.38f, rr.h * 0.38f }, iconePlay(), 0.027f, 0.063f, 0.102f, 1.0f); }
    if (registra) alvo(bp, pfMini, NULL, 2, 0);
    dir = bp.x - 14.0f;
    if (!estreito()) {
      ba = (GfxRect){ dir - 56.0f, yc - 28.0f, 56.0f, 56.0f };
      botaoLm(ba, "aj_skip-back", NULL, fa, 0.10f, 0);
      if (registra) alvo(ba, pfMini, NULL, 1, 0);
      dir = ba.x - 24.0f;
    } }
  // O bloco da musica (OK abre o Tocando agora).
  { GfxRect blk = { r.x + 10.0f, r.y + 10.0f, dir - r.x - 10.0f, r.h - 20.0f };
    float maxT, hint = 0.0f;
    if (foco && miniFoco == 0) ajustes_ui_foco_linha(blk, 20.0f);
    capa((GfxRect){ blk.x + 6.0f, blk.y + 6.0f, blk.h - 12.0f, blk.h - 12.0f }, &cur, foco && miniFoco == 0 ? 1.0f : 0.0f, 12.0f, 0.0f);
    x = blk.x + blk.h + 10.0f;
    // A dica do radio, a direita, com a reproducao automatica ligada (o Repetir
    // tudo nao a desliga mais) e lugar sobrando.
    if (ajustes_lm_radio_fim() && lmus_repeticao() != LM_REP_UMA && blk.w > 1100.0f) {
      TxtLinha th = txt_linha_corta(TXT_ILHA_SUB_L, i18n("O rádio continua depois da sua fila"), TX, blk.w * 0.36f);
      hint = (float)th.w + 24.0f;
      txt_desenhar_alpha(th, blk.x + blk.w - 12.0f - (float)th.w, yc - th.h * 0.5f, 0.55f);
    }
    maxT = blk.x + blk.w - hint - 16.0f - x - 44.0f;
    artista(cur.canal, art, sizeof art);
    tt = txt_linha_corta_cru(TXT_ILHA_NOME, cur.titulo, TX, maxT > 40.0f ? maxT : 40.0f);
    ta = txt_linha_corta_cru(TXT_ILHA_SUB_L, lmus_estado() == LM_RESOLVENDO ? lmus_texto_abrindo(abre, sizeof abre) : art, TX, maxT > 40.0f ? maxT : 40.0f);
    txt_desenhar(tt, x, yc - (float)(tt.h + ta.h + 2) * 0.5f);
    txt_desenhar_alpha(ta, x, yc - (float)(tt.h + ta.h + 2) * 0.5f + tt.h + 2.0f, 0.62f);
    { float ex = x + (float)(tt.w > ta.w ? tt.w : ta.w) + 18.0f;
      if (ex + 28.0f < blk.x + blk.w - hint) eqBarras(ex, yc + 14.0f, 28.0f, 5.0f, 4.0f, 4, LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, 1.0f); }
    if (registra) alvo(blk, pfMini, NULL, 0, 0); }
  // A linha de progresso, no pe da ilha.
  { GfxRect pr = { r.x + 28.0f, r.y + r.h - 7.0f, r.w - 56.0f, 3.5f };
    float f = dur > 0 ? anim_clamp((float)(pos / dur), 0.0f, 1.0f) : 0.0f;
    gfx_cor(pr, 0.5f, 1, 1, 1, 0.10f);
    if (f > 0.0f) gfx_cor((GfxRect){ pr.x, pr.y, fmaxf(pr.w * f, pr.h), pr.h }, 0.5f, LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, 1.0f); }
  gfx_opacidade_grupo = 1.0f;
}

static void desenharMenu(void) {
  float w = fminf(600.0f, NV_TELA_W - 48.0f), lh = fminf(64.0f, (NV_TELA_H - 132.0f) / (float)menuN), h = 108.0f + lh * (float)menuN;
  GfxRect r = { retrato() ? (NV_TELA_W - w) * 0.5f : NV_TELA_W - MARGEM_D - w, (NV_TELA_H - h) * 0.5f, w, h };
  char art[100];
  TxtLinha tt, tc;
  ponteiro_camada();
  alvo((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, NULL, paFecharMenu, 0, 0);
  ajustes_ui_veu();
  ajustes_ui_ilha(r, 28.0f, 1);
  artista(menuItem.canal, art, sizeof art);
  tt = txt_linha_corta_cru(TXT_ILHA_ITEM, menuItem.titulo, TX, w - 56.0f);
  tc = txt_linha_corta_cru(TXT_ILHA_HORA, art, TX, w - 56.0f);
  txt_desenhar(tt, r.x + 28.0f, r.y + 24.0f);
  txt_desenhar_alpha(tc, r.x + 28.0f, r.y + 28.0f + tt.h, 0.55f);
  ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);   // o miolo nao fecha
  for (int i = 0; i < menuN; i++) {
    GfxRect ln = { r.x + 12.0f, r.y + 92.0f + lh * (float)i, w - 24.0f, lh - 6.0f };
    float yc = ln.y + ln.h * 0.5f;
    TxtLinha t;
    if (i == menuFoco) ajustes_ui_foco_linha(ln, 18.0f);
    gfx_icone((GfxRect){ ln.x + 18.0f, yc - 12.0f, 24.0f, 24.0f }, iconeAcao(menuAcoes[i]), 0.953f, 0.949f, 0.937f, 0.85f);
    t = txt_linha_corta(TXT_ILHA_ITEM, rotuloAcao(menuAcoes[i]), TX, ln.w - 80.0f);
    txt_desenhar(t, ln.x + 60.0f, yc - t.h * 0.5f);
    ponteiro_alvo(ln.x, ln.y, ln.w, ln.h, pfMenu, NULL, i, 0);
  }
}

// A LETRA: direto sobre as bolhas (sem ilha), como o mockup. A linha atual
// clara e um pouco maior; as vizinhas a 45%, as longe a 22% e, no nivel
// cheio, com um borrao barato (o texto duas vezes, deslocado, a meia forca);
// perto das bordas as linhas somem (a mascara do mockup, sem passada extra).
// No nivel BAIXO so o alfa muda.
static void desenharLetra(GfxRect r, const LtItem *cur, float pa) {
  (void)cur;
  const LmLetra *l = lmletra_de(lmus_letra_id());
  TxtEstilo est = letraEstilo();
  float x = r.x + 8.0f, ly = r.y + 64.0f, util = letraUtil(&(NpLay){ .painel = r }), w = r.w - 40.0f, lead = letraLead();
  int atual, foco, focado = npZona == NP_LETRA && !menuAberto, niv = nivel(), escala = niv != NIV_BAIXO && !gfx_transformado();
  gfx_opacidade_grupo = pa;
  ajustes_ui_kicker(l && l->sincronizada ? i18n("Letra · sincronizada") : i18n("Letra da música"), x, r.y + 16.0f, 1.5f);
  txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_HORA_L, i18n("Letra: LRCLIB"), TX, w), x, r.y + r.h - 26.0f, 0.38f);
  if (!l || letraMedida != l) {
    int e = lmletra_estado(lmus_letra_id());
    char m[300];
    if (e == LML_SEM) snprintf(m, sizeof m, "%s", i18n("Letra não encontrada"));
    else if (e == LML_ERRO) snprintf(m, sizeof m, i18n("Não deu para carregar: %s"), "LRCLIB");
    else snprintf(m, sizeof m, "%s", i18n("Buscando letra…"));
    txt_bloco_corta(TXT_ILHA_SUB_L, m, 243, 242, 239, x, ly + util * 0.35f, w, 32.0f, 0.62f, 3);
    if (focado) ajustes_ui_foco_linha((GfxRect){ r.x - 6.0f, ly + util * 0.35f - 12.0f, r.w, 60.0f }, 18.0f);
    gfx_opacidade_grupo = 1.0f;
    return;
  }
  atual = letraLinhaAtual(l);
  foco = !focado ? -1 : l->sincronizada ? (letraCursor >= 0 ? letraCursor : atual) : letraTopo;
  gfx_recorte(r.x - 20.0f, ly - 4.0f, r.w + 40.0f, util + 8.0f);
  lttexto_faixa(-1e9f, 1e9f);
  for (int i = 0; i < letraN; i++) {
    const char *t = l->texto + l->linhas[i].off;
    float y = ly + letraY[i] - letraRol, h = letraY[i + 1] - letraY[i] - LETRA_GAP, a, d, e, borda, cy = y + h * 0.5f;
    if (y + h < ly - 4.0f) continue;
    if (y > ly + util) break;
    if (l->sincronizada) {
      float pos = letraCursor >= 0 && focado ? (float)letraCursor : letraPos;
      d = fabsf((float)i - pos);
      a = d < 1.0f ? 1.0f - 0.55f * d : d < 2.0f ? 0.45f - 0.23f * (d - 1.0f) : 0.22f;
      e = d < 1.0f ? 1.0f - d : 0.0f;
    } else { d = 0.0f; a = 0.86f; e = 0.0f; }
    // A mascara das bordas: some nos 110 px de cima e nos 130 de baixo.
    borda = fminf(anim_clamp((cy - ly) / 110.0f, 0.0f, 1.0f), anim_clamp((ly + util - cy) / 130.0f, 0.0f, 1.0f));
    a *= 0.15f + 0.85f * borda;
    if (i == foco && focado)
      ajustes_ui_foco_linha((GfxRect){ r.x - 6.0f, y - LETRA_GAP * 0.5f, r.w, h + LETRA_GAP }, 18.0f);
    if (l->sincronizada && !menuAberto && !gfx_transformado())
      ponteiro_alvo_faixa(r.x, y - LETRA_GAP * 0.5f, r.w, h + LETRA_GAP, ly, ly + util, pfNp, NULL, NP_LETRA, i);
    if (!t[0]) continue;
    if (escala && l->sincronizada) gfx_transformar(x, cy, 0.94f + 0.10f * e, 0.0f, 0.0f);
    if (niv == NIV_CHEIO && d > 1.5f) {
      lttexto(est, t, 255, 255, 255, x - 1.5f, y - 0.8f, w, lead, a * 0.55f, 3);
      lttexto(est, t, 255, 255, 255, x + 1.5f, y + 0.8f, w, lead, a * 0.55f, 3);
    } else lttexto(est, t, 255, 255, 255, x, y, w, lead, a, 3);
    if (escala && l->sincronizada) gfx_sem_transformar();
  }
  gfx_sem_recorte();
  gfx_opacidade_grupo = 1.0f;
}

// A FILA ("A seguir"): a ilha de vidro da tela, com as linhas de musica.
static void desenharFila(GfxRect r, float pa) {
  float ly = r.y + 76.0f, lh = 84.0f, util = r.y + r.h - 20.0f - ly, alvoR;
  int vis = (int)(util / lh);
  gfx_opacidade_grupo = pa;
  ajustes_ui_ilha(r, 32.0f, 0);
  ajustes_ui_kicker(i18n("A seguir"), r.x + 32.0f, r.y + 32.0f, 1.0f);
  if (!nSeguir) {
    txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_SUB_L, lmus_radio_carregando() ? i18n("Carregando…") : i18n("Iniciar rádio"),
                                       TX, r.w - 64.0f), r.x + 32.0f, ly + 8.0f, 0.5f);
    if (ajustes_lm_radio_fim() && lmus_repeticao() != LM_REP_UMA)
      txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_SUB_L, i18n("O rádio continua depois da sua fila"), TX, r.w - 64.0f),
                         r.x + 32.0f, ly + 48.0f, 0.42f);
  }
  if (!filaLivre) {
    alvoR = npZona == NP_FILA && npIdx >= vis - 1 ? (float)(npIdx - vis + 2) * lh : 0.0f;
    npRolFila += (alvoR - npRolFila) * 0.25f;
  }
  gfx_recorte(r.x, ly - 4.0f, r.w, util + 8.0f);
  for (int i = 0; i < nSeguir; i++) {
    GfxRect ln = { r.x + 14.0f, ly + (float)i * lh - npRolFila, r.w - 28.0f, lh - 6.0f };
    int foco = npZona == NP_FILA && npIdx == i && !menuAberto;
    if (ln.y + ln.h < ly - 4.0f) continue;
    if (ln.y > r.y + r.h) break;
    linhaMusica(ln, &aSeguir[i], 0, foco, foco ? fAnim : 0.0f);
    if (!menuAberto) ponteiro_alvo_faixa(ln.x, ln.y, ln.w, ln.h, ly - 4.0f, ly + util, pfNp, NULL, NP_FILA, i);
  }
  gfx_sem_recorte();
  gfx_opacidade_grupo = 1.0f;
}

static const char *rotuloAcaoNp(int i, const LtItem *cur) {
  switch (i) {
    case 0: return i18n("Aleatório");
    case 1:
      return lmus_repeticao() == LM_REP_TUDO ? i18n("Repetir tudo")
           : lmus_repeticao() == LM_REP_UMA ? i18n("Repetir uma") : i18n("Repetir desligado");
    case 2: return lmus_salva(cur->id) ? i18n("Tirar das salvas") : i18n("Salvar na biblioteca");
    case 4: return i18n("Caminho do áudio");
    default: return lmus_radio_carregando() ? i18n("Carregando…") : i18n("Iniciar rádio");
  }
}

// TOCANDO AGORA (ver npLayout para os tres arranjos).
static void desenharTocando(void) {
  LtItem cur;
  NpLay L;
  char art[100], abre[120], tp[24], td[24];
  double pos = lmus_pos(), dur = lmus_dur();
  int niv = nivel(), registra = !menuAberto, comPainel;
  float pc, pt, pk, pp;
  TxtLinha tt, ta;
  if (!lmus_atual(&cur)) return;
  npLayout(&L);
  comPainel = L.sobreCapa ? (letraAberta || filaAberta) : 1;
  // A entrada: a capa vem com zoom (0,9 s), o texto e os controles sobem
  // depois; no nivel BAIXO, so um esvanecimento curto.
  pc = niv == NIV_BAIXO ? entra(npDesde, 0.0f, 250.0f) : entra(npDesde, 0.0f, 900.0f);
  pt = niv == NIV_BAIXO ? pc : entra(npDesde, 400.0f, 600.0f);
  pk = niv == NIV_BAIXO ? pc : entra(npDesde, 480.0f, 600.0f);
  pp = niv == NIV_BAIXO ? pc : entra(npDesde, 300.0f, 700.0f);
  // Fechar (so no toque: o VOLTAR do sistema tambem fecha).
  if (toque() && registra) {
    GfxRect b = { ilha_limite_dir(16.0f, 96.0f, 16.0f, NV_TELA_W - margemD()) - 64.0f, 24.0f, 64.0f, 64.0f };
    gfx_cor(b, 0.5f, 1, 1, 1, 0.12f);
    gfx_icone((GfxRect){ b.x + 18.0f, b.y + 18.0f, 28.0f, 28.0f }, "aj_chevrons-down", 1, 1, 1, 0.9f);
    alvo(b, NULL, paFecharNp, 0, 0);
  }
  // A capa (ou, sem coluna propria, a letra/fila no lugar dela).
  if (!(L.sobreCapa && comPainel)) {
    float resp = 1.0f + 0.025f * respAmp * lmanim_respira(agoraDes * 0.001);
    float esc = niv == NIV_BAIXO ? 1.0f : (0.6f + 0.4f * pc) * resp;
    GfxRect r = escalado(L.capa, esc, niv == NIV_BAIXO ? 0.0f : 180.0f * (1.0f - pc));
    gfx_opacidade_grupo = pc;
    if (!gfx_efeitos_minimos())
      gfx_rect((GfxRect){ r.x - 30, r.y + 30, r.w + 60, r.h + 70 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.50f);
    capaAnda = 1; capa(r, &cur, 1.0f, 26.0f * esc, 0.0f); capaAnda = 0;
    gfx_opacidade_grupo = 1.0f;
  }
  if (comPainel) {
    if (letraAberta) desenharLetra(L.painel, &cur, pp);
    else desenharFila(L.painel, pp);
  }
  // Titulo, artista e o equalizador.
  { float y = L.yTit + 27.0f * (1.0f - pt);
    gfx_opacidade_grupo = pt;
    tt = txt_linha_corta_cru(TXT_LOG_T34, cur.titulo, TX, L.iw - 64.0f);
    txt_desenhar(tt, L.ix, y);
    artista(cur.canal, art, sizeof art);
    ta = txt_linha_corta_cru(TXT_V2_26, lmus_estado() == LM_RESOLVENDO ? lmus_texto_abrindo(abre, sizeof abre) : art, TX, L.iw - 64.0f);
    txt_desenhar_alpha(ta, L.ix, y + (float)tt.h + 6.0f, 0.75f);
    eqBarras(L.ix + L.iw - 34.0f, y + (float)tt.h * 0.5f + 16.0f, 33.0f, 6.0f, 4.5f, 3, 1, 1, 1, 0.95f);
    gfx_opacidade_grupo = 1.0f; }
  // Progresso (CIMA nele: ESQUERDA/DIREITA andam 10 s; dedo: tocar/arrastar procura).
  { float f = registra ? pesoFoco(1000 + NP_PROG * 100) : 0.0f, dy = 27.0f * (1.0f - pt);
    GfxRect pr = L.prog;
    TxtLinha l1, l2;
    char resto[28];
    gfx_opacidade_grupo = pt;
    pr.y += dy - 2.0f * f; pr.h += 4.0f * f;
    barraProgresso(pr, pos, dur, f, 1, 1, 1);
    tempoTxt(pos, tp, sizeof tp); tempoTxt(dur > pos ? dur - pos : 0.0, td, sizeof td);
    snprintf(resto, sizeof resto, "-%s", td);
    l1 = txt_linha(TXT_ILHA_HORA_L, tp, TX); l2 = txt_linha(TXT_ILHA_HORA_L, resto, TX);
    txt_desenhar_alpha(l1, L.prog.x, L.prog.y + dy + 20.0f, 0.72f);
    txt_desenhar_alpha(l2, L.prog.x + L.prog.w - (float)l2.w, L.prog.y + dy + 20.0f, 0.72f);
    gfx_opacidade_grupo = 1.0f;
    progRect = L.prog;
    if (registra) {
      alvo((GfxRect){ L.prog.x, L.prog.y - 22.0f, L.prog.w, 50.0f }, pfNp, paProg, NP_PROG, 0);
      ponteiro_alvo_arrastavel();
    } }
  // Fileira 1: Letra, anterior, tocar/pausar, proxima, Fila (o mockup).
  { float rb = 78.0f, pb = 96.0f, ph = 60.0f, dy = 27.0f * (1.0f - pk), c = L.c1 + dy, gap, x;
    const char *rl = i18n("Letras"), *rq = i18n("Fila");
    float wl = (float)txt_largura(TXT_G21B, rl) + 24.0f + 10.0f + 44.0f, wq = (float)txt_largura(TXT_G21B, rq) + 24.0f + 10.0f + 44.0f;
    int soIcone;
    gap = (L.iw - (wl + wq + 2.0f * rb + pb)) / 4.0f;
    soIcone = gap < 14.0f;
    if (soIcone) { wl = wq = ph + 6.0f; gap = fmaxf(8.0f, (L.iw - (wl + wq + 2.0f * rb + pb)) / 4.0f); }
    gap = fminf(gap, 40.0f);
    x = L.ix;
    gfx_opacidade_grupo = pk;
    { const char *ic[5] = { "aj_quote", "aj_skip-back", iconePlay(), "aj_skip-forward", "aj_list-music" };
      float ws[5] = { wl, rb, pb, rb, wq }, hs[5] = { ph, rb, pb, rb, ph };
      for (int i = 0; i < 5; i++) {
        GfxRect b = { x, c - hs[i] * 0.5f, ws[i], hs[i] };
        float f = registra ? pesoFoco(1000 + NP_TRANSP * 100 + i) : 0.0f;
        int ativo = (i == 0 && letraAberta) || (i == 4 && (L.sobreCapa ? filaAberta : !letraAberta));
        if (i == 0 || i == 4) botaoLm(b, ic[i], soIcone ? NULL : (i == 0 ? rl : rq), f, ativo ? 0.28f : 0.12f, 0);
        else botaoLm(b, ic[i], NULL, f, i == 2 ? 0.18f : 0.12f, 0);
        if (registra) alvo(b, pfNp, NULL, NP_TRANSP, i);
        x += ws[i] + gap;
      } }
    gfx_opacidade_grupo = 1.0f; }
  // Fileira 2: aleatorio, repetir, salvar, radio; o nome do que esta em foco ao lado.
  { float d = 60.0f, gap = 18.0f, dy = 27.0f * (1.0f - pk), c = L.c2 + dy, x = L.ix;
    int salva = lmus_salva(cur.id);
    const char *ic[5] = { "aj_shuffle", lmus_repeticao() == LM_REP_UMA ? "aj_repeat-1" : "aj_repeat", "aj_heart",
                          lmus_radio_carregando() ? "aj_loader" : "aj_radio", "aj_activity" };
    int lig[5] = { lmus_aleatorio(), lmus_repeticao() != LM_REP_NAO, salva, 0, 0 };
    gfx_opacidade_grupo = pk;
    for (int i = 0; i < NP_AC_N; i++) {
      GfxRect b = { x, c - d * 0.5f, d, d };
      float f = registra ? pesoFoco(1000 + NP_ACOES * 100 + i) : 0.0f;
      botaoLm(b, ic[i], NULL, f, 0.10f, lig[i]);
      if (lig[i] && f < 0.5f)   // o ponto de "ligado" embaixo, como nos apps de musica
        gfx_cor((GfxRect){ b.x + d * 0.5f - 3.0f, b.y + d + 7.0f, 6.0f, 6.0f }, 0.5f, LM_ROSA_R, LM_ROSA_G, LM_ROSA_B, 1.0f);
      if (registra) alvo(b, pfNp, NULL, NP_ACOES, i);
      x += d + gap;
    }
    if (npZona == NP_ACOES && !menuAberto && npIdx < NP_AC_N) {
      TxtLinha l = txt_linha_corta(TXT_ILHA_SUB_L, rotuloAcaoNp(npIdx, &cur), TX, L.ix + L.iw - x - 8.0f);
      if (L.ix + L.iw - x > 80.0f) txt_desenhar_alpha(l, x + 6.0f, c - l.h * 0.5f, 0.72f);
    }
    gfx_opacidade_grupo = 1.0f; }
}

static void lmDesenharContaModal(void) {
  int lig = ytconta_ligada();
  char ytNome[150] = "", sub[220];
  const ContaPerfil *pf = perfis_item_ativo();
  const char *pNome = (pf && pf->nome[0]) ? pf->nome : i18n("Perfil local");
  float mw = fminf(NV_TELA_W - 64.0f, retrato() ? 640.0f : 600.0f);
  float mh = 360.0f, mx = (NV_TELA_W - mw) * 0.5f, my = (NV_TELA_H - mh) * 0.5f;
  const char *ops[3];
  if (lig) {
    ytconta_nome(ytNome, sizeof ytNome);
    snprintf(sub, sizeof sub, i18n("Sincronizado: %s · playlists, curtidas e gostos do YouTube"), ytNome[0] ? ytNome : "YouTube");
    ops[0] = i18n("Sincronizar agora");
    ops[1] = i18n("Gerenciar conta do YouTube");
  } else {
    snprintf(sub, sizeof sub, i18n("Sem conta do YouTube · usando dados locais de %s"), pNome);
    ops[0] = i18n("Conectar conta do YouTube");
    ops[1] = i18n("Ajustes da LegacyMusic");
  }
  ops[2] = i18n("Fechar");
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0.02f, 0.02f, 0.04f, 0.72f);
  alvo((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, NULL, ptLmContaFechar, 0, 0);
  gfx_vidro_ou_solido((GfxRect){ mx, my, mw, mh }, 26.0f / mh, GFX_VIDRO_DENS, 1.0f, 0.09f, 0.08f, 0.13f, 0.97f);
  gfx_anel((GfxRect){ mx, my, mw, mh }, 26.0f / mh, 1.5f, 1, 1, 1, 0.16f);
  { TxtLinha t = txt_linha_corta(TXT_AJ_TIT28, i18n("Perfil e YouTube"), TX, mw - 56.0f);
    TxtLinha s = txt_linha_corta(TXT_ILHA_SUB_L, sub, 195, 200, 212, 255, mw - 56.0f);
    txt_desenhar(t, mx + 28.0f, my + 24.0f);
    txt_desenhar(s, mx + 28.0f, my + 24.0f + t.h + 8.0f); }
  for (int i = 0; i < 3; i++) {
    GfxRect r = { mx + 24.0f, my + 122.0f + i * 72.0f, mw - 48.0f, 60.0f };
    int f = contaFoco == i;
    if (f) gfx_cor(r, 16.0f / r.h, 0.96f, 0.97f, 0.98f, 1.0f);
    else gfx_cor(r, 16.0f / r.h, 1, 1, 1, 0.08f);
    { TxtLinha l = f ? txt_linha_corta(TXT_G21B, ops[i], 18, 18, 22, 255, r.w - 36.0f)
                     : txt_linha_corta(TXT_G21B, ops[i], TX, r.w - 36.0f);
      txt_desenhar(l, r.x + 18.0f, r.y + (r.h - l.h) * 0.5f); }
    alvo(r, NULL, ptLmContaItem, i, 0);
  }
}

void lmusicaui_desenhar(Uint32 agora) {
  float escAnt;
  agoraDes = agora;
  if (lmcaminho_aberto()) { lmcaminho_desenhar(agora); return; }   // it covers the screen
  // O fundo, em tela cheia real (antes da escala da tela).
  if (!fundoMusica(tocandoAberto)) {
    if (tocandoAberto) gfx_cor((GfxRect){ 0, 0, NV_LAYOUT_REAL_W, NV_LAYOUT_REAL_H }, 0,
                               corAtual[1].r * 0.20f + 0.02f, corAtual[1].g * 0.20f + 0.01f, corAtual[1].b * 0.20f + 0.03f, 1.0f);
    else ajustes_ui_fundo();
  }
  escAnt = gfx_escala();
  gfx_escala_sair(lmEsc());
  if (!menuAberto && !teclado_aberto()) ponteiro_rolagem(rolar);
  if (tocandoAberto) {
    desenharTocando();
  } else {
    desenharTopo();
    if (!legacytube_disponivel())
      txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_SUB_L, i18n("Disponível no Android por enquanto."), TX, larg()),
                         x0(), yCont(), 0.6f);
    else desenharSecoes();
    desenharMini();
  }
  if (menuAberto) desenharMenu();
  if (contaModal) lmDesenharContaModal();
  gfx_escala_sair(escAnt);
  if (teclado_aberto()) teclado_desenhar(agora);
  if (eqtela_aberta()) eqtela_desenhar(agora);
}
