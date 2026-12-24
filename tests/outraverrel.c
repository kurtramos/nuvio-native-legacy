// A parte pura das outras versoes do Nuvio (src/outraverrel.c): qual arquivo da
// lista do GitHub serve, o que mudou, e o que a linha dos Ajustes oferece. As
// listas daqui imitam as dos dois repositorios, com tudo que ja veio torto nelas.
#include "../src/outraverrel.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int falhas;
#define CHECA(x) do { if (!(x)) { printf("FALHOU linha %d: %s\n", __LINE__, #x); falhas++; } } while (0)

// --- a lista de mentira ---------------------------------------------------------
static char js[400000];
static size_t nj;
static int primeiro;
static void mais(const char *f, ...) {
  va_list a;
  int n;
  va_start(a, f);
  n = vsnprintf(js + nj, sizeof js - nj, f, a);
  va_end(a);
  if (n < 0 || (size_t)n >= sizeof js - nj) { printf("lista de teste grande demais\n"); exit(2); }
  nj += (size_t)n;
}
static void lista(void) { nj = 0; js[0] = 0; mais("["); primeiro = 1; }
static const char *fim(void) { mais("]"); return js; }
// Os campos na ordem do GitHub: o autor (com o mesmo nome de campo que a release) vem antes.
static int temAnexo;
static void rel(const char *tag, const char *nome, int rascunho, int teste, const char *quando) {
  mais("%s{\"url\":\"https://api.github.com/x\",\"id\":1,\"author\":{\"login\":\"x\",\"id\":2,\"name\":\"autor\",\"draft\":false,\"prerelease\":false},"
       "\"tag_name\":\"%s\",\"target_commitish\":\"master\",\"name\":%s%s%s,\"draft\":%s,\"prerelease\":%s,\"created_at\":\"2026-01-01T00:00:00Z\","
       "\"published_at\":\"%s\",\"assets\":[", primeiro ? "" : ",", tag, nome ? "\"" : "", nome ? nome : "null", nome ? "\"" : "",
       rascunho ? "true" : "false", teste ? "true" : "false", quando);
  primeiro = 0; temAnexo = 0;
}
static void anexoCru(const char *url, const char *digest, const char *estado, const char *tam, const char *quando) {
  mais("%s{\"url\":\"https://api.github.com/a\",\"id\":3,\"name\":\"n.apk\",\"label\":null,\"uploader\":{\"login\":\"x\",\"size\":7},"
       "\"content_type\":\"application/octet-stream\",\"state\":\"%s\"%s%s,\"digest\":%s%s%s,\"download_count\":5,\"created_at\":\"2026-01-01T00:00:00Z\","
       "\"updated_at\":\"%s\",\"browser_download_url\":\"%s\"}", temAnexo ? "," : "", estado, tam ? ",\"size\":" : "", tam ? tam : "",
       digest ? "\"" : "", digest ? digest : "null", digest ? "\"" : "", quando, url);
  temAnexo = 1;
}
#define IQUI "https://github.com/iqui27/nuvio-native-legacy/releases/download/"
#define NAMER "https://github.com/Namer03/NuvioLN-prebuilds/releases/download/"
#define ESTE  "c3c967d4fac138de15126da01ea3ae43b52e6aa23106e336c2acc607ae0f2add"
static char hx[6][72];   // seis sha256 diferentes, com o "sha256:" na frente
static void anexo(const char *url, int h) { anexoCru(url, hx[h], "uploaded", "67967288", "2026-12-01T10:00:00Z"); }
static void corpo(const char *md) { mais("],\"body\":%s%s%s}", md ? "\"" : "", md ? md : "null", md ? "\"" : ""); }
static OvRel r;
static int escolha(int fonte) { return ov_escolher(fonte, fim(), &r); }
static int um(int fonte, const char *url, const char *digest, const char *estado, const char *tam) {
  lista(); rel("v9", "v9", 0, 0, "2026-12-01T10:00:00Z"); anexoCru(url, digest, estado, tam, "2026-12-01T10:00:00Z"); corpo("x");
  return escolha(fonte);
}

static void escolher(void) {
  // A release mais nova do original so tem os pacotes da Samsung: vale a anterior.
  lista();
  rel("v2.1.0", "Nuvio 2.1.0", 0, 0, "2026-12-21T10:00:00Z"); anexo(IQUI "v2.1.0/Nuvio-2.1.0.wgt", 0); anexo(IQUI "v2.1.0/NuvioTpk60.tpk", 1); corpo("so Samsung");
  rel("v2.0.8", "Nuvio 2.0.8", 0, 0, "2026-11-01T10:00:00Z");
  anexo(IQUI "v2.0.8/Nuvio-2.0.8-android-lite-arm64.apk", 2); anexo(IQUI "v2.0.8/Nuvio-2.0.8-android.apk", 3); anexo(IQUI "v2.0.8/Nuvio-2.0.8.ipk", 4); corpo("tudo");
  rel("v2.0.7", "Nuvio 2.0.7", 0, 0, "2026-10-01T10:00:00Z"); anexo(IQUI "v2.0.7/Nuvio-2.0.7-android.apk", 5); corpo("antes");
  CHECA(escolha(OV_ESTAVEL) == 1);
  CHECA(!strcmp(r.versao, "2.0.8") && !strcmp(r.url, IQUI "v2.0.8/Nuvio-2.0.8-android.apk"));
  CHECA(!strcmp(r.hash, hx[3] + 7) && r.bytes == 67967288LL && r.ms == 1796119200000LL);
  CHECA(r.nIrmaos == 2 && !strcmp(r.irmaos[0], hx[2] + 7) && !strcmp(r.irmaos[1], hx[3] + 7));
  // A mesma lista, para o outro app, nao serve: outro repositorio e outro nome de arquivo.
  CHECA(ov_escolher(OV_NAMER, js, &r) == 0 && !r.versao[0]);

  // O Namer: a versao vem do nome do arquivo, nao da tag, e a mais ALTA ganha da mais recente.
  lista();
  rel("prebuild-7", "Prebuild", 0, 0, "2026-12-20T10:00:00Z"); anexo(NAMER "prebuild-7/Nuvio-2.0.7-android-debug.apk", 0); corpo(NULL);
  rel("v2.0.10", NULL, 0, 0, "2026-12-01T10:00:00Z"); anexo(NAMER "v2.0.10/Nuvio-2.0.10-android-debug.apk", 1); corpo("x");
  rel("v2.0.9", NULL, 0, 0, "2026-12-02T10:00:00Z"); anexo(NAMER "v2.0.9/Nuvio-2.0.9-android-debug.apk", 2); corpo("x");
  CHECA(escolha(OV_NAMER) == 1 && !strcmp(r.versao, "2.0.10") && !strcmp(r.hash, hx[1] + 7));

  // A mesma versao em duas releases: o arquivo que subiu por ultimo, em qualquer ordem.
  for (int k = 0; k < 2; k++) {
    lista();
    for (int j = 0; j < 2; j++) {
      int velho = j == k;
      rel(velho ? "a" : "b", "x", 0, 0, "2026-12-01T10:00:00Z");
      anexoCru(velho ? NAMER "a/Nuvio-2.0.9-android-debug.apk" : NAMER "b/Nuvio-2.0.9-android-debug.apk", hx[velho ? 0 : 1], "uploaded", "10",
               velho ? "2026-12-01T10:00:00Z" : "2026-12-03T10:00:00Z");
      corpo("x");
    }
    CHECA(escolha(OV_NAMER) == 1 && !strcmp(r.hash, hx[1] + 7));
  }

  // Rascunho e teste ficam de fora, diga o texto da release o que disser.
  lista();
  rel("v3.0.0", "x", 1, 0, "2026-12-22T10:00:00Z"); anexo(IQUI "v3.0.0/Nuvio-3.0.0-android.apk", 0); corpo("\\\"draft\\\":false,\\\"prerelease\\\":false");
  rel("v2.9.0", "x", 0, 1, "2026-12-22T10:00:00Z"); anexo(IQUI "v2.9.0/Nuvio-2.9.0-android.apk", 1); corpo("\\\"prerelease\\\": false");
  rel("v2.0.8", "x", 0, 0, "2026-11-01T10:00:00Z"); anexo(IQUI "v2.0.8/Nuvio-2.0.8-android.apk", 2); corpo("x");
  CHECA(escolha(OV_ESTAVEL) == 1 && !strcmp(r.versao, "2.0.8"));
  // Sem o campo, na duvida, tambem.
  CHECA(ov_escolher(OV_ESTAVEL, "[{\"tag_name\":\"v3\",\"prerelease\":false,\"assets\":[{\"browser_download_url\":\"" IQUI "v3/Nuvio-3.0-android.apk\",\"size\":9,"
                    "\"digest\":\"sha256:" ESTE "\"}]}]", &r) == 0);

  // O arquivo tem de ser deste repositorio, inteiro no ar, com hash e tamanho, e ter uma versao no nome.
  CHECA(um(OV_ESTAVEL, IQUI "v9/Nuvio-9.0-android.apk", hx[0], "uploaded", "12") == 1 && r.bytes == 12 && !strcmp(r.versao, "9.0"));
  CHECA(um(OV_ESTAVEL, "https://github.com/outro/nuvio-native-legacy/releases/download/v9/Nuvio-9.0-android.apk", hx[0], "uploaded", "12") == 0);
  CHECA(um(OV_ESTAVEL, "http://github.com/iqui27/nuvio-native-legacy/releases/download/v9/Nuvio-9.0-android.apk", hx[0], "uploaded", "12") == 0);
  CHECA(um(OV_ESTAVEL, IQUI "v9/Nuvio-9.0-android.apk", hx[0], "open", "12") == 0);
  CHECA(um(OV_ESTAVEL, IQUI "v9/Nuvio-9.0-android.apk", NULL, "uploaded", "12") == 0);
  CHECA(um(OV_ESTAVEL, IQUI "v9/Nuvio-9.0-android.apk", "sha256:c3c967", "uploaded", "12") == 0);
  CHECA(um(OV_ESTAVEL, IQUI "v9/Nuvio-9.0-android.apk", "sha512:" ESTE, "uploaded", "12") == 0);
  CHECA(um(OV_ESTAVEL, IQUI "v9/Nuvio-9.0-android.apk", "sha256:" ESTE "0", "uploaded", "12") == 0);
  CHECA(um(OV_ESTAVEL, IQUI "v9/Nuvio-9.0-android.apk", "sha256:C3C967D4FAC138DE15126DA01EA3AE43B52E6AA23106E336C2ACC607AE0F2ADD", "uploaded", "12") == 1 && !strcmp(r.hash, ESTE));
  CHECA(um(OV_ESTAVEL, IQUI "v9/Nuvio-9.0-android.apk", hx[0], "uploaded", NULL) == 0);
  CHECA(um(OV_ESTAVEL, IQUI "v9/Nuvio-9.0-android.apk", hx[0], "uploaded", "0") == 0);
  CHECA(um(OV_ESTAVEL, IQUI "v9/Nuvio-9-android.apk", hx[0], "uploaded", "12") == 0);
  CHECA(um(OV_ESTAVEL, IQUI "v9/Nuvio-9.-android.apk", hx[0], "uploaded", "12") == 0);
  CHECA(um(OV_ESTAVEL, IQUI "v9/Nuvio-..%%2F9.0-android.apk", hx[0], "uploaded", "12") == 0);
  CHECA(um(OV_ESTAVEL, IQUI "v9/Nuvio-9.0-android-lite-arm64.apk", hx[0], "uploaded", "12") == 0);
  CHECA(um(OV_NAMER, NAMER "v9/Nuvio-9.0-android.apk", hx[0], "uploaded", "12") == 0);
  CHECA(um(OV_NAMER, NAMER "v9/Nuvio-9.0-android-debug.apk", hx[0], "uploaded", "12") == 1);

  // Muitos APKs na mesma release: a conta dos irmaos para no limite.
  lista(); rel("v9", "v9", 0, 0, "2026-12-01T10:00:00Z");
  for (int k = 0; k < OV_APKS_MAX + 4; k++) anexo(k == OV_APKS_MAX + 2 ? IQUI "v9/Nuvio-9.0-android.apk" : IQUI "v9/Nuvio-9.0-android-lite.apk", k % 6);
  corpo("x");
  CHECA(escolha(OV_ESTAVEL) == 1 && r.nIrmaos == OV_APKS_MAX);

  // O que nao e a lista: nada se conclui dela.
  CHECA(ov_escolher(OV_ESTAVEL, NULL, &r) == -1 && ov_escolher(OV_ESTAVEL, "", &r) == -1);
  CHECA(ov_escolher(OV_ESTAVEL, "{\"message\":\"API rate limit exceeded\",\"documentation_url\":\"x\"}", &r) == -1);
  CHECA(ov_escolher(OV_ESTAVEL, "<html>Unicorn!</html>", &r) == -1);
  CHECA(ov_escolher(OV_ESTAVEL, "[]", &r) == 0 && ov_escolher(OV_ESTAVEL, " [ ]\n", &r) == 0);
  CHECA(ov_escolher(OV_ESTAVEL, js, NULL) == -1);
  // Cortada em qualquer ponto, nao e lista: nem erro de leitura, nem versao pela metade.
  { size_t n = strlen(js), i;
    char *c = malloc(n + 1);
    int ruim = 0;
    for (i = 0; c && i < n; i++) { memcpy(c, js, i); c[i] = 0; if (ov_escolher(OV_ESTAVEL, c, &r) != -1 || r.versao[0]) ruim++; }
    CHECA(c && !ruim);
    free(c); }
}

static void versoes(void) {
  CHECA(ov_mais_nova("2.0.8", "2.0.7") && !ov_mais_nova("2.0.7", "2.0.8") && !ov_mais_nova("2.0.8", "2.0.8"));
  CHECA(ov_mais_nova("2.0.10", "2.0.9") && ov_mais_nova("2.1", "2.0.99") && !ov_mais_nova("2.0", "2.0.0") && ov_mais_nova("2.0.1", "2.0"));
  CHECA(!ov_mais_nova("2.0.7-test2", "2.0.7") && ov_mais_nova("2.0.8", "2.0.7-test2") && ov_mais_nova("1.0", "") && !ov_mais_nova("", "1.0"));
  CHECA(!ov_mais_nova(NULL, NULL) && ov_mais_nova("1.0", NULL) && !ov_mais_nova("999999999999999999999.0", "999999999999999999998.0"));
}

static void instalado(void) {
  OvInst i;
  OvRel p;
  char cert[65], campo[8];
  int outra;
  CHECA(ov_campo("a\tb\tc", 0, campo, sizeof campo) && !strcmp(campo, "a") && ov_campo("a\tb\tc", 2, campo, sizeof campo) && !strcmp(campo, "c"));
  CHECA(!ov_campo("a\t\tc", 1, campo, sizeof campo) && !campo[0] && !ov_campo("a\tb", 2, campo, sizeof campo) && !ov_campo("12345678", 0, campo, sizeof campo));

  memset(&i, 0, sizeof i); memset(&p, 0, sizeof p);
  ov_ler_instalado(NULL, &i); CHECA(!i.instalado);
  ov_ler_instalado("", &i); CHECA(!i.instalado && !i.versao[0]);
  CHECA(ov_acao(OV_NAMER, &i, &p, &outra) == OVA_NADA);
  strcpy(p.versao, "2.0.9"); strcpy(p.irmaos[0], "aa"); strcpy(p.irmaos[1], "bb"); p.nIrmaos = 2;
  CHECA(ov_acao(OV_NAMER, &i, &p, &outra) == OVA_INSTALAR && !outra);
  ov_ler_instalado("2.0.9-strictdebug\tc1\t100\t/data/app/x/base.apk", &i);
  CHECA(i.instalado && !strcmp(i.versao, "2.0.9") && !strcmp(i.cert, "c1") && i.ms == 100 && !strcmp(i.arquivo, "/data/app/x/base.apk") && !i.hash[0]);
  // Sem o hash do instalado, o mesmo numero conta como em dia.
  CHECA(ov_acao(OV_NAMER, &i, &p, &outra) == OVA_ABRIR && !outra);
  strcpy(i.hash, "bb"); CHECA(ov_acao(OV_NAMER, &i, &p, &outra) == OVA_ABRIR && !outra);
  strcpy(i.hash, "zz"); CHECA(ov_acao(OV_NAMER, &i, &p, &outra) == OVA_ATUALIZAR && outra);
  // A mesma instalacao guarda o hash; outra (por cima, ou outro app no lugar) perde.
  ov_ler_instalado("2.0.9-strictdebug\tc1\t100\t/data/app/x/base.apk", &i); CHECA(!strcmp(i.hash, "zz"));
  ov_ler_instalado("2.0.9-strictdebug\tc1\t200\t/data/app/x/base.apk", &i); CHECA(!i.hash[0]);
  strcpy(i.hash, "zz"); ov_ler_instalado("2.0.9-strictdebug\tc2\t200\t/data/app/x/base.apk", &i); CHECA(!i.hash[0]);
  strcpy(i.hash, "zz"); ov_ler_instalado("2.0.9-strictdebug\tc2\t200\t/data/app/y/base.apk", &i); CHECA(!i.hash[0]);
  ov_ler_instalado("2.0.8\tc1\t1\t/x", &i); CHECA(ov_acao(OV_NAMER, &i, &p, &outra) == OVA_ATUALIZAR && !outra);
  strcpy(i.hash, "aa"); CHECA(ov_acao(OV_NAMER, &i, &p, &outra) == OVA_ABRIR);   // o arquivo e o da pagina, diga o que disser o numero
  strcpy(i.hash, "zz"); CHECA(ov_acao(OV_NAMER, &i, &p, &outra) == OVA_ATUALIZAR && !outra);
  ov_ler_instalado("2.1.0\tc1\t1\t/x", &i); strcpy(i.hash, "zz"); CHECA(ov_acao(OV_NAMER, &i, &p, &outra) == OVA_ABRIR && !outra);   // nunca volta atras
  // Os betas do Legacy+ ate a 2.0.9.38 usavam o ID do prebuild: nao sao dele, mesmo sem ler o arquivo.
  { static const struct { const char *v; int quer; } B[] = { { "2.0.9.1", OVA_TROCAR }, { "2.0.9.27", OVA_TROCAR }, { "2.0.9.37", OVA_TROCAR }, { "2.0.9.38", OVA_TROCAR },
      { "2.0.9.39", OVA_ABRIR }, { "2.0.9.104", OVA_ABRIR }, { "2.0.9.0", OVA_ABRIR }, { "2.0.90.1", OVA_ABRIR }, { "2.0.915", OVA_ABRIR }, { "2.0.8.37", OVA_ATUALIZAR }, { "12.0.9.37", OVA_ABRIR } };
    size_t k;
    char d[80];
    for (k = 0; k < sizeof B / sizeof *B; k++) {
      snprintf(d, sizeof d, "%s-strictdebug\tc1\t%d\t/x", B[k].v, 50 + (int)k); ov_ler_instalado(d, &i);
      CHECA(!strcmp(i.versao, B[k].v) && !i.hash[0]);
      if (ov_acao(OV_NAMER, &i, &p, &outra) != B[k].quer || outra) { printf("FALHOU: %s no lugar do prebuild\n", B[k].v); falhas++; }
      CHECA(ov_acao(OV_ESTAVEL, &i, &p, &outra) == (B[k].quer == OVA_ATUALIZAR ? OVA_ATUALIZAR : OVA_ABRIR));
    }
    ov_ler_instalado("2.0.9.37-strictdebug\tc1\t1\t/x", &i);
    strcpy(p.versao, "2.1.0"); CHECA(ov_acao(OV_NAMER, &i, &p, &outra) == OVA_TROCAR);   // e o que esta instalado, nao o numero da pagina, que diz de quem ele e
    strcpy(i.hash, "zz"); CHECA(ov_acao(OV_NAMER, &i, &p, &outra) == OVA_TROCAR && !outra);
    strcpy(i.hash, "bb"); CHECA(ov_acao(OV_NAMER, &i, &p, &outra) == OVA_ABRIR);         // a menos que o arquivo seja o da pagina
  }
  memset(&p, 0, sizeof p); CHECA(ov_acao(OV_NAMER, &i, &p, &outra) == OVA_ABRIR);
  ov_ler_instalado("?\t\t1\t", &i); CHECA(i.instalado && i.versao[0] && !i.cert[0] && !i.arquivo[0]);
  ov_ler_instalado("", &i); CHECA(!i.instalado && !i.hash[0]);

  CHECA(ov_apk_certo(OV_ESTAVEL, "space.nuvio.nativelegacy\t2.0.8\t" ESTE, cert) && !strcmp(cert, ESTE));
  CHECA(!ov_apk_certo(OV_ESTAVEL, "space.nuvio.nativelegacy\t2.0.8\t" "d3c967d4fac138de15126da01ea3ae43b52e6aa23106e336c2acc607ae0f2add", cert));
  CHECA(!ov_apk_certo(OV_ESTAVEL, "space.nuvio.nativelegacy.strictdebug\t2.0.8\t" ESTE, cert));
  CHECA(!ov_apk_certo(OV_ESTAVEL, "space.nuvio.nativelegacy\t2.0.8\t", cert) && !ov_apk_certo(OV_ESTAVEL, "", cert) && !ov_apk_certo(OV_ESTAVEL, NULL, cert));
  CHECA(ov_apk_certo(OV_NAMER, "space.nuvio.nativelegacy.strictdebug\t2.0.9\t" ESTE, cert));
  CHECA(!ov_apk_certo(OV_NAMER, "space.nuvio.legacyplus\t2.0.9\t" ESTE, cert) && !ov_apk_certo(OV_NAMER, "space.nuvio.nativelegacy.strictdebug\t2.0.9\tc1", cert));
  // As linhas sao outros dois apps: nunca este.
  for (int k = 0; k < OV_N; k++) CHECA(strcmp(ov_fonte(k)->pacote, "space.nuvio.legacyplus") && strstr(ov_fonte(k)->lista, "https://api.github.com/repos/") == ov_fonte(k)->lista);
  CHECA(ov_fonte(-1) == ov_fonte(0) && ov_fonte(OV_N) == ov_fonte(0));
}

// --- o que mudou ------------------------------------------------------------------
static char lg[OV_LOG_MAX];
static const char *linhaN(int n) {     // a linha n do log, com o tipo na frente em digito
  static char b[4096];
  const char *p = lg, *f;
  while (n-- > 0 && p) { p = strchr(p, '\n'); if (p) p++; }
  if (!p || !*p) return "";
  f = strchr(p, '\n');
  snprintf(b, sizeof b, "%d%.*s", p[0], (int)(f - p - 1), p + 1);
  return b;
}
static int quantas(int tipo) { int n = 0; for (const char *p = lg; p && *p; p = strchr(p, '\n') ? strchr(p, '\n') + 1 : NULL) n += *p == tipo; return n; }

static void mudancas(void) {
  size_t n;
  lista();
  rel("v2.1.0", "Nuvio 2.1.0", 0, 0, "2026-12-21T10:00:00Z"); anexo(IQUI "v2.1.0/Nuvio-2.1.0.wgt", 0);
  corpo("# Nuvio 2.1.0\\r\\n\\r\\nTexto com **negrito**, `codigo`, [um link](https://x.y/z) e 2 * 3.\\r\\n\\r\\n## Novidades \\ud83d\\ude80\\r\\n- Um\\r\\n  - Dentro\\r\\n* Dois &amp; tr\\u00eas\\r\\n"
        "\\r\\n## Tabela\\r\\n| a | b |\\r\\n|---|---|\\r\\n\\r\\n## Commits\\r\\n- abc123 fora\\r\\n### Dentro dos commits\\r\\n- fora tambem\\r\\n## Corre\\u00e7\\u00f5es\\r\\n- Tr\\u00eas\\r\\n"
        "```\\r\\ncodigo solto\\r\\n```\\r\\n![imagem](https://x/y.png)\\r\\n<img src=\\\"x\\\">\\r\\n---\\r\\n#618 #592\\r\\n**Full Changelog**: https://github.com/a/b/compare/v1...v2\\r\\n");
  rel("v2.0.8", NULL, 0, 0, "2026-11-01T10:00:00Z"); anexo(IQUI "v2.0.8/Nuvio-2.0.8-android.apk", 3); corpo(NULL);
  rel("v3", "Rascunho", 1, 0, "2026-12-30T10:00:00Z"); corpo("- nunca");
  n = ov_log(OV_ESTAVEL, fim(), lg, sizeof lg);
  CHECA(n == strlen(lg) && n && lg[n - 1] == '\n');
  CHECA(!strcmp(linhaN(0), "101797847200000\tNuvio 2.1.0"));
  CHECA(!strcmp(linhaN(1), "5Texto com negrito, codigo, um link e 2 * 3."));
  CHECA(!strcmp(linhaN(2), "2Novidades"));
  CHECA(!strcmp(linhaN(3), "3Um") && !strcmp(linhaN(4), "4Dentro") && !strcmp(linhaN(5), "3Dois & tr\xc3\xaas"));
  CHECA(!strcmp(linhaN(6), "2Corre\xc3\xa7\xc3\xb5""es") && !strcmp(linhaN(7), "3Tr\xc3\xaas") && !strcmp(linhaN(8), "5#618 #592"));
  CHECA(!strcmp(linhaN(9), "111793527200000\tv2.0.8") && !linhaN(10)[0]);
  CHECA(!strstr(lg, "fora") && !strstr(lg, "codigo solto") && !strstr(lg, "Tabela") && !strstr(lg, "compare") && !strstr(lg, "nunca") && !strstr(lg, "http"));

  // Nada do texto da release passa por marcador de linha.
  lista(); rel("v9", "Nome\\u0001com \\u0002marca", 0, 0, "2026-12-01T10:00:00Z"); corpo("a\\u0001b\\u0002c\\n\\u0001101\\tfalsa\\n- \\u0003x"); ov_log(OV_ESTAVEL, fim(), lg, sizeof lg);
  CHECA(quantas(OV_L_VERSAO) == 1 && quantas(OV_L_SECAO) == 0 && quantas(OV_L_ITEM) == 1 && !strcmp(linhaN(0) + 15, "\tNome com marca"));

  // Um zero no texto encerra o daquela release; a seguinte sai inteira.
  lista(); rel("a", "Um", 0, 0, "2026-12-02T10:00:00Z"); corpo("- antes\\u0000- depois"); rel("b", "Outra", 0, 0, "2026-12-01T10:00:00Z"); corpo("- cabe"); ov_log(OV_ESTAVEL, fim(), lg, sizeof lg);
  CHECA(strstr(lg, "antes") && !strstr(lg, "depois") && strstr(lg, "Outra") && strstr(lg, "cabe"));

  // As seis mais novas, da mais nova para a mais antiga; a que se instala entra mesmo sendo a decima.
  lista();
  for (int k = 0; k < 10; k++) {
    char tag[16], url[200], quando[32];
    snprintf(tag, sizeof tag, "t%d", k);
    snprintf(quando, sizeof quando, "2026-%02d-01T10:00:00Z", k + 1);    // a lista vem da mais antiga para a mais nova
    rel(tag, tag, 0, 0, quando);
    snprintf(url, sizeof url, IQUI "%s/Nuvio-1.%d-android.apk", tag, k);
    if (k == 0) anexo(url, 0);
    corpo("- x");
  }
  ov_log(OV_ESTAVEL, fim(), lg, sizeof lg);
  CHECA(quantas(OV_L_VERSAO) == OV_LOG_RELEASES + 1 && quantas(OV_L_ITEM) == OV_LOG_RELEASES + 1);
  CHECA(!strcmp(strchr(linhaN(0), '\t'), "\tt9") && !strcmp(strchr(linhaN(10), '\t'), "\tt4") && !strcmp(strchr(linhaN(12), '\t'), "\tt0"));
  CHECA(linhaN(0)[1] == '0' && linhaN(12)[1] == '1');

  // Uma release enorme nao toma o lugar das outras, e nada passa do tamanho do destino.
  { char *g = malloc(200000);
    size_t k = 0;
    char pouco[600];
    if (!g) exit(2);
    while (k < 150000) k += (size_t)sprintf(g + k, "- linha \\u00e9 %zu\\n", k);
    lista(); rel("a", "Grande", 0, 0, "2026-12-02T10:00:00Z"); corpo(g); rel("b", "Pequena", 0, 0, "2026-12-01T10:00:00Z"); corpo("- cabe"); fim();
    n = ov_log(OV_ESTAVEL, js, lg, sizeof lg);
    CHECA(n < sizeof lg && n == strlen(lg) && strstr(lg, "Pequena") && strstr(lg, "cabe") && strstr(lg, "\x05\xe2\x80\xa6\n"));
    for (size_t tam = 0; tam < sizeof pouco; tam++) {
      memset(pouco, 'Z', sizeof pouco);
      n = ov_log(OV_ESTAVEL, js, tam ? pouco : NULL, tam);
      CHECA(tam ? n < tam && pouco[n] == 0 && (n + 1 >= sizeof pouco || pouco[tam] == 'Z') : n == 0);
    }
    free(g); }

  // Uma linha maior que o normal sai cortada numa letra inteira.
  { char *g = malloc(20000);
    size_t k = 0, i, ruim = 0;
    if (!g) exit(2);
    while (k < 9000) k += (size_t)sprintf(g + k, "\\u00e9\\u4e2d");
    lista(); rel("a", "x", 0, 0, "2026-12-02T10:00:00Z"); corpo(g);
    ov_log(OV_ESTAVEL, fim(), lg, sizeof lg);
    for (i = 0; lg[i]; i++) {              // UTF-8 inteiro do comeco ao fim
      unsigned char c = (unsigned char)lg[i];
      int q = c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
      if ((c & 0xC0) == 0x80) ruim++;
      while (q--) if (((unsigned char)lg[++i] & 0xC0) != 0x80) { ruim++; break; }
    }
    CHECA(!ruim && strlen(lg) > 1500);
    free(g); }

  CHECA(ov_log(OV_ESTAVEL, "{\"message\":\"x\"}", lg, sizeof lg) == 0 && !lg[0] && ov_log(OV_ESTAVEL, NULL, lg, sizeof lg) == 0);
  CHECA(ov_log(OV_ESTAVEL, "[]", lg, sizeof lg) == 0);
}

int main(int argc, char **argv) {
  for (int i = 0; i < 6; i++) { strcpy(hx[i], "sha256:"); memset(hx[i] + 7, 'a' + i, 64); hx[i][71] = 0; }
  // Com um arquivo de verdade (a resposta do GitHub guardada): mostra o que sairia dele.
  if (argc == 3) {
    static char g[4 << 20];
    FILE *f = fopen(argv[2], "rb");
    size_t n = f ? fread(g, 1, sizeof g - 1, f) : 0;
    g[n] = 0;
    if (f) fclose(f);
    printf("%d %s %s %lld\n", ov_escolher(atoi(argv[1]), g, &r), r.versao, r.url, r.bytes);
    return 0;
  }
  escolher();
  versoes();
  instalado();
  mudancas();
  if (falhas) { printf("outraverrel: %d falha(s)\n", falhas); return 1; }
  printf("outraverrel ok\n");
  return 0;
}
