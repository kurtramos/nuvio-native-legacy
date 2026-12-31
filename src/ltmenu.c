// Ver ltmenu.h.
#include "ltmenu.h"
#include "legacytube.h"
#include "legacytubeui.h"
#include "ltbib.h"
#include "ltcoment.h"
#include "ltplayer.h"
#include "lttexto.h"
#include "ajustes.h"
#include "anim.h"
#include "escala.h"
#include "gfx.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "pausao.h"
#include "player.h"
#include "plrui.h"
#include "ponteiro.h"
#include "premium_anim.h"
#include "rede.h"
#include "seekr.h"
#include "tex_cache.h"
#include "text.h"
#include "video.h"
#include "ytconta.h"
#ifdef NV_TOUCH_UI
#include "rolagemtoque.h"
#endif
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { AB_QUALIDADE, AB_AUDIO, AB_LEGENDAS, AB_VELOCIDADE, AB_CAPITULOS, AB_SEGUIR, AB_COMENTARIOS, AB_MAIS, AB_N };
enum { IT_CARTAO, IT_LINHA, IT_COMENT, IT_TEXTO, IT_AVISO };
enum { AC_NADA, AC_QUAL, AC_AUDIO, AC_LEG, AC_VEL, AC_CAP, AC_SEGUIR, AC_MAIS_COM, AC_DEPOIS, AC_INSCREVER };

#define IT_MAX   120
#define TINTA    18, 19, 22            // texto escuro sobre o foco branco (#121316)

typedef struct {
  int tipo, acao, arg, atual;
  int cru;                             // tit e titulo de video, nome de capitulo ou de canal: sem traducao
  char tit[200];                       // como LtItem.titulo: um titulo russo ou japones parava no meio
  char sub[112], curto[64];            // curto: o apoio do cartao quando o inteiro nao cabe. Ja traduzidos (as vezes so o canal)
  const char *corpo;                   // comentario / descricao (memoria estavel)
  const char *icone;
  const LtpComent *com;
} Item;

static Item itens[IT_MAX];
static int nItens;
static float itX[IT_MAX], itY[IT_MAX], itW[IT_MAX], itH[IT_MAX], conteudoH;

static struct {
  int aberto, dePausa, aba, zona, foco[AB_N], pedido;
  int dedo;                            // o ultimo gesto foi do dedo: nada de foco de controle
  float entra, rol[AB_N], abaRol, focoT;
  float corre;                         // quanto do item em foco ja correu, quando ele e mais alto que a area
  int focoChave;
  char id[24];
} m;

// --- dados em fundo: os votos (os comentarios moram em ltcoment.c) -----------
static pthread_mutex_t trava = PTHREAD_MUTEX_INITIALIZER;
static struct { int estado, ger; long long likes, dislikes; char id[24]; } votos;

typedef struct { char id[24]; int ger; } PedVoto;
static void *fioVotos(void *a) {
  PedVoto *p = a;
  char url[160], *json;
  long long l = -1, d = -1;
  int ok;
  // So o ID do video vai para o Return YouTube Dislike (o ajuste avisa).
  snprintf(url, sizeof url, "https://returnyoutubedislikeapi.com/votes?videoId=%s", p->id);
  json = rede_baixar(url, 8);
  ok = ltp_ler_votos(json, &l, &d);
  pthread_mutex_lock(&trava);
  if (p->ger == votos.ger && !strcmp(p->id, votos.id)) {
    votos.estado = ok ? 2 : -1;
    if (ok) { votos.likes = l; votos.dislikes = d; }
  }
  pthread_mutex_unlock(&trava);
  free(json); free(p);
  return NULL;
}

// O video mudou: o que era do anterior sai e os pedidos vao de novo.
static void dadosDoVideo(const char *id) {
  pthread_t t;
  PedVoto *p = NULL;
  int votar = ajustes_lt_dislike();
  ltcom_video(id);
  pthread_mutex_lock(&trava);
  if (!strcmp(votos.id, id) && (votos.estado || !votar)) { pthread_mutex_unlock(&trava); return; }
  votos.ger++; votos.estado = 0; votos.likes = votos.dislikes = -1;
  snprintf(votos.id, sizeof votos.id, "%s", id);
  if (votar && (p = calloc(1, sizeof *p)) != NULL) { snprintf(p->id, sizeof p->id, "%s", id); p->ger = votos.ger; votos.estado = 1; }
  pthread_mutex_unlock(&trava);
  if (p) {
    if (pthread_create(&t, NULL, fioVotos, p) != 0) free(p);
    else pthread_detach(t);
  }
}

// --- abrir / fechar ---------------------------------------------------------------
int ltmenu_disponivel(void) { return legacytube_tocando(); }
int ltmenu_aberto(void) { return m.aberto; }
int ltmenu_pedido(void) { int p = m.pedido; m.pedido = LTM_NADA; return p; }

static void montar(void);
static void irAba(int a);
_Static_assert(AB_QUALIDADE == LTM_AB_QUALIDADE && AB_LEGENDAS == LTM_AB_LEGENDAS && AB_VELOCIDADE == LTM_AB_VELOCIDADE, "abas de ltmenu.h");

// A pagina do video (legacytubeui.c) abre o menu direto numa aba.
void ltmenu_abrir_em(int aba) {
  ltmenu_abrir(0);
  if (m.aberto && aba >= 0 && aba < AB_N) irAba(aba);
}
void ltmenu_abrir(int dePausa) {
  const LtItem *it;
  if (!ltmenu_disponivel()) return;
  it = legacytube_item_atual();
  m.aberto = 1; m.dePausa = dePausa ? 1 : 0; m.pedido = LTM_NADA;
  m.aba = AB_QUALIDADE; m.zona = 1; m.abaRol = m.corre = 0.0f; m.dedo = layout_modo_mobile();
  for (int i = 0; i < AB_N; i++) { m.foco[i] = 0; m.rol[i] = 0.0f; }
  if (pa_nivel() == PA_PARADO) m.entra = 1.0f;
  snprintf(m.id, sizeof m.id, "%s", it->id);
  dadosDoVideo(it->id);
  // So pede a lista de novo quando ela falta (vazia, com erro ou de outro
  // video): pedir esvazia o "A seguir" da pagina e a reproducao automatica.
  if (it->id[0]) legacytube_relacionados_garantir(it->id);
  // O foco comeca no que esta valendo (a qualidade que toca).
  montar();
  for (int i = 0; i < nItens; i++) if (itens[i].atual) { m.foco[AB_QUALIDADE] = i; break; }
  printf("[legacytube] menu do player aberto (%s)\n", dePausa ? "pausa" : "menu");
  fflush(stdout);
}

void ltmenu_fechar(void) {
  if (!m.aberto) return;
  m.aberto = 0;
  m.pedido = m.dePausa ? LTM_RETOMAR : LTM_FECHOU;
}

// --- os itens de cada aba ---------------------------------------------------------
static Item *novo(int tipo, int acao, int arg) {
  Item *it;
  if (nItens >= IT_MAX) return NULL;
  it = &itens[nItens++];
  memset(it, 0, sizeof *it);
  it->tipo = tipo; it->acao = acao; it->arg = arg;
  return it;
}

static const char *nomeTipoAudio(const char *t) {
  if (!strcmp(t, "original")) return i18n("Original");
  if (!strcmp(t, "dublado")) return i18n("Dublado");
  if (!strcmp(t, "auto")) return i18n("Dublagem automática");
  if (!strcmp(t, "descritivo")) return i18n("Audiodescrição");
  return "";
}

static void montar(void) {
  const LtpInfo *in = legacytube_info();
  const LtItem *vid = legacytube_item_atual();
  Item *it;
  nItens = 0;
  switch (m.aba) {
    case AB_QUALIDADE: {
      int escolha = legacytube_escolha_itag(), k = ltp_qual_atual(in);
      char agora[24] = "";
      if (k >= 0) ltp_qual_rotulo(&in->q[k], agora, sizeof agora);
      if ((it = novo(IT_CARTAO, AC_QUAL, 0)) != NULL) {
        snprintf(it->tit, sizeof it->tit, "%s", i18n("Automática"));
        if (escolha == 0 && agora[0]) {
          snprintf(it->sub, sizeof it->sub, "%s \xc2\xb7 %s", i18n("Máx. suportada"), agora);
          snprintf(it->curto, sizeof it->curto, "%s", agora);
        } else snprintf(it->sub, sizeof it->sub, "%s", i18n("Máx. suportada"));
        it->atual = escolha == 0;
      }
      for (int i = 0; i < in->nq; i++) {
        const LtpQual *q = &in->q[i];
        char base[80], taxa[24] = "";
        if (!(it = novo(IT_CARTAO, AC_QUAL, q->itag))) break;
        ltp_qual_rotulo(q, it->tit, sizeof it->tit);
        if (q->kbps >= 1000) snprintf(taxa, sizeof taxa, " \xc2\xb7 %.1f Mbps", q->kbps / 1000.0);
        else if (q->kbps > 0) snprintf(taxa, sizeof taxa, " \xc2\xb7 %d kbps", q->kbps);
        if (q->altura <= 480) snprintf(base, sizeof base, "%s%s", q->codec[0] ? q->codec : i18n("Economia de dados"), taxa);
        else snprintf(base, sizeof base, "%s%s%s", q->altura >= 2160 ? "4K \xc2\xb7 " : "", q->codec, taxa);
        if (q->itag == in->atualItag) {
          snprintf(it->sub, sizeof it->sub, "%s \xc2\xb7 %s", base, i18n("Atual"));
          snprintf(it->curto, sizeof it->curto, "%s%s%s", q->codec, q->codec[0] ? " \xc2\xb7 " : "", i18n("Atual"));
        } else {
          snprintf(it->sub, sizeof it->sub, "%s", base);
          snprintf(it->curto, sizeof it->curto, "%s", q->codec);
        }
        it->atual = escolha != 0 && q->itag == escolha;
      }
      break;
    }
    case AB_AUDIO:
      if (in->na < 1) {
        if ((it = novo(IT_AVISO, AC_NADA, 0)) != NULL) snprintf(it->tit, sizeof it->tit, "%s", i18n("Este vídeo tem uma faixa de áudio só."));
        break;
      }
      for (int i = 0; i < in->na; i++) {
        const LtpAudio *au = &in->a[i];
        const char *tp = nomeTipoAudio(au->tipo);
        char extra[64] = "";
        if (!(it = novo(IT_LINHA, AC_AUDIO, i))) break;
        snprintf(it->tit, sizeof it->tit, "%s", au->nome);
        if (au->codec[0] && au->kbps > 0) snprintf(extra, sizeof extra, "%s \xc2\xb7 %d kbps", au->codec, au->kbps);
        else if (au->codec[0]) snprintf(extra, sizeof extra, "%s", au->codec);
        else if (au->kbps > 0) snprintf(extra, sizeof extra, "%d kbps", au->kbps);
        if (tp[0] && extra[0]) snprintf(it->sub, sizeof it->sub, "%s \xc2\xb7 %s", tp, extra);
        else snprintf(it->sub, sizeof it->sub, "%s", extra[0] ? extra : tp);
        it->atual = !strcmp(au->id, in->audioAtual);
        it->icone = "aj_audio-lines";
      }
      break;
    case AB_LEGENDAS: {
      int n = video_n_legenda(), atual = video_legenda_atual();
      if ((it = novo(IT_LINHA, AC_LEG, -1)) != NULL) {
        snprintf(it->tit, sizeof it->tit, "%s", i18n("Desligada"));
        it->atual = atual < 0; it->icone = "aj_captions";
      }
      for (int i = 0; i < n; i++) {
        const VideoFaixa *f = video_legenda(i);
        if (!f || !(it = novo(IT_LINHA, AC_LEG, i))) continue;
        snprintf(it->tit, sizeof it->tit, "%s", f->rotulo[0] ? f->rotulo : f->idioma);
        snprintf(it->sub, sizeof it->sub, "%s", f->idioma);
        it->atual = atual == i; it->icone = "aj_captions";
      }
      break;
    }
    case AB_VELOCIDADE: {
      int k = ltp_vel_indice(video_velocidade_atual());
      for (int i = 0; i < LTP_VEL_N; i++) {
        if (!(it = novo(IT_CARTAO, AC_VEL, i))) break;
        { int c = LTP_VEL[i];   // "0.25x", "0.5x", "1x", "1.75x"
          if (c % 100 == 0) snprintf(it->tit, sizeof it->tit, "%dx", c / 100);
          else if (c % 10 == 0) snprintf(it->tit, sizeof it->tit, "%d.%dx", c / 100, (c % 100) / 10);
          else snprintf(it->tit, sizeof it->tit, "%d.%02dx", c / 100, c % 100); }
        plrui_decimal(it->tit);
        if (LTP_VEL[i] == 100) snprintf(it->sub, sizeof it->sub, "%s", i18n("Normal"));
        it->atual = i == k;
      }
      break;
    }
    case AB_CAPITULOS: {
      int k = ltp_capitulo_em(in->c, in->nc, video_pos());
      if (in->nc < 2) {
        if ((it = novo(IT_AVISO, AC_NADA, 0)) != NULL) snprintf(it->tit, sizeof it->tit, "%s", i18n("Este vídeo não tem capítulos."));
        break;
      }
      for (int i = 0; i < in->nc; i++) {
        if (!(it = novo(IT_LINHA, AC_CAP, i))) break;
        it->cru = 1;
        if (in->c[i].nome[0]) snprintf(it->tit, sizeof it->tit, "%s", in->c[i].nome);
        else snprintf(it->tit, sizeof it->tit, i18n("Capítulo %d"), i + 1);
        plrui_tempo(it->sub, sizeof it->sub, in->c[i].t);
        it->atual = i == k;
      }
      break;
    }
    case AB_SEGUIR: {
      static LtItem rel[24];
      int est = legacytube_estado_slot(LT_SLOT_RELAC);
      int nRel = legacytubeui_a_seguir(rel, 24);   // os filtros da pagina: o 1o e o da reproducao automatica
      if (!nRel) {
        if ((it = novo(IT_AVISO, AC_NADA, 0)) != NULL)
          snprintf(it->tit, sizeof it->tit, "%s", i18n(est == LT_CARREGANDO ? "Carregando…" : "Sem vídeos a seguir."));
      } else {
        for (int k = 0; k < nRel; k++) {
          const LtItem *v = &rel[k];
          char dur[24] = "";
          if (!(it = novo(IT_LINHA, AC_SEGUIR, k))) break;
          snprintf(it->tit, sizeof it->tit, "%s", v->titulo);
          it->cru = 1;
          if (v->duracao > 0) plrui_tempo(dur, sizeof dur, (double)v->duracao);
          snprintf(it->sub, sizeof it->sub, "%s%s%s", v->canal, (v->canal[0] && dur[0]) ? " \xc2\xb7 " : "", dur);
          it->icone = "play";
        }
      }
      break;
    }
    case AB_COMENTARIOS: {
      LtcEstado com;
      ltcom_estado(&com);
      if (com.desligados && com.n == 0) {
        if ((it = novo(IT_AVISO, AC_NADA, 0)) != NULL) snprintf(it->tit, sizeof it->tit, "%s", i18n("Comentários desativados neste vídeo."));
      } else if (com.estado == 1 || com.estado == 0) {
        if ((it = novo(IT_AVISO, AC_NADA, 0)) != NULL) snprintf(it->tit, sizeof it->tit, "%s", i18n("Carregando…"));
      } else if (com.estado < 0) {
        if ((it = novo(IT_AVISO, AC_NADA, 0)) != NULL) snprintf(it->tit, sizeof it->tit, "%s", i18n("Não deu para carregar"));
      } else {
        for (int i = 0; i < com.n; i++) {
          if (!(it = novo(IT_COMENT, AC_NADA, i))) break;
          it->com = ltcom_item(i);
        }
        if (com.mais && (it = novo(IT_LINHA, AC_MAIS_COM, 0)) != NULL) {
          snprintf(it->tit, sizeof it->tit, "%s", com.carregando ? i18n("Carregando…") : i18n("Carregar mais"));
          it->icone = "aj_chevrons-down";
        }
      }
      break;
    }
    default: {   // MAIS
      long long l = in->likes, d = -1;
      char a[24], b[24];
      pthread_mutex_lock(&trava);
      if (votos.estado == 2 && !strcmp(votos.id, vid->id)) { if (l < 0) l = votos.likes; d = votos.dislikes; }
      pthread_mutex_unlock(&trava);
      ltp_numero_curto(l, a, sizeof a);
      ltp_numero_curto(d, b, sizeof b);
      if (a[0] && (it = novo(IT_CARTAO, AC_NADA, 0)) != NULL) {
        snprintf(it->tit, sizeof it->tit, "%s", a); it->icone = "aj_thumbs-up";
      }
      if (ajustes_lt_dislike() && b[0] && (it = novo(IT_CARTAO, AC_NADA, 0)) != NULL) {
        snprintf(it->tit, sizeof it->tit, "%s", b); it->icone = "aj_thumbs-down";
        snprintf(it->sub, sizeof it->sub, "Return YouTube Dislike");
      }
      if ((it = novo(IT_CARTAO, AC_DEPOIS, 0)) != NULL) {
        int tem = ltbib_depois_tem(legacytube_bib(), vid->id);
        snprintf(it->tit, sizeof it->tit, "%s", i18n("Assistir depois"));
        if (tem) snprintf(it->sub, sizeof it->sub, "%s", i18n("Salvo"));
        it->icone = tem ? "aj_check" : "aj_bookmark"; it->atual = tem;
      }
      if (vid->canalUrl[0] && (it = novo(IT_CARTAO, AC_INSCREVER, 0)) != NULL) {
        int insc = ltbib_sub_tem(legacytube_bib(), vid->canalUrl);
        char n[24];
        snprintf(it->tit, sizeof it->tit, "%s", vid->canal[0] ? vid->canal : i18n("Canal"));
        it->cru = 1;
        ltp_numero_curto(in->inscritos, n, sizeof n);
        if (n[0]) snprintf(it->sub, sizeof it->sub, i18n("%s inscritos"), n);
        else snprintf(it->sub, sizeof it->sub, "%s", insc ? i18n("Cancelar inscrição") : i18n("Inscrever-se"));
        it->icone = insc ? "aj_check" : "aj_bell"; it->atual = insc;
      }
      if (in->descricao[0] && (it = novo(IT_TEXTO, AC_NADA, 0)) != NULL) {
        snprintf(it->tit, sizeof it->tit, "%s", i18n("Descrição"));
        it->corpo = in->descricao;
      }
      break;
    }
  }
  if (m.foco[m.aba] >= nItens) m.foco[m.aba] = nItens > 0 ? nItens - 1 : 0;
}

// --- acoes ----------------------------------------------------------------------
static void avisoTroca(const char *rot) {
  char t[96];
  snprintf(t, sizeof t, i18n("Trocando para %s…"), rot);
  // Na pagina do video o player nao desenha: o aviso vai para a ilha do app.
  if (player_mini_pagina_ativo()) ilha_avisar("legacytube", ILHA_INFO, "aj_video", t, 2200u, 0);
  else player_toast_ex(t, 2200, "aj_video", PLR_TOM_INFO);
}

static void ativar(int i) {
  const LtpInfo *in = legacytube_info();
  const LtItem *vid = legacytube_item_atual();
  Item *it;
  if (i < 0 || i >= nItens) return;
  it = &itens[i];
  switch (it->acao) {
    case AC_QUAL:
      if (legacytube_trocando()) return;
      if (it->arg == legacytube_escolha_itag() && (it->arg != 0 || in->atualItag == in->autoItag)) return;
      if (legacytube_trocar(it->arg, NULL)) avisoTroca(it->tit);
      break;
    case AC_AUDIO:
      if (legacytube_trocando() || it->arg < 0 || it->arg >= in->na || it->atual) return;
      if (legacytube_trocar(-1, in->a[it->arg].id)) avisoTroca(in->a[it->arg].nome);
      break;
    case AC_LEG: video_escolher_legenda(it->arg); break;
    case AC_VEL:
      if (it->arg >= 0 && it->arg < LTP_VEL_N && video_velocidade_suportada()) video_velocidade(LTP_VEL[it->arg]);
      break;
    case AC_CAP:
      if (it->arg >= 0 && it->arg < in->nc) {
        video_buscar(in->c[it->arg].t);
        ltmenu_fechar();
        m.pedido = LTM_RETOMAR;   // pular de capitulo e assistir dali
      }
      break;
    case AC_SEGUIR: {
      static LtItem rel[24];
      int nRel = legacytubeui_a_seguir(rel, 24);
      if (it->arg >= 0 && it->arg < nRel) {
        LtItem alvo = rel[it->arg];
        // Pela pagina do video (legacytubeui.c): ela passa a ser a do escolhido.
        ltmenu_fechar();
        legacytubeui_tocar_item(&alvo);
      }
      break;
    }
    case AC_MAIS_COM: ltcom_mais(); break;
    case AC_DEPOIS:
      ltbib_depois_alternar(legacytube_bib(), LT_VIDEOS, vid, (long long)time(NULL));
      legacytube_bib_gravar();
      break;
    case AC_INSCREVER: {
      int antes = ltbib_sub_tem(legacytube_bib(), vid->canalUrl);
      int depois = ltbib_sub_alternar(legacytube_bib(), vid->canalUrl, vid->canal, vid->avatar);
      legacytube_bib_gravar();
      if (antes != depois) ytconta_inscricao(vid->canalUrl, vid->canal, vid->avatar, depois);
      break;
    }
    default: break;
  }
}

// --- geometria ---------------------------------------------------------------------
typedef struct {
  float e, W, H, sx, sy, sw, sh, pad, topo, tabY, tabH, cx, cy, cw, ch;
  float cardW, cardH, gap, linhaH, comY, comH;
  int mobile, baixa, linhasCom;
} Geo;

static int fraco(void) { return legacytube_info()->fraco || ajustes_lt_fraco() == 1 || pa_nivel() != PA_RICO; }

// A ESCALA. Na TV, o Tamanho da interface. No toque, nunca menos que a da pagina
// do video (legacytubeui.c, pagEsc): o mesmo texto FISICO, 1,3x no carro e no
// tablet e 1,8x no celular. A folha media e desenhava em 1x: a letra saia com a
// metade do tamanho e as abas menores que um dedo.
static float escMenu(void) {
  float w = NV_LAYOUT_REAL_W, h = NV_LAYOUT_REAL_H, u = gfx_escala_ui(), piso;
  if (!layout_modo_mobile()) return u;
  piso = (h > w ? h >= w * 1.74f : w >= 2100.0f) ? 1.8f : 1.3f;
  return u > piso ? u : piso;
}

// Ate onde a folha sobe na pagina do video em pe (px da tela real; 0 = livre).
static float tetoReal;
void ltmenu_teto(float y) { tetoReal = y; }

static Geo geo(void) {
  Geo g;
  int retrato;
  memset(&g, 0, sizeof g);
  g.e = escMenu();
  g.W = NV_LAYOUT_REAL_W / g.e; g.H = NV_LAYOUT_REAL_H / g.e;
  g.mobile = layout_modo_mobile();
  retrato = g.H > g.W;
  g.baixa = g.mobile && g.H < 700.0f;   // celular deitado: o cabecalho em duas linhas
  g.pad = !g.mobile ? 48.0f : retrato ? 26.0f : g.baixa ? 54.0f : 36.0f;   // 54: longe da camera
  g.sw = g.W - (g.mobile ? 0.0f : 112.0f);
  if (g.sw > 1760.0f) g.sw = 1760.0f;
  g.sx = (g.W - g.sw) * 0.5f;
  if (!g.mobile) g.sh = retrato ? g.H * 0.74f : fminf(g.H * 0.64f, 700.0f);
  else if (!retrato) g.sh = g.H * (g.baixa ? 0.92f : 0.80f);
  else {
    g.sh = g.H * 0.74f;
    // Na pagina do video a folha comeca embaixo da caixa: ele segue a vista.
    if (tetoReal > 0.0f && player_mini_pagina_ativo()) g.sh = fmaxf(g.H - tetoReal / g.e, g.H * 0.60f);
  }
  if (g.sh < 420.0f) g.sh = fminf(g.H, 420.0f);
  g.sy = g.H - g.sh * pa_saida(m.entra);
  g.topo = g.sy + (g.mobile ? 24.0f : g.pad * 0.8f);
  g.tabH = g.mobile ? fminf(132.0f / g.e, 78.0f) : 60.0f;
  g.tabY = g.topo + (g.baixa ? 94.0f : 132.0f);
  g.cx = g.sx + g.pad;
  g.cw = g.sw - 2.0f * g.pad;
  g.cy = g.tabY + g.tabH + 22.0f;
  g.ch = g.sy + g.sh - g.cy - fminf(g.pad, 48.0f) * 0.6f;
  if (g.ch < 120.0f) g.ch = 120.0f;
  g.gap = 18.0f;
  g.cardW = 236.0f;
  g.cardH = g.mobile ? 104.0f : 112.0f;
  // Celular estreito: dois cartoes por linha, sempre.
  if (g.cw < 2.0f * g.cardW + g.gap) g.cardW = (g.cw - g.gap) * 0.5f;
  g.linhaH = 84.0f;
  // Comentario: na TV, tres linhas em altura fixa; no toque, a altura do texto
  // (ate seis linhas) e, na folha estreita, os numeros embaixo do nome.
  g.linhasCom = g.mobile ? 6 : retrato ? 4 : 3;
  g.comY = 56.0f + (g.mobile && g.cw < 800.0f ? 28.0f : 0.0f);
  g.comH = 64.0f + 30.0f * (float)g.linhasCom;
  return g;
}

// O texto de um item corrido, na largura dele sem o crescer do foco: a quebra
// das linhas nao muda enquanto o cartao anima.
#define CORPO_LD 30.0f
static float corpoW(const Geo *g) { return g->cw - 44.0f; }
static int corpoLinhas(const Geo *g, const Item *it) {
  if (it->tipo == IT_TEXTO) return LTTX_LINHAS;   // a descricao inteira: rola com o dedo e com o controle (correItem)
  return g->linhasCom;
}

// Posicao de cada item no conteudo (y relativo ao topo da area).
static void dispor(const Geo *g) {
  float x = 0.0f, y = 0.0f, linhaFim = 0.0f;
  int cols = (int)((g->cw + g->gap) / (g->cardW + g->gap));
  float cw;
  if (cols < 1) cols = 1;
  cw = (g->cw - g->gap * (float)(cols - 1)) / (float)cols;
  if (cw > g->cardW * 1.25f) cw = g->cardW;
  for (int i = 0; i < nItens; i++) {
    Item *it = &itens[i];
    if (it->tipo == IT_CARTAO) {
      if (x > 0.0f && x + cw > g->cw + 0.5f) { x = 0.0f; y = linhaFim + g->gap; }
      itX[i] = x; itY[i] = y; itW[i] = cw; itH[i] = g->cardH;
      x += cw + g->gap;
      linhaFim = y + g->cardH;
      continue;
    }
    if (x > 0.0f) { x = 0.0f; y = linhaFim + g->gap; }
    itX[i] = 0.0f; itY[i] = y; itW[i] = g->cw;
    switch (it->tipo) {
      case IT_COMENT: {
        int n = !g->mobile ? 0 : it->com ? lttexto_linhas(TXT_ILHA_TEXTO, it->com->texto, corpoW(g)) : 1;
        itH[i] = n ? g->comY + CORPO_LD * (float)(n < g->linhasCom ? n : g->linhasCom) + 14.0f : g->comH;
        break;
      }
      case IT_TEXTO: {
        float h = lttexto(TXT_ILHA_TEXTO, it->corpo, 0, 0, 0, 0, 0, corpoW(g), CORPO_LD, 0.0f, corpoLinhas(g, it));
        itH[i] = 64.0f + (h > CORPO_LD ? h : CORPO_LD);
        break;
      }
      case IT_AVISO: itH[i] = 72.0f; break;
      default: itH[i] = g->linhaH; break;
    }
    y += itH[i] + (it->tipo == IT_COMENT ? 12.0f : 10.0f);
    linhaFim = y;
  }
  conteudoH = (x > 0.0f ? linhaFim : y);
}

// --- foco e teclas -----------------------------------------------------------------
static int focavel(int i) { return i >= 0 && i < nItens && itens[i].tipo != IT_AVISO; }

// O vizinho acima (dir < 0) ou abaixo: a linha mais perto, e nela o mais perto no x.
static int vizinho(int i, int dir) {
  int melhor = -1;
  float my = 0.0f, mx = 1e9f, cxi = itX[i] + itW[i] * 0.5f;
  for (int j = 0; j < nItens; j++) {
    if (j == i || !focavel(j)) continue;
    if (dir < 0 ? itY[j] >= itY[i] - 0.5f : itY[j] <= itY[i] + 0.5f) continue;
    { float dy = fabsf(itY[j] - itY[i]), dx = fabsf(itX[j] + itW[j] * 0.5f - cxi);
      if (melhor < 0 || dy < my - 0.5f || (fabsf(dy - my) <= 0.5f && dx < mx)) { melhor = j; my = dy; mx = dx; } }
  }
  return melhor;
}

#ifdef NV_TOUCH_UI
static ToqueRolagem toq, toqAbas;
#endif
static int rolagemLivre(void) {
#ifdef NV_TOUCH_UI
  return toquerol_livre(&toq);
#else
  return 0;
#endif
}
static int abasLivres(void) {
#ifdef NV_TOUCH_UI
  return toquerol_livre(&toqAbas);
#else
  return 0;
#endif
}
static void soltarRolagem(void) {
#ifdef NV_TOUCH_UI
  toquerol_limpar(&toq); toquerol_limpar(&toqAbas);
#endif
}

// O ITEM MAIS ALTO QUE A AREA (a descricao): com o controle, BAIXO e CIMA correm o texto dele
// antes de passar ao vizinho. So a primeira tela aparecia, e o resto nunca.
static float sobraItem(const Geo *g, int i) { return fmaxf(0.0f, itH[i] - (g->ch - 16.0f)); }
static int correItem(const Geo *g, int i, int dir) {
  float sobra = sobraItem(g, i), antes = anim_clamp(m.corre, 0.0f, sobra), n = antes + (float)dir * g->ch * 0.6f;
  // O restinho vai junto: um toque que so anda uma linha parece que nao pegou.
  m.corre = n < g->ch * 0.15f && dir < 0 ? 0.0f : n > sobra - g->ch * 0.15f && dir > 0 ? sobra : n;
  return fabsf(m.corre - antes) > 0.5f;
}

static void irAba(int a) {
  if (a < 0 || a >= AB_N || a == m.aba) return;
  m.aba = a; m.corre = 0.0f;
  soltarRolagem();
  if (a == AB_COMENTARIOS) { LtcEstado com; ltcom_estado(&com); if (com.estado == LTCOM_ERRO) ltcom_mais(); }
  montar();
  // Abas de escolha, na primeira visita: o foco no que vale agora.
  if (m.foco[a] == 0)
    for (int i = 0; i < nItens; i++) if (itens[i].atual) { m.foco[a] = i; break; }
}

static int algumFocavel(void) {
  for (int i = 0; i < nItens; i++) if (focavel(i)) return 1;
  return 0;
}

int ltmenu_evento(const SDL_Event *e) {
  SDL_Keycode k;
  Geo g;
  if (!m.aberto) return 0;
  if (e->type != SDL_KEYDOWN) return 1;
  k = e->key.keysym.sym;
  soltarRolagem();
  m.dedo = 0;
  g = geo();
  montar();
  { float ant = gfx_escala();   // mede como o desenho mede
    gfx_escala_sair(g.e);
    dispor(&g);
    gfx_escala_sair(ant); }
  // A tecla Menu ainda afundada e a que o abriu: a repeticao dela nao o fecha.
  if (e->key.repeat && (k == SDLK_MENU || k == SDLK_APPLICATION || k == SDLK_F10)) return 1;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE || k == SDLK_MENU ||
      k == SDLK_APPLICATION || k == SDLK_F10) {
    ltmenu_fechar();
    return 1;
  }
  if (k == SDLK_PAUSE || k == SDLK_AUDIOPLAY) { m.pedido = LTM_ALTERNAR; return 1; }
  if (m.zona == 0) {
    if (k == SDLK_LEFT) irAba(m.aba - 1);
    else if (k == SDLK_RIGHT) irAba(m.aba + 1);
    else if ((k == SDLK_DOWN || k == SDLK_RETURN || k == SDLK_KP_ENTER) && algumFocavel()) {
      m.zona = 1;
      if (!focavel(m.foco[m.aba])) for (int i = 0; i < nItens; i++) if (focavel(i)) { m.foco[m.aba] = i; break; }
    }
    return 1;
  }
  {
    int i = m.foco[m.aba], j = -1;
    if (!focavel(i)) { m.zona = 0; return 1; }
    if (k == SDLK_LEFT || k == SDLK_RIGHT) {
      int d = k == SDLK_LEFT ? -1 : 1;
      if (focavel(i + d) && fabsf(itY[i + d] - itY[i]) < 0.5f) j = i + d;
    } else if (k == SDLK_UP) {
      if (correItem(&g, i, -1)) return 1;
      j = vizinho(i, -1);
      if (j < 0) { m.zona = 0; return 1; }
    } else if (k == SDLK_DOWN) {
      if (correItem(&g, i, 1)) return 1;
      j = vizinho(i, 1);
      // A ultima pagina de comentarios: descer no fim pede a proxima.
      if (j < 0 && m.aba == AB_COMENTARIOS) ltcom_mais();
    } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
      if (!e->key.repeat) ativar(i);
      return 1;
    }
    // Subir para um item alto cai no fim dele.
    if (j >= 0) { m.foco[m.aba] = j; m.focoT = 0.0f; m.corre = k == SDLK_UP ? sobraItem(&g, j) : 0.0f; }
  }
  return 1;
}

void ltmenu_atualizar(float dt, Uint32 agora) {
  float alvo = m.aberto ? 1.0f : 0.0f;
  (void)agora;
  if (m.aberto && !ltmenu_disponivel()) {   // o video acabou ou o player fechou
    m.aberto = 0; m.pedido = LTM_NADA; m.entra = 0.0f;
    return;
  }
  if (m.aberto) {
    const LtItem *it = legacytube_item_atual();
    pausao_activity();   // o painel de pausa nao sobe por cima do menu
    if (strcmp(it->id, m.id)) {   // o "A seguir" trocou o video com o menu aberto
      snprintf(m.id, sizeof m.id, "%s", it->id);
      m.corre = 0.0f;
      dadosDoVideo(it->id);
    }
  }
  if (pa_nivel() == PA_PARADO) m.entra = alvo;
  else m.entra = anim_rampa(m.entra, alvo, dt, m.aberto ? 240.0f : 180.0f);
  m.focoT = anim_mola(m.focoT, 1.0f, dt, 22.0f);
}

// --- ponteiro ---------------------------------------------------------------------
static void ptrFechar(int a, int b) { (void)a; (void)b; ltmenu_fechar(); }
static void ptrAbaFoco(int a, int b) { (void)b; m.zona = 0; irAba(a); }
static void ptrAbaAtivar(int a, int b) { (void)b; m.zona = 0; m.dedo = layout_modo_mobile(); irAba(a); }
static void ptrItemFoco(int a, int b) { (void)b; if (focavel(a)) { m.zona = 1; if (m.foco[m.aba] != a) m.focoT = m.corre = 0.0f; m.foco[m.aba] = a; } }
static void ptrItemAtivar(int a, int b) {
  (void)b;
  if (!focavel(a)) return;
  if (m.foco[m.aba] != a) m.corre = 0.0f;
  m.zona = 1; m.foco[m.aba] = a;
  m.dedo = layout_modo_mobile();
#ifdef NV_TOUCH_UI
  if (m.dedo) toq.livre = 1;   // a lista fica onde estava, nao vai atras do foco
#endif
  ativar(a);
}
#ifdef NV_TOUCH_UI
static int ptrRolar(const PonteiroRolagem *e) {
  if (e->fase == PONT_ROL_INICIO) return toquerol_evento(&toqAbas, e) || toquerol_evento(&toq, e);
  return e->eixoY ? toquerol_evento(&toq, e) : toquerol_evento(&toqAbas, e);
}
#endif

// --- desenho ----------------------------------------------------------------------
static const char *nomeAba(int a, char *buf, size_t n) {
  switch (a) {
    case AB_QUALIDADE: return i18n("Qualidade");
    case AB_AUDIO: return i18n("Áudio");
    case AB_LEGENDAS: return i18n("Legendas");
    case AB_VELOCIDADE: return i18n("Velocidade");
    case AB_CAPITULOS: return i18n("Capítulos");
    case AB_SEGUIR: return i18n("A seguir");
    case AB_COMENTARIOS: {
      char c[24] = "";
      LtcEstado com;
      ltcom_estado(&com);
      if (com.estado == LTCOM_PRONTO && com.total > 0) ltp_numero_curto(com.total, c, sizeof c);
      if (!c[0]) return i18n("Comentários");
      snprintf(buf, n, "%s %s", i18n("Comentários"), c);
      return buf;
    }
    default: return i18n("Mais");
  }
}

static GfxRect escalado(GfxRect r, float s) {
  return (GfxRect){ r.x - r.w * (s - 1.0f) * 0.5f, r.y - r.h * (s - 1.0f) * 0.5f, r.w * s, r.h * s };
}

static void desenharItem(const Geo *g, int i, float y0, float a) {
  const Item *it = &itens[i];
  int foco = m.zona == 1 && m.foco[m.aba] == i && focavel(i) && !m.dedo;
  GfxRect r = { g->cx + itX[i], y0 + itY[i], itW[i], itH[i] };
  int tr = foco ? 18 : 243, tg = foco ? 19 : 242, tb = foco ? 22 : 239;
  float raio = (it->tipo == IT_CARTAO ? 18.0f : 16.0f);
  float tx, tw;
  if (it->tipo == IT_AVISO) {
    TxtLinha l = txt_linha_corta(TXT_G23B, it->tit, 243, 242, 239, 160, r.w);
    txt_desenhar_alpha(l, r.x, r.y + (r.h - l.h) * 0.5f, a);
    return;
  }
  // O item mais alto que a area nao cresce: 4% de uma descricao longa jogava o comeco dela para fora.
  if (foco && !fraco() && sobraItem(g, i) <= 0.0f) r = escalado(r, 1.0f + 0.04f * pa_saida(m.focoT));
  // Fundo: foco branco; o que vale agora com um tom azul; o resto, vidro leve.
  if (foco) gfx_cor(r, raio / r.h, 0.953f, 0.949f, 0.937f, a);
  else if (it->atual) gfx_cor(r, raio / r.h, 0.36f, 0.55f, 1.0f, 0.22f * a);
  else gfx_cor(r, raio / r.h, 1.0f, 1.0f, 1.0f, 0.07f * a);
  if (it->atual && !foco) gfx_anel(r, raio / r.h, 2.0f, 0.55f, 0.70f, 1.0f, 0.55f * a);
  tx = r.x + 22.0f; tw = r.w - 44.0f;
  switch (it->tipo) {
    case IT_CARTAO: {
      float y = r.y + 18.0f;
      if (it->icone) {
        gfx_icone((GfxRect){ tx, y + 2.0f, 30.0f, 30.0f }, it->icone, tr / 255.0f, tg / 255.0f, tb / 255.0f, a);
        if (it->tit[0]) {
          const char *tt = it->cru ? it->tit : i18n(it->tit);
          if (it->acao == AC_DEPOIS && (float)txt_largura_familia(TXT_G26B, tt, txt_fonte_interface()) > tw - 42.0f) tt = i18n("Ver depois");   // sem lugar
          TxtLinha l = txt_linha_corta_cru(TXT_G26B, tt, tr, tg, tb, 255, tw - 42.0f);
          txt_desenhar_alpha(l, tx + 42.0f, y + (34.0f - l.h) * 0.5f, a);
        }
      } else {
        TxtLinha l = txt_linha_corta(TXT_G26B, it->tit, tr, tg, tb, 255, tw);
        txt_desenhar_alpha(l, tx, y, a);
        // O que vale agora leva o visto (cabendo ao lado do nome).
        if (it->atual && (float)l.w + 40.0f <= tw)
          gfx_icone((GfxRect){ r.x + r.w - 22.0f - 26.0f, y + ((float)l.h - 26.0f) * 0.5f, 26.0f, 26.0f }, "aj_check",
                    tr / 255.0f, tg / 255.0f, tb / 255.0f, a);
      }
      if (it->sub[0]) {
        const char *ap = it->curto[0] && (float)txt_largura_familia(TXT_G18R, it->sub, txt_fonte_interface()) > tw ? it->curto : it->sub;
        TxtLinha s = txt_linha_corta_cru(TXT_G18R, ap, tr, tg, tb, foco ? 200 : 150, tw);
        txt_desenhar_alpha(s, tx, r.y + r.h - 18.0f - s.h, a);
      }
      break;
    }
    case IT_LINHA: {
      float x = tx, ww = tw;
      TxtLinha l, s = { 0 };
      if (it->icone) {
        gfx_icone((GfxRect){ x, r.y + (r.h - 28.0f) * 0.5f, 28.0f, 28.0f }, it->icone, tr / 255.0f, tg / 255.0f, tb / 255.0f, 0.8f * a);
        x += 44.0f; ww -= 44.0f;
      }
      if (it->atual) ww -= 40.0f;
      const char *tt = it->cru ? it->tit : i18n(it->tit);
      // Na folha estreita o apoio que nao cabe ao lado desce para baixo do nome.
      if (g->mobile && it->sub[0] && (float)(txt_largura_familia(TXT_G23B, tt, txt_fonte_interface()) + txt_largura_familia(TXT_G18R, it->sub, txt_fonte_interface())) + 24.0f > ww) {
        float yy;
        l = txt_linha_corta_cru(TXT_G23B, tt, tr, tg, tb, 255, ww);
        s = txt_linha_corta_cru(TXT_G18R, it->sub, tr, tg, tb, foco ? 200 : 150, ww);
        yy = r.y + (r.h - (float)(l.h + s.h) - 2.0f) * 0.5f;
        txt_desenhar_alpha(l, x, yy, a);
        txt_desenhar_alpha(s, x, yy + (float)l.h + 2.0f, a);
      } else {
        float wl = g->mobile ? ww : ww * 0.7f;
        l = txt_linha_corta_cru(TXT_G23B, tt, tr, tg, tb, 255, wl);
        if (it->sub[0]) s = txt_linha_corta_cru(TXT_G18R, it->sub, tr, tg, tb, foco ? 200 : 150, g->mobile ? ww : ww * 0.3f);
        txt_desenhar_alpha(l, x, r.y + (r.h - l.h) * 0.5f, a);
        if (s.w) txt_desenhar_alpha(s, x + ww - s.w, r.y + (r.h - s.h) * 0.5f, a);
      }
      if (it->atual)
        gfx_icone((GfxRect){ r.x + r.w - 22.0f - 28.0f, r.y + (r.h - 28.0f) * 0.5f, 28.0f, 28.0f }, "aj_check",
                  tr / 255.0f, tg / 255.0f, tb / 255.0f, a);
      break;
    }
    case IT_COMENT: {
      const LtpComent *c = it->com;
      char meta[160], lk[24];
      float x = tx, y = r.y + 16.0f;
      TxtLinha au, mt;
      if (!c) break;
      if (c->fixado) {
        TxtLinha p = txt_linha(TXT_G16B, i18n("Fixado"), tr, tg, tb, 255);
        gfx_cor((GfxRect){ x, y + 2.0f, p.w + 20.0f, 28.0f }, 0.5f, tr / 255.0f, tg / 255.0f, tb / 255.0f, 0.14f * a);
        txt_desenhar_alpha(p, x + 10.0f, y + 2.0f + (28.0f - p.h) * 0.5f, a);
        x += p.w + 32.0f;
      }
      au = txt_linha_corta_cru(TXT_G20B, c->autor, tr, tg, tb, 255, tw * 0.5f);
      txt_desenhar_alpha(au, x, y + 2.0f, a);
      x += au.w + 14.0f;
      ltp_numero_curto(c->likes, lk, sizeof lk);
      meta[0] = 0;
      if (c->quando[0]) snprintf(meta, sizeof meta, "%s", c->quando);
      if (lk[0] && c->likes > 0) {
        size_t n = strlen(meta);
        snprintf(meta + n, sizeof meta - n, "%s\xe2\x96\xb2 %s", n ? "  \xc2\xb7  " : "", lk);
      }
      if (c->respostas > 0) {
        char rr[48];
        size_t n = strlen(meta);
        if (c->respostas == 1) snprintf(rr, sizeof rr, "%s", i18n("1 resposta"));
        else snprintf(rr, sizeof rr, i18n("%d respostas"), c->respostas);
        snprintf(meta + n, sizeof meta - n, "%s%s", n ? "  \xc2\xb7  " : "", rr);
      }
      if (c->coracao) { size_t n = strlen(meta); snprintf(meta + n, sizeof meta - n, "%s\xe2\x99\xa5", n ? "  \xc2\xb7  " : ""); }
      if (g->comY > 60.0f) {   // folha estreita: os numeros na linha de baixo
        mt = txt_linha_corta_cru(TXT_G18R, meta, tr, tg, tb, foco ? 190 : 140, tw);
        txt_desenhar_alpha(mt, tx, y + 32.0f, a);
      } else {
        mt = txt_linha_corta_cru(TXT_G18R, meta, tr, tg, tb, foco ? 190 : 140, r.x + r.w - 22.0f - x);
        txt_desenhar_alpha(mt, x, y + 4.0f, a);
      }
      lttexto(TXT_ILHA_TEXTO, c->texto, tr, tg, tb, tx, r.y + g->comY, corpoW(g), CORPO_LD, a, g->linhasCom);
      break;
    }
    case IT_TEXTO: {
      TxtLinha l = txt_linha_corta(TXT_G20B, it->tit, tr, tg, tb, 200, tw);
      txt_desenhar_alpha(l, tx, r.y + 16.0f, a);
      lttexto(TXT_ILHA_TEXTO, it->corpo, tr, tg, tb, tx, r.y + 52.0f, corpoW(g), CORPO_LD, a, corpoLinhas(g, it));
      break;
    }
    default: break;
  }
}

void ltmenu_desenhar(Uint32 agora) {
  const LtpInfo *in;
  const LtItem *vid;
  Geo g;
  float a, y, rolAlvo, maxRol;
  char buf[200], t1[24], t2[24];
  int naPagina = player_mini_pagina_ativo();
  float escAnt;
  (void)agora;
  if (!m.aberto && m.entra <= 0.004f) return;
  if (!legacytube_tocando()) return;
  in = legacytube_info();
  vid = legacytube_item_atual();
  escAnt = gfx_escala();
  g = geo();
  gfx_escala_sair(g.e);
  a = pa_saida(m.entra);
  if (pa_nivel() == PA_PARADO) a = m.aberto ? 1.0f : 0.0f;
  montar();
  dispor(&g);
  if (ponteiro_ativo() && m.aberto) {
    ponteiro_camada();
    ponteiro_alvo(0, 0, g.W, g.H, NULL, ptrFechar, 0, 0);            // fora da folha: fecha
    ponteiro_alvo(g.sx, g.sy, g.sw, g.sh, NULL, NULL, 0, 0);         // a folha: anteparo
  }
  // Veu sobre o video e a folha (solida: barata na GPU fraca, legivel em HDR).
  // Por cima da pagina do video, o veu cobre tudo e a folha e fechada: o texto
  // da pagina aparecia por tras dela e pelos lados.
  gfx_cor((GfxRect){ 0, 0, g.W, naPagina ? g.H : g.sy }, 0.0f, 0.0f, 0.0f, 0.0f, 0.32f * a);
  gfx_cor((GfxRect){ g.sx, g.sy, g.sw, g.sh + 40.0f }, 30.0f / (g.sh + 40.0f), 0.055f, 0.06f, 0.075f, (naPagina ? 1.0f : 0.95f) * a);

  // CABECALHO: titulo, meta (canal, visualizacoes, curtidas, nao gostei), o
  // capitulo e o trecho do SponsorBlock a frente; o tempo a direita.
  {
    float x = g.sx + g.pad, w = g.sw - 2.0f * g.pad, xd;
    double pos = video_pos(), dur = video_duracao();
    TxtLinha lt, lm;
    char meta[240], n[24];
    long long likes = in->likes, dis = -1;
    int estreito;
    float wTempo = 0.0f;
    plrui_tempo(t1, sizeof t1, pos);
    plrui_tempo(t2, sizeof t2, dur > 0 ? dur : (double)vid->duracao);
    snprintf(buf, sizeof buf, "%s / %s", t1, t2);
    // O tempo: ao lado do titulo na folha larga; na estreita (celular em pe),
    // na ponta da linha do capitulo, para o titulo ter a largura toda.
    estreito = g.sw < 1200.0f;
    { TxtLinha tt = txt_linha(TXT_G20M, buf, 243, 242, 239, 200);
      xd = g.sx + g.sw - g.pad - 60.0f;
      if (estreito) {
        // na linha do capitulo, que na folha baixa sobe: em 86 o tempo caia em cima das abas
        txt_desenhar_alpha(tt, g.sx + g.sw - g.pad - tt.w, g.topo + (g.baixa ? 48.0f : 86.0f), a);
        wTempo = tt.w + 24.0f;
      } else {
        txt_desenhar_alpha(tt, xd - tt.w, g.topo + 6.0f, a);
        xd -= tt.w + 24.0f;
      } }
    // Fechar (o X): o alvo de toque do celular; na TV e so o lembrete do Voltar.
    { GfxRect xr = { g.sx + g.sw - g.pad - 44.0f, g.topo - 2.0f, 44.0f, 44.0f };
      gfx_icone((GfxRect){ xr.x + 8.0f, xr.y + 8.0f, 28.0f, 28.0f }, "pl_x", 1, 1, 1, 0.8f * a);
      if (ponteiro_ativo() && m.aberto) ponteiro_alvo(xr.x - 16.0f, xr.y - 16.0f, xr.w + 32.0f, xr.h + 32.0f, NULL, ptrFechar, 0, 0); }
    lt = txt_linha_corta_cru(TXT_G28B, vid->titulo, 243, 242, 239, 255, (estreito ? w - 60.0f : xd - x));
    txt_desenhar_alpha(lt, x, g.topo, a);
    pthread_mutex_lock(&trava);
    if (votos.estado == 2 && !strcmp(votos.id, vid->id)) { if (likes < 0) likes = votos.likes; dis = votos.dislikes; }
    pthread_mutex_unlock(&trava);
    meta[0] = 0;
    snprintf(meta, sizeof meta, "%s", vid->canal);
    ltp_numero_curto(in->views >= 0 ? in->views : vid->views, n, sizeof n);
    if (n[0]) { size_t k = strlen(meta); char v[48]; snprintf(v, sizeof v, i18n("%s visualizações"), n);
      snprintf(meta + k, sizeof meta - k, "%s%s", k ? "  \xc2\xb7  " : "", v); }
    ltp_numero_curto(likes, n, sizeof n);
    if (n[0]) { size_t k = strlen(meta); snprintf(meta + k, sizeof meta - k, "%s\xe2\x96\xb2 %s", k ? "  \xc2\xb7  " : "", n); }
    ltp_numero_curto(ajustes_lt_dislike() ? dis : -1, n, sizeof n);
    if (n[0]) { size_t k = strlen(meta); snprintf(meta + k, sizeof meta - k, "  \xe2\x96\xbc %s", n); }
    lm = txt_linha_corta_cru(TXT_G20M, meta, 243, 242, 239, 170, g.baixa ? w * 0.42f : w);
    txt_desenhar_alpha(lm, x, g.topo + 48.0f, a);
    // Capitulo + trecho a frente: na linha deles; no celular deitado, na da meta.
    {
      float xx = g.baixa && lm.w > 0 ? x + (float)lm.w + 34.0f : x, yc = g.topo + (g.baixa ? 48.0f : 86.0f);
      int k = ltp_capitulo_em(in->c, in->nc, pos);
      LtTrecho tr;
      if (k >= 0) {
        char c[160], cn[40];
        snprintf(cn, sizeof cn, i18n("Capítulo %d"), k + 1);
        snprintf(c, sizeof c, "%s \xc2\xb7 %s", cn, in->c[k].nome);
        { TxtLinha lc = txt_linha_corta(TXT_G20B, c, 243, 242, 239, 230, (x + w - wTempo - xx) * 0.6f);
          txt_desenhar_alpha(lc, xx, yc, a);
          xx += lc.w + 28.0f; }
      }
      if (legacytube_trecho_proximo(pos, 90.0, &tr)) {
        const char *av = i18n("Patrocínio à frente · pula sozinho");
        float cabe = x + w - wTempo - xx - 22.0f;
        TxtLinha ls;
        if (g.mobile && (float)txt_largura(TXT_G20M, av) > cabe) av = i18n("Patrocínio");   // sem lugar: so o nome
        if (cabe > 60.0f) {
          ls = txt_linha_corta(TXT_G20M, av, 255, 200, 87, 255, cabe);
          gfx_cor((GfxRect){ xx, yc + 9.0f, 10.0f, 10.0f }, 0.5f, 1.0f, 0.78f, 0.34f, a);
          txt_desenhar_alpha(ls, xx + 20.0f, yc, a);
        }
      }
    }
  }

  // ABAS (pilulas): a que vale, cheia; a do foco, branca.
  {
    float x0 = g.sx + g.pad, xw = g.sw - 2.0f * g.pad, x, xs[AB_N], ws[AB_N], tot = 0.0f;
    float vx = g.mobile ? g.sx : x0 - 8.0f, vw = g.mobile ? g.sw : xw + 16.0f;   // no toque a fileira vai ate a borda
    char nb[AB_N][64];
    TxtLinha ls[AB_N];
    for (int i = 0; i < AB_N; i++) {
      const char *nm = nomeAba(i, nb[i], sizeof nb[i]);
      ls[i] = txt_linha(TXT_G21B, nm, 243, 242, 239, 255);
    }
    // No toque, quando nem todas cabem, a folga cresce ate a borda da tela cortar
    // uma aba no meio: e o que diz que a fileira continua.
    for (float folga = g.mobile ? 48.0f : 44.0f; ; folga += 4.0f) {
      float borda = vx + vw - x0;
      int cortada = 0;
      tot = 0.0f;
      for (int i = 0; i < AB_N; i++) {
        ws[i] = (float)ls[i].w + folga;
        xs[i] = tot; tot += ws[i] + 12.0f;
        if (borda - xs[i] >= 40.0f && xs[i] + ws[i] - borda >= 28.0f) cortada = 1;
      }
      if (!g.mobile || cortada || tot - 12.0f <= xw || folga >= 72.0f) break;
    }
    // A aba em vigor sempre a vista, com a ponta da vizinha (rola a fileira na
    // folha estreita; o dedo tambem rola, e ela fica onde ele deixou).
    { float maxAbas = fmaxf(0.0f, tot - 12.0f - xw), alvo = m.abaRol, folga = g.mobile ? 60.0f : 0.0f;
      if (!abasLivres()) {
        if (xs[m.aba] - alvo < folga) alvo = xs[m.aba] - folga;
        if (xs[m.aba] + ws[m.aba] - alvo > xw - folga) alvo = xs[m.aba] + ws[m.aba] - xw + folga;
      }
      alvo = anim_clamp(alvo, 0.0f, maxAbas);
      if (abasLivres() || pa_nivel() == PA_PARADO || m.entra < 0.98f || fabsf(alvo - m.abaRol) < 0.5f) m.abaRol = alvo;
      else m.abaRol = anim_mola(m.abaRol, alvo, 1.0f / 60.0f, 16.0f);
#ifdef NV_TOUCH_UI
      toquerol_vincular(&toqAbas, (GfxRect){ vx, g.tabY - 8.0f, vw, g.tabH + 16.0f }, gfx_escala(), 0.0f, maxAbas, 0, &m.abaRol);
#endif
    }
    gfx_recorte(vx, g.tabY - 8.0f, vw, g.tabH + 16.0f);
    for (int i = 0; i < AB_N; i++) {
      GfxRect r;
      int foco = m.zona == 0 && i == m.aba && !m.dedo, sel = i == m.aba;
      x = x0 + xs[i] - m.abaRol;
      r = (GfxRect){ x, g.tabY, ws[i], g.tabH };
      if (r.x + r.w <= vx || r.x >= vx + vw) continue;   // fora da vista: nem desenha nem recebe o dedo
      if (foco) gfx_cor(r, 0.5f, 0.953f, 0.949f, 0.937f, a);
      else if (sel) gfx_cor(r, 0.5f, 1.0f, 1.0f, 1.0f, 0.18f * a);
      else gfx_cor(r, 0.5f, 1.0f, 1.0f, 1.0f, 0.05f * a);
      if (foco) {
        TxtLinha d = txt_linha(TXT_G21B, nomeAba(i, nb[i], sizeof nb[i]), TINTA, 255);
        txt_desenhar_alpha(d, r.x + (r.w - d.w) * 0.5f, r.y + (r.h - d.h) * 0.5f, a);
      } else txt_desenhar_alpha(ls[i], r.x + (r.w - ls[i].w) * 0.5f, r.y + (r.h - ls[i].h) * 0.5f, (sel ? 1.0f : 0.72f) * a);
      if (ponteiro_ativo() && m.aberto)
        ponteiro_alvo(r.x, r.y - 6.0f, r.w, r.h + 12.0f, ptrAbaFoco, ptrAbaAtivar, i, 0);
    }
    gfx_sem_recorte();
  }

  // CONTEUDO da aba, rolando com o foco (ou com o dedo).
  maxRol = conteudoH - g.ch;
  if (maxRol < 0.0f) maxRol = 0.0f;
  {
    int f = m.foco[m.aba];
    rolAlvo = m.rol[m.aba];
    if (!rolagemLivre() && m.zona == 1 && f >= 0 && f < nItens) {
      if (itY[f] + itH[f] - rolAlvo > g.ch - 8.0f) rolAlvo = itY[f] + itH[f] - g.ch + 8.0f;
      if (itY[f] - rolAlvo < 8.0f) rolAlvo = itY[f] - 8.0f;
      if (sobraItem(&g, f) > 0.0f) rolAlvo = itY[f] - 8.0f + anim_clamp(m.corre, 0.0f, sobraItem(&g, f));
    }
    if (!rolagemLivre() && m.zona == 0) rolAlvo = 0.0f;
    rolAlvo = anim_clamp(rolAlvo, 0.0f, maxRol);
    if (rolagemLivre() || pa_nivel() == PA_PARADO) m.rol[m.aba] = rolAlvo;
    else m.rol[m.aba] = anim_mola(m.rol[m.aba], rolAlvo, 1.0f / 60.0f, 14.0f);
  }
#ifdef NV_TOUCH_UI
  toquerol_vincular(&toq, (GfxRect){ g.cx, g.cy, g.cw, g.ch }, gfx_escala(), 0.0f, maxRol, 1, &m.rol[m.aba]);
  if (m.aberto) ponteiro_rolagem(ptrRolar);
#endif
  y = g.cy - m.rol[m.aba];
  lttexto_faixa(g.cy - 12.0f, g.cy + g.ch);
  gfx_recorte(g.cx - 24.0f, g.cy - 12.0f, g.cw + 48.0f, g.ch + 12.0f);
  for (int i = 0; i < nItens; i++) {
    if (y + itY[i] + itH[i] < g.cy - 12.0f || y + itY[i] > g.cy + g.ch) continue;
    desenharItem(&g, i, y, a);
    if (ponteiro_ativo() && m.aberto && focavel(i))
      ponteiro_alvo_faixa(g.cx + itX[i], y + itY[i], itW[i], itH[i], g.cy, g.cy + g.ch, ptrItemFoco, ptrItemAtivar, i, 0);
  }
  gfx_sem_recorte();
  lttexto_faixa(-1e9f, 1e9f);
  gfx_escala_sair(escAnt);
}

// --- capitulos e storyboard no player ------------------------------------------------
int ltmenu_capitulos(MkvCap *c, int max) {
  const LtpInfo *in;
  int n = 0;
  if (!legacytube_tocando()) return 0;
  in = legacytube_info();
  for (int i = 0; i < in->nc && n < max; i++, n++) {
    c[n].inicio = in->c[i].t;
    snprintf(c[n].nome, sizeof c[n].nome, "%s", in->c[i].nome);
  }
  return n >= 2 ? n : 0;
}

int ltmenu_previa(float bx, float bw, float frac, float yBarra, double pos, float a) {
  const LtpInfo *in;
  int folha, col, lin, linhasFolha;
  float w = 320.0f, h = 180.0f, cx, top, asp;
  const char *url;
  GLuint tex;
  char rot[24];
  if (!legacytube_tocando() || a < 0.05f) return 0;
  in = legacytube_info();
  // Modo aparelho fraco: sem previa (decodificar folhas de 800 px pesa na caixa de 1 GB).
  if (in->nSb <= 0 || in->fraco || ajustes_lt_fraco() == 1) return 0;
  // Miniaturas do proprio arquivo/Seekr prontas: as do player valem.
  if (seekr_estado() == SEEKR_PRONTO) return 0;
  if (!ltp_storyboard_quadro(in, pos, &folha, &col, &lin)) return 0;
  url = in->sb[folha];
  tex = tex_obter_larg(url, (float)(in->sbW * in->sbX));
  cx = anim_clamp(bx + bw * frac, bx + w * 0.5f, bx + bw - w * 0.5f);
  top = yBarra - 24.0f - 52.0f - h;
  {
    GfxRect q = { cx - w * 0.5f, top, w, h };
    gfx_cor((GfxRect){ q.x - 3.0f, q.y - 3.0f, q.w + 6.0f, q.h + 6.0f }, 17.0f / (q.h + 6.0f), 0.08f, 0.08f, 0.10f, 0.9f * a);
    asp = tex ? tex_aspecto(url) : 0.0f;
    if (tex && asp > 0.0f) {
      // A ultima folha pode ter menos linhas: elas saem da proporcao da imagem.
      linhasFolha = (int)floorf((float)(in->sbX * in->sbW) / (asp * (float)in->sbH) + 0.5f);
      if (linhasFolha < 1) linhasFolha = 1;
      if (linhasFolha > in->sbY) linhasFolha = in->sbY;
      if (lin >= linhasFolha) lin = linhasFolha - 1;
      gfx_recorte(q.x, q.y, q.w, q.h);
      gfx_tex_aspect_atual = asp;
      gfx_rect((GfxRect){ q.x - (float)col * w, q.y - (float)lin * h, (float)in->sbX * w, (float)linhasFolha * h },
               tex, GFX_CARD, 0, 0, 0, 0.0f, 0, 0, 0, a);
      gfx_tex_aspect_atual = 0.0f;
      gfx_sem_recorte();
    } else gfx_cor(q, 14.0f / q.h, 0.145f, 0.149f, 0.172f, a);
    plrui_tempo(rot, sizeof rot, pos);
    { TxtLinha lt = txt_linha(TXT_G26B, rot, 243, 242, 239, 255);
      txt_desenhar_alpha(lt, cx - lt.w * 0.5f, top + h + (52.0f - lt.h) * 0.5f, a); }
    // O capitulo daquele ponto, em cima do quadro.
    { int k = ltp_capitulo_em(in->c, in->nc, pos);
      if (k >= 0 && in->c[k].nome[0]) {
        TxtLinha lc = txt_linha_corta_cru(TXT_G20B, in->c[k].nome, 243, 242, 239, 255, w + 80.0f);
        txt_desenhar_alpha(lc, cx - lc.w * 0.5f, top - lc.h - 10.0f, a);
      } }
  }
  return 1;
}
