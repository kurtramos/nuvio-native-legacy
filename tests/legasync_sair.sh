#!/bin/bash
# Sair da conta com a LegaSync ligada, e outra pessoa entrar: src/legasync.c,
# src/legadrive.c, src/ytconta.c, src/contadona.c e src/contacache.c de verdade, e a limpeza
# dos Ajustes (src/ajustes.c), com disco, conta e Google dublados. Sem rede, sem SDL e sem
# OpenGL.
#
#   bash tests/legasync_sair.sh
set -eu
cd "$(dirname "$0")/.."
d="$(mktemp -d "${TMPDIR:-/tmp}/nuvio-legasync-sair.XXXXXX")"
trap 'rm -rf "$d"' EXIT
CC="${CC:-cc}"
LEGASYNC="${LEGASYNC:-src/legasync.c}"      # para provar que o teste ve um defeito antigo
LEGADRIVE="${LEGADRIVE:-src/legadrive.c}"
YTCONTA="${YTCONTA:-src/ytconta.c}"
CONTADONA="${CONTADONA:-src/contadona.c}"
AJUSTES="${AJUSTES:-src/ajustes.c}"
mkdir -p "$d/inc/SDL2" "$d/inc/GLES2" "$d/dados" "$d/dados2" "$d/dados3" "$d/dados4" "$d/dados5"
# O que os Ajustes tiram desta TV: ao sair da conta, e quando outra pessoa entra.
sed -n '/^static void sairLimpar(void) {/,/^}/p; /^static void outraLimpar(void) {/,/^}/p' "$AJUSTES" > "$d/inc/limpar.inc"
cat > "$d/inc/SDL2/SDL.h" <<'H'
#pragma once
typedef unsigned Uint32; typedef int Sint32; typedef unsigned char Uint8;
typedef union { int type; } SDL_Event;
Uint32 SDL_GetTicks(void);
H
printf '#pragma once\ntypedef unsigned Uint32; typedef unsigned char Uint8; typedef unsigned long long Uint64;\n' > "$d/inc/SDL2/SDL_stdinc.h"
cat > "$d/inc/GLES2/gl2.h" <<'H'
#pragma once
typedef unsigned GLuint, GLenum; typedef int GLint, GLsizei; typedef float GLfloat;
static inline void glTexImage2D(GLenum a, GLint b, GLint c, GLsizei w, GLsizei h, GLint e, GLenum f, GLenum t, const void *p) { (void)a; (void)b; (void)c; (void)w; (void)h; (void)e; (void)f; (void)t; (void)p; }
static inline void glTexSubImage2D(GLenum a, GLint b, GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum t, const void *p) { (void)a; (void)b; (void)x; (void)y; (void)w; (void)h; (void)f; (void)t; (void)p; }
H
# O relogio do teste no lugar do time() da LegaSync: a hora de cada mudanca decide quem vence.
cat > "$d/legasync_hora.c" <<H
#include <time.h>
time_t horaDoTeste(time_t *);
#define time(x) horaDoTeste(x)
#include "$(cd "$(dirname "$LEGASYNC")" && { pwd -W 2>/dev/null || pwd; })/$(basename "$LEGASYNC")"
H
$CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra -DNV_GLES_NO_MAC -DNV_GDRIVE_CLIENT_ID='"id"' -DNV_GDRIVE_CLIENT_SECRET='"seg"' -include tests/fios.h \
  "$d/legasync_hora.c" "$LEGADRIVE" "$YTCONTA" "$CONTADONA" src/contacache.c src/legasync_texto.c src/lgdcontas.c src/ytconta_texto.c src/ltbib.c src/js.c src/jsw.c tests/fios.c tests/legasync_sair.c \
  -I"$d/inc" -Isrc -lpthread -lm -o "$d/t" -O1 -g
# O registro de quem saiu: src/registro.c, com stdout e stderr no mesmo arquivo como em main.c.
REGISTRO="${REGISTRO:-src/registro.c}"
{ cat <<'H'
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static const char *arq;
static const char *registro_arquivo(void) { return arq; }
H
  sed -n '/^void registro_esquecer(void) {/,/^}/p' "$REGISTRO"
  cat <<'H'
int main(int argc, char **argv) {
  static char env[600], b[400];
  FILE *f;
  size_t n;
  int tela;
  if (argc < 3) return 2;
  arq = argv[1];
  snprintf(env, sizeof env, "NUVIO_LOG_ANTERIOR=%s", argv[2]); putenv(env);
  f = fopen(argv[2], "w"); fputs("da ana\n", f); fclose(f);
  tela = dup(fileno(stdout));
  if (!freopen(arq, "w", stdout)) return 2;
  dup2(fileno(stdout), fileno(stderr));
  printf("da ana, na tela\n"); fflush(stdout); fprintf(stderr, "da ana, erro\n"); fflush(stderr); printf("da ana, ainda no buffer\n");
  registro_esquecer();
  printf("da bia\n"); fflush(stdout); fprintf(stderr, "erro da bia\n"); fflush(stderr);
  f = fopen(arq, "rb"); n = fread(b, 1, sizeof b - 1, f); b[n] = 0; fclose(f);
  dup2(tela, fileno(stdout));
  if (strstr(b, "ana") || !strstr(b, "da bia") || !strstr(b, "erro da bia") || strlen(b) != n) { printf("FALHOU: o registro ficou com: %s\n", b); return 1; }
  if ((f = fopen(argv[2], "rb"))) { fclose(f); printf("FALHOU: o registro da sessao anterior ficou\n"); return 1; }
  return 0;
}
H
} > "$d/registro.c"
$CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra "$d/registro.c" -lm -o "$d/reg"
"$d/reg" "$d/log.txt" "$d/log-anterior.txt"
# No Android o stdout e um pipe, e um fio leva as linhas ao arquivo e ao logcat (src/android.c).
ANDROID="${ANDROID:-src/android.c}"
{ cat <<'H'
#define NV_ANDROID 1
#include <errno.h>
#include <poll.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
enum { ANDROID_LOG_INFO = 4 };
#define AND_TAG "teste"
static int __android_log_write(int p, const char *tag, const char *s) { (void)p; (void)tag; return (int)strlen(s); }
static const char *arq;
static const char *registro_arquivo(void) { return arq; }
H
  sed -n '/^static int fdArquivo = -1/,/^static void \*espelho(/p' "$ANDROID" | sed '$d'
  sed -n '/^static void \*espelho(void \*arg) {/,/^}/p; /^static void espelharNoLogcat(void) {/,/^}/p; /^int android_registro_esvaziar(void) {/,/^}/p' "$ANDROID"
  sed -n '/^void registro_esquecer(void) {/,/^}/p' "$REGISTRO"
  cat <<'H'
int main(int argc, char **argv) {
  static char b[400000];
  int tela, ruim = 0;
  if (argc < 2) return 2;
  arq = argv[1];
  tela = dup(fileno(stdout));
  if (!freopen(arq, "w", stdout)) return 2;
  dup2(fileno(stdout), fileno(stderr));
  espelharNoLogcat();
  for (int volta = 0; volta < 60 && !ruim; volta++) {
    size_t n = 0;
    char marca[40];
    for (int i = 0; i < 40 + volta * 7; i++) printf("volta %d da ana, linha %d, com a serie que ela viu\n", volta, i);
    if (volta % 3 == 0) usleep(2000);            // com o pipe cheio, pela metade e vazio
    registro_esquecer();
    snprintf(marca, sizeof marca, "volta %d da bia", volta);
    printf("%s\n", marca); fflush(stdout);
    for (int i = 0; i < 400; i++) {              // o fio leva as linhas: espera ate 2 s
      FILE *f = fopen(arq, "rb");
      n = f ? fread(b, 1, sizeof b - 1, f) : 0; b[n] = 0;
      if (f) fclose(f);
      if (strstr(b, marca)) break;
      usleep(5000);
    }
    if (strstr(b, "ana") || !strstr(b, marca) || strlen(b) != n) ruim = 1 + volta;
  }
  fflush(stdout); dup2(tela, fileno(stdout));
  if (ruim) { printf("FALHOU: Android, volta %d: o registro ficou com: %.300s\n", ruim, b); return 1; }
  return 0;
}
H
} > "$d/registroand.c"
$CC ${CFLAGS_TESTE:-} -std=gnu11 -Wall -Wextra "$d/registroand.c" -lpthread -lm -o "$d/regand"
"$d/regand" "$d/log-android.txt"
r=0
{ "$d/t" "$d/dados" || r=1; "$d/t" "$d/dados2" junto || r=1; "$d/t" "$d/dados3" indice || r=1; "$d/t" "$d/dados3" indice || r=1
  "$d/t" "$d/dados4" reabre || r=1; "$d/t" "$d/dados4" reabre || r=1; "$d/t" "$d/dados5" juntooutra || r=1; } > "$d/saida" 2>&1
if [ $r = 0 ]; then grep -v '^\[' "$d/saida"; else cat "$d/saida"; fi
exit $r
