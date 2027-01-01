// QUANDO O PLAY COMECA (tests/playespera.sh). A escolha automatica e o codigo de src/app.c; aqui
// ficam o relogio, os add-ons, a conferencia dos links e o player.
#include <assert.h>
#include <math.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "playmotivo.h"
#include "fontefalha.h"
#include "fonteauto.h"
#include "fonteregra.h"
#include "inicio.h"

typedef uint32_t Uint32;
typedef int32_t Sint32;
typedef unsigned long fio_t;
#define pthread_t fio_t
#define NV_MEDIA_URL_MAX 256
#define DEBRID_N 4
typedef struct { int nada; } DebridContexto;
typedef struct { FonteFalhaConfig politica; uint64_t sessaoPerfil; unsigned disponiveis; } FontePreparoContexto;
typedef struct { int nada; } AddonsConsulta;
typedef struct { char rotulo[64], url[NV_MEDIA_URL_MAX], infoHash[41], cabecalhos[8]; int dolbyVision, debridServico; unsigned long long badges; char canalVariante[80]; } Stream;
typedef struct { char id[80]; char nome[140]; int altura; } GuiaVariante;
#define XT_VARIANTES_MAX 128
#define CANAL_STALKER_TENTATIVAS 3
typedef struct { char imdb[24], tipo[16]; } CatItem;
typedef struct { char provedor[64]; } FontePref;
typedef enum { ADD_PARADO, ADD_BUSCANDO, ADD_PRONTO, ADD_VAZIO } AddEstado;

// --- o mundo --------------------------------------------------------------------------------
enum { MORTO, TOCA, ABRE_E_FALHA };          // o que o link e
#define MAXL 96
typedef struct { unsigned em; int quantos, tipo; } Addon;   // em = 0: nunca responde
static Addon addon[4];
static int nAddon, respondeu[4];
static Uint32 agora;
static unsigned desdeBusca, limiteBusca;
static int buscando, prazoMs, primeira, maxTent, politica;
static Stream lista[MAXL];
static int nLista, dono[MAXL], tipo[MAXL], excl[MAXL], visto[MAXL];   // visto: a politica ja o tentou
static int tocando = -1, atualIdx = -1, comecou = -1;
static Uint32 abriuEm, erroEm, comecouEm;
static int decisoes, jobs;

static void chegam(void) {
  int faltam = 0;
  for (int a = 0; a < nAddon; a++) {
    if (respondeu[a]) continue;
    if (!addon[a].em || agora < addon[a].em) { faltam = 1; continue; }
    respondeu[a] = 1;
    for (int k = 0; k < addon[a].quantos; k++) {
      Stream *s = &lista[nLista];
      memset(s, 0, sizeof *s);
      snprintf(s->rotulo, sizeof s->rotulo, "addon %d link %d", a, k);
      snprintf(s->url, sizeof s->url, "https://a%d.invalid/%d", a, k);
      dono[nLista] = a; tipo[nLista] = addon[a].tipo; excl[nLista] = visto[nLista] = 0;
      nLista++;
    }
  }
  if (!faltam || agora >= limiteBusca) buscando = 0;
}

// --- o fio da conferencia: 1,5 s por link olhado, sobre a lista de quando comecou -------------
static void *(*fioFn)(void *);
static void *fioArg;
static Uint32 fioFim;
static int fioN;
// A ordem da tela e a dos add-ons, nao a de chegada: a q-esima das `total` primeiras.
static int naOrdem(int q, int total) {
  for (int a = 0; a < nAddon; a++) for (int i = 0; i < total; i++) if (dono[i] == a && !q--) return i;
  return -1;
}
static int custo(int max) {
  int k = 0;
  for (int q = 0; q < fioN && k < max; q++) {
    int i = naOrdem(q, fioN);
    if (!excl[i] && !visto[i]) { k++; if (tipo[i] != MORTO) break; }
  }
  return k ? k : 1;
}
static int criarFio(pthread_t *t, void *attr, void *(*fn)(void *), void *arg) {
  (void)attr; assert(!fioFn);
  *t = 1; fioFn = fn; fioArg = arg; fioN = nLista; jobs++;
  fioFim = agora + 1500u * (Uint32)custo(primeira && !politica ? 1 : 8);
  return 0;
}
#define pthread_create criarFio
#define pthread_join(t, r) assert(!fioFn)
static void fio(void) {
  if (fioFn && agora >= fioFim) { void *(*fn)(void *) = fioFn; fioFn = NULL; fn(fioArg); }
}
static int stream_primeira_boa_sessao(int n, uint64_t ses) {
  (void)ses;
  if (primeira) n = 1;
  for (int q = 0; q < fioN && n > 0; q++) {
    int i = naOrdem(q, fioN);
    if (excl[i]) continue;
    n--;
    if (tipo[i] != MORTO) return i;
    excl[i] = 1;
  }
  return -1;
}
static int stream_proxima_vod(int de) {
  for (int q = 0; q < nLista; q++) { int i = naOrdem(q, nLista); if (i != de && !excl[i]) return i; }
  return -1;
}
static int stream_verificar_proxima_vod_pedido(int de, int n, int *conferidas, uint64_t ses, unsigned ger, int curta,
                                               int (*cancelado)(void *), void *ctx) {
  (void)ses; (void)ger; (void)curta; (void)cancelado; (void)ctx; *conferidas = 0;
  while (n-- > 0) {
    int i = stream_proxima_vod(de);
    if (i < 0) break;
    (*conferidas)++;
    if (tipo[i] != MORTO) return i;
    excl[i] = 1;
  }
  return -1;
}
static int stream_falha_verificar(FonteFalhaSessao *s, unsigned ger, int escolhida,
                                  int (*cancelado)(void *), void *ctx, int *idx, int *serv, char *url, unsigned tam) {
  static FonteFalhaCandidata c[MAXL];
  static char id[MAXL][32];
  (void)ger; (void)escolhida;
  memset(c, 0, sizeof c); *idx = -1; *serv = FONTEFALHA_DIRETA; url[0] = 0;
  for (int i = 0; i < fioN; i++) {
    snprintf(id[i], sizeof id[i], "id%d", i);
    c[i].indice = i; c[i].ordemAddon = dono[i]; c[i].identidade = id[i];
    snprintf(c[i].addon, sizeof c[i].addon, "a%d", dono[i]);
  }
  for (;;) {
    FonteFalhaRota r;
    int e = fontefalha_proxima(s, c, fioN, fontefalha_lista_definida(s), &r);
    if (cancelado(ctx)) return FONTEFALHA_FIM;
    if (e != FONTEFALHA_PROXIMA) return e;
    assert(fontefalha_tentar(s, &c[r.candidata], r.servico));
    visto[r.indice] = 1;
    if (tipo[r.indice] == MORTO) continue;
    snprintf(url, tam, "%s", lista[r.indice].url);
    assert(fontefalha_url_registrar(s, url));
    *idx = r.indice; *serv = r.servico;
    return e;
  }
}
static int stream_falha_renovar(int i, unsigned l, int s, int (*c)(void *), void *x, char *u, unsigned t) {
  (void)i; (void)l; (void)s; (void)c; (void)x; (void)u; (void)t; return 0;
}
static int stream_falha_aplicar_sessao(int i, unsigned l, int s, const char *u, uint64_t ses) {
  (void)l; (void)s; (void)u; (void)ses; return i >= 0;
}
#define stream_falha_verificar_pedido(s, g, e, f, u, i, v, d, n, curta) stream_falha_verificar(s, g, e, f, u, i, v, d, n)
static int stream_falha_tem_proxima(const FonteFalhaSessao *s, unsigned l) { (void)s; (void)l; return 0; }
static int stream_falha_tem_saida(const FonteFalhaSessao *s, unsigned l) { (void)s; (void)l; return 0; }

// --- add-ons, lista e escolha -----------------------------------------------------------------
static int addons_busca_parcial(void) { return buscando; }
static AddEstado addons_estado(void) { return buscando ? ADD_BUSCANDO : nLista ? ADD_PRONTO : ADD_VAZIO; }
static unsigned addons_busca_ms(void) { return buscando ? agora - desdeBusca : 0; }
static int addons_busca_incompleta(void) { return 0; }
static int addons_faltam(char *d, unsigned n) { int k = 0; if (d && n) d[0] = 0; for (int a = 0; a < nAddon; a++) k += !respondeu[a]; return k; }
static int addons_faltam_decisivos(void) { return addons_faltam(NULL, 0); }
static int addons_pendente_nome(const char *n) { (void)n; return 0; }
static void addons_definir_espera_decisao(int ms) { (void)ms; }
static int stream_n(void) { return nLista; }
static int stream_n_candidatas(void) { int k = 0; for (int i = 0; i < nLista; i++) k += !excl[i]; return k; }
static unsigned listaGer = 7;
static unsigned stream_lista_geracao(void) { return listaGer; }
static const Stream *stream_item(int i) { return i >= 0 && i < nLista ? &lista[i] : NULL; }
static int stream_atual(void) { return atualIdx; }
static void stream_definir_atual(int i) { atualIdx = i; }
static int stream_automatico_excluir(int i) { excl[i] = 1; return 1; }
static int stream_automatico_excluir_irmas(int i) { (void)i; return 0; }
static int stream_automatico_excluir_aviso(int i) { (void)i; return 0; }
static void marcarFonteMorta(int i) { excl[i] = 1; }
static int stream_addon_no_escopo(const char *n) { (void)n; return 1; }
static int ajustes_fonte_prazo_ms(void) { return prazoMs; }
static int ajustes_fonte_primeira(void) { return primeira; }
static int ajustes_fonte_manual(void) { return 0; }
#define VOD_FONTE_MAX_TENTATIVAS maxTent
static int faltaAntes(int a, void *u) { (void)u; for (int i = 0; i < a; i++) if (!respondeu[i]) return 1; return 0; }
static int stream_auto_pode_decidir(int pref, int prefPend, int passou, int inst) {
  static long pts[MAXL]; static unsigned char ex[MAXL], z[MAXL];
  static int ad[MAXL];
  FonteautoParcial p;
  for (int q = 0; q < nLista; q++) { int i = naOrdem(q, nLista); pts[q] = 100; ex[q] = (unsigned char)excl[i]; ad[q] = dono[i]; }
  memset(&p, 0, sizeof p);
  p.modo = primeira ? FONTEAUTO_PRIMEIRA : FONTEAUTO_MELHOR; p.total = nLista; p.preferida = pref;
  p.prefPendente = prefPend; p.prazoPassou = passou; p.instantaneo = inst;
  p.pontos = pts; p.acimaTeto = z; p.excluida = ex; p.boa = z; p.addon = ad; p.pendenteAntes = faltaAntes;
  p.algumPendente = addons_faltam(NULL, 0) > 0; p.pendenteGrupoMin = p.pendenteRankMin = 99;
  return fonteauto_pode_decidir(&p);
}
static const FontePref *fontepref_do_titulo(const char *b) { (void)b; return NULL; }
static const FontePref *fontepref_memoria(const char *b) { (void)b; return NULL; }
static int fontepref_escolher(const char *b) { (void)b; return -1; }
static int fontepref_escolher_manual(const char *b) { (void)b; return -1; }
static int fontepref_binge_tocando(const char *b) { (void)b; return -1; }
static int escolhaDoNext(const char *b, char *p, unsigned t) { (void)b; (void)p; (void)t; return 0; }
static void stream_preferir(int i) { (void)i; }

// --- player -----------------------------------------------------------------------------------
static Uint32 SDL_GetTicks(void) { return agora; }
static int aberto = 1, noCanto, saindo, carregando, canalResolvido;
static unsigned diretas;
static char idCanal[24];
static int player_aberto(void) { return aberto; }
static int player_mini_ativo(void) { return noCanto; }
static int player_quer_sair(void) { return saindo; }
static unsigned player_aberturas_diretas(void) { return diretas; }
static int player_carregando(void) { return carregando; }
static const char *player_id_canal(void) { return idCanal; }
static int player_indice(void) { return 0; }
static unsigned player_aberto_ha_ms(void) { decisoes++; return agora; }
static void player_definir_tentativa(int n, int t) { (void)n; (void)t; }
static void player_definir_retomada_fonte(double p) { (void)p; }
static void player_voltar_a_esperar(void) { tocando = -1; }
static double player_retomada_fonte_pendente(void) { return -1.0; }
typedef struct { int ativa; } PlrRecuperacao;
static PlrRecuperacao player_recuperacao_automatica(void) { return (PlrRecuperacao){ 0 }; }
enum { PLR_TOM_INFO = 0, PLR_TOM_LIMITE, PLR_TOM_NOVO, PLR_TOM_FALHA, PLR_TOM_FEITO };
static int stream_folha_aberta(void) { return 0; }
static void player_toast(const char *t, unsigned ms) { (void)t; (void)ms; }
static void player_toast_ex(const char *t, unsigned ms, const char *i, int k) { (void)t; (void)ms; (void)i; (void)k; }
static void deuErro(void) { if (!erroEm) erroEm = agora; }
#define player_erro_fonte deuErro
static const char *erroSemFonte(void) { deuErro(); return NULL; }
static void player_erro_fonte_motivo(const char *t, const char *d) { (void)t; (void)d; deuErro(); }
static int player_fonte_fora_cache(void) { return 0; }
static int player_fonte_falhou(void) { return 0; }
static int player_link_jogo(void) { return 0; }
static void player_definir_fonte(const char *u) { (void)u; }
static void player_fechar_mini(void) {}
static int video_falhou(void) { return tocando >= 0 && tipo[tocando] == ABRE_E_FALHA && agora - abriuEm >= 800; }
static int video_reconectando(void) { return 0; }
static int video_fonte_tocou(void) { return 0; }
static int video_quadro_visto(void) { return 0; }
static int video_terminou(void) { return 0; }
static unsigned video_bufferando_ms(void) { return 0; }
static double video_pos(void) { return 0; }
static double video_buffer_fim(void) { return 0; }
static int video_pronto(void) { return !carregando; }
static int video_dv_ativo(void) { return 0; }
static int video_n_audio(void) { return 0; }
static int video_n_legenda(void) { return 0; }
static double video_duracao(void) { return 0; }
static const char *video_erro_texto(void) { return ""; }
static const char *video_url_atual(void) { return ""; }
static int video_erro_decoder_codigo(void) { return 0; }
static void video_parar(void) {}
static void video_definir_dv(int d) { (void)d; }
static void video_definir_mp4(int d) { (void)d; }
static void video_definir_cabecalhos(const char *c) { (void)c; }

// --- o que o app chama e aqui nao conta ---------------------------------------------------------
#define i18n(s) (s)
#define VOD_FONTE_BUFFER_MS 30000
#define CANAL_FONTE_PRAZO_MS 25000
#define FA_CONSTANTE 0
enum { PF_NADA };
static int parteFase, tbRecForcarMotivo, sondarN;
static struct { int fase, indice; unsigned lista; uint64_t perfil; } tbRec;
static int aguardandoFonte, folhaParaTocar, canalFonteIdx, canalViaProxy, stalkerRenovando, stalkerTentativas;
static int fonteVODAutomatica, fonteVODTentativas, fonteVODRetentou, voltaAtiva, antAberta = -1, vodRenovou;
static Uint32 fonteVODDesde, fonteManualDesde, canalFonteDesde, canalFontePrazo, vodRenovandoDesde;
static double vodRenovarPos, fonteFalhaPos = -1.0;
static Stream voltaFonte;
static char buscaNextAlvo[64], fontePendenteId[80];
static FonteFalhaSessao *fonteFalha;
static unsigned fonteFalhaLista, fonteFalhaPediuMs, fontePedidoGeracao, fontePendenteGeracao;
static int fonteFalhaEsperando, fonteFalhaN, fonteFalhaManual = -1, fontePendenteTipo, fontePendenteRenovando;
static int fonteDepoisDe, fonteRestantes, fioFonteVivo;
static pthread_t fioFonte;
static _Atomic int fonteEscolhida = -2;
static _Atomic unsigned stalkerGeracao, preparoGeracao;
static int preparoRodando, preparoEspera, preparoLembradaPlay, preparoLembradaRod;
static struct { int tem, idx, lembrada, servico, falhou; unsigned lista; char alvo[64]; FontePreparoContexto contexto; FonteFalhaSessao *falha; } preparo;
static int autoEsperaN, fonteConferiuN, fonteConferiuCand;
static unsigned autoEsperaLista, fonteConferiuLista;
static const char *autoMotivo = "";
enum { FJOB_IDLE, FJOB_RUNNING, FJOB_DONE };
enum { FJOB_NONE, FJOB_ADDON, FJOB_NEXT_MANUAL, FJOB_CANAL, FJOB_STALKER, FJOB_PREPARO, FJOB_PROXIMA_VOD, FJOB_FALHA, FJOB_PREPARO_FALHA, FJOB_RENOVAR_VOD, FJOB_VARIANTES };
// 2.1: variantes do guia, Next manual, plano do canal e Assistir Juntos ficam de fora desta prova.
static int fonteEsgotadaMotivo;
// Outro corte do filme (versao estendida) fica de fora: aqui todos os links sao do mesmo corte.
enum { OUTRO_CORTE_PERGUNTAR, OUTRO_CORTE_AUTOMATICO, OUTRO_CORTE_MANUAL };
static int outroCorteResolvido;
static int ajustes_outro_corte(void) { return OUTRO_CORTE_PERGUNTAR; }
static int restaOutroCorte(void) { return 0; }
static int cabeOutroCorte(void) { return 0; }
static int esperarOutroCorte(void) { return 0; }
static int resolverOutroCorte(int m) { (void)m; return 0; }
static void avisarOutroCorte(void) {}
static void avisarTrocaVOD(int s) { (void)s; }
static int stream_troca_de_corte(int a, int b) { (void)a; (void)b; return 0; }
static void stream_folha_aviso(const char *t) { (void)t; }
static void player_inicio_folha(void) {}
static void player_inicio_motivo(PlayMotivo m) { (void)m; }
static enum { QUEDA_NAO } queda;   // a queda de internet tem teste proprio
static void vodTocouZerar(void) {}
static int fonteFalhaAutoHealMotivo, fonteNextManualIdx = -1, guiaVodIdx = -1, canalTentativas, canalPlanoN, canalPlanoIdx, canalMemorizado;
static enum { PREPARO_LIVRE, PREPARO_ESPERANDO, PREPARO_REABERTO } vodPreparo;
static int guia_variantes(const char *id, GuiaVariante *v, int m) { (void)id; (void)v; (void)m; return 0; }
static int guia_tem_variantes(const char *id) { (void)id; return 0; }
static const char *guia_canal_origem(void) { return ""; }
static const char *guia_canal_tipo(void) { return "tv"; }
static void *escolherVariantes(void *u) { return u; }
static void *escolherFonteNextManual(void *u) { return u; }
static int senseTentarAutoHealEsgotamento(int e, int m) { (void)e; (void)m; return 0; }
static void falhaCanalMini(const char *m) { (void)m; }
static int abrirFolhaManualSeNextFalhou(int e) { (void)e; return 0; }
static int juntos_precarregando(void) { return 0; }
static int juntos_no_player(void) { return 0; }
enum { JF_PREPARADO = 1 };
static int juntos_fase(void) { return 0; }
static void juntos_preferir_reserva(void) {}
static uint64_t guiaTorrentRepetir;
static int ajustes_fonte_prioridade(void) { return 0; }
static void p2p_cancelar(void) {}
static int stream_usenet_sonda_s(const Stream *s) { (void)s; return 0; }
static void stream_definir_lista(const Stream *l, int q) { (void)l; (void)q; }
static int iniciarPreparoVOD(int a, const char *e) { (void)a; (void)e; return 0; }
static int aguardarPreparoVOD(void) { return 0; }
static int vtregTrocou(void) { return 0; }
static void vtregenvio_falha(int m, int a, int e, int t) { (void)m; (void)a; (void)e; (void)t; }
static int g5ui_live(const char *id, char *u, size_t c) { (void)id; (void)u; (void)c; return 0; }
static int senseTentarAutoHeal(int m) { (void)m; return 0; }
static int iniciarEscolhaManualNext(unsigned g, int n) { (void)g; (void)n; return 0; }
static void stream_folha_contexto(const char *t) { (void)t; }
static void idBaseDoTitulo(char *d, size_t n) { snprintf(d, n, "tt1"); }
static void alvoPlayer(char *d, size_t n) { snprintf(d, n, "tt1"); }
static void marco(const char *s) { (void)s; }
static void nomeParaFolha(void) {}
static void stream_folha_abrir(void) { deuErro(); }
static int stream_regra_bloqueou(void) { return 0; }
static int stream_e_mp4(const Stream *s) { (void)s; return 0; }
static int stream_filtro_permite(const Stream *s) { (void)s; return 1; }
static int stream_rodizio_ativo(void) { return 0; }
static int stream_rodizio_proxima(int i) { (void)i; return -1; }
static int stream_automatico_canal(void) { return -1; }
static int stream_proxima_sem_perda(int i) { (void)i; return 0; }
static unsigned long long badges_bit(const char *b) { (void)b; return 0; }
static void stream_contexto_guardado(const Stream *s) { (void)s; }
static void stream_automatico_erro_decoder(int i, int c, int v) { (void)i; (void)c; (void)v; }
static int stream_vod_renovada_aplicar(int i, unsigned l, const Stream *s, uint64_t ses) { (void)i; (void)l; (void)s; (void)ses; return 0; }
static uint64_t nv_perfil_sessao_ler(void) { return 1; }
static int nv_perfil_sessao_atual(uint64_t s) { return s == 1; }
#define perfis_sessao_atual nv_perfil_sessao_atual
static void debrid_contexto_capturar(DebridContexto *c) { c->nada = 0; }
static void debrid_contexto_entrar(const DebridContexto *c) { (void)c; }
static void debrid_contexto_sair(void) {}
static int debrid_servico_disponivel(int s) { (void)s; return 0; }
static int debrid_recusa(char *d, unsigned n) { (void)d; (void)n; return 0; }
static int debrid_sem_plano_novo(void) { return 0; }
static const char *debrid_sem_plano_frase(int s) { (void)s; return ""; }
static int xtream_e_id(const char *s) { return !strncmp(s, "xt:", 3); }
static int guia_e_m3u(const char *s) { (void)s; return 0; }
static int stalker_e_id(const char *s) { (void)s; return 0; }
static int m3u_e_id(const char *s) { (void)s; return 0; }
static int xtream_url_limitada(const char *s) { (void)s; return 0; }
static int resolverCanalXtream(void) { canalResolvido = 1; return -1; }
static int resolverCanalM3u(void) { return -1; }
static int montarCanalStalker(const char *i, const char *u) { (void)i; (void)u; return -1; }
static void *renovarFonteVod(void *u) { return u; }
static void *escolherFonteStalker(void *u) { return u; }
static void *escolherFonteCanal(void *u) { return u; }
static void preparoContexto(FontePreparoContexto *c) { c->sessaoPerfil = 1; }
static int preparoContextoAtual(const FontePreparoContexto *c) { (void)c; return 1; }
static int preparoUsar(const char *a, int l, int *i) { (void)a; (void)l; (void)i; return 0; }
static int preparoEmCurso(const char *a, int l) { (void)a; (void)l; return 0; }
static int detail_indice(void) { return 0; }
static int detail_ep_foco(int *t, int *e) { *t = *e = 0; return 0; }
static const CatItem *cat_item(int i) { static const CatItem c = { "tt1", "movie" }; (void)i; return &c; }
static AddonsConsulta *addons_consulta_capturar(void) { return NULL; }
static int addons_consulta_atual(const AddonsConsulta *c) { (void)c; return 0; }
static void addons_consulta_liberar(AddonsConsulta *c) { (void)c; }
static void fa_nova_rodada(void) {}
static int fa_ja_tocando(int a, int b) { (void)a; (void)b; return 0; }
static void vigiarAntecipada(void) {}
static void desfazerAntecipada(const char *p) { (void)p; }
static void provaZerar(void) {}
static void guardarPosicaoFonteFalha(void) {}
static void sondarAposRecusa(void) { sondarN++; }
static void fontesonda_recusa(const char *u, const char *e, int x) { (void)u; (void)e; (void)x; }
static int nv_rodizio_fim_inesperado(double d, double p) { (void)d; (void)p; return 0; }
static int memlog_pode_reabrir(long (*l)(void), void (*a)(void)) { (void)l; (void)a; return 1; }
static long memlog_livre_mb(void) { return 1024; }
static void aliviarMemoria(void) {}
static int tbRecuperarComecar(int p, const char *m) { (void)p; (void)m; return 0; }
static const char *urlCanal(const Stream *s, char *b, size_t n) { (void)b; (void)n; return s->url; }
static void definirFonteVOD(const char *u) {
  fonteVODRetentou = 0;
  for (int i = 0; i < nLista; i++) if (!strcmp(lista[i].url, u)) tocando = i;
  abriuEm = agora;
}
#define preparoGuardar(j) ((void)(j))
// The short swap, the early preview and the Sense sheet have tests of their own.
typedef struct { uint64_t perfil; unsigned lista; } OrigemPedidoFonte;
static OrigemPedidoFonte fontePendenteOrigem, fonteRespostaOrigem, fonteParcialOrigem;
static int temRespostaVOD, fonteParcial, guardadaTocando, falhaVODOrientada;
static int fonteCurtaOrigem = -1, fonteCurtaMantida, fonteCurtaServico;
static unsigned fonteCurtaLista, fonteCurtaPedido;
static uint64_t fonteCurtaPerfil;
static Uint32 fonteCurtaDesde;
static char fonteCurtaUrl[NV_MEDIA_URL_MAX];
#define NV_ADDON_URL_MAX 2048
#define NV_PLAY_PARCIAL_RECUPERACAO 2
#define nv_perfil_fonte_atual nv_perfil_sessao_atual
static int nv_perfil_fonte_mesma(uint64_t a, uint64_t b) { return a == b; }
static void player_inicio_conferencia(int c) { (void)c; }
static void player_inicio_decisao(int p) { (void)p; }
static void player_inicio_falha(void) {}
static const char *player_linha_episodio(void) { return ""; }
static FonteFalhaSessao *previaFalhaParcial(const char *a, const char *b, int f) { (void)a; (void)b; (void)f; return NULL; }
static void senseEscalarErroVOD(int m) { (void)m; deuErro(); }
#define stream_definir_atual_automatico stream_definir_atual
static int stream_falha_proxima_sem_perda(const FonteFalhaSessao *s, unsigned l) { (void)s; (void)l; return -1; }
static int stream_troca_sem_perda(unsigned l, int o, int d) { (void)l; (void)o; (void)d; return 0; }
static unsigned stream_lista_revisao(void) { return 1; }
static int travadaPedeTroca(void) { return 0; }
#define printf(...) ((void)(sizeof(snprintf(NULL, 0, __VA_ARGS__))))
#include "app.inc"
#undef printf

// --- as cenas ----------------------------------------------------------------------------------
static void zerar(void) {
  limparFonteVOD();
  memset(respondeu, 0, sizeof respondeu); memset(addon, 0, sizeof addon);
  nAddon = nLista = 0; tocando = atualIdx = comecou = -1; erroEm = comecouEm = 0; decisoes = jobs = 0;
  agora = 1000; desdeBusca = agora; limiteBusca = agora + 60000; buscando = 1;
  prazoMs = 0; primeira = politica = 0; maxTent = 3;
  autoEsperaN = fonteConferiuN = fonteConferiuCand = 0; aguardandoFonte = 1; fonteEscolhida = -2;
  aberto = 1; noCanto = saindo = carregando = canalResolvido = 0; idCanal[0] = 0; listaGer++;
  assert(!fioFn && !fioFonteVivo);
}
static void mais(unsigned seg10, int quantos, int t) { addon[nAddon++] = (Addon){ seg10 ? 1000 + seg10 * 100 : 0, quantos, t }; }
// Um quadro, na ordem de app_atualizar.
static void quadro(void) {
  agora += 50;
  fio(); cancelarFonteSeSaiu(); processarFonteJob(); chegam(); decidirFonte(); tentarProximaFonteVOD();
}
static void quadrosAte(double seg) { while (agora < 1000 + seg * 1000) quadro(); }
// VOLTAR: a imagem some e so depois o player fecha.
static void voltar(void) { saindo = 1; quadro(); aberto = saindo = carregando = 0; tocando = -1; quadro(); }
// A pagina de outro filme: a lista e a busca passam a ser as dele. A pagina so pede as fontes, e o
// Play so e aceito, sem conferencia no ar (app.c, "aguardandoFonte != 2").
static int outroFilme(void) {
  if (aguardandoFonte == 2) return 0;
  limparFonteVOD();
  memset(respondeu, 0, sizeof respondeu); memset(addon, 0, sizeof addon);
  nAddon = nLista = 0; tocando = atualIdx = comecou = -1; erroEm = 0; jobs = 0; listaGer++;
  if (fioFn) fioFim = fioFim > agora ? fioFim - agora + 1000 : 1000;   // o relogio das cenas conta deste Play
  agora = 1000; desdeBusca = agora; limiteBusca = agora + 60000; buscando = 1;
  aberto = 1; aguardandoFonte = 1;
  return 1;
}
// Um video com URL pronta (LegacyTube, gravacao, enviado do celular) abre por cima de tudo.
static void urlPronta(int caixa) { diretas++; tocando = atualIdx = -1; aberto = !caixa; noCanto = caixa; carregando = 1; }
// Corre ate o filme comecar, dar erro ou 95 s. Devolve os segundos desde o Play; negativo = erro.
static double correr(const char *cena) {
  double r = 0;
  while (agora < 96000) {
    quadro();
    if (tocando >= 0 && tipo[tocando] == TOCA) { comecou = tocando; r = (agora - 1000) / 1000.0; break; }
    if (erroEm) { r = -(erroEm - 1000.0) / 1000.0; break; }
  }
  while (fioFn) { agora += 50; fio(); }
  processarFonteJob();
  fprintf(stderr, "  %-66s %s %.1f s, %d check(s)\n", cena, r > 0 ? "starts at" : r < 0 ? "ERROR at" : "NOTHING in", fabs(r), jobs);
  return r;
}
#define ESPERA(c, porque) do { if (!(c)) { fprintf(stderr, "FAILED (line %d): %s\n", __LINE__, porque); falhas++; } } while (0)
static int falhas;

int main(int argc, char **argv) {
  double t;
  assert(argc == 2); fontefalha_dir(argv[1]);
  zerar(); mais(9, 5, TOCA); mais(30, 5, TOCA); mais(0, 0, 0);
  t = correr("good links at 0.9 s, one add-on never answers");
  ESPERA(t > 0 && t < 4, "a good link that is there plays at once");

  zerar(); mais(9, 2, MORTO); mais(30, 30, TOCA); mais(0, 0, 0);
  t = correr("dead links at 0.9 s, good ones at 3 s, one never answers");
  ESPERA(t > 0 && t < 8, "the good links that came during the check must play next");

  zerar(); mais(9, 2, MORTO); mais(30, 30, TOCA);
  t = correr("dead links at 0.9 s, good ones at 3 s, the search ends there");
  ESPERA(t > 0 && t < 8, "links nobody checked are not 'no source works'");

  zerar(); mais(9, 2, MORTO); mais(30, 2, MORTO); mais(70, 3, TOCA); mais(0, 0, 0);
  t = correr("two dead add-ons, good links at 7 s, one never answers");
  ESPERA(t > 7 && t < 12, "it goes on with each new answer");

  zerar(); mais(9, 1, ABRE_E_FALHA); mais(60, 5, TOCA); mais(0, 0, 0);
  t = correr("the only early link opens and fails, good ones at 6 s");
  ESPERA(t > 6 && t < 9, "it waits for the add-ons that are still answering");

  zerar(); maxTent = 1; mais(9, 1, ABRE_E_FALHA); mais(60, 5, TOCA); mais(0, 0, 0);
  t = correr("the same, 'another source if it fails' set to none");
  ESPERA(t < 0 && t > -6, "one attempt asked for: the error card");

  zerar(); mais(9, 2, MORTO); mais(30, 2, MORTO);
  t = correr("every link is dead");
  ESPERA(t < 0 && t > -12 && jobs <= 3, "it ends with the error card, and does not go round");

  zerar(); mais(9, 1, ABRE_E_FALHA); mais(50, 0, 0);
  t = correr("the only link fails and the rest have nothing");
  ESPERA(t < 0 && t > -8, "the search ended with nothing else: the error card");

  zerar(); primeira = 1; mais(25, 5, TOCA); mais(6, 5, TOCA);
  t = correr("first of the list: the first add-on answers at 2.5 s, the second at 0.6 s");
  ESPERA(t > 2.5 && t < 5.5 && comecou >= 0 && dono[comecou] == 0, "Instant keeps the person's own order");

  zerar(); primeira = 1; mais(0, 0, 0); mais(6, 5, TOCA);
  t = correr("first of the list: the first add-on never answers");
  ESPERA(t > 5 && t < 8, "that add-on holds it 5 s at most");

  zerar(); primeira = 1; mais(9, 1, MORTO); mais(60, 5, TOCA);
  t = correr("first of the list: its only link is dead, the next add-on at 6 s");
  ESPERA(t > 6 && t < 9, "it waits for the next add-on");

  zerar(); mais(9, 10, MORTO); mais(9, 5, TOCA); mais(0, 0, 0);
  t = correr("ten dead links on top, five good ones under them, one never answers");
  ESPERA(t > 0 && t < 20, "the links it had no time to look at do not wait for the silent add-on");

  // Quem sai com VOLTAR no meio da busca leva a espera junto.
  zerar(); mais(9, 6, MORTO); mais(0, 0, 0);
  quadrosAte(13); ESPERA(aguardandoFonte == 1 && autoEsperaN == 6, "all six are dead: it waits for more"); voltar();
  ESPERA(outroFilme(), "the next film's Play is taken");
  mais(9, 3, TOCA); mais(0, 0, 0);
  t = correr("a film with dead links left with Back, then another film");
  ESPERA(t > 0 && t < 4, "it does not wait for more links than the first film had");

  zerar(); mais(9, 6, MORTO); mais(0, 0, 0);
  quadrosAte(13); outroFilme(); mais(9, 3, TOCA); mais(0, 0, 0);
  t = correr("the same, the next episode without leaving the player");
  ESPERA(t > 0 && t < 4, "the count belongs to the list it was made on");

  zerar(); mais(9, 6, MORTO); mais(0, 0, 0);
  quadrosAte(3); ESPERA(aguardandoFonte == 2, "its links are being checked"); voltar();
  ESPERA(outroFilme(), "Play pressed while the old links are still being checked is taken");
  mais(2, 3, TOCA); mais(0, 0, 0);
  t = correr("Back during the check, then another film");
  ESPERA(t > 0 && t < 12, "it plays when the old check ends");

  zerar(); mais(9, 5, TOCA); saindo = 1;
  quadro(); saindo = 0; ESPERA(aguardandoFonte == 1, "leaving is not closed yet: a channel on its way to the corner wants its source");

  // Um video com o link proprio, depois de um filme.
  for (int caixa = 0; caixa < 2; caixa++) {
    zerar(); mais(0, 0, 0); quadrosAte(5); voltar(); urlPronta(caixa); quadrosAte(90);
    ESPERA(!erroEm && tocando < 0, "the film's error card does not cover the next video");
    zerar(); mais(80, 5, TOCA); quadrosAte(5); voltar(); urlPronta(caixa); quadrosAte(90);
    ESPERA(!erroEm && tocando < 0, "the film left behind does not start over the next video");
    zerar(); mais(80, 5, TOCA); quadrosAte(5); urlPronta(caixa); quadrosAte(90);
    ESPERA(!erroEm && tocando < 0, "nor over a video sent from the phone while the film was searching");
    zerar(); mais(9, 5, TOCA); quadrosAte(5); ESPERA(tocando >= 0 && fonteVODAutomatica, "the film plays");
    quadrosAte(40); voltar(); urlPronta(caixa); quadrosAte(90);
    ESPERA(!erroEm && tocando < 0, "the film's next link does not replace a video that is still opening");
  }

  // Failover automatico: por add-on, com a lista ainda enchendo.
  assert(fontefalha_definir_addons(1));
  zerar(); politica = 1; mais(9, 2, MORTO); mais(30, 5, TOCA);
  t = correr("failover: dead links at 0.9 s, good ones at 3 s, the search ends there");
  ESPERA(t > 0 && t < 9, "the old list is not the whole one");

  zerar(); politica = 1; mais(9, 2, MORTO); mais(30, 5, TOCA); mais(0, 0, 0);
  t = correr("failover: the same, one add-on never answers");
  ESPERA(t > 0 && t < 9, "the links that came during the check are asked about");

  zerar(); politica = 1; mais(9, 1, ABRE_E_FALHA); mais(60, 5, TOCA); mais(0, 0, 0);
  t = correr("failover: the early link opens and fails, good ones at 6 s");
  ESPERA(t > 6 && t < 9, "it waits for them");

  zerar(); politica = 1; mais(9, 2, MORTO); mais(30, 1, MORTO);
  t = correr("failover: every link is dead");
  ESPERA(t < 0 && t > -12 && jobs <= 4, "the error card, without going round");
  limparFonteVOD();
  if (falhas) { fprintf(stderr, "playespera: %d failed\n", falhas); return 1; }
  puts("playespera: ok");
  return 0;
}
