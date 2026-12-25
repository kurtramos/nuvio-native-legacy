package space.nuvio.nativelegacy

import androidx.media3.common.C
import androidx.media3.common.audio.AudioProcessor
import androidx.media3.common.audio.BaseAudioProcessor
import androidx.media3.common.util.UnstableApi
import java.nio.ByteBuffer
import java.nio.ByteOrder

// F07 (1.8): the 100..200% volume as a Media3 AudioProcessor in the audio
// sink (NvPlayer: DefaultRenderersFactory.buildAudioSink). A processor and not
// LoudnessEnhancer: it works for every PCM output and with the FFmpeg decoder,
// needs no audio session effect support from the TV, and its math is testable
// (GanhoMath). DefaultAudioSink hands processors 16-bit or float PCM; anything
// else leaves it inactive. Passthrough/offload never reaches processors: the
// boost is then unavailable; the sink-input format (SaidaAudioSink -> nativeAudioEstado) tells C.
//
// The gain is a volatile read per buffer: changes apply live, no reconfigure.
//
// Legacy+ step 3: the same processor also runs the equalizer, the LegacyTube
// volume boost and LegacyMusic's volume normalization (SomCadeia, EqMath.kt),
// as the C side set them for the current playback (NvPlayer.som ->
// SomAjuste). Only PCM reaches here, so bitstream/passthrough audio is never
// touched. Everything flat: the old path (a copy, or the F07 gain).
@androidx.annotation.OptIn(UnstableApi::class)
class GanhoAudioProcessor : BaseAudioProcessor() {
    @Volatile var ganho = 1f
<<<<<<< 2a6f33c22
    private var cadeia: SomCadeia? = null
    private var amostras = FloatArray(0)
||||||| 20df29935
=======
    @Volatile var normalizar = false
    private var nivel = 1f
    override fun onFlush() { nivel = 1f }
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a

    override fun onConfigure(inputAudioFormat: AudioProcessor.AudioFormat): AudioProcessor.AudioFormat =
        if (inputAudioFormat.encoding == C.ENCODING_PCM_16BIT || inputAudioFormat.encoding == C.ENCODING_PCM_FLOAT)
            inputAudioFormat
        else AudioProcessor.AudioFormat.NOT_SET

    // flush() applies a pending configure: the chain follows the new format.
    override fun onFlush() {
        val f = inputAudioFormat
        if (f.channelCount <= 0 || f.sampleRate <= 0) { cadeia = null; return }
        val c = cadeia
        if (c == null || c.canais != f.channelCount || c.taxa != f.sampleRate) cadeia = SomCadeia(f.channelCount, f.sampleRate)
        else c.zerarEstados()
    }

    override fun onReset() { cadeia = null; amostras = FloatArray(0) }

    override fun queueInput(inputBuffer: ByteBuffer) {
        val n = inputBuffer.remaining()
        if (n == 0) return
        val out = replaceOutputBuffer(n)
        var g = ganho
        val src = inputBuffer.duplicate().order(ByteOrder.nativeOrder())
<<<<<<< 2a6f33c22
        val cfg = SomAjuste.atual
        val c = cadeia
        if (c != null) c.atualizarSePreciso(cfg, SomAjuste.geracao)
        if (c != null && (SomAjuste.ativo(cfg) || c.ocupada())) {
            processarCadeia(c, src, out, g)
        } else if (g <= 1f) {
||||||| 20df29935
        if (g <= 1f) {
=======
        if (normalizar) {
            val probe = src.duplicate().order(ByteOrder.nativeOrder())
            var squares = 0.0
            var count = 0
            val pcm16 = inputAudioFormat.encoding == C.ENCODING_PCM_16BIT
            while (probe.remaining() >= if (pcm16) 2 else 4) {
                val sample = if (pcm16) probe.short / 32768.0 else probe.float.toDouble()
                squares += sample * sample
                count++
            }
            if (count > 0) {
                val rms = kotlin.math.sqrt(squares / count)
                val target = if (rms < .001) 1f else (.15 / rms).toFloat().coerceIn(.25f, 4f)
                val seconds = count.toDouble() / (inputAudioFormat.sampleRate * inputAudioFormat.channelCount)
                val mix = (1 - kotlin.math.exp(-seconds / if (target < nivel) .03 else 1.0)).toFloat()
                nivel += (target - nivel) * mix
                g *= nivel
            }
        } else nivel = 1f
        if (g == 1f) {
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
            out.put(src)
        } else if (inputAudioFormat.encoding == C.ENCODING_PCM_16BIT) {
            while (src.remaining() >= 2) {
                val sample = src.short
                out.putShort(if (g < 1f) (sample * g).toInt().toShort() else GanhoMath.pcm16(sample, g))
            }
        } else {
            while (src.remaining() >= 4) {
                val sample = src.float
                out.putFloat(if (g < 1f) sample * g else GanhoMath.amostra(sample, g))
            }
        }
        inputBuffer.position(inputBuffer.limit())
        out.flip()
    }

    private fun processarCadeia(c: SomCadeia, src: ByteBuffer, out: ByteBuffer, g: Float) {
        val pcm16 = inputAudioFormat.encoding == C.ENCODING_PCM_16BIT
        val tam = if (pcm16) 2 else 4
        val total = src.remaining() / tam
        val quadros = total / c.canais
        val usar = quadros * c.canais
        if (amostras.size < usar) amostras = FloatArray(usar)
        val a = amostras
        if (pcm16) for (i in 0 until usar) a[i] = src.short / 32768f
        else for (i in 0 until usar) a[i] = src.float
        c.processar(a, quadros, maxOf(1f, g))
        if (pcm16) {
            for (i in 0 until usar) {
                val v = (a[i] * 32768f).let { if (it >= 32767f) 32767f else if (it <= -32768f) -32768f else it }
                out.putShort(Math.round(v).coerceIn(-32768, 32767).toShort())
            }
        } else for (i in 0 until usar) out.putFloat(a[i])
        // A partial frame (never expected) passes as it came.
        while (src.remaining() > 0) out.put(src.get())
    }
}
