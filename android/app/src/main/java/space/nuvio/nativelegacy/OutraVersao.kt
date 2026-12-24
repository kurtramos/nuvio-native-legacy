package space.nuvio.nativelegacy

import android.app.Activity
import android.content.ActivityNotFoundException
import android.content.Intent
import android.content.pm.PackageInfo
import android.content.pm.PackageManager
import android.net.Uri
import android.os.Build
import android.provider.Settings
import androidx.core.content.FileProvider
import java.io.File
import java.security.MessageDigest
import java.util.Locale

// AS OUTRAS VERSOES DO NUVIO (src/outraver.c): o lado Android. O original e o
// prebuild sao outros dois apps. Aqui se le como cada um esta neste aparelho, se
// confere o APK baixado e se abrem as telas do sistema que instalam e removem,
// sempre com a confirmacao da pessoa. O instalador do APK DESTE app e outro
// (NuvioActivity.instalarApk) e nao passa por aqui.
internal object OutraVersao {
    // Uma tela do sistema aberta por nos esta por cima: isso nao e sair do app
    // (NuvioActivity.onStop, a troca do icone).
    @Volatile var telaPorCima = false

    // "" = nao, ou falhou.
    fun chamar(act: Activity, acao: String, arg: String): String = try {
        when (acao) {
            "instalada" -> instalada(act.packageManager, arg)
            "arquivo" -> arquivo(act.packageManager, arg)
            "permitir" -> permitir(act)
            "instalar" -> instalar(act, arg)
            "remover" -> remover(act, arg)
            else -> ""
        }
    } catch (_: Exception) {
        telaPorCima = false
        ""
    }

    // GET_SIGNATURES, e nao GET_SIGNING_CERTIFICATES: de um APK em arquivo este
    // volta vazio em varias versoes do Android. Quem tem mais de um certificado
    // nao e nenhum dos dois apps: fica sem.
    @Suppress("DEPRECATION")
    private const val ASSINATURAS = PackageManager.GET_SIGNATURES

    @Suppress("DEPRECATION")
    private fun certificado(info: PackageInfo): String {
        val todas = info.signatures
        if (todas == null || todas.size != 1) return ""
        return MessageDigest.getInstance("SHA-256").digest(todas[0].toByteArray())
            .joinToString("") { String.format(Locale.ROOT, "%02x", it) }
    }

    // "versao\tcertificado\tultima instalacao\tarquivo"; "" = nao instalado.
    private fun instalada(pm: PackageManager, pacote: String): String {
        val info = try {
            pm.getPackageInfo(pacote, ASSINATURAS)
        } catch (_: PackageManager.NameNotFoundException) {
            return ""
        }
        return listOf(info.versionName ?: "?", certificado(info), info.lastUpdateTime.toString(),
            info.applicationInfo?.sourceDir ?: "").joinToString("\t")
    }

    // "pacote\tversao\tcertificado"; "" = o arquivo nao e um APK inteiro.
    private fun arquivo(pm: PackageManager, caminho: String): String {
        val info = pm.getPackageArchiveInfo(caminho, ASSINATURAS) ?: return ""
        return listOf(info.packageName, info.versionName ?: "?", certificado(info)).joinToString("\t")
    }

    // "1" = pode instalar; "2" = falta a permissao, e a tela dela abriu.
    private fun permitir(act: Activity): String {
        if (Build.VERSION.SDK_INT < 26 || act.packageManager.canRequestPackageInstalls()) return "1"
        telaPorCima = true
        act.startActivity(
            Intent(Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES, Uri.parse("package:" + act.packageName))
                .addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
        )
        return "2"
    }

    // Como permitir(); "1" = o instalador abriu. O resultado e do sistema.
    private fun instalar(act: Activity, caminho: String): String {
        val arq = File(caminho)
        if (!arq.isFile) return ""
        val pode = permitir(act)
        if (pode != "1") return pode
        val uri = FileProvider.getUriForFile(act, act.packageName + ".atualizacao", arq)
        telaPorCima = true
        act.startActivity(
            Intent(Intent.ACTION_VIEW)
                .setDataAndType(uri, "application/vnd.android.package-archive")
                .addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_ACTIVITY_NEW_TASK)
        )
        return "1"
    }

    private fun remover(act: Activity, pacote: String): String {
        if (pacote.isEmpty() || pacote == act.packageName) return ""
        val uri = Uri.parse("package:$pacote")
        telaPorCima = true
        try {
            act.startActivity(Intent(Intent.ACTION_DELETE, uri).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK))
        } catch (_: ActivityNotFoundException) {
            // Aparelho sem a tela de remover: a ficha do app, nos ajustes do sistema, tem o botao.
            act.startActivity(
                Intent(Settings.ACTION_APPLICATION_DETAILS_SETTINGS, uri).addFlags(Intent.FLAG_ACTIVITY_NEW_TASK)
            )
        }
        return "1"
    }
}
