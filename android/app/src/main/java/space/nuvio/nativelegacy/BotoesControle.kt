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
    private var contou = false

    // First line "1" = the page is waiting for any button. Then "name\tkey" or "name\t*".
    fun definir(t: String) {
        if (!contou) { contou = true; try { ligados() } catch (_: Throwable) {} }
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

    // What is connected already shows on the page, before its first button: remotes over
    // Bluetooth or HDMI, keyboards. The box's own keys (gpio, adc, keypad) are not a remote.
    private val PROPRIAS = Regex("gpio|adc|keypad|pwr|power|virtual|jack|headset|touch|sensor|uinput", RegexOption.IGNORE_CASE)
    private fun ligados() {
        for (id in InputDevice.getDeviceIds()) {
            val d = InputDevice.getDevice(id) ?: continue
            if (d.isVirtual || d.name.isNullOrEmpty() || PROPRIAS.containsMatchIn(d.name)) continue
            if (!d.supportsSource(InputDevice.SOURCE_KEYBOARD) || !d.hasKeys(KeyEvent.KEYCODE_DPAD_CENTER, KeyEvent.KEYCODE_ENTER).any { it }) continue
            nativeBotao("L\t${d.name}\t${tem(d)}")
        }
        val m = marcaTv()
        if (m.isNotEmpty()) nativeBotao("T\t$m\t")
    }
    // The three letters the TV on the HDMI cable gives for its maker ("SNY"), so its remote
    // has the right name. Not every box lets an app read it: then it stays "TV remote".
    private fun marcaTv(): String {
        for (f in arrayOf("/sys/class/amhdmitx/amhdmitx0/edid", "/sys/class/amhdmitx/amhdmitx0/rawedid")) try {
            val t = java.io.File(f).readText()
            Regex("Manufacturer Name: *([A-Z]{3})").find(t)?.let { return it.groupValues[1] }
            if (t.startsWith("00ffffffffffff00", true) && t.length >= 20) {
                val v = t.substring(16, 20).toInt(16)
                return listOf(10, 5, 0).map { 'A' - 1 + ((v shr it) and 31) }.joinToString("")
            }
        } catch (_: Throwable) {}
        return ""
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
