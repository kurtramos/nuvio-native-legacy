package space.nuvio.nativelegacy

import android.content.Context
import android.content.Intent
import android.net.VpnService
import android.util.Log
import androidx.annotation.Keep
import java.util.concurrent.CompletableFuture
import java.util.concurrent.TimeUnit

/** OpenVPN, with the official OpenVPN 3 core (tools/android/openvpn.sh). Only in builds that carry libnvovpn.so. */
@Keep
class MotorOvpn(private val ctx: Context) : MotorVpn {
    private external fun rodar(texto: String, usuario: String, senha: String): String
    private external fun parar()
    private external fun contas(): LongArray?
    companion object { init { System.loadLibrary("nvovpn") } }

    private var fio: Thread? = null
    @Volatile private var servico: OvpnServico? = null
    @Volatile private var erro = ""
    @Volatile private var querParar = false

    override fun ligar(texto: String, usuario: String, senha: String) {
        erro = ""; querParar = false
        val s = OvpnServico.pegar(ctx); servico = s
        s.aoPerder = { erro = "fechada" }
        fio = Thread({
            val r = try { rodar(texto, usuario, senha) } catch (e: Throwable) { Log.w("nuvio-vpn", "ovpn: ${e.javaClass.simpleName}"); "erro" }
            if (!querParar && erro.isEmpty() && r in setOf("arquivo", "senha")) erro = r
        }, "nv-ovpn").apply { start() }
    }
    override fun desligar() {
        querParar = true
        val t = fio; fio = null
        var vez = 0                                 // it may still be on its way into connect()
        while (t != null && t.isAlive && vez++ < 30) { parar(); t.join(100) }
        servico?.let { it.aoPerder = null; it.stopSelf() }; servico = null
    }
    override fun medir(): MotorVpn.Medida {
        val c = contas() ?: longArrayOf(0, 0, -1)
        return MotorVpn.Medida(c[0], c[1], if (c[2] >= 0) System.currentTimeMillis() - c[2] * 1000 else 0L, erro)
    }

    // --- asked by the core (tools/android/ovpn/nvovpn.cpp), on its thread
    @Keep private fun proteger(fd: Int): Boolean = servico?.protect(fd) ?: false
    @Keep private fun montar(enderecos: String, dns: String, mtu: Int): Int {
        val s = servico ?: return -1
        val b = s.Builder().setSession("Nuvio").addAllowedApplication(ctx.packageName).setBlocking(false)
        if (mtu in 576..9000) b.setMtu(mtu)
        val meus = enderecos.split(' ').filter { '/' in it }
        for (e in meus) b.addAddress(e.substringBefore('/'), e.substringAfter('/').toInt())
        for (r in VpnTexto.rotasOvpn(meus, dns)) b.addRoute(r.substringBefore('/'), r.substringAfter('/').toInt())
        for (d in dns.split(' ')) if (d.isNotEmpty()) b.addDnsServer(d)
        if (android.os.Build.VERSION.SDK_INT >= 29) b.setMetered(false)
        return b.establish()?.detachFd() ?: -1
    }
    @Keep private fun evento(nome: String, fatal: Boolean) {
        Log.i("nuvio-vpn", "ovpn: $nome")
        if (nome == "AUTH_FAILED" || nome == "DYNAMIC_CHALLENGE") erro = "senha"
        else if (fatal && erro.isEmpty()) erro = "servidor"
    }
}

/** What Android asks for: only a VpnService may open a tunnel. It does nothing else. */
class OvpnServico : VpnService() {
    @Volatile var aoPerder: (() -> Unit)? = null
    override fun onCreate() { super.onCreate(); espera.complete(this) }
    override fun onStartCommand(i: Intent?, f: Int, id: Int): Int = START_NOT_STICKY
    override fun onRevoke() { aoPerder?.invoke() }
    override fun onDestroy() { aoPerder?.invoke(); espera = CompletableFuture(); super.onDestroy() }
    companion object {
        @Volatile private var espera = CompletableFuture<OvpnServico>()
        fun pegar(c: Context): OvpnServico { c.startService(Intent(c, OvpnServico::class.java)); return espera.get(3, TimeUnit.SECONDS) }
    }
}
