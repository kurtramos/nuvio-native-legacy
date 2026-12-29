package space.nuvio.nativelegacy

import org.junit.Assert.assertEquals
import org.junit.Assert.assertTrue
import org.junit.Test

class TetoBufferTest {
    private val mb = 1L shl 20

    @Test fun theTvKeepsItsBufferWithTheSmallHeap() {
        assertEquals(48 * mb, TetoBuffer.base(512 * mb))
        assertEquals(48 * mb, TetoBuffer.base(192 * mb))
        assertEquals(80 * mb, TetoBuffer.alto(512 * mb))
        assertEquals(80 * mb, TetoBuffer.alto(192 * mb))
    }

    @Test fun aSmallerHeapStillGetsLess() {
        assertEquals(24 * mb, TetoBuffer.base(128 * mb))
        assertEquals(128 * mb / 5, TetoBuffer.alto(128 * mb))
    }

    @Test fun aBoxWithOneGigabyteKeepsLittleOfTheFilm() {
        assertEquals(48 * mb, TetoBuffer.alto(384 * mb, 950 * mb))
        assertEquals(80 * mb, TetoBuffer.pedido(384 * mb, 950 * mb))
        assertEquals(80 * mb, TetoBuffer.alto(512 * mb, 2000 * mb))
        assertEquals(170 * mb, TetoBuffer.pedido(512 * mb, 2000 * mb) / mb * mb)
    }

    @Test fun neverMoreThanHalfOfTheHeap() {
        for (h in listOf(96L, 128L, 192L, 256L, 384L, 512L))
            for (v in listOf(TetoBuffer.base(h * mb), TetoBuffer.alto(h * mb), TetoBuffer.pedido(h * mb)))
                assertTrue("$h", v <= h * mb / 2)
    }
}
