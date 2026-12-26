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
 * The pictures of the TV home rows that have no public address: score cards and channel
 * cards. The launcher opens them through this read-only provider. A channel's logo address
 * may carry the person's IPTV key, so the launcher never gets it, only the drawn picture.
 */
class TvHomeArt : ContentProvider() {
    override fun onCreate() = true
    override fun getType(uri: Uri) = "image/png"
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
        private val NAME = Regex("(live|ch)-[a-z0-9]{1,24}-[a-z0-9]{1,8}\\.png")
        private const val W = 640
        private const val H = 360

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

        private fun picture(bytes: ByteArray?): Bitmap? {
            bytes ?: return null
            val o = BitmapFactory.Options().apply { inJustDecodeBounds = true }
            BitmapFactory.decodeByteArray(bytes, 0, bytes.size, o)
            if (o.outWidth <= 0 || o.outHeight <= 0) return null
            o.inSampleSize = 1
            while (maxOf(o.outWidth, o.outHeight) / o.inSampleSize > 800) o.inSampleSize *= 2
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
                part.outputStream().use { bitmap.compress(Bitmap.CompressFormat.PNG, 100, it) } && part.renameTo(target)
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
