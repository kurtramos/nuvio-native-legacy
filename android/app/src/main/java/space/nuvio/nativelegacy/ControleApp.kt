package space.nuvio.nativelegacy

import android.content.Context
import android.media.AudioManager
import android.net.nsd.NsdManager
import android.net.nsd.NsdServiceInfo
import android.net.wifi.WifiManager
import android.util.Log
import android.view.KeyEvent
import org.json.JSONArray
import org.json.JSONObject
import org.libsdl.app.SDLActivity
import java.io.File
import java.io.InputStream
import java.net.HttpURLConnection
import java.net.Inet4Address
import java.net.InetAddress
import java.net.NetworkInterface
import java.net.ServerSocket
import java.net.Socket
import java.net.URL
import java.security.MessageDigest
import java.security.SecureRandom
import java.util.concurrent.ConcurrentLinkedQueue
import java.util.concurrent.CopyOnWriteArrayList
import java.util.concurrent.Executors
import java.util.concurrent.ThreadPoolExecutor
import java.util.concurrent.ArrayBlockingQueue
import java.util.concurrent.TimeUnit

/**
 * The phone (or watch) as the remote, both sides, only inside the home network.
 *
 * THE TV answers on a port of its own while the person keeps it on: a page for any browser, and the
 * same few requests for our app. Nothing works without a token, and a token is only given for the
 * six digits on the TV's own screen, while that page is open; five wrong ones close it. Only
 * addresses of the home network are heard, and only when asked by our IP (no name can point here).
 * THE PHONE finds the TVs by mDNS and keeps its token for each one.
 */
object ControleApp {
    const val PORTA = 47803
    const val TIPO = "_nuvioplus._tcp."
    private const val CORPO = 4096
    private val TECLAS = mapOf("up" to KeyEvent.KEYCODE_DPAD_UP, "down" to KeyEvent.KEYCODE_DPAD_DOWN, "left" to KeyEvent.KEYCODE_DPAD_LEFT,
        "right" to KeyEvent.KEYCODE_DPAD_RIGHT, "ok" to KeyEvent.KEYCODE_DPAD_CENTER, "back" to KeyEvent.KEYCODE_BACK,
        "play" to KeyEvent.KEYCODE_MEDIA_PLAY_PAUSE, "chup" to KeyEvent.KEYCODE_CHANNEL_UP, "chdown" to KeyEvent.KEYCODE_CHANNEL_DOWN)
    // Said to the C side as they come: "home", "text|...", "search|...", "live|2", "next", "prev", "pause".
    private val PEDIDOS = setOf("home", "text", "search", "live", "next", "prev", "pause", "game")

    @Volatile private var servidor: ServerSocket? = null
    @Volatile private var estado = "{}"
    @Volatile private var textos = "{}"
    @Volatile private var codigo = ""
    @Volatile private var erros = 0
    @Volatile private var ouvido = 0L
    private var pagina: File? = null
    private val fila = ConcurrentLinkedQueue<String>()
    private var anuncio: NsdManager.RegistrationListener? = null

    fun chamar(act: NuvioActivity, acao: String, arg: String): String {
        when (acao) {
            // --- the TV
            "ligar" -> { val j = JSONObject(arg); pagina = File(j.optString("pagina")); textos = j.optJSONObject("textos")?.toString() ?: "{}"; ligar(act) }
            "desligar" -> desligar(act)
            "codigo" -> { codigo = if (arg == "0") "" else "%06d".format(SecureRandom().nextInt(1_000_000)); erros = 0; return situacao(act) }
            "situacao" -> return situacao(act)
            "esquecer" -> { esquecer(act, arg); return situacao(act) }
            "passo" -> {          // the state goes up, what the phones asked comes down
                if (arg.isNotEmpty()) estado = arg
                val a = JSONArray()
                while (a.length() < 20) a.put(fila.poll() ?: break)
                return JSONObject().put("uso", if (System.currentTimeMillis() - ouvido < 6000) 1 else 0).put("p", a).toString()
            }
            // --- the phone
            "achar" -> return ControleCliente.achar(act)
            "parear" -> return ControleCliente.parear(act, arg)
            "mandar" -> { ControleCliente.mandar(act, arg); return "{\"ok\":1}" }
            "ler" -> return ControleCliente.ler(act, arg)
            "tchau" -> ControleCliente.esquecer(act, arg)
        }
        return "{\"ok\":1}"
    }

    // --- who may ---------------------------------------------------------------------------
    private fun prefs(c: Context) = c.getSharedPreferences("controle", Context.MODE_PRIVATE)
    private fun pares(c: Context): JSONArray = try { JSONArray(prefs(c).getString("pares", "[]")) } catch (_: Exception) { JSONArray() }
    internal fun resumo(s: String): String = MessageDigest.getInstance("SHA-256").digest(s.toByteArray()).joinToString("") { "%02x".format(it) }
    private fun esquecer(c: Context, id: String) {
        val v = pares(c); val n = JSONArray()
        for (i in 0 until v.length()) if (v.getJSONObject(i).optString("id") != id) n.put(v.getJSONObject(i))
        prefs(c).edit().putString("pares", n.toString()).apply()
    }
    private fun conhece(c: Context, token: String): Boolean {
        if (token.length != 48) return false
        val h = resumo(token); val v = pares(c)
        for (i in 0 until v.length()) if (v.getJSONObject(i).optString("h") == h) return true
        return false
    }
    private fun novo(c: Context, nome: String): String {
        val b = ByteArray(24); SecureRandom().nextBytes(b)
        val t = b.joinToString("") { "%02x".format(it) }
        val v = pares(c); val n = JSONArray()
        for (i in maxOf(0, v.length() - 9) until v.length()) n.put(v.getJSONObject(i))      // ten at most: the oldest leaves
        n.put(JSONObject().put("id", resumo(t).take(12)).put("h", resumo(t)).put("n", nome.filter { it >= ' ' && it != '<' }.take(40).ifBlank { "Phone" }))
        prefs(c).edit().putString("pares", n.toString()).apply()
        return t
    }
    internal fun deCasa(a: InetAddress) = a.isLoopbackAddress || a.isSiteLocalAddress || a.isLinkLocalAddress ||
        (a.address.size == 16 && (a.address[0].toInt() and 0xFE) == 0xFC)
    fun meuIp(): String = try {
        NetworkInterface.getNetworkInterfaces().toList().filter { it.isUp && !it.isLoopback && !it.name.startsWith("tun") && !it.name.startsWith("rmnet") }
            .sortedBy { if (it.name.startsWith("eth")) 0 else if (it.name.startsWith("wlan")) 1 else 2 }
            .flatMap { it.inetAddresses.toList() }.firstOrNull { it is Inet4Address && it.isSiteLocalAddress }?.hostAddress ?: ""
    } catch (_: Exception) { "" }
    private fun situacao(c: Context): String {
        val v = pares(c); val n = JSONArray()
        for (i in 0 until v.length()) n.put(JSONObject().put("id", v.getJSONObject(i).optString("id")).put("n", v.getJSONObject(i).optString("n")))
        return JSONObject().put("no", if (servidor != null) 1 else 0).put("ip", meuIp()).put("porta", servidor?.localPort ?: 0).put("codigo", codigo).put("pares", n).toString()
    }

    // --- the server ------------------------------------------------------------------------
    private fun ligar(act: NuvioActivity) {
        if (servidor != null) return
        val s = try { ServerSocket(PORTA, 16) } catch (_: Exception) { try { ServerSocket(0, 16) } catch (e: Exception) { Log.w("nuvio", "[controle] ${e.javaClass.simpleName}"); return } }
        servidor = s
        val fios = ThreadPoolExecutor(1, 6, 20, TimeUnit.SECONDS, ArrayBlockingQueue(24), ThreadPoolExecutor.DiscardPolicy())
        Thread({
            while (!s.isClosed) try {
                val c = s.accept()
                if (!deCasa(c.inetAddress)) { c.close(); continue }
                c.soTimeout = 15000; c.tcpNoDelay = true
                fios.execute { try { atender(act, c) } catch (_: Exception) {} finally { try { c.close() } catch (_: Exception) {} } }
            } catch (_: Exception) { if (s.isClosed) break }
            fios.shutdownNow()
        }, "nv-controle").start()
        try {
            val l = object : NsdManager.RegistrationListener {
                override fun onServiceRegistered(i: NsdServiceInfo) {}
                override fun onRegistrationFailed(i: NsdServiceInfo, e: Int) { Log.w("nuvio", "[controle] mDNS $e") }
                override fun onServiceUnregistered(i: NsdServiceInfo) {}
                override fun onUnregistrationFailed(i: NsdServiceInfo, e: Int) {}
            }
            (act.applicationContext.getSystemService(Context.NSD_SERVICE) as NsdManager).registerService(NsdServiceInfo().apply {
                var n = Transmissao.nomeNaConta(act).ifBlank { "Nuvio Legacy+" }
                while (n.toByteArray().size > 60) n = n.dropLast(1)
                serviceName = n; serviceType = TIPO; port = s.localPort
            }, NsdManager.PROTOCOL_DNS_SD, l)
            anuncio = l
        } catch (e: Exception) { Log.w("nuvio", "[controle] mDNS ${e.javaClass.simpleName}") }
        Log.i("nuvio", "[controle] no ar porta=${s.localPort}")
    }
    fun encerrar(act: NuvioActivity) = desligar(act)
    private fun desligar(act: NuvioActivity) {
        try { servidor?.close() } catch (_: Exception) {}
        servidor = null; codigo = ""; fila.clear()
        anuncio?.let { try { (act.applicationContext.getSystemService(Context.NSD_SERVICE) as NsdManager).unregisterService(it) } catch (_: Exception) {} }
        anuncio = null
    }

    internal class Pedido(val metodo: String, val caminho: String, val cab: Map<String, String>, val corpo: String)
    internal fun ler(e: InputStream): Pedido? {
        val b = StringBuilder()
        while (!b.endsWith("\r\n\r\n")) { val c = e.read(); if (c < 0) return null; b.append(c.toChar()); if (b.length > 8192) return null }
        val l = b.toString().split("\r\n")
        val p = l[0].split(' ')
        if (p.size != 3) return null
        val h = HashMap<String, String>()
        for (x in l.drop(1)) { val i = x.indexOf(':'); if (i > 0) h[x.substring(0, i).trim().lowercase()] = x.substring(i + 1).trim() }
        val n = h["content-length"]?.toIntOrNull() ?: 0
        if (n < 0 || n > CORPO) return null
        val c = ByteArray(n); var k = 0
        while (k < n) { val r = e.read(c, k, n - k); if (r < 0) return null; k += r }
        return Pedido(p[0], p[1].substringBefore('?'), h, String(c, Charsets.UTF_8))
    }
    /** Asked by our own number, never by a name; and a page of another site cannot ask at all. */
    internal fun hostServe(host: String?, origem: String?, ip: String, porta: Int): Boolean {
        val eu = setOf("$ip:$porta", "127.0.0.1:$porta")
        return host in eu && (origem == null || origem == "http://$host")
    }
    private fun responder(s: Socket, cod: String, tipo: String, corpo: ByteArray, vivo: Boolean) {
        val o = s.getOutputStream()
        o.write(("HTTP/1.1 $cod\r\nContent-Type: $tipo; charset=utf-8\r\nContent-Length: ${corpo.size}\r\nCache-Control: no-store\r\nX-Content-Type-Options: nosniff\r\nX-Frame-Options: DENY\r\nReferrer-Policy: no-referrer\r\n" +
            "Content-Security-Policy: default-src 'none'; style-src 'unsafe-inline'; script-src 'unsafe-inline'; connect-src 'self'; img-src https: data:\r\nConnection: ${if (vivo) "keep-alive" else "close"}\r\n\r\n").toByteArray())
        o.write(corpo); o.flush()
    }
    private fun atender(act: NuvioActivity, s: Socket) {
        val e = s.getInputStream().buffered()
        for (vez in 0 until 2000) {
            val p = ler(e) ?: return
            val serve = hostServe(p.cab["host"], p.cab["origin"], (s.localAddress.hostAddress ?: "").substringAfterLast(':'), s.localPort)
            val dono = conhece(act, p.cab["x-t"] ?: "")
            fun json(c: String, t: String) = responder(s, c, "application/json", t.toByteArray(), true)
            when {
                !serve -> { json("403 Forbidden", "{}"); return }
                p.metodo == "GET" && p.caminho == "/" -> responder(s, "200 OK", "text/html", try { pagina!!.readBytes() } catch (_: Exception) { ByteArray(0) }, true)
                p.metodo == "GET" && p.caminho == "/w" -> json("200 OK", textos)
                p.metodo == "POST" && p.caminho == "/pair" -> {
                    val j = try { JSONObject(p.corpo) } catch (_: Exception) { JSONObject() }
                    val c = codigo
                    if (c.length == 6 && j.optString("c") == c) { val t = novo(act, j.optString("n")); codigo = "%06d".format(SecureRandom().nextInt(1_000_000)); erros = 0; json("200 OK", JSONObject().put("t", t).put("tv", Transmissao.nomeNaConta(act)).toString()) }
                    else { Thread.sleep(600); if (c.isNotEmpty() && ++erros >= 5) { codigo = ""; erros = 0 }; json("403 Forbidden", "{\"e\":\"code\"}") }
                }
                !dono -> json("401 Unauthorized", "{}")
                p.metodo == "GET" && p.caminho == "/s" -> { ouvido = System.currentTimeMillis(); json("200 OK", estado) }
                p.metodo == "POST" && p.caminho == "/k" -> { ouvido = System.currentTimeMillis(); json(if (tecla(act, p.corpo)) "200 OK" else "400 Bad Request", "{}") }
                else -> json("404 Not Found", "{}")
            }
        }
    }
    /** "up", "up|d" (held) and "up|u" (let go), "vol|1", "vol|-1", or one of PEDIDOS with its text. */
    private fun tecla(act: NuvioActivity, corpo: String): Boolean {
        val q = corpo.substringBefore('|'); val r = corpo.substringAfter('|', "")
        TECLAS[q]?.let { k ->
            act.runOnUiThread {
                if (r != "u") SDLActivity.onNativeKeyDown(k)
                if (r == "u") SDLActivity.onNativeKeyUp(k) else if (r != "d") act.window.decorView.postDelayed({ SDLActivity.onNativeKeyUp(k) }, 50)
            }
            return true
        }
        if (q == "vol") {
            val d = r.toIntOrNull() ?: return false
            (act.getSystemService(Context.AUDIO_SERVICE) as AudioManager).adjustStreamVolume(AudioManager.STREAM_MUSIC, if (d > 0) AudioManager.ADJUST_RAISE else if (d < 0) AudioManager.ADJUST_LOWER else AudioManager.ADJUST_TOGGLE_MUTE, AudioManager.FLAG_SHOW_UI)
            return true
        }
        if (q !in PEDIDOS || fila.size > 40) return false
        fila.add(corpo.take(600).filter { it >= ' ' })
        return true
    }
}

/** The phone's side. The same object serves the watch app, which has a copy of this idea without the C part. */
object ControleCliente {
    private val fio = Executors.newSingleThreadExecutor()          // one after the other: the keys must not change places
    private fun prefs(c: Context) = c.getSharedPreferences("controle-tvs", Context.MODE_PRIVATE)

    /** What answers in 3 seconds, and the TVs already known, even when they are off: [{"n","e","k"}]. */
    fun achar(act: Context): String {
        val g = act.applicationContext.getSystemService(Context.NSD_SERVICE) as? NsdManager ?: return "[]"
        val trava = (act.applicationContext.getSystemService(Context.WIFI_SERVICE) as? WifiManager)?.createMulticastLock("nuvio-controle")
        val vistos = CopyOnWriteArrayList<NsdServiceInfo>(); val prontos = CopyOnWriteArrayList<Pair<String, String>>()
        val l = object : NsdManager.DiscoveryListener {
            override fun onDiscoveryStarted(t: String) {}
            override fun onDiscoveryStopped(t: String) {}
            override fun onStartDiscoveryFailed(t: String, e: Int) {}
            override fun onStopDiscoveryFailed(t: String, e: Int) {}
            override fun onServiceLost(i: NsdServiceInfo) {}
            override fun onServiceFound(i: NsdServiceInfo) { vistos.add(i) }
        }
        try {
            trava?.acquire(); g.discoverServices(ControleApp.TIPO, NsdManager.PROTOCOL_DNS_SD, l)
            val fim = System.currentTimeMillis() + 3500
            var k = 0
            while (System.currentTimeMillis() < fim) {
                if (k >= vistos.size) { Thread.sleep(60); continue }
                val i = vistos[k++]; val t = java.util.concurrent.CountDownLatch(1)          // old Android resolves one at a time
                @Suppress("DEPRECATION") g.resolveService(i, object : NsdManager.ResolveListener {
                    override fun onResolveFailed(s: NsdServiceInfo, e: Int) { t.countDown() }
                    override fun onServiceResolved(s: NsdServiceInfo) { s.host?.let { h -> if (h is Inet4Address) prontos.add(Pair(s.serviceName, "${h.hostAddress}:${s.port}")) }; t.countDown() }
                })
                t.await(1500, TimeUnit.MILLISECONDS)
            }
        } catch (e: Exception) { Log.w("nuvio", "[controle] achar ${e.javaClass.simpleName}") }
        finally { try { g.stopServiceDiscovery(l) } catch (_: Exception) {}; try { trava?.release() } catch (_: Exception) {} }
        val eu = ControleApp.meuIp(); val a = JSONArray(); val tem = HashSet<String>()
        for ((n, e) in prontos) if (e.substringBefore(':') != eu && tem.add(e)) {
            // A known TV may have another number today: its name takes the token along.
            val velho = prefs(act).all.entries.firstOrNull { it.key.startsWith("n:") && it.value == n && it.key.drop(2) != e }?.key?.drop(2)
            if (velho != null && !prefs(act).contains("t:$e")) { val t = prefs(act).getString("t:$velho", null); if (t != null) prefs(act).edit().putString("t:$e", t).putString("n:$e", n).remove("t:$velho").remove("n:$velho").apply() }
            a.put(JSONObject().put("n", n).put("e", e).put("k", if (prefs(act).contains("t:$e")) 1 else 0))
        }
        for ((k, v) in prefs(act).all) if (k.startsWith("n:") && tem.add(k.drop(2))) a.put(JSONObject().put("n", v.toString()).put("e", k.drop(2)).put("k", 2))
        return a.toString()
    }
    private fun pedir(e: String, caminho: String, token: String?, corpo: String?): Pair<Int, String> {
        require(Regex("[0-9.]{7,15}:[0-9]{2,5}").matches(e))
        val c = URL("http://$e$caminho").openConnection() as HttpURLConnection
        c.connectTimeout = 2500; c.readTimeout = 4000; c.instanceFollowRedirects = false
        if (token != null) c.setRequestProperty("X-T", token)
        if (corpo != null) { c.requestMethod = "POST"; c.doOutput = true; val b = corpo.toByteArray(); c.setFixedLengthStreamingMode(b.size); c.outputStream.use { it.write(b) } }
        val n = c.responseCode
        val t = (if (n < 400) c.inputStream else c.errorStream)?.use { s -> val b = s.readBytes(); if (b.size > 65536) "" else String(b) } ?: ""
        return Pair(n, t)
    }
    /** arg: address, code, name of this phone, one a line. */
    fun parear(c: Context, arg: String): String {
        val (e, cod) = arg.split('\n').let { Pair(it[0], it.getOrElse(1) { "" }) }
        return try {
            val (n, t) = pedir(e, "/pair", null, JSONObject().put("c", cod).put("n", Transmissao.nomeNaConta(c)).toString())
            if (n != 200) "{\"erro\":\"codigo\"}" else { val j = JSONObject(t); prefs(c).edit().putString("t:$e", j.getString("t")).putString("n:$e", j.optString("tv")).apply(); "{\"ok\":1}" }
        } catch (_: Exception) { "{\"erro\":\"rede\"}" }
    }
    /** arg: address, then what to say. */
    fun mandar(c: Context, arg: String) {
        val e = arg.substringBefore('\n'); val t = prefs(c).getString("t:$e", null) ?: return
        fio.execute { try { pedir(e, "/k", t, arg.substringAfter('\n')) } catch (_: Exception) {} }
    }
    fun ler(c: Context, e: String): String {
        val t = prefs(c).getString("t:$e", null) ?: return "{\"erro\":\"par\"}"
        return try { val (n, r) = pedir(e, "/s", t, null); if (n == 401) { esquecer(c, e); "{\"erro\":\"par\"}" } else if (n == 200) r else "{\"erro\":\"rede\"}" } catch (_: Exception) { "{\"erro\":\"rede\"}" }
    }
    fun esquecer(c: Context, e: String) { prefs(c).edit().remove("t:$e").remove("n:$e").apply() }
}
