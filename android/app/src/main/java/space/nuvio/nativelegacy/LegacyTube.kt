package space.nuvio.nativelegacy

import android.content.Context
import android.util.Log
import okhttp3.OkHttpClient
import okhttp3.RequestBody.Companion.toRequestBody
import org.json.JSONArray
import org.json.JSONObject
import org.schabi.newpipe.extractor.InfoItem
import org.schabi.newpipe.extractor.MediaFormat
import org.schabi.newpipe.extractor.NewPipe
import org.schabi.newpipe.extractor.ServiceList
import org.schabi.newpipe.extractor.downloader.Downloader
import org.schabi.newpipe.extractor.downloader.Request
import org.schabi.newpipe.extractor.downloader.Response
import org.schabi.newpipe.extractor.exceptions.ReCaptchaException
import org.schabi.newpipe.extractor.localization.ContentCountry
import org.schabi.newpipe.extractor.localization.Localization
import org.schabi.newpipe.extractor.services.youtube.YoutubeParsingHelper
import org.schabi.newpipe.extractor.services.youtube.linkHandler.YoutubeSearchQueryHandlerFactory
import org.schabi.newpipe.extractor.services.youtube.linkHandler.YoutubeStreamLinkHandlerFactory
import org.schabi.newpipe.extractor.stream.AudioStream
import org.schabi.newpipe.extractor.stream.AudioTrackType
import org.schabi.newpipe.extractor.stream.DeliveryMethod
import org.schabi.newpipe.extractor.stream.StreamInfo
import org.schabi.newpipe.extractor.stream.StreamInfoItem
import org.schabi.newpipe.extractor.stream.StreamType
import org.schabi.newpipe.extractor.stream.VideoStream
import java.io.File
import java.util.Locale
import java.util.concurrent.TimeUnit

// LEGACYTUBE / LEGACYMUSIC (src/legacytube.c): YouTube and YouTube Music through
// NewPipeExtractor (GPL-3.0, like this app). The C side calls chamar() from its
// own worker thread through NuvioActivity.legacyTube; every answer is JSON, and
// a failure is {"erro": "..."}. Nothing here touches the player: a video is
// handed back as a local .mpd (video-only H.264 + M4A audio, the pair YouTube
// serves above 360p), so NvPlayer opens it like any DASH source.
object LegacyTube {
    private const val TAG = "NuvioLegacyTube"
    private const val UA_NAVEGADOR =
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:128.0) Gecko/20100101 Firefox/128.0"

    private val http: OkHttpClient by lazy {
        OkHttpClient.Builder()
            .connectTimeout(15, TimeUnit.SECONDS)
            .readTimeout(30, TimeUnit.SECONDS)
            .build()
    }

    private object Baixador : Downloader() {
        override fun execute(request: Request): Response {
            val dados = request.dataToSend()
            val corpo = when {
                dados != null -> dados.toRequestBody(null)
                request.httpMethod() == "POST" -> ByteArray(0).toRequestBody(null)
                else -> null
            }
            val b = okhttp3.Request.Builder().url(request.url()).method(request.httpMethod(), corpo)
                .header("User-Agent", UA_NAVEGADOR)
            for ((nome, valores) in request.headers()) {
                b.removeHeader(nome)
                for (v in valores) b.addHeader(nome, v)
            }
            http.newCall(b.build()).execute().use { r ->
                if (r.code == 429) throw ReCaptchaException("reCaptcha", request.url())
                return Response(r.code, r.message, r.headers.toMultimap(), r.body?.string(),
                    r.request.url.toString())
            }
        }
    }

    @Volatile private var iniciado = false
    private fun iniciar() {
        if (iniciado) return
        synchronized(this) {
            if (iniciado) return
            val l = Locale.getDefault()
            NewPipe.init(Baixador, Localization.fromLocale(l),
                ContentCountry(l.country.takeIf { it.length == 2 } ?: "US"))
            iniciado = true
        }
    }

    // acao: "buscar" / "buscarMusica" (arg = consulta), "inicio" / "inicioMusica",
    // "resolver" / "resolverMusica" (arg = id do video).
    fun chamar(ctx: Context, acao: String, arg: String): String = try {
        iniciar()
        when (acao) {
            "buscar" -> buscar(arg, false)
            "buscarMusica" -> buscar(arg, true)
            "inicio" -> inicio(false)
            "inicioMusica" -> inicio(true)
            "resolver" -> resolver(ctx, arg, false)
            "resolverMusica" -> resolver(ctx, arg, true)
            else -> erro("acao desconhecida")
        }
    } catch (t: Throwable) {
        Log.w(TAG, "[legacytube] $acao: ${t.javaClass.simpleName}: ${t.message?.take(160)}")
        erro("${t.javaClass.simpleName}: ${t.message?.take(160) ?: ""}")
    }

    private fun erro(m: String) = JSONObject().put("erro", m).toString()

    private fun buscar(q: String, musica: Boolean): String {
        val f = if (musica) YoutubeSearchQueryHandlerFactory.MUSIC_SONGS else YoutubeSearchQueryHandlerFactory.VIDEOS
        val ex = ServiceList.YouTube.getSearchExtractor(q, listOf(f), "")
        ex.fetchPage()
        return itens(ex.initialPage.items)
    }

    // Inicio: o kiosk de musica em alta na LegacyMusic; o kiosk padrao no
    // LegacyTube. O YouTube tirou a pagina Em alta em 2025; quando o kiosk nao
    // responde, uma busca comum ocupa o lugar.
    private fun inicio(musica: Boolean): String {
        val kiosks = ServiceList.YouTube.kioskList
        val itens: List<InfoItem>? = try {
            val ex = if (musica) kiosks.getExtractorById("trending_music", null) else kiosks.defaultKioskExtractor
            ex.fetchPage()
            ex.initialPage.items
        } catch (t: Throwable) {
            Log.i(TAG, "[legacytube] kiosk sem resposta: ${t.javaClass.simpleName}")
            null
        }
        if (!itens.isNullOrEmpty()) return itens(itens)
        return buscar(if (musica) "top songs" else "trending", musica)
    }

    private fun idDe(url: String): String = try {
        YoutubeStreamLinkHandlerFactory.getInstance().getId(url)
    } catch (_: Throwable) {
        url.substringAfter("v=", "").substringBefore('&')
    }

    private fun itens(lista: List<InfoItem>): String {
        val a = JSONArray()
        for (it in lista) {
            if (it !is StreamInfoItem) continue
            val id = idDe(it.url)
            if (id.isEmpty()) continue
            val capa = it.thumbnails.filter { t -> t.height in 1..480 }.maxByOrNull { t -> t.height }
                ?: it.thumbnails.lastOrNull()
            a.put(JSONObject()
                .put("id", id)
                .put("titulo", it.name ?: "")
                .put("canal", it.uploaderName ?: "")
                .put("duracao", it.duration)
                .put("capa", capa?.url ?: ""))
            if (a.length() >= 40) break
        }
        return JSONObject().put("itens", a).toString()
    }

    private fun temFaixas(initEnd: Int, indexEnd: Int) = initEnd > 0 && indexEnd > 0

    private fun melhorVideo(lista: List<VideoStream>): VideoStream? =
        lista.filter {
            it.isUrl && it.deliveryMethod == DeliveryMethod.PROGRESSIVE_HTTP && it.format == MediaFormat.MPEG_4 &&
                (it.codec ?: "").startsWith("avc1") && it.height in 1..1080 && temFaixas(it.initEnd, it.indexEnd)
        }.maxWithOrNull(compareBy<VideoStream>({ it.height }, { it.fps }, { it.bitrate }))

    private fun melhorAudio(lista: List<AudioStream>, comFaixas: Boolean): AudioStream? =
        lista.filter {
            it.isUrl && it.deliveryMethod == DeliveryMethod.PROGRESSIVE_HTTP && it.format == MediaFormat.M4A &&
                (!comFaixas || temFaixas(it.initEnd, it.indexEnd)) &&
                (it.audioTrackType == null || it.audioTrackType == AudioTrackType.ORIGINAL)
        }.maxByOrNull { if (it.averageBitrate > 0) it.averageBitrate else it.bitrate }

    private fun xml(s: String) = s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;").replace("\"", "&quot;")

    private fun mpd(v: VideoStream, a: AudioStream, duracao: Long): String {
        val taxa = a.itagItem?.sampleRate?.takeIf { it > 0 } ?: 44100
        val canais = a.itagItem?.audioChannels?.takeIf { it > 0 } ?: 2
        val fps = if (v.fps > 0) v.fps else 30
        return """<?xml version="1.0" encoding="UTF-8"?>
<MPD xmlns="urn:mpeg:dash:schema:mpd:2011" profiles="urn:mpeg:dash:profile:isoff-on-demand:2011" type="static" mediaPresentationDuration="PT${duracao}S" minBufferTime="PT1.5S">
<Period>
<AdaptationSet mimeType="video/mp4" contentType="video" subsegmentAlignment="true">
<Representation id="v" codecs="${xml(v.codec ?: "avc1.4d401f")}" bandwidth="${maxOf(v.bitrate, 1)}" width="${v.width}" height="${v.height}" frameRate="$fps">
<BaseURL>${xml(v.content)}</BaseURL>
<SegmentBase indexRange="${v.indexStart}-${v.indexEnd}"><Initialization range="${v.initStart}-${v.initEnd}"/></SegmentBase>
</Representation>
</AdaptationSet>
<AdaptationSet mimeType="audio/mp4" contentType="audio" subsegmentAlignment="true">
<Representation id="a" codecs="${xml(a.codec ?: "mp4a.40.2")}" bandwidth="${maxOf(a.bitrate, 1)}" audioSamplingRate="$taxa">
<AudioChannelConfiguration schemeIdUri="urn:mpeg:dash:23003:3:audio_channel_configuration:2011" value="$canais"/>
<BaseURL>${xml(a.content)}</BaseURL>
<SegmentBase indexRange="${a.indexStart}-${a.indexEnd}"><Initialization range="${a.initStart}-${a.initEnd}"/></SegmentBase>
</Representation>
</AdaptationSet>
</Period>
</MPD>
"""
    }

    // O User-Agent que o googlevideo espera para a URL que o cliente gerou.
    private fun uaPara(url: String): String = try {
        if (YoutubeParsingHelper.isVisionOsStreamingUrl(url)) YoutubeParsingHelper.getVisionOsUserAgent(null)
        else UA_NAVEGADOR
    } catch (_: Throwable) { UA_NAVEGADOR }

    private fun resolver(ctx: Context, id: String, musica: Boolean): String {
        val info = StreamInfo.getInfo(ServiceList.YouTube, "https://www.youtube.com/watch?v=$id")
        val capa = info.thumbnails.filter { it.height in 1..720 }.maxByOrNull { it.height }
            ?: info.thumbnails.lastOrNull()
        val r = JSONObject()
            .put("titulo", info.name ?: "")
            .put("canal", info.uploaderName ?: "")
            .put("duracao", info.duration)
            .put("capa", capa?.url ?: "")
        val vivo = info.streamType == StreamType.LIVE_STREAM || info.streamType == StreamType.AUDIO_LIVE_STREAM
        if (vivo && !info.hlsUrl.isNullOrEmpty()) {
            return r.put("url", info.hlsUrl).put("ua", uaPara(info.hlsUrl)).put("vivo", true).put("modo", "hls").toString()
        }
        if (musica) {
            val a = melhorAudio(info.audioStreams, false) ?: return erro("sem audio M4A")
            return r.put("url", a.content).put("ua", uaPara(a.content)).put("modo", "audio").toString()
        }
        val v = melhorVideo(info.videoOnlyStreams)
        val a = melhorAudio(info.audioStreams, true)
        if (v != null && a != null && info.duration > 0) {
            val dir = File(ctx.cacheDir, "legacytube").apply { mkdirs() }
            dir.listFiles()?.forEach { it.delete() }   // so o ultimo: as URLs vencem em horas
            val arq = File(dir, "lt-$id.mpd")
            arq.writeText(mpd(v, a, info.duration))
            return r.put("url", Uri_file(arq)).put("ua", uaPara(v.content))
                .put("modo", "dash ${v.height}p").toString()
        }
        // Sem par com faixas: o progressivo de 360p que o YouTube ainda mistura.
        val mux = info.videoStreams.filter { it.isUrl && it.deliveryMethod == DeliveryMethod.PROGRESSIVE_HTTP }
            .maxByOrNull { it.height } ?: return erro("sem fonte tocavel")
        return r.put("url", mux.content).put("ua", uaPara(mux.content)).put("modo", "mux ${mux.height}p").toString()
    }

    private fun Uri_file(f: File) = "file://" + f.absolutePath
}
