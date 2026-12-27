package space.nuvio.nativelegacy

import androidx.media3.common.C
import androidx.media3.common.Format
import androidx.media3.common.util.UnstableApi
import java.nio.ByteBuffer

// THE SOUND FOR WHAT MOVES WITH THE MUSIC (src/lmnivel.h): hands each decoded buffer to C once,
// with its time, and says where the listener is, both in the clock of the audio output. C does
// nothing with them while nobody is looking. Only the playback thread comes here.
@androidx.annotation.OptIn(UnstableApi::class)
internal class SomMedido {
    private var hz = 0
    private var canais = 0
    private var tipo = -1
    private var visto: ByteBuffer? = null   // the output refuses a buffer and gets it again: measured once

    fun formato(f: Format, pcm: Boolean) {
        hz = f.sampleRate; canais = f.channelCount
        tipo = when {
            !pcm -> -1
            f.pcmEncoding == C.ENCODING_PCM_16BIT -> 0
            f.pcmEncoding == C.ENCODING_PCM_FLOAT -> 1
            else -> -1
        }
        visto = null
    }

    fun som(b: ByteBuffer, us: Long) {
        if (tipo < 0 || falta || b === visto || !b.isDirect) return
        visto = b
        try { NvPlayer.nativeSom(b, b.position(), b.remaining(), us, hz, canais, tipo) } catch (_: UnsatisfiedLinkError) { falta = true }
    }

    fun entregue() { visto = null }

    fun relogio(us: Long) {
        if (tipo < 0 || falta) return
        try { NvPlayer.nativeSomRelogio(us) } catch (_: UnsatisfiedLinkError) { falta = true }
    }

    fun limpar(meu: Boolean) {
        visto = null
        if (falta || !meu) return
        try { NvPlayer.nativeSomLimpar() } catch (_: UnsatisfiedLinkError) { falta = true }
    }

    private companion object { @Volatile var falta = false }
}
