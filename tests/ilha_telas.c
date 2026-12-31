// Ver ilha_telas.sh.
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "ajustes.h"
#include "app.h"
#include "escala.h"
#include "gfx.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "lmilha.h"
#include "lmusica.h"
#include "ponteiro.h"
#include "telefoneui.h"
#include "tex_cache.h"
#include "text.h"
#include "vertudo.h"

static int falhas, provas;
#define PROVA(c, ...) do { provas++; if (!(c)) { falhas++; printf("FALHOU (linha %d): ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)

// --- desenho: so o vidro da ilha e os dois botoes interessam -------------------------
static float escTxt = 1.0f, escAtiva = 1.0f, escUi = 1.0f;   // escUi: Tamanho da interface
float gfx_escala_ui(void) { return escUi * escTxt; }
float gfx_escala_ui_base(void) { return escUi; }
float gfx_escala_txt(void) { return escTxt; }
float gfx_escala(void) { return escAtiva; }
float gfx_escala_txt_entrar(void) { float a = escAtiva; escAtiva = escTxt; return a; }
float gfx_escala_tela_txt(void) { return escAtiva == escTxt ? escTxt : 1.0f; }
void gfx_escala_sair(float anterior) { escAtiva = anterior; }
static GfxRect ilha;
float nv_cor_fundo_viva[3];
void gfx_vidro_material(GfxRect r, float raio, float dens, float a) { (void)raio; (void)dens; (void)a; ilha = r; }
void gfx_arco(GfxRect r, float esp, float ini, float frac, float cr, float cg, float cb, float ca) { (void)r; (void)esp; (void)ini; (void)frac; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) { (void)r; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca; }
const char *i18n(const char *s) { return s; }
void gfx_anel_fora(GfxRect r, float raio, float f, float e, float cr, float cg, float cb, float ca) { (void)f; (void)raio; (void)e; (void)cr; (void)cg; (void)cb; (void)ca; (void)r; }
void gfx_anel(GfxRect r, float raio, float e, float cr, float cg, float cb, float ca) { (void)r; (void)raio; (void)e; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_luz_canto(GfxRect r, float raio, float cx, float cy, float al, float cr, float cg, float cb, float a) { (void)r; (void)raio; (void)cx; (void)cy; (void)al; (void)cr; (void)cg; (void)cb; (void)a; }
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) { (void)r; (void)n; (void)cr; (void)cg; (void)cb; (void)ca; }
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco, float px, float py, float raio, float cr, float cg, float cb, float ca) {
  (void)r; (void)tex; (void)modo; (void)foco; (void)px; (void)py; (void)raio; (void)cr; (void)cg; (void)cb; (void)ca; }
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { TxtLinha l; (void)e; (void)s; (void)r; (void)g; (void)b; (void)a; (void)w; memset(&l, 0, sizeof l); return l; }
TxtLinha txt_linha_corta_cru(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { return txt_linha_corta(e, s, r, g, b, a, w); }
void txt_desenhar(TxtLinha l, float x, float y) { (void)l; (void)x; (void)y; }
int ajustes_animacoes_reduzidas(void) { return 0; }
float ponteiro_vao_abaixo(float x, float y, float w, float max) { (void)x; (void)y; (void)w; return max; }
void ajustes_acento(float *r, float *g, float *b) { *r = *g = *b = 1.0f; }
int ponteiro_ativo(void) { return 1; }
static GfxRect alvoV[8]; static int nAlvo;
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn a, int pa, int pb) { (void)f; (void)a; (void)pa; (void)pb; if (nAlvo < 8) alvoV[nAlvo++] = (GfxRect){ x, y, w, h }; }
int lmus_tem(void) { return 1; }
int lmus_atual(LtItem *it) { memset(it, 0, sizeof *it); return 1; }
int lmus_estado(void) { return LM_TOCANDO; }
double lmus_pos(void) { return 60; }
double lmus_dur(void) { return 180; }
void lmus_alternar_pausa(void) {}
void lmus_parar(void) {}
GLuint tex_obter(const char *u) { (void)u; return 0; }
// O relogio, de 32 a 92 na ponta direita (o guia e quem o desligou nao tem).
static int relogio, aviso;
// Um aviso na pilula: mais alta que o relogio com o texto maior, e larga.
int ilha_pilula_camada(GfxRect *r) { *r = (GfxRect){ NV_TELA_W - 540.0f, 32.0f, 500.0f, 64.0f * escTxt }; return aviso; }
float ilha_limite_dir(float y0, float y1, float folga, float x) { GfxRect p; if (ilha_pilula_camada(&p) && y0 < p.y + p.h && y1 > p.y) return fminf(x, p.x - folga); return relogio && y0 < 92.0f && y1 > 32.0f ? fminf(x, NV_TELA_W - 164.0f - folga) : x; }

// --- o estado das telas ---------------------------------------------------------------
static int menuTopo, menuAberto, detalhe, colecao, pilula;
int ajustes_menu_topo(void) { return menuTopo; }
int menu_aberto(void) { return menuAberto; }
int detail_aberto(void) { return detalhe; }
static int jornada, pessoa;   // a pagina das conquistas e a da pessoa (que e do titulo)
int conquistas_aberto(void) { return jornada; }
int detail_pessoa_estado(void) { return detalhe && pessoa; }
int vertudo_aberta(void) { return colecao; }
// A pilula do menu Dinamico, no alto a esquerda, empurra o topo da Busca e do Perfil.
int menu_pilula_rect(float *x, float *y, float *w, float *h) { *x = 32.0f; *y = 32.0f; *w = 260.0f; *h = 60.0f; return pilula; }
float ajustes_rail_largura_fixa(void) { return NV_TELA_H > NV_TELA_W ? 0.0f : 106.0f; }
static int soGrade;
int st_ime_disponivel(void) { return layout_modo_mobile() || !soGrade; }
int st_teclado_so_sistema(void) { return 0; }
int st_teclado_modo(void) { return 0; }

int st_abre_sozinho(void) { return 1; }
#define BU_DESKTOP 0
static int resultados;   // a pagina so dos resultados, sem o campo
static int buResultadosPagina(void) { return resultados; }
static int source;
float jogosui_cabecalho_fim(void) { return 252.0f; }
static int catAberto, buscaEstado, painel, limparConfirm, opcoesAberto, linhasGuia = 1;
static int nLinhas(void) { return linhasGuia; }
static float escForcada, escModal;
int ajustes_relogio_ligado(void) { return relogio; }
GfxRect ilha_relogio_repouso(void) { return (GfxRect){ NV_TELA_W - 164.0f, 32.0f, 124.0f, 60.0f }; }
int ilha_rect(float *x, float *y, float *w, float *h) { GfxRect p; int t = ilha_pilula_camada(&p); if (t) { *x = p.x; *y = p.y; *w = p.w; *h = p.h; } return t; }
static struct { int nSources; } pasta = { 1 }, *collection = &pasta;
static int lay = VT_LAY_GRADE; static float cabCy;
static int celLivre;                    // a TV digitando pelo celular: sem a grade de letras
static int cpNova; static float cpE;     // a pagina de colecao da TV (colecaopag.inc)
static int cpAtivo(void) { return cpNova && layout_tv_ativo(); }
static Tela tela;
#include "telas.inc"

static char onde[160];
static GfxRect poe(Tela t) { tela = t; nAlvo = 0; memset(&ilha, 0, sizeof ilha); lmilha_definir(1, 0, telaFim(), 0); lmilha_desenhar(); return ilha; }
static int cruza(GfxRect a, GfxRect b) { return a.x < b.x + b.w - 0.5f && b.x < a.x + a.w - 0.5f && a.y < b.y + b.h - 0.5f && b.y < a.y + a.h - 0.5f; }
static GfxRect faixa(float y0, float y1) { return (GfxRect){ 0.0f, y0, NV_TELA_W, y1 - y0 }; }
static void livre(const char *que, GfxRect r) { PROVA(!cruza(ilha, r), "%s: a ilha (y %.0f a %.0f) tapa %s (y %.0f a %.0f)", onde, ilha.y, ilha.y + ilha.h, que, r.y, r.y + r.h); }
// Nada debaixo dela: a ilha fica no canto de sempre.
static void canto(const char *que) { PROVA(fabsf(ilha.y - NV_ILHA_Y) < 0.5f, "%s: %s, e a ilha desceu para y %.0f", onde, que, ilha.y); }
static void inteira(const char *que) {
  int i, ok = nAlvo == 3;
  for (i = 0; i < nAlvo; i++) ok = ok && alvoV[i].x >= 0.0f && alvoV[i].x + alvoV[i].w <= NV_TELA_W && alvoV[i].y >= 0.0f && alvoV[i].y + alvoV[i].h <= NV_TELA_H;
  PROVA(ok, "%s: %s, pausa ou parar fora da tela", onde, que);
}

static void telaMenuTopo(void) {
  static const Tela SEM[] = { TELA_AJUSTES, TELA_BIBLIOTECA, TELA_EXPLORAR, TELA_ADDONS, TELA_PLUGINS, TELA_SOCIAL };
  menuTopo = 1;
  poe(TELA_HOME); livre("o menu no alto da Home", faixa(NV_CHROME_TOP, NV_CHROME_TOP + NV_CHROME_H)); inteira("Home");
  for (size_t i = 0; i < sizeof SEM / sizeof *SEM; i++) {
    poe(SEM[i]); canto("aqui o menu no alto nao aparece");
  }
  detalhe = 1; poe(TELA_HOME); canto("pagina do titulo, sem o menu no alto"); detalhe = 0;
  colecao = 1; poe(TELA_HOME); canto("Ver tudo, sem o menu no alto"); colecao = 0;
  menuTopo = 0;
  poe(TELA_HOME); canto("Home sem menu no alto");
}

static void telaBusca(void) {
  poe(TELA_BUSCA);
  if (!layout_modo_mobile()) { soGrade = 1; poe(TELA_BUSCA); canto("Busca na TV com a grade"); soGrade = 0; poe(TELA_BUSCA); }
  resultados = 1; poe(TELA_BUSCA); canto("so os resultados");
  { TXT_INI(); { float y = (buResY() - 20.0f) * gfx_escala(); TXT_FIM(); livre("a pagina dos resultados", faixa(y, NV_TELA_H)); } }
  resultados = 0; poe(TELA_BUSCA);
  TXT_INI(); { float y = buTopoEsq() * gfx_escala(), h = BU_CAMPO_H * gfx_escala(); TXT_FIM();
    livre("o campo e o microfone da Busca", faixa(y, y + h)); }
  { TXT_INI(); { float y = (buResY() - 20.0f) * gfx_escala(); TXT_FIM(); livre("as buscas recentes e os resultados", faixa(y, NV_TELA_H)); } }
  inteira("Busca");
  // A TV sem a grade: o campo no meio do alto, a pilula curta ao lado do relogio (ou do aviso).
  if (layout_tv_ativo()) {
    soGrade = celLivre = 1;
    for (aviso = 0; aviso < 2; aviso++) {
      GfxRect c; float e, y;
      poe(TELA_BUSCA); canto("Busca na TV sem a grade"); inteira("Busca na TV sem a grade");
      PROVA(ilha.w < 240.0f, "%s: na Busca sem a grade a ilha tem %.0f", onde, ilha.w);
      TXT_INI(); e = gfx_escala(); c = buCampoRect(); y = buResY() - 20.0f; TXT_FIM();
      PROVA(c.w >= 420.0f, "%s: o campo da Busca ficou com %.0f", onde, c.w);
      livre("o campo da Busca sem a grade", (GfxRect){ c.x * e, c.y * e, c.w * e, c.h * e });
      livre("os resultados da Busca sem a grade", faixa(y * e, NV_TELA_H));
    }
    aviso = soGrade = celLivre = 0;
  }
}

static void telaGuia(void) {
  float larg[G_TOPO_N] = { 0 };
  for (int i = 0; i < G_TOPO_PRIMARIOS; i++) larg[i] = 210.0f * escTxt;
  if (gRetrato()) gTopoDistribuir(larg);
  poe(TELA_GUIA);
  livre("o titulo e a hora do guia", faixa(G_TOPO_Y, G_TOPO_Y + G_TOPO_H));
  if (gRetrato()) {
    for (int i = 0; i < G_TOPO_PRIMARIOS; i++) livre("um botao do guia", gTopoRects[i]);
    livre("a contagem e a ficha do canal", faixa(gTopoFim, G_HERO_Y + G_INFO_H));
  } else livre("a ficha do canal", (GfxRect){ G_AREA_X, G_HERO_Y, G_PREVIEW_X - 48.0f - G_AREA_X, G_INFO_H });
  livre("a grade do guia", faixa(G_TOPO, NV_TELA_H));
  inteira("guia");
  if (!gRetrato()) { aviso = 1; poe(TELA_GUIA); livre("os botoes do guia, com um aviso no alto", (GfxRect){ G_AREA_X, G_CHIPS_Y, G_PREVIEW_X - 48.0f - G_AREA_X, G_TOPO_H }); inteira("guia com aviso"); aviso = 0; }
  painel = 1; poe(TELA_GUIA); canto("guia com um painel aberto"); painel = 0;
  if (!gRetrato()) { linhasGuia = 0; poe(TELA_GUIA); canto("guia sem canais: o cartao para configurar fica no meio"); linhasGuia = 1; }
}

// A linha da ilha e a do relogio: Lista/Mes da Agenda ficam abaixo dela.
static void telaAgenda(void) {
  poe(TELA_AGENDA); canto("Agenda");
  if (agColunaUnica()) livre("Lista e Mes da Agenda", faixa(P(agTelefonePx(192)) * agEscala(), NV_TELA_H));
  else PROVA(tvSeletorDir() <= ilha.x - 15.0f, "%s: a ilha (x %.0f) tapa Lista/Mes, que vai ate %.0f", onde, ilha.x, tvSeletorDir());
  inteira("Agenda");
}

// 2.1: os botoes do Perfil estao na linha do relogio; ela fica curta e o nome cede (perfilmes.inc).
static void telaPerfil(void) {
  poe(TELA_PERFIL); canto("Perfil"); inteira("Perfil");
}

// As telas da 2.1 com controles ate o relogio: a pilula curta, e o lugar dela dito a quem desenha,
// tambem com um painel por cima (o cabecalho nao pula ao abrir uma folha).
static void telaCurta(void) {
  static const Tela T[] = { TELA_AGENDA, TELA_AJUSTES, TELA_BIBLIOTECA, TELA_EXPLORAR, TELA_SOCIAL, TELA_PERFIL };
  float cheia = poe(TELA_HOME).w;
  for (size_t i = 0; i < sizeof T / sizeof *T; i++) {
    float x;
    poe(T[i]); inteira("tela com controles no alto"); x = lmilha_vaga();
    PROVA(ilha.w < cheia && ilha.w < 240.0f, "%s: a ilha curta tem %.0f", onde, ilha.w);
    PROVA(fabsf(x - ilha.x) < 0.5f, "%s: a vaga diz %.0f e a ilha esta em %.0f", onde, x, ilha.x);
    lmilha_definir(1, 1, telaFim(), 0);
    PROVA(fabsf(lmilha_vaga() - x) < 0.5f, "%s: com um painel a vaga pulou para %.0f", onde, lmilha_vaga());
    lmilha_definir(0, 0, telaFim(), 0);
    PROVA(lmilha_vaga() == 0.0f, "%s: sem musica o cabecalho ficou apertado", onde);
  }
  // As conquistas e a pagina da pessoa tambem tem texto e botoes ate o relogio.
  for (int j = 0; j < 2; j++) {
    jornada = !j; detalhe = pessoa = j;
    poe(TELA_HOME); canto(j ? "pagina da pessoa" : "conquistas"); inteira(j ? "pagina da pessoa" : "conquistas");
    PROVA(ilha.w < cheia && ilha.w < 240.0f, "%s: %s, a ilha tem %.0f", onde, j ? "pagina da pessoa" : "conquistas", ilha.w);
    jornada = detalhe = pessoa = 0;
  }
}

static void telaColecao(void) {
  static const float UI[] = { 0.8f, 1.0f, 1.2f };
  colecao = 1;
  for (size_t i = 0; i < sizeof UI / sizeof *UI; i++) {
    float y1;
    escUi = UI[i]; cabCy = 218.0f;   // o da colecao anterior: a Vitrine ainda nao desenhou
    lay = VT_LAY_VITRINE; y1 = poe(TELA_HOME).y; vitrineCab(); poe(TELA_HOME);
    PROVA(fabsf(y1 - ilha.y) < 0.5f, "%s: ao abrir a Vitrine a ilha pula de y %.0f para %.0f", onde, y1, ilha.y);
    livre("o botao da exibicao da Vitrine", faixa((cabCy - NV_CTRL_H * 0.5f) * vtEscala(), (cabCy + NV_CTRL_H * 0.5f) * vtEscala()));
    inteira("Vitrine");
    lay = VT_LAY_GRADE; cabCy = 218.0f;
    for (pasta.nSources = 1; pasta.nSources < 5; pasta.nSources += 3) {
      poe(TELA_HOME); canto("colecao em grade");
      livre("o botao da exibicao", faixa((cabCy - NV_CTRL_H * 0.5f) * vtEscala(), (cabCy + NV_CTRL_H * 0.5f) * vtEscala()));
      if (nAbas()) livre("as abas da colecao", faixa(VT_AB_Y * vtEscala(), (VT_AB_Y + VT_AB_H) * vtEscala()));
    }
    pasta.nSources = 1;
    // A pagina de colecao da TV: a exibicao e o genero vao, na linha do relogio, ate a pilula curta.
    if (layout_tv_ativo()) for (int l = 0; l < 2; l++) {
      float x;
      cpNova = 1; lay = l ? VT_LAY_VITRINE : VT_LAY_GRADE; cpE = 1.0f / escTxt;
      poe(TELA_HOME); canto("pagina de colecao"); inteira("pagina de colecao");
      PROVA(ilha.w < 240.0f, "%s: na pagina de colecao a ilha tem %.0f", onde, ilha.w);
      { TXT_INI(); x = cpExibDir() * gfx_escala(); TXT_FIM(); }
      PROVA(x <= ilha.x - 15.0f, "%s: a exibicao da colecao vai ate %.0f e a ilha comeca em %.0f", onde, x, ilha.x);
      lmilha_definir(0, 0, telaFim(), 0);
      { TXT_INI(); x = cpExibDir() * gfx_escala(); TXT_FIM(); }
      PROVA(fabsf(x - (NV_TELA_W - CP_EXIB_DIR)) < 0.5f, "%s: sem musica a exibicao da colecao parou em %.0f", onde, x);
      cpNova = 0;
    }
    lay = VT_LAY_GRADE;
  }
  escUi = 1.0f; colecao = 0;
}

// EM PE: a barra do pe tem a faixa dela. As paginas acabam onde ela comeca, os dois botoes tem o
// tamanho do dedo, e um painel na frente nao tira a barra; sem musica a altura volta inteira.
static float larguraCss;
static void telaEmPe(void) {
  static const Tela T[] = { TELA_HOME, TELA_BUSCA, TELA_GUIA, TELA_AGENDA, TELA_PERFIL, TELA_JOGOS, TELA_LEGACYTUBE, TELA_AJUSTES };
  float cheia = nv_layout_tela_h;
  for (size_t i = 0; i < sizeof T / sizeof *T; i++) {
    poe(T[i]);
    PROVA(nAlvo == 0 && ilha.w < 1.0f, "%s: em pe a pilula do alto apareceu", onde);
    PROVA(layout_rodape() > 0.0f && fabsf(NV_TELA_H + layout_rodape() - cheia) < 0.5f, "%s: a pagina tem %.0f e a faixa %.0f, de %.0f", onde, NV_TELA_H, layout_rodape(), cheia);
    PROVA(NV_TELA_H >= NV_TELA_W * 1.08f, "%s: a pagina deixou de ser em pe", onde);
    PROVA(lmilha_descer(0.0f) == 0.0f, "%s: a pagina desceu sem pilula no alto", onde);
    lmilha_desenhar_rodape();
    PROVA(nAlvo == 4, "%s: a barra do pe tem %d alvos", onde, nAlvo);   // strip, song, Pause, Stop
    for (int k = 0; k < nAlvo; k++)
      PROVA(alvoV[k].y >= NV_TELA_H - 0.5f && alvoV[k].y + alvoV[k].h <= cheia + 0.5f && alvoV[k].x >= 0.0f && alvoV[k].x + alvoV[k].w <= NV_TELA_W + 0.5f,
            "%s: alvo %d da barra fora da faixa dela", onde, k);
    // 44 px de dedo: 1080 daqui sao 390 num celular, 320 no menor, e 768 num tablet.
    float dedo = 44.0f * 1080.0f / (larguraCss > 0 ? larguraCss : 390.0f);
    for (int k = 1; k < nAlvo; k++) PROVA(alvoV[k].w >= dedo && alvoV[k].h >= dedo, "%s: botao da barra com %.0fx%.0f", onde, alvoV[k].w, alvoV[k].h);
    PROVA(!cruza(alvoV[2], alvoV[3]) && !cruza(alvoV[1], alvoV[2]), "%s: Pausar e Parar se cruzam", onde);
  }
  nAlvo = 0; lmilha_definir(1, 1, 0.0f, 0); lmilha_desenhar_rodape();
  PROVA(nAlvo == 4, "%s: com um painel na frente a barra do pe sumiu", onde);
  lmilha_definir(0, 0, 0.0f, 0); nAlvo = 0; lmilha_desenhar_rodape();
  PROVA(nAlvo == 0 && NV_TELA_H == cheia, "%s: sem musica a pagina ficou com %.0f de %.0f", onde, NV_TELA_H, cheia);
}

// Um painel na frente tira a pilula, mas o conteudo nao pula; sem musica ele volta a subir.
static void telaCoberta(void) {
  float d;
  poe(TELA_JOGOS); d = lmilha_descer(jogosui_cabecalho_fim());
  PROVA(d >= NV_ILHA_H, "%s: a Arena desce so %.0f", onde, d);
  nAlvo = 0; lmilha_definir(1, 1, jogosui_cabecalho_fim(), 0); lmilha_desenhar();
  PROVA(nAlvo == 0 && fabsf(lmilha_descer(jogosui_cabecalho_fim()) - d) < 0.5f, "%s: painel na frente: %d alvos, desce %.0f", onde, nAlvo, lmilha_descer(jogosui_cabecalho_fim()));
  for (Uint32 q = 1; q < 90; q++) lmilha_definir(0, 0, jogosui_cabecalho_fim(), q * 16u);
  PROVA(lmilha_descer(jogosui_cabecalho_fim()) == 0.0f, "%s: sem musica a Arena ficou embaixo", onde);
  lmilha_definir(0, 0, 0.0f, 0);
}

int main(void) {
  static const struct { const char *nome; int w, h, toque; } TELA[] = {
    { "TV", 1920, 1080, 0 }, { "TV 4K", 3840, 2160, 0 }, { "celular em pe", 1170, 2532, 1 }, { "celular de 320", 320, 640, 1 },
    { "celular deitado", 2532, 1170, 1 }, { "carro", 1024, 600, 1 }, { "tablet deitado", 1024, 768, 1 }, { "tablet em pe", 768, 1024, 1 },
    { "tablet 16:10", 1280, 800, 1 } };
  static const float TXT[] = { 0.85f, 1.0f, 1.3f };
  for (size_t t = 0; t < sizeof TELA / sizeof *TELA; t++)
    for (size_t e = 0; e < 3; e++)
      for (int k = 0; k < 4; k++) {
        layout_modo_definir(TELA[t].toque); layout_tela_definir(TELA[t].w, TELA[t].h);
        larguraCss = TELA[t].w == 1170 ? 390.0f : (float)TELA[t].w;
        escTxt = TXT[e]; relogio = k & 1; pilula = k >> 1;
        snprintf(onde, sizeof onde, "%s, texto %.0f%%%s%s", TELA[t].nome, TXT[e] * 100, relogio ? ", relogio" : "", pilula ? ", menu Dinamico" : "");
        if (layout_modo_mobile() && nv_layout_tela_h > NV_TELA_W * 1.2f) { telaEmPe(); continue; }
        if (!pilula) telaMenuTopo();   // o Dinamico nao usa o menu no alto
        telaBusca(); telaGuia(); telaAgenda(); telaPerfil(); telaCurta(); telaColecao();
        poe(TELA_JOGOS); livre("o alto da Legacy Arena", faixa(0.0f, jogosui_cabecalho_fim()));
        poe(TELA_LEGACYTUBE); livre("as abas da LegacyTube", faixa(NV_CHROME_TOP, NV_CHROME_TOP + NV_CHROME_H));
        livre("os cartoes da LegacyTube", faixa(LT_CONT_Y0 + NV_LEGACY_ROW_HEAD_H, NV_TELA_H));
        telaCoberta();
      }
  printf("ilha nas telas: %d provas, %d falhas\n", provas, falhas);
  return falhas != 0;
}
