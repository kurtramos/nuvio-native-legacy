package space.nuvio.nativelegacy

import android.content.ContentUris
import android.content.Context
import android.media.AudioFormat
import android.media.MediaExtractor
import android.media.MediaFormat
import android.net.Uri
import android.os.Build
import android.provider.DocumentsContract
import android.provider.MediaStore
import android.util.Log
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.util.Locale

// Scanner de biblioteca Hi-Res local (LegacyMusic Studio, step 6):
// Le MediaStore.Audio.Media (armazenamento interno, SD e pen drives USB montados),
// pastas autorizadas via SAF (OPEN_DOCUMENT_TREE) para pendrives USB, .cue e .m3u/.m3u8/.pls.
object LmBiblioteca {
    private const val TAG = "NuvioStudioLib"
    private const val MAX_FAIXAS = 400
    private const val MAX_SONDAS = 80
    private const val PREFS = "nuvio_studio_saf"
    private const val KEY_ARVORES = "arvores"
    private val ALBUM_ART_URI = Uri.parse("content://media/external/audio/albumart")
    private val CUE_FILE_RE = Regex("""(?im)^\s*FILE\s+(?:"([^"]+)"|(\S+))""")

    fun adicionarArvore(ctx: Context, treeUri: Uri) {
        val sp = ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
        val set = HashSet(sp.getStringSet(KEY_ARVORES, emptySet()) ?: emptySet())
        set.add(treeUri.toString())
        sp.edit().putStringSet(KEY_ARVORES, set).apply()
    }

    private fun arquivosDaCue(cueTxt: String): Set<String> {
        val out = HashSet<String>()
        for (m in CUE_FILE_RE.findAll(cueTxt)) {
            val raw = (m.groupValues[1].ifEmpty { m.groupValues[2] }).replace('\\', '/')
            val base = raw.substringAfterLast('/').lowercase(Locale.ROOT)
            if (base.isNotEmpty()) out.add(base)
        }
        return out
    }

    // Le STREAMINFO de um arquivo FLAC (magic "fLaC" + bloco 0 de 34 bytes) para
    // obter taxa de amostragem e profundidade de bits reais (16/24/32) em qualquer Android.
    private fun lerFlacInfo(ctx: Context, uri: Uri): Pair<Int, Int>? {
        return try {
            ctx.contentResolver.openInputStream(uri)?.use { inp ->
                val hdr = ByteArray(42)
                var got = 0
                while (got < hdr.size) {
                    val r = inp.read(hdr, got, hdr.size - got)
                    if (r <= 0) break
                    got += r
                }
                if (got < 26) return null
                if (hdr[0] != 'f'.code.toByte() || hdr[1] != 'L'.code.toByte() ||
                    hdr[2] != 'a'.code.toByte() || hdr[3] != 'C'.code.toByte()) return null
                if ((hdr[4].toInt() and 0x7F) != 0) return null
                val b10 = hdr[18].toInt() and 0xFF
                val b11 = hdr[19].toInt() and 0xFF
                val b12 = hdr[20].toInt() and 0xFF
                val b13 = hdr[21].toInt() and 0xFF
                val hz = (b10 shl 12) or (b11 shl 4) or ((b12 ushr 4) and 0x0F)
                val bits = (((b12 and 0x01) shl 4) or ((b13 ushr 4) and 0x0F)) + 1
                if (hz in 8000..768000 && bits in 8..32) Pair(hz, bits) else null
            }
        } catch (_: Throwable) { null }
    }

    private fun sondarHiRes(ctx: Context, uri: Uri, codec: String): Triple<Int, Int, Int> {
        var hz = 0
        var bits = 0
        var kbps = 0
        if (codec == "FLAC") {
            lerFlacInfo(ctx, uri)?.let { (h, b) -> hz = h; bits = b }
        }
        if (hz == 0 || bits == 0) {
            val ex = MediaExtractor()
            try {
                ex.setDataSource(ctx, uri, null)
                if (ex.trackCount > 0) {
                    val f = ex.getTrackFormat(0)
                    if (hz == 0 && f.containsKey(MediaFormat.KEY_SAMPLE_RATE)) hz = f.getInteger(MediaFormat.KEY_SAMPLE_RATE)
                    if (bits == 0 && Build.VERSION.SDK_INT >= 24 && f.containsKey(MediaFormat.KEY_PCM_ENCODING)) {
                        bits = when (f.getInteger(MediaFormat.KEY_PCM_ENCODING)) {
                            AudioFormat.ENCODING_PCM_8BIT -> 8
                            AudioFormat.ENCODING_PCM_16BIT -> 16
                            AudioFormat.ENCODING_PCM_FLOAT -> 32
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
        return Triple(hz, bits, kbps)
    }

    private fun codecDe(nome: String, mime: String): String {
        val ext = nome.substringAfterLast('.', "").lowercase(Locale.ROOT)
        return when {
            ext == "flac" || mime.contains("flac") -> "FLAC"
            ext == "alac" || (ext == "m4a" && mime.contains("alac")) -> "ALAC"
            ext == "wav" || mime.contains("wav") -> "WAV"
            ext == "opus" || mime.contains("opus") -> "OPUS"
            ext == "mp3" || mime.contains("mpeg") -> "MP3"
            ext == "m4a" || ext == "aac" || mime.contains("mp4") -> "AAC"
            ext == "ogg" -> "OGG"
            else -> ext.uppercase(Locale.ROOT).ifEmpty { "AUDIO" }
        }
    }

    private fun ehCapaNome(nome: String): Boolean {
        val n = nome.lowercase(Locale.ROOT)
        return n == "cover.jpg" || n == "cover.png" || n == "folder.jpg" || n == "folder.png" || n == "front.jpg"
    }

    fun escanear(ctx: Context): String {
        val itens = JSONArray()
        val cues = JSONArray()
        val playlists = JSONArray()
        var nUsb = 0
        var nDisp = 0
        val sondas = intArrayOf(0)

        // 1) MediaStore.Audio.Media (quando a permissao foi concedida)
        try {
            val uri = MediaStore.Audio.Media.EXTERNAL_CONTENT_URI
            val cols = ArrayList<String>().apply {
                add(MediaStore.Audio.Media._ID)
                add(MediaStore.Audio.Media.TITLE)
                add(MediaStore.Audio.Media.ARTIST)
                add(MediaStore.Audio.Media.ALBUM)
                add(MediaStore.Audio.Media.ALBUM_ID)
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
                val iAlbId = c.getColumnIndex(MediaStore.Audio.Media.ALBUM_ID)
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

                    val codec = codecDe(nome, mime)
                    val ehUsb = (vol.isNotEmpty() && !vol.equals("external_primary", true)) ||
                        path.contains("/usb", true) || path.contains("/mnt/media_rw", true) ||
                        (path.startsWith("/storage/") && !path.startsWith("/storage/emulated/"))
                    if (ehUsb) nUsb++ else nDisp++

                    val contentUri = ContentUris.withAppendedId(uri, id)
                    val albId = if (iAlbId >= 0) c.getLong(iAlbId) else 0L
                    val capaUri = if (albId > 0L) ContentUris.withAppendedId(ALBUM_ART_URI, albId).toString() else ""
                    val tit = (if (iTit >= 0) c.getString(iTit) else null)?.takeIf { it.isNotBlank() }
                        ?: nome.substringBeforeLast('.')
                    val art = (if (iArt >= 0) c.getString(iArt) else null)
                        ?.takeIf { it.isNotBlank() && !it.equals("<unknown>", true) } ?: ""
                    val alb = (if (iAlb >= 0) c.getString(iAlb) else null)
                        ?.takeIf { it.isNotBlank() && !it.equals("<unknown>", true) } ?: ""

                    var hz = 0; var bits = 0; var kbps = 0
                    if (codec == "FLAC" || codec == "WAV" || codec == "ALAC") {
                        if (sondas[0] < MAX_SONDAS) {
                            val (h, b, k) = sondarHiRes(ctx, contentUri, codec)
                            hz = h; bits = b; kbps = k
                            sondas[0]++
                        } else {
                            bits = 16; hz = 44100
                        }
                    }

                    itens.put(JSONObject()
                        .put("id", "loc:$id")
                        .put("url", contentUri.toString())
                        .put("capa", capaUri)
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

        // 2) Pastas SAF autorizadas pelo usuario (USB drives, .cue e playlists no Android 13+)
        try {
            val sp = ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            val arvores = sp.getStringSet(KEY_ARVORES, emptySet()) ?: emptySet()
            for (arvoreStr in arvores) {
                if (itens.length() >= MAX_FAIXAS) break
                val treeUri = Uri.parse(arvoreStr)
                val rootId = DocumentsContract.getTreeDocumentId(treeUri)
                val ehUsb = !rootId.startsWith("primary:", true)
                escanearSaf(ctx, treeUri, rootId, ehUsb, 0, sondas, itens, cues, playlists) { isUsb ->
                    if (isUsb) nUsb++ else nDisp++
                }
            }
        } catch (t: Throwable) {
            Log.w(TAG, "[studio] escanear SAF: ${t.javaClass.simpleName}: ${t.message?.take(120)}")
        }

        // 3) Folhas .cue e playlists (.m3u/.m3u8/.pls) na pasta Music (Android <= 12 ou acesso direto)
        try {
            val musicDir = File("/storage/emulated/0/Music")
            if (musicDir.isDirectory && musicDir.canRead()) {
                musicDir.walkTopDown().maxDepth(3).filter { it.isFile }.forEach { f ->
                    val ext = f.extension.lowercase(Locale.ROOT)
                    if (ext == "cue" && cues.length() < 32) {
                        val txt = try { f.readText().take(16000) } catch (_: Throwable) { "" }
                        if (txt.isNotEmpty()) {
                            val mapArq = JSONObject()
                            var capaPasta = ""
                            f.parentFile?.listFiles()?.forEach { irm ->
                                if (irm.isFile) {
                                    val nl = irm.name.lowercase(Locale.ROOT)
                                    if (ehCapaNome(nl) && capaPasta.isEmpty()) capaPasta = Uri.fromFile(irm).toString()
                                    else mapArq.put(nl, Uri.fromFile(irm).toString())
                                }
                            }
                            cues.put(JSONObject()
                                .put("dir", f.parent ?: "")
                                .put("nome", f.nameWithoutExtension)
                                .put("origem", "device")
                                .put("capa", capaPasta)
                                .put("arquivos", mapArq)
                                .put("cue", txt))
                        }
                    } else if ((ext == "m3u" || ext == "m3u8" || ext == "pls") && playlists.length() < 24) {
                        val txt = try { f.readText().take(32000) } catch (_: Throwable) { "" }
                        if (txt.isNotEmpty()) {
                            playlists.put(JSONObject()
                                .put("nome", f.nameWithoutExtension.take(120))
                                .put("dir", f.parent ?: "")
                                .put("conteudo", txt))
                        }
                    }
                }
            }
        } catch (_: Throwable) {}

        return JSONObject()
            .put("itens", itens)
            .put("cues", cues)
            .put("playlists", playlists)
            .put("usb", nUsb)
            .put("device", nDisp)
            .toString()
    }

    private data class SafAudio(val cid: String, val nome: String, val mime: String, val uri: Uri)

    private fun escanearSaf(
        ctx: Context, treeUri: Uri, docId: String, ehUsb: Boolean, depth: Int,
        sondas: IntArray, itens: JSONArray, cues: JSONArray, playlists: JSONArray,
        onAdd: (Boolean) -> Unit
    ) {
        if (depth > 3 || itens.length() >= MAX_FAIXAS) return
        val childrenUri = DocumentsContract.buildChildDocumentsUriUsingTree(treeUri, docId)
        val cols = arrayOf(
            DocumentsContract.Document.COLUMN_DOCUMENT_ID,
            DocumentsContract.Document.COLUMN_DISPLAY_NAME,
            DocumentsContract.Document.COLUMN_MIME_TYPE
        )
        val audiosNaPasta = ArrayList<SafAudio>()
        val mapArq = JSONObject()
        val cuesNaPasta = ArrayList<Pair<String, String>>() // (nome, cueTxt)
        val subPastas = ArrayList<String>()
        var capaPasta = ""

        ctx.contentResolver.query(childrenUri, cols, null, null, null)?.use { c ->
            while (c.moveToNext()) {
                val cid = c.getString(0) ?: continue
                val nome = c.getString(1) ?: ""
                val mime = c.getString(2) ?: ""
                if (mime == DocumentsContract.Document.MIME_TYPE_DIR) {
                    subPastas.add(cid)
                    continue
                }
                val docUri = DocumentsContract.buildDocumentUriUsingTree(treeUri, cid)
                val ext = nome.substringAfterLast('.', "").lowercase(Locale.ROOT)
                if (ehCapaNome(nome) && capaPasta.isEmpty()) {
                    capaPasta = docUri.toString()
                } else if (ext == "cue" && cues.length() + cuesNaPasta.size < 32) {
                    val txt = try {
                        ctx.contentResolver.openInputStream(docUri)?.bufferedReader()?.use { it.readText().take(16000) } ?: ""
                    } catch (_: Throwable) { "" }
                    if (txt.isNotEmpty()) cuesNaPasta.add(Pair(nome, txt))
                } else if ((ext == "m3u" || ext == "m3u8" || ext == "pls") && playlists.length() < 24) {
                    val txt = try {
                        ctx.contentResolver.openInputStream(docUri)?.bufferedReader()?.use { it.readText().take(32000) } ?: ""
                    } catch (_: Throwable) { "" }
                    if (txt.isNotEmpty()) {
                        playlists.put(JSONObject()
                            .put("nome", nome.substringBeforeLast('.').take(120))
                            .put("dir", docId)
                            .put("conteudo", txt))
                    }
                } else if (mime.startsWith("audio/") || ext in setOf("flac", "alac", "wav", "mp3", "m4a", "opus", "ogg", "aac")) {
                    mapArq.put(nome.lowercase(Locale.ROOT), docUri.toString())
                    audiosNaPasta.add(SafAudio(cid, nome, mime, docUri))
                }
            }
        }

        // Coleta arquivos referenciados por .cue nesta pasta para NAO duplica-los como faixas avulsas
        val usadosPorCue = HashSet<String>()
        for ((nome, txt) in cuesNaPasta) {
            usadosPorCue.addAll(arquivosDaCue(txt))
            cues.put(JSONObject()
                .put("dir", docId)
                .put("nome", nome.substringBeforeLast('.'))
                .put("origem", if (ehUsb) "usb" else "device")
                .put("capa", capaPasta)
                .put("arquivos", mapArq)
                .put("cue", txt))
        }

        for (a in audiosNaPasta) {
            if (itens.length() >= MAX_FAIXAS) break
            if (a.nome.lowercase(Locale.ROOT) in usadosPorCue) continue
            val codec = codecDe(a.nome, a.mime)
            var hz = 0; var bits = 0; var kbps = 0
            if (codec == "FLAC" || codec == "WAV" || codec == "ALAC") {
                if (sondas[0] < MAX_SONDAS) {
                    val (h, b, k) = sondarHiRes(ctx, a.uri, codec)
                    hz = h; bits = b; kbps = k
                    sondas[0]++
                } else {
                    bits = 16; hz = 44100
                }
            }
            onAdd(ehUsb)
            itens.put(JSONObject()
                .put("id", "loc:saf_${a.cid.hashCode().toUInt().toString(16)}")
                .put("url", a.uri.toString())
                .put("capa", capaPasta)
                .put("titulo", a.nome.substringBeforeLast('.').take(140))
                .put("artista", "")
                .put("album", docId.substringAfterLast('/').take(120))
                .put("duracao", 0)
                .put("codec", codec)
                .put("bits", bits)
                .put("hz", hz)
                .put("kbps", kbps)
                .put("origem", if (ehUsb) "usb" else "device")
                .put("pasta", docId.take(160))
            )
        }

        for (sub in subPastas) {
            escanearSaf(ctx, treeUri, sub, ehUsb, depth + 1, sondas, itens, cues, playlists, onAdd)
        }
    }
}
