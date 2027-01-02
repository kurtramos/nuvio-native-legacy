package space.nuvio.nativelegacy

import android.app.Service
import android.content.Context
import android.content.Intent
import android.os.Binder
import android.os.IBinder
import android.os.Parcel
import android.os.Process
import android.os.SystemClock
import android.util.Log
import com.wireguard.android.backend.GoBackend
import com.wireguard.android.backend.Tunnel
import com.wireguard.config.Config
import org.json.JSONObject
import java.util.concurrent.Executors

/**
 * THE VPN OF THE APP (src/vpn.h): the person's own WireGuard or OpenVPN file, for Nuvio
 * only; the other apps of the TV keep their usual internet. It lives in a process of its
 * own (":vpn"): the engine is Go code, and nothing it does may take the player down.
 * It ends when Nuvio ends.
 */
interface MotorVpn {
    class Medida(val rx: Long, val tx: Long, val apertoMs: Long, val erro: String = "")
    fun ligar(texto: String, usuario: String, senha: String)
    fun desligar()
    fun medir(): Medida
}

/** WireGuard, with the official library (com.wireguard.android:tunnel, Apache 2.0). */
class MotorWg(private val ctx: Context) : MotorVpn {
    private val back by lazy { GoBackend(ctx) }
    private val tunel = object : Tunnel {
        override fun getName() = "Nuvio"
        override fun onStateChange(s: Tunnel.State) { caiu = s == Tunnel.State.DOWN }
    }
    @Volatile private var caiu = false
    override fun ligar(texto: String, usuario: String, senha: String) {
        caiu = false
        back.setState(tunel, Tunnel.State.UP, Config.parse(VpnTexto.soDoApp(texto, ctx.packageName).byteInputStream()))
    }
    override fun desligar() { back.setState(tunel, Tunnel.State.DOWN, null) }
    override fun medir(): MotorVpn.Medida {
        val s = back.getStatistics(tunel)
        val aperto = s.peers().maxOfOrNull { s.peer(it)?.latestHandshakeEpochMillis() ?: 0L } ?: 0L
        return MotorVpn.Medida(s.totalRx(), s.totalTx(), aperto, if (caiu) "fechada" else "")
    }
}

class VpnServico : Service() {
    companion object {
        const val PARADA = 0; const val LIGANDO = 1; const val LIGADA = 2; const val CAIU = 3; const val FALHOU = 4
        private const val ESPERA_MS = 20_000L      // no answer from the server after this: it failed
        private const val SILENCIO_MS = 200_000L   // WireGuard shakes hands every 2 minutes while there is traffic
        private const val TAG = "nuvio-vpn"
    }
    private val fio = Executors.newSingleThreadScheduledExecutor()
    private var motor: MotorVpn? = null
    private var trava = false
    private var desde = 0L
    private var txAntes = 0L
    private var pediuEm = 0L
    @Volatile private var estado = PARADA
    @Volatile private var erro = ""
    @Volatile private var rx = 0L
    @Volatile private var tx = 0L

    override fun onCreate() {
        super.onCreate()
        fio.scheduleWithFixedDelay({ try { vigiar() } catch (e: Throwable) { Log.w(TAG, "vigiar", e) } }, 1, 1, java.util.concurrent.TimeUnit.SECONDS)
    }
    private val porta = object : Binder() {
        override fun onTransact(code: Int, data: Parcel, reply: Parcel?, flags: Int): Boolean {
            if (code != 1) return super.onTransact(code, data, reply, flags)
            if (getCallingUid() != Process.myUid()) return false
            val r = comando(data.readString() ?: "", data.readString() ?: "")
            reply?.writeString(r)
            return true
        }
    }
    override fun onBind(i: Intent?): IBinder = porta
    // Nuvio closed (or died): the tunnel goes with it, and the key leaves the top of the screen.
    override fun onUnbind(i: Intent?): Boolean { fio.execute { parar(PARADA, "") }; return false }
    override fun onDestroy() { fio.execute { parar(PARADA, "") }; fio.shutdown(); super.onDestroy() }

    private fun comando(qual: String, arg: String): String {
        when (qual) {
            "ligar" -> { val p = JSONObject(arg); estado = LIGANDO; erro = ""; fio.execute { ligar(p) } }
            "desligar" -> fio.execute { parar(PARADA, "") }
            "trava" -> trava = arg == "1"
        }
        return JSONObject().put("estado", estado).put("erro", erro).put("rx", rx).put("tx", tx)
            .put("seg", if (desde > 0) (SystemClock.elapsedRealtime() - desde) / 1000 else 0).toString()
    }
    private fun ligar(p: JSONObject) {
        parar(LIGANDO, "")
        try {
            trava = p.optBoolean("trava")
            val m = if (p.optString("tipo") == "ovpn") VpnTexto.motorOvpn(this) ?: throw IllegalStateException("sem-openvpn") else MotorWg(this)
            motor = m
            pediuEm = SystemClock.elapsedRealtime(); txAntes = 0
            m.ligar(p.getString("texto"), p.optString("usuario"), p.optString("senha"))
        } catch (e: Throwable) {
            // The message may carry the address of the server: only its kind is kept.
            Log.w(TAG, "ligar: ${e.javaClass.simpleName}")
            parar(FALHOU, when {
                e.message == "sem-openvpn" -> "sem-openvpn"
                e is com.wireguard.config.BadConfigException -> "arquivo"
                e is com.wireguard.android.backend.BackendException -> when (e.reason) {
                    com.wireguard.android.backend.BackendException.Reason.VPN_NOT_AUTHORIZED -> "permissao"
                    com.wireguard.android.backend.BackendException.Reason.DNS_RESOLUTION_FAILURE -> "endereco"
                    else -> "aparelho"
                }
                else -> "aparelho"
            })
        }
    }
    private fun parar(depois: Int, porque: String) {
        val m = motor; motor = null
        try { m?.desligar() } catch (e: Throwable) { Log.w(TAG, "desligar: ${e.javaClass.simpleName}") }
        desde = 0; rx = 0; tx = 0; erro = porque; estado = depois
    }
    private fun vigiar() {
        val m = motor ?: return
        val agora = SystemClock.elapsedRealtime()
        val d = m.medir()
        rx = d.rx; tx = d.tx
        if (d.erro == "senha" || d.erro == "arquivo") { parar(FALHOU, d.erro); return }
        if (d.erro == "servidor" && !trava) { parar(FALHOU, "silencio"); return }
        if (d.erro == "fechada") { parar(CAIU, "fechada"); return }   // another VPN took its place, or the person ended it
        val viva = d.apertoMs > 0 && (System.currentTimeMillis() - d.apertoMs < SILENCIO_MS || tx == txAntes)
        txAntes = tx
        if (viva) { if (estado != LIGADA) { estado = LIGADA; erro = ""; if (desde == 0L) desde = agora }; return }
        if (estado == LIGADA) { estado = CAIU; erro = "silencio"; pediuEm = agora; if (!trava) parar(CAIU, "silencio"); return }
        // First connection with no answer. Locked, it keeps trying and nothing goes out without it.
        if (estado == LIGANDO && agora - pediuEm > ESPERA_MS) { if (trava) { estado = CAIU; erro = "silencio" } else parar(FALHOU, "silencio") }
    }
}

/** What is done to the text of a file. No Android here: VpnTextoTest runs it alone. */
object VpnTexto {
    // Everything except the home network (10/8, 172.16/12, 192.168/16 and 169.254/16, the multicast
    // of the phone and casting too): the NAS, the phone remote and Send to TV go on working.
    val PUBLICAS: List<String> = tirar(listOf(0L to 0), listOf(
        ip("10.0.0.0") to 8, ip("172.16.0.0") to 12, ip("192.168.0.0") to 16, ip("169.254.0.0") to 16, ip("224.0.0.0") to 3))
        .map { (a, m) -> "${(a shr 24) and 255}.${(a shr 16) and 255}.${(a shr 8) and 255}.${a and 255}/$m" }

    private fun ip(s: String) = s.split(".").fold(0L) { a, p -> (a shl 8) or p.toLong() }
    private fun dentro(a: Long, m: Int, b: Long, n: Int): Boolean = m <= n && (m == 0 || (a shr (32 - m)) == (b shr (32 - m)))
    private fun tirar(de: List<Pair<Long, Int>>, fora: List<Pair<Long, Int>>): List<Pair<Long, Int>> {
        var l = de
        for ((b, n) in fora) l = l.flatMap { (a, m) -> cortar(a, m, b, n) }
        return l
    }
    private fun cortar(a: Long, m: Int, b: Long, n: Int): List<Pair<Long, Int>> = when {
        dentro(b, n, a, m) -> emptyList()
        !dentro(a, m, b, n) -> listOf(a to m)
        else -> cortar(a, m + 1, b, n) + cortar(a or (1L shl (31 - m)), m + 1, b, n)
    }

    /** "wg", "ovpn", or "" when it is neither. */
    fun tipo(t: String): String = when {
        Regex("(?im)^\\s*\\[Interface]").containsMatchIn(t) && Regex("(?im)^\\s*PrivateKey\\s*=").containsMatchIn(t) &&
            Regex("(?im)^\\s*\\[Peer]").containsMatchIn(t) -> "wg"
        Regex("(?im)^\\s*remote\\s+\\S+").containsMatchIn(t) && Regex("(?im)^\\s*(client|tls-client|<ca>|pull|secret)").containsMatchIn(t) -> "ovpn"
        else -> ""
    }
    /** OpenVPN files that ask for a name and a password. */
    fun pedeSenha(t: String) = Regex("(?im)^\\s*auth-user-pass\\s*(\\S+\\s*)?$").containsMatchIn(t) && !t.contains("<auth-user-pass>")

    /** The same WireGuard file, for this app alone, with the home network left out. */
    fun soDoApp(t: String, pacote: String): String {
        val dns = ArrayList<String>()
        val linhas = t.replace("\uFEFF", "").lines()
        for (l in linhas) if (chave(l) == "dns") l.substringAfter('=').split(',').map { it.trim() }
            .filterTo(dns) { Regex("\\d+\\.\\d+\\.\\d+\\.\\d+").matches(it) }
        val out = StringBuilder()
        var vivo = false
        var emPeer = false
        fun fechaPeer() { if (emPeer && !vivo) out.append("PersistentKeepalive = 25\n"); vivo = false }
        for (l in linhas) {
            val k = chave(l)
            // Scripts belong to computers; the choice of apps and keep-alive are ours.
            if (k in listOf("preup", "postup", "predown", "postdown", "table", "saveconfig", "fwmark", "includedapplications", "excludedapplications", "listenport")) continue
            if (l.trim().startsWith("[")) {
                fechaPeer(); emPeer = l.trim().equals("[Peer]", true)
                out.append(l.trim()).append('\n')
                if (!emPeer) out.append("IncludedApplications = ").append(pacote).append('\n')
                continue
            }
            if (k == "persistentkeepalive") { if (l.substringAfter('=').trim().toIntOrNull() ?: 0 > 0) vivo = true else continue }
            if (k == "allowedips") {
                val v = l.substringAfter('=').substringBefore('#').split(',').map { it.trim() }.filter { it.isNotEmpty() }
                if ("0.0.0.0/0" in v) {
                    // ::/0 always: with no IPv6 in the file, IPv6 waits instead of going around the VPN.
                    val n = v.filter { it != "0.0.0.0/0" && it != "::/0" } + PUBLICAS + dns.map { "$it/32" } + "::/0"
                    out.append("AllowedIPs = ").append(n.distinct().joinToString(", ")).append('\n')
                    continue
                }
            }
            out.append(l).append('\n')
        }
        fechaPeer()
        return out.toString()
    }
    private fun chave(l: String) = if (l.trim().startsWith("#") || !l.contains('=')) "" else l.substringBefore('=').trim().lowercase()

    /** The server of the file, to tell two files apart on the page. */
    fun servidor(t: String): String =
        (Regex("(?im)^\\s*Endpoint\\s*=\\s*(\\S+)").find(t)?.groupValues?.get(1)?.substringBeforeLast(':')
            ?: Regex("(?im)^\\s*remote\\s+(\\S+)").find(t)?.groupValues?.get(1) ?: "").take(80)

    /** The OpenVPN engine is only in builds that carry it (tools/android/openvpn.sh). */
    fun temOvpn(): Boolean = try { (VpnTexto::class.java.classLoader as? dalvik.system.BaseDexClassLoader)?.findLibrary("nvovpn") != null } catch (e: Throwable) { false }
    /** Everything public, the person's tunnel and its DNS; ::/0 when the tunnel has IPv6 (without it Android holds IPv6 back). */
    fun rotasOvpn(enderecos: List<String>, dns: String): List<String> =
        (PUBLICAS + enderecos.filter { ':' !in it }.map { rede(it) } + dns.split(' ').filter { Regex("\\d+\\.\\d+\\.\\d+\\.\\d+").matches(it) }.map { "$it/32" } + if (enderecos.any { ':' in it }) listOf("::/0") else emptyList()).distinct()
    private fun rede(e: String): String {
        val m = e.substringAfter('/').toInt(); val a = ip(e.substringBefore('/')) and (if (m == 0) 0L else (0xFFFFFFFFL shl (32 - m)) and 0xFFFFFFFFL)
        return "${(a shr 24) and 255}.${(a shr 16) and 255}.${(a shr 8) and 255}.${a and 255}/$m"
    }
    fun motorOvpn(c: Context): MotorVpn? = try {
        if (temOvpn()) MotorOvpn(c) else null
    } catch (e: Throwable) { null }
}
