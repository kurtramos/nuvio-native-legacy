package space.nuvio.nativelegacy

import android.content.Context
import android.media.AudioAttributes
import android.media.AudioManager
import android.media.SoundPool

// Sounds when moving (src/somnav.c): one short WAV made by the app, played as an
// interface sound. It never takes the audio focus and never touches the TV's volume.
// "somNavCarregar" = "<volume, 0 = only load> <id> <file>"; "somNav" = "<volume>".
object SomNavegar {
    private var pool: SoundPool? = null
    private var som = 0
    private var pronto = false
    private var sistema = false
    private var aoCarregar = 0f

    @Synchronized
    fun carregar(ctx: Context, arg: String): String {
        val p = arg.split(' ', limit = 3)
        val vol = (p.getOrNull(0)?.toIntOrNull() ?: 0).coerceIn(0, 100)
        sistema = p.size < 3
        if (sistema) return if (vol > 0) tocar(ctx, "$vol") else "{\"ok\":true}"
        val s = pool ?: SoundPool.Builder().setMaxStreams(2).setAudioAttributes(
            AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_ASSISTANCE_SONIFICATION)
                .setContentType(AudioAttributes.CONTENT_TYPE_SONIFICATION).build()).build().also {
            it.setOnLoadCompleteListener { q, id, status -> chegou(q, id, status) }
            pool = it
        }
        if (som != 0) s.unload(som)
        pronto = false
        aoCarregar = vol / 100f
        som = s.load(p[2], 1)
        return "{\"ok\":true}"
    }

    @Synchronized
    private fun chegou(q: SoundPool, id: Int, status: Int) {
        if (status != 0 || id != som) return
        pronto = true
        if (aoCarregar > 0f) q.play(id, aoCarregar, aoCarregar, 1, 0, 1f)
    }

    @Synchronized
    fun tocar(ctx: Context, arg: String): String {
        val v = (arg.trim().toIntOrNull() ?: 50).coerceIn(0, 100) / 100f
        if (sistema) (ctx.getSystemService(Context.AUDIO_SERVICE) as? AudioManager)?.playSoundEffect(AudioManager.FX_FOCUS_NAVIGATION_DOWN, v)
        else if (pronto) pool?.play(som, v, v, 1, 0, 1f)
        return "{\"ok\":true}"
    }
}
