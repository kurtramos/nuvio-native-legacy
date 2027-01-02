package space.nuvio.nativelegacy

import android.content.Intent
import android.util.Log

/** The Android side of the pages of src/p27.c: one door, the first word says to whom. */
object LegacyMais {
    fun chamar(act: NuvioActivity, acao: String, arg: String): String = try {
        val a = acao.substringAfter('.')
        when (acao.substringBefore('.')) {
            "vpn" -> VpnApp.chamar(act, a, arg)
            "arq" -> ArquivosApp.chamar(act, a, arg)
            "chat" -> ChatApp.chamar(a, arg)
            "anime" -> AnimeNitido.chamar(act, a, arg)
            "controle" -> ControleApp.chamar(act, a, arg)
            "lastfm" -> LastfmApp.chamar(act, a, arg)
            "casa" -> CasaApp.chamar(act, a, arg)
            "radio" -> RadioApp.chamar(a, arg)
            else -> "{}"
        }
    } catch (e: Throwable) { Log.w("nuvio", "mais: $acao: ${e.javaClass.simpleName}"); "{\"erro\":\"falhou\"}" }
    fun resultado(act: NuvioActivity, pedido: Int, ok: Boolean, d: Intent?): Boolean = VpnApp.resultado(act, pedido, ok, d) || ArquivosApp.resultado(act, pedido, ok, d)
    fun encerrar(act: NuvioActivity) { VpnApp.encerrar(act); ControleApp.encerrar(act) }
}
