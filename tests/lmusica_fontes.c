// tests/lmusica_fontes.sh: de onde cada musica da LegacyMusic toca, com o
// src/lmusica.c e o src/lmaddon.c DE VERDADE (o caminho do Android) e a rede, o
// Kotlin, o disco, o relogio e o tocador dublados: "so desta vez", "Tocar de"
// com a musica pausada, a volta ao mesmo ponto, os saltos enquanto a fonte nova
// ainda abre, o comeco pulado de um clipe, a ordem depois que uma fonte nao toca,
// a musica sem duracao e a continuacao da fila. O script o compila duas vezes: o
// caminho do Android e o da LG e da Samsung (que nao ouvem nada antes do pronto;
// a Samsung diz o lugar antigo ate um salto acabar).
#include "ajustes.h"
#include "idioma.h"
#include "ilha.h"
#include "lmaddon.h"
#include "lmclipe.h"
#include "lmletra.h"
#include "lmstudio_lib.h"
#include "lmparavoce.h"
#include "lmusica.h"
#include "ltbib.h"
#include "perfis.h"
#include "player.h"
#include "rede.h"
#include "som.h"
#include "trailer.h"
#include "video.h"
#include <SDL2/SDL.h>
#include <jni.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static int falhas;
#define CHECA(x) do { if (!(x)) { printf("FALHOU linha %d: %s\n", __LINE__, #x); falhas++; } } while (0)

// --- relogio, disco, perfil ------------------------------------------------------
static pthread_mutex_t tr = PTHREAD_MUTEX_INITIALIZER;
static Uint32 relogio = 1000;
Uint32 SDL_GetTicks(void) { Uint32 r; pthread_mutex_lock(&tr); r = relogio; pthread_mutex_unlock(&tr); return r; }
void SDL_Delay(Uint32 ms) { pthread_mutex_lock(&tr); relogio += ms; pthread_mutex_unlock(&tr); }
int perfis_ativo(void) { return 1; }
static const char *quem = "ana";
const char *sessao_usuario(void) { return quem; }
const char *i18n(const char *s) { return s; }
void sync_marcar_ajustes_sujos(void) {}
static char pasta[300];
const char *dados_dir(void) { return pasta; }
static void cam(const char *n, char *d, size_t t) { snprintf(d, t, "%s/%s", pasta, n); }
int dados_gravar(const char *n, const char *c) { char p[500]; FILE *f; cam(n, p, sizeof p); if (!(f = fopen(p, "wb"))) return 0; fwrite(c, 1, strlen(c), f); fclose(f); return 1; }
char *dados_ler(const char *n) {
  char p[500], *b; FILE *f; size_t k;
  cam(n, p, sizeof p);
  if (!(f = fopen(p, "rb"))) return NULL;
  b = calloc(1, 1 << 18); k = fread(b, 1, (1 << 18) - 1, f); b[k] = 0; fclose(f);
  return b;
}
int dados_apagar(const char *n) { char p[500]; cam(n, p, sizeof p); return remove(p) == 0; }
int dados_apagar_prefixo(const char *p) { (void)p; return 0; }

// --- os addons: a.test e b.test tem "Night Drive"; d.test nao diz a duracao ------
static const char *ruim = "";        // hosts cujo link nao toca
static char soDe;                    // so este addon acha (a mesma musica em dois vira uma linha, a do mais rapido)
static char pedidos[16384];
int rede_pedir(const RedePedido *p, RedeResposta *r) {
  char b[2048] = "", h[64] = "";
  memset(r, 0, sizeof *r);
  sscanf(p->url, "https://%63[^/?]", h);
  pthread_mutex_lock(&tr); if (strlen(pedidos) + strlen(p->url) + 2 < sizeof pedidos) { strcat(pedidos, p->url); strcat(pedidos, "\n"); } pthread_mutex_unlock(&tr);
  if (strstr(p->url, "/manifest.json")) snprintf(b, sizeof b, "{\"id\":\"id.%.1s\",\"name\":\"Addon %.1s\",\"version\":\"1.0\",\"resources\":[\"search\",\"stream\"]}", h, h);
  else if (strstr(p->url, "/search")) {
    const char *cor = h[0] == 'a' ? strstr(p->url, "coracoes-") : NULL;
    if (cor) {     // cinco musicas do mesmo addon (a quarta e a primeira, de outro album); com outra letra, os ids sao outros
      static const char *const TIT[] = { "Night Drive", "Quiet Harbour", "Silver Rain", "Night Drive", "North Star" };
      static const int DUR[] = { 200, 150, 180, 200, 170 };
      size_t j = (size_t)snprintf(b, sizeof b, "{\"tracks\":[");
      for (int i = 0; i < 5; i++) j += (size_t)snprintf(b + j, sizeof b - j, "%s{\"id\":\"h%c%d\",\"title\":\"%s\",\"artist\":\"Neon Coast\",\"duration\":%d}", i ? "," : "", cor[9], i, TIT[i], DUR[i]);
      snprintf(b + j, sizeof b - j, "]}");
    } else
    if (h[0] == 'c' || (soDe && h[0] != soDe)) snprintf(b, sizeof b, "{\"tracks\":[]}");
    else if (h[0] == 'd') snprintf(b, sizeof b, "{\"tracks\":[{\"id\":\"d1\",\"title\":\"Quiet Harbour\",\"artist\":\"Neon Coast\",\"artworkURL\":\"https://d.test/capa.jpg\"}]}");
    else snprintf(b, sizeof b, "{\"tracks\":[{\"id\":\"%.1s1\",\"title\":\"Night Drive\",\"artist\":\"Neon Coast\",\"duration\":200,\"format\":\"flac\"}]}", h);
  } else if (strstr(p->url, "/stream/"))
    snprintf(b, sizeof b, "{\"url\":\"https://media.%s/%s.flac\",\"codec\":\"flac\"}", h, ruim[0] && strstr(ruim, h) ? "ruim" : "x");
  r->status = b[0] ? 200 : 404; r->corpo = strdup(b); r->n_corpo = strlen(b);
  return 1;
}
void rede_resposta_limpar(RedeResposta *r) { free(r->corpo); memset(r, 0, sizeof *r); }
static const char *trechos;          // o que o SponsorBlock diz dos clipes
char *rede_baixar(const char *u, int s) { (void)s; return trechos && strstr(u, "/skipSegments") ? strdup(trechos) : NULL; }

// --- the pages of YouTube Music: the song "Night Drive" and its official video, 30 s longer -------------
#define LIN(id, tipo, tit, quem, dur) "{\"musicResponsiveListItemRenderer\":{\"overlay\":{\"watchEndpoint\":{\"videoId\":\"" id "\",\"c\":{\"musicVideoType\":\"MUSIC_VIDEO_TYPE_" tipo "\"}}},\"flexColumns\":[{\"musicResponsiveListItemFlexColumnRenderer\":{\"text\":{\"runs\":[{\"text\":\"" tit "\"}]}}},{\"musicResponsiveListItemFlexColumnRenderer\":{\"text\":{\"runs\":[{\"text\":\"" quem "\"},{\"text\":\" \xE2\x80\xA2 \"},{\"text\":\"" dur "\"}]}}}]}}"
#define CLIPE "clipclipcl1"
#define MUSICA "songsongso1"
char *rede_postar_st(const char *u, int s, const char *const *c, const char *b, int *st) {
  (void)s; (void)c; *st = 200;
  if (strstr(u, "/next")) return strdup(strstr(b, CLIPE) ? "{\"x\":{\"playlistPanelVideoRenderer\":{\"n\":{\"musicVideoType\":\"MUSIC_VIDEO_TYPE_OMV\"},\"videoId\":\"" CLIPE "\"}}}" :
                                        strstr(b, MUSICA) ? "{\"x\":{\"playlistPanelVideoRenderer\":{\"n\":{\"musicVideoType\":\"MUSIC_VIDEO_TYPE_ATV\"},\"videoId\":\"" MUSICA "\"}}}" : "{}");
  return strdup(strstr(b, "EgWKAQIQ") ? "{\"c\":[" LIN(CLIPE, "OMV", "Neon Coast - Night Drive (Official Video)", "Neon Coast", "3:50") "]}" : "{\"c\":[" LIN(MUSICA, "ATV", "Night Drive", "Neon Coast", "3:20") "]}");
}
// --- the words: only what was asked for ----------------------------------------------------------------
static struct { char id[64]; double dur; int desta, n; } pal;
static void palavras(const char *id, double dur, int desta) { snprintf(pal.id, sizeof pal.id, "%s", id); pal.dur = dur; pal.desta = desta; pal.n++; }
void lmletra_pedir(const char *id, const char *t, const char *c, double dur) { (void)t; (void)c; palavras(id, dur, 0); }
void lmletra_pedir_desta(const char *id, const char *t, const char *c, double dur) { (void)t; (void)c; palavras(id, dur, 1); }
static int ajusteMs; static char ajusteDe[64];
int lmstudio_lib_offset_obter(const char *id) { return !strcmp(id, ajusteDe) ? ajusteMs : 0; }
void lmstudio_lib_offset_definir(const char *id, int ms) { snprintf(ajusteDe, sizeof ajusteDe, "%s", id); ajusteMs = ms; }

// --- o Kotlin (YouTube Music), pela ponte JNI de verdade ---------------------------
static int ytFora, ytRuim, buscaLenta, buscas, clipeRuim, celular;
typedef struct { int n; char s[1]; } Bytes;
static const char *acaoPedida;
#define ITEM(id, t, a, d) "{\"id\":\"" id "\",\"titulo\":\"" t "\",\"canal\":\"" a "\",\"duracao\":" d "}"
static const char *const RADIO = "{\"itens\":[" ITEM("r1", "Similar One", "Other Artist", "180") "," ITEM("r2", "Similar Two", "Other Artist", "190") "]}";
static char *responder(const char *acao, const char *arg) {
  char b[600] = "", id[64] = "";
  if (!strcmp(acao, "resolverMusica")) {
    sscanf(arg, "%63[^|]", id);
    if (ytFora) return strdup("{\"erro\":\"fora\"}");
    snprintf(b, sizeof b, "{\"url\":\"https://yt.test/%s%s.m4a\",\"codec\":\"AAC\",\"duracao\":200}", ytRuim ? "ruim-" : "", id);
    return strdup(b);
  }
  if (!strcmp(acao, "redeCelular")) return strdup(celular ? "{\"v\":1}" : "{\"v\":0}");
  if (!strcmp(acao, "resolver")) {
    sscanf(arg, "%63[^|]", id);
    snprintf(b, sizeof b, "{\"url\":\"https://yt.test/%s%s.mp4\",\"titulo\":\"The title of a video\",\"duracao\":230}", clipeRuim ? "ruim-" : "", id);
    return strdup(b);
  }
  if (!strcmp(acao, "buscarMusica")) {
    __atomic_add_fetch(&buscas, 1, __ATOMIC_SEQ_CST);
    fio_preso(&buscaLenta);
    return strdup("{\"itens\":[" ITEM("YTpar", "Night Drive", "Neon Coast", "201") "," ITEM("YTcais", "Quiet Harbour", "Neon Coast", "150") ","
                  ITEM("YTchuva", "Silver Rain", "Neon Coast", "181") "," ITEM("YTnorte", "North Star", "Neon Coast", "170") "]}");
  }
  if (!strcmp(acao, "radioMusica")) return strdup(RADIO);
  return strdup("");
}
static jclass jCls(JNIEnv *e, jobject o) { (void)e; return o; }
static jmethodID jMet(JNIEnv *e, jclass c, const char *n, const char *s) { (void)e; (void)c; (void)n; (void)s; return &acaoPedida; }
static int jExc(JNIEnv *e) { (void)e; return 0; }
static void jLimpa(JNIEnv *e) { (void)e; }
static jstring jStr(JNIEnv *e, const char *s) { (void)e; return strdup(s); }
static jobject jChama(JNIEnv *e, jobject o, jmethodID m, ...) {
  va_list a; const char *x, *y; char *r; Bytes *b;
  (void)e; (void)o;
  va_start(a, m); x = va_arg(a, const char *); y = va_arg(a, const char *); va_end(a);
  r = responder(x, y);
  b = calloc(1, sizeof *b + strlen(r)); b->n = (int)strlen(r); memcpy(b->s, r, strlen(r)); free(r);
  return b;
}
static void jSolta(JNIEnv *e, jobject o) { (void)e; (void)o; }        // um teste curto: nao vale a conta
static jsize jTam(JNIEnv *e, jbyteArray a) { (void)e; return ((Bytes *)a)->n; }
static void jLer(JNIEnv *e, jbyteArray a, jsize i, jsize n, jbyte *d) { (void)e; memcpy(d, ((Bytes *)a)->s + i, (size_t)n); }
static const struct Tabela TAB = { jCls, jMet, jExc, jLimpa, jStr, jChama, jSolta, jTam, jLer };
static JNIEnv jenv = &TAB;
void *SDL_AndroidGetJNIEnv(void) { return &jenv; }
void *SDL_AndroidGetActivity(void) { return &jenv; }
void legacytube_acao_pais(const char *a, int m, char *d, size_t n) { (void)m; snprintf(d, n, "%s", a); }
#ifdef NV_ANDROID
int legacytube_disponivel(void) { return 1; }
#else
int legacytube_disponivel(void) { return 0; }
#endif
static LtBib bib;                    // as salvas de verdade (src/ltbib.c)
struct LtBib *legacytube_bib(void) { return &bib; }
static int gravadas;
void legacytube_bib_gravar(void) { gravadas++; }
void lmpv_radio_iniciado(const LtItem *s) { (void)s; }

// --- ajustes e o resto da tela ----------------------------------------------------
int ajustes_lm_qualidade(void) { return 0; }
static int primeiro, aoSair, soWifi;
int ajustes_lm_versao(void) { return primeiro; }
int ajustes_lm_clipe_qualidade(void) { return 0; }
int ajustes_lm_clipe_sair(void) { return aoSair; }
int ajustes_lm_clipe_so_wifi(void) { return soWifi; }
int ajustes_lm_entre(void) { return 0; }
int ajustes_lm_velocidade(void) { return 100; }
int ajustes_lm_timer(void) { return 0; }
unsigned ajustes_lm_timer_geracao(void) { return 0; }
void ajustes_lm_timer_desligar(void) {}
static int radioFim;
int ajustes_lm_radio_fim(void) { return radioFim; }
static int avisosErro, avisosInfo;
void ilha_avisar(const char *c, int tipo, const char *i, const char *t, unsigned ms, int p) { (void)c; (void)i; (void)t; (void)ms; (void)p; avisosErro += tipo == ILHA_ERRO; avisosInfo += tipo == ILHA_INFO; }
void ilha_retirar(const char *c) { (void)c; }
void som_musica_url(const char *u) { (void)u; }
void som_musica_id(const char *id) { (void)id; }
int player_aberto(void) { return 0; }
int player_mini_ativo(void) { return 0; }
void player_fechar_mini(void) {}
int player_retido(void) { return 0; }
void player_descartar_retido(void) {}
int trailer_aberto(void) { return 0; }
void trailer_fechar(void) {}

// --- o tocador: como o do Android com so audio (video_pronto so 3 s depois de tocar) --
// `pos` e o lugar de verdade; `dito`, o que ele conta de 250 em 250 ms desde a
// abertura (logo depois do pronto ainda pode ser 0).
static struct {
  char url[LMA_URL_MAX]; int ativo, pausa, pronto, falhou, fim, retomada, quadros, cedo, andou, vai; double pos, dito, dur, menor, alvo; Uint32 desde, pouso;
} T;
static int surdo;                    // LG e Samsung: pausa e salto antes do pronto se perdem
// Como a TV salta: na LG (e no Android) o lugar novo e dito na hora; na Samsung
// so `demora` ms depois. `segura`: a de 2018 a 2020 guarda o salto ate a musica
// andar. `antigo`: a do .wgt diz o novo ate o quadro seguinte, e volta ao antigo.
// `cedo`: na LG a tecla Tocar conta como "tocando" antes de o tocador abrir.
static struct { const char *nome; Uint32 demora; int segura, antigo, cedo; } tv = { "", 0, 0, 0, 0 };
static int paradoNoSalto;            // o que ela diz nao anda enquanto o salto nao acaba (a do .tpk)
static int recusaLugar, naoSalta; static double durFaixa = 200.0;
static int abrir(const char *u, double s, int retomada) {
  memset(&T, 0, sizeof T);
  snprintf(T.url, sizeof T.url, "%s", u); T.ativo = 1; T.pos = s; T.retomada = retomada; T.menor = 1e9;
  return 1;
}
int video_iniciar_auto(void) { return 1; }
int video_tocar(const char *u) { return abrir(u, 0, -1); }
int video_tocar_posicao(const char *u, double s) { return recusaLugar ? abrir(u, 0, -1) : abrir(u, naoSalta ? 0 : s, 1); }
int video_retomada_inicial_estado(void) { return T.retomada; }
void video_parar(void) { T.ativo = T.pronto = 0; }
void video_pausar(int p) { if (tv.cedo && !T.pronto) T.cedo = !p; if (T.pronto || !surdo) T.pausa = p; }
void video_buscar(double s) {
  if (!T.pronto && surdo) return;
  if (!tv.demora) { T.pos = T.dito = naoSalta ? 0 : s; return; }
  T.vai = 1; T.alvo = s; T.pouso = SDL_GetTicks() + tv.demora;
  if (tv.antigo) T.dito = s;
}
double video_pos(void) { return T.pronto ? T.dito : 0; }
double video_duracao(void) { return T.pronto ? T.dur : 0; }
int video_tocando(void) { return T.ativo && (T.pronto || T.cedo) && !T.pausa && !T.fim; }
int video_pronto(void) { return surdo ? T.pronto : video_tocando() && T.desde && SDL_GetTicks() - T.desde >= 3000u; }
int video_ativo(void) { return T.ativo; }
int video_falhou(void) { return T.falhou; }
int video_terminou(void) { return T.fim; }
const char *video_url_atual(void) { return T.url; }
static int soSom, trocasSom;
void video_so_som(int s) { soSom = s; trocasSom++; }
int video_quadro_visto(void) { return T.pronto && !soSom; }
void video_volume(int v) { (void)v; }
void video_velocidade(int v) { (void)v; }
int video_velocidade_suportada(void) { return 1; }
void video_definir_cabecalhos(const char *c) { (void)c; }
void video_definir_dv(int d) { (void)d; }
void video_definir_mp4(int m) { (void)m; }
void video_definir_recorte_tempo(const char *u, double i, double f) { (void)u; (void)i; (void)f; }
// Seamless song<->video switch: off by default here, so the version-switch tests above
// take the old path. A test can set preLiga=1 to exercise the warm-up+swap.
static int preLiga, preChamado, preAdotou; static unsigned preTok; static Uint32 preProntoEm;
int ajustes_fonte_precarregar(void) { return preLiga; }
int ptv_gpu_fraca_atual(void) { return 0; }
int video_precarregar(const char *u, const char *c, double s, double p, int b, int m, unsigned t, const char *a2, int k) { (void)u; (void)c; (void)s; (void)p; (void)b; (void)m; (void)a2; (void)k; preTok = t; preChamado++; preProntoEm = SDL_GetTicks() + 30; return 1; }
int video_precarregar_estado(unsigned t) { return t && t == preTok && SDL_GetTicks() >= preProntoEm ? 2 : 1; }
void video_precarregar_adotar(unsigned t) { (void)t; preAdotou++; }
void video_precarregar_cancelar(unsigned t) { if (t == preTok) preTok = 0; }
static void quadro(void) {
  assentar(); SDL_Delay(50);
  if (T.ativo && ++T.quadros == 3) { if (strstr(T.url, "ruim")) T.falhou = 1; else { T.pronto = 1; T.dur = strstr(T.url, ".mp4") ? 230.0 : durFaixa; } }
  if (T.pronto && video_tocando()) {
    if (!T.desde) T.desde = SDL_GetTicks();
    if (T.pos < T.menor) T.menor = T.pos;      // o que se ouviu mais perto do comeco
    if ((T.pos += 0.05) >= T.dur) T.fim = 1;
    T.andou = 1;
  }
  if (T.vai && tv.segura && !T.andou) T.pouso = SDL_GetTicks() + tv.demora;
  if (T.vai && (Sint32)(SDL_GetTicks() - T.pouso) >= 0) { T.vai = 0; T.pos = T.dito = T.alvo; }
  if ((T.quadros % 5 == 0 && !(paradoNoSalto && T.vai)) || (T.vai && tv.antigo)) T.dito = T.pos;
  lmus_passo(1);
}
#define ATE(x) do { for (int q_ = 0; q_ < 4000 && !(x); q_++) quadro(); CHECA(x); } while (0)
static void quadros(int n) { while (n--) quadro(); }
// Um segundo depois de ela abrir, mais o que a TV demora num salto.
static void assentada(void) { quadros(20 + (int)(tv.demora / 50u)); }

static char A[16], B[16], C[16], D[16];
static void por(const char *link, char *chave) {
  LmaCheque c; LmaVista v[LMA_MAX]; int i;
  lmaddon_checar(link, NULL);
  assentar(); lmaddon_cheque(&c); CHECA(c.estado != LMC_RODANDO);
  i = lmaddon_adicionar(); lmaddon_lista(v, LMA_MAX);
  CHECA(i >= 0); snprintf(chave, 16, "%s", i >= 0 ? v[i].chave : "");
}
static LtItem musica(const char *id, const char *t, long dur) { LtItem i; memset(&i, 0, sizeof i); snprintf(i.id, sizeof i.id, "%s", id); snprintf(i.titulo, sizeof i.titulo, "%s", t); snprintf(i.canal, sizeof i.canal, "Neon Coast"); i.duracao = dur; return i; }
static int de(const char *ch) { return lmus_estado() == LM_TOCANDO && !strcmp(lmus_fonte(), ch); }
static LtItem doAddon(const char *q, const char *ch, char host) {
  LmaAchado a[60]; int n; LtItem it;
  memset(&it, 0, sizeof it);
  soDe = host; lmaddon_buscar(q);
  assentar(); CHECA(!lmaddon_buscando()); soDe = 0;
  n = lmaddon_achados(a, 60);
  for (int i = 0; i < n; i++) if (!strcmp(a[i].chave, ch) && !it.id[0]) it = a[i].it;
  CHECA(it.id[0]);
  return it;
}

// Toca `m` de onde for a vez dela e leva a 1:30.
static void emUmMinutoEMeio(const LtItem *m, const char *ch) {
  lmaddon_escolher(m->id, ""); lmus_tocar_lista(m, 1, 0); ATE(de(ch)); ATE(video_tocando()); quadros(10);
  lmus_buscar(90); quadros(3); CHECA(lmus_pos() > 89 && lmus_pos() < 91);
}
static void trocarPara(const LtItem *m, const char *ch) { lmaddon_escolher(m->id, ch); lmus_fonte_mudou(); ATE(!strcmp(lmus_fonte(), ch)); }
#define PERTO(x, a) ((x) > (a) - 0.5 && (x) < (a) + 3.0)
// A pessoa mexe na barra enquanto a fonte nova ainda e procurada ou abre: vale o
// lugar que ela escolheu, contado de onde a musica estava, e a barra nao volta ao 0:00.
static void saltosAoAbrir(const LtItem *m) {
  emUmMinutoEMeio(m, A); trocarPara(m, B);
  CHECA(!T.pronto && PERTO(lmus_pos(), 90)); lmus_buscar(lmus_pos() + 10); CHECA(PERTO(lmus_pos(), 100));
  assentada(); CHECA(de(B) && PERTO(T.pos, 100) && PERTO(lmus_pos(), 100)); if (!surdo) CHECA(T.menor > 99);
  // Tres vezes, uma delas ja antes de a fonte nova responder.
  emUmMinutoEMeio(m, A); lmaddon_escolher(m->id, B); lmus_fonte_mudou();
  CHECA(lmus_estado() == LM_RESOLVENDO && PERTO(lmus_pos(), 90)); lmus_buscar(lmus_pos() + 10); CHECA(PERTO(lmus_pos(), 100));
  ATE(!strcmp(lmus_fonte(), B)); lmus_buscar(lmus_pos() + 10); quadros(1); lmus_buscar(lmus_pos() + 10);
  assentada(); CHECA(de(B) && PERTO(T.pos, 120));
  // Para tras tambem, ate o comeco.
  emUmMinutoEMeio(m, A); trocarPara(m, B); lmus_buscar(20); assentada(); CHECA(PERTO(T.pos, 20));
  emUmMinutoEMeio(m, A); trocarPara(m, B); lmus_buscar(-5); assentada(); CHECA(T.pos < 3 && lmus_pos() < 3);
  // Essa fonte nao toca: a seguinte abre no lugar escolhido.
  ruim = "b.test"; emUmMinutoEMeio(m, A); trocarPara(m, B); lmus_buscar(120);
  ATE(!strcmp(lmus_fonte(), A)); assentada(); CHECA(de(A) && PERTO(T.pos, 120)); ruim = "";
  // Uma musica que ainda abre pela primeira vez: o mesmo.
  lmaddon_escolher(m->id, ""); lmus_tocar_lista(m, 1, 0); ATE(de(A)); CHECA(!T.pronto); lmus_buscar(60); assentada();
  CHECA(de(A) && PERTO(T.pos, 60) && PERTO(lmus_pos(), 60));
  // "Anterior" com a fonte nova abrindo no 1:30 volta ao comeco DESTA musica.
  { LtItem d[2], at; d[0] = *m; d[1] = *m; snprintf(d[0].id, sizeof d[0].id, "outra");
    lmus_tocar_lista(d, 2, 1); ATE(de(A)); ATE(video_tocando()); quadros(10); lmus_buscar(90); quadros(3); trocarPara(m, B);
    lmus_anterior(); assentada(); CHECA(lmus_atual(&at) && !strcmp(at.id, m->id) && de(B) && T.pos < 3); }
  // Pausada (logo no comeco ou no meio), a fonte nova fica parada e nao toca sozinha.
  for (int k = 0; k < 2; k++) {
    lmaddon_escolher(m->id, ""); lmus_tocar_lista(m, 1, 0); ATE(de(A)); ATE(video_tocando()); quadros(30);
    if (k) lmus_buscar(90);
    quadros(2); lmus_alternar_pausa(); trocarPara(m, B); quadros(60);
    CHECA(lmus_estado() == LM_PAUSADO && !video_tocando() && PERTO(lmus_pos(), k ? 90 : 0));   // antes dos 3 s, do comeco
    lmus_alternar_pausa(); assentada(); CHECA(de(B) && PERTO(T.pos, k ? 90.5 : 0.5));
  }
}
// O lugar pedido vale para tudo ate o tocador la chegar: para a barra, para o
// salto seguinte, para "Anterior" e para a fonte que assumir se esta cair.
static void lugarPedido(const LtItem *m) {
  LtItem d[2], at; double p;
  // Outra fonte: a barra nunca volta atras, nem com ela ja aberta e o salto a caminho.
  emUmMinutoEMeio(m, A); lmaddon_escolher(m->id, B); lmus_fonte_mudou();
  for (int i = 0; i < 60; i++) { quadro(); if (lmus_pos() < 89) { CHECA(!"a barra voltou atras"); break; } }
  CHECA(de(B) && T.pos > 89 && T.pos < 95);
  // Um +10 com ela abrindo e outro logo depois do pronto, com o primeiro salto ainda a caminho.
  emUmMinutoEMeio(m, A); trocarPara(m, B); lmus_buscar(lmus_pos() + 10); ATE(T.pronto); lmus_buscar(lmus_pos() + 10);
  assentada(); CHECA(de(B) && PERTO(T.pos, 110) && PERTO(lmus_pos(), 110));
  // Ela cai nesse mesmo momento: a outra continua de la.
  emUmMinutoEMeio(m, A); trocarPara(m, B); ATE(T.pronto); T.falhou = 1; ATE(de(A)); assentada(); CHECA(PERTO(T.pos, 90) && PERTO(lmus_pos(), 90));
  // Pausada: fica la o tempo que for preciso, +10 conta de la, e Tocar toca de la.
  emUmMinutoEMeio(m, A); lmus_alternar_pausa(); trocarPara(m, B); quadros(400);
  CHECA(lmus_estado() == LM_PAUSADO && !video_tocando() && PERTO(lmus_pos(), 90)); lmus_buscar(lmus_pos() + 10); quadros(400);
  CHECA(!video_tocando() && PERTO(lmus_pos(), 100)); lmus_alternar_pausa(); quadros(1); CHECA(PERTO(lmus_pos(), 100));
  assentada(); CHECA(de(B) && PERTO(T.pos, 100) && PERTO(lmus_pos(), 100));
  // Tocar com ela ainda abrindo; e Tocar e Pausar outra vez.
  emUmMinutoEMeio(m, A); lmus_alternar_pausa(); trocarPara(m, B); quadros(1); CHECA(!T.pronto); lmus_alternar_pausa(); assentada();
  CHECA(de(B) && PERTO(T.pos, 90) && PERTO(lmus_pos(), 90));
  emUmMinutoEMeio(m, A); lmus_alternar_pausa(); trocarPara(m, B); lmus_alternar_pausa(); quadros(1); CHECA(!T.pronto); lmus_alternar_pausa(); quadros(100);
  CHECA(lmus_estado() == LM_PAUSADO && !video_tocando() && PERTO(lmus_pos(), 90));
  // No comeco da musica, ou depois de voltar ao comeco, com a fonte nova ainda procurada.
  lmaddon_escolher(m->id, ""); lmus_tocar_lista(m, 1, 0); ATE(de(A)); ATE(T.pronto); quadros(20);
  lmaddon_escolher(m->id, B); lmus_fonte_mudou(); CHECA(lmus_estado() == LM_RESOLVENDO); lmus_buscar(60); CHECA(PERTO(lmus_pos(), 60));
  ATE(de(B)); assentada(); CHECA(PERTO(T.pos, 60));
  lmus_buscar(8); assentada(); lmaddon_escolher(m->id, A); lmus_fonte_mudou(); CHECA(lmus_estado() == LM_RESOLVENDO);
  lmus_buscar(lmus_pos() - 10); CHECA(lmus_pos() < 0.1); lmus_buscar(lmus_pos() + 10); lmus_buscar(lmus_pos() + 10); CHECA(PERTO(lmus_pos(), 20));
  lmus_buscar(9999); CHECA(lmus_pos() <= 200); lmus_buscar(20);   // nunca alem do fim
  ATE(de(A)); assentada(); CHECA(PERTO(T.pos, 20) && PERTO(lmus_pos(), 20));
  // "Anterior" com ela ainda procurada: o comeco desta musica, e so depois a de antes.
  d[0] = *m; d[1] = *m; snprintf(d[0].id, sizeof d[0].id, "outra");
  for (int k = 1; k < 3; k++) {
    lmaddon_escolher(m->id, ""); lmus_tocar_lista(d, 2, 1); ATE(de(A)); ATE(T.pronto); lmus_buscar(90); assentada();
    lmaddon_escolher(m->id, B); lmus_fonte_mudou(); CHECA(lmus_estado() == LM_RESOLVENDO);
    for (int i = 0; i < k; i++) { lmus_anterior(); CHECA(lmus_pos() < 0.1); }
    CHECA(lmus_atual(&at) && !strcmp(at.id, k == 1 ? m->id : "outra")); ATE(lmus_estado() == LM_TOCANDO); assentada(); CHECA(T.pos < 3);
  }
  // Sem trocar de fonte: dois saltos seguidos somam-se, para a frente e para tras...
  emUmMinutoEMeio(m, A); assentada(); p = T.pos;
  lmus_buscar(lmus_pos() + 10); lmus_buscar(lmus_pos() + 10); if (!tv.antigo) lmus_passo(1);
  CHECA(PERTO(lmus_pos(), p + 20)); quadros(1); CHECA(PERTO(lmus_pos(), p + 20)); assentada(); CHECA(PERTO(T.pos, p + 20) && PERTO(lmus_pos(), p + 20));
  p = T.pos; lmus_buscar(lmus_pos() - 10); if (!tv.antigo) lmus_passo(1);
  CHECA(PERTO(lmus_pos(), p - 10)); quadros(1); lmus_buscar(lmus_pos() - 10); quadros(1); CHECA(PERTO(lmus_pos(), p - 20)); assentada(); CHECA(PERTO(T.pos, p - 20) && PERTO(lmus_pos(), p - 20));
  // ... e a barra segue a musica depois disso.
  quadros(200); CHECA(lmus_pos() > p - 20 + 9 && lmus_pos() - T.pos < 0.3 && T.pos - lmus_pos() < 0.3);
  // "Anterior" duas vezes seguidas: o comeco, e a de antes.
  lmus_tocar_lista(d, 2, 1); ATE(de(A)); ATE(T.pronto); lmus_buscar(90); assentada();
  lmus_anterior(); CHECA(lmus_pos() < 0.1 && lmus_atual(&at) && !strcmp(at.id, m->id)); lmus_anterior(); CHECA(lmus_atual(&at) && !strcmp(at.id, "outra"));
  // Um -10 lento: a TV diz o lugar antigo ate acabar, e a barra nunca volta a ele.
  if (tv.demora && !tv.antigo) {
    Uint32 antes = tv.demora;
    emUmMinutoEMeio(m, A); assentada(); p = T.pos; tv.demora = 7900u; paradoNoSalto = 1; lmus_buscar(lmus_pos() - 10);
    for (int i = 0; i < 180; i++) { quadro(); if (!PERTO(lmus_pos(), p - 10)) { CHECA(!"a barra mostrou o lugar antigo"); break; } }
    quadros(20); CHECA(PERTO(T.pos, p - 10) && PERTO(lmus_pos(), p - 10)); tv.demora = antes; paradoNoSalto = 0;
  }
  // Um salto que a TV nunca faz: a barra volta a dizer onde a musica esta.
  if (tv.demora) {
    Uint32 antes = tv.demora;
    emUmMinutoEMeio(m, A); assentada(); tv.demora = 3600000u; lmus_buscar(180); quadros(40); CHECA(PERTO(lmus_pos(), 180));
    quadros(160); CHECA(T.pos > 95 && T.pos < 110 && lmus_pos() - T.pos < 0.3 && T.pos - lmus_pos() < 0.3); tv.demora = antes;
  }
}
// Toques ao acaso (saltos, pausa, troca de fonte, a fonte que cai): a barra diz
// sempre o ultimo lugar pedido mais o que tocou desde entao, e a musica acaba la.
#ifndef SEMENTE
#define SEMENTE 7
#endif
static void aoAcaso(const LtItem *m, unsigned s) {
  const char *f = A;
  double quer = 90; Uint32 desde = 0; int caiu = 0, antes = falhas;
#define SORTE(n) ((int)((s = s * 1103515245u + 12345u) >> 16) % (n))
  // Na Samsung um salto de menos de 2,5 s nao se distingue de "ja chegou".
  const double folga = tv.demora ? 2.6 : 0.6;
#define NO_LUGAR(x) ((x) > quer - folga && (x) < quer + (SDL_GetTicks() - desde) / 1000.0 + folga)
  emUmMinutoEMeio(m, A);
  for (int v = 0; v < 200 && falhas == antes; v++) {
    lmus_buscar(quer = 40 + SORTE(100)); desde = SDL_GetTicks();
    for (int k = 1 + SORTE(8); k > 0; k--) {
      double p = lmus_pos();
      int o = SORTE(8);
      if (o < 2 && p < 160) { lmus_buscar(quer = p + 10); desde = SDL_GetTicks(); }
      else if (o == 2 && p > 20) { lmus_buscar(quer = p - 10); desde = SDL_GetTicks(); }
      else if (o == 3) lmus_alternar_pausa();
      else if (o == 4) { f = f == A ? B : A; lmaddon_escolher(m->id, f); lmus_fonte_mudou(); caiu = 0; }
      else if (o == 5 && !caiu && T.pronto && lmus_estado() != LM_RESOLVENDO) { T.falhou = 1; caiu = 1; quadros(1); }
      CHECA(NO_LUGAR(lmus_pos())); quadros(SORTE(3) ? SORTE(8) : SORTE(60)); CHECA(NO_LUGAR(lmus_pos()));
    }
    ATE(lmus_estado() != LM_RESOLVENDO && T.pronto); quadros(2); CHECA(video_tocando() == (lmus_estado() == LM_TOCANDO));
    if (lmus_estado() == LM_PAUSADO) lmus_alternar_pausa();
    assentada(); CHECA(lmus_estado() == LM_TOCANDO && NO_LUGAR(T.pos) && NO_LUGAR(lmus_pos()) && lmus_pos() - T.pos < 0.3 && T.pos - lmus_pos() < 0.3);
    if (falhas != antes) printf("  ^ ao acaso, volta %d\n", v);
  }
}
// LG e Samsung: sem YouTube Music, e surdas antes do pronto.
static int outrasTvs(void) {
  static const struct { const char *nome; Uint32 demora; int segura, antigo, cedo; } TVS[] = {
    { "LG", 0, 0, 0, 1 }, { "Samsung", 800, 0, 0, 0 }, { "Samsung de 2018 a 2020", 800, 1, 0, 0 }, { "Samsung .wgt", 1200, 0, 1, 0 } };
  LtItem m;
  surdo = 1;
  por("https://a.test", A); por("https://b.test", B);
  m = doAddon("night drive", A, 'a');
  for (size_t i = 0; i < sizeof TVS / sizeof *TVS; i++) {
    int antes = falhas;
    memcpy(&tv, &TVS[i], sizeof tv);
    saltosAoAbrir(&m); lugarPedido(&m); aoAcaso(&m, SEMENTE);
    lmus_parar(); assentar();
    if (falhas != antes) printf("  ^ %s\n", tv.nome);
  }
  if (falhas) { printf("lmusica_fontes (LG, Samsung): %d falha(s)\n", falhas); return 1; }
  printf("lmusica_fontes (LG, Samsung): ok\n");
  return 0;
}

// O CORACAO numa musica de addon: ela salva a mesma do YouTube Music, e o par demora.
static void achadosDe(const char *q, LmaAchado *h) {
  soDe = 'a'; lmaddon_buscar(q); assentar(); soDe = 0;
  CHECA(lmaddon_achados(h, 8) == 5);
}
static void esperar(int n) { for (int i = 0; i < n; i++) { quadro(); lmus_salvar_passo(); } }
#define SALVA(id) ltbib_depois_tem(&bib, id)
static void coracoes(void) {
  LmaAchado h[8];
  LtItem yt = musica("YTpar", "Night Drive", 201), x;
  ltbib_zerar(&bib);
  // Seguidos, com o par ainda procurado: nenhum se perde, e dois toques na mesma sao um so.
  achadosDe("coracoes-a", h); fio_mudar(&buscaLenta, 1);
  for (int i = 0; i < 3; i++) { CHECA(!lmus_salvar_alternar(&h[i].it)); CHECA(!lmus_salvar_alternar(&h[i].it)); }
  quadros(3); lmus_salvar_passo(); CHECA(!bib.nDepois); fio_mudar(&buscaLenta, 0); esperar(200);
  CHECA(bib.nDepois == 3 && SALVA("YTpar") && SALVA("YTcais") && SALVA("YTchuva") && lmus_salva(h[0].it.id));
  // Com o par ja sabido, o coracao cheio tira e o vazio poe, logo.
  CHECA(lmus_salvar_alternar(&h[0].it) && !SALVA("YTpar") && !lmus_salva(h[0].it.id)); CHECA(lmus_salvar_alternar(&h[0].it) && SALVA("YTpar"));
  // Duas copias da mesma musica a espera: fica salva (a segunda nao tira a primeira).
  ltbib_zerar(&bib); achadosDe("coracoes-b", h); fio_mudar(&buscaLenta, 1);
  lmus_salvar_alternar(&h[0].it); lmus_salvar_alternar(&h[3].it); fio_mudar(&buscaLenta, 0); esperar(200);
  CHECA(bib.nDepois == 1 && SALVA("YTpar") && lmus_salva(h[0].it.id) && lmus_salva(h[3].it.id));
  // Uma a espera, e o coracao na do YouTube Music: tambem fica.
  ltbib_zerar(&bib); achadosDe("coracoes-c", h); fio_mudar(&buscaLenta, 1);
  lmus_salvar_alternar(&h[0].it); CHECA(lmus_salvar_alternar(&yt) && SALVA("YTpar")); fio_mudar(&buscaLenta, 0); esperar(200);
  CHECA(bib.nDepois == 1 && SALVA("YTpar"));
  // Ja salva antes pelo YouTube Music: o coracao, que aparecia vazio, enche; o toque seguinte tira.
  ltbib_zerar(&bib); lmus_salvar_alternar(&yt); achadosDe("coracoes-d", h); CHECA(SALVA("YTpar") && !lmus_salva(h[0].it.id)); lmus_salvar_alternar(&h[0].it); esperar(100);
  CHECA(SALVA("YTpar") && lmus_salva(h[0].it.id)); CHECA(lmus_salvar_alternar(&h[0].it) && !bib.nDepois);
  // O de quem saiu nao vai para outra pessoa.
  ltbib_zerar(&bib); achadosDe("coracoes-e", h); fio_mudar(&buscaLenta, 1);
  lmus_salvar_alternar(&h[1].it); quem = "bob"; lmus_salvar_alternar(&h[4].it); fio_mudar(&buscaLenta, 0); esperar(200); quem = "ana";
  CHECA(bib.nDepois == 1 && SALVA("YTnorte"));
  // Dezesseis esperam; o seguinte avisa em vez de sumir, e a do YouTube Music nao precisa de lugar.
  ltbib_zerar(&bib); achadosDe("coracoes-f", h); fio_mudar(&buscaLenta, 1); x = h[2].it;
  for (int i = 0; i < 16; i++) { snprintf(x.id, sizeof x.id, "adn:cheia%02d", i); lmus_salvar_alternar(&x); }
  avisosInfo = 0; lmus_salvar_alternar(&h[1].it); CHECA(avisosInfo == 1);
  CHECA(lmus_salvar_alternar(&yt) && SALVA("YTpar")); gravadas = 0; fio_mudar(&buscaLenta, 0); esperar(900);
  CHECA(bib.nDepois == 2 && SALVA("YTchuva") && !SALVA("YTcais") && gravadas == 1);
  lmus_salvar_alternar(&h[1].it); esperar(100); CHECA(SALVA("YTcais"));      // e ha lugar outra vez
}

// The song and its official video. The video has 10 s of story before the music and 20 s in the middle (100 to 120).
#define NO_CLIPE() (lmus_versao() == LMK_CLIPE && strstr(T.url, CLIPE ".mp4") && lmus_estado() == LM_TOCANDO)
static void versoes(void) {
  LtItem s = musica(MUSICA, "Night Drive", 200), k = musica(CLIPE, "Neon Coast - Night Drive (Official Video)", 230), at, l[2];
  LmusEncaixe e;
  trechos = "[{\"category\":\"music_offtopic\",\"actionType\":\"skip\",\"segment\":[0,10]},{\"category\":\"music_offtopic\",\"actionType\":\"skip\",\"segment\":[100,120]}]";
  radioFim = 0; soDe = 0;
  // The song plays; the pair is found while a page asks; the words are the song's.
  lmus_tocar_lista(&s, 1, 0); ATE(de(A)); ATE(lmus_versoes()); CHECA(!strcmp(lmus_clipe_id(), CLIPE) && lmus_versao() == LMK_MUSICA);
  lmus_letra_pedir(); CHECA(!pal.desta && !strcmp(pal.id, MUSICA) && !strcmp(lmus_letra_id(), MUSICA));
  // To the video from 1:30: the same place of the song is 1:40 in it. And back.
  assentada(); lmus_buscar(90); quadros(5); lmus_versao_trocar(LMK_CLIPE); CHECA(lmus_versao() == LMK_CLIPE && PERTO(lmus_pos(), 90));
  ATE(NO_CLIPE()); assentada(); CHECA(PERTO(T.pos, 100) || PERTO(T.pos, 120));   // 90 s of music is right at the break
  lmus_buscar(130); assentada(); CHECA(PERTO(T.pos, 130));
  { int ms = lmus_letra_ms(); CHECA(ms > 99000 && ms < 103500); }
  lmus_letra_pedir(); CHECA(!pal.desta && !strcmp(pal.id, MUSICA) && pal.dur == 200);
  CHECA(lmus_encaixe(&e) && e.casa && e.clipe == 230 && e.musica == 200 && e.fora == 30 && e.n == 2);
  lmus_letra_ir(50000); assentada(); CHECA(PERTO(T.pos, 60));
  lmus_letra_ajustar(500); CHECA(!strcmp(ajusteDe, CLIPE) && lmus_letra_ajuste() == 500); lmus_letra_ajustar(0);
  CHECA(lmus_atual(&at) && !strcmp(at.titulo, "Night Drive") && at.duracao == 200);
  // Nobody looks at the picture: only the sound. Somebody does: the picture comes back.
  { int n = trocasSom; quadros(60); CHECA(soSom == 1 && trocasSom == n + (n ? 0 : 1)); }
  lmus_clipe_ver(); quadros(2); CHECA(!soSom && !lmus_clipe_imagem()); for (int i = 0; i < 40; i++) { lmus_clipe_ver(); quadro(); }
  CHECA(lmus_clipe_visivel() == (legacytube_disponivel() ? 1 : 0));
  lmus_buscar(130); quadros(5); lmus_versao_trocar(LMK_MUSICA); ATE(de(A)); assentada(); CHECA(lmus_versao() == LMK_MUSICA && PERTO(T.pos, 101) && !soSom);
  // Paused, the other one opens paused.
  lmus_alternar_pausa(); lmus_versao_trocar(LMK_CLIPE); quadros(60); CHECA(lmus_versao() == LMK_CLIPE && lmus_estado() == LM_PAUSADO && !video_tocando());
  lmus_alternar_pausa(); ATE(NO_CLIPE());
  // The switch was for this song only.
  l[0] = s; l[1] = musica("yt00000009", "Quiet Harbour", 150); lmus_tocar_lista(l, 2, 0); ATE(lmus_estado() == LM_TOCANDO); lmus_versao_trocar(LMK_CLIPE); ATE(NO_CLIPE());
  lmus_proxima(); ATE(lmus_estado() == LM_TOCANDO); CHECA(lmus_versao() == LMK_MUSICA);
  // The video that does not open gives the song, from the same place.
  lmus_tocar_lista(&s, 1, 0); ATE(de(A)); ATE(lmus_versoes()); assentada(); lmus_buscar(60); quadros(5); clipeRuim = 1; avisosInfo = 0;
  lmus_versao_trocar(LMK_CLIPE); quadros(80); clipeRuim = 0; ATE(de(A)); assentada(); CHECA(lmus_versao() == LMK_MUSICA && avisosInfo == 1 && T.pos > 59 && T.pos < 70);
  // "Song": an official video somebody opened gives its song, with its name.
  lmus_tocar_lista(&k, 1, 0); ATE(lmus_estado() == LM_TOCANDO); CHECA(lmus_versao() == LMK_MUSICA && lmus_atual(&at) && !strcmp(at.id, CLIPE) && !strcmp(at.titulo, "Night Drive"));
  lmus_letra_pedir(); CHECA(!pal.desta && !strcmp(pal.id, MUSICA) && pal.dur == 200);
  // "What I chose": the video. "Official video": also from the song. Away from Wi-Fi: the song.
  primeiro = 2; lmus_tocar_lista(&k, 1, 0); ATE(NO_CLIPE());
  lmus_tocar_lista(&s, 1, 0); ATE(de(A)); CHECA(lmus_versao() == LMK_MUSICA);
  primeiro = 1; lmus_tocar_lista(&s, 1, 0); ATE(NO_CLIPE());
  { int n = trocasSom; aoSair = 1; lmus_tocar_lista(&s, 1, 0); ATE(NO_CLIPE()); n = trocasSom; quadros(100); CHECA(trocasSom == n); aoSair = 0; }
  soWifi = celular = 1; lmus_tocar_lista(&s, 1, 0); ATE(de(A)); lmus_versao_trocar(LMK_CLIPE); ATE(NO_CLIPE()); soWifi = celular = 0;
  // Without the parts nobody can say where the music is: words of this very length, or none that move.
  trechos = NULL; lmus_tocar_lista(&s, 1, 0); ATE(NO_CLIPE()); ATE(lmus_versoes()); lmus_letra_pedir();
  CHECA(pal.desta && !strcmp(pal.id, CLIPE) && pal.dur == 230 && lmus_encaixe(&e) && !e.casa);
  assentada(); lmus_buscar(50); assentada(); { int ms = lmus_letra_ms(); CHECA(ms > 49000 && ms < 54000); }
  // Somebody's upload has no pair, and no words of another length.
  primeiro = 0; { LtItem u = musica("uploaduplo1", "Night Drive live at home", 260); lmus_tocar_lista(&u, 1, 0); ATE(lmus_estado() == LM_TOCANDO); quadros(5); CHECA(!lmus_versoes()); lmus_letra_pedir(); CHECA(pal.desta); }
  // Repeating one song that was switched: the video again.
  trechos = NULL; lmus_tocar_lista(&s, 1, 0); ATE(de(A)); while (lmus_repeticao() != LM_REP_UMA) lmus_repetir_ciclar();
  lmus_versao_trocar(LMK_CLIPE); ATE(NO_CLIPE()); quadros(5); T.fim = 1; quadros(5); ATE(NO_CLIPE() && !T.fim); while (lmus_repeticao() != LM_REP_NAO) lmus_repetir_ciclar();
  // Seamless switch (preload on): the song keeps playing while the video warms up, then swaps in at the same place.
  preLiga = 0; trechos = NULL; lmus_tocar_lista(&s, 1, 0); ATE(lmus_estado() == LM_TOCANDO); ATE(lmus_versoes());
  if (lmus_versao() != LMK_MUSICA) lmus_versao_trocar(LMK_MUSICA);
  ATE(de(A)); assentada(); lmus_buscar(90); quadros(5);
  preLiga = 1;
  { int pc = preChamado, pa = preAdotou;
    lmus_versao_trocar(LMK_CLIPE);
    CHECA(lmus_versao() == LMK_MUSICA && de(A));                       // the sound has not been cut
    ATE(preChamado == pc + 1);                                         // resolved, now warming up the video
    ATE(NO_CLIPE());                                                   // adopted, seamlessly
    CHECA(preAdotou == pa + 1 && PERTO(lmus_pos(), 90)); }
  preLiga = 0;
}

int main(int c, char **v) {
  LtItem m, l[2], x;
  snprintf(pasta, sizeof pasta, "%s", c > 1 ? v[1] : ".");
  if (!legacytube_disponivel()) return outrasTvs();
  por("https://a.test", A); por("https://b.test", B); por("https://c.test", C);
  m = musica("yt00000001", "Night Drive", 200);

  // Uma musica escolhida no grupo do YouTube Music toca de la, mas so dessa vez.
  lmus_tocar_lista(&m, 1, 0); ATE(de(A));
  lmus_tocar_lista_de(&m, 1, 0, LMA_YT); ATE(de(LMA_YT)); CHECA(lmus_so_desta_vez());
  lmus_tocar_lista(&m, 1, 0); ATE(de(A)); CHECA(!lmus_so_desta_vez());
  // Mesmo que ela ja estivesse pronta como a proxima da fila, vinda do addon.
  l[0] = musica("yt00000002", "Night Drive", 200); l[1] = m;
  lmus_tocar_lista(l, 2, 0); ATE(de(A)); T.pos = 180; quadros(200);
  lmus_tocar_lista_de(l, 2, 1, LMA_YT); ATE(de(LMA_YT));

  // "Tocar de" com a musica PAUSADA: troca de lugar, fica no ponto e fica pausada.
  lmus_tocar_lista(&m, 1, 0); ATE(de(A)); ATE(video_pronto()); lmus_buscar(90); quadros(3); lmus_alternar_pausa();
  lmaddon_escolher(m.id, B); lmus_fonte_mudou();
  ATE(!strcmp(lmus_fonte(), B)); quadros(100);
  CHECA(lmus_estado() == LM_PAUSADO && T.pausa && T.menor > 1e8 && lmus_pos() > 89 && lmus_pos() < 92);
  lmus_alternar_pausa(); quadros(20); CHECA(de(B) && T.menor > 89 && T.pos < 95);
  // Tocando: segue do mesmo ponto, sem tocar o comeco antes do salto.
  lmaddon_escolher(m.id, A); lmus_fonte_mudou(); ATE(de(A)); quadros(20); CHECA(T.menor > 89 && T.pos > 89);
  // Uma casca antiga que recusa abrir no ponto: o salto vem depois.
  recusaLugar = 1; lmus_alternar_pausa(); lmaddon_escolher(m.id, B); lmus_fonte_mudou(); ATE(!strcmp(lmus_fonte(), B)); quadros(20);
  CHECA(lmus_estado() == LM_PAUSADO && T.pausa); lmus_alternar_pausa(); quadros(20); CHECA(de(B) && T.pos > 89);
  // A pessoa busca outro lugar antes desse salto: vale o dela.
  lmus_alternar_pausa(); lmaddon_escolher(m.id, A); lmus_fonte_mudou(); ATE(!strcmp(lmus_fonte(), A)); lmus_buscar(30);
  lmus_alternar_pausa(); quadros(20); CHECA(de(A) && T.pos > 29 && T.pos < 40); recusaLugar = 0;
  // Tocar durante a troca: ela toca quando chega.
  lmus_alternar_pausa(); lmaddon_escolher(m.id, B); lmus_fonte_mudou(); CHECA(lmus_estado() == LM_RESOLVENDO);
  lmus_alternar_pausa(); ATE(de(B)); CHECA(!T.pausa);
  // O link cai com ela pausada: outra fonte assume, ainda pausada.
  lmus_alternar_pausa(); T.falhou = 1; ATE(!strcmp(lmus_fonte(), A)); quadros(10); CHECA(lmus_estado() == LM_PAUSADO && T.pausa);
  // Uma fonte que nao sabe saltar recomeca do 0:00, e a barra diz isso logo.
  lmus_alternar_pausa(); quadros(5); lmus_buscar(90); quadros(5); CHECA(PERTO(lmus_pos(), 90)); naoSalta = 1;
  lmaddon_escolher(m.id, B); lmus_fonte_mudou(); ATE(de(B)); quadros(20); CHECA(T.pos < 3 && lmus_pos() < 3);
  lmus_buscar(90); quadros(20); CHECA(T.pos < 3 && lmus_pos() < 3); naoSalta = 0;
  // E a proxima musica comeca tocando.
  lmus_tocar_lista(l, 1, 0); ATE(de(A)); CHECA(!T.pausa);
  saltosAoAbrir(&m); lugarPedido(&m); aoAcaso(&m, SEMENTE);

  // Um clipe com o comeco sem musica (0:00 a 0:12): pulado quando ela comeca do
  // zero, e nunca quando ela continua de 1:30, vinda de um addon.
  trechos = "[{\"category\":\"music_offtopic\",\"actionType\":\"skip\",\"segment\":[0,12.5],\"UUID\":\"x\"}]";
  lmaddon_escolher(m.id, LMA_YT); lmus_tocar_lista(&m, 1, 0); ATE(de(LMA_YT)); quadros(20); CHECA(PERTO(T.pos, 12.5));
  for (recusaLugar = 0; recusaLugar < 2; recusaLugar++) {
    emUmMinutoEMeio(&m, A); trocarPara(&m, LMA_YT); quadros(20); CHECA(de(LMA_YT) && PERTO(T.pos, 90));
    emUmMinutoEMeio(&m, A); trocarPara(&m, LMA_YT); lmus_buscar(110); quadros(20); CHECA(de(LMA_YT) && PERTO(T.pos, 110));
    // O link do addon cai e o YouTube Music assume.
    emUmMinutoEMeio(&m, A); ruim = "a.test b.test"; T.falhou = 1; ATE(de(LMA_YT)); quadros(20); CHECA(PERTO(T.pos, 90)); ruim = "";
  }
  recusaLugar = 0; trechos = NULL;

  // A escolha e o YouTube Music e ele nao toca: a ordem da pessoa vale.
  lmaddon_escolher(m.id, LMA_YT); ytRuim = 1; lmus_tocar_lista(&m, 1, 0); ATE(de(A)); ytRuim = 0;
  ytFora = 1; lmus_tocar_lista(&m, 1, 0); ATE(de(A));
  // O grupo da busca nao a tem, o "Tocar de" e o YouTube Music e ele tambem nao toca: a ordem.
  pedidos[0] = 0; lmus_tocar_lista_de(&m, 1, 0, C); ATE(de(A));
  { char *p = strstr(pedidos, "c.test/search"); CHECA(p && !strstr(p + 1, "c.test/search")); }   // e o c nao e perguntado duas vezes
  ytFora = 0; ytRuim = 1; lmus_tocar_lista_de(&m, 1, 0, C); ATE(de(A)); ytRuim = 0;
  // O link do grupo nao toca, nem o do YouTube Music: a ordem, sem voltar ao grupo.
  ruim = "a.test"; ytRuim = 1; lmus_tocar_lista_de(&m, 1, 0, A); ATE(de(B)); ytRuim = 0;
  lmaddon_escolher(m.id, ""); lmus_tocar_lista(&m, 1, 0); ATE(de(B));
  // Ninguem toca: um aviso so, e para.
  ruim = "a.test b.test"; ytRuim = 1; avisosErro = 0; lmus_tocar_lista(&m, 1, 0); ATE(lmus_estado() == LM_PARADO); CHECA(avisosErro == 1); ruim = ""; ytRuim = 0;
  // Com ela pausada, a proxima da fila nao comeca sozinha.
  l[1] = musica("yt00000003", "Night Drive", 200);
  lmus_tocar_lista(l, 2, 0); ATE(de(A)); lmus_alternar_pausa(); ruim = "a.test b.test"; ytRuim = 1; T.falhou = 1;
  ATE(lmus_estado() == LM_PARADO); quadros(20);
  { LtItem at; CHECA(lmus_estado() == LM_PARADO && lmus_atual(&at) && !strcmp(at.id, l[0].id)); } ruim = ""; ytRuim = 0;

  coracoes();

  // A de um addon que nao diz a duracao: a do tocador serve, e a fila continua.
  por("https://d.test", D); radioFim = 1; durFaixa = 150; buscas = 0;
  x = doAddon("quiet harbour", D, 'd'); CHECA(x.duracao <= 0);
  x.capa[0] = 0;                                    // como volta do historico
  lmus_tocar_lista_de(&x, 1, 0, D); ATE(de(D)); quadros(20);
  { LtItem at; CHECA(lmus_atual(&at) && at.duracao == 150 && strstr(at.capa, "capa.jpg")); }
  ATE(lmus_a_seguir(l, 2) == 2); CHECA(!strcmp(l[0].id, "r1") && buscas == 1);
  // Sair dela no meio da procura do par nao acaba com a continuacao.
  radioFim = 0; l[0] = m; l[1] = doAddon("night drive", A, 'a');
  lmus_tocar_lista(l, 2, 1); ATE(de(A)); radioFim = 1; fio_mudar(&buscaLenta, 1); quadros(5);
  lmus_anterior(); quadros(5); fio_mudar(&buscaLenta, 0); ATE(de(A)); quadros(300);
  lmus_proxima(); ATE(lmus_estado() == LM_TOCANDO); ATE(lmus_a_seguir(l, 2) == 2); CHECA(!strcmp(l[0].id, "r1"));

  // Parar depois de uma musica: a marcada toca ate o fim, nada comeca, e Tocar segue com a proxima.
  radioFim = 0; soDe = 0;
  { LtItem q[5], at; int n;
    for (int i = 0; i < 5; i++) { char id[16]; snprintf(id, sizeof id, "yt0000001%d", i); q[i] = musica(id, "Night Drive", 200); }
#define EM(i) (lmus_atual(&at) && !strcmp(at.id, q[i].id))
    // Mover e depois "Tocar a seguir": o que foi movido fica onde estava.
    { LtItem s[8]; lmus_tocar_lista(q, 4, 0); ATE(lmus_estado() == LM_TOCANDO); quadros(5);
      CHECA(lmus_fila_mover(2, -1)); lmus_tocar_a_seguir(&q[4]);
      CHECA(lmus_a_seguir(s, 8) == 4 && !strcmp(s[0].id, q[4].id) && !strcmp(s[1].id, q[1].id) && !strcmp(s[2].id, q[3].id) && !strcmp(s[3].id, q[2].id)); }
    lmus_tocar_lista(q, 3, 0); ATE(lmus_estado() == LM_TOCANDO); quadros(5);
    CHECA(lmus_fila_adicionar(&q[3]) == 1); n = lmus_a_seguir(l, 2); CHECA(n >= 2);
    { LtItem s[8]; CHECA(lmus_a_seguir(s, 8) == 3 && !strcmp(s[2].id, q[3].id)); CHECA(lmus_fila_tirar(0) && lmus_a_seguir(s, 8) == 2 && !strcmp(s[0].id, q[2].id) && !lmus_fila_tirar(2)); }
    lmus_parar_depois("nao-esta"); CHECA(!lmus_para_depois()[0]);
    lmus_parar_depois(q[2].id); CHECA(!strcmp(lmus_para_depois(), q[2].id));
    T.fim = 1; ATE(EM(2) && lmus_estado() == LM_TOCANDO); quadros(5);
    T.fim = 1; ATE(lmus_estado() == LM_PARADO); quadros(100); CHECA(lmus_estado() == LM_PARADO && EM(3) && !lmus_para_depois()[0]);
    lmus_alternar_pausa(); ATE(EM(3) && lmus_estado() == LM_TOCANDO);
    // Repetir uma nao a segura; Proxima e desmarcar, sim, deixam seguir.
    while (lmus_repeticao() != LM_REP_UMA) lmus_repetir_ciclar();
    lmus_parar_depois(q[3].id); quadros(5); T.fim = 1; ATE(lmus_estado() == LM_PARADO); quadros(50); CHECA(lmus_estado() == LM_PARADO);
    while (lmus_repeticao() != LM_REP_NAO) lmus_repetir_ciclar();
    lmus_tocar_lista(q, 3, 0); ATE(lmus_estado() == LM_TOCANDO); lmus_parar_depois(q[0].id); lmus_proxima(); CHECA(!lmus_para_depois()[0]); ATE(EM(1) && lmus_estado() == LM_TOCANDO);
    lmus_parar_depois(q[1].id); lmus_parar_depois(q[1].id); CHECA(!lmus_para_depois()[0]); quadros(5); T.fim = 1; ATE(EM(2) && lmus_estado() == LM_TOCANDO); }

  versoes();

  lmus_parar(); assentar();
  if (falhas) { printf("lmusica_fontes: %d falha(s)\n", falhas); return 1; }
  printf("lmusica_fontes: ok\n");
  return 0;
}
