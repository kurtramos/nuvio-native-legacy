package space.nuvio.nativelegacy

import android.Manifest
import android.app.Activity
import android.content.Context
import android.content.Intent
import android.content.pm.PackageManager
import android.net.Uri
import android.os.Build
import android.os.Environment
import android.os.StatFs
import android.os.storage.StorageManager
import android.provider.DocumentsContract
import android.util.Base64
import android.util.Xml
import org.json.JSONArray
import org.json.JSONObject
import org.xmlpull.v1.XmlPullParser
import java.io.File
import java.io.InputStream
import java.net.HttpURLConnection
import java.net.URL
import java.net.URLDecoder

/**
 * My Files (src/p27_arquivos.inc): where the person's own videos are. USB sticks and this device
 * by themselves, a folder chosen in the system's picker, and a home server by WebDAV. The name and
 * the password of the server are locked with the key of the device (VpnApp.trancar).
 */
object ArquivosApp {
    private const val PEDIDO_PASTA = 7331
    private const val TETO = 4000
    private val VIDEO = setOf("mkv", "mp4", "m4v", "avi", "mov", "webm", "ts", "m2ts", "mts", "wmv", "flv", "mpg", "mpeg", "3gp", "ogv", "vob")
    private val FORA = setOf("android", "lost.dir", "\$recycle.bin", "system volume information", "@eadir", "#recycle", "dcim")
    @Volatile private var veio = ""

    private fun guarda(c: Context) = File(c.filesDir, "arquivos").apply { mkdirs() }
    private fun lista(c: Context): JSONArray = try { JSONArray(File(guarda(c), "lista.json").readText()) } catch (e: Exception) { JSONArray() }
    private fun gravar(c: Context, l: JSONArray) { val t = File(guarda(c), "lista.tmp"); t.writeText(l.toString()); t.renameTo(File(guarda(c), "lista.json")) }
    private fun achar(l: JSONArray, id: String): JSONObject? { for (i in 0 until l.length()) if (l.getJSONObject(i).optString("id") == id) return l.getJSONObject(i); return null }

    fun permitido(c: Context): Boolean = Build.VERSION.SDK_INT < 23 ||
        c.checkSelfPermission(if (Build.VERSION.SDK_INT >= 33) Manifest.permission.READ_MEDIA_VIDEO else Manifest.permission.READ_EXTERNAL_STORAGE) == PackageManager.PERMISSION_GRANTED
    fun pedirPermissao(act: NuvioActivity) {
        if (permitido(act) || Build.VERSION.SDK_INT < 23) return
        act.runOnUiThread { act.requestPermissions(arrayOf(if (Build.VERSION.SDK_INT >= 33) Manifest.permission.READ_MEDIA_VIDEO else Manifest.permission.READ_EXTERNAL_STORAGE), 7332) }
    }

    fun chamar(act: NuvioActivity, acao: String, arg: String): String {
        when (acao) {
            "fontes" -> return fontes(act)
            "pedir" -> pedirPermissao(act)
            "varrer" -> return varrer(act, arg)
            "pasta" -> act.runOnUiThread {
                try {
                    @Suppress("DEPRECATION")
                    act.startActivityForResult(Intent(Intent.ACTION_OPEN_DOCUMENT_TREE).addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_GRANT_PERSISTABLE_URI_PERMISSION), PEDIDO_PASTA)
                } catch (e: Exception) { veio = "{\"erro\":\"seletor\"}" }
            }
            "veio" -> { val r = veio; veio = ""; return r.ifEmpty { "{}" } }
            "servidor" -> return servidor(act, arg)
            "cabecalho" -> return cabecalho(act, arg)
            "privada" -> { val l = lista(act); val id = arg.substringBefore('='); val o = achar(l, id) ?: JSONObject().put("id", id).put("so", "marca").also { l.put(it) }; o.put("privada", arg.endsWith("=1")); gravar(act, l) }
            "tirar" -> {
                val l = lista(act); val n = JSONArray()
                for (i in 0 until l.length()) { val o = l.getJSONObject(i); if (o.optString("id") != arg) n.put(o) else if (o.optString("tipo") == "pasta") try { act.contentResolver.releasePersistableUriPermission(Uri.parse(o.optString("onde")), Intent.FLAG_GRANT_READ_URI_PERMISSION) } catch (e: Exception) { } }
                gravar(act, n); File(guarda(act), "${arg.filter { it.isLetterOrDigit() }}.s").delete()
            }
        }
        return "{}"
    }

    // --- the places ---------------------------------------------------------------------------
    private fun raizes(c: Context): List<Pair<File, String>> {          // a drive and its own name
        val sm = c.getSystemService(Context.STORAGE_SERVICE) as? StorageManager
        val r = ArrayList<Pair<File, String>>()
        for (f in c.getExternalFilesDirs(null).filterNotNull()) {
            val raiz = File(f.path.substringBefore("/Android/"))
            val nome = if (Build.VERSION.SDK_INT >= 24) try { sm?.getStorageVolume(f)?.getDescription(c) ?: "" } catch (e: Exception) { "" } else ""
            r.add(raiz to nome)
        }
        // A stick that the system did not give to apps still shows here on many TV boxes.
        for (f in File("/storage").listFiles() ?: emptyArray()) if (f.name.matches(Regex("[0-9A-Fa-f]{4}-[0-9A-Fa-f]{4}|[0-9A-Fa-f]{16}")) && f.canRead() && r.none { it.first == f }) r.add(f to "")
        return r
    }
    private fun fontes(c: Context): String {
        val l = lista(c); val s = JSONArray()
        val meu = Environment.getExternalStorageDirectory()
        for ((f, nome) in raizes(c)) {
            val aqui = f == meu; val id = if (aqui) "aqui" else "usb" + f.name.filter { it.isLetterOrDigit() }
            val o = JSONObject().put("id", id).put("tipo", if (aqui) "aqui" else "usb").put("nome", if (aqui) "" else nome).put("onde", f.path).put("privada", achar(l, id)?.optBoolean("privada") ?: false)
            try { val t = StatFs(f.path); o.put("total", t.totalBytes).put("livre", t.availableBytes) } catch (e: Exception) { }
            s.put(o)
        }
        for (i in 0 until l.length()) { val o = l.getJSONObject(i); if (o.optString("so").isEmpty()) s.put(JSONObject(o.toString())) }
        return JSONObject().put("itens", s).put("permitido", permitido(c)).toString()
    }

    // --- the videos of one place ----------------------------------------------------------------
    private class Saco { val l = JSONArray(); fun por(nome: String, onde: String, pasta: String, t: Long) { if (l.length() < TETO) l.put(JSONObject().put("n", nome).put("u", onde).put("p", pasta).put("t", t)) } }
    internal fun serve(nome: String): Boolean = !nome.startsWith(".") && nome.substringAfterLast('.', "").lowercase() in VIDEO
    internal fun entra(nome: String): Boolean = !nome.startsWith(".") && nome.lowercase() !in FORA
    private fun dentro(rel: String, n: String) = if (rel.isEmpty()) n else "$rel/$n"
    private fun varrer(c: Context, id: String): String {
        val s = Saco()
        val o = achar(lista(c), id)
        try {
            when {
                id == "aqui" || id.startsWith("usb") -> {
                    val f = raizes(c).map { it.first }.firstOrNull { (if (it == Environment.getExternalStorageDirectory()) "aqui" else "usb" + it.name.filter { q -> q.isLetterOrDigit() }) == id } ?: return "{\"erro\":\"sumiu\"}"
                    olhar(f, "", 7, s)
                }
                o?.optString("tipo") == "pasta" -> arvore(c, Uri.parse(o.optString("onde")), s)
                o?.optString("tipo") == "servidor" -> dav(o.optString("onde"), cabecalho(c, id), "", 6, s, intArrayOf(0))
                else -> return "{\"erro\":\"sumiu\"}"
            }
        } catch (e: SecurityException) { return "{\"erro\":\"permissao\"}" } catch (e: Exception) { if (s.l.length() == 0) return JSONObject().put("erro", if (e is Recusou) "recusou" else "rede").toString() }
        return JSONObject().put("itens", s.l).toString()
    }
    private fun olhar(d: File, rel: String, fundo: Int, s: Saco) {
        for (f in d.listFiles() ?: return) {
            if (f.isDirectory) { if (fundo > 0 && entra(f.name)) olhar(f, dentro(rel, f.name), fundo - 1, s) }
            else if (serve(f.name) && f.length() > 1_000_000L) s.por(f.name, Uri.fromFile(f).toString(), rel, f.length())
        }
    }
    private fun arvore(c: Context, raiz: Uri, s: Saco) {
        fun andar(doc: String, rel: String, fundo: Int) {
            val filhas = ArrayList<Pair<String, String>>()
            c.contentResolver.query(DocumentsContract.buildChildDocumentsUriUsingTree(raiz, doc), arrayOf(DocumentsContract.Document.COLUMN_DOCUMENT_ID, DocumentsContract.Document.COLUMN_DISPLAY_NAME, DocumentsContract.Document.COLUMN_MIME_TYPE, DocumentsContract.Document.COLUMN_SIZE), null, null, null)?.use {
                while (it.moveToNext()) {
                    val id = it.getString(0); val n = it.getString(1) ?: continue
                    if (it.getString(2) == DocumentsContract.Document.MIME_TYPE_DIR) { if (entra(n)) filhas.add(id to n) }
                    else if (serve(n)) s.por(n, DocumentsContract.buildDocumentUriUsingTree(raiz, id).toString(), rel, it.getLong(3))
                }
            }
            if (fundo > 0) for ((id, n) in filhas) andar(id, dentro(rel, n), fundo - 1)
        }
        andar(DocumentsContract.getTreeDocumentId(raiz), "", 7)
    }

    // --- a home server --------------------------------------------------------------------------
    private class Recusou : Exception()
    internal class Dav(val nome: String, val url: String, val pasta: Boolean, val tam: Long)
    internal fun lerDav(x: InputStream, base: URL): List<Dav> {
        val p = Xml.newPullParser(); p.setFeature(XmlPullParser.FEATURE_PROCESS_NAMESPACES, true); p.setInput(x, null)
        val r = ArrayList<Dav>(); var href = ""; var dir = false; var tam = 0L; var em = ""
        while (true) when (p.next()) {
            XmlPullParser.END_DOCUMENT -> return r
            XmlPullParser.START_TAG -> { em = p.name; if (em == "response") { href = ""; dir = false; tam = 0 }; if (em == "collection") dir = true }
            XmlPullParser.TEXT -> if (em == "href" && p.text.isNotBlank()) href = p.text.trim() else if (em == "getcontentlength") tam = p.text.trim().toLongOrNull() ?: tam
            XmlPullParser.END_TAG -> {
                em = ""
                if (p.name == "response" && href.isNotEmpty()) {
                    val u = URL(base, href)
                    if (u.host == base.host && u.path.trimEnd('/') != base.path.trimEnd('/')) r.add(Dav(nomeDe(u), u.toString(), dir, tam))   // only inside the server the person gave
                }
            }
        }
    }
    internal fun nomeDe(u: URL): String = URLDecoder.decode(u.path.trimEnd('/').substringAfterLast('/').replace("+", "%2B"), "UTF-8")
    private fun pedirDav(u: URL, cab: String): List<Dav> {
        val c = u.openConnection() as HttpURLConnection
        try {
            c.connectTimeout = 8000; c.readTimeout = 20000
            // HttpURLConnection does not know the verb: the server reads the one written here.
            try { c.requestMethod = "PROPFIND" } catch (e: java.net.ProtocolException) {
                var k: Class<*>? = c.javaClass
                var alvo: Any = c
                try { val d = c.javaClass.getDeclaredField("delegate"); d.isAccessible = true; alvo = d.get(c) ?: c; k = alvo.javaClass } catch (e: Exception) { }
                while (k != null) { try { val f = k.getDeclaredField("method"); f.isAccessible = true; f.set(alvo, "PROPFIND"); break } catch (e: NoSuchFieldException) { k = k.superclass } }
            }
            c.setRequestProperty("Depth", "1"); c.setRequestProperty("Accept", "*/*")
            if (cab.isNotEmpty()) c.setRequestProperty("Authorization", cab)
            val cod = c.responseCode
            if (cod == 401 || cod == 403) throw Recusou()
            if (cod != 207) throw java.io.IOException("$cod")
            return lerDav(c.inputStream, c.url)
        } finally { c.disconnect() }
    }
    private fun dav(onde: String, cab: String, rel: String, fundo: Int, s: Saco, idas: IntArray) {
        if (idas[0]++ > 400) return                                     // a very large server: the first 400 folders
        for (d in pedirDav(URL(if (onde.endsWith("/")) onde else "$onde/"), cab)) {
            if (d.pasta) { if (fundo > 0 && entra(d.nome)) try { dav(d.url, cab, dentro(rel, d.nome), fundo - 1, s, idas) } catch (e: Recusou) { } }
            else if (serve(d.nome)) s.por(d.nome, d.url, rel, d.tam)
        }
    }
    private fun cabecalho(c: Context, id: String): String {
        val t = VpnApp.abrir(File(guarda(c), "${id.filter { it.isLetterOrDigit() }}.s")) ?: return ""
        return if (t == "\n") "" else "Basic " + Base64.encodeToString(t.replaceFirst("\n", ":").toByteArray(), Base64.NO_WRAP)
    }
    // "address\nuser\npassword\nname": looks at it first, keeps it only when it answers.
    private fun servidor(c: Context, arg: String): String {
        val p = arg.split('\n') + listOf("", "", "")
        var e = p[0].trim(); if (!e.contains("://")) e = "http://$e"
        val cab = if (p[1].isEmpty() && p[2].isEmpty()) "" else "Basic " + Base64.encodeToString("${p[1]}:${p[2]}".toByteArray(), Base64.NO_WRAP)
        try { pedirDav(URL(if (e.endsWith("/")) e else "$e/"), cab) } catch (x: Recusou) { return "{\"erro\":\"recusou\"}" } catch (x: Exception) { return "{\"erro\":\"rede\"}" }
        val id = "srv" + java.lang.Long.toString(System.currentTimeMillis(), 36)
        VpnApp.trancar(File(guarda(c), "$id.s"), p[1] + "\n" + p[2])
        gravar(c, lista(c).put(JSONObject().put("id", id).put("tipo", "servidor").put("nome", p[3].ifBlank { URL(e).host }).put("onde", e)))
        return JSONObject().put("id", id).toString()
    }

    fun resultado(act: NuvioActivity, pedido: Int, ok: Boolean, d: Intent?): Boolean {
        if (pedido != PEDIDO_PASTA) return false
        val u = if (ok) d?.data else null
        if (u == null) { veio = ""; return true }
        try { act.contentResolver.takePersistableUriPermission(u, Intent.FLAG_GRANT_READ_URI_PERMISSION) } catch (e: SecurityException) { }
        val id = "dir" + java.lang.Long.toString(System.currentTimeMillis(), 36)
        val nome = DocumentsContract.getTreeDocumentId(u).substringAfterLast(':').substringAfterLast('/').ifEmpty { DocumentsContract.getTreeDocumentId(u).substringBefore(':') }
        gravar(act, lista(act).put(JSONObject().put("id", id).put("tipo", "pasta").put("nome", nome).put("onde", u.toString())))
        veio = JSONObject().put("id", id).toString()
        return true
    }
}
