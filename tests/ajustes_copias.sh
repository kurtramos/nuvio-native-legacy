#!/bin/bash
# A default that changed once stays changed: the per-profile file, this device's backup in the
# account and the LegaSync text, with the real code of src/ajustes.c. No screen, no account.
set -eu
cd "$(dirname "$0")/.."
dir=$(mktemp -d "${TMPDIR:-/tmp}/nuvio-ajcopias.XXXXXX")
trap 'rm -rf "$dir"' EXIT
python3 - "$dir/ajustes.inc" <<'PY'
import sys
def ler(p): return open(p, encoding='utf-8').read().replace('\r\n', '\n')
aj, dev = ler('src/ajustes.c'), ler('src/ajustes_device.inc')
def bloco(texto, assinatura):   # ate a chave que fecha na primeira coluna
    i = texto.index('\n' + assinatura) + 1
    return texto[i:texto.index('\n}\n', i) + 2]
def trecho(texto, ini, fim, desde=0):
    i = texto.index(ini, desde)
    return texto[i:texto.index(fim, i)]
partes = [trecho(aj, 'static const struct { const char *marca;', '\nvoid ajustes_dir('),
          bloco(aj, 'static void nomePerfil('), bloco(aj, 'static int perfilGravarVetor(int perfil, const int *v) {'),
          bloco(aj, 'static int perfilLerVetor(int perfil, int *v, char *tem) {'),
          bloco(aj, 'char *ajustes_legasync_texto('), bloco(aj, 'void ajustes_legasync_impressoes('),
          bloco(aj, 'int ajustes_legasync_aplicar('),
          bloco(dev, 'static const char *ajJsonSpace('), bloco(dev, 'static const char *ajJsonEnd('),
          bloco(dev, 'static int ajJsonNext('), bloco(dev, 'static int ajJsonGet(')]
# So a parte "values" das duas funcoes do aparelho; as listas e os arquivos tem os seus testes.
f = dev.index('static char *ajustesDeviceSnapshot(void) {')
partes.append(trecho(dev, 'static char *ajustesDeviceSnapshot(void) {', '  jsw_ci(&w, "c_provider_scope"', f) +
              '  jsw_obj_fim(&w); jsw_obj_fim(&w);\n  const char *s = jsw_texto_final(&w); char *out = s ? strdup(s) : NULL;\n  jsw_livre(&w); return out;\n}')
f = dev.index('static int ajustesDeviceAplicar(const char *json) {')
partes.append('static int aplicarValores(const char *dev, const char *end, int lsAj) {\n  const char *values, *ve, *v, *f; int changed = 0;\n' +
              trecho(dev, '  if (ajJsonGet(dev, end, "values", &values, &ve)) {', '    struct { const char *key; int *value;', f) + '  }\n  return changed;\n}')
open(sys.argv[1], 'w', encoding='utf-8').write('\n'.join(partes) + '\n')
PY
cc -std=gnu11 -O1 -g -Isrc -I"$dir" -Wall -Wno-unused-function -Wno-unused-variable \
  tests/ajustes_copias.c src/js.c src/jsw.c -lm -o "$dir/teste"
"$dir/teste"
