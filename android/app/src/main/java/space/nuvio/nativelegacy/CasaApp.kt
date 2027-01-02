package space.nuvio.nativelegacy

import android.app.role.RoleManager
import android.content.ComponentName
import android.content.Intent
import android.content.pm.ApplicationInfo
import android.content.pm.PackageManager
import android.graphics.Bitmap
import android.graphics.Canvas
import android.graphics.drawable.Drawable
import android.net.ConnectivityManager
import android.net.NetworkCapabilities
import android.os.Build
import android.provider.Settings
import android.text.format.DateFormat
import org.json.JSONArray
import org.json.JSONObject
import java.io.File
import java.text.SimpleDateFormat
import java.util.Date
import java.util.Locale

/**
 * Nuvio Legacy+ as the home screen of the TV (src/p27_tv.inc): the apps of this device with their
 * pictures, and the alias with category HOME, which is off until the person turns it on.
 */
object CasaApp {
    private fun alias(a: NuvioActivity) = ComponentName(a.packageName, "space.nuvio.nativelegacy.CasaTv")
    private fun ligada(a: NuvioActivity) = a.packageManager.getComponentEnabledSetting(alias(a)) == PackageManager.COMPONENT_ENABLED_STATE_ENABLED
    private fun padrao(a: NuvioActivity): Boolean {
        val r = a.packageManager.resolveActivity(Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_HOME), PackageManager.MATCH_DEFAULT_ONLY)
        return r?.activityInfo?.packageName == a.packageName
    }
    private fun abrir(a: NuvioActivity, vararg tentativas: Intent): Boolean {
        for (i in tentativas) try { a.startActivity(i.addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)); return true } catch (_: Exception) {}
        return false
    }

    fun chamar(act: NuvioActivity, acao: String, arg: String): String {
        when (acao) {
            "estado" -> return estado(act, arg)
            "apps" -> return apps(act)
            "abrir" -> {
                val i = act.packageManager.getLeanbackLaunchIntentForPackage(arg) ?: act.packageManager.getLaunchIntentForPackage(arg)
                return if (i != null && abrir(act, i)) "{\"ok\":1}" else "{\"erro\":\"app\"}"
            }
            "fotos" -> return if (abrir(act, Intent.makeMainSelectorActivity(Intent.ACTION_MAIN, Intent.CATEGORY_APP_GALLERY))) "{\"ok\":1}" else "{\"erro\":\"app\"}"
            "wifi" -> abrir(act, Intent(Settings.ACTION_WIFI_SETTINGS), Intent(Settings.ACTION_SETTINGS))
            "config" -> abrir(act, Intent(Settings.ACTION_SETTINGS))
            "ligar" -> { trocar(act, true); act.runOnUiThread { pedir(act) } }
            "escolher" -> act.runOnUiThread { pedir(act) }
            "desligar" -> trocar(act, false)
        }
        return "{\"ok\":1}"
    }
    private fun trocar(a: NuvioActivity, v: Boolean) = a.packageManager.setComponentEnabledSetting(alias(a),
        if (v) PackageManager.COMPONENT_ENABLED_STATE_ENABLED else PackageManager.COMPONENT_ENABLED_STATE_DISABLED, PackageManager.DONT_KILL_APP)
    /** The question of the system: which app is the home screen. Each maker has it in another place. */
    private fun pedir(a: NuvioActivity) {
        if (padrao(a)) return
        if (Build.VERSION.SDK_INT >= 29) try {
            val r = a.getSystemService(RoleManager::class.java)
            if (r != null && r.isRoleAvailable(RoleManager.ROLE_HOME) && !r.isRoleHeld(RoleManager.ROLE_HOME)) {
                @Suppress("DEPRECATION") a.startActivityForResult(r.createRequestRoleIntent(RoleManager.ROLE_HOME), 7341)
                return
            }
        } catch (_: Exception) {}
        abrir(a, Intent(Settings.ACTION_HOME_SETTINGS), Intent(Intent.ACTION_MAIN).addCategory(Intent.CATEGORY_HOME))
    }

    /** `arg` = the language of the app; the date comes ready in it. */
    private fun estado(a: NuvioActivity, arg: String): String {
        val l = Locale.forLanguageTag(arg.ifEmpty { "en" })
        val dia = SimpleDateFormat(DateFormat.getBestDateTimePattern(l, "EEEEdMMMM"), l).format(Date()).replaceFirstChar { it.uppercase(l) }
        var rede = 0
        try {
            val c = a.getSystemService(ConnectivityManager::class.java)
            val n = if (Build.VERSION.SDK_INT >= 23) c?.getNetworkCapabilities(c.activeNetwork) else null
            if (Build.VERSION.SDK_INT < 23) rede = 1
            else if (n != null) rede = if (n.hasTransport(NetworkCapabilities.TRANSPORT_ETHERNET)) 2 else 1
        } catch (_: Exception) { rede = 1 }
        val fotos = Intent.makeMainSelectorActivity(Intent.ACTION_MAIN, Intent.CATEGORY_APP_GALLERY).resolveActivity(a.packageManager) != null
        return JSONObject().put("liga", if (ligada(a)) 1 else 0).put("padrao", if (padrao(a)) 1 else 0).put("rede", rede).put("dia", dia).put("fotos", if (fotos) 1 else 0).toString()
    }

    private fun apps(a: NuvioActivity): String {
        val pm = a.packageManager
        val dir = File(a.cacheDir, "casa").apply { mkdirs() }
        val out = JSONArray()
        val vistos = HashSet<String>()
        val achados = ArrayList<Triple<String, String, ApplicationInfo>>()
        for (cat in arrayOf(Intent.CATEGORY_LEANBACK_LAUNCHER, Intent.CATEGORY_LAUNCHER))
            for (r in pm.queryIntentActivities(Intent(Intent.ACTION_MAIN).addCategory(cat), 0)) {
                val ai = r.activityInfo ?: continue
                if (ai.packageName == a.packageName || !vistos.add(ai.packageName)) continue
                achados.add(Triple(ai.packageName, r.loadLabel(pm).toString().trim().ifEmpty { ai.packageName }, ai.applicationInfo))
            }
        achados.sortBy { it.second.lowercase() }
        for ((p, nome, info) in achados.take(200)) {
            val quando = try { @Suppress("DEPRECATION") pm.getPackageInfo(p, 0).lastUpdateTime } catch (_: Exception) { 0L }
            var larga = true
            var f = File(dir, "$p-$quando-l.png")
            if (!f.exists()) {
                val i = File(dir, "$p-$quando-i.png")
                if (i.exists()) { f = i; larga = false }
                else {
                    val b = try { pm.getLeanbackLaunchIntentForPackage(p)?.let { pm.getActivityBanner(it) } ?: pm.getApplicationBanner(info) } catch (_: Exception) { null }
                    larga = b != null
                    if (!larga) f = i
                    dir.listFiles { _, n -> n.startsWith("$p-") }?.forEach { it.delete() }
                    try { gravar(b ?: pm.getApplicationIcon(info), if (larga) 320 else 160, if (larga) 180 else 160, f) } catch (_: Exception) {}
                }
            }
            @Suppress("DEPRECATION")
            val jogo = (Build.VERSION.SDK_INT >= 26 && info.category == ApplicationInfo.CATEGORY_GAME) || info.flags and ApplicationInfo.FLAG_IS_GAME != 0
            out.put(JSONObject().put("p", p).put("n", nome).put("l", if (larga) 1 else 0).put("j", if (jogo) 1 else 0).put("f", if (f.exists()) f.absolutePath else ""))
        }
        return out.toString()
    }
    private fun gravar(d: Drawable, w: Int, h: Int, f: File) {
        val b = Bitmap.createBitmap(w, h, Bitmap.Config.ARGB_8888)
        d.setBounds(0, 0, w, h); d.draw(Canvas(b))
        val t = File(f.path + ".tmp")
        t.outputStream().use { b.compress(Bitmap.CompressFormat.PNG, 100, it) }
        b.recycle(); t.renameTo(f)
    }
}
