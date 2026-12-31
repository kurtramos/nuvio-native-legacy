// Ver texto_cru.sh.
#include <SDL2/SDL.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include "ajustes.h"
#include "gfx.h"
#include "idioma.h"
#include "idiomacod.h"
#include "layout.h"
#include "legenda.h"
#include "legfontes.h"
#include "listas.h"
#include "ponteiro.h"
#include "text.h"
#include "video.h"

static int falhas, provas, lingua = IDIOMA_EN;
int ajustes_idioma(void) { return lingua; }
int ajustes_idioma_ingles(void) { return lingua == IDIOMA_EN; }

// --- o que foi para a tela ---------------------------------------------------------
static char tela[4096];
static TxtLinha medida(const char *s) { TxtLinha l; memset(&l, 0, sizeof l); l.w = (int)strlen(s) * 10; l.h = 24; return l; }
static TxtLinha poe(const char *s) { size_t n = strlen(tela); snprintf(tela + n, sizeof tela - n, "%s|", s); return medida(s); }
TxtLinha txt_linha(TxtEstilo e, const char *s, int r, int g, int b, int a) { return poe(i18n(s)); }
TxtLinha txt_linha_cru(TxtEstilo e, const char *s, int r, int g, int b, int a) { return poe(s); }
TxtLinha txt_linha_corta(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { return poe(i18n(s)); }
TxtLinha txt_linha_corta_cru(TxtEstilo e, const char *s, int r, int g, int b, int a, float w) { return poe(s); }
// 1e9 = so para medir (a quebra da legenda).
TxtLinha txt_linha_corta_enfase(TxtEstilo e, const char *s, int r, int g, int b, int a, float w, TxtFamilia f, int enf) { return w > 1e8f ? medida(i18n(s)) : poe(i18n(s)); }
TxtLinha txt_linha_corta_enfase_cru(TxtEstilo e, const char *s, int r, int g, int b, int a, float w, TxtFamilia f, int enf) { return w > 1e8f ? medida(s) : poe(s); }
int txt_largura(TxtEstilo e, const char *s) { return medida(i18n(s)).w; }
int txt_largura_familia(TxtEstilo e, const char *s, TxtFamilia f) { return medida(s).w; }
TxtFamilia txt_fonte_interface(void) { return TXT_FAMILIA_INTER; }
int txt_bidi_legenda(TxtFamilia f, TxtEstilo e, const char *in, char *out, size_t n) { return 0; }
float txt_bloco(TxtEstilo e, const char *s, int r, int g, int b, float x, float y, float larg, float leading, float a, int linhas) { poe(i18n(s)); return 24.0f; }
void txt_desenhar_alpha(TxtLinha l, float x, float y, float a) {}
const char *legfontes_caminho(int slot) { return NULL; }
unsigned ajustes_leg_borda_cor(int c, int b) { return 0; }
int ajustes_leg2_fonte_principal(void) { return 0; }
void gfx_cor(GfxRect r, float raio, float cr, float cg, float cb, float ca) {}
void gfx_icone(GfxRect r, const char *n, float cr, float cg, float cb, float ca) {}
void gfx_chrome(GfxRect r, float raio, float a) {}
void gfx_recorte(float x, float y, float w, float h) {}
void gfx_sem_recorte(void) {}
static void alvoToque(GfxRect r, PonteiroFn f, PonteiroFn a, int x, int y) {}
static void toqueSugestao(int a, int b) {}
static float x0Conteudo(void) { return 100.0f; }
static float xDirConteudo(void) { return 1800.0f; }

#define SP_TINTA 243, 242, 239
#define SP_PAD 48.0f
#define SP_INTERNO 600.0f
#define SP_LINHA_X 0.0f
#define SP_LINHA_W 1.0f
#define SP_SECAO_TXT 20.0f
#define SP_SECAO_AR 22.0f
#define SP_SECAO_AR1 6.0f
#define TINTA_FOCO 0x12, 0x13, 0x16
static char consultaRealce[80]; static size_t realceDesde;
static VideoLegendaEstilo legEstilo;
const VideoLegendaEstilo *player_leg_estilo_efetivo(void) { return &legEstilo; }
int ajustes_legenda_estilo_ligado(void) { return 1; }
static char sugV[8][96]; static int sugN, sugFoco = -1;
#include "cru.inc"

static void confere(int linha, const char *oque, const char *saiu, const char *era) {
  provas++;
  if (!strcmp(saiu, era)) return;
  falhas++; printf("FALHOU (linha %d) %s: saiu \"%s\", era \"%s\"\n", linha, oque, saiu, era);
}
#define CONFERE(oque, saiu, era) confere(__LINE__, oque, saiu, era)
// O texto do guia que a busca `q` realca, sem os cortes entre os pedacos.
static const char *realce(const char *q, const char *texto) {
  static char junto[600]; size_t k = 0;
  tela[0] = 0; snprintf(consultaRealce, sizeof consultaRealce, "%s", q);
  textoRealce(texto, TXT_AJ_ESTADO, TXT_AJ_16B, 0, 0, 5000.0f, 25.0f, 3, 1, 1);
  for (const char *p = tela; *p && k + 1 < sizeof junto; p++) if (*p != '|') junto[k++] = *p;
  junto[k] = 0;
  return junto;
}
static const char *fala(const char *s, int segunda) {
  LegendaCue c; LegBloco bl; Leg2Linha ln[4];
  memset(&c, 0, sizeof c); snprintf(c.texto, sizeof c.texto, "%s", s);
  tela[0] = 0; legEstilo.borda = 0;
  if (segunda) quebrar(&c, &legEstilo, TXT_LEG_100, 255, 255, 255, 0, 0, 1660.0f, ln, 4);
  else montarBloco(&c, TXT_LEG_100, 255, 255, 255, &bl, 1660.0f);
  return tela;
}

static char doOutroFio[64];
static void *outroFio(void *u) { snprintf(doOutroFio, sizeof doOutroFio, "%s", i18n("Esportes")); return u; }

int main(void) {
  // O teste so prova algo se estas palavras forem mesmo chaves da tabela.
  static const char *const CHAVE[] = { "Agora", "TIME", "LOCAL", "qua", "ter", "qui", "amor", "sex" };
  for (size_t i = 0; i < sizeof CHAVE / sizeof *CHAVE; i++) { provas++; if (!strcmp(i18n(CHAVE[i]), CHAVE[i])) { falhas++; printf("\"%s\" ja nao e uma chave: troque a palavra do teste\n", CHAVE[i]); } }
  // A busca do guia, com o texto ja em ingles.
  CONFERE("guia, qua", realce("qua", "By quality: sources are grouped"), "Byquality:sourcesaregrouped");
  CONFERE("guia, ter", realce("ter", "A bigger poster"), "Abiggerposter");
  CONFERE("guia, qui", realce("qui", "Quick code"), "Quickcode");
  CONFERE("guia, por", realce("por", "An IPTV portal"), "AnIPTVportal");
  lingua = IDIOMA_FR;
  CONFERE("guia em frances", realce("trakt", "Montre ce qui se dit sur Trakt"), "MontrecequiseditsurTrakt");
  lingua = IDIOMA_EN;
  // A fala da legenda, a principal e a segunda.
  for (int s = 0; s < 2; s++) {
    CONFERE("legenda", fala("Agora", s), "Agora|");
    CONFERE("legenda", fala("TIME", s), "TIME|");
    CONFERE("legenda em duas linhas", fala("LOCAL\nAgora", s), "LOCAL|Agora|");
  }
  // As sugestoes da busca do LegacyTube.
  sugN = 3; snprintf(sugV[0], sizeof sugV[0], "amor"); snprintf(sugV[1], sizeof sugV[1], "sex"); snprintf(sugV[2], sizeof sugV[2], "guerra"); sugFoco = 1;
  tela[0] = 0; desenharSugestoes();
  CONFERE("sugestoes", strchr(tela, '|') ? strchr(tela, '|') + 1 : tela, "amor|sex|guerra|");   // a primeira e o rotulo
  // O guia: o grupo da lista fica como veio, a secao do app se traduz.
  CONFERE("grupo da lista", catRotulo("LOCAL"), "LOCAL");
  CONFERE("secao do app", catRotulo("Esportes"), "Sports");
  tela[0] = 0; blocoCru(TXT_AJ_ESTADO, "TIME", 0, 0, 0, 0, 0, 100.0f, 20.0f, 1, 1);
  CONFERE("canal em bloco", tela, "TIME|");
  CONFERE("a traducao volta depois do bloco", i18n("Esportes"), "Sports");
  // A pausa vale so no fio que a pediu: outro fio que monte um texto nesse instante o traduz.
  { pthread_t t;
    i18n_pausar(1);
    CONFERE("com a pausa", i18n("Esportes"), "Esportes");
    if (!pthread_create(&t, NULL, outroFio, NULL)) pthread_join(t, NULL);
    i18n_pausar(0);
    CONFERE("outro fio durante a pausa", doOutroFio, "Sports"); }
  // As listas: a de uma pessoa fica como veio, o estado do Simkl se traduz.
  { static LstLista l;
    l.fonte = LST_TRAKT; snprintf(l.titulo, sizeof l.titulo, "Agora");
    CONFERE("lista da pessoa", nomeLista(&l), "Agora");
    l.fonte = LST_SIMKL; snprintf(l.titulo, sizeof l.titulo, "Assistindo");
    provas++; if (!strcmp(nomeLista(&l), "Assistindo")) { falhas++; printf("FALHOU: o estado do Simkl ficou em portugues\n"); } }
  printf("texto cru: %d provas, %d falhas\n", provas, falhas);
  return falhas != 0;
}
