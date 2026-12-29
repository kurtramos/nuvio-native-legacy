package space.nuvio.nativelegacy

/**
 * Some TVs (TCL) pause every song by themselves whenever the app in front changes: Home, the screen
 * saver, back to the app. With "Keep playing" the person asked for the opposite, so a pause of the
 * system that only comes with one of those changes is not obeyed. Everything else still pauses: the
 * remote, the notification, another app or an HDMI input on top, the TV going to sleep.
 */
internal object PausaDoSistema {
    const val OBEDECER = 0
    const val SEGUIR = 1
    const val VER_DE_NOVO = -1
    /** A change of app older than this has nothing to do with the pause. */
    const val JANELA_MS = 3000L

    /**
     * Asked a moment after the pause, when the change has settled, and once more ([ultima]) if it has not.
     * [casaNaFrente]: the home screen is on top. Android never tells which other app is, so an app or
     * input opened straight from ours leaves it false.
     */
    @JvmStatic fun decidir(telaLigada: Boolean, naFrente: Boolean, sonhando: Boolean, casaNaFrente: Boolean,
                           desdeTrocaMs: Long, ultima: Boolean): Int = when {
        !telaLigada -> OBEDECER
        desdeTrocaMs in 0..JANELA_MS && (naFrente || sonhando || casaNaFrente) -> SEGUIR
        else -> if (ultima) OBEDECER else VER_DE_NOVO
    }
}
