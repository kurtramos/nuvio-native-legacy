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
r=0
{ "$d/t" "$d/dados" || r=1; "$d/t" "$d/dados2" junto || r=1; "$d/t" "$d/dados3" indice || r=1; "$d/t" "$d/dados3" indice || r=1
  "$d/t" "$d/dados4" reabre || r=1; "$d/t" "$d/dados4" reabre || r=1; "$d/t" "$d/dados5" juntooutra || r=1; } > "$d/saida" 2>&1
if [ $r = 0 ]; then grep -v '^\[' "$d/saida"; else cat "$d/saida"; fi
exit $r
