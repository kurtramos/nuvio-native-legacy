package space.nuvio.nativelegacy

import java.io.IOException
import java.util.concurrent.TimeUnit

/**
 * One downloaded piece that can be read while it is still arriving. A piece used to be handed
 * over only when complete: a 24-bit FLAC stalled for 20 s on slow Wi-Fi with 3.5 s of music
 * ready, although the bytes it needed were already here. One writer, one reader.
 */
internal class PedacoVivo(val tamanho: Int) {
    // Allocated when the download starts, not when the piece is queued.
    @Volatile var dados: ByteArray? = null
        private set
    @Volatile var prontos = 0
        private set
    private var erro: IOException? = null
    private val trava = Object()

    fun preparar(): ByteArray = dados ?: ByteArray(tamanho).also { dados = it }

    fun chegou(n: Int) = synchronized(trava) { prontos += n; trava.notifyAll() }

    fun falhar(e: IOException) = synchronized(trava) { if (erro == null) erro = e; trava.notifyAll() }

    /** Waits for more than [desde] bytes and returns how many are ready; `limiteMs` without a new byte is an error. */
    fun esperar(desde: Int, limiteMs: Long): Int {
        if (prontos > desde) return prontos
        val prazo = System.nanoTime() + TimeUnit.MILLISECONDS.toNanos(limiteMs)
        synchronized(trava) {
            while (prontos <= desde) {
                erro?.let { throw it }
                val falta = TimeUnit.NANOSECONDS.toMillis(prazo - System.nanoTime())
                if (falta <= 0) throw IOException("no data for ${limiteMs / 1000} s")
                trava.wait(falta)
            }
        }
        return prontos
    }

    companion object {
        fun completo(b: ByteArray) = PedacoVivo(b.size).also { it.dados = b; it.prontos = b.size }
    }
}
