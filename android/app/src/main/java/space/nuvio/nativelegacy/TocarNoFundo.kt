package space.nuvio.nativelegacy

import android.app.ActivityManager
import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.app.Service
import android.content.BroadcastReceiver
import android.content.Context
import android.content.Intent
import android.content.IntentFilter
import android.content.pm.PackageManager
import android.content.pm.ServiceInfo
import android.graphics.Bitmap
import android.graphics.drawable.Icon
import android.media.AudioAttributes
import android.media.MediaMetadata
import android.media.session.MediaSession
import android.media.session.PlaybackState
import android.os.Build
import android.os.Bundle
import android.os.Handler
import android.os.IBinder
import android.os.Looper
import android.os.PowerManager
import android.os.SystemClock
import android.util.Log
import java.io.File
import java.util.concurrent.Executors

// SOM NO FUNDO (mini player "So audio", LegacyMusic "Continuar tocando";
// src/sairmodo.h). Enquanto o C pede o som com o app fora da tela, este servico
// fica em primeiro plano (tipo mediaPlayback) com uma notificacao de midia e
// uma MediaSession, e o Android 12+ nao congela o processo. Some quando o
// pedido desliga ou com Parar. Os textos vem traduzidos do C.
//
// The session carries the cover, the song, the artist, the length and the place: the
// notification, the lock screen, a car or a TV home screen draw from it. Previous, Next and the
// time bar go to the queue of the app (NvPlayer.nativeFundo); Pause and Play act here at once and
// tell the queue. The address of a cover may be the person's own link: it is never logged and
// never leaves this class, Android only gets the picture.
class TocarNoFundo : Service() {
    companion object {
        private const val TAG = "TocarNoFundo"
        private const val CANAL = "som_no_fundo"
        private const val ID = 4715
        private const val CAPA_PX = 512
        private const val ACAO_PAUSAR = "space.nuvio.nativelegacy.fundo.PAUSAR"
        private const val ACAO_TOCAR = "space.nuvio.nativelegacy.fundo.TOCAR"
        private const val ACAO_PARAR = "space.nuvio.nativelegacy.fundo.PARAR"
        private const val ACAO_ANTERIOR = "space.nuvio.nativelegacy.fundo.ANTERIOR"
        private const val ACAO_PROXIMA = "space.nuvio.nativelegacy.fundo.PROXIMA"
        // src/android.h, FUNDO_*
        private const val C_PAUSAR = 1
        private const val C_TOCAR = 2
        private const val C_ANTERIOR = 3
        private const val C_PROXIMA = 4
        private const val C_BUSCAR = 5
        private const val C_PARAR = 6

        private val principal = Handler(Looper.getMainLooper())
        private val capas = Executors.newSingleThreadExecutor()
        // Everything below is written and read on the main thread.
        private var titulo = ""
        private var artista = ""
        private var txtPausar = ""
        private var txtTocar = ""
        private var txtParar = ""
        private var txtAnterior = ""
        private var txtProxima = ""
        private var durMs = 0L
        private var posMs = 0L
        private var posEm = 0L
        private var tocando = true
        private var trocar = false
        private var capaDe = ""
        private var capa: Bitmap? = null
        private var ligado = false
        private var servico: TocarNoFundo? = null
        // For the pause a TV sends by itself (PausaDoSistema).
        private var naFrente = false
        private var sonhando = false
        private var trocouEm = 0L

        /** The player stopped by itself (another app took the sound). Main thread. */
        fun perdeuSom() { if (ligado) servico?.let { if (tocando) it.acao(ACAO_PAUSAR) } }

        /** The app came to the front, or left it. */
        fun frente(f: Boolean) { naFrente = f; trocouEm = SystemClock.elapsedRealtime() }

        fun textos(t: String, p: String, to: String, pa: String) {
            principal.post {
                titulo = t; txtPausar = p; txtTocar = to; txtParar = pa
                servico?.mostrar()
            }
        }

        fun info(art: String, urlCapa: String, ant: String, prox: String,
                 dur: Int, pos: Int, toca: Boolean, troca: Boolean) {
            principal.post {
                artista = art; txtAnterior = ant; txtProxima = prox
                durMs = dur.coerceAtLeast(0).toLong(); marcar(pos.toLong(), toca)
                trocar = troca
                if (urlCapa != capaDe) {
                    capaDe = urlCapa; capa = null
                    if (urlCapa.isNotEmpty()) capas.execute {
                        val b = try { quadrada(urlCapa) } catch (_: Throwable) { null }   // a weak box may lack memory
                        principal.post { if (capaDe == urlCapa && b != null) { capa = b; servico?.mostrar() } }
                    }
                }
                servico?.mostrar()
            }
        }

        private fun marcar(pos: Long, toca: Boolean) {
            posMs = pos.coerceAtLeast(0L); posEm = SystemClock.elapsedRealtime(); tocando = toca
        }
        private fun agora(): Long {
            val p = if (tocando) posMs + SystemClock.elapsedRealtime() - posEm else posMs
            return if (durMs > 0) p.coerceIn(0L, durMs) else p
        }

        /** The middle square of the cover, small enough for a notification. */
        private fun quadrada(de: String): Bitmap? {
            val bytes = if (de.startsWith("http")) TvHomeArt.download(de, 6_000_000) else {
                val f = File(de.removePrefix("file://"))
                if (f.isFile && f.length() <= 12_000_000) f.readBytes() else null
            }
            val b = TvHomeArt.picture(bytes, 1024) ?: return null
            val l = minOf(b.width, b.height)
            val q = Bitmap.createBitmap(b, (b.width - l) / 2, (b.height - l) / 2, l, l)
            return if (l > CAPA_PX) Bitmap.createScaledBitmap(q, CAPA_PX, CAPA_PX, true) else q
        }

        // Fio da interface.
        fun definir(ctx: Context, manter: Boolean) {
            if (manter == ligado) return
            ligado = manter
            val i = Intent(ctx, TocarNoFundo::class.java)
            try {
                if (manter) {
                    if (Build.VERSION.SDK_INT >= 26) ctx.startForegroundService(i) else ctx.startService(i)
                } else ctx.stopService(i)
            } catch (e: Exception) {
                Log.w(TAG, "definir($manter): $e")
                ligado = false
            }
        }
    }

    private var sessao: MediaSession? = null
    private var teclaEm = -10_000L
    private var julgando = 0
    private val tv by lazy { packageManager.hasSystemFeature(PackageManager.FEATURE_LEANBACK) }

    private val avisos = object : BroadcastReceiver() {
        override fun onReceive(c: Context?, i: Intent?) {
            when (i?.action) {
                Intent.ACTION_DREAMING_STARTED -> { sonhando = true; trocouEm = SystemClock.elapsedRealtime() }
                Intent.ACTION_DREAMING_STOPPED -> { sonhando = false; trocouEm = SystemClock.elapsedRealtime() }
                // A TV that was switched off does not play on in the dark.
                Intent.ACTION_SCREEN_OFF -> if (tv && tocando) { Log.i(TAG, "the TV went to sleep: pause"); acao(ACAO_PAUSAR) }
            }
        }
    }

    override fun onBind(intent: Intent?): IBinder? = null

    override fun onCreate() {
        super.onCreate()
        servico = this
        try {
            val s = MediaSession(this, "NuvioSomNoFundo")
            s.setCallback(object : MediaSession.Callback() {
                override fun onPlay() { quem("play"); acao(ACAO_TOCAR) }
                override fun onPause() {
                    val de = quem("pause")
                    // Not a key of the remote and not another program: the TV itself.
                    if (tv && de == "android" && SystemClock.elapsedRealtime() - teclaEm > 1000L) julgar()
                    else acao(ACAO_PAUSAR)
                }
                override fun onMediaButtonEvent(i: Intent): Boolean {
                    teclaEm = SystemClock.elapsedRealtime()
                    return super.onMediaButtonEvent(i)
                }
                override fun onStop() { quem("stop"); acao(ACAO_PARAR) }
                override fun onSkipToNext() { acao(ACAO_PROXIMA) }
                override fun onSkipToPrevious() { acao(ACAO_ANTERIOR) }
                override fun onSeekTo(pos: Long) {
                    marcar(pos, tocando)
                    paraFila(C_BUSCAR, pos.coerceIn(0L, Int.MAX_VALUE.toLong()).toInt())
                    mostrar()
                }
                override fun onCustomAction(action: String, extras: Bundle?) { acao(action) }
            })
            // Say it is music, for whoever treats songs and videos differently.
            s.setPlaybackToLocal(AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA)
                .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build())
            abrirApp()?.let { s.setSessionActivity(it) }
            s.isActive = true
            sessao = s
        } catch (e: Exception) { Log.w(TAG, "sessao: $e") }
        try {
            val f = IntentFilter(Intent.ACTION_SCREEN_OFF).apply {
                addAction(Intent.ACTION_DREAMING_STARTED); addAction(Intent.ACTION_DREAMING_STOPPED)
            }
            sonhando = false
            if (Build.VERSION.SDK_INT >= 33) registerReceiver(avisos, f, Context.RECEIVER_NOT_EXPORTED)
            else registerReceiver(avisos, f)
        } catch (e: Exception) { Log.w(TAG, "avisos: $e") }
    }

    // Which program sent the command ("android" is the TV itself).
    private fun quem(o: String): String? {
        val de = try { if (Build.VERSION.SDK_INT >= 28) sessao?.currentControllerInfo?.packageName else null } catch (_: Exception) { null }
        Log.i(TAG, "session: $o from ${de ?: "?"}")
        return de
    }

    // The TV itself asked for a pause: the song goes on until it is clear why (PausaDoSistema).
    private fun julgar() {
        val eu = ++julgando
        fun ver(ultima: Boolean) {
            if (eu != julgando || servico !== this || !tocando) return
            val ligada = (getSystemService(Context.POWER_SERVICE) as? PowerManager)?.isInteractive != false
            val casa = casaNaFrente()
            val r = PausaDoSistema.decidir(ligada, naFrente, sonhando, casa, SystemClock.elapsedRealtime() - trocouEm, ultima)
            if (r == PausaDoSistema.VER_DE_NOVO) { principal.postDelayed({ ver(true) }, 1000L); return }
            Log.i(TAG, "session: pause of the TV ${if (r == PausaDoSistema.SEGUIR) "not obeyed, keep playing" else "obeyed"}" +
                " (front=$naFrente home=$casa saver=$sonhando on=$ligada)")
            if (r == PausaDoSistema.OBEDECER) acao(ACAO_PAUSAR)
        }
        principal.postDelayed({ ver(false) }, 600L)
    }

    // Android shows an app only its own tasks and the home screen: the newest one, not ours, is Home.
    @Suppress("DEPRECATION")
    private fun casaNaFrente(): Boolean = try {
        val topo = (getSystemService(Context.ACTIVITY_SERVICE) as? ActivityManager)?.getRunningTasks(1)?.firstOrNull()?.topActivity
        topo != null && topo.packageName != packageName
    } catch (_: Exception) { false }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        val a = intent?.action
        if (a != null) acao(a) else {
            mostrar(true)   // Android demands an answer to every start, even one already cancelled
            if (!ligado) stopSelf()
        }
        return START_NOT_STICKY
    }

    private fun paraFila(a: Int, ms: Int = 0) {
        try { NvPlayer.nativeFundo(a, ms) } catch (e: UnsatisfiedLinkError) { Log.w(TAG, "fila: $e") }
    }

    private fun acao(a: String) {
        when (a) {
            ACAO_PAUSAR -> { marcar(agora(), false); NvPlayer.pausar(1); paraFila(C_PAUSAR) }
            ACAO_TOCAR -> { marcar(agora(), true); NvPlayer.pausar(0); paraFila(C_TOCAR) }
            ACAO_ANTERIOR -> if (trocar) paraFila(C_ANTERIOR)
            ACAO_PROXIMA -> if (trocar) paraFila(C_PROXIMA)
            ACAO_PARAR -> {
                // Parar de verdade: o som para e o app volta a pausar ao sair.
                marcar(agora(), false)
                NvPlayer.pausar(1)
                NvPlayer.definirManterNoFundo(false)
                paraFila(C_PARAR)
                ligado = false
                if (Build.VERSION.SDK_INT >= 24) stopForeground(STOP_FOREGROUND_REMOVE)
                stopSelf()
                return
            }
        }
        mostrar()
    }

    private fun pendente(a: String): PendingIntent {
        val i = Intent(this, TocarNoFundo::class.java).setAction(a)
        return PendingIntent.getService(this, a.hashCode(), i,
            PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT)
    }

    /** A tap on the notification: back to the app, as it was. */
    private fun abrirApp(): PendingIntent? = try {
        (packageManager.getLaunchIntentForPackage(packageName) ?: packageManager.getLeanbackLaunchIntentForPackage(packageName))
            ?.let { PendingIntent.getActivity(this, 1, it, PendingIntent.FLAG_IMMUTABLE or PendingIntent.FLAG_UPDATE_CURRENT) }
    } catch (e: Exception) { null }

    private fun botao(icone: Int, texto: String, a: String): Notification.Action =
        Notification.Action.Builder(Icon.createWithResource(this, icone), texto, pendente(a)).build()

    private fun sessaoAtualizar(nome: String) {
        val s = sessao ?: return
        try {
            val m = MediaMetadata.Builder()
                .putString(MediaMetadata.METADATA_KEY_TITLE, titulo.ifEmpty { nome })
                .putString(MediaMetadata.METADATA_KEY_ARTIST, artista.ifEmpty { nome })
            if (durMs > 0) m.putLong(MediaMetadata.METADATA_KEY_DURATION, durMs)
            capa?.let { m.putBitmap(MediaMetadata.METADATA_KEY_ALBUM_ART, it) }
            s.setMetadata(m.build())
            var pode = PlaybackState.ACTION_PLAY or PlaybackState.ACTION_PAUSE or
                PlaybackState.ACTION_PLAY_PAUSE or PlaybackState.ACTION_STOP
            if (trocar) pode = pode or PlaybackState.ACTION_SKIP_TO_NEXT or PlaybackState.ACTION_SKIP_TO_PREVIOUS
            if (durMs > 0) pode = pode or PlaybackState.ACTION_SEEK_TO
            // Android 13+ draws the buttons from here, not from the notification: Stop is an extra one.
            s.setPlaybackState(PlaybackState.Builder().setActions(pode)
                .addCustomAction(PlaybackState.CustomAction.Builder(ACAO_PARAR, txtParar.ifEmpty { nome },
                    android.R.drawable.ic_menu_close_clear_cancel).build())
                .setState(if (tocando) PlaybackState.STATE_PLAYING else PlaybackState.STATE_PAUSED,
                    agora(), if (tocando) 1f else 0f)
                .build())
        } catch (e: Exception) { Log.w(TAG, "estado: $e") }
    }

    private fun mostrar(sempre: Boolean = false) {
        if (!ligado && !sempre) return   // Stop was pressed: nothing brings the notification back by itself
        val nome = try { applicationInfo.loadLabel(packageManager).toString() } catch (_: Exception) { "Nuvio" }
        val nm = getSystemService(NOTIFICATION_SERVICE) as NotificationManager
        if (Build.VERSION.SDK_INT >= 26 && nm.getNotificationChannel(CANAL) == null)
            nm.createNotificationChannel(NotificationChannel(CANAL, nome, NotificationManager.IMPORTANCE_LOW))
        sessaoAtualizar(nome)
        val b = if (Build.VERSION.SDK_INT >= 26) Notification.Builder(this, CANAL)
                else @Suppress("DEPRECATION") Notification.Builder(this)
        if (trocar) b.addAction(botao(android.R.drawable.ic_media_previous, txtAnterior, ACAO_ANTERIOR))
        b.addAction(if (tocando) botao(android.R.drawable.ic_media_pause, txtPausar, ACAO_PAUSAR)
                    else botao(android.R.drawable.ic_media_play, txtTocar, ACAO_TOCAR))
        if (trocar) b.addAction(botao(android.R.drawable.ic_media_next, txtProxima, ACAO_PROXIMA))
        b.addAction(botao(android.R.drawable.ic_menu_close_clear_cancel, txtParar, ACAO_PARAR))
        val estilo = Notification.MediaStyle()
        if (trocar) estilo.setShowActionsInCompactView(0, 1, 2) else estilo.setShowActionsInCompactView(0, 1)
        sessao?.let { estilo.setMediaSession(it.sessionToken) }
        b.setSmallIcon(android.R.drawable.ic_media_play)
            .setContentTitle(titulo.ifEmpty { nome })
            .setContentText(artista.ifEmpty { nome })
            .setOngoing(tocando)
            .setShowWhen(false)
            .setOnlyAlertOnce(true)
            .setVisibility(Notification.VISIBILITY_PUBLIC)
            .setStyle(estilo)
        capa?.let { b.setLargeIcon(it) }
        abrirApp()?.let { b.setContentIntent(it) }
        val n = b.build()
        try {
            if (Build.VERSION.SDK_INT >= 29) startForeground(ID, n, ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK)
            else startForeground(ID, n)
        } catch (e: Exception) { Log.w(TAG, "startForeground: $e") }
    }

    override fun onDestroy() {
        if (servico === this) servico = null
        try { unregisterReceiver(avisos) } catch (_: Exception) {}
        try { sessao?.release() } catch (_: Exception) {}
        sessao = null
        super.onDestroy()
    }
}
