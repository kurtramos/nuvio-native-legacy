package space.nuvio.nativelegacy

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Assert.assertTrue
import org.junit.Test
import space.nuvio.nativelegacy.LtQualidade.Familia
import space.nuvio.nativelegacy.LtQualidade.Opcao

class LtQualidadeTest {
    private fun o(itag: Int, h: Int, fps: Int, f: Familia, hdr: Boolean = false, br: Int = h * 1000) =
        Opcao(itag, h * 16 / 9, h, fps, f, hdr, br)

    // What YouTube serves for a typical 4K60 upload (H.264 stops at 1080p).
    private val tudo = listOf(
        o(134, 360, 30, Familia.AVC), o(243, 360, 30, Familia.VP9), o(396, 360, 30, Familia.AV1),
        o(135, 480, 30, Familia.AVC), o(244, 480, 30, Familia.VP9),
        o(298, 720, 60, Familia.AVC), o(302, 720, 60, Familia.VP9), o(398, 720, 60, Familia.AV1),
        o(299, 1080, 60, Familia.AVC), o(303, 1080, 60, Familia.VP9), o(399, 1080, 60, Familia.AV1),
        o(308, 1440, 60, Familia.VP9), o(400, 1440, 60, Familia.AV1),
        o(315, 2160, 60, Familia.VP9), o(401, 2160, 60, Familia.AV1),
    )
    private val todos: (Opcao) -> Boolean = { true }

    // A clip of 200 s, one small picture every 2 s: black start, a still scene, a busy one, a still end.
    @Test fun piecesRepeatWellAndSkipTheDark() {
        val s = Array(100) { i -> IntArray(6) { k -> when {
            i < 12 -> 0
            i in 20..30 -> 90
            i in 76..90 -> 140
            else -> 40 + (i * 53 + k * 31) % 180
        } } }
        val p = LtQualidade.pecas(s, 2000, 200000, 8000)
        assertTrue("calm " + p[0], p[0] in 40000L..52000L)
        assertTrue("middle " + p[1], p[1] in 72000L..148000L)
        assertTrue("end " + p[2], p[2] in 152000L..172000L)
        assertTrue(p.all { it + 8000 <= 200000 })
    }
    @Test fun piecesOfAShortClipStayInside() {
        val p = LtQualidade.pecas(Array(9) { IntArray(3) { 100 } }, 2500, 22000, 8000)
        assertTrue(p.joinToString(), p.all { it in 0..14000 })
    }

    @Test fun autoPrefersVp9AndKeepsOnePerClass() {
        val e = LtQualidade.escada(tudo, 0, false, false, todos)
        assertEquals(listOf(2160, 1440, 1080, 720, 480, 360), e.map { it.altura })
        assertTrue(e.all { it.familia == Familia.VP9 })
    }

    @Test fun preferH264FallsBackToVp9AboveTenEighty() {
        val e = LtQualidade.escada(tudo, 1, false, false, todos)
        assertEquals(Familia.VP9, e.first { it.altura == 2160 }.familia)
        assertEquals(Familia.AVC, e.first { it.altura == 1080 }.familia)
    }

    @Test fun h264OnlyStopsAtTenEighty() {
        val e = LtQualidade.escada(tudo, 3, false, false, todos)
        assertEquals(1080, e.first().altura)
        assertTrue(e.all { it.familia == Familia.AVC })
    }

    @Test fun weakDeviceIsH264UpTo720() {
        val e = LtQualidade.escada(tudo, 2, true, true, todos)
        assertEquals(listOf(720, 480, 360), e.map { it.altura })
        assertTrue(e.all { it.familia == Familia.AVC })
    }

    @Test fun onlyHardwareDecodableCodecsEnter() {
        // A box with H.264 and VP9 up to 1080p only.
        val dec: (Opcao) -> Boolean = { it.familia != Familia.AV1 && it.altura <= 1080 }
        val e = LtQualidade.escada(tudo, 2, false, false, dec)
        assertEquals(1080, e.first().altura)
        assertTrue(e.none { it.familia == Familia.AV1 })
    }

    @Test fun hdrOnlyWithAnHdrScreen() {
        val com = tudo + o(337, 2160, 60, Familia.VP9, hdr = true)
        assertTrue(LtQualidade.escada(com, 0, false, false, todos).none { it.hdr })
        assertTrue(LtQualidade.escada(com, 0, false, true, todos).any { it.hdr })
    }

    @Test fun automaticFollowsTheScreenAndTheCap() {
        val e = LtQualidade.escada(tudo, 0, false, true, todos)
        assertEquals(2160, LtQualidade.automatica(e, 2160, 0)?.altura)
        assertEquals(720, LtQualidade.automatica(e, 720, 0)?.altura)
        assertEquals(1080, LtQualidade.automatica(e, 2160, 1080)?.altura)
        assertNull(LtQualidade.automatica(emptyList(), 1080, 0))
    }

    @Test fun screenHeights() {
        assertEquals(2160, LtQualidade.alturaDeTela(3840, 2160))
        assertEquals(1080, LtQualidade.alturaDeTela(1920, 1080))
        assertEquals(720, LtQualidade.alturaDeTela(1280, 720))
        assertEquals(1080, LtQualidade.alturaDeTela(1080, 2400))   // phone in portrait
    }

    @Test fun codecFamilies() {
        assertEquals(Familia.AVC, Familia.de("avc1.640028"))
        assertEquals(Familia.VP9, Familia.de("vp9"))
        assertEquals(Familia.VP9, Familia.de("vp09.02.51.10"))
        assertEquals(Familia.AV1, Familia.de("av01.0.08M.08"))
        assertNull(Familia.de("hev1"))
    }
}
