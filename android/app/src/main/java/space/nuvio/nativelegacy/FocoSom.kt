package space.nuvio.nativelegacy

import android.content.Context
import android.media.AudioAttributes
import android.media.AudioFocusRequest
import android.media.AudioManager
import android.os.Build
import android.util.Log

/**
 * Takes the sound from the other apps when ours really starts (YouTube Music stops when a song
 * starts in LegacyMusic). What happens to the focus afterwards is ignored: on some TVs the volume
 * of a soundbar takes it for a moment, and that must not pause a film (#581).
 * With "Keep playing" the player itself holds the focus and obeys it, so this one stays out.
 * Main thread only.
 */
internal object FocoSom {
    private var pedido: Any? = null
    private var temos = false
    private val ouvinte = AudioManager.OnAudioFocusChangeListener { m ->
        if (m == AudioManager.AUDIOFOCUS_LOSS) temos = false   // the next start asks again
    }

    /** Silent previews and trailers leave the music of the other app alone. */
    @JvmStatic fun precisa(tocando: Boolean, volume: Float, playerCuida: Boolean, jaTemos: Boolean) =
        tocando && volume > 0f && !playerCuida && !jaTemos

    fun som(ctx: Context?, tocando: Boolean, volume: Float, playerCuida: Boolean) {
        if (ctx == null || !precisa(tocando, volume, playerCuida, temos)) return
        try {
            val am = ctx.getSystemService(Context.AUDIO_SERVICE) as? AudioManager ?: return
            val r = if (Build.VERSION.SDK_INT >= 26) {
                val p = (pedido as? AudioFocusRequest) ?: AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN)
                    .setAudioAttributes(AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA)
                        .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
                    .setWillPauseWhenDucked(true)   // no surprise volume dips
                    .setOnAudioFocusChangeListener(ouvinte).build().also { pedido = it }
                am.requestAudioFocus(p)
            } else {
                @Suppress("DEPRECATION")
                am.requestAudioFocus(ouvinte, AudioManager.STREAM_MUSIC, AudioManager.AUDIOFOCUS_GAIN)
            }
            temos = r == AudioManager.AUDIOFOCUS_REQUEST_GRANTED
            Log.i("nuvio", "[som] sound taken from the other apps: $temos")
        } catch (e: Exception) { Log.w("nuvio", "[som] focus: $e") }
    }

    fun soltar(ctx: Context?) {
        if (ctx == null || !temos) return
        temos = false
        try {
            val am = ctx.getSystemService(Context.AUDIO_SERVICE) as? AudioManager ?: return
            if (Build.VERSION.SDK_INT >= 26) (pedido as? AudioFocusRequest)?.let { am.abandonAudioFocusRequest(it) }
            else @Suppress("DEPRECATION") am.abandonAudioFocus(ouvinte)
        } catch (e: Exception) { Log.w("nuvio", "[som] focus: $e") }
    }
}
