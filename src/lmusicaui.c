// Ver lmusicaui.h.
//
// DESENHO: o idioma visual do app, nao o do mockup. O mockup (MusicHome /
// MusicPlayer, aprovados em 12/12) deu o ARRANJO e o CONTEUDO; as pecas sao
// as do app:
//   - fundo: o Frost dos Ajustes (ajustes_ui_fundo), luz assada, uma passada;
//     no Tocando agora, a luz das cores da capa (mus_cores, a mesma da pagina
//     da trilha sonora), tambem uma passada so;
//   - abas: o trilho do topo A27 (chapado, gfx_vidro_chip) com pilulas de 48; a
//     selecionada clara, a em foco cheia no acento (layout.h: FOCO = pilula
//     no acento, texto na tinta);
//   - capa com foco: o GFX_CARD do cartaz da home (clareia + especular) e o
//     anel no acento por fora (ajustes_borda_foco) ou o contorno do vidro;
//   - linhas de musica: a linha dos Ajustes (ajustes_ui_foco_linha);
//   - botoes de acao: ajustes_ui_botao; ilhas (mini barra, A seguir, menu):
//     ajustes_ui_ilha;
//   - LETRA (lmletra.h, do LRCLIB): o botao "Letra da musica" troca o painel
//     A seguir pelo da letra, na mesma ilha (continua uma so). Sincronizada:
//     a linha atual acesa com a marca no acento, a rolagem segue a musica;
//     CIMA/BAIXO escolhem uma linha e OK pula para ela. Simples: CIMA/BAIXO rolam.
//
// DESEMPENHO (caixa de 1 GB, Mali-450): no maximo UMA ilha de vidro por tela
// (a mini barra ou o painel A seguir; o menu so quando aberto), nenhum vidro
// nos cartoes, capas pedidas no tamanho do desenho (tex_obter_larg: 64 px na
// linha, 232 no cartao), so o que esta na area e desenhado, listas de no
// maximo 40.
//
// CONTA DO YOUTUBE (ytconta.h, a Conta Google dos Ajustes): a Biblioteca
// ganha "Musicas curtidas" (os curtidos da categoria Musica) e "Suas
// playlists" (OK carrega a playlist e ela vira a fila). Sem a conta, a secao
// das playlists so diz onde entrar.
//
// TECLAS: como o resto do app. CIMA/BAIXO entre o topo, as secoes e a mini
// barra; ESQUERDA na borda abre a barra lateral; OK toca (a fila e a secao a
// partir da escolhida); SEGURAR OK ou MENU abre as opcoes da musica; VOLTAR
// sai da busca, fecha o Tocando agora (a musica continua) ou sai da tela.
// Play/Pause, Proxima e Anterior do controle valem em qualquer lugar daqui.
#include "lmusicaui.h"
#include "lmusica.h"
#include "lmletra.h"
#include "legacytube.h"
#include "legadrive.h"
#include "ilha.h"
#include "ytconta.h"
#include "ltbib.h"
#include "ajustes.h"
#include "anim.h"
#include "ctxlista.h"
#include "gfx.h"
#include "idioma.h"
#include "layout.h"
#include "musica.h"
#include "tex_cache.h"
#include "teclado.h"
#include "teclavoltar.h"
#include "text.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define TX 243, 242, 239, 255
#define Y_TOPO      34.0f     // a linha do topo: 60 de altura (NV_CHROME_*)
#define TOPO_H      60.0f
#define Y_CONT     128.0f
#define MARGEM_D    48.0f
#define MINI_H     104.0f
#define H_TIT       58.0f     // titulo da secao + respiro ate o conteudo
#define SEC_GAP     34.0f
#define LIN_H       84.0f     // linha de musica (capa 64)
#define LIN_GAP     10.0f
#define COL_GAP     24.0f
#define RANK_H      92.0f
#define CARD_W     232.0f
#define CARD_GAP    28.0f
#define CARD_TXT    72.0f
#define TILE_H     112.0f
#define TILE_GAP    20.0f
#define MAX_SEC      5
#define N_HUMORES    8

enum { ABA_INICIO, ABA_ALTA, ABA_HUMORES, ABA_BIB, N_ABAS };
enum { S_LINHAS, S_RANK, S_CARTOES, S_HUMORES };
enum { Z_TOPO, Z_CONT, Z_MINI };
enum { NP_PROG, NP_TRANSP, NP_ACOES, NP_FILA, NP_LETRA };
enum { AC_TOCAR, AC_A_SEGUIR, AC_RADIO, AC_SALVAR, AC_TIRAR_HIST, AC_N };

typedef struct {
  int tipo, n, carregando, f, mix;   // mix = cartao inicia o radio da musica
  int lista;                         // cartoes de playlist da conta (listaRefs); OK toca a playlist
  char titulo[96], sub[200], vazio[200];
  LtItem itens[LT_MAX_ITENS];
  float rolX;
} Secao;

static Secao secs[MAX_SEC];
static int nSecs, fSec;
static int aba, zona, cursorTopo, sair, pediuRelogio, digitando, focoInicial;
static int miniFoco, tocandoAberto, npZona, npIdx, humor = -1;
static char consulta[200];
static Uint32 proximaCopia, kioskQuando, focoDesde;
static float rolY, fAnim, npEntra;
static CtxHold hold;
static int menuAberto, menuFoco, menuN, menuAcoes[AC_N];
static LtItem menuItem;
static LtItem aSeguir[LM_FILA_MAX];
static int nSeguir;
// As playlists da conta na Biblioteca (a secao com `lista`) e a que espera a
// rede para tocar.
static char listaRefs[LT_MAX_ITENS][48], listaTocar[48];
static float npRolFila;
// A luz da capa no Tocando agora.
static GLuint ambiente;
static char ambienteDe[24];
// LETRA (lmletra.h): o painel que toma o lugar do "A seguir" no Tocando agora.
// Sincronizada: a linha atual acesa, a rolagem segue a musica; CIMA/BAIXO
// escolhem outra linha (OK pula para ela) e, parado 5 s, volta a seguir.
// Simples: CIMA/BAIXO rolam. As alturas sao medidas uma vez por letra.
#define LETRA_EST TXT_V2_26
#define LETRA_LEAD 36.0f
#define LETRA_GAP 14.0f
#define LETRA_W (540.0f - 64.0f)   // o painel do "A seguir" (540) menos as margens
static int letraAberta, letraCursor = -1, letraTopo, letraN, acoesQuebra;
static float letraRol, letraY[LML_MAX_LINHAS + 1];
static Uint32 letraMexeu;
static char letraDe[24];
static const LmLetra *letraMedida;

static const struct { const char *nome, *icone, *busca; } HUMORES[N_HUMORES] = {
  { "Relaxar", "aj_leaf", "chill music" },
  { "Treino", "aj_flame", "workout music" },
  { "Foco", "aj_target", "focus music" },
  { "Festa", "aj_party-popper", "party hits" },
  { "Romance", "aj_heart", "love songs" },
  { "Dormir", "aj_moon", "sleep music" },
  { "Anos 2000", "aj_disc-3", "2000s hits" },
  { "Feliz", "aj_sun-dim", "feel good songs" },
};

static const char *nomeAba(int a) {
  switch (a) {
    case ABA_INICIO: return i18n("Início");
    case ABA_ALTA: return i18n("Em alta");
    case ABA_HUMORES: return i18n("Humores");
    default: return i18n("Biblioteca");
  }
}

// --- medidas ----------------------------------------------------------------------
static float x0(void) { return 48.0f + ajustes_rail_largura_fixa(); }
static float larg(void) { return NV_TELA_W - MARGEM_D - x0(); }
static float baseConteudo(void) {
  return lmus_tem() ? NV_TELA_H - 32.0f - MINI_H - 16.0f : NV_TELA_H - 32.0f;
}
static int colunas(int tipo) {
  float w = larg();
  if (tipo == S_LINHAS) return w >= 1400.0f ? 3 : 2;
  if (tipo == S_RANK) return 2;
  if (tipo == S_HUMORES) return 4;
  return 1;
}
static float colW(int tipo) { int c = colunas(tipo); return (larg() - COL_GAP * (float)(c - 1)) / (float)c; }
static float linhaH(int tipo) { return tipo == S_RANK ? RANK_H : LIN_H; }

static float corpoH(const Secao *s) {
  int n = s->n, c, lin;
  if (s->tipo == S_CARTOES) return CARD_W + CARD_TXT;
  if (!n) return s->carregando ? (LIN_H * 2 + LIN_GAP) : (s->vazio[0] ? 40.0f : 0.0f);
  c = colunas(s->tipo); lin = (n + c - 1) / c;
  if (s->tipo == S_HUMORES) return (float)lin * TILE_H + (float)(lin - 1) * TILE_GAP;
  return (float)lin * linhaH(s->tipo) + (float)(lin - 1) * LIN_GAP;
}
static float secaoH(const Secao *s) { return H_TIT + corpoH(s) + SEC_GAP; }
static float secaoY(int i) { float y = 0; for (int k = 0; k < i; k++) y += secaoH(&secs[k]); return y; }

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
  memset(s->sub, 0, sizeof s->sub); s->vazio[0] = 0;
  s->tipo = tipo; s->n = 0; s->carregando = 0; s->mix = 0; s->lista = 0;
  if (strcmp(s->titulo, titulo)) { s->f = 0; s->rolX = 0.0f; snprintf(s->titulo, sizeof s->titulo, "%s", titulo); }
}
static void secaoFim(Secao *s) { if (s->f >= s->n) s->f = s->n ? s->n - 1 : 0; }

static void doSlot(Secao *s, int slot, int de, int max) {
  static LtItem tmp[LT_MAX_ITENS];
  int n = legacytube_itens_slot(slot, tmp, LT_MAX_ITENS), est = legacytube_estado_slot(slot);
  for (int i = de; i < n && s->n < max; i++) s->itens[s->n++] = tmp[i];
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
    snprintf(s->vazio, sizeof s->vazio, "%s",
             legadrive_so_drive() ? i18n("Permita o YouTube na Conta Google, em Ajustes, para ver suas playlists")
                                  : i18n("Entre com sua conta Google em Ajustes para ver suas playlists"));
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

static void montar(void) {
  LtBib *b = legacytube_bib();
  int k = 0;
  if (aba == ABA_INICIO && consulta[0]) {
    char t[260];
    snprintf(t, sizeof t, i18n("Resultados para “%s”"), consulta);
    secaoInicio(&secs[k], S_LINHAS, t);
    doSlot(&secs[k], LT_SLOT_INICIO, 0, LT_MAX_ITENS); secaoFim(&secs[k]); k++;
  } else if (aba == ABA_INICIO) {
    const LtbEntrada *u = ultimaTocada();
    int doRadio = 0;
    secaoInicio(&secs[k], S_LINHAS, i18n("Seleção rápida"));
    if (u && lmus_lista_estado(LM_L_PICKS) != LT_ERRO && !strcmp(lmus_lista_arg(LM_L_PICKS), u->it.id)) {
      static LtItem tmp[LT_MAX_ITENS];
      int n = lmus_lista_itens(LM_L_PICKS, tmp, LT_MAX_ITENS);
      for (int i = 0; i < n && secs[k].n < 12; i++) if (strcmp(tmp[i].id, u->it.id)) secs[k].itens[secs[k].n++] = tmp[i];
      secs[k].carregando = !secs[k].n && lmus_lista_estado(LM_L_PICKS) == LT_CARREGANDO;
      if (secs[k].n || secs[k].carregando) {
        doRadio = 1;
        snprintf(secs[k].sub, sizeof secs[k].sub, i18n("Com base em “%s”"), u->it.titulo);
      }
    }
    if (!doRadio) {
      doSlot(&secs[k], LT_SLOT_KMUSICA, 0, 12);
      snprintf(secs[k].sub, sizeof secs[k].sub, "%s", i18n("Música em alta"));
    }
    secaoFim(&secs[k]); k++;
    // Mixes: uma por artista do historico; OK toca o radio daquela musica.
    { Secao *s = &secs[k];
      secaoInicio(s, S_CARTOES, i18n("Mixes para você"));
      s->mix = 1;
      for (int i = 0; i < b->nHist && s->n < 10; i++) {
        int rep = 0;
        if (b->hist[i].modo != LT_MUSICA) continue;
        for (int j = 0; j < s->n; j++) rep |= !strcmp(s->itens[j].canal, b->hist[i].it.canal);
        if (!rep) s->itens[s->n++] = b->hist[i].it;
      }
      secaoFim(s);
      if (s->n) k++; }
    // Em alta: o resto da parada (ou ela inteira, se a Selecao veio do radio).
    secaoInicio(&secs[k], S_CARTOES, i18n("Música em alta"));
    doSlot(&secs[k], LT_SLOT_KMUSICA, doRadio ? 0 : 12, 24);
    secaoFim(&secs[k]);
    if (secs[k].n || secs[k].carregando) k++;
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
}

static void irAba(int a) {
  if (a == aba) return;
  aba = a; fSec = 0; rolY = 0.0f; proximaCopia = 0;
  if (a == ABA_BIB) ytconta_garantir(0);
  if (a == ABA_ALTA || a == ABA_INICIO) garantirKiosk(SDL_GetTicks(), 0);
  if (a == ABA_INICIO) pedirPicks();
}

void lmusicaui_abrir(void) {
  sair = pediuRelogio = digitando = 0;
  aba = ABA_INICIO; zona = Z_TOPO; cursorTopo = 0; fSec = 0; rolY = 0.0f;
  consulta[0] = 0; proximaCopia = 0; menuAberto = 0; tocandoAberto = 0; humor = -1;
  for (int i = 0; i < MAX_SEC; i++) { secs[i].f = 0; secs[i].rolX = 0.0f; secs[i].titulo[0] = 0; }
  ctxhold_cancelar(&hold);
  focoInicial = 1;
  listaTocar[0] = 0;
  garantirKiosk(SDL_GetTicks(), 0);
  pedirPicks();
  ytconta_garantir(0);   // a conta do YouTube (se ligada): no maximo a cada 30 min
}
int lmusicaui_quer_sair(void) { int s = sair; sair = 0; return s; }   // como a Agenda: lido, consumido
int lmusicaui_pediu_relogio(void) { int v = pediuRelogio; pediuRelogio = 0; return v; }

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
  return temMusica(s) && s->f < s->n ? &s->itens[s->f] : NULL;
}

static void focoMudou(void) { fAnim = 0.0f; focoDesde = SDL_GetTicks(); }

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
  if (s->lista) {
    // A playlist da conta: pede os itens; quando chegam, viram a fila (atualizar).
    if (s->f < s->n && listaRefs[s->f][0]) {
      snprintf(listaTocar, sizeof listaTocar, "%s", listaRefs[s->f]);
      ytconta_abrir_lista(listaTocar);
    }
    return;
  }
  if (s->mix) lmus_radio(&s->itens[s->f]);
  else lmus_tocar_lista(s->itens, s->n, s->f);
}

static void abrirTocando(void) {
  if (!lmus_tem()) return;
  tocandoAberto = 1; npZona = NP_TRANSP; npIdx = 2; npEntra = 0.0f; npRolFila = 0.0f;
  menuAberto = 0;
  focoMudou();
}

// --- menu da musica ------------------------------------------------------------------
static int abrirMenu(const LtItem *it) {
  if (!it) return 0;
  menuItem = *it; menuN = 0;
  menuAcoes[menuN++] = AC_TOCAR;
  if (lmus_tem()) menuAcoes[menuN++] = AC_A_SEGUIR;
  menuAcoes[menuN++] = AC_RADIO;
  menuAcoes[menuN++] = AC_SALVAR;
  if (ltbib_hist_achar(legacytube_bib(), it->id)) menuAcoes[menuN++] = AC_TIRAR_HIST;
  menuFoco = 0; menuAberto = 1;
  return 1;
}
static const char *rotuloAcao(int ac) {
  switch (ac) {
    case AC_TOCAR: return i18n("Tocar");
    case AC_A_SEGUIR: return i18n("Tocar a seguir");
    case AC_RADIO: return i18n("Iniciar rádio");
    case AC_SALVAR: return ltbib_depois_tem(legacytube_bib(), menuItem.id) ? i18n("Tirar das salvas") : i18n("Salvar");
    default: return i18n("Tirar do histórico");
  }
}
static const char *iconeAcao(int ac) {
  switch (ac) {
    case AC_TOCAR: return "aj_play";
    case AC_A_SEGUIR: return "aj_list-music";
    case AC_RADIO: return "aj_radio";
    case AC_SALVAR: return "aj_heart";
    default: return "aj_trash";
  }
}
static void alternarSalva(const LtItem *it) {
  ltbib_depois_alternar(legacytube_bib(), LT_MUSICA, it, (long long)time(NULL));
  legacytube_bib_gravar(); proximaCopia = 0;
}
static void executar(int ac) {
  switch (ac) {
    case AC_TOCAR:
      menuAberto = 0;
      if (tocandoAberto) { lmus_ir(npIdx); break; }
      escolher(); break;
    case AC_A_SEGUIR: menuAberto = 0; lmus_tocar_a_seguir(&menuItem); break;
    case AC_RADIO: menuAberto = 0; lmus_radio(&menuItem); break;
    case AC_SALVAR: alternarSalva(&menuItem); break;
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
  if (s->tipo != S_CARTOES) {
    int lin = deCima ? 0 : (s->n - 1) / c;
    int k = lin * c + (col < c ? col : c - 1);
    s->f = k < s->n ? k : s->n - 1;
  }
  focoMudou();
}
static void irTopo(void) { zona = Z_TOPO; cursorTopo = aba; focoMudou(); }

static void eventoConteudo(SDL_Keycode k) {
  Secao *s = secFocada();
  int c, col;
  if (!s) return;
  c = colunas(s->tipo);
  col = s->tipo == S_CARTOES ? 0 : s->f % c;
  switch (k) {
    case SDLK_UP:
      if (s->tipo != S_CARTOES && s->f >= c) { s->f -= c; focoMudou(); break; }
      { int p = proximaSecao(fSec, -1);
        if (p >= 0) entrarSecao(p, col, 0); else irTopo(); }
      break;
    case SDLK_DOWN:
      if (s->tipo != S_CARTOES && s->f + c < s->n) { s->f += c; focoMudou(); break; }
      if (s->tipo != S_CARTOES && s->f / c < (s->n - 1) / c) { s->f = s->n - 1; focoMudou(); break; }
      { int p = proximaSecao(fSec, 1);
        if (p >= 0) entrarSecao(p, col, 1);
        else if (lmus_tem()) { zona = Z_MINI; miniFoco = 0; focoMudou(); } }
      break;
    case SDLK_LEFT:
      if (s->tipo == S_CARTOES ? s->f > 0 : col > 0) { s->f--; focoMudou(); }
      else sair = 1;
      break;
    case SDLK_RIGHT:
      if (s->f + 1 < s->n && (s->tipo == S_CARTOES || col < c - 1)) { s->f++; focoMudou(); }
      break;
    default: break;
  }
}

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
      if (cursorTopo < N_ABAS) { cursorTopo++; if (cursorTopo < N_ABAS) irAba(cursorTopo); focoMudou(); }
      break;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (cursorTopo == N_ABAS) abrirBusca();
      else if (cursorTopo == ABA_INICIO || cursorTopo == ABA_ALTA) { garantirKiosk(SDL_GetTicks(), 1); irAba(cursorTopo); }
      else irAba(cursorTopo);
      break;
    default: break;
  }
}

// --- navegacao: Tocando agora --------------------------------------------------------------
static int npAcoesN(void) { return 3; }

// A letra da atual, ou NULL (ainda buscando, sem letra).
static const LmLetra *letraAtual(void) {
  LtItem cur;
  return letraAberta && lmus_atual(&cur) ? lmletra_de(cur.id) : NULL;
}
// A linha que a musica esta cantando (sincronizada), -1 nenhuma.
static int letraLinhaAtual(const LmLetra *l) {
  if (!l || !l->sincronizada) return -1;
  return lmletra_linha_em(l->linhas, l->n, (int)(lmus_pos() * 1000.0 + 250.0));
}
static void alternarLetra(void) {
  letraAberta = !letraAberta;
  letraCursor = -1; letraTopo = 0; letraRol = 0.0f; letraDe[0] = 0;
}
// A direita da fileira: a letra, se aberta; senao o "A seguir", se houver.
static void irParaPainel(void) {
  if (letraAberta) { npZona = NP_LETRA; npIdx = 0; }
  else if (nSeguir) { npZona = NP_FILA; npIdx = 0; }
}
static void eventoLetra(SDL_Keycode k) {
  const LmLetra *l = letraAtual();
  if (k == SDLK_LEFT) { npZona = NP_ACOES; npIdx = 2; focoMudou(); return; }
  if (!l) return;
  if (l->sincronizada) {
    int c = letraCursor >= 0 ? letraCursor : letraLinhaAtual(l);
    if (k == SDLK_UP) { letraCursor = c > 0 ? c - 1 : 0; letraMexeu = SDL_GetTicks(); focoMudou(); }
    else if (k == SDLK_DOWN) { letraCursor = c + 1 < l->n ? c + 1 : l->n - 1; letraMexeu = SDL_GetTicks(); focoMudou(); }
    else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && letraCursor >= 0) {
      lmus_buscar((double)l->linhas[letraCursor].ms / 1000.0);
      letraCursor = -1;
    }
    return;
  }
  if (k == SDLK_UP && letraTopo > 0) { letraTopo--; focoMudou(); }
  else if (k == SDLK_DOWN && letraTopo + 1 < l->n) { letraTopo++; focoMudou(); }
}
static void eventoTocando(SDL_Keycode k) {
  switch (npZona) {
    case NP_PROG:
      if (k == SDLK_LEFT) lmus_buscar(lmus_pos() - 10.0);
      else if (k == SDLK_RIGHT) lmus_buscar(lmus_pos() + 10.0);
      else if (k == SDLK_DOWN) { npZona = NP_TRANSP; npIdx = 2; focoMudou(); }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) lmus_alternar_pausa();
      break;
    case NP_TRANSP:
      if (k == SDLK_LEFT && npIdx > 0) { npIdx--; focoMudou(); }
      else if (k == SDLK_RIGHT) {
        if (npIdx < 4) npIdx++;
        else irParaPainel();
        focoMudou();
      }
      else if (k == SDLK_UP) { npZona = NP_PROG; focoMudou(); }
      else if (k == SDLK_DOWN) { npZona = NP_ACOES; npIdx = 0; focoMudou(); }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        switch (npIdx) {
          case 0: lmus_aleatorio_alternar(); break;
          case 1: lmus_anterior(); break;
          case 2: lmus_alternar_pausa(); break;
          case 3: lmus_proxima(); break;
          default: lmus_repetir_ciclar(); break;
        }
      }
      break;
    case NP_ACOES:
      if (k == SDLK_LEFT && npIdx > 0) { npIdx--; focoMudou(); }
      else if (k == SDLK_RIGHT) {
        if (npIdx < npAcoesN() - 1) npIdx++;
        else irParaPainel();
        focoMudou();
      }
      // Sem espaco para as tres, a Letra desce para a linha de baixo.
      else if (k == SDLK_UP) {
        if (acoesQuebra && npIdx == 2) npIdx = 0;
        else { npZona = NP_TRANSP; npIdx = 2; }
        focoMudou();
      }
      else if (k == SDLK_DOWN && acoesQuebra && npIdx < 2) { npIdx = 2; focoMudou(); }
      else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
        LtItem cur;
        if (!lmus_atual(&cur)) break;
        if (npIdx == 0) alternarSalva(&cur);
        else if (npIdx == 1) lmus_radio(&cur);
        else alternarLetra();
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
  if (teclado_aberto()) { teclado_evento(e); return; }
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
    case SDLK_AUDIOSTOP: if (lmus_estado() == LM_TOCANDO) lmus_alternar_pausa(); return;
    case SDLK_MENU: case SDLK_APPLICATION: abrirMenu(itemFocado()); return;
    default: break;
  }
  if (nv_tecla_voltar(e)) {
    if (tocandoAberto && npZona == NP_LETRA) { npZona = NP_ACOES; npIdx = 2; focoMudou(); }
    else if (tocandoAberto) { tocandoAberto = 0; zona = Z_MINI; miniFoco = 0; focoMudou(); }
    else if (aba == ABA_INICIO && consulta[0]) { consulta[0] = 0; fSec = 0; rolY = 0.0f; proximaCopia = 0; irTopo(); cursorTopo = N_ABAS; }
    else if (aba == ABA_HUMORES && humor >= 0) { humor = -1; proximaCopia = 0; if (zona == Z_CONT) { fSec = 0; focoMudou(); } }
    else sair = 1;
    return;
  }
  if (tocandoAberto) eventoTocando(k);
  else eventoNavegar(k);
}

// --- atualizar -------------------------------------------------------------------------
// A letra da faixa atual: pede (so com o painel aberto e a faixa ja aberta,
// quando a duracao e a certa), mede as linhas uma vez e rola.
static void letraAtualizar(float dt, Uint32 agora) {
  LtItem cur;
  const LmLetra *l;
  float util, alvo = 0.0f;
  int foco;
  if (!letraAberta || !lmus_atual(&cur)) return;
  if (strcmp(letraDe, cur.id)) {
    snprintf(letraDe, sizeof letraDe, "%s", cur.id);
    letraCursor = -1; letraTopo = 0; letraRol = 0.0f; letraMedida = NULL;
  }
  if (lmus_estado() == LM_TOCANDO || lmus_estado() == LM_PAUSADO) lmletra_pedir(cur.id, cur.titulo, cur.canal, lmus_dur());
  if (!(l = lmletra_de(cur.id))) { letraMedida = NULL; return; }
  if (letraMedida != l) {
    float y = 0.0f;
    letraN = l->n < LML_MAX_LINHAS ? l->n : LML_MAX_LINHAS;
    for (int i = 0; i < letraN; i++) {
      const char *t = l->texto + l->linhas[i].off;
      letraY[i] = y;
      y += (t[0] ? txt_bloco_corta(LETRA_EST, t, 243, 242, 239, 0, 0, LETRA_W, LETRA_LEAD, 0.0f, 3) : LETRA_LEAD * 0.5f) + LETRA_GAP;
    }
    letraY[letraN] = y;
    letraMedida = l;
  }
  if (letraCursor >= 0 && agora - letraMexeu > 5000u) letraCursor = -1;
  util = NV_TELA_H - 40.0f - (Y_CONT - 24.0f) - 76.0f - 56.0f;
  if (l->sincronizada) {
    foco = letraCursor >= 0 ? letraCursor : letraLinhaAtual(l);
    if (foco >= letraN) foco = letraN - 1;
    alvo = foco >= 0 ? letraY[foco] - util * 0.35f : 0.0f;
  } else {
    if (letraTopo >= letraN) letraTopo = letraN ? letraN - 1 : 0;
    alvo = letraY[letraTopo] - LETRA_GAP;
  }
  if (alvo > letraY[letraN] - util) alvo = letraY[letraN] - util;
  if (alvo < 0.0f) alvo = 0.0f;
  letraRol = anim_mola(letraRol, alvo, dt, NV_MOLA_SCROLL);
}

static void luzDaCapa(void) {
  LtItem cur;
  char buf[200];
  unsigned char px[16 * 16 * 4], amb[32 * 18 * 4];
  if (!lmus_atual(&cur) || !strcmp(ambienteDe, cur.id)) return;
  if (!tex_cores(capaDe(&cur, buf, sizeof buf), px)) { tex_obter_larg(capaDe(&cur, buf, sizeof buf), 520.0f); return; }
  mus_cores(px, 16, 16, 64, amb);
  if (!ambiente) glGenTextures(1, &ambiente);
  else gfx_tex_esquecer(ambiente);
  glBindTexture(GL_TEXTURE_2D, ambiente);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 32, 18, 0, GL_RGBA, GL_UNSIGNED_BYTE, amb);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gfx_tex_esquecer(0);
  snprintf(ambienteDe, sizeof ambienteDe, "%s", cur.id);
}

void lmusicaui_atualizar(float dt, Uint32 agora) {
  if (teclado_aberto()) teclado_atualizar(dt, agora);
  if (digitando && !teclado_aberto()) {
    digitando = 0;
    if (teclado_resultado() == TECLADO_PRONTO) {
      snprintf(consulta, sizeof consulta, "%s", teclado_texto());
      aba = ABA_INICIO; fSec = 0; rolY = 0.0f; proximaCopia = 0;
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
    // Na abertura o foco desce para a primeira musica assim que ela chega.
    if (focoInicial && zona == Z_TOPO && nSecs && secs[0].n) { entrarSecao(0, 0, 1); focoInicial = 0; }
    nSeguir = lmus_a_seguir(aSeguir, LM_FILA_MAX);
    proximaCopia = agora + 300u;
  }
  if (tocandoAberto) {
    if (!lmus_tem()) tocandoAberto = 0;
    if (npZona == NP_FILA && npIdx >= nSeguir) { if (nSeguir) npIdx = nSeguir - 1; else { npZona = NP_TRANSP; npIdx = 4; } }
    if (npZona == NP_LETRA && !letraAberta) { npZona = NP_ACOES; npIdx = 2; }
    letraAtualizar(dt, agora);
    npEntra = anim_mola(npEntra, 1.0f, dt, 12.0f);
    luzDaCapa();
  }
  fAnim = anim_mola(fAnim, 1.0f, dt, NV_MOLA_FOCO);
  // Rolagem: a linha em foco inteira na area; no cartao, ele perto da borda.
  { float util = baseConteudo() - Y_CONT, alvo = 0.0f;
    if (zona == Z_CONT && fSec < nSecs) {
      Secao *s = &secs[fSec];
      float ys = secaoY(fSec), yl = ys + H_TIT, h = linhaH(s->tipo);
      if (s->tipo == S_CARTOES) h = CARD_W + CARD_TXT;
      else if (s->tipo == S_HUMORES) { yl += (float)(s->f / 4) * (TILE_H + TILE_GAP); h = TILE_H; }
      else yl += (float)(s->f / colunas(s->tipo)) * (h + LIN_GAP);
      if (yl + h + 24.0f - util > 0.0f) alvo = yl + h + 24.0f - util;
      // O titulo da secao fica a vista quando ele e a linha cabem juntos.
      if (alvo > ys && yl + h + 24.0f - ys <= util) alvo = ys;
      if (fSec == 0 && (s->tipo == S_CARTOES || s->f < colunas(s->tipo))) alvo = 0.0f;
    }
    rolY = anim_mola(rolY, alvo, dt, NV_MOLA_SCROLL);
    for (int i = 0; i < nSecs; i++) if (secs[i].tipo == S_CARTOES) {
      Secao *s = &secs[i];
      float alvoX = (float)s->f * (CARD_W + CARD_GAP) - (CARD_W + CARD_GAP) * 0.5f;
      float maxX = (float)s->n * (CARD_W + CARD_GAP) - CARD_GAP - larg();
      if (alvoX > maxX) alvoX = maxX;
      if (alvoX < 0.0f) alvoX = 0.0f;
      s->rolX = anim_mola(s->rolX, alvoX, dt, NV_MOLA_SCROLL);
    } }
}

// --- pecas de desenho --------------------------------------------------------------------
static void acento(float *r, float *g, float *b) { ajustes_acento(r, g, b); }
static float tinta(void) { return (float)ajustes_tinta_foco() / 255.0f; }

// Pilula/disco cheio no acento (o foco de botao do app), com a luz dele.
static void placaAcento(GfxRect r, float raioPx, float a) {
  float ar, ag, ab;
  acento(&ar, &ag, &ab);
  gfx_rect((GfxRect){ r.x - 12, r.y - 2, r.w + 24, r.h + 26 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, ar, ag, ab, 0.30f * a);
  gfx_cor(r, raioPx / r.h, ar, ag, ab, a);
}

// A capa: o GFX_CARD do cartaz (clareia e brilha com `f`) recortado em quadrado.
static void capa(GfxRect r, const LtItem *it, float f, float raioPx) {
  char buf[200];
  const char *url = capaDe(it, buf, sizeof buf);
  GLuint t = url[0] ? tex_obter_larg(url, r.w) : 0;
  if (!t) {
    gfx_cor(r, raioPx / r.h, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
    gfx_icone((GfxRect){ r.x + r.w * 0.32f, r.y + r.h * 0.32f, r.w * 0.36f, r.h * 0.36f }, "aj_music", 0.953f, 0.949f, 0.937f, 0.35f);
    return;
  }
  gfx_tex_aspect_atual = tex_aspecto(url);
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(r, t, GFX_CARD, f > 0.004f ? f : 0.0f, 0, 0, raioPx / r.h, 1, 1, 1, 1);
  gfx_card_forcar_cover_atual = 0.0f;
  gfx_tex_aspect_atual = 0.0f;
}

// O anel do cartaz em foco, como na home: borda no acento por fora (ou o
// contorno do vidro), conforme Ajustes > Borda no cartaz em foco.
static void anelCartao(GfxRect r, float raioPx, float f) {
  if (f <= 0.01f) return;
  if (ajustes_vidro()) { gfx_vidro_cartao(r, raioPx / r.h, f, 1.0f); return; }
  if (ajustes_borda_foco()) {
    float ar, ag, ab;
    acento(&ar, &ag, &ab);
    gfx_cor((GfxRect){ r.x - NV_ANEL_FOCO, r.y - NV_ANEL_FOCO, r.w + 2 * NV_ANEL_FOCO, r.h + 2 * NV_ANEL_FOCO },
            (raioPx + NV_ANEL_FOCO) / (r.h + 2 * NV_ANEL_FOCO), ar, ag, ab, f);
  }
}

// O indicador "tocando" (ou abrindo) no lugar da duracao.
static int marcaTocando(const LtItem *it, float xDir, float yc) {
  LtItem cur;
  float ar, ag, ab;
  if (!lmus_atual(&cur) || strcmp(cur.id, it->id)) return 0;
  ajustes_acento_marca(&ar, &ag, &ab);
  gfx_icone((GfxRect){ xDir - 26.0f, yc - 13.0f, 26.0f, 26.0f },
            lmus_estado() == LM_RESOLVENDO ? "aj_loader" : "aj_audio-lines", ar, ag, ab, 1.0f);
  return 1;
}

static void linhaMusica(GfxRect r, const LtItem *it, int rank, int foco) {
  float ca = r.h - 20.0f, x = r.x + 10.0f, yc = r.y + r.h * 0.5f, f = foco ? fAnim : 0.0f;
  char art[100], dur[24];
  TxtLinha tt, ta, td;
  float tw;
  if (foco) ajustes_ui_foco_linha(r, 18.0f);
  if (rank > 0) {
    char n[8];
    TxtLinha tn;
    snprintf(n, sizeof n, "%d", rank);
    tn = txt_linha(TXT_V3_CHIP, n, TX);
    txt_desenhar_alpha(tn, x + (44.0f - (float)tn.w) * 0.5f, yc - tn.h * 0.5f, rank <= 3 ? 0.95f : 0.55f);
    x += 56.0f;
  }
  capa((GfxRect){ x, r.y + 10.0f, ca, ca }, it, f, 10.0f);
  x += ca + 18.0f;
  dur[0] = 0;
  if (it->duracao > 0) tempoTxt((double)it->duracao, dur, sizeof dur);
  td = txt_linha(TXT_ILHA_HORA_L, dur, TX);
  tw = r.x + r.w - 20.0f - x - (dur[0] ? (float)td.w + 16.0f : 32.0f);
  artista(it->canal, art, sizeof art);
  tt = txt_linha_corta(TXT_ILHA_NOME, it->titulo, TX, tw);
  ta = txt_linha_corta(TXT_ILHA_SUB_L, art, TX, tw);
  txt_desenhar_alpha(tt, x, yc - (float)(tt.h + ta.h + 2) * 0.5f, foco ? 1.0f : 0.92f);
  txt_desenhar_alpha(ta, x, yc - (float)(tt.h + ta.h + 2) * 0.5f + (float)tt.h + 2.0f, 0.58f);
  if (!marcaTocando(it, r.x + r.w - 18.0f, yc) && dur[0])
    txt_desenhar_alpha(td, r.x + r.w - 20.0f - (float)td.w, yc - td.h * 0.5f, 0.5f);
}

static void cartaoMusica(float x, float y, const LtItem *it, int mix, int foco, int carregando) {
  float f = foco ? fAnim : 0.0f, esc = 1.0f + NV_FOCO_ESCALA_P * 0.5f * f, w = CARD_W * esc;
  GfxRect r = { x + (CARD_W - w) * 0.5f, y + (CARD_W - w) * 0.5f - NV_FOCO_LIFT * f, w, w };
  char art[100], t[200];
  TxtLinha tt, ta;
  if (f > 0.01f && !gfx_efeitos_minimos())
    gfx_rect((GfxRect){ r.x - 10, r.y + NV_SOMBRA_DY - 10, r.w + 20, r.h + 20 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, NV_SOMBRA_ALFA * f);
  anelCartao(r, 16.0f * esc, f);
  capa(r, it, f, 16.0f * esc);
  if (mix) {   // o selo do radio no canto
    GfxRect s = { r.x + 12.0f, r.y + r.h - 52.0f, 40.0f, 40.0f };
    gfx_cor(s, 0.5f, 0.0f, 0.0f, 0.0f, 0.55f);
    gfx_icone((GfxRect){ s.x + 9.0f, s.y + 9.0f, 22.0f, 22.0f }, "aj_radio", 1, 1, 1, 0.95f);
  }
  if (carregando || (it->id[0] && lmus_abrindo_id(it->id))) {
    TxtLinha tb = txt_linha(TXT_ILHA_ITEM, i18n("Abrindo…"), 255, 255, 255, 255);
    gfx_cor(r, 16.0f * esc / r.h, 0, 0, 0, 0.55f);
    txt_desenhar(tb, r.x + (r.w - tb.w) * 0.5f, r.y + (r.h - tb.h) * 0.5f);
  }
  artista(it->canal, art, sizeof art);
  if (mix) snprintf(t, sizeof t, i18n("Mix de %s"), art[0] ? art : it->titulo);
  else snprintf(t, sizeof t, "%s", it->titulo);
  tt = txt_linha_corta(TXT_ILHA_NOME, t, TX, CARD_W);
  ta = txt_linha_corta(TXT_ILHA_SUB_L, mix ? it->titulo : art, TX, CARD_W);
  txt_desenhar_alpha(tt, x, y + CARD_W + 14.0f, foco ? 1.0f : 0.9f);
  txt_desenhar_alpha(ta, x, y + CARD_W + 18.0f + tt.h, 0.58f);
}

static void tileHumor(GfxRect r, int i, int foco, int ativo) {
  float t = tinta(), ar, ag, ab;
  TxtLinha l;
  if (foco) placaAcento(r, 24.0f, 1.0f);
  else ajustes_ui_neutro(r, 24.0f, ativo ? 0.16f : 0.07f);
  ajustes_acento_marca(&ar, &ag, &ab);
  if (foco) gfx_icone((GfxRect){ r.x + 26.0f, r.y + (r.h - 40.0f) * 0.5f, 40.0f, 40.0f }, HUMORES[i].icone, t, t, t, 1.0f);
  else gfx_icone((GfxRect){ r.x + 26.0f, r.y + (r.h - 40.0f) * 0.5f, 40.0f, 40.0f }, HUMORES[i].icone,
                 ativo ? ar : 0.953f, ativo ? ag : 0.949f, ativo ? ab : 0.937f, ativo ? 1.0f : 0.85f);
  l = txt_linha_corta(foco ? TXT_V3_LN_B : TXT_V3_LN, i18n(HUMORES[i].nome),
                      foco ? ajustes_tinta_foco() : 243, foco ? ajustes_tinta_foco() : 242, foco ? ajustes_tinta_foco() : 239, 255,
                      r.w - 100.0f);
  txt_desenhar(l, r.x + 84.0f, r.y + (r.h - l.h) * 0.5f);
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

static void desenharSecoes(void) {
  float X = x0(), W = larg(), topo = Y_CONT - 8.0f, base = baseConteudo();
  gfx_recorte(X - 24.0f, topo, W + 48.0f, base - topo);
  for (int i = 0; i < nSecs; i++) {
    Secao *s = &secs[i];
    float ys = Y_CONT + secaoY(i) - rolY, yb = ys + H_TIT;
    int focoSec = zona == Z_CONT && fSec == i && !menuAberto && !tocandoAberto;
    TxtLinha t;
    if (ys + secaoH(s) < topo || ys > base) continue;
    t = txt_linha_corta(TXT_ROW_TITULO, s->titulo, TX, W * 0.6f);
    txt_desenhar_alpha(t, X, ys + (H_TIT - 14.0f - t.h) * 0.5f, focoSec ? 1.0f : 0.82f);
    if (s->sub[0]) {
      TxtLinha ts = txt_linha_corta(TXT_ILHA_SUB_L, s->sub, TX, W - t.w - 24.0f);
      txt_desenhar_alpha(ts, X + t.w + 20.0f, ys + (H_TIT - 14.0f - ts.h) * 0.5f + 3.0f, 0.5f);
    }
    if (!s->n) {
      if (s->carregando) esqueletoLinhas(X, yb, colW(S_LINHAS));
      else if (s->vazio[0])
        txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_SUB_L, s->vazio, TX, W), X, yb + 6.0f, 0.55f);
      continue;
    }
    if (s->tipo == S_CARTOES) {
      for (int k = 0; k < s->n; k++) {
        float x = X + (float)k * (CARD_W + CARD_GAP) - s->rolX;
        if (x + CARD_W < X - 40.0f || x > X + W + 40.0f) continue;
        cartaoMusica(x, yb, &s->itens[k], s->mix, focoSec && s->f == k,
                     s->lista && listaTocar[0] && !strcmp(listaTocar, listaRefs[k]));
      }
      continue;
    }
    { int c = colunas(s->tipo);
      float cw = colW(s->tipo), h = s->tipo == S_HUMORES ? TILE_H : linhaH(s->tipo), g = s->tipo == S_HUMORES ? TILE_GAP : LIN_GAP;
      for (int k = 0; k < s->n; k++) {
        GfxRect r = { X + (float)(k % c) * (cw + COL_GAP), yb + (float)(k / c) * (h + g), cw, h };
        if (r.y + r.h < topo || r.y > base) continue;
        if (s->tipo == S_HUMORES) tileHumor(r, k, focoSec && s->f == k, humor == k);
        else linhaMusica(r, &s->itens[k], s->tipo == S_RANK ? k + 1 : 0, focoSec && s->f == k);
      } }
  }
  gfx_sem_recorte();
}

// O topo: a marca, a trilha das abas (o material da barra do topo A27) e a busca.
static void desenharTopo(void) {
  float x = ajustes_ilha_x() + 202.0f, yc = Y_TOPO + TOPO_H * 0.5f, ar, ag, ab, t = tinta();
  TxtLinha nome = txt_linha(TXT_AJ_TIT28, "LegacyMusic", TX);
  acento(&ar, &ag, &ab);
  gfx_cor((GfxRect){ x, yc - 22.0f, 44.0f, 44.0f }, 0.5f, ar, ag, ab, 1.0f);
  gfx_icone((GfxRect){ x + 11.0f, yc - 11.0f, 22.0f, 22.0f }, "aj_music", t, t, t, 1.0f);
  txt_desenhar(nome, x + 56.0f, yc - nome.h * 0.5f);
  x += 56.0f + (float)nome.w + 32.0f;
  // Trilha: pilulas de 48 dentro de 6 px.
  { float ws[N_ABAS], tot = 0.0f, px;
    TxtLinha ls[N_ABAS];
    for (int i = 0; i < N_ABAS; i++) {
      ls[i] = txt_linha(TXT_ILHA_NOME, nomeAba(i), 255, 255, 255, 255);
      ws[i] = (float)ls[i].w + 44.0f; tot += ws[i] + (i ? 2.0f : 0.0f);
    }
    // O trilho chapado (sem passada de desfoque: a mini barra ja e o vidro da
    // tela); sem vidro, o #1A1C21 do topo A27 opaco.
    if (ajustes_vidro()) gfx_vidro_chip((GfxRect){ x, Y_TOPO, tot + 12.0f, TOPO_H }, 0.5f, 0.55f, 1.0f);
    else gfx_cor((GfxRect){ x, Y_TOPO, tot + 12.0f, TOPO_H }, 0.5f, 0.102f, 0.110f, 0.129f, 1.0f);
    px = x + 6.0f;
    for (int i = 0; i < N_ABAS; i++) {
      GfxRect r = { px, Y_TOPO + 6.0f, ws[i], TOPO_H - 12.0f };
      int foco = zona == Z_TOPO && cursorTopo == i && !tocandoAberto && !menuAberto, sel = aba == i;
      if (foco) placaAcento(r, 24.0f, 1.0f);
      else if (sel) ajustes_ui_neutro(r, 24.0f, 0.14f);
      if (foco) txt_desenhar_tom(ls[i], r.x + 22.0f, yc - ls[i].h * 0.5f, t, t, t, 1.0f);
      else txt_desenhar_tom(ls[i], r.x + 22.0f, yc - ls[i].h * 0.5f, 0.953f, 0.949f, 0.937f, sel ? 1.0f : 0.74f);
      px += ws[i] + 2.0f;
    }
    x += tot + 12.0f + 24.0f; }
  // Busca: o campo de texto (foco de campo = a linha clara), com o microfone
  // lembrando que o teclado aceita voz.
  { float w = NV_TELA_W - MARGEM_D - x;
    GfxRect b;
    int foco = zona == Z_TOPO && cursorTopo == N_ABAS && !tocandoAberto && !menuAberto;
    TxtLinha tl;
    if (w > 520.0f) { x += w - 520.0f; w = 520.0f; }
    b = (GfxRect){ x, Y_TOPO, w, TOPO_H };
    if (foco) ajustes_ui_foco_linha(b, 30.0f);
    else ajustes_ui_neutro(b, 30.0f, 0.07f);
    gfx_icone((GfxRect){ b.x + 22.0f, yc - 12.0f, 24.0f, 24.0f }, "aj_search", 0.953f, 0.949f, 0.937f, 0.85f);
    gfx_icone((GfxRect){ b.x + b.w - 46.0f, yc - 12.0f, 24.0f, 24.0f }, "aj_mic", 0.953f, 0.949f, 0.937f, 0.55f);
    tl = txt_linha_corta(TXT_ILHA_ITEM, consulta[0] ? consulta : i18n("Buscar músicas"), TX, b.w - 120.0f);
    txt_desenhar_alpha(tl, b.x + 60.0f, yc - tl.h * 0.5f, consulta[0] ? 1.0f : 0.55f); }
}

static void botaoRedondo(GfxRect r, const char *icone, int foco, int primario, int ligado) {
  float t = tinta(), ar, ag, ab, ic = r.w * (primario ? 0.40f : 0.42f);
  GfxRect ri = { r.x + (r.w - ic) * 0.5f, r.y + (r.h - ic) * 0.5f, ic, ic };
  if (foco) placaAcento(r, r.h * 0.5f, 1.0f);
  else ajustes_ui_neutro(r, r.h * 0.5f, primario ? 0.16f : 0.07f);
  if (foco) { gfx_icone(ri, icone, t, t, t, 1.0f); return; }
  ajustes_acento_marca(&ar, &ag, &ab);
  if (ligado) gfx_icone(ri, icone, ar, ag, ab, 1.0f);
  else gfx_icone(ri, icone, 0.953f, 0.949f, 0.937f, primario ? 1.0f : 0.82f);
}

static void barraProgresso(GfxRect r, double pos, double dur, int foco) {
  float ar, ag, ab, f = dur > 0 ? (float)(pos / dur) : 0.0f;
  if (f > 1.0f) f = 1.0f;
  if (f < 0.0f) f = 0.0f;
  ajustes_acento_marca(&ar, &ag, &ab);
  gfx_cor(r, 0.5f, 1, 1, 1, 0.16f);
  if (f > 0.0f) gfx_cor((GfxRect){ r.x, r.y, r.w * f > r.h ? r.w * f : r.h, r.h }, 0.5f, ar, ag, ab, 1.0f);
  if (foco) {
    float d = r.h + 14.0f;
    gfx_cor((GfxRect){ r.x + r.w * f - d * 0.5f, r.y + r.h * 0.5f - d * 0.5f, d, d }, 0.5f, 1, 1, 1, 1.0f);
  }
}

static const char *iconePlay(void) { return lmus_estado() == LM_TOCANDO ? "aj_pause" : "aj_play"; }

// A mini barra: capa, titulo e artista, anterior/tocar/proxima, o progresso.
static void desenharMini(void) {
  LtItem cur;
  GfxRect r;
  float x, yc;
  char art[100], tp[24], td[24], tempo[60];
  TxtLinha tt, ta, tm;
  double pos = lmus_pos(), dur = lmus_dur();
  int foco = zona == Z_MINI && !tocandoAberto && !menuAberto;
  if (!lmus_atual(&cur)) return;
  r = (GfxRect){ x0(), NV_TELA_H - 32.0f - MINI_H, larg(), MINI_H };
  yc = r.y + r.h * 0.5f;
  ajustes_ui_ilha(r, 28.0f, 0);
  // O bloco da musica (OK abre o Tocando agora).
  { GfxRect blk = { r.x + 10.0f, r.y + 10.0f, 520.0f, r.h - 20.0f };
    if (foco && miniFoco == 0) ajustes_ui_foco_linha(blk, 20.0f);
    capa((GfxRect){ blk.x + 8.0f, blk.y + 8.0f, blk.h - 16.0f, blk.h - 16.0f }, &cur, foco && miniFoco == 0 ? 1.0f : 0.0f, 10.0f);
    artista(cur.canal, art, sizeof art);
    x = blk.x + blk.h + 8.0f;
    tt = txt_linha_corta(TXT_ILHA_NOME, cur.titulo, TX, blk.w - (x - blk.x) - 52.0f);
    ta = txt_linha_corta(TXT_ILHA_SUB_L, lmus_estado() == LM_RESOLVENDO ? i18n("Abrindo…") : art, TX, blk.w - (x - blk.x) - 52.0f);
    txt_desenhar(tt, x, yc - (float)(tt.h + ta.h + 2) * 0.5f);
    txt_desenhar_alpha(ta, x, yc - (float)(tt.h + ta.h + 2) * 0.5f + tt.h + 2.0f, 0.6f);
    gfx_icone((GfxRect){ blk.x + blk.w - 40.0f, yc - 12.0f, 24.0f, 24.0f }, "aj_maximize-2", 0.953f, 0.949f, 0.937f, foco && miniFoco == 0 ? 0.9f : 0.4f); }
  x = r.x + 560.0f;
  botaoRedondo((GfxRect){ x, yc - 28.0f, 56.0f, 56.0f }, "aj_skip-back", foco && miniFoco == 1, 0, 0);
  botaoRedondo((GfxRect){ x + 70.0f, yc - 34.0f, 68.0f, 68.0f }, iconePlay(), foco && miniFoco == 2, 1, 0);
  botaoRedondo((GfxRect){ x + 152.0f, yc - 28.0f, 56.0f, 56.0f }, "aj_skip-forward", foco && miniFoco == 3, 0, 0);
  x += 240.0f;
  tempoTxt(pos, tp, sizeof tp); tempoTxt(dur, td, sizeof td);
  snprintf(tempo, sizeof tempo, "%s / %s", tp, td);
  tm = txt_linha(TXT_ILHA_HORA_L, tempo, TX);
  { float bw = r.x + r.w - 32.0f - (float)tm.w - 24.0f - x;
    if (bw > 60.0f) barraProgresso((GfxRect){ x, yc - 3.0f, bw, 6.0f }, pos, dur, 0); }
  txt_desenhar_alpha(tm, r.x + r.w - 32.0f - (float)tm.w, yc - tm.h * 0.5f, 0.62f);
}

static void desenharMenu(void) {
  float w = 600.0f, lh = 64.0f, h = 108.0f + lh * (float)menuN;
  GfxRect r = { NV_TELA_W - MARGEM_D - w, (NV_TELA_H - h) * 0.5f, w, h };
  char art[100];
  TxtLinha tt, tc;
  ajustes_ui_veu();
  ajustes_ui_ilha(r, 28.0f, 1);
  artista(menuItem.canal, art, sizeof art);
  tt = txt_linha_corta(TXT_ILHA_ITEM, menuItem.titulo, TX, w - 56.0f);
  tc = txt_linha_corta(TXT_ILHA_HORA, art, TX, w - 56.0f);
  txt_desenhar(tt, r.x + 28.0f, r.y + 24.0f);
  txt_desenhar_alpha(tc, r.x + 28.0f, r.y + 28.0f + tt.h, 0.55f);
  for (int i = 0; i < menuN; i++) {
    GfxRect ln = { r.x + 12.0f, r.y + 92.0f + lh * (float)i, w - 24.0f, lh - 6.0f };
    float yc = ln.y + ln.h * 0.5f;
    TxtLinha t;
    if (i == menuFoco) ajustes_ui_foco_linha(ln, 18.0f);
    gfx_icone((GfxRect){ ln.x + 18.0f, yc - 12.0f, 24.0f, 24.0f }, iconeAcao(menuAcoes[i]), 0.953f, 0.949f, 0.937f, 0.85f);
    t = txt_linha_corta(TXT_ILHA_ITEM, rotuloAcao(menuAcoes[i]), TX, ln.w - 80.0f);
    txt_desenhar(t, ln.x + 60.0f, yc - t.h * 0.5f);
  }
}

// O painel da letra: a ilha do "A seguir", as linhas recortadas nela, a atual
// acesa com a marca no acento, as cantadas apagadas, o credito embaixo.
static void desenharLetra(GfxRect r, const LtItem *cur) {
  const LmLetra *l = lmletra_de(cur->id);
  float x = r.x + 32.0f, ly = r.y + 76.0f, util = r.y + r.h - 56.0f - ly, w = LETRA_W;
  int atual, foco, focado = npZona == NP_LETRA && !menuAberto;
  ajustes_ui_ilha(r, 32.0f, 0);
  ajustes_ui_kicker(i18n("Letra da música"), x, r.y + 32.0f, 1.0f);
  txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_HORA_L, i18n("Letra: LRCLIB"), TX, w), x, r.y + r.h - 44.0f, 0.38f);
  if (!l || letraMedida != l) {
    int e = lmletra_estado(cur->id);
    char m[300];
    if (e == LML_SEM) snprintf(m, sizeof m, "%s", i18n("Letra não encontrada"));
    else if (e == LML_ERRO) snprintf(m, sizeof m, i18n("Não deu para carregar: %s"), "LRCLIB");
    else snprintf(m, sizeof m, "%s", i18n("Buscando letra…"));
    txt_bloco_corta(TXT_ILHA_SUB_L, m, 243, 242, 239, x, ly + 8.0f, w, 32.0f, 0.55f, 3);
    if (focado) ajustes_ui_foco_linha((GfxRect){ r.x + 14.0f, ly - 4.0f, r.w - 28.0f, 56.0f }, 18.0f);
    return;
  }
  atual = letraLinhaAtual(l);
  foco = !focado ? -1 : l->sincronizada ? (letraCursor >= 0 ? letraCursor : atual) : letraTopo;
  gfx_recorte(r.x, ly - 4.0f, r.w, util + 8.0f);
  for (int i = 0; i < letraN; i++) {
    const char *t = l->texto + l->linhas[i].off;
    float y = ly + letraY[i] - letraRol, h = letraY[i + 1] - letraY[i] - LETRA_GAP, a;
    if (y + h < ly - 4.0f) continue;
    if (y > ly + util) break;
    if (i == foco && focado)
      ajustes_ui_foco_linha((GfxRect){ r.x + 14.0f, y - LETRA_GAP * 0.5f, r.w - 28.0f, h + LETRA_GAP }, 18.0f);
    if (!t[0]) continue;
    if (!l->sincronizada) a = 0.88f;
    else if (i == atual) a = 1.0f;
    else a = i < atual ? 0.34f : 0.52f;
    if (i == atual) {
      float ar, ag, ab;
      ajustes_acento_marca(&ar, &ag, &ab);
      gfx_cor((GfxRect){ r.x + 16.0f, y + 4.0f, 4.0f, h - 8.0f > 8.0f ? h - 8.0f : 8.0f }, 0.5f, ar, ag, ab, 1.0f);
    }
    txt_bloco_corta(LETRA_EST, t, 243, 242, 239, x, y, w, LETRA_LEAD, a, 3);
  }
  gfx_sem_recorte();
}

static const char *rotuloTransporte(int i) {
  switch (i) {
    case 0: return i18n("Aleatório");
    case 1: return i18n("Anterior");
    case 2: return lmus_estado() == LM_TOCANDO ? i18n("Pausar") : i18n("Tocar");
    case 3: return i18n("Próxima");
    default:
      return lmus_repeticao() == LM_REP_TUDO ? i18n("Repetir tudo")
           : lmus_repeticao() == LM_REP_UMA ? i18n("Repetir uma") : i18n("Repetir desligado");
  }
}

// TOCANDO AGORA: capa grande, titulo, artista, progresso, controles, acoes e
// a ilha "A seguir" a direita.
static void desenharTocando(void) {
  LtItem cur;
  float X = x0() + 24.0f, painelW = 540.0f, px = NV_TELA_W - MARGEM_D - painelW;
  float lado = 520.0f, ay = 200.0f, cx, cw, y, e = npEntra;
  char art[100], tp[24], td[24];
  double pos = lmus_pos(), dur = lmus_dur();
  TxtLinha tt, ta;
  if (!lmus_atual(&cur)) return;
  if (ambiente && !strcmp(ambienteDe, cur.id))
    gfx_rect((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, ambiente, GFX_SNAP, 0, 1, 0, 0, 0, 0, 0, 1);
  else ajustes_ui_fundo();
  if (px - X < lado + 520.0f) lado = px - X - 560.0f;
  if (lado < 300.0f) lado = 300.0f;
  // A capa, com a sombra caida do cartaz.
  { GfxRect r = { X, ay + 24.0f * (1.0f - e), lado, lado };
    if (!gfx_efeitos_minimos())
      gfx_rect((GfxRect){ r.x - 24, r.y + 10, r.w + 48, r.h + 48 }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, 0.45f);
    capa(r, &cur, 1.0f, 28.0f); }
  cx = X + lado + 64.0f; cw = px - 48.0f - cx;
  y = ay + 6.0f;
  ajustes_ui_kicker(i18n("Tocando agora"), cx, y, e);
  y += 36.0f;
  tt = txt_linha_corta(TXT_V2_TIT, cur.titulo, TX, cw);
  txt_desenhar_alpha(tt, cx, y, e);
  y += (float)tt.h + 8.0f;
  artista(cur.canal, art, sizeof art);
  ta = txt_linha_corta(TXT_V2_26, lmus_estado() == LM_RESOLVENDO ? i18n("Abrindo…") : art, TX, cw);
  txt_desenhar_alpha(ta, cx, y, 0.72f * e);
  y += (float)ta.h + 48.0f;
  // Progresso (CIMA nele: ESQUERDA/DIREITA andam 10 s).
  { int foco = npZona == NP_PROG && !menuAberto;
    TxtLinha l1, l2;
    tempoTxt(pos, tp, sizeof tp); tempoTxt(dur, td, sizeof td);
    l1 = txt_linha(TXT_ILHA_HORA_L, tp, TX); l2 = txt_linha(TXT_ILHA_HORA_L, td, TX);
    barraProgresso((GfxRect){ cx, y, cw, foco ? 10.0f : 6.0f }, pos, dur, foco);
    txt_desenhar_alpha(l1, cx, y + 22.0f, 0.7f);
    txt_desenhar_alpha(l2, cx + cw - (float)l2.w, y + 22.0f, 0.7f); }
  y += 76.0f;
  // Controles: aleatorio, anterior, tocar/pausar, proxima, repetir.
  { static const float tam[5] = { 64.0f, 80.0f, 104.0f, 80.0f, 64.0f };
    const char *ic[5];
    float bx = cx, yc = y + 52.0f;
    ic[0] = "aj_shuffle"; ic[1] = "aj_skip-back"; ic[2] = iconePlay(); ic[3] = "aj_skip-forward";
    ic[4] = lmus_repeticao() == LM_REP_UMA ? "aj_repeat-1" : "aj_repeat";
    for (int i = 0; i < 5; i++) {
      int foco = npZona == NP_TRANSP && npIdx == i && !menuAberto;
      int lig = (i == 0 && lmus_aleatorio()) || (i == 4 && lmus_repeticao() != LM_REP_NAO);
      botaoRedondo((GfxRect){ bx, yc - tam[i] * 0.5f, tam[i], tam[i] }, ic[i], foco, i == 2, lig);
      if (lig) {   // o ponto de "ligado" embaixo, como nos apps de musica
        float ar, ag, ab;
        ajustes_acento_marca(&ar, &ag, &ab);
        gfx_cor((GfxRect){ bx + tam[i] * 0.5f - 3.0f, yc + tam[i] * 0.5f + 8.0f, 6.0f, 6.0f }, 0.5f, ar, ag, ab, 1.0f);
      }
      bx += tam[i] + 22.0f;
    }
    // O nome do controle em foco, embaixo da fileira: ninguem adivinha icone.
    if (npZona == NP_TRANSP && !menuAberto) {
      TxtLinha l = txt_linha(TXT_ILHA_SUB_L, rotuloTransporte(npIdx), TX);
      txt_desenhar_alpha(l, cx, yc + 70.0f, 0.62f);
    } }
  y += 104.0f + 70.0f;
  // Acoes: Salvar na biblioteca / Tirar das salvas, Iniciar radio e a Letra
  // (do LRCLIB, lmletra.h). Sem espaco para as tres, a Letra vai para baixo.
  { int salva = ltbib_depois_tem(legacytube_bib(), cur.id);
    const char *rl = letraAberta ? i18n("Esconder letra") : i18n("Letra da música");
    float bx = cx, wl = 88.0f + (float)txt_largura(TXT_ILHA_ITEM, rl);
    bx += ajustes_ui_botao(salva ? i18n("Tirar das salvas") : i18n("Salvar na biblioteca"), "aj_heart", bx, y,
                           npZona == NP_ACOES && npIdx == 0 && !menuAberto) + 16.0f;
    bx += ajustes_ui_botao(lmus_radio_carregando() ? i18n("Carregando…") : i18n("Iniciar rádio"), "aj_radio", bx, y,
                           npZona == NP_ACOES && npIdx == 1 && !menuAberto) + 16.0f;
    acoesQuebra = bx + wl > cx + cw;
    ajustes_ui_botao(rl, "aj_quote", acoesQuebra ? cx : bx, acoesQuebra ? y + 76.0f : y,
                     npZona == NP_ACOES && npIdx == 2 && !menuAberto); }
  // A LETRA, no lugar do "A seguir".
  if (letraAberta) {
    desenharLetra((GfxRect){ px, Y_CONT - 24.0f, painelW, NV_TELA_H - 40.0f - (Y_CONT - 24.0f) }, &cur);
    return;
  }
  // A SEGUIR.
  { GfxRect r = { px, Y_CONT - 24.0f, painelW, NV_TELA_H - 40.0f - (Y_CONT - 24.0f) };
    float ly = r.y + 76.0f, lh = 84.0f, util = r.y + r.h - 20.0f - ly, alvo;
    int vis = (int)(util / lh);
    ajustes_ui_ilha(r, 32.0f, 0);
    ajustes_ui_kicker(i18n("A seguir"), r.x + 32.0f, r.y + 32.0f, 1.0f);
    if (!nSeguir) {
      txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_SUB_L, lmus_radio_carregando() ? i18n("Carregando…") : i18n("Iniciar rádio"),
                                         TX, r.w - 64.0f), r.x + 32.0f, ly + 8.0f, 0.5f);
    }
    alvo = npZona == NP_FILA && npIdx >= vis - 1 ? (float)(npIdx - vis + 2) * lh : 0.0f;
    npRolFila += (alvo - npRolFila) * 0.25f;
    gfx_recorte(r.x, ly - 4.0f, r.w, util + 8.0f);
    for (int i = 0; i < nSeguir; i++) {
      GfxRect ln = { r.x + 14.0f, ly + (float)i * lh - npRolFila, r.w - 28.0f, lh - 6.0f };
      if (ln.y + ln.h < ly - 4.0f) continue;
      if (ln.y > r.y + r.h) break;
      linhaMusica(ln, &aSeguir[i], 0, npZona == NP_FILA && npIdx == i && !menuAberto);
    }
    gfx_sem_recorte(); }
}

void lmusicaui_desenhar(Uint32 agora) {
  if (tocandoAberto) {
    desenharTocando();
  } else {
    ajustes_ui_fundo();
    desenharTopo();
    if (!legacytube_disponivel())
      txt_desenhar_alpha(txt_linha_corta(TXT_ILHA_SUB_L, i18n("Disponível no Android por enquanto."), TX, larg()),
                         x0(), Y_CONT, 0.6f);
    else desenharSecoes();
    desenharMini();
  }
  if (menuAberto) desenharMenu();
  if (teclado_aberto()) teclado_desenhar(agora);
}
