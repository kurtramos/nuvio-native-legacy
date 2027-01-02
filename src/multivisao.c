// ============================================================================
// MULTIVIEW (NOSSO, ANTES DA 2.1 DO UPSTREAM) — Nuvio Legacy+, feat/multiview
// ============================================================================
// O iqui27/nuvio-native-legacy desenvolve um multiview para a 2.1 (branch
// integracao/2.1). Este e o NOSSO, feito antes; quando o dele chegar no merge,
// reconciliar por esta lista (tambem em docs/KURT-FORK.md, "Multiview (ours,
// pre-2.1)"):
//   - src/multivisao.c / .h        este modulo: lista de quadros, layout,
//                                  teclado/toque, desenho, ponte JNI
//   - android/.../Multivisao.kt    um ExoPlayer + SurfaceView por quadro, a
//                                  guarda de decodificadores e memoria
//   - NuvioActivity.kt             Multivisao.iniciar/pausar/retomar/encerrar
//   - src/app.c                    mvAtender / mvPararPrincipal / mvTelaCheia,
//                                  os ganchos em app_evento, app_atualizar e
//                                  app_desenhar (procure "multiview")
//   - src/guia.c                   item 2 das opcoes do canal (fopCanalOk)
//   - src/jogosui.c                segurar OK num link (mvHold)
//
// O QUE E: 2 a 4 canais/links ao vivo ao mesmo tempo. 2 = lado a lado, 3 = um
// grande (o do som) + dois pequenos, 4 = 2x2; celular em pe empilha. Um quadro
// tem o SOM (borda na cor de destaque); o D-pad anda entre os quadros, OK faz
// do quadro em foco o do som, segurar OK (ou a tecla Menu) abre as opcoes do
// quadro (tela cheia, trocar canal, remover, acrescentar, sair), Voltar sai
// para o quadro em foco em tela cheia. Toque: tocar = som, dois toques = tela
// cheia, segurar = opcoes.
//
// COMO TOCA: o player principal (NvPlayer / video_android.c) fica PARADO; cada
// quadro e um ExoPlayer proprio no Kotlin com a sua SurfaceView na mesma
// camada de video, posicionada por este modulo (janela em coordenadas de
// layout, como video_janela) e vista por um gfx_furo do tamanho do quadro.
// Os quadros abrem escalonados (o release do player principal e dos anteriores
// tem tempo de soltar o decodificador).
//
// GUARDA DE DESEMPENHO (TVs de 1 GB, as vezes um decodificador so): antes do
// 2o quadro pergunta ao Kotlin a capacidade (getMaxSupportedInstances do AVC
// de hardware + a memoria) e limita os quadros a ela, com o motivo na ilha
// quando nao cabe; o Kotlin poe os quadros sem som mudos, sem faixa de audio e
// na menor variante HLS; um quadro que falha por falta de decodificador baixa
// o teto para o que esta tocando.
//
// FORA DO ANDROID: mv_disponivel() = 0 e nada disto aparece.
#include "multivisao.h"
#include "ajustes.h"
#include "gfx.h"
#include "guia.h"
#include "idioma.h"
#include "ilha.h"
#include "jogos.h"
#include "layout.h"
#include "legacytube.h"
#include "player.h"
#include "plrui.h"
#include "ponteiro.h"
#include "segurar.h"
#include "streams.h"
#include "teclavoltar.h"
#include "text.h"
#include "xtream.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef NV_ANDROID
#include <jni.h>
#endif

// Estados do Kotlin (Multivisao.estado).
enum { MV_E_NADA = 0, MV_E_ABRINDO, MV_E_TOCANDO, MV_E_CARREGANDO, MV_E_ERRO, MV_E_SEM_DECODER };
// Motivo do teto (Multivisao.capacidade / 10).
enum { MV_M_OK = 0, MV_M_DECODER = 1, MV_M_MEMORIA = 2 };
// Itens das opcoes do quadro.
enum { MI_TELA_CHEIA = 0, MI_TROCAR, MI_REMOVER, MI_ACRESCENTAR, MI_SAIR, MI_N };

#define MV_ABRIR_ATRASO_MS 600u    // o player principal solta o decodificador
#define MV_ABRIR_PASSO_MS  400u    // um quadro de cada vez
#define MV_ESTADO_MS       250u
#define MV_DICA_MS         6000u
#define MV_DOIS_TOQUES_MS  400u
#define MV_LISTA_VALE_MS   (5u * 60u * 1000u)   // a lista guardada para "Trocar canal"
#define MV_GAP             8.0f

typedef struct {
  MvFonte f;
  int slot;          // o do Kotlin (0..3), estavel enquanto o quadro existe
  int estado;        // MV_E_*
  int pedido;        // ja pedido ao Kotlin
  Uint32 abrirEm;
  GfxRect r;         // na tela, neste quadro
  GfxRect enviado;
  int temEnviado;
} MvQuadro;

static MvQuadro q[MV_MAX];
static int nQ, audioIdx, foco, aberto;
static int cap = -1, capMotivo;
static int menuAberto, menuFoco, menuIt[MI_N], nMenu;
static int pedTelaCheia, pedGuia, guiaEscolher, trocaIdx = -1;
static MvFonte saidaTelaCheia;
static MvFonte pendente;
static int temPendente;
static Uint32 okDesde, dicaAte, estadoProx, fechouEm, toqueEm, agoraUlt;
static int okLongo, toqueIdx = -1, audioEnviado = -1;

// --- ponte JNI ------------------------------------------------------------------
#ifdef NV_ANDROID
static jclass mvCls;
static int mvTentou;
static jmethodID jCap, jAbrir, jParar, jPararTodos, jAudio, jJanela, jEstado;

// A classe do app so e vista pelo ClassLoader da Activity (FindClass num fio
// do SDL nao a acha): o mesmo caminho do garantirPonte de video_android.c.
static JNIEnv *mvEnv(void) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  jobject act, loader;
  jclass cAct, cLoader, achada = NULL;
  jmethodID mGet, mLoad;
  jstring nome;
  if (!env) return NULL;
  if (mvCls) return env;
  if (mvTentou) return NULL;
  mvTentou = 1;
  act = (jobject)SDL_AndroidGetActivity();
  if (!act) return NULL;
  cAct = (*env)->GetObjectClass(env, act);
  mGet = (*env)->GetMethodID(env, cAct, "getClassLoader", "()Ljava/lang/ClassLoader;");
  loader = mGet ? (*env)->CallObjectMethod(env, act, mGet) : NULL;
  cLoader = loader ? (*env)->GetObjectClass(env, loader) : NULL;
  mLoad = cLoader ? (*env)->GetMethodID(env, cLoader, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;") : NULL;
  nome = (*env)->NewStringUTF(env, "space.nuvio.nativelegacy.Multivisao");
  if (mLoad && nome) achada = (jclass)(*env)->CallObjectMethod(env, loader, mLoad, nome);
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); achada = NULL; }
  if (achada) {
    jCap        = (*env)->GetStaticMethodID(env, achada, "capacidade", "()I");
    jAbrir      = (*env)->GetStaticMethodID(env, achada, "abrir", "(ILjava/lang/String;Ljava/lang/String;ZI)V");
    jParar      = (*env)->GetStaticMethodID(env, achada, "parar", "(I)V");
    jPararTodos = (*env)->GetStaticMethodID(env, achada, "pararTodos", "()V");
    jAudio      = (*env)->GetStaticMethodID(env, achada, "audio", "(II)V");
    jJanela     = (*env)->GetStaticMethodID(env, achada, "janela", "(IIIIIII)V");
    jEstado     = (*env)->GetStaticMethodID(env, achada, "estado", "(I)I");
    if ((*env)->ExceptionCheck(env)) (*env)->ExceptionClear(env);
    if (jCap && jAbrir && jParar && jPararTodos && jAudio && jJanela && jEstado)
      mvCls = (jclass)(*env)->NewGlobalRef(env, achada);
  }
  if (nome) (*env)->DeleteLocalRef(env, nome);
  if (achada) (*env)->DeleteLocalRef(env, achada);
  if (cLoader) (*env)->DeleteLocalRef(env, cLoader);
  if (loader) (*env)->DeleteLocalRef(env, loader);
  (*env)->DeleteLocalRef(env, cAct);
  (*env)->DeleteLocalRef(env, act);
  printf("[multiview] ponte do Multivisao %s\n", mvCls ? "pronta" : "nao achada");
  fflush(stdout);
  return mvCls ? env : NULL;
}
static void mvFim(JNIEnv *env) {
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); printf("[multiview] excecao no Multivisao\n"); fflush(stdout); }
}
static int kCapacidade(void) {
  JNIEnv *env = mvEnv();
  int v;
  if (!env) return 0;
  v = (int)(*env)->CallStaticIntMethod(env, mvCls, jCap);
  mvFim(env);
  return v;
}
static void kAbrir(int slot, const char *url, const char *cab, int audio, int n) {
  JNIEnv *env = mvEnv();
  jstring ju, jc;
  if (!env) return;
  // URLs e cabecalhos de lista sao ASCII na pratica (percent-encoded); o
  // NewStringUTF basta aqui, como nos pedidos do Kotlin do LegacyTube.
  ju = (*env)->NewStringUTF(env, url);
  jc = (*env)->NewStringUTF(env, cab ? cab : "");
  if (ju && jc) (*env)->CallStaticVoidMethod(env, mvCls, jAbrir, (jint)slot, ju, jc, (jboolean)(audio ? JNI_TRUE : JNI_FALSE), (jint)n);
  mvFim(env);
  if (ju) (*env)->DeleteLocalRef(env, ju);
  if (jc) (*env)->DeleteLocalRef(env, jc);
}
static void kInt(jmethodID m, int a) {
  JNIEnv *env = mvEnv();
  if (!env) return;
  (*env)->CallStaticVoidMethod(env, mvCls, m, (jint)a);
  mvFim(env);
}
static void kParar(int slot) { kInt(jParar, slot); }
static void kPararTodos(void) {
  JNIEnv *env = mvEnv();
  if (!env) return;
  (*env)->CallStaticVoidMethod(env, mvCls, jPararTodos);
  mvFim(env);
}
static void kAudio(int slot, int n) {
  JNIEnv *env = mvEnv();
  if (!env) return;
  (*env)->CallStaticVoidMethod(env, mvCls, jAudio, (jint)slot, (jint)n);
  mvFim(env);
}
static void kJanela(int slot, GfxRect r) {
  JNIEnv *env = mvEnv();
  if (!env) return;
  (*env)->CallStaticVoidMethod(env, mvCls, jJanela, (jint)slot,
                               (jint)(r.x + 0.5f), (jint)(r.y + 0.5f), (jint)(r.w + 0.5f), (jint)(r.h + 0.5f),
                               (jint)(NV_TELA_W + 0.5f), (jint)(NV_TELA_H + 0.5f));
  mvFim(env);
}
static int kEstado(int slot) {
  JNIEnv *env = mvEnv();
  int v;
  if (!env) return MV_E_ERRO;
  v = (int)(*env)->CallStaticIntMethod(env, mvCls, jEstado, (jint)slot);
  mvFim(env);
  return v;
}
#else
static int kCapacidade(void) { return 0; }
static void kAbrir(int slot, const char *url, const char *cab, int audio, int n) { (void)slot; (void)url; (void)cab; (void)audio; (void)n; }
static void kParar(int slot) { (void)slot; }
static void kPararTodos(void) {}
static void kAudio(int slot, int n) { (void)slot; (void)n; }
static void kJanela(int slot, GfxRect r) { (void)slot; (void)r; }
static int kEstado(int slot) { (void)slot; return MV_E_ERRO; }
#endif

// --- capacidade e mensagens -------------------------------------------------------
static void avisar(const char *texto, int erro) {
  ilha_avisar("multiview", erro ? ILHA_ERRO : ILHA_INFO, NULL, texto, 4500, 0);
}
static int capacidade(void) {
  if (cap < 0) {
    int v = kCapacidade();
    cap = v % 10;
    capMotivo = v / 10;
    printf("[multiview] capacidade: %d quadro(s), motivo %d\n", cap, capMotivo);
    fflush(stdout);
  }
  return cap;
}
static void avisarTeto(void) {
  char t[200];
  if (cap < 2) {
    avisar(i18n("Este aparelho só decodifica um vídeo por vez: o multiview não cabe aqui."), 1);
    return;
  }
  snprintf(t, sizeof t, capMotivo == MV_M_MEMORIA
             ? i18n("Limite de %d quadros neste aparelho (memória).")
             : i18n("Limite de %d quadros neste aparelho (decodificador de vídeo)."), cap);
  avisar(t, 1);
}

int mv_disponivel(void) {
#ifdef NV_ANDROID
  return 1;
#else
  return 0;
#endif
}
const char *mv_rotulo_acao(void) {
  return trocaIdx >= 0 && trocaIdx < nQ ? i18n("Trocar no multiview") : i18n("Adicionar ao multiview");
}

// --- pedidos ----------------------------------------------------------------------
void mv_pedir_canal(const char *id, const char *nome, const char *base) {
  if (!id || !id[0]) return;
  memset(&pendente, 0, sizeof pendente);
  pendente.origem = MV_ORIG_CANAL;
  pendente.entrada = pendente.link = -1;
  snprintf(pendente.id, sizeof pendente.id, "%s", id);
  snprintf(pendente.nome, sizeof pendente.nome, "%s", nome ? nome : "");
  snprintf(pendente.base, sizeof pendente.base, "%s", base ? base : "");
  temPendente = 1;
}
void mv_pedir_link(int entrada, int link, const char *titulo) {
  if (entrada < 0 || link < 0) return;
  memset(&pendente, 0, sizeof pendente);
  pendente.origem = MV_ORIG_LINK;
  pendente.entrada = entrada;
  pendente.link = link;
  snprintf(pendente.nome, sizeof pendente.nome, "%s", titulo ? titulo : "");
  temPendente = 1;
}
int mv_pedido(MvFonte *f) {
  if (!temPendente || !f) return 0;
  *f = pendente;
  temPendente = 0;
  return 1;
}

#pragma weak legacytube_item_atual
#pragma weak player_fonte_url
void mv_pedir_tube(void) {
  const LtItem *v = legacytube_item_atual ? legacytube_item_atual() : NULL;
  const char *u = player_fonte_url ? player_fonte_url() : NULL;
  if (!v || !v->id[0] || !u) return;
  memset(&pendente, 0, sizeof pendente);
  pendente.origem = MV_ORIG_TUBE; pendente.entrada = pendente.link = -1;
  snprintf(pendente.id, sizeof pendente.id, "%s", v->id); snprintf(pendente.nome, sizeof pendente.nome, "%s", v->titulo);
  snprintf(pendente.url, sizeof pendente.url, "%s", u);
}
int mv_resolver(MvFonte *f) {
  if (!f) return 0;
  if (f->url[0]) return 1;
  if (f->origem == MV_ORIG_CANAL) {
    if (xtream_e_id(f->id)) {
      const char *ext[2] = { NULL, NULL };
      int ne = xtream_formatos_canal(f->id, ext);
      // O formato que a conta declara; sem declaracao, HLS (troca de
      // variante = o quadro sem som desce de qualidade).
      if (!xtream_url_formato(f->id, ne > 0 && ext[0] ? ext[0] : "m3u8", f->url, sizeof f->url)) f->url[0] = 0;
    } else if (guia_e_m3u(f->id)) {
      char ua[256], ref[512];
      size_t u = 0;
      ua[0] = ref[0] = 0;
      if (guia_m3u_canal(f->id, f->url, sizeof f->url, ua, sizeof ua, ref, sizeof ref)) {
        // Mesmo bloco de cabecalhos do resolverCanalM3u (app.c).
        f->cab[0] = 0;
        if (ua[0]) u += (size_t)snprintf(f->cab + u, sizeof f->cab - u, "User-Agent: %s\n", ua);
        if (u < sizeof f->cab) {
          if (strchr(ref, '\n')) snprintf(f->cab + u, sizeof f->cab - u, "%s", ref);
          else if (ref[0]) snprintf(f->cab + u, sizeof f->cab - u, "Referer: %s\n", ref);
        }
      } else f->url[0] = 0;
    }
  } else if (f->origem == MV_ORIG_LINK) {
    Stream *l = NULL;
    int esc = -1, n = jogos_links_fontes_ordem(f->entrada, f->link, NULL, NULL, 0, &l, &esc);
    if (n > 0 && esc >= 0 && esc < n && !strncmp(l[esc].url, "http", 4)) {
      snprintf(f->url, sizeof f->url, "%s", l[esc].url);
      snprintf(f->cab, sizeof f->cab, "%s", l[esc].cabecalhos);
      if (!f->nome[0]) snprintf(f->nome, sizeof f->nome, "%s", l[esc].rotulo);
    }
    free(l);
  }
  // O proxy local do app (127.0.0.1) morre com a sessao do player principal.
  if (f->url[0] && (strncmp(f->url, "http", 4) || strstr(f->url, "://127.0.0.1") || strstr(f->url, "://localhost")))
    f->url[0] = 0;
  return f->url[0] != 0;
}

static int mesmaFonte(const MvFonte *a, const MvFonte *b) {
  if (a->origem != b->origem) return 0;
  if (a->origem == MV_ORIG_CANAL || a->origem == MV_ORIG_TUBE) return !strcmp(a->id, b->id);
  if (a->origem == MV_ORIG_LINK && a->url[0] && b->url[0]) return !strcmp(a->url, b->url);
  return a->entrada == b->entrada && a->link == b->link;
}
static int indiceDe(const MvFonte *f) {
  for (int i = 0; i < nQ; i++) if (mesmaFonte(&q[i].f, f)) return i;
  return -1;
}

int mv_cabe(const MvFonte *f, int extra) {
  int novos = (trocaIdx >= 0 && trocaIdx < nQ) ? 0 : 1;
  if (!mv_disponivel()) return 0;
  if (f && indiceDe(f) >= 0) return 1;   // ja esta: so abre
  if (capacidade() < 2) { avisarTeto(); return 0; }
  if (nQ + novos + extra > cap) { avisarTeto(); return 0; }
  // A conta Xtream de uma conexao so recusa o segundo canal ao mesmo tempo.
  if (f && f->origem == MV_ORIG_CANAL && xtream_e_id(f->id) && xtream_conexoes_limitadas()) {
    for (int i = 0; i < nQ; i++)
      if (i != trocaIdx && q[i].f.origem == MV_ORIG_CANAL && xtream_e_id(q[i].f.id)) {
        avisar(i18n("A conta Xtream permite uma conexão por vez: só um canal dela no multiview."), 1);
        return 0;
      }
  }
  return 1;
}

static int slotLivre(void) {
  for (int s = 0; s < MV_MAX; s++) {
    int usado = 0;
    for (int i = 0; i < nQ; i++) usado |= q[i].slot == s;
    if (!usado) return s;
  }
  return -1;
}

int mv_adicionar(const MvFonte *f) {
  int i, s;
  if (!f || !f->url[0]) return 0;
  i = indiceDe(f);
  if (i >= 0) { foco = i; trocaIdx = -1; return 1; }
  if (trocaIdx >= 0 && trocaIdx < nQ) {
    i = trocaIdx;
    trocaIdx = -1;
    if (aberto && q[i].pedido) kParar(q[i].slot);
    q[i].f = *f;
    q[i].estado = MV_E_NADA;
    q[i].pedido = 0;
    q[i].temEnviado = 0;
    foco = i;
    printf("[multiview] quadro %d trocado\n", i + 1);
    fflush(stdout);
    return 1;
  }
  trocaIdx = -1;
  if (nQ >= MV_MAX || (s = slotLivre()) < 0) return 0;
  memset(&q[nQ], 0, sizeof q[nQ]);
  q[nQ].f = *f;
  q[nQ].slot = s;
  if (nQ == 0) audioIdx = 0;
  foco = nQ;
  nQ++;
  printf("[multiview] quadro %d: %s\n", nQ, f->origem == MV_ORIG_CANAL ? "canal do guia" : f->origem == MV_ORIG_TUBE ? "LegacyTube" : "link da Arena");
  fflush(stdout);
  return 1;
}
int mv_n(void) { return nQ; }
int mv_aberto(void) { return aberto; }

void mv_abrir(void) {
  Uint32 agora = SDL_GetTicks(), k = 0;
  if (nQ < 1) return;
  if (audioIdx < 0 || audioIdx >= nQ) audioIdx = 0;
  if (foco < 0 || foco >= nQ) foco = audioIdx;
  // Ja aberto (troca/acrescimo com a tela de pe): so os que faltam.
  for (int i = 0; i < nQ; i++)
    if (!q[i].pedido) q[i].abrirEm = agora + MV_ABRIR_ATRASO_MS + MV_ABRIR_PASSO_MS * k++;
  if (!aberto) {
    aberto = 1;
    menuAberto = 0;
    okDesde = 0; okLongo = 0;
    audioEnviado = -1;
    dicaAte = agora + MV_DICA_MS;
    printf("[multiview] aberto com %d quadro(s), teto %d\n", nQ, cap);
    fflush(stdout);
  }
}

// Para os players do Kotlin. `esquecer` = a lista acaba (tela cheia, sair);
// sem ele a lista fica para "Trocar canal"/"Acrescentar" pelo guia.
static void fechar(int esquecer) {
  kPararTodos();
  for (int i = 0; i < nQ; i++) { q[i].pedido = 0; q[i].estado = MV_E_NADA; q[i].temEnviado = 0; }
  aberto = 0;
  menuAberto = 0;
  fechouEm = SDL_GetTicks();
  if (esquecer) { nQ = 0; trocaIdx = -1; audioIdx = foco = 0; }
  printf("[multiview] fechado%s\n", esquecer ? "" : " (lista guardada para o guia)");
  fflush(stdout);
}

void mv_encerrar(void) {
  if (aberto || nQ) fechar(1);
  temPendente = pedTelaCheia = pedGuia = guiaEscolher = 0;
}

static void telaCheia(int i) {
  if (i < 0 || i >= nQ) return;
  saidaTelaCheia = q[i].f;
  pedTelaCheia = 1;
  fechar(1);
}
int mv_pediu_tela_cheia(MvFonte *f) {
  if (!pedTelaCheia || !f) return 0;
  pedTelaCheia = 0;
  *f = saidaTelaCheia;
  return 1;
}
int mv_pediu_guia(void) {
  int p = pedGuia;
  pedGuia = 0;
  return p;
}

int mv_guia_escolher(void) {
  int p = guiaEscolher;
  guiaEscolher = 0;
  return p;
}

static void irAoGuia(int troca) {
  trocaIdx = troca;
  guiaEscolher = 1;
  pedGuia = 1;
  fechar(0);
  avisar(i18n("Segure OK num canal e escolha Adicionar ao multiview."), 0);
}

static void definirAudio(int i) {
  if (i < 0 || i >= nQ) return;
  audioIdx = i;
}

static void remover(int i) {
  if (i < 0 || i >= nQ) return;
  if (q[i].pedido) kParar(q[i].slot);
  for (int k = i; k + 1 < nQ; k++) q[k] = q[k + 1];
  nQ--;
  if (audioIdx == i) audioIdx = 0;
  else if (audioIdx > i) audioIdx--;
  if (foco >= nQ) foco = nQ - 1;
  if (foco < 0) foco = 0;
  for (int k = 0; k < nQ; k++) q[k].temEnviado = 0;   // o layout muda
  audioEnviado = -1;
  // Um quadro so nao e multiview: ele vai para a tela cheia.
  if (nQ == 1) telaCheia(0);
  else if (nQ == 0) fechar(1);
}

// --- layout -----------------------------------------------------------------------
// Ordem na tela: a de entrada. Com 3 lado a lado o quadro do som e o grande
// (vai para a primeira posicao); com 2 e 4 ninguem muda de lugar ao trocar o
// som.
static void layout(void) {
  float W = NV_TELA_W, H = NV_TELA_H, g = MV_GAP;
  int ordem[MV_MAX], k = 0;
  GfxRect pos[MV_MAX];
  memset(pos, 0, sizeof pos);
  if (nQ < 1) return;
  if (nQ == 3 && W >= H) ordem[k++] = audioIdx;
  for (int i = 0; i < nQ; i++) if (k < MV_MAX && !(nQ == 3 && W >= H && i == audioIdx)) ordem[k++] = i;
  if (H > W) {
    // CELULAR EM PE: empilhados, 16:9 na largura; encolhem para caber.
    float th = W * 9.0f / 16.0f, tw = W, y0;
    if (th * (float)nQ + g * (float)(nQ - 1) > H - 2.0f * g) {
      th = (H - 2.0f * g - g * (float)(nQ - 1)) / (float)nQ;
      tw = th * 16.0f / 9.0f;
    }
    y0 = (H - (th * (float)nQ + g * (float)(nQ - 1))) * 0.5f;
    for (int i = 0; i < nQ; i++) pos[i] = (GfxRect){ (W - tw) * 0.5f, y0 + (float)i * (th + g), tw, th };
  } else if (nQ == 1) {
    pos[0] = (GfxRect){ 0, 0, W, H };
  } else if (nQ == 2) {
    float tw = (W - g) * 0.5f, th = tw * 9.0f / 16.0f;
    if (th > H) th = H;
    pos[0] = (GfxRect){ 0, (H - th) * 0.5f, tw, th };
    pos[1] = (GfxRect){ tw + g, (H - th) * 0.5f, tw, th };
  } else if (nQ == 3) {
    float bw = (W - g) * 2.0f / 3.0f, sw = W - g - bw, sh = (H - g) * 0.5f;
    pos[0] = (GfxRect){ 0, 0, bw, H };
    pos[1] = (GfxRect){ bw + g, 0, sw, sh };
    pos[2] = (GfxRect){ bw + g, sh + g, sw, sh };
  } else {
    float tw = (W - g) * 0.5f, th = (H - g) * 0.5f;
    pos[0] = (GfxRect){ 0, 0, tw, th };
    pos[1] = (GfxRect){ tw + g, 0, tw, th };
    pos[2] = (GfxRect){ 0, th + g, tw, th };
    pos[3] = (GfxRect){ tw + g, th + g, tw, th };
  }
  for (int i = 0; i < nQ; i++) q[ordem[i]].r = pos[i];
}

// D-pad: o quadro mais perto na direcao, pelo centro.
static void andar(int dx, int dy) {
  float cx = q[foco].r.x + q[foco].r.w * 0.5f, cy = q[foco].r.y + q[foco].r.h * 0.5f;
  float melhor = 1e9f;
  int alvo = -1;
  for (int i = 0; i < nQ; i++) {
    float ox, oy, d;
    if (i == foco) continue;
    ox = q[i].r.x + q[i].r.w * 0.5f - cx;
    oy = q[i].r.y + q[i].r.h * 0.5f - cy;
    if ((dx > 0 && ox <= 1.0f) || (dx < 0 && ox >= -1.0f) || (dy > 0 && oy <= 1.0f) || (dy < 0 && oy >= -1.0f)) continue;
    // O eixo da tecla vale mais; o desvio do outro pesa o dobro.
    d = dx ? fabsf(ox) + 2.0f * fabsf(oy) : fabsf(oy) + 2.0f * fabsf(ox);
    if (d < melhor) { melhor = d; alvo = i; }
  }
  if (alvo >= 0) foco = alvo;
}

// --- opcoes do quadro ---------------------------------------------------------------
static void abrirMenu(void) {
  nMenu = 0;
  menuIt[nMenu++] = MI_TELA_CHEIA;
  menuIt[nMenu++] = MI_TROCAR;
  menuIt[nMenu++] = MI_REMOVER;
  if (nQ < MV_MAX && nQ < cap) menuIt[nMenu++] = MI_ACRESCENTAR;
  menuIt[nMenu++] = MI_SAIR;
  menuFoco = 0;
  menuAberto = 1;
}
static const char *rotuloMenu(int it) {
  switch (it) {
    case MI_TELA_CHEIA:  return i18n("Tela cheia");
    case MI_TROCAR:      return i18n("Trocar canal");
    case MI_REMOVER:     return i18n("Remover do multiview");
    case MI_ACRESCENTAR: return i18n("Acrescentar canal");
    default:             return i18n("Sair do multiview");
  }
}
static void menuOk(void) {
  int it = menuFoco >= 0 && menuFoco < nMenu ? menuIt[menuFoco] : -1;
  menuAberto = 0;
  if (it == MI_TELA_CHEIA) telaCheia(foco);
  else if (it == MI_TROCAR) irAoGuia(foco);
  else if (it == MI_REMOVER) remover(foco);
  else if (it == MI_ACRESCENTAR) irAoGuia(-1);
  else if (it == MI_SAIR) telaCheia(audioIdx);
}

// --- ponteiro / toque ----------------------------------------------------------------
static void pFocarQuadro(int i, int b) { (void)b; if (i >= 0 && i < nQ) foco = i; }
static void pTocarQuadro(int i, int b) {
  Uint32 agora = SDL_GetTicks();
  (void)b;
  if (i < 0 || i >= nQ) return;
  foco = i;
  dicaAte = agora + MV_DICA_MS;
  // O segundo toque vale para o quadro do primeiro: com 3 na tela o quadro
  // tocado vira o grande e sai de baixo do dedo.
  if (toqueIdx >= 0 && toqueIdx < nQ && agora - toqueEm < MV_DOIS_TOQUES_MS) {
    int alvo = toqueIdx;
    toqueIdx = -1;
    telaCheia(alvo);
    return;
  }
  toqueIdx = i;
  toqueEm = agora;
  definirAudio(i);
}
static void pFocarMenu(int i, int b) { (void)b; if (i >= 0 && i < nMenu) menuFoco = i; }
static void pTocarMenu(int i, int b) { (void)b; if (i >= 0 && i < nMenu) { menuFoco = i; menuOk(); } }
static void pFora(int a, int b) { (void)a; (void)b; menuAberto = 0; }

// --- teclado ----------------------------------------------------------------------------
// F10: Menu e Guia do controle do Android (NuvioActivity.kt).
static int teclaMenu(SDL_Keycode k) { return k == SDLK_MENU || k == SDLK_APPLICATION || k == SDLK_F10; }
void mv_evento(const SDL_Event *e) {
  SDL_Keycode k;
  if (!aberto) return;
  if (e->type != SDL_KEYDOWN && e->type != SDL_KEYUP) return;
  k = e->key.keysym.sym;
  if (e->type == SDL_KEYDOWN) dicaAte = SDL_GetTicks() + MV_DICA_MS;
  if (menuAberto) {
    // O KEYUP do OK que abriu o menu (segurado) libera o proximo OK.
    if (e->type != SDL_KEYDOWN) { if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { okDesde = 0; okLongo = 0; } return; }
    if (nv_tecla_voltar(e) || teclaMenu(k)) { if (!e->key.repeat) menuAberto = 0; return; }
    if (k == SDLK_UP && menuFoco > 0) menuFoco--;
    else if (k == SDLK_DOWN && menuFoco + 1 < nMenu) menuFoco++;
    // O OK que abriu o menu ainda pode estar afundado: so um OK novo vale.
    else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e->key.repeat && !okLongo) menuOk();
    return;
  }
  if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (e->type == SDL_KEYDOWN) {
      if (e->key.repeat) return;
      if (ponteiro_ok_longo()) { abrirMenu(); okLongo = 1; return; }   // dedo segurado
      okDesde = agoraUlt ? agoraUlt : SDL_GetTicks();
      okLongo = 0;
    } else {
      if (okDesde && !okLongo) definirAudio(foco);
      okDesde = 0;
      okLongo = 0;
    }
    return;
  }
  if (e->type != SDL_KEYDOWN) return;
  okDesde = 0;
  if (nv_tecla_voltar(e)) { if (!e->key.repeat) telaCheia(foco); return; }
  switch (k) {
    case SDLK_LEFT:  andar(-1, 0); break;
    case SDLK_RIGHT: andar(1, 0); break;
    case SDLK_UP:    andar(0, -1); break;
    case SDLK_DOWN:  andar(0, 1); break;
    default: if (teclaMenu(k) && !e->key.repeat) abrirMenu(); break;
  }
}

// --- passo ------------------------------------------------------------------------------
void mv_atualizar(float dt, Uint32 agora) {
  (void)dt;
  agoraUlt = agora;
  // A lista guardada para o guia nao vive para sempre.
  if (!aberto && nQ > 0 && agora - fechouEm > MV_LISTA_VALE_MS) {
    nQ = 0; trocaIdx = -1;
    printf("[multiview] lista guardada expirou\n");
    fflush(stdout);
  }
  if (!aberto) return;
  if (!menuAberto && !okLongo && segurar_venceu(agora, okDesde, "multiview")) {
    okLongo = 1;
    abrirMenu();
  }
  layout();
  for (int i = 0; i < nQ; i++) {
    if (!q[i].pedido && (Sint32)(agora - q[i].abrirEm) >= 0) {
      kAbrir(q[i].slot, q[i].f.url, q[i].f.cab, i == audioIdx, nQ);
      q[i].pedido = 1;
      q[i].estado = MV_E_ABRINDO;
      q[i].temEnviado = 0;
      if (i == audioIdx) audioEnviado = i;
    }
    if (q[i].pedido && (!q[i].temEnviado || memcmp(&q[i].r, &q[i].enviado, sizeof q[i].r))) {
      kJanela(q[i].slot, q[i].r);
      q[i].enviado = q[i].r;
      q[i].temEnviado = 1;
    }
  }
  if (audioEnviado != audioIdx && audioIdx < nQ && q[audioIdx].pedido) {
    kAudio(q[audioIdx].slot, nQ);
    audioEnviado = audioIdx;
  }
  if ((Sint32)(agora - estadoProx) >= 0) {
    int tocando = 0, semDecoder = -1;
    estadoProx = agora + MV_ESTADO_MS;
    for (int i = 0; i < nQ; i++) {
      if (!q[i].pedido) continue;
      q[i].estado = kEstado(q[i].slot);
      if (q[i].estado == MV_E_TOCANDO || q[i].estado == MV_E_CARREGANDO) tocando++;
      if (q[i].estado == MV_E_SEM_DECODER) semDecoder = i;
    }
    // O aparelho prometeu mais do que entrega: o teto desce para o que toca.
    if (semDecoder >= 0 && tocando >= 1 && cap > tocando) {
      char t[200];
      cap = tocando;
      capMotivo = MV_M_DECODER;
      snprintf(t, sizeof t, i18n("Sem decodificador livre para mais um vídeo: limite de %d quadros."), cap);
      avisar(t, 1);
      printf("[multiview] sem decodificador no quadro %d: teto agora %d\n", semDecoder + 1, cap);
      fflush(stdout);
    }
  }
}

// --- desenho ----------------------------------------------------------------------------
static void textoCentro(TxtEstilo est, const char *s, GfxRect r, float dy, int c) {
  TxtLinha t = txt_linha_corta(est, s, c, c, c + (c < 250 ? 5 : 0), 255, r.w - 32.0f);
  txt_desenhar_alpha(t, r.x + (r.w - (float)t.w) * 0.5f, r.y + (r.h - (float)t.h) * 0.5f + dy, 1.0f);
}

void mv_desenhar(Uint32 agora) {
  float ar, ag, ab;
  int toque = layout_modo_mobile();
  if (!aberto) return;
  layout();
  ajustes_acento(&ar, &ag, &ab);
  gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0.0f, 0.0f, 0.0f, 1.0f);
  ponteiro_camada();
  for (int i = 0; i < nQ; i++) {
    GfxRect r = q[i].r;
    int e = q[i].estado, vivo = e == MV_E_TOCANDO || e == MV_E_CARREGANDO;
    if (vivo) gfx_furo(r);
    else gfx_cor(r, 0, 0.07f, 0.075f, 0.09f, 1.0f);
    if (!vivo) {
      const char *s = e == MV_E_ERRO ? i18n("Sem sinal")
                    : e == MV_E_SEM_DECODER ? i18n("Sem decodificador livre")
                    : i18n("Abrindo…");
      textoCentro(TXT_BODY, s, r, 0.0f, e == MV_E_ERRO || e == MV_E_SEM_DECODER ? 235 : 200);
    } else if (e == MV_E_CARREGANDO) {
      GfxRect p = { r.x + r.w - 150.0f, r.y + 14.0f, 136.0f, 36.0f };
      gfx_cor(p, 0.5f, 0, 0, 0, 0.55f);
      textoCentro(TXT_CAPTION, i18n("Carregando"), p, 0.0f, 225);
    }
    // O nome do quadro, num rotulo escuro embaixo a esquerda; o do som com o
    // ponto na cor de destaque.
    if (q[i].f.nome[0]) {
      TxtLinha t = txt_linha_corta_cru(TXT_CAPTION, q[i].f.nome, 240, 241, 245, 255, r.w * 0.7f);
      float pad = i == audioIdx ? 40.0f : 18.0f;
      GfxRect p = { r.x + 14.0f, r.y + r.h - 56.0f, (float)t.w + pad + 18.0f, 42.0f };
      gfx_cor(p, 0.5f, 0, 0, 0, 0.6f);
      if (i == audioIdx) gfx_cor((GfxRect){ p.x + 16.0f, p.y + 15.0f, 12.0f, 12.0f }, 0.5f, ar, ag, ab, 1.0f);
      txt_desenhar_alpha(t, p.x + pad, p.y + (p.h - (float)t.h) * 0.5f, 1.0f);
    }
    if (i == audioIdx) gfx_anel(r, 0, 5.0f, ar, ag, ab, 1.0f);
    if (i == foco && !menuAberto) gfx_anel(r, 0, i == audioIdx ? 10.0f : 4.0f, 1, 1, 1, i == audioIdx ? 0.55f : 0.9f);
    ponteiro_alvo(r.x, r.y, r.w, r.h, pFocarQuadro, pTocarQuadro, i, 0);
    ponteiro_alvo_segurar(pFocarQuadro);
  }
  // A dica some sozinha; volta com qualquer tecla.
  if (!menuAberto && (Sint32)(dicaAte - agora) > 0) {
    const char *d = toque ? i18n("Toque: áudio  ·  Dois toques: tela cheia  ·  Segure: opções")
                          : i18n("OK: áudio  ·  Segure OK: opções  ·  Voltar: tela cheia");
    TxtLinha t = txt_linha_corta(TXT_CAPTION, d, 236, 237, 242, 255, NV_TELA_W - 80.0f);
    GfxRect p = { (NV_TELA_W - (float)t.w - 48.0f) * 0.5f, NV_TELA_H - 84.0f, (float)t.w + 48.0f, 48.0f };
    gfx_cor(p, 0.5f, 0.05f, 0.05f, 0.06f, 0.82f);
    txt_desenhar_alpha(t, p.x + 24.0f, p.y + (p.h - (float)t.h) * 0.5f, 1.0f);
  }
  if (menuAberto && foco >= 0 && foco < nQ) {
    float W = fminf(600.0f, NV_TELA_W - 48.0f), rowH = 58.0f;
    GfxRect c = { (NV_TELA_W - W) * 0.5f, 0, W, 76.0f + (float)nMenu * rowH };
    int tf = ajustes_tinta_foco();
    c.y = (NV_TELA_H - c.h) * 0.5f;
    ponteiro_camada();
    ponteiro_alvo(0, 0, NV_TELA_W, NV_TELA_H, NULL, pFora, 0, 0);
    gfx_cor((GfxRect){ 0, 0, NV_TELA_W, NV_TELA_H }, 0, 0, 0, 0, 0.45f);
    gfx_cor(c, 22.0f / c.h, 0.071f, 0.075f, 0.086f, 0.96f);
    { TxtLinha t = txt_linha_corta_cru(TXT_PG_ROTULO, q[foco].f.nome[0] ? q[foco].f.nome : i18n("Multiview"),
                                   150, 153, 162, 255, c.w - 48.0f);
      txt_desenhar_alpha(t, c.x + 24.0f, c.y + 20.0f, 1.0f); }
    for (int k = 0; k < nMenu; k++) {
      GfxRect r = { c.x + 12.0f, c.y + 60.0f + (float)k * rowH, c.w - 24.0f, 50.0f };
      int f = k == menuFoco, cc = f ? tf : 225;
      TxtLinha t;
      ponteiro_alvo(r.x, r.y, r.w, r.h, pFocarMenu, pTocarMenu, k, 0);
      if (f) plrui_linha_foco(r, 18.0f, 1.0f);
      t = txt_linha_corta(TXT_BODY, rotuloMenu(menuIt[k]), cc, cc, cc, 255, r.w - 28.0f);
      txt_desenhar_alpha(t, r.x + 14.0f, r.y + (r.h - (float)t.h) * 0.5f, 1.0f);
    }
  }
}
