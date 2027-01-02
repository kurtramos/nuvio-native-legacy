package space.nuvio.nativelegacy

import java.io.InputStream
import java.net.HttpURLConnection
import java.net.URL
import java.util.Locale

/** World radio (src/p27_radio.inc): the names of the countries, and the song a station says it plays. */
object RadioApp {
    fun chamar(acao: String, arg: String): String = when (acao) {
        "paises" -> paises(arg)
        "agora" -> agora(arg)
        else -> ""
    }
    // "en-US\nPH,JP" -> first line: the country of this device, then "PH=Philippines" a line.
    private fun paises(arg: String): String {
        val l = Locale.forLanguageTag(arg.substringBefore('\n').ifEmpty { "en" })
        val s = StringBuilder("=").append(Locale.getDefault().country).append('\n')
        for (c in arg.substringAfter('\n').split(',')) if (c.length == 2) s.append(c).append('=').append(Locale("", c).getDisplayCountry(l)).append('\n')
        return s.toString()
    }
    internal fun titulo(meta: ByteArray): String {
        val utf = String(meta, Charsets.UTF_8)
        val t = if (utf.indexOf('\uFFFD') >= 0) String(meta, Charsets.ISO_8859_1) else utf
        val i = t.indexOf("StreamTitle='")
        if (i < 0) return ""
        val f = t.indexOf("';", i + 13)
        return t.substring(i + 13, if (f < 0) t.trimEnd('\u0000', ';', '\'').length.coerceAtLeast(i + 13) else f).trim()
    }
    private fun cheio(e: InputStream, b: ByteArray, n: Int): Boolean { var k = 0; while (k < n) { val r = e.read(b, k, n - k); if (r < 0) return false; k += r }; return true }
    // The name travels inside the sound, once every `icy-metaint` bytes: a second, short listen reads one.
    private fun agora(url: String): String {
        var u = URL(url)
        repeat(4) {
            val c = u.openConnection() as HttpURLConnection
            try {
                c.connectTimeout = 6000; c.readTimeout = 8000; c.instanceFollowRedirects = false
                c.setRequestProperty("Icy-MetaData", "1")
                if (c.responseCode in 300..399) { u = URL(u, c.getHeaderField("Location") ?: return ""); return@repeat }
                val salto = c.getHeaderFieldInt("icy-metaint", 0)
                if (salto !in 1..262144) return ""
                val e = c.inputStream
                repeat(3) {                                     // most pieces are empty: "nothing new"
                    if (!cheio(e, ByteArray(salto), salto)) return ""
                    val n = e.read() * 16
                    if (n > 0) { val b = ByteArray(n); return if (cheio(e, b, n)) titulo(b) else "" }
                }
                return ""
            } finally { c.disconnect() }
        }
        return ""
    }
}
