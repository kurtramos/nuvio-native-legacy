package space.nuvio.nativelegacy

import org.junit.Assert.*
import org.junit.Test
import java.net.InetAddress

/** The phone remote: who is heard, and what a broken request does. */
class RemoteTest {
    private fun ler(s: String) = ControleApp.ler(s.toByteArray().inputStream())
    @Test fun readsARequest() {
        val p = ler("POST /k?x=1 HTTP/1.1\r\nHost: 192.168.1.5:47803\r\nX-T: abc\r\nContent-Length: 4\r\n\r\nup|dEXTRA")!!
        assertEquals("POST", p.metodo); assertEquals("/k", p.caminho); assertEquals("up|d", p.corpo); assertEquals("abc", p.cab["x-t"])
    }
    @Test fun refusesBrokenOnes() {
        assertNull(ler("GET /\r\n\r\n")); assertNull(ler("GET / HTTP/1.1\r\nHost: a")); assertNull(ler(""))
        assertNull(ler("POST /k HTTP/1.1\r\nContent-Length: 9999999\r\n\r\n")); assertNull(ler("POST /k HTTP/1.1\r\nContent-Length: -1\r\n\r\n"))
        assertNull(ler("POST /k HTTP/1.1\r\nContent-Length: 50\r\n\r\nshort")); assertNull(ler("GET / HTTP/1.1\r\nA: " + "x".repeat(9000) + "\r\n\r\n"))
    }
    @Test fun onlyByOurOwnNumber() {
        assertTrue(ControleApp.hostServe("192.168.1.5:47803", null, "192.168.1.5", 47803))
        assertTrue(ControleApp.hostServe("192.168.1.5:47803", "http://192.168.1.5:47803", "192.168.1.5", 47803))
        assertFalse(ControleApp.hostServe("evil.example:47803", null, "192.168.1.5", 47803))
        assertFalse(ControleApp.hostServe("192.168.1.5:47803", "https://evil.example", "192.168.1.5", 47803))
        assertFalse(ControleApp.hostServe(null, null, "192.168.1.5", 47803))
    }
    @Test fun onlyFromTheHomeNetwork() {
        for (a in listOf("192.168.1.9", "10.0.0.3", "172.16.4.4", "127.0.0.1", "fe80::1", "fd00::5")) assertTrue(a, ControleApp.deCasa(InetAddress.getByName(a)))
        for (a in listOf("8.8.8.8", "172.32.0.1", "2001:4860:4860::8888")) assertFalse(a, ControleApp.deCasa(InetAddress.getByName(a)))
    }
}
