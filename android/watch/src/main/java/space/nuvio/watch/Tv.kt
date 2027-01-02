package space.nuvio.watch

import android.content.Context
import android.net.nsd.NsdManager
import android.net.nsd.NsdServiceInfo
import android.net.wifi.WifiManager
import android.os.Build
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.Inet4Address
import java.net.URL
import java.util.concurrent.CountDownLatch
import java.util.concurrent.Executors
import java.util.concurrent.LinkedBlockingQueue
import java.util.concurrent.TimeUnit

/** The TV, seen from the watch: the same few requests as the phone (ControleApp.kt of the app). Never on the main thread, but [mandar]. */
class Tv(private val c: Context) {
    class Achada(val nome: String, val end: String)
    private val p = c.getSharedPreferences("tv", Context.MODE_PRIVATE)
    private val fio = Executors.newSingleThreadExecutor()
    val end: String get() = p.getString("e", "")!!
    val nome: String get() = p.getString("n", "")!!
    val pareada: Boolean get() = p.getString("t", "")!!.isNotEmpty()
    fun esquecer() = p.edit().clear().apply()

    fun achar(): List<Achada> {
        val g = c.getSystemService(Context.NSD_SERVICE) as NsdManager
        val trava = (c.applicationContext.getSystemService(Context.WIFI_SERVICE) as? WifiManager)?.createMulticastLock("nuvio")
        val vistas = LinkedBlockingQueue<NsdServiceInfo>(); val prontas = LinkedHashMap<String, Achada>()
        val l = object : NsdManager.DiscoveryListener {
            override fun onDiscoveryStarted(t: String) {}
            override fun onDiscoveryStopped(t: String) {}
            override fun onStartDiscoveryFailed(t: String, e: Int) {}
            override fun onStopDiscoveryFailed(t: String, e: Int) {}
            override fun onServiceLost(i: NsdServiceInfo) {}
            override fun onServiceFound(i: NsdServiceInfo) { vistas.add(i) }
        }
        try {
            trava?.acquire(); g.discoverServices("_nuvioplus._tcp.", NsdManager.PROTOCOL_DNS_SD, l)
            val fim = System.currentTimeMillis() + 5000
            while (System.currentTimeMillis() < fim) {
                val i = vistas.poll(200, TimeUnit.MILLISECONDS) ?: if (prontas.isNotEmpty() && System.currentTimeMillis() > fim - 2500) break else continue
                val t = CountDownLatch(1)
                @Suppress("DEPRECATION") g.resolveService(i, object : NsdManager.ResolveListener {
                    override fun onResolveFailed(s: NsdServiceInfo, e: Int) { t.countDown() }
                    override fun onServiceResolved(s: NsdServiceInfo) { val h = s.host; if (h is Inet4Address) synchronized(prontas) { prontas[s.serviceName] = Achada(s.serviceName, "${h.hostAddress}:${s.port}") }; t.countDown() }
                })
                t.await(1500, TimeUnit.MILLISECONDS)
            }
        } catch (_: Exception) {} finally { try { g.stopServiceDiscovery(l) } catch (_: Exception) {}; try { trava?.release() } catch (_: Exception) {} }
        return synchronized(prontas) { prontas.values.toList() }
    }
    private fun pedir(e: String, caminho: String, corpo: String?): Pair<Int, String> {
        val h = URL("http://$e$caminho").openConnection() as HttpURLConnection
        h.connectTimeout = 2500; h.readTimeout = 4000; h.instanceFollowRedirects = false
        p.getString("t", "")!!.let { if (it.isNotEmpty() && e == end) h.setRequestProperty("X-T", it) }
        if (corpo != null) { h.requestMethod = "POST"; h.doOutput = true; val b = corpo.toByteArray(); h.setFixedLengthStreamingMode(b.size); h.outputStream.use { it.write(b) } }
        val n = h.responseCode
        return Pair(n, (if (n < 400) h.inputStream else h.errorStream)?.use { String(it.readBytes()) } ?: "")
    }
    /** 1 = paired, 0 = wrong code, -1 = nobody answers. */
    fun parear(a: Achada, codigo: String): Int = try {
        val (n, t) = pedir(a.end, "/pair", JSONObject().put("c", codigo).put("n", Build.MODEL).toString())
        if (n == 200) { p.edit().putString("t", JSONObject(t).getString("t")).putString("e", a.end).putString("n", a.nome).commit(); 1 } else 0
    } catch (_: Exception) { -1 }
    fun palavras(e: String): JSONObject? = try { JSONObject(pedir(e, "/w", null).second) } catch (_: Exception) { null }
    /** What plays. null = no answer; the pairing may be over ([pareada] says so). */
    fun estado(): JSONObject? = try { val (n, t) = pedir(end, "/s", null); if (n == 401) { esquecer(); null } else if (n == 200) JSONObject(t) else null } catch (_: Exception) { null }
    fun mandar(k: String) { fio.execute { try { pedir(end, "/k", k) } catch (_: Exception) {} } }
    /** The TV may have another number today: found again by its name. */
    fun procurarDeNovo(): Boolean { val a = achar().firstOrNull { it.nome == nome } ?: return false; p.edit().putString("e", a.end).commit(); return true }
    fun imagem(u: String): android.graphics.Bitmap? = try {
        if (!u.startsWith("https://")) null else {
            val h = URL(u).openConnection() as HttpURLConnection; h.connectTimeout = 5000; h.readTimeout = 8000
            val b = h.inputStream.use { it.readBytes() }; val o = android.graphics.BitmapFactory.Options().apply { inJustDecodeBounds = true }
            android.graphics.BitmapFactory.decodeByteArray(b, 0, b.size, o)
            o.inSampleSize = maxOf(1, Integer.highestOneBit(maxOf(1, minOf(o.outWidth, o.outHeight) / 360))); o.inJustDecodeBounds = false
            android.graphics.BitmapFactory.decodeByteArray(b, 0, b.size, o)
        }
    } catch (_: Exception) { null }
}
