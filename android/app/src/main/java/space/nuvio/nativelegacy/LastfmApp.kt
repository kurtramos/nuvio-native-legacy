package space.nuvio.nativelegacy

import android.content.Context
import org.json.JSONArray
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL
import java.net.URLEncoder
import java.security.MessageDigest

/**
 * Last.fm: the songs of LegacyMusic go to the person's own page there. Off until someone links an
 * account, one link for each profile. Linking is done on the phone (Last.fm's own page: no password
 * is ever typed here). Songs played without internet wait here and go later.
 * The app key comes from the build (LASTFM_KEY and LASTFM_SECRET) or from the person.
 */
object LastfmApp {
    private const val API = "https://ws.audioscrobbler.com/2.0/"
    private const val ESPERA = 200
    private var pedido = ""                    // the token being confirmed on the phone

    private fun prefs(c: Context) = c.getSharedPreferences("lastfm", Context.MODE_PRIVATE)
    private fun chave(c: Context) = prefs(c).getString("chave", "")!!.ifEmpty { BuildConfig.LASTFM_KEY }
    private fun segredo(c: Context) = prefs(c).getString("segredo", "")!!.ifEmpty { BuildConfig.LASTFM_SECRET }
    internal fun chaveServe(s: String) = s.length == 32 && s.all { it in '0'..'9' || it in 'a'..'f' }
    internal fun assinar(p: Map<String, String>, segredo: String): String =
        MessageDigest.getInstance("MD5").digest((p.toSortedMap().entries.joinToString("") { it.key + it.value } + segredo).toByteArray()).joinToString("") { "%02x".format(it) }
    /** What is sent for the waiting songs: fifty at most, each with its number. */
    internal fun lote(v: List<JSONObject>): Map<String, String> {
        val m = HashMap<String, String>()
        v.take(50).forEachIndexed { i, o -> m["artist[$i]"] = o.getString("a"); m["track[$i]"] = o.getString("t"); m["timestamp[$i]"] = o.getLong("q").toString(); if (o.optInt("d") > 0) m["duration[$i]"] = o.optInt("d").toString() }
        return m
    }

    private fun pedir(c: Context, metodo: String, mais: Map<String, String>): JSONObject {
        val p = HashMap(mais); p["method"] = metodo; p["api_key"] = chave(c)
        val corpo = (p + mapOf("api_sig" to assinar(p, segredo(c)), "format" to "json")).entries.joinToString("&") { URLEncoder.encode(it.key, "UTF-8") + "=" + URLEncoder.encode(it.value, "UTF-8") }.toByteArray()
        val h = URL(API).openConnection() as HttpURLConnection
        h.connectTimeout = 8000; h.readTimeout = 12000; h.requestMethod = "POST"; h.doOutput = true
        h.setRequestProperty("User-Agent", "NuvioLegacyPlus")
        h.setFixedLengthStreamingMode(corpo.size); h.outputStream.use { it.write(corpo) }
        val t = (if (h.responseCode < 400) h.inputStream else h.errorStream)?.use { String(it.readBytes()) } ?: ""
        return JSONObject(t)
    }
    private fun estado(c: Context, perfil: String) = JSONObject().put("chave", if (chave(c).isNotEmpty() && segredo(c).isNotEmpty()) 1 else 0)
        .put("minha", if (prefs(c).getString("chave", "")!!.isNotEmpty()) 1 else 0)
        .put("nome", prefs(c).getString("n:$perfil", "")).put("conta", prefs(c).getInt("c:$perfil", 0)).put("espera", fila(c, perfil).size)
    private fun fila(c: Context, perfil: String): List<JSONObject> = try { val a = JSONArray(prefs(c).getString("f:$perfil", "[]")); List(a.length()) { a.getJSONObject(it) } } catch (_: Exception) { emptyList() }
    private fun sair(c: Context, perfil: String) { prefs(c).edit().remove("s:$perfil").remove("n:$perfil").remove("c:$perfil").remove("f:$perfil").apply() }

    /** arg: the profile, then what the action needs, one a line. */
    @Synchronized fun chamar(c: Context, acao: String, arg: String): String {
        val l = arg.split('\n'); val perfil = l[0]
        try {
            when (acao) {
                "chaves" -> {
                    val k = l.getOrElse(1) { "" }.trim().lowercase(); val s = l.getOrElse(2) { "" }.trim().lowercase()
                    if (k.isEmpty()) prefs(c).edit().remove("chave").remove("segredo").apply()
                    else { if (!chaveServe(k) || !chaveServe(s)) return "{\"erro\":\"chave\"}"; prefs(c).edit().putString("chave", k).putString("segredo", s).apply() }
                }
                "ligar" -> {
                    val j = pedir(c, "auth.getToken", emptyMap())
                    pedido = j.optString("token")
                    if (pedido.isEmpty()) return "{\"erro\":\"${if (j.optInt("error") in intArrayOf(10, 13, 26)) "chave" else "rede"}\"}"
                    return estado(c, perfil).put("url", "https://www.last.fm/api/auth/?api_key=${chave(c)}&token=$pedido").toString()
                }
                "sessao" -> {                        // error 14: not confirmed yet; 15: the token got old
                    if (pedido.isEmpty()) return "{\"erro\":\"velho\"}"
                    val j = pedir(c, "auth.getSession", mapOf("token" to pedido)); val s = j.optJSONObject("session")
                    if (s == null) return when (j.optInt("error")) { 14 -> "{\"falta\":1}"; 4, 15 -> { pedido = ""; "{\"erro\":\"velho\"}" } else -> "{\"erro\":\"rede\"}" }
                    pedido = ""
                    prefs(c).edit().putString("s:$perfil", s.getString("key")).putString("n:$perfil", s.getString("name")).apply()
                }
                "sair" -> sair(c, perfil)
                "agora" -> {
                    val s = prefs(c).getString("s:$perfil", "")!!
                    if (s.isNotEmpty()) pedir(c, "track.updateNowPlaying", HashMap(mapOf("sk" to s, "artist" to l[1], "track" to l[2])).apply { if ((l.getOrNull(3)?.toIntOrNull() ?: 0) > 0) put("duration", l[3]) })
                }
                "tocou" -> {
                    val s = prefs(c).getString("s:$perfil", "")!!
                    if (s.isEmpty()) return estado(c, perfil).toString()
                    var f = fila(c, perfil)
                    if (l.size >= 5) f = (f + JSONObject().put("a", l[1]).put("t", l[2]).put("d", l[3].toIntOrNull() ?: 0).put("q", l[4].toLong())).takeLast(ESPERA)
                    prefs(c).edit().putString("f:$perfil", JSONArray(f).toString()).commit()
                    while (f.isNotEmpty()) {
                        val vai = f.take(50); val j = pedir(c, "track.scrobble", lote(vai) + ("sk" to s))
                        when (j.optInt("error")) { 0 -> {}; 9 -> { sair(c, perfil); return "{\"erro\":\"saiu\"}" }; 8, 11, 16, 29 -> return estado(c, perfil).toString(); else -> {} }       // 9: unlinked there. 8/11/16/29: later. Others: these will never go
                        f = f.drop(vai.size)
                        prefs(c).edit().putString("f:$perfil", JSONArray(f).toString()).putInt("c:$perfil", prefs(c).getInt("c:$perfil", 0) + (if (j.has("error")) 0 else vai.size)).apply()
                    }
                }
            }
        } catch (_: Exception) { return if (acao == "tocou") estado(c, perfil).toString() else "{\"erro\":\"rede\"}" }
        return estado(c, perfil).toString()
    }
}
