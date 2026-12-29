package space.nuvio.nativelegacy

import android.app.Activity
import android.content.Context
import android.content.Intent
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.Rect
import android.graphics.SurfaceTexture
import android.media.MediaMetadataRetriever
import android.net.Uri
import android.os.Build
import android.os.Handler
import android.os.Looper
import android.provider.DocumentsContract
import android.provider.MediaStore
import android.util.Log
import android.view.Surface
import androidx.media3.common.C
import androidx.media3.common.MediaItem
import androidx.media3.common.PlaybackException
import androidx.media3.common.Player
import androidx.media3.common.VideoSize
import androidx.media3.common.util.UnstableApi
import androidx.media3.datasource.BaseDataSource
import androidx.media3.datasource.DataSource
import androidx.media3.datasource.DataSpec
import androidx.media3.datasource.DefaultDataSource
import androidx.media3.datasource.DefaultHttpDataSource
import androidx.media3.exoplayer.DefaultLoadControl
import androidx.media3.exoplayer.DefaultRenderersFactory
import androidx.media3.exoplayer.ExoPlayer
import androidx.media3.exoplayer.mediacodec.MediaCodecUtil
import androidx.media3.exoplayer.source.DefaultMediaSourceFactory
import org.json.JSONObject
import java.io.File
import java.util.concurrent.atomic.AtomicInteger

/**
 * LEGACYMUSIC, MOVING COVER (src/lmfilme.c): a short silent film that takes the place of a cover.
 *
 * It is decoded into a SurfaceTexture that lives in the app's own GL context, so the C side draws
 * it like any picture. One film at a time; no sound is ever decoded. A film of the person is a
 * copy inside the app and never leaves the device. A piece of an official video is read in blocks
 * that stay in memory while it repeats: it is downloaded once per song and never written down.
 */
@androidx.annotation.OptIn(UnstableApi::class)
object CapaViva {
    private const val TAG = "NuvioCapaViva"
    const val PEDIDO = 49121
    private const val MAX_BYTES = 80L * 1024 * 1024
    private val fio = Handler(Looper.getMainLooper())

    // Only the GL thread touches these three.
    private var st: SurfaceTexture? = null
    private var stTex = 0
    private val m16 = FloatArray(16)

    @Volatile private var sup: Surface? = null
    private val novos = AtomicInteger()
    private val voltas = AtomicInteger()
    @Volatile private var ger = 0
    @Volatile private var temQuadro = false
    @Volatile private var falhou = false
    @Volatile private var larg = 0
    @Volatile private var alt = 0
    private var player: ExoPlayer? = null      // main thread
    @Volatile private var gif: Thread? = null
    // A surface that a canvas drew on never takes a decoder again: after a GIF a new one is made.
    @Volatile private var sujo = false
    @Volatile private var refazer = false
    // The song is paused, or the app is not on the screen: nothing is decoded meanwhile.
    @Volatile private var pausa = false
    @Volatile private var fora = false
    @Volatile private var escolhido = ""
    // A net: a video chip that takes the film and gives no picture, or one that the GPU refuses. From there on
    // the films of the covers, small, use the software decoder. vigiar() is what notices the silence.
    @Volatile private var semChip = false
    @Volatile private var doDecoder = false    // the error was of the decoder, not of the network or of the file
    private var pedido: Pair<Context, JSONObject>? = null

    /** From C, any thread. The answer is JSON or a word. */
    fun chamar(act: Activity, acao: String, arg: String): String = try {
        when (acao) {
            "abrir" -> { abrir(act.applicationContext, JSONObject(arg)); "" }
            "fechar" -> { fechar(); "" }
            "contexto" -> { refazer = true; "" }
            "parar" -> { pausa = true; fio.post { ritmo() }; "" }
            "andar" -> { pausa = false; fio.post { ritmo() }; "" }
            "aolado" -> aoLado(act.applicationContext, arg)
            "tira" -> { val o = JSONObject(arg); tira(act.applicationContext, o.getString("uri"), o.optString("dst")) }
            "escolher" -> { escolher(act, arg); "" }
            "escolhido" -> { val r = escolhido; if (r.length == 1) escolhido = ""; r }
            else -> ""
        }
    } catch (t: Throwable) {
        Log.w(TAG, "[movingcover] $acao: ${t.javaClass.simpleName}")
        ""
    }

    private fun ritmo() { player?.playWhenReady = !pausa && !fora }
    /** Main thread: the app left the screen, or came back. */
    fun naTela(sim: Boolean) { fora = !sim; ritmo() }

    /** GL thread, each frame. m: 16 of the matrix, then width and height. Bits: 1 a picture, 2 it started again, 4 failed. */
    fun quadro(tex: Int, m: FloatArray): Int {
        if (tex != stTex || st == null || refazer) {
            sup?.release(); sup = null
            st?.release()
            stTex = tex
            st = if (tex == 0) null else SurfaceTexture(tex).also { s ->
                s.setOnFrameAvailableListener({ novos.incrementAndGet() }, fio)
                sup = Surface(s)
            }
            novos.set(0); temQuadro = false; refazer = false
            return 0
        }
        val s = st ?: return 0
        if (falhou) return if (doDecoder && outraVez()) 0 else 4
        try {
            // Every waiting picture is taken: a full queue would stop the decoder.
            val n = novos.getAndSet(0)
            if (n > 0) {
                repeat(minOf(n, 4)) { s.updateTexImage() }
                if (larg > 0 && !temQuadro) {
                    temQuadro = true
                    Log.i(TAG, "[movingcover] first picture ${larg}x$alt ${if (semChip) "software" else "video chip"}")
                }
            }
        } catch (x: RuntimeException) {
            Log.w(TAG, "[movingcover] picture: ${x.javaClass.simpleName} ${x.message}")
            return if (outraVez()) 0 else 4
        }
        if (!temQuadro || larg <= 0) return 0
        s.getTransformMatrix(m16)   // it takes 16 exactly, and throws with the 18 of `m`
        m16.copyInto(m)
        m[16] = larg.toFloat(); m[17] = alt.toFloat()
        return 1 or (if (voltas.getAndSet(0) > 0) 2 else 0)
    }

    /** GL thread: the same film again without the video chip, on a new surface. Once: after that it stays so. */
    private fun outraVez(): Boolean {
        val p = pedido ?: return false
        if (semChip || gif != null) return false
        semChip = true; refazer = true
        Log.i(TAG, "[movingcover] again with the software decoder")
        abrir(p.first, p.second)
        return true
    }

    private fun pararTudo() {   // main thread
        player?.let { it.setVideoSurface(null); it.release() }
        player = null
        gif?.interrupt(); gif = null
    }
    private fun fechar() {
        ger++; temQuadro = false; falhou = false; larg = 0; alt = 0
        fio.post { pararTudo(); Blocos.soltar() }
    }

    private fun ehGif(ctx: Context, u: Uri): Boolean = try {
        abrirLer(ctx, u)?.use { i -> val b = ByteArray(4); i.read(b) == 4 && String(b, Charsets.ISO_8859_1) == "GIF8" } ?: false
    } catch (_: Exception) { false }
    private fun abrirLer(ctx: Context, u: Uri) =
        if (u.scheme == "file" || u.scheme == null) File(u.path ?: "").inputStream() else ctx.contentResolver.openInputStream(u)
    private fun uriDe(s: String): Uri = if (s.startsWith("/")) Uri.fromFile(File(s)) else Uri.parse(s)

    private fun abrir(ctx: Context, o: JSONObject) {
        val uri = uriDe(o.getString("uri"))
        pedido = ctx to o
        val ini = o.optLong("ini").coerceAtLeast(0)
        val dur = o.optLong("dur", 8000)
        val fim = if (dur <= 0) C.TIME_END_OF_SOURCE else ini + dur.coerceIn(1000, 15000)   // 0 = all of it
        val ua = o.optString("ua")
        val rede = uri.scheme == "https" || uri.scheme == "http"
        val minha = ++ger
        temQuadro = false; falhou = false; doDecoder = false; larg = 0; alt = 0; voltas.set(0); pausa = false
        if (sujo) { sujo = false; refazer = true }
        Thread({
            val g = !rede && ehGif(ctx, uri)
            // The surface is made by the GL thread, on the next frame.
            var vez = 0
            while ((sup == null || refazer) && vez++ < 100 && minha == ger) Thread.sleep(20)
            fio.post {
                val s = sup
                if (minha != ger) return@post
                pararTudo()
                if (s == null) { falhou = true; return@post }
                if (g) tocarGif(ctx, uri, s, minha) else tocar(ctx, uri, ini, fim, ua, rede, s, minha)
            }
        }, "nuvio-capa-viva").start()
    }

    private fun tocar(ctx: Context, uri: Uri, ini: Long, fim: Long, ua: String, rede: Boolean, s: Surface, minha: Int) {
        val fonte: DataSource.Factory = if (rede) DataSource.Factory { Blocos(ua) } else DefaultDataSource.Factory(ctx)
        val rf = DefaultRenderersFactory(ctx).setEnableDecoderFallback(true)
        if (semChip) rf.setMediaCodecSelector { mime, seguro, tunel ->
            val todos = MediaCodecUtil.getDecoderInfos(mime, seguro, tunel)
            todos.filter { it.softwareOnly }.ifEmpty { todos }
        }
        val p = ExoPlayer.Builder(ctx, rf)
            .setMediaSourceFactory(DefaultMediaSourceFactory(fonte))
            .setLoadControl(DefaultLoadControl.Builder().setBufferDurationsMs(1500, 5000, 250, 500).build())
            .build()
        player = p
        p.trackSelectionParameters = p.trackSelectionParameters.buildUpon()
            .setTrackTypeDisabled(C.TRACK_TYPE_AUDIO, true).setTrackTypeDisabled(C.TRACK_TYPE_TEXT, true).build()
        p.volume = 0f
        p.repeatMode = Player.REPEAT_MODE_ONE
        p.addListener(object : Player.Listener {
            override fun onVideoSizeChanged(v: VideoSize) {
                if (minha != ger || v.width <= 0 || v.height <= 0) return
                alt = v.height
                larg = (v.width * v.pixelWidthHeightRatio + 0.5f).toInt()
            }
            override fun onPositionDiscontinuity(a: Player.PositionInfo, b: Player.PositionInfo, r: Int) {
                if (minha == ger && r == Player.DISCONTINUITY_REASON_AUTO_TRANSITION) voltas.incrementAndGet()
            }
            override fun onPlayerError(e: PlaybackException) {
                if (minha != ger) return
                Log.w(TAG, "[movingcover] film: ${e.errorCodeName}")
                doDecoder = e.errorCode in 4000..4999
                falhou = true
                pararTudo()
            }
        })
        p.setVideoSurface(s)
        p.setMediaItem(if (fim == C.TIME_END_OF_SOURCE) MediaItem.fromUri(uri) else MediaItem.Builder().setUri(uri).setClippingConfiguration(
            MediaItem.ClippingConfiguration.Builder().setStartPositionMs(ini).setEndPositionMs(fim).build()).build())
        p.playWhenReady = !pausa && !fora
        p.prepare()
        vigiar(p, minha, 0)
    }

    /** Main thread, once a second: film already here and no picture for 4 s = the decoder is stuck. */
    private fun vigiar(p: ExoPlayer, minha: Int, vazio: Int) {
        fio.postDelayed({
            if (minha != ger || p !== player || temQuadro || falhou) return@postDelayed
            // Waiting for the network, or nobody looking (pictures arrive and are not drawn): does not count.
            val conta = !fora && !pausa && novos.get() == 0 && p.totalBufferedDuration > 500
            val v = if (conta) vazio + 1 else vazio
            if (v < 4) { vigiar(p, minha, v); return@postDelayed }
            Log.w(TAG, "[movingcover] no picture from the ${if (semChip) "software decoder" else "video chip"}")
            doDecoder = true; falhou = true
            pararTudo()
        }, 1000)
    }

    @Suppress("DEPRECATION")
    private fun filmeGif(ctx: Context, u: Uri): android.graphics.Movie? {
        val b = abrirLer(ctx, u)?.use { it.readBytes() } ?: return null
        return android.graphics.Movie.decodeByteArray(b, 0, b.size)?.takeIf { it.width() > 0 && it.height() > 0 }
    }
    @Suppress("DEPRECATION")
    private fun tocarGif(ctx: Context, u: Uri, s: Surface, minha: Int) {
        sujo = true
        val t = Thread({
            try {
                val f = filmeGif(ctx, u) ?: throw IllegalStateException()
                val e = minOf(1f, 720f / maxOf(f.width(), f.height()))
                val w = (f.width() * e).toInt().coerceAtLeast(2); val h = (f.height() * e).toInt().coerceAtLeast(2)
                val dur = f.duration().coerceIn(100, 15000)
                var q = 0L
                var antes = 0L
                st?.setDefaultBufferSize(w, h)
                while (minha == ger && !Thread.interrupted()) {
                    if (pausa || fora) { Thread.sleep(100); continue }
                    if (q / dur != antes) { antes = q / dur; voltas.incrementAndGet() }
                    f.setTime((q % dur).toInt())
                    val c = s.lockCanvas(Rect(0, 0, w, h))
                    try { c.drawColor(Color.BLACK); c.scale(e, e); f.draw(c, 0f, 0f) } finally { s.unlockCanvasAndPost(c) }
                    alt = h; larg = w
                    Thread.sleep(50); q += 50
                }
            } catch (_: InterruptedException) {
            } catch (x: Throwable) {
                Log.w(TAG, "[movingcover] gif: ${x.javaClass.simpleName}")
                if (minha == ger) falhou = true
            }
        }, "nuvio-capa-gif")
        gif = t
        t.start()
    }

    // --- cover.mp4 next to the songs ----------------------------------------------------------------
    private fun ehNome(n: String): Boolean {
        val p = n.lowercase(java.util.Locale.ROOT)
        return p.substringBeforeLast('.') in setOf("cover", "folder", "front") && p.substringAfterLast('.', "") in setOf("mp4", "webm", "gif", "m4v")
    }
    /** The address of the film in the folder of a song of this device, "" when there is none (or it may not be read). */
    private fun aoLado(ctx: Context, song: String): String {
        val u = uriDe(song)
        if (u.scheme == "content" && DocumentsContract.isDocumentUri(ctx, u) && u.pathSegments.firstOrNull() == "tree") {
            val id = DocumentsContract.getDocumentId(u)
            val pai = if (id.contains('/')) id.substringBeforeLast('/') else id.substringBefore(':') + ":"
            val filhos = DocumentsContract.buildChildDocumentsUriUsingTree(u, pai)
            ctx.contentResolver.query(filhos, arrayOf(DocumentsContract.Document.COLUMN_DOCUMENT_ID,
                DocumentsContract.Document.COLUMN_DISPLAY_NAME), null, null, null)?.use { c ->
                while (c.moveToNext()) if (ehNome(c.getString(1) ?: "")) return DocumentsContract.buildDocumentUriUsingTree(u, c.getString(0)).toString()
            }
            return ""
        }
        @Suppress("DEPRECATION")
        val arq = if (u.scheme == "content") {
            ctx.contentResolver.query(u, arrayOf(MediaStore.MediaColumns.DATA), null, null, null)
                ?.use { c -> if (c.moveToFirst()) c.getString(0) else null }
        } else u.path
        val f = File(arq ?: return "").parentFile?.listFiles()?.firstOrNull { ehNome(it.name) && it.canRead() } ?: return ""
        return Uri.fromFile(f).toString()
    }

    // --- the pictures of the time line --------------------------------------------------------------
    fun gravarJpg(b: Bitmap, dst: File) {
        val t = File(dst.path + ".tmp")
        t.outputStream().use { b.compress(Bitmap.CompressFormat.JPEG, 82, it) }
        if (!t.renameTo(dst)) t.delete()
    }
    @Suppress("DEPRECATION")
    private fun tira(ctx: Context, s: String, dst: String): String {
        val n = 12; val qw = 160; val qh = 100
        val u = uriDe(s)
        val o = Bitmap.createBitmap(n * qw, qh, Bitmap.Config.RGB_565)
        val c = Canvas(o)
        var dur: Long; var w: Int; var h: Int
        fun por(i: Int, b: Bitmap) {   // fills its place, the middle of the picture
            val e = maxOf(qw.toFloat() / b.width, qh.toFloat() / b.height)
            val sw = (qw / e).toInt().coerceAtMost(b.width); val sh = (qh / e).toInt().coerceAtMost(b.height)
            val x = (b.width - sw) / 2; val y = (b.height - sh) / 2
            c.drawBitmap(b, Rect(x, y, x + sw, y + sh), Rect(i * qw, 0, (i + 1) * qw, qh), null)
        }
        if (ehGif(ctx, u)) {
            val f = filmeGif(ctx, u) ?: return ""
            dur = f.duration().toLong().coerceAtLeast(100); w = f.width(); h = f.height()
            val e = minOf(1f, 320f / maxOf(w, h))
            val b = Bitmap.createBitmap((w * e).toInt().coerceAtLeast(1), (h * e).toInt().coerceAtLeast(1), Bitmap.Config.ARGB_8888)
            for (i in 0 until n) { f.setTime((dur * i / n).toInt()); val q = Canvas(b); q.drawColor(Color.BLACK); q.scale(e, e); f.draw(q, 0f, 0f); por(i, b) }
        } else {
            val r = MediaMetadataRetriever()
            try {
                if (u.scheme == "file") r.setDataSource(u.path) else r.setDataSource(ctx, u)
                fun num(k: Int) = r.extractMetadata(k)?.toIntOrNull() ?: 0
                dur = r.extractMetadata(MediaMetadataRetriever.METADATA_KEY_DURATION)?.toLongOrNull() ?: 0L
                w = num(MediaMetadataRetriever.METADATA_KEY_VIDEO_WIDTH); h = num(MediaMetadataRetriever.METADATA_KEY_VIDEO_HEIGHT)
                if (num(MediaMetadataRetriever.METADATA_KEY_VIDEO_ROTATION) % 180 != 0) { val t = w; w = h; h = t }
                if (dur <= 0 || w <= 0 || h <= 0) return ""
                for (i in 0 until n) {
                    val em = dur * 1000L * i / n
                    val b = if (Build.VERSION.SDK_INT >= 27) r.getScaledFrameAtTime(em, MediaMetadataRetriever.OPTION_CLOSEST_SYNC, 320, 320)
                            else r.getFrameAtTime(em, MediaMetadataRetriever.OPTION_CLOSEST_SYNC)
                    if (b != null) por(i, b)
                }
            } finally { r.release() }
        }
        if (dst.isNotEmpty()) gravarJpg(o, File(dst))
        return JSONObject().put("dur", dur).put("larg", w).put("alt", h).toString()
    }

    // --- from the gallery of this phone ---------------------------------------------------------------
    private var destino = ""
    private fun escolher(act: Activity, dst: String) {
        destino = dst; escolhido = ""
        act.runOnUiThread {
            try {
                val i = Intent(Intent.ACTION_GET_CONTENT).addCategory(Intent.CATEGORY_OPENABLE)
                    .setType("*/*").putExtra(Intent.EXTRA_MIME_TYPES, arrayOf("video/*", "image/gif"))
                @Suppress("DEPRECATION")
                act.startActivityForResult(i, PEDIDO)
            } catch (_: Exception) { escolhido = "F" }
        }
    }
    fun resultado(act: Activity, code: Int, ok: Boolean, data: Intent?): Boolean {
        if (code != PEDIDO) return false
        val u = data?.data
        if (!ok || u == null || destino.isEmpty()) { escolhido = "C"; return true }
        val dst = File(destino)
        val ctx = act.applicationContext
        Thread({
            escolhido = try {
                dst.parentFile?.mkdirs()
                ctx.contentResolver.openInputStream(u)?.use { i ->
                    dst.outputStream().use { o ->
                        val b = ByteArray(65536); var t = 0L
                        while (true) { val k = i.read(b); if (k < 0) break; t += k; if (t > MAX_BYTES) throw java.io.IOException("too large"); o.write(b, 0, k) }
                    }
                } ?: throw java.io.IOException()
                "R"
            } catch (x: Exception) { dst.delete(); if (x.message == "too large") "G" else "F" }
        }, "nuvio-capa-copia").start()
        return true
    }

    /** One file of YouTube, read 256 KB at a time; the last blocks stay in memory for the next turn. */
    private class Blocos(private val ua: String) : BaseDataSource(true) {
        private var spec: DataSpec? = null
        private var pos = 0L
        private var resta = 0L
        private var total = 0L
        override fun open(s: DataSpec): Long {
            transferInitializing(s)
            spec = s; pos = s.position
            total = Regex("[?&]clen=([0-9]+)").find(s.uri.toString())?.groupValues?.get(1)?.toLongOrNull()
                ?: throw java.io.IOException("no length")
            if (pos > total) throw java.io.IOException("past the end")
            resta = if (s.length != C.LENGTH_UNSET.toLong()) minOf(s.length, total - pos) else total - pos
            transferStarted(s)
            return resta
        }
        override fun read(b: ByteArray, off: Int, n: Int): Int {
            if (n == 0) return 0
            if (resta <= 0) return C.RESULT_END_OF_INPUT
            val s = spec ?: throw java.io.IOException()
            val bl = bloco(s.uri, pos / T)
            val i = (pos % T).toInt()
            val k = minOf(n.toLong(), resta, (bl.size - i).toLong()).toInt()
            if (k <= 0) throw java.io.IOException("short block")
            System.arraycopy(bl, i, b, off, k)
            pos += k; resta -= k
            bytesTransferred(k)
            return k
        }
        override fun getUri(): Uri? = spec?.uri
        override fun close() { if (spec != null) { spec = null; transferEnded() } }
        private fun bloco(u: Uri, q: Long): ByteArray {
            val ch = "$u#$q"
            synchronized(guardados) { guardados[ch]?.let { return it } }
            val n = minOf(T, total - q * T).toInt()
            val o = ByteArray(n)
            val h = DefaultHttpDataSource.Factory().setUserAgent(ua).setConnectTimeoutMs(8000).setReadTimeoutMs(8000).createDataSource()
            try {
                h.open(DataSpec.Builder().setUri(u).setPosition(q * T).setLength(n.toLong()).build())
                var k = 0
                while (k < n) { val r = h.read(o, k, n - k); if (r < 0) break; k += r }
                if (k < n) throw java.io.IOException("short read")
            } finally { h.close() }
            synchronized(guardados) { guardados[ch] = o }
            return o
        }
        companion object {
            private const val T = 256L * 1024
            private val guardados = object : LinkedHashMap<String, ByteArray>(32, 0.75f, true) {
                override fun removeEldestEntry(e: MutableMap.MutableEntry<String, ByteArray>?) = size > 32
            }
            fun soltar() = synchronized(guardados) { guardados.clear() }
        }
    }
}
