package space.nuvio.nativelegacy

import android.app.ActivityManager
import android.app.Activity
import android.content.Context
import android.media.MediaCodecInfo
import android.media.MediaCodecList
import android.os.Build
import android.util.Log

// ESCADA DE QUALIDADE DO LEGACYTUBE (Nuvio Legacy+, step 3). O YouTube serve o
// mesmo video em varios codecs (H.264 em MP4, VP9 em WebM, AV1 em MP4) e
// alturas (144p..2160p, 60 fps em parte delas). Aqui:
//   - escada(): uma opcao por (altura, fps, HDR), no codec preferido que este
//     aparelho DECODIFICA EM HARDWARE naquele tamanho e taxa (MediaCodecList,
//     VideoCapabilities.areSizeAndRateSupported). Software nao conta: um VP9
//     1080p em software trava a caixa de 1 GB;
//   - automatica(): a melhor da escada ate a altura da tela e o teto pedido;
//   - aparelho fraco: so H.264 e no maximo 720p (a TV de 1 GB com Mali-450).
// HDR so entra quando o NewPipe entrega um itag HDR (VP9 perfil 2, AV1 10 bits)
// E a tela diz HDR10/HLG E o decodificador tem o perfil HDR. O YouTube nao serve
// Dolby Vision: nunca aparece aqui.
// A parte pura (Opcao, ordem, escada, automatica) nao toca em Android: teste em
// LtQualidadeTest.kt.
object LtQualidade {
    private const val TAG = "NuvioLegacyTube"

    enum class Familia(val mime: String, val rotulo: String) {
        AVC("video/avc", "H.264"),
        VP9("video/x-vnd.on2.vp9", "VP9"),
        AV1("video/av01", "AV1");

        companion object {
            fun de(codec: String?): Familia? {
                val c = (codec ?: "").lowercase()
                return when {
                    c.startsWith("avc1") || c.startsWith("avc3") -> AVC
                    c.startsWith("vp9") || c.startsWith("vp09") -> VP9
                    c.startsWith("av01") -> AV1
                    else -> null
                }
            }
        }
    }

    data class Opcao(
        val itag: Int, val largura: Int, val altura: Int, val fps: Int,
        val familia: Familia, val hdr: Boolean, val bitrate: Int
    ) {
        // A "classe" que a escada mostra uma vez so: 1080p, 1080p60, 2160p HDR...
        val classe: Long get() = altura.toLong() * 1000L + (if (fps > 30) 100L else 0L) + (if (hdr) 1L else 0L)
    }

    // Formato do video (Ajustes > LegacyTube): 0 Automatico (VP9 primeiro),
    // 1 Preferir H.264, 2 Preferir AV1, 3 So H.264.
    fun ordem(formato: Int): List<Familia> = when (formato) {
        1 -> listOf(Familia.AVC, Familia.VP9, Familia.AV1)
        2 -> listOf(Familia.AV1, Familia.VP9, Familia.AVC)
        3 -> listOf(Familia.AVC)
        else -> listOf(Familia.VP9, Familia.AVC, Familia.AV1)
    }

    // ESCADA: da maior para a menor. `decodifica` diz se o aparelho toca aquela
    // opcao em hardware; `fraco` = so H.264 ate 720p; `hdrOk` = a tela tem HDR.
    fun escada(ops: List<Opcao>, formato: Int, fraco: Boolean, hdrOk: Boolean,
               decodifica: (Opcao) -> Boolean): List<Opcao> {
        val familias = if (fraco) listOf(Familia.AVC) else ordem(formato)
        val validas = ops.filter { o ->
            o.familia in familias && (!o.hdr || hdrOk) && (!fraco || o.altura <= 720) && o.altura > 0
        }
        val porClasse = validas.groupBy { it.classe }
        val r = ArrayList<Opcao>()
        for ((_, grupo) in porClasse) {
            val escolhida = familias.asSequence()
                .mapNotNull { f -> grupo.filter { it.familia == f && decodifica(it) }.maxByOrNull { it.bitrate } }
                .firstOrNull()
            if (escolhida != null) r.add(escolhida)
        }
        return r.sortedWith(compareByDescending<Opcao> { it.altura }.thenByDescending { it.fps }.thenBy { if (it.hdr) 1 else 0 })
    }

    // ESCADA COMPLETA (hardware-only): inclui todas as resolucoes e codecs
    // (H.264, VP9, AV1) que o aparelho DECODIFICA EM HARDWARE, pegando o maior
    // bitrate de cada (altura, fps, HDR, codec). Nunca libera 4K sem suporte de
    // hardware, mas permite escolher entre VP9/AV1/H.264 e ver o bitrate real.
    fun escadaCompleta(ops: List<Opcao>, formato: Int, hdrOk: Boolean,
                       decodifica: (Opcao) -> Boolean): List<Opcao> {
        val familias = ordem(formato)
        val validas = ops.filter { o ->
            o.familia in familias && (!o.hdr || hdrOk) && o.altura > 0 && decodifica(o)
        }
        val porClasse = validas.groupBy { it.classe }
        val r = ArrayList<Opcao>()
        for ((_, grupo) in porClasse) {
            val melhoresPorCodec = familias.mapNotNull { f ->
                grupo.filter { it.familia == f }.maxByOrNull { it.bitrate }
            }
            if (melhoresPorCodec.isEmpty()) continue
            val h = melhoresPorCodec.first().altura
            if (h >= 720) r.addAll(melhoresPorCodec)
            else r.add(melhoresPorCodec.first())
        }
        val ordemCodec = familias.withIndex().associate { (i, f) -> f to i }
        return r.sortedWith(
            compareByDescending<Opcao> { it.altura }
                .thenByDescending { it.fps }
                .thenBy { if (it.hdr) 1 else 0 }
                .thenBy { ordemCodec[it.familia] ?: 9 }
        )
    }

    // A escada do menu SEMPRE tem a opcao que a Automatica escolheu (no aparelho
    // fraco a Automatica e H.264 e a escada completa pode ter so o VP9 daquela
    // altura): sem ela o menu perde o "Max. suportada · <atual>" e o "Atual".
    // Entra no lugar da altura/fps dela; sem repetir o itag.
    fun comOpcao(escada: List<Opcao>, o: Opcao?): List<Opcao> {
        if (o == null || escada.any { it.itag == o.itag }) return escada
        val i = escada.indexOfFirst { it.altura < o.altura || (it.altura == o.altura && it.fps < o.fps) }
        val r = ArrayList(escada)
        if (i < 0) r.add(o) else r.add(i, o)
        return r
    }

    // AUTOMATICA: a melhor SDR ate min(tela, teto) (teto 0 = so a tela). Sem
    // nenhuma ate ali, a menor da escada.
    fun automatica(escada: List<Opcao>, alturaTela: Int, teto: Int): Opcao? {
        val limite = minOf(if (alturaTela > 0) alturaTela else 1080, if (teto > 0) teto else Int.MAX_VALUE)
        return escada.filter { !it.hdr && it.altura <= limite }.maxWithOrNull(
            compareBy<Opcao>({ it.altura }, { it.fps }))
            ?: escada.filter { !it.hdr }.minByOrNull { it.altura }
            ?: escada.lastOrNull()
    }

    // A altura "de tela" de um modo: o lado menor arredondado para a escada
    // (3840x2160 -> 2160; 1366x768 -> 720; 2560x1440 -> 1440).
    fun alturaDeTela(w: Int, h: Int): Int {
        val curto = minOf(w, h)
        val longo = maxOf(w, h)
        return when {
            longo >= 3800 || curto >= 2100 -> 2160
            longo >= 2500 || curto >= 1400 -> 1440
            longo >= 1900 || curto >= 1000 -> 1080
            curto >= 700 -> 720
            curto >= 460 -> 480
            else -> 360
        }
    }

    // --- Android -------------------------------------------------------------

    private class Dec(val nome: String, val caps: MediaCodecInfo.CodecCapabilities)

    private val decoders: Map<Familia, List<Dec>> by lazy {
        val m = HashMap<Familia, ArrayList<Dec>>()
        try {
            for (info in MediaCodecList(MediaCodecList.REGULAR_CODECS).codecInfos) {
                if (info.isEncoder || !hardware(info)) continue
                for (f in Familia.values()) {
                    if (info.supportedTypes.none { it.equals(f.mime, ignoreCase = true) }) continue
                    val caps = try { info.getCapabilitiesForType(f.mime) } catch (_: Throwable) { null } ?: continue
                    m.getOrPut(f) { ArrayList() }.add(Dec(info.name, caps))
                }
            }
        } catch (t: Throwable) {
            Log.w(TAG, "[legacytube] MediaCodecList: ${t.javaClass.simpleName}")
        }
        Log.i(TAG, "[legacytube] decodificadores em hardware: " +
            Familia.values().joinToString(", ") { f -> "${f.rotulo}=" + (m[f]?.joinToString("/") { it.nome } ?: "nenhum") })
        m
    }

    private fun hardware(info: MediaCodecInfo): Boolean {
        if (Build.VERSION.SDK_INT >= 29) return info.isHardwareAccelerated && !info.isSoftwareOnly
        val n = info.name.lowercase()
        return !(n.startsWith("omx.google.") || n.startsWith("c2.android.") || n.contains(".sw.") ||
            n.contains("ffmpeg") || n.contains("avcodec"))
    }

    private val cache = HashMap<Long, Boolean>()

    // O aparelho toca esta opcao em hardware? (tamanho e taxa; HDR pede o perfil
    // de 10 bits do codec). Vertical (1080x1920) tenta tambem deitado.
    fun decodifica(o: Opcao): Boolean {
        val chave = o.familia.ordinal.toLong() * 1_000_000_000_000L + o.largura * 1_000_000L +
            o.altura * 1000L + o.fps * 2L + (if (o.hdr) 1L else 0L)
        synchronized(cache) { cache[chave]?.let { return it } }
        val fps = (if (o.fps > 0) o.fps else 30).toDouble()
        val w = if (o.largura > 0) o.largura else o.altura * 16 / 9
        val ok = decoders[o.familia]?.any { d ->
            val v = d.caps.videoCapabilities ?: return@any false
            val tamanho = try {
                v.areSizeAndRateSupported(w, o.altura, fps) || v.areSizeAndRateSupported(o.altura, w, fps)
            } catch (_: Throwable) { false }
            tamanho && (!o.hdr || perfilHdr(o.familia, d.caps))
        } ?: false
        synchronized(cache) { cache[chave] = ok }
        return ok
    }

    private fun perfilHdr(f: Familia, caps: MediaCodecInfo.CodecCapabilities): Boolean {
        val perfis = caps.profileLevels?.map { it.profile } ?: return false
        return when (f) {
            // VP9Profile2HDR (0x1000) e VP9Profile2HDR10Plus (0x4000)
            Familia.VP9 -> perfis.any { it == 0x1000 || it == 0x4000 }
            // AV1ProfileMain10HDR10 (0x1000) e AV1ProfileMain10HDR10Plus (0x2000)
            Familia.AV1 -> perfis.any { it == 0x1000 || it == 0x2000 }
            else -> false
        }
    }

    // MOVING COVER: three pieces of `peca` ms that repeat well: a calm one, one of the livelier middle
    // and one near the end. sinal[i] = the points of the small picture i, one every `passo` ms.
    // The end must look like the start; the calm one moves little, the middle one moves more.
    fun pecas(sinal: Array<IntArray>, passo: Long, dur: Long, peca: Long): LongArray {
        val n = sinal.size
        val l = ((peca + passo / 2) / passo).toInt().coerceAtLeast(1)
        fun dif(a: IntArray, b: IntArray): Double { var s = 0L; for (i in a.indices) s += kotlin.math.abs(a[i] - b[i]); return s.toDouble() / a.size }
        val escuro = BooleanArray(n) { sinal[it].average() < 14.0 }
        val anda = DoubleArray(n) { if (it + 1 < n) dif(sinal[it], sinal[it + 1]) else 0.0 }
        val usados = ArrayList<Long>()
        fun achar(de: Int, ate: Int, mov: Double): Long {
            var m = -1L; var nota = Double.MAX_VALUE
            for (i in (n * de / 100)..(n * ate / 100)) {
                if (i + l >= n || i * passo + peca > dur || escuro[i] || escuro[i + l]) continue
                val t = i * passo
                if (usados.any { kotlin.math.abs(it - t) < peca + 2000 }) continue
                var a = 0.0
                for (k in i until i + l) a += anda[k]
                val s = dif(sinal[i], sinal[i + l]) + mov * a / l
                if (s < nota) { nota = s; m = t }
            }
            if (m < 0) m = (dur * (de + ate) / 200).coerceAtMost(dur - peca)
            usados.add(m)
            return m
        }
        return longArrayOf(achar(8, 45, 1.5), achar(36, 74, -0.8), achar(74, 94, 0.5))
    }

    // A tela declara HDR10 ou HLG (Display.HdrCapabilities). Dolby Vision so nao basta.
    fun telaHdr(ctx: Context): Boolean = try {
        @Suppress("DEPRECATION")
        val tipos = (ctx as? Activity)?.windowManager?.defaultDisplay?.hdrCapabilities?.supportedHdrTypes
        tipos != null && (tipos.contains(android.view.Display.HdrCapabilities.HDR_TYPE_HDR10) ||
            tipos.contains(android.view.Display.HdrCapabilities.HDR_TYPE_HLG))
    } catch (_: Throwable) { false }

    // A altura da saida de video agora (o modo da tela), 0 sem saber.
    fun alturaTela(ctx: Context): Int = try {
        @Suppress("DEPRECATION")
        val modo = (ctx as? Activity)?.windowManager?.defaultDisplay?.mode
        if (modo != null) alturaDeTela(modo.physicalWidth, modo.physicalHeight) else 0
    } catch (_: Throwable) { 0 }

    // APARELHO FRACO no Automatico: o C ja olhou a GPU (Mali-4xx/Midgard); aqui
    // a memoria. Pouca RAM (ate ~1,5 GB) ou o sistema se dizendo "low RAM".
    fun ramFraca(ctx: Context): Boolean = try {
        val am = ctx.getSystemService(Context.ACTIVITY_SERVICE) as ActivityManager
        val mi = ActivityManager.MemoryInfo()
        am.getMemoryInfo(mi)
        am.isLowRamDevice || (mi.totalMem in 1 until 1_600L * 1024L * 1024L)
    } catch (_: Throwable) { false }
}
