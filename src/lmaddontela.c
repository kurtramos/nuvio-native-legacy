// Ver lmaddontela.h.
//
// MEDIDAS: tudo em px do desenho aprovado (TV 1280x720, telefone 390 de
// largura) vezes `U`. A TV desenha em 1920x1080 (U = 1,5); o telefone numa tela
// virtual menor (laEsc), em que 44 dp dao 75 unidades.
//
// FOCO: cada quadro registra os itens (item()), e as setas andam pelos
// retangulos do ultimo quadro. Uma folha ou pergunta zera a lista (camada()):
// so quem esta por cima recebe tecla e dedo.
//
// SEGREDO: o link so aparece no campo enquanto a pessoa o esta pondo. Depois
// de adicionado ele nunca volta para a tela, nem para o log.
#include "lmaddontela.h"
#include "ajustes.h"
#include "anim.h"
#include "celbotao.h"
#include "celular.h"
#include "escala.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "legadrive.h"
#include "lmaddon.h"
#include "perfiltv.h"
#include "perfis.h"
#include "plrui.h"
#include "ponteiro.h"
#include "sessao.h"
#include "teclado.h"
#include "teclavoltar.h"
#include "text.h"
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int cel(void) {
#ifdef NV_TOUCH_UI
  return layout_modo_mobile();
#else
  return 0;
#endif
}
static float laEsc(void) { return cel() ? escala_min(1.75f) : 1.0f; }
#define LW (NV_LAYOUT_REAL_W / laEsc())
#define LH (NV_LAYOUT_REAL_H / laEsc())
#define TOQUE_MIN 132.0f     // 44 dp no telefone (1080 = lado curto)
static float U = 1.5f;

static int fraco(void) {
  return anim_politica_reduzida || ajustes_animacoes_reduzidas() || ptv_gpu_fraca_atual() || gfx_efeitos_minimos();
}

// --- estado ---------------------------------------------------------------------
enum { T_LISTA = 0, T_LINK };
enum { M_NADA = 0, M_ESCOLHA, M_REMOVER };
enum { // o que recebe foco e toque
  I_NADA = 0, I_VOLTAR, I_LINHA = 10,                 // + indice
  I_ADD = 40, I_YT,
  O_LIGA = 50, O_QUAL, O_CHECAR, O_SOBE, O_DESCE, O_NOME, O_LINK, O_REMOVE, O_FECHAR, O_CHAVE, O_ALCA,
  L_CAMPO = 70, L_CHECAR, L_CANCELAR, L_COLAR, L_LIMPAR, L_PARAR, L_PIN, L_E1, L_E2,
  F_ADD = 90, F_NAO, F_QUAL,
  R_FICA = 100, R_REMOVE,
  E_OPC = 120 };                                      // + indice

static int aberta, tela, modal, folha;                // folha: as opcoes no telefone
static int foco, zona, focoVolta, zonaVolta;
static char selCh[16];                                // o addon das opcoes
static int selItem;                                   // a linha da lista que o painel mostra
static LmaVista V[LMA_MAX];
static int nV;
static float rol, rolMax, rolF, rolFMax, rolM, rolMMax, rolL, rolLAlvo;   // pagina, folha, pergunta, lista da TV
static int rolaPara = -1, rolFim;                     // telefone: a linha a mostrar; ir ao fim da pagina
static int focoMudou;
static char linkTxt[1100];
static char trocaCh[16];                              // o addon que muda de link
static int trocaDe = -1, linkDoCel, estAntes;         // trocaDe: o lugar dele neste quadro
static LmaCheque ck;
static enum { TK_NADA = 0, TK_LINK, TK_NOME } tk;
static char tkCh[16];
static Uint32 okDesde, agoraQ, perguntaEm;            // perguntaEm: quando "Remover?" abriu
static int okArmado;
// Mover: a lista mostrada ja vem na ordem nova; nada muda ate soltar.
static int movendo, movDe, movPara, movToque;
static char movCh[16];
static float movY, listaY0, listaPasso;
// A folha de escolha (qualidade): de um addon, do link novo ou do YouTube Music.
static struct { char tit[100], op[LMA_OPC_MAX][64]; int n, sel, de; } esc;
enum { ESC_ADDON = 0, ESC_NOVO, ESC_YT };

typedef struct { int id, zona, off; GfxRect r; } Item;
static Item it[80];
static int nIt, medindo, menor;
static int itCam = -1;                                // de que camada e a lista `it`
static int camAgora(void) { return tela * 100 + modal * 10 + folha * 2 + movendo; }
static float folga, cy0, cy1;                         // sobra do cartao; faixa que recebe toque
static float aperto = 0.86f;                          // com `menor`: quanto as linhas das opcoes encolhem

static void ativar(int id);
static int achar(const char *ch) { for (int i = 0; i < nV; i++) if (!strcmp(V[i].chave, ch)) return i; return -1; }
static int selIdx(void) { return achar(selCh); }

static void focar(int id, int z) { foco = id; zona = z; focoMudou = 1; }
static void atualizarLista(void) { nV = lmaddon_lista(V, LMA_MAX); }
// TV: o painel mostra a linha em foco.
static void marcarLinha(void) {
  if (tela != T_LISTA || cel() || zona || modal || movendo) return;
  if (foco >= I_LINHA && foco < I_LINHA + nV) { selItem = foco; snprintf(selCh, sizeof selCh, "%s", V[foco - I_LINHA].chave); }
  else if (foco == I_ADD || foco == I_YT) selItem = foco;
}
// A lista muda por baixo (LegaSync): o foco e o painel seguem o addon, nao o lugar.
// Se ele saiu, ficam com quem tomou o lugar dele.
static void seguirAddon(void) {
  int i = selIdx(), era = selItem - I_LINHA, linha = era >= 0 && era < LMA_MAX;
  if (i < 0) {
    i = !linha ? 0 : era < nV ? era : nV - 1;
    snprintf(selCh, sizeof selCh, "%s", V[i].chave);
    folha = 0; okArmado = 0;
    if (modal != M_ESCOLHA || esc.de != ESC_YT) modal = M_NADA;
    if (linha && !modal) { selItem = I_LINHA + i; focar(selItem, 0); }
  }
  if (linha && selItem != I_LINHA + i) {
    if (foco == selItem) foco = I_LINHA + i;
    selItem = I_LINHA + i; focoMudou = 1;
  }
}
// Entrou, saiu ou trocou de lugar algum (LegaSync) desde o ultimo quadro? Se
// nao, V fica com os dados de agora.
static int listaMudou(void) {
  LmaVista v2[LMA_MAX];
  int n = lmaddon_lista(v2, LMA_MAX);
  if (n != nV) return 1;
  for (int i = 0; i < n; i++) if (strcmp(v2[i].chave, V[i].chave)) return 1;
  memcpy(V, v2, sizeof V);
  return 0;
}

static void limparLink(void) { memset(linkTxt, 0, sizeof linkTxt); linkDoCel = 0; }
// O que a pessoa colou, digitou ou mandou do celular. Sem um link la dentro, fica
// como veio: ela ve o que escreveu.
static void porLink(const char *t) {
  char l[sizeof linkTxt];
  int achou = lma_link_do_texto(t, l, sizeof l);
  snprintf(linkTxt, sizeof linkTxt, "%.*s", (int)sizeof linkTxt - 1, achou ? l : t);
  memset(l, 0, sizeof l);
}
static void irLista(void) {
  lmaddon_checar_parar();
  limparLink();
  celb_fechar_dono(CELB_ADDON);
  tela = T_LISTA; trocaCh[0] = 0; trocaDe = -1; modal = M_NADA; folha = 0; rol = rolF = rolM = 0.0f; rolFim = 0;
  atualizarLista();
}
static void irLink(const char *chave) {               // "" = um addon novo
  lmaddon_checar_parar();
  limparLink();
  snprintf(trocaCh, sizeof trocaCh, "%s", chave);
  trocaDe = trocaCh[0] ? achar(trocaCh) : -1;
  tela = T_LINK; modal = M_NADA; folha = 0; rol = rolF = rolM = 0.0f; rolFim = 0; estAntes = LMC_NADA;
  focar(L_CAMPO, 0);
}
static void mostrarNaLista(int i) {
  irLista();
  if (i < 0 || i >= nV) i = 0;
  rolaPara = i;
  if (nV) { snprintf(selCh, sizeof selCh, "%s", V[i].chave); selItem = I_LINHA + i; focar(I_LINHA + i, 0); }
  else focar(I_ADD, 0);
}

void lmaddontela_abrir(void) {
  aberta = 1; itCam = -1;
  movendo = 0; okArmado = 0; tk = TK_NADA; rolL = rolLAlvo = 0.0f;
  mostrarNaLista(0);
  lmaddon_checar_novos();
}
void lmaddontela_fechar(void) {
  if (!aberta) return;
  irLista();
  aberta = 0; movendo = 0; tk = TK_NADA;
}
int lmaddontela_aberta(void) { return aberta; }

// --- pecas ----------------------------------------------------------------------
typedef struct { int r, g, b; } Cor;
static const Cor C1 = { 245, 246, 248 }, C2 = { 211, 215, 223 }, C3 = { 197, 202, 212 },
                 CAV = { 255, 194, 122 }, CRUIM = { 255, 179, 167 }, COFF = { 146, 152, 165 };
static float ac[3];
static Cor cAc, cAcT, cTinta;                         // realce, realce claro (texto), tinta sobre o realce
static void cores(void) {
  float t = ajustes_acento_tinta(&ac[0], &ac[1], &ac[2]);
  int *p = &cAcT.r, *q = &cAc.r;
  for (int i = 0; i < 3; i++) { q[i] = (int)(ac[i] * 255.0f + 0.5f); p[i] = (int)((ac[i] * 0.52f + 0.48f) * 255.0f + 0.5f); }
  cTinta = t > 0.5f ? (Cor){ 255, 255, 255 } : (Cor){ 11, 12, 16 };
}

// O estilo de corpo mais perto, por baixo, de `px` do desenho.
static TxtEstilo E(float px, int forte) {
  static const struct { int c; TxtEstilo e; } R[] = { { 15, TXT_ILHA_HORA }, { 16, TXT_ILHA_NUM }, { 17, TXT_ILHA_GENERO },
    { 18, TXT_G18R }, { 19, TXT_ILHA_SUB }, { 20, TXT_AJ_SUB }, { 22, TXT_AJ_TEXTO }, { 24, TXT_ILHA_CORPO },
    { 25, TXT_DET_META }, { 28, TXT_G28R } };
  static const struct { int c; TxtEstilo e; } B[] = { { 16, TXT_G16B }, { 18, TXT_AJ_CHIP }, { 20, TXT_G20B }, { 21, TXT_G21B },
    { 22, TXT_ILHA_SECAO }, { 23, TXT_G23B }, { 24, TXT_ILHA_NOME }, { 25, TXT_AJ_NOME }, { 26, TXT_G26B }, { 28, TXT_G28B },
    { 30, TXT_G30B }, { 33, TXT_AJ_INSP }, { 36, TXT_ILHA_PERGUNTA }, { 40, TXT_ILHA_TITULO }, { 50, TXT_NOV_TITULO } };
  float q = px * U * (menor ? 0.86f : 1.0f) + 0.6f;
  int n = forte ? (int)(sizeof B / sizeof *B) : (int)(sizeof R / sizeof *R), k = 0;
  for (int i = 0; i < n; i++) if ((float)(forte ? B[i].c : R[i].c) <= q) k = i;
  return forte ? B[k].e : R[k].e;
}
static float altE(TxtEstilo e) { return (float)txt_linha(e, "Ag", 255, 255, 255, 255).h; }
static float largE(TxtEstilo e, const char *s) { return (float)txt_largura(e, s); }
static float T(TxtEstilo e, const char *s, float x, float y, float lim, Cor c, float a) {
  TxtLinha l;
  if (!s || !s[0] || lim < 8.0f) return 0.0f;
  l = txt_linha_corta(e, s, c.r, c.g, c.b, 255, lim);
  if (!medindo) txt_desenhar_alpha(l, x, y, a);
  return (float)l.w;
}
static void TC(TxtEstilo e, const char *s, float cx, float cy, float lim, Cor c, float a) {
  TxtLinha l;
  if (medindo || !s || !s[0]) return;
  l = txt_linha_corta(e, s, c.r, c.g, c.b, 255, lim);
  txt_desenhar_alpha(l, cx - (float)l.w * 0.5f, cy - (float)l.h * 0.5f, a);
}
// Paragrafo; devolve a altura.
static float P(TxtEstilo e, const char *s, float x, float y, float w, Cor c, float a, int max) {
  return txt_bloco_corta(e, s, c.r, c.g, c.b, x, y, w, altE(e) * 1.17f, medindo ? 0.0f : a, max);
}
// Uma linha; se nao couber e houver altura (`alt`), duas. Devolve a altura usada.
static float T2(TxtEstilo e, const char *s, float x, float y, float lim, float alt, Cor c, float a) {
  if (largE(e, s) > lim) {
    int m0 = medindo;
    float h;
    medindo = 1; h = P(e, s, 0, 0, lim, c, 0, 2); medindo = m0;
    if (h <= alt) return P(e, s, x, y, lim, c, a, 2);
  }
  T(e, s, x, y, lim, c, a);
  return altE(e);
}
static float medir2(TxtEstilo e, const char *s, float lim, float alt) { float h; int m0 = medindo; medindo = 1; h = T2(e, s, 0, 0, lim, alt, C1, 0); medindo = m0; return h; }
static void IC(const char *n, float x, float y, float t, Cor c, float a) {
  if (!medindo) gfx_icone((GfxRect){ x, y, t, t }, n, c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, a);
}
static float ra(GfxRect r, float px) { float m = fminf(r.w, r.h); return m > 1.0f ? fminf(0.5f, px * U / m) : 0.5f; }
static void vidro(GfxRect r, float px) {
  float k = ra(r, px);
  if (medindo) return;
  gfx_cor(r, k, 1, 1, 1, 0.075f);
  if (!fraco()) gfx_luz_canto(r, k, r.w * 0.10f, -r.h * 0.05f, fmaxf(r.w, r.h) * 0.75f, 1, 1, 1, 0.10f);
  gfx_vidro_aro(r, k, 1.5f, 1, 1, 1, 0.18f);
}
static void sub(GfxRect r, float px, float a) {
  float k = ra(r, px);
  if (medindo) return;
  gfx_cor(r, k, 1, 1, 1, 0.07f * a);
  gfx_vidro_aro(r, k, 1.4f, 1, 1, 1, 0.14f * a);
}
static void solido(GfxRect r, float px) {
  float k = ra(r, px);
  gfx_vidro_ou_solido(r, k, GFX_VIDRO_DENS, 1.0f, 0.125f, 0.140f, 0.175f, 0.98f);
  if (!fraco()) gfx_luz_canto(r, k, r.w * 0.10f, -r.h * 0.04f, r.w * 0.8f, 1, 1, 1, 0.09f);
  gfx_vidro_aro(r, k, 1.5f, 1, 1, 1, 0.20f);
}
static void giro(float x, float y, float t, Cor c, float a) {
  float f = ajustes_animacoes_reduzidas() ? 0.1f : fmodf((float)agoraQ / 1200.0f, 1.0f);
  if (medindo) return;
  gfx_arco((GfxRect){ x, y, t, t }, fmaxf(2.0f, t * 0.12f), 0.0f, 1.0f, 1, 1, 1, 0.16f * a);
  gfx_arco((GfxRect){ x, y, t, t }, fmaxf(2.0f, t * 0.12f), f, 0.30f, c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, a);
}
static int emFoco(int id) { return !cel() && foco == id && !movendo; }
static void anel(GfxRect r, float px) { if (!medindo) gfx_anel_fora(r, ra(r, px), 4.5f, 4.0f, 1, 1, 1, 0.96f); }

static void ptFoco(int id, int z) { if (!movendo) { foco = id; zona = z; } }
static void ptAtiva(int id, int z) { if (movendo) return; foco = id; zona = z; ativar(id); }
static int alvo(GfxRect r, PonteiroFn f, PonteiroFn atv, int a, int b) {   // 0 = fora da faixa que recebe toque
  if (cel()) {
    float m = TOQUE_MIN / laEsc();
    if (r.w < m) { r.x -= (m - r.w) * 0.5f; r.w = m; }
    if (r.h < m) { r.y -= (m - r.h) * 0.5f; r.h = m; }
  }
  if (r.y < cy0) { r.h -= cy0 - r.y; r.y = cy0; }
  if (r.y + r.h > cy1) r.h = cy1 - r.y;
  if (r.h <= 6.0f) return 0;
  ponteiro_alvo(r.x, r.y, r.w, r.h, f, atv, a, b);
  return 1;
}
static void item(int id, GfxRect r, int z, int off) {
  if (medindo) return;
  if (nIt < (int)(sizeof it / sizeof *it)) it[nIt++] = (Item){ id, z, off, r };
  if (off) return;
  // Segurar OK move: na TV a linha espera o OK inteiro (apertar e soltar).
  if (!cel() && id >= I_LINHA && id < I_LINHA + LMA_MAX) alvo(r, ptFoco, NULL, id, z);
  else alvo(r, ptFoco, ptAtiva, id, z);
}
static void camada(void) { nIt = 0; ponteiro_camada(); ponteiro_alvo(0, 0, LW, LH, NULL, NULL, 0, 0); cy0 = 0.0f; cy1 = LH; }

enum { B_CHEIO = 0, B_VIDRO, B_OFF, B_RUIM };
static float botaoW(const char *s, const char *ic, float h) {
  float px = h >= 50.0f ? (cel() ? 16.0f : 18.0f) : (cel() ? 15.0f : 15.0f);
  return largE(E(px, 1), s) + (h >= 50.0f ? 48.0f : 32.0f) * U + (ic ? 29.0f * U : 0.0f);
}
static float botao(int id, int z, float x, float y, float w, float h, const char *s, const char *ic, int tipo) {
  float px = h >= 50.0f ? (cel() ? 16.0f : 18.0f) : 15.0f, is = 20.0f * U, vi = ic ? is + 9.0f * U : 0.0f, tw;
  TxtEstilo e = E(px, 1);
  GfxRect r;
  Cor c = tipo == B_CHEIO ? cTinta : tipo == B_OFF ? COFF : tipo == B_RUIM ? CRUIM : C1;
  if (w <= 0.0f) w = botaoW(s, ic, h);
  r = (GfxRect){ x, y, w, h * U };
  if (medindo) return w;
  // Texto comprido (outras linguas): primeiro sai o icone, depois a letra encolhe.
  if (ic && largE(e, s) > w - 24.0f - vi) { ic = NULL; vi = 0.0f; }
  while (px > 13.0f && largE(e, s) > w - 24.0f) e = E(px -= 1.0f, 1);
  if (tipo == B_CHEIO) {
    if (!fraco()) gfx_rect((GfxRect){ r.x - 14.0f, r.y - 4.0f, r.w + 28.0f, r.h + 26.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, ac[0], ac[1], ac[2], 0.35f);
    gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 1.0f);
  } else if (tipo == B_RUIM) { gfx_cor(r, 0.5f, 1.0f, 0.43f, 0.36f, 0.16f); gfx_anel(r, 0.5f, 1.5f, 1.0f, 0.55f, 0.49f, 0.5f); }
  else if (tipo == B_OFF) { gfx_cor(r, 0.5f, 0.106f, 0.118f, 0.145f, 0.9f); gfx_anel(r, 0.5f, 1.5f, 1, 1, 1, 0.14f); }
  else { gfx_cor(r, 0.5f, 1, 1, 1, emFoco(id) ? 0.20f : 0.10f); gfx_anel(r, 0.5f, 1.5f, 1, 1, 1, 0.21f); }
  tw = fminf(largE(e, s), r.w - 24.0f - vi);
  { float tx = r.x + (r.w - tw - vi) * 0.5f;
    if (ic) { IC(ic, tx, r.y + (r.h - is) * 0.5f, is, c, 1.0f); tx += vi; }
    T(e, s, tx, r.y + (r.h - altE(e)) * 0.5f, tw + 2.0f, c, 1.0f); }
  if (emFoco(id)) anel(r, 100.0f);
  item(id, r, z, tipo == B_OFF);
  return w;
}
static void chave(float x, float yc, int on, float a) {     // x = a borda direita
  float w = (cel() ? 50.0f : 56.0f) * U, h = (cel() ? 30.0f : 32.0f) * U, k = h - 8.0f * U;
  GfxRect r = { x - w, yc - h * 0.5f, w, h };
  if (medindo) return;
  if (on && !fraco()) gfx_rect((GfxRect){ r.x - 14.0f, r.y - 12.0f, r.w + 28.0f, r.h + 24.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, ac[0], ac[1], ac[2], 0.32f * a);
  if (on) gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], a);
  else { gfx_cor(r, 0.5f, 1, 1, 1, 0.16f * a); gfx_anel(r, 0.5f, 1.2f, 1, 1, 1, 0.20f * a); }
  { float kx = on ? r.x + r.w - k - 4.0f * U : r.x + 4.0f * U, v = on ? 1.0f : 0.80f;
    int ti = on && ac[0] > 0.9f && ac[1] > 0.9f && ac[2] > 0.9f;   // realce branco: a bolinha fica escura
    gfx_cor((GfxRect){ kx, r.y + 4.0f * U, k, k }, 0.5f, ti ? 0.08f : v, ti ? 0.09f : v, ti ? 0.11f : v, a); }
}
static float cuidado(const char *ic, const char *s, float x, float y, float w) {
  float t = (cel() ? 18.0f : 20.0f) * U, dx = t + (cel() ? 11.0f : 14.0f) * U, h;
  IC(ic, x, y + 1.0f * U, t, cAc, 1.0f);
  h = P(E(cel() ? 14.0f : 16.0f, 0), s, x + dx, y, w - dx, C2, 1.0f, 7);
  return fmaxf(h, t);
}
// Um corpo num cartao: mede, encolhe a letra se nao couber, e desenha com a
// sobra em `folga`. h <= 0: a altura sai do conteudo.
typedef float (*Corpo)(float x, float y, float w);
static float medir(Corpo f, float w) { float h; int m = medindo; medindo = 1; folga = 0.0f; h = f(0, 0, w); medindo = m; return h; }
static float altCartao(Corpo f, float w, float padX, float padY) { menor = 0; return medir(f, w - 2.0f * padX * U) + 2.0f * padY * U; }
static GfxRect cartao(Corpo f, float x, float y, float w, float h, float padX, float padY, float raio) {
  GfxRect r;
  float q;
  menor = 0;
  q = medir(f, w - 2.0f * padX * U);
  if (h > 0.0f && q > h - 2.0f * padY * U) {
    float antes = 0.0f;                               // so as opcoes usam `aperto`: nos outros o segundo passo ja para
    menor = 1;
    for (aperto = 0.86f; (q = medir(f, w - 2.0f * padX * U)) > h - 2.0f * padY * U && q != antes && aperto > 0.71f; antes = q) aperto -= 0.04f;
  }
  if (h <= 0.0f) h = q + 2.0f * padY * U;
  r = (GfxRect){ x, y, w, h };
  vidro(r, raio);
  folga = fmaxf(0.0f, h - 2.0f * padY * U - q);
  f(x + padX * U, y + padY * U, w - 2.0f * padX * U);
  folga = 0.0f; menor = 0;
  return r;
}
static float vao(float px) { return px * U * (menor ? 0.7f : 1.0f); }

// --- textos de um addon -----------------------------------------------------------
static void haQuanto(long s, char *d, size_t n) {
  if (s < 60) snprintf(d, n, "%s", i18n("agora"));
  else if (s < 3600) snprintf(d, n, i18n("há %ld min"), s / 60);
  else if (s < 172800) snprintf(d, n, i18n("há %ld h"), s / 3600);
  else snprintf(d, n, i18n("há %d dias"), (int)(s / 86400));
}
static const char *qualDe(const LmaVista *v) { return v->qualRotulo; }
// A linha de estado na lista. NULL no icone = o giro.
static const char *estado(const LmaVista *v, char *d, size_t n, Cor *c) {
  int curto = cel();
  *c = C2;
  if (!v->ligado) { *c = C3; snprintf(d, n, "%s", curto ? i18n("Desligado, não é perguntado") : i18n("Não é perguntado")); return "aj_ban"; }
  if (v->checando) { snprintf(d, n, "%s", i18n("Verificando…")); return NULL; }
  if (v->estado == LMAE_NOVO) { *c = C3; snprintf(d, n, "%s", i18n("Ainda não verificado")); return "aj_clock"; }
  if (v->estado == LMAE_OK) {
    snprintf(d, n, "%s%s%s", i18n("Funcionando"), curto && qualDe(v)[0] ? " · " : "", curto ? qualDe(v) : "");
    return "aj_circle-check";
  }
  *c = CAV;
  snprintf(d, n, "%s", v->estado == LMAE_QUEBRADO ? i18n("O link parou de funcionar") : v->estado == LMAE_PRESO ? i18n("Só responde ao app dele")
           : !v->pulando ? i18n("Sem resposta") : curto ? i18n("Sem resposta, pulado") : i18n("Sem resposta. Pulado por 5 minutos"));
  return v->estado == LMAE_QUEBRADO ? "aj_unlink" : v->estado == LMAE_PRESO ? "aj_lock" : "aj_triangle-alert";
}
// Devolve a altura: um texto comprido usa duas linhas quando ha `alt` para elas.
static float linhaEstado(const LmaVista *v, float x, float y, float lim, float alt, float a) {
  char d[160];
  Cor c;
  const char *ic = estado(v, d, sizeof d, &c);
  TxtEstilo e = E(cel() ? 13.0f : 15.0f, 0);
  float t = 16.0f * U, h = altE(e);
  if (ic) IC(ic, x, y + (h - t) * 0.5f, t, c, a); else giro(x, y + (h - t) * 0.5f, t, c, a);
  return T2(e, d, x + t + 6.0f * U, y, lim - t - 6.0f * U, alt, c, a);
}
static int sincroniza(void) { return perfis_ativo() > 0 && ajustes_legasync_livetv() && (sessao_logada() || legadrive_ligado()); }

// Lugar de V[i] entre os ligados (1..m); 0 = desligado.
static int lugar(int i, int *m) {
  int k = 0, l = 0;
  for (int j = 0; j < nV; j++) if (V[j].ligado) { k++; if (j == i) l = k; }
  *m = k;
  return l;
}
// Para onde a seta leva: os desligados nao contam na ordem. -1 = nao da.
static int destino(int i, int d) {
  int j = i + d;
  if (i < 0) return -1;
  while (V[i].ligado && j >= 0 && j < nV && !V[j].ligado) j += d;
  return j >= 0 && j < nV ? j : -1;
}
// A lista como aparece: com o que esta sendo movido no lugar novo.
static int naTela(int pos) {
  if (!movendo) return pos;
  if (pos == movPara) return movDe;
  { int k = pos > movPara ? pos - 1 : pos; return k >= movDe ? k + 1 : k; }
}

// --- fundo, cabecalho e dicas -------------------------------------------------------
static void fundo(void) {
  GfxRect t = { 0, 0, LW, LH };
  float g = fmaxf(LW, LH);
  gfx_cor(t, 0, 0.027f, 0.031f, 0.043f, 1.0f);
  gfx_luz_canto(t, 0, LW * 0.12f, LH * 0.10f, g * 0.55f, ac[0], ac[1], ac[2], 0.24f);
  gfx_luz_canto(t, 0, LW * 0.96f, LH * 0.98f, g * 0.55f, ac[0] * 0.55f + 0.31f, ac[1] * 0.55f + 0.14f, ac[2] * 0.55f + 0.33f, 0.20f);
}
static float x0(void) { return cel() ? fmaxf(16.0f * U, (LW - 600.0f * U) * 0.5f) : 32.0f * U + ajustes_rail_largura_fixa(); }
static float larg(void) { return cel() ? LW - 2.0f * x0() : LW - x0() - 28.0f * U; }

static float cabecalho(const char *cima, const char *tit, const char *ic, const char *dir, const char *dirSub) {
  float x = x0(), w = larg();
  if (cel()) {
    float y = 20.0f * U, b = 44.0f * U, lim = ilha_limite_dir(y, y + b, 10.0f, x + w), tx = x + b + 13.0f * U;
    TxtEstilo e1 = E(12, 1), e2 = E(23, 1);
    GfxRect r = { x, y, b, b };
    float h = altE(e1) + altE(e2);
    for (float q = 19.0f; q > 14.0f && largE(e2, tit) > lim - tx; q -= 2.0f) e2 = E(q, 1);
    gfx_cor(r, 0.34f, 1, 1, 1, 0.09f); gfx_anel(r, 0.34f, 1.4f, 1, 1, 1, 0.18f);
    IC("aj_chevron-left", x + 11.0f * U, y + 11.0f * U, 22.0f * U, C1, 1.0f);
    T(e1, cima, tx, y + (b - h) * 0.5f, lim - tx, cAcT, 1.0f);
    T(e2, tit, tx, y + (b - h) * 0.5f + altE(e1), lim - tx, C1, 1.0f);
    item(I_VOLTAR, r, 0, 0);
    return y + b;
  }
  { GfxRect r = { x, 75.0f * U, w, 64.0f * U }, q = { x + 15.0f * U, r.y + 10.5f * U, 43.0f * U, 43.0f * U };
    TxtEstilo e1 = E(14, 1), e2 = E(28, 1), e3 = E(16, 1), e4 = E(14, 0);
    float h = altE(e1) + altE(e2), xd = r.x + r.w - 22.0f * U, wd = 0.0f;
    gfx_cor(r, ra(r, 20), 1, 1, 1, 0.06f);
    if (!fraco()) gfx_luz_canto(r, ra(r, 20), 0, r.h * 0.5f, r.w * 0.6f, ac[0], ac[1], ac[2], 0.22f);
    gfx_vidro_aro(r, ra(r, 20), 1.5f, 1, 1, 1, 0.24f);
    gfx_cor(q, 0.30f, ac[0], ac[1], ac[2], 1.0f);
    IC(ic, q.x + 10.0f * U, q.y + 10.0f * U, 23.0f * U, cTinta, 1.0f);
    if (dir) {
      float w1 = largE(e3, dir), w2 = dirSub ? largE(e4, dirSub) : 0.0f, yy = r.y + (r.h - altE(e3) - (dirSub ? altE(e4) + 2.0f : 0.0f)) * 0.5f;
      wd = fmaxf(w1, w2) + 24.0f * U;
      T(e3, dir, xd - w1, yy, w1 + 2.0f, C1, 1.0f);
      if (dirSub) T(e4, dirSub, xd - w2, yy + altE(e3) + 2.0f, w2 + 2.0f, C3, 1.0f);
    }
    T(e1, cima, q.x + q.w + 15.0f * U, r.y + (r.h - h) * 0.5f, xd - wd - q.x - q.w - 15.0f * U, cAcT, 1.0f);
    T(e2, tit, q.x + q.w + 15.0f * U, r.y + (r.h - h) * 0.5f + altE(e1), xd - wd - q.x - q.w - 15.0f * U, C1, 1.0f);
    return r.y + r.h; }
}
// Pares tecla, acao; NULL fecha.
static void dicas(const char *const *p) {
  float x = x0(), h = 25.0f * U, y = LH - 26.0f * U - h;
  if (cel()) return;
  for (; p[0]; p += 2) {
    TxtEstilo e1 = E(14, 1), e2 = E(15, 0);
    float w1 = largE(e1, p[0]);
    GfxRect r = { x, y, w1 + 18.0f * U, h };
    gfx_cor(r, 0.30f, 1, 1, 1, 0.12f); gfx_anel(r, 0.30f, 1.2f, 1, 1, 1, 0.16f);
    T(e1, p[0], x + 9.0f * U, y + (h - altE(e1)) * 0.5f, w1 + 2.0f, C1, 1.0f);
    x += r.w + 9.0f * U;
    x += T(e2, p[1], x, y + (h - altE(e2)) * 0.5f, 360.0f * U, C3, 1.0f) + 22.0f * U;
  }
}
// A faixa fixa de baixo (telefone): o que rola passa por tras dela.
static float barraBaixo(float extra) {
  float h = 52.0f * U, y = LH - 26.0f * U - h - extra;
  gfx_cor((GfxRect){ 0, y - 14.0f * U, LW, LH - y + 14.0f * U }, 0, 0.027f, 0.031f, 0.043f, 0.94f);
  gfx_cor((GfxRect){ 0, y - 14.0f * U, LW, 1.5f }, 0, 1, 1, 1, 0.08f);
  cy0 = 0.0f; cy1 = LH;
  // O que ficou por baixo dela nao recebe o dedo.
  ponteiro_alvo(0, y - 14.0f * U, LW, LH - y + 14.0f * U, NULL, NULL, 0, 0);
  return y;
}

// --- opcoes de um addon (painel na TV, folha no telefone) -----------------------------
static float linhaOp(int id, float x, float y, float w, float h, const char *t, const char *s, Cor cs, Cor ct, int seta, int ultima, float dir) {
  TxtEstilo e1 = E(cel() ? 16.0f : 17.0f, 1), e2 = E(cel() ? 13.0f : 14.0f, 0);
  float h1, h2 = 0.0f, lim = w - dir - (seta ? 28.0f * U : 0.0f), alt, ty;
  GfxRect r = { x - 10.0f * U, y, w + 20.0f * U, h };
  if (medindo) return y + h;
  for (float q = 14.0f; q > 11.0f && largE(e1, t) > lim; q -= 1.0f) e1 = E(q, 1);
  h1 = altE(e1); alt = cel() ? h - h1 : 0.0f;
  if (s && s[0]) h2 = medir2(e2, s, lim, alt);
  ty = y + (h - h1 - h2) * 0.5f;
  if (id && emFoco(id)) { GfxRect f = { r.x, r.y + 2.0f, r.w, r.h - 4.0f }; gfx_cor(f, ra(f, 14), 1, 1, 1, 0.12f); gfx_anel(f, ra(f, 14), 3.5f, 1, 1, 1, 0.96f); }
  T(e1, t, x, ty, lim, ct, 1.0f);
  if (h2 > 0.0f) T2(e2, s, x, ty + h1, lim, alt, cs, 1.0f);
  if (seta) IC("aj_chevron-right", x + w - 18.0f * U, y + (h - 18.0f * U) * 0.5f, 18.0f * U, C2, 1.0f);
  if (!ultima) gfx_cor((GfxRect){ x, y + h - 1.0f, w, 1.5f }, 0, 1, 1, 1, 0.10f);
  if (id) item(id, r, 1, 0);
  return y + h;
}
static void redondo(int id, const char *ic, float x, float yc, int off) {
  float d = (cel() ? 44.0f : 38.0f) * U, t = 18.0f * U;
  GfxRect r = { x, yc - d * 0.5f, d, d };
  if (medindo) return;
  gfx_cor(r, 0.5f, 1, 1, 1, off ? 0.03f : emFoco(id) ? 0.22f : 0.10f); gfx_anel(r, 0.5f, 1.4f, 1, 1, 1, off ? 0.10f : 0.22f);
  IC(ic, r.x + (d - t) * 0.5f, r.y + (d - t) * 0.5f, t, off ? COFF : C1, 1.0f);
  if (emFoco(id)) anel(r, 100.0f);
  item(id, r, 1, off);
}
static float topoPainel(float x, float y, float w, const char *nome, const char *t, const char *s, const char *acima) {
  float k = (cel() ? 54.0f : 62.0f) * U, tx = x + k + (cel() ? 14.0f : 16.0f) * U, lim = x + w - tx;
  TxtEstilo e0 = E(cel() ? 12.0f : 14.0f, 1), e1 = E(cel() ? 21.0f : 25.0f, 1), e2 = E(cel() ? 13.0f : 15.0f, 0);
  float h0 = acima ? altE(e0) + 2.0f : 0.0f, h1 = altE(e1), h2 = s ? altE(e2) + 3.0f : 0.0f, ty = y + (k - h0 - h1 - h2) * 0.5f;
  if (!medindo) lmaddon_ladrilho((GfxRect){ x, y, k, k }, nome, 1.0f);
  if (cel() && folha) {
    float d = 44.0f * U;
    redondo(O_FECHAR, "aj_x", x + w - d, y + k * 0.5f, 0);
    lim -= d + 10.0f * U;
  }
  if (acima) T(e0, acima, tx, ty, lim, cAcT, 1.0f);
  T(e1, t, tx, ty + h0, lim, C1, 1.0f);
  if (s) T(e2, s, tx, ty + h0 + h1 + 3.0f, lim, C3, 1.0f);
  y += k + 16.0f * U;
  if (!medindo) gfx_cor((GfxRect){ x, y - 1.5f, w, 1.5f }, 0, 1, 1, 1, 0.14f);
  return y;
}
static void versaoHost(const char *ver, const char *host, int casa, char *d, size_t n) {
  size_t k = 0;
  d[0] = 0;
  if (ver[0]) k = (size_t)snprintf(d, n, i18n("Versão %s"), ver);
  if (k < n && host[0]) k += (size_t)snprintf(d + k, n - k, "%s%s", k ? " · " : "", host);
  if (casa && k < n) snprintf(d + k, n - k, " · %s", i18n("Só funciona em casa"));
}
static float corpoOpcoes(float x, float y, float w) {
  int i = selIdx(), m, l, c = cel();
  char s[260], ha[64];
  LmaVista *v;
  float h, y1, kh = menor ? aperto : 1.0f;           // com o aviso, as linhas encolhem junto
  if (i < 0) return y;
  v = &V[i];
  versaoHost(v->versao, v->host, v->casa, s, sizeof s);
  y = topoPainel(x, y, w, v->nome, v->nome, s, NULL);
  if (v->ligado && !v->checando && v->estado != LMAE_OK && v->estado != LMAE_NOVO) {
    const char *t = v->estado == LMAE_QUEBRADO ? i18n("O link dele não leva mais a um addon. Peça um link novo a quem o mantém.")
                  : v->estado == LMAE_PRESO ? i18n("Ele só responde ao app para que foi feito, então o Legacy+ não toca nada dele.")
                  : i18n("Ele parou de responder. As músicas o pulam por 5 minutos, depois ele ganha outra chance.");
    TxtEstilo e = E(c ? 14.0f : 15.0f, 0);
    int m0 = medindo;
    float ht;
    medindo = 1; ht = P(e, t, 0, 0, w - 60.0f * U, C1, 0, 4); medindo = m0;
    y += 11.0f * U;
    if (!medindo) {
      GfxRect r = { x, y, w, ht + 20.0f * U };
      gfx_cor(r, ra(r, 16), 1.0f, 0.76f, 0.48f, 0.14f); gfx_anel(r, ra(r, 16), 1.5f, 1.0f, 0.76f, 0.48f, 0.36f);
      IC("aj_triangle-alert", x + 14.0f * U, y + 11.0f * U, 19.0f * U, CAV, 1.0f);
      P(e, t, x + 45.0f * U, y + 10.0f * U, w - 60.0f * U, C1, 1.0f, 4);
    }
    y += ht + 22.0f * U;
  }
  h = (c ? 54.0f : 50.0f) * U * kh;
  y1 = y; y = linhaOp(O_LIGA, x, y, w, h, i18n("Perguntar a este addon"), NULL, C3, C1, 0, 0, 66.0f * U);
  chave(x + w, y1 + h * 0.5f, v->ligado, 1.0f);
  h = (c ? 62.0f : 56.0f) * U * kh;
  y = linhaOp(v->nQual > 0 ? O_QUAL : 0, x, y, w, h, i18n("Qualidade"), v->nQual > 0 ? qualDe(v) : i18n("Escolhida pelo addon"), C2, C1, v->nQual > 0, 0, 0);
  // A ultima verificacao.
  if (v->haSeg >= 0) haQuanto(v->haSeg, ha, sizeof ha); else ha[0] = 0;
  if (v->checando) snprintf(s, sizeof s, "%s", i18n("Verificando…"));
  else if (v->haSeg < 0) snprintf(s, sizeof s, "%s", i18n("Ainda não verificado"));
  else if (v->estado == LMAE_OK && v->ms) { char q[64]; snprintf(q, sizeof q, i18n("Respondeu em %.1f s"), fmaxf(0.1f, (float)v->ms / 1000.0f)); plrui_decimal(q); snprintf(s, sizeof s, "%s, %s", q, ha); }
  else snprintf(s, sizeof s, "%s, %s", v->estado == LMAE_OK ? i18n("Funcionando") : v->estado == LMAE_QUEBRADO ? i18n("O link parou de funcionar") : v->estado == LMAE_PRESO ? i18n("Só responde ao app dele") : i18n("Sem resposta"), ha);
  { const char *b = i18n("Verificar agora");
    float hb = c ? 44.0f : 38.0f, wb = botaoW(b, NULL, hb);
    y1 = y;
    y = linhaOp(0, x, y, w, h, i18n("Última verificação"), s, v->estado == LMAE_OK || v->estado == LMAE_NOVO || v->checando ? C3 : CAV, C1, 0, 0, wb + 12.0f * U);
    if (!medindo && v->checando) giro(x + w - 26.0f * U, y1 + (h - 26.0f * U) * 0.5f, 26.0f * U, cAc, 1.0f);
    else botao(O_CHECAR, 1, x + w - wb, y1 + (h - hb * U) * 0.5f, wb, hb, b, NULL, B_VIDRO); }
  l = lugar(i, &m);
  { float d = (c ? 44.0f : 38.0f) * U, wt;
    TxtEstilo e = E(c ? 15.0f : 17.0f, 0);
    if (l) snprintf(s, sizeof s, i18n("%d de %d"), l, m); else snprintf(s, sizeof s, "%s", i18n("Desligado"));
    wt = largE(e, s);
    y1 = y;
    y = linhaOp(0, x, y, w, h, i18n("Lugar na ordem"), NULL, C3, C1, 0, 0, d * 2.0f + wt + 34.0f * U);
    T(e, s, x + w - d * 2.0f - 22.0f * U - wt, y1 + (h - altE(e)) * 0.5f, wt + 2.0f, C2, 1.0f);
    redondo(O_SOBE, "aj_arrow-up", x + w - d * 2.0f - 10.0f * U, y1 + h * 0.5f, destino(i, -1) < 0);
    redondo(O_DESCE, "aj_arrow-down", x + w - d, y1 + h * 0.5f, destino(i, 1) < 0); }
  h = (c ? 54.0f : 50.0f) * U * kh;
  y = linhaOp(O_NOME, x, y, w, h, i18n("Renomear"), NULL, C3, C1, 1, 0, 0);
  y = linhaOp(O_LINK, x, y, w, (c ? 62.0f : 58.0f) * U * kh, i18n("Mudar o link"), i18n("Escondido aqui: pode ter uma chave pessoal"), C3, C1, 1, 0, 0);
  y = linhaOp(O_REMOVE, x, y, w, h, i18n("Remover"), NULL, C3, CRUIM, 1, 1, 0);
  return y;
}
static const char *qualYT(void) {
  int q = ajustes_lm_qualidade();
  return q == 1 ? i18n("Normal") : q == 2 ? i18n("Economia de dados") : i18n("Alta");
}
static float corpoYT(float x, float y, float w) {
  y = topoPainel(x, y, w, NULL, "YouTube Music", i18n("Sempre por último"), NULL);
  y = linhaOp(O_QUAL, x, y, w, (cel() ? 62.0f : 58.0f) * U, i18n("Qualidade do áudio"), qualYT(), C2, C1, 1, 0, 0);
  y += 16.0f * U;
  return y + P(E(cel() ? 14.0f : 16.0f, 0), i18n("O YouTube Music toca o que os outros não têm. Ele não sai da lista nem muda de lugar."), x, y, w, C2, 1.0f, 5);
}
static float corpoAntes(float x, float y, float w) {       // "Antes de adicionar"
  int c = cel();
  TxtEstilo e = E(c ? 17.0f : 22.0f, 1);
  float k = (c ? 20.0f : 42.0f) * U, h = altE(e), y0 = y;
  if (!medindo) {
    if (c) IC("aj_circle-alert", x, y + (h - k) * 0.5f, k, CAV, 1.0f);
    else { GfxRect r = { x, y, k, k }; gfx_cor(r, 0.33f, 1.0f, 0.76f, 0.48f, 0.16f); gfx_anel(r, 0.33f, 1.5f, 1.0f, 0.76f, 0.48f, 0.34f);
           IC("aj_circle-alert", x + 10.0f * U, y + 10.0f * U, 22.0f * U, CAV, 1.0f); }
  }
  T(e, i18n("Antes de adicionar"), x + k + (c ? 9.0f : 13.0f) * U, y + (c ? 0.0f : (k - h) * 0.5f), w - k - 13.0f * U, C1, 1.0f);
  y += (c ? h : k) + vao(c ? 10 : 16);
  y += cuidado("aj_puzzle", i18n("O Legacy+ não traz nenhum addon de música e não recomenda nenhum."), x, y, w) + vao(c ? 10 : 16);
  y += cuidado("aj_eye", i18n("Cada addon vê as músicas que você busca e toca, e o seu endereço IP."), x, y, w) + vao(c ? 10 : 16);
  y += cuidado("aj_user", i18n("Outras pessoas mantêm esses addons. Só adicione os de confiança: o que você adiciona é responsabilidade sua."), x, y, w) + vao(c ? 10 : 16);
  if (c || nV) { if (c) y += cuidado("aj_server", i18n("Tem o seu próprio servidor de música? Não precisa de addon. Escolha o design V2 · Studio ou V3 · Novo visual e abra o seu servidor."), x, y, w); return y; }
  { TxtEstilo e1 = E(15, 1), e2 = E(15, 0);
    const char *t1 = i18n("Tem o seu próprio servidor de música?"), *t2 = i18n("Não precisa de addon. Escolha o design V2 · Studio ou V3 · Novo visual e conecte o Navidrome ou outro servidor Subsonic em Meu servidor.");
    float iw = w - 70.0f * U, h1, h2;
    int m0 = medindo;
    medindo = 1; h1 = P(e1, t1, 0, 0, iw, C1, 0, 2); h2 = P(e2, t2, 0, 0, iw, C2, 0, 5); medindo = m0;
    y += folga;
    if (!medindo) {
      sub((GfxRect){ x, y, w, h1 + h2 + 30.0f * U }, 20, 1.0f);
      IC("aj_server", x + 18.0f * U, y + 16.0f * U, 20.0f * U, C1, 1.0f);
      P(e1, t1, x + 52.0f * U, y + 15.0f * U, iw, C1, 1.0f, 2);
      P(e2, t2, x + 52.0f * U, y + 15.0f * U + h1, iw, C2, 1.0f, 5);
    }
    y += h1 + h2 + 30.0f * U; }
  (void)y0;
  return y;
}
static float corpoMovendo(float x, float y, float w) {
  char s[300];
  int m, prox = -1, pos = 0, viu = 0;
  const LmaVista *v = &V[movDe];
  m = 0;
  for (int i = 0; i < nV; i++) {
    int k = naTela(i);
    if (V[k].ligado) m++;
    if (k == movDe) { pos = m; viu = 1; } else if (viu && prox < 0 && V[k].ligado) prox = k;
  }
  y = topoPainel(x, y, w, v->nome, v->nome, NULL, i18n("MOVENDO")) + 18.0f * U;
  if (v->ligado) { snprintf(s, sizeof s, i18n("Agora: %d de %d"), pos, m); y += P(E(19, 1), s, x, y, w, C1, 1.0f, 1) + 5.0f * U; }
  if (!v->ligado) snprintf(s, sizeof s, "%s", i18n("Ele está desligado: o lugar vale quando você o ligar."));
  else if (prox >= 0) snprintf(s, sizeof s, i18n("O LegacyMusic vai perguntar a ele antes de %s. Nada muda até você soltar."), V[prox].nome);
  else snprintf(s, sizeof s, "%s", i18n("O LegacyMusic vai perguntar a ele por último, logo antes do YouTube Music. Nada muda até você soltar."));
  y += P(E(16, 0), s, x, y, w, C2, 1.0f, 5) + 20.0f * U;
  y += cuidado("aj_arrow-up-down", i18n("Cada toque na seta anda um lugar. Os números acompanham."), x, y, w) + 14.0f * U;
  y += cuidado("aj_lock", i18n("O YouTube Music fica sempre por último."), x, y, w);
  return y;
}

// --- a lista ------------------------------------------------------------------------
// O disco na linha da ordem (TV) e o numero no ladrilho (telefone).
static void no(float cx, float cy, float d, const char *t, const char *ic, int tipo) {   // 0 cheio, 1 anel, 2 neutro, 3 vazio
  GfxRect r = { cx - d * 0.5f, cy - d * 0.5f, d, d };
  if (medindo) return;
  if (tipo == 0) gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 1.0f);
  else {
    gfx_cor(r, 0.5f, 0.075f, 0.09f, 0.11f, 1.0f);
    if (tipo == 1) gfx_anel(r, 0.5f, 3.0f, ac[0], ac[1], ac[2], 1.0f); else gfx_anel(r, 0.5f, 2.5f, 1, 1, 1, tipo == 2 ? 0.34f : 0.20f);
  }
  if (ic) IC(ic, cx - d * 0.24f, cy - d * 0.24f, d * 0.48f, tipo == 0 ? cTinta : C1, 1.0f);
  else if (t) TC(E(d > 30.0f * U ? 17.0f : 13.0f, 1), t, cx, cy, d, tipo == 0 ? cTinta : C1, 1.0f);
}
static void linhaAddon(int pos, GfxRect r, int num) {
  int i = naTela(pos), sobe = movendo && i == movDe, id = I_LINHA + i, c = cel();
  const LmaVista *v = &V[i];
  float a = movendo && !sobe ? 0.75f : 1.0f, k = 44.0f * U, x = r.x + (c ? 15.0f : 14.0f) * U, dir = r.x + r.w - (c ? 4.0f : 16.0f) * U, tx = x + k + (c ? 11.0f : 14.0f) * U;
  TxtEstilo e1 = E(c ? 16.0f : 19.0f, 1), e2 = E(c ? 13.0f : 15.0f, 0);
  float h1 = altE(e1), h2 = altE(e2), alt = c ? r.h - h1 - 8.0f * U : 0.0f, ty;
  char n[8];
  if (sobe && movToque) { r.y = movY - r.h * 0.5f; r.x += 8.0f * U; x += 8.0f * U; dir += 8.0f * U; tx += 8.0f * U; }
  if (sobe) { gfx_cor(r, ra(r, 20), 0.105f, 0.125f, 0.157f, 1.0f); gfx_cor(r, ra(r, 20), ac[0], ac[1], ac[2], 0.20f); gfx_anel(r, ra(r, 20), 1.5f, ac[0], ac[1], ac[2], 0.55f); if (!c) anel(r, 20); }
  else if (!c && (emFoco(id) || (selItem == id && !movendo))) {
    gfx_cor(r, ra(r, 20), ac[0], ac[1], ac[2], 0.18f); gfx_anel(r, ra(r, 20), 1.5f, ac[0], ac[1], ac[2], 0.55f);
    if (emFoco(id)) anel(r, 20);
  } else sub(r, 20, a);
  lmaddon_ladrilho((GfxRect){ x, r.y + (r.h - k) * 0.5f, k, k }, v->nome, v->ligado ? a : a * 0.75f);
  if (c) {
    snprintf(n, sizeof n, "%d", num);
    if (v->ligado) no(x + 5.0f * U, r.y + (r.h - k) * 0.5f + 5.0f * U, 23.0f * U, n, NULL, 0);
    // A alca de arrastar: seis pontos.
    { float gx = dir - 22.0f * U, gy = r.y + r.h * 0.5f;
      for (int q = 0; q < 6; q++) gfx_cor((GfxRect){ gx + (float)(q & 1) * 7.0f * U - 2.0f * U, gy + (float)(q / 2 - 1) * 7.0f * U - 2.0f * U, 4.0f * U, 4.0f * U }, 0.5f, 0.77f, 0.79f, 0.83f, a); }
    dir -= 44.0f * U;
    chave(dir, r.y + r.h * 0.5f, v->ligado, a);
    dir -= 60.0f * U;
  } else {
    if (sobe) IC("aj_arrow-up-down", dir - 22.0f * U, r.y + (r.h - 22.0f * U) * 0.5f, 22.0f * U, C1, 1.0f);
    else IC("aj_chevron-right", dir - 19.0f * U, r.y + (r.h - 19.0f * U) * 0.5f, 19.0f * U, C2, a);
    dir -= 33.0f * U;
    { TxtEstilo e = E(16, 0);
      const char *s = !v->ligado ? i18n("Desligado") : v->estado == LMAE_OK || v->estado == LMAE_NOVO ? qualDe(v) : "";
      float w = fminf(largE(e, s), r.w * 0.32f);
      if (s[0]) { T(e, s, dir - w, r.y + (r.h - altE(e)) * 0.5f, w + 2.0f, C2, a); dir -= w + 14.0f * U; } }
  }
  if (!sobe) { int m0 = medindo; medindo = 1; h2 = linhaEstado(v, 0, 0, dir - tx, alt, a); medindo = m0; }
  ty = r.y + (r.h - h1 - h2 - 2.0f) * 0.5f;
  T(e1, v->nome, tx, ty, dir - tx, C1, a);
  if (sobe) { char s[64]; int m; snprintf(s, sizeof s, i18n("Era o número %d"), lugar(movDe, &m) ? lugar(movDe, &m) : movDe + 1); T(e2, s, tx, ty + h1 + 2.0f, dir - tx, C2, 1.0f); }
  else linhaEstado(v, tx, ty + h1 + 2.0f, dir - tx, alt, a);
}
static void ptAlca(int i, int b);
static void linhaYT(GfxRect r) {
  int c = cel(), id = I_YT, cima = 0;
  float k = 44.0f * U, x = r.x + (c ? 15.0f : 14.0f) * U, dir = r.x + r.w - 43.0f * U, tx = x + k + (c ? 11.0f : 14.0f) * U, a = movendo ? 0.75f : 1.0f;
  TxtEstilo e1 = E(c ? 16.0f : 19.0f, 1), e2 = E(c ? 13.0f : 15.0f, 0), e3 = E(c ? 15.0f : 16.0f, 0);
  float h1 = altE(e1), h2, alt = c ? r.h - h1 - 8.0f * U : 0.0f, ty, w = largE(e3, qualYT()), v = 12.0f * U, livre = dir - tx, lim;
  const char *s = c ? i18n("Sempre por último. Toca o resto") : i18n("Sempre por último. Toca o que os outros não têm");
  char junto[200];
  if (!c && (emFoco(id) || (selItem == id && !movendo))) {
    gfx_cor(r, ra(r, 20), ac[0], ac[1], ac[2], 0.18f); gfx_anel(r, ra(r, 20), 1.5f, ac[0], ac[1], ac[2], 0.55f);
    if (emFoco(id)) anel(r, 20);
  } else sub(r, 20, a);
  lmaddon_ladrilho((GfxRect){ x, r.y + (r.h - k) * 0.5f, k, k }, NULL, a);
  if (c) no(x + 5.0f * U, r.y + (r.h - k) * 0.5f + 5.0f * U, 23.0f * U, NULL, "aj_lock", 2);
  IC("aj_chevron-right", dir + 8.0f * U, r.y + (r.h - 19.0f * U) * 0.5f, 19.0f * U, C2, a);
  if (!c) {
    w = fminf(w, r.w * 0.3f);
    lim = livre - w - v;
    if (largE(e2, s) > lim) s = i18n("Sempre por último. Toca o resto");
  } else {
    // O nome sai inteiro. Sem lugar para tudo, a qualidade sobe para a linha
    // dele; nem assim, vai na linha de baixo.
    float ao = livre - largE(e1, "YouTube Music") - v;
    if (w > ao) { e3 = E(13, 0); w = largE(e3, qualYT()); }
    if (w > ao) { snprintf(junto, sizeof junto, "%s · %s", i18n("Sempre por último"), qualYT()); s = junto; w = -v; }
    else cima = largE(e2, s) > livre - w - v;
    lim = cima ? livre : livre - w - v;
  }
  h2 = medir2(e2, s, lim, alt);
  ty = r.y + (r.h - h1 - h2 - 2.0f) * 0.5f;
  if (w > 0.0f) T(e3, qualYT(), dir - w, cima ? ty + (h1 - altE(e3)) * 0.5f : r.y + (r.h - altE(e3)) * 0.5f, w + 2.0f, C2, a);
  T(e1, "YouTube Music", tx, ty, livre - w - v, C1, a);
  T2(e2, s, tx, ty + h1 + 2.0f, lim, alt, C2, a);
  item(id, r, 0, 0);
}
static void linhaAdd(GfxRect r) {
  TxtEstilo e = E(cel() ? 16.0f : 18.0f, 1);
  float a = movendo ? 0.75f : 1.0f, off = nV >= LMA_MAX;
  int f = emFoco(I_ADD);
  gfx_cor(r, ra(r, 20), 1, 1, 1, f ? 0.12f : 0.03f); gfx_anel(r, ra(r, 20), 1.6f, 1, 1, 1, 0.26f * a);
  if (f) anel(r, 20);
  if (cel()) IC("aj_plus", r.x + 26.0f * U, r.y + (r.h - 22.0f * U) * 0.5f, 22.0f * U, C1, a);
  T(e, i18n("Adicionar um addon de música"), r.x + (cel() ? 70.0f : 72.0f) * U, r.y + (r.h - altE(e)) * 0.5f, r.w - 84.0f * U, off ? COFF : C1, a);
  item(I_ADD, r, 0, 0);
}
static void resumo(char *d, size_t n) {
  int l = 0;
  for (int i = 0; i < nV; i++) l += V[i].ligado;
  if (l == nV) snprintf(d, n, i18n("%d ligados"), l); else snprintf(d, n, i18n("%d ligados · %d desligados"), l, nV - l);
}

// O dedo na alca: arrastar pega o addon; um toque so abre as opcoes.
static void moverComecar(int i, int toque) {
  if (i < 0 || i >= nV || nV < 2) return;
  movendo = 1; movDe = movPara = i; movToque = toque;
  snprintf(movCh, sizeof movCh, "%s", V[i].chave);
  okArmado = 0; focoMudou = 1;
}
static void moverSoltar(int vale) {
  int de = movDe, para = movPara, dedo = movToque;
  if (listaMudou()) vale = 0;                         // o lugar visto era da lista de antes
  movendo = 0; movToque = 0;
  if (!vale && dedo) ponteiro_cancelar_toque();       // o mesmo dedo nao pega outro
  if (vale && de != para) lmaddon_mover(movCh, para);
  atualizarLista();
  { int i = achar(movCh);
    if (i >= 0) { snprintf(selCh, sizeof selCh, "%s", movCh); selItem = I_LINHA + i; focar(I_LINHA + i, 0); } }
}
static void moverPara(void) {                         // o lugar debaixo do dedo
  int p = (int)floorf((movY + rol - listaY0) / listaPasso);
  movPara = p < 0 ? 0 : p >= nV ? nV - 1 : p;
}
static void ptAlca(int i, int b) {
  (void)b;
  if (!ponteiro_arrastando()) { if (!movendo) ptAtiva(I_LINHA + i, 0); return; }
  if (!movendo) moverComecar(i, 1);
  if (!movendo) return;
  movY = ponteiro_y() / laEsc();
  moverPara();
}

static void ptSolta(int a, int b) { (void)a; (void)b; if (movendo) moverSoltar(1); }
static void listaTv(void) {
  float x = x0(), w = larg(), wl = w * 0.5836f, xr = x + 56.0f * U, wr = wl - 56.0f * U, y = 158.0f * U, h = 70.0f * U, g = 11.0f * U, vis, fim;
  const char *dz = i18n("Perguntados de cima para baixo. O primeiro que tiver a música toca.");
  TxtEstilo e = E(17, 0);
  char s[8];
  int num = 0, cabem;
  T(largE(e, dz) > wr ? E(15, 0) : e, dz, xr, y, wr, C2, 1.0f);
  y += 35.0f * U;
  // Adicionar e YouTube Music ficam; o que passa da altura rola entre eles.
  cabem = (int)((LH - 50.0f * U - 14.0f * U - y - (52.0f + 70.0f + 11.0f) * U) / (h + g));
  if (cabem < 1) cabem = 1;
  if (cabem > nV) cabem = nV;
  vis = (float)cabem * (h + g);
  { float mx = (float)(nV - cabem) * (h + g);
    int i = movendo ? movPara : selItem - I_LINHA;    // com as opcoes abertas, a linha delas
    if (i >= 0 && i < nV && (focoMudou || movendo)) {
      float a = (float)i * (h + g);
      if (a < rolLAlvo) rolLAlvo = a;
      if (a + h + g > rolLAlvo + vis) rolLAlvo = a + h + g - vis;
    }
    rolLAlvo = anim_clamp(rolLAlvo, 0.0f, mx);
    rolL = fraco() || fabsf(rolLAlvo - rolL) < 0.6f ? rolLAlvo : rolL + (rolLAlvo - rolL) * 0.28f; }
  fim = y + vis;
  { float cx = x + 20.0f * U, yt = fim + 52.0f * U + g + h * 0.5f;       // a linha da ordem
    gfx_cor((GfxRect){ cx - 1.5f, y + h * 0.5f, 3.0f, fim - y - h * 0.5f }, 0, ac[0], ac[1], ac[2], 0.55f);
    gfx_cor((GfxRect){ cx - 1.5f, fim, 3.0f, yt - fim }, 0, 1, 1, 1, 0.22f); }
  if (nV > cabem) { gfx_recorte(x - 8.0f, y - 8.0f, wl + 24.0f, vis + 4.0f); cy0 = y - 6.0f; cy1 = fim; }
  for (int passo = 0; passo < 2; passo++) {        // o que esta sendo movido por cima
    num = 0;
    for (int p = 0; p < nV; p++) {
      int i = naTela(p), sobe = movendo && i == movDe;
      GfxRect r = { xr, y + (float)p * (h + g) - rolL, wr, h };
      if (V[i].ligado) num++;
      if (sobe != passo) continue;
      if (r.y + r.h > y - 30.0f && r.y < fim + 30.0f) {
        snprintf(s, sizeof s, "%d", num);
        no(x + 20.0f * U, r.y + h * 0.5f, 40.0f * U, V[i].ligado ? s : NULL, NULL, !V[i].ligado ? 3 : (movendo ? sobe : num == 1) ? 0 : 1);
        if (sobe) r.x += 8.0f * U;
        linhaAddon(p, r, num);
      }
    }
  }
  if (!movendo) for (int p = 0; p < nV; p++) item(I_LINHA + p, (GfxRect){ xr, y + (float)p * (h + g) - rolL, wr, h }, 0, 0);
  if (nV > cabem) {
    gfx_sem_recorte();
    { float th = vis - g, k = th * (float)cabem / (float)nV, mx = (float)(nV - cabem) * (h + g);
      gfx_cor((GfxRect){ xr + wr + 12.0f, y, 5.0f, th }, 0.5f, 1, 1, 1, 0.10f);
      gfx_cor((GfxRect){ xr + wr + 12.0f, y + (th - k) * (mx > 0 ? rolL / mx : 0), 5.0f, k }, 0.5f, 1, 1, 1, 0.45f); }
  }
  cy0 = 0.0f; cy1 = LH;
  no(x + 20.0f * U, fim + 26.0f * U, 40.0f * U, NULL, "aj_plus", 3);
  linhaAdd((GfxRect){ xr, fim, wr, 52.0f * U });
  no(x + 20.0f * U, fim + 52.0f * U + g + h * 0.5f, 40.0f * U, NULL, "aj_lock", 2);
  linhaYT((GfxRect){ xr, fim + 52.0f * U + g, wr, h });
  // O painel: o que esta em foco (ou o addon de onde o foco veio).
  { float px = x + wl + 32.0f * U, pw = x + w - px;
    Corpo f = movendo ? corpoMovendo : selItem == I_YT ? corpoYT : selItem == I_ADD ? corpoAntes : corpoOpcoes;
    if (f != corpoOpcoes || selIdx() >= 0) {
      float q = medir(f, pw - 48.0f * U), lim = LH - 163.0f * U - 58.0f * U;
      cartao(f, px, 163.0f * U, pw, q + 40.0f * U > lim ? lim : 0.0f, 24, 20, 30);
    } }
  if (movendo) ponteiro_alvo(0, 0, LW, LH, NULL, ptSolta, 0, 0);   // mouse: o clique solta
}
static void listaCel(float y) {
  float x = x0(), w = larg(), h = 74.0f * U, g = 10.0f * U, alt;
  TxtEstilo e = E(15, 0), eb = E(15, 1), ep = E(14, 0);
  char s1[260], s2[260];
  const char *pe = movendo ? i18n("O YouTube Music fica sempre por último. Não quer arrastar? As setas nas opções fazem o mesmo.")
                 : sincroniza() ? i18n("Toque em um para ver as opções, ou arraste pelos pontos para mover. Esta lista é deste perfil e sincroniza com a LegaSync.")
                 : i18n("Toque em um para ver as opções, ou arraste pelos pontos para mover. Esta lista é deste perfil e fica só neste aparelho.");
  int num = 0;
  if (movendo) {
    int viu = 0, prox = -1;
    for (int i = 0; i < nV; i++) { int k = naTela(i); if (k == movDe) viu = 1; else if (viu && prox < 0 && V[k].ligado) prox = k; }
    snprintf(s1, sizeof s1, i18n("Movendo %s."), V[movDe].nome);
    if (prox >= 0) snprintf(s2, sizeof s2, i18n("Solte para deixar aqui. Ele vai ser perguntado antes de %s."), V[prox].nome);
    else snprintf(s2, sizeof s2, "%s", i18n("Solte para deixar aqui. Ele vai ser perguntado logo antes do YouTube Music."));
  } else {
    resumo(s1, sizeof s1);
    snprintf(s2, sizeof s2, "%s", i18n("Perguntados de cima para baixo. O primeiro que tiver a música toca."));
  }
  // A altura toda antes de desenhar: a rolagem ja sai certa neste quadro.
  medindo = 1;
  alt = 22.0f * U + P(eb, s1, 0, 0, w, C1, 0, 1) + altE(e) * 1.17f * 2.0f + 16.0f * U;   // o texto ocupa duas linhas sempre
  rolMax = fmaxf(0.0f, y + alt + (float)nV * (h + g) + 54.0f * U + g + h + 18.0f * U + P(ep, pe, 0, 0, w - 4.0f * U, C3, 0, 5) + 30.0f * U - LH);
  medindo = 0;
  if (rolaPara >= 0) {                                // "Mostrar na lista", ou o que acabou de entrar
    float a = y + alt + (float)rolaPara * (h + g);
    rol = a + h + 24.0f * U > LH ? a + h * 0.5f - (y + LH) * 0.5f : 0.0f;
    rolaPara = -1;
  }
  rol = anim_clamp(rol, 0.0f, rolMax);
  P(eb, s1, x, y + 22.0f * U - rol, w, C1, 1.0f, 1);
  P(e, s2, x, y + alt - 16.0f * U - altE(e) * 1.17f * 2.0f - rol, w, C2, 1.0f, 2);
  y += alt - rol;
  listaY0 = y + rol; listaPasso = h + g;
  gfx_cor((GfxRect){ x + 36.0f * U, y + h * 0.5f, 3.0f, (float)nV * (h + g) + 54.0f * U + g }, 0, 1, 1, 1, 0.24f);
  for (int passo = 0; passo < 2; passo++) {
    num = 0;
    for (int p = 0; p < nV; p++) {
      int i = naTela(p), sobe = movendo && i == movDe;
      GfxRect r = { x, y + (float)p * (h + g), w, h };
      if (V[i].ligado) num++;
      if (!passo && sobe) { gfx_cor(r, ra(r, 21), 1, 1, 1, 0.03f); gfx_anel(r, ra(r, 21), 2.0f, 1, 1, 1, 0.30f); }
      if (sobe != passo) continue;
      if (r.y + r.h < 0 || r.y > LH) { if (!sobe) continue; }
      if (!sobe) { gfx_cor(r, ra(r, 21), 0.045f, 0.05f, 0.066f, 0.92f); }        // tapa a linha da ordem
      linhaAddon(p, r, num);
      if (!movendo) {
        item(I_LINHA + i, (GfxRect){ r.x, r.y, r.w - 104.0f * U, r.h }, 0, 0);
        alvo((GfxRect){ r.x + r.w - 102.0f * U, r.y + 8.0f * U, 54.0f * U, r.h - 16.0f * U }, NULL, ptAtiva, 400 + i, 0);
      }
      if (alvo((GfxRect){ r.x + r.w - 46.0f * U, r.y + 4.0f, 46.0f * U, r.h - 8.0f }, NULL, ptAlca, i, 0)) ponteiro_alvo_arrastavel();
    }
  }
  y += (float)nV * (h + g);
  { GfxRect r = { x, y, w, 54.0f * U }; gfx_cor(r, ra(r, 21), 0.045f, 0.05f, 0.066f, 0.92f); linhaAdd(r); y += r.h + g; }
  { GfxRect r = { x, y, w, h }; gfx_cor(r, ra(r, 21), 0.045f, 0.05f, 0.066f, 0.92f); linhaYT(r); y += h + 18.0f * U; }
  P(ep, pe, x + 2.0f * U, y, w - 4.0f * U, C3, 1.0f, 5);
}

// --- primeira vez, sem addons ---------------------------------------------------------
static float passo(int n, const char *t, const char *s, float x, float y, float w, int ultimo) {
  float d = (cel() ? 34.0f : 40.0f) * U, tx = x + d + (cel() ? 14.0f : 18.0f) * U, h;
  TxtEstilo e = E(cel() ? 16.0f : 19.0f, 1);
  char q[4];
  int m0 = medindo;
  float ht = medir2(e, t, x + w - tx, 1e4f);
  medindo = 1; h = ht + 3.0f * U + P(E(cel() ? 14.0f : 16.0f, 0), s, 0, 0, x + w - tx, C2, 0, 3); medindo = m0;
  h = fmaxf(h, d);
  if (!medindo && !ultimo) gfx_cor((GfxRect){ x + d * 0.5f - 1.5f, y + d, 3.0f, h - d + vao(16) }, 0, ac[0], ac[1], ac[2], 0.55f);
  snprintf(q, sizeof q, "%d", n);
  no(x + d * 0.5f, y + d * 0.5f, d, q, NULL, 1);
  T2(e, t, tx, y + 1.0f * U, x + w - tx, 1e4f, C1, 1.0f);
  P(E(cel() ? 14.0f : 16.0f, 0), s, tx, y + ht + 3.0f * U, x + w - tx, C2, 1.0f, 3);
  return h + (ultimo ? 0.0f : vao(16));
}
static float corpoVazio(float x, float y, float w) {
  int c = cel();
  y += P(E(c ? 22.0f : 31.0f, 1), i18n("Mais lugares para achar uma música"), x, y, w, C1, 1.0f, 2) + vao(6);
  y += P(E(c ? 14.0f : 17.0f, 0), i18n("O LegacyMusic toca do YouTube Music. Um addon de música dá a ele mais um lugar onde procurar antes, e alguns têm som melhor (sem perdas)."), x, y, w, C2, 1.0f, 5) + vao(c ? 15 : 22);
  y += passo(1, i18n("Você adiciona o link dele"), c ? i18n("Quem mantém o addon dá um link para você.") : i18n("Quem mantém o addon dá um link para você. Digite aqui ou no celular."), x, y, w, 0);
  y += passo(2, i18n("Ele é perguntado primeiro"), i18n("Quando você toca uma música, os seus addons são perguntados na sua ordem."), x, y, w, 0);
  y += passo(3, i18n("O YouTube Music toca o resto"), i18n("Se nenhum tiver a música, ela toca do YouTube Music, como sempre."), x, y, w, 1);
  if (!c) { y += vao(20) + folga; botao(I_ADD, 0, x, y, 0, 52, i18n("Adicionar um addon de música"), "aj_plus", B_CHEIO); y += 52.0f * U; }
  return y;
}
static void vazio(float y0) {
  float x = x0(), w = larg();
  if (!cel()) {
    float wl = w * 0.5934f, h = LH - 163.0f * U - 76.0f * U;
    cartao(corpoVazio, x, 163.0f * U, wl, h, 38, 30, 30);
    cartao(corpoAntes, x + wl + 24.0f * U, 163.0f * U, w - wl - 24.0f * U, h, 30, 26, 30);
    return;
  }
  { float y = y0 + 20.0f * U - rol;
    GfxRect r;
    gfx_recorte(0, y0 + 6.0f * U, LW, LH); cy0 = y0 + 6.0f * U;
    r = cartao(corpoVazio, x, y, w, 0, 18, 18, 25); y += r.h + 13.0f * U;
    r = cartao(corpoAntes, x, y, w, 0, 18, 17, 25); y += r.h;
    gfx_sem_recorte();
    rolMax = fmaxf(0.0f, y + rol + 110.0f * U - LH);
    y = barraBaixo(0);
    botao(I_ADD, 0, x, y, w, 52, i18n("Adicionar um addon de música"), "aj_plus", B_CHEIO); }
}

// --- o link ---------------------------------------------------------------------------
typedef struct { const char *ic, *tit, *b1, *b2; char txt[400]; int neutro; } Erro;
static int erroDe(Erro *e) {
  memset(e, 0, sizeof *e);
  switch (ck.estado) {
    case LMC_FILMES: e->ic = "aj_film"; e->tit = i18n("É um addon de filmes e séries"); e->b1 = i18n("Tentar outro link");
      snprintf(e->txt, sizeof e->txt, "%s", i18n("Ele não tem músicas. Adicione na sua conta Nuvio: o Legacy+ pega de lá.")); return 1;
    case LMC_PRESO: e->ic = "aj_lock"; e->tit = i18n("Só funciona no app dele"); e->b1 = i18n("Tentar outro link");
      snprintf(e->txt, sizeof e->txt, "%s", i18n("Quem o fez o prendeu a um app só, então ele não responde ao Legacy+.")); return 1;
    case LMC_SEM: e->ic = "aj_wifi-off"; e->tit = i18n("Sem resposta"); e->b1 = i18n("Tentar de novo"); e->b2 = i18n("Mudar o link");
      snprintf(e->txt, sizeof e->txt, i18n("%s não respondeu. Confira o link e a sua internet, ou tente mais tarde."), ck.host); return 1;
    case LMC_INSEGURO: e->ic = "aj_lock-open"; e->tit = i18n("O link não é seguro"); e->b1 = i18n("Mudar o link");
      snprintf(e->txt, sizeof e->txt, "%s", i18n("Links que começam com http:// só funcionam para endereços da sua casa, como 192.168.1.20.")); return 1;
    case LMC_NAOE: e->ic = "aj_unlink"; e->tit = i18n("Isso não é um link de addon"); e->b1 = i18n("Mudar o link");
      snprintf(e->txt, sizeof e->txt, "%s", i18n("Não há addon nesse endereço. Procure o link que termina em manifest.json.")); return 1;
    case LMC_JATEM: e->ic = "aj_circle-check"; e->neutro = 1; e->tit = i18n("Você já tem este"); e->b1 = i18n("Usar o link novo"); e->b2 = i18n("Mostrar na lista");
      snprintf(e->txt, sizeof e->txt, i18n("%s é o número %d da sua lista, com outro link."), ck.nome, ck.ja + 1); return 1;
    case LMC_JATEM_IGUAL: e->ic = "aj_circle-check"; e->neutro = 1; e->tit = i18n("Você já tem este"); e->b1 = i18n("Mostrar na lista");
      snprintf(e->txt, sizeof e->txt, i18n("%s é o número %d da sua lista, com este mesmo link."), ck.nome, ck.ja + 1); return 1;
    case LMC_CHEIO: e->ic = "aj_list-ordered"; e->neutro = 1; e->tit = i18n("A sua lista está cheia"); e->b1 = i18n("Voltar para a lista");
      snprintf(e->txt, sizeof e->txt, i18n("Cabem %d addons. Remova um para pôr outro no lugar."), LMA_MAX); return 1;
    default: return 0;
  }
}
static float campo(float x, float y, float w) {
  int c = cel(), limpar = c && linkTxt[0] && ck.estado != LMC_RODANDO;
  float h = (c ? 74.0f : 66.0f) * U, iw;
  GfxRect r = { x, y, w, h };
  if (medindo) return h;
  gfx_cor(r, ra(r, c ? 18 : 20), 0.027f, 0.031f, 0.043f, 0.55f);
  if (c) gfx_anel(r, ra(r, 18), 3.0f, ac[0], ac[1], ac[2], 0.55f); else gfx_anel(r, ra(r, 20), 1.5f, 1, 1, 1, 0.26f);
  if (emFoco(L_CAMPO)) anel(r, 20);
  if (!c) {
    TxtEstilo e = E(19, 0);
    IC("aj_link", x + 18.0f * U, y + (h - 22.0f * U) * 0.5f, 22.0f * U, cAc, 1.0f);
    T(e, linkTxt[0] ? linkTxt : "https://…/manifest.json", x + 52.0f * U, y + (h - altE(e)) * 0.5f, w - 70.0f * U, linkTxt[0] ? C1 : COFF, 1.0f);
  } else {
    TxtEstilo e = E(16, 0);
    iw = w - (limpar ? 65.0f : 30.0f) * U;
    // Duas linhas, quebrando em qualquer letra: o link nao tem espacos.
    if (!linkTxt[0]) T(e, "https://…/manifest.json", x + 15.0f * U, y + 13.0f * U, iw, COFF, 1.0f);
    else {
      char l1[200];
      size_t n = 0, t = strlen(linkTxt);
      while (n < t && n < sizeof l1 - 1) { l1[n] = linkTxt[n]; l1[n + 1] = 0; if (largE(e, l1) > iw) { l1[n] = 0; break; } n++; }
      T(e, l1, x + 15.0f * U, y + 13.0f * U, iw + 4.0f, C1, 1.0f);
      if (n < t) T(e, linkTxt + n, x + 15.0f * U, y + 13.0f * U + 24.0f * U, iw, C1, 1.0f);
    }
  }
  item(L_CAMPO, r, 0, ck.estado == LMC_RODANDO);
  if (limpar) { IC("aj_x", x + w - 35.0f * U, y + (h - 20.0f * U) * 0.5f, 20.0f * U, C2, 1.0f); item(L_LIMPAR, (GfxRect){ x + w - 47.0f * U, y + 13.0f * U, 44.0f * U, 48.0f * U }, 0, 0); }
  return h;
}
static float corpoLink(float x, float y, float w) {
  int c = cel();
  Erro er;
  char s[300];
  y += P(E(c ? 20.0f : 28.0f, 1), i18n("Link do addon"), x, y, w, C1, 1.0f, 1) + vao(c ? 11 : 14);
  y += campo(x, y, w);
  if (ck.estado == LMC_RODANDO) {
    TxtEstilo e1 = E(c ? 16.0f : 19.0f, 1), e2 = E(c ? 14.0f : 16.0f, 0);
    float h, k = (c ? 22.0f : 26.0f) * U, tx = x + (c ? 15.0f : 20.0f) * U + k + 14.0f * U;
    int m0 = medindo;
    snprintf(s, sizeof s, i18n("Perguntando a %s o que ele sabe fazer. Até 10 segundos."), ck.host);
    y += vao(c ? 14 : 22);
    medindo = 1; h = altE(e1) + 4.0f * U + P(e2, s, 0, 0, x + w - tx - 16.0f * U, C2, 0, 4); medindo = m0;
    sub((GfxRect){ x, y, w, h + 34.0f * U }, 20, 1.0f);
    giro(x + (c ? 15.0f : 20.0f) * U, y + 17.0f * U + (c ? 0.0f : (h - k) * 0.5f), k, cAc, 1.0f);
    T(e1, i18n("Verificando…"), tx, y + 17.0f * U, x + w - tx - 16.0f * U, C1, 1.0f);
    P(e2, s, tx, y + 17.0f * U + altE(e1) + 4.0f * U, x + w - tx - 16.0f * U, C2, 1.0f, 4);
    y += h + 34.0f * U;
    if (!c) { y += vao(18); botao(L_PARAR, 0, x, y, 0, 52, i18n("Parar de verificar"), NULL, B_VIDRO); y += 52.0f * U; }
  } else if (erroDe(&er)) {
    TxtEstilo e1 = E(c ? 16.0f : 20.0f, 1), e2 = E(c ? 14.0f : 17.0f, 0);
    float k = (c ? 40.0f : 46.0f) * U, tx = x + k + 14.0f * U, h1, w1;
    Cor ci = er.neutro ? C1 : CAV;
    y += vao(c ? 16 : 24);
    if (!medindo) { GfxRect r = { x, y, k, k }; gfx_cor(r, 0.33f, ci.r / 255.0f, ci.g / 255.0f, ci.b / 255.0f, 0.15f); gfx_anel(r, 0.33f, 1.5f, ci.r / 255.0f, ci.g / 255.0f, ci.b / 255.0f, 0.32f); IC(er.ic, x + k * 0.25f, y + k * 0.25f, k * 0.5f, ci, 1.0f); }
    h1 = P(e1, er.tit, tx, y + 2.0f * U, x + w - tx, C1, 1.0f, 2);
    h1 += 5.0f * U + P(e2, er.txt, tx, y + 7.0f * U + h1, x + w - tx, C2, 1.0f, 6);
    y += fmaxf(k, h1) + vao(20);
    w1 = botaoW(er.b1, NULL, 46);
    botao(L_E1, 0, x, y, fminf(w1, w), 46, er.b1, NULL, B_VIDRO);
    if (er.b2) {
      float w2 = botaoW(er.b2, NULL, 46), xx = x + w1 + 12.0f * U;
      if (xx + w2 > x + w) { xx = x; y += 56.0f * U; }
      botao(L_E2, 0, xx, y, fminf(w2, w), 46, er.b2, NULL, B_VIDRO);
    }
    y += 46.0f * U;
    return y;
  } else {
    y += vao(13);
    y += P(E(c ? 14.0f : 16.0f, 0), i18n("O link que deram para você. Costuma terminar em manifest.json."), x, y, w, C2, 1.0f, 3) + vao(c ? 14 : 20);
    if (c) { botao(L_COLAR, 0, x, y, w, 52, i18n("Colar"), "aj_clipboard-list", B_VIDRO); return y + 52.0f * U; }
    { float wb = botao(L_CHECAR, 0, x, y, 0, 52, i18n("Verificar o link"), "aj_search", linkTxt[0] ? B_CHEIO : B_OFF);
      botao(L_CANCELAR, 0, x + wb + 14.0f * U, y, 0, 52, i18n("Cancelar"), NULL, B_VIDRO);
      y += 52.0f * U; }
  }
  if (c) return y;
  y += folga + vao(18);
  if (!medindo) gfx_cor((GfxRect){ x, y, w, 1.5f }, 0, 1, 1, 1, 0.14f);
  y += vao(18);
  y += cuidado("aj_search", i18n("Verificar lê o que o addon sabe fazer e tenta uma busca. Nada é adicionado ainda."), x, y, w);
  if (ck.estado != LMC_RODANDO) y += vao(13) + cuidado("aj_lock", i18n("Guarde este link só para você: ele pode ter uma chave pessoal. Com a LegaSync ligada, uma cópia fica na sua conta Nuvio ou no Google Drive para os seus outros aparelhos com Legacy+."), x, y + vao(13), w);
  return y;
}
static float corpoSaber(float x, float y, float w) {     // telefone: "Bom saber"
  y += cuidado("aj_search", i18n("Verificar lê o que o addon sabe fazer e tenta uma busca. Nada é adicionado ainda."), x, y, w);
  if (ck.estado == LMC_RODANDO) return y;
  y += 13.0f * U; y += cuidado("aj_lock", i18n("Guarde este link só para você: ele pode ter uma chave pessoal."), x, y, w);
  y += 13.0f * U; y += cuidado("aj_monitor-play", i18n("Com a LegaSync ligada, uma cópia fica na sua conta Nuvio ou no Google Drive e chega à sua TV, no mesmo perfil."), x, y, w);
  return y;
}
static float corpoFone(float x, float y, float w) {
  int est = celular_estado(), pin = celular_modo_pin(), roda = ck.estado == LMC_RODANDO, ok = celb_embutido(CELB_ADDON) && est == CEL_ESPERANDO && celular_url()[0];
  float k = 42.0f * U, a = roda ? 0.62f : 1.0f, q = 204.0f * U, xd = x + w;
  TxtEstilo e = E(22, 1), eo = E(14, 1);
  if (!medindo) { GfxRect r = { x, y, k, k }; gfx_cor(r, 0.33f, ac[0], ac[1], ac[2], 0.20f); gfx_anel(r, 0.33f, 1.5f, ac[0], ac[1], ac[2], 0.40f); IC("aj_smartphone", x + 10.0f * U, y + 10.0f * U, 22.0f * U, cAc, 1.0f); }
  if (roda) {
    if (linkDoCel) {
      TxtEstilo e3 = E(15, 1);
      const char *s = i18n("Link recebido");
      float wr = largE(e3, s) + 54.0f * U;
      GfxRect r = { xd - wr, y + 1.0f * U, wr, 40.0f * U };
      if (!medindo) { gfx_cor(r, 0.5f, ac[0], ac[1], ac[2], 0.20f); gfx_anel(r, 0.5f, 1.5f, ac[0], ac[1], ac[2], 0.55f); }
      IC("aj_circle-check", r.x + 12.0f * U, r.y + 11.0f * U, 18.0f * U, cAc, 1.0f);
      T(e3, s, r.x + 38.0f * U, r.y + (r.h - altE(e3)) * 0.5f, wr, C1, 1.0f);
      xd = r.x;
    }
  } else {
    const char *s = pin ? i18n("Novo PIN") : i18n("Novo código");
    float wb = botaoW(s, NULL, 40);
    botao(L_PIN, 1, xd - wb, y + 1.0f * U, wb, 40, s, NULL, B_VIDRO);
    xd -= wb;
  }
  if (largE(e, i18n("Digitar pelo celular")) > xd - x - k - 25.0f * U) e = E(18, 1);
  T(e, i18n("Digitar pelo celular"), x + k + 13.0f * U, y + (k - altE(e)) * 0.5f, xd - x - k - 25.0f * U, C1, 1.0f);
  y += k + vao(22) + folga * 0.5f;
  if (roda) {
    y += P(E(16, 0), linkDoCel ? i18n("O celular mandou o link e este código já fechou. Link errado? Pare de verificar, e um código novo se abre para o próximo.")
                               : i18n("O código do celular está fechado enquanto o link é verificado. Pare de verificar para abrir outro."), x, y, w, C2, 1.0f, 6);
    return y;
  }
  if (!ok) {
    y += P(E(17, 0), est == CEL_FALHOU ? i18n("Bloqueado: PINs errados demais. Peça um código novo ali em cima.")
                   : est == CEL_EXPIROU ? i18n("O endereço expirou. Peça um código novo ali em cima.")
                   : i18n("Sem rede local. Conecte a TV ao Wi-Fi e peça um código novo ali em cima."), x, y, w, C2, 1.0f, 5);
    return y;
  }
  if (!medindo) {
    GfxRect r = { x, y, q, q };
    if (!fraco()) gfx_rect((GfxRect){ r.x - 20.0f, r.y - 4.0f, r.w + 40.0f, r.h + 36.0f }, 0, GFX_SOMBRA, 1.0f, 0, 0, 0.5f, ac[0], ac[1], ac[2], 0.40f);
    gfx_cor(r, ra(r, 24), 1, 1, 1, 1.0f);
    celb_desenhar_qr_em(CELB_ADDON, (GfxRect){ x + 18.0f * U, y + 18.0f * U, 168.0f * U, 168.0f * U }, 1.0f);
  }
  { float cx = x + q + 26.0f * U, cw = x + w - cx, yy = y + 8.0f * U;
    if (pin) {
      const char *nome = celular_endereco_nome(), *p = celular_pin();
      char s[120];
      yy += T2(eo, i18n("ABRA NO CELULAR"), cx, yy, cw, 1e4f, cAcT, a) + 5.0f * U;
      T(E(largE(E(22, 1), celular_endereco()) > cw ? 18.0f : 22.0f, 1), celular_endereco(), cx, yy, cw, C1, a); yy += altE(E(22, 1)) + 5.0f * U;
      if (nome[0]) { snprintf(s, sizeof s, i18n("ou %s"), nome); T(E(15, 0), s, cx, yy, cw, C3, a); yy += altE(E(15, 0)); }
      yy += 18.0f * U;
      yy += T2(eo, i18n("DEPOIS DIGITE ESTE PIN"), cx, yy, cw, 1e4f, cAcT, a) + 9.0f * U;
      for (int i = 0; i < 4 && p[i] && !medindo; i++) {
        float pw = fminf(48.0f * U, (cw - 24.0f * U) / 4.0f);
        GfxRect r = { cx + (float)i * (pw + 8.0f * U), yy, pw, 60.0f * U };
        char d[2] = { p[i], 0 };
        gfx_cor(r, 0.28f, 1, 1, 1, 0.10f); gfx_anel(r, 0.28f, 1.4f, 1, 1, 1, 0.18f);
        gfx_cor((GfxRect){ r.x + 9.0f, r.y + r.h - 5.0f, r.w - 18.0f, 4.0f }, 0.5f, ac[0], ac[1], ac[2], 1.0f);
        TC(E(31, 1), d, r.x + r.w * 0.5f, r.y + r.h * 0.5f, r.w, C1, a);
      }
    } else {
      const char *u = celular_url();
      yy += T2(eo, i18n("OU DIGITE ESTE ENDEREÇO"), cx, yy, cw, 1e4f, cAcT, a) + 6.0f * U;
      P(E(17, 0), u + (strncmp(u, "http://", 7) ? 0 : 7), cx, yy, cw, C1, a, 4);
    } }
  y += q + vao(18) + folga * 0.25f;
  y += P(E(16, 0), i18n("No mesmo Wi-Fi da TV. Copie o link no celular, aponte a câmera para o código e cole: ele cai no campo ao lado."), x, y, w, C2, 1.0f, 4);
#ifdef NV_ANDROID
  if (ajustes_cel_pareados()) {
    TxtEstilo e1 = E(15, 1), e2 = E(15, 0);
    const char *s = i18n("Abra o Nuvio Legacy+ nele e toque no teclado.");
    float iw = w - 78.0f * U, h;
    int m0 = medindo;
    medindo = 1; h = altE(e1) + 2.0f * U + P(e2, s, 0, 0, iw, C2, 0, 3); medindo = m0;
    y += vao(16) + folga * 0.25f;
    sub((GfxRect){ x, y, w, h + 28.0f * U }, 20, 1.0f);
    IC("aj_keyboard", x + 18.0f * U, y + (h + 1.0f * U) * 0.5f, 27.0f * U, cAc, 1.0f);
    T(e1, i18n("Celular já pareado?"), x + 60.0f * U, y + 14.0f * U, iw, C1, 1.0f);
    P(e2, s, x + 60.0f * U, y + 16.0f * U + altE(e1), iw, C2, 1.0f, 3);
    y += h + 28.0f * U;
  }
#endif
  return y;
}

// --- achado: pronto para adicionar -------------------------------------------------------
static float visto(const char *ic, const char *s, float x, float y, float w) {
  float d = (cel() ? 24.0f : 28.0f) * U;
  TxtEstilo e = E(cel() ? 15.0f : 18.0f, 0);
  if (!medindo) gfx_cor((GfxRect){ x, y, d, d }, 0.5f, ac[0], ac[1], ac[2], 0.20f);
  IC(ic, x + d * 0.2f, y + d * 0.2f, d * 0.6f, cAc, 1.0f);
  T(e, s, x + d + 12.0f * U, y + (d - altE(e)) * 0.5f, w - d - 12.0f * U, C1, 1.0f);
  return d;
}
static float corpoAchado(float x, float y, float w) {
  int c = cel();
  float k = (c ? 58.0f : 80.0f) * U, tx = x + k + (c ? 15.0f : 20.0f) * U, h, ty;
  TxtEstilo e0 = E(c ? 12.0f : 14.0f, 1), e1 = E(c ? 23.0f : 32.0f, 1), e2 = E(c ? 13.0f : 16.0f, 0), eq = E(c ? 16.0f : 18.0f, 1), eq2 = E(c ? 13.0f : 15.0f, 0);
  char s[300];
  if (!medindo) lmaddon_ladrilho((GfxRect){ x, y, k, k }, ck.nome, 1.0f);
  ty = y + (k - altE(e0) - altE(e1) - altE(e2)) * 0.5f;
  T(e0, i18n("ACHEI"), tx, ty, x + w - tx, cAcT, 1.0f);
  T(e1, ck.nome, tx, ty + altE(e0), x + w - tx, C1, 1.0f);
  versaoHost(ck.versao, ck.host, 0, s, sizeof s);
  T(e2, s, tx, ty + altE(e0) + altE(e1), x + w - tx, C3, 1.0f);
  y += k + vao(c ? 14 : 24);
  snprintf(s, sizeof s, i18n("Respondeu em %.1f s"), fmaxf(0.1f, (float)ck.ms / 1000.0f)); plrui_decimal(s);
  y += visto("aj_check", s, x, y, w) + vao(10);
  y += visto("aj_check", i18n("A busca de teste funcionou"), x, y, w);
  if (ck.casa) y += vao(10) + visto("aj_house", i18n("Só funciona em casa"), x, y + vao(10), w);
  y += vao(c ? 14 : 20);
  h = (c ? 62.0f : 70.0f) * U;
  { GfxRect r = { x, y, w, h };
    float yy = y + (h - altE(eq) - altE(eq2) - 2.0f) * 0.5f;
    if (ck.nQual > 0) snprintf(s, sizeof s, i18n("%s. Dá para mudar depois."), ck.qualRotulo); else snprintf(s, sizeof s, "%s", i18n("Escolhida pelo addon"));
    if (ck.nQual > 0 && largE(eq2, s) > w - 56.0f * U) snprintf(s, sizeof s, "%s", ck.qualRotulo);   // celular estreito: a seta ja diz que muda
    sub(r, c ? 18 : 20, 1.0f);
    T(eq, i18n("Qualidade"), x + 16.0f * U, yy, w - 56.0f * U, C1, 1.0f);
    T(eq2, s, x + 16.0f * U, yy + altE(eq) + 2.0f, w - 56.0f * U, C2, 1.0f);
    if (ck.nQual > 0) {
      IC("aj_chevron-right", x + w - 34.0f * U, y + (h - 19.0f * U) * 0.5f, 19.0f * U, C2, 1.0f);
      if (!medindo && emFoco(F_QUAL)) anel(r, 20);
      item(F_QUAL, r, 0, 0);
    } }
  y += h;
  if (c) return y;
  y += folga + vao(18);
  IC("aj_circle-alert", x, y + 1.0f * U, 20.0f * U, CAV, 1.0f);
  y += P(E(16, 0), i18n("Ele vai ver as músicas que você busca e toca, e o seu endereço IP. Só adicione se confia em quem o mantém."), x + 33.0f * U, y, w - 33.0f * U, C2, 1.0f, 4) + vao(18);
  { float wb = botao(F_ADD, 0, x, y, 0, 52, trocaDe >= 0 ? i18n("Usar o link novo") : i18n("Adicionar este"), trocaDe >= 0 ? "aj_check" : "aj_plus", B_CHEIO);
    botao(F_NAO, 0, x + wb + 14.0f * U, y, 0, 52, trocaDe >= 0 ? i18n("Cancelar") : i18n("Não adicionar"), NULL, B_VIDRO); }
  return y + 52.0f * U;
}
static float ondeLinha(float x, float y, float w, int num, const char *nome, int novo, int yt) {
  int c = cel();
  float d = (c ? 34.0f : 40.0f) * U, h = (c ? 52.0f : 70.0f) * U, k = (c ? 34.0f : 42.0f) * U, tx, dir;
  TxtEstilo e = E(c ? 16.0f : 18.0f, 1), e2 = E(c ? 13.0f : 15.0f, 0), e3 = E(c ? 12.0f : 14.0f, 1);
  GfxRect r = { x + d + (c ? 12.0f : 14.0f) * U, y, w - d - (c ? 12.0f : 14.0f) * U, h };
  char s[8];
  snprintf(s, sizeof s, "%d", num);
  no(x + d * 0.5f, y + h * 0.5f, d, s, yt ? "aj_lock" : NULL, yt ? 2 : novo ? 0 : 1);
  if (medindo) return h;
  if (novo) { gfx_cor(r, ra(r, 20), ac[0], ac[1], ac[2], 0.20f); gfx_anel(r, ra(r, 20), 1.5f, ac[0], ac[1], ac[2], 0.55f); } else sub(r, 20, 1.0f);
  lmaddon_ladrilho((GfxRect){ r.x + 12.0f * U, y + (h - k) * 0.5f, k, k }, yt ? NULL : nome, 1.0f);
  tx = r.x + k + 24.0f * U; dir = r.x + r.w - 16.0f * U;
  if (novo && trocaDe < 0) { float wn = largE(e3, i18n("NOVO")); T(e3, i18n("NOVO"), dir - wn, y + (h - altE(e3)) * 0.5f, wn + 2.0f, cAcT, 1.0f); dir -= wn + 10.0f * U; }
  if (yt) { float yy = y + (h - altE(e) - altE(e2)) * 0.5f; T(e, "YouTube Music", tx, yy, dir - tx, C1, 1.0f); T(e2, i18n("Sempre por último"), tx, yy + altE(e), dir - tx, C3, 1.0f); }
  else T(e, nome, tx, y + (h - altE(e)) * 0.5f, dir - tx, C1, 1.0f);
  return h;
}
static float corpoOnde(float x, float y, float w) {
  int c = cel(), m, ult = -1, n;
  float g = (c ? 9.0f : 14.0f) * U, d = (c ? 34.0f : 40.0f) * U, y1;
  const char *t;
  for (int i = 0; i < nV; i++) if (V[i].ligado && i != trocaDe) ult = i;
  n = lugar(-1, &m); n = m;
  t = trocaDe >= 0 ? i18n("Ele fica no mesmo lugar da ordem. Só o link muda.")
    : n ? i18n("Ele entra depois dos seus outros addons, logo antes do YouTube Music.")
        : i18n("É o seu primeiro addon, então o LegacyMusic pergunta a ele antes do YouTube Music.");
  y += P(E(c ? 17.0f : 22.0f, 1), i18n("Onde ele entra"), x, y, w, C1, 1.0f, 1) + 4.0f * U;
  y += P(E(c ? 14.0f : 16.0f, 0), t, x, y, w, C2, 1.0f, 4) + vao(c ? 13 : 20);
  y1 = y;
  if (!medindo) gfx_cor((GfxRect){ x + d * 0.5f - 1.5f, y1 + d * 0.7f, 3.0f, ((c ? 52.0f : 70.0f) + (c ? 40.0f : 56.0f)) * U + g * 2.0f }, 0, ac[0], ac[1], ac[2], 0.45f);
  if (trocaDe >= 0 && trocaDe < nV) {
    int l = lugar(trocaDe, &m);
    y += ondeLinha(x, y, w, l ? l : trocaDe + 1, V[trocaDe].nome, 1, 0) + g;
  } else if (n) {
    y += ondeLinha(x, y, w, n, V[ult].nome, 0, 0) + g;
    y += ondeLinha(x, y, w, n + 1, ck.nome, 1, 0) + g;
  } else {
    float h = (c ? 44.0f : 58.0f) * U;
    TxtEstilo e = E(c ? 14.0f : 16.0f, 0);
    y += ondeLinha(x, y, w, 1, ck.nome, 1, 0) + g;
    no(x + d * 0.5f, y + h * 0.5f, d, NULL, NULL, 3);
    if (!medindo) { GfxRect r = { x + d + 12.0f * U, y, w - d - 12.0f * U, h }; gfx_anel(r, ra(r, 20), 1.5f, 1, 1, 1, 0.22f); }
    { const char *px = i18n("Os próximos que você adicionar ficam aqui");
      T2(e, px, x + d + 28.0f * U, y + (h - medir2(e, px, w - d - 44.0f * U, h)) * 0.5f, w - d - 44.0f * U, h, C2, 1.0f); }
    y += h + g;
  }
  y += ondeLinha(x, y, w, 0, NULL, 0, 1);
  if (c) return y;
  y += folga + vao(18);
  return y + P(E(15, 0), i18n("Dá para mudar a ordem quando quiser: segure OK em um addon e mova para cima ou para baixo."), x, y, w, C3, 1.0f, 4);
}

static void telaLink(float y0) {
  float x = x0(), w = larg(), h = LH - 163.0f * U - 76.0f * U;
  int achou = ck.estado == LMC_OK, erro = !achou && ck.estado != LMC_NADA && ck.estado != LMC_RODANDO;
  if (!cel()) {
    if (achou) {
      float wl = w * 0.5852f;
      cartao(corpoAchado, x, 163.0f * U, wl, h, 36, 30, 30);
      cartao(corpoOnde, x + wl + 24.0f * U, 163.0f * U, w - wl - 24.0f * U, h, 32, 30, 30);
      { const char *k[] = { "OK", i18n("Escolher"), i18n("Voltar"), i18n("Mudar o link"), NULL }; dicas(k); }
    } else {
      int fone = celb_disponivel();
      float wl = fone ? w * 0.5328f : fminf(w, 760.0f * U);
      cartao(corpoLink, x, 163.0f * U, wl, h, 34, 30, 30);
      if (fone) cartao(corpoFone, x + wl + 24.0f * U, 163.0f * U, w - wl - 24.0f * U, h, 30, 26, 30);
      if (ck.estado == LMC_RODANDO) { const char *k[] = { "OK", i18n("Parar de verificar"), i18n("Voltar"), i18n("Mudar o link"), NULL }; dicas(k); }
      else if (erro) { const char *k[] = { "OK", i18n("Escolher"), i18n("Voltar"), i18n("Mudar o link"), NULL }; dicas(k); }
      else { const char *k[] = { "OK", foco == L_CAMPO ? i18n("Digitar com o controle") : i18n("Escolher"), i18n("Voltar"), i18n("Addons de música"), NULL }; dicas(k); }
    }
    return;
  }
  { float y, extra = 0.0f, tudo, yb;
    const char *av = i18n("Ele vai ver as músicas que você busca e toca, e o seu endereço IP. Só adicione se confia em quem o mantém.");
    TxtEstilo e = E(14, 0);
    GfxRect r;
    if (achou) {
      medindo = 1; extra = P(e, av, 0, 0, w - 28.0f * U, C2, 0, 5) + 13.0f * U; medindo = 0;
      tudo = altCartao(corpoAchado, w, 18, 17) + 12.0f * U + altCartao(corpoOnde, w, 18, 17);
    } else tudo = altCartao(corpoLink, w, 18, 20) + 14.0f * U + (erro ? 0.0f : altCartao(corpoSaber, w, 18, 18));
    rolMax = fmaxf(0.0f, y0 + 130.0f * U + tudo + extra - LH);
    if (rolFim) rol = rolMax;                         // o erro e os botoes dele ficam no fim do cartao
    rolFim = 0;
    rol = anim_clamp(rol, 0.0f, rolMax);
    y = y0 + 20.0f * U - rol;
    gfx_recorte(0, y0 + 6.0f * U, LW, LH); cy0 = y0 + 6.0f * U;
    if (achou) {
      r = cartao(corpoAchado, x, y, w, 0, 18, 17, 25); y += r.h + 12.0f * U;
      cartao(corpoOnde, x, y, w, 0, 18, 17, 25);
    } else {
      r = cartao(corpoLink, x, y, w, 0, 18, 20, 25); y += r.h + 14.0f * U;
      if (!erro) cartao(corpoSaber, x, y, w, 0, 18, 18, 25);
    }
    gfx_sem_recorte();
    yb = barraBaixo(extra);
    if (achou) {
      const char *n = trocaDe >= 0 ? i18n("Cancelar") : i18n("Não adicionar");
      float wn = fminf(botaoW(n, NULL, 52), w * 0.45f);
      IC("aj_circle-alert", x, yb + 1.0f * U, 18.0f * U, CAV, 1.0f);
      P(e, av, x + 28.0f * U, yb, w - 28.0f * U, C2, 1.0f, 5);
      yb += extra;
      botao(F_NAO, 0, x, yb, wn, 52, n, NULL, B_VIDRO);
      botao(F_ADD, 0, x + wn + 10.0f * U, yb, w - wn - 10.0f * U, 52, trocaDe >= 0 ? i18n("Usar o link novo") : i18n("Adicionar este"), trocaDe >= 0 ? "aj_check" : "aj_plus", B_CHEIO);
    } else if (ck.estado == LMC_RODANDO) botao(L_PARAR, 0, x, yb, w, 52, i18n("Parar de verificar"), NULL, B_VIDRO);
    else if (erro) botao(L_CANCELAR, 0, x, yb, w, 52, i18n("Cancelar"), NULL, B_VIDRO);
    else {
      float wn = fminf(botaoW(i18n("Cancelar"), NULL, 52), w * 0.45f);
      botao(L_CANCELAR, 0, x, yb, wn, 52, i18n("Cancelar"), NULL, B_VIDRO);
      botao(L_CHECAR, 0, x + wn + 10.0f * U, yb, w - wn - 10.0f * U, 52, i18n("Verificar o link"), "aj_search", linkTxt[0] ? B_CHEIO : B_OFF);
    } }
}

// --- folhas e perguntas ---------------------------------------------------------------
static float corpoEscolha(float x, float y, float w) {
  float h = 54.0f * U;
  TxtEstilo e = E(17, 1);
  y += P(E(cel() ? 21.0f : 25.0f, 1), esc.tit, x, y, w, C1, 1.0f, 2) + 14.0f * U;
  for (int i = 0; i < esc.n; i++, y += h) {
    GfxRect r = { x - 10.0f * U, y + 2.0f, w + 20.0f * U, h - 4.0f };
    int s = i == esc.sel;
    if (medindo) continue;
    if (s) gfx_cor(r, ra(r, 14), ac[0], ac[1], ac[2], 0.20f);
    if (emFoco(E_OPC + i)) { gfx_cor(r, ra(r, 14), 1, 1, 1, 0.10f); gfx_anel(r, ra(r, 14), 3.5f, 1, 1, 1, 0.96f); }
    T(e, esc.op[i], x + 4.0f * U, y + (h - altE(e)) * 0.5f, w - 44.0f * U, C1, 1.0f);
    if (s) IC("aj_check", x + w - 26.0f * U, y + (h - 22.0f * U) * 0.5f, 22.0f * U, cAc, 1.0f);
    item(E_OPC + i, r, 0, 0);
  }
  return y;
}
static float corpoRemover(float x, float y, float w) {
  int i = selIdx(), c = cel();
  float k = (c ? 56.0f : 66.0f) * U, h, tx = x + k + (c ? 15.0f : 18.0f) * U;
  TxtEstilo e = E(c ? 23.0f : 31.0f, 1);
  char s[160];
  int m0 = medindo;
  if (i < 0) return y;
  snprintf(s, sizeof s, i18n("Remover %s?"), V[i].nome);
  medindo = 1; h = P(e, s, 0, 0, x + w - tx, C1, 0, 2); medindo = m0;
  if (!medindo) lmaddon_ladrilho((GfxRect){ x, y, k, k }, V[i].nome, 1.0f);
  P(e, s, tx, y + fmaxf(0.0f, (k - h) * 0.5f), x + w - tx, C1, 1.0f, 2);
  y += fmaxf(k, h) + 19.0f * U;
  y += P(E(c ? 16.0f : 18.0f, 0), i18n("O link dele é apagado aqui e nos seus outros aparelhos com Legacy+. Para adicionar de novo você precisa do link."), x, y, w, C1, 1.0f, 5) + 11.0f * U;
  y += P(E(c ? 15.0f : 17.0f, 0), i18n("Na dúvida, desligue em vez de remover: ele fica na lista e não é perguntado."), x, y, w, C2, 1.0f, 4) + 25.0f * U;
  if (c) {
    float wb = (w - 10.0f * U) * 0.5f;
    botao(R_FICA, 0, x, y, wb, 52, i18n("Manter"), NULL, B_VIDRO);
    botao(R_REMOVE, 0, x + wb + 10.0f * U, y, wb, 52, i18n("Remover"), "aj_trash", B_RUIM);
  } else {
    float wb = botao(R_FICA, 0, x, y, 0, 52, i18n("Manter"), NULL, B_VIDRO);
    botao(R_REMOVE, 0, x + wb + 14.0f * U, y, 0, 52, i18n("Remover"), "aj_trash", B_RUIM);
  }
  return y + 52.0f * U;
}
static void fecharFolha(int a, int b) {
  (void)a; (void)b;
  if (modal) { modal = M_NADA; rolM = 0.0f; focar(focoVolta, zonaVolta); }
  else { folha = 0; rolF = 0.0f; selItem = I_LINHA + (selIdx() < 0 ? 0 : selIdx()); }
}
static int rolar(const PonteiroRolagem *e);
// Um corpo por cima de tudo: no centro (TV) ou como folha de baixo (telefone).
static void porCima(Corpo f, float largPx) {
  int c = cel();
  float pad = c ? 20.0f * U : 36.0f * U, w = c ? fminf(LW, 640.0f * U) : fminf(largPx * U, LW - 80.0f * U), h, lim, x = (LW - w) * 0.5f, y;
  float *rl = f == corpoOpcoes ? &rolF : &rolM, *mx = f == corpoOpcoes ? &rolFMax : &rolMMax;   // a pergunta rola sem mexer na folha de tras
  GfxRect r;
  camada();
  ponteiro_rolagem(rolar);                            // camada() tira a de antes
  ponteiro_alvo(0, 0, LW, LH, NULL, fecharFolha, 0, 0);
  gfx_cor((GfxRect){ 0, 0, LW, LH }, 0, 0.018f, 0.022f, 0.034f, c ? 0.62f : 0.74f);
  menor = 0;
  h = medir(f, w - 2.0f * pad) + (c ? 31.0f + 26.0f : 70.0f) * U;
  lim = LH - (c ? 30.0f : 60.0f) * U;
  *mx = fmaxf(0.0f, h - lim);
  if (h > lim) h = lim;
  y = c ? LH - h : (LH - h) * 0.5f;
  r = (GfxRect){ x, y, w, c ? h + 60.0f : h };
  ponteiro_alvo(r.x, r.y, r.w, r.h, NULL, NULL, 0, 0);
  solido(r, 32);
  if (*rl > *mx) *rl = *mx;
  if (!c && *mx > 0.0f && focoMudou)              // o foco leva a folha junto (TV)
    for (int i = 0; i < esc.n && modal == M_ESCOLHA; i++) if (foco == E_OPC + i) *rl = *mx * (float)i / (float)(esc.n > 1 ? esc.n - 1 : 1);
  if (c) gfx_cor((GfxRect){ LW * 0.5f - 21.0f * U, y + 12.0f * U, 42.0f * U, 5.0f * U }, 0.5f, 1, 1, 1, 0.36f);
  if (*mx > 0.0f) { float yc = y + (c ? 22.0f * U : 8.0f); gfx_recorte(x, yc, w, y + h - yc); cy0 = yc; }
  folga = 0.0f;
  f(x + pad, y + (c ? 31.0f * U : 35.0f * U) - *rl, w - 2.0f * pad);
  if (*mx > 0.0f) { gfx_sem_recorte(); cy0 = 0.0f; }
}

// --- acoes ------------------------------------------------------------------------------
static const char *const ALFA_LINK = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.:-/?=&%~_+,;@!$*#|[](){}'^";
static const char *const ALFA_NOME = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .:-_&+'()!";
static void digitarLink(void) {
  teclado_contexto(i18n("Addons de música"));
  teclado_abrir_com(i18n("Link do addon"), i18n("O link que deram para você. Costuma terminar em manifest.json."), LMA_BASE_MAX - 1, ALFA_LINK, linkTxt[0] ? linkTxt : NULL);
  teclado_permitir_vazio(1);
  tk = TK_LINK;
}
static void checarLink(void) { if (linkTxt[0]) { lmaddon_checar(linkTxt, trocaCh[0] ? trocaCh : NULL); lmaddon_cheque(&ck); } }
static void pararCheque(void) { lmaddon_checar_parar(); lmaddon_cheque(&ck); linkDoCel = 0; }
static void abrirEscolha(int de) {
  LmaOpcao o[LMA_OPC_MAX];
  int i = selIdx();
  memset(&esc, 0, sizeof esc);
  esc.de = de;
  if (de == ESC_YT) {
    snprintf(esc.tit, sizeof esc.tit, "%s", i18n("Qualidade do áudio"));
    snprintf(esc.op[0], sizeof esc.op[0], "%s", i18n("Alta · melhor disponível"));
    snprintf(esc.op[1], sizeof esc.op[1], "%s", i18n("Normal"));
    snprintf(esc.op[2], sizeof esc.op[2], "%s", i18n("Economia de dados"));
    esc.n = 3; esc.sel = ajustes_lm_qualidade();
  } else {
    if (de == ESC_NOVO) { esc.n = lmaddon_cheque_qualidades(o, LMA_OPC_MAX, &esc.sel); snprintf(esc.tit, sizeof esc.tit, "%s", i18n("Qualidade")); }
    else if (i >= 0) { esc.n = lmaddon_qualidades(selCh, o, LMA_OPC_MAX); esc.sel = V[i].qual; snprintf(esc.tit, sizeof esc.tit, "%s · %.70s", i18n("Qualidade"), V[i].nome); }
    for (int k = 0; k < esc.n; k++) snprintf(esc.op[k], sizeof esc.op[k], "%s", o[k].rotulo);
  }
  if (!esc.n) return;
  if (esc.sel < 0 || esc.sel >= esc.n) esc.sel = 0;
  focoVolta = foco; zonaVolta = zona; modal = M_ESCOLHA; rolM = 0.0f;
  focar(E_OPC + esc.sel, 0);
}
static void ativar(int id) {
  int i = selIdx();
  if (id >= E_OPC && id < E_OPC + esc.n && modal == M_ESCOLHA) {
    int k = id - E_OPC;
    if (esc.de == ESC_YT) ajustes_lm_qualidade_definir(k);
    else if (esc.de == ESC_NOVO) lmaddon_cheque_qualidade(k);
    else if (i >= 0) lmaddon_qualidade(selCh, k);
    fecharFolha(0, 0);
    return;
  }
  if (id >= 400 && id < 400 + nV) { lmaddon_ligar(V[id - 400].chave, !V[id - 400].ligado); foco = I_LINHA + id - 400; return; }   // a chave na linha
  if (id >= I_LINHA && id < I_LINHA + nV) {
    snprintf(selCh, sizeof selCh, "%s", V[id - I_LINHA].chave); selItem = id;
    if (cel()) { folha = 1; rolF = 0.0f; focar(O_LIGA, 1); } else focar(O_LIGA, 1);
    return;
  }
  switch (id) {
    case I_VOLTAR: { SDL_Event e; SDL_zero(e); e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_AC_BACK; lmaddontela_evento(&e); return; }
    case I_ADD: irLink(""); return;
    case I_YT: abrirEscolha(ESC_YT); return;
    case O_LIGA: if (i >= 0) lmaddon_ligar(selCh, !V[i].ligado); return;
    case O_QUAL: abrirEscolha(!cel() && selItem == I_YT ? ESC_YT : ESC_ADDON); return;
    case O_CHECAR: if (i >= 0) lmaddon_rechecar(selCh); return;
    case O_SOBE: case O_DESCE: {
      int p = destino(i, id == O_SOBE ? -1 : 1);
      if (p < 0 || listaMudou()) return;
      lmaddon_mover(selCh, p); atualizarLista(); i = selIdx();
      if (!cel()) { selItem = I_LINHA + i; focoMudou = 1; }   // a lista anda com a linha
      // A seta que acabou passa o foco para a outra.
      if (destino(i, id == O_SOBE ? -1 : 1) < 0) foco = id == O_SOBE ? O_DESCE : O_SOBE;
      return; }
    case O_NOME:
      if (i < 0) return;
      snprintf(tkCh, sizeof tkCh, "%s", selCh);
      teclado_contexto(i18n("Addons de música"));
      teclado_abrir_com(i18n("Nome do addon"), i18n("Só aparece nos seus aparelhos. Vazio volta ao nome dele."), 48, ALFA_NOME, V[i].nome);
      teclado_permitir_vazio(1); teclado_aceitar_utf8(1);
      tk = TK_NOME; return;
    case O_LINK: if (i >= 0) irLink(selCh); return;
    case O_REMOVE: if (i >= 0) { focoVolta = foco; zonaVolta = zona; modal = M_REMOVER; rolM = 0.0f; perguntaEm = SDL_GetTicks(); focar(R_FICA, 0); } return;
    case O_FECHAR: fecharFolha(0, 0); return;
    case R_FICA: fecharFolha(0, 0); return;
    case R_REMOVE:
      if (modal != M_REMOVER) { focar(selItem, 0); return; }   // o segundo toque do mesmo quadro
      // No celular este botao abre debaixo do dedo: um toque duplo no "Remover" das
      // opcoes nao pode responder a pergunta.
      if (cel() && SDL_GetTicks() - perguntaEm < 500u) return;
      if (i >= 0) lmaddon_remover(selCh);
      mostrarNaLista(i > 0 ? i - 1 : 0); return;
    case L_CAMPO: digitarLink(); return;
    case L_CHECAR: linkDoCel = 0; checarLink(); return;
    case L_CANCELAR: { int t = trocaDe; mostrarNaLista(t >= 0 ? t : 0); if (t < 0 && nV) focar(I_ADD, 0); return; }
    case L_LIMPAR: pararCheque(); limparLink(); return;
    case L_COLAR: {
      char *t = SDL_GetClipboardText(), l[sizeof linkTxt] = "";
      if (t) lma_link_do_texto(t, l, sizeof l);
      SDL_free(t);
      if (l[0]) { pararCheque(); snprintf(linkTxt, sizeof linkTxt, "%s", l); memset(l, 0, sizeof l); }
      else digitarLink();
      return; }
    case L_PARAR: pararCheque(); focar(L_CAMPO, 0); return;
    case L_PIN: celb_fechar_dono(CELB_ADDON); return;        // o proximo quadro abre outro
    case L_E1: {
      int antes = ck.estado;
      lmaddon_cheque(&ck);
      if (ck.estado != antes) return;                         // a lista mudou por baixo: o proximo quadro mostra
      switch (ck.estado) {
        case LMC_FILMES: case LMC_PRESO: pararCheque(); limparLink(); focar(L_CAMPO, 0); return;
        case LMC_SEM: checarLink(); return;
        case LMC_JATEM: { int k = lmaddon_usar_link_novo(); if (k >= 0) mostrarNaLista(k); return; }
        case LMC_JATEM_IGUAL: mostrarNaLista(ck.ja); return;
        case LMC_CHEIO: mostrarNaLista(0); return;
        default: pararCheque(); focar(L_CAMPO, 0); digitarLink(); return;
      } }
    case L_E2:
      if (ck.estado == LMC_JATEM) { lmaddon_cheque(&ck); if (ck.estado == LMC_JATEM) mostrarNaLista(ck.ja); }
      else { pararCheque(); focar(L_CAMPO, 0); digitarLink(); }
      return;
    case F_QUAL: abrirEscolha(ESC_NOVO); return;
    case F_ADD: { int k = lmaddon_adicionar(); if (k >= 0) mostrarNaLista(k); return; }
    case F_NAO: ativar(L_CANCELAR); return;
    default: return;
  }
}

// --- teclas -----------------------------------------------------------------------------
static int itemDe(int id) { for (int i = 0; i < nIt; i++) if (it[i].id == id && !it[i].off) return i; return -1; }
static int primeiro(int z) { for (int i = 0; i < nIt; i++) if (it[i].zona == z && !it[i].off) return i; return -1; }
static void navegar(int dx, int dy) {
  int a = itemDe(foco), m = -1;
  float mc = 0.0f;
  if (itCam != camAgora()) return;                    // a pergunta abriu ou fechou e ainda nao foi desenhada
  if (a < 0) {                                        // o que tinha o foco saiu da tela
    if (dx < 0 && zona == 1 && tela == T_LISTA && !modal) m = itemDe(selItem);   // Esquerda no painel e sempre a lista
    if (m < 0 && (m = primeiro(zona)) < 0) m = primeiro(0);
    if (m >= 0) focar(it[m].id, it[m].zona);
    return;
  }
  // Na lista a ordem manda: as linhas roladas para fora continuam la.
  if (dy && tela == T_LISTA && !modal && nV && it[a].zona == 0) {
    for (int i = a + dy; i >= 0 && i < nIt; i += dy) if (it[i].zona == 0 && !it[i].off) { focar(it[i].id, 0); return; }
    return;
  }
  for (int i = 0; i < nIt; i++) {
    GfxRect p = it[a].r, q = it[i].r;
    float cp, d, lado;
    if (i == a || it[i].off || it[i].zona != it[a].zona) continue;
    if (dy) {
      cp = (q.y + q.h * 0.5f - p.y - p.h * 0.5f) * (float)dy;
      if (cp < 6.0f || (q.y < p.y + p.h - 4.0f && p.y < q.y + q.h - 4.0f)) continue;
      lado = fmaxf(0.0f, fmaxf(q.x - p.x - p.w, p.x - q.x - q.w));
      d = cp + lado * 0.6f + fabsf(q.x + q.w * 0.5f - p.x - p.w * 0.5f) * 0.02f;
    } else {
      cp = (q.x + q.w * 0.5f - p.x - p.w * 0.5f) * (float)dx;
      if (cp < 6.0f || q.y > p.y + p.h - 4.0f || p.y > q.y + q.h - 4.0f) continue;
      d = cp;
    }
    if (m < 0 || d < mc) { m = i; mc = d; }
  }
  if (m < 0 && dx > 0 && it[a].zona == 0 && !modal) m = primeiro(1);
  if (m < 0 && dx < 0 && it[a].zona == 1 && !modal) {
    if (tela == T_LISTA && (m = itemDe(selItem)) < 0) m = primeiro(0);
    else if (tela == T_LINK) m = primeiro(0);
  }
  if (m >= 0) focar(it[m].id, it[m].zona);
}
static void voltar(void) {
  if (movendo) { moverSoltar(0); return; }
  if (modal || folha) { fecharFolha(0, 0); return; }
  if (tela == T_LINK) {
    if (ck.estado != LMC_NADA) { pararCheque(); focar(L_CAMPO, 0); }
    else ativar(L_CANCELAR);
    return;
  }
  if (!cel() && zona == 1) { focar(selItem, 0); return; }
  lmaddontela_fechar();
}
void lmaddontela_evento(const SDL_Event *e) {
  SDL_Keycode k;
  int ok;
  if (!aberta) return;
  k = e->key.keysym.sym;
  ok = k == SDLK_RETURN || k == SDLK_KP_ENTER;
  if (e->type == SDL_KEYUP) {
    if (ok && okArmado) { okArmado = 0; ativar(foco); }
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  if (nv_tecla_voltar(e)) { okArmado = 0; if (!e->key.repeat) voltar(); return; }
  if (movendo) {
    if (ok) { if (!e->key.repeat) moverSoltar(1); }
    else if (k == SDLK_UP && movPara > 0) movPara--;
    else if (k == SDLK_DOWN && movPara < nV - 1) movPara++;
    return;
  }
  if (ok) {
    if (e->key.repeat || itCam != camAgora()) return;
    if (itemDe(foco) < 0) { navegar(0, 1); return; }
    if (!cel() && !modal && foco >= I_LINHA && foco < I_LINHA + nV) {
      if (ponteiro_ok_longo()) moverComecar(foco - I_LINHA, 0);
      else { okArmado = 1; okDesde = SDL_GetTicks(); }
      return;
    }
    ativar(foco);
    return;
  }
  okArmado = 0;
  if (k == SDLK_UP) navegar(0, -1);
  else if (k == SDLK_DOWN) navegar(0, 1);
  else if (k == SDLK_LEFT) navegar(-1, 0);
  else if (k == SDLK_RIGHT) navegar(1, 0);
}

// O que chegou do teclado e do celular (antes de os Ajustes lerem o teclado).
void lmaddontela_atualizar(void) {
  static char t[2048];
  int r;
  if (!aberta) return;
  if (tela == T_LINK && celb_pegar(CELB_ADDON, t, sizeof t)) {
    if (teclado_aberto()) teclado_concluir_com(t);
    else if (ck.estado != LMC_OK) { pararCheque(); porLink(t); linkDoCel = 1; modal = M_NADA; checarLink(); }
    memset(t, 0, sizeof t);
  }
  if (tk == TK_NADA) return;
  r = teclado_resultado();
  if (r == TECLADO_NADA) { if (!teclado_aberto()) tk = TK_NADA; return; }
  if (r == TECLADO_PRONTO && tk == TK_NOME) {
    lmaddon_renomear(tkCh, teclado_texto());
  } else if (r == TECLADO_PRONTO && tela == T_LINK) {
    if (strcmp(linkTxt, teclado_texto())) {           // outro link: a resposta na tela era do de antes
      pararCheque();
      porLink(teclado_texto());
    }
    linkDoCel = 0;
    focar(linkTxt[0] && ck.estado == LMC_NADA ? L_CHECAR : L_CAMPO, 0);
  }
  if (tk == TK_LINK) teclado_esquecer();
  tk = TK_NADA;
}

static int rolar(const PonteiroRolagem *e) {
  float *v = modal ? &rolM : folha ? &rolF : &rol, mx = modal ? rolMMax : folha ? rolFMax : rolMax;
  if (!cel() || movendo) return 0;
  switch (e->fase) {
    case PONT_ROL_INICIO: return e->eixoY && mx > 0.0f;
    case PONT_ROL_MOVER: case PONT_ROL_INERCIA: {
      float n = anim_clamp(*v - e->delta / laEsc(), 0.0f, mx), antes = *v;
      *v = n;
      return !(e->fase == PONT_ROL_INERCIA && fabsf(n - antes) < 0.01f); }
    default: return 0;
  }
}

void lmaddontela_desenhar(Uint32 agora) {
  float escAnt, y0;
  char s1[120], s2[160];
  if (!aberta) return;
  agoraQ = agora;
  U = cel() ? 3.0f / 1.75f : 1.5f;
  cores();
  marcarLinha();                                      // o foco andou sobre a lista que estava na tela
  if (listaMudou()) {                                 // a LegaSync mexeu na lista
    if (movendo) moverSoltar(0);
    else {
      if (tela == T_LISTA && !folha && !modal) ponteiro_cancelar_toque();   // a linha debaixo do dedo agora e de outro
      atualizarLista();
    }
  }
  // Soltou o dedo: o addon fica onde esta.
  if (movendo && movToque && !ponteiro_arrastando()) moverSoltar(1);
  if (tela == T_LISTA && !movendo && nV) seguirAddon();
  if (okArmado && !movendo && (Uint32)(agora - okDesde) < 0x80000000u && agora - okDesde >= (Uint32)NV_HOLD_MS) {
    okArmado = 0;
    if (foco >= I_LINHA && foco < I_LINHA + nV) moverComecar(foco - I_LINHA, 0);
  }
  if (tela == T_LISTA && !nV) {
    okArmado = 0;                                     // o OK apertado era na linha de quem saiu
    if (modal || folha) { modal = M_NADA; folha = 0; focar(I_ADD, 0); }
  }
  if (tela == T_LINK && trocaCh[0] && (trocaDe = achar(trocaCh)) < 0 && !teclado_aberto()) mostrarNaLista(0);
  if (tela == T_LINK) {
    lmaddon_cheque(&ck);
    if (ck.estado != estAntes) {
      estAntes = ck.estado; rol = 0.0f;
      rolFim = cel() && ck.estado != LMC_NADA && ck.estado != LMC_RODANDO && ck.estado != LMC_OK;
      if (ck.estado == LMC_RODANDO) focar(L_PARAR, 0);
      else if (ck.estado == LMC_OK) focar(F_ADD, 0);
      else if (ck.estado != LMC_NADA) focar(L_E1, 0);
      else if (foco != L_CHECAR) focar(L_CAMPO, 0);
    }
    // O codigo do celular: no ar so enquanto o campo espera um link.
    if (!cel() && celb_disponivel()) {
      int quer = ck.estado != LMC_RODANDO && ck.estado != LMC_OK;
      celb_campo(CELB_ADDON);
      if (!quer) celb_fechar_dono(CELB_ADDON);
      else if (!celb_aberto() && !teclado_aberto()) celb_abrir_embutido(CELB_ADDON, i18n("Link do addon"));
    }
  }
  marcarLinha();
  escAnt = gfx_escala();
  gfx_escala_sair(laEsc());
  camada();
  ponteiro_rolagem(rolar);
  if (movendo && movToque) {                          // perto das bordas a lista anda sozinha, e o lugar vai junto
    if (movY < 90.0f * U) rol -= 7.0f; else if (movY > LH - fminf(90.0f * U, LH * 0.16f)) rol += 7.0f;
    rol = anim_clamp(rol, 0.0f, rolMax);
    moverPara();
  }
  rolMax = 0.0f; menor = 0; medindo = 0;
  fundo();
  if (tela == T_LISTA) {
    if (nV) { resumo(s1, sizeof s1); snprintf(s2, sizeof s2, "%s", sincroniza() ? i18n("Este perfil · sincroniza com a LegaSync") : i18n("Só neste aparelho")); }
    else { snprintf(s1, sizeof s1, "%s", i18n("Nenhum ainda")); snprintf(s2, sizeof s2, "%s", i18n("Este perfil")); }
    if (cel()) {
      // A lista rola inteira, com o cabecalho; a primeira vez tem cartoes e botao fixos.
      y0 = cabecalho(i18n("REPRODUÇÃO · LEGACYMUSIC"), i18n("Addons de música"), "aj_puzzle", NULL, NULL);
      if (nV) { gfx_recorte(0, y0 + 8.0f * U, LW, LH); cy0 = y0 + 8.0f * U; listaCel(y0); gfx_sem_recorte(); cy0 = 0.0f; } else vazio(y0);
    } else {
      y0 = cabecalho(i18n("REPRODUÇÃO · LEGACYMUSIC"), i18n("Addons de música"), "aj_puzzle", s1, s2);
      if (nV) listaTv(); else vazio(y0);
      if (movendo) { const char *k[] = { "↑ ↓", i18n("Mover"), "OK", i18n("Soltar"), i18n("Voltar"), i18n("Cancelar"), NULL }; dicas(k); }
      else if (zona == 1) { const char *k[] = { "OK", i18n("Escolher"), "↑ ↓", i18n("Navegar"), i18n("Voltar"), i18n("Para a lista"), NULL }; dicas(k); }
      else if (!nV || foco == I_ADD) { const char *k[] = { "OK", i18n("Adicionar um addon de música"), i18n("Voltar"), i18n("Ajustes do LegacyMusic"), NULL }; dicas(k); }
      else if (foco == I_YT) { const char *k[] = { "OK", i18n("Qualidade do áudio"), i18n("Voltar"), i18n("Ajustes do LegacyMusic"), NULL }; dicas(k); }
      else { const char *k[] = { "OK", i18n("Opções"), i18n("Segurar OK"), i18n("Mover"), i18n("Voltar"), i18n("Ajustes do LegacyMusic"), NULL }; dicas(k); }
    }
  } else {
    y0 = cabecalho(cel() ? i18n("ADDONS DE MÚSICA") : i18n("LEGACYMUSIC · ADDONS DE MÚSICA"), trocaDe >= 0 ? i18n("Mudar o link") : i18n("Adicionar um addon de música"), trocaDe >= 0 ? "aj_link" : "aj_plus", NULL, NULL);
    telaLink(y0);
  }
  if (rol > rolMax) rol = rolMax;
  if (folha && selIdx() >= 0) porCima(corpoOpcoes, 476);
  if (modal == M_ESCOLHA) porCima(corpoEscolha, 520);
  else if (modal == M_REMOVER) porCima(corpoRemover, 620);
  focoMudou = 0; itCam = camAgora();
  // O foco num item que sumiu (a verificacao acabou, a seta apagou) cai no vizinho.
  if (!cel() && !movendo && itemDe(foco) < 0) {
    int m = tela == T_LISTA && !modal && !zona ? itemDe(selItem) : -1;
    if (m < 0) m = primeiro(zona);
    if (foco == O_CHECAR && itemDe(O_LIGA) >= 0) m = -1;   // "Verificar agora" volta quando a resposta chegar
    else if (m < 0) m = primeiro(0);
    if (m >= 0) focar(it[m].id, it[m].zona);          // o proximo quadro a traz para a tela
  }
  gfx_escala_sair(escAnt);
}

void lmaddon_ladrilho(GfxRect r, const char *nome, float a) {
  static const float COR[8][3] = {
    { 0.17f, 0.37f, 0.67f }, { 0.46f, 0.23f, 0.64f }, { 0.60f, 0.30f, 0.13f }, { 0.10f, 0.45f, 0.42f },
    { 0.62f, 0.20f, 0.36f }, { 0.25f, 0.45f, 0.20f }, { 0.33f, 0.36f, 0.42f }, { 0.28f, 0.27f, 0.66f } };
  float raio = 0.30f, c[3] = { 0.19f, 0.21f, 0.25f };
  if (nome) {
    unsigned h = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)nome; *p; p++) h = (h ^ (unsigned)tolower(*p)) * 16777619u;
    memcpy(c, COR[(h >> 8) & 7u], sizeof c);
  }
  gfx_cor(r, raio, c[0], c[1], c[2], a);
  gfx_luz_canto(r, raio, r.w * 0.15f, -r.h * 0.05f, r.w * 1.1f, 1, 1, 1, 0.24f * a);
  if (r.w >= 40.0f) gfx_anel(r, raio, 1.2f, 1, 1, 1, 0.16f * a);
  if (!nome) {
    float is = r.w * 0.48f;
    gfx_icone((GfxRect){ r.x + (r.w - is) * 0.5f, r.y + (r.h - is) * 0.5f, is, is }, "aj_music", 1, 1, 1, a);
  } else {
    char l[8] = "?";
    const unsigned char *p = (const unsigned char *)nome;
    int n;
    while (*p && *p <= 32) p++;
    n = !*p ? 0 : *p < 0x80 ? 1 : *p < 0xE0 ? 2 : *p < 0xF0 ? 3 : 4;
    if (n) { memcpy(l, p, strnlen((const char *)p, (size_t)n)); l[n] = 0; if (n == 1) l[0] = (char)toupper((unsigned char)l[0]); }
    { TxtLinha t = txt_linha(r.w < 38.0f ? TXT_G20B : r.w < 60.0f ? TXT_G26B : r.w < 84.0f ? TXT_G30B : TXT_ILHA_TITULO, l, 255, 255, 255, 255);
      txt_desenhar_alpha(t, r.x + (r.w - (float)t.w) * 0.5f, r.y + (r.h - (float)t.h) * 0.5f, a); }
  }
}
