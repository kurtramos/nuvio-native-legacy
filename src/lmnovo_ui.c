// See lmnovo_ui.h. Sizes are the px of the approved drawings times `U`.
#include "lmnovo_ui.h"
#include "ajustes.h"
#include "anim.h"
#include "dados.h"
#include "eqtela.h"
#include "escala.h"
#include "esmaecer.h"
#include "gfx.h"
#include "gpunivel.h"
#include "idioma.h"
#include "idiomacod.h"
#include "ilha.h"
#include "layout.h"
#include "legacytube.h"
#include "lmaddon.h"
#include "lmaddontela.h"
#include "lmcaminho.h"
#include "lmcapa.h"
#include "lmmove.h"
#include "lmcharts.h"
#include "lmclipe.h"
#include "lmcol.h"
#include "lmilha.h"
#include "lmletra.h"
#include "lmnivel.h"
#include "lmpag.h"
#include "lmparavoce.h"
#include "lmstudio_core.h"
#include "lmstudio_lib.h"
#include "lmstudio_ui.h"
#include "lmusica.h"
#include "lmvisual.h"
#include "ltbib.h"
#include "perfiltv.h"
#include "p27.h"
#include "ponteiro.h"
#include "radio.h"
#include "premium_anim.h"
#include "som.h"
#include "someq.h"
#include "teclado.h"
#include "teclavoltar.h"
#include "tex_cache.h"
#include "text.h"
#include "video.h"
#include "ytconta.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

static int cel(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile();
#else
  return 0;
#endif
}
static float laEsc(void) { return cel() ? escala_min(1.75f) * layout_toque_fator() : 1.0f; }
// A page can be drawn in another measure: a preview, or a TV that hangs on its side.
static struct { int on, pe; float w, h; } tela_;
#define LW (tela_.on ? tela_.w : NV_LAYOUT_REAL_W / laEsc())
#define LH (tela_.on ? tela_.h : NV_LAYOUT_REAL_H / laEsc())
#define TOQUE_MIN (120.0f * layout_toque_fator())
#define PK_PARADO 0
#define PK_ITENS 260
static float U = 1.5f;
#define X(v) ((float)(v) * U)

enum { T_INICIO = 0, T_EXPLORA, T_BIBLIO, T_SERV, T_BUSCA, T_TOCA, T_LETRA, T_FILA, T_PAG, T_GRADE, T_CHARTS, T_CLIPE /* the video, whole screen */ };
enum { I_VOLTAR = 1, I_BUSCA, I_ABA /* 3..6 */, I_MINI = 7, I_AJ, I_CAMPO, I_LIMPA,
       I_TOCAR = 12, I_ALEA, I_CORACAO, I_RADIO, I_SEGUIR, I_ARTISTA, I_RENOMEAR, I_APAGAR,
       N_ALEA = 20, N_ANT, N_PLAY, N_PROX, N_REP, N_LETRA, N_FILA, N_CORACAO, N_MAIS, N_BARRA, N_ARTISTA, N_EQ, N_LINHA, N_ETQ,
       N_ESTILO = 100, N_GIRA, N_CAMINHO, N_VOL, S_USAR = 110, S_CANC, S_MOSTRA, S_FICA, S_VOLTA, S_EST = 120, S_MAQ = 130,
       W_LETRA = 140, W_2A, W_NUM, W_ETQ, W_MARCAS, W_VOL, W_GIRA, W_VEL, W_MOVE, R_TV = 150, R_CEL = 155, S_DISCO = 160,
       L_TRAD = 35, L_ROM, L_MENOS, L_MAIS, L_FECHA, L_LINHAS,
       Q_ALEA = 42, Q_SALVA, Q_FAM, Q_DESC, Q_AUTO,
       I_FILTRO = 50, I_HUMOR = 60, B_ORDEM = 70, B_NOVA, B_PERM, B_USB, B_VARRE, B_SERV, B_SAIR, B_CONTA,
       B_FONTE = 180, B_HI = 187, B_SUBIR, B_MENU,
       I_ABA_CH = 200, C_ABRE, C_SALVA, C_TOCAR2, C_ALEA2, C_DENOVO, C_HABRE, N_HIT, C_TODOS, I_ABA_RD, C_CARTAO = 210, C_FONTE = 220, C_PAIS = 230 /* 60 */,
       N_SW_M = 300, N_SW_V, N_CHEIA, N_ENC, N_CANTA, N_FECHA, V_CARD = 310 /* 3 */, V_QUAL = 313, V_SAIR, V_WIFI, E_MENOS = 320, E_MAIS, E_MUSICA, E_OUTRA, E_PRONTO,
       I_TUDO = 80, Q_ATUAL = 190, I_MENU = 900, I_LINHA = 1000, I_GRADE = 100000 };
#define ID(r, i) (I_LINHA * ((r) + 1) + (i))
#define FILEIRAS 24

static int fase, foco;
static int pedeRadio;        // 1 = the radio page, 2 = its station that plays
// Every label goes through i18n() by hand: what is drawn may be a song's title.
#define txt_linha txt_linha_cru
#define txt_linha_corta txt_linha_corta_cru
#define txt_largura txt_largura_cru
#define txt_bloco_corta txt_bloco_corta_cru
static int semAlvo;   // a preview: nothing in it can be touched
#define ponteiro_alvo(...) do { if (!semAlvo) (ponteiro_alvo)(__VA_ARGS__); } while (0)
#include "paginakit.inc"

typedef struct { int t, foco, filtro; char id[300], tit[140]; float rol, h[FILEIRAS]; } Tela;
static Tela tl, pilha[14];
static int nPilha, sair_, focarFoco, sobreV;
static float rolAlvo, rolMax;
static Uint32 okEm, agoraT;
static int okLongo;
static char busca[160];
static int teclaPara; static char listaNome[16];   // the key of the playlist being renamed
               // what the keyboard was opened for
enum { TK_NADA = 0, TK_BUSCA, TK_NOVA, TK_NOME };
static char deOnde[140];                             // "Playing from ..."
static int ordemAZ;
static char pegaId[64]; static int pega = -1;                                // the song of the queue being moved
static LmpFaixa mf; static LmpCartao mc; static int mCtx, mK, ov, focoFora;   // the menu's song or card
enum { CTX_LISTA = 0, CTX_FILA, CTX_TOCANDO, CTX_PROPRIA };
enum { OV_NADA = 0, OV_MENU, OV_CARTAO, OV_LISTAS, OV_ESTILO, OV_MOSTRAR, OV_GIRAR, OV_LER, OV_BIB, OV_PAIS, OV_HIT, OV_PRIMEIRO, OV_ENCAIXE };
static LmpFaixa *guarda; static int nGuarda;         // the songs waiting for a playlist to be chosen
static struct { char id[300]; int alea; } pend;      // a page asked to play before it is here
static struct { int que; char q[300]; LmpFaixa f; Uint32 em; } procura;   // 1 artist, 2 album of a song
#define N_ESP 6
static struct { LmpFaixa f; char lista[16]; } esp[N_ESP]; static int nEsp;   // add-on songs waiting for their pair, each with its playlist

// What each row on the screen shows, for OK and for the menu.
static struct { const LmpCartao *c; const LmpFaixa *f; int n, propria; const char *nome; const LmpPagina *p; } fon[FILEIRAS + 1];
static int naGrade;
static const LmpCartao *grade;

static int animRed(void) { return simples(); }
// The record turns on every box, as in Studio: one small picture is cheap. Only the person's
// own "reduce animations" stops it (animRed is also true on a weak box).
static int discoPara(void) { return pa_nivel() == PA_PARADO; }
static int retr(void) { return tela_.on ? tela_.pe : cel() && (LH > LW * 0.9f || LW < 560.0f * U); }
static float bibX;   // the Library of a TV begins after its column
static float mE(void) { return bibX > 0.0f ? bibX : retr() ? X(20) : X(56) + (cel() || tela_.on ? 0.0f : ajustes_rail_largura_fixa()); }
static float mD(void) { return retr() ? X(20) : X(56); }
static int capaTem(const char *s) { return s && s[0]; }

#include "lmnovo_dados.inc"
#include "lmnovo_base.inc"
#include "lmnovo_telas.inc"
#include "lmnovo_toca.inc"
#include "lmnovo_estilo.inc"
#include "lmnovo_charts.inc"
#include "lmnovo_versao.inc"
#include "lmnovo_acoes.inc"
#include "lmnovo_descanso.inc"
