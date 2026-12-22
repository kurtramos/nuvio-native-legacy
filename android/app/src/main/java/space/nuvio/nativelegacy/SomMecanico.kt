package space.nuvio.nativelegacy

import android.media.AudioAttributes
import android.media.SoundPool

// SONS MECANICOS do visual Hardware da LegacyMusic (src/lmstudio_hw.inc): o C
// sintetiza quatro WAV curtos (clique, fita partindo, fita parando, agulha) na
// pasta de dados e pede para carregar; tocar e um SoundPool de sonificacao, que
// nao pede o foco de audio: a musica nao para nem abaixa.
// LegacyTube.chamar("somMecCarregar", pasta) e ("somMec", "<id> <volume %>").
object SomMecanico {
    private var pool: SoundPool? = null
    private val ids = IntArray(4)
    private val prontos = BooleanArray(4)

    @Synchronized
    fun carregar(pasta: String): String {
        if (pool != null) return "{\"ok\":true}"
        val attrs = AudioAttributes.Builder()
            .setUsage(AudioAttributes.USAGE_ASSISTANCE_SONIFICATION)
            .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION)
            .build()
        val p = SoundPool.Builder().setMaxStreams(2).setAudioAttributes(attrs).build()
        p.setOnLoadCompleteListener { _, id, status ->
            if (status == 0) marcarPronto(id)
        }
        for (i in 0 until 4) ids[i] = p.load("$pasta/sommec$i.wav", 1)
        pool = p
        return "{\"ok\":true}"
    }

    @Synchronized
    private fun marcarPronto(id: Int) {
        for (i in ids.indices) if (ids[i] == id) prontos[i] = true
    }

    @Synchronized
    fun tocar(arg: String): String {
        val partes = arg.split(' ')
        val i = partes.getOrNull(0)?.toIntOrNull() ?: return "{\"ok\":false}"
        val vol = (partes.getOrNull(1)?.toIntOrNull() ?: 50).coerceIn(0, 100) / 100f
        val p = pool ?: return "{\"ok\":false}"
        if (i !in 0..3 || !prontos[i]) return "{\"ok\":false}"
        p.play(ids[i], vol, vol, 1, 0, 1f)
        return "{\"ok\":true}"
    }
}
