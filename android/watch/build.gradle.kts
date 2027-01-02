// The watch app (Wear OS): a remote of the TV over the home Wi-Fi, drawn by hand, no libraries.
plugins {
    id("com.android.application")
    id("org.jetbrains.kotlin.android")
}
val versao = Regex("\"version\"\\s*:\\s*\"([^\"]+)\"").find(File(rootDir, "../deploy/app/appinfo.json").readText())!!.groupValues[1]
val partes = versao.split(".").map { it.toInt() }
android {
    namespace = "space.nuvio.watch"
    compileSdk = 35
    defaultConfig {
        applicationId = "space.nuvio.legacyplus.watch" + (System.getenv("NUVIO_APP_SUFIXO") ?: "")
        minSdk = 26
        targetSdk = 34
        versionCode = (partes[0] * 10000 + partes[1] * 100 + partes[2]) * 10000 + (partes.getOrNull(3) ?: 0)
        versionName = versao
    }
    val dks = System.getenv("NUVIO_DEBUG_KEYSTORE")
    signingConfigs { if (dks != null) getByName("debug") { storeFile = file(dks); storePassword = "android"; keyAlias = "androiddebugkey"; keyPassword = "android" } }
    compileOptions { sourceCompatibility = JavaVersion.VERSION_17; targetCompatibility = JavaVersion.VERSION_17 }
    kotlinOptions { jvmTarget = "17" }
}
