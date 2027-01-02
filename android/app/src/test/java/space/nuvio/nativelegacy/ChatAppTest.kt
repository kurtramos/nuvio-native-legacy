package space.nuvio.nativelegacy

import org.json.JSONObject
import org.junit.Assert.assertEquals
import org.junit.Test

class ChatAppTest {
    private fun ler(s: String) = JSONObject(ChatApp.ler(JSONObject(s)))
    @Test fun mensagens() {
        val r = ler("""{"continuations":[{"invalidationContinuationData":{"timeoutMs":99999,"continuation":"AB"}}],"actions":[
          {"addChatItemAction":{"item":{"liveChatTextMessageRenderer":{"message":{"runs":[{"text":"Hello "},{"emoji":{"emojiId":"UCabc/long"}},{"text":"Cebu"}]},"authorName":{"simpleText":"@ana"}}}}},
          {"addChatItemAction":{"item":{"liveChatViewerEngagementMessageRenderer":{}}}},
          {"markChatItemAsDeletedAction":{}},
          {"addChatItemAction":{"item":{"liveChatTextMessageRenderer":{"message":{"runs":[{"emoji":{"emojiId":"UCx/only"}}]},"authorName":{"simpleText":"@b"}}}}}]}""")
        assertEquals("AB", r.getString("prox")); assertEquals(10000, r.getInt("ms"))
        assertEquals(1, r.getJSONArray("itens").length())
        assertEquals("ana", r.getJSONArray("itens").getJSONObject(0).getString("a")); assertEquals("Hello Cebu", r.getJSONArray("itens").getJSONObject(0).getString("t"))
    }
    @Test fun fim() { val r = ler("{}"); assertEquals("", r.getString("prox")); assertEquals(0, r.getJSONArray("itens").length()) }
}
