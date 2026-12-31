// UM PADRAO QUE MUDOU NAO VOLTA (tests/ajustes_copias.sh). Os 5 s de "Esperar os add-ons" e o
// "Parar" do LegacyTube eram padrao ate a 2.0.9.104; a troca unica vale tambem nas copias.
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "js.h"
#include "jsw.h"
#include "sairmodo.h"
#include "legopacidade.h"

enum { AJ_FONTE_PRAZO, AJ_SAIR_LT, AJ_OUTRO, AJ_COLECAO_EXIBICAO, AJ_FOCO_TRAILER, AJ_FONTE_UI,
       // Os que a 2.1 converte ao ler uma copia antiga.
       AJ_AMIGOS_ESTILO, AJ_ESCALA_TEXTO, AJ_GUIA_PREVIA_SOM, AJ_IDIOMA, AJ_LEG2_OPACIDADE, AJ_PAGINA_ESTILO,
       AJ_TEMA, AJ_VIDRO, AJ_VIDRO_CONTORNO, AJ_TMDB_POSTER, AJ_TAMANHO_UI, AJ_N };
enum { AJ_TEMA_SEGURO = 99, ESCALA_TEXTO_VERSAO = 1, TAMANHO_UI_VERSAO = 2, IDIOMA_CA = 31, IDIOMA_N = 34 };
static const char *const CHAVE[AJ_N] = { "fonteEsperaLocal", "sairLegacyTubeLocal", "outroLocal",
                                         "colecaoLocal", "focoTrailer", "fonteUi",
                                         "friendsRowStyle", "escalaTextoLocal", "guiaPreviaSomLocal", "idioma",
                                         "legenda2OpacidadeV2Local", "paginaEstiloV2Local", "tema", "vidroLocal", "vidroContornoLocal", "tmdbPosterLocal", "tamanhoUiLocal" };
enum { VT_LAY_AUTO, VT_LAY_N = 4, AJLOG_CENTRAL = 1 };
#define AJ_COM_ORIGEM(o, x) do { x; } while (0)
static int valor[AJ_N], edPerfil, bibliotecaFonteEscolhida, gravou;
static const int valorPadrao[AJ_N];
static int herdPerfil = -1, herdadoBase[AJ_N]; static char herdado[AJ_N];
static int tamanhoUiModoDe(int versao, int v) { (void)versao; return v; }
static int layout_tv_ativo(void) { return 0; }
static int amigosEstiloMigrar(int v) { return v; }
static int dePerfil(int op) { return op != AJ_FONTE_PRAZO && op != AJ_FONTE_UI; }
static int limita(int op, int v) { (void)op; return v < 0 ? 0 : op == AJ_IDIOMA ? (v > IDIOMA_N ? IDIOMA_N : v) : v > 9 ? 9 : v; }
static int perfis_ativo(void) { return 1; }
static int focoTrailerMigrar(int v) { return v; }
static int lsLeva(int op) { return op != AJ_FONTE_UI; }
static int soNaTv(int op) { return op == AJ_FONTE_PRAZO; }
static int ajusteAparelho(int op) { return op != AJ_FONTE_UI; }
static int ajFonte(int op) { return op == AJ_FONTE_UI; }
static int ajFonteBase(int op) { (void)op; return 3; }
static int ajLegendaPrincipal(int op) { (void)op; return 0; }
static int ajLegendaDefinir(int op, int v) { valor[op] = v; return 1; }
static void ajFonteInterfaceAplicar(void) {}
static void reaplicarEfeitosPerfil(void) {}
static int gravar(void) { return ++gravou; }
static unsigned long long legasync_hash(unsigned long long h, const char *s) {
  for (; *s; s++) h = (h ^ (unsigned char)*s) * 1099511628211ULL;
  return h * 31 + 7;
}
static char arqNome[4][40], *arqTexto[4];
static int arq(const char *nome) {
  for (int i = 0; i < 4; i++) if (!strcmp(arqNome[i], nome)) return i;
  for (int i = 0; i < 4; i++) if (!arqNome[i][0]) { snprintf(arqNome[i], sizeof arqNome[i], "%s", nome); return i; }
  abort();
}
static char *dados_ler(const char *nome) { char *t = arqTexto[arq(nome)]; return t ? strdup(t) : NULL; }
static int dados_gravar(const char *nome, const char *t) {
  int i = arq(nome); free(arqTexto[i]); arqTexto[i] = strdup(t); return 1;
}
#include "ajustes.inc"

static int erros;
#define CONFERE(cond) do { if (!(cond)) { printf("FALHOU (linha %d): %s\n", __LINE__, #cond); erros++; } } while (0)

static void tvNova(int espera, int sair) { memset(valor, 0, sizeof valor); valor[AJ_FONTE_PRAZO] = espera; valor[AJ_SAIR_LT] = sair; }
static void perfil(int n, int *sair, int *outro) {
  int v[AJ_N]; char tem[AJ_N];
  memcpy(v, valor, sizeof v);
  assert(perfilLerVetor(n, v, tem));
  *sair = tem[AJ_SAIR_LT] ? v[AJ_SAIR_LT] : -1;
  *outro = tem[AJ_OUTRO] ? v[AJ_OUTRO] : -1;
}
static int doAparelho(const char *copia, int lsAj) { return aplicarValores(copia, copia + strlen(copia), lsAj); }

int main(void) {
  int sair, outro;
  // 1. O ARQUIVO DE CADA PERFIL. O da versao anterior nao tem marca: "Parar" vira Mini player.
  tvNova(0, SAIR_MINI);
  dados_gravar("ajustes-p2.txt", "bibliotecaFonteEscolhidaLocal 0\nsairLegacyTubeLocal 3\noutroLocal 3\n");
  perfil(2, &sair, &outro);
  CONFERE(sair == SAIR_MINI && outro == 3);
  dados_gravar("ajustes-p2.txt", "sairLegacyTubeLocal 1\noutroLocal 2\n");   // o que nao era o padrao fica
  perfil(2, &sair, &outro);
  CONFERE(sair == 1 && outro == 2);
  valor[AJ_SAIR_LT] = SAIR_PARAR;                                             // escolhido nesta versao
  assert(perfilGravarVetor(3, valor));
  perfil(3, &sair, &outro);
  CONFERE(sair == SAIR_PARAR);

  // 2. A LEGASYNC. O texto de outra TV com a versao anterior, e o de uma com esta.
  tvNova(0, SAIR_MINI);
  CONFERE(ajustes_legasync_aplicar("fonteEsperaLocal 2\nsairLegacyTubeLocal 3\noutroLocal 4\n") == 1);
  CONFERE(valor[AJ_FONTE_PRAZO] == 0 && valor[AJ_SAIR_LT] == SAIR_MINI && valor[AJ_OUTRO] == 4);
  tvNova(3, 1);                                                               // 8 s e "so o som", desta TV
  CONFERE(ajustes_legasync_aplicar("fonteEsperaLocal 2\nsairLegacyTubeLocal 3\n") == 0);
  CONFERE(valor[AJ_FONTE_PRAZO] == 3 && valor[AJ_SAIR_LT] == 1);              // o padrao antigo nao os troca
  CONFERE(ajustes_legasync_aplicar("fonteEsperaLocal 4\nsairLegacyTubeLocal 0\n") == 2);
  CONFERE(valor[AJ_FONTE_PRAZO] == 4 && valor[AJ_SAIR_LT] == 0);              // uma escolha de la, sim
  tvNova(2, SAIR_PARAR);                                                      // os dois escolhidos depois da troca
  CONFERE(ajustes_legasync_aplicar("fonteEsperaLocal 2\nsairLegacyTubeLocal 3\n") == 0);
  CONFERE(valor[AJ_FONTE_PRAZO] == 2 && valor[AJ_SAIR_LT] == SAIR_PARAR);
  char *t = ajustes_legasync_texto();
  tvNova(0, SAIR_MINI);
  CONFERE(t && ajustes_legasync_aplicar(t) == 2);                             // escolhidos na outra TV: vem
  CONFERE(valor[AJ_FONTE_PRAZO] == 2 && valor[AJ_SAIR_LT] == SAIR_PARAR);
  free(t);
  // O formato do texto conta como versao nova, nao como mudanca da pessoa.
  { unsigned long long chaves, meu, semMarcas = 0;
    ajustes_legasync_impressoes(&chaves, &meu);
    for (int op = 0; op < AJ_N; op++) if (lsLeva(op)) semMarcas = legasync_hash(semMarcas, CHAVE[op]);
    CONFERE(chaves != semMarcas); }

  // 3. A COPIA DESTE APARELHO NA CONTA, a que volta na primeira abertura depois de atualizar.
  tvNova(0, SAIR_MINI);
  CONFERE(doAparelho("{\"values\":{\"c_fonteEsperaLocal\":2,\"c_sairLegacyTubeLocal\":3,\"c_outroLocal\":5}}", 0) == 1);
  CONFERE(valor[AJ_FONTE_PRAZO] == 0 && valor[AJ_SAIR_LT] == SAIR_MINI && valor[AJ_OUTRO] == 5);
  tvNova(3, 1);                                                               // o perfil 2, com a copia dele de antes
  CONFERE(doAparelho("{\"values\":{\"c_fonteEsperaLocal\":2,\"c_sairLegacyTubeLocal\":3}}", 0) == 0);
  CONFERE(valor[AJ_FONTE_PRAZO] == 3 && valor[AJ_SAIR_LT] == 1);
  tvNova(2, SAIR_PARAR);
  char *c = ajustesDeviceSnapshot();
  CONFERE(c && doAparelho(c, 0) == 0);
  tvNova(0, SAIR_MINI);
  CONFERE(doAparelho(c, 0) == 2 && valor[AJ_FONTE_PRAZO] == 2 && valor[AJ_SAIR_LT] == SAIR_PARAR);
  tvNova(0, SAIR_MINI);
  CONFERE(doAparelho(c, 1) == 0);                                             // com a LegaSync vale a copia dela
  free(c);

  // 4. O IDIOMA. A 2.1 pos o Catala antes do Filipino e do Coreano: a copia de antes dela (com a
  // marca do Legacy+ e sem a da lista) sobe um; a de agora e a dos outros idiomas ficam.
  #define COPIA_IDIOMA(antes, n) doAparelho("{\"values\":{" antes "\"c_idioma\":" #n "}}", 0)
  #define LEGACY "\"c_fonteEsperaVersaoLocal\":1,"
  tvNova(0, 0); COPIA_IDIOMA(LEGACY, 32); CONFERE(valor[AJ_IDIOMA] == 33);   // Filipino: era 31, agora 32
  tvNova(0, 0); COPIA_IDIOMA(LEGACY, 33); CONFERE(valor[AJ_IDIOMA] == 34);   // Coreano
  tvNova(0, 0); COPIA_IDIOMA(LEGACY, 31); CONFERE(valor[AJ_IDIOMA] == 31);
  tvNova(0, 0); COPIA_IDIOMA(LEGACY "\"c_idiomaListaVersaoLocal\":2,", 33); CONFERE(valor[AJ_IDIOMA] == 33);
  for (int i = 0; i < 4; i++) free(arqTexto[i]);
  if (erros) { printf("ajustes_copias: %d erro(s)\n", erros); return 1; }
  printf("ajustes_copias: ok\n");
  return 0;
}
