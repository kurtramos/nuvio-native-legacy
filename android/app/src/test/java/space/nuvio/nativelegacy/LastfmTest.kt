package space.nuvio.nativelegacy

import org.json.JSONObject
import org.junit.Assert.*
import org.junit.Test

class LastfmTest {
    @Test fun signsInTheOrderOfTheNames() {
        // md5("api_keyxxxxxxxxmethodauth.getSessiontokenyyyyyyilovecher"), the worked example of the documentation
        val e = java.security.MessageDigest.getInstance("MD5").digest("api_keyxxxxxxxxmethodauth.getSessiontokenyyyyyyilovecher".toByteArray()).joinToString("") { "%02x".format(it) }
        assertEquals(e, LastfmApp.assinar(mapOf("token" to "yyyyyy", "method" to "auth.getSession", "api_key" to "xxxxxxxx"), "ilovecher"))
    }
    @Test fun keys() { assertTrue(LastfmApp.chaveServe("0123456789abcdef0123456789abcdef")); assertFalse(LastfmApp.chaveServe("0123")); assertFalse(LastfmApp.chaveServe("z".repeat(32))) }
}
