package space.nuvio.nativelegacy

import org.junit.Assert.assertEquals
import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test
import java.net.URL

class ArquivosAppTest {
    @Test fun oQueEhVideo() {
        assertTrue(ArquivosApp.serve("Lost S01E04.MKV")); assertFalse(ArquivosApp.serve("._Lost.mkv")); assertFalse(ArquivosApp.serve("Lost.srt"))
        assertFalse(ArquivosApp.entra("@eaDir")); assertTrue(ArquivosApp.entra("Movies"))
    }
    @Test fun nomes() { assertEquals("A+B çedilha.mkv", ArquivosApp.nomeDe(URL("http://nas/v/A+B%20%C3%A7edilha.mkv"))) }
}
