// Player do Android TV. Quem toca e o Media3 ExoPlayer (NvPlayer.kt), numa
// SurfaceView ATRAS da SDLSurface do app; aqui fica so o estado que o resto do
// app le (video.h) e as chamadas ao Kotlin por JNI. Mesmo desenho do
// video_tpk.c (host .NET): o Kotlin avisa o que acontece pelos natives
// Java_space_nuvio_nativelegacy_NvPlayer_* de qualquer fio, o app le o estado
// no fio dele; por isso os campos sao volatile e nada aqui bloqueia.
//
// DIFERENCAS EM RELACAO AO .tpk
//  * Recorte de fonte de verdade (video_recorte_fonte = 1): o Kotlin posiciona
//    a SurfaceView por layout, entao um retangulo MAIOR que a tela e com origem
//    NEGATIVA e valido e o pai recorta o excedente. No Tizen 9 o ROI fora da
//    painel apagava o plano (#188/#195); aqui nao existe esse limite.
//  * O furo so abre com imagem: video_pronto() so fica 1 depois do evento 8
//    (onRenderedFirstFrame). player.c ja abre o furo quando player_com_video()
//    (comVideo && video_pronto()) e nao precisa mudar. Sem quadro nenhum
//    (so audio) o furo abre 3 s depois de tocar, como o .tpk faz.
//  * HDR/Dolby Vision/Atmos vem do Format das faixas (nativeHdr).
//  * Audio sem decoder: evento 9 (extensao do contrato), nao erro.
//
// Faixas: o Kotlin manda a lista depois que o player as conhece (nativeFaixa e
// nativeFaixasFim) e o app escolhe por escolher(tipo, idx). Legenda EMBUTIDA de
// texto simples: o Kotlin entrega os cues (nativeLegenda) e o app desenha. ASS
// embutida em MKV sai do texto achatado do Media3 e vai ao mkvass/overlay.
// Legenda EXTERNA (OpenSubtitles/addon) nem passa por aqui: legenda.c baixa e desenha.
//
// ASS embutido em MKV vai ao overlay pelo mkvass, usando o TrackNumber que
// o Media3 expoe no Format.id; capitulos do MKV para video_creditos e
// passthrough fino de AC3/EAC3 por AudioCapabilities continuam pendentes.
#ifdef NV_ANDROID
#include "lmnivel.h"
#include "marco.h"
#include "nv_ticks.h"
#include "streams.h"
#include "clearkey.h"
#include "som.h"
#include "juntos.h"
#include "janela_recorte.h"
#include "video.h"
#include "atrasoaudio.h"
#include "atrasosaida.h"
#include "trailer.h"
#include "player.h"
#include "livetv_regras.h"
#include "mediaurl.h"
#include "ajustes.h"
#include "barraspretas.h"
#include "xtream.h"
#include "capmkv.h"
#include "audioinfo.h"
#include "video_faixa_rotulo.h"
#include "video_reconexao.h"
#if NV_QUALIDADE_ADAPTAVEL
#include "qualadapt.h"
#include "redesaude.h"
#include "redesonda.h"
#endif
#include "video_android_avoffset.h"
#include "destinoconferido.h"
#include "farolprodutor.h"
#include "idioma.h"
#include "linguas.h"
#include "audioescolha.h"
#include "audioext.h"
#include "dts/dts_match.inc"
#include "streamfitpassiva.h"
#include "streamfit.h"
#include "legsync.h"
#ifdef LEGSYNC_AUDIO_TRECHOS
#include "addons.h"
#include "rede.h"
#include <stdlib.h>
#endif
#include "cacheboost.h"
#include "modonoite.h"
#include "tex_cache.h"
#include "velocidade.h"
#include "redefit.h"
#include "tbqueima.h"   // TorBox burn-in (owner 26/11/2026)
#include "tbrelogio.h"
#include "mkvass.h"
#include "seekvelho.h"
#include "quadrorel.h"
#include "assperf.h"
#include "telalead.h"
#include <SDL2/SDL.h>
#include <jni.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <limits.h>
#include <stdint.h>
#include <pthread.h>
#include <stdatomic.h>
#include <time.h>
#ifdef NV_ASS_LIBASS
#include "mkv.h"
#include "mkvass.h"
#include "faixasmkv.h"
#include "assrender.h"
#include "video_dvretry.h"   // nv_url_e_mp4
#endif
// AUDIO FROM ANOTHER SOURCE (the donor, owner 01/12/2026): Samsung's
// controller from video_tpk.c on Media3. The C engine (dts/doador_android.c,
// built with the thumbnails' mini-FFmpeg, i.e. every APK) prepares the
// session and calls the hooks below; NvPlayer.kt merges the donor's audio
// into the playing source (DoadorFonte.kt). No converter, no local server.
#ifdef NV_MINI_FFMPEG
#define NV_AND_DOADOR 1
#include "dts/doador_tpk.h"
#include "dts/doador_android.h"
#include "audioext.h"
#include "doadorleg.h"
#include "dados.h"
#include "memlog.h"
#include "passo.h"
#include "som.h"
#include <stdatomic.h>
#endif

// --- ponte JNI ---------------------------------------------------------------
#define NV_CLASSE "space/nuvio/nativelegacy/NvPlayer"

static jclass    gCls;      // GlobalRef: FindClass de fio do SDL nao acha classe do app
static jmethodID mPararDepois;
static jmethodID mAbrir, mParar, mPausar, mBuscar, mVolume, mJanela, mEscolher;
static jmethodID mAbrirPosicao, mJanelaPronta, mLimitedConnections;
static jmethodID mMudo;
// 2.0.3 (opcional): abrirRetomada(url, cab, inicioMs, fracao, geracao). So o
// percentual conhecido (retomada da conta, sem registro local): o Kotlin
// aplica fracao/10000 da duracao do CONTAINER antes do primeiro quadro.
static jmethodID mAbrirRetomada, mAbrirPausada;
static jmethodID mPreparar, mPrepararProximo, mPrepararEstado, mCancelarPreparo, mAbrirPreparada;
static jmethodID mDestinoConferido, mDestinoEsquecer;
static jmethodID mPararMantendoPreparo;
static unsigned preparoAdotar;
// F07 (optional, like abrirPosicao): cache(mb) and ganho(pct). A shell without
// them simply has no seek cache and no boost.
static jmethodID mCache, mGanho, mBuffer, mKbps, mNormalizar;
// 2.1 night mode (optional too): noite(nivel), modonoite.h.
static jmethodID mNoite;
// Warm resume (#492, optional too): titulo(id) and descartarGuardado().
static jmethodID mTitulo, mDescartar, mMorno, mQuadro;
// #202 (opcional, como os de cima): velocidade(centesimos). Casca sem ele =
// sem a linha da velocidade.
static jmethodID mVelocidade, mQualidadeMax, mSoSom;
// Live resolution cap (faixas): Kotlin builds a new ExoPlayer per open, so a cap
// sent to the old player is gone. qualEnviada = what THIS player has (0 at each
// abrirSessao); video_bombear re-sends qualMaxPedida once the player is ready,
// like the speed. The cap is the TV's Main resolution (Settings > Live TV), for
// guide channels and Legacy Arena links; any other open resets it to 0.
static int qualMaxPedida, qualEnviada;
// Legacy+ step 3 (opcional): som(int[]) -- equalizador, reforco, normalizacao
// e pular silencio da reproducao que abre (som.h).
static jmethodID mSom, mRecorte;
#if NV_QUALIDADE_ADAPTAVEL
static jmethodID mSegurarCarga;
// Tempo do arquivo -> tempo do player: so difere na versao menor.
#define NV_PLAYER_MS(ms) ((ms) - qa_correcao_ms() > 0 ? (ms) - qa_correcao_ms() : 0)
#else
#define NV_PLAYER_MS(ms) (ms)
#endif
// Audio from another source (AudioDeOutraFonte.kt; optional as a set): a shell
// without them never registers the track reader, and the menus stay hidden.
static jmethodID mOutroAudio, mDoadorAjustar, mDoadorSondar, mDoadorSondaResultado, mDoadorSondaCancelar,
                 mDoadorCasar, mDoadorCasarParar;

// Reserva por audio da sincronia de legenda (06/11, opcional): casca sem
// estes metodos = plataforma sem audio (o plano so tem a faixa embutida).
#ifdef LEGSYNC_AUDIO_TRECHOS
static jmethodID mAudioSyncArmar, mAudioSyncAssumir, mAudioSyncParar;
static void ligarReservaAudio(void);
#endif
#ifdef NV_AND_DOADOR
// The donor (CONTRACT section 2): doadorAbrir(url, cab, donorTrackId, posMs): Boolean,
// doadorFechar(posMs), doadorMapa(k, desloc, ini[], fim[], desl[], origem[], arqId, seekInPlace),
// doadorEscolher(donorTrackId, fileTrackId). A shell without them: no donor.
static jmethodID mDoadorAbrir, mDoadorFechar, mDoadorMapa, mDoadorEscolher;
#endif

JNIEXPORT jboolean JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncDisponivel(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
#ifdef LEGSYNC_AUDIO_TRECHOS
  return mAudioSyncArmar && mAudioSyncAssumir && mAudioSyncParar;
#else
  return JNI_FALSE;
#endif
}

static int resolverMetodosEm(JNIEnv *env, jclass cls) {
  mAbrir    = (*env)->GetStaticMethodID(env, cls, "abrir", "(Ljava/lang/String;Ljava/lang/String;)V");
  mParar    = (*env)->GetStaticMethodID(env, cls, "parar", "()V");
  mPararDepois = (*env)->GetStaticMethodID(env, cls, "pararDepois", "()V");
  if (!mPararDepois) (*env)->ExceptionClear(env);
  mPausar   = (*env)->GetStaticMethodID(env, cls, "pausar", "(I)V");
  mBuscar   = (*env)->GetStaticMethodID(env, cls, "buscar", "(I)V");
  mVolume   = (*env)->GetStaticMethodID(env, cls, "volume", "(I)V");
  mJanela   = (*env)->GetStaticMethodID(env, cls, "janela", "(IIIII)V");
  mJanelaPronta = (*env)->GetStaticMethodID(env, cls, "janelaPronta", "()Z");
  mEscolher = (*env)->GetStaticMethodID(env, cls, "escolher", "(II)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); return 0; }
  mLimitedConnections = (*env)->GetStaticMethodID(env, cls, "limitedConnections", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mLimitedConnections = NULL; }
  // Opcional (legenda temporaria): casca sem ele = mudo desconhecido.
  mMudo = (*env)->GetStaticMethodID(env, cls, "mudo", "()I");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mMudo = NULL; }
  // Opcional: uma casca anterior ainda abre normalmente e recebe o seek
  // depois da duracao. A ausencia deste metodo nao derruba a ponte inteira.
  mAbrirPosicao = (*env)->GetStaticMethodID(env, cls, "abrirPosicao", "(Ljava/lang/String;Ljava/lang/String;II)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mAbrirPosicao = NULL; }
  mAbrirRetomada = (*env)->GetStaticMethodID(env, cls, "abrirRetomada", "(Ljava/lang/String;Ljava/lang/String;III)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mAbrirRetomada = NULL; }
  mCache = (*env)->GetStaticMethodID(env, cls, "cache", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mCache = NULL; }
  mTitulo = (*env)->GetStaticMethodID(env, cls, "cacheTitle", "(Ljava/lang/String;)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mTitulo = NULL; }
  mDescartar = (*env)->GetStaticMethodID(env, cls, "descartarGuardado", "()V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mDescartar = NULL; }
  mMorno = (*env)->GetStaticMethodID(env, cls, "morno", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mMorno = NULL; }
  mQuadro = (*env)->GetStaticMethodID(env, cls, "quadro", "(I)I");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mQuadro = NULL; }
  mBuffer = (*env)->GetStaticMethodID(env, cls, "buffer", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mBuffer = NULL; }
  mKbps = (*env)->GetStaticMethodID(env, cls, "kbps", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mKbps = NULL; }
  mNormalizar = (*env)->GetStaticMethodID(env, cls, "normalizar", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mNormalizar = NULL; }
  mGanho = (*env)->GetStaticMethodID(env, cls, "ganho", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mGanho = NULL; }
  mNoite = (*env)->GetStaticMethodID(env, cls, "noite", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mNoite = NULL; }
  mVelocidade = (*env)->GetStaticMethodID(env, cls, "velocidade", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mVelocidade = NULL; }
  mSoSom = (*env)->GetStaticMethodID(env, cls, "soSom", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mSoSom = NULL; }
  mQualidadeMax = (*env)->GetStaticMethodID(env, cls, "qualidadeMax", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mQualidadeMax = NULL; }
  mSom = (*env)->GetStaticMethodID(env, cls, "som", "([I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mSom = NULL; }
  mRecorte = (*env)->GetStaticMethodID(env, cls, "definirRecorte", "(Ljava/lang/String;JJ)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mRecorte = NULL; }
#if NV_QUALIDADE_ADAPTAVEL
  mSegurarCarga = (*env)->GetStaticMethodID(env, cls, "segurarCarga", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mSegurarCarga = NULL; }
#endif
  mDestinoConferido = (*env)->GetStaticMethodID(env, cls, "destinoConferido", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mDestinoConferido = NULL; }
  mDestinoEsquecer = (*env)->GetStaticMethodID(env, cls, "destinoEsquecer", "(Ljava/lang/String;)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mDestinoEsquecer = NULL; }
  mPreparar = (*env)->GetStaticMethodID(env, cls, "preparar", "(Ljava/lang/String;Ljava/lang/String;IIIIILjava/lang/String;I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mPreparar = NULL; }
  mPrepararProximo = (*env)->GetStaticMethodID(env, cls, "prepararProximo", "(Ljava/lang/String;Ljava/lang/String;IIIIILjava/lang/String;I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mPrepararProximo = NULL; }
  mPrepararEstado = (*env)->GetStaticMethodID(env, cls, "prepararEstado", "(I)I");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mPrepararEstado = NULL; }
  mCancelarPreparo = (*env)->GetStaticMethodID(env, cls, "cancelarPreparo", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mCancelarPreparo = NULL; }
  mAbrirPreparada = (*env)->GetStaticMethodID(env, cls, "abrirPreparada", "(Ljava/lang/String;Ljava/lang/String;IIIILjava/lang/String;)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mAbrirPreparada = NULL; }
  mAbrirPausada = (*env)->GetStaticMethodID(env, cls, "abrirPausada", "(Ljava/lang/String;Ljava/lang/String;IIIILjava/lang/String;)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mAbrirPausada = NULL; }
  mPararMantendoPreparo = (*env)->GetStaticMethodID(env, cls, "pararMantendoPreparo", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mPararMantendoPreparo = NULL; }
  mOutroAudio = (*env)->GetStaticMethodID(env, cls, "outroAudio",
      "(IILjava/lang/String;Ljava/lang/String;Ljava/lang/String;IILjava/lang/String;Ljava/lang/String;Ljava/lang/String;I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mOutroAudio = NULL; }
  mDoadorAjustar = (*env)->GetStaticMethodID(env, cls, "doadorAjustar", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mDoadorAjustar = NULL; }
  mDoadorSondar = (*env)->GetStaticMethodID(env, cls, "doadorSondar", "(Ljava/lang/String;Ljava/lang/String;I)I");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mDoadorSondar = NULL; }
  mDoadorSondaResultado = (*env)->GetStaticMethodID(env, cls, "doadorSondaResultado", "(I)Ljava/lang/String;");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mDoadorSondaResultado = NULL; }
  mDoadorSondaCancelar = (*env)->GetStaticMethodID(env, cls, "doadorSondaCancelar", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mDoadorSondaCancelar = NULL; }
  mDoadorCasar = (*env)->GetStaticMethodID(env, cls, "doadorCasar", "(II)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mDoadorCasar = NULL; }
  mDoadorCasarParar = (*env)->GetStaticMethodID(env, cls, "doadorCasarParar", "()V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mDoadorCasarParar = NULL; }
#ifdef LEGSYNC_AUDIO_TRECHOS
  mAudioSyncArmar = (*env)->GetStaticMethodID(env, cls, "audioSyncArmar", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mAudioSyncArmar = NULL; }
  mAudioSyncAssumir = (*env)->GetStaticMethodID(env, cls, "audioSyncAssumir",
                                                "(Ljava/lang/String;Ljava/lang/String;[J[J[Ljava/lang/String;)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mAudioSyncAssumir = NULL; }
  mAudioSyncParar = (*env)->GetStaticMethodID(env, cls, "audioSyncParar", "()V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mAudioSyncParar = NULL; }
  ligarReservaAudio();
#endif
#ifdef NV_AND_DOADOR
  mDoadorAbrir = (*env)->GetStaticMethodID(env, cls, "doadorAbrir", "(Ljava/lang/String;Ljava/lang/String;II)Z");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mDoadorAbrir = NULL; }
  mDoadorFechar = (*env)->GetStaticMethodID(env, cls, "doadorFechar", "(I)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mDoadorFechar = NULL; }
  mDoadorMapa = (*env)->GetStaticMethodID(env, cls, "doadorMapa", "(DD[D[D[D[IIZ)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mDoadorMapa = NULL; }
  mDoadorEscolher = (*env)->GetStaticMethodID(env, cls, "doadorEscolher", "(II)V");
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); mDoadorEscolher = NULL; }
#endif
  return mAbrir && mParar && mPausar && mBuscar && mVolume && mJanela && mEscolher;
}

// Chamado pelo Kotlin (NvPlayer.iniciar), no fio principal, que ve a classe do
// app. Guarda a classe e os jmethodID para os fios do SDL usarem depois.
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeIniciar(JNIEnv *env, jclass cls) {
  if (!gCls) {
    // Se a casca for velha e os metodos nao resolverem, a referencia nao pode
    // ficar pendurada: sem o delete ela vaza a cada retentativa do plano B.
    jclass ref = (jclass)(*env)->NewGlobalRef(env, cls);
    if (ref && resolverMetodosEm(env, ref)) gCls = ref;
    else if (ref) (*env)->DeleteGlobalRef(env, ref);
  }
  if (!gCls) printf("[video] android: metodos do NvPlayer nao achados\n");
  else printf("[video] android: ponte do NvPlayer pronta\n");
  fflush(stdout);
}

static NvAvOffset audioAvOffset = NV_AVOFFSET_INIT;

// --- the sound of the music, for what moves with it (SomMedido.kt, lmnivel.h) ---
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeSom(JNIEnv *env, jclass cls, jobject pcm, jint de, jint bytes, jlong us, jint hz, jint canais, jint tipo) {
  const char *p;
  jlong cap;
  (void)cls;
  if (!lmnivel_ativo() || de < 0 || bytes <= 0) return;
  p = (*env)->GetDirectBufferAddress(env, pcm);
  cap = (*env)->GetDirectBufferCapacity(env, pcm);
  if (!p || (jlong)de + bytes > cap || (de & (tipo == LMNIVEL_FLOAT ? 3 : 1))) return;
  lmnivel_som(p + de, bytes, us, hz, canais, tipo);
}
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeSomRelogio(JNIEnv *env, jclass cls, jlong us) { (void)env; (void)cls; lmnivel_relogio(us, SDL_GetTicks()); }
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeSomLimpar(JNIEnv *env, jclass cls) { (void)env; (void)cls; lmnivel_limpar(); }

// --- formato na entrada do AudioSink (SaidaAudioSink.kt) ---------------------
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioEstado(JNIEnv *env, jclass cls, jint fmt) {
  (void)env; (void)cls;
  // F07: the same sink-input format decides the boost. SaidaAudioSink FMT_*
  // (0 none, 1 PCM, 2 bitstream) maps 1:1 to CB_GANHO_* (unknown, PCM,
  // passthrough): with bitstream the gain processor never sees samples.
  { static int ultimoGanho = -1;
    int g = fmt == 1 ? CB_GANHO_PCM : fmt == 2 ? CB_GANHO_PASSTHROUGH : CB_GANHO_DESCONHECIDO;
    cacheboost_ganho_relato(g);
    if (g != ultimoGanho && g != CB_GANHO_DESCONHECIDO) {
      printf("[video] android audio: %s\n", g == CB_GANHO_PASSTHROUGH ? "passthrough (sem reforco)" : "PCM (reforco disponivel)");
      fflush(stdout);
    }
    ultimoGanho = g; }
}

// Plano B se o Kotlin nao chamou nativeIniciar antes do primeiro uso (lib
// carregada depois do iniciar): o ClassLoader da Activity enxerga a classe.
static int garantirPonte(JNIEnv *env) {
  jobject act;
  jclass cAct, cLoader, achada;
  jmethodID mGet, mLoad;
  jobject loader;
  jstring nome;
  if (gCls) return 1;
  act = (jobject)SDL_AndroidGetActivity();
  if (!act) return 0;
  cAct = (*env)->GetObjectClass(env, act);
  mGet = (*env)->GetMethodID(env, cAct, "getClassLoader", "()Ljava/lang/ClassLoader;");
  loader = mGet ? (*env)->CallObjectMethod(env, act, mGet) : NULL;
  cLoader = loader ? (*env)->GetObjectClass(env, loader) : NULL;
  mLoad = cLoader ? (*env)->GetMethodID(env, cLoader, "loadClass", "(Ljava/lang/String;)Ljava/lang/Class;") : NULL;
  nome = (*env)->NewStringUTF(env, "space.nuvio.nativelegacy.NvPlayer");
  achada = (mLoad && nome) ? (jclass)(*env)->CallObjectMethod(env, loader, mLoad, nome) : NULL;
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); achada = NULL; }
  if (achada) {
    jclass ref = (jclass)(*env)->NewGlobalRef(env, achada);
    if (ref && resolverMetodosEm(env, ref)) gCls = ref;
    else if (ref) (*env)->DeleteGlobalRef(env, ref);
  }
  if (nome) (*env)->DeleteLocalRef(env, nome);
  if (achada) (*env)->DeleteLocalRef(env, achada);
  if (cLoader) (*env)->DeleteLocalRef(env, cLoader);
  if (loader) (*env)->DeleteLocalRef(env, loader);
  (*env)->DeleteLocalRef(env, cAct);
  (*env)->DeleteLocalRef(env, act);
  return gCls != NULL;
}

// UTF-8 -> jstring (UTF-16). O NewStringUTF do JNI e UTF-8 MODIFICADO e erra
// em tudo fora do BMP; cabecalhos e URLs raramente passam disso, mas o custo e
// pequeno.
static jstring paraJString(JNIEnv *env, const char *s) {
  jchar buf[NV_MEDIA_URL_MAX];
  int n = 0;
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  while (*p && n < NV_MEDIA_URL_MAX - 2) {
    unsigned c = *p++, extra = 0;
    if (c >= 0xF0) { c &= 0x07; extra = 3; }
    else if (c >= 0xE0) { c &= 0x0F; extra = 2; }
    else if (c >= 0xC0) { c &= 0x1F; extra = 1; }
    else if (c >= 0x80) c = 0xFFFD;
    while (extra-- && (*p & 0xC0) == 0x80) c = (c << 6) | (*p++ & 0x3F);
    if (c >= 0x10000) { c -= 0x10000; buf[n++] = (jchar)(0xD800 + (c >> 10)); buf[n++] = (jchar)(0xDC00 + (c & 0x3FF)); }
    else buf[n++] = (jchar)c;
  }
  return (*env)->NewString(env, buf, n);
}

// jstring (UTF-16) -> UTF-8 de verdade em dst (GetStringUTFChars daria CESU-8
// para emoji, que o SDL_ttf nao le).
static void deJString(JNIEnv *env, jstring js, char *dst, size_t tam) {
  const jchar *u;
  jsize n, i;
  size_t o = 0;
  if (tam == 0) return;
  dst[0] = 0;
  if (!js) return;
  u = (*env)->GetStringChars(env, js, NULL);
  if (!u) return;
  n = (*env)->GetStringLength(env, js);
  for (i = 0; i < n && o + 5 < tam; i++) {
    unsigned c = u[i];
    if (c >= 0xD800 && c < 0xDC00 && i + 1 < n && u[i + 1] >= 0xDC00 && u[i + 1] < 0xE000) {
      c = 0x10000 + ((c - 0xD800) << 10) + (u[i + 1] - 0xDC00); i++;
    }
    if (c < 0x80) dst[o++] = (char)c;
    else if (c < 0x800) { dst[o++] = (char)(0xC0 | (c >> 6)); dst[o++] = (char)(0x80 | (c & 0x3F)); }
    else if (c < 0x10000) { dst[o++] = (char)(0xE0 | (c >> 12)); dst[o++] = (char)(0x80 | ((c >> 6) & 0x3F)); dst[o++] = (char)(0x80 | (c & 0x3F)); }
    else { dst[o++] = (char)(0xF0 | (c >> 18)); dst[o++] = (char)(0x80 | ((c >> 12) & 0x3F));
           dst[o++] = (char)(0x80 | ((c >> 6) & 0x3F)); dst[o++] = (char)(0x80 | (c & 0x3F)); }
  }
  dst[o] = 0;
  (*env)->ReleaseStringChars(env, js, u);
}

// Env do fio que chama (o SDL ja anexa o fio do app) ou NULL sem ponte.
static JNIEnv *ambiente(void) {
  JNIEnv *env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  if (!env || !garantirPonte(env)) return NULL;
  return env;
}
static void fimChamada(JNIEnv *env) {
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); printf("[video] android: excecao no NvPlayer\n"); fflush(stdout); }
}
static void kSemArg(jmethodID m) {
  JNIEnv *env = ambiente();
  if (!env) return;
  (*env)->CallStaticVoidMethod(env, gCls, m);
  fimChamada(env);
}
static void kInt(jmethodID m, int v) {
  JNIEnv *env = ambiente();
  if (!env) return;
  (*env)->CallStaticVoidMethod(env, gCls, m, (jint)v);
  fimChamada(env);
}

static void kEscolher(int tipo, int idx) {
  JNIEnv *env = ambiente();
  if (!env) return;
  (*env)->CallStaticVoidMethod(env, gCls, mEscolher, (jint)tipo, (jint)idx);
  fimChamada(env);
}

// Até o primeiro callback completo a rota é desconhecida. A UI consulta só
// este espelho, inclusive antes da leitura antecipada das legendas MKV.
static atomic_int preparoRede;
// Só o fio da UI lê as preferências e a taxa pedida. A confirmação de
// partida no Media3 compara a geração uma única vez, sem acessar a UI.
static atomic_uint partidaGeracao;
JNIEXPORT jboolean JNICALL
Java_space_nuvio_nativelegacy_NvPlayer_nativePartidaPermitida(JNIEnv *env, jclass cls, jint geracao) {
  (void)env; (void)cls;
  return geracao > 0 && atomic_load_explicit(&partidaGeracao, memory_order_acquire) == (unsigned)geracao
    ? JNI_TRUE : JNI_FALSE;
}
int video_android_preparo_permitido(void) {
  return atomic_load_explicit(&preparoRede, memory_order_acquire);
}
JNIEXPORT void JNICALL
Java_space_nuvio_nativelegacy_NvPlayer_nativePreparoRede(JNIEnv *env, jclass cls, jboolean permite) {
  (void)env; (void)cls;
  atomic_store_explicit(&preparoRede, permite == JNI_TRUE, memory_order_release);
}

// Uma consulta por abertura elegível, depois de conhecer o host final.
// Apenas a janela de transferência do próprio player, nunca um speed test.
static int partidaKbps(uint64_t rede, const char *origem, uint64_t agoraMs) {
  const char *host = !origem ? NULL : !strncmp(origem, "https://", 8) ? origem + 8 :
                     !strncmp(origem, "http://", 7) ? origem + 7 : NULL;
  StreamfitFoto foto;
  if (!rede || !agoraMs || !host || !*host || strpbrk(host, "/?#@")) return 0;
  streamfit_foto(&foto, agoraMs);
  if (foto.rede != rede) return 0;
  for (int i = 0; i < foto.n; i++) {
    const StreamfitHost *h = foto.hosts + i;
    if (strcmp(host, h->host)) continue;
    // medidaMs é o fim do último intervalo da janela. PassivoMedidor
    // descarta amostras com mais de 120 s ao publicar. Aqui limitamos
    // separadamente a idade da janela desde seu último intervalo.
    if (h->origem != SF_ORIGEM_PASSIVA || h->amostras < 10 ||
        !h->medidaMs || h->medidaMs > agoraMs || agoraMs - h->medidaMs > 120000) return 0;
    return h->sustentadoKbps;
  }
  return 0;
}
JNIEXPORT jint JNICALL
Java_space_nuvio_nativelegacy_NvPlayer_nativePartidaKbps(JNIEnv *env, jclass cls, jlong rede, jstring origem) {
  (void)cls;
  if (rede <= 0 || !origem || !video_android_preparo_permitido()) return 0;
  const char *u = (*env)->GetStringUTFChars(env, origem, NULL);
  if (!u) return 0;
  int kbps = partidaKbps((uint64_t)rede, u, streamfit_agora_ms());
  (*env)->ReleaseStringUTFChars(env, origem, u);
  return (jint)kbps;
}

// stream_cdn_lembrar no Android (android.c liga). Fio da verificacao, sem JNI.
void video_android_destino_lembrar(const char *orig, const char *fim, const char *cab, uint64_t sessao) {
  (void)sessao;   // a mesma URL com os mesmos cabecalhos ja e da mesma conta
  destinoGuardar(orig, fim, cab, nv_ticks64());
}
// Antes de abrir ou preparar `url`: o player comeca no CDN que a verificacao
// acabou de ver. Falhar aqui so custa o redirecionamento de sempre.
static void destinoEntregar(JNIEnv *env, const char *url, const char *cab, jstring u, jstring c) {
  char *fim = mDestinoConferido ? destinoTomar(url, cab, nv_ticks64()) : NULL;
  jstring f;
  if (!fim) return;
  f = paraJString(env, fim);
  free(fim);
  if (f && !(*env)->ExceptionCheck(env)) (*env)->CallStaticVoidMethod(env, gCls, mDestinoConferido, u, c, f);
  if (f) (*env)->DeleteLocalRef(env, f);
  fimChamada(env);
}

static int precarregarVideo(const char *url, const char *cab, double segundos,
                            double pct, int buffer, int cacheMb, unsigned token,
                            const char *idiomaAudio, int kbps, int proximo) {
  JNIEnv *env;
  jmethodID metodo;
  jstring u, c, a;
  int inicioMs, fracao, ok;
  if (!video_android_preparo_permitido() || !url || !*url || !token ||
      token > INT_MAX || xtream_url_limitada(url)) return 0;
  env = ambiente();
  metodo = proximo ? mPrepararProximo : mPreparar;
  if (!env || !metodo || !mPrepararEstado || !mCancelarPreparo || !mAbrirPreparada) return 0;
  inicioMs = isfinite(segundos) && segundos > 0.0 && segundos <= INT_MAX / 1000.0
               ? (int)(segundos * 1000.0) : 0;
  fracao = !inicioMs && isfinite(pct) && pct > 0.0 && pct < 100.0
               ? (int)(pct * 100.0 + 0.5) : 0;
  u = paraJString(env, nv_media_url(url));
  c = u && !(*env)->ExceptionCheck(env) ? paraJString(env, cab ? cab : "") : NULL;
  a = c && !(*env)->ExceptionCheck(env) ? paraJString(env, idiomaAudio ? idiomaAudio : "") : NULL;
  if (!u || !c || !a) {
    if (u) (*env)->DeleteLocalRef(env, u);
    if (c) (*env)->DeleteLocalRef(env, c);
    if (a) (*env)->DeleteLocalRef(env, a);
    fimChamada(env); return 0;
  }
  destinoEntregar(env, url, cab, u, c);
  (*env)->CallStaticVoidMethod(env, gCls, metodo, u, c, (jint)inicioMs,
      (jint)fracao, (jint)token, (jint)buffer, (jint)cacheMb, a, (jint)kbps);
  ok = !(*env)->ExceptionCheck(env);
  (*env)->DeleteLocalRef(env, u); (*env)->DeleteLocalRef(env, c);
  (*env)->DeleteLocalRef(env, a);
  fimChamada(env);
  return ok;
}
int video_precarregar(const char *url, const char *cab, double segundos,
                     double pct, int buffer, int cacheMb, unsigned token, const char *idiomaAudio, int kbps) {
  return precarregarVideo(url, cab, segundos, pct, buffer, cacheMb, token, idiomaAudio, kbps, 0);
}
int video_precarregar_proximo(const char *url, const char *cab, double segundos,
                             double pct, int buffer, int cacheMb, unsigned token, const char *idiomaAudio, int kbps) {
  return precarregarVideo(url, cab, segundos, pct, buffer, cacheMb, token, idiomaAudio, kbps, 1);
}
int video_precarregar_estado(unsigned token) {
  JNIEnv *env = ambiente();
  int estado;
  if (!env || !mPrepararEstado || !token || token > INT_MAX) return 0;
  estado = (*env)->CallStaticIntMethod(env, gCls, mPrepararEstado, (jint)token);
  if ((*env)->ExceptionCheck(env)) { fimChamada(env); return 0; }
  return estado >= -1 && estado <= 2 ? estado : 0;
}
void video_precarregar_cancelar(unsigned token) {
  JNIEnv *env;
  if (!token || preparoAdotar == token) preparoAdotar = 0;
  env = ambiente();
  if (env && mCancelarPreparo)
    (*env)->CallStaticVoidMethod(env, gCls, mCancelarPreparo, (jint)token);
  if (env) fimChamada(env);
}
void video_precarregar_adotar(unsigned token) { preparoAdotar = token <= INT_MAX ? token : 0; }

#ifdef LEGSYNC_AUDIO_TRECHOS
// --- RESERVA POR AUDIO DA SINCRONIA DE LEGENDA (06/11; legsync.h) -----------
// A sincronia por audio do NuvioTV-Reshaped mora na casca (ReservaAudio.kt).
// legsync chama estas tres no fio do player, fora do proprio lock; o Kotlin so
// posta ao fio principal. As falas da legenda vao prontas: o C ja baixou e leu.
static void raArmar(int dadosMoveis) {
  JNIEnv *env = ambiente();
  if (!env || !mAudioSyncArmar) return;
  (*env)->CallStaticVoidMethod(env, gCls, mAudioSyncArmar, (jint)(dadosMoveis ? 1 : 0));
  fimChamada(env);
}

// UTF-8 longo -> jstring (paraJString tem teto de URL).
static jstring jstringLongo(JNIEnv *env, const char *s) {
  size_t n = s ? strlen(s) : 0, k = 0;
  jchar *buf = malloc((n + 1) * sizeof *buf);
  const unsigned char *p = (const unsigned char *)(s ? s : "");
  jstring r;
  if (!buf) return NULL;
  while (*p) {
    unsigned c = *p++, extra = 0;
    if (c >= 0xF0) { c &= 0x07; extra = 3; }
    else if (c >= 0xE0) { c &= 0x0F; extra = 2; }
    else if (c >= 0xC0) { c &= 0x1F; extra = 1; }
    else if (c >= 0x80) c = 0xFFFD;
    while (extra-- && (*p & 0xC0) == 0x80) c = (c << 6) | (*p++ & 0x3F);
    if (c >= 0x10000) { c -= 0x10000; buf[k++] = (jchar)(0xD800 + (c >> 10)); buf[k++] = (jchar)(0xDC00 + (c & 0x3FF)); }
    else buf[k++] = (jchar)c;
  }
  r = (*env)->NewString(env, buf, (jsize)k);
  free(buf);
  return r;
}

static void raAssumir(const char *chave, const char *idioma, const LegendaDocumento *doc) {
  JNIEnv *env = ambiente();
  const LegendaCue *v;
  int n = 0, i;
  jlongArray ini = NULL, fim = NULL;
  jobjectArray txt = NULL;
  jclass cStr;
  jstring jc = NULL, ji = NULL;
  if (!env || !mAudioSyncAssumir || !doc) return;
  v = legenda_documento_dados(doc, &n);
  if (n < 0) n = 0;
  cStr = (*env)->FindClass(env, "java/lang/String");
  ini = (*env)->NewLongArray(env, n);
  fim = (*env)->NewLongArray(env, n);
  txt = cStr ? (*env)->NewObjectArray(env, n, cStr, NULL) : NULL;
  jc = jstringLongo(env, chave); ji = paraJString(env, idioma ? idioma : "");
  if (ini && fim && txt && jc && ji) {
    jlong *a = malloc((size_t)(n ? n : 1) * sizeof *a), *b = malloc((size_t)(n ? n : 1) * sizeof *b);
    if (a && b) {
      for (i = 0; i < n; i++) {
        jstring t = jstringLongo(env, v[i].texto);
        a[i] = (jlong)llround(v[i].inicio * 1000.0); b[i] = (jlong)llround(v[i].fim * 1000.0);
        if (t) { (*env)->SetObjectArrayElement(env, txt, i, t); (*env)->DeleteLocalRef(env, t); }
      }
      (*env)->SetLongArrayRegion(env, ini, 0, n, a);
      (*env)->SetLongArrayRegion(env, fim, 0, n, b);
      (*env)->CallStaticVoidMethod(env, gCls, mAudioSyncAssumir, jc, ji, ini, fim, txt);
    }
    free(a); free(b);
  }
  fimChamada(env);
  if (jc) (*env)->DeleteLocalRef(env, jc);
  if (ji) (*env)->DeleteLocalRef(env, ji);
  if (ini) (*env)->DeleteLocalRef(env, ini);
  if (fim) (*env)->DeleteLocalRef(env, fim);
  if (txt) (*env)->DeleteLocalRef(env, txt);
  if (cStr) (*env)->DeleteLocalRef(env, cStr);
}

static void raParar(void) {
  JNIEnv *env = ambiente();
  if (!env || !mAudioSyncParar) return;
  (*env)->CallStaticVoidMethod(env, gCls, mAudioSyncParar);
  fimChamada(env);
}

static const LegSyncAudio reservaAudio = { raArmar, raAssumir, raParar };
static void ligarReservaAudio(void) {
  legsync_audio_backend(mAudioSyncArmar && mAudioSyncAssumir && mAudioSyncParar ? &reservaAudio : NULL);
}

// Do Kotlin (fio principal, a cada mudanca do mapa).
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncModelo(JNIEnv *env, jclass cls,
    jstring chave, jlongArray de, jdoubleArray escala, jdoubleArray desloc, jboolean estimado) {
  char k[1024];
  LegSyncAudioTrecho t[LEGSYNC_AUDIO_TRECHOS];
  jsize n, i;
  (void)cls;
  deJString(env, chave, k, sizeof k);
  n = de ? (*env)->GetArrayLength(env, de) : 0;
  if (escala && (*env)->GetArrayLength(env, escala) < n) n = (*env)->GetArrayLength(env, escala);
  if (desloc && (*env)->GetArrayLength(env, desloc) < n) n = (*env)->GetArrayLength(env, desloc);
  if (!escala || !desloc) n = 0;
  if (n > LEGSYNC_AUDIO_TRECHOS) n = LEGSYNC_AUDIO_TRECHOS;
  for (i = 0; i < n; i++) {
    jlong d; jdouble e, s;
    (*env)->GetLongArrayRegion(env, de, i, 1, &d);
    (*env)->GetDoubleArrayRegion(env, escala, i, 1, &e);
    (*env)->GetDoubleArrayRegion(env, desloc, i, 1, &s);
    t[i].deMs = (long long)d; t[i].escala = (double)e; t[i].deslocMs = (double)s;
  }
  if ((*env)->ExceptionCheck(env)) { (*env)->ExceptionClear(env); return; }
  legsync_audio_modelo(k, t, (int)n, estimado ? 1 : 0);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncFalhou(JNIEnv *env, jclass cls,
    jstring chave, jstring motivo) {
  char k[1024], m[128];
  (void)cls;
  deJString(env, chave, k, sizeof k); deJString(env, motivo, m, sizeof m);
  legsync_audio_falhou(k, m);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncTrocar(JNIEnv *env, jclass cls,
    jstring chave, jstring url) {
  char k[1024], u[1024];
  (void)cls;
  deJString(env, chave, k, sizeof k); deJString(env, url, u, sizeof u);
  legsync_audio_trocar(k, u);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncLog(JNIEnv *env, jclass cls, jstring texto) {
  char t[2048];   // [quadro] lines carry the panel's whole mode list
  (void)cls;
  deJString(env, texto, t, sizeof t);
  printf("%s\n", t);
  fflush(stdout);
}

// Separadores das listas que voltam ao Kotlin (ReservaAudio.kt): registro
// 0x1E, campo 0x1F; tirados do texto, que nunca os tem de proposito.
static void raJuntar(char **buf, size_t *n, size_t *cap, const char *s, int limpar) {
  size_t k = strlen(s ? s : "");
  if (*n + k + 2 > *cap) {
    size_t novo = (*cap ? *cap * 2 : 4096); char *b;
    while (novo < *n + k + 2) novo *= 2;
    b = realloc(*buf, novo);
    if (!b) return;
    *buf = b; *cap = novo;
  }
  for (size_t i = 0; i < k; i++) {
    char c = s[i];
    if (limpar && (c == 0x1E || c == 0x1F)) c = ' ';
    (*buf)[(*n)++] = c;
  }
  (*buf)[*n] = 0;
}

// As legendas dos add-ons desta sessao (candidatas da troca): url, idioma, nome.
JNIEXPORT jstring JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncCandidatas(JNIEnv *env, jclass cls) {
  Legenda *v = malloc(sizeof *v * LEG_MAX);
  char *buf = NULL; size_t n = 0, cap = 0;
  int nv, i;
  jstring r;
  (void)cls;
  if (!v) return NULL;
  nv = addons_legendas_copiar(v, LEG_MAX, NULL, NULL);
  for (i = 0; i < nv; i++) {
    if (!v[i].url[0]) continue;
    if (n) raJuntar(&buf, &n, &cap, "\x1e", 0);
    raJuntar(&buf, &n, &cap, v[i].url, 1); raJuntar(&buf, &n, &cap, "\x1f", 0);
    raJuntar(&buf, &n, &cap, legenda_idioma(v[i].idioma, v[i].arquivo), 1); raJuntar(&buf, &n, &cap, "\x1f", 0);
    raJuntar(&buf, &n, &cap, v[i].provedor[0] ? v[i].provedor : v[i].rotulo, 1);
  }
  free(v);
  r = jstringLongo(env, buf ? buf : "");
  free(buf);
  return r;
}

// Baixa e le uma legenda pelo caminho de sempre (rede, charset, SRT/ASS/VTT):
// "inicioMs 0x1F fimMs 0x1F texto" por registro. Bloqueante: so dos fios do
// controlador Kotlin, nunca do principal.
JNIEXPORT jstring JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSyncFalas(JNIEnv *env, jclass cls, jstring url) {
  char u[1024], num[48];
  long nb = 0;
  char *bruto, *buf = NULL; size_t n = 0, cap = 0;
  LegendaDocumentoInfo info;
  LegendaDocumento *doc;
  const LegendaCue *v;
  int nc = 0, i;
  jstring r;
  (void)cls;
  deJString(env, url, u, sizeof u);
  if (!u[0]) return NULL;
  bruto = rede_baixar_bin(u, 20, &nb);
  if (!bruto) return NULL;
  memset(&info, 0, sizeof info);
  info.flags = LEGENDA_DOC_COMPLETO;
  doc = legenda_documento_bytes(bruto, nb, &info);
  free(bruto);
  if (!doc) return NULL;
  v = legenda_documento_dados(doc, &nc);
  for (i = 0; i < nc; i++) {
    if (n) raJuntar(&buf, &n, &cap, "\x1e", 0);
    snprintf(num, sizeof num, "%lld\x1f%lld\x1f", (long long)llround(v[i].inicio * 1000.0), (long long)llround(v[i].fim * 1000.0));
    raJuntar(&buf, &n, &cap, num, 0);
    raJuntar(&buf, &n, &cap, v[i].texto, 1);
  }
  legenda_documento_liberar(doc);
  r = buf ? jstringLongo(env, buf) : NULL;
  free(buf);
  return r;
}
#endif

// --- estado ------------------------------------------------------------------
#define MAX_FAIXAS NV_FAIXA_MAX
static VideoFaixa faixaAudio[MAX_FAIXAS], faixaLeg[MAX_FAIXAS];
static volatile int nAudio, nLeg, audioAtual, legAtual = -1;
static SDL_mutex *travaLeg;
static char legTexto[1024];
static Uint32 legAte;

static char urlAtual[NV_MEDIA_URL_MAX];
static char cabecalhos[2048];
// ULTIMA JANELA ENTREGUE ao Kotlin (dedupe de reenvio; ver janelaSeMudou, la
// embaixo, onde a regra vive junto das funcoes que enviam).
static int envX, envY, envW, envH, envEnc, temEnv;
static int prevista;   // a janela em vigor saiu de video_janela_prevista
// prontoLoad = o player preparou (evento 1); primeiroQuadro = evento 8.
// video_pronto() so e 1 com imagem (ver o cabecalho).
static _Atomic int superficieEstavel;
static int ativo;
static _Atomic int prontoLoad, primeiroQuadro, falhou, terminou, tocando, largura, altura;
// EV_FAIXA_VIDEO: 0 = sem faixa de video (ou ainda nao se sabe), 1 = tem e nao
// foi escolhida (sem decoder nesta TV), 2 = tem e foi escolhida, 3 = escolhida
// mas alem do que o decoder desta TV declara (video_alem_da_tv).
static _Atomic int faixaVideo;
static _Atomic int conflito, semDecoderAudio, seekDesistiu;
// PAUSA CONFIRMADA (player_suspender): o pedido daqui e o evento 3 do Kotlin
// DEPOIS dele. O evento chega do fio principal ~3 ms depois (medido na TCL,
// 02/10); um evento 2 (tocando) no meio desfaz a confirmacao.
static _Atomic int pausaPedida, pausaVista;
static _Atomic int durMs, bufferando, posMs, posNativoMs;
static pthread_mutex_t travaAmostra = PTHREAD_MUTEX_INITIALIZER;
static int posAmostraMs;
static Uint64 posAmostraEm;
// VELOCIDADE (#202, video.h): o ExoPlayer novo de cada abertura nasce em 1x
// (velEnviada = 100 no abrirSessao) e o video_bombear reaplica o pedido assim
// que ele esta pronto. setPlaybackSpeed aceita qualquer valor positivo; com o
// audio em PASSTHROUGH (bitstream ao receptor) eu acho que o sink nao consegue
// mudar o tempo e o Media3 segue em 1x, sem erro — nao provado em TV.
static volatile int velPedida = 100, velEnviada = 100, velRecusada;
static _Atomic Uint32 bufferDesde, tocandoDesde;
static _Atomic int tocandoVisto;  // O primeiro EV_TOCANDO pode chegar no tick zero.
static Uint32 liveRequestDesde;
static int liveRequestIniciado;
extern int player_eh_canal(void);

static volatile const char *hdrAtual = "none";
static volatile int dvAtual, atmosAtual;
static unsigned sessao;
// Signed position and buffer edge are sampled together in the same live window.
// Protected by travaRetomada and scoped to the current open generation.
static jlong livePosMs, liveBufferFimMs;
static int liveProgressoValido, liveBufferValido;
static _Atomic int sessaoAoVivo;   // a sessao atual e ao vivo (nativePos, fio principal) — lida sem a trava em video_pos (SDL)
static int sampleBytes = -1, samplePeakBytes = -1;
static unsigned liveSegmentoMs; // protected by travaRetomada; reset on each open
static Uint32 liveRecuperandoAte; // protected by travaRetomada, with the open generation
// F07: the player arms the next video_tocar with its cache limit
// (cacheboost_backend_cache); trailers never arm, so they stay uncached and
// at 100%. `cacheSessao` survives the reconnection reopens of that video.
static int bufferPreset, bufferEnviado;
// Playback StreamFit (redefit.h): declared kbps of this open (0 = trailer or
// unknown), sent sticky to Kotlin for the buffer size; last seek/track switch
// so their BUFFERING is not counted as a rebuffer. State under travaStats.
static int redeKbps, kbpsEnviado = -1;
static int fonteKbpsSessao; // pinned at source open, retained across reconnects
static volatile Uint32 acaoMs;
static int cacheArmado = -1, cacheSessao, cacheEnviado;
static _Atomic int playerSessao;   // written by the SDL thread; the frame release thread reads it (audio delay)
// Warm resume (#492): id of the title the player armed for the next open, the
// one of this open (empty for trailers/channels) and the one Kotlin has.
static char tituloArmado[96], tituloSessao[96], tituloEnviado[96];
static int ganhoEnviado = CB_VOL_NORMAL;
static int retomadaInicialEstado = -1;
static pthread_mutex_t travaRetomada = PTHREAD_MUTEX_INITIALIZER;

JNIEXPORT jboolean JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeLive(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  return player_eh_canal() != 0;
}
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeLiveRequest(JNIEnv *env, jclass cls, jint geracao) {
  (void)env; (void)cls;
  pthread_mutex_lock(&travaRetomada);
  if (ativo && (unsigned)geracao == sessao) {
    liveRequestDesde = SDL_GetTicks();
    liveRequestIniciado = 1;
    bufferDesde = liveRequestDesde;
  }
  pthread_mutex_unlock(&travaRetomada);
}
unsigned video_live_pedido_ms(void) {
  pthread_mutex_lock(&travaRetomada);
  unsigned ms = liveRequestIniciado ? SDL_GetTicks() - liveRequestDesde : 0;
  pthread_mutex_unlock(&travaRetomada);
  return ms;
}
#define ANDROID_FURO_PRAZO_MS 3000u   // sem quadro (so audio): abre 3 s depois de tocar

typedef struct {
  unsigned geracao;
  int identificado;
  int cod;
  int isVideo;
  char txt[64];
} AndroidErroSnapshot;

// RECONEXAO (video_reconexao.h): igual ao .tpk. O evento 5 so ANOTA; a
// decisao e o recarregar sao do video_bombear.
static NvReconexao recon;
static int reconProxima, reconPermitida, reconIniciou;
static int reconErroPend, reconErroCod, reconErroVideo, reconErroAudio;
static int reconAudio = -1, reconLeg = -1;
static volatile int reconFaixasPend;
static int reconBuscarMs = -1;
static int reconPausado;
static int recarregarPausa = -1, recarregarPosMs;
static char erroTxt[64];
// TorBox burn-in reopen landing (tbq_host_reabrir): the point video_pos holds
// until the new player plays (-1 none).
static double tbqSegura = -1;
#ifdef NV_ASS_LIBASS
static MkvFaixa mkvFx[MKV_MAX_FAIXAS];
static volatile int mkvN, mkvEstado, faixasNovas, mkvSondarJa, mkvNaoMkv;
static volatile unsigned mkvGeracao;
static Uint32 mkvOlhou;
static pthread_mutex_t travaFaixasMkv = PTHREAD_MUTEX_INITIALIZER;
static void sondaZerar(const char *u, int limitada);
#endif
static unsigned reconErroGeracao;
static int reconErroIdentificado;
static AndroidErroSnapshot consErro;
// Ordem de trava: travaRetomada (externa) -> travaErro (interna).
// Pendente (reconErro*/erroTxt) e consumido (consErro) sao isolados sob a
// mesma trava: um evento pendente nunca altera o snapshot ja consumido.
static pthread_mutex_t travaErro = PTHREAD_MUTEX_INITIALIZER;

// Tipo da faixa do Media3 (C.TRACK_TYPE_*): 2 video -> 1; 1 audio (o renderer
// do doador, quando fundido) -> 2; o resto 0. E o `isVideo` das funcoes abaixo.
static int erroTipo(int tipo) { return tipo == 2 ? 1 : tipo == 1 ? 2 : 0; }

static int erroPublicarSeAtualEx(unsigned geracao, int exigirGeracao, int identificado,
                                 int cod, int isVideo, const char *txt) {
  int aceito = 0;
  pthread_mutex_lock(&travaRetomada);
  if (ativo && sessao != 0 && (!exigirGeracao || (geracao != 0 && geracao == sessao))) {
    pthread_mutex_lock(&travaErro);
    if (identificado || !(reconErroPend && reconErroIdentificado && reconErroGeracao == sessao)) {
      reconErroGeracao = sessao;
      reconErroIdentificado = identificado ? 1 : 0;
      reconErroCod = cod;
      reconErroVideo = isVideo == 1;
      reconErroAudio = isVideo == 2;
      if (txt) snprintf(erroTxt, sizeof erroTxt, "%s", txt);
      else erroTxt[0] = 0;
      reconErroPend = 1;
      tocando = 0;
      aceito = 1;
    }
    pthread_mutex_unlock(&travaErro);
  }
  pthread_mutex_unlock(&travaRetomada);
  return aceito;
}

static int erroPublicarSeAtual(unsigned geracao, int cod, int isVideo, const char *txt) {
  return erroPublicarSeAtualEx(geracao, 1, 1, cod, isVideo, txt);
}

static int erroPublicarAtual(int cod, int isVideo, const char *txt) {
  return erroPublicarSeAtualEx(0, 0, 1, cod, isVideo, txt);
}

static int erroPublicarLegado(int cod, int isVideo, const char *txt) {
  return erroPublicarSeAtualEx(0, 0, 0, cod, isVideo, txt);
}

static int erroTomar(int *cod, char *txt, size_t txtTam) {
  int pend = 0;
  pthread_mutex_lock(&travaRetomada);
  pthread_mutex_lock(&travaErro);
  if (reconErroPend) {
    if (ativo && reconErroGeracao != 0 && reconErroGeracao == sessao) {
      consErro.geracao = reconErroGeracao;
      consErro.identificado = reconErroIdentificado;
      consErro.cod = reconErroCod;
      consErro.isVideo = reconErroVideo;
      snprintf(consErro.txt, sizeof consErro.txt, "%s", erroTxt);
      *cod = reconErroCod;
      if (txt && txtTam) snprintf(txt, txtTam, "%s", erroTxt);
      pend = 1;
    }
    reconErroGeracao = 0;
    reconErroIdentificado = 0;
    reconErroCod = 0;
    reconErroVideo = reconErroAudio = 0;
    erroTxt[0] = 0;
    reconErroPend = 0;
  }
  pthread_mutex_unlock(&travaErro);
  pthread_mutex_unlock(&travaRetomada);
  return pend;
}

static int erroPendente(void) {
  int pend;
  pthread_mutex_lock(&travaRetomada);
  pthread_mutex_lock(&travaErro);
  pend = reconErroPend && ativo && reconErroGeracao != 0 && reconErroGeracao == sessao;
  pthread_mutex_unlock(&travaErro);
  pthread_mutex_unlock(&travaRetomada);
  return pend;
}

// Media3 I/O failures, including HTTP rejection and premature EOF. Recovery
// is bounded; the app can renew the addon URL after reopening fails.
static int erroDeRede(int cod) { return (cod >= 2000 && cod <= 2002) ||
                                      (cod >= 2004 && cod <= 2006) || cod == 2008; }

void video_escolher_audio(int i);

// --- audio from another source (audioext.h) ------------------------------------
// The state lives in audioext.c and belongs to the app's thread; the Kotlin
// player (main thread) only leaves events here, video_bombear hands them over.
// OUTRA_KT: this Kotlin engine (AudioDeOutraFonte.kt) serves only a build
// without the C donor engine (NV_AND_DOADOR, dts/doador_android.c), which
// drives the same audioext menus and also follows cuts, speeds and TorBox.
#ifdef NV_AND_DOADOR
#define OUTRA_KT 0
#else
#define OUTRA_KT 1
#endif
enum { DOA_TOCANDO = 1, DOA_FALHOU = 2, DOA_CENA = 3, DOA_LENTO = 4, DOA_CASOU = 5 };
typedef struct { int ger, evento, a; char texto[160]; } DoaEvento;
#define DOA_FILA 16
static DoaEvento doaFila[DOA_FILA];
static int doaIni, doaN;
static pthread_mutex_t travaOutra = PTHREAD_MUTEX_INITIALIZER;
static int doaGer;                    // of the request in force; an event of an older one is dropped
static int doaProximo;                // the last open went with one: the next must say it does not
static int doaLigado;                 // the Kotlin player was asked for another file's audio
static unsigned doaPedidoVisto, doaOffsetVisto;
static int doaOffsetEnviado;
static int doaAutoFeito, doaAuto;     // the match at start (Settings), once per version; the one running is it
static unsigned doaVersao;            // that version (hash of its link), 0 none yet in this playback
static Uint32 doaOffsetEm;            // last CH+/CH- press not applied yet (0 none)
#define DOA_OFFSET_ESPERA_MS 250u     // held key: one re-read of the audio, not one per press
// The audio list the app reads is the other file's; the file's own choice waits here.
static volatile int listaDoador, audioProprio;

// The picture playing can take another file's audio: a title's own session, not
// a trailer, a channel or an account limited to one connection.
static int outraPossivel(void) {
  return mOutroAudio && playerSessao && urlAtual[0] && !player_eh_canal() && !xtream_url_limitada(urlAtual) &&
         audioext_pedido(urlAtual);
}
static void doadorPedir(int vivo) {
  JNIEnv *env = ambiente();
  AudioExtFaixa h;
  char langs[64];
  const AudioLembrada *lem = audioesc_tem_lembrada() ? audioesc_lembrada() : NULL;
  int quer = outraPossivel();
  jstring u, c, l, hi, hc, ht;
  if (!OUTRA_KT || !env || !mOutroAudio || (!quer && !(vivo ? doaLigado : doaProximo))) return;
  if (!vivo) doaProximo = quer;
  memset(&h, 0, sizeof h);
  if (!audioext_faixa_dica(&h)) memset(&h, 0, sizeof h);
  // The one picked for this title, the one remembered by hand, the account's two.
  snprintf(langs, sizeof langs, "%s,%s,%s,%s", audioext_idioma(), lem && lem->idioma[0] ? lem->idioma : "", ling_audio(), ling_audio2());
  doaGer++;
  doaLigado = quer; doaAuto = 0;
  // A reconnection or another track of it keeps the sync it has.
  if (quer) {
    unsigned v = 5381;
    for (const char *p = audioext_url(); *p; p++) v = v * 33u ^ (unsigned char)*p;
    if (v != doaVersao) { doaVersao = v; doaAutoFeito = 0; }
  }
  // The match in progress was of the request before this one.
  if (audioext_dopasuj_ativo()) audioext_dopasuj_parar();
  doaOffsetVisto = audioext_offset_geracao(); doaOffsetEm = 0; doaOffsetEnviado = audioext_offset_ms();
  audioext_tocando_definir(0); audioext_carregando_definir(quer);
  u = paraJString(env, quer ? nv_media_url(audioext_url()) : ""); c = paraJString(env, quer ? audioext_cabecalhos() : "");
  l = paraJString(env, langs); hi = paraJString(env, h.idioma); hc = paraJString(env, h.codec); ht = paraJString(env, h.titulo);
  if (u && c && l && hi && hc && ht)
    (*env)->CallStaticVoidMethod(env, gCls, mOutroAudio, (jint)doaGer, (jint)vivo, u, c, l, (jint)audioext_faixa(),
                                 (jint)audioext_offset_ms(), hi, hc, ht, (jint)h.canais);
  if (u) (*env)->DeleteLocalRef(env, u);
  if (c) (*env)->DeleteLocalRef(env, c);
  if (l) (*env)->DeleteLocalRef(env, l);
  if (hi) (*env)->DeleteLocalRef(env, hi);
  if (hc) (*env)->DeleteLocalRef(env, hc);
  if (ht) (*env)->DeleteLocalRef(env, ht);
  fimChamada(env);
  printf("[ext-audio] android: %s%s, offset %+d ms, track %d, languages %s\n",
         quer ? "audio from " : "this file's own audio", quer ? audioext_nome() : "", audioext_offset_ms(), audioext_faixa(), langs);
  fflush(stdout);
}
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeDoador(JNIEnv *env, jclass cls, jint ger, jint evento, jint a, jstring texto) {
  (void)cls;
  pthread_mutex_lock(&travaOutra);
  if (doaN < DOA_FILA) {
    DoaEvento *e = &doaFila[(doaIni + doaN++) % DOA_FILA];
    e->ger = ger; e->evento = evento; e->a = a;
    deJString(env, texto, e->texto, sizeof e->texto);
  }
  pthread_mutex_unlock(&travaOutra);
}
static int doaTomar(DoaEvento *e) {
  int tem;
  pthread_mutex_lock(&travaOutra);
  if ((tem = doaN > 0)) { *e = doaFila[doaIni]; doaIni = (doaIni + 1) % DOA_FILA; doaN--; }
  pthread_mutex_unlock(&travaOutra);
  return tem;
}
// The matcher (dts/dts_match.inc): side 0 this file, 1 the other version. One
// match at a time (CasadorAudio holds the lock); its thread is the only user.
static DtsMatchEnv casaEnv[2];
JNIEXPORT jint JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeCasarAbrir(JNIEnv *env, jclass cls, jint lado, jint taxa, jint max) {
  float *v[DTS_MATCH_BANDS];
  int b;
  (void)env; (void)cls;
  if (lado < 0 || lado > 1 || max <= 0 || taxa <= 0) return 0;
  for (b = 0; b < DTS_MATCH_BANDS; b++) free(casaEnv[lado].env[b]);
  memset(&casaEnv[lado], 0, sizeof casaEnv[lado]);
  for (b = 0; b < DTS_MATCH_BANDS; b++)
    if (!(v[b] = malloc(sizeof(float) * (size_t)max))) { while (b--) free(v[b]); return 0; }
  dts_match_env_init(&casaEnv[lado], taxa, v, max);
  return 1;
}
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeCasarMono(JNIEnv *env, jclass cls, jint lado, jfloatArray mono, jint n) {
  jfloat *p;
  (void)cls;
  if (lado < 0 || lado > 1 || !casaEnv[lado].max || !(p = (*env)->GetFloatArrayElements(env, mono, NULL))) return;
  dts_match_env_push(&casaEnv[lado], p, n);
  (*env)->ReleaseFloatArrayElements(env, mono, p, JNI_ABORT);
}
// "sure;ms;place ms;percent;..." ("0" when the two could not be compared).
JNIEXPORT jstring JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeCasar(JNIEnv *env, jclass cls, jdouble t0, jdouble t0d, jdouble centro, jdouble raio) {
  DtsMatchSig m, d;
  DtsMatchResult r;
  char t[160] = "0";
  int b, i, n;
  (void)cls;
  for (b = 0; b < DTS_MATCH_BANDS; b++) { m.env[b] = casaEnv[0].env[b]; d.env[b] = casaEnv[1].env[b]; }
  m.n = casaEnv[0].n; m.t0 = t0; d.n = casaEnv[1].n; d.t0 = t0d;
  if (casaEnv[0].max && casaEnv[1].max && dts_match_search(&m, &d, 1.0, centro, raio, &r)) {
    // Not sure: is one of its places confirmed on the two halves (match_try_verify)?
    for (i = 0; !r.confident && i < r.ncand; i++)
      if (r.cand_score[i] >= 0.10 && dts_match_verify(&m, &d, 1.0, r.cand_off[i])) { r.confident = 1; r.offset_s = r.cand_off[i]; }
    n = snprintf(t, sizeof t, "%d;%ld", r.confident, lround(r.offset_s * 1000.0));
    for (i = 0; i < r.ncand; i++) n += snprintf(t + n, sizeof t - (size_t)n, ";%ld;%d", lround(r.cand_off[i] * 1000.0), (int)lround(r.cand_score[i] * 100.0));
  }
  return (*env)->NewStringUTF(env, t);
}
static void doadorCasar(int automatico) {
  if (!mDoadorCasar) { if (!automatico) audioext_dopasuj_resultado(0, NULL); return; }
  doaAuto = automatico;
  { JNIEnv *env = ambiente();
    if (!env) return;
    (*env)->CallStaticVoidMethod(env, gCls, mDoadorCasar, (jint)audioext_offset_ms(), (jint)audioext_dica_ms());
    fimChamada(env); }
}
// "ok;ms;how;hint ms;too heavy;place ms;percent;..." (CasadorAudio.kt)
static void doadorCasou(const char *t) {
  AudioExtDopasuj r;
  int v[11] = { 0 }, n = 0;
  memset(&r, 0, sizeof r);
  for (const char *p = t; p && n < 11; p = strchr(p, ';'), p = p ? p + 1 : NULL) v[n++] = atoi(p);
  r.ms = v[1]; r.como = v[2]; r.dica_ms = v[3]; r.pesado = v[4]; r.automatico = doaAuto;
  for (int i = 5; i + 1 < n; i += 2) { r.kand_ms[r.nkand] = v[i]; r.kand_pct[r.nkand++] = v[i + 1]; }
  doaAuto = 0;
  printf("[ext-audio] android: match result %d: offset %d ms how %d hint %d ms heavy %d\n", v[0], r.ms, r.como, r.dica_ms, r.pesado);
  fflush(stdout);
  audioext_dopasuj_resultado(v[0], &r);
}
static void outraBombear(double pos) {
  DoaEvento e;
  unsigned g;
  if (!OUTRA_KT) return;
  while (doaTomar(&e)) {
    if (e.ger != doaGer || !doaLigado) continue;
    if (e.evento == DOA_TOCANDO) {
      audioext_carregando_definir(0); audioext_tocando_definir(1);
      audioext_diferenca(e.a, 0);
      if (!doaAutoFeito && ajustes_audio_externo_auto()) { doaAutoFeito = 1; doadorCasar(1); }
    } else if (e.evento == DOA_FALHOU) {
      doaLigado = 0;
      audioext_tocando_definir(0); audioext_carregando_definir(0);
      // Clears the mark, or queues another copy of it (a new request below).
      audioext_falhou(!strcmp(e.texto, "timeout") ? i18n("A fonte não respondeu a tempo.")
                      : !strcmp(e.texto, "sem faixa de áudio") ? i18n("sem faixa de áudio") : e.texto);
    } else if (e.evento == DOA_CENA) audioext_seguir_evento(e.a, audioext_offset_ms());
    else if (e.evento == DOA_LENTO) audioext_lento_marcar(e.a);
    else if (e.evento == DOA_CASOU) doadorCasou(e.texto);
  }
  if (!playerSessao || !video_ativo()) return;
  g = audioext_pedido_geracao();
  if (g != doaPedidoVisto) { doaPedidoVisto = g; doadorPedir(1); }
  if (audioext_dopasuj_parar_consumir() && mDoadorCasarParar) {
    JNIEnv *env = ambiente();
    if (env) { (*env)->CallStaticVoidMethod(env, gCls, mDoadorCasarParar); fimChamada(env); }
  }
  if (audioext_dopasuj_pedido_consumir()) {
    if (doaLigado) doadorCasar(0);
    else audioext_dopasuj_resultado(0, NULL);
  }
  if (!doaLigado) { if (audioext_dopasuj_ativo()) audioext_dopasuj_resultado(0, NULL); return; }
  if (audioext_tocando()) audioext_posicao(pos);
  g = audioext_offset_geracao();
  if (g != doaOffsetVisto) { doaOffsetVisto = g; doaOffsetEm = SDL_GetTicks() | 1; }
  if (doaOffsetEm && SDL_GetTicks() - doaOffsetEm >= DOA_OFFSET_ESPERA_MS) {
    doaOffsetEm = 0;
    if (audioext_offset_ms() != doaOffsetEnviado && mDoadorAjustar) {
      doaOffsetEnviado = audioext_offset_ms();
      kInt(mDoadorAjustar, doaOffsetEnviado);
    }
  }
}
// audioext's reader thread: the header is read by Kotlin, polled here so that a
// cancel (*cancel != 0) answers at once.
static int doadorSonda(const char *url, const char *cab, AudioExtFaixa *out, int max, const int *cancel) {
  JNIEnv *env = ambiente();
  jstring u, c, js = NULL;
  int id = 0, n = -1, i;
  char *p, t[4096];
  if (!env || !mDoadorSondar || !mDoadorSondaResultado) return -1;
  u = paraJString(env, nv_media_url(url)); c = paraJString(env, cab ? cab : "");
  if (u && c) id = (*env)->CallStaticIntMethod(env, gCls, mDoadorSondar, u, c,
      (jint)(playerSessao && video_ativo() ? durMs : 0));   // a trailer is no measure for it
  if (u) (*env)->DeleteLocalRef(env, u);
  if (c) (*env)->DeleteLocalRef(env, c);
  fimChamada(env);
  while (id && !js) {
    if (cancel && __atomic_load_n(cancel, __ATOMIC_ACQUIRE)) {
      if (mDoadorSondaCancelar) (*env)->CallStaticVoidMethod(env, gCls, mDoadorSondaCancelar, (jint)id);
      fimChamada(env);
      return -1;
    }
    js = (jstring)(*env)->CallStaticObjectMethod(env, gCls, mDoadorSondaResultado, (jint)id);
    if ((*env)->ExceptionCheck(env)) { fimChamada(env); return -1; }
    if (!js) SDL_Delay(40);
  }
  if (!js) return -1;
  deJString(env, js, t, sizeof t);
  (*env)->DeleteLocalRef(env, js);
  n = atoi(t);
  if (n < 0) return n == AUDIOEXT_SONDA_PLACEHOLDER ? n : -1;
  for (i = 0, p = strchr(t, 0x1E); p && i < max; i++) {
    char *campo[5] = { "", "", "", "", "" }, *fim = strchr(p + 1, 0x1E);
    int k;
    if (fim) *fim = 0;
    for (k = 0, p++; p && k < 5; k++) { campo[k] = p; if ((p = strchr(p, 0x1F)) != NULL) *p++ = 0; }
    memset(&out[i], 0, sizeof out[i]);
    out[i].stream = atoi(campo[0]); out[i].canais = atoi(campo[1]);
    snprintf(out[i].codec, sizeof out[i].codec, "%s", campo[2]);
    snprintf(out[i].idioma, sizeof out[i].idioma, "%s", campo[3]);
    snprintf(out[i].titulo, sizeof out[i].titulo, "%s", campo[4]);
    p = fim;
  }
  return i;
}
static void doadorIniciarPonte(void) {
  if (OUTRA_KT && mOutroAudio && mDoadorSondar && mDoadorSondaResultado) audioext_definir_sonda_segura(doadorSonda);
}
static void doadorFechar(void) {
  if (!OUTRA_KT) return;   // doaNovaFonte
  doaLigado = 0; doaGer++; doaOffsetEm = 0; listaDoador = 0;
  audioext_tocando_definir(0); audioext_carregando_definir(0);
}

// A ORDEM DO AUDIO (audioescolha.h), como no video_tpk.c; sem regra que
// decida, fica a do arquivo.
static void escolherAudioPreferido(void) {
  AudioCand c[MAX_FAIXAS];
  int i, o, k;
  if (nAudio < 2) return;
  for (i = 0; i < nAudio; i++) {
    c[i].idioma = faixaAudio[i].idioma; c[i].codec = faixaAudio[i].codec; c[i].rotulo = faixaAudio[i].rotulo;
    c[i].canais = faixaAudio[i].canais;
    // O FFmpeg do player decodifica DTS/TrueHD: aqui nao ha o limite da LG e
    // da Samsung, entao DTS/TrueHD concorre igual (dts = 0): no idioma vale a
    // primeira faixa do arquivo, seja qual for o codec (dono, 15/10).
    c[i].dts = 0; c[i].pode = 1; c[i].numero = faixaAudio[i].numero;
  }
  k = audioesc_escolher(c, nAudio, &o);
  if (k < 0 || k == audioAtual) return;
  printf("[video] audio pela ordem (%s): %s (faixa %d de %d)\n", audioesc_origem_nome(o), faixaAudio[k].rotulo, k + 1, nAudio);
  video_escolher_audio(k);
}

// RELOGIO DA LEGENDA (video_relogio_amostra): a posicao de cada nativePos com a
// hora (CLOCK_MONOTONIC, s) em que chegou. A chamada JNI e sincrona com a
// leitura do currentPosition no Kotlin: a incerteza e de milissegundos.
static pthread_mutex_t travaRelogio = PTHREAD_MUTEX_INITIALIZER;
static struct { double pos, carimbo; unsigned seq; int valido; } amostra;
static unsigned amostraSeq;
static struct { int n; } leituras;   // nativePos/nativeRelogio desde o ultimo [ass] 10s
// Frame clock (quadrorel.h), under travaRelogio: when the last frame time was
// taken, and counts for the "[ass] subtitle clock" line every 10 s.
static struct { double ult; unsigned quadros, posicoes, longe, longeSeguidos; int avisou; unsigned sessao; } quadroRel;
static double monoAgora(void) {
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  return (double)ts.tv_sec + ts.tv_nsec / 1e9;
}
// After a seek: readings still from the old place are dropped (seekvelho.h).
// Under travaRetomada, like posMs.
static NvSeekVelho seekVelho;
static int seekVelhoDescartar(double pos) {
  int fim, d = nv_seekvelho_descartar(&seekVelho, pos, SDL_GetTicks(), &fim);
  if (fim && seekVelho.descartadas) {
    printf("[seek] landing hold: %u reading(s) from the old place (%.2f s) dropped after the seek to %.2f s, first new reading %.2f s\n",
           seekVelho.descartadas, seekVelho.de, seekVelho.para, pos);
    fflush(stdout);
  }
  return d;
}
static void amostraZerar(void) {
  pthread_mutex_lock(&travaRelogio); amostra.valido = 0; pthread_mutex_unlock(&travaRelogio);
}
static void amostraGuardar(int ms) {
  double agora = monoAgora();
  pthread_mutex_lock(&travaRelogio);
  leituras.n++;
  /* Frame times flowing: they are the clock; this reading only moves the bar. */
  if (!nv_quadro_fluindo(quadroRel.ult, agora)) {
    amostra.pos = ms / 1000.0; amostra.carimbo = agora; amostra.valido = 1;
    amostra.seq = ++amostraSeq ? amostraSeq : ++amostraSeq;
    quadroRel.posicoes++;
  }
  pthread_mutex_unlock(&travaRelogio);
}

// The donor's audio tracks as Media3 lists them once merged (nativeFaixa flag
// 0x100): kept out of the file's own list (faixaAudio, video_audio_arquivo).
// numero = Media3's index, stream_id = the container track id (0 unknown -> -1).
static VideoFaixa faixaDoa[MAX_FAIXAS];
static volatile int nDoaM3;
static volatile unsigned faixasGer;   // bumped by every track list from Kotlin

#ifdef NV_AND_DOADOR
// AUDIO FROM ANOTHER SOURCE (audioext.h, doador_tpk.h, doador_android.h): the
// playing source (the file, or TorBox's burned HLS) MERGED with the donor's
// audio in one Media3 source; `dv` holds the session as on Tizen.
static struct {
  int ativo;             // a donor session is open on this picture
  int menuFeito, avisos; // the menu from the renditions; the donor's failure already said
  unsigned menuGer;      // faixasGer the menu was built with (Media3's list changes: rebuilt)
  unsigned gerVista;     // audioext_offset_geracao applied
  Uint32 mudouEm;        // last offset change not applied yet (0 none)
  int chave[MAX_FAIXAS]; // menu entry -> rendition key (DOA_DOADOR(k) or the file's ordinal)
  DoaRendicao r[MAX_FAIXAS];   // the renditions behind the menu entries
  VideoFaixa menu[MAX_FAIXAS]; // the audio menu while it plays (video_audio)
  int nR, sel;
  int difFeita;          // audioext_diferenca said for this session
  int autoFeito;         // the sync started for this session (subtitle match, then audio)
  // THE SYNC (owner 17/11): the subtitle match first (doadorleg.c, quick),
  // then the audio match refines inside +-1 s over ~40 s (doa_dopasuj_fino).
  // No subtitle pair: the whole audio match (doa_dopasuj) as before.
  int legEstado;         // 0 not started, 1 running, 2 applied, 3 not possible
  Uint32 finoEm;         // when the refine starts (0 none pending)
  int finoFeito;
  // THE EDIT MAP (owner 18/11): each stretch where the releases differ with
  // its own offset, applied by the engine through the donor's mapping (no
  // seek, no reopen). mapaPode: the subtitle answer is in force (the map is
  // anchored to it); mapaFeito: the map came (or its absence).
  int mapaPode, mapaFeito, mapaN;
  Uint32 trechoProx;     // the next look for a stretch to refine
  int semSeek;           // the offset change pending is an audio refine's: no seek in place (owner 18/11)
  // The offset and speed the player's donor audio was last read with (a quiet
  // seek in place). A change under DOA_SEM_SEEK_MS at the same speed goes into
  // the next samples only (owner 18/11, log 14).
  int seekMs, seekPpm;
  int semAudioFeito;     // the 15 s no-donor-audio check fired
  Uint32 abriuEm;        // doa_abrir
  Uint32 prontoEm;       // the merge was asked of the player (hooks.abrir): the start checks count from here
  unsigned abrirSeq;     // doaAbrirSeq when this session opened (its merge is a later one)
  int jaTocou;           // the merged source played (the Tizen converter's jaTocou)
  int audioAntes;        // the file's track (faixaAudio index) before the donor: where a failed donor goes back to
  // TORBOX BURN-IN (owner 26/11/2026): the picture is TorBox's burned HLS
  // (tbqueima.c), the donor merged with it on TorBox's timeline. Its
  // lifecycle is the burned stream's; the audio match is off (the subtitle
  // match and the offset work), as on Tizen.
  int tb;
} dv;
// What Kotlin last got (worker threads call the hooks): re-sent when the
// player reopens (reconnection) while the donor is merged.
static pthread_mutex_t travaDoa = PTHREAD_MUTEX_INITIALIZER;
static struct {
  int temAbrir, trilha, temMapa, temEsc, escD, escA;
  char url[NV_MEDIA_URL_MAX], cab[2048];
  DoaAndMapa mapa;
} doaKt;
static volatile int doaFundido;        // Kotlin accepted the merge (doadorAbrir true) and it was not dropped
static volatile int doaAbrirFalhou;    // Kotlin refused the merge
static volatile unsigned doaAbrirSeq;  // bumped by every hooks.abrir
static volatile Uint32 doaFundidoEm;
// Subtitle and audio choice across a merge/unmerge: Media3 republishes the
// tracks (the list's signature changes) and the app's subtitle would drop.
static volatile int doaLegPend, doaLegVolta, doaVoltaAudio = -1;
// INTERNAL SEEKS IN PLACE (doadorMapa seekInPlace): Kotlin tags their events
// (EV_INTERNO); this window covers an untagged one. Never a user seek.
static volatile Uint32 seekInternoAte;
// doa_desloc called from here: the seek in place is this file's decision
// (Tizen's video_buscar after it), whatever the engine passes.
static pthread_t doaDeslocFio;
static volatile int doaDeslocAqui, doaDeslocSeek;
static inline int doaMenu(void) { return dv.ativo && dv.nR > 0 && doaFundido; }
static int doaFundidoSessao(void) { return dv.ativo && doaFundido && doaAbrirSeq != dv.abrirSeq; }
static void doaRegistrar(void);
static void doaReaplicar(int posMs);
static void doaNovaFonte(const char *porque);
static void doaInicioFonte(double pos);
static void doaTbAntes(int queimado);
static void doaTbDepois(void);
static int  doadorErroPlayer(void);
static void doaBombearTudo(void);
static void doadorEscolherMenu(int i);
#else
static inline int doaMenu(void) { return 0; }
#endif

// --- natives (Kotlin -> C) ----------------------------------------------------
// Fio principal do Kotlin, depois que o player conhece as faixas: uma chamada
// por faixa (tipo 0 = audio, 1 = legenda) e no fim nativeFaixasFim. O contador
// so sobe no fim, com a lista inteira escrita.
static VideoFaixa novasA[MAX_FAIXAS], novasL[MAX_FAIXAS];
static unsigned char novasDoa[MAX_FAIXAS];   // novasA[i] is the donor's (flag 0x100)
static int nNovasA, nNovasL;

// `flags` (#287): bit 0 = SELECTION_FLAG_FORCED, bit 1 = ROLE_FLAG_DESCRIBES_
// MUSIC_AND_SOUND (SDH); `nome` = Format.label (o Name da faixa do MKV).
// `mime`/`canais` (#293): codec e canais da faixa de audio.
// The donor (CONTRACT): bit 0x100 = a track of the donor's group; bits 16..30
// = the container track id (Media3 Format.id; 0 unknown), for every track.
#define FX_DOADOR 0x100
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeFaixa(JNIEnv *env, jclass cls, jint tipo, jint idx, jstring lingua,
                                                                       jint flags, jstring nome, jstring mime, jint canais, jint trilhaMkv) {
  VideoFaixa *f;
  char l[16], nm[48], mm[24], ai[40];
  int id = (int)(((unsigned)flags >> 16) & 0x7FFFu);
  (void)cls;
  deJString(env, lingua, l, sizeof l);
  deJString(env, nome, nm, sizeof nm);
  if (tipo == 0) { if (nNovasA >= MAX_FAIXAS) return; novasDoa[nNovasA] = (flags & FX_DOADOR) != 0; f = &novasA[nNovasA++]; }
  else           { if (nNovasL >= MAX_FAIXAS) return; f = &novasL[nNovasL++]; }
  memset(f, 0, sizeof *f);
  f->stream_index = f->stream_id = -1;
  f->numero = idx;
  f->stream_id = id > 0 ? id : -1;
  f->ordinalMkv = -1;   /* Android: ordinal fake nunca; o real vem da sonda do cabecalho (faixasmkv_aplicar). */
  if (strcmp(l, "und") && strcmp(l, "unknown") && strcmp(l, "zxx")) snprintf(f->idioma, sizeof f->idioma, "%s", l);
  if (f->idioma[0]) snprintf(f->rotulo, sizeof f->rotulo, "%s", i18n(ling_nome(f->idioma)));
  else snprintf(f->rotulo, sizeof f->rotulo, "%s %d", i18n(tipo ? "Legenda" : "Áudio"),
                tipo ? nNovasL : nNovasA);
  if (tipo) {
    const char *r;
    deJString(env, mime, mm, sizeof mm);
    if (trilhaMkv > 0) f->stream_id = trilhaMkv;
    /* Media3 entrega texto simples como cue; ASS e o caso que precisa do
     * documento original para posicao, simultaneidade e Signs & Songs. */
    if (!strcmp(mm, "text/x-ssa")) snprintf(f->codec, sizeof f->codec, "S_TEXT/ASS");
    // O nome de exibicao nao passa pelo buffer curto usado pela classificacao.
    // deJString preserva UTF-8 completo, inclusive emoji, ate o limite do campo.
    deJString(env, nome, f->nome, sizeof f->nome);
    f->tipoLeg = ling_tipo_legenda(nm, flags & 1, (flags & 2) != 0);
    f->letreiro = f->tipoLeg == LING_LEG_FORCADA || f->tipoLeg == LING_LEG_LETREIROS;
    r = ling_tipo_legenda_rotulo(f->tipoLeg);
    if (r) {
      size_t k = strlen(f->rotulo);
      snprintf(f->rotulo + k, sizeof f->rotulo - k, "  \xc2\xb7  %s", i18n(r));
    }
  } else {
    // #293: codec (mime do Format), canais e nome da faixa (Format.label);
    // a linha de baixo da folha de Audio vira "E-AC-3 5.1 Atmos · <nome>".
    deJString(env, nome, f->nome, sizeof f->nome);
    deJString(env, mime, mm, sizeof mm);
    snprintf(f->codec, sizeof f->codec, "%s", mm);
    f->canais = canais;
    { int temAi = audioinfo_texto(mm, canais, 0, ai, sizeof ai);
      char nomeLimpo[sizeof f->nome] = "";
      const char *pNome = ling_do_nome(f->nome);
      int util = f->nome[0] && !nv_titulo_e_arquivo(f->nome) &&
                 !(pNome && !strchr(f->nome, ' ')) &&
                 strcasecmp(f->nome, l) != 0 && strcasecmp(f->nome, f->rotulo) != 0 &&
                 (!temAi || strcasecmp(f->nome, ai) != 0);
      if (util) { nv_rotulo_limpar_nome(f->nome, nomeLimpo, sizeof nomeLimpo); util = nomeLimpo[0] != 0; }
      if (temAi || util) {
        char base[sizeof f->rotulo];
        snprintf(base, sizeof base, "%s", f->rotulo);
        if (temAi && util) snprintf(f->rotulo, sizeof f->rotulo, "%s  \xc2\xb7  %s \xc2\xb7 %s", base, ai, nomeLimpo);
        else if (temAi) snprintf(f->rotulo, sizeof f->rotulo, "%s  \xc2\xb7  %s", base, ai);
        else snprintf(f->rotulo, sizeof f->rotulo, "%s  \xc2\xb7  %s", base, nomeLimpo);
      } }
  }
}

// Publica só a identidade. A memória do perfil fica no fio SDL, fora do JNI.
#ifdef NV_ATRASO_MEM
static _Atomic uint64_t faixaAtraso;
uint64_t video_audio_atraso_faixa(void) { return faixaAtraso; }
static void publicarFaixaAtraso(void) {
  faixaAtraso = listaDoador ? 0 : atrasoIdFaixa(video_audio(audioAtual));
}
#else
static void publicarFaixaAtraso(void) {}
#endif

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeFaixasFim(JNIEnv *env, jclass cls, jint selAudio, jint selLeg) {
  // Lista de legendas VAZIA mandada com a de audio ja existente = releitura so
  // do audio (HLS que publica as faixas depois de tocar): a legenda que o app
  // ja escolheu fica.
  int releitura = (nAudio || nLeg) && !nNovasL && nLeg;
  int i, nA = 0, nD = 0, sel = -1;
  (void)env; (void)cls;
#if NV_QUALIDADE_ADAPTAVEL
  // Os menus seguem com as faixas do arquivo; a menor so tem uma.
  if (qa_ativa()) {
    printf("[qualidade] a versao menor tem %d audio (%s, %d canais) e %d legenda\n", nNovasA,
           nNovasA ? novasA[0].codec : "", nNovasA ? novasA[0].canais : 0, nNovasL);
    fflush(stdout);
    nNovasA = nNovasL = 0;
    return;
  }
#endif
  // Only the audio list changed hands (-2 another file's tracks, -3 this
  // file's again): nothing to choose, the subtitles stay.
  if (selLeg == -2 || selLeg == -3) {
    if (selLeg == -2 && !listaDoador) audioProprio = audioAtual;
    memcpy(faixaAudio, novasA, sizeof novasA);
    nAudio = nNovasA; nNovasA = nNovasL = 0;
    listaDoador = selLeg == -2;
    audioAtual = selAudio >= 0 ? selAudio : 0;
    publicarFaixaAtraso();
    return;
  }
  listaDoador = 0;
  // The file's tracks (so as preenchidas) apart from the donor's: the menus
  // and the language page list the file's own; the donor's go through the
  // donor menu (montarListaDoador).
  for (i = 0; i < nNovasA; i++) {
    if (novasDoa[i]) { faixaDoa[nD++] = novasA[i]; continue; }
    if (novasA[i].numero == selAudio) sel = nA;
    faixaAudio[nA++] = novasA[i];
  }
  nDoaM3 = nD;
  nNovasA = nA;
  audioAtual = sel >= 0 ? sel : 0;
  if (!releitura) {
#ifdef NV_ASS_LIBASS
    pthread_mutex_lock(&travaFaixasMkv);
#endif
    memcpy(faixaLeg, novasL, (size_t)nNovasL * sizeof *novasL);
    legAtual = -1;   // o Kotlin sobe com legenda desligada; quem liga e o app (faixas.c)
    nLeg = nNovasL;
#ifdef NV_ASS_LIBASS
    faixasNovas = 1;   // video_bombear reaplica o cabecalho do MKV, se ja lido
    pthread_mutex_unlock(&travaFaixasMkv);
#endif
  }
  nAudio = nNovasA;
  publicarFaixaAtraso();
  nNovasA = nNovasL = 0;
  faixasGer++;
  if (nD) printf("[video] faixas: %d audio, %d legenda; %d audio do doador\n", nAudio, nLeg, nD);
  else printf("[video] faixas: %d audio, %d legenda\n", nAudio, nLeg);
  fflush(stdout);
  // TorBox's burned stream: the menus keep the file's tracks (tbqueima.h).
  if (tbq_ativo()) { reconFaixasPend = 0; return; }
#ifdef NV_AND_DOADOR
  // The donor merged or dropped: the subtitle picked stays; a donor that
  // gave up goes back to the file's track that played before it.
  if (doaLegPend && !releitura) {
    int l = doaLegVolta;
    doaLegPend = 0;
    if (l >= 0 && l < nLeg) video_escolher_legenda(l);
  }
  // While merged the audio is the donor controller's (doadorEscolher): no
  // preferred-order pick, no reconnection restore of a file track over it.
  if (doaFundido || doaVoltaAudio >= 0) {
    int a = doaFundido ? -1 : doaVoltaAudio;
    if (reconFaixasPend && !releitura && reconLeg >= -1 && reconLeg < nLeg) video_escolher_legenda(reconLeg);
    reconFaixasPend = 0;
    if (a >= 0) { doaVoltaAudio = -1; if (a < nAudio) video_escolher_audio(a); }
    return;
  }
#endif
  // Recarregar de reconexao: devolve as faixas que a pessoa tinha.
  if (reconFaixasPend) {
    if (!releitura && reconLeg >= -1 && reconLeg < nLeg) video_escolher_legenda(reconLeg);
    if (nAudio > 0) {
      reconFaixasPend = 0;
      if (reconAudio >= 0 && reconAudio < nAudio) video_escolher_audio(reconAudio);
    }
    printf("[video] reconexao: faixas devolvidas (audio %d, legenda %d)\n", reconAudio, reconLeg);
    fflush(stdout);
    return;
  }
#ifdef NV_MINI_FFMPEG
  // The donor is merged: its track choice (doadorEscolher) stands; the usual
  // pick by language would take the file's track back.
  if (dv.ativo && doaFundido) return;
#endif
  escolherAudioPreferido();
}

// Texto da legenda embutida em vigor, valido por `durMs` (estimada no Kotlin:
// o Media3 nao diz quando o cue acaba, so quando o proximo grupo chega).
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeLegenda(JNIEnv *env, jclass cls, jstring texto, jint dur) {
  char buf[sizeof legTexto];
  (void)cls;
  if (!travaLeg) return;
  deJString(env, texto, buf, sizeof buf);
  SDL_LockMutex(travaLeg);
  memcpy(legTexto, buf, sizeof legTexto);
  legAte = SDL_GetTicks() + (Uint32)(dur > 0 ? dur : 3000);
  SDL_UnlockMutex(travaLeg);
}

static int audioAtrasoExperimento(void);
static int audioAtrasoTunneling(void);

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativePos(JNIEnv *env, jclass cls,
    jlong ms, jlong fimMs, jboolean live, jint memoria, jint geracao) {
  (void)env; (void)cls;
  pthread_mutex_lock(&travaRetomada);
  if (ativo && (unsigned)geracao == sessao) {
    /* Media3 TIME_UNSET is not a playback position. */
    int conhecida = ms > (jlong)(INT64_MIN + 1);
    sessaoAoVivo = live != JNI_FALSE;
    if (conhecida && !live && ms >= 0 && seekVelhoDescartar(ms / 1000.0)) {
      pthread_mutex_unlock(&travaRetomada);
      return;   // a tick queued before the seek ran: the old place
    }
#if NV_QUALIDADE_ADAPTAVEL
    if (conhecida && !live) ms += qa_correcao_ms();
#endif
    posMs = posNativoMs = !conhecida || ms < 0 ? 0 : ms > INT_MAX ? INT_MAX : (int)ms;
    pthread_mutex_lock(&travaAmostra);
    posAmostraMs = posMs; posAmostraEm = nv_ticks64();
    pthread_mutex_unlock(&travaAmostra);
    if (conhecida && !live) amostraGuardar(posNativoMs);   // the subtitle clock
    liveProgressoValido = live && conhecida;
    livePosMs = conhecida ? ms : 0;
    liveBufferValido = liveProgressoValido && fimMs > (jlong)(INT64_MIN + 1) && fimMs >= ms;
    liveBufferFimMs = liveBufferValido ? fimMs : 0;
    /* Sample allocator only: excludes decoder, textures and retained free blocks. */
    sampleBytes = memoria >= 0 ? memoria : -1;
    if (sampleBytes > samplePeakBytes) samplePeakBytes = sampleBytes;
  }
  pthread_mutex_unlock(&travaRetomada);
}

// Relogio rapido da legenda (40 ms, so com o libass desenhando; ligado por
// escolher(3, 1) em video_bombear): so a posicao, sem o resto do tique.
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeRelogio(JNIEnv *env, jclass cls,
    jlong ms, jint geracao) {
  (void)env; (void)cls;
  pthread_mutex_lock(&travaRetomada);
  if (ativo && !liveProgressoValido && (unsigned)geracao == sessao && ms >= 0 && ms <= INT_MAX &&
      !seekVelhoDescartar(ms / 1000.0)) {
    posMs = posNativoMs = (int)ms;
    amostraGuardar(posNativoMs);
  }
  pthread_mutex_unlock(&travaRetomada);
}

// Frame clock (quadrorel.h): Media3's VideoFrameMetadataListener, playback
// thread, one call per video frame while libass draws. The frame's time in the
// video and the moment it goes on screen (System.nanoTime = CLOCK_MONOTONIC,
// usually a frame or two in the future) are one stamped sample for the
// subtitle clock (relogio_amostra_carimbo takes future stamps as they are).
// Only the clock: the bar and the rest keep the position readings.
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeQuadro(JNIEnv *env, jclass cls,
    jlong ptsUs, jlong releaseNs, jint geracao) {
  double pts = ptsUs / 1e6;
  int ok;
  (void)env; (void)cls;
  if (!assperf_get(AP_QUADRO)) return;   // Style > Frame sync off: position readings only
  pthread_mutex_lock(&travaRetomada);
  ok = ativo && !liveProgressoValido && (unsigned)geracao == sessao && releaseNs > 0;
  if (ok) {
    int perto = nv_quadro_aceita(pts, posMs / 1000.0);
    pthread_mutex_lock(&travaRelogio);
    if (quadroRel.sessao != sessao) {
      quadroRel.sessao = sessao; quadroRel.avisou = 0; quadroRel.longeSeguidos = 0; quadroRel.ult = 0;
    }
    if (!perto) {
      quadroRel.longe++;
      /* ~2 s of frames in a row far from the position (not just the first
       * frames of a resume, before the first position reading): say it once. */
      if (++quadroRel.longeSeguidos == 48 && !quadroRel.avisou) {
        quadroRel.avisou = 1;
        printf("[ass] frame clock: frame times (%.2f s) are far from the position (%.2f s); subtitles follow the position readings\n",
               pts, posMs / 1000.0);
        fflush(stdout);
      }
    } else quadroRel.longeSeguidos = 0;
    pthread_mutex_unlock(&travaRelogio);
    ok = perto;
  }
  if (ok && seekVelhoDescartar(pts)) ok = 0;   // a frame still from before the seek
  if (ok) {
    double agora = monoAgora();
    pthread_mutex_lock(&travaRelogio);
    amostra.pos = pts; amostra.carimbo = releaseNs / 1e9; amostra.valido = 1;
    amostra.seq = ++amostraSeq ? amostraSeq : ++amostraSeq;
    quadroRel.ult = agora;
    quadroRel.quadros++;
    pthread_mutex_unlock(&travaRelogio);
  }
  pthread_mutex_unlock(&travaRetomada);
}

// ESTATISTICAS AO VIVO (video.h, VideoStats): o Kotlin manda 1x/s, do fio
// principal, o que ele CONTA — bytes do socket (ParaleloDataSource), buffer
// (bufferedPosition), conexoes abertas, 1o byte, host final e quadros
// (AnalyticsListener). A trava e curta: o app copia no quadro dele.
static pthread_mutex_t travaStats = PTHREAD_MUTEX_INITIALIZER;
static VideoStats statsAndroid;
static VideoInfo infoAndroid;
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeInfo(JNIEnv *env, jclass cls,
    jstring codec, jstring container, jfloat fps, jint kbps) {
  VideoInfo info = {0}; (void)cls;
  deJString(env, codec, info.codec, sizeof info.codec);
  deJString(env, container, info.container, sizeof info.container);
  info.fps = fps > 0 ? fps : 0; info.kbps = kbps > 0 ? kbps : 0;
  pthread_mutex_lock(&travaStats); infoAndroid = info; pthread_mutex_unlock(&travaStats);
}
void video_informacoes(VideoInfo *s) {
  int a = video_ativo();
  pthread_mutex_lock(&travaStats);
  *s = a ? infoAndroid : (VideoInfo){0};
  pthread_mutex_unlock(&travaStats);
}
static RedeFit redeFit;
#if NV_QUALIDADE_ADAPTAVEL
static int qaVazaoKbps = -1;   // do ultimo segundo, com travaStats
#endif
static int statsValido, redeMinMs = -1, redeMaxMs = -1, redeMaxMb = -1;
static double redeMbps = -1;
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeStats(JNIEnv *env, jclass cls,
    jlong bytes, jint bufferMs, jint alvoMs, jint conexoes, jint poolConexoes, jint primeiroByteMs,
    jlong perdidos, jlong quadros, jstring host, jint minMs, jint alvoMb, jint carregando) {
  char h[96];
  double mbps = -1;
  int sinal;
  int memoria, pico;
  (void)cls;
  pthread_mutex_lock(&travaRetomada);
  memoria = sampleBytes; pico = samplePeakBytes;
  pthread_mutex_unlock(&travaRetomada);
  deJString(env, host, h, sizeof h);
  pthread_mutex_lock(&travaStats);
  video_stats_vazio(&statsAndroid);
  statsAndroid.bytes = bytes >= 0 ? (long long)bytes : -1;
  statsAndroid.bufferSeg = bufferMs >= 0 ? bufferMs / 1000.0 : -1.0;
  statsAndroid.bufferAlvoSeg = alvoMs > 0 ? alvoMs / 1000.0 : 0.0;
  statsAndroid.conexoes = conexoes;
  statsAndroid.poolConexoes = poolConexoes;
  statsAndroid.primeiroByteMs = primeiroByteMs;
  statsAndroid.quadrosPerdidos = perdidos;
  statsAndroid.quadros = quadros;
  snprintf(statsAndroid.host, sizeof statsAndroid.host, "%s", h);
  statsValido = 1;
#if NV_QUALIDADE_ADAPTAVEL
  { static long long antes; static Uint32 em;
    Uint32 agora = SDL_GetTicks(), dt = agora - em;
    qaVazaoKbps = carregando && bytes >= antes && antes >= 0 && dt >= 500 && dt < 3000
      ? (int)((bytes - antes) * 8 / dt) : -1;
    antes = bytes; em = agora; }
#endif
  sinal = redeFit.sinal;
  redeMinMs = minMs; redeMaxMs = alvoMs; redeMaxMb = alvoMb;
  redeFit.semImagem = !tocandoDesde;   // windows before playback started are not judged
  if (redefit_segundo(&redeFit, bytes, carregando, redeKbps, (int)bufferMs, &mbps)) {
    redeMbps = mbps;
    /* English, numbers only: never URL, host or token. */
    // frames/dropped (21/12/2026): o engasgo dos links 1080p da Arena no Globe
    // precisa de numero, nao de impressao — totais da sessao, -1 sem video.
    printf("[rede] mbps=%.1f loading_s=%d/%d buffer_ms=%d declared_kbps=%d min_ms=%d max_ms=%d max_mb=%d sample_allocated_bytes=%d sample_peak_bytes=%d rebuffers=%d short=%d frames=%lld dropped=%lld\n",
           mbps, redeFit.cargaUlt, REDEFIT_JANELA_S, (int)bufferMs, redeKbps, (int)minMs, (int)alvoMs,
           (int)alvoMb, memoria, pico, redeFit.rebufs, redeFit.baixas, (long long)quadros, (long long)perdidos);
  }
  if (redeFit.sinal && !sinal)
    printf("[stream_fit] playback flagged reason=throughput mbps=%.1f declared_kbps=%d\n", mbps, redeKbps);
  pthread_mutex_unlock(&travaStats);
  fflush(stdout);
}
// 1 = this open's source cannot keep up (app.c tentarProximaFonteVOD).
int video_rede_lenta(void) {
  int s;
  pthread_mutex_lock(&travaStats); s = redeFit.sinal; pthread_mutex_unlock(&travaStats);
  return s;
}
void video_estatisticas(VideoStats *s) {
  int a = video_ativo();
  pthread_mutex_lock(&travaStats);
  if (statsValido && a) *s = statsAndroid;
  else video_stats_vazio(s);
  pthread_mutex_unlock(&travaStats);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeRetomada(JNIEnv *env, jclass cls, jint geracao, jint aceita) {
  (void)env; (void)cls;
  pthread_mutex_lock(&travaRetomada);
  if ((unsigned)geracao == sessao) retomadaInicialEstado = aceita ? 1 : -1;
  pthread_mutex_unlock(&travaRetomada);
}
// O piso de 2:00 (player.h) para o Kotlin: a preparacao so aplica o percentual acima dele.
JNIEXPORT jint JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeRetomarMinMs(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  return (jint)(PLAYER_RETOMAR_MIN_SEG * 1000.0);
}
int video_retomada_inicial_estado(void) {
  int estado;
  pthread_mutex_lock(&travaRetomada);
  estado = retomadaInicialEstado;
  pthread_mutex_unlock(&travaRetomada);
  return estado;
}
static unsigned novaRetomada(int estado, int novoAtivo, int *estavaAtivo) {
  unsigned geracao;
  pthread_mutex_lock(&travaRetomada);
  if (estavaAtivo) *estavaAtivo = ativo;
  ativo = novoAtivo ? 1 : 0;
  if (++sessao == 0) sessao++;
  geracao = sessao; retomadaInicialEstado = estado; liveRecuperandoAte = 0; liveSegmentoMs = 0;
  liveRequestDesde = 0; liveRequestIniciado = 0;
  posMs = posNativoMs = 0;
  seekVelho.ativo = 0;
  livePosMs = liveBufferFimMs = 0; liveProgressoValido = liveBufferValido = 0; sessaoAoVivo = 0;
  sampleBytes = samplePeakBytes = -1;
  pthread_mutex_lock(&travaErro);
  reconErroPend = 0; reconErroCod = 0; reconErroVideo = reconErroAudio = 0;
  reconErroGeracao = 0; reconErroIdentificado = 0; erroTxt[0] = 0;
  memset(&consErro, 0, sizeof consErro);
  pthread_mutex_unlock(&travaErro);
  pthread_mutex_unlock(&travaRetomada);
  return geracao;
}
// StreamFit (F03): the session the Kotlin player received with its open; the
// passive telemetry gate (streamfitpassiva.c) only accepts this generation.
unsigned video_android_sessao(void) {
  unsigned g;
  pthread_mutex_lock(&travaRetomada);
  g = sessao;
  pthread_mutex_unlock(&travaRetomada);
  return g;
}
static void estadoRetomada(int estado) {
  pthread_mutex_lock(&travaRetomada);
  retomadaInicialEstado = estado;
  pthread_mutex_unlock(&travaRetomada);
}

// Capacidade da TELA (Display.getHdrCapabilities), lida no onCreate: so o
// formato preferido entre resolucoes iguais depende dela (streams.c).
// -1 = o aparelho nao informou (lista vazia): desconhecido nao penaliza.
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeTela(JNIEnv *env, jclass cls, jint hdr, jint dv) {
  (void)env; (void)cls;
  stream_definir_tela(hdr, dv);
  printf("[video] android tela hdr=%d dv=%d\n", (int)hdr, (int)dv);
  fflush(stdout);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioCap(JNIEnv *env, jclass cls,
    jint truehd, jint dts, jint dtshd, jint eac3, jint ac3) {
  (void)env; (void)cls;
  stream_definir_audio_capacidades(truehd,dts,dtshd,eac3,ac3);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeDecoder4k(JNIEnv *env, jclass cls,
                                                                                  jint hevc, jint avc, jint vp9, jint av1) {
  (void)env; (void)cls;
  stream_definir_decoder4k(hevc, avc, vp9, av1);
  printf("[tv] decoder 4K: hevc=%d avc=%d vp9=%d av1=%d\n", (int)hevc, (int)avc, (int)vp9, (int)av1);
  fflush(stdout);
}

static atomic_int erroHttp;
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeErroTexto(JNIEnv *env, jclass cls, jstring texto) {
  char t[512];
  (void)cls;
  deJString(env, texto, t, sizeof t);
  { const char *h = strstr(t, " http="); atomic_store(&erroHttp, h ? atoi(h + 6) : 0); }   // for the nativeErro that follows
  printf("[video] android erro: %s\n", t);
  fflush(stdout);
}

// #345: keep audio diagnostics in the uploaded app log, not only logcat.
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioLog(JNIEnv *env, jclass cls, jstring texto) {
  char t[512];
  (void)cls;
  deJString(env, texto, t, sizeof t);
  printf("[video] android audio: %s\n", t);
  fflush(stdout);
}

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeHdr(JNIEnv *env, jclass cls, jstring hdr, jint dv, jint atmos) {
  char h[24];
  (void)cls;
  deJString(env, hdr, h, sizeof h);
  // So literais: video_hdr() devolve o ponteiro cru ao fio do app.
  hdrAtual = !strcmp(h, "HDR10+") ? "HDR10+" : !strcmp(h, "HDR10") ? "HDR10" :
             !strcmp(h, "HLG") ? "HLG" : !strcmp(h, "DolbyVision") ? "DolbyVision" : "none";
  dvAtual = dv != 0;
  atmosAtual = atmos != 0;
  printf("[video] android hdr=%s dv=%d atmos=%d\n", (const char *)hdrAtual, dvAtual, atmosAtual);
  fflush(stdout);
}

// F07: what the Kotlin player did with the seek cache in this open. Kotlin
// main thread; cacheboost locks. (The audio output state for the boost comes
// from F06's nativeAudioEstado, below: one detection for both features.)
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeCache(JNIEnv *env, jclass cls, jint estado, jint pedidoMb, jint limiteMb, jint usadoMb) {
  static int ultimo = -1;
  (void)env; (void)cls;
  cacheboost_cache_relato(estado, pedidoMb, limiteMb, usadoMb);
  if (estado != ultimo) {
    ultimo = estado;
    printf("[video] android cache: estado %d, pedido %d MB, limite %d MB\n", (int)estado, (int)pedidoMb, (int)limiteMb);
    fflush(stdout);
  }
}

JNIEXPORT jboolean JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeStereoDownmix(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  return ajustes_android_estereo();
}

// Ajustes > Saida de audio (NvPlayer.kt resolve o Automatico): 0 Automatico,
// 1 Original, 2 LPCM 24 bits, 3 LPCM 16 bits, 4 Dolby Digital 5.1,
// 5 Dolby Digital+ 5.1, 6 Dolby Digital 2.0, 7 Estereo.
JNIEXPORT jint JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeSaidaAudio(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  return ajustes_android_saida_audio();
}

// Sharper anime: player.c says it for each opening; 0 again when the video stops.
static atomic_int animeNivel, animePesou;
void video_anime_definir(int nivel) { atomic_store(&animeNivel, nivel); }
int  video_anime_pesou(void) { return atomic_exchange(&animePesou, 0); }
JNIEXPORT jint JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAnime(JNIEnv *env, jclass cls) { (void)env; (void)cls; return atomic_load(&animeNivel); }
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAnimePesou(JNIEnv *env, jclass cls, jint n) { (void)env; (void)cls; atomic_store(&animePesou, (int)n); }
JNIEXPORT jboolean JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeTunneling(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  return ajustes_tunneling();
}

// Match frame rate: 0 Always (window display mode), 1 Only if seamless, 2 Off.
// Never for a trailer (owner 27/11/2026): the display switch (a black screen of 1-2 s on many TVs) is for a movie or
// an episode. A trailer is open and this player session has not opened a video of its own (player_tem_video).
JNIEXPORT jint JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeFrameRateMatch(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  if (trailer_aberto() && !player_tem_video()) return 2;
  return ajustes_quadros_taxa();
}

JNIEXPORT jboolean JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeHdr10pStrip(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  return ajustes_hdr10p_strip();
}

JNIEXPORT jboolean JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeBarrasPretas(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  return barraspretas_ativo();
}

// #641: 1 = match the panel refresh rate to the video frame rate.
// Never for a trailer (2.0.9, owner 27/11/2026): the display switch (a black screen of 1-2 s on many TVs) is for a
// movie or an episode. A trailer is open and this player session has not opened a video of its own (player_tem_video).
JNIEXPORT jint JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAfr(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  if (trailer_aberto() && !player_tem_video()) return 0;
  // "Igualar taxa de quadros" em Sempre ja troca o modo da tela (nativeFrameRateMatch): um so manda.
  if (ajustes_quadros_taxa() == 0) return 0;
  return ajustes_afr();
}

// CNC Verse (05/12): the add-on's ClearKey pairs for this source URL
// (behaviorHints.clearKeys, filed by the stream parser), "kid:key,..." hex, or
// "". ChaveClara.kt asks when Media3 builds the item. SECRET: never logged.
JNIEXPORT jstring JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeChavesClaras(JNIEnv *env, jclass cls, jstring url) {
  char txt[CLEARKEY_MAX * 66 + 1] = "";
  const char *u = url ? (*env)->GetStringUTFChars(env, url, NULL) : NULL;
  (void)cls;
  if (u) {
    ClearKeys ck;
    if (clearkey_do_registro(u, &ck)) clearkey_texto(&ck, txt, sizeof txt);
    (*env)->ReleaseStringUTFChars(env, url, u);
  }
  return (*env)->NewStringUTF(env, txt);
}

JNIEXPORT jint JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeLimitedStatus(JNIEnv *env, jclass cls) {
  XtreamConta c;
  (void)env; (void)cls;
  if (!xtream_conexoes_limitadas()) return 0;
  xtream_conta_ler(&c);
  return c.http == 403 || c.http == 458 || c.http == 509 ? c.http :
      c.valido && c.maxConexoes > 0 && c.conexoes >= c.maxConexoes ? 458 : 0;
}

enum { EV_PRONTO = 1, EV_TOCANDO = 2, EV_PAUSADO = 3, EV_FIM = 4, EV_ERRO = 5,
       EV_TAMANHO = 6, EV_BUFFER = 7, EV_PRIMEIRO_QUADRO = 8, EV_AUDIO_SEM_DECODER = 9,
       EV_SUPERFICIE_ESTAVEL = 10, EV_LIVE_RECOVERY = 11, EV_LIVE_SEGMENT = 12,
       EV_SEEK_DESISTIU = 13, EV_FAIXA_VIDEO = 14 };

JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeErro(JNIEnv *env, jclass cls, jint geracao, jint cod, jint tipo) {
  char t[64];
  int http = atomic_exchange(&erroHttp, 0);
  (void)env; (void)cls;
  if (geracao <= 0) return;
  if (http >= 400 && http <= 599) snprintf(t, sizeof t, "%d player error:%d http %d", (int)cod, (int)tipo, http);
  else snprintf(t, sizeof t, "%d player error:%d", (int)cod, (int)tipo);
  if (!erroPublicarSeAtual((unsigned)geracao, (int)cod, erroTipo(tipo), t)) {
    printf("[video] android: erro obsoleto descartado gen=%d cod=%d (%d)\n",
           (int)geracao, (int)cod, (int)tipo);
    fflush(stdout);
    return;
  }
  farolprod_erro(FP_ANDROID, t, (int)cod, (int)tipo);
  printf("[video] android: erro do player %d (%d) gen=%d\n", (int)cod, (int)tipo, (int)geracao);
  fflush(stdout);
}

// EV_INTERNO (the donor, CONTRACT section 2): the event comes from a quiet seek
// in place Kotlin made for the donor's mapping (doadorMapa seekInPlace), not
// from the viewer: no rebuffer counted, no seek strip, landing or progress
// save (none of those starts here: they follow video_buscar).
#define EV_INTERNO 0x100
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeEvento(JNIEnv *env, jclass cls, jint tipo, jint a, jint b) {
  int interno = (tipo & EV_INTERNO) != 0;
  (void)env; (void)cls;
  tipo &= ~EV_INTERNO;
#ifdef NV_AND_DOADOR
  { Uint32 ate = seekInternoAte;
    if (!interno && ate && (Sint32)(ate - SDL_GetTicks()) > 0 && tipo == EV_BUFFER) interno = 1; }
#endif
  if (interno && tipo == EV_BUFFER) acaoMs = SDL_GetTicks();   // the quiet seek's own buffering: not a network stall
  switch (tipo) {
    case EV_PRONTO:  if (!prontoLoad) marco("video: pronto (android)");
#if NV_QUALIDADE_ADAPTAVEL
      if (!qa_ativa() || durMs <= 0)
#endif
      durMs = a;
      prontoLoad = 1; break;
    case EV_TOCANDO:
      if (!tocandoVisto) {
        tocandoDesde = SDL_GetTicks();
        tocandoVisto = 1;
      }
      tocando = 1; bufferando = 0; pausaVista = 0;
      break;
    case EV_PAUSADO: tocando = 0; if (pausaPedida) pausaVista = 1; break;
    case EV_FIM:     terminou = 1; tocando = 0; break;
    // Sem `falhou` aqui: o video_bombear decide entre reconectar e desistir.
    case EV_ERRO:    { char t[64];
                     snprintf(t, sizeof t, "%d player error:%d", a, b);
                     if (erroPublicarLegado(a, erroTipo(b), t)) {
                       farolprod_erro(FP_ANDROID, t, a, b);
                       printf("[video] android: erro do player %d (%d)\n", a, b);
                     } } break;
    case EV_TAMANHO: largura = a; altura = b; break;
    case EV_BUFFER:
      if (a < 100) {
        pthread_mutex_lock(&travaStats);
        int antes = redeFit.sinal;
        if (!bufferando && prontoLoad && tocandoVisto && SDL_GetTicks() - acaoMs > 3000u)
          redefit_rebuffer(&redeFit, SDL_GetTicks());
        printf("[rede] buffering mbps=%.1f loading_s=%d/%d buffer_ms=%d declared_kbps=%d min_ms=%d max_ms=%d max_mb=%d rebuffers=%d\n",
               redeMbps, redeFit.cargaUlt, REDEFIT_JANELA_S,
               statsValido ? (int)(statsAndroid.bufferSeg * 1000.0) : -1,
               redeKbps, redeMinMs, redeMaxMs, redeMaxMb, redeFit.rebufs);
        if (redeFit.sinal && !antes)
          printf("[stream_fit] playback flagged reason=rebuffer rebuffers=%d declared_kbps=%d\n",
                 redeFit.rebufs, redeKbps);
        pthread_mutex_unlock(&travaStats);
        fflush(stdout);
      }
      if (a < 100 && !bufferando) {
        bufferando = 1; bufferDesde = SDL_GetTicks();
      }
      else if (a >= 100) bufferando = 0;
      break;
    case EV_PRIMEIRO_QUADRO: marco("video: primeiro quadro (android)"); primeiroQuadro = 1; break;
    case EV_SUPERFICIE_ESTAVEL: superficieEstavel = 1; break;
    case EV_AUDIO_SEM_DECODER: semDecoderAudio = a ? 2 : 1;   // 2 = trancado (DRM sem chave)
                     farolprod_erro(FP_ANDROID, "audio no decoder", 0, 0); break;
    case EV_FAIXA_VIDEO: faixaVideo = a ? (b == 2 ? 3 : b ? 2 : 1) : 0; break;
    case EV_LIVE_SEGMENT:
      pthread_mutex_lock(&travaRetomada);
      if (ativo && (unsigned)b == sessao) liveSegmentoMs = a > 60000 ? 60000u : a > 0 ? (unsigned)a : 0u;
      pthread_mutex_unlock(&travaRetomada);
      break;
    case EV_LIVE_RECOVERY:
      pthread_mutex_lock(&travaRetomada);
      if (ativo && (unsigned)b == sessao) {
        unsigned prazo = a > 60000 ? 60000 : a > 0 ? (unsigned)a : 0;
        liveRecuperandoAte = prazo ? SDL_GetTicks() + prazo : 0;
        if (prazo && !liveRecuperandoAte) liveRecuperandoAte = 1;
      }
      pthread_mutex_unlock(&travaRetomada);
      break;
    case EV_SEEK_DESISTIU:
      pthread_mutex_lock(&travaRetomada);
      if (ativo && (unsigned)a == sessao) seekDesistiu = 1;
      pthread_mutex_unlock(&travaRetomada);
      break;
    default: break;
  }
  if (tipo != EV_BUFFER) { printf("[video] android evento %d (%d, %d)%s\n", tipo, a, b, interno ? " (quiet seek in place)" : ""); fflush(stdout); }
}

// --- video.h (C -> Kotlin) -----------------------------------------------------
int  video_iniciar(void) {
  JNIEnv *env;
  if (!travaLeg) travaLeg = SDL_CreateMutex();
  // PGS (owner 25/11/2026): Media3 hands bitmap cues that nativeLegenda never
  // reads; the app decodes and draws them (imgsub), as on the .tpk and LG.
  mkvass_aceitar_imagem(1);
#ifdef NV_AND_DOADOR
  doaRegistrar();   // the donor engine's hooks and the hold-OK track probe
#endif
  env = (JNIEnv *)SDL_AndroidGetJNIEnv();
  if (!env || !garantirPonte(env)) return 0;
  doadorIniciarPonte();
  return 1;
}
int  video_iniciar_auto(void) { return video_iniciar(); }
int  video_registro_negado(void) { return 0; }

// Abre urlAtual no Kotlin. Serve a fonte nova e ao recarregar da reconexao.
#if NV_QUALIDADE_ADAPTAVEL
static const QaHost qaHost;
static int qaPlayerMs = -1;      // o ponto exato que foi aquecido
static double qaReabrindo = -1;  // o alvo, enquanto o player reabre
#endif
static int abrirSessao(int inicioMs, int fracao) {
  unsigned preparado = preparoAdotar;
#if NV_QUALIDADE_ADAPTAVEL
  const char *menor;
  int faixasA = nAudio, faixasL = nLeg, faixaA = audioAtual, faixaL = legAtual, durArquivo = durMs;
  if (qaPlayerMs >= 0) inicioMs = qaPlayerMs;
  else if (qa_ativa()) { qa_reconectar(inicioMs / 1000.0); inicioMs = NV_PLAYER_MS(inicioMs); }
  qaPlayerMs = -1;
  menor = qa_url_player();
#endif
  preparoAdotar = 0;
  JNIEnv *env;
  superficieEstavel = 0; prontoLoad = primeiroQuadro = falhou = terminou = tocando = seekDesistiu = 0;
  velEnviada = 100;
  qualEnviada = 0;
  // Canal do guia e link da Legacy Arena: o teto e a Resolucao principal desta
  // TV (a linha de qualidade do player grava nela). Qualquer outra abertura: 0.
  qualMaxPedida = player_resolucao_da_tv() ? nv_res_opcao_altura(ajustes_livetv_resolucao()) : 0;
  largura = altura = durMs = 0; bufferando = 1; bufferDesde = SDL_GetTicks();
  pthread_mutex_lock(&travaAmostra);
  posAmostraMs = 0; posAmostraEm = nv_ticks64();
  pthread_mutex_unlock(&travaAmostra);
  tocandoVisto = 0; semDecoderAudio = 0; faixaVideo = 0;
  pausaVista = 0;
  pausaPedida = juntos_precarregando();
  hdrAtual = "none"; dvAtual = atmosAtual = 0;
  pthread_mutex_lock(&travaStats); statsValido = 0;
  memset(&infoAndroid, 0, sizeof infoAndroid);
  redeMbps = -1; redeMinMs = redeMaxMs = redeMaxMb = -1;
  memset(&redeFit, 0, sizeof redeFit); redeKbps = playerSessao ? fonteKbpsSessao : 0;
#if NV_QUALIDADE_ADAPTAVEL
  if (menor) redeKbps = qa_kbps();
  qaVazaoKbps = -1;
#endif
  pthread_mutex_unlock(&travaStats);
  nAudio = nLeg = 0; audioAtual = 0; legAtual = -1; legAte = 0;
#if NV_QUALIDADE_ADAPTAVEL
  if (menor) { nAudio = faixasA; nLeg = faixasL; audioAtual = faixaA; legAtual = faixaL; durMs = durArquivo; }
#endif
  nNovasA = nNovasL = 0; listaDoador = 0;
  publicarFaixaAtraso();
  prevista = 0;
  temEnv = 0;   // a SurfaceView nova ainda nao recebeu janela nenhuma
  if (!travaLeg) travaLeg = SDL_CreateMutex();
  unsigned geracao = novaRetomada(-1, 1, NULL);
  // O valor em MiB pode ter caído para zero por falta de RAM mesmo com
  // tamanho manual. A taxa pedida só chega ao Media3 depois de READY.
  int automatica = playerSessao && !preparado && !inicioMs && !fracao && !recon.tentativa &&
      recarregarPausa < 0 && ajustes_buffer_preset() == 0 &&
      video_velocidade_atual() == 100 && video_taxa_efetiva() == 100;
  atomic_store_explicit(&partidaGeracao, automatica ? geracao : 0u, memory_order_release);
  env = ambiente();
  if (!env) { falhou = 1; printf("[video] android: NvPlayer indisponivel\n"); fflush(stdout); return 0; }
  // F07: the cache limit is sticky in Kotlin (read at each open), so it only
  // crosses JNI when it changes. Posted before the open on the same main
  // thread queue, it is in place when the open runs.
  // #338: buffer MiB (0 = Auto), sticky in Kotlin like the cache limit.
  if(mNormalizar)(*env)->CallStaticVoidMethod(env,gCls,mNormalizar,(jint)ajustes_audio_normalizar());
  if (mBuffer && bufferPreset != bufferEnviado) {
    (*env)->CallStaticVoidMethod(env, gCls, mBuffer, (jint)bufferPreset);
    fimChamada(env);
    bufferEnviado = bufferPreset;
  }
  if (mKbps && redeKbps != kbpsEnviado) {
    (*env)->CallStaticVoidMethod(env, gCls, mKbps, (jint)redeKbps);
    fimChamada(env);
    kbpsEnviado = redeKbps;
  }
  if (mCache && cacheSessao != cacheEnviado) {
    (*env)->CallStaticVoidMethod(env, gCls, mCache, (jint)cacheSessao);
    fimChamada(env);
    cacheEnviado = cacheSessao;
  }
  if (mTitulo && strcmp(tituloSessao, tituloEnviado)) {
    jstring t = paraJString(env, tituloSessao);
    if (t) {
      (*env)->CallStaticVoidMethod(env, gCls, mTitulo, t);
      (*env)->DeleteLocalRef(env, t);
      fimChamada(env);
      snprintf(tituloEnviado, sizeof tituloEnviado, "%s", tituloSessao);
    }
  }
  doadorPedir(0);
  {
    // TorBox burn-in (tbqueima.h): the player reads TorBox's playlist (its
    // token is in the URL, no add-on headers); urlAtual stays the original.
    const char *tbu = tbq_url_player();
#if NV_QUALIDADE_ADAPTAVEL
    // O endereco da versao menor e do provedor: nao leva os cabecalhos da fonte.
    if (!tbu) tbu = menor;
#endif
    jstring u = paraJString(env, tbu ? tbu : nv_media_url(urlAtual));
    jstring c = u && !(*env)->ExceptionCheck(env) ? paraJString(env, tbu ? "" : cabecalhos) : NULL;
    if (!u || !c) {
      if (u) (*env)->DeleteLocalRef(env, u);
      if (c) (*env)->DeleteLocalRef(env, c);
      fimChamada(env);
      if (preparado) video_precarregar_cancelar(preparado);
      falhou = 1; return 0;
    }
    destinoEntregar(env, urlAtual, cabecalhos, u, c);
    // abrirPosicao also when starting at 0: it is how the Kotlin side learns
    // this session's generation (StreamFit passive telemetry). At 0 the
    // resume state stays -1, exactly as the plain abrir path left it.
    // New shells receive initial pause atomically with the URL. Older shells
    // retain the existing queued pause fallback from player.c.
    if (pausaPedida && mAbrirPausada) {
      jstring a = paraJString(env, ling_audio_preferido());
      if (!a) {
        (*env)->DeleteLocalRef(env, u); (*env)->DeleteLocalRef(env, c);
        fimChamada(env);
        if (preparado) video_precarregar_cancelar(preparado);
        falhou = 1; return 0;
      }
      if (inicioMs > 0 || fracao > 0) estadoRetomada(0);
      (*env)->CallStaticVoidMethod(env, gCls, mAbrirPausada, u, c,
          (jint)inicioMs, (jint)fracao, (jint)geracao, (jint)preparado, a);
      (*env)->DeleteLocalRef(env, a);
    } else if (preparado && mAbrirPreparada) {
      jstring a = paraJString(env, ling_audio_preferido());
      if (!a) {
        (*env)->DeleteLocalRef(env, u); (*env)->DeleteLocalRef(env, c);
        fimChamada(env);
        video_precarregar_cancelar(preparado);
        falhou = 1; return 0;
      }
      if (inicioMs > 0 || fracao > 0) estadoRetomada(0);
      (*env)->CallStaticVoidMethod(env, gCls, mAbrirPreparada, u, c,
          (jint)inicioMs, (jint)fracao, (jint)geracao, (jint)preparado, a);
      (*env)->DeleteLocalRef(env, a);
      if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        estadoRetomada(-1);
        (*env)->CallStaticVoidMethod(env, gCls, mAbrir, u, c);
      }
    } else if (inicioMs <= 0 && fracao > 0 && mAbrirRetomada) {
      estadoRetomada(0);
      (*env)->CallStaticVoidMethod(env, gCls, mAbrirRetomada, u, c, (jint)0, (jint)fracao, (jint)geracao);
      if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        estadoRetomada(-1);
        printf("[video] retomada: abrirRetomada recusado, abre do inicio e o player busca depois\n");
        fflush(stdout);
        (*env)->CallStaticVoidMethod(env, gCls, mAbrir, u, c);
      }
    } else if (mAbrirPosicao) {
      if (fracao > 0 && inicioMs <= 0) {
        printf("[video] retomada: casca sem abrirRetomada, o player busca depois do pronto\n");
        fflush(stdout);
      }
      if (inicioMs > 0) estadoRetomada(0);
      (*env)->CallStaticVoidMethod(env, gCls, mAbrirPosicao, u, c, (jint)inicioMs, (jint)geracao);
      if ((*env)->ExceptionCheck(env)) {
        (*env)->ExceptionClear(env);
        estadoRetomada(-1);
        (*env)->CallStaticVoidMethod(env, gCls, mAbrir, u, c);
      }
    } else (*env)->CallStaticVoidMethod(env, gCls, mAbrir, u, c);
    (*env)->DeleteLocalRef(env, u);
    (*env)->DeleteLocalRef(env, c);
  }
  int chamadaFalhou = (*env)->ExceptionCheck(env);
  fimChamada(env);
  if (chamadaFalhou) { falhou = 1; return 0; }
  // Every Kotlin open starts at 100%: a player session re-applies its volume
  // (source change, reconnection) after the open in the same queue.
  ganhoEnviado = CB_VOL_NORMAL;
  // Numero medido na TV TCL de 2,4 GB: 217 MB de textura + 96 MB de buffer +
  // paralelo/preparo levaram o app a ~575 MB de PSS e o lmkd matou. So o
  // player em tela cheia esconde a arte da home; trailers (home/detalhe) nao.
  // Ligado so depois de abrir: falha no meio nao deixa o teto preso.
  tex_pressao_reproducao(playerSessao);
  if (playerSessao && cacheboost_volume() != CB_VOL_NORMAL) cacheboost_backend_ganho(cacheboost_volume());
#ifdef NV_AND_DOADOR
  // A reopen of the same picture (reconnection, reload) while the donor is
  // merged: the new player gets it again, behind the open in Kotlin's queue.
  doaReaplicar(inicioMs);
#endif
  return 1;
}

int video_tocar_retomada(const char *u, double segundos, double pct) {
  static int limitedEnviado;
  int limited = xtream_url_limitada(u);
  if (mLimitedConnections && limited != limitedEnviado) {
    kInt(mLimitedConnections, limited); limitedEnviado = limited;
  }
  if (limited && !mLimitedConnections) return 0; // Older shells cannot enforce this policy.
  int inicioMs = isfinite(segundos) && segundos > 0.0 && segundos <= INT_MAX / 1000.0
    ? (int)(segundos * 1000.0) : 0;
  // Centesimos de ponto percentual; segundos exatos vencem (abrirPosicao).
  int fracao = !inicioMs && isfinite(pct) && pct > 0.0 && pct < 100.0
    ? (int)(pct * 100.0 + 0.5) : 0;
  tbq_tocar(); tbqSegura = -1;
  snprintf(urlAtual, sizeof urlAtual, "%s", u ? u : "");
  som_abrindo(urlAtual);   // Legacy+: o som desta reproducao vai antes da abertura
#ifdef NV_ASS_LIBASS
  sondaZerar(urlAtual, limited);
#endif
  amostraZerar();
  nv_recon_zerar(&recon);
  reconPermitida = reconProxima; reconProxima = 0;
  // Canal ao vivo (player.c: !ehCanal()) ou Xtream limitado: sem leitura
  // lateral de capitulos, como no .tpk — conexao a mais no provedor de IPTV
  // pode derrubar a sessao, e canal nao tem capitulo para mostrar.
  if (limited || player_eh_canal()) capmkv_zerar(); else capmkv_iniciar(urlAtual);
  reconIniciou = 0;
  reconAudio = reconLeg = -1; reconFaixasPend = 0; reconBuscarMs = -1; reconPausado = 0;
  recarregarPausa = -1;
  playerSessao = cacheArmado >= 0;
  // Saved-link resume intentionally has no sheet index. Use its URL-scoped
  // source metadata rather than treating that real source as unknown bitrate.
  // Pin this value for reconnects: a background source refresh can replace the
  // sheet list while the same playback session is still using this URL.
  const Stream *fonte = stream_fonte_reproducao(urlAtual, cabecalhos);
  fonteKbpsSessao = playerSessao ? stream_kbps(fonte) : 0;
  cacheSessao = cacheArmado > 0 ? cacheArmado : 0;
  cacheArmado = -1;
  snprintf(tituloSessao, sizeof tituloSessao, "%s", playerSessao ? tituloArmado : "");
  tituloArmado[0] = 0;
#ifdef NV_AND_DOADOR
  // The previous picture's donor closes with it (the pick stays).
  doaNovaFonte("another video");
  { int r = abrirSessao(inicioMs, fracao);
    // Audio from another source marked for this title: this picture plays
    // its own audio until the donor's session is prepared and merged.
    if (r) doaInicioFonte(inicioMs / 1000.0);
    return r; }
#else
  if (playerSessao && !limited && !player_eh_canal()) audioext_inicio_reproducao(urlAtual);
  doaPedidoVisto = audioext_pedido_geracao(); doaVersao = 0;
#if NV_QUALIDADE_ADAPTAVEL
  qa_ligar(&qaHost, NV_QUALIDADE_ADAPTAVEL);
  qa_abrir(playerSessao && !limited && !player_eh_canal() ? fonte : NULL, urlAtual, cabecalhos);
  qaPlayerMs = -1; qaReabrindo = -1;
#endif
  return abrirSessao(inicioMs, fracao);
#endif
}
int video_tocar_posicao(const char *u, double segundos) { return video_tocar_retomada(u, segundos, 0.0); }

void cacheboost_backend_buffer(int mb) { bufferPreset = mb >= 0 && mb <= 256 ? mb : 0; }
void cacheboost_backend_cache(int mb) { cacheArmado = mb > 0 ? mb : 0; }
void cacheboost_backend_titulo(const char *id) { snprintf(tituloArmado, sizeof tituloArmado, "%s", id ? id : ""); }
void cacheboost_backend_descartar(void) { if (mDescartar) kSemArg(mDescartar); }
void cacheboost_backend_morno(int ligado) { if (mMorno) kInt(mMorno, ligado); }
int cacheboost_backend_quadro(int acao) {
  JNIEnv *env = ambiente(); int r = 0;
  if (env && mQuadro) { r = (*env)->CallStaticIntMethod(env, gCls, mQuadro, acao); fimChamada(env); }
  return r;
}
// som.c: o vetor do som da reproducao (NvPlayer.som). Le no fio que chama.
void video_android_som(const int *v, int n) {
  JNIEnv *env = ambiente();
  jintArray a;
  if (!env || !mSom || !v || n <= 0) return;
  a = (*env)->NewIntArray(env, n);
  if (!a || (*env)->ExceptionCheck(env)) { fimChamada(env); return; }
  (*env)->SetIntArrayRegion(env, a, 0, n, (const jint *)v);
  (*env)->CallStaticVoidMethod(env, gCls, mSom, a);
  (*env)->DeleteLocalRef(env, a);
  fimChamada(env);
}
// The level lives in the Kotlin processor and is read per buffer; it needs no
// open session (like cache(mb), it is armed before video_tocar).
void modonoite_backend_nivel(int nivel) {
  static int enviado = -1;
  if (!mNoite || nivel == enviado) return;
  enviado = nivel;
  kInt(mNoite, nivel);
}
void cacheboost_backend_ganho(int pct) {
  if (pct < CB_VOL_MIN) pct = CB_VOL_MIN;
  if (pct > CB_VOL_MAX) pct = CB_VOL_MAX;
  if (!mGanho || !video_ativo() || pct == ganhoEnviado) return;
  ganhoEnviado = pct;
  kInt(mGanho, pct);
}
void video_definir_recorte_tempo(const char *url, double iniSeg, double fimSeg) {
  JNIEnv *env = ambiente();
  if (!env || !mRecorte) return;
  jstring ju = (*env)->NewStringUTF(env, url ? url : "");
  jlong iMs = iniSeg > 0.0 ? (jlong)(iniSeg * 1000.0 + 0.5) : 0;
  jlong fMs = fimSeg > iniSeg && fimSeg > 0.0 ? (jlong)(fimSeg * 1000.0 + 0.5) : 0;
  if (ju && !(*env)->ExceptionCheck(env))
    (*env)->CallStaticVoidMethod(env, gCls, mRecorte, ju, iMs, fMs);
  if (ju) (*env)->DeleteLocalRef(env, ju);
  fimChamada(env);
}
int video_tocar(const char *u) { return video_tocar_posicao(u, 0.0); }
// Trailerio: MP4 or HLS. NvPlayer.itemMidia picks HLS from the ".m3u8" that
// trailerio.c requires at the end of an HLS path; MP4 goes progressive.
int video_tocar_trailerio(const char *url, int hls) {
  video_definir_cabecalhos(NULL);
  video_definir_dv(0);
  video_definir_mp4(!hls);
  return video_tocar(url);
}

#if NV_QUALIDADE_ADAPTAVEL

// --- QUALIDADE ADAPTAVEL (qualadapt.h): o lado do player ------------------------
static unsigned qaToken;
static int qaPreparar(const char *url, int ms, int kbps) {
  const char *u = url[0] ? url : urlAtual, *c = url[0] ? "" : cabecalhos;
  qaToken = player_precarregar_novo_token();
  // Um quarto de ms: a conta de volta em precarregarVideo trunca.
  return precarregarVideo(u, c, (ms + 0.25) / 1000.0, 0, bufferPreset, cacheSessao, qaToken,
                          ling_audio_preferido(), kbps, 1);
}
static int qaEstado(void) { return qaToken ? video_precarregar_estado(qaToken) : 0; }
static void qaCancelar(void) { if (qaToken) video_precarregar_cancelar(qaToken); qaToken = 0; }
static void qaSegurar(int sim) { if (mSegurarCarga) kInt(mSegurarCarga, sim); }
// A MESMA sessao da pessoa, outro endereco: a troca e um corte (decoder e
// superficie novos), curto quando `preparado`.
static void qaAbrir(int ms, double alvo, int preparado, int audio, int legenda) {
  int pausado = pausaPedida;
  if (!qa_ativa()) {
    reconAudio = audio >= 0 ? audio : listaDoador ? audioProprio : audioAtual;
    reconLeg = legenda; reconFaixasPend = 1;
  } else reconFaixasPend = 0;
  nv_recon_zerar(&recon);
  reconBuscarMs = -1; recarregarPausa = -1;
  qaPlayerMs = ms; qaReabrindo = alvo;
  if (preparado && qaToken) preparoAdotar = qaToken;
  qaToken = 0;
  if (abrirSessao(ms, 0) && pausado) video_pausar(1);
}
static const QaHost qaHost = { qaPreparar, qaEstado, qaCancelar, qaSegurar, qaAbrir };

static void qaBombear(double pos) {
  static unsigned respostas; static Uint32 respondeu;
  Uint32 agora = SDL_GetTicks();
  QaVista v;
  if (prontoLoad) qaReabrindo = -1;
  if (redesonda_respostas() != respostas) { respostas = redesonda_respostas(); respondeu = agora ? agora : 1; }
  memset(&v, 0, sizeof v);
  v.agoraMs = nv_ticks64();
  v.permitido = playerSessao && !player_eh_canal() && !juntos_ativo() && !listaDoador && !doaLigado &&
                video_taxa_efetiva() == 100 && !xtream_url_limitada(urlAtual);
  v.pronto = prontoLoad && primeiroQuadro && !falhou;
  v.tocando = !pausaPedida && !falhou && reconIniciou && !nv_recon_ativa(&recon);
  v.esperando = v.pronto && v.tocando && bufferando;
  v.pos = pos; v.dur = durMs / 1000.0;
  pthread_mutex_lock(&travaStats);
  v.vazaoKbps = statsValido ? qaVazaoKbps : -1;
  v.reservaMs = statsValido && statsAndroid.bufferSeg >= 0 ? (int)(statsAndroid.bufferSeg * 1000) : -1;
  pthread_mutex_unlock(&travaStats);
  v.internet = rede_saude_offline() ? 0 : respondeu && agora - respondeu < 20000u ? 1 : -1;
  v.altura = altura; v.hdr = strcmp((const char *)hdrAtual, "none") != 0 || dvAtual; v.atmos = atmosAtual;
  v.audio = audioAtual; v.nAudio = nAudio; v.legenda = legAtual;
  if (audioAtual >= 0 && audioAtual < nAudio) {
    v.canais = faixaAudio[audioAtual].canais;
    snprintf(v.idioma, sizeof v.idioma, "%s", faixaAudio[audioAtual].idioma);
  }
  qa_bombear(&v);
}
#endif

void video_definir_reconexao(int sim) { reconProxima = sim ? 1 : 0; }
void video_android_destino_esquecer(void) {
  JNIEnv *env;
  jstring u;
  if (!urlAtual[0]) return;
  destinoEsquecer(urlAtual);
  if (!mDestinoEsquecer || !(env = ambiente())) return;
  // So a URL: `cabecalhos` ja pode ser o da fonte que vem depois.
  u = paraJString(env, nv_media_url(urlAtual));
  if (u && !(*env)->ExceptionCheck(env)) (*env)->CallStaticVoidMethod(env, gCls, mDestinoEsquecer, u);
  if (u) (*env)->DeleteLocalRef(env, u);
  fimChamada(env);
}
int video_recarregar(void) {
  int alvo = posNativoMs, pausado = pausaPedida;
  if (!video_ativo() || !prontoLoad || !urlAtual[0] || falhou || terminou ||
      erroPendente() || video_reconectando() || recarregarPausa >= 0 ||
      alvo < 0 || !ambiente()) return 0;
  reconAudio = listaDoador ? audioProprio : audioAtual; reconLeg = legAtual; reconFaixasPend = 1;
  reconBuscarMs = -1;
  recarregarPosMs = alvo;
  video_android_destino_esquecer();   // quem recarrega quer outro caminho
  if (!abrirSessao(alvo, 0)) {
    recarregarPausa = -1;
    if (recon.tentativa) recon.esgotou = 1;
    return 0;
  }
  recarregarPausa = pausado;
  // As duas chamadas entram na mesma fila do Kotlin: a pausa pertence ao
  // player novo, antes do prepare completar, sem alterar o audio preferido.
  if (pausado) video_pausar(1);
  return 1;
}
unsigned video_abertura_geracao(void) { return 0; }
int  video_reconectando(void) {
  return nv_recon_ativa(&recon) && (recon.pendente || !prontoLoad) ? recon.tentativa : 0;
}

// TorBox burn-in (tbqueima.h): the player reopens at `alvo` on TorBox's
// playlist (burned) or the original; `audio` = the file track to pick there.
void tbq_host_reabrir(double alvo, int audio) {
  int ms = isfinite(alvo) && alvo > 1.0 && alvo <= INT_MAX / 1000.0 ? (int)(alvo * 1000.0) : 0;
  int pausado = pausaPedida;   // abrirSessao clears it: the new player pauses again
  nv_recon_zerar(&recon);
  reconErroPend = 0; reconBuscarMs = -1; recarregarPausa = -1;
  reconAudio = audio; reconLeg = -1; reconFaixasPend = audio >= 0;
  // The file's text tracks are the app's while burned (faixas.c FX_TEXTO_OVERLAY).
  mkvass_aceitar_texto(tbq_ativo());
  tbqSegura = alvo > 0 ? alvo : 0;
#ifdef NV_AND_DOADOR
  doaTbAntes(tbq_ativo());   // the donor of the picture that closes (the pick stays)
#endif
  if (!ambiente() || !abrirSessao(ms, 0)) { tbqSegura = -1; erroPublicarAtual(-1, 0, NULL); return; }
  if (pausado) video_pausar(1);
#ifdef NV_AND_DOADOR
  doaTbDepois();             // TorBox's burned picture with the donor merged into it
#endif
}

#ifdef NV_ASS_LIBASS
typedef struct { char url[NV_MEDIA_URL_MAX]; unsigned geracao; } PedidoMkv;

static void guardarMkv(const MkvFaixa *fx, int n) {
  int i;
  pthread_mutex_lock(&travaFaixasMkv);
  memcpy(mkvFx, fx, (size_t)n * sizeof *fx);
  mkvN = n;
  faixasNovas = 1;
  pthread_mutex_unlock(&travaFaixasMkv);
  for (i = 0; i < n; i++)
    if (fx[i].tipo == 17)   // legenda (MKV_LEG de faixasmkv.c)
      printf("[mkv] faixa num=%d legenda codec=%s idioma=%s nome=%s forcada=%d\n", fx[i].numero, fx[i].codec,
             fx[i].idioma[0] ? fx[i].idioma : "-", fx[i].nome[0] ? fx[i].nome : "-", fx[i].forcado);
  fflush(stdout);
}

static void *fioMkv(void *arg) {
  PedidoMkv *p = arg;
  MkvFaixa *fx = calloc(MKV_MAX_FAIXAS, sizeof *fx);
  int n;
  rede_lateral(1);   // #385: leitura LATERAL ao video, como no .tpk
  n = fx ? mkv_faixas(p->url, fx, MKV_MAX_FAIXAS) : 0;
  if (p->geracao == mkvGeracao) {
    printf("[mkv] sonda pela rede: %d faixa(s)\n", n);
    fflush(stdout);
    if (n > 0) guardarMkv(fx, n);
    else mkvNaoMkv = 1;
    mkvEstado = 3;
  }
  free(fx); free(p);
  return NULL;
}

// Nova fonte: so VOD por http(s) que pode ser MKV. Ao vivo, HLS/DASH e .mp4
// nao tem TrackEntry; Xtream limitado nao recebe conexao lateral.
static void sondaZerar(const char *u, int limitada) {
  const char *b = u ? u : "";
  int pode = !limitada && (!strncmp(b, "http://", 7) || !strncmp(b, "https://", 8)) &&
             !strstr(b, ".m3u8") && !strstr(b, ".mpd") && !nv_url_e_mp4(b);
  mkvGeracao++;
  pthread_mutex_lock(&travaFaixasMkv);
  mkvN = 0; faixasNovas = 0;
  pthread_mutex_unlock(&travaFaixasMkv);
  mkvSondarJa = 0; mkvOlhou = 0;
  mkvNaoMkv = !pode;
  mkvEstado = pode ? 1 : 0;
}

// Como o sondaMkv do .tpk, sem a conversao: primeiro o trecho que a pre-busca
// do mkvass ja trouxe (sem rede); senao um Range proprio com o video andando
// (5 s), ou ja quando a folha de legendas pede.
static void sondaMkv(double pos) {
  Uint32 t = SDL_GetTicks();
  if (!ativo) return;
  if (mkvEstado == 1 && urlAtual[0] && t - mkvOlhou >= 500) {
    unsigned char *cab = NULL; long cabN = 0;
    mkvOlhou = t;
    if (liveProgressoValido) { mkvNaoMkv = 1; mkvEstado = 3; return; }
    if (mkvass_cabecalho(urlAtual, NULL, NULL) && mkvass_cabecalho(urlAtual, &cab, &cabN)) {
      MkvFaixa *fx = calloc(MKV_MAX_FAIXAS, sizeof *fx);
      int n = fx ? mkv_faixas_do_trecho(cab, cabN, fx, MKV_MAX_FAIXAS, NULL, 0, NULL) : 0;
      printf("[mkv] sonda pelo trecho da pre-busca (%ld bytes, sem rede): %d faixa(s)\n", cabN, n);
      fflush(stdout);
      if (n > 0) { guardarMkv(fx, n); mkvEstado = 3; }
      free(fx); free(cab);
    }
    if (mkvEstado == 1 && prontoLoad && (pos >= 5.0 || mkvSondarJa)) {
      PedidoMkv *p = malloc(sizeof *p);
      pthread_t fio;
      mkvEstado = 3;
      if (p) {
        snprintf(p->url, sizeof p->url, "%s", urlAtual);
        p->geracao = mkvGeracao;
        mkvEstado = 2;
        if (pthread_create(&fio, NULL, fioMkv, p) == 0) pthread_detach(fio);
        else { free(p); mkvEstado = 3; }
      }
    }
  }
  if (faixasNovas && mkvN > 0 && nLeg > 0) {
    int m;
    pthread_mutex_lock(&travaFaixasMkv);
    faixasNovas = 0;
    // So as legendas: o rotulo do audio (codec e canais do Format) ja e o do Media3.
    m = faixasmkv_aplicar(NULL, 0, faixaLeg, nLeg, mkvFx, mkvN);
    pthread_mutex_unlock(&travaFaixasMkv);
    { int i, ass = 0;
      for (i = 0; i < nLeg; i++) if (faixasmkv_overlay(faixaLeg[i].codec, 0) && faixaLeg[i].ordinalMkv >= 0) ass++;
      printf("[mkv] %d rotulo(s) de legenda vindos do cabecalho; %d ASS/SSA para o libass\n", m, ass); }
    fflush(stdout);
  }
}

// libass desenhando: o Kotlin le a posicao a cada 40 ms (escolher(3, 1)).
static void relogioRapido(void) {
  static int enviado = -1;
  static unsigned sessaoEnviada;
  int quer = ativo && prontoLoad && assrender_ativo();
  if (sessaoEnviada != sessao) { sessaoEnviada = sessao; enviado = -1; }   // a corrida do Kotlin e por sessao
  /* Every 10 s while libass draws: what fed the subtitle clock (quadrorel.h). */
  { static Uint32 ult;
    Uint32 t = SDL_GetTicks();
    if (!quer) ult = t;
    else if (t - ult >= 10000) {
      unsigned q, p, l;
      ult = t;
      pthread_mutex_lock(&travaRelogio);
      q = quadroRel.quadros; p = quadroRel.posicoes; l = quadroRel.longe;
      quadroRel.quadros = quadroRel.posicoes = quadroRel.longe = 0;
      pthread_mutex_unlock(&travaRelogio);
      { int na, est = telalead_estado(&na);
        printf("[ass] subtitle clock 10s: %u frame time(s), %u position reading(s), %u frame time(s) far from the position; frame sync %s%s; screen look-ahead %.0f ms (%s, %d measured)\n",
               q, p, l, assperf_get(AP_QUADRO) ? "on" : "off",
               assperf_get(AP_QUADRO) && !q ? " (no frame times: tunneling or this TV; position readings)" : "",
               telalead_s() * 1000.0, est > 0 ? "measured" : est < 0 ? "TV can't report" : "not started", na); }
      fflush(stdout);
    } }
  if (quer == enviado || !mEscolher) return;
  {
    JNIEnv *env = ambiente();
    if (!env) return;
    (*env)->CallStaticVoidMethod(env, gCls, mEscolher, (jint)3, (jint)quer);
    fimChamada(env);
  }
  enviado = quer;
  printf("[ass] relogio da legenda: %s\n", quer ? "40 ms (libass desenhando)" : "250 ms");
  fflush(stdout);
}
#endif

#ifdef NV_AND_DOADOR
// =============================================================================
// AUDIO FROM ANOTHER SOURCE (owner 01/12/2026: "Diff Tizen and copy logic").
// video_tpk.c's donor controller on Media3. What differs from the .tpk:
//  * no converter, no local server: doa_abrir prepares the session and the
//    engine calls hooks.abrir; Kotlin then plays ONE merged source (the
//    playing file or TorBox's burned HLS + the donor's audio). The picture
//    never reopens for the donor; the file's own audio plays until the merge.
//  * the audio menu is the engine's renditions (doa_rendicoes), each mapped
//    to the track Media3 lists for it; a pick is doa_definir_audio ->
//    hooks.escolher (Media3 switches in place, no MPEG-TS/fMP4 reopen).
//  * an offset change is doa_desloc -> hooks.mapa; the seek in place Tizen
//    made with video_buscar is Kotlin's quiet seek (seekInPlace), never a
//    user seek (EV_INTERNO).
//  * no retry with the master's form 1 (no master): a donor that does not
//    start gives up at once (a backup copy, the placeholder's retry, or the
//    audio that played before).
// =============================================================================
static unsigned extPedidoVisto;
static int extReabrirPend;
#define DOA_SEM_SEEK_MS 40   /* about one AC3 frame; = AUDIOEXT_AUTO_MIN_MS */

// ---- the hooks (doador_android.h), from the engine's threads ----------------
static int msDe(double s) { return isfinite(s) && s > 0.0 && s <= INT_MAX / 1000.0 ? (int)(s * 1000.0) : 0; }
static int ktDoadorAbrir(const char *url, const char *cab, int trilha, int alvoMs) {
  JNIEnv *env = ambiente();
  jstring u, c;
  jboolean ok;
  int exc;
  if (!env || !mDoadorAbrir) return 0;
  u = paraJString(env, nv_media_url(url ? url : ""));
  c = u && !(*env)->ExceptionCheck(env) ? paraJString(env, cab ? cab : "") : NULL;
  if (!u || !c) {
    if (u) (*env)->DeleteLocalRef(env, u);
    if (c) (*env)->DeleteLocalRef(env, c);
    fimChamada(env);
    return 0;
  }
  ok = (*env)->CallStaticBooleanMethod(env, gCls, mDoadorAbrir, u, c, (jint)trilha, (jint)alvoMs);
  exc = (*env)->ExceptionCheck(env);
  (*env)->DeleteLocalRef(env, u); (*env)->DeleteLocalRef(env, c);
  fimChamada(env);
  return ok && !exc;
}
static void ktDoadorMapa(const DoaAndMapa *m, int seek) {
  JNIEnv *env = ambiente();
  jdoubleArray ini = NULL, fim = NULL, des = NULL;
  jintArray org = NULL;
  jdouble a[DOA_AND_TRECHOS], b[DOA_AND_TRECHOS], d[DOA_AND_TRECHOS];
  jint o[DOA_AND_TRECHOS];
  int n, i;
  if (!env || !mDoadorMapa || !m) return;
  n = m->n < 0 ? 0 : m->n > DOA_AND_TRECHOS ? DOA_AND_TRECHOS : m->n;
  for (i = 0; i < n; i++) { a[i] = m->tr[i].ini; b[i] = m->tr[i].fim; d[i] = m->tr[i].desloc; o[i] = m->tr[i].origem; }
  ini = (*env)->NewDoubleArray(env, n); fim = (*env)->NewDoubleArray(env, n);
  des = (*env)->NewDoubleArray(env, n); org = (*env)->NewIntArray(env, n);
  if (ini && fim && des && org && !(*env)->ExceptionCheck(env)) {
    if (n) {
      (*env)->SetDoubleArrayRegion(env, ini, 0, n, a); (*env)->SetDoubleArrayRegion(env, fim, 0, n, b);
      (*env)->SetDoubleArrayRegion(env, des, 0, n, d); (*env)->SetIntArrayRegion(env, org, 0, n, o);
    }
    (*env)->CallStaticVoidMethod(env, gCls, mDoadorMapa, (jdouble)m->k, (jdouble)m->desloc, ini, fim, des, org,
                                 (jint)m->arqId, (jboolean)(seek ? JNI_TRUE : JNI_FALSE));
  }
  fimChamada(env);
  if (ini) (*env)->DeleteLocalRef(env, ini);
  if (fim) (*env)->DeleteLocalRef(env, fim);
  if (des) (*env)->DeleteLocalRef(env, des);
  if (org) (*env)->DeleteLocalRef(env, org);
}
static void ktDoadorEscolher(int d, int a) {
  JNIEnv *env = ambiente();
  if (!env || !mDoadorEscolher) return;
  (*env)->CallStaticVoidMethod(env, gCls, mDoadorEscolher, (jint)d, (jint)a);
  fimChamada(env);
}
// hooks.abrir: the engine prepared the session; the player merges it now.
static int hkAbrir(const char *url, const char *cab, int trilha, double posS) {
  int ms = posS > 0 ? msDe(posS) : posMs, ok;
  pthread_mutex_lock(&travaDoa);
  snprintf(doaKt.url, sizeof doaKt.url, "%s", url ? url : "");
  snprintf(doaKt.cab, sizeof doaKt.cab, "%s", cab ? cab : "");
  doaKt.trilha = trilha; doaKt.temAbrir = 1;
  pthread_mutex_unlock(&travaDoa);
  doaLegVolta = legAtual; doaLegPend = 1;
  ok = ktDoadorAbrir(url, cab, trilha, ms);
  doaAbrirSeq = doaAbrirSeq + 1;
  if (ok) { Uint32 t = SDL_GetTicks(); doaFundidoEm = t ? t : 1; doaFundido = 1; }
  else {
    pthread_mutex_lock(&travaDoa); doaKt.temAbrir = 0; pthread_mutex_unlock(&travaDoa);
    doaLegPend = 0;
    doaAbrirFalhou = 1;
  }
  printf("[doador] android: %s at %.1f s (donor track id %d)\n",
         ok ? "the player merges the other source's audio" : "the player REFUSED to merge the other source", ms / 1000.0, trilha);
  fflush(stdout);
  return ok;
}
// Drops the donor from the player (its connection goes back), once.
static void doaSoltarKt(double posS, const char *porque) {
  int estava;
  pthread_mutex_lock(&travaDoa);
  doaKt.temAbrir = doaKt.temMapa = doaKt.temEsc = 0;
  pthread_mutex_unlock(&travaDoa);
  estava = doaFundido;
  doaFundido = 0;
  if (!estava) return;
  doaLegVolta = legAtual; doaLegPend = 1;
  if (mDoadorFechar) kInt(mDoadorFechar, posS > 0 ? msDe(posS) : posMs);
  printf("[doador] android: the other source leaves the merge at %.1f s (%s)\n", posS > 0 ? posS : posMs / 1000.0, porque);
  fflush(stdout);
}
static void hkFechar(double posS) { doaSoltarKt(posS, "closed by the engine"); }
// hooks.mapa: a new offset, edit map, speed or follow stretch.
static void hkMapa(const DoaAndMapa *m, int seekInPlace) {
  if (!m) return;
  if (doaDeslocAqui && pthread_equal(pthread_self(), doaDeslocFio)) seekInPlace = doaDeslocSeek;
  pthread_mutex_lock(&travaDoa);
  doaKt.mapa = *m; doaKt.temMapa = 1;
  pthread_mutex_unlock(&travaDoa);
  if (seekInPlace) { Uint32 t = SDL_GetTicks() + 4000u; seekInternoAte = t ? t : 1; }
  ktDoadorMapa(m, seekInPlace);
  printf("[doador] android: map k %.6f offset %+.3f s, %d stretch(es), file track %d%s\n", m->k, m->desloc, m->n, m->arqId,
         seekInPlace ? ": quiet seek in place" : ": the next samples carry it");
  fflush(stdout);
}
// hooks.escolher: doa_definir_audio's track (donor's or the file's, container ids).
static void hkEscolher(int d, int a) {
  pthread_mutex_lock(&travaDoa);
  doaKt.escD = d; doaKt.escA = a; doaKt.temEsc = 1;
  pthread_mutex_unlock(&travaDoa);
  ktDoadorEscolher(d, a);
  printf("[doador] android: audio %s track id %d\n", d >= 0 ? "of the other source," : "of this file,", d >= 0 ? d : a);
  fflush(stdout);
}
// A reopen of the same picture (abrirSessao) while merged: the new player
// gets the donor, its map and its track again.
static void doaReaplicar(int ms) {
  static char u[NV_MEDIA_URL_MAX], c[2048];
  DoaAndMapa m;
  int tem, trilha, temMapa, temEsc, d, a;
  if (!dv.ativo || !doaFundido) return;
  pthread_mutex_lock(&travaDoa);
  tem = doaKt.temAbrir; trilha = doaKt.trilha; temMapa = doaKt.temMapa; temEsc = doaKt.temEsc;
  d = doaKt.escD; a = doaKt.escA; m = doaKt.mapa;
  snprintf(u, sizeof u, "%s", doaKt.url); snprintf(c, sizeof c, "%s", doaKt.cab);
  pthread_mutex_unlock(&travaDoa);
  if (!tem) return;
  doaFundido = 0;
  if (!ktDoadorAbrir(u, c, trilha, ms)) {
    doaAbrirFalhou = 1;
    printf("[doador] android: the reopened player REFUSED the other source again\n");
    fflush(stdout);
    return;
  }
  doaFundido = 1;
  if (temMapa) ktDoadorMapa(&m, 0);
  if (temEsc) ktDoadorEscolher(d, a);
  printf("[doador] android: the reopened player merges the other source again at %.1f s\n", ms / 1000.0);
  fflush(stdout);
}

// The audio menu's track list for another version (hold OK): the engine reads
// the version's header (blocking; audioext runs it in a thread).
static int extSondaFaixas(const char *url, const char *cab, AudioExtFaixa *out, int max) {
  DoaSonda t[AUDIOEXT_FAIXAS_MAX];
  int n = doa_sondar(url, cab, t, max < AUDIOEXT_FAIXAS_MAX ? max : AUDIOEXT_FAIXAS_MAX), i;
  for (i = 0; i < n; i++) {
    memset(&out[i], 0, sizeof out[i]);
    out[i].stream = t[i].si; out[i].canais = t[i].canais;
    snprintf(out[i].codec, sizeof out[i].codec, "%s", t[i].codec);
    snprintf(out[i].idioma, sizeof out[i].idioma, "%s", t[i].lingua);
    snprintf(out[i].titulo, sizeof out[i].titulo, "%s", t[i].titulo);
  }
  return n;
}
static void doaRegistrar(void) {
  static const DoaAndHooks h = { hkAbrir, hkFechar, hkMapa, hkEscolher };
  doa_android_hooks(&h);
  if (doa_disponivel()) audioext_definir_sonda(extSondaFaixas);
}

// ---- the session ---------------------------------------------------------------
static void preAbandonar(const char *porque);
// "It played" for the donor's checks (Tizen: the converter's jaTocou, or the
// burned player prepared): the merged source playing.
static int dvJaTocou(void) { return dv.jaTocou; }
// The file's time for the donor's sync (subtitle match, edit map): on the
// burned picture the player's clock is TorBox's playlist time, behind the
// real picture by tbr_correcao (TorBox's EXTINF are not the real segment
// lengths, tbrelogio.h).
static double dvPos(void) { return video_pos() + (dv.tb ? tbr_correcao() : 0.0); }
// The session closes (the pick stays): the engine's, then the player's merge.
static void doadorFecharSessao(void) {
  if (!dv.ativo) return;
  doadorleg_cancelar();
  doa_fechar();
  doaSoltarKt(video_pos(), "its session closed");
  dv.ativo = 0; dv.tb = 0; dv.nR = 0;
  audioext_tocando_definir(0); audioext_carregando_definir(0);
}
// The file's own track `i` (faixaAudio) again once the donor is out of the
// merge: now (the file's tracks keep their places) and when Media3 lists them.
static void doaVoltarArquivo(int i) {
  JNIEnv *env;
  if (tbq_ativo()) return;   // the burned stream: TorBox's audio again
  if (i < 0 || i >= nAudio) i = audioAtual >= 0 && audioAtual < nAudio ? audioAtual : 0;
  if (i >= nAudio) return;
  doaVoltaAudio = i;
  audioAtual = i; acaoMs = SDL_GetTicks();
  env = ambiente();
  if (!env) return;
  (*env)->CallStaticVoidMethod(env, gCls, mEscolher, (jint)0, (jint)faixaAudio[i].numero);
  fimChamada(env);
}
// Audio from another source on TorBox's burned picture (dv.tb): its session
// closes with the burned stream's. The pick stays: `reaplicar` = the next
// picture (the original after burn-in) applies it (extReabrir).
static void tbDoaFechar(int reaplicar) {
  if (!dv.ativo || !dv.tb) return;
  doadorFecharSessao();
  if (reaplicar) extReabrirPend = 1;
  printf("[doador] the other source's audio on TorBox's burned picture closed%s\n", reaplicar ? ": applied again on the next picture" : "");
  fflush(stdout);
}

// Menu entries from the engine's renditions: "Polish · E-AC3 5.1 · <the
// other source>". numero = Media3's index of that track: the donor's k-th
// audio track it lists (flag 0x100) or the file's ordinal-th (-1 not listed).
static int montarListaDoador(void) {
  static DoaRendicao r[MAX_FAIXAS];
  int n = doa_rendicoes(r, MAX_FAIXAS), i, atual = doa_audio(), sel = 0, nd = nDoaM3, na = nAudio;
  for (i = 0; i < n; i++) {
    VideoFaixa *f = &dv.menu[i];
    const VideoFaixa *m3 = r[i].fonte ? (r[i].ord >= 0 && r[i].ord < nd ? &faixaDoa[r[i].ord] : NULL)
                                      : (r[i].ord >= 0 && r[i].ord < na ? &faixaAudio[r[i].ord] : NULL);
    char cod[24], c[8];
    memset(f, 0, sizeof *f);
    f->numero = m3 ? m3->numero : -1; f->ordinalMkv = -1; f->stream_index = -1; f->stream_id = m3 ? m3->stream_id : -1;
    snprintf(f->idioma, sizeof f->idioma, "%s", r[i].lingua);
    snprintf(f->codec, sizeof f->codec, "%s", r[i].codec);
    f->canais = r[i].canais;
    snprintf(cod, sizeof cod, "%s", !strcmp(r[i].codec, "eac3") ? "E-AC3" : !strcmp(r[i].codec, "ac3") ? "AC3" :
             !strcmp(r[i].codec, "aac") ? "AAC" : !strcmp(r[i].codec, "flac") ? "FLAC" : !strcmp(r[i].codec, "opus") ? "Opus" :
             !strcmp(r[i].codec, "dts") ? "DTS" : !strcmp(r[i].codec, "truehd") ? "TrueHD" : r[i].codec);
    snprintf(c, sizeof c, "%s", r[i].canais == 6 ? "5.1" : r[i].canais == 8 ? "7.1" : r[i].canais == 2 ? "2.0" : r[i].canais == 1 ? "1.0" : "");
    snprintf(f->rotulo, sizeof f->rotulo, "%s · %s%s%s%s%.40s", r[i].lingua[0] ? i18n(ling_nome(r[i].lingua)) : (r[i].nome[0] ? r[i].nome : i18n("Áudio")),
             cod, c[0] ? " " : "", c, r[i].fonte ? " · " : "", r[i].fonte ? audioext_nome() : "");
    dv.chave[i] = r[i].chave; dv.r[i] = r[i];
    if (r[i].chave == atual) sel = i;
  }
  dv.nR = n; dv.sel = sel;
  if (n > 0) {
    printf("[doador] menu: %d rendition(s) (Media3 lists %d of the other source's and %d of the file's audio tracks); playing %s\n",
           n, nd, na, dv.menu[sel].rotulo);
    fflush(stdout);
  }
  return n;
}
// A rendition picked in the audio menu: the engine's track first (hooks.escolher;
// Media3 switches in place: no MPEG-TS/fMP4 reopen as on the .tpk).
static void doadorEscolherMenu(int i) {
  if (i < 0 || i >= dv.nR || i == dv.sel) return;
  doa_definir_audio(dv.chave[i]);
  if (dv.r[i].fonte == 1) {
    // The donor's track picked by hand: this title's, and the series'.
    AudioExtFaixa f;
    memset(&f, 0, sizeof f);
    f.stream = dv.r[i].si; f.canais = dv.r[i].canais;
    snprintf(f.codec, sizeof f.codec, "%s", dv.r[i].codecFonte);
    snprintf(f.idioma, sizeof f.idioma, "%s", dv.r[i].lingua);
    snprintf(f.titulo, sizeof f.titulo, "%.63s", dv.r[i].nome);
    audioext_definir_faixa(f.stream);
    audioext_lembrar_faixa_serie(&f);
  }
  dv.sel = i; acaoMs = SDL_GetTicks();   // the switch rebuffers: not a network stall
  printf("[doador] audio: %s (key %d, %s): Media3 switches in place\n", dv.menu[i].rotulo, dv.chave[i], dv.r[i].codec);
  fflush(stdout);
}

// A donor is marked for this title (BLUE in the source list) and this is
// another source of it: its picture, the donor's audio.
static int doadorFonteServe(void);
static int doadorPossivel(void) {
  if (!reconPermitida || !playerSessao || !ativo || !urlAtual[0] || !audioext_pedido(urlAtual)) return 0;
  return doadorFonteServe();
}
// The engine opens MKV/MP4 over http(s); not live, not HLS (TorBox's burned
// HLS takes the donor through tbDoaQuer: urlAtual stays the original file).
static int doadorFonteServe(void) {
  if (strncmp(urlAtual, "http://", 7) && strncmp(urlAtual, "https://", 8)) return 0;
  if (strstr(urlAtual, ".m3u8") || liveProgressoValido) return 0;
  return doa_disponivel() && mDoadorAbrir != NULL;
}
// The donor's opening options from the pick: its track picked by hand, the
// series memory's track, the languages (the one picked for this title, the
// one remembered by hand, the account's first and second audio languages).
static void doadorOpcoes(DoaAbrir *o, AudioExtFaixa *h, char *langs, size_t nl) {
  const AudioLembrada *lem = audioesc_tem_lembrada() ? audioesc_lembrada() : NULL;
  snprintf(langs, nl, "%s,%s,%s,%s", audioext_idioma(), lem && lem->idioma[0] ? lem->idioma : "", ling_audio(), ling_audio2());
  o->doador = audioext_url(); o->doador_cab = audioext_cabecalhos(); o->doador_nome = audioext_nome();
  o->doador_lingua = langs; o->doador_padrao = 1; o->doador_ms = audioext_offset_ms();
  o->doador_faixa = audioext_faixa() >= 0 ? audioext_faixa() + 1 : 0;
  o->doador_ppm = audioext_velocidade();
  o->seguir = ajustes_audio_externo_seguir();
  if (audioext_faixa_dica(h)) {
    o->dica_lingua = h->idioma; o->dica_codec = h->codec; o->dica_titulo = h->titulo; o->dica_canais = h->canais;
  }
}
// Opens the donor's session over the playing picture at `pos`; the player
// keeps it and merges the donor once the engine prepared it (hooks.abrir).
static int doadorSessao(double pos, const char *motivo) {
  char url[256], langs[64];
  AudioExtFaixa h;
  DoaAbrir o;
  int antes = dv.ativo ? dv.audioAntes : audioAtual;
  memset(&o, 0, sizeof o); memset(&h, 0, sizeof h);
  // The file's own track to offer first among its renditions: the one that
  // played before (subtitle-rewrite 9c62d57: never a blind 0). Media3 lists
  // the file's audio tracks in container order: its index is the ordinal.
  o.video = ""; o.orig = urlAtual; o.cab = cabecalhos;
  o.audio = antes >= 0 && antes < nAudio ? faixaAudio[antes].numero : 0;
  if (o.audio < 0) o.audio = 0;
  doadorOpcoes(&o, &h, langs, sizeof langs);
  doa_definir_casa(ling_casa);
  doadorleg_cancelar();
  url[0] = 0;
  if (!doa_abrir(&o, url, sizeof url)) return 0;
  memset(&dv, 0, sizeof dv);
  dv.ativo = 1; dv.audioAntes = antes; dv.abrirSeq = doaAbrirSeq;
  dv.abriuEm = SDL_GetTicks(); if (!dv.abriuEm) dv.abriuEm = 1;
  dv.gerVista = audioext_offset_geracao();
  dv.seekMs = audioext_offset_ms(); dv.seekPpm = audioext_velocidade();
  audioext_tocando_definir(0);
  audioext_carregando_definir(1);
  printf("[doador] this source's picture with the audio of \"%.80s\" (offset %+d ms, track %d%s, languages %s) from %.1f s; why: %s\n",
         audioext_nome(), audioext_offset_ms(), audioext_faixa(), o.dica_lingua ? ", series hint" : "", langs, pos, motivo);
  fflush(stdout);
  return 1;
}
// AUDIO FROM ANOTHER SOURCE WITH TORBOX BURN-IN (owner 26/11/2026): TorBox's
// burned HLS + the donor's one audio connection.
// tbDoaGerFalhou: the pick that gave up on the burned picture (not retried).
static unsigned tbDoaGerFalhou = ~0u;
// NOT YET ON ANDROID (review 02/12/2026): the player merges the donor only into
// a progressive file (NvPlayer.doadorAbrirMain refuses any other source, and
// TorBox's burned stream is HLS), so every burn-in + donor try ended "REFUSED"
// with TorBox's audio. Off until the merged source takes an HLS picture: the
// burned stream plays TorBox's audio and the donor's pages hide while it plays
// (as on LG); the pick stays and comes back on the original.
#define TB_DOADOR_HLS 0
static int tbDoaQuer(void) {
  if (!TB_DOADOR_HLS) return 0;
  return urlAtual[0] && playerSessao && audioext_pedido(urlAtual) && reconPermitida && doadorFonteServe() &&
         audioext_pedido_geracao() != tbDoaGerFalhou;
}
// The donor's session over TorBox's burned picture: the audio goes onto
// TorBox's timeline (o.tb_video; o.video = TorBox's playlist, a secret: never
// logged), the audio match is off there. 0 = could not (TorBox's audio then).
static int tbDoaAbrir(int aud) {
  char url[256], langs[64];
  AudioExtFaixa h;
  DoaAbrir o;
  const char *v = tbq_url_player();
  memset(&o, 0, sizeof o); memset(&h, 0, sizeof h);
  o.video = v ? v : ""; o.orig = urlAtual; o.cab = cabecalhos;
  o.audio = aud >= 0 ? aud : 0;
  o.tb_video = 1;
  doadorOpcoes(&o, &h, langs, sizeof langs);
  doa_definir_casa(ling_casa);
  doadorleg_cancelar();
  url[0] = 0;
  if (!doa_abrir(&o, url, sizeof url)) {
    printf("[doador] burn-in: the other source's session did not start: TorBox's audio instead\n");
    fflush(stdout);
    return 0;
  }
  memset(&dv, 0, sizeof dv);
  dv.ativo = 1; dv.tb = 1; dv.audioAntes = aud; dv.abrirSeq = doaAbrirSeq;
  dv.abriuEm = SDL_GetTicks(); if (!dv.abriuEm) dv.abriuEm = 1;
  dv.gerVista = audioext_offset_geracao();
  dv.seekMs = audioext_offset_ms(); dv.seekPpm = audioext_velocidade();
  audioext_tocando_definir(0);
  audioext_carregando_definir(1);
  extPedidoVisto = audioext_pedido_geracao();
  printf("[doador] burn-in: TorBox's burned picture with the audio of \"%.80s\" (offset %+d ms, track %d%s, languages %s, file audio %d)\n",
         audioext_nome(), audioext_offset_ms(), audioext_faixa(), o.dica_lingua ? ", series hint" : "", langs, o.audio);
  fflush(stdout);
  return 1;
}
// The donor gave up on the burned picture: the burned stream with TorBox's
// audio, where it is. A backup copy queued by audioext_falhou is a new pick:
// it opens instead.
static void tbDoaDesistir(const char *motivo) {
  double p = video_pos();
  printf("[doador] gave up on TorBox's burned picture at %.1f s: %s\n", p, motivo);
  fflush(stdout);
  tbDoaGerFalhou = audioext_pedido_geracao();
  audioext_falhou(motivo);
  tbDoaFechar(0);
  extPedidoVisto = audioext_pedido_geracao(); extReabrirPend = 0;
}
// The donor could not play (it did not open, the player never read its audio,
// the merge failed): the audio that played before the pick, at the same place
// (the picture never stopped). Another copy of the same version comes first
// when there is one (audioext_falhou queues it).
static void doadorDesistir(const char *motivo) {
  double p = video_pos();
  int track = dv.audioAntes;
  if (dv.tb) { tbDoaDesistir(motivo); return; }
  printf("[doador] gave up at %.1f s: %s; the file's own audio (track %d), in place\n", p, motivo, track);
  fflush(stdout);
  // A copy of the same version, or the placeholder's retry, is queued by
  // audioext_falhou: the menu's generation reopens it once this plays.
  audioext_falhou(motivo);
  doadorFecharSessao();
  doaVoltarArquivo(track);
}
// Before it played: no second form to retry with here (the .tpk's master
// form 1), the donor gives up.
static void doadorSemComecar(const char *motivo) {
  if (dv.tb) { tbDoaDesistir(motivo); return; }
  printf("[doador] did not start: %s\n", motivo);
  fflush(stdout);
  doadorDesistir(i18n("the TV player did not start its audio"));
}
static int doadorIniciar(double pos, const char *motivo) {
  if (!doadorSessao(pos, motivo)) {
    audioext_falhou(i18n("the audio server did not start"));
    return 0;
  }
  return 1;
}
// PRE-OPEN, THEN SWITCH (owner 18/11, log 13: each pick reopened the player
// at once and it waited for the donor, 3.6-13.1 s without a picture; a cold
// debrid node took 10.0 s and the 10 s deadline dropped the pick). The picked
// version's header is read first in a thread (doa_preabrir: warms the debrid
// node, DNS and TLS) while the audio in force keeps playing; the player
// switches only once it answered. No answer in DOA_PREABRIR_PRAZO_MS: the
// usual failure (a backup copy, the placeholder's retry, or the file's own
// audio), and nothing playing was touched.
#define DOA_PREABRIR_PRAZO_MS 25000
typedef struct { char *url, *cab; atomic_int estado, refs; char motivo[192]; } PreJob;
static PreJob *preJob;
static unsigned preGer;
static void preJobSoltar(PreJob *j) {
  if (!j || atomic_fetch_sub(&j->refs, 1) != 1) return;
  free(j->url); free(j->cab); free(j);
}
static void *preFio(void *u) {
  PreJob *j = u;
  char m[192] = "";
  int r = doa_preabrir(j->url, j->cab, DOA_PREABRIR_PRAZO_MS, m, sizeof m);
  snprintf(j->motivo, sizeof j->motivo, "%s", m);
  atomic_store(&j->estado, r == 1 ? 1 : r == -3 ? -3 : -1);
  preJobSoltar(j);
  return NULL;
}
static void preAbandonar(const char *porque) {
  if (!preJob) return;
  printf("[doador] pre-open dropped: %s\n", porque);
  fflush(stdout);
  preJobSoltar(preJob);   // the thread frees it when it ends
  preJob = NULL;
}
// 1: switch now; 0: still opening (try again next tick); -1: it did not open
// (already handed to audioext_falhou).
static int prePronto(double p) {
  unsigned g = audioext_pedido_geracao();
  const char *u = audioext_url();
  int e;
  if (preJob && (preGer != g || strcmp(preJob->url, u ? u : ""))) preAbandonar("another pick");
  if (!preJob) {
    PreJob *j = calloc(1, sizeof *j);
    pthread_t t;
    if (!j || !(j->url = strdup(u ? u : "")) || !(j->cab = strdup(audioext_cabecalhos() ? audioext_cabecalhos() : ""))) {
      if (j) { free(j->url); free(j); }
      return 1;   // no memory for the thread: the old way
    }
    atomic_init(&j->estado, 0); atomic_init(&j->refs, 2);
    if (pthread_create(&t, NULL, preFio, j) != 0) { free(j->url); free(j->cab); free(j); return 1; }
    pthread_detach(t);
    preJob = j; preGer = g;
    audioext_carregando_definir(1);
    printf("[doador] pick at %.1f s: \"%.80s\" opens in the background first; the audio in force keeps playing (up to %d s)\n",
           p, audioext_nome(), DOA_PREABRIR_PRAZO_MS / 1000);
    fflush(stdout);
    return 0;
  }
  e = atomic_load(&preJob->estado);
  if (!e) return 0;
  if (e == 1) { preJobSoltar(preJob); preJob = NULL; return 1; }
  { char t[240];
    if (e == -3) snprintf(t, sizeof t, "%s", preJob->motivo);   // the placeholder: audioext retries it
    else snprintf(t, sizeof t, i18n("the other source did not open (%s): this source's own audio"), preJob->motivo);
    preJobSoltar(preJob); preJob = NULL;
    printf("[doador] the pick did not open (%s): nothing playing was touched\n", t);
    fflush(stdout);
    audioext_carregando_definir(0);
    audioext_falhou(t);
    // A donor was playing and the mark is gone (no backup copy): the file's
    // own audio, as the message says.
    if (dv.ativo && !audioext_pedido(urlAtual)) extReabrirPend = 1;
  }
  return -1;
}
// A pick in the audio menu (another version, another track of it, a backup
// copy, the placeholder's retry, or this file's own audio again): applied
// where the picture is. Another donor while one plays: only the donor's
// session is new, the picture stays (on Android it never reopens for it).
static void extReabrir(void) {
  int quer;
  double p;
  if (!urlAtual[0] || !ativo || !playerSessao || terminou || falhou) { extReabrirPend = 0; preAbandonar("playback ended"); return; }
  if (!dv.ativo && !prontoLoad) return;   // the player is still loading this source
  if (video_reconectando()) return;       // a reopen in flight: next tick
  // TorBox's burned stream plays (owner 26/11/2026): the pick goes onto it,
  // merged where it is (the burned stream does not reopen for it).
  if (tbq_ativo()) {
    if (!doa_disponivel()) return;
    extReabrirPend = 0;
    quer = tbDoaQuer();
    p = video_pos();
    if (!quer) preAbandonar("this file's own audio picked");
    if (quer) {
      int g = prePronto(p);
      if (!g) { extReabrirPend = 1; return; }
      if (g < 0) return;
    }
    if (!quer && !(dv.ativo && dv.tb)) return;   // nothing on the burned picture to change
    printf("[doador] burn-in: %s at %.1f s: %s\n", quer ? (dv.ativo ? "another pick" : "audio from another source picked") :
           "back to this file's own audio", p, quer ? "merged into the burned stream where it is" : "TorBox's audio again");
    fflush(stdout);
    if (dv.ativo) tbDoaFechar(0);
    if (quer && !tbDoaAbrir(tbq_audio_atual())) audioext_falhou(i18n("the audio server did not start"));
    return;
  }
  extReabrirPend = 0;
  quer = audioext_pedido(urlAtual) && reconPermitida && doadorFonteServe();
  p = video_pos();
  if (!quer) preAbandonar("this file's own audio picked");
  if (quer) {
    int g = prePronto(p);
    if (!g) { extReabrirPend = 1; return; }
    if (g < 0) return;
  }
  if (dv.ativo && quer) {
    int a = dv.audioAntes;
    printf("[doador] another pick at %.1f s: new donor session, the picture stays\n", p);
    fflush(stdout);
    if (doadorSessao(p, "picked in the audio menu")) return;
    audioext_falhou(i18n("the audio server did not start"));
    doadorFecharSessao();
    doaVoltarArquivo(a);
    return;
  }
  if (dv.ativo) {
    // This file's own audio: the donor leaves the merge, the track that
    // played before it comes back in place.
    int a = dv.audioAntes;
    printf("[doador] back to this file's own audio at %.1f s\n", p);
    fflush(stdout);
    doadorFecharSessao();
    doaVoltarArquivo(a);
    return;
  }
  if (!quer) return;
  doadorIniciar(p, "picked in the audio menu");
}
// WHICH AUDIO THE MATCH COMPARES (owner 18/11, doa_match_definir): the
// title's original language (TMDB; an anime id without it: Japanese), the
// file track picked in Audio sync > Scan again for this show, and one file
// track only with little memory left (under 200 MB).
#define DOA_MATCH_LEVE_MB 200
// Under DOA_MATCH_LEVE_MB free: the lighter match (one file track) and no
// refine per stretch of the edit map (owner 18/11: the extra comparison must
// not load older devices).
static int doadorLeve(void) {
  long mb = memlog_livre_mb();
  return mb >= 0 && mb < DOA_MATCH_LEVE_MB;
}
static void doadorMatchOpcoes(void) {
  static int ioFeito;
  char l[16], c[24];
  int ch = 0, leve = doadorLeve();
  const char *orig = ling_original(), *alvo = audioext_alvo_atual();
  if (!ioFeito) { ioFeito = 1; audioext_match_io(dados_ler, dados_gravar_leve); }
  if ((!orig || !orig[0]) && alvo && (!strncmp(alvo, "kitsu:", 6) || !strncmp(alvo, "mal:", 4))) orig = "ja";
  audioext_match_faixa(l, sizeof l, c, sizeof c, &ch);
  printf("[doador] match settings: original language %s, %s%s%s, %s\n", orig && orig[0] ? orig : "unknown",
         l[0] ? "match against the file's " : "Auto", l, l[0] ? (c[0] ? " track (picked for this show)" : " track") : "",
         leve ? "one file track (low memory)" : "two file tracks allowed");
  fflush(stdout);
  doa_match_definir(orig ? orig : "", l, c, ch, leve);
}
// doa_desloc with this file's decision on the seek in place (hkMapa reads it
// when the engine calls the hook from here).
static void doaDesloc(int ms, int seek) {
  doaDeslocFio = pthread_self(); doaDeslocSeek = seek; doaDeslocAqui = 1;
  doa_desloc(ms);
  doaDeslocAqui = 0;
}
// Each tick while the donor plays: the start checks, the menu, "it plays" for
// the player screen, the donor's failure, the sync, and the offset (applied
// 700 ms after the last change).
static void doadorBombear(void) {
  Uint32 agora = SDL_GetTicks();
  char m[160];
  int fundido;
  if (!dv.ativo) return;
  NV_PASSO("video: doadorBombear");
  if (doa_falhou(m, sizeof m)) {
    char t[220];
    snprintf(t, sizeof t, i18n("the file did not open for the audio server (%s)"), m);
    doadorDesistir(t);
    return;
  }
  // The player refused the merge (doadorAbrir false): this picture's own audio.
  if (doaAbrirFalhou) {
    doaAbrirFalhou = 0;
    doadorSemComecar("the player could not merge the other source's audio");
    return;
  }
  fundido = doaFundidoSessao();
  // The start checks count from the merge (owner's log 5 on Tizen: a 17.5 s
  // open made the 15 s check fire with only the master asked for).
  if (fundido && !dv.prontoEm) {
    dv.prontoEm = agora ? agora : 1;
    printf("[doador] merged source asked %d ms after the open: the start checks count from now\n", (int)(agora - dv.abriuEm));
    fflush(stdout);
  }
  if (fundido && !dv.jaTocou && prontoLoad && tocando && !bufferando && (int)(agora - doaFundidoEm) >= 1000) {
    dv.jaTocou = 1;
    printf("[doador] the merged source plays (%d ms after the merge)\n", (int)(agora - doaFundidoEm));
    fflush(stdout);
  }
  // NO DONOR AUDIO READ (owner 17/11 on Tizen, Fight Club 4K remux: the TV
  // took the video and never one audio segment): 15 s after the merge with a
  // donor track chosen and nothing read from it: said with what it did read,
  // then the audio that played before the pick.
  if (fundido && !dv.semAudioFeito && dv.prontoEm && (int)(agora - dv.prontoEm) > 15000 && prontoLoad &&
      doa_audio() >= DOA_DOADOR(0) && doa_pedidos_audio() == 0) {
    dv.semAudioFeito = 1;
    snprintf(m, sizeof m, "the player read no audio of the other source in 15 s (%d read(s) in the session)", doa_pedidos());
    doadorSemComecar(m);
    return;
  }
  // Never merged (the engine did not get the session ready): 30 s, as the
  // .tpk's "did not prepare". The picture plays its own audio meanwhile.
  if (!fundido && !dv.prontoEm && (int)(agora - dv.abriuEm) > 30000 && doa_estado(NULL, 0) >= 0) {
    doadorSemComecar("the other source was not ready to merge in 30 s");
    return;
  }
  if (!dv.avisos && doa_estado(m, sizeof m) < 0) {
    char t[220];
    dv.avisos = 1;
    snprintf(t, sizeof t, i18n("the other source did not open (%s): this source's own audio"), m);
    printf("[doador] the donor did not open (%s): %s\n", m,
           audioext_motivo_placeholder(m) ? "the debrid's placeholder clip, tried again" : "a backup copy, or this file's own audio");
    fflush(stdout);
    audioext_carregando_definir(0);
    audioext_falhou(t);
    // No backup copy and the mark is gone: the file's own audio (the session
    // closes in extReabrir; nothing was merged).
    if (!audioext_pedido(urlAtual)) extReabrirPend = 1;
  }
  // The menu once merged, again whenever Media3 lists the tracks anew.
  if (fundido && doa_pronto() && (!dv.menuFeito || dv.menuGer != faixasGer)) {
    dv.menuFeito = 1; dv.menuGer = faixasGer;
    montarListaDoador();
  }
  if (dv.nR) {
    int a = doa_audio(), i;
    for (i = 0; i < dv.nR; i++) if (dv.chave[i] == a) { dv.sel = i; break; }
  }
  // The spike's numbers every 10 s: connections to the files' hosts, reader
  // memory, which source holds a connection, the last reconnection.
  { static Uint32 logEm;
    if ((int)(agora - logEm) >= 10000) { logEm = agora; doa_log(); } }
  // The playhead for the edit map, once a second (the engine says when it
  // enters another stretch: event 5 below).
  { static Uint32 posEm;
    if (dv.mapaN >= 2 && prontoLoad && (int)(agora - posEm) >= 1000) { posEm = agora; doa_posicao(dvPos()); } }
  if (dvJaTocou() && !audioext_tocando() && doa_audio() >= DOA_DOADOR(0)) {
    int corte = 0, vel = 0, ppm = 0;
    audioext_tocando_definir(1); audioext_carregando_definir(0);
    // Another cut or another speed: said once, when it plays.
    if (!dv.difFeita && doa_diferenca(&corte, &vel, &ppm)) {
      dv.difFeita = 1;
      audioext_diferenca(corte, vel);
      if (ppm && !audioext_velocidade()) audioext_velocidade_auto(ppm);
    }
    // THE SYNC (owner 17/11): always by itself when the other version's
    // audio starts. First level: the subtitles (quick, from the indexes).
    if (!dv.autoFeito) {
      dv.autoFeito = 1; dv.legEstado = 1;
      doadorleg_iniciar(dvPos());
    }
  }
  if (dv.legEstado == 1) {
    double k = 1, d = 0, conf = 0;
    char mt[160];
    int r = doadorleg_resultado(&k, &d, &conf, mt, sizeof mt);
    if (r > 0) {
      dv.legEstado = 2;
      doa_aplicar_legendas(k, d, conf);   // comes back as a match result (como 6): applied below
    } else if (r < 0) {
      dv.legEstado = 3;
      printf("[doador] subtitle match not possible (%s): %s\n", mt,
             dv.tb ? "no audio match on TorBox's burned picture, the offset stays as set" : "the audio match does it all (~40 s)");
      fflush(stdout);
      if (!dv.tb && !doa_dopasuj_ativo()) { doadorMatchOpcoes(); doa_dopasuj(1); }
    }
  }
  // THE EDIT MAP (owner 18/11): built on the subtitle worker right after the
  // answer; handed to the engine once that answer is in force there.
  if (dv.legEstado == 2 && dv.mapaPode && !dv.mapaFeito) {
    DoaMapa mp;
    char mt[160];
    int r = doadorleg_mapa_resultado(&mp, mt, sizeof mt);
    if (r > 0) {
      dv.mapaFeito = 1; dv.mapaN = mp.n;
      if (mp.n >= 2) doa_mapa_definir(&mp, dvPos());
      else printf("[doador] edit map: one stretch, the donor lines up in one piece: nothing more after this scan\n");
      fflush(stdout);
    } else if (r < 0) {
      dv.mapaFeito = 1;
      printf("[doador] no edit map (%s): the playhead's offset for the whole file\n", mt);
      fflush(stdout);
    }
  }
  // Second level: the audio refine, once the subtitle offset is in force
  // (applied 700 ms after the result + the quiet seek in place).
  if (dv.finoEm && (int)(agora - dv.finoEm) >= 0 && !dv.finoFeito && audioext_tocando() && doa_audio() >= DOA_DOADOR(0) &&
      !doa_dopasuj_ativo() && prontoLoad && tocando) {
    dv.finoFeito = 1; dv.finoEm = 0;
    printf("[doador] audio refine starts (+-1 s around %+d ms)\n", audioext_offset_ms());
    fflush(stdout);
    doadorMatchOpcoes();
    doa_dopasuj_fino();
  }
  // The automatic match's outcome, and the follow's corrections (already
  // applied by the engine: the live apply below must not seek for them).
  { DoaDopasuj r;
    int au = 0, mr = doa_dopasuj_resultado(&r, &au), ms = 0, ev;
    if (mr) {
      AudioExtDopasuj a;
      int c;
      memset(&a, 0, sizeof a);
      a.ms = r.ms; a.ppm = r.ppm; a.como = r.como; a.dica_ms = r.dica_ms; a.pesado = r.pesado; a.nkand = r.ncand; a.automatico = au;
      for (c = 0; c < r.ncand && c < 3; c++) { a.kand_ms[c] = r.cand_ms[c]; a.kand_pct[c] = r.cand_pct[c]; }
      printf("[doador] match result %d: offset %d ms speed %d ppm how %d%s hint %d ms heavy %d%s\n", mr, r.ms, r.ppm, r.como,
             r.como == 6 ? " (subtitles)" : r.como == 7 ? " (audio refine)" : "", r.dica_ms, r.pesado, au ? " (by itself)" : "");
      fflush(stdout);
      { unsigned g0 = audioext_offset_geracao();
        audioext_dopasuj_resultado(mr > 0, &a);
        // An audio refine's result goes into the next samples only, no seek
        // in place (owner 18/11).
        if (mr > 0 && r.como == 7 && audioext_offset_geracao() != g0) dv.semSeek = 1;
        // The subtitle answer: the edit map may come once it is in force in
        // the engine (now, when it changed nothing).
        if (mr > 0 && r.como == 6 && audioext_offset_geracao() == g0) dv.mapaPode = 1; }
      // The subtitles placed it: the audio refines from there.
      if (mr > 0 && r.como == 6 && !dv.finoFeito && !dv.tb) dv.finoEm = (agora + 3000u) ? agora + 3000u : 1u;   // no refine on the burned picture
    }
    { int lento = 0;
      if (doa_doador_saude(&lento) && !extReabrirPend) {
        printf("[doador] the other version does not respond: back to this file's own audio\n"); fflush(stdout);
        audioext_lento_marcar(3);
        audioext_sem_resposta();
      } else if (lento) audioext_lento_marcar(2);
    }
    if ((ev = doa_seguir_evento(&ms)) != 0) {
      audioext_seguir_evento(ev, ms);
      // 4 the follow moved it, 5 the playhead entered another stretch of the
      // edit map: the engine applied it already (no doa_desloc, no seek).
      if (ev == 4 || ev == 5) { dv.gerVista = audioext_offset_geracao(); dv.mudouEm = 0; dv.seekMs = audioext_offset_ms(); }
    } }
  // Each stretch's own audio refine, once, the first time playback is in it
  // with ~45 s of it ahead (the capture is ~40 s), after the first refine.
  // Not under 200 MB free (owner 18/11).
  // (After the first refine's result is taken and in force: no change pending.)
  if (!dv.tb && dv.mapaN >= 2 && dv.finoFeito && !dv.finoEm && !dv.mudouEm && !dv.semSeek && !doa_dopasuj_ativo() && prontoLoad && tocando &&
      audioext_tocando() && doa_audio() >= DOA_DOADOR(0) && (int)(agora - dv.trechoProx) >= 0) {
    double p = video_pos(), ini = 0, fim = 0;
    int ref = 0, t = doa_mapa_trecho(p, &ini, &fim, &ref);
    dv.trechoProx = agora + 2000u;
    if (t >= 0 && ref == 0 && p - ini >= 2.0 && fim - p >= 45.0) {
      if (doadorLeve()) {
        static int dito;
        if (!dito) { dito = 1; printf("[doador] stretch refines skipped: under %d MB free (the first refine's shift only)\n", DOA_MATCH_LEVE_MB); }
      } else {
        printf("[doador] stretch %d (%.0f-%.0f s): its own audio refine starts at %.1f s\n", t + 1, ini < 0 ? 0.0 : ini, fim, p);
        fflush(stdout);
        doadorMatchOpcoes();
        doa_dopasuj_fino_trecho(t);
      }
    }
  }
  // Playing the file's own track (the donor's failed, or picked in the
  // menu): not loading any more.
  if (dvJaTocou() && audioext_carregando() && doa_audio() >= 0 && doa_audio() < DOA_DOADOR(0) && doa_estado(NULL, 0) != 0)
    audioext_carregando_definir(0);
  { unsigned g = audioext_offset_geracao();
    if (g != dv.gerVista) { dv.gerVista = g; dv.mudouEm = agora ? agora : 1; } }
  if (dv.mudouEm && (int)(agora - dv.mudouEm) >= 700 && prontoLoad) {
    double p = video_pos();
    int ms = audioext_offset_ms();
    dv.mudouEm = 0;
    if (dv.legEstado == 2 && !dv.mapaPode) dv.mapaPode = 1;   // the subtitle answer is in force: the map may come
    if (dv.semSeek && audioext_velocidade() == dv.seekPpm) {
      dv.semSeek = 0;
      printf("[doador] offset %+d ms (%+d ms, the audio refine's): the next samples carry it, no seek\n", ms, ms - dv.seekMs);
      fflush(stdout);
      dv.seekMs = ms;
      doaDesloc(ms, 0);
      return;
    }
    dv.semSeek = 0;
    if (audioext_velocidade() == dv.seekPpm && abs(ms - dv.seekMs) < DOA_SEM_SEEK_MS) {
      printf("[doador] offset %+d ms (%+d ms from the one the player read with): under %d ms, the next samples carry it, no seek\n",
             ms, ms - dv.seekMs, DOA_SEM_SEEK_MS);
      fflush(stdout);
      doaDesloc(ms, 0);
      return;
    }
    dv.seekMs = ms; dv.seekPpm = audioext_velocidade();
    // The player holds samples with the old offset: a quiet seek where it is
    // (Kotlin, doadorMapa seekInPlace) makes it drop them and read again.
    printf("[doador] offset %+d ms: quiet seek in place at %.1f s so the player reads the other source's audio again\n", ms, p);
    fflush(stdout);
    doaDesloc(ms, 1);
  }
}

// ---- where the picture changes -----------------------------------------------
// video_tocar / video_parar: the previous picture's session closes (the pick stays).
static void doaNovaFonte(const char *porque) {
  preAbandonar(porque);
  if (dv.ativo) {
    printf("[doador] the other source's session closes: %s\n", porque);
    fflush(stdout);
    doadorleg_cancelar();
    doa_fechar();
  }
  doaSoltarKt(video_pos(), porque);
  memset(&dv, 0, sizeof dv);
  doaVoltaAudio = -1; doaLegPend = 0; doaAbrirFalhou = 0;
  audioext_tocando_definir(0); audioext_carregando_definir(0);
}
// A new source opened: audio from another source marked for this title = the
// picture of this one, the audio from the donor once merged.
static void doaInicioFonte(double pos) {
  doadorleg_cancelar();
  audioext_inicio_reproducao(urlAtual);
  extPedidoVisto = audioext_pedido_geracao(); extReabrirPend = 0;
  if (doadorPossivel()) doadorIniciar(pos, "a donor is marked for this title");
}
// tbq_host_reabrir, before the reopen: the burned stream takes the donor over
// (Tizen's tbUrlPlayer), or the original applies it again (extReabrir).
static void doaTbAntes(int queimado) {
  if (!dv.ativo) return;
  if (dv.tb) { tbDoaFechar(!queimado); return; }
  if (queimado) {
    printf("[tbburn] the other source's audio on the file's picture stops: TorBox's stream takes over (the pick stays)\n");
    fflush(stdout);
    doadorFecharSessao();
  }
}
// After it: TorBox's burned video with the donor merged into it, whatever the
// track TorBox was asked for.
static void doaTbDepois(void) {
  if (tbq_ativo() && !dv.ativo && tbDoaQuer()) (void)tbDoaAbrir(tbq_audio_atual());
}
// The failed player opens again where it is (the file's or TorBox's stream),
// without the donor: `audio` = the file track to pick there.
static void reabrirAqui(double alvo, int audio) {
  int ms = msDe(alvo), pausado = pausaPedida;
  nv_recon_zerar(&recon);
  reconErroPend = 0; reconBuscarMs = -1; recarregarPausa = -1;
  reconAudio = audio; reconLeg = legAtual; reconFaixasPend = 1;
  if (!abrirSessao(ms, 0)) { erroPublicarAtual(-1, 0, NULL); return; }
  if (pausado) video_pausar(1);
}
// A player error with the donor merged, before it played or in the audio
// renderer: the donor gets the blame (Tizen's doadorSemComecar on a player
// error before the first frame), the picture goes on without it.
static int doadorErroPlayer(void) {
  double p;
  int a;
  if (!doaFundidoSessao() || (!reconErroAudio && dv.jaTocou)) return 0;
  p = video_pos();
  a = dv.audioAntes;
  printf("[doador] player error %d with the other source's audio merged (%s): without it, reopened at %.1f s\n", reconErroCod,
         dv.jaTocou ? "audio renderer" : "before it played", p);
  fflush(stdout);
  reconErroPend = 0;
  if (dv.tb) tbDoaDesistir(i18n("the TV player did not start its audio"));
  else doadorDesistir(i18n("the TV player did not start its audio"));
  doaVoltaAudio = -1;   // the reopen restores it (reconAudio)
  reabrirAqui(p, tbq_ativo() ? -1 : a);
  return 1;
}
// Each frame (video_bombear's end): the menu's picks, "Scan again", the donor.
static void doaBombearTudo(void) {
  // What the engine's threads left for the player (the merge once the
  // session is ready, a follow shift, a stretch's refine): the hooks run
  // here, on this thread, before the controller reads the engine's state.
  doa_android_bombear();
  { unsigned g = audioext_pedido_geracao();
    if (g != extPedidoVisto) { extPedidoVisto = g; extReabrirPend = 1; } }
  if (extReabrirPend) extReabrir();
  // "Scan again" (Audio sync, owner 18/11): the whole sync once more from
  // where the picture is, subtitles first, then the audio refine scored with
  // them (doa_dopasuj_fino); no subtitle pair, the whole audio match.
  if (audioext_dopasuj_pedido_consumir()) {
    if (dv.ativo && doa_audio() >= DOA_DOADOR(0)) {
      printf("[doador] scan again at %.1f s: subtitles first, then the audio (offset now %+d ms)\n", video_pos(), audioext_offset_ms());
      fflush(stdout);
      doadorleg_cancelar();
      dv.autoFeito = 1; dv.legEstado = 1; dv.finoFeito = 0; dv.finoEm = 0;
      // The edit map from scratch (owner 18/11), then the refines again.
      dv.mapaPode = dv.mapaFeito = dv.mapaN = 0;
      doa_mapa_definir(NULL, 0);
      doadorleg_iniciar(dvPos());
    } else audioext_dopasuj_resultado(0, NULL);
  }
  if (!dv.ativo && audioext_dopasuj_ativo()) audioext_dopasuj_resultado(0, NULL);
  doadorBombear();
}
// TorBox burn-in's controller (tbqueima.c, NV_TBQ_DOADOR): the file's own
// tracks, the one playing (or the one before the donor), and whether the
// donor's pages stay while burned (Tizen's video_tpk_doador_na_queima).
int tbq_host_audio_lista(VideoFaixa *out, int max) {
  int i;
  for (i = 0; i < nAudio && i < max; i++) out[i] = faixaAudio[i];
  return i;
}
int tbq_host_audio_arquivo(void) {
  int a = dv.ativo ? dv.audioAntes : audioAtual;
  return a >= 0 && a < nAudio ? a : 0;
}
int tbq_host_doador_na_queima(void) { return TB_DOADOR_HLS && doa_disponivel() && mDoadorAbrir != NULL; }
#endif

void video_bombear(void) {
  som_passo();   // Legacy+: equalizador/reforco mudados durante a reproducao
  double pos = video_pos();
  int rate = video_taxa_efetiva();
  if (!prontoLoad && rate != 100) atomic_store_explicit(&partidaGeracao, 0u, memory_order_release);
  int eraRecarga = recarregarPausa >= 0;
  if (tbqSegura >= 0 && (!ativo || falhou || (prontoLoad && (tocando || posMs > 0)))) tbqSegura = -1;
  { TbqVista v;
    v.ativo = ativo && !falhou && !terminou; v.pronto = video_pronto(); v.tocando = tocando;
    v.permitido = reconPermitida; v.trailer = !playerSessao || liveProgressoValido;
    v.pos = pos; v.dur = video_duracao();
    tbq_bombear(&v); }
#ifdef NV_ASS_LIBASS
  sondaMkv(pos);
  relogioRapido();
#endif
  if (recarregarPausa >= 0) {
    if (falhou || terminou || !video_ativo()) recarregarPausa = -1;
    else if (prontoLoad && !erroPendente() && !recon.pendente) {
      // Cascas antigas podem recusar a posicao de abertura. Nesse caso a
      // mesma sessao recebe o seek, inclusive se a pessoa estava pausada.
      if (recarregarPosMs > 0 && video_retomada_inicial_estado() < 0)
        kInt(mBuscar, NV_PLAYER_MS(recarregarPosMs));
      if (recarregarPausa) video_pausar(1);
      recarregarPausa = -1;
    }
  }
  if (mVelocidade && video_ativo() && prontoLoad && velEnviada != rate) {
    velEnviada = rate;
    kInt(mVelocidade, velEnviada);
    // So "enviado": o setPlaybackSpeed nao recusa nada, e quem prova que andou
    // e o medidor do player (VelMedidor), pela posicao contra o relogio.
    vel_log(velEnviada, "enviado ao ExoPlayer");
  }
  if (mQualidadeMax && ativo && prontoLoad && qualEnviada != qualMaxPedida) {
    qualEnviada = qualMaxPedida;
    kInt(mQualidadeMax, qualEnviada);
  }
  if (prontoLoad && pos > 0.5) reconIniciou = 1;
  if (prontoLoad && reconBuscarMs < 0) nv_recon_progresso(&recon, pos);
  { static Uint32 correDesde;   // ha quanto tempo a imagem corre sem parar
    Uint32 ag = SDL_GetTicks();
    if (!prontoLoad || !tocando || bufferando || reconBuscarMs >= 0) correDesde = 0;
    else if (!correDesde) correDesde = ag ? ag : 1u;
    else nv_recon_tocou(&recon, ag - correDesde); }
  // O seek do recarregar sai com o player ja tocando.
  if (reconBuscarMs >= 0 && prontoLoad &&
      (video_retomada_inicial_estado() != 0 || tocando || reconPausado)) {
    if (video_retomada_inicial_estado() != 1) kInt(mBuscar, NV_PLAYER_MS(reconBuscarMs));
    printf("[video] reconexao: retomado em %ds\n", reconBuscarMs / 1000);
    fflush(stdout);
    reconBuscarMs = -1;
  }
  if (!falhou && (!prontoLoad || reconBuscarMs >= 0 || (!pausaPedida && bufferando)) &&
      nv_recon_expirou(&recon, SDL_GetTicks())) {
    if (erroPublicarAtual(2002, 0, "2002 player error: recovery timeout"))
      farolprod_erro(FP_ANDROID, "2002 player error: recovery timeout", 2002, 0);
  }
  // A silent VOD stall also needs recovery when Media3 never emits an error.
  if (!falhou && reconPermitida && reconIniciou && !pausaPedida && !nv_recon_ativa(&recon) &&
      bufferando && SDL_GetTicks() - bufferDesde >= NV_RECON_PRAZO_MS) {
    if (erroPublicarAtual(2002, 0, "2002 player error: stalled download"))
      farolprod_erro(FP_ANDROID, "2002 player error: stalled download", 2002, 0);
  }
#ifdef NV_AND_DOADOR
  // An error with the donor merged, before it played or in the audio
  // renderer: without the donor, reopened where it is (Tizen: before the
  // first frame the donor gets the blame, doadorSemComecar).
  if (erroPendente()) (void)doadorErroPlayer();
#endif
  // An error (or stall) on TorBox's burned stream: back to the original.
  if (tbq_ativo()) {
    int cod;
    char txt[64];
    if (erroTomar(&cod, txt, sizeof txt)) { nv_recon_zerar(&recon); (void)tbq_erro_player(cod); }
  }
  {
    int cod;
    char txt[64];
    if (erroTomar(&cod, txt, sizeof txt)) {
#if NV_QUALIDADE_ADAPTAVEL
      if (qa_ativa() && qa_erro_menor(rede_saude_offline())) goto fimErro;
#endif
      int antes = recon.tentativa;
      int rede = erroDeRede(cod);
      // Uma recusa sincrona de reabertura na reconexao ativa ja consumiu o
      // prazo e deixou falhou=1 antes de publicar -1; uma falha terminal
      // encerra a reconexao (esgotou=1 ou tentativa=0) e bloqueia rede tardia.
      if ((!falhou || (nv_recon_ativa(&recon) && !recon.pendente)) &&
          !(xtream_url_limitada(urlAtual) && (cod == 403 || cod == 458 || cod == 509)) &&
          reconPermitida && urlAtual[0] && (reconIniciou || recon.tentativa) &&
          nv_recon_erro(&recon, rede, SDL_GetTicks(),
                        eraRecarga ? recarregarPosMs / 1000.0 : pos)) {
        if (!antes && !eraRecarga) {
          reconAudio = listaDoador ? audioProprio : audioAtual; reconLeg = legAtual;
          reconPausado = pausaPedida;
        }
        if (recon.tentativa != antes) {
          farolprod_recon(FP_ANDROID, txt, cod, recon.tentativa,
                          nv_recon_espera_ms(recon.tentativa));
          printf("[video] conexao caiu (%d): tentativa %d/%d, espera %us\n",
                 cod, recon.tentativa, NV_RECON_MAX,
                 nv_recon_espera_ms(recon.tentativa) / 1000u);
          fflush(stdout);
        }
        falhou = 0;
        bufferando = 0;
      } else {
        if (recon.esgotou) { printf("[video] reconexao: desistiu depois de %d tentativas\n", NV_RECON_MAX); fflush(stdout); }
        if (recon.tentativa) recon.esgotou = 1;
        falhou = 1;
      }
    }
#if NV_QUALIDADE_ADAPTAVEL
  fimErro: ;
#endif
  }
  outraBombear(pos);
#if NV_QUALIDADE_ADAPTAVEL
  qaBombear(pos);
#endif
  if (falhou) recarregarPausa = -1;
  if (nv_recon_vencida(&recon, SDL_GetTicks())) {
    printf("[video] reconectando: alvo %.0fs, tentativa %d\n", recon.alvo, recon.tentativa);
    fflush(stdout);
    reconFaixasPend = 1;
    reconBuscarMs = recarregarPausa < 0 && recon.alvo > 1.0 ? (int)(recon.alvo * 1000.0) : -1;
    if (!abrirSessao(recarregarPausa >= 0 ? recarregarPosMs :
                     (int)(recon.alvo * 1000.0), 0))
      erroPublicarAtual(-1, 0, NULL);
    else if (recarregarPausa > 0) video_pausar(1);
    else if (recarregarPausa < 0 && reconPausado) {
      // abrirSessao nasce tocando. Enfileirar pause logo depois da abertura
      // conserva o estado de um seek feito pausado; o seek de retomada acima
      // aceita prontoLoad mesmo sem EV_TOCANDO.
      pausaPedida = 1; pausaVista = 0;
      kInt(mPausar, 1);
    }
  }
#ifdef NV_AND_DOADOR
  NV_PASSO("video: doaBombearTudo"); doaBombearTudo();
#endif
}
// O proximo video_parar solta o decoder so depois da animacao (o trailer da
// Home e da pagina do titulo, trailer.c): solto na hora ele segura a GPU por
// um quadro de ~200 ms na TCL, no comeco do movimento de quem o fechou.
static int soltarDepois;
void video_android_soltar_depois(int sim) { soltarDepois = sim; }
void video_parar(void) {
  int estavaAtivo = 0, depois = soltarDepois;
#if NV_QUALIDADE_ADAPTAVEL
  qa_abrir(NULL, NULL, NULL);
  qaReabrindo = -1;
#endif
  atomic_store_explicit(&partidaGeracao, 0u, memory_order_release);
  soltarDepois = 0;
#ifdef NV_AND_DOADOR
  doaNovaFonte("playback stopped");   // before tbq_tocar: a burned donor closes as the picture does
#endif
  novaRetomada(-1, 0, &estavaAtivo);
  tbq_tocar(); tbqSegura = -1;
  capmkv_zerar();   // fio de capitulos em voo nao alimenta o proximo titulo
  amostraZerar();
  nv_recon_zerar(&recon);
  reconFaixasPend = 0; reconBuscarMs = -1; reconPausado = 0;
  recarregarPausa = -1;
  doadorFechar();
  if (estavaAtivo) {
    // Troca de episodio: o consumidor ja destacou o proximo buffer. Soltar
    // o decoder atual nao pode cancelar esse preparo nem o token da abertura.
    JNIEnv *env = ambiente();
    if (preparoAdotar && env && mPararMantendoPreparo)
      kInt(mPararMantendoPreparo, (int)preparoAdotar);
    else { preparoAdotar = 0; kSemArg(depois && mPararDepois ? mPararDepois : mParar); }
  }
  prontoLoad = primeiroQuadro = tocando = 0; superficieEstavel = 0;
  pausaPedida = pausaVista = 0;
  // A faixa e a fala embutidas eram desta sessao: o proximo titulo nao herda
  // a legenda ligada nem a fala em vigor (o "O que eu perdi?" anotaria).
  legAtual = -1;
  if (travaLeg) { SDL_LockMutex(travaLeg); legTexto[0] = 0; legAte = 0; SDL_UnlockMutex(travaLeg); }
  tex_pressao_reproducao(0);
}
void video_pausar(int p) {
  pausaVista = 0; pausaPedida = p ? 1 : 0;
  if (nv_recon_ativa(&recon)) reconPausado = pausaPedida;
  if (recarregarPausa >= 0) recarregarPausa = pausaPedida;
  kInt(mPausar, pausaPedida);
}
int video_pausa_confirmada(void) {
  return pausaPedida && pausaVista && !tocando && video_ativo() && prontoLoad && primeiroQuadro &&
         !falhou && !terminou && !video_reconectando();
}

void video_volume(int pct) { kInt(mVolume, pct); }
void video_so_som(int liga) { if (mSoSom) kInt(mSoSom, liga ? 1 : 0); }
int video_mudo(void) {
  JNIEnv *env = ambiente();
  int r;
  if (!env || !mMudo) return -1;
  r = (*env)->CallStaticIntMethod(env, gCls, mMudo);
  if ((*env)->ExceptionCheck(env)) { fimChamada(env); return -1; }
  return r;
}
void video_buscar(double s) {
  pthread_mutex_lock(&travaRetomada);
  // Ticks already queued before the seek still read the old place (seekvelho.h).
  if (!liveProgressoValido) nv_seekvelho_armar(&seekVelho, posNativoMs / 1000.0, s, SDL_GetTicks());
  pthread_mutex_unlock(&travaRetomada);
  posMs = (int)(s * 1000.0);   // a barra nao pode voltar enquanto o seek corre
  amostraZerar();              // a leitura antes do seek nao e de onde o player vai
  acaoMs = SDL_GetTicks();
  // A fala em vigor era da posicao de antes: nao vale no instante novo (o
  // Kotlin tambem descarta os cues adiados, NvPlayer.buscar).
  if (travaLeg) { SDL_LockMutex(travaLeg); legTexto[0] = 0; legAte = 0; SDL_UnlockMutex(travaLeg); }
#if NV_QUALIDADE_ADAPTAVEL
  if (qa_buscou(posMs / 1000.0)) return;
#endif
  kInt(mBuscar, NV_PLAYER_MS(posMs));
  terminou = 0;
}
// `encaixa` = 1: o quadro ENCAIXA no retangulo mantendo a proporcao (tarja),
// que e o que o plano de video da LG e o LetterBox da Samsung fazem com uma
// janela lisa — o nucleo conta com isso (trailer "Original", janela antes do
// videoInfo). 0: o retangulo e exato, ja calculado com a proporcao (recorte).
// ULTIMA JANELA ENTREGUE (dedupe). O nucleo manda o retangulo de novo quando
// dois modos de aspecto coincidem no mesmo filme — Ajustar largura e Original
// num 2.39:1, por exemplo — e a cada releitura do videoInfo; o log da TCL
// (11/10) mostrou "1920x1037" pedido duas vezes seguidas. O Kotlin nao faria
// nada com o repetido (layout identico) e o dvtrace enchia de "changed" sem
// mudanca. O reaplicar do trailer chama janelaKt DIRETO, fora do dedupe: ele
// existe justamente para reenviar. abrirSessao zera — a SurfaceView de cada
// abertura comeca sem janela nenhuma e precisa receber ate o retangulo igual.
static void janelaKt(int x, int y, int w, int h, int encaixa) {
  JNIEnv *env = ambiente();
  if (!env) return;   // sem JNI nao ha entrega: o dedupe so lembra do que chegou
  envX = x; envY = y; envW = w; envH = h; envEnc = encaixa; temEnv = 1;
  (*env)->CallStaticVoidMethod(env, gCls, mJanela, (jint)x, (jint)y, (jint)w, (jint)h, (jint)encaixa);
  fimChamada(env);
}
static void janelaSeMudou(int x, int y, int w, int h, int encaixa) {
  if (temEnv && x == envX && y == envY && w == envW && h == envH && encaixa == envEnc) return;
  janelaKt(x, y, w, h, encaixa);
}
int video_janela_pronta(void) {
  JNIEnv *env = ambiente();
  if (!env || !temEnv || !mJanelaPronta) return 0;
  int pronta = (*env)->CallStaticBooleanMethod(env, gCls, mJanelaPronta);
  fimChamada(env);
  return pronta;
}
void video_janela(int x, int y, int w, int h) { prevista = 0; janelaSeMudou(x, y, w, h, 1); }

// RECORTE DE FONTE PELO RETANGULO DE DESTINO AMPLIADO. Mesma conta do ROI do
// .tpk (video_tpk.c, #178): desenhar o recorte (sx,sy,sw,sh) dentro de
// (dx,dy,dw,dh) e o MESMO que desenhar o quadro INTEIRO num retangulo maior,
// deslocado para o pedaco desejado cair sobre o destino:
//   escala = dw/sw, dh/sh;  W,H = quadro * escala;  X,Y = d - s * escala.
// Aqui o retangulo pode sair da tela e ter origem negativa: o Kotlin aplica por
// layout na SurfaceView e o pai recorta o excedente, sem a restricao do Tizen.
static int ultX, ultY, ultW, ultH, temUlt;
void video_janela_fonte(int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh) {
  double qw = largura, qh = altura;
  int inteiro;
  NvJanela j;

  // Sem as dimensoes do quadro nao ha recorte a calcular: janela lisa (encaixa).
  if (qw < 2.0 || qh < 2.0 || sw <= 0 || sh <= 0) { temUlt = 0; video_janela(dx, dy, dw, dh); return; }
  // Quadro INTEIRO num destino que o chamador ja calculou (Original encaixado,
  // Esticar, Encaixar altura): o destino e EXATO, nao se encaixa de novo —
  // senao Esticar virava Original.
  inteiro = sx <= 0 && sy <= 0 && sw >= (int)qw && sh >= (int)qh;
  j = nv_janela_recorte(qw, qh, sx, sy, sw, sh, dx, dy, dw, dh);
  // A SUPERFICIE JA NASCEU ASSIM (video_janela_prevista): por alguns pixels de
  // arredondamento nao se troca a janela, que na TCL recria a superficie.
  if (prevista && temEnv && !envEnc && nv_janela_serve((NvJanela){ envX, envY, envW, envH }, j))
    j = (NvJanela){ envX, envY, envW, envH };
  else prevista = 0;
  if (inteiro) { temUlt = 0; janelaSeMudou(j.x, j.y, j.w, j.h, 0); return; }

  // O chamador repete a mesma janela todo quadro (preview do guia, multiview):
  // logar so a mudanca — o logcat da TV afogava (~30 linhas/s) sem informacao.
  { static int lSx = -1, lSy, lSw, lSh, lX, lY, lW, lH;
    if (sx != lSx || sy != lSy || sw != lSw || sh != lSh || j.x != lX || j.y != lY || j.w != lW || j.h != lH) {
      lSx = sx; lSy = sy; lSw = sw; lSh = sh; lX = j.x; lY = j.y; lW = j.w; lH = j.h;
      printf("[video] android recorte %d,%d %dx%d de %.0fx%.0f -> janela %d,%d %dx%d\n",
             sx, sy, sw, sh, qw, qh, j.x, j.y, j.w, j.h);
      fflush(stdout);
    } }
  ultX = j.x; ultY = j.y; ultW = j.w; ultH = j.h; temUlt = 1;
  janelaSeMudou(j.x, j.y, j.w, j.h, 0);
}
// A JANELA FINAL ANTES DO PRIMEIRO QUADRO (trailer.c). Na TCL a superficie fica
// presa na geometria com que nasce, e mudar depois e recriar: o plano de video
// religa e o compositor segura a tela por ~175 ms (medido em 23/12/2026, a cada
// trailer com zoom). `qw`x`qh` e o quadro que se espera; se o video vier noutra
// proporcao, video_janela_fonte corrige como antes.
void video_janela_prevista(int qw, int qh, int sx, int sy, int sw, int sh, int dx, int dy, int dw, int dh) {
  NvJanela j;
  if (qw < 2 || qh < 2 || sw <= 0 || sh <= 0) { video_janela(dx, dy, dw, dh); return; }
  j = nv_janela_recorte(qw, qh, sx, sy, sw, sh, dx, dy, dw, dh);
  temUlt = 0; prevista = 1;
  janelaSeMudou(j.x, j.y, j.w, j.h, 0);
}
int  video_recorte_fonte(void) { return 1; }
void video_recorte_reaplicar(void) { if (temUlt) janelaKt(ultX, ultY, ultW, ultH, 0); }
// O Kotlin escala 1920x1080 de layout para a camada real; nada a fazer aqui.
void video_escala_definir(int sw, int sh) { (void)sw; (void)sh; }

const char *video_url_atual(void) { return urlAtual; }
double video_pos(void) {
  if (tbqSegura >= 0) return tbqSegura;   // a burn-in switch still landing
  // Reopening clears native position until READY; never publish zero as the
  // resume point to the source-renewal worker during that interval.
  if (recon.tentativa && (!prontoLoad || reconBuscarMs >= 0 || recon.esgotou)) return recon.alvo;
#if NV_QUALIDADE_ADAPTAVEL
  if (!prontoLoad && qaReabrindo >= 0) return qaReabrindo;
#endif
  if (!prontoLoad) return 0;
  // O dreno tardio do experimento nao pode deixar o progresso passar de uma
  // duracao conhecida; sem ajuste o valor e o de sempre.
  int atraso = nv_avoffset_obter(&audioAvOffset, audioAtrasoExperimento(), audioAtrasoTunneling());
  // Ao vivo a posicao corre na janela e durMs pode vir positivo — o clamp e
  // so de video sob demanda; ao vivo passa duracao zero (sem efeito).
  return nv_avoffset_progresso(posMs, sessaoAoVivo ? 0 : durMs, atraso) / 1000.0;
}
double video_pos_amostra(Uint64 *t) {
  double p;
  pthread_mutex_lock(&travaAmostra);
  p = prontoLoad ? posAmostraMs / 1000.0 : 0;
  if (t) *t = posAmostraEm;
  pthread_mutex_unlock(&travaAmostra);
  return p;
}
double video_duracao(void) { return durMs / 1000.0; }
// Capitulos do MKV lidos por um fio lateral (capmkv.c, 203-capitulos).
double video_creditos(void) { return capmkv_creditos(video_duracao()); }
double video_creditos_nomeado(void) { return capmkv_creditos_nomeado(); }
double video_creditos_ultimo(double dur) { return capmkv_creditos_ultimo(dur); }
int video_live_progresso(double *pos, double *fim) {
  int valido;
  pthread_mutex_lock(&travaRetomada);
  valido = ativo && liveProgressoValido;
  if (valido) {
    *pos = livePosMs / 1000.0;
    *fim = liveBufferValido ? liveBufferFimMs / 1000.0 : 0.0;
  }
  pthread_mutex_unlock(&travaRetomada);
  return valido;
}
double video_buffer_fim(void) {
  double pos, fim;
  /* Live only: preserve the existing VOD/subtitle preparation policy. */
  return video_live_progresso(&pos, &fim) && fim > 0.0 ? fim : 0.0;
}
unsigned video_live_segmento_ms(void) {
  unsigned ms;
  pthread_mutex_lock(&travaRetomada);
  ms = ativo ? liveSegmentoMs : 0;
  pthread_mutex_unlock(&travaRetomada);
  return ms;
}
int video_recuperando_live(void) {
  int recuperando;
  pthread_mutex_lock(&travaRetomada);
  recuperando = ativo && liveRecuperandoAte && (Sint32)(liveRecuperandoAte - SDL_GetTicks()) > 0;
  pthread_mutex_unlock(&travaRetomada);
  return recuperando;
}
unsigned video_bufferando_ms(void) {
  // Esperando para reconectar: o watchdog (app.c) nao troca de fonte.
  if (nv_recon_ativa(&recon)) return 0;
  return bufferando ? SDL_GetTicks() - bufferDesde : 0;
}
void video_definir_dv(int dv) { (void)dv; }
void video_definir_cabecalhos(const char *c) { snprintf(cabecalhos, sizeof cabecalhos, "%s", c ? c : ""); }
const char *video_cabecalhos(void) { return cabecalhos; }
void video_definir_mp4(int m) { (void)m; }
int  video_tocando(void) { return tocando; }
// 1 SO COM IMAGEM: e o que abre o furo (player_com_video). Fonte sem quadro
// (so audio) cai no prazo de ANDROID_FURO_PRAZO_MS depois de tocar.
int  video_pronto(void) {
  Uint32 desde;
  if (!prontoLoad) return 0;
  if (primeiroQuadro) return 1;
  if (!tocandoVisto || !tocando) return 0;
  desde = tocandoDesde;
  return SDL_GetTicks() - desde >= ANDROID_FURO_PRAZO_MS;
}
int  video_ativo(void) {
  int a;
  pthread_mutex_lock(&travaRetomada);
  a = ativo;
  pthread_mutex_unlock(&travaRetomada);
  return a;
}
int  video_superficie_estavel(void) { return superficieEstavel; }
int  video_quadro_visto(void) { return primeiroQuadro; }
// SOM SEM IMAGEM (dono, 21/12/2026: "as vezes o stream toca so o audio"; sair
// do app e abrir de novo resolvia). video_pronto aceita so audio depois de
// ANDROID_FURO_PRAZO_MS — e o que deixa uma radio tocar — entao um link de
// video cujo quadro nunca vem parecia tocando. Aqui so conta a fonte que TEM
// faixa de video (EV_FAIXA_VIDEO; a radio nao tem): 4 s com a faixa sem
// decoder nesta TV, 10 s com ela escolhida e nenhum quadro. O app trata como
// fonte que falhou (o proximo link entra, como numa queda).
#define SOM_SEM_IMAGEM_SEL_MS 10000u
#define SOM_SEM_IMAGEM_SEM_DEC_MS 4000u
int  video_som_sem_imagem(void) {
  Uint32 desde = tocandoDesde;
  if (!ativo || !prontoLoad || primeiroQuadro || !faixaVideo || !tocando || !desde) return 0;
  return SDL_GetTicks() - desde >= (faixaVideo >= 2 ? SOM_SEM_IMAGEM_SEL_MS : SOM_SEM_IMAGEM_SEM_DEC_MS);
}
// ALEM DO DECODER DESTA TV (fix C, Globe 21/12/2026): o Android diz que o
// decoder nao da conta da faixa escolhida (1080p@60 AVC no SEI-120G: NoSupport
// sizeAndRate) e o Media3 toca assim mesmo, perdendo a maior parte dos quadros.
int  video_alem_da_tv(void) { return ativo && faixaVideo == 3; }
// QUADROS PERDIDOS DEMAIS: mais de 30% dos quadros descartados numa janela de
// 10 s (com pelo menos 60 quadros nela). Totais de nativeStats, 1x/s.
#define PERDA_JANELA_MS 10000u
int  video_perdendo_quadros(void) {
  static long long q0 = -1, p0;
  static Uint32 t0;
  static unsigned ses;
  long long q, p;
  Uint32 agora = SDL_GetTicks();
  if (!ativo || !primeiroQuadro) { q0 = -1; return 0; }
  pthread_mutex_lock(&travaStats);
  q = statsValido ? statsAndroid.quadros : -1;
  p = statsValido ? statsAndroid.quadrosPerdidos : -1;
  pthread_mutex_unlock(&travaStats);
  if (q < 0 || p < 0) { q0 = -1; return 0; }
  if (ses != sessao || q0 < 0 || q < q0 || p < p0) { ses = sessao; q0 = q; p0 = p; t0 = agora; return 0; }
  if (agora - t0 < PERDA_JANELA_MS) return 0;
  { long long dq = q - q0, dp = p - p0;
    q0 = q; p0 = p; t0 = agora;
    return dq >= 60 && dp * 100 > dq * 30; }
}
// IMAGEM CONGELADA COM O SOM ANDANDO (Globe, 21/12/2026: um link DaddyLive 720p
// ficou ~1 min no quadro 113 com 7-24 s no buffer, o player alternando entre
// tocando e carregando). video_som_sem_imagem nao pega: o primeiro quadro veio.
// Conta: o total de quadros do decoder (nativeStats, 1x/s) parado por 15 s
// enquanto a posicao andou 3 s ou mais (o som seguiu; no Globe ele andava aos trancos). Pausa e buffering de
// verdade nao andam a posicao, entao nao contam. Chamada a cada quadro pelo
// vigia do app (estado proprio, zerado a cada sessao).
#define IMAGEM_PARADA_MS 15000u
int  video_imagem_parada(void) {
  static long long ult = -1;
  static Uint32 desde;
  static double posDesde;
  static unsigned ses;
  long long q;
  double pos;
  Uint32 agora = SDL_GetTicks();
  if (!ativo || !primeiroQuadro) { ult = -1; return 0; }
  pthread_mutex_lock(&travaStats);
  q = statsValido ? statsAndroid.quadros : -1;
  pthread_mutex_unlock(&travaStats);
  if (q < 0) { ult = -1; return 0; }
  pos = video_pos();
  if (ses != sessao || ult < 0 || q != ult) { ses = sessao; ult = q; desde = agora; posDesde = pos; return 0; }
  return agora - desde >= IMAGEM_PARADA_MS && pos - posDesde >= 3.0;
}
int  video_falhou(void) { return falhou; }
int  video_audio_nao_suportado(void) { return semDecoderAudio; }
int  video_seek_desistiu(void) { return seekDesistiu; }
int  video_terminou(void) { return terminou; }
// Foco de audio perdido = pausa (NvPlayer); nao ha "outro app com o video".
int  video_conflito_recurso(void) { return conflito; }
const char *video_erro_texto(void) {
  static _Thread_local char copia[64];
  if (!falhou) return "";
  pthread_mutex_lock(&travaRetomada);
  pthread_mutex_lock(&travaErro);
  if (falhou && ativo && consErro.geracao && consErro.geracao == sessao)
    snprintf(copia, sizeof copia, "%s", consErro.txt);
  else
    copia[0] = 0;
  pthread_mutex_unlock(&travaErro);
  pthread_mutex_unlock(&travaRetomada);
  return copia;
}
int video_erro_decoder_codigo(void) {
  int cod = 0;
  if (!falhou) return 0;
  pthread_mutex_lock(&travaRetomada);
  pthread_mutex_lock(&travaErro);
  if (falhou && ativo && consErro.geracao && consErro.geracao == sessao && consErro.isVideo)
    cod = consErro.cod;
  pthread_mutex_unlock(&travaErro);
  pthread_mutex_unlock(&travaRetomada);
  return cod;
}
int video_erro_identificado(void) {
  int id = 0;
  if (!falhou) return 0;
  pthread_mutex_lock(&travaRetomada);
  pthread_mutex_lock(&travaErro);
  id = falhou && ativo && consErro.geracao && consErro.geracao == sessao && consErro.identificado;
  pthread_mutex_unlock(&travaErro);
  pthread_mutex_unlock(&travaRetomada);
  return id;
}
// O codigo do ultimo erro consumido (falha final ou reconexao em espera); 0 nenhum.
int  video_erro_codigo(void) {
  int cod = 0;
  if (!falhou && !recon.pendente) return 0;
  pthread_mutex_lock(&travaRetomada);
  pthread_mutex_lock(&travaErro);
  if (consErro.geracao && consErro.geracao == sessao) cod = consErro.cod;
  pthread_mutex_unlock(&travaErro);
  pthread_mutex_unlock(&travaRetomada);
  return cod;
}
// O Media3 nao da o sinal de decoder anunciado: valem os neutros do .tpk.
int  video_decoder_anunciou(void) { return 1; }

// While burned the menus are the file's tracks (tbqueima.h). While another
// source's audio is merged, the audio menu is its renditions (montarListaDoador),
// on the file's picture and on the burned one alike (Tizen's montarListaQueimada).
int  video_n_audio(void) {
#ifdef NV_AND_DOADOR
  if (doaMenu()) return dv.nR;
#endif
  return tbq_ativo() ? tbq_n_audio() : nAudio;
}
int  video_n_legenda(void) { return tbq_ativo() ? tbq_n_legenda() : nLeg; }
const VideoFaixa *video_audio(int i) {
#ifdef NV_AND_DOADOR
  if (doaMenu()) return i >= 0 && i < dv.nR ? &dv.menu[i] : 0;
#endif
  if (tbq_ativo()) return tbq_audio(i);
  return (i >= 0 && i < nAudio) ? &faixaAudio[i] : 0;
}
const VideoFaixa *video_legenda(int i) { if (tbq_ativo()) return tbq_legenda(i); return (i >= 0 && i < nLeg) ? &faixaLeg[i] : 0; }
int  video_legenda_ordinal_mkv(int i) { const VideoFaixa *f = video_legenda(i); return f ? f->ordinalMkv : -1; }
#ifdef NV_ASS_LIBASS
// Como o .tpk: 2 quando a fonte nao e MKV; 0 enquanto procura ou com o
// cabecalho lido e ainda nao aplicado (proximo video_bombear).
int  video_mkv_sondado(void) {
  if (!urlAtual[0] || mkvNaoMkv) return 2;
  if (mkvEstado == 1 || mkvEstado == 2) return 0;
  if (faixasNovas && mkvN > 0 && nLeg > 0) return 0;
  return 1;
}
void video_sondar_mkv_agora(void) { if (mkvEstado == 1) mkvSondarJa = 1; }
// Match frame rate (NvPlayer.taxaPendente): Media3 never fills Format.frameRate
// for MKV, so the player asks for the video track's DefaultDuration that this
// probe read. >0 fps; 0 still probing; -1 none (not MKV, or no DefaultDuration).
// pedirJa (first frame seen): start the network probe now instead of at 5 s.
JNIEXPORT jfloat JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeFpsContentor(JNIEnv *env, jclass cls, jboolean pedirJa) {
  double fps = 0;
  int i, video = 0;
  (void)env; (void)cls;
  if (!urlAtual[0] || mkvNaoMkv) return -1.0f;
  pthread_mutex_lock(&travaFaixasMkv);
  for (i = 0; i < mkvN; i++)
    if (mkvFx[i].tipo == 1) {
      video = 1;
      if (mkvFx[i].quadroNs > 0) fps = 1e9 / (double)mkvFx[i].quadroNs;
      break;
    }
  pthread_mutex_unlock(&travaFaixasMkv);
  if (fps > 1.0) return (jfloat)fps;
  if (video || mkvEstado == 0 || mkvEstado == 3) return -1.0f;
  if (pedirJa && mkvEstado == 1) mkvSondarJa = 1;
  return 0.0f;
}
#else
// "Nao ha sonda": sem libass (NV_ASS_LIBASS) a sonda de MKV nao serve a nada.
int  video_mkv_sondado(void) { return 2; }
JNIEXPORT jfloat JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeFpsContentor(JNIEnv *env, jclass cls, jboolean pedirJa) {
  (void)env; (void)cls; (void)pedirJa;
  return -1.0f;
}
void video_sondar_mkv_agora(void) {}
#endif
// Ver video.h (relogio da legenda). Incerteza: a chamada JNI e sincrona.
int video_relogio_amostra(double *pos, double *carimbo, double *incerteza, unsigned *seq) {
  int ok;
  if (!ativo || !prontoLoad) return 0;
  pthread_mutex_lock(&travaRelogio);
  ok = amostra.valido;
  if (ok) { *pos = amostra.pos; *carimbo = amostra.carimbo; *incerteza = 0.002; *seq = amostra.seq; }
  pthread_mutex_unlock(&travaRelogio);
  return ok;
}
// Leituras para o "[ass] 10s tv" (assrender.c): quantas posicoes chegaram
// desde a ultima chamada. Nao ha consulta lenta nem leitura descartada aqui.
void video_ass_leituras(int *n, int *fora, long *somaMs, int *maxMs) {
  pthread_mutex_lock(&travaRelogio);
  *n = leituras.n; leituras.n = 0;
  pthread_mutex_unlock(&travaRelogio);
  *fora = 0; *somaMs = 0; *maxMs = 0;
}
int  video_audio_atual(void) {
#ifdef NV_AND_DOADOR
  if (doaMenu()) return dv.sel;
#endif
  return tbq_ativo() ? tbq_audio_atual() : audioAtual;
}
int  video_legenda_atual(void) { return tbq_ativo() ? -1 : legAtual; }
void video_escolher_audio(int i) {
#ifdef NV_AND_DOADOR
  if (doaMenu()) { doadorEscolherMenu(i); return; }   // a rendition: the engine picks it (doa_definir_audio)
#endif
  if (tbq_escolher_audio(i) || tbq_ativo()) return;   // burned: another TorBox stream
  if (i < 0 || i >= nAudio) return;
#if NV_QUALIDADE_ADAPTAVEL
  // So o original tem as outras faixas: volta a ele com a escolha.
  if (qa_ativa()) { if (i != audioAtual) qa_voltar(i, legAtual); return; }
#endif
  audioAtual = i;
  publicarFaixaAtraso();
  acaoMs = SDL_GetTicks();   // the switch rebuffers: not a network stall
  // The rows are the other file's tracks: this title's choice and the series'.
  if (listaDoador) {
    AudioExtFaixa f;
    memset(&f, 0, sizeof f);
    f.stream = faixaAudio[i].numero; f.canais = faixaAudio[i].canais;
    snprintf(f.codec, sizeof f.codec, "%.23s", faixaAudio[i].codec);
    snprintf(f.idioma, sizeof f.idioma, "%s", faixaAudio[i].idioma);
    snprintf(f.titulo, sizeof f.titulo, "%.63s", faixaAudio[i].nome);
    audioext_definir_faixa(f.stream);
    audioext_lembrar_faixa_serie(&f);
    kEscolher(4, i);   // by its place in the list, like the file's own
    return;
  }
  {
    JNIEnv *env = ambiente();
    if (!env) return;
    (*env)->CallStaticVoidMethod(env, gCls, mEscolher, (jint)0, (jint)faixaAudio[i].numero);
    fimChamada(env);
  }
}
// THE FILE'S OWN AUDIO TRACKS for the language page (owner 18/11; faixas.c
// under NV_DOADOR): whatever plays, the file's tracks as Media3 lists them
// without the donor's (nativeFaixasFim keeps those apart), or, while burned,
// the file's tracks taken at the switch (tbqueima.c).
int video_audio_arquivo(VideoFaixa *out, int max) {
  int n, i;
  if (!out || max <= 0) return 0;
  if (tbq_ativo()) {
    n = tbq_n_audio();
    for (i = 0; i < n && i < max; i++) out[i] = *tbq_audio(i);
    return i;
  }
  n = nAudio;
  for (i = 0; i < n && i < max; i++) out[i] = faixaAudio[i];
  return i;
}
// Which of them plays: -1 while another source's audio plays.
int video_audio_arquivo_atual(void) {
#ifdef NV_AND_DOADOR
  if (dv.ativo) return -1;
#endif
  if (tbq_ativo()) return tbq_audio_atual();
  return audioAtual >= 0 && audioAtual < nAudio ? audioAtual : -1;
}
// Picks track `i` of video_audio_arquivo. While another source's audio plays
// its session closes (its connection goes back to the debrid) and the file's
// own track plays in place (Media3 still has it: no reopen); on TorBox's
// burned picture, TorBox's stream with that audio.
void video_escolher_audio_arquivo(int i) {
#ifdef NV_AND_DOADOR
  static VideoFaixa a[MAX_FAIXAS];
  int n;
  double p;
  if (dv.ativo) {
    n = video_audio_arquivo(a, MAX_FAIXAS);
    if (i < 0 || i >= n) return;
    p = video_pos();
    if (dv.tb) {
      printf("[doador] back to this file's own audio at %.1f s on the burned picture: %s (picked on the language page)\n", p, a[i].rotulo);
      fflush(stdout);
      audioext_limpar();
      extPedidoVisto = audioext_pedido_geracao(); extReabrirPend = 0;
      tbDoaFechar(0);
      (void)tbq_escolher_audio(i);   // another burned stream when it is not the one TorBox plays
      return;
    }
    printf("[doador] back to this file's own audio at %.1f s: %s (picked on the language page; the other source's session closes)\n",
           p, a[i].rotulo);
    fflush(stdout);
    audioext_limpar();
    extPedidoVisto = audioext_pedido_geracao(); extReabrirPend = 0;
    doadorFecharSessao();
    doaVoltarArquivo(i);
    return;
  }
#endif
  video_escolher_audio(i);   // no donor: the same list as the menu's
}
void video_escolher_legenda(int i) {
  // TorBox's burned stream has no subtitle tracks: nothing goes to the player.
  if (tbq_ativo()) { legAtual = -1; return; }
  if (i >= nLeg) return;
#if NV_QUALIDADE_ADAPTAVEL
  if (qa_ativa()) { if (i >= 0) qa_voltar(audioAtual, i); return; }
#endif
  legAtual = i;
  if (travaLeg) { SDL_LockMutex(travaLeg); legTexto[0] = 0; legAte = 0; SDL_UnlockMutex(travaLeg); }
  {
    JNIEnv *env = ambiente();
    if (!env) return;
    // -1 desliga a legenda no Kotlin.
    (*env)->CallStaticVoidMethod(env, gCls, mEscolher, (jint)1, (jint)(i >= 0 ? faixaLeg[i].numero : -1));
    fimChamada(env);
  }
}
int  video_legenda_nativa(char *d, int t) {
  if (!d || t < 2) return 0;
  d[0] = 0;
  if (!video_ativo() || legAtual < 0 || !travaLeg) return 0;
  SDL_LockMutex(travaLeg);
  if (legTexto[0] && (Sint32)(legAte - SDL_GetTicks()) > 0) snprintf(d, (size_t)t, "%s", legTexto);
  SDL_UnlockMutex(travaLeg);
  return d[0] != 0;
}
void video_legenda_externa(const char *u) { (void)u; }
// O atraso do estilo vale para a embutida: o Kotlin guarda e adia os cues
// (so atraso positivo; adiantar um cue que ainda nao chegou nao da).
void video_legenda_estilo(const VideoLegendaEstilo *e) {
  static int ultAtraso = 0x7fffffff;
  if (!e || e->atrasoMs == ultAtraso) return;
  ultAtraso = e->atrasoMs;
  {
    JNIEnv *env = ambiente();
    if (!env) return;
    (*env)->CallStaticVoidMethod(env, gCls, mEscolher, (jint)2, (jint)e->atrasoMs);
    fimChamada(env);
  }
}
int  video_tem_atmos(void) { return atmosAtual; }
int  video_tem_dolby_vision(void) { return dvAtual; }
const char *video_hdr(void) { return (const char *)hdrAtual; }
int  video_largura(void) { return largura; }
int  video_altura(void) { return altura; }
int  video_pode_forcar_sdr(void) { return 0; }
int  video_velocidade_suportada(void) { return mVelocidade != NULL && !velRecusada; }
void video_velocidade(int c) {
  if (!velRecusada) velPedida = (c <= 0 || c > 400) ? 100 : c;
  if (velPedida != 100) atomic_store_explicit(&partidaGeracao, 0u, memory_order_release);
}
int  video_velocidade_atual(void) { return velRecusada ? 100 : velPedida; }
void video_velocidade_recusada(void) { velRecusada = 1; velPedida = 100; }   // o bombear manda o 100
// The Android bridge decodes to PCM at non-normal speeds, restoring encoded
// output eligibility at 1x. VelMedidor still verifies the actual media clock.
int  video_velocidade_bloqueada(void) { return 0; }
int  video_qualidade_suportada(void) { return mQualidadeMax != NULL; }
void video_qualidade_max(int h) {
  qualMaxPedida = h > 0 ? h : 0;
  if (mQualidadeMax && ativo && prontoLoad) { qualEnviada = qualMaxPedida; kInt(mQualidadeMax, qualEnviada); }
}
int  video_qualidade_max_atual(void) { return qualMaxPedida; }

// Experimental player audio offset. Media3 has no player-level bitstream/PCM
// delay API; the video renderer reads this value and shifts only its frame
// release comparison. Playback position/progress and audio samples/bitstream
// are not rewritten. Positive values present video earlier, which sounds like
// delaying audio; zero is the exact original comparison. The Android build
// turns it on by default (nuvio.audioDelayExperiment=0 compiles it inert) and
// it is available only after a normal PCM AudioTrack is confirmed. Unknown
// output, bitstream, offload and tunneling suspend the value because those
// paths are outside the validated path; the request comes back with PCM and is
// faixas.c restores the local request for the current profile, title and track.
#ifndef NV_ANDROID_AUDIO_DELAY_EXPERIMENT
#define NV_ANDROID_AUDIO_DELAY_EXPERIMENT 0
#endif
// playerSessao: a trailer opens in this same player after the title closes and
// must not inherit the title's delay.
static int audioAtrasoExperimento(void) { return NV_ANDROID_AUDIO_DELAY_EXPERIMENT && playerSessao; }
static int audioAtrasoTunneling(void) { return audioAtrasoExperimento() ? ajustes_tunneling() : 0; }
static int audioAtrasoDisponivel(void) {
  return nv_avoffset_disponivel(&audioAvOffset, audioAtrasoExperimento(), audioAtrasoTunneling());
}
int  video_audio_atraso_suportado(void) { return audioAtrasoDisponivel(); }
int  video_audio_atraso_obter(void) {
  return nv_avoffset_obter(&audioAvOffset, audioAtrasoExperimento(), audioAtrasoTunneling());
}
void video_audio_atraso_definir(int ms) {
  int antigo = nv_avoffset_obter(&audioAvOffset, audioAtrasoExperimento(), audioAtrasoTunneling());
  nv_avoffset_definir(&audioAvOffset, NV_ANDROID_AUDIO_DELAY_EXPERIMENT, ms, VIDEO_AUDIO_ATRASO_MAX_MS);
  ms = nv_avoffset_obter(&audioAvOffset, audioAtrasoExperimento(), audioAtrasoTunneling());
  if (antigo != ms) {
    printf("[video] android atraso audio=%d ms\n", ms);
    fflush(stdout);
  }
}
JNIEXPORT jint JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioAtrasoMs(JNIEnv *env, jclass cls) {
  (void)env; (void)cls;
  return nv_avoffset_obter(&audioAvOffset, audioAtrasoExperimento(), audioAtrasoTunneling());
}
// Saída de som (SaidaSom.kt): o que está ligado e por onde o áudio sai. Os
// nomes dos aparelhos não vão para o log.
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSaidaRota(JNIEnv *env, jclass cls, jint tipo) {
  (void)env; (void)cls;
  som_rota_definir((int)tipo);
}
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSaidas(JNIEnv *env, jclass cls,
    jintArray tipos, jobjectArray nomes, jint rota) {
  (void)cls;
  int t[SOM_SAIDAS_MAX * 2];
  char txt[SOM_SAIDAS_MAX * 2][96];
  const char *p[SOM_SAIDAS_MAX * 2];
  jint bruto[SOM_SAIDAS_MAX * 2];
  int n = tipos ? (int)(*env)->GetArrayLength(env, tipos) : 0;
  if (n > SOM_SAIDAS_MAX * 2) n = SOM_SAIDAS_MAX * 2;
  if (n > 0) (*env)->GetIntArrayRegion(env, tipos, 0, n, bruto);
  for (int i = 0; i < n; i++) {
    jstring js = nomes ? (jstring)(*env)->GetObjectArrayElement(env, nomes, i) : NULL;
    const char *c = js ? (*env)->GetStringUTFChars(env, js, NULL) : NULL;
    t[i] = (int)bruto[i];
    snprintf(txt[i], sizeof txt[i], "%s", c ? c : "");
    p[i] = txt[i];
    if (c) (*env)->ReleaseStringUTFChars(env, js, c);
    if (js) (*env)->DeleteLocalRef(env, js);
  }
  som_lista_definir(t, p, n, (int)rota);
}
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSaidaReset(JNIEnv *env, jclass cls, jint geracao) {
  (void)env; (void)cls;
  nv_avoffset_reset(&audioAvOffset, (int)geracao);
}
JNIEXPORT void JNICALL Java_space_nuvio_nativelegacy_NvPlayer_nativeAudioSaidaModo(JNIEnv *env, jclass cls,
    jint geracao, jboolean pcmSaida, jboolean offload, jboolean tunneling) {
  (void)env; (void)cls;
  nv_avoffset_saida(&audioAvOffset, (int)geracao, pcmSaida != JNI_FALSE, offload != JNI_FALSE, tunneling != JNI_FALSE);
}

void video_forcar_sdr(void) {}
void video_encerrar(void) { video_parar(); }
#endif
