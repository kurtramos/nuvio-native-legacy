package space.nuvio.nativelegacy

import android.app.Activity
import android.app.ActivityManager
import android.content.Context
import android.media.MediaCodecList
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.util.Log
import android.view.Gravity
import android.view.SurfaceView
import android.view.View
import android.widget.FrameLayout
import androidx.media3.common.AudioAttributes
import androidx.media3.common.C
import androidx.media3.common.MediaItem
import androidx.media3.common.MimeTypes
import androidx.media3.common.PlaybackException
import androidx.media3.common.Player
import androidx.media3.common.VideoSize
import androidx.media3.common.util.UnstableApi
import androidx.media3.datasource.DefaultHttpDataSource
import androidx.media3.exoplayer.DefaultLoadControl
import androidx.media3.exoplayer.ExoPlayer
import androidx.media3.exoplayer.source.DefaultMediaSourceFactory

// MULTIVIEW (NOSSO, ANTES DA 2.1 DO UPSTREAM). Ate 4 canais/links ao vivo na
// tela ao mesmo tempo, cada um num ExoPlayer PROPRIO com a sua SurfaceView,
// na mesma camada de video do NvPlayer (atras da SDLSurface; o C abre um furo
// por quadro, ver src/multivisao.c). O NvPlayer principal fica PARADO enquanto
// o multiview esta aberto: os decodificadores sao todos destes quadros.
//
// O upstream (iqui27/nuvio-native-legacy, integracao/2.1) desenvolve o seu
// multiview; quando ele chegar, reconciliar por aqui: este arquivo,
// src/multivisao.c/.h e os ganchos listados em docs/KURT-FORK.md
// ("Multiview (ours, pre-2.1)").
//
// ABI com o C (static, qualquer fio; tudo vai ao fio principal):
//   capacidade(): Int    quadros que o aparelho aguenta + 10 * motivo
//                        (0 ok, 1 decodificador, 2 memoria)
//   abrir(slot, url, cabecalhos, audio, n)   n = quadros na tela
//   parar(slot), pararTodos()
//   audio(slot, n)       o quadro do som; os outros mudos e na menor qualidade
//   janela(slot, x, y, w, h, telaW, telaH)   em coordenadas de layout do C
//   estado(slot): Int    0 nada, 1 abrindo, 2 tocando, 3 carregando, 4 erro,
//                        5 sem decodificador livre
//   pausar(), retomar()  ciclo de vida da Activity
//
// GUARDA DE DESEMPENHO (as TVs de 1 GB): a capacidade sai do MediaCodecInfo
// (CodecCapabilities.getMaxSupportedInstances do decodificador AVC de
// hardware) e da memoria do aparelho; os quadros sem som desligam a faixa de
// audio (nenhum decodificador de audio a mais), sao mudos e ficam na menor
// variante HLS (forceLowestBitrate + teto 854x480); o buffer de cada um e
// pequeno.
@androidx.annotation.OptIn(UnstableApi::class)
object Multivisao {
    private const val TAG = "Multivisao"
    private const val MAX = 4
    private const val E_NADA = 0
    private const val E_ABRINDO = 1
    private const val E_TOCANDO = 2
    private const val E_CARREGANDO = 3
    private const val E_ERRO = 4
    private const val E_SEM_DECODER = 5

    private val principal = Handler(Looper.getMainLooper())
    private var activity: Activity? = null
    private var camada: FrameLayout? = null

    private class Quadro(val player: ExoPlayer, val sv: SurfaceView) {
        var videoW = 0; var videoH = 0
        var px = 0; var py = 0; var pw = 0; var ph = 0; var telaW = 1920; var telaH = 1080
        var temJanela = false
    }
    private val quadros = arrayOfNulls<Quadro>(MAX)
    private val estados = IntArray(MAX)

    // onCreate, depois do NvPlayer.iniciar (mesma camada).
    @JvmStatic fun iniciar(act: Activity, c: FrameLayout) {
        activity = act
        camada = c
    }

    @JvmStatic fun encerrar() {
        for (i in 0 until MAX) soltar(i)
        camada = null
        activity = null
    }

    @JvmStatic fun pausar() {
        for (q in quadros) try { q?.player?.pause() } catch (e: Exception) { Log.w(TAG, "pausar: $e") }
    }

    @JvmStatic fun retomar() {
        for (q in quadros) try { q?.player?.play() } catch (e: Exception) { Log.w(TAG, "retomar: $e") }
    }

    // --- capacidade --------------------------------------------------------------
    @JvmStatic fun capacidade(): Int = capacidadeMedida

    private val capacidadeMedida: Int by lazy {
        var instancias = -1
        try {
            val codecs = MediaCodecList(MediaCodecList.REGULAR_CODECS).codecInfos
            for (codec in codecs) {
                try {
                    val nome = codec.name.lowercase(java.util.Locale.ROOT)
                    if (codec.isEncoder || nome.endsWith(".secure") ||
                        nome.startsWith("omx.google.") || nome.startsWith("c2.android.") ||
                        nome.startsWith("c2.google.") || nome.contains(".sw.") ||
                        (Build.VERSION.SDK_INT >= 29 && codec.isSoftwareOnly)) continue
                    if (!codec.supportedTypes.any { it.equals(MimeTypes.VIDEO_H264, ignoreCase = true) }) continue
                    val n = codec.getCapabilitiesForType(MimeTypes.VIDEO_H264).maxSupportedInstances
                    if (n > instancias) instancias = n
                } catch (e: Exception) { Log.w(TAG, "capacidade ${codec.name}: $e") }
            }
        } catch (e: Exception) { Log.w(TAG, "capacidade: $e") }
        // Sem decodificador de hardware achado: so o do player principal.
        if (instancias < 0) instancias = 1
        var porRam = MAX
        try {
            val am = activity?.getSystemService(Context.ACTIVITY_SERVICE) as? ActivityManager
            val mi = ActivityManager.MemoryInfo()
            am?.getMemoryInfo(mi)
            val total = mi.totalMem
            porRam = when {
                am?.isLowRamDevice == true || (total in 1L..(1536L shl 20)) -> 2
                total in 1L..(2560L shl 20) -> 3
                else -> MAX
            }
        } catch (e: Exception) { Log.w(TAG, "memoria: $e") }
        val n = minOf(MAX, instancias, porRam).coerceAtLeast(1)
        val motivo = if (n >= MAX) 0 else if (instancias <= porRam) 1 else 2
        Log.i(TAG, "[multiview] decodificadores AVC=$instancias teto por memoria=$porRam -> $n quadros (motivo $motivo)")
        n + 10 * motivo
    }

    @JvmStatic fun estado(slot: Int): Int = if (slot in 0 until MAX) estados[slot] else E_NADA

    // --- abrir / parar -------------------------------------------------------------
    @JvmStatic fun abrir(slot: Int, url: String, cabecalhos: String, audio: Boolean, n: Int) {
        if (slot !in 0 until MAX) return
        estados[slot] = E_ABRINDO
        principal.post { abrirMain(slot, url, cabecalhos, audio, n) }
    }

    @JvmStatic fun parar(slot: Int) {
        if (slot !in 0 until MAX) return
        estados[slot] = E_NADA
        principal.post { soltar(slot) }
    }

    @JvmStatic fun pararTodos() {
        for (i in 0 until MAX) estados[i] = E_NADA
        principal.post { for (i in 0 until MAX) soltar(i) }
    }

    @JvmStatic fun audio(slot: Int, n: Int) {
        principal.post {
            for (i in 0 until MAX) {
                val q = quadros[i] ?: continue
                aplicarPapel(q.player, i == slot, n)
            }
        }
    }

    @JvmStatic fun janela(slot: Int, x: Int, y: Int, w: Int, h: Int, telaW: Int, telaH: Int) {
        if (slot !in 0 until MAX) return
        principal.post {
            val q = quadros[slot] ?: return@post
            q.px = x; q.py = y; q.pw = w; q.ph = h
            q.telaW = telaW.coerceAtLeast(1); q.telaH = telaH.coerceAtLeast(1)
            q.temJanela = true
            aplicarJanela(q)
        }
    }

    private fun abrirMain(slot: Int, url: String, cabecalhos: String, audio: Boolean, n: Int) {
        val act = activity ?: run { estados[slot] = E_ERRO; return }
        val c = camada ?: run { estados[slot] = E_ERRO; return }
        soltar(slot)
        estados[slot] = E_ABRINDO
        try {
            val http = DefaultHttpDataSource.Factory().setAllowCrossProtocolRedirects(true)
                .setConnectTimeoutMs(15000).setReadTimeoutMs(20000)
            val props = HashMap<String, String>()
            // Mesmo formato do NvPlayer: "Nome: valor" por linha; X-Nuvio-* sao
            // recados do app ao player e nunca vao ao servidor.
            for (linha in cabecalhos.split('\n')) {
                val i = linha.indexOf(':')
                if (i <= 0) continue
                val nome = linha.substring(0, i).trim()
                val valor = linha.substring(i + 1).trim()
                if (nome.isEmpty() || nome.startsWith("X-Nuvio-", ignoreCase = true)) continue
                if (nome.equals("User-Agent", ignoreCase = true)) http.setUserAgent(valor)
                else props[nome] = valor
            }
            http.setDefaultRequestProperties(props)
            // Buffer curto: ao vivo nao precisa de mais, e sao ate 4 na memoria.
            val carga = DefaultLoadControl.Builder()
                .setBufferDurationsMs(6000, 15000, 1500, 3000)
                .setTargetBufferBytes(if (audio) 12 shl 20 else 6 shl 20)
                .setPrioritizeTimeOverSizeThresholds(false)
                .build()
            val p = ExoPlayer.Builder(act)
                .setLoadControl(carga)
                .setMediaSourceFactory(DefaultMediaSourceFactory(http))
                .build()
            p.setAudioAttributes(AudioAttributes.Builder().setUsage(C.USAGE_MEDIA)
                .setContentType(C.AUDIO_CONTENT_TYPE_MOVIE).build(), false)
            val sv = SurfaceView(act)
            // Como a do NvPlayer: nunca pega o foco do controle (#318).
            sv.isFocusable = false
            sv.isFocusableInTouchMode = false
            sv.visibility = View.INVISIBLE
            c.addView(sv, FrameLayout.LayoutParams(1, 1, Gravity.TOP or Gravity.START))
            val q = Quadro(p, sv)
            quadros[slot] = q
            p.setVideoSurfaceView(sv)
            aplicarPapel(p, audio, n)
            p.addListener(object : Player.Listener {
                override fun onPlaybackStateChanged(st: Int) {
                    if (quadros[slot] !== q) return
                    when (st) {
                        Player.STATE_BUFFERING -> if (estados[slot] == E_TOCANDO) estados[slot] = E_CARREGANDO
                        Player.STATE_READY -> estados[slot] = E_TOCANDO
                        Player.STATE_ENDED -> estados[slot] = E_ERRO
                        else -> {}
                    }
                }
                override fun onVideoSizeChanged(v: VideoSize) {
                    if (quadros[slot] !== q || v.width <= 0 || v.height <= 0) return
                    q.videoW = (v.width * v.pixelWidthHeightRatio).toInt().coerceAtLeast(1)
                    q.videoH = v.height
                    if (q.temJanela) aplicarJanela(q)
                }
                override fun onPlayerError(e: PlaybackException) {
                    if (quadros[slot] !== q) return
                    Log.w(TAG, "[multiview] quadro $slot: ${e.errorCodeName}")
                    // Ao vivo que ficou para tras da janela: volta ao ponto ao vivo.
                    if (e.errorCode == PlaybackException.ERROR_CODE_BEHIND_LIVE_WINDOW) {
                        p.seekToDefaultPosition(); p.prepare(); return
                    }
                    estados[slot] = if (e.errorCode == PlaybackException.ERROR_CODE_DECODER_INIT_FAILED ||
                                        e.errorCode == PlaybackException.ERROR_CODE_DECODER_QUERY_FAILED)
                        E_SEM_DECODER else E_ERRO
                }
            })
            val baixa = url.lowercase()
            val item = MediaItem.Builder().setUri(url)
            if (baixa.contains(".m3u8") || baixa.contains("m3u8?")) item.setMimeType(MimeTypes.APPLICATION_M3U8)
            else if (baixa.contains(".mpd")) item.setMimeType(MimeTypes.APPLICATION_MPD)
            p.setMediaItem(item.build())
            p.playWhenReady = true
            p.prepare()
            Log.i(TAG, "[multiview] quadro $slot abrindo (audio=$audio, $n na tela)")
        } catch (e: Exception) {
            Log.w(TAG, "[multiview] abrir $slot: $e")
            soltar(slot)
            estados[slot] = E_ERRO
        }
    }

    // O quadro do som: volume cheio, faixa de audio ligada, qualidade ate 1080p
    // (720p com 3 ou mais na tela). Os outros: mudos, sem faixa de audio (nao
    // abre decodificador de audio) e na menor variante.
    private fun aplicarPapel(p: ExoPlayer, audio: Boolean, n: Int) {
        try {
            val b = p.trackSelectionParameters.buildUpon()
            if (audio) {
                b.setForceLowestBitrate(false)
                b.setMaxVideoSize(Int.MAX_VALUE, if (n <= 2) 1080 else 720)
            } else {
                b.setForceLowestBitrate(true)
                b.setMaxVideoSize(854, 480)
            }
            b.setTrackTypeDisabled(C.TRACK_TYPE_AUDIO, !audio)
            p.trackSelectionParameters = b.build()
            p.volume = if (audio) 1f else 0f
            if (audio) FocoSom.som(activity, true, 1f, false)   // the music of another app stops
        } catch (e: Exception) { Log.w(TAG, "papel: $e") }
    }

    // Retangulo do C (layout telaW x telaH) -> pixels da camada; o quadro
    // encaixa com tarja dentro do retangulo, como o `encaixa` do NvPlayer.
    private fun aplicarJanela(q: Quadro) {
        val c = camada ?: return
        var cw = c.width
        var ch = c.height
        if (cw < 1 || ch < 1) {
            val m = c.resources.displayMetrics
            cw = m.widthPixels; ch = m.heightPixels
        }
        var jx = q.px.toFloat(); var jy = q.py.toFloat(); var jw = q.pw.toFloat(); var jh = q.ph.toFloat()
        if (q.videoW > 0 && q.videoH > 0 && jw > 0f && jh > 0f) {
            val esc = minOf(jw / q.videoW, jh / q.videoH)
            val w = q.videoW * esc; val h = q.videoH * esc
            jx += (jw - w) / 2f; jy += (jh - h) / 2f; jw = w; jh = h
        }
        val ex = cw.toFloat() / q.telaW
        val ey = ch.toFloat() / q.telaH
        val x0 = Math.round(jx * ex); val y0 = Math.round(jy * ey)
        val x1 = Math.round((jx + jw) * ex); val y1 = Math.round((jy + jh) * ey)
        val lp = FrameLayout.LayoutParams(maxOf(1, x1 - x0), maxOf(1, y1 - y0))
        lp.gravity = Gravity.TOP or Gravity.START
        lp.leftMargin = x0
        lp.topMargin = y0
        q.sv.layoutParams = lp
        q.sv.visibility = View.VISIBLE
    }

    private fun soltar(slot: Int) {
        val q = quadros[slot] ?: return
        quadros[slot] = null
        try { q.player.stop() } catch (e: Exception) { Log.w(TAG, "stop: $e") }
        try { q.player.release() } catch (e: Exception) { Log.w(TAG, "release: $e") }
        (q.sv.parent as? FrameLayout)?.removeView(q.sv)
    }
}
