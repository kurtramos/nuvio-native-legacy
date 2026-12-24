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
// ABAS. LegacyTube: Inicio, Inscricoes, Ao vivo, Musica, Jogos, Noticias,
// Esportes, Shorts e Biblioteca (Ajustes > LegacyTube > Abas: quais aparecem e
// em que ordem, por perfil; ltfiltro.h), e a busca na ponta direita da barra.
// Musica e Jogos sao os kiosks do NewPipe 0.27.1; Noticias, Esportes e Shorts
// nao existem como kiosk e sao uma busca com o pais do feed (LegacyTube.kt
// "topico").
//
// PULAR E LIMPAR (passo 3): as fileiras do Inicio, as Inscricoes, a busca e as
// abas da rede passam pelos filtros do perfil (esconder Shorts, vistos,
// palavras e canais bloqueados; ltf_filtrar, na copia de 300 ms) e trocam
// titulo/capa pelos do DeArrow quando ligado (ltda_aplicar, que nunca espera
// a rede). O menu do item ganha "Nao mostrar este canal". A busca mostra as
// sugestoes do YouTube enquanto a pessoa digita (350 ms parado), numa faixa
// por cima do teclado: CIMA do alto do teclado entra nela, OK busca. LegacyMusic: Inicio, Historico e Salvas. "Abrir
// canal" mostra a pagina do canal no lugar da aba (VOLTAR sai).
//
// INICIO (LegacyTube): o DESTAQUE de tela cheia (ate HEROI_N videos: o mais
// novo das inscricoes e o primeiro de cada fileira em alta), Continuar
// assistindo, Das suas inscricoes, Assistir depois e os kiosks do YouTube
// (Musica em alta, Jogos, Podcasts, Filmes e series). "Ao vivo" (o kiosk
// padrao do NewPipe 0.27.1) mora na aba Ao vivo. BIBLIOTECA: Historico,
// Assistir depois e os Canais inscritos e, com a Conta Google dos Ajustes
// ligada ao YouTube (ytconta.h), "Suas playlists" (OK abre a GRADE da
// playlist; a primeira e a dos curtidos) e "Videos que voce curtiu"; sem ela,
// uma linha discreta diz onde entrar. As outras abas, o canal, a playlist e a
// busca sao uma GRADE.
//
// MOVIMENTO (dono, batch 4: "premium, como a Apple TV, com animacao"; mockups
// TubeHome / TubeWatch). O destaque ocupa ~70% da altura com a capa maxres do
// video em Ken Burns lento, veu da esquerda e de baixo, e troca com
// cruzamento de 1,2 s a cada 6 s DE CONTROLE PARADO (qualquer tecla recomeca
// a conta: o Play nunca muda de video debaixo do dedo; DIREITA depois do
// ultimo botao passa para o proximo na mao). Kicker, titulo e meta entram
// deslizando a cada troca; os pontos esticam no ativo. As fileiras sobem em
// cascata ao abrir/trocar de aba e quando os cartoes chegam; o esqueleto
// cintila enquanto a fileira carrega. O cartao em foco cresce 12% e sobe, com
// o contorno branco (ou o anel/vidro dos Ajustes), a sombra, a luz que varre
// (revela.h) e o titulo descendo embaixo. Na pagina do video a capa voa do
// cartao ate o lugar do player, "A seguir" entra da direita em cascata e o
// primeiro mostra o anel da contagem da reproducao automatica.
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
// do app. O destaque e UMA arte (duas so durante o cruzamento) ate a altura
// dele e dois veus que cobrem so a faixa que escurecem; a capa maxres e
// decodificada com teto de 1280 px (960 na GPU fraca) e so a atual e a
// proxima sao pedidas. O nivel de movimento vem de premium_anim.h: na GPU
// fraca e nos efeitos leves/minimos nao ha Ken Burns, copia desfocada, luz
// varrendo nem sombra; com animacoes reduzidas nada se move sozinho (o
// destaque nem gira). Vidro so na trilha de abas e no painel "A seguir"
// (gfx_chrome / gfx_vidro_ou_solido respeitam os Ajustes e o governador).
// Fileiras dos kiosks pedidas so quando chegam perto da vista; 20 cartoes
// por fileira, capas decodificadas na largura do cartao.
#include "legacytubeui.h"
#include "legacytube.h"
#include "ltbib.h"
#include "ltdearrow.h"
#include "ltfiltro.h"
#include "ilha.h"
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
#include "premium_anim.h"
#include "perfiltv.h"
#include "ponteiro.h"
#ifdef NV_TOUCH_UI
#include "rolagemtoque.h"
#endif
#include "revela.h"
#include "teclado.h"
#include "tex_cache.h"
#include "text.h"
#include "velocidade.h"
#include "ytconta.h"
#include "perfis.h"
#include "ilha.h"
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
#define HEROI_ART_H 760.0f   // a arte do destaque, do topo da tela (~70%)
#define HEROI_SEC_H 500.0f   // o destaque na pagina: a 1a fileira comeca em CONT_Y0 + isto
#define HEROI_BOT_Y 482.0f   // topo dos botoes do destaque (tela, sem rolagem)
#define HEROI_N     3        // videos que o destaque alterna
#define HEROI_MS    6000u    // controle parado antes de trocar
#define HEROI_TROCA_MS 1200.0f   // cruzamento (600 na GPU fraca)
#define CARTAO_ESC  1.12f    // cartao em foco (mockup: scale 1.12, sobe 6 px de 720)
#define CARTAO_SOBE 9.0f
#define ENTRA_MS    520.0f   // fileira subindo
#define ENTRA_FIL_MS 90.0f   // atraso entre fileiras
#define VOO_MS      620.0f   // capa voando do cartao ao player
#define CANAL_D     150.0f   // disco do canal na Biblioteca
#define MAX_SEC     9
#define SEC_MAX     20       // cartoes por fileira (memoria da TV de 1 GB)
#define LISTA_W     520.0f   // coluna "A seguir"
#define LISTA_LH    112.0f
#define CONTA_MS    8000u    // contagem da reproducao automatica
#define TINTA_FOCO  0x12, 0x13, 0x16   // #121316 da capsula de foco A27
#define GRADE_MAX   YTC_ITENS  // a grade de uma playlist da conta (as outras ate LT_MAX_ITENS)
#define CURTIDOS_REF "*curtidos"   // a "playlist" dos curtidos (ytconta.h)

enum { ABA_INICIO, ABA_INSCRICOES, ABA_AO_VIVO, ABA_BIBLIOTECA, ABA_HISTORICO, ABA_DEPOIS, ABA_CANAL, ABA_LISTA,
       ABA_MUSICA, ABA_JOGOS, ABA_NOTICIAS, ABA_ESPORTES, ABA_SHORTS };
#define ABAS_MAX 12                       // abas na barra (LTF_ABAS_N + folga)
enum { AC_TOCAR, AC_INICIO, AC_DEPOIS, AC_INSCREVER, AC_CANAL, AC_TIRAR_HIST, AC_BLOQUEAR, AC_N };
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
static Uint32 feedQuando, kioskPedido[LT_KIOSKS], topicoPedido[LT_TOPICOS];
// SUGESTOES DA BUSCA: o texto do teclado e desde quando ele esta parado, o
// ultimo pedido, as sugestoes na faixa e o foco nela (-1 = no teclado).
static char sugTexto[120], sugPedido[120];
static Uint32 sugDesde;
static char sugV[8][96];
static int sugN, sugFoco = -1;
static CtxHold hold;
static int focoInicial;                 // na abertura: vai ao conteudo quando ele aparecer

// PRATELEIRAS (Inicio sem busca e Biblioteca).
typedef struct {
  char titulo[64], kicker[64];
  int tipo, kiosk;                      // SEC_*; kiosk = LT_K_* ou -1
  LtItem itens[SEC_MAX];
  float prog[SEC_MAX];
  char ref[SEC_MAX][48];                // SEC_LISTAS: o id da playlist de cada cartao
  char kick[HEROI_N][64];               // SEC_HEROI: o kicker de cada video
  int n, col, carregando;
  float rolX;
  Uint32 entraEm;                       // a cascata da fileira (0 = ja entrou)
  RevelaArte ra[SEC_MAX];               // a capa que chegou depois do esqueleto
} Secao;
static Secao secs[MAX_SEC];
static int nSecs, fSec;
static float rolY, alvoY;

// GRADE (as outras abas, o canal e a busca).
static LtItem grade[GRADE_MAX];
static float gradeProg[GRADE_MAX];
static int nGrade, fIdx;
static RevelaArte gradeRa[GRADE_MAX];
static Uint32 gradeEntraEm;             // a onda da grade (aba nova, busca, lista chegou)

// O DESTAQUE que alterna: indice em secs[0].itens, o anterior (cruzamento),
// quando trocou, desde quando cada um esta na tela (Ken Burns) e a ultima
// tecla (so gira de controle parado).
static struct {
  int atual, ant;
  char id[24];
  Uint32 trocaEm, desde[HEROI_N], ultimaTecla;
  float pontoW[HEROI_N], pontoV[HEROI_N];
} heroi;
static Uint32 entradaEm;                // abriu a tela / trocou de aba: a cascata
static RevelaVarre varre;               // a luz que varre o cartao em foco
// O retangulo da capa em foco no ultimo quadro (de onde a capa voa para a
// pagina do video) e o do primeiro de "A seguir" (reproducao automatica).
static GfxRect focoRect, rel0Rect;
static Uint32 focoRectEm, rel0RectEm;
static Uint32 topoEm;                   // a barra desce ao abrir a tela
static float pagFocoY, pagFocoH, pagAltura;   // pagina em pe: o foco e a altura (do desenho)
#ifdef NV_TOUCH_UI
// ARRASTO DO DEDO (rolagemtoque.h): a pagina, cada fileira, "A seguir" e a
// pagina do video em pe. Livre ate a proxima seta.
static ToqueRolagem toqV, toqH[MAX_SEC], toqLista, toqPag, toqTopo;
static void toqueLimpar(void) {
  toquerol_limpar(&toqV); toquerol_limpar(&toqLista); toquerol_limpar(&toqPag); toquerol_limpar(&toqTopo);
  for (int i = 0; i < MAX_SEC; i++) toquerol_limpar(&toqH[i]);
}
#endif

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
  Uint32 abertaEm, vooEm;              // a entrada da pagina e o voo da capa
  float rolPag, alvoPag;               // em pe: a coluna unica rola
  GfxRect vooDe;                       // de onde a capa voa (0 de largura = sem voo)
} pag;

// Foco: a mola do cartao/botao em foco (95% em 120 ms, NV_MOLA_FOCO) e a
// capsula de foco da barra, que desliza entre as abas.
static float focoT = 1.0f, capX, capW, capXv, capWv, buscaAbre, buscaAbreV;
static unsigned focoChave;
static Uint32 agoraQuadro;

// --- abas -------------------------------------------------------------------------
static int abaDaLetra(char l) {
  switch (l) {
    case 's': return ABA_INSCRICOES;
    case 'v': return ABA_AO_VIVO;
    case 'm': return ABA_MUSICA;
    case 'g': return ABA_JOGOS;
    case 'n': return ABA_NOTICIAS;
    case 'e': return ABA_ESPORTES;
    case 'h': return ABA_SHORTS;
    case 'b': return ABA_BIBLIOTECA;
    default: return ABA_INICIO;
  }
}
// `v` com ABAS_MAX lugares. LegacyTube: as abas visiveis do perfil, na ordem
// dele (o Inicio sempre); LegacyMusic: as tres de sempre.
static int abasDoModo(int *v) {
  int n = 0;
  if (modo == LT_VIDEOS) {
    char l[LTF_ABAS_N + 1];
    int k = ltf_abas_visiveis(legacytube_bib()->abas, l, LTF_ABAS_N);
    for (int i = 0; i < k && n < ABAS_MAX; i++) v[n++] = abaDaLetra(l[i]);
    if (!n) v[n++] = ABA_INICIO;
  } else { v[n++] = ABA_INICIO; v[n++] = ABA_HISTORICO; v[n++] = ABA_DEPOIS; }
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
    case ABA_MUSICA: return i18n("Música");
    case ABA_JOGOS: return i18n("Jogos");
    case ABA_NOTICIAS: return i18n("Notícias");
    case ABA_ESPORTES: return i18n("Esportes");
    case ABA_SHORTS: return i18n("Shorts");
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

// Uma aba de assunto (Noticias, Esportes, Shorts): como os kiosks.
static void garantirTopico(int t, Uint32 agora, int forcar) {
  int est = legacytube_estado_slot(LT_SLOT_T0 + t);
  Uint32 idade = topicoPedido[t] ? agora - topicoPedido[t] : 0xffffffffu;
  if (est == LT_CARREGANDO) return;
  if (forcar || est == LT_PARADO || !topicoPedido[t] ||
      (est == LT_PRONTO && idade >= 20u * 60u * 1000u) || (est == LT_ERRO && idade >= 60u * 1000u)) {
    legacytube_topico(t);
    topicoPedido[t] = agora ? agora : 1;
  }
}
// A aba da rede: pede (ou atualiza, com `forcar`) o que ela mostra.
static void garantirAba(int a, Uint32 agora, int forcar) {
  switch (a) {
    case ABA_INSCRICOES: garantirFeed(agora, forcar); break;
    case ABA_AO_VIVO: garantirKiosk(LT_K_AO_VIVO, agora, forcar); break;
    case ABA_MUSICA: garantirKiosk(LT_K_MUSICA, agora, forcar); break;
    case ABA_JOGOS: garantirKiosk(LT_K_GAMES, agora, forcar); break;
    case ABA_NOTICIAS: garantirTopico(LT_T_NOTICIAS, agora, forcar); break;
    case ABA_ESPORTES: garantirTopico(LT_T_ESPORTES, agora, forcar); break;
    case ABA_SHORTS: garantirTopico(LT_T_SHORTS, agora, forcar); break;
    default: break;
  }
}

// OS FILTROS DO PERFIL (ltfiltro.h) e o DeArrow numa lista da rede. `shorts`:
// esconder Shorts vale aqui (a aba Shorts nao esconde).
static int limparListaVideos(LtItem *v, float *prog, int n, int filtrar, int shorts) {
  if (n <= 0) return n;
  if (filtrar) {
    LtfFiltro f = { shorts && ajustes_lt_sem_shorts(), ajustes_lt_sem_vistos(), legacytube_bib() };
    n = ltf_filtrar_par(&f, v, prog, n);
  }
  ltda_aplicar(v, n, ajustes_lt_dearrow_titulos(), ajustes_lt_dearrow_capas());
  return n;
}
static int limparLista(LtItem *v, float *prog, int n, int filtrar, int shorts) {
  if (modo != LT_VIDEOS || n <= 0) return n;   // a musica fica como veio
  return limparListaVideos(v, prog, n, filtrar, shorts);
}

// O "A seguir" do menu do player (ltmenu.c): a mesma lista da pagina do video,
// com os mesmos filtros, para o primeiro ser o que a reproducao automatica toca.
int legacytubeui_a_seguir(LtItem *out, int max) {
  int n;
  if (!out || max <= 0) return 0;
  if (max > SEC_MAX) max = SEC_MAX;   // o mesmo tanto que a pagina le (montarPagina)
  n = legacytube_itens_slot(LT_SLOT_RELAC, out, max);
  return limparListaVideos(out, NULL, n, 1, 1);
}

// A CASCATA: a tela abriu ou mudou de conteudo; cada fileira sobe com o
// proprio atraso (a de cima primeiro) e a grade faz a onda.
static void recomecarEntrada(void) {
  Uint32 a = SDL_GetTicks();
  entradaEm = gradeEntraEm = a ? a : 1u;
  for (int i = 0; i < MAX_SEC; i++) secs[i].entraEm = entradaEm + (Uint32)((float)i * ENTRA_FIL_MS);
}

static void irAba(int a) {
  if (a == aba) return;
  aba = a;
  fIdx = 0; rolY = alvoY = 0.0f; proximaCopia = 0; fSec = 0;
  recomecarEntrada();
  garantirAba(a, SDL_GetTicks(), 0);
  if (a == ABA_BIBLIOTECA) ytconta_garantir(0);
}

void legacytubeui_abrir_busca(const char *q) {
  legacytubeui_abrir(LT_VIDEOS);
  if (q && q[0]) {
    snprintf(consulta, sizeof consulta, "%s", q);
    legacytube_buscar(LT_VIDEOS, consulta);
    zona = Z_CONTEUDO;
    recomecarEntrada();
  }
}

// A volta dos Ajustes abertos pela engrenagem desta aba: a aba volta como estava
// (aba, foco, rolagem), sem o recomeco de _abrir (app.c, voltarDosAjustes).
void legacytubeui_retomar(void) { sair = pediuRelogio = digitando = 0; }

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
  sugTexto[0] = sugPedido[0] = 0; sugN = 0; sugFoco = -1; sugDesde = 0;
  memset(&pag, 0, sizeof pag);
  ctxhold_cancelar(&hold);
  focoInicial = 1; focoT = 1.0f; capW = 0.0f; buscaAbre = buscaAbreV = 0.0f;
  memset(&heroi, 0, sizeof heroi);
  heroi.trocaEm = heroi.ultimaTecla = agora ? agora : 1u;
  memset(&varre, 0, sizeof varre); varre.alvo = -1;
  focoRectEm = rel0RectEm = 0;
  topoEm = 0;
#ifdef NV_TOUCH_UI
  toqueLimpar();
#endif
  recomecarEntrada();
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
  snprintf(sugTexto, sizeof sugTexto, "%s", consulta);
  sugPedido[0] = 0; sugN = 0; sugFoco = -1; sugDesde = SDL_GetTicks();
}

static void voltarDoCanal(void) {
  aba = abaAntesCanal; zona = Z_CONTEUDO; fIdx = 0; rolY = alvoY = 0.0f; proximaCopia = 0;
  recomecarEntrada();
}
// A playlist e o canal empilham sobre a aba (o canal pode abrir de dentro da
// playlist): VOLTAR desce um de cada vez.
static int abaEmpilhada(void) { return aba == ABA_CANAL || aba == ABA_LISTA; }
static void voltarDaPilha(void) {
  if (aba == ABA_CANAL) voltarDoCanal();
  else { aba = abaAntesLista; zona = Z_CONTEUDO; fIdx = 0; rolY = alvoY = 0.0f; proximaCopia = 0; recomecarEntrada(); }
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
  recomecarEntrada();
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
  recomecarEntrada();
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
  Uint32 agora = SDL_GetTicks();
  if (!mesmo) {
    // A capa voa de onde estava o item em foco (cartao, destaque ou "A
    // seguir") ate o lugar do player; sem retangulo recente, so entra.
    pag.abertaEm = pag.vooEm = agora ? agora : 1u;
    pag.vooDe = focoRectEm && agora - focoRectEm < 400u ? focoRect : (GfxRect){ 0, 0, 0, 0 };
  }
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

// Um video escolhido no "A seguir" do menu do player: pelo mesmo caminho do
// "A seguir" da pagina (a pagina passa a ser a dele, VOLTAR cai nela e a
// reproducao automatica confere com ela). 0 = nao deu agora (ja resolvendo).
int legacytubeui_tocar_item(const LtItem *it) {
  LtItem c;
  if (!it || !it->id[0] || legacytube_resolvendo()) return 0;
  c = *it;
  if (modo != LT_VIDEOS) { legacytube_tocar(LT_VIDEOS, &c); return 1; }
  pag.contaFim = 0;
  tocarItem(&c, 0);
  return 1;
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
  if (modo == LT_VIDEOS && (it->canalUrl[0] || it->canal[0])) menuAcoes[menuN++] = AC_BLOQUEAR;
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
    case AC_BLOQUEAR: snprintf(d, n, "%s", i18n("Não mostrar este canal")); break;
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
    case AC_BLOQUEAR: return "aj_ban";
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
    case AC_BLOQUEAR: {
      // Some do Inicio, das inscricoes e da busca na proxima copia; volta pelos
      // Ajustes (LegacyTube > Canais bloqueados).
      char m[200];
      menuAberto = 0;
      if (ltbib_bloq_add(b, menuItem.canalUrl, menuItem.canal)) legacytube_bib_gravar();
      proximaCopia = 0;
      snprintf(m, sizeof m, i18n("%s não aparece mais. Desfaça em Ajustes › LegacyTube."), menuItem.canal[0] ? menuItem.canal : i18n("O canal"));
      ilha_avisar("legacytube", ILHA_INFO, "aj_ban", m, 4000u, 0);
      break; }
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
// TAMANHOS. A tela de layout tem sempre 1080 no lado curto (layout.h): na TV
// e 1920x1080 (720p e 4K tambem); no celular/tablet (layout_modo_mobile) a
// largura acompanha a proporcao da tela — 1080x1920 ou mais alto em pe,
// 1920..2400x1080 deitado, 1440x1080 no tablet 4:3. EM PE (como o retrato da
// Home) o destaque vira uma faixa 16:9 com o texto embaixo, as abas ficam so
// com icone (a escolhida/em foco abre o nome), os cartoes mostram ~2 por
// fileira e a pagina do video empilha player, informacoes, chips e "A
// seguir" numa coluna que rola. Alvos de toque com pelo menos ALVO_MIN de
// altura (~44 dp num celular de 360 dp de largura).
static int movel(void) { return layout_modo_mobile(); }
static int retrato(void) { return movel() && NV_TELA_H > NV_TELA_W; }
#define ALVO_MIN 132.0f
static float x0Conteudo(void) {
  if (retrato()) return 48.0f;
  return ajustes_conteudo_x();
}
static float xDirConteudo(void) { return NV_TELA_W - (retrato() ? 48.0f : NV_CONTENT_PAD); }
static float larguraConteudo(void) { return xDirConteudo() - x0Conteudo(); }
static float capaH(float cw) { return modo == LT_MUSICA ? cw : cw * 9.0f / 16.0f; }
// Cartao da fileira: 336 na TV (o 224 do mockup de 1280, 5+ na vista); no
// celular a largura segue a tela: ~2,2 em pe, ~3,6 deitado.
static float cartaoFileiraW(void) {
  float w = larguraConteudo();
  if (modo == LT_MUSICA) return retrato() ? (w - GAP * 2.0f) / 2.4f : 240.0f;
  if (retrato()) return (w - GAP) / 2.2f;
  if (movel()) { float c = (w - GAP * 3.0f) / 3.6f; return c > CARD_W ? c : CARD_W; }
  return CARD_W;
}
static int colunasGrade(void) {
  float w = larguraConteudo(), alvo = cartaoFileiraW();
  int c = (int)((w + GAP) / (alvo + GAP));
  int mn = retrato() ? 2 : 3;
  return c < mn ? mn : c > 7 ? 7 : c;
}
static float cartaoGradeW(void) {
  int c = colunasGrade();
  return (larguraConteudo() - GAP * (float)(c - 1)) / (float)c;
}
// Titulo + meta embaixo da capa: medido (a escala de texto dos Ajustes pode
// engordar as linhas) e nunca menos que o TXT_H de sempre.
static float textoCartaoH(void) {
  static float memo;
  static Uint32 memoEm;
  float h;
  if (memoEm && memoEm == agoraQuadro) return memo;   // uma medida por quadro
  h = (float)txt_linha(TXT_BODY, "Ag", 243, 242, 239, 255).h + (float)txt_linha(TXT_CAPTION2, "Ag", 243, 242, 239, 255).h + 34.0f;
  memo = h > TXT_H ? h : TXT_H; memoEm = agoraQuadro;
  return memo;
}
// O DESTAQUE. Deitado (TV, tablet, celular deitado): a arte ate HEROI_ART_H
// com o texto por cima, a esquerda. Em pe: faixa 16:9 na largura inteira e o
// texto embaixo dela (titulo com duas linhas reservadas, para a fileira de
// baixo nao pular quando o video troca).
static float heroiTituloLead(void) { return retrato() ? (float)NV_LD_TITULO3 + 4.0f : 76.0f; }
static float heroiArteH(void) { return retrato() ? NV_TELA_W * 9.0f / 16.0f : HEROI_ART_H; }
static float heroiBotY(void) {   // topo dos botoes, na tela, sem rolagem
  if (!retrato()) return HEROI_BOT_Y;
  return heroiArteH() + 24.0f + 40.0f + heroiTituloLead() * 2.0f + 12.0f + 40.0f + 24.0f;
}
static float heroiSecH(void) {
  if (!retrato()) return HEROI_SEC_H;
  return heroiBotY() + BOTAO_H_PRIMARIO + 48.0f - CONT_Y0;
}
static float alturaSecao(const Secao *s) {
  if (s->tipo == SEC_HEROI) return heroiSecH();
  if (s->tipo == SEC_CANAIS) return CABECA_H + CANAL_D + 56.0f + SEC_GAP;
  return CABECA_H + capaH(cartaoFileiraW()) + textoCartaoH() + SEC_GAP;
}
static float alturaFileiraGrade(void) { return capaH(cartaoGradeW()) + textoCartaoH() + GAP; }
// A grade tem um cabecalho (nome da aba, do canal ou da busca).
static float topoGrade(void) { return CONT_Y0 + CABECA_H + 8.0f; }

// PAGINA DO VIDEO. Deitado: capa a esquerda e "A seguir" numa coluna a
// direita. Em pe: tudo numa coluna (rolagem pag.rolY), "A seguir" embaixo.
static float listaW(void) { return retrato() ? larguraConteudo() : LISTA_W; }

// --- o destaque que alterna --------------------------------------------------------
static int heroiIdx(const Secao *s) { return heroi.atual >= 0 && heroi.atual < s->n ? heroi.atual : 0; }
static void heroiIr(const Secao *s, int i, Uint32 agora) {
  if (!s->n || i == heroiIdx(s)) return;
  heroi.ant = heroiIdx(s);
  heroi.atual = ((i % s->n) + s->n) % s->n;
  heroi.trocaEm = agora ? agora : 1u;
  heroi.desde[heroi.atual] = heroi.trocaEm;
  snprintf(heroi.id, sizeof heroi.id, "%s", s->itens[heroi.atual].id);
}

// --- navegacao --------------------------------------------------------------------
static int posicoesTopo(void) { int v[ABAS_MAX]; return abasDoModo(v) + 3; }   // + busca + ajustes + conta/perfil
// Os botoes da ponta (ajustes, conta) que o ultimo desenho da barra mostrou: o
// foco das setas so para no que esta na tela (desenharTopo).
static int topoAjVis = 1, topoAvVis = 1;
static int topoVisivel(int pos, int nAbas) {
  if (pos < 0) return 0;
  if (pos <= nAbas) return 1;
  if (pos == nAbas + 1) return topoAjVis;
  if (pos == nAbas + 2) return topoAvVis;
  return 0;
}

static int contaModal, contaFoco;
static void abrirContaModal(void) { contaModal = 1; contaFoco = 0; }
static void fecharContaModal(void) { contaModal = 0; }
static void acaoContaModal(int idx) {
  int lig = ytconta_ligada();
  fecharContaModal();
  if (idx == 0) {
    if (lig) { ytconta_garantir(1); ilha_avisar("ytconta_sync", ILHA_INFO, "aj_refresh-cw", i18n("Sincronizando conta do YouTube…"), 2600u, 0); }
    else ajustes_pedir_abrir_modulo(5);
  } else if (idx == 1) {
    ajustes_pedir_abrir_modulo(lig ? 5 : 3);
  }
}
static void toqueContaLt(int a, int b) { (void)a; (void)b; abrirContaModal(); }
static void toqueContaItemLt(int a, int b) { (void)b; acaoContaModal(a); }
static void toqueContaFecharLt(int a, int b) { (void)a; (void)b; fecharContaModal(); }

static void irParaTopo(void) {
  int v[ABAS_MAX], n = abasDoModo(v);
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
      LtItem *h = &s->itens[heroiIdx(s)];
      if (s->col == 0) tocarItem(h, 0);
      else { ltbib_depois_alternar(b, modo, h, (long long)time(NULL)); legacytube_bib_gravar(); proximaCopia = 0; }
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
      case SDLK_RIGHT:
        if (s && s->col < (s->tipo == SEC_HEROI ? 1 : s->n - 1)) s->col++;
        // Depois do ultimo botao do destaque: o proximo video dele.
        else if (s && s->tipo == SEC_HEROI && s->n > 1) heroiIr(s, heroiIdx(s) + 1, SDL_GetTicks());
        break;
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
    // Qualidade, velocidade e reproducao automatica sao os AJUSTES do
    // LegacyTube (step 3: Ajustes > Reproducao > LegacyTube e o hub Legacy+).
    case CH_QUALIDADE: ajustes_lt_qualidade_definir((ajustes_lt_qualidade() + 1) % 7); return;
    case CH_LEGENDAS: b->legendas = !b->legendas; break;
    case CH_VELOCIDADE: ajustes_lt_velocidade_definir((ajustes_lt_velocidade() + 1) % LTP_VEL_N); return;
    case CH_AUTO:
      ajustes_lt_autoplay_definir(!ajustes_lt_autoplay());
      if (!ajustes_lt_autoplay()) pag.contaFim = 0;
      return;
    default: return;
  }
  legacytube_bib_gravar();
}

static void tocarProximo(void) {
  if (pag.nRel <= 0) return;
  { LtItem it = pag.rel[0];
    pag.contaFim = 0;
    legacytube_autoplay_marcar(it.id);   // mini player: o proximo do canto volta ao canto
    // O proximo voa da miniatura dele na coluna "A seguir".
    if (rel0RectEm) { focoRect = rel0Rect; focoRectEm = SDL_GetTicks(); }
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
      case SDLK_UP:
        if (pag.lista > 0) pag.lista--;
        else if (retrato()) pag.zona = PZ_CHIPS;   // em pe a lista fica embaixo dos chips
        break;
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
      case SDLK_DOWN:
        if (pag.zona == PZ_ACOES) pag.zona = PZ_CHIPS;
        else if (retrato() && pag.nRel > 0) { pag.zona = PZ_LISTA; if (pag.lista >= pag.nRel) pag.lista = 0; }
        break;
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

// A faixa de sugestoes por cima do teclado da busca. 1 = a tecla foi dela.
static int eventoSugestoes(const SDL_Event *e) {
  SDL_Keycode k;
  if (!digitando || !sugN || e->type != SDL_KEYDOWN) return 0;
  k = e->key.keysym.sym;
  if (sugFoco < 0) {
    if (k == SDLK_UP && teclado_foco_no_topo()) { sugFoco = 0; return 1; }
    return 0;
  }
  if (sugFoco >= sugN) sugFoco = sugN - 1;
  switch (k) {
    case SDLK_LEFT: if (sugFoco > 0) sugFoco--; return 1;
    case SDLK_RIGHT: if (sugFoco < sugN - 1) sugFoco++; return 1;
    case SDLK_DOWN: case SDLK_ESCAPE: case SDLK_AC_BACK: case SDLK_BACKSPACE: sugFoco = -1; return 1;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (!e->key.repeat) { char q[96]; snprintf(q, sizeof q, "%s", sugV[sugFoco]); sugFoco = -1; teclado_concluir_com(q); }
      return 1;
    case SDLK_UP: return 1;
    default: return 0;   // letras do teclado fisico: seguem para o campo
  }
}

void legacytubeui_evento(const SDL_Event *e) {
  int v[ABAS_MAX], nAbas = abasDoModo(v);
  pediuRelogio = 0;
  if (teclado_aberto()) {
    if (eventoSugestoes(e)) return;
    if (e->type == SDL_KEYDOWN) sugFoco = -1;
    teclado_evento(e);
    return;
  }
  // A janela da conta fica por cima de tudo: o OK (e o segurar) e dela, nunca
  // do cartao por baixo.
  if (contaModal) {
    SDL_Keycode ck;
    ctxhold_cancelar(&hold);
    if (e->type != SDL_KEYDOWN) return;
    ck = e->key.keysym.sym;
    if (ck == SDLK_AC_BACK || ck == SDLK_ESCAPE || ck == SDLK_BACKSPACE) { fecharContaModal(); return; }
    switch (ck) {
      case SDLK_UP: if (contaFoco > 0) contaFoco--; break;
      case SDLK_DOWN: if (contaFoco < 2) contaFoco++; break;
      case SDLK_RETURN: case SDLK_KP_ENTER: if (!e->key.repeat) acaoContaModal(contaFoco); break;
      default: break;
    }
    return;
  }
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
  heroi.ultimaTecla = SDL_GetTicks();   // o destaque so gira de controle parado
#ifdef NV_TOUCH_UI
  if (toquerol_navegacao(e)) toqueLimpar();   // seta de novo: a rolagem volta a seguir o foco
#endif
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
        consulta[0] = 0; irParaTopo(); cursorTopo = nAbas; proximaCopia = 0; recomecarEntrada();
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
    case SDLK_RIGHT: {
      int c = cursorTopo + 1, np = posicoesTopo();
      while (c < np && !topoVisivel(c, nAbas)) c++;   // botao fora da tela nao pega o foco
      if (c < np) cursorTopo = c;
      if (cursorTopo < nAbas) irAba(v[cursorTopo]);
      break;
    }
    case SDLK_LEFT:
      if (abaEmpilhada()) voltarDaPilha();
      else if (cursorTopo > 0) {
        cursorTopo--;
        while (cursorTopo > nAbas && !topoVisivel(cursorTopo, nAbas)) cursorTopo--;
        if (cursorTopo < nAbas) irAba(v[cursorTopo]);
      }
      else sair = 1;
      break;
    case SDLK_RETURN: case SDLK_KP_ENTER:
      if (!topoVisivel(cursorTopo, nAbas)) break;
      if (cursorTopo == nAbas) { if (aba != ABA_INICIO) irAba(ABA_INICIO); abrirBusca(); }
      else if (cursorTopo == nAbas + 1) ajustes_pedir_abrir_modulo(3);
      else if (cursorTopo == nAbas + 2) abrirContaModal();
      else if (v[cursorTopo] == ABA_INSCRICOES || v[cursorTopo] == ABA_AO_VIVO || v[cursorTopo] == ABA_MUSICA ||
               v[cursorTopo] == ABA_JOGOS || v[cursorTopo] == ABA_NOTICIAS || v[cursorTopo] == ABA_ESPORTES ||
               v[cursorTopo] == ABA_SHORTS) {
        if (aba != v[cursorTopo]) irAba(v[cursorTopo]);
        garantirAba(v[cursorTopo], SDL_GetTicks(), 1);   // OK na aba: atualiza
      }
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
// O DeArrow vale tambem aqui (o titulo guardado e o do YouTube).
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
  if (modo == LT_VIDEOS) ltda_aplicar(s->itens, s->n, ajustes_lt_dearrow_titulos(), ajustes_lt_dearrow_capas());
}

static void secaoDoSlot(Secao *s, int slot) {
  static LtItem todos[LT_MAX_ITENS];
  int est = legacytube_estado_slot(slot), n = legacytube_itens_slot(slot, todos, LT_MAX_ITENS);
  // Filtrados os 40 da rede, a fileira mostra ate SEC_MAX (o filtro nao a esvazia a toa).
  n = limparLista(todos, NULL, n, 1, 1);
  s->n = n < SEC_MAX ? n : SEC_MAX;
  memcpy(s->itens, todos, sizeof(LtItem) * (size_t)s->n);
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
  { int novo = strcmp(s->titulo, nova->titulo) || s->tipo != nova->tipo;
    if (novo) { s->col = 0; s->rolX = 0.0f; memset(s->ra, 0, sizeof s->ra); }
    // Os cartoes chegaram agora (ou a fileira e outra): sobem em cascata, nunca
    // antes da vez da fileira na entrada da tela.
    if (novo || (!s->n && nova->n)) {
      Uint32 vez = entradaEm + (Uint32)((float)nSecs * ENTRA_FIL_MS);
      Uint32 agora = SDL_GetTicks();
      s->entraEm = (Sint32)(vez - agora) > 0 ? vez : (agora ? agora : 1u);
    } }
  snprintf(s->titulo, sizeof s->titulo, "%s", nova->titulo);
  snprintf(s->kicker, sizeof s->kicker, "%s", nova->kicker);
  s->tipo = nova->tipo; s->kiosk = nova->kiosk;
  memcpy(s->itens, nova->itens, sizeof(LtItem) * (size_t)nova->n);
  memcpy(s->prog, nova->prog, sizeof(float) * (size_t)nova->n);
  if (nova->tipo == SEC_LISTAS) memcpy(s->ref, nova->ref, sizeof s->ref[0] * (size_t)nova->n);
  if (nova->tipo == SEC_HEROI) memcpy(s->kick, nova->kick, sizeof s->kick);
  s->n = nova->n; s->carregando = nova->carregando;
  if (s->tipo == SEC_HEROI) { if (s->col > 1) s->col = 1; }
  else if (s->col >= s->n) s->col = s->n ? s->n - 1 : 0;
  nSecs++;
}

static void secaoNova(Secao *t, int tipo, const char *titulo) {
  t->tipo = tipo; t->kiosk = -1; t->n = 0; t->carregando = 0; t->kicker[0] = 0;
  snprintf(t->titulo, sizeof t->titulo, "%s", titulo);
}

// "Em alta · US" ao lado do titulo: o YouTube Charts nao tem parada do pais
// pedido (PH, SG, MY...) e a fileira de musica/filmes veio de outro pais.
static void etiquetaPais(Secao *t, int slot) {
  char cc[4];
  t->kicker[0] = 0;
  if (legacytube_pais_reserva_slot(slot, cc, sizeof cc)) snprintf(t->kicker, sizeof t->kicker, i18n("Em alta · %s"), cc);
}

// O DESTAQUE: ate HEROI_N videos — o mais novo das inscricoes e o primeiro
// de cada fileira em alta ja carregada (sem repetir video).
static int destaqueTem(const Secao *t, const char *id) {
  for (int i = 0; i < t->n; i++) if (!strcmp(t->itens[i].id, id)) return 1;
  return 0;
}
// O primeiro da fileira que passa nos filtros (com o DeArrow), para o destaque.
static int primeiroLimpo(int slot, LtItem *um) {
  static LtItem v[LT_MAX_ITENS];
  int n = limparLista(v, NULL, legacytube_itens_slot(slot, v, LT_MAX_ITENS), 1, 1);
  if (n < 1) return 0;
  *um = v[0];
  return 1;
}
static void montarDestaque(Secao *t) {
  static const int ordem[] = { LT_K_MUSICA, LT_K_GAMES, LT_K_FILMES, LT_K_PODCASTS };
  const char *nomes[LT_KIOSKS];
  int carregando = 0;
  LtItem um;
  nomes[LT_K_AO_VIVO] = i18n("Ao vivo"); nomes[LT_K_MUSICA] = i18n("Música em alta");
  nomes[LT_K_GAMES] = i18n("Jogos"); nomes[LT_K_PODCASTS] = i18n("Podcasts");
  nomes[LT_K_FILMES] = i18n("Filmes e séries");
  secaoNova(t, SEC_HEROI, "destaque");
  memset(t->prog, 0, sizeof t->prog);
  if (legacytube_bib()->nSubs) {
    int est = legacytube_estado_slot(LT_SLOT_FEED);
    if (primeiroLimpo(LT_SLOT_FEED, &um)) {
      t->itens[t->n] = um;
      snprintf(t->kick[t->n], sizeof t->kick[0], "%s", i18n("Novo das suas inscrições"));
      t->n++;
    } else carregando = est == LT_CARREGANDO;
  }
  for (int i = 0; t->n < HEROI_N && i < (int)(sizeof ordem / sizeof ordem[0]); i++) {
    int est = legacytube_estado_slot(LT_SLOT_K0 + ordem[i]);
    if (primeiroLimpo(LT_SLOT_K0 + ordem[i], &um)) {
      if (destaqueTem(t, um.id)) continue;
      t->itens[t->n] = um;
      if (um.vivo) snprintf(t->kick[t->n], sizeof t->kick[0], "%s \xc2\xb7 %s", i18n("Ao vivo"), nomes[ordem[i]]);
      else snprintf(t->kick[t->n], sizeof t->kick[0], "%s \xc2\xb7 %s", i18n("Em alta"), nomes[ordem[i]]);
      t->n++;
    } else if (est == LT_CARREGANDO) carregando = 1;
  }
  for (int i = 0; i < t->n; i++) {
    const LtbEntrada *h = ltbib_hist_achar(legacytube_bib(), t->itens[i].id);
    if (h && h->dur > 0) t->prog[i] = (float)(h->pos / h->dur);
  }
  t->carregando = !t->n && carregando;
}

// O video da vez continua o mesmo quando a lista do destaque muda (chegou
// uma fileira): o indice segue o id.
static void heroiSincronizar(const Secao *s, Uint32 agora) {
  if (!s->n) { heroi.atual = heroi.ant = 0; heroi.id[0] = 0; return; }
  for (int i = 0; i < s->n; i++)
    if (heroi.id[0] && !strcmp(s->itens[i].id, heroi.id)) {
      if (i != heroi.atual) { heroi.ant = i; heroi.atual = i; }
      return;
    }
  if (heroi.atual >= s->n) heroi.atual = 0;
  heroi.ant = heroi.atual;
  snprintf(heroi.id, sizeof heroi.id, "%s", s->itens[heroi.atual].id);
  heroi.desde[heroi.atual] = agora ? agora : 1u;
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
  return i18n("Conecte a Conta do YouTube em Ajustes para ver suas playlists");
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
      secaoDoSlot(&tmp, LT_SLOT_K0 + ordem[i]);
      if (ordem[i] == LT_K_MUSICA || ordem[i] == LT_K_FILMES) etiquetaPais(&tmp, LT_SLOT_K0 + ordem[i]);
      secaoAcrescentar(&tmp);
    }
  } else {
    secaoNova(&tmp, SEC_CARTOES, i18n("Tocadas recentemente"));
    secaoDaBib(&tmp, b->hist, b->nHist, 0, 0); secaoAcrescentar(&tmp);
    secaoNova(&tmp, SEC_CARTOES, i18n("Salvas"));
    secaoDaBib(&tmp, b->depois, b->nDepois, 0, 0); secaoAcrescentar(&tmp);
    secaoNova(&tmp, SEC_CARTOES, i18n("Música em alta"));
    secaoDoSlot(&tmp, LT_SLOT_K0 + LT_K_MUSICA);
    etiquetaPais(&tmp, LT_SLOT_K0 + LT_K_MUSICA); secaoAcrescentar(&tmp);
  }
  for (int i = nSecs; i < antes && i < MAX_SEC; i++) secs[i].titulo[0] = 0;
  if (fSec >= nSecs) fSec = nSecs ? nSecs - 1 : 0;
  if (nSecs && secs[0].tipo == SEC_HEROI) heroiSincronizar(&secs[0], agora);
}

static int slotDaGrade(void) {
  switch (aba) {
    case ABA_INSCRICOES: return LT_SLOT_FEED;
    case ABA_AO_VIVO: return LT_SLOT_K0 + LT_K_AO_VIVO;
    case ABA_MUSICA: return LT_SLOT_K0 + LT_K_MUSICA;
    case ABA_JOGOS: return LT_SLOT_K0 + LT_K_GAMES;
    case ABA_NOTICIAS: return LT_SLOT_T0 + LT_T_NOTICIAS;
    case ABA_ESPORTES: return LT_SLOT_T0 + LT_T_ESPORTES;
    case ABA_SHORTS: return LT_SLOT_T0 + LT_T_SHORTS;
    case ABA_CANAL: return LT_SLOT_CANAL;
    case ABA_INICIO: return LT_SLOT_INICIO;
    default: return -1;
  }
}

static void montarGrade(void) {
  LtBib *b = legacytube_bib();
  int slot = slotDaGrade(), antes = nGrade;
  nGrade = 0;
  memset(gradeProg, 0, sizeof gradeProg);
  if (slot >= 0) {
    // O canal aberto de proposito nao e filtrado (so ganha o DeArrow).
    nGrade = legacytube_itens_slot(slot, grade, LT_MAX_ITENS);
    nGrade = limparLista(grade, NULL, nGrade, aba != ABA_CANAL, aba != ABA_SHORTS);
  }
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
  // A grade que acabou de chegar faz a onda (a aba nova ja a recomecou).
  if (!antes && nGrade && revela_onda_fim(gradeEntraEm, SDL_GetTicks())) {
    Uint32 a = SDL_GetTicks();
    gradeEntraEm = a ? a : 1u;
    memset(gradeRa, 0, sizeof gradeRa);
  }
}

static void montarPagina(void) {
  if (!pag.aberta) return;
  pag.estRel = legacytube_estado_slot(LT_SLOT_RELAC);
  pag.nRel = legacytube_itens_slot(LT_SLOT_RELAC, pag.rel, SEC_MAX);
  pag.nRel = limparLista(pag.rel, NULL, pag.nRel, 1, 1);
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

// A arte do destaque: a capa maxres (1280 px de teto, 960 na GPU fraca) e,
// enquanto ela nao vem ou quando o video nao tem maxres, a capa do cartao
// (ja no cache pelas fileiras). Devolve a textura e o aspecto.
static GLuint heroiTex(const LtItem *it, float *asp) {
  char u[96];
  GLuint t;
  if (it->id[0] && strlen(it->id) < 20) {
    snprintf(u, sizeof u, "https://i.ytimg.com/vi/%s/maxresdefault.jpg", it->id);
    if (!tex_falhou(u) && (t = tex_obter_larg(u, ptv_gpu_fraca_atual() ? 960.0f : 1280.0f))) { *asp = tex_aspecto(u); return t; }
  }
  if (it->capa[0] && (t = tex_obter_larg(it->capa, CARD_W))) { *asp = tex_aspecto(it->capa); return t; }
  return 0;
}

// O DESTAQUE GIRA de controle parado (HEROI_MS sem tecla e desde a ultima
// troca), so com ele na tela e nada por cima; a arte do proximo e pedida 1,5 s
// antes e a troca espera ela chegar (nunca cruza para o vazio). Com animacoes
// reduzidas ele nao gira sozinho (DIREITA no ultimo botao ainda troca).
static void heroiPasso(float dt, Uint32 agora) {
  Secao *s = nSecs && secs[0].tipo == SEC_HEROI ? &secs[0] : NULL;
  int n = s ? s->n : 0;
  for (int i = 0; i < HEROI_N; i++) {
    float alvo = i < n ? (i == heroiIdx(s) ? 39.0f : 9.0f) : 0.0f;
    if (heroi.pontoW[i] <= 0.0f) heroi.pontoW[i] = alvo;
    heroi.pontoW[i] = anim_mola2(&heroi.pontoV[i], heroi.pontoW[i], alvo, dt, 14.0f);
  }
  if (!s || n < 2 || !emPrateleiras() || aba != ABA_INICIO || pag.aberta || menuAberto ||
      teclado_aberto() || pa_nivel() == PA_PARADO || rolY > heroiSecH() * 0.6f) return;
  { Uint32 parado = agora - heroi.ultimaTecla, desde = agora - heroi.trocaEm;
    Uint32 falta = parado < desde ? parado : desde;
    int prox = (heroiIdx(s) + 1) % n;
    float asp;
    if (falta + 1500u < HEROI_MS) return;
    if (!heroiTex(&s->itens[prox], &asp) || falta < HEROI_MS) return;
    heroiIr(s, prox, agora); }
}

void legacytubeui_atualizar(float dt, Uint32 agora) {
  agoraQuadro = agora;
  if (teclado_aberto()) teclado_atualizar(dt, agora);
  // SUGESTOES: o texto parado ha 350 ms (2 letras ou mais) pede as do
  // YouTube; as da faixa ficam ate as do texto novo chegarem.
  if (digitando && teclado_aberto()) {
    const char *t = teclado_texto();
    char nv[8][96];
    int n;
    if (strcmp(t, sugTexto)) { snprintf(sugTexto, sizeof sugTexto, "%s", t); sugDesde = agora; sugFoco = -1; }
    else if (strlen(sugTexto) >= 2 && strcmp(sugTexto, sugPedido) && agora - sugDesde >= 350u) {
      snprintf(sugPedido, sizeof sugPedido, "%s", sugTexto);
      legacytube_sugestoes_pedir(modo, sugTexto);
    }
    n = legacytube_sugestoes(sugTexto, nv, 8);
    if (n > 0) { memcpy(sugV, nv, sizeof nv[0] * (size_t)n); sugN = n; }
    else if (strlen(sugTexto) < 2) sugN = 0;
    if (sugFoco >= sugN) sugFoco = sugN - 1;
  }
  if (digitando && !teclado_aberto()) {
    int r = teclado_resultado();
    digitando = 0;
    sugN = 0; sugFoco = -1;
    if (r == TECLADO_PRONTO) {
      snprintf(consulta, sizeof consulta, "%s", teclado_texto());
      fIdx = 0; rolY = alvoY = 0.0f; proximaCopia = 0;
      if (consulta[0]) { legacytube_buscar(modo, consulta); zona = Z_CONTEUDO; recomecarEntrada(); }
    }
  }
  if (ctxhold_passo(&hold, agora, 1)) { if (abrirMenu(itemFocado())) ctxhold_cancelar(&hold); }
  if (!legacytube_resolvendo()) abrindoId[0] = 0;
  // REPRODUCAO AUTOMATICA: o video da pagina acabou no fim.
  { char id[24];
    if (legacytube_terminou(id, sizeof id) && pag.aberta && !strcmp(id, pag.it.id) &&
        ajustes_lt_autoplay() && pag.nRel > 0 && !menuAberto)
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
#ifdef NV_TOUCH_UI
    if (toquerol_livre(&toqV)) alvoY = rolY;   // o dedo rolou: fica onde ele deixou
#endif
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
#ifdef NV_TOUCH_UI
      if (toquerol_livre(&toqH[i])) continue;
#endif
      secs[i].rolX = aproxima(secs[i].rolX, alvoX, dt);
    } }
  // "A seguir": o item em foco dentro da coluna.
  if (pag.aberta && !retrato()) {
    float util = BASE_Y - CONT_Y0 - 96.0f, y = (float)pag.lista * LISTA_LH, alvo = pag.rolLista;
    if (y < alvo) alvo = y;
    else if (y + LISTA_LH > alvo + util) alvo = y + LISTA_LH - util;
#ifdef NV_TOUCH_UI
    if (toquerol_livre(&toqLista)) alvo = pag.rolLista;
#endif
    pag.rolLista = aproxima(pag.rolLista, alvo, dt);
  }
  // Em pe a pagina do video e uma coluna: o que tem o foco cabe na tela
  // (pagFocoY/H e pagAltura vem do ultimo desenho).
  if (pag.aberta && retrato()) {
    float util = NV_TELA_H - 36.0f - CONT_Y0, alvo = pag.alvoPag;
    if (pag.zona == PZ_ACOES) alvo = 0.0f;
    else if (pagFocoY < alvo) alvo = pagFocoY - 24.0f;
    else if (pagFocoY + pagFocoH > alvo + util) alvo = pagFocoY + pagFocoH - util + 24.0f;
    if (alvo > pagAltura - util) alvo = pagAltura - util;
    if (alvo < 0.0f) alvo = 0.0f;
#ifdef NV_TOUCH_UI
    if (toquerol_livre(&toqPag)) alvo = pag.rolPag;
#endif
    pag.alvoPag = alvo;
    pag.rolPag = aproxima(pag.rolPag, alvo, dt);
  }
  heroiPasso(dt, agora);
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
static float kickerEm(TxtEstilo est, const char *s, float x, float y, float a, float trk) {
  char up[160];
  float r, g, b;
  ajustes_acento_marca(&r, &g, &b);
  idioma_maiusc_em(ajustes_idioma(), up, sizeof up, s);
  return txt_tracking(est, up, (int)(r * 255.0f), (int)(g * 255.0f), (int)(b * 255.0f), x, y, a, trk);
}

// --- toque e ponteiro ---------------------------------------------------------------------
// Cada tela registra, no desenho, o que da para tocar (ponteiro.h): tocar =
// focar + OK, o mesmo caminho das setas. Na TV sem ponteiro, custo zero.
static int toqueLivre(void) { return !menuAberto && !teclado_aberto(); }
static void alvoToque(GfxRect r, PonteiroFn focar, PonteiroFn ativar, int a, int b) {
  // No celular o alvo cresce ate ALVO_MIN de altura, centrado no desenho.
  if (movel() && r.h < ALVO_MIN) { r.y -= (ALVO_MIN - r.h) * 0.5f; r.h = ALVO_MIN; }
  ponteiro_alvo(r.x, r.y, r.w, r.h, focar, ativar, a, b);
}
static void toqueAba(int i, int b) {
  int v[ABAS_MAX], n = abasDoModo(v);
  (void)b;
  if (pag.aberta || !toqueLivre()) return;
  zona = Z_TOPO; cursorTopo = i;
  if (i < n) irAba(v[i]);
}
static void toqueCartao(int sec, int col) {
  if (pag.aberta || !toqueLivre()) return;
  zona = Z_CONTEUDO;
  if (emPrateleiras()) {
    if (sec < 0 || sec >= nSecs) return;
    fSec = sec;
    if (col >= 0 && col < (secs[sec].tipo == SEC_HEROI ? 2 : secs[sec].n)) secs[sec].col = col;
  } else if (col >= 0 && col < nGrade) fIdx = col;
}
static void toquePontos(int a, int b) {
  (void)a; (void)b;
  if (nSecs && secs[0].tipo == SEC_HEROI && secs[0].n > 1) {
    heroi.ultimaTecla = SDL_GetTicks();
    heroiIr(&secs[0], heroiIdx(&secs[0]) + 1, heroi.ultimaTecla);
  }
}
static void toquePagina(int z, int i) {
  if (!pag.aberta || !toqueLivre() || pag.contaFim) return;
  pag.zona = z;
  if (z == PZ_ACOES) pag.acao = i;
  else if (z == PZ_CHIPS) pag.chip = i;
  else pag.lista = i;
}
static void toqueMenu(int i, int b) { (void)b; if (menuAberto && i >= 0 && i < menuN) menuFoco = i; }
static void toqueFecharMenu(int a, int b) { (void)a; (void)b; menuAberto = 0; }
#ifdef NV_TOUCH_UI
static int toqueRolar(const PonteiroRolagem *e) {
  if (pag.aberta) return toquerol_evento(retrato() ? &toqPag : &toqLista, e);
  if (e->fase == PONT_ROL_INICIO) {
    if (toquerol_evento(&toqTopo, e)) return 1;
    for (int i = 0; i < nSecs; i++) if (toquerol_evento(&toqH[i], e)) return 1;
    return toquerol_evento(&toqV, e);
  }
  if (toqTopo.livre && toquerol_evento(&toqTopo, e)) return 1;
  for (int i = 0; i < nSecs; i++) if (toqH[i].livre && toquerol_evento(&toqH[i], e)) return 1;
  return toquerol_evento(&toqV, e);
}
#endif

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
// faixas). Sem textura, o ESQUELETO cintilando (gfx_esqueleto; parado com
// animacoes reduzidas); quando ela chega depois da espera, esvanece em ~220
// ms por cima dele (revela_arte), em vez de trocar num quadro. `larg` = a
// largura de decodificacao (a do cartao em repouso: o cartao que cresce no
// foco nao pede outra copia).
static void arte(GfxRect r, const char *url, float larg, float f, float raio, int icone, RevelaArte *ra) {
  GLuint tex = url && url[0] ? tex_obter_larg(url, larg) : 0;
  float a = ra ? revela_arte(ra, tex != 0, agoraQuadro) : (tex ? 1.0f : 0.0f);
  if (a < 0.999f) {
    gfx_esqueleto(r, raio, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 1.0f);
    if (!tex && icone) {
      float d = fminf(36.0f, r.h * 0.3f);
      gfx_icone((GfxRect){ r.x + (r.w - d) * 0.5f, r.y + (r.h - d) * 0.5f, d, d },
                modo == LT_MUSICA ? "aj_music" : "aj_video", 0.953f, 0.949f, 0.937f, 0.35f);
    }
  }
  if (tex) {
    gfx_tex_aspect_atual = tex_aspecto(url);
    gfx_card_forcar_cover_atual = 1.0f;
    gfx_rect(r, tex, GFX_CARD, f, 0.0f, 0.0f, raio, 0, 0, 0, a);
    gfx_card_forcar_cover_atual = 0.0f;
    gfx_tex_aspect_atual = 0.0f;
  }
}

// A sombra que cai sob o item em foco (NV_FOCO_SOMBRA / NV_SOMBRA_DY). Fora na
// GPU fraca e nos efeitos minimos: e uma mancha grande por quadro.
static void sombraFoco(GfxRect r, float f) {
  if (f <= 0.01f || gfx_efeitos_minimos() || ptv_gpu_fraca_atual()) return;
  gfx_rect((GfxRect){ r.x - NV_FOCO_SOMBRA * 0.5f, r.y + NV_SOMBRA_DY - NV_FOCO_SOMBRA * 0.3f,
                      r.w + NV_FOCO_SOMBRA, r.h + NV_FOCO_SOMBRA },
           0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, 0, 0, 0, NV_SOMBRA_ALFA * f);
}

// O contorno do foco: o anel/vidro dos Ajustes (Foco no cartaz = anel) ou, no
// padrao, o contorno BRANCO de 3 px por fora da peca (o do mockup).
static void contornoFoco(GfxRect r, float raio, float f) {
  if (f <= 0.01f) return;
  if (ajustes_borda_foco()) foco_anel(r, raio, f, 1.0f);
  else gfx_anel_fora(r, raio, 0.0f, 3.0f, 1.0f, 1.0f, 1.0f, 0.92f * f);
}

// O cartao em foco CRESCE 12% e SOBE (a mola de foco da app), com a sombra, o
// contorno e a luz que varre uma vez por foco (revela_varre; so no nivel
// rico); o titulo desce e acende embaixo dele.
static void cartao(float x, float y, float cw, const LtItem *it, float prog, int focado, RevelaArte *ra) {
  float ch = capaH(cw), f = focado ? focoT : 0.0f, raio = 14.0f / ch;
  GfxRect capa = pa_rect_escala((GfxRect){ x, y, cw, ch }, 1.0f + (CARTAO_ESC - 1.0f) * f, CARTAO_SOBE * f);
  char dur[24], meta[200];
  TxtLinha tt, tm;
  sombraFoco(capa, f);
  if (focado && pa_nivel() == PA_RICO) gfx_varre_atual = revela_varre(&varre, (int)(focoChave & 0x7fffffffu), agoraQuadro);
  arte(capa, it->capa, cw, f, raio, 1, ra);
  gfx_varre_atual = 0.0f;
  contornoFoco(capa, raio, f);
  if (focado) { focoRect = capa; focoRectEm = agoraQuadro ? agoraQuadro : 1u; }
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
  // Texto: titulo e "canal · visualizacoes · quando", descendo com o foco.
  metaTxt(it, 1, meta, sizeof meta);
  { float ty = y + ch + 12.0f + 12.0f * f;
    tt = txt_linha_corta(TXT_BODY, it->titulo, 243, 242, 239, 255, cw);
    txt_desenhar_alpha(tt, x, ty, 0.80f + 0.20f * f);
    if (meta[0]) {
      tm = txt_linha_corta(TXT_CAPTION2, meta, 243, 242, 239, 255, cw);
      txt_desenhar_alpha(tm, x, ty + tt.h + 4.0f, 0.55f);
    } }
}

// Cartao vazio enquanto a fileira chega: o esqueleto CINTILANDO da app.
static void cartaoEsqueleto(float x, float y, float cw) {
  float ch = capaH(cw);
  gfx_esqueleto((GfxRect){ x, y, cw, ch }, 14.0f / ch, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 0.75f);
  gfx_esqueleto((GfxRect){ x, y + ch + 16.0f, cw * 0.8f, 18.0f }, 0.5f, 1, 1, 1, 0.07f);
  gfx_esqueleto((GfxRect){ x, y + ch + 44.0f, cw * 0.5f, 14.0f }, 0.5f, 1, 1, 1, 0.05f);
}

// Canal da Biblioteca: o disco do avatar (com a inicial sem foto) e o nome.
static void cartaoCanal(float x, float y, const LtItem *it, int focado) {
  float f = focado ? focoT : 0.0f;
  GfxRect r = pa_rect_escala((GfxRect){ x + 20.0f, y, CANAL_D, CANAL_D }, 1.0f + NV_FOCO_ESCALA_P * f, CARTAO_SOBE * f);
  TxtLinha t;
  sombraFoco(r, f);
  if (it->avatar[0] && tex_obter_larg(it->avatar, CANAL_D)) arte(r, it->avatar, CANAL_D, f, 0.5f, 0, NULL);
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
  contornoFoco(r, 0.5f, f);
  t = txt_linha_corta(TXT_CAPTION, it->canal, 243, 242, 239, 255, CANAL_D + 40.0f);
  txt_desenhar_alpha(t, x + (CANAL_D + 40.0f - t.w) * 0.5f, y + CANAL_D + 18.0f + 10.0f * f, focado ? 1.0f : 0.78f);
}

// Pilula dos botoes.h com o "pop" do foco (cresce 8% em torno do centro).
static void pilulaPop(GfxRect r, const char *rot, const char *ic, float f, int prim, float a) {
  int t = f > 0.01f && !gfx_transformado();
  if (t) gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, 1.0f + 0.08f * f, 0.0f, 0.0f);
  botao_pilula(r, rot, ic, f, prim, 0, a);
  if (t) gfx_sem_transformar();
}
static void discoPop(GfxRect r, const char *ic, float f, float a) {
  int t = f > 0.01f && !gfx_transformado();
  if (t) gfx_transformar(r.x + r.w * 0.5f, r.y + r.h * 0.5f, 1.0f + 0.08f * f, 0.0f, 0.0f);
  botao_disco(r, ic, f, a);
  if (t) gfx_sem_transformar();
}

// --- a barra de cima (A27) ----------------------------------------------------------------
// Marca a esquerda, as abas numa CAPSULA DE VIDRO CENTRADA (a busca e o
// ultimo item dela) e o avatar da conta a direita. Sem lugar (celular em pe,
// tablet), a marca perde o nome e as abas viram icones — so a escolhida e a
// em foco mostram o nome. A busca em foco abre: o texto e o microfone (o
// teclado da busca tem "Falar").
static const char *iconeAba(int a) {
  switch (a) {
    case ABA_INICIO: return "aj_house";
    case ABA_INSCRICOES: return "aj_list-video";
    case ABA_AO_VIVO: return "aj_radio";
    case ABA_BIBLIOTECA: return "aj_library";
    case ABA_HISTORICO: return "aj_clock";
    case ABA_MUSICA: return "aj_music";
    case ABA_JOGOS: return "aj_gamepad-2";
    case ABA_NOTICIAS: return "aj_newspaper";
    case ABA_ESPORTES: return "aj_trophy";
    case ABA_SHORTS: return "aj_smartphone";
    default: return "aj_bookmark";
  }
}
static const char *nomeMarca(void) { return modo == LT_MUSICA ? "LegacyMusic" : "LegacyTube"; }
static void desenharMarca(float x, float yc, int comNome) {
  float ar, ag, ab, t;
  GfxRect m = { x, yc - 17.0f, 48.0f, 34.0f };
  ajustes_acento(&ar, &ag, &ab);
  t = ajustes_acento_tinta(&ar, &ag, &ab);
  gfx_cor(m, 0.30f, ar, ag, ab, 1.0f);
  gfx_icone((GfxRect){ m.x + 15.0f, m.y + 8.0f, 18.0f, 18.0f }, modo == LT_MUSICA ? "aj_music" : "aj_play", t, t, t, 1.0f);
  if (comNome) {
    TxtLinha l = txt_linha(TXT_AJ_TIT28, nomeMarca(), 243, 242, 239, 255);
    txt_desenhar(l, m.x + m.w + 14.0f, yc - l.h * 0.5f);
  }
}
static float larguraMarca(int comNome) {
  return comNome ? 48.0f + 14.0f + (float)txt_largura(TXT_AJ_TIT28, nomeMarca()) : 48.0f;
}

static void desenharAvatar(GfxRect d, float a) {
  if (ytconta_ligada()) {
    char nome[100], ini[8] = "?";
    float ar, ag, ab, t;
    TxtLinha l;
    ytconta_nome(nome, sizeof nome);
    if (nome[0]) {
      size_t k = 1;
      while (nome[k] && ((unsigned char)nome[k] & 0xC0) == 0x80 && k < 4) k++;
      memcpy(ini, nome, k); ini[k] = 0;
    }
    ajustes_acento(&ar, &ag, &ab);
    t = ajustes_acento_tinta(&ar, &ag, &ab);
    gfx_cor(d, 0.5f, ar, ag, ab, a);
    l = txt_linha(TXT_ILHA_INICIAL, ini, (int)(t * 255.0f), (int)(t * 255.0f), (int)(t * 255.0f), 255);
    txt_desenhar_alpha(l, d.x + (d.w - l.w) * 0.5f, d.y + (d.h - l.h) * 0.5f, a);
  } else {
    gfx_chrome(d, 0.5f, a);
    gfx_icone((GfxRect){ d.x + d.w * 0.5f - 12.0f, d.y + d.h * 0.5f - 12.0f, 24.0f, 24.0f }, "aj_user", 0.953f, 0.949f, 0.937f, 0.7f * a);
  }
}

static void toqueAjustesLt(int a, int b) { (void)a; (void)b; ajustes_pedir_abrir_modulo(3); }
// O alvo de uma aba/da busca cortado a capsula [x0, x1): o pedaco que a
// rolagem escondeu (por baixo da marca ou dos botoes) nao recebe o toque.
static void alvoToqueTrilha(GfxRect r, float x0, float x1, int i) {
  float a = fmaxf(r.x, x0), b = fminf(r.x + r.w, x1);
  if (b - a < 8.0f) return;
  r.x = a; r.w = b - a;
  alvoToque(r, toqueAba, NULL, i, 0);
}
static float topoRolX;
static void desenharTopo(float dt) {
  int v[ABAS_MAX], n = abasDoModo(v), sel = -1, focoTopo = zona == Z_TOPO && !pag.aberta && !menuAberto && !teclado_aberto();
  float p = pa_entrada(topoEm, 0.0f, 600.0f, agoraQuadro), top = NV_CHROME_TOP - 18.0f * (1.0f - p);
  float yc = top + NV_CHROME_H * 0.5f, pilH = NV_CHROME_H - 2.0f * NV_CHROME_INSET, pad = 22.0f;
  float xL = retrato() ? x0Conteudo() : fmaxf(x0Conteudo(), ajustes_ilha_x() + 202.0f), xDir = xDirConteudo();
  // A pilula da ilha (relogio + medidor de desempenho, avisos) no alto a
  // direita: abas, busca e botoes ficam a esquerda dela, a cada quadro.
  if (!retrato()) xDir = ilha_limite_dir(0.0f, top + NV_CHROME_H + 24.0f, 26.0f, xDir);
  // NO TOQUE a busca fica PRESA na ponta da capsula e so as abas rolam (com o
  // dedo): num carro os nomes nao cabem, a busca ia para depois da ultima aba,
  // fora da vista e sem alvo, e nao havia como puxa-la (dono, 24/12/2026).
  int presa = movel();
  float avD = movel() && !retrato() ? 72.0f : 52.0f, visW, fimAbas, xs[ABAS_MAX + 1], ws[ABAS_MAX + 1], trilhaX, trilhaW, fim, livre, totConteudo, reservaDir;
  float wNome[ABAS_MAX], wIcone = 76.0f, buscaF, buscaA, buscaW, og = gfx_opacidade_grupo;
  int comNome = !retrato(), soIcone = retrato(), n1 = n + 1;
  const char *ph = modo == LT_MUSICA ? i18n("Buscar músicas") : i18n("Buscar vídeos");
  for (int i = 0; i < n; i++) {
    wNome[i] = (float)txt_largura(TXT_BODY, nomeAba(v[i])) + 2.0f * pad;
    if (v[i] == abaDeBaixo()) sel = i;
  }
  // A busca: fechada = lupa (+ a consulta, se houver); aberta = + o texto e o microfone.
  { float wq = consulta[0] ? fminf(280.0f, (float)txt_largura(TXT_BODY, consulta)) + 12.0f : 0.0f;
    buscaF = 64.0f + wq;
    buscaA = 64.0f + fmaxf(wq, (float)txt_largura(TXT_BODY, consulta[0] ? consulta : ph) + 12.0f) + 48.0f; }
  // Mantem sempre a marca "LegacyTube" visivel na TV; a capsula rola de lado se tiver mais abas do que o vao ate o relogio.
  // A ponta direita guarda lugar para os DOIS botoes (ajustes e conta): eles
  // nunca somem com o foco ainda neles. Sem lugar, sai o nome da marca (o
  // logo fica).
  reservaDir = 2.0f * avD + 10.0f + 20.0f;
  livre = (xDir - reservaDir) - (xL + larguraMarca(comNome) + 24.0f);
  if (livre < 240.0f && comNome) { comNome = 0; livre = (xDir - reservaDir) - (xL + larguraMarca(comNome) + 24.0f); }
  fim = 0.0f;
  { float px = 0.0f;
    for (int i = 0; i < n; i++) {
      ws[i] = soIcone && i != sel && !(focoTopo && cursorTopo == i) ? wIcone : wNome[i];
      xs[i] = px; px += ws[i] + 2.0f;
    }
    fim = px; }
  // A busca abre so no que sobra (nunca empurra a capsula para fora).
  { float ext = 2.0f * NV_CHROME_INSET + fim + buscaF, sobra = livre - ext;
    float alvo = focoTopo && cursorTopo == n ? 1.0f : 0.0f;
    float aberta = buscaF + fmaxf(0.0f, fminf(buscaA - buscaF, sobra));
    buscaAbre = anim_mola2(&buscaAbreV, buscaAbre, alvo, dt, 16.0f);
    buscaW = buscaF + (aberta - buscaF) * anim_clamp(buscaAbre, 0.0f, 1.0f); }
  totConteudo = 2.0f * NV_CHROME_INSET + fim + buscaW;
  trilhaW = fminf(totConteudo, fmaxf(160.0f, livre));
  trilhaX = (NV_TELA_W - trilhaW) * 0.5f;
  { float mn = xL + larguraMarca(comNome) + 24.0f, mx = xDir - reservaDir - trilhaW;
    if (trilhaX > mx) trilhaX = mx;
    if (trilhaX < mn) trilhaX = mn;
    // Vao estreito demais (ilha muito larga): a capsula encolhe e rola, os
    // botoes saem (topoVisivel), mas nada passa por baixo da ilha.
    if (trilhaX + trilhaW > xDir) trilhaW = fmaxf(64.0f, xDir - trilhaX); }
  // Rolagem horizontal dentro da capsula quando ha muitas abas (ou o relogio expandiu).
  visW = presa ? trilhaW - buscaW - NV_CHROME_INSET : trilhaW;
  { float maxRol = fmaxf(0.0f, presa ? NV_CHROME_INSET + fim - visW : totConteudo - trilhaW), alvoR = topoRolX;
    int fIdx = focoTopo && !(presa && cursorTopo >= n) ? cursorTopo : (sel >= 0 ? sel : 0), solto = 0;
#ifdef NV_TOUCH_UI
    // O dedo puxou as abas: ficam onde ele deixou ate a aba mudar.
    { static int selAnt = -1;
      if (presa) {
        if (sel != selAnt) toquerol_limpar(&toqTopo);
        selAnt = sel;
        toquerol_vincular(&toqTopo, (GfxRect){ trilhaX, 0.0f, visW, top + NV_CHROME_H + 22.0f }, gfx_escala(), 0.0f, maxRol, 0, &topoRolX);
        solto = toquerol_livre(&toqTopo);
        alvoR = topoRolX;
      } }
#endif
    if (!solto && fIdx >= 0 && fIdx <= n) {
      float ix0 = (fIdx < n ? xs[fIdx] : fim) + NV_CHROME_INSET;
      float iw0 = (fIdx < n ? ws[fIdx] : buscaW);
      if (ix0 + iw0 - alvoR > visW - 12.0f) alvoR = ix0 + iw0 - visW + 12.0f;
      if (ix0 - alvoR < 12.0f) alvoR = ix0 - 12.0f;
    }
    alvoR = anim_clamp(alvoR, 0.0f, maxRol);
    topoRolX = ajustes_animacoes_reduzidas() || solto ? alvoR : anim_mola(topoRolX, alvoR, dt, 14.0f); }
  for (int i = 0; i < n; i++) xs[i] += trilhaX + NV_CHROME_INSET - topoRolX;
  xs[n] = presa ? trilhaX + visW : trilhaX + NV_CHROME_INSET + fim - topoRolX; ws[n] = buscaW;
  fimAbas = trilhaX + visW - 4.0f;
  gfx_opacidade_grupo = og * p;
  desenharMarca(xL, yc, comNome);
  gfx_chrome((GfxRect){ trilhaX, top, trilhaW, NV_CHROME_H }, 0.5f, 1.0f);
  gfx_recorte(trilhaX + 4.0f, top - 2.0f, visW - 8.0f, NV_CHROME_H + 4.0f);
  if (sel >= 0)
    gfx_cor((GfxRect){ xs[sel], top + NV_CHROME_INSET, ws[sel], pilH }, 0.5f, 0xf3 / 255.0f, 0xf2 / 255.0f, 0xef / 255.0f, 0.18f);
  // A capsula de foco desliza entre as abas e a busca (a mola do menu de cima).
  if (presa && cursorTopo == n) gfx_recorte(trilhaX + 4.0f, top - 2.0f, trilhaW - 8.0f, NV_CHROME_H + 4.0f);
  if (focoTopo && cursorTopo < n1) {
    if (capW <= 0.0f || ajustes_animacoes_reduzidas()) { capX = xs[cursorTopo]; capW = ws[cursorTopo]; capXv = capWv = 0.0f; }
    capX = anim_mola2(&capXv, capX, xs[cursorTopo], dt, 15.5f);
    capW = anim_mola2(&capWv, capW, ws[cursorTopo], dt, 15.5f);
    gfx_cor((GfxRect){ capX, top + NV_CHROME_INSET, capW, pilH }, 0.5f, 0xf3 / 255.0f, 0xf2 / 255.0f, 0xef / 255.0f, 1.0f);
  } else capW = 0.0f;
  if (presa) gfx_recorte(trilhaX + 4.0f, top - 2.0f, visW - 8.0f, NV_CHROME_H + 4.0f);
  for (int i = 0; i < n; i++) {
    int focada = focoTopo && cursorTopo == i;
    float al = focada || i == sel ? 1.0f : 0.74f;
    if (ws[i] < wNome[i] - 0.5f) {
      float k = focada ? 0x12 / 255.0f : 0.953f;
      gfx_icone((GfxRect){ xs[i] + (ws[i] - 26.0f) * 0.5f, yc - 13.0f, 26.0f, 26.0f }, iconeAba(v[i]), k, k, k, al);
    } else {
      TxtLinha l = focada ? txt_linha(TXT_BODY, nomeAba(v[i]), TINTA_FOCO, 255) : txt_linha(TXT_BODY, nomeAba(v[i]), 243, 242, 239, 255);
      txt_desenhar_alpha(l, xs[i] + (ws[i] - l.w) * 0.5f, yc - l.h * 0.5f, al);
    }
    if (!pag.aberta && toqueLivre()) alvoToqueTrilha((GfxRect){ xs[i], top, ws[i], NV_CHROME_H }, trilhaX + 4.0f, fimAbas, i);
  }
  // A busca.
  if (presa) gfx_recorte(trilhaX + 4.0f, top - 2.0f, trilhaW - 8.0f, NV_CHROME_H + 4.0f);
  { GfxRect b = { xs[n], top + NV_CHROME_INSET, ws[n], pilH };
    int focada = focoTopo && cursorTopo == n;
    float k = focada ? 0x12 / 255.0f : 0.953f, abre = anim_clamp(buscaAbre, 0.0f, 1.0f);
    gfx_icone((GfxRect){ b.x + 20.0f, yc - 12.0f, 24.0f, 24.0f }, "aj_search", k, k, k, focada ? 1.0f : 0.8f);
    { const char *txt = consulta[0] ? consulta : ph;
      float tw = b.w - 64.0f - 48.0f * abre - 8.0f, al = consulta[0] ? 1.0f : 0.6f * abre;
      if (tw > 24.0f && al > 0.02f) {
        TxtLinha t = focada ? txt_linha_corta(TXT_BODY, txt, TINTA_FOCO, 255, tw) : txt_linha_corta(TXT_BODY, txt, 243, 242, 239, 255, tw);
        txt_desenhar_alpha(t, b.x + 56.0f, yc - t.h * 0.5f, al);
      } }
    if (abre > 0.05f)
      gfx_icone((GfxRect){ b.x + b.w - 40.0f, yc - 11.0f, 22.0f, 22.0f }, "aj_mic", k, k, k, 0.6f * abre);
    if (!pag.aberta && toqueLivre()) alvoToqueTrilha((GfxRect){ b.x, top, b.w, NV_CHROME_H }, trilhaX + 4.0f, trilhaX + trilhaW - 4.0f, n); }
  gfx_sem_recorte();
  {
    float ax = xDir - avD;
    topoAjVis = topoAvVis = 0;
    if (trilhaX + trilhaW + 12.0f <= ax) {
      topoAvVis = 1;
      GfxRect ar = { ax, yc - avD * 0.5f, avD, avD };
      int fAv = focoTopo && cursorTopo == n + 2;
      desenharAvatar(ar, 1.0f);
      if (ytconta_ligada())
        gfx_cor((GfxRect){ ar.x + ar.w - 13.0f, ar.y + ar.h - 13.0f, 12.0f, 12.0f }, 0.5f, 0.22f, 0.85f, 0.48f, 1.0f);
      if (fAv) gfx_anel_fora(ar, 0.5f, 2.0f, 3.0f, 1.0f, 1.0f, 1.0f, 0.95f);
      if (!pag.aberta && toqueLivre()) alvoToque(ar, NULL, toqueContaLt, 0, 0);
      ax -= avD + 10.0f;
    }
    if (topoAvVis && trilhaX + trilhaW + 12.0f <= ax) {
      GfxRect sr = { ax, yc - avD * 0.5f, avD, avD };
      topoAjVis = 1;
      int fAj = focoTopo && cursorTopo == n + 1;
      if (fAj) gfx_cor(sr, 0.5f, 0xf3 / 255.0f, 0xf2 / 255.0f, 0xef / 255.0f, 1.0f);
      else gfx_chrome(sr, 0.5f, 1.0f);
      { float kc = fAj ? 0x12 / 255.0f : 0.953f;
        gfx_icone((GfxRect){ sr.x + (sr.w - 22.0f) * 0.5f, sr.y + (sr.h - 22.0f) * 0.5f, 22.0f, 22.0f }, "aj_settings-2", kc, kc, kc, fAj ? 1.0f : 0.82f); }
      if (!pag.aberta && toqueLivre()) alvoToque(sr, NULL, toqueAjustesLt, 0, 0);
    }
    // O foco que ficou num botao que nao coube volta para a busca.
    if (zona == Z_TOPO && cursorTopo > n && !topoVisivel(cursorTopo, n)) cursorTopo = n;
  }
  gfx_opacidade_grupo = og;
}

// --- o destaque -------------------------------------------------------------------------------
// Uma camada da arte: cover na area, com o Ken Burns (12 s cada perna, 2% ->
// 12%, desliza para a esquerda e para cima) so no nivel rico.
static void heroiCamada(const LtItem *it, GfxRect area, Uint32 desde, float a) {
  float asp = 0.0f;
  GLuint t;
  GfxRect r;
  if (a <= 0.01f || !(t = heroiTex(it, &asp))) return;
  r = pa_ken_burns(area, desde, agoraQuadro, 12000.0f, 0.02f, 0.12f, -45.0f, -18.0f);
  gfx_tex_aspect_atual = asp;
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(r, t, GFX_CARD, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0, a);
  gfx_card_forcar_cover_atual = 0.0f;
  gfx_tex_aspect_atual = 0.0f;
}

// A ARTE DO DESTAQUE de borda a borda (deitado: ate HEROI_ART_H, com o texto
// por cima; em pe: a faixa 16:9), o cruzamento na troca e os veus: o de cima
// (a barra), o da esquerda (o texto; so deitado) e o de baixo, que apaga a
// arte no fundo. Cada veu cobre so a faixa que escurece. Some com a rolagem.
static void desenharHeroiArte(const Secao *s, float topo) {
  float h = heroiArteH(), a = anim_clamp(1.0f - rolY / (h * 0.85f), 0.0f, 1.0f), y0;
  float dur = pa_nivel() == PA_RICO ? HEROI_TROCA_MS : 600.0f, p = 1.0f;
  int at, an;
  GfxRect area = { 0.0f, topo, NV_TELA_W, h };
  if (!s->n || a <= 0.01f || topo + h <= 0.0f) return;
  at = heroiIdx(s); an = heroi.ant;
  if (an != at && an >= 0 && an < s->n && pa_nivel() != PA_PARADO)
    p = pa_suave((float)(Sint32)(agoraQuadro - heroi.trocaEm) / dur);
  y0 = topo > 0.0f ? topo : 0.0f;
  gfx_recorte(0.0f, y0, NV_TELA_W, topo + h - y0);
  if (p < 1.0f) heroiCamada(&s->itens[an], area, heroi.desde[an], a);
  heroiCamada(&s->itens[at], area, heroi.desde[at], a * p);
  gfx_sem_recorte();
  gfx_veu_css((GfxRect){ 0.0f, topo, NV_TELA_W, 230.0f }, 1, 0.0f, 1.0f, 0.55f * a);
  if (!retrato()) gfx_veu_css((GfxRect){ 0.0f, topo, NV_TELA_W * 0.72f, h }, 2, 0.0f, 1.0f, 0.92f * a);
  { float f0 = retrato() ? 0.55f : 0.45f;
    gfx_veu_css((GfxRect){ 0.0f, topo + h * f0, NV_TELA_W, h * (1.0f - f0) + 1.0f }, 0, 0.0f, 1.0f, a); }
}

// Kicker, titulo (2 linhas) e meta de um video do destaque, de `yTopo`.
static void heroiTexto(const Secao *s, int i, float x, float yTopo, float tw, float a) {
  const LtItem *it = &s->itens[i];
  char meta[260], d[24];
  float yy = yTopo, lead = heroiTituloLead();
  TxtEstilo est = retrato() ? TXT_TITULO3 : TXT_TITULO2;
  if (a <= 0.01f) return;
  if (s->kick[i][0]) { kickerEm(TXT_HERO_SEC, s->kick[i], x, yy, a, 2.4f); }
  yy += 40.0f;
  { float hT = txt_bloco_corta(est, it->titulo, 243, 242, 239, x, yy, tw, lead, a, 2);
    yy += retrato() ? lead * 2.0f : hT; }
  yy += 12.0f;
  metaTxt(it, 1, meta, sizeof meta);
  if (it->vivo) snprintf(meta + strlen(meta), sizeof meta - strlen(meta), "%s%s", meta[0] ? "  \xc2\xb7  " : "", i18n("AO VIVO"));
  else if (it->duracao > 0) { tempoTxt((double)it->duracao, d, sizeof d); snprintf(meta + strlen(meta), sizeof meta - strlen(meta), "%s%s", meta[0] ? "  \xc2\xb7  " : "", d); }
  if (meta[0]) {
    TxtLinha m = txt_linha_corta(TXT_DET_META, meta, 243, 242, 239, 255, tw);
    txt_desenhar_alpha(m, x, yy, 0.78f * a);
    yy += m.h + 10.0f;
  }
  if (!it->vivo && s->prog[i] > 0.01f) {
    float ar, ag, ab, w = fminf(tw, 360.0f);
    ajustes_acento(&ar, &ag, &ab);
    gfx_cor((GfxRect){ x, yy, w, 5.0f }, 0.5f, 1, 1, 1, 0.25f * a);
    gfx_cor((GfxRect){ x, yy, w * fminf(1.0f, s->prog[i]), 5.0f }, 0.5f, ar, ag, ab, a);
  }
}
// Altura do bloco de texto deitado (para ancora-lo em cima dos botoes).
static float heroiTextoH(const Secao *s, int i, float tw) {
  const LtItem *it = &s->itens[i];
  float h = 40.0f + txt_bloco_corta(TXT_TITULO2, it->titulo, 243, 242, 239, 0, 0, tw, heroiTituloLead(), 0.0f, 2) + 12.0f;
  h += (float)txt_linha(TXT_DET_META, "Ag", 243, 242, 239, 255).h + 10.0f;
  if (!it->vivo && s->prog[i] > 0.01f) h += 5.0f;
  return h;
}

static void desenharHeroi(const Secao *s, float y, int foco) {
  float topo = y - CONT_Y0, x = x0Conteudo(), tw = retrato() ? larguraConteudo() : fminf(1040.0f, larguraConteudo() * 0.62f);
  float by = topo + heroiBotY(), aTxt = anim_clamp(1.0f - rolY / (heroiSecH() * 0.55f), 0.0f, 1.0f);
  if (!s->n) {
    float ty = retrato() ? topo + heroiArteH() + 24.0f : by - 200.0f;
    if (retrato()) gfx_esqueleto((GfxRect){ 0.0f, topo, NV_TELA_W, heroiArteH() }, 0.0f, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 0.6f);
    gfx_esqueleto((GfxRect){ x, ty, tw * 0.3f, 22.0f }, 0.5f, 1, 1, 1, 0.07f);
    gfx_esqueleto((GfxRect){ x, ty + 44.0f, tw * 0.8f, 52.0f }, 0.5f, 1, 1, 1, 0.07f);
    gfx_esqueleto((GfxRect){ x, ty + 110.0f, tw * 0.5f, 26.0f }, 0.5f, 1, 1, 1, 0.05f);
    gfx_esqueleto((GfxRect){ x, by, 260.0f, BOTAO_H_PRIMARIO }, 0.5f, 1, 1, 1, 0.07f);
    return;
  }
  { int at = heroiIdx(s), an = heroi.ant;
    const LtItem *it = &s->itens[at];
    float pIn = pa_entrada(heroi.trocaEm, 250.0f, 700.0f, agoraQuadro);
    float pOut = pa_entrada(heroi.trocaEm, 0.0f, 350.0f, agoraQuadro);
    float bx = x, f0 = foco && s->col == 0 ? focoT : 0.0f, f1 = foco && s->col == 1 ? focoT : 0.0f;
    char rot[96];
    double r = retomadaDe(it);
    int depois = ltbib_depois_tem(legacytube_bib(), it->id);
    // O texto que sai sobe e apaga; o que entra vem de baixo (mockup: 0,7 s).
    if (an != at && an >= 0 && an < s->n && pOut < 1.0f) {
      float yt = retrato() ? topo + heroiArteH() + 24.0f : by - 28.0f - heroiTextoH(s, an, tw);
      heroiTexto(s, an, x, yt - 12.0f * pOut, tw, (1.0f - pOut) * aTxt);
    }
    { float yt = retrato() ? topo + heroiArteH() + 24.0f : by - 28.0f - heroiTextoH(s, at, tw);
      heroiTexto(s, at, x, yt + 24.0f * (1.0f - pIn), tw, pIn * aTxt); }
    if (foco && s->col == 0) { focoRect = (GfxRect){ 0.0f, topo, NV_TELA_W, heroiArteH() }; focoRectEm = agoraQuadro ? agoraQuadro : 1u; }
    // Os botoes: Assistir (ou Continuar de) e Assistir depois; sem lugar, o
    // segundo vira disco.
    if (r > 0) { char t[24]; tempoTxt(r, t, sizeof t); snprintf(rot, sizeof rot, i18n("Continuar de %s"), t); }
    else snprintf(rot, sizeof rot, "%s", i18n("Assistir"));
    { const char *l2 = depois ? i18n("Tirar de Assistir depois") : i18n("Assistir depois");
      const char *ic = depois ? "aj_check" : "aj_clock";
      float w0 = botao_largura(rot, "aj_play", 1), w1 = botao_largura(l2, ic, 0);
      int disco = w0 + BOTAO_GAP + w1 > tw;
      if (w0 > tw) w0 = tw - BOTAO_H_PRIMARIO - BOTAO_GAP;
      pilulaPop((GfxRect){ bx, by, w0, BOTAO_H_PRIMARIO }, rot, "aj_play", f0, 1, aTxt);
      alvoToque((GfxRect){ bx, by, w0, BOTAO_H_PRIMARIO }, toqueCartao, NULL, 0, 0);
      bx += w0 + BOTAO_GAP;
      if (disco) {
        discoPop((GfxRect){ bx, by, BOTAO_H_PRIMARIO, BOTAO_H_PRIMARIO }, ic, f1, aTxt);
        alvoToque((GfxRect){ bx, by, BOTAO_H_PRIMARIO, BOTAO_H_PRIMARIO }, toqueCartao, NULL, 0, 1);
        bx += BOTAO_H_PRIMARIO;
      } else {
        pilulaPop((GfxRect){ bx, by, w1, BOTAO_H_PRIMARIO }, l2, ic, f1, 0, aTxt);
        alvoToque((GfxRect){ bx, by, w1, BOTAO_H_PRIMARIO }, toqueCartao, NULL, 0, 1);
        bx += w1;
      } }
    // Abrindo o video do destaque: o anel do app ao lado dos botoes.
    if (abrindoId[0] && !strcmp(abrindoId, it->id) && legacytube_resolvendo() && bx + 80.0f < xDirConteudo())
      plrui_anel(bx + 52.0f, by + BOTAO_H_PRIMARIO * 0.5f, 48.0f, 0, agoraQuadro, aTxt);
    // OS PONTOS: o ativo estica (mola). Deitado, depois dos botoes; em pe, no
    // pe da faixa. Tocar passa para o proximo.
    if (s->n > 1) {
      float tot = 0.0f, px, cy;
      for (int i = 0; i < s->n; i++) tot += heroi.pontoW[i] + 9.0f;
      tot -= 9.0f;
      if (retrato() || bx + 40.0f + tot > xDirConteudo()) { px = (NV_TELA_W - tot) * 0.5f; cy = topo + heroiArteH() - 22.0f; }
      else { px = bx + 36.0f; cy = by + BOTAO_H_PRIMARIO * 0.5f; }
      if (cy > NV_CHROME_TOP + NV_CHROME_H) {
        for (int i = 0; i < s->n; i++) {
          float w = heroi.pontoW[i], k = anim_clamp((w - 9.0f) / 30.0f, 0.0f, 1.0f);
          gfx_cor((GfxRect){ px, cy - 4.5f, w, 9.0f }, 0.5f, 0.957f, 0.969f, 0.984f, (0.35f + 0.65f * k) * aTxt);
          px += w + 9.0f;
        }
        alvoToque((GfxRect){ px - tot - 9.0f - 16.0f, cy - 30.0f, tot + 32.0f, 60.0f }, NULL, toquePontos, 0, 0);
      }
    } }
}

// --- prateleiras ----------------------------------------------------------------------------
static void desenharPrateleiras(void) {
  float y = CONT_Y0 - rolY, cw = cartaoFileiraW(), ch = capaH(cw), x0 = x0Conteudo(), w = larguraConteudo();
  float topoVisivel = NV_CHROME_TOP + NV_CHROME_H + 8.0f, og = gfx_opacidade_grupo, total = 0.0f;
  float txtH = textoCartaoH();
  if (nSecs && secs[0].tipo == SEC_HEROI) desenharHeroiArte(&secs[0], -rolY);
  for (int i = 0; i < nSecs; i++) total += alturaSecao(&secs[i]);
  for (int i = 0; i < nSecs; i++) {
    Secao *s = &secs[i];
    float h = alturaSecao(s), yc = y + CABECA_H;
    float ph = pa_entrada(s->entraEm, 0.0f, ENTRA_MS, agoraQuadro);
    int foco = zona == Z_CONTEUDO && fSec == i && !menuAberto && !pag.aberta;
    if (y + h < topoVisivel || y > NV_TELA_H) { y += h; continue; }
    if (s->tipo == SEC_HEROI) {
      gfx_recorte(0, topoVisivel, NV_TELA_W, NV_TELA_H - topoVisivel);
      desenharHeroi(s, y, foco);
      gfx_sem_recorte();
      y += h;
      continue;
    }
    // O titulo da fileira (o da Home): nunca passa por cima da barra; sobe
    // junto com a cascata da fileira.
    if (y + 8.0f >= topoVisivel && ph > 0.01f) {
      TxtLinha t = txt_linha_corta(TXT_ROW_TITULO, s->titulo, 243, 242, 239, 255, w);
      txt_desenhar_alpha(t, x0, y + (CABECA_H - t.h) * 0.5f - 6.0f + 22.0f * (1.0f - ph), (foco ? 1.0f : 0.82f) * ph);
      // "Em alta · US": a parada veio de outro pais (etiquetaPais).
      if (s->kicker[0] && w - t.w - 20.0f > 90.0f) {
        TxtLinha k = txt_linha_corta(TXT_CAPTION2, s->kicker, 243, 242, 239, 255, w - t.w - 20.0f);
        txt_desenhar_alpha(k, x0 + t.w + 20.0f, y + (CABECA_H - k.h) * 0.5f - 4.0f + 22.0f * (1.0f - ph), 0.62f * ph);
      }
    }
    { float ry = yc - 24.0f > topoVisivel ? yc - 24.0f : topoVisivel;
      gfx_recorte(x0 - 40.0f, ry, w + 80.0f, NV_TELA_H - ry); }
    { float passo = s->tipo == SEC_CANAIS ? CANAL_D + 40.0f + GAP : cw + GAP;
      int k0 = (int)(s->rolX / passo);
#ifdef NV_TOUCH_UI
      { float maxX = (float)s->n * passo - GAP - w;
        toquerol_vincular(&toqH[i], (GfxRect){ x0, yc, w, (s->tipo == SEC_CANAIS ? CANAL_D + 56.0f : ch + txtH) }, gfx_escala(), 0.0f, maxX > 0.0f ? maxX : 0.0f, 0, &s->rolX); }
#endif
      if (s->carregando) {
        for (int k = 0; k * (cw + GAP) < w + cw; k++) {
          float pc = pa_entrada(s->entraEm, 60.0f + (float)(k < 7 ? k : 7) * 38.0f, ENTRA_MS, agoraQuadro);
          gfx_opacidade_grupo = og * pc;
          cartaoEsqueleto(x0 + (float)k * (cw + GAP), yc + 22.0f * (1.0f - pc), cw);
        }
      } else {
        // O cartao em foco por ultimo: o contorno e a sombra dele por cima dos vizinhos.
        for (int pass = 0; pass < 2; pass++)
          for (int k = 0; k < s->n; k++) {
            float x = x0 + (float)k * passo - s->rolX, pc;
            int f = foco && s->col == k, vis = k - k0;
            if (f != pass) continue;
            if (x + passo < x0 - 40.0f || x > x0 + w + 40.0f) continue;
            pc = pa_entrada(s->entraEm, 60.0f + (float)(vis < 0 ? 0 : vis > 7 ? 7 : vis) * 38.0f, ENTRA_MS, agoraQuadro);
            if (pc <= 0.01f) continue;
            gfx_opacidade_grupo = og * pc;
            if (s->tipo == SEC_CANAIS) cartaoCanal(x, yc + 22.0f * (1.0f - pc), &s->itens[k], f);
            else cartao(x, yc + 22.0f * (1.0f - pc), cw, &s->itens[k], s->prog[k], f, &s->ra[k]);
            gfx_opacidade_grupo = og;
            { float ax = fmaxf(x, x0), ar = fminf(x + passo - GAP, x0 + w);
              if (ar > ax && !pag.aberta && toqueLivre())
                alvoToque((GfxRect){ ax, yc, ar - ax, s->tipo == SEC_CANAIS ? CANAL_D + 56.0f : ch + txtH }, toqueCartao, NULL, i, k); }
          }
      }
      gfx_opacidade_grupo = og; }
    gfx_sem_recorte();
    y += h;
  }
  { const char *d = dicaConta();
    if (d[0] && y + 8.0f >= topoVisivel && y < NV_TELA_H - 40.0f) {
      TxtLinha t = txt_linha_corta(TXT_CAPTION, d, 243, 242, 239, 255, w - 34.0f);
      gfx_icone((GfxRect){ x0, y + 4.0f, 22.0f, 22.0f }, "aj_user", 0.953f, 0.949f, 0.937f, 0.45f);
      txt_desenhar_alpha(t, x0 + 34.0f, y + 4.0f + (22.0f - t.h) * 0.5f, 0.55f);
    } }
#ifdef NV_TOUCH_UI
  { float util = BASE_Y - CONT_Y0, mx = total + 60.0f - util;
    toquerol_vincular(&toqV, (GfxRect){ 0.0f, topoVisivel, NV_TELA_W, NV_TELA_H - topoVisivel }, gfx_escala(), 0.0f, mx > 0.0f ? mx : 0.0f, 1, &rolY);
    if (!pag.aberta && toqueLivre()) ponteiro_rolagem(toqueRolar); }
#else
  (void)total;
#endif
}

// O cabecalho da grade (nome da aba, do canal ou "Resultados para") e o estado.
static void cabecalhoGrade(float y, const char *titulo, const char *sub) {
  float x = x0Conteudo(), w = larguraConteudo(), ph = pa_entrada(gradeEntraEm, 0.0f, ENTRA_MS, agoraQuadro);
  TxtLinha t;
  if (aba == ABA_CANAL) {
    GfxRect av = { x, y + (CABECA_H - 48.0f) * 0.5f - 6.0f, 48.0f, 48.0f };
    if (canalAvatar[0] && tex_obter_larg(canalAvatar, 48.0f)) arte(av, canalAvatar, 48.0f, 0.0f, 0.5f, 0, NULL);
    else gfx_cor(av, 0.5f, 0.173f, 0.176f, 0.204f, 1.0f);
    x += 64.0f; w -= 64.0f;
  }
  t = txt_linha_corta(TXT_ROW_TITULO, titulo, 243, 242, 239, 255, w * 0.6f);
  txt_desenhar_alpha(t, x, y + (CABECA_H - t.h) * 0.5f - 6.0f + 14.0f * (1.0f - ph), ph);
  if (sub && sub[0] && xDirConteudo() - x - t.w - 24.0f > 60.0f) {
    TxtLinha s = txt_linha_corta(TXT_CAPTION, sub, 243, 242, 239, 255, xDirConteudo() - x - t.w - 24.0f);
    txt_desenhar_alpha(s, x + t.w + 24.0f, y + (CABECA_H - s.h) * 0.5f - 4.0f, 0.55f * ph);
  }
}

static void desenharGrade(void) {
  float cw = cartaoGradeW(), hLin = alturaFileiraGrade(), x0 = x0Conteudo(), og = gfx_opacidade_grupo;
  float topoVisivel = NV_CHROME_TOP + NV_CHROME_H + 8.0f, y0 = topoGrade() - rolY;
  int c = colunasGrade(), slot = slotDaGrade(), est = slot >= 0 ? legacytube_estado_slot(slot) : LT_PRONTO, focoI = -1;
  int fil0 = (int)((topoVisivel - y0) / hLin);
  char tit[260], sub[300];
  LtBib *b = legacytube_bib();
  if (fil0 < 0) fil0 = 0;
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
  // Em pe o estado nao cabe ao lado do titulo: vai numa linha embaixo dele.
  gfx_recorte(x0 - 40.0f, topoVisivel, larguraConteudo() + 80.0f, NV_TELA_H - topoVisivel);
  if (!nGrade && (est == LT_CARREGANDO || (aba == ABA_LISTA && ytconta_lista_estado(listaRef) == YTC_CARREGANDO)))
    for (int i = 0; i < c * 2; i++) {
      float pc = pa_entrada(gradeEntraEm, revela_onda_atraso(i % c, i / c), ENTRA_MS, agoraQuadro);
      gfx_opacidade_grupo = og * pc;
      cartaoEsqueleto(x0 + (float)(i % c) * (cw + GAP), y0 + (float)(i / c) * hLin + 22.0f * (1.0f - pc), cw);
      gfx_opacidade_grupo = og;
    }
  for (int pass = 0; pass < 2; pass++)
    for (int i = 0; i < nGrade; i++) {
      float x = x0 + (float)(i % c) * (cw + GAP), y = y0 + (float)(i / c) * hLin, pc;
      int f = zona == Z_CONTEUDO && fIdx == i && !menuAberto && !pag.aberta;
      if (y + hLin < topoVisivel) continue;
      if (y > NV_TELA_H) break;
      if (f) focoI = i;
      if (f != pass) continue;
      pc = pa_entrada(gradeEntraEm, revela_onda_atraso(i % c, i / c - fil0), ENTRA_MS, agoraQuadro);
      if (pc <= 0.01f) continue;
      gfx_opacidade_grupo = og * pc;
      cartao(x, y + 22.0f * (1.0f - pc), cw, &grade[i], gradeProg[i], f, &gradeRa[i]);
      gfx_opacidade_grupo = og;
      if (!pag.aberta && toqueLivre()) alvoToque((GfxRect){ x, fmaxf(y, topoVisivel), cw, hLin - GAP }, toqueCartao, NULL, 0, i);
    }
  (void)focoI;
  gfx_sem_recorte();
#ifdef NV_TOUCH_UI
  { float util = BASE_Y - CONT_Y0, mx = (topoGrade() - CONT_Y0) + (float)((nGrade + c - 1) / c) * hLin + 40.0f - util;
    toquerol_vincular(&toqV, (GfxRect){ 0.0f, topoVisivel, NV_TELA_W, NV_TELA_H - topoVisivel }, gfx_escala(), 0.0f, mx > 0.0f ? mx : 0.0f, 1, &rolY);
    if (!pag.aberta && toqueLivre()) ponteiro_rolagem(toqueRolar); }
#endif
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
    case CH_QUALIDADE: {
      int h = ltp_altura_do_ajuste(ajustes_lt_qualidade());
      if (h) snprintf(d, n, "%dp", h); else snprintf(d, n, "%s", i18n("Automática"));
      *icone = "aj_monitor-play"; break; }
    case CH_LEGENDAS: snprintf(d, n, "%s", i18n("Legendas")); *icone = b->legendas ? "aj_square-check" : "aj_square"; break;
    case CH_VELOCIDADE: vel_rotulo(d, n, LTP_VEL[ajustes_lt_velocidade()]); *icone = "aj_gauge"; break;
    default: snprintf(d, n, "%s", i18n("Reprodução automática")); *icone = ajustes_lt_autoplay() ? "aj_square-check" : "aj_square"; break;
  }
}

static float listaLH(void) { return movel() && LISTA_LH < ALVO_MIN ? ALVO_MIN : LISTA_LH; }

// Uma linha de "A seguir": miniatura, titulo (2 linhas) e canal. O primeiro,
// com a reproducao automatica ligada, leva "TOCA EM SEGUIDA" e, durante a
// contagem, o anel que fecha em 8 s por cima da miniatura.
static void itemSeguir(GfxRect ln, int i, int f, float a) {
  const LtItem *it = &pag.rel[i];
  float thH = ln.h - 22.0f > 90.0f ? 90.0f : ln.h - 22.0f, thW = thH * 16.0f / 9.0f;
  GfxRect th = { ln.x + 12.0f, ln.y + (ln.h - thH) * 0.5f, thW, thH };
  float tx = th.x + th.w + 16.0f, tw = ln.x + ln.w - tx - 12.0f, ty = ln.y + 10.0f, og = gfx_opacidade_grupo;
  char dur[24];
  if (a <= 0.01f) return;
  gfx_opacidade_grupo = og * a;
  if (f) { ajustes_ui_foco_linha(ln, 18.0f); focoRect = th; focoRectEm = agoraQuadro ? agoraQuadro : 1u; }
  arte(th, it->capa, 160.0f, 0.0f, 10.0f / thH, 1, NULL);
  if (it->vivo) selo(th.x + th.w - 6.0f, th.y + th.h - 6.0f, i18n("AO VIVO"), 0.80f, 0.10f, 0.12f, 0.95f);
  else if (it->duracao > 0) { tempoTxt((double)it->duracao, dur, sizeof dur); selo(th.x + th.w - 6.0f, th.y + th.h - 6.0f, dur, 0, 0, 0, 0.78f); }
  if (i == 0) {
    rel0Rect = th; rel0RectEm = agoraQuadro ? agoraQuadro : 1u;
    if (ajustes_lt_autoplay()) { kickerEm(TXT_CAPTION2, i18n("Toca em seguida"), tx, ty - 2.0f, 1.0f, 1.2f); ty += 26.0f; }
    if (pag.contaFim) {
      float p = 1.0f - (float)(Sint32)(pag.contaFim - agoraQuadro) / (float)CONTA_MS;
      gfx_cor(th, 10.0f / thH, 0, 0, 0, 0.5f);
      pa_anel_contagem(th.x + th.w * 0.5f, th.y + th.h * 0.5f, fminf(60.0f, th.h * 0.7f), p, 1.0f);
    }
  }
  if (tw > 40.0f) {
    float hT = txt_bloco_corta(TXT_CAPTION, it->titulo, 243, 242, 239, tx, ty, tw, 27.0f, f ? 1.0f : 0.88f, i == 0 && ty > ln.y + 20.0f ? 1 : 2);
    TxtLinha c = txt_linha_corta(TXT_CAPTION2, it->canal, 243, 242, 239, 255, tw);
    txt_desenhar_alpha(c, tx, ty + 4.0f + hT, 0.55f);
  }
  gfx_opacidade_grupo = og;
  if (toqueLivre()) alvoToque(ln, (PonteiroFn)toquePagina, NULL, PZ_LISTA, i);
}

// O cabecalho de "A seguir" e o estado da reproducao automatica.
static float cabecaSeguir(float x, float y, float w, float a) {
  int ap = ajustes_lt_autoplay();
  TxtLinha t = txt_linha(TXT_ROW_TITULO, i18n("A seguir"), 243, 242, 239, 255);
  char st[160];
  TxtLinha s;
  txt_desenhar_alpha(t, x, y, a);
  snprintf(st, sizeof st, "%s \xc2\xb7 %s", i18n("Reprodução automática"), ap ? i18n("Ligada") : i18n("Desligada"));
  s = ap ? txt_linha_corta(TXT_CAPTION2, st, 76, 195, 138, 255, w)
                  : txt_linha_corta(TXT_CAPTION2, st, 243, 242, 239, 255, w);
  txt_desenhar_alpha(s, x, y + 4.0f + t.h, (ap ? 1.0f : 0.5f) * a);
  return t.h + 4.0f + s.h;
}

// "A seguir" sem itens: o esqueleto ou a mensagem.
static void seguirVazio(float x, float y, float w) {
  if (pag.estRel == LT_CARREGANDO || pag.estRel == LT_PARADO)
    for (int i = 0; i < 4; i++) {
      float yy = y + 8.0f + (float)i * listaLH();
      gfx_esqueleto((GfxRect){ x + 12.0f, yy, 160.0f, 90.0f }, 10.0f / 90.0f, NV_COR_ESQUELETO_R, NV_COR_ESQUELETO_G, NV_COR_ESQUELETO_B, 0.6f);
      gfx_esqueleto((GfxRect){ x + 188.0f, yy + 12.0f, w - 220.0f, 18.0f }, 0.5f, 1, 1, 1, 0.07f);
    }
  else {
    TxtLinha m = txt_linha_corta(TXT_CAPTION, pag.estRel == LT_ERRO ? legacytube_erro_slot(LT_SLOT_RELAC) : i18n("Nada por aqui ainda"),
                                 243, 242, 239, 255, w - 24.0f);
    txt_desenhar_alpha(m, x + 12.0f, y + 12.0f, 0.5f);
  }
}

// Deitado: o painel de vidro a direita, que entra deslizando, com os itens
// em cascata.
static void desenharListaSeguir(GfxRect r) {
  float p = pa_entrada(pag.abertaEm, 200.0f, 600.0f, agoraQuadro), og = gfx_opacidade_grupo;
  float y0, x, w;
  r.x += 60.0f * (1.0f - p);
  y0 = r.y + 92.0f; x = r.x + 16.0f; w = r.w - 32.0f;
  gfx_opacidade_grupo = og * p;
  gfx_vidro_ou_solido(r, NV_FOLHA_RAIO / r.h, GFX_VIDRO_DENS, 1.0f, 0.082f, 0.086f, 0.102f, 1.0f);
  cabecaSeguir(r.x + 28.0f, r.y + 28.0f, r.w - 56.0f, 1.0f);
  gfx_opacidade_grupo = og;
  gfx_recorte(r.x, y0, r.w, r.y + r.h - 16.0f - y0);
  if (!pag.nRel) seguirVazio(x, y0, w);
  for (int i = 0; i < pag.nRel; i++) {
    float lh = listaLH(), y = y0 + (float)i * lh - pag.rolLista;
    float pi = pa_entrada(pag.abertaEm, 300.0f + (float)(i < 8 ? i : 8) * 70.0f, 600.0f, agoraQuadro);
    int f = pag.zona == PZ_LISTA && pag.lista == i && !menuAberto && !pag.contaFim;
    if (y + lh < y0 || y > r.y + r.h) continue;
    itemSeguir((GfxRect){ x + 50.0f * (1.0f - pi), y, w, lh - 8.0f }, i, f, pi);
  }
  gfx_sem_recorte();
#ifdef NV_TOUCH_UI
  { float mx = (float)pag.nRel * listaLH() - (r.y + r.h - 16.0f - y0);
    toquerol_vincular(&toqLista, (GfxRect){ r.x, y0, r.w, r.y + r.h - y0 }, gfx_escala(), 0.0f, mx > 0.0f ? mx : 0.0f, 1, &pag.rolLista); }
#endif
}

// A luz da pagina: a copia desfocada da capa (assada uma vez por
// gfx_desfocado) apagando no fundo. So no nivel rico.
static void luzPagina(const LtItem *it, float a) {
  GLuint t, d;
  GfxRect r = { 0.0f, 0.0f, NV_TELA_W, NV_TELA_H * 0.75f };
  if (pa_nivel() != PA_RICO || a <= 0.02f || !it->capa[0]) return;
  if (!(t = tex_obter_larg(it->capa, CARD_W)) || !(d = gfx_desfocado(t, it->capa))) return;
  gfx_tex_aspect_atual = tex_aspecto(it->capa);
  gfx_card_forcar_cover_atual = 1.0f;
  gfx_rect(r, d, GFX_CARD, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0, 0.38f * a);
  gfx_card_forcar_cover_atual = 0.0f;
  gfx_tex_aspect_atual = 0.0f;
  gfx_veu_css(r, 0, 0.0f, 0.75f, 0.95f * a);
}

// A PAGINA. Deitado: coluna da esquerda (capa, barra, titulo, acoes, chips) e
// "A seguir" a direita. Em pe: uma coluna so, que rola (pag.rolPag), com "A
// seguir" embaixo. A capa e desenhada por ULTIMO: no voo (cartao -> player)
// ela passa por cima do resto.
static void desenharPaginaDentro(void);
// Em pe a coluna rola por baixo da barra: o desenho fica abaixo dela.
static void desenharPagina(void) {
  float tv = NV_CHROME_TOP + NV_CHROME_H + 8.0f;
  if (!retrato()) { desenharPaginaDentro(); return; }
  gfx_recorte(0.0f, tv, NV_TELA_W, NV_TELA_H - tv);
  desenharPaginaDentro();
  gfx_sem_recorte();
}
static void desenharPaginaDentro(void) {
  int ret = retrato(), v[AP_N], n = acoesPagina(v), resolvendo;
  float x0 = x0Conteudo(), xDir = xDirConteudo(), og = gfx_opacidade_grupo;
  float colW = ret ? xDir - x0 : (xDir - LISTA_W) - 40.0f - x0;
  float pw = colW, ph = pw * 9.0f / 16.0f, maxH = BASE_Y - CONT_Y0 - (movel() ? 440.0f : 460.0f);
  float rol = ret ? pag.rolPag : 0.0f, yTopo = CONT_Y0 - rol, y, k = 0.0f;
  float pagRowGap = movel() ? ALVO_MIN - BOTAO_H_SECUNDARIO : 14.0f;
  const LtItem *it = &pag.it;
  const LtbEntrada *h = ltbib_hist_achar(legacytube_bib(), it->id);
  double dur = h && h->dur > 0 ? h->dur : (double)it->duracao, pos = h ? h->pos : 0.0;
  char meta[200];
  GfxRect alvo;
  resolvendo = legacytube_resolvendo() && !strcmp(abrindoId, it->id);
  if (!ret && ph > maxH) { ph = maxH; pw = ph * 16.0f / 9.0f; }
  luzPagina(it, pa_entrada(pag.abertaEm, 0.0f, 700.0f, agoraQuadro));
  alvo = (GfxRect){ x0, yTopo, pw, ph };
  y = alvo.y + ph + 26.0f;
#define PAG_ENTRA(q) do { float pe_ = pa_entrada(pag.abertaEm, 280.0f + (q) * 50.0f, 500.0f, agoraQuadro); \
                          gfx_opacidade_grupo = og * pe_; k = 16.0f * (1.0f - pe_); } while (0)
  // A BARRA do player (plrui_barra) com o que ja foi visto e o patrocinio que
  // o SponsorBlock pula, os tempos dos dois lados e, com trechos, a pilula
  // verde que diz quantos.
  PAG_ENTRA(0);
  if (dur > 0 && !it->vivo) {
    LtTrecho tr[LT_MAX_TRECHOS];
    float ti[LT_MAX_TRECHOS], tf[LT_MAX_TRECHOS];
    int nt = legacytube_trechos_fracoes(tr, legacytube_trechos_de(it->id, tr, LT_MAX_TRECHOS), dur, ti, tf, LT_MAX_TRECHOS);
    char a[24], b[24];
    TxtLinha la, lb;
    if (nt > 0) {
      char sb[80];
      TxtLinha l;
      GfxRect pr;
      if (nt == 1) snprintf(sb, sizeof sb, "%s", i18n("SponsorBlock: 1 trecho"));
      else snprintf(sb, sizeof sb, i18n("SponsorBlock: %d trechos"), nt);
      l = txt_linha_corta(TXT_CAPTION2, sb, 156, 240, 201, 255, pw - 24.0f);
      pr = (GfxRect){ x0, y + k, l.w + 24.0f, l.h + 10.0f };
      gfx_cor(pr, 0.5f, 0.239f, 0.863f, 0.592f, 0.20f);
      gfx_anel(pr, 0.5f, 1.5f, 0.239f, 0.863f, 0.592f, 0.40f);
      txt_desenhar(l, pr.x + 12.0f, pr.y + 5.0f);
      y += pr.h + 12.0f;
    }
    plrui_tempo(a, sizeof a, pos);
    plrui_tempo(b, sizeof b, dur);
    la = txt_linha(TXT_CAPTION2, a, 243, 242, 239, 255);
    lb = txt_linha(TXT_CAPTION2, b, 243, 242, 239, 255);
    { float bx = x0 + la.w + 18.0f, bw = pw - la.w - lb.w - 36.0f;
      plrui_barra(bx, y + k + la.h * 0.5f - 3.0f, bw, (float)(pos / dur), 0.0f, 0, NULL, 0, 1.0f);
      if (nt > 0) plrui_barra_trechos(bx, y + k + la.h * 0.5f - 3.0f, bw, 0, ti, tf, nt, 1.0f); }
    txt_desenhar_alpha(la, x0, y + k, 0.7f);
    txt_desenhar_alpha(lb, x0 + pw - lb.w, y + k, 0.7f);
    y += la.h + 22.0f;
  }
  PAG_ENTRA(1);
  y += txt_bloco_corta(TXT_HEADLINE, it->titulo, 243, 242, 239, x0, y + k, colW, 46.0f, 1.0f, 2) + 6.0f;
  PAG_ENTRA(2);
  metaTxt(it, 1, meta, sizeof meta);
  if (meta[0]) { TxtLinha m = txt_linha_corta(TXT_DET_META, meta, 243, 242, 239, 255, colW); txt_desenhar_alpha(m, x0, y + k, 0.62f); y += m.h + 24.0f; }
  // AS ACOES (botoes.h): Assistir e o primario; os outros secundarios. Sem
  // lugar para os rotulos, Assistir depois e Abrir canal viram discos.
  PAG_ENTRA(3);
  { float tot = 0.0f, bx = x0;
    int discos;
    for (int i = 0; i < n; i++) tot += botao_largura(rotuloAcaoPagina(v[i]), iconeAcaoPagina(v[i]), i == 0) + BOTAO_GAP;
    discos = tot > colW;
    if (pag.zona == PZ_ACOES) { pagFocoY = y - yTopo; pagFocoH = BOTAO_H_PRIMARIO; }
    for (int i = 0; i < n; i++) {
      float f = pag.zona == PZ_ACOES && pag.acao == i && !menuAberto && !pag.contaFim ? focoT : 0.0f;
      const char *rot = rotuloAcaoPagina(v[i]), *ic = iconeAcaoPagina(v[i]);
      GfxRect br;
      if (i == 0) {
        double r = retomadaDe(it);
        char rr[96];
        float w;
        if (r > 0) { char t[24]; tempoTxt(r, t, sizeof t); snprintf(rr, sizeof rr, i18n("Continuar de %s"), t); }
        else snprintf(rr, sizeof rr, "%s", rot);
        w = botao_largura(rr, ic, 1);
        if (w > colW - (float)(n - 1) * (BOTAO_H_PRIMARIO + BOTAO_GAP)) w = colW - (float)(n - 1) * (BOTAO_H_PRIMARIO + BOTAO_GAP);
        br = (GfxRect){ bx, y + k, w, BOTAO_H_PRIMARIO };
        pilulaPop(br, rr, ic, f, 1, 1.0f);
        bx += w + BOTAO_GAP;
      } else if (discos && (v[i] == AP_DEPOIS || v[i] == AP_CANAL || bx + botao_largura(rot, ic, 0) > x0 + colW)) {
        br = (GfxRect){ bx, y + k, BOTAO_H_PRIMARIO, BOTAO_H_PRIMARIO };
        discoPop(br, ic, f, 1.0f);
        // O disco em foco diz o que e, embaixo dele.
        if (f > 0.5f) {
          TxtLinha l = txt_linha_corta(TXT_CAPTION2, rot, 243, 242, 239, 255, x0 + colW - bx);
          txt_desenhar_alpha(l, bx, y + k + BOTAO_H_PRIMARIO + 6.0f, 0.7f);
        }
        bx += BOTAO_H_PRIMARIO + BOTAO_GAP;
      } else {
        float w = botao_largura(rot, ic, 0);
        br = (GfxRect){ bx, y + k + (BOTAO_H_PRIMARIO - BOTAO_H_SECUNDARIO) * 0.5f, w, BOTAO_H_SECUNDARIO };
        pilulaPop(br, rot, ic, f, 0, 1.0f);
        bx += w + BOTAO_GAP;
      }
      if (toqueLivre()) alvoToque(br, (PonteiroFn)toquePagina, NULL, PZ_ACOES, i);
    }
    y += BOTAO_H_PRIMARIO + (movel() ? ALVO_MIN - BOTAO_H_PRIMARIO + 8.0f : 26.0f); }
  // OS CHIPS: qualidade, legendas, velocidade e reproducao automatica; sem
  // lugar numa linha, quebram para a proxima (nenhum some).
  PAG_ENTRA(4);
  { float bx = x0, y1 = y;
    for (int c = 0; c < CH_N; c++) {
      char rot[96];
      const char *ic = NULL;
      float f = pag.zona == PZ_CHIPS && pag.chip == c && !menuAberto && !pag.contaFim ? focoT : 0.0f, w;
      float pc = pa_entrada(pag.abertaEm, 480.0f + (float)c * 50.0f, 500.0f, agoraQuadro);
      rotuloChip(c, rot, sizeof rot, &ic);
      w = botao_largura(rot, ic, 0);
      if (w > colW) w = colW;
      if (bx > x0 && bx + w > x0 + colW) { bx = x0; y += BOTAO_H_SECUNDARIO + pagRowGap; }
      if (pag.zona == PZ_CHIPS && pag.chip == c) { pagFocoY = y - yTopo; pagFocoH = BOTAO_H_SECUNDARIO; }
      gfx_opacidade_grupo = og * pc;
      pilulaPop((GfxRect){ bx, y + 16.0f * (1.0f - pc), w, BOTAO_H_SECUNDARIO }, rot, ic, f, 0, 1.0f);
      if (toqueLivre()) alvoToque((GfxRect){ bx, y, w, BOTAO_H_SECUNDARIO }, (PonteiroFn)toquePagina, NULL, PZ_CHIPS, c);
      bx += w + BOTAO_GAP * 0.75f;
    }
    (void)y1;
    y += BOTAO_H_SECUNDARIO + 36.0f; }
  gfx_opacidade_grupo = og;
  if (!ret) desenharListaSeguir((GfxRect){ xDir - LISTA_W, CONT_Y0, LISTA_W, BASE_Y - CONT_Y0 });
  else {
    // Em pe: "A seguir" embaixo, como lista.
    float pl = pa_entrada(pag.abertaEm, 400.0f, 600.0f, agoraQuadro), lh = listaLH();
    float topoVisivel = NV_CHROME_TOP + NV_CHROME_H + 8.0f;
    gfx_opacidade_grupo = og * pl;
    y += cabecaSeguir(x0, y, colW, 1.0f) + 18.0f;
    gfx_opacidade_grupo = og;
    if (!pag.nRel) { seguirVazio(x0, y, colW); y += 4.0f * lh; }
    for (int i = 0; i < pag.nRel; i++) {
      float pi = pa_entrada(pag.abertaEm, 450.0f + (float)(i < 8 ? i : 8) * 70.0f, 600.0f, agoraQuadro);
      int f = pag.zona == PZ_LISTA && pag.lista == i && !menuAberto && !pag.contaFim;
      if (f) { pagFocoY = y - yTopo; pagFocoH = lh; }
      if (y + lh >= topoVisivel && y <= NV_TELA_H) itemSeguir((GfxRect){ x0, y + 24.0f * (1.0f - pi), colW, lh - 8.0f }, i, f, pi);
      y += lh;
    }
    pagAltura = y - yTopo + 24.0f;
#ifdef NV_TOUCH_UI
    { float util = NV_TELA_H - 36.0f - CONT_Y0, mx = pagAltura - util;
      toquerol_vincular(&toqPag, (GfxRect){ 0.0f, topoVisivel, NV_TELA_W, NV_TELA_H - topoVisivel }, gfx_escala(), 0.0f, mx > 0.0f ? mx : 0.0f, 1, &pag.rolPag); }
#endif
  }
#ifdef NV_TOUCH_UI
  if (toqueLivre()) ponteiro_rolagem(toqueRolar);
#endif
#undef PAG_ENTRA
  // A CAPA no lugar do video (o player abre por cima e volta para ca). Ao
  // abrir, ela VOA do item tocado ate aqui (VOO_MS, saida cubica).
  { float t = pag.vooDe.w > 0.0f ? pa_entrada(pag.vooEm, 0.0f, VOO_MS, agoraQuadro) : 1.0f;
    GfxRect capa = t < 1.0f ? pa_rect_mistura(pag.vooDe, alvo, t) : alvo;
    float raio = 18.0f / capa.h;
    if (t >= 1.0f) pag.vooDe.w = 0.0f;
    sombraFoco(capa, 0.5f);
    arte(capa, it->capa, CARD_W * 2.0f, 0.0f, raio, 1, NULL);
    if (toqueLivre()) alvoToque(capa, (PonteiroFn)toquePagina, NULL, PZ_ACOES, 0);
    if (t < 1.0f) return;   // os veus e o anel entram com a capa no lugar
    if (resolvendo) {
      TxtLinha a = txt_linha(TXT_BODY, i18n("Abrindo…"), 243, 242, 239, 255);
      gfx_cor(capa, raio, 0, 0, 0, 0.55f);
      plrui_anel(capa.x + capa.w * 0.5f, capa.y + capa.h * 0.5f - 20.0f, 80.0f, 0, agoraQuadro, 1.0f);
      txt_desenhar(a, capa.x + (capa.w - a.w) * 0.5f, capa.y + capa.h * 0.5f + 40.0f);
    } else if (pag.contaFim && pag.nRel > 0) {
      int s = (int)((pag.contaFim - agoraQuadro + 999u) / 1000u);
      char m[64];
      TxtLinha a, b2;
      snprintf(m, sizeof m, i18n("Próximo em %d s"), s);
      a = txt_linha(TXT_HEADLINE, m, 243, 242, 239, 255);
      b2 = txt_linha_corta(TXT_BODY, pag.rel[0].titulo, 243, 242, 239, 255, capa.w - 80.0f);
      gfx_cor(capa, raio, 0, 0, 0, 0.62f);
      pa_anel_contagem(capa.x + capa.w * 0.5f, capa.y + capa.h * 0.5f - a.h - 60.0f, 72.0f,
                       1.0f - (float)(Sint32)(pag.contaFim - agoraQuadro) / (float)CONTA_MS, 1.0f);
      txt_desenhar(a, capa.x + (capa.w - a.w) * 0.5f, capa.y + capa.h * 0.5f - a.h + 4.0f);
      txt_desenhar_alpha(b2, capa.x + (capa.w - b2.w) * 0.5f, capa.y + capa.h * 0.5f + 16.0f, 0.8f);
    } else {
      float d = 96.0f;
      gfx_cor((GfxRect){ capa.x + (capa.w - d) * 0.5f, capa.y + (capa.h - d) * 0.5f, d, d }, 0.5f, 0, 0, 0, 0.45f);
      gfx_icone((GfxRect){ capa.x + capa.w * 0.5f - 18.0f, capa.y + capa.h * 0.5f - 22.0f, 44.0f, 44.0f }, "aj_play", 1, 1, 1, 0.95f);
    } }
}

// --- menu ------------------------------------------------------------------------------------
static void desenharMenu(void) {
  float w = fminf(560.0f, larguraConteudo()), lh = movel() ? ALVO_MIN * 0.75f : 64.0f, h = 108.0f + lh * (float)menuN;
  GfxRect r = { retrato() ? (NV_TELA_W - w) * 0.5f : xDirConteudo() - w, (NV_TELA_H - h) * 0.5f, w, h };
  TxtLinha tt, tc;
  ponteiro_camada();
  ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, toqueFecharMenu, 0, 0);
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
    ponteiro_alvo(ln.x, ln.y, ln.w, ln.h, toqueMenu, NULL, i, 0);
  }
}

// AS SUGESTOES DA BUSCA: uma fileira de capsulas no alto da tela, por cima do
// teclado (a capsula de foco branca da barra de abas). CIMA do alto do teclado
// entra nela; o toque busca na hora.
static void toqueSugestao(int i, int b) {
  (void)b;
  if (!digitando || !teclado_aberto() || i < 0 || i >= sugN) return;
  { char q[96]; snprintf(q, sizeof q, "%s", sugV[i]); sugFoco = -1; teclado_concluir_com(q); }
}
static void desenharSugestoes(void) {
  float x0 = x0Conteudo(), xMax = xDirConteudo(), h = 60.0f, y = NV_CHROME_TOP, gap = 12.0f;
  float ws[8], xs[8], px = 0.0f, rol = 0.0f, largura = xMax - x0;
  TxtLinha k = txt_linha(TXT_CAPTION2, i18n("Sugestões"), 243, 242, 239, 255);
  int n = sugN < 8 ? sugN : 8;
  for (int i = 0; i < n; i++) {
    float w = (float)txt_largura(TXT_BODY, sugV[i]) + 24.0f + 22.0f + 12.0f + 24.0f;
    if (w > 560.0f) w = 560.0f;
    ws[i] = w; xs[i] = px; px += w + gap;
  }
  // A capsula em foco sempre a vista: a fileira anda o minimo.
  if (sugFoco >= 0 && sugFoco < n && xs[sugFoco] + ws[sugFoco] > largura - (float)k.w - 24.0f)
    rol = xs[sugFoco] + ws[sugFoco] - (largura - (float)k.w - 24.0f);
  gfx_chrome((GfxRect){ x0 - 12.0f, y - 10.0f, largura + 24.0f, h + 20.0f }, 0.5f, 0.92f);
  txt_desenhar_alpha(k, x0 + 8.0f, y + (h - k.h) * 0.5f, 0.6f);
  gfx_recorte(x0 + k.w + 24.0f, y - 10.0f, largura - k.w - 24.0f, h + 20.0f);
  for (int i = 0; i < n; i++) {
    GfxRect r = { x0 + k.w + 24.0f + xs[i] - rol, y, ws[i], h };
    int f = i == sugFoco;
    float c = f ? 0x12 / 255.0f : 0.953f;
    TxtLinha t;
    if (r.x > xMax || r.x + r.w < x0) continue;
    if (f) gfx_cor(r, 0.5f, 0xf3 / 255.0f, 0xf2 / 255.0f, 0xef / 255.0f, 1.0f);
    else gfx_cor(r, 0.5f, 1.0f, 1.0f, 1.0f, 0.10f);
    gfx_icone((GfxRect){ r.x + 20.0f, r.y + (h - 22.0f) * 0.5f, 22.0f, 22.0f }, "aj_search", c, c, c, f ? 1.0f : 0.7f);
    t = f ? txt_linha_corta(TXT_BODY, sugV[i], TINTA_FOCO, 255, r.w - 78.0f)
          : txt_linha_corta(TXT_BODY, sugV[i], 243, 242, 239, 255, r.w - 78.0f);
    txt_desenhar_alpha(t, r.x + 54.0f, r.y + (h - t.h) * 0.5f, 1.0f);
    alvoToque(r, NULL, toqueSugestao, i, 0);
  }
  gfx_sem_recorte();
}

static void desenharContaModal(void) {
  int lig = ytconta_ligada();
  char ytNome[150] = "", sub[220];
  const ContaPerfil *pf = perfis_item_ativo();
  const char *pNome = (pf && pf->nome[0]) ? pf->nome : i18n("Perfil local");
  float mw = fminf(NV_TELA_W - 64.0f, retrato() ? 660.0f : 620.0f);
  float mh = 368.0f, mx = (NV_TELA_W - mw) * 0.5f, my = (NV_TELA_H - mh) * 0.5f;
  const char *ops[3];
  if (lig) {
    ytconta_nome(ytNome, sizeof ytNome);
    snprintf(sub, sizeof sub, i18n("Sincronizado: %s · playlists, inscrições e gostos do YouTube"), ytNome[0] ? ytNome : "YouTube");
    ops[0] = i18n("Sincronizar agora");
    ops[1] = i18n("Gerenciar conta do YouTube");
  } else {
    snprintf(sub, sizeof sub, i18n("Sem conta do YouTube · usando dados locais de %s"), pNome);
    ops[0] = i18n("Conectar conta do YouTube");
    ops[1] = i18n("Ajustes do LegacyTube");
  }
  ops[2] = i18n("Fechar");
  ajustes_ui_veu();
  alvoToque((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, NULL, toqueContaFecharLt, 0, 0);
  gfx_vidro_ou_solido((GfxRect){ mx, my, mw, mh }, 26.0f / mh, GFX_VIDRO_DENS, 1.0f, 0.09f, 0.10f, 0.12f, 0.97f);
  gfx_anel((GfxRect){ mx, my, mw, mh }, 26.0f / mh, 1.5f, 1, 1, 1, 0.16f);
  { TxtLinha t = txt_linha_corta(TXT_HEADLINE, i18n("Perfil e YouTube"), 243, 242, 239, 255, mw - 56.0f);
    TxtLinha s = txt_linha_corta(TXT_CAPTION2, sub, 195, 200, 212, 255, mw - 56.0f);
    txt_desenhar(t, mx + 28.0f, my + 24.0f);
    txt_desenhar(s, mx + 28.0f, my + 24.0f + t.h + 8.0f); }
  for (int i = 0; i < 3; i++) {
    GfxRect r = { mx + 24.0f, my + 126.0f + i * 74.0f, mw - 48.0f, 62.0f };
    int f = contaFoco == i;
    if (f) gfx_cor(r, 16.0f / r.h, 0xf3 / 255.0f, 0xf2 / 255.0f, 0xef / 255.0f, 1.0f);
    else gfx_cor(r, 16.0f / r.h, 1, 1, 1, 0.08f);
    { TxtLinha l = f ? txt_linha_corta(TXT_BODY, ops[i], TINTA_FOCO, 255, r.w - 36.0f)
                     : txt_linha_corta(TXT_BODY, ops[i], 243, 242, 239, 255, r.w - 36.0f);
      txt_desenhar(l, r.x + 18.0f, r.y + (r.h - l.h) * 0.5f); }
    alvoToque(r, NULL, toqueContaItemLt, i, 0);
  }
}

void legacytubeui_desenhar(Uint32 agora) {
  static Uint32 antes;
  float dt = antes ? (float)(agora - antes) / 1000.0f : 0.0f;
  if (dt > 0.1f) dt = 0.1f;
  antes = agora;
  agoraQuadro = agora;
  if (!topoEm) topoEm = agora ? agora : 1u;
  // Sem fundo proprio: o glClear do app (#0D0D0D ou o sopro do tema) e o fundo.
  if (pag.aberta) desenharPagina();
  else if (!legacytube_disponivel()) {
    TxtLinha t = txt_linha_corta(TXT_HEADLINE, i18n("Disponível no Android por enquanto."), 243, 242, 239, 255, larguraConteudo());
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
  if (!movel() && !menuAberto && !teclado_aberto() && !pag.aberta && zona == Z_CONTEUDO && itemFocado()) {
    TxtLinha d = txt_linha(TXT_CAPTION2, i18n("Segure para opções"), 243, 242, 239, 255);
    txt_desenhar_alpha(d, xDirConteudo() - d.w, NV_TELA_H - 30.0f - d.h, 0.38f);
  }
  if (menuAberto) { ajustes_ui_veu(); desenharMenu(); }
  if (contaModal) desenharContaModal();
  if (teclado_aberto()) teclado_desenhar(agora);
  if (teclado_aberto() && digitando && sugN) desenharSugestoes();
}
