package space.nuvio.nativelegacy

import android.content.ComponentName
import android.content.Context
import android.content.Intent
import android.content.ServiceConnection
import android.net.Uri
import android.net.VpnService
import android.os.Environment
import android.os.IBinder
import android.os.Parcel
import android.security.keystore.KeyGenParameterSpec
import android.security.keystore.KeyProperties
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.net.HttpURLConnection
import java.net.InetSocketAddress
import java.net.Socket
import java.net.URL
import java.security.KeyStore
import java.util.Locale
import java.util.concurrent.CountDownLatch
import java.util.concurrent.TimeUnit
import javax.crypto.Cipher
import javax.crypto.KeyGenerator
import javax.crypto.SecretKey
import javax.crypto.spec.GCMParameterSpec

/**
 * The side of the VPN that lives with the app: the files, locked with a key that never
 * leaves this device, and the calls to VpnServico. The files are outside `dados/`, so
 * LegaSync, the settings copy and the problem report never see them.
 */
object VpnApp {
    const val PEDIDO_VPN = 7321
    const val PEDIDO_ARQUIVO = 7322
    private const val MAX = 12
    private const val TETO = 256 * 1024
    private const val CHAVE = "nuvio-vpn"

    private fun pasta(c: Context) = File(c.filesDir, "vpn").apply { mkdirs() }
    private fun indice(c: Context): JSONObject = try { JSONObject(File(pasta(c), "lista.json").readText()) } catch (e: Exception) { JSONObject().put("trava", true) }
    private fun guardar(c: Context, j: JSONObject) {
        val t = File(pasta(c), "lista.tmp"); t.writeText(j.toString()); t.renameTo(File(pasta(c), "lista.json"))
    }

    // --- locked files -------------------------------------------------------------------
    private fun chave(): SecretKey {
        val ks = KeyStore.getInstance("AndroidKeyStore").apply { load(null) }
        (ks.getKey(CHAVE, null) as? SecretKey)?.let { return it }
        return KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES, "AndroidKeyStore").apply {
            init(KeyGenParameterSpec.Builder(CHAVE, KeyProperties.PURPOSE_ENCRYPT or KeyProperties.PURPOSE_DECRYPT)
                .setBlockModes(KeyProperties.BLOCK_MODE_GCM).setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE).build())
        }.generateKey()
    }
    internal fun trancar(f: File, t: String) {
        val c = Cipher.getInstance("AES/GCM/NoPadding").apply { init(Cipher.ENCRYPT_MODE, chave()) }
        val b = c.doFinal(t.toByteArray())
        f.writeBytes(byteArrayOf(c.iv.size.toByte()) + c.iv + b)
    }
    internal fun abrir(f: File): String? = try {
        val b = f.readBytes(); val n = b[0].toInt()
        val c = Cipher.getInstance("AES/GCM/NoPadding").apply { init(Cipher.DECRYPT_MODE, chave(), GCMParameterSpec(128, b, 1, n)) }
        String(c.doFinal(b, 1 + n, b.size - 1 - n))
    } catch (e: Exception) { null }

    // --- the service ----------------------------------------------------------------------
    @Volatile private var porta: IBinder? = null
    private var ligando: CountDownLatch? = null
    private val fio = object : ServiceConnection {
        override fun onServiceConnected(n: ComponentName?, b: IBinder?) { porta = b; ligando?.countDown() }
        override fun onServiceDisconnected(n: ComponentName?) { porta = null }
    }
    private fun servico(c: Context, subir: Boolean): IBinder? {
        porta?.let { if (it.isBinderAlive) return it }
        if (!subir) return null
        val l = CountDownLatch(1); ligando = l
        val a = c.applicationContext
        if (!a.bindService(Intent(a, VpnServico::class.java), fio, Context.BIND_AUTO_CREATE)) return null
        l.await(6, TimeUnit.SECONDS)
        return porta
    }
    private fun pedir(c: Context, qual: String, arg: String, subir: Boolean): String {
        val p = servico(c, subir) ?: return "{\"estado\":0}"
        val d = Parcel.obtain(); val r = Parcel.obtain()
        return try { d.writeString(qual); d.writeString(arg); p.transact(1, d, r, 0); r.readString() ?: "{\"estado\":0}" }
        catch (e: Exception) { porta = null; "{\"estado\":0}" }
        finally { d.recycle(); r.recycle() }
    }
    fun encerrar(c: Context) { if (porta != null) try { c.applicationContext.unbindService(fio) } catch (e: Exception) {}; porta = null }

    // --- what the page asks -----------------------------------------------------------------
    private var autorizar = ""      // the id waiting for the system's own question
    @Volatile private var chegou = ""   // result of the file picker
    fun chamar(act: NuvioActivity, acao: String, arg: String): String = try { executar(act, acao, arg) }
        catch (e: Exception) { JSONObject().put("erro", e.javaClass.simpleName).toString() }

    private fun executar(act: NuvioActivity, acao: String, arg: String): String {
        val c: Context = act
        when (acao) {
            "lista" -> return indice(c).put("ovpn", VpnTexto.temOvpn()).toString()
            "opcao" -> {
                val (k, v) = arg.split("=", limit = 2)
                guardar(c, indice(c).put(k, v == "1"))
                if (k == "trava") pedir(c, "trava", v, false)
            }
            "por" -> return por(c, arg.substringBefore('\n'), arg.substringAfter('\n'))
            "senha" -> {
                val p = arg.split("\n", limit = 3)
                val f = File(pasta(c), "${p[0].filter { it.isLetterOrDigit() }}.s")
                if (p.size == 3) trancar(f, p[1] + "\n" + p[2])
                val j = indice(c); val l = j.optJSONArray("itens") ?: JSONArray()
                for (i in 0 until l.length()) if (l.getJSONObject(i).optString("id") == p[0]) l.getJSONObject(i).put("falta", false)
                guardar(c, j)
            }
            "tirar" -> {
                val j = indice(c); val l = j.optJSONArray("itens") ?: JSONArray(); val n = JSONArray()
                for (i in 0 until l.length()) if (l.getJSONObject(i).optString("id") != arg) n.put(l.getJSONObject(i))
                if (j.optString("ativo") == arg) { pedir(c, "desligar", "", false); j.put("ativo", n.optJSONObject(0)?.optString("id") ?: "") }
                guardar(c, j.put("itens", n))
                val id = arg.filter { it.isLetterOrDigit() }
                File(pasta(c), "$id.v").delete(); File(pasta(c), "$id.s").delete()
            }
            "ligar" -> return ligar(act, arg)
            "desligar" -> return pedir(c, "desligar", "", false)
            "estado" -> return pedir(c, "estado", "", false)
            "escolher" -> act.runOnUiThread {
                try {
                    @Suppress("DEPRECATION")
                    act.startActivityForResult(Intent(Intent.ACTION_OPEN_DOCUMENT).addCategory(Intent.CATEGORY_OPENABLE).setType("*/*"), PEDIDO_ARQUIVO)
                } catch (e: Exception) { chegou = "{\"erro\":\"seletor\"}" }
            }
            "chegou" -> { val r = chegou; chegou = ""; return r.ifEmpty { "{}" } }
            "usb" -> { ArquivosApp.pedirPermissao(act); return usb(c) }
            "usbpor" -> { val f = File(arg); return if (f.length() > TETO) "{\"erro\":\"arquivo\"}" else por(c, f.name, f.readText()) }
            "lugar" -> return lugar()
        }
        return "{}"
    }
    private fun por(c: Context, nome: String, texto: String): String {
        val tipo = VpnTexto.tipo(texto)
        if (tipo.isEmpty() || texto.length > TETO) return "{\"erro\":\"arquivo\"}"
        if (tipo == "ovpn" && !VpnTexto.temOvpn()) return "{\"erro\":\"sem-openvpn\"}"
        if (tipo == "wg") try { com.wireguard.config.Config.parse(VpnTexto.soDoApp(texto, c.packageName).byteInputStream()) }
            catch (e: Exception) { return "{\"erro\":\"arquivo\"}" }
        val j = indice(c); val l = j.optJSONArray("itens") ?: JSONArray()
        if (l.length() >= MAX) return "{\"erro\":\"cheio\"}"
        val id = java.util.UUID.randomUUID().toString().filter { it.isLetterOrDigit() }.take(12)
        val falta = tipo == "ovpn" && VpnTexto.pedeSenha(texto)
        trancar(File(pasta(c), "$id.v"), texto)
        l.put(JSONObject().put("id", id).put("nome", nome.substringBeforeLast('.').trim().take(40).ifEmpty { VpnTexto.servidor(texto).ifEmpty { "VPN" } })
            .put("tipo", tipo).put("host", VpnTexto.servidor(texto)).put("falta", falta))
        guardar(c, j.put("itens", l).put("ativo", id))
        return JSONObject().put("id", id).put("falta", falta).toString()
    }
    private fun ligar(act: NuvioActivity, qual: String): String {
        val j = indice(act); val id = qual.ifEmpty { j.optString("ativo") }
        val l = j.optJSONArray("itens") ?: JSONArray()
        val it = (0 until l.length()).map { l.getJSONObject(it) }.firstOrNull { it.optString("id") == id } ?: return "{\"erro\":\"vazio\"}"
        if (it.optBoolean("falta")) return "{\"erro\":\"senha\"}"
        // The system asks once, with its own window; the answer comes back in resultado().
        VpnService.prepare(act)?.let { i ->
            autorizar = id
            act.runOnUiThread {
                try { @Suppress("DEPRECATION") act.startActivityForResult(i, PEDIDO_VPN) }
                catch (e: Exception) { autorizar = ""; chegou = "{\"erro\":\"sem-vpn\"}" }   // some TVs have no VPN window at all
            }
            return "{\"estado\":1}"
        }
        val f = File(pasta(act), "$id.v")
        val texto = abrir(f) ?: return "{\"erro\":\"chave\"}"
        val s = abrir(File(pasta(act), "$id.s")) ?: "\n"
        guardar(act, j.put("ativo", id))
        return pedir(act, "ligar", JSONObject().put("tipo", it.optString("tipo")).put("texto", texto).put("trava", j.optBoolean("trava"))
            .put("usuario", s.substringBefore('\n')).put("senha", s.substringAfter('\n')).toString(), true)
    }
    fun resultado(act: NuvioActivity, pedido: Int, ok: Boolean, d: Intent?): Boolean {
        if (pedido == PEDIDO_VPN) {
            val id = autorizar; autorizar = ""
            if (!ok) chegou = "{\"erro\":\"permissao\"}" else Thread { ligar(act, id) }.start()
            return true
        }
        if (pedido != PEDIDO_ARQUIVO) return false
        val u: Uri? = if (ok) d?.data else null
        if (u != null) Thread {
            chegou = try {
                val b = act.contentResolver.openInputStream(u)!!.use { it.readNBytesAte(TETO + 1) }
                var nome = u.lastPathSegment ?: ""
                act.contentResolver.query(u, arrayOf(android.provider.OpenableColumns.DISPLAY_NAME), null, null, null)?.use { if (it.moveToFirst()) nome = it.getString(0) ?: nome }
                por(act, nome, String(b))
            } catch (e: Exception) { "{\"erro\":\"arquivo\"}" }
        }.start()
        return true
    }
    private fun java.io.InputStream.readNBytesAte(n: Int): ByteArray {
        val o = java.io.ByteArrayOutputStream(); val b = ByteArray(8192)
        while (o.size() < n) { val k = read(b, 0, minOf(b.size, n - o.size())); if (k < 0) break; o.write(b, 0, k) }
        return o.toByteArray()
    }
    private fun usb(c: Context): String {
        val l = JSONArray()
        val raizes = (c.getExternalFilesDirs(null).filterNotNull().mapNotNull { it.path.substringBefore("/Android/").let(::File) } +
            File(Environment.getExternalStorageDirectory(), "Download")).distinct()
        fun olhar(d: File, fundo: Int) {
            for (f in d.listFiles() ?: return) {
                if (l.length() >= 20) return
                if (f.isDirectory) { if (fundo > 0 && !f.name.startsWith(".") && f.name != "Android") olhar(f, fundo - 1) }
                else if (f.length() in 40..TETO && f.extension.lowercase() in listOf("conf", "ovpn")) {
                    val t = try { VpnTexto.tipo(f.readText()) } catch (e: Exception) { "" }
                    if (t.isNotEmpty()) l.put(JSONObject().put("nome", f.name).put("arq", f.path).put("tipo", t))
                }
            }
        }
        raizes.forEach { olhar(it, 2) }
        return JSONObject().put("itens", l).toString()
    }
    /** Where the app comes out on the internet: only the country, asked to Cloudflare's public page. */
    private fun lugar(): String {
        val t0 = System.nanoTime()
        try { Socket().use { it.connect(InetSocketAddress("1.1.1.1", 443), 6000) } } catch (e: Exception) { return "{\"erro\":\"rede\"}" }
        val ms = (System.nanoTime() - t0) / 1_000_000
        val h = URL("https://1.1.1.1/cdn-cgi/trace").openConnection() as HttpURLConnection
        h.connectTimeout = 6000; h.readTimeout = 6000; h.setRequestProperty("Connection", "close")
        val t = h.inputStream.bufferedReader().use { it.readText() }
        val pais = Regex("(?m)^loc=(\\w\\w)").find(t)?.groupValues?.get(1) ?: ""
        return JSONObject().put("pais", pais).put("ms", ms).put("nome", if (pais.isEmpty()) "" else Locale("", pais).displayCountry).toString()
    }
}
