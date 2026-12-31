// Ver ltmenu.sh.
#include <SDL2/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ajustes.h"
#include "gfx.h"
#include "idioma.h"
#include "ilha.h"
#include "layout.h"
#include "legacytube.h"
#include "legacytubeui.h"
#include "ltbib.h"
#include "ltcoment.h"
#include "ltmenu.h"
#include "pausao.h"
#include "player.h"
#include "plrui.h"
#include "ponteiro.h"
#include "premium_anim.h"
#include "rede.h"
#include "rolagemtoque.h"
#include "seekr.h"
#include "tex_cache.h"
#include "text.h"
#include "video.h"
#include "ytconta.h"

static int falhas, provas;
#define PROVA(c, ...) do { provas++; if (!(c)) { falhas++; if (falhas < 40) { printf("FALHOU (linha %d): ", __LINE__); printf(__VA_ARGS__); printf("\n"); } } } while (0)

// --- desenho: guarda os textos, a folha e as duas areas recortadas (abas e conteudo) ------
typedef struct { char s[700]; float x, y, w, h; int area; } Visto;   // area: 0 = cabecalho
static Visto visto[600];
static int nVisto, nRec, areaAgora;
static GfxRect folha, rec[4];
static char linhas[4096][700];
static unsigned nLinhas;
static float escTxt = 1.0f, escAtiva = 1.0f;
float gfx_tex_aspect_atual;
float gfx_escala_ui(void) { return escTxt; }
float gfx_escala(void) { return escAtiva; }
void gfx_escala_sair(float a) { escAtiva = a; }
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) { if (cr > 0.054f && cr < 0.056f) folha = r; }
void gfx_anel(GfxRect r, float raio, float e, float cr, float cg, float cb, float ca) {}
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) {}
void gfx_rect(GfxRect r, GLuint tex, GfxModo modo, float foco, float px, float py, float raio, float cr, float cg, float cb, float ca) {}
void gfx_recorte(float x, float y, float w, float h) { if (nRec < 4) rec[nRec++] = (GfxRect){ x, y, w, h }; areaAgora = nRec; }
void gfx_sem_recorte(void) { areaAgora = 9; }

static int letra(unsigned char c) { return (c & 0xC0) != 0x80; }
static int corpoDe(TxtEstilo e) {
  return e == TXT_G28B ? 28 : e == TXT_G26B ? 26 : e == TXT_G23B ? 23 : e == TXT_G21B ? 21 : e == TXT_G18R ? 18 : e == TXT_G16B ? 16 : e == TXT_ILHA_TEXTO ? 22 : 20;
}
static float mede(TxtEstilo e, const char *s) { int n = 0; for (; *s; s++) n += letra((unsigned char)*s) * ((unsigned char)*s >= 0xE3 ? 2 : 1); return (float)n * (float)corpoDe(e) * 0.54f; }
static TxtLinha faz(TxtEstilo e, const char *s) {
  TxtLinha l; memset(&l, 0, sizeof l);
  l.tex = nLinhas++ % 4096; snprintf(linhas[l.tex], sizeof linhas[0], "%s", s);
  l.w = (int)ceilf(mede(e, s)); l.h = (int)((float)corpoDe(e) * 1.22f);
  return l;
}
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) { return faz(e, s); }
TxtLinha txt_linha_cru(TxtEstilo e, const char *s, int r, int g, int b, int a) { return faz(e, s); }
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) {
  char t[700]; size_t k = strlen(s);
  if (mede(e, s) <= w) return faz(e, s);
  while (k > 0) {
    do k--; while (k > 0 && !letra((unsigned char)s[k]));
    snprintf(t, sizeof t, "%.*s\xe2\x80\xa6", (int)k, s);
    if (mede(e, t) <= w) break;
  }
  return faz(e, t);
}
TxtLinha txt_linha_corta_cru(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { return txt_linha_corta(e, s, r, g, b, a, w); }
int txt_largura(TxtEstilo e, const char *s) { return (int)ceilf(mede(e, s)); }
int txt_largura_familia(TxtEstilo e, const char *s, TxtFamilia f) { return (int)ceilf(mede(e, s)); }
TxtFamilia txt_fonte_interface(void) { return (TxtFamilia)0; }
size_t txt_token_tam(const char *s) { size_t n = 0; while (s[n] && s[n] != ' ' && s[n] != '\n') n++; return n; }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) {
  Visto *v;
  if (nVisto >= 600) return;
  v = &visto[nVisto++];
  snprintf(v->s, sizeof v->s, "%s", linhas[l.tex]);
  v->x = x; v->y = y; v->w = (float)l.w; v->h = (float)l.h; v->area = areaAgora;
}

// --- o video que toca -----------------------------------------------------------------------
static LtpInfo info;
static LtItem video, seguir[24];
static int nSeguir, tocando = 1;
static double posicao = 432.0;
const LtpInfo *legacytube_info(void) { return &info; }
const LtItem *legacytube_item_atual(void) { return &video; }
void player_toast_ex(const char *t, unsigned ms, const char *i, int tom) {}
int legacytube_tocando(void) { return tocando; }
int legacytube_escolha_itag(void) { return 0; }
int legacytube_estado_slot(int s) { return LT_PRONTO; }
int legacytube_trocar(int i, const char *a) { return 1; }
int legacytube_trocando(void) { return 0; }
int legacytube_trecho_proximo(double p, double j, LtTrecho *t) { memset(t, 0, sizeof *t); t->ini = p + 40; t->fim = p + 80; return 1; }
void legacytube_relacionados_garantir(const char *id) {}
struct LtBib *legacytube_bib(void) { return NULL; }
void legacytube_bib_gravar(void) {}
int legacytubeui_a_seguir(LtItem *v, int max) { int n = nSeguir < max ? nSeguir : max; memcpy(v, seguir, sizeof *v * (size_t)n); return n; }
int legacytubeui_tocar_item(const LtItem *it) { return 1; }
int ltbib_depois_tem(const LtBib *b, const char *id) { return 0; }
int ltbib_depois_alternar(LtBib *b, int tipo, const LtItem *it, long long agora) { return 1; }
int ltbib_sub_tem(const LtBib *b, const char *u) { return 0; }
int ltbib_sub_alternar(LtBib *b, const char *u, const char *n, const char *a) { return 1; }
void ytconta_inscricao(const char *u, const char *n, const char *a, int s) {}
void ltcom_video(const char *id) {}
void ltcom_estado(LtcEstado *e) { memset(e, 0, sizeof *e); e->estado = LTCOM_PRONTO; }
void ltcom_mais(void) {}
const LtpComent *ltcom_item(int i) { return NULL; }
char *rede_baixar(const char *u, int s) { return NULL; }
double video_pos(void) { return posicao; }
double video_duracao(void) { return 4365.0; }
void video_buscar(double p) {}
int video_n_legenda(void) { return 0; }
const VideoFaixa *video_legenda(int i) { return NULL; }
int video_legenda_atual(void) { return -1; }
void video_escolher_legenda(int i) {}
int video_velocidade_suportada(void) { return 1; }
void video_velocidade(int c) {}
int video_velocidade_atual(void) { return 100; }

// --- o resto do app -------------------------------------------------------------------------
const char *i18n(const char *s) { return s; }
int ajustes_lt_dislike(void) { return 0; }
int ajustes_lt_fraco(void) { return 0; }
int pa_nivel(void) { return PA_PARADO; }
float pa_saida(float t) { return t < 0 ? 0 : t > 1 ? 1 : t; }
void pausao_activity(void) {}
int player_mini_pagina_ativo(void) { return 0; }
void player_toast(const char *s, unsigned ms) {}
void ilha_avisar(const char *chave, int tipo, const char *icone, const char *texto, unsigned ms, int tecla) {}
int seekr_estado(void) { return 0; }
GLuint tex_obter_larg(const char *c, float w) { return 0; }
float tex_aspecto(const char *c) { return 0; }
void plrui_decimal(char *s) {}
void plrui_tempo(char *b, size_t n, double t) { int s = (int)t; if (s >= 3600) snprintf(b, n, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60); else snprintf(b, n, "%d:%02d", s / 60, s % 60); }
int ponteiro_ativo(void) { return 0; }
void ponteiro_camada(void) {}
void ponteiro_alvo(float x, float y, float w, float h, PonteiroFn f, PonteiroFn at, int a, int b) {}
void ponteiro_alvo_faixa(float x, float y, float w, float h, float y0, float y1, PonteiroFn f, PonteiroFn at, int a, int b) {}
void ponteiro_rolagem(PonteiroRolagemFn f) {}

// --- apoio ------------------------------------------------------------------------------------
static void quadro(void) { nVisto = nRec = areaAgora = 0; ltmenu_atualizar(0.016f, 0); ltmenu_desenhar(0); }
static void tecla(SDL_Keycode k) {
  SDL_Event e; memset(&e, 0, sizeof e);
  e.type = SDL_KEYDOWN; e.key.type = SDL_KEYDOWN; e.key.keysym.sym = k;
  ltmenu_evento(&e); quadro();
}
// Aparece dentro da area recortada do conteudo?
static int naVista(const char *s) {
  for (int i = 0; i < nVisto; i++)
    if (visto[i].area == 2 && !strcmp(visto[i].s, s)) return visto[i].y >= rec[1].y - 1 && visto[i].y + visto[i].h <= rec[1].y + rec[1].h + 1;
  return 0;
}
// O cartao troca o nome comprido pelo curto quando nao cabe.
static int cartoesNaVista(void) { return naVista("Assistir depois") || naVista("Ver depois"); }
static int utf8Inteiro(const char *s) {
  while (*s) {
    unsigned char c = (unsigned char)*s; int n = c < 0x80 ? 1 : c >= 0xF0 ? 4 : c >= 0xE0 ? 3 : c >= 0xC0 ? 2 : 0;
    if (!n) return 0;
    for (int i = 1; i < n; i++) if (((unsigned char)s[i] & 0xC0) != 0x80) return 0;
    s += n;
  }
  return 1;
}

// --- as provas --------------------------------------------------------------------------------
static void cabecalho(const char *onde) {
  for (int aba = 0; aba < 8; aba++) {
    int n = 0;
    ltmenu_abrir_em(aba); quadro();
    PROVA(nRec == 2, "%s, aba %d: %d areas", onde, aba, nRec);
    for (int i = 0; i < nVisto; i++) {
      const Visto *a = &visto[i];
      if (a->area) continue;
      n++;
      PROVA(a->y + a->h <= rec[0].y + 8.0f, "%s, aba %d: \"%s\" (y %.0f..%.0f) em cima das abas (%.0f)", onde, aba, a->s, a->y, a->y + a->h, rec[0].y + 8.0f);
      PROVA(a->x >= folha.x && a->x + a->w <= folha.x + folha.w, "%s, aba %d: \"%s\" sai da folha", onde, aba, a->s);
      for (int j = 0; j < i; j++) {
        const Visto *b = &visto[j];
        if (b->area || !b->s[0] || !a->s[0]) continue;
        PROVA(a->x >= b->x + b->w - 1 || b->x >= a->x + a->w - 1 || a->y >= b->y + b->h - 1 || b->y >= a->y + a->h - 1,
              "%s, aba %d: \"%s\" em cima de \"%s\"", onde, aba, a->s, b->s);
      }
    }
    PROVA(n >= 3, "%s, aba %d: cabecalho com %d textos", onde, aba, n);
    ltmenu_fechar(); quadro();
  }
}

static void titulos(const char *onde) {
  int achou = 0;
  ltmenu_abrir_em(5); quadro();
  for (int i = 0; i < nVisto; i++) {
    const char *s = visto[i].s;
    size_t k = strlen(s);
    if (visto[i].area != 2) continue;
    for (int t = 0; t < nSeguir; t++) {
      if (strncmp(s, seguir[t].titulo, 24)) continue;
      achou++;
      PROVA(utf8Inteiro(s), "%s: titulo %d com uma letra partida", onde, t);
      PROVA(!strcmp(s, seguir[t].titulo) || (k > 3 && !strcmp(s + k - 3, "\xe2\x80\xa6")), "%s: titulo %d para no meio sem reticencias: \"%s\"", onde, t, s);
    }
  }
  PROVA(achou >= 2, "%s: %d titulos a vista", onde, achou);
  ltmenu_fechar(); quadro();
}

// BAIXO ate o fim e CIMA ate o comeco: toda linha da descricao passa pela vista.
#define NLIN 90
static void descricao(const char *onde) {
  char l[40]; int vistas[NLIN] = { 0 }, faltam = 0, passos = 0;
  ltmenu_abrir_em(7); quadro();
  tecla(SDLK_DOWN);
  PROVA(naVista("linha 000 da descricao"), "%s: BAIXO chega na descricao pelo comeco", onde);
  for (; passos < 80; passos++) {
    for (int i = 0; i < NLIN; i++) { snprintf(l, sizeof l, "linha %03d da descricao", i); vistas[i] |= naVista(l); }
    if (vistas[NLIN - 1]) break;
    tecla(SDLK_DOWN);
  }
  for (int i = 0; i < NLIN; i++) faltam += !vistas[i];
  PROVA(!faltam, "%s: %d de %d linhas da descricao nunca aparecem com o controle", onde, faltam, NLIN);
  tecla(SDLK_DOWN); tecla(SDLK_DOWN);
  snprintf(l, sizeof l, "linha %03d da descricao", NLIN - 1);
  PROVA(naVista(l), "%s: no fim, BAIXO fica no fim", onde);
  for (passos = 0; passos < 80 && !naVista("linha 000 da descricao"); passos++) tecla(SDLK_UP);
  PROVA(passos > 3 && passos < 80, "%s: CIMA volta ao comeco lendo (%d passos)", onde, passos);
  tecla(SDLK_UP);
  if (!cartoesNaVista()) tecla(SDLK_UP);   // faltava o cabecalho da descricao
  PROVA(cartoesNaVista(), "%s: e depois sai para os cartoes", onde);
  // Sair e voltar a aba comeca do comeco; outro video tambem.
  tecla(SDLK_DOWN); tecla(SDLK_DOWN); tecla(SDLK_DOWN);
  PROVA(!naVista("linha 000 da descricao"), "%s: rolou", onde);
  snprintf(video.id, sizeof video.id, "outrovideo1"); quadro();
  PROVA(naVista("linha 000 da descricao"), "%s: o video seguinte comeca do comeco", onde);
  snprintf(video.id, sizeof video.id, "abcdefghijk"); quadro();
  ltmenu_fechar(); quadro();
}
static void descricaoCurta(const char *onde) {
  ltmenu_abrir_em(7); quadro();
  tecla(SDLK_DOWN); tecla(SDLK_UP); tecla(SDLK_LEFT);
  PROVA(cartoesNaVista() && naVista("so uma linha"), "%s: descricao curta cabe inteira", onde);
  tecla(SDLK_UP);   // da primeira fileira, CIMA sobe para as abas
  tecla(SDLK_LEFT);
  PROVA(!naVista("so uma linha"), "%s: CIMA saiu da descricao curta num passo so", onde);
  ltmenu_fechar(); quadro();
}

// A tecla Menu na tela cheia: o menu aberto a ve primeiro, senao vale a regra do player.
static int ehCanal(void) { return 0; }
static void esconderControles(void) {}
static void teclaMenuNoPlayer(int repete) {
  SDL_Event ev, *e = &ev; SDL_Keycode k = SDLK_F10;
  memset(&ev, 0, sizeof ev);
  ev.type = SDL_KEYDOWN; ev.key.type = SDL_KEYDOWN; ev.key.keysym.sym = k; ev.key.repeat = repete != 0;
  if (ltmenu_evento(e)) return;
#include "tecla_player.inc"
}
// A faixa do video no canto, a funcao de verdade: Menu foca os botoes, e Menu outra vez solta.
static int mini = 1, miniGuia, miniPagina, miniVideo = 1, soAudio, miniFocoBtn = -1;
static SDL_Keycode miniEngolirUp;
static void miniAcao(int i) { (void)i; }
#include "faixa_player.inc"
static int teclaNaFaixa(int tipo, int repete) {
  SDL_Event ev;
  memset(&ev, 0, sizeof ev);
  ev.type = (Uint32)tipo; ev.key.type = (Uint32)tipo; ev.key.keysym.sym = SDLK_F10; ev.key.repeat = repete != 0;
  return player_mini_tecla(&ev);
}
static void faixaSegurada(void) {
  for (int volta = 0; volta < 2; volta++) {   // segurada para focar, depois segurada para soltar
    int trocas = 0, vazou = 0, antes = miniFocoBtn;
    for (int i = 0; i < 21; i++) {
      if (!teclaNaFaixa(SDL_KEYDOWN, i) && !volta) vazou++;
      if (miniFocoBtn != antes) { trocas++; antes = miniFocoBtn; }
    }
    PROVA(trocas == 1 && (miniFocoBtn >= 0) == !volta && !vazou,
          "Menu segurado na faixa: o foco mudou %d vez(es), ficou %d, %d tecla(s) foram para a pagina", trocas, miniFocoBtn, vazou);
    PROVA(teclaNaFaixa(SDL_KEYUP, 0), "soltar a tecla na faixa foi para a pagina");
  }
}
static void menuSegurado(void) {
  int trocas = 0, antes;
  if (ltmenu_aberto()) ltmenu_fechar();
  for (int volta = 0; volta < 2; volta++) {   // segurada para abrir, depois segurada para fechar
    antes = ltmenu_aberto(); trocas = 0;
    for (int i = 0; i < 21; i++) { teclaMenuNoPlayer(i); if (ltmenu_aberto() != antes) { trocas++; antes = ltmenu_aberto(); } }
    PROVA(trocas == 1 && ltmenu_aberto() == !volta, "Menu segurado: o menu mudou %d vez(es) e ficou %s", trocas, ltmenu_aberto() ? "aberto" : "fechado");
  }
}

int main(void) {
  static const struct { const char *n; int w, h, mobile; } T[] = {
    { "TV", 1920, 1080, 0 }, { "carro", 1024, 600, 1 }, { "tablet deitado", 1440, 1080, 1 }, { "tablet em pe", 768, 1024, 1 },
    { "celular em pe", 1080, 2340, 1 }, { "celular pequeno", 320, 568, 1 }, { "celular deitado", 2340, 1080, 1 },
    { "celular 18:9 deitado com a barra", 2110, 1080, 1 }, { "celular 18:9 deitado", 2160, 1080, 1 }, { "celular 16:9 deitado", 1920, 1080, 1 } };
  static const float E[] = { 0.85f, 1.0f, 1.15f, 1.3f };
  static const char *TIT[] = {
    "\xd0\x9e\xd1\x87\xd0\xb5\xd0\xbd\xd1\x8c \xd0\xb4\xd0\xbb\xd0\xb8\xd0\xbd\xd0\xbd\xd0\xbe\xd0\xb5 \xd0\xbd\xd0\xb0\xd0\xb7\xd0\xb2\xd0\xb0\xd0\xbd\xd0\xb8\xd0\xb5 \xd0\xb2\xd0\xb8\xd0\xb4\xd0\xb5\xd0\xbe, \xd0\xba\xd0\xbe\xd1\x82\xd0\xbe\xd1\x80\xd0\xbe\xd0\xb5 \xd0\xbd\xd0\xb5 \xd0\xbf\xd0\xbe\xd0\xbc\xd0\xb5\xd1\x89\xd0\xb0\xd0\xbb\xd0\xbe\xd1\x81\xd1\x8c \xd1\x86\xd0\xb5\xd0\xbb\xd0\xb8\xd0\xba\xd0\xbe\xd0\xbc \xd0\xb2 \xd1\x81\xd1\x82\xd1\x80\xd0\xbe\xd0\xba\xd1\x83",
    "\xe6\x97\xa5\xe6\x9c\xac\xe8\xaa\x9e\xe3\x81\xae\xe3\x81\xa8\xe3\x81\xa6\xe3\x82\x82\xe9\x95\xb7\xe3\x81\x84\xe9\xa1\x8c\xe5\x90\x8d\xe3\x81\x8c\xe9\x80\x94\xe4\xb8\xad\xe3\x81\xa7\xe5\x88\x87\xe3\x82\x8c\xe3\x81\xa6\xe3\x81\x97\xe3\x81\xbe\xe3\x81\x84\xe4\xbd\x95\xe3\x81\xae\xe5\x8b\x95\xe7\x94\xbb\xe3\x81\xa0\xe3\x81\x8b\xe5\x88\x86\xe3\x81\x8b\xe3\x82\x89\xe3\x81\xaa\xe3\x81\x8f\xe3\x81\xaa\xe3\x82\x8b\xe5\x95\x8f\xe9\xa1\x8c",
    "A plain English title that fits" };
  static char longa[NLIN * 30];
  snprintf(video.id, sizeof video.id, "abcdefghijk");
  snprintf(video.titulo, sizeof video.titulo, "A rather long title for a video about a machine that nobody has repaired since it was built");
  snprintf(video.canal, sizeof video.canal, "The Machine Channel"); snprintf(video.canalUrl, sizeof video.canalUrl, "https://example.org/c");
  video.duracao = 4365; video.views = 1234567;
  info.views = 1234567; info.likes = 45678; info.inscritos = 99000; info.nc = 3;
  info.c[1].t = 400; info.c[2].t = 900;
  snprintf(info.c[0].nome, sizeof info.c[0].nome, "Intro"); snprintf(info.c[1].nome, sizeof info.c[1].nome, "The second chapter has a long name too"); snprintf(info.c[2].nome, sizeof info.c[2].nome, "End");
  for (int i = 0; i < 3; i++) { snprintf(seguir[i].id, sizeof seguir[i].id, "seguinte%d", i); snprintf(seguir[i].titulo, sizeof seguir[i].titulo, "%s", TIT[i]); snprintf(seguir[i].canal, sizeof seguir[i].canal, "Channel %d", i); seguir[i].duracao = 300; }
  nSeguir = 3;
  for (int i = 0; i < NLIN; i++) snprintf(longa + strlen(longa), sizeof longa - strlen(longa), "linha %03d da descricao\n", i);
  for (size_t t = 0; t < sizeof T / sizeof *T; t++)
    for (size_t e = 0; e < sizeof E / sizeof *E; e++) {
      char onde[80];
      snprintf(onde, sizeof onde, "%s, texto %d%%", T[t].n, (int)(E[e] * 100 + 0.5f));
      layout_modo_definir(T[t].mobile); layout_tela_definir(T[t].w, T[t].h); escTxt = E[e];
      cabecalho(onde); titulos(onde);
      snprintf(info.descricao, sizeof info.descricao, "%s", longa); descricao(onde);
      snprintf(info.descricao, sizeof info.descricao, "so uma linha"); descricaoCurta(onde);
    }
  menuSegurado();
  faixaSegurada();
  printf("ltmenu: %d provas, %d falhas\n", provas, falhas);
  return falhas ? 1 : 0;
}
