package space.nuvio.nativelegacy

import android.content.Context
import android.net.nsd.NsdManager
import android.net.nsd.NsdServiceInfo
import android.net.wifi.WifiManager
import android.os.Build
import android.provider.Settings
import android.util.Log
import java.net.Inet4Address

// "ENVIAR PARA A TV" (src/cast.c): o lado Android do que o C nao faz sozinho.
//  - o nome deste aparelho (Settings.Global.DEVICE_NAME, senao o nome do
//    Bluetooth, senao o modelo) e o modelo;
//  - o anuncio mDNS da TV (NsdManager, "_nvlegacy._tcp", TXT id/modelo/v);
//  - a procura do celular (discoverServices + resolveService, um por vez);
//  - a MulticastLock do Wi-Fi enquanto anuncia ou procura (sem ela muitos
//    aparelhos jogam fora o mDNS e o broadcast UDP que o C manda).
// O servidor, o broadcast, o pareamento e todo o resto moram no C.
object Transmissao {
    private const val TAG = "NuvioCast"
    private const val TIPO = "_nvlegacy._tcp"

    private var nsd: NsdManager? = null
    private var trava: WifiManager.MulticastLock? = null
    private var anuncio: NsdManager.RegistrationListener? = null
    private var procura: NsdManager.DiscoveryListener? = null
    // nome do servico -> "id\tnome\tmodelo\thost\tporta"
    private val achados = LinkedHashMap<String, String>()
    private val fila = ArrayDeque<NsdServiceInfo>()
    private var resolvendo = false

    @Synchronized
    fun chamar(ctx: Context, acao: String, arg: String): String = try {
        when (acao) {
            "nome" -> nomeDoAparelho(ctx)
            "modelo" -> modelo()
            "anunciar" -> { anunciar(ctx, arg); "" }
            "parar_anuncio" -> { pararAnuncio(ctx); "" }
            "descobrir" -> { descobrir(ctx); "" }
            "parar_descoberta" -> { pararDescoberta(ctx); "" }
            "lista" -> achados.values.joinToString("\n")
            else -> ""
        }
    } catch (e: Throwable) {
        Log.w(TAG, "[cast] $acao: ${e.javaClass.simpleName}")
        ""
    }

    private fun limpo(s: String?): String =
        (s ?: "").replace('\t', ' ').replace('\n', ' ').replace('\r', ' ').trim()

    /** What the Nuvio account shows at sign-in: the name given to the TV, or maker and model. */
    internal fun nomeNaConta(ctx: Context): String =
        nomeDoAparelho(ctx).takeIf { it.isNotEmpty() && it != limpo(Build.MODEL) } ?: modelo()

    private fun nomeDoAparelho(ctx: Context): String {
        val cr = ctx.contentResolver
        val n = try {
            if (Build.VERSION.SDK_INT >= 25) Settings.Global.getString(cr, Settings.Global.DEVICE_NAME) else null
        } catch (_: Throwable) { null }
        val bt = if (n.isNullOrBlank()) try { Settings.Secure.getString(cr, "bluetooth_name") } catch (_: Throwable) { null } else null
        return limpo(n?.takeIf { it.isNotBlank() } ?: bt?.takeIf { it.isNotBlank() } ?: Build.MODEL)
    }

    private fun modelo(): String {
        val fab = limpo(Build.MANUFACTURER).replaceFirstChar { it.uppercase() }
        val mod = limpo(Build.MODEL)
        return if (mod.startsWith(fab, ignoreCase = true)) mod else "$fab $mod".trim()
    }

    private fun gerente(ctx: Context): NsdManager? {
        if (nsd == null) nsd = ctx.applicationContext.getSystemService(Context.NSD_SERVICE) as? NsdManager
        return nsd
    }

    private fun travaWifi(ctx: Context) {
        val precisa = anuncio != null || procura != null
        if (precisa && trava == null) {
            val wifi = ctx.applicationContext.getSystemService(Context.WIFI_SERVICE) as? WifiManager
            trava = wifi?.createMulticastLock("nuvio-cast")?.apply { setReferenceCounted(false); acquire() }
        } else if (!precisa && trava != null) {
            try { trava?.release() } catch (_: Throwable) {}
            trava = null
        }
    }

    // arg: "porta\tnome\tid\tmodelo\tversao"
    private fun anunciar(ctx: Context, arg: String) {
        val c = arg.split('\t')
        if (c.size < 5) return
        val porta = c[0].toIntOrNull() ?: return
        pararAnuncio(ctx)
        val info = NsdServiceInfo().apply {
            // O nome do servico e o nome visivel (o mDNS acrescenta " (2)" se repetir).
            var n = c[1].ifBlank { "Nuvio Legacy+" }
            while (n.toByteArray(Charsets.UTF_8).size > 60) n = n.dropLast(1)
            serviceName = n
            serviceType = TIPO
            port = porta
            setAttribute("id", c[2])
            setAttribute("modelo", c[3].take(60))
            setAttribute("v", c[4].take(24))
        }
        val l = object : NsdManager.RegistrationListener {
            override fun onServiceRegistered(s: NsdServiceInfo) { Log.i(TAG, "[cast] anuncio mDNS no ar") }
            override fun onRegistrationFailed(s: NsdServiceInfo, erro: Int) { Log.w(TAG, "[cast] anuncio mDNS falhou ($erro)") }
            override fun onServiceUnregistered(s: NsdServiceInfo) {}
            override fun onUnregistrationFailed(s: NsdServiceInfo, erro: Int) {}
        }
        anuncio = l
        travaWifi(ctx)
        gerente(ctx)?.registerService(info, NsdManager.PROTOCOL_DNS_SD, l)
    }

    private fun pararAnuncio(ctx: Context) {
        val l = anuncio ?: return
        anuncio = null
        try { gerente(ctx)?.unregisterService(l) } catch (_: Throwable) {}
        travaWifi(ctx)
    }

    private fun descobrir(ctx: Context) {
        if (procura != null) return
        achados.clear(); fila.clear(); resolvendo = false
        val g = gerente(ctx) ?: return
        val l = object : NsdManager.DiscoveryListener {
            override fun onDiscoveryStarted(tipo: String) { Log.i(TAG, "[cast] procura mDNS no ar ($tipo)") }
            override fun onDiscoveryStopped(tipo: String) {}
            override fun onStartDiscoveryFailed(tipo: String, erro: Int) { Log.w(TAG, "[cast] procura mDNS falhou ($erro)") }
            override fun onStopDiscoveryFailed(tipo: String, erro: Int) {}
            override fun onServiceFound(s: NsdServiceInfo) {
                Log.i(TAG, "[cast] mDNS achou servico")
                synchronized(this@Transmissao) { fila.addLast(s); proximo(g) }
            }
            override fun onServiceLost(s: NsdServiceInfo) {
                synchronized(this@Transmissao) { achados.remove(s.serviceName) }
            }
        }
        procura = l
        travaWifi(ctx)
        g.discoverServices(TIPO, NsdManager.PROTOCOL_DNS_SD, l)
    }

    // Um resolveService por vez (as versoes antigas recusam dois juntos).
    @Suppress("DEPRECATION")
    private fun proximo(g: NsdManager) {
        if (resolvendo || procura == null) return
        val s = fila.removeFirstOrNull() ?: return
        resolvendo = true
        g.resolveService(s, object : NsdManager.ResolveListener {
            override fun onResolveFailed(info: NsdServiceInfo, erro: Int) {
                Log.w(TAG, "[cast] mDNS resolve falhou ($erro)")
                synchronized(this@Transmissao) { resolvendo = false; proximo(g) }
            }
            override fun onServiceResolved(info: NsdServiceInfo) {
                synchronized(this@Transmissao) {
                    resolvendo = false
                    val host: Inet4Address? = if (Build.VERSION.SDK_INT >= 34) {
                        info.hostAddresses.firstOrNull { it is Inet4Address } as? Inet4Address
                            ?: info.host as? Inet4Address
                    } else {
                        info.host as? Inet4Address
                    }
                    val id = info.attributes["id"]?.let { String(it, Charsets.UTF_8) } ?: ""
                    if (host != null && id.length == 32 && procura != null) {
                        val modelo = info.attributes["modelo"]?.let { String(it, Charsets.UTF_8) } ?: ""
                        achados[info.serviceName] = listOf(id, limpo(info.serviceName), limpo(modelo),
                            host.hostAddress ?: "", info.port.toString()).joinToString("\t")
                        Log.i(TAG, "[cast] mDNS resolvido (${info.port})")
                    }
                    proximo(g)
                }
            }
        })
    }

    private fun pararDescoberta(ctx: Context) {
        val l = procura ?: return
        procura = null
        fila.clear(); resolvendo = false
        try { gerente(ctx)?.stopServiceDiscovery(l) } catch (_: Throwable) {}
        travaWifi(ctx)
    }

    @Synchronized
    fun parar(ctx: Context) {
        pararDescoberta(ctx)
        pararAnuncio(ctx)
    }
}
