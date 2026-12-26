package space.nuvio.nativelegacy

import androidx.media3.common.C
import androidx.media3.common.audio.AudioProcessor
import org.junit.Assert.*
import org.junit.Test
import java.nio.ByteBuffer
import java.nio.ByteOrder
import kotlin.math.PI
import kotlin.math.abs
import kotlin.math.log10
import kotlin.math.sin
import kotlin.math.sqrt

// The equalizer math (EqMath.kt) and the chain/processor that run it.
@androidx.annotation.OptIn(androidx.media3.common.util.UnstableApi::class)
class EqMathTest {
    private val fs = 48000.0

    private fun coef(tipo: EqMath.Tipo, f0: Double, db: Double): DoubleArray =
        DoubleArray(5).also { EqMath.coeficientes(tipo, f0, db, fs, it, 0) }

    @Test fun zeroDbIsIdentity() {
        for (t in EqMath.Tipo.values()) {
            val c = coef(t, 1000.0, 0.0)
            for (f in listOf(20.0, 100.0, 1000.0, 10000.0, 20000.0))
                assertEquals(0.0, EqMath.respostaDb(c, 0, f, fs), 1e-9)
        }
    }

    @Test fun peakingHitsItsGainAtTheCentre() {
        for (db in listOf(-12.0, -6.0, 3.0, 12.0)) {
            val c = coef(EqMath.Tipo.PICO, 1000.0, db)
            assertEquals(db, EqMath.respostaDb(c, 0, 1000.0, fs), 0.01)
            // Far away it is flat.
            assertEquals(0.0, EqMath.respostaDb(c, 0, 30.0, fs), 0.3)
            assertEquals(0.0, EqMath.respostaDb(c, 0, 18000.0, fs), 0.5)
        }
    }

    @Test fun shelvesReachTheirGainOnTheirSide() {
        val g = coef(EqMath.Tipo.PRAT_GRAVE, 100.0, 9.0)
        assertEquals(9.0, EqMath.respostaDb(g, 0, 10.0, fs), 0.2)
        assertEquals(4.5, EqMath.respostaDb(g, 0, 100.0, fs), 0.2)   // half the gain at the corner
        assertEquals(0.0, EqMath.respostaDb(g, 0, 5000.0, fs), 0.2)
        val a = coef(EqMath.Tipo.PRAT_AGUDA, 10000.0, -6.0)
        assertEquals(-6.0, EqMath.respostaDb(a, 0, 23000.0, fs), 0.3)
        assertEquals(0.0, EqMath.respostaDb(a, 0, 200.0, fs), 0.1)
    }

    @Test fun biquadIsStableAtEveryBandAndRate() {
        for (rate in listOf(8000.0, 22050.0, 44100.0, 48000.0, 96000.0))
            for (i in 0 until EqMath.FILTROS)
                for (db in listOf(-12.0, 12.0)) {
                    val c = DoubleArray(5)
                    EqMath.coeficientes(EqMath.tipo(i), EqMath.freq(i), db, rate, c, 0)
                    // Poles inside the unit circle: |a2| < 1 and |a1| < 1 + a2.
                    assertTrue("a2 $i $rate", abs(c[4]) < 1.0)
                    assertTrue("a1 $i $rate", abs(c[3]) < 1.0 + c[4])
                    assertTrue(c.all { it.isFinite() })
                }
    }

    @Test fun presetsMatchTheC() {
        assertEquals(7, EqMath.PRESETS.size)
        for (p in EqMath.PRESETS) { assertEquals(12, p.size); assertTrue(p.all { it in -12..12 }) }
        assertArrayEquals(intArrayOf(7, 6, 5, 3, 1, 0, 0, 0, 0, 0, 7, 0), EqMath.PRESETS[1])
        assertArrayEquals(intArrayOf(5, 4, 2, -1, -2, -1, 2, 4, 5, 5, 4, 4), EqMath.PRESETS[3])
    }

    @Test fun softKneeNeverPassesFullScale() {
        assertEquals(0.5f, EqMath.suave(0.5f), 0f)
        var ant = 0f
        var x = 0f
        while (x < 20f) {
            val y = EqMath.suave(x)
            assertTrue(y <= 1f); assertTrue(y >= ant)
            assertEquals(-y, EqMath.suave(-x), 1e-6f)
            ant = y; x += 0.01f
        }
    }

    private fun seno(f: Double, n: Int, amp: Double, canais: Int): FloatArray {
        val b = FloatArray(n * canais)
        for (i in 0 until n) for (c in 0 until canais) b[i * canais + c] = (amp * sin(2 * PI * f * i / fs)).toFloat()
        return b
    }
    private fun rms(b: FloatArray, de: Int): Double {
        var s = 0.0
        for (i in de until b.size) s += b[i] * b[i].toDouble()
        return sqrt(s / (b.size - de))
    }
    private fun cfg(bandas: IntArray = IntArray(10), pre: Int = 0, lim: Int = 0, reforco: Int = 0, norm: Int = 0): IntArray {
        val v = IntArray(SomAjuste.N)
        v[SomAjuste.EQ] = 1; v[SomAjuste.PREAMP] = pre * 10
        for (i in 0 until 10) v[SomAjuste.BANDA0 + i] = bandas[i] * 10
        v[SomAjuste.LIMITADOR] = lim; v[SomAjuste.REFORCO] = reforco * 10; v[SomAjuste.NORMALIZAR] = norm
        return v
    }

    @Test fun chainAppliesTheBandGainSmoothly() {
        val c = SomCadeia(2, 48000)
        val b = IntArray(10); b[5] = 6
        c.alvos(cfg(b))
        val s = seno(1000.0, 48000, 0.1, 2)
        val entrada = rms(s, 24000)
        c.processar(s, 48000, 1f)
        assertEquals(6.0, c.dbDe(5), 0.0)
        assertEquals(6.0, 20 * log10(rms(s, 24000) / entrada), 0.1)
        // The first block moved at most one step: no jump.
        val c2 = SomCadeia(1, 48000); c2.alvos(cfg(b))
        c2.processar(FloatArray(128), 128, 1f)
        assertEquals(CHUNK_STEP, c2.dbDe(5), 1e-9)
    }

    @Test fun flatChainIsNotBusy() {
        val c = SomCadeia(2, 44100)
        c.alvos(cfg())
        assertFalse(c.ocupada())
        assertFalse(SomAjuste.ativo(IntArray(SomAjuste.N)))
        assertTrue(SomAjuste.ativo(cfg(pre = -2)))
    }

    @Test fun limiterKeepsBoostedPeaksUnderFullScale() {
        val c = SomCadeia(2, 48000)
        c.alvos(cfg(pre = 12, lim = 1))
        val s = seno(200.0, 48000, 0.9, 2)
        c.processar(s, 48000, 1f)
        assertTrue(s.all { abs(it) <= 1f })
    }

    private fun musica(id: Int): IntArray {
        val v = IntArray(SomAjuste.N); v[SomAjuste.NORMALIZAR] = 1; v[SomAjuste.MUSICA] = id
        return v
    }

    @Test fun aNewSongNeverGoesUpAndDown() {
        NivelMusicas.limpar()
        val c = SomCadeia(1, 48000)
        c.alvos(musica(7))
        var antes = 0.0
        // Quiet and loud parts, 5 s each: the gain may only come down.
        for (k in 0 until 60) {
            c.processar(seno(440.0, 48000, if ((k / 5) % 2 == 0) 0.03 else 0.5, 1), 48000, 1f)
            val g = c.normalizacaoDb()
            if (k > 0) assertTrue("second $k: $antes -> $g", g <= antes + 1e-9)
            antes = g
        }
        assertTrue("gain $antes", antes <= EqMath.NORM_INICIO_DB + 1e-9 && antes >= EqMath.NORM_MIN_DB - 1e-9)
    }

    @Test fun aKnownSongKeepsOneVolumeFromTheStart() {
        NivelMusicas.limpar()
        NivelMusicas.guardar(9, -20.0, 200)
        val c = SomCadeia(1, 48000)
        c.alvos(musica(9))
        val alvo = EqMath.normGanho(-20.0)
        for (k in 0 until 20) {
            c.processar(seno(440.0, 48000, if (k % 2 == 0) 0.02 else 0.6, 1), 48000, 1f)
            assertEquals("second $k", alvo, c.normalizacaoDb(), 1e-9)
        }
    }

    @Test fun songLevelsAreLearnedAndSurviveARestart() {
        NivelMusicas.limpar()
        val c = SomCadeia(1, 48000)
        c.alvos(musica(11))
        for (k in 0 until 50) c.processar(seno(440.0, 48000, 0.1, 1), 48000, 1f)   // -23 dBFS RMS
        assertEquals(-23.0, NivelMusicas.ler(11)!!, 0.2)
        val t = NivelMusicas.texto()
        NivelMusicas.limpar()
        assertTrue(NivelMusicas.ler(11) == null)
        NivelMusicas.carregar(t + "\nbroken line\n1 x 3")
        assertEquals(-23.0, NivelMusicas.ler(11)!!, 0.2)
        NivelMusicas.limpar()
    }

    @Test fun processorPassesThroughWhenFlatAndEqualizesWhenOn() {
        val p = GanhoAudioProcessor()
        p.configure(AudioProcessor.AudioFormat(48000, 2, C.ENCODING_PCM_16BIT))
        p.flush()
        SomAjuste.definir(IntArray(SomAjuste.N))
        val src = ByteBuffer.allocateDirect(8).order(ByteOrder.nativeOrder())
        src.putShort(1000); src.putShort(-1000); src.putShort(500); src.putShort(-500); src.flip()
        p.queueInput(src)
        val out = p.output.order(ByteOrder.nativeOrder())
        assertEquals(1000, out.short.toInt()); assertEquals(-1000, out.short.toInt())
        SomAjuste.definir(cfg(pre = -6))
        val n = 4800
        val src2 = ByteBuffer.allocateDirect(n * 4).order(ByteOrder.nativeOrder())
        for (i in 0 until n) { src2.putShort(10000); src2.putShort(10000) }
        src2.flip(); p.queueInput(src2)
        val out2 = p.output.order(ByteOrder.nativeOrder())
        var ultimo = 0
        while (out2.remaining() >= 2) ultimo = out2.short.toInt()
        assertEquals(10000 * 0.501, ultimo.toDouble(), 60.0)
        SomAjuste.definir(IntArray(SomAjuste.N))
    }

    companion object { const val CHUNK_STEP = SomCadeia.PASSO_DB }
}
