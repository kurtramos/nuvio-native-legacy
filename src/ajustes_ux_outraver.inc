// AS OUTRAS VERSOES DO NUVIO (outraver.h): o que as linhas "Nuvio Legacy
// original" e "Nuvio Legacy do Namer" dizem, e o cartao que o OK abre: o que
// mudou, a situacao e os botoes. Incluido em ajustes.c depois do toque; o
// desenho mora em ajustes_ux_outraver_desenho.inc.
//
// NADA DISTO AVISA SOZINHO: a pagina do GitHub so e consultada com uma das
// linhas na tela ou com o cartao aberto (ovPasso). O aviso de versao nova e so
// o deste app (atualizacao.c).
#define AJ_OV(op) ((op) == AJ_OV_ESTAVEL || (op) == AJ_OV_NAMER)
static int ovFolha;                       // 0 fechado; senao OV_* + 1
#ifdef NV_ANDROID
#include "cwordem.h"
#include "outraver.h"
static void uxCancelar(void);
_Static_assert(AJ_OV_NAMER - AJ_OV_ESTAVEL == (int)OV_NAMER, "as linhas seguem a ordem de OV_*");

#define OV_PASSO_ROLAR  102.0f            // tres linhas do texto por toque na seta
#define OV_DESCANSO_MS  400u

// O TEXTO JA QUEBRADO na largura do cartao, uma entrada por linha na tela.
typedef struct {
  int   ini;                              // onde comeca em ovT.txt (-1 = o endereco da pagina)
  short n;                                // quantos bytes
  char  tipo, comeco;                     // OV_L_*; 1 = a primeira linha do item (leva a bolinha)
  float y;                                // do alto do texto
} OvLinha;
static struct {
  char *txt;                              // copia do log (outraver_log)
  OvLinha *l;
  int n, cap;
  const char *p;                          // dali em diante falta quebrar; NULL = acabou
  float alt;                              // a altura do que ja foi quebrado
  int fonte, idioma;                      // para o que vale: o cartao (OV_* + 1), a lingua,
  unsigned ger;                           // a edicao do log,
  float larg, escala;                     // e a largura
} ovT;
static float ovRolar, ovAlvo, ovVel, ovMax;
static int ovFoco, ovMexeu;               // o botao em foco pelo que faz (OVB_*, 0 = Fechar); a pessoa o escolheu?
static Uint32 ovOkMs;                     // desde quando o OK descansa (ovBotoes)
static Uint32 ovVistoMs;                  // a ultima vez que uma das linhas foi desenhada

static void ovFechar(void) {
  ovFolha = 0;
  free(ovT.txt); free(ovT.l);
  memset(&ovT, 0, sizeof ovT);
}
static void ovAbrir(int op) {
  uxCancelar();
  ovFolha = op - AJ_OV_ESTAVEL + 1;
  ovRolar = ovAlvo = ovVel = ovMax = 0.0f;
  ovFoco = -1; ovMexeu = 0;
#ifdef NV_TOUCH_UI
  ajToqueLivre[AJT_FONTES] = 0;
#endif
  outraver_cartao(ovFolha - 1);
}

// Os botoes de agora, com Fechar (0) no fim, e o foco num deles: no primeiro, a
// acao, ate a pessoa escolher outro. Quando o foco muda sozinho (o download
// comecou, a lista chegou) o OK descansa um instante: quem ia apertar um botao
// nao aperta o que tomou o lugar dele.
static int ovBotoes(const OvInfo *o, int b[OV_BOTOES + 1]) {
  int n = outraver_botoes(o, b), i, tem = 0;
  b[n++] = 0;
  for (i = 0; i < n; i++) if (b[i] == ovFoco) tem = 1;
  if (!tem) ovMexeu = 0;
  if (!ovMexeu && ovFoco != b[0]) { ovFoco = b[0]; ovOkMs = SDL_GetTicks(); }
  return n;
}

static void ovEvento(SDL_Keycode k) {
  int b[OV_BOTOES + 1], n, i, p = 0;
  OvInfo o;
  if (k == SDLK_ESCAPE || k == SDLK_AC_BACK || k == SDLK_BACKSPACE || k == SDLK_DELETE) { ovFechar(); return; }
  if (k == SDLK_UP || k == SDLK_DOWN) {
    ovAlvo = anim_clamp(ovAlvo + (k == SDLK_DOWN ? OV_PASSO_ROLAR : -OV_PASSO_ROLAR), 0.0f, ovMax);
    return;
  }
  outraver_info(ovFolha - 1, &o);
  n = ovBotoes(&o, b);
  for (i = 0; i < n; i++) if (b[i] == ovFoco) p = i;
  if (k == SDLK_LEFT || k == SDLK_RIGHT) {
    p += k == SDLK_RIGHT ? 1 : -1;
    if (p >= 0 && p < n) { ovFoco = b[p]; ovMexeu = 1; }
    return;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) {
    Uint32 agora = SDL_GetTicks();
    int faz = ovFoco;
    if (agora - ovOkMs < OV_DESCANSO_MS) return;
    ovMexeu = 0; ovOkMs = agora;
    if (!faz) ovFechar(); else outraver_apertar(ovFolha - 1, faz);
  }
}

// A cada quadro dos Ajustes.
static void ovPasso(float dt, Uint32 agora) {
  outraver_passo(agora, ovVistoMs && (Uint32)(agora - ovVistoMs) < 500u, ovFolha - 1);
  if (ovFolha) ovRolar = anim_mola2_reduzida(&ovVel, ovRolar, ovAlvo, dt, NV_MOLA2_SCROLL, ajustes_animacoes_reduzidas());
}

static void ovData(long long ms, char *d, size_t n) {
  if (n) d[0] = 0;
  if (ms > 0) cwo_data_curta(ms, (long long)time(NULL) * 1000, ajustes_idioma(), 0, d, n);
}
// A versao nova como se mostra: "2.0.9", ou "2.0.9 (3 dez)" quando a instalada
// tambem e 2.0.9 e so o arquivo da pagina mudou.
static void ovNova(const OvInfo *o, char *d, size_t n) {
  char data[40] = "";
  if (o->outraBuild) ovData(o->novaMs, data, sizeof data);
  if (data[0]) snprintf(d, n, "%s (%s)", o->nova, data); else snprintf(d, n, "%s", o->nova);
}
// "2.0.7 · nova: 2.0.8", "Em dia (2.0.8)", "2.0.9.37 · beta antigo do Legacy+"
// ou so o numero.
static void ovInstalada(const OvInfo *o, char *d, size_t n) {
  char nova[80];
  ovNova(o, nova, sizeof nova);
  if (o->acao == OVA_ATUALIZAR) snprintf(d, n, i18n("%s · nova: %s"), o->instalada, nova);
  else if (o->acao == OVA_TROCAR) snprintf(d, n, i18n("%s · beta antigo do Legacy+"), o->instalada);
  else if (o->nova[0]) snprintf(d, n, i18n("Em dia (%s)"), o->instalada);
  else snprintf(d, n, "%s", o->instalada);
}

// O VALOR DA LINHA nos Ajustes. Ser desenhada e o que a faz consultar a pagina.
static const char *ovValor(int op) {
  static char b[200];
  char s[160];
  OvInfo o;
  const char *lista;
  ovVistoMs = SDL_GetTicks();
  if (!ovVistoMs) ovVistoMs = 1;
  outraver_info(op - AJ_OV_ESTAVEL, &o);
  if (o.estado == OVE_BAIXANDO) { snprintf(b, sizeof b, "%s · %d%%", i18n("Baixando"), o.pct); return b; }
  if (o.estado == OVE_CONFERINDO) return i18n("Verificando…");
  lista = o.nova[0] ? NULL : o.lista == OVC_PROCURANDO ? i18n("Procurando…") :
          o.lista == OVC_SEM_RESPOSTA ? i18n("Sem resposta") : NULL;
  if (o.instalada[0]) ovInstalada(&o, s, sizeof s);
  else if (lista) return lista;
  else snprintf(s, sizeof s, "%s", i18n("Não instalado"));
  if (!o.instalada[0] && o.nova[0]) lista = o.nova;
  if (lista) snprintf(b, sizeof b, "%s · %s", s, lista); else snprintf(b, sizeof b, "%s", s);
  return b;
}
#endif
