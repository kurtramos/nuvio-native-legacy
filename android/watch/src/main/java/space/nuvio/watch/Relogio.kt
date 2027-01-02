package space.nuvio.watch

import android.app.Activity
import android.content.Context
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.Color
import android.graphics.LinearGradient
import android.graphics.Paint
import android.graphics.Path
import android.graphics.RadialGradient
import android.graphics.Rect
import android.graphics.RectF
import android.graphics.Shader
import android.graphics.Typeface
import android.os.Bundle
import android.text.TextPaint
import android.text.TextUtils
import android.view.HapticFeedbackConstants
import android.view.InputDevice
import android.view.MotionEvent
import android.view.View
import org.json.JSONObject
import kotlin.math.abs
import kotlin.math.max
import kotlin.math.min

/** Three faces, side by side: the remote, what plays, and the live channels of the TV's Home. Before them, once: find the TV and type its code. */
class Relogio : Activity() {
    private lateinit var v: Face
    override fun onCreate(b: Bundle?) { super.onCreate(b); v = Face(this); setContentView(v); v.requestFocus() }
    override fun onResume() { super.onResume(); v.ligar() }
    override fun onPause() { super.onPause(); v.parar() }
    @Deprecated("Deprecated in Java") override fun onBackPressed() { if (!v.voltar()) { @Suppress("DEPRECATION") super.onBackPressed() } }
}

class Face(private val a: Context) : View(a) {
    private enum class Pg { PROCURA, LISTA, CODIGO, USO }
    private val tv = Tv(a)
    private var pg = Pg.PROCURA
    private var achadas = listOf<Tv.Achada>()
    private var alvo: Tv.Achada? = null
    private var rolTv = 0
    private var codigo = ""
    private var aviso = ""
    private var face = 0
    private var canal = 0
    private var est = JSONObject()
    private var pal = JSONObject()
    private var foto: Bitmap? = null
    private var fotoDe = ""
    @Volatile private var vez = 0            // a thread of an older visit stops
    private var acento = 0xFFFFB088.toInt()
    private val p = Paint(Paint.ANTI_ALIAS_FLAG)
    private val t = TextPaint(Paint.ANTI_ALIAS_FLAG)
    private class Alvo(val r: RectF, val faz: () -> Unit, val tecla: String?)
    private val alvos = ArrayList<Alvo>()
    private var r = 0f; private var cx = 0f; private var cy = 0f

    init { isFocusable = true; isFocusableInTouchMode = true; isHapticFeedbackEnabled = true }
    private fun w(k: String, en: String) = pal.optString(k).ifEmpty { en }

    fun ligar() { vez++; aviso = ""; if (tv.pareada) usar() else procurar() }
    fun parar() { vez++; soltar() }
    fun voltar(): Boolean { if (pg != Pg.CODIGO || achadas.size < 2) return false; vez++; pg = Pg.LISTA; aviso = ""; invalidate(); return true }

    private fun procurar() {
        pg = Pg.PROCURA; aviso = ""; codigo = ""; invalidate()
        val m = vez
        Thread {
            val l = tv.achar()
            post { if (m == vez) { achadas = l; rolTv = 0; if (l.isEmpty()) { aviso = "none" } else if (l.size == 1) escolher(l[0]) else pg = Pg.LISTA; invalidate() } }
        }.start()
    }
    private fun escolher(x: Tv.Achada) { alvo = x; codigo = ""; aviso = ""; pg = Pg.CODIGO; invalidate(); val m = vez; Thread { tv.palavras(x.end)?.let { j -> post { if (m == vez) { pal = j; invalidate() } } } }.start() }
    private fun digito(d: String) {
        if (d == "<") { codigo = codigo.dropLast(1); invalidate(); return }
        if (codigo.length >= 6) return
        codigo += d; aviso = ""; invalidate()
        if (codigo.length < 6) return
        val x = alvo ?: return; val m = vez; val c = codigo
        Thread { val k = tv.parear(x, c); post { if (m == vez) { codigo = ""; if (k == 1) usar() else aviso = if (k == 0) w("e", "Wrong code. Look at the TV.") else "The TV did not answer."; invalidate() } } }.start()
    }
    private fun usar() {
        pg = Pg.USO; invalidate()
        val m = vez
        Thread {
            var falhas = 0
            tv.palavras(tv.end)?.let { j -> post { pal = j; invalidate() } }
            while (m == vez) {
                val e = tv.estado()
                if (e == null) {
                    if (!tv.pareada) { post { if (m == vez) { vez++; procurar() } }; return@Thread }
                    if (++falhas == 3) { post { if (m == vez) { aviso = "fora"; invalidate() } }; if (tv.procurarDeNovo()) falhas = 0 }
                } else {
                    falhas = 0
                    val u = e.optString("i"); var b: Bitmap? = null; val nova = u != fotoDe
                    if (nova) b = tv.imagem(u)
                    post { if (m == vez) { aviso = ""; est = e; if (nova) { foto = b; fotoDe = u }; try { acento = Color.parseColor(e.optString("c", "#ffb088")) } catch (_: Exception) {}; invalidate() } }
                }
                try { Thread.sleep(1000) } catch (_: Exception) { return@Thread }
            }
        }.start()
    }
    private fun mandar(k: String) { performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP); tv.mandar(k) }

    // --- drawing: everything in parts of the radius, for 1.0" and 1.5" watches, round or square ----
    override fun onDraw(c: Canvas) {
        cx = width / 2f; cy = height / 2f; r = min(cx, cy); alvos.clear()
        c.drawColor(0xFF07080C.toInt())
        when (pg) { Pg.PROCURA -> procura(c); Pg.LISTA -> lista(c); Pg.CODIGO -> teclado(c); Pg.USO -> uso(c) }
    }
    private fun letra(c: Canvas, s: String, x: Float, y: Float, px: Float, larg: Float, cor: Int = Color.WHITE, forte: Boolean = true) {
        t.typeface = if (forte) Typeface.create("sans-serif-medium", Typeface.BOLD) else Typeface.create("sans-serif", Typeface.NORMAL)
        t.textSize = px * r; t.color = cor; t.textAlign = Paint.Align.CENTER; t.clearShadowLayer()
        while (t.textSize > px * r * 0.72f && t.measureText(s) > larg * r) t.textSize -= 1f
        val q = TextUtils.ellipsize(s, t, larg * r, TextUtils.TruncateAt.END).toString()
        c.drawText(q, x, y - (t.ascent() + t.descent()) / 2f, t)
    }
    private fun linhas(c: Canvas, s: String, y: Float, px: Float, larg: Float, cor: Int): Float {        // words, centred, as many lines as needed
        t.typeface = Typeface.create("sans-serif", Typeface.NORMAL); t.textSize = px * r
        var l = ""; var yy = y
        for (x in s.split(' ')) { val n = if (l.isEmpty()) x else "$l $x"; if (t.measureText(n) > larg * r && l.isNotEmpty()) { letra(c, l, cx, yy, px, larg, cor, false); yy += px * r * 1.3f; l = x } else l = n; t.textSize = px * r; t.typeface = Typeface.create("sans-serif", Typeface.NORMAL) }
        letra(c, l, cx, yy, px, larg, cor, false)
        return yy + px * r * 1.3f
    }
    private fun toque(x: Float, y: Float, m: Float, tecla: String? = null, faz: () -> Unit = {}) { alvos.add(Alvo(RectF(x - m * r, y - m * r, x + m * r, y + m * r), faz, tecla)) }
    private fun traco(c: Canvas, cor: Int, larg: Float, x: Float, y: Float, e: Float, vararg q: Float) {       // a little line drawing around (x, y); NaN lifts the pen
        val g = Path(); var novo = true; var i = 0
        while (i < q.size) { if (q[i].isNaN()) { novo = true; i++; continue }; val px = x + q[i] * e * r; val py = y + q[i + 1] * e * r; if (novo) g.moveTo(px, py) else g.lineTo(px, py); novo = false; i += 2 }
        p.reset(); p.isAntiAlias = true; p.style = Paint.Style.STROKE; p.strokeWidth = larg * r; p.strokeCap = Paint.Cap.ROUND; p.strokeJoin = Paint.Join.ROUND; p.color = cor
        c.drawPath(g, p)
    }
    private fun bola(c: Canvas, x: Float, y: Float, m: Float, cor: Int) { p.reset(); p.isAntiAlias = true; p.color = cor; c.drawCircle(x, y, m * r, p) }
    private fun luz(c: Canvas, x: Float, y: Float, m: Float, forca: Int) { p.reset(); p.shader = RadialGradient(x, y, m * r, (acento and 0xFFFFFF) or (forca shl 24), acento and 0xFFFFFF, Shader.TileMode.CLAMP); c.drawCircle(x, y, m * r, p); p.shader = null }
    private fun pilula(c: Canvas, s: String, y: Float, faz: () -> Unit) {
        t.textSize = 0.135f * r; t.typeface = Typeface.create("sans-serif-medium", Typeface.BOLD)
        val m = min(0.78f * r, t.measureText(s) / 2f + 0.14f * r); val q = RectF(cx - m, y - 0.155f * r, cx + m, y + 0.155f * r)
        p.reset(); p.isAntiAlias = true; p.color = Color.WHITE; c.drawRoundRect(q, 0.16f * r, 0.16f * r, p)
        letra(c, s, cx, y, 0.135f, 2f * m / r - 0.12f, 0xFF0B0C10.toInt())
        alvos.add(Alvo(q, faz, null))
    }
    private fun procura(c: Canvas) {
        luz(c, cx, cy - 0.3f * r, 1.1f, 70)
        traco(c, Color.WHITE, 0.035f, cx, cy - 0.45f * r, 0.2f, -1f, -.7f, 1f, -.7f, 1f, .6f, -1f, .6f, -1f, -.7f, Float.NaN, -.5f, 1f, .5f, 1f)
        if (aviso == "none") { linhas(c, "No TV found. On the TV: Settings › Phone remote. Same Wi-Fi.", cy - 0.08f * r, 0.125f, 1.45f, 0xFFC9CDD6.toInt()); pilula(c, "Search again", cy + 0.62f * r) { vez++; procurar() } }
        else letra(c, "Looking for the TV…", cx, cy + 0.02f * r, 0.15f, 1.5f)
    }
    private fun lista(c: Canvas) {
        letra(c, "Choose the TV", cx, cy - 0.62f * r, 0.14f, 1.1f, 0xFFC9CDD6.toInt(), false)
        for (i in 0 until min(3, achadas.size)) {
            val x = achadas[(rolTv + i) % achadas.size]; val y = cy + (-0.3f + i * 0.36f) * r; val q = RectF(cx - 0.78f * r, y - 0.15f * r, cx + 0.78f * r, y + 0.15f * r)
            p.reset(); p.isAntiAlias = true; p.color = if (i == 0) Color.WHITE else 0x24FFFFFF; c.drawRoundRect(q, 0.15f * r, 0.15f * r, p)
            letra(c, x.nome, cx, y, 0.14f, 1.35f, if (i == 0) 0xFF0B0C10.toInt() else Color.WHITE); alvos.add(Alvo(q, { escolher(x) }, null))
        }
    }
    private fun teclado(c: Canvas) {
        if (aviso.isNotEmpty()) letra(c, aviso, cx, cy - 0.72f * r, 0.1f, 1.15f, acento, false) else letra(c, w("c", "Type the code on the TV."), cx, cy - 0.72f * r, 0.1f, 1.15f, 0xFFC9CDD6.toInt(), false)
        for (i in 0 until 6) { val x = cx + (i - 2.5f) * 0.17f * r; if (i < codigo.length) letra(c, codigo[i].toString(), x, cy - 0.5f * r, 0.17f, 0.2f) else bola(c, x, cy - 0.5f * r, 0.025f, 0x66FFFFFF) }
        val n = listOf("1", "2", "3", "4", "5", "6", "7", "8", "9", "", "0", "<")
        for (i in n.indices) if (n[i].isNotEmpty()) { val x = cx + (i % 3 - 1) * 0.42f * r; val y = cy + (-0.24f + (i / 3) * 0.3f) * r; if (n[i] != "<") bola(c, x, y, 0.14f, 0x1CFFFFFF); letra(c, if (n[i] == "<") "⌫" else n[i], x, y, 0.17f, 0.3f); toque(x, y, 0.16f) { performHapticFeedback(HapticFeedbackConstants.KEYBOARD_TAP); digito(n[i]) } }
    }
    private fun uso(c: Canvas) {
        when (face) { 0 -> controle(c); 1 -> tocando(c); else -> vivos(c) }
        for (i in 0..2) bola(c, cx + (i - 1) * 0.085f * r, cy + 0.93f * r, if (i == face) 0.022f else 0.016f, if (i == face) Color.WHITE else 0x66FFFFFF)
        if (aviso == "fora") letra(c, tv.nome + " ✕", cx, cy - 0.86f * r, 0.095f, 0.8f, acento, false)
    }
    private fun controle(c: Canvas) {
        luz(c, cx, cy, 0.52f, 150); bola(c, cx, cy, 0.34f, Color.WHITE)
        letra(c, "OK", cx, cy, 0.2f, 0.5f, 0xFF0B0C10.toInt())
        val s = 0.07f
        traco(c, Color.WHITE, 0.03f, cx, cy - 0.58f * r, s, -1f, .5f, 0f, -.5f, 1f, .5f); traco(c, Color.WHITE, 0.03f, cx, cy + 0.58f * r, s, -1f, -.5f, 0f, .5f, 1f, -.5f)
        traco(c, Color.WHITE, 0.03f, cx - 0.62f * r, cy, s, .5f, -1f, -.5f, 0f, .5f, 1f); traco(c, Color.WHITE, 0.03f, cx + 0.62f * r, cy, s, -.5f, -1f, .5f, 0f, -.5f, 1f)
        val d = 0.52f * r
        traco(c, 0xB3FFFFFF.toInt(), 0.024f, cx - d, cy - d, 0.07f, 1f, 0f, -1f, 0f, Float.NaN, -.2f, -.8f, -1f, 0f, -.2f, .8f)
        traco(c, 0xB3FFFFFF.toInt(), 0.024f, cx + d, cy - d, 0.07f, -1f, 0f, 0f, -1f, 1f, 0f, Float.NaN, -.7f, -.2f, -.7f, .9f, .7f, .9f, .7f, -.2f)
        toque(cx, cy, 0.34f, "ok"); toque(cx, cy - 0.66f * r, 0.27f, "up"); toque(cx, cy + 0.62f * r, 0.24f, "down"); toque(cx - 0.66f * r, cy, 0.27f, "left"); toque(cx + 0.66f * r, cy, 0.27f, "right")
        toque(cx - d, cy - d, 0.17f, "back"); toque(cx + d, cy - d, 0.17f) { mandar("home") }
    }
    private fun fundo(c: Canvas) {
        val b = foto
        if (b != null) { val lado = min(b.width, b.height); val x = (b.width - lado) / 2; val y = (b.height - lado) / 2; p.reset(); p.isFilterBitmap = true; c.drawBitmap(b, Rect(x, y, x + lado, y + lado), RectF(0f, 0f, width.toFloat(), height.toFloat()), p); p.reset(); p.shader = LinearGradient(0f, 0f, 0f, height.toFloat(), 0x77000000, 0xE6000000.toInt(), Shader.TileMode.CLAMP); c.drawRect(0f, 0f, width.toFloat(), height.toFloat(), p); p.shader = null }
        else luz(c, cx, cy - 0.5f * r, 1.5f, 130)
    }
    private fun tocando(c: Canvas) {
        fundo(c)
        val s = est.optString("a"); val mus = est.optInt("m") == 1; val y = cy + 0.42f * r
        letra(c, s.ifEmpty { w("n", "Nothing playing") }, cx, cy - 0.22f * r, 0.19f, 1.5f); letra(c, est.optString("s"), cx, cy - 0.01f * r, 0.115f, 1.4f, 0xFFD5D8DF.toInt(), false)
        // the volume, by the crown or by the two halves of the left edge
        p.reset(); p.isAntiAlias = true; p.style = Paint.Style.STROKE; p.strokeCap = Paint.Cap.ROUND; p.strokeWidth = 0.05f * r; p.color = acento
        c.drawArc(RectF(cx - 0.86f * r, cy - 0.86f * r, cx + 0.86f * r, cy + 0.86f * r), 156f, 48f, false, p)
        letra(c, "+", cx - 0.66f * r, cy - 0.36f * r, 0.17f, 0.2f); letra(c, "–", cx - 0.66f * r, cy + 0.3f * r, 0.17f, 0.2f)
        alvos.add(Alvo(RectF(cx - r, cy - 0.6f * r, cx - 0.52f * r, cy - 0.12f * r), { mandar("vol|1") }, null)); alvos.add(Alvo(RectF(cx - r, cy + 0.08f * r, cx - 0.52f * r, cy + 0.5f * r), { mandar("vol|-1") }, null))
        bola(c, cx, y, 0.22f, Color.WHITE)
        if (est.optInt("t") == 1) traco(c, 0xFF0B0C10.toInt(), 0.05f, cx, y, 0.08f, -.55f, -1f, -.55f, 1f, Float.NaN, .55f, -1f, .55f, 1f) else traco(c, 0xFF0B0C10.toInt(), 0.035f, cx, y, 0.09f, -.6f, -1f, 1f, 0f, -.6f, 1f, -.6f, -1f)
        toque(cx, y, 0.25f) { mandar(if (mus) "pause" else "play") }
        if (mus) {
            traco(c, acento, 0.03f, cx - 0.42f * r, y, 0.075f, 1f, -1f, -.5f, 0f, 1f, 1f, 1f, -1f, Float.NaN, -1f, -1f, -1f, 1f); traco(c, acento, 0.03f, cx + 0.42f * r, y, 0.075f, -1f, -1f, .5f, 0f, -1f, 1f, -1f, -1f, Float.NaN, 1f, -1f, 1f, 1f)
            toque(cx - 0.42f * r, y, 0.17f) { mandar("prev") }; toque(cx + 0.42f * r, y, 0.17f) { mandar("next") }
        }
    }
    private fun vivos(c: Canvas) {
        luz(c, cx, cy + 0.6f * r, 1.3f, 110)
        val l = est.optJSONArray("l"); val n = l?.length() ?: 0
        if (n == 0) { linhas(c, w("h", "Put live channels on the TV's Home and they show up here."), cy - 0.2f * r, 0.13f, 1.4f, 0xFFC9CDD6.toInt()); return }
        canal = canal.coerceIn(0, n - 1)
        t.textSize = 0.1f * r; t.typeface = Typeface.create("sans-serif-medium", Typeface.BOLD)
        val s = w("v", "LIVE").uppercase(); val m = t.measureText(s) / 2 + 0.13f * r; val q = RectF(cx - m, cy - 0.52f * r, cx + m, cy - 0.34f * r)
        p.reset(); p.isAntiAlias = true; p.color = 0xFFE8262F.toInt(); c.drawRoundRect(q, 0.05f * r, 0.05f * r, p); bola(c, q.left + 0.085f * r, q.centerY(), 0.022f, Color.WHITE); letra(c, s, cx + 0.035f * r, q.centerY(), 0.1f, 1f)
        letra(c, l!!.optString(canal), cx, cy - 0.14f * r, 0.2f, 1.55f); if (n > 1) letra(c, "${canal + 1} / $n", cx, cy + 0.07f * r, 0.11f, 1f, 0xFFC9CDD6.toInt(), false)
        if (n > 1) { traco(c, 0xB3FFFFFF.toInt(), 0.025f, cx, cy - 0.74f * r, 0.06f, -1f, .5f, 0f, -.5f, 1f, .5f); traco(c, 0xB3FFFFFF.toInt(), 0.025f, cx, cy + 0.72f * r, 0.06f, -1f, -.5f, 0f, .5f, 1f, -.5f); toque(cx, cy - 0.74f * r, 0.18f) { girar(-1) }; toque(cx, cy + 0.74f * r, 0.16f) { girar(1) } }
        pilula(c, "▷  " + w("w", "Watch on TV"), cy + 0.38f * r) { mandar("live|$canal") }
    }
    private fun girar(d: Int) { val n = est.optJSONArray("l")?.length() ?: 0; if (n > 0) { canal = (canal + d + n) % n; performHapticFeedback(HapticFeedbackConstants.CLOCK_TICK); invalidate() } }

    // --- fingers and the crown ---------------------------------------------------------------------
    private var x0 = 0f; private var y0 = 0f; private var presa: String? = null; private var tocado: Alvo? = null; private var andou = false; private var giro = 0f
    private val repetir = object : Runnable { override fun run() { presa?.let { tv.mandar("$it|d"); postDelayed(this, 130) } } }
    private fun soltar() { removeCallbacks(repetir); presa?.let { tv.mandar("$it|u") }; presa = null }
    override fun onTouchEvent(e: MotionEvent): Boolean {
        when (e.actionMasked) {
            MotionEvent.ACTION_DOWN -> {
                x0 = e.x; y0 = e.y; andou = false
                tocado = alvos.lastOrNull { it.r.contains(e.x, e.y) }
            }
            MotionEvent.ACTION_MOVE -> if (!andou && max(abs(e.x - x0), abs(e.y - y0)) > 0.16f * r) { andou = true; soltar(); tocado = null }
                else if (!andou && presa == null && e.eventTime - e.downTime > 380) tocado?.tecla?.let { if (it != "back") { presa = it; mandar("$it|d"); tocado = null; if (it != "ok") postDelayed(repetir, 130) } }
            MotionEvent.ACTION_UP -> {
                val dx = e.x - x0; val dy = e.y - y0
                if (presa != null) soltar()
                else if (andou) { if (abs(dx) > abs(dy)) { if (pg == Pg.USO && abs(dx) > 0.3f * r) { face = (face + if (dx < 0) 1 else -1).coerceIn(0, 2); performHapticFeedback(HapticFeedbackConstants.CLOCK_TICK); invalidate() } } else if (abs(dy) > 0.25f * r) rodar(if (dy < 0) 1 else -1) }
                else tocado?.let { q -> if (q.tecla != null) mandar(q.tecla) else q.faz() }
                tocado = null
            }
            MotionEvent.ACTION_CANCEL -> { soltar(); tocado = null }
        }
        return true
    }
    private fun rodar(d: Int) { when { pg == Pg.LISTA && achadas.size > 1 -> { rolTv = (rolTv + d + achadas.size) % achadas.size; invalidate() }; pg != Pg.USO -> {}; face == 2 -> girar(d); face == 1 -> mandar(if (d > 0) "vol|-1" else "vol|1"); else -> mandar(if (d > 0) "down" else "up") } }
    override fun onGenericMotionEvent(e: MotionEvent): Boolean {
        if (e.action != MotionEvent.ACTION_SCROLL || !e.isFromSource(InputDevice.SOURCE_ROTARY_ENCODER)) return super.onGenericMotionEvent(e)
        giro -= e.getAxisValue(MotionEvent.AXIS_SCROLL)
        while (abs(giro) >= 1f) { rodar(if (giro > 0) 1 else -1); giro -= if (giro > 0) 1f else -1f }
        return true
    }
}
