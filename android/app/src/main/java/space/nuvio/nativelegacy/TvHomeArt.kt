package space.nuvio.nativelegacy

import android.content.ContentProvider
import android.content.ContentValues
import android.content.Context
import android.database.Cursor
import android.graphics.Bitmap
import android.graphics.BitmapFactory
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.LinearGradient
import android.graphics.Paint
import android.graphics.PorterDuff
import android.graphics.PorterDuffColorFilter
import android.graphics.RectF
import android.graphics.Shader
import android.graphics.Typeface
import android.net.Uri
import android.os.ParcelFileDescriptor
import java.io.ByteArrayOutputStream
import java.io.File
import java.io.FileNotFoundException
import java.net.HttpURLConnection
import java.net.URL

/**
 * The pictures of the TV home rows that have no public address: score cards, channel cards
 * and the picture of a title with its own title design on it. The launcher opens them through this read-only provider. A channel's logo address
 * may carry the person's IPTV key, so the launcher never gets it, only the drawn picture.
 */
class TvHomeArt : ContentProvider() {
    override fun onCreate() = true
    override fun getType(uri: Uri) = if (uri.path.orEmpty().endsWith(".jpg")) "image/jpeg" else "image/png"
    override fun openFile(uri: Uri, mode: String): ParcelFileDescriptor {
        val name = uri.pathSegments.singleOrNull()
        if (mode != "r" || name == null || !NAME.matches(name)) throw FileNotFoundException()
        return ParcelFileDescriptor.open(File(folder(context!!), name), ParcelFileDescriptor.MODE_READ_ONLY)
    }
    override fun query(u: Uri, p: Array<String>?, s: String?, a: Array<String>?, o: String?): Cursor? = null
    override fun insert(u: Uri, v: ContentValues?): Uri? = null
    override fun delete(u: Uri, s: String?, a: Array<String>?) = 0
    override fun update(u: Uri, v: ContentValues?, s: String?, a: Array<String>?) = 0

    companion object {
        private val NAME = Regex("(live|ch)-[a-z0-9]{1,24}-[a-z0-9]{1,8}\\.png|cw-[a-z0-9]{1,24}-[a-z0-9]{1,8}\\.jpg")
        private const val W = 640
        private const val H = 360
        private const val CW = 960
        private const val CH = 540

        fun folder(context: Context): File = File(context.filesDir, "tvhome").apply { mkdirs() }
        fun uri(context: Context, name: String): Uri =
            Uri.parse("content://${context.packageName}.tvhome/$name")

        /** Files of `prefix` that no row uses any more. */
        fun prune(context: Context, prefix: String, keep: Set<String>) {
            folder(context).listFiles()?.forEach { if (it.name.startsWith(prefix) && it.name !in keep) it.delete() }
        }

        fun download(address: String, max: Int = 3_000_000): ByteArray? {
            if (!address.startsWith("https://") && !address.startsWith("http://")) return null
            var http: HttpURLConnection? = null
            return try {
                http = URL(address).openConnection() as HttpURLConnection
                http.connectTimeout = 6000; http.readTimeout = 8000
                if (http.responseCode != 200) return null
                http.inputStream.use { input ->
                    val out = ByteArrayOutputStream()
                    val part = ByteArray(16384)
                    while (true) {
                        val n = input.read(part)
                        if (n < 0) break
                        out.write(part, 0, n)
                        if (out.size() > max) return null
                    }
                    out.toByteArray()
                }
            } catch (_: Exception) { null } finally { http?.disconnect() }
        }

        internal fun picture(bytes: ByteArray?, max: Int = 800): Bitmap? {
            bytes ?: return null
            val o = BitmapFactory.Options().apply { inJustDecodeBounds = true }
            BitmapFactory.decodeByteArray(bytes, 0, bytes.size, o)
            if (o.outWidth <= 0 || o.outHeight <= 0) return null
            o.inSampleSize = 1
            while (maxOf(o.outWidth, o.outHeight) / o.inSampleSize > max) o.inSampleSize *= 2
            o.inJustDecodeBounds = false
            return try { BitmapFactory.decodeByteArray(bytes, 0, bytes.size, o) } catch (_: OutOfMemoryError) { null }
        }

        /** A team's logo, kept on the device: the same few teams come back every day. */
        private fun teamLogo(context: Context, address: String): Bitmap? {
            if (Uri.parse(address).host != "a.espncdn.com") return null
            val file = File(folder(context), "logo-" + Integer.toHexString(address.hashCode()))
            val bytes = if (file.length() > 0) file.readBytes()
                else download(address)?.also { try { file.writeBytes(it) } catch (_: Exception) {} }
            return picture(bytes)
        }

        private fun save(context: Context, name: String, bitmap: Bitmap): Boolean {
            val target = File(folder(context), name)
            val part = File(target.path + ".part")
            return try {
                part.outputStream().use { if (name.endsWith(".jpg")) bitmap.compress(Bitmap.CompressFormat.JPEG, 90, it)
                    else bitmap.compress(Bitmap.CompressFormat.PNG, 100, it) } && part.renameTo(target)
            } catch (_: Exception) { part.delete(); false } finally { bitmap.recycle() }
        }

        private fun text(size: Float, color: Int = Color.WHITE, bold: Boolean = true) = Paint(Paint.ANTI_ALIAS_FLAG).apply {
            textSize = size; this.color = color; textAlign = Paint.Align.CENTER
            typeface = Typeface.create("sans-serif", if (bold) Typeface.BOLD else Typeface.NORMAL)
        }
        private fun Canvas.line(value: String, x: Float, y: Float, paint: Paint, width: Float) {
            while (paint.textSize > 14f && paint.measureText(value) > width) paint.textSize -= 2f
            drawText(value, x, y, paint)
        }
        private fun Canvas.fit(b: Bitmap, box: RectF) {
            val k = minOf(box.width() / b.width, box.height() / b.height)
            val w = b.width * k / 2; val h = b.height * k / 2
            drawBitmap(b, null, RectF(box.centerX() - w, box.centerY() - h, box.centerX() + w, box.centerY() + h),
                Paint(Paint.FILTER_BITMAP_FLAG or Paint.ANTI_ALIAS_FLAG))
        }
        private fun tint(hex: String): Int = try {
            val c = Color.parseColor("#$hex")
            Color.rgb(Color.red(c) * 45 / 100 + 10, Color.green(c) * 45 / 100 + 10, Color.blue(c) * 45 / 100 + 14)
        } catch (_: Exception) { Color.rgb(24, 28, 44) }

        /** One game: both teams on their colours, score (or the start time) in the middle. */
        internal fun game(context: Context, g: TvHomeGame, hideScore: Boolean, live: String, time: String): String? {
            val state = if (g.live) "$live|${g.clock}|${if (hideScore) "" else g.homeScore + "-" + g.awayScore}" else time
            val name = "live-${g.id.lowercase().filter { it.isLetterOrDigit() }.take(24)}-" +
                Integer.toHexString("$state|${g.home}|${g.away}|${g.leagueLogo}".hashCode()) + ".png"
            if (File(folder(context), name).length() > 0) return name
            val bitmap = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888)
            val c = Canvas(bitmap)
            c.drawRect(0f, 0f, W.toFloat(), H.toFloat(), Paint().apply {
                shader = LinearGradient(0f, 0f, W.toFloat(), 0f,
                    intArrayOf(tint(g.homeColor), Color.rgb(13, 16, 28), Color.rgb(13, 16, 28), tint(g.awayColor)),
                    floatArrayOf(0f, .42f, .58f, 1f), Shader.TileMode.CLAMP)
            })
            val league = if (g.leagueLogo.isEmpty()) null else teamLogo(context, g.leagueLogo)
            if (league != null) { c.fit(league, RectF(W / 2f - 60f, 18f, W / 2f + 60f, 92f)); league.recycle() }
            else c.line(g.leagueName, W / 2f, 52f, text(26f, 0xFFB8C0D4.toInt()), 380f)
            if (g.away.isEmpty()) {   // a race or a fight card: one name
                c.line(g.home, W / 2f, 192f, text(46f), 580f)
            } else {
                for (side in 0..1) {
                    val x = if (side == 0) 122f else W - 122f
                    val logo = teamLogo(context, if (side == 0) g.homeLogo else g.awayLogo)
                    if (logo != null) { c.fit(logo, RectF(x - 80f, 88f, x + 80f, 248f)); logo.recycle() }
                    else c.line(if (side == 0) g.homeShort else g.awayShort, x, 188f, text(52f), 190f)
                    c.line(if (side == 0) g.home else g.away, x, 298f, text(27f), 215f)
                }
                val middle = if (g.live && !hideScore && g.homeScore.isNotEmpty()) "${g.homeScore} – ${g.awayScore}" else if (g.live) "vs" else time
                c.line(middle, W / 2f, 188f, text(58f), 200f)
            }
            if (g.live) {
                val label = if (g.clock.isEmpty()) live else "$live · ${g.clock}"
                val p = text(22f)
                val half = p.measureText(label) / 2 + 18f
                val y = if (g.away.isEmpty()) 258f else 222f
                c.drawRoundRect(RectF(W / 2f - half, y, W / 2f + half, y + 40f), 20f, 20f,
                    Paint(Paint.ANTI_ALIAS_FLAG).apply { color = Color.rgb(214, 40, 57) })
                c.drawText(label, W / 2f, y + 28f, p)
            } else if (g.away.isEmpty()) c.line(time, W / 2f, 262f, text(34f, 0xFFB8C0D4.toInt()), 500f)
            return if (save(context, name, bitmap)) name else null
        }

        /** TMDB keeps every picture in several sizes; one of its SVG title designs also comes as PNG. */
        internal fun sized(address: String, size: String): String {
            val tmdb = Regex("^(https://image\\.tmdb\\.org/t/p/)[a-z0-9]+(/.+)$").matchEntire(address) ?: return address
            val file = tmdb.groupValues[2]
            return tmdb.groupValues[1] + size + if (file.endsWith(".svg")) file.dropLast(4) + ".png" else file
        }
        /** Where the title design goes: at the bottom left, never wider than half the card. */
        internal fun titleBox(w: Int, h: Int): FloatArray {
            val k = minOf(CW * .50f / w, CH * .36f / h)
            val left = CW * .05f
            val bottom = CH * .92f
            return floatArrayOf(left, bottom - h * k, left + w * k, bottom)
        }
        internal fun titleName(id: String, backdrop: String, logo: String) =
            "cw-${id.lowercase().filter { it.isLetterOrDigit() }.take(24)}-${Integer.toHexString("2|$backdrop|$logo".hashCode())}.jpg"

        /** Dark, with next to nothing bright in it. Bright letters on a black shape stay as they are. */
        internal fun darkTitle(sum: Long, bright: Int, n: Int) = n > 0 && sum / n < 85 && bright * 20 < n

        /** A dark title design would vanish on the dark fade: it goes white, as in the app. */
        private fun dark(b: Bitmap): Boolean {
            var sum = 0L; var n = 0; var bright = 0
            for (y in 0 until b.height step maxOf(1, b.height / 40)) for (x in 0 until b.width step maxOf(1, b.width / 80)) {
                val p = b.getPixel(x, y)
                if (Color.alpha(p) < 128) continue
                val l = (Color.red(p) * 299L + Color.green(p) * 587L + Color.blue(p) * 114L) / 1000
                sum += l; n++; if (l > 150) bright++
            }
            return darkTitle(sum, bright, n)
        }

        /** The picture of a title with its title design, or null when one of the two did not come. */
        fun title(context: Context, id: String, backdrop: String, logo: String): String? {
            val name = titleName(id, backdrop, logo)
            if (File(folder(context), name).length() > 0) return name
            val mark = picture(download(sized(logo, "w500"))) ?: return null
            val back = picture(download(sized(backdrop, "w1280")), 1920)
            if (back == null) { mark.recycle(); return null }
            val bitmap = Bitmap.createBitmap(CW, CH, Bitmap.Config.ARGB_8888)
            val c = Canvas(bitmap)
            val fine = Paint(Paint.FILTER_BITMAP_FLAG or Paint.ANTI_ALIAS_FLAG)
            val k = maxOf(CW.toFloat() / back.width, CH.toFloat() / back.height)
            val w = back.width * k / 2; val h = back.height * k / 2
            c.drawBitmap(back, null, RectF(CW / 2f - w, CH / 2f - h, CW / 2f + w, CH / 2f + h), fine)
            back.recycle()
            c.drawRect(0f, 0f, CW.toFloat(), CH.toFloat(), Paint().apply {
                shader = LinearGradient(0f, CH.toFloat(), 0f, CH * .38f,
                    intArrayOf(0xD1000000.toInt(), 0x57000000, 0), floatArrayOf(0f, .55f, 1f), Shader.TileMode.CLAMP)
            })
            if (dark(mark)) fine.colorFilter = PorterDuffColorFilter(Color.WHITE, PorterDuff.Mode.SRC_IN)
            val b = titleBox(mark.width, mark.height)
            c.drawBitmap(mark, null, RectF(b[0], b[1], b[2], b[3]), fine)
            mark.recycle()
            return if (save(context, name, bitmap)) name else null
        }

        /** One channel: its logo on a dark card, or its name. */
        fun channel(context: Context, id: String, title: String, logo: String): String? {
            val name = "ch-$id-${Integer.toHexString("$title|$logo".hashCode())}.png"
            if (File(folder(context), name).length() > 0) return name
            val mark = if (logo.isEmpty()) null else picture(download(logo))
            val bitmap = Bitmap.createBitmap(W, H, Bitmap.Config.ARGB_8888)
            val c = Canvas(bitmap)
            c.drawRect(0f, 0f, W.toFloat(), H.toFloat(), Paint().apply {
                shader = LinearGradient(0f, 0f, 0f, H.toFloat(), Color.rgb(38, 44, 66), Color.rgb(17, 20, 32), Shader.TileMode.CLAMP)
            })
            if (mark != null) { c.fit(mark, RectF(130f, 60f, W - 130f, H - 60f)); mark.recycle() }
            else c.line(title, W / 2f, H / 2f + 18f, text(54f), 560f)
            return if (save(context, name, bitmap)) name else null
        }
    }
}
