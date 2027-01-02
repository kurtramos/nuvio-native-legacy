package space.nuvio.nativelegacy

import org.junit.Assert.*
import org.junit.Test

class VpnTextoTest {
    private val wg = "[Interface]\nPrivateKey = aaa\nAddress = 10.2.0.2/32\nDNS = 10.2.0.1\nPostUp = rm -rf /\n\n[Peer]\nPublicKey = bbb\nAllowedIPs = 0.0.0.0/0, ::/0\nEndpoint = 1.2.3.4:51820\n"
    private fun num(s: String) = s.split(".").fold(0L) { a, p -> (a shl 8) or p.toLong() }
    private fun rota(ip: String) = VpnTexto.PUBLICAS.any { val (a, m) = it.split("/"); val n = 32 - m.toInt(); (num(a) shr n) == (num(ip) shr n) }

    @Test fun kinds() {
        assertEquals("wg", VpnTexto.tipo(wg))
        assertEquals("ovpn", VpnTexto.tipo("client\ndev tun\nremote vpn.example.com 1194 udp\n<ca>\n</ca>\n"))
        assertEquals("", VpnTexto.tipo("hello")); assertEquals("", VpnTexto.tipo("<html>remote control</html>"))
    }
    @Test fun homeNetworkStaysOut() {
        for (i in listOf("192.168.1.10", "10.0.0.5", "172.16.0.1", "172.31.255.255", "169.254.1.1", "239.255.255.250")) assertFalse(i, rota(i))
        for (i in listOf("8.8.8.8", "1.1.1.1", "172.15.0.1", "172.32.0.1", "192.167.1.1", "192.169.0.1", "11.0.0.1", "223.255.255.1")) assertTrue(i, rota(i))
    }
    @Test fun onlyThisAppAndNoScripts() {
        val r = VpnTexto.soDoApp(wg, "a.b.c")
        assertTrue(r.contains("IncludedApplications = a.b.c")); assertFalse(r.contains("PostUp"))
        assertTrue(r.contains("10.2.0.1/32")); assertTrue(r.contains("::/0")); assertFalse(r.contains(" 0.0.0.0/0"))
        assertEquals(1, Regex("PersistentKeepalive = 25").findAll(r).count())
    }
    @Test fun splitTunnelIsKept() {
        val r = VpnTexto.soDoApp(wg.replace("0.0.0.0/0, ::/0", "10.9.0.0/24"), "a.b.c")
        assertTrue(r.contains("AllowedIPs = 10.9.0.0/24")); assertFalse(r.contains("::/0"))
    }
    @Test fun serverAndPassword() {
        assertEquals("1.2.3.4", VpnTexto.servidor(wg))
        assertTrue(VpnTexto.pedeSenha("client\nauth-user-pass\n")); assertFalse(VpnTexto.pedeSenha("client\n"))
    }
    @Test fun openVpnRoutes() {
        val r = VpnTexto.rotasOvpn(listOf("10.96.0.37/16"), "10.96.0.1 1.1.1.1")
        assertTrue("10.96.0.0/16" in r); assertTrue("10.96.0.1/32" in r); assertFalse("::/0" in r)
        assertFalse(r.any { it.startsWith("192.168.") || it == "0.0.0.0/0" })
        assertTrue("::/0" in VpnTexto.rotasOvpn(listOf("10.8.0.2/24", "fd00::2/64"), ""))
    }
}
