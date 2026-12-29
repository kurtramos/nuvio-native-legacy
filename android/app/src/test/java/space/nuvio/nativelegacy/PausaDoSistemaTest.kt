package space.nuvio.nativelegacy

import org.junit.Assert.assertEquals
import org.junit.Test
import space.nuvio.nativelegacy.PausaDoSistema.OBEDECER
import space.nuvio.nativelegacy.PausaDoSistema.SEGUIR
import space.nuvio.nativelegacy.PausaDoSistema.VER_DE_NOVO

class PausaDoSistemaTest {
    private fun d(ligada: Boolean = true, frente: Boolean = false, sonho: Boolean = false, casa: Boolean = false,
                  ha: Long = 500, ultima: Boolean = false) = PausaDoSistema.decidir(ligada, frente, sonho, casa, ha, ultima)

    @Test fun homeKeepsPlaying() = assertEquals(SEGUIR, d(casa = true))
    @Test fun backToTheAppKeepsPlaying() = assertEquals(SEGUIR, d(frente = true))
    @Test fun theScreenSaverKeepsPlaying() = assertEquals(SEGUIR, d(sonho = true))
    @Test fun aSleepingTvPauses() = assertEquals(OBEDECER, d(ligada = false, casa = true))
    @Test fun anotherAppOrInputPauses() {
        assertEquals(VER_DE_NOVO, d())
        assertEquals(OBEDECER, d(ultima = true))
    }
    @Test fun aPauseWithoutAChangeOfAppPauses() {
        assertEquals(VER_DE_NOVO, d(frente = true, ha = 60_000))
        assertEquals(OBEDECER, d(frente = true, ha = 60_000, ultima = true))
        assertEquals(OBEDECER, d(casa = true, ha = 60_000, ultima = true))
    }
    @Test fun aSlowTvGetsASecondLook() = assertEquals(SEGUIR, d(casa = true, ha = 1500, ultima = true))
}
