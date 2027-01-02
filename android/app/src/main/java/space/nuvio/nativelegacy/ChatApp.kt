package space.nuvio.nativelegacy

import org.json.JSONArray
import org.json.JSONObject
import org.schabi.newpipe.extractor.NewPipe
import org.schabi.newpipe.extractor.services.youtube.YoutubeParsingHelper

/** The chat of a live video of LegacyTube (src/p27_chat.inc): read only, nobody is signed in. */
object ChatApp {
    private fun JSONObject.ob(k: String): JSONObject = optJSONObject(k) ?: JSONObject()
    private fun JSONObject.lista(k: String): List<JSONObject> = optJSONArray(k)?.let { a -> (0 until a.length()).mapNotNull { a.optJSONObject(it) } } ?: emptyList()
    private fun pedir(onde: String, campo: String, valor: String): JSONObject {
        val cliente = JSONObject().put("clientName", "WEB").put("clientVersion", YoutubeParsingHelper.getClientVersion()).put("hl", "en").put("gl", "US")
        val corpo = JSONObject().put("context", JSONObject().put("client", cliente)).put(campo, valor).toString()
        val r = NewPipe.getDownloader().post("https://www.youtube.com/youtubei/v1/$onde?prettyPrint=false",
            mapOf("Content-Type" to listOf("application/json"), "Origin" to listOf("https://www.youtube.com"), "Referer" to listOf("https://www.youtube.com")), corpo.toByteArray(Charsets.UTF_8))
        return JSONObject(r.responseBody())
    }
    /** "id\n" opens, "id\nplace" goes on. {itens:[{a,t}],prox,ms}; prox "" = there is no chat (any more). */
    fun chamar(acao: String, arg: String): String {
        if (acao != "ler") return "{}"
        val id = arg.substringBefore('\n'); var lugar = arg.substringAfter('\n', "")
        LegacyTube.garantirNewPipe()
        if (lugar.isEmpty()) {
            val c = pedir("next", "videoId", id).ob("contents").ob("twoColumnWatchNextResults").ob("conversationBar").ob("liveChatRenderer")
            lugar = proximo(c).first
            if (lugar.isEmpty()) return JSONObject().put("prox", "").put("itens", JSONArray()).toString()
        }
        return ler(pedir("live_chat/get_live_chat", "continuation", lugar).ob("continuationContents").ob("liveChatContinuation"))
    }
    private fun proximo(c: JSONObject): Pair<String, Int> {
        for (x in c.lista("continuations"))
            for (k in arrayOf("invalidationContinuationData", "timedContinuationData", "reloadContinuationData")) {
                val d = x.ob(k)
                val s = d.optString("continuation", "")
                if (s.isNotEmpty()) return s to d.optInt("timeoutMs", 3000)
            }
        return "" to 0
    }
    internal fun ler(c: JSONObject): String {
        val itens = JSONArray()
        for (a in c.lista("actions")) {
            val i = a.ob("addChatItemAction").ob("item")
            val m = when {
                i.has("liveChatTextMessageRenderer") -> i.ob("liveChatTextMessageRenderer")
                i.has("liveChatPaidMessageRenderer") -> i.ob("liveChatPaidMessageRenderer")
                else -> continue
            }
            val t = m.ob("message").lista("runs").joinToString("") { r ->
                r.optString("text").ifEmpty { null } ?: r.ob("emoji").optString("emojiId", "").takeIf { it.length in 1..4 } ?: ""
            }.replace(Regex("\\s+"), " ").trim()
            val quem = m.ob("authorName").optString("simpleText", "").removePrefix("@").trim()
            if (t.isEmpty() || quem.isEmpty()) continue
            itens.put(JSONObject().put("a", quem.take(40)).put("t", t.take(300)))
        }
        while (itens.length() > 30) itens.remove(0)
        val (p, ms) = proximo(c)
        return JSONObject().put("prox", p).put("ms", ms.coerceIn(1500, 10000)).put("itens", itens).toString()
    }
}
