package space.nuvio.nativelegacy

import android.content.ContentUris
import android.content.Context
import android.media.MediaExtractor
import android.media.MediaFormat
import android.os.Build
import android.provider.MediaStore
import android.util.Log
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.util.Locale

// Scanner de biblioteca Hi-Res local (LegacyMusic Studio, step 6):
// Le MediaStore.Audio.Media (armazenamento interno, SD e pen drives USB montados)
// e devolve JSON compacto com faixa, album, artista, formato, taxa e origem ("usb"/"device").
object LmBiblioteca {
    private const val TAG = "NuvioStudioLib"
    private const val MAX_FAIXAS = 400

    fun escanear(ctx: Context): String {
        val itens = JSONArray()
        var nUsb = 0
        var nDisp = 0
        try {
            val uri = MediaStore.Audio.Media.EXTERNAL_CONTENT_URI
            val cols = ArrayList<String>().apply {
                add(MediaStore.Audio.Media._ID)
                add(MediaStore.Audio.Media.TITLE)
                add(MediaStore.Audio.Media.ARTIST)
                add(MediaStore.Audio.Media.ALBUM)
                add(MediaStore.Audio.Media.DURATION)
                add(MediaStore.Audio.Media.MIME_TYPE)
                add(MediaStore.Audio.Media.DISPLAY_NAME)
                if (Build.VERSION.SDK_INT >= 29) {
                    add(MediaStore.Audio.Media.RELATIVE_PATH)
                    add(MediaStore.Audio.Media.VOLUME_NAME)
                } else {
                    @Suppress("DEPRECATION")
                    add(MediaStore.Audio.Media.DATA)
                }
            }
            val sel = "${MediaStore.Audio.Media.IS_MUSIC} != 0 OR ${MediaStore.Audio.Media.MIME_TYPE} LIKE 'audio/%'"
            val ord = "${MediaStore.Audio.Media.DATE_ADDED} DESC"
            ctx.contentResolver.query(uri, cols.toTypedArray(), sel, null, ord)?.use { c ->
                val iId = c.getColumnIndex(MediaStore.Audio.Media._ID)
                val iTit = c.getColumnIndex(MediaStore.Audio.Media.TITLE)
                val iArt = c.getColumnIndex(MediaStore.Audio.Media.ARTIST)
                val iAlb = c.getColumnIndex(MediaStore.Audio.Media.ALBUM)
                val iDur = c.getColumnIndex(MediaStore.Audio.Media.DURATION)
                val iMime = c.getColumnIndex(MediaStore.Audio.Media.MIME_TYPE)
                val iNome = c.getColumnIndex(MediaStore.Audio.Media.DISPLAY_NAME)
                val iPath = if (Build.VERSION.SDK_INT >= 29) c.getColumnIndex(MediaStore.Audio.Media.RELATIVE_PATH)
                            else @Suppress("DEPRECATION") c.getColumnIndex(MediaStore.Audio.Media.DATA)
                val iVol = if (Build.VERSION.SDK_INT >= 29) c.getColumnIndex(MediaStore.Audio.Media.VOLUME_NAME) else -1

                while (c.moveToNext() && itens.length() < MAX_FAIXAS) {
                    val id = if (iId >= 0) c.getLong(iId) else continue
                    val nome = if (iNome >= 0) (c.getString(iNome) ?: "") else ""
                    val mime = if (iMime >= 0) (c.getString(iMime) ?: "") else ""
                    val path = if (iPath >= 0) (c.getString(iPath) ?: "") else ""
                    val vol = if (iVol >= 0) (c.getString(iVol) ?: "") else ""
                    val durMs = if (iDur >= 0) c.getLong(iDur) else 0L
                    if (durMs < 5000L && !nome.lowercase(Locale.ROOT).endsWith(".flac")) continue

                    val ext = nome.substringAfterLast('.', "").lowercase(Locale.ROOT)
                    val codec = when {
                        ext == "flac" || mime.contains("flac") -> "FLAC"
                        ext == "alac" || ext == "m4a" && mime.contains("alac") -> "ALAC"
                        ext == "wav" || mime.contains("wav") -> "WAV"
                        ext == "opus" || mime.contains("opus") -> "OPUS"
                        ext == "mp3" || mime.contains("mpeg") -> "MP3"
                        ext == "m4a" || ext == "aac" || mime.contains("mp4") -> "AAC"
                        ext == "ogg" -> "OGG"
                        else -> ext.uppercase(Locale.ROOT).ifEmpty { "AUDIO" }
                    }
                    val ehUsb = (vol.isNotEmpty() && !vol.equals("external_primary", true)) ||
                        path.contains("/usb", true) || path.contains("/mnt/media_rw", true) ||
                        (path.startsWith("/storage/") && !path.startsWith("/storage/emulated/"))
                    if (ehUsb) nUsb++ else nDisp++

                    val contentUri = ContentUris.withAppendedId(uri, id).toString()
                    val tit = (if (iTit >= 0) c.getString(iTit) else null)?.takeIf { it.isNotBlank() }
                        ?: nome.substringBeforeLast('.')
                    val art = (if (iArt >= 0) c.getString(iArt) else null)
                        ?.takeIf { it.isNotBlank() && !it.equals("<unknown>", true) } ?: ""
                    val alb = (if (iAlb >= 0) c.getString(iAlb) else null)
                        ?.takeIf { it.isNotBlank() && !it.equals("<unknown>", true) } ?: ""

                    var hz = 0
                    var bits = 0
                    var kbps = 0
                    if (codec == "FLAC" || codec == "WAV" || codec == "ALAC") {
                        // Amostra rapida do cabecalho sem travar a caixa de 1 GB (so nos primeiros 40 Hi-Res)
                        if (itens.length() < 40) {
                            val ex = MediaExtractor()
                            try {
                                ex.setDataSource(ctx, ContentUris.withAppendedId(uri, id), null)
                                if (ex.trackCount > 0) {
                                    val f = ex.getTrackFormat(0)
                                    if (f.containsKey(MediaFormat.KEY_SAMPLE_RATE)) hz = f.getInteger(MediaFormat.KEY_SAMPLE_RATE)
                                    if (Build.VERSION.SDK_INT >= 24 && f.containsKey(MediaFormat.KEY_PCM_ENCODING)) {
                                        bits = when (f.getInteger(MediaFormat.KEY_PCM_ENCODING)) {
                                            android.media.AudioFormat.ENCODING_PCM_16BIT -> 16
                                            android.media.AudioFormat.ENCODING_PCM_FLOAT -> 32
                                            else -> 24
                                        }
                                    }
                                    if (f.containsKey(MediaFormat.KEY_BIT_RATE)) kbps = f.getInteger(MediaFormat.KEY_BIT_RATE) / 1000
                                }
                            } catch (_: Throwable) {
                            } finally {
                                try { ex.release() } catch (_: Throwable) {}
                            }
                        }
                        if (bits == 0) bits = 16
                        if (hz == 0) hz = 44100
                    }

                    itens.put(JSONObject()
                        .put("id", "loc:$id")
                        .put("url", contentUri)
                        .put("titulo", tit.take(140))
                        .put("artista", art.take(120))
                        .put("album", alb.take(120))
                        .put("duracao", durMs / 1000L)
                        .put("codec", codec)
                        .put("bits", bits)
                        .put("hz", hz)
                        .put("kbps", kbps)
                        .put("origem", if (ehUsb) "usb" else "device")
                        .put("pasta", path.take(160))
                    )
                }
            }
        } catch (t: Throwable) {
            Log.w(TAG, "[studio] escanear local: ${t.javaClass.simpleName}: ${t.message?.take(120)}")
        }

        // Procura folhas .cue simples na pasta Music se houver acesso direto
        val cues = JSONArray()
        try {
            val musicDir = File("/storage/emulated/0/Music")
            if (musicDir.isDirectory && musicDir.canRead()) {
                musicDir.walkTopDown().maxDepth(3).filter { it.isFile && it.extension.equals("cue", true) }.take(24).forEach { f ->
                    val txt = try { f.readText().take(16000) } catch (_: Throwable) { "" }
                    if (txt.isNotEmpty()) {
                        cues.put(JSONObject().put("dir", f.parent ?: "").put("nome", f.nameWithoutExtension).put("cue", txt))
                    }
                }
            }
        } catch (_: Throwable) {}

        return JSONObject()
            .put("itens", itens)
            .put("cues", cues)
            .put("usb", nUsb)
            .put("device", nDisp)
            .toString()
    }
}
