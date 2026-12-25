// Interface defaults to 100%; migrate legacy/v1 85% defaults and preserve v2+ choices.
#include "../src/ajustes.c"
#include "nvtmp.h"
#include <assert.h>
#include <unistd.h>

static void escreve(const char *dir, const char *linha) {
  char p[1200]; FILE *f;
  snprintf(p, sizeof p, "%s/ajustes.txt", dir);
  f = fopen(p, "w"); assert(f); fputs(linha, f);
  if (strstr(linha, "tamanhoAjustesLocal"))
    fputs("escalaTextoLocal 2\nescalaTextoVersaoLocal 2\n", f);
  fclose(f);
}
static void apaga_marca(const char *dir) {
  char p[1200];
  snprintf(p, sizeof p, "%s/ajustesescala-203.txt", dir); unlink(p);
  snprintf(p, sizeof p, "%s/ajustesescala-205.txt", dir); unlink(p);
}
int main(void) {
  char dir[1024];
  snprintf(dir, sizeof dir, "%s/nuvio-escala-XXXXXX", nvt_dir());
  assert(mkdtemp(dir));
  setenv("NUVIO_DADOS", dir, 1); dados_iniciar(dir);
  assert(valorPadrao[AJ_TAMANHO_AJUSTES] == 2);
  assert(valorPadrao[AJ_ESCALA_TEXTO] == 2);
  ajustes_dir(dir);
  assert(ajustes_escala_texto() == 1.0f);                      // fresh interface: 100%
  assert(gfx_escala_txt() == 1.0f && gfx_escala_ui() == 1.0f);
  assert(somenteDesteAparelho(AJ_ESCALA_TEXTO));
  for (int v = -1; v <= 6; v++) {
    static const float scales[] = { 1.f, .85f, .9f, 1.f, 1.1f, 1.2f, 1.3f, 1.f };
    valor[AJ_ESCALA_TEXTO] = v;
    assert(ajustes_escala_texto() == scales[v + 1]);
  }
  // Legacy unversioned 100% is never downgraded to 85%.
  escreve(dir, "escalaTextoLocal 2\nvidroOpacLocal 1\n"); ajustes_dir(dir);
  assert(ajustes_escala_texto() == 1.0f);
  ajustes_dir(dir); assert(ajustes_escala_texto() == 1.0f);
  // v1 (85%-default) and unversioned 85% migrate once to 100% and persist as v2.
  escreve(dir, "escalaTextoLocal 0\nescalaTextoVersaoLocal 1\n"); ajustes_dir(dir);
  assert(ajustes_escala_texto() == 1.0f);
  ajustes_dir(dir); assert(ajustes_escala_texto() == 1.0f);
  for (int v = 0; v < 6; v++) {
    assert(definirValorDireto(AJ_ESCALA_TEXTO, v));
    assert(gravar());
    ajustes_dir(dir); assert(valor[AJ_ESCALA_TEXTO] == v);     // saved v2 choices, including explicit 85%
  }
  for (int v = -1; v <= 6; v++) {
    char linha[64];
    snprintf(linha, sizeof linha, "escalaTextoLocal %d\n", v);
    escreve(dir, linha); ajustes_dir(dir);
    assert(valor[AJ_ESCALA_TEXTO] == (v >= 1 && v < 6 ? v : 2));
    ajustes_dir(dir);
    assert(valor[AJ_ESCALA_TEXTO] == (v >= 1 && v < 6 ? v : 2));
  }
  // Key order does not matter for v2 explicit choices (including 85%) or v1 100%.
  escreve(dir, "escalaTextoVersaoLocal 2\nescalaTextoLocal 0\n"); ajustes_dir(dir);
  assert(ajustes_escala_texto() == .85f);
  escreve(dir, "escalaTextoLocal 0\nescalaTextoVersaoLocal 2\n"); ajustes_dir(dir);
  assert(ajustes_escala_texto() == .85f);
  escreve(dir, "escalaTextoVersaoLocal 1\nescalaTextoLocal 2\n"); ajustes_dir(dir);
  assert(ajustes_escala_texto() == 1.f);
  escreve(dir, "escalaTextoLocal 2\nescalaTextoVersaoLocal 1\n"); ajustes_dir(dir);
  assert(ajustes_escala_texto() == 1.f);
  char *merged = NULL;
  const char *blob = "{\"escalaTextoLocal\":4,\"escala_texto_local\":5}";
  ajustes_aplicar_blob(blob); assert(ajustes_escala_texto() == 1.f);
  assert(ajustes_mesclar_blob(blob, &merged) > 0 && merged);
  assert(strstr(merged, "c_settings_v1") && strstr(merged, "c_devices_v1"));
  assert(ajustes_escala_texto() == 1.f);
  free(merged);
  escreve(dir, ""); ajustes_dir(dir);
  assert(ajustes_escala_texto() == 1.0f);                      // absent key resets stale state to 100%
  char path[1200]; snprintf(path, sizeof path, "%s/ajustes.txt", dir);
<<<<<<< 2a6f33c22
  unlink(path); ajustes_dir(dir); assert(ajustes_escala_texto() == .85f);
  // Wait for add-ons: the old default (5 s) becomes Instant once; other times and a 5 s
  // chosen afterwards stay.
  escreve(dir, "fonteEsperaLocal 2\n"); ajustes_dir(dir); assert(ajustes_fonte_prazo_ms() == 0);
  escreve(dir, "fonteEsperaLocal 3\n"); ajustes_dir(dir); assert(ajustes_fonte_prazo_ms() == 8000);
  escreve(dir, "fonteEsperaLocal 6\n"); ajustes_dir(dir); assert(ajustes_fonte_prazo_ms() == -1);
  escreve(dir, "fonteEsperaVersaoLocal 1\nfonteEsperaLocal 2\n"); ajustes_dir(dir); assert(ajustes_fonte_prazo_ms() == 5000);
  // Leaving a LegacyTube video: the old default (Stop) becomes Mini player once; the
  // other values and a Stop chosen afterwards stay.
  escreve(dir, "sairLegacyTubeLocal 3\n"); ajustes_dir(dir); assert(ajustes_sair_lt() == 0);
  escreve(dir, "sairLegacyTubeLocal 1\n"); ajustes_dir(dir); assert(ajustes_sair_lt() == 1);
  escreve(dir, "sairLegacyTubeVersaoLocal 1\nsairLegacyTubeLocal 3\n"); ajustes_dir(dir); assert(ajustes_sair_lt() == 3);
  // Settings-size assertions below require an explicit 100% text baseline.
  assert(definirValorDireto(AJ_ESCALA_TEXTO, 2));
||||||| 20df29935
  unlink(path); ajustes_dir(dir); assert(ajustes_escala_texto() == .85f);
  // Settings-size assertions below require an explicit 100% text baseline.
  assert(definirValorDireto(AJ_ESCALA_TEXTO, 2));
=======
  unlink(path); ajustes_dir(dir); assert(ajustes_escala_texto() == 1.0f);
  // Fresh default is already 100% text x 100% Settings.
>>>>>>> 57f88419e50d93cb6e81c7f089368106c24a639a
  assert(ajustes_tamanho_ajustes() == 1.0f);
  for (int v = -1; v <= 3; v++) {
    static const float escalas[] = { 1.0f, 0.8f, 0.9f, 1.0f, 1.0f };
    valor[AJ_TAMANHO_AJUSTES] = v;
    assert(ajustes_tamanho_ajustes() == escalas[v + 1]);
  }
  apaga_marca(dir);
  escreve(dir, "tamanhoAjustesLocal 1\n"); ajustes_dir(dir);
  assert(valor[AJ_TAMANHO_AJUSTES] == 2);                       // pre-2.0.3 default
  for (int v = 0; v < 3; v++) {
    valor[AJ_TAMANHO_AJUSTES] = v; assert(gravar());
    ajustes_dir(dir); assert(valor[AJ_TAMANHO_AJUSTES] == v);   // choices after migration
  }
  apaga_marca(dir);
  assert(dados_gravar("ajustesescala-203.txt", "1\n"));
  escreve(dir, "tamanhoAjustesLocal 0\n"); ajustes_dir(dir);
  assert(valor[AJ_TAMANHO_AJUSTES] == 2);                       // 2.0.3 factory default
  ajustes_dir(dir); assert(valor[AJ_TAMANHO_AJUSTES] == 2);      // persisted
  apaga_marca(dir);
  assert(dados_gravar("ajustesescala-203.txt", "1\n"));
  escreve(dir, "tamanhoAjustesLocal 1\n"); ajustes_dir(dir);
  assert(valor[AJ_TAMANHO_AJUSTES] == 1);                       // explicit 90% after 2.0.3
  apaga_marca(dir); escreve(dir, "tamanhoAjustesLocal 0\n"); ajustes_dir(dir);
  assert(valor[AJ_TAMANHO_AJUSTES] == 2);                       // unmarked 80%
  apaga_marca(dir); escreve(dir, "tamanhoAjustesLocal 2\n"); ajustes_dir(dir);
  assert(valor[AJ_TAMANHO_AJUSTES] == 2);                       // explicit 100%
  printf("ajustes_escala_migra: ok\n");
  return 0;
}
