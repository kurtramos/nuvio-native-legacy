package space.nuvio.nativelegacy

import android.view.InputDevice
import android.view.KeyEvent

// REMOTE BUTTONS (src/ctlbotoes.h). The app says which buttons of which remote have a
// job of their own; only those leave the usual path. Arrows, OK, Back, Home, Power,
// volume and letters never do, so the person can always reach the page and undo.
object BotoesControle {
    @Volatile private var presos: Set<String> = emptySet()
    @Volatile private var conferindo = false
    private var ultimo = ""
    private val vistos = HashSet<String>()

    // First line "1" = the page is waiting for any button. Then "name\tkey" or "name\t*".
    fun definir(t: String) {
        val l = t.split('\n')
        conferindo = l.firstOrNull() == "1"
        presos = l.drop(1).filter { it.isNotEmpty() }.toHashSet()
    }

    fun livre(k: Int): Boolean = when (k) {
        in 3..6, in 19..28, in 29..63, in 66..81, KeyEvent.KEYCODE_MUTE, in 92..125, 143, in 154..164,
        KeyEvent.KEYCODE_ASSIST, 223, 224, KeyEvent.KEYCODE_VOICE_ASSIST, in 260..263, in 264..271, in 276..283 -> false
        else -> true
    }

    private fun codigo(ev: KeyEvent): Int =
        if (ev.keyCode == KeyEvent.KEYCODE_UNKNOWN) 100100 + ev.scanCode else ev.keyCode

    // true = the app has it now and Android must not go on with it.
    fun tecla(ev: KeyEvent): Boolean {
        val d: InputDevice? = ev.device
        val nome = (d?.name ?: "Virtual").ifEmpty { "Virtual" }
        val baixo = ev.action == KeyEvent.ACTION_DOWN
        if (baixo && ev.repeatCount == 0 && nome != ultimo) {
            ultimo = nome
            nativeBotao("A\t$nome\t" + if (vistos.add(nome)) tem(d) else "")
        }
        if (!livre(ev.keyCode) || (ev.keyCode == KeyEvent.KEYCODE_UNKNOWN && ev.scanCode <= 0)) return false
        val k = codigo(ev)
        if (baixo && ev.repeatCount == 0 && vistos.add("$nome\t$k")) nativeBotao("V\t$nome\t$k")
        val p = presos
        if (!conferindo && "$nome\t$k" !in p && "$nome\t*" !in p) return false
        if (ev.action == KeyEvent.ACTION_DOWN || ev.action == KeyEvent.ACTION_UP)
            nativeBotao("K\t$nome\t$k\t${if (baixo) 1 else 0}\t${if (ev.repeatCount > 0) 1 else 0}")
        return true
    }

    // The usual buttons this remote says it has: they show on its page before they are pressed.
    private val COMUNS = intArrayOf(183, 184, 185, 186, 82, 172, 165, 130, 85, 86, 166, 167, 84, 7)
    private fun tem(d: InputDevice?): String {
        if (d == null || d.isVirtual) return ""
        return try {
            val r = d.hasKeys(*COMUNS)
            COMUNS.filterIndexed { i, _ -> r[i] }.joinToString(",")
        } catch (_: Throwable) { "" }
    }

    @JvmStatic external fun nativeBotao(linha: String)
}
