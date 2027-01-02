// Release asset selection for full and per-ABI Lite Android installs.
//   bash tests/atualizacao_android.sh
// Inclui atualizacao.c com NV_ANDROID definido aqui (acharApk e estatica); o resto do
// nucleo compila sem a flag, e a ponte JNI e substituida pelo stub abaixo.
#define NV_VERSAO "1.0.53"
#define NV_ANDROID 1
#include <stdint.h>
#ifdef TEST_ARMV7
#undef UINTPTR_MAX
#define UINTPTR_MAX UINT32_MAX
#endif
#include "../src/atualizacao.c"

#ifdef NV_APK_LITE
#ifdef TEST_ARMV7
#define EXPECTED_APK "Nuvio-1.7.0-android-lite-armv7.apk"
#define EXPECTED_HASH "7777777777777777777777777777777777777777777777777777777777777777"
#else
#define EXPECTED_APK "Nuvio-1.7.0-android-lite-arm64.apk"
#define EXPECTED_HASH "6464646464646464646464646464646464646464646464646464646464646464"
#endif
#else
#define EXPECTED_APK "Nuvio-1.7.0-android.apk"
#define EXPECTED_HASH "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd"
#endif

int android_instalar_apk(const char *c) { (void)c; return 0; }
int android_preparar_apk(const char *c) { (void)c; return 0; }

static int falhas = 0;
#define CONFERE(c, ...) do { if (!(c)) { falhas++; printf("FALHA: " __VA_ARGS__); printf("\n"); } } while (0)

#define ASSET(nome, dig) "{\"name\":\"" nome "\",\"size\":1,\"digest\":\"sha256:" dig "\",\"download_count\":0," \
  "\"browser_download_url\":\"https://github.com/kurtramos/nuvio-native-legacy/releases/download/v1/" nome "\"}"

// A release of the list, in the order GitHub answers: assets first, then the body.
#define HA "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa"
#define HB "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb"
#define REL(tag, assets, notas) "{\"tag_name\":\"" tag "\",\"prerelease\":true,\"assets\":[" assets "],\"body\":\"" notas "\"}"
#define TESTE(v, var) "NuvioLegacyPlus-" v "-" var "-test.apk"
static void testaVersoesTeste(void) {
  char url[512], hash[80], ver[32], txt[256];
#define ACHA(j) acharTeste(j, ver, sizeof ver, url, sizeof url, hash, sizeof hash, txt, sizeof txt)
  // The newest one of THIS app wins, wherever it is in the list, with its own digest and notes.
  CONFERE(ACHA("[" REL("a", ASSET(TESTE("1.0.60", "legacyplus"), HA), "old") "," REL("b", ASSET(TESTE("1.0.60.7", "legacyplus"), HB), "new\\nnotes")
               "," REL("c", ASSET(TESTE("1.0.59", "legacyplus"), HA), "older") "]"), "a test build is found");
  CONFERE(!strcmp(ver, "1.0.60.7") && !strcmp(hash, HB) && !strcmp(txt, "new\nnotes"), "newest: [%s] [%s] [%s]", ver, hash, txt);
  CONFERE(strstr(url, TESTE("1.0.60.7", "legacyplus")) != NULL, "its url: [%s]", url);
  // Same version or older, another app, a normal release, no digest, another repository: nothing.
  CONFERE(!ACHA("[" REL("a", ASSET(TESTE("1.0.53", "legacyplus"), HA), "") "," REL("b", ASSET(TESTE("1.0.9", "legacyplus"), HA), "") "]"), "same or older is not offered");
  CONFERE(!url[0] && !hash[0] && !ver[0], "and nothing is left behind");
  CONFERE(!ACHA("[" REL("a", ASSET(TESTE("9.0", "v21"), HA) "," ASSET(TESTE("9.0", "v21c"), HA), "") "]"), "the build of another app is not offered");
  CONFERE(!ACHA("[" REL("a", ASSET("NuvioLegacyPlus-9.0-android.apk", HA) "," ASSET("Nuvio-9.0-legacyplus-test.apk", HA) "," ASSET(TESTE("9.0x", "legacyplus"), HA) "," ASSET(TESTE("", "legacyplus"), HA), "") "]"), "other names do not count");
  CONFERE(!ACHA("[{\"assets\":[{\"browser_download_url\":\"https://github.com/kurtramos/nuvio-native-legacy/releases/download/v1/" TESTE("9.0", "legacyplus") "\"}]}]"), "no digest, no offer");
  CONFERE(!ACHA("[{\"assets\":[{\"digest\":\"sha256:" HA "\",\"browser_download_url\":\"https://github.com/iqui27/nuvio-native-legacy/releases/download/v1/" TESTE("9.0", "legacyplus") "\"}]}]"), "only our repository");
  CONFERE(!ACHA("[]"), "an empty list");
  // The small copy only goes to 32-bit TVs, which prefer it.
  CONFERE(ACHA("[" REL("a", ASSET(TESTE("9.0", "legacyplus"), HA) "," ASSET("NuvioLegacyPlus-9.0-legacyplus-test-tv32.apk", HB), "") "]"), "both copies");
  CONFERE(!strcmp(hash, UINTPTR_MAX == UINT32_MAX ? HB : HA), "the right copy for this processor: [%s]", url);
  // A normal check never takes a test build.
  CONFERE(!acharApk("{\"assets\":[" ASSET(TESTE("9.0", "legacyplus"), HA) "]}", url, sizeof url, hash, sizeof hash), "a normal check never takes a test build");
}

int main(void) {
  char url[512], hash[80];
  testaVersoesTeste();
  const char *rel = "{\"assets\":["
    ASSET("Nuvio-1.7.0-android-debug.apk", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa") ","
    ASSET("Nuvio-1.7.0-android-preview.2.apk", "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb") ","
    ASSET("Nuvio-1.7.0_arm.ipk", "cccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccccc") ","
    ASSET("Nuvio-1.7.0-android.apk", "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd") ","
    ASSET("Nuvio-1.7.0-android-lite.apk", "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff") ","
    ASSET("Nuvio-1.7.0-android-lite-armv7-debug.apk", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa") ","
    ASSET("Nuvio-1.7.0-android-lite-arm64-preview.2.apk", "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb") ","
    ASSET("Nuvio-1.7.0-android-lite-armv7.apk", "7777777777777777777777777777777777777777777777777777777777777777") ","
    ASSET("Nuvio-1.7.0-android-lite-arm64.apk", "6464646464646464646464646464646464646464646464646464646464646464") ","
    ASSET("Nuvio-1.7.0-tpk-arm.so", "eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee") "]}";
  CONFERE(acharApk(rel, url, sizeof url, hash, sizeof hash), "matching release asset found");
  CONFERE(!strcmp(url, "https://github.com/kurtramos/nuvio-native-legacy/releases/download/v1/" EXPECTED_APK), "url certa: [%s]", url);
  CONFERE(!strcmp(hash, EXPECTED_HASH), "digest do MESMO anexo: [%s]", hash);
  CONFERE(!acharApk("{\"assets\":[" ASSET("Nuvio-1-android-debug.apk", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa") "," ASSET("Nuvio-1-android-preview.1.apk", "bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb") "]}",
                    url, sizeof url, hash, sizeof hash), "debug e preview nao casam");
  CONFERE(url[0] == 0 && hash[0] == 0, "e saem vazios");
  CONFERE(!acharApk("{\"assets\":[{\"browser_download_url\":\"https://github.com/kurtramos/nuvio-native-legacy/releases/download/v1/" EXPECTED_APK "\"}]}",
                    url, sizeof url, hash, sizeof hash), "sem digest nao casa");
  CONFERE(!acharApk("{\"assets\":[{\"digest\":\"sha256:" EXPECTED_HASH "\",\"browser_download_url\":\"https://evil.example/" EXPECTED_APK "\"}]}",
                    url, sizeof url, hash, sizeof hash), "fora do repositorio nao casa");
  // F89: o digest tem de ser DO PROPRIO ANEXO — um .apk sem digest atras de um
  // anexo com digest nao pode herdar o do vizinho.
  CONFERE(!acharApk("{\"assets\":[{\"digest\":\"sha256:" EXPECTED_HASH "\",\"browser_download_url\":\"https://github.com/kurtramos/nuvio-native-legacy/releases/download/v1/x.wgt\"},"
                    "{\"browser_download_url\":\"https://github.com/kurtramos/nuvio-native-legacy/releases/download/v1/" EXPECTED_APK "\"}]}",
                    url, sizeof url, hash, sizeof hash), "apk sem digest proprio nao herda o do vizinho");
  CONFERE(url[0] == 0 && hash[0] == 0, "e saem vazios");
#ifdef NV_APK_LITE
  CONFERE(!acharApk("{\"assets\":[" ASSET("Nuvio-1.7.0-android.apk", "dddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddddd") ","
                    ASSET("Nuvio-1.7.0-android-lite.apk", "ffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffffff") "]}",
                    url, sizeof url, hash, sizeof hash), "Lite never falls back to universal APKs");
#endif
  CONFERE(!acharApk("{\"assets\":[]}", url, sizeof url, hash, sizeof hash), "sem anexo devolve 0");
  printf(falhas ? "atualizacao_android: %d FALHA(S)\n" : "atualizacao_android: ok\n", falhas);
  return falhas != 0;
}
