package space.nuvio.nativelegacy

import android.content.Context
import android.media.AudioManager
import android.util.Log
import okhttp3.OkHttpClient
import okhttp3.RequestBody.Companion.toRequestBody
import org.json.JSONArray
import org.json.JSONObject
import org.schabi.newpipe.extractor.Extractor
import org.schabi.newpipe.extractor.InfoItem
import org.schabi.newpipe.extractor.MediaFormat
import org.schabi.newpipe.extractor.Image
import org.schabi.newpipe.extractor.NewPipe
import org.schabi.newpipe.extractor.Page
import org.schabi.newpipe.extractor.ServiceList
import org.schabi.newpipe.extractor.channel.ChannelInfo
import org.schabi.newpipe.extractor.channel.tabs.ChannelTabInfo
import org.schabi.newpipe.extractor.channel.tabs.ChannelTabs
import org.schabi.newpipe.extractor.comments.CommentsInfo
import org.schabi.newpipe.extractor.comments.CommentsInfoItem
import org.schabi.newpipe.extractor.downloader.Downloader
import org.schabi.newpipe.extractor.downloader.Request
import org.schabi.newpipe.extractor.downloader.Response
import org.schabi.newpipe.extractor.exceptions.ReCaptchaException
import org.schabi.newpipe.extractor.exceptions.UnsupportedContentInCountryException
import org.schabi.newpipe.extractor.localization.ContentCountry
import org.schabi.newpipe.extractor.localization.Localization
import org.schabi.newpipe.extractor.playlist.PlaylistInfo
import org.schabi.newpipe.extractor.services.youtube.YoutubeParsingHelper
import org.schabi.newpipe.extractor.services.youtube.linkHandler.YoutubeSearchQueryHandlerFactory
import org.schabi.newpipe.extractor.services.youtube.linkHandler.YoutubeStreamLinkHandlerFactory
import org.schabi.newpipe.extractor.stream.AudioStream
import org.schabi.newpipe.extractor.stream.AudioTrackType
import org.schabi.newpipe.extractor.stream.DeliveryMethod
import org.schabi.newpipe.extractor.stream.StreamInfo
import org.schabi.newpipe.extractor.stream.StreamInfoItem
import org.schabi.newpipe.extractor.stream.StreamType
import org.schabi.newpipe.extractor.stream.SubtitlesStream
import org.schabi.newpipe.extractor.stream.VideoStream
import java.io.File
import java.util.Locale
import java.util.concurrent.Callable
import java.util.concurrent.Executors
import java.util.concurrent.TimeUnit

// LEGACYTUBE / LEGACYMUSIC (src/legacytube.c): YouTube and YouTube Music through
// NewPipeExtractor (GPL-3.0, like this app). The C side calls chamar() from its
// own worker thread through NuvioActivity.legacyTube; every answer is JSON, and
// a failure is {"erro": "..."}. Nothing here touches the player: a video is
// handed back as a local .mpd (a video-only stream + M4A audio, the pair YouTube
// serves above 360p), so NvPlayer opens it like any DASH source. Step 3: the
// video is H.264, VP9 or AV1 from the ladder in LtQualidade.kt, and the answer
// carries the player menu's extras (src/ltmenu.c).
object LegacyTube {
    private const val TAG = "NuvioLegacyTube"
    private const val UA_NAVEGADOR =
        "Mozilla/5.0 (Windows NT 10.0; Win64; x64; rv:128.0) Gecko/20100101 Firefox/128.0"

    private val http: OkHttpClient by lazy {
        OkHttpClient.Builder()
            .connectTimeout(8, TimeUnit.SECONDS)
            .readTimeout(8, TimeUnit.SECONDS)    // below callTimeout: the wait must end as a dead connection, not as a cancelled call
            .callTimeout(20, TimeUnit.SECONDS)   // one stuck request held every video and song behind it (infoTrava)
            .pingInterval(10, TimeUnit.SECONDS)  // the internet dropped: the HTTP/2 connection of before is found dead and thrown away
            .build()
    }

    // O VISITANTE ANONIMO (24/12/2026). Antes de cada video o NewPipe pede ao
    // YouTube um visitante novo ("visitor_id"), e o YouTube sorteia cerca de 1 em
    // 6 para uma experiencia em que QUALQUER video so entrega o primeiro minuto e
    // depois responde HTTP 403 ("Mundo" nao tocava, "Dulo Ng Hangganan" sim, e no
    // dia seguinte o contrario). O mesmo visitante da sempre o mesmo resultado:
    // aqui ele fica guardado, e' conferido uma vez (inteiro, abaixo) e serve para
    // os videos seguintes. Um que so entrega o comeco sai, e outro e' pedido.
    // A chave e' o corpo do pedido: cada cliente do YouTube tem o seu.
    private const val VISITANTE_MS = 3 * 60 * 60 * 1000L
    private val visitantes = HashMap<String, Response>()
    private var visitanteDesde = 0L
    private var visitanteProvado = false

    private fun visitanteNovo() {
        synchronized(visitantes) { visitantes.clear(); visitanteProvado = false }
    }

    private object Baixador : Downloader() {
        override fun execute(request: Request): Response {
            if (!request.url().contains("/youtubei/v1/visitor_id")) return pedir(request)
            val chave = request.url() + "\n" + (request.dataToSend()?.toString(Charsets.UTF_8) ?: "")
            synchronized(visitantes) {
                if (visitantes.isNotEmpty() && System.currentTimeMillis() - visitanteDesde !in 0..VISITANTE_MS) visitanteNovo()
                visitantes[chave]?.let { return it }
            }
            val r = pedir(request)
            if (r.responseCode() == 200) synchronized(visitantes) {
                if (visitantes.isEmpty()) visitanteDesde = System.currentTimeMillis()
                visitantes[chave] = r
            }
            return r
        }

        // After the internet drops, the open connection stays in the pool and answers nothing: every
        // song failed until the app was closed (TCL, 28/12/2026). Once more, over a new connection.
        private fun pedir(request: Request): Response = try { pedirUma(request) } catch (e: java.io.IOException) {
            http.connectionPool.evictAll()
            if (e is java.net.UnknownHostException || e is java.net.ConnectException) throw e
            Log.i(TAG, "[legacytube] ${e.javaClass.simpleName}: once more, with a new connection")
            pedirUma(request)
        }

        private fun pedirUma(request: Request): Response {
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

    internal fun garantirNewPipe() = iniciar()

    // PAIS DO FEED (src/legacytube.c, legacytube_acao_pais): a acao pode vir com
    // o pais depois de '@' — "kiosk@PH" (escolhido nos Ajustes) ou "kiosk@~BR"
    // (Automatico: o pais que o app descobriu pela conexao; sem ele, a regiao da TV). Vale
    // so para a chamada (forceContentCountry no extractor dela), entao duas
    // chamadas ao mesmo tempo, do LegacyTube e da LegacyMusic, nao se misturam.
    // Pais que o YouTube nao aceita fica de fora (o padrao do NewPipe vale).
    private val paisDaChamada = ThreadLocal<ContentCountry?>()

    private fun paisValido(c: String?): ContentCountry? {
        val cc = c?.trim()?.uppercase(Locale.ROOT) ?: return null
        if (cc.length != 2) return null
        val pais = ContentCountry(cc)
        return if (ServiceList.YouTube.supportedCountries.contains(pais)) pais else null
    }

    private fun paisDe(ctx: Context, s: String): ContentCountry? {
        if (!s.startsWith("~")) return paisValido(s)
        val tv = try {
            val l = ctx.resources.configuration.locales
            if (l.isEmpty) null else l[0].country
        } catch (_: Throwable) { null }
        // O PAIS DA CONEXAO PRIMEIRO (12/2026): TV box das Filipinas costuma vir em
        // en_US, e a regiao da TV daria a fileira dos EUA. Sem ele, a regiao.
        return paisValido(s.substring(1)) ?: paisValido(tv) ?: paisValido(Locale.getDefault().country)
    }

    private fun <E : Extractor> comPais(ex: E): E {
        paisDaChamada.get()?.let { ex.forceContentCountry(it) }
        return ex
    }

    // acao: "buscar" / "buscarMusica" (arg = consulta), "inicio" / "inicioMusica",
    // "resolver" / "resolverMusica" (arg = "id|altura maxima|legendas 0/1"),
    // "relacionados" (arg = id: o "A seguir" da pagina do video), "feed" (arg =
    // URLs de canal, uma por linha), "canal" (arg = URL do canal), "kiosk" (arg =
    // id do kiosk: live, trending_music, trending_gaming,
    // trending_podcasts_episodes, trending_movies_and_shows), "radioMusica"
    // (arg = id do video: a mistura que continua a partir dele, LegacyMusic),
    // "topico" (arg = noticias | esportes | shorts: as abas que o NewPipe
    // 0.27.1 nao tem como kiosk, uma busca com o pais do feed) e
    // "sugestoes" / "sugestoesMusica" (arg = o texto digitado: {"lista": "a\nb"}).
    // "comentarios" (arg = "id|0" primeira pagina, "id|1" a proxima).
    fun chamar(ctx: Context, acaoComPais: String, arg: String): String {
        val acao = acaoComPais.substringBefore('@')
        return try {
            iniciar()
            paisDaChamada.set(if (acaoComPais.contains('@')) paisDe(ctx, acaoComPais.substringAfter('@')) else null)
            executar(ctx, acao, arg)
        } catch (t: Throwable) {
            Log.w(TAG, "[legacytube] $acao: ${t.javaClass.simpleName}: ${t.message?.take(160)}")
            erro("${t.javaClass.simpleName}: ${t.message?.take(160) ?: ""}")
        } finally {
            paisDaChamada.remove()
        }
    }

    // A phone on mobile data: LegacyMusic then plays the song and not the video.
    private fun redeCelular(ctx: Context): Boolean = try {
        val cm = ctx.getSystemService(Context.CONNECTIVITY_SERVICE) as android.net.ConnectivityManager
        val c = cm.getNetworkCapabilities(cm.activeNetwork)
        c != null && c.hasTransport(android.net.NetworkCapabilities.TRANSPORT_CELLULAR) &&
            !c.hasTransport(android.net.NetworkCapabilities.TRANSPORT_WIFI)
    } catch (_: Throwable) { false }

    // Any network at all: without one the queue waits, instead of failing song after song.
    private fun temRede(ctx: Context): Boolean = try {
        val cm = ctx.getSystemService(Context.CONNECTIVITY_SERVICE) as android.net.ConnectivityManager
        cm.getNetworkCapabilities(cm.activeNetwork)?.hasCapability(android.net.NetworkCapabilities.NET_CAPABILITY_INTERNET) ?: false
    } catch (_: Throwable) { true }

    // MOVING COVER (src/lmfilme.c): the silent picture of an official video and three pieces of it
    // that repeat well. They are guessed from the small pictures of YouTube's own time line: how
    // close the end of a piece is to its start, and how much happens in between.
    private const val PECA_MS = 8000L
    private fun pecas(ctx: Context, id: String): String {
        val info = synchronized(infoTrava) {   // the page of the song that plays stays the remembered one
            val a = infoId; val b = infoQuando; val c = infoUltimo
            try { infoDe(id) } finally { if (c != null && a.isNotEmpty() && a != id) { infoId = a; infoQuando = b; infoUltimo = c } }
        }
        val v = melhorVideo(info.videoOnlyStreams, if (LtQualidade.ramFraca(ctx)) 480 else 720) ?: return erro("no silent stream")
        val dur = info.duration * 1000L
        if (dur < 20000L) return erro("too short")
        val dir = File(ctx.cacheDir, "legacytube-pecas").apply { mkdirs() }
        dir.listFiles()?.sortedByDescending { it.lastModified() }?.drop(24)?.forEach { it.delete() }
        val r = JSONObject().put("url", v.content).put("ua", uaPara(v.content)).put("dur", dur).put("larg", v.width).put("alt", v.height)
        var inis = longArrayOf(dur * 20 / 100, dur * 50 / 100, dur * 85 / 100)
        try {
            val sb = (info.previewFrames ?: emptyList())
                .filter { it.urls.isNotEmpty() && it.urls.size <= 12 && it.frameWidth in 40..200 && it.durationPerFrame > 0 && it.totalCount > 8 }
                .maxByOrNull { it.frameWidth }
            if (sb != null) {
                val paginas = arrayOfNulls<android.graphics.Bitmap>(sb.urls.size)
                fun pagina(k: Int): android.graphics.Bitmap? = paginas.getOrNull(k) ?: if (k !in paginas.indices) null else
                    http.newCall(okhttp3.Request.Builder().url(sb.urls[k]).header("User-Agent", UA_NAVEGADOR).build()).execute().use { q ->
                        if (q.isSuccessful) q.body?.bytes()?.let { android.graphics.BitmapFactory.decodeByteArray(it, 0, it.size) } else null
                    }.also { paginas[k] = it }
                val porP = sb.framesPerPageX * sb.framesPerPageY
                fun quadro(i: Int, dst: android.graphics.Bitmap, onde: android.graphics.Rect) {
                    val p = pagina(i / porP) ?: return
                    val x = (i % porP) % sb.framesPerPageX * sb.frameWidth; val y = (i % porP) / sb.framesPerPageX * sb.frameHeight
                    if (x + sb.frameWidth > p.width || y + sb.frameHeight > p.height) return
                    val c = (sb.frameHeight * onde.width() / onde.height()).coerceAtMost(sb.frameWidth)
                    android.graphics.Canvas(dst).drawBitmap(p, android.graphics.Rect(x + (sb.frameWidth - c) / 2, y, x + (sb.frameWidth + c) / 2, y + sb.frameHeight),
                        onde, android.graphics.Paint(android.graphics.Paint.FILTER_BITMAP_FLAG))
                }
                val n = sb.totalCount
                // Each small picture as 8 x 5 points.
                val min = android.graphics.Bitmap.createBitmap(8, 5, android.graphics.Bitmap.Config.ARGB_8888)
                val px = IntArray(40)
                val sinal = Array(n) { i ->
                    min.eraseColor(android.graphics.Color.BLACK)
                    quadro(i, min, android.graphics.Rect(0, 0, 8, 5))
                    min.getPixels(px, 0, 8, 0, 0, 8, 5)
                    IntArray(120) { k -> (px[k / 3] shr (16 - 8 * (k % 3))) and 255 }
                }
                inis = LtQualidade.pecas(sinal, sb.durationPerFrame.toLong(), dur, PECA_MS)
                val tira = android.graphics.Bitmap.createBitmap(12 * 160, 100, android.graphics.Bitmap.Config.RGB_565)
                for (i in 0 until 12) quadro((n * i / 12).coerceIn(0, n - 1), tira, android.graphics.Rect(i * 160, 0, (i + 1) * 160, 100))
                File(dir, "$id.jpg").let { CapaViva.gravarJpg(tira, it); r.put("tira", it.path) }
                inis.forEachIndexed { k, t ->
                    val b = android.graphics.Bitmap.createBitmap(160, 100, android.graphics.Bitmap.Config.RGB_565)
                    quadro((t / sb.durationPerFrame).toInt().coerceIn(0, n - 1), b, android.graphics.Rect(0, 0, 160, 100))
                    File(dir, "$id-$t.jpg").let { CapaViva.gravarJpg(b, it); r.put("img$k", it.path) }
                }
            }
        } catch (t: Throwable) { Log.i(TAG, "[movingcover] no small pictures: ${t.javaClass.simpleName}") }
        inis.forEachIndexed { k, t -> r.put("ini$k", t) }
        return r.toString()
    }

    private fun executar(ctx: Context, acao: String, arg: String): String =
        when (acao) {
            "buscar" -> buscar(arg, false)
            "buscarMusica" -> buscar(arg, true)
            "inicio" -> inicio(false)
            "inicioMusica" -> inicio(true)
            "resolver" -> resolver(ctx, arg, false)
            "resolverMusica" -> resolver(ctx, arg, true)
            "feed" -> feed(arg)
            "canal" -> canal(arg)
            "canal_vivo" -> canalVivo(arg)
            "kiosk" -> kiosk(arg)
            "relacionados" -> relacionados(arg)
            "radioMusica" -> radioMusica(arg)
            "paraVoce" -> paraVoce(arg)
            "letraYoutube" -> letraYoutube(arg)
            "temRede" -> JSONObject().put("v", if (temRede(ctx)) 1 else 0).toString()
            "pecas" -> pecas(ctx, arg)
            "redeCelular" -> JSONObject().put("v", if (redeCelular(ctx)) 1 else 0).toString()
            "topico" -> topico(arg)
            "sugestoes", "sugestoesMusica" -> sugestoes(arg)
            "comentarios" -> comentarios(arg)
            "respostas" -> respostas(arg)
            "bibliotecaLocal" -> LmBiblioteca.escanear(ctx)
            "permissaoAudio" -> JSONObject().put("ok", (ctx as? NuvioActivity)?.temPermissaoAudio() ?: true).toString()
            "pedirPermissaoAudio" -> { (ctx as? NuvioActivity)?.pedirPermissaoAudio(); "{\"ok\":true}" }
            "escolherPastaAudio" -> { (ctx as? NuvioActivity)?.escolherPastaAudio(); "{\"ok\":true}" }
            "consumirRescanLocal" -> JSONObject().put("sim", (ctx as? NuvioActivity)?.consumirStudioRescan() ?: false).toString()
            "caminhoAudio" -> NvPlayer.caminhoAudio(ctx)
            "orientacao" -> { (ctx as? NuvioActivity)?.orientarMusica(arg.toIntOrNull() ?: 0); "{\"ok\":true}" }
            "volumeMusica" -> volumeMusica(ctx, arg)
            "somMecCarregar" -> SomMecanico.carregar(arg)
            "somMec" -> SomMecanico.tocar(arg)
            "somNavCarregar" -> SomNavegar.carregar(ctx, arg)
            "somNav" -> SomNavegar.tocar(ctx, arg)
            else -> erro("acao desconhecida")
        }

    // The volume of the phone, 0..1. An empty arg only reads. v = -1: this device
    // has one fixed volume (the bar is not shown then).
    private fun volumeMusica(ctx: Context, arg: String): String {
        val am = ctx.getSystemService(Context.AUDIO_SERVICE) as? AudioManager
            ?: return "{\"v\":-1}"
        val max = am.getStreamMaxVolume(AudioManager.STREAM_MUSIC)
        if (am.isVolumeFixed || max < 1) return "{\"v\":-1}"
        arg.toFloatOrNull()?.let {
            try { am.setStreamVolume(AudioManager.STREAM_MUSIC, Math.round(it.coerceIn(0f, 1f) * max), 0) }
            catch (e: SecurityException) { Log.w(TAG, "volume: ${e.javaClass.simpleName}") }   // Do not disturb
        }
        return "{\"v\":${am.getStreamVolume(AudioManager.STREAM_MUSIC).toFloat() / max}}"
    }

    private fun erro(m: String) = JSONObject().put("erro", m).toString()

    private fun buscar(q: String, musica: Boolean): String {
        val f = if (musica) YoutubeSearchQueryHandlerFactory.MUSIC_SONGS else YoutubeSearchQueryHandlerFactory.VIDEOS
        val ex = comPais(ServiceList.YouTube.getSearchExtractor(q, listOf(f), ""))
        ex.fetchPage()
        return itens(ex.initialPage.items)
    }

    // Inicio: o kiosk de musica em alta na LegacyMusic; o kiosk padrao no
    // LegacyTube. O YouTube tirou a pagina Em alta em 2025; quando o kiosk nao
    // responde, uma busca comum ocupa o lugar.
    private fun inicio(musica: Boolean): String {
        if (musica) return kiosk("trending_music")
        val itens: List<InfoItem>? = try {
            val ex = comPais(ServiceList.YouTube.kioskList.defaultKioskExtractor)
            ex.fetchPage()
            ex.initialPage.items
        } catch (t: Throwable) {
            Log.i(TAG, "[legacytube] kiosk sem resposta: ${t.javaClass.simpleName}")
            null
        }
        if (!itens.isNullOrEmpty()) return itens(itens)
        return buscar("trending", false)
    }

    // PARADAS DO YOUTUBE CHARTS (12/2026): "trending_music" e
    // "trending_movies_and_shows" vem do charts.youtube.com, que so tem parada
    // nos paises abaixo (YT_CHARTS_SUPPORTED_COUNTRY_CODES do
    // YoutubeChartsBaseKioskExtractor, NewPipeExtractor 0.27.1). Fora dela o
    // kiosk de musica joga UnsupportedContentInCountryException e o de filmes
    // volta vazio ou com HTTP 400 — PH, SG, MY, TH, VN, PK, BD, HK e TW ficavam
    // com a fileira vazia. Agora: o pais pedido (se tem parada), um vizinho que
    // faz sentido, os EUA; ainda vazio, uma busca com o pais forcado. A resposta
    // leva "pais_usado" (o pais de onde a parada veio) e "reserva" (1 = nao e o
    // pais pedido, a tela mostra "Em alta · US").
    private val PAISES_PARADA = setOf(
        "AE", "AR", "AT", "AU", "BE", "BO", "BR", "CA", "CH", "CL", "CO", "CR", "CZ", "DE",
        "DK", "DO", "EC", "EE", "EG", "ES", "FI", "FR", "GB", "GT", "HN", "HU", "ID", "IE",
        "IL", "IN", "IS", "IT", "JP", "KE", "KR", "LU", "MX", "NG", "NI", "NL", "NO", "NZ",
        "PA", "PE", "PL", "PT", "PY", "RO", "RS", "RU", "SA", "SE", "SV", "TR", "TZ", "UA",
        "UG", "US", "UY", "ZA", "ZW")

    // Vizinho com parada so onde a musica e a lingua se parecem de verdade
    // (malaio ~ indonesio, Sul da Asia ~ India, Golfo, Balcas...). Filipinas,
    // Singapura, Tailandia, Vietna, Hong Kong e Taiwan vao direto para os EUA:
    // a parada de um vizinho seria em outra lingua.
    private val PAIS_VIZINHO = mapOf(
        "MY" to "ID", "BN" to "ID",
        "PK" to "IN", "BD" to "IN", "NP" to "IN", "LK" to "IN",
        "KW" to "AE", "QA" to "AE", "BH" to "AE", "OM" to "AE",
        "JO" to "SA", "LB" to "SA", "IQ" to "SA", "YE" to "SA",
        "DZ" to "EG", "MA" to "EG", "TN" to "EG", "LY" to "EG",
        "BA" to "RS", "HR" to "RS", "ME" to "RS", "MK" to "RS", "SI" to "RS",
        "SK" to "CZ", "LT" to "EE", "LV" to "EE", "BG" to "RO", "LI" to "CH",
        "BY" to "RU", "KZ" to "RU", "VE" to "CO", "GH" to "NG", "PG" to "AU")

    private val KIOSKS_PARADA = setOf("trending_music", "trending_movies_and_shows")

    private fun paisPedido(): String =
        (paisDaChamada.get() ?: NewPipe.getPreferredContentCountry())?.countryCode?.uppercase(Locale.ROOT) ?: "US"


    // SHORTS (passo 3): as prateleiras, o feed e a busca vem com eles marcados
    // ("short": 1) e o C esconde conforme o ajuste "Esconder Shorts" do perfil
    // (ligado por padrao, como antes). So o "A seguir" continua sem eles aqui.
    private fun ehShort(it: StreamInfoItem): Boolean =
        it.url.contains("/shorts/") || try { it.isShortFormContent } catch (_: Throwable) { false }

    // AS ABAS DE ASSUNTO (passo 3): Noticias e Esportes sao uma busca com o
    // nome do pais em ingles (que a busca entende em qualquer regiao) e o pais
    // forcado; Shorts, a busca "#shorts" so com os Shorts (sem nenhum, a lista toda).
    private fun topico(id: String): String {
        val pedido = paisPedido()
        val nome = (try { Locale("", pedido).getDisplayCountry(Locale.ENGLISH) } catch (_: Throwable) { "" }).ifEmpty { pedido }
        val q = when (id.trim()) {
            "noticias" -> "news $nome"
            "esportes" -> "sports highlights $nome"
            "shorts" -> "#shorts"
            else -> return erro("topico desconhecido")
        }
        val ex = comPais(ServiceList.YouTube.getSearchExtractor(q, listOf(YoutubeSearchQueryHandlerFactory.VIDEOS), ""))
        ex.fetchPage()
        var l: List<InfoItem> = ex.initialPage.items
        if (id.trim() == "shorts") {
            val so = l.filter { it is StreamInfoItem && ehShort(it) }
            if (so.isNotEmpty()) l = so
        }
        return itens(l)
    }

    // SUGESTOES DA BUSCA (SuggestionExtractor do YouTube), no maximo 8.
    private fun sugestoes(q: String): String {
        val t = q.trim()
        if (t.isEmpty()) return JSONObject().put("lista", "").toString()
        val ex = ServiceList.YouTube.suggestionExtractor
        paisDaChamada.get()?.let { ex.forceContentCountry(it) }
        val l = ex.suggestionList(t).map { it.replace('\n', ' ').trim() }.filter { it.isNotEmpty() }.distinct().take(8)
        return JSONObject().put("lista", l.joinToString("\n")).toString()
    }

    // PRATELEIRAS DO INICIO: cada kiosk do YouTube e uma fileira. O padrao do
    // NewPipe 0.27.1 e "live" (a pagina Em alta saiu em 2025), entao o antigo
    // "Em alta" era, na pratica, a fileira de ao vivo.
    private fun kiosk(id: String): String {
        if (id !in KIOSKS_PARADA) {
            val ex = comPais(ServiceList.YouTube.kioskList.getExtractorById(id, null))
            ex.fetchPage()
            return itens(ex.initialPage.items)
        }
        val pedido = paisPedido()
        val tentativas = LinkedHashSet<String>()
        if (pedido in PAISES_PARADA) tentativas.add(pedido)
        PAIS_VIZINHO[pedido]?.let { tentativas.add(it) }
        tentativas.add("US")
        var ultimo: Throwable? = null
        for (cc in tentativas) {
            try {
                val ex = ServiceList.YouTube.kioskList.getExtractorById(id, null)
                ex.forceContentCountry(ContentCountry(cc))
                ex.fetchPage()
                val l = ex.initialPage.items
                if (l.any { it is StreamInfoItem }) {
                    if (cc != pedido) Log.i(TAG, "[legacytube] $id: sem parada em $pedido, usando $cc")
                    return itensJson(l).put("pais_usado", cc).put("reserva", if (cc != pedido) 1 else 0).toString()
                }
            } catch (t: UnsupportedContentInCountryException) {
                ultimo = t
            } catch (t: ReCaptchaException) {
                throw t
            } catch (t: java.net.UnknownHostException) {
                throw t
            } catch (t: java.net.SocketTimeoutException) {
                throw t
            } catch (t: Throwable) {
                // HTTP 400 "invalid argument" do Charts num pais sem parada, ou
                // resposta sem a lista: o proximo pais da fila.
                Log.i(TAG, "[legacytube] $id em $cc: ${t.javaClass.simpleName}")
                ultimo = t
            }
        }
        // Nenhuma parada: busca com o pais pedido forcado (o nome do pais em
        // ingles, que a busca do YouTube entende em qualquer regiao).
        val nome = (try { Locale("", pedido).getDisplayCountry(Locale.ENGLISH) } catch (_: Throwable) { "" }).ifEmpty { pedido }
        val musica = id == "trending_music"
        val q = if (musica) "top songs $nome this week" else "new movie trailers $nome"
        val f = if (musica) YoutubeSearchQueryHandlerFactory.MUSIC_SONGS else YoutubeSearchQueryHandlerFactory.VIDEOS
        return try {
            val ex = ServiceList.YouTube.getSearchExtractor(q, listOf(f), "")
            ex.forceContentCountry(ContentCountry(pedido))
            ex.fetchPage()
            itensJson(ex.initialPage.items).put("pais_usado", pedido).put("reserva", 0).toString()
        } catch (t: Throwable) {
            throw ultimo ?: t
        }
    }

    // O ULTIMO StreamInfo, por 20 min: a pagina do video pede os relacionados
    // junto com o "resolver" do mesmo video, e os dois leem a mesma pagina do
    // YouTube uma vez so. O segundo pedido espera o primeiro terminar.
    private val infoTrava = Any()
    private var infoId = ""
    private var infoQuando = 0L
    private var infoUltimo: StreamInfo? = null

    private fun infoDe(id: String, forcarNovo: Boolean = false): StreamInfo {
        synchronized(infoTrava) {
            val agora = System.currentTimeMillis()
            val c = infoUltimo
            if (!forcarNovo && c != null && infoId == id && agora - infoQuando < 20 * 60 * 1000L) return c
            if (forcarNovo) visitanteNovo()
            var vez = 0
            while (true) {
                vez++
                val usado = synchronized(visitantes) { visitantes.isNotEmpty() }
                val info = try {
                    StreamInfo.getInfo(ServiceList.YouTube, "https://www.youtube.com/watch?v=$id")
                } catch (t: java.io.IOException) {
                    throw t
                } catch (t: Throwable) {
                    // Recusado com um visitante guardado: uma vez com outro.
                    if (!usado || vez > 1) throw t
                    Log.i(TAG, "[legacytube] $id: ${t.javaClass.simpleName} com o visitante guardado, pedindo outro")
                    visitanteNovo()
                    continue
                }
                val ok = inteiro(info)
                if (ok || vez >= VISITANTE_VEZES) {
                    if (!ok) Log.w(TAG, "[legacytube] $id: $vez visitantes so com o comeco do video")
                    // Uma resposta pela metade nunca fica guardada.
                    infoId = if (ok) id else ""
                    infoQuando = agora
                    infoUltimo = if (ok) info else null
                    if (!ok) visitanteNovo()
                    return info
                }
                Log.i(TAG, "[legacytube] $id: este visitante so recebe o comeco do video, pedindo outro ($vez)")
                visitanteNovo()
            }
        }
    }

    // O YOUTUBE ENTREGA O VIDEO ATE O FIM a este visitante? 2 KB do fim do menor
    // audio, uma vez por visitante. So um 403 diz que nao: sem rede, ou num video
    // curto demais para saber, vale como sim (e nao fica provado).
    private const val VISITANTE_VEZES = 4
    private fun inteiro(info: StreamInfo): Boolean {
        if (synchronized(visitantes) { visitanteProvado }) return true
        if (info.duration < 100) return true
        val (url, total) = (info.audioStreams + info.videoOnlyStreams)
            .filter { it.isUrl && it.deliveryMethod == DeliveryMethod.PROGRESSIVE_HTTP }
            .mapNotNull { s ->
                val t = Regex("[?&]clen=([0-9]+)").find(s.content)?.groupValues?.get(1)?.toLongOrNull()
                if (t != null && t > 8192) s.content to t else null
            }.minByOrNull { it.second } ?: return true
        return try {
            val req = okhttp3.Request.Builder().url(url).header("User-Agent", uaPara(url))
                .header("Range", "bytes=${total - 2048}-${total - 1}").build()
            http.newCall(req).execute().use { r ->
                if (r.isSuccessful) synchronized(visitantes) { visitanteProvado = visitantes.isNotEmpty() }
                r.code != 403
            }
        } catch (_: java.io.IOException) { true }
    }

    // A SEGUIR: os videos relacionados (sem shorts), no maximo 20.
    private fun relacionados(id: String): String {
        val info = infoDe(id.trim())
        val lista = info.relatedItems.filterIsInstance<StreamInfoItem>()
            .filter { !ehShort(it) && idDe(it.url) != id.trim() }
            .take(20)
        return itens(lista)
    }

    // RADIO DA LEGACYMUSIC (src/lmusica.c): a mistura automatica do YouTube Music
    // a partir de uma musica (playlist RDAMVM<id>); sem ela, a mistura comum
    // (RD<id>) e, por ultimo, os relacionados do proprio video.
    private fun radioMusica(arg: String): String {
        val id = arg.filter { it.isLetterOrDigit() || it == '-' || it == '_' }.take(16)
        if (id.isEmpty()) return erro("sem id")
        for (lista in listOf("RDAMVM$id", "RD$id")) {
            try {
                val ex = comPais(ServiceList.YouTube.getPlaylistExtractor("https://www.youtube.com/watch?v=$id&list=$lista"))
                ex.fetchPage()
                val l = PlaylistInfo.getInfo(ex).relatedItems
                if (l.size > 1) return itens(l)
            } catch (t: Throwable) {
                Log.i(TAG, "[legacymusic] radio $lista: ${t.javaClass.simpleName}")
            }
        }
        val info = StreamInfo.getInfo(comPais(ServiceList.YouTube.getStreamExtractor("https://www.youtube.com/watch?v=$id")))
        return itens(info.relatedItems)
    }

    private fun idDe(url: String): String = try {
        YoutubeStreamLinkHandlerFactory.getInstance().getId(url)
    } catch (_: Throwable) {
        url.substringAfter("v=", "").substringBefore('&')
    }

    private fun melhorImagem(l: List<Image>?, max: Int): String =
        (l?.filter { t -> t.height in 1..max }?.maxByOrNull { t -> t.height } ?: l?.lastOrNull())?.url ?: ""

    private fun quando(it: StreamInfoItem): Long = try {
        it.uploadDate?.offsetDateTime()?.toEpochSecond() ?: 0L
    } catch (_: Throwable) { 0L }

    // canal/canalUrl/avatar: o que vale quando o item nao traz (a aba de
    // videos de um canal nao repete o nome dele em cada video).
    private fun itens(lista: List<InfoItem>, canal: String = "", canalUrl: String = "", avatar: String = ""): String =
        itensJson(lista, canal, canalUrl, avatar).toString()

    private fun itensJson(lista: List<InfoItem>, canal: String = "", canalUrl: String = "", avatar: String = ""): JSONObject {
        val a = JSONArray()
        for (it in lista) {
            if (it !is StreamInfoItem) continue
            val id = idDe(it.url)
            if (id.isEmpty()) continue
            val vivo = it.streamType == StreamType.LIVE_STREAM || it.streamType == StreamType.AUDIO_LIVE_STREAM
            val av = try { melhorImagem(it.uploaderAvatars, 176) } catch (_: Throwable) { "" }
            a.put(JSONObject()
                .put("id", id)
                .put("titulo", it.name ?: "")
                .put("canal", it.uploaderName?.takeIf { n -> n.isNotEmpty() } ?: canal)
                .put("canalUrl", it.uploaderUrl?.takeIf { u -> u.isNotEmpty() } ?: canalUrl)
                .put("avatar", av.ifEmpty { avatar })
                .put("duracao", it.duration)
                .put("vivo", if (vivo) 1 else 0)
                .put("quando", quando(it))
                .put("views", try { it.viewCount } catch (_: Throwable) { -1L })
                .put("short", if (ehShort(it)) 1 else 0)
                .put("capa", melhorImagem(it.thumbnails, 480)))
            if (a.length() >= 40) break
        }
        return JSONObject().put("itens", a)
    }

    // INSCRICOES: o RSS de cada canal (uma requisicao leve por canal, como o
    // NewPipe faz no "feed rapido"), seis por vez, juntado pela data. Shorts
    // vem marcados; o C esconde com "Esconder Shorts" (ligado por padrao).
    private fun ultimosDoCanal(url: String): List<StreamInfoItem> = try {
        val ex = ServiceList.YouTube.getFeedExtractor(url) ?: throw IllegalStateException("sem feed")
        ex.fetchPage()
        ex.initialPage.items.filterIsInstance<StreamInfoItem>().take(15)
    } catch (t: Throwable) {
        Log.i(TAG, "[legacytube] feed de $url: ${t.javaClass.simpleName}")
        emptyList()
    }

    private fun feed(arg: String): String {
        val urls = arg.split('\n').map { it.trim() }.filter { it.isNotEmpty() }.distinct().take(60)
        if (urls.isEmpty()) return JSONObject().put("itens", JSONArray()).toString()
        val pool = Executors.newFixedThreadPool(6)
        try {
            val futuros = urls.map { u -> pool.submit(Callable { ultimosDoCanal(u) }) }
            val todos = futuros.flatMap { f -> try { f.get(30, TimeUnit.SECONDS) } catch (_: Throwable) { emptyList() } }
            if (todos.isEmpty()) return erro("nenhum canal respondeu")
            return itens(todos.sortedByDescending { quando(it) })
        } finally {
            pool.shutdownNow()
        }
    }

    // A PAGINA DO CANAL: a aba de videos (com duracao); sem ela, o RSS.
    private fun canal(url: String): String {
        val info = ChannelInfo.getInfo(ServiceList.YouTube, url)
        val avatar = melhorImagem(info.avatars, 176)
        val lista: List<InfoItem> = try {
            val aba = info.tabs.firstOrNull { it.contentFilters.contains(ChannelTabs.VIDEOS) }
            if (aba != null) ChannelTabInfo.getInfo(ServiceList.YouTube, aba).relatedItems else emptyList()
        } catch (t: Throwable) {
            Log.i(TAG, "[legacytube] aba de videos: ${t.javaClass.simpleName}")
            emptyList()
        }
        val itensCanal = lista.ifEmpty { ultimosDoCanal(url) }
        return itens(itensCanal, info.name ?: "", info.url ?: url, avatar)
    }

    // PH Sports (step 7): checa a aba Ao vivo (LIVESTREAMS) de um ou mais canais
    // oficiais separados por '|' e devolve os streams ao vivo no momento.
    private fun canalVivo(urlsArg: String): String {
        val urls = urlsArg.split('|', '\n').map { it.trim() }.filter { it.startsWith("http") }.take(4)
        if (urls.isEmpty()) return erro("nenhum canal")
        val vivos = mutableListOf<InfoItem>()
        for (u in urls) {
            try {
                val info = ChannelInfo.getInfo(ServiceList.YouTube, u)
                val aba = info.tabs.firstOrNull { it.contentFilters.contains(ChannelTabs.LIVESTREAMS) }
                if (aba != null) {
                    val tabItems = ChannelTabInfo.getInfo(ServiceList.YouTube, aba).relatedItems
                    for (it in tabItems) {
                        if (it is StreamInfoItem &&
                            (it.streamType == StreamType.LIVE_STREAM || it.streamType == StreamType.AUDIO_LIVE_STREAM)) {
                            vivos.add(it)
                        }
                    }
                }
            } catch (t: Throwable) {
                Log.i(TAG, "[legacytube] canal_vivo: ${t.javaClass.simpleName}")
            }
        }
        return itens(vivos)
    }

    private fun temFaixas(initEnd: Int, indexEnd: Int) = initEnd > 0 && indexEnd > 0

    // ESCOLHA DO VIDEO (step 3, LtQualidade.kt): todo video-only com faixas
    // (H.264 e AV1 em MP4, VP9 em WebM), na escada do que este aparelho decodifica
    // em hardware. Antes era so H.264.
    private fun opcoesVideo(lista: List<VideoStream>): List<Pair<LtQualidade.Opcao, VideoStream>> =
        lista.mapNotNull { v ->
            if (!v.isUrl || v.deliveryMethod != DeliveryMethod.PROGRESSIVE_HTTP || !temFaixas(v.initEnd, v.indexEnd)) {
                return@mapNotNull null
            }
            if (v.format != MediaFormat.MPEG_4 && v.format != MediaFormat.WEBM) return@mapNotNull null
            val f = LtQualidade.Familia.de(v.codec) ?: return@mapNotNull null
            val c = (v.codec ?: "").lowercase(Locale.ROOT)
            // VP9 perfil 2 ("vp09.02...") e AV1 de 10 bits ("av01.0.08M.10..."): HDR.
            val hdr = c.startsWith("vp09.02") || (c.startsWith("av01") && c.split('.').getOrNull(3) == "10")
            LtQualidade.Opcao(v.itag, v.width, v.height, v.fps, f, hdr, v.bitrate) to v
        }

    private fun melhorVideo(lista: List<VideoStream>, maxAltura: Int): VideoStream? =
        lista.filter {
            it.isUrl && it.deliveryMethod == DeliveryMethod.PROGRESSIVE_HTTP && it.format == MediaFormat.MPEG_4 &&
                (it.codec ?: "").startsWith("avc1") && it.height in 1..maxAltura && temFaixas(it.initEnd, it.indexEnd)
        }.maxWithOrNull(compareBy<VideoStream>({ it.height }, { it.fps }, { it.bitrate }))

    // LEGENDAS: as feitas por gente, e a automatica do idioma falado, em WebVTT
    // (o ExoPlayer le direto do .mpd; a escolha fica no seletor de legendas do player).
    // TRADUCAO AUTOMATICA (step 3): `traduzir` = idioma ("en") que a pessoa quer
    // e o video nao tem; o YouTube traduz a legenda original com &tlang=.
    private fun legendas(lista: List<SubtitlesStream>, traduzir: String): List<Pair<SubtitlesStream, String>> {
        val vtt = lista.filter { it.isUrl && it.format == MediaFormat.VTT && !it.content.isNullOrEmpty() }
        val manuais = vtt.filter { !it.isAutoGenerated }.distinctBy { it.languageTag }.take(12)
        val auto = vtt.filter { it.isAutoGenerated }.distinctBy { it.languageTag }.take(2)
        val r = (manuais + auto).map { it to "" }.toMutableList()
        val alvo = traduzir.lowercase(Locale.ROOT).take(8)
        if (alvo.isNotEmpty() && r.none { (s, _) -> (s.languageTag ?: "").lowercase(Locale.ROOT).startsWith(alvo) }) {
            val origem = manuais.firstOrNull() ?: auto.firstOrNull()
            if (origem != null) r.add(origem to alvo)
        }
        return r
    }

    private fun legendasXml(l: List<Pair<SubtitlesStream, String>>): String {
        val b = StringBuilder()
        l.forEachIndexed { i, (s, tlang) ->
            val orig = s.languageTag ?: "und"
            val tag = if (tlang.isNotEmpty()) tlang else orig
            val nomeOrig = try { s.displayLanguageName } catch (_: Throwable) { null } ?: orig
            val nome = if (tlang.isNotEmpty()) {
                val alvo = try { Locale(tlang).getDisplayLanguage(Locale(tlang)) } catch (_: Throwable) { "" }.ifEmpty { tlang }
                "$alvo \u00b7 ${orig.substringBefore('-')} \u2192 $tlang"
            } else nomeOrig + if (s.isAutoGenerated) " (auto)" else ""
            val url = if (tlang.isEmpty()) s.content else s.content + (if (s.content.contains('?')) "&" else "?") + "tlang=" + tlang
            b.append("<AdaptationSet mimeType=\"text/vtt\" contentType=\"text\" lang=\"${xml(tag)}\">\n")
            b.append("<Role schemeIdUri=\"urn:mpeg:dash:role:2011\" value=\"subtitle\"/>\n")
            b.append("<Label>${xml(nome)}</Label>\n")
            b.append("<Representation id=\"s$i\" bandwidth=\"256\"><BaseURL>${xml(url)}</BaseURL></Representation>\n")
            b.append("</AdaptationSet>\n")
        }
        return b.toString()
    }

    private fun melhorAudio(lista: List<AudioStream>, comFaixas: Boolean): AudioStream? =
        lista.filter {
            it.isUrl && it.deliveryMethod == DeliveryMethod.PROGRESSIVE_HTTP && it.format == MediaFormat.M4A &&
                (!comFaixas || temFaixas(it.initEnd, it.indexEnd)) &&
                (it.audioTrackType == null || it.audioTrackType == AudioTrackType.ORIGINAL)
        }.maxByOrNull { if (it.averageBitrate > 0) it.averageBitrate else it.bitrate }

    // QUALIDADE DO AUDIO DA LEGACYMUSIC (Ajustes > LegacyMusic > Qualidade do
    // audio): 0 Alta = o maior bitrate entre AAC (M4A) e Opus (WebM; so se a TV
    // tem decodificador de Opus); 1 Normal = o AAC mais perto de 128 kbps;
    // 2 Economia de dados = o menor. O YouTube Music nao serve FLAC, Hi-Res,
    // Dolby Atmos nem DTS: o que toca volta em "codec"/"kbps" para a tela.
    private fun taxaDe(a: AudioStream) = if (a.averageBitrate > 0) a.averageBitrate else a.bitrate

    @Volatile private var opusTv: Boolean? = null
    private fun temOpus(): Boolean = opusTv ?: try {
        android.media.MediaCodecList(android.media.MediaCodecList.REGULAR_CODECS).codecInfos
            .any { !it.isEncoder && it.supportedTypes.any { t -> t.equals("audio/opus", true) } }
    } catch (_: Throwable) { false }.also { opusTv = it }

    private fun audioMusica(lista: List<AudioStream>, qualidade: Int): AudioStream? {
        val ok = lista.filter {
            it.isUrl && it.deliveryMethod == DeliveryMethod.PROGRESSIVE_HTTP &&
                (it.audioTrackType == null || it.audioTrackType == AudioTrackType.ORIGINAL)
        }
        val m4a = ok.filter { it.format == MediaFormat.M4A }
        val opus = if (temOpus()) ok.filter { it.format == MediaFormat.WEBMA_OPUS } else emptyList()
        return when (qualidade) {
            1 -> m4a.minByOrNull { kotlin.math.abs(taxaDe(it) - 128_000) } ?: opus.maxByOrNull { taxaDe(it) }
            2 -> (m4a + opus).filter { taxaDe(it) > 0 }.minByOrNull { taxaDe(it) } ?: m4a.firstOrNull()
            else -> (m4a + opus).maxByOrNull { taxaDe(it) }
        } ?: melhorAudio(lista, false)
    }

    // "PARA VOCE" DA LEGACYMUSIC (src/lmparavoce.c): uma linha por sinal da
    // pessoa — "l <id>" (musica curtida/salva), "r <id>" (radio que ela
    // comecou), "a <url do canal>" (artista que ela segue). Curtidas e radios
    // trazem a mistura do YouTube Music de cada um (as primeiras musicas depois
    // da semente); artistas, os envios novos do canal. Tudo intercalado, sem
    // repetir nem devolver as sementes, no maximo 30.
    private fun paraVoce(arg: String): String {
        val linhas = arg.split('\n').map { it.trim() }.filter { it.length > 2 }.take(8)
        if (linhas.isEmpty()) return JSONObject().put("itens", JSONArray()).toString()
        val sementes = linhas.filter { it[0] != 'a' }.map { it.substring(2).trim() }.toSet()
        val pool = Executors.newFixedThreadPool(4)
        try {
            val futuros = linhas.map { l ->
                pool.submit(Callable<List<StreamInfoItem>> {
                    try {
                        val v = l.substring(2).trim()
                        if (l[0] == 'a') ultimosDoCanal(v).sortedByDescending { quando(it) }.take(6)
                        else radioItens(v).take(10)
                    } catch (t: Throwable) {
                        Log.i(TAG, "[legacymusic] para voce ${l[0]}: ${t.javaClass.simpleName}")
                        emptyList()
                    }
                })
            }
            val listas = futuros.map { f -> try { f.get(25, TimeUnit.SECONDS) } catch (_: Throwable) { emptyList() } }
            val vistos = HashSet<String>(sementes)
            val saida = ArrayList<InfoItem>()
            var i = 0
            while (saida.size < 30 && listas.any { it.size > i }) {
                for (l in listas) {
                    val item = l.getOrNull(i) ?: continue
                    val id = idDe(item.url)
                    if (id.isEmpty() || !vistos.add(id) || item.url.contains("/shorts/")) continue
                    saida.add(item)
                    if (saida.size >= 30) break
                }
                i++
            }
            if (saida.isEmpty()) return erro("nada para voce ainda")
            return itens(saida)
        } finally {
            pool.shutdownNow()
        }
    }

    private fun radioItens(id0: String): List<StreamInfoItem> {
        val id = id0.filter { it.isLetterOrDigit() || it == '-' || it == '_' }.take(16)
        if (id.isEmpty()) return emptyList()
        for (lista in listOf("RDAMVM$id", "RD$id")) {
            try {
                val ex = comPais(ServiceList.YouTube.getPlaylistExtractor("https://www.youtube.com/watch?v=$id&list=$lista"))
                ex.fetchPage()
                val l = PlaylistInfo.getInfo(ex).relatedItems.filterIsInstance<StreamInfoItem>()
                    .filter { idDe(it.url) != id }
                if (l.isNotEmpty()) return l
            } catch (_: Throwable) {}
        }
        return emptyList()
    }

    // LETRA PELAS LEGENDAS DO YOUTUBE (src/lmletra.c, quando o LRCLIB nao tem):
    // so legenda feita por gente (a automatica de musica e "[Musica]"), em
    // WebVTT, o texto cru (o C le os tempos). No maximo 200 KB.
    private fun letraYoutube(arg: String): String {
        val id = arg.filter { it.isLetterOrDigit() || it == '-' || it == '_' }.take(16)
        if (id.isEmpty()) return erro("sem id")
        val info = infoDe(id)
        val vtt = info.subtitles.filter { it.isUrl && it.format == MediaFormat.VTT && !it.isAutoGenerated && !it.content.isNullOrEmpty() }
        val s = vtt.firstOrNull() ?: return erro("sem legenda")
        val req = okhttp3.Request.Builder().url(s.content).header("User-Agent", UA_NAVEGADOR).build()
        http.newCall(req).execute().use { r ->
            if (!r.isSuccessful) return erro("HTTP ${r.code}")
            val corpo = r.body?.string() ?: return erro("vazia")
            return JSONObject().put("vtt", corpo.take(200_000)).put("lingua", s.languageTag ?: "").toString()
        }
    }

    // FAIXAS DE AUDIO (step 3 + Opus/AAC): original, dublado, dublado
    // automaticamente (xtags "acont=dubbed-auto"), descritivo. Inclui M4A (AAC)
    // e WebM Opus (quando o aparelho tem decodificador de Opus) com faixas.
    private fun audiosDash(lista: List<AudioStream>): List<AudioStream> {
        val comOpus = temOpus()
        return lista.filter {
            it.isUrl && it.deliveryMethod == DeliveryMethod.PROGRESSIVE_HTTP &&
                (it.format == MediaFormat.M4A || (comOpus && it.format == MediaFormat.WEBMA_OPUS)) &&
                temFaixas(it.initEnd, it.indexEnd)
        }
    }

    private fun audioCodecRotulo(a: AudioStream): String =
        if (a.format == MediaFormat.WEBMA_OPUS) "Opus" else "AAC"

    private fun audioChave(a: AudioStream): String =
        "${a.audioTrackId ?: ""}#${if (a.format == MediaFormat.WEBMA_OPUS) "opus" else "aac"}"

    private fun taxa(a: AudioStream) = if (a.averageBitrate > 0) a.averageBitrate else a.bitrate

    private fun tipoFaixa(a: AudioStream): String {
        val x = try { a.itagItem?.xtags ?: "" } catch (_: Throwable) { "" }
        if (x.contains("dubbed-auto")) return "auto"
        return when (a.audioTrackType) {
            AudioTrackType.ORIGINAL -> "original"
            AudioTrackType.DUBBED -> "dublado"
            AudioTrackType.DESCRIPTIVE -> "descritivo"
            AudioTrackType.SECONDARY -> "secundario"
            else -> ""
        }
    }

    private fun linguaFaixa(a: AudioStream): String =
        (a.audioLocale?.language ?: a.audioTrackId?.substringBefore('.') ?: "").lowercase(Locale.ROOT)

    // pref: "id:<audioTrackId>#<codec>" ou "id:<audioTrackId>" (escolhida no menu
    // do player), "lang:<xx>" (o ajuste Idioma do audio) ou "" (a original).
    private fun escolherAudio(lista: List<AudioStream>, pref: String): AudioStream? {
        if (lista.isEmpty()) return null
        if (pref.startsWith("id:")) {
            val id = pref.substring(3)
            lista.filter { audioChave(it) == id }.maxByOrNull { taxa(it) }?.let { return it }
            val base = id.substringBefore('#')
            lista.filter { (it.audioTrackId ?: "") == base }.maxByOrNull { taxa(it) }?.let { return it }
        }
        if (pref.startsWith("lang:")) {
            val l = pref.substring(5).lowercase(Locale.ROOT)
            val daLingua = lista.filter { linguaFaixa(it) == l }
            (daLingua.filter { it.audioTrackType == AudioTrackType.ORIGINAL }.ifEmpty {
                daLingua.filter { tipoFaixa(it) == "dublado" }.ifEmpty { daLingua.filter { tipoFaixa(it) != "descritivo" } }
            }).maxByOrNull { taxa(it) }?.let { return it }
        }
        return lista.filter { it.audioTrackType == null || it.audioTrackType == AudioTrackType.ORIGINAL }
            .maxByOrNull { taxa(it) } ?: lista.maxByOrNull { taxa(it) }
    }

    private fun xml(s: String) = s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;").replace("\"", "&quot;")

    private fun mpd(v: VideoStream, a: AudioStream, duracao: Long, subs: List<Pair<SubtitlesStream, String>>): String {
        val taxa = a.itagItem?.sampleRate?.takeIf { it > 0 } ?: 44100
        val canais = a.itagItem?.audioChannels?.takeIf { it > 0 } ?: 2
        val fps = if (v.fps > 0) v.fps else 30
        val mime = if (v.format == MediaFormat.WEBM) "video/webm" else "video/mp4"
        val audioMime = if (a.format == MediaFormat.WEBMA_OPUS) "audio/webm" else "audio/mp4"
        val audioCodec = a.codec ?: if (a.format == MediaFormat.WEBMA_OPUS) "opus" else "mp4a.40.2"
        val lang = a.audioLocale?.toLanguageTag()?.takeIf { it.isNotEmpty() && it != "und" }
        return """<?xml version="1.0" encoding="UTF-8"?>
<MPD xmlns="urn:mpeg:dash:schema:mpd:2011" profiles="urn:mpeg:dash:profile:isoff-on-demand:2011" type="static" mediaPresentationDuration="PT${duracao}S" minBufferTime="PT1.5S">
<Period>
<AdaptationSet mimeType="$mime" contentType="video" subsegmentAlignment="true">
<Representation id="v" codecs="${xml(v.codec ?: "avc1.4d401f")}" bandwidth="${maxOf(v.bitrate, 1)}" width="${v.width}" height="${v.height}" frameRate="$fps">
<BaseURL>${xml(v.content)}</BaseURL>
<SegmentBase indexRange="${v.indexStart}-${v.indexEnd}"><Initialization range="${v.initStart}-${v.initEnd}"/></SegmentBase>
</Representation>
</AdaptationSet>
<AdaptationSet mimeType="$audioMime" contentType="audio" subsegmentAlignment="true"${if (lang != null) " lang=\"${xml(lang)}\"" else ""}>
<Representation id="a" codecs="${xml(audioCodec)}" bandwidth="${maxOf(taxa(a), 1)}" audioSamplingRate="$taxa">
<AudioChannelConfiguration schemeIdUri="urn:mpeg:dash:23003:3:audio_channel_configuration:2011" value="$canais"/>
<BaseURL>${xml(a.content)}</BaseURL>
<SegmentBase indexRange="${a.indexStart}-${a.indexEnd}"><Initialization range="${a.initStart}-${a.initEnd}"/></SegmentBase>
</Representation>
</AdaptationSet>
${legendasXml(subs)}</Period>
</MPD>
"""
    }

    // O User-Agent que o googlevideo espera para a URL que o cliente gerou.
    private fun uaPara(url: String): String = try {
        if (YoutubeParsingHelper.isVisionOsStreamingUrl(url)) YoutubeParsingHelper.getVisionOsUserAgent(null)
        else UA_NAVEGADOR
    } catch (_: Throwable) { UA_NAVEGADOR }

    private fun textoSimples(html: String?): String {
        if (html.isNullOrEmpty()) return ""
        return try {
            android.text.Html.fromHtml(html, android.text.Html.FROM_HTML_MODE_LEGACY).toString()
        } catch (_: Throwable) { html.replace(Regex("<[^>]*>"), " ") }
            .replace('\u00a0', ' ').replace(Regex("[ \\t]+"), " ").trim()
    }

    // Ate `max` bytes de UTF-8 (o C guarda em tamanho fixo), num caractere
    // inteiro, e "…" quando sobrou texto: quem le sabe que ha mais no YouTube.
    private fun cortar(s: String, max: Int): String {
        var bytes = 0
        var i = 0
        var cabe = 0   // ate aqui ainda ha lugar para o "…"
        while (i < s.length) {
            val cp = s.codePointAt(i)
            bytes += if (cp < 0x80) 1 else if (cp < 0x800) 2 else if (cp < 0x10000) 3 else 4
            if (bytes > max) return s.substring(0, cabe).trimEnd() + "…"
            i += Character.charCount(cp)
            if (bytes <= max - 3) cabe = i
        }
        return s
    }

    // EXTRAS DO PLAYER (step 3): a escada, as faixas de audio, os capitulos, as
    // curtidas, a descricao e o storyboard da barra. O menu do player (src/ltmenu.c)
    // le tudo da mesma resposta do "resolver".
    private fun extras(r: JSONObject, info: StreamInfo, escada: List<LtQualidade.Opcao>, atualItag: Int, autoItag: Int,
                       faixas: List<AudioStream>, audioAtual: AudioStream?, fraco: Boolean, tela: Int) {
        r.put("likes", try { info.likeCount } catch (_: Throwable) { -1L })
            .put("views", try { info.viewCount } catch (_: Throwable) { -1L })
            .put("inscritos", try { info.uploaderSubscriberCount } catch (_: Throwable) { -1L })
            .put("fraco", if (fraco) 1 else 0)
            .put("tela", tela)
            .put("atualItag", atualItag)
            .put("autoItag", autoItag)
            .put("audioAtual", audioAtual?.let { audioChave(it) } ?: "")
            .put("descricao", cortar(textoSimples(try { info.description?.content() } catch (_: Throwable) { null }), 11900))
        val q = JSONArray()
        // Teto de 24 (o C): a da Automatica e a que toca nunca ficam de fora.
        val protegidas = setOf(autoItag, atualItag) - 0
        var lista: List<LtQualidade.Opcao> = escada.take(24)
        val faltam = escada.drop(24).filter { it.itag in protegidas }
        if (faltam.isNotEmpty()) {
            val base = lista.toMutableList()
            var k = base.size - 1
            repeat(faltam.size) {
                while (k >= 0 && base[k].itag in protegidas) k--
                if (k >= 0) { base.removeAt(k); k-- }
            }
            lista = base + faltam   // vem depois das 24 na escada: a ordem fica
        }
        for (o in lista) {
            q.put(JSONObject().put("itag", o.itag).put("h", o.altura).put("fps", o.fps)
                .put("codec", o.familia.rotulo).put("hdr", if (o.hdr) 1 else 0)
                .put("kbps", (o.bitrate + 500) / 1000))
        }
        r.put("qualidades", q)
        val a = JSONArray()
        // UMA LINHA POR FAIXA (idioma/tipo), nao uma por idioma e codec: o teto
        // de 16 (LTP_AUDIO_MAX no C) cabe o dobro de dublagens. A faixa que toca
        // fica com o codec que toca (o "Atual" confere com audioAtual); as outras
        // com o preferido: Opus quando o aparelho decodifica e a faixa tem, senao AAC.
        val comOpus = temOpus()
        val porFaixa = faixas.groupBy { it.audioTrackId ?: "" }
        for ((faixa, l) in porFaixa) {
            val f = audioAtual?.takeIf { (it.audioTrackId ?: "") == faixa && l.contains(it) }
                ?: (if (comOpus) l.filter { it.format == MediaFormat.WEBMA_OPUS }.maxByOrNull { taxa(it) } else null)
                ?: l.filter { it.format == MediaFormat.M4A }.maxByOrNull { taxa(it) }
                ?: l.maxByOrNull { taxa(it) } ?: continue
            val chave = audioChave(f)
            val nome = f.audioTrackName?.takeIf { it.isNotEmpty() }
                ?: f.audioLocale?.let { loc -> loc.getDisplayLanguage(loc) }?.takeIf { it.isNotEmpty() }
                ?: f.audioTrackId?.takeIf { it.isNotEmpty() }
                ?: "Original"
            val kbps = (taxa(f) + 500) / 1000
            a.put(JSONObject().put("id", chave).put("nome", nome.take(60)).put("tipo", tipoFaixa(f))
                .put("codec", audioCodecRotulo(f)).put("kbps", kbps))
            if (a.length() >= 16) break
        }
        r.put("audios", a)
        val c = JSONArray()
        try {
            for (s in info.streamSegments ?: emptyList()) {
                c.put(JSONObject().put("t", s.startTimeSeconds).put("nome", (s.title ?: "").take(90)))
                if (c.length() >= 60) break
            }
        } catch (_: Throwable) {}
        r.put("capitulos", c)
        // STORYBOARD: o maior conjunto com quadros de ate 320 px e ate 100 folhas.
        try {
            val sb = (info.previewFrames ?: emptyList())
                .filter { it.urls.isNotEmpty() && it.urls.size <= 100 && it.frameWidth > 0 && it.durationPerFrame > 0 }
                .let { l -> l.filter { it.frameWidth <= 320 }.maxByOrNull { it.frameWidth } ?: l.minByOrNull { it.frameWidth } }
            if (sb != null) {
                r.put("sbW", sb.frameWidth).put("sbH", sb.frameHeight).put("sbN", sb.totalCount)
                    .put("sbMs", sb.durationPerFrame).put("sbX", sb.framesPerPageX).put("sbY", sb.framesPerPageY)
                    .put("sbUrls", JSONArray(sb.urls))
            }
        } catch (_: Throwable) {}
    }

    // Dois pedidos podem terminar juntos (a pessoa desistiu de um video e escolheu
    // outro): o numero e a limpeza da pasta sao de um de cada vez.
    private val mpdTrava = Any()
    private var mpdSeq = 0

    // arg: "id|altura|legendas|formato|fraco|itag|audio|traduzir". altura 0 =
    // Automatica (a tela); formato e fraco como em LtQualidade; itag = a opcao
    // escolhida no menu do player (0 = pela regra); audio = "id:<faixa>" /
    // "lang:<xx>" / ""; traduzir = idioma da legenda traduzida ("" = nenhuma).
    // Os tres primeiros sao os de antes (a LegacyMusic manda so eles).
    private fun resolver(ctx: Context, arg: String, musica: Boolean): String {
        val partes = arg.split('|')
        val id = partes[0]
        val alturaPedida = partes.getOrNull(1)?.toIntOrNull() ?: 1080
        val maxAltura = if (alturaPedida == 0) 0 else alturaPedida.coerceIn(144, 2160)
        val comLegendas = partes.getOrNull(2) != "0"
        val formato = partes.getOrNull(3)?.toIntOrNull() ?: 0
        val fracoPedido = partes.getOrNull(4)?.toIntOrNull() ?: 2
        val itagPedido = partes.getOrNull(5)?.toIntOrNull() ?: 0
        val audioPref = partes.getOrNull(6) ?: ""
        val traduzir = partes.getOrNull(7) ?: ""
        val retry403 = partes.getOrNull(8)?.toIntOrNull() ?: 0
        val info = infoDe(id, forcarNovo = retry403 > 0)
        val capa = info.thumbnails.filter { it.height in 1..720 }.maxByOrNull { it.height }
            ?: info.thumbnails.lastOrNull()
        val r = JSONObject()
            .put("titulo", info.name ?: "")
            .put("canal", info.uploaderName ?: "")
            .put("duracao", info.duration)
            .put("capa", capa?.url ?: "")
            .put("canalUrl", info.uploaderUrl ?: "")
        val vivo = info.streamType == StreamType.LIVE_STREAM || info.streamType == StreamType.AUDIO_LIVE_STREAM
        if (vivo && !info.hlsUrl.isNullOrEmpty()) {
            return r.put("url", info.hlsUrl).put("ua", uaPara(info.hlsUrl)).put("vivo", true).put("modo", "hls").toString()
        }
        if (musica) {
            val qualidade = partes.getOrNull(3)?.toIntOrNull() ?: 0
            val a = audioMusica(info.audioStreams, qualidade) ?: return erro("sem audio M4A")
            val opus = a.format == MediaFormat.WEBMA_OPUS
            val br = if (a.averageBitrate > 0) a.averageBitrate else a.bitrate
            return r.put("url", a.content).put("ua", uaPara(a.content)).put("modo", "audio")
                .put("codec", if (opus) "Opus" else "AAC").put("kbps", (br + 500) / 1000).toString()
        }
        val fraco = fracoPedido == 1 || (fracoPedido == 2 && LtQualidade.ramFraca(ctx))
        val tela = LtQualidade.alturaTela(ctx)
        val hdrOk = !fraco && LtQualidade.telaHdr(ctx)
        val pares = opcoesVideo(info.videoOnlyStreams)
        var escada = LtQualidade.escadaCompleta(pares.map { it.first }, formato, hdrOk) { LtQualidade.decodifica(it) }
        // Nenhum decodificador em hardware respondeu (lista vazia no aparelho):
        // o H.264 de sempre, ate 720p, para nunca ficar sem video.
        if (escada.isEmpty()) {
            escada = LtQualidade.escada(pares.map { it.first }, 3, true, false) { true }
        }
        val escadaAuto = if (fraco) {
            LtQualidade.escada(pares.map { it.first }, formato, true, false) { LtQualidade.decodifica(it) }.ifEmpty { escada }
        } else {
            LtQualidade.escada(pares.map { it.first }, formato, false, hdrOk) { LtQualidade.decodifica(it) }.ifEmpty { escada }
        }
        val auto = LtQualidade.automatica(escadaAuto, tela, maxAltura)
        escada = LtQualidade.comOpcao(escada, auto)
        val escolhida = escada.firstOrNull { it.itag == itagPedido } ?: auto
        val v = escolhida?.let { e -> pares.firstOrNull { it.first.itag == e.itag }?.second }
            ?: melhorVideo(info.videoOnlyStreams, if (maxAltura > 0) maxAltura else 1080)
        val faixas = audiosDash(info.audioStreams)
        // Mantem o mesmo cliente (VisionOS vs Web) entre video e audio no .mpd
        // para o User-Agent bater nas duas faixas e evitar HTTP 403 no meio do video.
        val vVis = v?.let { try { YoutubeParsingHelper.isVisionOsStreamingUrl(it.content) } catch (_: Throwable) { false } } ?: false
        val faixasComp = faixas.filter {
            try { YoutubeParsingHelper.isVisionOsStreamingUrl(it.content) == vVis } catch (_: Throwable) { true }
        }.ifEmpty { faixas }
        val a = escolherAudio(faixasComp, audioPref)
        extras(r, info, escada, v?.itag ?: 0, auto?.itag ?: 0, faixas, a, fraco, tela)
        // Na 2a tentativa apos HTTP 403 em DASH, tenta HLS ou progressivo muxado.
        if (retry403 >= 2) {
            if (!info.hlsUrl.isNullOrEmpty()) {
                return r.put("url", info.hlsUrl).put("ua", uaPara(info.hlsUrl)).put("modo", "hls fallback").toString()
            }
        } else if (v != null && a != null && info.duration > 0) {
            val dir = File(ctx.cacheDir, "legacytube").apply { mkdirs() }
            // Um nome por resolucao: trocar a qualidade ou o audio no player e uma
            // FONTE NOVA (o player nao reabre a mesma URL). Ficam so os ultimos (as
            // URLs vencem em horas); um pedido cancelado nao apaga o do video que abre.
            val arq = synchronized(mpdTrava) {
                dir.listFiles()?.sortedByDescending { it.lastModified() }?.drop(3)?.forEach { it.delete() }
                File(dir, "lt-$id-${++mpdSeq}.mpd")
            }
            val subs = if (!comLegendas) emptyList()
                else try { legendas(info.subtitles, traduzir) } catch (_: Throwable) { emptyList() }
            arq.writeText(mpd(v, a, info.duration, subs))
            val fam = LtQualidade.Familia.de(v.codec)?.rotulo ?: (v.codec ?: "")
            Log.i(TAG, "[legacytube] $id: ${v.height}p${if (v.fps > 30) v.fps else ""} $fam (itag ${v.itag}), " +
                "escada ${escada.joinToString(" ") { "${it.altura}${if (it.fps > 30) "p${it.fps}" else "p"}/${it.familia.rotulo}" }}, " +
                "tela ${tela}p${if (fraco) ", aparelho fraco" else ""}, audio ${a.audioTrackId ?: "unico"}")
            return r.put("url", Uri_file(arq)).put("ua", uaPara(v.content))
                .put("modo", "dash ${v.height}p $fam" + if (subs.isNotEmpty()) " +${subs.size} legenda(s)" else "").toString()
        }
        // Sem par com faixas: o progressivo de 360p que o YouTube ainda mistura.
        val teto = if (maxAltura > 0) maxAltura else 1080
        val mux = info.videoStreams.filter { it.isUrl && it.deliveryMethod == DeliveryMethod.PROGRESSIVE_HTTP }
            .let { l -> l.filter { it.height <= teto }.ifEmpty { l } }
            .maxByOrNull { it.height } ?: return erro("sem fonte tocavel")
        return r.put("url", mux.content).put("ua", uaPara(mux.content)).put("modo", "mux ${mux.height}p").toString()
    }

    // COMENTARIOS (step 3, menu do player): arg "id|0" = a primeira pagina,
    // "id|1" = a proxima do mesmo video. So leitura.
    private val comTrava = Any()
    private var comId = ""
    private var comInfo: CommentsInfo? = null
    private var comProx: Page? = null
    // As paginas de respostas dos comentarios lidos deste video (id do comentario -> pagina).
    private val comResp = java.util.concurrent.ConcurrentHashMap<String, Page>()

    private fun comentarios(arg: String): String {
        val id = arg.substringBefore('|').filter { it.isLetterOrDigit() || it == '-' || it == '_' }.take(16)
        val mais = arg.substringAfter('|', "0") == "1"
        if (id.isEmpty()) return erro("sem id")
        val r = JSONObject()
        val itens: List<CommentsInfoItem> = synchronized(comTrava) {
            val info = comInfo
            val lidos: List<CommentsInfoItem>
            if (mais && comId == id && info != null) {
                val p = comProx
                if (p == null || !Page.isValid(p)) {
                    lidos = emptyList()
                } else {
                    val pg = CommentsInfo.getMoreItems(ServiceList.YouTube, info, p)
                    comProx = pg.nextPage
                    lidos = pg.items
                }
                r.put("total", info.commentsCount)
            } else {
                val novo = CommentsInfo.getInfo(ServiceList.YouTube, "https://www.youtube.com/watch?v=$id")
                comId = id; comInfo = novo; comProx = novo.nextPage; comResp.clear()
                lidos = novo.relatedItems
                r.put("total", novo.commentsCount).put("desligados", if (novo.isCommentsDisabled) 1 else 0)
            }
            r.put("mais", if (Page.isValid(comProx)) 1 else 0)
            for (c in lidos) {
                val rid = ridDe(c)
                val p = c.replies
                if (rid.isNotEmpty() && p != null && Page.isValid(p)) comResp[rid] = p
            }
            lidos
        }
        return r.put("itens", comentariosJson(itens, 40)).toString()
    }

    // RESPOSTAS de um comentario ja lido: arg "id do video|id do comentario". A primeira pagina.
    private fun respostas(arg: String): String {
        val id = arg.substringBefore('|')
        val rid = arg.substringAfter('|', "")
        val itens = synchronized(comTrava) {
            val info = comInfo
            val p = comResp[rid]
            if (comId != id || info == null || p == null) return erro("comentario de outro video")
            CommentsInfo.getMoreItems(ServiceList.YouTube, info, p).items
        }
        return JSONObject().put("itens", comentariosJson(itens, 10)).toString()
    }

    private fun ridDe(c: CommentsInfoItem) =
        (c.commentId ?: "").filter { it.isLetterOrDigit() || it == '-' || it == '_' || it == '.' }.take(60)

    private fun comentariosJson(itens: List<CommentsInfoItem>, max: Int): JSONArray {
        val a = JSONArray()
        for (c in itens.take(max)) {
            val texto = textoSimples(try { c.commentText?.content() } catch (_: Throwable) { null })
            a.put(JSONObject()
                .put("autor", (c.uploaderName ?: "").take(60))
                .put("texto", cortar(texto, 1500))
                .put("likes", try { c.likeCount } catch (_: Throwable) { -1 })
                .put("respostas", try { c.replyCount } catch (_: Throwable) { -1 })
                .put("quando", (c.textualUploadDate ?: "").take(30))
                .put("avatar", (try { melhorImagem(c.uploaderAvatars, 88) } catch (_: Throwable) { "" }).let { if (it.length < 200) it else "" })
                .put("rid", ridDe(c).takeIf { comResp.containsKey(it) } ?: "")
                .put("fixado", if (c.isPinned) 1 else 0)
                .put("coracao", if (c.isHeartedByUploader) 1 else 0))
        }
        return a
    }

    private fun Uri_file(f: File) = "file://" + f.absolutePath
}
