package space.nuvio.nativelegacy

import android.content.ContentUris
import android.content.Context
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.media.AudioFormat
import android.media.MediaExtractor
import android.media.MediaFormat
import android.net.Uri
import android.os.Build
import android.provider.DocumentsContract
import android.provider.MediaStore
import android.util.Log
import android.util.Size
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.util.Locale

// Scanner de biblioteca Hi-Res local (LegacyMusic Studio, step 6):
// Le MediaStore.Audio.Media e pastas autorizadas via SAF (OPEN_DOCUMENT_TREE)
// para pendrives USB, .cue e .m3u/.m3u8/.pls. Copia capas locais (re-escaladas
// se grandes, com limite total de 16 MB e escrita atomica .tmp->rename) para
// cacheDir/studio-art/, devolvendo caminhos puros aceitos por tex_cache.c.
object LmBiblioteca {
    private const val TAG = "NuvioStudioLib"
    private const val MAX_FAIXAS = 400
    private const val MAX_SONDAS = 80
    private const val MAX_CAPA_CACHE_BYTES = 16L * 1024L * 1024L
    private const val MAX_CAPA_RAW_BYTES = 512 * 1024
    private const val PREFS = "nuvio_studio_saf"
    private const val KEY_ARVORES = "arvores"
    private val ALBUM_ART_URI = Uri.parse("content://media/external/audio/albumart")
    private val CUE_FILE_RE = Regex("""(?im)^\s*FILE\s+(?:"([^"]+)"|(\S+))""")
    // + AIFF (aiff/aif/aifc, AiffExtractor no player) e MKA (Matroska so de audio).
    private val AUDIO_EXTS = setOf("flac", "alac", "wav", "mp3", "m4a", "opus", "ogg", "aac", "ape", "wv",
        "aiff", "aif", "aifc", "mka")

    // Cache negativo em RAM (evita re-tentar capas inexistentes em cada varredura)
    private val capaNegativa = HashSet<String>()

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

    private fun stemLower(nome: String): String =
        nome.substringAfterLast('/').substringAfterLast('\\').substringBeforeLast('.').lowercase(Locale.ROOT)

    // Normaliza caminho de pasta entre SAF ("primary:Music/Album") e MediaStore
    // ("Music/Album/" ou "/storage/emulated/0/Music/Album/01.flac") para "music/album".
    private fun normDir(raw: String, stripFile: Boolean = false): String {
        var s = raw.replace('\\', '/').trim()
        if (stripFile) {
            val idx = s.lastIndexOf('/')
            s = if (idx >= 0) s.substring(0, idx) else ""
        }
        if (s.startsWith("/storage/emulated/0/", true)) s = s.substring(20)
        else if (s.startsWith("/sdcard/", true)) s = s.substring(8)
        val colon = s.indexOf(':')
        if (colon >= 0) s = s.substring(colon + 1)
        return s.trim('/').lowercase(Locale.ROOT)
    }

    private fun pastaCapas(ctx: Context): File = File(ctx.cacheDir, "studio-art").apply { mkdirs() }

    private fun podarCacheCapas(ctx: Context) {
        val dir = pastaCapas(ctx)
        val files = dir.listFiles()?.filter { it.isFile && !it.name.endsWith(".tmp") } ?: return
        var total = files.sumOf { it.length() }
        if (total <= MAX_CAPA_CACHE_BYTES) return
        for (f in files.sortedBy { it.lastModified() }) {
            if (total <= MAX_CAPA_CACHE_BYTES * 3 / 4) break
            val len = f.length()
            if (f.delete()) total -= len
        }
    }

    // Decodifica e redimensiona para <= 320 px, gravando atomicamente (.tmp -> rename)
    private fun gravarCapaAtomica(dst: File, bytes: ByteArray): String {
        val tmp = File(dst.parentFile, dst.name + ".tmp")
        try {
            val opts = BitmapFactory.Options().apply { inJustDecodeBounds = true }
            BitmapFactory.decodeByteArray(bytes, 0, bytes.size, opts)
            if (opts.outWidth <= 0 || opts.outHeight <= 0) return ""
            var sample = 1
            while (opts.outWidth / (sample * 2) >= 320 && opts.outHeight / (sample * 2) >= 320) sample *= 2
            val dec = BitmapFactory.Options().apply { inSampleSize = sample }
            val bmp = BitmapFactory.decodeByteArray(bytes, 0, bytes.size, dec) ?: return ""
            val ok = try {
                tmp.outputStream().use { out -> bmp.compress(Bitmap.CompressFormat.JPEG, 85, out) }
            } finally {
                bmp.recycle()
            }
            if (ok && tmp.length() > 100L && tmp.renameTo(dst)) return dst.absolutePath
            tmp.delete()
        } catch (_: Throwable) {
            tmp.delete()
        }
        return ""
    }

    // Copia imagem de Uri (content:// ou file://) para cacheDir sem nunca truncar a imagem.
    private fun cachearCapaUri(ctx: Context, chave: String, uri: Uri): String {
        if (chave in capaNegativa) return ""
        val dst = File(pastaCapas(ctx), "c_${chave.hashCode().toUInt().toString(16)}.jpg")
        if (dst.isFile && dst.length() > 100L) return dst.absolutePath
        val path = try {
            ctx.contentResolver.openInputStream(uri)?.use { inp ->
                // Le ate 4 MB para decodificar+redimensionar inteiro (nunca trunca arquivo > 512 KB!)
                val out = java.io.ByteArrayOutputStream()
                val buf = ByteArray(16384)
                var total = 0
                while (total < 4 * 1024 * 1024) {
                    val r = inp.read(buf)
                    if (r <= 0) break
                    out.write(buf, 0, r)
                    total += r
                }
                val arr = out.toByteArray()
                if (arr.size < 100) ""
                else if (arr.size <= MAX_CAPA_RAW_BYTES) {
                    val tmp = File(dst.parentFile, dst.name + ".tmp")
                    try {
                        tmp.writeBytes(arr)
                        if (tmp.renameTo(dst)) dst.absolutePath else { tmp.delete(); "" }
                    } catch (_: Throwable) { tmp.delete(); "" }
                } else {
                    gravarCapaAtomica(dst, arr)
                }
            } ?: ""
        } catch (_: Throwable) { "" }
        if (path.isEmpty()) capaNegativa.add(chave)
        return path
    }

    // Extrai capa de album do MediaStore (loadThumbnail no Android 10+, albumart no 8/9).
    private fun cachearCapaMedia(ctx: Context, contentUri: Uri, albumId: Long): String {
        val chave = if (albumId > 0L) "alb_$albumId" else contentUri.toString()
        if (chave in capaNegativa) return ""
        val dst = File(pastaCapas(ctx), "c_${chave.hashCode().toUInt().toString(16)}.jpg")
        if (dst.isFile && dst.length() > 100L) return dst.absolutePath
        if (Build.VERSION.SDK_INT >= 29) {
            val tmp = File(dst.parentFile, dst.name + ".tmp")
            try {
                val bmp = ctx.contentResolver.loadThumbnail(contentUri, Size(320, 320), null)
                val ok = try {
                    tmp.outputStream().use { out -> bmp.compress(Bitmap.CompressFormat.JPEG, 85, out) }
                } finally {
                    bmp.recycle()
                }
                if (ok && tmp.length() > 100L && tmp.renameTo(dst)) return dst.absolutePath
                tmp.delete()
            } catch (_: Throwable) {
                tmp.delete()
            }
        }
        if (albumId > 0L) {
            val artUri = ContentUris.withAppendedId(ALBUM_ART_URI, albumId)
            val p = cachearCapaUri(ctx, chave, artUri)
            if (p.isNotEmpty()) return p
        }
        capaNegativa.add(chave)
        return ""
    }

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

    // AIFF: canais/bits/taxa no COMM (o MediaExtractor do Android nao le AIFF).
    private fun lerAiffInfo(ctx: Context, uri: Uri): Pair<Int, Int>? {
        return try {
            ctx.contentResolver.openInputStream(uri)?.use { inp ->
                val b = ByteArray(4096)
                var got = 0
                while (got < b.size) { val r = inp.read(b, got, b.size - got); if (r <= 0) break; got += r }
                var o = 12
                var res: Pair<Int, Int>? = null
                while (o + 8 <= got && res == null) {
                    val id = String(b, o, 4, Charsets.ISO_8859_1)
                    val tam = ((b[o + 4].toLong() and 0xFF) shl 24) or ((b[o + 5].toLong() and 0xFF) shl 16) or
                        ((b[o + 6].toLong() and 0xFF) shl 8) or (b[o + 7].toLong() and 0xFF)
                    if (id == "COMM" && o + 8 + 18 <= got) {
                        val c = o + 8
                        val bits = ((b[c + 6].toInt() and 0xFF) shl 8) or (b[c + 7].toInt() and 0xFF)
                        val exp = (((b[c + 8].toInt() and 0x7F) shl 8) or (b[c + 9].toInt() and 0xFF)) - 16383
                        var mant = 0L
                        for (i in 0 until 8) mant = (mant shl 8) or (b[c + 10 + i].toLong() and 0xFF)
                        val hz = if (exp in 0..63) ((mant ushr 1).toDouble() * Math.pow(2.0, (exp - 62).toDouble())).toInt() else 0
                        if (hz in 8000..768000 && bits in 8..32) res = Pair(hz, bits)
                    }
                    o += 8 + (tam + (tam and 1L)).toInt().coerceAtLeast(0)
                }
                res
            }
        } catch (_: Throwable) { null }
    }

    // Profundidade do ALAC pelo ALACSpecificConfig (bitDepth no byte 5). O csd-0
    // pode vir so com a config (24 bytes), com versao/flags na frente (28) ou com
    // a caixa 'alac' inteira (tamanho + 'alac' + versao/flags: 12 a mais).
    private fun alacBits(f: MediaFormat): Int {
        try {
            if (f.containsKey("bits-per-sample")) {
                val b = f.getInteger("bits-per-sample")
                if (b == 16 || b == 20 || b == 24 || b == 32) return b
            }
            val bb = f.getByteBuffer("csd-0") ?: return 0
            val b = ByteArray(bb.remaining())
            bb.duplicate().get(b)
            val off = when {
                b.size >= 12 && b[4] == 'a'.code.toByte() && b[5] == 'l'.code.toByte() &&
                    b[6] == 'a'.code.toByte() && b[7] == 'c'.code.toByte() -> 12
                b.size == 28 -> 4
                else -> 0
            }
            if (b.size < off + 24) return 0
            val d = b[off + 5].toInt() and 0xff
            return if (d == 16 || d == 20 || d == 24 || d == 32) d else 0
        } catch (_: Throwable) { return 0 }
    }

    private fun sondarHiRes(ctx: Context, uri: Uri, codec: String): Triple<Int, Int, Int> {
        var hz = 0; var bits = 0; var kbps = 0
        if (codec == "FLAC") lerFlacInfo(ctx, uri)?.let { (h, b) -> hz = h; bits = b }
        if (codec == "AIFF") lerAiffInfo(ctx, uri)?.let { (h, b) -> hz = h; bits = b }
        if (hz == 0 || bits == 0) {
            val ex = MediaExtractor()
            try {
                ex.setDataSource(ctx, uri, null)
                if (ex.trackCount > 0) {
                    val f = ex.getTrackFormat(0)
                    if (hz == 0 && f.containsKey(MediaFormat.KEY_SAMPLE_RATE)) hz = f.getInteger(MediaFormat.KEY_SAMPLE_RATE)
                    // ALAC e comprimido: o extrator nao diz PCM de 24 bits (caia em 16).
                    // A profundidade real esta no cabecalho ALAC (csd-0).
                    if (bits == 0 && codec == "ALAC") bits = alacBits(f)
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
            ext == "aiff" || ext == "aif" || ext == "aifc" || mime.contains("aiff") -> "AIFF"
            ext == "mka" || mime.contains("matroska") -> "MKA"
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
        // Item A: dedup por PASTA + NOME (nunca global por nome de arquivo!)
        val cueUsadosPorPasta = HashSet<String>()
        val safCaminhosVistos = HashSet<String>()
        val globalArqMap = JSONObject()

        // 1) Pastas SAF primeiro
        try {
            val sp = ctx.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            val arvores = sp.getStringSet(KEY_ARVORES, emptySet()) ?: emptySet()
            for (arvoreStr in arvores) {
                if (itens.length() >= MAX_FAIXAS) break
                val treeUri = Uri.parse(arvoreStr)
                val rootId = DocumentsContract.getTreeDocumentId(treeUri)
                val ehUsb = !rootId.startsWith("primary:", true)
                escanearSaf(ctx, treeUri, rootId, ehUsb, 0, sondas, itens, cues, playlists,
                    cueUsadosPorPasta, safCaminhosVistos, globalArqMap) { isUsb ->
                    if (isUsb) nUsb++ else nDisp++
                }
            }
        } catch (t: Throwable) {
            Log.w(TAG, "[studio] escanear SAF: ${t.javaClass.simpleName}: ${t.message?.take(120)}")
        }

        // 2) Folhas .cue e playlists (.m3u/.m3u8/.pls) diretas em /storage/emulated/0/Music
        try {
            val musicDir = File("/storage/emulated/0/Music")
            if (musicDir.isDirectory && musicDir.canRead()) {
                musicDir.walkTopDown().maxDepth(3).filter { it.isFile }.forEach { f ->
                    val ext = f.extension.lowercase(Locale.ROOT)
                    val dirKey = normDir(f.parent ?: "")
                    if (ext == "cue" && cues.length() < 32) {
                        val txt = try { f.readText().take(16000) } catch (_: Throwable) { "" }
                        if (txt.isNotEmpty()) {
                            val mapArq = JSONObject()
                            var capaPath = ""
                            f.parentFile?.listFiles()?.forEach { irm ->
                                if (irm.isFile) {
                                    val nl = irm.name.lowercase(Locale.ROOT)
                                    if (ehCapaNome(nl) && capaPath.isEmpty()) {
                                        // Item 2: copia para cacheDir/studio-art em vez de passar /storage/... cru
                                        capaPath = cachearCapaUri(ctx, "file_${irm.absolutePath}", Uri.fromFile(irm))
                                    } else if (irm.extension.lowercase(Locale.ROOT) in AUDIO_EXTS) {
                                        val u = Uri.fromFile(irm).toString()
                                        mapArq.put(nl, u)
                                        mapArq.put("stem:" + stemLower(nl), u)
                                    }
                                }
                            }
                            for (ref in arquivosDaCue(txt)) {
                                cueUsadosPorPasta.add("$dirKey/$ref")
                                cueUsadosPorPasta.add("$dirKey/stem:${stemLower(ref)}")
                            }
                            cues.put(JSONObject()
                                .put("dir", f.parent ?: "")
                                .put("nome", f.nameWithoutExtension)
                                .put("origem", "device")
                                .put("saf", false)
                                .put("capa", capaPath)
                                .put("arquivos", mapArq)
                                .put("cue", txt))
                        }
                    } else if ((ext == "m3u" || ext == "m3u8" || ext == "pls") && playlists.length() < 24) {
                        val txt = try { f.readText().take(32000) } catch (_: Throwable) { "" }
                        if (txt.isNotEmpty()) {
                            val mapArq = JSONObject()
                            f.parentFile?.listFiles()?.forEach { irm ->
                                if (irm.isFile && irm.extension.lowercase(Locale.ROOT) in AUDIO_EXTS) {
                                    mapArq.put(irm.name.lowercase(Locale.ROOT), Uri.fromFile(irm).toString())
                                }
                            }
                            playlists.put(JSONObject()
                                .put("nome", f.nameWithoutExtension.take(120))
                                .put("dir", f.parent ?: "")
                                .put("saf", false)
                                .put("arquivos", mapArq)
                                .put("conteudo", txt))
                        }
                    }
                }
            }
        } catch (_: Throwable) {}

        // 3) MediaStore.Audio.Media (dedupe APENAS contra safCaminhosVistos e cueUsadosPorPasta!)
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

                val capaPorAlbum = HashMap<Long, String>()
                var lidas = 0; var curtas = 0; var repetidas = 0
                Log.i(TAG, "[studio] mediastore: ${c.count} linha(s)")
                while (c.moveToNext() && itens.length() < MAX_FAIXAS) {
                    lidas++
                    val id = if (iId >= 0) c.getLong(iId) else continue
                    val nome = if (iNome >= 0) (c.getString(iNome) ?: "") else ""
                    val nomeLow = nome.lowercase(Locale.ROOT)
                    val mime = if (iMime >= 0) (c.getString(iMime) ?: "") else ""
                    val path = if (iPath >= 0) (c.getString(iPath) ?: "") else ""
                    val vol = if (iVol >= 0) (c.getString(iVol) ?: "") else ""
                    val durMs = if (iDur >= 0) c.getLong(iDur) else 0L
                    // Curto conhecido (toque, aviso) sai. Sem duracao (NULL/0) fica se a
                    // extensao e de audio: o MediaStore de muitas TVs (TCL, Android 11)
                    // nao le AIFF, MKA nem ALAC e deixa a duracao vazia.
                    if (durMs < 5000L && !nomeLow.endsWith(".flac")) {
                        if (durMs > 0L || nomeLow.substringAfterLast('.', "") !in AUDIO_EXTS) { curtas++; continue }
                    }

                    val contentUri = ContentUris.withAppendedId(uri, id)
                    if (nomeLow.isNotEmpty() && !globalArqMap.has(nomeLow)) {
                        globalArqMap.put(nomeLow, contentUri.toString())
                    }
                    // Item A: dedup por PASTA+NOME contra CUEs da mesma pasta e contra SAF
                    val dirKey = normDir(path, stripFile = (Build.VERSION.SDK_INT < 29))
                    if ("$dirKey/$nomeLow" in cueUsadosPorPasta || "$dirKey/stem:${stemLower(nomeLow)}" in cueUsadosPorPasta) { repetidas++; continue }
                    if (nomeLow.isNotEmpty() && "$dirKey/$nomeLow" in safCaminhosVistos) { repetidas++; continue }

                    var codec = codecDe(nome, mime)
                    val ehUsb = (vol.isNotEmpty() && !vol.equals("external_primary", true)) ||
                        path.contains("/usb", true) || path.contains("/mnt/media_rw", true) ||
                        (path.startsWith("/storage/") && !path.startsWith("/storage/emulated/"))
                    if (ehUsb) nUsb++ else nDisp++

                    val albId = if (iAlbId >= 0) c.getLong(iAlbId) else 0L
                    val capaPath = if (albId > 0L) {
                        capaPorAlbum.getOrPut(albId) { cachearCapaMedia(ctx, contentUri, albId) }
                    } else ""
                    val tit = (if (iTit >= 0) c.getString(iTit) else null)?.takeIf { it.isNotBlank() }
                        ?: nome.substringBeforeLast('.')
                    val art = (if (iArt >= 0) c.getString(iArt) else null)
                        ?.takeIf { it.isNotBlank() && !it.equals("<unknown>", true) } ?: ""
                    val alb = (if (iAlb >= 0) c.getString(iAlb) else null)
                        ?.takeIf { it.isNotBlank() && !it.equals("<unknown>", true) } ?: ""

                    var hz = 0; var bits = 0; var kbps = 0
                    // ALAC dentro de .m4a: o MediaStore diz audio/mp4 (virava AAC); a
                    // faixa diz audio/alac. Conta como uma sonda.
                    if (codec == "AAC" && nome.lowercase(Locale.ROOT).endsWith(".m4a") && sondas[0] < MAX_SONDAS) {
                        val ex = MediaExtractor()
                        try {
                            ex.setDataSource(ctx, contentUri, null)
                            if (ex.trackCount > 0 && (ex.getTrackFormat(0).getString(MediaFormat.KEY_MIME) ?: "").contains("alac")) codec = "ALAC"
                        } catch (_: Throwable) {
                        } finally { try { ex.release() } catch (_: Throwable) {} }
                        sondas[0]++
                    }
                    if (codec == "FLAC" || codec == "WAV" || codec == "ALAC" || codec == "AIFF") {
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
                        .put("capa", capaPath)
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
                Log.i(TAG, "[studio] mediastore: $lidas lida(s), $curtas curta(s), $repetidas repetida(s), ${itens.length()} faixa(s) no total")
            }
        } catch (t: Throwable) {
            Log.w(TAG, "[studio] escanear local: ${t.javaClass.simpleName}: ${t.message?.take(120)}")
        }

        podarCacheCapas(ctx)

        return JSONObject()
            .put("itens", itens)
            .put("cues", cues)
            .put("playlists", playlists)
            .put("arquivosGlobais", globalArqMap)
            .put("usb", nUsb)
            .put("device", nDisp)
            .toString()
    }

    private data class SafAudio(val cid: String, val nome: String, val mime: String, val uri: Uri)

    private fun escanearSaf(
        ctx: Context, treeUri: Uri, docId: String, ehUsb: Boolean, depth: Int,
        sondas: IntArray, itens: JSONArray, cues: JSONArray, playlists: JSONArray,
        cueUsadosPorPasta: HashSet<String>, safCaminhosVistos: HashSet<String>, globalArqMap: JSONObject,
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
        val cuesNaPasta = ArrayList<Pair<String, String>>()
        val plsNaPasta = ArrayList<Pair<String, String>>()
        val subPastas = ArrayList<String>()
        var capaPath = ""
        val dirKey = normDir(docId)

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
                if (ehCapaNome(nome) && capaPath.isEmpty()) {
                    capaPath = cachearCapaUri(ctx, "saf_$cid", docUri)
                } else if (ext == "cue" && cues.length() + cuesNaPasta.size < 32) {
                    val txt = try {
                        ctx.contentResolver.openInputStream(docUri)?.bufferedReader()?.use { it.readText().take(16000) } ?: ""
                    } catch (_: Throwable) { "" }
                    if (txt.isNotEmpty()) cuesNaPasta.add(Pair(nome, txt))
                } else if ((ext == "m3u" || ext == "m3u8" || ext == "pls") && playlists.length() + plsNaPasta.size < 24) {
                    val txt = try {
                        ctx.contentResolver.openInputStream(docUri)?.bufferedReader()?.use { it.readText().take(32000) } ?: ""
                    } catch (_: Throwable) { "" }
                    if (txt.isNotEmpty()) plsNaPasta.add(Pair(nome, txt))
                } else if (mime.startsWith("audio/") || ext in AUDIO_EXTS) {
                    val nl = nome.lowercase(Locale.ROOT)
                    mapArq.put(nl, docUri.toString())
                    mapArq.put("stem:" + stemLower(nl), docUri.toString())
                    globalArqMap.put(nl, docUri.toString())
                    audiosNaPasta.add(SafAudio(cid, nome, mime, docUri))
                }
            }
        }

        val usadosLocal = HashSet<String>()
        for ((nome, txt) in cuesNaPasta) {
            for (ref in arquivosDaCue(txt)) {
                usadosLocal.add(ref)
                usadosLocal.add(stemLower(ref))
                cueUsadosPorPasta.add("$dirKey/$ref")
                cueUsadosPorPasta.add("$dirKey/stem:${stemLower(ref)}")
            }
            cues.put(JSONObject()
                .put("dir", docId)
                .put("nome", nome.substringBeforeLast('.'))
                .put("origem", if (ehUsb) "usb" else "device")
                .put("saf", true)
                .put("capa", capaPath)
                .put("arquivos", mapArq)
                .put("cue", txt))
        }

        for ((nome, txt) in plsNaPasta) {
            playlists.put(JSONObject()
                .put("nome", nome.substringBeforeLast('.').take(120))
                .put("dir", docId)
                .put("saf", true)
                .put("arquivos", mapArq)
                .put("conteudo", txt))
        }

        for (a in audiosNaPasta) {
            if (itens.length() >= MAX_FAIXAS) break
            val nl = a.nome.lowercase(Locale.ROOT)
            if (nl in usadosLocal || stemLower(nl) in usadosLocal) continue
            safCaminhosVistos.add("$dirKey/$nl")
            val codec = codecDe(a.nome, a.mime)
            var hz = 0; var bits = 0; var kbps = 0
            if (codec == "FLAC" || codec == "WAV" || codec == "ALAC" || codec == "AIFF") {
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
                .put("capa", capaPath)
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
            escanearSaf(ctx, treeUri, sub, ehUsb, depth + 1, sondas, itens, cues, playlists,
                cueUsadosPorPasta, safCaminhosVistos, globalArqMap, onAdd)
        }
    }
}
