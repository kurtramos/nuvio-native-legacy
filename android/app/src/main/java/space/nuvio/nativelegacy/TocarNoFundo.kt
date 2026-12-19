package space.nuvio.nativelegacy

import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.app.Service
import android.content.Context
import android.content.Intent
import android.content.pm.ServiceInfo
import android.graphics.drawable.Icon
import android.media.session.MediaSession
import android.media.session.PlaybackState
import android.os.Build
import android.os.IBinder
import android.util.Log

// SOM NO FUNDO (mini player "So audio", LegacyMusic "Continuar tocando";
// src/sairmodo.h). Enquanto o C pede o som com o app fora da tela, este servico
// fica em primeiro plano (tipo mediaPlayback) com uma notificacao de midia e
// uma MediaSession: Pausar/Tocar e Parar na notificacao e nos botoes de midia,
// e o Android 12+ nao congela o processo. Some quando o pedido desliga ou com
// Parar. Os textos vem traduzidos do C (tocarNoFundoTextos).
class TocarNoFundo : Service() {
    companion object {
        private const val TAG = "TocarNoFundo"
        private const val CANAL = "som_no_fundo"
        private const val ID = 4715
        private const val ACAO_PAUSAR = "space.nuvio.nativelegacy.fundo.PAUSAR"
        private const val ACAO_TOCAR = "space.nuvio.nativelegacy.fundo.TOCAR"
        private const val ACAO_PARAR = "space.nuvio.nativelegacy.fundo.PARAR"
        @Volatile private var titulo = ""
        @Volatile private var txtPausar = ""
        @Volatile private var txtTocar = ""
        @Volatile private var txtParar = ""
        @Volatile private var ligado = false

        fun textos(t: String, p: String, to: String, pa: String) {
            titulo = t; txtPausar = p; txtTocar = to; txtParar = pa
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
    private var pausado = false

    override fun onBind(intent: Intent?): IBinder? = null

    override fun onCreate() {
        super.onCreate()
        try {
            val s = MediaSession(this, "NuvioSomNoFundo")
            s.setCallback(object : MediaSession.Callback() {
                override fun onPlay() { acao(ACAO_TOCAR) }
                override fun onPause() { acao(ACAO_PAUSAR) }
                override fun onStop() { acao(ACAO_PARAR) }
            })
            s.isActive = true
            sessao = s
        } catch (e: Exception) { Log.w(TAG, "sessao: $e") }
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        val a = intent?.action
        if (a != null) acao(a) else mostrar()
        return START_NOT_STICKY
    }

    private fun acao(a: String) {
        when (a) {
            ACAO_PAUSAR -> { pausado = true; NvPlayer.pausar(1) }
            ACAO_TOCAR -> { pausado = false; NvPlayer.pausar(0) }
            ACAO_PARAR -> {
                // Parar de verdade: o som para e o app volta a pausar ao sair.
                NvPlayer.pausar(1)
                NvPlayer.definirManterNoFundo(false)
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

    private fun mostrar() {
        val nome = try { applicationInfo.loadLabel(packageManager).toString() } catch (_: Exception) { "Nuvio" }
        val nm = getSystemService(NOTIFICATION_SERVICE) as NotificationManager
        if (Build.VERSION.SDK_INT >= 26 && nm.getNotificationChannel(CANAL) == null)
            nm.createNotificationChannel(NotificationChannel(CANAL, nome, NotificationManager.IMPORTANCE_LOW))
        val b = if (Build.VERSION.SDK_INT >= 26) Notification.Builder(this, CANAL)
                else @Suppress("DEPRECATION") Notification.Builder(this)
        val alterna = if (pausado)
            Notification.Action.Builder(Icon.createWithResource(this, android.R.drawable.ic_media_play),
                txtTocar, pendente(ACAO_TOCAR)).build()
        else
            Notification.Action.Builder(Icon.createWithResource(this, android.R.drawable.ic_media_pause),
                txtPausar, pendente(ACAO_PAUSAR)).build()
        val parar = Notification.Action.Builder(
            Icon.createWithResource(this, android.R.drawable.ic_menu_close_clear_cancel),
            txtParar, pendente(ACAO_PARAR)).build()
        val estilo = Notification.MediaStyle().setShowActionsInCompactView(0, 1)
        sessao?.let { estilo.setMediaSession(it.sessionToken) }
        b.setSmallIcon(android.R.drawable.ic_media_play)
            .setContentTitle(if (titulo.isNotEmpty()) titulo else nome)
            .setContentText(nome)
            .setOngoing(!pausado)
            .setVisibility(Notification.VISIBILITY_PUBLIC)
            .addAction(alterna)
            .addAction(parar)
            .setStyle(estilo)
        try {
            sessao?.setPlaybackState(PlaybackState.Builder()
                .setActions(PlaybackState.ACTION_PLAY or PlaybackState.ACTION_PAUSE or
                    PlaybackState.ACTION_PLAY_PAUSE or PlaybackState.ACTION_STOP)
                .setState(if (pausado) PlaybackState.STATE_PAUSED else PlaybackState.STATE_PLAYING,
                    PlaybackState.PLAYBACK_POSITION_UNKNOWN, 1f)
                .build())
        } catch (e: Exception) { Log.w(TAG, "estado: $e") }
        val n = b.build()
        try {
            if (Build.VERSION.SDK_INT >= 29) startForeground(ID, n, ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK)
            else startForeground(ID, n)
        } catch (e: Exception) { Log.w(TAG, "startForeground: $e") }
    }

    override fun onDestroy() {
        try { sessao?.release() } catch (_: Exception) {}
        sessao = null
        super.onDestroy()
    }
}
