package space.nuvio.nativelegacy

/**
 * How many bytes the video buffer may take from the Java heap on a device with little memory.
 *
 * The small copy for 32-bit TVs has no largeHeap (tools/android/semheap.py): the TCL's heap goes from 512 to 192 MB.
 * The buffer must stay the same there, or a heavy film would stop to load again.
 */
internal object TetoBuffer {
    private const val MB = 1L shl 20
    private const val HEAP_DE_TV = 192 * MB

    fun base(heap: Long): Long = if (heap >= HEAP_DE_TV) 48 * MB else (heap / 8).coerceIn(24 * MB, 48 * MB)
    // A box with 1 GB of memory (Globe SEI-120G): with 71 MB of film Android was closing other apps and the picture
    // stuttered (29/12/2026). Its heap is allowed to be big (largeHeap), the memory behind it is not there.
    private const val CAIXA_PEQUENA = 1280 * MB
    private fun pequena(total: Long) = total in 1L..CAIXA_PEQUENA

    fun alto(heap: Long, total: Long = 0L): Long {
        val v = if (heap >= HEAP_DE_TV) 80 * MB else heap / 5
        return if (pequena(total)) minOf(v, 48 * MB) else v
    }
    /** What somebody chose in Settings: never past half of a small heap or a third of a big one. */
    fun pedido(heap: Long, total: Long = 0L): Long {
        val v = if (heap >= HEAP_DE_TV) maxOf(96 * MB, heap / 3) else heap / 3
        return if (pequena(total)) minOf(v, 80 * MB) else v
    }
}
