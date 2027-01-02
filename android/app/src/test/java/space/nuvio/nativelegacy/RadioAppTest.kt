package space.nuvio.nativelegacy

import org.junit.Assert.assertEquals
import org.junit.Test

class RadioAppTest {
    @Test fun tituloDaEstacao() {
        assertEquals("Ben&Ben - Leaves", RadioApp.titulo("StreamTitle='Ben&Ben - Leaves';StreamUrl='';\u0000\u0000".toByteArray()))
        assertEquals("It's Ok", RadioApp.titulo("StreamTitle='It's Ok';\u0000".toByteArray()))
        assertEquals("Beyoncé", RadioApp.titulo("StreamTitle='Beyoncé';".toByteArray(Charsets.ISO_8859_1)))
        assertEquals("", RadioApp.titulo("StreamUrl='x';".toByteArray()))
    }
    @Test fun nomesDosPaises() {
        val r = RadioApp.chamar("paises", "pt-BR\nPH,JP,xx1").lines()
        assertEquals("PH=Filipinas", r[1]); assertEquals("JP=Japão", r[2]); assertEquals("", r[3])
    }
}
