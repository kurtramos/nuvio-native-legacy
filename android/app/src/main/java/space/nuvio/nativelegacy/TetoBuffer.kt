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
    fun alto(heap: Long): Long = if (heap >= HEAP_DE_TV) 80 * MB else heap / 5
    /** What somebody chose in Settings: never past half of a small heap or a third of a big one. */
    fun pedido(heap: Long): Long = if (heap >= HEAP_DE_TV) maxOf(96 * MB, heap / 3) else heap / 3
}
